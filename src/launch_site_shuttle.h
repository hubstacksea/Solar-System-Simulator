// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// スペースシャトルの頃（1981 年、STS-1）の 39A 発射場。launch_site.h から読み込む
#pragma once
//
// 座標は launch_site.h と同じ（+X 東、+Y 上、+Z 南、m）。原点は軌道船の重心の真下。背中が南、外部タンクが北、左の翼が西。
// 公表されている寸法（NASA シャトルの報道資料 "Launch Complex 39 Pads A and B"、KSC の移動発射台の資料）: 固定整備塔は 12.2 m 四方で、床は
// 台の面から 8.2 m の所から 6.1 m ごと、塔の上まで 75.3 m、クレーンの上まで 80.8 m、避雷針の先まで 105.8 m（先の 24.4 m が白い柱）。
// 回転整備塔は 31.1 × 15.2 × 39.6 m で、台の面から 18〜57.6 m、半径 48.8 m で 120° 回る。乗員の通路は長さ 19.8 m で 70° 開く。
// 酸素の排気の腕は 19.8 m、傘の直径 4 m。水の塔は高さ 88.4 m。移動発射台は 48.8 × 41.1 × 7.6 m、穴は固体ロケット用が 12.8 × 6.1 m の
// 2 つと主エンジン用が 10.4 × 9.4 m。根元の柱は 4.6 × 2.7 × 9.4 m。炎のよけ板は北（固体ロケット）が高さ 13 m・長さ 12.8 m、南（主エンジン）が
// 高さ 11.6 m・長さ 21.9 m。塔と回転塔の中心の場所、骨組みの組み方、水の塔の場所、色は、当時の写真からの目安

static const float SHP_BASE = PAD_DECK + 0.9f;                 // 固体ロケットの底
static const float SHP_X = -28.7f, SHP_Z = -2.0f, SHP_W = 6.1f;   // 固定整備塔
static const float SHP_ET_Z = -7.91f, SHP_SRB = 6.363f;
inline float ShpY(float z) { return SHP_BASE + 17.56f - z; }   // 機体の座標の z → 高さ

inline void ShpDeflector(PadMeshBuilder& mb) {
    const Color def = {150, 138, 120, 255}, side = {112, 100, 88, 255};
    const float za = -1.4f, zs = za + 21.9f, zn = za - 12.8f, H = PAD_MOUND - 0.4f, w = 8.7f;
    auto ys = [&](float u) { return H * (1 - u) * (1 - u) * 0.55f + H * (1 - u) * 0.45f; };   // 下へ寝ていく面
    for (int k = 0; k < 8; k++) {
        const float a = k / 8.0f, b = (k + 1) / 8.0f;
        for (int s = 0; s < 2; s++) {
            const float z0 = za + ((s ? zs : zn) - za) * a, z1 = za + ((s ? zs : zn) - za) * b, y0 = ys(a), y1 = ys(b);
            if (s) mb.Quad({-w, y1, z1}, {w, y1, z1}, {w, y0, z0}, {-w, y0, z0}, def, PDM_CONCRETE);
            else mb.Quad({w, y1, z1}, {-w, y1, z1}, {-w, y0, z0}, {w, y0, z0}, def, PDM_CONCRETE);
            for (int e = -1; e <= 1; e += 2) mb.Quad({e * w, 0, z0}, {e * w, 0, z1}, {e * w, y1, z1}, {e * w, y0, z0}, side, PDM_CONCRETE);
        }
    }
}

inline void ShpFixedTower(PadMeshBuilder& mb) {
    const Color red = {156, 58, 42, 255}, red2 = {128, 50, 38, 255}, floor = {104, 84, 76, 255}, grey = {146, 148, 144, 255}, pipe = {198, 198, 192, 255};
    const float H = PAD_MOUND, w = SHP_W, step = 6.096f;
    const float C[4][2] = {{-1, 1}, {1, 1}, {1, -1}, {-1, -1}};
    for (int k = 0; k <= 11; k++) {
        const float ya = k ? H + 8.23f + step * (k - 1) : H, yb = H + 8.23f + step * k;
        for (int f = 0; f < 4; f++) {
            const float *p = C[f], *q = C[(f + 1) % 4];
            const Vector3 pa = {SHP_X + p[0] * w, ya, SHP_Z + p[1] * w}, pb = {pa.x, yb, pa.z}, qa = {SHP_X + q[0] * w, ya, SHP_Z + q[1] * w}, qb = {qa.x, yb, qa.z}, m = Vector3Lerp(pb, qb, 0.5f);
            mb.Strut(pa, pb, 0.60f, red);
            mb.Strut(pb, qb, 0.46f, red);
            mb.Strut(pa, m, 0.28f, red);
            mb.Strut(qa, m, 0.28f, red);
            const Vector3 n = {(p[0] + q[0]) / 2, 0, (p[1] + q[1]) / 2};
            const float o = 1.2f;
            const Vector3 e0 = {pb.x + n.x * o + p[0] * fabsf(n.z) * o, yb, pb.z + n.z * o + p[1] * fabsf(n.x) * o}, e1 = {qb.x + n.x * o + q[0] * fabsf(n.z) * o, yb, qb.z + n.z * o + q[1] * fabsf(n.x) * o};
            mb.Rail({e0, e1}, red2);
            mb.Strut(e0, e1, 0.22f, red);
        }
        mb.Box(SHP_X - w - 1.2f, SHP_X + w + 1.2f, yb - 0.10f, yb, SHP_Z - w - 1.2f, SHP_Z + w + 1.2f, floor);
        mb.Box(SHP_X - 1.9f, SHP_X + 1.9f, ya, yb - 0.1f, SHP_Z - 1.8f, SHP_Z + 1.4f, {118, 104, 96, 255});   // 昇降機
        const float d = k % 2 ? 1.0f : -1.0f;
        mb.OBox({SHP_X, (ya + yb) / 2, SHP_Z - 4.4f}, {3.0f * d, (yb - ya) / 2, 0}, {-0.1f, 0.1f * d, 0}, {0, 0, 0.55f}, red2, PDM_PAINT);
        const int g = (k * 7 + 3) % 5;
        mb.Box(SHP_X - 5.5f, SHP_X - 3.3f + 0.3f * g, ya, ya + 1.9f + 0.2f * g, SHP_Z + 2.2f, SHP_Z + 4.8f, g % 2 ? Color{176, 176, 170, 255} : grey);
        if (g != 2) mb.Box(SHP_X + 3.0f, SHP_X + 5.4f, ya, ya + 2.2f, SHP_Z + 1.0f - 0.4f * g, SHP_Z + 3.8f - 0.4f * g, {164, 162, 154, 255});
        if (k % 2) for (int s = -1; s <= 1; s += 2) mb.Box(SHP_X + s * (w + 1.0f) - 0.3f, SHP_X + s * (w + 1.0f) + 0.3f, yb + 2.4f, yb + 2.8f, SHP_Z - 0.3f, SHP_Z + 0.3f, {255, 240, 208, 255}, PDM_LAMP);
    }
    for (int k = 0; k < 7; k++) {   // 配管（西と北の面）
        const float r = k % 3 == 0 ? 0.24f : 0.14f;
        mb.Cyl({SHP_X - w - 0.4f, H, SHP_Z - 4.4f + 0.9f * k}, {SHP_X - w - 0.4f, H + 72 - 7 * (k % 5), SHP_Z - 4.4f + 0.9f * k}, r, r, 6, pipe);
        mb.Cyl({SHP_X - 3.6f + 0.8f * k, H, SHP_Z - w - 0.4f}, {SHP_X - 3.6f + 0.8f * k, H + 69 - 6 * (k % 4), SHP_Z - w - 0.4f}, r, r, 6, pipe);
    }
    // クレーン（腕は北へ）と、避雷針の台と白い柱
    const float yt = H + 75.3f;
    mb.Cyl({SHP_X, yt, SHP_Z}, {SHP_X, yt + 1.6f, SHP_Z}, 2.6f, 2.4f, 16, red2, PDM_PAINT, true);
    for (int k = 0; k < 10; k++) {
        const float a = 8.0f - 3.0f * k, b = a - 3.0f, h0 = 3.4f, y = yt + 1.6f;
        for (int e = -1; e <= 1; e += 2) {
            const float x = SHP_X + 1.3f * e;
            mb.Strut({x, y, SHP_Z + a}, {x, y, SHP_Z + b}, 0.30f, grey);
            mb.Strut({x, y + h0, SHP_Z + a}, {x, y + h0, SHP_Z + b}, 0.26f, grey);
            mb.Strut({x, y, SHP_Z + (k % 2 ? a : b)}, {x, y + h0, SHP_Z + (k % 2 ? b : a)}, 0.16f, grey);
            mb.Strut({x, y, SHP_Z + b}, {x, y + h0, SHP_Z + b}, 0.16f, grey);
        }
        mb.Strut({SHP_X - 1.3f, y, SHP_Z + b}, {SHP_X + 1.3f, y, SHP_Z + b}, 0.16f, grey);
    }
    mb.Box(SHP_X - 1.9f, SHP_X + 1.9f, yt + 1.6f, yt + 4.4f, SHP_Z + 4.6f, SHP_Z + 8.2f, grey);
    for (int k = 0; k < 4; k++) mb.Strut({SHP_X + C[k][0] * 3.4f, yt, SHP_Z + C[k][1] * 3.4f}, {SHP_X + C[k][0] * 0.8f, H + 81.4f, SHP_Z + C[k][1] * 0.8f}, 0.34f, grey);
    mb.Cyl({SHP_X, H + 80.6f, SHP_Z}, {SHP_X, H + 81.6f, SHP_Z}, 1.5f, 1.5f, 16, grey, PDM_PAINT, true);
    mb.Cyl({SHP_X, H + 81.4f, SHP_Z}, {SHP_X, H + 105.8f, SHP_Z}, 0.62f, 0.62f, 16, {238, 236, 226, 255}, PDM_PAINT, true);
    for (int s = -1; s <= 1; s += 2) {   // 避雷の線（たるみ付き、南北へ 335 m）と、つなぎの台
        const Vector3 a = {SHP_X, H + 105.9f, SHP_Z}, b = {SHP_X, 1, SHP_Z + s * 335.0f};
        Vector3 q = a;
        for (int k = 1; k <= 16; k++) {
            const float u = k / 16.0f;
            Vector3 r = Vector3Lerp(a, b, u);
            r.y -= 14 * u * (1 - u);
            mb.Strut(q, r, 0.05f, {90, 90, 90, 255});
            q = r;
        }
        mb.Box(b.x - 1.5f, b.x + 1.5f, 0, 1.2f, b.z - 1.5f, b.z + 1.5f, {170, 166, 154, 255}, PDM_CONCRETE);
    }
    for (int k = 0; k < 5; k++) {   // 脱出用の線（乗員の通路の高さから西の地面へ。1981 年は 5 本）
        const Vector3 a = {SHP_X - w, H + 46.5f, SHP_Z - 4 + 2.0f * k}, b = {SHP_X - w - 366, 3, SHP_Z - 24 + 12.0f * k};
        Vector3 q = a;
        for (int j = 1; j <= 14; j++) {
            const float u = j / 14.0f;
            Vector3 r = Vector3Lerp(a, b, u);
            r.y -= 26 * u * (1 - u);
            mb.Strut(q, r, 0.04f, {80, 80, 80, 255});
            q = r;
        }
        mb.Box(a.x - 2.4f, a.x - 0.6f, a.y - 2.2f, a.y - 1.0f, a.z - 0.7f, a.z + 0.7f, {190, 170, 90, 255});
        mb.Strut({b.x, 0, b.z}, {b.x, 4, b.z}, 0.4f, grey);
    }
    // 水素の排気の管の固定の台（北東の角、台の面から 51.5 m）
    const float yv = H + 51.5f;
    mb.Box(SHP_X + w, -13.4f, yv - 0.2f, yv, -9.8f, -6.0f, floor);
    for (int s = 0; s < 2; s++) {
        const float z = s ? -6.0f : -9.8f;
        mb.Strut({SHP_X + w, yv, z}, {-13.4f, yv, z}, 0.4f, grey);
        mb.Strut({SHP_X + w, yv - 5.6f, z}, {-13.4f, yv - 0.2f, z}, 0.34f, grey);
        mb.Strut({SHP_X + w, yv + 4.4f, z}, {-13.4f, yv + 4.4f, z}, 0.34f, grey);
        for (int k = 0; k < 4; k++) {
            const float x0 = SHP_X + w + 2.3f * k, x1 = x0 + 2.3f;
            mb.Strut({x0, yv, z}, {x1, yv + 4.4f, z}, 0.18f, grey);
            mb.Strut({x1, yv, z}, {x1, yv + 4.4f, z}, 0.18f, grey);
        }
    }
    mb.Rail({{SHP_X + w, yv, -5.9f}, {-13.4f, yv, -5.9f}, {-13.4f, yv, -9.9f}, {SHP_X + w, yv, -9.9f}}, grey);
}

// 回転整備塔（打ち上げの前に 120° 開いて、南西で止まっている）
inline void ShpRotatingTower(PadMeshBuilder& mb) {
    const Color steel = {98, 104, 100, 255}, steel2 = {122, 126, 120, 255}, panel = {150, 152, 146, 255}, white = {222, 222, 214, 255}, dark = {48, 48, 48, 255}, floor = {92, 92, 88, 255};
    const float H = PAD_MOUND, hx = -26.5f, hz = 13.5f, t = 120 * DEG2RAD;
    const Vector3 A = {cosf(t), 0, sinf(t)}, N = {sinf(t), 0, -cosf(t)};   // 腕の向き、軌道船に向いていた面の向き
    auto P = [&](float a, float y, float b) { return Vector3{hx + A.x * a + N.x * b, H + y, hz + A.z * a + N.z * b}; };
    auto B = [&](float a0, float a1, float y0, float y1, float b0, float b1, Color c, PadMat m = PDM_PAINT) {
        mb.OBox(P((a0 + a1) / 2, (y0 + y1) / 2, (b0 + b1) / 2), Vector3Scale(A, (a1 - a0) / 2), {0, (y1 - y0) / 2, 0}, Vector3Scale(N, (b1 - b0) / 2), c, m);
    };
    // 軸の柱と、固定塔へのつなぎ
    mb.Cyl(P(0, 0, 0), P(0, 58, 0), 0.75f, 0.75f, 14, steel);
    for (float y : {18.0f, 38.0f, 56.0f}) for (int e = -1; e <= 1; e += 2) mb.Strut(P(0, y, 0), {SHP_X + e * SHP_W, H + y, SHP_Z + SHP_W}, 0.4f, steel);
    // 骨組み: 腕に沿った 4 列の柱、6 段
    const float ax[5] = {1.5f, 11.4f, 19.0f, 35.0f, 42.5f};
    const float y0 = 18, dy = 39.6f / 6;
    for (int e = -1; e <= 1; e += 2) {
        const float b = e * 7.6f;
        for (int k = 0; k < 6; k++) {
            const float a = y0 + dy * k, c = a + dy;
            for (int j = 0; j < 5; j++) {
                const float bj = j == 0 ? e * 1.2f : b;
                mb.Strut(P(ax[j], a, bj), P(ax[j], c, bj), 0.42f, steel);
                if (j == 4) continue;
                const float bn = b;
                mb.Strut(P(ax[j], c, bj), P(ax[j + 1], c, bn), 0.34f, steel);
                if (k == 0) mb.Strut(P(ax[j], a, bj), P(ax[j + 1], a, bn), 0.46f, steel);
                if ((k + j) % 2) mb.Strut(P(ax[j], a, bj), P(ax[j + 1], c, bn), 0.24f, steel);
                else mb.Strut(P(ax[j], c, bj), P(ax[j + 1], a, bn), 0.24f, steel);
            }
        }
    }
    for (int k = 0; k <= 6; k++)
        for (float a : {11.4f, 42.5f}) {
            mb.Strut(P(a, y0 + dy * k, -7.6f), P(a, y0 + dy * k, 7.6f), 0.34f, steel);
            if (k < 6) mb.Strut(P(a, y0 + dy * k, k % 2 ? -7.6f : 7.6f), P(a, y0 + dy * (k + 1), k % 2 ? 7.6f : -7.6f), 0.24f, steel);
        }
    for (int k = 0; k <= 6; k++) {   // 床と手すり
        const float y = y0 + dy * k;
        B(35, 42.5f, y - 0.1f, y, -7.6f, 7.6f, floor);
        B(11.4f, 19, y - 0.1f, y, -7.6f, 7.6f, floor);
        for (float a : {35.0f, 11.4f}) mb.Rail({P(a, y, 7.6f), P(a + 7.5f, y, 7.6f)}, steel2);
        if (k < 6) { B(36.5f, 39.5f, y, y + 2.4f, -5, -2 + 0.5f * (k % 3), k % 2 ? panel : steel2); B(13, 16.5f, y, y + 2.2f, -4.5f, -1, k % 2 ? steel2 : panel); }
    }
    // 荷物の部屋: 正面が開いた口と、両側の扉
    B(19, 35, 18.4f, 56, -6.6f, 4.6f, panel, PDM_RIBBED);
    B(23.6f, 30.4f, 22, 52, 4.6f, 4.75f, dark);
    for (int k = 0; k < 6; k++) B(23.8f, 30.2f, 24 + 5.0f * k, 24.3f + 5.0f * k, 4.75f, 5.3f, steel2);
    for (int e = 0; e < 2; e++) {
        const float a = e ? 30.4f : 20.2f;
        B(a, a + 3.4f, 21, 53, 4.6f, 7.4f, white, PDM_RIBBED);
    }
    B(20, 34, 53, 58.6f, -5, 6.8f, white, PDM_RIBBED);       // 上の部屋
    B(23, 31, 58.6f, 60.2f, -3, 4, panel);
    B(12.2f, 18.8f, 48.2f, 53.6f, 4.6f, 8.6f, white, PDM_RIBBED);   // 軌道船の中ほどにつなぐ部屋（台の面から 48〜54 m）
    for (int e = 0; e < 2; e++) B(e ? 31.5f : 19.3f, e ? 34.6f : 22.4f, 18.5f, 26, 4.6f, 8.8f, steel2, PDM_RIBBED);   // 後ろのエンジンの整備の箱
    // 外の端の脚（裾が開く）と、車輪の台
    for (int e = -1; e <= 1; e += 2) {
        for (float a : {37.5f, 48.8f}) mb.Strut(P(a, 1.6f, e * 6.2f), P(a < 40 ? 37.5f : 42.5f, 18, e * 7.6f), 0.62f, steel);
        for (int k = 0; k < 3; k++) {
            const float u = k / 3.0f, v = (k + 1) / 3.0f;
            auto q = [&](float w, bool out) { return Vector3Lerp(P(out ? 48.8f : 37.5f, 1.6f, e * 6.2f), P(out ? 42.5f : 37.5f, 18, e * 7.6f), w); };
            mb.Strut(q(u, k % 2), q(v, !(k % 2)), 0.28f, steel);
            mb.Strut(q(v, false), q(v, true), 0.28f, steel);
        }
        B(46.4f, 51.2f, 0.1f, 1.9f, e * 6.2f - 1.3f, e * 6.2f + 1.3f, {70, 72, 72, 255});
    }
    for (int k = 0; k < 2; k++) mb.Strut(P(48.8f, 1.6f, k ? 6.2f : -6.2f), P(42.5f, 18, k ? -7.6f : 7.6f), 0.3f, steel);
    for (int k = 0; k < 36; k++) {   // 車輪の道（2 本のレール。溝は橋で渡る）
        const float a = -8 * DEG2RAD + 140 * DEG2RAD * k / 36, b = a + 140 * DEG2RAD / 36;
        for (float r : {47.6f, 50.0f}) mb.Strut({hx + r * cosf(a), H + 0.12f, hz + r * sinf(a)}, {hx + r * cosf(b), H + 0.12f, hz + r * sinf(b)}, 0.34f, {84, 70, 60, 255});
    }
    for (int k = 0; k < 6; k++) B(14 + 5.2f * k, 14.6f + 5.2f * k, 40, 40.4f, 7.7f, 8.1f, {255, 238, 204, 255}, PDM_LAMP);
}

inline void ShpWaterTower(PadMeshBuilder& mb) {
    const float x = 92, z = -104, r = 7.2f, top = 88.4f;
    const Color c = {206, 204, 190, 255};
    mb.Ball({x, top - r - 1, z}, r, 28, c);
    mb.Cyl({x, top - 1.4f, z}, {x, top, z}, 1.1f, 0.5f, 10, c, PDM_PAINT, true);
    mb.Cyl({x, 0, z}, {x, top - 2 * r, z}, 1.3f, 1.3f, 16, c);
    for (int k = 0; k < 6; k++) {
        const float a = 2 * PI * k / 6, b = 2 * PI * (k + 1) / 6;
        auto q = [&](float t, float y) { const float w = 11.5f - 4.7f * y / (top - r); return Vector3{x + cosf(t) * w, y, z + sinf(t) * w}; };
        mb.Cyl(q(a, 0), q(a, top - r - 1), 0.42f, 0.38f, 8, c);
        for (int j = 0; j < 4; j++) {
            const float y0 = 18.0f * j + 1, y1 = y0 + 18;
            mb.Strut(q(a, y1), q(b, y1), 0.26f, c);
            mb.Strut(q(a, y0), q(b, y1), 0.12f, c);
            mb.Strut(q(b, y0), q(a, y1), 0.12f, c);
        }
    }
    // 発射台への太い水の管
    for (int e = -1; e <= 1; e += 2) {
        mb.Cyl({x + e * 1.4f, 1.6f, z}, {50 + e * 1.4f, 1.6f, -70}, 1.07f, 1.07f, 12, c);
        mb.Cyl({50 + e * 1.4f, 1.6f, -70}, {24 + e * 1.4f, PAD_MOUND + 1, -45}, 1.07f, 1.07f, 12, c);
        mb.Cyl({24 + e * 1.4f, PAD_MOUND + 1, -45}, {21.8f + e * 1.2f, PAD_MOUND + 1, -34}, 1.07f, 1.07f, 12, c);
    }
}

inline void ShpLauncher(PadMeshBuilder& mb) {
    const Color grey = {138, 142, 140, 255}, deck = {112, 114, 112, 255}, dark = {66, 66, 64, 255}, rail = {186, 184, 170, 255}, light = {164, 166, 162, 255};
    const float Y0 = PAD_DECK0, Y1 = PAD_DECK, X = 20.57f, Zn = -35.3f, Zs = 13.5f;
    auto slab = [&](float x0, float x1, float z0, float z1) {
        mb.Box(x0, x1, Y0, Y1, z0, z1, grey, PDM_RIBBED);
        mb.Box(x0, x1, Y1, Y1 + 0.06f, z0, z1, deck);
    };
    const float a0 = SHP_ET_Z - 6.4f, a1 = SHP_ET_Z + 6.4f, i = SHP_SRB - 3.05f, o = SHP_SRB + 3.05f, b1 = 8.2f, e0 = 5.2f;
    slab(-X, X, Zn, a0);
    slab(-X, -o, a0, a1);
    slab(-i, i, a0, a1);
    slab(o, X, a0, a1);
    slab(-X, X, a1, a1 + 0.35f);
    slab(-X, -e0, a1 + 0.35f, b1);
    slab(e0, X, a1 + 0.35f, b1);
    slab(-X, X, b1, Zs);
    for (float y : {Y0 + 0.4f, Y0 + 3.8f, Y1 - 0.3f})
        for (int s = -1; s <= 1; s += 2) {
            mb.Box(s * (X + 0.12f) - 0.12f, s * (X + 0.12f) + 0.12f, y - 0.18f, y + 0.18f, Zn, Zs, light);
            mb.Box(-X, X, y - 0.18f, y + 0.18f, (s < 0 ? Zn : Zs) - 0.12f, (s < 0 ? Zn : Zs) + 0.12f, light);
        }
    for (int s = -1; s <= 1; s += 2) {   // まわりの通路、支えの台、排気の穴のまわりの柱
        for (float y : {Y0 + 0.2f, Y0 + 3.9f}) {
            mb.Box(s * (X + 1.0f) - 0.9f, s * (X + 1.0f) + 0.9f, y - 0.1f, y, Zn, Zs, dark);
            mb.Rail({{s * (X + 1.9f), y, Zn}, {s * (X + 1.9f), y, Zs}}, rail);
        }
        for (int k = 0; k < 9; k++) mb.Cyl({s * (X + 0.5f), Y0 + 1.0f + 0.6f * (k % 3), Zn + 1}, {s * (X + 0.5f), Y0 + 1.0f + 0.6f * (k % 3), Zs - 1}, 0.12f, 0.12f, 5, light);
        for (float z : {-32.0f, -11.0f, 10.5f}) {
            const Vector3 t = {s * 16.5f, Y0, z};
            for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) mb.Cyl({t.x + a * 2.3f, PAD_MOUND, z + b * 2.3f}, {t.x + a * 0.6f, Y0 - 0.6f, z + b * 0.6f}, 0.42f, 0.36f, 8, grey);
            mb.Box(t.x - 1.4f, t.x + 1.4f, Y0 - 0.7f, Y0, z - 1.4f, z + 1.4f, grey);
            mb.Box(t.x - 3, t.x + 3, PAD_MOUND, PAD_MOUND + 0.5f, z - 3, z + 3, dark);
        }
        for (float z : {-15.6f, 9.6f}) mb.Cyl({s * 11.0f, PAD_MOUND, z}, {s * 11.0f, Y0, z}, 0.75f, 0.75f, 12, grey);
        // 固体ロケットを載せる梁と、押さえの柱 4 本
        for (int b = -1; b <= 1; b += 2) {
            mb.Box(s * SHP_SRB + b * 2.55f - 0.5f, s * SHP_SRB + b * 2.55f + 0.5f, Y1 - 2.2f, Y1 - 0.2f, a0, a1, grey);
            for (int c = -1; c <= 1; c += 2) mb.Box(s * SHP_SRB + b * 2.2f - 0.55f, s * SHP_SRB + b * 2.2f + 0.55f, Y1 - 0.2f, Y1 + 1.3f, SHP_ET_Z + c * 1.5f - 0.5f, SHP_ET_Z + c * 1.5f + 0.5f, light);
        }
        // 根元の柱（燃料と電気をつなぐ。主エンジンの両わき）
        const float x0 = s > 0 ? 5.4f : -8.1f;
        mb.Box(x0, x0 + 2.7f, Y1, Y1 + 8.6f, -0.5f, 4.1f, light, PDM_RIBBED);
        mb.OBox({x0 + 1.35f, Y1 + 8.9f, 1.8f}, {1.35f, 0, 0}, {0, 0.5f, 0}, {0, 0, 2.3f}, grey, PDM_PAINT);
        mb.Box(x0 - 0.1f, x0 + 2.8f, Y1 + 4.2f, Y1 + 4.5f, -0.6f, 4.2f, grey);
        mb.Box(s * 4.6f - 0.8f, s * 4.6f + 0.8f, Y1 + 6.4f, Y1 + 7.8f, 0.4f, 2.2f, dark);
        // 水をまく塔（高さ 3.7 m）
        for (float z : {-22.0f, -16.5f, 11.4f}) {
            const float x = s * (z < -20 ? 4.0f : z < 0 ? 11.5f : 9.0f);
            mb.Cyl({x, Y1, z}, {x, Y1 + 2.7f, z}, 0.45f, 0.45f, 12, light);
            mb.Cyl({x, Y1 + 2.7f, z}, {x, Y1 + 3.7f, z}, 0.45f, 1.15f, 14, light, PDM_PAINT, true);
        }
    }
    mb.Rail({{-X, Y1, Zn}, {X, Y1, Zn}, {X, Y1, Zs}, {-X, Y1, Zs}, {-X, Y1, Zn}}, rail);
    mb.Box(12, 17, Y1, Y1 + 2.4f, -31, -26, grey);
    mb.Box(-17, -13, Y1, Y1 + 1.8f, -30, -24, light);
    for (float x : {-19.0f, 19.0f}) for (float z : {-33.0f, 11.5f}) { mb.Cyl({x, Y1, z}, {x, Y1 + 7, z}, 0.12f, 0.1f, 6, light); mb.Box(x - 0.5f, x + 0.5f, Y1 + 7, Y1 + 7.5f, z - 0.3f, z + 0.3f, {255, 244, 220, 255}, PDM_LAMP); }
}

// 骨組みの腕。原点は付け根、+Z が先
inline void ShpTruss(PadMeshBuilder& mb, float len, float w, float h, int n, Color c, float x0 = 0) {
    for (int j = 0; j < n; j++) {
        const float a = len * j / n, b = len * (j + 1) / n;
        for (int s = -1; s <= 1; s += 2) {
            const float x = x0 + s * w;
            mb.Strut({x, 0, a}, {x, 0, b}, 0.24f, c);
            mb.Strut({x, h, a}, {x, h, b}, 0.22f, c);
            mb.Strut({x, 0, j % 2 ? b : a}, {x, h, j % 2 ? a : b}, 0.15f, c);
            mb.Strut({x, 0, b}, {x, h, b}, 0.15f, c);
        }
        mb.Strut({x0 - w, h, b}, {x0 + w, h, b}, 0.15f, c);
        mb.Strut({x0 - w, 0, b}, {x0 + w, 0, b}, 0.15f, c);
    }
}

inline void GenPadShuttle(PadMeshBuilder& mb, PadSite* s, float vx, float vz) {
    const Color grey = {154, 156, 150, 255}, white = {226, 226, 220, 255}, dark = {70, 70, 68, 255}, pipe = {204, 204, 198, 255};
    PadGround(mb, 1, {96, 98, 62, 255});
    s->ground = mb.Take();
    PadCrawlerway(mb, vx, vz, true);
    s->far = mb.Take();
    PadMoundShape(mb, 2);
    PadSurroundings(mb, true);
    ShpWaterTower(mb);
    ShpFixedTower(mb);
    ShpRotatingTower(mb);
    s->site = mb.Take();
    ShpLauncher(mb);
    s->launcher = mb.Take();
    // 乗員の通路: 7 分 24 秒前から 30 秒で 70° 開く
    const float yo = ShpY(-15.2f) - 2.3f, x0 = SHP_X + SHP_W;
    ShpTruss(mb, 17.4f, 0.78f, 2.45f, 7, grey);
    mb.Box(-0.78f, 0.78f, -0.06f, 0.06f, 0, 17.4f, dark);
    mb.Box(-1.5f, 1.5f, -0.2f, 2.8f, 17.4f, 19.6f, white, PDM_RIBBED);
    s->parts.push_back({mb.Take(), {x0 + 0.4f, yo, 0.6f}, PI / 2, PI / 2 - 70 * DEG2RAD, -444, -414, 0, 0, 1});
    // 酸素の排気の腕: 2 分 30 秒前に傘を上げ、1 分 45 秒前までに塔のわきへ
    const float yg = ShpY(-38.5f) + 0.9f;
    ShpTruss(mb, 19.8f, 0.9f, 2.2f, 8, grey);
    for (int e = -1; e <= 1; e += 2) mb.Cyl({e * 0.5f, 0.6f, 0}, {e * 0.5f, 0.6f, 20}, 0.24f, 0.24f, 8, pipe);
    mb.Cyl({0, -2.4f, 22.3f}, {0, 0.2f, 22.3f}, 2.0f, 1.5f, 24, white);
    mb.Cyl({0, 0.2f, 22.3f}, {0, 0.9f, 22.3f}, 1.5f, 0.5f, 24, white, PDM_PAINT, true);
    for (int e = -1; e <= 1; e += 2) mb.Strut({e * 0.9f, 2.2f, 19.8f}, {e * 0.7f, 0.6f, 22.3f}, 0.2f, grey);
    s->parts.push_back({mb.Take(), {x0 + 0.4f, yg, -7.6f}, PI / 2, PI * 0.97f, -125, -105, 0.11f, -150, -126});
    // 水素の排気の管: 離昇と同時に外れて落ちる
    mb.Cyl({0, 0, 0}, {0, 0.5f, 8.4f}, 0.32f, 0.32f, 12, pipe);
    mb.Cyl({0, 0.5f, 8.4f}, {0, 0.5f, 9.0f}, 0.55f, 0.55f, 12, grey, PDM_PAINT, true);
    for (int e = -1; e <= 1; e += 2) mb.Strut({e * 0.5f, -0.3f, 0}, {e * 0.4f, 0.2f, 8.2f}, 0.12f, grey);
    s->parts.push_back({mb.Take(), {-13.4f, PAD_MOUND + 52.7f, SHP_ET_Z}, PI / 2, PI / 2, 0, 1, -1.35f, 0, 2.2f});
}
