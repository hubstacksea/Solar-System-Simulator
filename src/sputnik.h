// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
#pragma once
// スプートニク 1 号と、打ち上げたロケット（8K71PS）。vostok_rocket.h の補助ロケットとエンジンを使う（同じ R-7 の系統）。
// 公表されている大きさ: 全高 29.17 m、球の直径 58 cm、アンテナ 2.4 m と 2.9 m が 2 本ずつ（軸から 35° 後ろへ開く）。段の細部、
// 先の覆いの形、色は目安。座標: 原点は球の中心（噴射口の下端から 27.5 m）、-Z が前
const float SPUT_Z0 = 27.5f, SPUT_TOP = 29.17f, SPUT_CORE = 26.0f, SPUT_COLLAR = 26.95f;
const double SPUT_SEP = 314.5;   // 分離（打ち上げからの秒）
inline float SpZ(float h) { return SPUT_Z0 - h; }

inline void SputCore(ShipMeshBuilder& mb) {
    const float P[][2] = {{1.3f, 1.03f}, {15.2f, 1.03f}, {19.4f, 1.475f}, {20.4f, 1.475f}, {SPUT_CORE, 1.30f}, {26.25f, 1.20f}, {SPUT_COLLAR, 0.52f}};
    std::vector<Vector2> p;
    for (const auto& q : P) p.push_back({SpZ(q[0]), q[1]});
    mb.Revolve(0, 0, p, 64, VOS_GREY, SM_PAINT);
    auto rad = [&](float h) { for (int k = 0; k < 6; k++) if (h <= P[k + 1][0]) return P[k][1] + (P[k + 1][1] - P[k][1]) * (h - P[k][0]) / (P[k + 1][0] - P[k][0]); return 0.52f; };
    for (float h : {1.4f, 3.0f, 9.0f, 15.2f, 19.4f, 20.4f, 23.0f, 25.9f}) IndRing(mb, 0, 0, SpZ(h), 0.05f, rad(h), VOS_LITE);
    for (int k = 0; k < 36; k++) { const float a = 2 * PI * k / 36; mb.Strut({cosf(a) * 1.335f, sinf(a) * 1.335f, SpZ(25.0f)}, {cosf(a) * 1.31f, sinf(a) * 1.31f, SpZ(25.9f)}, 0.02f, VOS_LITE, SM_PAINT); }
    for (float a : {0.35f, 3.4916f}) mb.Tube({cosf(a) * 1.50f, sinf(a) * 1.50f, SpZ(20.4f)}, {cosf(a) * 1.33f, sinf(a) * 1.33f, SpZ(25.9f)}, 0.06f, 8, VOS_LITE, SM_PAINT);
    mb.Disc({0, 0, SpZ(1.32f)}, {0, 0, 1}, 1.02f, 40, VOS_DARK, SM_PAINT);
    mb.Lathe({0, 0, SpZ(SPUT_COLLAR)}, {0, 0, -1}, {{0, 0.52f}, {0.05f, 0.52f}, {0.05f, 0.40f}, {0.02f, 0.001f}}, 48, VOS_STEEL, SM_METAL);
    for (int k = 0; k < 4; k++) { const float a = PI / 4 + PI / 2 * k; mb.Tube({cosf(a) * 0.36f, sinf(a) * 0.36f, SpZ(SPUT_COLLAR)}, {cosf(a) * 0.20f, sinf(a) * 0.20f, 0.24f}, 0.012f, 8, VOS_STEEL, SM_METAL); }
    VosEngine(mb, 0, 0, 0, 4);
}
inline void SputNose(ShipMeshBuilder& mb) {   // 球とアンテナを覆う円すい
    mb.Lathe({0, 0, SpZ(SPUT_COLLAR)}, {0, 0, -1}, {{0, 0.535f}, {0.30f, 0.50f}, {1.95f, 0.13f}, {2.12f, 0.085f}, {2.20f, 0.035f}, {2.22f, 0.001f}}, 56, VOS_LITE, SM_PAINT);
    mb.Lathe({0, 0, SpZ(SPUT_COLLAR)}, {0, 0, -1}, {{0.02f, 0.545f}, {0.08f, 0.540f}}, 56, VOS_STEEL, SM_METAL);
}
inline void SputBall(ShipMeshBuilder& mb) {
    const float R = 0.29f;
    const Color shine = {214, 217, 222, 255}, ring = {172, 174, 178, 255}, rod = {198, 200, 204, 255};
    std::vector<Vector2> p;
    for (int k = 0; k <= 48; k++) { const float a = PI * k / 48; p.push_back({-R * cosf(a), std::max(0.0005f, R * sinf(a))}); }
    mb.Lathe({0, 0, 0}, {0, 0, -1}, p, 96, shine, SM_METAL);
    mb.Lathe({0, 0, 0}, {0, 0, -1}, {{-0.012f, R}, {-0.011f, R + 0.011f}, {0.011f, R + 0.011f}, {0.012f, R}}, 96, ring, SM_METAL);   // 2 つの半球の継ぎ目
    for (int k = 0; k < 36; k++) {
        const float a = 2 * PI * (k + 0.5f) / 36;
        mb.Lathe({cosf(a) * (R + 0.004f), sinf(a) * (R + 0.004f), 0.012f}, {0, 0, 1}, {{0, 0.0055f}, {0.005f, 0.0055f}, {0.006f, 0.001f}}, 8, VOS_STEEL, SM_METAL);
    }
    mb.Lathe({0, 0, 0}, {0, 0, -1}, {{R * 0.90f, R * 0.436f}, {R * 0.90f + 0.004f, R * 0.436f}, {R * 0.935f, R * 0.37f}}, 64, ring, SM_METAL);   // 前の半球のふた
    for (int k = 0; k < 4; k++) {   // アンテナの付け根と棒
        const float f = PI / 4 + PI / 2 * k, L = k % 2 ? 2.9f : 2.4f, e = 0.62f;
        const Vector3 n = {cosf(f) * cosf(e), sinf(f) * cosf(e), -sinf(e)}, d = {cosf(f) * sinf(35 * DEG2RAD), sinf(f) * sinf(35 * DEG2RAD), cosf(35 * DEG2RAD)};
        const Vector3 at = Vector3Scale(n, R - 0.006f), j = Vector3Scale(n, R + 0.040f);
        mb.Lathe(at, n, {{0, 0.040f}, {0.010f, 0.040f}, {0.016f, 0.026f}, {0.044f, 0.022f}, {0.052f, 0.012f}, {0.053f, 0.001f}}, 24, ring, SM_METAL);
        mb.Lathe(j, d, {{-0.02f, 0.012f}, {0.16f, 0.011f}, {0.17f, 0.0065f}, {L * 0.5f, 0.0055f}, {L * 0.5f + 0.01f, 0.0045f}, {L, 0.0035f}, {L + 0.002f, 0.0005f}}, 12, rod, SM_METAL);
    }
}
inline void SputnikParts(ShipMeshBuilder& mb, int part) {   // 0: 打ち上げの形、1: 補助ロケットを離した後、2: 衛星、3: 残った機体、4: 先の覆い、5: 補助ロケット
    g_vosZ0 = SPUT_Z0;
    if (part <= 1 || part == 3) SputCore(mb);
    if (part <= 1 || part == 4) SputNose(mb);
    if (part == 0) for (int k = 0; k < 4; k++) VosBooster(mb, PI / 2 * k);
    if (part == 5) VosBooster(mb, 0);
    if (part == 2) SputBall(mb);
    g_vosZ0 = VOS_Z0;
}
