// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
#pragma once
// サティシュ・ダワン宇宙センター（インドのシュリーハリコータ島）の 2 つの射点。launch_site.h から取り込む。
// 塔・避雷塔・建物の場所は OpenStreetMap（© OpenStreetMap contributors、ODbL）から。大きさは公表値（第2射点の移動発射台 19.5 m 四方・
// 高さ 8.6 m、アンビリカルタワー 70 m、避雷塔 120 m、第1射点の整備塔 76 m）。色、骨組み、床、配管、炎の溝の形は写真を見て推定
struct PadTurned {   // 縦の軸で回した座標: u は a の向き、v はその右
    Vector3 o, f, r;
    PadTurned(Vector3 at, float fx, float fz) : o(at) { const float l = sqrtf(fx * fx + fz * fz); f = {fx / l, 0, fz / l}; r = {-f.z, 0, f.x}; }
    Vector3 P(float u, float y, float v) const { return {o.x + f.x * u + r.x * v, o.y + y, o.z + f.z * u + r.z * v}; }
    void Box(PadMeshBuilder& mb, float u0, float u1, float y0, float y1, float v0, float v1, Color c, PadMat m = PDM_PAINT) const {
        mb.OBox(P((u0 + u1) / 2, (y0 + y1) / 2, (v0 + v1) / 2), Vector3Scale(f, (u1 - u0) / 2), {0, (y1 - y0) / 2, 0}, Vector3Scale(r, (v1 - v0) / 2), c, m);
    }
    void Slab(PadMeshBuilder& mb, float u0, float u1, float v0, float v1, float y, Color c) const {
        mb.Quad(P(u0, y, v0), P(u0, y, v1), P(u1, y, v1), P(u1, y, v0), c, PDM_CONCRETE);
    }
    void Rail(PadMeshBuilder& mb, float u0, float u1, float y, float v0, float v1, Color c) const { mb.Rail({P(u0, y, v0), P(u1, y, v0), P(u1, y, v1), P(u0, y, v1), P(u0, y, v0)}, c); }
};
// 床のある骨組みの塔（半分の幅 hu・hv、階の高さ step）
inline void PadFrameTower(PadMeshBuilder& mb, const PadTurned& T, float hu, float hv, float H, float step, float post, Color frame, Color floor, bool open) {
    const float C[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    const int n = (int)(H / step + 0.5f);
    for (const auto& c : C) mb.Strut(T.P(c[0] * hu, 0, c[1] * hv), T.P(c[0] * hu, H, c[1] * hv), post, frame);
    for (int k = 0; k < n; k++) {
        const float a = H * k / n, b = H * (k + 1) / n;
        for (int s = 0; s < 4; s++) {
            const float *p = C[s], *q = C[(s + 1) % 4];
            mb.Strut(T.P(p[0] * hu, b, p[1] * hv), T.P(q[0] * hu, b, q[1] * hv), post * 0.7f, frame);
            if (open && s == 1) continue;   // ロケットの側は筋交いなし
            const float mu = (p[0] + q[0]) / 2 * hu, mv = (p[1] + q[1]) / 2 * hv;
            mb.Strut(T.P(p[0] * hu, a, p[1] * hv), T.P(mu, b, mv), post * 0.45f, frame);
            mb.Strut(T.P(q[0] * hu, a, q[1] * hv), T.P(mu, b, mv), post * 0.45f, frame);
        }
        T.Box(mb, -hu, hu, b - 0.08f, b + 0.08f, -hv, hv, floor);
        T.Rail(mb, -hu - 0.3f, hu + 0.3f, b, -hv - 0.3f, hv + 0.3f, frame);
        const float e = k % 2 ? 1.0f : -1.0f;      // 階段
        mb.Strut(T.P(-hu * 0.75f, a, -e * hv * 0.7f), T.P(-hu * 0.75f, b, e * hv * 0.7f), 0.5f, floor);
    }
}
inline void PadLampMast(PadMeshBuilder& mb, float x, float z, float h) {
    mb.Cyl({x, 0, z}, {x, h, z}, 0.34f, 0.18f, 8, {186, 188, 186, 255});
    mb.Box(x - 1.5f, x + 1.5f, h, h + 1.5f, z - 0.4f, z + 0.4f, {255, 246, 226, 255}, PDM_LAMP);
}
inline void PadMast120(PadMeshBuilder& mb, float x, float z) {
    mb.Box(x - 9, x + 9, 0, 0.5f, z - 9, z + 9, {176, 172, 160, 255}, PDM_CONCRETE);
    PadLattice(mb, {x, 0.5f, z}, 112, 8.0f, 1.1f, 20, 0.62f, WHITE, 9);
    mb.Cyl({x, 112, z}, {x, 120, z}, 0.18f, 0.05f, 6, {198, 62, 44, 255});
    for (float y : {40.0f, 76.0f, 112.0f}) { const float w = y < 50 ? 4.9f : y < 90 ? 2.9f : 1.7f; mb.Rail({{x - w, y, z - w}, {x + w, y, z - w}, {x + w, y, z + w}, {x - w, y, z + w}, {x - w, y, z - w}}, {226, 226, 220, 255}); }
}
// 機体へ渡るホース（塔の場所 at からロケットの軸へ、先は軸から r の所）: 離昇で外れて垂れる
inline void PadHose(PadMeshBuilder& mb, PadSite* site, Vector3 at, float r, float drop, float sag, float thick, Color c) {
    const float len = sqrtf(at.x * at.x + at.z * at.z) - r;
    for (int k = 0; k < 14; k++) {
        auto P = [&](float t) { return Vector3{0, -drop * t - sag * 4 * t * (1 - t), len * t}; };
        mb.Cyl(P(k / 14.0f), P((k + 1) / 14.0f), thick, thick, 8, c);
    }
    const float a = atan2f(-at.x, -at.z);
    site->parts.push_back({mb.Take(), at, a, a, 0, 1, -1.15f, 0.0f, 1.9f});
}
// 炎の溝の口: 中心から u0〜u1、幅の半分 w
inline void PadTrenchMouth(PadMeshBuilder& mb, const PadTurned& T, float u0, float u1, float w) {
    const Color wall = {168, 160, 146, 255}, dark = {52, 46, 42, 255};
    T.Slab(mb, u0, u1, -w, w, 0.09f, dark);
    for (int s = -1; s <= 1; s += 2) T.Box(mb, u0, u1, 0, 1.3f, s > 0 ? w : -w - 1.1f, s > 0 ? w + 1.1f : -w, wall, PDM_CONCRETE);
    T.Box(mb, u0 - 1.1f, u0, 0, 1.3f, -w - 1.1f, w + 1.1f, wall, PDM_CONCRETE);
}

// 第2射点（LVM3）。vx, vy, vz: 組立棟
inline void GenSriharikota2(PadMeshBuilder& mb, PadSite* site, float vx, float vy, float vz) {
    const Color conc = {184, 178, 164, 255}, white = {226, 228, 224, 255}, frame = {150, 164, 150, 255}, floor = {128, 134, 128, 255}, yellow = {222, 176, 52, 255}, red = {184, 52, 40, 255},
                blue = {52, 92, 150, 255}, steel = {168, 170, 168, 255}, dark = {48, 50, 54, 255}, silver = {198, 202, 206, 255};
    PadGround(mb, 0.16f, {112, 116, 70, 255});
    site->ground = mb.Take();
    const PadTurned NE({0, 0, 0}, 1, -1), SW({0, 0, 0}, -1, 1), NW({-10.5f, 0, -9.5f}, 10.5f, 9.5f);
    NE.Slab(mb, -58, 58, -44, 44, 0.02f, conc);
    // 移動発射台のレール（組立棟は南西）
    SW.Slab(mb, 58, 176, -17, 17, 0.02f, conc);
    for (int s = -1; s <= 1; s += 2) SW.Slab(mb, 6, 176, s * 11.5f - 1.4f, s * 11.5f + 1.4f, 0.06f, {146, 142, 132, 255});
    PadTrenchMouth(mb, NE, 27, 52, 6.5f);
    PadTrenchMouth(mb, SW, 27, 52, 6.5f);
    for (Vector2 p : {Vector2{62.6f, -1}, {0, 62.5f}, {-13.5f, -77.5f}, {-76, -13.5f}}) PadMast120(mb, p.x, p.y);
    // 避雷塔の間の線
    const Vector2 M[4] = {{62.6f, -1}, {0, 62.5f}, {-76, -13.5f}, {-13.5f, -77.5f}};
    for (int k = 0; k < 4; k++)
        for (int j = 0; j < 12; j++) {
            auto W = [&](float t) { const Vector2 a = M[k], b = M[(k + 1) % 4]; return Vector3{a.x + (b.x - a.x) * t, 119.0f - 5 * 4 * t * (1 - t), a.y + (b.y - a.y) * t}; };
            mb.Strut(W(j / 12.0f), W((j + 1) / 12.0f), 0.09f, steel);
        }
    // 給水塔 91 m
    mb.Cyl({121.5f, 0, -103.5f}, {121.5f, 74, -103.5f}, 4.6f, 3.6f, 28, {214, 212, 202, 255}, PDM_CONCRETE);
    mb.Cyl({121.5f, 74, -103.5f}, {121.5f, 81, -103.5f}, 3.6f, 10.5f, 32, {214, 212, 202, 255}, PDM_CONCRETE);
    mb.Cyl({121.5f, 81, -103.5f}, {121.5f, 88, -103.5f}, 10.5f, 10.5f, 32, white, PDM_CONCRETE);
    mb.Cyl({121.5f, 88, -103.5f}, {121.5f, 91, -103.5f}, 10.5f, 1.0f, 32, white, PDM_CONCRETE);
    // 建物とタンク
    struct Hut { float x, z, w, d, h; };
    for (const Hut& b : {Hut{-72, -69, 9, 6, 6}, {-106, -31, 7, 8, 7}, {-97, -96, 10, 5, 8}, {-151, 76, 9, 9, 6}}) {
        mb.Box(b.x - b.w, b.x + b.w, 0, b.h, b.z - b.d, b.z + b.d, {216, 210, 194, 255}, PDM_CONCRETE);
        mb.Box(b.x - b.w - 0.3f, b.x + b.w + 0.3f, b.h, b.h + 0.4f, b.z - b.d - 0.3f, b.z + b.d + 0.3f, {184, 180, 168, 255});
        for (int k = 0; k < 4; k++) mb.Box(b.x - b.w + 1.5f + 4 * k, b.x - b.w + 3.5f + 4 * k, 1.5f, 4, b.z + b.d, b.z + b.d + 0.08f, dark);
    }
    for (int k = 0; k < 4; k++) {
        const float x = -46.0f - 5.2f * k, z = -52.0f + 3.0f * k;
        mb.Cyl({x, 0.6f, z}, {x, 10, z}, 1.8f, 1.8f, 20, silver, PDM_PAINT, true);
        mb.Cyl({x, 10, z}, {x, 10.8f, z}, 1.8f, 0.4f, 20, silver);
    }
    for (int k = 0; k < 3; k++) mb.Strut({-44, 1.0f + 0.7f * k, -50}, {-16, 1.0f + 0.7f * k, -14}, 0.36f, k == 1 ? yellow : silver);
    for (Vector2 p : {Vector2{70, -46}, {-52, 50}, {52, -54}, {-62, -40}}) PadLampMast(mb, p.x, p.y, 30);
    // アンビリカルタワー 70 m と、上の黄色いクレーン、横へ開いた作業の床
    PadFrameTower(mb, NW, 5, 5, 66, 5.5f, 0.62f, frame, floor, true);
    NW.Box(mb, -4.6f, -0.6f, 0, 66, -4.6f, 0.6f, {186, 192, 184, 255}, PDM_RIBBED);   // 昇降機の囲い
    for (int k = 0; k < 11; k++) NW.Box(mb, 0.4f, 3.6f, 5.5f * k + 0.2f, 5.5f * k + 3.0f, k % 2 ? 1.0f : -3.8f, k % 2 ? 4.4f : -0.6f, k % 3 ? white : silver);
    for (float v : {-2.6f, -1.8f, 2.4f, 3.2f, 4.0f}) mb.Strut(NW.P(5.3f, 0, v), NW.P(5.3f, v < 0 ? 44.0f : 38.0f, v), 0.3f, v < 0 ? silver : yellow);
    NW.Box(mb, -2.2f, 2.2f, 66, 70, -2.2f, 2.2f, yellow);
    NW.Box(mb, -9, 15, 70, 71.6f, -0.9f, 0.9f, yellow);
    mb.Strut(NW.P(0, 76, 0), NW.P(14.5f, 71.6f, 0), 0.25f, yellow);
    mb.Strut(NW.P(0, 76, 0), NW.P(-8.5f, 71.6f, 0), 0.25f, yellow);
    mb.Strut(NW.P(0, 71, 0), NW.P(0, 76, 0), 0.6f, yellow);
    for (int k = 0; k < 5; k++)
        for (int s = -1; s <= 1; s += 2) {
            const float y = 19.0f + 7.6f * k, v = 5.0f * s;
            const Color c = k % 2 ? blue : red;
            NW.Box(mb, 1.2f, 4.6f, y, y + 0.35f, s > 0 ? v : v - 6.0f, s > 0 ? v + 6.0f : v, c);
            NW.Rail(mb, 1.2f, 4.6f, y + 0.35f, s > 0 ? v : v - 6.0f, s > 0 ? v + 6.0f : v, c);
            mb.Strut(NW.P(3, y - 3.2f, v), NW.P(3, y, v + 5.0f * s), 0.28f, c);
        }
    for (float y : {12.0f, 34.0f, 56.0f}) for (int s = -1; s <= 1; s += 2) NW.Box(mb, 5.0f, 5.6f, y, y + 0.7f, s * 4.4f - 0.8f, s * 4.4f + 0.8f, {255, 246, 226, 255}, PDM_LAMP);
    site->site = mb.Take();
    // 移動発射台 19.5 m 四方・高さ 8.6 m: 補助ロケットの下に炎の抜ける口。S200 は赤い支えに立つ
    const float h = 9.75f, top = PAD_DIM[PAD_SLP].deck0;
    NE.Box(mb, -h, h, 2.6f, top, -h, h, white);
    for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) NE.Box(mb, a * 8.0f - 1.3f, a * 8.0f + 1.3f, 0, 2.7f, b * 8.0f - 1.3f, b * 8.0f + 1.3f, dark);
    for (int k = 0; k < 7; k++)
        for (int s = -1; s <= 1; s += 2) {
            NE.Box(mb, -9.4f + 3.05f * k, -9.1f + 3.05f * k, 2.7f, top, s * h - 0.14f, s * h + 0.14f, steel);
            NE.Box(mb, s * h - 0.14f, s * h + 0.14f, 2.7f, top, -9.4f + 3.05f * k, -9.1f + 3.05f * k, steel);
        }
    NE.Slab(mb, -h, h, -h, h, top + 0.03f, {150, 146, 138, 255});
    NE.Rail(mb, -h, h, top, -h, h, yellow);
    for (int s = -1; s <= 1; s += 2) {
        NE.Slab(mb, s * 3.97f - 2.1f, s * 3.97f + 2.1f, -2.1f, 2.1f, top + 0.06f, {26, 24, 23, 255});
        for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) NE.Box(mb, s * 3.97f + a * 1.6f - 0.3f, s * 3.97f + a * 1.6f + 0.3f, top, top + 2.0f, b * 1.6f - 0.3f, b * 1.6f + 0.3f, red);
    }
    site->launcher = mb.Take();
    struct Hose { float y, v, drop, sag, r; Color c; };
    for (const Hose& q : {Hose{45.5f, 2.0f, 1.6f, 1.4f, 0.24f, {150, 152, 158, 255}}, {42.5f, -2.0f, 1.6f, 1.6f, 0.20f, {60, 60, 64, 255}}, {37.0f, 1.2f, 1.2f, 1.2f, 0.26f, {168, 170, 176, 255}}, {27.0f, -1.2f, 1.6f, 1.6f, 0.18f, {60, 60, 64, 255}}})
        PadHose(mb, site, NW.P(5.0f, q.y, q.v), 2.2f, q.drop, q.sag, q.r, q.c);
    // 組立棟（南西 約 950 m）
    const PadTurned V({vx, vy, vz}, 1, -1);
    V.Box(mb, -20, 20, 0, 82, -16, 16, {222, 220, 208, 255});
    V.Box(mb, 19.8f, 20.4f, 0, 70, -11, 11, {176, 184, 190, 255}, PDM_RIBBED);
    V.Box(mb, -20.2f, 20.2f, 74, 77, -16.2f, 16.2f, blue);
    V.Box(mb, -34, -20, 0, 30, -16, 16, {214, 210, 198, 255});
    site->far = mb.Take();
}

// 第1射点（PSLV）: 整備塔は北西へ下がった姿
inline void GenSriharikota1(PadMeshBuilder& mb, PadSite* site) {
    const Color conc = {186, 180, 166, 255}, white = {228, 228, 222, 255}, frame = {168, 184, 172, 255}, floor = {132, 138, 134, 255}, clad = {70, 118, 170, 255}, green = {70, 122, 92, 255},
                steel = {168, 170, 168, 255}, dark = {48, 50, 54, 255}, silver = {198, 202, 206, 255}, red = {180, 50, 40, 255};
    PadGround(mb, 0.16f, {116, 118, 72, 255});
    site->ground = mb.Take();
    const PadTurned NE({0, 0, 0}, 32, -28), SW({0, 0, 0}, -26, 33), NW({0, 0, 0}, -1, -1), UT({-6.9f, 0, -6.9f}, 1, 1);
    NE.Slab(mb, -48, 48, -40, 34, 0.02f, conc);
    NW.Slab(mb, 30, 162, -20, 20, 0.02f, conc);
    for (int s = -1; s <= 1; s += 2) NW.Slab(mb, 12, 162, s * 13.0f - 1.2f, s * 13.0f + 1.2f, 0.06f, {144, 140, 130, 255});
    PadTrenchMouth(mb, NE, 9, 43, 4.6f);
    PadTrenchMouth(mb, SW, 9, 42, 4.6f);
    PadMast120(mb, 54, 102);
    PadMast120(mb, -101, 6);
    PadMast120(mb, 50, -82);
    for (Vector2 p : {Vector2{59, 42}, {-110, 30}, {-6, -118}}) PadLampMast(mb, p.x, p.y, 30);
    // 線路沿いの長い建物
    const PadTurned L({-56, 0, -21.5f}, -56, -57);
    L.Box(mb, -38, 38, 0, 7.5f, -5.5f, 5.5f, {218, 212, 196, 255}, PDM_CONCRETE);
    L.Box(mb, -38.4f, 38.4f, 7.5f, 7.9f, -5.9f, 5.9f, {180, 176, 164, 255});
    for (int k = 0; k < 14; k++) for (int s = -1; s <= 1; s += 2) L.Box(mb, -35.5f + 5.2f * k, -33.0f + 5.2f * k, 2, 5, s * 5.55f - 0.05f, s * 5.55f + 0.05f, dark);
    for (int k = 0; k < 3; k++) {
        const float x = 40, z = -14.0f + 6 * k;
        mb.Cyl({x, 0.6f, z}, {x, 8, z}, 1.6f, 1.6f, 20, silver, PDM_PAINT, true);
        mb.Cyl({x, 8, z}, {x, 8.7f, z}, 1.6f, 0.4f, 20, silver);
    }
    // アンビリカルタワー（約 50 m）
    PadFrameTower(mb, UT, 2.6f, 2.6f, 48, 4.8f, 0.42f, frame, floor, true);
    UT.Box(mb, -2.3f, 0, 0, 46, -2.3f, 0.2f, {190, 198, 192, 255}, PDM_RIBBED);
    for (float v : {-1.6f, 1.0f, 1.6f, 2.2f}) mb.Strut(UT.P(2.8f, 0, v), UT.P(2.8f, v < 0 ? 44.0f : 34.0f, v), 0.22f, v < 0 ? silver : Color{216, 180, 70, 255});
    PadLattice(mb, UT.P(0, 48, 0), 8, 0.9f, 0.3f, 5, 0.16f, frame);
    for (float y : {14.0f, 30.0f, 47.0f}) UT.Box(mb, 2.6f, 3.0f, y, y + 0.6f, -1.6f, -0.2f, {255, 246, 226, 255}, PDM_LAMP);
    // 移動整備塔 76 m: ロケットの側が開いた、青い板張りの塔
    const PadTurned T({-99, 0, -99}, 1, 1);
    const float U = 11, W = 16, H = 76;
    for (int s = -1; s <= 1; s += 2) {
        T.Box(mb, -U, U, 0, 3.2f, s * 13.0f - 2.4f, s * 13.0f + 2.4f, dark);               // 台車
        T.Box(mb, -U, U, 3.2f, H - 6, s > 0 ? W - 5.5f : -W, s > 0 ? W : -W + 5.5f, clad, PDM_RIBBED);
        for (int k = 0; k < 13; k++) {
            const float y = 3.2f + 5.5f * k;
            T.Box(mb, U, U + 0.5f, y, y + 0.45f, s > 0 ? W - 5.5f : -W, s > 0 ? W : -W + 5.5f, green);
            T.Box(mb, -U, U, y, y + 0.45f, s * (W + 0.2f) - 0.2f, s * (W + 0.2f) + 0.2f, green);
            if (k < 12) T.Box(mb, U, U + 0.12f, y + 1.6f, y + 3.4f, s * 12.4f - 1.0f, s * 12.4f + 1.0f, dark);
        }
        for (float v : {W, W - 5.5f}) T.Box(mb, U, U + 0.6f, 0, H - 6, s * v - 0.35f, s * v + 0.35f, green);
        T.Box(mb, -U - 0.3f, -U + 0.3f, 0, H - 6, s * W - 0.35f, s * W + 0.35f, green);
    }
    T.Box(mb, -U, -U + 5, 8, H - 6, -W + 5.5f, W - 5.5f, clad, PDM_RIBBED);
    for (int k = 0; k < 11; k++) {      // 中の作業の床（開いた姿）
        const float y = 9 + 5.6f * k;
        T.Box(mb, -U + 5, U - 1, y, y + 0.3f, -W + 5.5f, -4.4f, floor);
        T.Box(mb, -U + 5, U - 1, y, y + 0.3f, 4.4f, W - 5.5f, floor);
        for (int s = -1; s <= 1; s += 2) mb.Rail({T.P(-U + 5, y + 0.3f, s * 4.4f), T.P(U - 1, y + 0.3f, s * 4.4f)}, {216, 180, 70, 255});
        if (k % 2 == 0) T.Box(mb, -U + 5, -U + 5.3f, y + 3, y + 3.5f, -1, 1, {255, 246, 226, 255}, PDM_LAMP);
    }
    T.Box(mb, -U, U + 3, H - 6, H, -W, W, clad, PDM_RIBBED);
    T.Box(mb, -U - 0.3f, U + 3.3f, H, H + 0.5f, -W - 0.3f, W + 0.3f, green);
    site->site = mb.Take();
    // 発射の台: 白い箱。補助ロケットまで載る
    const float top = PAD_DIM[PAD_FLP].deck0;
    NE.Box(mb, -4.6f, 4.6f, 2.2f, top, -4.6f, 4.6f, white);
    for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) NE.Box(mb, a * 3.7f - 0.9f, a * 3.7f + 0.9f, 0, 2.3f, b * 3.7f - 0.9f, b * 3.7f + 0.9f, conc, PDM_CONCRETE);
    for (int k = 0; k < 4; k++) for (int s = -1; s <= 1; s += 2) { NE.Box(mb, -4.5f + 2.95f * k, -4.3f + 2.95f * k, 2.3f, top, s * 4.6f - 0.1f, s * 4.6f + 0.1f, steel); NE.Box(mb, s * 4.6f - 0.1f, s * 4.6f + 0.1f, 2.3f, top, -4.5f + 2.95f * k, -4.3f + 2.95f * k, steel); }
    NE.Slab(mb, -4.6f, 4.6f, -4.6f, 4.6f, top + 0.03f, {150, 146, 138, 255});
    NE.Slab(mb, -2.9f, 2.9f, -1.7f, 1.7f, top + 0.06f, {26, 24, 23, 255});
    NE.Rail(mb, -4.6f, 4.6f, top, -4.6f, 4.6f, {216, 180, 70, 255});
    for (int k = 0; k < 4; k++) { const float a = PI / 4 + PI / 2 * k; mb.Box(cosf(a) * 1.6f - 0.2f, cosf(a) * 1.6f + 0.2f, top, top + 0.6f, sinf(a) * 1.6f - 0.2f, sinf(a) * 1.6f + 0.2f, red); }
    site->launcher = mb.Take();
    struct Hose { float y, v, drop, sag, r; Color c; };
    for (const Hose& q : {Hose{44.0f, 1.2f, 1.0f, 0.9f, 0.14f, {60, 60, 64, 255}}, {34.5f, -1.2f, 1.0f, 1.0f, 0.18f, {168, 170, 176, 255}}, {31.0f, 1.0f, 0.8f, 0.9f, 0.14f, {60, 60, 64, 255}}})
        PadHose(mb, site, UT.P(2.6f, q.y, q.v), q.y > 41 ? 1.7f : 1.5f, q.drop, q.sag, q.r, q.c);
}
