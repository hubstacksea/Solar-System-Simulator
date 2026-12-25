// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
//
// 皆既日食で見えるコロナと、太陽の縁の赤い彩層と紅炎。どちらも 3D の前に描き、月の円盤が手前から隠す（食の始めと終わりに
// 片側の彩層が見え、月より外まで伸びた紅炎は皆既の間ずっと見える）。
// - 彩層: 厚さ 約 3,000〜5,000 km。その上に、高さ 3,000〜10,000 km の細い噴流（スピキュール）がのこぎりの歯のように並ぶ
// - 紅炎: 緯度の分布は 2010〜2020 年の観測の統計（arXiv:2402.13502 の図 7）、高さは 15〜150 Mm で多くは数十 Mm
//   （arXiv:1004.4553 とその引用）。数は活動周期の極大で多く、極小で半分ほど（目安）。極大に向けて高緯度の紅炎は極へ移る
// - 個々の紅炎の場所・形・寿命は、日付から決まる乱数による推定（実際の日食の写真とは一致しない）
// - 色は Hα（656 nm）を主に Hβ・He D3 の光が混じった赤紫で、日食の写真の見た目からの目安
#pragma once

static const char* LIMB_FS = R"(
#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform vec4 limb;       // x 四角の半幅（太陽の半径 = 1）, y 1 画素の大きさ（同）, z 濃さ, w 向きの基準（画面の角度 rad）
uniform vec4 promA[20];  // x 縁での向き（画面の角度 rad）, y 縁に沿った半幅, z 高さ, w 乱数 0〜1
uniform vec4 promB[20];  // x 1 / cos(縁からの奥行きの角度), y 傾き, z 上端の形（0.8 とがる〜2.4 丸い）, w 明るさ
uniform int promN;

float h2(ivec2 c) {
    uvec2 q = uvec2(c) * uvec2(1597334673u, 3812015801u);
    uint n = (q.x ^ q.y) * 1597334673u;
    n ^= n >> 15u;
    return float((n * 2654435769u) >> 8u) * (1.0 / 16777216.0);
}
float vn(vec2 x) {
    vec2 f = fract(x), u = f * f * (3.0 - 2.0 * f);
    ivec2 i = ivec2(floor(x));
    return mix(mix(h2(i), h2(i + ivec2(1, 0)), u.x), mix(h2(i + ivec2(0, 1)), h2(i + ivec2(1, 1)), u.x), u.y);
}
// 細かさ f（1 あたりの山の数）の模様が、画素より細かくなったら平均 0.5 へ薄れる
float vnL(vec2 x, float f, float px) { return mix(0.5, vn(x), clamp(1.5 - 3.0 * f * px, 0.0, 1.0)); }

// 紅炎 1 つの濃さ。s: 縁に沿った位置, z: 縁からの高さ
float prominence(vec4 A, vec4 B, float s, float z, float px) {
    float w = A.y, H = A.z, sd = A.w * 97.0;
    float zz = (1.0 + z) * B.x - 1.0;           // 縁の向こう側・手前側にある分だけ、根元が縁に隠れる
    if (abs(s) > w * 1.6 + H || zz > H * 1.3 + 2.0 * px) return 0.0;
    float y = zz / H;
    // 太い筋のゆがみと傾き（上へ行くほど横へ流れる）
    float bend = (vn(vec2(y * 1.7 + sd, sd)) - 0.5) * 0.5 * H * y + B.y * H * y * y
               + (vnL(vec2(s * 60.0 + sd, y * 4.0 + sd), 60.0, px) - 0.5) * 0.10 * H;
    float x = (s - bend) / w;
    // 上端の形: 端ほど低く、でこぼこ
    float top = (1.0 - pow(min(abs(x), 1.0), B.z)) * (0.45 + 0.95 * vn(vec2(x * 3.1 + sd, sd + 7.0)));
    top = min(top * (0.75 + 0.5 * vnL(vec2(x * 11.0 + sd, sd + 3.0), 11.0 / w, px)), 1.1);
    float e = max(px / H, 0.24);
    float body = smoothstep(-0.5 * e, 0.5 * e, top - y) * smoothstep(1.0, 1.0 - max(px / w, 0.3), abs(x));
    // 縦の細い糸と、根元の近くのすき間（足の間のアーチ）
    float th = vnL(vec2((s - bend * 1.4) * 95.0 + sd, y * 1.5 + sd), 95.0, px) * 0.55
             + vnL(vec2((s - bend) * 260.0 + sd, y * 3.0), 260.0, px) * 0.45;
    float gap = smoothstep(0.42, 0.62, vnL(vec2(x * 2.6 + sd * 1.3, y * 1.6 + sd), 2.6 / w, px) + 0.25 * y);
    return body * mix(0.25, 1.0, gap) * clamp(0.15 + 1.9 * (th - 0.2), 0.12, 1.0) * B.w;
}

void main() {
    vec2 p = (fragTexCoord * 2.0 - 1.0) * limb.x;
    float r = length(p), z = r - 1.0, px = limb.y;
    if (z < -0.03 - px) discard;
    float a = atan(p.y, p.x) - limb.w;          // 太陽の自転軸に合わせた向き（カメラが傾いても模様が縁に付いたまま）
    a -= 6.2831853 * floor(a / 6.2831853);
    // 彩層: 高さとともに薄れる光を画素の幅で平均する（画素より薄くても明るさの合計が合う）
    float sp = vnL(vec2(a * 160.0, 1.0), 160.0, px) * 0.6 + vnL(vec2(a * 420.0, 5.0), 420.0, px) * 0.4;
    float hs = 0.0034 * (0.55 + 0.9 * sp);
    float z0 = max(z - 0.5 * px, 0.0), z1 = max(z + 0.5 * px, 0.0);
    float chr = 1.6 * hs * (exp(-z0 / hs) - exp(-z1 / hs)) / px;
    float d = 0.0;
    for (int i = 0; i < promN; i++) {
        float s = atan(p.y, p.x) - promA[i].x;
        s -= 6.2831853 * floor(s / 6.2831853 + 0.5);
        d = 1.0 - (1.0 - d) * (1.0 - prominence(promA[i], promB[i], s, z, px));
    }
    d *= smoothstep(-0.5 * px, 0.5 * px, z);
    float al = 1.0 - (1.0 - min(chr, 1.0)) * (1.0 - d);
    if (al < 0.004) discard;
    // 濃い所ほど明るい桃色に
    vec3 c = mix(vec3(0.86, 0.05, 0.30), vec3(1.0, 0.34, 0.66), al * al);
    finalColor = vec4(c, al * limb.z);
}
)";

struct LimbGfx {
    Shader sh{};
    Texture2D white{};
    int loc[4]{};
};
static LimbGfx g_limb;

static void LoadEclipseLimb() {
    g_limb.sh = LoadShaderFromMemory(GlslForPlatform(MINIGLOBE_VS).c_str(), GlslForPlatform(LIMB_FS).c_str());
    static const char* N[] = {"limb", "promA", "promB", "promN"};
    for (int k = 0; k < 4; k++) g_limb.loc[k] = GetShaderLocation(g_limb.sh, N[k]);
    Image img = GenImageColor(1, 1, WHITE);
    g_limb.white = LoadTextureFromImage(img);
    UnloadImage(img);
}
static void UnloadEclipseLimb() {
    UnloadShader(g_limb.sh);
    UnloadTexture(g_limb.white);
}

// 太陽の全面にある紅炎（暗条）の 1 つ。日付だけから決まる
struct Prominence { double lat, lon, halfLon, half, height, lean, shape, bright, seed; };
static const int PROM_SLOTS = 34;
// 枠 k の時刻 tDays の紅炎（無ければ false）。1 つの枠は 40 日ごとに入れ替わり、現れて数日で育ち、終わりの数日で消える
static bool ProminenceAt(int k, double tDays, Prominence* p) {
    const double LIFE = 40;
    double u = tDays / LIFE + k * 0.6180339887;
    long long gen = (long long)std::floor(u);
    double f = u - (double)gen;
    uint64_t h = ((uint64_t)gen * 0x9E3779B97F4A7C15ull) ^ ((uint64_t)(k + 1) * 0xBF58476D1CE4E5B9ull);
    auto rnd = [&]() {
        h += 0x9E3779B97F4A7C15ull;
        uint64_t z = h;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return (double)((z ^ (z >> 31)) >> 11) * (1.0 / 9007199254740992.0);
    };
    double ssn, x;   // 現れた時の活動周期（途中で変わらないように）
    SunspotActivity(2000 + (tDays - f * LIFE) / 365.25, &ssn, &x);
    if (rnd() > 0.5 + 0.5 * std::min(1.0, ssn / 120)) return false;
    // 緯度: 南緯 90° から 10° ごとの割合（arXiv:2402.13502 図 7a）
    static const double LAT[18] = {.011, .019, .026, .051, .074, .077, .078, .077, .076, .073, .079, .080, .075, .070, .051, .043, .027, .013};
    double r = rnd(), v = rnd();
    int b = 0;
    while (b < 17 && r > LAT[b]) r -= LAT[b++];
    p->lat = -90 + 10 * (b + v);
    if (std::fabs(p->lat) > 50 && x < 0.45) {   // 極大へ向かう間、高緯度の紅炎の帯は 55° あたりから極の近くへ移る
        double a = 55 + 27 * x / 0.45 + 8 * (v - 0.5);
        p->lat = p->lat < 0 ? -a : a;
    }
    p->lat *= DEG;
    // 上の割合は縁で見えた数の割合。極に近いほど縁の近くにいる時間が長いので、その分だけ全面での数を減らす
    if (rnd() > std::cos(p->lat) * 1.1) return false;
    p->lon = 2 * PI * rnd();
    double age = f * LIFE, env = std::min(1.0, std::min(age / 4, (LIFE - age) / 3));
    // 高さ（上端）: 対数で中央 45 Mm。縁に沿った幅は平均で約 100 Mm。太陽の半径 696 Mm で割る
    auto gauss = [&]() { return std::sqrt(-2 * std::log(1 - rnd())) * std::cos(2 * PI * rnd()); };
    double hm = std::max(15.0, std::min(150.0, 45 * std::exp(0.5 * gauss())));
    double wm = std::max(30.0, std::min(260.0, 85 * std::exp(0.5 * gauss())));
    p->height = hm / 696 * std::max(0.05, env);
    p->half = 0.5 * wm / 696;
    p->halfLon = (0.02 + 0.09 * rnd()) / std::max(0.4, std::cos(p->lat));   // 東西に伸びた分
    p->lean = 0.7 * (rnd() - 0.5);
    p->shape = 0.8 + 1.6 * rnd();
    p->bright = 0.65 + 0.35 * rnd();
    p->seed = rnd();
    return true;
}

// 太陽の北極の、画面での向き（rad）。view: 自転軸が視線と直角に近いほど 1（極の真上からは 0）
static double SunPoleOnScreen(const App& app, Vector2 c, double* view) {
    const Body& b = app.B[B_SUN];
    V3 rel = ViewRel(app, b.pos), n = Norm(rel * -1.0), up = b.pole - n * Dot(b.pole, n);
    Vector2 q;
    *view = Len(up);
    if (*view < 1e-3 || !Project(app.cam, rel + Norm(up) * b.d.radius, &q)) return 0;
    return std::atan2(q.y - c.y, q.x - c.x);
}

// 皆既日食のコロナ: 太陽の縁から放射状に伸びる淡い光の筋。長い筋（流線）は太陽の赤道の方向に伸びる。
// 形は活動周期で変わり、黒点の多い年はほぼ丸く、少ない年は赤道へ長く極で短い。偏平さ ε（太陽の半径の 2 倍の所の等しい明るさの線の、
// 赤道と極の比 − 1。ルーデンドルフの指数）を黒点数から決める: 極大 0.01（2012 年、arXiv:1412.1155）、2016 年 0.16
// （arXiv:1610.07704）、極小は 0.25 とした（目安）。筋の一本一本は推定で、日付とともにゆっくり変わる
static void DrawCorona(const App& app, Vector2 c, float rs, float k) {
    double ssn, cyc, view = 0, base = SunPoleOnScreen(app, c, &view);
    SunspotActivity(2000 + app.tDays / 365.25, &ssn, &cyc);
    // 極の側から見ると、赤道の筋は全方向に広がって丸く見える
    const double act = std::min(1.0, ssn / 120), eps = (0.25 - 0.23 * act) * view * view;
    const double ph = app.tDays * 2 * PI / 27.27;   // 筋の並びが変わる速さの目安（太陽の自転）
    rs = std::max(rs, 3.0f);
    BeginBlendMode(BLEND_ADDITIVE);
    DrawCircleGradient((int)c.x, (int)c.y, rs * 2.6f, {235, 238, 255, (unsigned char)(110 * k)}, {200, 210, 255, 0});
    const int N = 240;
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < N; i++) {
        double a0 = 2 * PI * i / N, a1 = 2 * PI * (i + 1) / N;
        // 角度ごとの筋の長さ: 極からの向き（赤道で q = 1）。活動の弱い時ほど長い流線が赤道の近くに集まる
        auto len = [&](double a) {
            double b = a - base, s2 = std::sin(b) * std::sin(b), q = std::pow(s2, 1.0 + 0.8 * (1 - act));
            double mean = 0.42 + 0.08 * act;        // q の平均の目安（全体の大きさが変わらないように引く）
            double h = std::sin(b * 7.0 + 1.3 + 0.31 * ph) * 0.25 + std::sin(b * 13.0 + 0.4 - 0.47 * ph) * 0.15 + std::sin(b * 29.0 + 2.1 + 0.73 * ph) * 0.08;
            return rs * (1 + 1.95 * (1 + 2 * eps * (q - mean) / (1 - mean)) * (1 + h * (0.6 + 0.4 * q)));
        };
        float l0 = (float)len(a0), l1 = (float)len(a1);
        unsigned char al = (unsigned char)(150 * k);
        rlColor4ub(240, 242, 255, al); rlVertex2f(c.x + (float)std::cos(a0) * rs, c.y + (float)std::sin(a0) * rs);
        rlColor4ub(200, 210, 255, 0); rlVertex2f(c.x + (float)std::cos(a0) * l0, c.y + (float)std::sin(a0) * l0);
        rlColor4ub(240, 242, 255, al); rlVertex2f(c.x + (float)std::cos(a1) * rs, c.y + (float)std::sin(a1) * rs);
        rlColor4ub(240, 242, 255, al); rlVertex2f(c.x + (float)std::cos(a1) * rs, c.y + (float)std::sin(a1) * rs);
        rlColor4ub(200, 210, 255, 0); rlVertex2f(c.x + (float)std::cos(a0) * l0, c.y + (float)std::sin(a0) * l0);
        rlColor4ub(200, 210, 255, 0); rlVertex2f(c.x + (float)std::cos(a1) * l1, c.y + (float)std::sin(a1) * l1);
    }
    rlEnd();
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    EndBlendMode();
}

// 太陽の縁の彩層と紅炎。c: 画面の太陽の中心, rs: 見かけの半径（画素）, k: 濃さ（コロナと同じ）
static void DrawEclipseLimb(const App& app, Vector2 c, float rs, float k) {
    if (!g_limb.sh.id || rs < 2 || GetRelativity(app).on) return;
    const Body& b = app.B[B_SUN];
    V3 rel = ViewRel(app, b.pos), n = Norm(rel * -1.0);
    double cw = std::cos(b.spin), sw = std::sin(b.spin);
    V3 X = b.ex * cw - b.ez * sw, Z = b.ex * sw + b.ez * cw;
    // 縁の向き e（視線に垂直な単位ベクトル）の、画面での角度
    auto screenAng = [&](V3 e, float* a) {
        Vector2 q;
        if (!Project(app.cam, rel + e * b.d.radius, &q)) return false;
        *a = std::atan2(q.y - c.y, q.x - c.x);
        return true;
    };
    float A[80] = {0}, B[80] = {0}, base = 0;
    int cnt = 0;
    double view;
    base = (float)SunPoleOnScreen(app, c, &view);
    for (int i = 0; i < PROM_SLOTS && cnt < 20; i++) {
        Prominence q;
        if (!ProminenceAt(i, app.tDays, &q)) continue;
        // 東西に伸びた紅炎の中で、縁に最も近い所
        double best = 1e9;
        V3 e;
        for (int j = -2; j <= 2; j++) {
            double lo = q.lon + q.halfLon * j / 2, cl = std::cos(q.lat);
            V3 d = X * (cl * std::cos(lo)) + b.pole * std::sin(q.lat) - Z * (cl * std::sin(lo));
            double s = Dot(d, n);
            if (std::fabs(s) < best) best = std::fabs(s), e = d - n * s;
        }
        double cosd = std::sqrt(std::max(0.0, 1 - best * best));
        if ((1 + q.height) * cosd < 1.004) continue;   // 縁の外まで届かない
        float a;
        if (!screenAng(Norm(e), &a)) continue;
        float* pa = A + cnt * 4, *pb = B + cnt * 4;
        pa[0] = a; pa[1] = (float)q.half; pa[2] = (float)q.height; pa[3] = (float)q.seed;
        pb[0] = (float)(1 / cosd); pb[1] = (float)q.lean; pb[2] = (float)q.shape; pb[3] = (float)q.bright;
        cnt++;
    }
    const float HALF = 1.32f;
    float lv[4] = {HALF, 1 / rs, k, base};
    BeginShaderMode(g_limb.sh);
    SetShaderValue(g_limb.sh, g_limb.loc[0], lv, SHADER_UNIFORM_VEC4);
    SetShaderValueV(g_limb.sh, g_limb.loc[1], A, SHADER_UNIFORM_VEC4, 20);
    SetShaderValueV(g_limb.sh, g_limb.loc[2], B, SHADER_UNIFORM_VEC4, 20);
    SetShaderValue(g_limb.sh, g_limb.loc[3], &cnt, SHADER_UNIFORM_INT);
    DrawTexturePro(g_limb.white, {0, 0, 1, 1}, {c.x - rs * HALF, c.y - rs * HALF, 2 * rs * HALF, 2 * rs * HALF}, {0, 0}, 0, WHITE);
    EndShaderMode();
}
