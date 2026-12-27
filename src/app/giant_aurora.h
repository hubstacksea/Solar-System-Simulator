// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 木星と土星のオーロラ。main.cpp の一部で、aurora.h の後に render3d.h が読み込む（単体ではコンパイルしない）
//
// 観測に基づくもの:
// - 木星の帯の形: 探査機ジュノーの JIRAM の赤外線の画像に当てはめた主な帯の線（Manni, Castagnoli ほか、doi:10.5281/zenodo.21717071、
//   CC BY 4.0）。木星の磁場と一緒に回る（体系 III）。明るさは広い波長の合計で 80〜300 キロレイリー（Ingersoll ほか 1998）、高さは
//   1 気圧の面から 約 245 km、幅は数百 km（Vasavada ほか 1999。どちらもガリレオ探査機の夜側の画像）
// - 土星: 緯度 70〜80°（南は 65〜80°）の細い帯で、真夜中の側が 2〜4° 低い緯度に下がる。明るさは数〜約 100 キロレイリー、色は
//   高さ数百 km の桃色から 1,000〜1,500 km の紫へ変わる（Dyudina ほか 2016。カッシーニ探査機の画像）
// 推定: 平均の明るさ（木星 150、土星 15 キロレイリー）、木星の色（水素の線と連続光から、土星と同じ桃〜紫とする）、帯に沿ったむら、
// 帯の内側の淡い光。時間による変化と、イオなどの衛星の足跡の光は描かない

// 帯の線（木星の体系 III の直交座標 x: 経度 0°, y: 東経 90°。赤道半径 + 約 500 km を 1 とする）
static const float JUPITER_OVAL[2][48][2] = {
    {{-0.5341f, -0.0057f}, {-0.5421f, -0.0377f}, {-0.5454f, -0.0705f}, {-0.5434f, -0.1037f}, {-0.5354f, -0.1358f}, {-0.5215f, -0.1656f}, {-0.5015f, -0.1922f}, {-0.4764f, -0.2135f},
     {-0.4473f, -0.2288f}, {-0.4152f, -0.2373f}, {-0.3822f, -0.2386f}, {-0.3497f, -0.2331f}, {-0.3187f, -0.2214f}, {-0.2903f, -0.2043f}, {-0.2652f, -0.1830f}, {-0.2428f, -0.1584f},
     {-0.2217f, -0.1328f}, {-0.1963f, -0.1120f}, {-0.1654f, -0.1002f}, {-0.1340f, -0.0899f}, {-0.1036f, -0.0765f}, {-0.0758f, -0.0589f}, {-0.0513f, -0.0368f}, {-0.0311f, -0.0106f},
     {-0.0165f, 0.0190f}, {-0.0080f, 0.0510f}, {-0.0063f, 0.0839f}, {-0.0115f, 0.1167f}, {-0.0232f, 0.1475f}, {-0.0408f, 0.1755f}, {-0.0635f, 0.1998f}, {-0.0899f, 0.2195f},
     {-0.1195f, 0.2346f}, {-0.1507f, 0.2448f}, {-0.1836f, 0.2504f}, {-0.2166f, 0.2514f}, {-0.2493f, 0.2480f}, {-0.2818f, 0.2406f}, {-0.3129f, 0.2295f}, {-0.3428f, 0.2151f},
     {-0.3709f, 0.1978f}, {-0.3975f, 0.1780f}, {-0.4223f, 0.1563f}, {-0.4458f, 0.1329f}, {-0.4678f, 0.1081f}, {-0.4882f, 0.0819f}, {-0.5063f, 0.0544f}, {-0.5218f, 0.0253f}},
    {{-0.0983f, -0.0806f}, {-0.0942f, -0.1101f}, {-0.0877f, -0.1394f}, {-0.0786f, -0.1680f}, {-0.0666f, -0.1955f}, {-0.0515f, -0.2215f}, {-0.0332f, -0.2452f}, {-0.0115f, -0.2660f},
     {0.0131f, -0.2831f}, {0.0400f, -0.2959f}, {0.0688f, -0.3040f}, {0.0986f, -0.3071f}, {0.1287f, -0.3053f}, {0.1579f, -0.2987f}, {0.1858f, -0.2878f}, {0.2119f, -0.2731f},
     {0.2360f, -0.2552f}, {0.2577f, -0.2346f}, {0.2771f, -0.2116f}, {0.2938f, -0.1867f}, {0.3076f, -0.1602f}, {0.3182f, -0.1321f}, {0.3252f, -0.1029f}, {0.3284f, -0.0731f},
     {0.3277f, -0.0432f}, {0.3231f, -0.0135f}, {0.3149f, 0.0153f}, {0.3033f, 0.0429f}, {0.2885f, 0.0692f}, {0.2710f, 0.0933f}, {0.2507f, 0.1155f}, {0.2279f, 0.1349f},
     {0.2029f, 0.1515f}, {0.1760f, 0.1646f}, {0.1474f, 0.1740f}, {0.1179f, 0.1791f}, {0.0879f, 0.1797f}, {0.0582f, 0.1757f}, {0.0296f, 0.1672f}, {0.0025f, 0.1541f},
     {-0.0221f, 0.1369f}, {-0.0436f, 0.1162f}, {-0.0618f, 0.0923f}, {-0.0764f, 0.0661f}, {-0.0873f, 0.0383f}, {-0.0947f, 0.0093f}, {-0.0988f, -0.0206f}, {-0.0999f, -0.0505f}}};
static const int GIANT_AURORA_N = 256;   // 半球ごとの絵の 1 辺（極を中心に余緯度 50° まで。aurora.h と同じ並び）

// 帯の線 line（余緯度の方位図法、度）から、線までの距離と、線に沿ったむらの絵を作る
static Texture2D GiantAuroraMap(const std::vector<Vector2> line[2]) {
    const int N = GIANT_AURORA_N;
    std::vector<unsigned char> px(N * 2 * N * 4, 255);
    for (int h = 0; h < 2; h++) {
        const std::vector<Vector2>& L = line[h];
        const int n = (int)L.size();
        for (int j = 0; j < N; j++)
            for (int i = 0; i < N; i++) {
                const float x = ((i + 0.5f) / N * 2 - 1) * 50, y = ((j + 0.5f) / N * 2 - 1) * 50;
                float best = 1e9f, at = 0;
                bool in = false;
                for (int k = 0; k < n; k++) {
                    const Vector2 a = L[k], b = L[(k + 1) % n], e = {b.x - a.x, b.y - a.y};
                    const float f = std::max(0.0f, std::min(1.0f, ((x - a.x) * e.x + (y - a.y) * e.y) / (e.x * e.x + e.y * e.y)));
                    const float d = std::hypot(x - a.x - e.x * f, y - a.y - e.y * f);
                    if (d < best) best = d, at = (k + f) / n;
                    if ((a.y > y) != (b.y > y) && x < a.x + (y - a.y) / (b.y - a.y) * e.x) in = !in;
                }
                const double w = 2 * PI * at;   // 1 周でつながるむら
                const double m = 0.5 + 0.2 * std::sin(3 * w + 1 + h) + 0.15 * std::sin(8 * w + 2.3 * h) + 0.1 * std::sin(19 * w + 0.7) + 0.05 * std::sin(43 * w);
                unsigned char* o = &px[(j * N * 2 + h * N + i) * 4];
                o[0] = (unsigned char)(255 * std::max(0.0f, std::min(1.0f, 0.5f + (in ? -best : best) / 10)) + 0.5f);
                o[1] = (unsigned char)(255 * std::max(0.0, std::min(1.0, m)) + 0.5);
            }
    }
    Image img = {px.data(), N * 2, N, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    Texture2D t = LoadTextureFromImage(img);
    SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(t, TEXTURE_WRAP_CLAMP);
    return t;
}
static void LoadGiantAurora(App& app) {
    app.giantAuroraShader = LoadShaderFromMemory(GlslForPlatform(SKY_VS).c_str(), GlslForPlatform(GIANT_AURORA_FS).c_str());
    static const char* A[] = {"camP", "pole", "sunP", "level", "axX", "axY", "shape", "low", "high"};
    for (int k = 0; k < 9; k++) app.locGiantAurora[k] = GetShaderLocation(app.giantAuroraShader, A[k]);
    std::vector<Vector2> jup[2], sat[2];
    for (int h = 0; h < 2; h++)
        for (int k = 0; k < 48; k++) {
            const float x = JUPITER_OVAL[h][k][0], y = JUPITER_OVAL[h][k][1], r = std::hypot(x, y), c = (float)(std::asin(r) / DEG);
            jup[h].push_back({x / r * c, y / r * c});
            // 土星: 絵の右を太陽の向きとし、円の中心を真夜中の側へ 1.5° ずらす。余緯度の平均は北 15.5°、南 17°
            const double w = 2 * PI * k / 48, a = h ? 17 : 15.5;
            sat[h].push_back({(float)(a * std::cos(w) - 1.5), (float)(a * std::sin(w))});
        }
    app.giantAuroraTex[0] = GiantAuroraMap(jup), app.giantAuroraTex[1] = GiantAuroraMap(sat);
}
static void UnloadGiantAurora(App& app) {
    UnloadShader(app.giantAuroraShader);
    for (Texture2D& t : app.giantAuroraTex) UnloadTexture(t);
}

// 惑星を描いた直後に、夜側に重ねる。見えるのは、地球のオーロラと同じく目が暗さに慣れる所（惑星の影の中など）だけ
static void DrawGiantAurora(App& app, int body) {
    const Cam& c = app.cam;
    const Body& b = app.B[body];
    const bool jup = body == B_JUPITER;
    if (!app.giantAuroraShader.id || !b.active || GetRelativity(app).on) return;
    const V3 rel = CamRel(c, b.pos) * -1;   // 惑星の中心から見たカメラ
    const double r = Len(rel), R = b.d.radius, px = std::max(0.0, r - R) / c.focal;
    if (px > 800 || (Dot(rel * (-1 / r), c.fwd) < 0 && r > R * 3)) return;
    const double vis = app.faintSky * std::min(1.0, (800 - px) / 300);
    if (vis < 0.01) return;
    const V3 sun = Norm(app.B[B_SUN].pos - b.pos);
    V3 ax, ay, X, Z;
    BodyFixedAxes(b, &X, &Z);
    if (jup) {   // 体系 III（1 日 870.536°）の経度 0° は、描画の自転（体系 II、870.27°）の経度 0° より、この角度だけ東（IAU）
        const double w = std::fmod(284.95 - 43.3 + (870.5360000 - 870.2700000) * app.tDays, 360.0) * DEG;
        ax = X * std::cos(w) - Z * std::sin(w), ay = Z * -std::cos(w) - X * std::sin(w);
    } else ax = Norm(sun - b.pole * Dot(sun, b.pole)), ay = Cross(b.pole, ax);
    const double k = 1 / (1 - b.d.flattening);
    const Vector3 of = ToF(rel + b.pole * (Dot(rel, b.pole) * (k - 1))), sd = ToF(sun), fx = ToF(ax), fy = ToF(ay);
    const float pole[4] = {(float)b.pole.x, (float)b.pole.y, (float)b.pole.z, (float)(k - 1)}, lv[4] = {(float)vis, (float)px, (float)R, 0};
    const float shape[4] = {jup ? 245.0f : 350.0f, jup ? 90.0f : 300.0f, jup ? 170.0f : 420.0f, jup ? 0.012f : 0.006f};
    // 1 キロレイリー（波長 385〜935 nm の合計）は、ならすと 3 色それぞれ 約 43 S10（1 S10 は 0.042 レイリー/nm）。赤は Hα の分だけ強い
    const float kr = jup ? 150.0f : 15.0f;
    const Vector3 lo = {63 * kr, 37 * kr, 48 * kr}, hi = {48 * kr, 30 * kr, 60 * kr};
    rlDrawRenderBatchActive();
    SetPassProjection(c, 1.0, 1e6);
    rlDisableDepthTest();
    rlDisableBackfaceCulling();
    BeginBlendMode(BLEND_ADD_COLORS);
    BeginShaderMode(app.giantAuroraShader);
    const Shader& sh = app.giantAuroraShader;
    const int* l = app.locGiantAurora;
    SetShaderValue(sh, l[0], &of, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, l[1], pole, SHADER_UNIFORM_VEC4);
    SetShaderValue(sh, l[2], &sd, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, l[3], lv, SHADER_UNIFORM_VEC4);
    SetShaderValue(sh, l[4], &fx, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, l[5], &fy, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, l[6], shape, SHADER_UNIFORM_VEC4);
    SetShaderValue(sh, l[7], &lo, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, l[8], &hi, SHADER_UNIFORM_VEC3);
    rlSetTexture(app.giantAuroraTex[jup ? 0 : 1].id);
    DrawSkySphere();
    rlSetTexture(0);
    EndShaderMode();
    EndBlendMode();
    rlEnableBackfaceCulling();
    rlEnableDepthTest();
}
