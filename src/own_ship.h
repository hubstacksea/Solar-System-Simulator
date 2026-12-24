// 自機の造形。架空の機体: 角ばった寸詰まりの胴と大きな風防、後ろにむき出しの大きな主エンジン、腕でつながった左右のエンジンブロック。
// 全長 約 23 m。座標は ship_model.h と同じ（-Z が前、+Y が上、m）。動く部品は別のメッシュにして、エンジンの選択に応じた姿勢
// （ShipPose）で組み立てる
#pragma once
#include "ship_model.h"

enum ShipPart { SP_BODY = 0, SP_BLOCK_R, SP_BLOCK_L, SP_WING_R, SP_WING_L, SP_SHUTTER, SP_PADDLE, SP_COWL_TOP, SP_COWL_BOTTOM, SP_COWL_SIDE, SP_BELL, SP_RING, SP_ARM, SP_COUNT };

const float SHIP_MAIN_Y = 0.25f;      // 主エンジンの中心の高さ
const float SHIP_TAIL_Z = 3.4f;       // 胴の後ろの端（ここから後ろは、開く外板と主エンジン）
const float SHIP_BLOCK_Y = -0.55f;    // 左右のブロックの中心の高さ

// 形の状態。どの値もなめらかに動かせる
struct ShipPose {
    float out;       // 左右のブロックの張り出し m
    float back;      // ブロックを後ろへずらす量 m
    float yaw;       // ブロックの後ろを外へ開く角度（度）
    float sweep;     // 小さな翼をたたむ角度（度）
    float shutter;   // 空気の取り入れ口の扉（0 閉、1 開）
    float paddle;    // ブロックのノズルの板の傾き（度。+ は閉じる向き）
    float cowl;      // 主エンジンを包む外板の開き（度）
    float bell;      // 主エンジンのノズルの伸び（0..1）
    float ring;      // 光る輪の出（0..1）
    float ringOut;   // 超光速での輪の広がり（0..1）
    float glow[4];   // 噴射の強さの割合: 小さな噴射口、ブロックのエンジン、主エンジン、光る輪
};
// 1〜3: 小さな噴射口だけ、4〜5: 左右のブロック、6: 主エンジン、7: 光る輪、8: 輪をさらに広げる
inline ShipPose ShipPoseOf(int engine) {
    if (engine < 3) return {0, 0, 0, 0, 0, 32, 0, 0, 0, 0, {1, 0, 0, 0}};
    if (engine < 5) return {1.7f, -0.6f, 0, 14, 1, -6, 0, 0, 0, 0, {0, 1, 0, 0}};
    if (engine == 5) return {0.2f, 1.2f, 0, 48, 0, 32, 9, 1, 0, 0, {0, 0, 1, 0}};
    if (engine == 6) return {0.9f, 0.6f, 5, 74, 0, 32, 34, 0, 1, 0, {0, 0, 0, 1}};
    return {2.4f, 1.2f, 11, 74, 0, 32, 52, 0, 1, 1, {0, 0, 0, 1}};
}

// 主エンジンのノズルの根元の z と、根元から z の所の内側の半径
const Vector2 SHIP_BELL[] = {{0, 0.72f}, {0.25f, 0.82f}, {0.6f, 1.12f}, {1.2f, 1.58f}, {2.0f, 1.98f}, {3.0f, 2.30f}, {4.2f, 2.52f}};
inline float ShipBellZ(const ShipPose& p) { return 5.2f + 2.6f * p.bell - 0.9f * p.ring; }
inline float ShipBellRadius(float z) {
    const int n = sizeof(SHIP_BELL) / sizeof(SHIP_BELL[0]);
    for (int i = 0; i + 1 < n; i++) if (z <= SHIP_BELL[i + 1].x) return Lerp(SHIP_BELL[i].y, SHIP_BELL[i + 1].y, (z - SHIP_BELL[i].x) / (SHIP_BELL[i + 1].x - SHIP_BELL[i].x));
    return SHIP_BELL[n - 1].y;
}

// 光る面の頂点の色: 赤の値で噴射口の組（ShipPose::glow の番号）を表す
inline Color ShipGlow(int group) { return {(unsigned char)(group * 85), 0, 0, 255}; }

// 角ばった断面: 上の面の半幅、横の半幅、上・肩・腰・下の高さ、下の面の半幅
struct ShipSect { float z, wt, w, top, s1, s2, bot, wb; };
inline std::array<Vector3, 8> ShipSectPts(const ShipSect& s) {
    return {{{s.wt, s.top, s.z}, {s.w, s.s1, s.z}, {s.w, s.s2, s.z}, {s.wb, s.bot, s.z}, {-s.wb, s.bot, s.z}, {-s.w, s.s2, s.z}, {-s.w, s.s1, s.z}, {-s.wt, s.top, s.z}}};
}
// 断面をつないだ、面ごとに平らな胴。f(z の区間の番号, 面の番号) が色。面: 0 右肩 1 右横 2 右腰 3 下 4 左腰 5 左横 6 左肩 7 上
template <class F> inline void ShipLoft(ShipMeshBuilder& mb, const std::vector<ShipSect>& st, F f, bool cap0, bool cap1, Color cap, ShipMat m = SM_PAINT) {
    for (size_t i = 0; i + 1 < st.size(); i++) {
        const auto a = ShipSectPts(st[i]), b = ShipSectPts(st[i + 1]);
        const Vector3 mid = {0, (st[i].s1 + st[i].s2 + st[i + 1].s1 + st[i + 1].s2) / 4, (st[i].z + st[i + 1].z) / 2};
        for (int k = 0; k < 8; k++) {
            const int k1 = (k + 1) % 8;
            const Vector3 c = Vector3Scale(Vector3Add(Vector3Add(a[k], a[k1]), Vector3Add(b[k], b[k1])), 0.25f);
            Vector3 out = Vector3Subtract(c, mid);
            if (st[i + 1].z - st[i].z < 0.5f && st[i + 1].w > st[i].w + 0.3f) out.z = -2;   // 段になった前向きの面
            Face4(mb, a[k], a[k1], b[k1], b[k], out, f((int)i, k), m);
        }
    }
    for (int e = 0; e < 2; e++) {
        if (!(e ? cap1 : cap0)) continue;
        const auto p = ShipSectPts(e ? st.back() : st.front());
        const Vector3 n = {0, 0, e ? 1.0f : -1.0f};
        for (int k = 0; k < 3; k++) Face4(mb, p[k], p[k + 1], p[6 - k], p[7 - k], n, cap, m);
    }
}
// 厚みのある平らな板（4 つの角と厚みの向き）
inline void ShipSlab(ShipMeshBuilder& mb, Vector3 a, Vector3 b, Vector3 c, Vector3 d, Vector3 n, float th, Color col, Color edge, ShipMat m = SM_PAINT) {
    n = Vector3Normalize(n);
    const Vector3 o = Vector3Scale(n, th / 2), q[4] = {a, b, c, d}, mid = Vector3Scale(Vector3Add(Vector3Add(a, b), Vector3Add(c, d)), 0.25f);
    Face4(mb, Vector3Add(a, o), Vector3Add(b, o), Vector3Add(c, o), Vector3Add(d, o), n, col, m);
    Face4(mb, Vector3Subtract(a, o), Vector3Subtract(b, o), Vector3Subtract(c, o), Vector3Subtract(d, o), Vector3Negate(n), col, m);
    for (int k = 0; k < 4; k++) {
        const Vector3 u = q[k], v = q[(k + 1) % 4];
        Face4(mb, Vector3Add(u, o), Vector3Add(v, o), Vector3Subtract(v, o), Vector3Subtract(u, o), Vector3Subtract(Vector3Scale(Vector3Add(u, v), 0.5f), mid), edge, m);
    }
}
inline void ShipBall(ShipMeshBuilder& mb, Vector3 c, float r, Color col, ShipMat m) {
    std::vector<Vector2> p;
    for (int i = 0; i <= 14; i++) p.push_back({-cosf(PI * i / 14) * r, std::max(0.0f, sinf(PI * i / 14) * r)});
    mb.Lathe(c, {0, 0, 1}, p, 24, col, m);
}

inline Mesh GenShipPart(int part) {
    ShipMeshBuilder mb;
    const Color white = {226, 229, 234, 255}, grey = {188, 193, 201, 255}, blue = {38, 82, 186, 255}, blue2 = {28, 60, 138, 255}, red = {205, 44, 40, 255};
    const Color gun = {74, 72, 74, 255}, gun2 = {104, 102, 104, 255}, dark = {30, 31, 35, 255}, steel = {148, 152, 160, 255}, glass = {120, 52, 14, 255};
    const float my = SHIP_MAIN_Y, zt = SHIP_TAIL_Z;
    // 胴の後ろの端の断面（外板の付け根もこの形）
    const ShipSect tail = {zt, 2.15f, 3.35f, 3.30f, 1.75f, -1.55f, -2.75f, 2.0f};
    switch (part) {
    case SP_BODY: {
        // ---- 機首（短く、くさび形）
        const std::vector<ShipSect> nose = {{-13.2f, 0.42f, 0.70f, -0.62f, -0.80f, -1.15f, -1.32f, 0.42f}, {-12.6f, 0.62f, 0.95f, -0.42f, -0.68f, -1.28f, -1.52f, 0.60f},
                                            {-10.2f, 0.92f, 1.42f, 0.10f, -0.30f, -1.42f, -1.85f, 0.88f}, {-7.6f, 1.12f, 1.78f, 0.62f, 0.10f, -1.48f, -2.05f, 1.05f}, {-4.9f, 1.35f, 2.05f, 1.25f, 0.50f, -1.50f, -2.20f, 1.25f}};
        ShipLoft(mb, nose, [&](int i, int k) { return i == 0 ? grey : (k == 3 || k == 2 || k == 4) ? grey : white; }, true, false, grey);
        // ---- 胴
        const std::vector<ShipSect> hull = {{-5.3f, 1.30f, 2.00f, 1.20f, 0.45f, -1.50f, -2.18f, 1.22f}, {-5.0f, 1.75f, 3.00f, 2.35f, 1.15f, -1.50f, -2.40f, 1.70f}, {-3.9f, 1.88f, 3.12f, 2.68f, 1.32f, -1.52f, -2.50f, 1.80f},
                                            {-0.6f, 2.10f, 3.32f, 3.22f, 1.68f, -1.55f, -2.70f, 1.98f}, {2.6f, 2.15f, 3.35f, 3.30f, 1.75f, -1.55f, -2.75f, 2.0f}, tail};
        ShipLoft(mb, hull, [&](int i, int k) { return i == 0 ? gun : i == 1 ? (k == 3 ? grey : blue) : i == 4 ? gun2 : k == 3 ? grey : white; }, false, true, dark);
        // ---- 風防（角ばった大きなもの）と枠
        {
            const std::vector<ShipSect> can = {{-11.2f, 0.30f, 0.62f, 0.02f, -0.06f, -0.4f, -0.5f, 0.3f}, {-9.4f, 0.55f, 1.00f, 1.42f, 0.55f, -0.1f, -0.2f, 0.5f}, {-7.3f, 0.66f, 1.14f, 2.12f, 1.05f, 0.1f, 0.0f, 0.6f}, {-5.1f, 0.72f, 1.18f, 2.42f, 1.30f, 0.3f, 0.2f, 0.6f}};
            ShipLoft(mb, can, [&](int, int) { return glass; }, false, false, glass, SM_GLASS);
            for (size_t i = 0; i < can.size(); i++) {
                auto p = ShipSectPts(can[i]);
                for (int k : {0, 6, 7}) mb.Strut(Vector3Scale(p[k], 1.0f), p[(k + 1) % 8], 0.055f, white, SM_PAINT);
                if (i + 1 < can.size()) { auto q = ShipSectPts(can[i + 1]); for (int k : {0, 7, 1, 6}) mb.Strut(p[k], q[k], k == 0 || k == 7 ? 0.05f : 0.075f, white, SM_PAINT); }
            }
            const std::vector<ShipSect> back = {{-5.15f, 0.85f, 1.32f, 2.52f, 1.35f, 0.6f, 0.4f, 0.8f}, {-4.5f, 0.95f, 1.45f, 2.95f, 1.8f, 0.8f, 0.6f, 0.9f}, {-2.6f, 0.9f, 1.40f, 3.12f, 2.2f, 1.2f, 1.0f, 0.9f}};
            ShipLoft(mb, back, [&](int, int) { return white; }, true, true, white);
        }
        // ---- 肩の空気取り（前向きの格子）
        for (int s = -1; s <= 1; s += 2) {
            for (int k = 0; k < 6; k++) mb.OBox({2.32f * s, 0.95f - 0.36f * k, -5.24f + (k > 0 ? 0.0f : 0.05f)}, {0.42f, 0, 0}, {0, 0.055f, 0.03f}, {0, 0, 0.10f}, steel, SM_METAL);
            // 胴の横の膨らみと、腕の付け根
            mb.OBox({3.40f * s, 0.10f, -0.9f}, {0.14f, 0, 0}, {0, 0.95f, 0}, {0, 0, 2.2f}, grey, SM_PAINT);
            mb.OBox({3.52f * s, -0.55f, 0.2f}, {0.16f, 0, 0}, {0, 0.62f, 0}, {0, 0, 1.35f}, gun, SM_METAL);
            for (float z : {-0.55f, 0.95f}) ShipBall(mb, {3.62f * s, -0.55f, z}, 0.42f, steel, SM_METAL);
            // 胴の上の細長い放熱板と、青い線
            for (int k = 0; k < 5; k++) mb.OBox({1.55f * s, 3.05f + 0.022f * k, -1.7f + 0.32f * k}, {0.34f, 0, 0}, {0, 0.05f, 0.03f}, {0, 0, 0.07f}, gun, SM_METAL);
            Face4(mb, {0.95f * s, 3.255f, 0.6f}, {1.30f * s, 3.255f, 0.6f}, {1.30f * s, 3.317f, 2.55f}, {0.95f * s, 3.317f, 2.55f}, {0, 1, 0}, blue, SM_PAINT);
            // 前の車輪の扉の代わりに、機首の両脇の小さな姿勢制御の口
            for (int k = 0; k < 2; k++) mb.Disc({(1.46f + 0.10f * k) * s, -0.75f, -9.9f + 0.5f * k}, {(float)s, 0.12f, -0.12f}, 0.11f, 14, dark, SM_METAL);
        }
        mb.OBox({0, 3.32f, 0.6f}, {0.42f, 0, 0}, {0, 0.05f, 0}, {0, 0, 0.75f}, red, SM_PAINT);
        ShipBall(mb, {0, 3.14f, -3.4f}, 0.16f, red, SM_NAVLIGHT);
        // ---- 腹の竜骨
        ShipLoft(mb, {{-6.4f, 0.3f, 0.45f, -2.0f, -2.05f, -2.2f, -2.25f, 0.2f}, {-3.6f, 0.8f, 1.15f, -2.2f, -2.4f, -2.75f, -3.0f, 0.7f}, {2.4f, 0.9f, 1.25f, -2.4f, -2.6f, -3.0f, -3.25f, 0.75f}, {3.3f, 0.9f, 1.25f, -2.4f, -2.6f, -2.9f, -3.0f, 0.75f}},
                 [&](int i, int k) { return i == 1 && k == 3 ? blue : grey; }, true, true, gun);
        // ---- 主エンジンのまわりの機械（外板の間から見える）
        mb.Revolve(0, my, {{zt - 0.05f, 2.55f}, {zt + 0.35f, 2.45f}, {zt + 0.4f, 1.5f}, {zt + 1.3f, 1.25f}, {zt + 1.35f, 0.9f}}, 40, gun, SM_METAL);
        for (int k = 0; k < 8; k++) {
            const float a = 2 * PI * (k + 0.5f) / 8, x = cosf(a), y = sinf(a);
            if (k % 2) mb.Tube({x * 2.0f, my + y * 2.0f, zt + 0.2f}, {x * 1.85f, my + y * 1.85f, zt + 2.0f}, 0.42f, 20, gun2, SM_METAL);
            else ShipBall(mb, {x * 1.95f, my + y * 1.95f, zt + 1.0f}, 0.60f, steel, SM_METAL);
            mb.Tube({x * 2.3f, my + y * 2.3f, zt + 0.2f}, {x * 1.35f, my + y * 1.35f, zt + 2.6f}, 0.10f, 12, k % 2 ? Color{170, 120, 70, 255} : steel, SM_METAL);
            const float b = a + PI / 8;
            mb.Strut({cosf(b) * 2.4f, my + sinf(b) * 2.4f, zt + 0.3f}, {cosf(b) * 1.3f, my + sinf(b) * 1.3f, zt + 2.3f}, 0.07f, steel, SM_METAL);
        }
        break;
    }
    case SP_BLOCK_R:
    case SP_BLOCK_L: {   // 左右のエンジンブロック。原点は腕の付く高さと前後の位置、内側の面が x = 0、外が +s
        const float s = part == SP_BLOCK_R ? 1.0f : -1.0f;
        const size_t at = mb.Count();
        const float cx = 1.45f;   // ブロックの中心
        const std::vector<ShipSect> st = {{-6.2f, 0.80f, 1.15f, 0.95f, 0.65f, -0.75f, -1.05f, 0.80f}, {-5.6f, 0.92f, 1.30f, 1.20f, 0.85f, -0.95f, -1.30f, 0.92f}, {-3.0f, 1.00f, 1.45f, 1.62f, 1.10f, -1.20f, -1.62f, 1.00f}, {-2.6f, 1.00f, 1.45f, 1.62f, 1.10f, -1.20f, -1.62f, 1.00f},
                                         {3.2f, 1.00f, 1.45f, 1.62f, 1.10f, -1.20f, -1.62f, 1.00f}, {3.5f, 0.92f, 1.36f, 1.52f, 1.02f, -1.12f, -1.52f, 0.92f}, {4.1f, 0.92f, 1.36f, 1.52f, 1.02f, -1.12f, -1.52f, 0.92f}, {4.4f, 1.02f, 1.48f, 1.66f, 1.12f, -1.22f, -1.66f, 1.02f}, {6.0f, 0.95f, 1.36f, 1.45f, 0.98f, -1.08f, -1.45f, 0.95f}};
        ShipLoft(mb, st, [&](int i, int k) { return i == 0 ? grey : i == 2 ? blue : i == 5 || i == 4 || i == 6 ? gun2 : i == 7 ? blue : k == 3 ? grey : white; }, false, false, dark);
        // 取り入れ口: 縁の内側、奥の羽根
        ShipLoft(mb, {{-6.2f, 0.80f, 1.15f, 0.95f, 0.65f, -0.75f, -1.05f, 0.80f}, {-6.22f, 0.70f, 1.02f, 0.82f, 0.56f, -0.66f, -0.92f, 0.70f}}, [&](int, int) { return steel; }, false, false, dark, SM_METAL);
        ShipLoft(mb, {{-5.0f, 0.70f, 1.02f, 0.82f, 0.56f, -0.66f, -0.92f, 0.70f}, {-4.9f, 0.70f, 1.02f, 0.82f, 0.56f, -0.66f, -0.92f, 0.70f}}, [&](int, int) { return dark; }, true, false, dark, SM_METAL);
        for (int k = 0; k < 14; k++) { const float a = 2 * PI * k / 14; mb.OBox({cosf(a) * 0.42f, -0.05f + sinf(a) * 0.42f, -5.1f}, {cosf(a) * 0.34f, sinf(a) * 0.34f, 0}, {-sinf(a) * 0.055f, cosf(a) * 0.055f, 0.06f}, {0, 0, 0.02f}, steel, SM_METAL); }
        // 四角いノズルの中
        ShipLoft(mb, {{6.0f, 0.95f, 1.36f, 1.45f, 0.98f, -1.08f, -1.45f, 0.95f}, {6.02f, 0.85f, 1.18f, 1.18f, 0.9f, -1.0f, -1.18f, 0.85f}, {4.6f, 0.7f, 0.95f, 0.85f, 0.7f, -0.8f, -0.95f, 0.7f}}, [&](int, int) { return dark; }, false, false, dark, SM_METAL);
        Face4(mb, {-0.95f, -0.95f, 4.62f}, {0.95f, -0.95f, 4.62f}, {0.95f, 0.85f, 4.62f}, {-0.95f, 0.85f, 4.62f}, {0, 0, 1}, ShipGlow(1), SM_ENGINE);
        for (int e = -1; e <= 1; e += 2) mb.OBox({1.27f * e, 0, 6.5f}, {0.07f, 0, 0}, {0, 0.92f, 0}, {0, 0, 0.62f}, gun, SM_METAL);   // ノズルの横の板
        // 外側の小さな噴射口 2 つ
        for (int e = -1; e <= 1; e += 2) {
            const float y = 1.0f * e, x = 1.52f;
            mb.Revolve(x, y, {{2.4f, 0.02f}, {3.0f, 0.26f}, {4.6f, 0.34f}, {5.6f, 0.34f}}, 24, grey, SM_PAINT);
            OpenLathe(mb, {x, y, 5.55f}, {0, 0, 1}, {{0, 0.20f}, {0.25f, 0.26f}, {0.75f, 0.42f}}, 28, gun, SM_METAL);
            mb.Disc({x, y, 5.62f}, {0, 0, 1}, 0.22f, 18, ShipGlow(0), SM_ENGINE);
        }
        // 側面の板と目印、下の短いひれ
        mb.OBox({1.47f, -0.05f, 0.4f}, {0.03f, 0, 0}, {0, 0.72f, 0}, {0, 0, 1.5f}, grey, SM_PAINT);
        for (int k = 0; k < 4; k++) mb.OBox({1.49f, 0.42f - 0.28f * k, 2.55f}, {0.04f, 0, 0}, {0, 0.05f, 0}, {0, 0, 0.42f}, gun, SM_METAL);
        // 上の大きなひれ（青）と、下のひれ
        auto fin = [&](float dir, float h, Color c) {
            const float y0 = dir > 0 ? 1.55f : -1.55f, lean = 0.34f;
            const Vector3 a = {0.45f, y0, 1.0f}, b = {0.45f, y0, 5.6f}, c1 = {0.45f + lean * h, y0 + dir * h, 7.0f}, d = {0.45f + lean * h, y0 + dir * h, 5.0f};
            ShipSlab(mb, a, b, c1, d, {1, -dir * lean, 0}, 0.30f, c, blue2);
            const Vector3 e0 = Vector3Lerp(a, d, 0.80f), e1 = Vector3Lerp(b, c1, 0.80f), o = {0.02f, 0, 0};
            ShipSlab(mb, Vector3Add(e0, o), Vector3Add(e1, o), Vector3Lerp(b, c1, 0.93f), Vector3Lerp(a, d, 0.93f), {1, -dir * lean, 0}, 0.34f, white, white);
        };
        fin(1, 3.1f, blue);
        fin(-1, 1.5f, blue);
        mb.Shift(at, {cx, 0, 0});
        // 腕の受け（内側）
        mb.OBox({0.0f, 0, 0.2f}, {0.12f, 0, 0}, {0, 0.60f, 0}, {0, 0, 1.3f}, gun, SM_METAL);
        for (float z : {-0.55f, 0.95f}) ShipBall(mb, {-0.10f, 0, z}, 0.38f, steel, SM_METAL);
        if (s < 0) mb.MirrorX(at);
        break;
    }
    case SP_WING_R:
    case SP_WING_L: {   // 小さな翼。原点は付け根の軸
        const float s = part == SP_WING_R ? 1.0f : -1.0f;
        const size_t at = mb.Count();
        ShipSlab(mb, {-0.5f, 0, -2.0f}, {-0.5f, 0, 2.0f}, {3.4f, -0.12f, 2.3f}, {3.4f, -0.12f, 0.9f}, {0, 1, 0}, 0.26f, white, grey);
        ShipSlab(mb, {-0.5f, 0, -2.25f}, {-0.5f, 0, -1.3f}, {3.45f, -0.12f, 1.3f}, {3.45f, -0.12f, 0.7f}, {0, 1, 0}, 0.31f, blue, blue2);
        ShipSlab(mb, {3.45f, -0.95f, 1.3f}, {3.45f, -0.95f, 2.9f}, {3.45f, 0.75f, 2.9f}, {3.45f, 0.75f, 1.1f}, {1, 0, 0}, 0.16f, white, blue);
        const Color nav = s < 0 ? Color{255, 40, 30, 255} : Color{40, 255, 90, 255};
        ShipBall(mb, {3.45f, -0.1f, 1.0f}, 0.15f, nav, SM_NAVLIGHT);
        if (s < 0) mb.MirrorX(at);
        break;
    }
    case SP_SHUTTER:   // 取り入れ口の扉の上半分（下は上下を返して使う）。閉じた時に下の縁が中央
        ShipSlab(mb, {-0.98f, 0.0f, 0}, {0.98f, 0.0f, 0}, {0.72f, 0.86f, 0.05f}, {-0.72f, 0.86f, 0.05f}, {0, 0, 1}, 0.10f, blue, blue2);
        for (int k = 0; k < 2; k++) mb.OBox({0, 0.24f + 0.30f * k, -0.07f}, {0.66f - 0.08f * k, 0, 0}, {0, 0.05f, 0}, {0, 0, 0.03f}, white, SM_PAINT);
        break;
    case SP_PADDLE:   // ノズルの上の板（下は上下を返して使う）。原点はちょうつがい、+Z へ伸びる
        ShipSlab(mb, {-1.16f, 0, 0}, {1.16f, 0, 0}, {1.05f, 0, 1.75f}, {-1.05f, 0, 1.75f}, {0, 1, 0}, 0.16f, gun2, steel, SM_METAL);
        for (int k = -1; k <= 1; k++) mb.OBox({0.62f * k, 0.12f, 0.8f}, {0.06f, 0, 0}, {0, 0.05f, 0}, {0, 0, 0.72f}, steel, SM_METAL);
        ShipSlab(mb, {-1.08f, 0.02f, 1.35f}, {1.08f, 0.02f, 1.35f}, {1.06f, 0.02f, 1.62f}, {-1.06f, 0.02f, 1.62f}, {0, 1, 0}, 0.19f, blue, blue2);
        break;
    case SP_COWL_TOP:
    case SP_COWL_BOTTOM: {   // 主エンジンを包む上・下の外板（平らな面と両側の斜めの面）。原点は付け根のちょうつがい
        const bool up = part == SP_COWL_TOP;
        const float L = up ? 5.0f : 4.2f, y0 = up ? tail.top : tail.bot, w = up ? tail.wt : tail.wb, sh = (up ? tail.s1 : tail.s2) - y0, d = up ? 1.0f : -1.0f;
        const float w1 = w * 0.86f, wo = tail.w * 0.90f, dy = -0.22f * d;
        const Vector3 a = {-w, 0, 0.04f}, b = {w, 0, 0.04f}, c = {w1, dy, L}, e = {-w1, dy, L};
        ShipSlab(mb, a, b, c, e, {0, d, 0}, 0.16f, up ? white : grey, gun);
        for (int s = -1; s <= 1; s += 2) {
            const float f = (float)s;
            ShipSlab(mb, {w * f, 0, 0.04f}, {tail.w * f, sh, 0.04f}, {wo * f, sh * 0.96f + dy, L - 2.1f}, {w1 * f, dy, L}, {f * 0.8f, d * 0.6f, 0}, 0.16f, up ? white : grey, gun);
            mb.OBox({w * 0.45f * f, d * 0.12f + dy * 0.5f, L * 0.45f}, {0.20f, 0, 0}, {0, 0.06f, 0}, {0, dy * 0.38f, L * 0.36f}, up ? blue : gun, SM_PAINT);
            mb.Tube({w * 0.7f * f, -0.35f * d, 0.1f}, {w * 0.6f * f, -0.25f * d + dy, L * 0.55f}, 0.09f, 12, steel, SM_METAL);   // 板を動かす棒
        }
        break;
    }
    case SP_COWL_SIDE: {   // 横の外板（右。左は左右を返した行列で使う）
        const float L = 2.7f, y1 = tail.s1 - 0.08f, y0 = tail.s2 + 0.08f;
        ShipSlab(mb, {0, y0, 0.04f}, {0, y1, 0.04f}, {-0.26f, y1 * 0.80f, L}, {-0.26f, y0 * 0.80f, L}, {1, 0, 0}, 0.16f, white, gun);
        mb.OBox({0.02f, 0.1f, 1.2f}, {0.07f, 0, 0}, {0, 0.55f, 0}, {-0.09f, 0, 0.75f}, blue, SM_PAINT);
        break;
    }
    case SP_BELL: {   // 主エンジンの大きなノズル。原点は根元
        const std::vector<Vector2> p(std::begin(SHIP_BELL), std::end(SHIP_BELL));
        auto rad = [](float z) { return ShipBellRadius(z); };
        OpenLathe(mb, {0, 0, 0}, {0, 0, 1}, p, 72, gun2, SM_METAL);
        for (float z : {0.9f, 1.5f, 2.1f, 2.7f, 3.3f}) mb.Revolve(0, 0, {{z - 0.05f, rad(z - 0.05f)}, {z, rad(z) + 0.08f}, {z + 0.05f, rad(z + 0.05f) + 0.01f}}, 72, steel, SM_METAL);
        mb.Revolve(0, 0, {{3.75f, rad(3.75f)}, {3.78f, 2.62f}, {4.24f, 2.68f}, {4.26f, 2.52f}, {4.0f, 2.46f}}, 72, gun, SM_METAL);
        for (int k = 0; k < 24; k++) {   // 内側の縦の筋と、外の冷却の管
            const float a = 2 * PI * k / 24, x = cosf(a), y = sinf(a);
            for (int i = 1; i + 1 < (int)p.size(); i++) mb.Strut({x * (p[i].y - 0.03f), y * (p[i].y - 0.03f), p[i].x}, {x * (p[i + 1].y - 0.03f), y * (p[i + 1].y - 0.03f), p[i + 1].x}, 0.035f, gun, SM_METAL);
        }
        mb.Revolve(0, 0, {{-1.6f, 0.02f}, {-1.55f, 0.75f}, {-0.6f, 0.80f}, {-0.1f, 0.66f}, {0.05f, 0.72f}}, 36, gun, SM_METAL);   // 燃焼室
        mb.Disc({0, 0, 0.12f}, {0, 0, 1}, 0.74f, 40, ShipGlow(2), SM_ENGINE);
        break;
    }
    case SP_RING: {   // 光る輪と、それを包む外の枠（中心の半径 1.8 m。大きさを変えて使う）
        const int M = 72, N = 14;
        std::vector<std::vector<Vector3>> T;
        for (int i = 0; i <= N; i++) {
            std::vector<Vector3> row;
            for (int k = 0; k < M; k++) { const float a = 2 * PI * k / M, b = 2 * PI * i / N, q = 1.8f + 0.13f * cosf(b); row.push_back({cosf(a) * q, sinf(a) * q, -0.13f * sinf(b)}); }
            T.push_back(row);
        }
        mb.Grid(T, true, std::vector<std::vector<Color>>(N + 1, std::vector<Color>(M, ShipGlow(3))), SM_ENGINE);
        for (int k = 0; k < 12; k++) {
            const float a = 2 * PI * k / 12, x = cosf(a), y = sinf(a);
            mb.OBox({x * 1.99f, y * 1.99f, 0}, {x * 0.10f, y * 0.10f, 0}, {-y * 0.22f, x * 0.22f, 0}, {0, 0, 0.22f}, k % 3 ? steel : blue, k % 3 ? SM_METAL : SM_PAINT);
        }
        break;
    }
    case SP_ARM: mb.Tube({0, 0, 0}, {0, 0, 1}, 1.0f, 20, steel, SM_METAL); break;   // 太さと長さを変えて使う棒
    }
    return mb.Build();
}

// 姿勢から、描く部品と置き方（機体の座標へ）を並べる
struct ShipPiece { int part; Matrix m; };
// 光る輪の z（x）と大きさ（y）。ノズルの中を通る間は内側に収まる大きさで、出てから広がる
inline Vector2 ShipRing(const ShipPose& p, int k) {
    const float z = 0.3f + (3.7f + 1.5f * k) * p.ring + 0.5f * k * p.ringOut;   // ノズルの根元から
    const float room = (ShipBellRadius(z) - 0.14f) / 2.09f + 1.2f * std::max(0.0f, z - 4.4f);
    return {ShipBellZ(p) + z, std::min(room, 0.85f + 0.12f * p.ring + (0.18f + 0.42f * k) * p.ringOut)};
}
// 左右のブロックの置き方
inline Matrix ShipBlockMatrix(const ShipPose& p, float s) {
    return MatrixMultiply(MatrixRotateY(s * p.yaw * DEG2RAD), MatrixTranslate(s * (4.15f + p.out), SHIP_BLOCK_Y, 0.3f + p.back));
}
inline Matrix ShipRod(Vector3 a, Vector3 b, float r) {
    const Vector3 d = Vector3Subtract(b, a);
    const Quaternion q = QuaternionFromVector3ToVector3({0, 0, 1}, Vector3Normalize(d));
    return MatrixMultiply(MatrixMultiply(MatrixScale(r, r, Vector3Length(d)), QuaternionToMatrix(q)), MatrixTranslate(a.x, a.y, a.z));
}
inline void ShipAssemble(const ShipPose& p, std::vector<ShipPiece>& out) {
    out.clear();
    auto T = [](float x, float y, float z) { return MatrixTranslate(x, y, z); };
    const Matrix flipY = MatrixRotateZ(PI);
    out.push_back({SP_BODY, MatrixIdentity()});
    for (int side = -1; side <= 1; side += 2) {
        const float s = (float)side, cx = 1.45f * s;
        const Matrix B = ShipBlockMatrix(p, s);
        auto put = [&](int part, Matrix m) { out.push_back({part, MatrixMultiply(m, B)}); };
        put(side > 0 ? SP_BLOCK_R : SP_BLOCK_L, MatrixIdentity());
        put(side > 0 ? SP_WING_R : SP_WING_L, MatrixMultiply(MatrixRotateY(-s * p.sweep * DEG2RAD), T(2.95f * s, 0.0f, 0.2f)));
        // 扉は上下へ開いて、縁の外へ倒れる
        const Matrix door = MatrixMultiply(MatrixMultiply(T(0, -0.86f, 0), MatrixRotateX(-112 * DEG2RAD * p.shutter)), T(0, 0.86f, 0));
        put(SP_SHUTTER, MatrixMultiply(door, T(cx, -0.05f, -6.28f)));
        put(SP_SHUTTER, MatrixMultiply(MatrixMultiply(door, flipY), T(cx, -0.05f, -6.28f)));
        const Matrix pad = MatrixMultiply(MatrixRotateX(p.paddle * DEG2RAD), T(0, 1.18f, 5.95f));
        put(SP_PADDLE, MatrixMultiply(pad, T(cx, 0, 0)));
        put(SP_PADDLE, MatrixMultiply(MatrixMultiply(pad, flipY), T(cx, 0, 0)));
        for (float z : {-0.55f, 0.95f}) out.push_back({SP_ARM, ShipRod({3.62f * s, SHIP_BLOCK_Y, z}, Vector3Transform({-0.10f * s, 0, z}, B), 0.20f)});
        const Matrix sideCowl = MatrixMultiply(MatrixRotateY(p.cowl * DEG2RAD), T(3.35f, 0, SHIP_TAIL_Z));
        out.push_back({SP_COWL_SIDE, side > 0 ? sideCowl : MatrixMultiply(MatrixMultiply(MatrixMultiply(MatrixRotateZ(PI), T(0, 0.2f, 0)), MatrixRotateY(-p.cowl * DEG2RAD)), T(-3.35f, 0, SHIP_TAIL_Z))});
    }
    out.push_back({SP_COWL_TOP, MatrixMultiply(MatrixRotateX(-p.cowl * DEG2RAD), T(0, 3.30f, SHIP_TAIL_Z))});
    out.push_back({SP_COWL_BOTTOM, MatrixMultiply(MatrixRotateX(p.cowl * DEG2RAD), T(0, -2.75f, SHIP_TAIL_Z))});
    out.push_back({SP_BELL, T(0, SHIP_MAIN_Y, ShipBellZ(p))});
    if (p.ring > 0.01f)
        for (int k = 0; k < 3; k++) {   // 輪 3 つ: 光速では筒の並び、超光速では後ろほど大きく広がる
            const Vector2 c = ShipRing(p, k), b = k ? ShipRing(p, k - 1) : Vector2{ShipBellZ(p) + 0.45f, 0.38f};
            out.push_back({SP_RING, MatrixMultiply(MatrixScale(c.y, c.y, 1 + 0.5f * (c.y - 1)), T(0, SHIP_MAIN_Y, c.x))});
            for (int j = 0; j < 3; j++) {
                const float a = PI / 2 + 2 * PI * j / 3, x = cosf(a) * 1.99f, y = sinf(a) * 1.99f;
                out.push_back({SP_ARM, ShipRod({x * b.y, SHIP_MAIN_Y + y * b.y, b.x}, {x * c.y, SHIP_MAIN_Y + y * c.y, c.x}, 0.10f)});
            }
        }
}
