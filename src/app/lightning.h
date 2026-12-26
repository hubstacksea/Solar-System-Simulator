// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 宇宙から見た、地球の夜側の雷。main.cpp の一部で、clouds.h の後に render3d.h が読み込む（単体ではコンパイルしない）
//
// 観測に基づくもの: 場所と月ごとの多さ（tools/make_lightning_asset.py。全体で毎秒 34〜58 回）、陸では午後 3〜5 時ごろに多いこと、
// 1 回が 0.5 秒ほどの間に何度か光ること、海の雷の方が約 4 割広く明るいこと。
// 推定: 一つひとつの雷の時刻と場所。いつも約 2000 個の雷雨があり、1 時間ほどで入れ替わるとして、番号と時刻から決まる乱数で決める
// （同じ日時なら、いつ見ても同じ。時間を止めれば止まり、戻せば逆にたどる）。
// 昼側では日なたの雲の明るさに紛れて見えないので描かない。時間を速めると、1 コマの間の平均の明るさになるので淡くなる

static const int LIGHTNING_STORMS = 2000, LIGHTNING_W = 360, LIGHTNING_H = 180, LIGHTNING_CLOUD_W = 1024;
static const double LIGHTNING_LIFE = 3600;   // 雷雨の入れ替わり 秒

struct Lightning {
    bool tried = false;
    Shader sh{};
    int l[5]{};
    std::vector<float> cdf[12];          // 月ごとに、その升までの回数の合計（回/秒）
    std::vector<unsigned char> cloud;    // 雲の分布の縮小（光らせる雲を探す）
    struct Storm {
        long long epoch = -1;
        V3 u;                // 地球と一緒に回る座標（x: 経度 0°、y: 北、z: 西経 90°）
        float rate = 0;      // 1 秒あたりの回数（盛りの時）
        bool sea = false;
    };
    std::vector<Storm> storm;
};
static Lightning g_li;

// 0〜1 の乱数。i: 雷雨、e: 時刻の番号、k: 用途
static double LightningRand(long long i, long long e, int k) {
    unsigned long long x = (unsigned long long)i * 0x9E3779B97F4A7C15ull ^ (unsigned long long)e * 0xC2B2AE3D27D4EB4Full ^ (unsigned long long)(k + 1) * 0x165667B19E3779F9ull;
    x ^= x >> 30; x *= 0xBF58476D1CE4E5B9ull;
    x ^= x >> 27; x *= 0x94D049BB133111EBull;
    x ^= x >> 31;
    return (double)(x >> 11) / 9007199254740992.0;
}

// 雲の画像を読み、縮小した写しを雷のために残す
static Texture2D LoadEarthClouds() {
    EmbeddedFile f = EarthCloudsJpg();
    Texture2D t{};
    if (!f.data) return t;
    Image img = LoadImageFromMemory(".jpg", f.data, (int)f.size);
    if (!img.data) return t;
    int step = img.width / LIGHTNING_CLOUD_W, ch = img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE ? 1 : img.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8 ? 3 : 0;
    if (ch && step > 0) {
        const unsigned char* px = (const unsigned char*)img.data;
        g_li.cloud.resize(LIGHTNING_CLOUD_W * LIGHTNING_CLOUD_W / 2);
        for (int y = 0; y < LIGHTNING_CLOUD_W / 2; y++)
            for (int x = 0; x < LIGHTNING_CLOUD_W; x++) {
                int s = 0;
                for (int k = 0; k < 4; k++) s += px[((size_t)(y * step + (k / 2) * step / 2) * img.width + x * step + (k % 2) * step / 2) * ch];
                g_li.cloud[y * LIGHTNING_CLOUD_W + x] = (unsigned char)(s / 4);
            }
    }
    t = MapTexture(img);
    UnloadImage(img);
    return t;
}

static bool LoadLightning() {
    if (g_li.tried) return g_li.sh.id != 0;
    EmbeddedFile f = EarthLightningPng();
    if (!f.data || g_li.cloud.empty()) return false;   // ブラウザ版: まだ届いていない
    g_li.tried = true;
    Image img = LoadImageFromMemory(".png", f.data, (int)f.size);
    const int W = LIGHTNING_W, H = LIGHTNING_H;
    if (img.data && img.width == W * 4 && img.height == H * 3 && img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
        const unsigned char* px = (const unsigned char*)img.data;
        for (int m = 0; m < 12; m++) {
            g_li.cdf[m].resize(W * H);
            double sum = 0;
            for (int y = 0; y < H; y++) {
                double area = 6371.0 * 6371.0 * DEG * DEG * std::cos((89.5 - y) * DEG);
                for (int x = 0; x < W; x++) {
                    double c = px[(m / 4 * H + y) * W * 4 + m % 4 * W + x] / 255.0;
                    sum += c * c * c * 200 * area / (365.25 * 86400);
                    g_li.cdf[m][y * W + x] = (float)sum;
                }
            }
        }
        g_li.storm.resize(LIGHTNING_STORMS);
        g_li.sh = LoadShaderFromMemory(GlslForPlatform(LIGHTNING_VS).c_str(), GlslForPlatform(LIGHTNING_FS).c_str());
        static const char* N[] = {"camP", "axX", "axY", "axZ", "cloudMap"};
        for (int k = 0; k < 5; k++) g_li.l[k] = GetShaderLocation(g_li.sh, N[k]);
    }
    UnloadImage(img);
    return g_li.sh.id != 0;
}
static void UnloadLightning() {
    if (g_li.sh.id) UnloadShader(g_li.sh);
    g_li = {};
}

static double LightningCloud(double lon, double lat) {   // 度
    int x = (int)std::floor((lon + 180) / 360 * LIGHTNING_CLOUD_W) & (LIGHTNING_CLOUD_W - 1);
    int y = std::max(0, std::min(LIGHTNING_CLOUD_W / 2 - 1, (int)((90 - lat) / 180 * (LIGHTNING_CLOUD_W / 2))));
    return g_li.cloud[y * LIGHTNING_CLOUD_W + x] / 255.0;
}

// 雷雨 i の、入れ替わりの番号 e での場所と回数。sun: 太陽の向き（地球と一緒に回る座標。入れ替わりの時刻のもの）
static void PlaceStorm(const Body& b, int i, long long e, V3 sun, float month) {
    Lightning::Storm& st = g_li.storm[i];
    st.epoch = e;
    int m = (int)month % 12;
    if (LightningRand(i, e, 0) < month - std::floor(month)) m = (m + 1) % 12;
    const std::vector<float>& cdf = g_li.cdf[m];
    double noon = std::atan2(-sun.z, sun.x) / DEG, lon = 0, lat = 0;
    for (int k = 0; k < 40; k++) {   // 陸では地方時による増減に合うまで選び直す
        double r = LightningRand(i, e, 10 + k * 4) * cdf.back();
        int c = std::min((int)cdf.size() - 1, (int)(std::upper_bound(cdf.begin(), cdf.end(), (float)r) - cdf.begin()));
        lon = c % LIGHTNING_W - 180 + LightningRand(i, e, 11 + k * 4);
        lat = 90 - c / LIGHTNING_W - LightningRand(i, e, 12 + k * 4);
        V3 u(std::cos(lat * DEG) * std::cos(lon * DEG), std::sin(lat * DEG), -std::cos(lat * DEG) * std::sin(lon * DEG));
        st.sea = TerrainKm(b, u) <= 0;
        // 地方時による増減（盛りを 1 とする目安）: 陸は 16 時ごろが盛りで、夜半まで続き、朝は少ない。海はほぼ一定
        double h = 12 + (lon - noon) / 15, d = h - 16;
        d -= 24 * std::floor(d / 24 + 0.5);
        double w = st.sea ? 0.45 : 0.2 + 0.8 * std::exp(-0.5 * d * d / (d < 0 ? 5.3 : 20.0));
        if (LightningRand(i, e, 13 + k * 4) < w) break;
    }
    // 雲の画像は 1 日の姿なので、近く（約 200 km まで）の一番厚い雲へ寄せる
    double best = -1, bx = lon, by = lat;
    for (int k = 0; k < 24; k++) {
        double a = 2 * PI * LightningRand(i, e, 200 + k * 2), r = 1.8 * std::sqrt(k / 23.0) * LightningRand(i, e, 201 + k * 2);
        double x = lon + r * std::cos(a) / std::max(0.2, std::cos(lat * DEG)), y = std::max(-89.0, std::min(89.0, lat + r * std::sin(a)));
        double c = LightningCloud(x, y);
        if (c > best + 0.02) best = c, bx = x, by = y;
    }
    st.u = V3(std::cos(by * DEG) * std::cos(bx * DEG), std::sin(by * DEG), -std::cos(by * DEG) * std::sin(bx * DEG));
    // 雷雨ごとの回数は、少ないものが多く、多いものは少ない
    double total = cdf.back();
    st.rate = (float)std::min(0.9, total / LIGHTNING_STORMS * -std::log(1 - LightningRand(i, e, 1) * 0.9997));
}

// 地球を描いた直後に、同じ投影で光を足す（s は 1 km の長さ）
static void DrawLightning(App& app, double s) {
    static double last = 1e300;
    const Cam& c = app.cam;
    const Body& b = app.B[B_EARTH];
    double now = app.tDays * 86400, span = std::fabs(now - last);   // このコマの間に進んだ時間
    last = now;
    if (span > 600) span = 0;   // 別の日時へ飛んだ直後
    if (span > 40 || !b.active || GetRelativity(app).on || !app.earthTex) return;
    V3 rel = CamRel(c, b.pos);
    double dist = Len(rel), R = b.d.radius, alt = dist - R;
    double vis = std::max(0.0, std::min(1.0, (alt - 50) / 60));   // 低空では雲の形が立体のもの（clouds.h）に替わるので描かない
    double px = alt / c.focal;   // 1 画素の大きさ km
    if (vis <= 0 || px > 60 || !LoadLightning()) return;
    double cw = std::cos(b.spin), sw = std::sin(b.spin), kf = R / (R - 21.385);
    V3 X = b.ex * cw - b.ez * sw, Z = b.ex * sw + b.ez * cw, sun = Norm(app.B[B_SUN].pos - b.pos), eye = rel * (-1 / dist);
    V3 sunB(Dot(sun, X), Dot(sun, b.pole), Dot(sun, Z));
    double horizon = std::acos(std::min(1.0, R / dist)) + std::acos(R / (R + 10)), cosH = std::cos(std::min(PI, horizon + 0.02));
    float month = EarthMonth(app.tDays);
    auto smooth = [](double a, double z, double v) { v = std::max(0.0, std::min(1.0, (v - a) / (z - a))); return v * v * (3 - 2 * v); };

    struct Quad { V3 p, e, n; double r, a; };
    static std::vector<Quad> q;
    q.clear();
    for (int i = 0; i < LIGHTNING_STORMS; i++) {
        double ph = now / LIGHTNING_LIFE + (i + 0.5) / LIGHTNING_STORMS;
        long long e = (long long)std::floor(ph);
        Lightning::Storm& st = g_li.storm[i];
        if (st.epoch != e) {   // 太陽の向きは雷雨の中ほどの時刻のもの（止めたり戻したりしても同じ場所になる）
            double a = -((e + 0.5 - (i + 0.5) / LIGHTNING_STORMS) * LIGHTNING_LIFE - now) / 86400 * 2 * PI;
            PlaceStorm(b, i, e, V3(sunB.x * std::cos(a) + sunB.z * std::sin(a), sunB.y, sunB.z * std::cos(a) - sunB.x * std::sin(a)), month);
        }
        V3 u = X * st.u.x + b.pole * (st.u.y / kf) + Z * st.u.z;
        double cu = Dot(u, eye);
        if (cu < cosH) continue;
        double night = 1 - smooth(-0.18, 0.02, Dot(Norm(u), sun));   // 街の明かりと同じ所から見えはじめる
        if (night <= 0) continue;
        double life = std::sin(PI * (ph - e)), p = st.rate * 2 * life * life;   // 盛り上がって消える（平均は rate）
        long long b1 = (long long)std::floor(now), b0 = (long long)std::floor(now - span - 1.6);
        for (long long t = b0; t <= b1; t++) {
            long long id = (long long)i * 100000 + 7;
            if (LightningRand(id, t, 0) >= p) continue;
            double t0 = t + LightningRand(id, t, 1), size = -std::log(1 - 0.98 * LightningRand(id, t, 2));   // 平均 1 ほど
            int n = 1 + (int)(size * 3.2 + LightningRand(id, t, 3) * 2);
            double dur = 0.25 + 0.35 * size, r0 = (6.0 + 2.5 * size) * (st.sea ? 1.18 : 1.0), light = 0;
            V3 off;
            for (int k = 0; k < n; k++) {
                double tk = t0 + (k ? dur * LightningRand(id, t, 10 + k * 4) : 0), amp = k ? 0.35 + 0.65 * LightningRand(id, t, 11 + k * 4) : 0.8;
                const double tau = 0.045;   // 目に残る分も含めた消え方（目安）
                double x1 = now - tk, x0 = x1 - span;
                if (x1 < 0 || x0 > 8 * tau) continue;
                double v = span < 1e-6 ? std::exp(-x1 / tau) : tau / span * (std::exp(-std::max(0.0, x0) / tau) - std::exp(-x1 / tau));
                v *= amp;
                light += v;
                off = off + V3(LightningRand(id, t, 12 + k * 4) - 0.5, 0, LightningRand(id, t, 13 + k * 4) - 0.5) * (v * r0 * 1.2);
            }
            light *= vis * night * (st.sea ? 1.35 : 1.0) * (0.7 + 0.3 * size);
            if (light < 0.004) continue;
            V3 un = Norm(u), ea = Norm(Cross(b.pole, un)), no = Cross(un, ea);
            double r = std::max(r0, px * 0.8), hz = std::max(0.05, Dot(un, Norm(rel * -1 - un * (R + 10))));
            // 1 画素より小さい光は広げた分だけ弱め、斜めに見る時は空気で弱める
            double a = light * (r0 * r0) / (r * r) * std::exp(-0.12 * (1 / hz - 1));
            q.push_back({(rel + u * (R + 10) + ea * off.x + no * off.z) * s, ea, no, r * s, a});
        }
    }
    if (q.empty()) return;
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    rlDisableDepthMask();
    BeginBlendMode(BLEND_ADD_COLORS);
    BeginShaderMode(g_li.sh);
    Vector3 ce = ToF(rel * s), ax = ToF(X), ay = ToF(b.pole * kf), az = ToF(Z);
    SetShaderValue(g_li.sh, g_li.l[0], &ce, SHADER_UNIFORM_VEC3);
    SetShaderValue(g_li.sh, g_li.l[1], &ax, SHADER_UNIFORM_VEC3);
    SetShaderValue(g_li.sh, g_li.l[2], &ay, SHADER_UNIFORM_VEC3);
    SetShaderValue(g_li.sh, g_li.l[3], &az, SHADER_UNIFORM_VEC3);
    rlSetTexture(app.earthClouds.id);
    rlBegin(RL_QUADS);
    for (const Quad& f : q) {
        rlColor4f((float)std::min(1.0, f.a / 4), 0, 0, 1);
        static const int CX[] = {-1, 1, 1, -1}, CY[] = {-1, -1, 1, 1};
        for (int k = 0; k < 4; k++) {
            V3 v = f.p + (f.e * CX[k] + f.n * CY[k]) * (f.r * 3);
            rlTexCoord2f(CX[k] * 3.0f, CY[k] * 3.0f);
            rlVertex3f((float)v.x, (float)v.y, (float)v.z);
        }
    }
    rlEnd();
    rlSetTexture(0);
    EndShaderMode();
    EndBlendMode();
    rlEnableDepthMask();
    rlEnableBackfaceCulling();
}
