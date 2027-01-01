// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 木星の夜側の雷。main.cpp の一部で、lightning.h の後に render3d.h が読み込む（単体ではコンパイルしない）
//
// 観測に基づくもの（探査機ジュノーとガリレオ）: 回数は 1 km² あたり年に約 0.004 回で、木星全体では毎秒 8 回ほど（地球の雷は毎秒 34〜58 回）。
// 赤道の近くには少なく、極の近くまで起きる。明るい帯より暗い縞に多い。光は深い雲の中から広がり、半径 30〜40 km 以上に見える。
// 推定: 一つひとつの雷雨の場所と時刻、緯度ごとの割合、続く時間（3 日）。番号と時刻から決まる乱数で決める（地球の雷と同じ考え方）

static const int JLIGHT_STORMS = 260;
static const double JLIGHT_LIFE = 3 * 86400.0, JLIGHT_RATE = 8.0;
struct JupiterStorm {
    long long epoch = -1;
    V3 u;              // 木星と一緒に回る座標（x: 経度 0°、y: 北、z: 西経 90°）
    float rate = 0;
};
static JupiterStorm g_jstorm[JLIGHT_STORMS];

// 緯度ごとの多さ（最大 1。推定）
static double JupiterStormWeight(double lat) {
    const double a = std::fabs(lat);
    const bool belt = (lat > 7 && lat < 18) || (lat < -7 && lat > -20) || (lat > 24 && lat < 31) || (lat < -27 && lat > -34) || a > 40;
    return ApolloSmooth((a - 4) / 8) * (0.30 + 0.70 * ApolloSmooth((a - 20) / 30)) * (belt ? 1 : 0.25);
}

// 木星を描いた直後に、同じ投影で光を足す（s は 1 km の長さ）
static void DrawJupiterLightning(App& app, double s) {
    static double last = 1e300;
    const Cam& c = app.cam;
    const Body& b = app.B[B_JUPITER];
    const double now = app.tDays * 86400;
    double span = std::fabs(now - last);
    last = now;
    if (span > 600) span = 0;   // 別の日時へ飛んだ直後
    if (span > 60 || !b.active || GetRelativity(app).on) return;
    const V3 rel = CamRel(c, b.pos);
    const double dist = Len(rel), R = b.d.radius, px = std::max(0.0, dist - R) / c.focal;   // 1 画素の大きさ km
    const double vis = std::min(1.0, std::max(0.0, (240 - px) / 80)) * std::min(1.0, std::max(0.0, (dist - R - 150) / 250));
    if (vis <= 0 || !LoadLightning()) return;
    V3 X, Z;
    BodyFixedAxes(b, &X, &Z);
    const V3 sun = Norm(app.B[B_SUN].pos - b.pos), eye = rel * (-1 / dist);
    const double kf = 1 / (1 - b.d.flattening), cosH = std::cos(std::min(PI, std::acos(std::min(1.0, R / dist)) + 0.06));
    struct Quad { V3 p, e, n; double r, a; };
    static std::vector<Quad> q;
    q.clear();
    for (int i = 0; i < JLIGHT_STORMS; i++) {
        const long long sid = 5000000 + i;
        const double ph = now / JLIGHT_LIFE + (i + 0.5) / JLIGHT_STORMS;
        const long long e = (long long)std::floor(ph);
        JupiterStorm& st = g_jstorm[i];
        if (st.epoch != e) {
            st.epoch = e;
            double y = 0;
            for (int k = 0; k < 60; k++) {
                y = 2 * LightningRand(sid, e, 10 + k * 2) - 1;
                if (LightningRand(sid, e, 11 + k * 2) < JupiterStormWeight(std::asin(y) / DEG)) break;
            }
            const double lon = 2 * PI * LightningRand(sid, e, 1), r = std::sqrt(1 - y * y);
            st.u = V3(r * std::cos(lon), y, -r * std::sin(lon));
            st.rate = (float)std::min(0.9, JLIGHT_RATE / JLIGHT_STORMS * -std::log(1 - LightningRand(sid, e, 2) * 0.9997));
        }
        const V3 u = X * st.u.x + b.pole * (st.u.y / kf) + Z * st.u.z;
        if (Dot(u, eye) < cosH) continue;
        const double night = 1 - ApolloSmooth((Dot(Norm(u), sun) + 0.14) / 0.14);
        if (night <= 0) continue;
        const double life = std::sin(PI * (ph - e)), p = st.rate * 2 * life * life;
        const V3 un = Norm(X * st.u.x + b.pole * (st.u.y * kf) + Z * st.u.z), ea = Norm(Cross(b.pole, un)), no = Cross(un, ea);   // 扁平な面に垂直な向き
        const long long b1 = (long long)std::floor(now), b0 = (long long)std::floor(now - span - 1.6), id = sid * 100000 + 7;
        for (long long t = b0; t <= b1; t++) {
            if (LightningRand(id, t, 0) >= p) continue;
            const double t0 = t + LightningRand(id, t, 1), size = -std::log(1 - 0.98 * LightningRand(id, t, 2));
            const int n = 1 + (int)(size * 1.6 + LightningRand(id, t, 3) * 1.5);
            const double dur = 0.15 + 0.25 * size, r0 = 42 + 14 * size, tau = 0.045;   // 半値の半径 35〜80 km ほど
            double light = 0;
            for (int k = 0; k < n; k++) {
                const double x1 = now - (t0 + (k ? dur * LightningRand(id, t, 10 + k * 4) : 0)), x0 = x1 - span;
                if (x1 < 0 || x0 > 8 * tau) continue;
                light += (span < 1e-6 ? std::exp(-x1 / tau) : tau / span * (std::exp(-std::max(0.0, x0) / tau) - std::exp(-x1 / tau))) * (k ? 0.35 + 0.65 * LightningRand(id, t, 11 + k * 4) : 0.8);
            }
            light *= vis * night * (0.7 + 0.3 * size);
            if (light < 0.004) continue;
            // 場所は雷雨の中で少しずつ違う（雷雨の広がり 約 1000 km は推定）
            const double oa = 2 * PI * LightningRand(id, t, 5), od = 900 * std::sqrt(LightningRand(id, t, 6));
            const V3 pos = rel + u * (R + 20) + ea * (od * std::cos(oa)) + no * (od * std::sin(oa)) - un * (od * od / (2 * R));
            const double r = std::max(r0, px * 0.9), hz = std::max(0.05, Dot(un, Norm(pos * -1)));
            q.push_back({pos * s, ea, no, r * s, light * (r0 * r0) / (r * r) * std::exp(-0.2 * (1 / hz - 1))});
        }
    }
    if (q.empty()) return;
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    rlDisableDepthMask();
    BeginBlendMode(BLEND_ADD_COLORS);
    BeginShaderMode(g_li.sh);
    const Vector3 ce = ToF(rel * s), ax = ToF(X), ay = ToF(b.pole * kf), az = ToF(Z);
    SetShaderValue(g_li.sh, g_li.l[0], &ce, SHADER_UNIFORM_VEC3);
    SetShaderValue(g_li.sh, g_li.l[1], &ax, SHADER_UNIFORM_VEC3);
    SetShaderValue(g_li.sh, g_li.l[2], &ay, SHADER_UNIFORM_VEC3);
    SetShaderValue(g_li.sh, g_li.l[3], &az, SHADER_UNIFORM_VEC3);
    rlBegin(RL_QUADS);   // 雲の分布の代わりに白 1 色（どこも同じ通り方）
    for (const Quad& f : q) {
        rlColor4f((float)std::min(1.0, f.a / 4), 0, 0, 1);
        static const int CX[] = {-1, 1, 1, -1}, CY[] = {-1, -1, 1, 1};
        for (int k = 0; k < 4; k++) {
            const V3 v = f.p + (f.e * CX[k] + f.n * CY[k]) * (f.r * 3);
            rlTexCoord2f(CX[k] * 3.0f, CY[k] * 3.0f);
            rlVertex3f((float)v.x, (float)v.y, (float)v.z);
        }
    }
    rlEnd();
    EndShaderMode();
    EndBlendMode();
    rlEnableDepthMask();
    rlEnableBackfaceCulling();
}
