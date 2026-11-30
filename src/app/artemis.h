// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// アルテミス計画: アポロ計画と同じ仕組み（src/app/apollo.h）で、打ち上げから着水までオリオンのそばから追う。ここには
// アルテミスだけの場面（SLS の段の切り離し、上段からの離脱とアルテミス II の手動操縦の試験、機械船の切り離し）と、
// イベント一覧の「アルテミス計画」のページを置く。宇宙船の位置は assets/artemis.bin（tools/make_artemis_assets.py が
// JPL Horizons のオリオンの軌道と NASA の発表の値から計算）。
// main.cpp の一部で、main.cpp が決まった順に読み込む（単体ではコンパイルしない）

// 切り離した部品の動き: 切り離した瞬間の機体の位置と速度に、離れる速さ dv（km/s）を足し、地球の重力だけで進める
// （4 次のルンゲ・クッタ）。打ち上げの途中の部品は空気の抵抗を入れない（数十秒の間は推力で加速し続ける機体との差の方が大きい）
static V3 ArtemisFree(const App& app, int c, double t0, double t, V3 dv) {
    const double GM = 398600.4418, h = 0.5 / 86400;
    V3 r = PosAt(app.B, c, t0) - PosAt(app.B, B_EARTH, t0);
    V3 v = (PosAt(app.B, c, t0 + h) - PosAt(app.B, B_EARTH, t0 + h) - PosAt(app.B, c, t0 - h) + PosAt(app.B, B_EARTH, t0 - h)) * (1.0 / (2 * h * 86400)) + dv;
    double T = (t - t0) * 86400;
    int n = std::max(1, (int)std::ceil(std::fabs(T) / 2.0));
    double dt = T / n;
    auto acc = [&](V3 p) {
        double rl = Len(p);
        return p * (-GM / (rl * rl * rl));
    };
    for (int k = 0; k < n; k++) {
        V3 k1v = acc(r), k1r = v;
        V3 k2v = acc(r + k1r * (dt / 2)), k2r = v + k1v * (dt / 2);
        V3 k3v = acc(r + k2r * (dt / 2)), k3r = v + k2v * (dt / 2);
        V3 k4v = acc(r + k3r * dt), k4r = v + k3v * dt;
        r = r + (k1r + k2r * 2 + k3r * 2 + k4r) * (dt / 6);
        v = v + (k1v + k2v * 2 + k3v * 2 + k4v) * (dt / 6);
    }
    return PosAt(app.B, B_EARTH, t) + r;   // その時刻の地球の位置に（切り離す前に、切り離す時刻の位置を求める時も合うように）
}

// 部品の置き方: 部品の形は切り離す前の機体と同じ座標なので、切り離した時の機体の原点 o0（向き q0）から、部品の重心 cm
// （機体の座標 m）のまわりに qr だけ回した位置と向き
static ApolloPiece ArtemisPlace(int pm, V3 o0, Quaternion q0, V3 cm, Quaternion qr) {
    Quaternion q = QuaternionMultiply(q0, qr);
    V3 a = FromF(Vector3RotateByQuaternion(ToF(cm), q0)), b = FromF(Vector3RotateByQuaternion(ToF(cm), q));
    return {pm, o0 + (a - b) * 0.001, q};
}

// アルテミス II の手動操縦の試験（SLS Reference Guide の図: 離れて漂う → 上段の方へ 180° 向きを変える → 離れる速さを止める →
// 操縦の感触を確かめる → 近づく → 10 m で確かめる → 離れる → 止まる → 上段が向きを変える → 再び近づく → 15 m で確かめる →
// いろいろな向きに動かす → 手で離れる → 噴射の向きへ回る → 補助エンジンで離れる）。離れてからの秒と、上段とオリオンの間 m
// （オリオンの後ろの端から上段の前の端まで）。発表の値は「約 300 ft（91 m）で止まる」「約 30 ft（9 m）で止まる」と、約 70 分で
// 終わること、MET 4:50 ごろの 2 分の噴射（Horizons の軌道では 15 m/s）。ほかの時刻と距離は推定
struct ArtemisProxKey { double s, gap; };
static const ArtemisProxKey ARTEMIS2_PROX[] = {
    {0, 0}, {120, 3}, {300, 12}, {600, 30}, {900, 91}, {1500, 91}, {2100, 9}, {2600, 9}, {2900, 40}, {3200, 40}, {3500, 15},
    {3800, 15}, {3950, 18}, {4250, 200}, {5070, 420}};
static const double PROX_TURN0 = 240, PROX_TURN = 180;   // 離れてから向きを変え始めるまでの秒と、向きを変える秒（1°/秒）
static const double PROX_END = 4250;                      // 手で離れ終わる（ここから噴射の向きへ回る）
static const double CHUTE_SHOW = 3600;                    // 着水で切り離した主パラシュートを描く秒

// 形の見た目の真ん中（原点から前 -Z へ km。原点は司令船の底なので、SLS では後ろへ 36 m ほど）と、カメラの離れ方に使う大きさ km
// （アポロの形の原点から最も遠い頂点までに当たる、全長。太陽電池を開いたオリオンは差し渡しの半分）。ship_model.h の組み立てから。
// アルテミスの形でなければ false
static bool ArtemisFrame(const App& app, int model, double* mid, double* size) {
    switch (model) {
    case PM_SLS:
    case PM_SLS_CORE:
    case PM_SLS_CORE_LAS: *mid = -0.0363; *size = 0.0994; return true;    // 脱出塔の先 -13.4 m から固体ロケットの噴射口 +86 m
    case PM_SLS_CORE_OPEN: *mid = -0.0408; *size = 0.0883; return true;   // 司令船の先 -3.4 m から RS-25 の噴射口 +84.9 m
    case PM_ICPS_ORION:
    case PM_ICPS_ORION_SA: *mid = -0.0083; *size = 0.0233; return true;   // 司令船の先から RL10 の噴射口 +19.9 m
    case PM_ORION: case PM_ORION_CM: case PM_ORION_DROGUE: case PM_ORION_MAIN:
        *mid = 0;
        *size = app.probeOuter[model];
        return true;
    default: return false;
    }
}

// アルテミス計画の飛行か
static bool IsArtemis(const ApolloMission& m) { return m.program == PROG_ARTEMIS; }
// オリオンが上段から離れた時刻（無ければ NaN）
static double ArtemisIcpsSepT(const ApolloMission& m) { return ApolloShapeChange(m, PM_ICPS_ORION_SA, PM_ORION); }
// 手動操縦の試験をした飛行か（アルテミス II）
static bool ArtemisProx(const ApolloMission& m) { return std::strcmp(m.name, "Artemis II") == 0; }

// 試験の間の上段とオリオンの間 m（離れてからの秒 s）。点の間は滑らかに
static double ArtemisProxGap(double s) {
    const int n = (int)(sizeof ARTEMIS2_PROX / sizeof ARTEMIS2_PROX[0]);
    if (s <= 0) return 0;
    for (int k = 0; k + 1 < n; k++) {
        const ArtemisProxKey &a = ARTEMIS2_PROX[k], &b = ARTEMIS2_PROX[k + 1];
        if (s <= b.s) return a.gap + (b.gap - a.gap) * ApolloSmooth((s - a.s) / (b.s - a.s));
    }
    const ArtemisProxKey& e = ARTEMIS2_PROX[n - 1];
    return e.gap + (s - e.s) * 0.27;   // 終わりの後は秒速 0.27 m で離れ続ける（噴射までの漂い）
}

// オリオンの向き（ApolloPose から）: 手動操縦の試験の間は、離れた時の向きを保ち（上段も同じ向きのまま）、離れて 4 分後から 3 分で
// 180° 回って先端を上段へ向ける。手で離れ終わった後、4 分かけて普段の向きへ戻す（噴射の向きへは ApolloPose の噴射の前の回り方で）。
// ほかは q のまま
static Quaternion ArtemisPose(const App& app, int i, int model, double t, Quaternion q) {
    int mission, vehicle;
    if (model != PM_ORION || !ApolloVehicleOf(app, i, &mission, &vehicle)) return q;
    const ApolloMission& m = APOLLO_MISSIONS[mission];
    if (!IsArtemis(m) || !ArtemisProx(m)) return q;
    double ts = ArtemisIcpsSepT(m), s = (t - ts) * 86400;
    if (!(s > 0 && s < PROX_END + 240)) return q;
    Quaternion q0 = ApolloPose(app, i, PM_ICPS_ORION_SA, ts);
    V3 up = FromF(Vector3RotateByQuaternion({0, 1, 0}, q0));
    // 半回転は決まった軸（機体の上）のまわりに（両端を球面補間すると、ちょうど逆向きなので回る側が定まらない）
    double w = s < PROX_END ? ApolloSmooth((s - PROX_TURN0) / PROX_TURN) : 1.0;
    Quaternion qw = QuaternionMultiply(QuaternionFromAxisAngle(ToF(up), (float)(PI * w)), q0);
    return s < PROX_END ? qw : QuaternionSlerp(qw, q, (float)ApolloSmooth((s - PROX_END) / 240));
}

// 切り離しの場面: 部品と、機体と部品が入るカメラの見方。見方の割合を返す（out があれば、部品と見方を入れる）
static double ArtemisSepView(const App& app, int mission, double t, ApolloPieces* out) {
    const ApolloMission& m = APOLLO_MISSIONS[mission];
    int c = ApolloBody(app, mission, 0);
    if (c < 0) return 0;
    double best = 0;
    // 1 つの切り離し: t0 の lead 秒前から見方へ移り、部品が gap0〜gap1 km 離れる間に機体だけの見方へ戻し、show 秒描く。
    // psize は部品の長さ km（見方に入れる大きさに足す）。place(s) は切り離してから s 秒の部品を out に入れ、部品の真ん中を返す
    // tight: 離れた後 30 秒で、2 つがちょうど入る大きさまで寄る（長く続く上段からの離脱と手動操縦の試験）
    auto sep = [&](double t0, int before, double lead, double show, double gap0, double gap1, double psize, auto place, bool tight = false) {
        if (!std::isfinite(t0) || t < t0 - lead / 86400 || t > t0 + show / 86400) return;
        int after = ApolloModel(m, 0, t0 + 1e-6);
        double amid = 0, asize = app.probeOuter[after], bmid = 0, bsize = app.probeOuter[before];
        ArtemisFrame(app, after, &amid, &asize);
        ArtemisFrame(app, before, &bmid, &bsize);
        Quaternion q0 = ApolloPose(app, c, before, t0);
        V3 cp = PosAt(app.B, c, t), fwd = FromF(Vector3RotateByQuaternion({0, 0, -1}, q0));
        double s = (t - t0) * 86400;
        ApolloPieces tmp;
        V3 pc = place(std::max(0.0, s), q0, s >= 0 && out ? out : &tmp);
        // 切り離す前は、切り離す時の機体と部品の位置の関係を今の機体の位置に置く（切り離す時刻の位置のままだと、秒速数 km で動く
        // 打ち上げの間は何 km も先を見ることになり、切り離した瞬間に見方が跳ぶ）
        if (s < 0) pc = cp + (pc - PosAt(app.B, c, t0));
        V3 center = cp + fwd * amid;   // 残る機体の真ん中
        double gap = Len(pc - center);
        double near = 1 - ApolloSmooth((gap - gap0) / (gap1 - gap0));
        double w = s < 0 ? ApolloSmooth((s + lead) / lead) : 1 - ApolloSmooth((gap - gap1) / gap1);
        w *= 1 - ApolloSmooth((s - (show - 30)) / 30);
        if (out && w > best) {
            out->axis = q0;
            out->camW = w;
            out->camTarget = center + (pc - center) * (0.5 * near);
            // 入れる大きさ: 普段の見方（ApolloCamFit の大きさ / 0.008 の離れ方）と同じ離れ方になる大きさ（× 0.034 / 1.3 / 0.008）を基に、
            // 切り離す時は切り離す前の機体の大きさ（普段の見方からつながる）、部品が離れていく間は 2 つが入る大きさ、遠ざかった後は
            // 残る機体の大きさ（普段の見方へつながる）
            const double K = 0.034 / 1.3 / 0.008;
            double pair = K * std::max(bsize, asize + 0.5 * (gap + psize));
            if (tight && s > 0) pair += (std::max(asize, 0.5 * (gap + asize + psize)) * 1.4 - pair) * ApolloSmooth(s / 30);
            out->camSize = K * asize * (1 - near) + pair * near;
            out->pair = false;
        }
        best = std::max(best, w);
    };
    auto smodel = [&](int from, int to) { return ApolloShapeChange(m, from, to); };
    // 固体ロケット: 燃え尽きて推力のない 2 本が、加速を続ける中央の段から遅れていく。切り離し用のモーターで外へ秒速 5 m（推定）、
    // 先端を外へ 1 秒に 3°（推定）倒れる
    double tB = smodel(PM_SLS, PM_SLS_CORE);
    sep(tB, PM_SLS, 8, 40, 0.06, 0.25, 0.054, [&](double s, Quaternion q0, ApolloPieces* o) {
        V3 mid;
        for (int k = 0; k < 2; k++) {
            Quaternion qk = QuaternionMultiply(q0, QuaternionFromAxisAngle({0, 0, 1}, k ? PI : 0.0f));   // 2 本目は半回転した形
            V3 side = FromF(Vector3RotateByQuaternion({1, 0, 0}, qk));
            V3 p = ArtemisFree(app, c, tB, tB + s / 86400, side * 0.005);
            o->parts.push_back(ArtemisPlace(PM_SRB_SPENT, p, qk, V3(ART_SRB_X, 0, 58), QuaternionFromAxisAngle({0, 1, 0}, (float)(-3 * DEG * s))));
            mid = mid + p * 0.5;
        }
        return mid + FromF(Vector3RotateByQuaternion({0, 0, 58}, q0)) * 0.001;
    });
    // 機械船のフェアリングの板 3 枚: 外へ秒速 4 m で離れ、下の端のまわりに 1 秒に 25° 開く（推定）
    double tS = smodel(PM_SLS_CORE, PM_SLS_CORE_LAS);
    sep(tS, PM_SLS_CORE, 6, 20, 0.03, 0.1, 0.005, [&](double s, Quaternion q0, ApolloPieces* o) {
        V3 mid;
        for (int k = 0; k < 3; k++) {
            float a = 2 * PI / 3 * k;
            Quaternion qk = QuaternionMultiply(q0, QuaternionFromAxisAngle({0, 0, 1}, a));
            V3 out = FromF(Vector3RotateByQuaternion({cosf(PI / 3), sinf(PI / 3), 0}, qk));
            V3 p = ArtemisFree(app, c, tS, tS + s / 86400, out * 0.004);
            V3 hinge(2.62 * std::cos(PI / 3), 2.62 * std::sin(PI / 3), ART_ESM_END);
            V3 axis(-std::sin(PI / 3), std::cos(PI / 3), 0);   // 板の周りの向き。負の角で前の端が外へ開く
            o->parts.push_back(ArtemisPlace(PM_SAJ_PANEL, p, qk, hinge, QuaternionFromAxisAngle(ToF(axis), (float)(-25 * DEG * s))));
            mid = mid + p * (1.0 / 3);
        }
        return mid;
    });
    // 脱出塔: 投棄用のモーターで前へ秒速 30 m、横へ 8 m（推定）。1 秒に 8° 向きを変える（推定）
    double tL = smodel(PM_SLS_CORE_LAS, PM_SLS_CORE_OPEN);
    sep(tL, PM_SLS_CORE_LAS, 6, 20, 0.05, 0.2, 0.0134, [&](double s, Quaternion q0, ApolloPieces* o) {
        V3 fwd = FromF(Vector3RotateByQuaternion({0, 0, -1}, q0)), side = FromF(Vector3RotateByQuaternion({0, 1, 0}, q0));
        V3 p = ArtemisFree(app, c, tL, tL + s / 86400, fwd * 0.03 + side * 0.008);
        o->parts.push_back(ArtemisPlace(PM_LAS_SPENT, p, q0, V3(0, 0, -6), QuaternionFromAxisAngle({1, 0, 0}, (float)(8 * DEG * s))));
        return p + fwd * 0.006;
    });
    // 中央の段: エンジンを止めた後、上段とオリオンから後ろへ秒速 1 m で離れ（推定）、ゆっくり回る
    double tC = smodel(PM_SLS_CORE_OPEN, PM_ICPS_ORION);
    sep(tC, PM_SLS_CORE_OPEN, 8, 300, 0.1, 0.3, 0.073, [&](double s, Quaternion q0, ApolloPieces* o) {
        V3 aft = FromF(Vector3RotateByQuaternion({0, 0, 1}, q0));
        V3 p = ArtemisFree(app, c, tC, tC + s / 86400, aft * 0.001);
        o->parts.push_back(ArtemisPlace(PM_CORE_SPENT, p, q0, V3(0, 0, 50), QuaternionFromAxisAngle({1, 0, 0}, (float)(0.3 * DEG * s))));
        return p + aft * 0.05;
    });
    // 上段: アルテミス I はオリオンがばねで離れ（秒速 0.3 m。推定）、82 秒後に上段が自分の噴射で離れる（秒速 5 m。推定）。
    // アルテミス II は手動操縦の試験（ARTEMIS2_PROX）
    double tI = ArtemisIcpsSepT(m);
    bool prox = ArtemisProx(m);
    sep(tI, PM_ICPS_ORION_SA, 20, prox ? 5700 : 600, prox ? 0.25 : 0.1, prox ? 0.6 : 0.3, 0.016, [&](double s, Quaternion q0, ApolloPieces* o) {
        V3 aft = FromF(Vector3RotateByQuaternion({0, 0, 1}, q0));
        // 上段の噴射は 10 秒かけて秒速 4.7 m 加わる
        double x = s - 82, soft = x > 10 ? x - 5 : x > 0 ? x * x / 20 : 0;
        double gap = prox ? ArtemisProxGap(s) : 0.3 * s + 4.7 * soft;
        // 試験の後は、噴射で離れる（Horizons の軌道の上段から離れる噴射は、オリオンの軌跡に入っている）
        V3 cp = PosAt(app.B, c, tI + s / 86400);
        V3 p = cp + aft * (gap * 0.001);
        if (prox && s > 5070) p = ArtemisFree(app, c, tI + 5070.0 / 86400, tI + s / 86400, V3()) + aft * (ArtemisProxGap(5070) * 0.001);
        o->parts.push_back({PM_ICPS_SPENT, p, q0});
        return p + aft * 0.013;
    }, true);
    // 機械船: 司令船から後ろへ秒速 0.5 m で離れ（推定）、1 秒に 2° 回る（推定）
    double tM = smodel(PM_ORION, PM_ORION_CM);
    sep(tM, PM_ORION, 20, 300, 0.05, 0.15, 0.0048, [&](double s, Quaternion q0, ApolloPieces* o) {
        V3 aft = FromF(Vector3RotateByQuaternion({0, 0, 1}, q0));
        V3 p = PosAt(app.B, c, tM + s / 86400) + aft * (0.0005 * s);
        o->parts.push_back(ArtemisPlace(PM_ESM_SPENT, p, q0, V3(0, 0, 2.5), QuaternionFromAxisAngle({1, 0, 0}, (float)(2 * DEG * s))));
        return p + aft * 0.0025;
    });
    // 着水で切り離した主パラシュート: 司令船の上の端を支点に、着水前に流されていた向き（風下）へ 12 秒で海面まで倒れ、10 秒で
    // しぼんで海面に広がる（倒れ方としぼみ方は推定）。カメラは同じ 15 秒で、パラシュートの入る大きさから司令船の大きさへ寄る。
    // 地球と一緒に回る（着水した司令船と同じ）
    double tO = smodel(PM_ORION_MAIN, PM_ORION_CM);
    if (std::isfinite(tO) && t >= tO && t <= tO + CHUTE_SHOW / 86400) {
        double s = (t - tO) * 86400;
        double w = ApolloSmooth(s) * (1 - ApolloSmooth((s - 15) / 10));
        if (out) {
            const Body& e = app.B[B_EARTH];
            auto frame = [&](double tt, V3* up, V3* east, V3* north) {
                *up = Norm(PosAt(app.B, c, tt) - PosAt(app.B, B_EARTH, tt));
                *east = Norm(Cross(e.pole, *up));
                *north = Cross(*up, *east);
            };
            V3 up0, east0, north0, up, east, north;
            frame(tO, &up0, &east0, &north0);
            frame(t, &up, &east, &north);
            Quaternion qrel = QuaternionMultiply(QuatFromBasis(up, north), QuaternionInvert(QuatFromBasis(up0, north0)));
            Quaternion qe = QuaternionMultiply(qrel, ApolloPose(app, c, PM_ORION_MAIN, tO - 1e-6));
            V3 d = ApolloGroundDir(app, c, tO - 2.0 / 86400, ApolloVel(app, c, tO - 2.0 / 86400), up0);
            if (Len(d) < 1e-9) d = east0;
            d = Norm(east * Dot(d, east0) + north * Dot(d, north0));
            // 倒れると形の風下の向き（形の座標）が上下になるので、その向きに縮めて海面に広がる平たい布にする
            V3 db = FromF(Vector3RotateByQuaternion(ToF(d), QuaternionInvert(qe)));
            V3 ax = Cross(V3(0, 0, -1), db);
            ax = Len(ax) > 1e-9 ? Norm(ax) : V3(0, 1, 0);
            // 傘の真ん中（支点から 52 m）が海面の高さになる 93.5° まで
            Quaternion qr = QuaternionFromAxisAngle(ToF(ax), (float)(93.5 * DEG * ApolloSmooth(s / 12)));
            ApolloPiece pc = ArtemisPlace(PM_MAIN_CHUTES, PosAt(app.B, c, t), qe, V3(0, 0, -3.3), qr);
            double f = ApolloSmooth(s / 10);
            pc.scale = {(float)(1 - 0.92 * f), (float)(1 - 0.5 * f), 1};
            pc.scaleRot = (float)std::atan2(db.y, db.x);
            out->parts.push_back(pc);
            if (w > best) {
                double amid = 0, asize = app.probeOuter[PM_ORION_CM], bmid = 0, bsize = app.probeOuter[PM_ORION_MAIN];
                ArtemisFrame(app, PM_ORION_CM, &amid, &asize);
                ArtemisFrame(app, PM_ORION_MAIN, &bmid, &bsize);
                const double K = 0.034 / 1.3 / 0.008;
                out->axis = qe;
                out->camW = w;
                out->camTarget = PosAt(app.B, c, t);
                out->camSize = K * (asize + (bsize - asize) * (1 - ApolloSmooth(s / 15)));
                out->pair = false;
            }
        }
        best = std::max(best, w);
    }
    return best;
}

// 時間の速さの上限: 手動操縦の試験の間は 20 倍まで（約 70 分が画面で約 3.5 分）
static double ArtemisRateCap(const App& app) {
    if (app.apolloMission < 0) return 1e30;
    const ApolloMission& m = APOLLO_MISSIONS[app.apolloMission];
    if (!IsArtemis(m) || !ArtemisProx(m)) return 1e30;
    double s = (app.tDays - ArtemisIcpsSepT(m)) * 86400;
    return s > -60 && s < 5200 ? 20.0 : 1e30;
}

// イベント一覧の「アルテミス計画」のページ（年代順）。ev.t は打ち上げ、ev.moon は APOLLO_MISSIONS の番号
static std::vector<AstroEvent> FindArtemisFlights(const App& app) {
    std::vector<AstroEvent> out;
    for (int k = 0; k < APOLLO_COUNT; k++) {
        if (!IsArtemis(APOLLO_MISSIONS[k])) continue;
        int b = ApolloBody(app, k, 0);
        if (b < 0 || app.B[b].d.apollo < 0) continue;
        AstroEvent ev;
        ev.kind = EV_APOLLO;
        ev.t = ApolloLaunch(APOLLO_MISSIONS[k]);
        ev.moon = k;
        ev.probe = b;
        out.push_back(ev);
    }
    std::sort(out.begin(), out.end(), [](const AstroEvent& a, const AstroEvent& b) { return a.t < b.t; });
    return out;
}
