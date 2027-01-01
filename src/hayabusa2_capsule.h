// はやぶさ2 の再突入カプセル: 形（ship_model.h の GenProbeMesh から使う）と、分離から着地までの時刻。道は hayabusa2_capsule_path.h。
// 直径 40 cm・高さ 20 cm・16 kg（JAXA）。前のシールドは 45° の円すい。中の機器の箱・十字の傘の寸法、色、外れたシールドの落ち方は推定
#pragma once
#include <algorithm>
#include <cmath>
#include "hayabusa2_capsule_path.h"

static const double H2C_T0 = 7643.729166667;             // 分離 2020-12-05 05:30:00 UTC
static const double H2C_FROM = -10, H2C_TO = H2C_LAND + 600;

// 分離から s 秒の北緯（測地）・東経・高さ km（高さ 200 km より下）。間は隣の点から求めた傾きでなめらかに補う
inline void H2cFixed(double s, double o[3]) {
    const int n = sizeof H2C_PATH / sizeof H2C_PATH[0];
    s = std::max(H2C_PATH[0][0], std::min(H2C_PATH[n - 1][0], s));
    int i = 0, e = n - 1;
    while (e - i > 1) { const int m = (i + e) / 2; (H2C_PATH[m][0] <= s ? i : e) = m; }
    const double h = H2C_PATH[i + 1][0] - H2C_PATH[i][0], u = (s - H2C_PATH[i][0]) / h, u2 = u * u, u3 = u2 * u;
    auto slope = [&](int k, int c) {
        auto d = [&](int a) { return (H2C_PATH[a + 1][c] - H2C_PATH[a][c]) / (H2C_PATH[a + 1][0] - H2C_PATH[a][0]); };
        if (k == 0) return 1.5 * d(0) - 0.5 * d(1);
        if (k == n - 1) return d(n - 2);
        const double a = H2C_PATH[k][0] - H2C_PATH[k - 1][0], b = H2C_PATH[k + 1][0] - H2C_PATH[k][0];
        return (d(k - 1) * b + d(k) * a) / (a + b);
    };
    for (int c = 0; c < 3; c++)
        o[c] = (2 * u3 - 3 * u2 + 1) * H2C_PATH[i][c + 1] + (u3 - 2 * u2 + u) * h * slope(i, c + 1) + (3 * u2 - 2 * u3) * H2C_PATH[i + 1][c + 1] + (u3 - u2) * h * slope(i + 1, c + 1);
}
static const float H2C_MID = 0.10f, H2C_LINES = 3.9f, H2C_ARM = 0.62f;   // 前のシールドの先は原点の 0.1 m 下。傘までのひも、十字の帯の幅の半分 m

// part 0: 新しいカプセル、1: 焦げたもの、2: 前のシールド、3: 後ろのシールド、4: 中の機器の箱、5: 箱と開いた傘
inline void BuildH2c(ShipMeshBuilder& mb, int part) {
    const Vector3 up = {0, 0, -1};
    const bool burnt = part >= 1;
    const Color abl = burnt ? Color{52, 44, 38, 255} : Color{186, 130, 66, 255}, aft = burnt ? Color{92, 74, 54, 255} : Color{196, 142, 76, 255};
    const Color metal = {186, 188, 192, 255}, gold = {200, 160, 76, 255}, dark = {44, 44, 48, 255}, white = {232, 230, 224, 255}, orange = {226, 110, 44, 255};
    if (part <= 2) {   // 先の丸い 45° の円すい
        std::vector<Vector2> p;
        for (int k = 0; k <= 10; k++) { const float a = PI / 4 * k / 10; p.push_back({0.2f * (1 - cosf(a)), std::max(0.0005f, 0.2f * sinf(a))}); }
        p.push_back({0.1095f, 0.1925f}), p.push_back({0.115f, 0.199f}), p.push_back({0.122f, 0.200f});
        if (part == 2) p.push_back({0.122f, 0.180f}), p.push_back({0.030f, 0.080f}), p.push_back({0.026f, 0.001f});   // 中は空
        mb.Lathe({0, 0, H2C_MID}, up, p, 64, abl, SM_PLAIN);
    }
    if (part <= 1 || part == 3) {
        mb.Lathe({0, 0, H2C_MID - 0.122f}, up, {{0, 0.200f}, {0.006f, 0.198f}, {0.066f, 0.118f}, {0.076f, 0.104f}, {0.080f, 0.085f}, {0.081f, 0.001f}}, 64, aft, SM_PLAIN);
        if (part == 3) mb.Lathe({0, 0, H2C_MID - 0.122f}, up, {{0.055f, 0.001f}, {0.054f, 0.095f}, {0, 0.185f}}, 48, dark, SM_PLAIN);
        mb.Lathe({0, 0, H2C_MID - 0.121f}, up, {{0, 0.201f}, {0.003f, 0.201f}}, 64, dark, SM_PLAIN);
        for (int k = 0; k < 4; k++) {
            const float a = PI / 4 + PI / 2 * k;
            mb.Lathe({cosf(a) * 0.155f, sinf(a) * 0.155f, H2C_MID - 0.158f}, up, {{0, 0.012f}, {0.006f, 0.012f}, {0.007f, 0.001f}}, 12, metal, SM_METAL);
        }
        return;
    }
    if (part == 2) return;
    // 機器の箱: 試料の容器を囲む円筒。上に電波の発信機と、傘のひもを留める輪
    mb.Lathe({0, 0, 0.07f}, up, {{0, 0.001f}, {0.001f, 0.075f}, {0.030f, 0.110f}, {0.034f, 0.150f}, {0.085f, 0.150f}, {0.090f, 0.140f}, {0.092f, 0.001f}}, 48, metal, SM_METAL);
    mb.Lathe({0, 0, 0.040f}, up, {{0, 0.1515f}, {0.028f, 0.1515f}}, 48, gold, SM_METAL);
    mb.Lathe({0, 0, -0.022f}, up, {{0, 0.062f}, {0.022f, 0.062f}, {0.026f, 0.050f}, {0.027f, 0.001f}}, 32, gold, SM_METAL);
    for (int k = 0; k < 4; k++) {
        const float a = PI / 2 * k;
        mb.Box({cosf(a) * 0.105f, sinf(a) * 0.105f, -0.030f}, {0.020f, 0.020f, 0.010f}, k % 2 ? dark : white, SM_PAINT);
        mb.Lathe({cosf(a + 0.8f) * 0.120f, sinf(a + 0.8f) * 0.120f, -0.022f}, up, {{0, 0.006f}, {0.030f, 0.006f}, {0.031f, 0.001f}}, 10, metal, SM_METAL);
    }
    mb.Strut({0.10f, 0.02f, -0.02f}, {0.16f, 0.05f, -0.26f}, 0.0025f, dark, SM_PLAIN);   // ビーコンのアンテナ
    if (part < 5) return;
    // 十字の傘: 中央の四角と 4 本の腕。1 枚ずつ、ふくらんで外へたわむ
    const float w = H2C_ARM, top = H2C_LINES + 1.25f, line = 0.0035f;
    auto pt = [&](int arm, float s, float t) {   // arm: 向き（-1 は中央）、s: 横 -1〜1、t: 中央の縁から先へ 0〜1
        float x, y, h;
        if (arm < 0) x = s * w, y = t * w, h = top - 0.10f * (s * s + t * t);
        else {
            const float a = 1.45f * t;
            x = s * w * (1 - 0.10f * t), y = w + sinf(a) * 0.72f, h = top - 0.10f * (1 + s * s) - (1 - cosf(a)) * 1.05f - 0.10f * t * (1 - s * s) * 0.5f;
            const float c = cosf(PI / 2 * arm), q = sinf(PI / 2 * arm), x0 = x;
            x = x0 * c - y * q, y = x0 * q + y * c;
        }
        return Vector3{x, y, -h};
    };
    for (int arm = -1; arm < 4; arm++) {
        const int n = 12, m = arm < 0 ? 12 : 14;
        for (int side = 0; side < 2; side++) {   // 表と裏
            std::vector<std::vector<Vector3>> P(m + 1);
            std::vector<std::vector<Color>> C(m + 1);
            for (int i = 0; i <= m; i++)
                for (int k = 0; k <= n; k++) {
                    const int j = side ? n - k : k;
                    Vector3 v = pt(arm, 2.0f * j / n - 1, arm < 0 ? 2.0f * i / m - 1 : (float)i / m);
                    v.z += side * 0.004f;
                    P[i].push_back(v);
                    C[i].push_back(arm < 0 || arm % 2 == 0 ? white : orange);
                }
            mb.Grid(P, false, C, SM_PAINT);
        }
        if (arm < 0) continue;
        for (int k = 0; k <= 4; k++) mb.Strut(pt(arm, k / 2.0f - 1, 1), {0, 0, -0.35f}, line, white, SM_PAINT);
    }
    for (int k = 0; k < 4; k++) mb.Strut({cosf(PI / 2 * k) * 0.06f, sinf(PI / 2 * k) * 0.06f, -0.045f}, {0, 0, -0.35f}, line, white, SM_PAINT);
}
