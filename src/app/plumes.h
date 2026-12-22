// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// エンケラドゥスの噴水とイオの噴煙（描き方は shaders.h の GEYSER_VS・PLUME_FS）
#pragma once

// ---------------------------------------------------------------- エンケラドゥス
// 噴流の口: Porco, DiNino & Nimmo 2014 (AJ 148, 45) の表 2（カッシーニの画像の三角測量。98 個）。緯度, 西経, 傾き（天頂から）と
// その方位（度。北から時計回りとした）, 割れ目（0 カイロ, 1 バグダッド, 2 ダマスカス, 3 アレクサンドリア）, 見えた割合（明るさの重みに使う）
struct EnceladusJet { float lat, wlon; short tilt, az, sulcus; float seen; };
static const EnceladusJet ENCELADUS_JETS[98] = {
    {-75.82f, 56.78f, 28, 36, 0, 0.57f}, {-75.93f, 57.43f, 3, 341, 0, 0.64f}, {-76.25f, 58.64f, 10, 236, 0, 0.40f}, {-76.81f, 62.59f, 12, 160, 0, 0.50f},
    {-77.56f, 65.19f, 33, 234, 0, 0.64f}, {-78.44f, 70.08f, 20, 143, 0, 0.23f}, {-80.24f, 81.40f, 7, 184, 0, 0.31f}, {-81.08f, 83.31f, 2, 14, 0, 0.15f},
    {-81.98f, 88.83f, 1, 260, 0, 0.46f}, {-83.08f, 98.01f, 47, 262, 0, 0.15f}, {-83.07f, 104.90f, 10, 246, 0, 0.36f}, {-83.20f, 116.30f, 20, 124, 0, 0.64f},
    {-82.85f, 128.22f, 29, 280, 0, 0.55f}, {-82.55f, 135.22f, 38, 293, 0, 0.73f}, {-82.17f, 146.37f, 29, 241, 0, 0.18f}, {-81.29f, 155.01f, 15, 216, 0, 0.18f},
    {-80.62f, 161.11f, 13, 312, 0, 0.45f}, {-79.04f, 173.53f, 20, 234, 0, 0.75f}, {-77.51f, 176.84f, 15, 220, 0, 0.71f}, {-76.72f, 178.43f, 4, 144, 0, 0.57f},
    {-76.17f, 183.83f, 10, 107, 0, 1.00f}, {-72.59f, 180.39f, 8, 97, 0, 0.33f}, {-72.81f, 199.92f, 3, 15, 0, 0.38f}, {-71.51f, 201.00f, 8, 72, 0, 0.38f},
    {-75.30f, 33.31f, 6, 344, 1, 0.55f}, {-75.99f, 32.75f, 8, 85, 1, 0.36f}, {-77.18f, 30.20f, 12, 250, 1, 0.13f}, {-77.95f, 30.64f, 10, 62, 1, 0.35f},
    {-78.76f, 31.73f, 8, 117, 1, 0.26f}, {-79.18f, 29.44f, 30, 12, 1, 0.35f}, {-80.38f, 29.65f, 6, 9, 1, 0.39f}, {-81.16f, 25.96f, 3, 208, 1, 0.50f},
    {-82.83f, 22.04f, 11, 248, 1, 0.42f}, {-84.42f, 17.36f, 8, 229, 1, 0.50f}, {-84.40f, 16.76f, 31, 299, 1, 0.21f}, {-85.15f, 11.87f, 13, 156, 1, 0.48f},
    {-86.19f, 11.50f, 4, 62, 1, 0.42f}, {-86.98f, 6.89f, 3, 95, 1, 0.21f}, {-88.25f, 358.17f, 3, 182, 1, 0.27f}, {-88.72f, 339.63f, 4, 44, 1, 0.41f},
    {-89.21f, 322.42f, 62, 6, 1, 0.15f}, {-88.80f, 272.23f, 4, 102, 1, 0.25f}, {-87.85f, 239.35f, 24, 42, 1, 0.11f}, {-86.14f, 232.38f, 21, 44, 1, 0.26f},
    {-84.00f, 228.81f, 10, 279, 1, 0.31f}, {-82.98f, 226.93f, 5, 120, 1, 0.21f}, {-80.76f, 230.20f, 14, 62, 1, 0.15f}, {-79.02f, 228.28f, 14, 247, 1, 0.33f},
    {-77.64f, 228.12f, 23, 77, 1, 0.60f}, {-75.69f, 229.55f, 12, 234, 1, 0.40f}, {-72.45f, 227.42f, 17, 262, 1, 0.50f}, {-71.42f, 224.77f, 13, 47, 1, 0.50f},
    {-70.92f, 225.61f, 21, 266, 1, 1.00f}, {-77.70f, 16.09f, 6, 254, 1, 0.25f}, {-78.54f, 18.00f, 5, 245, 1, 0.21f}, {-79.52f, 13.81f, 2, 205, 1, 0.71f},
    {-80.46f, 13.78f, 10, 33, 1, 0.33f}, {-81.72f, 14.73f, 12, 42, 1, 0.48f}, {-82.69f, 15.80f, 8, 229, 1, 0.44f}, {-76.11f, 348.33f, 11, 183, 2, 0.11f},
    {-76.56f, 343.99f, 12, 179, 2, 0.19f}, {-77.50f, 339.72f, 11, 181, 2, 0.22f}, {-77.96f, 336.33f, 7, 273, 2, 0.09f}, {-77.94f, 332.02f, 6, 359, 2, 0.26f},
    {-78.88f, 327.56f, 54, 127, 2, 0.09f}, {-78.56f, 323.82f, 24, 339, 2, 0.55f}, {-78.82f, 321.01f, 7, 343, 2, 0.68f}, {-79.69f, 314.97f, 4, 72, 2, 0.62f},
    {-79.86f, 310.73f, 7, 20, 2, 0.71f}, {-80.25f, 304.77f, 5, 38, 2, 0.81f}, {-80.31f, 302.85f, 35, 277, 2, 0.10f}, {-79.90f, 294.38f, 56, 111, 2, 0.40f},
    {-80.32f, 291.57f, 23, 184, 2, 0.50f}, {-80.49f, 283.19f, 6, 355, 2, 0.89f}, {-79.97f, 277.06f, 8, 323, 2, 0.58f}, {-79.82f, 272.63f, 19, 73, 2, 0.68f},
    {-77.95f, 263.80f, 22, 234, 2, 0.88f}, {-76.99f, 260.62f, 31, 101, 2, 0.81f}, {-76.39f, 255.44f, 4, 223, 2, 0.31f}, {-75.14f, 251.73f, 11, 267, 2, 0.50f},
    {-73.14f, 249.07f, 9, 268, 2, 0.64f}, {-72.43f, 246.77f, 27, 74, 2, 0.29f}, {-71.97f, 337.85f, 13, 355, 2, 0.22f}, {-72.87f, 337.20f, 7, 2, 2, 0.22f},
    {-73.60f, 336.59f, 10, 360, 2, 0.44f}, {-74.64f, 336.34f, 13, 6, 2, 0.36f}, {-75.55f, 333.09f, 12, 9, 2, 0.50f}, {-76.55f, 329.33f, 12, 51, 2, 0.25f},
    {-75.07f, 116.16f, 7, 157, 3, 0.43f}, {-74.56f, 153.20f, 14, 223, 3, 0.50f}, {-73.17f, 156.72f, 20, 82, 3, 0.50f}, {-70.56f, 164.46f, 23, 85, 3, 0.40f},
    {-69.58f, 165.51f, 21, 84, 3, 0.75f}, {-74.10f, 184.81f, 9, 106, 0, 0.17f}, {-74.07f, 199.21f, 42, 277, 0, 0.14f}, {-72.99f, 33.13f, 60, 49, 1, 0.05f},
    {-74.04f, 32.78f, 7, 263, 1, 0.05f}, {-75.95f, 131.55f, 5, 239, 3, 0.22f},
};

// 噴水の明るさ: 高さ 85 km での、幅で積分した I/F（km）。位相角 158° での値。公転の位置（近点から）で変わり、土星から最も遠い頃に
// 最大になる（潮汐で割れ目が開く）。Hedman ほか 2013 と Sharma ほか 2023 (arXiv:2305.13489) の図 1 から読んだ目安
static double EnceladusPlumeWidth(double M) {
    static const double T[][2] = {{0, 0.06}, {20, 0.10}, {45, 0.11}, {80, 0.10}, {105, 0.11}, {130, 0.14}, {150, 0.18}, {175, 0.24}, {195, 0.25},
                                  {215, 0.20}, {240, 0.10}, {260, 0.06}, {290, 0.035}, {310, 0.03}, {340, 0.05}, {360, 0.06}};
    M = std::fmod(std::fmod(M, 360) + 360, 360);
    for (size_t i = 1; i < sizeof T / sizeof T[0]; i++)
        if (M <= T[i][0]) {
            double u = (M - T[i - 1][0]) / (T[i][0] - T[i - 1][0]);
            u = u * u * (3 - 2 * u);
            return T[i - 1][1] + (T[i][1] - T[i - 1][1]) * u;
        }
    return T[0][1];
}
// 画面で持ち上げる倍率。実際の噴水は、位相角 158° でも日なたの地面の数百分の 1 の明るさ（I/F 0.002 ほど）で、カッシーニは露出を長くして
// 写した。同じように見えるように明るくする（目安）
static const float ENCELADUS_BOOST = 15;

// ---------------------------------------------------------------- イオ
// 塵の噴煙（日なたで見えるもの）。位置と高さ km は Geissler & McMillan 2008 (Icarus 197, 505) の表 1（ガリレオ。複数回は平均）、
// トゥワシュトラは Spencer ほか 2007（ニュー・ホライズンズ）。マウイとボルンドの高さは表に無いので、同じ種類の平均の 82 km とした。
// ボイジャーが見たロキの 2 つの噴煙と、ガスだけの噴煙は入れていない。
// from, to: 見えていた期間（年）。観測の間は続いていたとし、0 はその先も続くとする（推定。1979 年より前も、続いているものだけを描く）
// dust: 塵の濃さ（プロメテウスを 1 とする。マルドゥクはザママの 10 分の 1、ほかは目安）。giant: 巨大な噴煙（中心の濃い柱が無い）
struct IoPlume { const char* en; float lat, wlon, h, dust; bool giant; double from, to; };
static const IoPlume IO_PLUMES[] = {
    {"Prometheus", -1.5f, 153, 75, 1.0f, false, 0, 0},
    {"Amirani", 22, 113, 73, 0.7f, false, 0, 0},
    {"Masubi", -44, 54, 87, 0.7f, false, 0, 0},
    {"Zamama", 18.5f, 173, 73, 0.8f, false, 1996.4, 0},
    {"Marduk", -23.5f, 211, 74, 0.08f, false, 0, 0},
    {"Pele", -18, 255, 300, 0.10f, true, 0, 0},
    {"Maui", 19.7f, 122.3f, 82, 0.5f, false, 1979.0, 1981.0},
    {"Volund", 29.3f, 171.8f, 82, 0.5f, false, 1979.0, 1981.0},
    {"Ra", -10, 323, 104, 0.6f, false, 1996.4, 1996.7},
    {"Kanehekili", -17.5f, 35, 88, 0.5f, false, 1997.2, 1998.0},
    {"Pillan", -11.5f, 242.5f, 114, 0.9f, false, 1997.4, 1997.9},
    {"Grian", -12, 13, 144, 0.3f, false, 1997.6, 1999.6},
    {"Tvashtar", 62, 122, 385, 0.15f, true, 2000.9, 2001.3},
    {"Thor", 39, 131, 115, 1.0f, false, 2001.55, 2001.8},
    {"Tvashtar", 62, 122, 350, 0.25f, true, 2007.1, 2007.4},
};
// 噴煙の強さ（0〜1）。始まりと終わりは 0.02 年（約 1 週間）でなめらかに
static double IoPlumeLevel(const IoPlume& p, double tDays) {
    double y = 2000 + tDays / 365.25, k = 1;
    if (p.from > 0) k = std::min(k, (y - p.from) / 0.02);
    if (p.to > 0) k = std::min(k, (p.to - y) / 0.02);
    return std::max(0.0, std::min(1.0, k));
}
// 濃さ: 噴出口の真上を横から見た光学的厚さが、高さ 50 km で 0.7、25 km で 1.4（プロメテウス。測定は 25 km で赤 1.5・紫 3）。
// 明るさは、高さ 50 km の I/F が 0.1（ボイジャーとガリレオの測定 0.06〜0.11。向きによらずほぼ同じ）
static const float IO_DUST = 0.16f, IO_BRIGHT = 0.2f;

static const int GEYSER_NX = 240, GEYSER_NY = 160;   // エンケラドゥスの噴水の格子（頂点 約 3.9 万）
static int g_ioBody = -1, g_enceladusBody = -1;   // 天体の番号（LoadPlumes）
// 噴水・噴煙が届く距離 km（天体の中心から。無ければ 0）
static double PlumeReach(int i) { return i < 0 ? 0 : i == g_ioBody ? 1821.6 + 900 : i == g_enceladusBody ? 252.1 * 6 : 0; }

// 天体と一緒に回る座標でのカメラと太陽（PLUME_GLSL）
struct PlumeView { Vector3 x, y, z, cam, sun; };
static void SetPlumeView(const Shader& sh, const int* loc, const PlumeView& v) {
    const Vector3* p[5] = {&v.x, &v.y, &v.z, &v.cam, &v.sun};
    for (int k = 0; k < 5; k++) SetShaderValue(sh, loc[k], p[k], SHADER_UNIFORM_VEC3);
}

static void LoadPlumes(App& app) {
    app.plumeShader = LoadShaderFromMemory(GlslForPlatform(PLUME_VS).c_str(), GlslForPlatform(PLUME_FS).c_str());
    app.geyserMat = LoadMaterialDefault();
    app.geyserMat.shader = LoadShaderFromMemory(GlslForPlatform(GEYSER_VS).c_str(), GlslForPlatform(GEYSER_FS).c_str());
    const Shader& gs = app.geyserMat.shader;
    static const char* VIEW[] = {"axX", "axY", "axZ", "camP", "sunP"};
    for (int k = 0; k < 5; k++) {
        app.locPlume[k] = GetShaderLocation(app.plumeShader, VIEW[k]);
        app.locGeyser[k] = GetShaderLocation(gs, VIEW[k]);
    }
    static const char* PL[] = {"bright", "vent", "look"};
    for (int k = 0; k < 3; k++) app.locPlume[5 + k] = GetShaderLocation(app.plumeShader, PL[k]);
    static const char* GL[] = {"info", "rect", "viewX", "viewY", "viewZ", "cell"};
    for (int k = 0; k < 6; k++) app.locGeyser[5 + k] = GetShaderLocation(gs, GL[k]);
    {   // 画面に張る格子（頂点の番号は 16 bit に収める）
        Mesh m{};
        const int NX = GEYSER_NX, NY = GEYSER_NY;
        m.vertexCount = (NX + 1) * (NY + 1);
        m.triangleCount = NX * NY * 2;
        m.vertices = (float*)MemAlloc(m.vertexCount * 3 * sizeof(float));
        m.indices = (unsigned short*)MemAlloc(m.triangleCount * 3 * sizeof(unsigned short));
        for (int j = 0, k = 0; j <= NY; j++)
            for (int i = 0; i <= NX; i++, k += 3) m.vertices[k] = (float)i / NX, m.vertices[k + 1] = (float)j / NY, m.vertices[k + 2] = 0;
        unsigned short* q = m.indices;
        const int COL = 8;   // 幅 8 の列ごとに並べる（GPU が直前に計算した頂点を使い回せて、頂点の計算が半分ほどになる）
        for (int i0 = 0; i0 < NX; i0 += COL)
            for (int k = 0; k < NY * COL; k++) {
                int j = k / COL, i = i0 + k % COL;
                unsigned short a = (unsigned short)(j * (NX + 1) + i), c = (unsigned short)(a + NX + 1);
                for (int v : {a + 0, a + 1, c + 1, a + 0, c + 1, c + 0}) *q++ = (unsigned short)v;
            }
        UploadMesh(&m, false);
        app.geyserGrid = m;
    }
    for (size_t i = 0; i < app.B.size(); i++) {
        if (std::strcmp(app.B[i].d.en, "Io") == 0) g_ioBody = (int)i;
        if (std::strcmp(app.B[i].d.en, "Enceladus") == 0) g_enceladusBody = (int)i;
    }
    Vector4 P[98], A[98], W[9];
    double sum = 0, wsum = 0;
    for (const EnceladusJet& j : ENCELADUS_JETS) sum += j.seen;
    for (int i = 0; i < 98; i++) {
        const EnceladusJet& j = ENCELADUS_JETS[i];
        double la = j.lat * DEG, lo = -j.wlon * DEG;
        V3 up = LatLonDir(j.lat, -j.wlon);
        V3 north(-std::sin(la) * std::cos(lo), std::cos(la), std::sin(la) * std::sin(lo)), east(-std::sin(lo), 0, -std::cos(lo));
        V3 a = up * std::cos(j.tilt * DEG) + (north * std::cos(j.az * DEG) + east * std::sin(j.az * DEG)) * std::sin(j.tilt * DEG);
        P[i] = {(float)up.x, (float)up.y, (float)up.z, (float)(j.seen / sum)};
        A[i] = {(float)a.x, (float)a.y, (float)a.z, 0};
    }
    // 広がる粒の口: 割れ目に沿って並んだ噴流を 11 個ずつまとめる
    for (int k = 0; k < 9; k++) {
        V3 c;
        double w = 0;
        for (int i = k * 11; i < std::min(98, k * 11 + 11); i++) {
            c = c + V3(P[i].x, P[i].y, P[i].z) * P[i].w;
            w += P[i].w;
        }
        c = Norm(c);
        W[k] = {(float)c.x, (float)c.y, (float)c.z, (float)w};
        wsum += w;
    }
    for (Vector4& w : W) w.w /= (float)wsum;
    SetShaderValueV(gs, GetShaderLocation(gs, "jetP"), P, SHADER_UNIFORM_VEC4, 98);
    SetShaderValueV(gs, GetShaderLocation(gs, "jetA"), A, SHADER_UNIFORM_VEC4, 98);
    SetShaderValueV(gs, GetShaderLocation(gs, "wide"), W, SHADER_UNIFORM_VEC4, 9);
}

// 天体 i の噴水・噴煙。天体を描いた直後に呼ぶ（手前の天体は後から上に描かれる）
static void DrawPlumes(App& app, int i) {
    double reach = PlumeReach(i);
    if (reach <= 0 || !app.plumeShader.id) return;
    const Cam& c = app.cam;
    const Body& b = app.B[i];
    double R = b.d.radius;
    V3 rel = CamRel(c, b.pos);
    double dist = Len(rel);
    if (R / dist * c.focal < 4) return;   // 天体が数画素の時は見分けられない
    double sun = 1 - SunCover(app, b.pos);   // 惑星の影（食）の中では光らない
    if (sun <= 0.001) return;
    double cw = std::cos(b.spin), sw = std::sin(b.spin);
    V3 X = b.ex * cw - b.ez * sw, Z = b.ex * sw + b.ez * cw;
    auto local = [&](V3 v) { return V3(Dot(v, X), Dot(v, b.pole), Dot(v, Z)); };
    V3 L = Norm(app.B[B_SUN].pos - b.pos);
    PlumeView pv = {ToF(X), ToF(b.pole), ToF(Z), ToF(local(rel * (-1 / R))), ToF(local(L))};

    if (i == g_enceladusBody) {
        // 格子を張る範囲: 噴水の届く球が画面に写る所
        float rect[4] = {-1, -1, 1, 1};
        double z = Dot(rel, c.fwd), ex[2] = {c.W * 0.5 / c.focal, c.H * 0.5 / c.focal}, off[2] = {Dot(rel, c.right), Dot(rel, c.up)};
        for (int k = 0; k < 2; k++) {
            double h = std::hypot(off[k], z);
            if (h <= reach) continue;   // 球の中
            double th = std::atan2(off[k], z), al = std::asin(reach / h);
            if (th + al < 1.5) rect[k + 2] = (float)std::max(-1.0, std::min(1.0, std::tan(std::max(th + al, -1.5)) / ex[k]));
            if (th - al > -1.5) rect[k] = (float)std::max(-1.0, std::min(1.0, std::tan(std::min(th - al, 1.5)) / ex[k]));
        }
        if (rect[2] <= rect[0] || rect[3] <= rect[1]) return;
        const BodyDef& d = b.d;
        double t = app.tDays + DeltaTDays(app.tDays);   // 近点からの角度（MoonRelative と同じ）
        double M = d.moonPhase + 360.0 * std::fmod(t / d.moonPeriod, 1.0) - d.moonW0 - std::fmod(d.moonDw * t, 360.0);
        float info[2] = {(float)(EnceladusPlumeWidth(M) * sun), ENCELADUS_BOOST};
        float cell = (float)(0.5 * std::max((rect[2] - rect[0]) * ex[0] / GEYSER_NX, (rect[3] - rect[1]) * ex[1] / GEYSER_NY));
        Vector3 vx = ToF(c.right * ex[0]), vy = ToF(c.up * ex[1]), vz = ToF(c.fwd);
        const Shader& gs = app.geyserMat.shader;
        rlDrawRenderBatchActive();
        SetPlumeView(gs, app.locGeyser, pv);
        SetShaderValue(gs, app.locGeyser[5], info, SHADER_UNIFORM_VEC2);
        SetShaderValue(gs, app.locGeyser[6], rect, SHADER_UNIFORM_VEC4);
        SetShaderValue(gs, app.locGeyser[7], &vx, SHADER_UNIFORM_VEC3);
        SetShaderValue(gs, app.locGeyser[8], &vy, SHADER_UNIFORM_VEC3);
        SetShaderValue(gs, app.locGeyser[9], &vz, SHADER_UNIFORM_VEC3);
        SetShaderValue(gs, app.locGeyser[10], &cell, SHADER_UNIFORM_FLOAT);
        rlDisableDepthTest();
        rlDisableBackfaceCulling();
        BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
        DrawMesh(app.geyserGrid, app.geyserMat, MatrixIdentity());
        EndBlendMode();
        rlEnableBackfaceCulling();
        rlEnableDepthTest();
        return;
    }

    // 箱の裏の面だけを描く（中にいても見える）。大きさはカメラからの距離で割って 1 くらいにそろえる
    auto box = [&](V3 center, double half) {
        double s = 1 / (Len(center) + half);
        for (int f = 0; f < 6; f++) {
            V3 n, u, v;
            double sg = f & 1 ? 1 : -1;
            if (f / 2 == 0) n = V3(sg, 0, 0), u = V3(0, 1, 0);
            else if (f / 2 == 1) n = V3(0, sg, 0), u = V3(0, 0, 1);
            else n = V3(0, 0, sg), u = V3(1, 0, 0);
            v = Cross(n, u);
            if (Dot(center + n * half, n) < 0) continue;   // こちらを向いた面
            rlBegin(RL_QUADS);
            rlColor4ub(255, 255, 255, 255);
            for (int k = 0; k < 4; k++) {
                double a = k == 0 || k == 3 ? -1 : 1, e = k < 2 ? -1 : 1;
                V3 p = (center + (n + u * a + v * e) * half) * s;
                rlVertex3f((float)p.x, (float)p.y, (float)p.z);
            }
            rlEnd();
        }
    };
    SetPassProjection(c, 1e-4, 10);
    rlDisableDepthTest();
    rlDisableBackfaceCulling();
    BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
    BeginShaderMode(app.plumeShader);
    const Shader& sh = app.plumeShader;
    float bright = (float)(IO_BRIGHT * sun);
    SetPlumeView(sh, app.locPlume, pv);
    SetShaderValue(sh, app.locPlume[5], &bright, SHADER_UNIFORM_FLOAT);
    for (const IoPlume& p : IO_PLUMES) {
        double k = IoPlumeLevel(p, app.tDays);
        if (k <= 0) continue;
        V3 u = LatLonDir(p.lat, -p.wlon);
        V3 at = rel + (X * u.x + b.pole * u.y + Z * u.z) * R;
        double half = 2.3 * p.h;
        if (Dot(at, c.fwd) < -2 * half || p.h / Len(at) * c.focal < 0.7) continue;
        float vent[4] = {(float)u.x, (float)u.y, (float)u.z, (float)(p.h / R)}, look[3] = {(float)(IO_DUST * p.dust * k), p.giant ? 1.0f : 0.0f, Len(at) < half ? 10.0f : 18.0f};   // 中では画面全体を覆い、変化がゆるやか
        SetShaderValue(sh, app.locPlume[6], vent, SHADER_UNIFORM_VEC4);
        SetShaderValue(sh, app.locPlume[7], look, SHADER_UNIFORM_VEC3);
        box(at, half);
        rlDrawRenderBatchActive();   // 次の噴煙の値に変える前に描く
    }
    EndShaderMode();
    EndBlendMode();
    rlEnableBackfaceCulling();
    rlEnableDepthTest();
}
