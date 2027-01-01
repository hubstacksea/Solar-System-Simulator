// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 打ち上げの発射場（ケネディ宇宙センター 39A・39B、種子島 吉信第1・第2射点、シュリーハリコータ 第1・第2射点）: 場所と時刻の決まりと、寄りのカメラ。
// 形は ../launch_site.h、描画は launchpad_draw.h。main.cpp の一部で、launch.h の後に読み込む（単体ではコンパイルしない）
#pragma once

// 発射場の座標（launch_site.h と同じ。+X 東、+Y 上、+Z 南。m）と、その時の打ち上げからの秒
struct PadFrame {
    int flight = -1;       // PadFlight の番号
    int body = -1;         // 機体
    int kind = PAD_39A;
    int model = -1;        // 発射台の上の形
    double T = 0;          // 打ち上げからの秒
    V3 o, e, u, s;         // 原点（世界 km）と軸
    V3 axis;               // ロケットの底の向き（発射場の座標）
    V3 origin;             // 機体の座標の原点 m
    V3 rocket;             // 噴射口の面の真ん中 m
    double rocketY = 0;    // その高さ
    V3 ToWorld(V3 p) const { return o + (e * p.x + u * p.y + s * p.z) * 0.001; }
    V3 ToLocal(V3 w) const { const V3 d = (w - o) * 1000.0; return V3(Dot(d, e), Dot(d, u), Dot(d, s)); }
    V3 DirLocal(V3 w) const { return V3(Dot(w, e), Dot(w, u), Dot(w, s)); }
};

// 発射場を描く打ち上げ: アポロ・アルテミスの飛行、その後に探査機の打ち上げ（LAUNCHES）
static const int PAD_FLIGHTS = APOLLO_COUNT + LAUNCH_COUNT;
static int PadFlightBody(const App& app, int k) {
    if (k < APOLLO_COUNT) return ApolloBody(app, k, 0);
    for (size_t i = 0; i < app.B.size(); i++)
        if (LaunchOf(app, (int)i) == k - APOLLO_COUNT) return (int)i;
    return -1;
}
static double PadLiftoff(int k) { return k < APOLLO_COUNT ? ApolloLaunch(APOLLO_MISSIONS[k]) : LaunchT0(LAUNCHES[k - APOLLO_COUNT]); }
// 地球固定の道の始まり（発射台の点）と、その区間の点。無ければ false
struct PadTrack { const std::vector<double>* t; const std::vector<V3>*p, *v; int kind; };
static bool PadTrackOf(const App& app, int body, PadTrack* out) {
    const BodyDef& d = app.B[body].d;
    if (d.apollo >= 0 && d.apollo < (int)g_apollo.size()) {
        const ApolloTrack& a = g_apollo[d.apollo];
        if (a.pad < 0) return false;
        const ApolloSeg& s = a.segs.front();
        *out = {&s.t, &s.p, &s.v, a.pad};
        return true;
    }
    if (d.probe < 0 || d.probe >= (int)g_probes.size() || g_probes[d.probe].segs.empty()) return false;
    const ProbeSeg& s = g_probes[d.probe].segs.front();
    if (!s.fixed || s.fp.empty() || PadProbeKind(s.fp.front(), s.t.front()) < 0) return false;
    *out = {&s.t, &s.fp, &s.fv, PadProbeKind(s.fp.front(), s.t.front())};
    return true;
}
// 機体の座標の原点から噴射口まで m（スプートニクのロケットはボストークと同じ発射台で、短い）
static float PadNoz(const PadFrame& f) { return f.model == PM_SPUT_K || f.model == PM_SPUT_K_CORE ? SPUT_Z0 : PAD_DIM[f.kind].noz; }
// 発射場の座標の原点（地球の本体の座標 km）
static V3 PadGroundPoint(const Body& earth, V3 p) { return TerrainLift(earth, p) - Norm(p) * EarthHeight(p); }

// 打ち上げ k の発射場（軌跡の始まりから、打ち上げの 1 日後まで）
static bool PadFrameOf(const App& app, int k, PadFrame* f) {
    const double T = (app.tDays - PadLiftoff(k)) * 86400;
    if (T > 86400 || T < -3600) return false;
    const int body = PadFlightBody(app, k);
    PadTrack tr;
    if (body < 0 || !PadTrackOf(app, body, &tr) || app.tDays < tr.t->front() - 120.0 / 86400) return false;
    const Body& earth = app.B[B_EARTH];
    const V3 p = tr.p->front(), up = Norm(p);
    f->flight = k;
    f->body = body;
    f->kind = tr.kind;
    f->model = tr.kind == PAD_39S ? PM_STS_STACK : tr.kind == PAD_SLP ? PM_LVM3 : tr.kind == PAD_FLP ? PM_PSLV : tr.kind >= PAD_LP1 ? LaunchModel(LAUNCHES[k - APOLLO_COUNT], 0) : tr.kind == PAD_TNSC ? PM_H3 : tr.kind == PAD_SLS ? PM_SLS : PM_SATURN_V;
    f->T = T;
    f->o = earth.pos + FixedToRender(earth, earth.spin, PadGroundPoint(earth, p));
    f->u = Norm(FixedToRender(earth, earth.spin, up));
    f->e = Norm(FixedToRender(earth, earth.spin, V3(-up.y, up.x, 0)));
    f->s = Cross(f->e, f->u);
    f->origin = f->rocket = V3(0, 1e9, 0);
    f->axis = V3(0, -1, 0);
    if (app.B[body].active) {
        const Quaternion q = k < APOLLO_COUNT ? ApolloPose(app, body, f->model) : LaunchPose(app, body, LAUNCHES[k - APOLLO_COUNT], app.tDays);
        f->axis = f->DirLocal(FromF(Vector3RotateByQuaternion({0, 0, 1}, q)));
        f->origin = f->ToLocal(app.B[body].pos);
        f->rocket = f->origin + f->axis * (double)PadNoz(*f);
    }
    if (f->kind == PAD_39S && app.B[body].active) f->rocket = f->rocket + f->DirLocal(FromF(Vector3RotateByQuaternion({0, 1, 0}, LaunchPose(app, body, LAUNCHES[k - APOLLO_COUNT], app.tDays)))) * (double)STS_TANK_Y;   // 固体ロケットの間
    f->rocketY = f->rocket.y;
    return true;
}
// 機体 body の発射場
static bool PadFrameOfBody(const App& app, int body, PadFrame* f) {
    if (body < 0 || body >= (int)app.B.size()) return false;
    for (int k = 0; k < PAD_FLIGHTS; k++)
        if (std::fabs(app.tDays - PadLiftoff(k)) < 1.05 && PadFlightBody(app, k) == body) return PadFrameOf(app, k, f);
    return false;
}

static double PadSmooth(double a, double b, double x) { return ApolloSmooth((x - a) / (b - a)); }

// エンジンの強さ: サターン V は 8.9 秒前から。SLS と H3・H-IIA は、液体のエンジンが先に点き（RS-25 は 6.4 秒前から、LE-9 と LE-7A は推定）、
// 固体ロケットは離昇と同時。LVM3・PSLV・タイタン IIIE は固体ロケットだけで離昇する
static double PadEngine(int kind, double T) {
    if (kind == PAD_LC1) return T < -13 || T > 119 ? 0 : 0.35 * PadSmooth(-13, -8, T) + 0.65 * PadSmooth(-4, -0.5, T);   // 弱い炎で始め、離昇の前に強める（時刻は推定）
    if (kind < PAD_SLS) return T < -8.9 || T > 170 ? 0 : PadSmooth(-8.9, -6.2, T);
    if (PadSolid(kind)) return T < -0.15 || T > (kind == PAD_LC41 ? 119 : kind == PAD_SLP ? 123 : 108) ? 0 : PadSmooth(-0.15, 0.3, T);
    const double end = kind == PAD_SLS || kind == PAD_39S ? 126 : kind == PAD_LP1 || kind == PAD_LP1X ? 93 : kind == PAD_LP1T ? 114 : 110;
    if (T < -6.4 || T > end) return 0;
    return 0.10 * PadSmooth(-6.4, -4, T) + 0.90 * PadSmooth(-0.15, 0.3, T);
}

// 夜の発射場の投光器とロケットの炎のまぶしさで、目に見える星がどれだけ減るか（等級。発射台から 1〜8 km で消える。推定）
static double PadGlareMag(const App& app) {
    static double t = -1e300, mag = 0;
    static V3 cam;
    if (app.tDays == t && Len(app.cam.pos - cam) == 0) return mag;
    t = app.tDays, cam = app.cam.pos, mag = 0;
    PadFrame f;
    for (int k = 0; k < PAD_FLIGHTS; k++)
        if (std::fabs(app.tDays - PadLiftoff(k)) < 1.05 && PadFrameOf(app, k, &f)) {
            const double d = Len(cam - f.o), lamps = 1 - PadSmooth(1, 8, d);
            const double fire = app.B[f.body].active ? (1 - PadSmooth(1, 14, Len(cam - app.B[f.body].pos))) * PadEngine(f.kind, f.T) * (1 - PadSmooth(1600, 4000, f.rocketY)) : 0;
            mag = std::max(mag, std::max(4.6 * lamps, 6.5 * fire));
        }
    return mag;
}

// 発射台のロケットと、第1射点の点検塔・発射台の柱が、カメラから見た太陽の円盤（視半径 rs ラジアン）を隠す割合。まぶしさは 3D の後に
// 重ねるので、これで弱める（向こうの透ける骨組みの塔は数えない）
static double PadSunHidden(const App& app, V3 toSun, double rs) {
    double hidden = 0;
    PadFrame f;
    for (int k = 0; k < PAD_FLIGHTS; k++) {
        if (std::fabs(app.tDays - PadLiftoff(k)) > 1.05 || !PadFrameOf(app, k, &f)) continue;
        const V3 eye = f.ToLocal(app.cam.pos), s = f.DirLocal(toSun);
        if (Len(eye) > 3000) continue;
        struct Box { V3 a, b; };
        std::vector<Box> boxes;
        if (f.kind == PAD_LP1T) boxes.push_back({V3(16, 0, -10.5), V3(38, 66, 10.5)});
        if (f.kind == PAD_FLP) boxes.push_back({V3(-118, 0, -118), V3(-80, 76, -80)});   // 45° 回った整備塔の、外接より小さい箱
        if (f.kind == PAD_LC41) boxes.push_back({V3(-18, 0, -1.5), V3(-7, 57, 4.5)});   // へその緒の塔
        if (PadYoshinobu1(f.kind))
            for (int e = -1; e <= 1; e += 2) boxes.push_back({V3(8.8, 10, e * 9.5 - 2.3), V3(13.6, 38, e * 9.5 + 2.3)});
        // ロケット: 噴射口からの長さと半径 m（サターン V は上の細い段も）
        const double len = f.kind == PAD_LC1 ? 38 : f.kind < PAD_SLS ? 67 : f.kind == PAD_SLS ? 62 : f.kind == PAD_39S ? 56 : f.kind == PAD_TNSC ? 60 : f.kind == PAD_LC41 ? 49 : PadIndia(f.kind) ? 43 : f.model == PM_H2D ? 55 : 51, rad = f.kind == PAD_LC1 ? 1.5 : f.kind < PAD_SLS ? 5.0 : f.kind == PAD_SLS || f.kind == PAD_39S ? 4.2 : f.kind == PAD_TNSC ? 2.6 : f.kind == PAD_FLP ? 1.5 : 2.0;
        const V3 x = Norm(std::fabs(s.y) < 0.9 ? Cross(s, V3(0, 1, 0)) : Cross(s, V3(1, 0, 0))), y = Cross(s, x);
        auto rod = [&](V3 d, double l0, double l1, double r) {   // 視線と、軸の線分との最も近い距離
            const V3 up = f.axis * -1.0, w = eye - f.rocket;
            const double b = Dot(d, up), c = 1 - b * b;
            if (c < 1e-9) return false;
            const double q = std::max(l0, std::min(l1, (Dot(w, up) - b * Dot(w, d)) / c)), t = Dot(up * q - w, d);
            return t > 0 && Len(w + d * t - up * q) < r;
        };
        int hit = 0, n = 0;
        for (int i = 0; i < 13; i++) {   // 円盤の 13 点
            const double a = i * 2 * PI / 6 + (i > 6 ? PI / 6 : 0), q = i == 0 ? 0 : i <= 6 ? 0.5 * rs : 0.92 * rs;
            const V3 d = Norm(s + x * (q * std::cos(a)) + y * (q * std::sin(a)));
            bool in = rod(d, 0, len, rad) || (f.kind < PAD_SLS && rod(d, len, 86, 3.3));
            for (const Box& b : boxes) {
                double t0 = 0, t1 = 1e9;
                const double E[3] = {eye.x, eye.y, eye.z}, D[3] = {d.x, d.y, d.z}, A[3] = {b.a.x, b.a.y, b.a.z}, B[3] = {b.b.x, b.b.y, b.b.z};
                for (int j = 0; j < 3; j++) {
                    const double inv = 1 / (std::fabs(D[j]) < 1e-12 ? 1e-12 : D[j]), u = (A[j] - E[j]) * inv, v = (B[j] - E[j]) * inv;
                    t0 = std::max(t0, std::min(u, v)), t1 = std::min(t1, std::max(u, v));
                }
                in = in || t0 < t1;
            }
            hit += in, n++;
        }
        hidden = std::max(hidden, (double)hit / n);
    }
    return hidden;
}

// 打ち上げの場面の見方の割合（1: 発射台のそばのカメラ、0: ふだんの見方）。固体ロケットの機体は速く上がるので早めに移る
static double PadCamW(const PadFrame& f) { return 1 - (f.kind < PAD_SLS ? PadSmooth(15, 29, f.T) : f.kind == PAD_SLS || f.kind == PAD_39S || f.kind == PAD_LC1 ? PadSmooth(9, 23, f.T) : PadSmooth(4.5, 16, f.T)); }

// 発射台のそばのカメラ: 低い所から塔とロケットを見上げ、点火の前に近寄って足元を見せ、上がる機体を追って見上げる
static void PadCamera(const PadFrame& f, V3* eye, V3* target) {
    // 遠い所と近い所、見る点の南北、見る高さ（全体、足元、機体の中ほど = 噴射口から）
    struct View { V3 a, b; double z, wide, low, mid; };
    static const View V[PAD_KINDS - 1] = {{V3(196, 7, 62), V3(134, 5, 32), -8, 76, 62, 44}, {V3(150, 7, 128), V3(112, 5, 76), -8, 72, 58, 40}, {V3(122, 13, 108), V3(86, 13, 68), -6, 62, 51, 30}, {V3(34, 5, 122), V3(20, 3.5, 88), 0, 38, 31, 27},
                              {V3(-120, 6, 30), V3(-86, 4, 22), 0, 36, 29, 25}, {V3(-128, 6, 30), V3(-92, 4, 22), 0, 42, 32, 25},
                              {V3(-120, 6, 30), V3(-86, 4, 22), 0, 38, 29, 27},   // 第1射点の 2023 年（上の PadKind の順）
                              {V3(86, 6, 92), V3(60, 4, 65), 0, 40, 30, 22}, {V3(34, 6, 104), V3(26, 4, 74), 0, 34, 26, 20},
                              {V3(54, 6, 82), V3(37, 4, 57), 0, 39, 30, 24},
                              {V3(96, 14, 80), V3(50, 8, 47), 0, 9, 11, 19}};
    const View& v = V[f.kind < PAD_SLS ? 0 : f.kind - 1];
    const double T = f.T, a = PadSmooth(-22, -7, T);
    *eye = v.a + (v.b - v.a) * a;
    double y = v.wide + (v.low - v.wide) * PadSmooth(-14, -7, T);
    const double k = f.kind < PAD_SLS ? PadSmooth(-1.5, 5.5, T) : PadSmooth(-0.5, 3.0, T);
    y += (f.rocketY + v.mid - y) * k;
    const V3 r = f.rocket;
    *target = V3(r.x * k, y, v.z + (r.z - v.z) * k);
}
