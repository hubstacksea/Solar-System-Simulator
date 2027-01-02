// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// エンジン・天体・小天体の形・探査機の軌跡。
// main.cpp の一部で、main.cpp が決まった順に読み込む（単体ではコンパイルしない）

// ---------------------------------------------------------------- エンジン
struct Engine {
    const char* jp;
    const char* en;
    double accel;  // m/s^2
    double vmax;   // m/s
    int dialUnit;  // 0: km/h, 1: km/s, 2: c, 3: 光年/秒
    Color flame;
};
static const Engine ENGINES[] = {
    {"自動車", "Car", 3.0, 100.0 / 3.6, 0, {255, 160, 60, 255}},
    {"電車", "Train", 0.8, 130.0 / 3.6, 0, {255, 200, 90, 255}},
    {"高速電車", "Bullet train", 0.72, 320.0 / 3.6, 0, {255, 230, 120, 255}},
    {"音速", "Mach 1", 10.0, 343.0, 0, {200, 230, 255, 255}},
    {"ジェット機", "Jet", 15.0, 850.0, 0, {120, 180, 255, 255}},
    {"ロケットエンジン", "Rocket", 30.0, 50000.0, 1, {255, 120, 40, 255}},
    {"光速", "Light speed", 3.0e7, 299792458.0, 2, {180, 120, 255, 255}},
    // 遊び用の架空のエンジン: 1 秒に 1 光年（光の約 3,000 万倍）。約 2 秒で最高速度に
    {"超光速", "Hyperdrive", 9460730472580800.0 / 2, 9460730472580800.0, 3, {120, 220, 255, 255}},
};
static const int ENGINE_COUNT = sizeof(ENGINES) / sizeof(ENGINES[0]);

// ---------------------------------------------------------------- 天体
struct Body {
    BodyDef d;
    V3 pos;               // 太陽中心・描画座標 km
    V3 pole, ex, ez;      // 赤道座標系 (ex, pole, ez) 右手系
    V3 oN, oQ;            // 衛星軌道面の基底（JPL の軌道面の衛星は J2000 のもの。昇交点が歳差で回るので MoonBasis で求める）
    V3 oRef, oE1, oE2;    // JPL の軌道面の衛星: 基準面の極と、基準面の上の昇交点経度の基準（ICRF 赤道との交点）と 90° 先
    double spin = 0;
    double soi = 1e300;   // 基準系切替に使う影響圏半径
    double outer = 0;     // 描画上の最大半径（環を含む）
    std::vector<V3> orbit;  // 母天体相対の軌道点
    double orbitT = -1e9;   // 軌道線を計算した時刻（月と水星〜海王星）
    bool active = true;     // 探査機: その時刻に飛んでいるか（打ち上げ前・運用終了後は false で、表示しない）
    int shape = -1;         // 実際の形（g_shapes の番号。-1 は楕円体）
    int map = -1;           // 探査機の画像による地図（App::maps の番号。-1 はなし）
    int terrain = -1;       // 標高データ（g_terrain の番号。-1 はなし）
    double primeOffset = 0; // 自転角 0 の X 軸から IAU の基準（赤道と ICRF 赤道の昇交点）までの角度 rad
    V3 pole0, ex0, ez0;     // J2000 の自転軸と赤道の基底（地球は歳差でここから回す）
};

// ---------------------------------------------------------------- 彗星・小惑星の実際の形（assets/shapes.bin）
// 頂点は本体の座標系（X, 自転軸, Z）で、天体の半径を 1 とする。外側の表面までの半径の表で高度や衝突を求める
struct Shape {
    std::string name;
    std::vector<float> vert, norm;          // 頂点・法線（xyz の並び）
    std::vector<unsigned short> idx;
    int nlon = 0, nlat = 0;
    std::vector<float> rad;                 // [緯度][経度] km（緯度 -90〜90°、経度はモデルの x 軸から反時計回り）
    float rmax = 0;
    // 面を直に調べるための下ごしらえ（BuildShapeGrid）: 向き（緯度・経度の升）ごとの面の番号と、面ごとの中心と大きさ（半径）
    std::vector<uint32_t> cell, tri;
    std::vector<float> ball;
};
static std::vector<Shape> g_shapes;

// ---------------------------------------------------------------- 標高（地球・月・火星）
// シェーダに渡すのと同じ画像の値を持ち、頂点シェーダと同じ双線形補間で高さを求める（高度・衝突・地表に置く物に使う）。
// 地球は海面より下を 0（海面）にする
struct Terrain {
    int w = 0, h = 0;
    bool earth = false;              // 地球の高さコード（R）。他は上位・下位バイト（0.5 m 単位、-10000 m から）
    bool wide = false;               // 上位・下位バイトが 1 m 単位で -32768 m から（凹凸の大きいベスタ・カロン）
    std::vector<unsigned short> v;   // 画像の値
    double lo = 0, hi = 0;           // 最低・最高 km
    // 標高より細かい手続きの起伏（シェーダの地形の格子と同じ）: 1 月, 2 地図のある天体（0 はなし。地球は別）
    int body = -1, bumps = 0, style = 0, aw = 0, ah = 0, an = 0;
    bool pattern = false, liquid = false;   // 地図が模様だけ（明暗は手続き）、撮影範囲の画像のアルファが液体の湖・海
    std::vector<unsigned char> aux;         // 月: 地表の色 (RGB)。地図のある天体: 撮影された範囲 (R) と液体 (A)。an は 1 画素のバイト数
    // aux の (u, v) の成分 c の値 0..1（シェーダの textureLod(…, 0) と同じ双線形）
    float Aux(double u, double vv, int c) const {
        double x = u * aw - 0.5, y = vv * ah - 0.5;
        int x0 = (int)std::floor(x), y0 = (int)std::floor(y);
        double fx = x - x0, fy = y - y0;
        auto at = [&](int i, int j) {
            i = ((i % aw) + aw) % aw;
            j = std::max(0, std::min(ah - 1, j));
            return aux[((size_t)j * aw + i) * an + c] / 255.0;
        };
        return (float)((at(x0, y0) * (1 - fx) + at(x0 + 1, y0) * fx) * (1 - fy) + (at(x0, y0 + 1) * (1 - fx) + at(x0 + 1, y0 + 1) * fx) * fy);
    }
    double Km(int i) const {
        double c = v[i];
        if (!earth) return wide ? (c - 32768.0) / 1000.0 : (c * 0.5 - 10000.0) / 1000.0;
        double t = (c - 128.0) / 127.0;
        return c >= 128 ? t * t * 8.9 : 0.0;
    }
};
static std::vector<Terrain> g_terrain;
// 地表の高さ（TerrainKm）を決めるデータが変わるたびに増やす（標高のデータ・細かい起伏の設定を読んだ時、細かい標高の窓と
// 極の標高を組み替えた時）。地表の高さを覚えておく所（走った道の点）が作り直すかを決めるのに使う
static unsigned g_terrainGen = 0;

// 細かい標高（地球 assets/earth_detail.bin 1 分角・月 moon_detail.bin 16 ピクセル/度・火星 mars_detail.bin + mars_detail2.bin 32 ピクセル/度）。
// 区画に分けて持ち、カメラの真下を中心にした N 画素四方の窓だけを展開して GPU に載せ（texture4）、窓の中では全球の標高の
// 代わりに使う。窓の縁 MARGIN 画素で全球の標高へなじませる。シェーダ（shaders.h の DETAIL_GLSL）と同じ計算。
// 地域だけのもっと細かい標高（火星 mars_patches.bin。tools/make_detail_patches.py）も同じ形で持ち（boxes が地域の長方形）、
// 今いる地域の窓を texture5 に載せて、その上に重ねる。地域の縁からも MARGIN 画素でなじませる
struct DetailMap {
    static const int N = 2048, MARGIN = 64;
    int fmt = 0;                                      // 1: 地球の高さコード（8 bit）, 2: 0.5 m 単位で −10000 m から（16 bit）
    int cols = 0, rows = 0, tile = 0, W = 0, H = 0;   // 区画の数・1 区画の画素数・全球の画素数
    std::vector<unsigned> pos, len;                   // 区画のデータの位置と大きさ（0 は陸の無い区画。地球だけ）
    const unsigned char* file = nullptr;              // データ。2 つに分けたもの（火星）は位置 split から後ろが file2
    const unsigned char* file2 = nullptr;
    size_t split = 0;
    const unsigned char* Tile(int i) const { return pos[i] < split ? file + pos[i] : file2 + (pos[i] - split); }
    struct Box { int c0, r0, cols, rows, first; };    // 地域: 左上の区画の列・行、区画の列・行の数、pos・len の最初の区画
    std::vector<Box> boxes;                           // 地域だけのもの（空なら全球）
    int box = -1;                                     // 窓のある地域
    bool active = false;                              // 窓あり
    bool built = false;                               // 窓を一度でも作った（離れて active でない間も win と GPU の窓は残る）
    int x0 = 0, y0 = 0;                               // 窓の左上（全球の画素）
    // 窓の 1 画素の経度方向の全球の画素数。1 か、極の近く（極の窓）では W / N（窓が経度 360° を覆い、経度方向に一周する）
    double sx = 1;
    std::vector<unsigned short> win;                  // 窓の値（N x N）
    // 窓の中の位置 l（画素）と重み（窓の外は 0）。uv は全球の画像の座標
    double Weight(double u, double v, double* lx, double* ly) const {
        if (!active) return 0;
        double x = (u * W - x0) / sx - 0.5, y = v * H - 0.5 - y0;
        if (sx > 1) x -= N * std::floor(x / N);
        else x -= W * std::floor(x / W + 0.5);
        *lx = x, *ly = y;
        // 極に届く窓は、極の側の縁ではなじませない（全球のデータの端で、その先に細かい標高は無い）
        double e = std::min(sx > 1 ? 1e30 : std::min(x, N - 1 - x), std::min(y0 > 0 ? y : 1e30, y0 + N < H ? N - 1 - y : 1e30));
        if (box >= 0) {   // 地域の縁
            const Box& B = boxes[box];
            double bx = x + x0 - B.c0 * tile, by = y + y0 - B.r0 * tile;
            bx -= W * std::floor(bx / W + 0.5);
            e = std::min({e, bx, B.cols * tile - 1 - bx, by, B.rows * tile - 1 - by});
        }
        return std::max(0.0, std::min(1.0, e / MARGIN));
    }
    double Decode(int c) const {
        if (fmt == 2) return c * 0.5 - 10000.0;
        double s = (c - 128.0) / 127.0;
        return c >= 128 ? s * s * 8900.0 : 0.0;
    }
    // 窓の画素 (lx, ly) の標高 m（4 画素の双線形）
    double Height(double lx, double ly) const {
        int i = (int)std::floor(lx), j = (int)std::floor(ly);
        double fx = lx - i, fy = ly - j;
        auto at = [&](int a, int b) {
            a = sx > 1 ? ((a % N) + N) % N : std::max(0, std::min(N - 1, a));
            b = std::max(0, std::min(N - 1, b));
            return Decode(win[(size_t)b * N + a]);
        };
        return (at(i, j) * (1 - fx) + at(i + 1, j) * fx) * (1 - fy) + (at(i, j + 1) * (1 - fx) + at(i + 1, j + 1) * fx) * fy;
    }
    // 標高の傾き（tan。両隣の画素の差。lat は緯度 rad、R は半径 m）
    double Slope(double lx, double ly, double lat, double R) const {
        double dy = PI * R / H, dx = 2 * PI * R * sx / W * std::max(std::cos(lat), 0.05);
        double gx = (Height(lx + 1, ly) - Height(lx - 1, ly)) / (2 * dx), gy = (Height(lx, ly + 1) - Height(lx, ly - 1)) / (2 * dy);
        return std::sqrt(gx * gx + gy * gy);
    }
};
static DetailMap g_detail[6];   // 地球・月・火星、その地域だけの細かいもの（DetailIndex + 3）

// 月と火星の極の細かい標高（assets/moon_south.bin・moon_north.bin・mars_south.bin・mars_north.bin。月は LOLA で緯度 85° より
// 極側・1 画素 80 m、火星は MOLA で緯度 80° より極側・460 m。極中心の平射図法。tools/make_polar_detail.py）。
// 全体を展開して持ち、GPU にも全体を載せる（texture6）。細かい標高の窓・地域の窓の上に重ね、縁から MARGIN 画素でなじませる。
// シェーダ（shaders.h の polarWeight・polarHeight）と同じ計算。地図の緯度の向き m（単位。MapLatScale）の点は、極からの距離
// 2 tan(45° − |φ| / 2) = 2 cos φ / (1 + |sin φ|) の所の、右へ −m.z、南極は上へ・北極は下へ m.x の向き:
// 画素は中心 c から (−m.z, pole × m.x) × 2 / (1 + pole × m.y) / scale
struct PolarMap {
    static const int MARGIN = 64;
    int n = 0;                        // 一辺の画素数
    int pole = 0;                     // 1 北極, −1 南極
    double scale = 0;                 // 1 画素の大きさ（投影の球の半径を 1 とする長さ。地表の長さとしても使う）
    std::vector<unsigned short> v;    // 値（0.5 m 単位、−10000 m から）
    // 地図の緯度の向き m の画素 (lx, ly) と重み（範囲の外・緯度 30° より赤道側は 0）
    double Weight(V3 m, double* lx, double* ly) const {
        if (v.empty() || m.y * pole < 0.5) return 0;
        double k = 2 / (1 + m.y * pole) / scale, c = (n - 1) * 0.5;
        *lx = c - m.z * k;
        *ly = c + pole * m.x * k;
        double e = std::min(std::min(*lx, n - 1 - *lx), std::min(*ly, n - 1 - *ly));
        return std::max(0.0, std::min(1.0, e / MARGIN));
    }
    // 画素 (lx, ly) の標高 m（4 画素の双線形）
    double Height(double lx, double ly) const {
        int i = (int)std::floor(lx), j = (int)std::floor(ly);
        double fx = lx - i, fy = ly - j;
        auto at = [&](int a, int b) {
            a = std::max(0, std::min(n - 1, a));
            b = std::max(0, std::min(n - 1, b));
            return v[(size_t)b * n + a] * 0.5 - 10000.0;
        };
        return (at(i, j) * (1 - fx) + at(i + 1, j) * fx) * (1 - fy) + (at(i, j + 1) * (1 - fx) + at(i + 1, j + 1) * fx) * fy;
    }
};
static PolarMap g_polar[4];   // 月の南極・北極、火星の南極・北極
// 天体の極（north: 北極）の細かい標高の番号（無ければ −1）
static int PolarIndex(int body, bool north) { return body == B_MOON ? (north ? 1 : 0) : body == B_MARS ? (north ? 3 : 2) : -1; }
static int DetailIndex(int body) { return body == B_EARTH ? 0 : body == B_MOON ? 1 : body == B_MARS ? 2 : -1; }

// ---- シェーダの手続きの起伏（NOISE_GLSL・BUMPS_GLSL）と同じ計算（float で同じ順に）。地形の格子の高さと合わせ、
// 高度・衝突に使う。CPU では地形の格子の頂点の間隔の代わりに、一番細かい格子点の段（間隔 BUMP_MIN_M m。そこまでのオクターブを
// すべて足す）で求めて補間する（シェーダの vertexBumps の、カメラの近くの値と同じ）
static const double BUMP_MIN_M = 20.0;
static unsigned NoiseHash(int x, int y, int z) {
    unsigned n = ((unsigned)x * 1597334673u ^ (unsigned)y * 3812015801u ^ (unsigned)z * 2798796415u) * 1597334673u;
    n ^= n >> 15; n *= 2246822519u; n ^= n >> 13; n *= 3266489917u; n ^= n >> 16;
    return n;
}
static float NoiseHash1(int x, int y, int z) { return (float)(NoiseHash(x, y, z) >> 8u) * (1.0f / 16777216.0f); }
struct F3 {
    float x, y, z;
    F3 operator+(const F3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    F3 operator+(float s) const { return {x + s, y + s, z + s}; }
    F3 operator*(float s) const { return {x * s, y * s, z * s}; }
};
static float Mixf(float a, float b, float t) { return a + (b - a) * t; }
static float Smoothf(float e0, float e1, float x) {
    float t = std::max(0.0f, std::min(1.0f, (x - e0) / (e1 - e0)));
    return t * t * (3 - 2 * t);
}
static float NoiseValue(F3 q) {
    float fx = std::floor(q.x), fy = std::floor(q.y), fz = std::floor(q.z);
    int i = (int)fx, j = (int)fy, k = (int)fz;
    float wx = q.x - fx, wy = q.y - fy, wz = q.z - fz;
    float ux = wx * wx * (3 - 2 * wx), uy = wy * wy * (3 - 2 * wy), uz = wz * wz * (3 - 2 * wz);
    auto h = [&](int a, int b, int c) { return NoiseHash1(i + a, j + b, k + c); };
    return Mixf(Mixf(Mixf(h(0, 0, 0), h(1, 0, 0), ux), Mixf(h(0, 1, 0), h(1, 1, 0), ux), uy),
                Mixf(Mixf(h(0, 0, 1), h(1, 0, 1), ux), Mixf(h(0, 1, 1), h(1, 1, 1), ux), uy), uz);
}
// 周波数 f の重み: sp より細かいものと、標高データにある fLo より粗いものは 0（bandW）
static float BandW(float f, float sp, float fLo) { return (1 - Smoothf(0.15f, 0.5f, f * sp)) * Smoothf(0.5f, 1.0f, f / fLo); }
// fbm（オクターブはすべて。fbm0）
static float Fbm0(F3 p, float f, int oct, float gain, F3 o) {
    float s = 0, a = 1;
    for (int i = 0; i < oct; i++) {
        s += a * (NoiseValue(p * f + o + (float)i * 7.13f) * 2 - 1);
        a *= gain; f *= 2.03f;
    }
    return s;
}
// fbm の周波数 fLo より細かい部分（fbmBand）
static float FbmBand(F3 p, float f, int oct, float gain, F3 o, float sp, float fLo) {
    float s = 0, a = 1;
    for (int i = 0; i < oct && f * sp < 0.5f; i++) {
        float w = BandW(f, sp, fLo);
        if (w > 0) s += a * w * (NoiseValue(p * f + o + (float)i * 7.13f) * 2 - 1);
        a *= gain; f *= 2.03f;
    }
    return s;
}
// クレーターの層の周波数 fLo より細かい部分の高さ（cratersBand）
// worn = 1（火星）はほとんどが崩れて浅く、小さいものほど少ない（craterShape・craterFresh・craterLayerK）
static float CratersBand(F3 p, float density, float F0, F3 salt, float sp, float fLo, float worn) {
    float s = 0, F = F0, dk = density;
    for (int i = 0; i < 16 && F * 1.7f * sp < 0.5f; i++, F *= 2.2f, dk *= Mixf(1.0f, 0.8f, worn)) {
        F3 sl = salt + (float)i * 31.7f, q = p * F + sl;
        float fx = std::floor(q.x), fy = std::floor(q.y), fz = std::floor(q.z);
        int cx = (int)fx, cy = (int)fy, cz = (int)fz;
        if (NoiseHash1(cx + 5, cy + 71, cz + 29) > dk) continue;
        float sz = NoiseHash1(cx + 41, cy + 13, cz + 97), r = Mixf(0.08f, 0.29f, sz * sz);
        float ctr[3] = {r * 1.7f + NoiseHash1(cx + 1, cy + 2, cz + 3) * (1 - 3.4f * r), r * 1.7f + NoiseHash1(cx + 4, cy + 5, cz + 6) * (1 - 3.4f * r),
                        r * 1.7f + NoiseHash1(cx + 7, cy + 8, cz + 9) * (1 - 3.4f * r)};
        float dx = q.x - fx - ctr[0], dy = q.y - fy - ctr[1], dz = q.z - fz - ctr[2];
        float x = std::sqrt(dx * dx + dy * dy + dz * dz) / r;
        if (x >= 1.7f) continue;
        float rnd = NoiseHash1(cx + 11, cy + 12, cz + 13), fr = Mixf(1.0f, rnd * rnd, worn);
        float k = Mixf(0.3f, 1.0f, fr), rim = 0.25f * Mixf(0.3f, 1.0f, fr), fl = (1 - fr) * 0.55f;
        float h = (x < 1 ? std::max(x * x, fl) - 1 + rim : rim * std::exp(-((x - 1) * 3.5f) * ((x - 1) * 3.5f))) * k;
        s += BandW(F / (2 * r), sp, fLo) * h * 0.4f * r / F;
    }
    return s;
}
// 地図のある天体のクレーターの崩れ方と多さ（シェーダの craterWorn・plutoSP・mapCraterK）
static float CraterWorn(int style) { return style == S_MARS || style == S_CALLISTO ? 1.0f : 0.0f; }
static float PlutoSP(F3 p, F3 o) {
    float l = std::sqrt(p.x * p.x + p.y * p.y + p.z * p.z);
    F3 n{p.x / l, p.y / l, p.z / l};
    float la = std::asin(std::max(-1.0f, std::min(1.0f, n.y))) * (float)(180 / PI) - 20.0f;
    float lo = std::fmod(std::atan2(-n.z, n.x) * (float)(180 / PI) + 360.0f, 360.0f) - 180.0f;
    float e = (la / 26.0f) * (la / 26.0f) + (lo / 20.0f) * (lo / 20.0f) + (NoiseValue(n * 12.0f + o + 5.0f) - 0.5f) * 0.3f;
    return 1 - Smoothf(0.85f, 1.0f, e);
}
static float MapCraterK(int style, F3 p, F3 o) {
    if (style == S_IO) return 0;
    if (style == S_EUROPA) return 0.03f;
    if (style == S_TITAN) return 0.02f;
    if (style == S_TRITON) return 0.08f;
    if (style == S_ENCELADUS) return Smoothf(-0.87f, -0.77f, p.y / std::sqrt(p.x * p.x + p.y * p.y + p.z * p.z));
    if (style == S_PLUTO) return 1 - PlutoSP(p, o);
    return 1;
}
// 火星の崖の地層の段と尾根・溝（シェーダの cliffWall・cliffRidgeA・strataT・strataStep・strataK・ridgeBand）
static const float STRATA_M = 250.0f;
static float CliffWall(float s) { return Smoothf(0.12f, 0.35f, s); }
static float CliffRidgeA(float s) { return CliffWall(s) * 0.8f * std::min(s, 0.8f) / 1200.0f; }
static float StrataT(float hm, F3 p, F3 o) { return hm / STRATA_M + (NoiseValue(p * 300.0f + o + 91.0f) - 0.5f) * 0.7f; }
static float StrataStep(float t) {
    float i = std::floor(t), x = std::max(0.0f, std::min(1.0f, (t - i - 0.3f) / 0.7f));
    return i + x * x * (3 - 2 * x);
}
static float StrataK(float s, float spM) { return CliffWall(s) * (1 - Smoothf(0.15f, 0.5f, spM * 0.8f / STRATA_M)); }
static float RidgeBand(F3 p, float f, int oct, float gain, F3 o, float sp, float fLo) {
    float s = 0, a = 1;
    for (int i = 0; i < oct && f * sp < 0.5f; i++) {
        float w = BandW(f, sp, fLo);
        if (w > 0) s += a * w * (0.5f - std::fabs(NoiseValue(p * f + o + (float)i * 7.13f) * 2 - 1));
        a *= gain; f *= 2.03f;
    }
    return s;
}
// 岩石・氷天体の手続きの表面の値（rockyParams）
static void RockyParams(F3 p, int style, F3 o, float* rough, float* dens, float* heart) {
    *rough = 1; *dens = 0.55f; *heart = 0;
    if (style == 1 || style == 2) {
        float mare = Smoothf(0.05f, 0.25f, Fbm0(p, 1.3f, 4, 0.55f, o + 9.0f));
        if (style == 2) mare *= 0.45f;
        *dens = Mixf(0.6f, 0.22f, mare);
        *rough = Mixf(1.0f, 0.3f, mare);
    } else if (style == 3) { *dens = 0.35f; *rough = 1.3f; }
    else if (style == 4) { *dens = 0; *rough = 0.6f; }
    else if (style == 5) { *dens = 0.06f; *rough = 0.35f; }
    else if (style == 6) *dens = 0.4f;
    else if (style == 7) *dens = 0.85f;
    else if (style == 10) *dens = 0.3f;
    else if (style == 12) { *dens = 0.12f; *rough = 0.7f; }
    else if (style == 24) { *dens = 0.02f; *rough = 0.8f; }
    else if (style == 25) { *dens = 0.02f; *rough = 0.5f; }
    if (style == 10) {
        auto nz = [](float x, float y, float z) { float l = std::sqrt(x * x + y * y + z * z); return F3{x / l, y / l, z / l}; };
        F3 h0 = nz(0.82f, 0.30f, 0.48f), h1 = nz(0.70f, 0.12f, 0.70f);
        float edge = Fbm0(p, 9.0f, 4, 0.5f, o + 21.0f) * 0.012f;
        float d0 = p.x * h0.x + p.y * h0.y + p.z * h0.z, d1 = p.x * h1.x + p.y * h1.y + p.z * h1.z;
        *heart = std::max(Smoothf(0.955f, 0.965f, d0 + edge), Smoothf(0.935f, 0.945f, d1 + edge));
        *rough *= 1 - 0.85f * *heart;
    }
}
static float RockyBand(F3 p, int style, F3 o, float sp, float fLo) {
    float rough, dens, heart;
    RockyParams(p, style, o, &rough, &dens, &heart);
    float T = FbmBand(p, 3.0f, 26, 0.48f, o, sp, fLo) * (0.022f * rough);
    return T + (dens > 0 ? CratersBand(p, dens * (1 - heart), 5.0f, o * 0.37f, sp, fLo, 0.0f) : 0.0f);
}
// 月の海（暗い所）の割合（moonDark）。c は地表の色 0..1
static float MoonDark(float r, float g, float b) {
    float l = (std::pow(r, 1.3f) + std::pow(g, 1.3f) + std::pow(b, 1.3f)) * 1.25f / 3;
    return 1 - Smoothf(0.12f, 0.3f, l);
}
// 手続きの起伏を地表に固定した 3 次元の格子点（間隔 L）で求め、点 p で 3 重線形に補間する（シェーダの bumpLattice）
template <class F> static float BumpLattice(V3 p, float L, F at) {
    F3 g{(float)p.x / L, (float)p.y / L, (float)p.z / L};
    float ix = std::floor(g.x), iy = std::floor(g.y), iz = std::floor(g.z), fx = g.x - ix, fy = g.y - iy, fz = g.z - iz;
    auto v = [&](float a, float b, float c) { return at(F3{(ix + a) * L, (iy + b) * L, (iz + c) * L}); };
    return Mixf(Mixf(Mixf(v(0, 0, 0), v(1, 0, 0), fx), Mixf(v(0, 1, 0), v(1, 1, 0), fx), fy),
                Mixf(Mixf(v(0, 0, 1), v(1, 0, 1), fx), Mixf(v(0, 1, 1), v(1, 1, 1), fx), fy), fz);
}
// 地球の 1 分角より細かい山肌の高さ m（earthBumps の値）。p は単位球の点、s は傾き、h は標高 m、fLo は標高データにある
// 周波数（それより粗いオクターブは省く）。一番細かい格子点の段で求める
static double EarthBumpsM(V3 p, double s, double h, float fLo) {
    const float seed = (float)(B_EARTH * 7.31), L = (float)(BUMP_MIN_M / 6378137.0);
    double a = (0.003 + 0.6 * std::min(s, 1.0)) / 3200.0 * std::max(0.0, std::min(1.0, h / 50.0));
    if (a <= 0) return 0;
    const F3 o{seed, seed * 1.37f, seed * 0.71f};
    float n = BumpLattice(p, L, [&](F3 q) {
        float r = 0, am = 1, f = 3200.0f;
        for (int i = 0; i < 7; i++) {
            if (f * L >= 0.5f) break;
            float w = BandW(f, L, fLo);
            if (w > 0) r += am * w * (NoiseValue(q * f + o + (float)i * 7.13f) * 2 - 1);
            am *= 0.5f;
            f *= 2.03f;
        }
        return r;
    });
    return a * n * 6378137.0;
}

// 厚い雲・もやに覆われた天体（金星・タイタン）: 外からは雲（もや）の層を描き、その上端より下に降りると地表と一様な空を
// 描く。値はどれも推定（目安）を含む:
//  - 層の上端・下端: 金星は雲の層 70 km・48 km。タイタンは外から不透明に見えるもやの上端 150 km、地表が見え始める 50 km
//  - 明るさ: 層の上の日光に対する、地表と層の下端での割合。金星 3.5%・15%（着陸機・探査機の観測からの目安）。
//    タイタン 9%・25%（ホイヘンスの観測からの目安。太陽から遠い分の暗さは含めない）
//  - 地表に届く光の色: どちらも青が大きく減る
//  - 空気のレイリー散乱（地表、1/km）: 地球の空気の値を、地表の密度（金星 約 54 倍の CO2、タイタン 約 4.4 倍の N2）と
//    散乱のしやすさ（CO2 は空気の約 2.6 倍）で換算。赤・青は波長の 4 乗で変える。空気は高さ H ごとに 1/e
//  - もやの粒の散乱: 層の中（金星の雲の中は 1/e 約 0.7 km、タイタンは約 7 km）と、層の下（タイタン 1/e 約 100 km）
struct HazeWorld {
    const char* en;
    double top, base, eSurf, eBase;
    float tint[3], beta[3];
    double H;
    float layerBeta, lowBeta;
    Col3 g1, g2;   // 地表の色
};
static const HazeWorld HAZE_WORLDS[] = {
    {"Venus", 70, 48, 0.035, 0.15, {1.0f, 0.72f, 0.42f}, {0.45f, 1.05f, 2.3f}, 15.9, 1.5f, 0.0f,
     {0.30f, 0.28f, 0.26f}, {0.20f, 0.19f, 0.18f}},   // 玄武岩（暗い灰色）
    {"Titan", 150, 50, 0.09, 0.25, {1.0f, 0.60f, 0.28f}, {0.023f, 0.052f, 0.117f}, 20.7, 0.15f, 0.01f,
     {0.40f, 0.34f, 0.27f}, {0.26f, 0.22f, 0.17f}},   // 氷と有機物（明暗はカッシーニの近赤外の地図）
};
// 地表の近くで、自機のまわりのもやが晴れて見える球の半径 km（実際の見え方ではなく、地形を見るための表示）。高さの 3 倍（1.5 km 以上）なので、
// 見える地面は水平から 約 20° 下まで（その先の地面と空はもやのまま）。高さ 5〜12 km で消える
static double HazeClearRadius(double h) {
    const double t = std::max(0.0, std::min(1.0, (12 - h) / 7));
    return std::max(1.5, 3 * h) * t * t * (3 - 2 * t);
}
static const HazeWorld* HazeWorldOf(const BodyDef& d) {
    for (const HazeWorld& h : HAZE_WORLDS)
        if (std::strcmp(d.en, h.en) == 0) return &h;
    return nullptr;
}

// 地図（正距円筒図法）の緯度: 地球の地図は測地緯度（楕円体の法線の向き）、ほかの天体の地図（USGS・PDS）は惑星中心緯度
// （中心からの向き）。本体の座標系の中心からの向き o の y にこの値を掛けると、地図の緯度の向きになる
static double MapLatScale(const BodyDef& d) {
    double e = 1 - d.flattening;
    return std::strcmp(d.en, "Earth") == 0 ? 1 / (e * e) : 1;
}
// 本体の座標系の中心からの向き o の、地図の緯度 deg
static double MapLatDeg(const BodyDef& d, V3 o) {
    V3 m = Norm(V3(o.x, o.y * MapLatScale(d), o.z));
    return std::asin(std::max(-1.0, std::min(1.0, m.y))) / DEG;
}
// 地図の緯度・経度 deg（東経が正）の点の、本体の座標系の中心からの向き
static V3 MapLatLonDir(const BodyDef& d, double latDeg, double lonDeg) {
    double la = latDeg * DEG, lo = lonDeg * DEG;
    return Norm(V3(std::cos(la) * std::cos(lo), std::sin(la) / MapLatScale(d), -std::cos(la) * std::sin(lo)));
}

// 月・地図のある天体の、データより細かい手続きの起伏（単位は半径。シェーダの bumpAt と同じ）。点 p（楕円体では y を
// 縮める前の球面の点）で sp より細かいものを省く。ms: 地図を引く時に p の y に掛ける値。cliff, wallA: 火星の崖の割合と
// 尾根・溝の振幅（シェーダの g_cliff・g_wall）。craterK: クレーターの多さに掛ける値（シェーダの g_craterK）
static float BodyBumps(const Terrain& T, F3 p, float sp, float fLo, float ms, float cliff, float wallA, float craterK) {
    const float seed = (float)(T.body * 7.31);
    const F3 o{seed, seed * 1.37f, seed * 0.71f};
    float my = p.y * ms, l = std::sqrt(p.x * p.x + my * my + p.z * p.z);
    double u = std::atan2(-p.z / l, p.x / l) / (2 * PI) + 0.5, v = 0.5 - std::asin(std::max(-1.0f, std::min(1.0f, my / l))) / PI;
    if (T.bumps == 1) {   // 月: 海（暗い所）はクレーターが少なく平ら
        float dark = T.aux.empty() ? 0.0f : MoonDark(T.Aux(u, v, 0), T.Aux(u, v, 1), T.Aux(u, v, 2));
        return CratersBand(p, Mixf(0.55f, 0.2f, dark), 260.0f, o * 0.37f, sp, fLo, 0.0f) +
               FbmBand(p, 600.0f, 20, 0.48f, o, sp, fLo) * (Mixf(0.004f, 0.0015f, dark) / 260.0f);
    }
    float cov = T.aux.empty() ? 1.0f : T.Aux(u, v, 0), fine = 0, ph = 0;
    if (cov > 0) fine = CratersBand(p, 0.35f * craterK, 260.0f, o * 0.37f, sp, fLo, CraterWorn(T.style)) * (1 - cliff) +
                        FbmBand(p, 600.0f, 20, 0.48f, o, sp, fLo) * (0.003f / 260.0f) +
                        (wallA > 0 ? wallA * RidgeBand(p, 1200.0f, 7, 0.5f, o + 43.0f, sp, fLo) : 0.0f);
    if (cov < 1 || T.pattern) ph = RockyBand(p, T.style, o, sp, fLo);
    float h = Mixf(ph, fine, cov);
    if (T.liquid && !T.aux.empty()) h *= 1 - T.Aux(u, v, T.an - 1);   // 液体の湖・海は平ら
    return h;
}

// 本体の座標系（X, 自転軸, Z）の向き o の地表の高さ km。地図は地図の緯度（MapLatScale）で引き、手続きの起伏は向きを
// (x, y / (1 − 扁平率), z) にした球面の点で求める（球のメッシュと同じ）。data: 標高のデータだけ（手続きの起伏を足さない）
static double TerrainKm(const Body& b, V3 o, bool data = false) {
    const Terrain& T = g_terrain[b.terrain];
    double e = 1 - b.d.flattening;
    V3 p = Norm(V3(o.x, o.y / e, o.z));
    double lat = MapLatDeg(b.d, o) * DEG, lon = std::atan2(-p.z, p.x);
    double x = (lon / (2 * PI) + 0.5) * T.w - 0.5, y = (0.5 - lat / PI) * T.h - 0.5;
    int x0 = (int)std::floor(x), y0 = (int)std::floor(y);
    double fx = x - x0, fy = y - y0;
    auto at = [&](int i, int j) {
        i = ((i % T.w) + T.w) % T.w;
        j = std::max(0, std::min(T.h - 1, j));
        return T.Km(j * T.w + i);
    };
    double km = (at(x0, y0) * (1 - fx) + at(x0 + 1, y0) * fx) * (1 - fy) + (at(x0, y0 + 1) * (1 - fx) + at(x0 + 1, y0 + 1) * fx) * fy;
    // カメラの周りの細かい標高（地球・月・火星）
    double u = lon / (2 * PI) + 0.5, v = 0.5 - lat / PI, lx = 0, ly = 0, w = 0;
    int k = DetailIndex(T.body);
    const DetailMap* D = k >= 0 ? &g_detail[k] : nullptr;
    if (D && (w = D->Weight(u, v, &lx, &ly)) > 0) km = km * (1 - w) + D->Height(lx, ly) / 1000 * w;
    // 地域だけのもっと細かい標高（窓は細かい標高の窓の中にある）
    const DetailMap* P = k >= 0 ? &g_detail[k + 3] : nullptr;
    double plx = 0, ply = 0, w2 = 0;
    if (P && w > 0 && (w2 = P->Weight(u, v, &plx, &ply)) > 0) km = km * (1 - w2) + P->Height(plx, ply) / 1000 * w2;
    // 極の細かい標高（窓の上に重ねる）
    V3 m = Norm(V3(o.x, o.y * MapLatScale(b.d), o.z));
    int qi = PolarIndex(T.body, m.y > 0);
    const PolarMap* Q = qi >= 0 ? &g_polar[qi] : nullptr;
    double qlx = 0, qly = 0, wq = Q ? Q->Weight(m, &qlx, &qly) : 0;
    if (wq > 0) km = km * (1 - wq) + Q->Height(qlx, qly) / 1000 * wq;
    if (data) return km;
    auto slope = [&](double R) {   // 標高の傾き（tan）
        double s = D->Slope(lx, ly, lat, R);
        return w2 > 0 ? s * (1 - w2) + P->Slope(plx, ply, lat, R) * w2 : s;
    };
    if (T.earth) {
        if (w > 0) {
            float fLo = (float)((w2 > 0 ? D->H * (1 - w2) + P->H * w2 : D->H) / (2 * PI));
            km = std::max(0.0, km * 1000 + EarthBumpsM(p, slope(6378137.0), km * 1000, fLo) * w) / 1000;
        }
    } else if (T.bumps) {   // データより細かい手続きの起伏
        double R = b.d.radius * 1000, fLo = T.h / (2 * PI) * (1 - w) + (D ? D->H / (2 * PI) * w : 0);
        if (w2 > 0) fLo = fLo * (1 - w2) + P->H / (2 * PI) * w2;
        if (wq > 0) fLo = fLo * (1 - wq) + 0.5 / Q->scale * wq;   // データの 1 画素の半波長の周波数
        float L = (float)(BUMP_MIN_M / R);   // 地形の格子と同じく、地表に固定した一番細かい格子点の段で求める
        const float seed = (float)(T.body * 7.31);
        const F3 o{seed, seed * 1.37f, seed * 0.71f}, pf{(float)p.x, (float)p.y, (float)p.z};
        float ms = (float)(e * MapLatScale(b.d)), cliff = 0, wallA = 0, craterK = T.bumps == 2 ? MapCraterK(T.style, pf, o) : 1.0f;
        if (w > 0 && T.style == S_MARS) {   // 火星の崖: 地層の段と尾根・溝（シェーダの bodyHeight と同じ）
            float s = (float)slope(R), k = StrataK(s, (float)BUMP_MIN_M) * (float)w;
            float t = StrataT((float)(km * 1000), pf, o);
            if (k > 0) km += k * STRATA_M * (StrataStep(t) - t) / 1000;
            cliff = CliffWall(s) * (float)w;
            wallA = CliffRidgeA(s) * (float)w;
        }
        km += BumpLattice(p, L, [&](F3 q) { return BodyBumps(T, q, L, (float)fLo, ms, cliff, wallA, craterK); }) * b.d.radius;
    }
    return km;
}

// 天体固定座標 f（x: 経度 0°, y: 東経 90°, z: 北極）の点を、楕円体の上 15 km より下では地表の高さの分だけ持ち上げる
// （アポロの記録の道は月の平均半径・地球の楕円体の上に降りるので、描いた地形の上に降ろす。15 km から地表へなめらかに）
static V3 TerrainLift(const Body& b, V3 f) {
    double r = Len(f);
    if (b.terrain < 0 || r <= 0) return f;
    V3 u = f * (1.0 / r);
    double a = b.d.radius, c = a * (1 - b.d.flattening);
    double rell = 1.0 / std::sqrt((1 - u.z * u.z) / (a * a) + u.z * u.z / (c * c));
    double x = std::max(0.0, std::min(1.0, 1.0 - (r - rell) / 15.0));
    if (x <= 0) return f;
    return f + u * (TerrainKm(b, V3(u.x, u.z, -u.y)) * x * x * (3 - 2 * x));
}

// 着陸機の位置: 降りる天体の本体の座標系で、表の点を時刻で補間する（大気に入る前は表示しない。着地した後はそこに止まる）。
// 高度は基準の球からなので、着地点の blendKm 上より下では描いた地表との差の分だけなめらかに寄せて、着地点を地表に乗せる。
// ホイヘンスはカッシーニから切り離されてから大気に入るまでの惰性飛行の表も持つ
// 降り方: ホイヘンス、スカイクレーン（キュリオシティ・パーシビアランス）、エアバッグ（スピリット・オポチュニティ）、
// 脚とエンジン（フェニックス・インサイト）
enum LanderKind { LK_HUYGENS, LK_SKYCRANE, LK_AIRBAG, LK_LEGS, LK_VENERA };
struct LanderDef {
    const char* world;           // 降りる天体（英語名）
    double t0;                   // 表の時刻の基準（J2000 からの日数、UTC）
    double land;                 // 着地（基準からの秒）
    const char* table;           // assets/landers.bin の表の名前（走行は 名前_DRIVE）
    double refR, blendKm;        // 高度の基準の球の半径 km、地表に寄せ始める着地点からの高さ km
    double eventS;               // イベントで見始める時刻（基準からの秒）
    int kind;                    // LanderKind
    // 形の切り替え（着地からの秒）。スカイクレーン: パラシュート、前面シールド・背面カバーの切り離し、吊り下げの始まり・終わり。
    // エアバッグ: パラシュート、前面シールドの切り離し、着陸機を吊る、エアバッグをふくらませる、跳ねて止まる。
    // 脚: パラシュート、前面シールドの切り離し、背面カバーから離れる
    double ev[5];
    double lower;                // スカイクレーンで吊り下げた長さ m
    // assets/landers.bin から読む: 道（基準からの秒, 高度 km, 東経, 緯度）と、着地した後の走行（着地からの秒, 東経, 緯度。
    // 無ければ着地点に止まる）
    const float (*track)[4];
    int n;
    const double (*drive)[3];
    int nDrive;
};
static LanderDef LANDERS[] = {
    // ホイヘンス: 基準 2005-01-14 09:00:00 UTC、着地 11:38:11 UTC（Lebreton ほか 2005）。着地点の 10 分前から見る
    {"Titan", 1839.875, 9491, "HUYGENS", 2575, 15, 9491 - 600, LK_HUYGENS, {}, 0},
    // キュリオシティ: 着地 2012-08-06 05:17:57.292 UTC（NAIF の SPK の公式の着地の時刻）。大気に入る（半径 3,522.2 km）431.6 秒前の
    // 1 分前から見る
    {"Mars", 4600.72080199, 0, "CURIOSITY", 3390, 5, -491.6,
     LK_SKYCRANE, {-172.2, -148.2, -55.7, -18.58, -13.88}, 7.10},
    // パーシビアランス: 着地 2021-02-18 20:43:48.818 UTC。大気に入る 418.7 秒前の 1 分前から見る
    {"Mars", 7719.36375947, 0, "PERSEVERANCE", 3390, 5, -478.7,
     LK_SKYCRANE, {-178.12, -155.50, -61.20, -16.36, -10.86}, 7.17},
    // スピリット: 最初に地面に当たった 2004-01-04 04:25:31.922 UTC（再構成の軌道の終わり）、オポチュニティ: 2004-01-25 04:54:20.321 UTC。
    // 再構成の軌道は大気に入る所から（大気に入る所から見る）。高度の基準が地図と 2 km ほど違うので、10 km 上から地表に寄せる
    {"Mars", 1463.68439725, 0, "SPIRIT", 3390, 10, -338, LK_AIRBAG, {-88.0, -68.0, -58.0, -8.0, 600}, 0},
    {"Mars", 1484.70440186, 0, "OPPORTUNITY", 3390, 10, -337, LK_AIRBAG, {-88.0, -68.0, -58.0, -8.0, 600}, 0},
    // フェニックス: 着地 2008-05-25 23:38:24.080 UTC（再構成の軌道で止まった時）、インサイト: 2018-11-26 19:44:53.000 UTC。大気に入る所から見る
    {"Mars", 3067.48500093, 0, "PHOENIX", 3390, 5, -444,
     LK_LEGS, {-217.8, -202.8, -41.3}, 0},
    {"Mars", 6904.32283565, 0, "INSIGHT", 3390, 5, -348,
     LK_LEGS, {-140.0, -125.0, -44.8}, 0},
    // ベネラ 9 号: 基準は大気に入る 1975-10-22 03:53:50 UTC（高さ 125 km）、着地 05:08:23 UTC（フライトコントロールの論文の表）。
    // 形の切り替え: 上半分の殻、主パラシュート、下半分の殻、パラシュートの切り離し、着地。lower は斜面の上の高さ
    {"Venus", -8837.337615741, 4473.0, "VENERA9", 6051.8, 10, -60, LK_VENERA, {39.9, 77.9, 81.9, 1173.0, 4473.0}, 0},
};
static const int LANDER_COUNT = sizeof LANDERS / sizeof LANDERS[0];
// ホイヘンスの惰性飛行（秒, タイタンからの位置 km・速度 km/s, 土星から見たタイタンの位置 km・速度 km/s。黄道座標 J2000）
static const double (*g_huygensCoast)[13] = nullptr;
static int g_huygensCoastN = 0;
static std::vector<std::vector<char>> g_landerData;
static void LoadLanderTracks() {
    static bool done = false;
    if (done) return;
    done = true;
    EmbeddedFile f = LandersBin();
    const unsigned char* q = f.data;
    const unsigned char* end = f.data + f.size;
    uint32_t nt = 0;
    if (!f.data || f.size < 4) return;
    std::memcpy(&nt, q, 4);
    q += 4;
    for (uint32_t i = 0; i < nt; i++) {
        char name[33] = {0};
        uint32_t h[3];   // 列の数, 行の数, 値の大きさ
        if (q + 44 > end) return;
        std::memcpy(name, q, 32);
        std::memcpy(h, q + 32, 12);
        q += 44;
        size_t bytes = (size_t)h[0] * h[1] * h[2];
        if (q + bytes > end || h[1] < 2) return;
        g_landerData.emplace_back(q, q + bytes);   // 並びを揃えるため写す
        const char* d = g_landerData.back().data();
        q += bytes;
        std::string nm = name;
        if (nm == "HUYGENS_COAST" && h[0] == 13 && h[2] == 8) {
            g_huygensCoast = reinterpret_cast<const double(*)[13]>(d);
            g_huygensCoastN = (int)h[1];
        }
        for (LanderDef& L : LANDERS) {
            if (nm == L.table && h[0] == 4 && h[2] == 4) {
                L.track = reinterpret_cast<const float(*)[4]>(d);
                L.n = (int)h[1];
            } else if (nm == std::string(L.table) + "_DRIVE" && h[0] == 3 && h[2] == 8) {
                L.drive = reinterpret_cast<const double(*)[3]>(d);
                L.nDrive = (int)h[1];
            }
        }
    }
}
// カッシーニがホイヘンスを切り離した時刻（惰性飛行の表の始まり。表が無ければ 2004-12-25 02:00 UTC）
static double HuygensRelease() {
    LoadLanderTracks();
    return g_huygensCoast ? LANDERS[0].t0 + g_huygensCoast[0][0] / 86400 : 1819.5833;
}
static int LanderWorld(const std::vector<Body>& B, int li) {
    static int k[LANDER_COUNT] = {-2, -2, -2, -2, -2, -2, -2, -2};
    if (k[li] == -2) {
        k[li] = -1;
        for (size_t i = 0; i < B.size(); i++)
            if (std::strcmp(B[i].d.en, LANDERS[li].world) == 0) k[li] = (int)i;
    }
    return k[li];
}
// 本体の座標系の向き o（単位ベクトル）の、描いた地表までの距離 km
static double LanderSurfR(const Body& w, V3 o) {
    double a = w.d.radius, c = a * (1 - w.d.flattening);
    double r = 1.0 / std::sqrt((1 - o.y * o.y) / (a * a) + o.y * o.y / (c * c));
    return w.terrain >= 0 ? r + TerrainKm(w, o) : r;
}
// 走行の記録の点 i の、本体の座標系での位置（描いた地表の上）。LanderOnTrack に点 i の時刻を渡した値を自転で回す前のもの
static V3 LanderDriveLocal(const Body& w, const LanderDef& L, int i) {
    double lon = L.drive[i][1] * DEG, lat = L.drive[i][2] * DEG;
    V3 o(std::cos(lat) * std::cos(lon), std::sin(lat), -std::cos(lat) * std::sin(lon));
    return o * LanderSurfR(w, o);
}
// 表の時刻 s（基準からの秒）の、降りる天体の中心からの位置（自転角 spin の時）
static V3 LanderOnTrack(const Body& w, const LanderDef& L, double s, double spin) {
    double cw = std::cos(spin), sw = std::sin(spin);
    V3 X = w.ex * cw - w.ez * sw, Z = w.ex * sw + w.ez * cw;
    auto surfR = [&](V3 o) { return LanderSurfR(w, o); };
    if (L.drive && s >= L.drive[0][0]) {   // 着地した後の走行: 描いた地表の上
        // 時刻 s を含む区間を二分探索で探す（走った道を描く時などに全部の点で呼ぶので、先頭から順に探すと点の数の 2 乗に
        // 比例して重い。キュリオシティの 3,874 点で 1 フレームに 約 50 ms かかっていた）。見つける区間は順に探すのと同じ:
        // drive[i + 1][0] >= s となる最初の i（最大 nDrive − 2）
        int lo = 0, hi = L.nDrive - 2;
        while (lo < hi) {
            int mid = (lo + hi) / 2;
            if (L.drive[mid + 1][0] < s) lo = mid + 1;
            else hi = mid;
        }
        int i = lo;
        double f = std::max(0.0, std::min(1.0, (s - L.drive[i][0]) / (L.drive[i + 1][0] - L.drive[i][0])));
        double lon = (L.drive[i][1] + (L.drive[i + 1][1] - L.drive[i][1]) * f) * DEG, lat = (L.drive[i][2] + (L.drive[i + 1][2] - L.drive[i][2]) * f) * DEG;
        V3 o(std::cos(lat) * std::cos(lon), std::sin(lat), -std::cos(lat) * std::sin(lon));
        return (X * o.x + w.pole * o.y + Z * o.z) * surfR(o);
    }
    s = std::max((double)L.track[0][0], std::min((double)L.track[L.n - 1][0], s));
    int i = 0;
    while (i < L.n - 2 && L.track[i + 1][0] < s) i++;
    double f = (s - L.track[i][0]) / (L.track[i + 1][0] - L.track[i][0]);
    auto at = [&](int c) { return L.track[i][c] + (L.track[i + 1][c] - L.track[i][c]) * f; };
    double alt = at(1), lon = at(2) * DEG, lat = at(3) * DEG, altLand = L.track[L.n - 1][1];
    V3 o(std::cos(lat) * std::cos(lon), std::sin(lat), -std::cos(lat) * std::sin(lon));   // 本体の座標系
    double r = L.refR + alt;
    double x = std::max(0.0, std::min(1.0, 1.0 - (alt - altLand) / L.blendKm));
    if (x > 0) r += (surfR(o) + (L.kind == LK_VENERA ? VenHill(0, 0) * 0.001 : 0) - (L.refR + altLand)) * x * x * (3 - 2 * x);
    return (X * o.x + w.pole * o.y + Z * o.z) * r;
}
// ホイヘンスの惰性飛行: 表の時刻 s のタイタンからの位置と、土星から見たタイタンの位置（3 次エルミート補間）
static void HuygensCoast(double s, V3* fromTitan, V3* titan) {
    const int N = g_huygensCoastN;
    int i = 0;
    while (i < N - 2 && g_huygensCoast[i + 1][0] < s) i++;
    const double* a = g_huygensCoast[i];
    const double* b = g_huygensCoast[i + 1];
    double h = b[0] - a[0], u = std::max(0.0, std::min(1.0, (s - a[0]) / h));
    double h00 = (1 + 2 * u) * (1 - u) * (1 - u), h10 = u * (1 - u) * (1 - u), h01 = u * u * (3 - 2 * u), h11 = u * u * (u - 1);
    auto herm = [&](int c) {
        double v[3];
        for (int k = 0; k < 3; k++) v[k] = h00 * a[c + k] + h10 * h * a[c + 3 + k] + h01 * b[c + k] + h11 * h * b[c + 3 + k];
        return EclToRender(v[0], v[1], v[2]);
    };
    *fromTitan = herm(1);
    *titan = herm(7);
}
// ベネラ 9 号の着陸機: 母船から離れて（2 日前）大気に入るまでの、金星のまわりの 2 体の軌道。大気に入る時の位置 km・速度 km/s（黄道座標 J2000）は、
// 公表の突入の角度・着地点と、地球と金星の位置から求めた来た向きから（tools/venera9_path.py）
static V3 KeplerProp(V3 r0, V3 v0, double dt, double mu);
static const double VENERA9_SEP = -2 * 86400.0;
static V3 VeneraCoast(double s) {
    static const double R0[3] = {-3396.3796108, -3949.0522369, 3320.00756167}, V0[3] = {-6.06537485174, 7.917220336, -3.7241195092};
    return KeplerProp(EclToRender(R0[0], R0[1], R0[2]), EclToRender(V0[0] * 86400, V0[1] * 86400, V0[2] * 86400), s / 86400, 324858.592 * 86400.0 * 86400.0);
}
// ホイヘンスを切り離した時の、カッシーニ − ホイヘンス（土星から見た位置。探査機の軌跡の後で定義）
static V3 HuygensReleaseOffset();
static const double HUYGENS_JOIN_DAYS = 10;
static double VeneraSepT() { return LANDERS[LANDER_COUNT - 1].t0 + VENERA9_SEP / 86400; }
// インジェニュイティ: 離昇から s 秒の、火星の中心からの位置（自転角 spin の時）。地表に固定した点の上の高さで決める
static V3 HeliLocalDir(double s) {
    const double f = std::max(0.0, std::min(1.0, s / HELI_LAND));
    const HeliSite* h = HeliSiteAt(s);
    const double lon = (h ? h->lon : HELI_LON0 + (HELI_LON1 - HELI_LON0) * f) * DEG, lat = (h ? h->lat : HELI_LAT0 + (HELI_LAT1 - HELI_LAT0) * f) * DEG;
    return V3(std::cos(lat) * std::cos(lon), std::sin(lat), -std::cos(lat) * std::sin(lon));
}
static V3 BodyFixedToWorld(const Body& w, V3 o, double spin) {
    const double cw = std::cos(spin), sw = std::sin(spin);
    return (w.ex * cw - w.ez * sw) * o.x + w.pole * o.y + (w.ex * sw + w.ez * cw) * o.z;
}
static V3 HeliOnMars(const Body& w, double s, double spin) {
    const V3 o = HeliLocalDir(s);
    return BodyFixedToWorld(w, o, spin) * (LanderSurfR(w, o) + HeliHeight(s) * 0.001);
}
// ルノホート 1 号: 走り始めから s 秒の、着陸段の足元を原点とした姿勢（本体に固定した座標。o0: 原点の向き、単位 m は e・n・h）
struct LunoState {
    V3 o, oe, on, fwd, right;            // 原点の上・東・北、走る向きと右（着陸段）
    V3 base, pos, up, nose;              // 着陸段の足元と車の位置 km（月の中心から）、車の上と前
    double wheel[2][4] = {};             // 車輪の上下 m
};
static LunoState LunoAt(const Body& w, double s) {
    LunoState L;
    const double lon = LUNO_LON * DEG, lat = LUNO_LAT * DEG, hd = LUNO_HEAD * DEG;
    L.o = V3(std::cos(lat) * std::cos(lon), std::sin(lat), -std::cos(lat) * std::sin(lon));
    L.oe = Norm(Cross(V3(0, 1, 0), L.o));
    L.on = Cross(L.o, L.oe);
    L.fwd = L.on * std::cos(hd) + L.oe * std::sin(hd);
    L.right = Cross(L.fwd, L.o);
    const double R = LanderSurfR(w, L.o);
    L.base = L.o * (R + LunoHeight(s) * 0.001);
    auto ground = [&](double f, double r) { return (LanderSurfR(w, Norm(L.o + (L.fwd * f + L.right * r) * (0.001 / R))) - R) * 1000; };
    const double d = LunoDist(s), end = LUNO_EDGE + LUNO_RUN;
    auto top = [&](double at, double side, double* f, double* r) {   // 道のり at の、左右に side ずれた点の面の高さ
        double t;
        LunoPath(at, f, r, &t);
        *f += side * -std::sin(t);
        *r += side * std::cos(t);
        if (*f >= end) return ground(*f, *r);
        return *f <= LUNO_EDGE ? LUNO_DECK : LUNO_DECK + (ground(end, side) - LUNO_DECK) * (*f - LUNO_EDGE) / LUNO_RUN;
    };
    double f[2][4], r[2][4], h[2][4];
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < 4; i++) h[k][i] = top(d + LUNO_WB * (0.5 - i / 3.0), k ? LUNO_TRACK / 2 : -LUNO_TRACK / 2, &f[k][i], &r[k][i]);
    auto P = [&](int k, int i) { return L.fwd * f[k][i] + L.right * r[k][i] + L.o * h[k][i]; };
    const V3 a = (P(0, 0) + P(1, 0)) * 0.5, b = (P(0, 3) + P(1, 3)) * 0.5, side = P(1, 0) + P(1, 3) - P(0, 0) - P(0, 3);
    L.nose = Norm(a - b);
    L.up = Norm(Cross(Norm(side), L.nose));
    V3 c = (a + b) * 0.5;
    double lift = 0;   // 荷台の端を越える時は、間の車輪が支える
    for (int k = 0; k < 2; k++)
        for (int i = 1; i < 3; i++) lift = std::max(lift, Dot(P(k, i) - c, L.up) - 0.09);
    c = c + L.up * lift;
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < 4; i++) L.wheel[k][i] = std::max(-0.10, std::min(0.10, Dot(P(k, i) - c, L.up)));
    L.pos = L.base + c * 0.001;
    return L;
}
static V3 LunoOnMoon(const Body& w, double s, double spin) { return BodyFixedToWorld(w, LunoAt(w, s).pos, spin); }
static bool LunoActive(double s) { return s >= LUNO_FROM && s < 86400; }   // その後の 10 km あまりの走行は描かないので、最初の 1 日だけ
static bool HeliActive(double s) { return s >= HELI_DEPLOY; }   // 2024 年 1 月に飛べなくなった後も、最後の着陸地点にある
static int MarsIndex(const std::vector<Body>& B) {
    static int k = -1;
    for (size_t i = 0; k < 0 && i < B.size(); i++)
        if (std::strcmp(B[i].d.en, "Mars") == 0) k = (int)i;
    return k;
}
// フィラエ: 切り離しから s 秒の、核の中心からの位置（自転角 spin の時）。rel0: 切り離しの時の、ロゼッタの取り付け位置とのずれ。降りるにつれて消す
// （ロゼッタの軌跡は別のデータで、核の自転軸の向きも 0.4° 違うため）
static V3 PhilaeOnComet(const Body& w, double s, double spin, V3 rel0) {
    double p[3];
    PhilaeFixed(s, p);
    const double k = std::max(0.0, std::min(1.0, 1 - s / PHILAE_TD1));
    return BodyFixedToWorld(w, V3(p[0], p[2], -p[1]), spin) + rel0 * (k * k);
}
struct PhilaeLink { int comet = -1, rosetta = -1; bool ok = false; V3 rel0, sep, mount; };   // sep: 離れていく向き、mount: ロゼッタからの取り付け位置
static PhilaeLink g_philae;
static V3 PosAt(const std::vector<Body>& B, int i, double t);
static double SpinAt(const std::vector<Body>& B, int i, double t);
static const PhilaeLink& PhilaeOf(const std::vector<Body>& B) {
    PhilaeLink& L = g_philae;
    if (L.ok) return L;
    for (size_t i = 0; i < B.size(); i++) {
        if (B[i].d.spinTable) L.comet = (int)i;
        if (std::strcmp(B[i].d.en, "Rosetta") == 0) L.rosetta = (int)i;
    }
    L.ok = true;
    auto rel = [&](double s) {   // ロゼッタから見た、データの道
        const double t = PHILAE_T0 + s / 86400;
        return PosAt(B, L.comet, t) + PhilaeOnComet(B[L.comet], s, SpinAt(B, L.comet, t), V3()) - PosAt(B, L.rosetta, t);
    };
    const V3 a = rel(0);
    L.sep = Norm(rel(300) - a);
    L.mount = L.sep * 0.00151;
    L.rel0 = L.mount - a;
    return L;
}
static V3 PhilaePosAt(const std::vector<Body>& B, double t) {
    const PhilaeLink& L = PhilaeOf(B);
    const double s = (t - PHILAE_T0) * 86400;
    if (s < 0) return PosAt(B, L.rosetta, t) + L.mount;
    return PosAt(B, L.comet, t) + PhilaeOnComet(B[L.comet], s, SpinAt(B, L.comet, t), L.rel0);
}
// はやぶさ2 のカプセル: 高さ 200 km より下は地球に固定した道、その前は 200 km での位置と速度から戻した二体の軌道。
// 分離の時に、はやぶさ2 の取り付け位置から秒速 20 cm で離れるように、位置と速さのずれを足し、突入までに消す
struct H2cLink { int earth = B_EARTH, craft = -1; bool ok = false; V3 r, v, dir, side, x0, v0; };   // r・v: 200 km での位置 km と速度 km/日、dir: 空気に対して進む向き
static H2cLink g_h2c;
static V3 H2cOnEarth(const Body& e, double s, double spin) {
    double p[3];
    H2cFixed(s, p);
    const double a = e.d.radius, f = e.d.flattening, sl = std::sin(p[0] * DEG), cl = std::cos(p[0] * DEG), lo = p[1] * DEG;
    const double N = a / std::sqrt(1 - f * (2 - f) * sl * sl);
    V3 o((N + p[2]) * cl * std::cos(lo), (N * (1 - f) * (1 - f) + p[2]) * sl, -(N + p[2]) * cl * std::sin(lo));
    const double low = std::max(0.0, std::min(1.0, (4 - p[2]) / 3));   // 地面の近くでは、描いた地表の高さに合わせる
    if (low > 0) {
        const V3 u = Norm(o);
        o = o + u * ((LanderSurfR(e, u) + p[2] - H2C_PATH[sizeof H2C_PATH / sizeof H2C_PATH[0] - 1][3] + 0.00007 - Len(o)) * low);
    }
    return BodyFixedToWorld(e, o, spin);
}
static const H2cLink& H2cOf(const std::vector<Body>& B) {
    H2cLink& L = g_h2c;
    if (L.ok) return L;
    for (size_t i = 0; i < B.size(); i++)
        if (std::strcmp(B[i].d.en, "Hayabusa2") == 0) L.craft = (int)i;
    L.ok = true;
    const Body& e = B[B_EARTH];
    const double te = H2C_T0 + H2C_ENTRY / 86400;
    L.r = H2cOnEarth(e, H2C_ENTRY, SpinAt(B, B_EARTH, te));
    const V3 up = Norm(L.r), east = Norm(Cross(e.pole, up)), north = Cross(up, east), va = east * H2C_V[0] + north * H2C_V[1] + up * H2C_V[2];
    L.dir = Norm(va);
    L.v = (va + Cross(e.pole, L.r) * (2 * PI / (e.d.rotPeriod * 86400))) * 86400;
    const double mu = 398600.4418 * 86400.0 * 86400.0;
    auto rel = [&](double s) { return KeplerProp(L.r, L.v, (s - H2C_ENTRY) / 86400, mu) + PosAt(B, B_EARTH, H2C_T0 + s / 86400) - PosAt(B, L.craft, H2C_T0 + s / 86400); };
    const V3 sun = Norm(PosAt(B, B_SUN, H2C_T0) - PosAt(B, B_EARTH, H2C_T0));
    L.side = Norm(sun - L.dir * Dot(sun, L.dir));   // はやぶさ2 のアンテナの面を向ける側
    L.x0 = L.dir * 0.00092 - L.side * 0.0002 - rel(0);
    L.v0 = L.dir * 0.0002 - (rel(30) - rel(-30)) * (1 / 60.0);
    return L;
}
static V3 H2cPosAt(const std::vector<Body>& B, double t) {
    const H2cLink& L = H2cOf(B);
    const double s = (t - H2C_T0) * 86400;
    if (s < 0) return PosAt(B, L.craft, t) + L.dir * 0.00092 - L.side * 0.0002;
    if (s >= H2C_ENTRY) return PosAt(B, B_EARTH, t) + H2cOnEarth(B[B_EARTH], s, SpinAt(B, B_EARTH, t));
    const double u = s / H2C_ENTRY, k = (1 - u) * (1 - u);
    return PosAt(B, B_EARTH, t) + KeplerProp(L.r, L.v, (s - H2C_ENTRY) / 86400, 398600.4418 * 86400.0 * 86400.0) + (L.x0 + (L.v0 + L.x0 * (2 / H2C_ENTRY)) * s) * k;
}
static bool H2cActive(double t) { const double s = (t - H2C_T0) * 86400; return s >= H2C_FROM && s <= H2C_TO; }   // 着地の約 5 時間後に回収された
static bool PhilaeActive(double t) { return (t - PHILAE_T0) * 86400 >= PHILAE_FROM; }   // 今も核の上にある
// 着陸機 li の時刻 t の位置。bodyAt(i), spinAt(i): その時刻の天体の位置と自転角
template <class F, class G>
static V3 LanderPosAt(const std::vector<Body>& B, int li, double t, F bodyAt, G spinAt, bool* active) {
    LoadLanderTracks();
    const LanderDef& L = LANDERS[li];
    int k = LanderWorld(B, li);
    double s = (t - L.t0) * 86400;
    *active = false;
    if (k < 0 || !L.track) return V3();
    if (L.kind == LK_VENERA && s < 0) {   // 大気に入る前。最後の 10 分で、表の始まりの点へなめらかに寄せる
        *active = s >= VENERA9_SEP;
        s = std::max(s, VENERA9_SEP);   // 切り離す前は積まれている（何年も前まで戻すと、計算が発散する）
        const double w = std::max(0.0, 1 + s / 600);
        V3 p = VeneraCoast(s);
        if (w > 0) p = p + (LanderOnTrack(B[k], L, 0, spinAt(k) + 2 * PI * -s / 86400 / B[k].d.rotPeriod) - VeneraCoast(0)) * (w * w * (3 - 2 * w));
        return bodyAt(k) + p;
    }
    bool coast = li == 0 && g_huygensCoast && s >= g_huygensCoast[0][0] && s < L.track[0][0];
    *active = coast || s >= L.track[0][0];
    const Body& w = B[k];
    if (!coast) return bodyAt(k) + LanderOnTrack(w, L, s, spinAt(k));
    // 土星から見た位置で飛び、大気に入る 3 日前から 1 日前にかけてシミュレータのタイタンからの位置へ移す（シミュレータの
    // タイタンの位置の誤差の分）。最後の 1 時間で、予測の軌道と大気に入った所からの再構成の道（43 km 離れている）をつなぐ
    V3 fromTitan, titan;
    HuygensCoast(s, &fromTitan, &titan);
    double e = L.track[0][0];
    double wt = std::max(0.0, std::min(1.0, (s - (e - 3 * 86400.0)) / (2 * 86400.0)));
    V3 sat = bodyAt(B_SATURN);
    V3 p = sat + titan + fromTitan + (bodyAt(k) - sat - titan) * (wt * wt * (3 - 2 * wt));
    // 切り離した時は、カッシーニの位置から始める（ホイヘンスの惰性飛行は予測の軌道、カッシーニは再構成の軌道で、切り離しの時に
    // 1,000 km ほど離れている）。そのずれを HUYGENS_JOIN_DAYS 日かけて 0 にする
    double wr = (s - g_huygensCoast[0][0]) / (HUYGENS_JOIN_DAYS * 86400);
    if (wr < 1) {
        wr = std::max(0.0, wr);
        p = p + HuygensReleaseOffset() * (1 - wr * wr * (3 - 2 * wr));
    }
    double wj = std::max(0.0, std::min(1.0, (s - (e - 3600)) / 3600));
    if (wj > 0) {
        V3 fe, te;
        HuygensCoast(e, &fe, &te);
        double rp = w.d.rotPeriod == 0 ? w.d.moonPeriod : w.d.rotPeriod;
        p = p + (LanderOnTrack(w, L, e, spinAt(k) + 2 * PI * (e - s) / 86400 / rp) - fe) * (wj * wj * (3 - 2 * wj));
    }
    return p;
}
// 着地した後のローバーの向き: 最後に走ってきた向き（ワールド座標。まだ走っていなければ 0）
static V3 LanderDriveDir(const std::vector<Body>& B, int li, double t) {
    const LanderDef& L = LANDERS[li];
    int k = LanderWorld(B, li);
    double s = (t - L.t0) * 86400;
    if (k < 0 || !L.track || !L.drive || s < L.drive[0][0]) return V3();
    int i = 0;
    while (i < L.nDrive - 2 && L.drive[i + 1][0] < s) i++;
    const Body& w = B[k];
    V3 p = LanderOnTrack(w, L, s, w.spin);
    for (int j = i; j >= 0; j--) {   // 0.5 m より離れた所まで戻る
        V3 q = LanderOnTrack(w, L, L.drive[j][0], w.spin);
        if (Len(p - q) > 0.0005) return Norm(p - q);
    }
    return V3();
}
// 着陸機 li の時刻 t の、降りる天体の表面に対する速度 km/s（天体の位置と自転角は今の値のまま）
static V3 LanderVelocity(const std::vector<Body>& B, int li, double t) {
    bool act;
    auto pos = [&](int i) { return B[i].pos; };
    auto spin = [&](int i) { return B[i].spin; };
    return LanderPosAt(B, li, t + 0.5 / 86400, pos, spin, &act) - LanderPosAt(B, li, t - 0.5 / 86400, pos, spin, &act);
}

// 実際の形の面を、中心から見た向きの升（緯度 × 経度）に分けておく。面が少しでも掛かる升には全部入れる
static const int SHAPE_LAT = 96, SHAPE_LON = 192;
static void BuildShapeGrid(Shape& sh) {
    const size_t nf = sh.idx.size() / 3;
    sh.ball.resize(nf * 4);
    std::vector<std::vector<uint32_t>> bins(SHAPE_LAT * SHAPE_LON);
    for (size_t k = 0; k < nf; k++) {
        V3 p[3], c, u;
        for (int j = 0; j < 3; j++) {
            const float* v = &sh.vert[sh.idx[k * 3 + j] * 3];
            p[j] = V3(v[0], v[1], v[2]);
            c = c + p[j] * (1.0 / 3);
            u = u + Norm(p[j]);
        }
        u = Norm(u);
        double r = 0, ang = 0;
        for (const V3& q : p) {
            r = std::max(r, Len(q - c));
            ang = std::max(ang, std::acos(std::max(-1.0, std::min(1.0, Dot(Norm(q), u)))));
        }
        const float ball[4] = {(float)c.x, (float)c.y, (float)c.z, (float)(r * 1.0001)};
        std::copy(ball, ball + 4, &sh.ball[k * 4]);
        ang += 1e-4;
        const double lat = std::asin(std::max(-1.0, std::min(1.0, u.y))), lon = std::atan2(u.z, u.x);
        const double dLon = std::fabs(lat) + ang >= PI / 2 - 1e-3 ? PI : std::asin(std::min(1.0, std::sin(ang) / std::cos(lat)));
        const int i0 = std::max(0, (int)std::floor((lat - ang + PI / 2) / PI * SHAPE_LAT)), i1 = std::min(SHAPE_LAT - 1, (int)std::floor((lat + ang + PI / 2) / PI * SHAPE_LAT));
        const int j0 = (int)std::floor((lon - dLon) / (2 * PI) * SHAPE_LON), j1 = std::min(j0 + SHAPE_LON - 1, (int)std::floor((lon + dLon) / (2 * PI) * SHAPE_LON));
        for (int i = i0; i <= i1; i++)
            for (int j = j0; j <= j1; j++) bins[i * SHAPE_LON + ((j % SHAPE_LON) + SHAPE_LON) % SHAPE_LON].push_back((uint32_t)k);
    }
    sh.cell.assign(1, 0);
    for (const auto& b : bins) {
        sh.tri.insert(sh.tri.end(), b.begin(), b.end());
        sh.cell.push_back((uint32_t)sh.tri.size());
    }
}
static V3 ShapeVertex(const Shape& sh, size_t i) {
    const float* v = &sh.vert[sh.idx[i] * 3];
    return V3(v[0], v[1], v[2]);
}
// 描いている面の、中心から向き u（本体の座標系の単位ベクトル）の半径 km。張り出しで何枚も重なる所は一番外側。面が無ければ 0。
// 中心からの距離 d を渡すと、その点の足元の地面（張り出しの下なら、その下の地面。点が中身の中なら、すぐ外側の面）
static double ShapeMeshRadius(const Shape& sh, V3 u, double d = -1) {
    const int i = std::max(0, std::min(SHAPE_LAT - 1, (int)((std::asin(std::max(-1.0, std::min(1.0, u.y))) / PI + 0.5) * SHAPE_LAT)));
    const int j = ((int)std::floor(std::atan2(u.z, u.x) / (2 * PI) * SHAPE_LON) + SHAPE_LON) % SHAPE_LON;
    double best = 0, below = 0, above = 0;
    bool inside = false;
    for (uint32_t n = sh.cell[i * SHAPE_LON + j]; n < sh.cell[i * SHAPE_LON + j + 1]; n++) {
        const size_t k = (size_t)sh.tri[n] * 3;
        const V3 A = ShapeVertex(sh, k), E1 = ShapeVertex(sh, k + 1) - A, E2 = ShapeVertex(sh, k + 2) - A, H = Cross(u, E2), T0 = A * -1.0, Q = Cross(T0, E1);
        const double det = Dot(E1, H);
        if (std::fabs(det) < 1e-15) continue;
        const double U = Dot(T0, H) / det, W = Dot(u, Q) / det;
        if (U < -1e-6 || W < -1e-6 || U + W > 1 + 1e-6) continue;
        const double r = Dot(E2, Q) / det;
        best = std::max(best, r);
        if (r <= 0 || d < 0) continue;
        if (r <= d) below = std::max(below, r);
        else if (above == 0 || r < above) above = r, inside = Dot(Cross(E1, E2), u) > 0;   // すぐ上の面が外向きなら、中身の中
    }
    if (d < 0) return best;
    return inside ? above : below > 0 ? below : best;
}
// 三角形 ABC の、点 p に一番近い点
static V3 TriangleNearest(V3 p, V3 A, V3 B, V3 C) {
    auto seg = [&](V3 a, V3 b) {
        const V3 e = b - a;
        const double q = Dot(e, e);
        return a + e * (q > 0 ? std::max(0.0, std::min(1.0, Dot(p - a, e) / q)) : 0.0);
    };
    const V3 n = Cross(B - A, C - A);
    const double nn = Dot(n, n);
    if (nn > 0 && Dot(Cross(B - A, p - A), n) >= 0 && Dot(Cross(C - B, p - B), n) >= 0 && Dot(Cross(A - C, p - C), n) >= 0)
        return p - n * (Dot(p - A, n) / nn);
    V3 r = seg(A, B);
    for (const V3& s : {seg(B, C), seg(C, A)})
        if (Dot(s - p, s - p) < Dot(r - p, r - p)) r = s;
    return r;
}
// 面の、点 q（本体の座標系）に一番近い点を探す。距離が best より近い時だけ、near と best を書き替える
static void ShapeNearest(const Shape& sh, V3 q, double* best, V3* near) {
    for (size_t k = 0; k * 4 < sh.ball.size(); k++) {
        const float* c = &sh.ball[k * 4];
        const double x = q.x - c[0], y = q.y - c[1], z = q.z - c[2], m = *best + c[3];
        if (x * x + y * y + z * z >= m * m) continue;
        const V3 p = TriangleNearest(q, ShapeVertex(sh, k * 3), ShapeVertex(sh, k * 3 + 1), ShapeVertex(sh, k * 3 + 2));
        const double l = Len(p - q);
        if (l < *best) *best = l, *near = p;
    }
}

// 実際の形の天体の、点 q（本体の座標系）から向き u（単位）の日光が届く割合。q のまわり r km の 5 点から調べ、影の縁で急に変わらないようにする
static double ShapeSunny(const Shape& sh, V3 q, V3 u, double r) {
    const V3 a = Norm(Cross(std::fabs(u.y) < 0.9 ? V3(0, 1, 0) : V3(1, 0, 0), u)), b = Cross(u, a);
    const V3 from[5] = {q, q + a * r, q - a * r, q + b * r, q - b * r};
    bool hid[5] = {};
    int left = 5;
    for (size_t k = 0; k * 4 < sh.ball.size() && left > 0; k++) {
        const float* c = &sh.ball[k * 4];
        const V3 m = V3(c[0], c[1], c[2]) - q;
        const double t = Dot(m, u), R = c[3] + r;
        if (t < -R || Dot(m, m) - t * t > R * R) continue;
        const V3 A = ShapeVertex(sh, k * 3), E1 = ShapeVertex(sh, k * 3 + 1) - A, E2 = ShapeVertex(sh, k * 3 + 2) - A, H = Cross(u, E2);
        const double det = Dot(E1, H);
        if (std::fabs(det) < 1e-15) continue;
        for (int i = 0; i < 5; i++) {
            if (hid[i]) continue;
            const V3 T = from[i] - A, Q = Cross(T, E1);
            const double U = Dot(T, H) / det, W = Dot(u, Q) / det;
            if (U < 0 || W < 0 || U + W > 1 || Dot(E2, Q) / det <= 0) continue;
            hid[i] = true;
            left--;
        }
    }
    return left / 5.0;
}

static void LoadShapes() {
    EmbeddedFile f = ShapesBin();
    const unsigned char* p = f.data;
    const unsigned char* end = f.data + f.size;
    auto rd = [&](void* dst, size_t n) { if (p + n > end) return false; std::memcpy(dst, p, n); p += n; return true; };
    uint32_t count = 0;
    if (!rd(&count, 4)) return;
    for (uint32_t k = 0; k < count; k++) {
        char name[33] = {0};
        float scale;
        uint32_t nv, nf;
        uint16_t nlon, nlat;
        if (!rd(name, 32) || !rd(&scale, 4) || !rd(&nv, 4) || !rd(&nf, 4) || !rd(&nlon, 2) || !rd(&nlat, 2)) return;
        Shape sh;
        sh.name = name;
        std::vector<int16_t> v(nv * 3);
        std::vector<uint16_t> fi(nf * 3);
        sh.rad.resize((size_t)nlon * nlat);
        if (!rd(v.data(), v.size() * 2) || !rd(fi.data(), fi.size() * 2) || !rd(sh.rad.data(), sh.rad.size() * 4)) return;
        sh.nlon = nlon;
        sh.nlat = nlat;
        // モデルの (x, y, z: 北) → 本体の座標系 (X = x, Y = z, Z = -y)。km のまま（描画時に半径で割る）
        sh.vert.resize(nv * 3);
        for (uint32_t i = 0; i < nv; i++) {
            sh.vert[i * 3] = v[i * 3] * scale;
            sh.vert[i * 3 + 1] = v[i * 3 + 2] * scale;
            sh.vert[i * 3 + 2] = -v[i * 3 + 1] * scale;
        }
        sh.idx.assign(fi.begin(), fi.end());
        sh.norm.assign(nv * 3, 0.0f);
        for (uint32_t t = 0; t < nf; t++) {
            const float* a = &sh.vert[fi[t * 3] * 3];
            const float* b = &sh.vert[fi[t * 3 + 1] * 3];
            const float* c = &sh.vert[fi[t * 3 + 2] * 3];
            Vector3 n = Vector3CrossProduct({b[0] - a[0], b[1] - a[1], b[2] - a[2]}, {c[0] - a[0], c[1] - a[1], c[2] - a[2]});
            for (int j = 0; j < 3; j++) {
                float* q = &sh.norm[fi[t * 3 + j] * 3];
                q[0] += n.x; q[1] += n.y; q[2] += n.z;
            }
        }
        for (uint32_t i = 0; i < nv; i++) {
            Vector3 n = Vector3Normalize({sh.norm[i * 3], sh.norm[i * 3 + 1], sh.norm[i * 3 + 2]});
            sh.norm[i * 3] = n.x; sh.norm[i * 3 + 1] = n.y; sh.norm[i * 3 + 2] = n.z;
        }
        for (float r : sh.rad) sh.rmax = std::max(sh.rmax, r);
        for (uint32_t i = 0; i < nv; i++) sh.rmax = std::max(sh.rmax, Vector3Length({sh.vert[i * 3], sh.vert[i * 3 + 1], sh.vert[i * 3 + 2]}));
        BuildShapeGrid(sh);
        g_shapes.push_back(std::move(sh));
    }
}

// 描画用のメッシュ（半径 1 の単位）
static Mesh ShapeMesh(const Shape& sh, double radius) {
    Mesh m = {0};
    int nv = (int)sh.vert.size() / 3;
    m.vertexCount = nv;
    m.triangleCount = (int)sh.idx.size() / 3;
    m.vertices = (float*)MemAlloc(nv * 3 * sizeof(float));
    m.normals = (float*)MemAlloc(nv * 3 * sizeof(float));
    m.texcoords = (float*)MemAlloc(nv * 2 * sizeof(float));
    m.indices = (unsigned short*)MemAlloc(sh.idx.size() * sizeof(unsigned short));
    for (int i = 0; i < nv * 3; i++) {
        m.vertices[i] = (float)(sh.vert[i] / radius);
        m.normals[i] = sh.norm[i];
    }
    std::memset(m.texcoords, 0, nv * 2 * sizeof(float));
    std::memcpy(m.indices, sh.idx.data(), sh.idx.size() * sizeof(unsigned short));
    UploadMesh(&m, false);
    return m;
}

static V3 PlanetOrbitPoint(const BodyDef& d, double E) {
    double a = d.a_au * AU_KM, e = d.e;
    double w = (d.varpi - d.node) * DEG, O = d.node * DEG, I = d.inc * DEG;
    double xp = a * (std::cos(E) - e), yp = a * std::sqrt(1 - e * e) * std::sin(E);
    double cw = std::cos(w), sw = std::sin(w), cO = std::cos(O), sO = std::sin(O), cI = std::cos(I), sI = std::sin(I);
    double x = (cw * cO - sw * sO * cI) * xp + (-sw * cO - cw * sO * cI) * yp;
    double y = (cw * sO + sw * cO * cI) * xp + (-sw * sO + cw * cO * cI) * yp;
    double z = (sw * sI) * xp + (cw * sI) * yp;
    return EclToRender(x, y, z);
}

// 1962.25 年からの ΔT（地球時 − UT1）の観測値 [秒]（0.25 年ごと）。JPL Horizons の TDB − UTC から、IERS EOP 20 C04 の UT1 − UTC を
// 引いた値（DELTA_T_LAST まで。線形の補間の誤差は 0.03 秒以下）。DELTA_T_SLOPE は最後の 1.6 年の変化 秒/年。
// この 4 つは tools/update_time_data.py が書き換える（tools/run_checks.py は、観測値の終わりが 1 年より古いと FAIL）
static const char* const DELTA_T_LAST = "2026-11-21";
static const double DELTA_T_SLOPE = 0.054;
static const double DELTA_T_Y0 = 1962.25;
static const double DELTA_T_OBS[] = {
    34.12, 34.24, 34.33, 34.47, 34.60, 34.74, 34.84, 35.03, 35.23, 35.40, 35.53, 35.74,
    35.95, 36.15, 36.32, 36.54, 36.78, 37.00, 37.19, 37.43, 37.67, 37.89, 38.06, 38.30,
    38.53, 38.76, 38.96, 39.20, 39.46, 39.71, 39.92, 40.18, 40.46, 40.71, 40.91, 41.17,
    41.43, 41.69, 41.93, 42.23, 42.54, 42.83, 43.07, 43.37, 43.68, 43.96, 44.20, 44.48,
    44.74, 45.00, 45.21, 45.48, 45.74, 45.99, 46.19, 46.46, 46.73, 47.00, 47.24, 47.52,
    47.78, 48.04, 48.25, 48.53, 48.84, 49.10, 49.31, 49.59, 49.86, 50.11, 50.30, 50.54,
    50.77, 50.98, 51.15, 51.38, 51.60, 51.81, 51.96, 52.17, 52.37, 52.58, 52.73, 52.96,
    53.23, 53.44, 53.58, 53.79, 53.95, 54.09, 54.19, 54.34, 54.49, 54.64, 54.72, 54.87,
    55.00, 55.11, 55.19, 55.32, 55.47, 55.58, 55.67, 55.82, 55.97, 56.09, 56.16, 56.30,
    56.43, 56.57, 56.67, 56.86, 57.05, 57.22, 57.37, 57.57, 57.78, 57.96, 58.11, 58.31,
    58.54, 58.74, 58.90, 59.12, 59.36, 59.59, 59.76, 59.98, 60.21, 60.40, 60.56, 60.79,
    61.03, 61.25, 61.40, 61.63, 61.82, 62.00, 62.12, 62.29, 62.48, 62.66, 62.79, 62.97,
    63.15, 63.29, 63.34, 63.47, 63.57, 63.66, 63.71, 63.83, 63.91, 63.98, 64.01, 64.09,
    64.16, 64.21, 64.22, 64.30, 64.38, 64.41, 64.42, 64.47, 64.53, 64.55, 64.54, 64.57,
    64.62, 64.65, 64.64, 64.69, 64.76, 64.80, 64.79, 64.85, 64.92, 64.99, 65.04, 65.15,
    65.25, 65.34, 65.37, 65.46, 65.55, 65.63, 65.67, 65.78, 65.86, 65.95, 65.98, 66.07,
    66.17, 66.24, 66.24, 66.32, 66.40, 66.47, 66.51, 66.60, 66.70, 66.77, 66.81, 66.91,
    67.03, 67.13, 67.17, 67.28, 67.39, 67.49, 67.53, 67.64, 67.76, 67.86, 67.95, 68.10,
    68.27, 68.40, 68.46, 68.59, 68.72, 68.83, 68.87, 68.97, 69.05, 69.11, 69.13, 69.22,
    69.31, 69.36, 69.34, 69.36, 69.41, 69.42, 69.36, 69.36, 69.36, 69.35, 69.29, 69.29,
    69.29, 69.25, 69.19, 69.20, 69.21, 69.22, 69.17, 69.18, 69.20, 69.19, 69.12, 69.14,
    69.15, 69.14, 69.09, 69.11, 69.14, 69.17, 69.21};
// ΔT（地球の自転の遅れ。地球時 − 世界時）日。惑星・地球・月の位置は地球時で、自転は世界時で求める。
// 紀元前 500 年〜西暦 1961 年は Espenak & Meeus の多項式（NASA の日食表と同じ。紀元前 500 年で約 4.8 時間）、1962.25 年から
// DELTA_T_LAST までは上の観測値（2026 年で約 69 秒）、その後は 2150 年へつなぐ予測、紀元前 500 年より前と 2150 年より後は
// Morrison & Stephenson (2004) の放物線 −20 + 32u² 秒（u は 1820 年からの世紀。境目でつながる）。
// 2.92.0 までは 2005 年からも多項式で、観測より 2015 年で 1.5 秒、2022 年で 4 秒、2026 年で 6 秒大きかった
static double DeltaTSeconds(double y) {
    auto par = [](double y) { double u = (y - 1820) / 100; return -20 + 32 * u * u; };
    if (y < -500 || y >= 2150) return par(y);
    double u, t;
    if (y < 500) {
        u = y / 100;
        return 10583.6 - 1014.41 * u + 33.78311 * u * u - 5.952053 * u * u * u - 0.1798452 * std::pow(u, 4) + 0.022174192 * std::pow(u, 5) +
               0.0090316521 * std::pow(u, 6);
    }
    if (y < 1600) {
        u = (y - 1000) / 100;
        return 1574.2 - 556.01 * u + 71.23472 * u * u + 0.319781 * u * u * u - 0.8503463 * std::pow(u, 4) - 0.005050998 * std::pow(u, 5) +
               0.0083572073 * std::pow(u, 6);
    }
    if (y < 1700) { t = y - 1600; return 120 - 0.9808 * t - 0.01532 * t * t + t * t * t / 7129; }
    if (y < 1800) { t = y - 1700; return 8.83 + 0.1603 * t - 0.0059285 * t * t + 0.00013336 * t * t * t - std::pow(t, 4) / 1174000; }
    if (y < 1860) {
        t = y - 1800;
        return 13.72 - 0.332447 * t + 0.0068612 * t * t + 0.0041116 * t * t * t - 0.00037436 * std::pow(t, 4) + 0.0000121272 * std::pow(t, 5) -
               0.0000001699 * std::pow(t, 6) + 0.000000000875 * std::pow(t, 7);
    }
    if (y < 1900) { t = y - 1860; return 7.62 + 0.5737 * t - 0.251754 * t * t + 0.01680668 * t * t * t - 0.0004473624 * std::pow(t, 4) + std::pow(t, 5) / 233174; }
    if (y < 1920) { t = y - 1900; return -2.79 + 1.494119 * t - 0.0598939 * t * t + 0.0061966 * t * t * t - 0.000197 * std::pow(t, 4); }
    if (y < 1941) { t = y - 1920; return 21.20 + 0.84493 * t - 0.076100 * t * t + 0.0020936 * t * t * t; }
    if (y < 1961) { t = y - 1950; return 29.07 + 0.407 * t - t * t / 233 + t * t * t / 2547; }
    const int N = sizeof(DELTA_T_OBS) / sizeof(DELTA_T_OBS[0]);
    const double y1 = DELTA_T_Y0 + (N - 1) * 0.25;
    if (y < DELTA_T_Y0) {   // 1961〜1962.25 年: 多項式から観測値へ少しずつ移る（境目の差は 0.13 秒）
        t = y - 1975;
        double em = 45.45 + 1.067 * t - t * t / 260 - t * t * t / 718, w = std::max(0.0, y - (DELTA_T_Y0 - 1));
        return em * (1 - w) + DELTA_T_OBS[0] * w;
    }
    if (y <= y1) {
        double f = (y - DELTA_T_Y0) * 4;
        int k = std::min((int)f, N - 2);
        return DELTA_T_OBS[k] + (DELTA_T_OBS[k + 1] - DELTA_T_OBS[k]) * (f - k);
    }
    // 観測の後〜2150 年: 最後の観測値と最近の変化（DELTA_T_SLOPE）から、2150 年の放物線の値と傾きへ 3 次式でつなぐ（予測なので
    // 不確か。2050 年で約 87 秒、2100 年で約 198 秒）
    double h = 2150 - y1, s = (y - y1) / h, s2 = s * s, s3 = s2 * s;
    double p1 = par(2150), d1 = 0.64 * (2150 - 1820) / 100 * h;   // 放物線の傾き 0.64u 秒/年 × h
    return (2 * s3 - 3 * s2 + 1) * DELTA_T_OBS[N - 1] + (s3 - 2 * s2 + s) * DELTA_T_SLOPE * h + (-2 * s3 + 3 * s2) * p1 + (s3 - s2) * d1;
}
static double DeltaTDays(double tDays) { return DeltaTSeconds(2000 + tDays / 365.25) / 86400.0; }

// 惑星の位置: VSOP87A（src/vsop87_data.h）。k は VSOP_NAMES（src/solar_data.h）の番号（地球は地球と月の重心）、
// tt は地球時の J2000 からの日数。太陽中心の位置 km
static V3 VsopSeries(int k, double tt) {
    double t = tt / 365250.0, xyz[3];
    for (int c = 0; c < 3; c++) {
        double s = 0, tp = 1;
        for (int p = 0; p < 6; p++, tp *= t) {
            double sp = 0;
            for (int i = VSOP_INDEX[k][c][p]; i < VSOP_INDEX[k][c][p + 1]; i++) sp += VSOP_TERMS[i].a * std::cos(VSOP_TERMS[i].b + VSOP_TERMS[i].c * t);
            s += sp * tp;
        }
        xyz[c] = s * AU_KM;
    }
    return EclToRender(xyz[0], xyz[1], xyz[2]);
}
// 級数は項が多く、イベントを探す時などに近い時刻を何千回も計算するので、惑星ごとに決まった間隔の時刻（格子点）の値を
// 覚えておき、まわりの 4 点の 3 次式で補間する。格子は時刻だけで決まるので、計算の順番で結果は変わらない（補間の誤差は 0.1 km 以下）
static V3 VsopPos(int k, double tt) {
    static const double STEP[8] = {0.125, 0.5, 0.5, 1, 4, 4, 8, 8};   // 日
    struct Slot { long n; V3 p; };
    static Slot cache[8][16];
    static bool init = false;
    if (!init) {
        for (auto& row : cache)
            for (Slot& s : row) s.n = LONG_MIN;
        init = true;
    }
    double h = STEP[k], f = tt / h;
    long n0 = (long)std::floor(f);
    double u = f - n0;
    V3 P[4];
    for (int j = 0; j < 4; j++) {
        long n = n0 - 1 + j;
        Slot& s = cache[k][n & 15];
        if (s.n != n) {
            s.n = n;
            s.p = VsopSeries(k, n * h);
        }
        P[j] = s.p;
    }
    return P[0] * (-u * (u - 1) * (u - 2) / 6) + P[1] * ((u + 1) * (u - 1) * (u - 2) / 2) + P[2] * (-(u + 1) * u * (u - 2) / 2) +
           P[3] * ((u + 1) * u * (u - 1) / 6);
}

// 水星〜火星（地球は地球と月の重心）の、上の級数と Horizons（DE441）の差（assets/probes.bin の "VSOP " + 英語名の軌跡。
// tools/make_probe_assets.py の VSOP_FIX。間引きの誤差 50 km まで）。級数だけでは 紀元前 2900 年で 4〜8″、1500〜2500 年でも 1.5″ ほど
// ずれていた（2.95.0 まで）。時刻は力学時、位置・速度は描画座標 km・km/日。範囲（紀元前 3001 年〜西暦 3001 年）の外は端の差のまま
struct VsopFixTrack { std::vector<double> t; std::vector<V3> p, v; };
static VsopFixTrack g_vsopFix[4];
// 月の式（MoonGeoPos）と Horizons（DE441）の地球から見た月の差（assets/probes.bin の "Moon series"。tools/make_probe_assets.py の
// MOON_FIX。間引きの誤差 5 km まで）。式だけでは 2000 年の前後で最大 30 km ほど、紀元前 3000 年で 270 km（地球から 140″）ずれていた
// （2.96.0 まで）。時刻は力学時。範囲の外は端の差のまま
static VsopFixTrack g_moonFix;
static V3 HermiteAt(const std::vector<double>& T, const std::vector<V3>& P, const std::vector<V3>& Vel, double t);
static V3 VsopFix(int k, double tt) {
    if (k < 0 || k >= 4 || g_vsopFix[k].t.size() < 2) return V3();
    const VsopFixTrack& f = g_vsopFix[k];
    return HermiteAt(f.t, f.p, f.v, std::min(std::max(tt, f.t.front()), f.t.back()));
}
static V3 MoonFix(double tt) {
    const VsopFixTrack& f = g_moonFix;
    if (f.t.size() < 2) return V3();
    return HermiteAt(f.t, f.p, f.v, std::min(std::max(tt, f.t.front()), f.t.back()));
}

// 歳差（IAU 1976、Lieske et al. 1977）: J2000 の平均赤道から時刻 t の平均赤道への回転の逆 Pᵀ を、描画座標のベクトル v に
// 掛ける。地球の向き（自転軸と赤道）を J2000 の向きから回すのに使う。何千年も離れると自転軸の向きが十数度変わる
static V3 PrecessFromJ2000TT(V3 v, double T) {   // T: 地球時の J2000 からの世紀
    double as = DEG / 3600.0;
    double zeta = (2306.2181 * T + 0.30188 * T * T + 0.017998 * T * T * T) * as;
    double z = (2306.2181 * T + 1.09468 * T * T + 0.018203 * T * T * T) * as;
    double th = (2004.3109 * T - 0.42665 * T * T - 0.041833 * T * T * T) * as;
    V3 ex = EquVecToRender(1, 0, 0), ey = EquVecToRender(0, 1, 0), ez = EquVecToRender(0, 0, 1);
    double x = Dot(v, ex), y = Dot(v, ey), w = Dot(v, ez);   // 赤道座標の成分
    auto r3 = [](double a, double& x, double& y) { double c = std::cos(a), s = std::sin(a), nx = c * x + s * y; y = -s * x + c * y; x = nx; };
    auto r2 = [](double a, double& x, double& z) { double c = std::cos(a), s = std::sin(a), nx = c * x - s * z; z = s * x + c * z; x = nx; };
    r3(z, x, y);     // Pᵀ = R3(ζ) R2(−θ) R3(z)（P = R3(−z) R2(θ) R3(−ζ)）
    r2(-th, x, w);
    r3(zeta, x, y);
    return ex * x + ey * y + ez * w;
}
static V3 PrecessFromJ2000(V3 v, double tDays) { return PrecessFromJ2000TT(v, (tDays + DeltaTDays(tDays)) / 36525.0); }

// ハレー彗星の回帰ごとの軌道（JPL Horizons の 1P/Halley の各回帰の解。紀元前 240 年〜1910 年の 30 回。J2000 黄道）。
// 近日点通過 [J2000 からの日数（地球時）], 近日点距離 [AU], 離心率, 傾斜角・昇交点・近点引数 [deg]。1986 年の近日点より
// 前は回帰ごとの軌道で動かす（隣り合う回帰の間は遠日点の前後でなめらかに移る。PlanetPos）
static const struct { double tp, q, e, i, node, peri; } HALLEY_APPS[] = {
    {-817637.3800, 0.585400, 0.967600, 163.4700, 30.8100, 88.1100},
    {-789706.9300, 0.584500, 0.967700, 163.7000, 32.0600, 89.1100},
    {-761681.0380, 0.585600, 0.967680, 163.3400, 34.0180, 90.7780},
    {-734221.6510, 0.587200, 0.967370, 163.5890, 35.9040, 92.5590},
    {-706355.5400, 0.585100, 0.967550, 163.5770, 36.1290, 92.6520},
    {-678906.0660, 0.583140, 0.967840, 163.4370, 37.2190, 93.6940},
    {-650725.7770, 0.581470, 0.967980, 163.5740, 37.9080, 94.1470},
    {-622629.1020, 0.575910, 0.968750, 163.3670, 39.1110, 95.2410},
    {-593837.1580, 0.577190, 0.968590, 163.5420, 40.5790, 96.5100},
    {-565581.2510, 0.573740, 0.968910, 163.4790, 41.2100, 97.0280},
    {-536635.3700, 0.575590, 0.968710, 163.3940, 41.9740, 97.5820},
    {-508707.0240, 0.580830, 0.968040, 163.4760, 43.2610, 98.7990},
    {-480380.7330, 0.579580, 0.968150, 163.4180, 43.8000, 99.1490},
    {-452756.8290, 0.581840, 0.967850, 163.4430, 44.6870, 99.9970},
    {-424714.2300, 0.582320, 0.967810, 163.4470, 44.9300, 100.1010},
    {-397179.8260, 0.580160, 0.968070, 163.3110, 45.6460, 100.7770},
    {-369006.8120, 0.581910, 0.967890, 163.3990, 46.5610, 101.4840},
    {-341051.5660, 0.574500, 0.968870, 163.1120, 47.6240, 102.4730},
    {-312167.9390, 0.574790, 0.968790, 163.2240, 49.0540, 103.7040},
    {-283880.6770, 0.574210, 0.968840, 163.1920, 49.3040, 103.8490},
    {-254998.9180, 0.572710, 0.968930, 163.0760, 50.1520, 104.5000},
    {-226858.8130, 0.576200, 0.968370, 163.1130, 51.0200, 105.2950},
    {-198522.8670, 0.579700, 0.968000, 162.8900, 51.8660, 105.8350},
    {-171052.2610, 0.581200, 0.967750, 162.9170, 53.0570, 106.9760},
    {-143240.9594, 0.583615, 0.967490, 162.9055, 53.7701, 107.5503},
    {-115889.2206, 0.582621, 0.967933, 162.2649, 55.5669, 109.2214},
    {-87952.4377, 0.584466, 0.967686, 162.3725, 57.2458, 110.7093},
    {-59946.0604, 0.586563, 0.967394, 162.2588, 57.5185, 110.7043},
    {-32763.3215, 0.587208, 0.967302, 162.2186, 58.5629, 111.7371},
};
// 1986 年の近日点通過（地球時の J2000 からの日数。1986-02-09）。ここから後は今の軌道要素だけで動かす
static const double HALLEY_FIT_TP = -5074.05;

// ハレー彗星の回帰 k の軌道の上の位置（tt は地球時の J2000 からの日数）
static V3 HalleyAppPos(const BodyDef& d0, int k, double tt) {
    const auto& h = HALLEY_APPS[k];
    BodyDef d = d0;
    d.a_au = h.q / (1 - h.e); d.e = h.e; d.inc = h.i; d.node = h.node; d.varpi = h.node + h.peri;
    double n = 0.9856076686 / std::pow(d.a_au, 1.5);   // 平均運動 deg/日
    double M = std::remainder(n * (tt - h.tp), 360.0) * DEG;
    double E = M + 0.85 * d.e * (M >= 0 ? 1 : -1);
    for (int i = 0; i < 50; i++) {
        double dE = (E - d.e * std::sin(E) - M) / (1 - d.e * std::cos(E));
        E -= dE;
        if (std::fabs(dE) < 1e-12) break;
    }
    return PlanetOrbitPoint(d, E);
}
static V3 ElementsPos(const BodyDef& d0, double tDays);

static V3 PlanetPos(const BodyDef& d0, double tDays) {
    if (d0.halley && tDays < HALLEY_FIT_TP + 1) {
        // 1986 年の近日点より前は回帰ごとの軌道。隣り合う二つの近日点の間は、中ほどの半分（遠日点の前後。太陽から 約 35 AU を
        // 秒速 1 km ほどで動く）で前の回帰の軌道から後の回帰の軌道へなめらかに移る（近日点の前後はその回帰の軌道のまま。
        // 移らずに切り替えると、遠日点で 0.3〜0.7 AU 跳ぶ）。1910 年の回帰の後は今の軌道要素へ移る
        double tt = tDays + DeltaTDays(tDays);
        const int n = (int)(sizeof HALLEY_APPS / sizeof HALLEY_APPS[0]);
        if (tt <= HALLEY_APPS[0].tp) return HalleyAppPos(d0, 0, tt);
        int k = 0;
        while (k + 1 < n && HALLEY_APPS[k + 1].tp <= tt) k++;
        double t0 = HALLEY_APPS[k].tp, t1 = k + 1 < n ? HALLEY_APPS[k + 1].tp : HALLEY_FIT_TP;
        if (tt >= t1) return ElementsPos(d0, tDays);   // 1986 年の近日点より後の 1 日
        double x = ((tt - t0) / (t1 - t0) - 0.25) / 0.5, w = x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x);
        V3 a = HalleyAppPos(d0, k, tt);
        if (w <= 0) return a;
        V3 b = k + 1 < n ? HalleyAppPos(d0, k + 1, tt) : ElementsPos(d0, tDays);
        return a * (1 - w) + b * w;
    }
    return ElementsPos(d0, tDays);
}
// 軌道要素（と変化率）の位置。水星〜海王星は VSOP87（水星〜火星は Horizons との差を足す）
static V3 ElementsPos(const BodyDef& d0, double tDays) {
    if (d0.parent == 0) tDays += DeltaTDays(tDays);
    if (d0.vsop >= 0) return VsopPos(d0.vsop, tDays) + VsopFix(d0.vsop, tDays);
    // 要素を時刻 t の値へ（JPL の変化率。平均経度の変化率が公転の速さ）
    double T = tDays / 36525.0;
    BodyDef d = d0;
    double Te = std::max(d0.elemT0, std::min(d0.elemT1, T));   // 要素を進める範囲（BodyDef::elemT0・elemT1）の外では端の要素のまま
    d.a_au += d0.da * Te; d.e += d0.de * Te; d.inc += d0.dinc * Te;
    d.varpi += d0.dvarpi * Te; d.node += d0.dnode * Te;
    double L = d0.L0 + (d0.dL != 0 ? d0.dL * T : 360.0 / (365.25 * std::pow(d0.a_au, 1.5)) * tDays) + d0.dL2 * T * T + d0.dL3 * T * T * T;
    double M = std::remainder(L - d.varpi, 360.0) * DEG;  // -π〜π
    // ケプラー方程式（ハレー彗星の e = 0.97 でも収束する初期値）
    double E = M + 0.85 * d.e * (M >= 0 ? 1 : -1);
    for (int i = 0; i < 50; i++) {
        double dE = (E - d.e * std::sin(E) - M) / (1 - d.e * std::cos(E));
        E -= dE;
        if (std::fabs(dE) < 1e-12) break;
    }
    return PlanetOrbitPoint(d, E);
}

// 月の地心位置 km（J2000 黄道系→描画座標）。Meeus『Astronomical Algorithms』第 2 版 47 章（ELP-2000/82 を縮めたもの。
// 経度・距離 60 項、緯度 60 項。精度は経度 約 10″、緯度 約 4″）。係数は soniakeys/meeus（MIT）の表から書き写した。
// 2.97.0 から、これに Horizons との差の軌跡（MoonFix）を足す（tools/moon_series.py がこの式を同じに計算して差を作るので、式を
// 変えたら両方を変える）
struct MoonTermLR { signed char D, M, Mp, F; double l, r; };   // 経度 1e-6 deg、距離 1e-3 km
struct MoonTermB { signed char D, M, Mp, F; double b; };        // 緯度 1e-6 deg
static const MoonTermLR MOON_LR[] = {
    {0, 0, 1, 0, 6288774, -20905355}, {2, 0, -1, 0, 1274027, -3699111}, {2, 0, 0, 0, 658314, -2955968}, {0, 0, 2, 0, 213618, -569925},
    {0, 1, 0, 0, -185116, 48888}, {0, 0, 0, 2, -114332, -3149}, {2, 0, -2, 0, 58793, 246158}, {2, -1, -1, 0, 57066, -152138},
    {2, 0, 1, 0, 53322, -170733}, {2, -1, 0, 0, 45758, -204586}, {0, 1, -1, 0, -40923, -129620}, {1, 0, 0, 0, -34720, 108743},
    {0, 1, 1, 0, -30383, 104755}, {2, 0, 0, -2, 15327, 10321}, {0, 0, 1, 2, -12528, 0}, {0, 0, 1, -2, 10980, 79661},
    {4, 0, -1, 0, 10675, -34782}, {0, 0, 3, 0, 10034, -23210}, {4, 0, -2, 0, 8548, -21636}, {2, 1, -1, 0, -7888, 24208},
    {2, 1, 0, 0, -6766, 30824}, {1, 0, -1, 0, -5163, -8379}, {1, 1, 0, 0, 4987, -16675}, {2, -1, 1, 0, 4036, -12831},
    {2, 0, 2, 0, 3994, -10445}, {4, 0, 0, 0, 3861, -11650}, {2, 0, -3, 0, 3665, 14403}, {0, 1, -2, 0, -2689, -7003},
    {2, 0, -1, 2, -2602, 0}, {2, -1, -2, 0, 2390, 10056}, {1, 0, 1, 0, -2348, 6322}, {2, -2, 0, 0, 2236, -9884},
    {0, 1, 2, 0, -2120, 5751}, {0, 2, 0, 0, -2069, 0}, {2, -2, -1, 0, 2048, -4950}, {2, 0, 1, -2, -1773, 4130},
    {2, 0, 0, 2, -1595, 0}, {4, -1, -1, 0, 1215, -3958}, {0, 0, 2, 2, -1110, 0}, {3, 0, -1, 0, -892, 3258},
    {2, 1, 1, 0, -810, 2616}, {4, -1, -2, 0, 759, -1897}, {0, 2, -1, 0, -713, -2117}, {2, 2, -1, 0, -700, 2354},
    {2, 1, -2, 0, 691, 0}, {2, -1, 0, -2, 596, 0}, {4, 0, 1, 0, 549, -1423}, {0, 0, 4, 0, 537, -1117},
    {4, -1, 0, 0, 520, -1571}, {1, 0, -2, 0, -487, -1739}, {2, 1, 0, -2, -399, 0}, {0, 0, 2, -2, -381, -4421},
    {1, 1, 1, 0, 351, 0}, {3, 0, -2, 0, -340, 0}, {4, 0, -3, 0, 330, 0}, {2, -1, 2, 0, 327, 0},
    {0, 2, 1, 0, -323, 1165}, {1, 1, -1, 0, 299, 0}, {2, 0, 3, 0, 294, 0}, {2, 0, -1, -2, 0, 8752},
};
static const MoonTermB MOON_B[] = {
    {0, 0, 0, 1, 5128122}, {0, 0, 1, 1, 280602}, {0, 0, 1, -1, 277693}, {2, 0, 0, -1, 173237},
    {2, 0, -1, 1, 55413}, {2, 0, -1, -1, 46271}, {2, 0, 0, 1, 32573}, {0, 0, 2, 1, 17198},
    {2, 0, 1, -1, 9266}, {0, 0, 2, -1, 8822}, {2, -1, 0, -1, 8216}, {2, 0, -2, -1, 4324},
    {2, 0, 1, 1, 4200}, {2, 1, 0, -1, -3359}, {2, -1, -1, 1, 2463}, {2, -1, 0, 1, 2211},
    {2, -1, -1, -1, 2065}, {0, 1, -1, -1, -1870}, {4, 0, -1, -1, 1828}, {0, 1, 0, 1, -1794},
    {0, 0, 0, 3, -1749}, {0, 1, -1, 1, -1565}, {1, 0, 0, 1, -1491}, {0, 1, 1, 1, -1475},
    {0, 1, 1, -1, -1410}, {0, 1, 0, -1, -1344}, {1, 0, 0, -1, -1335}, {0, 0, 3, 1, 1107},
    {4, 0, 0, -1, 1021}, {4, 0, -1, 1, 833}, {0, 0, 1, -3, 777}, {4, 0, -2, 1, 671},
    {2, 0, 0, -3, 607}, {2, 0, 2, -1, 596}, {2, -1, 1, -1, 491}, {2, 0, -2, 1, -451},
    {0, 0, 3, -1, 439}, {2, 0, 2, 1, 422}, {2, 0, -3, -1, 421}, {2, 1, -1, 1, -366},
    {2, 1, 0, 1, -351}, {4, 0, 0, 1, 331}, {2, -1, 1, 1, 315}, {2, -2, 0, -1, 302},
    {0, 0, 1, 3, -283}, {2, 1, 1, -1, -229}, {1, 1, 0, -1, 223}, {1, 1, 0, 1, 223},
    {0, 1, -2, -1, -220}, {2, 1, -1, -1, -220}, {1, 0, 1, 1, -185}, {2, -1, -2, -1, 181},
    {0, 1, 2, 1, -177}, {4, 0, -2, -1, 176}, {4, -1, -1, -1, 166}, {1, 0, 1, -1, -164},
    {4, 0, 1, -1, 132}, {1, 0, -1, -1, -119}, {4, -1, 0, -1, 115}, {2, -2, 0, 1, 107},
};

static V3 MoonGeoPos(double tDays) {
    tDays += DeltaTDays(tDays);   // 地球時
    double T = tDays / 36525.0, T2 = T * T, T3 = T2 * T, T4 = T3 * T;
    double Lp = 218.3164477 + 481267.88123421 * T - 0.0015786 * T2 + T3 / 538841 - T4 / 65194000;
    double D = 297.8501921 + 445267.1114034 * T - 0.0018819 * T2 + T3 / 545868 - T4 / 113065000;
    double M = 357.5291092 + 35999.0502909 * T - 0.0001535 * T2 + T3 / 24490000;
    double Mp = 134.9633964 + 477198.8675055 * T + 0.0087414 * T2 + T3 / 69699 - T4 / 14712000;
    double F = 93.2720950 + 483202.0175233 * T - 0.0036539 * T2 - T3 / 3526000 + T4 / 863310000;
    double A1 = 119.75 + 131.849 * T, A2 = 53.09 + 479264.290 * T, A3 = 313.45 + 481266.484 * T;
    double E = 1 - 0.002516 * T - 0.0000074 * T2;
    auto sd = [](double deg) { return std::sin(deg * DEG); };
    auto cd = [](double deg) { return std::cos(deg * DEG); };
    auto ek = [&](int m) { return m == 0 ? 1.0 : (m == 1 || m == -1) ? E : E * E; };   // 太陽の近点角を含む項は離心率の減少で弱まる
    double sl = 3958 * sd(A1) + 1962 * sd(Lp - F) + 318 * sd(A2), sr = 0;
    double sb = -2235 * sd(Lp) + 382 * sd(A3) + 175 * sd(A1 - F) + 175 * sd(A1 + F) + 127 * sd(Lp - Mp) - 115 * sd(Lp + Mp);
    for (const MoonTermLR& t : MOON_LR) {
        double a = D * t.D + M * t.M + Mp * t.Mp + F * t.F, k = ek(t.M);
        sl += t.l * sd(a) * k;
        sr += t.r * cd(a) * k;
    }
    for (const MoonTermB& t : MOON_B) sb += t.b * sd(D * t.D + M * t.M + Mp * t.Mp + F * t.F) * ek(t.M);
    double lam = Lp + sl * 1e-6, bet = sb * 1e-6, r = 385000.56 + sr * 1e-3;
    // 何千年も離れた時の、精密な天体暦（JPL Horizons の DE441）との差を、紀元前 2950 年〜西暦 2800 年の 約 10 年ごと（576 点）の
    // 位置との差に合わせた 3 次式で補正する（紀元前 2950 年で 約 0.14°。残りの差は 2 乗平均 15″、最大 78″）。
    // 2.91.0 までは補正が 100 年に 約 45″ 大きかった。シミュレータの円周率が単精度で、月の角度がその分進んでいたのを打ち消していた
    lam -= (-0.3582 * T - 0.000436 * T2 - 0.0039442 * T3) / 3600.0;
    // λ・β はその日時の黄道と分点から測った値。その日時の黄道傾斜角で赤道座標にして、歳差で J2000 へ戻す
    // （黄道面も 100 年に約 47″ 傾いていくので、何千年も離れると緯度を J2000 の黄道のまま扱うと 0.3° 以上ずれる）
    double eps = 23.43929111 - 0.0130042 * T - 1.64e-7 * T2 + 5.04e-7 * T3;
    double x = r * cd(bet) * cd(lam), y = r * cd(bet) * sd(lam), z = r * sd(bet);
    return PrecessFromJ2000TT(EquVecToRender(x, y * cd(eps) - z * sd(eps), y * sd(eps) + z * cd(eps)), T) + MoonFix(tDays);
}

// 地球の中心。軌道要素は地球と月の重心のものなので、月の位置の分だけずらす（月の質量比 0.0121505）
static V3 EarthPos(const BodyDef& d, double tDays) { return PlanetPos(d, tDays) - MoonGeoPos(tDays) * 0.0121505; }

// ---------------------------------------------------------------- 太陽系の外の恒星（src/nearby_stars.h）
// 系の重心は、元期の位置から等速直線運動（固有運動と視線速度）で動く。連星の星は、重心から相対軌道 × 係数の所にいる
static const double ARCSEC = PI / (180.0 * 3600.0);

// 重心の方向の基底（描画座標）: 太陽から見た方向 u・天の北 n・東 e。元期の値のまま使う（数百年で 0.1° も変わらない）
static void StarBasis(const NearbyStar& s, V3* u, V3* n, V3* e) {
    double ra = s.ra * DEG, dec = s.dec * DEG;
    *u = EquVecToRender(std::cos(dec) * std::cos(ra), std::cos(dec) * std::sin(ra), std::sin(dec));
    *n = EquVecToRender(-std::sin(dec) * std::cos(ra), -std::sin(dec) * std::sin(ra), std::cos(dec));
    *e = EquVecToRender(-std::sin(ra), std::cos(ra), 0);
}
static double StarDistance(const NearbyStar& s) { return PC_KM * 1000.0 / s.plx; }

// 星空の年代（設定）: 恒星と背景の星だけをこの年数だけ先（負なら前）の位置に動かす。惑星などの日時は変えない
static double g_skyEpochYears = 0;
static const double SKY_EPOCHS[] = {-100000, -50000, -20000, -10000, -5000, -1000, 0, 1000, 5000, 10000, 20000, 50000, 100000};
static const int SKY_EPOCH_COUNT = sizeof SKY_EPOCHS / sizeof SKY_EPOCHS[0];

static V3 StarBarycenter(const NearbyStar& s, double tDays) {
    tDays += g_skyEpochYears * 365.25;
    V3 u, n, e;
    StarBasis(s, &u, &n, &e);
    double dist = StarDistance(s);
    double k = 1e-3 * ARCSEC * dist / (365.25 * 86400);   // mas/年 → km/s
    V3 vel = u * s.rv + e * (s.pmra * k) + n * (s.pmdec * k);
    return u * dist + vel * ((tDays - (s.epoch - 2000.0) * 365.25) * 86400.0);
}

// 星のまわりの軌道の上の位置 km（天球の北・東・奥の基底の要素。周期・近点通過は日、傾斜角などは deg）。奥行きは太陽から遠ざかる向きが正
static V3 SkyOrbit(const NearbyStar& s, double P, double tp, double e, double a, double inc, double node, double peri, double tDays) {
    V3 u, n, ea;
    StarBasis(s, &u, &n, &ea);
    double M = std::remainder(2 * PI * (tDays - tp) / P, 2 * PI);
    double E = M + 0.85 * e * (M >= 0 ? 1 : -1);
    for (int it = 0; it < 50; it++) {
        double dE = (E - e * std::sin(E) - M) / (1 - e * std::cos(E));
        E -= dE;
        if (std::fabs(dE) < 1e-12) break;
    }
    double nu = 2 * std::atan2(std::sqrt(1 + e) * std::sin(E / 2), std::sqrt(1 - e) * std::cos(E / 2));
    double r = a * (1 - e * std::cos(E)), w = peri * DEG + nu;
    double O = node * DEG, ci = std::cos(inc * DEG), si = std::sin(inc * DEG);
    double north = r * (std::cos(w) * std::cos(O) - std::sin(w) * std::sin(O) * ci);
    double east = r * (std::cos(w) * std::sin(O) + std::sin(w) * std::cos(O) * ci);
    return n * north + ea * east + u * (r * std::sin(w) * si);
}

// 連星: 伴星の主星に対する位置 km
static V3 BinaryRelative(const NearbyStar& s, double tDays) {
    return SkyOrbit(s, s.P * 365.25, (s.T - 2000.0) * 365.25, s.e, s.a * ARCSEC * StarDistance(s), s.i, s.node, s.peri, tDays);
}

// 太陽系の外の惑星: 恒星に対する位置 km（host は恒星の BodyDef）
static V3 ExoRelative(const BodyDef& d, const BodyDef& host, double tDays) {
    const NearbyPlanet& p = NEARBY_PLANETS[d.exo];
    return SkyOrbit(NEARBY_STARS[host.star], p.P, p.tp, p.e, p.a * AU_KM, p.i, p.node, p.peri, tDays);
}

static V3 StarPos(const BodyDef& d, double tDays) {
    const NearbyStar& s = NEARBY_STARS[d.star];
    V3 p = StarBarycenter(s, tDays);
    return s.P > 0 ? p + BinaryRelative(s, tDays) * s.k : p;
}

// 見かけの等級（V）。距離 km から。太陽は絶対等級 4.83
static double StarAbsMag(const BodyDef& d) { return d.star >= 0 ? NEARBY_STARS[d.star].absMag : 4.83; }
static double StarApparentMag(const BodyDef& d, double distKm) {
    return StarAbsMag(d) + 5 * std::log10(std::max(distKm, 1.0) / PC_KM) - 5;
}

// 表面の描き方: 0 太陽型（粒状斑と低緯度の黒点）, 1 赤色矮星（大きな黒点が高緯度まで）, 2 高温の星（模様が淡い）,
// 3 白色矮星（なめらかで青白い）, 4 褐色矮星（雲の帯とまだらな雲）, 5 速く自転する高温の星（重力減光: 極が熱く明るい）
static int StarSurface(const BodyDef& d) {
    if (d.star < 0) return 0;
    const NearbyStar& ns = NEARBY_STARS[d.star];
    return ns.kind == 1 ? 3 : ns.kind == 2 ? 4 : ns.flattening > 0.05 ? 5 : ns.teff > 7500 ? 2 : ns.kind == 0 && ns.teff < 4000 ? 1 : 0;
}

// 太陽の黒点の活動（日付ごと）。周期の始まり（極小）の年は、観測で決まっている太陽活動周期の極小の年（第 1〜25 周期の
// 始まりの 1755〜2020 年。1712〜1745 年もそれ以前の極小）。黒点の量は平均的な周期の形の目安で、マウンダー極小期
// （1645〜1715 年）はほぼ 0、ダルトン極小期（1798〜1823 年）は弱く、表の前後は 11 年周期とする（各周期の強さの違いは入れない）
static const double SUNSPOT_MINIMA[] = {1712.0, 1723.5, 1734.0, 1745.0, 1755.2, 1766.5, 1775.5, 1784.7, 1798.3, 1810.6, 1823.3,
                                        1833.9, 1843.5, 1856.0, 1867.2, 1879.0, 1890.2, 1902.0, 1913.6, 1923.6, 1933.7, 1944.1,
                                        1954.3, 1964.8, 1976.2, 1986.7, 1996.5, 2009.0, 2020.0};
// 周期の中の形: 始まりから 4 割ほどで最大になる（x は周期の中の位置 0〜1）
static double CycleShape(double x) { double s = std::sin(PI * std::pow(std::max(0.0, std::min(1.0, x)), 0.75)); return s * s; }
// 年 y の黒点数の目安（年平均）と、周期の中の位置 x（0: 極小、1: 次の極小）
static void SunspotActivity(double y, double* ssn, double* x) {
    const int nM = sizeof SUNSPOT_MINIMA / sizeof SUNSPOT_MINIMA[0];
    const double mEnd = SUNSPOT_MINIMA[nM - 1];
    if (y >= SUNSPOT_MINIMA[0] && y < mEnd) {
        int k = 0;
        while (k + 1 < nM && SUNSPOT_MINIMA[k + 1] <= y) k++;
        *x = (y - SUNSPOT_MINIMA[k]) / (SUNSPOT_MINIMA[k + 1] - SUNSPOT_MINIMA[k]);
    } else {
        double a = y >= mEnd ? mEnd : SUNSPOT_MINIMA[0];
        *x = (y - a) / 11.0 - std::floor((y - a) / 11.0);
    }
    double amp = 120;                              // 平均的な周期の最大の黒点数（目安）
    if (y >= 1645 && y < 1715) amp = 3;            // マウンダー極小期
    else if (y >= 1798.3 && y < 1823.3) amp = 50;  // ダルトン極小期
    *ssn = amp * CycleShape(*x);
}

// 恒星の明るさ（太陽 = 1）: 半径² × (表面温度 / 5772 K)⁴。つぶれた星（アルタイル）は、表面積が同じ球の半径で
// （回転楕円体の表面積 2πa²(1 + (1 − e²) artanh(e) / e)、e は離心率。表面温度は表面全体の平均）
static double StarLuminosity(const BodyDef& d) {
    if (d.star < 0) return 1;
    const NearbyStar& ns = NEARBY_STARS[d.star];
    double r2 = ns.radius * ns.radius, q = 1 - ns.flattening, e = std::sqrt(1 - q * q);
    if (e > 1e-6) r2 *= 0.5 * (1 + q * q * std::atanh(e) / e);
    return r2 * std::pow(ns.teff / 5772.0, 4);
}
// ハビタブルゾーン（水が液体でいられる範囲）の内側・外側の半径 km。Kopparapu et al. (2013) の保守的な範囲の目安
static double HabitableInner(const BodyDef& d) { return std::sqrt(StarLuminosity(d) / 1.1) * AU_KM; }
static double HabitableOuter(const BodyDef& d) { return std::sqrt(StarLuminosity(d) / 0.36) * AU_KM; }

// フレア星（ときどき数分だけ明るくなる赤色矮星）。くじら座 UV 星は 1 分たらずで何倍にも明るくなる
static bool IsFlareStar(const BodyDef& d) {
    if (d.star < 0) return false;
    for (const char* n : {"Proxima Centauri", "UV Ceti", "BL Ceti", "Wolf 359", "Ross 154", "40 Eridani C"})
        if (std::strcmp(NEARBY_STARS[d.star].en, n) == 0) return true;
    return false;
}

// フレアの明るさ 0〜1（時刻 tDays のシミュレーションの時間で）。2 分ごとの区切りの 35% でフレアが始まり、
// 8 秒で明るくなって約 70 秒で減っていく（実際より頻繁に起こす）。seq はフレアの通し番号（場所を決める）
static double FlareLevel(const Body& b, int idx, double tDays, int* seq) {
    *seq = 0;
    if (!IsFlareStar(b.d)) return 0;
    const double slot = 2.0 / 1440;
    long long k0 = (long long)std::floor(tDays / slot);
    double best = 0;
    for (long long k = k0 - 4; k <= k0; k++) {
        uint64_t h = (uint64_t)k * 0x9E3779B97F4A7C15ull ^ (uint64_t)(idx + 1) * 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31; h *= 0x94D049BB133111EBull; h ^= h >> 29;
        if ((h & 1023) > 358) continue;
        double start = (k + ((h >> 10) & 1023) / 1024.0) * slot, amp = 0.3 + 0.7 * ((h >> 20) & 1023) / 1023.0;
        double dt = (tDays - start) * 86400;
        if (dt < 0) continue;
        double lv = amp * (dt < 8 ? dt / 8 : std::exp(-(dt - 8) / 70));
        if (lv > best) {
            best = lv;
            *seq = (int)(k & 0xffff);
        }
    }
    return best;
}

// ---------------------------------------------------------------- 探査機の軌跡
// assets/probes.bin（tools/make_probe_assets.py、JPL Horizons）。区間ごとに太陽中心か惑星中心の位置・速度の点列を持ち、
// 点の間は 3 次エルミート補間。惑星中心の区間は「シミュレータの惑星 + 相対位置」なので、惑星の位置の誤差があっても
// フライバイは実際の距離と向きで起きる。前後の太陽中心の区間には、境目でのずれ（シミュレータの惑星 − 実際の惑星）を
// 境目から PROBE_BLEND_DAYS かけて足し込み、位置が跳ばないようにつなぐ
struct ProbeSeg {
    int body = 0;             // 0: 太陽中心, それ以外: 惑星の番号
    V3 trueStart, trueEnd;    // 区間の始まり・終わりでの実際の惑星の位置
    V3 deltaStart, deltaEnd;  // 同じ時刻のシミュレータの惑星 − 実際の惑星
    std::vector<double> t;    // J2000 からの日数
    std::vector<V3> p, v;     // 描画座標 km, km/日
    double mu = 0;            // 0 より大きければ、点の間を 2 体の軌道で補う（基準天体の重力定数 km³/日²）
    bool fixed = false;       // 地球固定座標の点（打ち上げ）。fp, fv が元の点（x: 経度 0°, y: 東経 90°, z: 北極。km, km/日）で、
    std::vector<V3> fp, fv;   // p, v はそれを地球の自転の式で回した地球中心の描画座標（BakeProbeFixed）
};
struct ProbeTrack {
    std::string name;   // 英語名（探査機ではない天体の軌跡を名前で結び付ける）
    std::vector<ProbeSeg> segs;
    V3 releaseOff;            // 切り離された機体: 軌跡の始まりでの本体 − この機体（release 日かけて 0 へ）
    double release = 0;
};
static std::vector<ProbeTrack> g_probes;
static const double PROBE_BLEND_DAYS = 20;
static const double PROBE_FRAME_BLEND_DAYS = 120.0 / 86400;   // 地球固定の区間と次の区間の継ぎ目のずれを寄せる時間
// 本体から切り離された機体: 本体と切り離した機体の軌跡は別々に求めた解で、切り離した時にも離れている（ガリレオと
// 大気圏突入機は 15 km、DART と LICIACube は 1 km、ディープ・インパクトと衝突機は 0.4 km。離れていく速さは秒速 0.3 m・
// 1.4 m・0.3 m）。始まりで本体の位置に
// 合わせ、そのずれを days 日かけて 0 にする
static const struct { const char* child; const char* parent; double days; } PROBE_RELEASES[] = {
    {"Galileo Probe", "Galileo", 2.0},
    {"LICIACube", "DART", 0.1},
    {"Deep Impact Impactor", "Deep Impact", 0.1},
    {"Chandrayaan-3 Propulsion Module", "Chandrayaan-3", 0.1},
};
// 名前の軌跡の始まり（切り離した時刻）。無ければ fallback
static double ProbeTrackStart(const char* name, double fallback) {
    for (const ProbeTrack& tr : g_probes)
        if (tr.name == name && !tr.segs.empty()) return tr.segs.front().t.front();
    return fallback;
}

// 点列（時刻・位置・速度）の 3 次エルミート補間
static V3 HermiteAt(const std::vector<double>& T, const std::vector<V3>& P, const std::vector<V3>& Vel, double t) {
    size_t i = std::upper_bound(T.begin(), T.end(), t) - T.begin();
    i = std::max<size_t>(1, std::min(i, T.size() - 1));
    double t0 = T[i - 1], h = T[i] - t0, u = (t - t0) / h;
    double h00 = 2 * u * u * u - 3 * u * u + 1, h10 = u * u * u - 2 * u * u + u, h01 = -2 * u * u * u + 3 * u * u, h11 = u * u * u - u * u;
    return P[i - 1] * h00 + Vel[i - 1] * (h * h10) + P[i] * h01 + Vel[i] * (h * h11);
}
// 位置 r0・速度 v0 から dt だけ 2 体の軌道で進めた位置（普遍変数。単位は km・日、mu は km³/日²）
static V3 KeplerProp(V3 r0, V3 v0, double dt, double mu) {
    double rn = Len(r0), vr = Dot(r0, v0) / rn, alpha = 2 / rn - Dot(v0, v0) / mu, sm = std::sqrt(mu);
    auto stumpff = [](double z, double* c, double* s) {
        if (z > 1e-6) {
            double q = std::sqrt(z);
            *c = (1 - std::cos(q)) / z;
            *s = (q - std::sin(q)) / (q * q * q);
        } else if (z < -1e-6) {
            double q = std::sqrt(-z);
            *c = (std::cosh(q) - 1) / -z;
            *s = (std::sinh(q) - q) / (q * q * q);
        } else {
            *c = 0.5 - z / 24 + z * z / 720;
            *s = 1.0 / 6 - z / 120 + z * z / 5040;
        }
    };
    // ニュートン法を、根を挟む範囲 [lo, hi] から出る時は二分法に替える（f は chi について単調増加（傾きは距離 r > 0）。細長い軌道
    // （あかつきは離心率 0.93）では、ニュートン法だけだと行き来して 50 回で収まらず、まれに何千万 km も外れた位置になっていた）
    double chi = sm * std::fabs(alpha) * dt, c, s;
    double lo = dt >= 0 ? 0 : -INFINITY, hi = dt >= 0 ? INFINITY : 0;
    for (int it = 0; it < 200; it++) {
        double z = alpha * chi * chi;
        stumpff(z, &c, &s);
        double f = rn * vr / sm * chi * chi * c + (1 - alpha * rn) * chi * chi * chi * s + rn * chi - sm * dt;
        double fp = rn * vr / sm * chi * (1 - z * s) + (1 - alpha * rn) * chi * chi * c + rn;
        if (f < 0) lo = std::max(lo, chi); else hi = std::min(hi, chi);
        double nx = chi - f / fp;
        if (!(nx > lo && nx < hi))
            nx = std::isfinite(lo) && std::isfinite(hi) ? 0.5 * (lo + hi) : std::isfinite(lo) ? std::max(chi, lo) * 2 + 1 : std::min(chi, hi) * 2 - 1;
        double d = chi - nx;
        chi = nx;
        if (std::fabs(d) < 1e-12 * (1 + std::fabs(chi))) break;
    }
    stumpff(alpha * chi * chi, &c, &s);
    return r0 * (1 - chi * chi / rn * c) + v0 * (dt - chi * chi * chi / sm * s);
}
// 区間内の位置（基準天体から）。周回機の長い区間（mu > 0）は、両端の点からそれぞれ 2 体の軌道で進めた位置を重み
// 3s² − 2s³ で混ぜる（両端の位置と速度はそのまま。tools/make_probe_assets.py の kepler_blend と同じ）
static V3 SegPos(const ProbeSeg& s, double t) {
    if (s.mu <= 0) return HermiteAt(s.t, s.p, s.v, t);
    size_t i = std::upper_bound(s.t.begin(), s.t.end(), t) - s.t.begin();
    i = std::max<size_t>(1, std::min(i, s.t.size() - 1));
    double t0 = s.t[i - 1], t1 = s.t[i], u = (t - t0) / (t1 - t0), w = u * u * (3 - 2 * u);
    return KeplerProp(s.p[i - 1], s.v[i - 1], t - t0, s.mu) * (1 - w) + KeplerProp(s.p[i], s.v[i], t - t1, s.mu) * w;
}

// assets/probes.bin を元のバイト列に戻す（形式は tools/probes_codec.py。点を列ごとに、前の点との差のビット列のバイトごとに並べて
// DEFLATE で縮めてある）。CRC-32 が合わなければ空（軌跡を読まない。--check-assets で見つかる）
static std::vector<unsigned char> ProbesRaw(EmbeddedFile f) {
    std::vector<unsigned char> raw;
    uint32_t size, crc;
    if (!f.data || f.size < 12 || std::memcmp(f.data, "PRB2", 4) != 0) return raw;
    std::memcpy(&size, f.data + 4, 4);
    std::memcpy(&crc, f.data + 8, 4);
    int bn = 0;
    unsigned char* body = DecompressData(f.data + 12, (int)(f.size - 12), &bn);
    if (!body) return raw;
    const size_t bsz = (size_t)bn;
    uint32_t hl = 0;
    if (bsz >= 4) std::memcpy(&hl, body, 4);
    if (bsz < 4 + (size_t)hl || (bsz - 4 - hl) % 44 != 0) { MemFree(body); return raw; }
    const unsigned char* head = body + 4;
    const unsigned char* cols = head + hl;
    const size_t n = (bsz - 4 - hl) / 44;
    // 1. 名前・区間の頭を写し、点の置き場所（元のバイト列の中の位置）を覚える
    raw.resize(size);
    std::vector<size_t> at;
    at.reserve(n);
    size_t h = 0, w = 0;   // 残りの読む位置, 元のバイト列の書く位置
    bool ok = true;
    auto take = [&](size_t k) {
        if (h + k > hl || w + k > size) { ok = false; return; }
        std::memcpy(raw.data() + w, head + h, k);
        h += k;
        w += k;
    };
    auto u32 = [&](size_t a) { uint32_t v; std::memcpy(&v, head + a, 4); return v; };
    take(4);
    uint32_t np = ok ? u32(0) : 0;
    for (uint32_t pi = 0; ok && pi < np; pi++) {
        take(36);
        uint32_t ns = ok ? u32(h - 4) : 0;
        for (uint32_t k = 0; ok && k < ns; k++) {
            if (h + 4 > hl) { ok = false; break; }
            int32_t bd = (int32_t)u32(h);
            take(4 + 48 + ((bd & 0x10000) ? 8 : 0) + 4);
            uint32_t cnt = ok ? u32(h - 4) : 0;
            if (!ok || at.size() + cnt > n || w + 44 * (size_t)cnt > size) { ok = false; break; }
            for (uint32_t j = 0; j < cnt; j++, w += 44) at.push_back(w);
        }
    }
    // 2. 点を 4,096 個ずつ、各列のバイトの並びを手元に写してから、差のビット列を組み立てて足し上げ、元の位置に書く
    if (ok && at.size() == n && h == hl && w == size) {
        static const int W[7] = {8, 8, 8, 8, 4, 4, 4};
        const size_t B = 4096;
        std::vector<uint64_t> val(7 * B);
        uint64_t prev[7] = {};
        for (size_t i0 = 0; i0 < n; i0 += B) {
            size_t m = std::min(B, n - i0), r = 0;
            for (int c = 0; c < 7; c++) {
                uint64_t* v = val.data() + c * B;
                std::fill(v, v + m, 0);
                for (int b = 0; b < W[c]; b++, r++) {
                    const unsigned char* pl = cols + r * n + i0;
                    for (size_t i = 0; i < m; i++) v[i] |= (uint64_t)pl[i] << (8 * b);
                }
                uint64_t a = prev[c];
                for (size_t i = 0; i < m; i++) v[i] = a += v[i];   // 4 バイトの列は下の 4 バイトだけ使う（桁あふれは折り返し）
                prev[c] = a;
            }
            for (size_t i = 0; i < m; i++) {
                unsigned char* dst = raw.data() + at[i0 + i];
                for (int c = 0; c < 7; c++) {
                    std::memcpy(dst, &val[c * B + i], W[c]);   // リトルエンディアン
                    dst += W[c];
                }
            }
        }
    } else {
        ok = false;
    }
    MemFree(body);
    // CRC-32（zlib と同じ）。8 バイトずつ表で引く（slicing-by-8）
    static uint32_t tab[8][256];
    if (!tab[0][1]) {
        for (uint32_t k = 0; k < 256; k++) {
            uint32_t x = k;
            for (int b = 0; b < 8; b++) x = (x >> 1) ^ (0xEDB88320u & (0u - (x & 1)));
            tab[0][k] = x;
        }
        for (uint32_t k = 0; k < 256; k++)
            for (int j = 1; j < 8; j++) tab[j][k] = (tab[j - 1][k] >> 8) ^ tab[0][tab[j - 1][k] & 0xFF];
    }
    uint32_t c = 0xFFFFFFFFu;
    if (ok) {
        const unsigned char* p = raw.data();
        size_t k = 0, len = raw.size();
        for (; k + 8 <= len; k += 8) {
            uint32_t a = c ^ ((uint32_t)p[k] | (uint32_t)p[k + 1] << 8 | (uint32_t)p[k + 2] << 16 | (uint32_t)p[k + 3] << 24);
            c = tab[7][a & 0xFF] ^ tab[6][(a >> 8) & 0xFF] ^ tab[5][(a >> 16) & 0xFF] ^ tab[4][a >> 24] ^ tab[3][p[k + 4]] ^
                tab[2][p[k + 5]] ^ tab[1][p[k + 6]] ^ tab[0][p[k + 7]];
        }
        for (; k < len; k++) c = tab[0][(c ^ p[k]) & 0xFF] ^ (c >> 8);
    }
    if (!ok || (c ^ 0xFFFFFFFFu) != crc) raw.clear();
    return raw;
}

static void LoadProbeTracks() {
    std::vector<unsigned char> buf = ProbesRaw(ProbesBin());
    const unsigned char* q = buf.data();
    const unsigned char* end = q + buf.size();
    auto rd = [&](void* dst, size_t n) {
        if (q + n > end) return false;
        std::memcpy(dst, q, n);
        q += n;
        return true;
    };
    auto ecl = [](const double* a) { return EclToRender(a[0], a[1], a[2]); };
    uint32_t np = 0;
    if (!rd(&np, 4)) return;
    for (uint32_t i = 0; i < np; i++) {
        char name[32];
        uint32_t ns = 0;
        if (!rd(name, 32) || !rd(&ns, 4)) return;
        ProbeTrack tr;
        tr.name = std::string(name, strnlen(name, 32));
        // 水星〜火星の級数の差（VsopFix）。時刻は力学時のまま
        static const char* FIX_NAMES[4] = {"VSOP Mercury", "VSOP Venus", "VSOP Earth", "VSOP Mars"};
        int fix = -1;
        for (int f = 0; f < 4; f++)
            if (tr.name == FIX_NAMES[f]) fix = f;
        if (tr.name == "Moon series") fix = 4;   // 月の式の差（MoonFix）
        for (uint32_t k = 0; k < ns; k++) {
            ProbeSeg sg;
            int32_t body;
            double e[6];
            uint32_t n;
            if (!rd(&body, 4) || !rd(e, sizeof e)) return;
            if (body & 0x20000) {   // 地球固定座標の区間（打ち上げ）
                sg.fixed = true;
                body &= 0xffff;
            }
            if (body & 0x10000) {   // 2 体の軌道で補う区間（重力定数 km³/s² が続く）
                double mu;
                if (!rd(&mu, 8)) return;
                sg.mu = mu * 86400.0 * 86400.0;
                body &= 0xffff;
            }
            if (!rd(&n, 4)) return;
            sg.body = body;
            sg.trueStart = ecl(e);
            sg.trueEnd = ecl(e + 3);
            for (uint32_t j = 0; j < n; j++) {
                double tp[4];
                float v[3];
                if (!rd(tp, sizeof tp) || !rd(v, sizeof v)) return;
                sg.t.push_back(fix >= 0 ? tp[0] : tp[0] - DeltaTDays(tp[0]));   // Horizons の時刻は力学時なので、シミュレータの世界時に直す
                sg.p.push_back(ecl(tp + 1));
                sg.v.push_back(EclToRender(v[0] * 86400.0, v[1] * 86400.0, v[2] * 86400.0));
                if (sg.fixed) {
                    sg.fp.push_back(V3(tp[1], tp[2], tp[3]));
                    sg.fv.push_back(V3(v[0] * 86400.0, v[1] * 86400.0, v[2] * 86400.0));
                }
            }
            if (sg.fixed && sg.t.size() >= 2) {
                // 終わりの 2 分は 5 秒ごとの点にする（次の区間との継ぎ目のずれをなめらかに寄せる。BakeProbeFixed）
                std::vector<double> t;
                std::vector<V3> p, v;
                double te = sg.t.back(), dt = 5.0 / 86400;
                for (size_t j = 0; j < sg.t.size(); j++) {
                    if (j > 0)
                        for (double x = std::max(sg.t[j - 1], te - PROBE_FRAME_BLEND_DAYS) + dt; x < sg.t[j] - dt * 0.5; x += dt) {
                            const double h = 0.01 / 86400;
                            t.push_back(x);
                            p.push_back(HermiteAt(sg.t, sg.fp, sg.fv, x));
                            v.push_back((HermiteAt(sg.t, sg.fp, sg.fv, x + h) - HermiteAt(sg.t, sg.fp, sg.fv, x - h)) * (0.5 / h));
                        }
                    t.push_back(sg.t[j]);
                    p.push_back(sg.fp[j]);
                    v.push_back(sg.fv[j]);
                }
                sg.t = t;
                sg.fp = p;
                sg.fv = v;
                sg.p = p;
                sg.v = v;
            }
            if (sg.t.size() >= 2) tr.segs.push_back(sg);
        }
        if (fix >= 0) {
            if (tr.segs.size() == 1) {
                VsopFixTrack& dst = fix < 4 ? g_vsopFix[fix] : g_moonFix;
                dst.t = tr.segs[0].t;
                dst.p = tr.segs[0].p;
                dst.v = tr.segs[0].v;
            }
            continue;
        }
        g_probes.push_back(tr);
    }
    for (const auto& r : PROBE_RELEASES) {
        ProbeTrack* c = nullptr;
        const ProbeTrack* par = nullptr;
        for (ProbeTrack& tr : g_probes) {
            if (tr.name == r.child) c = &tr;
            if (tr.name == r.parent) par = &tr;
        }
        if (!c || !par || c->segs.empty()) continue;
        const ProbeSeg& c0 = c->segs.front();
        double t0 = c0.t.front();
        for (const ProbeSeg& sg : par->segs)   // 同じ基準天体の区間の時だけ（どちらも太陽中心）
            if (sg.body == c0.body && sg.t.front() <= t0 && t0 <= sg.t.back()) {
                c->releaseOff = SegPos(sg, t0) - SegPos(c0, t0);
                c->release = r.days;
            }
    }
}


static double BlendIn(double x) {   // x = 0 で 1、x >= 1 で 0（滑らかに）
    if (x >= 1) return 0;
    x = std::max(0.0, x);
    return 1 - x * x * (3 - 2 * x);
}

static V3 HuygensReleaseOffset() {
    static bool done = false;
    static V3 off;
    if (done) return off;
    if (g_probes.empty()) return V3();   // 探査機の軌跡を読む前は求めない
    done = true;
    LoadLanderTracks();
    if (!g_huygensCoast) return off;
    double s0 = g_huygensCoast[0][0], t0 = LANDERS[0].t0 + s0 / 86400;
    for (const ProbeTrack& tr : g_probes)
        if (tr.name == "Cassini")
            for (const ProbeSeg& sg : tr.segs)
                if (sg.body == B_SATURN && sg.t.front() <= t0 && t0 <= sg.t.back()) {
                    V3 fromTitan, titan;
                    HuygensCoast(s0, &fromTitan, &titan);
                    off = SegPos(sg, t0) - (titan + fromTitan);
                }
    return off;
}

// 地球中心の区間 e と月中心の区間 m の境目（時刻 t）での、シミュレータの月 − 実際の月（地球中心）。月中心の区間は
// 「シミュレータの月 + 相対位置」なので、地球中心の区間の端にこれを足すと境目で位置が跳ばない（チャンドラヤーン 3 号）
static const double PROBE_MOON_BLEND_DAYS = 0.25;
static V3 ProbeMoonGap(const ProbeSeg& e, const ProbeSeg& m, double t) {
    bool mFirst = m.t.front() < e.t.front();
    V3 trueMoon = (mFirst ? m.trueEnd : m.trueStart) - (mFirst ? e.trueStart : e.trueEnd);
    return MoonGeoPos(t) - trueMoon;
}

// データの終わりの後も回り続ける機体の、最後の区間の中心の天体の重力定数 km³/日²（太陽を回っている機体は太陽。回れなければ 0）
static double ProbeOrbitMu(const ProbeSeg& e) {
    if (e.body > 0) return e.mu;
    return e.body == 0 ? 1.32712440018e11 * 86400.0 * 86400.0 : 0;
}
// 探査機の位置。planetAt(番号) はその時刻のシミュレータの惑星の位置。データの範囲外では *active = false
// （脱出する機体はデータの終わりの速度のまま進む。probeOrbits の機体は、最後の点の位置と速度からの 2 体の軌道で最後の天体を
// 回り続ける。何年も先まで同じ形・向きの軌道のままの推定（実際は天体の形の重力や太陽の重力、太陽を回る機体は惑星の重力で
// 少しずつ変わる））。segIn: この番号の区間で求める（軌跡を区間ごとに描く時。区間の境目の時刻では
// 前の区間が選ばれ、惑星中心の区間なら「今の」惑星の位置に足すことになるので）
template <class F>
static V3 ProbePosAt(const BodyDef& d, double t, F planetAt, bool* active, int* segOut = nullptr, int segIn = -1) {
    *active = false;
    if (d.probe < 0 || d.probe >= (int)g_probes.size() || g_probes[d.probe].segs.empty()) return V3(1e15, 0, 0);
    const std::vector<ProbeSeg>& S = g_probes[d.probe].segs;
    double t0 = S.front().t.front(), t1 = S.back().t.back(), coast = 0;
    *active = true;
    if (t < t0) { *active = false; t = t0; }
    if (t > t1 && d.probeOrbits && ProbeOrbitMu(S.back()) > 0 && segIn < 0) {
        const ProbeSeg& e = S.back();
        double mu = ProbeOrbitMu(e);
        V3 r = e.p.back(), v = e.v.back();
        if (e.body == 0) r = r - planetAt(0);   // 太陽中心の区間は描画座標なので、太陽からの位置に
        double en = Dot(v, v) / 2 - mu / Len(r);   // km²/日²
        double dt = t - t1;
        // 周期で割った余り（何千周も先を一度に解かない）。周期が KeplerProp の 1 周とずれると 1 周ごとに位置が跳ぶ（PI が単精度
        // だった 2.91.0 まで、太陽を 1 周 572 日で回るスターダストで 28.8 km）
        if (en < 0) dt = std::fmod(dt, 2 * PI * std::sqrt(std::pow(-mu / (2 * en), 3) / mu));
        if (segOut) *segOut = (int)S.size() - 1;
        return KeplerProp(r, v, dt, mu) + planetAt(e.body);
    }
    if (t > t1) {
        if (d.probeCoast) coast = t - t1; else *active = false;
        t = t1;
    }
    size_t k = 0;
    while (k + 1 < S.size() && S[k].t.back() < t) k++;
    if (segIn >= 0 && segIn < (int)S.size()) k = (size_t)segIn;
    const ProbeSeg& s = S[k];
    if (segOut) *segOut = (int)k;
    V3 pos = SegPos(s, t);
    const ProbeTrack& tr = g_probes[d.probe];
    if (tr.release > 0 && t < t0 + tr.release) pos = pos + tr.releaseOff * BlendIn((t - t0) / tr.release);
    if (s.body == B_EARTH) {   // 月中心の区間とじかにつながる地球中心の区間: 境目でのずれを足し込む
        if (k + 1 < S.size() && S[k + 1].body == B_MOON)
            pos = pos + ProbeMoonGap(s, S[k + 1], S[k + 1].t.front()) * BlendIn((S[k + 1].t.front() - t) / PROBE_MOON_BLEND_DAYS);
        if (k > 0 && S[k - 1].body == B_MOON)
            pos = pos + ProbeMoonGap(s, S[k - 1], s.t.front()) * BlendIn((t - s.t.front()) / PROBE_MOON_BLEND_DAYS);
    }
    if (s.body > 0) return pos + planetAt(s.body);
    if (k > 0 && S[k - 1].body > 0) pos = pos + S[k - 1].deltaEnd * BlendIn((t - s.t.front()) / PROBE_BLEND_DAYS);
    if (k + 1 < S.size() && S[k + 1].body > 0) pos = pos + S[k + 1].deltaStart * BlendIn((s.t.back() - t) / PROBE_BLEND_DAYS);
    return pos + s.v.back() * coast;
}

// ---------------------------------------------------------------- アポロ計画の宇宙船の軌跡
// assets/apollo.bin（tools/make_apollo_assets.py、NASA の飛行記録の位置と速度から計算）。区間ごとに地球中心か月中心の
// 慣性座標の点列、または天体固定座標（打ち上げ・月面への降下と上昇・突入と着水）の点列を持ち、点の間は 3 次エルミート補間。
// 月中心の区間は「シミュレータの月 + 相対位置」。前後の地球中心の区間には、境目でのずれ（シミュレータの月 − 実際の月）を
// APOLLO_BLEND_DAYS かけて足し込む。天体固定と慣性の区間の境目のずれ（地球の自転の式の違いなど 1 km 以下）も同じように埋める
struct ApolloSeg {
    int body = B_EARTH;       // 基準天体（地球か月）
    bool fixed = false;       // 天体固定座標（x: 経度 0°, y: 東経 90°, z: 北極）
    V3 moonStart, moonEnd;    // 区間の始まり・終わりでの実際の月の位置（地球中心）
    V3 deltaStart, deltaEnd;  // 同じ時刻のシミュレータの月 − 実際の月（地球中心）
    std::vector<double> t;    // J2000 からの日数（UTC）
    std::vector<V3> p, v;     // 慣性: 描画座標 km, km/日。天体固定: その座標 km, km/日
};
// 噴射（点火から停止まで）。dir が空なら天体固定の区間の動力飛行（打ち上げ・月面への降下と上昇）
enum { AP_ENG_MAIN = 0, AP_ENG_RCS, AP_ENG_LM_DPS, AP_ENG_LM_RCS, AP_ENG_AUX };   // 主エンジン、小さな噴射口、つながった月着陸船のそれぞれ、
                                                                              // オリオンの補助エンジン（主エンジンと同じく向きを変えて噴く）
struct ApolloBurn {
    double t0, t1;              // J2000 からの日数（UTC）
    int engine;
    std::vector<double> dt;     // 推力の向きの時刻
    std::vector<V3> dir;        // 推力の向き（描画座標の単位ベクトル）
};
struct ApolloTrack {
    std::string flight, name;   // 飛行の名前（"Apollo 11"）と機体の名前（"Columbia"）
    std::vector<ApolloSeg> segs;
    std::vector<ApolloBurn> burns;
    int pad = -1;               // 始まりの発射場（PadKind。無ければ -1。PadLift・launchpad.h）
    double padLift = 0;         // 発射台の高さに合わせて持ち上げる分 km
};
static std::vector<ApolloTrack> g_apollo;
// 地球の本体の座標の点の、楕円体からの高さ km（地心の向きで）
static double EarthHeight(V3 f) {
    const double r = Len(f), z = f.z / r, a = 6378.137, c = a * (1 - 1 / 298.257223563);
    return r - 1.0 / std::sqrt((1 - z * z) / (a * a) + z * z / (c * c));
}
// ロケットは移動発射台の上（ケネディでは盛り土と台の上で、噴射口がまわりの地面から 28 m）に立つ。記録の道は発射台の地面から
// なので、噴射口が発射台の形の高さになるように発射場のそばで持ち上げ、高さ 6 km までになめらかに記録の道へ戻す。
// f は地形で持ち上げる前の点、pad は道の始まりの点
static double PadLiftKm(V3 pad, int kind) { return (PAD_DIM[kind].nozzle + PAD_DIM[kind].noz) * 0.001 - EarthHeight(pad); }
static V3 PadLift(V3 f, V3 pad, double km) {
    const V3 d = f - pad, u = Norm(pad);
    const double h = Dot(d, u), x = 1 - std::max(0.0, h) / 6.0;
    if (x <= 0 || Len(d - u * h) > 20) return V3();
    return u * (km * x * x * (3 - 2 * x));
}
// 探査機の打ち上げの道の始まり f（時刻 t）の発射場。吉信第2射点（北緯 30.4009° 東経 130.9756°）と、その 約 200 m 東の第1射点、
// インドのシュリーハリコータの第2射点と第1射点、ケープカナベラルの発射施設 41、バイコヌールの第1発射場。
// 無ければ -1。第1射点の点検塔は 2010 年の写真にあり、2014 年の写真には無い（撤去の時期は推定）
static int PadProbeKind(V3 f, double t) {
    auto far = [&](double lat, double lon) {
        lat = std::atan(std::tan(lat * DEG) * 0.99330562), lon *= DEG;
        return Len(Norm(f) - V3(std::cos(lat) * std::cos(lon), std::cos(lat) * std::sin(lon), std::sin(lat))) * 6378;
    };
    if (far(45.920278, 63.342222) < 0.3) return PAD_LC1;   // バイコヌールの第1発射場（ボストーク 1 号）
    if (far(13.71985, 80.23045) < 0.3) return PAD_SLP;
    if (far(13.73332, 80.23476) < 0.3) return PAD_FLP;
    if (far(28.58339, -80.58288) < 0.3) return PAD_LC41;   // ケープカナベラルの発射施設 41（ボイジャー）
    if (far(30.400813, 130.977748) < 0.1) return t < 4500 ? PAD_LP1T : t < 7000 ? PAD_LP1 : PAD_LP1X;
    if (far(28.60833, -80.60444) < 0.5 && t > -7300 && t < 4400) return PAD_39S;   // スペースシャトルの頃の 39A
    return far(30.400938, 130.97564) < 1 ? PAD_TNSC : -1;
}
static const double APOLLO_BLEND_DAYS = 0.25, APOLLO_FRAME_BLEND_DAYS = 120.0 / 86400;

// アルテミス計画のオリオンの軌跡 assets/artemis.bin（tools/make_artemis_assets.py）も同じ形式で、続けて読む
static void LoadApolloTracks(EmbeddedFile f);
static void LoadApolloTracks() {
    LoadApolloTracks(ApolloBin());
    LoadApolloTracks(ArtemisBin());
}
static void LoadApolloTracks(EmbeddedFile f) {
    const unsigned char* q = f.data;
    const unsigned char* end = f.data + f.size;
    auto rd = [&](void* dst, size_t n) {
        if (q + n > end) return false;
        std::memcpy(dst, q, n);
        q += n;
        return true;
    };
    auto ecl = [](const double* a) { return EclToRender(a[0], a[1], a[2]); };
    uint32_t nf = 0;
    if (!f.data || !rd(&nf, 4)) return;
    for (uint32_t i = 0; i < nf; i++) {
        char fname[16];
        uint32_t nt = 0;
        if (!rd(fname, 16) || !rd(&nt, 4)) return;
        for (uint32_t j = 0; j < nt; j++) {
            char tname[16];
            uint32_t ns = 0;
            if (!rd(tname, 16) || !rd(&ns, 4)) return;
            ApolloTrack tr;
            tr.flight = std::string(fname, strnlen(fname, 16));
            tr.name = std::string(tname, strnlen(tname, 16));
            for (uint32_t k = 0; k < ns; k++) {
                ApolloSeg sg;
                int32_t body, frame;
                double e[6];
                uint32_t n;
                if (!rd(&body, 4) || !rd(&frame, 4) || !rd(e, sizeof e) || !rd(&n, 4)) return;
                sg.body = body;
                sg.fixed = frame == 1;
                sg.moonStart = ecl(e);
                sg.moonEnd = ecl(e + 3);
                for (uint32_t m = 0; m < n; m++) {
                    double tp[4];
                    float v[3];
                    if (!rd(tp, sizeof tp) || !rd(v, sizeof v)) return;
                    sg.t.push_back(tp[0]);
                    if (sg.fixed) {   // 天体固定: そのまま（km/s → km/日）
                        sg.p.push_back(V3(tp[1], tp[2], tp[3]));
                        sg.v.push_back(V3(v[0], v[1], v[2]) * 86400.0);
                    } else {
                        sg.p.push_back(ecl(tp + 1));
                        sg.v.push_back(EclToRender(v[0] * 86400.0, v[1] * 86400.0, v[2] * 86400.0));
                    }
                }
                if (sg.t.size() >= 2) tr.segs.push_back(sg);
            }
            if (!tr.segs.empty() && tr.segs.front().fixed && tr.segs.front().body == B_EARTH && EarthHeight(tr.segs.front().p.front()) < 0.5) {   // 地上から始まる道だけ
                const V3 p0 = tr.segs.front().p.front();
                // 地心緯度で 39A（28.447°）と 39B（28.466°）を分ける
                if (tr.flight.rfind("Apollo", 0) == 0) tr.pad = std::asin(Norm(p0).z) / DEG > 28.455 ? PAD_39B : PAD_39A;
                if (tr.flight.rfind("Artemis", 0) == 0) tr.pad = PAD_SLS;
                if (tr.pad >= 0) tr.padLift = PadLiftKm(p0, tr.pad);
            }
            g_apollo.push_back(tr);
        }
    }
    uint32_t nb = 0;
    if (!rd(&nb, 4)) return;
    for (uint32_t i = 0; i < nb; i++) {
        char fname[16], tname[16];
        int32_t engine;
        double t[2];
        uint32_t n;
        if (!rd(fname, 16) || !rd(tname, 16) || !rd(&engine, 4) || !rd(t, sizeof t) || !rd(&n, 4)) return;
        ApolloBurn b;
        b.t0 = t[0];
        b.t1 = t[1];
        b.engine = engine;
        for (uint32_t k = 0; k < n; k++) {
            double tk;
            float d[3];
            if (!rd(&tk, 8) || !rd(d, sizeof d)) return;
            b.dt.push_back(tk);
            b.dir.push_back(EclToRender(d[0], d[1], d[2]));
        }
        for (ApolloTrack& tr : g_apollo)
            if (tr.flight == std::string(fname, strnlen(fname, 16)) && tr.name == std::string(tname, strnlen(tname, 16))) tr.burns.push_back(b);
    }
}

// 天体固定座標 f（x: 経度 0°, y: 東経 90°, z: 北極）→ 描画座標の向き（自転角 spin のとき）
static V3 FixedToRender(const Body& b, double spin, V3 f) {
    double cs = std::cos(spin), sn = std::sin(spin);
    V3 X = b.ex * cs - b.ez * sn, Z = b.ex * sn + b.ez * cs;
    return X * f.x - Z * f.y + b.pole * f.z;
}

// 探査機の打ち上げの地球固定の区間（ProbeSeg::fixed）を、時刻ごとの地球の向き（UpdateBodies と同じ歳差と自転の式）で
// 地球中心の描画座標に直す。発射台はアプリの地球の地図の上の発射台に乗る（地球の自転の式は章動を含まないので、実際の
// 地球の向きとは少し違う）。地形を読んだ後は地表の高さで持ち上げ直す（TerrainLift。読む前は楕円体の上）。
// 次の区間（Horizons の慣性の軌跡）との継ぎ目のずれ（自転の式の違いで 1 km 以下）は、区間の終わりの 2 分で寄せる
static int g_probeFixedTerrain = -2;   // 直した時の地球の地形の番号（-1: 地形なし、-2: まだ直していない）
static void BakeProbeFixed(const Body& E) {
    g_probeFixedTerrain = E.terrain;
    const BodyDef& d = E.d;
    auto at = [&](V3 f, double t) {
        Body o;
        o.pole = PrecessFromJ2000(E.pole0, t);
        o.ex = PrecessFromJ2000(E.ex0, t);
        o.ez = PrecessFromJ2000(E.ez0, t);
        double spin = std::fmod(d.spin0 * DEG + 2 * PI * t / d.rotPeriod, 2 * PI);
        if (!std::isnan(d.w0)) spin = std::fmod(E.primeOffset + d.w0 * DEG + 2 * PI * t / d.rotPeriod, 2 * PI);
        return FixedToRender(o, spin, TerrainLift(E, f));
    };
    for (ProbeTrack& tr : g_probes)
        for (size_t k = 0; k < tr.segs.size(); k++) {
            ProbeSeg& s = tr.segs[k];
            if (!s.fixed) continue;
            const double h = 0.5 / 86400;
            const int pad = k == 0 && s.body == B_EARTH ? PadProbeKind(s.fp.front(), s.t.front()) : -1;
            const double km = pad >= 0 ? PadLiftKm(s.fp.front(), pad) + (tr.name == "Sputnik 1" ? (SPUT_Z0 - VOS_Z0) * 0.001 : 0) : 0;   // スプートニクのロケットはボストークより短い
            // ボストーク 1 号: 打ち上げの始まり（球の中心は地面から 34.6 m）と着地点（カプセルは半径、ガガーリンは腰の高さ）を、描いた地面に合わせる
            const bool vos = tr.name.compare(0, 8, "Vostok 1") == 0, ball = vos && tr.name.size() > 8;
            const bool sts = tr.name == "Columbia STS-1", sput = tr.name == "Sputnik 1";
            const V3 vp = s.fp.front(), ve = s.fp.back();
            // 足した数は、近くで読む細かい標高と、ここで使う粗い標高の差（3 か所で測った値）
            const double kp = vos && !ball ? 0.0346 + 0.0107 - EarthHeight(vp) : sput ? SPUT_Z0 * 0.001 + 0.0107 - EarthHeight(vp) : 0, ke = !vos ? 0 : (ball ? 0.00115 + 0.00415 : 0.0009 + 0.0019) - EarthHeight(ve);
            auto up = [&](V3 f) { return pad >= 0 ? f + PadLift(f, s.fp.front(), km) + (vos ? PadLift(f, ve, ke) : V3()) : vos ? f + PadLift(f, vp, kp) + PadLift(f, ve, ke) : sput ? f + PadLift(f, vp, kp) : f; };
            // STS-1 の帰り: 数表の高さは地形の起伏と関係ないので、地形では持ち上げず、着陸の地面だけを、描いた地面に合わせる
            // 描いた地面の高さ m（車輪の下。着陸の 16 秒前から 1 秒ごと。近くで読む細かい標高から）
            static const float G[] = {676.41f, 674.32f, 673.80f, 674.05f, 674.65f, 676.02f, 677.33f, 678.11f, 679.06f, 678.69f, 677.56f, 677.06f, 676.89f, 676.18f, 676.40f, 676.37f, 676.11f, 676.12f, 676.11f, 675.88f, 675.54f, 674.76f, 673.56f, 673.36f, 673.61f, 673.57f, 673.58f, 673.38f, 673.74f, 674.15f, 674.72f, 675.30f, 675.34f, 675.33f, 675.25f, 675.42f, 675.58f, 675.53f, 675.44f, 675.44f, 675.38f, 675.56f, 675.67f, 675.92f, 676.45f, 677.05f, 677.43f, 677.32f, 677.11f, 677.04f, 676.87f, 676.67f, 676.27f, 675.94f, 675.74f, 675.89f, 676.22f, 676.36f, 676.24f, 676.05f, 675.92f, 675.86f, 675.82f, 675.75f, 675.68f, 675.67f, 675.74f, 675.89f, 676.02f, 676.12f, 676.20f, 676.30f, 676.40f, 676.51f, 676.59f, 676.66f, 676.72f, 676.74f, 676.75f};
            const double tr0 = sts ? s.t.front() + 1 : 0, tg = s.t.back() - 1800 / 86400.0 - (sizeof G / sizeof G[0] - 1) / 86400.0, hend = sts ? EarthHeight(ve) - 0.00555 : 0;
            auto smooth = [](double x) { x = std::max(0.0, std::min(1.0, x)); return x * x * (3 - 2 * x); };
            auto land = [&](V3 f, double t) {
                const double w = 1 - smooth((EarthHeight(f) - hend) / 4), x = std::max(0.0, std::min((double)(sizeof G / sizeof G[0]) - 1.001, (t - tg) * 86400));
                const int n = (int)x;
                const V3 g = E.terrain < 0 ? f : f + Norm(f) * (((G[n] + (G[n + 1] - G[n]) * (x - n)) * 0.001 - hend) * w);
                Body o;
                o.pole = PrecessFromJ2000(E.pole0, t), o.ex = PrecessFromJ2000(E.ex0, t), o.ez = PrecessFromJ2000(E.ez0, t);
                double spin = std::fmod(E.d.spin0 * DEG + 2 * PI * t / E.d.rotPeriod, 2 * PI);
                if (!std::isnan(E.d.w0)) spin = std::fmod(E.primeOffset + E.d.w0 * DEG + 2 * PI * t / E.d.rotPeriod, 2 * PI);
                return FixedToRender(o, spin, g);
            };
            for (size_t i = 0; i < s.t.size(); i++) {
                if (sts && s.t[i] > tr0) {
                    s.p[i] = land(s.fp[i], s.t[i]);
                    s.v[i] = (land(s.fp[i] + s.fv[i] * h, s.t[i] + h) - land(s.fp[i] - s.fv[i] * h, s.t[i] - h)) * (0.5 / h);
                    continue;
                }
                s.p[i] = at(up(s.fp[i]), s.t[i]);
                s.v[i] = (at(up(s.fp[i] + s.fv[i] * h), s.t[i] + h) - at(up(s.fp[i] - s.fv[i] * h), s.t[i] - h)) * (0.5 / h);
            }
            if (k + 1 >= tr.segs.size() || tr.segs[k + 1].fixed || tr.segs[k + 1].body != s.body) continue;
            V3 gap = tr.segs[k + 1].p.front() - s.p.back();
            double W = PROBE_FRAME_BLEND_DAYS, te = s.t.back();
            for (size_t i = 0; i < s.t.size(); i++) {
                double x = (s.t[i] - (te - W)) / W;
                if (x <= 0) continue;
                x = std::min(1.0, x);
                s.p[i] = s.p[i] + gap * (x * x * (3 - 2 * x));
                s.v[i] = s.v[i] + gap * (6 * x * (1 - x) / W);
            }
        }
}

static double SpinAt(const std::vector<Body>& B, int i, double t);
// アポロの宇宙船の位置。bodyAt(番号) はその時刻の地球・月の位置、spinAt(番号) は自転角。データの範囲外では *active = false。
// lift = false は地形で持ち上げる前の記録の道（機体の向きを決める速度に使う。地形の傾きで向きが揺れないように）
template <class F, class G>
static V3 ApolloPosAt(const std::vector<Body>& B, int track, double t, F bodyAt, G spinAt, bool* active, bool lift = true) {
    *active = false;
    if (track < 0 || track >= (int)g_apollo.size() || g_apollo[track].segs.empty()) return V3(1e15, 0, 0);
    const std::vector<ApolloSeg>& S = g_apollo[track].segs;
    // 軌跡の始まりの少し前（2 分まで）は始まりの位置に置く（切り離しの時刻と、司令船の点から写した軌跡の始まりとの、
    // 刻みや時刻の丸めの差で、切り離しの瞬間に機体が消えないように）
    if (t < S.front().t.front() && t > S.front().t.front() - 120.0 / 86400) t = S.front().t.front();
    if (t < S.front().t.front() || t > S.back().t.back()) return V3(1e15, 0, 0);
    *active = true;
    size_t k = 0;
    while (k + 1 < S.size() && S[k].t.back() < t) k++;
    // 区間 j の時刻 tt での位置（境目のずれを埋める前）。天体の自転角も時刻 tt のもの（今の自転角で境目のずれを測ると、境目までの
    // 間に自転で動く分がずれに混じり、境目の前後 2 分の速さが最大 秒速 0.4 km ほど狂う）
    auto raw = [&](size_t j, double tt) {
        const ApolloSeg& s = S[j];
        V3 p = HermiteAt(s.t, s.p, s.v, tt);
        if (s.fixed) {
            V3 q = lift ? TerrainLift(B[s.body], p) : p;
            if (lift && g_apollo[track].pad >= 0 && s.body == B_EARTH) q = q + PadLift(p, S.front().p.front(), g_apollo[track].padLift);
            return bodyAt(s.body) + FixedToRender(B[s.body], tt == t ? spinAt(s.body) : SpinAt(B, s.body, tt), q);
        }
        return bodyAt(s.body) + p;
    };
    const ApolloSeg& s = S[k];
    V3 pos = raw(k, t);
    // 月中心の区間に隣り合う地球中心の慣性の区間: シミュレータの月と実際の月のずれを足し込む
    if (!s.fixed && s.body == B_EARTH) {
        if (k > 0 && S[k - 1].body == B_MOON && !S[k - 1].fixed)
            pos = pos + S[k - 1].deltaEnd * BlendIn((t - s.t.front()) / APOLLO_BLEND_DAYS);
        if (k + 1 < S.size() && S[k + 1].body == B_MOON && !S[k + 1].fixed)
            pos = pos + S[k + 1].deltaStart * BlendIn((s.t.back() - t) / APOLLO_BLEND_DAYS);
    }
    // 天体固定と慣性の区間の境目: 慣性の側を天体固定の側の位置へ寄せる（ずれは境目から離れるにつれて消える）
    if (!s.fixed) {
        if (k > 0 && S[k - 1].fixed && S[k - 1].body == s.body)
            pos = pos + (raw(k - 1, s.t.front()) - raw(k, s.t.front())) * BlendIn((t - s.t.front()) / APOLLO_FRAME_BLEND_DAYS);
        if (k + 1 < S.size() && S[k + 1].fixed && S[k + 1].body == s.body)
            pos = pos + (raw(k + 1, s.t.back()) - raw(k, s.t.back())) * BlendIn((s.t.back() - t) / APOLLO_FRAME_BLEND_DAYS);
    }
    return pos;
}

// 地球を回る人工衛星の地球中心の位置 km（描画座標）。TLE の平均軌道要素を 2 体問題で進め、地球の扁平（J2）による
// 昇交点と近地点の移動と、平均運動の変化（大気の抵抗）を加える。SGP4 より粗いが、元期の近くでは数 km〜数十 km
static V3 SatellitePos(const BodyDef& d, double t) {
    const double MU = 398600.4418, J2 = 1.08263e-3, RE = 6378.137;
    double dt = t - d.tleEpoch, dts = dt * 86400.0;
    double n0 = d.tleN * 2 * PI / 86400.0;   // rad/s
    double a = std::cbrt(MU / (n0 * n0)), e = d.tleE, inc = d.tleI * DEG;
    double p = a * (1 - e * e), k = 1.5 * J2 * (RE / p) * (RE / p) * n0;
    double node = d.tleNode * DEG - k * std::cos(inc) * dts;
    double argp = d.tleArgp * DEG + k * (2 - 2.5 * std::sin(inc) * std::sin(inc)) * dts;
    double dd = std::max(-365.0, std::min(365.0, dt));   // 平均運動の変化は 1 年分まで
    double M = std::remainder(d.tleM * DEG + n0 * dts + 2 * PI * d.tleNdot * dd * dd, 2 * PI);
    double E = M;
    for (int i = 0; i < 8; i++) E -= (E - e * std::sin(E) - M) / (1 - e * std::cos(E));
    double xp = a * (std::cos(E) - e), yp = a * std::sqrt(1 - e * e) * std::sin(E);
    double cw = std::cos(argp), sw = std::sin(argp), cO = std::cos(node), sO = std::sin(node), cI = std::cos(inc), sI = std::sin(inc);
    double x = (cw * cO - sw * sO * cI) * xp + (-sw * cO - cw * sO * cI) * yp;
    double y = (cw * sO + sw * cO * cI) * xp + (-sw * sO + cw * cO * cI) * yp;
    double z = (sw * sI) * xp + (cw * sI) * yp;
    // TLE の要素はその時刻の赤道と春分点（TEME）に対するもの。歳差で J2000 の赤道座標へ（2.92.0 までは J2000 のままで、
    // 2026 年では 0.36° 回っていて 40 km ほどずれていた。章動の 20″ 以下（0.7 km 以下）は入れない）
    return PrecessFromJ2000(EquVecToRender(x, y, z), t);
}

static void EquatorBasis(V3 pole, V3* e1, V3* e2) {
    V3 a = Cross(Y_UP, pole);
    if (Len(a) < 1e-6) a = V3(1, 0, 0);
    *e1 = Norm(a);
    *e2 = Cross(*e1, pole);
}

// 月の向き（IAU WGCCRE 2009 の月の自転の式）: 自転軸の赤経・赤緯と本初子午線の角度 W [deg]。ほぼ一定の速さで自転し、
// 公転は楕円で傾いているので、地球から見て経度方向に ±8°、緯度方向に ±7° ほど首を振る（光学的秤動）
static void MoonOrientation(double tDays, double* ra, double* dec, double* W) {
    double d = tDays + DeltaTDays(tDays), T = d / 36525.0;
    auto E = [&](double a, double b) { return (a + b * d) * DEG; };
    double E1 = E(125.045, -0.0529921), E2 = E(250.089, -0.1059842), E3 = E(260.008, 13.0120009), E4 = E(176.625, 13.3407154),
           E5 = E(357.529, 0.9856003), E6 = E(311.589, 26.4057084), E7 = E(134.963, 13.0649930), E8 = E(276.617, 0.3287146),
           E9 = E(34.226, 1.7484877), E10 = E(15.134, -0.1589763), E11 = E(119.743, 0.0036096), E12 = E(239.961, 0.1643573),
           E13 = E(25.053, 12.9590088);
    *ra = 269.9949 + 0.0031 * T - 3.8787 * std::sin(E1) - 0.1204 * std::sin(E2) + 0.0700 * std::sin(E3) - 0.0172 * std::sin(E4) +
          0.0072 * std::sin(E6) - 0.0052 * std::sin(E10) + 0.0043 * std::sin(E13);
    *dec = 66.5392 + 0.0130 * T + 1.5419 * std::cos(E1) + 0.0239 * std::cos(E2) - 0.0278 * std::cos(E3) + 0.0068 * std::cos(E4) -
           0.0029 * std::cos(E6) + 0.0009 * std::cos(E7) + 0.0008 * std::cos(E10) - 0.0009 * std::cos(E13);
    *W = 38.3213 + 13.17635815 * d - 1.4e-12 * d * d + 3.5610 * std::sin(E1) + 0.1208 * std::sin(E2) - 0.0642 * std::sin(E3) +
         0.0158 * std::sin(E4) + 0.0252 * std::sin(E5) - 0.0066 * std::sin(E6) - 0.0047 * std::sin(E7) - 0.0046 * std::sin(E8) +
         0.0028 * std::sin(E9) + 0.0052 * std::sin(E10) + 0.0040 * std::sin(E11) + 0.0019 * std::sin(E12) - 0.0044 * std::sin(E13);
}
// 月の自転軸・赤道の基底・自転角を時刻 t の値にする（W は赤道と ICRF の赤道の昇交点から測る）
static void SetMoonOrientation(Body& b, double t) {
    double ra, dec, W;
    MoonOrientation(t, &ra, &dec, &W);
    b.pole = EquToRender(ra, dec);
    EquatorBasis(b.pole, &b.ex, &b.ez);
    V3 Q = Norm(Cross(EquToRender(0, 90), b.pole));
    b.primeOffset = std::atan2(-Dot(Q, b.ez), Dot(Q, b.ex));
    b.spin = std::fmod(b.primeOffset + W * DEG, 2 * PI);
}

// 時刻 t の月の天体固定の軸（X: 経度 0°、Z: 西経 90°、P: 北極。どれも描画座標）。自転軸の向きも t の値
static void MoonFixedAxesAt(double t, V3* X, V3* Z, V3* P) {
    double ra, dec, W;
    MoonOrientation(t, &ra, &dec, &W);
    V3 ex, ez, pole = EquToRender(ra, dec);
    EquatorBasis(pole, &ex, &ez);
    V3 Q = Norm(Cross(EquToRender(0, 90), pole));
    double sp = std::atan2(-Dot(Q, ez), Dot(Q, ex)) + W * DEG, cs = std::cos(sp), sn = std::sin(sp);
    *X = ex * cs - ez * sn;
    *Z = ex * sn + ez * cs;
    *P = pole;
}

// 惑星のシミュレータ上の位置（任意の時刻）
// 軌跡を持つ天体（tools/make_probe_assets.py。小惑星・彗星は 1900〜2100 年、冥王星は紀元前 2999 年〜西暦 2999 年の系の重心）:
// 軌跡の期間はその位置。前と後は、軌跡の端の位置と速度からの太陽のまわりの 2 体の軌道（推定。惑星に引かれて少しずつずれる）。
// 小惑星・彗星の軌道要素 elem は、探査機が訪れた頃だけで合わせてあり、軌跡の端では何十度もずれる（チュリュモフ・
// ゲラシメンコ彗星の 1980 年で 129°）ので、つながらない
template <class F>
static V3 TrackBlend(const BodyDef& d, double t, V3 elem, F planetAt) {
    if (d.track < 0) return elem;
    const std::vector<ProbeSeg>& S = g_probes[d.track].segs;
    double t0 = S.front().t.front(), t1 = S.back().t.back();
    if (t < t0 || t > t1) {
        const ProbeSeg& e = t < t0 ? S.front() : S.back();
        if (e.body != 0) return elem;
        const double MU = 1.32712440018e11 * 86400.0 * 86400.0;   // km³/日²
        V3 r = (t < t0 ? e.p.front() : e.p.back()) - planetAt(0), v = t < t0 ? e.v.front() : e.v.back();
        double en = Dot(v, v) / 2 - MU / Len(r), dt = t - (t < t0 ? t0 : t1);
        if (en < 0) dt = std::fmod(dt, 2 * PI * std::sqrt(std::pow(-MU / (2 * en), 3) / MU));   // 何千周も先を一度に解かない
        return KeplerProp(r, v, dt, MU) + planetAt(0);
    }
    BodyDef td;
    td.probe = d.track;
    bool act;
    return ProbePosAt(td, t, planetAt, &act);
}
static V3 MoonRelative(const Body& b, double t);
// 惑星の中心の、系の重心（軌跡の位置）からのずれ: −Σ 衛星の惑星からの位置 × 衛星の質量 / 系の質量。Horizons の軌跡（木星〜
// 冥王星）は衛星を含めた系の重心のもの。冥王星はカロンが冥王星の 12% の質量があり約 2,100 km、木星はガリレオ衛星で最大 約 230 km、
// 土星はタイタンで約 290 km、海王星はトリトンで約 75 km（2.94.0 までは惑星の中心を重心に置いていた）。ずれが 0.5 km に届かない
// 衛星（火星の衛星など）は数えない。地球は月の分を EarthPos でずらす
static V3 BarycenterOffset(const std::vector<Body>& B, int i, double t) {
    struct Share { int k; double q; };
    static std::vector<std::vector<Share>> tab;
    if (tab.empty()) {
        tab.resize(B_PLUTO + 1);
        for (int p = B_MARS; p <= B_PLUTO; p++) {
            double m = B[p].d.mass;
            for (const Body& o : B)
                if (o.d.parent == p && o.d.moonA > 0) m += o.d.mass;
            for (size_t k = 0; k < B.size(); k++)
                if (B[k].d.parent == p && B[k].d.moonA > 0 && B[k].d.mass / m * B[k].d.moonA > 0.5)
                    tab[p].push_back({(int)k, B[k].d.mass / m});
        }
    }
    if (i < B_MARS || i > B_PLUTO) return V3();
    V3 o;
    for (const Share& sh : tab[i]) o = o - MoonRelative(B[sh.k], t) * sh.q;
    return o;
}
// 系の重心の位置（軌道の線はこれから描く。惑星の中心では衛星との揺れが入る。冥王星はカロンとの 6.4 日周期で 2,100 km）
static V3 SimBarycenterPos(const std::vector<Body>& B, int i, double t) {
    if (i == B_EARTH) return EarthPos(B[i].d, t);
    return TrackBlend(B[i].d, t, PlanetPos(B[i].d, t), [&](int k) { return k == B_EARTH ? EarthPos(B[k].d, t) : PlanetPos(B[k].d, t); });
}
static V3 SimPlanetPos(const std::vector<Body>& B, int i, double t) { return SimBarycenterPos(B, i, t) + BarycenterOffset(B, i, t); }

// ---------------------------------------------------------------- 惑星の環
// 土星は Voyager 2 の観測（assets/saturn_rings.png）。天王星・海王星・木星は NASA NSSDCA の Ring Fact Sheet の
// 半径・幅・垂直の光学的厚さ τ から、起動時に半径方向の不透明度の表を作る。天王星の環は細くて暗く、海王星と木星の環は
// τ が 10⁻²〜10⁻⁷ と非常に薄いので、そのままでは見えない。gain 倍に強調する
struct RingBand { double r, w, tau; };   // 中心の半径 km, 幅 km, τ
struct RingSet {
    int body;
    double inner, outer;   // 表の範囲 km
    double gain;           // τ に掛ける倍率（見やすくするための強調）
    Col3 c1, c2;           // 濃い所 / 薄い所の色
    bool arcs;             // 海王星のアダムズ環の弧
    bool thin;             // 細い環: 遠くで画素より細くなっても線として見えるよう濃くする
    std::vector<RingBand> bands;   // 空なら assets/saturn_rings.png
};
static const std::vector<RingSet>& RingSets() {
    static const std::vector<RingSet> R = {
        {B_SATURN, 72000, 142500, 1, {0.93f, 0.86f, 0.72f}, {0.55f, 0.50f, 0.44f}, false, false, {}},
        {B_URANUS, 37000, 52000, 4, {0.62f, 0.62f, 0.65f}, {0.42f, 0.42f, 0.45f}, false, true,
         {{38000, 2500, 0.001},   // ζ（塵）
          {41837, 2, 0.3}, {42234, 2.5, 0.5}, {42571, 2.5, 0.3},          // 6, 5, 4
          {44718, 9, 0.35}, {45661, 9, 0.2},                               // α, β
          {47176, 1.5, 0.3}, {47176, 55, 0.002},                           // η（細い芯と広がり）
          {47627, 2.5, 1.5}, {48300, 6, 0.45}, {50023, 1.5, 0.15},         // γ, δ, λ
          {51149, 58, 1.0}}},                                              // ε
        {B_NEPTUNE, 40000, 64000, 25, {0.62f, 0.54f, 0.47f}, {0.44f, 0.38f, 0.33f}, true, true,
         {{41900, 2000, 1e-4},                           // ガレ環
          {53200, 113, 2e-3}, {55200, 4000, 1e-4},       // ルヴェリエ環, ラッセル環
          {57200, 100, 1e-4},                            // アラゴ環
          {62932, 35, 2e-3}}},                           // アダムズ環（弧はシェーダで）
        {B_JUPITER, 92000, 226000, 100000, {0.62f, 0.48f, 0.36f}, {0.40f, 0.31f, 0.24f}, false, false,
         {{107250, 30500, 1e-6},                         // ハロー
          {125750, 6500, 5e-6},                          // 主環
          {155500, 53000, 1e-7},                         // アマルテアのゴサマー環
          {177500, 97000, 3e-8}}},                       // テーベのゴサマー環
    };
    return R;
}
static const RingSet* RingOf(int body) {
    for (const RingSet& r : RingSets())
        if (r.body == body) return &r;
    return nullptr;
}

// 衛星の軌道面の基底（N: 昇交点の向き、Q: 軌道面の中で 90° 先）。t は J2000 からの日数（地球時）。昇交点は歳差で回る
static void MoonBasis(const Body& b, double t, V3* N, V3* Q) {
    const BodyDef& d = b.d;
    double node = (d.moonNode + d.moonDnode * t) * DEG;
    *N = b.oE1 * std::cos(node) + b.oE2 * std::sin(node);
    V3 M = Cross(b.oRef, *N);
    *Q = M * std::cos(d.moonIncl * DEG) + b.oRef * std::sin(d.moonIncl * DEG);
}

static std::vector<Body> InitBodies() {
    std::vector<Body> B;
    for (const BodyDef& d : BuildSolarSystem()) {
        Body b;
        b.d = d;
        B.push_back(b);
    }
    if (g_shapes.empty()) LoadShapes();
    for (size_t i = 0; i < B.size(); i++) {
        Body& b = B[i];
        const BodyDef& d = b.d;
        b.pole = d.inheritPole ? B[d.parent].pole : EquToRender(d.poleRA, d.poleDec);
        EquatorBasis(b.pole, &b.ex, &b.ez);
        b.pole0 = b.pole; b.ex0 = b.ex; b.ez0 = b.ez;
        if (!std::isnan(d.w0)) {
            // IAU の W は、天体の赤道が ICRF の赤道と交わる昇交点 Q（赤経 = 自転軸の赤経 + 90°）から測る
            V3 Q = Norm(Cross(EquToRender(0, 90), b.pole));
            b.primeOffset = std::atan2(-Dot(Q, b.ez), Dot(Q, b.ex));
        }
        b.outer = RingOf((int)i) ? RingOf((int)i)->outer : d.radius;   // 環のある惑星は環の外側まで
        if (const HazeWorld* hw = HazeWorldOf(d)) b.outer = d.radius + hw->top;   // 雲（もや）の層の上まで
        if (d.apolloTrack) {
            b.soi = 20;      // 近くにいる自機は宇宙船と一緒に移動する（月を回る間に月面の近くを飛ぶ自機を連れて行かないよう狭く）
            b.outer = 0.03;
        } else if (d.lander >= 0) {
            b.soi = 2;       // 近くにいる自機は着陸機と一緒に降りる（地表近くを飛ぶ自機を連れて行かないよう狭く）
            b.outer = d.lander == 0 ? 0.02 : 0.06;  // パラシュートの上まで: ホイヘンスの主パラシュート約 15 m、火星の着陸機約 55 m
        } else if (d.OwnPath()) {
            b.soi = 2;       // 着陸機と同じ
            b.outer = 0.003;
        } else if (d.probe >= 0 || d.tleN > 0) {
            b.soi = 2000;    // 近くにいる自機は探査機と一緒に移動する
            b.outer = d.tleN > 0 ? 0.06 : 0.03;  // 機体の大きさ（ISS は端から端まで 109 m。ワープの到着距離に使う）
        } else if (d.parent == 0) {
            b.soi = d.a_au * AU_KM * std::pow(d.mass / B[0].d.mass, 0.4);
            // 離心率の大きい軌道は、離心近点角の等間隔だけでは近日点付近が粗いので、真近点角の等間隔の点も混ぜる
            std::vector<double> Es;
            for (int k = 0; k <= 720; k++) Es.push_back(2 * PI * k / 720.0);
            if (d.e > 0.3)
                for (int k = 1; k < 720; k++) {
                    double nu = -PI + 2 * PI * k / 720.0;
                    double E = 2 * std::atan(std::sqrt((1 - d.e) / (1 + d.e)) * std::tan(nu / 2));
                    Es.push_back(E < 0 ? E + 2 * PI : E);
                }
            std::sort(Es.begin(), Es.end());
            for (double E : Es) b.orbit.push_back(PlanetOrbitPoint(d, E));
        } else if (d.exo >= 0) {
            b.soi = d.moonA * std::pow(d.mass / B[d.parent].d.mass, 0.4);
            for (int k = 0; k <= 360; k++) b.orbit.push_back(ExoRelative(d, B[d.parent].d, d.moonPeriod * k / 360.0));
        } else if (d.parent > 0) {
            b.soi = d.moonA * std::pow(d.mass / B[d.parent].d.mass, 0.4);
            V3 ref = d.eclipticRef ? Y_UP : B[d.parent].pole;
            V3 e1, e2;
            EquatorBasis(ref, &e1, &e2);
            e2 = Cross(ref, e1);
            if (d.jpl || d.orbitPole) {
                // JPL の基準面（Laplace 面か母天体の赤道面）か、与えた軌道面。昇交点経度は基準面と ICRF 赤道の昇交点から測る
                if (!std::isnan(d.framePoleRA)) ref = EquToRender(d.framePoleRA, d.framePoleDec);
                e1 = Norm(Cross(EquToRender(0, 90), ref));
                e2 = Cross(ref, e1);
            }
            b.oRef = ref;
            b.oE1 = e1;
            b.oE2 = e2;
            MoonBasis(b, 0, &b.oN, &b.oQ);
            for (int k = 0; k <= 180; k++) {
                double th = 2 * PI * k / 180.0;
                b.orbit.push_back((b.oN * std::cos(th) + b.oQ * std::sin(th)) * d.moonA);
            }
        }
        if (d.star >= 0) {
            // 連星の軌道（重心から見た、この星の 1 周分）
            const NearbyStar& ns = NEARBY_STARS[d.star];
            if (ns.P > 0)
                for (int k = 0; k <= 360; k++) b.orbit.push_back(BinaryRelative(ns, ns.P * 365.25 * k / 360.0) * ns.k);
        }
        if (d.parent >= 0) b.soi = std::max(b.soi, d.radius * 5);
        for (size_t k = 0; k < g_shapes.size(); k++)
            if (g_shapes[k].name == d.en) {
                b.shape = (int)k;
                b.outer = g_shapes[k].rmax;
            }
    }
    // 恒星の影響圏: 連星の伴星は近点距離の 0.3 倍（そのほかの系の中は主星）、主星と単独の星は、太陽を含む隣の系までの 0.45 倍
    for (Body& b : B) {
        if (b.d.star < 0) continue;
        const NearbyStar& ns = NEARBY_STARS[b.d.star];
        if (ns.P > 0 && ns.k > 0) {
            b.soi = 0.3 * ns.a * ARCSEC * StarDistance(ns) * (1 - ns.e);
            continue;
        }
        V3 p = StarBarycenter(ns, 0);
        double nearest = Len(p);
        for (const NearbyStar& o : NEARBY_STARS)
            if (o.system != ns.system) nearest = std::min(nearest, Len(StarBarycenter(o, 0) - p));
        b.soi = 0.45 * nearest;
    }
    // 探査機: 惑星中心の区間の境目での、シミュレータの惑星と実際の惑星の差
    if (g_probes.empty()) LoadProbeTracks();
    if (g_probeFixedTerrain < 0) BakeProbeFixed(B[B_EARTH]);   // 打ち上げの地球固定の区間（地形を読んで直した後は、そのまま）
    // 探査機ではない天体の軌跡（アポフィス）
    for (Body& b : B)
        for (size_t k = 0; k < g_probes.size(); k++)
            if (b.d.kind != KIND_PROBE && b.d.probe < 0 && g_probes[k].name == b.d.en && !g_probes[k].segs.empty()) b.d.track = (int)k;
    // アポロ計画の宇宙船: 軌跡を名前で結び付け、月中心の区間の境目での、シミュレータの月と実際の月の差を求める
    if (g_apollo.empty()) LoadApolloTracks();
    for (Body& b : B)
        for (size_t k = 0; b.d.apolloTrack && k < g_apollo.size(); k++)
            if (g_apollo[k].flight + "/" + g_apollo[k].name == b.d.apolloTrack) b.d.apollo = (int)k;
    for (ApolloTrack& tr : g_apollo)
        for (ApolloSeg& sg : tr.segs) {
            sg.deltaStart = MoonGeoPos(sg.t.front()) - sg.moonStart;
            sg.deltaEnd = MoonGeoPos(sg.t.back()) - sg.moonEnd;
        }
    // 人工衛星は軌跡の代わりに軌道要素で動く。探査機と同じ扱いにするため、空の軌跡の番号を割り当てる
    for (Body& b : B)
        if (b.d.tleN > 0 && b.d.probe < 0) {
            b.d.probe = (int)g_probes.size();
            g_probes.emplace_back();
        }
    // インジェニュイティ: 旅の始まりと終わりの時刻だけを持つ軌跡（位置は HeliOnMars で求める）
    for (Body& b : B)
        if (b.d.heli && b.d.probe < 0) {
            b.d.probe = (int)g_probes.size();
            b.d.probeModel = PM_HELI;
            ProbeTrack tr;
            tr.name = "Ingenuity";
            ProbeSeg sg;
            sg.body = MarsIndex(B);
            for (const double s : {HELI_FROM, HELI_TO}) sg.t.push_back(HELI_T0 + s / 86400), sg.p.push_back(V3(3390, 0, 0)), sg.v.push_back(V3());
            tr.segs.push_back(sg);
            g_probes.push_back(tr);
        }
    for (Body& b : B)   // ルノホート 1 号: 同じく
        if (b.d.luno && b.d.probe < 0) {
            b.d.probe = (int)g_probes.size();
            b.d.probeModel = PM_LUNO;
            ProbeTrack tr;
            tr.name = "Lunokhod 1";
            ProbeSeg sg;
            sg.body = B_MOON;
            for (const double s : {LUNO_FROM, LUNO_TO}) sg.t.push_back(LUNO_T0 + s / 86400), sg.p.push_back(V3(1738, 0, 0)), sg.v.push_back(V3());
            tr.segs.push_back(sg);
            g_probes.push_back(tr);
        }
    for (Body& b : B)
        if (std::strcmp(b.d.en, "Sputnik 1") == 0) b.d.probeModel = PM_SPUTNIK;
    for (Body& b : B)   // はやぶさ2 のカプセル: 同じく
        if (b.d.h2cap && b.d.probe < 0) {
            b.d.probe = (int)g_probes.size();
            b.d.probeModel = PM_H2C_FRESH;
            ProbeTrack tr;
            tr.name = "Hayabusa2 Capsule";
            ProbeSeg sg;
            sg.body = B_EARTH;
            for (const double s : {H2C_FROM, H2C_TO}) sg.t.push_back(H2C_T0 + s / 86400), sg.p.push_back(V3(6400, 0, 0)), sg.v.push_back(V3());
            tr.segs.push_back(sg);
            g_probes.push_back(tr);
        }
    for (Body& b : B)   // フィラエ: 同じく
        if (b.d.philae && b.d.probe < 0) {
            b.d.probe = (int)g_probes.size();
            b.d.probeModel = PM_PHILAE_BODY;
            ProbeTrack tr;
            tr.name = "Philae";
            ProbeSeg sg;
            for (size_t k = 0; k < B.size(); k++)
                if (B[k].d.spinTable) sg.body = (int)k;
            for (const double s : {PHILAE_FROM, PHILAE_TO}) sg.t.push_back(PHILAE_T0 + s / 86400), sg.p.push_back(V3(2.4, 0, 0)), sg.v.push_back(V3());
            tr.segs.push_back(sg);
            g_probes.push_back(tr);
        }
    // ディモルフォスの公転の位置を衝突の時刻の位置（BodyDef::moonAt）に合わせ、DART の軌跡の最後に、衝突の時刻にそこへ着く点を足す
    // （軌跡のデータは衝突の 93 秒前で終わる。そこからまっすぐ進むと、Horizons のディモルフォスの 0.14 km 横を通る）
    for (Body& m : B) {
        if (m.d.moonPeriod2 <= 0) continue;
        V3 at = EquVecToRender(m.d.moonAt[0], m.d.moonAt[1], m.d.moonAt[2]);
        double th = std::atan2(Dot(at, m.oQ), Dot(at, m.oN));
        m.d.moonPhase = (th - 2 * PI * m.d.moonChangeT / m.d.moonPeriod) / DEG;
        for (const Body& pr : B) {
            if (pr.d.probe < 0 || pr.d.probe >= (int)g_probes.size() || !pr.d.probeEnd || g_probes[pr.d.probe].segs.empty()) continue;
            ProbeSeg& sg = g_probes[pr.d.probe].segs.back();
            if (sg.body != m.d.parent || sg.t.back() >= m.d.moonChangeT) continue;
            V3 r = MoonRelative(m, m.d.moonChangeT);
            V3 v = (r - sg.p.back()) * (1.0 / (m.d.moonChangeT - sg.t.back()));
            sg.t.push_back(m.d.moonChangeT);
            sg.p.push_back(r);
            sg.v.push_back(v);
        }
    }
    for (ProbeTrack& tr : g_probes)
        for (ProbeSeg& sg : tr.segs) {
            if (sg.body <= 0 || sg.body >= (int)B.size() || sg.fixed) continue;
            sg.deltaStart = SimPlanetPos(B, sg.body, sg.t.front()) - sg.trueStart;
            sg.deltaEnd = SimPlanetPos(B, sg.body, sg.t.back()) - sg.trueEnd;
        }
    return B;
}

// 水星〜海王星と軌跡を持つ小惑星・彗星の軌道線: 時刻 t の位置と速度から求めた接触楕円（天体をちょうど通る。ほかの惑星に
// 引かれて少しずつ変わる）。posAt(時刻) は太陽からの位置
template <class F>
static void OsculatingOrbit(Body& b, double t, F posAt) {
    const double MU = 1.32712440018e11 * 86400.0 * 86400.0;   // 太陽の重力定数 km³/日²
    V3 r = posAt(t), v = posAt(t + 0.5) - posAt(t - 0.5);
    V3 h = Cross(r, v);
    double R = Len(r), a = 1 / (2 / R - Dot(v, v) / MU);
    V3 ev = Cross(v, h) * (1 / MU) - r * (1 / R);   // 近日点を向く離心率ベクトル
    double e = Len(ev);
    V3 P = e > 1e-9 ? ev * (1 / e) : r * (1 / R), Q = Norm(Cross(h, P));
    for (size_t k = 0; k < b.orbit.size(); k++) {
        double E = 2 * PI * k / (b.orbit.size() - 1);
        b.orbit[k] = P * (a * (std::cos(E) - e)) + Q * (a * std::sqrt(1 - e * e) * std::sin(E));
    }
}

// 天体の中心から向き dir（ワールド座標）の地表までの距離 km（形のモデルか、楕円体 + 地形の高さ）。spin: 自転角（NaN なら今の値）
static double SurfaceRadius(const Body& b, V3 dir, double spin = NAN);
static bool LandedProbePos(const std::vector<Body>& B, const BodyDef& d, double t, V3* pos, bool active);
// 衛星（月以外）の母天体からの位置。t は J2000 からの日数（世界時）
// JPL の軌道面の衛星は tools/fit_moon_orbits.py と同じ式: 昇交点は歳差で回り、平均の緯度引数 L に離心率による中心差を足す
// （近点引数も歳差で回る）。地球時で進める（2.92.0 までは世界時のままで、ΔT（2026 年で 69 秒）の分だけ遅れていた。フォボスで
// 0.9°、イオで 0.16°）。ディモルフォスは円軌道で、DART の衝突（世界時）に合わせる
static V3 MoonRelative(const Body& b, double t) {
    const BodyDef& d = b.d;
    if (!d.jpl) {
        double th = d.moonPhase * DEG + 2 * PI * t / d.moonPeriod;
        bool after = d.moonPeriod2 > 0 && t > d.moonChangeT;
        if (after)   // ディモルフォス: DART の衝突で公転周期が縮んだ
            th = (d.moonPhase + d.moonPhaseJump) * DEG + 2 * PI * (d.moonChangeT / d.moonPeriod + (t - d.moonChangeT) / d.moonPeriod2);
        return (b.oN * std::cos(th) + b.oQ * std::sin(th)) * (after && d.moonA2 > 0 ? d.moonA2 : d.moonA);
    }
    t += DeltaTDays(t);
    double L = d.moonPhase + 360.0 * t / d.moonPeriod + d.moonAcc * t * t;   // deg
    for (int k = 0; k < 2; k++)   // 周期的な揺れ（ミマス・テティスの秤動、ミランダ）
        if (d.libP[k] > 0) {
            double w = 2 * PI * t / d.libP[k];
            L += d.libA[k] * std::sin(w) + d.libB[k] * std::cos(w);
        }
    double e = d.moonE, M = (L - d.moonW0 - d.moonDw * t) * DEG;
    double u = L * DEG + 2 * e * std::sin(M) + 1.25 * e * e * std::sin(2 * M);
    double nu = u - (d.moonW0 + d.moonDw * t) * DEG;
    V3 N, Q;
    MoonBasis(b, t, &N, &Q);
    return (N * std::cos(u) + Q * std::sin(u)) * (d.moonA * (1 - e * e) / (1 + e * std::cos(nu)));
}

static void UpdateBodies(std::vector<Body>& B, double t) {
    for (Body& b : B) {
        const BodyDef& d = b.d;
        if (d.star >= 0) {
            b.pos = StarPos(d, t);
        } else if (d.parent < 0) {
            b.pos = V3();
        } else if (d.tleN > 0) {
            b.pos = B[B_EARTH].pos + SatellitePos(d, t);
            b.active = t >= d.launch;
        } else if (d.apollo >= 0) {
            // 地球と月は先に更新済み（宇宙船は配列の後ろ）
            b.pos = ApolloPosAt(B, d.apollo, t, [&](int i) { return B[i].pos; }, [&](int i) { return B[i].spin; }, &b.active);
        } else if (d.probe >= 0) {
            // 惑星は先に更新済み（探査機は配列の最後）
            if (d.heli) {
                const double s = (t - HELI_T0) * 86400;
                const Body& w = B[MarsIndex(B)];
                b.pos = w.pos + HeliOnMars(w, s, w.spin);
                b.active = HeliActive(s);
                continue;
            }
            if (d.luno) {
                const double s = (t - LUNO_T0) * 86400;
                b.pos = B[B_MOON].pos + LunoOnMoon(B[B_MOON], s, B[B_MOON].spin);
                b.active = LunoActive(s);
                continue;
            }
            if (d.h2cap) {
                b.active = H2cActive(t);
                b.pos = b.active ? H2cPosAt(B, t) : B[B_EARTH].pos;
                continue;
            }
            if (d.philae) {
                b.pos = PhilaePosAt(B, t);
                b.active = PhilaeActive(t);
                continue;
            }
            b.pos = ProbePosAt(d, t, [&](int i) { return B[i].pos; }, &b.active);
            if (LandedProbePos(B, d, t, &b.pos, b.active)) b.active = true;
        } else if (d.lander >= 0) {
            // 降りる天体と土星は先に更新済み（着陸機は配列の最後）
            b.pos = LanderPosAt(B, d.lander, t, [&](int i) { return B[i].pos; }, [&](int i) { return B[i].spin; }, &b.active);
        } else if (d.exo >= 0) {
            b.pos = B[d.parent].pos + ExoRelative(d, B[d.parent].d, t);   // 恒星は先に更新済み（惑星は配列の最後）
        } else if (d.parent == 0) {
            b.pos = &b == &B[B_EARTH] ? EarthPos(d, t) : PlanetPos(d, t);
            b.pos = TrackBlend(d, t, b.pos, [&](int i) { return B[i].pos; });
            int bi = (int)(&b - &B[0]);   // 太陽は原点
            // 軌跡を持つ天体の線も（2.93.0 までは J2000 の軌道要素の楕円のままで、軌跡の天体が線から外れていた。アポフィスは
            // 2029 年の地球接近の後）
            if ((d.vsop >= 0 || d.track >= 0) && std::fabs(t - b.orbitT) > 1.0) {
                b.orbitT = t;
                OsculatingOrbit(b, t, [&](double x) { return d.track >= 0 ? SimBarycenterPos(B, bi, x) : PlanetPos(d, x); });
            }
            b.pos = b.pos + BarycenterOffset(B, bi, t);
            if (&b == &B[B_EARTH]) {   // 地球の自転軸と赤道は歳差で回る（自転角 spin はこの赤道の上で測る）
                b.pole = PrecessFromJ2000(b.pole0, t);
                b.ex = PrecessFromJ2000(b.ex0, t);
                b.ez = PrecessFromJ2000(b.ez0, t);
            }
        } else if (&b == &B[B_MOON]) {
            b.pos = B[d.parent].pos + MoonGeoPos(t);
            // 軌道線は 1 日ごとに、今から 1 公転分の実際の経路で引き直す
            if (std::fabs(t - b.orbitT) > 1.0) {
                b.orbitT = t;
                for (size_t k = 0; k < b.orbit.size(); k++)
                    b.orbit[k] = MoonGeoPos(t + d.moonPeriod * k / (b.orbit.size() - 1));
            }
        } else {
            b.pos = B[d.parent].pos + MoonRelative(b, t);
            // 軌道面と近点が歳差で回る衛星は、軌道線を 1 日ごとにその時の楕円で引き直す（今の位置を通る）
            if (d.jpl && (d.moonE > 0 || d.moonDnode != 0) && std::fabs(t - b.orbitT) > 1.0) {
                b.orbitT = t;
                double tt = t + DeltaTDays(t), e = d.moonE, w = (d.moonW0 + d.moonDw * tt) * DEG;
                V3 N, Q;
                MoonBasis(b, tt, &N, &Q);
                for (size_t k = 0; k < b.orbit.size(); k++) {
                    double u = 2 * PI * k / (b.orbit.size() - 1);
                    b.orbit[k] = (N * std::cos(u) + Q * std::sin(u)) * (d.moonA * (1 - e * e) / (1 + e * std::cos(u - w)));
                }
            }
        }
        double rp = d.rotPeriod == 0 ? d.moonPeriod : d.rotPeriod;
        b.spin = std::fmod(d.spin0 * DEG + 2 * PI * t / rp, 2 * PI);
        if (!std::isnan(d.w0)) b.spin = std::fmod(b.primeOffset + (d.w0 + (d.spinTable ? CometSpinExtra(t) : 0)) * DEG + 2 * PI * t / rp, 2 * PI);
        if (&b == &B[B_MOON]) {
            SetMoonOrientation(b, t);   // 月は IAU の式（秤動で首を振る）
        } else if (d.parent > 0 && d.rotPeriod == 0) {
            // 衛星の自転は公転と同期: 経度 0°（本体 X 軸）を常に母天体へ向ける
            V3 u = B[d.parent].pos - b.pos;
            b.spin = std::atan2(-Dot(u, b.ez), Dot(u, b.ex));
        }
    }
}

// 楕円体表面までの半径（dir は単位ベクトル）
static double SurfaceRadius(const Body& b, V3 dir, double spin) {
    const bool now = std::isnan(spin);
    if (now) spin = b.spin;
    if (b.shape >= 0) {
        // 実際の形: 本体の座標系での向きから、外側の表面までの半径の表を補間する
        const Shape& sh = g_shapes[b.shape];
        double cs = std::cos(spin), sn = std::sin(spin);
        V3 X = b.ex * cs - b.ez * sn, Z = b.ex * sn + b.ez * cs;
        double x = Dot(dir, X), y = -Dot(dir, Z), z = Dot(dir, b.pole);
        // 今の時刻（自機・カメラ・高度）は、描いている面そのもの。表は粗く（フォボスで 730 m ごと）、面の内側に入って地面が透けて見える。
        // 時刻を渡して探査機の軌跡を求める時（自転角つき）は、今までどおり表で決める
        if (now) {
            const double r = ShapeMeshRadius(sh, V3(x, z, -y));
            if (r > 0) return r;
        }
        double fl = (std::asin(std::max(-1.0, std::min(1.0, z))) / PI + 0.5) * (sh.nlat - 1);
        double fo = std::fmod(std::atan2(y, x) / (2 * PI) + 1.0, 1.0) * sh.nlon;
        int i0 = std::min((int)fl, sh.nlat - 2), j0 = (int)fo % sh.nlon, j1 = (j0 + 1) % sh.nlon;
        double u = fl - i0, w = fo - std::floor(fo);
        auto R = [&](int i, int j) { return (double)sh.rad[(size_t)i * sh.nlon + j]; };
        return (R(i0, j0) * (1 - w) + R(i0, j1) * w) * (1 - u) + (R(i0 + 1, j0) * (1 - w) + R(i0 + 1, j1) * w) * u;
    }
    double a = b.d.radius, c = a * (1 - b.d.flattening);
    double y = Dot(dir, b.pole);
    double r = 1.0 / std::sqrt((1 - y * y) / (a * a) + y * y / (c * c));
    if (b.terrain >= 0) {   // 地表の高さ（自転込みの本体の座標系で地図を引く）
        double cs = std::cos(spin), sn = std::sin(spin);
        V3 X = b.ex * cs - b.ez * sn, Z = b.ex * sn + b.ez * cs;
        r += TerrainKm(b, V3(Dot(dir, X), y, Dot(dir, Z)));
    }
    return r;
}
// 天体の中心からのベクトルを、今の自転角の本体の座標系（実際の形のモデルの座標）へ。FromBodyAxes はその逆
static V3 ToBodyAxes(const Body& b, V3 v) {
    const double cs = std::cos(b.spin), sn = std::sin(b.spin);
    return V3(Dot(v, b.ex * cs - b.ez * sn), Dot(v, b.pole), Dot(v, b.ex * sn + b.ez * cs));
}
static V3 FromBodyAxes(const Body& b, V3 v) {
    const double cs = std::cos(b.spin), sn = std::sin(b.spin);
    return (b.ex * cs - b.ez * sn) * v.x + b.pole * v.y + (b.ex * sn + b.ez * cs) * v.z;
}
// 点 p（ワールド座標）から楕円体表面までの距離（高度）
static double SurfaceDist(const Body& b, V3 p) {
    V3 rel = p - b.pos;
    double d = Len(rel);
    if (d <= 0) return -b.d.radius;
    if (b.shape >= 0) {
        const double r = ShapeMeshRadius(g_shapes[b.shape], ToBodyAxes(b, rel) * (1.0 / d), d);
        if (r > 0) return d - r;
    }
    return d - SurfaceRadius(b, rel * (1.0 / d));
}
// 天体の中心から rel の点が、地面から clear km より近い（または中にある）時、外へ押し戻す。押した時は true で、out は押した向き。
// 実際の形の天体は、一番近い面から垂直に離す（真上へ上げると、張り出した崖に触れた時に崖の上まで跳んでしまう）
static bool PushOutOfGround(const Body& b, V3* rel, double clear, V3* out = nullptr) {
    const double d = Len(*rel);
    const V3 dir = *rel * (1.0 / d);
    if (b.shape < 0) {
        const double rs = SurfaceRadius(b, dir) + clear;
        if (d >= rs) return false;
        *rel = dir * rs;
        if (out) *out = dir;
        return true;
    }
    const Shape& sh = g_shapes[b.shape];
    if (d > sh.rmax * 1.01 + clear) return false;
    const V3 start = ToBodyAxes(b, *rel);
    V3 q = start;
    for (int i = 0; i < 6; i++) {   // くぼみの角では、1 つの面から離すと別の面に近づく
        const double l = Len(q);
        if (l < 1e-9) return false;
        const double g = l - ShapeMeshRadius(sh, q * (1.0 / l), l);
        double best = g < 0 ? -g * (1 + 1e-9) + 1e-9 : clear;
        V3 at;
        const double lim = best;
        ShapeNearest(sh, q, &best, &at);
        if (best >= lim && g >= 0) break;
        V3 n = g < 0 ? at - q : q - at;
        n = Len(n) > 1e-9 ? Norm(n) : q * (1.0 / l);
        q = at + n * (clear * (1 + 1e-6));
    }
    if (Len(q - start) < 1e-12) return false;
    *rel = FromBodyAxes(b, q);
    if (out) *out = Norm(FromBodyAxes(b, q - start));
    return true;
}
// 点 p（天体の外側、高さ alt km）から一番近い地面までの距離 km。くぼみの中や崖のそばでは、真下の地面より横の壁のほうが近い
static double NearestGround(const Body& b, V3 p, double alt) {
    const V3 rel = p - b.pos;
    const double d = Len(rel);
    if (alt <= 0 || alt > b.d.radius * 4) return alt;
    double best = alt;
    if (b.shape >= 0) {
        V3 at;
        ShapeNearest(g_shapes[b.shape], ToBodyAxes(b, rel), &best, &at);
    } else if (b.terrain >= 0 && alt < 20) {
        const V3 up = rel * (1.0 / d), e = Norm(Cross(std::fabs(up.y) < 0.9 ? V3(0, 1, 0) : V3(1, 0, 0), up)), n = Cross(up, e);
        for (int i = 0; i < 48; i++) {   // まわりの 12 方位 × 4 つの距離
            const double a = (i % 12 + 0.5 * (i / 12 % 2)) * (PI / 6), h = alt * (0.25 + 0.25 * (i / 12));
            const V3 g = rel + (e * std::cos(a) + n * std::sin(a)) * h;
            const V3 w = Norm(g);
            best = std::min(best, Len(w * SurfaceRadius(b, w) - rel));
        }
    }
    return best;
}
static double SpinAt(const std::vector<Body>& B, int i, double t);
// 時刻 t の天体の位置と自転角（UpdateBodies と同じ式を 1 天体分だけ。出入りの時刻を探すのに何百回も呼ぶ）
static V3 PosAt(const std::vector<Body>& B, int i, double t) {
    const BodyDef& d = B[i].d;
    if (d.star >= 0) return StarPos(d, t);
    if (d.parent < 0) return V3();
    if (d.tleN > 0) return PosAt(B, B_EARTH, t) + SatellitePos(d, t);
    if (d.philae) return PhilaePosAt(B, t);
    if (d.h2cap) return H2cPosAt(B, t);
    if (d.luno) return PosAt(B, B_MOON, t) + LunoOnMoon(B[B_MOON], (t - LUNO_T0) * 86400, SpinAt(B, B_MOON, t));
    if (d.heli) return PosAt(B, MarsIndex(B), t) + HeliOnMars(B[MarsIndex(B)], (t - HELI_T0) * 86400, SpinAt(B, MarsIndex(B), t));
    if (d.apollo >= 0) {
        bool act;
        return ApolloPosAt(B, d.apollo, t, [&](int k) { return PosAt(B, k, t); }, [&](int k) { return SpinAt(B, k, t); }, &act);
    }
    if (d.probe >= 0) {
        bool act;
        V3 p = ProbePosAt(d, t, [&](int k) { return PosAt(B, k, t); }, &act);
        LandedProbePos(B, d, t, &p, act);
        return p;
    }
    if (d.lander >= 0) {
        bool act;
        return LanderPosAt(B, d.lander, t, [&](int k) { return PosAt(B, k, t); }, [&](int k) { return SpinAt(B, k, t); }, &act);
    }
    if (d.exo >= 0) return PosAt(B, d.parent, t) + ExoRelative(d, B[d.parent].d, t);
    if (d.parent == 0)
        return i == B_EARTH ? EarthPos(d, t)
                            : TrackBlend(d, t, PlanetPos(d, t), [&](int k) { return PosAt(B, k, t); }) + BarycenterOffset(B, i, t);
    if (i == B_MOON) return PosAt(B, B_EARTH, t) + MoonGeoPos(t);
    return PosAt(B, d.parent, t) + MoonRelative(B[i], t);
}
static double SpinAt(const std::vector<Body>& B, int i, double t) {
    const Body& b = B[i];
    const BodyDef& d = b.d;
    if (i == B_MOON) {   // 月は IAU の式（自転軸の向きは今の値のまま）
        double ra, dec, W;
        MoonOrientation(t, &ra, &dec, &W);
        return std::fmod(b.primeOffset + W * DEG, 2 * PI);
    }
    if (d.parent > 0 && d.rotPeriod == 0) {
        V3 u = PosAt(B, d.parent, t) - PosAt(B, i, t);
        return std::atan2(-Dot(u, b.ez), Dot(u, b.ex));
    }
    double rp = d.rotPeriod == 0 ? d.moonPeriod : d.rotPeriod;
    if (!std::isnan(d.w0)) return std::fmod(b.primeOffset + (d.w0 + (d.spinTable ? CometSpinExtra(t) : 0)) * DEG + 2 * PI * t / rp, 2 * PI);
    return std::fmod(d.spin0 * DEG + 2 * PI * t / rp, 2 * PI);
}

// 小天体に降りた探査機（ロゼッタ・NEAR シューメーカー）: 軌跡（JPL Horizons）と形のモデルは別々の解なので、降りる所で
// 地表と 50〜150 m ずれる。最後の区間では地表から 2 m より下へ行かないようにし、データの終わりの後は、最後の点の天体固定の
// 向きのまま、終わりの時の降りる速さで地表から 2 m の所まで降りて、天体と一緒に回る（実際に今も地表にある）。
// active: 軌跡のデータの範囲内か。位置を決めたら true
static bool LandedProbePos(const std::vector<Body>& B, const BodyDef& d, double t, V3* pos, bool active) {
    if (!d.probeLanded || d.probe < 0 || d.probe >= (int)g_probes.size() || g_probes[d.probe].segs.empty()) return false;
    const ProbeSeg& s = g_probes[d.probe].segs.back();
    if (s.body <= 0 || s.body >= (int)B.size() || t < s.t.front() || (!active && t <= s.t.back())) return false;
    const Body& b = B[s.body];
    double spin = SpinAt(B, s.body, t);
    V3 c = PosAt(B, s.body, t);
    if (active) {
        V3 rel = *pos - c;
        double r = Len(rel);
        if (r <= 0) return false;
        V3 dir = rel * (1.0 / r);
        double rs = SurfaceRadius(b, dir, spin) + 0.002;
        if (r < rs) *pos = c + dir * rs;
        return true;
    }
    auto axes = [&](double sp, V3* X, V3* Z) {
        double cs = std::cos(sp), sn = std::sin(sp);
        *X = b.ex * cs - b.ez * sn;
        *Z = b.ex * sn + b.ez * cs;
    };
    double tEnd = s.t.back();
    V3 X, Z, P = b.pole, r = s.p.back();
    // 月（チャンドラヤーン 3 号）は秤動で自転軸も首を振るので、データの終わりと今のそれぞれの時刻の軸で地表に固定する
    // （今の軸だけで測ると、何年も後には 3° ほど（月面で 約 90 km）ずれる）
    if (s.body == B_MOON) MoonFixedAxesAt(tEnd, &X, &Z, &P);
    else axes(SpinAt(B, s.body, tEnd), &X, &Z);
    double x = Dot(r, X), y = Dot(r, Z), z = Dot(r, P);
    P = b.pole;
    if (s.body == B_MOON) MoonFixedAxesAt(t, &X, &Z, &P);
    else axes(spin, &X, &Z);
    V3 dir = Norm(X * x + Z * y + P * z);
    double rEnd = Len(r), vDown = -Dot(s.v.back(), r * (1.0 / rEnd));   // km/日
    double rs = SurfaceRadius(b, dir, spin) + 0.002;
    *pos = c + dir * std::max(rs, vDown > 0 ? rEnd - vDown * (t - tEnd) : rs);
    return true;
}

// 地上の点（天体固定座標 f）から見たターゲットの高度・方位 rad（方位は北から東回り）
static void AltAz(const std::vector<Body>& B, int g, V3 f, int target, double t, double* alt, double* az) {
    const Body& b = B[g];
    double s = SpinAt(B, g, t), cs = std::cos(s), sn = std::sin(s);
    V3 X = b.ex * cs - b.ez * sn, Z = b.ex * sn + b.ez * cs;
    V3 pg = PosAt(B, g, t), rel = X * f.x + b.pole * f.y + Z * f.z;
    V3 up = Norm(rel), v = Norm(PosAt(B, target, t) - (pg + rel));
    V3 north = b.pole - up * Dot(b.pole, up);
    north = Len(north) < 1e-9 ? Norm(X - up * Dot(X, up)) : Norm(north);
    V3 east = Cross(north, up);
    *alt = std::asin(std::max(-1.0, std::min(1.0, Dot(v, up))));
    *az = std::fmod(std::atan2(Dot(v, east), Dot(v, north)) + 2 * PI, 2 * PI);
}

// 天体を照らす恒星（太陽系の天体は太陽、恒星はその星自身）
static int HostStar(const std::vector<Body>& B, int i) {
    while (B[i].d.parent > 0) i = B[i].d.parent;
    return B[i].d.kind == KIND_STAR ? i : B_SUN;
}

static double MinAltitude(const Body& b) { return std::max(0.03, b.d.radius * 1e-5); }

static Color BodyColor(const Body& b, float bright = 1.0f) {
    const Col3& c = b.d.c1;
    auto f = [&](float v) { return (unsigned char)std::min(255.0f, (v * 0.7f + 0.3f) * 255 * bright); };
    return {f(c.r), f(c.g), f(c.b), 255};
}
