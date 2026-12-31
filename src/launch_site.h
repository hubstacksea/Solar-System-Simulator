// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 発射場の形。ここはケネディ宇宙センター 第39発射施設（アポロ計画の頃）と共通の道具、今の 39B と種子島は launch_site_now.h。raylib の Mesh を作るだけで、描画は app/launchpad.h
#pragma once
//
// 座標（m）: +X が東、+Y が上、+Z が南。原点はロケットの軸の真下の、まわりの地面の高さ。
// 公表されている寸法（NASA SP-4204 "Moonport" 13 章、ケネディ宇宙センターの資料）: 盛り土の上は地面から 12 m・119 × 99 m、
// 溝は 137 × 18 × 13 m、溝の中の炎のよけ板は高さ 12 m・幅 15 m・長さ 23 m、上り坂は 5 %、運搬路は幅 12 m の 2 本と間の 15 m、
// 移動発射台は 49 × 41 m・2 階建てで 14 m 角の排気の穴、塔とクレーンの上まで 136 m、塔の腕は 9 本、整備塔は高さ 125 m、
// 組立棟は 160 × 218 × 158 m。塔はロケットの北。支えの台の高さ、塔の骨組みの組み方、腕の太さと形、配管・手すり・照明の
// 数と場所は、写真からの目安
#include "raylib.h"
#include "raymath.h"

#include <cmath>
#include <cstring>
#include <vector>

enum PadMat { PDM_PAINT = 0, PDM_CONCRETE, PDM_GROUND, PDM_GRAVEL, PDM_LAMP, PDM_RIBBED };

static const float PAD_MOUND = 12.2f;                       // 盛り土の上
static const float PAD_DECK0 = PAD_MOUND + 6.7f;            // 移動発射台の底（支えの台の上）
static const float PAD_DECK = PAD_DECK0 + 7.6f;             // 移動発射台の上
static const float PAD_ROCKET = PAD_DECK + 1.5f;            // ロケットの噴射口の面
static const float PAD_TOWER_Z = -26.5f;                    // 塔の中心
static const float PAD_TOWER_H = 115.8f;                    // 塔の一番上の床（発射台の上から 380 ft）
static const float PAD_ARM_X = 7.4f, PAD_ARM_Z = PAD_TOWER_Z + 6.6f;   // 腕の付け根
static const int PAD_ARMS = 9, PAD_MASTS = 3;
// 腕の高さ（噴射口の面から m）と、触れる所の機体の半径
struct PadArmDef { float y, r, h; };
static const PadArmDef PAD_ARM[PAD_ARMS] = {{22.5f, 5.03f, 2.6f}, {39.6f, 5.03f, 2.8f}, {45.4f, 5.03f, 2.4f}, {50.2f, 5.03f, 2.8f}, {64.6f, 5.03f, 2.8f},
                                            {71.0f, 5.03f, 2.6f}, {84.6f, 3.30f, 2.8f}, {97.2f, 1.96f, 2.6f}, {102.9f, 1.9f, 2.8f}};

class PadMeshBuilder {
public:
    std::vector<Mesh> out;
    void Quad(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color col, PadMat m) {   // 外から見て反時計回り
        Room(4);
        const Vector3 n = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(c, a), Vector3Subtract(d, b)));
        const int i = (int)v.size() / 3;
        for (const Vector3& p : {a, b, c, d}) Vert(p, n, col, m);
        for (int k : {0, 1, 2, 0, 2, 3}) idx.push_back((unsigned short)(i + k));
    }
    // 向きを決めた箱（中心、3 つの半分の長さ）。ends: 軸 u の両端の面も
    void OBox(Vector3 c, Vector3 u, Vector3 w, Vector3 h, Color col, PadMat m, bool ends = true) {
        auto P = [&](int a, int b, int d) { return Vector3Add(c, Vector3Add(Vector3Scale(u, (float)a), Vector3Add(Vector3Scale(w, (float)b), Vector3Scale(h, (float)d)))); };
        const bool flip = Vector3DotProduct(Vector3CrossProduct(u, w), h) < 0;
        auto Q = [&](Vector3 a, Vector3 b, Vector3 d, Vector3 e) { if (flip) Quad(e, d, b, a, col, m); else Quad(a, b, d, e, col, m); };
        Q(P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1));
        Q(P(-1, 1, -1), P(1, 1, -1), P(1, -1, -1), P(-1, -1, -1));
        Q(P(-1, 1, 1), P(1, 1, 1), P(1, 1, -1), P(-1, 1, -1));
        Q(P(-1, -1, -1), P(1, -1, -1), P(1, -1, 1), P(-1, -1, 1));
        if (!ends) return;
        Q(P(1, -1, 1), P(1, -1, -1), P(1, 1, -1), P(1, 1, 1));
        Q(P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1), P(-1, 1, -1));
    }
    void Box(float x0, float x1, float y0, float y1, float z0, float z1, Color col, PadMat m = PDM_PAINT) {
        OBox({(x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2}, {(x1 - x0) / 2, 0, 0}, {0, (y1 - y0) / 2, 0}, {0, 0, (z1 - z0) / 2}, col, m);
    }
    // 角材（太さ t）
    void Strut(Vector3 a, Vector3 b, float t, Color col, PadMat m = PDM_PAINT) {
        const Vector3 d = Vector3Subtract(b, a);
        const float len = Vector3Length(d);
        if (len < 1e-4f) return;
        const Vector3 e = Vector3Scale(d, 1 / len);
        const Vector3 r = fabsf(e.y) < 0.95f ? Vector3{0, 1, 0} : Vector3{1, 0, 0};
        const Vector3 u = Vector3Normalize(Vector3CrossProduct(e, r)), w = Vector3CrossProduct(e, u);
        OBox(Vector3Scale(Vector3Add(a, b), 0.5f), Vector3Scale(d, 0.5f), Vector3Scale(u, t / 2), Vector3Scale(w, t / 2), col, m, false);
    }
    void Cyl(Vector3 a, Vector3 b, float ra, float rb, int seg, Color col, PadMat m = PDM_PAINT, bool caps = false) {
        const Vector3 e = Vector3Normalize(Vector3Subtract(b, a)), r = fabsf(e.y) < 0.95f ? Vector3{0, 1, 0} : Vector3{1, 0, 0};
        const Vector3 u = Vector3Normalize(Vector3CrossProduct(e, r)), w = Vector3CrossProduct(e, u);
        Room(seg * 4 + 4);
        const int i = (int)v.size() / 3;
        for (int k = 0; k <= seg; k++) {
            const float t = 2 * PI * k / seg;
            const Vector3 n = Vector3Add(Vector3Scale(u, cosf(t)), Vector3Scale(w, sinf(t)));
            const Vector3 sn = Vector3Normalize(Vector3Add(n, Vector3Scale(e, (ra - rb) / std::max(0.01f, Vector3Distance(a, b)))));   // 円錐の面の向き
            Vert(Vector3Add(a, Vector3Scale(n, ra)), sn, col, m);
            Vert(Vector3Add(b, Vector3Scale(n, rb)), sn, col, m);
        }
        for (int k = 0; k < seg; k++)
            for (int q : {0, 2, 3, 0, 3, 1}) idx.push_back((unsigned short)(i + k * 2 + q));
        if (!caps) return;
        for (int s = 0; s < 2; s++) {
            const Vector3 c = s ? b : a, n = s ? e : Vector3Negate(e);
            Room(seg + 2);
            const int j = (int)v.size() / 3;
            Vert(c, n, col, m);
            for (int k = 0; k <= seg; k++) {
                const float t = 2 * PI * k / seg;
                Vert(Vector3Add(c, Vector3Scale(Vector3Add(Vector3Scale(u, cosf(t)), Vector3Scale(w, sinf(t))), s ? rb : ra)), n, col, m);
            }
            for (int k = 0; k < seg; k++)
                for (int q : {0, s ? k + 1 : k + 2, s ? k + 2 : k + 1}) idx.push_back((unsigned short)(j + q));
        }
    }
    void Ball(Vector3 c, float r, int seg, Color col, PadMat m = PDM_PAINT) {
        const int rows = seg / 2;
        Room((rows + 1) * (seg + 1));
        const int i = (int)v.size() / 3;
        for (int a = 0; a <= rows; a++)
            for (int b = 0; b <= seg; b++) {
                const float p = PI * a / rows, t = 2 * PI * b / seg;
                const Vector3 n = {sinf(p) * cosf(t), cosf(p), sinf(p) * sinf(t)};
                Vert(Vector3Add(c, Vector3Scale(n, r)), n, col, m);
            }
        for (int a = 0; a < rows; a++)
            for (int b = 0; b < seg; b++) {
                const int p = i + a * (seg + 1) + b;
                for (int q : {p, p + 1, p + seg + 2, p, p + seg + 2, p + seg + 1}) idx.push_back((unsigned short)q);
            }
    }
    // 手すり（折れ線に沿って、高さ 1.1 m の横の棒 2 本と柱）
    void Rail(const std::vector<Vector3>& p, Color col) {
        for (size_t k = 0; k + 1 < p.size(); k++) {
            const float len = Vector3Distance(p[k], p[k + 1]);
            const int n = std::max(1, (int)(len / 3.0f));
            for (float y : {0.55f, 1.1f}) Strut({p[k].x, p[k].y + y, p[k].z}, {p[k + 1].x, p[k + 1].y + y, p[k + 1].z}, 0.07f, col);
            for (int j = 0; j < n; j++) {
                const Vector3 q = Vector3Lerp(p[k], p[k + 1], (float)j / n);
                Strut(q, {q.x, q.y + 1.1f, q.z}, 0.07f, col);
            }
        }
    }
    std::vector<Mesh> Take() {
        Flush();
        std::vector<Mesh> r;
        r.swap(out);
        return r;
    }

private:
    std::vector<float> v, n3, uv;
    std::vector<unsigned char> col4;
    std::vector<unsigned short> idx;
    void Vert(Vector3 p, Vector3 n, Color c, PadMat m) {
        v.insert(v.end(), {p.x, p.y, p.z});
        n3.insert(n3.end(), {n.x, n.y, n.z});
        uv.insert(uv.end(), {(float)m, 0});
        col4.insert(col4.end(), {c.r, c.g, c.b, c.a});
    }
    void Room(int add) { if ((int)v.size() / 3 + add > 65000) Flush(); }   // 番号は 16 ビット
    void Flush() {
        if (idx.empty()) return;
        Mesh m = {};
        m.vertexCount = (int)v.size() / 3;
        m.triangleCount = (int)idx.size() / 3;
        auto copy = [](const auto& s) { auto* p = (decltype(s.data()))nullptr; (void)p; void* d = MemAlloc((unsigned)(s.size() * sizeof(s[0]))); std::memcpy(d, s.data(), s.size() * sizeof(s[0])); return d; };
        m.vertices = (float*)copy(v);
        m.normals = (float*)copy(n3);
        m.texcoords = (float*)copy(uv);
        m.colors = (unsigned char*)copy(col4);
        m.indices = (unsigned short*)copy(idx);
        UploadMesh(&m, false);
        out.push_back(m);
        v.clear(); n3.clear(); uv.clear(); col4.clear(); idx.clear();
    }
};

// 発射場の種類: アポロの頃の 39A・39B、今の 39B（SLS）、種子島の吉信第2射点（H3）、吉信第1射点（H-IIA。2014 年と、点検塔のあった 2010 年と、2023 年。
// 違うのは点検塔と、柱に書いた号機の番号だけ）、
// インドのシュリーハリコータの第2射点（LVM3）と第1射点（PSLV）
enum PadKind { PAD_39A = 0, PAD_39B, PAD_SLS, PAD_39S, PAD_TNSC, PAD_LP1, PAD_LP1T, PAD_LP1X, PAD_SLP, PAD_FLP, PAD_LC41, PAD_LC1, PAD_KINDS };
// まわりの地面からの高さ m: 発射台の立つ面、移動発射台の底、ロケットの噴射口。noz: 機体の座標の原点から噴射口まで
struct PadDim { float base, deck0, nozzle, noz; };
static const PadDim PAD_DIM[PAD_KINDS] = {{PAD_MOUND, PAD_DECK0, PAD_ROCKET, 0}, {PAD_MOUND, PAD_DECK0, PAD_ROCKET, 0}, {PAD_MOUND, PAD_DECK0, PAD_ROCKET, 84.9f}, {PAD_MOUND, PAD_DECK0, PAD_DECK + 0.9f, 17.56f}, {0, 3.0f, 7.0f, 50.3f}, {0, 3.0f, 7.0f, 44.5f}, {0, 3.0f, 7.0f, 44.5f}, {0, 3.0f, 7.0f, 44.5f},
                                         {0, 8.6f, 9.3f, 36.83f}, {0, 5.0f, 5.5f, 40.2f}, {0, 5.5f, 6.4f, 41.5f}, {-32, -4, -4.8f, 34.6f}};
inline bool PadIndia(int kind) { return kind == PAD_SLP || kind == PAD_FLP; }
// 固体ロケットだけで離昇する機体（LVM3・PSLV・タイタン IIIE）の発射場
inline bool PadSolid(int kind) { return PadIndia(kind) || kind == PAD_LC41; }
const float TIT_SRM_PAD = 3.10f;   // タイタンの固体ロケットの、機体の軸からの距離（titan_rocket.h の TIT_SRM_R）
// ケロシンのロケットの発射場（サターン V・ボストーク）
inline bool PadKero(int kind) { return kind < PAD_SLS || kind == PAD_LC1; }
inline bool PadYoshinobu1(int kind) { return kind == PAD_LP1 || kind == PAD_LP1T || kind == PAD_LP1X; }

// 動く部品: 付け根 at のまわりに、縦の軸で a0 から a1 へ（打ち上げからの秒 t0〜t1）、横の軸で tilt だけ（s0〜s1）回る
struct PadPart {
    std::vector<Mesh> mesh;
    Vector3 at;
    float a0, a1, t0, t1, tilt, s0, s1;
};
struct PadSite {
    std::vector<Mesh> ground, site, launcher, far, mask;   // mask: 地面に溝がある時の、見えないふた（奥行きだけを描く）
    std::vector<PadPart> parts;
};

// 地面の色の板（まわりの地形の色へ、縁に向けて透けていく）
inline void PadGround(PadMeshBuilder& mb, float size = 1, Color c = {92, 96, 62, 255}) {
    static const float R[] = {0, 90, 150, 220, 300, 400, 520, 660, 820, 1000, 1200};
    const int N = 48;
    for (int r = 0; r < 10; r++)
        for (int k = 0; k < N; k++) {
            auto P = [&](float rr, int j) { const float t = 2 * PI * j / N; return Vector3{size * rr * cosf(t), -0.15f, size * rr * sinf(t)}; };
            if (r == 0) mb.Quad(P(R[1], k), P(0, k), P(0, k), P(R[1], k + 1), c, PDM_GROUND);
            else mb.Quad(P(R[r + 1], k), P(R[r], k), P(R[r], k + 1), P(R[r + 1], k + 1), c, PDM_GROUND);
        }
}

// now: 今の 39B（炎のよけ板が北向きの片側だけ）
inline void ShpDeflector(PadMeshBuilder& mb);
inline void PadMoundShape(PadMeshBuilder& mb, int now = 0) {
    const Color top = {186, 180, 166, 255}, slope = {176, 171, 158, 255}, wall = {150, 138, 118, 255}, dark = {62, 58, 54, 255};
    const float X = 49.5f, Z = 59.5f, T = 9.0f, H = PAD_MOUND, S = 27.0f;
    const float zs = 76.0f;   // 溝の南の端
    auto rampY = [&](float z) { return std::max(0.0f, H - (z - Z) * 0.05f); };
    for (int s = -1; s <= 1; s += 2) {
        auto Q = [&](Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color col, PadMat m) {   // x を s 倍（裏返る時は順を逆に）
            a.x *= s; b.x *= s; c.x *= s; d.x *= s;
            if (s < 0) mb.Quad(d, c, b, a, col, m); else mb.Quad(a, b, c, d, col, m);
        };
        Q({T, H, Z}, {X, H, Z}, {X, H, -Z}, {T, H, -Z}, top, PDM_CONCRETE);
        // 東西と北の斜面、角
        Q({X, H, Z}, {X + S, 0, Z}, {X + S, 0, -Z}, {X, H, -Z}, slope, PDM_CONCRETE);
        Q({X, H, -Z}, {T, H, -Z}, {T, 0, -Z - S}, {X, 0, -Z - S}, slope, PDM_CONCRETE);
        Q({X, H, -Z}, {X, 0, -Z - S}, {X + S, 0, -Z}, {X, H, -Z}, slope, PDM_CONCRETE);
        // 南の斜面（上り坂の外側）
        Q({20, H, Z}, {20, 0, Z + S}, {X, 0, Z + S}, {X, H, Z}, slope, PDM_CONCRETE);
        Q({X, H, Z}, {X, 0, Z + S}, {X + S, 0, Z}, {X, H, Z}, slope, PDM_CONCRETE);
        // 溝の壁（盛り土の中、北の斜面、南の坂の間）と、上の縁
        Q({T, 0, Z}, {T, 0, -Z}, {T, H, -Z}, {T, H, Z}, wall, PDM_CONCRETE);
        Q({T, 0, -Z}, {T, 0, -Z - S}, {T, 0, -Z - S}, {T, H, -Z}, wall, PDM_CONCRETE);
        Q({T, 0, zs}, {T, 0, Z}, {T, H, Z}, {T, rampY(zs), zs}, wall, PDM_CONCRETE);
        // 坂: 運搬路の片側
        const float ze = Z + H / 0.05f;
        for (int k = 0; k < 8; k++) {
            const float a = Z + (ze - Z) * k / 8, b = Z + (ze - Z) * (k + 1) / 8, ya = rampY(a) + 0.05f, yb = rampY(b) + 0.05f;
            Q({T, yb, b}, {20, yb, b}, {20, ya, a}, {T, ya, a}, {170, 163, 148, 255}, PDM_CONCRETE);
            Q({20, yb, b}, {20 + yb * 2.2f, 0, b}, {20 + ya * 2.2f, 0, a}, {20, ya, a}, slope, PDM_CONCRETE);
        }
        for (float z : {-52.0f, -30.0f, -8.0f, 14.0f, 36.0f, 55.0f}) {   // まわりの照明の柱
            const float x = s * (X - 1.5f);
            mb.Cyl({x, H, z}, {x, H + 17, z}, 0.16f, 0.10f, 6, {120, 120, 118, 255});
            mb.Box(x - 0.9f, x + 0.9f, H + 17, H + 17.5f, z - 0.25f, z + 0.25f, {255, 246, 224, 255}, PDM_LAMP);
        }
        mb.Rail({{s * X, H, Z - 1}, {s * X, H, -Z + 1}, {s * (T + 1.0f), H, -Z + 1}}, {150, 150, 145, 255});
    }
    // 溝の床、南の端の壁、坂の真ん中
    mb.Quad({-T, 0.05f, zs}, {T, 0.05f, zs}, {T, 0.05f, -Z - S - 60}, {-T, 0.05f, -Z - S - 60}, dark, PDM_CONCRETE);
    mb.Quad({-T, 0, zs + 6}, {T, 0, zs + 6}, {T, 0, zs}, {-T, 0, zs}, dark, PDM_CONCRETE);
    mb.Quad({T, 0, zs}, {-T, 0, zs}, {-T, rampY(zs + 6), zs + 6}, {T, rampY(zs + 6), zs + 6}, wall, PDM_CONCRETE);
    const float ze = Z + H / 0.05f;
    mb.Quad({-T, 0.05f, ze}, {T, 0.05f, ze}, {T, rampY(zs + 6), zs + 6}, {-T, rampY(zs + 6), zs + 6}, {150, 142, 122, 255}, PDM_GRAVEL);
    // 炎のよけ板
    const Color def = {96, 78, 64, 255};
    if (now == 2) ShpDeflector(mb);
    else if (now) {
        mb.Quad({8.6f, 0, -17}, {-8.6f, 0, -17}, {-8.6f, H - 0.4f, 6}, {8.6f, H - 0.4f, 6}, {112, 100, 90, 255}, PDM_CONCRETE);
        for (int k = 0; k < 7; k++) mb.Box(-8.4f + 2.6f * k, -7.6f + 2.6f * k, 0, H - 0.6f, 5.4f, 7.4f, {120, 116, 108, 255});
    } else {
        mb.Quad({-7.5f, 0, 11.5f}, {7.5f, 0, 11.5f}, {7.5f, H - 0.3f, 0}, {-7.5f, H - 0.3f, 0}, def, PDM_CONCRETE);
        mb.Quad({7.5f, 0, -11.5f}, {-7.5f, 0, -11.5f}, {-7.5f, H - 0.3f, 0}, {7.5f, H - 0.3f, 0}, def, PDM_CONCRETE);
        for (int s = -1; s <= 1; s += 2) mb.Quad({s * 7.5f, 0, s * 11.5f}, {s * 7.5f, 0, -s * 11.5f}, {s * 7.5f, H - 0.3f, 0}, {s * 7.5f, H - 0.3f, 0}, def, PDM_CONCRETE);
    }
    // 東の斜面に入った建物（暗い開口が並ぶ）、階段、西の部屋と高圧ガスのタンク
    mb.Box(58, 77, 0, 8.2f, -38, -14, {190, 186, 174, 255}, PDM_CONCRETE);
    for (int k = 0; k < 6; k++) mb.Box(76.6f, 77.1f, 1.0f, 6.4f, -36.6f + 3.8f * k, -33.8f + 3.8f * k, {40, 40, 42, 255});
    for (float z : {-10.0f, 26.0f}) {
        mb.OBox({X + S / 2, H / 2 + 0.3f, z}, {S / 2, -H / 2, 0}, {0.15f, 0.33f, 0}, {0, 0, 1.2f}, {150, 148, 142, 255}, PDM_CONCRETE);
        for (float e : {-1.2f, 1.2f}) mb.Rail({{X, H + 0.4f, z + e}, {X + S, 0.4f, z + e}}, {206, 190, 70, 255});
    }
    mb.Box(-80, -60, 0, 7.5f, -30, 18, {184, 180, 168, 255}, PDM_CONCRETE);
    for (int k = 0; k < 8; k++) mb.Cyl({-96, 1.6f, -26.0f + 5 * k}, {-84, 1.6f, -26.0f + 5 * k}, 1.2f, 1.2f, 12, {225, 225, 220, 255}, PDM_PAINT, true);
}

// 燃料のタンク・道・柵の照明。x の向きは東
inline void PadSurroundings(PadMeshBuilder& mb, bool now = false) {
    const Color white = {236, 236, 230, 255}, road = {120, 118, 112, 255}, pipe = {198, 198, 192, 255}, leg = {190, 190, 184, 255};
    auto sphere = [&](float x, float z) {
        mb.Ball({x, 13.5f, z}, 10.4f, 36, white);
        for (int k = 0; k < 10; k++) {
            const float t = 2 * PI * k / 10, c = cosf(t), s = sinf(t), t2 = t + 2 * PI / 10;
            mb.Cyl({x + c * 10.2f, 0, z + s * 10.2f}, {x + c * 10.2f, 13.5f, z + s * 10.2f}, 0.38f, 0.38f, 8, leg);
            mb.Strut({x + c * 10.2f, 1, z + s * 10.2f}, {x + cosf(t2) * 10.2f, 11, z + sinf(t2) * 10.2f}, 0.12f, leg);
        }
        mb.Rail({{x - 2, 23.7f, z - 2}, {x + 2, 23.7f, z - 2}, {x + 2, 23.7f, z + 2}, {x - 2, 23.7f, z + 2}, {x - 2, 23.7f, z - 2}}, leg);
        mb.Cyl({x, 0, z}, {x, 0.4f, z}, 15, 15, 36, {170, 166, 154, 255}, PDM_CONCRETE, true);
        // 発射台までの配管と、その支え
        const float ex = x < 0 ? -50.0f : 50.0f, ez = -58.0f;
        const int n = 26;
        for (int k = 0; k < n; k++) {
            const Vector3 a = Vector3Lerp({x, 3.0f, z}, {ex, PAD_MOUND + 1, ez}, (float)k / n), b = Vector3Lerp({x, 3.0f, z}, {ex, PAD_MOUND + 1, ez}, (float)(k + 1) / n);
            for (float o : {-0.8f, 0.0f, 0.8f}) mb.Strut({a.x + o, a.y, a.z + o * 0.4f}, {b.x + o, b.y, b.z + o * 0.4f}, 0.36f, pipe);
            mb.Strut({a.x - 1, a.y - 0.3f, a.z}, {a.x + 1, a.y - 0.3f, a.z}, 0.2f, leg);
            mb.Strut({a.x, 0, a.z}, {a.x, a.y, a.z}, 0.25f, leg);
        }
    };
    sphere(-335, -330);   // 液体酸素（北西の角）
    sphere(335, -330);    // 液体水素（北東の角）
    for (int k = 0; k < 3 && !now; k++) {   // ケロシン（西）
        mb.Cyl({-330, 3.2f, 40.0f + 9 * k}, {-300, 3.2f, 40.0f + 9 * k}, 2.4f, 2.4f, 20, white, PDM_PAINT, true);
        for (float x : {-325.0f, -305.0f}) mb.Box(x - 0.5f, x + 0.5f, 0, 1.4f, 38.0f + 9 * k, 42.0f + 9 * k, {160, 158, 150, 255}, PDM_CONCRETE);
    }
    // まわりの八角形の道と柵の照明
    const int N = 8;
    for (int k = 0; k < N; k++) {
        const float a = 2 * PI * (k + 0.5f) / N, b = 2 * PI * (k + 1.5f) / N, r0 = 432, r1 = 440;
        mb.Quad({r1 * cosf(a), 0, r1 * sinf(a)}, {r0 * cosf(a), 0, r0 * sinf(a)}, {r0 * cosf(b), 0, r0 * sinf(b)}, {r1 * cosf(b), 0, r1 * sinf(b)}, road, PDM_CONCRETE);
        for (int j = 0; j < 4; j++) {
            const float t = j / 4.0f, x = 470 * (cosf(a) * (1 - t) + cosf(b) * t), z = 470 * (sinf(a) * (1 - t) + sinf(b) * t);
            mb.Cyl({x, 0, z}, {x, 14, z}, 0.18f, 0.12f, 5, {130, 130, 126, 255});
            mb.Box(x - 0.8f, x + 0.8f, 14, 14.5f, z - 0.3f, z + 0.3f, {255, 244, 220, 255}, PDM_LAMP);
        }
    }
    auto way = [&](Vector2 p, Vector2 q, float w) {   // 細い道
        const Vector2 d = Vector2Normalize(Vector2Subtract(q, p)), n = {-d.y * w / 2, d.x * w / 2};
        mb.Quad({p.x + n.x, 0.02f, p.y + n.y}, {q.x + n.x, 0.02f, q.y + n.y}, {q.x - n.x, 0.02f, q.y - n.y}, {p.x - n.x, 0.02f, p.y - n.y}, road, PDM_CONCRETE);
        mb.Quad({p.x - n.x, 0.02f, p.y - n.y}, {q.x - n.x, 0.02f, q.y - n.y}, {q.x + n.x, 0.02f, q.y + n.y}, {p.x + n.x, 0.02f, p.y + n.y}, road, PDM_CONCRETE);
    };
    way({77, -26}, {432, -26}, 7);
    way({335, -315}, {432, -178}, 6);
    way({-335, -315}, {-432, -178}, 6);
    way({90, 60}, {90, -100}, 6);
    way({90, -100}, {-90, -100}, 6);
    way({-90, -100}, {-90, 60}, 6);
    way({-80, 0}, {-432, 0}, 7);
    way({-300, 40}, {-300, 0}, 6);
}

// 運搬路: 2 本の砂利の帯と真ん中。坂の下から南へ、曲がって組立棟（vx, vz）へ。整備塔はその途中
inline void PadCrawlerway(PadMeshBuilder& mb, float vx, float vz, bool now = false) {
    std::vector<Vector2> p = {{0, 303.5f}, {0, 420}, {0, 540}};
    const Vector2 end = {vx + (vx < 0 ? 95.0f : -95.0f), vz};
    // 一定の半径の曲がりで end の向きへ
    const float R = 300;
    float h = PI / 2;   // 進む向き（x, z の角。南）
    for (int k = 0; k < 60; k++) {
        const Vector2 c = p.back();
        const float want = atan2f(end.y - c.y, end.x - c.x);
        float d = want - h;
        while (d > PI) d -= 2 * PI;
        while (d < -PI) d += 2 * PI;
        if (fabsf(d) < 0.02f) break;
        h += std::max(-0.1f, std::min(0.1f, d));
        p.push_back({c.x + cosf(h) * R * 0.1f, c.y + sinf(h) * R * 0.1f});
    }
    const Vector2 c0 = p.back();
    for (int k = 1; k <= 30; k++) p.push_back(Vector2Lerp(c0, end, k / 30.0f));
    auto side = [&](size_t k, float o) {
        const Vector2 a = p[k ? k - 1 : 0], b = p[k + 1 < p.size() ? k + 1 : k], d = Vector2Normalize(Vector2Subtract(b, a));
        return Vector3{p[k].x + d.y * o, 0.05f, p[k].y - d.x * o};
    };
    for (size_t k = 0; k + 1 < p.size(); k++) {
        struct { float a, b; Color c; } st[] = {{-20, -8, {178, 168, 146, 255}}, {-8, 8, {108, 112, 74, 255}}, {8, 20, {178, 168, 146, 255}}, {-31, -24, {126, 124, 118, 255}}};
        for (const auto& q : st) mb.Quad(side(k + 1, q.b), side(k + 1, q.a), side(k, q.a), side(k, q.b), q.c, PDM_GRAVEL);
    }
    if (!now) {
        // 整備塔（打ち上げの前に運搬路の途中へ退避している）
        size_t at = p.size() - 24;
        const float x0 = p[at].x, z0 = p[at].y;
        const Color red = {150, 60, 42, 255}, grey = {150, 150, 146, 255};
        mb.Box(x0 - 20, x0 + 20, 6, 12, z0 - 20, z0 + 20, grey);
        for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) mb.Box(x0 + a * 17.0f - 3, x0 + a * 17.0f + 3, 0, 6, z0 + b * 17.0f - 3, z0 + b * 17.0f + 3, {90, 90, 88, 255});
        for (int k = 0; k < 14; k++) {
            const float y0 = 12 + 8.0f * k, y1 = y0 + 8, w0 = 18 - 0.55f * k, w1 = 18 - 0.55f * (k + 1);
            for (int f = 0; f < 4; f++) {
                const float c[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
                const float *a = c[f], *b = c[(f + 1) % 4];
                mb.Strut({x0 + a[0] * w0, y0, z0 + a[1] * w0}, {x0 + a[0] * w1, y1, z0 + a[1] * w1}, 1.0f, red);
                mb.Strut({x0 + a[0] * w0, y0, z0 + a[1] * w0}, {x0 + b[0] * w1, y1, z0 + b[1] * w1}, 0.5f, red);
                mb.Strut({x0 + b[0] * w0, y0, z0 + b[1] * w0}, {x0 + a[0] * w1, y1, z0 + a[1] * w1}, 0.5f, red);
                mb.Strut({x0 + a[0] * w1, y1, z0 + a[1] * w1}, {x0 + b[0] * w1, y1, z0 + b[1] * w1}, 0.7f, red);
            }
            if (k % 3 == 2) mb.Box(x0 - w1, x0 + w1, y1, y1 + 5, z0 - w1, z0 + w1 * 0.2f, grey, PDM_RIBBED);
        }
    }
    // 組立棟（白と灰色の帯）と、つながる低い棟、打ち上げ管制の建物
    const Color wh = {222, 222, 216, 255}, dg = {92, 96, 100, 255};
    mb.Box(vx - 79, vx + 79, 0, 160.3f, vz - 109, vz + 40, wh);
    mb.Box(vx - 68, vx + 68, 0, 64, vz + 40, vz + 109, wh);
    for (int s = -1; s <= 1; s += 2) {
        for (int k = 0; k < 2; k++) {   // 東西の高い扉
            const float z = vz - 72 + 74.0f * k;
            mb.Box(vx + s * 79.0f - 0.6f, vx + s * 79.0f + 0.6f, 0, 139, z - 11, z + 11, dg, PDM_RIBBED);
            mb.Box(vx + s * 79.0f - 0.6f, vx + s * 79.0f + 0.6f, 0, 35, z - 23, z + 23, dg, PDM_RIBBED);
        }
        mb.Box(vx + s * 79.0f - 0.5f, vx + s * 79.0f + 0.5f, 0, 160.3f, vz - 40, vz - 30, dg);
    }
    for (int k = 0; k < 3; k++) mb.Box(vx - 60 + 48.0f * k, vx - 36 + 48.0f * k, 0, 160.4f, vz - 109.6f, vz - 109, dg);
    mb.Box(vx + 110, vx + 165, 0, 23, vz + 70, vz + 190, wh);
}

// 塔の幅の半分（発射台の上からの高さ y で。下の方は脚が開く）
inline float PadTowerHalf(float y) { return y >= 24 ? 6.1f : 6.1f + 3.0f * (1 - y / 24) * (1 - y / 24) * 1.0f; }

inline void PadLauncher(PadMeshBuilder& mb) {
    const Color grey = {150, 152, 150, 255}, deck = {118, 118, 114, 255}, red = {176, 58, 34, 255}, red2 = {146, 50, 32, 255}, dark = {70, 68, 66, 255},
                yellow = {206, 160, 62, 255}, pipe = {196, 196, 190, 255};
    const float Y0 = PAD_DECK0, Y1 = PAD_DECK;
    // 発射台の箱（14 m 角の穴のまわりに 4 つ）
    const float X = 20.5f, Zn = -35.5f, Zs = 13.5f, h = 7.0f;
    mb.Box(-X, X, Y0, Y1, Zn, -h, grey, PDM_RIBBED);
    mb.Box(-X, X, Y0, Y1, h, Zs, grey, PDM_RIBBED);
    mb.Box(-X, -h, Y0, Y1, -h, h, grey, PDM_RIBBED);
    mb.Box(h, X, Y0, Y1, -h, h, grey, PDM_RIBBED);
    mb.Box(-X, X, Y1, Y1 + 0.06f, Zn, -h, deck);
    mb.Box(-X, X, Y1, Y1 + 0.06f, h, Zs, deck);
    mb.Box(-X, -h, Y1, Y1 + 0.06f, -h, h, deck);
    mb.Box(h, X, Y1, Y1 + 0.06f, -h, h, deck);
    for (float y : {Y0 + 0.4f, Y0 + 3.8f, Y1 - 0.3f})   // 横の張り
        for (int s = -1; s <= 1; s += 2) {
            mb.Box(s * (X + 0.12f) - 0.12f, s * (X + 0.12f) + 0.12f, y - 0.18f, y + 0.18f, Zn, Zs, {170, 172, 168, 255});
            mb.Box(-X, X, y - 0.18f, y + 0.18f, (s < 0 ? Zn : Zs) - 0.12f, (s < 0 ? Zn : Zs) + 0.12f, {170, 172, 168, 255});
        }
    for (int s = -1; s <= 1; s += 2) {   // まわりの通路
        mb.Box(s * (X + 0.9f) - 0.8f, s * (X + 0.9f) + 0.8f, Y0 + 3.4f, Y0 + 3.5f, Zn, Zs, dark);
        mb.Rail({{s * (X + 1.7f), Y0 + 3.5f, Zn}, {s * (X + 1.7f), Y0 + 3.5f, Zs}}, yellow);
    }
    mb.Rail({{-X, Y1, Zn}, {X, Y1, Zn}, {X, Y1, Zs}, {-X, Y1, Zs}, {-X, Y1, Zn}}, {200, 196, 180, 255});
    // 支えの台 6 つと、排気の穴のまわりの柱 4 本
    for (int s = -1; s <= 1; s += 2) {
        for (float z : {-32.0f, -11.0f, 10.5f}) {
            const Vector3 t = {s * 16.5f, Y0, z};
            for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) mb.Cyl({t.x + a * 2.3f, PAD_MOUND, z + b * 2.3f}, {t.x + a * 0.6f, Y0 - 0.6f, z + b * 0.6f}, 0.42f, 0.36f, 8, grey);
            mb.Box(t.x - 1.4f, t.x + 1.4f, Y0 - 0.7f, Y0, z - 1.4f, z + 1.4f, grey);
            mb.Box(t.x - 3, t.x + 3, PAD_MOUND, PAD_MOUND + 0.5f, z - 3, z + 3, dark);
        }
        for (float z : {-9.6f, 9.6f}) mb.Cyl({s * 11.0f, PAD_MOUND, z}, {s * 11.0f, Y0, z}, 0.75f, 0.75f, 12, grey);
    }
    // 機体の押さえ 4 つ
    for (int k = 0; k < 4; k++) {
        const float t = PI / 2 * k;
        const Vector3 o = {cosf(t), 0, sinf(t)}, r = {-sinf(t), 0, cosf(t)};
        mb.OBox({o.x * 7.4f, Y1 + 1.5f, o.z * 7.4f}, Vector3Scale(o, 1.1f), {0, 1.5f, 0}, Vector3Scale(r, 0.9f), red2, PDM_PAINT);
        mb.OBox({o.x * 6.3f, Y1 + 3.2f, o.z * 6.3f}, Vector3Scale(o, 1.2f), {0, 0.4f, 0}, Vector3Scale(r, 0.6f), dark, PDM_PAINT);
    }
    // 塔: 柱 4 本、6.1 m ごとの床と手すり、筋かい
    const float zt = PAD_TOWER_Z, step = 6.096f;
    const int L = 19;
    const float C[4][2] = {{-1, 1}, {1, 1}, {1, -1}, {-1, -1}};
    for (int k = 0; k < L; k++) {
        const float a = step * k, b = step * (k + 1), wa = PadTowerHalf(a), wb = PadTowerHalf(b), ya = Y1 + a, yb = Y1 + b;
        for (int f = 0; f < 4; f++) {
            const float *p = C[f], *q = C[(f + 1) % 4];
            const Vector3 pa = {p[0] * wa, ya, zt + p[1] * wa}, pb = {p[0] * wb, yb, zt + p[1] * wb}, qa = {q[0] * wa, ya, zt + q[1] * wa}, qb = {q[0] * wb, yb, zt + q[1] * wb};
            const Vector3 mb1 = Vector3Lerp(pb, qb, 0.5f);
            mb.Strut(pa, pb, 0.62f, red);
            mb.Strut(pb, qb, 0.46f, red);
            mb.Strut(pa, mb1, 0.30f, red);
            mb.Strut(qa, mb1, 0.30f, red);
            // 張り出した通路と手すり
            const Vector3 n = {(p[0] + q[0]) / 2, 0, (p[1] + q[1]) / 2};
            const Vector3 e0 = {pb.x + n.x * 1.1f + p[0] * fabsf(n.z) * 1.1f, yb, pb.z + n.z * 1.1f + p[1] * fabsf(n.x) * 1.1f}, e1 = {qb.x + n.x * 1.1f + q[0] * fabsf(n.z) * 1.1f, yb, qb.z + n.z * 1.1f + q[1] * fabsf(n.x) * 1.1f};
            mb.Rail({e0, e1}, red2);
            mb.Strut(e0, e1, 0.24f, red);
        }
        mb.Box(-wb - 1.1f, wb + 1.1f, yb - 0.10f, yb, zt - wb - 1.1f, zt + wb + 1.1f, {112, 62, 48, 255});
        // 昇降機の筒、階段、床の上の機器
        mb.Box(-1.9f, 1.9f, ya, yb - 0.1f, zt - 1.6f, zt + 1.4f, {104, 88, 80, 255});
        const float d = k % 2 ? 1.0f : -1.0f;
        mb.OBox({0, (ya + yb) / 2, zt - 4.2f}, {3.0f * d, step / 2, 0}, {-0.1f, 0.1f * d, 0}, {0, 0, 0.55f}, {150, 74, 52, 255}, PDM_PAINT);
        const int g = (k * 7 + 3) % 5;
        mb.Box(-5.4f, -3.4f + 0.3f * g, ya, ya + 1.8f + 0.2f * g, zt + 2.0f, zt + 4.6f, g % 2 ? Color{168, 166, 158, 255} : Color{136, 134, 128, 255});
        if (g != 2) mb.Box(3.2f, 5.4f, ya, ya + 2.1f, zt - 3.4f + 0.5f * g, zt - 0.6f + 0.5f * g, {158, 156, 148, 255});
        if (k % 2) for (int s = -1; s <= 1; s += 2) mb.Box(s * (wb + 0.9f) - 0.3f, s * (wb + 0.9f) + 0.3f, yb + 2.4f, yb + 2.8f, zt - 0.3f, zt + 0.3f, {255, 240, 208, 255}, PDM_LAMP);
    }
    // 配管と電線の棚（東西の面と北の面）
    for (int k = 0; k < 7; k++) {
        const float x = 5.2f - 0.55f * k, r = k % 3 == 0 ? 0.22f : 0.13f;
        const Color c = k % 3 == 1 ? Color{188, 92, 60, 255} : pipe;
        mb.Cyl({x, Y1 + 24, zt + 6.45f}, {x, Y1 + PAD_TOWER_H - 14 - 6 * (k % 4), zt + 6.45f}, r, r, 6, c);
        for (int s = -1; s <= 1; s += 2) mb.Cyl({s * 6.45f, Y1 + 20, zt - 4.6f + 0.8f * k}, {s * 6.45f, Y1 + PAD_TOWER_H - 8 - 7 * (k % 5), zt - 4.6f + 0.8f * k}, r, r, 6, c);
    }
    // 屋上: ハンマーヘッド クレーン（塔の上に回る台、長い腕を北北西へ）と避雷針
    const float yt = Y1 + step * L;
    mb.Cyl({0, yt, zt}, {0, yt + 4.5f, zt}, 2.6f, 2.2f, 16, red);
    mb.Rail({{-7.2f, yt, zt - 7.2f}, {7.2f, yt, zt - 7.2f}, {7.2f, yt, zt + 7.2f}, {-7.2f, yt, zt + 7.2f}, {-7.2f, yt, zt - 7.2f}}, red2);
    const float az = 0.45f;
    const Vector3 f = {-sinf(az), 0, -cosf(az)}, s = {cosf(az), 0, -sinf(az)};
    auto cr = [&](float a, float b, float y) { return Vector3{f.x * a + s.x * b, yt + 4.5f + y, zt + f.z * a + s.z * b}; };
    mb.OBox(cr(-6.5f, 0, 1.9f), Vector3Scale(f, 3.6f), {0, 1.9f, 0}, Vector3Scale(s, 2.2f), yellow, PDM_PAINT);
    for (int k = 0; k < 9; k++) {
        const float a = -3.0f + 3.2f * k, b = a + 3.2f, t0 = 3.0f - 0.18f * k, t1 = 3.0f - 0.18f * (k + 1);
        for (int e = -1; e <= 1; e += 2) {
            mb.Strut(cr(a, e * 1.3f, 0.3f), cr(b, e * 1.3f, 0.3f), 0.32f, yellow);
            mb.Strut(cr(a, e * 1.3f, t0), cr(b, e * 1.3f, t1), 0.28f, yellow);
            mb.Strut(cr(a, e * 1.3f, 0.3f), cr(b, e * 1.3f, t1), 0.18f, yellow);
            mb.Strut(cr(b, e * 1.3f, 0.3f), cr(b, e * 1.3f, t1), 0.18f, yellow);
        }
        mb.Strut(cr(b, -1.3f, 0.3f), cr(b, 1.3f, 0.3f), 0.18f, yellow);
        mb.Strut(cr(b, -1.3f, t1), cr(b, 1.3f, t1), 0.18f, yellow);
    }
    mb.Strut(cr(0, 0, 3.8f), cr(0, 0, 13), 0.16f, {200, 196, 186, 255});
    mb.Box(-0.4f, 0.4f, yt + 5.0f, yt + 5.6f, zt + 2.4f, zt + 2.8f, {255, 60, 40, 255}, PDM_LAMP);
    // 塔の付け根の部屋、発射台の上の機器
    mb.Box(-6, 6, Y1, Y1 + 5, zt - 6, zt + 5, {140, 138, 132, 255}, PDM_RIBBED);
    mb.Box(12, 17, Y1, Y1 + 3, -20, -13, grey);
    mb.Box(-18, -13, Y1, Y1 + 2.6f, -22, -16, grey);
    mb.Box(-17, -14, Y1, Y1 + 2, 4, 8, {168, 90, 62, 255});
    for (int k = 0; k < PAD_ARMS; k++)   // 腕の付け根の台
        mb.Box(5.6f, PAD_ARM_X + 0.7f, PAD_ROCKET + PAD_ARM[k].y - PAD_ARM[k].h / 2 - 0.3f, PAD_ROCKET + PAD_ARM[k].y + PAD_ARM[k].h / 2 + 0.3f, PAD_ARM_Z - 1.1f, PAD_ARM_Z + 0.6f, red2);
}

// 塔の腕 k。原点は付け根で、+Z がロケットの軸へ向く向き
inline void PadArm(PadMeshBuilder& mb, int k) {
    const Color red = {186, 66, 38, 255}, grey = {170, 170, 164, 255}, dark = {84, 80, 76, 255}, hose = {208, 206, 198, 255};
    const PadArmDef& d = PAD_ARM[k];
    const float len = sqrtf(PAD_ARM_X * PAD_ARM_X + PAD_ARM_Z * PAD_ARM_Z) - d.r - (k == 8 ? 2.4f : 0.5f), w = k == 8 ? 0.95f : 1.25f, h = d.h / 2;
    const int n = 6;
    for (int j = 0; j < n; j++) {
        const float a = len * j / n, b = len * (j + 1) / n, ha = h * (1 - 0.25f * j / n), hb = h * (1 - 0.25f * (j + 1) / n);
        for (int s = -1; s <= 1; s += 2) {
            mb.Strut({s * w, -h, a}, {s * w, -h, b}, 0.24f, red);
            mb.Strut({s * w, -h + 2 * ha, a}, {s * w, -h + 2 * hb, b}, 0.22f, red);
            mb.Strut({s * w, -h, j % 2 ? b : a}, {s * w, -h + 2 * (j % 2 ? ha : hb), j % 2 ? a : b}, 0.14f, red);
            mb.Strut({s * w, -h, b}, {s * w, -h + 2 * hb, b}, 0.14f, red);
        }
        mb.Strut({-w, -h + 2 * hb, b}, {w, -h + 2 * hb, b}, 0.14f, red);
    }
    mb.Box(-w, w, -h - 0.05f, -h + 0.05f, 0, len, {120, 70, 54, 255});
    mb.Box(-0.5f, 0.5f, -h, h, -0.4f, 0.4f, dark);
    if (k == 8) {   // 乗員の通路の先の白い部屋
        mb.Box(-1.5f, 1.5f, -h - 0.2f, h + 0.2f, len, len + 2.3f, {226, 226, 220, 255});
        mb.Box(-0.8f, 0.8f, -h, -h + 1.0f, len + 2.3f, len + 2.5f, dark);
    } else {        // 配管と、機体につなぐ所
        for (int j = 0; j < 4; j++) mb.Cyl({-0.75f + 0.5f * j, -h + 0.35f, 0.2f}, {-0.75f + 0.5f * j, -h + 0.45f, len - 0.6f}, 0.15f, 0.15f, 6, j % 2 ? hose : grey);
        mb.Box(-w, w, -h, h * 0.55f, len - 1.5f, len - 0.1f, grey);
        for (int j = 0; j < 3; j++) mb.Cyl({-0.7f + 0.7f * j, -0.2f, len - 0.2f}, {-0.7f + 0.7f * j, 0.15f, len + 0.5f}, 0.13f, 0.11f, 6, hose);
    }
}

// 機体の根元につなぐ柱。原点は付け根で、+Z がロケットの軸へ向く向き
inline void PadMast(PadMeshBuilder& mb) {
    const Color red = {170, 60, 38, 255}, grey = {166, 166, 160, 255};
    mb.OBox({0, 0.8f, 0}, {1.0f, 0, 0}, {0, 0.8f, 0}, {0, 0, 1.3f}, grey, PDM_PAINT);
    mb.OBox({0, 3.9f, 0.5f}, {0.7f, 0, 0}, {0, 3.4f, 0.5f}, {0, -0.10f, 0.65f}, red, PDM_PAINT);
    mb.OBox({0, 7.4f, 1.5f}, {0.75f, 0, 0}, {0, 0.7f, 0}, {0, 0, 1.0f}, grey, PDM_PAINT);
}

#include "launch_site_now.h"
#include "launch_site_india.h"
#include "launch_site_41.h"
#include "launch_site_baikonur.h"
#include "launch_site_shuttle.h"

// vx, vy, vz: 発射台から見た組立棟の場所（m。東・上・南）
inline PadSite GenPadSite(int kind, float vx, float vy, float vz) {
    PadSite s;
    PadMeshBuilder mb;
    if (kind == PAD_LC1) {
        GenPadBaikonur(mb, &s);
        return s;
    }
    if (kind == PAD_39S) {
        GenPadShuttle(mb, &s, vx, vz);
        return s;
    }
    if (kind == PAD_LC41) {
        GenPad41(mb, &s);
        return s;
    }
    if (kind == PAD_SLP) {
        GenSriharikota2(mb, &s, vx, vy, vz);
        return s;
    }
    if (kind == PAD_FLP) {
        GenSriharikota1(mb, &s);
        return s;
    }
    if (kind >= PAD_TNSC) {
        GenTanegashima(mb, &s, kind, vx, vy, vz);
        return s;
    }
    const bool now = kind == PAD_SLS;
    if (now) PadGround(mb, 1, {92, 108, 58, 255}); else PadGround(mb);
    s.ground = mb.Take();
    PadCrawlerway(mb, vx, vz, now);
    if (now) PadTowers39B(mb);
    s.far = mb.Take();
    PadMoundShape(mb, now);
    PadSurroundings(mb, now);
    s.site = mb.Take();
    if (now) {
        GenSlsLauncher(mb, &s);
        return s;
    }
    PadLauncher(mb);
    s.launcher = mb.Take();
    // 腕: 乗員の通路は 5 分前に引き込み済み、第1段の 2 本は点火の前、残りは離昇と同時に開く
    const float in = atan2f(-PAD_ARM_X, -PAD_ARM_Z);   // ロケットの軸へ向く角
    for (int k = 0; k < PAD_ARMS; k++) {
        PadArm(mb, k);
        const float t0 = k == 8 ? -330.0f : k == 0 ? -30.0f : k == 1 ? -16.7f : 0.0f, t1 = k == 8 ? -300.0f : k == 0 ? -22.0f : k == 1 ? -9.5f : 4.6f + 0.12f * k;
        s.parts.push_back({mb.Take(), {PAD_ARM_X, PAD_ROCKET + PAD_ARM[k].y, PAD_ARM_Z}, in, (float)((k == 8 ? 176.0 : 142.0) * PI / 180), t0, t1, 0, 0, 1});
    }
    const float az[PAD_MASTS] = {PI / 4, 3 * PI / 4, -3 * PI / 4};
    for (int k = 0; k < PAD_MASTS; k++) {
        PadMast(mb);
        s.parts.push_back({mb.Take(), {-sinf(az[k]) * 8.8f, PAD_DECK, -cosf(az[k]) * 8.8f}, az[k], az[k], 0, 1, 0.9f, 0, 1.6f});
    }
    return s;
}
