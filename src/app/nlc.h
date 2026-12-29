// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 夜光雲（極中間圏雲）。夏の極に近い空の高さ 83 km にできる氷の雲で、地上が夜でも日が当たって青白く光る。
// main.cpp の一部で、aurora.h の後に render3d.h が読み込む（単体ではコンパイルしない）
//
// - 出る割合（季節と緯度）と平均の明るさ: 人工衛星 AIM の CIPS の観測（NASA、2008〜2016 年の 16 季節の平均。明るさ 5e-6 /sr 以上の雲）
// - 高さ 83 km、厚さ 約 1.6 km（ライダーの観測）。観測の明るさは紫外線 265 nm のものなので、可視光には粒の小さい氷の散らし方
//   （波長の 4 乗に反比例）で直す
// 推定: その日の雲の場所と形（夏ごとの違いも無い）、動く速さ（西へ秒速 40 m ほど）、波の筋の幅と濃さ、画面での明るさ

// 出る割合 %。行: 緯度 47.5〜87.5° を 5° ごと、列: 夏至・冬至からの日数 −45〜75 日を 10 日ごと
static const float NLC_FREQ[2][9][13] = {
    {{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
     {0, 0, 0, 0, 0, 0.1, 0, 0.1, 0, 0, 0, 0, 0},
     {0, 0, 0, 0.1, 0.3, 0.4, 0.5, 0.3, 0.2, 0, 0, 0, 0},
     {0, 0, 0, 0.6, 3.1, 4.1, 5.2, 3, 2, 0.8, 0.2, 0, 0},
     {0, 0, 0.2, 2.6, 9.5, 13.6, 18.8, 15.2, 11.9, 4.7, 0.8, 0, 0},
     {0, 0, 0.9, 7.2, 21.2, 32.9, 41.5, 35.3, 29.9, 14.6, 4.1, 0.1, 0},
     {0, 0, 2.5, 18.2, 39.3, 56.8, 65.7, 60.6, 54, 31.4, 10.6, 0.5, 0},
     {0, 0.1, 4.3, 28, 53.8, 72.3, 77.5, 74.3, 67.7, 44.5, 17, 1.3, 0},
     {0, 0.2, 4.7, 33.1, 59.7, 77, 81.3, 78.3, 73.5, 52, 20.5, 2, 0}},
    {{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
     {0, 0, 0, 0, 0, 0, 0, 0, 0.1, 0, 0, 0, 0},
     {0, 0, 0, 0, 0.1, 0.2, 0.3, 0.2, 0.2, 0, 0, 0, 0},
     {0, 0, 0.4, 0.9, 1.1, 1.8, 2.5, 2, 0.6, 0.1, 0.1, 0, 0},
     {0, 0.1, 1.4, 3.2, 4.3, 6.4, 8.4, 7.4, 4.3, 2.1, 0.3, 0, 0},
     {0, 0.7, 4.5, 9.7, 13.1, 18.6, 23.2, 20.3, 13.4, 8, 1.4, 0, 0},
     {0, 1.4, 8.1, 17.5, 25.5, 36, 43.9, 40.7, 31.2, 21.8, 4.5, 0, 0},
     {0, 2, 10.5, 22.6, 33.7, 47.5, 57.4, 55.1, 45.6, 32.3, 9.2, 0.1, 0},
     {0, 1.8, 10, 21.4, 32.8, 49.2, 63.2, 64.5, 57.1, 36.2, 16.5, 0.1, 0}}};
static const float NLC_ALBEDO[9] = {6, 6.5, 7.1, 7.3, 7.9, 9.2, 11.3, 13.3, 15.6};   // 雲の平均の明るさ 1e-6 /sr（265 nm）

static void LoadNlc(App& app) {
    app.nlcShader = LoadShaderFromMemory(GlslForPlatform(SKY_VS).c_str(), GlslForPlatform(NLC_FS).c_str());
    static const char* N[] = {"camP", "pole", "sunP", "level", "airUp", "airExt", "axX", "axY", "clim", "drift", "skyL"};
    for (int k = 0; k < 11; k++) app.locNlc[k] = GetShaderLocation(app.nlcShader, N[k]);
}

// 大気光と同じく、層より上からは地球を描いた直後、下からは星の後に描く
static void DrawNlc(App& app, bool afterEarth) {
    const Cam& c = app.cam;
    const Body& b = app.B[B_EARTH];
    if (!app.nlcShader.id || !b.active || GetRelativity(app).on) return;
    V3 rel = CamRel(c, b.pos) * -1;
    double r = Len(rel), R = b.d.radius, alt = r - SurfaceRadius(b, Norm(rel));
    if ((alt > AIRGLOW_SWITCH_KM) != afterEarth) return;
    double px = std::max(0.0, r - R) / c.focal;
    if (px > 25) return;
    if (Dot(rel * (-1 / r), c.fwd) < 0 && r > R * 3) return;
    V3 sun = Norm(app.B[B_SUN].pos - b.pos);
    // 季節: 太陽の黄経から、夏至・冬至からの日数
    V3 n(0, 1, 0), eq = Norm(Cross(b.pole, n));
    double lon = std::atan2(Dot(sun, Cross(n, eq)), Dot(sun, eq)) / DEG;   // 春分 0・夏至 90
    float clim[18];
    double top = 0;
    int hemi = 0;
    for (int h = 0; h < 2; h++) {
        double dfs = std::remainder(lon - (h ? 270 : 90), 360.0) * 365.25 / 360, x = (dfs + 45) / 10;
        if (x <= 0 || x >= 12) continue;
        int j = (int)x;
        float f = (float)(x - j);
        hemi = h ? -1 : 1;
        for (int i = 0; i < 9; i++) {
            clim[i * 2] = (NLC_FREQ[h][i][j] * (1 - f) + NLC_FREQ[h][i][j + 1] * f) * 0.01f;
            clim[i * 2 + 1] = NLC_ALBEDO[i];
            top = std::max(top, (double)clim[i * 2]);
        }
    }
    if (top < 0.002) return;
    // 見える範囲（地平線の先の、高さ 84 km の層まで）が緯度 50° に届くか
    double reach = std::acos(std::min(1.0, R / r)) + std::acos(R / (R + 84));
    double lat = std::asin(std::max(-1.0, std::min(1.0, Dot(rel, b.pole) / r))) * hemi;
    if (lat + reach < 50 * DEG) return;
    // 見える割合: 大気の外では、目が暗さに慣れている時だけ。大気の中では薄明の空との明るさの比で決まる（シェーダ）
    double density = 0, sunEl = 0;
    V3 up;
    const SkyAtmosphere* a = CameraAtmosphere(app, &density, &up, &sunEl);
    double in = std::max(0.0, std::min(1.0, (60 - alt) / 45)), logL = -3.5;
    if (a) logL = TwilightLogLum(std::asin(std::max(-1.0, std::min(1.0, sunEl))) / DEG) + std::log10(std::max(1 - SunCover(app, c.pos), 1e-5)) + std::log10(std::max(1e-3, std::min(1.0, density * 2)));
    if (a && in >= 1 && logL > 1.2) return;   // 明るい空
    double vis = std::min(1.0, (25 - px) / 10) * (in + (1 - in) * app.faintSky);
    if (vis < 0.01) return;
    V3 X, Z;
    BodyFixedAxes(b, &X, &Z);
    V3 E = Z * -1;
    // 雲は東風（夏の上空の風）で西へ流れながら、少しずつ形を変える
    double days = app.tDays, ang = std::fmod(-days * 86400 * 0.040 / (6461 * std::cos(65 * DEG)), 2 * PI);
    V3 ax = X * std::cos(ang) + E * std::sin(ang), ay = E * std::cos(ang) - X * std::sin(ang);
    double k = R / (R - 21.385);
    Vector3 of = ToF(rel + b.pole * (Dot(rel, b.pole) * (k - 1))), sd = ToF(sun), axf = ToF(ax), ayf = ToF(ay);
    float pole[4] = {(float)b.pole.x, (float)b.pole.y, (float)b.pole.z, (float)(k - 1)};
    float lv[4] = {(float)vis, (float)px, (float)R, (float)in};
    float dr[4] = {(float)std::fmod(days * 0.9, 4096.0), (float)hemi, (float)(1.0 / c.focal), 0};
    float sl = (float)logL;
    rlDrawRenderBatchActive();
    SetPassProjection(c, 1.0, 1e6);
    rlDisableDepthTest();
    rlDisableBackfaceCulling();
    BeginBlendMode(BLEND_ADD_COLORS);
    BeginShaderMode(app.nlcShader);
    const Shader& sh = app.nlcShader;
    SetShaderValue(sh, app.locNlc[0], &of, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, app.locNlc[1], pole, SHADER_UNIFORM_VEC4);
    SetShaderValue(sh, app.locNlc[2], &sd, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, app.locNlc[3], lv, SHADER_UNIFORM_VEC4);
    SetGlowAir(app, sh, app.locNlc[4], app.locNlc[5]);
    SetShaderValue(sh, app.locNlc[6], &axf, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, app.locNlc[7], &ayf, SHADER_UNIFORM_VEC3);
    SetShaderValueV(sh, app.locNlc[8], clim, SHADER_UNIFORM_VEC2, 9);
    SetShaderValue(sh, app.locNlc[9], dr, SHADER_UNIFORM_VEC4);
    SetShaderValue(sh, app.locNlc[10], &sl, SHADER_UNIFORM_FLOAT);
    DrawSkySphere();
    EndShaderMode();
    EndBlendMode();
    rlEnableBackfaceCulling();
    rlEnableDepthTest();
}
