// 月面車ルノホート 1 号と着陸機ルナ 17 号: 機体の形（ship_model.h の GenProbeMesh から使う）と、着陸から最初の走行までの動き。
// 公表値: 車輪の直径 510 mm・幅 200 mm、前後の軸の間 1,705 mm、左右の車輪の間 1,600 mm、床下 380 mm、高さ 1.35 m、
// パノラマカメラの高さ 1,113 mm、ふたの直径 2.15 m。着陸段・斜路の細かい寸法と、各部の形の細部は写真からの目安。形は自作。
// -Z が上、+Y が前、単位 m。車は左右の車輪の接地点の真ん中、着陸段は足の裏の真ん中が原点
#pragma once
#include <algorithm>
#include <cmath>

static const double LUNO_T0 = -10637.230555555556;            // 走り始め 1970-11-17 06:28:00 UTC（J2000 からの日数）
static const double LUNO_LAND = -9670;                        // 接地 03:46:50（走り始めからの秒）
static const double LUNO_FROM = LUNO_LAND - 30, LUNO_RAMP = -420, LUNO_TO = 260;   // 旅の始まり、斜路を降ろす（推定）、終わり
static const double LUNO_LAT = 38.2376, LUNO_LON = -35.0016;   // 着陸地点（LROC。places.h のルナ 17 号と同じ）
static const double LUNO_HEAD = 118;                          // 降りた向き（北から時計回り、度。推定）
static const double LUNO_DECK = 1.90, LUNO_EDGE = 1.45, LUNO_RUN = 3.55;   // 荷台の高さ、荷台の端（中心から）、斜路の水平の長さ（目安）
static const double LUNO_WB = 1.705, LUNO_TRACK = 1.60, LUNO_WR = 0.255;
static const double LUNO_SPEED = 0.8 / 3.6;                   // 低いほうの速さ 0.8 km/h
static const double LUNO_GOAL = LUNO_EDGE + LUNO_RUN + 1.1 + 20;   // 地面を 20 m

inline double LunoSmooth(double x) { x = x < 0 ? 0 : x > 1 ? 1 : x; return x * x * (3 - 2 * x); }
// 着陸段の足の高さ m: 高さ 20 m・秒速 2.5 m までは主エンジン（それより前の減速の強さは推定）、そこから小さいエンジン 2 基、2 m で切る
inline double LunoHeight(double s) {
    const double x = LUNO_LAND - s;
    if (x <= 0) return 0;
    const double a = 8.9;                                     // 20 m を通る時（接地の何秒前か。平均の秒速 2.25 m）
    if (x <= a) return 2.0 * x + 0.25 / a * x * x;
    const double y = x - a;
    return 20 + 2.45 * y + 0.75 * y * y;
}
inline double LunoThrust(double s) {                          // 1: 主エンジン、0.25: 小さいエンジン、0: 止まっている
    const double h = LunoHeight(s);
    return h <= 2 ? 0 : h < 20 ? 0.25 : 1;
}
// 走った長さ m（着陸段の中心から）。初めと終わりの 2 秒で速さを変える
inline double LunoDist(double s) {
    const double L = LUNO_GOAL, v = LUNO_SPEED, T = L / v + 2;
    if (s <= 0) return 0;
    if (s >= T) return L;
    auto up = [v](double t) { return t < 2 ? v * t * t / 4 : v * (t - 1); };
    return s < T / 2 ? up(s) : L - up(T - s);
}
inline double LunoStop() { return LUNO_GOAL / LUNO_SPEED + 2; }
inline double LunoLid(double s) { return LunoSmooth((s - LunoStop() - 8) / 45); }        // ふたの開き（0〜1。かかる時間は推定）
inline double LunoRamp(double s) { return LunoSmooth((s - LUNO_RAMP) / 40); }            // 斜路（0 立てた形、1 地面まで。時間は推定）
// 道のり d の地点の、着陸段を原点とした前・右の位置 m と向きの変化（ラジアン）。斜路を離れてからゆるく左へ曲がる（推定）
inline void LunoPath(double d, double* fwd, double* right, double* turn) {
    const double d0 = LUNO_EDGE + LUNO_RUN + 2, R = 26;
    if (d <= d0) { *fwd = d; *right = 0; *turn = 0; return; }
    const double a = (d - d0) / R;
    *fwd = d0 + R * std::sin(a);
    *right = -R * (1 - std::cos(a));
    *turn = -a;
}
// 荷台と斜路の上の面の高さ m（地面からの。地面の上では 0）
inline double LunoDeck(double f) { return f < LUNO_EDGE ? LUNO_DECK : f < LUNO_EDGE + LUNO_RUN ? LUNO_DECK * (1 - (f - LUNO_EDGE) / LUNO_RUN) : 0; }

inline Vector3 LunoP(double x, double y, double up) { return {(float)x, (float)y, (float)-up}; }
static const Color LU_MG = {196, 198, 196, 255}, LU_DARK = {58, 58, 62, 255}, LU_GREY = {134, 136, 138, 255}, LU_GOLD = {170, 140, 92, 255}, LU_WHITE = {226, 226, 220, 255},
                   LU_CELL = {26, 32, 62, 255}, LU_BLACK = {20, 20, 24, 255}, LU_TI = {150, 148, 142, 255};

// ふたの無い輪（内と外の半径 r0・r1、幅の半分 w）
inline void LunoHoop(ShipMeshBuilder& mb, Vector3 o, Vector3 ax, float r0, float r1, float w, int n, Color c) {
    const Vector3 u = Vector3Normalize(Vector3CrossProduct(ax, fabsf(ax.z) < 0.9f ? Vector3{0, 0, 1} : Vector3{0, 1, 0})), v = Vector3CrossProduct(ax, u);
    const float R[5] = {r0, r1, r1, r0, r0}, X[5] = {-w, -w, w, w, -w};
    for (int e = 0; e < 4; e++) {
        std::vector<std::vector<Vector3>> P(2);
        std::vector<std::vector<Color>> C(2, std::vector<Color>(n + 1, c));
        for (int j = 0; j < 2; j++)
            for (int i = 0; i <= n; i++) {
                const float a = 2 * PI * i / n;
                P[j].push_back(Vector3Add(Vector3Add(o, Vector3Scale(ax, X[e + j])), Vector3Add(Vector3Scale(u, R[e + j] * cosf(a)), Vector3Scale(v, R[e + j] * sinf(a)))));
            }
        mb.Grid(P, false, C, SM_METAL);
    }
}
// 車輪: 縁の輪 3 本に金網を張り、16 本のスポークと爪を付けたもの（+X が外）
inline void LunoWheel(ShipMeshBuilder& mb) {
    const float R = (float)LUNO_WR;
    for (int k = -1; k <= 1; k++) {
        const float x = k * 0.094f;
LunoHoop(mb, LunoP(x, 0, 0), {1, 0, 0}, R - 0.022f, R - 0.006f, 0.006f, 40, LU_TI);
    }
    for (int k = 0; k < 48; k++) {   // 金網: 斜めに交わる針金
        const float a = 2 * PI * k / 48;
        for (const float t : {0.26f, -0.26f})
            mb.Strut(LunoP(-0.095f, cosf(a) * (R - 0.007f), sinf(a) * (R - 0.007f)), LunoP(0.095f, cosf(a + t) * (R - 0.007f), sinf(a + t) * (R - 0.007f)), 0.0016f, LU_TI, SM_METAL);
    }
    for (int k = 0; k < 20; k++) {   // 爪
        const float a = 2 * PI * k / 20, c = cosf(a), s = sinf(a);
        mb.Strut(LunoP(-0.098f, c * R, s * R), LunoP(0.098f, c * R, s * R), 0.0062f, LU_MG, SM_METAL);
    }
    for (int k = 0; k < 16; k++) {   // スポーク（内と外へ 8 本ずつ）
        const float a = 2 * PI * k / 16, x = k & 1 ? 0.094f : -0.094f;
        mb.Strut(LunoP(x * 0.55f, cosf(a + 0.2f) * 0.055f, sinf(a + 0.2f) * 0.055f), LunoP(x, cosf(a) * (R - 0.014f), sinf(a) * (R - 0.014f)), 0.0034f, LU_MG, SM_METAL);
    }
    mb.Lathe(LunoP(0, 0, 0), {1, 0, 0}, {{-0.13f, 0.002f}, {-0.13f, 0.052f}, {-0.07f, 0.064f}, {0.06f, 0.064f}, {0.075f, 0.046f}, {0.082f, 0.002f}}, 30, LU_GREY, SM_METAL);
}

// ふた: 後ろの縁の蝶番が原点。閉じた形。内側（下の面）に太陽電池
inline void LunoCover(ShipMeshBuilder& mb) {
    const float R = 1.075f;
    mb.Lathe(LunoP(0, R, 0), {0, 0, -1}, {{0.0f, 0.002f}, {0.0f, R - 0.02f}, {0.012f, R}, {0.045f, R}, {0.075f, R - 0.05f}, {0.105f, R * 0.62f}, {0.118f, 0.002f}}, 72, LU_MG, SM_METAL);
    const int n = 17;
    for (int i = 0; i < n; i++)
        for (int k = 0; k < n; k++) {
            const float h = 0.94f * R / n, x = (2 * i + 1 - n) * h, y = (2 * k + 1 - n) * h;
            if (hypotf(x, y) + h * 1.2f < R - 0.02f) mb.Box(LunoP(x, R + y, -0.004f), {h * 0.95f, h * 0.95f, 0.003f}, LU_CELL, SM_GLASS);
        }
    for (int k = -1; k <= 1; k += 2) mb.Tube(LunoP(k * 0.22f - 0.05f, -0.01f, 0.02f), LunoP(k * 0.22f + 0.05f, -0.01f, 0.02f), 0.028f, 16, LU_GREY, SM_METAL);
}
static const double LUNO_HINGE_Y = -1.075, LUNO_HINGE_Z = 1.235;

inline void LunoBody(ShipMeshBuilder& mb) {
    // 本体: 上の広い、おけの形の気密室（マグネシウム合金）。断熱材で包む
    const float top = (float)LUNO_HINGE_Z;
    mb.Lathe(LunoP(0, 0, 0), {0, 0, -1}, {{0.40f, 0.002f}, {0.40f, 0.50f}, {0.405f, 0.555f}, {0.42f, 0.62f}, {0.45f, 0.685f}, {0.49f, 0.74f}, {0.55f, 0.80f}, {0.62f, 0.85f}, {0.70f, 0.895f}, {0.79f, 0.935f}, {0.89f, 0.975f}, {1.00f, 1.012f}, {top - 0.075f, 1.065f}, {top - 0.065f, 1.085f}, {top - 0.005f, 1.085f}, {top - 0.005f, 1.02f}, {top - 0.045f, 1.00f}, {top - 0.045f, 0.002f}}, 72, LU_MG, SM_METAL);
    for (int k = 0; k < 24; k++) {   // 断熱材の継ぎ目の帯
        const float a = 2 * PI * k / 24, c = cosf(a), s = sinf(a);
        mb.Strut(LunoP(c * 0.805f, s * 0.805f, 0.56f), LunoP(c * 1.024f, s * 1.024f, 1.02f), 0.007f, LU_GREY, SM_PLAIN);
    }
    // 足回り: 左右の箱から、車輪ごとの腕
    for (int k = -1; k <= 1; k += 2) {
        mb.Box(LunoP(k * 0.50f, 0, 0.43f), {0.085f, 0.86f, 0.055f}, LU_GREY, SM_METAL);
        for (int i = 0; i < 4; i++) {
            const float y = (float)(LUNO_WB * (0.5 - i / 3.0));
            mb.Box(LunoP(k * 0.60f, y, 0.44f), {0.055f, 0.070f, 0.070f}, LU_DARK, SM_METAL);
            mb.Strut(LunoP(k * 0.63f, y + 0.07f, 0.47f), LunoP(k * 0.70f, y, 0.275f), 0.018f, LU_MG, SM_METAL);
            mb.Strut(LunoP(k * 0.63f, y - 0.07f, 0.47f), LunoP(k * 0.70f, y, 0.275f), 0.018f, LU_MG, SM_METAL);
        }
    }
    // 前: テレビカメラ 2 台（筒の先にガラス）、上のアンテナの台、反射器
    for (int k = -1; k <= 1; k += 2) {
        const Vector3 a = LunoP(k * 0.25f, 0.84f, 0.90f), b = LunoP(k * 0.25f, 1.17f, 0.87f), c = LunoP(k * 0.25f, 1.185f, 0.869f);
        mb.Tube(a, b, 0.088f, 28, LU_MG, SM_METAL);
        mb.Tube(b, c, 0.097f, 28, LU_DARK, SM_METAL);
        mb.Tube(c, LunoP(k * 0.25f, 1.190f, 0.8685f), 0.070f, 28, LU_BLACK, SM_GLASS);
        // 横のパノラマカメラ（前後に傾けた円筒。軸の高さ 1.113 m は公表値）と、後ろのもの
        mb.Tube(LunoP(k * 0.96f, 0.30f, 1.01f), LunoP(k * 1.10f, 0.33f, 1.113f), 0.060f, 24, LU_WHITE, SM_PAINT);
        mb.Tube(LunoP(k * 1.10f, 0.33f, 1.113f), LunoP(k * 1.17f, 0.345f, 1.155f), 0.042f, 24, LU_BLACK, SM_GLASS);
        mb.Tube(LunoP(k * 0.94f, -0.42f, 0.88f), LunoP(k * 1.14f, -0.46f, 0.88f), 0.055f, 24, LU_WHITE, SM_PAINT);
    }
    mb.Box(LunoP(0, 1.04f, 1.085f), {0.224f, 0.0375f, 0.102f}, LU_GREY, SM_METAL);   // フランスのレーザー反射器 44.8 × 20.4 × 7.5 cm
    for (int i = 0; i < 7; i++)
        for (int k = 0; k < 2; k++) mb.Tube(LunoP(-0.186f + 0.062f * i, 1.078f, 1.036f + 0.098f * k), LunoP(-0.186f + 0.062f * i, 1.081f, 1.036f + 0.098f * k), 0.029f, 12, {92, 104, 128, 255}, SM_GLASS);
    // 細い向きのアンテナ（らせん）: 前の右上の腕の先。太い円すいのアンテナ: 前の左
    mb.Tube(LunoP(0.50f, 0.93f, 1.02f), LunoP(0.50f, 1.00f, 1.34f), 0.032f, 20, LU_MG, SM_METAL);
    mb.Box(LunoP(0.50f, 1.00f, 1.37f), {0.055f, 0.055f, 0.045f}, LU_GREY, SM_METAL);
    mb.Lathe(LunoP(0.50f, 1.02f, 1.40f), Vector3Normalize(LunoP(0.10f, 0.45f, 1.0f)), {{0.0f, 0.002f}, {0.0f, 0.115f}, {0.012f, 0.115f}, {0.012f, 0.020f}, {0.56f, 0.014f}, {0.57f, 0.001f}}, 28, LU_MG, SM_METAL);
    {
        const Vector3 o = LunoP(0.50f, 1.02f, 1.41f), d = Vector3Normalize(LunoP(0.10f, 0.45f, 1.0f)), u = Vector3Normalize(Vector3CrossProduct(d, {1, 0, 0})), w = Vector3CrossProduct(d, u);
        Vector3 last{};
        for (int i = 0; i <= 120; i++) {
            const float a = 2 * PI * i / 12.0f, r = 0.052f;
            const Vector3 p = Vector3Add(Vector3Add(o, Vector3Scale(d, 0.03f + 0.52f * i / 120)), Vector3Add(Vector3Scale(u, r * cosf(a)), Vector3Scale(w, r * sinf(a))));
            if (i) mb.Strut(last, p, 0.0042f, LU_GOLD, SM_METAL);
            last = p;
        }
    }
    mb.Lathe(LunoP(-0.50f, 0.98f, 1.02f), {0, 0, -1}, {{0.0f, 0.002f}, {0.0f, 0.055f}, {0.10f, 0.055f}, {0.36f, 0.016f}, {0.37f, 0.001f}}, 24, LU_WHITE, SM_PAINT);
    for (int k = -1; k <= 1; k += 2)   // 棒のアンテナ 4 本
        for (const float y : {0.62f, -0.62f}) mb.Strut(LunoP(k * 0.84f, y, 1.10f), LunoP(k * 1.02f, y * 1.28f, 1.72f), 0.0045f, LU_MG, SM_METAL);
    // 後ろ: 熱源（ポロニウム 210）の箱と、走った長さを測る 9 番目の車輪
    mb.Lathe(LunoP(0, -1.03f, 0.62f), {0, 0, -1}, {{0.0f, 0.002f}, {0.0f, 0.135f}, {0.30f, 0.135f}, {0.33f, 0.10f}, {0.33f, 0.002f}}, 30, LU_DARK, SM_METAL);
    for (int i = 0; i < 9; i++) mb.Lathe(LunoP(0, -1.03f, 0.64f + 0.032f * i), {0, 0, -1}, {{0.0f, 0.13f}, {0.0f, 0.165f}, {0.005f, 0.165f}, {0.005f, 0.13f}}, 30, LU_GREY, SM_METAL);
    mb.Strut(LunoP(0.06f, -0.90f, 0.48f), LunoP(0.06f, -1.22f, 0.10f), 0.015f, LU_MG, SM_METAL);
    LunoHoop(mb, LunoP(0, -1.22f, 0.10f), {1, 0, 0}, 0.088f, 0.10f, 0.02f, 28, LU_TI);
    for (int k = 0; k < 14; k++) {
        const float a = 2 * PI * k / 14;
        mb.Strut(LunoP(0, -1.22f + cosf(a) * 0.02f, 0.10f + sinf(a) * 0.02f), LunoP(0, -1.22f + cosf(a) * 0.12f, 0.10f + sinf(a) * 0.12f), 0.004f, LU_MG, SM_METAL);
    }
    mb.Box(LunoP(0, 0.80f, 0.44f), {0.13f, 0.09f, 0.06f}, LU_GOLD, SM_METAL);   // 土の成分を調べる X 線の分析器（RIFMA）
}

// 着陸段: 4 つの球のタンクを筒でつないだ四角い枠、4 本の脚、真ん中のエンジン、上に荷台
inline void LunoStage(ShipMeshBuilder& mb) {
    const float z = 1.18f, q = 0.86f, r = 0.44f;
    for (int k = 0; k < 4; k++) {
        const float x = k & 1 ? 1.0f : -1.0f, y = k & 2 ? 1.0f : -1.0f;
        std::vector<Vector2> ball;
        for (int i = 0; i <= 18; i++) ball.push_back({-r * cosf(PI * i / 18), std::max(0.001f, r * sinf(PI * i / 18))});
        mb.Lathe(LunoP(x * q, y * q, z), {0, 0, -1}, ball, 36, LU_MG, SM_METAL);
        mb.Lathe(LunoP(x * q, y * q, z), {0, 0, -1}, {{-0.03f, r}, {-0.03f, r + 0.02f}, {0.03f, r + 0.02f}, {0.03f, r}}, 36, LU_GREY, SM_METAL);
        // 脚: 足の皿（直径 約 0.7 m）、主の柱と 2 本の支え
        const Vector3 f = LunoP(x * 1.44f, y * 1.44f, 0.10f);
        mb.Lathe(LunoP(x * 1.44f, y * 1.44f, 0), {0, 0, -1}, {{0.0f, 0.002f}, {0.0f, 0.24f}, {0.05f, 0.34f}, {0.065f, 0.34f}, {0.055f, 0.22f}, {0.10f, 0.06f}, {0.14f, 0.002f}}, 36, LU_MG, SM_METAL);
        mb.Tube(f, LunoP(x * 1.28f, y * 1.28f, 0.72f), 0.036f, 20, LU_TI, SM_METAL);
        mb.Tube(LunoP(x * 1.30f, y * 1.30f, 0.64f), LunoP(x * 1.13f, y * 1.13f, 1.32f), 0.058f, 20, LU_MG, SM_METAL);
        mb.Strut(LunoP(x * 1.36f, y * 1.36f, 0.42f), LunoP(x * 1.06f, y * 0.50f, 0.82f), 0.022f, LU_MG, SM_METAL);
        mb.Strut(LunoP(x * 1.36f, y * 1.36f, 0.42f), LunoP(x * 0.50f, y * 1.06f, 0.82f), 0.022f, LU_MG, SM_METAL);
        mb.Strut(LunoP(x * 0.70f, y * 0.70f, 1.58f), LunoP(x * 0.72f, y * 1.00f, 1.84f), 0.024f, LU_GREY, SM_METAL);
        mb.Strut(LunoP(x * 1.06f, y * 0.98f, 1.52f), LunoP(x * 0.80f, y * 1.30f, 1.84f), 0.024f, LU_GREY, SM_METAL);
    }
    for (int k = 0; k < 4; k++) {   // 球と球をつなぐ筒（機器）
        const float a = PI / 2 * k, c = cosf(a), s = sinf(a);
        auto P = [&](float u, float v, float h) { return LunoP(u * c - v * s, u * s + v * c, h); };
        mb.Tube(P(q, -0.50f, z), P(q, 0.50f, z), 0.27f, 36, k & 1 ? LU_GREY : LU_WHITE, SM_PAINT);
        mb.Tube(P(q, -0.30f, z), P(q, -0.27f, z), 0.285f, 36, LU_DARK, SM_METAL);
        mb.Tube(P(q, 0.27f, z), P(q, 0.30f, z), 0.285f, 36, LU_DARK, SM_METAL);
        for (int i = -1; i <= 1; i += 2) mb.Lathe(P(1.14f, i * 0.24f, 1.20f), {0, 0, -1}, {{-0.14f, 0.002f}, {-0.13f, 0.06f}, {0.13f, 0.06f}, {0.14f, 0.002f}}, 20, LU_GOLD, SM_METAL);   // 気体の小さいタンク
    }
    mb.Lathe(LunoP(0, 0, 0), {0, 0, -1}, {{0.34f, 0.27f}, {0.56f, 0.15f}, {0.68f, 0.07f}, {0.72f, 0.13f}, {1.00f, 0.17f}, {1.34f, 0.17f}, {1.36f, 0.002f}}, 36, LU_DARK, SM_NOZZLE);   // 主エンジン
    for (int k = -1; k <= 1; k += 2) mb.Lathe(LunoP(k * 0.42f, 0, 0), {0, 0, -1}, {{0.56f, 0.085f}, {0.72f, 0.035f}, {0.76f, 0.05f}, {0.95f, 0.05f}, {0.96f, 0.002f}}, 24, LU_DARK, SM_NOZZLE);   // 小さいエンジン 2 基
    // 荷台: 車輪の通る溝 2 本と横の梁
    for (int k = -1; k <= 1; k += 2) {
        const float x = (float)(k * LUNO_TRACK / 2), e = (float)LUNO_EDGE, d = (float)LUNO_DECK;
        mb.Box(LunoP(x, 0, d - 0.012f), {0.135f, e, 0.012f}, LU_GREY, SM_METAL);
        for (int j = -1; j <= 1; j += 2) mb.Box(LunoP(x + j * 0.14f, 0, d + 0.015f), {0.006f, e, 0.045f}, LU_MG, SM_METAL);
    }
    for (int i = 0; i < 5; i++) mb.Box(LunoP(0, -1.20f + 0.60f * i, 1.845f), {0.94f, 0.03f, 0.03f}, LU_MG, SM_METAL);
}
// 斜路: 片側の 1 組（左右の溝）。蝶番（荷台の端の上面）が原点で、+Y へ真っすぐ延びた形
inline void LunoRampMesh(ShipMeshBuilder& mb) {
    const float L = (float)std::hypot(LUNO_RUN, LUNO_DECK);
    for (int k = -1; k <= 1; k += 2) {
        const float x = (float)(k * LUNO_TRACK / 2);
        mb.Box(LunoP(x, L / 2, -0.010f), {0.13f, L / 2, 0.006f}, LU_GREY, SM_METAL);
        for (int j = -1; j <= 1; j += 2) mb.Box(LunoP(x + j * 0.137f, L / 2, 0.014f), {0.006f, L / 2, 0.036f}, LU_MG, SM_METAL);
        for (int i = 0; i < 26; i++) mb.Box(LunoP(x, L * (i + 0.5f) / 26, -0.003f), {0.125f, 0.007f, 0.006f}, LU_MG, SM_METAL);
    }
    for (int i = 0; i < 4; i++) mb.Strut(LunoP(-LUNO_TRACK / 2, L * (0.2f + 0.24f * i), -0.03f), LunoP(LUNO_TRACK / 2, L * (0.2f + 0.24f * i), -0.03f), 0.014f, LU_MG, SM_METAL);
}
inline void BuildLunokhod(ShipMeshBuilder& mb, int part) {   // 0: 車体、1: 車輪、2: ふた、3: 着陸段、4: 斜路
    if (part == 1) LunoWheel(mb);
    else if (part == 2) LunoCover(mb);
    else if (part == 3) LunoStage(mb);
    else if (part == 4) LunoRampMesh(mb);
    else LunoBody(mb);
}
