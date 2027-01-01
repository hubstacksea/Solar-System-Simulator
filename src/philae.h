// 彗星に降りた着陸機フィラエ: 機体の形（ship_model.h の GenProbeMesh から使う）と、切り離しから最終着地までの動き。
// 道は公表値からの計算（philae_path.h、tools/philae_path.py）。寸法は公表値（本体 約 1 × 1 × 0.8 m）と、脚の先の位置
// （重心から 1.48〜1.58 m、0.41 m 下。arXiv:1604.04414 の表 3）。部品の細かい形は目安。原点は重心、-Z が上、+Y が観測装置の並ぶ縁側、単位 m
#pragma once
#include <algorithm>
#include <cmath>
#include "philae_path.h"

static const double PHILAE_T0 = 5428.857638889;      // 切り離し 2014-11-12 08:35:00 UTC（J2000 からの日数）
// 切り離しからの秒: 脚を開く間（08:45〜09:01）、最初の接地 15:34:04、崖に当たる 16:20、2 回目の接地 17:25:26、止まる 17:31:17
static const double PHILAE_LEG0 = 600, PHILAE_LEG1 = 1560, PHILAE_TD1 = 25144.0, PHILAE_HIT = 27900, PHILAE_TD2 = 31826, PHILAE_END = 32177;
static const double PHILAE_FROM = -10, PHILAE_TO = PHILAE_END + 900;   // 旅で見せる間

inline double PhilaeSmooth(double x) { x = x < 0 ? 0 : x > 1 ? 1 : x; return x * x * (3 - 2 * x); }
inline double PhilaeLegs(double s) { return PhilaeSmooth((s - PHILAE_LEG0) / (PHILAE_LEG1 - PHILAE_LEG0)); }
// 核に固定した座標の位置 km（Z が自転軸）
inline void PhilaeFixed(double s, double o[3]) {
    const PhilaePt *a = PHILAE_PATH, *e = a + sizeof PHILAE_PATH / sizeof PHILAE_PATH[0];
    s = std::max(a->s, std::min((e - 1)->s, s));
    const PhilaePt* q = std::upper_bound(a, e, s, [](double x, const PhilaePt& p) { return x < p.s; });
    if (q == e) q = e - 1;
    const PhilaePt& p = q[-1];
    const double h = q->s - p.s, u = h > 0 ? (s - p.s) / h : 1, u2 = u * u, u3 = u2 * u;
    for (int k = 0; k < 3; k++)
        o[k] = (2 * u3 - 3 * u2 + 1) * p.p[k] + (u3 - 2 * u2 + u) * h * p.v[k] * 1e-3 + (3 * u2 - 2 * u3) * q->p[k] + (u3 - u2) * h * q->v[k] * 1e-3;
}
// 彗星の自転: 一定の周期の式へ足す角度 度。核から吹き出すガスで、自転は 12.40 時間から 12.06 時間へ速くなった。表より前は 2014 年初めの
// 速さのまま、表より後は 2016 年末のまま
inline double CometSpinExtra(double t) {
    const int n = sizeof CG_SPIN / sizeof CG_SPIN[0];
    const double x = (t - CG_SPIN_T0) / CG_SPIN_STEP;
    if (x <= 0) return CG_SPIN[0] + x * (CG_SPIN[1] - CG_SPIN[0]);
    if (x >= n - 1) return CG_SPIN[n - 1];
    const int i = std::min((int)x, n - 2);
    auto m = [&](int k) { return k <= 0 ? CG_SPIN[1] - CG_SPIN[0] : k >= n - 1 ? CG_SPIN[n - 1] - CG_SPIN[n - 2] : 0.5 * (CG_SPIN[k + 1] - CG_SPIN[k - 1]); };
    const double u = x - i, u2 = u * u, u3 = u2 * u;
    return (2 * u3 - 3 * u2 + 1) * CG_SPIN[i] + (u3 - 2 * u2 + u) * m(i) + (3 * u2 - 2 * u3) * CG_SPIN[i + 1] + (u3 - u2) * m(i + 1);
}

inline Vector3 PhP(float x, float y, float up) { return {x, y, -up}; }
static const float PH_LO = -0.20f, PH_HI = 0.55f, PH_HINGE_R = 0.30f, PH_HINGE_Z = -0.25f;   // 本体の底と上、脚の付け根

// part 0: 本体、1: 脚 1 本（付け根の軸が原点。+Y へ伸びた、開いた形）
inline void BuildPhilae(ShipMeshBuilder& mb, int part) {
    const Color cell = {20, 24, 44, 255}, back = {44, 44, 48, 255}, alu = {172, 174, 180, 255}, dark = {40, 41, 45, 255}, gold = {190, 150, 70, 255}, white = {222, 222, 218, 255};
    const Vector3 up = {0, 0, -1};
    if (part == 1) {
        const float L = 1.49f - PH_HINGE_R, dz = -0.4078f + 0.035f - PH_HINGE_Z;   // 付け根から足まで
        for (int e = -1; e <= 1; e += 2) mb.Tube(PhP(e * 0.055f, 0, 0), PhP(e * 0.02f, L * 0.93f, dz + 0.07f), 0.013f, 10, alu, SM_METAL);
        for (int k = 1; k < 5; k++) {
            const float u = k / 5.0f, w = 0.055f - 0.035f * u;
            mb.Strut(PhP(-w, L * 0.93f * u, (dz + 0.07f) * u), PhP(w, L * 0.93f * u, (dz + 0.07f) * u), 0.006f, alu, SM_METAL);
        }
        mb.Lathe(PhP(-0.07f, 0, 0), {1, 0, 0}, {{0, 0.022f}, {0.14f, 0.022f}}, 14, dark, SM_METAL);
        const Vector3 j = PhP(0, L * 0.93f, dz + 0.07f);
        mb.Lathe(PhP(0, L * 0.93f, dz + 0.10f), {0, 0, 1}, {{0, 0.012f}, {0.02f, 0.026f}, {0.06f, 0.026f}, {0.075f, 0.012f}}, 16, alu, SM_METAL);
        for (int e = -1; e <= 1; e += 2) {   // 足の裏の皿 2 枚（中に音の測定器）
            const Vector3 f = PhP(e * 0.095f, L, dz);
            mb.Tube(j, {f.x, f.y, f.z - 0.02f}, 0.010f, 8, alu, SM_METAL);
            mb.Lathe({f.x, f.y, f.z - 0.02f}, {0, 0, 1}, {{0, 0.02f}, {0.006f, 0.048f}, {0.04f, 0.052f}, {0.052f, 0.040f}, {0.055f, 0.001f}}, 24, white, SM_PAINT);
        }
        // 氷に食い込むねじ
        mb.Lathe(PhP(0, L * 0.97f, dz + 0.05f), {0, 0, 1}, {{0, 0.012f}, {0.02f, 0.020f}, {0.035f, 0.012f}, {0.05f, 0.016f}, {0.065f, 0.009f}, {0.08f, 0.011f}, {0.105f, 0.001f}}, 14, alu, SM_METAL);
        return;
    }
    // 六角の箱: 5 面とふたが太陽電池。+Y 側は切り欠いて、観測装置の並ぶ縁側（バルコニー）になっている
    const float R = 0.50f, yc = 0.16f;
    std::vector<Vector3> in;   // 上から見た輪郭（x, y）。+Y 側は yc で切る
    const float hx = R * 0.866f;
    const float P[7][2] = {{hx, yc}, {hx, -0.25f}, {0.16f, -0.50f}, {-0.16f, -0.50f}, {-hx, -0.25f}, {-hx, yc}, {hx, yc}};
    for (int i = 0; i < 6; i++) {
        const float ax = P[i][0], ay = P[i][1], bx = P[i + 1][0], by = P[i + 1][1];
        const Vector3 c = PhP((ax + bx) / 2, (ay + by) / 2, (PH_LO + PH_HI) / 2), half = {(bx - ax) / 2, (by - ay) / 2, 0};
        const Vector3 n = Vector3Normalize({-(by - ay), bx - ax, 0});   // 内か外かは下で決める
        const Vector3 o = Vector3DotProduct(n, {c.x, c.y + 0.1f, 0}) >= 0 ? n : Vector3Negate(n);
        mb.OBox(c, half, Vector3Scale(o, 0.008f), {0, 0, (PH_HI - PH_LO) / 2}, i == 5 ? dark : back, SM_PLAIN);
        if (i == 5) continue;
        Vector3 a = Vector3Scale(half, 0.95f), b = {0, 0, -(PH_HI - PH_LO) * 0.47f};
        if (Vector3DotProduct(Vector3CrossProduct(a, b), o) < 0) a = Vector3Negate(a);
        SolarPanel(mb, Vector3Add(c, Vector3Scale(o, 0.014f)), a, b, std::max(3, (int)(Vector3Length(half) * 22)), 9, cell, back);
    }
    // 底の板（縁側まで）と、ふた
    auto plate = [&](float z, float h, bool full, Color c) {
        mb.Box(PhP(0, (yc - 0.25f) / 2, z), {hx, (yc + 0.25f) / 2, h}, c, SM_PLAIN);
        mb.Box(PhP(0, -0.375f, z), {0.29f, 0.125f, h}, c, SM_PLAIN);
        if (full) mb.Box(PhP(0, yc + 0.16f, z), {0.36f, 0.16f, h}, c, SM_PLAIN);
    };
    plate(PH_LO, 0.014f, true, dark);
    plate(PH_HI, 0.008f, false, back);
    SolarPanel(mb, PhP(0, (yc - 0.25f) / 2, PH_HI + 0.014f), {0, (yc + 0.25f) / 2 * 0.95f, 0}, {hx * 0.95f, 0, 0}, 9, 18, cell, back);
    // ふたの上: 送受信のアンテナ 2 つと、四隅の見回しカメラ（CIVA は上の縁）
    for (int e = -1; e <= 1; e += 2) mb.Lathe(PhP(e * 0.25f, -0.36f, PH_HI), up, {{0, 0.045f}, {0.02f, 0.045f}, {0.03f, 0.03f}, {0.05f, 0.002f}}, 20, white, SM_PAINT);
    for (int i = 0; i < 6; i++) {
        const Vector3 c = PhP(P[i][0] * 0.97f, P[i][1] * 0.97f, PH_HI - 0.05f);
        mb.Box(c, {0.022f, 0.022f, 0.030f}, alu, SM_METAL);
        const Vector3 o = Vector3Normalize({P[i][0], P[i][1] + 0.05f, 0});
        mb.Lathe(Vector3Add(c, Vector3Scale(o, 0.022f)), o, {{0, 0.014f}, {0.014f, 0.014f}, {0.015f, 0.001f}}, 12, {12, 12, 14, 255}, SM_GLASS);
    }
    // 縁側: 掘削機 SD2、APXS、MUPUS、ROLIS、銛 2 本、冷たいガスの噴射口、断熱材
    mb.Box(PhP(-0.27f, yc + 0.09f, 0.00f), {0.070f, 0.070f, 0.19f}, gold, SM_METAL);
    mb.Lathe(PhP(-0.27f, yc + 0.23f, -0.18f), up, {{0, 0.045f}, {0.44f, 0.045f}, {0.46f, 0.03f}}, 20, alu, SM_METAL);
    mb.Lathe(PhP(-0.08f, yc + 0.20f, -0.18f), up, {{0, 0.060f}, {0.28f, 0.060f}, {0.30f, 0.045f}}, 24, alu, SM_METAL);
    mb.Box(PhP(0.09f, yc + 0.10f, -0.08f), {0.060f, 0.075f, 0.11f}, white, SM_PAINT);
    mb.Lathe(PhP(0.24f, yc + 0.20f, -0.18f), up, {{0, 0.05f}, {0.34f, 0.05f}, {0.36f, 0.02f}}, 20, dark, SM_METAL);
    mb.Box(PhP(0.27f, yc + 0.07f, 0.02f), {0.055f, 0.045f, 0.15f}, gold, SM_METAL);
    mb.Box(PhP(0.09f, yc + 0.27f, -0.15f), {0.050f, 0.040f, 0.030f}, dark, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {
        mb.Lathe(PhP(e * 0.13f, yc + 0.06f, PH_LO - 0.16f), up, {{0, 0.010f}, {0.01f, 0.026f}, {0.15f, 0.026f}}, 16, alu, SM_METAL);   // 銛
        mb.Tube(PhP(e * 0.34f, yc + 0.28f, PH_LO), PhP(e * 0.52f, yc + 0.62f, PH_LO - 0.03f), 0.006f, 8, alu, SM_METAL);               // CONSERT のアンテナ
        mb.Tube(PhP(e * 0.52f, yc + 0.62f, PH_LO - 0.03f), PhP(e * 0.52f, yc + 0.62f, PH_LO - 0.16f), 0.005f, 8, alu, SM_METAL);
    }
    mb.Lathe(PhP(0, 0, PH_HI + 0.012f), up, {{0, 0.035f}, {0.012f, 0.05f}, {0.035f, 0.055f}, {0.036f, 0.03f}}, 20, alu, SM_METAL);   // 押さえつけるガスの噴射口
    // 磁力計の棒（ROMAP。背中側の下から斜めに伸びる）
    mb.Tube(PhP(0.30f, -0.40f, PH_LO + 0.03f), PhP(0.62f, -0.72f, PH_LO + 0.10f), 0.009f, 8, alu, SM_METAL);
    mb.Lathe(PhP(0.62f, -0.72f, PH_LO + 0.05f), up, {{0, 0.03f}, {0.10f, 0.03f}, {0.12f, 0.012f}}, 16, white, SM_PAINT);
    // 脚の付け根: 伸び縮みして衝撃を受ける筒と、回る台
    mb.Lathe(PhP(0, 0, PH_LO), {0, 0, 1}, {{0, 0.10f}, {0.02f, 0.10f}, {0.022f, 0.05f}, {0.06f, 0.05f}}, 24, alu, SM_METAL);
    mb.Lathe(PhP(0, 0, PH_HINGE_Z + 0.02f), {0, 0, 1}, {{0, 0.07f}, {0.01f, 0.09f}, {0.04f, 0.09f}, {0.05f, 0.03f}}, 24, dark, SM_METAL);
    for (int i = 0; i < 3; i++) {
        const float a = PI / 2 + 2 * PI * i / 3;
        mb.Tube(PhP(0, 0, PH_HINGE_Z), PhP(cosf(a) * PH_HINGE_R, sinf(a) * PH_HINGE_R, PH_HINGE_Z), 0.020f, 12, alu, SM_METAL);
    }
}
