// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 今の発射場の形: ケネディ宇宙センター 39B（SLS）と、種子島宇宙センター 吉信第2射点（H3）。launch_site.h の中で読み込む
#pragma once
//
// 39B: NASA の資料（FS-2024-11-997-KSC、FS-2021-08-727-KSC）から、移動発射台の台は 25 ft × 165 ft × 135 ft で 22 ft の支えの上、
// 塔は 40 ft 角・高さ約 345 ft で床は 20 ft ごと、腕の高さは台の上から 140・180・200・240・274・280 ft、機体の根元の柱は約 33 ft、
// 固体ロケットの支えは 8 本・5 ft。避雷塔 3 本と給水塔の場所と高さ、塔の骨組み、配管は写真からの目安。
// 種子島: JAXA の資料から、避雷鉄塔は 75.5 m、移動発射台は幅 22 m・奥行き 25.4 m（ML3。ML5 はほぼ同じ大きさ）、マストは約 66 m、
// 発射台に載せた H3 の先は地上 約 64 m（フェアリングの短い形）、組立棟は 81 × 64 × 34.5 m。塔・マスト・建物・タンクの場所と形は
// 写真からの目安

// 四角い骨組みの塔（下の幅の半分 w0 から上 w1 へ）。band: 赤と白に塗り分ける段の数（0 は col だけ）
inline void PadLattice(PadMeshBuilder& mb, Vector3 o, float h, float w0, float w1, int n, float thick, Color col, int band = 0) {
    const float C[4][2] = {{-1, 1}, {1, 1}, {1, -1}, {-1, -1}};
    for (int k = 0; k < n; k++) {
        const float a = (float)k / n, b = (float)(k + 1) / n, wa = w0 + (w1 - w0) * powf(a, 0.75f), wb = w0 + (w1 - w0) * powf(b, 0.75f), t = thick * (1 - 0.5f * a);
        const Color c = band ? (((int)(a * band)) % 2 ? Color{232, 230, 224, 255} : Color{198, 62, 44, 255}) : col;
        for (int f = 0; f < 4; f++) {
            const float *p = C[f], *q = C[(f + 1) % 4];
            const Vector3 pa = {o.x + p[0] * wa, o.y + h * a, o.z + p[1] * wa}, pb = {o.x + p[0] * wb, o.y + h * b, o.z + p[1] * wb},
                          qa = {o.x + q[0] * wa, o.y + h * a, o.z + q[1] * wa}, qb = {o.x + q[0] * wb, o.y + h * b, o.z + q[1] * wb};
            mb.Strut(pa, pb, t, c);
            mb.Strut(pb, qb, t * 0.6f, c);
            mb.Strut(pa, qb, t * 0.45f, c);
            mb.Strut(qa, pb, t * 0.45f, c);
        }
    }
}

// 39B のまわり: 避雷塔 3 本と間の線、給水塔、増設された液体水素の球形タンク
inline void PadTowers39B(PadMeshBuilder& mb) {
    const Vector3 at[3] = {{126, 0, 22}, {-152, 0, 0}, {-90, 0, 105}};
    const Color steel = {186, 188, 186, 255}, white = {238, 238, 234, 255};
    for (const Vector3& p : at) {
        PadLattice(mb, p, 152, 10.5f, 2.6f, 17, 0.8f, steel);
        mb.Cyl({p.x, 150, p.z}, {p.x, 181, p.z}, 1.3f, 0.8f, 10, white);
        mb.Cyl({p.x, 181, p.z}, {p.x, 184, p.z}, 0.1f, 0.05f, 5, steel);
        for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) mb.Box(p.x + a * 10.5f - 2, p.x + a * 10.5f + 2, 0, 1.2f, p.z + b * 10.5f - 2, p.z + b * 10.5f + 2, {176, 170, 156, 255}, PDM_CONCRETE);
    }
    for (int k = 0; k < 3; k++) {   // たるんだ線
        const Vector3 a = at[k], b = at[(k + 1) % 3];
        for (int j = 0; j < 16; j++) {
            auto P = [&](float t) { return Vector3{a.x + (b.x - a.x) * t, 182 - 12 * 4 * t * (1 - t), a.z + (b.z - a.z) * t}; };
            mb.Strut(P(j / 16.0f), P((j + 1) / 16.0f), 0.10f, {120, 122, 124, 255});
        }
    }
    const float x = 110, z = -35;
    mb.Cyl({x, 0, z}, {x, 74, z}, 1.6f, 1.6f, 16, white);
    for (int k = 0; k < 8; k++) {
        const float t = 2 * PI * k / 8, t2 = 2 * PI * (k + 1) / 8, c = cosf(t) * 6.4f, s = sinf(t) * 6.4f;
        mb.Cyl({x + c, 0, z + s}, {x + c, 74, z + s}, 0.45f, 0.45f, 8, white);
        for (float y : {18.0f, 37.0f, 56.0f}) mb.Strut({x + c, y, z + s}, {x + cosf(t2) * 6.4f, y, z + sinf(t2) * 6.4f}, 0.35f, white);
    }
    const float R[] = {2, 5.5f, 7.6f, 8.2f, 7.6f, 5.0f, 0.4f}, Y[] = {72, 73.5f, 76, 79.5f, 83, 86, 88};
    for (int k = 0; k < 6; k++) mb.Cyl({x, Y[k], z}, {x, Y[k + 1], z}, R[k], R[k + 1], 28, white);
    mb.Ball({410, 15.5f, -262}, 12.6f, 36, {238, 238, 232, 255});
    for (int k = 0; k < 12; k++) {
        const float t = 2 * PI * k / 12;
        mb.Cyl({410 + cosf(t) * 12.4f, 0, -262 + sinf(t) * 12.4f}, {410 + cosf(t) * 12.4f, 15.5f, -262 + sinf(t) * 12.4f}, 0.42f, 0.42f, 8, {200, 200, 194, 255});
    }
}

// 塔から機体へ渡す腕（長さ len、高さ h、幅の半分 w）。原点は付け根で、+Z がロケットの軸へ向く向き。room: 先の部屋
inline void PadArmNow(PadMeshBuilder& mb, float len, float h, float w, bool room) {
    const Color grey = {176, 180, 182, 255}, dark = {92, 96, 98, 255}, hose = {206, 206, 200, 255};
    const int n = 6;
    for (int j = 0; j < n; j++) {
        const float a = len * j / n, b = len * (j + 1) / n;
        for (int s = -1; s <= 1; s += 2) {
            for (float y : {-h / 2, h / 2}) mb.Strut({s * w, y, a}, {s * w, y, b}, 0.22f, grey);
            mb.Strut({s * w, j % 2 ? h / 2 : -h / 2, a}, {s * w, j % 2 ? -h / 2 : h / 2, b}, 0.14f, grey);
            mb.Strut({s * w, -h / 2, b}, {s * w, h / 2, b}, 0.14f, grey);
        }
        mb.Strut({-w, h / 2, b}, {w, h / 2, b}, 0.14f, grey);
    }
    mb.Box(-w, w, -h / 2 - 0.06f, -h / 2 + 0.06f, 0, len, dark);
    mb.Box(-0.5f, 0.5f, -h / 2, h / 2, -0.4f, 0.4f, dark);
    if (room) {
        mb.Box(-1.7f, 1.7f, -h / 2 - 0.2f, h / 2 + 0.3f, len, len + 2.4f, {232, 232, 228, 255});
        mb.Box(-1.2f, 1.2f, -h / 2, h / 2, len + 2.4f, len + 2.6f, {46, 92, 176, 255});
        for (int s = -1; s <= 1; s += 2) mb.Box(s * w - 0.04f, s * w + 0.04f, -h / 2 + 0.2f, h / 2, 0.6f, len, {206, 208, 206, 255});
    } else {
        for (int j = 0; j < 4; j++) mb.Cyl({-0.6f + 0.4f * j, -h / 2 + 0.3f, 0.2f}, {-0.6f + 0.4f * j, -h / 2 + 0.4f, len - 0.3f}, 0.14f, 0.14f, 6, j % 2 ? hose : grey);
        mb.Box(-w, w, -h / 2, h * 0.3f, len - 1.3f, len - 0.1f, dark);
        for (int j = 0; j < 3; j++) mb.Cyl({-0.6f + 0.6f * j, -0.2f, len - 0.2f}, {-0.6f + 0.6f * j, 0.1f, len + 0.4f}, 0.13f, 0.1f, 6, hose);
    }
}

// SLS の移動発射台（ML1）: 台、塔、腕、機体の根元の柱
inline void GenSlsLauncher(PadMeshBuilder& mb, PadSite* site) {
    const Color body = {92, 97, 101, 255}, deck = {126, 124, 118, 255}, steel = {184, 188, 190, 255}, steel2 = {140, 146, 150, 255}, dark = {66, 70, 74, 255},
                plate = {112, 122, 128, 255}, yellow = {206, 170, 62, 255}, pipe = {206, 208, 206, 255};
    const float Y0 = PAD_DECK0, Y1 = PAD_DECK, X = 20.6f, Zn = -36.5f, Zs = 13.8f, hx = 9.2f, hz = 4.8f;
    mb.Box(-X, X, Y0, Y1, Zn, -hz, body, PDM_RIBBED);
    mb.Box(-X, X, Y0, Y1, hz, Zs, body, PDM_RIBBED);
    mb.Box(-X, -hx, Y0, Y1, -hz, hz, body, PDM_RIBBED);
    mb.Box(hx, X, Y0, Y1, -hz, hz, body, PDM_RIBBED);
    mb.Box(-X, X, Y1, Y1 + 0.06f, Zn, -hz, deck);
    mb.Box(-X, X, Y1, Y1 + 0.06f, hz, Zs, deck);
    mb.Box(-X, -hx, Y1, Y1 + 0.06f, -hz, hz, deck);
    mb.Box(hx, X, Y1, Y1 + 0.06f, -hz, hz, deck);
    for (float y : {Y0 + 0.3f, Y1 - 0.25f})
        for (int s = -1; s <= 1; s += 2) {
            mb.Box(s * (X + 0.12f) - 0.12f, s * (X + 0.12f) + 0.12f, y - 0.2f, y + 0.2f, Zn, Zs, steel2);
            mb.Box(-X, X, y - 0.2f, y + 0.2f, (s < 0 ? Zn : Zs) - 0.12f, (s < 0 ? Zn : Zs) + 0.12f, steel2);
        }
    mb.Rail({{-X, Y1, Zn}, {X, Y1, Zn}, {X, Y1, Zs}, {-X, Y1, Zs}, {-X, Y1, Zn}}, yellow);
    for (int s = -1; s <= 1; s += 2) {
        for (float z : {-32.0f, -11.0f, 10.5f}) {   // 支えの台 6 つ
            mb.Cyl({s * 16.5f, PAD_MOUND, z}, {s * 16.5f, Y0, z}, 1.1f, 1.0f, 14, steel2);
            mb.Box(s * 16.5f - 2.2f, s * 16.5f + 2.2f, PAD_MOUND, PAD_MOUND + 0.8f, z - 2.2f, z + 2.2f, dark);
        }
        // 東西の足場と配管
        PadLattice(mb, {s * 25.0f, PAD_MOUND, -22}, 14.5f, 3.0f, 3.0f, 4, 0.4f, steel);
        for (int k = 0; k < 5; k++) mb.Cyl({s * (X + 0.7f), Y0 + 0.9f + 1.2f * k, Zn + 2}, {s * (X + 0.7f), Y0 + 0.9f + 1.2f * k, Zs - 4 - 3 * (k % 3)}, 0.22f + 0.1f * (k % 2), 0.22f + 0.1f * (k % 2), 8, pipe);
        mb.Box(s * 15.5f - 2, s * 15.5f + 2, Y1, Y1 + 2.8f, -20, -14, steel2);
        for (int a = -1; a <= 1; a += 2)            // 固体ロケットの支え
            for (int b = -1; b <= 1; b += 2) mb.Cyl({s * 6.4f + a * 1.35f, Y1, b * 1.35f}, {s * 6.4f + a * 1.2f, Y1 + 1.5f, b * 1.2f}, 0.42f, 0.30f, 10, plate, PDM_PAINT, true);
        for (float z : {-1.0f, 1.0f}) mb.Box(s * 10.8f - 1.2f, s * 10.8f + 1.2f, Y1, Y1 + 1.6f, z * 3.2f - 0.7f, z * 3.2f + 0.7f, steel2);   // 水の噴き出し口
    }
    mb.Box(-X - 3.4f, -X - 0.2f, Y0 - 1, Y1 + 8, -33, -28, {214, 216, 214, 255}, PDM_RIBBED);   // 昇降機の塔
    // 塔: 40 ft 角、20 ft ごとの床。下の 20 m は脚が開く
    const float zt = -26.5f, w = 6.1f, step = 6.096f, kink = 20.0f;
    const int L = 17;
    const float C[4][2] = {{-1, 1}, {1, 1}, {1, -1}, {-1, -1}};
    for (int k = 0; k < L; k++) {
        const float ya = Y1 + step * k, yb = ya + step;
        for (int f = 0; f < 4; f++) {
            const float *p = C[f], *q = C[(f + 1) % 4];
            const Vector3 pa = {p[0] * w, ya, zt + p[1] * w}, pb = {p[0] * w, yb, zt + p[1] * w}, qa = {q[0] * w, ya, zt + q[1] * w}, qb = {q[0] * w, yb, zt + q[1] * w}, m = Vector3Lerp(pa, qa, 0.5f);
            mb.Strut(pa, pb, 0.75f, steel);
            mb.Strut(pb, qb, 0.5f, steel);
            mb.Strut(pb, m, 0.36f, steel);
            mb.Strut(qb, m, 0.36f, steel);
            const Vector3 n = {(p[0] + q[0]) / 2, 0, (p[1] + q[1]) / 2};
            const Vector3 e0 = {pb.x + n.x * 1.3f, yb, pb.z + n.z * 1.3f}, e1 = {qb.x + n.x * 1.3f, yb, qb.z + n.z * 1.3f};
            mb.Rail({e0, e1}, steel2);
        }
        mb.Box(-w - 1.3f, w + 1.3f, yb - 0.12f, yb, zt - w - 1.3f, zt + w + 1.3f, {118, 122, 124, 255});
        // 昇降機と階段の囲い（北西の柱沿い）、床の上の機器
        mb.Box(-w + 0.4f, -w + 5.2f, ya, yb - 0.1f, zt - w + 0.4f, zt - w + 4.8f, plate, PDM_RIBBED);
        const int g = (k * 7 + 2) % 5;
        mb.Box(-0.2f, 3.0f + 0.4f * g, ya, ya + 2.2f + 0.3f * g, zt - 4.6f, zt - 1.6f, g % 2 ? steel2 : Color{162, 160, 150, 255});
        if (g != 1) mb.Box(2.0f, 5.2f, ya, ya + 2.6f, zt + 1.0f, zt + 4.2f, g % 2 ? plate : Color{198, 198, 190, 255});
        if (k % 3 != 1) mb.Box(-4.6f, -1.4f, ya, ya + 1.9f, zt + 1.6f, zt + 4.6f, dark);
        for (int s = -1; s <= 1; s += 2) mb.Box(s * (w + 1.0f) - 0.3f, s * (w + 1.0f) + 0.3f, yb + 2.6f, yb + 3.0f, zt + 3.7f, zt + 4.3f, {255, 244, 224, 255}, PDM_LAMP);
    }
    for (int f = 0; f < 4; f++) {   // 開いた脚と筋かい
        const float *p = C[f], *q = C[(f + 1) % 4];
        auto foot = [&](const float* c) { return Vector3{c[0] * 14.0f, Y1, zt + (c[1] > 0 ? w + 2.6f : -w - 3.4f)}; };
        auto head = [&](const float* c) { return Vector3{c[0] * w, Y1 + kink, zt + c[1] * w}; };
        for (int j = 0; j < 3; j++) {
            const float a = j / 3.0f, b = (j + 1) / 3.0f;
            const Vector3 pa = Vector3Lerp(foot(p), head(p), a), pb = Vector3Lerp(foot(p), head(p), b), qa = Vector3Lerp(foot(q), head(q), a), qb = Vector3Lerp(foot(q), head(q), b), m = Vector3Lerp(pb, qb, 0.5f);
            mb.Strut(pa, pb, 1.0f, steel);
            mb.Strut(pb, qb, 0.5f, steel);
            mb.Strut(pa, m, 0.5f, steel);
            mb.Strut(qa, m, 0.5f, steel);
        }
    }
    for (int k = 0; k < 9; k++) {   // 立ち上がる配管
        const float r = k % 3 == 0 ? 0.30f : 0.16f, top = Y1 + 100 - 7.0f * (k % 6);
        mb.Cyl({-4.8f + 1.1f * k, Y1 + 1, zt - w - 0.5f}, {-4.8f + 1.1f * k, top, zt - w - 0.5f}, r, r, 6, k % 4 == 1 ? Color{172, 66, 52, 255} : pipe);
        mb.Cyl({w + 0.5f, Y1 + 1, zt - 4.8f + 0.8f * k}, {w + 0.5f, top - 9, zt - 4.8f + 0.8f * k}, r, r, 6, k % 4 == 2 ? Color{172, 66, 52, 255} : pipe);
    }
    const float yt = Y1 + step * L;
    mb.Box(-w + 0.4f, -w + 5.2f, yt, yt + 4.2f, zt - w + 0.4f, zt - w + 4.8f, plate, PDM_RIBBED);
    mb.Rail({{-w, yt, zt - w}, {w, yt, zt - w}, {w, yt, zt + w}, {-w, yt, zt + w}, {-w, yt, zt - w}}, steel);
    mb.Cyl({w - 1, yt, zt - w + 1}, {w - 1, yt + 7, zt - w + 1}, 0.12f, 0.06f, 6, steel);
    mb.Box(-0.4f, 0.4f, yt + 4.2f, yt + 4.8f, zt - 5, zt - 4.4f, {255, 60, 40, 255}, PDM_LAMP);
    site->launcher = mb.Take();
    // 腕: 高さ（台の上から）、触れる所の機体の半径、西（-1）か東（1）の付け根、動く秒
    struct Arm { float lv, r, h, side, open, t0, t1; bool room; };
    const Arm A[] = {{42.7f, 4.2f, 2.6f, -1, 118, 0, 3.6f, false}, {54.9f, 4.2f, 2.4f, -1, 118, 0, 3.8f, false}, {61.0f, 4.2f, 1.6f, 1, 0, 0, 0, false},
                     {73.2f, 2.6f, 2.6f, -1, 120, 0, 4.0f, false}, {85.3f, 2.7f, 2.0f, -1, 118, 0, 4.0f, false}, {83.5f, 2.6f, 3.0f, 1, 128, -460, -420, true}};
    for (const Arm& a : A) {
        const float hxA = 6.9f * a.side, hzA = zt + w + 1.0f, dist = sqrtf(hxA * hxA + hzA * hzA), in = atan2f(-hxA, -hzA);
        PadArmNow(mb, dist - a.r - (a.room ? 2.7f : 0.5f), a.h, a.room ? 1.3f : 1.0f, a.room);
        const Vector3 at = {hxA, Y1 + a.lv, hzA};
        if (a.open > 0) site->parts.push_back({mb.Take(), at, in, (float)(a.side * a.open * PI / 180), a.t0, a.t1, 0, 0, 1});
        else site->parts.push_back({mb.Take(), at, in, in, 0, 1, -1.25f, -0.2f, 2.2f});   // 機体の揺れ止め: 下へ倒れる
    }
    // 機体の根元の柱 2 本: 液体酸素と液体水素。離昇で塔の側へ倒れる
    for (int s = -1; s <= 1; s += 2) {
        mb.OBox({0, 0.9f, 0}, {1.3f, 0, 0}, {0, 0.9f, 0}, {0, 0, 1.8f}, steel2, PDM_PAINT);
        mb.OBox({0, 5.2f, 0}, {1.15f, 0, 0}, {0, 4.4f, 0}, {0, 0, 1.4f}, dark, PDM_RIBBED);
        mb.OBox({0, 9.2f, 1.2f}, {1.0f, 0, 0}, {0, 0.7f, 0}, {0, 0, 2.2f}, plate, PDM_PAINT);
        for (float x : {-0.5f, 0.5f}) mb.Cyl({x, 0.6f, -1.6f}, {x, 8.8f, -1.6f}, 0.22f, 0.22f, 8, pipe);
        site->parts.push_back({mb.Take(), {s * 2.7f, Y1, -8.2f}, 0, 0, 0, 1, 0.42f, -0.1f, 1.8f});
    }
}

// 字を並べた看板（西 = -X を向く面 x の上。z0: 左の端。西から見て左が北）。size: 字の高さ
inline void PadSign(PadMeshBuilder& mb, float x, float y, float z0, float size, const char* t, float thick, Color c) {
    for (int i = 0; t[i]; i++)
        for (const auto& l : GlyphLines(t[i]))
            for (size_t k = 0; k + 1 < l.size(); k++)
                mb.Strut({x, y + l[k].y * size, z0 + (l[k].x + 0.95f * i) * size}, {x, y + l[k + 1].y * size, z0 + (l[k + 1].x + 0.95f * i) * size}, thick, c);
}
// 避雷鉄塔 2 本（赤と白）。吉信の 2 つの射点で同じ形と配置
inline void PadTowersTnsc(PadMeshBuilder& mb, float x, float z) {
    const Color conc = {176, 174, 164, 255}, white = {226, 228, 226, 255};
    for (int s = -1; s <= 1; s += 2) {
        const Vector3 o = {x - 19, 3, z + s * 22.0f};
        mb.Box(o.x - 7.5f, o.x + 7.5f, 0, 3, o.z - 7.5f, o.z + 7.5f, conc, PDM_CONCRETE);
        PadLattice(mb, o, 67, 5.6f, 0.9f, 15, 0.55f, white, 7);
        mb.Cyl({o.x, 69, o.z}, {o.x, 75.5f, o.z}, 0.16f, 0.05f, 6, {198, 62, 44, 255});
        for (float y : {24.0f, 46.0f, 69.5f}) { const float w = y < 30 ? 3.9f : y < 50 ? 2.5f : 1.4f; mb.Rail({{o.x - w, y, o.z - w}, {o.x + w, y, o.z - w}, {o.x + w, y, o.z + w}, {o.x - w, y, o.z + w}, {o.x - w, y, o.z - w}}, white); }
        mb.Box(o.x - 0.3f, o.x + 0.3f, 70, 70.6f, o.z - 0.3f, o.z + 0.3f, {255, 60, 40, 255}, PDM_LAMP);
    }
}
// 吉信第1射点の点検塔（PST）: 打ち上げの前に東へ下がった姿。灰色の板で囲った部分が西を向き、東側は緑の骨組み。寸法は写真から読んだ目安
inline void PadServiceTower(PadMeshBuilder& mb) {
    const Color grey = {176, 180, 182, 255}, green = {74, 116, 88, 255}, white = {214, 216, 212, 255}, dark = {52, 56, 60, 255}, red = {206, 44, 34, 255}, rust = {150, 108, 80, 255};
    const float x0 = 16, x1 = 23, x2 = 38, w = 8, W = 10.5f, y0 = 16, y1 = 66;
    mb.Box(x0, x1, y0, y1, -w, w, grey);
    for (int k = 1; k < 8; k++) mb.Box(x0 - 0.04f, x0, y0 + 6.25f * k - 0.05f, y0 + 6.25f * k + 0.05f, -w, w, {150, 154, 156, 255});
    for (float z : {-w * 0.5f, 0.0f, w * 0.5f}) mb.Box(x0 - 0.04f, x0, y0, y1, z - 0.05f, z + 0.05f, {150, 154, 156, 255});
    for (int k = 0; k < 3; k++) for (int s = -1; s <= 1; s += 2) mb.Box(x0 - 0.06f, x0, y0 + 8.0f + 12.0f * k, y0 + 10.4f + 12.0f * k, s * 1.4f - 0.35f, s * 1.4f + 0.35f, rust);
    mb.Box(x0 + 1, x2 - 1, 0, 9.5f, -w, w, white, PDM_RIBBED);                       // 足元の台車と機械室
    for (int k = 0; k < 4; k++) mb.Box(x0 + 0.95f, x0 + 1, 4.0f, 5.6f, -6.2f + 3.6f * k, -4.6f + 3.6f * k, dark);
    for (int s = -1; s <= 1; s += 2) mb.Box(x0 - 2, x2 + 2, 0, 1.6f, s * W - 1.2f, s * W + 1.2f, dark);
    const float X[] = {x0 + 0.5f, x1, (x1 + x2) / 2, x2};
    for (int s = -1; s <= 1; s += 2) {
        for (float x : X) mb.Box(x - 0.45f, x + 0.45f, 1.6f, y1 + 1, s * W - 0.45f, s * W + 0.45f, green);
        for (int k = 0; k < 11; k++) {
            const float ya = 1.6f + 5.95f * k, yb = ya + 5.95f;
            mb.Box(X[0], X[3], yb - 0.2f, yb + 0.2f, s * W - 0.25f, s * W + 0.25f, green);
            for (int j = 0; j < 3; j++) mb.Strut({X[j], (k + j) % 2 ? ya : yb, s * W}, {X[j + 1], (k + j) % 2 ? yb : ya, s * W}, 0.28f, green);
            mb.Rail({{X[0], yb, s * (W + 0.6f)}, {X[3], yb, s * (W + 0.6f)}}, green);
        }
        for (int k = 0; k < 4; k++) mb.Cyl({x0 + 3.0f + 1.0f * k, 1.6f, s * (W + 0.5f)}, {x0 + 3.0f + 1.0f * k, y1 - 6.0f * k, s * (W + 0.5f)}, 0.18f, 0.18f, 6, k % 2 ? Color{196, 176, 92, 255} : white);
    }
    for (int k = 1; k < 11; k++) {   // 骨組みの中の床と部屋
        const float y = 1.6f + 5.95f * k;
        mb.Box(x1, x2, y - 0.12f, y + 0.12f, -W, W, {128, 134, 130, 255});
        mb.Strut({x2, y - 5.95f, -W}, {x2, y, 0}, 0.26f, green);
        mb.Strut({x2, y, 0}, {x2, y - 5.95f, W}, 0.26f, green);
        if (k < 7) mb.Box(x1 + 2, x2 - 1.5f, y + 0.15f, y + 4.4f, -W + 1.0f, k % 3 == 0 ? 0.5f : W - 1.0f, k % 2 ? white : grey);
        mb.Box(x1 + 0.4f, x1 + 0.8f, y + 3.4f, y + 3.8f, W - 0.8f, W - 0.4f, {255, 244, 224, 255}, PDM_LAMP);
    }
    mb.Box(x0 - 2, x2 + 1, y1, y1 + 1.2f, -W - 3.0f, W + 3.0f, green);               // 屋上の梁とクレーンのレール
    mb.Rail({{x0 - 2, y1 + 1.2f, -W - 3}, {x0 - 2, y1 + 1.2f, W + 3}, {x2 + 1, y1 + 1.2f, W + 3}, {x2 + 1, y1 + 1.2f, -W - 3}, {x0 - 2, y1 + 1.2f, -W - 3}}, green);
    PadLattice(mb, {x0 + 4, y1 + 1.2f, 0}, 17, 0.9f, 0.6f, 7, 0.16f, white);
    mb.Cyl({x0 + 4, 84, 0}, {x0 + 4, 92, 0}, 0.12f, 0.04f, 6, white);
    mb.Box(x0 + 3.7f, x0 + 4.3f, 84.2f, 84.8f, -0.3f, 0.3f, {255, 60, 40, 255}, PDM_LAMP);
    PadSign(mb, x0 - 0.5f, y1 + 5.4f, 1.6f, 3.0f, "H-IIA", 0.5f, red);
    PadSign(mb, x0 - 0.5f, y1 + 1.8f, 4.6f, 3.0f, "F17", 0.5f, red);
    for (int k = 0; k < 4; k++) mb.Strut({x0, y1 + 1.2f, 1.6f + 4.2f * k}, {x0, y1 + 9, 1.6f + 4.2f * k}, 0.14f, green);
    for (float y : {1.8f, 5.0f, 8.6f}) mb.Strut({x0, y1 + y, 1.4f}, {x0, y1 + y, 14.4f}, 0.12f, green);
}
// 移動発射台 ML1（H-IIA）: 東の 2 本の柱と、その間の梁、上の骨組みと避雷針。寸法は写真から読んだ目安
inline void PadMastsMl1(PadMeshBuilder& mb, PadSite* site, float Y1, const char* no) {
    const Color white = {222, 220, 216, 255}, grey = {168, 172, 176, 255}, steel = {170, 172, 170, 255}, dark = {48, 50, 54, 255}, red = {182, 34, 34, 255};
    const float x = 11.2f, top = Y1 + 28;
    for (int s = -1; s <= 1; s += 2) {
        const float z = s * 9.5f;
        // 先の細くなる四角い柱
        const Vector3 lo[4] = {{x - 2.75f, Y1, z + 2.75f}, {x + 2.75f, Y1, z + 2.75f}, {x + 2.75f, Y1, z - 2.75f}, {x - 2.75f, Y1, z - 2.75f}};
        const Vector3 hi[4] = {{x - 1.85f, top, z + 1.85f}, {x + 1.85f, top, z + 1.85f}, {x + 1.85f, top, z - 1.85f}, {x - 1.85f, top, z - 1.85f}};
        for (int k = 0; k < 4; k++) mb.Quad(lo[k], lo[(k + 1) % 4], hi[(k + 1) % 4], hi[k], white, PDM_PAINT);
        mb.Quad(hi[0], hi[1], hi[2], hi[3], grey, PDM_PAINT);
        for (int k = 0; k < 4; k++) mb.Box(x - 2.72f + 0.14f * k, x - 2.4f + 0.14f * k, Y1 + 2.2f + 5.0f * k, Y1 + 4.4f + 5.0f * k, z - 0.35f, z + 0.35f, dark);
        mb.Rail({{x - 2.2f, top, z - 2.2f}, {x + 2.2f, top, z - 2.2f}, {x + 2.2f, top, z + 2.2f}, {x - 2.2f, top, z + 2.2f}, {x - 2.2f, top, z - 2.2f}}, steel);
        // 号機の札（西の面）
        mb.Box(x - 2.18f, x - 2.02f, Y1 + 20.6f, Y1 + 23.6f, z - 1.9f, z + 1.9f, {240, 240, 236, 255});
        PadSign(mb, x - 2.24f, Y1 + 22.3f, z - 1.62f, 0.72f, "H-IIA", 0.13f, red);
        PadSign(mb, x - 2.24f, Y1 + 20.9f, z - 1.2f, 1.0f, no, 0.18f, red);
        // 上の骨組み。北の柱は高く、機体の上の部分へホースが渡る
        const float h = s < 0 ? 18.0f : 15.0f, w = 1.35f;
        PadLattice(mb, {x + 0.4f, top, z}, h, w, 1.0f, 6, 0.18f, white);
        mb.Box(x - 1.3f, x + 1.0f, top + 5, top + 11.5f, z - 1.0f, z + 1.0f, grey);
        for (float y : {4.6f, 11.6f}) {
            mb.Box(x - 1.9f, x + 2.1f, top + y, top + y + 0.12f, z - 1.9f, z + 1.9f, steel);
            mb.Rail({{x - 1.9f, top + y, z - 1.9f}, {x + 2.1f, top + y, z - 1.9f}, {x + 2.1f, top + y, z + 1.9f}, {x - 1.9f, top + y, z + 1.9f}, {x - 1.9f, top + y, z - 1.9f}}, white);
        }
        PadLattice(mb, {x + 0.4f, top + h, z}, 6, 0.4f, 0.25f, 4, 0.10f, white);
        mb.Cyl({x + 0.4f, top + h + 6, z}, {x + 0.4f, top + h + 14, z}, 0.10f, 0.03f, 6, steel);
        mb.Box(x - 2.4f, x - 1.9f, top - 1.4f, top - 0.9f, z - 0.5f, z + 0.5f, {255, 246, 226, 255}, PDM_LAMP);
    }
    // 2 本の柱の間の、下が弧の梁
    for (int k = 0; k < 10; k++) {
        const float za = -7.4f + 1.48f * k, zb = za + 1.48f, yt = Y1 + 18.6f, w = x - 1.4f, e = x + 1.4f;
        auto low = [&](float z) { return Y1 + 16.0f - 5.0f * (z / 7.4f) * (z / 7.4f); };
        const float ya = low(za), yb = low(zb);
        mb.Quad({w, ya, za}, {w, yb, zb}, {w, yt, zb}, {w, yt, za}, white, PDM_PAINT);
        mb.Quad({e, ya, za}, {e, yt, za}, {e, yt, zb}, {e, yb, zb}, white, PDM_PAINT);
        mb.Quad({w, ya, za}, {e, ya, za}, {e, yb, zb}, {w, yb, zb}, white, PDM_PAINT);
        mb.Quad({w, yt, za}, {w, yt, zb}, {e, yt, zb}, {e, yt, za}, white, PDM_PAINT);
    }
    mb.Rail({{x - 1.4f, Y1 + 18.6f, -7.4f}, {x - 1.4f, Y1 + 18.6f, 7.4f}}, steel);
    site->launcher = mb.Take();
    struct Hose { float s, y, drop, sag, r; Color c; };
    const Hose H[] = {{-1, Y1 + 40, 2.4f, 2.6f, 0.26f, {150, 152, 158, 255}}, {1, Y1 + 38, 2.0f, 2.8f, 0.24f, {168, 170, 176, 255}}, {-1, Y1 + 35.5f, 1.0f, 2.0f, 0.18f, {60, 60, 64, 255}}, {1, Y1 + 27, 1.0f, 1.6f, 0.26f, {150, 92, 58, 255}}};
    for (const Hose& q : H) {
        const float z = q.s * 9.5f, len = sqrtf(x * x + z * z) - 2.15f;
        for (int k = 0; k < 14; k++) {
            auto P = [&](float t) { return Vector3{0, -q.drop * t - q.sag * 4 * t * (1 - t), 1.0f + (len - 1.0f) * t}; };
            mb.Cyl(P(k / 14.0f), P((k + 1) / 14.0f), q.r, q.r, 8, q.c);
        }
        const float a = atan2f(-x, -z);
        site->parts.push_back({mb.Take(), {x, q.y, z}, a, a, 0, 1, -1.15f, 0.0f, 1.9f});
    }
}
// 種子島宇宙センター 吉信射点: 第2射点（H3）と第1射点（H-IIA）。vx, vy, vz は組立棟の場所
inline void GenTanegashima(PadMeshBuilder& mb, PadSite* site, int kind, float vx, float vy, float vz) {
    const Color conc = {176, 174, 164, 255}, white = {226, 228, 226, 255}, grey = {158, 164, 172, 255}, blue = {38, 98, 160, 255}, dark = {48, 50, 54, 255}, silver = {196, 200, 204, 255},
                steel = {170, 172, 170, 255};
    PadGround(mb, 0.16f, {78, 104, 52, 255});
    site->ground = mb.Take();
    // 舗装: 射点のまわりと、組立棟からの道（西へ）
    auto slab = [&](float x0, float x1, float z0, float z1, float y, Color c) { mb.Quad({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0}, c, PDM_CONCRETE); };
    slab(-62, 44, -46, 46, 0.02f, conc);
    slab(-118, -62, -17, 17, 0.02f, conc);
    for (int s = -1; s <= 1; s += 2) slab(-118, -10, s * 9.0f - 2.2f, s * 9.0f + 2.2f, 0.06f, {150, 150, 144, 255});
    PadTowersTnsc(mb, 0, 0);
    if (kind != PAD_TNSC) PadTowersTnsc(mb, -202, -13.9f);   // 西の第2射点の鉄塔
    if (kind == PAD_LP1T) PadServiceTower(mb);
    // 接続の建物（東）、タンク、配管、投光器
    if (kind != PAD_LP1T) {
    mb.Box(20, 33, 0, 9.4f, -13, 11, {206, 206, 198, 255}, PDM_CONCRETE);
    for (int k = 0; k < 4; k++) mb.Box(32.8f, 33.2f, 1, 7.6f, -11.4f + 5.8f * k, -7.2f + 5.8f * k, dark);
    for (int k = 0; k < 4; k++) mb.Box(21.0f + 3.1f * k, 23.2f + 3.1f * k, 1, 7.6f, 10.8f, 11.2f, dark);
    mb.Rail({{20, 9.4f, -13}, {33, 9.4f, -13}, {33, 9.4f, 11}, {20, 9.4f, 11}, {20, 9.4f, -13}}, steel);
    }
    for (int k = 0; k < 5; k++) {
        const float x = 37.0f + 4.6f * (k % 2), z = 16.0f + 4.9f * k, h = 8.5f + 1.5f * (k % 3);
        mb.Cyl({x, 0.8f, z}, {x, h, z}, 1.9f, 1.9f, 20, silver, PDM_PAINT, true);
        mb.Cyl({x, h, z}, {x, h + 0.9f, z}, 1.9f, 0.4f, 20, silver);
    }
    for (int k = 0; k < 2; k++) {   // 冷却水のタンク
        const float x = 2 + 17.0f * k;
        mb.Cyl({x, 0, -36}, {x, 13, -36}, 6, 6, 32, white, PDM_PAINT, true);
        mb.Cyl({x, 13, -36}, {x, 14.4f, -36}, 6, 0.6f, 32, white);
        mb.Cyl({x, 1.6f, -30}, {x * 0.3f, 1.6f, -13}, 0.7f, 0.7f, 12, steel);
    }
    mb.Box(-14, 14, 0, 10.5f, -29.5f, -28, white, PDM_RIBBED);
    // 煙道: 発射台の下から東へ抜ける口
    mb.Box(49, 64, 0, 1.4f, -9, -7.4f, conc, PDM_CONCRETE);
    mb.Box(49, 64, 0, 1.4f, 7.4f, 9, conc, PDM_CONCRETE);
    mb.Quad({49, 0.08f, 7.4f}, {64, 0.08f, 7.4f}, {64, 0.08f, -7.4f}, {49, 0.08f, -7.4f}, {40, 38, 36, 255}, PDM_CONCRETE);
    mb.Quad({-6.5f, 0.09f, 6.5f}, {6.5f, 0.09f, 6.5f}, {6.5f, 0.09f, -6.5f}, {-6.5f, 0.09f, -6.5f}, {30, 28, 27, 255}, PDM_CONCRETE);
    for (Vector2 p : {Vector2{-44, -34}, {-44, 34}, {36, -34}, {30, 42}, kind == PAD_TNSC ? Vector2{-90, 24} : Vector2{-98, 46}, {-90, -24}}) {
        mb.Cyl({p.x, 0, p.y}, {p.x, 18, p.y}, 0.22f, 0.14f, 6, steel);
        mb.Box(p.x - 1.1f, p.x + 1.1f, 18, 18.8f, p.y - 0.4f, p.y + 0.4f, {255, 246, 226, 255}, PDM_LAMP);
    }
    site->site = mb.Take();
    // 移動発射台 ML5（H-IIA は ML1。台は同じ形とした）: ロケットは台の開口部を貫いて立つ。支えの上に載る
    const float Y0 = PAD_DIM[kind].deck0, Y1 = Y0 + 7, Xa = -11, Xb = 14.4f, Z = 11, h = 5.4f;
    for (int a = 0; a < 2; a++) for (int s = -1; s <= 1; s += 2) mb.Box(a ? 10.0f : -10.0f, a ? 13.4f : -6.8f, 0, Y0 + 0.4f, s * 8.6f - 1.7f, s * 8.6f + 1.7f, conc, PDM_CONCRETE);
    mb.Box(Xa, Xb, Y0 + 1.6f, Y1, h, Z, white, PDM_PAINT);
    mb.Box(Xa, Xb, Y0 + 1.6f, Y1, -Z, -h, white, PDM_PAINT);
    mb.Box(Xa, -h, Y0 + 1.6f, Y1, -h, h, white, PDM_PAINT);
    mb.Box(h, Xb, Y0 + 1.6f, Y1, -h, h, white, PDM_PAINT);
    for (int s = -1; s <= 1; s += 2) mb.Box(Xa + 1.4f, Xb - 1.4f, Y0, Y0 + 1.6f, s > 0 ? h : -Z + 1.2f, s > 0 ? Z - 1.2f : -h, dark);   // 下の段は黒
    for (int k = 0; k < 9; k++)      // 側面の柱
        for (int s = -1; s <= 1; s += 2) mb.Box(Xa + 0.3f + 3.1f * k, Xa + 0.5f + 3.1f * k, Y0 + 1.6f, Y1, s * Z - 0.12f, s * Z + 0.12f, {196, 200, 200, 255});
    for (int k = 0; k < 8; k++) mb.Box(Xa - 0.12f, Xa + 0.12f, Y0 + 1.6f, Y1, -Z + 0.3f + 3.05f * k, -Z + 0.5f + 3.05f * k, {196, 200, 200, 255});
    mb.Box(Xa, Xb, Y1, Y1 + 0.05f, h, Z, {168, 170, 166, 255});
    mb.Box(Xa, Xb, Y1, Y1 + 0.05f, -Z, -h, {168, 170, 166, 255});
    mb.Box(Xa, -h, Y1, Y1 + 0.05f, -h, h, {168, 170, 166, 255});
    mb.Box(h, Xb, Y1, Y1 + 0.05f, -h, h, {168, 170, 166, 255});
    mb.Rail({{Xa, Y1, -Z}, {Xb, Y1, -Z}, {Xb, Y1, Z}, {Xa, Y1, Z}, {Xa, Y1, -Z}}, steel);
    for (int k = 0; k < 4; k++) {    // 開口部の側面の、機体の支え
        const float t = PI / 2 * k;
        mb.OBox({cosf(t) * 4.4f, Y1 - 1.6f, sinf(t) * 4.4f}, {cosf(t) * 1.2f, 0, sinf(t) * 1.2f}, {0, 0.7f, 0}, {-sinf(t) * 0.8f, 0, cosf(t) * 0.8f}, grey, PDM_PAINT);
    }
    if (kind != PAD_TNSC) PadMastsMl1(mb, site, Y1, kind == PAD_LP1T ? "F17" : kind == PAD_LP1X ? "F47" : "F26");
    else {
    // マスト 2 本: 下は四角い柱、青い帯、上は丸い柱、その上に骨組みと避雷針
    for (int s = -1; s <= 1; s += 2) {
        const float x = 11.6f, z = s * 7.6f, top = s < 0 ? 55.0f : 47.0f;
        mb.Box(x - 1.7f, x + 1.7f, Y1, 30, z - 1.7f, z + 1.7f, grey);
        mb.Box(x - 1.72f, x + 1.72f, 30, 32, z - 1.72f, z + 1.72f, blue);
        mb.Cyl({x, 32, z}, {x, top, z}, 1.35f, 1.35f, 24, white, PDM_PAINT, true);
        PadLattice(mb, {x, top, z}, 60 - top, 0.8f, 0.5f, s < 0 ? 3 : 7, 0.16f, white);
        mb.Cyl({x, 60, z}, {x, 66, z}, 0.09f, 0.04f, 6, steel);
        for (float y : {top - 8, top - 3}) {   // 作業の台
            mb.Box(x - 2.3f, x + 2.3f, y, y + 0.12f, z - 2.3f, z + 2.3f, steel);
            mb.Rail({{x - 2.3f, y, z - 2.3f}, {x + 2.3f, y, z - 2.3f}, {x + 2.3f, y, z + 2.3f}, {x - 2.3f, y, z + 2.3f}, {x - 2.3f, y, z - 2.3f}}, white);
        }
        mb.Box(x - 2.1f, x + 2.1f, Y1, Y1 + 3, z - 2.4f, z + 2.4f, steel);
        mb.Box(x - 0.25f, x + 0.25f, top + 1, top + 1.5f, z - 0.25f, z + 0.25f, {255, 246, 226, 255}, PDM_LAMP);
    }
    site->launcher = mb.Take();
    // 機体へ渡るホース: 離昇で外れて垂れる
    struct Hose { float s, y, drop, sag, r; Color c; };
    const Hose H[] = {{-1, 57, 3.0f, 3.2f, 0.34f, {150, 92, 58, 255}}, {-1, 53, 3.4f, 2.4f, 0.28f, {54, 54, 58, 255}}, {-1, 50, 3.0f, 2.2f, 0.20f, {60, 60, 64, 255}}, {1, 44, 4.0f, 2.0f, 0.24f, {70, 70, 74, 255}}};
    for (const Hose& q : H) {
        const float x = 11.6f, z = q.s * 7.6f, len = sqrtf(x * x + z * z) - 2.75f;
        for (int k = 0; k < 14; k++) {
            auto P = [&](float t) { return Vector3{0, -q.drop * t - q.sag * 4 * t * (1 - t), 1.2f + (len - 1.2f) * t}; };
            mb.Cyl(P(k / 14.0f), P((k + 1) / 14.0f), q.r, q.r, 8, q.c);
        }
        const float a = atan2f(-x, -z);
        site->parts.push_back({mb.Take(), {x, q.y, z}, a, a, 0, 1, -1.15f, 0.0f, 1.9f});
    }
    }
    // 大型ロケット組立棟（VAB）
    const Color wall = {216, 218, 214, 255};
    mb.Box(vx - 17.2f, vx + 17.2f, vy, vy + 81, vz - 32, vz + 32, wall);
    mb.Box(vx - 17.4f, vx + 17.4f, vy + 74, vy + 76.5f, vz - 32.2f, vz + 32.2f, blue);
    for (int s = -1; s <= 1; s += 2) mb.Box(vx + 17.0f, vx + 17.6f, vy, vy + 70, vz + s * 15.5f - 11, vz + s * 15.5f + 11, {188, 192, 192, 255}, PDM_RIBBED);
    mb.Box(vx - 17, vx + 14, vy, vy + 42, vz + 32, vz + 58, wall);
    site->far = mb.Take();
}
