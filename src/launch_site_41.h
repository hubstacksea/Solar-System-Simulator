// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
#pragma once
// ケープカナベラルの発射施設 41（1977 年のタイタン IIIE）。launch_site.h から取り込む。
// 発射台の場所（28.5834° N 80.5829° W）と向き（100.2°）は資料の値。塔の形・並び・色は 1974〜1977 年の NASA の写真から（建て直す前の姿）。
// 整備塔の高さ 81 m は後の時代の値、へその緒の塔の高さは写真のロケットとの比。細かい寸法、まわりの建物、煙の抜ける向きは推定
inline void GenPad41(PadMeshBuilder& mb, PadSite* site) {
    const Color conc = {190, 184, 170, 255}, dark = {60, 52, 46, 255}, stair = {74, 62, 54, 255}, clad = {126, 134, 122, 255}, pylon = {188, 166, 130, 255}, yellow = {206, 176, 92, 255}, frame = {150, 88, 66, 255},
                floor = {120, 112, 104, 255}, white = {226, 226, 220, 255}, steel = {160, 162, 162, 255}, silver = {196, 200, 204, 255}, lamp = {255, 246, 226, 255};
    PadGround(mb, 0.16f, {104, 106, 66, 255});
    site->ground = mb.Take();
    // u: 北（10.2°）、v: 東（100.2°）
    const float A = 10.2f * DEG2RAD;
    const PadTurned N({0, 0, 0}, sinf(A), -cosf(A));
    const float top = PAD_DIM[PAD_LC41].deck0;
    N.Slab(mb, -62, 128, -34, 40, 0.02f, conc);
    // 線路: 組立棟から来る移動発射台（南から）と、整備塔（北へ下がる）
    for (float v : {-3.6f, -2.2f, 2.2f, 3.6f}) N.Slab(mb, -150, 9, v - 0.12f, v + 0.12f, 0.07f, dark);
    for (int s = -1; s <= 1; s += 2) N.Slab(mb, 14, 126, s * 15.5f - 1.3f, s * 15.5f + 1.3f, 0.06f, {150, 144, 132, 255});
    // 炎の溝: 東の口（広い）と西の口
    N.Slab(mb, -6, 6, 13, 44, 0.09f, {52, 46, 42, 255});
    for (int s = -1; s <= 1; s += 2) N.Box(mb, s > 0 ? 6.0f : -7.2f, s > 0 ? 7.2f : -6.0f, 0, 1.4f, 13, 44, conc, PDM_CONCRETE);
    // 発射台のコンクリートの土台。階段と手すり、水の太い管
    N.Box(mb, 8.5f, 13, 0, top - 1.4f, -9, 13, conc, PDM_CONCRETE);
    N.Box(mb, -13, -8.5f, 0, top - 1.4f, -9, 13, conc, PDM_CONCRETE);
    N.Box(mb, -8.5f, 8.5f, 0, top - 1.4f, -9, -5, conc, PDM_CONCRETE);
    for (int s = -1; s <= 1; s += 2) N.Rail(mb, s > 0 ? 9.0f : -12.6f, s > 0 ? 12.6f : -9.0f, top - 1.4f, -8.6f, 12.6f, yellow);
    for (int s = -1; s <= 1; s += 2) {
        mb.Cyl(N.P(s * 14.0f, 0, 9), N.P(s * 14.0f, 5.2f, 9), 0.55f, 0.55f, 16, white);
        mb.Cyl(N.P(s * 14.0f, 5.2f, 9), N.P(s * 9.0f, 5.2f, 5.4f), 0.55f, 0.45f, 16, white, PDM_PAINT, true);
    }
    // へその緒の塔: 西から、外階段の塔、波板の箱、コンクリートの柱と黄色い骨組み
    {
        const PadTurned S(N.P(0, 0, -20.5f), sinf(A), -cosf(A));
        PadFrameTower(mb, S, 2.6f, 2.6f, 58, 4.14f, 0.42f, stair, stair, false);
        N.Box(mb, -3.2f, 3.2f, 0, 57, -17.7f, -12.4f, clad, PDM_RIBBED);
        N.Box(mb, -3.4f, 3.4f, 57, 57.6f, -17.9f, -12.2f, stair);
        N.Box(mb, -4.6f, -3.2f, 33, 37, -16.6f, -12.8f, clad, PDM_RIBBED);
        mb.Cyl(N.P(-3.7f, 1.4f, -13.4f), N.P(-3.7f, 56, -13.4f), 0.42f, 0.42f, 14, silver);
        mb.Cyl(N.P(-3.7f, 1.4f, -13.4f), N.P(-3.7f, 0.6f, -10), 0.42f, 0.42f, 14, silver);
        for (float h : {12.0f, 26.0f, 40.0f, 54.0f}) N.Box(mb, -3.9f, -3.2f, h, h + 0.8f, -15.8f, -14.4f, lamp, PDM_LAMP);
        // 先へ細くなる 2 本の柱（間を配管が通る）
        for (int s = -1; s <= 1; s += 2) {
            Vector3 lo[4], hi[4];
            const float L[4][2] = {{-0.9f, -2.9f}, {0.9f, -2.9f}, {0.9f, 2.4f}, {-0.9f, 2.4f}};
            for (int k = 0; k < 4; k++) lo[k] = N.P(s * 2.1f + L[k][0], 0, -8.9f + L[k][1]), hi[k] = N.P(s * 1.9f + L[k][0] * 0.8f, 40, -9.4f + L[k][1] * 0.42f);
            for (int k = 0; k < 4; k++) mb.Quad(lo[k], lo[(k + 1) % 4], hi[(k + 1) % 4], hi[k], pylon, PDM_CONCRETE);
            mb.Quad(hi[0], hi[1], hi[2], hi[3], pylon, PDM_CONCRETE);
        }
        for (int k = 0; k < 7; k++) N.Box(mb, -1.6f, 1.6f, 5.2f + 5.4f * k, 5.7f + 5.4f * k, -10.2f, -7.6f, stair);
        for (float u : {-0.7f, 0.0f, 0.7f}) mb.Strut(N.P(u, 1, -7.6f), N.P(u, 50, -8.6f), 0.24f, u == 0 ? silver : steel);
        const PadTurned Y(N.P(0, 40, -9.4f), sinf(A), -cosf(A));
        PadFrameTower(mb, Y, 2.5f, 1.2f, 15, 3.0f, 0.26f, yellow, yellow, true);
        for (float h : {15.0f, 27.5f, 32.5f, 38.5f, 45.5f}) {   // ホースの付け根の台
            N.Box(mb, -1.7f, 1.7f, h, h + 0.3f, -8.2f, -5.6f, yellow);
            N.Rail(mb, -1.7f, 1.7f, h + 0.3f, -8.2f, -5.6f, yellow);
        }
        mb.Strut(N.P(0, 55, -9.4f), N.P(0, 63, -9.4f), 0.14f, white);
    }
    // 整備塔（北へ 約 100 m 下がった姿）: ロケットの側が開いた門の形の骨組み、中の作業室、上のクレーン
    {
        const PadTurned T(N.P(103, 0, 0), sinf(A), -cosf(A));
        const float H = 72;
        for (int s = -1; s <= 1; s += 2) {
            const PadTurned L(T.P(0, 2.4f, s * 13.0f), sinf(A), -cosf(A));
            PadFrameTower(mb, L, 9, 3, H - 2.4f, 5.8f, 0.55f, frame, floor, false);
            T.Box(mb, -10, 10, 0.4f, 2.4f, s * 15.5f - 1.2f, s * 15.5f + 1.2f, dark);
        }
        for (float u : {-9.0f, 9.0f})
            for (int k = 0; k < 4; k++) {   // 上の梁（ロケットの側は通り道の上だけ）
                const float y = u < 0 ? H - 5.8f * k * 0.5f : H - 5.8f * 3 * k;
                mb.Strut(T.P(u, y, -10), T.P(u, y, 10), 0.6f, frame);
                for (int j = 0; j < 4; j++) mb.Strut(T.P(u, y, -10.0f + 5 * j), T.P(u, u < 0 ? y - 2.9f : y - 5.8f, -7.5f + 5 * j), 0.3f, frame), mb.Strut(T.P(u, u < 0 ? y - 2.9f : y - 5.8f, -7.5f + 5 * j), T.P(u, y, -5.0f + 5 * j), 0.3f, frame);
            }
        T.Box(mb, -8.6f, 8.6f, 30, 58, 6.0f, 10.0f, white, PDM_RIBBED);       // 上の段を覆う部屋の半分ずつ（開いた姿）
        T.Box(mb, -8.6f, 8.6f, 30, 58, -10.0f, -6.0f, {206, 200, 186, 255}, PDM_RIBBED);
        T.Box(mb, 5.0f, 8.6f, 30, 58, -6.0f, 6.0f, clad, PDM_RIBBED);
        for (int k = 0; k < 9; k++) {
            const float y = 8 + 6.0f * k;
            for (int s = -1; s <= 1; s += 2) T.Box(mb, -6, 6, y, y + 0.35f, s > 0 ? 4.0f : -10.0f, s > 0 ? 10.0f : -4.0f, floor);
        }
        T.Box(mb, -9.4f, 9.4f, H, H + 0.6f, -16.2f, 16.2f, floor);
        T.Rail(mb, -9.2f, 9.2f, H + 0.6f, -16, 16, yellow);
        for (float u : {-5.0f, 5.0f}) T.Box(mb, u - 0.5f, u + 0.5f, H + 4.5f, H + 6.0f, -16, 16, yellow);
        for (float u : {-5.0f, 5.0f}) for (float v : {-15.0f, -5.0f, 5.0f, 15.0f}) mb.Strut(T.P(u, H + 0.6f, v), T.P(u, H + 4.5f, v), 0.4f, yellow);
        T.Box(mb, -6.5f, 6.5f, H + 6, H + 9, -3, 3, yellow);
    }
    // 支え線を張った細い塔、丸い灯りの集まった投光器、低い建物とタンク、手前の配管
    {
        const Vector3 g = N.P(-26, 0, -58);
        PadLattice(mb, g, 70, 1.3f, 1.3f, 28, 0.16f, white);
        for (int k = 0; k < 3; k++) for (float y : {34.0f, 68.0f}) { const float a = 2 * PI * k / 3 + 0.3f; mb.Strut({g.x, y, g.z}, {g.x + 38 * cosf(a), 0, g.z + 38 * sinf(a)}, 0.07f, steel); }
    }
    for (Vector2 p : {Vector2{-58, 6}, {-50, -30}, {46, 36}, {50, -32}}) {
        const Vector3 q = N.P(p.x, 0, p.y);
        mb.Cyl(q, {q.x, 21, q.z}, 0.30f, 0.18f, 8, steel);
        const float l = sqrtf(q.x * q.x + q.z * q.z);
        for (int r = 0; r < 3; r++) for (int k = -2; k <= 2; k++) mb.Ball({q.x - q.z / l * 0.75f * k, 21.4f + 0.75f * r, q.z + q.x / l * 0.75f * k}, 0.34f, 10, lamp, PDM_LAMP);
    }
    for (int k = 0; k < 3; k++) mb.Strut(N.P(-34, 0.9f + 0.6f * k, 44), N.P(40, 0.9f + 0.6f * k, 44), 0.26f, k == 1 ? yellow : silver);
    for (int k = 0; k < 10; k++) mb.Strut(N.P(-34 + 8.2f * k, 0, 44), N.P(-34 + 8.2f * k, 2.4f, 44), 0.2f, steel);
    N.Box(mb, -58, -44, 0, 4.2f, -60, -48, {206, 200, 184, 255}, PDM_CONCRETE);
    N.Box(mb, 24, 34, 0, 5.0f, -62, -46, {206, 200, 184, 255}, PDM_CONCRETE);
    for (int k = 0; k < 4; k++) mb.Cyl(N.P(-20 + 5.0f * k, 1.6f, -72), N.P(-20 + 5.0f * k, 1.6f, -58), 1.5f, 1.5f, 18, white, PDM_PAINT, true);
    mb.Ball(N.P(58, 7.4f, 62), 5.6f, 26, white);                               // 液体水素のタンク
    for (int k = 0; k < 8; k++) { const float a = 2 * PI * k / 8; const Vector3 c = N.P(58, 0, 62); mb.Strut({c.x + 4.6f * cosf(a), 0, c.z + 4.6f * sinf(a)}, {c.x + 5.0f * cosf(a), 6.2f, c.z + 5.0f * sinf(a)}, 0.3f, white); }
    site->site = mb.Take();
    // 移動発射台: 線路の台車に載った鋼の床。固体ロケットと機体の下に口がある
    N.Box(mb, -8.4f, 8.4f, top - 1.4f, top, -5.4f, -2.3f, floor);
    N.Box(mb, -8.4f, 8.4f, top - 1.4f, top, 2.3f, 5.4f, floor);
    for (int s = -1; s <= 1; s += 2) N.Box(mb, s > 0 ? 5.6f : -8.4f, s > 0 ? 8.4f : -5.6f, top - 1.4f, top, -2.3f, 2.3f, floor);
    for (int s = -1; s <= 1; s += 2) for (float u : {-7.4f, 7.4f}) N.Box(mb, u - 0.8f, u + 0.8f, 0.4f, top - 1.4f, s * 4.4f - 0.8f, s * 4.4f + 0.8f, dark);
    N.Slab(mb, -5.6f, 5.6f, -2.3f, 2.3f, top - 1.3f, {26, 24, 23, 255});
    N.Rail(mb, -8.4f, 8.4f, top, -5.4f, 5.4f, yellow);
    for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < 4; k++) { const float a = PI / 4 + PI / 2 * k; const float u = s * TIT_SRM_PAD + cosf(a) * 1.75f, v = sinf(a) * 1.75f; N.Box(mb, u - 0.25f, u + 0.25f, top - 1.3f, top + 2.3f, v - 0.25f, v + 0.25f, white); }
    site->launcher = mb.Take();
    struct Hose { float y, u, r, drop, sag, thick; Color c; };
    for (const Hose& q : {Hose{45.6f, 0.6f, 2.2f, 2.0f, 0.5f, 0.17f, {70, 66, 60, 255}}, {38.7f, -0.6f, 2.2f, 1.2f, 0.7f, 0.22f, {166, 160, 146, 255}}, {38.7f, 0.9f, 1.7f, 2.6f, 0.9f, 0.13f, {48, 48, 50, 255}},
                          {32.7f, 0.0f, 1.55f, 1.6f, 0.9f, 0.13f, {48, 48, 50, 255}}, {27.7f, -0.5f, 1.55f, 1.4f, 1.0f, 0.12f, {48, 48, 50, 255}}, {15.2f, 0.5f, 1.55f, 0.6f, 0.9f, 0.12f, {48, 48, 50, 255}}})
        PadHose(mb, site, N.P(q.u, q.y, -5.7f), q.r, q.drop, q.sag, q.thick, q.c);
}
