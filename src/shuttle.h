// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
#pragma once
// スペースシャトル「コロンビア」（初飛行 STS-1、1981 年）: 軌道船、白く塗った外部タンク、固体ロケット 2 本。ship_model.h から取り込む。
// 公表されている寸法: 軌道船 全長 37.24 m・翼幅 23.8 m・貨物室 18.3 x 4.6 m、タンク 46.9 x 8.4 m、固体ロケット 45.46 x 3.71 m。胴体の断面、
// 翼の厚み、細かい部品の位置は写真に合わせた目安。座標: 原点は軌道船の重心、-Z が機首、+Y が背（尾翼）の側、+X が右の翼
const float STS_NOSE = -21.95f, STS_TANK_Y = -7.91f, STS_SRB_X = 6.363f, STS_BASE = 17.56f, STS_ET0 = -38.57f, STS_SRB0 = -27.90f, STS_GEAR_Y = -5.70f, STS_GEAR_Z = 2.03f;
const Color STS_WHITE = {232, 232, 227, 255}, STS_BLACK = {34, 34, 37, 255}, STS_GREY = {122, 124, 128, 255}, STS_RCC = {128, 130, 134, 255}, STS_METAL = {150, 152, 156, 255};
// 胴体の断面: 機首からの長さ、腹・いちばん広い所・背の高さ、半分の幅、背と腹の側の丸みの指数
struct StsSec { float s, yb, yc, yt, w, nt, nb; };
inline StsSec StsAt(float s) {
    static const StsSec T[] = {{0, -0.96f, -0.92f, -0.88f, 0.03f, 2, 2}, {0.06f, -1.14f, -0.93f, -0.70f, 0.24f, 2, 2}, {0.2f, -1.34f, -0.95f, -0.46f, 0.46f, 2, 2}, {0.5f, -1.58f, -1.0f, -0.14f, 0.78f, 2, 2.1f},
        {1.2f, -1.86f, -1.1f, 0.34f, 1.20f, 2, 2.3f}, {2.4f, -2.07f, -1.25f, 0.88f, 1.66f, 2.1f, 2.6f}, {3.8f, -2.18f, -1.4f, 1.34f, 2.04f, 2.2f, 3.0f}, {5.1f, -2.24f, -1.5f, 1.72f, 2.33f, 2.3f, 3.4f},
        {6.6f, -2.28f, -1.55f, 2.96f, 2.55f, 2.4f, 4.0f}, {7.5f, -2.29f, -1.55f, 3.18f, 2.62f, 2.6f, 4.2f}, {8.79f, -2.30f, -1.55f, 3.24f, 2.66f, 2.7f, 4.5f}, {27.2f, -2.30f, -1.55f, 3.24f, 2.66f, 2.7f, 5.0f},
        {29.0f, -2.28f, -1.5f, 3.14f, 2.66f, 2.8f, 5.0f}, {31.0f, -2.15f, -1.4f, 2.85f, 2.62f, 3.0f, 5.0f}};
    const int n = sizeof T / sizeof T[0];
    int k = 1;
    while (k < n - 1 && T[k].s < s) k++;
    const StsSec &a = T[k - 1], &b = T[k];
    const float u = fmaxf(0, fminf(1, (s - a.s) / (b.s - a.s)));
    auto m = [&](float p, float q) { return p + (q - p) * u; };
    return {s, m(a.yb, b.yb), m(a.yc, b.yc), m(a.yt, b.yt), m(a.w, b.w), m(a.nt, b.nt), m(a.nb, b.nb)};
}
// 機首からの長さ s、断面の角度 a（0: 右、π/2: 背）の表面の点。lift: 表面から浮かす長さ
inline Vector3 StsSkin(float s, float a, float lift = 0) {
    const StsSec q = StsAt(s);
    const float c = cosf(a), n = sinf(a), e = 2 / (n >= 0 ? q.nt : q.nb), h = n >= 0 ? q.yt - q.yc : q.yc - q.yb;
    return {(q.w + lift) * copysignf(powf(fabsf(c), e), c), q.yc + (h + lift) * copysignf(powf(fabsf(n), e), n), STS_NOSE + s};
}
inline void StsPatch(ShipMeshBuilder& mb, float s0, float s1, float a0, float a1, int ns, int na, Color c, ShipMat m, float lift = 0) {
    std::vector<std::vector<Vector3>> P;
    for (int i = 0; i <= ns; i++) {
        std::vector<Vector3> r;
        for (int k = 0; k <= na; k++) r.push_back(StsSkin(s0 + (s1 - s0) * i / ns, a0 + (a1 - a0) * k / na, lift));
        P.push_back(r);
    }
    mb.Grid(P, false, std::vector<std::vector<Color>>(ns + 1, std::vector<Color>(na + 1, c)), m);
}
// 側面の、高さ y の角度（右の側）
inline float StsSideA(float s, float y) {
    float a = 0, b = PI / 2;
    for (int i = 0; i < 24; i++) { const float m = (a + b) / 2; (StsSkin(s, m).y < y ? a : b) = m; }
    return a;
}
// 右の翼の形: 胴の中心からの距離 x での前縁・後縁の z、厚み、高さ
inline void StsWing(float x, float* le, float* te, float* t, float* y) {
    static const float W[][4] = {{2.4f, -16.0f, 10.44f, 1.45f}, {2.9f, -12.9f, 10.35f, 1.42f}, {3.4f, -9.7f, 10.26f, 1.38f}, {4.0f, -6.1f, 10.15f, 1.32f}, {4.5f, -3.4f, 10.06f, 1.25f}, {4.9f, -2.0f, 10.0f, 1.18f}, {5.4f, -1.2f, 9.9f, 1.10f},
        {8.0f, 1.36f, 9.45f, 0.82f}, {11.3f, 4.66f, 8.87f, 0.42f}, {11.7f, 5.2f, 8.80f, 0.32f}, {11.9f, 6.0f, 8.7f, 0.06f}};
    int k = 1;
    while (k < 10 && W[k][0] < x) k++;
    const float u = (x - W[k - 1][0]) / (W[k][0] - W[k - 1][0]);
    auto m = [&](int j) { return W[k - 1][j] + (W[k][j] - W[k - 1][j]) * u; };
    *le = m(1), *te = m(2), *t = m(3), *y = -1.62f + (x - 2.4f) * 0.061f;
}
inline float StsFoil(float u) { return 2.6f * (0.2969f * sqrtf(u) - 0.126f * u - 0.3516f * u * u + 0.2843f * u * u * u - 0.1036f * u * u * u * u) * 2; }
inline float StsWingY(float x, float z, bool top) {
    float le, te, t, y;
    StsWing(x, &le, &te, &t, &y);
    const float f = StsFoil(fmaxf(0, fminf(1, (z - le) / (te - le)))) * t;
    return top ? y + f * 0.62f : y - f * 0.38f;
}
inline void StsWingPatch(ShipMeshBuilder& mb, float x0, float x1, float z0, float z1, Color c, int n = 4) {
    std::vector<std::vector<Vector3>> P;
    for (int i = 0; i <= n; i++) {
        std::vector<Vector3> r;
        for (int k = 0; k <= n; k++) { const float x = x0 + (x1 - x0) * i / n, z = z0 + (z1 - z0) * k / n; r.push_back({x, StsWingY(fabsf(x), z, true) + 0.02f, z}); }
        P.push_back(r);
    }
    mb.Grid(P, false, std::vector<std::vector<Color>>(n + 1, std::vector<Color>(n + 1, c)), SM_PLAIN);
}
inline void StsNozzle(ShipMeshBuilder& mb, Vector3 exit, Vector3 d, float r, float len, Color c) {
    const Vector3 o = Vector3Subtract(exit, Vector3Scale(d, len));
    std::vector<Vector2> p, q;
    for (int i = 0; i <= 8; i++) { const float u = i / 8.0f, w = r * (0.24f + 0.76f * powf(u, 0.62f)); p.push_back({len * u, w}); q.push_back({len * u, w - 0.03f}); }
    OpenLathe(mb, o, d, p, 36, c, SM_METAL);
    std::vector<Vector2> qr(q.rbegin(), q.rend());
    OpenLathe(mb, o, d, qr, 36, {52, 46, 44, 255}, SM_NOZZLE);
    for (int i = 2; i <= 8; i++) { const float u = i / 8.0f, w = r * (0.24f + 0.76f * powf(u, 0.62f)); OpenLathe(mb, o, d, {{len * u - 0.03f, w}, {len * u, w + 0.035f}, {len * u + 0.03f, w}}, 36, STS_METAL, SM_METAL); }
    mb.Tube(Vector3Subtract(o, Vector3Scale(d, r * 0.8f)), Vector3Add(o, Vector3Scale(d, 0.02f)), r * 0.42f, 20, STS_METAL, SM_METAL);
}
inline void StsWheel(ShipMeshBuilder& mb, float x, float y, float z, float r, float w) {
    mb.Lathe({x - w / 2, y, z}, {1, 0, 0}, {{0, r * 0.80f}, {w * 0.18f, r}, {w * 0.82f, r}, {w, r * 0.80f}}, 32, {38, 38, 40, 255}, SM_PLAIN);
    mb.Tube({x - w / 2 - 0.01f, y, z}, {x + w / 2 + 0.01f, y, z}, r * 0.45f, 20, STS_METAL, SM_METAL);
}
// 字: side 1 は右の側面（左から右が機首の向き）、-1 は左
inline void StsSideText(ShipMeshBuilder& mb, const char* t, int side, float sc, float y, float h, float hw) {
    const int n = (int)strlen(t);
    for (int i = 0; i < n; i++)
        for (const auto& l : GlyphLines(t[i]))
            for (size_t k = 0; k + 1 < l.size(); k++) {
                Vector3 p[2];
                for (int e = 0; e < 2; e++) {
                    const Vector2 g = l[k + e];
                    const float u = (g.x - 0.35f + (i - (n - 1) * 0.5f) * 1.0f) * h, s = sc - side * u, a = StsSideA(s, y + g.y * h);
                    p[e] = StsSkin(s, a, 0.012f);
                    p[e].x *= side;
                }
                mb.Strut(p[0], p[1], hw, STS_BLACK, SM_PLAIN);
            }
}
// 右の翼と主脚: 上は白、下は黒いタイル、前縁は炭素の板、前へ伸びる所は黒
inline void StsRightWing(ShipMeshBuilder& mb, bool gear) {
    {
        std::vector<float> X;
        for (float x : {2.4f, 2.65f, 2.9f, 3.15f, 3.4f, 3.7f, 4.0f, 4.25f, 4.5f, 4.7f, 4.9f, 5.15f, 5.4f, 6.0f, 6.7f, 7.4f, 8.0f, 8.8f, 9.6f, 10.4f, 11.0f, 11.3f, 11.5f, 11.7f, 11.8f, 11.9f}) X.push_back(x);
        for (int up = 0; up < 2; up++) {
            std::vector<std::vector<Vector3>> P;
            std::vector<std::vector<Color>> C;
            for (float x : X) {
                float le, te, t, y;
                StsWing(x, &le, &te, &t, &y);
                std::vector<Vector3> r;
                std::vector<Color> c;
                for (int k = 0; k <= 40; k++) {
                    const float v = (float)(up ? k : 40 - k) / 40, u = v * v * (0.45f + 0.55f * v), z = le + (te - le) * u;
                    r.push_back({x, StsWingY(x, z, up), z});
                    const bool edge = (z - le) < (x > 4.6f ? 0.42f : 0.0f);
                    c.push_back(edge ? STS_RCC : !up ? STS_BLACK : x < 4.6f && z - le < 1.3f + (4.6f - x) * 1.6f ? STS_BLACK : STS_WHITE);
                }
                P.push_back(r), C.push_back(c);
            }
            mb.Grid(P, false, C, SM_PAINT);
        }
        for (int up = 0; up < 2; up++) {   // 昇降舵の継ぎ目
            const Color c = up ? STS_GREY : Color{70, 70, 74, 255};
            auto P = [&](float x, float z) { return Vector3{x, StsWingY(x, z, up) + (up ? 0.005f : -0.005f), z}; };
            for (int k = 0; k < 8; k++) { const float x = 2.9f + 1.07f * k, q = x + 1.07f; mb.Strut(P(x, 7.35f), P(q, 7.35f), 0.022f, c, SM_PLAIN); }
            for (float x : {2.9f, 6.9f, 11.45f}) for (int k = 0; k < 4; k++) mb.Strut(P(x, 7.35f + 0.4f * k), P(x, 7.75f + 0.4f * k), 0.022f, c, SM_PLAIN);
        }
        if (gear) {   // 主脚: 車輪 2 つと、開いた扉
            const float gx = 3.47f, gz = STS_GEAR_Z;
            for (float d : {-0.42f, 0.42f}) StsWheel(mb, gx + d, STS_GEAR_Y + 0.56f, gz, 0.56f, 0.40f);
            mb.Tube({gx - 0.55f, STS_GEAR_Y + 0.56f, gz}, {gx + 0.55f, STS_GEAR_Y + 0.56f, gz}, 0.09f, 14, STS_METAL, SM_METAL);
            mb.Tube({gx, STS_GEAR_Y + 0.56f, gz}, {gx, -3.7f, gz - 0.05f}, 0.12f, 16, {206, 206, 204, 255}, SM_METAL);
            mb.Tube({gx, -3.8f, gz - 0.05f}, {gx, -1.7f, gz - 0.15f}, 0.19f, 18, STS_WHITE, SM_PLAIN);
            mb.Tube({gx, -3.6f, gz - 0.05f}, {gx, -2.0f, gz - 1.6f}, 0.08f, 12, STS_WHITE, SM_PLAIN);
            mb.OBox({gx + 1.02f, -2.85f, gz - 0.7f}, {0.10f, 0.72f, 0}, {0.03f, -0.005f, 0}, {0, 0, 1.75f}, STS_BLACK, SM_PLAIN);
        }
    }
}
inline void StsOrbiter(ShipMeshBuilder& mb, bool open, bool gear) {
    const float D0 = 8.79f, D1 = 27.2f, HA = StsSideA(18, 1.0f);   // 貨物室の扉の前後と、ちょうつがいの角度
    // 胴体: 腹（黒いタイル）と背（白）
    StsPatch(mb, 0, 0.5f, -PI, 0, 8, 28, STS_RCC, SM_PLAIN);
    StsPatch(mb, 0, 0.5f, 0, PI, 8, 28, STS_RCC, SM_PLAIN);
    StsPatch(mb, 0.5f, 8.79f, -PI, 0, 26, 28, STS_BLACK, SM_PAINT);
    StsPatch(mb, 8.79f, 31, -PI, 0, 24, 28, STS_BLACK, SM_PAINT);
    StsPatch(mb, 0.5f, D0, 0, PI, 34, 48, STS_WHITE, SM_PAINT);
    StsPatch(mb, D0, D1, 0, HA, 24, 10, STS_WHITE, SM_PAINT);
    StsPatch(mb, D0, D1, PI - HA, PI, 24, 10, STS_WHITE, SM_PAINT);
    StsPatch(mb, D1, 31, 0, PI, 8, 48, STS_WHITE, SM_PAINT);
    if (!open) {
        StsPatch(mb, D0, D1, HA, PI - HA, 24, 28, STS_WHITE, SM_PAINT);
        for (int k = 0; k <= 4; k++) StsPatch(mb, D0 + (D1 - D0) * k / 4 - 0.02f, D0 + (D1 - D0) * k / 4 + 0.02f, HA, PI - HA, 1, 28, STS_GREY, SM_PLAIN, 0.006f);
        StsPatch(mb, D0, D1, PI / 2 - 0.006f, PI / 2 + 0.006f, 8, 1, STS_GREY, SM_PLAIN, 0.008f);
    } else {
        // 開いた扉（内側は銀色の放熱板）と貨物室、飛行の記録装置の台
        const float hy = 1.0f, hx = StsSkin(18, HA).x;
        for (int e = -1; e <= 1; e += 2) {
            std::vector<std::vector<Vector3>> P, Q;
            for (int i = 0; i <= 8; i++) {
                std::vector<Vector3> r, q;
                for (int k = 0; k <= 14; k++) {
                    const Vector3 p = StsSkin(D0 + 0.05f + (D1 - D0 - 0.1f) * i / 8, HA + (PI / 2 - HA) * k / 14);
                    const float dx = p.x - hx, dy = p.y - hy, a = -175 * DEG2RAD;
                    const Vector3 w = {e * (hx + 0.06f + dx * cosf(a) - dy * sinf(a)), hy + dx * sinf(a) + dy * cosf(a), p.z};
                    r.push_back(w), q.push_back({w.x, w.y, w.z});
                }
                if (e < 0) std::reverse(r.begin(), r.end()); else std::reverse(q.begin(), q.end());
                P.push_back(r), Q.push_back(q);
            }
            mb.Grid(P, false, std::vector<std::vector<Color>>(9, std::vector<Color>(15, STS_WHITE)), SM_PAINT);
            for (auto& r : Q) for (auto& p : r) p.y += 0.05f;
            mb.Grid(Q, false, std::vector<std::vector<Color>>(9, std::vector<Color>(15, Color{204, 208, 214, 255})), SM_METAL);
        }
        std::vector<std::vector<Vector3>> B;
        for (int i = 0; i <= 12; i++) {
            std::vector<Vector3> r;
            for (int k = 0; k <= 28; k++) { const float b = -PI / 2 + PI * 0.56f * (1 - k / 14.0f); r.push_back({cosf(b) * 2.42f, 0.55f + sinf(b) * 2.42f, STS_NOSE + D0 + (D1 - D0) * i / 12}); }
            B.push_back(r);
        }
        mb.Grid(B, false, std::vector<std::vector<Color>>(13, std::vector<Color>(29, Color{196, 196, 186, 255})), SM_PLAIN);
        for (int i = 0; i <= 12; i++) for (int k = 0; k < 14; k++) {
            const float z = STS_NOSE + D0 + 0.05f + (D1 - D0 - 0.1f) * i / 12, a = -PI / 2 + PI * 0.55f * (1 - k / 7.0f), b = -PI / 2 + PI * 0.55f * (1 - (k + 1) / 7.0f);
            mb.Strut({cosf(a) * 2.38f, 0.55f + sinf(a) * 2.38f, z}, {cosf(b) * 2.38f, 0.55f + sinf(b) * 2.38f, z}, 0.05f, {170, 168, 150, 255}, SM_PAINT);
        }
        for (float z : {STS_NOSE + D0 + 0.02f, STS_NOSE + D1 - 0.02f}) mb.Disc({0, 0.55f, z}, {0, 0, z < 0 ? 1.0f : -1.0f}, 2.45f, 40, {214, 212, 200, 255}, SM_PLAIN);
        mb.Box({0, -0.9f, 1.2f}, {1.9f, 0.10f, 1.3f}, STS_METAL, SM_METAL);
        for (int k = 0; k < 6; k++) mb.Box({-1.3f + 1.3f * (k % 3), -0.45f, 0.6f + 1.2f * (k / 3)}, {0.42f, 0.36f, 0.40f}, k % 2 ? Color{214, 178, 90, 255} : Color{222, 222, 216, 255}, SM_PLAIN);
        for (int e = -1; e <= 1; e += 2) mb.Tube({2.30f * e, 0.95f, STS_NOSE + D0}, {2.30f * e, 0.95f, STS_NOSE + D1}, 0.07f, 8, STS_METAL, SM_METAL);
    }
    // 操縦席の窓 6 枚と、天井の窓 2 枚。まわりは黒いタイル
    StsPatch(mb, 4.95f, 6.72f, 0.42f, PI - 0.42f, 8, 32, STS_BLACK, SM_PLAIN, 0.012f);
    const float WA[4] = {PI / 2 - 0.015f, PI / 2 - 0.36f, PI / 2 - 0.72f, PI / 2 - 1.06f};
    for (int k = 0; k < 3; k++) {
        StsPatch(mb, 5.22f, 6.46f, WA[k + 1] + 0.03f, WA[k] - 0.03f, 4, 6, {22, 30, 40, 255}, SM_GLASS, 0.03f);
        StsPatch(mb, 5.22f, 6.46f, PI - WA[k] + 0.03f, PI - WA[k + 1] - 0.03f, 4, 6, {22, 30, 40, 255}, SM_GLASS, 0.03f);
    }
    for (int e = -1; e <= 1; e += 2) StsPatch(mb, 7.15f, 7.75f, PI / 2 + e * 0.30f - 0.10f, PI / 2 + e * 0.30f + 0.10f, 2, 3, {22, 30, 40, 255}, SM_GLASS, 0.02f);
    // 機首の姿勢制御の噴射口、乗り込む扉（左）
    for (int k = 0; k < 3; k++) { const Vector3 p = StsSkin(2.75f + 0.36f * k, PI / 2, -0.03f); for (float x : {-0.28f, 0.28f}) mb.Disc({x, p.y + 0.035f, p.z}, {0, 1, 0.06f}, 0.11f, 14, STS_BLACK, SM_PLAIN); }
    for (int e = 0; e < 2; e++) for (int k = 0; k < 4; k++) { const float a = 0.42f + 0.22f * (k / 2); StsPatch(mb, 2.7f + 0.42f * (k % 2), 2.9f + 0.42f * (k % 2), e ? PI - a - 0.09f : a, e ? PI - a : a + 0.09f, 1, 1, STS_BLACK, SM_PLAIN, 0.01f); }
    for (int k = 0; k < 24; k++) { const float a = 2 * PI * k / 24, b = 2 * PI * (k + 1) / 24; auto P = [&](float t) { const float s = 7.1f + 0.5f * cosf(t); Vector3 p = StsSkin(s, StsSideA(s, 0.25f + 0.5f * sinf(t)), 0.01f); p.x = -p.x; return p; }; mb.Strut(P(a), P(b), 0.018f, STS_GREY, SM_PLAIN); }
    // 後ろの隔壁、主エンジン 3 基、下のフラップ
    for (int k = 0; k < 64; k++) mb.Face(StsSkin(31, 2 * PI * k / 64), StsSkin(31, 2 * PI * (k + 1) / 64), {0, 0.3f, STS_NOSE + 31.15f}, {0, 0, 1}, STS_BLACK, SM_PLAIN);
    auto dir = [](float a) { return Vector3{0, sinf(a * DEG2RAD), cosf(a * DEG2RAD)}; };
    StsNozzle(mb, {0, 2.55f, 12.45f}, dir(13), 1.15f, 2.55f, {118, 112, 108, 255});
    for (int e = -1; e <= 1; e += 2) StsNozzle(mb, {1.40f * e, -0.35f, 12.85f}, dir(8), 1.15f, 2.55f, {118, 112, 108, 255});
    for (const Vector3& p : {Vector3{0, 1.95f, 0}, Vector3{1.38f, -0.72f, 0}, Vector3{-1.38f, -0.72f, 0}}) mb.Lathe({p.x, p.y, STS_NOSE + 30.9f}, {0, 0, 1}, {{0, 1.35f}, {0.7f, 1.05f}, {0.95f, 0.75f}}, 32, {58, 58, 62, 255}, SM_PLAIN);
    mb.OBox({0, -2.02f, 10.45f}, {2.55f, 0, 0}, {0, 0.14f, 0}, {0, 0, 1.10f}, STS_BLACK, SM_PAINT);
    // 軌道変更用エンジンのふくらみ
    for (int e = -1; e <= 1; e += 2) {
        static const float R[][2] = {{5.3f, 0.02f}, {5.5f, 0.32f}, {6.0f, 0.62f}, {6.8f, 0.92f}, {7.9f, 1.17f}, {9.0f, 1.28f}, {10.3f, 1.30f}, {11.0f, 1.22f}, {11.35f, 1.05f}};
        std::vector<std::vector<Vector3>> P;
        std::vector<std::vector<Color>> C;
        for (const auto& q : R) {
            std::vector<Vector3> r;
            for (int k = 0; k < 36; k++) { const float a = 2 * PI * k / 36; r.push_back({e * 1.95f + cosf(a) * q[1] * 1.12f, 2.45f + sinf(a) * q[1], q[0]}); }
            P.push_back(r), C.push_back(std::vector<Color>(36, q[0] < 6.1f ? STS_BLACK : STS_WHITE));
        }
        mb.Grid(P, true, C, SM_PAINT);
        mb.Disc({e * 1.95f, 2.45f, 11.35f}, {0, 0, 1}, 1.1f, 32, STS_BLACK, SM_PLAIN);
        const Vector3 od = Vector3Normalize({e * 0.11f, 0.27f, 1});
        StsNozzle(mb, {e * 2.35f, 3.05f, 12.55f}, od, 0.56f, 1.25f, {96, 90, 88, 255});
        mb.Box({e * 3.05f, 2.35f, 11.55f}, {0.34f, 0.44f, 0.62f}, STS_WHITE, SM_PAINT);
        for (int k = 0; k < 4; k++) mb.Disc({e * 3.40f, 2.10f + 0.5f * (k / 2), 11.3f + 0.45f * (k % 2)}, {(float)e, 0, 0}, 0.11f, 14, STS_BLACK, SM_PLAIN);
        for (int k = 0; k < 2; k++) mb.Disc({e * 3.05f, 2.10f + 0.5f * k, 12.18f}, {0, 0, 1}, 0.12f, 14, STS_BLACK, SM_PLAIN);
    }
    // 垂直尾翼（前縁の黒い帯、方向舵の継ぎ目）
    {
        const float y0 = 2.9f, y1 = 11.2f;
        auto L = [&](float y) { return 5.7f + (y - y0) * 0.97f; };
        auto T = [&](float y) { return 12.0f + (y - y0) * 0.36f; };
        mb.Wing({0, y0, 0}, {0, 1, 0}, {1, 0, 0}, y1 - y0, L(y0), T(y0), L(y1), T(y1), 0.95f, 0.42f, STS_WHITE, SM_PAINT);
        mb.Box({0, y1, (L(y1) + T(y1)) / 2 + 0.1f}, {0.10f, 0.05f, (T(y1) - L(y1)) / 2 - 0.15f}, STS_BLACK, SM_PLAIN);
        mb.Tube({0, y0 + 0.1f, L(y0 + 0.1f) + 0.02f}, {0, y1, L(y1) + 0.02f}, 0.07f, 12, STS_BLACK, SM_PLAIN);
        for (int e = -1; e <= 1; e += 2) {
            const float a = 4.0f, b = 10.9f;
            auto P = [&](float y, float u, float t) { return Vector3{e * t, y, L(y) + (T(y) - L(y)) * u}; };
            mb.Strut(P(a, 0.62f, 0.38f), P(b, 0.62f, 0.17f), 0.025f, STS_BLACK, SM_PLAIN);
            mb.Strut(P(a, 0.62f, 0.38f), P(a, 0.98f, 0.05f), 0.025f, STS_BLACK, SM_PLAIN);
            mb.Strut(P(7.4f, 0.62f, 0.27f), P(7.4f, 0.98f, 0.05f), 0.018f, STS_GREY, SM_PLAIN);
        }
    }
    StsRightWing(mb, gear);
    const size_t w0 = mb.Count();
    StsRightWing(mb, gear);
    mb.MirrorX(w0);
    // 1981 年の印: 右の翼に USA、左の翼に国旗。胴の横に UNITED STATES、貨物室の扉に COLUMBIA
    for (int i = 0; i < 3; i++)
        for (const auto& l : GlyphLines("USA"[i]))
            for (size_t k = 0; k + 1 < l.size(); k++) {
                Vector3 p[2];
                for (int e = 0; e < 2; e++) { const float x = 7.6f + (i - 1) * 1.35f + (l[k + e].x - 0.35f) * 1.4f, z = 5.6f - l[k + e].y * 1.4f; p[e] = {x, StsWingY(x, z, true) + 0.01f, z}; }
                mb.Strut(p[0], p[1], 0.11f, STS_BLACK, SM_PLAIN);
            }
    for (int i = 0; i < 13; i++) StsWingPatch(mb, -9.2f, -6.2f, 4.0f + 1.6f * i / 13, 4.0f + 1.6f * (i + 1) / 13, i % 2 ? Color{236, 236, 236, 255} : Color{178, 34, 52, 255}, 5);
    { const size_t f = mb.Count(); StsWingPatch(mb, -9.2f, -8.0f, 4.0f, 4.86f, {46, 54, 110, 255}, 4); mb.Shift(f, {0, 0.012f, 0}); }
    for (int e = -1; e <= 1; e += 2) {
        StsSideText(mb, "UNITED STATES", e, 21.6f, 0.05f, 0.52f, 0.045f);
        if (!open) StsSideText(mb, "COLUMBIA", e, 11.6f, 1.45f, 0.42f, 0.035f);
    }
    if (gear) {   // 前脚
        const float z = STS_NOSE + 3.6f, y = STS_GEAR_Y + 1.36f;
        for (float d : {-0.23f, 0.23f}) StsWheel(mb, d, y + 0.41f, z, 0.41f, 0.24f);
        mb.Tube({-0.30f, y + 0.41f, z}, {0.30f, y + 0.41f, z}, 0.06f, 12, STS_METAL, SM_METAL);
        mb.Tube({0, y + 0.41f, z}, {0, -1.7f, z + 0.1f}, 0.10f, 16, {206, 206, 204, 255}, SM_METAL);
        mb.Tube({0, -2.7f, z + 0.05f}, {0, -1.9f, z - 1.3f}, 0.06f, 12, STS_WHITE, SM_PLAIN);
        for (int e = -1; e <= 1; e += 2) mb.OBox({e * 0.62f, -2.55f, z - 0.5f}, {0.05f, 0.45f, 0}, {0.03f, 0, 0}, {0, 0, 1.0f}, STS_BLACK, SM_PLAIN);
    }
}
// 外部タンク（初めの 2 回だけ白く塗った）
inline void StsTank(ShipMeshBuilder& mb) {
    const float y = STS_TANK_Y, R = 4.2f;
    const Color w = {238, 238, 234, 255}, rib = {222, 222, 218, 255};
    auto Z = [](float l) { return STS_ET0 + l; };
    mb.Revolve(0, y, {{Z(0), 0.0f}, {Z(0.25f), 0.07f}, {Z(0.75f), 0.13f}, {Z(0.95f), 0.30f}, {Z(1.6f), 0.70f}, {Z(2.6f), 1.22f}, {Z(4.0f), 1.85f}, {Z(5.6f), 2.46f}, {Z(7.4f), 3.02f}, {Z(9.4f), 3.52f}, {Z(11.4f), 3.88f}, {Z(13.4f), 4.12f}, {Z(15.2f), R}}, 96, w, SM_PLAIN);
    mb.Revolve(0, y, {{Z(15.2f), R}, {Z(22.1f), R}, {Z(32.0f), R}, {Z(44.0f), R}, {Z(44.6f), 4.12f}, {Z(45.3f), 3.78f}, {Z(46.0f), 3.1f}, {Z(46.5f), 2.2f}, {Z(46.8f), 1.2f}, {Z(46.9f), 0.0f}}, 96, w, SM_PLAIN);
    for (int k = 0; k < 108; k++) { const float a = 2 * PI * k / 108; mb.Strut({cosf(a) * R, y + sinf(a) * R, Z(15.4f)}, {cosf(a) * R, y + sinf(a) * R, Z(22.0f)}, 0.055f, rib, SM_PLAIN); }
    for (float l : {15.2f, 22.1f, 26.5f, 31.0f, 35.4f, 39.8f, 43.9f}) IndRing(mb, 0, y, Z(l), 0.10f, R + 0.02f, rib, 96);
    // 液体酸素の管、ケーブルの覆い、軌道船と固体ロケットをつなぐ支え
    const float a = PI / 2 - 0.42f, px = cosf(a) * 4.45f, py = y + sinf(a) * 4.45f;
    mb.Tube({px, py, Z(17.5f)}, {px, py, Z(43.0f)}, 0.23f, 18, w, SM_PLAIN);
    for (int k = 0; k < 8; k++) mb.Box({px * 0.97f, y + (py - y) * 0.97f, Z(19.0f + 3.3f * k)}, {0.30f, 0.18f, 0.10f}, rib, SM_PLAIN);
    mb.Tube({px, py, Z(43.0f)}, {1.30f, -2.25f, 5.6f}, 0.23f, 18, w, SM_PLAIN);
    mb.Tube({-1.3f, y + 3.95f, Z(42.2f)}, {-1.30f, -2.25f, 5.6f}, 0.23f, 18, w, SM_PLAIN);
    mb.Tube({px * 1.18f, py - 0.22f, Z(16.0f)}, {px * 1.18f, py - 0.22f, Z(43.0f)}, 0.09f, 10, rib, SM_PLAIN);
    for (int e = -1; e <= 1; e += 2) {
        mb.Tube({1.55f * e, y + 3.85f, Z(22.0f)}, {0.05f * e, -2.18f, STS_NOSE + 3.9f}, 0.11f, 12, STS_WHITE, SM_PLAIN);
        mb.Tube({2.45f * e, y + 3.40f, Z(43.8f)}, {2.45f * e, -2.2f, 5.55f}, 0.17f, 14, STS_WHITE, SM_PLAIN);
        mb.Tube({2.45f * e, y + 3.40f, Z(39.0f)}, {2.45f * e, -2.25f, 5.45f}, 0.17f, 14, STS_WHITE, SM_PLAIN);
        mb.Tube({3.3f * e, y + 2.6f, Z(44.0f)}, {1.0f * e, -2.6f, 5.6f}, 0.10f, 12, STS_WHITE, SM_PLAIN);
        for (float d : {-0.9f, 0.0f, 0.9f}) mb.Tube({4.12f * e, y + d, 5.9f}, {4.60f * e, y + d, 5.9f}, 0.10f, 10, STS_WHITE, SM_PLAIN);
        mb.Box({4.35f * e, y, Z(18.6f)}, {0.30f, 0.30f, 0.45f}, STS_WHITE, SM_PLAIN);
    }
    mb.Tube({-2.45f, y + 3.55f, Z(43.8f)}, {2.45f, y + 3.55f, Z(43.8f)}, 0.18f, 14, STS_WHITE, SM_PLAIN);
}
// 固体ロケット（e: 1 は右、-1 は左）
inline void StsBooster(ShipMeshBuilder& mb, int e) {
    const float x = STS_SRB_X * e, y = STS_TANK_Y, R = 1.855f;
    auto Z = [](float l) { return STS_SRB0 + l; };
    const Color w = {234, 234, 230, 255}, dk = {64, 64, 66, 255};
    mb.Revolve(x, y, {{Z(0), 0.0f}, {Z(0.08f), 0.20f}, {Z(0.3f), 0.38f}, {Z(1.6f), 0.78f}, {Z(3.2f), 1.27f}, {Z(4.9f), 1.80f}, {Z(5.1f), R}, {Z(8.5f), R}, {Z(41.4f), R}}, 72, w, SM_PLAIN);
    mb.Revolve(x, y, {{Z(41.4f), R}, {Z(41.8f), 1.98f}, {Z(43.8f), 2.42f}, {Z(45.2f), 2.66f}, {Z(45.46f), 2.66f}, {Z(45.46f), 2.45f}, {Z(43.0f), 2.05f}}, 72, w, SM_PLAIN);
    for (float l : {5.1f, 9.4f}) IndRing(mb, x, y, Z(l), 0.09f, R + 0.02f, dk, 72);
    for (float l : {13.4f, 17.5f, 21.6f, 25.7f, 29.8f, 33.9f, 38.0f}) IndRing(mb, x, y, Z(l), 0.07f, R + 0.02f, {196, 196, 192, 255}, 72);
    for (float l : {33.0f, 36.0f, 39.0f}) IndRing(mb, x, y, Z(l), 0.09f, R + 0.09f, w, 72);
    IndRing(mb, x, y, 5.9f, 0.32f, R + 0.12f, w, 72);   // タンクにつなぐ輪
    if (e < 0) IndRing(mb, x, y, Z(6.4f), 0.22f, R + 0.012f, STS_BLACK, 72);   // 左の 1 本の黒い帯
    mb.Box({x, y - R - 0.02f, Z(24.0f)}, {0.17f, 0.10f, 17.0f}, w, SM_PLAIN);
    OpenLathe(mb, {x, y, Z(42.0f)}, {0, 0, 1}, {{0, 0.72f}, {0.8f, 1.02f}, {1.9f, 1.50f}, {3.2f, 1.88f}}, 48, {74, 70, 68, 255}, SM_NOZZLE);
    OpenLathe(mb, {x, y, Z(42.0f)}, {0, 0, 1}, {{3.2f, 1.84f}, {1.9f, 1.46f}, {0.8f, 0.98f}, {0, 0.60f}}, 48, {40, 36, 34, 255}, SM_NOZZLE);
    mb.Disc({x, y, Z(42.05f)}, {0, 0, 1}, 2.0f, 40, {58, 56, 54, 255}, SM_PLAIN);
    for (int k = 0; k < 4; k++) {   // 離すための小さなロケット（前と後ろに 4 つずつ）
        const float a = (e > 0 ? PI : 0) + (k - 1.5f) * 0.20f + (e > 0 ? 0.7f : -0.7f) * -1;
        mb.Tube({x + cosf(a) * 2.05f, y + sinf(a) * 2.05f, Z(43.4f)}, {x + cosf(a) * 2.55f, y + sinf(a) * 2.55f, Z(44.4f)}, 0.16f, 12, w, SM_PLAIN);
        mb.Disc({x + cosf(a) * 0.98f, y + sinf(a) * 0.98f, Z(2.2f)}, {cosf(a), sinf(a), -0.35f}, 0.13f, 12, dk, SM_PLAIN);
    }
    for (int k = 0; k < 4; k++) { const float a = PI / 4 + PI / 2 * k; mb.Box({x + cosf(a) * 2.5f, y + sinf(a) * 2.5f, Z(45.2f)}, {0.32f, 0.32f, 0.24f}, w, SM_PLAIN); }
}
inline void ShuttleParts(ShipMeshBuilder& mb, int model) {
    if (model == PM_STS_TANK || model == PM_STS_STACK || model == PM_STS_ASCENT) StsTank(mb);
    if (model == PM_STS_SRB_R || model == PM_STS_STACK) StsBooster(mb, 1);
    if (model == PM_STS_SRB_L || model == PM_STS_STACK) StsBooster(mb, -1);
    if (model != PM_STS_TANK && model != PM_STS_SRB_R && model != PM_STS_SRB_L) StsOrbiter(mb, model == PM_STS_OPEN, model == PM_STS_GEAR);
}
