// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
#pragma once
// ベネラ 9 号の母船・突入の球・着陸機と、着地点の岩場。ship_model.h から取り込む
// 公表されている大きさ: 突入の球 直径 2.4 m、着陸機 高さ 2 m、円板形のブレーキ 直径 2.1 m、耐圧容器 直径 約 80 cm と断熱材 12 cm、カメラの高さ 0.9 m、
// 母船の高さ 2.8 m、タンク 直径 1.1 m × 1 m、太陽電池 1.25 × 2.1 m を 2 枚で端から端まで 6.7 m、機器室の底 直径 2.35 m。細部と色は写真に合わせた目安
// 座標: 着陸機は、原点が着地の輪の底、-Z が上。球の中心は z = -1。母船は長い軸が Y で、+Y の端に球（中心は原点から 2.0 m）。-Z が太陽の側
const Color VEN_WHITE = {206, 204, 194, 255}, VEN_GREY = {150, 152, 150, 255}, VEN_STEEL = {168, 166, 160, 255}, VEN_DARK = {70, 72, 74, 255};
inline std::vector<Vector2> VenArc(float r, float a0, float a1, int n) {   // 球の弧（軸からの角度 a0〜a1）: (軸の向きの距離, 半径)
    std::vector<Vector2> p;
    for (int i = 0; i <= n; i++) { const float a = a0 + (a1 - a0) * i / n; p.push_back({cosf(a) * r, std::max(0.0005f, sinf(a) * r)}); }
    return p;
}
// なめらかな回転体（軸は dir、Lathe と違い段の角を出さない）
inline void VenSkin(ShipMeshBuilder& mb, Vector3 o, Vector3 dir, const std::vector<Vector2>& prof, int segs, Color c, ShipMat m, float mottle = 0) {
    dir = Vector3Normalize(dir);
    const Vector3 t = fabsf(dir.y) < 0.9f ? Vector3{0, 1, 0} : Vector3{1, 0, 0}, u = Vector3Normalize(Vector3CrossProduct(dir, t)), v = Vector3CrossProduct(dir, u);
    std::vector<std::vector<Vector3>> P;
    std::vector<std::vector<Color>> C;
    for (size_t i = 0; i < prof.size(); i++) {
        P.push_back({}); C.push_back({});
        for (int k = 0; k <= segs; k++) {
            const float a = 2 * PI * k / segs, g = 1 - mottle * (0.5f + 0.5f * sinf(a * 5 + i * 0.9f) * sinf(i * 0.7f + a * 2));
            P[i].push_back(Vector3Add(Vector3Add(o, Vector3Scale(dir, prof[i].x)), Vector3Add(Vector3Scale(u, cosf(a) * prof[i].y), Vector3Scale(v, -sinf(a) * prof[i].y))));
            C[i].push_back({(unsigned char)(c.r * g), (unsigned char)(c.g * g), (unsigned char)(c.b * g), 255});
        }
    }
    mb.Grid(P, false, C, m);
}
// 突入の球の殻。half: 0 全体、1 上半分だけ、2 下半分だけ
inline void VenShell(ShipMeshBuilder& mb, Vector3 o, Vector3 up, int half, bool burnt) {
    const Color c = burnt ? Color{72, 60, 50, 255} : Color{188, 184, 170, 255}, rim = burnt ? Color{46, 40, 36, 255} : VEN_GREY, in = {120, 112, 92, 255};
    const float a0 = half == 2 ? PI / 2 : 0, a1 = half == 1 ? PI / 2 : PI;
    VenSkin(mb, o, up, VenArc(1.20f, a0, a1, half ? 20 : 40), 72, c, SM_PLAIN, burnt ? 0.30f : 0.05f);
    if (half) VenSkin(mb, o, up, VenArc(1.13f, a1, a0, 20), 60, in, SM_PLAIN);
    if (half) mb.Lathe(o, up, {{0, 1.20f}, {0, 1.13f}}, 72, rim, SM_PLAIN);
    if (half != 2) {   // パラシュートの蓋と、上の口
        mb.Lathe(o, up, {{1.10f, 0.49f}, {1.125f, 0.48f}, {1.165f, 0.36f}, {1.19f, 0.30f}}, 48, rim, SM_PLAIN);
        if (!half) mb.Lathe(o, up, {{1.17f, 0.30f}, {1.235f, 0.28f}, {1.245f, 0.0005f}}, 40, burnt ? Color{88, 74, 60, 255} : VEN_WHITE, SM_PLAIN);
    }
    if (!half) mb.Lathe(o, up, {{-0.035f, 1.199f}, {-0.030f, 1.222f}, {0.030f, 1.222f}, {0.035f, 1.199f}}, 96, rim, SM_PLAIN);   // 上下の継ぎ目の帯
}
// パラシュート: VosChute と同じ形を、上の -Z へ。off: 横へのずれ
inline void VenTorus(ShipMeshBuilder& mb, float z, float R, float r, Color c, ShipMat m) {
    std::vector<Vector2> p;
    for (int i = 0; i <= 16; i++) { const float a = 2 * PI * i / 16; p.push_back({z + sinf(a) * r, R + cosf(a) * r}); }
    VenSkin(mb, {0, 0, 0}, {0, 0, 1}, p, 72, c, m);
}
inline void VenLander(ShipMeshBuilder& mb, bool landed) {
    const Vector3 hull = {0, 0, -0.80f};
    // 着地の輪（つぶれて衝撃を吸う金属の管）と、支えの棒
    VenTorus(mb, -0.10f, 0.62f, 0.10f, VEN_STEEL, SM_METAL);
    for (int k = 0; k < 24; k++) { const float a = 2 * PI * k / 24; mb.Tube({cosf(a) * 0.52f, sinf(a) * 0.52f, -0.10f}, {cosf(a) * 0.515f, sinf(a) * 0.515f, -0.185f}, 0.012f, 6, VEN_GREY, SM_METAL); }
    for (int k = 0; k < 12; k++) {
        const float a = 2 * PI * k / 12, b = a + (k % 2 ? 0.26f : -0.26f);
        mb.Tube({cosf(a) * 0.60f, sinf(a) * 0.60f, -0.19f}, {cosf(b) * 0.40f, sinf(b) * 0.40f, -0.47f}, 0.022f, 10, VEN_WHITE, SM_METAL);
        mb.Tube({cosf(a) * 0.605f, sinf(a) * 0.605f, -0.18f}, {cosf(a) * 0.605f - (cosf(a) - cosf(b)) * 0.3f, sinf(a) * 0.605f, -0.25f}, 0.033f, 10, VEN_GREY, SM_METAL);
    }
    mb.Lathe({0, 0, 0}, {0, 0, -1}, {{0.44f, 0.34f}, {0.44f, 0.45f}, {0.50f, 0.47f}, {0.50f, 0.40f}}, 64, VEN_GREY, SM_METAL);
    // 断熱材で包んだ球（外径 約 1.04 m）、継ぎ目の帯とボルト
    VenSkin(mb, hull, {0, 0, -1}, VenArc(0.52f, 0, PI, 30), 64, VEN_WHITE, SM_PLAIN, 0.05f);
    mb.Lathe(hull, {0, 0, -1}, {{-0.045f, 0.516f}, {-0.040f, 0.555f}, {0.040f, 0.555f}, {0.045f, 0.516f}}, 72, VEN_STEEL, SM_METAL);
    for (int k = 0; k < 36; k++) { const float a = 2 * PI * k / 36; mb.Tube({cosf(a) * 0.538f, sinf(a) * 0.538f, -0.745f}, {cosf(a) * 0.538f, sinf(a) * 0.538f, -0.855f}, 0.012f, 6, VEN_GREY, SM_METAL); }
    // 円板形のブレーキ: 直径 2.1 m。縁を折り、放射状の骨
    mb.Lathe({0, 0, 0}, {0, 0, -1}, {{1.30f, 0.30f}, {1.325f, 0.42f}, {1.345f, 1.03f}, {1.375f, 1.05f}, {1.385f, 1.045f}, {1.360f, 1.02f}, {1.345f, 0.42f}}, 96, VEN_STEEL, SM_METAL);
    for (int k = 0; k < 18; k++) {
        const float a = 2 * PI * k / 18, c = cosf(a), s = sinf(a);
        mb.Strut({c * 0.44f, s * 0.44f, -1.305f}, {c * 1.01f, s * 1.01f, -1.330f}, 0.014f, VEN_GREY, SM_METAL);
        if (k % 3 == 0) mb.Tube({c * 0.88f, s * 0.88f, -1.325f}, {c * 0.45f, s * 0.45f, -1.06f}, 0.016f, 8, VEN_GREY, SM_METAL);
    }
    mb.Lathe({0, 0, 0}, {0, 0, -1}, {{1.18f, 0.34f}, {1.31f, 0.36f}}, 48, VEN_GREY, SM_METAL);
    // 上の筒（パラシュートと、着地の後のデータを送る らせんアンテナ）
    const float ra = 0.40f, z0 = 1.34f, z1 = 1.98f;
    mb.Lathe({0, 0, 0}, {0, 0, -1}, {{z0, ra + 0.03f}, {z0 + 0.04f, ra + 0.03f}, {z0 + 0.04f, ra}, {z1 - 0.03f, ra}, {z1 - 0.03f, ra + 0.02f}, {z1, ra + 0.02f}, {z1, ra - 0.03f}}, 64, VEN_WHITE, SM_PLAIN);
    if (landed) mb.Lathe({0, 0, 0}, {0, 0, -1}, {{z1, ra - 0.03f}, {z0 + 0.10f, ra - 0.03f}, {z0 + 0.10f, 0.0005f}}, 48, {112, 108, 98, 255}, SM_PLAIN);
    else mb.Disc({0, 0, -z1}, {0, 0, -1}, ra - 0.02f, 48, {196, 176, 140, 255}, SM_PLAIN);
    for (int h = 0; h < 4; h++) for (int i = 0; i < 26; i++) {
        const float t0 = i / 26.0f, t1 = (i + 1) / 26.0f, a = 2 * PI * (h / 4.0f + t0 * 0.75f), b = 2 * PI * (h / 4.0f + t1 * 0.75f), r = ra + 0.012f;
        mb.Strut({cosf(a) * r, sinf(a) * r, -(z0 + 0.06f + 0.52f * t0)}, {cosf(b) * r, sinf(b) * r, -(z0 + 0.06f + 0.52f * t1)}, 0.013f, {176, 124, 70, 255}, SM_METAL);
    }
    // カメラ 2 台（両側、着地の輪の底から 0.9 m）: 斜めに突き出た筒と石英の窓。+X の側だけ覆いが外れた（9 号は片方の覆いが外れなかった）
    for (int e = -1; e <= 1; e += 2) {
        const Vector3 d = Vector3Normalize({0.86f * e, 0, -0.18f}), o = {0.44f * e, 0, -0.84f}, p = Vector3Add(o, Vector3Scale(d, 0.27f));
        mb.Lathe(o, d, {{0, 0.15f}, {0.10f, 0.15f}, {0.12f, 0.115f}, {0.27f, 0.115f}}, 36, VEN_STEEL, SM_METAL);
        if (landed && e > 0) {
            mb.Lathe(p, d, {{0, 0.075f}, {0.10f, 0.075f}}, 28, {30, 32, 36, 255}, SM_GLASS);
            mb.Lathe(p, d, {{0.10f, 0.090f}, {0.135f, 0.090f}, {0.14f, 0.0005f}}, 28, VEN_STEEL, SM_METAL);
        } else mb.Lathe(p, d, {{0, 0.125f}, {0.15f, 0.125f}, {0.19f, 0.085f}, {0.195f, 0.0005f}}, 32, VEN_WHITE, SM_PLAIN);
    }
    // 冷やすガスの管 2 本（+Y）と、観測装置の容器（-Y、円板の下）
    for (int e = -1; e <= 1; e += 2) {
        const float x = 0.11f * e;
        mb.Tube({x, 0.42f, -0.92f}, {x, 0.62f, -1.02f}, 0.050f, 16, VEN_WHITE, SM_PLAIN);
        mb.Tube({x, 0.62f, -1.02f}, {x, 0.70f, -1.30f}, 0.050f, 16, VEN_WHITE, SM_PLAIN);
        mb.Tube({x, 0.70f, -1.34f}, {x, 0.72f, -1.56f}, 0.050f, 16, VEN_WHITE, SM_PLAIN);
        mb.Lathe({x, 0.72f, -1.56f}, {0, 0, -1}, {{0, 0.068f}, {0.04f, 0.068f}, {0.04f, 0.0005f}}, 20, VEN_GREY, SM_METAL);
    }
    mb.OBox({0, -0.68f, -1.12f}, {0.23f, 0, 0}, {0, 0.13f, 0}, {0, 0, 0.17f}, VEN_WHITE, SM_PLAIN);
    for (int e = -1; e <= 1; e += 2) mb.Tube({0.17f * e, -0.60f, -1.0f}, {0.14f * e, -0.42f, -0.92f}, 0.02f, 8, VEN_GREY, SM_METAL);
    for (int k = 0; k < 3; k++) mb.Lathe({-0.14f + 0.14f * k, -0.80f, -1.14f}, {0, -1, 0}, {{0, 0.045f}, {0.06f, 0.045f}, {0.06f, 0.030f}, {0.02f, 0.030f}, {0.02f, 0.0005f}}, 20, VEN_DARK, SM_METAL);
    mb.Lathe({0.42f, -0.62f, -1.17f}, {0, 0, -1}, {{-0.16f, 0.0005f}, {-0.16f, 0.085f}, {0.12f, 0.085f}}, 28, VEN_GREY, SM_METAL);
    // 岩の密度計（長さ 36 cm・太さ 4 cm の「ローラー」）: 着地すると腕が倒れて地面に付く
    {
        const Vector3 h = {-0.42f, 0.42f, -0.42f}, tip = landed ? Vector3{-0.86f, 0.86f, -0.03f} : Vector3{-0.50f, 0.50f, -0.86f};
        mb.Tube(h, tip, 0.016f, 8, VEN_STEEL, SM_METAL);
        mb.Tube(Vector3Add(tip, {-0.127f, -0.127f, 0}), Vector3Add(tip, {0.127f, 0.127f, 0}), 0.030f, 16, {196, 120, 60, 255}, SM_PLAIN);
    }
    // 照明 4 個（着地の輪のまわり）と、円板の上の風速計 2 つ
    for (int k = 0; k < 4; k++) {
        const float a = PI / 4 + PI / 2 * k + 0.18f, c = cosf(a), s = sinf(a);
        mb.Lathe({c * 0.68f, s * 0.68f, -0.27f}, Vector3Normalize({c, s, 0.55f}), {{-0.05f, 0.0005f}, {-0.05f, 0.04f}, {0.05f, 0.062f}, {0.05f, 0.050f}, {0.02f, 0.0005f}}, 22, VEN_STEEL, SM_METAL);
        mb.Tube({c * 0.63f, s * 0.63f, -0.18f}, {c * 0.67f, s * 0.67f, -0.27f}, 0.012f, 6, VEN_GREY, SM_METAL);
    }
    for (int e = -1; e <= 1; e += 2) {
        const Vector3 b = {0.62f * e, 0.55f * e, -1.36f};
        mb.Tube(b, Vector3Add(b, {0, 0, -0.17f}), 0.014f, 8, VEN_GREY, SM_METAL);
        for (int k = 0; k < 4; k++) {
            const float a = PI / 2 * k + 0.4f * e; const Vector3 q = Vector3Add(b, {cosf(a) * 0.085f, sinf(a) * 0.085f, -0.17f});
            mb.Tube(Vector3Add(b, {0, 0, -0.17f}), q, 0.005f, 6, VEN_GREY, SM_METAL);
            VenSkin(mb, q, {-sinf(a), cosf(a), 0}, VenArc(0.030f, PI / 2, PI, 6), 14, VEN_DARK, SM_PLAIN);
        }
    }
}
// 母船。球は積んでいる間だけ
inline void VenBus(ShipMeshBuilder& mb, bool sphere) {
    const Vector3 Y = {0, 1, 0};
    const Color foil = {176, 172, 156, 255}, blue = {38, 48, 92, 255};
    // 下: 機器室（輪の形）とエンジン KTDU-425A。中: タンクの筒 直径 1.1 m
    VenSkin(mb, {0, 0, 0}, Y, {{-1.62f, 0.62f}, {-1.66f, 0.86f}, {-1.60f, 1.08f}, {-1.46f, 1.175f}, {-1.22f, 1.175f}, {-1.08f, 1.06f}, {-1.02f, 0.80f}, {-1.00f, 0.56f}}, 72, foil, SM_METAL, 0.06f);
    for (float y : {-1.46f, -1.22f}) mb.Lathe({0, y, 0}, Y, {{-0.02f, 1.17f}, {-0.015f, 1.20f}, {0.015f, 1.20f}, {0.02f, 1.17f}}, 72, VEN_STEEL, SM_METAL);
    mb.Lathe({0, -1.62f, 0}, Y, {{0, 0.62f}, {0.12f, 0.50f}, {0.12f, 0.0005f}}, 48, VEN_DARK, SM_METAL);
    OpenLathe(mb, {0, -1.52f, 0}, {0, -1, 0}, {{0, 0.10f}, {0.10f, 0.13f}, {0.34f, 0.27f}, {0.46f, 0.31f}}, 40, {120, 104, 90, 255}, SM_NOZZLE);
    mb.Lathe({0, 0, 0}, Y, {{-1.02f, 0.55f}, {0.05f, 0.55f}, {0.05f, 0.50f}}, 64, foil, SM_METAL);
    for (int k = 0; k < 16; k++) { const float a = 2 * PI * k / 16; mb.Strut({cosf(a) * 0.56f, -0.98f, sinf(a) * 0.56f}, {cosf(a) * 0.56f, 0.03f, sinf(a) * 0.56f}, 0.012f, VEN_GREY, SM_METAL); }
    // 上: 球を支える受け皿と 4 本の帯
    mb.Lathe({0, 0, 0}, Y, {{0.05f, 0.56f}, {0.20f, 0.78f}, {0.92f, 0.60f}, {0.92f, 0.56f}, {0.20f, 0.72f}}, 64, VEN_GREY, SM_METAL);
    // 太陽電池 2 枚（1.25 × 2.1 m。端から端まで 6.7 m）と、裏のアンテナ、端の姿勢制御の噴射口
    for (int e = -1; e <= 1; e += 2) {
        const float x0 = 1.25f * e, x1 = 3.35f * e, xm = (x0 + x1) / 2;
        mb.OBox({xm, -0.45f, 0}, {1.05f, 0, 0}, {0, 0.625f, 0}, {0, 0, 0.018f}, {188, 186, 178, 255}, SM_PLAIN);
        for (int i = 0; i < 7; i++) for (int j = 0; j < 4; j++) mb.OBox({x0 + e * (0.15f + 0.30f * i), -0.45f - 0.465f + 0.31f * j, -0.020f}, {0.138f, 0, 0}, {0, 0.145f, 0}, {0, 0, 0.004f}, blue, SM_GLASS);
        for (float y : {-0.85f, -0.05f}) mb.Tube({0.53f * e, y * 0.9f, 0}, {x0, y, 0}, 0.030f, 12, VEN_GREY, SM_METAL);
        mb.OBox({x1 + 0.05f * e, -0.45f, 0}, {0.045f, 0, 0}, {0, 0.16f, 0}, {0, 0, 0.05f}, VEN_GREY, SM_METAL);
        mb.Tube({xm, -0.45f, 0.02f}, {xm, -0.45f, 0.95f}, 0.018f, 8, VEN_GREY, SM_METAL);   // 着陸機と話す らせんアンテナ
        for (int i = 0; i < 60; i++) { const float a = 2 * PI * i / 12, b = 2 * PI * (i + 1) / 12; mb.Strut({xm + cosf(a) * 0.14f, -0.45f + sinf(a) * 0.14f, 0.12f + 0.0135f * i}, {xm + cosf(b) * 0.14f, -0.45f + sinf(b) * 0.14f, 0.12f + 0.0135f * (i + 1)}, 0.008f, {176, 124, 70, 255}, SM_METAL); }
    }
    // 高利得アンテナ（横の皿）、放熱の板、球形の窒素のタンク、星と太陽のセンサー
    {
        const Vector3 c = {0, -0.30f, 1.02f}, d = {0, 0, 1};
        mb.Dish(c, d, 0.80f, 0.26f, VEN_WHITE, SM_PLAIN);
        for (int k = 0; k < 3; k++) { const float a = 2 * PI * k / 3; mb.Strut({cosf(a) * 0.62f, -0.30f + sinf(a) * 0.62f, 0.94f}, {0, -0.30f, 1.36f}, 0.012f, VEN_GREY, SM_METAL); }
        mb.Lathe({0, -0.30f, 1.34f}, d, {{0, 0.06f}, {0.08f, 0.09f}, {0.10f, 0.0005f}}, 20, VEN_GREY, SM_METAL);
        mb.Tube({0, -0.30f, 0.50f}, {0, -0.30f, 0.80f}, 0.10f, 20, VEN_GREY, SM_METAL);
    }
    for (int e = -1; e <= 1; e += 2) mb.OBox({0.42f * e, -0.48f, -0.58f}, {0.20f, 0, 0}, {0, 0.42f, 0}, {0, 0, 0.03f}, {226, 226, 220, 255}, SM_PLAIN);
    for (int k = 0; k < 6; k++) { const float a = 2 * PI * (k + 0.5f) / 6; VenSkin(mb, {cosf(a) * 0.72f, -0.86f, sinf(a) * 0.72f}, Y, VenArc(0.145f, 0, PI, 14), 24, k % 2 ? VEN_WHITE : Color{190, 176, 140, 255}, SM_METAL); }
    for (int k = 0; k < 5; k++) { const float a = -PI / 2 + (k - 2) * 0.42f; mb.Lathe({cosf(a) * 1.06f, -1.34f, sinf(a) * 1.06f}, {cosf(a), 0, sinf(a)}, {{0, 0.085f}, {0.24f, 0.085f}, {0.24f, 0.055f}, {0.10f, 0.055f}, {0.10f, 0.0005f}}, 24, {92, 128, 156, 255}, SM_PLAIN); }
    if (!sphere) return;
    VenShell(mb, {0, 2.0f, 0}, Y, 0, false);
    for (int k = 0; k < 4; k++) {   // 球を押さえる帯（切り離しの時に外れる）
        const float a = PI / 4 + PI / 2 * k;
        for (int i = 0; i < 16; i++) {
            const float b0 = 0.42f + (PI - 1.05f) * i / 16, b1 = 0.42f + (PI - 1.05f) * (i + 1) / 16, r = 1.215f;
            const Vector3 p = {-sinf(a) * 0.05f, 0, cosf(a) * 0.05f}, u0 = {cosf(a) * sinf(b0) * r, 2.0f + cosf(b0) * r, sinf(a) * sinf(b0) * r}, u1 = {cosf(a) * sinf(b1) * r, 2.0f + cosf(b1) * r, sinf(a) * sinf(b1) * r};
            Face4(mb, Vector3Subtract(u0, p), Vector3Add(u0, p), Vector3Add(u1, p), Vector3Subtract(u1, p), Vector3Subtract(u0, {0, 2.0f, 0}), VEN_STEEL, SM_METAL);
        }
    }
}
// ---- 着地点の岩場。原点: 斜面の丘の底の高さで、着陸機の真下。上は -Z、+X が斜面の下る向き。高さの式は VenHill（着陸機の置く高さと同じ）
// 写真（ベネラ 9 号のパノラマ）と記録に合わせて、角ばった平たい岩（幅 50〜70 cm、厚さ 15〜20 cm）が斜面を埋める。並びは推定
const float VEN_HILL = 8.4f, VEN_HILL_W = 20.0f;   // 丘の高さと広がり m（いちばん急な所で 約 20°）
inline float VenHill(float x, float y) { const float u = x + VEN_HILL_W * 0.7071f; const float k = 1 + 0.30f * sinf(x * 0.13f) * sinf(y * 0.17f) - 0.25f * sinf(y * 0.11f) * sinf(y * 0.11f) * cosf(x * 0.09f);   // 丸いままにしない（着陸点の高さと傾きは変わらない）
    return VEN_HILL * k * expf(-(u * u + y * y) / (VEN_HILL_W * VEN_HILL_W)); }
struct VenRnd { unsigned s; float operator()() { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.0f; } float operator()(float a, float b) { return a + (b - a) * (*this)(); } };
inline float VenBump(float x, float y) { return 0.035f * sinf(x * 1.9f + 0.6f * sinf(y * 1.3f)) * sinf(y * 2.3f + 1.0f) + 0.06f * sinf(x * 0.63f + 2.0f) * sinf(y * 0.71f + 0.4f); }
inline float VenGround(float x, float y) { const float r = sqrtf(x * x + y * y); return VenHill(x, y) + VenBump(x, y) * std::min(1.0f, r / 3) * std::max(0.0f, 1 - r / 46) ; }
inline Color VenTone(float k) { return {(unsigned char)std::min(255.0f, 78 * k), (unsigned char)std::min(255.0f, 73 * k), (unsigned char)std::min(255.0f, 68.5f * k), 255}; }   // 地表の色（縁がまわりの地形と同じ明るさになる値）
inline void VenRocks(ShipMeshBuilder& mb, int part) {
    if (part == 0) {   // 地面: 中心ほど細かい格子。縁では丘の高さが 0 になり、まわりの地形と同じ色
        std::vector<std::vector<Vector3>> P;
        std::vector<std::vector<Color>> C;
        for (int i = 0; i <= 90; i++) {
            const float t = i / 90.0f, r = 0.05f + 62 * powf(t, 1.9f);
            P.push_back({}); C.push_back({});
            for (int k = 0; k <= 160; k++) {
                const float a = 2 * PI * (k % 160) / 160, x = cosf(a) * r, y = sinf(a) * r;
                const float e = std::max(0.0f, std::min(1.0f, (56 - r) / 20)), g = 1 + e * (0.10f * sinf(x * 3.1f + sinf(y * 2.7f) * 2) * sinf(y * 3.7f) + 0.10f * sinf(x * 0.8f + 1) * sinf(y * 0.9f) - 0.10f);
                P[i].push_back({x, y, -VenGround(x, y) + (i == 90 ? 0.02f : 0)});
                C[i].push_back(VenTone(g * (0.62f + 0.38f * std::min(1.0f, std::max(0.0f, (r - 0.45f) / 0.55f)))));   // 着陸機の輪の下は暗い
            }
        }
        mb.Grid(P, false, C, SM_GROUND);
        return;
    }
    // part 1: 足元の平たい岩、2: 中ほど、3: 遠く、4: 岩の間の小石と かけら
    VenRnd R{part == 1 ? 77u : part == 2 ? 4021u : part == 3 ? 90001u : 5557u};
    for (int n = 0; n < 640; n++) {
        const float a = R(0, 2 * PI), r = part == 1 ? 8.5f * sqrtf(R()) : part == 2 ? 7 + 15 * powf(R(), 0.8f) : part == 3 ? 18 + 34 * powf(R(), 1.1f) : 7.5f * powf(R(), 0.6f);
        const float x = cosf(a) * r, y = sinf(a) * r, big = R();
        const float w = part == 1 ? 0.12f + 0.24f * powf(big, 1.3f) : part == 2 ? 0.16f + 0.30f * big : part == 3 ? 0.24f + 0.42f * big * big : 0.025f + 0.075f * big * big;
        if (r < 0.80f + w * 1.1f && w > 0.05f) continue;   // 着陸機の輪の下
        const float th = std::min(0.22f, w * R(0.32f, 0.62f)), yaw = R(0, 2 * PI), as = R(0.55f, 1.0f);
        const int m = part == 4 ? 5 : 5 + (int)R(0, 2.6f);
        // 置く向き: 斜面に沿い、少し傾ける
        const float h = 0.15f; const Vector3 g = Vector3Normalize({-(VenGround(x + h, y) - VenGround(x - h, y)) / (2 * h), -(VenGround(x, y + h) - VenGround(x, y - h)) / (2 * h), 1});
        const float tl = part == 4 ? 0.4f : 0.17f; const Vector3 up = Vector3Normalize({g.x + R(-tl, tl), g.y + R(-tl, tl), g.z});
        const Vector3 u = Vector3Normalize(Vector3CrossProduct(up, {-sinf(yaw), cosf(yaw), 0.01f})), v = Vector3CrossProduct(up, u);
        const float z = VenGround(x, y) - th * 0.35f, tone = R(0.86f, 1.34f), ph = R(0, 6.28f);
        std::vector<Vector3> lo, mi, hi;
        for (int k = 0; k < m; k++) {
            const float b = ph + 2 * PI * (k + R(-0.36f, 0.36f)) / m, q = w * R(0.66f, 1.18f), px = cosf(b) * q, py = sinf(b) * q * as, tt = th * R(0.88f, 1.10f);
            auto at = [&](float s, float ht) { return Vector3{x + u.x * px * s + v.x * py * s + up.x * ht, y + u.y * px * s + v.y * py * s + up.y * ht, -(z + u.z * px * s + v.z * py * s + up.z * ht)}; };
            lo.push_back(at(1.03f, -0.02f)); mi.push_back(at(1.0f, tt * 0.80f)); hi.push_back(at(0.90f, tt));
        }
        const Vector3 c = {x + up.x * th * 1.02f, y + up.y * th * 1.02f, -(z + up.z * th * 1.02f)}, o = {x, y, -(z + th * 0.4f)};
        for (int k = 0; k < m; k++) {
            const int j = (k + 1) % m;
            const Vector3 e = Vector3Subtract(Vector3Scale(Vector3Add(mi[k], mi[j]), 0.5f), o);
            mb.Face(hi[k], hi[j], c, {up.x, up.y, -up.z}, VenTone(tone), SM_GROUND);
            Face4(mb, mi[k], mi[j], hi[j], hi[k], Vector3Add(Vector3Normalize(e), {up.x, up.y, -up.z}), VenTone(tone * 0.92f), SM_GROUND);
            Face4(mb, lo[k], lo[j], mi[j], mi[k], e, VenTone(tone * 0.66f), SM_GROUND);
        }
    }
}
inline void VeneraParts(ShipMeshBuilder& mb, int model) {
    const Color cn = {214, 206, 184, 255}, cr = {188, 108, 62, 255};
    switch (model) {
    case PM_VENERA: VenBus(mb, true); return;
    case PM_VENERA_BUS: VenBus(mb, false); return;
    case PM_VEN_SPHERE: VenShell(mb, {0, 0, -1}, {0, 0, -1}, 0, false); return;
    case PM_VEN_BURNT: VenShell(mb, {0, 0, -1}, {0, 0, -1}, 0, true); return;
    case PM_VEN_BRAKE: VenLander(mb, false); VenShell(mb, {0, 0, -1}, {0, 0, -1}, 2, true); VosChute(mb, {0, 0}, 1.9f, 2.2f, 11.0f, 20, cn, cr); return;
    case PM_VEN_MAIN: VenLander(mb, false); for (int k = 0; k < 3; k++) VosChute(mb, {cosf(2.0944f * k) * 4.75f, sinf(2.0944f * k) * 4.75f}, 1.9f, 4.37f, 21.0f, 28, cn, cr); return;
    case PM_VEN_LANDER: VenLander(mb, false); return;
    case PM_VEN_LANDED: VenLander(mb, true); return;
    case PM_VEN_UPPER: VenShell(mb, {0, 0, -1}, {0, 0, -1}, 1, true); VosChute(mb, {0, 0}, 1.9f, 1.4f, 8.0f, 16, cn, cr); return;
    case PM_VEN_LOWER: VenShell(mb, {0, 0, -1}, {0, 0, -1}, 2, true); return;
    case PM_VEN_CHUTES: for (int k = 0; k < 3; k++) VosChute(mb, {cosf(2.0944f * k) * 4.75f, sinf(2.0944f * k) * 4.75f}, 1.9f, 4.37f, 21.0f, 28, cn, cr); return;
    default: VenRocks(mb, model - PM_VEN_GROUND); return;
    }
}
