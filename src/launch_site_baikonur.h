// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
#pragma once
// バイコヌールの第1発射場（ガガーリン発射台、北緯 45.9203° 東経 63.3422°。1961 年のボストーク 1 号）。launch_site.h から取り込む。
// 台の穴の直径 15.6 m、点検塔の足場の高さ、支えの腕の形と高さは、ソユーズ用の台の図面（サマラ航空宇宙大学の教科書、2007 年）から。火炎溝の輪郭、
// 台の広さ、線路、投光器の塔の場所は OpenStreetMap から。溝の深さは、掘った穴の深さ 45 m と標高データ（Copernicus DEM）から。
// 1961 年の細部、溝の断面、台の中の造り、塔と柱の高さの一部、色、腕の開く速さ、方位に合わせて台を回した向き（45°）は推定。
// ロケットは台の穴に、下の端が地面より 4.8 m 低い所まで沈んで、4 本の腕で肩を支えられて立つ
static const float BKP[][2] = {{-16, -56}, {-13, -62}, {-4, -72}, {20, -86}, {32, -89}, {46, -88}, {98, -74}, {150, -59}, {190, -40}, {231, -21}, {239, -13}, {241, 2}, {241, 14}, {237, 19},
                               {196, 25}, {168, 35}, {141, 54}, {107, 73}, {78, 86}, {67, 95}, {61, 91}, {37, 90}, {4, 89}, {-8, 85}, {-14, 77}, {-22, 56}, {-24, 26}, {-21, -14}};   // 溝の縁（東, 南）
static const int BKP_N = sizeof BKP / sizeof BKP[0];
static const float BK_DEEP = 42, BK_X0 = -21, BK_X1 = 26, BK_Z0 = -18, BK_Z1 = 25, BK_UNDER = -12;   // 溝の深さ、台の範囲、台の下の面

inline Vector3 BkFloor(float x, float z) {   // 溝の縁の点の下の、底の縁
    const float fx = std::max(-9.0f, std::min(228.0f, x)), k = std::max(0.0f, (fx - 45) / 195), w = 17 - 9 * k;
    return {fx, -BK_DEEP * (1 - k), std::max(-w, std::min(w, z))};
}
// 溝のまわりの地面。mask: 見えないふた（遠くまで）
inline void BkGround(PadMeshBuilder& mb, float y, Color c, bool mask) {
    const Vector2 o = {80, 0};
    const float R[] = {0, 0.06f, 0.16f, 0.32f, 0.55f, 1.0f}, far = mask ? 4000.0f : 640.0f;
    for (int i = 0; i < BKP_N; i++)
        for (int r = 0; r + 1 < (mask ? 2 : 6); r++) {
            auto P = [&](int j, float t) {
                const float *p = BKP[j % BKP_N], dx = p[0] - o.x, dz = p[1] - o.y, l = sqrtf(dx * dx + dz * dz), q = l + (far - l) * t;
                return Vector3{o.x + dx / l * q, y, o.y + dz / l * q};
            };
            const float a = mask ? 0 : R[r], b = mask ? 1 : R[r + 1];
            for (int s = 0; s < 3; s++) {   // 縁に沿って 3 つに分け、外側の丸みを出す
                auto Q = [&](float t, float u) { const Vector3 A = P(i, t), B = P(i + 1, t); Vector3 v = Vector3Lerp(A, B, u); if (t > 0.5f) { const float dx = v.x - o.x, dz = v.z - o.y, l = sqrtf(dx * dx + dz * dz); v.x = o.x + dx / l * far, v.z = o.y + dz / l * far; } return v; };
                mb.Quad(Q(b, s / 3.0f), Q(a, s / 3.0f), Q(a, (s + 1) / 3.0f), Q(b, (s + 1) / 3.0f), c, PDM_GROUND);
            }
        }
}
// 四角い骨組み: 両端の 4 隅を結ぶ
inline void BkTruss(PadMeshBuilder& mb, const Vector3 (&a)[4], const Vector3 (&b)[4], int n, float t, Color c) {
    for (int k = 0; k < 4; k++) mb.Strut(a[k], b[k], t, c);
    for (int i = 0; i < n; i++)
        for (int k = 0; k < 4; k++) {
            const Vector3 p = Vector3Lerp(a[k], b[k], (float)i / n), q = Vector3Lerp(a[(k + 1) % 4], b[(k + 1) % 4], (float)(i + 1) / n), r = Vector3Lerp(a[k], b[k], (float)(i + 1) / n);
            mb.Strut(r, q, t * 0.55f, c);
            if ((i + k) % 2) mb.Strut(p, q, t * 0.5f, c); else mb.Strut(Vector3Lerp(a[(k + 1) % 4], b[(k + 1) % 4], (float)i / n), r, t * 0.5f, c);
        }
}
inline void GenPadBaikonur(PadMeshBuilder& mb, PadSite* site) {
    const Color conc = {186, 178, 162, 255}, slope = {158, 146, 124, 255}, scorch = {96, 88, 78, 255}, dark = {48, 45, 42, 255}, green = {118, 128, 116, 255}, steel = {150, 154, 152, 255}, rail = {96, 84, 74, 255},
                grey = {172, 174, 170, 255}, yellow = {196, 168, 92, 255}, lamp = {255, 246, 226, 255};
    BkGround(mb, -0.12f, {150, 128, 96, 255}, false);
    site->ground = mb.Take();
    BkGround(mb, -0.25f, conc, true);
    site->mask = mb.Take();
    // 火炎溝: 斜面と底。底は東へ上り、地面に出る
    for (int i = 0; i < BKP_N; i++) {
        const float *p = BKP[i], *q = BKP[(i + 1) % BKP_N];
        for (int s = 0; s < 2; s++) {
            auto E = [&](float u) { return Vector3{p[0] + (q[0] - p[0]) * u, -0.12f, p[1] + (q[1] - p[1]) * u}; };
            const Vector3 a = E(s / 2.0f), b = E((s + 1) / 2.0f), fa = BkFloor(a.x, a.z), fb = BkFloor(b.x, b.z);
            for (int k = 0; k < 4; k++) {
                const float t0 = k / 4.0f, t1 = (k + 1) / 4.0f;
                const float d = 1 - 0.10f * k;
                mb.Quad(Vector3Lerp(a, fa, t0), Vector3Lerp(b, fb, t0), Vector3Lerp(b, fb, t1), Vector3Lerp(a, fa, t1), {(unsigned char)(slope.r * d), (unsigned char)(slope.g * d), (unsigned char)(slope.b * d), 255}, PDM_CONCRETE);
            }
        }
    }
    for (int k = 0; k < 24; k++) {
        const float x0 = -9 + 237 * k / 24.0f, x1 = -9 + 237 * (k + 1) / 24.0f, m = std::min(1.0f, std::max(0.0f, (x0 - 30) / 130));
        const Color c = {(unsigned char)(scorch.r + (slope.r - scorch.r) * m), (unsigned char)(scorch.g + (slope.g - scorch.g) * m), (unsigned char)(scorch.b + (slope.b - scorch.b) * m), 255};
        mb.Quad(BkFloor(x0, -99), BkFloor(x0, 99), BkFloor(x1, 99), BkFloor(x1, -99), c, PDM_CONCRETE);
    }
    // 炎を東へ曲げる、台の下のコンクリートの滑り台
    for (int k = 0; k < 10; k++) {
        auto P = [&](int j, float z) { const float a = PI / 2 * j / 10; return Vector3{-20 + 44 * (1 - cosf(a)), BK_UNDER - (BK_DEEP + BK_UNDER - 0.6f) * sinf(a), z}; };
        mb.Quad(P(k, -13), P(k, 13), P(k + 1, 13), P(k + 1, -13), scorch, PDM_CONCRETE);
        for (float z : {-13.0f, 13.0f}) mb.Quad(P(k, z), P(k + 1, z), {P(k + 1, z).x, -BK_DEEP, z}, {P(k, z).x, -BK_DEEP, z}, slope, PDM_CONCRETE);
    }
    // 台: 溝の上へ張り出した 3 階建ての箱。真ん中に穴。4 本の太い柱で支える
    const float r0 = 7.8f;
    for (int k = 0; k < 48; k++) {
        auto C = [&](int j, float y) { const float a = 2 * PI * j / 48; return Vector3{r0 * cosf(a), y, r0 * sinf(a)}; };
        auto E = [&](int j, float y) { const float a = 2 * PI * j / 48, c = cosf(a), s = sinf(a), tx = c > 0 ? BK_X1 / c : c < 0 ? (BK_X0 - 5) / c : 1e9f, tz = s > 0 ? BK_Z1 / s : s < 0 ? BK_Z0 / s : 1e9f, t = std::min(tx, tz); return Vector3{c * t, y, s * t}; };
        mb.Quad(C(k, 0), C(k + 1, 0), E(k + 1, 0), E(k, 0), conc, PDM_CONCRETE);
        mb.Quad(C(k + 1, BK_UNDER), C(k, BK_UNDER), E(k, BK_UNDER), E(k + 1, BK_UNDER), dark, PDM_CONCRETE);
        mb.Quad(C(k, 0), C(k, BK_UNDER), C(k + 1, BK_UNDER), C(k + 1, 0), scorch, PDM_CONCRETE);
    }
    const Vector2 cs[] = {{BK_X0 - 5, BK_Z0}, {BK_X1, BK_Z0}, {BK_X1, BK_Z1}, {BK_X0 - 5, BK_Z1}};
    for (float x : {BK_X0 - 5, BK_X1}) for (float z : {BK_Z0, BK_Z1}) {   // 四角の隅の三角
        const Vector2 c = {x, z};
        for (float y : {0.0f, BK_UNDER}) {
            Vector3 p[2];
            int n = 0;
            for (int j = 0; j < 48 && n < 2; j++) {
                auto E = [&](int q) { const float a = 2 * PI * q / 48, cc = cosf(a), s = sinf(a), tx = cc > 0 ? BK_X1 / cc : cc < 0 ? (BK_X0 - 5) / cc : 1e9f, tz = s > 0 ? BK_Z1 / s : s < 0 ? BK_Z0 / s : 1e9f, t = std::min(tx, tz); return Vector3{cc * t, y, s * t}; };
                const Vector3 a = E(j), b = E(j + 1);
                if ((fabsf(a.x - x) < 0.01f && fabsf(b.z - z) < 0.01f) || (fabsf(a.z - z) < 0.01f && fabsf(b.x - x) < 0.01f)) p[0] = a, p[1] = b, n = 2;
            }
            if (n == 2) mb.Quad(p[0], {c.x, y, c.y}, {c.x, y, c.y}, p[1], y == 0 ? conc : dark, PDM_CONCRETE);
        }
    }
    for (int k = 0; k < 4; k++) {
        const Vector2 a = cs[k], b = cs[(k + 1) % 4];
        const float L = Vector2Distance(a, b);
        const Vector2 d = {(b.x - a.x) / L, (b.y - a.y) / L}, n = {d.y, -d.x};
        auto P = [&](float u, float y, float o) { return Vector3{a.x + d.x * u + n.x * o, y, a.y + d.y * u + n.y * o}; };
        mb.Quad(P(0, 0, 0), P(L, 0, 0), P(L, BK_UNDER, 0), P(0, BK_UNDER, 0), {146, 138, 124, 255}, PDM_CONCRETE);
        if (k == 3) continue;   // 西は地面につながる
        for (float y : {-0.5f, -4.4f, -8.2f, -11.7f}) mb.Strut(P(0, y, 0.25f), P(L, y, 0.25f), 0.7f, conc, PDM_CONCRETE);
        for (int j = 0; j <= 8; j++) mb.Strut(P(L * j / 8, 0, 0.2f), P(L * j / 8, BK_UNDER, 0.2f), 0.7f, conc, PDM_CONCRETE);
        for (int j = 0; j < 8; j++) for (int f = 0; f < 3; f++) {   // 階ごとの開いた所
            const float u = L * (j + 0.5f) / 8, y = -2.5f - 3.8f * f, w = L / 22;
            if ((j * 3 + f + k) % 4 == 0) continue;
            mb.Quad(P(u - w, y + 1.1f, 0.06f), P(u + w, y + 1.1f, 0.06f), P(u + w, y - 1.2f, 0.06f), P(u - w, y - 1.2f, 0.06f), dark, PDM_PAINT);
        }
        mb.Rail({P(0.3f, 0, -0.4f), P(L - 0.3f, 0, -0.4f)}, yellow);
    }
    for (float x : {-13.0f, 20.0f}) for (float z : {-15.0f, 21.0f}) {
        const Vector3 f = BkFloor(x, z);
        mb.Box(x - 2.6f, x + 2.6f, f.y - 1, BK_UNDER, z - 2.6f, z + 2.6f, conc, PDM_CONCRETE);
    }
    // 西の広場と線路（ロケットの列車は西から来る）、台の回転を操る部屋、投光器の塔
    mb.Quad({-86, -0.05f, -34}, {-86, -0.05f, 36}, {-24, -0.05f, 36}, {-24, -0.05f, -34}, conc, PDM_CONCRETE);
    for (Vector4 t : {Vector4{-10.4f, 0, -420, 0}, {-24, 14, -260, 14}, {-24, -14, -210, -14}, {-24, 9.6f, -205, 9.2f}})
        for (float s : {-0.76f, 0.76f}) mb.Strut({t.x, 0.06f, t.y + s}, {t.z, 0.06f, t.w + s}, 0.14f, rail);
    for (int k = 0; k < 60; k++) mb.Box(-26 - k * 5.0f - 0.4f, -26 - k * 5.0f + 0.4f, -0.02f, 0.03f, -1.35f, 1.35f, {120, 110, 98, 255});
    mb.Box(-19.5f, -13.5f, 0, 2.7f, 13, 18, conc, PDM_CONCRETE);
    mb.Box(-13.6f, -13.4f, 1.3f, 2.0f, 13.6f, 17.4f, dark);
    for (Vector2 p : {Vector2{91, 99}, {-106, 76}, {-116, -72}, {92, -90}}) {
        PadLattice(mb, {p.x, 0, p.y}, 45, 2.4f, 0.9f, 12, 0.26f, steel);
        const float l = sqrtf(p.x * p.x + p.y * p.y);
        for (int r = 0; r < 2; r++) for (int k = -2; k <= 2; k++) mb.Ball({p.x - p.y / l * 0.9f * k, 45.6f + 0.9f * r, p.y + p.x / l * 0.9f * k}, 0.4f, 10, lamp, PDM_LAMP);
    }
    site->site = mb.Take();
    // 回る輪と、その上の 4 つの土台
    for (int k = 0; k < 40; k++) {
        auto P = [&](int j, float r, float y) { const float a = 2 * PI * j / 40; return Vector3{r * cosf(a), y, r * sinf(a)}; };
        const Color c = k % 2 ? green : Color{110, 120, 108, 255};
        mb.Quad(P(k, 7.7f, 1.9f), P(k + 1, 7.7f, 1.9f), P(k + 1, 10.3f, 1.9f), P(k, 10.3f, 1.9f), c, PDM_PAINT);
        mb.Quad(P(k, 10.3f, 1.9f), P(k + 1, 10.3f, 1.9f), P(k + 1, 10.3f, 0.3f), P(k, 10.3f, 0.3f), c, PDM_PAINT);
        mb.Quad(P(k, 7.7f, 0.0f), P(k + 1, 7.7f, 0.0f), P(k + 1, 7.7f, 1.9f), P(k, 7.7f, 1.9f), dark, PDM_PAINT);
        mb.Strut(P(k, 10.9f, 0.15f), P(k + 1, 10.9f, 0.15f), 0.4f, dark);
    }
    for (int k = 0; k < 4; k++) {
        const float a = PI / 2 * k;
        const PadTurned B({0, 0, 0}, -sinf(a), -cosf(a));
        B.Box(mb, 7.6f, 10.0f, 1.9f, 5.7f, -1.9f, 1.9f, green, PDM_RIBBED);
        B.Box(mb, 7.4f, 10.4f, 5.7f, 5.9f, -2.2f, 2.2f, steel);
        for (float v : {-1.6f, 1.6f}) mb.Strut(B.P(10.4f, 2.0f, v), B.P(11.8f, 4.6f, v), 0.34f, yellow);   // 腕を受け止める緩衝器
    }
    // 点検塔 2 本: 打ち上げの前に左右へ倒してある（ロケットを囲む側が上を向く）
    for (float az : {3 * PI / 4, -PI / 4}) {
        const PadTurned T({0, 0, 0}, -sinf(az), -cosf(az));
        const float y0 = 5.3f, y1 = 7.5f, u0 = 8.6f, u1 = 44.5f, w = 1.1f;
        const Vector3 a[4] = {T.P(u0, y0, -w), T.P(u0, y0, w), T.P(u0, y1, w), T.P(u0, y1, -w)}, b[4] = {T.P(u1, y0, -w), T.P(u1, y0, w), T.P(u1, y1, w), T.P(u1, y1, -w)};
        BkTruss(mb, a, b, 16, 0.24f, grey);
        T.Box(mb, 7.4f, 9.6f, 1.9f, 3.4f, -2.4f, 2.4f, green);
        for (float v : {-1.5f, 1.5f}) {
            mb.Strut(T.P(7.9f, 2.6f, v), T.P(22.5f, y0, v), 0.62f, grey);
            mb.Strut(T.P(7.9f, 3.0f, v), T.P(9.0f, y1, v), 0.4f, grey);
            mb.Strut(T.P(20.5f, y0 - 0.3f, v), T.P(20.5f, 0, v), 0.3f, steel);
        }
        T.Box(mb, 19.6f, 21.4f, 0, 0.3f, -2.2f, 2.2f, steel);
        for (float h : {10.575f, 13.05f, 18.36f, 20.61f, 22.86f, 25.11f, 27.585f, 29.835f, 32.085f, 34.56f}) {   // 足場: 図面の高さ。倒すと立った半円になる
            const float u = 7.7f + (h - 2.4f) * 1.0f;
            const float R = h < 15 ? 2.7f : 2.0f;
            for (int k = 0; k < 8; k++) {
                auto P = [&](int j, float r, float du) { const float t = PI * j / 8; return T.P(u + du, y1 + 2.5f - r * sinf(t), r * cosf(t)); };
                mb.Quad(P(k, R - 0.6f, 0), P(k + 1, R - 0.6f, 0), P(k + 1, R + 0.5f, 0), P(k, R + 0.5f, 0), steel, PDM_PAINT);
                mb.Strut(P(k, R + 0.5f, 1.1f), P(k + 1, R + 0.5f, 1.1f), 0.07f, yellow);
                mb.Strut(P(k, R + 0.5f, 0), P(k, R + 0.5f, 1.1f), 0.07f, yellow);
            }
        }
    }
    site->launcher = mb.Take();
    // 4 本の支えの腕: 根元の軸で外へ倒れる。中心は内側（+Z）9 m、付け根は地面から 6 m
    const float hr = 9.0f, hy = 6.0f;
    for (int k = 0; k < 4; k++) {
        const float a = PI / 2 * k;
        const Vector3 at = {-sinf(a) * hr, hy, -cosf(a) * hr};
        {   // 支えの骨組み（下が広い）と重り、上の輪の 1/4
            const Vector3 p[4] = {{-1.7f, 0.7f, -2.4f}, {1.7f, 0.7f, -2.4f}, {1.5f, 0.1f, -0.3f}, {-1.5f, 0.1f, -0.3f}}, q[4] = {{-0.9f, 9.0f, 4.9f}, {0.9f, 9.0f, 4.9f}, {0.8f, 8.1f, 5.4f}, {-0.8f, 8.1f, 5.4f}};
            BkTruss(mb, p, q, 8, 0.26f, green);
            mb.Box(-2.1f, 2.1f, -0.2f, 1.5f, -3.7f, -2.3f, dark);
            for (int j = 0; j < 8; j++) {
                auto P = [&](int i, float r, float y) { const float t = (-41 + 82.0f * i / 8) * DEG2RAD; return Vector3{r * sinf(t), y, hr - r * cosf(t)}; };
                mb.Quad(P(j, 3.1f, 9.1f), P(j + 1, 3.1f, 9.1f), P(j + 1, 4.4f, 9.1f), P(j, 4.4f, 9.1f), green, PDM_PAINT);
                mb.Quad(P(j, 3.9f, 9.1f), P(j + 1, 3.9f, 9.1f), P(j + 1, 3.9f, 8.2f), P(j, 3.9f, 8.2f), green, PDM_PAINT);
                mb.Quad(P(j, 3.1f, 8.2f), P(j + 1, 3.1f, 8.2f), P(j + 1, 3.1f, 9.1f), P(j, 3.1f, 9.1f), dark, PDM_PAINT);
                for (float y : {9.6f, 10.2f}) mb.Strut(P(j, 4.4f, y), P(j + 1, 4.4f, y), 0.07f, yellow);
                mb.Strut(P(j, 4.4f, 9.1f), P(j, 4.4f, 10.2f), 0.07f, yellow);
            }
            // 機体の肩を支える腕: 真ん中が太い、2 つの角すいを合わせた形
            const Vector3 e0 = {0, 0.0f, 0.5f}, e1 = {0, 8.75f, 7.25f}, d = Vector3Normalize(Vector3Subtract(e1, e0)), s = {1, 0, 0}, n = Vector3CrossProduct(d, s), m = Vector3Lerp(e0, e1, 0.45f);
            for (int j = 0; j < 4; j++) {
                const float t = PI / 4 + PI / 2 * j, t2 = t + PI / 2;
                auto M = [&](float g, float r, float ang) { return Vector3Add(Vector3Lerp(e0, e1, g), Vector3Add(Vector3Scale(s, r * cosf(ang)), Vector3Scale(n, r * sinf(ang)))); };
                mb.Strut(M(0.02f, 0.22f, t), M(0.45f, 0.72f, t), 0.17f, steel);
                mb.Strut(M(0.45f, 0.72f, t), M(0.98f, 0.18f, t), 0.17f, steel);
                for (float g : {0.2f, 0.45f, 0.7f}) { const float r = g < 0.45f ? 0.42f : g < 0.5f ? 0.72f : 0.46f; mb.Strut(M(g, r, t), M(g, r, t2), 0.11f, steel); }
                (void)m;
            }
            mb.Ball(e1, 0.3f, 12, dark);
            mb.Ball(e0, 0.45f, 12, dark);
        }
        site->parts.push_back({mb.Take(), at, a, a, 0, 1, 1.22f, 0.15f, 3.6f});
        // 機体の下の端を押さえる案内の腕: 離昇すると下へ垂れる
        for (float x : {-0.5f, 0.5f}) mb.Strut({x * 1.6f, 0, 0}, {x * 0.7f, -4.1f, 3.1f}, 0.24f, steel);
        for (float t : {0.25f, 0.5f, 0.75f}) mb.Strut({-0.8f + 0.45f * t, -4.1f * t, 3.1f * t}, {0.8f - 0.45f * t, -4.1f * t, 3.1f * t}, 0.16f, steel);
        mb.Box(-0.55f, 0.55f, -4.5f, -3.7f, 2.9f, 3.5f, dark);
        site->parts.push_back({mb.Take(), {-sinf(a) * 7.4f, 0.2f, -cosf(a) * 7.4f}, a, a, 0, 1, -0.62f, 0.1f, 1.4f});
    }
    // 電線と燃料の柱（北東）: 高い柱は点火の前に、低い柱は離昇と同時に倒れる
    const float az = -PI / 4;
    auto mast = [&](float r, float h, float in, float w, float t0, float t1, float tilt, float side) {
        const Vector3 p[4] = {{-w, 0, -w}, {w, 0, -w}, {w, 0, w}, {-w, 0, w}}, q[4] = {{-w * 0.6f, h, in - w * 0.6f}, {w * 0.6f, h, in - w * 0.6f}, {w * 0.6f, h, in + w * 0.6f}, {-w * 0.6f, h, in + w * 0.6f}};
        BkTruss(mb, p, q, (int)(h / 2.2f), 0.2f, grey);
        for (int j = 1; j <= 3; j++) { const float y = h * j / 3.0f, z = in * j / 3.0f; mb.Box(-w * 1.3f, w * 1.3f, y - 0.1f, y + 0.05f, z - w, z + w + 0.5f, steel); }
        for (float x : {-0.3f, 0.0f, 0.3f}) mb.Strut({x, 0.3f, w + 0.1f}, {x * 0.7f, h, in + w * 0.6f + 0.1f}, 0.13f, dark);
        const float c = cosf(az + PI / 2), s = sinf(az + PI / 2);
        site->parts.push_back({mb.Take(), {sinf(-az) * r - s * side, 1.9f, -cosf(az) * r - c * side}, az, az, 0, 1, tilt, t0, t1});
    };
    mast(9.7f, 25.5f, 5.4f, 0.85f, -42, -24, 0.95f, 0);
    mast(8.6f, 14.5f, 3.6f, 0.5f, 0.1f, 2.4f, 0.95f, 2.4f);
}
