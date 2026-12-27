// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
#pragma once
// インドのロケット 2 機。ship_model.h から取り込む（ShipMeshBuilder と形の部品を使う）。h は噴射口の下端からの高さ m。
// 座標: 原点は探査機の中心、+Z が機体の底の向き。発射台では +Y が北・+X が西。補助ロケットは北東と南西（IND_NE・IND_SW）、
// 字と旗は南東と北西の面
const float IND_NE = 0.75f * PI, IND_SW = -0.25f * PI, IND_SE = -0.75f * PI, IND_NW = 0.25f * PI;
// LVM3-M4: ISRO の打ち上げ資料の値（全高 43.5 m、S200 長さ 26.2 m・直径 3.2 m、L110 長さ 21.4 m・直径 4 m、C25 長さ 13.5 m・直径 4 m、
// フェアリング直径 5 m）。段の境の高さは同じ資料の機体の図から、塗り分けは同じ型の機体の写真から。エンジンと骨組みの細部は推定
const float LVM_Z0 = 36.83f, LVM_S200_R = 3.97f, LVM_SEP = 26.3f, LVM_FAIR = 32.8f, LVM_CE20_EXIT = 18.9f, LVM_VIKAS_EXIT = 1.6f, LVM_VIKAS_R = 0.80f;
inline float LvZ(float h) { return LVM_Z0 - h; }
// PSLV-C25（XL 型）: 同じく ISRO の打ち上げ資料の値（第 1 段 直径 2.8 m、補助ロケット PSOM-XL 6 本 長さ 12 m・直径 1 m、第 2 段 直径 2.8 m、
// 第 3 段 直径 2 m、フェアリング直径 3.2 m）。境の高さと探査機の載り方は資料の図から。どの 2 本が空中で点火するか（それぞれの組の真ん中とした）
// と、第 3 段・第 4 段の細部は推定
const float PSLV_Z0 = 40.2f, PSLV_SEP1 = 20.5f, PSLV_SEP2 = 35.2f, PSLV_FAIR = 36.0f, PSLV_SO_R = 2.02f, PSLV_PS2_EXIT = 19.0f, PSLV_PS3_EXIT = 30.2f, PSLV_PS4_EXIT = 35.8f, PSLV_PS4_X = 0.81f;
inline float PsZ(float h) { return PSLV_Z0 - h; }
const Color IND_WHITE = {236, 235, 230, 255}, IND_RED = {150, 30, 30, 255}, IND_INK = {28, 28, 32, 255};

inline void IndRing(ShipMeshBuilder& mb, float x, float y, float z, float hh, float R, Color c, int n = 64) {
    mb.Revolve(x, y, {{z - hh, R + 0.002f}, {z - hh, R + 0.04f}, {z + hh, R + 0.04f}, {z + hh, R + 0.002f}}, n, c, SM_PAINT);
}
// インドの国旗（幅 w、高さは幅の 2/3）。z0: 上の端
inline void IndFlag(ShipMeshBuilder& mb, float r, float a, float z0, float w) {
    const Color C[3] = {{240, 124, 40, 255}, {246, 246, 244, 255}, {24, 120, 52, 255}}, navy = {30, 40, 120, 255};
    const float h = w * 2 / 3;
    for (int k = 0; k < 3; k++) CurvedPatch(mb, a, w / 2 / r, z0 + h * k / 3, r + 0.012f, z0 + h * (k + 1) / 3, r + 0.012f, C[k], SM_PAINT);
    const Vector3 o = {cosf(a) * (r + 0.02f), sinf(a) * (r + 0.02f), z0 + h / 2}, t = {-sinf(a), cosf(a), 0};
    for (int k = 0; k < 20; k++) {
        auto P = [&](int j) { const float b = 2 * PI * j / 20; return Vector3{o.x + t.x * cosf(b) * h * 0.13f, o.y + t.y * cosf(b) * h * 0.13f, o.z + sinf(b) * h * 0.13f}; };
        mb.Strut(P(k), P(k + 1), h * 0.012f, navy, SM_PAINT);
        if (k % 2 == 0) mb.Strut(o, P(k), h * 0.007f, navy, SM_PAINT);
    }
}
// フェアリング。P: 下からの（高さ, 半径）。half: 向き a0 を真ん中にした半分だけ（内側も）
inline void IndFairing(ShipMeshBuilder& mb, const std::vector<Vector2>& P, float Z0, bool half, float a0) {
    const int n = half ? 32 : 64;
    const float s0 = half ? a0 - PI / 2 : 0, da = half ? PI : 2 * PI;
    const Color seam = {178, 180, 182, 255};
    for (int side = 0; side < (half ? 2 : 1); side++) {
        std::vector<std::vector<Vector3>> G;
        for (const Vector2& q : P) {
            std::vector<Vector3> row;
            const float r = std::max(0.0f, q.y - side * 0.05f);
            for (int s = 0; s <= n; s++) { const float a = s0 + da * (side ? n - s : s) / n; row.push_back({cosf(a) * r, sinf(a) * r, Z0 - q.x + side * 0.03f}); }
            G.push_back(row);
        }
        mb.Grid(G, false, std::vector<std::vector<Color>>(G.size(), std::vector<Color>(n + 1, side ? Color{150, 152, 150, 255} : IND_WHITE)), SM_PAINT);
    }
    for (int e = -1; e <= 1; e += 2) {
        const float a = a0 + PI / 2 * e;
        for (size_t i = 0; i + 1 < P.size(); i++) {
            if (P[i + 1].y > 0.3f) CurvedPatch(mb, a - (half ? 0.02f * e : 0), 0.015f, Z0 - P[i].x, P[i].y + 0.012f, Z0 - P[i + 1].x, P[i + 1].y + 0.012f, seam, SM_PAINT, 1);
            if (!half) continue;
            const float c = cosf(a), s = sinf(a), r0 = P[i].y, r1 = P[i + 1].y, q0 = std::max(0.0f, r0 - 0.05f), q1 = std::max(0.0f, r1 - 0.05f);
            Face4(mb, {c * r0, s * r0, Z0 - P[i].x}, {c * r1, s * r1, Z0 - P[i + 1].x}, {c * q1, s * q1, Z0 - P[i + 1].x}, {c * q0, s * q0, Z0 - P[i].x}, {-cosf(a0), -sinf(a0), 0}, seam, SM_PAINT);
        }
    }
}
// 液体のエンジンの噴射口（下端 z、半径 r、長さ len）と燃焼室
inline void IndEngine(ShipMeshBuilder& mb, float x, float y, float z, float r, float len, Color c) {
    OpenLathe(mb, {x, y, z - len}, {0, 0, 1}, {{0, r * 0.26f}, {len * 0.12f, r * 0.36f}, {len * 0.35f, r * 0.64f}, {len * 0.7f, r * 0.88f}, {len, r}}, 40, c, SM_NOZZLE);
    for (float q : {0.45f, 0.7f, 0.97f}) mb.Revolve(x, y, {{z - len * (1 - q) - 0.02f, r * (0.30f + 0.70f * sqrtf(q))}, {z - len * (1 - q) + 0.02f, r * (0.30f + 0.70f * sqrtf(q)) + 0.02f}}, 40, {150, 146, 140, 255}, SM_METAL);
    mb.Tube({x, y, z - len - r * 0.7f}, {x, y, z - len + 0.02f}, r * 0.34f, 24, {150, 152, 158, 255}, SM_METAL);
    mb.Disc({x, y, z - len + 0.03f}, {0, 0, 1}, r * 0.25f, 20, {38, 34, 32, 255}, SM_PAINT);
}

// ---- LVM3
inline std::vector<Vector2> LvmFairingProfile() {
    return {{LVM_FAIR, 2.02f}, {33.9f, 2.5f}, {37.2f, 2.5f}, {38.2f, 2.45f}, {39.2f, 2.30f}, {40.2f, 2.03f}, {41.1f, 1.68f}, {41.9f, 1.27f}, {42.55f, 0.86f}, {43.02f, 0.50f}, {43.3f, 0.25f}, {43.43f, 0.0f}};
}
inline void LvmFairing(ShipMeshBuilder& mb, bool half) {
    IndFairing(mb, LvmFairingProfile(), LVM_Z0, half, IND_SE);
    for (float a : {IND_SE, IND_NW}) {
        IndFlag(mb, 2.5f, a, LvZ(37.0f), 1.9f);
        for (int k = -1; k <= 1; k++) CurvedPatch(mb, a + 0.30f * k, 0.085f, LvZ(34.95f), 2.512f, LvZ(34.35f), 2.512f, k ? Color{226, 212, 196, 255} : Color{70, 70, 80, 255}, SM_PAINT);   // 紋章（細部は省く）
        if (half) break;
    }
    if (!half) IndRing(mb, 0, 0, LvZ(33.95f), 0.04f, 2.5f, {196, 198, 198, 255});
}
// S200 1 本（向き a）
inline void LvmS200(ShipMeshBuilder& mb, float a, const char* text) {
    const float R = 1.6f, x = cosf(a) * LVM_S200_R, y = sinf(a) * LVM_S200_R;
    const Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
    const Color ring = {190, 190, 186, 255}, brown = {150, 100, 84, 255}, steel = {150, 152, 156, 255};
    // 機体の側へ傾いた先端
    const float P[][3] = {{20.9f, 1.6f, 0}, {22.0f, 1.57f, 0.02f}, {23.2f, 1.42f, 0.10f}, {24.3f, 1.15f, 0.25f}, {25.1f, 0.84f, 0.42f}, {25.7f, 0.50f, 0.58f}, {26.0f, 0.24f, 0.68f}, {26.1f, 0.0f, 0.72f}};
    std::vector<std::vector<Vector3>> G;
    for (const auto& q : P) {
        std::vector<Vector3> row;
        for (int s = 0; s <= 48; s++) { const float b = 2 * PI * s / 48; row.push_back({x - n.x * q[2] + cosf(b) * q[1], y - n.y * q[2] + sinf(b) * q[1], LvZ(q[0])}); }
        G.push_back(row);
    }
    mb.Grid(G, false, std::vector<std::vector<Color>>(G.size(), std::vector<Color>(49, IND_WHITE)), SM_PAINT);
    mb.Tube({x, y, LvZ(20.9f)}, {x, y, LvZ(2.9f)}, R, 56, IND_WHITE, SM_PAINT);
    for (float h : {20.9f, 19.6f, 10.7f, 9.9f, 3.0f}) IndRing(mb, x, y, LvZ(h), 0.05f, R, ring, 56);
    mb.Revolve(x, y, {{LvZ(2.9f), R}, {LvZ(1.25f), 1.95f}, {LvZ(1.2f), 1.95f}, {LvZ(1.2f), 0.9f}}, 56, {222, 208, 198, 255}, SM_PAINT);
    for (int k = 0; k < 24; k++) { const float b = 2 * PI * k / 24; mb.Strut({x + cosf(b) * (R + 0.02f), y + sinf(b) * (R + 0.02f), LvZ(2.85f)}, {x + cosf(b) * 1.96f, y + sinf(b) * 1.96f, LvZ(1.25f)}, 0.025f, ring, SM_PAINT); }
    OpenLathe(mb, {x, y, LvZ(1.5f)}, {0, 0, 1}, {{0, 0.78f}, {0.4f, 1.05f}, {0.95f, 1.38f}, {1.5f, 1.6f}}, 44, brown, SM_NOZZLE);
    mb.Disc({x, y, LvZ(1.3f)}, {0, 0, 1}, 0.92f, 32, {40, 32, 30, 255}, SM_PAINT);
    // 電線の覆い、噴射の向きを変える液のタンク（外側の下）
    for (int e = -1; e <= 1; e += 2) {
        const float b = a + 1.05f * e;
        mb.OBox({x + cosf(b) * (R + 0.04f), y + sinf(b) * (R + 0.04f), LvZ(11.6f)}, {cosf(b) * 0.07f, sinf(b) * 0.07f, 0}, {-sinf(b) * 0.09f, cosf(b) * 0.09f, 0}, {0, 0, 8.4f}, ring, SM_PAINT);
    }
    const float q = LVM_S200_R + R + 0.42f;
    mb.Tube({n.x * q, n.y * q, LvZ(2.9f)}, {n.x * q, n.y * q, LvZ(6.7f)}, 0.32f, 24, IND_WHITE, SM_PAINT);
    mb.Lathe({n.x * q, n.y * q, LvZ(6.7f)}, {0, 0, -1}, {{0, 0.32f}, {0.35f, 0.22f}, {0.75f, 0.04f}, {0.78f, 0}}, 24, IND_WHITE, SM_PAINT);
    mb.Lathe({n.x * q, n.y * q, LvZ(2.9f)}, {0, 0, 1}, {{0, 0.32f}, {0.15f, 0.26f}, {0.3f, 0}}, 24, steel, SM_PAINT);
    for (float h : {3.4f, 6.2f})
        for (int e = -1; e <= 1; e += 2) mb.Strut({n.x * q + t.x * 0.25f * e, n.y * q + t.y * 0.25f * e, LvZ(h)}, {n.x * (LVM_S200_R + 1.35f) + t.x * 0.75f * e, n.y * (LVM_S200_R + 1.35f) + t.y * 0.75f * e, LvZ(h)}, 0.05f, steel, SM_PAINT);
    // 機体へのつなぎ
    for (float h : {20.6f, 6.9f})
        for (int e = -1; e <= 1; e += 2) mb.Tube({n.x * (LVM_S200_R - 1.45f) + t.x * 0.65f * e, n.y * (LVM_S200_R - 1.45f) + t.y * 0.65f * e, LvZ(h)}, {n.x * 1.85f + t.x * 0.75f * e, n.y * 1.85f + t.y * 0.75f * e, LvZ(h + 0.25f)}, 0.07f, 12, steel, SM_METAL);
    for (float f : {IND_SE, IND_NW}) StackText(mb, x, y, R + 0.012f, f, LvZ(19.2f), 0.95f, 1.25f, text, IND_INK, 0.10f);
}
inline void LvmL110(ShipMeshBuilder& mb) {
    const float R = 2.0f;
    const Color white = {230, 231, 230, 255}, rib = {206, 208, 208, 255}, grey = {128, 132, 138, 255}, dark = {74, 78, 84, 255};
    mb.Tube({0, 0, LvZ(23.0f)}, {0, 0, LvZ(6.6f)}, R, 72, white, SM_PAINT);
    for (float h : {22.9f, 19.0f, 17.4f, 13.4f, 12.2f, 11.0f, 6.7f}) IndRing(mb, 0, 0, LvZ(h), 0.05f, R, rib, 72);
    for (int k = 0; k < 72; k++) {   // 縦の骨（段の上の部分とタンクの間）
        const float a = 2 * PI * k / 72;
        CurvedPatch(mb, a, PI / 72 * 0.4f, LvZ(22.8f), R + 0.022f, LvZ(19.1f), R + 0.022f, {240, 240, 238, 255}, SM_PAINT, 1);
        CurvedPatch(mb, a, PI / 72 * 0.4f, LvZ(13.3f), R + 0.022f, LvZ(11.1f), R + 0.022f, {240, 240, 238, 255}, SM_PAINT, 1);
    }
    for (int j = 0; j < 5; j++) for (float h0 : {13.9f, 7.4f}) mb.Revolve(0, 0, {{LvZ(h0 + 0.65f * j - 0.02f), R + 0.004f}, {LvZ(h0 + 0.65f * j + 0.02f), R + 0.004f}}, 72, rib, SM_PAINT);
    // 骨組みの段間部（C25 の下。第 1 段の側に残るとした）
    OpenLathe(mb, {0, 0, LvZ(23.0f)}, {0, 0, -1}, {{0, R}, {LVM_SEP - 23.0f, R}}, 72, grey, SM_PAINT);
    for (int k = 0; k < 24; k++) {
        const float a = 2 * PI * k / 24, b = a + PI / 24, c = a + PI / 12;
        const float q = R + 0.03f;
        mb.Strut({cosf(a) * q, sinf(a) * q, LvZ(23.1f)}, {cosf(b) * q, sinf(b) * q, LvZ(LVM_SEP - 0.1f)}, 0.045f, dark, SM_PAINT);
        mb.Strut({cosf(c) * q, sinf(c) * q, LvZ(23.1f)}, {cosf(b) * q, sinf(b) * q, LvZ(LVM_SEP - 0.1f)}, 0.045f, dark, SM_PAINT);
    }
    for (float h : {23.05f, LVM_SEP - 0.06f}) IndRing(mb, 0, 0, LvZ(h), 0.06f, R, dark, 72);
    mb.Revolve(0, 0, {{LvZ(22.9f), R - 0.05f}, {LvZ(23.6f), 1.5f}, {LvZ(23.9f), 0.8f}, {LvZ(24.0f), 0}}, 48, {196, 198, 200, 255}, SM_PAINT);   // タンクの頭（離れた後に見える）
    // エンジン部の覆いと 2 基のヴィカース
    mb.Revolve(0, 0, {{LvZ(6.6f), R}, {LvZ(5.3f), 1.72f}, {LvZ(3.4f), 1.28f}, {LvZ(3.35f), 1.2f}, {LvZ(3.6f), 0.4f}}, 56, white, SM_PAINT);
    for (float h : {5.3f, 3.45f}) IndRing(mb, 0, 0, LvZ(h), 0.04f, h > 5 ? 1.72f : 1.29f, rib, 56);
    for (float a : {IND_SE, IND_NW}) IndEngine(mb, cosf(a) * LVM_VIKAS_R * 0.95f, sinf(a) * LVM_VIKAS_R * 0.95f, LvZ(LVM_VIKAS_EXIT), 0.74f, 1.75f, {112, 106, 102, 255});
    for (float a : {IND_SE, IND_NW}) {
        StackText(mb, 0, 0, R + 0.03f, a, LvZ(21.6f), 0.62f, 0.62f, "LVM3", IND_INK, 0.10f, true);
        StackText(mb, 0, 0, R + 0.03f, a, LvZ(20.6f), 0.62f, 0.62f, "M4", IND_INK, 0.10f, true);
        for (int e = -1; e <= 1; e += 2) {   // 外を通る配管と、小さなタンク
            const float b = a + 0.42f * e, q = R + 0.10f;
            mb.Tube({cosf(b) * q, sinf(b) * q, LvZ(7.0f)}, {cosf(b) * q, sinf(b) * q, LvZ(e > 0 ? 18.8f : 13.2f)}, 0.09f, 12, white, SM_PAINT);
            for (int j = 0; j < 4; j++) mb.OBox({cosf(b) * (R + 0.07f), sinf(b) * (R + 0.07f), LvZ(7.6f + 1.7f * j)}, {cosf(b) * 0.14f, sinf(b) * 0.14f, 0}, {-sinf(b) * 0.15f, cosf(b) * 0.15f, 0}, {0, 0, 0.05f}, rib, SM_PAINT);
        }
    }
}
inline void LvmC25(ShipMeshBuilder& mb) {
    const float R = 2.0f;
    const Color foam = {100, 102, 106, 255}, black = {40, 40, 44, 255}, grey = {150, 152, 158, 255}, foil = {190, 170, 112, 255}, pale = {210, 210, 206, 255};
    mb.Tube({0, 0, LvZ(31.4f)}, {0, 0, LvZ(LVM_SEP)}, R, 72, foam, SM_PAINT);
    for (int j = 1; j < 5; j++) mb.Revolve(0, 0, {{LvZ(LVM_SEP + 1.02f * j - 0.02f), R + 0.004f}, {LvZ(LVM_SEP + 1.02f * j + 0.02f), R + 0.004f}}, 72, {88, 90, 94, 255}, SM_PAINT);
    mb.Tube({0, 0, LvZ(LVM_FAIR)}, {0, 0, LvZ(31.4f)}, R, 72, black, SM_PAINT);
    for (float h : {LVM_FAIR - 0.06f, 31.4f}) IndRing(mb, 0, 0, LvZ(h), 0.05f, R, {96, 98, 100, 255}, 72);
    for (int k = 0; k < 36; k++) {   // 機器の輪の、白い三角の模様
        const float a = 2 * PI * k / 36;
        const float q = R + 0.02f, w = PI / 36 * 0.62f;
        mb.Face({cosf(a - w) * q, sinf(a - w) * q, LvZ(31.5f)}, {cosf(a + w) * q, sinf(a + w) * q, LvZ(31.5f)}, {cosf(a) * q, sinf(a) * q, LvZ(31.95f)}, {cosf(a), sinf(a), 0}, pale, SM_PAINT);
    }
    for (float a : {IND_SE + 0.55f, IND_NW + 0.55f}) mb.Tube({cosf(a) * (R + 0.09f), sinf(a) * (R + 0.09f), LvZ(26.4f)}, {cosf(a) * (R + 0.09f), sinf(a) * (R + 0.09f), LvZ(31.3f)}, 0.09f, 12, grey, SM_PAINT);
    // 下: 水素のタンクの底、骨組み、酸素のタンク、CE-20
    mb.Revolve(0, 0, {{LvZ(LVM_SEP), R}, {LvZ(26.25f), R - 0.1f}, {LvZ(25.8f), 1.7f}, {LvZ(25.4f), 1.0f}, {LvZ(25.3f), 0}}, 48, {130, 130, 132, 255}, SM_PAINT);
    std::vector<Vector2> lox;
    for (int i = 0; i <= 12; i++) lox.push_back({LvZ(24.1f + cosf(PI * i / 12) * 1.05f), std::max(0.0f, 1.55f * sinf(PI * i / 12))});
    mb.Revolve(0, 0, lox, 40, foil, SM_PAINT);
    for (int k = 0; k < 12; k++) {
        const float a = 2 * PI * k / 12;
        for (int s = -1; s <= 1; s += 2) mb.Strut({cosf(a) * 1.88f, sinf(a) * 1.88f, LvZ(26.2f)}, {cosf(a + s * PI / 12) * 1.56f, sinf(a + s * PI / 12) * 1.56f, LvZ(24.1f)}, 0.035f, black, SM_PAINT);
        if (k % 2 == 0) mb.Strut({cosf(a) * 1.25f, sinf(a) * 1.25f, LvZ(23.4f)}, {cosf(a) * 0.30f, sinf(a) * 0.30f, LvZ(22.5f)}, 0.035f, black, SM_PAINT);
        else mb.OBox({cosf(a) * 1.2f, sinf(a) * 1.2f, LvZ(23.0f)}, {cosf(a) * 0.12f, sinf(a) * 0.12f, 0}, {-sinf(a) * 0.2f, cosf(a) * 0.2f, 0}, {0, 0, 0.2f}, k % 4 == 1 ? black : grey, SM_PAINT);
    }
    for (int e = -1; e <= 1; e += 2) mb.Tube({0.5f * e, 0, LvZ(22.8f)}, {0.5f * e, 0, LvZ(21.9f)}, 0.17f, 14, grey, SM_METAL);
    IndEngine(mb, 0, 0, LvZ(LVM_CE20_EXIT), 0.92f, 2.6f, {92, 88, 86, 255});
    // 衛星の取り付け部（推進モジュールの底の輪、z = 2.13 m、半径 0.60 m へ）
    mb.Revolve(0, 0, {{LvZ(LVM_FAIR), 1.95f}, {LvZ(33.0f), 1.88f}, {LvZ(34.5f), 0.70f}, {LvZ(34.6f), 0.66f}, {2.14f, 0.62f}, {2.14f, 0.56f}, {LvZ(34.4f), 0.58f}, {LvZ(33.0f), 1.7f}}, 48, {62, 62, 66, 255}, SM_PAINT);
}

// ---- PSLV
inline std::vector<Vector2> PslvFairingProfile() {
    return {{PSLV_FAIR, 1.42f}, {37.1f, 1.6f}, {41.5f, 1.6f}, {42.45f, 1.27f}, {43.4f, 0.95f}, {43.85f, 0.77f}, {44.15f, 0.54f}, {44.34f, 0.27f}, {44.4f, 0.0f}};
}
inline void PslvFairing(ShipMeshBuilder& mb, bool half) {
    IndFairing(mb, PslvFairingProfile(), PSLV_Z0, half, IND_SE);
    for (float a : {IND_SE, IND_NW}) {
        IndFlag(mb, 1.6f, a, PsZ(41.1f), 1.55f);
        CurvedPatch(mb, a, 0.13f, PsZ(39.7f), 1.612f, PsZ(38.8f), 1.612f, {84, 84, 92, 255}, SM_PAINT);   // 紋章（細部は省く）
        CurvedPatch(mb, a + 0.38f, 0.13f, PsZ(38.2f), 1.612f, PsZ(37.7f), 1.612f, {92, 128, 176, 255}, SM_PAINT);
        CurvedPatch(mb, a - 0.38f, 0.13f, PsZ(38.2f), 1.612f, PsZ(37.7f), 1.612f, {206, 122, 74, 255}, SM_PAINT);
        if (half) break;
    }
}
// 補助ロケット PSOM-XL 1 本（向き a）
inline void PslvStrap(ShipMeshBuilder& mb, float a) {
    const float x = cosf(a) * PSLV_SO_R, y = sinf(a) * PSLV_SO_R, R = 0.5f;
    const Color body = {222, 221, 216, 255}, ring = {176, 176, 172, 255}, steel = {140, 142, 146, 255};
    mb.Lathe({x, y, PsZ(13.6f)}, {0, 0, -1}, {{0, R}, {0.35f, 0.40f}, {0.95f, 0.10f}, {1.1f, 0}}, 32, IND_RED, SM_PAINT);
    mb.Tube({x, y, PsZ(13.6f)}, {x, y, PsZ(3.4f)}, R, 32, body, SM_PAINT);
    mb.Tube({x, y, PsZ(3.4f)}, {x, y, PsZ(1.15f)}, R, 32, IND_RED, SM_PAINT);
    for (float h : {13.55f, 10.2f, 6.8f, 3.4f}) IndRing(mb, x, y, PsZ(h), 0.035f, R, ring, 32);
    mb.Disc({x, y, PsZ(1.15f)}, {0, 0, 1}, R, 32, {90, 60, 56, 255}, SM_PAINT);
    OpenLathe(mb, {x, y, PsZ(1.3f)}, {0, 0, 1}, {{0, 0.22f}, {0.4f, 0.32f}, {1.3f, 0.52f}}, 28, IND_RED, SM_PAINT);
    mb.Disc({x, y, PsZ(1.1f)}, {0, 0, 1}, 0.25f, 20, {36, 30, 28, 255}, SM_PAINT);
    for (float h : {12.6f, 2.6f}) mb.Tube({cosf(a) * 1.36f, sinf(a) * 1.36f, PsZ(h)}, {cosf(a) * 1.60f, sinf(a) * 1.60f, PsZ(h)}, 0.09f, 12, steel, SM_METAL);
}
// 6 本の向き。k: 0〜3 が地上で点火、4・5 が空中で点火
inline float PslvStrapAngle(int k) { return k < 4 ? (k < 2 ? IND_NE : IND_SW) + (k % 2 ? 0.63f : -0.63f) : k == 4 ? IND_NE : IND_SW; }
inline void PslvPs1(ShipMeshBuilder& mb) {
    const float R = 1.4f;
    const Color ring = {190, 190, 186, 255}, steel = {150, 152, 156, 255};
    mb.Tube({0, 0, PsZ(PSLV_SEP1)}, {0, 0, PsZ(19.6f)}, R, 64, IND_RED, SM_PAINT);
    mb.Tube({0, 0, PsZ(19.6f)}, {0, 0, PsZ(3.9f)}, R, 64, IND_WHITE, SM_PAINT);
    mb.Tube({0, 0, PsZ(3.9f)}, {0, 0, PsZ(1.1f)}, R, 64, IND_RED, SM_PAINT);
    for (float h : {PSLV_SEP1 - 0.05f, 19.6f, 16.2f, 12.8f, 9.4f, 6.0f, 1.15f}) IndRing(mb, 0, 0, PsZ(h), 0.04f, R, ring);
    mb.Disc({0, 0, PsZ(1.1f)}, {0, 0, 1}, R, 48, {96, 60, 56, 255}, SM_PAINT);
    OpenLathe(mb, {0, 0, PsZ(1.4f)}, {0, 0, 1}, {{0, 0.62f}, {0.4f, 0.82f}, {1.4f, 1.18f}}, 40, {120, 60, 54, 255}, SM_NOZZLE);
    mb.Disc({0, 0, PsZ(1.2f)}, {0, 0, 1}, 0.70f, 32, {36, 30, 28, 255}, SM_PAINT);
    mb.Revolve(0, 0, {{PsZ(20.0f), R - 0.05f}, {PsZ(20.3f), 0.9f}, {PsZ(20.4f), 0}}, 40, {120, 110, 104, 255}, SM_PAINT);
    for (float a : {IND_SE, IND_NW}) {
        StackText(mb, 0, 0, R + 0.012f, a, PsZ(17.3f), 0.80f, 1.28f, "INDIA", IND_INK, 0.10f);
        // 噴射の向きを変える液のタンク（組と組の間に 1 本ずつ）
        const float q = R + 0.45f, x = cosf(a) * q, y = sinf(a) * q;
        mb.Tube({x, y, PsZ(8.3f)}, {x, y, PsZ(0.7f)}, 0.34f, 28, IND_WHITE, SM_PAINT);
        mb.Lathe({x, y, PsZ(8.3f)}, {0, 0, -1}, {{0, 0.34f}, {0.25f, 0.27f}, {0.65f, 0.05f}, {0.7f, 0}}, 28, IND_RED, SM_PAINT);
        mb.Lathe({x, y, PsZ(0.7f)}, {0, 0, 1}, {{0, 0.34f}, {0.15f, 0.25f}, {0.2f, 0}}, 28, steel, SM_PAINT);
        for (float h : {7.6f, 1.8f}) mb.Tube({cosf(a) * 1.36f, sinf(a) * 1.36f, PsZ(h)}, {cosf(a) * 1.6f, sinf(a) * 1.6f, PsZ(h)}, 0.07f, 10, steel, SM_METAL);
    }
}
inline void PslvPs2(ShipMeshBuilder& mb) {
    const float R = 1.4f;
    const Color ring = {190, 190, 186, 255}, red2 = {176, 44, 40, 255}, grey = {150, 152, 158, 255};
    OpenLathe(mb, {0, 0, PsZ(PSLV_SEP1)}, {0, 0, -1}, {{0, R}, {25.4f - PSLV_SEP1, R}}, 64, IND_RED, SM_PAINT);
    mb.Tube({0, 0, PsZ(30.9f)}, {0, 0, PsZ(25.4f)}, R, 64, IND_WHITE, SM_PAINT);
    OpenLathe(mb, {0, 0, PsZ(30.9f)}, {0, 0, -1}, {{0, R}, {PSLV_SEP2 - 30.9f, R}}, 64, IND_RED, SM_PAINT);
    for (float h : {PSLV_SEP1 + 0.05f, 25.4f, 28.1f, 30.9f, 32.3f, PSLV_SEP2 - 0.05f}) IndRing(mb, 0, 0, PsZ(h), 0.04f, R, h > 26 && h < 30 ? ring : red2);
    for (int k = 0; k < 4; k++)      // 分離のための小さな固体ロケット（上下に 4 組ずつ、2 本 1 組）
        for (int j = 0; j < 2; j++)
            for (int e = -1; e <= 1; e += 2) {
                const float a = PI / 2 * k + 0.10f * e, h0 = j ? 23.9f : 20.7f, q = R + 0.12f;
                mb.Tube({cosf(a) * q, sinf(a) * q, PsZ(h0)}, {cosf(a) * q, sinf(a) * q, PsZ(h0 + 1.15f)}, 0.11f, 14, red2, SM_PAINT);
                mb.Lathe({cosf(a) * q, sinf(a) * q, PsZ(h0 + 1.15f)}, {0, 0, -1}, {{0, 0.11f}, {0.25f, 0.02f}, {0.26f, 0}}, 14, red2, SM_PAINT);
            }
    for (float a : {IND_SE, IND_NW}) {
        StackText(mb, 0, 0, R + 0.012f, a, PsZ(30.1f), 0.66f, 0.85f, "PSLV", IND_INK, 0.10f);
        StackText(mb, 0, 0, R + 0.012f, a, PsZ(26.6f), 0.58f, 0.50f, "C25", IND_INK, 0.09f, true);
        mb.OBox({cosf(a + 0.8f) * (R + 0.05f), sinf(a + 0.8f) * (R + 0.05f), PsZ(28.1f)}, {cosf(a + 0.8f) * 0.06f, sinf(a + 0.8f) * 0.06f, 0}, {-sinf(a + 0.8f) * 0.08f, cosf(a + 0.8f) * 0.08f, 0}, {0, 0, 2.7f}, ring, SM_PAINT);
    }
    // 中: タンクの底とヴィカース
    mb.Revolve(0, 0, {{PsZ(25.3f), R - 0.04f}, {PsZ(24.7f), 1.1f}, {PsZ(24.4f), 0.5f}, {PsZ(24.35f), 0}}, 40, grey, SM_PAINT);
    for (int k = 0; k < 6; k++) { const float a = 2 * PI * k / 6; mb.Strut({cosf(a) * 1.2f, sinf(a) * 1.2f, PsZ(24.6f)}, {cosf(a) * 0.3f, sinf(a) * 0.3f, PsZ(21.9f)}, 0.04f, {60, 62, 66, 255}, SM_PAINT); }
    IndEngine(mb, 0, 0, PsZ(PSLV_PS2_EXIT), 0.86f, 2.3f, {112, 106, 102, 255});
}
inline void PslvPs3(ShipMeshBuilder& mb) {
    const Color casing = {74, 70, 66, 255}, grey = {150, 152, 158, 255};
    mb.Revolve(0, 0, {{PsZ(34.9f), 0.9f}, {PsZ(34.6f), 1.0f}, {PsZ(32.5f), 1.0f}, {PsZ(32.0f), 0.86f}, {PsZ(31.65f), 0.5f}, {PsZ(31.6f), 0.2f}}, 48, casing, SM_PAINT);
    for (float h : {34.5f, 32.6f}) IndRing(mb, 0, 0, PsZ(h), 0.04f, 1.0f, grey, 48);
    IndEngine(mb, 0, 0, PsZ(PSLV_PS3_EXIT), 0.62f, 1.35f, {98, 84, 76, 255});
    // 第 4 段をつなぐ円錐
    OpenLathe(mb, {0, 0, PsZ(34.6f)}, {0, 0, -1}, {{0, 1.02f}, {PSLV_SEP2 - 34.6f, 1.30f}, {PSLV_FAIR - 34.6f, 1.38f}}, 56, IND_RED, SM_PAINT);
}
inline void PslvPs4(ShipMeshBuilder& mb) {
    const Color pink = {206, 112, 126, 255}, yellow = {222, 208, 112, 255}, dred = {118, 26, 28, 255}, grey = {150, 152, 158, 255};
    // 底の輪と骨組み
    mb.Revolve(0, 0, {{PsZ(36.0f), 1.36f}, {PsZ(36.0f), 1.40f}, {PsZ(36.3f), 1.40f}, {PsZ(36.3f), 1.30f}, {PsZ(36.0f), 1.30f}, {PsZ(36.0f), 1.36f}}, 56, IND_RED, SM_PAINT);
    for (int k = 0; k < 16; k++) {
        const float a = 2 * PI * k / 16;
        mb.Strut({cosf(a) * 1.35f, sinf(a) * 1.35f, PsZ(36.25f)}, {cosf(a + PI / 16) * 0.98f, sinf(a + PI / 16) * 0.98f, PsZ(36.45f)}, 0.03f, IND_RED, SM_PAINT);
        mb.Strut({cosf(a) * 1.35f, sinf(a) * 1.35f, PsZ(36.25f)}, {cosf(a - PI / 16) * 0.98f, sinf(a - PI / 16) * 0.98f, PsZ(36.45f)}, 0.03f, IND_RED, SM_PAINT);
    }
    OpenLathe(mb, {0, 0, PsZ(36.4f)}, {0, 0, -1}, {{0, 1.0f}, {0.45f, 0.68f}}, 48, dred, SM_PAINT);
    // 2 つに仕切ったタンク
    mb.Revolve(0, 0, {{PsZ(37.6f), 0.672f}, {PsZ(36.8f), 0.672f}, {PsZ(36.5f), 0.5f}, {PsZ(36.35f), 0.2f}, {PsZ(36.33f), 0}}, 48, yellow, SM_PAINT);
    mb.Tube({0, 0, PsZ(38.4f)}, {0, 0, PsZ(37.6f)}, 0.672f, 48, pink, SM_PAINT);
    for (float h : {37.6f, 38.4f}) IndRing(mb, 0, 0, PsZ(h), 0.03f, 0.672f, grey, 48);
    // エンジン 2 基
    for (int e = -1; e <= 1; e += 2) {
        const float x = -sinf(IND_SE) * PSLV_PS4_X * e, y = cosf(IND_SE) * PSLV_PS4_X * e;
        IndEngine(mb, x, y, PsZ(PSLV_PS4_EXIT), 0.27f, 0.85f, {104, 98, 96, 255});
        mb.OBox({x, y, PsZ(36.85f)}, {0.12f, 0, 0}, {0, 0.12f, 0}, {0, 0, 0.10f}, grey, SM_METAL);
    }
    for (int k = 0; k < 6; k++) { const float a = 2 * PI * k / 6 + 0.3f; mb.OBox({cosf(a) * 0.82f, sinf(a) * 0.82f, PsZ(37.1f)}, {cosf(a) * 0.12f, sinf(a) * 0.12f, 0}, {-sinf(a) * 0.17f, cosf(a) * 0.17f, 0}, {0, 0, 0.16f}, k % 2 ? grey : Color{60, 60, 66, 255}, SM_PAINT); }
    // 探査機をのせる円錐（探査機の底の輪、z = 0.85 m、半径 0.47 m へ）
    mb.Revolve(0, 0, {{PsZ(38.4f), 0.69f}, {PsZ(39.25f), 0.50f}, {0.86f, 0.485f}, {0.86f, 0.44f}, {PsZ(39.1f), 0.46f}, {PsZ(38.4f), 0.62f}}, 48, dred, SM_PAINT);
}
