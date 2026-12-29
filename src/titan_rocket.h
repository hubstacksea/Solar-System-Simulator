// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
#pragma once
// ボイジャーを打ち上げたタイタン IIIE・セントール D-1T。ship_model.h から取り込む。h は固体ロケットの噴射口の下端からの高さ m。
// 長さと太さは NASA CR-139025（全高 48.8 m、固体ロケット 長さ 25.9 m・直径 3.05 m、第 1 段 19.2 m・第 2 段 7.0 m・直径 3.05 m、セントール
// 9.6 m・直径 3.05 m、フェアリング 17.7 m・直径 4.27 m）、塗り分けと部品の場所は 1974〜1977 年の NASA の写真から。エンジンや骨組みの細部、
// セントールと推進モジュールの中の高さは推定。機体の番号（1 号は 6、2 号は 7）は省く
// 座標: 原点はボイジャーの中心、+Z が機体の底の向き。発射台では +Y が北・+X が西。固体ロケットは、発射台の向き 100.2° に直角の北と南
const float TIT_Z0 = 41.5f, TIT_SRM_R = 3.10f, TIT_N = (90 + 10.2f) * DEG2RAD, TIT_SEP1 = 20.0f, TIT_SEP2 = 26.97f, TIT_FAIR = 31.1f, TIT_LR87_EXIT = 0.76f, TIT_LR87_Y = 0.78f, TIT_LR91_EXIT = 18.3f,
            TIT_RL10_EXIT = 29.1f, TIT_RL10_X = 0.58f, TIT_PM_EXIT = 38.35f, TIT_PM_BASE = 38.9f;
inline float TiZ(float h) { return TIT_Z0 - h; }
const Color TIT_BARE = {142, 136, 122, 255}, TIT_TAN = {118, 104, 84, 255}, TIT_INK = {26, 26, 28, 255}, TIT_WHITE = {234, 234, 230, 255};

// 固体ロケット UA1205 1 本（向き a。5 つの区画、上の円すい、噴射の向きを変える四酸化二窒素のタンク）
inline void TitanSrm(ShipMeshBuilder& mb, float a) {
    const float R = 1.525f, x = cosf(a) * TIT_SRM_R, y = sinf(a) * TIT_SRM_R;
    const Vector3 n = {cosf(a), sinf(a), 0}, t = {sinf(a), -cosf(a), 0};
    const Color ring = {120, 84, 62, 255}, steel = {150, 150, 152, 255}, red = {176, 62, 38, 255};
    mb.Revolve(x, y, {{TiZ(2.7f), R}, {TiZ(22.0f), R}, {TiZ(22.4f), R - 0.03f}, {TiZ(25.35f), 0.42f}, {TiZ(25.7f), 0.24f}, {TiZ(25.88f), 0}}, 56, TIT_WHITE, SM_PAINT);
    for (int k = 0; k <= 6; k++) IndRing(mb, x, y, TiZ(3.3f + 3.04f * k), 0.05f, R, ring, 56);
    IndRing(mb, x, y, TiZ(22.3f), 0.04f, R - 0.02f, {190, 188, 182, 255}, 56);
    mb.Revolve(x, y, {{TiZ(2.75f), R}, {TiZ(1.5f), R + 0.10f}, {TiZ(1.45f), R + 0.10f}, {TiZ(1.45f), 1.0f}}, 56, {206, 204, 198, 255}, SM_PAINT);
    for (int k = 0; k < 16; k++) { const float b = 2 * PI * k / 16; mb.OBox({x + cosf(b) * (R + 0.07f), y + sinf(b) * (R + 0.07f), TiZ(2.1f)}, {cosf(b) * 0.05f, sinf(b) * 0.05f, 0}, {-sinf(b) * 0.05f, cosf(b) * 0.05f, 0}, {0, 0, 0.6f}, steel, SM_PAINT); }
    // 外へ 6° 傾いた噴射口
    const Vector3 ax = Vector3Normalize({n.x * 0.105f, n.y * 0.105f, 1}), e = {x + n.x * 0.05f, y + n.y * 0.05f, TiZ(0.02f)};
    OpenLathe(mb, Vector3Subtract(e, Vector3Scale(ax, 1.9f)), ax, {{0, 0.62f}, {0.5f, 0.84f}, {1.2f, 1.18f}, {1.9f, 1.42f}}, 48, {92, 84, 78, 255}, SM_NOZZLE);
    mb.Disc(Vector3Subtract(e, Vector3Scale(ax, 1.75f)), ax, 0.68f, 32, {34, 30, 28, 255}, SM_PAINT);
    // 電線の覆い（外側と内側）と、先のほうの分離用ロケットの口
    for (float b : {a + 0.9f, a - 0.9f}) mb.OBox({x + cosf(b) * (R + 0.05f), y + sinf(b) * (R + 0.05f), TiZ(12.6f)}, {cosf(b) * 0.06f, sinf(b) * 0.06f, 0}, {-sinf(b) * 0.10f, cosf(b) * 0.10f, 0}, {0, 0, 9.4f}, {214, 212, 206, 255}, SM_PAINT);
    for (float h : {23.5f, 1.9f})
        for (int k = -1; k <= 2; k++) {
            const float b = a + PI + 0.16f * (k - 0.5f), q = h > 5 ? 1.05f : R + 0.12f;
            mb.Lathe({x + cosf(b) * q, y + sinf(b) * q, TiZ(h)}, Vector3Normalize({cosf(b), sinf(b), h > 5 ? -0.35f : 0}), {{0, 0.09f}, {0.06f, 0.09f}, {0.05f, 0.06f}, {0.0f, 0.05f}}, 12, TIT_INK, SM_PAINT);
        }
    // 四酸化二窒素のタンク（赤い筒。長さ 6.7 m・直径 1.07 m）
    const float q = R + 0.60f, r = 0.53f;
    const Vector3 c = {x + t.x * q, y + t.y * q, 0};
    mb.Revolve(c.x, c.y, {{TiZ(1.55f), 0}, {TiZ(1.65f), 0.34f}, {TiZ(1.95f), r}, {TiZ(7.8f), r}, {TiZ(8.1f), 0.36f}, {TiZ(8.25f), 0}}, 32, red, SM_PAINT);
    for (float h : {2.5f, 4.9f, 7.3f}) {
        IndRing(mb, c.x, c.y, TiZ(h), 0.05f, r, steel, 32);
        for (int k = -1; k <= 1; k += 2) mb.Strut({c.x + n.x * 0.42f * k, c.y + n.y * 0.42f * k, TiZ(h)}, {x + t.x * 1.40f + n.x * 0.62f * k, y + t.y * 1.40f + n.y * 0.62f * k, TiZ(h)}, 0.05f, steel, SM_PAINT);
    }
    mb.Tube({c.x, c.y, TiZ(1.62f)}, {x + t.x * 1.3f, y + t.y * 1.3f, TiZ(1.35f)}, 0.09f, 12, steel, SM_PAINT);
    // 機体へのつなぎ
    for (float h : {3.1f, 21.7f})
        for (int k = -1; k <= 1; k += 2) mb.Tube({n.x * (TIT_SRM_R - 1.40f) + t.x * 0.6f * k, n.y * (TIT_SRM_R - 1.40f) + t.y * 0.6f * k, TiZ(h)}, {n.x * 1.40f + t.x * 0.55f * k, n.y * 1.40f + t.y * 0.55f * k, TiZ(h + 0.15f)}, 0.075f, 12, steel, SM_PAINT);
}
// むき出しの金属の胴（h0 から h1）と、縦の骨
inline void TitanSkin(ShipMeshBuilder& mb, float h0, float h1, Color c, int ribs = 0) {
    const float R = 1.525f;
    mb.Tube({0, 0, TiZ(h1)}, {0, 0, TiZ(h0)}, R, 72, c, SM_METAL);
    for (int k = 0; k < ribs; k++) CurvedPatch(mb, 2 * PI * k / ribs, PI / ribs * 0.35f, TiZ(h1 - 0.05f), R + 0.02f, TiZ(h0 + 0.05f), R + 0.02f, {(unsigned char)std::min(255, c.r + 16), (unsigned char)std::min(255, c.g + 16), (unsigned char)std::min(255, c.b + 14), 255}, SM_METAL, 1);
}
inline void TitanStage1(ShipMeshBuilder& mb) {
    const float R = 1.525f;
    const Color ring = {198, 194, 182, 255}, steel = {150, 150, 152, 255};
    // 下から: エンジンの上の胴、燃料のタンク、タンクの間、酸化剤のタンク、段間部
    TitanSkin(mb, 2.7f, 4.6f, TIT_TAN, 48);
    TitanSkin(mb, 4.6f, 10.0f, TIT_BARE);
    TitanSkin(mb, 10.0f, 11.6f, TIT_TAN, 48);
    TitanSkin(mb, 11.6f, 17.3f, TIT_BARE);
    TitanSkin(mb, 17.3f, TIT_SEP1, TIT_TAN, 48);
    for (float h : {2.75f, 4.6f, 7.3f, 10.0f, 11.6f, 14.5f, 17.3f, TIT_SEP1 - 0.05f}) IndRing(mb, 0, 0, TiZ(h), 0.04f, R, ring, 72);
    // 段間部の黒い帯 4 本（第 2 段が点火した時の噴射の逃げ口のまわり）
    for (int k = 0; k < 4; k++) mb.Revolve(0, 0, {{TiZ(18.95f - 0.36f * k), R + 0.024f}, {TiZ(18.67f - 0.36f * k), R + 0.024f}}, 72, TIT_INK, SM_PAINT);
    mb.Revolve(0, 0, {{TiZ(2.7f), R}, {TiZ(2.6f), R - 0.1f}, {TiZ(2.9f), 0.5f}, {TiZ(2.95f), 0}}, 48, {92, 88, 80, 255}, SM_PAINT);
    mb.Revolve(0, 0, {{TiZ(17.2f), R - 0.04f}, {TiZ(17.7f), 1.15f}, {TiZ(17.95f), 0.6f}, {TiZ(18.0f), 0}}, 40, TIT_BARE, SM_METAL);   // 離れた後に見えるタンクの頭
    // 外の配管と電線の覆い（縦の字の反対の面）
    for (float a : {TIT_N + PI / 2 + 0.5f, TIT_N - PI / 2 + 0.5f}) {
        mb.Tube({cosf(a) * (R + 0.10f), sinf(a) * (R + 0.10f), TiZ(3.4f)}, {cosf(a) * (R + 0.10f), sinf(a) * (R + 0.10f), TiZ(11.4f)}, 0.09f, 12, ring, SM_METAL);
        mb.OBox({cosf(a - 0.3f) * (R + 0.06f), sinf(a - 0.3f) * (R + 0.06f), TiZ(11.3f)}, {cosf(a - 0.3f) * 0.06f, sinf(a - 0.3f) * 0.06f, 0}, {-sinf(a - 0.3f) * 0.12f, cosf(a - 0.3f) * 0.12f, 0}, {0, 0, 8.2f}, TIT_TAN, SM_METAL);
    }
    for (float a : {TIT_N + PI / 2, TIT_N - PI / 2}) StackText(mb, 0, 0, R + 0.03f, a, TiZ(16.6f), 0.55f, 0.72f, "UNITED STATES", TIT_INK, 0.09f);
    // LR87-AJ-11: 燃焼室 2 つ。機体と固体ロケットの並びに直角に並ぶ
    for (int e = -1; e <= 1; e += 2) {
        const float x = -sinf(TIT_N) * TIT_LR87_Y * e, y = cosf(TIT_N) * TIT_LR87_Y * e;
        IndEngine(mb, x, y, TiZ(TIT_LR87_EXIT), 0.62f, 1.55f, {110, 104, 98, 255});
        mb.Tube({x * 0.6f, y * 0.6f, TiZ(2.9f)}, {x * 0.95f, y * 0.95f, TiZ(2.2f)}, 0.12f, 12, steel, SM_METAL);
        const float bx = cosf(TIT_N) * 0.62f * e, by = sinf(TIT_N) * 0.62f * e;
        mb.Tube({bx, by, TiZ(2.8f)}, {bx, by, TiZ(1.5f)}, 0.13f, 14, steel, SM_METAL);   // タービンの排気
        for (int k = -1; k <= 1; k += 2) mb.Strut({x + bx * 0.6f * k, y + by * 0.6f * k, TiZ(2.75f)}, {x, y, TiZ(1.95f)}, 0.05f, steel, SM_METAL);
    }
}
// 第 2 段と、セントールとの段間部（ISA。第 2 段と一緒に離れる）
inline void TitanStage2(ShipMeshBuilder& mb) {
    const float R = 1.525f;
    const Color ring = {198, 194, 182, 255}, dark = {96, 78, 60, 255}, steel = {150, 150, 152, 255};
    TitanSkin(mb, TIT_SEP1, 20.9f, TIT_TAN, 48);
    TitanSkin(mb, 20.9f, 22.3f, TIT_BARE);
    TitanSkin(mb, 22.3f, 23.4f, TIT_TAN, 48);
    TitanSkin(mb, 23.4f, 25.7f, dark);
    TitanSkin(mb, 25.7f, TIT_SEP2, TIT_BARE, 48);
    for (float h : {TIT_SEP1 + 0.05f, 20.9f, 22.3f, 23.4f, 25.7f, TIT_SEP2}) IndRing(mb, 0, 0, TiZ(h), 0.04f, R, ring, 72);
    mb.Revolve(0, 0, {{TiZ(21.85f), R + 0.014f}, {TiZ(21.55f), R + 0.014f}}, 72, {214, 210, 202, 255}, SM_PAINT);
    // 段間部 ISA: 白い、縦の骨のある筒
    mb.Tube({0, 0, TiZ(TIT_FAIR)}, {0, 0, TiZ(TIT_SEP2)}, R, 72, TIT_WHITE, SM_PAINT);
    for (int k = 0; k < 60; k++) CurvedPatch(mb, 2 * PI * k / 60, PI / 60 * 0.4f, TiZ(TIT_FAIR - 0.1f), R + 0.025f, TiZ(TIT_SEP2 + 0.1f), R + 0.025f, {246, 246, 243, 255}, SM_PAINT, 1);
    for (float h : {28.4f, 29.8f, TIT_FAIR - 0.05f}) IndRing(mb, 0, 0, TiZ(h), 0.05f, R, {214, 214, 210, 255}, 72);
    for (float a : {TIT_N + PI / 2 + 0.5f, TIT_N - PI / 2 + 0.5f}) mb.Tube({cosf(a) * (R + 0.09f), sinf(a) * (R + 0.09f), TiZ(20.2f)}, {cosf(a) * (R + 0.09f), sinf(a) * (R + 0.09f), TiZ(26.8f)}, 0.08f, 12, ring, SM_METAL);
    // LR91-AJ-11（段間部の中）と、横揺れを止める排気の口
    IndEngine(mb, 0, 0, TiZ(TIT_LR91_EXIT), 0.82f, 1.75f, {104, 98, 92, 255});
    mb.Revolve(0, 0, {{TiZ(20.05f), R - 0.03f}, {TiZ(20.2f), 1.1f}, {TiZ(20.3f), 0}}, 40, {92, 88, 80, 255}, SM_PAINT);
    mb.Tube({0.7f, 0.4f, TiZ(20.2f)}, {0.95f, 0.4f, TiZ(19.0f)}, 0.09f, 12, steel, SM_METAL);
    mb.Revolve(0, 0, {{TiZ(27.1f), R - 0.06f}, {TiZ(27.6f), 1.0f}, {TiZ(27.75f), 0}}, 40, TIT_BARE, SM_METAL);
}
// セントール標準フェアリング（CSS）。half: 向き a0 を真ん中にした半分だけ
inline std::vector<Vector2> TitanFairingProfile() {
    return {{TIT_FAIR, 1.56f}, {TIT_FAIR + 0.35f, 1.60f}, {32.15f, 2.13f}, {43.9f, 2.13f}, {46.3f, 1.50f}, {48.0f, 0.72f}, {48.45f, 0.48f}, {48.68f, 0.28f}, {48.78f, 0}};
}
inline void TitanFairing(ShipMeshBuilder& mb, bool half, float a0) {
    const std::vector<Vector2> P = TitanFairingProfile();
    IndFairing(mb, P, TIT_Z0, half, a0);
    const Color metal = {138, 142, 148, 255}, seam = {96, 98, 102, 255}, brown = {104, 70, 36, 255};
    const float R = 2.13f, da = half ? PI / 2 - 0.02f : PI;
    // 円筒の部分は、縦に波打つ銀色の板（円すいは白）
    CurvedPatch(mb, a0, da, TiZ(43.85f), R + 0.012f, TiZ(32.2f), R + 0.012f, metal, SM_METAL, half ? 32 : 64);
    const int n = half ? 40 : 80;
    for (int k = 0; k < n; k++) CurvedPatch(mb, a0 + (half ? (k + 0.5f) / n - 0.5f : (float)k / n * 2) * PI, PI / 80 * 0.4f, TiZ(43.8f), R + 0.024f, TiZ(32.25f), R + 0.024f, {158, 162, 168, 255}, SM_METAL, 1);
    for (float h : {32.2f, 34.3f, 36.7f, 39.1f, 41.5f, 43.85f}) CurvedPatch(mb, a0, da, TiZ(h + 0.05f), R + 0.035f, TiZ(h - 0.05f), R + 0.035f, seam, SM_METAL, half ? 32 : 64);
    for (int e = -1; e <= 1; e += 2) CurvedPatch(mb, a0 + (PI / 2 - (half ? 0.025f : 0)) * e, 0.02f, TiZ(43.85f), R + 0.04f, TiZ(32.2f), R + 0.04f, seam, SM_METAL, 1);
    for (int k = 0; k < (half ? 1 : 2); k++)   // 茶色の四角い板（点検口の覆い。数と場所は写真からの目安）
        for (auto q : {Vector2{0.55f, 39.9f}, Vector2{0.95f, 38.0f}, Vector2{0.45f, 36.9f}, Vector2{-0.6f, 37.7f}, Vector2{-0.95f, 35.6f}, Vector2{0.2f, 33.4f}})
            CurvedPatch(mb, a0 + PI * k + q.x, 0.13f, TiZ(q.y + 0.28f), R + 0.045f, TiZ(q.y - 0.28f), R + 0.045f, brown, SM_PAINT, 2);
}
// セントール D-1T: 磨いたステンレスの風船のようなタンクに、薄い断熱の膜。RL10A-3-3 を 2 基
inline void TitanCentaur(ShipMeshBuilder& mb) {
    const float R = 1.525f;
    const Color steel = {196, 198, 202, 255}, foil = {206, 204, 196, 255}, grey = {146, 149, 156, 255}, dark = {58, 58, 62, 255}, white = {228, 228, 224, 255};
    mb.Tube({0, 0, TiZ(37.0f)}, {0, 0, TiZ(TIT_FAIR + 0.1f)}, R, 72, foil, SM_METAL);
    for (float h : {TIT_FAIR + 0.15f, 32.4f, 33.6f, 34.8f, 36.0f, 36.95f}) IndRing(mb, 0, 0, TiZ(h), 0.03f, R, steel, 72);
    for (int k = 0; k < 24; k++) CurvedPatch(mb, 2 * PI * k / 24, 0.008f, TiZ(36.9f), R + 0.01f, TiZ(TIT_FAIR + 0.2f), R + 0.01f, grey, SM_METAL, 1);
    // 上: タンクの円すい、機器の載る輪、推進モジュールを載せる筒
    mb.Revolve(0, 0, {{TiZ(37.0f), R}, {TiZ(37.35f), 1.42f}, {TiZ(37.8f), 1.12f}, {TiZ(37.95f), 0.9f}, {TiZ(38.0f), 0}}, 56, steel, SM_METAL);
    mb.Revolve(0, 0, {{TiZ(37.2f), 1.45f}, {TiZ(38.15f), 0.78f}, {TiZ(TIT_PM_BASE), 0.60f}}, 56, white, SM_PAINT);
    for (int k = 0; k < 12; k++) {
        const float a = 2 * PI * k / 12;
        mb.OBox({cosf(a) * 1.28f, sinf(a) * 1.28f, TiZ(37.75f)}, {cosf(a) * 0.14f, sinf(a) * 0.14f, 0}, {-sinf(a) * 0.20f, cosf(a) * 0.20f, 0}, {0, 0, 0.18f}, k % 3 == 0 ? white : k % 3 == 1 ? grey : dark, SM_PAINT);
    }
    // 下: 酸素のタンクの底、エンジンを支える骨、2 基のエンジン、過酸化水素の球
    mb.Revolve(0, 0, {{TiZ(TIT_FAIR + 0.1f), R}, {TiZ(30.85f), 1.35f}, {TiZ(30.6f), 0.95f}, {TiZ(30.5f), 0.4f}, {TiZ(30.48f), 0}}, 56, steel, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {
        const float x = -sinf(TIT_N) * TIT_RL10_X * e, y = cosf(TIT_N) * TIT_RL10_X * e;
        IndEngine(mb, x, y, TiZ(TIT_RL10_EXIT), 0.50f, 0.95f, {150, 146, 140, 255});
        mb.Tube({x, y, TiZ(30.65f)}, {x, y, TiZ(30.3f)}, 0.14f, 14, grey, SM_METAL);
        for (int k = 0; k < 4; k++) { const float b = PI / 4 + PI / 2 * k; mb.Strut({x + cosf(b) * 0.42f, y + sinf(b) * 0.42f, TiZ(30.75f)}, {x + cosf(b) * 0.12f, y + sinf(b) * 0.12f, TiZ(30.25f)}, 0.025f, grey, SM_METAL); }
        const float bx = cosf(TIT_N) * 1.0f * e, by = sinf(TIT_N) * 1.0f * e;
        std::vector<Vector2> ball;
        for (int i = 0; i <= 10; i++) ball.push_back({TiZ(30.35f + cosf(PI * i / 10) * 0.28f), std::max(0.0f, 0.28f * sinf(PI * i / 10))});
        mb.Revolve(bx, by, ball, 24, foil, SM_METAL);
    }
}
// 推進モジュール: 固体モーター TE-M-364-4（スター 37E。直径 0.94 m）と、囲む筒、向きを保つ小さなエンジン
inline void TitanPm(ShipMeshBuilder& mb) {
    const Color white = {226, 226, 222, 255}, grey = {146, 149, 156, 255}, dark = {60, 60, 64, 255}, foil = {190, 160, 92, 255};
    mb.Revolve(0, 0, {{TiZ(40.05f), 0.56f}, {TiZ(TIT_PM_BASE), 0.60f}, {TiZ(TIT_PM_BASE), 0.54f}}, 56, white, SM_PAINT);
    for (float h : {40.03f, 39.5f, TIT_PM_BASE + 0.03f}) IndRing(mb, 0, 0, TiZ(h), 0.03f, h > 40 ? 0.56f : h > 39.2f ? 0.58f : 0.60f, grey, 56);
    mb.Revolve(0, 0, {{TiZ(40.05f), 0.52f}, {TiZ(40.22f), 0.40f}, {TiZ(40.30f), 0.2f}, {TiZ(40.32f), 0}}, 40, foil, SM_METAL);
    mb.Revolve(0, 0, {{TiZ(38.98f), 0.54f}, {TiZ(38.95f), 0.40f}, {TiZ(39.0f), 0.18f}}, 40, dark, SM_PAINT);
    OpenLathe(mb, {0, 0, TiZ(39.0f)}, {0, 0, 1}, {{0, 0.12f}, {0.15f, 0.19f}, {0.4f, 0.29f}, {0.65f, 0.36f}}, 36, {88, 82, 78, 255}, SM_NOZZLE);
    for (int k = 0; k < 4; k++) {
        const float a = PI / 4 + PI / 2 * k, c = cosf(a), s = sinf(a);
        mb.Strut({c * 0.56f, s * 0.56f, TiZ(40.02f)}, {c * 0.62f, s * 0.62f, TiZ(40.30f)}, 0.03f, grey, SM_METAL);   // ボイジャーの骨組みを受ける 4 つの足
        for (int e = -1; e <= 1; e += 2) mb.Strut({c * 0.60f, s * 0.60f, TiZ(39.05f)}, {c * 0.86f - s * 0.12f * e, s * 0.86f + c * 0.12f * e, TiZ(38.95f)}, 0.016f, grey, SM_METAL);
        ThrusterPod(mb, {c * 0.88f, s * 0.88f, TiZ(38.93f)}, 0.06f, {{0, 0, 1}, {-s, c, 0}, {s, -c, 0}}, grey);
    }
}
inline void TitanParts(ShipMeshBuilder& mb, int model) {
    switch (model) {
    case PM_TITAN: case PM_TITAN_CORE: case PM_TITAN_S2: case PM_TITAN_S2_OPEN: case PM_TITAN_CENTAUR: case PM_TITAN_PM: {
        TitanPm(mb);
        if (model == PM_TITAN_PM) return;
        TitanCentaur(mb);
        if (model == PM_TITAN_CENTAUR) return;
        TitanStage2(mb);
        if (model == PM_TITAN_S2_OPEN) return;
        TitanFairing(mb, false, TIT_N + PI / 2);
        if (model == PM_TITAN_S2) return;
        TitanStage1(mb);
        if (model == PM_TITAN_CORE) return;
        TitanSrm(mb, TIT_N);
        TitanSrm(mb, TIT_N + PI);
        return;
    }
    case PM_TITAN_SRM: TitanSrm(mb, TIT_N); return;
    case PM_TITAN_FAIRING: TitanFairing(mb, true, TIT_N + PI / 2); return;
    case PM_TITAN_STAGE1: TitanStage1(mb); return;
    case PM_TITAN_STAGE2: TitanStage2(mb); return;
    default: TitanCentaur(mb); return;   // 探査機を離したセントール
    }
}
