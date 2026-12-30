// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 黄道光（惑星の間の塵が散らす日光）と、地球の大気光（夜の上空の光の層）。
// main.cpp の一部で、render3d.h が読み込む（単体ではコンパイルしない）
//
// 明るさはどちらも観測値（1 平方度あたり 10 等星の数 S10。1 S10 = 27.78 等/平方秒角）で持ち、天の川と同じ物差しで画面の
// 明るさにする: 天の川の画像の白（銀河中心の近くの一番明るい所）を 20.5 等/平方秒角（目安）とし、階調も同じ 1/1.5 乗。
// 天の川の画像と同じく、空の一番暗い所の光を引いて背景を黒く保つ。
// 大気光の縁は天の川の何倍も明るく、同じ物差しでは白く飛んで層の形が消えるので、縁に露出を合わせた写真のように暗く、明るさに
// 比例させて描く
// 太陽が見えている所では、まぶしくて見えないので描かない（天体の影・夜の側でだけ見える）

static const double GLOW_WHITE_S10 = 820;   // 20.5 等/平方秒角

// 黄道光の明るさ（V 等級/平方秒角。地球の軌道から見た値）。行: 太陽からの黄経の差、列: 黄緯。
// STScI の Exposure Time Calculator の表（Leinert ほか 1998 の表 17 から）。0 は太陽に近く表に無い所
static const double ZODI_LON[] = {0, 5, 10, 15, 20, 25, 30, 35, 40, 45, 50, 60, 75, 90, 105, 120, 135, 150, 165, 180};
static const double ZODI_LAT[] = {0, 5, 10, 15, 20, 25, 30, 35, 45, 50, 60, 75, 90};
static const double ZODI_V[20][13] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 22.0708, 22.5136, 22.9538, 23.2298},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 22.0816, 22.5136, 22.9538, 23.2298},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 22.1033, 22.5210, 22.9538, 23.2298},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 22.1454, 22.5360, 22.9538, 23.2298},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 22.2004, 22.5743, 22.9649, 23.2298},
    {0, 0, 0, 0, 0, 0, 0, 0, 22.0808, 22.2586, 22.6141, 22.9762, 23.2298},
    {0, 0, 0, 0, 0, 0, 0, 0, 22.1578, 22.3237, 22.6554, 23.0107, 23.2298},
    {0, 0, 0, 0, 0, 0, 0, 21.9203, 22.2350, 22.3924, 22.7071, 23.0224, 23.2298},
    {0, 0, 0, 0, 0, 0, 21.8257, 22.0287, 22.3181, 22.4628, 22.7522, 23.0343, 23.2298},
    {0, 0, 21.0810, 21.3356, 21.5717, 21.7872, 21.9545, 22.1379, 22.3948, 22.5232, 22.7801, 23.0707, 23.2298},
    {20.8432, 21.0663, 21.3194, 21.5397, 21.7408, 21.9486, 22.0833, 22.2472, 22.4715, 22.5837, 22.8080, 23.1071, 23.2298},
    {21.1844, 21.3356, 21.5842, 21.7872, 21.9859, 22.1525, 22.2937, 22.4437, 22.6304, 22.7237, 22.9104, 23.1212, 23.2298},
    {21.6258, 21.6965, 21.8737, 22.0611, 22.2180, 22.3621, 22.4989, 22.6319, 22.7801, 22.8542, 23.0024, 23.1607, 23.2298},
    {21.9155, 21.9768, 22.0660, 22.2350, 22.3948, 22.5284, 22.6470, 22.7699, 22.9104, 22.9807, 23.1212, 23.2016, 23.2298},
    {22.1315, 22.1419, 22.2124, 22.3686, 22.5136, 22.6387, 22.7614, 22.8912, 22.9990, 23.0529, 23.1607, 23.2298, 23.2298},
    {22.2639, 22.2757, 22.3305, 22.4844, 22.5980, 22.7071, 22.8186, 22.9646, 23.0707, 23.1237, 23.2298, 23.2736, 23.2298},
    {22.3181, 22.3243, 22.3948, 22.5284, 22.6304, 22.7339, 22.8483, 22.9224, 23.0707, 23.1237, 23.2298, 23.2885, 23.2298},
    {22.3181, 22.3243, 22.4014, 22.5210, 22.6060, 22.6896, 22.7801, 22.8639, 22.9990, 23.0665, 23.2016, 23.3037, 23.2298},
    {22.2180, 22.2407, 22.3181, 22.4014, 22.4989, 22.5743, 22.6554, 22.7435, 22.9104, 22.9938, 23.1607, 23.3037, 23.2298},
    {22.0418, 22.1315, 22.2236, 22.3243, 22.4216, 22.5210, 22.6304, 22.7348, 22.8998, 22.9823, 23.1473, 23.3037, 23.2298}};

static double S10FromV(double v) { return std::pow(10.0, (27.78 - v) / 2.5); }
static const double ZODI_POLE_S10 = S10FromV(23.2298);

// 太陽の近く（表の無い所）の明るさ S10: 黄道上は離角 deg の −2.337 乗（STEREO の観測、Stenborg ほか 2018。1 S10 = 4.5e-16 太陽面）、
// 垂直な向きは −2.55 乗（SOHO の観測、Lamy ほか 2022）で、等しい明るさの線が黄道に沿って伸びた形になる。垂直の伸びの比 K と
// 形の指数 P は、離角 50° のあたりで上の表につながるように決めた。シェーダ ZODI_FS の innerS10 と同じ式
static double ZodiInnerS10(double x, double y, double z) {   // x: 太陽の向き, z: 塵の面に垂直
    double r = std::max(std::hypot(y, z), 1e-6), e = std::max(std::atan2(r, x) / DEG, 0.27);
    double K = 1.62 * std::pow(e / 50, 0.091), P = 1.25;
    double q = std::pow(std::pow(std::fabs(y) / r, P) + std::pow(K * std::fabs(z) / r, P), 1 / P);
    return 5.4547e6 * std::pow(e * q, -2.337);
}
// 太陽の近くの式に一定の明るさ 150 を足した基準（離角 100〜160° で式の分を消す）。テクスチャにはこれとの比を入れる（比は
// なめらかに変わるので粗い表で足りる）。シェーダ ZODI_FS と同じ式
static double ZodiBaseLn(double x, double y, double z) {
    double e = std::atan2(std::hypot(y, z), x) / DEG, w = std::max(0.0, std::min(1.0, (160 - e) / 60));
    return std::log(150 + ZodiInnerS10(x, y, z) * w * w * (3 - 2 * w));
}

// 地球の軌道から見た明るさと基準（上の式）の比の対数。表の点の比を補間する（表の無い所は式のまま）。lon・lat は度
static double ZodiTableRatio(double lon, double lat) {
    lon = std::fabs(lon), lat = std::fabs(lat);
    int i = 0, j = 0;
    while (i < 18 && lon > ZODI_LON[i + 1]) i++;
    while (j < 11 && lat > ZODI_LAT[j + 1]) j++;
    double u = (lon - ZODI_LON[i]) / (ZODI_LON[i + 1] - ZODI_LON[i]), v = (lat - ZODI_LAT[j]) / (ZODI_LAT[j + 1] - ZODI_LAT[j]);
    auto at = [&](int a, int b) {
        double lo = ZODI_LON[a] * DEG, la = ZODI_LAT[b] * DEG;
        if (ZODI_V[a][b] <= 0) {   // 表に無い所は式の値になる比
            if (a == 0 && b == 0) return 0.0;
            double in = ZodiInnerS10(std::cos(la) * std::cos(lo), std::cos(la) * std::sin(lo), std::sin(la));
            return std::log(in / (in + 150));
        }
        return std::log(S10FromV(ZODI_V[a][b])) - ZodiBaseLn(std::cos(la) * std::cos(lo), std::cos(la) * std::sin(lo), std::sin(la));
    };
    return (at(i, j) * (1 - u) + at(i + 1, j) * u) * (1 - v) + (at(i, j + 1) * (1 - u) + at(i + 1, j + 1) * u) * v;
}

// 塵の雲の模型で、位置 o（塵の面を z = 0 とする、太陽からの位置 AU）から向き d に見える明るさ（単位は任意）。表は地球の軌道の
// 値なので、ほかの場所では「模型のその場所 / 模型の地球の軌道」を掛ける。塵の濃さは太陽からの距離の −1.3 乗、面から離れると
// exp(−2.1 |sin β|)（ヘリオス探査機。Leinert ほか 1981）、3.3 AU より外は無いとする（パイオニア 10 号が見えなくなった所。目安）。
// 散らす向きは Hong 1985 の式
static double ZodiModel(V3 o, V3 d) {
    auto hg = [](double g, double c) { double q = 1 + g * g - 2 * g * c; return (1 - g * g) / (q * std::sqrt(q)); };
    double b = Dot(o, d), q = 3.3 * 3.3 - (Dot(o, o) - b * b);
    if (q <= 0) return 0;
    double t1 = -b + std::sqrt(q), t0 = std::max(0.0, -b - std::sqrt(q)), sum = 0;
    if (t1 <= t0) return 0;
    // 太陽に一番近い所のまわりを細かく刻む（視線の角度で等分する）
    double p = std::max(std::sqrt(std::max(Dot(o, o) - b * b, 0.0)), 1e-3), a0 = std::atan((t0 + b) / p), a1 = std::atan((t1 + b) / p);
    const int N = 40;
    for (int k = 0; k < N; k++) {
        double a = a0 + (a1 - a0) * (k + 0.5) / N, ca = std::cos(a);
        V3 x = o + d * (p * std::tan(a) - b);
        double r = Len(x), c = Dot(x, d) / r;   // 太陽からの光の向きと、見ている側へ散る向き（−d）の角度の余弦は −c
        double dens = std::pow(r, -1.3) * std::exp(-2.1 * std::fabs(x.z) / r) * std::min(1.0, (3.3 - r) / 0.3);
        sum += dens / (r * r) * (0.665 * hg(0.70, -c) + 0.330 * hg(-0.20, -c) + 0.005 * hg(-0.81, -c)) * p / (ca * ca);
    }
    return sum * (a1 - a0) / N;
}

static const int ZODI_N = 73, ZODI_M = 73;   // 黄経 0〜180°・緯度 −90〜90° を 2.5° ごと
static const float ZODI_SPAN = 8;            // テクスチャの 0〜255 が表す ln の幅

// 太陽がほかの天体に隠れている度合い（0: 日なた、1: 影の中・夜の地上）。目が暗い空に慣れているか
static double DarkAdapted(const App& app) {
    const Cam& c = app.cam;
    V3 sun = Norm(app.B[B_SUN].pos - c.pos);
    for (size_t i = 1; i < app.B.size(); i++) {   // 地表の近くでは、太陽が地平線の下にあるか（窪地では基準の球の中に入るので）
        const Body& b = app.B[i];
        if (b.d.probe >= 0 || b.d.lander >= 0 || b.d.apollo >= 0 || !b.active) continue;
        V3 rel = c.pos - b.pos;
        double r = Len(rel), R = b.d.radius;
        if (r > R * 1.02) continue;
        if (Dot(rel, sun) / r < -std::sqrt(std::max(0.0, 1 - R * R / (r * r))) - 0.01) return 1;
    }
    double s = std::max(0.0, std::min(1.0, (SunCover(app, c.pos) - 0.97) / 0.03));
    return s * s * (3 - 2 * s);
}
// 空の淡い光が見える割合（暗さへの慣れと、大気の中では空の明るさ。天の川の絵と同じ、4.5〜7 等の星が見える空から）
static double FaintSkyVisible(const App& app) {
    double lim = std::max(0.0, std::min(1.0, (LimitingMag(app) - 4.5) / 2.5));
    return lim > 0 ? lim * DarkAdapted(app) : 0;
}

// 月の夜側を照らす地球の光（地球照）。黄道光の 100 倍ほど明るいので、黄道光が見える暗さでは月の夜側も見える。明るさは月から
// 見た地球の満ち欠けの割合に比例させる。日なたの部分との差（実際は約 1 万倍）は画面では出せないので、見分けられる明るさ（目安）
static void EarthLight(const App& app, float out[4]) {
    V3 e = app.B[B_EARTH].pos - app.B[B_MOON].pos, s = app.B[B_SUN].pos - app.B[B_EARTH].pos;
    V3 u = Norm(e);
    out[0] = (float)u.x, out[1] = (float)u.y, out[2] = (float)u.z;
    double phase = 0.5 - 0.5 * Dot(u, Norm(s)), sunlit = 1 - SunCover(app, app.B[B_EARTH].pos);
    // 黄道光より明るく見えるように、宇宙から遠くの月を見る時は強める（地上からは空気で弱まるので強めない）
    // 強さは月からの距離 2.5 万〜10 万 km の間と、大気の上の端でなめらかに移す
    double x = std::log(std::max(1.0, Len(app.cam.pos - app.B[B_MOON].pos)) / 2.5e4) / std::log(4.0);
    x = std::max(0.0, std::min(1.0, x));
    double k = 0.9 + 1.1 * x * x * (3 - 2 * x) * (1 - InAir(app));
    // 月が太陽を隠し、月のまわりにコロナが見える時（皆既日食）: 地球照はコロナの内側よりずっと暗いので、月は暗い円盤に見える。
    // 月がコロナ（太陽の半径の 4 倍ほどまで）もすっかり隠す時（月のすぐそばの夜側）は、いつもの明るさ
    double cover = CamSunCover(app);
    if (cover > 0) {
        V3 ds = app.B[B_SUN].pos - app.cam.pos, dm = app.B[B_MOON].pos - app.cam.pos;
        double rs = std::asin(std::min(1.0, app.B[B_SUN].d.radius / Len(ds))), rm = std::asin(std::min(1.0, app.B[B_MOON].d.radius / Len(dm)));
        double out4 = (AngleBetween(ds, dm) + 4 * rs - rm) / rs;   // コロナの外の端が月の縁から出ている量（太陽の半径 = 1）
        k *= 1 - std::min(1.0, cover / 0.3) * std::max(0.0, std::min(1.0, out4));
    }
    out[3] = (float)(k * phase * sunlit * app.faintSky);
}

static void LoadSkyGlow(App& app) {
    app.zodiShader = LoadShaderFromMemory(GlslForPlatform(SKY_VS).c_str(), GlslForPlatform(ZODI_FS).c_str());
    app.airglowShader = LoadShaderFromMemory(GlslForPlatform(SKY_VS).c_str(), GlslForPlatform(AIRGLOW_FS).c_str());
    static const char* Z[] = {"axX", "axY", "axZ", "level", "airUp", "airExt", "hide", "adapt"};
    for (int k = 0; k < 8; k++) app.locZodi[k] = GetShaderLocation(app.zodiShader, Z[k]);
    static const char* A[] = {"camP", "pole", "sunP", "level", "airUp", "airExt"};
    for (int k = 0; k < 6; k++) app.locAirglow[k] = GetShaderLocation(app.airglowShader, A[k]);
    std::vector<unsigned char> zero(ZODI_N * ZODI_M, 0);
    Image img = {zero.data(), ZODI_N, ZODI_M, 1, PIXELFORMAT_UNCOMPRESSED_GRAYSCALE};
    app.zodiTex = LoadTextureFromImage(img);
    SetTextureFilter(app.zodiTex, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(app.zodiTex, TEXTURE_WRAP_CLAMP);
}
static void UnloadSkyGlow(App& app) {
    UnloadShader(app.zodiShader);
    UnloadShader(app.airglowShader);
    UnloadTexture(app.zodiTex);
}

// カメラを囲む球（今のシェーダと投影で描く）
static void DrawSkySphere() {
    const int NU = 48, NV = 24;
    const double R = 1e5;
    rlBegin(RL_QUADS);
    rlColor4ub(255, 255, 255, 255);
    auto vtx = [&](int i, int j) {
        double lo = 2 * PI * i / NU, la = PI * (0.5 - (double)j / NV);
        rlTexCoord2f(0, 0);
        rlVertex3f((float)(std::cos(la) * std::cos(lo) * R), (float)(std::sin(la) * R), (float)(std::cos(la) * std::sin(lo) * R));
    };
    for (int j = 0; j < NV; j++)
        for (int i = 0; i < NU; i++) {
            vtx(i, j); vtx(i, j + 1); vtx(i + 1, j + 1); vtx(i + 1, j);
        }
    rlEnd();
}

// カメラのいる大気で光が弱まる強さ（真上の向きと、天頂方向の光学的厚さ。大気の外では 0）
static void SetGlowAir(const App& app, const Shader& sh, int locUp, int locExt) {
    double density = 0, sunEl;
    V3 up(0, 1, 0);
    const SkyAtmosphere* a = CameraAtmosphere(app, &density, &up, &sunEl);
    Vector3 u = ToF(up), e = {0, 0, 0};
    if (a) e = {(float)(a->ext.x * density), (float)(a->ext.y * density), (float)(a->ext.z * density)};
    SetShaderValue(sh, locUp, &u, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, locExt, &e, SHADER_UNIFORM_VEC3);
}

// 塵の雲の対称面に垂直な向き: 昇交点黄経 87°・傾き 3.0°（ヘリオス探査機。Leinert ほか 1980）
static V3 ZodiPlane() {
    const double om = 87 * DEG, inc = 3 * DEG;
    return EclToRender(std::sin(om) * std::sin(inc), -std::cos(om) * std::sin(inc), std::cos(inc));
}
static bool ZodiInRange(V3 pos) { double r = Len(pos); return r <= 6 && r >= 0.02; }   // pos: 太陽からの位置 AU

// 黄道光の明るさの表。一度に計算すると画面が止まるので、日なたにいる間から数コマに分けて計算しておき、できあがったら替える。
// 0.4% 動いたら計算し直す（その間は前の表で描く。差は目に見えない）
struct ZodiTable {
    V3 pos{1e9, 0, 0};      // 今の表の位置（太陽から、AU）
    float level = 0;        // 比の対数の最大
    V3 jobPos;
    int row = -1;           // 計算中の行（−1: 計算していない）
    std::vector<double> ln = std::vector<double>(ZODI_N * ZODI_M), ref = std::vector<double>(ZODI_N * ZODI_M);   // ref: 模型の地球の軌道での値
    int refRows = 0;

    bool Fresh(V3 p) const { return Len(p - pos) <= 0.004 * Len(p); }
    bool Usable(V3 p) const { return Len(p - pos) <= 0.05 * Len(p); }
    void Row(int j) {
        V3 n = ZodiPlane(), X = Norm(jobPos * -1), Y = Norm(Cross(n, X)), Z = Cross(X, Y);
        // 塵の面を基準にした座標（z は面からの高さ）
        V3 nx = Norm(X - n * Dot(X, n)), ny = Cross(n, nx);
        auto cloud = [&](V3 v) { return V3(Dot(v, nx), Dot(v, ny), Dot(v, n)); };
        V3 o = cloud(jobPos);
        for (int i = 0; i < ZODI_N; i++) {
            double lo = 180.0 * i / (ZODI_N - 1), la = 180.0 * j / (ZODI_M - 1) - 90;
            double e = std::acos(std::max(-1.0, std::min(1.0, std::cos(la * DEG) * std::cos(lo * DEG)))) / DEG;
            if (e < 1.5) lo = 1.5, la = 0;   // 太陽のすぐ近くは比が決まらない
            V3 d(std::cos(la * DEG) * std::cos(lo * DEG), std::cos(la * DEG) * std::sin(lo * DEG), std::sin(la * DEG));
            double& rf = ref[j * ZODI_N + i];
            if (j >= refRows) rf = ZodiTableRatio(lo, la) - std::log(ZodiModel(V3(-1, 0, 0), d));
            ln[j * ZODI_N + i] = rf + std::log(std::max(ZodiModel(o, cloud(X * d.x + Y * d.y + Z * d.z)), 1e-12));
        }
        refRows = std::max(refRows, j + 1);
    }
    // sec: このコマで使ってよい秒数
    void Update(App& app, V3 p, double sec) {
        if (row < 0) {
            if (Fresh(p)) return;
            jobPos = p, row = 0;
        } else if (Len(p - jobPos) > 0.05 * Len(p)) {
            jobPos = p, row = 0;   // 計算の間に大きく動いた
        }
        for (double t0 = GetTime(); row < ZODI_M; ) {
            Row(row++);
            if (GetTime() - t0 > sec) break;
        }
        if (row < ZODI_M) return;
        double top = *std::max_element(ln.begin(), ln.end());
        std::vector<unsigned char> px(ln.size());
        for (size_t k = 0; k < ln.size(); k++)
            px[k] = (unsigned char)std::max(0.0, std::min(255.0, 255 * (1 + (ln[k] - top) / ZODI_SPAN) + 0.5));
        rlDrawRenderBatchActive();
        UpdateTexture(app.zodiTex, px.data());
        level = (float)top, pos = jobPos, row = -1;
    }
};
static ZodiTable g_zodi;

// 空の淡い光の見える割合を、目が暗さに慣れるように時間をかけて変える（影に入る時は 5 秒、出る時は 3 秒。実際は何分もかかるので
// 目安）。太陽が隠れるのは一瞬なので、そのままでは画面の明るさが急に変わる。ワープ・共有リンク・旅の場面の切り替えのように
// 別の場所へ飛んだ時はすぐ合わせる（速く飛んでいるだけの時は、前のコマと同じくらい動くので当たらない）
static void UpdateFaintSky(App& app, double dt) {
    static V3 last(1e300, 0, 0);
    static double lastMove = 0, t = 0;   // t: 0〜1。画面にはなめらかな曲線にして渡す
    double move = Len(app.cam.pos - last), target = FaintSkyVisible(app);
    bool cut = !(move <= std::max(100.0, lastMove * 10));
    last = app.cam.pos, lastMove = move;
    V3 pos = (app.cam.pos - app.B[B_SUN].pos) * (1 / AU_KM);
    if (app.showMilkyWay && ZodiInRange(pos)) {
        g_zodi.Update(app, pos, cut && target >= 0.01 ? 1e9 : 0.0015);
        if (!g_zodi.Usable(pos)) target = 0;   // 表ができてから明るくする
    }
    // 曲線の逆: 目標の割合になる t
    double goal = 0.5 - std::sin(std::asin(1 - 2 * std::max(0.0, std::min(1.0, target))) / 3);
    if (cut) t = goal;
    else t = goal > t ? std::min(goal, t + dt / 5) : std::max(goal, t - dt / 3);
    app.faintSky = (float)(t == goal ? target : t * t * (3 - 2 * t));
}

// 黄道光の露出（1: 天の川と同じ物差し）。太陽のすぐ近くの黄道光は天の川の何百倍も明るく、同じ物差しでは一面が頭打ちの灰色に
// なる。太陽を隠す天体の縁のすぐ上に見える一番明るい所に目が慣れるとして、それが離角 30° の明るさを超える分だけ暗くする
// （30° は見た目で決めた目安。太陽が縁から 30° より奥にあれば 1）。濃い大気の中では縁の近くの光が空気で弱まるので、変えない
static double ZodiExposure(const App& app) {
    V3 ds = app.B[B_SUN].pos - app.cam.pos;
    double depth = 0;   // 太陽が天体の縁からどれだけ奥にあるか（度）
    for (size_t i = 1; i < app.B.size(); i++) {
        const Body& b = app.B[i];
        if (b.d.probe >= 0 || b.d.lander >= 0 || b.d.apollo >= 0 || !b.active) continue;
        V3 db = b.pos - app.cam.pos;
        double L = Len(db);
        if (L >= Len(ds)) continue;
        depth = std::max(depth, (std::asin(std::min(1.0, b.d.radius / L)) - AngleBetween(ds, db)) / DEG);
    }
    double k = std::min(1.0, std::pow(std::max(depth, 0.27) / 30, 2.337));   // ZodiInnerS10 と同じ指数
    double density = 0, sunEl;
    V3 up;
    CameraAtmosphere(app, &density, &up, &sunEl);
    double thin = std::max(0.0, std::min(1.0, std::log(std::max(density, 1e-9) / 0.1) / std::log(0.1)));   // 地球では高度 20 km で 0、39 km で 1
    return std::pow(k, thin * thin * (3 - 2 * thin));
}

// 黄道光。天の川の次、星より前に描く
static void DrawZodiacalLight(App& app) {
    if (!app.showMilkyWay || !app.zodiShader.id || GetRelativity(app).on) return;
    const Cam& c = app.cam;
    V3 pos = (c.pos - app.B[B_SUN].pos) * (1 / AU_KM);
    if (!ZodiInRange(pos) || !g_zodi.Usable(pos)) return;
    double vis = app.faintSky;
    if (vis < 0.01) return;
    V3 n = ZodiPlane(), X = Norm(pos * -1), Y = Norm(Cross(n, X)), Z = Cross(X, Y);   // X: 太陽の向き
    float level = g_zodi.level;
    if (level < -5) return;
    SetPassProjection(c, 1.0, 1e6);
    rlDisableDepthTest();
    rlDisableBackfaceCulling();
    BeginBlendMode(BLEND_ADD_COLORS);
    BeginShaderMode(app.zodiShader);
    Vector3 ax[3] = {ToF(X), ToF(Y), ToF(Z)};
    for (int k = 0; k < 3; k++) SetShaderValue(app.zodiShader, app.locZodi[k], &ax[k], SHADER_UNIFORM_VEC3);
    // 引く光: 地球の軌道から見た黄道の極の明るさ（空の一番暗い所）
    float lv[4] = {level, ZODI_SPAN, (float)ZODI_POLE_S10, (float)vis};
    SetShaderValue(app.zodiShader, app.locZodi[3], lv, SHADER_UNIFORM_VEC4);
    SetGlowAir(app, app.zodiShader, app.locZodi[4], app.locZodi[5]);
    float adapt = (float)ZodiExposure(app);
    SetShaderValue(app.zodiShader, app.locZodi[7], &adapt, SHADER_UNIFORM_FLOAT);
    float hide[4] = {0, 1, 0, 2};   // 一番大きく見える天体（谷や扁平で低い所の分、半径を 2% 小さく見る）
    double big = 0.05;
    for (size_t i = 1; i < app.B.size(); i++) {
        const Body& b = app.B[i];
        if (b.d.probe >= 0 || b.d.lander >= 0 || !b.active || (b.d.kind != KIND_ROCKY && b.d.kind != KIND_EARTH)) continue;
        V3 q = CamRel(c, b.pos);
        double k = b.d.radius * 0.98 * (1 - b.d.flattening) / Len(q);
        if (k <= big || k >= 1 || b.d.radius < 300) continue;
        big = k;
        V3 u = Norm(q);
        hide[0] = (float)u.x, hide[1] = (float)u.y, hide[2] = (float)u.z, hide[3] = (float)std::sqrt(1 - k * k);
    }
    SetShaderValue(app.zodiShader, app.locZodi[6], hide, SHADER_UNIFORM_VEC4);
    rlSetTexture(app.zodiTex.id);
    DrawSkySphere();
    rlSetTexture(0);
    EndShaderMode();
    EndBlendMode();
    rlEnableBackfaceCulling();
    rlEnableDepthTest();
}

// 地球の大気光。層より上からは地球を描いた直後（天体より手前の分は計算で除く）、下からは星の後・地球の前に描く。大気光は、地平線の
// 近くの見え方が一度に変わらないように、下の 15 km の間は両方を描いて移す
static const double AIRGLOW_SWITCH_KM = 60;
static void DrawAirglow(App& app, bool afterEarth) {
    const Cam& c = app.cam;
    const Body& b = app.B[B_EARTH];
    if (!app.airglowShader.id || !b.active || GetRelativity(app).on) return;
    V3 rel = CamRel(c, b.pos) * -1;
    double r = Len(rel), R = b.d.radius;
    const double up = ApolloSmooth((r - SurfaceRadius(b, Norm(rel)) - (AIRGLOW_SWITCH_KM - 15)) / 15), share = afterEarth ? up : 1 - up;
    if (share <= 0) return;
    double px = std::max(0.0, r - R) / c.focal;   // 縁での 1 画素の長さ km（およそ）
    if (px > 60) return;   // 層が 1 画素よりずっと薄い
    if (Dot(rel * (-1 / r), c.fwd) < 0 && r > R * 3) return;
    double vis = app.faintSky * std::min(1.0, (60 - px) / 20) * share;
    if (vis < (share < 1 ? 0.001 : 0.01)) return;
    // 楕円体を球にする座標（極の向きに a/b 倍）、単位 km
    double k = R / (R - 21.385);
    V3 o = rel + b.pole * (Dot(rel, b.pole) * (k - 1));
    Vector3 of = ToF(o), sd = ToF(Norm(app.B[B_SUN].pos - b.pos));
    float pole[4] = {(float)b.pole.x, (float)b.pole.y, (float)b.pole.z, (float)(k - 1)};
    float lv[4] = {(float)vis, (float)px, (float)R, afterEarth ? 1.0f : 0.0f};
    rlDrawRenderBatchActive();
    SetPassProjection(c, 1.0, 1e6);
    rlDisableDepthTest();
    rlDisableBackfaceCulling();
    BeginBlendMode(BLEND_ADD_COLORS);
    BeginShaderMode(app.airglowShader);
    SetShaderValue(app.airglowShader, app.locAirglow[0], &of, SHADER_UNIFORM_VEC3);
    SetShaderValue(app.airglowShader, app.locAirglow[1], pole, SHADER_UNIFORM_VEC4);
    SetShaderValue(app.airglowShader, app.locAirglow[2], &sd, SHADER_UNIFORM_VEC3);
    SetShaderValue(app.airglowShader, app.locAirglow[3], lv, SHADER_UNIFORM_VEC4);
    SetGlowAir(app, app.airglowShader, app.locAirglow[4], app.locAirglow[5]);
    DrawSkySphere();
    EndShaderMode();
    EndBlendMode();
    rlEnableBackfaceCulling();
    rlEnableDepthTest();
}
