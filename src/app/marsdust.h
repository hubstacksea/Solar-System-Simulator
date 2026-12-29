// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 火星の塵の量（季節と砂嵐）とつむじ風。main.cpp の一部で、render3d.h が読み込む（単体ではコンパイルしない）
//
// 塵の量は、OpenMARS（探査機 MRO の MCS の観測を大気のモデルに取り込んだ再解析。火星年 28〜35、2006 年 1 月〜2021 年 2 月。
// CC BY 4.0、doi:10.21954/ou.rd.24573205）の可視光の光学的厚さ。期間の外は、全球の砂嵐のない年の季節ごとの平均。
// つむじ風の数・大きさは観測の目安で、1 つ 1 つの場所と時刻は推定
struct MarsDust {
    static const int GW = 72, GH = 36, UW = 144, UH = 72;
    Image img{};            // 1 マス 72×36（経度 −180° から・北が上）。値 v: 標高 0 での光学的厚さ = (v / 255)² × 14
    int n = 0, nClim = 0;   // 日付のある分と、季節の平均の分（Ls 10° ごと）
    double t0 = 0, dt = 1;  // J2000 からの日、間隔
    int cols = 1;
    double lastT = 1e300;
    float g[GH][GW]{};
    Texture2D tex{};
    Shader veil{}, devil{};
    int l[7]{}, d[9]{};
    bool ok = false;
};
static MarsDust g_md;

static void LoadMarsDust() {
    MarsDust& D = g_md;
    if (D.ok || !MarsDustPng().data) return;
    D.img = LoadImageFromMemory(".png", MarsDustPng().data, (int)MarsDustPng().size);
    if (!D.img.data) return;
    ImageFormat(&D.img, PIXELFORMAT_UNCOMPRESSED_GRAYSCALE);
    // 最後の行に見出し: 文字列 "枚数 平均の枚数 始まりの日×1e4 間隔×1e4"
    const unsigned char* p = (const unsigned char*)D.img.data + (size_t)(D.img.height - 1) * D.img.width;
    long long a = 0, b = 0;
    if (std::sscanf((const char*)p, "%d %d %lld %lld", &D.n, &D.nClim, &a, &b) != 4) return;
    D.t0 = a * 1e-4, D.dt = b * 1e-4, D.cols = D.img.width / D.GW;
    Image im = GenImageColor(D.UW, D.UH, BLACK);
    ImageFormat(&im, PIXELFORMAT_UNCOMPRESSED_GRAYSCALE);
    D.tex = LoadTextureFromImage(im);
    UnloadImage(im);
    SetTextureFilter(D.tex, TEXTURE_FILTER_BILINEAR);
    D.veil = LoadShaderFromMemory(GlslForPlatform(SKY_VS).c_str(), GlslForPlatform(MARSVEIL_FS).c_str());
    static const char* F[7] = {"axX", "axY", "axZ", "camP", "sunL", "opt", "heightMap"};
    for (int k = 0; k < 7; k++) D.l[k] = GetShaderLocation(D.veil, F[k]);
    D.devil = LoadShaderFromMemory(GlslForPlatform(SKY_VS).c_str(), GlslForPlatform(MARSDEVIL_FS).c_str());
    static const char* G[9] = {"base", "up", "size", "sunD", "proj", "fwd", "tint", "haze", "seed"};
    for (int k = 0; k < 9; k++) D.d[k] = GetShaderLocation(D.devil, G[k]);
    D.ok = true;
}
static void UnloadMarsDust() {
    if (!g_md.ok) return;
    UnloadImage(g_md.img), UnloadTexture(g_md.tex), UnloadShader(g_md.veil), UnloadShader(g_md.devil);
    g_md = {};
}
// 標高 0 での光学的厚さ（緯度・経度は度）
static double MarsDustAt(double lat, double lon) {
    const MarsDust& D = g_md;
    double x = (lon + 180) / 5, y = (90 - lat) / 5 - 0.5;   // 経度 −180° が最初のマスの中心
    int i = (int)std::floor(x), j = (int)std::floor(y);
    double fx = x - i, fy = y - j;
    auto at = [&](int jj, int ii) { return (double)D.g[std::max(0, std::min(D.GH - 1, jj))][((ii % D.GW) + D.GW) % D.GW]; };
    return (at(j, i) * (1 - fx) + at(j, i + 1) * fx) * (1 - fy) + (at(j + 1, i) * (1 - fx) + at(j + 1, i + 1) * fx) * fy;
}
static void MarsDustGrid(const App& app) {
    MarsDust& D = g_md;
    if (std::fabs(app.tDays - D.lastT) < 0.02) return;
    D.lastT = app.tDays;
    double q = (app.tDays - D.t0) / D.dt, w = std::max(0.0, std::min(1.0, std::min(q / 6 + 1, (D.n - 1 - q) / 6 + 1)));   // 期間の端は約 30 日でなじませる
    double cq = MarsLs(app) / 360 * D.nClim;
    q = std::max(0.0, std::min(D.n - 1.0, q));
    auto px = [&](int f, int j, int i) {
        int X = f % D.cols * D.GW + i, Y = f / D.cols * D.GH + j;
        double v = ((const unsigned char*)D.img.data)[(size_t)Y * D.img.width + X] / 255.0;
        return v * v * 14;
    };
    int a = (int)q, b = std::min(D.n - 1, a + 1), ca = (int)cq % D.nClim, cb = (ca + 1) % D.nClim;
    double f = q - a, cf = cq - std::floor(cq);
    for (int j = 0; j < D.GH; j++)
        for (int i = 0; i < D.GW; i++) {
            double v = 0;
            if (w > 0) v += w * (px(a, j, i) * (1 - f) + px(b, j, i) * f);
            if (w < 1) v += (1 - w) * (px(D.n + ca, j, i) * (1 - cf) + px(D.n + cb, j, i) * cf);
            D.g[j][i] = (float)v;
        }
    // 宇宙から見た時の画像: なめらかな重み（3 次の B スプライン）で細かくする
    static unsigned char out[MarsDust::UH][MarsDust::UW];
    auto wt = [](double x) { x = std::fabs(x); return x < 1 ? (4 - 6 * x * x + 3 * x * x * x) / 6 : x < 2 ? (2 - x) * (2 - x) * (2 - x) / 6 : 0.0; };
    for (int j = 0; j < D.UH; j++)
        for (int i = 0; i < D.UW; i++) {
            double x = (i + 0.5) / 2, y = (j + 0.5) / 2 - 0.5, s = 0;
            int x0 = (int)std::floor(x), y0 = (int)std::floor(y);
            for (int v = -1; v <= 2; v++)
                for (int u = -1; u <= 2; u++) s += wt(x - x0 - u) * wt(y - y0 - v) * D.g[std::max(0, std::min(D.GH - 1, y0 + v))][(x0 + u + D.GW) % D.GW];
            out[j][i] = (unsigned char)std::max(0.0, std::min(255.0, std::sqrt(s / 14) * 255 + 0.5));
        }
    UpdateTexture(D.tex, out);
}
// 毎フレーム、描く前に: カメラの辺りの塵の量に合わせて、火星の空気の値（SKY_ATM）を変える
static void UpdateMarsDust(App& app) {
    static const SkyAtmosphere BASE = SKY_ATM[1];
    SkyAtmosphere& a = SKY_ATM[1];
    g_marsStorm = 0;
    a = BASE;
    if (!g_md.ok || !app.B[B_MARS].active) return;
    const Body& m = app.B[B_MARS];
    V3 rel = app.cam.pos - m.pos;
    if (Len(rel) > m.d.radius * 400) return;
    MarsDustGrid(app);
    double in = InAir(app), alt = Len(rel) - m.d.radius;
    if (in <= 0 || alt > a.top * 1.5) return;
    double cs = std::cos(m.spin), sn = std::sin(m.spin);
    V3 X = m.ex * cs - m.ez * sn, Z = m.ex * sn + m.ez * cs, o = Norm(V3(Dot(rel, X), Dot(rel, m.pole), Dot(rel, Z)));
    double ground = m.terrain >= 0 ? TerrainKm(m, o) : 0;
    double tau = MarsDustAt(MapLatDeg(m.d, o), std::atan2(-o.z, o.x) / DEG) * std::exp(-ground / a.H);
    tau = 0.5 + (tau - 0.5) * in;   // 宇宙へ出る所で、宇宙からの見え方（いつもの塵の画の上に多い分を重ねる）へつなぐ
    double lo = std::max(0.25, std::min(1.0, tau / 0.5)), st = std::max(0.0, tau - 0.5);
    a.beta = {(float)(BASE.beta.x * lo), (float)(BASE.beta.y * lo), (float)(BASE.beta.z * lo)};
    a.ext = {(float)tau, (float)tau, (float)tau};
    a.dust = (float)(1 + st);
    g_marsStorm = (float)st;
}

// 宇宙から見た、いつもより多い塵。火星を描いた直後に重ねる
static void DrawMarsVeil(App& app, V3 rel) {
    MarsDust& D = g_md;
    if (!D.ok || GetRelativity(app).on) return;
    const Cam& c = app.cam;
    const Body& b = app.B[B_MARS];
    double R = b.d.radius, dist = Len(rel), k = 1 / (1 - b.d.flattening);
    if (dist > R * 400 || b.map < 0) return;
    double alt = SurfaceDist(b, c.pos), wt = 1 - std::exp(-std::max(0.0, alt) / 11.1);
    if (wt < 0.02) return;
    double cs = std::cos(b.spin), sn = std::sin(b.spin);
    V3 X = b.ex * cs - b.ez * sn, Z = b.ex * sn + b.ez * cs, P = rel * -1;
    Vector3 fx = ToF(X), fy = ToF(b.pole), fz = ToF(Z);
    float cp[4] = {(float)(Dot(P, X) / R), (float)(Dot(P, b.pole) / R * k), (float)(Dot(P, Z) / R), (float)k};
    V3 L = Norm(app.B[B_SUN].pos - b.pos);
    Vector3 sl = ToF(V3(Dot(L, X), Dot(L, b.pole), Dot(L, Z)));
    const App::BodyMap& m = app.maps[b.map];
    float opt[4] = {(float)R, 11.1f, (float)wt, m.height ? (m.wide ? 2.0f : 1.0f) : 0.0f};
    SetPassProjection(c, 1.0, 1e6);
    rlDisableDepthTest();
    rlDisableBackfaceCulling();
    const Shader& s = D.veil;
    BeginShaderMode(s);
    SetShaderValue(s, D.l[0], &fx, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, D.l[1], &fy, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, D.l[2], &fz, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, D.l[3], cp, SHADER_UNIFORM_VEC4);
    SetShaderValue(s, D.l[4], &sl, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, D.l[5], opt, SHADER_UNIFORM_VEC4);
    SetShaderValueTexture(s, D.l[6], m.data);
    rlSetTexture(D.tex.id);
    DrawSkySphere();
    rlSetTexture(0);
    EndShaderMode();
    rlDrawRenderBatchActive();
    rlEnableDepthTest();
    rlEnableBackfaceCulling();
}

static double DevilHash(int a, int b, int c, int d) {
    unsigned h = (unsigned)a * 73856093u ^ (unsigned)b * 19349663u ^ (unsigned)c * 83492791u ^ (unsigned)d * 2654435761u;
    h ^= h >> 16, h *= 0x7feb352du, h ^= h >> 15, h *= 0x846ca68bu, h ^= h >> 16;
    return h / 4294967296.0;
}
// つむじ風: 春と夏の昼、カメラの周り約 14 km。数の目安は 1 km² に 1 日 1 つほど（ESA）、直径は 10〜300 m のべき分布
// （指数 −5/3。arXiv:2507.03643）、高さは直径の 5 倍の目安
static void DrawMarsDevils(App& app, double n, double f, double s) {
    MarsDust& D = g_md;
    if (!D.ok || GetRelativity(app).on) return;
    const Cam& c = app.cam;
    const Body& b = app.B[B_MARS];
    double alt = SurfaceDist(b, c.pos);
    if (alt > 25) return;
    double cs = std::cos(b.spin), sn = std::sin(b.spin), R = b.d.radius;
    V3 X = b.ex * cs - b.ez * sn, Z = b.ex * sn + b.ez * cs, rel = c.pos - b.pos;
    auto toObj = [&](V3 v) { return V3(Dot(v, X), Dot(v, b.pole), Dot(v, Z)); };
    V3 o = Norm(toObj(rel)), L = Norm(app.B[B_SUN].pos - b.pos), Lo = toObj(L);
    double lat = std::asin(o.y), lon = std::atan2(-o.z, o.x), Ls = MarsLs(app) * DEG;
    double lst = std::fmod(12 + (lon - std::atan2(-Lo.z, Lo.x)) / PI * 12 + 48, 24.0);
    double season = std::max(0.0, std::min(1.0, 0.25 + 1.2 * std::sin(Ls) * (lat > 0 ? 1 : -1) * std::min(1.0, std::fabs(lat) / 0.35) + (1 - std::min(1.0, std::fabs(lat) / 0.35)) * 0.4));
    double dens = 0.03 * season * std::exp(-(lst - 13) * (lst - 13) / 6.5) * (lst > 9 && lst < 17.5 ? 1 : 0) * std::max(0.0, std::min(1.0, (75 - std::fabs(lat) / DEG) / 8)) * std::exp(-1.5 * g_marsStorm);
    if (dens < 1e-3) return;
    const double cell = 4.0, slot = 1500.0 / 86400;
    int cj = (int)std::floor(lat * R / cell);
    struct Q { V3 p, up; double dist, dia, h, life; float seed; };
    std::vector<Q> v;
    for (int dj = -4; dj <= 4; dj++) {
        int j = cj + dj;
        double la0 = (j + 0.5) * cell / R, cw = std::max(0.1, std::cos(la0));
        int ci = (int)std::floor(lon * R * cw / cell);
        for (int di = -4; di <= 4; di++) {
            int i = ci + di;
            double ph = app.tDays / slot + DevilHash(i, j, 7, 1), k0 = std::floor(ph), fr = ph - k0;
            int k = (int)k0;
            if (DevilHash(i, j, k, 2) > dens * cell * cell) continue;
            double w = std::sin(PI * fr);
            w = std::min(1.0, w * 2.2);
            double u = DevilHash(i, j, k, 3), dia = std::pow(std::pow(10.0, -2 / 3.0) + u * (std::pow(300.0, -2 / 3.0) - std::pow(10.0, -2 / 3.0)), -1.5) / 1000;
            double wind = 2 * PI * DevilHash(j / 8, i / 8, k / 57, 4), run = (fr - 0.5) * slot * 86400 * 0.005;
            double y = (j + DevilHash(i, j, k, 5)) * cell + run * std::sin(wind), x = (i + DevilHash(i, j, k, 6)) * cell + run * std::cos(wind);
            double la = y / R, lo = x / (R * cw);
            V3 od(std::cos(la) * std::cos(lo), std::sin(la), -std::cos(la) * std::sin(lo)), wd = X * od.x + b.pole * od.y + Z * od.z;
            V3 p = b.pos + wd * SurfaceRadius(b, wd) - c.pos;
            double dd = Len(p);
            if (dd < 0.03 || dd > 16) continue;
            v.push_back({p, wd, dd, dia, std::max(0.06, dia * 5), w, (float)(DevilHash(i, j, k, 8) * 50)});
        }
    }
    if (v.empty()) return;
    std::sort(v.begin(), v.end(), [](const Q& a, const Q& b) { return a.dist > b.dist; });
    double sunEl = Dot(Norm(rel), L);
    Vector3 sd = ToF(L), fw = ToF(c.fwd);
    float pj[4] = {(float)n, (float)f, (float)s, (float)std::fmod(app.tDays * 86400, 3600.0)}, light = (float)std::max(0.0, std::min(1.0, 0.25 + sunEl * 1.1));
    Vector3 tint = {0.98f * light, 0.76f * light, 0.55f * light};
    SetPassProjection(c, 0.001, 100);
    rlDisableBackfaceCulling();
    rlDisableDepthMask();
    const Shader& sh = D.devil;
    BeginShaderMode(sh);
    SetShaderValue(sh, D.d[3], &sd, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, D.d[4], pj, SHADER_UNIFORM_VEC4);
    SetShaderValue(sh, D.d[5], &fw, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, D.d[6], &tint, SHADER_UNIFORM_VEC3);
    for (const Q& q : v) {
        Vector3 bs = ToF(q.p), up = ToF(q.up);
        float sz[4] = {(float)(q.dia / 2), (float)q.h, (float)q.life, 0}, hz = (float)std::exp(-(0.03 + g_marsStorm) / 11.1 * q.dist);
        SetShaderValue(sh, D.d[0], &bs, SHADER_UNIFORM_VEC3);
        SetShaderValue(sh, D.d[1], &up, SHADER_UNIFORM_VEC3);
        SetShaderValue(sh, D.d[2], sz, SHADER_UNIFORM_VEC4);
        SetShaderValue(sh, D.d[7], &hz, SHADER_UNIFORM_FLOAT);
        SetShaderValue(sh, D.d[8], &q.seed, SHADER_UNIFORM_FLOAT);
        V3 side = Norm(Cross(q.p, q.up)) * (q.dia * 1.6), top = q.up * (q.h * 1.05), bot = q.p - q.up * (q.h * 0.02);
        rlBegin(RL_QUADS);
        rlColor4ub(255, 255, 255, 255);
        for (V3 p : {bot - side, bot + side, bot + side + top, bot - side + top}) rlVertex3f((float)p.x, (float)p.y, (float)p.z);
        rlEnd();
        rlDrawRenderBatchActive();
    }
    EndShaderMode();
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    rlEnableBackfaceCulling();
}
