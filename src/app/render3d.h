// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 3D の描画（天体・自機・探査機・軌道・空）と音楽の選曲。
// main.cpp の一部で、main.cpp が決まった順に読み込む（単体ではコンパイルしない）

// シェーダは GLSL 3.30 で書いてある。ブラウザ版 (WebGL2) では GLSL ES 3.00 に書き換える
static std::string GlslForPlatform(const char* src) {
    std::string s = src;
#if defined(__EMSCRIPTEN__)
    size_t p = s.find("#version 330");
    if (p != std::string::npos)   // #version は 1 行目に置く必要がある（ソースは改行から始まる）
        s = "#version 300 es\nprecision highp float;\nprecision highp int;\nprecision highp sampler2D;\n" + s.substr(p + 12);
#endif
    return s;
}

// ---------------------------------------------------------------- 惑星のシェーダ
// 惑星のシェーダ（PLANET_VS・PLANET_FS）はすべての天体を 1 つで描く（種類ごとに定数にした版を作る作り方は、版を作る間
// 描画が止まり、速さもほとんど変わらなかったので使わない）
static int PlanetLoc(App& app, const char* name) { return GetShaderLocation(app.shader, name); }

static void PlanetUniform(App& app, int loc, const void* v, int type, int count = 1) {
    if (loc >= 0) SetShaderValueV(app.shader, loc, v, type, count);
}

static void DrawPlanetMesh(App& app, const Mesh& mesh, Matrix m) {
    Material mat = app.mat;
    mat.shader = app.shader;
    DrawMesh(mesh, mat, m);
}

// ---------------------------------------------------------------- 描画: 3D
// 天体の手前を通る軌道の線。軌道の線は天体より先に描き、天体の円に重なる所は天体で塗られる（天体は 1 つずつ深度を消して描くので、
// 深度では前後を比べられない）。天体より手前にある所は、天体を描いた後に描き直す（DrawOrbitsFront）。3.0.0 までは描き直して
// おらず、ISS・ハッブルの軌道は地球の手前の半分が消えて両脇だけが見え、衛星が軌道の上にいないように見えた（火星のそばを回る
// フォボスの軌道や、月を回る探査機の軌跡の、天体の手前の部分も同じ）
struct OrbitFrontSeg {
    Vector3 a, b;
    Color col;
};
static std::vector<OrbitFrontSeg> g_orbitFront;
struct OrbitFront {
    struct Disc {
        V3 c;
        double r;
    };
    std::vector<Disc> discs;   // 画面で 0.5 ピクセルより大きく見える天体（カメラからの位置と半径）
    explicit OrbitFront(const App& app) {
        const Cam& c = app.cam;
        for (const Body& b : app.B) {
            // 半径は極の半径（扁平な天体の円の外の、赤道の側の大気の上で二重に描かないよう。極の側の差は 地球で 21 km）
            double r = b.d.radius * (1 - b.d.flattening);
            V3 rel = CamRel(c, b.pos);
            double L = Len(rel);
            if (!b.active || b.d.kind == KIND_PROBE || r <= 0 || L <= r || r / L * c.focal < 0.5 || Dot(rel, c.fwd) < -r) continue;
            discs.push_back({rel, r});
        }
    }
    // カメラからの位置 p が、ある天体の円に重なり、その天体の表面より手前にあるか
    bool Over(V3 p) const {
        double L = Len(p);
        if (L <= 0) return false;
        V3 d = p * (1.0 / L);
        for (const Disc& s : discs) {
            double t = Dot(s.c, d);
            if (t <= 0) continue;
            V3 e = s.c - d * t;
            double q = s.r * s.r - Dot(e, e);
            if (q > 0 && L < t - std::sqrt(q)) return true;
        }
        return false;
    }
    // 線を描き、天体の手前で天体に重なる所を描き直す分として覚える（端の片方だけが重なる線は 16 に分けて、重なる所だけ）
    void Line(Vector3 a, Vector3 b, Color col) const {
        rlColor4ub(col.r, col.g, col.b, col.a);
        rlVertex3f(a.x, a.y, a.z);
        rlVertex3f(b.x, b.y, b.z);
        if (discs.empty()) return;
        V3 A = FromF(a), B = FromF(b);
        bool oa = Over(A), ob = Over(B);
        if (oa && ob) {
            g_orbitFront.push_back({a, b, col});
            return;
        }
        if (!oa && !ob && !Over((A + B) * 0.5)) return;
        const int n = 16;
        for (int k = 0; k < n; k++) {
            V3 p = A + (B - A) * (k / (double)n), q = A + (B - A) * ((k + 1) / (double)n);
            if (Over((p + q) * 0.5)) g_orbitFront.push_back({ToF(p), ToF(q), col});
        }
    }
};
static void DrawOrbitsFront(App& app) {
    if (g_orbitFront.empty()) return;
    SetPassProjection(app.cam, 1.0, 1e11);
    rlDisableDepthTest();
    for (size_t k0 = 0; k0 < g_orbitFront.size(); k0 += 4000) {
        size_t k1 = std::min(g_orbitFront.size(), k0 + 4000);
        rlCheckRenderBatchLimit((int)(k1 - k0) * 2);
        rlBegin(RL_LINES);
        for (size_t k = k0; k < k1; k++) {
            const OrbitFrontSeg& g = g_orbitFront[k];
            rlColor4ub(g.col.r, g.col.g, g.col.b, g.col.a);
            rlVertex3f(g.a.x, g.a.y, g.a.z);
            rlVertex3f(g.b.x, g.b.y, g.b.z);
        }
        rlEnd();
    }
    rlDrawRenderBatchActive();
    rlEnableDepthTest();
    g_orbitFront.clear();
}

static void DrawOrbits(App& app) {
    g_orbitFront.clear();
    if (app.relU > 0.02) return;   // 光速に近い時は天体が光行差でずれて見え、軌道の線と合わなくなるので描かない
    const Cam& c = app.cam;
    // 地表近くでは軌道線が視界を横切って邪魔なので描かない
    for (const Body& b : app.B)
        if (Len(c.pos - b.pos) < b.d.radius * 1.3) return;
    SetPassProjection(c, 1.0, 1e11);
    rlDisableDepthTest();
    const OrbitFront front(app);
    for (size_t i = 1; i < app.B.size(); i++) {
        const Body& b = app.B[i];
        const BodyDef& d = b.d;
        if (d.star >= 0) {
            // 連星: 重心のまわりの軌道（系の中にいる時だけ）
            const NearbyStar& ns = NEARBY_STARS[d.star];
            if (ns.P <= 0 || Len(CamRel(c, b.pos)) < d.radius * 40) continue;   // 自分の軌道線が星を貫いて見えるのを防ぐ
            V3 center = StarBarycenter(ns, app.tDays);
            if (Len(CamRel(c, center)) > ns.a * ARCSEC * StarDistance(ns) * 300) continue;
            Color col = BodyColor(b, 0.8f);
            col.a = (int)i == app.target ? 150 : 70;
            rlCheckRenderBatchLimit((int)b.orbit.size() * 2);
            rlBegin(RL_LINES);
            for (size_t k = 0; k + 1 < b.orbit.size(); k++)
                front.Line(ToF(CamRel(c, center) + b.orbit[k]), ToF(CamRel(c, center) + b.orbit[k + 1]), col);
            rlEnd();
            continue;
        }
        if (d.parent < 0 || !b.active) continue;   // データの期間の外（打ち上げ前の人工衛星など）は軌道線も描かない
        // アポロ・アルテミスを追う間は、太陽を回る天体の軌道は惑星だけ（小惑星・彗星の何十本もの線が、太陽の方向に集まって月や宇宙船の後ろを横切る）
        if (app.apolloMission >= 0 && d.parent == 0 && (int)i > B_NEPTUNE) continue;
        V3 center = d.parent == 0 ? V3() : app.B[d.parent].pos;
        if (d.parent > 0 && Len(c.pos - center) > d.moonA * 60) continue;  // 衛星の軌道は近くでだけ表示
        if (Len(c.pos - b.pos) < d.radius * 40) continue;  // 自分の軌道線が天体を貫いて見えるのを防ぐ
        // 小惑星（準惑星・彗星は除く）は、名前とマーカーを出さない遠さ（1 AU より遠い。DrawMarkers）では軌道も描かず、近くでも
        // 惑星・衛星の軌道より薄く（木星の内側だけで 20 本近くあり、同じ濃さでは惑星の軌道が埋もれる）
        bool asteroid = BodyClass(app, (int)i) == BC_ASTEROID;
        if ((int)i != app.target && asteroid && Len(CamRel(c, b.pos)) > AU_KM) continue;
        Color col = BodyColor(b, 0.8f);
        col.a = (int)i == app.target ? 150 : asteroid ? 40 : (d.parent == 0 ? 70 : 55);
        rlCheckRenderBatchLimit((int)b.orbit.size() * 2);
        rlBegin(RL_LINES);
        for (size_t k = 0; k + 1 < b.orbit.size(); k++)
            front.Line(ToF(CamRel(c, center) + b.orbit[k]), ToF(CamRel(c, center) + b.orbit[k + 1]), col);
        rlEnd();
    }
    // 重力モード: これから飛ぶ軌道の予測（基準天体と一緒に動く座標で、軌道 1 周分か 30 日分。天体の位置は今のまま）
    if (app.physics && app.warpT < 0 && !app.autopilot && Len(app.ship.vel) > 1e-9) {
        double peri, apo, period;
        double T = OrbitInfo(app, &peri, &apo, &period) ? std::min(period * 1.02, 2 * 365.25 * 86400.0) : 30 * 86400.0;
        V3 r = app.ship.local, v = app.ship.vel;
        const Body& rb = app.B[app.ship.ref];
        const int N = 720, MAXSUB = 12000;
        int used = 0;
        rlCheckRenderBatchLimit(N * 2 + 2);
        rlBegin(RL_LINES);
        V3 prev = rb.pos + r;
        for (int k = 1; k <= N && used < MAXSUB; k++) {
            double left = T / N;
            while (left > 0 && used < MAXSUB) {
                double h = std::min(left, PhysicsStep(app, rb.pos + r) * 2);
                V3 a = GravityAccel(app, app.ship.ref, r);
                v += a * (h * 0.5);
                r += v * h;
                v += GravityAccel(app, app.ship.ref, r) * (h * 0.5);
                left -= h;
                used++;
            }
            bool hit = false;
            for (const Body& b : app.B)
                if (b.d.probe < 0 && b.d.apollo < 0 && Len(rb.pos + r - b.pos) < b.d.radius) hit = true;
            V3 pnt = rb.pos + r;
            unsigned char al = (unsigned char)(200 * (1.0 - 0.7 * k / N));
            front.Line(ToF(prev - c.pos), ToF(pnt - c.pos), {120, 230, 255, al});
            prev = pnt;
            if (hit) break;   // 天体に当たる所まで
        }
        rlEnd();
    }
    // 地球を回る人工衛星の軌道（今の軌道要素で 1 周分。地球の近く 10 万 km 以内でだけ）。アポロ計画・アルテミス計画を追っている間は
    // 人工衛星の軌道もほかの探査機の軌跡も描かない（名前も太陽・地球・月と宇宙船だけにしている。2026 年のアルテミス II では、
    // 地球や月を回る何十本もの線が宇宙船の後ろを横切る）
    for (size_t i = 0; i < app.B.size() && app.apolloMission < 0; i++) {
        const Body& b = app.B[i];
        if (b.d.tleN <= 0 || !b.active || Len(c.pos - app.B[B_EARTH].pos) > 1e5) continue;
        if (Len(c.pos - b.pos) < 0.1) continue;
        const int N = 180;
        double P = 1.0 / b.d.tleN;
        rlCheckRenderBatchLimit(N * 2 + 2);
        rlBegin(RL_LINES);
        const Color col = {255, 196, 120, (unsigned char)((int)i == app.target ? 150 : 60)};
        V3 prev = app.B[B_EARTH].pos + SatellitePos(b.d, app.tDays);
        for (int k = 1; k <= N; k++) {
            V3 pnt = app.B[B_EARTH].pos + SatellitePos(b.d, app.tDays + P * k / N);
            front.Line(ToF(prev - c.pos), ToF(pnt - c.pos), col);
            prev = pnt;
        }
        rlEnd();
    }
    // 探査機の軌跡（通ってきた部分は明るく、これから通る部分は暗く。ターゲット以外は控えめに）。描く範囲は ProbeSegWindow
    for (size_t i = 0; i < app.B.size(); i++) {
        const Body& b = app.B[i];
        if (b.d.probe < 0 || b.d.OwnPath() || !b.active || b.d.probe >= (int)g_probes.size() || app.apolloMission >= 0) continue;   // アポロ・アルテミスを追う間は描かない
        if (Len(c.pos - b.pos) < 0.1) continue;  // 寄り添っている時は、軌跡が視界の中央を貫くので描かない
        bool tgt = (int)i == app.target;
        if (!tgt && Len(CamRel(c, b.pos)) > AU_KM) continue;   // 名前とマーカーを出さない遠さ（1 AU より遠い。DrawMarkers）では軌跡も描かない
        auto planetAt = [&](int k) { return app.B[k].pos; };
        double helioW = ProbeHelioWindow(app, b, tgt);
        const std::vector<ProbeSeg>& segs = g_probes[b.d.probe].segs;
        for (const ProbeSeg& sg : segs) {
            double ta, tb;
            bool one;
            int si = (int)(&sg - segs.data());
            if (!ProbeSegWindow(app, b, sg, helioW, ta, tb, one)) continue;
            // 点の間を分ける数。表の探査機は、天体から見て 約 2° ごとに分ける（2 体の軌道で補う区間や、小さな軌道を数時間おきの点で
            // 持つ区間は点の間が長く、4 つでは角ばる）。ほかは 4 つ
            auto subsOf = [&](size_t j) {
                if (!one) return 4;
                auto rate = [&](size_t k) { return Len(Cross(sg.p[k], sg.v[k])) / std::max(1e-9, Dot(sg.p[k], sg.p[k])); };   // rad/日
                double a = std::max(rate(j), rate(j + 1)) * (sg.t[j + 1] - sg.t[j]);
                return (int)std::max(4.0, std::min(512.0, std::ceil(a / 0.035)));
            };
            int total = 0;
            for (size_t j = 0; j + 1 < sg.t.size(); j++)
                if (!(sg.t[j + 1] < ta || sg.t[j] > tb)) total += subsOf(j);
            rlCheckRenderBatchLimit(total * 2 + 8);
            rlBegin(RL_LINES);
            bool have = false;
            V3 prev;
            double prevT = 0;
            for (size_t j = 0; j + 1 < sg.t.size(); j++) {
                if (sg.t[j + 1] < ta || sg.t[j] > tb) continue;
                int nsub = subsOf(j);
                for (int k = 0; k < nsub; k++) {
                    double tt = std::max(ta, std::min(tb, sg.t[j] + (sg.t[j + 1] - sg.t[j]) * k / (double)nsub));
                    bool act;
                    V3 pnt = sg.body > 0 ? app.B[sg.body].pos + SegPos(sg, tt) : ProbePosAt(b.d, tt, planetAt, &act, nullptr, si);
                    if (have) {
                        unsigned char a = (unsigned char)(tgt ? (prevT <= app.tDays ? 150 : 60) : (prevT <= app.tDays ? 45 : 18));
                        front.Line(ToF(prev - c.pos), ToF(pnt - c.pos), {255, 196, 120, a});
                    }
                    prev = pnt; prevT = tt; have = true;
                }
            }
            if (have) {   // 区間の最後の点まで
                bool act;
                V3 pnt = sg.body > 0 ? app.B[sg.body].pos + SegPos(sg, tb) : ProbePosAt(b.d, tb, planetAt, &act, nullptr, si);
                front.Line(ToF(prev - c.pos), ToF(pnt - c.pos),
                           {255, 196, 120, (unsigned char)(tgt ? (prevT <= app.tDays ? 150 : 60) : (prevT <= app.tDays ? 45 : 18))});
            }
            rlEnd();
        }
        // データの終わりの後も最後の天体を回り続ける機体: 回っている軌道を前後 半周ずつ（今の天体の位置に置く）
        std::vector<V3> orb;
        std::vector<double> ots;
        if (ProbeOrbitNow(app, b, 360, orb, ots)) {
            V3 o = app.B[segs.back().body].pos - c.pos;
            rlCheckRenderBatchLimit((int)orb.size() * 2 + 2);
            rlBegin(RL_LINES);
            for (size_t k = 1; k < orb.size(); k++) {
                unsigned char a = (unsigned char)(tgt ? (ots[k] <= app.tDays ? 150 : 60) : (ots[k] <= app.tDays ? 45 : 18));
                front.Line(ToF(o + orb[k - 1]), ToF(o + orb[k]), {255, 196, 120, a});
            }
            rlEnd();
        }
    }
    rlDrawRenderBatchActive();
    rlEnableDepthTest();
}

// ターゲットのローバーが走った道（着地点からの走行の記録。地表の 3 m 上。走ってきた部分は明るく、これから走る部分は暗く）。
// 地表の上の線なので天体の後に描き、天体の向こう側（地平線の下）になる所は描かない
static void DrawRoverPath(App& app) {
    if (app.target < 0 || app.relU > 0.02) return;
    const Body& b = app.B[app.target];
    if (b.d.lander < 0 || !b.active) return;
    const LanderDef& L = LANDERS[b.d.lander];
    int k = LanderWorld(app.B, b.d.lander);
    if (k < 0 || !L.drive) return;
    const Body& w = app.B[k];
    const Cam& c = app.cam;
    double now = (app.tDays - L.t0) * 86400;
    // 点の位置（本体の座標系）は、地表の高さを決めるデータ（g_terrainGen と細かい標高の窓を使っているか）が変わった時だけ
    // 求め直す。点ごとの地表の高さ（細かい起伏の計算を含む）は重く、毎フレーム全部の点で求めると、キュリオシティ（3,874 点）
    // で 1 フレームに 約 50 ms かかっていた
    static std::vector<V3> pts;
    static std::vector<long long> key;
    int di = w.terrain >= 0 ? DetailIndex(g_terrain[w.terrain].body) : -1;
    std::vector<long long> k2 = {b.d.lander, w.terrain, (long long)g_terrainGen, di >= 0 && g_detail[di].active, di >= 0 && g_detail[di + 3].active};
    if (k2 != key || (int)pts.size() != L.nDrive) {
        key = k2;
        pts.resize(L.nDrive);
        for (int i = 0; i < L.nDrive; i++) pts[i] = LanderDriveLocal(w, L, i);
    }
    double cw = std::cos(w.spin), sw = std::sin(w.spin);
    V3 X = w.ex * cw - w.ez * sw, Z = w.ex * sw + w.ez * cw;
    SetPassProjection(c, 1e-4, 1e5);
    rlDisableDepthTest();
    rlCheckRenderBatchLimit(L.nDrive * 2 + 2);
    rlBegin(RL_LINES);
    V3 prev;
    bool prevVis = false;
    for (int i = 0; i < L.nDrive; i++) {
        V3 f = X * pts[i].x + w.pole * pts[i].y + Z * pts[i].z;
        V3 pnt = w.pos + f + Norm(f) * 0.003;
        bool vis = Dot(f, c.pos - pnt) > 0;   // 天体の手前の側
        if (i > 0 && vis && prevVis) {
            rlColor4ub(255, 196, 120, (unsigned char)(L.drive[i][0] <= now ? 200 : 70));
            Vector3 p0 = ToF(prev - c.pos), p1 = ToF(pnt - c.pos);
            rlVertex3f(p0.x, p0.y, p0.z);
            rlVertex3f(p1.x, p1.y, p1.z);
        }
        prev = pnt;
        prevVis = vis;
    }
    rlEnd();
    rlDrawRenderBatchActive();
    rlEnableDepthTest();
}

// 彗星のコマと尾。大きさと明るさは CometActivity・CometTailLength
//  - イオンの尾: 太陽と反対方向へまっすぐ伸びる青い尾
//  - ダストの尾: 公転の向きと逆側へ曲がる、幅の広い黄白色の尾
// 天体より先に加算合成で描くので、手前の天体には隠れる
static void DrawCometTails(const App& app) {
    const Cam& c = app.cam;
    SetPassProjection(c, 0.01, 1e11);
    rlDisableDepthTest();
    rlDisableBackfaceCulling();
    BeginBlendMode(BLEND_ADDITIVE);
    for (const Body& b : app.B) {
        if (!b.d.comet) continue;
        double r = Len(b.pos) / AU_KM, k = b.d.cometScale, act = CometActivity(b);
        if (act <= 0) continue;
        double len = CometTailLength(b);
        V3 anti = Norm(b.pos);                                 // 太陽と反対の向き
        int bi = (int)(&b - &app.B[0]);   // 軌跡を持つ彗星は軌跡の速度
        V3 vel = Norm(SimPlanetPos(app.B, bi, app.tDays + 0.01) - SimPlanetPos(app.B, bi, app.tDays));
        V3 lag = Norm(vel * -1.0 - anti * Dot(vel * -1.0, anti));  // 公転の後ろ側（反太陽方向に垂直な成分）
        V3 rel0 = b.pos - c.pos;

        // 中心線に沿った帯（中心が明るく縁は透明）。軌道面とそれに垂直な面の 2 枚を十字に重ね、どの向きから見ても
        // 厚みが見えるようにする（カメラに向けると、尾の近くで帯がねじれて筋になる）。w0 / w1: 根元と先端の半幅 km
        V3 normal = Norm(Cross(anti, lag));
        auto sheet = [&](auto point, int k, double w0, double w1, Vector3 col, double alpha) {
            const int N = 64;
            auto vtx = [&](V3 q, unsigned char aa) {
                rlColor4ub((unsigned char)(col.x * 255), (unsigned char)(col.y * 255), (unsigned char)(col.z * 255), aa);
                rlVertex3f((float)q.x, (float)q.y, (float)q.z);
            };
            rlBegin(RL_TRIANGLES);
            V3 pl, pc, pr;
            unsigned char pa = 0;
            for (int i = 0; i <= N; i++) {
                double u = (double)i / N;
                V3 p = point(u), t = Norm(point(std::min(1.0, u + 0.01)) - point(std::max(0.0, u - 0.01)));
                V3 side = k == 0 ? Norm(Cross(normal, t)) : normal;
                double w = (w0 + (w1 - w0) * u) * (k == 0 ? 1.0 : 0.5);
                V3 C = p - c.pos, L = C + side * w, R = C - side * w;
                unsigned char a = (unsigned char)(255 * alpha * act * std::pow(1 - u, 1.6) * std::min(1.0, u * 12));
                if (i > 0) {
                    vtx(pl, 0); vtx(pc, pa); vtx(C, a);
                    vtx(pl, 0); vtx(C, a); vtx(L, 0);
                    vtx(pc, pa); vtx(pr, 0); vtx(R, 0);
                    vtx(pc, pa); vtx(R, 0); vtx(C, a);
                }
                pl = L; pc = C; pr = R; pa = a;
            }
            rlEnd();
        };
        auto ion = [&](double u) { return b.pos + anti * (len * u); };
        auto dust = [&](double u) { return b.pos + anti * (len * 0.6 * u) + lag * (len * 0.35 * u * u); };
        for (int k = 0; k < 2; k++) {
            sheet(ion, k, 2e4, len * 0.03, Vector3{0.45f, 0.65f, 1.0f}, 0.55);
            sheet(dust, k, 4e4, len * 0.12, Vector3{1.0f, 0.88f, 0.68f}, 0.45);
        }

        // コマ: 核を中心に、カメラを向く円（中心が明るい）。円は遠くから見た時の光で、明るさは見やすく強めてある。
        // 実際のコマの面の明るさは、核から 3 万 km で核の面の明るさの数百万分の 1、500 km でも 10 万分の 1 ほど（推定。
        // テンペル第 1 彗星の Afρ を 1 m ほどとして）で、コマの中から見ても空は暗い（核のそばを通った探査機の写真でも、
        // 核のまわりの空は黒い）。
        // 円の半径の 3 倍から 1 倍まで近づく間に薄くし、円の中では描かない（中では円が画面いっぱいに広がり、空全体が
        // 灰色にかすむ）
        double comaR = 3e5 * k * act * std::min(2.0, 1.0 / r);
        double dist = Len(rel0);
        double inside = std::max(0.0, std::min(1.0, (dist / comaR - 1) / 2));
        inside = inside * inside * (3 - 2 * inside);
        V3 ax = Norm(Cross(c.fwd, c.up)), ay = c.up;
        if (Len(rel0) > 1e-9) {
            V3 vdir = Norm(rel0);
            ax = Norm(Cross(vdir, c.up));
            if (Len(Cross(vdir, c.up)) < 1e-6) ax = c.right;
            ay = Cross(ax, vdir);
        }
        const int SEG = 32;
        const double ringR[3] = {0, 0.3, 1.0};
        const double ringA[3] = {0.9, 0.35, 0};
        rlBegin(RL_TRIANGLES);
        for (int ring = 0; ring < 2; ring++)
            for (int j = 0; j < SEG; j++) {
                double a0 = 2 * PI * j / SEG, a1 = 2 * PI * (j + 1) / SEG;
                auto pt = [&](int rr, double ang) {
                    V3 q = rel0 + (ax * std::cos(ang) + ay * std::sin(ang)) * (comaR * ringR[rr]);
                    rlColor4ub(220, 235, 255, (unsigned char)(255 * ringA[rr] * act * inside));
                    rlVertex3f((float)q.x, (float)q.y, (float)q.z);
                };
                pt(ring, a0); pt(ring + 1, a0); pt(ring + 1, a1);
                pt(ring, a0); pt(ring + 1, a1); pt(ring, a1);
            }
        rlEnd();
    }
    rlDrawRenderBatchActive();
    EndBlendMode();
    rlEnableBackfaceCulling();
    rlEnableDepthTest();
}

// 埋め込みの地球データをテクスチャにする（経度方向は繰り返し、緯度方向は端で止める）
// wide: 標高が 1 m 単位で -32768 m から（地図の標高の形式 2）
// 地形の手続きの起伏に使う画像を CPU 側に持つ（n = 3: RGB, n = 2: R と A）
static void SetAux(Terrain& T, EmbeddedFile f, const char* ext, int n) {
    Image img = LoadImageFromMemory(ext, f.data, (int)f.size);
    if (!img.data) return;
    Color* px = LoadImageColors(img);
    T.aw = img.width;
    T.ah = img.height;
    T.an = n;
    T.aux.resize((size_t)T.aw * T.ah * n);
    for (size_t i = 0; i < (size_t)T.aw * T.ah; i++) {
        T.aux[i * n] = px[i].r;
        if (n == 3) T.aux[i * n + 1] = px[i].g, T.aux[i * n + 2] = px[i].b;
        else T.aux[i * n + 1] = px[i].a;
    }
    UnloadImageColors(px);
    UnloadImage(img);
}

// 標高の 1 行（経度方向に len 画素。wrap なら一周つながる）の、画素の境目で測った区間 [a, b) の平均（端の画素は掛かる割合で）
struct RowMean {
    std::vector<double> S;   // S[i]: 最初の i 画素の和
    const unsigned short* v = nullptr;
    int n = 0;
    bool wrap = false;
    void Set(const unsigned short* src, int len, bool w) {
        v = src, n = len, wrap = w;
        S.assign(len + 1, 0.0);
        for (int i = 0; i < len; i++) S[i + 1] = S[i] + src[i];
    }
    double Sum(double x) const {   // [0, x) の和
        double base = 0;
        if (wrap) {
            double k = std::floor(x / n);
            base = k * S[n], x -= k * n;
        }
        int i = std::max(0, std::min(n - 1, (int)x));
        return base + S[i] + (x - i) * v[i];
    }
    double Mean(double a, double b) const {
        if (!wrap) a = std::max(0.0, std::min((double)n, a)), b = std::max(0.0, std::min((double)n, b));
        return b > a ? (Sum(b) - Sum(a)) / (b - a) : v[std::max(0, std::min(n - 1, (int)a))];
    }
};
// 経度方向の全球の画素は、地表では緯度方向の画素の cos(緯度) 倍の幅しかない。その細かさの起伏は経度方向にしかなく、地形の
// 格子の頂点（間隔に合わせた縮小画像から引くが、縮小は緯度方向の画素で決まる）が地表を滑る時に拾ったり外したりして、極の
// 近くで地表が波打つ。各行を緯度方向の 1 画素の幅（1 / cos(緯度) 画素）で平均し、経度方向も緯度方向と同じ細かさにする
static void LowpassLonRows(std::vector<unsigned short>& v, int w, int h) {
    std::vector<unsigned short> row(w);
    RowMean m;
    for (int r = 0; r < h; r++) {
        // 極に一番近い行は一周の平均（極の高さ）。経度ごとに値が違うと、極で地表が向きによって違う高さに折れる
        double c = std::cos(PI * (0.5 - (r + 0.5) / h)), wpx = r == 0 || r == h - 1 ? w : std::min((double)w, 1.0 / std::max(c, 1e-9));
        if (wpx <= 1.0 + 1e-9) continue;
        std::copy(v.begin() + (size_t)r * w, v.begin() + (size_t)(r + 1) * w, row.begin());
        m.Set(row.data(), w, true);
        for (int i = 0; i < w; i++) v[(size_t)r * w + i] = (unsigned short)std::lround(m.Mean(i + 0.5 - wpx / 2, i + 0.5 + wpx / 2));
    }
}

// 段階的な縮小画像と、横に繰り返す設定を付ける
static Texture2D MapTexture(const Image& img) {
    Texture2D t = LoadTextureFromImage(img);
    if (!t.id) return t;
    GenTextureMipmaps(&t);
    SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
    rlTextureParameters(t.id, RL_TEXTURE_FILTER_ANISOTROPIC, 8);
    rlTextureParameters(t.id, RL_TEXTURE_WRAP_S, RL_TEXTURE_WRAP_REPEAT);
    rlTextureParameters(t.id, RL_TEXTURE_WRAP_T, RL_TEXTURE_WRAP_CLAMP);
    return t;
}

// 今の月（0 が 1 月の中ごろ。各月の画像はその月の中ごろ）: 1 年の中の位置から
static float EarthMonth(double tDays) {
    double year = 2000.0 + (tDays + 0.5) / 365.2425;
    return (float)std::fmod((year - std::floor(year)) * 12.0 - 0.5 + 12.0, 12.0);
}
static Texture2D LoadEmbeddedTexture(EmbeddedFile f, const char* ext, int terrainBody = -1, App* app = nullptr, bool wide = false) {
    Image img = LoadImageFromMemory(ext, f.data, (int)f.size);
    if (!img.data) return Texture2D{};
    if (app && terrainBody >= 0 && app->B[terrainBody].terrain < 0) {   // 標高の画像: 同じ値を CPU 側にも持つ（地球は R、月・火星は上位バイト R と下位バイト A）
        Terrain T;
        T.w = img.width;
        T.h = img.height;
        T.earth = terrainBody == B_EARTH;
        T.body = terrainBody;
        T.wide = wide;
        // RGBA の画像は画素をそのまま読む（LoadImageColors で 8192x4096 の写しを作らない。起動を速く）
        bool rgba = img.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        Color* px = rgba ? (Color*)img.data : LoadImageColors(img);
        T.v.resize((size_t)T.w * T.h);
        for (size_t k = 0; k < T.v.size(); k++) T.v[k] = T.earth ? px[k].r : (unsigned short)(px[k].r * 256 + px[k].a);
        if (!rgba) UnloadImageColors(px);
        // 地球（高さコード。海と陸の境があり平均できない）のほかは、経度方向を緯度方向と同じ細かさに平均し、GPU にも同じ値を載せる
        if (!T.earth && (rgba || img.format == PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA)) {
            LowpassLonRows(T.v, T.w, T.h);
            unsigned char* b = (unsigned char*)img.data;
            for (size_t k = 0; k < T.v.size(); k++) {
                if (rgba) b[k * 4] = (unsigned char)(T.v[k] >> 8), b[k * 4 + 3] = (unsigned char)(T.v[k] & 255);
                else b[k * 2] = (unsigned char)(T.v[k] >> 8), b[k * 2 + 1] = (unsigned char)(T.v[k] & 255);
            }
        }
        // 高さは値とともに増える（Km）ので、最も低い・高い所は値の最小・最大の所
        auto mm = std::minmax_element(T.v.begin(), T.v.end());
        T.lo = T.Km((int)(mm.first - T.v.begin()));
        T.hi = T.Km((int)(mm.second - T.v.begin()));
        Body& b = app->B[terrainBody];
        b.terrain = (int)g_terrain.size();
        g_terrainGen++;
        b.outer = std::max(b.outer, b.d.radius + T.hi);
        g_terrain.push_back(std::move(T));
        if (terrainBody == B_EARTH) BakeProbeFixed(b);   // 打ち上げの道を地表の高さで持ち上げ直す
    }
    Texture2D t = MapTexture(img);
    UnloadImage(img);
    return t;
}
static Texture2D LoadEarthClouds();   // lightning.h
// 地球の 12 か月の地表の色に、同じ並びの海氷の密接度を A として付けた画像
static Texture2D LoadEarthMonths() {
    EmbeddedFile fc = EarthMonthsJpg(), fi = EarthIcePng();
    if (!fc.data || !fi.data) return Texture2D{};
    Image c = LoadImageFromMemory(".jpg", fc.data, (int)fc.size), ice = LoadImageFromMemory(".png", fi.data, (int)fi.size);
    Texture2D t{};
    if (c.data && ice.data && ice.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
        if (ice.width != c.width || ice.height != c.height) ImageResize(&ice, c.width, c.height);   // --hq の地表の色は 2 倍
        ImageFormat(&c, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        for (size_t k = 0, n = (size_t)c.width * c.height; k < n; k++) ((unsigned char*)c.data)[k * 4 + 3] = ((unsigned char*)ice.data)[k];
        t = MapTexture(c);
    }
    UnloadImage(c);
    UnloadImage(ice);
    return t;
}

// 環の半径方向の不透明度の表。土星は観測データの画像、ほかは帯の τ から作る（細い環は画素の幅に薄めて足し、
// 遠くでは縮小画像で平均されるようにする）
static Texture2D LoadRingTexture(const RingSet& rs) {
    Texture2D t{};
    if (rs.bands.empty()) {
        EmbeddedFile f = SaturnRingsPng();
        Image img = LoadImageFromMemory(".png", f.data, (int)f.size);
        if (!img.data) return t;
        t = LoadTextureFromImage(img);
        UnloadImage(img);
        SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(t, TEXTURE_WRAP_CLAMP);
        return t;
    }
    const int N = 4096;
    std::vector<double> tau(N, 0.0);
    double px = (rs.outer - rs.inner) / N;
    for (const RingBand& b : rs.bands) {
        double a0 = b.r - b.w / 2, a1 = b.r + b.w / 2;
        int k0 = std::max(0, (int)std::floor((a0 - rs.inner) / px)), k1 = std::min(N - 1, (int)std::floor((a1 - rs.inner) / px));
        for (int k = k0; k <= k1; k++) {
            double p0 = rs.inner + k * px, p1 = p0 + px;
            double overlap = std::max(0.0, std::min(a1, p1) - std::max(a0, p0));
            tau[k] += b.tau * overlap / px;
        }
    }
    Image img = GenImageColor(N, 1, BLACK);
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_GRAYSCALE);
    unsigned char* pix = (unsigned char*)img.data;
    for (int k = 0; k < N; k++) pix[k] = (unsigned char)std::lround(255 * (1 - std::exp(-tau[k] * rs.gain)));
    t = LoadTextureFromImage(img);
    UnloadImage(img);
    GenTextureMipmaps(&t);
    SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(t, TEXTURE_WRAP_CLAMP);
    return t;
}

// 環のシェーダの値: x 表の内側 km, y 表の幅 km, z 海王星のアダムズ環の弧の位置 rad（弧が無ければ -1）
// 海王星のアダムズ環の弧の位置 rad（無ければ -1）
static float RingArc(const App& app, const RingSet& rs) {
    float arc = -1;
    if (rs.arcs) arc = (float)(std::fmod(820.1185 * app.tDays, 360.0) * DEG);   // 弧は環と同じ周期で回る（位置は目安）
    if (arc < -0.5f && rs.arcs) arc += (float)(2 * PI);
    return arc;
}
static void SetRingInfo(App& app, const RingSet& rs) {
    float info[4] = {(float)rs.inner, (float)(rs.outer - rs.inner), RingArc(app, rs), rs.thin ? 1.0f : 0.0f};
    PlanetUniform(app, app.locRingInfo, info, SHADER_UNIFORM_VEC4);
}

// 細かい標高 g_detail[k]（0 地球・1 月・2 火星）: 区画の索引を読み、窓のテクスチャを作る（ブラウザ版はファイルが届いてから）。
// "EDT1" は地球の高さコードの PNG（tools/make_earth_detail.py）、"EDT2" は 16 bit の予測の残差を deflate したもの（make_body_detail.py）。
// f2: 2 つに分けたファイルの後ろ半分（火星。両方が揃ってから読む）
static void LoadDetail(App& app, int k, EmbeddedFile f, EmbeddedFile f2 = {nullptr, 0}, bool parts2 = false) {
    DetailMap& D = g_detail[k];
    int body = k == 0 ? B_EARTH : k == 1 ? B_MOON : B_MARS;
    if (D.file || !f.data || f.size < 16 || (parts2 && !f2.data) || app.B[body].terrain < 0) return;
    int fmt = std::memcmp(f.data, "EDT1", 4) == 0 ? 1 : std::memcmp(f.data, "EDT2", 4) == 0 ? 2 : 0;
    if (!fmt) return;
    std::memcpy(&D.cols, f.data + 4, 4);
    std::memcpy(&D.rows, f.data + 8, 4);
    std::memcpy(&D.tile, f.data + 12, 4);
    int n = D.cols * D.rows;
    if (n <= 0 || D.tile <= 0 || D.cols * D.tile < DetailMap::N || D.rows * D.tile < DetailMap::N || f.size < 16 + 8 * (size_t)n) return;
    D.pos.resize(n);
    D.len.resize(n);
    for (int i = 0; i < n; i++) {
        std::memcpy(&D.pos[i], f.data + 16 + 8 * i, 4);
        std::memcpy(&D.len[i], f.data + 20 + 8 * i, 4);
        size_t a = D.pos[i], b = a + D.len[i];   // 区画は 2 つのファイルにまたがらない
        if (b > f.size + f2.size || (a < f.size && b > f.size)) return;
    }
    D.fmt = fmt;
    D.W = D.cols * D.tile;
    D.H = D.rows * D.tile;
    D.file = f.data;
    D.file2 = f2.data;
    D.split = f.size;
    D.win.assign((size_t)DetailMap::N * DetailMap::N, fmt == 1 ? 127 : 20000);
    std::vector<unsigned char> blank((size_t)DetailMap::N * DetailMap::N * fmt, 0);
    Image img = {blank.data(), DetailMap::N, DetailMap::N, 1, fmt == 1 ? PIXELFORMAT_UNCOMPRESSED_GRAYSCALE : PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA};
    app.detailTex[k] = LoadTextureFromImage(img);
    GenTextureMipmaps(&app.detailTex[k]);
    SetTextureFilter(app.detailTex[k], TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(app.detailTex[k], TEXTURE_WRAP_CLAMP);
    Terrain& T = g_terrain[app.B[body].terrain];   // 細かいデータの山頂は全球の標高より高い（細かい起伏の分も見込む）
    T.hi = k == 0 ? std::max(T.hi, 9.4) : T.hi + 1.0;
    g_terrainGen++;
    app.B[body].outer = std::max(app.B[body].outer, app.B[body].d.radius + T.hi);
    TraceLog(LOG_INFO, "DETAIL: finer elevation around the camera (%d px per degree) for %s", D.W / 360, app.B[body].d.en);
}

// 地域だけのもっと細かい標高 g_detail[k + 3]（"EDP1"。tools/make_detail_patches.py）: 地域と区画の索引を読み、窓のテクスチャを作る
static void LoadPatches(App& app, int k, EmbeddedFile f) {
    DetailMap& D = g_detail[k + 3];
    int body = k == 0 ? B_EARTH : k == 1 ? B_MOON : B_MARS;
    if (D.file || !f.data || f.size < 20 || std::memcmp(f.data, "EDP1", 4) != 0 || app.B[body].terrain < 0) return;
    int nb = 0;
    std::memcpy(&D.W, f.data + 4, 4);
    std::memcpy(&D.H, f.data + 8, 4);
    std::memcpy(&D.tile, f.data + 12, 4);
    std::memcpy(&nb, f.data + 16, 4);
    if (D.tile <= 0 || D.W % D.tile || D.H % D.tile || D.H < DetailMap::N || nb <= 0 || f.size < 20 + 16 * (size_t)nb) return;
    D.cols = D.W / D.tile;
    D.rows = D.H / D.tile;
    std::vector<DetailMap::Box> boxes;
    int n = 0;
    for (int i = 0; i < nb; i++) {
        DetailMap::Box B;
        std::memcpy(&B.c0, f.data + 20 + 16 * i, 4);
        std::memcpy(&B.r0, f.data + 24 + 16 * i, 4);
        std::memcpy(&B.cols, f.data + 28 + 16 * i, 4);
        std::memcpy(&B.rows, f.data + 32 + 16 * i, 4);
        // 地域は経度 ±180° をまたがない
        if (B.cols <= 0 || B.rows <= 0 || B.c0 < 0 || B.r0 < 0 || B.c0 + B.cols > D.cols || B.r0 + B.rows > D.rows) return;
        B.first = n;
        n += B.cols * B.rows;
        boxes.push_back(B);
    }
    size_t head = 20 + 16 * (size_t)nb;
    if (f.size < head + 8 * (size_t)n) return;
    D.pos.resize(n);
    D.len.resize(n);
    for (int i = 0; i < n; i++) {
        std::memcpy(&D.pos[i], f.data + head + 8 * i, 4);
        std::memcpy(&D.len[i], f.data + head + 4 + 8 * i, 4);
        if ((size_t)D.pos[i] + D.len[i] > f.size) return;
    }
    D.boxes = boxes;
    D.fmt = 2;
    D.file = f.data;
    D.split = f.size;
    D.win.assign((size_t)DetailMap::N * DetailMap::N, 20000);
    std::vector<unsigned char> blank((size_t)DetailMap::N * DetailMap::N * 2, 0);
    Image img = {blank.data(), DetailMap::N, DetailMap::N, 1, PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA};
    app.detailTex[k + 3] = LoadTextureFromImage(img);
    SetTextureFilter(app.detailTex[k + 3], TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(app.detailTex[k + 3], TEXTURE_WRAP_CLAMP);
    TraceLog(LOG_INFO, "DETAIL: %d regions of finer elevation (%d px per degree) for %s", nb, D.W / 360, app.B[body].d.en);
}

// 区画 i を展開する（tile x tile の値。陸の無い区画（地球）は空）
static std::vector<unsigned short> DecodeDetailTile(const DetailMap& D, int i) {
    std::vector<unsigned short> v;
    size_t n = (size_t)D.tile * D.tile;
    if (!D.len[i]) return v;
    if (D.fmt == 1) {
        Image img = LoadImageFromMemory(".png", D.Tile(i), (int)D.len[i]);
        if (img.data && img.width == D.tile && img.height == D.tile && img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE)
            v.assign((unsigned char*)img.data, (unsigned char*)img.data + n);
        UnloadImage(img);
        return v;
    }
    if (D.len[i] < 2) return v;
    int size = 0;
    unsigned char* z = DecompressData(D.Tile(i) + 2, (int)D.len[i] - 2, &size);
    if (z && (size_t)size == 2 * n) {
        v.resize(n);
        unsigned short first;
        std::memcpy(&first, D.Tile(i), 2);
        int t = D.tile;
        for (int y = 0; y < t; y++)
            for (int x = 0; x < t; x++) {
                size_t k = (size_t)y * t + x;
                int zz = z[k] << 8 | z[n + k], r = zz & 1 ? -(zz + 1) / 2 : zz / 2, p;
                if (!x && !y) p = first;
                else if (!y) p = v[k - 1];
                else if (!x) p = v[k - t];
                else {
                    int a = v[k - 1], b = v[k - t], c = v[k - t - 1];
                    p = std::max(std::min(a, b), std::min(std::max(a, b), a + b - c));   // 3 つの中央値
                }
                v[k] = (unsigned short)(p + r);
            }
    }
    if (z) MemFree(z);
    return v;
}

// 極の細かい標高（g_polar。"EPS2"。tools/make_polar_detail.py）: 区画をすべて展開し、GPU にも全体を載せる（texture6）
struct PolarFile {
    const char* name;
    EmbeddedFile (*file)();
    int body;
    const char* label;
};
static const PolarFile POLAR_FILES[4] = {{"moon_south.bin", MoonSouthBin, B_MOON, "Moon's south pole"},
                                         {"moon_north.bin", MoonNorthBin, B_MOON, "Moon's north pole"},
                                         {"mars_south.bin", MarsSouthBin, B_MARS, "Mars's south pole"},
                                         {"mars_north.bin", MarsNorthBin, B_MARS, "Mars's north pole"}};
// 展開の途中（PolarStep で少しずつ進める。ブラウザ版は 1 フレームに数 ms ずつ）
struct PolarBuild {
    DetailMap D;   // 区画の展開は細かい標高と同じ
    int n = 0, pole = 0, levels = 0;
    float scaleM = 0, radiusKm = 0;
    int tiles = 0, next = 0;            // 区画の数と、次に展開する区画
    std::vector<unsigned short> v;
    std::vector<unsigned> lv, half;     // 作っている縮小の段の値と、その次の段
    int m = 0, row = 0;                 // 作っている段の一辺と、次の行
    std::vector<unsigned char> px;      // GPU に載せる画素（すべての縮小の段）
    bool done = false, ok = true;
    double work = 0;                    // かかった時間 s（ログ用）
    int steps = 0;                      // PolarStep を呼んだ回数
};
// 見出しと索引を読む
static bool PolarOpen(EmbeddedFile f, PolarBuild& b) {
    if (!f.data || f.size < 24 || std::memcmp(f.data, "EPS2", 4) != 0) return false;
    int tile = 0;
    std::memcpy(&b.n, f.data + 4, 4);
    std::memcpy(&tile, f.data + 8, 4);
    std::memcpy(&b.scaleM, f.data + 12, 4);
    std::memcpy(&b.radiusKm, f.data + 16, 4);
    std::memcpy(&b.pole, f.data + 20, 4);
    if (b.n <= 0 || tile <= 0 || b.n % tile || b.scaleM <= 0 || b.radiusKm <= 0 || (b.pole != 1 && b.pole != -1)) return false;
    int cols = b.n / tile;
    DetailMap& D = b.D;
    D.fmt = 2;
    D.tile = tile;
    D.file = f.data;
    D.split = f.size;
    D.pos.resize((size_t)cols * cols);
    D.len.resize((size_t)cols * cols);
    if (f.size < 24 + 8 * D.pos.size()) return false;
    for (size_t i = 0; i < D.pos.size(); i++) {
        std::memcpy(&D.pos[i], f.data + 24 + 8 * i, 4);
        std::memcpy(&D.len[i], f.data + 28 + 8 * i, 4);
        if ((size_t)D.pos[i] + D.len[i] > f.size) return false;
    }
    b.tiles = cols * cols;
    b.v.resize((size_t)b.n * b.n);
    b.px.reserve((size_t)b.n * b.n * 8 / 3 + 64);
    return true;
}
// 区画の展開と縮小画像を budget 秒ほど進める（0 以下は最後まで）。GPU には触らない（別のスレッドでも作れる）
static void PolarStep(PolarBuild& b, double budget) {
    auto t0 = std::chrono::steady_clock::now();
    auto elapsed = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); };
    auto over = [&] { return budget > 0 && elapsed() > budget; };
    struct Count {   // 抜ける時に時間を足す
        PolarBuild& b;
        decltype(elapsed)& e;
        ~Count() { b.work += e(); b.steps++; }
    } count{b, elapsed};
    const int tile = b.D.tile, cols = b.n / tile;
    while (!b.done && !over()) {
        if (b.next < b.tiles) {   // 区画を 1 つ展開する
            int r = b.next / cols, c = b.next % cols;
            std::vector<unsigned short> t = DecodeDetailTile(b.D, b.next);
            if (t.size() != (size_t)tile * tile) {
                b.ok = false;
                b.done = true;
                return;
            }
            for (int y = 0; y < tile; y++) std::memcpy(&b.v[(size_t)(r * tile + y) * b.n + c * tile], &t[(size_t)y * tile], tile * sizeof(unsigned short));
            if (++b.next == b.tiles) {
                b.lv.assign(b.v.begin(), b.v.end());
                b.m = b.n;
                b.row = 0;
                b.half.assign((size_t)(b.m / 2) * (b.m / 2), 0);
            }
            continue;
        }
        // 16 bit の値は上位・下位バイトに分けて載せるので、縮小画像は値のまま 2x2 を平均して作る（細かい標高の窓と同じ）。
        // 一辺が奇数の段は、最後の行・列を捨てる。64 行ずつ進める
        const int m = b.m, h = m / 2;
        for (int y = b.row; y < std::min(b.row + 64, m); y++) {
            for (int x = 0; x < m; x++) {
                unsigned u = b.lv[(size_t)y * m + x];
                b.px.push_back((unsigned char)(u >> 8));
                b.px.push_back((unsigned char)(u & 255));
            }
            if ((y & 1) && y / 2 < h)
                for (int x = 0; x < h; x++) {
                    size_t a = (size_t)(y - 1) * m + 2 * x;
                    b.half[(size_t)(y / 2) * h + x] = (b.lv[a] + b.lv[a + 1] + b.lv[a + m] + b.lv[a + m + 1] + 2) / 4;
                }
        }
        b.row = std::min(b.row + 64, m);
        if (b.row < m) continue;
        b.levels++;
        if (m == 1) {
            b.done = true;
            b.lv.clear();
            b.half.clear();
            break;
        }
        b.lv.swap(b.half);
        b.m = h;
        b.row = 0;
        b.half.assign((size_t)(h / 2) * (h / 2), 0);
    }
}
// GPU に載せて使い始める
static void ApplyPolar(App& app, int i, PolarBuild& b) {
    Image img = {b.px.data(), b.n, b.n, b.levels, PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA};
    app.polarTex[i] = LoadTextureFromImage(img);
    if (!app.polarTex[i].id) return;
    SetTextureFilter(app.polarTex[i], TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(app.polarTex[i], TEXTURE_WRAP_CLAMP);
    PolarMap& Q = g_polar[i];
    Q.n = b.n;
    Q.pole = b.pole;
    Q.scale = b.scaleM / (b.radiusKm * 1000.0);
    Q.v.swap(b.v);
    g_terrainGen++;
    TraceLog(LOG_INFO, "DETAIL: %s %dx%d (%.0f m per pixel, built in %.2f s over %d steps)", POLAR_FILES[i].label, b.n, b.n, b.scaleM,
             b.work, b.steps);
}
// apply で地表の高さが変わる時（細かい標高を後から使い始める。全球の標高との差は数百 m）、地表の近く（高度 100 km まで）に
// いる自機は地表からの高さを保つ（降りた所で読み込みが終わっても、浮いたり埋まったりしない）
template <class F>
static void KeepAltitude(App& app, int bi, F apply) {
    if (app.placed.ref == bi && PlacedUnmoved(app)) {   // 共有リンクなどで置いた所は、高度ではなく位置を保つ（HoldPlaced）
        apply();
        return;
    }
    const Body& body = app.B[bi];
    V3 rel = ShipWorld(app) - body.pos;
    double d = Len(rel);
    V3 dir = rel * (1.0 / d);
    double r0 = SurfaceRadius(body, dir);
    apply();
    if (d - r0 < 100) SetShipWorld(app, body.pos + dir * (d + SurfaceRadius(body, dir) - r0));
}
static void ApplyPolarKeepAltitude(App& app, int i, PolarBuild& b) {
    KeepAltitude(app, POLAR_FILES[i].body, [&] { ApplyPolar(app, i, b); });
}
// 極の細かい標高: デスクトップ版は起動時に 4 つとも、ブラウザ版はその天体の半径の 8 倍（立体の地形を描く距離）より近く、
// その極の側の半球に来た時に取得して読み込む。展開に約 0.3 秒かかるので、デスクトップ版は別のスレッドで作り、できたら使い始める
// （起動を待たせない）。画面の保存（--shot）はその場で作り、ブラウザ版（スレッドを使わない）は 1 フレームに 6 ms か、前の
// フレームにかかった時間の 1/4 の長いほうずつ進める（遅い環境でも何秒かで終わる）
static std::future<PolarBuild> g_polarJob[4];
static PolarBuild g_polarStep[4];
static bool g_polarStepping[4], g_polarStarted[4];   // 少しずつ作っている / 作り始めた（失敗しても、もう読まない）
static void UpdatePolarMaps(App& app) {
    for (int i = 0; i < 4; i++) {
        if (g_polarJob[i].valid()) {
            if (g_polarJob[i].wait_for(std::chrono::seconds(0)) != std::future_status::ready) continue;
            PolarBuild b = g_polarJob[i].get();
            if (b.ok) ApplyPolarKeepAltitude(app, i, b);
            continue;
        }
        if (g_polarStepping[i]) {
            PolarStep(g_polarStep[i], std::max(0.006, 0.25 * GetFrameTime()));
            if (!g_polarStep[i].done) continue;
            if (g_polarStep[i].ok) ApplyPolarKeepAltitude(app, i, g_polarStep[i]);
            g_polarStep[i] = PolarBuild();
            g_polarStepping[i] = false;
            continue;
        }
        if (g_polarStarted[i]) continue;
        const PolarFile& P = POLAR_FILES[i];
        const Body& b = app.B[P.body];
        bool global = P.body == B_MOON ? app.moonTex : b.map >= 0 && !app.maps.empty();   // 全球の標高が読めている
        if (b.terrain < 0 || !global) continue;
#if defined(__EMSCRIPTEN__)
        V3 rel = ShipWorld(app) - b.pos;
        if (Len(rel) > b.d.radius * 8 || (Dot(rel, b.pole) > 0) != (i % 2 == 1)) continue;
        RequestAsset(P.name);
#endif
        EmbeddedFile f = P.file();
        PolarBuild pb;
        if (!f.data) continue;
        g_polarStarted[i] = true;
        if (!PolarOpen(f, pb)) {
            TraceLog(LOG_WARNING, "DETAIL: %s is unreadable", P.name);
            continue;
        }
#if defined(__EMSCRIPTEN__)
        g_polarStep[i] = std::move(pb);
        g_polarStepping[i] = true;
#else
        if (app.shotMode) {
            PolarStep(pb, 0);
            if (pb.ok) ApplyPolarKeepAltitude(app, i, pb);
        } else {
            g_polarJob[i] = std::async(std::launch::async, [pb = std::move(pb)]() mutable {
                PolarStep(pb, 0);
                return std::move(pb);
            });
        }
#endif
    }
}

#if defined(__EMSCRIPTEN__)
// ブラウザ版: 月・火星の細かい標高（全球の細かい標高と地域だけのもの）は、その天体の半径の 8 倍より近づいた時に取得する
// （起動後に裏で読むデータを減らす。届いたら RefreshDeferredAssets で読む）。極のものは UpdatePolarMaps
static void RequestNearbyDetail(App& app) {
    static const struct {
        int body;
        const char* files[3];
    } R[2] = {{B_MOON, {"moon_detail.bin", "moon_patches.bin", nullptr}}, {B_MARS, {"mars_detail.bin", "mars_detail2.bin", "mars_patches.bin"}}};
    for (const auto& r : R)
        if (Len(ShipWorld(app) - app.B[r.body].pos) < app.B[r.body].d.radius * 8)
            for (const char* f : r.files)
                if (f) RequestAsset(f);
    // アポロ・アルテミスを追う間は、月へ向かう所（地球から 2 万 km。地球を回るだけの 7・9 号は 500 km まで）で月の細かい標高を、
    // 月の半径の 40 倍（約 7 万 km）まで来たら、これから 2 日の間に最も近づく所（月の半径の 8 倍より近い時）の側の極の細かい
    // 標高を先に取得しておく（月に着いた時には届いているように。合わせて約 4 千万バイト。使い始めるのは近づいてから）
    if (app.apolloMission >= 0 && app.voyProbe >= 0) {
        const Body& moon = app.B[B_MOON];
        V3 ship = ShipWorld(app);
        if (Len(ship - app.B[B_EARTH].pos) > 20000)
            for (const char* f : R[0].files)
                if (f) RequestAsset(f);
        static int polarFor = -1;   // 極を選んだ飛行（1 つの飛行で 1 回だけ選ぶ）
        if (Len(ship - moon.pos) < moon.d.radius * 40 && polarFor != app.apolloMission) {
            polarFor = app.apolloMission;
            double best = 1e30;
            V3 at;
            for (int k = 0; k <= 288; k++) {   // 10 分ごと
                double t = app.tDays + k / 144.0;
                V3 r = PosAt(app.B, app.voyProbe, t) - PosAt(app.B, B_MOON, t);
                if (Len(r) < best) best = Len(r), at = r;
            }
            if (best < moon.d.radius * 8) RequestAsset(POLAR_FILES[Dot(at, moon.pole) > 0 ? 1 : 0].name);
        }
    }
}
#endif

// 組み立てた窓（UpdateDetail）: 窓の位置と値、GPU に載せる画素（16 bit の値はすべての縮小の段も）
struct DetailBuild {
    int x0 = 0, y0 = 0, box = -1, levels = 0;
    double sx = 1;
    std::vector<unsigned short> win;
    std::vector<unsigned char> px;
    // 組み立ての途中（BuildDetailStep で少しずつ進める。ブラウザ版）: 次の窓の行、作っている縮小の段の値・その次の段・一辺・次の行
    int row = 0;
    std::vector<unsigned> lv, half;
    int m = 0, mrow = 0;
    bool done = false;
};
// 展開した区画（最近使ったものだけ残す。細かい標高ごと）。同じ細かい標高の組み立ては同時に 1 つだけ
static std::map<int, std::vector<unsigned short>> g_detailTiles[6];
static std::map<int, unsigned> g_detailUsed[6];
static unsigned g_detailStamp[6];
// 窓 b（x0・y0・box・sx を決めたもの）の値を区画から組み立てる。budget 秒ほど進める（0 以下は最後まで）。
// GPU には触らない（別のスレッドでも組み立てられる）
static void BuildDetailStep(const DetailMap& D, int k, DetailBuild& b, double budget) {
    const int N = DetailMap::N;
    const int x0 = b.x0, y0 = b.y0, box = b.box;
    const double sx = b.sx;
    const bool polar = sx > 1;
    auto t0 = std::chrono::steady_clock::now();
    auto over = [&] { return budget > 0 && std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() > budget; };
    unsigned& stamp = g_detailStamp[k];
    std::map<int, std::vector<unsigned short>>& cache = g_detailTiles[k];
    std::map<int, unsigned>& used = g_detailUsed[k];
    if (b.done) return;
    if (b.win.empty()) {
        b.win.assign((size_t)N * N, 0);
        stamp++;
    }
    bool stalled = false;   // 時間が来て展開しなかった区画がある（その行は次に組み直す）
    auto tileData = [&](int i) -> const unsigned short* {
        used[i] = stamp;
        auto it = cache.find(i);
        if (it == cache.end()) {
            if (stalled || over()) {
                stalled = true;
                return nullptr;
            }
            it = cache.emplace(i, DecodeDetailTile(D, i)).first;
        }
        return it->second.empty() ? nullptr : it->second.data();
    };
    unsigned short sea = D.fmt == 1 ? 127 : 20000;   // 地球の陸の無い区画は海面
    if (box >= 0) {
        const DetailMap::Box& B = D.boxes[box];
        int bx0 = B.c0 * D.tile, by0 = B.r0 * D.tile, bw = B.cols * D.tile, bh = B.rows * D.tile;
        for (; b.row < N && !over(); b.row++) {
            const int j = b.row;
            int gy = std::max(0, std::min(bh - 1, y0 + j - by0)), tr = gy / D.tile, py = gy % D.tile;
            unsigned short* row = &b.win[(size_t)j * N];
            for (int i = 0; i < N;) {
                int dx = x0 + i - bx0;
                dx -= D.W * (int)std::floor((double)dx / D.W + 0.5);
                int gx = std::max(0, std::min(bw - 1, dx)), tc = gx / D.tile, px = gx % D.tile;
                int run = dx < 0 || dx >= bw ? 1 : std::min(N - i, D.tile - px);
                const unsigned short* t = tileData(B.first + tr * B.cols + tc);
                if (!t) std::fill(row + i, row + i + run, sea);
                else if (run == 1) row[i] = t[(size_t)py * D.tile + px];
                else std::memcpy(row + i, t + (size_t)py * D.tile + px, run * sizeof(unsigned short));
                i += run;
            }
            if (stalled) return;
        }
    } else {
        // 全球の行 gy の、経度の画素 xs から n 画素（一周つながる）
        auto readRow = [&](int gy, int xs, int n, unsigned short* out) {
            int tr = gy / D.tile, py = gy % D.tile;
            for (int i = 0; i < n;) {
                int gx = ((xs + i) % D.W + D.W) % D.W, tc = gx / D.tile, px = gx % D.tile;
                int run = std::min(n - i, D.tile - px);
                const unsigned short* t = tileData(tr * D.cols + tc);
                if (t) std::memcpy(out + i, t + (size_t)py * D.tile + px, run * sizeof(unsigned short));
                else std::fill(out + i, out + i + run, sea);
                i += run;
            }
        };
        std::vector<unsigned short> src;
        RowMean m;
        for (; b.row < N && !over(); b.row++) {
            const int j = b.row;
            int gy = y0 + j;
            unsigned short* row = &b.win[(size_t)j * N];
            // 経度方向は緯度方向の 1 画素の幅（1 / cos(緯度) 画素。極の窓では窓の 1 画素の幅と大きい方）で平均する（LowpassLonRows）。
            // 地球は高さコード（海と陸の境があり平均できない）なのでそのまま
            double c = std::cos(PI * (0.5 - (gy + 0.5) / D.H));
            double wpx = D.fmt == 1 ? 1.0 : gy == 0 || gy == D.H - 1 ? D.W : std::min((double)D.W, std::max(sx, 1.0 / std::max(c, 1e-9)));
            if (wpx <= 1.0 + 1e-9) {
                readRow(gy, x0, N, row);
                if (stalled) return;
                continue;
            }
            // 窓の外の左右も平均に入れる（極の窓は一周。普通の窓は両側を全球の画素の数まで）
            int pad = polar ? 0 : (int)std::min(std::ceil(wpx / 2) + 1, (D.W - N) / 2.0);
            int n = polar ? D.W : N + 2 * pad;
            src.resize(n);
            readRow(gy, x0 - pad, n, src.data());
            if (stalled) return;
            m.Set(src.data(), n, polar);
            for (int i = 0; i < N; i++) {
                double ctr = pad + (i + 0.5) * sx;
                row[i] = (unsigned short)std::lround(m.Mean(ctr - wpx / 2, ctr + wpx / 2));
            }
        }
    }
    if (b.row < N) return;
    if (b.m == 0) {
        for (auto it = used.begin(); it != used.end();) {   // 今の窓で使わなかった区画は、多ければ捨てる
            if (cache.size() > 48 && it->second != stamp) {
                cache.erase(it->first);
                it = used.erase(it);
            } else ++it;
        }
        if (D.fmt == 1) {
            b.px.assign(b.win.begin(), b.win.end());
            b.done = true;
            return;
        }
        b.lv.assign(b.win.begin(), b.win.end());
        b.m = N;
        b.half.assign((size_t)(N / 2) * (N / 2), 0);
        b.px.reserve((size_t)N * N * 8 / 3 + 64);
    }
    // 16 bit の値は上位・下位バイトに分けて載せるので、縮小画像は GPU に作らせず（バイトごとに丸めると上位バイトの丸めで
    // 最大 64 m ずれる）、値のまま 2x2 を平均して作り、すべての段をまとめて載せ直す。64 行ずつ進める
    while (!over()) {
        const int m = b.m, h = m / 2;
        for (int y = b.mrow; y < std::min(b.mrow + 64, m); y++) {
            for (int x = 0; x < m; x++) {
                unsigned u = b.lv[(size_t)y * m + x];
                b.px.push_back((unsigned char)(u >> 8));
                b.px.push_back((unsigned char)(u & 255));
            }
            if (y & 1)
                for (int x = 0; x < h; x++) {
                    size_t a = (size_t)(y - 1) * m + 2 * x;
                    b.half[(size_t)(y / 2) * h + x] = (b.lv[a] + b.lv[a + 1] + b.lv[a + m] + b.lv[a + m + 1] + 2) / 4;
                }
        }
        b.mrow = std::min(b.mrow + 64, m);
        if (b.mrow < m) continue;
        b.levels++;
        if (m == 1) {
            b.done = true;
            b.lv.clear();
            b.half.clear();
            return;
        }
        b.lv.swap(b.half);
        b.m = h;
        b.mrow = 0;
        b.half.assign((size_t)(h / 2) * (h / 2), 0);
    }
}
static void BuildDetail(const DetailMap& D, int k, DetailBuild& b) { BuildDetailStep(D, k, b, 0); }

#if !defined(__EMSCRIPTEN__)
// n 個の仕事 fn(i) を CPU のすべてのコアで分けて進める
template <class F>
static void ParallelFor(int n, F fn) {
    int nt = std::max(1, std::min(n, (int)std::thread::hardware_concurrency()));
    std::atomic<int> next{0};
    auto work = [&] {
        for (int i; (i = next.fetch_add(1)) < n;) fn(i);
    };
    std::vector<std::thread> th;
    for (int t = 1; t < nt; t++) th.emplace_back(work);
    work();
    for (std::thread& t : th) t.join();
}
// BuildDetail と同じ窓（値・GPU に載せる画素とも 1 ビットも違わない）を、すべてのコアで組み立てる。画面を止めて組み立てる時
// （窓が無い時と画面の保存）に使う。使う区画を先に数えてまとめて展開し、窓の行・縮小の段の行を分けて作る
static void BuildDetailParallel(const DetailMap& D, int k, DetailBuild& b) {
    const int N = DetailMap::N;
    const int x0 = b.x0, y0 = b.y0, box = b.box;
    const double sx = b.sx;
    const bool polar = sx > 1;
    unsigned& stamp = g_detailStamp[k];
    std::map<int, std::vector<unsigned short>>& cache = g_detailTiles[k];
    std::map<int, unsigned>& used = g_detailUsed[k];
    b.win.assign((size_t)N * N, 0);
    stamp++;
    const unsigned short sea = D.fmt == 1 ? 127 : 20000;   // 地球の陸の無い区画は海面
    // 窓の行 j が読む画素の並び: fn(区画, 行の中の位置, 区画の中の位置, 画素数)。BuildDetailStep の読み方と同じ
    struct Span { int gy, xs, n, pad; double wpx; };
    auto span = [&](int j) {   // 全球の窓の行 j
        Span r;
        r.gy = y0 + j;
        double c = std::cos(PI * (0.5 - (r.gy + 0.5) / D.H));
        r.wpx = D.fmt == 1 ? 1.0 : r.gy == 0 || r.gy == D.H - 1 ? D.W : std::min((double)D.W, std::max(sx, 1.0 / std::max(c, 1e-9)));
        if (r.wpx <= 1.0 + 1e-9) {
            r.pad = 0, r.xs = x0, r.n = N;
        } else {
            r.pad = polar ? 0 : (int)std::min(std::ceil(r.wpx / 2) + 1, (D.W - N) / 2.0);
            r.n = polar ? D.W : N + 2 * r.pad;
            r.xs = x0 - r.pad;
        }
        return r;
    };
    auto runs = [&](int j, auto fn) {
        if (box >= 0) {
            const DetailMap::Box& B = D.boxes[box];
            int bx0 = B.c0 * D.tile, by0 = B.r0 * D.tile, bw = B.cols * D.tile, bh = B.rows * D.tile;
            int gy = std::max(0, std::min(bh - 1, y0 + j - by0)), tr = gy / D.tile, py = gy % D.tile;
            for (int i = 0; i < N;) {
                int dx = x0 + i - bx0;
                dx -= D.W * (int)std::floor((double)dx / D.W + 0.5);
                int gx = std::max(0, std::min(bw - 1, dx)), tc = gx / D.tile, px = gx % D.tile;
                int run = dx < 0 || dx >= bw ? 1 : std::min(N - i, D.tile - px);
                fn(B.first + tr * B.cols + tc, i, py * D.tile + px, run);
                i += run;
            }
            return;
        }
        Span r = span(j);
        int tr = r.gy / D.tile, py = r.gy % D.tile;
        for (int i = 0; i < r.n;) {
            int gx = ((r.xs + i) % D.W + D.W) % D.W, tc = gx / D.tile, px = gx % D.tile;
            int run = std::min(r.n - i, D.tile - px);
            fn(tr * D.cols + tc, i, py * D.tile + px, run);
            i += run;
        }
    };
    // 使う区画（同じ区画を「最近使った」にする）と、まだ展開していない区画を、まとめて展開する
    std::vector<char> need(D.pos.size(), 0);
    for (int j = 0; j < N; j++) runs(j, [&](int t, int, int, int) { need[t] = 1; });
    std::vector<int> todo;
    for (int t = 0; t < (int)need.size(); t++)
        if (need[t]) {
            used[t] = stamp;
            if (!cache.count(t)) todo.push_back(t);
        }
    std::vector<std::vector<unsigned short>> dec(todo.size());
    ParallelFor((int)todo.size(), [&](int a) { dec[a] = DecodeDetailTile(D, todo[a]); });
    for (size_t a = 0; a < todo.size(); a++) cache.emplace(todo[a], std::move(dec[a]));
    auto tileData = [&](int t) -> const unsigned short* {   // ここから先は読むだけ（別々のスレッドから）
        const std::vector<unsigned short>& v = cache.find(t)->second;
        return v.empty() ? nullptr : v.data();
    };
    // 窓の行（64 行ずつ）
    ParallelFor(N / 64, [&](int part) {
        std::vector<unsigned short> src;
        RowMean m;
        for (int j = part * 64; j < part * 64 + 64; j++) {
            unsigned short* row = &b.win[(size_t)j * N];
            Span r = box >= 0 ? Span{} : span(j);
            bool direct = box >= 0 || r.wpx <= 1.0 + 1e-9;
            unsigned short* out = row;
            if (!direct) {
                src.resize(r.n);
                out = src.data();
            }
            runs(j, [&](int t, int i, int off, int run) {
                const unsigned short* p = tileData(t);
                if (!p) std::fill(out + i, out + i + run, sea);
                else std::memcpy(out + i, p + off, run * sizeof(unsigned short));
            });
            if (direct) continue;
            m.Set(src.data(), r.n, polar);
            for (int i = 0; i < N; i++) {
                double ctr = r.pad + (i + 0.5) * sx;
                row[i] = (unsigned short)std::lround(m.Mean(ctr - r.wpx / 2, ctr + r.wpx / 2));
            }
        }
    });
    for (auto it = used.begin(); it != used.end();) {   // 今の窓で使わなかった区画は、多ければ捨てる
        if (cache.size() > 48 && it->second != stamp) {
            cache.erase(it->first);
            it = used.erase(it);
        } else ++it;
    }
    b.row = N;
    b.done = true;
    if (D.fmt == 1) {
        b.px.assign(b.win.begin(), b.win.end());
        return;
    }
    // 縮小の段（BuildDetailStep と同じく、値のまま 2x2 を平均。上位・下位バイトに分けて、すべての段を続けて並べる）
    size_t total = 0;
    for (int m = N; m >= 1; m /= 2) total += (size_t)m * m * 2;
    b.px.resize(total);
    std::vector<unsigned> lv(b.win.begin(), b.win.end()), half;
    size_t at = 0;
    b.levels = 0;
    for (int m = N;; m /= 2) {
        const int h = m / 2;
        half.assign((size_t)h * h, 0);
        unsigned char* dst = b.px.data() + at;
        ParallelFor((m + 63) / 64, [&](int part) {
            for (int y = part * 64; y < std::min(part * 64 + 64, m); y++) {
                for (int x = 0; x < m; x++) {
                    unsigned u = lv[(size_t)y * m + x];
                    dst[2 * ((size_t)y * m + x)] = (unsigned char)(u >> 8);
                    dst[2 * ((size_t)y * m + x) + 1] = (unsigned char)(u & 255);
                }
                if (y & 1)
                    for (int x = 0; x < h; x++) {
                        size_t a = (size_t)(y - 1) * m + 2 * x;
                        half[(size_t)(y / 2) * h + x] = (lv[a] + lv[a + 1] + lv[a + m] + lv[a + m + 1] + 2) / 4;
                    }
            }
        });
        at += (size_t)m * m * 2;
        b.levels++;
        if (m == 1) break;
        lv.swap(half);
    }
}
#endif
// 組み立てた窓を使い始める（高度・衝突の計算と GPU）
static void ApplyDetail(App& app, int k, DetailBuild& b) {
    DetailMap& D = g_detail[k];
    const int N = DetailMap::N;
    D.win.swap(b.win);
    g_terrainGen++;
    D.x0 = b.x0;
    D.y0 = b.y0;
    D.sx = b.sx;
    D.box = b.box;
    D.active = D.built = true;
    if (D.fmt == 1) {
        UpdateTexture(app.detailTex[k], b.px.data());
        GenTextureMipmaps(&app.detailTex[k]);
        return;
    }
    UnloadTexture(app.detailTex[k]);
    Image img = {b.px.data(), N, N, b.levels, PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA};
    app.detailTex[k] = LoadTextureFromImage(img);
    SetTextureFilter(app.detailTex[k], TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(app.detailTex[k], TEXTURE_WRAP_CLAMP);
    if (D.sx > 1) rlTextureParameters(app.detailTex[k].id, RL_TEXTURE_WRAP_S, RL_TEXTURE_WRAP_REPEAT);   // 極の窓は経度方向に一周する
}

// 窓をカメラの真下（緯度 lat・経度 lon rad）に合わせる。中心から窓の 1/4 以上ずれたら区画から組み直して GPU に載せる。
// 地域だけのもの（boxes）は、カメラに一番近い地域が窓の半分より近い時だけ、その地域の窓を作る（地域の外の画素は
// 地域の縁の値で埋める。重みは 0）。組み直し（約 0.1 秒、極の窓に切り替える時は 0.2〜0.4 秒）は、窓がある間は別のスレッドで
// 進め、できるまで今の窓を使う（画面が止まらない）。窓が無い時（地表に降りた時など）と画面の保存（--shot）では、その場で
// すべてのコアで組み立てる（保存する画面を毎回同じにする。止まるのは 約 0.03〜0.04 秒。結果は 1 つのスレッドで組み立てた時と
// 同じ）。離れて使わずにいた窓は残しておき、戻った所がその窓で足りれば組み立て直さずに使う。ブラウザ版はスレッドを使わず、窓が無い時も含めて 1 フレームに 6 ms か、前の
// フレームにかかった時間の 1/4 の長いほうずつ組み立てる（極の標高と同じ。窓が無かった時は、できるまで全球の標高を使い、
// 使い始める時に地表の近くの自機の高さを保つ）
static std::future<DetailBuild> g_detailJobs[6];
#if defined(__EMSCRIPTEN__)
static DetailBuild g_detailStep[6];
static bool g_detailStepping[6];
#endif
static void UpdateDetail(App& app, int k, double lat, double lon) {
    DetailMap& D = g_detail[k];
    const int N = DetailMap::N;
    if (!D.file || !app.detailTex[k].id) return;
    std::future<DetailBuild>& job = g_detailJobs[k];
    if (job.valid()) {   // 組み立て中の窓: できていれば使い始める。窓が無ければ待つ
        if (D.active && job.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
        DetailBuild b = job.get();
        ApplyDetail(app, k, b);
    }
#if defined(__EMSCRIPTEN__)
    if (g_detailStepping[k]) {   // 少しずつ組み立てている窓: 今のフレームの分だけ進める
        BuildDetailStep(D, k, g_detailStep[k], std::max(0.006, 0.25 * GetFrameTime()));
        if (!g_detailStep[k].done) return;
        if (D.active) ApplyDetail(app, k, g_detailStep[k]);
        else KeepAltitude(app, k % 3 == 0 ? B_EARTH : k % 3 == 1 ? B_MOON : B_MARS, [&] { ApplyDetail(app, k, g_detailStep[k]); });
        g_detailStep[k] = DetailBuild();
        g_detailStepping[k] = false;
    }
#endif
    double cx = (lon / (2 * PI) + 0.5) * D.W - 0.5, cy = (0.5 - lat / PI) * D.H - 0.5;
    int box = -1;
    if (!D.boxes.empty()) {
        double best = 1e30;
        for (size_t i = 0; i < D.boxes.size(); i++) {
            const DetailMap::Box& B = D.boxes[i];
            double bx = cx - B.c0 * D.tile;
            bx -= D.W * std::floor(bx / D.W + 0.5);
            double ex = std::max({0.0, -bx, bx - B.cols * D.tile}), ey = std::max({0.0, B.r0 * D.tile - cy, cy - (B.r0 + B.rows) * D.tile});
            if (std::max(ex, ey) < best) best = std::max(ex, ey), box = (int)i;
        }
        if (best > N / 2) {
            D.active = false;
            return;
        }
    }
    // 極の窓: 経度方向の全球の画素が地表で緯度方向の N / W 倍より細かい所（月は緯度 69° より極側、火星は 80°）では、窓の
    // 1 画素に経度方向の W / N 画素をまとめて、窓が経度 360° を覆うようにする（細かさは緯度方向の 1 画素以上のまま）。経度
    // 128°（月）ほどの窓では、極のそばで自機の周りの半分以上が窓の外（粗い全球の標高）になる。境目で組み直しを繰り返さない
    // よう、入る・出る緯度を 0.5° ずつずらす
    bool polar = false;
    if (D.boxes.empty() && D.fmt == 2) {
        double th = std::acos(std::min(1.0, (double)N / D.W)) + (D.active && D.sx > 1 ? -0.5 : 0.5) * DEG;
        polar = std::fabs(lat) > th;
    }
    double sx = polar ? (double)D.W / N : 1.0;
    int x0 = polar ? 0 : (int)std::lround(cx - N / 2);
    int y0 = std::max(0, std::min(D.H - N, (int)std::lround(cy - N / 2)));
    x0 = ((x0 % D.W) + D.W) % D.W;
    int ddx = x0 - D.x0;
    ddx -= D.W * (int)std::floor((double)ddx / D.W + 0.5);
    if ((D.active || D.built) && box == D.box && sx == D.sx && std::abs(ddx) <= N / 4 && std::abs(y0 - D.y0) <= N / 4) {
        D.active = true;   // 離れて使わずにいた窓も、戻った所がその窓で足りればそのまま使い直す（中身は離れる前と同じ）
        return;
    }
    DetailBuild b;
    b.x0 = x0, b.y0 = y0, b.box = box, b.sx = sx;
#if defined(__EMSCRIPTEN__)
    if (!app.shotMode) {
        g_detailStep[k] = std::move(b);
        g_detailStepping[k] = true;
        return;
    }
    BuildDetail(D, k, b);
#else
    if (D.active && !app.shotMode) {
        job = std::async(std::launch::async, [&D, k, b]() mutable {
            BuildDetail(D, k, b);
            return b;
        });
        return;
    }
    BuildDetailParallel(D, k, b);   // 画面を止めて組み立てる時は、すべてのコアで（結果は BuildDetail と同じ）
#endif
    ApplyDetail(app, k, b);
}

// 自機の真下に、近くの天体（半径の 8 倍まで）の細かい標高の窓を合わせる。描く前に、高度・衝突の計算にも同じ窓を
// 使えるよう、毎フレーム天体を動かした後に呼ぶ。窓は、全球の標高の 1 画素が画面で 2 画素より大きく見える高さより下でだけ
// 使う（その上では細かい標高は画面で見分けられない。窓を組み直すのは 1 回 約 0.1 秒かかり、時間を早回しすると真下が
// 速く動いて毎フレーム組み直すことになる）
static void UpdateDetailWindows(App& app) {
#if defined(__EMSCRIPTEN__)
    RequestNearbyDetail(app);
#endif
    UpdatePolarMaps(app);
    V3 ship = ShipWorld(app);
    for (int k = 0; k < 3; k++) {
        const Body& b = app.B[k == 0 ? B_EARTH : k == 1 ? B_MOON : B_MARS];
        V3 rel = ship - b.pos;
        double dist = Len(rel);
        int texW = k == 0 ? app.earthData.width : k == 1 ? app.moonData.width : b.map >= 0 ? app.maps[b.map].data.width : 0;
        bool fine = texW > 0 && (dist - b.d.radius) / app.cam.focal < PI * b.d.radius / texW;
        if (!fine) g_detail[k].active = g_detail[k + 3].active = false;
        if (!g_detail[k].file || !fine || dist <= 0) continue;
        double cw = std::cos(b.spin), sw = std::sin(b.spin);
        V3 X = b.ex * cw - b.ez * sw, Z = b.ex * sw + b.ez * cw, up = rel * (1.0 / dist);
        V3 o(Dot(up, X), Dot(up, b.pole), Dot(up, Z));   // 真下の向き（本体の座標系）
        double lat = MapLatDeg(b.d, o) * DEG, lon = std::atan2(-o.z, o.x);
        UpdateDetail(app, k, lat, lon);
        // 地域だけのもっと細かい標高は、その 1 画素が画面で見分けられる高さ（半径の 1.05 倍）より下で
        if (g_detail[k + 3].file) {
            if (dist < b.d.radius * 1.05) UpdateDetail(app, k + 3, lat, lon);
            else g_detail[k + 3].active = false;
        }
    }
}

// 地形の格子・地球の細かい標高を使わない状態に戻す（同じシェーダで描くほかの天体・環のため）
static void TerrainOff(App& app) {
    float a[4] = {0, 0, 0, 0};
    PlanetUniform(app, app.locTerrA, a, SHADER_UNIFORM_VEC4);
    PlanetUniform(app, app.locDetB, a, SHADER_UNIFORM_VEC4);
    PlanetUniform(app, app.locDetD, a, SHADER_UNIFORM_VEC4);
    PlanetUniform(app, app.locDetF, a, SHADER_UNIFORM_VEC4);
    const int off = 0;
    PlanetUniform(app, app.locNearOn, &off, SHADER_UNIFORM_INT);
    if (app.mat.maps)
        app.mat.maps[MATERIAL_MAP_OCCLUSION].texture = app.mat.maps[MATERIAL_MAP_EMISSION].texture = app.mat.maps[MATERIAL_MAP_HEIGHT].texture = Texture2D{};
}

// 地表近くの地形。地平線までが 50° より近い高さでは地面に固定した格子（DrawClip）で描く。それより上は次の、カメラと一緒に動く
// 輪の格子（自機が動くと頂点が地表の上を滑るが、起伏が画面で小さい高さ）。
// 標高データのある天体（地球・月・火星）の地表近く: カメラの真下を中心に、近くほど細かい格子を地平線の先まで敷き、
// 標高の分だけ持ち上げて描く（等倍）。範囲は、どこの地表も最低の高さより低くはないので、最高の地表がカメラから見て
// 最低の高さの球の陰に入るまで。その先の球はいつも地平線の向こうで見えないので、地形を描く間は球を描かない
// （球の見えない部分のシェーダを走らせないように）
// 地面の細かい起伏の格子（シェーダの nearCell）: 格子の中心 c（倍精度）のセルと、その中の位置。細かさとずらす量は craters・fbmD・
// boulders と同じ順に単精度で求める
static void NearGround(App& app, const Body& b, V3 c, V3 X, V3 Z, double e) {
    int cell[39][3];
    float frac[39][3];
    const float z = (float)((int)(&b - app.B.data()) * 7.31), o[3] = {z, z * 1.37f, z * 0.71f};
    auto put = [&](int k, float F, float mul, float add) {
        const double p[3] = {c.x, c.y, c.z};
        for (int i = 0; i < 3; i++) {
            const double q = p[i] * F + (double)(o[i] * mul + add), fl = std::floor(q);
            cell[k][i] = (int)fl;
            frac[k][i] = (float)(q - fl);
        }
    };
    float F = 260;
    for (int i = 0; i < 16; i++, F *= 2.2f) put(i, F, 0.37f, i * 31.7f);
    F = 600;
    for (int i = 0; i < 20; i++, F *= 2.03f) put(16 + i, F, 1, i * 7.13f);
    F = (float)(b.d.radius * 1000) / 20;
    for (int i = 0; i < 3; i++, F *= 2.3f) put(36 + i, F, 0.53f, i * 17.3f);
    const int on = 1;
    PlanetUniform(app, app.locNearI, cell, SHADER_UNIFORM_IVEC3, 39);
    PlanetUniform(app, app.locNearF, frac, SHADER_UNIFORM_VEC3, 39);
    PlanetUniform(app, app.locNearOn, &on, SHADER_UNIFORM_INT);
    float site[4] = {0, 0, 0, 0};
    if (&b == &app.B[B_MOON])
        for (int m = 0; m < APOLLO_COUNT; m++) {
            V3 f;
            if (!ApolloSiteFixed(app, m, &f)) continue;
            const V3 w = FixedToRender(b, b.spin, f);
            const V3 d = Norm(V3(Dot(w, X), Dot(w, b.pole) / e, Dot(w, Z))) - c;
            if (Len(d) * b.d.radius > 5) continue;
            site[0] = (float)d.x; site[1] = (float)d.y; site[2] = (float)d.z;
            site[3] = (float)(0.001 / b.d.radius);
        }
    PlanetUniform(app, app.locNearSite, site, SHADER_UNIFORM_VEC4);
}

// 地面に固定した格子（シェーダの clipA の説明）。1 段は CLIP_N × CLIP_N の升。内側は細かい段が描くので、その範囲（位置は段の間の
// 端数で 3 × 3 通り）を抜いた番号の並びを用意し、8 × 8 升のかたまりごとに、画面に入るものだけを描く
// 段の広さ（中心から縁までの升）は、近くの段は CLIP_NEAR、稜線の見える遠くの段（広さが高度の 6 倍を超える段）は CLIP_FAR。
// 近くまで細かくすると、斜めに見える細い三角形の縁の画素を何度も塗って重くなる（静岡の低空で 1 コマ数 ms）
static const int CLIP_NEAR = 32, CLIP_FAR = 48, CLIP_N = 2 * CLIP_FAR, CLIP_B = 8, CLIP_NB = CLIP_N / CLIP_B, CLIP_HOLES = 18;
struct ClipMesh {
    Mesh m{};
    int start[CLIP_HOLES + 1][CLIP_NB * CLIP_NB + 1];   // 抜き方（0〜17 は穴の大きさ 2 通り × 位置 9 通り、18 は穴なし）とかたまりごとの、番号の始まり
};
static ClipMesh g_clip;
static void LoadClipMesh() {
    const int n = CLIP_N + 1;
    std::vector<float> v;
    for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) v.insert(v.end(), {(float)(i - CLIP_N / 2), (float)(j - CLIP_N / 2), 0});
    std::vector<unsigned short> ix;
    for (int h = 0; h <= CLIP_HOLES; h++)
        for (int k = 0; k <= CLIP_NB * CLIP_NB; k++) {
            g_clip.start[h][k] = (int)ix.size();
            if (k == CLIP_NB * CLIP_NB) break;
            for (int y = 0; y < CLIP_B; y++) for (int x = 0; x < CLIP_B; x++) {
                int i = k % CLIP_NB * CLIP_B + x, j = k / CLIP_NB * CLIP_B + y;
                if (h < CLIP_HOLES) {
                    const int H = (h < 9 ? CLIP_NEAR : CLIP_FAR) / 2;   // 穴の半分の大きさ
                    int hi = i - (CLIP_N / 2 - H + h % 3 - 1), hj = j - (CLIP_N / 2 - H + h / 3 % 3 - 1);
                    if (hi >= 0 && hi < 2 * H && hj >= 0 && hj < 2 * H) continue;
                }
                unsigned short a = j * n + i, b = a + 1, c = a + n, d = c + 1;
                ix.insert(ix.end(), {a, b, d, a, d, c});
            }
        }
    Mesh& m = g_clip.m;
    m.vertexCount = n * n;
    m.triangleCount = (int)ix.size() / 3;
    m.vertices = (float*)MemAlloc(v.size() * 4);
    memcpy(m.vertices, v.data(), v.size() * 4);
    m.indices = (unsigned short*)MemAlloc(ix.size() * 2);
    memcpy(m.indices, ix.data(), ix.size() * 2);
    UploadMesh(&m, false);
}
// raylib の DrawMesh と同じ用意をして、番号の並びの一部だけを描く。draw の中で段ごとの uniform を替えて rlDrawVertexArrayElements を呼ぶ
template <class F> static void DrawMeshParts(App& app, const Mesh& mesh, Matrix tr, F draw) {
    const Shader& sh = app.shader;
    rlEnableShader(sh.id);
    Matrix view = rlGetMatrixModelview(), proj = rlGetMatrixProjection();
    Matrix model = MatrixMultiply(tr, rlGetMatrixTransform());
    if (sh.locs[SHADER_LOC_MATRIX_VIEW] >= 0) rlSetUniformMatrix(sh.locs[SHADER_LOC_MATRIX_VIEW], view);
    if (sh.locs[SHADER_LOC_MATRIX_PROJECTION] >= 0) rlSetUniformMatrix(sh.locs[SHADER_LOC_MATRIX_PROJECTION], proj);
    if (sh.locs[SHADER_LOC_MATRIX_MODEL] >= 0) rlSetUniformMatrix(sh.locs[SHADER_LOC_MATRIX_MODEL], tr);
    if (sh.locs[SHADER_LOC_MATRIX_NORMAL] >= 0) rlSetUniformMatrix(sh.locs[SHADER_LOC_MATRIX_NORMAL], MatrixTranspose(MatrixInvert(model)));
    rlSetUniformMatrix(sh.locs[SHADER_LOC_MATRIX_MVP], MatrixMultiply(MatrixMultiply(model, view), proj));
    const Color c = app.mat.maps[MATERIAL_MAP_DIFFUSE].color;
    float cv[4] = {c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f};
    if (sh.locs[SHADER_LOC_COLOR_DIFFUSE] >= 0) rlSetUniform(sh.locs[SHADER_LOC_COLOR_DIFFUSE], cv, SHADER_UNIFORM_VEC4, 1);
    const auto cube = [](int i) { return i == MATERIAL_MAP_IRRADIANCE || i == MATERIAL_MAP_PREFILTER || i == MATERIAL_MAP_CUBEMAP; };
    for (int i = 0; i < 12; i++)
        if (app.mat.maps[i].texture.id > 0) {
            rlActiveTextureSlot(i);
            if (cube(i)) rlEnableTextureCubemap(app.mat.maps[i].texture.id);
            else rlEnableTexture(app.mat.maps[i].texture.id);
            rlSetUniform(sh.locs[SHADER_LOC_MAP_DIFFUSE + i], &i, SHADER_UNIFORM_INT, 1);
        }
    rlEnableVertexArray(mesh.vaoId);
    draw();
    for (int i = 0; i < 12; i++)
        if (app.mat.maps[i].texture.id > 0) {
            rlActiveTextureSlot(i);
            if (cube(i)) rlDisableTextureCubemap();
            else rlDisableTexture();
        }
    rlActiveTextureSlot(0);
    rlDisableVertexArray();
    rlDisableVertexBuffer();
    rlDisableVertexBufferElement();
    rlDisableShader();
}
static bool RelativityOn(const App& app);
// c: 真下の向き（球面の点）、X・Z: 本体の軸、thMax: 描く範囲。altU: 高度 / 半径
static void DrawClip(App& app, const Body& b, const Terrain& T, V3 rel, V3 c, V3 X, V3 Z, double e, double altU, double thMax, const float* td, Matrix mtx) {
    if (!g_clip.m.vaoId) LoadClipMesh();
    // 面: 立方体の面・辺・角の 26 の向きのうち近いもの（中心から遠くても約 27°）。境では今の面を 3° まで使い続ける
    static std::map<const Body*, int> face;
    const auto dir = [](int k) { return Norm(V3(k % 3 - 1, k / 3 % 3 - 1, k / 9 - 1)); };
    int best = -1;
    double bd = -2;
    for (int k = 0; k < 27; k++) if (k != 13 && Dot(dir(k), c) > bd) bd = Dot(dir(k), c), best = k;
    if (auto it = face.find(&b); it != face.end() && std::acos(std::min(1.0, Dot(dir(it->second), c))) < std::acos(std::min(1.0, bd)) + 3 * DEG) best = it->second;
    face[&b] = best;
    const V3 F = dir(best), U = Norm(Cross(std::fabs(F.y) < 0.9 ? V3(0, 1, 0) : V3(1, 0, 0), F)), V = Cross(F, U);
    const V3 p0 = c * (1.0 / Dot(c, F));
    const double u0 = Dot(p0, U), v0 = Dot(p0, V), a = b.d.radius;
    const bool warped = RelativityOn(app);
    const Vector3 fp = ToF(p0), fu = ToF(U), fv = ToF(V);
    const double reach = std::tan(std::min(1.35, std::acos(std::min(1.0, Dot(c, F))) + thMax)) + std::tan(std::acos(std::min(1.0, Dot(c, F))));
    // 画面の 4 つの面（カメラを通る。内向き）
    const Cam& cam = app.cam;
    const double tx = cam.W * 0.5 / cam.focal * 1.02, ty = cam.H * 0.5 / cam.focal * 1.02;
    const V3 pl[4] = {cam.fwd * tx + cam.right, cam.fwd * tx - cam.right, cam.fwd * ty + cam.up, cam.fwd * ty - cam.up};
    int lv0 = (int)std::ceil(std::log2(std::max(altU * 2 / CLIP_NEAR, 4.0 / (a * 1000))));   // 一番細かい段: 高度の 1/24〜1/12（4 m まで）
    DrawMeshParts(app, g_clip.m, mtx, [&] {
        PlanetUniform(app, app.locClipP, &fp, SHADER_UNIFORM_VEC3);
        PlanetUniform(app, app.locClipU, &fu, SHADER_UNIFORM_VEC3);
        PlanetUniform(app, app.locClipV, &fv, SHADER_UNIFORM_VEC3);
        rlEnableShader(app.shader.id);
        int pe = 0;   // 1 つ細かい段の広さ
        long long ps = 0, pt = 0;   // 1 つ細かい段の中心
        for (int lv = lv0; lv <= 0; lv++) {
            const double g = std::ldexp(1.0, lv);
            const long long s = 2 * std::llround(u0 / (2 * g)), t = 2 * std::llround(v0 / (2 * g));
            const int ext = 2 * CLIP_NEAR * g < 6 * altU ? CLIP_NEAR : CLIP_FAR;
            const int hole = lv == lv0 ? CLIP_HOLES : (int)(ps / 2 - s + 1) + 3 * (int)(pt / 2 - t + 1) + (pe == CLIP_FAR ? 9 : 0);
            pe = ext;
            const float te[4] = {td[0], td[1], 2.0f * ext, td[3]};
            rlSetUniform(app.locTerrD, te, SHADER_UNIFORM_VEC4, 1);
            ps = s, pt = t;
            const double fade = lv == lv0 && lv0 > std::log2(4.0 / (a * 1000)) + 1 ? std::max(0.0, std::min(1.0, (altU / g * 64.0 / CLIP_NEAR - 18) / 12)) : 0;
            float ca[4] = {(float)g, (float)fade, (float)(s - u0 / g), (float)(t - v0 / g)};
            rlSetUniform(app.locClipA, ca, SHADER_UNIFORM_VEC4, 1);
            // かたまりの 4 隅と中心の、最低と最高の高さの点が、どれか 1 つの面の外にそろっていれば描かない
            const auto seen = [&](int k) {
                bool out[4] = {true, true, true, true};
                double near = 1e9;
                const double w = CLIP_B * g;
                const double sag = a * w * w;
                for (int q = 0; q < 5; q++) {
                    double i = k % CLIP_NB * CLIP_B - CLIP_N / 2 + (q == 4 ? 0.5 : q & 1) * CLIP_B, j = k / CLIP_NB * CLIP_B - CLIP_N / 2 + (q == 4 ? 0.5 : q >> 1) * CLIP_B;
                    V3 d = Norm(F + U * ((s + i) * g) + V * ((t + j) * g));
                    near = std::min(near, std::acos(std::min(1.0, Dot(d, c))));
                    V3 w0 = X * d.x + b.pole * d.y + Z * d.z, wp = X * d.x + b.pole * (d.y * e) + Z * d.z;
                    for (int h = 0; h < 2; h++) {
                        V3 p = rel + wp * a + w0 * ((h ? T.hi : T.lo));
                        for (int f = 0; f < 4; f++) if (Dot(pl[f], p) > -(sag + 2 * g * a)) out[f] = false;
                    }
                }
                return near - w < thMax && (warped || !(out[0] || out[1] || out[2] || out[3]));
            };
            const int* st = g_clip.start[hole];
            const int b0 = CLIP_NB / 2 - ext / CLIP_B, b1 = CLIP_NB - b0;
            for (int row = b0; row < b1; row++)
                for (int k = row * CLIP_NB + b0, e1 = row * CLIP_NB + b1; k < e1;) {
                    if (st[k] == st[k + 1] || !seen(k)) { k++; continue; }
                    int k1 = k + 1;
                    while (k1 < e1 && st[k1] != st[k1 + 1] && seen(k1)) k1++;
                    rlDrawVertexArrayElements(st[k], st[k1] - st[k], 0);
                    k = k1;
                }
            if ((ext - 3) * g > reach) break;
        }
    });
}

#include "waves.h"

static void DrawTerrain(App& app, const Body& b, V3 rel, double dist, double alt, double s, int texW, int texH) {
    const Terrain& T = g_terrain[b.terrain];
    const BodyDef& d = b.d;
    double e = 1 - d.flattening, a = d.radius;
    double cw = std::cos(b.spin), sw = std::sin(b.spin);
    V3 X = b.ex * cw - b.ez * sw, Z = b.ex * sw + b.ez * cw;
    V3 up = rel * (-1.0 / dist);
    V3 c = Norm(V3(Dot(up, X), Dot(up, b.pole) / e, Dot(up, Z)));   // 真下の向き（球面の点）
    double rlo = a * e + T.lo, rhi = a + T.hi;
    double thMax = std::acos(std::min(1.0, rlo / dist)) + std::acos(std::min(1.0, rlo / rhi));
    thMax = std::min(thMax * 1.02 + 1e-5, PI * 0.95);
    double thA = std::max(1e-9, std::min(0.5 * std::max(alt, 0.001) / a, thMax * 0.02));
    V3 ref = std::fabs(c.y) < 0.9999 ? V3(0, 1, 0) : V3(1, 0, 0);   // 格子の φ = 0 は東（極のすぐ近くだけ別の向き）
    V3 e1 = Norm(Cross(ref, c));
    double lnK = std::log(thMax / thA + 1);
    // 輪の θ: 基本は θa (exp(u lnK) − 1)（u に一様。近いほど細かい）。ただし地平線の近くでは輪が画面の縦に詰まり、細い
    // 三角形の縁の画素を何度も塗るのが重い（地球・火星の地表のシェーダは重い）ので、画面で TERRAIN_PX 画素に 1 本までに
    // 間引く（間隔は基本の 4 倍まで、かつ標高の半画素まで。それより粗くすると、カメラが動いて輪が地表の上を滑る時に
    // 間の山を拾ったり外したりして遠くの起伏が波打つ）。使わなかった輪は外の端に重ねる（面積 0 で塗らない）。画面の縦の
    // 間隔はカメラから見た角度 α（半径 a の球の上の点）の変化で見る。真下の近くで 1 周の頂点が画面で詰まる輪も、同じ
    // 間隔まで間引く
    // 地球・月・火星: 細かい標高の窓（UpdateDetailWindows で自機の真下に合わせてある）。輪の間隔もその 1 画素に合わせる
    int dk = DetailIndex(T.body);
    // 地域だけのもっと細かい標高（det2）では輪の間隔を詰めない（オリンポス断崖の下で、格子を細かくしても見た目はほぼ変わらず
    // 描画が 3 割近く重くなった。細かい形は陰影（detGradient）と頂点の高さで出る）
    bool det = dk >= 0 && g_detail[dk].active, det2 = det && g_detail[dk + 3].active;
    const double TERRAIN_PX = 32, texel = PI / (det ? g_detail[dk].H : texH) * 0.5;
    static float ring[4 * 61], step[4 * 61];
    const bool clip = thMax < 50 * DEG;   // 低い所は地面に固定した格子（DrawClip）で描き、輪は使わない
    if (!clip) {
        const int NS = 2048;
        static double cum[NS + 1];
        auto dens = [&](int k) {   // u あたりの輪の本数（基本は輪の数）
            double u = (double)k / NS, th = thA * (std::exp(u * lnK) - 1);
            double x = a * std::sin(th), y = dist - a * std::cos(th);
            double dAlpha = std::fabs(a * (a - dist * std::cos(th))) / std::max(x * x + y * y, 1e-12);   // dα/dθ
            double dth = thA * lnK * std::exp(u * lnK), screen = app.cam.focal / TERRAIN_PX * dAlpha * dth;
            return std::min(1.0, std::max({screen / TERRAIN_RINGS, 0.25, dth / texel / TERRAIN_RINGS})) * TERRAIN_RINGS;
        };
        cum[0] = 0;
        double prev = dens(0);
        for (int k = 1; k <= NS; k++) {
            double cur = dens(k);
            cum[k] = cum[k - 1] + 0.5 * (prev + cur) / NS;
            prev = cur;
        }
        int k = 0;
        for (int i = 0; i <= TERRAIN_RINGS; i++) {
            if (i >= cum[NS]) { ring[i] = (float)thMax; continue; }
            while (k < NS && cum[k + 1] < i) k++;
            double u = (k + (i - cum[k]) / std::max(cum[k + 1] - cum[k], 1e-30)) / NS;
            ring[i] = (float)(thA * (std::exp(u * lnK) - 1));
        }
        for (int i = 0; i <= TERRAIN_RINGS; i++) {
            double th = ring[i], x = a * std::sin(th), y = dist - a * std::cos(th);
            double px = 2 * PI * x / TERRAIN_SLICES / std::max(std::sqrt(x * x + y * y), 1e-12) * app.cam.focal;   // 頂点 1 つ分の画素
            int st = 1;
            while (st < TERRAIN_SLICES / 8 && px * st * 2 <= TERRAIN_PX && 2 * PI * std::sin(th) / TERRAIN_SLICES * st * 2 <= texel) st *= 2;
            step[i] = (float)st;
        }
    }
    float ta[4] = {1, (float)thA, (float)lnK, T.earth ? 1.0f : T.wide ? 3.0f : 2.0f};
    float tb[4] = {(float)c.x, (float)c.y, (float)c.z, (float)e};
    // 高さは半径の 6〜8 倍の間で 0 から等倍へなめらかに増やす（その先は球で描くので、切り替わる時に形が跳ばない。
    // 凹凸の大きいベスタでは 8 倍の所でも山の高さが数画素ある）
    double grow = std::max(0.0, std::min(1.0, (8.0 - dist / a) / 2.0));
    float tc[4] = {(float)e1.x, (float)e1.y, (float)e1.z, (float)(grow * grow * (3 - 2 * grow) / (a * 1000))};
    float td[4] = {(float)texW, (float)texH, (float)TERRAIN_RINGS, (float)TERRAIN_SLICES};
    PlanetUniform(app, app.locTerrA, ta, SHADER_UNIFORM_VEC4);
    PlanetUniform(app, app.locTerrB, tb, SHADER_UNIFORM_VEC4);
    PlanetUniform(app, app.locTerrC, tc, SHADER_UNIFORM_VEC4);
    PlanetUniform(app, app.locTerrD, td, SHADER_UNIFORM_VEC4);
    if (!clip) {
        PlanetUniform(app, app.locTerrRing, ring, SHADER_UNIFORM_VEC4, 61);
        PlanetUniform(app, app.locTerrStep, step, SHADER_UNIFORM_VEC4, 61);
    }
    if (det) {
        const DetailMap& D = g_detail[dk];
        float da[4] = {(float)D.x0, (float)D.y0, (float)DetailMap::N, (float)DetailMap::MARGIN};
        float db[4] = {(float)D.W, (float)D.H, (float)D.sx, (float)D.fmt};
        PlanetUniform(app, app.locDetA, da, SHADER_UNIFORM_VEC4);
        PlanetUniform(app, app.locDetB, db, SHADER_UNIFORM_VEC4);
        app.mat.maps[MATERIAL_MAP_OCCLUSION].texture = app.detailTex[dk];
    }
    if (det2) {   // 地域だけのもっと細かい標高: 窓・全球の画素数・地域の長方形（全球の画素）
        const DetailMap& P = g_detail[dk + 3];
        const DetailMap::Box& B = P.boxes[P.box];
        float dc[4] = {(float)P.x0, (float)P.y0, (float)DetailMap::N, (float)DetailMap::MARGIN};
        float dd[4] = {(float)P.W, (float)P.H, 1, (float)P.fmt};
        float de[4] = {(float)(B.c0 * P.tile), (float)(B.r0 * P.tile), (float)((B.c0 + B.cols) * P.tile), (float)((B.r0 + B.rows) * P.tile)};
        PlanetUniform(app, app.locDetC, dc, SHADER_UNIFORM_VEC4);
        PlanetUniform(app, app.locDetD, dd, SHADER_UNIFORM_VEC4);
        PlanetUniform(app, app.locDetE, de, SHADER_UNIFORM_VEC4);
        app.mat.maps[MATERIAL_MAP_EMISSION].texture = app.detailTex[dk + 3];
    }
    // 極の細かい標高: 真下のある半球の極のもの（反対の極は地平線の向こう）
    if (int qi = PolarIndex(T.body, c.y > 0); qi >= 0 && !g_polar[qi].v.empty() && app.polarTex[qi].id) {
        const PolarMap& Q = g_polar[qi];
        float df[4] = {(float)Q.n, (float)Q.scale, (float)Q.pole, (float)PolarMap::MARGIN};
        PlanetUniform(app, app.locDetF, df, SHADER_UNIFORM_VEC4);
        app.mat.maps[MATERIAL_MAP_HEIGHT].texture = app.polarTex[qi];
    }
    // データより細かい手続きの起伏: 半径 m・全球の標高の周波数・種類（1 月, 2 地図のある天体）・細かい標高の周波数
    float te[4] = {(float)(d.radius * 1000), (float)(texH / (2 * PI)), (float)T.bumps, (float)(det ? g_detail[dk].H / (2 * PI) : 0)};
    PlanetUniform(app, app.locTerrE, te, SHADER_UNIFORM_VEC4);
    // 原点は真下の楕円体の上の点（カメラからの位置を倍精度で求める）、軸は本体の座標系、長さは赤道半径を 1 とする
    V3 o = rel + (X * c.x + b.pole * (c.y * e) + Z * c.z) * a;
    Matrix m = BodyMatrix(b, o * s, a * s, a * s, b.spin);
    NearGround(app, b, c, X, Z, e);
    SetWaves(app, b, c, alt);
    if (clip) {
        ta[0] = 2;
        td[2] = (float)CLIP_N;
        PlanetUniform(app, app.locTerrD, td, SHADER_UNIFORM_VEC4);
        PlanetUniform(app, app.locTerrA, ta, SHADER_UNIFORM_VEC4);
        DrawClip(app, b, T, rel, c, X, Z, e, std::max(alt, 0.001) / a, thMax, td, m);
    } else
        DrawPlanetMesh(app, app.terrainMesh, m);
    TerrainOff(app);
}

#if defined(__EMSCRIPTEN__)
// ブラウザ版: 地球の色の画像（8192x4096 の JPEG）はブラウザに展開させる。wasm の中で展開するより速く、起動の初めに
// 頼んでおくと（WebDecodeStart）ほかの準備と並んで進む。できない時は 0 を返し、今までどおり wasm で展開する
EM_JS_DEPS(sv_decode, "$FS,$GL");
EM_JS(void, WebDecodeStart, (const char* path), {
    var p = UTF8ToString(path);
    try {
        var blob = new Blob([FS.readFile(p)], {type: "image/jpeg"});
        Module.svDecode = Module.svDecode || {};
        Module.svDecode[p] = createImageBitmap(blob, {premultiplyAlpha: "none", colorSpaceConversion: "none"})
                                 .catch(function() { return null; });
    } catch (e) {}
});
EM_ASYNC_JS(int, WebDecodedTexture, (const char* path, int* size), {
    var p = UTF8ToString(path);
    var pr = Module.svDecode && Module.svDecode[p];
    if (!pr) return 0;
    delete Module.svDecode[p];
    var bmp = await pr;
    if (!bmp) return 0;
    var gl = GLctx, tex = gl.createTexture();
    gl.getError();
    gl.bindTexture(gl.TEXTURE_2D, tex);
    gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false);
    gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, false);
    gl.pixelStorei(gl.UNPACK_COLORSPACE_CONVERSION_WEBGL, gl.NONE);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGB8, gl.RGB, gl.UNSIGNED_BYTE, bmp);
    var ok = gl.getError() == 0;
    if (ok) gl.generateMipmap(gl.TEXTURE_2D);
    gl.bindTexture(gl.TEXTURE_2D, null);
    HEAP32[size >> 2] = bmp.width;
    HEAP32[(size >> 2) + 1] = bmp.height;
    bmp.close();
    if (!ok) {
        gl.deleteTexture(tex);
        return 0;
    }
    var id = GL.getNewId(GL.textures);
    tex.name = id;
    GL.textures[id] = tex;
    return id;
});
#endif

static void LoadEarthTextures(App& app) {
#if defined(__EMSCRIPTEN__)
    int size[2] = {0, 0};
    if (unsigned int id = WebDecodedTexture("/assets/earth_color.jpg", size)) {
        Texture2D& t = app.earthColor;
        t = {id, size[0], size[1], 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8};
        while ((std::max(size[0], size[1]) >> t.mipmaps) > 0) t.mipmaps++;   // 1x1 までの段数
        SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
        rlTextureParameters(t.id, RL_TEXTURE_FILTER_ANISOTROPIC, 8);
        rlTextureParameters(t.id, RL_TEXTURE_WRAP_S, RL_TEXTURE_WRAP_REPEAT);
        rlTextureParameters(t.id, RL_TEXTURE_WRAP_T, RL_TEXTURE_WRAP_CLAMP);
    } else
#endif
    app.earthColor = LoadEmbeddedTexture(EarthColorJpg(), ".jpg");
    app.earthData = LoadEmbeddedTexture(EarthDataPng(), ".png", B_EARTH, &app);
    app.earthTex = app.earthColor.id && app.earthData.id;
    app.earthMonths = LoadEarthMonths();
    app.earthClouds = LoadEarthClouds();
    if (!app.earthTex) {
        TraceLog(LOG_WARNING, "Earth textures unavailable, using a plain color");
        return;
    }
    LoadDetail(app, 0, EarthDetailBin());
    LoadPatches(app, 0, EarthPatchesBin());
}

// 木星の大赤斑の経度（体系 II、西経 deg、360° を超えても続けて数える）。Project Pluto がまとめた観測値
// （https://www.projectpluto.com/grs_lon.txt、1964 年以降は JUPOS）を年 1 点に間引いたもの。2025 年 12 月より後は
// 年 16° で増えるとして延ばし、1962 年より前は 1962 年の値のまま
static double GreatRedSpotLon(double tDays) {
    static const double T[][2] = {
        {1962.66, 14}, {1964.73, 18}, {1966.03, 22}, {1967.20, 28}, {1968.44, 21}, {1969.34, 21}, {1970.58, 22},
        {1971.70, 7}, {1972.66, 0}, {1973.79, 7}, {1974.40, 14}, {1975.47, 35}, {1976.20, 49}, {1977.11, 48},
        {1978.29, 55}, {1979.81, 61}, {1980.36, 58}, {1981.93, 53}, {1983.57, 39}, {1984.42, 28}, {1986.50, 19},
        {1987.92, 14}, {1988.92, 16}, {1989.84, 30}, {1990.92, 27}, {1991.42, 32}, {1992.50, 33}, {1993.33, 45},
        {1994.42, 40}, {1995.67, 49}, {1996.67, 61}, {1997.33, 62}, {1998.84, 64}, {1999.92, 66}, {2000.84, 76},
        {2001.84, 77}, {2002.17, 80}, {2003.84, 84}, {2004.92, 94}, {2006.42, 109}, {2007.33, 114}, {2008.54, 127},
        {2009.54, 138}, {2010.77, 156}, {2011.58, 168}, {2012.58, 182}, {2013.75, 202}, {2014.67, 216},
        {2015.92, 236}, {2016.92, 258}, {2017.75, 280}, {2018.84, 296}, {2019.84, 320}, {2020.92, 347},
        {2021.92, 365}, {2022.84, 386}, {2024.00, 410}, {2024.75, 421}, {2025.92, 439},
    };
    const int n = sizeof T / sizeof T[0];
    double y = 2000.0 + tDays / 365.25;
    if (y <= T[0][0]) return T[0][1];
    if (y >= T[n - 1][0]) return T[n - 1][1] + 16.0 * (y - T[n - 1][0]);
    int i = 0;
    while (T[i + 1][0] < y) i++;
    return T[i][1] + (T[i + 1][1] - T[i][1]) * (y - T[i][0]) / (T[i + 1][0] - T[i][0]);
}

// 惑星・衛星の地図（形式は tools/make_planet_maps.py）。読めた地図を名前の同じ天体に割り当てる
static void LoadBodyMaps(App& app) {
    EmbeddedFile f = MapsBin();
    const unsigned char* p = f.data;
    const unsigned char* end = f.data + f.size;
    auto rd = [&](void* dst, size_t n) { if (p + n > end) return false; std::memcpy(dst, p, n); p += n; return true; };
    auto blob = [&](EmbeddedFile* out) {
        uint32_t n;
        if (!rd(&n, 4) || p + n > end) return false;
        *out = {p, n};
        p += n;
        return true;
    };
    uint32_t count = 0;
    if (!rd(&count, 4)) return;
    for (uint32_t k = 0; k < count; k++) {
        char name[33] = {0};
        uint8_t kind, height;
        uint16_t pad;
        float mean;
        EmbeddedFile jpg, mask, data{};
        if (!rd(name, 32) || !rd(&kind, 1) || !rd(&height, 1) || !rd(&pad, 2) || !rd(&mean, 4) || !blob(&jpg) || !blob(&mask)) return;
        if (height && !blob(&data)) return;
        App::BodyMap m;
        m.name = name;
        m.kind = kind;
        m.mean = mean;
        m.color = LoadEmbeddedTexture(jpg, ".jpg");
        m.mask = LoadEmbeddedTexture(mask, ".png");
        int tb = -1;
        for (size_t i = 0; i < app.B.size(); i++)
            if (m.name == app.B[i].d.en && app.B[i].d.kind == KIND_ROCKY) tb = (int)i;
        if (height) m.data = LoadEmbeddedTexture(data, ".png", tb, &app, height == 2);
        m.height = m.data.id != 0;
        m.wide = height == 2;
        m.liquid = pad == 1;   // 撮影範囲の画像のアルファが液体の湖・海（タイタン）
        if (m.height && tb >= 0 && app.B[tb].terrain >= 0) {   // 地形の格子の手続きの起伏を CPU 側でも同じに求めるため
            Terrain& T = g_terrain[app.B[tb].terrain];
            T.bumps = 2;
            g_terrainGen++;
            T.style = app.B[tb].d.style;
            T.pattern = kind == 2;
            T.liquid = m.liquid;
            SetAux(T, mask, ".png", 2);
        }
        if (!m.color.id || !m.mask.id) continue;
        for (Body& b : app.B)
            if (m.name == b.d.en && (b.d.kind == KIND_ROCKY || b.d.kind == KIND_GAS)) b.map = (int)app.maps.size();
        app.maps.push_back(m);
    }
    LoadDetail(app, 2, MarsDetailBin(), MarsDetail2Bin(), true);
    LoadPatches(app, 2, MarsPatchesBin());
    if (MarsTiPng().data) app.marsTi = LoadEmbeddedTexture(MarsTiPng(), ".png");
}

static void LoadMoonTextures(App& app) {
    app.moonColor = LoadEmbeddedTexture(MoonColorJpg(), ".jpg");
    app.moonData = LoadEmbeddedTexture(MoonDataPng(), ".png", B_MOON, &app);
    app.moonTex = app.moonColor.id && app.moonData.id;
    if (!app.moonTex) {
        TraceLog(LOG_WARNING, "Moon textures unavailable, using procedural surface");
        return;
    }
    if (MoonRockPng().data) app.moonRock = LoadEmbeddedTexture(MoonRockPng(), ".png");
    // 地形の格子のクレーター（海は少ない）を CPU 側でも同じに求めるため、地表の色を持つ
    if (app.B[B_MOON].terrain >= 0) {
        Terrain& T = g_terrain[app.B[B_MOON].terrain];
        T.bumps = 1;
        g_terrainGen++;
        SetAux(T, MoonColorJpg(), ".jpg", 3);
    }
    LoadDetail(app, 1, MoonDetailBin());
    LoadPatches(app, 1, MoonPatchesBin());
}

// 天の川の光: 赤道座標の全天画像を、カメラを中心とする球の内側に薄く貼る（星より先に描く）。
// 画像は中央が赤経 0h で、左へ行くほど赤経が増える
// 光速に近い速さで動く自機から見た星（特殊相対論）。v は進む向き、beta は見え方に使う速さ / 光速。
// 光行差で星は前方へ集まり（cos θ′ = (cos θ + β) / (1 + β cos θ)）、ドップラー係数 D = 1 / (γ(1 − β cos θ′)) が 1 より大きい
// 前方は青く明るく、小さい後方は赤く暗くなる（明るさは D³ に比例。色は青・赤へ寄せる見た目の近似）
struct Relativity { bool on = false; V3 v; double beta = 0, gamma = 1; };

// 見え方の強さ relU を、今の速さ / 光速へ時間をかけて近づける。急停止（X）や下のエンジンへの切り替えで速さが一気に 0 に
// なっても、集まった星がゆっくりほどけ始め、約 1 秒で元に戻る（臨界減衰のばね。動き出しも収まりも滑らか）。
// 加速は滑らかなので、強まる側は少し遅れて追うだけ。超光速エンジン（架空）では 0 へ向かい、ワープ中は消す
static void UpdateRelativityView(App& app, double dt) {
    const Ship& s = app.ship;
    double sp = app.physics ? Len(s.vel) : std::fabs(s.speed);
    double target = app.warpT >= 0 || sp > C_KMS * 1.0001 ? 0.0 : std::min(1.0, sp / C_KMS);
    if (target > 0.005 && app.warpT < 0)
        app.relDir = app.physics ? s.vel * (1 / sp) : ShipFwd(s) * (s.speed >= 0 ? 1.0 : -1.0);
    const double w = 6.0;   // 固有角振動数 /秒（臨界減衰で 1 秒ほどで収まる）
    for (double left = dt; left > 0; left -= 1.0 / 240) {   // 長いフレームでも安定するよう細かく刻む
        double h = std::min(left, 1.0 / 240);
        app.relUV += (w * w * (target - app.relU) - 2 * w * app.relUV) * h;
        app.relU = std::max(0.0, std::min(1.0, app.relU + app.relUV * h));
    }
    if (app.warpT >= 0) app.relU = app.relUV = 0;   // ワープは自分の演出があるので消す
}

static Relativity GetRelativity(const App& app) {
    Relativity r;
    if (app.relU < 0.005) return r;
    r.on = true;
    r.v = app.relDir;
    // 光行差は光速のすぐ近くで急に強くなり、光速からブレーキをかけると最初の 1 秒ほどで星の集まりが一気に解けてしまう。
    // 見え方が速さに沿って少しずつ変わるよう、真横（90°）の星が見える向きが速さに比例して 90° から約 6°（光速の 99.5% の値）
    // まで動くように β を決める（cos θ′ = β）
    r.beta = std::cos((90.0 - (90.0 - 5.73) * app.relU) * DEG);
    r.gamma = 1 / std::sqrt(1 - r.beta * r.beta);
    return r;
}
static bool RelativityOn(const App& app) { return GetRelativity(app).on; }
static V3 Aberrate(const Relativity& r, V3 dir, double* D) {
    double ct = Dot(dir, r.v), ct2 = (ct + r.beta) / (1 + r.beta * ct);
    V3 perp = dir - r.v * ct;
    double pl = Len(perp);
    *D = 1 / (r.gamma * (1 - r.beta * ct2));
    return pl > 1e-12 ? r.v * ct2 + perp * (std::sqrt(std::max(0.0, 1 - ct2 * ct2)) / pl) : dir;
}
// 自機から見た天体の位置（カメラからの差）。光速に近い時は光行差で見える向きを前方へ寄せる（距離はそのまま）。
// 点・名前の印・探査機の模型に使う。惑星などの本体はシェーダで頂点ごとに寄せるので、本体の中心もこの位置に描かれる
static V3 ViewRel(const App& app, V3 world) {
    V3 r = CamRel(app.cam, world);
    Relativity rv = GetRelativity(app);
    double L = Len(r), D;
    return rv.on && L > 1e-9 ? Aberrate(rv, r * (1 / L), &D) * L : r;
}
static Color DopplerColor(Color col, double D) {
    double kb = std::min(0.85, std::max(0.0, (D - 1) * 0.5)), kr = std::min(1.0, std::max(0.0, (1 - D) * 1.5));
    auto mix = [](unsigned char a, double b, double k) { return (unsigned char)(a + (b - a) * k); };
    double bright = std::min(1.0, std::pow(D, 3.0));
    return {mix(mix(col.r, 150, kb), 255, kr), mix(mix(col.g, 190, kb), 90, kr), mix(mix(col.b, 255, kb), 60, kr),
            (unsigned char)(col.a * bright)};
}

static void DrawMilkyWay(const App& app) {
    if (!app.milkyWay.id || !app.showMilkyWay) return;
    const Cam& c = app.cam;
    // ズームすると画像の粗さが目立つので、視野が狭いほど薄くする（視野 40° 以上で最大、12° 以下で消える）
    double k = std::max(0.0, std::min(1.0, (c.fovy / DEG - 12.0) / 28.0));
    // 地球の大気の中（高度 100 km 未満）で太陽が地平線より上にある時は、昼の空なので消す
    const Body& e = app.B[B_EARTH];
    double alt = Len(c.pos - e.pos) - e.d.radius;
    if (alt < 100) {
        double sunEl = std::asin(Dot(Norm(c.pos - e.pos), Norm(app.B[B_SUN].pos - c.pos)));
        double day = std::max(0.0, std::min(1.0, (sunEl / DEG + 6.0) / 8.0));
        k *= 1.0 - day * std::min(1.0, (100 - alt) / 50);
        k *= std::max(0.0, 1 - PadGlareMag(app) / 5.0);   // 夜の発射場の投光器のそば
    }
    if (k <= 0) return;
    unsigned char br = (unsigned char)(170 * k);
    Relativity rel = GetRelativity(app);   // 光速に近いと、天の川も星と同じく前方へ集まって青く（後方は赤く暗く）
    SetPassProjection(c, 1.0, 1e6);
    rlDisableDepthTest();
    rlDisableBackfaceCulling();
    const int NU = 72, NV = 36;
    const double R = 1e5;
    rlSetTexture(app.milkyWay.id);
    rlBegin(RL_QUADS);
    rlColor4ub(br, br, br, 255);
    auto vtx = [&](int i, int j) {
        double u = (double)i / NU, v = (double)j / NV;
        V3 p = EquToRender((0.5 - u) * 360.0, 90.0 - v * 180.0) * R;
        if (rel.on) {
            double D;
            p = Aberrate(rel, p * (1 / R), &D) * R;
            Color cc = DopplerColor({br, br, br, 255}, D);
            unsigned char a = cc.a;   // 明るさは色に掛ける（加算で重ねるので）
            rlColor4ub((unsigned char)(cc.r * a / 255), (unsigned char)(cc.g * a / 255), (unsigned char)(cc.b * a / 255), 255);
        }
        rlTexCoord2f((float)u, (float)v);
        rlVertex3f((float)p.x, (float)p.y, (float)p.z);
    };
    for (int j = 0; j < NV; j++)
        for (int i = 0; i < NU; i++) {
            vtx(i, j); vtx(i, j + 1); vtx(i + 1, j + 1); vtx(i + 1, j);
        }
    rlEnd();
    rlSetTexture(0);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    rlEnableDepthTest();
}

// 大気のある天体（地球・火星）の空: 高さ 0 から top km まで、スケールハイト H km で薄くなる
// 点 from から見て、太陽の円盤がほかの天体（skip を除く）に隠されている割合（0〜1。日食）。2 つの円の重なりの面積から求める
static double SunCover(const App& app, V3 from, int skip = -1) {
    V3 ds = app.B[B_SUN].pos - from;
    double Ls = Len(ds), rs = std::asin(std::min(1.0, app.B[B_SUN].d.radius / Ls));
    double best = 0;
    for (size_t i = 1; i < app.B.size(); i++) {
        const Body& b = app.B[i];
        if ((int)i == skip || b.d.probe >= 0 || b.d.lander >= 0 || b.d.apollo >= 0 || !b.active) continue;
        V3 db = b.pos - from;
        double Lb = Len(db);
        if (Lb >= Ls || Lb < b.d.radius) continue;
        double rb = std::asin(std::min(1.0, b.d.radius / Lb));
        double d = AngleBetween(ds, db);
        if (d >= rs + rb) continue;
        double area;
        if (d <= std::fabs(rs - rb)) {
            area = PI * std::min(rs, rb) * std::min(rs, rb);
        } else {
            double a1 = std::acos(std::max(-1.0, std::min(1.0, (d * d + rs * rs - rb * rb) / (2 * d * rs))));
            double a2 = std::acos(std::max(-1.0, std::min(1.0, (d * d + rb * rb - rs * rs) / (2 * d * rb))));
            area = rs * rs * (a1 - std::sin(2 * a1) / 2) + rb * rb * (a2 - std::sin(2 * a2) / 2);
        }
        best = std::max(best, area / (PI * rs * rs));
    }
    return std::min(1.0, best);
}

// beta: レイリー散乱（火星は塵）, mie: 太陽のまわりの光の色, ozone: オゾンの吸収（地球だけ）。
// 地面の照らし方: ext は日光を遮る天頂方向の光学的厚さ（色ごと）、alb は散らす割合（単一散乱アルベド）、down は散らされた光の
// うち地面へ向かう割合。地球は晴れた日の目安で、レイリー散乱（光学的厚さ 650・550・450 nm で 0.05・0.10・0.22。空の色の beta は
// 見た目に合わせた値で、これより大きい）にエアロゾル 0.1（色によらない。散らす割合 0.9、前へ強く散らす）を足したもの。火星の塵は光の波長より大きな粒で、日光を色に
// よらずほぼ同じだけ遮り（光学的厚さ 0.5 はいつもの目安。季節と砂嵐での変化は marsdust.h）、青い光を吸収する（アルベドは Tomasko
// ほか 1999 などの目安）。前へ強く散らすので地面へ向かう割合は 0.75 とする
// dust: 火星の塵（1。空の色・薄明の長さが変わる。shaders.h の AIR_SKY_GLSL）
struct SkyAtmosphere { int body; double top, H; Vector3 beta, mie, ozone, ext, alb; float down, dust; };
static SkyAtmosphere SKY_ATM[] = {
    {B_EARTH, 120, 8.5, {0.10f, 0.23f, 0.56f}, {1.0f, 0.95f, 0.9f}, {0.05f, 0.08f, 0.003f}, {0.15f, 0.20f, 0.32f}, {0.93f, 0.95f, 0.97f}, 0.6f, 0},
    {B_MARS, 80, 11.1, {0.16f, 0.11f, 0.07f}, {0.45f, 0.65f, 1.0f}, {0, 0, 0}, {0.5f, 0.5f, 0.5f}, {0.97f, 0.92f, 0.80f}, 0.75f, 1},   // 塵で昼は黄褐色、夕方は太陽のまわりが青白い
};

static float g_marsStorm = 0;   // 火星のカメラの所の、いつもの塵（0.5）より多い分（marsdust.h）

// 薄明の明るさを決める太陽の高さ（sin）: 火星は上空の塵が光を夜の側まで散らし、薄明が長いので、沈んだ太陽の高さを
// 0.6 倍する（shaders.h の DUST_TWILIGHT と同じ）
static double TwilightSinEl(const SkyAtmosphere& a, double sinEl) { return sinEl < 0 && a.dust > 0 ? sinEl * 0.6 : sinEl; }

// カメラのいる大気（なければ nullptr）と、空気の濃さ・その場所の真上・太陽の高さ（sin）
static const SkyAtmosphere* CameraAtmosphere(const App& app, double* density, V3* up, double* sunEl) {
    const Cam& c = app.cam;
    for (const SkyAtmosphere& a : SKY_ATM) {
        const Body& b = app.B[a.body];
        V3 rel = c.pos - b.pos;
        double alt = Len(rel) - SurfaceRadius(b, Norm(rel));
        if (alt > a.top) continue;
        *density = std::exp(-std::max(0.0, alt) / a.H) * std::min(1.0, (a.top - alt) / (a.top * 0.3));
        *up = Norm(rel);
        *sunEl = Dot(*up, Norm(app.B[B_SUN].pos - c.pos));
        return &a;
    }
    return nullptr;
}

static double InAir(const App& app);
// カメラから見た太陽の欠け方（日食）: 大気の中では、いる天体の地平線に沈んだ分は数えない（日の入りの後の空の明るさは、太陽の
// 高さから薄明として決める。日食として数えると、夕焼けが消えて星空になる）。大気の外では、天体の陰に入った分も数える
static double CamSunCover(const App& app) {
    const double in = InAir(app), all = SunCover(app, app.cam.pos);
    if (in <= 0 || all <= 0) return all;
    double density, sunEl;
    V3 up;
    const SkyAtmosphere* a = CameraAtmosphere(app, &density, &up, &sunEl);
    return a ? all * (1 - in) + SunCover(app, app.cam.pos, a->body) * in : all;
}

// カメラが大気の中にいる度合い（0: 大気の外、1: 大気の高さの 7 割より下）。地上からの見え方と宇宙からの見え方を、大気の
// 上の端で飛ばずにつなぐ
static double InAir(const App& app) {
    for (const SkyAtmosphere& a : SKY_ATM) {
        const Body& b = app.B[a.body];
        V3 rel = app.cam.pos - b.pos;
        double alt = Len(rel) - SurfaceRadius(b, Norm(rel));
        if (alt <= a.top) return std::min(1.0, (a.top - alt) / (a.top * 0.3));
    }
    return 0;
}

// 大気の中から見た、向き dir の大気の外の光が通り抜ける割合（R・G・B）。惑星のシェーダの thruAir と同じ式（空気の量は
// Kasten & Young 1989 の式で地平線で天頂の約 38 倍、オゾンの層は高さ 22 km の薄い層として約 12 倍）。大気の外では 1
static Col3 ViewTransmission(const App& app, V3 dir) {
    double density, sunEl;
    V3 up;
    const SkyAtmosphere* a = CameraAtmosphere(app, &density, &up, &sunEl);
    if (!a) return {1, 1, 1};
    double mu = std::max(0.0, Dot(Norm(dir), up)), el = std::asin(mu) / DEG;
    double X = 1.0 / (mu + 0.50572 * std::pow(el + 6.07995, -1.6364));
    double cosE = std::sqrt(1.0 - mu * mu) * 0.99656;
    double Xo = 1.0 / std::sqrt(1.0 - cosE * cosE), o = Xo * std::min(density * 4.0, 1.0);
    return {(float)std::exp(-a->ext.x * X * density - a->ozone.x * o), (float)std::exp(-a->ext.y * X * density - a->ozone.y * o),
            (float)std::exp(-a->ext.z * X * density - a->ozone.z * o)};
}
static Col3 SunTransmission(const App& app) { return ViewTransmission(app, app.B[B_SUN].pos - app.cam.pos); }

// 大気の中から見た太陽・月の円盤とまぶしさの色（掛ける色）: 通り抜ける光 T の色。どちらも画面の白よりずっと明るく写るので、
// 色の比を 3 倍して 1 で頭打ちにする（真上と高い時は白、地平線の近くでは橙〜赤。実際の夕日も写真では中心が白く飛び、まわりが橙）
static Col3 ColorThroughAir(Col3 T) {
    float m = std::max(std::max(T.r, T.g), T.b) / 3.0f;
    return {std::min(1.0f, T.r / m), std::min(1.0f, T.g / m), std::min(1.0f, T.b / m)};
}

// 昼の空の明るさ（0: 宇宙・夜、1: 昼の地表）。星座名などの表示を消すのに使う
static double SkyDaylight(const App& app) {
    double density, sunEl;
    V3 up;
    for (const Body& v : app.B)   // 金星の雲・タイタンのもやの層の下: 空は覆われ、昼も夜も星は見えない
        if (const HazeWorld* hw = HazeWorldOf(v.d))
            if (Len(app.cam.pos - v.pos) < v.d.radius + hw->top) return 1;
    const SkyAtmosphere* a = CameraAtmosphere(app, &density, &up, &sunEl);
    if (!a) return 0;
    double light = std::max(0.0, std::min(1.0, (TwilightSinEl(*a, sunEl) + 0.17) / 0.2));
    return std::min(1.0, density * 2.0) * light;
}

// 計器の文字の後ろの明るさの目安（0: 宇宙・夜、1: 昼の空か、日の当たる地面や雲のすぐ上）。文字の縁取りの強さに使う
static double HudBackLight(const App& app) {
    double k = SkyDaylight(app);
    for (const Body& b : app.B) {
        V3 rel = app.cam.pos - b.pos;
        double r = b.d.radius, d = Len(rel);
        if (&b == &app.B[B_SUN] || r <= 0 || d > r * 1.6) continue;
        double near = std::min(1.0, (1.6 - d / r) / 0.4), el = Dot(Norm(rel), Norm(app.B[B_SUN].pos - b.pos));
        k = std::max(k, near * std::max(0.0, std::min(1.0, (el + 0.05) / 0.15)));
    }
    return k;
}

// 天頂の空の明るさ log10(cd/m²) の目安（地球。太陽高度 deg ごと）: 昼 約 4,000、日の入り 約 500、市民薄明の終わり（−6°）約 3、
// 航海薄明の終わり（−12°）約 0.01、天文薄明の終わり（−18°）約 0.0003（夜空）。値は代表的な観測値からの目安
static double TwilightLogLum(double sunAltDeg) {
    static const double H[] = {-18, -15, -12, -9, -6, -3, 0, 10}, L[] = {-3.5, -3.0, -2.0, -0.8, 0.5, 1.6, 2.7, 3.6};
    const int n = sizeof H / sizeof H[0];
    if (sunAltDeg <= H[0]) return L[0];
    if (sunAltDeg >= H[n - 1]) return L[n - 1];
    int i = 0;
    while (sunAltDeg > H[i + 1]) i++;
    return L[i] + (L[i + 1] - L[i]) * (sunAltDeg - H[i]) / (H[i + 1] - H[i]);
}
// 目で見える一番暗い等級（点の天体）: 空の明るさ（上の目安。日食で欠けた分は暗く）から。昼 −4 等（金星がやっと）、
// 日の入り −3.2 等、市民薄明の終わり 0.3 等、航海薄明の終わり 3.5 等、夜は星表の 8.5 等まで（これまでどおりすべて）。
// 大気の外では制限なし、金星の雲・タイタンのもやの下では何も見えない
static double LimitingMag(const App& app) {
    for (const Body& v : app.B)
        if (const HazeWorld* hw = HazeWorldOf(v.d))
            if (Len(app.cam.pos - v.pos) < v.d.radius + hw->top) return -30;
    double density, sunEl;
    V3 up;
    const SkyAtmosphere* a = CameraAtmosphere(app, &density, &up, &sunEl);
    if (!a) return 99;
    double logL = TwilightLogLum(std::asin(std::max(-1.0, std::min(1.0, TwilightSinEl(*a, sunEl)))) / DEG) +
                  std::log10(std::max(1.0 - CamSunCover(app), 1e-5));   // 皆既は昼の 10 万分の 1（空の色と同じ）
    static const double LL[] = {-3.5, -3.0, -2.0, -0.8, 0.5, 1.6, 2.7, 3.6}, M[] = {8.5, 5.2, 3.5, 2.0, 0.3, -1.8, -3.2, -4.0};
    const int n = sizeof LL / sizeof LL[0];
    double m = M[0];
    if (logL >= LL[n - 1]) m = M[n - 1];
    else if (logL > LL[0]) {
        int i = 0;
        while (logL > LL[i + 1]) i++;
        m = M[i] + (M[i + 1] - M[i]) * (logL - LL[i]) / (LL[i + 1] - LL[i]);
    }
    double k = std::min(1.0, density * 2.0);   // 上空ほど空が暗い
    return k > 0 ? std::max(-4.0, m + (1 - k) * (12 - m) - PadGlareMag(app)) : 99;
}
// 等級 mag の点が見える割合（限界より 1 等明るければすべて）
static double StarVisibility(double mag, double limit) { return std::max(0.0, std::min(1.0, limit - mag)); }

// 明るさの自動調整（露出）: 地表の近くでは、真下の地面に当たる光（直射 + 空の光。シェーダの sunTint・skyL と同じ式、太陽が
// 真上の時を 1）が弱いほど画面を明るくし、白い物が白く写るようにする（光の -0.7 乗、最大 2.2 倍）。場面の平均で決めると雪原が
// 灰色に写るので、光の強さで決める。目は明るい夕焼けの空にも合わせるので、太陽高度 2〜12° で弱めて日の入りで 1。宇宙からと夜は 1
static double ExposureTarget(const App& app) {
    const Cam& c = app.cam;
    int best = -1;
    double bestK = 1e300;
    for (size_t i = 0; i < app.B.size(); i++) {
        const BodyDef& d = app.B[i].d;
        if (d.kind != KIND_ROCKY && d.kind != KIND_EARTH) continue;
        double k = SurfaceDist(app.B[i], c.pos) / d.radius;
        if (k < bestK) { bestK = k; best = (int)i; }
    }
    if (best < 0 || bestK > 0.01 || HazeWorldOf(app.B[best].d)) return 1;
    const Body& b = app.B[best];
    V3 up = Norm(c.pos - b.pos);
    double el = Dot(up, Norm(app.B[HostStar(app.B, best)].pos - c.pos));
    double e = std::max(el, 0.0), illum = e;
    for (const SkyAtmosphere& a : SKY_ATM)
        if (a.body == best) {
            double m = std::min(1.0 / (e + 0.06), 7.0), ext[3] = {a.ext.x, a.ext.y, a.ext.z}, alb[3] = {a.alb.x, a.alb.y, a.alb.z};
            double w[3] = {0.3, 0.59, 0.11};
            illum = 0;
            for (int k = 0; k < 3; k++) {
                double tz = std::exp(-ext[k]), dz = a.down * alb[k] * (1 - tz) / tz;
                double sky = a.down * alb[k] * (1 - std::exp(-ext[k] * m)) / tz * e;
                illum += w[k] * (e * std::exp(-ext[k] * std::max(m - 1, 0.0)) + sky) / (1 + dz);
            }
        }
    double g = std::min(2.2, std::pow(std::max(illum, 0.1), -0.7));
    double day = std::max(0.0, std::min(1.0, (el - 0.035) / 0.17));
    double near = 1 - std::max(0.0, std::min(1.0, (bestK - 0.002) / 0.008));
    return 1 + (g - 1) * day * near;
}

// 露出の倍率を求めて、天体と自機のシェーダに渡す（3D を描く前に毎フレーム。シェーダの expo で掛ける）。空の明るさは見た目に
// 合わせた値で、明るい空にも目が合うので掛けない
static void UpdateExposure(App& app, float dt) {
    double t = ExposureTarget(app) * std::pow(1 + 0.17 * g_marsStorm, -0.7);   // 火星の砂嵐の下は暗い
    static V3 last(1e300, 0, 0);   // ワープ・共有リンクなどで 1 フレームに 100 km 以上動いた時はすぐ合わせる
    if (Len(app.cam.pos - last) > 100) app.exposure = (float)t;
    else app.exposure += (float)((t - app.exposure) * std::min(1.0, dt * 1.5));   // 目の順応のようにゆっくり
    last = app.cam.pos;
    PlanetUniform(app, app.locExposure, &app.exposure, SHADER_UNIFORM_FLOAT);
    SetShaderValue(app.shipShader, app.locShipExposure, &app.exposure, SHADER_UNIFORM_FLOAT);
}

static void DrawSkyAtmosphere(const App& app) {
    double density, sunEl;
    V3 up;
    const SkyAtmosphere* a = CameraAtmosphere(app, &density, &up, &sunEl);
    if (!a || !app.skyShader.id || density < 1e-5) return;   // 地球では高さ約 95 km まで（これより濃い所でやめると、空の色が一度に変わる）
    const Cam& c = app.cam;
    SetPassProjection(c, 1.0, 1e6);
    rlDisableDepthTest();
    rlDisableBackfaceCulling();
    Vector3 u = ToF(up), sd = ToF(Norm(app.B[B_SUN].pos - c.pos));
    float dens = (float)density;
    BeginShaderMode(app.skyShader);
    SetShaderValue(app.skyShader, app.locSkyUp, &u, SHADER_UNIFORM_VEC3);
    SetShaderValue(app.skyShader, app.locSkySun, &sd, SHADER_UNIFORM_VEC3);
    SetShaderValue(app.skyShader, app.locSkyBeta, &a->beta, SHADER_UNIFORM_VEC3);
    SetShaderValue(app.skyShader, app.locSkyMie, &a->mie, SHADER_UNIFORM_VEC3);
    SetShaderValue(app.skyShader, app.locSkyOzone, &a->ozone, SHADER_UNIFORM_VEC3);
    float vis = (float)(1.0 - CamSunCover(app));
    SetShaderValue(app.skyShader, app.locSkySunVis, &vis, SHADER_UNIFORM_FLOAT);
    SetShaderValue(app.skyShader, app.locSkyDensity, &dens, SHADER_UNIFORM_FLOAT);
    SetShaderValue(app.skyShader, app.locSkyDust, &a->dust, SHADER_UNIFORM_FLOAT);
    const int NU = 48, NV = 24;
    const double R = 1e5;
    rlBegin(RL_QUADS);
    rlColor4ub(255, 255, 255, 255);
    auto vtx = [&](int i, int j) {
        double lo = 2 * PI * i / NU, la = PI * (0.5 - (double)j / NV);
        V3 p = V3(std::cos(la) * std::cos(lo), std::sin(la), std::cos(la) * std::sin(lo)) * R;
        rlVertex3f((float)p.x, (float)p.y, (float)p.z);
    };
    for (int j = 0; j < NV; j++)
        for (int i = 0; i < NU; i++) {
            vtx(i, j); vtx(i, j + 1); vtx(i + 1, j + 1); vtx(i + 1, j);
        }
    rlEnd();
    EndShaderMode();
    rlEnableBackfaceCulling();
    rlEnableDepthTest();
}

// ---------------------------------------------------------------- 音楽の選曲
// 一番近い天体（表面までの距離）の曲。月以外の衛星は母惑星の曲。冥王星とカロン・準惑星・小惑星・彗星は無音
// （冥王星の曲は後年の別の作曲者の作品で著作権が残っている）
static int MusicTrackOf(const App& app, int body) {
    if (body == B_MOON) return 9;
    if (app.B[body].d.parent > 0) body = app.B[body].d.parent;
    switch (body) {
        case B_SUN: return 7;
        case B_EARTH: return 8;
        case B_MERCURY: return 0;
        case B_VENUS: return 1;
        case B_MARS: return 2;
        case B_JUPITER: return 3;
        case B_SATURN: return 4;
        case B_URANUS: return 5;
        case B_NEPTUNE: return 6;
        default: return -1;
    }
}

// 音量: ワープの到着点（半径の約 3 倍）付近まで最大、影響圏の端で 0（対数で滑らかに減らす）
static void ChooseMusic(const App& app, int* track, float* vol) {
    V3 sw = ShipWorld(app);
    int nearest = -1;
    double best = 1e300;
    for (size_t i = 0; i < app.B.size(); i++) {
        if (app.B[i].d.probe >= 0) continue;  // 探査機に寄り添っていても、近くの惑星の曲を流す
        double d = SurfaceDist(app.B[i], sw);
        if (d < best) { best = d; nearest = (int)i; }
    }
    *track = nearest >= 0 ? MusicTrackOf(app, nearest) : -1;
    *vol = 0;
    if (*track < 0) return;
    // 音量の基準は曲の天体（月以外の衛星の近くでは母惑星）
    int planet = (nearest != B_MOON && app.B[nearest].d.parent > 0) ? app.B[nearest].d.parent : nearest;
    const Body& p = app.B[planet];
    double D = Len(p.pos - sw), nearD = ArrivalDistance(p) * 1.5;
    double farD = planet == B_SUN ? AU_KM : std::max(p.soi, nearD * 20);   // 太陽は影響圏が無限なので 1 AU で消す
    double k = D <= nearD ? 1.0 : 1.0 - std::log(D / nearD) / std::log(farD / nearD);
    k = std::max(0.0, std::min(1.0, k));
    *vol = (float)std::pow(k, 1.5);
}

// 画質ごとの描画解像度と模様の細かさ（1 画素の大きさに掛ける。大きいほど細部を省いて軽くなる）
static const float QUALITY_SCALE[3] = {0.6f, 1.0f, 1.0f};
static const float QUALITY_DETAIL[3] = {2.5f, 1.8f, 1.0f};

// ブラウザ版: 描くのに時間がかかる時は 3D の解像度を自動で下げる。ブラウザが画面を描き替える間隔 present（秒。GPU が
// 追いつかない時はこれが延びる）が 28 ms（約 36 fps）を超えたら 1 割ずつ下げる（0.5 倍、3D の縦 360 画素まで）。
// 下げて 1.2 秒たっても速くならなければ（GPU ではなく CPU で時間がかかっている）元に戻し、その重さのうちは下げない。
// 余裕のある状態（20 ms 未満）が続いたら 1 割ずつ戻す。戻した直後にまた下げた時は、次に戻すまでの待ちを倍にする
// （行ったり来たりしないように）。地図の読み込みなどの一時的な引っかかり（0.25 秒を超える間隔）は除く
static void UpdateAutoRes(App& app, double dt, double present) {
    static double since = 0, wait = 3, raised = -1, before = 0, cpuAvg = 0;
    static float trialFrom = -1;
    if (dt <= 0 || dt > 0.25 || present <= 0 || present > 0.25) return;
    since += dt;
    if (raised >= 0) raised += dt;
    if (cpuAvg > 0 && present < cpuAvg * 0.8) cpuAvg = 0;   // 軽くなった（場面が変わった）
    float lo = std::max(0.5f, std::min(1.0f, 360.0f / (std::max(1, GetScreenHeight()) * QUALITY_SCALE[app.quality])));
    if (trialFrom > 0) {   // 下げた効き目を見る
        if (since < 1.2) return;
        if (present > before * 0.97) {
            app.autoRes = trialFrom;
            cpuAvg = before;
        }
        trialFrom = -1;
        since = 0;
    } else if (present > 0.028 && since > 0.6 && app.autoRes > lo && !(cpuAvg > 0 && present < cpuAvg * 1.2)) {
        before = present;
        trialFrom = app.autoRes;
        app.autoRes = std::max(lo, app.autoRes * 0.9f);
        if (raised >= 0 && raised < 5) wait = std::min(wait * 2, 60.0);
        raised = -1;
        since = 0;
    } else if (present < 0.020 && since > wait && app.autoRes < 1) {
        app.autoRes = std::min(1.0f, app.autoRes / 0.9f);
        if (app.autoRes > 0.99f) app.autoRes = 1;
        raised = 0;
        since = 0;
    }
}

// 天体 i に影を落としうる天体（母天体・兄弟の衛星・自分の衛星）を最大 4 つシェーダへ渡す
static void SetOccluders(App& app, int i, double s) {
    const Body& b = app.B[i];
    float data[16] = {0};
    int n = 0;
    if (b.d.kind != KIND_STAR) {
        const Body& star = app.B[HostStar(app.B, i)];
        V3 L = Norm(star.pos - b.pos);
        double sunAng = star.d.radius / Len(star.pos - b.pos);
        struct Cand { int j; double k; };
        std::vector<Cand> cands;
        for (size_t j = 1; j < app.B.size(); j++) {
            const Body& o = app.B[j];
            if ((int)j == i || o.d.kind == KIND_STAR) continue;   // 太陽系の外の惑星の母天体は恒星（影を落とさない）
            bool related = o.d.parent == i || (b.d.parent > 0 && ((int)j == b.d.parent || o.d.parent == b.d.parent));
            if (!related) continue;
            V3 v = o.pos - b.pos;
            double t = Dot(v, L);
            if (t <= 0) continue;
            double perp = Len(v - L * t), reach = o.d.radius + b.outer + t * sunAng;
            if (perp < reach) cands.push_back({(int)j, perp / reach});
        }
        std::sort(cands.begin(), cands.end(), [](const Cand& a, const Cand& c) { return a.k < c.k; });
        for (const Cand& cd : cands) {
            if (n == 4) break;
            const Body& o = app.B[cd.j];
            V3 cp = CamRel(app.cam, o.pos) * s;   // 陰影は元の位置で計算する（光行差はシェーダで頂点にだけ掛ける）
            bool atm = o.d.kind == KIND_EARTH;   // 大気で赤い光が回り込む（月食）
            data[n * 4 + 0] = (float)cp.x; data[n * 4 + 1] = (float)cp.y; data[n * 4 + 2] = (float)cp.z;
            data[n * 4 + 3] = (float)(o.d.radius * s) * (atm ? -1.0f : 1.0f);
            n++;
        }
        float sa = (float)sunAng;
        PlanetUniform(app, app.locSunAng, &sa, SHADER_UNIFORM_FLOAT);
    }
    if (n > 0) PlanetUniform(app, app.locOcc, data, SHADER_UNIFORM_VEC4, n);
    PlanetUniform(app, app.locOccN, &n, SHADER_UNIFORM_INT);
}

// 雲（もや）の層の下の空の明るさ（色ごと）。高さ h km、太陽の高さ sinEl（sin）。地表と層の下端の間・層の中は対数で
// 補間する。表示は目が慣れた明るさとして比を平方根で縮め、2 倍にする。太陽の高さで昼と夜が変わる（光は空全体から
// 来るので、太陽が低くても明るさの落ち方はゆるやか）
static Vector3 HazeSkyColor(const HazeWorld& hw, double h, double sinEl) {
    double lnE = h < hw.base ? std::log(hw.eSurf) + std::log(hw.eBase / hw.eSurf) * h / hw.base
                             : std::log(hw.eBase) * (1 - std::min(1.0, (h - hw.base) / (hw.top - hw.base)));
    double t = std::max(0.0, std::min(1.0, (sinEl + 0.05) / 0.25));
    double D = std::min(1.0, 2.0 * std::sqrt(std::exp(lnE))) * t * t * (3 - 2 * t) * (0.35 + 0.65 * std::max(0.0, sinEl));
    double k = std::min(1.0, h / hw.top);
    return {(float)(D * (hw.tint[0] + (1 - hw.tint[0]) * k)), (float)(D * (hw.tint[1] + (1 - hw.tint[1]) * k)),
            (float)(D * (hw.tint[2] + (1 - hw.tint[2]) * k))};
}

#include "plumes.h"   // エンケラドゥスの噴水とイオの噴煙
#include "exhaust.h"  // 噴射の炎
#include "reentry.h"  // 大気圏突入の光
#include "skyglow.h"
#include "limbair.h"
#include "aurora.h"
#include "nlc.h"
#include "giant_aurora.h"
#include "marsfrost.h"
#include "clouds.h"
#include "lightning.h"
#include "jupiter_lightning.h"
#include "marsdust.h"   // 火星の塵の量とつむじ風
#include "ringice.h"  // 近くの環と氷の粒
#include "dunes.h"    // 地球の砂丘

static void DrawBodies(App& app) {
    g_cl.drawn = false;   // 前のコマの立体の雲を、地球を描かないコマで使わないように
    const Cam& c = app.cam;
    // 光速に近い時は、天体の頂点ごとに光行差を掛ける（シェーダ）。天体全体を動かさないので、近くの大きな天体も正しく歪む
    Relativity rv = GetRelativity(app);
    float rb = rv.on ? (float)rv.beta : 0.0f;
    Vector3 rd = ToF(rv.on ? rv.v : V3(0, 0, -1));
    PlanetUniform(app, app.locRelBeta, &rb, SHADER_UNIFORM_FLOAT);
    PlanetUniform(app, app.locRelDir, &rd, SHADER_UNIFORM_VEC3);
    struct Item { int i; double dist; };
    std::vector<Item> items;
    for (size_t i = 0; i < app.B.size(); i++) {
        const Body& b = app.B[i];
        V3 rel = CamRel(c, b.pos);
        double dist = Len(rel);
        if (b.d.probe >= 0 || b.d.lander >= 0 || b.d.apollo >= 0) continue;  // 探査機・着陸機・アポロの機体は DrawProbes で描く
        if (!rv.on && Dot(rel, c.fwd) < -std::max(b.outer, PlumeReach((int)i))) continue;   // 光速に近いと後ろの天体も前方に見えるので省かない
        if (b.outer / dist * c.focal < 0.8) continue;  // サブピクセルは 2D の点で描く
        items.push_back({(int)i, dist});
    }
    std::sort(items.begin(), items.end(), [](const Item& a, const Item& b) { return a.dist > b.dist; });

    for (const Item& it : items) {
        const Body& b = app.B[it.i];
        const BodyDef& d = b.d;
        V3 rel = CamRel(c, b.pos);
        double dist = it.dist;
        double s = 100.0 / dist;
        double rPol = d.radius * (1 - d.flattening);
        // near: 最も近い表面（環があればその外縁）より手前。near は視線方向の奥行きなので、画面の隅では距離の cos 倍になる分も見込む
        double alt = SurfaceDist(b, c.pos);
        double nearK = 0.9 * c.focal / std::sqrt(c.focal * c.focal + 0.25 * (c.W * c.W + c.H * c.H));
        double nearKm = (dist > b.outer && b.outer > d.radius) ? std::min(alt, dist - b.outer) * nearK : alt * std::min(0.5, nearK);
        const HazeWorld* hw = HazeWorldOf(d);
        bool under = hw && dist - d.radius < hw->top;   // 雲（もや）の層の上端より下
        if (under)   // 層の下からは、すぐ上の層の殻も切り取らない
            nearKm = std::min(nearKm, std::max(0.05, (std::max(d.radius + hw->top, dist + 1) * 0.9998 - dist) * nearK));
        if (b.shape >= 0 || b.terrain >= 0) nearKm = std::min(nearKm, NearestGround(b, c.pos, alt) * nearK);   // くぼみや崖では、真下より横の壁が近い
        nearKm = std::max(nearKm, dist * 1e-7);
        if (it.i == B_EARTH || it.i == B_MARS) UpdateDunes(app, it.i);
        if (it.i == B_EARTH) MarchClouds(app);
        SetPassProjection(c, nearKm * s, (dist + b.outer) * s * 1.01);
        ClearDepth();

        V3 L = d.kind == KIND_STAR ? V3(0, 1, 0) : Norm(app.B[HostStar(app.B, it.i)].pos - b.pos);
        V3 Lobj(Dot(L, b.ex), Dot(L, b.pole), Dot(L, b.ez));
        Vector3 lf = ToF(L), lo = ToF(Lobj);
        Vector3 c1 = {d.c1.r, d.c1.g, d.c1.b}, c2 = {d.c2.r, d.c2.g, d.c2.b}, atm = {d.atm.r, d.atm.g, d.atm.b};
        if (d.kind == KIND_STAR && StarSurface(d) <= 1) {
            // 太陽型・赤色矮星の表面の色: 恒星の色は太陽の色との比で決めてある。太陽の色（d.c1。地上で見るような黄色み）を、
            // 宇宙から見た太陽の表面の色（5,772 K の黒体の色。わずかに暖かい白）に置き換える（一番明るい色を 1 のまま）。
            // これで表面の色は、その星の温度の黒体の色になる。高温の星は青白さを強めてあるので（solar_data.h）、そのまま
            Col3 w = TempColor(5772), s = app.B[B_SUN].d.c1;
            auto white = [&](Vector3 v) {
                Vector3 r = {v.x * w.r / s.r, v.y * w.g / s.g, v.z * w.b / s.b};
                float m = std::max(std::max(v.x, v.y), v.z) / std::max(std::max(r.x, r.y), r.z);
                return Vector3{r.x * m, r.y * m, r.z * m};
            };
            c1 = white(c1);
            c2 = white(c2);
        }
        double airDensity, airSunEl;
        V3 airUp;
        if (it.i == B_SUN && CameraAtmosphere(app, &airDensity, &airUp, &airSunEl)) {
            // 大気の中から見た太陽: 地平線に近いほど橙〜赤く。目で見る太陽は画面の白よりずっと明るいので、円盤は 3 倍の明るさで
            // 白く飛ばす（周辺減光の縁も白く写る。金環日食の環など）。宇宙からは表面の模様が見える明るさのまま
            Col3 k = ColorThroughAir(SunTransmission(app));
            c1 = {c1.x * k.r * 3, c1.y * k.g * 3, c1.z * k.b * 3};
            c2 = {c2.x * k.r * 3, c2.y * k.g * 3, c2.z * k.b * 3};
        }
        // 大気の縁の光は外から見た時だけ（地表付近では地面全体が光ってしまう）
        float atmK = (float)std::min(1.0, std::max(0.0, alt / (d.radius * 0.05)));
        float params[4] = {(float)d.kind, d.bands, (float)(it.i * 7.31), d.atmStrength * atmK};
        if (d.kind == KIND_STAR) {   // 恒星: y は表面の描き方、w はフレア（整数部が通し番号、小数部が明るさ）
            int seq;
            double fl = FlareLevel(b, it.i, app.tDays, &seq);
            params[1] = (float)StarSurface(d);
            params[3] = fl > 0.01 ? (float)(seq % 4096) + (float)std::min(0.99, fl) : 0.0f;
        }
        PlanetUniform(app, app.locLight, &lf, SHADER_UNIFORM_VEC3);
        // 本体の描画では自転込みの座標系での太陽方向（環の影に使う）
        {
            double cw = std::cos(b.spin), sw = std::sin(b.spin);
            V3 X = b.ex * cw - b.ez * sw, Z = b.ex * sw + b.ez * cw;
            Vector3 ls = ToF(V3(Dot(L, X), Dot(L, b.pole), Dot(L, Z)));
            PlanetUniform(app, app.locLightObj, &ls, SHADER_UNIFORM_VEC3);
        }
        SetOccluders(app, it.i, s);
        {   // 太陽の黒点の活動（日付ごとの黒点数と周期の中の位置。ほかの恒星は既定の模様）
            float si[4] = {-1, 0, 0, 0};
            if (it.i == B_SUN) {
                double ssn, x;
                SunspotActivity(2000 + app.tDays / 365.25, &ssn, &x);
                si[0] = (float)(ssn / 200.0);
                si[1] = (float)(28.0 - 20.0 * x);   // シュペーラーの法則: 周期の初めは 30° 近く、終わりは 8° 近く
                si[2] = 7.0f;
            }
            PlanetUniform(app, app.locSunInfo, si, SHADER_UNIFORM_VEC4);
        }
        {   // 木星の衝突痕（シューメーカー・レビー第 9 彗星。1994 年 7 月）: 衝突から 1 時間で広がり、2 か月ほどで横に広がりながら
            // 数か月かけて薄れる（見た目の目安）
            float sc[80] = {0}, info[4] = {0, 0, 0, 0};
            int n = 0;
            if (it.i == B_JUPITER && (int)app.sl9Dirs.size() == SL9_COUNT)
                for (int k = 0; k < SL9_COUNT && n < 20; k++) {
                    double age = app.tDays - SL9[k].t;
                    if (age < 0 || age > 400) continue;
                    double r = SL9[k].size * std::min(1.0, age * 24 + 0.05) * (1 + age / 60);
                    sc[n * 4 + 0] = (float)app.sl9Dirs[k].x; sc[n * 4 + 1] = (float)app.sl9Dirs[k].y;
                    sc[n * 4 + 2] = (float)app.sl9Dirs[k].z; sc[n * 4 + 3] = (float)r;
                    n++;
                }
            if (n > 0) {
                double age0 = app.tDays - SL9[0].t;
                info[0] = (float)n;
                info[1] = (float)(0.85 * std::exp(-std::max(0.0, age0) / 120));
                PlanetUniform(app, app.locScars, sc, SHADER_UNIFORM_VEC4, 20);
            }
            PlanetUniform(app, app.locScarCount, info, SHADER_UNIFORM_VEC4);
        }
        PlanetUniform(app, app.locC1, &c1, SHADER_UNIFORM_VEC3);
        PlanetUniform(app, app.locC2, &c2, SHADER_UNIFORM_VEC3);
        PlanetUniform(app, app.locAtm, &atm, SHADER_UNIFORM_VEC3);
        PlanetUniform(app, app.locParams, params, SHADER_UNIFORM_VEC4);
        float mapLatK = (float)((1 - d.flattening) * MapLatScale(d) - 1);   // シェーダの mapDir
        PlanetUniform(app, app.locMapLatK, &mapLatK, SHADER_UNIFORM_FLOAT);
        float oppB0 = d.atmStrength > 0 ? 0.0f : 1.0f;   // 衝効果は大気の無い天体だけ（シェーダの oppB0）
        PlanetUniform(app, app.locOppB0, &oppB0, SHADER_UNIFORM_FLOAT);
        float el[4] = {0, 1, 0, 0};
        if (it.i == B_MOON) EarthLight(app, el);
        PlanetUniform(app, app.locEarthLit, el, SHADER_UNIFORM_VEC4);
        // 模様の細かさは 1 画素の大きさで決める。地球の雲は高度 10〜35 km で消える（地表付近で地面が白く覆われないように）
        float cloudK = (float)std::min(1.0, std::max(0.0, (alt - d.radius * 0.0015) / (d.radius * 0.004)));
        int style = d.style;
        float cv[4] = {0, 0, (float)d.radius, 0};   // 立体の雲（clouds.h）
        if (it.i == B_EARTH && g_cl.drawn) {
            cv[0] = 2, cv[1] = g_cl.base;
            cv[3] = (float)std::min(1.0, std::max(0.0, (g_cl.base + 1.9 - alt) / 0.8));   // 雲底（1.1 km）から層の中ほどまで
            PlanetUniform(app, app.locCloudClear, g_cl.clear, SHADER_UNIFORM_VEC4);
            app.mat.maps[MATERIAL_MAP_BRDF].texture = g_cl.noise;
            const int slot = 11;   // 材質の画像の枠（0〜10）の次に、直接つなぐ
            PlanetUniform(app, app.locCloudImg, &slot, SHADER_UNIFORM_INT);
            rlActiveTextureSlot(slot);
            rlEnableTexture(g_cl.rt.texture.id);
            rlActiveTextureSlot(0);
        }
        PlanetUniform(app, app.locCloudVol, cv, SHADER_UNIFORM_VEC4);
        DuneUniforms(app, it.i);
        // 実データのある天体はシェーダの texture0 / texture1 に割り当てる
        if (d.style == S_EARTH && app.earthTex) {
            style = S_EARTH_TEX;
            app.mat.maps[MATERIAL_MAP_DIFFUSE].texture = app.earthColor;
            app.mat.maps[MATERIAL_MAP_SPECULAR].texture = app.earthData;
            bool season = app.earthMonths.id && app.earthClouds.id;
            if (season) {
                app.mat.maps[MATERIAL_MAP_NORMAL].texture = app.earthClouds;
                app.mat.maps[MATERIAL_MAP_ROUGHNESS].texture = app.earthMonths;
            }
            float info2[4] = {0, 0, EarthMonth(app.tDays), season ? 1.0f : 0.0f};
            PlanetUniform(app, app.locMapInfo2, info2, SHADER_UNIFORM_VEC4);
        } else if (d.style == S_MOON && app.moonTex) {
            style = S_MOON_TEX;
            app.mat.maps[MATERIAL_MAP_DIFFUSE].texture = app.moonColor;
            app.mat.maps[MATERIAL_MAP_SPECULAR].texture = app.moonData;
            // 岩の多さ（texture2。mapInfo2.w が 1 の時だけ使う）
            app.mat.maps[MATERIAL_MAP_NORMAL].texture = app.moonRock;
            float info2[4] = {0, 0, 0, app.moonRock.id ? 1.0f : 0.0f};
            PlanetUniform(app, app.locMapInfo2, info2, SHADER_UNIFORM_VEC4);
        } else if (b.map >= 0) {
            const App::BodyMap& m = app.maps[b.map];
            style = S_MAPPED;
            app.mat.maps[MATERIAL_MAP_DIFFUSE].texture = m.color;
            app.mat.maps[MATERIAL_MAP_SPECULAR].texture = m.height ? m.data : m.color;
            app.mat.maps[MATERIAL_MAP_NORMAL].texture = m.mask;
            float info[4] = {1.0f / std::max(0.05f, m.mean), (float)m.kind, m.height ? (m.wide ? 2.0f : 1.0f) : 0.0f, (float)d.radius};
            // 木星の地図は大赤斑が経度 0° にあるので、大赤斑の今の西経（体系 II）だけ回す
            float shift = it.i == B_JUPITER ? (float)(GreatRedSpotLon(app.tDays) * DEG) : 0.0f;
            // 火星: 熱慣性（texture3。mapInfo2.w が 1 の時だけ使う）
            bool ti = it.i == B_MARS && app.marsTi.id;
            if (ti) app.mat.maps[MATERIAL_MAP_ROUGHNESS].texture = app.marsTi;
            if (it.i == B_MARS) {
                float fr[2][4];
                MarsFrost(app, fr);
                PlanetUniform(app, app.locFrost, fr, SHADER_UNIFORM_VEC4, 2);
            }
            float info2[4] = {(float)d.style, shift, m.liquid ? 1.0f : 0.0f, ti ? 1.0f : 0.0f};
            PlanetUniform(app, app.locMapInfo, info, SHADER_UNIFORM_VEC4);
            PlanetUniform(app, app.locMapInfo2, info2, SHADER_UNIFORM_VEC4);
        }
        float detail[4] = {(float)style, (float)(QUALITY_DETAIL[app.quality] / (c.focal * d.radius * s)), (float)app.tDays, cloudK};
        PlanetUniform(app, app.locDetail, detail, SHADER_UNIFORM_VEC4);
        // 大気のある天体: 日光の色と、カメラが同じ大気の中にいる時のかすみ
        {
            Vector3 beta = {0, 0, 0}, mie = {0, 0, 0}, ozone = {0, 0, 0}, up = {0, 1, 0}, alb = {0, 0, 0};
            float ext[4] = {0, 0, 0, 0}, dust = 0;
            float haze[4] = {0, (float)(1.0 / s), 1, 1};
            for (const SkyAtmosphere& a : SKY_ATM)
                if (a.body == it.i) {
                    beta = a.beta;
                    mie = a.mie;
                    ozone = a.ozone;
                    ext[0] = a.ext.x, ext[1] = a.ext.y, ext[2] = a.ext.z, ext[3] = a.down;
                    alb = a.alb;
                    dust = a.dust;
                    double density, sunEl;
                    V3 u;
                    if (CameraAtmosphere(app, &density, &u, &sunEl) == &a) {
                        haze[0] = (float)density;
                        haze[2] = (float)a.H;
                        haze[3] = (float)(1.0 - CamSunCover(app));
                        up = ToF(u);
                    }
                }
            PlanetUniform(app, app.locAtmBeta, &beta, SHADER_UNIFORM_VEC3);
            PlanetUniform(app, app.locAtmMie, &mie, SHADER_UNIFORM_VEC3);
            PlanetUniform(app, app.locAtmOzone, &ozone, SHADER_UNIFORM_VEC3);
            PlanetUniform(app, app.locAtmExt, ext, SHADER_UNIFORM_VEC4);
            PlanetUniform(app, app.locAtmAlb, &alb, SHADER_UNIFORM_VEC3);
            PlanetUniform(app, app.locAtmDust, &dust, SHADER_UNIFORM_FLOAT);
            PlanetUniform(app, app.locAtmHaze, haze, SHADER_UNIFORM_VEC4);
            PlanetUniform(app, app.locCamUp, &up, SHADER_UNIFORM_VEC3);
        }
        {   // カメラのいる大気の外の天体（地上から見た月など）: その大気を通して見る
            float air[4] = {0, 1, 0, 0}, ext[4] = {0, 0, 0, 0}, night = 0, dust = 0;
            Vector3 beta = {0, 0, 0}, mie = {0, 0, 0}, ozone = {0, 0, 0};
            double density, sunEl;
            V3 u;
            if (const SkyAtmosphere* a = CameraAtmosphere(app, &density, &u, &sunEl); a && a->body != it.i) {
                air[0] = (float)u.x, air[1] = (float)u.y, air[2] = (float)u.z, air[3] = (float)density;
                ext[0] = a->ext.x, ext[1] = a->ext.y, ext[2] = a->ext.z, ext[3] = (float)(1.0 - CamSunCover(app));
                beta = a->beta, mie = a->mie, ozone = a->ozone, dust = a->dust;
                // 夜の空では目が暗さに慣れ、月はまぶしいほど明るく白く見える（満月の明るさは約 2,500 cd/m²、夜空はその 10 万分の 1
                // 以下）。昼の空の明るさで見る時より明るく持ち上げる（満月の高地がほぼ白、海は暗く見分けられる。持ち上げ方は目安）
                night = (float)((1.0 - SkyDaylight(app)) * InAir(app));
            }
            PlanetUniform(app, app.locThruAir, air, SHADER_UNIFORM_VEC4);
            PlanetUniform(app, app.locThruExt, ext, SHADER_UNIFORM_VEC4);
            PlanetUniform(app, app.locThruBeta, &beta, SHADER_UNIFORM_VEC3);
            PlanetUniform(app, app.locThruMie, &mie, SHADER_UNIFORM_VEC3);
            PlanetUniform(app, app.locThruOzone, &ozone, SHADER_UNIFORM_VEC3);
            PlanetUniform(app, app.locThruNight, &night, SHADER_UNIFORM_FLOAT);
            PlanetUniform(app, app.locThruDust, &dust, SHADER_UNIFORM_FLOAT);
        }
        int ri = -1;   // 環（RingSets() の番号）
        for (size_t k = 0; k < RingSets().size(); k++)
            if (RingSets()[k].body == it.i) ri = (int)k;
        if (d.rings && ri >= 0) {   // 本体に落ちる環の影（土星）
            app.mat.maps[MATERIAL_MAP_ROUGHNESS].texture = app.ringTex[ri];
            SetRingInfo(app, RingSets()[ri]);
        }
        // 地表近くは標高の分だけ持ち上げた地形の格子で描く（地図の画像を割り当てた時だけ。遠くでは山の高さは 1 画素に満たない）
        int texW = 0, texH = 0;
        if (b.terrain >= 0 && b.shape < 0 && dist < d.radius * 8) {
            if (style == S_EARTH_TEX) texW = app.earthData.width, texH = app.earthData.height;
            else if (style == S_MOON_TEX) texW = app.moonData.width, texH = app.moonData.height;
            else if (style == S_MAPPED && app.maps[b.map].height) texW = app.maps[b.map].data.width, texH = app.maps[b.map].data.height;
        }
        // 金星・タイタン: 地表は雲（もや）の層の上端より下にいる時だけ描き、層を重ねる（HazeWorld）
        if (under) {
            double h = std::max(0.0, dist - d.radius);
            Vector3 sky = HazeSkyColor(*hw, h, Dot(rel * (-1.0 / dist), L));
            float ha[4] = {1, (float)(1.0 / s), (float)h, h > hw->base ? hw->layerBeta : hw->lowBeta};
            float hb[4] = {hw->beta[0], hw->beta[1], hw->beta[2], (float)hw->H};
            Vector3 g1 = {hw->g1.r, hw->g1.g, hw->g1.b}, g2 = {hw->g2.r, hw->g2.g, hw->g2.b};
            float pv[4] = {params[0], params[1], params[2], 0};
            PlanetUniform(app, app.locHazeSky, &sky, SHADER_UNIFORM_VEC3);
            const float clear = (float)HazeClearRadius(std::max(0.0, alt));
            PlanetUniform(app, app.locHazeClear, &clear, SHADER_UNIFORM_FLOAT);
            PlanetUniform(app, app.locHazeAir, ha, SHADER_UNIFORM_VEC4);
            PlanetUniform(app, app.locHazeBeta, hb, SHADER_UNIFORM_VEC4);
            PlanetUniform(app, app.locC1, &g1, SHADER_UNIFORM_VEC3);
            PlanetUniform(app, app.locC2, &g2, SHADER_UNIFORM_VEC3);
            PlanetUniform(app, app.locParams, pv, SHADER_UNIFORM_VEC4);
        }
        if (hw && !under) {
        } else if (texW > 0) DrawTerrain(app, b, rel, dist, alt, s, texW, texH);
        else DrawPlanetMesh(app, b.shape >= 0 ? app.shapeMesh[b.shape] : app.sphere, BodyMatrix(b, rel * s, d.radius * s, rPol * s, b.spin));
        if (hw) {   // 雲（もや）の層: 外からは今までの模様（ガス惑星と同じ描き方）、下からは一様な曇り空
            float ha0[4] = {0, 0, 0, 0};
            PlanetUniform(app, app.locHazeAir, ha0, SHADER_UNIFORM_VEC4);
            PlanetUniform(app, app.locC1, &c1, SHADER_UNIFORM_VEC3);
            PlanetUniform(app, app.locC2, &c2, SHADER_UNIFORM_VEC3);
            double above = dist - d.radius - hw->top;
            float pc[4] = {under ? 6.0f : (float)KIND_GAS, d.bands, params[2],
                           d.atmStrength * (float)std::min(1.0, std::max(0.0, above / (d.radius * 0.05)))};
            float dc[4] = {(float)d.style, detail[1], detail[2], detail[3]};
            PlanetUniform(app, app.locParams, pc, SHADER_UNIFORM_VEC4);
            PlanetUniform(app, app.locDetail, dc, SHADER_UNIFORM_VEC4);
            // 下から見る時は、球の面の中ほどが半径より内側に入る分（約 0.015%）を見込んで、カメラより確実に上に置く
            double rc = (under ? std::max(d.radius + hw->top, dist + 1) / (1 - 2e-4) : d.radius + hw->top) * s;
            if (under) rlDisableBackfaceCulling();
            DrawPlanetMesh(app, app.sphere, BodyMatrix(b, rel * s, rc, rc, b.spin));
            if (under) rlEnableBackfaceCulling();
        }

        if (d.style == S_TITAN && !under) {   // 上空のもやの層（地表から 約 500 km 上。縁でだけ見える）
            float hp[4] = {5.0f, 0, 0, 0.7f};
            Vector3 hc = {0.50f, 0.66f, 0.95f};
            PlanetUniform(app, app.locParams, hp, SHADER_UNIFORM_VEC4);
            PlanetUniform(app, app.locC1, &hc, SHADER_UNIFORM_VEC3);
            DrawPlanetMesh(app, app.sphere, BodyMatrix(b, rel * s, d.radius * 1.19 * s, d.radius * 1.19 * s, 0));
        }
        if (ri >= 0 && app.ringTex[ri].id) {
            const RingSet& rs = RingSets()[ri];
            float rp[4] = {4.0f, (float)d.radius, 0, 0};
            Vector3 rc1 = {rs.c1.r, rs.c1.g, rs.c1.b}, rc2 = {rs.c2.r, rs.c2.g, rs.c2.b};
            app.mat.maps[MATERIAL_MAP_ROUGHNESS].texture = app.ringTex[ri];
            SetRingInfo(app, rs);
            PlanetUniform(app, app.locC1, &rc1, SHADER_UNIFORM_VEC3);
            PlanetUniform(app, app.locC2, &rc2, SHADER_UNIFORM_VEC3);
            PlanetUniform(app, app.locParams, rp, SHADER_UNIFORM_VEC4);
            PlanetUniform(app, app.locLightObj, &lo, SHADER_UNIFORM_VEC3);
            rlDisableBackfaceCulling();
            DrawPlanetMesh(app, app.ringMesh[ri], BodyMatrix(b, rel * s, d.radius * s, d.radius * s, 0));
            rlEnableBackfaceCulling();
            if (!rv.on) DrawRingIce(app, b, rs, app.ringTex[ri], rel, nearKm, Lobj);
        }
        if (!rv.on) DrawPlumes(app, it.i);
        if (it.i == B_MARS) DrawMarsVeil(app, rel), DrawMarsDevils(app, nearKm * s, (dist + b.outer) * s * 1.01, s);
        if (it.i == B_EARTH) DrawClouds(app, nearKm * s, (dist + b.outer) * s * 1.01, s);
        if (it.i == B_EARTH) DrawLightning(app, s);
        if (it.i == B_JUPITER) DrawJupiterLightning(app, s);
        if (it.i == B_EARTH) DrawLimbAir(app), DrawAirglow(app, true), DrawNlc(app, true), DrawAurora(app, true);
        if (it.i == B_JUPITER || it.i == B_SATURN) DrawGiantAurora(app, it.i);
    }
}

static const int SKIP_CRAFT = -2;   // Occluded の skip: 探査機や宇宙船の機体では隠れない（小さいので一部が隠れるだけ。ドッキングや分離のすぐ後は中心が重なる）
static const int SKIP_CRAFT_SHAPES = -3;   // 同じく、実際の形の天体も除く（形のまま調べる CraftSunny 用）
static bool Occluded(const App& app, V3 from, V3 to, int self, int skip = -1);

// 一番明るく見える恒星（太陽系の中では太陽）
static int BrightestStar(const App& app, V3 from, double* mag) {
    int best = B_SUN;
    *mag = 1e9;
    for (size_t i = 0; i < app.B.size(); i++) {
        if (app.B[i].d.kind != KIND_STAR) continue;
        double m = StarApparentMag(app.B[i].d, Len(app.B[i].pos - from));
        if (m < *mag) { *mag = m; best = (int)i; }
    }
    return best;
}

// 金星の雲・タイタンのもやの層の下か
static bool UnderHaze(const App& app, V3 p) {
    for (const Body& b : app.B)
        if (const HazeWorld* hw = HazeWorldOf(b.d))
            if (Len(p - b.pos) < b.d.radius + hw->top) return true;
    return false;
}

// 点 p の機体（大きさ r km）に恒星 star の光が届く割合。実際の形の天体は形のまま調べる（球とみなすと、平均の半径より低い
// くぼみや夜側の谷では天体の外と間違えて明るいままになる）。地面に置いた機体は、地面に埋まらない高さから調べる
static double ShapesSunny(const App& app, V3 p, V3 star, double r) {
    double lit = 1;
    for (const Body& b : app.B) {
        if (b.shape < 0 || !b.active) continue;
        const double R = g_shapes[b.shape].rmax + 2 * r;
        V3 rel = p - b.pos;
        const V3 u = Norm(star - p);
        const double t = -Dot(rel, u), d2 = Dot(rel, rel);
        if ((t < 0 && d2 > R * R) || d2 - t * t > R * R) continue;
        PushOutOfGround(b, &rel, r);
        lit = std::min(lit, ShapeSunny(g_shapes[b.shape], ToBodyAxes(b, rel), ToBodyAxes(b, u), r));
    }
    return lit;
}
// 自機の照明: 一番明るい恒星（天体の影に入ると消える。恒星の間では暗く）と、近くの天体からの照り返し
static int BodyNamed(const App& app, const char* en);
static void SetShipLighting(App& app, V3 shipWorld, double size = 0.001) {
    double mag;
    int si = BrightestStar(app, shipWorld, &mag);
    const Body& star = app.B[si];
    V3 sun = Norm(star.pos - shipWorld);
    // 冥王星から見た太陽（−19 等）までは今まで通りの明るさ。恒星の間（0 等ほど）では最低限の明るさ
    float sunK = Occluded(app, shipWorld, star.pos, si, SKIP_CRAFT_SHAPES) ? 0.0f : 1.05f * (float)ShapesSunny(app, shipWorld, star.pos, size) * (float)std::max(0.12, std::min(1.0, (-mag - 4.0) / 12.0));
    const Col3 &tc = star.d.c1, &sc = app.B[B_SUN].d.c1;   // 恒星の色（太陽の色との比）
    Vector3 sunDir = ToF(sun), sunColor = {sunK * std::min(1.2f, tc.r / sc.r), sunK * 0.98f * std::min(1.2f, tc.g / sc.g),
                                           sunK * 0.94f * std::min(1.2f, tc.b / sc.b)};
    // 見かけの大きさが最大の天体（太陽以外）
    int best = -1;
    double bestK = 0;
    for (size_t i = 1; i < app.B.size(); i++) {
        if (app.B[i].d.probe >= 0 || app.B[i].d.lander >= 0 || app.B[i].d.apollo >= 0) continue;
        double d = Len(app.B[i].pos - shipWorld);
        double k = app.B[i].d.radius / d;
        if (k > bestK) { bestK = k; best = (int)i; }
    }
    Vector3 fillDir = {0, 1, 0}, fillColor = {0, 0, 0};
    if (best > 0) {
        const Body& b = app.B[best];
        V3 toBody = Norm(b.pos - shipWorld);
        // 天体の昼側がこちらを向いているほど明るい
        double phase = 0.5 * (1 + Dot(Norm(app.B[HostStar(app.B, best)].pos - b.pos), -toBody));
        double k = std::min(0.45, bestK * bestK * 1.5) * phase;
        fillDir = ToF(toBody);
        fillColor = {(float)(b.d.c1.r * k), (float)(b.d.c1.g * k), (float)(b.d.c1.b * k)};
    }
    // 金星の雲・タイタンのもやの層の下: 日光は直接届かず、地表と同じ空の光が上から当たる
    for (const Body& b : app.B)
        if (const HazeWorld* hw = HazeWorldOf(b.d)) {
            V3 r = shipWorld - b.pos;
            double h = Len(r) - b.d.radius;
            if (h >= hw->top) continue;
            V3 up = Norm(r);
            Vector3 sky = HazeSkyColor(*hw, std::max(0.0, h), Dot(up, Norm(app.B[HostStar(app.B, (int)(&b - &app.B[0]))].pos - shipWorld)));
            sunColor = {0, 0, 0};
            fillDir = ToF(up);
            fillColor = {sky.x * 1.2f, sky.y * 1.2f, sky.z * 1.2f};
        }
    SetShaderValue(app.shipShader, app.locSunDir, &sunDir, SHADER_UNIFORM_VEC3);
    SetShaderValue(app.shipShader, app.locSunColor, &sunColor, SHADER_UNIFORM_VEC3);
    SetShaderValue(app.shipShader, app.locFillDir, &fillDir, SHADER_UNIFORM_VEC3);
    SetShaderValue(app.shipShader, app.locFillColor, &fillColor, SHADER_UNIFORM_VEC3);
}

// 選んだエンジンの形へ、今の形からなめらかに近づける（どの部品も約 1 秒で動き終わる）
static void UpdateShipPose(App& app, double dt) {
    const ShipPose to = ShipPoseOf(app.ship.engine);
    const Color f = ENGINES[app.ship.engine].flame;
    const Vector3 col = {f.r / 255.0f, f.g / 255.0f, f.b / 255.0f};
    if (!app.shipPoseInit) { app.shipPose = to; app.flameCol = col; app.shipPoseInit = true; return; }
    // 行き過ぎないばね（臨界減衰）の厳密な解: 動き出しも止まる所もなめらかで、途中で替えてもそこから続く。約 1 秒で着く
    const float w = 6.5f, h = (float)std::max(0.0, dt), e = std::exp(-w * h);
    const auto step = [&](float& x, float& v, float x1) {
        const float d = x - x1, c = v + w * d;
        x = x1 + (d + c * h) * e;
        v = (v - c * w * h) * e;
    };
    static_assert(sizeof(ShipPose) == 14 * sizeof(float), "ShipPose は float だけ");
    float *x = &app.shipPose.out, *v = &app.shipPoseVel.out;
    const float* x1 = &to.out;
    for (size_t i = 0; i < sizeof(ShipPose) / sizeof(float); i++) step(x[i], v[i], x1[i]);
    app.flameCol = Vector3Lerp(app.flameCol, col, 1 - e);
}

#include "gndshadow.h"

static void DrawShipPass(App& app, double dt) {
    const Cam& c = app.cam;
    const Ship& s = app.ship;
    SetPassProjection(c, 0.0005, 5.0);
    ClearDepth();

    // 宇宙塵: 速度感を出すための演出（対数スケール）
    double v = std::fabs(s.speed) * 1000.0;
    double vis = 0.012 * std::pow(std::log10(1 + v), 1.3) * (s.speed < 0 ? -1 : 1);
    V3 f = c.fwd;
    const float box = 0.12f;
    Vector3 ff = ToF(f);
    float streak = (float)std::min(0.03, std::fabs(vis) * 0.06 + 0.0004) * (vis < 0 ? -1.0f : 1.0f);
    for (Vector3& p : app.dust) {
        p = Vector3Subtract(p, Vector3Scale(ff, (float)(vis * dt)));
        for (int k = 0; k < 3; k++) {
            float* q = k == 0 ? &p.x : k == 1 ? &p.y : &p.z;
            if (*q > box) *q -= 2 * box;
            if (*q < -box) *q += 2 * box;
        }
        DrawLine3D(p, Vector3Add(p, Vector3Scale(ff, streak)), {200, 210, 230, 90});
    }

    if (!app.cockpit) {
        V3 sw = ShipWorld(app);
        V3 rel = c.shipRel;
        double target = s.thrusting ? 1.0 : (!app.physics && std::fabs(s.speed) > 0 ? 0.25 : 0.0);   // 重力モードの慣性飛行では噴射しない
        app.glow += (target - app.glow) * std::min(1.0, dt * 6);

        SetShipLighting(app, sw, 0.01);
        UpdateShipPose(app, dt);
        Vector3 engColor = app.flameCol;
        float glow = (float)app.glow;
        float blink = std::fmod(GetTime(), 1.4) < 0.12 ? 1.0f : 0.0f;  // 航法灯の点滅
        SetShaderValue(app.shipShader, app.locEngColor, &engColor, SHADER_UNIFORM_VEC3);
        SetShaderValue(app.shipShader, app.locEngGlow, &glow, SHADER_UNIFORM_FLOAT);
        SetShaderValue(app.shipShader, app.locNavBlink, &blink, SHADER_UNIFORM_FLOAT);
        SetShaderValue(app.shipShader, app.locPartGlow, app.shipPose.glow, SHADER_UNIFORM_VEC4);
        Matrix model = MatrixMultiply(MatrixMultiply(MatrixScale(0.001f, 0.001f, 0.001f), QuaternionToMatrix(s.q)),
                                      MatrixTranslate((float)rel.x, (float)rel.y, (float)rel.z));
        rlDisableBackfaceCulling();  // 薄い翼の裏面も描く（シェーダ側で法線を反転）
        static std::vector<ShipPiece> pieces;
        ShipAssemble(app.shipPose, pieces);
        GshBegin();
        for (const ShipPiece& p : pieces) DrawMesh(app.shipPart[p.part], app.shipMat, MatrixMultiply(p.m, model));
        for (const ShipPiece& p : pieces) g_gsh.list.push_back({&app.shipPart[p.part], MatrixMultiply(p.m, model), {0, 1, 1, 0}, 0, 0.012});
        GshEnd(app, 0.0005, 5.0);
        rlDisableBackfaceCulling();
        rlEnableBackfaceCulling();

        DrawExhaust(app.shipPose, app.flameCol, app.glow, rel, s.q);
    }
    rlDrawRenderBatchActive();
}

// 噴射口: 出口の中心（モデル座標 m）と半径、噴流の種類、点火と停止の途中の強さ
// 種類 0: ケロシンと液体酸素（F-1・ボストーク。すすの多い明るい炎）, 1: 液体水素と液体酸素（J-2・RS-25 など。ほとんど透明）,
// 2: 自己着火性の推進剤（機械船・月着陸船・ヴィカースなど。真空ではかすか）, 3: 姿勢制御の小さな噴射口（向きは推力の反対）,
// 4: 固体ロケット（いちばん明るい炎と、日の当たる白い煙）
enum { JET_KERO, JET_HYDRO, JET_HYPER, JET_RCS, JET_SOLID };
struct ApolloNozzle { float x, y, z, r; int kind = -1; double e = 1; };   // kind -1 は共通の種類
// 点火（t0）から停止（t1）までの強さ。時刻は秒。止まる時刻までに消え切る（その後すぐ切り離して形が替わるので）。固体は燃え尽きる前に
// ゆっくり弱まる。rate: 時間の速さ（倍）。早送りでも画面の上で 0.3 秒はかけて消す
static double JetFade(double t, double t0, double t1, double rate, bool solid = false) {
    if (t <= t0 || t >= t1) return 0;
    const double lim = 0.3 * (t1 - t0), up = std::min(lim, std::max(solid ? 0.2 : 0.4, 0.3 * rate)), down = std::min(lim, std::max(solid ? 2.0 : 0.6, 0.3 * rate));
    return ApolloSmooth((t - t0) / up) * ApolloSmooth((t1 - t) / down);
}
static double JetRate(const App& app) { return app.voyageOn ? std::fabs(app.voyRate) : app.timeSign == 0 ? 1 : TIME_SCALES[app.timeIdx]; }
static int ApolloNozzles(int model, int engine, ApolloNozzle* out, int* kind, float* axis) {
    *axis = 1;
    int n = 0;
    // アルテミス（ship_model.h の組み立てと同じ位置）: 打ち上げは固体ロケット 2 本（0）と RS-25 4 基（1）、中央の段だけは RS-25、
    // 上段 ICPS の RL10（1）、オリオンの主エンジン（2）、補助エンジン 8 基と姿勢制御の噴射口（3）
    if (model >= PM_SLS && model <= PM_ORION_MAIN) {
        auto rs25 = [&]() {
            for (int k = 0; k < 4; k++) out[n++] = {k == 0 || k == 3 ? ART_RS25 : -ART_RS25, k < 2 ? ART_RS25 : -ART_RS25, ART_CORE_END, ART_RS25_R, 1};
        };
        if (engine == AP_ENG_RCS || engine == AP_ENG_AUX) {
            *kind = 3;
            if (model == PM_ORION_CM) {
                for (int k = 0; k < 4; k++) out[n++] = {cosf(PI / 4 + PI / 2 * k) * 1.6f, sinf(PI / 4 + PI / 2 * k) * 1.6f, -1.6f, 0.06f};
            } else if (engine == AP_ENG_AUX) {
                for (int k = 0; k < 8; k++) { const Vector3 e = ArtAux(k); out[n++] = {e.x, e.y, e.z, 0.148f}; }
            } else {
                for (int k = 0; k < 6; k++) { const Vector3 e = ArtRcs(k); out[n++] = {e.x, e.y, e.z, 0.055f}; }
            }
            return n;
        }
        if (model == PM_SLS) {
            *kind = JET_SOLID;
            out[n++] = {ART_SRB_X, 0, ART_CORE_END, 1.9f};
            out[n++] = {-ART_SRB_X, 0, ART_CORE_END, 1.9f};
            rs25();
        } else if (model == PM_SLS_CORE || model == PM_SLS_CORE_LAS || model == PM_SLS_CORE_OPEN) {
            *kind = 1;
            rs25();
        } else if (model == PM_ICPS_ORION || model == PM_ICPS_ORION_SA) {
            *kind = 1;
            out[n++] = {0, 0, 19.9f, 1.07f};
        } else if (model == PM_ORION) {
            *kind = 2;
            out[n++] = {0, 0, ART_OMSE_END, ART_OMSE_R};
        }
        return n;
    }
    auto quads = [&](float rad, float z) {
        for (int k = 0; k < 4; k++) out[n++] = {cosf(PI / 4 + PI / 2 * k) * rad, sinf(PI / 4 + PI / 2 * k) * rad, z, 0.08f};
    };
    bool csm = model == PM_APOLLO_CSM || model == PM_APOLLO_CSM_LM || model == PM_APOLLO_CSM_LMG || model == PM_APOLLO_CSM_LMA;
    // ドッキングした形の月着陸船の接地点の高さ（ship_model.h の組み立てと同じ）
    float lmBase = model == PM_APOLLO_CSM_LM || model == PM_APOLLO_CSM_LMG ? -CSM_PORT - LM_PORT_H : model == PM_APOLLO_CM_LM ? APOLLO_CM_TIP - LM_PORT_H : 0;
    if (engine == AP_ENG_RCS || engine == AP_ENG_LM_RCS) {
        *kind = 3;
        if (engine == AP_ENG_LM_RCS && lmBase != 0) quads(2.35f, lmBase + 4.65f);
        else if (csm) for (int k = 0; k < 4; k++) out[n++] = {cosf(PI / 2 * k) * 2.12f, sinf(PI / 2 * k) * 2.12f, -2.35f, 0.08f};
        else if (model == PM_APOLLO_LM || model == PM_LM_JETT || model == PM_LM_ASCENT) quads(2.35f, -4.65f);
        return n;
    }
    if (engine == AP_ENG_LM_DPS) {
        *kind = 2;
        *axis = -1;
        if (lmBase != 0) out[n++] = {0, 0, lmBase + 0.45f, 0.75f};
        return n;
    }
    auto five = [&](float rad, float z, float r) {
        for (int k = 0; k < 4; k++) out[n++] = {cosf(PI / 4 + PI / 2 * k) * rad, sinf(PI / 4 + PI / 2 * k) * rad, z, r};
        out[n++] = {0, 0, z, r};
    };
    if (model == PM_SATURN_V) { *kind = 0; five(SAT_F1_R, 0, SAT_F1_EXIT); }
    else if (model == PM_SATURN_SII_RING || model == PM_SATURN_SII_LES || model == PM_SATURN_SII) { *kind = 1; five(SAT_J2_R, SAT_J2_II, SAT_J2_EXIT); }
    else if (model == PM_SATURN_SIVB) { *kind = 1; out[n++] = {0, 0, SAT_J2_IVB, SAT_J2_EXIT}; }
    else if (csm) { *kind = 2; out[n++] = {0, 0, 3.72f, 1.25f}; }
    else if (model == PM_APOLLO_LM || model == PM_LM_JETT) { *kind = 2; out[n++] = {0, 0, -0.45f, 0.75f}; }
    else if (model == PM_LM_ASCENT) { *kind = 2; out[n++] = {0, 0, -3.1f, 0.39f}; }
    return n;
}

// 噴射口ごとの噴流を描く。kind0: 噴射口に種類が無い時の種類、jet: 噴流の向き（モデル座標）、e: 強さ、alt: 高度 km、lit: 日の当たり方
static void DrawPlumeNozzles(V3 rel, Quaternion q, const ApolloNozzle* nz, int n, int kind0, V3 jet, double e, double alt, double lit) {
    const double h = std::max(0.0, alt), thin = 1 - std::exp(-h / 7.2);   // 空気の薄さ（0 海面、1 真空）
    const double wide = 1 - std::exp(-std::pow(h / 34, 1.6)), dia = std::exp(-h / 9);
    const float tm = (float)GetTime();
    std::vector<ExhaustJet> jets;
    // 3 基以上を束ねた明るい炎は、噴射口のそばだけ別々に描き、その先は 1 本にまとめる（実際も混ざって 1 本になる。重なりを何重にも描かない）
    int count[5] = {};
    for (int k = 0; k < n; k++) count[nz[k].kind >= 0 ? nz[k].kind : kind0]++;
    ExhaustJet body[5];
    double sum[5] = {}, r2[5] = {};
    V3 mid[5];
    for (int k = 0; k < n; k++) {
        const int kind = nz[k].kind >= 0 ? nz[k].kind : kind0;
        const double w = e * nz[k].e;
        sum[kind] += w;
        mid[kind] = mid[kind] + V3(nz[k].x, nz[k].y, nz[k].z) * w;
    }
    for (int k = 0; k < n; k++) {
        const int kind = nz[k].kind >= 0 ? nz[k].kind : kind0;
        if (sum[kind] > 0) r2[kind] += e * nz[k].e / sum[kind] * (Dot(V3(nz[k].x, nz[k].y, nz[k].z) - mid[kind] * (1 / sum[kind]), V3(nz[k].x, nz[k].y, nz[k].z) - mid[kind] * (1 / sum[kind])) + nz[k].r * nz[k].r);
    }
    for (int k = 0; k < n; k++) {
        const int kind = nz[k].kind >= 0 ? nz[k].kind : kind0;
        const double w = e * nz[k].e, fl = 1 + 0.025 * std::sin(tm * 41.0f + k * 1.7f) + 0.015 * std::sin(tm * 67.0f + k);
        if (w < 0.004) continue;
        ExhaustJet j;
        j.o = V3(nz[k].x, nz[k].y, nz[k].z);
        j.ax = jet;
        j.r = nz[k].r;
        const double size = std::min(1.35, std::sqrt(j.r));
        j.soft = 0.25 + 0.75 * std::max(wide, 0.6 * thin);
        if (kind == JET_RCS) {
            if (Dot(Norm(V3(nz[k].x, nz[k].y, 0)), jet) < -0.3) continue;   // 機体の内側へ向く噴射口は使わない
            j.len = 3.2; j.spread = 0.42; j.soft = 1; j.power = 0.5; j.core = 0.25; j.rough = 0.1;
            j.in = {1, 1, 1}; j.out = {0.86f, 0.90f, 1};
        } else if (kind == JET_KERO || kind == JET_SOLID) {
            const bool solid = kind == JET_SOLID;
            j.len = (solid ? 48 + 62 * thin + 40 * wide : 46 + 70 * thin + 90 * wide) * size * fl;
            j.spread = 0.045 + (solid ? 0.06 : 0.05) * thin + (solid ? 0.20 : 0.26) * wide;
            j.power = (solid ? 1.25 : 1.1) - 0.5 * wide;
            j.core = j.r * (solid ? 9 : 7) * (1 - 0.35 * wide);
            j.nodes = solid ? 0 : 0.35 * dia;
            j.rough = 0.95 - 0.55 * wide;
            j.in = solid ? Vector3{1, 0.97f, 0.88f} : Vector3{1, 0.93f, 0.76f};
            j.out = solid ? Vector3{1, 0.66f, 0.32f} : Vector3{1, 0.53f, 0.19f};
            j.cover = (float)(0.97 - 0.42 * wide);
            if (solid) j.smoke = {(float)(0.86 * lit), (float)(0.85 * lit), (float)(0.84 * lit), (float)(0.55 * w)};
        } else if (kind == JET_HYDRO) {
            j.len = (22 + 16 * wide) * size * fl;
            j.spread = 0.03 + 0.10 * thin + 0.42 * wide;
            j.power = (0.46 - 0.12 * wide) / std::pow((double)count[JET_HYDRO], 0.4);
            j.core = j.r * (3.2 - 1.2 * wide);
            j.nodes = 1.5 * dia + 0.12;
            j.rough = 0.35 - 0.2 * wide;
            j.in = {0.90f, 0.94f, 1}; j.out = {0.56f, 0.67f, 1};
        } else {
            j.len = std::min(26.0, 18 * j.r + 2) * fl;
            j.spread = 0.04 + 0.10 * thin + 0.46 * wide;
            j.power = 0.55 - 0.38 * wide;
            j.core = j.r * (4 - 2.4 * wide);
            j.nodes = 1.0 * dia + 0.05;
            j.rough = 0.4 - 0.25 * wide;
            j.in = {1, 0.93f, 0.84f}; j.out = {1, 0.74f, 0.55f};
        }
        j.power *= w;
        j.len *= 0.35 + 0.65 * w;
        if ((kind == JET_KERO || kind == JET_SOLID) && count[kind] >= 3) {
            if (body[kind].len < j.len || body[kind].rise == 0) {
                ExhaustJet& b = body[kind];
                b = j;
                b.o = mid[kind] * (1 / sum[kind]);
                b.r = std::sqrt(r2[kind]) * 1.15;
                b.rise = b.r * 0.9;
                b.core = b.r * 4.5;
                b.power *= 1.5;
                b.nodes = 0;
            }
            j.len = std::min(j.len, j.r * 10);   // 噴射口のそば
            j.core = j.r * 3.2;
            j.power *= 0.7;
            j.smoke.w = 0;
        }
        jets.push_back(j);
    }
    for (const ExhaustJet& b : body)
        if (b.rise > 0) jets.insert(jets.begin(), b);
    DrawJets(rel, q, jets);
}

// アポロの機体の噴射を描く（機体のモデル行列の中で）。噴射していなければ何もしない
static double PadFlameW(double altKm) { return 1 - ApolloSmooth((altKm - 1.6) / 2.4); }
static void DrawApolloPlume(const App& app, int i, int model, Quaternion q, V3 rel) {
    const Body& b = app.B[i];
    const ApolloBurn* bn = ApolloBurnAt(b.d, app.tDays);
    if (!bn) return;
    ApolloNozzle nz[8];
    int kind;
    float axis;
    int n = ApolloNozzles(model, bn->engine, nz, &kind, &axis);
    if (n == 0) return;
    // 噴射口ごとの点火と停止: 記録の噴射は段の切り離しをまたいで続くので、その噴射口が今の形にある間だけ噴く（前後の形にも同じ噴射口が
    // あれば続ける）
    int mission, vehicle;
    const bool known = ApolloVehicleOf(app, i, &mission, &vehicle);
    for (int k = 0; k < n; k++) {
        double t0 = bn->t0, t1 = bn->t1;
        const int own = nz[k].kind >= 0 ? nz[k].kind : kind;
        if (known) {
            const ApolloMission& m = APOLLO_MISSIONS[mission];
            std::vector<int> sh;
            int now = -1;
            for (int j = 0; j < m.shapeCount; j++) {
                if (m.shapes[j].vehicle != vehicle) continue;
                sh.push_back(j);
                if (ApolloT(m, m.shapes[j].get) <= app.tDays) now = (int)sh.size() - 1;
            }
            auto has = [&](int j) {
                ApolloNozzle o[8];
                int kd;
                float ax;
                const int c = ApolloNozzles(m.shapes[sh[j]].model, bn->engine, o, &kd, &ax);
                for (int q = 0; q < c; q++)
                    if (std::fabs(o[q].x - nz[k].x) + std::fabs(o[q].y - nz[k].y) + std::fabs(o[q].z - nz[k].z) < 0.01f && (o[q].kind >= 0 ? o[q].kind : kd) == own) return true;
                return false;
            };
            if (now >= 0 && has(now)) {
                int f = now, l = now;
                while (f > 0 && has(f - 1)) f--;
                while (l + 1 < (int)sh.size() && has(l + 1)) l++;
                t0 = std::max(t0, ApolloT(m, m.shapes[sh[f]].get));
                if (l + 1 < (int)sh.size()) t1 = std::min(t1, ApolloT(m, m.shapes[sh[l + 1]].get));
            }
        }
        nz[k].e = JetFade((app.tDays - bn->t0) * 86400, (t0 - bn->t0) * 86400, (t1 - bn->t0) * 86400, JetRate(app), own == JET_SOLID);
    }
    double e = 1;
    double alt = SurfaceDist(app.B[B_EARTH], b.pos);
    if (model == PM_SATURN_V || model == PM_SLS) e *= 1 - PadFlameW(alt);   // 低い所の炎は launchpad_draw.h で描く
    V3 jet = V3(0, 0, axis);
    if (kind == 3 && !bn->dir.empty()) {   // 小さな噴射口: 推力の反対へ（モデル座標で）
        Vector3 d = Vector3RotateByQuaternion(ToF(ApolloThrustDir(*bn, app.tDays)), QuaternionInvert(q));
        jet = V3(-d.x, -d.y, -d.z);
    }
    DrawPlumeNozzles(rel, q, nz, n, kind, jet, e, alt, 1 - SunCover(app, b.pos));
}

// 噴射（ApolloNozzle の形で。返り値は噴射口の数）。点火と停止の強さは、エンジンごとの時刻で決める。rate: 時間の速さ（倍）
static int LaunchNozzles(const LaunchDef& l, double s, double rate, ApolloNozzle* out) {
    int n = 0;
    auto on = [&](double t0, double t1, float x, float y, float z, float r, int kind) {
        const double e = JetFade(s, t0, t1, rate, kind == JET_SOLID);
        if (e > 0) out[n++] = {x, y, z, r, kind, e};
    };
    if (l.H2a()) {   // H-IIA: SRB-A 2 本、LE-7A 1 基、LE-5B
        for (int e = -1; e <= 1; e += 2) on(0, l.srbOut, 0, H2A_SRB_R * e, H2Z(0.0f), 1.0f, JET_SOLID);
        on(0, l.meco, 0, 0, H2Z(0.3f), 0.93f, JET_HYDRO);
        on(l.seli1, l.seco1, 0, 0, H2Z(H2A_LE5_EXIT), 0.82f, JET_HYDRO);
        on(l.seli2, l.seco2, 0, 0, H2Z(H2A_LE5_EXIT), 0.82f, JET_HYDRO);
        return n;
    }
    if (l.rocket == 7) {   // スペースシャトル: 固体ロケット 2 本、主エンジン 3 基、軌道変更用の 2 基
        for (int e = -1; e <= 1; e += 2) {
            on(0, l.srbOut, STS_SRB_X * e, STS_TANK_Y, STS_BASE - 0.3f, 1.86f, JET_SOLID);
            for (const double* w : {&l.seli1, &l.seli2, &STS_TIMES.oms3, &STS_TIMES.oms4, &STS_TIMES.deorbit}) on(w[0], w[1], 2.35f * e, 3.05f, 12.55f, 0.55f, JET_HYPER);
            on(-6.4, l.meco, 1.40f * e, -0.35f, 12.85f, 1.13f, JET_HYDRO);
        }
        on(-6.4, l.meco, 0, 2.55f, 12.45f, 1.13f, JET_HYDRO);
        return n;
    }
    if (l.rocket == 8) {   // スプートニクのロケット: 同じエンジン
        on(0, l.meco, 0, 0, SpZ(0.0f), 0.62f, JET_KERO);
        for (int k = 0; k < 4; k++) on(0, l.srbOut, cosf(PI / 2 * k) * VOS_BR, sinf(PI / 2 * k) * VOS_BR, SpZ(0.0f), 0.62f, JET_KERO);
        return n;
    }
    if (l.rocket == 6) {   // ボストーク: ケロシンと液体酸素。4 つの燃焼室の炎は 1 つにまとめて描く。帰還の逆噴射は TDU-1
        on(0, l.meco, 0, 0, VoZ(0.0f), 0.62f, JET_KERO);
        for (int k = 0; k < 4; k++) on(0, l.srbOut, cosf(PI / 2 * k) * VOS_BR, sinf(PI / 2 * k) * VOS_BR, VoZ(0.0f), 0.62f, JET_KERO);
        on(l.seli1, l.seco1, 0, 0, VoZ(27.95f), 0.42f, JET_HYPER);   // 真空での淡さは自己着火性の推進剤と同じに描く
        on(l.seli2, l.seco2, 0, 0, VOS_TDU, 0.28f, JET_HYPER);
        return n;
    }
    if (l.rocket == 2) {   // LVM3: S200 2 本、L110 のヴィカース 2 基（非対称ジメチルヒドラジンと四酸化二窒素。淡い炎）、C25 の CE-20
        for (float a : {IND_NE, IND_SW}) on(0, l.srbOut, cosf(a) * LVM_S200_R, sinf(a) * LVM_S200_R, LvZ(0.0f), 1.5f, JET_SOLID);
        for (float a : {IND_SE, IND_NW}) on(LVM3_L110_ON, l.meco, cosf(a) * LVM_VIKAS_R * 0.95f, sinf(a) * LVM_VIKAS_R * 0.95f, LvZ(LVM_VIKAS_EXIT), 0.74f, JET_HYPER);
        on(l.seli1, l.seco1, 0, 0, LvZ(LVM_CE20_EXIT), 0.92f, JET_HYDRO);
        return n;
    }
    if (l.rocket == 3) {   // PSLV: 第 1 段と補助ロケット（固体）、第 2 段のヴィカース、第 3 段（固体）、第 4 段の 2 基
        on(0, l.meco, 0, 0, PsZ(0.0f), 1.15f, JET_SOLID);
        for (int k = 0; k < 6; k++) {
            const float a = PslvStrapAngle(k);
            on(k < 4 ? 0 : PSLV_AIR_ON, k < 4 ? l.srbOut : PSLV_AIR_OFF, cosf(a) * PSLV_SO_R, sinf(a) * PSLV_SO_R, PsZ(0.0f), 0.5f, JET_SOLID);
        }
        on(PSLV_PS2_ON, PSLV_PS2_OFF, 0, 0, PsZ(PSLV_PS2_EXIT), 0.86f, JET_HYPER);
        on(l.seli1, l.seco1, 0, 0, PsZ(PSLV_PS3_EXIT), 0.45f, JET_SOLID);
        for (int e = -1; e <= 1; e += 2) on(l.seli2, l.seco2, -sinf(IND_SE) * PSLV_PS4_X * e, cosf(IND_SE) * PSLV_PS4_X * e, PsZ(PSLV_PS4_EXIT), 0.27f, JET_HYPER);
        return n;
    }
    if (l.rocket == 5) {   // タイタン IIIE: 固体ロケット 2 本、LR87 の 2 つと LR91（ヒドラジン系と四酸化二窒素）、セントールの RL10 2 基、推進モジュール（固体）
        const TitanTimes& c = TitanOf(l);
        const float cx = cosf(TIT_N), cy = sinf(TIT_N);
        for (int e = -1; e <= 1; e += 2) {
            on(0, l.srbOut, cx * (TIT_SRM_R + 0.1f) * e, cy * (TIT_SRM_R + 0.1f) * e, TiZ(0.0f), 1.4f, JET_SOLID);
            on(c.s1on, l.meco, -cy * TIT_LR87_Y * e, cx * TIT_LR87_Y * e, TiZ(TIT_LR87_EXIT), 0.62f, JET_HYPER);
            on(l.seli1, l.seco1, -cy * TIT_RL10_X * e, cx * TIT_RL10_X * e, TiZ(TIT_RL10_EXIT), 0.50f, JET_HYDRO);
            on(l.seli2, l.seco2, -cy * TIT_RL10_X * e, cx * TIT_RL10_X * e, TiZ(TIT_RL10_EXIT), 0.50f, JET_HYDRO);
        }
        on(l.stage1, c.s2off, 0, 0, TiZ(TIT_LR91_EXIT), 0.82f, JET_HYPER);
        on(c.pmOn, c.pmOff, 0, 0, TiZ(TIT_PM_EXIT), 0.36f, JET_SOLID);
        return n;
    }
    // H3: SRB-3 を 4 本（2 本ずつ切り離す）、LE-9 を 2 基、LE-5B-3
    for (int k = 0; k < 4; k++)
        on(0, std::min(l.srbOut, k % 2 == 0 ? l.srb1 : l.srb2), cosf(PI / 4 + PI / 2 * k) * H3_SRB_R, sinf(PI / 4 + PI / 2 * k) * H3_SRB_R, H3Z(0.0f), 0.95f, JET_SOLID);
    for (int k = 0; k < 2; k++) on(0, l.meco, k ? 1.3f : -1.3f, 0, H3Z(0.0f), 0.95f, JET_HYDRO);
    on(l.seli1, l.seco1, 0, 0, H3Z(H3_LE5_EXIT), H3_LE5_R, JET_HYDRO);
    on(l.seli2, l.seco2, 0, 0, H3Z(H3_LE5_EXIT), H3_LE5_R, JET_HYDRO);
    return n;
}
// 打ち上げのロケットの噴射を描く（機体のモデル行列の中で）
// 軌道船の突入の光: 腹と翼の前縁に沿う熱い空気の薄い層と、縁から風下へ流れる光。明るさは加熱の式から、層の厚みと流れの長さは目安
static void DrawOrbiterGlow(double g, V3 rel, Quaternion q, V3 wind) {   // wind: 進む向き
    if (g < 0.004) return;
    const Vector3 w = Vector3RotateByQuaternion(ToF(wind), QuaternionInvert(q));   // モデルの座標で
    const float hot = (float)std::min(1.0, g / 1.6);
    const Vector3 lo = {1.0f, 0.36f, 0.16f}, hi = {1.0f, 0.74f, 0.56f}, tint = Vector3Lerp(lo, hi, hot);
    const float amp = (float)std::min(1.0, 0.75 * std::pow(g, 0.6));
    auto put = [&](Vector3 p, float a) {
        const Vector3 r = Vector3RotateByQuaternion(p, q);
        a = fmaxf(0, fminf(1, a * amp));
        rlColor4f(tint.x, tint.y, tint.z, a);
        rlVertex3f((float)rel.x + r.x * 0.001f, (float)rel.y + r.y * 0.001f, (float)rel.z + r.z * 0.001f);
    };
    struct P { Vector3 p; float a; };
    auto quad = [&](const P& a, const P& b, const P& c, const P& d) {
        put(a.p, a.a), put(b.p, b.a), put(c.p, c.a);
        put(a.p, a.a), put(c.p, c.a), put(d.p, d.a);
    };
    rlDrawRenderBatchActive();
    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    rlSetTexture(0);
    rlBegin(RL_TRIANGLES);
    const int NS = 26, NA = 14;
    for (int layer = 0; layer < 4; layer++) {   // 腹の層（外ほど淡い）
        const float lift = 0.05f + 0.17f * layer, k = 0.20f / (1 + layer);
        auto at = [&](int i, int j) {
            const float u = (float)i / NS, s = 31.0f * u * u, a = -PI + PI * j / NA;
            const Vector3 p = StsSkin(s, a, lift);
            const float e = sinf(PI * j / NA);   // 横の縁で消える
            return P{p, k * (0.25f + 0.75f * powf(e, 0.7f)) * (0.55f + 1.6f * expf(-s / 2.2f)) * (s > 29 ? 0.3f : 1)};
        };
        for (int i = 0; i < NS; i++) for (int j = 0; j < NA; j++) quad(at(i, j), at(i, j + 1), at(i + 1, j + 1), at(i + 1, j));
        for (int e = -1; e <= 1; e += 2) {   // 翼の下
            auto wg = [&](int i, int j) {
                const float x = 2.9f + 9.0f * i / 12, v = j / 8.0f;
                float le, te, t, y;
                StsWing(x, &le, &te, &t, &y);
                const float z = le - lift * 0.7f + (te - le) * v * v;
                return P{{e * x, StsWingY(x, fmaxf(z, le), false) - lift, z}, k * (0.45f + 1.3f * expf(-(z - le) / 0.8f)) * (v > 0.95f ? 0.2f : 1)};
            };
            for (int i = 0; i < 12; i++) for (int j = 0; j < 8; j++) quad(wg(i, j), wg(i, j + 1), wg(i + 1, j + 1), wg(i + 1, j));
        }
    }
    // 縁（機首・胴の横・翼の前縁）から風下へ
    const float len = 5.0f + 9.0f * hot;
    for (int e = -1; e <= 1; e += 2) {
        std::vector<Vector3> edge;
        for (int i = 0; i <= 10; i++) edge.push_back(StsSkin(0.02f + 9.0f * i * i / 100, -0.12f, 0.06f));
        for (float x : {3.0f, 3.4f, 4.0f, 4.6f, 5.2f, 6.2f, 7.4f, 8.6f, 9.8f, 10.8f, 11.5f, 11.9f}) { float le, te, t, y; StsWing(x, &le, &te, &t, &y); edge.push_back({x, y, le - 0.05f}); }
        for (Vector3& p : edge) p.x *= e;
        for (size_t i = 0; i + 1 < edge.size(); i++)
            for (int l = 0; l < 6; l++) {
                auto at = [&](size_t n, int m) {
                    const float d = m / 6.0f, out = 0.35f * d * len * 0.12f;
                    const Vector3 p = Vector3Subtract(edge[n], Vector3Scale(w, d * d * len));
                    return P{{p.x + e * out, p.y, p.z}, 0.26f * (1 - d) * (1 - d) * (n < 4 ? 1.3f : 1.0f)};
                };
                quad(at(i, l), at(i + 1, l), at(i + 1, l + 1), at(i, l + 1));
            }
    }
    rlEnd();
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    EndBlendMode();
}
static void DrawLaunchPlume(const App& app, int i, const LaunchDef& l, Quaternion q, V3 rel) {
    double s = (app.tDays - LaunchT0(l)) * 86400;
    ApolloNozzle nz[8];
    int n = LaunchNozzles(l, s, JetRate(app), nz);
    if (n == 0) return;
    const double alt = SurfaceDist(app.B[B_EARTH], app.B[i].pos);
    if (l.rocket == 7) for (int k = 0; k < n; k++) if (nz[k].kind == JET_SOLID) nz[k].e *= 1 - PadFlameW(alt);   // 低い所の固体ロケットの炎は launchpad_draw.h で描く
    DrawPlumeNozzles(rel, q, nz, n, JET_HYDRO, V3(0, 0, 1), s < l.srb1 && l.rocket != 7 ? 1 - PadFlameW(alt) : 1, alt, 1 - SunCover(app, app.B[i].pos));
}

// 探査機の機体（自機と同じシェーダ）。天体に隠れている時は描かない
// 1995-07-13 05:30 UTC: ガリレオが大気圏突入機を切り離す、2022-09-11 23:14 UTC: DART が LICIACube を切り離す、
// 2005-07-03 06:00 UTC: ディープ・インパクトが衝突機を切り離す（いずれも切り離した機体の軌跡の始まりで形を替える。軌跡が
// 無ければこの時刻）
static const double GALILEO_PROBE_RELEASE = -1633.27, DART_LICIACUBE_RELEASE = 8289.468, DEEP_IMPACT_RELEASE = 2009.75;
// 2026-09-03 12:29 UTC: ベピコロンボが MTM を切り離す（ESA が地上で切り離しを捉えた 12:41 UTC から、電波が届く 11.5 分を引いた）
static const double BEPICOLOMBO_MTM_SEPARATION = 9742.020;
// 2026-12-09 22:47 UTC: みおが MPO から離れる（ESA の予告の、開始を決める 21:17 CET の 2 時間半後）。日よけ MOSIF は 12 月 16 日に外す予定だったが、
// 外れずに付いたまま（2026 年 12 月 23 日の時点）
static const double BEPICOLOMBO_MIO_SEPARATION = 9839.450;
// 天宮の組み立て: 問天が前の口に着く 2022-07-24 19:13、右の口へ移る 2022-09-30 04:44、夢天が前の口に着く 2022-10-31 20:27、左の口へ
// 移る 2022-11-03 01:32（UTC）
static const double CSS_WENTIAN = 8240.3007, CSS_WENTIAN_MOVE = 8307.6972, CSS_MENGTIAN = 8339.3521, CSS_MENGTIAN_MOVE = 8341.5639;
static int CssModel(double t) {
    return t < CSS_WENTIAN ? PM_CSS_CORE : t < CSS_WENTIAN_MOVE ? PM_CSS_W_FWD : t < CSS_MENGTIAN ? PM_CSS_W : t < CSS_MENGTIAN_MOVE ? PM_CSS_M_FWD : PM_CSS;
}
// 2010-06-13 10:51 UTC: はやぶさが試料回収カプセルを切り離す（JAXA の発表の 19:51 JST。カプセルの軌跡は無い）
static const double HAYABUSA_CAPSULE_RELEASE = 3815.952;
static const double STARDUST_CAPSULE_RELEASE = 2205.748;   // スターダストがカプセルを切り離した時（2006-01-15 05:57 UTC）
// スターダストが採集器を出していた期間: 恒星間の塵（2000 年 2〜5 月と 2002 年 8〜12 月。日は目安）、ヴィルト第 2 彗星（2003-12-24 から
// 最接近 2004-01-02 19:22 UTC の 6 時間半後まで）
static bool StardustCollecting(double t) { return (t > 51.5 && t < 120.5) || (t > 946.5 && t < 1072.5) || (t > 1452.5 && t < 1462.578); }
// 天体の名前（英語）から番号を引く（無ければ -1）
static int BodyNamed(const App& app, const char* en) {
    for (size_t k = 0; k < app.B.size(); k++)
        if (std::strcmp(app.B[k].d.en, en) == 0) return (int)k;
    return -1;
}
// フィラエの切り離し（2014-11-12 08:35 UTC）と、はやぶさ2 のカプセルの切り離し（2020-12-05 05:30 UTC）
static const double PHILAE_RELEASE = PHILAE_T0 + PHILAE_FROM / 86400, HAYABUSA2_CAPSULE_RELEASE = H2C_T0 + H2C_FROM / 86400;
static const double OSIRIS_REX_CAPSULE_RELEASE = 8666.946;   // オシリス・レックスがカプセルを切り離した時（2023-09-24 10:42 UTC）
static const double DART_SUN_SIDE = -1;   // 衝突の時に高利得アンテナが地球の側になる、機体の回し方
static const double GALILEO_HGA_DEPLOY = -3187.0;   // ガリレオの高利得アンテナを開こうとした日（1991-04-11。時刻は目安）
// 2023-08-17 07:45 UTC: チャンドラヤーン 3 号の着陸機が推進モジュールと分かれる（推進モジュールの軌跡が無い時の代わり）
static const double CH3_SEPARATION = 8628.823;
// SLIM が月面で止まった時（軌跡で止まる 2024-01-19 15:19 TDB = 15:17:51 UTC。JAXA の発表は 15:20 UTC）
static const double SLIM_TOUCHDOWN = 8784.13740;
static const double SLIM_NOSE_DROP = 0.00156;   // 逆立ちした時に頭が地面に着くよう、中心を下げる長さ km（置く高さは原点の 2 m 下が地面）
static const double SLIM_NOZZLE_LOST = SLIM_TOUCHDOWN - 34.0 / 86400;   // 高さ 50 m でノズルが外れた時（JAXA: 接地の 34 秒前）
// 着陸機の形（基準からの秒 s）。スカイクレーンの着陸機は背面カバーを切り離した後、降下段をローバーの上に別に描く（*dsUp: 吊り下げで
// 伸ばした長さ m。降下段を描かない時は負）
static int LanderModel(int li, double s, double* dsUp) {
    const LanderDef& L = LANDERS[li];
    const double* e = L.ev;
    const bool m20 = std::strcmp(L.table, "PERSEVERANCE") == 0;
    *dsUp = -1;
    switch (L.kind) {
    case LK_VENERA:
        return s < 25 ? PM_VEN_SPHERE : s < e[0] ? PM_VEN_BURNT : s < e[4] ? PM_VEN_LANDER : PM_VEN_LANDED;
    case LK_HUYGENS:   // 09:05:53 に大気に入り、包んでいた断熱材が燃え尽きる（時刻は目安）。主パラシュートを開く 09:10:23、前面シールドを
                       // 切り離す 09:10:53、安定用パラシュートに替える 09:25:21、着地 11:38:11（Lebreton ほか 2005）
        return s < 500 ? PM_HUYGENS_COAST : s < 623 ? PM_HUYGENS_ENTRY : s < 653 ? PM_HUYGENS_MAIN_FS : s < 1521 ? PM_HUYGENS_MAIN : s < L.land ? PM_HUYGENS_STAB : PM_HUYGENS;
    case LK_SKYCRANE:
        // パーシビアランスは Karlgaard ほか（MEDLI2 の再構成）の表、吊り下げは NAIF の SPK の説明。キュリオシティのパラシュートと
        // 背面カバーは SPK の軌道の加速度の変わり目から求め、前面シールドはパラシュートの 24 秒後（打ち上げ前の NASA の資料の目安）
        if (s < e[0]) return PM_EDL_ENTRY;
        if (s < e[1]) return m20 ? PM_EDL_CHUTE_M20 : PM_EDL_CHUTE;
        if (s < e[2]) return m20 ? PM_EDL_BACKSHELL_M20 : PM_EDL_BACKSHELL;
        if (s < 0) {   // 背面カバーを切り離した後、着地まで（着地の後に飛び去る降下段は描かない）
            double u = std::max(0.0, std::min(1.0, (s - e[3]) / (e[4] - e[3])));
            *dsUp = L.lower * u * u * (3 - 2 * u);
        }
        // 車輪は吊り下げ終わる時に開き（NASA: 着地の直前）、カメラの塔は 2 日後に立てる（どちらの機体も着陸の 2 日後の日付。時刻は目安）
        if (s < e[4]) return m20 ? PM_M20_STOWED : PM_MSL_STOWED;
        if (s < 2 * 86400) return m20 ? PM_M20_LANDED : PM_MSL_LANDED;
        return m20 ? PM_M20_ROVER : PM_MARS_ROVER;
    case LK_AIRBAG:
        // パラシュートは軌道の加速度の変わり目から。前面シールドはその 20 秒後、着陸機を吊るのはさらに 10 秒後、エアバッグは最初に
        // 地面に当たる 8 秒前、ひもを切るのは 3 秒前（NASA の資料の計画の値）。跳ねて止まるのは 10 分後（目安）。止まった後は花びらを
        // 開いた着陸台の上に載り、ローバーが地面に降りた日時（2004-01-15 08:41・2004-01-31 09:50 UTC ごろ）からローバーだけを描く
        // （エアバッグをしぼませて花びらを開く途中と、残した着陸台は描かない）
        if (s < e[0]) return PM_MER_ENTRY;
        if (s < e[1]) return PM_MER_CHUTE;
        if (s < e[2]) return PM_MER_BACKSHELL;
        if (s < e[3]) return PM_MER_BRIDLE;
        if (s < -3) return PM_MER_AIRBAG_DESC;
        if (s < e[4]) return PM_AIRBAG;
        return s < (li == 3 ? 11.178 : 6.205) * 86400 ? PM_MER_LANDED : PM_MER_ROVER;
    default:
        // パラシュートと背面カバーから離れる時は軌道の加速度の変わり目から。前面シールドはパラシュートの 15 秒後（目安）
        if (s < e[0]) return PM_LEG_ENTRY;
        if (s < e[1]) return PM_LEG_CHUTE;
        // 太陽電池は、舞い上がった塵が落ち着くのを待って着地の 20 分後に開く。インサイトは 2019-02-12 までに地震計・覆い・熱の探査機を
        // 腕で地面に置いた（1 つずつ置く途中は描かない）
        if (s < e[2]) return li == 5 ? PM_LEG_BACKSHELL : PM_INS_BACKSHELL;
        if (s < 1200) return li == 5 ? PM_LEG_POWERED : PM_INS_POWERED;
        if (li == 5) return PM_PHX_LANDED;
        return s < 77.2 * 86400 ? PM_INSIGHT_LANDED : PM_INSIGHT_WORK;
    }
}
// ベネラ 9 号: 着地点の丘の座標（up: 丘の底の上の向き、dn: 斜面の下る向き。南東へ下るとする — 推定）と、その場の斜面の法線
static void VeneraSite(const Body& w, V3 pos, V3* up, V3* dn, V3* normal) {
    *up = Norm(pos - w.pos);
    const V3 east = Norm(Cross(w.pole, *up)), north = Cross(*up, east);
    *dn = Norm(east * 0.8 - north * 0.6);
    const double h = 0.05, g = (VenHill((float)h, 0) - VenHill((float)-h, 0)) / (2 * h);
    *normal = Norm(*up - *dn * g);
}
// ベネラ 9 号の着陸機の向き（-Z が上）。着地してから 1.2 秒で斜面に沿って傾く。降下中はゆっくり揺れる（推定）
static Quaternion VeneraPose(const App& app, int i, double s) {
    const Body& b = app.B[i];
    const LanderDef& L = LANDERS[b.d.lander];
    const Body& w = app.B[LanderWorld(app.B, b.d.lander)];
    V3 up, dn, nm;
    VeneraSite(w, b.pos, &up, &dn, &nm);
    if (s < 0) {   // 惰性で飛ぶ間: 前を進む向きへ（切り離しの時の向きから、ゆっくり回す）
        const Quaternion fly = QuatFromBasis(Norm(VeneraCoast(s - 1) - VeneraCoast(s + 1)), Cross(up, dn)), rel = QuatFromBasis(Y_UP, Norm(b.pos - app.B[B_SUN].pos));
        return QuaternionSlerp(rel, fly, (float)ApolloSmooth((s - VENERA9_SEP - 300) / 3000));
    }
    const V3 v = LanderVelocity(app.B, b.d.lander, std::min(app.tDays, L.t0 + (L.land - 0.6) / 86400));
    const double sp = Len(v) * 1000, f = ApolloSmooth((sp - 45) / 100);
    V3 aim = Norm(up * (1 - f) - Norm(v) * f);
    const double q = s < L.ev[0] ? 0 : s < L.land ? (0.05 - 0.015 * ApolloSmooth((s - L.ev[3]) / 10)) * ApolloSmooth((s - L.ev[0]) / 4) * ApolloSmooth((L.land - s) / 6) : 0;
    aim = Norm(aim + dn * (q * std::sin(s * 0.9)) + Cross(up, dn) * (q * std::cos(s * 0.71)));
    const double t = ApolloSmooth((s - L.land) / 1.2);
    aim = Norm(aim * (1 - t) + nm * t);
    return QuatFromBasis(aim, Cross(up, dn));
}
// 切り離した部品と、着地点の岩場
static void VeneraPieces(const App& app, int i, double s, std::vector<ApolloPiece>* out) {
    const Body& b = app.B[i];
    const LanderDef& L = LANDERS[b.d.lander];
    const Body& w = app.B[LanderWorld(app.B, b.d.lander)];
    V3 up, dn, nm;
    VeneraSite(w, b.pos, &up, &dn, &nm);
    const V3 side = Cross(up, dn), v = s > 0 ? LanderVelocity(app.B, b.d.lander, app.tDays) : V3(), vh = Len(v) > 1e-6 ? Norm(v) : up * -1.0;
    const Quaternion q = VeneraPose(app, i, s), qu = QuatFromBasis(up, side);
    // 傘がふくらむ途中: ひもが先に伸び（o 秒から 0.5 秒ほど）、傘が 1 秒ほどで開く（速さは推定）
    auto open = [](double x, double o) { const float w = (float)(0.07 + 0.93 * ApolloSmooth((x - o - 0.25) / 1.1)); return Vector3{w, w, (float)(0.10 + 0.90 * ApolloSmooth((x - o) / 0.55))}; };
    double x = s - L.ev[0];
    if (x > 0 && x < 25) {   // 殻の上半分は、小さな傘に引かれて後ろへ
        const V3 at = b.pos - vh * (0.012 * x + 0.030 * x * x);
        const Quaternion qv = QuatFromBasis(Norm(vh * -1.0), side);
        const Vector3 k = open(x, 0.1);
        out->push_back({PM_VEN_UPPER, at, qv});
        out->push_back({PM_VEN_BRAKE, at, qv, {k.x * 0.64f, k.y * 0.64f, k.z * 0.64f}});
    }
    if (x > 0.6) {   // 減速用の傘。主パラシュートを開く時に外れ、後ろへ離れる
        const double y = std::max(0.0, s - L.ev[1]);
        if (y < 20) out->push_back({PM_VEN_BRAKE, b.pos - vh * (0.010 * y + 0.012 * y * y), q, open(x, 0.6)});
    }
    if (s > L.ev[0] && s <= L.ev[2]) out->push_back({PM_VEN_LOWER, b.pos, q});
    if (s > L.ev[1] + 0.5 && s <= L.ev[3]) out->push_back({PM_VEN_CHUTES, b.pos, q, open(s - L.ev[1], 0.5)});
    x = s - L.ev[2];
    if (x > 0 && x < 40) out->push_back({PM_VEN_LOWER, b.pos - up * (0.0008 * x + 0.0038 * x * x) + dn * (0.0006 * x), QuaternionMultiply(q, QuaternionFromAxisAngle({1, 0, 0}, (float)(0.5 * x)))});
    x = s - L.ev[3];
    if (x > 0 && x < 60) out->push_back({PM_VEN_CHUTES, b.pos + up * (0.004 * x + 0.0022 * x * x) + dn * (0.0008 * x * x), QuaternionMultiply(QuaternionSlerp(q, qu, (float)ApolloSmooth(x / 2)), QuaternionFromAxisAngle({1, 0, 0}, (float)(0.10 * std::sin(x * 0.8)))), {(float)(1 / (1 + 0.05 * x)), (float)(1 / (1 + 0.05 * x)), 1}});
    if (s > L.land - 900) {   // 岩場は降りてくる 15 分前から
        const V3 o = b.pos - up * (std::max(0.0, SurfaceDist(w, b.pos)));
        const Quaternion g = QuatFromBasis(up, side);
        for (int k = 0; k < 5; k++) out->push_back({PM_VEN_GROUND + k, o, g});
    }
}
// 着陸機の向き（-Z が上）: 前面シールドを進む向きへ（パラシュートは後ろへなびく）。地表に対して秒速 200 m より遅くなると上を天頂へ
// 向けていく（秒速 100 m で真上。パラシュートは風と一緒に流れるので、遅い時は地表に対する速さの向きを使わない）
static void LanderAim(const App& app, int i, int pm, double t, V3 pos, V3* up, V3* aim, V3* hint) {
    const int li = app.B[i].d.lander, k = LanderWorld(app.B, li);
    *up = Norm(pos - (t == app.tDays ? app.B[k].pos : PosAt(app.B, k, t)));
    const V3 v = LanderVelocity(app.B, li, t);
    double sp = Len(v) * 1000, f = std::max(0.0, std::min(1.0, (sp - 100) / 100));
    *aim = *up * (1 - f * f * (3 - 2 * f)) - (sp > 0 ? v * (1.0 / Len(v)) : V3()) * (f * f * (3 - 2 * f));
    *hint = app.B[k].pole;
    const bool rover = pm == PM_MARS_ROVER || pm == PM_MSL_STOWED || pm == PM_MSL_LANDED || pm == PM_M20_ROVER || pm == PM_M20_STOWED || pm == PM_M20_LANDED;
    const V3 dd = rover || pm == PM_MER_ROVER ? LanderDriveDir(app.B, li, t) : V3();
    if (Len(dd) > 0) *hint = Cross(dd, *up);   // ローバーの前（+X）を走ってきた向きへ（+Y = 前 × 天頂）
}
// 着陸機の傘を出してからの秒（傘が開く途中を描く形だけ。開き切った後の形は対象にしない）
static double LanderChuteAge(const LanderDef& L, int pm, double s) {
    if (L.kind == LK_HUYGENS) return pm == PM_HUYGENS_STAB ? s - 1521 : s - 623;
    return s - L.ev[0];
}
// 火星の着陸機・ホイヘンスから離れていく部品: 後ろの覆い、前面シールド、背面カバーと傘、主パラシュート、スカイクレーンの降下段。落ちる速さは、重さと
// 大きさからの目安。形の座標は離れる前の機体と同じ
static void LanderPieces(const App& app, int i, double s, std::vector<ApolloPiece>* out) {
    const LanderDef& L = LANDERS[app.B[i].d.lander];
    const int w = LanderWorld(app.B, app.B[i].d.lander);
    const double* e = L.ev;
    if (L.kind == LK_VENERA || s < (L.kind == LK_HUYGENS ? 623 : e[1]) || s > (L.kind == LK_HUYGENS ? 1600 : 60)) return;
    auto at = [&](double x) { return L.t0 + x / 86400; };
    auto pose = [&](double x) {
        V3 up, aim, hint;
        LanderAim(app, i, -1, at(x), PosAt(app.B, i, at(x)), &up, &aim, &hint);
        return QuatFromBasis(aim, hint);
    };
    auto part = [&](int pm, double x0, double show, double vt, double tau, double spin, double lift = 0, double up = 0) {
        const double x = s - x0;
        if (x < 0 || x > show) return;
        const Quaternion q = pose(x0 - 0.01);
        ApolloPiece p = {pm, AirDrift(app, i, w, at(x0), app.tDays, vt, tau, up), QuaternionMultiply(q, QuaternionFromAxisAngle({1, 0, 0}, (float)(spin * DEG * x)))};
        if (lift != 0) p.pos = p.pos + FromF(Vector3RotateByQuaternion({0, 0, (float)(-lift * 0.001)}, q));
        out->push_back(p);
    };
    switch (L.kind) {
    case LK_HUYGENS: {
        part(PM_HUYGENS_COVER, 623, 40, 15, 3, 0);
        part(PM_HUYGENS_SHIELD, 653, 60, -18, 5, 3);
        const double x = s - 1521;
        if (x >= 0 && x < 60) out->push_back(LooseChute(PM_HUYGENS_MAIN, AirDrift(app, i, w, at(1521), app.tDays, 6, 1.5), pose(1521 - 0.01), x));
        return;
    }
    case LK_SKYCRANE: {
        const bool m20 = L.lower > 7.15;
        part(PM_EDL_SHIELD, e[1], 60, 105, 25, 2);
        part(m20 ? PM_EDL_SHELL_CHUTE_M20 : PM_EDL_SHELL_CHUTE, e[2], 60, 35, 2.5, 0);
        // 降下段: 着地の 0.7 秒後にひもを切り、6 秒の噴射で北西へ傾いて上がり、弧を描いて約 650 m 先に落ちる（NASA の公表の「約 650 m」に合わせた推定。向きは目安）
        if (s >= 0) {
            const Body& b = app.B[i];
            const V3 up = Norm(b.pos - app.B[w].pos), east = Norm(Cross(app.B[w].pole, up)), dir = Norm(Cross(up, east) - east), go = Norm(up + dir);
            const double y = std::max(0.0, s - 0.7), y1 = std::min(y, 6.0), y2 = y - y1, a = 7;
            const V3 d = go * (0.5 * a * y1 * y1 + a * 6 * y2) - up * (0.5 * 3.71 * y2 * y2);
            V3 u2, aim, hint;
            LanderAim(app, i, m20 ? PM_M20_LANDED : PM_MSL_LANDED, app.tDays, b.pos, &u2, &aim, &hint);
            const V3 at0 = b.pos + up * ((ROVER_DECK + L.lower) * 0.001) + d * 0.001;
            if (y2 > 0 && SurfaceDist(app.B[w], at0) < 0.001) return;
            const Quaternion tilt = QuaternionFromAxisAngle(ToF(Cross(up, dir)), (float)(35 * DEG * ApolloSmooth((s - 0.5) / 1.8)));
            const Quaternion q = QuaternionMultiply(tilt, QuatFromBasis(aim, hint));
            out->push_back({PM_DESCENT_STAGE, at0, q});
            const float len = (float)L.lower + 0.22f;   // 切れたひもは降下段に付いて行く
            out->push_back({PM_BRIDLES, at0 + FromF(Vector3RotateByQuaternion({0, 0, len * 0.001f}, q)), q, {1, 1, len}});
        }
        return;
    }
    case LK_AIRBAG:   // 背面カバーは、ひもを切った後もロケットの残りの力で上へ離れる
        part(PM_MER_SHIELD, e[1], 60, 95, 15, 3);
        part(PM_MER_SHELL_CHUTE, -3, 45, 15, 4, 0, 21.30, 18);
        return;
    default:
        part(PM_LEG_SHIELD, e[1], 60, 95, 15, 3);
        part(PM_LEG_SHELL_CHUTE, e[2], 60, 20, 2, 0);
        return;
    }
}
#include "launchpad_draw.h"
// 大気に入って焦げていく途中: 次の（焦げた）形と、その濃さ 0..1 を返す。形そのものは決まった時刻に替わるので、その前の間に濃くしていく
// （焦げる時間は推定。熱の強い、前の側から変わる）
static double CharBlend(const App& app, int pm, int mission, int lnK, double lnS, bool ven, double venS, int* burnt) {
    double left = NAN, span = 60;   // 形が替わるまでの秒と、焦げるのにかかる秒
    if (pm == PM_VOSTOK_BALL && lnK >= 0) { *burnt = PM_VOSTOK_BURNT; left = VOS_TIMES.burnt - lnS; }
    else if (pm == PM_VEN_SPHERE && ven) { *burnt = PM_VEN_BURNT; left = 25 - venS; span = 20; }
    else if (mission >= 0 && (pm == PM_APOLLO_CM || pm == PM_ORION_CM)) {
        const ApolloMission& m = APOLLO_MISSIONS[mission];
        const bool ap = pm == PM_APOLLO_CM;
        *burnt = ap ? PM_CM_CHARRED : PM_ORION_CHARRED;
        const double td = ap ? ApolloShapeChange(m, PM_APOLLO_CM, PM_CM_DROGUE) : ApolloShapeChange(m, PM_ORION_CM, PM_ORION_DROGUE);
        left = (td - app.tDays) * 86400 - (ap || ArtemisProx(m) ? 450 : 830);
    }
    return left > 0 && left < span ? 1 - left / span : 0;
}
// スピリット・オポチュニティの背面カバーの固体ロケット 3 本（MerRockets と同じ置き方。rim はカバーの縁の高さ）。着地の 6 秒前に点火し、
// 3 秒前にひもを切った後も少し噴く（長さは NASA の資料の目安）
static const double MER_RAD_ON = -6, MER_RAD_OFF = -2;
static void DrawMerRockets(V3 rel, Quaternion q, double s, double rate, float rim, double lit) {
    const double e = JetFade(s, MER_RAD_ON, MER_RAD_OFF, rate);
    if (e <= 0) return;
    for (int k = 0; k < 3; k++) {
        const float a = 2 * PI * k / 3 + 0.5f;
        const Vector3 d = Vector3Normalize({cosf(a) * 0.65f, sinf(a) * 0.65f, 0.76f});
        const ApolloNozzle nz = {cosf(a) * 0.98f + d.x * 0.09f, sinf(a) * 0.98f + d.y * 0.09f, -rim - 0.12f + d.z * 0.09f, 0.055f, JET_SOLID};
        DrawPlumeNozzles(rel, q, &nz, 1, JET_SOLID, FromF(d), e, 35, lit);   // 火星の空気の薄さは地球の高さ 35 km ほど
    }
}
// はやぶさ2 のカプセルの形と向き: 1 分に 18.7 回で回りながら（公表値）シールドを突入の向きへ向けて飛び、空気の中では進む向きへ、傘の下では真っすぐ立つ
static int H2cModel(double s) { return s < H2C_ENTRY + 82 ? PM_H2C_FRESH : s < H2C_CHUTE ? PM_H2C_BURNT : s < H2C_LAND ? PM_H2C_CHUTE : PM_H2C_BOX; }
static Quaternion H2cPose(const App& app, double tDays) {
    const H2cLink& L = H2cOf(app.B);
    const double s = (tDays - H2C_T0) * 86400, om = 18.7 / 60 * 2 * PI;
    const V3 up = Norm(H2cPosAt(app.B, tDays) - PosAt(app.B, B_EARTH, tDays));
    V3 d = L.dir;
    if (s > H2C_ENTRY) {
        const double h = 0.25 / 86400;
        auto fix = [&](double t) { return H2cOnEarth(app.B[B_EARTH], (t - H2C_T0) * 86400, SpinAt(app.B, B_EARTH, tDays)); };
        const double tt = std::min(tDays, H2C_T0 + H2C_LAND / 86400 - 2 * h);
        d = Norm(fix(tt + h) - fix(tt - h));
    }
    const double k = PhilaeSmooth((s - H2C_ENTRY - 20) / 30), c = PhilaeSmooth((s - H2C_CHUTE) / 3);
    const V3 f = Norm(L.dir * (1 - k) + d * k), z = Norm(f * -(1 - c) + up * c);
    // 回る角度: 傘を開いた後はゆっくりになり、着地で止まる
    const double x = s < H2C_CHUTE ? s : H2C_CHUTE + 4 * (1 - std::exp(-std::min(s, H2C_LAND) / 4 + H2C_CHUTE / 4)) + (std::min(s, H2C_LAND) - H2C_CHUTE) * 0.03;
    const V3 e = Norm(Cross(z, L.side)), n = Cross(z, e);
    const double a = std::fmod(om * std::max(0.0, x), 2 * PI);
    return QuatFromBasis(z, e * std::cos(a) + n * std::sin(a));
}
static void H2cPieces(const App& app, int i, std::vector<ApolloPiece>* out) {
    const double s = (app.tDays - H2C_T0) * 86400, tc = H2C_T0 + H2C_CHUTE / 86400, x = s - H2C_CHUTE;
    if (x >= 0 && x < 20) {
        const Quaternion q = H2cPose(app, tc - 0.01 / 86400);
        const V3 side = FromF(Vector3RotateByQuaternion({1, 0, 0}, q)) * 0.001;
        out->push_back({PM_H2C_FRONT, AirDrift(app, i, B_EARTH, tc, app.tDays, 60, 1.5, -2) + side * (1.2 * x), QuaternionMultiply(q, QuaternionFromAxisAngle({1, 0, 0}, (float)(x * 0.8)))});
        out->push_back({PM_H2C_BACK, AirDrift(app, i, B_EARTH, tc, app.tDays, 26, 0.5, 6) - side * (2.5 * x), QuaternionMultiply(q, QuaternionFromAxisAngle({0, 1, 0}, (float)(x * 2.1)))});
    }
    if (s >= H2C_LAND) {
        const double tO = H2C_T0 + H2C_LAND / 86400;
        const V3 up = Norm(app.B[i].pos - app.B[B_EARTH].pos);
        V3 w = Norm(Cross(app.B[B_EARTH].pole, up));
        Quaternion qe;
        ApolloPiece p = ChuteLayDown(app, i, tO, app.tDays, H2cPose(app, tO - 1e-3 / 86400), PM_H2C_CHUTE, -0.30, 5.0, 2.0, 3.0, &w, &qe, 0.35);
        p.cut = {-0.30f, 1, 1, 2};
        out->push_back(p);
    }
}
// フィラエの向き。公表値: 降下中は 8.6 分で 1 回転、最初の接地の後は 13 秒で 1 回転、崖に当たった後は 24 秒で 1 回転しながら転がり、最後は
// 横倒し。軸の向き（最初の接地点の面に垂直）、揺れ方、横倒しの向きは推定
static Quaternion PhilaePose(const App& app, double tDays) {
    const double s = (tDays - PHILAE_T0) * 86400;
    const Body& w = app.B[PhilaeOf(app.B).comet];
    auto world = [&](const double* f, double x) {   // 核に固定した向き f の、切り離しから x 秒の時の向き
        const double a = SpinAt(app.B, PhilaeOf(app.B).comet, PHILAE_T0 + x / 86400), cs = std::cos(a), sn = std::sin(a);
        return Norm((w.ex * cs - w.ez * sn) * f[0] + w.pole * f[2] - (w.ex * sn + w.ez * cs) * f[1]);
    };
    static const V3 up = world(PHILAE_N1, PHILAE_TD1);
    auto spun = [&](double x) {   // 回転軸を上にして回る姿勢
        // 回った角度: 接地の 2 分後には 13 秒で 1 回転（速くなるのにかかる時間は推定）
        const double a = 2 * PI * std::min(x, PHILAE_TD1) / 516;
        const double y = std::max(0.0, x - PHILAE_TD1), b = 2 * PI / 13 * (y < 120 ? y * y / 240 : y - 60);
        const V3 e = Norm(Cross(up, Y_UP)), n = Cross(up, e);
        const double wob = 0.16 * PhilaeSmooth(y / 200), c = a + b * 0.93;
        const V3 ax = Norm(up + (e * std::cos(c) + n * std::sin(c)) * wob);
        const V3 fwd = e * std::cos(a + b) + n * std::sin(a + b);
        return QuatFromBasis(ax, fwd);
    };
    if (s <= PHILAE_HIT) {
        Quaternion q = spun(std::max(0.0, s));
        if (s < 400) {   // 離れた直後は、ロゼッタに付いていた向き（上の面がロゼッタの反対側）から回転軸の向きへ（目安）
            const V3 sep = PhilaeOf(app.B).sep;
            q = QuaternionSlerp(QuatFromBasis(sep, Y_UP), q, (float)PhilaeSmooth((s - 60) / 340));
        }
        return q;
    }
    static const Quaternion qHit = spun(PHILAE_HIT);
    static const V3 axis = Norm(up * 0.62 + Norm(Cross(up, Y_UP)) * 0.78);
    auto tumble = [&](double x) { return QuaternionMultiply(QuaternionFromAxisAngle({(float)axis.x, (float)axis.y, (float)axis.z}, (float)std::fmod(2 * PI * x / 24, 2 * PI)), qHit); };
    if (s <= PHILAE_TD2) return tumble(s - PHILAE_HIT);
    // 横倒し（面の垂直から 80°）。本体の上が向く先は推定
    const V3 ne = world(PHILAE_NE, s), side = Norm(Cross(ne, w.pole));
    const Quaternion last = QuatFromBasis(ne * std::cos(80 * DEG) + side * std::sin(80 * DEG), Norm(ne * std::sin(80 * DEG) - side * std::cos(80 * DEG)));
    if (s >= PHILAE_END) return last;
    const double y = s - PHILAE_TD2, T = PHILAE_END - PHILAE_TD2;   // 転がる速さを落としながら、止まった時の向きへ
    return QuaternionSlerp(tumble(PHILAE_TD2 - PHILAE_HIT + y - y * y / (2 * T)), last, (float)PhilaeSmooth(y / T));
}
// ルノホート 1 号: わだち、着陸段と斜路、車輪とふた。車体は呼んだ側が描く。rel: 車のカメラからの位置
static Quaternion LunoPose(const App& app, double s) {
    const Body& w = app.B[B_MOON];
    const LunoState L = LunoAt(w, s);
    return QuatFromBasis(BodyFixedToWorld(w, L.up, w.spin), BodyFixedToWorld(w, L.nose, w.spin));
}
static void DrawLuno(App& app, double s, V3 rel, const Matrix& model) {
    const Body& w = app.B[B_MOON];
    const LunoState L = LunoAt(w, s);
    auto W = [&](V3 v) { return BodyFixedToWorld(w, v, w.spin); };
    const V3 baseRel = rel + W(L.base - L.pos);
    // わだち: 車輪の爪の跡の濃淡を付けた帯。土が踏み固められて、まわりより暗く見える
    static std::vector<V3> edge[2];
    const double d0 = LUNO_EDGE + LUNO_RUN + 0.05, step = 0.08, d1 = std::min(LunoDist(s) + LUNO_WB / 2, LUNO_GOAL + LUNO_WB / 2);
    // 高さは地形から求めて覚えておく。ブラウザ版は細かい地形を後から読むので、高さが変わったら求め直す
    static double key[2] = {};
    const double now[2] = {LanderSurfR(w, L.o), LanderSurfR(w, Norm(L.o + (L.fwd * LUNO_GOAL) * (0.001 / Len(L.base))))};
    if (now[0] != key[0] || now[1] != key[1]) edge[0].clear(), edge[1].clear(), key[0] = now[0], key[1] = now[1];
    if (edge[0].empty())
        for (double d = d0; d < LUNO_GOAL + LUNO_WB; d += step)
            for (int k = 0; k < 2; k++)
                for (const double x : {-0.1, 0.1}) {
                    double f, r, t;
                    LunoPath(d, &f, &r, &t);
                    const double side = (k ? 1 : -1) * LUNO_TRACK / 2 + x;
                    const V3 o = Norm(L.o + (L.fwd * (f - side * std::sin(t)) + L.right * (r + side * std::cos(t))) * (0.001 / Len(L.base)));
                    edge[k].push_back(o * LanderSurfR(w, o));
                }
    const int n = (int)std::min((double)edge[0].size() / 2 - 1, (d1 - d0) / step);
    if (n > 0) {
        rlDisableDepthMask();
        const V3 o = L.base;
        for (int k = 0; k < 2; k++)
            for (int i = 0; i < n; i++) {
                const Vector3 a = ToF(baseRel + W(edge[k][i * 2] - o)), b = ToF(baseRel + W(edge[k][i * 2 + 1] - o)), c = ToF(baseRel + W(edge[k][i * 2 + 3] - o)), e = ToF(baseRel + W(edge[k][i * 2 + 2] - o));
                const Color col = {12, 11, 10, (unsigned char)(i % 2 ? 120 : 72)};
                DrawTriangle3D(a, b, c, col);
                DrawTriangle3D(a, c, e, col);
            }
        rlDrawRenderBatchActive();
        rlEnableDepthMask();
    }
    static const float turn = Vector3Transform({0, 0, -1}, MatrixRotateX(0.1f)).y > 0 ? 1.0f : -1.0f;   // 上の点が前へ動く回り方
    const double a = LunoDist(s) / LUNO_WR;
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < 4; i++) {
            const Matrix m = MatrixMultiply(MatrixMultiply(MatrixRotateZ(k ? 0 : PI), MatrixRotateX(turn * (float)std::fmod(a + i * 0.7 + k, 2 * PI))),
                                            MatrixTranslate((float)((k ? 1 : -1) * LUNO_TRACK / 2), (float)(LUNO_WB * (0.5 - i / 3.0)), (float)-(LUNO_WR + L.wheel[k][i])));
            GshMesh(app.probeMesh[PM_LUNO_WHEEL], app.shipMat, MatrixMultiply(m, model), app.probeOuter[PM_LUNO_WHEEL]);
        }
    const Matrix lid = MatrixMultiply(MatrixRotateX(-turn * (float)(LunoLid(s) * 150 * DEG)), MatrixTranslate(0, (float)LUNO_HINGE_Y, (float)-LUNO_HINGE_Z));
    GshMesh(app.probeMesh[PM_LUNO_LID], app.shipMat, MatrixMultiply(lid, model), app.probeOuter[PM_LUNO_LID]);
    const Matrix st = MatrixMultiply(MatrixMultiply(MatrixScale(0.001f, 0.001f, 0.001f), QuaternionToMatrix(QuatFromBasis(W(L.o), W(L.fwd)))),
                                     MatrixTranslate((float)baseRel.x, (float)baseRel.y, (float)baseRel.z));
    GshMesh(app.probeMesh[PM_LUNO_STAGE], app.shipMat, st, app.probeOuter[PM_LUNO_STAGE]);
    const float down = (float)std::atan2(LUNO_DECK, LUNO_RUN), up = 82 * (float)DEG, ang = up + (-down - up) * (float)LunoRamp(s);
    for (int k = 0; k < 2; k++) {
        const Matrix m = MatrixMultiply(MatrixMultiply(MatrixRotateX(-turn * ang), MatrixTranslate(0, (float)LUNO_EDGE, (float)-LUNO_DECK)), MatrixRotateZ(k ? PI : 0));
        GshMesh(app.probeMesh[PM_LUNO_RAMP], app.shipMat, MatrixMultiply(m, st), app.probeOuter[PM_LUNO_RAMP]);
    }
}
static void DrawLunoJets(App& app, double s, V3 rel) {
    const double e = LunoThrust(s);
    if (e <= 0) return;
    const Body& w = app.B[B_MOON];
    const LunoState L = LunoAt(w, s);
    const V3 baseRel = rel + BodyFixedToWorld(w, L.base - L.pos, w.spin);
    ApolloNozzle nz[2];
    int n = 0;
    if (e >= 1) nz[n++] = {0, 0, -0.34f, 0.27f, JET_HYPER, 1};
    else for (int k = -1; k <= 1; k += 2) nz[n++] = {k * 0.42f, 0, -0.56f, 0.085f, JET_HYPER, 1};
    DrawPlumeNozzles(baseRel, QuatFromBasis(BodyFixedToWorld(w, L.o, w.spin), BodyFixedToWorld(w, L.fwd, w.spin)), nz, n, JET_HYPER, V3(0, 0, 1), 1, 1e3, 1);
}
// インジェニュイティの向き: 地面にいる間は地面の傾きに、飛んでいる間は風上へ少し傾く
static Quaternion HeliPose(const App& app, int i, double s) {
    const Body& b = app.B[i];
    const Body& w = app.B[MarsIndex(app.B)];
    const V3 up = Norm(b.pos - w.pos), east = Norm(Cross(w.pole, up)), north = Cross(up, east);
    const V3 o = HeliLocalDir(s), oe = Norm(Cross(V3(0, 1, 0), o)), on = Cross(o, oe);
    const double d = 0.35e-3 / w.d.radius;   // 足の位置（35 cm）での地面の高さから
    auto R = [&](V3 x) { return LanderSurfR(w, Norm(o + x * d)); };
    const double se = (R(oe) - R(oe * -1.0)) / 0.7e-3, sn = (R(on) - R(on * -1.0)) / 0.7e-3;
    const double fly = HeliSmooth(HeliHeight(s) / 0.3), t = HeliTilt(s) * DEG;
    const V3 wind = east * std::sin(126 * DEG) + north * std::cos(126 * DEG);
    // 細かい揺れは推定
    const V3 sway = (east * std::sin(s * 2.1) + north * std::sin(s * 1.7 + 1)) * (0.5 * DEG * fly);
    const V3 axis = Norm(up - (east * se + north * sn) * (1 - fly) + wind * std::tan(t) + sway);
    const double y = HeliHeading(s) * DEG;
    const V3 nose = north * std::cos(y) + east * std::sin(y);
    return QuatFromBasis(axis, nose);
}
// ローター: 遅い間は羽根を、速くなると羽根の代わりに薄い円を描く（毎秒 42 回転なので、羽根は目では見分けられない）
static void HeliRotors(App& app, double s, const Matrix& model, int locChar) {
    const double w = HeliSpin(s), turns = HeliTurns(s), blur = HeliSmooth((w - 0.06) / 0.30);
    for (int e = 0; e < 2; e++) {
        const int pm = PM_HELI_UPPER + e;
        const Matrix m = MatrixMultiply(MatrixRotateZ((float)((e ? -1 : 1) * 2 * PI * std::fmod(turns, 1.0) + (e ? 2.1 : 0.4))), model);
        if (blur < 1) {
            if (blur <= 0) GshMesh(app.probeMesh[pm], app.shipMat, m, app.probeOuter[pm]);
            else {
                const Vector2 c = {(float)((1 - blur) + 0.35) / 1.7f, 1e6f};
                SetShaderValue(app.shipShader, locChar, &c, SHADER_UNIFORM_VEC2);
                if (blur < 0.6) GshMesh(app.probeMesh[pm], app.shipMat, m, app.probeOuter[pm]);   // 影は、速く回って薄くなるまで
                else DrawMesh(app.probeMesh[pm], app.shipMat, m);
            }
        }
        if (blur > 0) {
            Vector2 c = {(float)(0.13 * blur + 0.35) / 1.7f, 1e6f};
            SetShaderValue(app.shipShader, locChar, &c, SHADER_UNIFORM_VEC2);
            rlDisableDepthMask();
            DrawMesh(app.probeMesh[PM_HELI_DISC_U + e], app.shipMat, model);
            rlDrawRenderBatchActive();
            rlEnableDepthMask();
        }
        const Vector2 c = {0, 1};
        SetShaderValue(app.shipShader, locChar, &c, SHADER_UNIFORM_VEC2);
    }
}
static void DrawProbes(App& app) {
    static const int locChar = GetShaderLocation(app.shipShader, "charring");
    static const int locCut = GetShaderLocation(app.shipShader, "chuteCut"), locLift = GetShaderLocation(app.shipShader, "chuteLift");
    auto setCut = [&](Vector4 cut, float lift) {
        SetShaderValue(app.shipShader, locCut, &cut, SHADER_UNIFORM_VEC4);
        SetShaderValue(app.shipShader, locLift, &lift, SHADER_UNIFORM_FLOAT);
        g_gsh.cut = cut, g_gsh.lift = lift;
    };
    const Cam& c = app.cam;
    PadScene pads;   // 発射場は機体より先に描き、そばにいる機体と奥行きを共有する。煙はその後
    DrawLaunchPads(app, &pads);
    auto meshAt = [&](int pm, V3 pos, Quaternion q, Vector3 sc, float rot, Vector4 cut = {0, 1, 1, 0}) {
        V3 rel = ViewRel(app, pos);
        Matrix s = MatrixMultiply(MatrixMultiply(MatrixRotateZ(-rot), MatrixScale(0.001f * sc.x, 0.001f * sc.y, 0.001f * sc.z)), MatrixRotateZ(rot));
        Matrix model = MatrixMultiply(MatrixMultiply(s, QuaternionToMatrix(q)),
                                      MatrixTranslate((float)rel.x, (float)rel.y, (float)rel.z));
        rlDisableBackfaceCulling();
        if (cut.w > 0) setCut(cut, 0);
        GshMesh(app.probeMesh[pm], app.shipMat, model, app.probeOuter[pm]);
        if (cut.w > 0) setCut({0, 1, 1, 0}, 0);
        rlEnableBackfaceCulling();
    };
    // いちばん手前の物までの距離の半分（奥行きの手前の限り。広い範囲の物を 1 つの奥行きで描く時に、奥行きの細かさを保つ）
    auto nearOf = [&](const std::vector<ApolloPiece>& ps, double d) {
        for (const ApolloPiece& p : ps) d = std::min(d, Len(ViewRel(app, p.pos)) - (double)app.probeOuter[p.pm] * 1.25);
        return std::max(1e-5, d * 0.5);
    };
    // アポロ計画: 月面に残した物。月着陸船がいる間は月着陸船と、離陸した後は下降段と、同じ奥行きの描画の中で描く
    std::vector<ApolloPiece> siteNear[APOLLO_COUNT];
    for (int m = 0; m < APOLLO_COUNT; m++) {
        ApolloSurfaceAt(app, m, &siteNear[m]);
        V3 pos, up;
        if (!ApolloDescentStage(app, m, &pos, &up)) continue;
        std::vector<ApolloPiece> ps;
        ps.swap(siteNear[m]);
        V3 east = Cross(app.B[B_MOON].pole, up);
        ApolloPiece ds;
        ds.pm = PM_LM_DESCENT;
        ds.pos = pos;
        ds.q = QuatFromBasis(up, Len(east) > 1e-9 ? Norm(east) : V3(1, 0, 0));
        ps.push_back(ds);
        V3 rel = ViewRel(app, pos);
        double dist = Len(rel), size = 0.01;
        if (0.01 / dist * c.focal < 0.5) continue;
        for (const ApolloPiece& p : ps) size = std::max(size, Len(p.pos - pos) + (double)app.probeOuter[p.pm] * 1.25);
        if (Dot(rel, c.fwd) < -size) continue;
        const double passN = nearOf(ps, 1e9), passF = dist + size + std::min(1.0, GshReach(app, pos, 0.01));
        SetPassProjection(c, passN, passF);
        ClearDepth();
        SetShipLighting(app, pos);
        Vector3 fillDir = ToF(Norm(c.pos - pos)), fillColor = {0.3f, 0.3f, 0.32f}, zero = {0, 0, 0};
        float off = 0;
        SetShaderValue(app.shipShader, app.locFillDir, &fillDir, SHADER_UNIFORM_VEC3);
        SetShaderValue(app.shipShader, app.locFillColor, &fillColor, SHADER_UNIFORM_VEC3);
        SetShaderValue(app.shipShader, app.locEngColor, &zero, SHADER_UNIFORM_VEC3);
        SetShaderValue(app.shipShader, app.locEngGlow, &off, SHADER_UNIFORM_FLOAT);
        SetShaderValue(app.shipShader, app.locNavBlink, &off, SHADER_UNIFORM_FLOAT);
        GshBegin();
        for (const ApolloPiece& p : ps) meshAt(p.pm, p.pos, p.q, p.scale, p.scaleRot);
        GshEnd(app, passN, passF);
    }
    // アポロ計画: 機体から離れていく部品（月着陸船を引き出す手順の第3段とアダプターの板、切り離したサターンの段）。機体の
    // そば（60 m 以内）の物は機体と同じ奥行きの描画の中で描く（別々に描くと、後に描いた司令船につながった月着陸船が、手前の
    // 第3段のアダプターより前に出る）
    std::vector<ApolloPiece> tdeNear[APOLLO_COUNT];
    std::vector<ApolloPiece> tdeFar;
    for (int m = 0; m < APOLLO_COUNT; m++) {
        ApolloPieces ps;
        if (!ApolloPiecesAt(app, m, &ps)) continue;
        int csm = ApolloBody(app, m, 0);
        for (const ApolloPiece& p : ps.parts) (Len(p.pos - app.B[csm].pos) < 0.06 ? tdeNear[m] : tdeFar).push_back(p);
    }
    // 打ち上げのロケットから切り離した部品（機体のそば 300 m 以内の物は機体と同じ描画の中で）
    std::vector<ApolloPiece> lnNear[LAUNCH_COUNT];
    int lnBody[LAUNCH_COUNT];
    for (int k = 0; k < LAUNCH_COUNT; k++) {
        lnBody[k] = -1;
        for (size_t i = 0; i < app.B.size(); i++)
            if (LaunchOf(app, (int)i) == k) lnBody[k] = (int)i;
        if (lnBody[k] < 0 || !app.B[lnBody[k]].active) continue;
        std::vector<ApolloPiece> ps;
        LaunchPiecesAt(app, lnBody[k], app.tDays, &ps);
        for (const ApolloPiece& p : ps) (Len(p.pos - app.B[lnBody[k]].pos) < 0.3 ? lnNear[k] : tdeFar).push_back(p);
    }
    // 着陸機から離れていく部品
    std::map<int, std::vector<ApolloPiece>> ldNear;
    for (size_t i = 0; i < app.B.size(); i++) {
        if (app.B[i].d.lander < 0 || !app.B[i].active) continue;
        std::vector<ApolloPiece> ps;
        LanderPieces(app, (int)i, (app.tDays - LANDERS[app.B[i].d.lander].t0) * 86400, &ps);
        for (const ApolloPiece& p : ps) {
            if (Len(p.pos - app.B[i].pos) < 0.2) ldNear[(int)i].push_back(p);
            else tdeFar.push_back(p);
        }
    }
    for (const ApolloPiece& p : tdeFar) {
        V3 rel = ViewRel(app, p.pos);
        double dist = Len(rel), size = std::max(0.01, (double)app.probeOuter[p.pm] * 1.1);
        if (app.probeOuter[p.pm] / dist * c.focal < 0.5 || Dot(rel, c.fwd) < -size) continue;
        if (Occluded(app, c.pos, p.pos, -1, SKIP_CRAFT)) continue;
        const double passN = std::max(1e-5, (dist - size) * 0.5), passF = dist + size + std::min(2.0, GshReach(app, p.pos, app.probeOuter[p.pm]));
        SetPassProjection(c, passN, passF);
        ClearDepth();
        SetShipLighting(app, p.pos);
        Vector3 fillDir = ToF(Norm(c.pos - p.pos)), fillColor = {0.3f, 0.3f, 0.32f}, zero = {0, 0, 0};
        float off = 0;
        SetShaderValue(app.shipShader, app.locFillDir, &fillDir, SHADER_UNIFORM_VEC3);
        SetShaderValue(app.shipShader, app.locFillColor, &fillColor, SHADER_UNIFORM_VEC3);
        SetShaderValue(app.shipShader, app.locEngColor, &zero, SHADER_UNIFORM_VEC3);
        SetShaderValue(app.shipShader, app.locEngGlow, &off, SHADER_UNIFORM_FLOAT);
        SetShaderValue(app.shipShader, app.locNavBlink, &off, SHADER_UNIFORM_FLOAT);
        GshBegin();
        meshAt(p.pm, p.pos, p.q, p.scale, p.scaleRot, p.cut);
        GshEnd(app, passN, passF);
    }
    for (size_t i = 0; i < app.B.size(); i++) {
        const Body& b = app.B[i];
        if ((b.d.probe < 0 && b.d.apollo < 0 && b.d.lander < 0) || !b.active) continue;
        // アポロ: 時刻に応じた機体の形（つながっている間の月着陸船は司令船の側で描く）
        int apModel = -1, mission = -1;
        if (b.d.apollo >= 0) {
            int vehicle;
            if (!ApolloVehicleOf(app, (int)i, &mission, &vehicle)) continue;
            apModel = ApolloModel(APOLLO_MISSIONS[mission], vehicle, app.tDays);
            if (apModel < 0) continue;
        }
        double dsUp = -1;
        int ldModel = b.d.lander >= 0 ? LanderModel(b.d.lander, (app.tDays - LANDERS[b.d.lander].t0) * 86400, &dsUp) : -1;
        double size = apModel >= 0 ? std::max(0.02, (double)app.probeOuter[apModel] * 1.1) : 0.02;
        if (ldModel >= 0) size = std::max(0.02, (double)app.probeOuter[ldModel] * 1.1);
        if (apModel >= 0 && ApolloBurnAt(b.d, app.tDays)) size += 0.55;   // 噴流の分（長さ 280 m まで）
        const std::vector<ApolloPiece>* near = nullptr;   // 同じ描画で描く部品
        for (int m = 0; m < APOLLO_COUNT && apModel >= 0; m++)
            if (!tdeNear[m].empty() && ApolloBody(app, m, 0) == (int)i) near = &tdeNear[m];
        const bool site = apModel >= 0 && mission >= 0 && ApolloBody(app, mission, 1) == (int)i && !siteNear[mission].empty();
        if (site) near = &siteNear[mission];
        // 打ち上げ: ロケットの形（探査機が離れるまで）
        int lnK = LaunchOf(app, (int)i), lnModel = -1;
        double lnS = 0;
        if (lnK >= 0) {
            lnS = (app.tDays - LaunchT0(LAUNCHES[lnK])) * 86400;
            lnModel = LaunchModel(LAUNCHES[lnK], lnS);
            if (lnModel >= 0) size = std::max(size, (double)app.probeOuter[lnModel] * 1.1 + 0.4);   // 噴流の分（長さ 210 m まで）
            if (!lnNear[lnK].empty()) near = &lnNear[lnK];
        }
        std::vector<ApolloPiece> venPs;
        const bool ven = ldModel >= 0 && LANDERS[b.d.lander].kind == LK_VENERA;
        const double venS = ven ? (app.tDays - LANDERS[b.d.lander].t0) * 86400 : 0;
        if (ven) {
            VeneraPieces(app, (int)i, venS, &venPs);
            if (!venPs.empty()) near = &venPs;
        }
        if (const auto it = ldNear.find((int)i); it != ldNear.end()) near = &it->second;
        if (b.d.h2cap) {   // はやぶさ2 のカプセル: 傘を開く時に離れる前後のシールドと、着地して倒れる傘
            H2cPieces(app, (int)i, &venPs);
            if (!venPs.empty()) near = &venPs;
            size = std::max(size, 0.0075);
        }
        if (b.d.luno) size = 0.045;   // 着陸段と、わだちと、噴流の分
        // 人工衛星: 機体の大きさ（ISS は中心から端まで 57 m。20 m のままだと、近くから見て奥の端が切れる）
        if (b.d.tleN > 0) size = std::max(size, b.outer * 1.1);
        if (near)
            for (const ApolloPiece& p : *near) size = std::max(size, Len(p.pos - b.pos) + (double)app.probeOuter[p.pm] * 1.1);
        V3 rel = ViewRel(app, b.pos);
        double dist = Len(rel);
        if (0.015 / dist * c.focal < 0.5 || Dot(rel, c.fwd) < -size) continue;
        if (Occluded(app, c.pos, b.pos, (int)i, SKIP_CRAFT)) continue;
        const PadFrame* padF = pads.shared && pads.f.body == (int)i && (apModel == pads.f.model || lnModel == pads.f.model) ? &pads.f : nullptr;
        if (padF) SetPassProjection(c, pads.near, pads.far);
        const double passN = site ? nearOf(siteNear[mission], dist - (double)app.probeOuter[apModel] * 1.1) : std::max(1e-5, (dist - size) * 0.5);
        const double passF = dist + size + std::min(3.0, GshReach(app, b.pos, std::min(size, 0.04)));
        if (!padF) SetPassProjection(c, passN, passF), ClearDepth();
        if (!padF) GshBegin();
        SetShipLighting(app, b.pos);
        // 太陽の反対側から見ると真っ黒な影絵になるので、視点側から弱い補助光を当てる（雲・もやの下は空の光だけ）
        if (!UnderHaze(app, b.pos)) {   // （曇り空の下では空の光だけ）
            Vector3 fillDir = ToF(Norm(c.pos - b.pos)), fillColor = {0.3f, 0.3f, 0.32f};
            if (pads.on && (apModel == pads.f.model || lnModel == pads.f.model)) PadCraftFill(app, pads, (int)i, &fillColor);
            SetShaderValue(app.shipShader, app.locFillDir, &fillDir, SHADER_UNIFORM_VEC3);
            SetShaderValue(app.shipShader, app.locFillColor, &fillColor, SHADER_UNIFORM_VEC3);
        }
        {   // ベネラ 9 号の着陸機: 雲ともやの中では光が四方から回り込む
            static const int locWrap = GetShaderLocation(app.shipShader, "fillWrap");
            const float wrap = ven && UnderHaze(app, b.pos) ? 1.0f : 0.0f;
            SetShaderValue(app.shipShader, locWrap, &wrap, SHADER_UNIFORM_FLOAT);
            if (ven) {   // 着地点の岩場も、まわりの地形と同じ球の中だけもやが晴れる
                static const int locClear = GetShaderLocation(app.shipShader, "hazeClear");
                const Body& w = app.B[LanderWorld(app.B, b.d.lander)];
                const float clear = (float)HazeClearRadius(std::max(0.0, SurfaceDist(w, app.cam.pos)));
                SetShaderValue(app.shipShader, locClear, &clear, SHADER_UNIFORM_FLOAT);
            }
        }
        Vector3 zero = {0, 0, 0};
        float off = 0;
        SetShaderValue(app.shipShader, app.locEngColor, &zero, SHADER_UNIFORM_VEC3);
        SetShaderValue(app.shipShader, app.locEngGlow, &off, SHADER_UNIFORM_FLOAT);
        SetShaderValue(app.shipShader, app.locNavBlink, &off, SHADER_UNIFORM_FLOAT);
        // パーカーは耐熱シールドを太陽へ、ほかは高利得アンテナを地球へ向ける
        // パーカー・JWST・メッセンジャー（日よけ）は太陽へ、地球を回る人工衛星は進む向き（上が天頂）、ほかは高利得アンテナを地球へ向ける
        int pm = b.d.probeModel;
        V3 aim = (pm == PM_PARKER || pm == PM_JWST || pm == PM_MESSENGER ? app.B[B_SUN].pos : app.B[B_EARTH].pos) - b.pos, upHint = Y_UP;
        if (b.d.tleN > 0) {
            aim = SatellitePos(b.d, app.tDays + 1.0 / 86400) - SatellitePos(b.d, app.tDays);
            upHint = Norm(b.pos - app.B[B_EARTH].pos);
        }
        if (pm == PM_JUNO || pm == PM_HAYABUSA2 || pm == PM_LUCY || pm == PM_NEAR || pm == PM_STARDUST || pm == PM_HAYABUSA) {
            // 太陽電池が機体に固定なので、太陽へ向けたまま、アンテナを地球へ傾けられるだけ傾ける（20° まで。範囲は目安。NEAR は公表の 40° まで）
            const V3 sun = Norm(app.B[B_SUN].pos - b.pos), e = Norm(aim), side = e - sun * Dot(e, sun);
            const double ang = std::atan2(Len(side), Dot(e, sun)), lim = (pm == PM_NEAR ? 40 : 20) * PI / 180;
            if (ang > lim) aim = sun * std::cos(lim) + (Len(side) > 1e-9 ? Norm(side) : V3()) * std::sin(lim);
        }
        if (pm == PM_DART) {
            // DART: カメラ（-Z）をディディモスへ向け、翼の軸を太陽と直角にする（衝突の前の姿勢。それまでの時期は目安）
            static int didymos = -1;
            if (didymos < 0)
                for (size_t k = 0; k < app.B.size(); k++)
                    if (std::strcmp(app.B[k].d.en, "Didymos") == 0) didymos = (int)k;
            const V3 sun = app.B[B_SUN].pos - b.pos;
            if (didymos >= 0 && Len(app.B[didymos].pos - b.pos) > 1e-6) aim = app.B[didymos].pos - b.pos;
            if (Len(Cross(Norm(aim), Norm(sun))) > 1e-3) upHint = sun * DART_SUN_SIDE;
        }
        // ロゼッタ・ドーン・オシリス・レックス・サイキは翼の軸を黄道面と直角にする（地球へアンテナを、翼を軸で回して太陽へ、同時に向けられる）
        if (pm == PM_JUICE || pm == PM_EUROPA_CLIPPER) {
            // 太陽に近い間は、高利得アンテナを日よけにして太陽へ向ける（クリッパーは 2 天文単位まで。JUICE の 1.4 天文単位と、切り替えの幅は目安）
            const V3 sun = app.B[B_SUN].pos - b.pos;
            const double au = Len(sun) / AU_KM, far = pm == PM_JUICE ? 1.4 : 2.0;
            double k = std::max(0.0, std::min(1.0, (au - (far - 0.1)) / 0.1));
            k = k * k * (3 - 2 * k);
            aim = Norm(sun) * (1 - k) + Norm(aim) * k;
        }
        // 近づくほど 1 になる重み（near より近いと 1、far より遠いと 0）
        auto nearW = [](double d, double nearD, double farD) {
            const double k = std::max(0.0, std::min(1.0, (farD - d) / (farD - nearD)));
            return k * k * (3 - 2 * k);
        };
        if (pm == PM_HAYABUSA || pm == PM_STARDUST || pm == PM_NEAR) upHint = Norm(Cross(Y_UP, aim));   // イオンエンジン・長い軸を軌道の面の中へ
        if (pm == PM_NEAR) {   // エロスのそばでは、観測装置（+Y）をエロスの側へ
            static const int eros = BodyNamed(app, "Eros");
            const V3 d = eros >= 0 ? app.B[eros].pos - b.pos : V3(1e9, 0, 0);
            const double w = nearW(Len(d), 1000, 2000);
            if (w > 0 && Len(d) > 1e-6) upHint = upHint * (1 - w) + Norm(d) * w;
        }
        if (pm == PM_STARDUST) {   // 彗星のそばでは、塵の盾（+Y）を彗星に対して進む向きへ（塵が前から当たる）
            static const int comets[2] = {BodyNamed(app, "Wild 2"), BodyNamed(app, "Tempel 1")};
            const double h = 10.0 / 86400;
            for (int k : comets) {
                if (k < 0) continue;
                const double w = nearW(Len(app.B[k].pos - b.pos), 2e5, 4e5);
                if (w <= 0) continue;
                const V3 v = Norm((PosAt(app.B, (int)i, app.tDays) - PosAt(app.B, k, app.tDays)) - (PosAt(app.B, (int)i, app.tDays - h) - PosAt(app.B, k, app.tDays - h)));
                const V3 sun = Norm(app.B[B_SUN].pos - b.pos), s = sun - v * Dot(sun, v);
                if (Len(s) < 1e-6) continue;
                aim = Norm(aim) * (1 - w) + Norm(s) * w;
                upHint = upHint * (1 - w) + v * w;
            }
        }
        if (pm == PM_DEEP_IMPACT) {
            // ディープ・インパクト: 太陽電池（-Z）を太陽へ、長い軸（+Y）を地球の側へ（高利得アンテナが回れる側）。彗星のそばでは、機体に固定の
            // 望遠鏡（-X と -Y の間）を彗星へ向け、太陽電池をなるべく太陽へ向ける（切り替える距離は目安）
            static const int comets[2] = {BodyNamed(app, "Tempel 1"), BodyNamed(app, "Hartley 2")};
            const V3 sun = Norm(app.B[B_SUN].pos - b.pos), e = Norm(app.B[B_EARTH].pos - b.pos);
            aim = sun;
            upHint = Len(Cross(e, sun)) > 1e-3 ? Norm(e - sun * Dot(e, sun)) : Y_UP;
            for (int k : comets) {
                if (k < 0) continue;
                const V3 d = app.B[k].pos - b.pos;
                const double w = nearW(Len(d), 5e6, 6e6);
                if (w <= 0 || Len(d) < 1e-6) continue;
                const V3 c = Norm(d), s = sun - c * Dot(sun, c);
                if (Len(s) < 1e-6) continue;
                const V3 y = Norm(s);
                aim = sun * (1 - w) + y * w;
                upHint = upHint * (1 - w) + Norm(Cross(y, c) - c) * w;
            }
        }
        if (pm == PM_BEPICOLOMBO) {
            // ベピコロンボ: 放熱板の反対の面（+Y）を太陽へ向けたまま、イオンエンジン（+Z）を太陽に対して進む側へ（減速の向き。噴いていない間の向きは目安）。
            // みおと分かれた後は、観測装置の面（+Z）を水星へ向け、放熱板を太陽と反対の側にして回る
            const double h = 60.0 / 86400;
            const bool orbit = app.tDays >= BEPICOLOMBO_MIO_SEPARATION;
            const V3 sun = Norm(app.B[B_SUN].pos - b.pos), m = b.pos - app.B[B_MERCURY].pos;
            if (orbit && Len(m) > 1e-6) {
                const V3 m2 = PosAt(app.B, (int)i, app.tDays + h) - PosAt(app.B, B_MERCURY, app.tDays + h);
                const V3 hn = Cross(m, m2);
                aim = m;
                upHint = Len(hn) > 1e-9 ? Norm(hn) * (Dot(hn, sun) < 0 ? -1.0 : 1.0) : sun;
            } else {
                const V3 v = PosAt(app.B, (int)i, app.tDays) - PosAt(app.B, (int)i, app.tDays - h);
                const V3 s = v - sun * Dot(v, sun);
                aim = Len(s) > 1e-9 ? Norm(s) * -1.0 : Norm(Cross(Y_UP, sun));
                upHint = sun;
            }
        }
        if ((pm == PM_ROSETTA || pm == PM_DAWN || pm == PM_OSIRIS_REX || pm == PM_PSYCHE || pm == PM_JUICE || pm == PM_EUROPA_CLIPPER || pm == PM_HERA ||
             pm == PM_MOM || pm == PM_TIANWEN1 || pm == PM_AKATSUKI || pm == PM_VENUS_EXPRESS || pm == PM_MMX) && Len(Cross(Y_UP, aim)) > 1e-6) upHint = Norm(Cross(Y_UP, aim));
        if (pm == PM_HAYABUSA2 && std::fabs(app.tDays - H2C_T0) < 0.03) {   // カプセルを放す時は、カプセルの面（-Y）を突入の向きへ（前後の回り方は目安）
            const double k = 1 - PhilaeSmooth((std::fabs(app.tDays - H2C_T0) - 0.012) / 0.018);
            aim = Norm(aim) * (1 - k) + H2cOf(app.B).side * k;
            upHint = upHint * (1 - k) - H2cOf(app.B).dir * k;
        }
        if (pm == PM_ROSETTA && std::fabs(app.tDays - PHILAE_T0) < 0.03) {   // フィラエを放す時は、着陸機の面（+Z）をフィラエの離れる向きへ（前後の回り方は目安）
            const double k = 1 - PhilaeSmooth((std::fabs(app.tDays - PHILAE_T0) - 0.012) / 0.018);
            aim = Norm(aim) * (1 - k) - PhilaeOf(app.B).sep * k;
        }
        if (pm == PM_VENUS_EXPRESS) {
            // 機体の裏（+Z）を太陽に当てないよう、太陽と地球のなす角が 90° を超える間は裏返り、反対の面の小さいアンテナ HGA2 を地球へ向ける
            const V3 e = Norm(aim), sun = Norm(app.B[B_SUN].pos - b.pos), r = Cross(e, upHint);
            double f = std::max(0.0, std::min(1.0, 0.5 - Dot(e, sun) / 0.004));
            f = f * f * (3 - 2 * f) * PI;
            aim = e * std::cos(f) + Cross(r, e) * std::sin(f);
            upHint = Cross(r, e) * std::cos(f) - e * std::sin(f);
        }
        if (pm == PM_GALILEO && app.tDays < ProbeTrackStart("Galileo Probe", GALILEO_PROBE_RELEASE)) pm = PM_GALILEO_PROBE;
        if (pm == PM_DART && app.tDays < ProbeTrackStart("LICIACube", DART_LICIACUBE_RELEASE)) pm = PM_DART_LICIA;
        if (pm == PM_VIKRAM && app.tDays < ProbeTrackStart("Chandrayaan-3 Propulsion Module", CH3_SEPARATION)) pm = PM_CH3_STACK;
        bool slimNear = pm == PM_SLIM && Len(b.pos - app.B[B_MOON].pos) < 3000;
        if (pm == PM_VIKRAM || slimNear) {
            // チャンドラヤーン 3 号の着陸機と SLIM: 減速の間はエンジン（+Z）を月に対して進む向きへ、遅くなるにつれて上（-Z）を天頂へ
            // （秒速 300 m から起こし始め、秒速 60 m で真上。降下の間の実際の姿勢は公開されていないので目安）
            const double h = 1.0 / 86400;
            V3 up = Norm(b.pos - app.B[B_MOON].pos);
            V3 v = (PosAt(app.B, (int)i, app.tDays + h) - PosAt(app.B, B_MOON, app.tDays + h)) -
                   (PosAt(app.B, (int)i, app.tDays - h) - PosAt(app.B, B_MOON, app.tDays - h));
            double sp = Len(v) / (2 * h * 86400) * 1000, f = std::max(0.0, std::min(1.0, (sp - 60) / 240));
            f = f * f * (3 - 2 * f);
            aim = up * (1 - f) - (sp > 0 ? Norm(v) : V3()) * f;
            upHint = app.B[B_MOON].pole;
        }
        Quaternion qLand = {0, 0, 0, 1}, qCruise = {0, 0, 0, 1};
        double landF = 0, cruiseF = 0;
        const bool ch3Array = pm == PM_CH3_STACK || pm == PM_CH3_PM;
        if (ch3Array || pm == PM_SLIM) {
            // 太陽電池が機体に固定なので、飛んでいる間は太陽へ向ける: 推進モジュールは -X の面、SLIM は +Y の面。軸のまわりの回し方は目安。
            // SLIM は降下を始める前の 5 分で、減速の姿勢へ移る（時刻は目安）
            const V3 sun = Norm(app.B[B_SUN].pos - b.pos), fwd = Norm(Y_UP - sun * Dot(Y_UP, sun));
            qCruise = QuatFromBasis(fwd, ch3Array ? Cross(sun * -1.0, fwd) : sun);
            cruiseF = ch3Array || !slimNear ? 1 : std::max(0.0, std::min(1.0, ((SLIM_TOUCHDOWN - app.tDays) * 1440 - 21) / 5));
            cruiseF = cruiseF * cruiseF * (3 - 2 * cruiseF);
        }
        if (pm == PM_SLIM && app.tDays > SLIM_NOZZLE_LOST) pm = PM_SLIM_LOST;
        if (slimNear && app.tDays > SLIM_TOUCHDOWN) {
            // SLIM は接地の後に転び、主エンジンを上にしたほぼ鉛直の逆立ちで、太陽電池（+Y の面）を西へ向けて止まった（JAXA の発表）。
            // 東への傾き 12° は JAXA の想像図から、8 秒かけて転ぶ動きは目安
            const V3 up = Norm(b.pos - app.B[B_MOON].pos), pole = app.B[B_MOON].pole;
            const V3 north = Norm(pole - up * Dot(pole, up)), west = Cross(up, north);
            const double tilt = 12 * PI / 180;
            qLand = QuatFromBasis(west * std::sin(tilt) - up * std::cos(tilt), west * std::cos(tilt) + up * std::sin(tilt));
            landF = std::min(1.0, (app.tDays - SLIM_TOUCHDOWN) * 86400 / 8);
            landF = landF * landF * (3 - 2 * landF);
            rel = rel - up * (SLIM_NOSE_DROP * landF);
        }
        if (pm == PM_JUPITER_PROBE || pm == PM_DI_IMPACTOR) {
            // 大気圏突入機: 前面シールドを木星に対して進む向きへ。ディープ・インパクトの衝突機: 前のカメラを彗星に対して進む向きへ
            const double h = 1.0 / 86400;
            static int tempel = -1;
            if (tempel < 0)
                for (size_t k = 0; k < app.B.size(); k++)
                    if (std::strcmp(app.B[k].d.en, "Tempel 1") == 0) tempel = (int)k;
            int jup = pm == PM_DI_IMPACTOR && tempel >= 0 ? tempel : B_JUPITER;
            const double ta = std::max(app.tDays - h, g_probes[b.d.probe].segs.front().t.front());   // 軌跡の始まりより前は無い
            V3 v = (PosAt(app.B, (int)i, app.tDays + h) - PosAt(app.B, jup, app.tDays + h)) -
                   (PosAt(app.B, (int)i, ta) - PosAt(app.B, jup, ta));
            if (Len(v) > 0) aim = v;
        }
        if (pm == PM_CSS) pm = CssModel(app.tDays);
        if (pm == PM_CASSINI && app.tDays < HuygensRelease()) pm = PM_CASSINI_HUYGENS;
        if (pm == PM_BEPICOLOMBO && app.tDays >= BEPICOLOMBO_MTM_SEPARATION) pm = app.tDays < BEPICOLOMBO_MIO_SEPARATION ? PM_BEPICOLOMBO_MCS : PM_BEPICOLOMBO_MPO;
        V3 ldUp;
        if (ldModel >= 0) {
            pm = ldModel;
            LanderAim(app, (int)i, pm, app.tDays, b.pos, &ldUp, &aim, &upHint);
        }
        if (pm == PM_VENERA) {   // ベネラ 9 号の母船: 太陽電池を太陽へ。長い軸は黄道の北へ（目安）
            aim = app.B[B_SUN].pos - b.pos;
            if (app.tDays >= VeneraSepT()) pm = PM_VENERA_BUS;
        }
        Quaternion q = QuatFromBasis(Len(aim) > 1e-6 ? aim : V3(1, 0, 0), upHint);
        if (ven) q = VeneraPose(app, (int)i, venS);
        const double heliS = (app.tDays - HELI_T0) * 86400;
        if (b.d.heli) q = HeliPose(app, (int)i, heliS);
        const double lunoS = (app.tDays - LUNO_T0) * 86400;
        if (b.d.luno) q = LunoPose(app, lunoS);
        if (b.d.philae) q = PhilaePose(app, app.tDays);
        if (b.d.h2cap) {
            const double s = (app.tDays - H2C_T0) * 86400;
            pm = H2cModel(s);
            q = H2cPose(app, app.tDays);
        }
        if (cruiseF > 0) q = QuaternionSlerp(q, qCruise, (float)cruiseF);
        if (landF > 0) q = QuaternionSlerp(q, qLand, (float)landF);
        if (apModel >= 0) {
            pm = apModel;
            q = ApolloPose(app, (int)i, pm);
        }
        if (lnModel >= 0) {
            pm = lnModel;
            q = LaunchPose(app, (int)i, LAUNCHES[lnK], app.tDays);
        } else if (lnK >= 0 && lnS < LAUNCHES[lnK].sep + LAUNCH_TURN) {
            // ロケットから離れた後、2 分かけて普段の向きへ回り、その後に太陽電池パドルを開く（回り方と開く時刻は推定）
            const LaunchDef& l = LAUNCHES[lnK];
            Quaternion q0 = QuaternionMultiply(LaunchPose(app, (int)i, l, LaunchT0(l) + l.sep / 86400), LaunchPayloadRot(l));
            q = QuaternionSlerp(q0, q, (float)ApolloSmooth((lnS - l.sep) / LAUNCH_TURN));
            pm = LaunchPayload(l);
        }
        Matrix model = MatrixMultiply(MatrixMultiply(MatrixScale(0.001f, 0.001f, 0.001f), QuaternionToMatrix(q)),
                                      MatrixTranslate((float)rel.x, (float)rel.y, (float)rel.z));
        if (pm == PM_APOLLO_CM && mission >= 0) pm = ApolloCmLook(APOLLO_MISSIONS[mission], app.tDays);
        if (pm == PM_ORION_CM && mission >= 0) pm = ArtemisCmLook(APOLLO_MISSIONS[mission], app.tDays);
        if (mission >= 0 && (pm == PM_CM_SPLASH || pm == PM_ORION_SPLASH))   // 着水した司令船: 波に揺れる（着水から 4 秒かけて揺れ始める）
            FloatOnSea(app, b.pos, ApolloSmooth((app.tDays - ApolloLastShapeT(APOLLO_MISSIONS[mission])) * 86400 / 4), &q, &model);
        // 大気圏突入: まわりの光で機体を照らし、機体を描いた後に光を重ねる
        EntryShape entryS;
        EntryHeat entryQ;
        const bool entry = EntryHeatOf(app, (int)i, pm, &entryS, &entryQ);
        if (entry) {
            const float g = (float)std::min(1.0, (pm == PM_STS_ORB ? 0.12 : 0.4) * EntryGlow(entryS, entryQ));
            const Vector3 lit = {0.3f + g, 0.3f + 0.55f * g, 0.32f + 0.36f * g};
            SetShaderValue(app.shipShader, app.locFillColor, &lit, SHADER_UNIFORM_VEC3);
        }
        rlDisableBackfaceCulling();
        // 15〜17 号: 科学機器室の扉を捨てた後は、口の開いた機械船と中の機器
        const int bay = mission >= 0 && app.tDays >= ApolloSimDoorT(APOLLO_MISSIONS[mission]) ? ApolloBayModel(pm) : -1;
        // パラシュートが開く途中と、スピリットの着陸機をひもで吊り下ろす途中（10 秒。NASA の資料の目安）
        Vector4 cut = {0, 1, 1, 0};
        float lift = 0;
        if (ldModel >= 0 && !ven) {
            const LanderDef& L = LANDERS[b.d.lander];
            const double ls = (app.tDays - L.t0) * 86400;
            cut = ChuteOpening(pm, LanderChuteAge(L, pm, ls));
            if (pm == PM_MER_BRIDLE && ls < L.ev[2] + 10) {
                lift = (float)(20.22 * (1 - ApolloSmooth((ls - L.ev[2]) / 10)));
                cut = {-5, 1, 1, 1};
            }
        } else if (apModel >= 0 && mission >= 0) cut = ChuteOpening(pm, ApolloShapeAge(APOLLO_MISSIONS[mission], pm, app.tDays));
        else if (lnModel >= 0) cut = ChuteOpening(pm, VostokChuteAge(pm, lnS));
        else if (b.d.h2cap) cut = ChuteOpening(pm, (app.tDays - H2C_T0) * 86400 - H2C_CHUTE);
        // スピリット・オポチュニティのエアバッグ: ガスで 1 秒ほどでふくらむ（時間は推定）。たたんだ着陸機から外へふくらみ、その間に
        // 吊り下げた形の高さの差（1.08 m）もなめらかに移す
        const double bagS = pm == PM_MER_AIRBAG_DESC ? (app.tDays - LANDERS[b.d.lander].t0) * 86400 - LANDERS[b.d.lander].ev[3] : 9;
        if (bagS < 1.0) {
            const float k = (float)ApolloSmooth(bagS / 1.0), low = 1.08f * (1 - k);
            auto shifted = [&](float down) { return MatrixMultiply(MatrixTranslate(0, 0, down), model); };
            setCut({-5, 1, 1, 4}, 0);   // たたんだ着陸機
            GshMesh(app.probeMesh[PM_MER_BRIDLE], app.shipMat, shifted(low - 1.08f), app.probeOuter[PM_MER_BRIDLE]);
            cut = {-5, 0.30f + 0.70f * k, -2.06f, 3};
            model = shifted(low);
        }
        if (cut.w > 0) setCut(cut, lift);
        GshMesh(app.probeMesh[bay >= 0 ? bay : pm], app.shipMat, model, app.probeOuter[bay >= 0 ? bay : pm]);
        if (cut.w > 0) setCut({0, 1, 1, 0}, 0);
        if (b.d.heli) HeliRotors(app, heliS, model, locChar);
        if (b.d.luno) DrawLuno(app, lunoS, rel, model);
        if (b.d.philae) {   // 脚 3 本: 付け根のまわりに、体の横へたたんだ形から開く
            const float fold = (float)((1 - PhilaeLegs((app.tDays - PHILAE_T0) * 86400)) * 1.75);
            for (int k = 0; k < 3; k++) {
                const Matrix m = MatrixMultiply(MatrixMultiply(MatrixRotateX(-fold), MatrixTranslate(0, PH_HINGE_R, -PH_HINGE_Z)), MatrixRotateZ(2 * PI * k / 3));
                GshMesh(app.probeMesh[PM_PHILAE_LEG], app.shipMat, MatrixMultiply(m, model), app.probeOuter[PM_PHILAE_LEG]);
            }
        }
        int burnt = -1;
        double charK = CharBlend(app, pm, mission, lnK, lnS, ven, venS, &burnt);
        if (pm == PM_H2C_FRESH) burnt = PM_H2C_BURNT, charK = PhilaeSmooth(((app.tDays - H2C_T0) * 86400 - H2C_ENTRY - 54) / 28);
        if (const double k = charK; k > 0) {
            Vector2 c = {(float)k, app.probeOuter[pm]};
            SetShaderValue(app.shipShader, locChar, &c, SHADER_UNIFORM_VEC2);
            DrawMesh(app.probeMesh[burnt], app.shipMat, model);
            c = {0, 1};
            SetShaderValue(app.shipShader, locChar, &c, SHADER_UNIFORM_VEC2);
        }
        if (bay >= 0) GshMesh(app.probeMesh[ApolloSimModel(APOLLO_MISSIONS[mission], app.tDays)], app.shipMat, model, app.probeOuter[ApolloSimModel(APOLLO_MISSIONS[mission], app.tDays)]);
        if (dsUp >= 0) {   // 降下段（ローバーの上面の上）と、吊り下げている間の吊りひも
            V3 at = rel + ldUp * ((ROVER_DECK + dsUp) * 0.001);
            GshMesh(app.probeMesh[PM_DESCENT_STAGE], app.shipMat,
                     MatrixMultiply(MatrixMultiply(MatrixScale(0.001f, 0.001f, 0.001f), QuaternionToMatrix(q)), MatrixTranslate((float)at.x, (float)at.y, (float)at.z)), app.probeOuter[PM_DESCENT_STAGE]);
            V3 top = rel + ldUp * (ROVER_DECK * 0.001);
            if (dsUp > 0.01)
                GshMesh(app.probeMesh[PM_BRIDLES], app.shipMat,
                         MatrixMultiply(MatrixMultiply(MatrixScale(0.001f, 0.001f, 0.001f * ((float)dsUp + 0.22f)), QuaternionToMatrix(q)), MatrixTranslate((float)top.x, (float)top.y, (float)top.z)), app.probeOuter[PM_BRIDLES]);
        }
        rlEnableBackfaceCulling();
        if (b.d.probeModel == PM_ISS) {
            // トラスの外側はトラスを軸に、翼は長さの向きを軸に回り、受光面をいつも太陽へ向ける。ロシア側の翼は 1 軸だけ回る。
            // 膜の表と裏の色を分けるため、裏を向いた面は描かない
            const V3 f = Norm(aim), r = Norm(Cross(f, upHint)), u = Cross(r, f), sun = Norm(app.B[B_SUN].pos - b.pos);
            auto at = [&](double x, double y, double z) { return b.pos + (r * x + u * y - f * z) * 0.001; };
            auto part = [&](int m, V3 pos, V3 l, V3 n) {   // l: 部品の長さの向き（-Z）、n: 受光面の向き
                V3 pr = ViewRel(app, pos);
                GshMesh(app.probeMesh[m], app.shipMat, MatrixMultiply(MatrixMultiply(MatrixScale(0.001f, 0.001f, 0.001f), QuaternionToMatrix(QuatFromBasis(Norm(l), n))),
                                                                       MatrixTranslate((float)pr.x, (float)pr.y, (float)pr.z)), app.probeOuter[m]);
            };
            V3 l = Cross(sun, r);
            if (Len(l) < 1e-4) l = f;
            l = Norm(l);
            const V3 flat = Cross(r, l);   // トラスの外側の「上」（太陽のある側）
            part(PM_ISS_OUTER, at(0, ISS_TY, ISS_TZ), l, flat);
            // iROSA が付いた日（UTC、J2000 からの日数）: 2021-06-20・25（4B・2B）、2022-12-03（3A）・22（4A）、2023-06-09（1A）・15（1B）、
            // 2026-10-29（2A）、11-05（3B）。同じ所の 2 枚のどちら側かは目安
            static const struct { double x; int side; double t; } W[] = {
                {-ISS_WING_OUT, 1, 7841.0}, {-ISS_WING_OUT, -1, 7846.0}, {ISS_WING_IN, 1, 8372.0}, {-ISS_WING_IN, 1, 8391.0},
                {ISS_WING_IN, -1, 8560.0}, {ISS_WING_OUT, 1, 8566.0}, {-ISS_WING_IN, -1, 9798.0}, {ISS_WING_OUT, -1, 9805.0}};
            for (double x : {-ISS_WING_OUT, -ISS_WING_IN, ISS_WING_IN, ISS_WING_OUT}) part(PM_ISS_WING, at(x, ISS_TY, ISS_TZ), l, sun);
            for (const auto& w : W)
                if (app.tDays >= w.t) part(PM_ISS_IROSA, at(w.x, ISS_TY, ISS_TZ), l * -w.side, sun);
            V3 n = sun - r * Dot(sun, r);
            n = Len(n) > 1e-4 ? Norm(n) : u;
            part(PM_ISS_RSWING, at(0, ISS_MY, ISS_ZV_WING), r, n);
            part(PM_ISS_RSWING, at(0, ISS_NK_Y, ISS_NK_Z - 1.0), r, n);
        }
        if (pm == PM_ROSETTA) {
            const V3 f = Norm(aim), r = Norm(Cross(f, upHint)), sun = Norm(app.B[B_SUN].pos - b.pos);
            V3 n = sun - r * Dot(sun, r);
            n = Len(n) > 1e-4 ? Norm(n) : f;
            meshAt(PM_ROSETTA_WING, b.pos + Cross(r, f) * (0.42 * 0.001), QuatFromBasis(Cross(n, r), n), {1, 1, 1}, 0);
            if (app.tDays < PHILAE_RELEASE) meshAt(PM_PHILAE, b.pos, q, {1, 1, 1}, 0);
        }
        if (pm == PM_DAWN || pm == PM_OSIRIS_REX || pm == PM_PSYCHE || pm == PM_DART || pm == PM_DART_LICIA) {
            const V3 f = Norm(aim), r = Norm(Cross(f, upHint)), sun = Norm(app.B[B_SUN].pos - b.pos);
            V3 n = sun - r * Dot(sun, r);
            n = Len(n) > 1e-4 ? Norm(n) : f;
            const V3 u = Cross(r, f);
            if (pm == PM_DAWN) meshAt(PM_DAWN_WING, b.pos, QuatFromBasis(Cross(n, r), n), {1, 1, 1}, 0);
            else if (pm == PM_PSYCHE) meshAt(PM_PSYCHE_WING, b.pos, QuatFromBasis(Cross(n, r), n), {1, 1, 1}, 0);
            else if (pm == PM_OSIRIS_REX) meshAt(PM_OSIRIS_REX_WING, b.pos + (u * 0.55 - f * 0.10) * 0.001, QuatFromBasis(Cross(n, r), n), {1, 1, 1}, 0);
            else   // DART の翼は本体の対角の角に付くので、1 枚ずつ描く
                for (int e = -1; e <= 1; e += 2) meshAt(PM_DART_WING, b.pos + (r * 0.72 + u * DART_WING_Y) * (0.001 * e), QuatFromBasis(Cross(n, r * e), n), {1, 1, 1}, 0);
        }
        if (pm == PM_MOM || pm == PM_TIANWEN1 || pm == PM_AKATSUKI || pm == PM_VENUS_EXPRESS || pm == PM_MMX) {   // 太陽電池は軸で回って太陽を追う
            const V3 f = Norm(aim), r = Norm(Cross(f, upHint)), u = Cross(r, f), sun = Norm(app.B[B_SUN].pos - b.pos);
            V3 n = sun - r * Dot(sun, r);
            n = Len(n) > 1e-4 ? Norm(n) : f;
            const V3 at = pm == PM_MMX ? u * (double)MMX_WING_Y - f * (double)MMX_WING_Z : V3();
            meshAt(pm == PM_MOM ? PM_MOM_WING : pm == PM_TIANWEN1 ? PM_TIANWEN1_WING : pm == PM_AKATSUKI ? PM_AKATSUKI_WING : pm == PM_VENUS_EXPRESS ? PM_VENUS_EXPRESS_WING : PM_MMX_WING,
                   b.pos + at * 0.001, QuatFromBasis(Cross(n, r), n), {1, 1, 1}, 0);
        }
        if (pm == PM_JUICE || pm == PM_EUROPA_CLIPPER || pm == PM_HERA) {
            const V3 f = Norm(aim), r = Norm(Cross(f, upHint)), u = Cross(r, f), sun = Norm(app.B[B_SUN].pos - b.pos);
            V3 n = sun - r * Dot(sun, r);
            n = Len(n) > 1e-4 ? Norm(n) : f;
            meshAt(pm == PM_JUICE ? PM_JUICE_WING : pm == PM_HERA ? PM_HERA_WING : PM_EUROPA_CLIPPER_WING, b.pos, QuatFromBasis(Cross(n, r), n), {1, 1, 1}, 0);
            if (pm == PM_JUICE) {   // 中利得アンテナは、いつも地球へ向ける
                const V3 at = b.pos + (r * JUICE_MGA_AT.x + u * JUICE_MGA_AT.y - f * JUICE_MGA_AT.z) * 0.001;
                meshAt(PM_JUICE_MGA, at, QuatFromBasis(Norm(app.B[B_EARTH].pos - at), u), {1, 1, 1}, 0);
            }
        }
        if (pm == PM_BEPICOLOMBO || pm == PM_BEPICOLOMBO_MCS || pm == PM_BEPICOLOMBO_MPO) {
            const V3 f = Norm(aim), r = Norm(Cross(f, upHint)), u = Cross(r, f), sun = Norm(app.B[B_SUN].pos - b.pos);
            auto at = [&](Vector3 p) { return b.pos + (r * p.x + u * p.y - f * p.z) * 0.001; };
            // 太陽電池は軸で回って太陽を追い、太陽に近づくほど傾けて熱を逃がす（0.7 天文単位の外は正面、0.3 天文単位で 65°。角度は目安）
            const double au = Len(app.B[B_SUN].pos - b.pos) / AU_KM, t = 65 * PI / 180 * std::max(0.0, std::min(1.0, (0.7 - au) / 0.4));
            auto track = [&](V3 ax) {
                V3 n = sun - ax * Dot(sun, ax);
                n = Len(n) > 1e-4 ? Norm(n) : Norm(Cross(ax, r));
                return n;
            };
            if (pm == PM_BEPICOLOMBO) {
                const V3 n0 = track(r), n = n0 * std::cos(t) + Cross(r, n0) * std::sin(t);
                meshAt(PM_BEPI_MTM_WING, at({0, 0, BEPI_MTM_Z}), QuatFromBasis(Cross(n, r), n), {1, 1, 1}, 0);
            }
            const V3 ax = Norm(r * BEPI_WING_AX.x + u * BEPI_WING_AX.y - f * BEPI_WING_AX.z), n0 = track(ax);
            // MPO の翼は軸が太陽の側へ傾いていて斜めに受けるので、その分を引いてから傾ける
            const double off = std::acos(std::max(-1.0, std::min(1.0, Dot(n0, sun)))), t2 = std::max(0.0, t - off);
            meshAt(PM_BEPI_MPO_WING, at(BEPI_WING_AT), QuatFromBasis(ax, n0 * std::cos(t2) + Cross(ax, n0) * std::sin(t2)), {1, 1, 1}, 0);
            meshAt(PM_BEPI_HGA, at(BEPI_HGA_AT), QuatFromBasis(Norm(app.B[B_EARTH].pos - b.pos), u), {1, 1, 1}, 0);
        }
        if (pm == PM_MESSENGER) {
            // 太陽電池は、太陽に近づくほど傾けて熱を逃がす（0.7 天文単位の外は正面、0.3 天文単位で 65°。角度は目安）
            const V3 f = Norm(aim), r = Norm(Cross(f, upHint)), u = Cross(r, f);
            const double au = Len(app.B[B_SUN].pos - b.pos) / AU_KM, k = std::max(0.0, std::min(1.0, (0.7 - au) / 0.4)), t = 65 * PI / 180 * k;
            meshAt(PM_MESSENGER_WING, b.pos, QuatFromBasis(f * std::cos(t) + u * std::sin(t), u * std::cos(t) - f * std::sin(t)), {1, 1, 1}, 0);
        }
        if (pm == PM_GALILEO || pm == PM_GALILEO_PROBE) meshAt(app.tDays < GALILEO_HGA_DEPLOY ? PM_GALILEO_HGA_STOWED : PM_GALILEO_HGA_STUCK, b.pos, q, {1, 1, 1}, 0);
        if (pm == PM_OSIRIS_REX && app.tDays < OSIRIS_REX_CAPSULE_RELEASE) meshAt(PM_OSIRIS_REX_CAPSULE, b.pos, q, {1, 1, 1}, 0);
        if (pm == PM_HAYABUSA && app.tDays < HAYABUSA_CAPSULE_RELEASE) meshAt(PM_HAYABUSA_CAPSULE, b.pos, q, {1, 1, 1}, 0);
        if (pm == PM_STARDUST && app.tDays < STARDUST_CAPSULE_RELEASE) meshAt(StardustCollecting(app.tDays) ? PM_STARDUST_OPEN : PM_STARDUST_CAPSULE, b.pos, q, {1, 1, 1}, 0);
        if (pm == PM_DEEP_IMPACT) {
            const V3 f = Norm(aim), r = Norm(Cross(f, upHint)), u = Cross(r, f);
            meshAt(PM_DEEP_IMPACT_HGA, b.pos + u * (DI_HGA_Y * 0.001), QuatFromBasis(Norm(app.B[B_EARTH].pos - b.pos), r), {1, 1, 1}, 0);
            if (app.tDays < ProbeTrackStart("Deep Impact Impactor", DEEP_IMPACT_RELEASE)) meshAt(PM_DI_IMPACTOR, b.pos + u * (DI_IMPACTOR_Y * 0.001), QuatFromBasis(u * -1.0, f), {1, 1, 1}, 0);
        }
        if (pm == PM_HAYABUSA2 && app.tDays < HAYABUSA2_CAPSULE_RELEASE) meshAt(PM_HAYABUSA2_CAPSULE, b.pos, q, {1, 1, 1}, 0);
        if (pm == PM_PARKER) {
            // 太陽電池は、太陽に近づくほどシールドの陰へ畳む（0.25 天文単位より内側で深く畳む。角度は目安）
            const V3 f = Norm(aim), r = Norm(Cross(f, upHint)), u = Cross(r, f);
            const double au = Len(aim) / 149597870.7, k = std::max(0.0, std::min(1.0, (0.7 - au) / 0.6)), a = (10 + 62 * k * k * (3 - 2 * k)) * PI / 180;
            for (int s = -1; s <= 1; s += 2) {
                const V3 o = r * (double)s, x = o * std::cos(a) - f * std::sin(a), n = f * std::cos(a) + o * std::sin(a);   // x: 板の伸びる向き、n: 受光面
                meshAt(PM_PARKER_WING, b.pos + (o * (double)PSP_HINGE_X - f * (double)PSP_HINGE_Z) * 0.001, QuatFromBasis(n, u * (double)s), {1, 1, 1}, 0);
            }
        }
        if (b.d.probeModel == PM_HUBBLE) {   // 太陽電池は筒と直角の軸だけで回る（実際は望遠鏡も筒のまわりに回って真正面にする）
            const V3 f = Norm(aim), r = Norm(Cross(f, upHint)), sun = Norm(app.B[B_SUN].pos - b.pos);
            V3 n = sun - r * Dot(sun, r);
            n = Len(n) > 1e-4 ? Norm(n) : Cross(r, f);
            meshAt(PM_HUBBLE_WING, b.pos - f * (HST_WING_Z * 0.001), QuatFromBasis(Cross(n, r), n), {1, 1, 1}, 0);
        }
        if (b.d.probeModel == PM_CSS) {
            // 天宮の太陽電池は太陽を追って回る。天和は翼の長さの向き（左右）を軸に、問天・夢天はモジュールの長さの向きを軸に回ったうえで、
            // 翼の長さの向きを軸にも回る（2 軸なので、いつも真正面から光を受ける）
            const V3 f = Norm(aim), r = Norm(Cross(f, upHint)), sun = Norm(app.B[B_SUN].pos - b.pos);
            auto wing = [&](int wpm, V3 at, V3 axis, bool lab) {
                V3 l = lab ? Cross(axis, sun) : axis;
                if (Len(l) < 1e-4) l = Cross(axis, Norm(b.pos - app.B[B_EARTH].pos));
                meshAt(wpm, b.pos + at * 0.001, QuatFromBasis(Norm(l), sun), {1, 1, 1}, 0);
            };
            wing(PM_CSS_WING_CORE, f * -CSS_CORE_WING, r, false);
            const V3 ahead = f * (-CSS_HUB + CSS_LAB_WING), abreast = f * -CSS_HUB;
            if (pm == PM_CSS_W_FWD || pm == PM_CSS_M_FWD) wing(PM_CSS_WING_LAB, ahead, f, true);
            if (pm == PM_CSS || pm == PM_CSS_W || pm == PM_CSS_M_FWD) wing(PM_CSS_WING_LAB, abreast + r * CSS_LAB_WING, r, true);
            if (pm == PM_CSS) wing(PM_CSS_WING_LAB, abreast - r * CSS_LAB_WING, r, true);
        }
        if (lnModel >= 0 && LaunchPayloadSeen(LAUNCHES[lnK], lnS))   // フェアリングを捨てた後は中の探査機が見える
            meshAt(LaunchPayload(LAUNCHES[lnK]), b.pos, QuaternionMultiply(q, LaunchPayloadRot(LAUNCHES[lnK])), {1, 1, 1}, 0);
        if (near)
            for (const ApolloPiece& p : *near) meshAt(p.pm, p.pos, p.q, p.scale, p.scaleRot, p.cut);
        if (!padF && pm != PM_CM_SPLASH && pm != PM_ORION_SPLASH) GshEnd(app, passN, passF);
        g_gsh.rec = false;
        if (pm == PM_MER_AIRBAG_DESC || pm == PM_AIRBAG) {   // 背面カバーのロケット（ひもを切った後は、離れていくカバーと一緒に）
            const double s = (app.tDays - LANDERS[b.d.lander].t0) * 86400, lit = 1 - SunCover(app, b.pos);
            if (pm == PM_MER_AIRBAG_DESC) DrawMerRockets(rel, q, s, JetRate(app), 21.82f, lit);
            else if (near)
                for (const ApolloPiece& p : *near)
                    if (p.pm == PM_MER_SHELL_CHUTE) DrawMerRockets(ViewRel(app, p.pos), p.q, s, JetRate(app), 0.52f, lit);
        }
        if (apModel >= 0) DrawApolloPlume(app, (int)i, pm, q, rel);
        if (lnModel >= 0) DrawLaunchPlume(app, (int)i, LAUNCHES[lnK], q, rel);
        if (b.d.luno) DrawLunoJets(app, lunoS, rel);
        if (entry && lnK >= 0) {   // 球形のカプセル: 光は機体の向きと関係なく、進む向きの前に付く
            V3 r, v;
            LaunchState(app, (int)i, app.tDays, &r, &v);
            v = v - Cross(app.B[B_EARTH].pole * (2 * PI / (app.B[B_EARTH].d.rotPeriod * 86400)), r);
            if (pm == PM_STS_ORB) DrawOrbiterGlow(EntryGlow(entryS, entryQ), rel, q, Norm(v));
            else DrawReentry(app, entryS, entryQ, rel, QuatFromBasis(Norm(v) * -1.0, Norm(r)));
        } else if (entry) DrawReentry(app, entryS, entryQ, rel, q);
    }
    if (pads.shared) DrawPadFire(app, pads);
    rlDrawRenderBatchActive();
}
