// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// SLIM と X 線天文衛星 XRISM を一緒に打ち上げた H-IIA ロケット 47 号機（H2A202・4/4D-LC 型フェアリング）の上の部分（ship_model.h から読み込む）。
// フェアリングの寸法は三菱重工の H-IIA ユーザーズマニュアルの図 4.5-6〜4.5-8: 直径 4.07 m、上 10 m・下 6 m、下のフェアリングの上には、上の衛星を
// 載せる円すい（高さ 1.021 m、上の直径 2.19 m）。第 1 段・第 2 段・SRB-A は H2Stage1・H2Stage2・H2Srb と同じ形。
// XRISM の高さ 7.9 m は公表値、形は公開の模型の写真から見た簡単なもの。扉の位置、衛星の取り付け部、色は推定。
// SLIM は頭（つなぐ輪）を下、エンジンを上にして載る
#pragma once
const float H2D_LOW = 47.2f, H2D_CONE = 48.221f, H2D_SHOULDER = 52.64f, H2D_TOP = 57.2f, H2D_XR = 48.52f, H2D_R = 2.035f;
// 回転体の殻（half: +X の側の半分だけ。内側と切り口も）
inline void H2DShell(ShipMeshBuilder& mb, const std::vector<Vector2>& P, bool half, Color out) {   // P: 高さ, 半径
    const int n = half ? 32 : 64;
    const float a0 = half ? -PI / 2 : 0, da = half ? PI : 2 * PI;
    for (int side = 0; side < 2; side++) {
        std::vector<std::vector<Vector3>> G;
        for (const Vector2& q : P) {
            std::vector<Vector3> row;
            const float r = std::max(0.0f, q.y - side * 0.05f);
            for (int s = 0; s <= n; s++) { const float a = a0 + da * (side ? n - s : s) / n; row.push_back({cosf(a) * r, sinf(a) * r, H2Z(q.x - (r > 0 ? 0 : side * 0.04f))}); }
            G.push_back(row);
        }
        mb.Grid(G, false, std::vector<std::vector<Color>>(G.size(), std::vector<Color>(n + 1, side ? Color{150, 152, 150, 255} : out)), SM_PAINT);
    }
    if (half)
        for (int e = -1; e <= 1; e += 2)
            for (size_t i = 0; i + 1 < P.size(); i++)
                Face4(mb, {0, P[i].y * e, H2Z(P[i].x)}, {0, P[i + 1].y * e, H2Z(P[i + 1].x)}, {0, std::max(0.0f, P[i + 1].y - 0.05f) * e, H2Z(P[i + 1].x)}, {0, std::max(0.0f, P[i].y - 0.05f) * e, H2Z(P[i].x)},
                      {-1, 0, 0}, {186, 188, 190, 255}, SM_PAINT);
}
inline void H2DDoors(ShipMeshBuilder& mb, bool half, float h0, float seam0, float seam1) {   // 点検口・扉と、縦の合わせ目
    const Color seam = {186, 188, 190, 255};
    for (int e = -1; e <= 1; e += 2) {
        CurvedPatch(mb, PI / 2 * e - (half ? 0.03f * e : 0), 0.022f, H2Z(seam0), H2D_R + 0.012f, H2Z(seam1), H2D_R + 0.012f, seam, SM_PAINT, 1);
        if (half && e > 0) continue;
        const float a = e > 0 ? PI : 0;
        for (float q : {-0.75f, 0.1f, 0.8f}) {
            const float b = a + q, h = h0 + 1.6f + 1.1f * (q + 0.75f);
            mb.Disc({cosf(b) * 2.050f, sinf(b) * 2.050f, H2Z(h)}, {cosf(b), sinf(b), 0}, 0.24f, 20, seam, SM_PAINT);
            mb.Disc({cosf(b) * 2.057f, sinf(b) * 2.057f, H2Z(h)}, {cosf(b), sinf(b), 0}, 0.20f, 20, H2A_WHITE, SM_PAINT);
        }
        CurvedPatch(mb, a + 0.62f, 0.14f, H2Z(h0 + 0.9f), 2.047f, H2Z(h0 + 1.7f), 2.047f, seam, SM_PAINT);
        CurvedPatch(mb, a + 0.62f, 0.125f, H2Z(h0 + 0.94f), 2.053f, H2Z(h0 + 1.66f), 2.053f, H2A_WHITE, SM_PAINT);
    }
}
inline void H2DUpper(ShipMeshBuilder& mb, bool half) {
    std::vector<Vector2> P = {{H2D_LOW, H2D_R}, {H2D_SHOULDER - 0.15f, H2D_R}, {H2D_SHOULDER + 0.1f, H2D_R - 0.03f}};
    const float rs = 0.80f, hc = H2D_TOP - rs, t0 = 0.28f;   // 先の丸み（半径）と、円すいが接する角
    for (int i = 0; i <= 8; i++) { const float t = t0 + (PI / 2 - t0) * i / 8; P.push_back({hc + rs * sinf(t), rs * cosf(t)}); }
    P.back().y = 0;
    H2DShell(mb, P, half, H2A_WHITE);
    H2DDoors(mb, half, H2D_LOW, H2D_LOW, H2D_SHOULDER - 0.15f);
}
inline void H2DLower(ShipMeshBuilder& mb, bool half) {   // 下のフェアリング（円すいを除く）
    H2DShell(mb, {{H2A_FAIR, H2D_R}, {H2D_LOW, H2D_R}}, half, H2A_WHITE);
    H2DDoors(mb, half, H2A_FAIR, H2A_FAIR, H2D_LOW);
}
inline void H2DCone(ShipMeshBuilder& mb) {   // XRISM を載せる円すいと取り付け部
    const Color grey = {150, 152, 158, 255}, cfrp = {62, 62, 66, 255};
    mb.Revolve(0, 0, {{H2Z(H2D_LOW), 1.98f}, {H2Z(H2D_CONE), 1.095f}, {H2Z(H2D_CONE), 0.66f}}, 64, cfrp, SM_PAINT);
    mb.Revolve(0, 0, {{H2Z(H2D_CONE - 0.05f), 0.66f}, {H2Z(H2D_CONE - 0.05f), 1.05f}, {H2Z(H2D_LOW), 1.93f}, {H2Z(H2D_LOW), 1.98f}}, 64, grey, SM_PAINT);
    mb.Revolve(0, 0, {{H2Z(H2D_CONE), 0.88f}, {H2Z(H2D_XR), 0.62f}, {H2Z(H2D_XR), 0.56f}, {H2Z(H2D_CONE), 0.66f}}, 48, grey, SM_METAL);
}
inline void H2DSlimMount(ShipMeshBuilder& mb) {   // SLIM の頭の輪まで届く筒（上は空いていて、丸いタンクの頭が中に入る）
    const Color grey = {150, 152, 158, 255};
    mb.Revolve(0, -0.08f, {{H2Z(43.0f), 0.66f}, {H2Z(43.7f), 0.55f}, {H2Z(44.30f), 0.54f}, {H2Z(44.30f), 0.50f}, {H2Z(43.7f), 0.49f}}, 40, grey, SM_METAL);
}
// XRISM（原点は底の面の中心、-Z が望遠鏡の向き。太陽電池パドルは八角形の胴の両側にたたんである）
inline void XrismParts(ShipMeshBuilder& mb, float z0) {
    const Color gold = {214, 172, 62, 255}, seam = {150, 116, 38, 255}, blk = {30, 30, 34, 255}, silver = {190, 194, 200, 255}, cell = {26, 30, 58, 255};
    std::vector<Vector2> oct;
    for (int i = 0; i < 8; i++) { const float a = PI / 8 + PI / 4 * i; oct.push_back({1.52f * cosf(a), 1.52f * sinf(a)}); }
    mb.Extrude(oct, z0 - 3.0f, z0 - 0.02f, gold, SM_METAL);
    for (int i = 0; i < 8; i++) {
        const Vector2 a = oct[i], b = oct[(i + 1) % 8];
        for (float h : {0.02f, 1.5f, 3.0f}) mb.Strut({a.x, a.y, z0 - h}, {b.x, b.y, z0 - h}, 0.014f, seam, SM_METAL);
        mb.Strut({a.x, a.y, z0 - 3.0f}, {a.x, a.y, z0 - 0.02f}, 0.014f, seam, SM_METAL);
    }
    for (int e = -1; e <= 1; e += 2) {
        for (int k = 0; k < 3; k++) {   // たたんだ太陽電池（外の 1 枚は電池の面、内の 2 枚は縁だけ見える）
            const float x = (1.45f + 0.05f * k) * e;
            mb.Box({x, 0, z0 - 1.6f}, {0.014f, 0.60f, 1.30f}, k == 2 ? blk : silver, SM_PAINT);
        }
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 8; j++) mb.Quad({1.566f * e, -0.45f + 0.30f * i, z0 - 0.47f - 0.323f * j}, {0, 0.138f * e, 0}, {0, 0, -0.150f}, cell, SM_PAINT);
        mb.Quad({0, 1.408f * e, z0 - 1.5f}, {-0.46f * e, 0, 0}, {0, 0, -1.2f}, silver, SM_METAL);   // 放熱の面
    }
    mb.Lathe({0, 0, z0 - 3.0f}, {0, 0, -1}, {{0, 1.40f}, {0.45f, 1.06f}, {3.2f, 1.02f}, {3.3f, 0.96f}, {3.3f, 0}}, 48, gold, SM_METAL);   // 鏡筒
    for (int i = 0; i < 12; i++) { const float a = 2 * PI * i / 12; mb.Strut({cosf(a) * 1.062f, sinf(a) * 1.062f, z0 - 3.5f}, {cosf(a) * 1.024f, sinf(a) * 1.024f, z0 - 6.15f}, 0.006f, seam, SM_METAL); }
    for (float h : {4.4f, 5.3f}) mb.Revolve(0, 0, {{z0 - h + 0.012f, 1.045f}, {z0 - h, 1.062f}, {z0 - h - 0.012f, 1.045f}}, 48, seam, SM_METAL);
    // X 線望遠鏡 2 本の口（1 本は長い）と、星を見て向きを知る装置の筒
    auto hood = [&](float x, float y, float h0, float h1, float h2, float r0, float r1) {
        mb.Lathe({x, y, z0 - h0}, {0, 0, -1}, {{0, r0}, {h1 - h0, r0}}, 28, gold, SM_METAL);
        OpenLathe(mb, {x, y, z0 - h1}, {0, 0, -1}, {{0, r0 * 0.92f}, {h2 - h1, r1}}, 28, blk, SM_PAINT);
        mb.Disc({x, y, z0 - h1 - 0.02f}, {0, 0, -1}, r0 * 0.9f, 28, {58, 58, 64, 255}, SM_GLASS);
    };
    hood(0.0f, 0.28f, 6.25f, 7.35f, 7.88f, 0.27f, 0.31f);
    hood(0.42f, -0.38f, 6.25f, 6.55f, 7.05f, 0.24f, 0.28f);
    for (int e = 0; e < 2; e++) hood(-0.35f + 0.28f * e, -0.50f - 0.05f * e, 6.25f, 6.40f, 6.85f, 0.10f, 0.13f);
    mb.Box({-0.62f, 0.25f, z0 - 6.42f}, {0.16f, 0.22f, 0.17f}, gold, SM_METAL);
}
