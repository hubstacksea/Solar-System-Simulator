// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
#pragma once
// ガガーリンを乗せたボストーク 1 号（3KA）と、打ち上げたロケット（8K72K）。ship_model.h から取り込む。h は噴射口の下端からの高さ m。
// 公表されている長さと太さ: 全高 38.36 m、補助ロケット 4 本 長さ 19.8 m・直径 2.68 m、中央の機体 長さ 28.75 m・直径 2.95 m まで、いちばん広い所
// 10.3 m、帰還カプセル 直径 2.3 m の球、機械船 長さ 2.25 m・直径 2.43 m。段の境の高さ、エンジンと骨組みと機体の細部、色は写真に合わせた目安
// 座標: 原点は帰還カプセル（球）の中心、+Z が機体の底の向き
const float VOS_Z0 = 34.60f, VOS_BR = 2.72f, VOS_BTOP = 19.6f, VOS_CORE = 27.6f, VOS_E0 = 28.6f, VOS_E1 = 31.45f, VOS_TDU = 3.42f, VOS_NOZ = 0.62f;
inline float g_vosZ0 = VOS_Z0;   // 噴射口の下端から原点までの高さ（スプートニクのロケットを作る時だけ変える）
inline float VoZ(float h) { return g_vosZ0 - h; }
const Color VOS_GREY = {176, 180, 172, 255}, VOS_LITE = {204, 206, 198, 255}, VOS_DARK = {96, 100, 98, 255}, VOS_STEEL = {150, 152, 156, 255};

// 4 つの燃焼室（RD-107・RD-108）と、向きを変える小さな燃焼室 n 個。o: 噴射口の面の中心
inline void VosEngine(ShipMeshBuilder& mb, float cx, float cy, float a0, int n) {
    for (int k = 0; k < 4; k++) {
        const float a = a0 + PI / 4 + PI / 2 * k, x = cx + cosf(a) * VOS_NOZ, y = cy + sinf(a) * VOS_NOZ;
        IndEngine(mb, x, y, VoZ(0.0f), 0.36f, 1.15f, {126, 104, 84, 255});
        mb.Tube({x, y, VoZ(1.62f)}, {cx + cosf(a) * 0.30f, cy + sinf(a) * 0.30f, VoZ(1.95f)}, 0.07f, 10, VOS_STEEL, SM_METAL);
    }
    for (int k = 0; k < n; k++) {
        const float a = n == 4 ? a0 + PI / 2 * k : a0 + (k ? 0.62f : -0.62f), x = cx + cosf(a) * 1.10f, y = cy + sinf(a) * 1.10f;
        IndEngine(mb, x, y, VoZ(0.25f), 0.14f, 0.50f, {126, 104, 84, 255});
        mb.Tube({x, y, VoZ(0.80f)}, {cx + cosf(a) * 0.92f, cy + sinf(a) * 0.92f, VoZ(1.25f)}, 0.05f, 8, VOS_STEEL, SM_METAL);
    }
}
// 補助ロケット 1 本（向き a）。上へ細くなり、先が中央の機体の太い所の下に当たる
inline void VosBooster(ShipMeshBuilder& mb, float a) {
    const float x = cosf(a) * VOS_BR, y = sinf(a) * VOS_BR, tip = 1.30f, L = VOS_BTOP - 1.3f;
    const Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
    const Vector3 o = {x, y, VoZ(1.3f)}, top = {n.x * tip, n.y * tip, VoZ(VOS_BTOP)}, ax = Vector3Normalize(Vector3Subtract(top, o));
    // 軸に沿った長さ → 半径
    static const float P[][2] = {{0, 1.34f}, {3.1f, 1.34f}, {8.0f, 1.06f}, {13.2f, 0.74f}, {16.6f, 0.52f}, {17.7f, 0.33f}, {18.15f, 0.14f}, {18.3f, 0}};
    std::vector<Vector2> prof;
    for (const auto& p : P) prof.push_back({p[0], p[1]});
    mb.Lathe(o, ax, prof, 48, VOS_GREY, SM_PAINT);
    auto rad = [&](float s) { for (int k = 0; k + 1 < 8; k++) if (s <= P[k + 1][0]) return P[k][1] + (P[k + 1][1] - P[k][1]) * (s - P[k][0]) / (P[k + 1][0] - P[k][0]); return 0.0f; };
    auto at = [&](float s, float b, float r) { const Vector3 u = Vector3Normalize(Vector3Subtract(n, Vector3Scale(ax, Vector3DotProduct(n, ax)))), w = Vector3CrossProduct(ax, u);
        return Vector3Add(Vector3Add(o, Vector3Scale(ax, s)), Vector3Add(Vector3Scale(u, cosf(b) * r), Vector3Scale(w, sinf(b) * r))); };
    for (float s : {0.08f, 1.5f, 3.1f, 6.0f, 8.0f, 9.0f, 13.2f, 14.4f, 16.6f}) mb.Lathe(Vector3Add(o, Vector3Scale(ax, s - 0.05f)), ax, {{0, rad(s)}, {0, rad(s) + 0.035f}, {0.1f, rad(s) + 0.035f}, {0.1f, rad(s)}}, 48, VOS_LITE, SM_PAINT);
    for (int k = 0; k < 28; k++) mb.Strut(at(0.2f, 2 * PI * k / 28, 1.35f), at(1.45f, 2 * PI * k / 28, 1.35f), 0.022f, VOS_LITE, SM_PAINT);   // 尾部の骨
    for (float b : {0.9f, -0.9f}) for (int k = 0; k < 4; k++) { const float s0 = 3.3f + 3.3f * k, s1 = s0 + 3.3f; mb.Tube(at(s0, b, rad(s0) + 0.05f), at(s1, b, rad(s1) + 0.05f), 0.055f, 8, VOS_LITE, SM_PAINT); }   // 配管の覆い
    mb.Disc({x, y, VoZ(1.32f)}, {0, 0, 1}, 1.33f, 40, VOS_DARK, SM_PAINT);
    // 外側の三角の羽根
    const Vector3 q = {x + n.x * 1.32f, y + n.y * 1.32f, 0};
    for (int e = -1; e <= 1; e += 2) {
        const Vector3 d = Vector3Scale(t, 0.03f * e);
        mb.Face(Vector3Add({q.x, q.y, VoZ(3.0f)}, d), Vector3Add({q.x, q.y, VoZ(1.3f)}, d), Vector3Add({q.x + n.x * 1.1f, q.y + n.y * 1.1f, VoZ(1.3f)}, d), Vector3Scale(t, (float)e), VOS_LITE, SM_PAINT);
    }
    // 中央の機体へのつなぎ（下）と、先の当たる所
    for (int e = -1; e <= 1; e += 2) mb.Tube({x - n.x * 1.25f + t.x * 0.4f * e, y - n.y * 1.25f + t.y * 0.4f * e, VoZ(2.2f)}, {n.x * 1.0f + t.x * 0.3f * e, n.y * 1.0f + t.y * 0.3f * e, VoZ(2.6f)}, 0.05f, 8, VOS_STEEL, SM_METAL);
    mb.Lathe(top, {-n.x, -n.y, 0}, {{-0.12f, 0.001f}, {-0.10f, 0.12f}, {0, 0.16f}}, 16, VOS_STEEL, SM_METAL);
    VosEngine(mb, x, y, a, 2);
}
inline void VosCore(ShipMeshBuilder& mb) {
    const float P[][2] = {{1.3f, 1.03f}, {15.2f, 1.03f}, {19.4f, 1.475f}, {20.4f, 1.475f}, {26.6f, 1.30f}, {VOS_CORE, 1.28f}};
    std::vector<Vector2> p;
    for (const auto& q : P) p.push_back({VoZ(q[0]), q[1]});
    mb.Revolve(0, 0, p, 64, VOS_GREY, SM_PAINT);
    auto rad = [&](float h) { for (int k = 0; k < 5; k++) if (h <= P[k + 1][0]) return P[k][1] + (P[k + 1][1] - P[k][1]) * (h - P[k][0]) / (P[k + 1][0] - P[k][0]); return 1.28f; };
    for (float h : {1.4f, 3.0f, 9.0f, 15.2f, 19.4f, 20.4f, 23.5f, 26.6f, 27.5f}) IndRing(mb, 0, 0, VoZ(h), 0.05f, rad(h), VOS_LITE);
    for (int k = 0; k < 36; k++) { const float a = 2 * PI * k / 36; mb.Strut({cosf(a) * 1.31f, sinf(a) * 1.31f, VoZ(26.6f)}, {cosf(a) * 1.29f, sinf(a) * 1.29f, VoZ(27.5f)}, 0.02f, VOS_LITE, SM_PAINT); }
    for (float a : {0.35f, 3.4916f}) mb.Tube({cosf(a) * 1.50f, sinf(a) * 1.50f, VoZ(20.4f)}, {cosf(a) * 1.34f, sinf(a) * 1.34f, VoZ(26.6f)}, 0.06f, 8, VOS_LITE, SM_PAINT);
    mb.Disc({0, 0, VoZ(1.32f)}, {0, 0, 1}, 1.02f, 40, VOS_DARK, SM_PAINT);
    mb.Revolve(0, 0, {{VoZ(VOS_CORE), 1.27f}, {VoZ(27.9f), 0.9f}, {VoZ(28.05f), 0}}, 48, VOS_DARK, SM_PAINT);
    VosEngine(mb, 0, 0, 0, 4);
    // 第 3 段との間のトラス（第 3 段の噴射が逃げる）
    for (int k = 0; k < 12; k++) {
        const float a = 2 * PI * k / 12, b = a + PI / 12, c = a + PI / 6;
        mb.Tube({cosf(a) * 1.27f, sinf(a) * 1.27f, VoZ(VOS_CORE)}, {cosf(b) * 1.27f, sinf(b) * 1.27f, VoZ(VOS_E0)}, 0.04f, 8, VOS_LITE, SM_PAINT);
        mb.Tube({cosf(b) * 1.27f, sinf(b) * 1.27f, VoZ(VOS_E0)}, {cosf(c) * 1.27f, sinf(c) * 1.27f, VoZ(VOS_CORE)}, 0.04f, 8, VOS_LITE, SM_PAINT);
    }
    IndRing(mb, 0, 0, VoZ(VOS_E0 - 0.03f), 0.03f, 1.24f, VOS_LITE);
}
// 第 3 段（ブロック E）。球とドーナツ形のタンクを胴で包む
inline void VosStage3(ShipMeshBuilder& mb) {
    const float R = 1.28f;
    mb.Revolve(0, 0, {{VoZ(VOS_E0), R}, {VoZ(VOS_E1), R}, {VoZ(VOS_E1), 0.75f}, {VoZ(VOS_E1 - 0.35f), 0.4f}, {VoZ(VOS_E1 - 0.4f), 0}}, 64, VOS_GREY, SM_PAINT);
    for (float h : {VOS_E0 + 0.06f, 29.5f, 30.6f, VOS_E1 - 0.06f}) IndRing(mb, 0, 0, VoZ(h), 0.04f, R, VOS_LITE);
    mb.Revolve(0, 0, {{VoZ(VOS_E0 + 0.02f), R - 0.02f}, {VoZ(VOS_E0 + 0.45f), 0.95f}, {VoZ(VOS_E0 + 0.55f), 0}}, 48, VOS_DARK, SM_PAINT);
    IndEngine(mb, 0, 0, VoZ(27.95f), 0.42f, 1.15f, {118, 100, 88, 255});
    for (int k = 0; k < 4; k++) {   // 向きを変える小さな噴射口 4 組
        const float a = PI / 4 + PI / 2 * k;
        mb.Lathe({cosf(a) * 1.08f, sinf(a) * 1.08f, VoZ(VOS_E0 + 0.1f)}, {0, 0, 1}, {{0, 0.05f}, {0.22f, 0.10f}}, 16, VOS_STEEL, SM_NOZZLE);
    }
}
// フェアリング（half: 向き 0 の側の半分）。脱出の座席が通る丸い窓が横に開いている
inline std::vector<Vector2> VosFairingProfile() { return {{31.45f, 1.30f}, {32.0f, 1.35f}, {35.6f, 1.35f}, {36.2f, 1.28f}, {36.9f, 1.06f}, {37.5f, 0.76f}, {38.0f, 0.42f}, {38.27f, 0.17f}, {38.36f, 0}}; }
inline void VosFairing(ShipMeshBuilder& mb, bool half) {
    const std::vector<Vector2> P = VosFairingProfile();
    const int n = half ? 32 : 64;
    for (int side = 0; side < (half ? 2 : 1); side++) {
        std::vector<std::vector<Vector3>> G;
        for (const Vector2& q : P) {
            std::vector<Vector3> row;
            const float r = std::max(0.0f, q.y - side * 0.04f);
            for (int s = 0; s <= n; s++) { const float a = (half ? -PI / 2 : 0) + (half ? PI : 2 * PI) * (side ? n - s : s) / n; row.push_back({cosf(a) * r, sinf(a) * r, VoZ(q.x) + side * 0.03f}); }
            G.push_back(row);
        }
        mb.Grid(G, false, std::vector<std::vector<Color>>(G.size(), std::vector<Color>(n + 1, side ? Color{140, 142, 138, 255} : VOS_LITE)), SM_PAINT);
    }
    if (!half) for (float h : {31.55f, 32.0f, 35.6f}) IndRing(mb, 0, 0, VoZ(h), 0.03f, h < 31.8f ? 1.31f : 1.35f, VOS_GREY);
    // 窓の穴（暗い円と縁）
    mb.Lathe({1.30f, 0, VoZ(VOS_Z0)}, {1, 0, 0}, {{0.0f, 0.62f}, {0.09f, 0.62f}, {0.09f, 0.55f}, {0.065f, 0.55f}, {0.065f, 0.001f}}, 40, {58, 60, 60, 255}, SM_PAINT);
}

// 帰還カプセル（直径 2.3 m の球）。burnt: 大気の熱で焦げた後
inline void VosSphere(ShipMeshBuilder& mb, bool burnt, bool open) {
    const float R = 1.15f;
    const Color skin = burnt ? Color{74, 62, 52, 255} : Color{196, 194, 184, 255}, edge = burnt ? Color{44, 38, 34, 255} : Color{140, 140, 134, 255}, lid = burnt ? Color{92, 78, 64, 255} : Color{212, 210, 202, 255};
    std::vector<std::vector<Vector3>> G;
    std::vector<std::vector<Color>> C;
    for (int i = 0; i <= 40; i++) {
        const float b = PI * i / 40;
        G.push_back({}); C.push_back({});
        for (int k = 0; k <= 72; k++) {
            const float a = 2 * PI * k / 72;
            G[i].push_back({sinf(b) * cosf(a) * R, sinf(b) * sinf(a) * R, cosf(b) * R});
            // 焦げ方のむら（前だった +Z の側ほど黒い）と、断熱材の継ぎ目
            const float m = burnt ? 0.72f + 0.28f * (1 - cosf(b)) * 0.5f + 0.10f * sinf(a * 5 + b * 7) * sinf(b * 9 + a * 2) : (i % 8 == 0 ? 0.90f : 1.0f);
            C[i].push_back({(unsigned char)std::min(255.0f, skin.r * m), (unsigned char)std::min(255.0f, skin.g * m), (unsigned char)std::min(255.0f, skin.b * m), 255});
        }
    }
    mb.Grid(G, false, C, SM_PLAIN);
    // 丸い蓋 3 つ（直径 約 1 m）: 座席の通る出入り口（+X）、パラシュート（反対の斜め上）、整備用。open: 出入り口が開いた後
    const Vector3 H[3] = {{1, 0, -0.10f}, {-0.62f, 0.55f, -0.56f}, {-0.30f, -0.92f, 0.25f}};
    for (int k = 0; k < 3; k++) {
        const Vector3 d = Vector3Normalize(H[k]);
        const float q = 0.52f, z = sqrtf(R * R - q * q);
        const bool hole = open && k < 2;
        mb.Lathe({0, 0, 0}, d, {{z - 0.01f, q + 0.035f}, {z + 0.02f, q + 0.035f}, {z + 0.035f, q}, {z + 0.02f, q - 0.03f}}, 44, edge, SM_PLAIN);
        if (hole) mb.Lathe({0, 0, 0}, d, {{z + 0.025f, q - 0.02f}, {z - 0.25f, q - 0.05f}, {z - 0.30f, 0.001f}}, 40, {24, 22, 22, 255}, SM_PLAIN);
        else { std::vector<Vector2> p; for (int i = 0; i <= 8; i++) { const float s = (q - 0.02f) * (1 - i / 8.0f); p.push_back({sqrtf(R * R - s * s) + 0.022f, std::max(0.001f, s)}); } mb.Lathe({0, 0, 0}, d, p, 40, lid, SM_PLAIN); }
        const Vector3 t = Vector3Normalize(Vector3CrossProduct(d, {0, 0.3f, 1})), u = Vector3CrossProduct(d, t);
        for (int i = 0; i < 20; i++) { const float a = 2 * PI * i / 20; const Vector3 c = Vector3Add(Vector3Scale(d, z + 0.035f), Vector3Add(Vector3Scale(t, cosf(a) * (q + 0.005f)), Vector3Scale(u, sinf(a) * (q + 0.005f)))); mb.Tube(c, Vector3Add(c, Vector3Scale(d, 0.02f)), 0.016f, 8, burnt ? edge : VOS_STEEL, SM_METAL); }
    }
    // 丸窓（足元の「ブゾール」と右の窓）
    for (const Vector3& w : {Vector3{0.30f, 0.80f, 0.52f}, Vector3{0.35f, -0.55f, -0.76f}}) {
        const Vector3 d = Vector3Normalize(w);
        mb.Lathe({0, 0, 0}, d, {{1.11f, 0.17f}, {1.17f, 0.17f}, {1.17f, 0.125f}, {1.15f, 0.125f}}, 28, edge, SM_METAL);
        mb.Disc(Vector3Scale(d, 1.152f), d, 0.125f, 28, {26, 34, 46, 255}, SM_GLASS);
    }
}
// 機械船: 2 つの円すいを合わせた形、球形のガスのタンク 16 個、逆噴射のエンジン TDU-1、放熱の板、アンテナ、カプセルを押さえる帯 4 本
inline void VosModule(ShipMeshBuilder& mb, bool straps) {
    const Color foil = {188, 190, 192, 255}, dark = {92, 96, 100, 255};
    mb.Revolve(0, 0, {{0.86f, 0.78f}, {0.92f, 0.86f}, {1.72f, 1.215f}, {1.92f, 1.215f}, {2.86f, 0.86f}, {2.98f, 0.62f}, {3.00f, 0}}, 64, foil, SM_METAL);
    mb.Revolve(0, 0, {{0.90f, 0.80f}, {0.80f, 0.74f}}, 64, VOS_STEEL, SM_METAL);
    for (float z : {1.70f, 1.94f}) IndRing(mb, 0, 0, z, 0.025f, 1.215f, VOS_STEEL);
    for (int k = 0; k < 24; k++) {   // 放熱の板のすき間
        const float a = 2 * PI * k / 24;
        CurvedPatch(mb, a, 0.085f, 2.02f, 1.185f, 2.70f, 0.930f, k % 2 ? dark : Color{206, 208, 208, 255}, SM_PAINT, 1);
    }
    for (int k = 0; k < 16; k++) {   // 窒素と酸素のタンク
        const float a = 2 * PI * (k + 0.5f) / 16;
        std::vector<Vector2> s;
        for (int i = 0; i <= 10; i++) { const float b = PI * i / 10; s.push_back({-cosf(b) * 0.158f, std::max(0.001f, sinf(b) * 0.158f)}); }
        mb.Lathe({cosf(a) * 1.10f, sinf(a) * 1.10f, 1.18f}, {0, 0, -1}, s, 20, k % 4 == 0 ? Color{66, 90, 128, 255} : Color{196, 190, 170, 255}, SM_PAINT);
        mb.Strut({cosf(a) * 1.0f, sinf(a) * 1.0f, 1.30f}, {cosf(a) * 1.08f, sinf(a) * 1.08f, 1.48f}, 0.018f, VOS_STEEL, SM_METAL);
    }
    mb.Revolve(0, 0, {{1.33f, 1.12f}, {1.36f, 1.14f}, {1.39f, 1.12f}}, 64, VOS_STEEL, SM_METAL);
    OpenLathe(mb, {0, 0, 2.90f}, {0, 0, 1}, {{0, 0.13f}, {0.18f, 0.20f}, {0.52f, 0.30f}}, 36, {118, 104, 92, 255}, SM_NOZZLE);
    mb.Disc({0, 0, 3.02f}, {0, 0, 1}, 0.16f, 24, {36, 32, 30, 255}, SM_PAINT);
    for (int k = 0; k < 4; k++) { const float a = PI / 4 + PI / 2 * k; mb.Lathe({cosf(a) * 0.45f, sinf(a) * 0.45f, 2.96f}, {0, 0, 1}, {{0, 0.03f}, {0.14f, 0.06f}}, 14, VOS_STEEL, SM_NOZZLE); }
    for (int k = 0; k < 8; k++) {   // 姿勢を変えるガスの噴射口
        const float a = 2 * PI * k / 8 + 0.2f;
        mb.Box({cosf(a) * 1.25f, sinf(a) * 1.25f, 1.82f}, {0.035f, 0.035f, 0.045f}, VOS_DARK, SM_METAL);
    }
    // アンテナ: 後ろへ開く細い棒と、横の板
    for (int k = 0; k < 4; k++) { const float a = PI / 2 * k + 0.55f; mb.Tube({cosf(a) * 1.18f, sinf(a) * 1.18f, 1.95f}, {cosf(a) * 1.95f, sinf(a) * 1.95f, 3.55f}, 0.012f, 6, VOS_STEEL, SM_METAL); }
    if (!straps) return;
    for (int k = 0; k < 4; k++) {   // カプセルを押さえる帯と、前の輪
        const float a = PI / 4 + PI / 2 * k;
        for (int i = 0; i < 14; i++) {
            const float b0 = 2.36f - i * 2.18f / 14, b1 = 2.36f - (i + 1) * 2.18f / 14, r = 1.168f;
            const Vector3 p = {-sinf(a) * 0.045f, cosf(a) * 0.045f, 0};
            const Vector3 u0 = {cosf(a) * sinf(b0) * r, sinf(a) * sinf(b0) * r, -cosf(b0) * r}, u1 = {cosf(a) * sinf(b1) * r, sinf(a) * sinf(b1) * r, -cosf(b1) * r};
            Face4(mb, Vector3Subtract(u0, p), Vector3Add(u0, p), Vector3Add(u1, p), Vector3Subtract(u1, p), u0, VOS_STEEL, SM_METAL);
        }
    }
    mb.Lathe({0, 0, -1.13f}, {0, 0, -1}, {{0, 0.23f}, {0.045f, 0.23f}, {0.045f, 0.17f}, {0, 0.17f}}, 28, VOS_STEEL, SM_METAL);
    // 電線の束（分離の時にすぐに外れなかった）
    const Vector3 c[4] = {{0.20f, 1.05f, 0.86f}, {0.28f, 1.24f, 0.55f}, {0.20f, 1.22f, 0.10f}, {0.12f, 1.12f, -0.20f}};
    for (int k = 0; k < 3; k++) mb.Tube(c[k], c[k + 1], 0.05f, 10, {60, 60, 58, 255}, SM_PAINT);
}

// 丸いパラシュート: 傘の半径 R、吊る点（高さ top）から傘の頂まで total。布 N 枚、2 色
inline void VosChute(ShipMeshBuilder& mb, Vector2 off, float top, float R, float total, int N, Color c0, Color c1) {
    const Color line = {220, 216, 204, 255};
    const float rise = R * 0.86f, skirt = top + total - rise;
    auto pt = [&](float a, float r, float h) { return Vector3{off.x + cosf(a) * r, off.y + sinf(a) * r, -h}; };
    for (int g = 0; g < N; g++) {
        std::vector<std::vector<Vector3>> P;
        const int M = 10;
        for (int k = 0; k <= M; k++) {
            const float w = 0.05f + (PI * 0.53f - 0.05f) * k / M;
            P.push_back({});
            for (int j = 0; j < 5; j++) { const float a = 2 * PI * (g + j / 4.0f) / N, b = 1 + 0.030f * sinf(PI * j / 4.0f) * k / M; P[k].push_back(pt(a, R * sinf(w) * b, skirt + rise * (cosf(w) + 0.094f) / 1.094f)); }
        }
        mb.Grid(P, false, std::vector<std::vector<Color>>(M + 1, std::vector<Color>(5, g % 2 ? c1 : c0)), SM_PAINT);
        const float a = 2 * PI * g / N;
        mb.Strut(pt(a, R * 0.995f, skirt), {0, 0, -(top + 0.6f)}, 0.004f + R * 0.0006f, line, SM_PAINT);
    }
}
// 船外服 SK-1 のガガーリン: 橙の上着、白いヘルメット、黒い靴。原点は腰（足の裏から 0.9 m）、-Z が上、+Y が顔の向き。stand: 地面に立つ
inline void VosCosmonaut(ShipMeshBuilder& mb, bool stand) {
    const Color og = {226, 104, 38, 255}, white = {236, 236, 230, 255}, black = {40, 38, 38, 255}, strap = {214, 206, 184, 255}, metal = {160, 162, 168, 255};
    auto limb = [&](Vector3 a, Vector3 b, float r0, float r1, Color c) {
        const Vector3 d = Vector3Subtract(b, a);
        const float L = Vector3Length(d);
        std::vector<Vector2> p = {{-r0 * 0.6f, r0 * 0.6f}};
        for (int k = 0; k <= 12; k++) { const float t = k / 12.0f; p.push_back({L * t, (r0 + (r1 - r0) * t) * (1 + 0.035f * cosf(t * 6 * PI))}); }
        p.push_back({L + r1 * 0.5f, r1 * 0.6f});
        mb.Lathe(a, Vector3Normalize(d), p, 20, c, SM_PAINT);
    };
    const float H[8] = {0.10f, 0, -0.12f, -0.26f, -0.40f, -0.50f, -0.57f, -0.61f}, X[8] = {0.17f, 0.185f, 0.17f, 0.185f, 0.21f, 0.20f, 0.14f, 0.11f}, Y[8] = {0.13f, 0.14f, 0.125f, 0.135f, 0.14f, 0.13f, 0.11f, 0.10f};
    std::vector<std::vector<Vector3>> P(8);
    for (int i = 0; i < 8; i++) for (int k = 0; k < 32; k++) { const float a = -2 * PI * k / 32; P[i].push_back({cosf(a) * X[i], sinf(a) * Y[i], H[i]}); }
    mb.Grid(P, true, std::vector<std::vector<Color>>(8, std::vector<Color>(32, og)), SM_PAINT);
    mb.Lathe({0, 0, -0.60f}, {0, 0, -1}, {{0, 0.125f}, {0.02f, 0.135f}, {0.04f, 0.125f}}, 32, metal, SM_METAL);
    const Vector3 hc = {0, 0.01f, -0.77f};
    std::vector<Vector2> s;
    for (int k = 0; k <= 14; k++) { const float a = PI * (0.80f - 0.80f * k / 14); s.push_back({cosf(a) * 0.172f, std::max(0.001f, sinf(a) * 0.160f)}); }
    mb.Lathe(hc, {0, 0, -1}, s, 36, white, SM_PAINT);
    // 顔と、透明な面の縁
    std::vector<std::vector<Vector3>> V;
    for (int i = 0; i <= 8; i++) {
        V.push_back({});
        const float b = -0.55f + 1.00f * i / 8;
        for (int k = 0; k <= 16; k++) { const float a = PI / 2 + 0.95f - 1.9f * k / 16; V[i].push_back({hc.x + cosf(a) * cosf(b) * 0.168f, hc.y + sinf(a) * cosf(b) * 0.172f, hc.z - sinf(b) * 0.172f}); }
    }
    mb.Grid(V, false, std::vector<std::vector<Color>>(9, std::vector<Color>(17, Color{104, 92, 86, 255})), SM_GLASS);
    const Vector3 hip[2] = {{-0.095f, 0, 0.07f}, {0.095f, 0, 0.07f}};
    for (int i = 0; i < 2; i++) {
        const float e = i ? 1.0f : -1.0f;
        const Vector3 sh = {e * 0.215f, 0, -0.50f};
        const Vector3 el = stand ? Vector3{e * 0.30f, 0.0f, -0.24f} : Vector3{e * 0.33f, 0.06f, -0.66f}, wr = stand ? Vector3{e * 0.31f, 0.10f, 0.0f} : Vector3{e * 0.20f, 0.05f, -0.93f};
        limb(sh, el, 0.080f, 0.062f, og);
        limb(el, wr, 0.062f, 0.048f, og);
        limb(wr, Vector3Add(wr, Vector3Scale(Vector3Normalize(Vector3Subtract(wr, el)), 0.10f)), 0.042f, 0.036f, {120, 84, 60, 255});
        const Vector3 kn = stand ? Vector3{e * 0.105f, 0.02f, 0.45f} : Vector3{e * 0.115f, 0.14f, 0.43f}, an = stand ? Vector3{e * 0.11f, 0, 0.82f} : Vector3{e * 0.115f, 0.02f, 0.80f};
        limb(hip[i], kn, 0.098f, 0.074f, og);
        limb(kn, an, 0.074f, 0.058f, og);
        std::vector<Vector2> f;
        for (int k = 0; k < 20; k++) { const float a = 2 * PI * k / 20; f.push_back({an.x + cosf(a) * 0.052f, an.y + 0.05f + sinf(a) * 0.14f}); }
        mb.Extrude(f, an.z - 0.03f, an.z + 0.075f, black, SM_PAINT);
        limb({an.x, an.y, an.z - 0.17f}, an, 0.068f, 0.062f, black);
        // 体を吊る帯
        const Vector3 q[4] = {{e * 0.12f, 0.12f, 0.06f}, {e * 0.10f, 0.15f, -0.25f}, {e * 0.12f, 0.12f, -0.50f}, stand ? Vector3{e * 0.12f, -0.10f, -0.52f} : Vector3{e * 0.17f, 0.02f, -1.05f}};
        for (int k = 0; k < 3; k++) mb.Tube(q[k], q[k + 1], 0.016f, 8, strap, SM_PAINT);
        if (!stand) mb.Tube(q[3], {0, 0, -2.2f}, 0.010f, 8, strap, SM_PAINT);
    }
    mb.Box({0, 0.155f, -0.27f}, {0.12f, 0.02f, 0.02f}, strap, SM_PAINT);
}

inline void VostokParts(ShipMeshBuilder& mb, int model) {
    const Color og = {232, 118, 44, 255}, wh = {238, 235, 226, 255};
    switch (model) {
    case PM_VOSTOK_K: case PM_VOSTOK_K_CORE: case PM_VOSTOK_K_OPEN: case PM_VOSTOK_K_S3:
        VosSphere(mb, false, false);
        VosModule(mb, true);
        VosStage3(mb);
        if (model == PM_VOSTOK_K_S3) return;
        VosCore(mb);
        if (model == PM_VOSTOK_K_OPEN) return;
        VosFairing(mb, false);
        if (model == PM_VOSTOK_K_CORE) return;
        for (int k = 0; k < 4; k++) VosBooster(mb, PI / 2 * k);
        return;
    case PM_VOSTOK: VosSphere(mb, false, false); VosModule(mb, true); return;
    case PM_VOSTOK_BOOSTER: VosBooster(mb, 0); return;
    case PM_VOSTOK_FAIRING: VosFairing(mb, true); return;
    case PM_VOSTOK_CORE: VosCore(mb); return;
    case PM_VOSTOK_STAGE3: VosStage3(mb); return;
    case PM_VOSTOK_MODULE: VosModule(mb, false); return;
    case PM_VOSTOK_BALL: VosSphere(mb, false, false); return;
    case PM_VOSTOK_BURNT: VosSphere(mb, true, false); return;
    case PM_VOSTOK_BURNT_OPEN: VosSphere(mb, true, true); return;
    case PM_VOSTOK_DROGUE: VosSphere(mb, true, true); VosChute(mb, {0, 0}, 1.0f, 2.2f, 12.0f, 20, og, wh); return;
    case PM_VOSTOK_CHUTE: VosSphere(mb, true, true); VosChute(mb, {0, 0}, 1.0f, 9.2f, 27.0f, 36, og, wh); return;
    case PM_GAGARIN_FALL: VosCosmonaut(mb, false); VosChute(mb, {0, 0}, 1.6f, 0.8f, 5.5f, 16, wh, og); return;
    case PM_GAGARIN_CHUTE: VosCosmonaut(mb, false); VosChute(mb, {0, 0}, 1.6f, 3.6f, 9.5f, 28, og, wh); return;
    default: VosCosmonaut(mb, true); return;
    }
}
