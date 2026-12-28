// 惑星の環を近くから見た時の描き方と、土星の環の氷の粒。main.cpp の一部で、render3d.h が読み込む（単体ではコンパイルしない）
//
// 粒の大きさの範囲とべき指数、層の厚さ（約 10 m）は観測の値（arXiv:2311.17344 の表 2 など）。粒の位置・形と、自己重力ウェイク
// （約 60 m 間隔の濃淡）の並びは推定。粒は自機と一緒に環を回っているものとして描く。
// 画素より細かい粒と遠くは、平らな環（PLANET_FS の kind 4）と同じ濃さの霧で描く。近い面（nearKm）で切れる手前の環も
// ここで描く（天王星・海王星の環は霧だけ）
static struct { Shader fs{}; int l[15]{}; bool loaded = false; } g_ri;
static const int RI_N = 8;
static void LoadRingIce() {
    g_ri.loaded = true;
    g_ri.fs = LoadShaderFromMemory(GlslForPlatform(SKY_VS).c_str(), GlslForPlatform(RINGICE_FS).c_str());
    static const char* F[] = {"axX", "axY", "axZ", "camP", "sunL", "fwd", "ringInfo", "c1", "c2", "cellBase", "cellFrac", "share", "wake", "wakeBase", "opt"};
    for (int k = 0; k < 15; k++) g_ri.l[k] = GetShaderLocation(g_ri.fs, F[k]);
}
static void UnloadRingIce() {
    if (g_ri.loaded) UnloadShader(g_ri.fs);
    g_ri = {};
}
static void DrawRingIce(App& app, const Body& b, const RingSet& rs, Texture2D tex, V3 rel, double nearKm, V3 Lobj) {
    const Cam& c = app.cam;
    V3 P(-Dot(rel, b.ex), -Dot(rel, b.pole), -Dot(rel, b.ez));   // 環の座標でのカメラ km
    double R = std::sqrt(P.x * P.x + P.z * P.z);
    if (Len(P) > rs.outer) return;
    if (!g_ri.loaded || rs.gain > 1000) return;   // 木星の環は遠くから見えるよう極端に強調してあり、実際には近くでは見えない
    bool ice = rs.body == B_SATURN;
    // 粒の大きさ（半径 m）とべき指数: C 環・B 環・カッシーニの間隙・A 環（エンケの間隙の内と外）
    double q, lo, hi;
    if (R < 91980) q = 3.16, lo = 0.0042, hi = 11;
    else if (R < 117500) q = 2.8, lo = 0.005, hi = 7;
    else if (R < 122100) q = 2.85, lo = 0.0041, hi = 8.9;
    else if (R < 133410) q = 2.9, lo = 0.025, hi = 7.5;
    else q = 3.05, lo = 0.004, hi = 7.5;
    static const int NY[RI_N] = {1, 1, 2, 3, 4, 6, 10, 16};
    int base[RI_N * 3];
    float frac[RI_N * 3], share[RI_N];
    double all = std::pow(hi, 3 - q) - std::pow(lo, 3 - q);
    for (int k = 0; k < RI_N; k++) {
        double s = k == 0 ? 24.0 : 10.0 / NY[k], top = k == 0 ? hi : 8.0 / (1 << k), bot = 4.0 / (1 << k);
        share[k] = (float)((std::pow(top, 3 - q) - std::pow(bot, 3 - q)) / all);
        double g[3] = {P.x * 1000 / s, P.y * 1000 / s + NY[k] * 0.5, P.z * 1000 / s};
        for (int j = 0; j < 3; j++) {
            double f = std::floor(std::max(-2e9, std::min(2e9, g[j])));
            base[k * 3 + j] = (int)f, frac[k * 3 + j] = (float)(g[j] - f);
        }
    }
    // ウェイク: 公転の向きから約 21° 傾いた筋（内側の端が先に進む向き）。A 環と B 環だけ
    double az = std::floor(std::atan2(P.z, P.x) / DEG + 0.5) * DEG, tilt = 69 * DEG;
    V3 er(std::cos(az), 0, std::sin(az)), et(std::sin(az), 0, -std::cos(az));
    V3 al = er * std::cos(tilt) - et * std::sin(tilt), ac = er * std::sin(tilt) + et * std::cos(tilt);
    bool wk = ice && ((R > 100000 && R < 117500) || (R > 122100 && R < 136800));
    double u = Dot(P, ac) * 1000 / 55, v = Dot(P, al) * 1000 / 260;
    float wake[4] = {(float)ac.x, (float)ac.z, wk ? 1.0f : 0.0f, 0}, wb[4] = {(float)std::floor(u), (float)std::floor(v), (float)(u - std::floor(u)), (float)(v - std::floor(v))};
    Vector3 X = ToF(b.ex), Y = ToF(b.pole), Z = ToF(b.ez), L = ToF(Lobj), fw = ToF(c.fwd), c1 = {rs.c1.r, rs.c1.g, rs.c1.b}, c2 = {rs.c2.r, rs.c2.g, rs.c2.b};
    float cp[4] = {(float)P.x, (float)(P.y * 1000), (float)P.z, (float)(1.0 / c.focal)};
    float info[4] = {(float)rs.inner, (float)(rs.outer - rs.inner), (float)nearKm, (float)b.d.radius};
    float opt[4] = {rs.thin ? 1.0f : 0.0f, RingArc(app, rs), ice && std::fabs(P.y) < 8 ? 1.0f : 0.0f, 0};   // 8 km より離れると、一番大きい粒も画素より細かい
    SetPassProjection(c, 1.0, 1e6);
    rlDisableDepthTest();
    rlDisableBackfaceCulling();
    const Shader& s = g_ri.fs;
    BeginShaderMode(s);
    SetShaderValue(s, g_ri.l[0], &X, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, g_ri.l[1], &Y, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, g_ri.l[2], &Z, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, g_ri.l[3], cp, SHADER_UNIFORM_VEC4);
    SetShaderValue(s, g_ri.l[4], &L, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, g_ri.l[5], &fw, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, g_ri.l[6], info, SHADER_UNIFORM_VEC4);
    SetShaderValue(s, g_ri.l[7], &c1, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, g_ri.l[8], &c2, SHADER_UNIFORM_VEC3);
    SetShaderValueV(s, g_ri.l[9], base, SHADER_UNIFORM_IVEC3, RI_N);
    SetShaderValueV(s, g_ri.l[10], frac, SHADER_UNIFORM_VEC3, RI_N);
    SetShaderValueV(s, g_ri.l[11], share, SHADER_UNIFORM_FLOAT, RI_N);
    SetShaderValue(s, g_ri.l[12], wake, SHADER_UNIFORM_VEC4);
    SetShaderValue(s, g_ri.l[13], wb, SHADER_UNIFORM_VEC4);
    SetShaderValue(s, g_ri.l[14], opt, SHADER_UNIFORM_VEC4);
    rlSetTexture(tex.id);
    DrawSkySphere();
    rlSetTexture(0);
    EndShaderMode();
    rlDrawRenderBatchActive();
    rlEnableDepthTest();
    rlEnableBackfaceCulling();
}
