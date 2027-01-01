// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// パラシュートの開き方と、切り離した傘・覆い・シールドの離れ方（アポロ・アルテミス・火星の着陸機・ホイヘンス・ボストーク 1 号）。
// 傘の付いた形（1 つのメッシュ）のうち、傘の側（z < z0。-Z が上）だけを頂点シェーダーで縮めて、開く途中を描く。

// 傘の側を分ける所 z0 m。傘の付いた形でなければ false
static bool ChuteCutZ(int pm, float* z0) {
    switch (pm) {
    case PM_CM_DROGUE: case PM_CM_MAIN: *z0 = -1.21f; return true;
    case PM_ORION_DROGUE: case PM_ORION_MAIN: *z0 = -3.25f; return true;
    case PM_EDL_CHUTE: case PM_EDL_CHUTE_M20: *z0 = -2.99f; return true;
    case PM_MER_CHUTE: *z0 = -1.60f; return true;
    case PM_LEG_CHUTE: *z0 = -1.72f; return true;
    case PM_HUYGENS_MAIN_FS: case PM_HUYGENS_MAIN: case PM_HUYGENS_STAB: *z0 = -0.50f; return true;
    case PM_VOSTOK_DROGUE: case PM_VOSTOK_CHUTE: *z0 = -1.30f; return true;
    case PM_GAGARIN_FALL: case PM_GAGARIN_CHUTE: *z0 = -1.15f; return true;
    case PM_H2C_CHUTE: *z0 = -0.30f; return true;
    default: return false;
    }
}
// 傘を出してから s 秒の形: ひもの伸び（z の倍率）と傘の開き（x・y の倍率）。{z0, xy, z, 1}。開き切ったら最後が 0。
// 絞って開く段（リーフィング）は、アポロは NASA の報告（TN D-7437: 減速用は直径の 42.8% で 10 秒、主は 8.4%・24.8% で、ひもが伸びてから 6 秒と
// 10 秒。見た目の倍率は抗力面積 285・1080・4200 ft² の比の平方根）、オリオンは 8 秒と 16 秒（NASA の CPAS の報告。絞る大きさは推定）。
// キュリオシティはひもが伸びるまで 1.135 秒、そこから 0.635 秒で最初の最大の力（NASA の再構成）。ほかの火星の着陸機は同じとし、残りは推定
static Vector4 ChuteOpening(int pm, double s) {
    struct Stage { double str, fill, r1, t2, d2, r2, t3, d3; };
    const Stage one = {1.135, 0.635, 1, 0, 1, 1, 0, 1};
    Stage g = one;
    float z0;
    if (!(s >= 0) || !ChuteCutZ(pm, &z0)) return {0, 1, 1, 0};
    switch (pm) {
    case PM_CM_DROGUE: g = {0.7, 0.5, 0.61, 10.7, 0.5, 1, 0, 1}; break;
    case PM_CM_MAIN: g = {1.2, 0.8, 0.26, 7.2, 1.0, 0.51, 11.2, 2.0}; break;
    case PM_ORION_DROGUE: g = {1.0, 0.6, 0.50, 9.0, 0.6, 0.75, 17.0, 0.6}; break;
    case PM_ORION_MAIN: g = {1.8, 1.0, 0.22, 9.8, 1.2, 0.48, 17.8, 2.5}; break;
    case PM_HUYGENS_STAB: g.str = 0.6; g.fill = 0.5; break;
    case PM_VOSTOK_DROGUE: g.str = 0.6; g.fill = 0.6; break;
    case PM_VOSTOK_CHUTE: g.str = 1.4; g.fill = 2.5; break;
    case PM_H2C_CHUTE: g.str = 0.5; g.fill = 0.5; break;
    case PM_GAGARIN_FALL: g.str = 0.35; g.fill = 0.5; break;
    case PM_GAGARIN_CHUTE: g.str = 0.9; g.fill = 1.4; break;
    default: break;
    }
    const double end = g.r1 >= 1 ? g.str + g.fill : g.r2 >= 1 ? g.t2 + g.d2 : g.t3 + g.d3;
    if (s >= end) return {0, 1, 1, 0};
    const double packed = 0.03, xy = packed + (g.r1 - packed) * ApolloSmooth((s - g.str) / g.fill) + (g.r1 < 1 ? (g.r2 - g.r1) * ApolloSmooth((s - g.t2) / g.d2) : 0) +
                                 (g.r2 < 1 ? (1 - g.r2) * ApolloSmooth((s - g.t3) / g.d3) : 0);
    return {z0, (float)xy, (float)(0.02 + 0.98 * ApolloSmooth(s / g.str)), 1};
}
// アポロ・アルテミス: 今の形になってからの秒
static double ApolloShapeAge(const ApolloMission& m, int pm, double t) {
    for (int k = 0; k < m.shapeCount; k++)
        if (m.shapes[k].vehicle == 0 && m.shapes[k].model == pm) return (t - ApolloT(m, m.shapes[k].get)) * 86400;
    return NAN;
}

// 空気の中で離れていく物の位置: 機体 i が t0 に持っていた、天体 w の地面に対する速度から、時定数 tau 秒で、落ちる速さ vt m/s（負なら、
// その時の速さより -vt だけ速く）に近づく。up は離す時に上へ足す速さ m/s。地面より下へは行かない。vt と tau は重さと大きさからの推定
static V3 AirDrift(const App& app, int i, int w, double t0, double t, double vt, double tau, double up = 0) {
    const double h = 1.0 / 86400, x = (t - t0) * 86400;
    const Body& o = app.B[w];
    const V3 r0 = PosAt(app.B, i, t0) - PosAt(app.B, w, t0), r1 = PosAt(app.B, i, t0 - h) - PosAt(app.B, w, t0 - h), u = Norm(r0);
    const double om = 2 * PI / (o.d.rotPeriod * 86400), a = om * x;
    const V3 v = r0 - r1 - Cross(o.pole, r0) * om + u * (up * 0.001);
    const double fall = vt < 0 ? Len(v) - vt * 0.001 : vt * 0.001;
    const V3 r = r0 - u * (fall * x) + (v + u * fall) * (tau * (1 - std::exp(-x / tau)));
    V3 p = PosAt(app.B, w, t) + r * std::cos(a) + Cross(o.pole, r) * std::sin(a) + o.pole * (Dot(o.pole, r) * (1 - std::cos(a)));
    const double alt = SurfaceDist(o, p);
    if (alt < 0) p = p + Norm(p - o.pos) * -alt;
    return p;
}
// 切り離した傘: 傘の付いた形 pm の傘の側だけを描く。荷が無くなるので 1.5 秒でしぼむ（推定）
static ApolloPiece LooseChute(int pm, V3 pos, Quaternion q, double s) {
    ApolloPiece p = {pm, pos, q};
    float z0 = 0;
    ChuteCutZ(pm, &z0);
    p.cut = {z0, (float)(1 - 0.55 * ApolloSmooth(s / 1.5)), 1, 2};
    return p;
}
// 司令船・オリオン: 減速用パラシュートの 1.6 秒前に捨てる先端の覆い（NASA TN D-7437。オリオンも同じとする）と、主パラシュートを出す時に外す減速用
static const double APEX_LEAD = 1.6;
static void CmChutePieces(const App& app, int c, const ApolloMission& m, int cm, int drogue, int mains, int cover, double t, ApolloPieces* out) {
    if (!out) return;
    const double e = 1e-6, tc = ApolloShapeChange(m, cm, drogue) - APEX_LEAD / 86400, td = ApolloShapeChange(m, drogue, mains);
    double s = (t - tc) * 86400;
    if (s >= 0 && s < 20) out->parts.push_back({cover, AirDrift(app, c, B_EARTH, tc, t, 14, 0.5), ApolloPose(app, c, cm, tc - e)});
    s = (t - td) * 86400;
    if (s >= 0 && s < 25) out->parts.push_back(LooseChute(drogue, AirDrift(app, c, B_EARTH, td, t, 12, 0.5), ApolloPose(app, c, drogue, td - e), s));
}
