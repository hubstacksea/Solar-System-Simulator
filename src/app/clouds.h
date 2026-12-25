// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 地球の低空の立体の雲。main.cpp の一部で、aurora.h の後に render3d.h が読み込む（単体ではコンパイルしない）
//
// 雲の多い所は NASA の雲の分布の画像（宇宙から見た平らな雲と同じ）から決め、一つひとつの形・高さ（雲底は辺りの地面から 1.1 km、頂は
// 2.9 km まで）は推定。縦横半分の画像に描いて引き伸ばす。カメラから 45〜90 km で、地面に貼った平らな雲へ移る（PLANET_FS の cloudVol）。
// 設定で切ると、今までどおり高度 10〜35 km で平らな雲が消える

// むらの立体の絵: 細胞のような丸い粒の重ね合わせ（64³、繰り返してつながる）を 8×8 に並べ、隣の層も一緒に持つ
static Texture2D CloudNoise() {
    const int N = 64;
    auto h = [](int x, int y, int z, int s) { unsigned a = x * 73856093u ^ y * 19349663u ^ z * 83492791u ^ s * 2654435761u; a ^= a >> 15; a *= 2246822519u; a ^= a >> 13; a *= 3266489917u; a ^= a >> 16; return (a & 0xffffff) / 16777216.0f; };
    auto worley = [&](float x, float y, float z, int c, int s) {
        x *= c; y *= c; z *= c;
        int X = (int)x, Y = (int)y, Z = (int)z; float m = 9;
        for (int k = -1; k < 2; k++) for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) {
            int a = (X + i + c) % c, b = (Y + j + c) % c, d = (Z + k + c) % c;
            float dx = X + i + h(a, b, d, s) - x, dy = Y + j + h(a, b, d, s + 1) - y, dz = Z + k + h(a, b, d, s + 2) - z;
            m = std::min(m, dx * dx + dy * dy + dz * dz);
        }
        return 1 - std::min(1.0f, std::sqrt(m));
    };
    std::vector<float> a(N * N * N), b(N * N * N);
    for (int z = 0; z < N; z++) for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        float u = (x + 0.5f) / N, v = (y + 0.5f) / N, w = (float)z / N; int k = (z * N + y) * N + x;
        a[k] = 0.55f * worley(u, v, w, 4, 1) + 0.28f * worley(u, v, w, 9, 5) + 0.17f * worley(u, v, w, 18, 9);
        b[k] = 0.6f * worley(u, v, w, 6, 13) + 0.4f * worley(u, v, w, 13, 17);
    }
    for (auto* p : {&a, &b}) { float lo = 9, hi = -9; for (float f : *p) lo = std::min(lo, f), hi = std::max(hi, f); for (float& f : *p) f = (f - lo) / (hi - lo); }
    std::vector<unsigned char> px(528 * 528 * 4);
    for (int z = 0; z < N; z++) for (int y = 0; y < 66; y++) for (int x = 0; x < 66; x++) {
        int k = ((y + 63) % N) * N + (x + 63) % N, z1 = (z + 1) % N;
        unsigned char* o = &px[(((z / 8) * 66 + y) * 528 + (z % 8) * 66 + x) * 4];
        o[0] = a[z * N * N + k] * 255; o[1] = a[z1 * N * N + k] * 255; o[2] = b[z * N * N + k] * 255; o[3] = b[z1 * N * N + k] * 255;
    }
    Image img = {px.data(), 528, 528, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    Texture2D t = LoadTextureFromImage(img);
    SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
    return t;
}

static struct { Shader fs{}, mix{}, glare{}; Texture2D noise{}; RenderTexture2D rt{}; int l[8]{}, m[8]{}, g[2]{}; float base = 0, clear[4]{}; bool loaded = false, drawn = false; } g_cl;
static void LoadClouds() {
    if (g_cl.loaded) return;
    g_cl.loaded = true;
    g_cl.noise = CloudNoise();
    g_cl.fs = LoadShaderFromMemory(GlslForPlatform(SKY_VS).c_str(), GlslForPlatform(CLOUD_FS).c_str());
    g_cl.mix = LoadShaderFromMemory(GlslForPlatform(SKY_VS).c_str(), GlslForPlatform(CLOUD_MIX_FS).c_str());
    g_cl.glare = LoadShaderFromMemory(nullptr, GlslForPlatform(CLOUD_GLARE_FS).c_str());
    static const char* F[] = {"camP", "pole", "sunP", "level", "axX", "axZ", "covMap", "cloudClear"};
    static const char* M[] = {"sunP", "proj", "fwd", "camUp", "air", "beta", "mie", "ozone"};
    for (int k = 0; k < 8; k++) g_cl.l[k] = GetShaderLocation(g_cl.fs, F[k]);
    for (int k = 0; k < 8; k++) g_cl.m[k] = GetShaderLocation(g_cl.mix, M[k]);
    g_cl.g[0] = GetShaderLocation(g_cl.glare, "covMap");
    g_cl.g[1] = GetShaderLocation(g_cl.glare, "sunPx");
}
static void UnloadClouds() {
    if (!g_cl.loaded) return;
    UnloadShader(g_cl.fs);
    UnloadShader(g_cl.mix);
    UnloadShader(g_cl.glare);
    UnloadTexture(g_cl.noise);
    if (g_cl.rt.id) UnloadRenderTexture(g_cl.rt);
    g_cl = {};
}

// 立体の雲を描く時か。探査機・アポロなどの旅では、その日の天気が分からないうえ、雲に入ると何も見えなくなるので描かない
static bool CloudsOn(const App& app) {
    if (!app.showClouds || app.voyageOn || !app.earthClouds.id || !app.earthTex || !app.B[B_EARTH].active || GetRelativity(app).on) return false;
    return Len(app.cam.pos - app.B[B_EARTH].pos) - app.B[B_EARTH].d.radius < 88;
}
// カメラの辺りの地面の平均の高さ km（半径 約 60 km）。高原の上でも雲底が地面より上に来るように
static double CloudBase(const App& app) {
    const Body& b = app.B[B_EARTH];
    V3 u = Norm(app.cam.pos - b.pos), e = Norm(Cross(std::fabs(u.x) < 0.9 ? V3(1, 0, 0) : V3(0, 1, 0), u)), n = Cross(u, e);
    double cs = std::cos(b.spin), sn = std::sin(b.spin), sum = 0, w = 0;
    V3 X = b.ex * cs - b.ez * sn, Z = b.ex * sn + b.ez * cs;
    for (int i = -3; i <= 3; i++)
        for (int j = -3; j <= 3; j++) {
            double q = 1 - (i * i + j * j) / 12.0;
            if (q <= 0) continue;
            V3 d = Norm(u + e * (i * 0.003) + n * (j * 0.003));
            sum += q * std::max(0.0, TerrainKm(b, V3(Dot(d, X), Dot(d, b.pole), Dot(d, Z))));
            w += q;
        }
    return sum / w;
}

// 雲の層の明るさ・濃さ・奥行きを小さい画像に求める。地球より先に行い、厚い雲に隠れる地面の計算を省くのにも使う（PLANET_FS の texture8）
static void MarchClouds(App& app) {
    g_cl.drawn = false;
    if (!CloudsOn(app)) return;
    LoadClouds();
    const Cam& c = app.cam;
    const Body& b = app.B[B_EARTH];
    V3 rel = CamRel(c, b.pos) * -1;
    double R = b.d.radius, k = R / (R - 21.385), cw = std::cos(b.spin), sw = std::sin(b.spin);
    Vector3 o = ToF(rel + b.pole * (Dot(rel, b.pole) * (k - 1))), sd = ToF(Norm(app.B[B_SUN].pos - b.pos));
    Vector3 X = ToF(b.ex * cw - b.ez * sw), Z = ToF(b.ex * sw + b.ez * cw);
    g_cl.base = (float)CloudBase(app);
    float pole[4] = {(float)b.pole.x, (float)b.pole.y, (float)b.pole.z, (float)(k - 1)}, lv[4] = {(float)R, g_cl.base, 0, 0};
    const V3& cl = app.clearSky;   // 地球と一緒に回る座標（球に直したもの）へ
    float cc[4] = {(float)cl.x, (float)(cl.y * k), (float)cl.z, app.clearSkyOn ? 1.0f : 0.0f};
    std::copy(cc, cc + 4, g_cl.clear);
    rlDrawRenderBatchActive();
    unsigned fbo = rlGetActiveFramebuffer();
    int W = fbo ? app.lowRes.texture.width : GetRenderWidth(), H = fbo ? app.lowRes.texture.height : GetRenderHeight();
    int w = (W + 1) / 2, h = (H + 1) / 2;
    if (g_cl.rt.texture.width != w || g_cl.rt.texture.height != h) {
        if (g_cl.rt.id) UnloadRenderTexture(g_cl.rt);
        g_cl.rt = LoadRenderTexture(w, h);
        SetTextureFilter(g_cl.rt.texture, TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(g_cl.rt.texture, TEXTURE_WRAP_CLAMP);
    }
    SetPassProjection(c, 1.0, 1e6);
    rlDisableDepthTest();
    rlDisableBackfaceCulling();
    rlDisableColorBlend();
    rlEnableFramebuffer(g_cl.rt.id);
    rlViewport(0, 0, w, h);
    const Shader& q = g_cl.fs;
    BeginShaderMode(q);
    SetShaderValue(q, g_cl.l[0], &o, SHADER_UNIFORM_VEC3);
    SetShaderValue(q, g_cl.l[1], pole, SHADER_UNIFORM_VEC4);
    SetShaderValue(q, g_cl.l[2], &sd, SHADER_UNIFORM_VEC3);
    SetShaderValue(q, g_cl.l[3], lv, SHADER_UNIFORM_VEC4);
    SetShaderValue(q, g_cl.l[4], &X, SHADER_UNIFORM_VEC3);
    SetShaderValue(q, g_cl.l[5], &Z, SHADER_UNIFORM_VEC3);
    SetShaderValue(q, g_cl.l[7], g_cl.clear, SHADER_UNIFORM_VEC4);
    SetShaderValueTexture(q, g_cl.l[6], app.earthClouds);
    rlSetTexture(g_cl.noise.id);
    DrawSkySphere();
    rlSetTexture(0);
    EndShaderMode();
    rlDrawRenderBatchActive();
    rlEnableFramebuffer(fbo);
    rlViewport(0, 0, W, H);
    rlEnableColorBlend();
    rlEnableDepthTest();
    rlEnableBackfaceCulling();
    g_cl.drawn = true;
}

// 地球を描いた直後に、同じ投影の奥行き（n, f は描画座標の近い面・遠い面、s は 1 km の長さ）で重ねる
static void DrawClouds(App& app, double n, double f, double s) {
    if (!g_cl.drawn) return;
    const Cam& c = app.cam;
    V3 up;
    double density, sunEl;
    const SkyAtmosphere* a = CameraAtmosphere(app, &density, &up, &sunEl);
    if (!a || a->body != B_EARTH) return;
    Vector3 sd = ToF(Norm(app.B[B_SUN].pos - app.B[B_EARTH].pos)), uf = ToF(up), fw = ToF(c.fwd);
    float pj[4] = {(float)n, (float)f, (float)s, 0.5f}, ar[4] = {(float)density, (float)a->H, (float)(1.0 - SunCover(app, c.pos)), app.exposure};
    SetPassProjection(c, 1.0, 1e6);
    rlDisableBackfaceCulling();
    rlDisableDepthMask();
    const Shader& m = g_cl.mix;
    BeginShaderMode(m);
    SetShaderValue(m, g_cl.m[0], &sd, SHADER_UNIFORM_VEC3);
    SetShaderValue(m, g_cl.m[1], pj, SHADER_UNIFORM_VEC4);
    SetShaderValue(m, g_cl.m[2], &fw, SHADER_UNIFORM_VEC3);
    SetShaderValue(m, g_cl.m[3], &uf, SHADER_UNIFORM_VEC3);
    SetShaderValue(m, g_cl.m[4], ar, SHADER_UNIFORM_VEC4);
    SetShaderValue(m, g_cl.m[5], &a->beta, SHADER_UNIFORM_VEC3);
    SetShaderValue(m, g_cl.m[6], &a->mie, SHADER_UNIFORM_VEC3);
    SetShaderValue(m, g_cl.m[7], &a->ozone, SHADER_UNIFORM_VEC3);
    rlSetTexture(g_cl.rt.texture.id);
    DrawSkySphere();
    rlSetTexture(0);
    EndShaderMode();
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    rlEnableBackfaceCulling();
}
// 太陽のまぶしさを描く間、雲の濃さで弱める（p: 太陽の画面の位置）
static bool BeginCloudGlare(const App& app, Vector2 p) {
    if (!g_cl.drawn) return false;
    float at[2] = {p.x / app.cam.W * g_cl.rt.texture.width, (1 - p.y / app.cam.H) * g_cl.rt.texture.height};
    BeginBlendMode(BLEND_ADDITIVE);   // 先に切り替える（途中で切り替わると、渡した画像が外れる）
    BeginShaderMode(g_cl.glare);
    SetShaderValue(g_cl.glare, g_cl.g[1], at, SHADER_UNIFORM_VEC2);
    SetShaderValueTexture(g_cl.glare, g_cl.g[0], g_cl.rt.texture);
    return true;
}
