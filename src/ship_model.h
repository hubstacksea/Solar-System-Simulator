// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 自機モデル: 手続き的に生成するメッシュと専用シェーダ
//  単位: m、機首は -Z、上は +Y
//  マテリアル番号は texcoord.x に入れる（0: 塗装, 1: 金属, 2: ガラス, 3: ノズル発光, 4: 航法灯）
#pragma once
#include "raylib.h"
#include "raymath.h"
#include <cmath>
#include <cstring>
#include <array>
#include <vector>

enum ShipMat { SM_PAINT = 0, SM_METAL = 1, SM_GLASS = 2, SM_NOZZLE = 3, SM_NAVLIGHT = 4, SM_ENGINE = 5, SM_PLAIN = 6, SM_GROUND = 7 };   // SM_PLAIN: 外板の継ぎ目の線が入らない塗装

class ShipMeshBuilder {
public:
    // 格子状の曲面。P[r][c] を三角形でつなぎ、法線は隣接面の平均（滑らか）
    void Grid(const std::vector<std::vector<Vector3>>& P, bool wrap, const std::vector<std::vector<Color>>& C, ShipMat m) {
        int rows = (int)P.size(), cols = (int)P[0].size();
        int base = (int)pos.size();
        for (int r = 0; r < rows; r++)
            for (int c = 0; c < cols; c++) Add(P[r][c], {0, 0, 0}, C[r][c], m);
        int cmax = wrap ? cols : cols - 1;
        for (int r = 0; r + 1 < rows; r++) {
            for (int c = 0; c < cmax; c++) {
                int c1 = (c + 1) % cols;
                int a = base + r * cols + c, b = base + r * cols + c1, d = base + (r + 1) * cols + c, e = base + (r + 1) * cols + c1;
                SmoothTri(a, b, e);
                SmoothTri(a, e, d);
            }
        }
        for (int i = base; i < (int)pos.size(); i++) nrm[i] = Vector3Normalize(nrm[i]);
    }

    // 平面の円板（ノズル・吸気口など）
    void Disc(Vector3 center, Vector3 axis, float radius, int segs, Color c, ShipMat m) {
        axis = Vector3Normalize(axis);
        Vector3 t = fabsf(axis.y) < 0.9f ? Vector3{0, 1, 0} : Vector3{1, 0, 0};
        Vector3 u = Vector3Normalize(Vector3CrossProduct(axis, t)), v = Vector3CrossProduct(axis, u);
        int ci = Add(center, axis, c, m);
        int first = (int)pos.size();
        for (int i = 0; i <= segs; i++) {
            float a = 2 * PI * i / segs;
            Add(Vector3Add(center, Vector3Add(Vector3Scale(u, cosf(a) * radius), Vector3Scale(v, sinf(a) * radius))), axis, c, m);
        }
        for (int i = 0; i < segs; i++) Tri(ci, first + i, first + i + 1);
    }

    // z 軸に沿った回転体。profile は (z, 半径) の列
    void Revolve(float cx, float cy, const std::vector<Vector2>& profile, int segs, Color c, ShipMat m) {
        std::vector<std::vector<Vector3>> P;
        std::vector<std::vector<Color>> C;
        for (const Vector2& zr : profile) {
            std::vector<Vector3> row;
            for (int s = 0; s < segs; s++) {
                float a = 2 * PI * s / segs;
                row.push_back({cx + cosf(a) * zr.y, cy + sinf(a) * zr.y, zr.x});
            }
            P.push_back(row);
            C.push_back(std::vector<Color>(segs, c));
        }
        Grid(P, true, C, m);
    }

    // a から b への円柱（両端にふた）
    void Tube(Vector3 a, Vector3 b, float r, int segs, Color c, ShipMat m) {
        Vector3 ax = Vector3Normalize(Vector3Subtract(b, a));
        Vector3 t = fabsf(ax.y) < 0.9f ? Vector3{0, 1, 0} : Vector3{1, 0, 0};
        Vector3 u = Vector3Normalize(Vector3CrossProduct(ax, t)), v = Vector3CrossProduct(ax, u);
        std::vector<std::vector<Vector3>> P(2);
        for (int i = 0; i < segs; i++) {
            float ang = 2 * PI * i / segs;
            Vector3 o = Vector3Add(Vector3Scale(u, cosf(ang) * r), Vector3Scale(v, sinf(ang) * r));
            P[0].push_back(Vector3Add(a, o));
            P[1].push_back(Vector3Add(b, o));
        }
        Grid(P, true, std::vector<std::vector<Color>>(2, std::vector<Color>(segs, c)), m);
        Disc(a, Vector3Negate(ax), r, segs, c, m);
        Disc(b, ax, r, segs, c, m);
    }

    // a から b への角柱（側面は平らに陰影を付ける）。r は外接円の半径、rot は最初の頂点の角度 rad
    void Prism(Vector3 a, Vector3 b, float r, int sides, float rot, Color c, ShipMat m) {
        Vector3 ax = Vector3Normalize(Vector3Subtract(b, a));
        Vector3 t = fabsf(ax.y) < 0.9f ? Vector3{0, 1, 0} : Vector3{1, 0, 0};
        Vector3 u = Vector3Normalize(Vector3CrossProduct(ax, t)), v = Vector3CrossProduct(ax, u);
        auto corner = [&](int i) {
            float ang = rot + 2 * PI * i / sides;
            return Vector3Add(Vector3Scale(u, cosf(ang) * r), Vector3Scale(v, sinf(ang) * r));
        };
        for (int i = 0; i < sides; i++) {
            Vector3 o0 = corner(i), o1 = corner(i + 1);
            Vector3 n = Vector3Normalize(Vector3Add(o0, o1));
            int k = Add(Vector3Add(a, o0), n, c, m);
            Add(Vector3Add(a, o1), n, c, m);
            Add(Vector3Add(b, o1), n, c, m);
            Add(Vector3Add(b, o0), n, c, m);
            Tri(k, k + 1, k + 2);
            Tri(k, k + 2, k + 3);
        }
        for (int e = 0; e < 2; e++) {
            Vector3 p = e ? b : a, n = e ? ax : Vector3Negate(ax);
            int ci = Add(p, n, c, m);
            for (int i = 0; i <= sides; i++) Add(Vector3Add(p, corner(i)), n, c, m);
            for (int i = 0; i < sides; i++) Tri(ci, ci + 1 + i, ci + 2 + i);
        }
    }

    // 直方体（中心と各軸方向の半分の長さ）
    void Box(Vector3 c0, Vector3 h, Color c, ShipMat m) {
        const Vector3 N[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
        for (const Vector3& n : N) {
            Vector3 a = fabsf(n.x) > 0 ? Vector3{0, 1, 0} : Vector3{1, 0, 0};
            Vector3 b = Vector3CrossProduct(n, a);
            auto P = [&](float sa, float sb) {
                return Vector3{c0.x + (n.x + a.x * sa + b.x * sb) * h.x, c0.y + (n.y + a.y * sa + b.y * sb) * h.y,
                               c0.z + (n.z + a.z * sa + b.z * sb) * h.z};
            };
            int k = Add(P(-1, -1), n, c, m);
            Add(P(1, -1), n, c, m);
            Add(P(1, 1), n, c, m);
            Add(P(-1, 1), n, c, m);
            Tri(k, k + 1, k + 2);
            Tri(k, k + 2, k + 3);
        }
    }

    // 向きのある直方体。ax, ay, az は中心から各面までのベクトル（互いに直交）
    void OBox(Vector3 c0, Vector3 ax, Vector3 ay, Vector3 az, Color c, ShipMat m) {
        const Vector3 A[3] = {ax, ay, az};
        for (int f = 0; f < 6; f++) {
            Vector3 n = Vector3Scale(A[f / 2], f % 2 ? -1.0f : 1.0f), a = A[(f / 2 + 1) % 3], b = A[(f / 2 + 2) % 3];
            Vector3 cn = Vector3Add(c0, n), nn = Vector3Normalize(n);
            int k = Add(Vector3Subtract(Vector3Subtract(cn, a), b), nn, c, m);
            Add(Vector3Subtract(Vector3Add(cn, a), b), nn, c, m);
            Add(Vector3Add(Vector3Add(cn, a), b), nn, c, m);
            Add(Vector3Add(Vector3Subtract(cn, a), b), nn, c, m);
            Tri(k, k + 1, k + 2);
            Tri(k, k + 2, k + 3);
        }
    }

    // 放物面アンテナ: 縁の中心 rimCenter、開口の向き dir（凹面が向く方向）、半径 r、深さ depth
    void Dish(Vector3 rimCenter, Vector3 dir, float r, float depth, Color c, ShipMat m) {
        dir = Vector3Normalize(dir);
        Vector3 t = fabsf(dir.y) < 0.9f ? Vector3{0, 1, 0} : Vector3{1, 0, 0};
        Vector3 u = Vector3Normalize(Vector3CrossProduct(dir, t)), v = Vector3CrossProduct(dir, u);
        const int R = 8, S = 32;
        std::vector<std::vector<Vector3>> P;
        for (int i = 0; i <= R; i++) {
            float rr = r * i / R, z = depth * (1 - (rr * rr) / (r * r));
            std::vector<Vector3> row;
            for (int k = 0; k < S; k++) {
                float ang = 2 * PI * k / S;
                Vector3 o = Vector3Add(Vector3Scale(u, cosf(ang) * rr), Vector3Scale(v, sinf(ang) * rr));
                row.push_back(Vector3Add(Vector3Add(rimCenter, o), Vector3Scale(dir, -z)));
            }
            P.push_back(row);
        }
        Grid(P, true, std::vector<std::vector<Color>>(R + 1, std::vector<Color>(S, c)), m);
    }

    // 翼型断面を持つ翼面。root から spanDir 方向へ span だけ伸び、翼弦は z 方向
    void Wing(Vector3 root, Vector3 spanDir, Vector3 thickDir, float span, float leadRoot, float trailRoot, float leadTip,
              float trailTip, float thickRoot, float thickTip, Color c, ShipMat m) {
        const int N = 12, S = 8;
        std::vector<std::vector<Vector3>> P;
        std::vector<std::vector<Color>> C;
        for (int j = 0; j <= S; j++) {
            float v = (float)j / S;
            float lead = leadRoot + (leadTip - leadRoot) * v, trail = trailRoot + (trailTip - trailRoot) * v;
            float th = thickRoot + (thickTip - thickRoot) * v;
            Vector3 o = Vector3Add(root, Vector3Scale(spanDir, span * v));
            std::vector<Vector3> row;
            for (int k = 0; k <= 2 * N; k++) {
                // 後縁(上面) → 前縁 → 後縁(下面) の順に一周。前縁付近を細かくする
                float s = k <= N ? 1.0f - (float)k / N : (float)(k - N) / N;
                float u = 0.5f * (1 - cosf(PI * s));
                float yt = 5 * th * (0.2969f * sqrtf(u) - 0.126f * u - 0.3516f * u * u + 0.2843f * u * u * u - 0.1036f * u * u * u * u);
                float side = k <= N ? 1.0f : -1.0f;
                Vector3 p = Vector3Add(o, Vector3Scale(thickDir, yt * side));
                p.z = lead + (trail - lead) * u;
                row.push_back(p);
            }
            P.push_back(row);
            C.push_back(std::vector<Color>(2 * N + 1, c));
        }
        Grid(P, false, C, m);
    }

    // 四角形 1 枚（中心と、2 つの辺の半分のベクトル。表は a × b の向き。裏から見えないようにするには裏面を省いて描く）
    void Quad(Vector3 p, Vector3 a, Vector3 b, Color c, ShipMat m) {
        Vector3 n = Vector3Normalize(Vector3CrossProduct(a, b));
        int k = Add(Vector3Subtract(Vector3Subtract(p, a), b), n, c, m);
        Add(Vector3Subtract(Vector3Add(p, a), b), n, c, m);
        Add(Vector3Add(Vector3Add(p, a), b), n, c, m);
        Add(Vector3Add(Vector3Subtract(p, a), b), n, c, m);
        Tri(k, k + 1, k + 2);
        Tri(k, k + 2, k + 3);
    }

    // 三角形 1 枚（表は out の側）
    void Face(Vector3 a, Vector3 b, Vector3 c, Vector3 out, Color col0, ShipMat m) {
        Vector3 n = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(c, a)));
        if (Vector3DotProduct(n, out) < 0) { std::swap(b, c); n = Vector3Negate(n); }
        int k = Add(a, n, col0, m);
        Add(b, n, col0, m);
        Add(c, n, col0, m);
        Tri(k, k + 1, k + 2);
    }

    // 凸多角形 (x, y) を z0 から z1 まで伸ばした柱（面ごとに平らな陰影）
    void Extrude(const std::vector<Vector2>& poly, float z0, float z1, Color c, ShipMat m) {
        const int n = (int)poly.size();
        Vector2 g = {0, 0};
        for (const Vector2& q : poly) g = {g.x + q.x / n, g.y + q.y / n};
        for (int i = 0; i < n; i++) {
            const Vector2 a = poly[i], b = poly[(i + 1) % n];
            Vector3 nn = Vector3Normalize({b.y - a.y, a.x - b.x, 0});
            if (nn.x * (a.x - g.x) + nn.y * (a.y - g.y) < 0) nn = Vector3Negate(nn);
            int k = Add({a.x, a.y, z0}, nn, c, m);
            Add({b.x, b.y, z0}, nn, c, m);
            Add({b.x, b.y, z1}, nn, c, m);
            Add({a.x, a.y, z1}, nn, c, m);
            Tri(k, k + 1, k + 2);
            Tri(k, k + 2, k + 3);
        }
        for (int e = 0; e < 2; e++) {
            const float z = e ? z1 : z0;
            const Vector3 nn = {0, 0, (z1 > z0) == (e == 1) ? 1.0f : -1.0f};
            int k = Add({poly[0].x, poly[0].y, z}, nn, c, m);
            for (int i = 1; i < n; i++) Add({poly[i].x, poly[i].y, z}, nn, c, m);
            for (int i = 1; i + 1 < n; i++) Tri(k, k + i, k + i + 1);
        }
    }

    // 骨組みの細い棒（四角い断面、ふたなし）
    void Strut(Vector3 a, Vector3 b, float r, Color c, ShipMat m) {
        Vector3 ax = Vector3Normalize(Vector3Subtract(b, a));
        Vector3 t = fabsf(ax.y) < 0.9f ? Vector3{0, 1, 0} : Vector3{1, 0, 0};
        Vector3 u = Vector3Scale(Vector3Normalize(Vector3CrossProduct(ax, t)), r), v = Vector3CrossProduct(ax, u);
        Vector3 mid = Vector3Scale(Vector3Add(a, b), 0.5f), h = Vector3Scale(Vector3Subtract(b, a), 0.5f);
        Quad(Vector3Add(mid, u), v, Vector3Negate(h), c, m);
        Quad(Vector3Subtract(mid, u), v, h, c, m);
        Quad(Vector3Add(mid, v), u, h, c, m);
        Quad(Vector3Subtract(mid, v), u, Vector3Negate(h), c, m);
    }

    // 向き dir の軸のまわりの回転体。prof は (o からの距離, 半径) の列。段ごとに法線を分けるので、角がくっきり出る
    void Lathe(Vector3 o, Vector3 dir, const std::vector<Vector2>& prof, int segs, Color c, ShipMat m) {
        dir = Vector3Normalize(dir);
        Vector3 t = fabsf(dir.y) < 0.9f ? Vector3{0, 1, 0} : Vector3{1, 0, 0};
        Vector3 u = Vector3Normalize(Vector3CrossProduct(dir, t)), v = Vector3CrossProduct(dir, u);
        auto ring = [&](Vector2 p) {
            std::vector<Vector3> row;
            for (int i = 0; i < segs; i++) {
                float a = 2 * PI * i / segs;
                row.push_back(Vector3Add(Vector3Add(o, Vector3Scale(dir, p.x)),
                                         Vector3Add(Vector3Scale(u, cosf(a) * p.y), Vector3Scale(v, sinf(a) * p.y))));
            }
            return row;
        };
        for (size_t k = 0; k + 1 < prof.size(); k++)
            Grid({ring(prof[k]), ring(prof[k + 1])}, true, std::vector<std::vector<Color>>(2, std::vector<Color>(segs, c)), m);
        Disc(Vector3Add(o, Vector3Scale(dir, prof.front().x)), Vector3Negate(dir), prof.front().y, segs, c, m);
        Disc(Vector3Add(o, Vector3Scale(dir, prof.back().x)), dir, prof.back().y, segs, c, m);
    }

    // from 番目より後に足した頂点をずらす
    // from より後の頂点を左右に返す（面の向きも直す）
    void MirrorX(size_t from) {
        for (size_t i = from; i < pos.size(); i++) pos[i].x = -pos[i].x, nrm[i].x = -nrm[i].x;
        for (size_t i = 0; i + 2 < idx.size(); i += 3) if (idx[i] >= from) std::swap(idx[i + 1], idx[i + 2]);
    }
    void TurnZ(size_t from) { for (size_t i = from; i < pos.size(); i++) { pos[i] = {-pos[i].x, -pos[i].y, pos[i].z}; nrm[i] = {-nrm[i].x, -nrm[i].y, nrm[i].z}; } }   // Z 軸のまわりに 180° 回す
    void TurnY(size_t from) { for (size_t i = from; i < pos.size(); i++) { pos[i] = {-pos[i].x, pos[i].y, -pos[i].z}; nrm[i] = {-nrm[i].x, nrm[i].y, -nrm[i].z}; } }   // Y 軸のまわりに 180° 回す
    void ScaleXY(size_t from, float k) { for (size_t i = from; i < pos.size(); i++) { pos[i].x *= k; pos[i].y *= k; nrm[i] = Vector3Normalize({nrm[i].x, nrm[i].y, nrm[i].z * k}); } }
    void Shift(size_t from, Vector3 d) { for (size_t i = from; i < pos.size(); i++) pos[i] = Vector3Add(pos[i], d); }

    size_t Count() const { return pos.size(); }
    // 頂点 v0 から後ろを、点 h のまわりに y 軸で回す（+X を +Z へ角度 a）
    void TurnFrom(size_t v0, Vector3 h, float a) {
        auto turn = [&](Vector3 q) { return Vector3{q.x * cosf(a) - q.z * sinf(a), q.y, q.x * sinf(a) + q.z * cosf(a)}; };
        for (size_t i = v0; i < pos.size(); i++) pos[i] = Vector3Add(h, turn(Vector3Subtract(pos[i], h))), nrm[i] = turn(nrm[i]);
    }
    Mesh Build() {
        // 平らな面は、頂点の並びを法線の向きに合わせる（シェーダーは並びで表裏を決めるので、逆だと明るさが裏返る）
        for (size_t i = 0; i + 2 < idx.size(); i += 3) {
            const Vector3 n = nrm[idx[i]], n1 = nrm[idx[i + 1]], n2 = nrm[idx[i + 2]];
            if (Vector3DotProduct(n, n1) < 0.9999f || Vector3DotProduct(n, n2) < 0.9999f) continue;
            const Vector3 g = Vector3CrossProduct(Vector3Subtract(pos[idx[i + 1]], pos[idx[i]]), Vector3Subtract(pos[idx[i + 2]], pos[idx[i]]));
            if (Vector3DotProduct(g, n) < 0) std::swap(idx[i + 1], idx[i + 2]);
        }
        Mesh mesh = {0};
        mesh.vertexCount = (int)pos.size();
        mesh.triangleCount = (int)idx.size() / 3;
        mesh.vertices = (float*)MemAlloc(mesh.vertexCount * 3 * sizeof(float));
        mesh.normals = (float*)MemAlloc(mesh.vertexCount * 3 * sizeof(float));
        mesh.texcoords = (float*)MemAlloc(mesh.vertexCount * 2 * sizeof(float));
        mesh.colors = (unsigned char*)MemAlloc(mesh.vertexCount * 4);
        mesh.indices = (unsigned short*)MemAlloc(idx.size() * sizeof(unsigned short));
        for (int i = 0; i < mesh.vertexCount; i++) {
            mesh.vertices[i * 3] = pos[i].x; mesh.vertices[i * 3 + 1] = pos[i].y; mesh.vertices[i * 3 + 2] = pos[i].z;
            mesh.normals[i * 3] = nrm[i].x; mesh.normals[i * 3 + 1] = nrm[i].y; mesh.normals[i * 3 + 2] = nrm[i].z;
            mesh.texcoords[i * 2] = (float)mat[i]; mesh.texcoords[i * 2 + 1] = 0;
            mesh.colors[i * 4] = col[i].r; mesh.colors[i * 4 + 1] = col[i].g; mesh.colors[i * 4 + 2] = col[i].b; mesh.colors[i * 4 + 3] = col[i].a;
        }
        for (size_t i = 0; i < idx.size(); i++) mesh.indices[i] = idx[i];
        UploadMesh(&mesh, false);
        return mesh;
    }

private:
    std::vector<Vector3> pos, nrm;
    std::vector<Color> col;
    std::vector<int> mat;
    std::vector<unsigned short> idx;

    int Add(Vector3 p, Vector3 n, Color c, ShipMat m) {
        pos.push_back(p); nrm.push_back(n); col.push_back(c); mat.push_back(m);
        return (int)pos.size() - 1;
    }
    void Tri(int a, int b, int c) { idx.push_back((unsigned short)a); idx.push_back((unsigned short)b); idx.push_back((unsigned short)c); }
    void SmoothTri(int a, int b, int c) {
        Tri(a, b, c);
        Vector3 n = Vector3CrossProduct(Vector3Subtract(pos[b], pos[a]), Vector3Subtract(pos[c], pos[a]));
        nrm[a] = Vector3Add(nrm[a], n); nrm[b] = Vector3Add(nrm[b], n); nrm[c] = Vector3Add(nrm[c], n);
    }
};

// 探査機の機体モデル。単位 m。-Z が姿勢の基準（パーカーは耐熱シールドを太陽へ、ほかは高利得アンテナを地球へ向ける）
enum ProbeModel {
    PM_VOYAGER = 0, PM_PIONEER, PM_GALILEO, PM_GALILEO_PROBE, PM_CASSINI, PM_CASSINI_HUYGENS, PM_NEW_HORIZONS, PM_PARKER,
    PM_JUNO, PM_ROSETTA, PM_HAYABUSA2, PM_OSIRIS_REX, PM_DART, PM_JWST, PM_ISS, PM_HUBBLE,
    PM_BEPICOLOMBO, PM_JUICE, PM_EUROPA_CLIPPER, PM_LUCY, PM_PSYCHE, PM_HERA,
    // アポロ計画（-Z が前: ロケットと司令船は先端、月着陸船は天頂の側）。22・23 は天体の定義で使う番号
    PM_APOLLO_CSM, PM_APOLLO_LM, PM_SATURN_V, PM_SATURN_SII_LES, PM_SATURN_SII, PM_SATURN_SIVB, PM_APOLLO_CSM_LM, PM_APOLLO_CSM_LMA,
    PM_LM_ASCENT, PM_LM_DESCENT, PM_APOLLO_CM, PM_CM_DROGUE, PM_CM_MAIN, PM_APOLLO_CM_LM,
    // 司令船が離れた後の第3段（宇宙船アダプターの板を捨て、中の月着陸船が見える形と、月着陸船を引き出した後の形）、
    // 捨てたアダプターの板 1 枚、脚をたたんだ月着陸船（脚は月を回る軌道で月着陸船を起動する時に開く。13 号はその前に
    // 着陸を中止した）
    PM_SIVB_LM, PM_SIVB_EMPTY, PM_SLA_PANEL, PM_LM_JETT,
    // 第1段を切り離した後、段間リングを捨てる前のサターン（第2段の下に段間リング）と、切り離した第1段・段間リング・第2段
    // （上に第3段との間の円錐の段間が付いたまま）
    PM_SATURN_SII_RING, PM_SIC_SPENT, PM_SII_RING_SPENT, PM_SII_SPENT,
    // 月着陸船の脚を開いた後のドッキングした形（脚は月を回る軌道で、切り離しの前に開く）、大気に入る前に切り離した機械船
    PM_APOLLO_CSM_LMG, PM_APOLLO_SM,
    // 15・16 号が月を回る軌道で機械船の科学機器室から放った子衛星（ブームをたたんだ形と開いた形）
    PM_SUBSAT_STOWED, PM_SUBSAT,
    // 15〜17 号の機械船の科学機器室: 扉を捨てた後の開いた所（司令・機械船と同じ座標で重ねて描く）と、捨てた扉
    PM_SIM_BAY, PM_SIM_DOOR,
    // 15〜17 号の地球へ戻る途中の船外活動: 宇宙服の司令船操縦士、ハッチに立つ乗員（上半身）、司令船の開いたハッチの口（司令・
    // 機械船と同じ座標で重ねて描く）とハッチの扉
    PM_EVA_SUIT, PM_EVA_HATCH_CREW, PM_CM_HATCHWAY, PM_CM_HATCH,
    // ホイヘンス（-Z が上）: 大気に入る時の形（前面シールドと後部カバー）、主パラシュート、安定用パラシュート、着地した本体
    PM_HUYGENS_ENTRY, PM_HUYGENS_MAIN, PM_HUYGENS_STAB, PM_HUYGENS,
    // 火星の着陸機（キュリオシティ。パーシビアランスだけの形は後ろの _M20。-Z が上、原点はローバーの車輪の接地面）: 大気に入る時の形（前面
    // シールドと背面カバー）、パラシュートを開いた形、前面シールドを捨てた後（中のローバーと降下段が見える）、ローバー、
    // 降下段（原点は底。ローバーの上に別に描く）、スカイクレーンの吊りひも（長さ 1 m。吊り下げた長さに伸ばして描く）
    PM_EDL_ENTRY, PM_EDL_CHUTE, PM_EDL_BACKSHELL, PM_MARS_ROVER, PM_DESCENT_STAGE, PM_BRIDLES,
    // スピリット・オポチュニティ（-Z が上、原点はエアバッグの下の端）: 大気に入る時の形、パラシュート、前面シールドを捨てた後、
    // 着陸機をひもで 20 m 下へ吊った形、エアバッグをふくらませた形、跳ねて転がるエアバッグ、ローバー
    PM_MER_ENTRY, PM_MER_CHUTE, PM_MER_BACKSHELL, PM_MER_BRIDLE, PM_MER_AIRBAG_DESC, PM_AIRBAG, PM_MER_ROVER,
    // フェニックス・インサイト（-Z が上、原点は脚の下の端）: 大気に入る時の形、パラシュート、前面シールドを捨てた後、
    // 背面カバーから離れてエンジンで降りる着陸機、太陽電池を開いた着陸機（フェニックス、インサイト）
    PM_LEG_ENTRY, PM_LEG_CHUTE, PM_LEG_BACKSHELL, PM_LEG_POWERED, PM_PHX_LANDED, PM_INSIGHT_LANDED,
    // アルテミス計画（原点はオリオンの司令船の底、-Z が前）: 発射台の SLS、固体ロケットを切り離した後、機械船のフェアリングを捨てた後
    // （脱出塔はまだ）、脱出塔も捨てた後、中央の段を切り離した後の上段とオリオン（太陽電池をたたんだ形と開いた形）、オリオン
    // （83 は天体の定義で使う番号）、司令船、ドローグ・パラシュート、主パラシュート
    PM_SLS, PM_SLS_CORE, PM_SLS_CORE_LAS, PM_SLS_CORE_OPEN, PM_ICPS_ORION, PM_ICPS_ORION_SA, PM_ORION, PM_ORION_CM, PM_ORION_DROGUE,
    PM_ORION_MAIN,
    // 切り離した部品（どれも切り離す前と同じ座標）: 固体ロケット 1 本（x の正の側）、中央の段と段間アダプター、脱出塔、フェアリングの板
    // 1 枚、上段とオリオン用アダプター、機械船、着水で切り離した主パラシュート
    PM_SRB_SPENT, PM_CORE_SPENT, PM_LAS_SPENT, PM_SAJ_PANEL, PM_ICPS_SPENT, PM_ESM_SPENT, PM_MAIN_CHUTES,
    // アポロの司令船が着水で切り離した主パラシュート（司令船と同じ座標）
    PM_CM_MAIN_CHUTES,
    // アポロ 15 号: 主パラシュートの 1 つがしぼんだ後の司令船（開いた 2 つ）、しぼんでいく 1 つ（司令船と同じ座標。
    // 横に縮めて描く）、着水で切り離した主パラシュート（開いた 2 つとしぼんだ 1 つ）
    PM_CM_MAIN_FAIL, PM_CM_FAILED_CANOPY, PM_CM_MAIN_CHUTES_FAIL,
    // MTM を切り離した後のベピコロンボ（MPO と、日よけ MOSIF に覆われたみお）
    PM_BEPICOLOMBO_MCS,
    // ガリレオから切り離した木星の大気圏突入機（-Z が前面シールド）、DART から切り離した小型衛星 LICIACube、
    // LICIACube を積んだままの DART
    PM_JUPITER_PROBE, PM_LICIACUBE, PM_DART_LICIA,
    // メッセンジャー・ドーン・NEAR シューメーカー・スターダスト・ディープ・インパクト（本体）・その衝突機（102〜107 は天体の定義で
    // 使う番号）と、ディープ・インパクトの回る高利得アンテナ
    PM_MESSENGER, PM_DAWN, PM_NEAR, PM_STARDUST, PM_DEEP_IMPACT, PM_DI_IMPACTOR, PM_DEEP_IMPACT_HGA,
    // ユリシーズ・はやぶさ（109・110 は天体の定義で使う番号）と、はやぶさのカプセル（2010 年 6 月 13 日に切り離すまで重ねて描く）
    PM_ULYSSES, PM_HAYABUSA, PM_HAYABUSA_CAPSULE,
    // マンガルヤーン・天問 1 号・チャンドラヤーン 3 号の着陸機ヴィクラム（-Z が上）・その推進モジュール（112〜115 は天体の定義で
    // 使う番号）と、着陸機を載せたままの推進モジュール（2023 年 8 月 17 日に分かれるまで）
    PM_MOM, PM_TIANWEN1, PM_VIKRAM, PM_CH3_PM, PM_CH3_STACK, PM_SLIM,
    // あかつき・ヴィーナス・エクスプレス・MMX（118〜120 は天体の定義で使う番号）
    PM_AKATSUKI, PM_VENUS_EXPRESS, PM_MMX,
    // MMX を打ち上げた H3 ロケット 10 号機（H3-24L。原点は MMX の中心、-Z が前）: 発射台の機体、SRB-3 の 1 組目を切り離した後、
    // 2 組目も切り離した後、フェアリングを捨てた後、第 1 段を切り離した後の第 2 段。切り離した部品（切り離す前と同じ座標）:
    // SRB-3 1 本（45° の向き）、フェアリングの半分（+X の側）、第 1 段。太陽電池パドルをたたんだ MMX（MMX と同じ座標）
    PM_H3, PM_H3_2SRB, PM_H3_CORE, PM_H3_CORE_OPEN, PM_H3_STAGE2, PM_H3_SRB, PM_H3_FAIRING, PM_H3_STAGE1, PM_MMX_STOWED,
    // 中国の宇宙ステーション「天宮」（130 は天体の定義で使う番号。-Z が進む向き、+Y が天頂、原点は 3 つのモジュールの重心のあたり）:
    // 完成した T 字の形（2022-11-03 から）、天和だけ、問天が前の口、問天が右の口、問天が右で夢天が前の口。太陽電池は太陽を追って回るので
    // 別に描く（長さが ±Z、受光面が +Y の、左右 1 組）: 天和のもの、問天・夢天のもの
    PM_CSS, PM_CSS_CORE, PM_CSS_W_FWD, PM_CSS_W, PM_CSS_M_FWD, PM_CSS_WING_CORE, PM_CSS_WING_LAB,
    // ISS の、太陽を追って回る部分（PM_ISS の本体とは別に描く）: トラスの外側、主な翼 1 組、後から足した iROSA 1 枚、ロシア側の翼 1 組
    PM_ISS_OUTER, PM_ISS_WING, PM_ISS_IROSA, PM_ISS_RSWING,
    PM_HUBBLE_WING,   // ハッブルの太陽電池（左右 1 組。筒と直角の軸で回るので別に描く）
    PM_PARKER_WING,   // パーカーの太陽電池 1 枚（原点は付け根のちょうつがい。+X へ伸び、受光面が -Z）
    PM_ROSETTA_WING, PM_PHILAE,   // ロゼッタの太陽電池（左右 1 組。+Y が受光面）と、切り離す前の着陸機フィラエ
    PM_HAYABUSA2_CAPSULE,         // はやぶさ2 の再突入カプセル（切り離すまで重ねて描く）
    PM_GALILEO_HGA_STOWED, PM_GALILEO_HGA_STUCK,   // ガリレオの高利得アンテナ: たたんだ形と、1991 年 4 月に開きかけて止まった形
    PM_MESSENGER_WING, PM_DAWN_WING,   // メッセンジャー（受光面が -Z）とドーン（+Y が受光面）の、X 軸で回る太陽電池（左右 1 組）
    // オシリス・レックス・DART・サイキの、X 軸で回る太陽電池（+Y が受光面。左右 1 組）と、オシリス・レックスの試料回収カプセル
    PM_OSIRIS_REX_WING, PM_OSIRIS_REX_CAPSULE, PM_DART_WING, PM_PSYCHE_WING,
    // ベピコロンボ: みおが離れた後の MPO（日よけは付いたまま）、MTM の太陽電池（+Y が受光面）、MPO の太陽電池（-Z へ伸び、+Y が受光面）、回るアンテナ
    PM_BEPICOLOMBO_MPO, PM_BEPI_MTM_WING, PM_BEPI_MPO_WING, PM_BEPI_HGA,
    // JUICE・エウロパ・クリッパー・ヘラの、X 軸で回る太陽電池（+Y が受光面。左右 1 組）と、JUICE の回る中利得アンテナ
    PM_JUICE_WING, PM_JUICE_MGA, PM_EUROPA_CLIPPER_WING, PM_HERA_WING,
    PM_STARDUST_CAPSULE, PM_STARDUST_OPEN,   // スターダストの試料回収カプセル: 閉じた形と、開いて採集器を出した形（切り離すまで重ねて描く）
    PM_MOM_WING, PM_TIANWEN1_WING, PM_AKATSUKI_WING, PM_VENUS_EXPRESS_WING, PM_MMX_WING,
    PM_SLIM_LOST,                       // 着地の直前に主エンジンのノズルが 1 つ外れ、小型ロボットを放した後の SLIM
    PM_HUYGENS_COAST, PM_HUYGENS_MAIN_FS,   // 断熱材に包まれた、大気に入る前のホイヘンスと、主パラシュートを開いて前面シールドを外すまでの 30 秒の形
    // パーシビアランスのパラシュートとローバー（_LANDED は塔を寝かせた着陸直後、_STOWED は車輪もたたんだ形。MSL はキュリオシティ）
    PM_EDL_CHUTE_M20, PM_EDL_BACKSHELL_M20, PM_MSL_STOWED, PM_MSL_LANDED, PM_M20_ROVER, PM_M20_STOWED, PM_M20_LANDED,
    // 花びらを開いた着陸台に載ったスピリット・オポチュニティ、降りる途中のインサイト（PM_LEG_ はフェニックス）、地震計などを地面に置いた後のインサイト
    PM_MER_LANDED, PM_INS_BACKSHELL, PM_INS_POWERED, PM_INSIGHT_WORK,
    PM_CM_CHARRED, PM_CM_SPLASH,   // アポロの司令船: 大気の熱で焦げた後と、先端の覆いもパラシュートも無い着水の後
    // 15〜17 号の科学機器室の扉を捨てた後の形（ApolloBayModel）と、機器室の中身（子衛星を放った後、17 号）
    PM_CSM_BAY, PM_SM_BAY, PM_CSM_LM_BAY, PM_CSM_LMG_BAY, PM_CSM_LMA_BAY, PM_SIM_BAY_EMPTY, PM_SIM_BAY17,
    PM_EVA_SUIT_RED,   // ヘルメットに赤い帯のある船外の飛行士
    // アポロの月面に残した物（ApolloSurfaceAt）
    PM_LRV, PM_LRV_HGA, PM_ALSEP_CS, PM_ALSEP_ANT, PM_ALSEP_RTG, PM_ALSEP_PSE, PM_LRRR, PM_LRRR_STAND, PM_LRRR300, PM_LRRR300_STAND, PM_EASEP_PSE, PM_LUNAR_FLAG, PM_LUNAR_FLAG12,
    // 科学機器室から伸びる腕（15・16 号）とアンテナ（17 号）、船外活動の管（長さ 1 m の 1 節）
    PM_SIM_BOOM, PM_SIM_GAMMA, PM_SIM_MASS, PM_SIM_HF, PM_SIM_YAGI, PM_EVA_HOSE,
    PM_MOON_SUIT, PM_MOON_SUIT_LAST = PM_MOON_SUIT + 11,   // 月面の宇宙飛行士: 姿勢 MW_ の順に、普通と船長（赤い帯）
    PM_ORION_CHARRED, PM_ORION_SPLASH,   // オリオンの司令船: 大気の熱で焦げた後と、着水して風船を開いた後
    // はやぶさ2・あかつきを打ち上げた H-IIA ロケット（H2A202・4S 型。原点は探査機の中心、-Z が前）: 発射台の機体、SRB-A を切り離した後、
    // フェアリングを捨てた後、第 2 段。切り離した部品: SRB-A 1 本（+Y の側）、フェアリングの半分（+X の側）、第 1 段。太陽電池をたたんだ探査機
    PM_H2A, PM_H2A_CORE, PM_H2A_CORE_OPEN, PM_H2A_STAGE2, PM_H2A_SRB, PM_H2A_FAIRING, PM_H2A_STAGE1, PM_HAYABUSA2_STOWED, PM_AKATSUKI_STOWED,
    // チャンドラヤーン 3 号を打ち上げた LVM3: 発射台の機体、S200 を切り離した後、フェアリングを捨てた後、C25 と探査機だけ。切り離した部品: S200 2 本、
    // フェアリングの 2 枚、L110
    PM_LVM3, PM_LVM3_CORE, PM_LVM3_CORE_OPEN, PM_LVM3_C25, PM_LVM3_S200, PM_LVM3_S200B, PM_LVM3_FAIRING, PM_LVM3_L110,
    // マンガルヤーンを打ち上げた PSLV-XL: 発射台の機体、地上で点火した 4 本を切り離した後、6 本とも切り離した後、第 2 段から上、フェアリングを捨てた後、
    // 第 3 段から上、第 4 段。切り離した部品: 補助ロケット、第 1 段、フェアリングの半分、第 2 段、第 3 段。太陽電池とアンテナをたたんだ探査機
    PM_PSLV, PM_PSLV_AIRLIT, PM_PSLV_CORE, PM_PSLV_S2, PM_PSLV_S2_OPEN, PM_PSLV_S3, PM_PSLV_PS4, PM_PSLV_STRAP, PM_PSLV_PS1, PM_PSLV_FAIRING, PM_PSLV_PS2, PM_PSLV_PS3, PM_MOM_STOWED,
    // SLIM と XRISM を打ち上げた H-IIA（H2A202・4/4D-LC 型）: 発射台の機体、SRB-A を切り離した後、上のフェアリングを捨てた後、第 2 段から上、
    // XRISM が離れた後、下のフェアリングを開いた後。切り離した部品: 上と下のフェアリングの半分、下のフェアリングの上の円すい、XRISM
    PM_H2D, PM_H2D_CORE, PM_H2D_CORE_OPEN, PM_H2D_S2X, PM_H2D_S2L, PM_H2D_S2, PM_H2D_FAIRING, PM_H2D_LOWER, PM_H2D_CONE, PM_XRISM,
    // ボイジャーを打ち上げたタイタン IIIE・セントール（titan_rocket.h）: 発射台の機体、固体ロケットを離した後、第 1 段を離した後、フェアリングを
    // 捨てた後、セントールだけ、推進モジュールだけ。切り離した部品（固体ロケット 1 本、フェアリングの半分、第 1 段、第 2 段、空のセントール）と、
    // ブームをたたんだボイジャー
    PM_TITAN, PM_TITAN_CORE, PM_TITAN_S2, PM_TITAN_S2_OPEN, PM_TITAN_CENTAUR, PM_TITAN_PM, PM_TITAN_SRM, PM_TITAN_FAIRING, PM_TITAN_STAGE1, PM_TITAN_STAGE2, PM_TITAN_CENTAUR_EMPTY, PM_VOYAGER_STOWED,
    // ガガーリンのボストーク 1 号（vostok_rocket.h）: 発射台のロケット、補助ロケットを離した後、フェアリングを捨てた後、第 3 段と宇宙船、宇宙船。切り離した部品と、
    // 機械船を離したカプセル（焦げる前・後・脱出の後・パラシュート）、パラシュートで降りるガガーリンと地面に立つガガーリン
    PM_VOSTOK_K, PM_VOSTOK_K_CORE, PM_VOSTOK_K_OPEN, PM_VOSTOK_K_S3, PM_VOSTOK, PM_VOSTOK_BOOSTER, PM_VOSTOK_FAIRING, PM_VOSTOK_CORE, PM_VOSTOK_STAGE3, PM_VOSTOK_MODULE,
    PM_VOSTOK_BALL, PM_VOSTOK_BURNT, PM_VOSTOK_BURNT_OPEN, PM_VOSTOK_DROGUE, PM_VOSTOK_CHUTE, PM_GAGARIN_FALL, PM_GAGARIN_CHUTE, PM_GAGARIN,
    // ベネラ 9 号（venera.h）: 球を積んだ母船、母船だけ、突入の球（焦げる前・後）、減速のパラシュート、主パラシュート、着陸機（降下中・着地の後）、
    // 切り離した部品（上半分の殻、下半分の殻、主パラシュート）、着地点の地面と岩 3 組
    PM_VENERA, PM_VENERA_BUS, PM_VEN_SPHERE, PM_VEN_BURNT, PM_VEN_BRAKE, PM_VEN_LANDER, PM_VEN_LANDED, PM_VEN_UPPER, PM_VEN_LOWER, PM_VEN_CHUTES,
    PM_VEN_GROUND, PM_VEN_ROCKS1, PM_VEN_ROCKS2, PM_VEN_ROCKS3, PM_VEN_ROCKS4,
    // パラシュートの場面で離れていく部品: 司令船・オリオンの先端の覆い、覆いの無い司令船（オリオン）、火星の着陸機の背面カバーと傘（キュリオシティ・
    // パーシビアランス・スピリット・フェニックス）、前面シールド 3 種、ホイヘンスの後ろの覆いと前面シールド
    PM_CM_APEX, PM_ORION_APEX, PM_ORION_BARE, PM_EDL_SHELL_CHUTE, PM_EDL_SHELL_CHUTE_M20, PM_MER_SHELL_CHUTE, PM_LEG_SHELL_CHUTE,
    PM_EDL_SHIELD, PM_MER_SHIELD, PM_LEG_SHIELD, PM_HUYGENS_COVER, PM_HUYGENS_SHIELD,
    // スペースシャトル コロンビア（shuttle.h）: 打ち上げの姿、固体ロケットを離した後、軌道船（扉を閉じた・開いた・脚を出した）、離れたタンクと固体ロケット
    PM_STS_STACK, PM_STS_ASCENT, PM_STS_ORB, PM_STS_OPEN, PM_STS_GEAR, PM_STS_TANK, PM_STS_SRB_R, PM_STS_SRB_L,
    // インジェニュイティ（ingenuity.h）: 機体、上下のローター、回っている時のローターの円
    PM_HELI, PM_HELI_UPPER, PM_HELI_LOWER, PM_HELI_DISC_U, PM_HELI_DISC_L,
    PM_SPUT_K, PM_SPUT_K_CORE, PM_SPUTNIK, PM_SPUT_CORE, PM_SPUT_NOSE, PM_SPUT_BOOSTER,   // スプートニク 1 号とロケット（sputnik.h）
    PM_H2C_FRESH, PM_H2C_BURNT, PM_H2C_FRONT, PM_H2C_BACK, PM_H2C_BOX, PM_H2C_CHUTE,   // はやぶさ2 のカプセル（hayabusa2_capsule.h）
    PM_PHILAE_BODY, PM_PHILAE_LEG,   // 切り離した後のフィラエ（philae.h）: 本体と、3 本に使う脚
    PM_LUNO, PM_LUNO_WHEEL, PM_LUNO_LID, PM_LUNO_STAGE, PM_LUNO_RAMP,   // ルノホート 1 号（lunokhod.h）: 車体、車輪、ふた、着陸段、斜路
    PM_COUNT
};
// 科学機器室の扉を捨てた後の形。機械船の無い形なら -1
inline int ApolloBayModel(int pm) {
    switch (pm) {
    case PM_APOLLO_CSM: return PM_CSM_BAY;
    case PM_APOLLO_SM: return PM_SM_BAY;
    case PM_APOLLO_CSM_LM: return PM_CSM_LM_BAY;
    case PM_APOLLO_CSM_LMG: return PM_CSM_LMG_BAY;
    case PM_APOLLO_CSM_LMA: return PM_CSM_LMA_BAY;
    default: return -1;
    }
}
static_assert(PM_VENERA == 296, "ベネラ 9 号の母船の番号（src/solar_data.h）");
static_assert(PM_MOM == 112 && PM_CH3_PM == 115 && PM_SLIM == 117 && PM_AKATSUKI == 118 && PM_VENUS_EXPRESS == 119 && PM_MMX == 120 && PM_CSS == 130,
              "番号は src/solar_data.h の探査機の定義で使う");
// 科学機器室の扉: 幅 5 ft・長さ 9.5 ft（1.5 × 2.9 m）、170 lb（15 号の Flight Journal の管制センターの説明）。機械船の側面の
// 向き SIM_ANG（高利得アンテナの反対側とする）を中心に幅の分の角度 ±SIM_HALF、司令・機械船の座標の z SIM_ZC を中心に長さ
// SIM_LEN（機械船の長さの向きの位置は推定）
const float SIM_ANG = 0.75f * PI, SIM_HALF = 0.398f, SIM_ZC = -0.75f, SIM_LEN = 2.9f;
// 司令船の横のハッチ（幅 34 in・高さ 29 in）: 司令・機械船の座標で、円錐の側面の z HATCH_ZC を中心に幅 HATCH_W・高さ HATCH_H（母線に
// 沿った長さ）。向きは機体の -Z 軸（CSM_MINUS_Z。科学機器室の真ん中から 38°）。円錐の半頂角は 33°
const float HATCH_ZC = -4.80f, HATCH_W = 0.86f, HATCH_H = 0.74f, CM_CONE_K = 0.6494f;
inline float CmConeR(float z) { return 1.92f - (-3.93f - z) * CM_CONE_K; }

inline void OpenLathe(ShipMeshBuilder& mb, Vector3 o, Vector3 dir, const std::vector<Vector2>& prof, int segs, Color c, ShipMat m);
inline Vector3 VLerp(Vector3 a, Vector3 b, float f);
// アポロの機体の部品。寸法は Apollo 11 Press Kit・LM Structures Study Guide（Grumman, 1967）・Apollo の写真から。
// 司令船は底の直径 3.91 m・探り棒まで 3.48 m、機械船は筒 4.47 m と主エンジンのノズル 2.97 m。細かい部品の形と位置は目安
const float CSM_PORT = 6.45f;      // 司令・機械船の原点から、ドッキングの輪までの長さ（-Z の向き）m
const float CSM_SM_AFT = 0.75f;    // 機械船の筒の後ろの端の z（ノズルの出口は 3.72）
const float LM_PORT_H = 6.09f;     // 月着陸船の接地面から、上のドッキングの口までの高さ（X 座標 310.6 in）m
const float HGA_ANG = -PI / 4, CSM_MINUS_Z = 173 * DEG2RAD;   // 高利得アンテナの向き（科学機器室の反対側）と、機体の -Z 軸（ハッチの側）の向き

// 円筒か円錐に沿った板。中心の角度 a・半分の角度 ha、z0 から z1、その両端の半径
inline void CurvedPatch(ShipMeshBuilder& mb, float a, float ha, float z0, float r0, float z1, float r1, Color c, ShipMat m, int n = 0) {
    if (n <= 0) n = std::max(1, (int)ceilf(ha * 2 / 0.12f));
    std::vector<std::vector<Vector3>> P(2);
    for (int k = 0; k <= n; k++) {
        const float t = a - ha + 2 * ha * k / n;
        P[0].push_back({cosf(t) * r0, sinf(t) * r0, z0});
        P[1].push_back({cosf(t) * r1, sinf(t) * r1, z1});
    }
    mb.Grid(P, false, std::vector<std::vector<Color>>(2, std::vector<Color>(n + 1, c)), m);
}
// 4 点の面（表は out の側）
inline void Face4(ShipMeshBuilder& mb, Vector3 a, Vector3 b, Vector3 c, Vector3 d, Vector3 out, Color col, ShipMat m) {
    mb.Face(a, b, c, out, col, m);
    mb.Face(a, c, d, out, col, m);
}
// しわの寄った断熱の膜: 4 点の面を細かく分け、面の向きに少しずつずらす
inline void FoilPanel(ShipMeshBuilder& mb, Vector3 a, Vector3 b, Vector3 c, Vector3 d, Vector3 out, int nu, int nv, float amp, Color col, ShipMat m, int seed) {
    auto h = [&](int i, int j) { const float s = sinf((i * 12.9898f + j * 78.233f + seed * 37.719f)) * 43758.5453f; return s - floorf(s) - 0.5f; };
    auto pt = [&](int i, int j) {
        const float u = (float)i / nu, v = (float)j / nv;
        const bool edge = i == 0 || j == 0 || i == nu || j == nv;
        return Vector3Add(VLerp(VLerp(a, b, u), VLerp(d, c, u), v), Vector3Scale(out, edge ? 0 : h(i, j) * amp * 2));
    };
    for (int i = 0; i < nu; i++)
        for (int j = 0; j < nv; j++) {
            const float k = 1 + h(i + 31, j + 17) * 0.16f;
            const Color q = {(unsigned char)std::min(255.0f, col.r * k), (unsigned char)std::min(255.0f, col.g * k), (unsigned char)std::min(255.0f, col.b * k), 255};
            Face4(mb, pt(i, j), pt(i + 1, j), pt(i + 1, j + 1), pt(i, j + 1), out, q, m);
        }
}
// 円錐の側面の、いちばん太い所から d m 先端の側の半径
inline float CmR(float d) { return 1.92f - (d - 0.18f) * CM_CONE_K; }

// 焦げた先端の覆い（パラシュートを出す前に捨てる）
inline void ApolloApex(ShipMeshBuilder& mb, float z0) {
    const Color skin = {124, 98, 70, 255}, in = {52, 46, 40, 255}, metal = {150, 152, 158, 255};
    OpenLathe(mb, {0, 0, z0}, {0, 0, -1}, {{1.96f, CmR(1.96f)}, {2.49f, CmR(2.49f)}, {2.53f, 0.45f}}, 72, skin, SM_PAINT);
    OpenLathe(mb, {0, 0, z0}, {0, 0, -1}, {{2.51f, 0.45f}, {2.46f, CmR(2.49f) - 0.03f}, {1.96f, CmR(1.96f) - 0.03f}}, 72, in, SM_PAINT);
    OpenLathe(mb, {0, 0, z0}, {0, 0, -1}, {{1.955f, CmR(1.96f) - 0.03f}, {1.955f, CmR(1.96f)}}, 72, metal, SM_METAL);
}
// 司令船。z0 はいちばん太い所。charred: 大気に入って焦げた表面。cover: 先端の覆い（パラシュートを出す前に捨てる）。返り値はドッキングの輪の z
inline float ApolloCM(ShipMeshBuilder& mb, float z0, bool charred = false, bool cover = true, bool probe = true) {
    const Color skin = charred ? Color{124, 98, 70, 255} : Color{204, 207, 213, 255}, seam = charred ? Color{74, 58, 44, 255} : Color{142, 145, 152, 255};
    const Color shield = charred ? Color{58, 46, 38, 255} : Color{150, 120, 88, 255}, metal = {150, 152, 158, 255}, dark = {30, 30, 33, 255}, glass = {24, 34, 52, 255};
    const ShipMat sm = charred ? SM_PAINT : SM_METAL;
    auto on = [&](float a, float d, float off) { const float r = CmR(d) + off; return Vector3{cosf(a) * r, sinf(a) * r, z0 - d}; };
    // 底の耐熱シールド（曲率半径 4.69 m）
    std::vector<Vector2> b;
    for (int k = 0; k <= 8; k++) { const float r = 0.001f + 1.79f * k / 8; b.push_back({z0 + 0.45f - (4.69f - sqrtf(4.69f * 4.69f - r * r)), r}); }
    b.push_back({z0 + 0.03f, 1.90f});
    b.push_back({z0 - 0.03f, 1.95f});
    b.push_back({z0 - 0.10f, 1.956f});
    b.push_back({z0 - 0.18f, 1.92f});
    mb.Revolve(0, 0, b, 72, shield, SM_PAINT);
    const float dTop = cover ? 2.49f : 1.96f;
    mb.Revolve(0, 0, {{z0 - 0.18f, CmR(0.18f)}, {z0 - 0.62f, CmR(0.62f)}, {z0 - 1.3f, CmR(1.3f)}, {z0 - dTop, CmR(dTop)}}, 72, skin, sm);
    auto ring = [&](float d) { CurvedPatch(mb, 0, PI, z0 - d + 0.008f, CmR(d - 0.008f) + 0.003f, z0 - d - 0.008f, CmR(d + 0.008f) + 0.003f, seam, sm, 60); };
    ring(0.60f);
    if (cover) ring(1.98f);
    if (cover) {
        mb.Revolve(0, 0, {{z0 - 2.49f, CmR(2.49f)}, {z0 - 2.53f, 0.40f}}, 48, metal, SM_METAL);
    } else {   // パラシュートの入っていた前の区画
        mb.Disc({0, 0, z0 - 1.90f}, {0, 0, -1}, CmR(1.90f) - 0.01f, 48, dark, SM_PAINT);
        for (int k = 0; k < 6; k++) {
            const float a = PI / 3 * k + 0.3f;
            mb.OBox({cosf(a) * 0.55f, sinf(a) * 0.55f, z0 - 2.02f}, {cosf(a) * 0.17f, sinf(a) * 0.17f, 0}, {-sinf(a) * 0.012f, cosf(a) * 0.012f, 0}, {0, 0, 0.13f}, metal, SM_METAL);
            if (k % 2) mb.Tube({cosf(a + 0.5f) * 0.56f, sinf(a + 0.5f) * 0.56f, z0 - 1.90f}, {cosf(a + 0.5f) * 0.56f, sinf(a + 0.5f) * 0.56f, z0 - 2.12f}, 0.08f, 16, metal, SM_METAL);
        }
    }
    // トンネルとドッキングの輪
    OpenLathe(mb, {0, 0, z0}, {0, 0, -1}, {{cover ? 2.50f : 1.90f, 0.40f}, {2.62f, 0.40f}, {2.63f, 0.43f}, {2.70f, 0.43f}, {2.70f, 0.37f}, {2.45f, 0.36f}}, 48, metal, SM_METAL);
    mb.Disc({0, 0, z0 - 2.46f}, {0, 0, -1}, 0.37f, 36, dark, SM_PAINT);
    for (int k = 0; k < 12; k++) { const float a = PI / 6 * k; mb.Box({cosf(a) * 0.34f, sinf(a) * 0.34f, z0 - 2.60f}, {0.02f, 0.02f, 0.05f}, {176, 178, 184, 255}, SM_METAL); }
    if (probe) {
        const Vector3 tip = {0, 0, z0 - 3.03f};
        mb.Tube({0, 0, z0 - 2.46f}, {0, 0, z0 - 2.96f}, 0.055f, 18, metal, SM_METAL);
        mb.Lathe({0, 0, z0 - 2.94f}, {0, 0, -1}, {{0, 0.06f}, {0.03f, 0.075f}, {0.09f, 0.03f}}, 18, {190, 192, 198, 255}, SM_METAL);
        for (int k = 0; k < 3; k++) {
            const float a = 2 * PI * k / 3 + 0.4f;
            const Vector3 r = {cosf(a) * 0.35f, sinf(a) * 0.35f, z0 - 2.58f}, m = {cosf(a) * 0.17f, sinf(a) * 0.17f, z0 - 2.80f};
            mb.Tube(r, m, 0.016f, 10, metal, SM_METAL);
            mb.Tube(m, {tip.x, tip.y, tip.z + 0.10f}, 0.014f, 10, metal, SM_METAL);
        }
    }
    // 窓とハッチ。ハッチのまわりに、前を見る三角に近い窓が 2 つ、横の窓が 2 つ
    auto plate = [&](float a, float d, float hw, float hh, float off, Color c, ShipMat m) {
        const float r = CmR(d), k = 0.8390f;   // 母線の向きの長さ → 軸の向きの長さ
        CurvedPatch(mb, a, hw / r, z0 - d + hh * k, CmR(d - hh * k) + off, z0 - d - hh * k, CmR(d + hh * k) + off, c, m);
    };
    const float H = CSM_MINUS_Z, hd = -3.75f - HATCH_ZC;
    plate(H, hd, HATCH_W * 0.5f + 0.02f, HATCH_H * 0.5f + 0.02f, 0.004f, seam, sm);
    plate(H, hd, HATCH_W * 0.5f, HATCH_H * 0.5f, 0.008f, skin, sm);
    plate(H, hd + 0.02f, 0.14f, 0.14f, 0.012f, dark, SM_PAINT);
    plate(H, hd + 0.02f, 0.11f, 0.11f, 0.015f, glass, SM_GLASS);
    for (int e = -1; e <= 1; e += 2) {
        plate(H + e * 0.62f, 1.28f, 0.13f, 0.19f, 0.006f, dark, SM_PAINT);
        plate(H + e * 0.62f, 1.28f, 0.10f, 0.16f, 0.010f, glass, SM_GLASS);
        plate(H + e * 1.22f, 1.10f, 0.19f, 0.19f, 0.006f, dark, SM_PAINT);
        plate(H + e * 1.22f, 1.10f, 0.16f, 0.16f, 0.010f, glass, SM_GLASS);
        // 手すり
        for (float d = 0.55f; d < 1.7f; d += 0.62f) {
            const float a = H + e * 0.40f;
            mb.Tube(on(a, d, 0.045f), on(a, d + 0.40f, 0.045f), 0.011f, 8, metal, SM_METAL);
            mb.Tube(on(a, d, 0), on(a, d, 0.045f), 0.010f, 8, metal, SM_METAL);
            mb.Tube(on(a, d + 0.40f, 0), on(a, d + 0.40f, 0.045f), 0.010f, 8, metal, SM_METAL);
        }
    }
    // 姿勢制御の噴射口 12 個（底の近くに 10 個、先端の近くに 2 個）
    auto port = [&](float a, float d) {
        const Vector3 n = Vector3Normalize({cosf(a), sinf(a), -CM_CONE_K});
        mb.Disc(on(a, d, 0.006f), n, 0.055f, 18, seam, sm);
        mb.Disc(on(a, d, 0.010f), n, 0.040f, 18, dark, SM_PAINT);
    };
    for (int e = -1; e <= 1; e += 2) {
        port(H + e * 0.09f, 1.85f);
        port(H + PI + e * 0.10f, 0.36f);
        for (int q = -1; q <= 1; q += 2) { port(H + e * PI / 2 + q * 0.06f, 0.36f); port(H + e * (PI / 2 + 0.42f) + q * 0.06f, 0.36f); }
    }
    if (charred)   // はがれ残った銀色の膜
        for (int k = 0; k < 26; k++) {
            const float a = k * 2.399f, d = 0.35f + fmodf(k * 0.377f, 1.0f) * 1.5f;
            plate(a, d, 0.05f + 0.10f * fmodf(k * 0.71f, 1.0f), 0.08f + 0.16f * fmodf(k * 0.53f, 1.0f), 0.0035f, {178, 172, 160, 255}, SM_METAL);
        }
    return z0 - 2.70f;
}

// 司令・機械船（CSM）。原点から前（-Z）へ 3.75 m がいちばん太い所。aft: 主エンジンと高利得アンテナ（打ち上げの間はアダプターの中）。
// cm: 司令船（false は切り離した機械船だけ）。bay: 科学機器室の扉を捨てた後（開いた口。中は SimBay）。返り値は先端（ドッキングの輪）の z
inline float ApolloCSM(ShipMeshBuilder& mb, float o, bool aft = true, bool cm = true, bool bay = false) {
    const Color skin = {186, 189, 196, 255}, plate = {198, 201, 207, 255}, seam = {118, 121, 128, 255}, white = {238, 238, 234, 255}, line = {150, 152, 156, 255};
    const Color dark = {38, 39, 43, 255}, metal = {150, 152, 158, 255}, bell = {92, 96, 104, 255}, foil = {170, 172, 178, 255};
    const float R = 1.956f, zf = o - 3.75f, zb = o + CSM_SM_AFT;
    if (!bay) {
        OpenLathe(mb, {0, 0, zb}, {0, 0, -1}, {{0, R}, {zb - zf, R}}, 96, skin, SM_METAL);
    } else {
        const float b0 = o + SIM_ZC - SIM_LEN / 2, b1 = o + SIM_ZC + SIM_LEN / 2;
        OpenLathe(mb, {0, 0, b0}, {0, 0, -1}, {{0, R}, {b0 - zf, R}}, 96, skin, SM_METAL);
        OpenLathe(mb, {0, 0, zb}, {0, 0, -1}, {{0, R}, {zb - b1, R}}, 96, skin, SM_METAL);
        CurvedPatch(mb, SIM_ANG + PI, PI - SIM_HALF, b0, R, b1, R, skin, SM_METAL, 84);
    }
    CurvedPatch(mb, 0, PI, zf, R - 0.012f, zf + 0.5f, R - 0.012f, dark, SM_PAINT, 60);   // 前の縁の内側
    mb.Disc({0, 0, zf + 0.49f}, {0, 0, -1}, R - 0.01f, 60, foil, SM_METAL);
    if (!cm)
        for (int k = 0; k < 6; k++) {   // 司令船を支えていた 6 本の梁と、タンクの頭
            const float a = PI / 3 * k + 0.2f;
            mb.OBox({cosf(a) * 1.55f, sinf(a) * 1.55f, zf + 0.30f}, {cosf(a) * 0.30f, sinf(a) * 0.30f, 0}, {-sinf(a) * 0.03f, cosf(a) * 0.03f, 0}, {0, 0, 0.18f}, metal, SM_METAL);
            const float t = a + PI / 6;
            std::vector<Vector2> p;
            for (int j = 0; j <= 8; j++) p.push_back({sinf(PI / 2 * j / 8) * 0.22f, std::max(0.001f, cosf(PI / 2 * j / 8) * 0.42f)});
            mb.Lathe({cosf(t) * 1.10f, sinf(t) * 1.10f, zf + 0.49f}, {0, 0, -1}, p, 28, k % 2 ? metal : Color{176, 150, 96, 255}, SM_METAL);
        }
    // 放熱板: 前の縁に燃料電池の 8 枚、後ろに環境制御の 2 枚（白い板に細い管）。境目の線
    auto radiator = [&](float a, float ha, float z0, float z1, int n) {
        CurvedPatch(mb, a, ha, z0, R + 0.012f, z1, R + 0.012f, white, SM_PAINT);
        for (int k = 0; k < n; k++) { const float z = z0 + (z1 - z0) * (k + 0.5f) / n; CurvedPatch(mb, a, ha - 0.015f, z - 0.009f, R + 0.017f, z + 0.009f, R + 0.017f, line, SM_PAINT); }
    };
    for (int k = 0; k < 8; k++) radiator(SIM_ANG + PI / 8 + PI / 4 * k, 0.33f, zf + 0.05f, zf + 0.56f, 4);
    for (int e = -1; e <= 1; e += 2) radiator(SIM_ANG + e * PI / 2, 65 * DEG2RAD, zb - 1.22f, zb - 0.10f, 6);
    auto band = [&](float z) { CurvedPatch(mb, 0, PI, z - 0.010f, R + 0.004f, z + 0.010f, R + 0.004f, seam, SM_METAL, 72); };
    band(zf + 0.60f);
    band(zb - 0.05f);
    const float SEC[6] = {25, 95, 155, 205, 275, 335};   // 6 つの区画の境目（科学機器室の真ん中から）
    for (float s : SEC) CurvedPatch(mb, SIM_ANG + s * DEG2RAD, 0.006f, zf + 0.60f, R + 0.005f, zb - 0.05f, R + 0.005f, seam, SM_METAL, 1);
    // 科学機器室の扉（15〜17 号は後で捨てる）
    for (int e = -1; e <= 1; e += 2) {
        CurvedPatch(mb, SIM_ANG + e * SIM_HALF, 0.005f, o + SIM_ZC - SIM_LEN / 2, R + 0.006f, o + SIM_ZC + SIM_LEN / 2, R + 0.006f, seam, SM_METAL, 1);
        CurvedPatch(mb, SIM_ANG, SIM_HALF, o + SIM_ZC + e * SIM_LEN / 2 - 0.008f, R + 0.006f, o + SIM_ZC + e * SIM_LEN / 2 + 0.008f, R + 0.006f, seam, SM_METAL);
    }
    // 姿勢制御の噴射口 4 組（90° おき）
    for (int k = 0; k < 4; k++) {
        const float a = PI / 2 * k, z = o - 2.35f;
        const Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
        auto at = [&](float r, float s, float dz) { return Vector3{n.x * r + t.x * s, n.y * r + t.y * s, z + dz}; };
        CurvedPatch(mb, a, 0.215f, z - 0.75f, R + 0.010f, z + 1.05f, R + 0.010f, plate, SM_METAL);
        mb.OBox(at(R + 0.10f, 0, 0), Vector3Scale(n, 0.10f), Vector3Scale(t, 0.19f), {0, 0, 0.19f}, plate, SM_METAL);
        mb.OBox(at(R + 0.215f, 0, 0), Vector3Scale(n, 0.02f), Vector3Scale(t, 0.13f), {0, 0, 0.13f}, metal, SM_METAL);
        for (int j = 0; j < 4; j++) {
            const Vector3 d = j == 0 ? Vector3{0, 0, 1} : j == 1 ? Vector3{0, 0, -1} : j == 2 ? t : Vector3Negate(t);
            const Vector3 dir = Vector3Normalize(Vector3Add(d, Vector3Scale(n, 0.18f))), c = Vector3Add(at(R + 0.15f, 0, 0), Vector3Scale(d, 0.17f));
            OpenLathe(mb, c, dir, {{0, 0.030f}, {0.07f, 0.045f}, {0.17f, 0.068f}, {0.22f, 0.074f}}, 20, bell, SM_METAL);
            OpenLathe(mb, c, dir, {{0.22f, 0.070f}, {0.07f, 0.040f}, {0.01f, 0.012f}}, 20, dark, SM_PAINT);
        }
    }
    // VHF アンテナ: 側面に立つ半円の板 2 枚（科学機器室と反対の側の、噴射口の少し後ろ。17 号の写真 AS17-145-22254 など）
    for (int e = 0; e < 2; e++) {
        const float a = SIM_ANG + (e ? 72 : -72) * DEG2RAD, z = o - 1.55f;
        const Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
        for (int k = 0; k < 14; k++) {
            auto q = [&](int j, float s) { const float g = PI * j / 14; return Vector3{n.x * (R + sinf(g) * 0.21f) + t.x * s, n.y * (R + sinf(g) * 0.21f) + t.y * s, z - cosf(g) * 0.21f}; };
            for (int s = -1; s <= 1; s += 2) mb.Face({n.x * R + t.x * 0.012f * s, n.y * R + t.y * 0.012f * s, z}, q(k, 0.012f * s), q(k + 1, 0.012f * s), Vector3Scale(t, (float)s), white, SM_PAINT);
            Face4(mb, q(k, -0.012f), q(k + 1, -0.012f), q(k + 1, 0.012f), q(k, 0.012f), n, metal, SM_METAL);
        }
    }
    // 司令船へつながる配管の覆い（ハッチの反対側）
    {
        const float a = CSM_MINUS_Z - PI;
        const Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
        mb.OBox({n.x * (R + 0.13f), n.y * (R + 0.13f), zf + 0.10f}, Vector3Scale(n, 0.13f), Vector3Scale(t, 0.21f), {0, 0, 0.42f}, plate, SM_METAL);
        mb.OBox({n.x * (R + 0.03f), n.y * (R + 0.03f), zf - 0.42f}, Vector3Scale(n, 0.20f), Vector3Scale(t, 0.19f), {0, 0, 0.12f}, plate, SM_METAL);
    }
    if (aft) {
        // 後ろの面: しわの寄った銀色の断熱の膜が、縁からふくらんでノズルの根元へ
        {
            const float rr[6] = {R - 0.02f, R - 0.02f, 1.78f, 1.35f, 0.95f, 0.62f}, zz[6] = {0, 0.16f, 0.27f, 0.31f, 0.30f, 0.26f};
            const int N = 90;
            for (int i = 0; i < 5; i++)
                for (int k = 0; k < N; k++) {
                    auto q = [&](int a, int b) {
                        b %= N;
                        const float h = sinf(a * 12.9898f + b * 78.233f) * 43758.5453f, w = (a == 0 || a == 5) ? 0 : (h - floorf(h) - 0.5f) * 0.045f, g = 2 * PI * b / N;
                        return Vector3{cosf(g) * (rr[a] + (a == 1 ? w * 0.5f : 0)), sinf(g) * (rr[a] + (a == 1 ? w * 0.5f : 0)), zb + zz[a] + w};
                    };
                    const float g = 2 * PI * (k + 0.5f) / N;
                    Face4(mb, q(i, k), q(i, k + 1), q(i + 1, k + 1), q(i + 1, k), i == 0 ? Vector3{cosf(g), sinf(g), 0} : Vector3{0, 0, 1}, i == 4 ? Color{196, 142, 108, 255} : Color{188, 184, 182, 255}, SM_METAL);
                }
        }
        const std::vector<Vector2> p = {{0.10f, 0.42f}, {0.35f, 0.56f}, {0.75f, 0.76f}, {1.25f, 0.94f}, {1.85f, 1.10f}, {2.45f, 1.20f}, {2.97f, 1.25f}};
        const Color hot = {122, 88, 78, 255}, ext = {92, 92, 92, 255};   // 上は銅色の燃焼室、下は灰色の継ぎ足し（15 号の写真 AS15-88-11968）
        OpenLathe(mb, {0, 0, zb}, {0, 0, 1}, std::vector<Vector2>(p.begin(), p.begin() + 5), 64, hot, SM_METAL);
        OpenLathe(mb, {0, 0, zb}, {0, 0, 1}, std::vector<Vector2>(p.begin() + 4, p.end()), 64, ext, SM_METAL);
        std::vector<Vector2> q;
        for (int k = (int)p.size() - 1; k >= 0; k--) q.push_back({p[k].x, p[k].y - 0.015f});
        OpenLathe(mb, {0, 0, zb}, {0, 0, 1}, q, 64, dark, SM_PAINT);
        mb.Disc({0, 0, zb + 0.11f}, {0, 0, 1}, 0.41f, 32, dark, SM_PAINT);
        for (int k = 4; k < 7; k += 2) mb.Lathe({0, 0, zb + p[k].x - (k == 6 ? 0.014f : 0)}, {0, 0, 1}, {{-0.014f, p[k].y - 0.010f}, {-0.014f, p[k].y + 0.014f}, {0.014f, p[k].y + 0.018f}, {0.014f, p[k].y - 0.004f}}, 64, ext, SM_METAL);
        // 高利得アンテナ: 直径 31 in（0.79 m）の皿 4 枚と、真ん中の 11 in 角の送受信器
        const Vector3 n = {cosf(HGA_ANG), sinf(HGA_ANG), 0}, t = {-sinf(HGA_ANG), cosf(HGA_ANG), 0};
        const Vector3 root = {n.x * 1.70f, n.y * 1.70f, zb + 0.05f}, hub = {n.x * 3.05f, n.y * 3.05f, zb + 0.30f};
        mb.Tube(root, hub, 0.045f, 14, metal, SM_METAL);
        mb.Tube({n.x * 1.55f - t.x * 0.2f, n.y * 1.55f - t.y * 0.2f, zb}, VLerp(root, hub, 0.45f), 0.022f, 10, metal, SM_METAL);
        const Vector3 f = Vector3Normalize(Vector3Add(n, {0, 0, 0.35f})), v = Vector3CrossProduct(f, t), c = Vector3Add(hub, Vector3Scale(f, 0.14f));
        mb.OBox(c, Vector3Scale(f, 0.05f), Vector3Scale(t, 0.14f), Vector3Scale(v, 0.14f), white, SM_PAINT);
        mb.Box(hub, {0.10f, 0.10f, 0.10f}, metal, SM_METAL);
        for (int k = 0; k < 4; k++) {
            const float a = PI / 4 + PI / 2 * k;
            const Vector3 m = Vector3Add(c, Vector3Add(Vector3Scale(t, cosf(a) * 0.62f), Vector3Scale(v, sinf(a) * 0.62f)));
            mb.Dish(Vector3Add(m, Vector3Scale(f, 0.06f)), f, 0.395f, 0.13f, white, SM_PAINT);
            mb.Tube(c, Vector3Subtract(m, Vector3Scale(f, 0.05f)), 0.020f, 10, metal, SM_METAL);
            mb.Tube(Vector3Subtract(m, Vector3Scale(f, 0.06f)), Vector3Add(m, Vector3Scale(f, 0.20f)), 0.018f, 10, metal, SM_METAL);
            mb.Disc(Vector3Add(m, Vector3Scale(f, 0.205f)), f, 0.05f, 16, metal, SM_METAL);
        }
    } else {
        mb.Disc({0, 0, zb}, {0, 0, 1}, R, 48, dark, SM_PAINT);
    }
    return cm ? ApolloCM(mb, zf) : zf;
}
// 科学機器室の中（15 号の打ち上げ前の写真 S71-2250X、15・17 号の軌道上の写真、15 号の Press Kit の配置図）。司令・機械船の座標。
// 2 枚の棚で 3 段に分かれ、前の段に地図作りのカメラとレーザー高度計、中の段の右にパノラマカメラ、左に船外活動の足の留め具と子衛星、
// 後ろの段に分光計。17 号（j17）は子衛星と分光計の代わりに、月のレーダー探査の装置・赤外線放射計・紫外線分光計。
// released: 子衛星を放った後（空の箱）。箱の寸法と細かい並びは目安
inline void SimBay(ShipMeshBuilder& mb, bool j17, bool released) {
    const Color dark = {40, 41, 45, 255}, wall = {150, 152, 150, 255}, white = {234, 234, 230, 255}, metal = {160, 162, 168, 255}, foil = {58, 66, 88, 255};
    const Color gold = {190, 138, 56, 255}, black = {22, 22, 25, 255}, brown = {120, 72, 58, 255}, glass = {24, 32, 50, 255};
    const Vector3 n = {cosf(SIM_ANG), sinf(SIM_ANG), 0}, rt = {sinf(SIM_ANG), -cosf(SIM_ANG), 0};   // 外向きと、外から先端を上に見た右
    const float R = 1.956f, zf = SIM_ZC - SIM_LEN / 2, xs = sinf(SIM_HALF) * R, ys = cosf(SIM_HALF) * R, yi = 1.02f, xi = xs * yi / ys;
    auto P = [&](float x, float y, float u) { return Vector3{n.x * y + rt.x * x, n.y * y + rt.y * x, zf + u}; };   // 右・中心からの高さ・前の縁からの長さ
    auto box = [&](float x0, float x1, float y0, float y1, float u0, float u1, Color c, ShipMat m) {
        mb.OBox(P((x0 + x1) / 2, (y0 + y1) / 2, (u0 + u1) / 2), Vector3Scale(rt, (x1 - x0) / 2), Vector3Scale(n, (y1 - y0) / 2), {0, 0, (u1 - u0) / 2}, c, m);
    };
    auto rod = [&](Vector3 a, Vector3 b, float r, Color c) { mb.Tube(a, b, r, 10, c, SM_METAL); };
    // 底と、両側の梁、前後の壁
    Face4(mb, P(-xi, yi, 0), P(xi, yi, 0), P(xi, yi, SIM_LEN), P(-xi, yi, SIM_LEN), n, dark, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) {
        Face4(mb, P(e * xi, yi, 0), P(e * xs, ys, 0), P(e * xs, ys, SIM_LEN), P(e * xi, yi, SIM_LEN), Vector3Scale(rt, (float)-e), wall, SM_METAL);
        for (int k = 1; k < 12; k++) { const float u = SIM_LEN * k / 12; rod(P(e * (xi + 0.02f), yi + 0.1f, u), P(e * (xs - 0.03f), ys - 0.04f, u), 0.012f, metal); }
        rod(P(e * (xs + 0.03f), ys + 0.05f, 0.04f), P(e * (xs + 0.03f), ys + 0.05f, SIM_LEN - 0.04f), 0.014f, metal);   // 縁の手すり
        for (int k = 0; k <= 5; k++) { const float u = 0.04f + (SIM_LEN - 0.08f) * k / 5; rod(P(e * (xs + 0.03f), ys - 0.01f, u), P(e * (xs + 0.03f), ys + 0.05f, u), 0.011f, metal); }
    }
    auto shelf = [&](float u, float t) {
        std::vector<Vector3> a, b;
        for (int k = 0; k <= 8; k++) { const float g = SIM_HALF * (k / 4.0f - 1); a.push_back(P(sinf(g) * (R - 0.03f), cosf(g) * (R - 0.03f), u - t)); b.push_back(P(sinf(g) * (R - 0.03f), cosf(g) * (R - 0.03f), u + t)); }
        for (int e = -1; e <= 1; e += 2) {
            const auto& v = e < 0 ? a : b;
            for (int k = 0; k < 8; k++) mb.Face(P(0, yi, u + e * t), v[k], v[k + 1], {0, 0, (float)e}, wall, SM_METAL);
        }
        for (int k = 0; k < 8; k++) Face4(mb, a[k], a[k + 1], b[k + 1], b[k], n, white, SM_PAINT);
    };
    shelf(0.012f, 0.010f);
    shelf(0.62f, 0.022f);
    shelf(2.22f, 0.022f);
    shelf(SIM_LEN - 0.012f, 0.010f);
    // 前の段: 地図作りのカメラ（左）、レーザー高度計、フィルムの入れ物（右）
    box(-0.56f, -0.02f, 1.10f, 1.66f, 0.10f, 0.54f, metal, SM_METAL);
    box(-0.50f, -0.26f, 1.66f, 1.74f, 0.14f, 0.50f, black, SM_PAINT);
    mb.Lathe(P(-0.16f, 1.64f, 0.34f), n, {{0, 0.10f}, {0.12f, 0.10f}, {0.12f, 0.075f}}, 28, white, SM_PAINT);
    mb.Disc(P(-0.16f, 1.765f, 0.34f), n, 0.075f, 28, glass, SM_GLASS);
    box(0.08f, 0.54f, 1.12f, 1.74f, 0.09f, 0.55f, white, SM_PAINT);
    FoilPanel(mb, P(0.08f, 1.75f, 0.09f), P(0.54f, 1.75f, 0.09f), P(0.54f, 1.75f, 0.55f), P(0.08f, 1.75f, 0.55f), n, 7, 7, 0.014f, foil, SM_METAL, 3);
    for (int k = 0; k < 3; k++) rod(P(-0.56f + 0.2f * k, 1.70f, 0.09f), P(-0.40f + 0.2f * k, 1.70f, 0.56f), 0.012f, white);
    // 中の段の右: パノラマカメラ。前の端に回るレンズ、胴は断熱の膜、白い板が 2 枚
    box(0.02f, 0.62f, 1.12f, 1.66f, 1.05f, 2.14f, gold, SM_METAL);
    FoilPanel(mb, P(0.02f, 1.68f, 1.05f), P(0.62f, 1.68f, 1.05f), P(0.62f, 1.68f, 2.14f), P(0.02f, 1.68f, 2.14f), n, 8, 14, 0.018f, foil, SM_METAL, 5);
    box(0.08f, 0.52f, 1.68f, 1.76f, 1.10f, 1.46f, white, SM_PAINT);
    box(0.10f, 0.50f, 1.68f, 1.75f, 1.60f, 2.06f, j17 ? white : foil, j17 ? SM_PAINT : SM_METAL);
    rod(P(0.20f, 1.80f, 1.50f), P(0.40f, 1.80f, 1.54f), 0.012f, metal);
    mb.Tube(P(0.02f, 1.48f, 0.86f), P(0.60f, 1.48f, 0.86f), 0.17f, 30, metal, SM_METAL);
    mb.Lathe(P(0.31f, 1.62f, 0.86f), n, {{0, 0.15f}, {0.08f, 0.15f}, {0.08f, 0.115f}}, 32, white, SM_PAINT);
    mb.Disc(P(0.31f, 1.69f, 0.86f), n, 0.115f, 32, glass, SM_GLASS);
    // 中の段の左: 電子装置、足の留め具、子衛星の箱（17 号はレーダー探査の装置と、窒素のタンク）
    box(-0.66f, -0.30f, 1.16f, 1.52f, 0.72f, 0.94f, metal, SM_METAL);
    if (j17) {
        std::vector<Vector2> p;
        for (int k = 0; k <= 12; k++) p.push_back({-cosf(PI * k / 12) * 0.18f, std::max(0.001f, sinf(PI * k / 12) * 0.18f)});
        mb.Lathe(P(-0.40f, 1.36f, 1.20f), {0, 0, 1}, p, 32, gold, SM_METAL);
        box(-0.68f, -0.12f, 1.14f, 1.68f, 1.44f, 2.12f, white, SM_PAINT);
        for (int k = 0; k < 7; k++) box(-0.66f, -0.14f, 1.68f, 1.71f, 1.48f + 0.09f * k, 1.51f + 0.09f * k, metal, SM_METAL);
    } else {
        mb.Lathe(P(-0.45f, 1.42f, 0.98f), {0, 0, 1}, {{0, 0.02f}, {0.04f, 0.12f}, {0.20f, 0.15f}, {0.36f, 0.12f}, {0.40f, 0.02f}}, 24, brown, SM_PAINT);
        // 子衛星の箱: 上が丸い、郵便受けの形。外の側の端にふた
        std::vector<Vector3> a, b;
        const float cx = -0.40f, hw = 0.27f;
        a.push_back(P(cx - hw, 1.12f, 1.46f)); b.push_back(P(cx - hw, 1.12f, 2.12f));
        for (int k = 0; k <= 10; k++) { const float g = PI * k / 10; a.push_back(P(cx - cosf(g) * hw, 1.46f + sinf(g) * hw, 1.46f)); b.push_back(P(cx - cosf(g) * hw, 1.46f + sinf(g) * hw, 2.12f)); }
        a.push_back(P(cx + hw, 1.12f, 1.46f)); b.push_back(P(cx + hw, 1.12f, 2.12f));
        const Vector3 ca = P(cx, 1.4f, 1.46f), cb = P(cx, 1.4f, 2.12f), mid = P(cx, 1.4f, 1.79f);
        for (size_t k = 0; k + 1 < a.size(); k++) {
            const Vector3 o = Vector3Subtract(VLerp(VLerp(a[k], a[k + 1], 0.5f), VLerp(b[k], b[k + 1], 0.5f), 0.5f), mid);
            Face4(mb, a[k], a[k + 1], b[k + 1], b[k], o, released ? white : foil, released ? SM_PAINT : SM_METAL);
            mb.Face(a[k], a[k + 1], ca, {0, 0, -1}, released ? black : white, SM_PAINT);
            mb.Face(b[k], b[k + 1], cb, {0, 0, 1}, white, SM_PAINT);
        }
        if (released) mb.OBox(P(cx - hw - 0.02f, 1.80f, 1.30f), Vector3Scale(rt, 0.008f), Vector3Scale(n, 0.20f), {0, 0, 0.18f}, white, SM_PAINT);   // 開いたふた
    }
    // 船外活動の足の留め具: 台と、つま先を差し込む輪 2 つ
    box(-0.64f, -0.22f, 1.60f, 1.63f, 1.00f, 1.40f, metal, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {
        const float x = -0.43f + 0.125f * e;
        rod(P(x - 0.075f, 1.63f, 1.06f), P(x - 0.075f, 1.75f, 1.06f), 0.010f, gold);
        rod(P(x + 0.075f, 1.63f, 1.06f), P(x + 0.075f, 1.75f, 1.06f), 0.010f, gold);
        rod(P(x - 0.075f, 1.75f, 1.06f), P(x + 0.075f, 1.75f, 1.06f), 0.010f, gold);
    }
    // 後ろの段
    if (j17) {
        box(-0.62f, -0.10f, 1.12f, 1.72f, 2.34f, 2.80f, white, SM_PAINT);       // 光学記録器
        box(-0.52f, -0.20f, 1.72f, 1.76f, 2.42f, 2.72f, foil, SM_METAL);
        box(0.02f, 0.22f, 1.10f, 1.80f, 2.32f, 2.82f, white, SM_PAINT);         // 紫外線分光計
        box(0.30f, 0.62f, 1.14f, 1.64f, 2.36f, 2.60f, white, SM_PAINT);         // 赤外線放射計
        mb.Lathe(P(0.46f, 1.64f, 2.48f), n, {{0, 0.09f}, {0.08f, 0.09f}, {0.08f, 0.07f}}, 24, metal, SM_METAL);
        mb.Disc(P(0.46f, 1.70f, 2.48f), n, 0.07f, 24, black, SM_PAINT);
        box(0.30f, 0.62f, 1.14f, 1.50f, 2.66f, 2.82f, dark, SM_PAINT);
    } else {
        mb.Tube(P(-0.22f, 1.50f, 2.28f), P(-0.22f, 1.50f, 2.50f), 0.13f, 28, white, SM_PAINT);   // ガンマ線分光計
        mb.Lathe(P(-0.22f, 1.62f, 2.42f), n, {{0, 0.12f}, {0.08f, 0.12f}, {0.09f, 0.10f}, {0.09f, 0.001f}}, 28, white, SM_PAINT);
        box(0.16f, 0.62f, 1.14f, 1.68f, 2.27f, 2.52f, foil, SM_METAL);           // 質量分析計
        box(-0.62f, 0.62f, 1.14f, 1.72f, 2.56f, 2.84f, white, SM_PAINT);         // アルファ線・X 線分光計
        box(-0.40f, 0.06f, 1.72f, 1.745f, 2.60f, 2.80f, metal, SM_METAL);
        box(0.12f, 0.46f, 1.72f, 1.745f, 2.62f, 2.78f, black, SM_PAINT);
    }
    // 配線
    for (int k = 0; k < 4; k++) rod(P(0.66f - 0.02f * k, 1.60f - 0.08f * k, 0.70f), P(0.67f - 0.02f * k, 1.62f - 0.08f * k, 2.16f), 0.010f, k % 2 ? white : gold);
}

// 手足の姿勢（EvaSuit の座標）。[0] が右、[1] が左
struct SuitPose { Vector3 el[2], wr[2], hd[2], kn[2], an[2]; bool camera = false; };
// 船外活動の宇宙服（A7LB、身長 1.9 m ほど）。原点が腰、-Z が頭、+Y が顔の向き。whole が false なら腰から上だけ（ハッチに立つ乗員）。
// 地球へ戻る途中の船外活動では背中の生命維持装置は無く、首の後ろに予備の酸素の箱（OPS）を付け、宇宙船と管でつながる（管は描かない）。
// stripe: ヘルメットの赤い帯（16・17 号の写真 S72-37001・S72-49971）。姿勢（両手を前に出す）と体の太さは目安
inline void EvaSuit(ShipMeshBuilder& mb, bool whole, bool stripe, const SuitPose* pose = nullptr) {
    const Color suit = {232, 231, 224, 255}, fold = {206, 205, 198, 255}, visor = {204, 160, 62, 255}, metal = {164, 166, 172, 255}, glove = {214, 214, 210, 255};
    const Color blue = {60, 92, 160, 255}, red = {178, 44, 44, 255}, sole = {168, 158, 140, 255}, boot = {150, 150, 150, 255}, grey = {120, 122, 128, 255};
    // 先へ細くなる手足: 節ごとに少しくびれる
    auto limb = [&](Vector3 a, Vector3 b, float r0, float r1, int folds) {
        const Vector3 d = Vector3Subtract(b, a);
        const float L = Vector3Length(d);
        std::vector<Vector2> p;
        p.push_back({-r0 * 0.6f, r0 * 0.6f});
        for (int k = 0; k <= folds * 4; k++) { const float t = (float)k / (folds * 4); p.push_back({L * t, (r0 + (r1 - r0) * t) * (1 + 0.045f * cosf(t * folds * 2 * PI))}); }
        p.push_back({L + r1 * 0.5f, r1 * 0.6f});
        mb.Lathe(a, Vector3Normalize(d), p, 24, suit, SM_PAINT);
    };
    // 胴（前後に薄い楕円）
    const float H[8] = {0.10f, 0, -0.12f, -0.26f, -0.40f, -0.50f, -0.57f, -0.61f}, X[8] = {0.18f, 0.20f, 0.185f, 0.20f, 0.225f, 0.215f, 0.16f, 0.12f}, Y[8] = {0.14f, 0.15f, 0.14f, 0.15f, 0.16f, 0.15f, 0.13f, 0.12f};
    std::vector<std::vector<Vector3>> P(8);
    for (int i = 0; i < 8; i++)
        for (int k = 0; k < 32; k++) { const float a = -2 * PI * k / 32; P[i].push_back({cosf(a) * X[i], sinf(a) * Y[i], H[i]}); }
    mb.Grid(P, true, std::vector<std::vector<Color>>(8, std::vector<Color>(32, suit)), SM_PAINT);
    mb.Lathe({0, 0, -0.60f}, {0, 0, -1}, {{0, 0.135f}, {0.02f, 0.145f}, {0.04f, 0.135f}}, 32, metal, SM_METAL);   // 首の輪
    // ヘルメット（白い殻と、金色のバイザー）
    const Vector3 hc = {0, 0.015f, -0.78f};
    std::vector<Vector2> s;
    for (int k = 0; k <= 14; k++) { const float a = PI * (0.80f - 0.80f * k / 14); s.push_back({cosf(a) * 0.175f, std::max(0.001f, sinf(a) * 0.165f)}); }
    mb.Lathe(hc, {0, 0, -1}, s, 36, suit, SM_PAINT);
    std::vector<std::vector<Vector3>> V;
    for (int i = 0; i <= 8; i++) {
        V.push_back({});
        const float b = -0.62f + 1.20f * i / 8;
        for (int k = 0; k <= 16; k++) { const float a = PI / 2 + 1.25f - 2.5f * k / 16; V[i].push_back({hc.x + cosf(a) * cosf(b) * 0.176f, hc.y + sinf(a) * cosf(b) * 0.182f, hc.z - sinf(b) * 0.182f}); }
    }
    mb.Grid(V, false, std::vector<std::vector<Color>>(9, std::vector<Color>(17, visor)), SM_GLASS);
    if (stripe) {   // 額の上から後ろへ通る帯
        std::vector<std::vector<Vector3>> B;
        for (int i = 0; i <= 16; i++) {
            const float a = 0.92f - 2.6f * i / 16;
            B.push_back({});
            for (int e = -1; e <= 1; e += 2) B[i].push_back({hc.x - e * 0.024f, hc.y + sinf(a) * 0.170f, hc.z - cosf(a) * 0.179f});
        }
        for (int i = 0; i < 16; i++) Face4(mb, B[i][0], B[i][1], B[i + 1][1], B[i + 1][0], Vector3Subtract(VLerp(B[i][0], B[i + 1][1], 0.5f), hc), red, SM_PAINT);
    }
    // 首の後ろの酸素の箱
    const float by = pose ? -0.255f : -0.20f, bz = pose ? -0.70f : -0.66f;   // 月面では背中の装置の上に載る
    mb.Box({0, by, bz}, {0.24f, 0.075f, 0.125f}, suit, SM_PAINT);
    mb.Box({0, by - 0.078f, bz}, {0.20f, 0.004f, 0.09f}, fold, SM_PAINT);
    if (pose) {
        // 背中の生命維持装置（高さ 66 cm・奥行き 24 cm。ALSJ）、背負う帯、通信のアンテナ
        mb.Box({0, -0.275f, -0.235f}, {0.235f, 0.115f, 0.325f}, suit, SM_PAINT);
        mb.Box({0, -0.393f, -0.235f}, {0.205f, 0.004f, 0.285f}, fold, SM_PAINT);
        for (int k = 0; k < 2; k++) mb.Box({0, -0.399f, -0.42f + 0.30f * k}, {0.21f, 0.004f, 0.012f}, grey, SM_PAINT);
        mb.Tube({0.10f, by, bz - 0.12f}, {0.10f, by, bz - 0.42f}, 0.004f, 6, metal, SM_METAL);
        for (int e = -1; e <= 1; e += 2) {
            const Vector3 p[4] = {{e * 0.15f, -0.17f, -0.55f}, {e * 0.15f, 0.02f, -0.625f}, {e * 0.13f, 0.165f, -0.47f}, {e * 0.10f, 0.185f, -0.27f}};
            for (int k = 0; k < 3; k++) mb.Tube(p[k], p[k + 1], 0.014f, 8, fold, SM_PAINT);
            mb.Tube({e * 0.19f, -0.18f, -0.02f}, {e * 0.075f, 0.165f, -0.16f}, 0.012f, 8, fold, SM_PAINT);
            // 装置と胸をつなぐ管
            const Vector3 h[4] = {{e * 0.20f, -0.20f, -0.12f}, {e * 0.27f, 0.02f, -0.16f}, {e * 0.20f, 0.19f, -0.24f}, {e * 0.075f, 0.17f, -0.355f}};
            for (int k = 0; k < 3; k++) mb.Tube(h[k], h[k + 1], 0.017f, 8, grey, SM_PAINT);
        }
        // 胸の操作箱
        mb.Box({0, 0.215f, -0.26f}, {0.13f, 0.055f, 0.075f}, suit, SM_PAINT);
        mb.Box({0, 0.215f, -0.337f}, {0.10f, 0.035f, 0.004f}, grey, SM_PAINT);
        if (pose->camera) {   // 胸に付けたハッセルブラッドのカメラ
            mb.Box({0, 0.335f, -0.30f}, {0.052f, 0.075f, 0.055f}, metal, SM_METAL);
            mb.Tube({0, 0.41f, -0.30f}, {0, 0.50f, -0.30f}, 0.036f, 18, {40, 41, 45, 255}, SM_PAINT);
            mb.Disc({0, 0.502f, -0.30f}, {0, 1, 0}, 0.030f, 18, {24, 32, 50, 255}, SM_GLASS);
            mb.Tube({0, 0.335f, -0.245f}, {0, 0.345f, -0.13f}, 0.016f, 10, {40, 41, 45, 255}, SM_PAINT);
        }
    }
    for (int e = -1; e <= 1; e += 2) mb.Box({e * 0.15f, by - 0.084f, bz + 0.06f}, {0.03f, 0.004f, 0.02f}, grey, SM_PAINT);
    // 胸の管の口（青と赤）と、操作箱、腰の帯
    for (int k = 0; k < 6; k++) mb.Lathe({(k % 2 ? 0.075f : -0.075f), 0.135f, -0.44f + 0.085f * (k / 2)}, {0, 1, 0}, {{0, 0.028f}, {0.035f, 0.028f}, {0.035f, 0.016f}}, 16, k % 2 ? red : blue, SM_METAL);
    mb.Box({0, 0.175f, -0.17f}, {0.085f, 0.030f, 0.055f}, metal, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {
        const int si = e > 0 ? 1 : 0;
        const Vector3 sh = {e * 0.235f, 0, -0.50f}, el = pose ? pose->el[si] : Vector3{e * 0.36f, 0.12f, -0.29f};
        const Vector3 wr = pose ? pose->wr[si] : Vector3{e * 0.29f, 0.36f, -0.20f}, hd = pose ? pose->hd[si] : Vector3{e * 0.27f, 0.45f, -0.20f};
        limb(sh, el, 0.092f, 0.074f, 3);
        limb(el, wr, 0.074f, 0.058f, 3);
        mb.Lathe(wr, Vector3Normalize(Vector3Subtract(hd, wr)), {{-0.02f, 0.060f}, {0, 0.066f}, {0.025f, 0.060f}}, 20, e > 0 ? red : blue, SM_METAL);   // 手首の輪
        // 手: ap が指の向き、gx が指の並ぶ向き、gz が指の曲がる向き
        const Vector3 ap = pose ? Vector3Normalize(Vector3Subtract(hd, wr)) : Vector3{0, 1, 0};
        Vector3 gx = Vector3Subtract({1, 0, 0}, Vector3Scale(ap, ap.x));
        if (Vector3Length(gx) < 0.5f) gx = Vector3Subtract({0, 1, 0}, Vector3Scale(ap, ap.y));
        gx = Vector3Normalize(gx);
        const Vector3 gz = Vector3CrossProduct(gx, ap);
        auto H = [&](float x, float y, float z) { return Vector3Add(Vector3Add(Vector3Add(hd, Vector3Scale(gx, x)), Vector3Scale(ap, y)), Vector3Scale(gz, z)); };
        limb(Vector3Add(wr, Vector3Scale(ap, 0.03f)), hd, 0.050f, 0.048f, 1);
        for (int k = 0; k < 4; k++) {   // 指（先は青い）
            const float x = (k - 1.5f) * 0.022f;
            mb.Tube(H(x, 0.01f, 0), H(x, 0.065f, 0.015f), 0.012f, 8, glove, SM_PAINT);
            mb.Tube(H(x, 0.065f, 0.015f), H(x, 0.075f, 0.045f), 0.012f, 8, blue, SM_PAINT);
        }
        mb.Tube(H(-e * 0.045f, -0.02f, 0), H(-e * 0.070f, 0.035f, 0.02f), 0.013f, 8, blue, SM_PAINT);
        if (pose && stripe) {   // 船長の赤い帯（腕）
            const Vector3 u = Vector3Subtract(el, sh), n = Vector3Normalize(u);
            mb.Lathe(Vector3Add(sh, Vector3Scale(u, 0.62f)), n, {{-0.018f, 0.080f}, {-0.016f, 0.090f}, {0.016f, 0.088f}, {0.018f, 0.078f}}, 24, red, SM_PAINT);
        }
        if (!whole) continue;
        const Vector3 hp = {e * 0.105f, 0, 0.08f}, kn = pose ? pose->kn[si] : Vector3{e * 0.125f, 0.07f, 0.46f}, an = pose ? pose->an[si] : Vector3{e * 0.125f, 0, 0.83f};
        limb(hp, kn, 0.112f, 0.090f, 3);
        limb(kn, an, 0.090f, 0.070f, 3);
        if (pose && stripe) {   // 脚の赤い帯
            const Vector3 u = Vector3Subtract(kn, hp), n = Vector3Normalize(u);
            mb.Lathe(Vector3Add(hp, Vector3Scale(u, 0.86f)), n, {{-0.018f, 0.088f}, {-0.016f, 0.099f}, {0.016f, 0.097f}, {0.018f, 0.086f}}, 24, red, SM_PAINT);
        }
        mb.Box({e * 0.20f, 0.03f, 0.27f}, {0.022f, 0.07f, 0.09f}, fold, SM_PAINT);   // 腿の物入れ
        // 靴
        std::vector<Vector2> f;
        for (int k = 0; k < 20; k++) { const float a = 2 * PI * k / 20; f.push_back({an.x + cosf(a) * 0.058f, an.y + 0.055f + sinf(a) * 0.150f}); }
        const size_t at = mb.Count();
        const float fz = an.z - 0.83f;
        mb.Extrude(f, fz + 0.80f, fz + 0.885f, pose ? boot : suit, SM_PAINT);
        mb.Extrude(f, fz + 0.885f, fz + 0.905f, sole, SM_PAINT);
        (void)at;
    }
    // 左の肩の旗（赤と白の縞、青い四角）
    for (int j = 0; j < 7; j++) mb.Box({0.335f, 0.045f, -0.425f + 0.010f * j}, {0.010f, 0.040f, 0.005f}, j % 2 ? suit : red, SM_PAINT);
    mb.Box({0.337f, 0.062f, -0.412f}, {0.010f, 0.020f, 0.018f}, blue, SM_PAINT);
}

// 月面の宇宙飛行士の姿勢（写真の姿勢に合わせた目安）。原点が足の裏、-Z が上、+Y が顔の向き、+X が左手の側。red: 船長の赤い帯（14 号から）
enum { MW_STAND, MW_WALK, MW_SALUTE, MW_HOLD, MW_SALUTE_HOLD, MW_CAMERA, MW_POSES };
const float MW_HIP = 0.905f;
inline void MoonSuit(ShipMeshBuilder& mb, int p, bool red) {
    SuitPose s;
    for (int i = 0; i < 2; i++) {
        const float e = i ? 1.0f : -1.0f;
        s.el[i] = {e * 0.365f, 0.03f, -0.235f}; s.wr[i] = {e * 0.375f, 0.17f, -0.01f}; s.hd[i] = {e * 0.360f, 0.215f, 0.065f};
        s.kn[i] = {e * 0.135f, 0.07f, 0.46f}; s.an[i] = {e * 0.150f, 0, 0.83f};
    }
    if (p == MW_WALK) {
        s.kn[0] = {-0.125f, 0.20f, 0.44f}; s.an[0] = {-0.125f, 0.17f, 0.83f};
        s.kn[1] = {0.125f, 0.02f, 0.47f}; s.an[1] = {0.125f, -0.27f, 0.76f};
        for (int i = 0; i < 2; i++) { const float e = i ? 1.0f : -1.0f; s.el[i] = {e * 0.40f, 0.05f, -0.28f}; s.wr[i] = {e * 0.40f, 0.29f, -0.19f}; s.hd[i] = {e * 0.375f, 0.375f, -0.185f}; }
    }
    if (p == MW_SALUTE || p == MW_SALUTE_HOLD) { s.el[0] = {-0.475f, 0.12f, -0.545f}; s.wr[0] = {-0.285f, 0.235f, -0.755f}; s.hd[0] = {-0.205f, 0.245f, -0.815f}; }
    if (p == MW_HOLD || p == MW_SALUTE_HOLD) { s.el[1] = {0.445f, 0.13f, -0.365f}; s.wr[1] = {0.625f, 0.31f, -0.400f}; s.hd[1] = {0.690f, 0.365f, -0.410f}; }
    if (p == MW_CAMERA) {
        for (int i = 0; i < 2; i++) { const float e = i ? 1.0f : -1.0f; s.el[i] = {e * 0.375f, 0.10f, -0.255f}; s.wr[i] = {e * 0.185f, 0.285f, -0.245f}; s.hd[i] = {e * 0.110f, 0.335f, -0.270f}; }
        s.camera = true;
    }
    const size_t at = mb.Count();
    EvaSuit(mb, true, red, &s);
    mb.Shift(at, {0, 0, -MW_HIP});
}

// ---- アポロの月面に残した物。原点が地面、-Z が上、+Y が正面 ----
// 月面車（15〜17 号）。+Y が前。長さ 3.10 m、軸距 2.29 m、輪の間 1.83 m、車輪は直径 0.82 m・幅 0.23 m、座席の上まで 1.14 m（15 号の
// Press Kit の図）。荷物と装置の細かい形は目安。高利得アンテナの傘は地球へ向けるので別の形（PM_LRV_HGA）
const float LRV_MAST_X = 0.42f, LRV_MAST_Y = 1.02f, LRV_MAST_H = 1.95f;
inline void LunarRover(ShipMeshBuilder& mb) {
    const Color frame = {182, 184, 188, 255}, floorC = {150, 152, 156, 255}, tire = {92, 92, 96, 255}, tread = {150, 146, 138, 255}, fender = {186, 92, 44, 255};
    const Color foil = {188, 140, 62, 255}, white = {230, 230, 226, 255}, dark = {44, 45, 50, 255}, web = {206, 204, 192, 255}, metal = {158, 160, 166, 255}, glass = {24, 32, 50, 255};
    auto P = [](float x, float y, float h) { return Vector3{x, y, -h}; };
    auto box = [&](float x, float y, float h, float hx, float hy, float hh, Color c, ShipMat m) { mb.Box(P(x, y, h), {hx, hy, hh}, c, m); };
    auto rod = [&](Vector3 a, Vector3 b, float r, Color c) { mb.Tube(a, b, r, 8, c, SM_METAL); };
    // 車体: 前・中央・後ろの枠と、波形の床
    const float hd = 0.50f;
    struct Sec { float y0, y1, w; };
    for (const Sec& s : {Sec{0.72f, 1.46f, 0.46f}, Sec{-0.62f, 0.72f, 0.74f}, Sec{-1.44f, -0.62f, 0.46f}}) {
        for (int e = -1; e <= 1; e += 2) rod(P(e * s.w, s.y0, hd), P(e * s.w, s.y1, hd), 0.024f, frame);
        rod(P(-s.w, s.y0, hd), P(s.w, s.y0, hd), 0.024f, frame);
        rod(P(-s.w, s.y1, hd), P(s.w, s.y1, hd), 0.024f, frame);
        box(0, (s.y0 + s.y1) / 2, hd, s.w, (s.y1 - s.y0) / 2, 0.006f, floorC, SM_METAL);
        for (int k = 1; k < 12; k++) box(-s.w + 2 * s.w * k / 12, (s.y0 + s.y1) / 2, hd + 0.010f, 0.012f, (s.y1 - s.y0) / 2, 0.006f, frame, SM_METAL);
    }
    // 車輪
    for (int ex = -1; ex <= 1; ex += 2)
        for (int ey = -1; ey <= 1; ey += 2) {
            const Vector3 c = P(ex * 0.914f, ey * 1.143f, 0.409f);
            std::vector<Vector2> t;
            for (int k = 0; k <= 14; k++) { const float a = PI * k / 14; t.push_back({-cosf(a) * 0.115f, 0.285f + sinf(a) * 0.118f}); }
            OpenLathe(mb, c, {1, 0, 0}, t, 40, tire, SM_PAINT);
            mb.Lathe(c, {1, 0, 0}, {{-0.055f, 0.001f}, {-0.055f, 0.10f}, {-0.085f, 0.285f}, {0.085f, 0.285f}, {0.055f, 0.10f}, {0.055f, 0.001f}}, 32, metal, SM_METAL);
            for (int k = 0; k < 32; k++)   // 山形の板
                for (int e = -1; e <= 1; e += 2) {
                    const float a = 2 * PI * k / 32;
                    const Vector3 n = {0, cosf(a), sinf(a)}, g = {0, -sinf(a), cosf(a)}, d = Vector3Normalize({(float)e, g.y * 0.8f, g.z * 0.8f});
                    const Vector3 o = Vector3Add(Vector3Add(c, Vector3Scale(n, 0.400f)), Vector3Scale(d, 0.045f));
                    mb.OBox(o, Vector3Scale(n, 0.004f), Vector3Scale(d, 0.045f), Vector3Scale(Vector3CrossProduct(n, d), 0.010f), tread, SM_METAL);
                }
            // 駆動部と、車体へつながる 2 本の腕
            mb.Tube(P(ex * 0.86f, ey * 1.143f, 0.409f), P(ex * 0.68f, ey * 1.143f, 0.409f), 0.085f, 18, dark, SM_METAL);
            for (int e = -1; e <= 1; e += 2) {
                rod(P(ex * 0.70f, ey * 1.143f + 0.05f * e, 0.46f), P(ex * 0.46f, ey * 1.143f + 0.17f * e, hd + 0.02f), 0.016f, frame);
                rod(P(ex * 0.70f, ey * 1.143f + 0.05f * e, 0.34f), P(ex * 0.46f, ey * 1.143f + 0.17f * e, hd - 0.07f), 0.016f, frame);
            }
            // 泥よけ
            const int N = 12;
            for (int k = 0; k < N; k++) {
                const float a0 = (20 + 145.0f * k / N) * DEG2RAD, a1 = (20 + 145.0f * (k + 1) / N) * DEG2RAD, r = 0.455f;
                auto q = [&](float a, float x) { return Vector3{c.x + x, c.y + ey * cosf(PI - a) * -r, c.z - sinf(a) * r}; };
                const Vector3 out = {0, ey * -cosf(PI - (a0 + a1) / 2), -sinf((a0 + a1) / 2)};
                Face4(mb, q(a0, -0.14f), q(a0, 0.14f), q(a1, 0.14f), q(a1, -0.14f), out, fender, SM_PAINT);
            }
        }
    // 座席（管の枠に布の帯）と足置き
    for (int e = -1; e <= 1; e += 2) {
        const float x = e * 0.37f;
        box(x, -0.18f, 0.80f, 0.25f, 0.22f, 0.012f, web, SM_PAINT);
        for (int s = -1; s <= 1; s += 2) {
            rod(P(x + s * 0.25f, 0.04f, 0.80f), P(x + s * 0.25f, -0.42f, 0.80f), 0.014f, frame);
            rod(P(x + s * 0.25f, -0.42f, 0.80f), P(x + s * 0.25f, -0.56f, 1.14f), 0.014f, frame);
            rod(P(x + s * 0.25f, 0.02f, 0.80f), P(x + s * 0.25f, 0.02f, hd), 0.014f, frame);
            rod(P(x + s * 0.25f, -0.42f, 0.80f), P(x + s * 0.25f, -0.42f, hd), 0.014f, frame);
        }
        rod(P(x - 0.25f, -0.56f, 1.14f), P(x + 0.25f, -0.56f, 1.14f), 0.014f, frame);
        for (int k = 0; k < 4; k++) {
            const float f = 0.15f + 0.24f * k;
            mb.OBox(P(x, -0.42f - 0.14f * f, 0.80f + 0.34f * f), {0.25f, 0, 0}, {0, 0.004f, 0.0016f}, Vector3Scale(Vector3Normalize({0, -0.14f, -0.34f}), 0.026f), web, SM_PAINT);
        }
        mb.OBox(P(x, 0.62f, hd + 0.09f), {0.26f, 0, 0}, {0, 0.08f, -0.08f}, {0, 0.004f, 0.004f}, floorC, SM_METAL);
    }
    // 操縦盤と、T 字の操縦桿
    rod(P(0, 0.50f, hd), P(0, 0.34f, 0.92f), 0.026f, frame);
    mb.OBox(P(0, 0.36f, 1.00f), {0.16f, 0, 0}, {0, 0.07f, -0.05f}, {0, 0.07f, 0.12f}, dark, SM_PAINT);
    mb.OBox(P(0, 0.29f, 1.02f), {0.13f, 0, 0}, {0, 0.004f, -0.002f}, {0, 0.05f, 0.09f}, metal, SM_METAL);
    box(0, -0.12f, 0.86f, 0.05f, 0.18f, 0.03f, web, SM_PAINT);
    rod(P(0, 0.10f, 0.86f), P(0, 0.10f, 1.00f), 0.012f, metal);
    rod(P(-0.05f, 0.10f, 1.00f), P(0.05f, 0.10f, 1.00f), 0.014f, dark);
    // 前: 電池の覆い（鏡の放熱板）、通信装置、テレビカメラ、アンテナの柱
    for (int e = -1; e <= 1; e += 2) box(e * 0.21f, 0.98f, hd + 0.11f, 0.19f, 0.20f, 0.10f, white, SM_PAINT);
    box(0, 1.34f, hd + 0.13f, 0.30f, 0.13f, 0.13f, foil, SM_METAL);
    box(0, 1.34f, hd + 0.265f, 0.27f, 0.11f, 0.005f, glass, SM_GLASS);
    rod(P(-0.40f, 1.40f, hd), P(-0.40f, 1.40f, 1.02f), 0.018f, metal);
    box(-0.40f, 1.40f, 1.05f, 0.08f, 0.08f, 0.07f, foil, SM_METAL);
    box(-0.40f, 1.40f, 1.19f, 0.065f, 0.17f, 0.06f, foil, SM_METAL);
    mb.Tube(P(-0.40f, 1.57f, 1.19f), P(-0.40f, 1.68f, 1.19f), 0.045f, 18, dark, SM_PAINT);
    mb.Disc(P(-0.40f, 1.682f, 1.19f), {0, 1, 0}, 0.036f, 18, glass, SM_GLASS);
    rod(P(LRV_MAST_X, LRV_MAST_Y, hd), P(LRV_MAST_X, LRV_MAST_Y, LRV_MAST_H), 0.017f, metal);
    // 低利得アンテナ
    rod(P(0.20f, 0.42f, 0.95f), P(0.20f, 0.42f, 1.52f), 0.010f, metal);
    mb.Lathe(P(0.20f, 0.42f, 1.52f), {0, 0.5f, -0.866f}, {{0, 0.02f}, {0.02f, 0.05f}, {0.14f, 0.05f}, {0.15f, 0.001f}}, 18, white, SM_PAINT);
    // 後ろ: 道具の台と、試料の袋、熊手などの柄
    box(0, -1.05f, hd + 0.03f, 0.44f, 0.36f, 0.02f, floorC, SM_METAL);
    box(0, -1.22f, 0.90f, 0.42f, 0.025f, 0.34f, metal, SM_METAL);
    box(-0.20f, -1.05f, 0.72f, 0.16f, 0.13f, 0.17f, white, SM_PAINT);
    box(0.20f, -1.05f, 0.70f, 0.14f, 0.12f, 0.15f, web, SM_PAINT);
    box(0.02f, -1.33f, 0.88f, 0.34f, 0.08f, 0.20f, white, SM_PAINT);
    for (int k = 0; k < 4; k++) rod(P(-0.34f + 0.21f * k, -1.20f, 0.70f), P(-0.36f + 0.22f * k, -1.24f, 1.36f + 0.05f * (k % 2)), 0.009f, k % 2 ? metal : dark);
    for (int e = -1; e <= 1; e += 2) box(e * 0.37f, -0.18f, 0.66f, 0.20f, 0.17f, 0.09f, web, SM_PAINT);   // 座席の下の袋
}
// 月面車の高利得アンテナ: 金色の網の傘（直径 0.97 m）。-Z が向ける向き、原点が柱の先
inline void LrvAntenna(ShipMeshBuilder& mb) {
    const Color mesh = {204, 158, 96, 255}, metal = {162, 164, 170, 255}, white = {232, 232, 228, 255};
    mb.Dish({0, 0, -0.32f}, {0, 0, -1}, 0.485f, 0.20f, mesh, SM_METAL);
    for (int k = 0; k < 16; k++) {
        const float a = 2 * PI * k / 16;
        Vector3 q[4];
        for (int i = 0; i < 4; i++) { const float r = 0.02f + 0.465f * i / 3; q[i] = {cosf(a) * r, sinf(a) * r, -0.12f - 0.20f * (r / 0.485f) * (r / 0.485f) - 0.004f}; }
        for (int i = 0; i < 3; i++) mb.Tube(q[i], q[i + 1], 0.004f, 6, metal, SM_METAL);
    }
    mb.Tube({0, 0, 0}, {0, 0, -0.62f}, 0.014f, 12, metal, SM_METAL);
    mb.Lathe({0, 0, -0.50f}, {0, 0, -1}, {{0, 0.02f}, {0.02f, 0.045f}, {0.14f, 0.045f}, {0.15f, 0.02f}}, 18, white, SM_PAINT);
    mb.Box({0, 0, 0.02f}, {0.05f, 0.05f, 0.05f}, metal, SM_METAL);
}
// 観測装置の中央局: 地面の台、金色の膜の側面、持ち上げた日よけの板（16 号の写真 AS16-113-18347）。寸法は目安
const float ALSEP_ANT_H = 1.42f;
inline void AlsepStation(ShipMeshBuilder& mb) {
    const Color white = {230, 230, 226, 255}, gold = {198, 146, 54, 255}, dark = {58, 56, 54, 255}, metal = {164, 166, 172, 255};
    mb.Box({0, 0, -0.05f}, {0.33f, 0.31f, 0.05f}, white, SM_PAINT);
    for (int k = 0; k < 4; k++) {
        const float a = PI / 2 * k;
        const Vector3 n = {roundf(cosf(a)), roundf(sinf(a)), 0}, t = {-n.y, n.x, 0};
        auto q = [&](float s, float h) { const float d = n.x != 0 ? 0.31f : 0.29f, w = n.x != 0 ? 0.29f : 0.31f; return Vector3{n.x * d + t.x * s * w, n.y * d + t.y * s * w, -h}; };
        FoilPanel(mb, q(-1, 0.10f), q(1, 0.10f), q(1, 0.80f), q(-1, 0.80f), n, 8, 9, 0.014f, k % 2 ? gold : dark, SM_METAL, 11 + k);
    }
    mb.Box({0, 0, -0.82f}, {0.34f, 0.32f, 0.02f}, white, SM_PAINT);
    for (int k = 0; k < 8; k++) mb.Box({-0.26f + 0.075f * k, k % 2 ? 0.20f : -0.16f, -0.865f}, {0.018f, 0.018f, 0.03f}, white, SM_PAINT);
    mb.Tube({0, 0, -0.84f}, {0, 0, -1.36f}, 0.016f, 12, white, SM_PAINT);
    mb.Box({0, 0, -1.38f}, {0.045f, 0.045f, 0.04f}, white, SM_PAINT);
}
// 中央局のアンテナ（長さ 58 cm、直径 3.8 cm）。-Z を地球へ向ける
inline void AlsepAntenna(ShipMeshBuilder& mb) {
    const Color white = {234, 234, 230, 255}, metal = {164, 166, 172, 255};
    mb.Lathe({0, 0, 0}, {0, 0, -1}, {{-0.02f, 0.001f}, {-0.02f, 0.05f}, {0, 0.05f}, {0, 0.019f}, {0.56f, 0.019f}, {0.58f, 0.001f}}, 20, white, SM_PAINT);
    for (int k = 1; k < 8; k++) mb.Lathe({0, 0, -0.07f * k}, {0, 0, -1}, {{-0.004f, 0.019f}, {-0.004f, 0.022f}, {0.004f, 0.022f}, {0.004f, 0.019f}}, 16, metal, SM_METAL);
}
// 電源（原子力電池 SNAP-27）: 高さ 46 cm、直径 40 cm、8 枚の放熱板
inline void AlsepRtg(ShipMeshBuilder& mb) {
    const Color body = {126, 128, 134, 255}, fin = {96, 98, 104, 255}, white = {226, 226, 222, 255};
    mb.Box({0, 0, -0.04f}, {0.27f, 0.25f, 0.04f}, white, SM_PAINT);
    mb.Lathe({0, 0, -0.08f}, {0, 0, -1}, {{0, 0.10f}, {0.44f, 0.10f}, {0.46f, 0.06f}, {0.46f, 0.001f}}, 28, body, SM_METAL);
    for (int k = 0; k < 8; k++) {
        const float a = PI / 4 * k;
        const Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
        mb.OBox({n.x * 0.15f, n.y * 0.15f, -0.30f}, Vector3Scale(n, 0.05f), Vector3Scale(t, 0.004f), {0, 0, 0.19f}, fin, SM_METAL);
    }
}
// 地震計: 円筒と、そのまわりに広げた直径 1.5 m の銀色の断熱の膜（14〜16 号）
inline void AlsepSeismometer(ShipMeshBuilder& mb) {
    const Color foil = {176, 184, 196, 255}, white = {228, 228, 226, 255}, metal = {160, 162, 168, 255};
    const int N = 48;
    const float r[5] = {0.12f, 0.24f, 0.44f, 0.62f, 0.76f}, h[5] = {0.13f, 0.075f, 0.050f, 0.040f, 0.012f};
    for (int i = 0; i < 4; i++)
        for (int k = 0; k < N; k++) {
            auto q = [&](int a, int b) {
                b %= N;
                const float s = sinf(a * 12.9898f + b * 78.233f) * 43758.5453f, w = (s - floorf(s) - 0.5f) * (a == 0 ? 0 : 0.028f), g = 2 * PI * b / N;
                return Vector3{cosf(g) * (r[a] + w), sinf(g) * (r[a] + w), -(h[a] + fabsf(w))};
            };
            Face4(mb, q(i, k), q(i, k + 1), q(i + 1, k + 1), q(i + 1, k), {0, 0, -1}, foil, SM_METAL);
        }
    FoilPanel(mb, {-0.09f, -0.09f, -0.345f}, {0.09f, -0.09f, -0.345f}, {0.09f, 0.09f, -0.345f}, {-0.09f, 0.09f, -0.345f}, {0, 0, -1}, 4, 4, 0.006f, foil, SM_METAL, 4);
    mb.Lathe({0, 0, -0.06f}, {0, 0, -1}, {{0, 0.115f}, {0.28f, 0.115f}, {0.285f, 0.001f}}, 28, foil, SM_METAL);
    for (int k = 0; k < 3; k++) mb.Tube({-0.03f + 0.03f * k, 0, -0.34f}, {-0.03f + 0.03f * k, 0, -0.48f}, 0.006f, 8, k == 1 ? metal : white, SM_PAINT);
}
// レーザー反射鏡: -Z を地球へ向ける板に、直径 3.8 cm の鏡を nx × ny 個。11・14 号は 100 個、15 号は 300 個
inline void LaserReflector(ShipMeshBuilder& mb, bool big) {
    const Color tray = {190, 192, 198, 255}, back = {226, 226, 222, 255}, glass = {46, 58, 84, 255}, rim = {232, 232, 236, 255};
    const int nx = big ? 20 : 10, ny = big ? 15 : 10;
    const float p = 0.0445f, w = nx * p / 2 + 0.012f, h = ny * p / 2 + 0.012f;
    mb.Box({0, 0, 0}, {w, h, 0.03f}, tray, SM_METAL);
    mb.Box({0, 0, 0.04f}, {w * 0.9f, h * 0.9f, 0.012f}, back, SM_PAINT);
    for (int i = 0; i < nx; i++)
        for (int j = 0; j < ny; j++) {
            const Vector3 c = {(i - (nx - 1) * 0.5f) * p, (j - (ny - 1) * 0.5f) * p, -0.0315f};
            mb.Disc(c, {0, 0, -1}, 0.0205f, 12, rim, SM_METAL);
            mb.Disc({c.x, c.y, c.z - 0.0012f}, {0, 0, -1}, 0.0180f, 12, glass, SM_GLASS);
        }
}
inline void ReflectorStand(ShipMeshBuilder& mb, bool big) {
    const Color white = {224, 224, 220, 255}, metal = {160, 162, 168, 255};
    const float w = big ? 0.40f : 0.21f;
    mb.Box({0, 0, -0.03f}, {w, 0.24f, 0.012f}, white, SM_PAINT);
    for (int e = -1; e <= 1; e += 2)
        for (int s = -1; s <= 1; s += 2) mb.Tube({e * w * 0.85f, s * 0.20f, -0.03f}, {e * w * 0.6f, s * 0.05f, -0.30f}, 0.011f, 10, metal, SM_METAL);
}
// 11 号の地震計（太陽電池で動く。両側へ傾けて広げた 2 枚の板と、上のアンテナ）
inline void EaselSeismometer(ShipMeshBuilder& mb) {
    const Color white = {228, 228, 224, 255}, cell = {32, 40, 82, 255}, foil = {190, 176, 140, 255}, metal = {164, 166, 172, 255};
    mb.Box({0, 0, -0.05f}, {0.34f, 0.28f, 0.03f}, white, SM_PAINT);
    mb.Lathe({0, 0, -0.08f}, {0, 0, -1}, {{0, 0.14f}, {0.30f, 0.14f}, {0.32f, 0.10f}, {0.32f, 0.001f}}, 24, foil, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {
        const float a = 40 * DEG2RAD;
        const Vector3 u = {e * cosf(a), 0, sinf(a)}, n = {e * sinf(a), 0, -cosf(a)}, c = {e * 0.46f, 0, -0.34f};
        mb.OBox(c, Vector3Scale(u, 0.27f), {0, 0.54f, 0}, Vector3Scale(n, 0.010f), white, SM_PAINT);
        for (int i = 0; i < 3; i++)
            for (int j = 0; j < 6; j++)
                mb.OBox(Vector3Add(Vector3Add(c, Vector3Scale(n, 0.012f)), Vector3Add(Vector3Scale(u, (i - 1) * 0.175f), {0, (j - 2.5f) * 0.176f, 0})), Vector3Scale(u, 0.080f), {0, 0.080f, 0}, Vector3Scale(n, 0.003f), cell, SM_GLASS);
        for (int s = -1; s <= 1; s += 2) mb.Tube({e * 0.26f, s * 0.24f, -0.06f}, {e * 0.46f, s * 0.40f, -0.33f}, 0.010f, 8, metal, SM_METAL);
    }
    mb.Tube({0, 0, -0.40f}, {0, 0, -0.95f}, 0.012f, 10, metal, SM_METAL);
}
// 星条旗: 縦 0.91 m × 横 1.52 m の布を、柱と横の棒で張る。原点が柱の根元、+X へ広がる。12 号は横の棒の留め金が壊れて垂れた（droop）。
// しわの形は目安
inline void LunarFlag(ShipMeshBuilder& mb, bool droop) {
    const Color red = {178, 40, 52, 255}, white = {238, 238, 234, 255}, blue = {44, 52, 110, 255}, pole = {196, 176, 130, 255};
    const float L = droop ? 0.52f : 1.42f, H = 0.91f, top = 2.02f;
    const int N = 40;
    auto F = [&](float u, float v, float off) {   // u: 柱から先へ、v: 上から下へ
        const float amp = droop ? 0.055f : 0.012f + 0.030f * u * (0.4f + v);
        const float y = amp * sinf(u * (droop ? 34.0f : 21.0f) + v * 1.7f) + 0.35f * amp * sinf(u * 47.0f + 1.0f + v * 3.0f);
        const float sag = droop ? 0.42f * u * u + 0.10f * u : 0.018f * sinf(u * 21.0f) * v;
        return Vector3{0.016f + u * L, y + off, -(top - v * H - sag)};
    };
    for (int s = -1; s <= 1; s += 2)
        for (int j = 0; j < 13; j++)
            for (int i = 0; i < N; i++) {
                const float u0 = (float)i / N, u1 = (float)(i + 1) / N, v0 = j / 13.0f, v1 = (j + 1) / 13.0f, o = 0.002f * s;
                Face4(mb, F(u0, v0, o), F(u1, v0, o), F(u1, v1, o), F(u0, v1, o), {0, (float)s, 0}, i < 16 && j < 7 ? blue : j % 2 ? white : red, SM_PAINT);
            }
    for (int s = -1; s <= 1; s += 2)   // 50 個の星
        for (int r = 0; r < 9; r++)
            for (int k = 0; k < (r % 2 ? 5 : 6); k++) {
                const float u = 0.4f * ((r % 2 ? 2 : 1) + 2 * k) / 12, v = 7 / 13.0f * (r + 1) / 10, o = 0.005f * s, d = 0.011f, e = 0.022f;
                Face4(mb, F(u - d, v, o), F(u, v - e, o), F(u + d, v, o), F(u, v + e, o), {0, (float)s, 0}, white, SM_PAINT);
            }
    mb.Tube({0, 0, 0}, {0, 0, -(top + 0.03f)}, 0.0125f, 14, pole, SM_METAL);
    if (!droop) mb.Tube({0, 0, -(top + 0.012f)}, {L + 0.05f, 0, -(top + 0.012f)}, 0.010f, 12, pole, SM_METAL);
    else mb.Tube({0, 0, -(top + 0.012f)}, {0.30f, 0, -(top - 0.42f)}, 0.010f, 12, pole, SM_METAL);
}
// ---- 機械船の科学機器室から伸びる腕とアンテナ。-Z が伸びる向き、原点が根元 ----
const float SIM_BOOM_L = 7.62f, SIM_BOOM_MS = 7.32f, SIM_HF_L = 10.41f;   // 25 ft、24 ft、34 ft 2 in（Press Kit）
inline void SimBoom(ShipMeshBuilder& mb, float len, float r, Color c) {
    mb.Tube({0, 0, 0}, {0, 0, -len}, r, 12, c, SM_METAL);
}
// 17 号のレーダー探査の VHF アンテナ（八木アンテナ）。司令・機械船の座標。長さと本数は目安
inline void SimYagi(ShipMeshBuilder& mb) {
    const Color metal = {186, 188, 194, 255};
    const Vector3 n = {cosf(SIM_ANG), sinf(SIM_ANG), 0}, t = {-n.y, n.x, 0}, d = Vector3Normalize({n.x * 0.55f, n.y * 0.55f, 0.85f}), a = {n.x * 1.90f, n.y * 1.90f, 0.80f};
    mb.Tube(a, Vector3Add(a, Vector3Scale(d, 2.5f)), 0.018f, 12, metal, SM_METAL);
    for (int k = 0; k < 7; k++) {
        const Vector3 c = Vector3Add(a, Vector3Scale(d, 0.25f + 0.37f * k));
        const float w = 0.52f - 0.015f * k;
        mb.Tube(Vector3Subtract(c, Vector3Scale(t, w)), Vector3Add(c, Vector3Scale(t, w)), 0.008f, 8, metal, SM_METAL);
    }
}

// 月着陸船。原点が接地面（脚が縮む前）、-Z が天頂、-Y が前（はしごとハッチの側）、+X が右。高さは X 座標（in）から 70.84 を引いた値:
// 下降段の下面 131.14・上面 196・上昇段との境 200・噴射口 254・ドッキングの口 310.6。脚の先の円は半径 4.24 m。
// gear: 脚を開いた形（false は打ち上げから開くまでの、内側へたたんで下へ垂らした形）
inline void ApolloLM(ShipMeshBuilder& mb, bool ascent, bool descent, bool gear = true) {
    const Color gold = {198, 138, 52, 255}, amber = {150, 84, 34, 255}, black = {34, 34, 38, 255}, silver = {178, 180, 184, 255}, tan = {156, 150, 130, 255};
    const Color grey = {104, 106, 112, 255}, metal = {160, 162, 168, 255}, dark = {26, 26, 29, 255}, white = {236, 236, 232, 255}, glass = {20, 26, 40, 255}, bell = {96, 92, 90, 255};
    auto P = [](float f, float r, float h) { return Vector3{r, -f, -h}; };   // 前・右・高さ
    if (descent) {
        const float hb = 1.53f, ht = 3.18f, E = 2.06f, W = 0.69f;
        // 十字の梁の端 4 面と、間の斜めの 4 面
        for (int k = 0; k < 4; k++) {
            const float a = PI / 2 * k, c = cosf(a), s = sinf(a);
            auto L = [&](float r, float t, float h) { return P(c * r - s * t, s * r + c * t, h); };
            const Vector3 out = P(c, s, 0), diag = Vector3Normalize(P(c - s, s + c, 0));
            FoilPanel(mb, L(E, -W, hb), L(E, W, hb), L(E, W, ht), L(E, -W, ht), out, 8, 9, 0.014f, k == 2 ? amber : gold, SM_METAL, k);
            // 斜めの面: 上は黒い板、下は金色の膜
            const Vector3 a0 = L(E, W, hb), b0 = L(W, E, hb), a1 = L(E, W, ht), b1 = L(W, E, ht), am = VLerp(a0, a1, k % 2 ? 0.55f : 0.42f), bm = VLerp(b0, b1, k % 2 ? 0.55f : 0.42f);
            FoilPanel(mb, a0, b0, bm, am, diag, 11, 5, 0.014f, k % 2 ? amber : gold, SM_METAL, k + 10);
            FoilPanel(mb, am, bm, b1, a1, diag, 5, 3, 0.004f, black, SM_PAINT, k + 20);
            mb.Strut(am, bm, 0.012f, metal, SM_METAL);
            for (int e = 0; e < 2; e++) { mb.Strut(e ? b0 : a0, e ? b1 : a1, 0.014f, amber, SM_METAL); mb.Strut(L(E, -W, e ? ht : hb), L(E, W, e ? ht : hb), 0.014f, amber, SM_METAL); }
            mb.Strut(a1, b1, 0.014f, black, SM_PAINT);
            // 上面と下面（十字と三角）
            for (int e = 0; e < 2; e++) {
                const float h = e ? ht : hb;
                const Vector3 up = {0, 0, e ? -1.0f : 1.0f};
                mb.Face(P(0, 0, h), L(E, -W, h), L(E, W, h), up, e ? black : silver, e ? SM_PAINT : SM_METAL);
                mb.Face(P(0, 0, h), L(E, W, h), L(W, E, h), up, e ? grey : gold, e ? SM_PAINT : SM_METAL);
            }
            // 脚を支える骨組み。端（アダプターに付く所）は半径 2.87 m
            const Vector3 hip = L(2.87f, 0, 2.91f);
            for (int e = -1; e <= 1; e += 2) {
                mb.Tube(L(E, W * e, ht - 0.04f), hip, 0.055f, 12, amber, SM_METAL);
                mb.Tube(L(E, W * e, hb + 0.05f), hip, 0.045f, 12, black, SM_PAINT);
            }
            mb.Box(hip, {0.10f, 0.10f, 0.09f}, amber, SM_METAL);
            // 主脚と接地パッド（直径 37 in）。たたんだ形は、同じ長さのまま内側へ回して垂らす
            const Vector3 foot = gear ? L(4.24f, 0, 0.16f) : L(2.18f, 0, 0.08f), mid = VLerp(hip, foot, 0.60f);
            mb.Tube(hip, mid, 0.085f, 20, silver, SM_METAL);
            for (int j = 0; j < 4; j++) { const Vector3 q = VLerp(hip, foot, 0.10f + 0.13f * j); mb.Tube(q, VLerp(hip, foot, 0.13f + 0.13f * j), 0.091f, 20, j % 2 ? black : gold, SM_METAL); }
            mb.Tube(mid, foot, 0.068f, 18, metal, SM_METAL);
            const Vector3 up = gear ? Vector3{0, 0, -1} : Vector3Normalize(L(-0.72f, 0, 0.69f));
            const Vector3 sole = gear ? L(4.24f, 0, 0) : Vector3Subtract(foot, Vector3Scale(up, 0.16f));
            OpenLathe(mb, sole, up, {{0, 0.001f}, {0.005f, 0.20f}, {0.03f, 0.34f}, {0.09f, 0.44f}, {0.17f, 0.47f}, {0.17f, 0.455f}, {0.10f, 0.42f}, {0.05f, 0.32f}, {0.03f, 0.10f}, {0.16f, 0.09f}, {0.20f, 0.07f}}, 40, silver, SM_METAL);
            // 横の支え
            const Vector3 joint = VLerp(hip, foot, 0.63f);
            for (int e = -1; e <= 1; e += 2) {
                const Vector3 q = gear ? L(2.80f, 0.80f * e, 1.22f) : L(2.52f, 0.72f * e, 1.10f);
                mb.Tube(q, joint, 0.045f, 14, metal, SM_METAL);
                mb.Tube(L(E, W * e, hb + 0.05f), q, 0.034f, 12, black, SM_PAINT);
                mb.Tube(L(E, W * e, 2.25f), q, 0.028f, 12, amber, SM_METAL);
            }
            mb.Tube(L(E, -W, hb + 0.30f), L(E, W, hb + 0.30f), 0.022f, 10, black, SM_PAINT);
            if (gear && k != 0) {   // 接地を知らせる棒（パッドの下 53 in。前の脚には無い）
                const Vector3 r = L(4.50f, 0.30f, 0.06f);
                mb.Tube(L(4.36f, 0.16f, 0.10f), r, 0.012f, 8, metal, SM_METAL);
                mb.Tube(r, L(4.50f, 0.30f, -1.32f), 0.012f, 8, {196, 160, 96, 255}, SM_METAL);
                mb.Tube(L(4.50f, 0.30f, -1.32f), L(4.50f, 0.30f, -1.35f), 0.035f, 12, metal, SM_METAL);
            }
            if (k == 0) {   // はしごと、ハッチの前の足場（32 × 45 in）
                const Vector3 axis = Vector3Normalize(Vector3Subtract(foot, hip)), side = P(0, 1, 0), nn = Vector3Normalize(Vector3CrossProduct(side, axis));
                const Vector3 off = Vector3Scale(nn, Vector3DotProduct(nn, out) > 0 ? 0.17f : -0.17f);
                auto R = [&](float u, float t) { return Vector3Add(Vector3Add(VLerp(hip, foot, u), off), Vector3Scale(side, t)); };
                for (int e = -1; e <= 1; e += 2) {
                    mb.Tube(R(0.06f, 0.23f * e), R(0.72f, 0.23f * e), 0.016f, 10, metal, SM_METAL);
                    mb.Tube(L(2.12f, 0.40f * e, ht + 0.50f), L(3.10f, 0.40f * e, ht + 0.44f), 0.016f, 10, metal, SM_METAL);
                    mb.Tube(L(3.10f, 0.40f * e, ht + 0.44f), L(3.10f, 0.40f * e, ht), 0.016f, 10, metal, SM_METAL);
                    mb.Tube(L(2.12f, 0.40f * e, ht + 0.50f), L(2.12f, 0.40f * e, ht), 0.016f, 10, metal, SM_METAL);
                }
                for (int j = 0; j < 9; j++) mb.Tube(R(0.08f + 0.079f * j, -0.23f), R(0.08f + 0.079f * j, 0.23f), 0.014f, 10, metal, SM_METAL);
                mb.Box(L(2.60f, 0, ht - 0.01f), {0.405f, 0.54f, 0.018f}, amber, SM_METAL);
                for (int j = 0; j < 12; j++) mb.Box(L(2.12f + 0.087f * j, 0, ht + 0.018f), {0.38f, 0.016f, 0.012f}, gold, SM_METAL);
            }
        }
        // 下降エンジン（出口の直径 1.5 m）と、下面の熱よけ、着陸レーダー
        mb.Lathe(P(0, 0, hb + 0.02f), {0, 0, 1}, {{0, 0.98f}, {0.07f, 0.92f}, {0.10f, 0.60f}}, 44, silver, SM_METAL);
        const std::vector<Vector2> p = {{0.06f, 0.44f}, {0.30f, 0.55f}, {0.60f, 0.65f}, {0.85f, 0.715f}, {1.08f, 0.75f}};
        OpenLathe(mb, P(0, 0, hb), {0, 0, 1}, p, 48, bell, SM_METAL);
        std::vector<Vector2> q;
        for (int k = (int)p.size() - 1; k >= 0; k--) q.push_back({p[k].x, p[k].y - 0.012f});
        OpenLathe(mb, P(0, 0, hb), {0, 0, 1}, q, 48, dark, SM_PAINT);
        mb.Disc(P(0, 0, hb - 0.07f), {0, 0, 1}, 0.44f, 32, dark, SM_PAINT);
        mb.OBox(P(-1.55f, 0.95f, hb - 0.12f), {0.25f, 0, 0}, {0, 0.25f, 0}, {0, 0, 0.09f}, white, SM_PAINT);
        for (int e = -1; e <= 1; e += 2) mb.Tube(P(0.95f, 1.30f * e, hb - 0.02f), P(0.95f, 1.30f * e, hb + 0.08f), 0.10f, 18, silver, SM_METAL);
        // 前の右の面の国旗（赤と白の縞、青い四角）
        const Vector3 d = Vector3Normalize(P(1, 1, 0)), u = Vector3Normalize(P(-1, 1, 0)), c0 = Vector3Add(P(1.375f, 1.375f, 1.86f), Vector3Scale(d, 0.022f));
        for (int j = 0; j < 13; j++) {
            const Vector3 m = Vector3Add(c0, {0, 0, (j - 6) * 0.028f});
            Face4(mb, Vector3Add(m, Vector3Add(Vector3Scale(u, -0.34f), {0, 0, -0.014f})), Vector3Add(m, Vector3Add(Vector3Scale(u, 0.34f), {0, 0, -0.014f})),
                  Vector3Add(m, Vector3Add(Vector3Scale(u, 0.34f), {0, 0, 0.014f})), Vector3Add(m, Vector3Add(Vector3Scale(u, -0.34f), {0, 0, 0.014f})), d, j % 2 ? white : Color{178, 40, 48, 255}, SM_PAINT);
        }
        const Vector3 m = Vector3Add(Vector3Add(c0, Vector3Scale(d, 0.003f)), Vector3Add(Vector3Scale(u, 0.20f), {0, 0, -0.084f}));   // 外から見て左上
        Face4(mb, Vector3Add(m, Vector3Add(Vector3Scale(u, -0.14f), {0, 0, -0.098f})), Vector3Add(m, Vector3Add(Vector3Scale(u, 0.14f), {0, 0, -0.098f})),
              Vector3Add(m, Vector3Add(Vector3Scale(u, 0.14f), {0, 0, 0.098f})), Vector3Add(m, Vector3Add(Vector3Scale(u, -0.14f), {0, 0, 0.098f})), d, {40, 52, 104, 255}, SM_PAINT);
    }
    if (!ascent) return;
    // 上昇段の外板: 前後に並べた断面（右半分の点、下から上）をつなぐ
    typedef std::vector<Vector2> Half;   // (右, 高さ)
    auto loop = [&](const Half& s, float f) {
        std::vector<Vector3> v;
        for (const Vector2& p : s) v.push_back(P(f, p.x, p.y));
        for (int k = (int)s.size() - 1; k >= 0; k--) v.push_back(P(f, -s[k].x, s[k].y));
        return v;
    };
    auto outOf = [&](Vector3 a, Vector3 b, Vector3 c) {   // 中心（高さ 4.7 m の前後の軸）から外の向き
        const Vector3 m = Vector3Scale(Vector3Add(a, Vector3Add(b, c)), 1.0f / 3);
        return Vector3{m.x, 0, m.z + 4.7f};
    };
    auto loft = [&](const std::vector<Vector3>& A, const std::vector<Vector3>& B, const std::vector<Color>& C) {
        const int n = (int)A.size();
        for (int k = 0; k < n; k++) {
            const int j = (k + 1) % n;
            const Color c = C[k % C.size()];
            const ShipMat m = c.r < 60 ? SM_PAINT : SM_METAL;
            mb.Face(A[k], A[j], B[j], outOf(A[k], A[j], B[j]), c, m);
            mb.Face(A[k], B[j], B[k], outOf(A[k], B[j], B[k]), c, m);
            mb.Strut(A[k], B[k], 0.007f, metal, SM_METAL);
            mb.Strut(A[k], A[j], 0.007f, metal, SM_METAL);
        }
    };
    const Half crew = {{0.50f, 3.45f}, {1.05f, 3.95f}, {1.25f, 4.65f}, {1.08f, 5.38f}, {0.55f, 5.84f}};
    const Half midS = {{0.72f, 3.40f}, {1.22f, 3.85f}, {1.30f, 4.75f}, {1.22f, 5.45f}, {0.78f, 6.00f}};
    const Half aftS = {{0.62f, 3.62f}, {1.22f, 4.05f}, {1.30f, 4.65f}, {1.12f, 5.25f}, {0.58f, 5.55f}};
    const auto c0 = loop(crew, 1.32f), c1 = loop(crew, 0.70f), m0 = loop(midS, 0.70f), m1 = loop(midS, -0.72f), a0 = loop(aftS, -1.15f), a1 = loop(aftS, -1.76f);
    loft(c0, c1, {black, silver, black, tan, silver, tan, black, silver, black, grey});
    loft(c1, m0, {black, grey, black, grey, silver});
    loft(m0, m1, {black, grey, black, silver, tan, silver, black, grey, black, grey});
    loft(m1, a0, {grey, black, black, silver, tan, black, grey, black, silver, black});
    loft(a0, a1, {black, black, grey, black, silver, black, black, grey, black, black});
    const Vector3 ca = P(-1.80f, 0, 4.6f);
    for (int k = 0; k < 10; k++) mb.Face(a1[k], a1[(k + 1) % 10], ca, P(-1, 0, 0), k % 3 ? black : grey, SM_PAINT);
    const Vector3 cb = P(0.70f, 0, 4.6f);
    for (int k = 0; k < 10; k++) mb.Face(m0[k], m0[(k + 1) % 10], cb, P(1, 0, 0), grey, SM_METAL);
    // 前の面: 真ん中の板は上ほど前へ出る。左右は後ろへ折れ、そこに三角の窓
    for (int e = -1; e <= 1; e += 2) {
        const float s = (float)e;
        auto Q = [&](float f, float r, float h) { return P(f, r * s, h); };
        const Vector3 r0 = Q(1.32f, 0.50f, 3.45f), r1 = Q(1.32f, 1.05f, 3.95f), r2 = Q(1.32f, 1.25f, 4.65f), r3 = Q(1.32f, 1.08f, 5.38f), r4 = Q(1.32f, 0.55f, 5.84f);
        const Vector3 b = Q(1.64f, 0.45f, 3.45f), g = Q(1.90f, 0.42f, 4.62f), t = Q(2.14f, 0.36f, 5.70f);
        const Vector3 front = Q(1, 0.5f, 0);
        mb.Face(b, r0, r1, front, silver, SM_METAL);
        mb.Face(b, r1, g, front, e > 0 ? silver : black, e > 0 ? SM_METAL : SM_PAINT);
        mb.Face(r1, r2, g, front, black, SM_PAINT);
        mb.Face(g, r2, r3, front, black, SM_PAINT);
        mb.Face(g, r3, t, front, grey, SM_METAL);
        mb.Face(t, r3, r4, front, tan, SM_METAL);
        mb.Face(b, r0, P(1.32f, 0, 3.45f), P(0, 0, -1), black, SM_PAINT);
        mb.Face(b, P(1.32f, 0, 3.45f), P(1.64f, 0, 3.45f), P(0, 0, -1), black, SM_PAINT);
        mb.Face(t, r4, P(1.32f, 0, 5.84f), P(0, 0, 1), silver, SM_METAL);
        mb.Face(t, P(1.32f, 0, 5.84f), P(2.14f, 0, 5.70f), P(0, 0, 1), silver, SM_METAL);
        Vector3 n = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(r3, g), Vector3Subtract(t, g)));
        if (Vector3DotProduct(n, front) < 0) n = Vector3Negate(n);
        const Vector3 cw = Vector3Scale(Vector3Add(g, Vector3Add(r3, t)), 1.0f / 3);
        auto in = [&](Vector3 v, float k, float o) { return Vector3Add(VLerp(cw, v, k), Vector3Scale(n, o)); };
        mb.Face(in(g, 0.86f, 0.008f), in(r3, 0.86f, 0.008f), in(t, 0.86f, 0.008f), front, tan, SM_METAL);
        mb.Face(in(g, 0.70f, 0.014f), in(r3, 0.70f, 0.014f), in(t, 0.70f, 0.014f), front, glass, SM_GLASS);
        mb.Tube(Vector3Add(b, P(0.03f, 0, 0)), Vector3Add(g, P(0.03f, 0, 0)), 0.026f, 12, white, SM_PAINT);   // 前の 2 本の柱
        mb.Tube(Vector3Add(g, P(0.03f, 0, 0)), Vector3Add(t, P(0.03f, 0, 0)), 0.026f, 12, white, SM_PAINT);
        mb.Tube(Vector3Add(t, P(0.03f, 0, 0)), Q(1.30f, 0.40f, 5.98f), 0.022f, 12, white, SM_PAINT);
    }
    auto F = [&](float r, float h, float off) { const float u = h < 4.62f ? 1.64f + (h - 3.45f) / 1.17f * 0.26f : 1.90f + (h - 4.62f) / 1.08f * 0.24f; return P(u + off, r, h); };   // 真ん中の板の上の点
    auto strip = [&](float w, float h0, float h1, float off, Color c, ShipMat m) { Face4(mb, F(-w, h0, off), F(w, h0, off), F(w, h1, off), F(-w, h1, off), P(1, 0, 0), c, m); };
    Face4(mb, P(1.64f, -0.45f, 3.45f), P(1.64f, 0.45f, 3.45f), P(1.90f, 0.42f, 4.62f), P(1.90f, -0.42f, 4.62f), P(1, 0, 0), silver, SM_METAL);
    Face4(mb, P(1.90f, -0.42f, 4.62f), P(1.90f, 0.42f, 4.62f), P(2.14f, 0.36f, 5.70f), P(2.14f, -0.36f, 5.70f), P(1, 0, 0), silver, SM_METAL);
    strip(0.40f, 3.50f, 4.30f, 0.006f, amber, SM_METAL);   // 出入りのハッチ（32 in 角）
    strip(0.36f, 3.54f, 4.26f, 0.014f, tan, SM_METAL);
    mb.Tube(F(0.26f, 3.90f, 0.02f), F(0.26f, 3.90f, 0.05f), 0.05f, 16, metal, SM_METAL);
    strip(0.40f, 4.36f, 4.58f, 0.006f, white, SM_PAINT);
    mb.Lathe(F(0, 4.92f, 0), P(1, 0, -0.2f), {{0, 0.15f}, {0.05f, 0.15f}, {0.055f, 0.10f}}, 32, white, SM_PAINT);   // 追跡用の灯
    mb.Disc(F(0, 4.92f, 0.062f), Vector3Normalize(P(1, 0, -0.2f)), 0.09f, 28, glass, SM_GLASS);
    // 上の面とドッキングの口
    mb.Box(P(0, 0, 6.02f), {0.80f, 0.74f, 0.025f}, tan, SM_METAL);
    OpenLathe(mb, P(0, 0, 0), {0, 0, -1}, {{6.04f, 0.50f}, {6.06f, 0.47f}, {LM_PORT_H, 0.46f}, {LM_PORT_H, 0.41f}, {5.95f, 0.405f}, {5.69f, 0.405f}}, 52, metal, SM_METAL);
    OpenLathe(mb, P(0, 0, 0), {0, 0, -1}, {{6.055f, 0.40f}, {5.70f, 0.05f}}, 44, {120, 122, 128, 255}, SM_METAL);   // 探り棒を受ける漏斗
    mb.Disc(P(0, 0, 5.70f), {0, 0, -1}, 0.06f, 16, dark, SM_PAINT);
    mb.Box(P(1.02f, -0.62f, 5.86f), {0.14f, 0.08f, 0.012f}, dark, SM_PAINT);   // 船長の頭の上の窓
    mb.Box(P(1.02f, -0.62f, 5.875f), {0.11f, 0.055f, 0.006f}, glass, SM_GLASS);
    // 燃料と酸化剤のタンクの覆い: 左（燃料）の方が外へ出る
    for (int e = -1; e <= 1; e += 2) {
        const float s = (float)e, xo = e > 0 ? 1.98f : 2.30f, xm = e > 0 ? 1.45f : 1.75f;
        auto oct = [&](float x, float r, float dz) { std::vector<Vector3> v; for (int k = 0; k < 8; k++) { const float a = PI / 4 * k + PI / 8; v.push_back(P(cosf(a) * r, s * x, 4.0f + dz + sinf(a) * r * 0.94f)); } return v; };
        const auto A = oct(0.95f, 0.80f, 0.05f), B = oct(xm, 0.76f, 0), C = oct(xo, 0.44f, 0.02f);
        const Vector3 end = P(0, s * (xo + 0.02f), 4.02f);
        for (int k = 0; k < 8; k++) {
            const int j = (k + 1) % 8;
            const float a = PI / 4 * k + PI / 4;
            const Vector3 o = P(cosf(a), 0, sinf(a)), o2 = P(cosf(a), 0.8f * s, sinf(a));
            const Color c = (k * 3 + (e > 0)) % 4 == 0 ? silver : k % 3 == 1 ? grey : black;
            const ShipMat m = c.r < 60 ? SM_PAINT : SM_METAL;
            Face4(mb, A[k], A[j], B[j], B[k], o, c, m);
            Face4(mb, B[k], B[j], C[j], C[k], o2, k % 4 == 1 ? silver : k % 2 ? black : grey, k % 4 == 1 || k % 2 == 0 ? SM_METAL : SM_PAINT);
            mb.Face(C[k], C[j], end, P(0, s, 0), k % 2 ? black : grey, SM_PAINT);
            mb.Strut(B[k], B[j], 0.007f, metal, SM_METAL);
            mb.Strut(B[k], C[k], 0.007f, metal, SM_METAL);
            mb.Strut(C[k], C[j], 0.007f, metal, SM_METAL);
        }
    }
    // 姿勢制御の噴射口 4 組（前後・左右の間の 4 隅）
    for (int k = 0; k < 4; k++) {
        const float f = k < 2 ? 1.0f : -1.0f, s = k % 2 ? 1.0f : -1.0f;
        const Vector3 c = P(1.62f * f, 1.70f * s, 4.65f);
        mb.Box(c, {0.11f, 0.11f, 0.13f}, silver, SM_METAL);
        for (int j = 0; j < 3; j++) mb.Tube(c, P((f > 0 ? 1.05f : 1.10f) * f + (j == 2 ? 0.25f * f : 0), 1.15f * s, j == 0 ? 4.15f : j == 1 ? 5.15f : 4.65f), 0.026f, 10, j ? metal : amber, SM_METAL);
        const Vector3 D[4] = {{0, 0, 1}, {0, 0, -1}, P(f, 0, 0), P(0, s, 0)};
        for (const Vector3& d : D) {
            const Vector3 q = Vector3Add(c, Vector3Scale(d, 0.12f));
            OpenLathe(mb, q, d, {{0, 0.030f}, {0.06f, 0.042f}, {0.18f, 0.070f}, {0.24f, 0.075f}}, 18, bell, SM_METAL);
            OpenLathe(mb, q, d, {{0.24f, 0.070f}, {0.06f, 0.036f}, {0.01f, 0.012f}}, 18, dark, SM_PAINT);
        }
    }
    // アンテナ: 前の上のランデブー・レーダー、右の S バンドの皿（直径 26 in）、VHF 2 本、船外活動用
    mb.Box(P(1.92f, 0, 5.90f), {0.13f, 0.12f, 0.16f}, silver, SM_METAL);
    for (int e = -1; e <= 1; e += 2) mb.Tube(P(1.92f, 0.12f * e, 6.04f), P(1.98f, 0.17f * e, 6.40f), 0.022f, 10, metal, SM_METAL);
    mb.Box(P(1.95f, 0, 6.42f), {0.17f, 0.10f, 0.09f}, black, SM_PAINT);
    mb.Dish(P(2.16f, 0, 6.48f), Vector3Normalize(P(1, 0, 0.15f)), 0.305f, 0.10f, white, SM_PAINT);
    for (int k = 0; k < 4; k++) { const float a = PI / 4 + PI / 2 * k; mb.Tube(P(2.13f, cosf(a) * 0.22f, 6.47f + sinf(a) * 0.22f), P(2.34f, 0, 6.52f), 0.007f, 6, dark, SM_PAINT); }
    mb.Tube(P(2.32f, 0, 6.515f), P(2.36f, 0, 6.52f), 0.045f, 16, dark, SM_PAINT);
    for (int j = 0; j < 3; j++) mb.Tube(P(0.55f + 0.35f * j, 1.05f, 5.55f), P(0.95f, 1.32f, 6.25f), 0.020f, 10, metal, SM_METAL);
    mb.Box(P(0.95f, 1.32f, 6.33f), {0.08f, 0.08f, 0.09f}, metal, SM_METAL);
    {
        const Vector3 d = Vector3Normalize(P(0.35f, 0.55f, 0.75f)), c = Vector3Add(P(0.95f, 1.32f, 6.40f), Vector3Scale(d, 0.24f));
        mb.Tube(P(0.95f, 1.32f, 6.36f), c, 0.025f, 10, metal, SM_METAL);
        mb.Dish(c, d, 0.33f, 0.10f, white, SM_PAINT);
        mb.Tube(Vector3Subtract(c, Vector3Scale(d, 0.08f)), Vector3Add(c, Vector3Scale(d, 0.20f)), 0.012f, 8, metal, SM_METAL);
        mb.Disc(Vector3Add(c, Vector3Scale(d, 0.205f)), d, 0.055f, 16, dark, SM_PAINT);
    }
    for (int e = -1; e <= 1; e += 2) {
        const Vector3 a = P(e > 0 ? -0.95f : 1.05f, 0.80f * e, 5.80f), b = P(e > 0 ? -1.10f : 1.12f, 1.02f * e, 6.28f);
        mb.Tube(a, b, 0.014f, 8, metal, SM_METAL);
        for (int k = 0; k < 4; k++) { const float t = PI / 4 + PI / 2 * k; mb.Tube(b, Vector3Add(b, P(cosf(t) * 0.20f, sinf(t) * 0.20f, 0.02f)), 0.007f, 6, metal, SM_METAL); }
    }
    mb.Tube(P(-0.62f, 0.55f, 6.02f), P(-0.62f, 0.55f, 6.62f), 0.007f, 8, metal, SM_METAL);
    mb.Lathe(P(-0.62f, 0.55f, 6.38f), {0, 0, -1}, {{0, 0.07f}, {0.10f, 0.02f}}, 14, dark, SM_PAINT);
    mb.Tube(P(-0.66f, -0.55f, 5.95f), P(-0.66f, -0.55f, 6.20f), 0.012f, 8, white, SM_PAINT);   // ドッキングの目印
    mb.Box(P(-0.66f, -0.55f, 6.20f), {0.12f, 0.012f, 0.012f}, white, SM_PAINT);
    // 上昇エンジンと下の面（離陸した後に見える）
    mb.Disc(P(0, 0, 3.41f), {0, 0, 1}, 0.72f, 36, amber, SM_METAL);
    OpenLathe(mb, P(0, 0, 3.42f), {0, 0, 1}, {{0, 0.24f}, {0.14f, 0.32f}, {0.32f, 0.39f}}, 36, bell, SM_METAL);
    OpenLathe(mb, P(0, 0, 3.42f), {0, 0, 1}, {{0.32f, 0.38f}, {0.14f, 0.31f}, {0.02f, 0.10f}}, 36, dark, SM_PAINT);
    for (int k = 0; k < 4; k++) mb.Tube(P(k < 2 ? 1.10f : -1.10f, k % 2 ? 0.62f : -0.62f, 3.62f), P(k < 2 ? 1.18f : -1.18f, k % 2 ? 0.66f : -0.66f, 3.18f), 0.045f, 12, metal, SM_METAL);
}

// 大文字の字形（幅 0.7・高さ 1 の線）と、縦に並べた字（1 字ずつ正立で、上から下へ）。size: 字の高さ、pitch: 字の間隔
inline std::vector<std::vector<Vector2>> GlyphLines(char c) {
    const float w = 0.7f, r = 0.16f;
    switch (c) {
    case 'U': return {{{0, 1}, {0, r}, {r, 0}, {w - r, 0}, {w, r}, {w, 1}}};
    case 'S': return {{{w, 0.86f}, {w - r, 1}, {r, 1}, {0, 0.86f}, {0, 0.64f}, {r, 0.52f}, {w - r, 0.48f}, {w, 0.36f}, {w, 0.14f}, {w - r, 0}, {r, 0}, {0, 0.14f}}};
    case 'A': return {{{0, 0}, {w / 2, 1}, {w, 0}}, {{0.13f, 0.34f}, {w - 0.13f, 0.34f}}};
    case 'N': return {{{0, 0}, {0, 1}, {w, 0}, {w, 1}}};
    case 'I': return {{{w / 2, 0}, {w / 2, 1}}};
    case 'T': return {{{0, 1}, {w, 1}}, {{w / 2, 1}, {w / 2, 0}}};
    case 'E': return {{{w, 1}, {0, 1}, {0, 0}, {w, 0}}, {{0, 0.52f}, {w * 0.85f, 0.52f}}};
    case 'D': return {{{0, 0}, {0, 1}, {w - 0.22f, 1}, {w, 0.78f}, {w, 0.22f}, {w - 0.22f, 0}, {0, 0}}};
    case 'J': return {{{w, 1}, {w, r}, {w - r, 0}, {r, 0}, {0, r}, {0, 0.3f}}};
    case 'P': return {{{0, 0}, {0, 1}, {w - r, 1}, {w, 0.86f}, {w, 0.6f}, {w - r, 0.46f}, {0, 0.46f}}};
    case 'O': return {{{r, 0}, {0, r}, {0, 1 - r}, {r, 1}, {w - r, 1}, {w, 1 - r}, {w, r}, {w - r, 0}, {r, 0}}};
    case 'X': return {{{0, 0}, {w, 1}}, {{0, 1}, {w, 0}}};
    case 'H': return {{{0, 0}, {0, 1}}, {{w, 0}, {w, 1}}, {{0, 0.52f}, {w, 0.52f}}};
    case 'F': return {{{0, 0}, {0, 1}, {w, 1}}, {{0, 0.52f}, {w * 0.85f, 0.52f}}};
    case '-': return {{{0.1f, 0.5f}, {w - 0.1f, 0.5f}}};
    case '1': return {{{0.12f, 0.8f}, {w / 2, 1}, {w / 2, 0}}};
    case '2': return {{{0, 0.8f}, {r, 1}, {w - r, 1}, {w, 0.86f}, {w, 0.62f}, {0, 0}, {w, 0}}};
    case '6': return {{{w, 0.9f}, {w - r, 1}, {r, 1}, {0, 1 - r}, {0, r}, {r, 0}, {w - r, 0}, {w, r}, {w, 0.42f}, {w - r, 0.56f}, {0, 0.5f}}};
    case '7': return {{{0, 1}, {w, 1}, {0.25f, 0}}};
    case '3': return {{{0, 0.86f}, {r, 1}, {w - r, 1}, {w, 0.86f}, {w, 0.64f}, {w - r, 0.52f}, {0.25f, 0.52f}}, {{w - r, 0.52f}, {w, 0.38f}, {w, 0.14f}, {w - r, 0}, {r, 0}, {0, 0.14f}}};
    case '4': return {{{w * 0.75f, 0}, {w * 0.75f, 1}, {0, 0.3f}, {w, 0.3f}}};
    case '5': return {{{w, 1}, {0.05f, 1}, {0, 0.55f}, {w - r, 0.6f}, {w, 0.44f}, {w, 0.16f}, {w - r, 0}, {r, 0}, {0, 0.14f}}};
    case 'B': return {{{0, 0}, {0, 1}, {w - r, 1}, {w, 0.86f}, {w, 0.66f}, {w - r, 0.52f}, {0, 0.52f}}, {{w - r, 0.52f}, {w, 0.38f}, {w, 0.14f}, {w - r, 0}, {0, 0}}};
    case 'C': return {{{w, 0.86f}, {w - r, 1}, {r, 1}, {0, 1 - r}, {0, r}, {r, 0}, {w - r, 0}, {w, 0.14f}}};
    case 'L': return {{{0, 1}, {0, 0}, {w, 0}}};
    case 'M': return {{{0, 0}, {0, 1}, {w / 2, 0.35f}, {w, 1}, {w, 0}}};
    case 'R': return {{{0, 0}, {0, 1}, {w - r, 1}, {w, 0.86f}, {w, 0.6f}, {w - r, 0.46f}, {0, 0.46f}}, {{w * 0.45f, 0.46f}, {w, 0}}};
    case 'V': return {{{0, 1}, {w / 2, 0}, {w, 1}}};
    }
    return {};
}
inline void WrapLine(ShipMeshBuilder& mb, float cx, float cy, float r, float a0, float z0, const std::vector<Vector2>& p, float hw, Color c, bool side, float k);
inline void WrapFlag(ShipMeshBuilder& mb, float cx, float cy, float r, float a0, float z0, float w);
inline void StackText(ShipMeshBuilder& mb, float cx, float cy, float r, float a0, float zTop, float size, float pitch, const char* s, Color c, float hw = 0.085f, bool row = false) {
    const int n = (int)strlen(s);
    for (int i = 0; i < n; i++)
        for (auto l : GlyphLines(s[i])) {
            for (Vector2& q : l) q = {q.x - 0.35f + (row ? (i - (n - 1) * 0.5f) * pitch / size : 0), q.y - 1};
            WrapLine(mb, cx, cy, r, a0, zTop + (row ? 0 : pitch * i), l, hw, c, false, size);
        }
}

// サターン V。高さはボーイングの図面「Saturn V Apollo Flight Configuration」（1967 年）の各部の番号（vehicle station、インチ）から、
// F-1 エンジンの噴射口の下端（-115.36）を 0 として m に直した値。全高 110.65 m。直径は第1段・第2段 10.06 m、第3段 6.60 m。
// エンジンの付く円の半径は第1段 4.62 m・第2段 2.67 m。塗り分けはアポロ 11 号の写真から。細かい部品と字の位置・枚数は目安
inline float SatH(float station) { return (station + 115.36f) * 0.0254f; }
const float SAT_SEP1 = 42.66f, SAT_SEP2 = 47.63f, SAT_S2_TOP = 66.91f, SAT_S4B = 72.69f;   // 第1段の切り離しの面、段間リングの上の端、第2段の上の端、第3段の底
const float SATURN_RING_LEN = SAT_SEP2 - SAT_SEP1, SATURN_CONE_LEN = SAT_S4B - SAT_S2_TOP;
const float SAT_IU_TOP = 13.01f;    // 計器リングの上の端（第3段の底から）
const float SLA_FIXED = 2.07f, SLA_LEN = 8.51f;   // 宇宙船アダプターの、残る下の部分と全体の長さ
const float SAT_SLA_TOP = SAT_IU_TOP + SLA_LEN;
const float SIVB_LM_BASE = SAT_SLA_TOP - 3.20f - LM_PORT_H;   // 第3段の中の月着陸船の接地面の、第3段の底からの高さ m（上の口はアダプターの上の端の 3.2 m 下）
const float SAT_F1_R = 4.62f, SAT_J2_R = 2.67f, SAT_F1_EXIT = 1.82f, SAT_J2_EXIT = 0.99f;
const float SAT_J2_II = 0.41f, SAT_J2_IVB = 5.50f;   // J-2 の噴射口の z（第2段は段間リングの底から、第3段は底から）
const Color SAT_WHITE = {236, 236, 232, 255}, SAT_BLACK = {30, 30, 32, 255}, SAT_RED = {196, 40, 38, 255};

// J-2 エンジン。z: 噴射口の下端（首振りの中心まで 2.95 m）
inline void SaturnJ2(ShipMeshBuilder& mb, float x, float y, float z) {
    const Color bell = {126, 122, 116, 255}, rib = {158, 154, 146, 255}, metal = {146, 148, 154, 255}, dark = {60, 60, 64, 255};
    const std::vector<Vector2> p = {{0, 0.20f}, {0.12f, 0.24f}, {0.40f, 0.46f}, {0.80f, 0.68f}, {1.30f, 0.86f}, {1.95f, SAT_J2_EXIT}};
    OpenLathe(mb, {x, y, z - 1.95f}, {0, 0, 1}, p, 32, bell, SM_METAL);
    for (int j = 0; j < 5; j++) {
        const float d = 0.62f + 0.3f * j;
        float r = 0;
        for (size_t i = 0; i + 1 < p.size(); i++) if (d >= p[i].x && d <= p[i + 1].x) r = p[i].y + (p[i + 1].y - p[i].y) * (d - p[i].x) / (p[i + 1].x - p[i].x);
        mb.Revolve(x, y, {{z - 1.95f + d - 0.03f, r}, {z - 1.95f + d, r + 0.035f}, {z - 1.95f + d + 0.03f, r + 0.015f}}, 32, rib, SM_METAL);
    }
    mb.Tube({x, y, z - 2.55f}, {x, y, z - 1.93f}, 0.27f, 20, metal, SM_METAL);
    mb.Revolve(x, y, {{z - 2.95f, 0.10f}, {z - 2.75f, 0.34f}, {z - 2.55f, 0.36f}}, 20, metal, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {   // 燃料と酸化剤のポンプ、配管
        mb.Tube({x + 0.52f * e, y, z - 2.65f}, {x + 0.52f * e, y, z - 1.75f}, 0.19f, 16, e > 0 ? metal : Color{176, 172, 160, 255}, SM_METAL);
        mb.Tube({x + 0.52f * e, y, z - 2.60f}, {x + 0.12f * e, y, z - 2.80f}, 0.09f, 12, metal, SM_METAL);
        mb.Tube({x + 0.50f * e, y + 0.1f, z - 1.8f}, {x + 0.42f * e, y + 0.45f, z - 1.35f}, 0.07f, 10, dark, SM_PAINT);
        mb.Tube({x, y + 0.45f * e, z - 2.9f}, {x + 0.1f, y + 0.55f * e, z - 1.5f}, 0.045f, 8, metal, SM_METAL);
    }
}
// F-1 エンジン（断熱の覆いを付けた形）。噴射口の下端が z
inline void SaturnF1(ShipMeshBuilder& mb, float x, float y, float z) {
    const Color cover = {140, 138, 132, 255}, seam = {104, 102, 98, 255}, metal = {120, 122, 128, 255};
    const std::vector<Vector2> p = {{0, 0.46f}, {0.2f, 0.52f}, {0.7f, 0.86f}, {1.4f, 1.20f}, {2.3f, 1.50f}, {3.3f, 1.72f}, {4.1f, SAT_F1_EXIT}};
    OpenLathe(mb, {x, y, z - 4.1f}, {0, 0, 1}, p, 40, cover, SM_PAINT);
    auto rb = [&](float d) { for (size_t i = 0; i + 1 < p.size(); i++) if (d <= p[i + 1].x) return p[i].y + (p[i + 1].y - p[i].y) * (d - p[i].x) / (p[i + 1].x - p[i].x); return SAT_F1_EXIT; };
    for (float d : {0.9f, 1.35f, 1.8f, 3.2f, 3.65f, 4.06f}) mb.Revolve(x, y, {{z - 4.1f + d - 0.04f, rb(d - 0.04f) + 0.004f}, {z - 4.1f + d, rb(d) + 0.035f}, {z - 4.1f + d + 0.04f, rb(d) + 0.01f}}, 40, seam, SM_PAINT);
    // 排気を噴射口へ入れる太い輪の管
    std::vector<std::vector<Vector3>> T;
    for (int i = 0; i <= 8; i++) {
        std::vector<Vector3> row;
        for (int k = 0; k < 36; k++) { const float a = 2 * PI * k / 36, q = 1.72f + 0.24f * cosf(2 * PI * i / 8); row.push_back({x + cosf(a) * q, y + sinf(a) * q, z - 1.65f - 0.24f * sinf(2 * PI * i / 8)}); }
        T.push_back(row);
    }
    mb.Grid(T, true, std::vector<std::vector<Color>>(9, std::vector<Color>(36, cover)), SM_PAINT);
    mb.Revolve(x, y, {{z - 5.45f, 0.18f}, {z - 5.1f, 0.62f}, {z - 4.3f, 0.62f}, {z - 4.05f, 0.47f}}, 28, metal, SM_METAL);
    for (int e = -1; e <= 1; e += 2) mb.Tube({x + 0.90f * e, y + 0.3f, z - 5.3f}, {x + 1.06f * e, y + 0.3f, z - 3.55f}, 0.26f, 16, cover, SM_PAINT);
}
// サターン V の段（z0 が底、-Z に積む）。1: 第1段 S-IC（z0 は噴射口の下端。切り離しの面まで）、2: 第2段 S-II（段間リングの上の端から）、
// 3: 第3段 S-IVB と計器リング、宇宙船アダプター（月着陸船が入る円錐。上の 6.4 m は 4 枚の板で、司令船が離れる時に捨てる。
// panels: false は板を除いた下の部分だけ）。返り値は上の端
inline float SaturnStage(ShipMeshBuilder& mb, float z0, int stage, bool panels = true) {
    const Color white = SAT_WHITE, black = SAT_BLACK, rib = {214, 214, 210, 255}, line = {188, 188, 184, 255}, metal = {146, 148, 154, 255}, dark = {50, 50, 54, 255}, tank = {168, 170, 174, 255};
    const float R = 5.03f;
    if (stage == 1) {
        auto Z = [&](float h) { return z0 - h; };
        const float base = SatH(112), thr = SatH(345.7f), it0 = SatH(628.8f), it1 = SatH(885.2f), fs = SatH(1420.3f), top = SatH(1541);
        for (int i = 0; i < 5; i++) { const float a = PI / 4 + PI / 2 * i; SaturnF1(mb, i == 4 ? 0 : cosf(a) * SAT_F1_R, i == 4 ? 0 : sinf(a) * SAT_F1_R, z0); }
        mb.Disc({0, 0, Z(base) + 0.03f}, {0, 0, 1}, R, 64, {150, 146, 136, 255}, SM_PAINT);
        mb.Tube({0, 0, Z(base)}, {0, 0, Z(fs)}, R, 72, white, SM_PAINT);
        OpenLathe(mb, {0, 0, Z(fs)}, {0, 0, -1}, {{0, R}, {SAT_SEP1 - fs, R}}, 72, white, SM_PAINT);
        mb.Revolve(0, 0, {{Z(SatH(1404)), R - 0.1f}, {Z(40.0f), 4.5f}, {Z(41.2f), 3.2f}, {Z(41.9f), 1.6f}, {Z(42.1f), 0}}, 48, tank, SM_METAL);   // 酸素のタンクの丸い上の面
        // 45° ずつの白黒: 燃料のタンクから下と、前のスカート。黒は安定翼の線（45° + 90°k）の片側
        for (int k = 0; k < 4; k++) {
            const float ab = PI / 4 + PI / 2 * k - PI / 8, aw = ab + PI / 4;
            CurvedPatch(mb, ab, PI / 8, Z(base), R + 0.015f, Z(it0), R + 0.015f, black, SM_PAINT);
            CurvedPatch(mb, ab, PI / 8, Z(fs), R + 0.015f, Z(SAT_SEP1), R + 0.015f, black, SM_PAINT);
            WrapFlag(mb, 0, 0, R + 0.02f, aw, Z(33.2f), 3.4f);
            if (k % 2 == 0) StackText(mb, 0, 0, R + 0.02f, aw, Z(18.0f), 1.6f, 2.05f, "USA", SAT_RED);
        }
        for (int k = 0; k < 144; k++) {   // 縦のひだ（タンクの間、前のスカート）
            const float a = 2 * PI * k / 144;
            CurvedPatch(mb, a, 0.007f, Z(it0), R + 0.035f, Z(it1), R + 0.035f, rib, SM_PAINT, 1);
            const bool blk = (int)floorf((a + PI / 4 + 2 * PI) / (PI / 4)) % 2 == 1;   // 黒い所のひだは黒
            CurvedPatch(mb, a, 0.007f, Z(fs), R + 0.04f, Z(top), R + 0.04f, blk ? Color{46, 46, 48, 255} : rib, SM_PAINT, 1);
        }
        for (float h : {thr, it0, it1, 28.7f, 32.0f, 35.3f, fs, top}) mb.Revolve(0, 0, {{Z(h - 0.05f), R + 0.022f}, {Z(h - 0.05f), R + 0.05f}, {Z(h + 0.05f), R + 0.05f}, {Z(h + 0.05f), R + 0.022f}}, 72, line, SM_PAINT);
        for (int e = 0; e < 2; e++) {   // 配管と電線の覆い
            const float a = PI * e + 0.02f;
            CurvedPatch(mb, a, 0.05f, Z(SatH(362)), R + 0.16f, Z(40.6f), R + 0.16f, white, SM_PAINT);
            for (int s = -1; s <= 1; s += 2) mb.OBox({cosf(a + 0.05f * s) * (R + 0.07f), sinf(a + 0.05f * s) * (R + 0.07f), Z(26.4f)}, {0.05f, 0, 0}, {0, 0.05f, 0}, {0, 0, 14.2f}, line, SM_PAINT);
        }
        for (int i = 0; i < 4; i++) {   // エンジンの覆い（半分に割った円錐）と安定翼
            const float a = PI / 4 + PI / 2 * i, hb = SatH(48.5f), ht = SatH(362);
            const Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
            const int M = 28, N = 10;
            for (int half = 0; half < 2; half++) {
                std::vector<std::vector<Vector3>> P;
                for (int j = 0; j <= N; j++) {
                    const float u = (float)j / N, q = 2.55f * (1 - u) + 0.05f;   // 円錐の半径。中心の線は機体の面に沿う
                    std::vector<Vector3> row;
                    for (int k = 0; k <= M / 2; k++) {
                        const float b = -PI / 2 + PI * (k + half * M / 2) / M;
                        const float x = 4.30f + cosf(b) * q * 0.98f, y = sinf(b) * q;
                        row.push_back({n.x * x + t.x * y, n.y * x + t.y * y, Z(hb + (ht - hb) * u)});
                    }
                    P.push_back(row);
                }
                mb.Grid(P, false, std::vector<std::vector<Color>>(N + 1, std::vector<Color>(M / 2 + 1, half ? white : black)), SM_PAINT);
                for (int k = 0; k <= M / 2; k += 2) mb.Strut(P[0][k], P[N - 1][k], 0.03f, half ? rib : Color{52, 52, 54, 255}, SM_PAINT);
            }
            const float rr = 6.3f, rt = 9.6f, th = 0.20f;   // 翼: 付け根 r・先 r。前の縁は斜め、後ろの縁は水平
            const Vector2 F[4] = {{rr, SatH(118)}, {rt, SatH(118)}, {rt, SatH(171)}, {rr, SatH(223)}};
            auto fp = [&](int k, float s) { const float w = th * s * (k == 1 || k == 2 ? 0.45f : 1.0f); return Vector3{n.x * F[k].x + t.x * w, n.y * F[k].x + t.y * w, Z(F[k].y)}; };
            for (int s = -1; s <= 1; s += 2) Face4(mb, fp(0, s), fp(1, s), fp(2, s), fp(3, s), Vector3Scale(t, s), {216, 216, 214, 255}, SM_PAINT);
            Face4(mb, fp(0, -1), fp(1, -1), fp(1, 1), fp(0, 1), {0, 0, 1}, line, SM_PAINT);
            Face4(mb, fp(1, -1), fp(2, -1), fp(2, 1), fp(1, 1), n, line, SM_PAINT);
            Face4(mb, fp(2, -1), fp(3, -1), fp(3, 1), fp(2, 1), {n.x * 0.4f, n.y * 0.4f, -1}, line, SM_PAINT);
        }
        return z0 - SAT_SEP1;
    }
    if (stage == 2) {
        auto Z = [&](float h) { return z0 - (h - SAT_SEP2); };
        const float as = SatH(1890), fb = SatH(2387), zE = Z(SAT_SEP1) + SAT_J2_II;
        for (int i = 0; i < 5; i++) { const float a = PI / 4 + PI / 2 * i; SaturnJ2(mb, i == 4 ? 0 : cosf(a) * SAT_J2_R, i == 4 ? 0 : sinf(a) * SAT_J2_R, zE); }
        // 推力を受ける円錐と、エンジンのまわりの熱よけの板
        mb.Revolve(0, 0, {{Z(48.33f), R - 0.08f}, {Z(45.50f), 2.70f}, {Z(45.45f), 0}}, 56, {120, 118, 104, 255}, SM_PAINT);
        mb.Disc({0, 0, zE - 1.75f}, {0, 0, 1}, 3.75f, 48, {206, 204, 194, 255}, SM_PAINT);
        for (int k = 0; k < 12; k++) { const float a = 2 * PI * k / 12; mb.Strut({cosf(a) * 3.6f, sinf(a) * 3.6f, zE - 1.78f}, {cosf(a) * 3.3f, sinf(a) * 3.3f, Z(46.1f)}, 0.04f, metal, SM_METAL); }
        OpenLathe(mb, {0, 0, z0}, {0, 0, -1}, {{0, R}, {as - SAT_SEP2, R}}, 72, white, SM_PAINT);
        mb.Tube({0, 0, Z(as)}, {0, 0, Z(SAT_S2_TOP)}, R, 72, white, SM_PAINT);
        for (int k = 0; k < 4; k++) CurvedPatch(mb, PI / 8 + PI / 2 * k, PI / 8, Z(SAT_SEP2), R + 0.015f, Z(49.95f), R + 0.015f, black, SM_PAINT);
        mb.Revolve(0, 0, {{Z(49.93f), R + 0.03f}, {Z(as), R + 0.03f}}, 72, black, SM_PAINT);
        for (int k = 0; k < 144; k++) CurvedPatch(mb, 2 * PI * k / 144, 0.006f, Z(fb), R + 0.03f, Z(SAT_S2_TOP), R + 0.03f, rib, SM_PAINT, 1);
        for (float h : {SAT_SEP2 + 0.08f, 53.4f, 55.9f, 58.4f, 60.9f, fb, SAT_S2_TOP - 0.08f}) mb.Revolve(0, 0, {{Z(h - 0.05f), R + 0.02f}, {Z(h - 0.05f), R + 0.045f}, {Z(h + 0.05f), R + 0.045f}, {Z(h + 0.05f), R + 0.02f}}, 72, line, SM_PAINT);
        for (int k = 0; k < 5; k++) {   // 液体水素の管の覆い 5 つ（両端のとがった細長い膨らみ）
            const float a = k == 4 ? 0 : PI / 4 + PI / 2 * k;
            const float lo = SatH(1722), hi = SatH(2015.75f);
            const float P[][2] = {{0, 0.02f}, {0.09f, 0.22f}, {0.24f, 0.38f}, {0.55f, 0.40f}, {0.78f, 0.26f}, {1, 0.02f}};
            std::vector<Vector2> pr;
            for (auto& q : P) pr.push_back({Z(std::max(lo, SAT_SEP2 - 0.9f) + (hi - lo) * q[0]), q[1]});
            mb.Revolve(cosf(a) * (R + 0.08f), sinf(a) * (R + 0.08f), pr, 20, white, SM_PAINT);
            if (k < 4) StackText(mb, 0, 0, R + 0.02f, a + 0.35f, Z(64.3f), 0.55f, 0.82f, "UNITED STATES", SAT_RED, 0.09f);
        }
        mb.OBox({cosf(PI) * (R + 0.08f), 0.4f, Z(57.0f)}, {0.12f, 0, 0}, {0, 0.24f, 0}, {0, 0, 9.0f}, white, SM_PAINT);   // 電線の覆い
        mb.Revolve(0, 0, {{Z(66.7f), R - 0.1f}, {Z(68.2f), 4.3f}, {Z(69.0f), 3.0f}, {Z(69.4f), 1.2f}, {Z(69.45f), 0}}, 48, tank, SM_METAL);   // 水素のタンクの上の面（段間の中）
        return z0 - (SAT_S2_TOP - SAT_SEP2);
    }
    // S-IVB
    auto Z = [&](float h) { return z0 - h; };
    const float r = 3.30f, as = SatH(2832) - SAT_S4B, fs = SatH(3100.56f) - SAT_S4B, ft = SatH(3222.56f) - SAT_S4B;
    SaturnJ2(mb, 0, 0, z0 + SAT_J2_IVB);
    mb.Revolve(0, 0, {{Z(1.2f), r - 0.1f}, {Z(0.5f), 2.75f}, {Z(0.1f), 2.1f}}, 48, {150, 138, 96, 255}, SM_PAINT);   // 酸素のタンクの下の面
    mb.Revolve(0, 0, {{Z(0.1f), 2.1f}, {Z(-2.3f), 0.55f}, {Z(-2.45f), 0.2f}}, 40, {146, 144, 126, 255}, SM_PAINT);      // 推力を受ける円錐
    for (int k = 0; k < 9; k++) {   // ヘリウムの丸いタンク
        const float a = 2 * PI * k / 9 + 0.1f;
        std::vector<Vector2> s;
        for (int i = 0; i <= 8; i++) s.push_back({-cosf(PI * i / 8) * 0.30f, std::max(0.0f, 0.30f * sinf(PI * i / 8))});
        mb.Lathe({cosf(a) * 1.72f, sinf(a) * 1.72f, Z(-1.15f)}, {0, 0, 1}, s, 14, {176, 174, 168, 255}, SM_METAL);
    }
    OpenLathe(mb, {0, 0, z0}, {0, 0, -1}, {{0, r}, {as, r}}, 64, white, SM_PAINT);
    mb.Tube({0, 0, Z(as)}, {0, 0, Z(ft)}, r, 64, white, SM_PAINT);
    for (int k = 0; k < 108; k++) {
        const float a = 2 * PI * k / 108;
        CurvedPatch(mb, a, 0.007f, Z(0.05f), r + 0.025f, Z(as - 0.1f), r + 0.025f, rib, SM_PAINT, 1);
        CurvedPatch(mb, a, 0.007f, Z(fs), r + 0.025f, Z(10.35f), r + 0.025f, rib, SM_PAINT, 1);
        CurvedPatch(mb, a, 0.007f, Z(10.4f), r + 0.03f, Z(ft - 0.05f), r + 0.03f, {48, 48, 50, 255}, SM_PAINT, 1);
    }
    mb.Revolve(0, 0, {{Z(as - 0.06f), r + 0.03f}, {Z(as + 0.06f), r + 0.03f}}, 64, black, SM_PAINT);
    mb.Revolve(0, 0, {{Z(10.35f), r + 0.015f}, {Z(ft), r + 0.015f}}, 64, black, SM_PAINT);
    // 計器リング（黒い帯の続き。白い小さな四角はアンテナと点検口）
    OpenLathe(mb, {0, 0, Z(ft)}, {0, 0, -1}, {{0, r}, {SAT_IU_TOP - ft, r}}, 64, black, SM_PAINT);
    mb.Revolve(0, 0, {{Z(ft - 0.03f), r + 0.03f}, {Z(ft + 0.03f), r + 0.03f}}, 64, {90, 90, 92, 255}, SM_PAINT);
    for (int k = 0; k < 8; k++) CurvedPatch(mb, 2 * PI * k / 8 + 0.2f, 0.045f, Z(ft + 0.28f), r + 0.02f, Z(ft + 0.62f), r + 0.02f, k % 2 ? white : Color{120, 122, 126, 255}, SM_PAINT);
    for (int e = 0; e < 2; e++) {
        const float a = PI * e;
        const Vector3 n = {cosf(a), sinf(a), 0};
        // 姿勢制御の装置（後ろのスカートの両側）と、その噴射口
        mb.Revolve(n.x * (r + 0.32f), n.y * (r + 0.32f), {{Z(2.25f), 0.02f}, {Z(1.75f), 0.36f}, {Z(0.75f), 0.44f}, {Z(0.15f), 0.44f}, {Z(0.0f), 0.30f}}, 24, white, SM_PAINT);
        OpenLathe(mb, {n.x * (r + 0.42f), n.y * (r + 0.42f), Z(0.05f)}, {0, 0, 1}, {{0, 0.06f}, {0.22f, 0.15f}}, 16, metal, SM_METAL);
        for (int s = -1; s <= 1; s += 2) OpenLathe(mb, {n.x * (r + 0.5f), 0.38f * s, Z(0.55f)}, {0, (float)s, 0}, {{0, 0.05f}, {0.2f, 0.13f}}, 14, metal, SM_METAL);
        // 着火の前に液体を沈める小さなロケットの覆い
        const float b = a + PI / 2 + 0.5f;
        mb.Revolve(cosf(b) * (r + 0.16f), sinf(b) * (r + 0.16f), {{Z(2.0f), 0.01f}, {Z(1.5f), 0.20f}, {Z(0.4f), 0.24f}, {Z(0.15f), 0.0f}}, 16, white, SM_PAINT);
        CurvedPatch(mb, a + 0.75f, 0.06f, Z(as + 0.2f), r + 0.09f, Z(fs + 0.6f), r + 0.09f, white, SM_PAINT);   // 電線の覆い
        for (int s = -1; s <= 1; s += 2) mb.OBox({cosf(a + 0.75f + 0.06f * s) * (r + 0.04f), sinf(a + 0.75f + 0.06f * s) * (r + 0.04f), Z((as + fs) / 2 + 0.4f)}, {0.03f, 0, 0}, {0, 0.03f, 0}, {0, 0, (fs - as) / 2 + 0.2f}, line, SM_PAINT);
    }
    mb.Revolve(0, 0, {{Z(ft - 2.4f), r - 0.1f}, {Z(ft - 0.9f), 2.7f}, {Z(ft - 0.2f), 1.6f}, {Z(ft + 0.05f), 0}}, 44, {150, 146, 120, 255}, SM_PAINT);   // 水素のタンクの上の面
    // 宇宙船アダプター
    auto cone = [&](float h) { return r - (r - 1.956f) * (h - SAT_IU_TOP) / SLA_LEN; };
    const float hf = SAT_IU_TOP + SLA_FIXED, hEnd = panels ? SAT_SLA_TOP : hf;
    OpenLathe(mb, {0, 0, Z(SAT_IU_TOP)}, {0, 0, -1}, {{0, r}, {SLA_FIXED, cone(hf)}}, 64, white, SM_PAINT);
    mb.Revolve(0, 0, {{Z(SAT_IU_TOP), r + 0.02f}, {Z(SAT_IU_TOP + 0.1f), cone(SAT_IU_TOP + 0.1f) + 0.02f}}, 64, line, SM_PAINT);
    if (panels) {
        mb.Revolve(0, 0, {{Z(hf), cone(hf)}, {Z(SAT_SLA_TOP), 1.956f}}, 64, white, SM_PAINT);
        for (int k = 0; k < 4; k++) CurvedPatch(mb, PI / 4 + PI / 2 * k, 0.007f, Z(hf), cone(hf) + 0.012f, Z(SAT_SLA_TOP), 1.968f, line, SM_PAINT, 1);
        for (int k = 0; k < 4; k++) CurvedPatch(mb, PI / 2 * k + 0.3f, 0.09f, Z(17.0f), cone(17.0f) + 0.012f, Z(17.8f), cone(17.8f) + 0.012f, rib, SM_PAINT);
    }
    mb.Revolve(0, 0, {{Z(hf - 0.05f), cone(hf - 0.05f) + 0.015f}, {Z(hf + (panels ? 0.05f : 0)), cone(hf) + 0.015f}}, 64, line, SM_PAINT);
    return Z(hEnd);
}

// 第1段と第2段の間の段間リング（第2段のエンジンを囲む。第1段を切り離した 30 秒後に捨てる）と、第2段と第3段の間の円錐の段間
// （第3段のエンジンを囲み、第2段と一緒に切り離す）。z0 が底、返り値は上の端
inline float SaturnRing(ShipMeshBuilder& mb, float z0) {
    const Color rib = {214, 214, 210, 255}, line = {188, 188, 184, 255};
    const float R = 5.03f, z1 = z0 - SATURN_RING_LEN;
    OpenLathe(mb, {0, 0, z0}, {0, 0, -1}, {{0, R}, {SATURN_RING_LEN, R}}, 72, SAT_WHITE, SM_PAINT);
    for (int k = 0; k < 4; k++) CurvedPatch(mb, PI / 8 + PI / 2 * k, PI / 8, z0, R + 0.015f, z1, R + 0.015f, SAT_BLACK, SM_PAINT);
    for (int k = 0; k < 144; k++) {
        const bool blk = (k % 36) < 18;
        CurvedPatch(mb, 2 * PI * (k + 0.5f) / 144, 0.006f, z0 - 0.15f, R + 0.035f, z1 + 0.15f, R + 0.035f, blk ? Color{46, 46, 48, 255} : rib, SM_PAINT, 1);
    }
    for (float z : {z0 - 0.07f, z1 + 0.07f}) mb.Revolve(0, 0, {{z + 0.06f, R + 0.02f}, {z + 0.06f, R + 0.05f}, {z - 0.06f, R + 0.05f}, {z - 0.06f, R + 0.02f}}, 72, line, SM_PAINT);
    for (int k = 0; k < 4; k++) {   // 液体を沈める小さなロケットの覆い
        const float a = PI / 2 * k + PI / 8 + PI / 4;
        mb.Revolve(cosf(a) * (R + 0.16f), sinf(a) * (R + 0.16f), {{z0 - 4.5f, 0.01f}, {z0 - 3.9f, 0.22f}, {z0 - 0.6f, 0.26f}, {z0 - 0.15f, 0.12f}}, 18, SAT_WHITE, SM_PAINT);
    }
    return z1;
}
inline float SaturnCone(ShipMeshBuilder& mb, float z0) {
    const Color rib = {214, 214, 210, 255}, line = {188, 188, 184, 255};
    auto r = [&](float h) { return 5.03f - (5.03f - 3.30f) * h / SATURN_CONE_LEN; };
    OpenLathe(mb, {0, 0, z0}, {0, 0, -1}, {{0, 5.03f}, {SATURN_CONE_LEN, 3.30f}}, 72, SAT_WHITE, SM_PAINT);
    const float h0 = 0.35f, h1 = 3.35f;
    for (int k = 0; k < 2; k++) CurvedPatch(mb, PI / 8 + PI * k, PI / 4.6f, z0 - h0, r(h0) + 0.015f, z0 - h1, r(h1) + 0.015f, SAT_BLACK, SM_PAINT);   // 黒い板（向かい合う 2 か所）
    for (int k = 0; k < 108; k++) {
        const float a = 2 * PI * (k + 0.5f) / 108, d = fabsf(remainderf(a - PI / 8, PI));
        const bool blk = d < PI / 4.6f;
        CurvedPatch(mb, a, 0.006f, z0 - h0, r(h0) + 0.03f, z0 - h1, r(h1) + 0.03f, blk ? Color{46, 46, 48, 255} : rib, SM_PAINT, 1);
        CurvedPatch(mb, a, 0.006f, z0 - h1, r(h1) + 0.03f, z0 - 5.6f, r(5.6f) + 0.03f, rib, SM_PAINT, 1);
    }
    for (float h : {0.08f, 5.68f}) mb.Revolve(0, 0, {{z0 - h + 0.06f, r(h) + 0.03f}, {z0 - h - 0.06f, r(h) + 0.03f}}, 72, line, SM_PAINT);
    for (int k = 0; k < 4; k++) {   // 第2段を引き離す逆噴射のロケットの覆い
        const float a = PI / 2 * k + PI / 8 + PI / 4;
        mb.Tube({cosf(a) * (r(1.0f) + 0.10f), sinf(a) * (r(1.0f) + 0.10f), z0 - 1.0f}, {cosf(a) * (r(4.2f) + 0.10f), sinf(a) * (r(4.2f) + 0.10f), z0 - 4.2f}, 0.20f, 16, SAT_WHITE, SM_PAINT);
    }
    return z0 - SATURN_CONE_LEN;
}
// 脱出塔: 司令船を覆う白い覆い、4 本脚の塔、脱出用のロケット。z0 は宇宙船アダプターの上の端（機械船の底）
inline void ApolloLes(ShipMeshBuilder& mb, float z0) {
    const Color white = {240, 240, 236, 255}, grey = {200, 202, 204, 255}, dark = {40, 40, 43, 255}, metal = {150, 152, 158, 255};
    const float s = SAT_S4B + SAT_SLA_TOP;   // アダプターの上の端の、地面からの高さ
    auto Z = [&](float h) { return z0 - (h - s); };
    const float bpc = SatH(3890), skirt = SatH(3960.03f), nose = SatH(4203.73f), tip = SatH(4240.79f);
    mb.Revolve(0, 0, {{Z(s + 4.36f), 1.98f}, {Z(s + 4.42f), 2.02f}, {Z(s + 4.62f), 2.02f}, {Z(s + 6.55f), 0.80f}, {Z(s + 6.95f), 0.62f}, {Z(bpc - 0.05f), 0.50f}, {Z(bpc), 0.40f}, {Z(bpc), 0}}, 60, white, SM_PAINT);
    for (int k = 0; k < 6; k++) CurvedPatch(mb, 2 * PI * k / 6 + 0.3f, 0.008f, Z(s + 4.62f), 2.03f, Z(s + 6.55f), 0.81f, grey, SM_PAINT, 1);
    for (int k = 0; k < 2; k++) mb.Disc({cosf(PI / 2 + PI * k) * 1.44f, sinf(PI / 2 + PI * k) * 1.44f, Z(s + 5.58f)}, Vector3Normalize({cosf(PI / 2 + PI * k), sinf(PI / 2 + PI * k), -0.63f}), 0.14f, 20, {40, 48, 60, 255}, SM_GLASS);
    auto leg = [&](int k, float h) { const float a = PI / 4 + PI / 2 * k, u = (h - (s + 6.45f)) / (skirt - (s + 6.45f)), r = 0.80f + (0.46f - 0.80f) * u; return Vector3{cosf(a) * r, sinf(a) * r, Z(h)}; };
    const float h0 = s + 6.45f, h1 = s + 7.4f, h2 = s + 8.35f;
    for (int k = 0; k < 4; k++) {
        mb.Tube(leg(k, h0), leg(k, skirt), 0.045f, 10, grey, SM_PAINT);
        for (float h : {h1, h2}) mb.Tube(leg(k, h), leg((k + 1) % 4, h), 0.028f, 8, grey, SM_PAINT);
        mb.Tube(leg(k, h0), leg((k + 1) % 4, h1), 0.024f, 8, grey, SM_PAINT);
        mb.Tube(leg((k + 1) % 4, h1), leg(k, h2), 0.024f, 8, grey, SM_PAINT);
        mb.Tube(leg(k, h2), leg((k + 1) % 4, skirt), 0.024f, 8, grey, SM_PAINT);
        const float a = PI / 2 * k;   // 斜め外向きの噴射口 4 つ
        OpenLathe(mb, {cosf(a) * 0.33f, sinf(a) * 0.33f, Z(skirt + 0.42f)}, Vector3Normalize({cosf(a) * 0.62f, sinf(a) * 0.62f, 1}), {{0, 0.09f}, {0.2f, 0.16f}, {0.62f, 0.27f}}, 20, dark, SM_PAINT);
        // 先端近くの、向きを変える小さな翼 2 枚と投棄用モーターの口
        if (k < 2) mb.OBox({cosf(PI * k) * 0.345f, sinf(PI * k) * 0.345f, Z(nose - 0.35f)}, {0.012f, 0, 0}, {0, 0.24f, 0}, {0, 0, 0.32f}, grey, SM_PAINT);
        mb.Disc({cosf(a + 0.6f) * 0.335f, sinf(a + 0.6f) * 0.335f, Z(nose - 2.0f)}, {cosf(a + 0.6f), sinf(a + 0.6f), 0}, 0.06f, 12, dark, SM_PAINT);
    }
    OpenLathe(mb, {0, 0, Z(skirt)}, {0, 0, -1}, {{0, 0.60f}, {0.16f, 0.58f}, {0.62f, 0.33f}}, 36, white, SM_PAINT);
    mb.Tube({0, 0, Z(skirt + 0.60f)}, {0, 0, Z(nose)}, 0.33f, 32, white, SM_PAINT);
    for (float h : {skirt + 0.7f, nose - 2.3f, nose - 1.3f, nose - 0.75f}) mb.Revolve(0, 0, {{Z(h - 0.025f), 0.338f}, {Z(h + 0.025f), 0.338f}}, 32, metal, SM_PAINT);
    mb.Revolve(0, 0, {{Z(nose), 0.33f}, {Z(nose + 0.35f), 0.24f}, {Z(nose + 0.7f), 0.12f}, {Z(tip - 0.05f), 0.06f}, {Z(tip), 0}}, 32, white, SM_PAINT);
}

// 宇宙船アダプターの板 1 枚（円錐の 4 分の 1）。原点は下の端（ちょうつがい）の中央、+X が外、-Z が上
inline void SlaPanel(ShipMeshBuilder& mb) {
    const float r0 = 3.3f - (3.3f - 1.956f) * SLA_FIXED / SLA_LEN, len = SLA_LEN - SLA_FIXED, th = 0.045f;
    auto p = [&](float a, float u, float d) { const float r = r0 + (1.956f - r0) * u - d; return Vector3{cosf(a) * r - r0, sinf(a) * r, -len * u}; };
    const int n = 14;
    for (int side = 0; side < 2; side++) {   // 外の面と内の面
        std::vector<std::vector<Vector3>> P;
        for (int k = 0; k <= 4; k++) {
            std::vector<Vector3> row;
            for (int s = 0; s <= n; s++) row.push_back(p((side ? -1 : 1) * (-PI / 4 + PI / 2 * s / n), k / 4.0f, side ? th : 0));
            P.push_back(row);
        }
        mb.Grid(P, false, std::vector<std::vector<Color>>(5, std::vector<Color>(n + 1, side ? Color{176, 174, 160, 255} : SAT_WHITE)), SM_PAINT);
    }
    for (int s = 0; s < n; s++)
        for (int e = 0; e < 2; e++) {
            const float a = -PI / 4 + PI / 2 * s / n, b = -PI / 4 + PI / 2 * (s + 1) / n;
            Face4(mb, p(a, e, 0), p(b, e, 0), p(b, e, th), p(a, e, th), {0, 0, e ? -1.0f : 1.0f}, {190, 190, 184, 255}, SM_PAINT);
        }
    for (int e = -1; e <= 1; e += 2) Face4(mb, p(PI / 4 * e, 0, 0), p(PI / 4 * e, 1, 0), p(PI / 4 * e, 1, th), p(PI / 4 * e, 0, th), {-0.7f, 0.7f * e, 0}, {190, 190, 184, 255}, SM_PAINT);
}

// アルテミス計画の機体。原点はオリオンの司令船の底（耐熱シールドの面）で、-Z が前。打ち上げから着水までどの形も同じ原点なので、
// 段を切り離しても残る機体の位置は跳ばない（切り離した部品も、切り離す前と同じ座標の形）。寸法は SLS Reference Guide（Artemis II）
// と Orion Reference Guide: 中央の段 64.6 m（エンジンの噴射口まで、直径 8.41 m。前のスカート 3.17 m、段の間の部分 6.64 m、エンジン部
// 6.86 m）、段間アダプター 8.38 m（直径 8.38 → 5.03 m）、上段 ICPS 14 m（直径 5.09 m）、オリオン用アダプター 1.5 m（直径 5.5 m）、
// 固体ロケット 53.9 m（直径 3.7 m）、全高 98.27 m。司令船は高さ 3.35 m（11 ft）・直径 5.03 m（16.5 ft）、機械船は長さ 4.8 m
// （15.7 ft）、太陽電池は 2 m 四方の板 3 枚の翼が 4 枚で差し渡し約 19 m（62 ft）、脱出塔は覆いまで 15.2 m（50 ft。覆いを除くと
// 44 ft）・塔の直径 0.9 m、主パラシュートは直径 35.4 m（116 ft）・ひもまでの長さ 67 m（220 ft）。上段が段間アダプターから出て
// いる長さ（5.6 m）は全高から逆算。配置と色は NASA の写真（39B 発射台、組み立て棟、飛行中の自撮り、着水）から。細部の寸法は目安
const float ART_LAS_END = 1.84f;    // 脱出塔の覆いの後ろの端
const float ART_SAJ_END = 4.2f;     // 機械船のフェアリングの板の後ろの端
const float ART_ESM_END = 4.8f;     // 機械船のアダプターの後ろの端（ここからオリオン用アダプター）
const float ART_OSA_END = 6.3f;     // オリオン用アダプターの後ろの端（ここから上段）
const float ART_LVSA_TOP = 11.9f;   // 段間アダプターの上の端
const float ART_CORE_TOP = 20.3f;   // 中央の段の上の端（段間アダプターの下の端）
const float ART_CORE_END = 84.9f;   // 中央の段と固体ロケットの噴射口（発射台では、ここが地面）
const float ART_SRB_X = 6.4f;       // 固体ロケットの中心の、機体の中心からの距離
const float ART_RS25 = 2.3f, ART_RS25_R = 1.15f;   // RS-25 の中心の x・y（±）と、噴射口の半径
const float ART_OMSE_END = 5.0f, ART_OMSE_R = 0.58f;   // オリオンの主エンジンの噴射口の z と半径
const float ART_CM_DECK = -1.95f;   // 前の覆いを外した時の、司令船の上の甲板
inline Vector3 ArtAux(int k) { const float a = PI / 2 * (k / 2) + (k % 2 ? 0.24f : -0.24f); return {cosf(a) * 1.62f, sinf(a) * 1.62f, 4.32f}; }   // 補助エンジン 8 基の噴射口
inline Vector3 ArtRcs(int k) { const float a = PI / 3 * k + PI / 6; return {cosf(a) * 2.22f, sinf(a) * 2.22f, 3.42f}; }                             // 姿勢制御エンジンの台 6 つ

// 円筒（中心 cx, cy、半径 r）の側面に描く太い線。点は (周りの向き m, 軸の向き m)。角度 a0・z0 が (0, 0)、+w は flip なら +Z、ほかは -Z
inline void WrapLine(ShipMeshBuilder& mb, float cx, float cy, float r, float a0, float z0, const std::vector<Vector2>& p, float hw, Color c, bool side, float k) {
    auto at = [&](Vector2 q) {
        const float u = side ? q.y : -q.x, w = side ? q.x : -q.y, a = a0 + u * k / r;   // side: 字の並びが軸の向き（上から下へ読む）
        return Vector3{cx + cosf(a) * r, cy + sinf(a) * r, z0 + w * k};
    };
    for (size_t i = 0; i + 1 < p.size(); i++) {
        const Vector2 d = Vector2Normalize(Vector2Subtract(p[i + 1], p[i])), n = {-d.y * hw, d.x * hw}, e = Vector2Scale(d, hw * 0.98f);
        const Vector2 a = Vector2Subtract(p[i], e), b = Vector2Add(p[i + 1], e);
        const int seg = std::max(1, (int)ceilf(Vector2Distance(a, b) * k / (r * 0.12f)));
        for (int s = 0; s < seg; s++) {
            const Vector2 q0 = Vector2Lerp(a, b, (float)s / seg), q1 = Vector2Lerp(a, b, (float)(s + 1) / seg);
            const Vector3 m = at(Vector2Scale(Vector2Add(q0, q1), 0.5f));
            Face4(mb, at(Vector2Add(q0, n)), at(Vector2Add(q1, n)), at(Vector2Subtract(q1, n)), at(Vector2Subtract(q0, n)), {m.x - cx, m.y - cy, 0}, c, SM_PAINT);
        }
    }
}
// NASA の赤い文字（高さ 1、幅 約 3.3）。真ん中が a0・z0
inline void WormLogo(ShipMeshBuilder& mb, float cx, float cy, float r, float a0, float z0, float size, bool side) {
    const Color red = {206, 34, 36, 255};
    const std::vector<std::vector<Vector2>> L = {{{0, 0}, {0, 0.9f}, {0.1f, 1}, {0.2f, 0.9f}, {0.5f, 0.1f}, {0.6f, 0}, {0.7f, 0.1f}, {0.7f, 1}},
                                                 {{0.9f, 0}, {1.18f, 0.9f}, {1.28f, 1}, {1.38f, 0.9f}, {1.66f, 0}},
                                                 {{1.82f, 0}, {2.36f, 0}, {2.48f, 0.12f}, {2.48f, 0.38f}, {2.36f, 0.5f}, {1.98f, 0.5f}, {1.86f, 0.62f}, {1.86f, 0.88f}, {1.98f, 1}, {2.46f, 1}},
                                                 {{2.62f, 0}, {2.9f, 0.9f}, {3.0f, 1}, {3.1f, 0.9f}, {3.38f, 0}}};
    for (auto s : L) {
        for (Vector2& q : s) q = {q.x - 1.69f, side ? 0.5f - q.y : q.y - 0.5f};
        WrapLine(mb, cx, cy, r, a0, z0, s, 0.075f, red, side, size);
    }
}
// 星条旗（幅 w、縦横比 1.9）
inline void WrapFlag(ShipMeshBuilder& mb, float cx, float cy, float r, float a0, float z0, float w) {
    const float h = w / 1.9f;
    auto rect = [&](float u0, float u1, float v0, float v1, float lift, Color c) {
        const size_t f = mb.Count();
        CurvedPatch(mb, a0 + (u0 + u1) / 2 / r, (u1 - u0) / 2 / r, z0 - h / 2 + v0, r + lift, z0 - h / 2 + v1, r + lift, c, SM_PAINT, 14);
        mb.Shift(f, {cx, cy, 0});
    };
    for (int i = 0; i < 13; i++) rect(-w / 2, w / 2, h * i / 13, h * (i + 1) / 13, 0, i % 2 ? Color{236, 236, 236, 255} : Color{178, 34, 52, 255});
    rect(w * 0.1f, w / 2, 0, h * 7 / 13, 0.006f, {46, 54, 110, 255});
}
// 白黒の市松の目印（周りに nu、軸の向きに nv のます、1 ますの大きさ s）
inline void Checker(ShipMeshBuilder& mb, float cx, float cy, float r0, float r1, float a0, float z0, float z1, int nu, int nv, float s, int odd = 0) {
    for (int i = 0; i < nu; i++)
        for (int j = 0; j < nv; j++) {
            const bool blk = (i + j + odd) % 2 == 0;
            const float u = (i - nu * 0.5f + 0.5f) * s, dz = (z1 - z0) / nv, za = z0 + dz * j, zb = za + dz;
            const float ra = r0 + (r1 - r0) * j / nv, rb = r0 + (r1 - r0) * (j + 1) / nv;
            const size_t f = mb.Count();
            CurvedPatch(mb, a0 + u / ra, s / 2 / ra, za, ra, zb, rb, blk ? Color{26, 26, 28, 255} : Color{238, 238, 236, 255}, SM_PAINT, 1);
            mb.Shift(f, {cx, cy, 0});
        }
}

// 司令船（高さ 3.35 m。耐熱シールドが z 0、先端が -3.35）。charred: 大気の熱で焦げた後、cover: 前の覆いが付いている
inline float OrionCone(float z) { return 2.47f + (z + 0.12f) * 0.6274f; }
inline void OrionCM(ShipMeshBuilder& mb, bool charred = false, bool cover = true) {
    const Color shell = charred ? Color{66, 62, 58, 255} : Color{188, 191, 197, 255}, seam = charred ? Color{38, 36, 34, 255} : Color{122, 125, 132, 255};
    const Color shield = charred ? Color{58, 48, 40, 255} : Color{202, 201, 196, 255}, rim = charred ? Color{84, 74, 64, 255} : Color{212, 212, 208, 255};
    const Color dark = {24, 26, 30, 255}, white = {226, 226, 222, 255};
    const ShipMat sm = charred ? SM_PAINT : SM_METAL;
    // 耐熱シールド: 浅い球面と丸い縁
    mb.Revolve(0, 0, {{0.30f, 0.0f}, {0.285f, 0.6f}, {0.24f, 1.2f}, {0.16f, 1.75f}, {0.08f, 2.1f}, {0.0f, 2.36f}}, 72, shield, SM_PAINT);
    mb.Revolve(0, 0, {{0.0f, 2.36f}, {-0.05f, 2.46f}, {-0.13f, 2.512f}, {-0.22f, 2.50f}, {-0.27f, 2.42f}}, 72, rim, SM_PAINT);
    if (charred)   // 焦げた面の、ブロックの継ぎ目
        for (int k = 0; k < 24; k++) {
            const float a = 2 * PI * k / 24;
            mb.Strut({cosf(a) * 0.62f, sinf(a) * 0.62f, 0.287f}, {cosf(a) * 1.75f, sinf(a) * 1.75f, 0.163f}, 0.008f, {34, 28, 24, 255}, SM_PAINT);
        }
    // 円錐の側面: 熱を防ぐタイル。1 枚ごとに色を少し変え、間に継ぎ目を残す
    const float zTop = cover ? -2.75f : ART_CM_DECK;
    mb.Revolve(0, 0, {{-0.27f, OrionCone(-0.27f) - 0.012f}, {zTop, OrionCone(zTop) - 0.012f}}, 72, seam, sm);
    const int rows = 11;
    for (int j = 0; j < rows; j++) {
        const float z0 = -0.27f - 2.48f * j / rows, z1 = z0 - 2.48f / rows + 0.014f;
        if (!cover && z1 < zTop) break;
        const int n = std::max(20, (int)(OrionCone(z0) * 2 * PI / 0.33f));
        for (int k = 0; k < n; k++) {
            const int h = (k * 37 + j * 91 + (k * k) % 17) % 13;
            const float f = charred ? 0.72f + 0.045f * h : 0.94f + 0.009f * h;
            CurvedPatch(mb, 2 * PI * (k + 0.5f * (j % 2)) / n, PI / n - 0.006f / OrionCone(z1), z0, OrionCone(z0), z1, OrionCone(z1),
                        {(unsigned char)(shell.r * f), (unsigned char)(shell.g * f), (unsigned char)(shell.b * f), 255}, sm, 1);
        }
    }
    // 側面に付いた物: 角 a・高さ z の、面に沿った板
    auto plate = [&](float a, float z, float hw, float hh, float lift, float cut, Color c, ShipMat m) {
        const float s = 0.8471f, q = 0.5314f, r = OrionCone(z) + lift / s;   // 円錐の半頂角 32.1°
        const Vector3 n = {cosf(a) * s, sinf(a) * s, -q}, u = {-sinf(a), cosf(a), 0}, v = {-cosf(a) * q, -sinf(a) * q, -s}, o = {cosf(a) * r, sinf(a) * r, z};
        const float P[8][2] = {{-hw + cut, -hh}, {hw - cut, -hh}, {hw, -hh + cut}, {hw, hh - cut}, {hw - cut, hh}, {-hw + cut, hh}, {-hw, hh - cut}, {-hw, -hh + cut}};
        auto at = [&](int i, float d) { return Vector3Add(o, Vector3Add(Vector3Scale(n, d), Vector3Add(Vector3Scale(u, P[i % 8][0]), Vector3Scale(v, P[i % 8][1])))); };
        for (int i = 1; i < 7; i++) mb.Face(at(0, 0), at(i, 0), at(i + 1, 0), n, c, m);
        for (int i = 0; i < 8; i++) {   // 縁の厚み
            const Vector3 e = Vector3Subtract(Vector3Scale(Vector3Add(at(i, 0), at(i + 1, 0)), 0.5f), o);
            Face4(mb, at(i, 0), at(i + 1, 0), at(i + 1, -lift - 0.03f), at(i, -lift - 0.03f), e, c, SM_PAINT);
        }
    };
    // 窓 4 枚（まん中の 2 枚と、横の 2 枚）と、反対側のハッチ（窓付き）。位置は目安
    const Color frame = charred ? Color{120, 114, 104, 255} : Color{160, 163, 170, 255};
    for (int k = 0; k < 4; k++) {
        const float a = PI / 2 + (k == 0 ? -0.72f : k == 1 ? -0.23f : k == 2 ? 0.23f : 0.72f), z = k == 0 || k == 3 ? -1.18f : -1.42f;
        plate(a, z, 0.23f, 0.25f, 0.015f, 0.08f, frame, SM_PAINT);
        plate(a, z, 0.17f, 0.19f, 0.022f, 0.06f, {30, 38, 50, 255}, SM_GLASS);
    }
    plate(-PI / 2, -1.16f, 0.50f, 0.62f, 0.010f, 0.14f, seam, sm);
    plate(-PI / 2, -1.16f, 0.47f, 0.59f, 0.016f, 0.13f, shell, sm);
    plate(-PI / 2, -1.36f, 0.15f, 0.15f, 0.024f, 0.05f, {30, 38, 50, 255}, SM_GLASS);
    for (int k = 0; k < 6; k++) {   // 姿勢制御の噴射口 12 個（2 つずつ）
        const float a = PI / 6 + PI / 3 * k, z = k % 2 ? -0.62f : -1.72f;
        plate(a, z, 0.19f, 0.10f, 0.012f, 0.04f, frame, SM_PAINT);
        for (int e = -1; e <= 1; e += 2) plate(a + e * 0.085f / OrionCone(z), z, 0.055f, 0.055f, 0.019f, 0.03f, dark, SM_PAINT);
    }
    for (int k = 0; k < 4; k++) plate(0.12f + PI / 2 * k, -0.92f, 0.12f, 0.12f, 0.010f, 0.03f, charred ? Color{96, 90, 82, 255} : white, SM_PAINT);   // アンテナの覆い
    if (cover) {
        // 前の覆いと、先端のドッキングの口
        mb.Revolve(0, 0, {{-1.955f, OrionCone(-1.955f) + 0.012f}, {-1.99f, OrionCone(-1.99f) + 0.012f}}, 60, seam, sm);
        mb.Revolve(0, 0, {{-2.75f, OrionCone(-2.75f)}, {-2.86f, 0.80f}, {-2.92f, 0.70f}}, 48, shell, sm);
        mb.Revolve(0, 0, {{-2.90f, 0.72f}, {-3.22f, 0.70f}, {-3.30f, 0.66f}, {-3.30f, 0.56f}, {-3.18f, 0.52f}}, 48, white, SM_PAINT);
        mb.Disc({0, 0, -3.19f}, {0, 0, -1}, 0.53f, 40, {150, 152, 158, 255}, SM_METAL);
        mb.Disc({0, 0, -3.20f}, {0, 0, -1}, 0.13f, 20, {30, 38, 50, 255}, SM_GLASS);
        for (int k = 0; k < 6; k++) mb.Tube({cosf(PI / 3 * k) * 0.44f, sinf(PI / 3 * k) * 0.44f, -3.18f}, {cosf(PI / 3 * k) * 0.44f, sinf(PI / 3 * k) * 0.44f, -3.35f}, 0.035f, 8, {120, 122, 128, 255}, SM_METAL);
        return;
    }
    // 覆いを外した後: 甲板と、まん中の筒のまわりの箱（パラシュートの入っていた所）
    const Color deck = {104, 100, 92, 255}, alu = {176, 170, 150, 255};
    mb.Disc({0, 0, ART_CM_DECK}, {0, 0, -1}, OrionCone(ART_CM_DECK) - 0.012f, 56, deck, SM_PAINT);
    mb.Revolve(0, 0, {{ART_CM_DECK, 0.60f}, {-3.0f, 0.60f}, {-3.06f, 0.66f}, {-3.22f, 0.66f}, {-3.22f, 0.54f}, {-3.12f, 0.52f}}, 40, alu, SM_PAINT);
    mb.Disc({0, 0, -3.13f}, {0, 0, -1}, 0.53f, 32, {140, 142, 146, 255}, SM_METAL);
    for (int k = 0; k < 6; k++) {
        const float a = PI / 3 * k + PI / 6;
        const Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
        mb.OBox({n.x * 0.84f, n.y * 0.84f, -2.22f}, Vector3Scale(n, 0.19f), Vector3Scale(t, 0.22f), {0, 0, 0.26f}, k % 2 ? Color{150, 140, 112, 255} : Color{122, 118, 110, 255}, SM_PAINT);
        const float b = PI / 3 * k;
        mb.Strut({cosf(b) * 1.2f, sinf(b) * 1.2f, ART_CM_DECK}, {cosf(b) * 0.60f, sinf(b) * 0.60f, -2.95f}, 0.045f, alu, SM_PAINT);
    }
}
// 焦げた前の覆い（パラシュートを出す前に捨てる）
inline void OrionApex(ShipMeshBuilder& mb) {
    const Color shell = {62, 58, 54, 255}, in = {44, 42, 40, 255}, white = {226, 226, 222, 255};
    const Vector3 o = {0, 0, 0}, up = {0, 0, -1};
    OpenLathe(mb, o, up, {{1.955f, OrionCone(-1.955f)}, {2.75f, OrionCone(-2.75f)}, {2.86f, 0.80f}, {2.92f, 0.70f}}, 72, shell, SM_PAINT);
    OpenLathe(mb, o, up, {{2.90f, 0.66f}, {2.72f, OrionCone(-2.75f) - 0.04f}, {1.955f, OrionCone(-1.955f) - 0.04f}}, 72, in, SM_PAINT);
    OpenLathe(mb, o, up, {{2.90f, 0.72f}, {3.22f, 0.70f}, {3.30f, 0.66f}, {3.30f, 0.56f}, {2.90f, 0.54f}}, 48, white, SM_PAINT);
}
// 着水の後に開く、上下を直す 5 つの風船
inline void OrionBalloons(ShipMeshBuilder& mb) {
    for (int k = 0; k < 5; k++) {
        const float a = 2 * PI * k / 5 + 0.3f, R = 0.78f;
        const Vector3 d = Vector3Normalize({cosf(a) * 0.80f, sinf(a) * 0.80f, -0.60f}), o = {cosf(a) * 1.22f, sinf(a) * 1.22f, -3.05f};
        std::vector<Vector2> p;
        for (int i = 0; i <= 14; i++) p.push_back({-cosf(PI * i / 14) * R, sinf(PI * i / 14) * R + 0.001f});
        std::vector<std::vector<Vector3>> P;
        const Vector3 u = Vector3Normalize(Vector3CrossProduct(d, {0, 0, 1})), v = Vector3CrossProduct(d, u);
        for (const Vector2& q : p) {
            std::vector<Vector3> row;
            for (int i = 0; i < 24; i++) row.push_back(Vector3Add(Vector3Add(o, Vector3Scale(d, q.x)), Vector3Add(Vector3Scale(u, cosf(2 * PI * i / 24) * q.y), Vector3Scale(v, sinf(2 * PI * i / 24) * q.y))));
            P.push_back(row);
        }
        mb.Grid(P, true, std::vector<std::vector<Color>>(P.size(), std::vector<Color>(24, {232, 74, 40, 255})), SM_PAINT);
        for (int i = 0; i < 4; i++)
            mb.Strut({cosf(a) * 0.9f, sinf(a) * 0.9f, -2.2f}, Vector3Add(o, Vector3Add(Vector3Scale(d, -0.3f), Vector3Scale(i % 2 ? u : v, i < 2 ? 0.7f : -0.7f))), 0.012f, {226, 220, 206, 255}, SM_PAINT);
    }
}
// 太陽電池の板 1 枚（真ん中 c、長さの向き ax、幅の向き ay、表の向き n。どれも長さ 1）。表は電池、裏は灰色に配線の筋
inline void OrionPanel(ShipMeshBuilder& mb, Vector3 c, Vector3 ax, Vector3 ay, Vector3 n) {
    const float hl = 1.0f, hw = 1.0f;
    auto P = [&](float x, float y, float z) { return Vector3Add(c, Vector3Add(Vector3Scale(n, z), Vector3Add(Vector3Scale(ax, x), Vector3Scale(ay, y)))); };
    mb.OBox(c, Vector3Scale(ax, hl), Vector3Scale(ay, hw), Vector3Scale(n, 0.014f), {84, 85, 88, 255}, SM_PAINT);
    for (int i = 0; i < 6; i++)
        for (int j = 0; j < 8; j++) {
            const float x0 = -0.97f + 1.94f * i / 6, x1 = x0 + 1.94f / 6 - 0.018f, y0 = -0.97f + 1.94f * j / 8, y1 = y0 + 1.94f / 8 - 0.012f;
            const int h = (i * 5 + j * 3) % 4;
            Face4(mb, P(x0, y0, 0.017f), P(x1, y0, 0.017f), P(x1, y1, 0.017f), P(x0, y1, 0.017f), n, {(unsigned char)(20 + h * 2), (unsigned char)(22 + h * 2), (unsigned char)(40 + h * 4), 255}, SM_GLASS);
        }
    const Color wire = {196, 104, 62, 255}, pale = {176, 178, 180, 255};
    auto line = [&](float x0, float y0, float x1, float y1, float w, Color col) {
        const bool hz = fabsf(x1 - x0) > fabsf(y1 - y0);
        const float dx = hz ? 0 : w, dy = hz ? w : 0;
        Face4(mb, P(x0 - dx, y0 - dy, -0.017f), P(x1 - dx, y1 - dy, -0.017f), P(x1 + dx, y1 + dy, -0.017f), P(x0 + dx, y0 + dy, -0.017f), Vector3Negate(n), col, SM_PAINT);
    };
    line(-1.0f, 0.22f, 1.0f, 0.22f, 0.012f, pale);
    line(-1.0f, -0.55f, 1.0f, -0.55f, 0.007f, wire);
    for (int i = 0; i < 4; i++) line(-0.75f + 0.5f * i, -0.9f, -0.75f + 0.5f * i, 0.9f, 0.006f, wire);
    for (int i = 0; i < 2; i++) line(-0.5f + 0.8f * i, 0.62f, -0.2f + 0.8f * i, 0.62f, 0.05f, wire);
}
// 機械船（乗員モジュールアダプターと欧州の機械船、主エンジン）。arrays: 太陽電池を開いた形（false は胴に沿ってたたんだ形）
inline void OrionESM(ShipMeshBuilder& mb, bool arrays) {
    const Color white = {232, 232, 228, 255}, rad = {214, 216, 220, 255}, metal = {150, 152, 158, 255}, blanket = {222, 220, 210, 255}, dark = {38, 38, 42, 255};
    const float R = 2.05f;
    // 乗員モジュールアダプター: 太い輪と、下のすぼまる面
    mb.Disc({0, 0, 0.16f}, {0, 0, -1}, 2.49f, 64, metal, SM_METAL);
    mb.Revolve(0, 0, {{-0.02f, 2.46f}, {-0.02f, 2.515f}, {0.86f, 2.515f}, {0.92f, 2.48f}, {1.18f, 2.16f}, {1.24f, R}}, 72, white, SM_PAINT);
    for (float z : {0.05f, 0.44f, 0.84f}) mb.Revolve(0, 0, {{z - 0.012f, 2.523f}, {z + 0.012f, 2.523f}}, 72, {176, 174, 166, 255}, SM_PAINT);
    for (int k = 0; k < 12; k++) {   // 点検口と、ところどころの窓のような開口
        const float a = 2 * PI * k / 12 + 0.13f;
        CurvedPatch(mb, a, 0.085f, 0.18f, 2.521f, 0.38f, 2.521f, k % 4 == 1 ? Color{70, 58, 44, 255} : Color{218, 218, 212, 255}, SM_PAINT);
        CurvedPatch(mb, a + 0.26f, 0.05f, 0.52f, 2.521f, 0.74f, 2.521f, {220, 220, 216, 255}, SM_PAINT);
    }
    WormLogo(mb, 0, 0, 2.526f, PI / 2, 0.64f, 0.20f, false);
    // 胴: 放熱板を張った円筒。板の継ぎ目と鋲の列
    mb.Revolve(0, 0, {{1.24f, R}, {3.46f, R}}, 72, {198, 200, 204, 255}, SM_PAINT);
    for (int k = 0; k < 6; k++) {
        const float a = 2 * PI * k / 6 + PI / 6;
        CurvedPatch(mb, a, PI / 6 - 0.035f, 1.32f, R + 0.02f, 2.92f, R + 0.02f, rad, SM_PAINT);
        CurvedPatch(mb, a, PI / 6 - 0.035f, 2.97f, R + 0.015f, 3.30f, R + 0.015f, white, SM_PAINT);
        for (int j = 0; j < 5; j++) CurvedPatch(mb, a - 0.4f + 0.2f * j, 0.004f, 1.36f, R + 0.024f, 2.88f, R + 0.024f, {186, 188, 193, 255}, SM_PAINT, 1);
        for (int j = 0; j < 9; j++) mb.OBox({cosf(a - 0.45f + 0.1125f * j) * (R + 0.03f), sinf(a - 0.45f + 0.1125f * j) * (R + 0.03f), 3.0f}, {0.015f, 0, 0}, {0, 0.015f, 0}, {0, 0, 0.015f}, metal, SM_METAL);
    }
    // 後ろの面: 白い覆い、縁の輪、つなぎの爪
    mb.Revolve(0, 0, {{3.40f, 2.10f}, {3.62f, 2.10f}, {3.68f, 2.02f}, {3.74f, 1.2f}, {3.78f, 0.62f}}, 64, blanket, SM_PAINT);
    for (int k = 0; k < 12; k++) {
        const float a = 2 * PI * k / 12;
        mb.OBox({cosf(a) * 2.13f, sinf(a) * 2.13f, 3.52f}, {cosf(a) * 0.04f, sinf(a) * 0.04f, 0}, {-sinf(a) * 0.10f, cosf(a) * 0.10f, 0}, {0, 0, 0.08f}, metal, SM_METAL);
        for (int j = 0; j < 5; j++) {
            const float r = 0.85f + 0.25f * j, b = a + 0.13f * (j % 2) + 0.13f;
            mb.Disc({cosf(b) * r, sinf(b) * r, 3.782f - 0.07f * std::max(0.0f, (r - 0.62f) / 0.9f)}, {0, 0, 1}, 0.018f, 6, {60, 60, 62, 255}, SM_PAINT);
        }
    }
    // 主エンジン（シャトルの軌道変換エンジン）: 首と、長い噴射口
    mb.Tube({0, 0, 3.7f}, {0, 0, 3.95f}, 0.30f, 24, metal, SM_METAL);
    OpenLathe(mb, {0, 0, 3.80f}, {0, 0, 1}, {{0.0f, 0.16f}, {0.10f, 0.21f}, {0.30f, 0.33f}, {0.60f, 0.45f}, {0.92f, 0.535f}, {1.20f, ART_OMSE_R}}, 48, {112, 113, 117, 255}, SM_METAL);
    mb.Revolve(0, 0, {{4.955f, ART_OMSE_R + 0.012f}, {5.0f, ART_OMSE_R + 0.012f}}, 48, {150, 151, 154, 255}, SM_METAL);
    for (int k = 0; k < 8; k++) {   // 補助エンジン 8 基
        const Vector3 e = ArtAux(k);
        mb.Tube({e.x, e.y, 3.62f}, {e.x, e.y, 3.84f}, 0.075f, 12, metal, SM_METAL);
        OpenLathe(mb, {e.x, e.y, 3.82f}, {0, 0, 1}, {{0.0f, 0.045f}, {0.10f, 0.082f}, {0.28f, 0.122f}, {0.50f, 0.148f}}, 20, {128, 129, 133, 255}, SM_METAL);
    }
    for (int k = 0; k < 6; k++) {   // 姿勢制御エンジンの台（4 基ずつ、計 24 基）
        const Vector3 p = ArtRcs(k);
        const float a = PI / 3 * k + PI / 6;
        const Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
        mb.OBox({p.x, p.y, 3.30f}, Vector3Scale(n, 0.15f), Vector3Scale(t, 0.20f), {0, 0, 0.17f}, blanket, SM_PAINT);
        for (int j = 0; j < 4; j++) {
            const Vector3 d = Vector3Normalize(Vector3Add(Vector3Scale(t, j % 2 ? 1.0f : -1.0f), Vector3Add(Vector3Scale(n, 0.35f), {0, 0, j < 2 ? -0.15f : 0.75f})));
            const Vector3 o = Vector3Add(Vector3Add({p.x, p.y, j < 2 ? 3.22f : 3.40f}, Vector3Scale(n, 0.08f)), Vector3Scale(t, j % 2 ? 0.17f : -0.17f));
            OpenLathe(mb, o, d, {{0.0f, 0.022f}, {0.06f, 0.040f}, {0.14f, 0.054f}}, 12, {112, 114, 122, 255}, SM_METAL);
        }
    }
    for (int w = 0; w < 4; w++) {   // 太陽電池の翼 4 枚（X 字）
        const float a = PI / 4 + PI / 2 * w;
        const Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
        mb.OBox(Vector3Add(Vector3Scale(n, R + 0.10f), {0, 0, 3.30f}), Vector3Scale(n, 0.10f), Vector3Scale(t, 0.13f), {0, 0, 0.12f}, metal, SM_METAL);
        if (!arrays) {   // 3 枚を重ねて胴に沿わせる。外側が電池の面
            for (int p = 0; p < 3; p++) {
                const Vector3 c = Vector3Add(Vector3Scale(n, R + 0.09f + 0.06f * p), {0, 0, 2.32f});
                if (p == 2) OrionPanel(mb, c, {0, 0, 1}, t, n);
                else mb.OBox(c, {0, 0, 1.0f}, t, Vector3Scale(n, 0.014f), {84, 85, 88, 255}, SM_PAINT);
            }
            for (int e = -1; e <= 1; e += 2)
                for (int j = 0; j < 2; j++) mb.OBox(Vector3Add(Vector3Add(Vector3Scale(n, R + 0.10f), Vector3Scale(t, 1.02f * e)), {0, 0, 1.7f + 1.2f * j}), Vector3Scale(n, 0.13f), Vector3Scale(t, 0.03f), {0, 0, 0.03f}, {214, 150, 60, 255}, SM_PAINT);
            continue;
        }
        const Vector3 root = Vector3Add(Vector3Scale(n, R + 0.20f), {0, 0, 3.30f});
        for (int e = -1; e <= 1; e += 2) {   // V 字の腕
            const Vector3 q = Vector3Add(Vector3Add(Vector3Scale(n, 3.02f), Vector3Scale(t, 0.62f * e)), {0, 0, 3.30f});
            mb.Tube(root, q, 0.035f, 10, white, SM_PAINT);
            mb.OBox(q, Vector3Scale(n, 0.05f), Vector3Scale(t, 0.12f), {0, 0, 0.035f}, {214, 140, 50, 255}, SM_PAINT);
        }
        for (int p = 0; p < 3; p++) {
            OrionPanel(mb, Vector3Add(Vector3Scale(n, 4.08f + 2.10f * p), {0, 0, 3.30f}), n, t, {0, 0, 1});
            if (p < 2)
                for (int e = -1; e <= 1; e++) mb.OBox(Vector3Add(Vector3Add(Vector3Scale(n, 5.13f + 2.10f * p), Vector3Scale(t, 0.72f * e)), {0, 0, 3.30f}), Vector3Scale(n, 0.07f), Vector3Scale(t, 0.05f), {0, 0, 0.026f}, {214, 140, 50, 255}, SM_PAINT);
        }
        mb.OBox(Vector3Add(Vector3Scale(n, 9.31f), {0, 0, 3.30f}), Vector3Scale(n, 0.04f), Vector3Scale(t, 0.05f), {0, 0, 0.05f}, dark, SM_PAINT);   // 翼の先のカメラ
    }
}
// 機械船を覆うフェアリングの板（3 枚のうち、角度 a0 から 120°）。外の面と内の面、縁
inline void OrionSaj(ShipMeshBuilder& mb, float a0) {
    const Color white = {236, 236, 232, 255}, in = {196, 190, 160, 255};
    const float mid = a0 + PI / 3, ha = PI / 3 - 0.004f, r = 2.64f, z0 = ART_LAS_END + 0.01f, z1 = ART_SAJ_END;
    CurvedPatch(mb, mid, ha, z0, r, z1, r, white, SM_PAINT, 24);
    for (int k = 0; k < 24; k++) {   // 内の面と前後の縁
        const float a = mid - ha + 2 * ha * k / 24, b = mid - ha + 2 * ha * (k + 1) / 24, ri = r - 0.05f;
        const Vector3 A = {cosf(a), sinf(a), 0}, B = {cosf(b), sinf(b), 0}, m = {-(A.x + B.x), -(A.y + B.y), 0};
        auto p = [](Vector3 d, float q, float z) { return Vector3{d.x * q, d.y * q, z}; };
        Face4(mb, p(A, ri, z0), p(B, ri, z0), p(B, ri, z1), p(A, ri, z1), m, in, SM_PAINT);
        Face4(mb, p(A, ri, z0), p(B, ri, z0), p(B, r, z0), p(A, r, z0), {0, 0, -1}, white, SM_PAINT);
        Face4(mb, p(A, ri, z1), p(B, ri, z1), p(B, r, z1), p(A, r, z1), {0, 0, 1}, white, SM_PAINT);
    }
    for (float a : {mid - ha * 0.5f, mid + ha * 0.5f}) Checker(mb, 0, 0, r + 0.012f, r + 0.012f, a, 3.62f, 4.02f, 2, 2, 0.20f);
    CurvedPatch(mb, mid - ha + 0.02f, 0.012f, z0, r + 0.01f, z1, r + 0.01f, {190, 190, 186, 255}, SM_PAINT);
    CurvedPatch(mb, mid + ha - 0.02f, 0.012f, z0, r + 0.01f, z1, r + 0.01f, {190, 190, 186, 255}, SM_PAINT);
}
// 脱出塔（司令船を覆う覆いと、上の塔）
inline float LasOgive(float z) {
    const float P[][2] = {{-3.45f, 0.86f}, {-3.0f, 1.16f}, {-2.4f, 1.52f}, {-1.8f, 1.83f}, {-1.2f, 2.09f}, {-0.6f, 2.30f}, {0.0f, 2.46f}, {0.5f, 2.555f}, {1.0f, 2.615f}, {1.4f, 2.64f}, {1.84f, 2.64f}};
    for (int i = 0; i < 10; i++) if (z <= P[i + 1][0]) return P[i][1] + (P[i + 1][1] - P[i][1]) * (z - P[i][0]) / (P[i + 1][0] - P[i][0]);
    return 2.64f;
}
inline void OrionLas(ShipMeshBuilder& mb) {
    const Color white = {238, 238, 235, 255}, grey = {196, 198, 200, 255}, dark = {30, 30, 33, 255};
    std::vector<Vector2> og;
    for (int i = 0; i <= 22; i++) { const float z = 1.84f - 5.29f * i / 22; og.push_back({z, LasOgive(z)}); }
    mb.Revolve(0, 0, og, 72, white, SM_PAINT);
    mb.Revolve(0, 0, {{-3.40f, 0.90f}, {-3.46f, 0.85f}, {-4.4f, 0.66f}, {-5.3f, 0.52f}, {-5.7f, 0.457f}}, 48, white, SM_PAINT);
    // 塔: 脱出用モーター、噴射口の管、投棄用モーター、姿勢制御モーター、先端
    mb.Tube({0, 0, -5.68f}, {0, 0, -11.95f}, 0.457f, 40, white, SM_PAINT);
    for (float z : {-5.72f, -6.95f, -8.15f, -9.1f, -11.1f}) mb.Revolve(0, 0, {{z - 0.03f, 0.468f}, {z + 0.03f, 0.468f}}, 40, grey, SM_PAINT);
    mb.Revolve(0, 0, {{-11.94f, 0.457f}, {-12.5f, 0.40f}, {-13.1f, 0.22f}, {-13.34f, 0.10f}, {-13.4f, 0.0f}}, 40, white, SM_PAINT);
    mb.Revolve(0, 0, {{-7.05f, 0.457f}, {-7.18f, 0.54f}, {-7.95f, 0.54f}, {-8.08f, 0.457f}}, 40, white, SM_PAINT);
    for (int k = 0; k < 4; k++) {   // 脱出用モーターの、後ろ外向きの噴射口（根元で折り返す）
        const float a = PI / 4 + PI / 2 * k;
        const Vector3 n = {cosf(a), sinf(a), 0}, d = Vector3Normalize({n.x * 0.42f, n.y * 0.42f, 1});
        const Vector3 o = {n.x * 0.60f, n.y * 0.60f, -7.75f};
        mb.Tube({n.x * 0.42f, n.y * 0.42f, -7.86f}, o, 0.17f, 16, white, SM_PAINT);
        OpenLathe(mb, o, d, {{-0.12f, 0.12f}, {0.0f, 0.17f}, {0.30f, 0.21f}, {0.62f, 0.275f}}, 28, white, SM_PAINT);
        mb.Disc(Vector3Add(o, Vector3Scale(d, 0.35f)), d, 0.215f, 24, dark, SM_PAINT);
        const float b = PI / 2 * k + 0.2f;   // 投棄用モーターの口
        mb.Disc({cosf(b) * 0.462f, sinf(b) * 0.462f, -8.55f}, {cosf(b), sinf(b), 0}, 0.11f, 20, dark, SM_PAINT);
    }
    for (int k = 0; k < 8; k++) {   // 姿勢制御モーターの口 8 個
        const float a = 2 * PI * k / 8;
        mb.Disc({cosf(a) * 0.462f, sinf(a) * 0.462f, -11.55f}, {cosf(a), sinf(a), 0}, 0.065f, 16, dark, SM_PAINT);
    }
    // 覆いの継ぎ目、窓の所の四角い口、下の端の輪と目印
    for (int k = 0; k < 4; k++) {
        const float a = PI / 2 * k + 0.12f;
        for (int i = 0; i < 12; i++) {
            const float z = 1.7f - 5.0f * i / 12, y = z - 5.0f / 12;
            CurvedPatch(mb, a, 0.0045f, z, LasOgive(z) + 0.008f, y, LasOgive(y) + 0.008f, {188, 188, 186, 255}, SM_PAINT, 1);
        }
    }
    auto patch = [&](float a, float ha, float z0, float z1, float lift, Color c) { CurvedPatch(mb, a, ha, z0, LasOgive(z0) + lift, z1, LasOgive(z1) + lift, c, SM_PAINT); };
    patch(-PI / 2, 0.25f, 1.25f, 0.15f, 0.018f, {206, 207, 206, 255});
    patch(-PI / 2, 0.235f, 1.20f, 0.20f, 0.024f, {230, 230, 227, 255});
    mb.Revolve(0, 0, {{1.78f, 2.655f}, {1.86f, 2.655f}}, 72, {120, 120, 122, 255}, SM_PAINT);
    WrapFlag(mb, 0, 0, LasOgive(-1.35f) + 0.05f, -PI / 2, -1.35f, 0.62f);
    for (int e = -1; e <= 1; e += 2) WormLogo(mb, 0, 0, 2.655f, e * PI / 2 + 0.75f, 1.50f, 0.42f, false);
}
// 機械船の後ろのアダプター（上段に残る）、オリオン用アダプター、上段 ICPS（液体水素のタンク、液体酸素のタンク、RL10。
// extended: 噴射口を伸ばした形）
inline void SlsIcps(ShipMeshBuilder& mb, bool extended) {
    const Color white = {232, 232, 229, 255}, metal = {146, 148, 154, 255}, dark = {52, 50, 50, 255}, foil = {188, 188, 190, 255}, rib = {206, 206, 202, 255};
    // アダプター: 機械船の後ろの輪から広がる
    OpenLathe(mb, {0, 0, 3.52f}, {0, 0, 1}, {{0.0f, 2.16f}, {0.20f, 2.24f}, {ART_SAJ_END - 3.52f, 2.62f}, {ART_ESM_END - 3.52f, 2.70f}}, 64, white, SM_PAINT);
    mb.Tube({0, 0, ART_ESM_END}, {0, 0, ART_OSA_END - 0.18f}, 2.72f, 64, white, SM_PAINT);
    mb.Revolve(0, 0, {{ART_OSA_END - 0.18f, 2.72f}, {ART_OSA_END, 2.545f}}, 64, white, SM_PAINT);
    for (float z : {ART_SAJ_END + 0.03f, ART_ESM_END, ART_OSA_END - 0.22f}) mb.Revolve(0, 0, {{z - 0.03f, 2.735f}, {z + 0.03f, 2.735f}}, 64, {170, 172, 174, 255}, SM_PAINT);
    for (int k = 0; k < 3; k++) Checker(mb, 0, 0, 2.732f, 2.732f, 2 * PI / 3 * k + 0.5f, 5.15f, 5.75f, 2, 2, 0.30f);
    // 液体水素のタンク: 白い断熱材の円筒。上下の端は格子の骨、下はひだ
    mb.Tube({0, 0, ART_OSA_END}, {0, 0, 12.0f}, 2.545f, 72, white, SM_PAINT);
    for (int j = 0; j < 5; j++) mb.Revolve(0, 0, {{6.42f + 0.13f * j, 2.556f}, {6.45f + 0.13f * j, 2.556f}}, 72, rib, SM_PAINT);
    for (int k = 0; k < 72; k++) {
        const float a = 2 * PI * k / 72;
        CurvedPatch(mb, a, 0.006f, 6.40f, 2.555f, 6.98f, 2.555f, rib, SM_PAINT, 1);
        CurvedPatch(mb, a, 0.014f, 11.45f, 2.560f, 11.98f, 2.560f, rib, SM_PAINT, 1);
    }
    WrapFlag(mb, 0, 0, 2.558f, -PI / 2, 8.7f, 2.3f);
    CurvedPatch(mb, -PI / 2 + 0.72f, 0.05f, 7.3f, 2.60f, 11.2f, 2.60f, white, SM_PAINT);   // 配管と電線の覆い
    for (int e = -1; e <= 1; e += 2) mb.OBox({cosf(-PI / 2 + 0.72f + 0.05f * e) * 2.57f, sinf(-PI / 2 + 0.72f + 0.05f * e) * 2.57f, 9.25f}, {0.012f, 0, 0}, {0, 0.03f, 0}, {0, 0, 1.95f}, rib, SM_PAINT);
    mb.Revolve(0, 0, {{12.0f, 2.545f}, {12.12f, 2.36f}, {12.28f, 2.2f}, {12.6f, 1.80f}, {12.85f, 1.1f}, {12.95f, 0.0f}}, 56, dark, SM_PAINT);
    // 液体酸素のタンク: 銀色の断熱膜
    std::vector<Vector2> lox;
    for (int i = 0; i <= 6; i++) lox.push_back({13.5f - cosf(PI / 2 * i / 6) * 0.42f, 1.62f * sinf(PI / 2 * i / 6)});
    for (int i = 1; i <= 6; i++) lox.push_back({15.05f + sinf(PI / 2 * i / 6) * 0.45f, 1.62f * std::max(0.0f, cosf(PI / 2 * i / 6))});
    mb.Revolve(0, 0, lox, 48, foil, SM_PAINT);
    for (int k = 0; k < 12; k++) {   // 断熱膜の合わせ目と、タンクをつなぐ骨組み
        const float a = 2 * PI * k / 12, b = a + PI / 12, c = a - PI / 12;
        CurvedPatch(mb, a, 0.012f, 13.5f, 1.632f, 15.05f, 1.632f, {150, 151, 154, 255}, SM_PAINT, 1);
        mb.Strut({cosf(a) * 2.42f, sinf(a) * 2.42f, 12.05f}, {cosf(b) * 1.66f, sinf(b) * 1.66f, 13.55f}, 0.035f, metal, SM_METAL);
        mb.Strut({cosf(a) * 2.42f, sinf(a) * 2.42f, 12.05f}, {cosf(c) * 1.66f, sinf(c) * 1.66f, 13.55f}, 0.035f, metal, SM_METAL);
        mb.Strut({cosf(a) * 1.64f, sinf(a) * 1.64f, 15.0f}, {cosf(b) * 1.42f, sinf(b) * 1.42f, 15.72f}, 0.025f, metal, SM_METAL);
    }
    // 機器の棚と、丸いタンク・箱
    mb.Revolve(0, 0, {{15.70f, 1.0f}, {15.70f, 1.46f}, {15.82f, 1.46f}, {15.82f, 0.9f}}, 40, metal, SM_METAL);
    for (int k = 0; k < 8; k++) {
        const float a = 2 * PI * k / 8 + 0.2f;
        const Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
        if (k % 2) mb.OBox({n.x * 1.52f, n.y * 1.52f, 15.62f}, Vector3Scale(n, 0.14f), Vector3Scale(t, 0.24f), {0, 0, 0.20f}, k % 4 == 1 ? Color{210, 210, 206, 255} : Color{74, 74, 78, 255}, SM_PAINT);
        else {
            std::vector<Vector2> s;
            for (int i = 0; i <= 8; i++) s.push_back({-cosf(PI * i / 8) * 0.30f, 0.30f * std::max(0.0f, sinf(PI * i / 8))});
            mb.Lathe({n.x * 1.42f, n.y * 1.42f, 15.98f}, {0, 0, 1}, s, 18, {176, 160, 118, 255}, SM_PAINT);
        }
    }
    // RL10: 機械の部分と噴射口。伸ばすと、黒い炭素の継ぎ足しが下りる
    mb.Tube({0, 0, 15.4f}, {0, 0, 16.0f}, 0.30f, 20, metal, SM_METAL);
    for (int k = 0; k < 3; k++) {
        const float a = 2 * PI * k / 3 + 0.5f;
        mb.Tube({cosf(a) * 0.36f, sinf(a) * 0.36f, 15.75f}, {cosf(a) * 0.40f, sinf(a) * 0.40f, 16.35f}, 0.13f, 14, k ? metal : Color{190, 186, 176, 255}, SM_METAL);
        mb.Tube({cosf(a + 0.5f) * 0.25f, sinf(a + 0.5f) * 0.25f, 15.8f}, {cosf(a + 0.8f) * 0.50f, sinf(a + 0.8f) * 0.50f, 16.8f}, 0.04f, 8, metal, SM_METAL);
    }
    OpenLathe(mb, {0, 0, 16.0f}, {0, 0, 1}, {{0.0f, 0.14f}, {0.15f, 0.20f}, {0.5f, 0.42f}, {1.0f, 0.61f}, {1.4f, 0.71f}}, 48, {138, 128, 118, 255}, SM_METAL);
    for (int j = 0; j < 4; j++) mb.Revolve(0, 0, {{16.55f + 0.24f * j, 0.47f + 0.075f * j}, {16.59f + 0.24f * j, 0.48f + 0.075f * j}}, 40, metal, SM_METAL);
    if (extended) {
        OpenLathe(mb, {0, 0, 17.38f}, {0, 0, 1}, {{0.0f, 0.715f}, {0.7f, 0.85f}, {1.5f, 0.97f}, {2.52f, 1.07f}}, 56, {58, 58, 61, 255}, SM_PAINT);
        for (int k = 0; k < 3; k++) mb.Strut({cosf(2.1f * k) * 0.80f, sinf(2.1f * k) * 0.80f, 15.9f}, {cosf(2.1f * k) * 0.80f, sinf(2.1f * k) * 0.80f, 17.6f}, 0.025f, metal, SM_METAL);
    }
}
// 段間アダプターと中央の段（オレンジの断熱材、4 基の RS-25）
inline void SlsCore(ShipMeshBuilder& mb) {
    const Color white = {236, 236, 232, 255}, orange = {190, 102, 40, 255}, band = {218, 150, 70, 255}, dark = {40, 40, 44, 255}, rib = {176, 92, 36, 255};
    const float R = 4.205f, zF = 23.47f, zI = 34.45f, zL = 41.09f, zE = 74.1f, zB = 79.4f;   // 前のスカート、酸素のタンク、段の間、水素のタンク、エンジン部の境
    // 段間アダプター: 円錐。縦の継ぎ目、点検口、下の端の輪
    mb.Revolve(0, 0, {{ART_LVSA_TOP, 2.56f}, {ART_LVSA_TOP + 0.35f, 2.60f}, {ART_CORE_TOP - 0.5f, R - 0.03f}, {ART_CORE_TOP, R}}, 80, {204, 120, 48, 255}, SM_PAINT);
    auto cone = [&](float z) { return 2.60f + (R - 0.03f - 2.60f) * (z - 12.25f) / 7.55f; };
    for (int k = 0; k < 8; k++) CurvedPatch(mb, 2 * PI * k / 8 + 0.2f, 0.012f, 12.3f, cone(12.3f) + 0.012f, 19.75f, cone(19.75f) + 0.012f, band, SM_PAINT, 1);
    mb.Revolve(0, 0, {{ART_LVSA_TOP - 0.02f, 2.58f}, {ART_LVSA_TOP + 0.16f, 2.60f}}, 80, white, SM_PAINT);
    for (int k = 0; k < 2; k++)
        for (int j = 0; j < 2; j++) {
            const float a = PI * k - 1.15f + 0.5f * j, z = j ? 17.9f : 13.8f, r = cone(z) + 0.035f;
            const Vector3 n = Vector3Normalize({cosf(a), sinf(a), -0.21f});
            mb.Disc({cosf(a) * r, sinf(a) * r, z}, n, 0.47f, 28, band, SM_PAINT);
            mb.Disc({cosf(a) * (r + 0.012f), sinf(a) * (r + 0.012f), z}, n, 0.36f, 28, {120, 122, 124, 255}, SM_PAINT);
        }
    // タンクの部分と、境の明るい帯（吹き付け直した断熱材）
    mb.Tube({0, 0, ART_CORE_TOP}, {0, 0, zE}, R, 96, orange, SM_PAINT);
    auto ring = [&](float z0, float z1, float lift, Color c) { mb.Revolve(0, 0, {{z0, R + 0.002f}, {z0 + 0.03f, R + lift}, {z1 - 0.03f, R + lift}, {z1, R + 0.002f}}, 96, c, SM_PAINT); };
    ring(ART_CORE_TOP - 0.35f, ART_CORE_TOP + 0.35f, 0.05f, band);
    ring(zF - 0.35f, zF + 0.35f, 0.04f, band);
    ring(zI - 0.4f, zI + 0.4f, 0.04f, band);
    ring(zL - 0.4f, zL + 0.4f, 0.04f, band);
    ring(zE - 0.5f, zE + 0.35f, 0.04f, band);
    for (int k = 0; k < 96; k++) CurvedPatch(mb, 2 * PI * (k + 0.5f) / 96, 0.012f, zI + 0.45f, R + 0.02f, zL - 0.45f, R + 0.02f, rib, SM_PAINT, 1);   // 段の間の部分のひだ
    for (int j = 1; j < 5; j++) mb.Revolve(0, 0, {{zL + 6.6f * j - 0.04f, R + 0.006f}, {zL + 6.6f * j + 0.04f, R + 0.006f}}, 96, {182, 96, 38, 255}, SM_PAINT);   // 筒の継ぎ目
    // 目印: 前のスカートの市松と白い四角、通気口の丸、段の間の白い板
    for (int k = 0; k < 4; k++) {
        const float a = PI / 4 + PI / 2 * k;
        Checker(mb, 0, 0, R + 0.02f, R + 0.02f, a - 0.22f, 21.35f, 22.25f, 2, 2, 0.45f);
        CurvedPatch(mb, a + 0.05f, 0.10f, 21.35f, R + 0.03f, 22.2f, R + 0.03f, white, SM_PAINT);
        CurvedPatch(mb, a + 0.1f, 0.08f, 39.2f, R + 0.03f, 39.9f, R + 0.03f, white, SM_PAINT);
        Checker(mb, 0, 0, R + 0.02f, R + 0.02f, a + 0.05f, 57.6f, 58.5f, 2, 2, 0.45f);
    }
    for (int k = 0; k < 2; k++)
        for (int j = -1; j <= 1; j++) {
            const float a = PI * k - PI / 2 + 0.17f * j - 0.55f;
            mb.Disc({cosf(a) * (R + 0.02f), sinf(a) * (R + 0.02f), 33.0f}, {cosf(a), sinf(a), 0}, 0.27f, 24, band, SM_PAINT);
            mb.Disc({cosf(a) * (R + 0.03f), sinf(a) * (R + 0.03f), 33.0f}, {cosf(a), sinf(a), 0}, 0.19f, 24, {238, 226, 200, 255}, SM_PAINT);
        }
    // 液体酸素の管 2 本（前の端は白い覆い）と、電線の覆い
    for (int e = -1; e <= 1; e += 2) {
        const float x = 0, y = (R + 0.34f) * e;
        mb.Tube({x, y, 38.9f}, {x, y, 77.6f}, 0.235f, 24, band, SM_PAINT);
        mb.Revolve(x, y, {{37.0f, 0.0f}, {37.15f, 0.16f}, {37.6f, 0.31f}, {38.3f, 0.38f}, {39.0f, 0.36f}, {39.15f, 0.24f}}, 28, white, SM_PAINT);
        mb.OBox({x, (R + 0.12f) * e, 38.3f}, {0.30f, 0, 0}, {0, 0.16f, 0}, {0, 0, 0.75f}, white, SM_PAINT);
        for (int j = 0; j < 12; j++) mb.OBox({x, (R + 0.14f) * e, 42.6f + 2.9f * j}, {0.30f, 0, 0}, {0, 0.20f, 0}, {0, 0, 0.09f}, orange, SM_PAINT);
        mb.Tube({x, y, 77.55f}, {x, (R - 0.35f) * e, 78.6f}, 0.235f, 20, white, SM_PAINT);
        const float a = PI / 2 * e + 0.33f;
        CurvedPatch(mb, a, 0.045f, ART_CORE_TOP + 1.0f, R + 0.09f, zE + 1, R + 0.09f, rib, SM_PAINT);
        for (int s = -1; s <= 1; s += 2) mb.OBox({cosf(a + 0.045f * s) * (R + 0.04f), sinf(a + 0.045f * s) * (R + 0.04f), (ART_CORE_TOP + zE) / 2 + 1}, {0.03f, 0, 0}, {0, 0.05f, 0}, {0, 0, (zE - ART_CORE_TOP) / 2}, rib, SM_PAINT);
    }
    // エンジン部: 白い円筒と、4 つのエンジンの覆い、底の板
    mb.Revolve(0, 0, {{zE + 0.3f, R + 0.02f}, {zB, R + 0.02f}, {zB + 0.75f, R - 0.12f}, {zB + 1.45f, R - 0.55f}}, 96, white, SM_PAINT);
    mb.Revolve(0, 0, {{zE + 0.3f, R + 0.03f}, {zE + 1.6f, R + 0.03f}}, 96, {226, 196, 140, 255}, SM_PAINT);
    mb.Disc({0, 0, zB + 1.44f}, {0, 0, 1}, R - 0.55f, 72, {172, 170, 148, 255}, SM_PAINT);
    for (int k = 0; k < 4; k++) {
        const float x = k == 0 || k == 3 ? ART_RS25 : -ART_RS25, y = k < 2 ? ART_RS25 : -ART_RS25, a = atan2f(y, x);
        mb.Revolve(x, y, {{zB - 0.2f, 1.02f}, {zB + 0.5f, 1.30f}, {zB + 1.6f, 1.32f}, {zB + 1.7f, 1.24f}, {zB + 1.7f, 0.7f}}, 40, white, SM_PAINT);
        Checker(mb, 0, 0, R + 0.035f, R + 0.035f, a + 0.45f, 76.6f, 77.5f, 2, 2, 0.45f);
        // RS-25: 機械の部分、噴射口（輪の補強と、黒い断熱の覆い）
        mb.Tube({x, y, zB + 1.5f}, {x, y, zB + 2.25f}, 0.62f, 28, dark, SM_PAINT);
        const std::vector<Vector2> bell = {{0.0f, 0.34f}, {0.25f, 0.50f}, {0.7f, 0.70f}, {1.3f, 0.88f}, {2.1f, 1.04f}, {2.9f, 1.12f}, {ART_CORE_END - zB - 2.0f, ART_RS25_R}};
        OpenLathe(mb, {x, y, zB + 2.0f}, {0, 0, 1}, bell, 48, {74, 74, 78, 255}, SM_METAL);
        auto rb = [&](float d) { for (size_t i = 0; i + 1 < bell.size(); i++) if (d <= bell[i + 1].x) return bell[i].y + (bell[i + 1].y - bell[i].y) * (d - bell[i].x) / (bell[i + 1].x - bell[i].x); return ART_RS25_R; };
        for (int j = 0; j < 9; j++) {
            const float d = 0.45f + 0.36f * j;
            mb.Revolve(x, y, {{zB + 2.0f + d, rb(d) + 0.005f}, {zB + 2.02f + d, rb(d) + 0.035f}, {zB + 2.08f + d, rb(d) + 0.035f}, {zB + 2.10f + d, rb(d) + 0.005f}}, 40, {112, 112, 116, 255}, SM_METAL);
        }
    }
}
// 固体ロケット 1 本（x の正の側。sx = -1 で反対側）
inline void SlsSrb(ShipMeshBuilder& mb, float sx) {
    const Color white = {238, 238, 234, 255}, black = {34, 34, 36, 255}, grey = {200, 200, 197, 255}, bell = {70, 68, 66, 255};
    const float x = ART_SRB_X * sx, R = 1.855f, in = sx > 0 ? PI : 0;   // in: 中央の段の側
    auto ring = [&](float z, float h, float lift, Color c) { mb.Revolve(x, 0, {{z - h, R + 0.002f}, {z - h, R + lift}, {z + h, R + lift}, {z + h, R + 0.002f}}, 56, c, SM_PAINT); };
    // 先端の覆い、円錐、前のスカート
    mb.Revolve(x, 0, {{31.0f, 0.0f}, {31.06f, 0.16f}, {31.25f, 0.33f}, {31.75f, 0.60f}, {32.7f, 0.95f}, {35.75f, R}}, 56, white, SM_PAINT);
    mb.Revolve(x, 0, {{32.68f, 0.955f}, {32.76f, 0.985f}}, 48, grey, SM_PAINT);
    mb.Tube({x, 0, 35.75f}, {x, 0, 80.6f}, R, 56, white, SM_PAINT);
    ring(35.82f, 0.07f, 0.02f, black);
    ring(39.0f, 0.05f, 0.02f, grey);
    // モーターの 5 つの筒と、その間のつなぎ（黒い線）、後ろの筒の補強の輪
    for (int s = 0; s < 5; s++) {
        const float z = 39.0f + 8.25f * s;
        if (s) { ring(z, 0.13f, 0.03f, white); ring(z + 0.17f, 0.045f, 0.022f, black); }
        ring(z + 4.1f, 0.045f, 0.02f, black);
    }
    for (int j = 0; j < 3; j++) ring(77.4f + 0.85f * j, 0.07f, 0.09f, white);
    ring(75.7f, 0.22f, 0.13f, white);   // 後ろの支柱の付く輪
    // 後ろのスカートと、発射台の支えの 4 つの足、噴射口
    OpenLathe(mb, {x, 0, 80.55f}, {0, 0, 1}, {{0.0f, R}, {0.35f, R + 0.05f}, {3.0f, 2.62f}, {3.3f, 2.69f}}, 56, white, SM_PAINT);
    for (int j = 0; j < 2; j++) mb.Revolve(x, 0, {{81.6f + j, 2.10f + 0.215f * j}, {81.68f + j, 2.16f + 0.215f * j}, {81.76f + j, 2.13f + 0.215f * j}}, 56, white, SM_PAINT);
    for (int k = 0; k < 4; k++) {
        const float a = PI / 4 + PI / 2 * k;
        const Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
        mb.OBox({x + n.x * 2.62f, n.y * 2.62f, 83.2f}, Vector3Scale(n, 0.17f), Vector3Scale(t, 0.30f), {0, 0, 0.65f}, white, SM_PAINT);
        // 切り離し用モーター（前の円錐と、後ろのスカートに 4 つずつ）
        const float b = PI + in + 0.12f * (k - 1.5f);
        const Vector3 m = {cosf(b), sinf(b), 0};
        mb.Disc({x + m.x * 1.62f, m.y * 1.62f, 34.9f}, Vector3Normalize({m.x, m.y, -0.3f}), 0.085f, 14, black, SM_PAINT);
        mb.Tube({x + m.x * 2.38f, m.y * 2.38f, 81.9f}, {x + m.x * 2.45f, m.y * 2.45f, 82.9f}, 0.13f, 14, grey, SM_PAINT);
    }
    OpenLathe(mb, {x, 0, 82.6f}, {0, 0, 1}, {{0.0f, 1.05f}, {0.6f, 1.38f}, {1.4f, 1.68f}, {ART_CORE_END - 82.6f, 1.90f}}, 56, {214, 213, 206, 255}, SM_PAINT);
    mb.Disc({x, 0, 82.9f}, {0, 0, 1}, 1.2f, 40, bell, SM_PAINT);
    // 電線の覆い（外側）、前と後ろの支え
    const float t0 = in + PI * 0.62f;
    const size_t f = mb.Count();
    CurvedPatch(mb, t0, 0.075f, 36.6f, R + 0.09f, 80.4f, R + 0.09f, white, SM_PAINT);
    mb.Shift(f, {x, 0, 0});
    for (int e = -1; e <= 1; e += 2) mb.OBox({x + cosf(t0 + 0.075f * e) * (R + 0.04f), sinf(t0 + 0.075f * e) * (R + 0.04f), 58.5f}, {0.03f, 0, 0}, {0, 0.05f, 0}, {0, 0, 21.9f}, grey, SM_PAINT);
    mb.OBox({x - (R + 0.14f) * sx, 0, 37.9f}, {0.20f, 0, 0}, {0, 0.24f, 0}, {0, 0, 0.32f}, grey, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) {
        mb.Tube({x - 1.45f * sx, 1.28f * e, 75.7f}, {x - 2.9f * sx, 2.35f * e, 75.7f}, 0.11f, 12, white, SM_PAINT);
        mb.Tube({x - 1.1f * sx, 1.62f * e, 75.7f}, {x - 2.75f * sx, 2.45f * e, 74.9f}, 0.08f, 12, white, SM_PAINT);
    }
    // 目印: 市松の帯、四角、赤い NASA の文字（外側に縦書き）
    for (int k = 0; k < 2; k++) {
        const float a = in + PI + (k ? -1.15f : 1.15f);
        for (float z : {41.0f, 57.5f, 73.6f}) Checker(mb, x, 0, R + 0.03f, R + 0.03f, a, z, z + 0.62f, 8, 2, 0.31f, k);
        Checker(mb, x, 0, 2.30f, 2.53f, a, 82.15f, 83.05f, 2, 2, 0.5f, k);
        Checker(mb, x, 0, R + 0.03f, R + 0.03f, a, 37.0f, 37.9f, 2, 2, 0.45f, k);
    }
    WormLogo(mb, x, 0, R + 0.03f, in + PI, 63.0f, 2.1f, true);
}
// アポロの司令船のパラシュート: ドローグ 2 つ（直径 16.5 ft = 5.0 m の円錐形リボン）か、主パラシュート 3 つ（直径 83.3 ft = 25.4 m、68 枚の布）。
// tip はドッキングの輪の z。開いた形の半径 9.3 m・傾き、吊りひもの長さは写真からの目安。skip の番号は描かず、only があればその番号だけ描く。
// squeeze は横（x・y）の倍率（しぼんだパラシュート）
static const float APOLLO_CM_TIP = 1.5f - 2.70f;   // ApolloCM(mb, 1.5f) の上の端
static const int APOLLO_CHUTE_FAILED = 1;          // 15 号でしぼんだ主パラシュートの番号（どれだったかは描き分けない）
static const float APOLLO_CHUTE_SQUEEZE = 0.15f;   // しぼんだ主パラシュートの横の倍率（推定）
inline void ApolloChutes(ShipMeshBuilder& mb, float tip, bool mains, int skip = -1, int only = -1, float squeeze = 1) {
    const Color og = {222, 98, 44, 255}, wh = {240, 238, 230, 255}, line = {212, 208, 194, 255};
    const int n = mains ? 3 : 2, N = mains ? 68 : 24, M = mains ? 10 : 8;
    const float R = mains ? 9.3f : 1.9f, H = mains ? 6.4f : 1.5f, L = mains ? 35.0f : 16.0f, tilt = mains ? 0.305f : 0.125f, conf = tip - (mains ? 2.6f : 1.2f);
    const size_t first = mb.Count();
    for (int i = 0; i < n; i++) {
        if (i == skip || (only >= 0 && i != only)) continue;
        const float az = 2 * PI * i / n + 0.3f;
        const Vector3 ax = {cosf(az) * sinf(tilt), sinf(az) * sinf(tilt), -cosf(tilt)}, u = {-sinf(az), cosf(az), 0}, v = Vector3CrossProduct(ax, u), o = {0, 0, conf};
        auto pt = [&](float a, float r, float h) { return Vector3Add(o, Vector3Add(Vector3Scale(ax, h), Vector3Add(Vector3Scale(u, cosf(a) * r), Vector3Scale(v, sinf(a) * r)))); };
        // 中心から縁へ: 上は平たく、縁は少しすぼまる
        auto prof = [&](float s) { const float w = s * PI / 2 * 1.10f; return Vector2{R * sinf(w) / 1.0f, L + H * (cosf(w) + 0.156f) / 1.156f}; };
        for (int g = 0; g < N; g++) {
            const Color c = mains ? (g % 2 ? wh : og) : (g % 2 ? wh : Color{226, 222, 210, 255});
            for (int k = 0; k < M; k++) {
                if (mains && k == 4) continue;   // 布の無い輪
                const float s0 = 0.035f + 0.965f * k / M, s1 = 0.035f + 0.965f * (k + (mains ? 1.0f : 0.72f)) / M;
                const Vector2 p = prof(s0), q = prof(s1);
                std::vector<std::vector<Vector3>> P(2);
                for (int j = 0; j < 3; j++) {
                    const float a = 2 * PI * (g + 0.5f * j) / N, b = j == 1 ? 1.022f : 1;
                    P[0].push_back(pt(a, p.x * b, p.y));
                    P[1].push_back(pt(a, q.x * b * (mains ? 1.006f : 1), q.y));
                }
                mb.Grid(P, false, std::vector<std::vector<Color>>(2, std::vector<Color>(3, c)), SM_PAINT);
            }
            const float a = 2 * PI * g / N;
            const Vector2 r0 = prof(1), g0 = prof(0.035f + 0.965f * 0.4f), g1 = prof(0.035f + 0.965f * 0.5f);
            if (mains) mb.Strut(pt(a, g0.x, g0.y), pt(a, g1.x, g1.y), 0.010f, line, SM_PAINT);
            mb.Strut(pt(a, r0.x, r0.y), pt(a, 0.10f, 5.0f), mains ? 0.011f : 0.009f, line, SM_PAINT);
        }
        mb.Tube({0, 0, tip + 0.3f}, pt(0, 0.0f, 5.0f), 0.030f, 10, line, SM_PAINT);
        if (mains) {   // 主パラシュートを引き出した小さなパラシュート（直径 7.2 ft、58 ft 上）
            const float h = L + H, s = squeeze < 1 ? 5.0f : 17.0f;
            mb.Tube(pt(0, 0, h), pt(0, 0, h + s), 0.014f, 6, line, SM_PAINT);
            mb.Dish(pt(0, 0, h + s), Vector3Negate(ax), 0.75f, 0.45f, wh, SM_PAINT);
        }
    }
    if (squeeze < 1) mb.ScaleXY(first, squeeze);
}
// オリオンのパラシュート: ドローグ 2 つ（直径 7.0 m = 23 ft）、主パラシュート 3 つ（直径 35.4 m = 116 ft、布 80 枚）。Orion Reference Guide。
// 開いた形の直径（約 26 m）、ひものまとまる所（司令船の上 約 21 m）、赤と白の並びは着水の写真から
const float ORION_CHUTE_TIP = -3.05f;
inline void OrionChutes(ShipMeshBuilder& mb, bool mains) {
    const Color red = {214, 50, 38, 255}, wh = {228, 228, 232, 255}, line = {206, 204, 196, 255};
    const int n = mains ? 3 : 2, N = mains ? 80 : 24, M = mains ? 13 : 7;
    const float R = mains ? 13.0f : 2.7f, H = mains ? 8.6f : 2.0f, L = mains ? 67.0f : 27.0f, tilt = mains ? 0.215f : 0.13f, C = mains ? 21.0f : 9.0f;
    for (int i = 0; i < n; i++) {
        const float az = 2 * PI * i / n + 0.3f;
        const Vector3 ax = {cosf(az) * sinf(tilt), sinf(az) * sinf(tilt), -cosf(tilt)}, u = {-sinf(az), cosf(az), 0}, v = Vector3CrossProduct(ax, u), o = {0, 0, ORION_CHUTE_TIP};
        auto pt = [&](float a, float r, float h) { return Vector3Add(o, Vector3Add(Vector3Scale(ax, h), Vector3Add(Vector3Scale(u, cosf(a) * r), Vector3Scale(v, sinf(a) * r)))); };
        auto prof = [&](float s) { const float w = s * PI / 2 * 1.12f; return Vector2{R * sinf(w), L + H * (cosf(w) + 0.187f) / 1.187f}; };
        for (int g = 0; g < N; g++) {
            const int sec = g * 20 / N;
            for (int k = 0; k < M; k++) {
                const float s0 = 0.04f + 0.96f * k / M, s1 = 0.04f + 0.96f * (k + (mains ? 0.97f : 0.75f)) / M;
                if (mains && k == M - 3 && g % 8 == 3) continue;    // 布の無い窓
                if (mains && k == 3 && g % 2) { if (g % 4 == 1) continue; }
                const bool swap = i > 0 && k > 6 && (sec * 7 + k * 3 + i * 5) % 6 == 0;   // 布を入れ替えた所（並びは目安）
                const Color c = !mains ? (g % 2 ? wh : Color{216, 214, 206, 255}) : ((sec % 2 == 0) != swap ? red : wh);
                const Vector2 p = prof(s0), q = prof(s1);
                std::vector<std::vector<Vector3>> P(2);
                for (int j = 0; j < 3; j++) {
                    const float a = 2 * PI * (g + 0.5f * j) / N, b = j == 1 ? 1.018f : 1;
                    P[0].push_back(pt(a, p.x * b, p.y));
                    P[1].push_back(pt(a, q.x * b * 1.004f, q.y));
                }
                mb.Grid(P, false, std::vector<std::vector<Color>>(2, std::vector<Color>(3, c)), SM_PAINT);
            }
            if (mains && g % 2) continue;   // ひもは 1 本おきに描く
            const float a = 2 * PI * g / N;
            const Vector2 r0 = prof(1);
            mb.Strut(pt(a, r0.x, r0.y), pt(a, 0.12f, C), mains ? 0.014f : 0.010f, line, SM_PAINT);
        }
        for (int j = 0; j < 4; j++) {   // まとまったひも
            const float b = PI / 2 * j;
            mb.Strut(pt(b, 0.10f, C), {cosf(az) * 0.5f + cosf(b) * 0.06f, sinf(az) * 0.5f + sinf(b) * 0.06f, ORION_CHUTE_TIP + 0.05f}, mains ? 0.03f : 0.02f, line, SM_PAINT);
        }
    }
}

// H3 ロケット 10 号機（H3-24L）: JAXA の打上げ計画書の主要諸元（全長 約 63 m、第 1 段 約 37 m・外径 約 5.2 m、SRB-3 約 15 m・
// 外径 約 2.5 m、第 2 段 約 12 m・外径 約 5.2 m、ロングフェアリング 約 16.4 m・外径 約 5.2 m、LE-9 2 基）。段の境の高さ、SRB-3 と
// 機体の間隔、配管・骨組み・日の丸と字の位置と色は JAXA の H3 の図（ショートフェアリングの全体図）から。MMX の中心の高さ（機体の底から
// 50.3 m）、4 本の SRB-3 の付く向き（45° ずつずらした 4 か所）、エンジンの細部とフェアリングの字は推定。
// 座標: 原点は MMX の中心、+Z が機体の底の向き。H3Z(高さ) は機体の底から測った高さの z
const float H3_Z0 = 50.3f;
inline float H3Z(float h) { return H3_Z0 - h; }
const float H3_SRB_R = 4.20f;   // SRB-3 の中心の、機体の中心からの距離
const float H3_SEP = 44.0f, H3_FAIR = 46.8f;       // 第 1 段（段間部の上の端）と第 2 段の境、フェアリングの下の端
const float H3_LE5_EXIT = 37.2f, H3_LE5_R = 0.82f; // LE-5B-3 の噴射口の高さと半径
const Color H3_FOAM = {236, 202, 134, 255}, H3_RIB = {206, 206, 150, 255}, H3_RING = {186, 134, 84, 255}, H3_WHITE = {238, 238, 234, 255};
// 縦のひだのある円筒の部分
inline void H3Ribbed(ShipMeshBuilder& mb, float h0, float h1, int n) {
    const float R = 2.6f;
    OpenLathe(mb, {0, 0, H3Z(h0)}, {0, 0, -1}, {{0, R}, {h1 - h0, R}}, 72, H3_RIB, SM_PAINT);
    for (int k = 0; k < n; k++) CurvedPatch(mb, 2 * PI * k / n, PI / n * 0.42f, H3Z(h0 + 0.06f), R + 0.035f, H3Z(h1 - 0.06f), R + 0.035f, {222, 222, 168, 255}, SM_PAINT, 1);
}
inline void H3Ring(ShipMeshBuilder& mb, float h, float hh, Color c) { mb.Revolve(0, 0, {{H3Z(h - hh), 2.602f}, {H3Z(h - hh), 2.65f}, {H3Z(h + hh), 2.65f}, {H3Z(h + hh), 2.602f}}, 72, c, SM_PAINT); }
inline void H3Stage1(ShipMeshBuilder& mb) {
    const Color dark = {52, 52, 56, 255}, metal = {146, 148, 154, 255}, black = {28, 28, 30, 255};
    const float R = 2.6f, lox0 = 29.1f, lox1 = 35.9f, lh0 = 6.1f, lh1 = 26.6f;
    // エンジン部、水素のタンク、タンクの間、酸素のタンク、段間部
    H3Ribbed(mb, 1.95f, lh0, 72);
    mb.Tube({0, 0, H3Z(lh0)}, {0, 0, H3Z(lh1)}, R, 72, H3_FOAM, SM_PAINT);
    H3Ribbed(mb, lh1, lox0, 108);
    mb.Tube({0, 0, H3Z(lox0)}, {0, 0, H3Z(lox1)}, R, 72, H3_FOAM, SM_PAINT);
    H3Ribbed(mb, lox1, H3_SEP, 60);
    for (float h : {lh0, lh1 - 0.15f}) H3Ring(mb, h, 0.08f, H3_RING);
    for (float h : {lox0, lox1, H3_SEP - 0.08f, 39.9f}) H3Ring(mb, h, 0.05f, {214, 206, 150, 255});
    for (int j = 1; j < 6; j++) mb.Revolve(0, 0, {{H3Z(lh0 + 3.4f * j - 0.03f), R + 0.004f}, {H3Z(lh0 + 3.4f * j + 0.03f), R + 0.004f}}, 72, {226, 190, 120, 255}, SM_PAINT);
    mb.Revolve(0, 0, {{H3Z(lox1 - 0.1f), R - 0.06f}, {H3Z(36.7f), 1.9f}, {H3Z(37.0f), 0.9f}, {H3Z(37.05f), 0}}, 40, {200, 176, 120, 255}, SM_PAINT);   // 酸素のタンクの上の面（段間部の中）
    // 日の丸と字（向かい合う 2 面。片面は JAPAN、もう片面は NIPPON）
    for (int e = 0; e < 2; e++) {
        const float a = PI / 2 + PI * e;
        CurvedPatch(mb, a, 0.88f / R, H3Z(24.65f), R + 0.012f, H3Z(25.85f), R + 0.012f, {246, 246, 244, 255}, SM_PAINT);
        std::vector<Vector3> d;
        for (int k = 0; k < 28; k++) { const float b = 2 * PI * k / 28, t = a + cosf(b) * 0.36f / R; d.push_back({cosf(t) * (R + 0.02f), sinf(t) * (R + 0.02f), H3Z(25.25f + sinf(b) * 0.36f)}); }
        for (int k = 1; k < 27; k++) mb.Face(d[0], d[k], d[k + 1], {cosf(a), sinf(a), 0}, {188, 0, 45, 255}, SM_PAINT);
        StackText(mb, 0, 0, R + 0.015f, a, H3Z(23.55f), 1.0f, e ? 1.62f : 1.91f, e ? "NIPPON" : "JAPAN", black, 0.13f);
        CurvedPatch(mb, a, 0.25f, H3Z(11.5f), R + 0.02f, H3Z(12.8f), R + 0.02f, H3_WHITE, SM_PAINT);
        CurvedPatch(mb, a + 0.55f, 0.09f, H3Z(27.6f), R + 0.05f, H3Z(28.2f), R + 0.05f, H3_WHITE, SM_PAINT);
        // 液体酸素の管（断熱材は銀色）と、電線の覆い
        const float ap = a - 0.90f, at = a - 1.02f, q = R + 0.17f;
        mb.Tube({cosf(ap) * q, sinf(ap) * q, H3Z(5.0f)}, {cosf(ap) * q, sinf(ap) * q, H3Z(27.5f)}, 0.10f, 14, {176, 178, 184, 255}, SM_METAL);
        mb.Tube({cosf(ap) * q, sinf(ap) * q, H3Z(27.45f)}, {cosf(ap) * (R - 0.05f), sinf(ap) * (R - 0.05f), H3Z(27.85f)}, 0.10f, 14, H3_WHITE, SM_PAINT);
        for (int j = 0; j < 8; j++) mb.OBox({cosf(ap) * (R + 0.09f), sinf(ap) * (R + 0.09f), H3Z(5.6f + 3.0f * j)}, {0.16f, 0, 0}, {0, 0.16f, 0}, {0, 0, 0.08f}, H3_WHITE, SM_PAINT);
        CurvedPatch(mb, at, 0.045f, H3Z(4.0f), R + 0.10f, H3Z(36.7f), R + 0.10f, {216, 214, 160, 255}, SM_PAINT);
        for (int s = -1; s <= 1; s += 2) mb.OBox({cosf(at + 0.045f * s) * (R + 0.04f), sinf(at + 0.045f * s) * (R + 0.04f), H3Z(20.35f)}, {0.03f, 0, 0}, {0, 0.03f, 0}, {0, 0, 16.35f}, {196, 192, 140, 255}, SM_PAINT);
    }
    // 底の板と LE-9 2 基
    mb.Disc({0, 0, H3Z(1.98f)}, {0, 0, 1}, R - 0.01f, 56, {198, 198, 194, 255}, SM_PAINT);
    for (int k = 0; k < 2; k++) {
        const float x = k ? 1.3f : -1.3f;
        mb.Revolve(x, 0, {{H3Z(2.0f), 0.98f}, {H3Z(1.75f), 0.86f}, {H3Z(1.65f), 0.5f}}, 32, {186, 188, 190, 255}, SM_PAINT);
        OpenLathe(mb, {x, 0, H3Z(2.6f)}, {0, 0, 1}, {{0, 0.32f}, {0.4f, 0.50f}, {1.1f, 0.72f}, {1.9f, 0.87f}, {2.6f, 0.93f}}, 40, {92, 90, 90, 255}, SM_METAL);
        for (float h : {1.35f, 1.0f, 0.65f, 0.3f, 0.03f}) { const float r = h > 0.7f ? 0.72f + (0.87f - 0.72f) * (1.5f - h) / 0.8f : 0.87f + 0.06f * (0.7f - h) / 0.7f; mb.Revolve(x, 0, {{H3Z(h + 0.03f), r}, {H3Z(h), r + 0.03f}, {H3Z(h - 0.03f), r + 0.008f}}, 36, metal, SM_METAL); }
        mb.Disc({x, 0, H3Z(1.4f)}, {0, 0, 1}, 0.60f, 28, dark, SM_PAINT);
    }
}
inline void H3Stage2(ShipMeshBuilder& mb) {
    const Color grey = {150, 152, 158, 255}, black = {40, 40, 44, 255}, foil = {190, 170, 112, 255};
    const float R = 2.6f;
    // 水素のタンク（外から見える部分）と、上下の輪
    mb.Tube({0, 0, H3Z(H3_SEP)}, {0, 0, H3Z(H3_FAIR)}, R, 72, H3_FOAM, SM_PAINT);
    for (float h : {44.42f, 46.3f}) H3Ring(mb, h, 0.07f, H3_RING);
    mb.Revolve(0, 0, {{H3Z(44.35f), R + 0.012f}, {H3Z(H3_SEP), R + 0.012f}}, 72, H3_RIB, SM_PAINT);
    mb.Revolve(0, 0, {{H3Z(H3_FAIR), R + 0.012f}, {H3Z(46.37f), R + 0.012f}}, 72, H3_RIB, SM_PAINT);
    for (int k = 0; k < 10; k++) { const float a = 2 * PI * k / 10; mb.OBox({cosf(a) * (R + 0.02f), sinf(a) * (R + 0.02f), H3Z(46.6f)}, {cosf(a) * 0.05f, sinf(a) * 0.05f, 0}, {-sinf(a) * 0.14f, cosf(a) * 0.14f, 0}, {0, 0, 0.12f}, {170, 200, 130, 255}, SM_PAINT); }
    CurvedPatch(mb, PI / 2 + 0.95f, 0.05f, H3Z(44.2f), R + 0.10f, H3Z(46.6f), R + 0.10f, H3_WHITE, SM_PAINT);
    // 下: タンクの底、骨組み、酸素のタンク、機器、LE-5B-3
    mb.Revolve(0, 0, {{H3Z(H3_SEP), R}, {H3Z(H3_SEP - 0.05f), R - 0.12f}, {H3Z(43.4f), 2.2f}, {H3Z(43.0f), 1.4f}, {H3Z(42.85f), 0}}, 48, {214, 186, 126, 255}, SM_PAINT);
    std::vector<Vector2> lox;
    for (int i = 0; i <= 12; i++) lox.push_back({H3Z(41.85f + cosf(PI * i / 12) * 1.05f), std::max(0.0f, 1.75f * sinf(PI * i / 12))});
    mb.Revolve(0, 0, lox, 40, foil, SM_PAINT);
    for (int k = 0; k < 12; k++) {
        const float a = 2 * PI * k / 12, b = a + PI / 12, c = a - PI / 12;
        mb.Strut({cosf(a) * 2.45f, sinf(a) * 2.45f, H3Z(43.9f)}, {cosf(b) * 1.78f, sinf(b) * 1.78f, H3Z(41.85f)}, 0.035f, black, SM_PAINT);
        mb.Strut({cosf(a) * 2.45f, sinf(a) * 2.45f, H3Z(43.9f)}, {cosf(c) * 1.78f, sinf(c) * 1.78f, H3Z(41.85f)}, 0.035f, black, SM_PAINT);
        if (k % 2 == 0) mb.Strut({cosf(a) * 1.45f, sinf(a) * 1.45f, H3Z(41.3f)}, {cosf(a) * 0.3f, sinf(a) * 0.3f, H3Z(40.3f)}, 0.04f, black, SM_PAINT);
        else mb.OBox({cosf(a) * 1.5f, sinf(a) * 1.5f, H3Z(41.0f)}, {cosf(a) * 0.12f, sinf(a) * 0.12f, 0}, {-sinf(a) * 0.22f, cosf(a) * 0.22f, 0}, {0, 0, 0.2f}, k % 4 == 1 ? black : grey, SM_PAINT);
    }
    for (int e = -1; e <= 1; e += 2) mb.Tube({0.75f * e, 1.0f, H3Z(40.9f)}, {0.75f * e, 1.0f, H3Z(39.9f)}, 0.22f, 16, black, SM_PAINT);
    mb.Tube({0, 0, H3Z(40.5f)}, {0, 0, H3Z(39.5f)}, 0.26f, 20, grey, SM_METAL);
    for (int e = -1; e <= 1; e += 2) mb.Tube({0.42f * e, 0, H3Z(40.3f)}, {0.42f * e, 0, H3Z(39.6f)}, 0.15f, 14, grey, SM_METAL);
    OpenLathe(mb, {0, 0, H3Z(39.55f)}, {0, 0, 1}, {{0, 0.16f}, {0.2f, 0.22f}, {0.7f, 0.45f}, {1.4f, 0.65f}, {39.55f - H3_LE5_EXIT, H3_LE5_R}}, 44, {76, 74, 74, 255}, SM_METAL);
    // 衛星の取り付け部
    mb.Revolve(0, 0, {{H3Z(H3_FAIR), 2.5f}, {H3Z(47.0f), 2.45f}, {H3Z(47.55f), 1.0f}, {H3Z(47.65f), 0.9f}, {H3Z(47.65f), 0}}, 48, {60, 60, 63, 255}, SM_PAINT);
    mb.Revolve(0, 0, {{H3Z(47.56f), 1.02f}, {H3Z(47.66f), 0.95f}}, 40, grey, SM_METAL);
}
// フェアリング（外径 5.2 m の円筒の上に先の細くなる部分）。half: +X の側の半分だけ
inline void H3Fairing(ShipMeshBuilder& mb, bool half) {
    const float P[][2] = {{H3_FAIR, 2.6f}, {56.4f, 2.6f}, {57.6f, 2.5f}, {58.8f, 2.22f}, {59.8f, 1.88f}, {60.8f, 1.48f}, {61.7f, 1.07f}, {62.3f, 0.75f}, {62.7f, 0.48f}, {62.92f, 0.24f}, {63.0f, 0.0f}};
    auto rad = [&](float h) { for (int i = 0; i < 10; i++) if (h <= P[i + 1][0]) return P[i][1] + (P[i + 1][1] - P[i][1]) * (h - P[i][0]) / (P[i + 1][0] - P[i][0]); return 0.0f; };
    const int n = half ? 32 : 64;
    const float a0 = half ? -PI / 2 : 0, da = half ? PI : 2 * PI;
    for (int side = 0; side < (half ? 2 : 1); side++) {   // 半分の時は内側の面も
        std::vector<std::vector<Vector3>> G;
        for (const auto& q : P) {
            std::vector<Vector3> row;
            const float r = std::max(0.0f, q[1] - side * 0.05f);
            for (int s = 0; s <= n; s++) { const float a = a0 + da * (side ? n - s : s) / n; row.push_back({cosf(a) * r, sinf(a) * r, H3Z(q[0] - side * 0.03f)}); }
            G.push_back(row);
        }
        mb.Grid(G, false, std::vector<std::vector<Color>>(G.size(), std::vector<Color>(n + 1, side ? Color{150, 152, 150, 255} : H3_WHITE)), SM_PAINT);
    }
    const Color seam = {186, 188, 190, 255};
    if (half)   // 板の厚み（割れ目の縁）
        for (int e = -1; e <= 1; e += 2)
            for (int i = 0; i < 9; i++) Face4(mb, {0, P[i][1] * e, H3Z(P[i][0])}, {0, P[i + 1][1] * e, H3Z(P[i + 1][0])}, {0, (P[i + 1][1] - 0.05f) * e, H3Z(P[i + 1][0])}, {0, (P[i][1] - 0.05f) * e, H3Z(P[i][0])}, {-1, 0, 0}, seam, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) {
        for (int i = 0; i < 9; i++) CurvedPatch(mb, PI / 2 * e - (half ? 0.03f * e : 0), 0.02f, H3Z(P[i][0]), P[i][1] + 0.012f, H3Z(P[i + 1][0]), P[i + 1][1] + 0.012f, seam, SM_PAINT, 1);   // 2 枚の合わせ目
        if (half && e > 0) break;
        const float a = e > 0 ? PI : 0;
        for (int s = -1; s <= 1; s += 2) {   // 空気の抜ける口と点検口
            const float b = a + 0.55f * s, h = 59.9f, r = rad(h);
            mb.Disc({cosf(b) * (r + 0.02f), sinf(b) * (r + 0.02f), H3Z(h)}, Vector3Normalize({cosf(b), sinf(b), -0.38f}), 0.20f, 8, {120, 126, 132, 255}, SM_PAINT);
            CurvedPatch(mb, a + 0.75f * s, 0.13f, H3Z(50.6f), 2.612f, H3Z(51.5f), 2.612f, seam, SM_PAINT);
            CurvedPatch(mb, a + 0.75f * s, 0.12f, H3Z(50.64f), 2.618f, H3Z(51.46f), 2.618f, H3_WHITE, SM_PAINT);
        }
        StackText(mb, 0, 0, 2.612f, a, H3Z(54.6f), 0.62f, 0.62f, "JAXA", {0, 104, 183, 255}, 0.10f, true);
        CurvedPatch(mb, a, 0.42f, H3Z(H3_FAIR + 0.02f), 2.625f, H3Z(H3_FAIR + 0.22f), 2.625f, seam, SM_PAINT);
    }
}
// SRB-3 1 本（向き a。0 が +X）
inline void H3Srb(ShipMeshBuilder& mb, float a) {
    const Color white = {240, 240, 237, 255}, grey = {206, 207, 208, 255}, red = {128, 34, 30, 255}, black = {34, 34, 36, 255}, metal = {150, 152, 158, 255};
    const float x = cosf(a) * H3_SRB_R, y = sinf(a) * H3_SRB_R, R = 1.25f;
    const Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
    mb.Revolve(x, y, {{H3Z(14.6f), 0}, {H3Z(14.56f), 0.28f}, {H3Z(14.42f), 0.52f}, {H3Z(14.1f), 0.74f}, {H3Z(13.5f), 0.96f}, {H3Z(12.6f), 1.15f}, {H3Z(11.8f), R}}, 44, white, SM_PAINT);
    mb.Tube({x, y, H3Z(11.8f)}, {x, y, H3Z(1.42f)}, R, 44, white, SM_PAINT);
    for (float h : {11.8f, 11.5f, 2.9f, 1.5f}) mb.Revolve(x, y, {{H3Z(h - 0.05f), R + 0.004f}, {H3Z(h - 0.05f), R + 0.035f}, {H3Z(h + 0.05f), R + 0.035f}, {H3Z(h + 0.05f), R + 0.004f}}, 44, grey, SM_PAINT);
    mb.Disc({x, y, H3Z(1.42f)}, {0, 0, 1}, R, 44, {120, 118, 114, 255}, SM_PAINT);
    OpenLathe(mb, {x, y, H3Z(1.7f)}, {0, 0, 1}, {{0, 0.55f}, {0.28f, 0.66f}, {1.0f, 0.84f}, {1.7f, 0.97f}}, 40, red, SM_PAINT);
    mb.Disc({x, y, H3Z(1.36f)}, {0, 0, 1}, 0.66f, 32, {40, 30, 28, 255}, SM_PAINT);
    // 外側の電線の覆いと後ろの装置の箱、目印
    for (int e = -1; e <= 1; e += 2) {
        const float b = a + 1.15f * e;
        mb.OBox({x + cosf(b) * (R + 0.05f), y + sinf(b) * (R + 0.05f), H3Z(7.2f)}, {cosf(b) * 0.09f, sinf(b) * 0.09f, 0}, {-sinf(b) * 0.09f, cosf(b) * 0.09f, 0}, {0, 0, 4.7f}, grey, SM_PAINT);
        for (float h : {10.3f, 3.3f}) {   // 白黒の三角の目印
            const float c = a + 0.55f * e, w = 0.30f / R;
            const int k0 = mb.Count();
            CurvedPatch(mb, c, w, H3Z(h - 0.30f), R + 0.012f, H3Z(h + 0.30f), R + 0.012f, black, SM_PAINT);
            mb.Shift(k0, {x, y, 0});
            for (int s = -1; s <= 1; s += 2) {
                auto p = [&](float u, float v) { const float g = c + u * w; return Vector3{x + cosf(g) * (R + 0.02f), y + sinf(g) * (R + 0.02f), H3Z(h + v * 0.30f)}; };
                mb.Face(p(0, 0), p(0.9f * s, 0.9f), p(0.9f * s, -0.9f), {cosf(c), sinf(c), 0}, white, SM_PAINT);
            }
        }
    }
    StackText(mb, x, y, R + 0.015f, a, H3Z(9.2f), 0.62f, 0.86f, "JAXA", {0, 104, 183, 255}, 0.11f);
    // 機体へのつなぎ: 前の支え 1 本、後ろの太いピンと支え 2 本
    const float d0 = H3_SRB_R - R, d1 = 2.58f;
    mb.Tube({n.x * d0, n.y * d0, H3Z(12.0f)}, {n.x * d1, n.y * d1, H3Z(12.0f)}, 0.07f, 12, metal, SM_METAL);
    mb.Tube({n.x * d0, n.y * d0, H3Z(4.1f)}, {n.x * d1, n.y * d1, H3Z(4.1f)}, 0.12f, 14, metal, SM_METAL);
    for (int e = -1; e <= 1; e += 2) mb.Tube({n.x * (d0 + 0.25f) + t.x * 0.8f * e, n.y * (d0 + 0.25f) + t.y * 0.8f * e, H3Z(4.3f)}, {n.x * d1 + t.x * 0.55f * e, n.y * d1 + t.y * 0.55f * e, H3Z(4.3f)}, 0.06f, 10, metal, SM_METAL);
    mb.OBox({n.x * (d0 + 0.05f), n.y * (d0 + 0.05f), H3Z(3.6f)}, Vector3Scale(n, 0.10f), Vector3Scale(t, 0.45f), {0, 0, 0.9f}, white, SM_PAINT);
}
// H-IIA ロケット（H2A202・4S 型フェアリング）: JAXA の 17・26 号機の打上げ計画書の主要諸元（全長 53 m、第 1 段 37 m・外径 4.0 m、
// SRB-A 15 m・外径 2.5 m、第 2 段 11 m・外径 4.0 m、フェアリング 12 m・外径 4.0 m）。段とタンクの境の高さ、塗り分け、日の丸と字の
// 位置は計画書の図と発射場の写真から。探査機の中心の高さ（44.5 m）、エンジンと骨組みの細部は推定。
// 座標: 原点は探査機の中心、+Z が機体の底の向き。発射台では +Y が北・+X が西。SRB-A は南北（±Y）、日の丸は東西（±X）の面
const float H2A_Z0 = 44.5f;
inline float H2Z(float h) { return H2A_Z0 - h; }
const float H2A_SRB_R = 3.52f, H2A_SEP = 38.0f, H2A_FAIR = 41.2f, H2A_LE5_EXIT = 32.6f;
const Color H2A_FOAM = {224, 172, 98, 255}, H2A_PALE = {240, 230, 190, 255}, H2A_WHITE = {238, 238, 234, 255}, H2A_BLACK = {42, 42, 46, 255};
inline void H2Ring(ShipMeshBuilder& mb, float h, float hh, float R, Color c) { mb.Revolve(0, 0, {{H2Z(h - hh), R + 0.002f}, {H2Z(h - hh), R + 0.045f}, {H2Z(h + hh), R + 0.045f}, {H2Z(h + hh), R + 0.002f}}, 72, c, SM_PAINT); }
inline void H2Stage1(ShipMeshBuilder& mb) {
    const Color dark = {52, 52, 56, 255}, metal = {146, 148, 154, 255}, ink = {28, 28, 30, 255};
    const float R = 2.0f, lh0 = 6.3f, lh1 = 23.2f, lox0 = 25.5f, lox1 = 30.8f;
    // エンジン部、水素のタンク、タンクの間、酸素のタンク、黒い段間部
    mb.Tube({0, 0, H2Z(2.7f)}, {0, 0, H2Z(lh0)}, R, 72, H2A_PALE, SM_PAINT);
    mb.Tube({0, 0, H2Z(lh0)}, {0, 0, H2Z(lh1)}, R, 72, H2A_FOAM, SM_PAINT);
    mb.Tube({0, 0, H2Z(lh1)}, {0, 0, H2Z(lox0)}, R, 72, H2A_PALE, SM_PAINT);
    mb.Tube({0, 0, H2Z(lox0)}, {0, 0, H2Z(lox1)}, R, 72, H2A_FOAM, SM_PAINT);
    mb.Tube({0, 0, H2Z(lox1)}, {0, 0, H2Z(31.5f)}, R, 72, H2A_PALE, SM_PAINT);
    OpenLathe(mb, {0, 0, H2Z(31.5f)}, {0, 0, -1}, {{0, R}, {H2A_SEP - 31.5f, R}}, 72, H2A_BLACK, SM_PAINT);
    for (int k = 0; k < 60; k++) {   // 縦の骨（エンジン部とタンクの間）
        const float a = 2 * PI * k / 60;
        CurvedPatch(mb, a, PI / 60 * 0.36f, H2Z(2.8f), R + 0.028f, H2Z(lh0 - 0.1f), R + 0.028f, {246, 238, 204, 255}, SM_PAINT, 1);
        CurvedPatch(mb, a, PI / 60 * 0.36f, H2Z(lh1 + 0.1f), R + 0.028f, H2Z(lox0 - 0.1f), R + 0.028f, {246, 238, 204, 255}, SM_PAINT, 1);
    }
    for (float h : {2.75f, lh0, lh1, lox0, lox1}) H2Ring(mb, h, 0.06f, R, {206, 176, 112, 255});
    for (float h : {31.5f, 34.8f, H2A_SEP - 0.07f}) H2Ring(mb, h, 0.05f, R, {66, 66, 70, 255});
    for (int j = 1; j < 6; j++) mb.Revolve(0, 0, {{H2Z(lh0 + 2.82f * j - 0.03f), R + 0.004f}, {H2Z(lh0 + 2.82f * j + 0.03f), R + 0.004f}}, 72, {212, 158, 86, 255}, SM_PAINT);
    mb.Revolve(0, 0, {{H2Z(lox1 - 0.1f), R - 0.06f}, {H2Z(31.5f), 1.4f}, {H2Z(31.8f), 0.6f}, {H2Z(31.85f), 0}}, 40, {200, 160, 96, 255}, SM_PAINT);
    for (int e = 0; e < 2; e++) {
        const float a = PI * e;
        // 日の丸、字
        CurvedPatch(mb, a, 0.95f / R, H2Z(21.2f), R + 0.012f, H2Z(22.5f), R + 0.012f, {246, 246, 244, 255}, SM_PAINT);
        std::vector<Vector3> d;
        for (int k = 0; k < 28; k++) { const float b = 2 * PI * k / 28, t = a + cosf(b) * 0.40f / R; d.push_back({cosf(t) * (R + 0.02f), sinf(t) * (R + 0.02f), H2Z(21.85f + sinf(b) * 0.40f)}); }
        for (int k = 1; k < 27; k++) mb.Face(d[0], d[k], d[k + 1], {cosf(a), sinf(a), 0}, {188, 0, 45, 255}, SM_PAINT);
        StackText(mb, 0, 0, R + 0.015f, a, H2Z(20.8f), 0.66f, 0.84f, "NIPPON", ink, 0.12f);
        StackText(mb, 0, 0, R + 0.015f, a, H2Z(26.7f), 0.55f, 0.50f, "H-IIA", ink, 0.10f, true);
        CurvedPatch(mb, a, 0.80f / R, H2Z(27.8f), R + 0.012f, H2Z(29.7f), R + 0.012f, {244, 244, 242, 255}, SM_PAINT);
        // 段間部の点検口
        CurvedPatch(mb, a + 0.5f, 0.16f, H2Z(32.4f), R + 0.012f, H2Z(33.5f), R + 0.012f, {70, 70, 74, 255}, SM_PAINT);
        // 液体酸素の管と電線の覆い
        const float ap = a + 0.86f, at = a - 0.86f, q = R + 0.16f;
        mb.Tube({cosf(ap) * q, sinf(ap) * q, H2Z(4.9f)}, {cosf(ap) * q, sinf(ap) * q, H2Z(24.6f)}, 0.12f, 14, H2A_PALE, SM_PAINT);
        mb.Tube({cosf(ap) * q, sinf(ap) * q, H2Z(24.55f)}, {cosf(ap) * (R - 0.05f), sinf(ap) * (R - 0.05f), H2Z(24.95f)}, 0.12f, 14, H2A_PALE, SM_PAINT);
        for (int j = 0; j < 7; j++) mb.OBox({cosf(ap) * (R + 0.08f), sinf(ap) * (R + 0.08f), H2Z(5.6f + 2.9f * j)}, {0.17f, 0, 0}, {0, 0.17f, 0}, {0, 0, 0.07f}, H2A_WHITE, SM_PAINT);
        CurvedPatch(mb, at, 0.055f, H2Z(4.2f), R + 0.11f, H2Z(32.0f), R + 0.11f, H2A_PALE, SM_PAINT);
        for (int s = -1; s <= 1; s += 2) mb.OBox({cosf(at + 0.055f * s) * (R + 0.05f), sinf(at + 0.055f * s) * (R + 0.05f), H2Z(18.1f)}, {0.03f, 0, 0}, {0, 0.03f, 0}, {0, 0, 13.9f}, {214, 200, 150, 255}, SM_PAINT);
    }
    // 底の板と LE-7A
    mb.Revolve(0, 0, {{H2Z(2.7f), R}, {H2Z(2.55f), R - 0.1f}, {H2Z(2.5f), 1.3f}, {H2Z(1.75f), 1.08f}, {H2Z(1.7f), 0.6f}}, 56, {206, 200, 178, 255}, SM_PAINT);
    OpenLathe(mb, {0, 0, H2Z(2.9f)}, {0, 0, 1}, {{0, 0.20f}, {0.35f, 0.34f}, {1.0f, 0.62f}, {1.8f, 0.82f}, {2.6f, 0.93f}}, 44, {92, 90, 90, 255}, SM_METAL);
    for (float h : {1.5f, 1.1f, 0.7f, 0.33f}) { const float r = h > 1.1f ? 0.62f + 0.20f * (1.9f - h) / 0.8f : 0.82f + 0.11f * (1.1f - h) / 0.8f; mb.Revolve(0, 0, {{H2Z(h + 0.03f), r}, {H2Z(h), r + 0.03f}, {H2Z(h - 0.03f), r}}, 44, metal, SM_METAL); }
    mb.Disc({0, 0, H2Z(1.3f)}, {0, 0, 1}, 0.66f, 28, dark, SM_PAINT);
}
inline void H2Stage2(ShipMeshBuilder& mb) {
    const Color grey = {150, 152, 158, 255}, black = {40, 40, 44, 255}, foil = {190, 170, 112, 255};
    const float R = 2.0f;
    mb.Tube({0, 0, H2Z(H2A_SEP)}, {0, 0, H2Z(H2A_FAIR)}, R, 72, H2A_FOAM, SM_PAINT);
    mb.Revolve(0, 0, {{H2Z(38.45f), R + 0.012f}, {H2Z(H2A_SEP), R + 0.012f}}, 72, H2A_PALE, SM_PAINT);
    mb.Revolve(0, 0, {{H2Z(H2A_FAIR), R + 0.012f}, {H2Z(40.75f), R + 0.012f}}, 72, H2A_PALE, SM_PAINT);
    for (float h : {38.45f, 40.75f}) H2Ring(mb, h, 0.05f, R, {206, 176, 112, 255});
    for (int e = 0; e < 2; e++) {   // 外を通る管
        const float a = PI * e + 0.7f, q = R + 0.12f;
        mb.Tube({cosf(a) * q, sinf(a) * q, H2Z(38.1f)}, {cosf(a) * q, sinf(a) * q, H2Z(41.0f)}, 0.13f, 14, H2A_PALE, SM_PAINT);
        for (int s = 0; s < 2; s++) mb.Lathe({cosf(a) * q, sinf(a) * q, H2Z(s ? 41.0f : 38.1f)}, {0, 0, s ? -1.0f : 1.0f}, {{0, 0.13f}, {0.07f, 0.11f}, {0.12f, 0.05f}, {0.13f, 0.001f}}, 14, H2A_PALE, SM_PAINT);
    }
    // 段間部の中: 水素のタンクの底、骨組み、酸素のタンク、機器、LE-5B
    mb.Revolve(0, 0, {{H2Z(H2A_SEP), R}, {H2Z(37.95f), R - 0.1f}, {H2Z(37.45f), 1.72f}, {H2Z(37.1f), 1.05f}, {H2Z(37.0f), 0}}, 48, {214, 172, 104, 255}, SM_PAINT);
    std::vector<Vector2> lox;
    for (int i = 0; i <= 12; i++) lox.push_back({H2Z(36.0f + cosf(PI * i / 12) * 0.95f), std::max(0.0f, 1.45f * sinf(PI * i / 12))});
    mb.Revolve(0, 0, lox, 40, foil, SM_PAINT);
    for (int k = 0; k < 12; k++) {
        const float a = 2 * PI * k / 12;
        for (int s = -1; s <= 1; s += 2) mb.Strut({cosf(a) * 1.88f, sinf(a) * 1.88f, H2Z(37.9f)}, {cosf(a + s * PI / 12) * 1.47f, sinf(a + s * PI / 12) * 1.47f, H2Z(36.0f)}, 0.03f, black, SM_PAINT);
        if (k % 2 == 0) mb.Strut({cosf(a) * 1.2f, sinf(a) * 1.2f, H2Z(35.5f)}, {cosf(a) * 0.28f, sinf(a) * 0.28f, H2Z(34.8f)}, 0.035f, black, SM_PAINT);
        else mb.OBox({cosf(a) * 1.25f, sinf(a) * 1.25f, H2Z(35.2f)}, {cosf(a) * 0.10f, sinf(a) * 0.10f, 0}, {-sinf(a) * 0.18f, cosf(a) * 0.18f, 0}, {0, 0, 0.17f}, k % 4 == 1 ? black : grey, SM_PAINT);
    }
    mb.Tube({0, 0, H2Z(35.1f)}, {0, 0, H2Z(34.6f)}, 0.24f, 20, grey, SM_METAL);
    for (int e = -1; e <= 1; e += 2) mb.Tube({0.38f * e, 0, H2Z(35.0f)}, {0.38f * e, 0, H2Z(34.5f)}, 0.13f, 14, grey, SM_METAL);
    OpenLathe(mb, {0, 0, H2Z(34.7f)}, {0, 0, 1}, {{0, 0.15f}, {0.2f, 0.21f}, {0.7f, 0.44f}, {1.4f, 0.65f}, {34.7f - H2A_LE5_EXIT, 0.82f}}, 44, {76, 74, 74, 255}, SM_METAL);
    // 衛星の取り付け部（探査機の底の輪まで）
    mb.Revolve(0, 0, {{H2Z(H2A_FAIR), 1.92f}, {H2Z(41.5f), 1.85f}, {H2Z(43.0f), 0.62f}, {H2Z(43.15f), 0.60f}, {H2Z(43.15f), 0}}, 48, {60, 60, 63, 255}, SM_PAINT);
    mb.Revolve(0, 0, {{H2Z(43.05f), 0.66f}, {H2Z(43.20f), 0.62f}, {H2Z(43.20f), 0.40f}}, 40, grey, SM_METAL);
    // 探査機を載せる筒（中は空。太さと高さは推定）
    mb.Revolve(0, 0, {{H2Z(43.86f), 0.37f}, {H2Z(43.86f), 0.41f}, {H2Z(43.78f), 0.41f}, {H2Z(43.78f), 0.39f}, {H2Z(43.20f), 0.42f}}, 40, grey, SM_METAL);
}
// 4S 型フェアリング。half: +X の側の半分だけ
inline void H2Fairing(ShipMeshBuilder& mb, bool half) {
    const int N = 9;
    const float P[N][2] = {{H2A_FAIR, 2.03f}, {48.9f, 2.03f}, {49.3f, 1.96f}, {52.0f, 0.93f}, {52.4f, 0.75f}, {52.7f, 0.56f}, {52.88f, 0.36f}, {52.97f, 0.17f}, {53.0f, 0.0f}};
    const int n = half ? 32 : 64;
    const float a0 = half ? -PI / 2 : 0, da = half ? PI : 2 * PI;
    for (int side = 0; side < (half ? 2 : 1); side++) {
        std::vector<std::vector<Vector3>> G;
        for (const auto& q : P) {
            std::vector<Vector3> row;
            const float r = std::max(0.0f, q[1] - side * 0.05f);
            for (int s = 0; s <= n; s++) { const float a = a0 + da * (side ? n - s : s) / n; row.push_back({cosf(a) * r, sinf(a) * r, H2Z(q[0] - side * 0.03f)}); }
            G.push_back(row);
        }
        mb.Grid(G, false, std::vector<std::vector<Color>>(G.size(), std::vector<Color>(n + 1, side ? Color{150, 152, 150, 255} : H2A_WHITE)), SM_PAINT);
    }
    const Color seam = {186, 188, 190, 255};
    if (half)
        for (int e = -1; e <= 1; e += 2)
            for (int i = 0; i < N - 1; i++) Face4(mb, {0, P[i][1] * e, H2Z(P[i][0])}, {0, P[i + 1][1] * e, H2Z(P[i + 1][0])}, {0, std::max(0.0f, P[i + 1][1] - 0.05f) * e, H2Z(P[i + 1][0])}, {0, (P[i][1] - 0.05f) * e, H2Z(P[i][0])}, {-1, 0, 0}, seam, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) {
        for (int i = 0; i < 5; i++) CurvedPatch(mb, PI / 2 * e - (half ? 0.03f * e : 0), 0.022f, H2Z(P[i][0]), P[i][1] + 0.012f, H2Z(P[i + 1][0]), P[i + 1][1] + 0.012f, seam, SM_PAINT, 1);
        if (half && e > 0) break;
        const float a = e > 0 ? PI : 0;
        // 丸い点検口と、四角い扉
        for (float q : {-0.75f, 0.1f, 0.8f}) {
            const float b = a + q, h = 44.6f + 1.9f * (q + 0.75f);
            mb.Disc({cosf(b) * 2.045f, sinf(b) * 2.045f, H2Z(h)}, {cosf(b), sinf(b), 0}, 0.24f, 20, seam, SM_PAINT);
            mb.Disc({cosf(b) * 2.052f, sinf(b) * 2.052f, H2Z(h)}, {cosf(b), sinf(b), 0}, 0.20f, 20, H2A_WHITE, SM_PAINT);
        }
        CurvedPatch(mb, a + 0.62f, 0.14f, H2Z(42.2f), 2.042f, H2Z(43.0f), 2.042f, seam, SM_PAINT);
        CurvedPatch(mb, a + 0.62f, 0.125f, H2Z(42.24f), 2.048f, H2Z(42.96f), 2.048f, H2A_WHITE, SM_PAINT);
    }
}
// SRB-A 1 本（向き a）
inline void H2Srb(ShipMeshBuilder& mb, float a) {
    const Color white = {240, 240, 237, 255}, grey = {200, 201, 203, 255}, red = {128, 34, 30, 255}, metal = {214, 208, 176, 255};
    const float x = cosf(a) * H2A_SRB_R, y = sinf(a) * H2A_SRB_R, R = 1.25f;
    const Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
    mb.Revolve(x, y, {{H2Z(16.0f), 0}, {H2Z(15.97f), 0.22f}, {H2Z(15.85f), 0.42f}, {H2Z(15.6f), 0.56f}, {H2Z(13.7f), R - 0.03f}, {H2Z(13.55f), R}}, 44, white, SM_PAINT);
    mb.Tube({x, y, H2Z(13.55f)}, {x, y, H2Z(1.3f)}, R, 44, white, SM_PAINT);
    for (float h : {13.5f, 12.2f, 3.3f, 1.4f}) mb.Revolve(x, y, {{H2Z(h - 0.05f), R + 0.004f}, {H2Z(h - 0.05f), R + 0.035f}, {H2Z(h + 0.05f), R + 0.035f}, {H2Z(h + 0.05f), R + 0.004f}}, 44, grey, SM_PAINT);
    mb.Disc({x, y, H2Z(1.3f)}, {0, 0, 1}, R, 44, {120, 118, 114, 255}, SM_PAINT);
    OpenLathe(mb, {x, y, H2Z(1.6f)}, {0, 0, 1}, {{0, 0.52f}, {0.3f, 0.66f}, {0.95f, 0.88f}, {1.6f, 1.02f}}, 40, red, SM_PAINT);
    mb.Disc({x, y, H2Z(1.2f)}, {0, 0, 1}, 0.64f, 32, {40, 30, 28, 255}, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) {   // 外側の電線の覆いと、後ろの装置の箱
        const float b = a + 0.95f * e;
        mb.OBox({x + cosf(b) * (R + 0.05f), y + sinf(b) * (R + 0.05f), H2Z(7.8f)}, {cosf(b) * 0.08f, sinf(b) * 0.08f, 0}, {-sinf(b) * 0.09f, cosf(b) * 0.09f, 0}, {0, 0, 5.4f}, grey, SM_PAINT);
        mb.OBox({x + cosf(b) * (R + 0.12f), y + sinf(b) * (R + 0.12f), H2Z(2.3f)}, {cosf(b) * 0.14f, sinf(b) * 0.14f, 0}, {-sinf(b) * 0.26f, cosf(b) * 0.26f, 0}, {0, 0, 0.8f}, white, SM_PAINT);
    }
    // 機体へのつなぎ: 前の水平の支えと、上から下へ斜めに渡る長い支え、後ろの支え
    const float d0 = H2A_SRB_R - R, d1 = 1.97f;
    mb.Tube({n.x * d0, n.y * d0, H2Z(13.4f)}, {n.x * d1, n.y * d1, H2Z(13.4f)}, 0.10f, 14, metal, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) {
        mb.Tube({n.x * (H2A_SRB_R - 0.55f) + t.x * 1.14f * e, n.y * (H2A_SRB_R - 0.55f) + t.y * 1.14f * e, H2Z(13.3f)}, {n.x * 1.62f + t.x * 1.22f * e, n.y * 1.62f + t.y * 1.22f * e, H2Z(4.2f)}, 0.10f, 12, metal, SM_PAINT);
        mb.Tube({n.x * (H2A_SRB_R - 0.55f) + t.x * 1.14f * e, n.y * (H2A_SRB_R - 0.55f) + t.y * 1.14f * e, H2Z(3.6f)}, {n.x * 1.62f + t.x * 1.22f * e, n.y * 1.62f + t.y * 1.22f * e, H2Z(4.2f)}, 0.08f, 12, metal, SM_PAINT);
    }
}
#include "h2a_dual.h"
#include "india_rockets.h"
inline void ThrusterPod(ShipMeshBuilder& mb, Vector3 c, float s, const std::vector<Vector3>& dirs, Color body);
#include "titan_rocket.h"
#include "vostok_rocket.h"
#include "shuttle.h"
#include "venera.h"
#include "ingenuity.h"
#include "lunokhod.h"
// 天宮の配置（m）。ドッキング区画の中心が z CSS_HUB、天和はそこから後ろ（+Z）へ、問天は右（+X）、夢天は左（-X）へ伸びる。
// モジュールの長さ 16.6・17.9 m と直径 4.2 m は公表値。くびれや太陽電池の付け根の位置は公開の図からの目安
const float CSS_HUB = -2.7f, CSS_PORT = 1.4f, CSS_CORE_WING = CSS_HUB + 4.7f, CSS_LAB_WING = CSS_PORT + 16.9f;

// 天宮の実験モジュール（問天・夢天）。from の口から dir の向きへ伸びる
inline void CssLab(ShipMeshBuilder& mb, Vector3 from, Vector3 dir, bool wentian) {
    const Color white = {230, 230, 226, 255}, grey = {168, 170, 174, 255}, dark = {52, 54, 58, 255};
    auto P = [&](float s) { return Vector3Add(from, Vector3Scale(dir, s)); };
    Vector3 up = {0, 1, 0}, side = Vector3CrossProduct(dir, up);
    auto box = [&](float s, float y, float x, Vector3 h, Color c) {   // h: 長さ・上下・横の半分
        mb.OBox(Vector3Add(P(s), Vector3Add(Vector3Scale(up, y), Vector3Scale(side, x))), Vector3Scale(dir, h.x), Vector3Scale(up, h.y),
                Vector3Scale(side, h.z), c, SM_PAINT);
    };
    mb.Tube(P(0), P(0.9f), 0.8f, 20, grey, SM_METAL);          // ドッキング機構
    mb.Tube(P(0.9f), P(1.5f), 1.5f, 24, white, SM_PAINT);
    mb.Tube(P(1.5f), P(9.6f), 2.1f, 32, white, SM_PAINT);      // 作業区画（直径 4.2 m）
    for (float s : {1.6f, 4.3f, 7.0f, 9.5f}) mb.Tube(P(s - 0.05f), P(s + 0.05f), 2.13f, 32, grey, SM_METAL);
    mb.Tube(P(9.6f), P(13.2f), wentian ? 1.4f : 1.9f, 24, white, SM_PAINT);   // エアロック・貨物の区画
    for (int k = -1; k <= 1; k += 2) box(11.4f, 0, k * 1.55f, {1.6f, 1.2f, 0.35f}, grey);   // 船外の実験装置の台
    box(11.4f, 1.55f, 0, {1.6f, 0.3f, 1.2f}, white);
    for (int k = 0; k < 4; k++) {                               // 先端までの骨組み
        float a = PI / 4 + PI / 2 * k;
        Vector3 o = Vector3Add(Vector3Scale(up, sinf(a) * 1.15f), Vector3Scale(side, cosf(a) * 1.15f));
        mb.Tube(Vector3Add(P(13.2f), o), Vector3Add(P(16.0f), o), 0.07f, 6, grey, SM_METAL);
    }
    mb.Tube(P(13.2f), P(16.0f), 0.7f, 16, dark, SM_METAL);
    mb.Tube(P(16.0f), P(17.9f), 1.1f, 24, white, SM_PAINT);    // 太陽電池を回す区画
}

// 国際宇宙ステーション（ISS）。-Z が進む向き、+Y が天頂、+X が右舷。原点は全体の重心のあたり（トラスとの上下・前後の差は目安）。
// 寸法: モジュールの長さと直径は NASA の ISS Reference Guide（Destiny 8.5 × 4.3 m、Columbus 6.9 × 4.5 m、きぼう船内実験室 11.2 × 4.4 m と
// 船外 5.6 × 5 × 4 m、ザーリャ 12.56 × 4.1 m、ズヴェズダ 13.1 × 4.2 m、カナダアーム2 17.6 m）と、ほかの公表値。トラスは S0 13.4 m、
// S1・S3/S4・S6 13.7 m、S5 3.4 m。太陽電池は 1 枚 34 × 12 m、上に重ねた iROSA は 18.3 × 6 m、ロシア側の翼は端から端まで 29.7 m。
// 窓・機器の箱・骨組みの細かい形、放熱板の角度は目安。ドッキングしている宇宙船は描かない
const float ISS_TY = 3.4f, ISS_TZ = -3.0f, ISS_MY = -1.5f;             // トラスの中心の y・z、モジュールの列の y
const float ISS_WING_IN = 33.6f, ISS_WING_OUT = 48.4f;                 // 太陽電池の翼の位置 x（左右とも）
const float ISS_ZV_WING = 31.5f, ISS_NK_Y = -4.4f, ISS_NK_Z = 23.4f;    // ズヴェズダの翼の z、ナウカの上の端の y と、中心の z

// x 方向のトラス。sec: 断面の角 (y, z)。細かい棒で骨組みを組む
inline void IssTruss(ShipMeshBuilder& mb, float x0, float x1, float cy, float cz, const std::vector<Vector2>& sec, int bays, Color c) {
    const int n = (int)sec.size();
    auto P = [&](int b, int k) {
        const Vector2& s = sec[(k + n) % n];
        return Vector3{x0 + (x1 - x0) * b / bays, cy + s.x, cz + s.y};
    };
    for (int k = 0; k < n; k++) mb.Strut(P(0, k), P(bays, k), 0.085f, c, SM_METAL);
    for (int b = 0; b <= bays; b++)
        for (int k = 0; k < n; k++) {
            mb.Strut(P(b, k), P(b, k + 1), 0.06f, c, SM_METAL);
            if (b < bays) mb.Strut(P(b, k + ((b + k) & 1)), P(b + 1, k + 1 - ((b + k) & 1)), 0.045f, c, SM_METAL);
        }
}

inline void IssParts(ShipMeshBuilder& mb, int part) {
    const Color white = {228, 227, 222, 255}, silver = {198, 200, 204, 255}, grey = {150, 153, 158, 255}, dark = {52, 54, 60, 255},
                black = {24, 25, 30, 255}, truss = {176, 178, 184, 255}, beige = {206, 203, 188, 255}, rad = {240, 240, 238, 255},
                gold = {186, 142, 66, 255}, glass = {28, 38, 58, 255};
    const float y = ISS_MY;
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1}, U = {0, 1, 0}, D = {0, -1, 0}, R = {1, 0, 0}, L = {-1, 0, 0};
    auto Z = [](float fwd) { return ISS_TZ - fwd; };   // トラスから前へ fwd m
    auto along = [](Vector3 o, Vector3 d, float s) { return Vector3Add(o, Vector3Scale(d, s)); };
    // 米国・欧州・日本のモジュール: 両端の円錐と結合の輪、防護板の継ぎ目の輪、長さ方向の手すり
    auto module = [&](Vector3 o, Vector3 d, float len, float r, Color c, int rings) {
        mb.Lathe(o, d, {{0, 1.0f}, {0.22f, 1.0f}}, 32, grey, SM_METAL);
        mb.Lathe(o, d, {{0.2f, 1.25f}, {0.75f, r}, {len - 0.75f, r}, {len - 0.2f, 1.25f}}, 40, c, SM_PAINT);
        mb.Lathe(o, d, {{len - 0.22f, 1.0f}, {len, 1.0f}}, 32, grey, SM_METAL);
        for (int k = 0; k <= rings; k++) {
            float s = 0.78f + (len - 1.56f) * k / rings;
            mb.Lathe(o, d, {{s - 0.035f, r + 0.025f}, {s + 0.035f, r + 0.025f}}, 40, grey, SM_METAL);
        }
        Vector3 t = fabsf(d.y) < 0.9f ? U : A, u = Vector3CrossProduct(d, t);
        for (int k = 0; k < 8; k++) {
            float a = PI / 8 + PI / 4 * k;
            Vector3 q = Vector3Add(Vector3Scale(t, sinf(a) * (r + 0.09f)), Vector3Scale(u, cosf(a) * (r + 0.09f)));
            mb.Strut(Vector3Add(along(o, d, 1.0f), q), Vector3Add(along(o, d, len - 1.0f), q), 0.022f, gold, SM_METAL);
        }
    };
    auto port = [&](Vector3 o, Vector3 d, float r0, float len, bool cap) {   // 横の口（使っていない口はふた付き）
        mb.Lathe(along(o, d, r0), d, {{0, 1.1f}, {len, 1.0f}}, 28, grey, SM_METAL);
        if (cap) mb.Lathe(along(o, d, r0 + len), d, {{0, 0.95f}, {0.08f, 0.8f}}, 28, white, SM_PAINT);
    };
    auto pma = [&](Vector3 o, Vector3 d) {   // 与圧結合アダプター（長さ 1.86 m、太い側 1.9 m・細い側 1.37 m。黒い円錐）
        mb.Lathe(o, d, {{0, 0.98f}, {0.35f, 0.95f}, {1.45f, 0.7f}}, 28, dark, SM_PAINT);
        mb.Lathe(o, d, {{1.45f, 0.72f}, {1.86f, 0.72f}}, 28, grey, SM_METAL);
    };
    if (part == PM_ISS_WING) {
        // 主な太陽電池の翼 1 組（長さが ±Z、受光面が +Y）: 幅 4.6 m の幕 2 枚の間に、伸ばしたマスト
        const Color cell = {40, 38, 66, 255}, line = {92, 86, 104, 255}, back = {176, 116, 56, 255}, backLine = {140, 88, 40, 255};
        const float z0 = 3.6f, z1 = 36.4f, w = 2.3f, gap = 1.25f;
        for (int s = -1; s <= 1; s += 2) {
            mb.Lathe({0, 0, s * 1.2f}, {0, 0, (float)s}, {{0, 0.75f}, {0.5f, 0.75f}, {0.5f, 0.55f}, {2.4f, 0.55f}}, 16, grey, SM_METAL);   // 回転軸とマストの筒
            for (int k = 0; k < 3; k++) {                                              // マスト（3 本の縦の棒と、斜めの線）
                float a = PI / 2 + 2 * PI * k / 3, b = a + 2 * PI / 3;
                Vector3 p = {cosf(a) * 0.45f, sinf(a) * 0.45f - 0.1f, 0}, q = {cosf(b) * 0.45f, sinf(b) * 0.45f - 0.1f, 0};
                mb.Strut({p.x, p.y, s * 3.4f}, {p.x, p.y, s * z1}, 0.035f, truss, SM_METAL);
                for (int j = 0; j < 30; j++) {
                    float za = s * (3.6f + j * (z1 - 3.6f) / 30), zb = s * (3.6f + (j + 1) * (z1 - 3.6f) / 30);
                    mb.Strut({p.x, p.y, za}, {q.x, q.y, zb}, 0.018f, truss, SM_METAL);
                }
            }
            for (float z : {z0, z1}) mb.Box({0, -0.08f, s * z}, {gap + 2 * w, 0.09f, 0.16f}, white, SM_PAINT);   // 幕をたたんでいた箱
            for (int k = -1; k <= 1; k += 2) {
                float x = k * (gap + w), zc = s * (z0 + z1) / 2, hz = (z1 - z0) / 2 - 0.16f;
                mb.Quad({x, 0, zc}, {0, 0, hz}, {w, 0, 0}, cell, SM_GLASS);          // 受光面
                mb.Quad({x, 0, zc}, {w, 0, 0}, {0, 0, hz}, back, SM_PAINT);          // 裏は金茶色の膜
                for (int j = 1; j < 42; j++) {                                        // 折り目（実際の 84 枚の 2 枚ごと）
                    float z = s * (z0 + (z1 - z0) * j / 42);
                    mb.Quad({x, 0.012f, z}, {0, 0, 0.022f}, {w, 0, 0}, line, SM_PAINT);
                    mb.Quad({x, -0.012f, z}, {w, 0, 0}, {0, 0, 0.022f}, backLine, SM_PAINT);
                }
                for (int j = -1; j <= 1; j++) mb.Quad({x + j * w * 0.5f, 0.012f, zc}, {0, 0, hz}, {0.015f, 0, 0}, line, SM_PAINT);
            }
        }
        return;
    }
    if (part == PM_ISS_IROSA) {
        // 後から足した巻き取り式の太陽電池 1 枚（+Z へ。元の翼の付け根から、受光面の側へ 10° 起こして伸ばす）
        const Color cell = {26, 36, 78, 255}, line = {84, 96, 132, 255}, back = {120, 112, 100, 255};
        const float ca = cosf(10 * DEG2RAD), sa = sinf(10 * DEG2RAD), len = 18.3f;
        auto P = [&](float x, float s, float h) { return Vector3{x, 0.75f + s * sa + h * ca, 3.3f + s * ca - h * sa}; };
        const Vector3 ez = {0, sa, ca};
        mb.Tube(P(-3.0f, 0, 0), P(3.0f, 0, 0), 0.2f, 12, white, SM_PAINT);
        for (int k = -1; k <= 1; k += 2) {
            mb.Strut({k * 0.5f, 0, 2.6f}, P(k * 0.5f, 0, 0), 0.07f, grey, SM_METAL);
            mb.Tube(P(k * 3.0f, 0, 0), P(k * 3.0f, len, 0), 0.07f, 8, dark, SM_METAL);          // 広げる腕
            Vector3 c = P(k * 1.48f, len / 2 + 0.1f, 0);
            mb.Quad(c, Vector3Scale(ez, len / 2 - 0.2f), {1.36f, 0, 0}, cell, SM_GLASS);
            mb.Quad(c, {1.36f, 0, 0}, Vector3Scale(ez, len / 2 - 0.2f), back, SM_PAINT);
            for (int j = 1; j < 20; j++) mb.Quad(P(k * 1.48f, 0.3f + (len - 0.4f) * j / 20, 0.012f), Vector3Scale(ez, 0.02f), {1.36f, 0, 0}, line, SM_PAINT);
        }
        mb.Tube(P(-3.05f, len, 0), P(3.05f, len, 0), 0.08f, 8, dark, SM_METAL);
        return;
    }
    if (part == PM_ISS_RSWING) {
        // ロシア側（ズヴェズダ・ナウカ）の翼 1 組: 端から端まで 29.7 m（長さが ±Z、受光面が +Y）。幅は目安
        const Color cell = {30, 34, 60, 255}, line = {110, 112, 122, 255}, back = {150, 146, 132, 255};
        for (int s = -1; s <= 1; s += 2) {
            mb.Tube({0, 0, s * 1.9f}, {0, 0, s * 4.2f}, 0.09f, 8, grey, SM_METAL);
            for (int k = 0; k < 4; k++) {
                float z = s * (5.45f + k * 2.68f);
                mb.Quad({0, 0, z}, {0, 0, 1.27f}, {1.65f, 0, 0}, cell, SM_GLASS);
                mb.Quad({0, 0, z}, {1.65f, 0, 0}, {0, 0, 1.27f}, back, SM_PAINT);
                for (int e = -1; e <= 1; e += 2) {
                    mb.Strut({-1.65f, 0, z + e * 1.27f}, {1.65f, 0, z + e * 1.27f}, 0.035f, grey, SM_METAL);
                    mb.Strut({e * 1.65f, 0, z - 1.27f}, {e * 1.65f, 0, z + 1.27f}, 0.035f, grey, SM_METAL);
                }
                for (int j = -2; j <= 2; j++) mb.Quad({0, 0.01f, z + j * 0.42f}, {0, 0, 0.012f}, {1.65f, 0, 0}, line, SM_PAINT);
            }
        }
        return;
    }
    if (part == PM_ISS_OUTER) {
        // 太陽を追って回る、トラスの外側（S4〜S6・P4〜P6）。原点はトラスの中心。翼は ±Z、受光面は +Y の向き（翼は別に描く）
        for (int s = -1; s <= 1; s += 2) {
            auto X = [&](float x) { return s * x; };
            mb.Lathe({X(27.0f), 0, 0}, {(float)s, 0, 0}, {{0, 1.6f}, {0.35f, 1.6f}}, 40, grey, SM_METAL);     // 回転継手（SARJ）
            const std::vector<Vector2> sq = {{1.35f, 1.35f}, {-1.35f, 1.35f}, {-1.35f, -1.35f}, {1.35f, -1.35f}};
            IssTruss(mb, X(27.4f), X(34.6f), 0, 0, sq, 4, truss);
            IssTruss(mb, X(34.6f), X(38.0f), 0, 0, {{1.0f, 1.0f}, {-1.0f, 1.0f}, {-1.0f, -1.0f}, {1.0f, -1.0f}}, 2, truss);   // S5・P5
            IssTruss(mb, X(38.0f), X(50.4f), 0, 0, sq, 7, truss);
            for (float x : {ISS_WING_IN, ISS_WING_OUT}) {
                mb.Tube({X(x), 0, -1.3f}, {X(x), 0, 1.3f}, 0.7f, 16, grey, SM_METAL);
                // 電池・電力機器の箱（内側に並ぶ）と、その放熱板（受光面の反対側へ伸ばす。日なたで光に対して縁を向ける）
                mb.Box({X(x - 3.6f), -0.2f, 0}, {1.5f, 0.75f, 1.25f}, white, SM_PAINT);
                for (int k = -1; k <= 1; k++) mb.Box({X(x - 3.6f) + k * 0.95f, 0.6f, 0}, {0.4f, 0.12f, 1.05f}, silver, SM_METAL);
                for (int k = 0; k < 7; k++) {
                    float cy = -2.9f - k * 1.85f;
                    mb.Box({X(x - 3.6f), cy, 0}, {0.05f, 0.88f, 1.7f}, rad, SM_PAINT);
                    mb.Strut({X(x - 3.6f), cy - 0.92f, -1.7f}, {X(x - 3.6f), cy - 0.92f, 1.7f}, 0.05f, grey, SM_METAL);
                }
                mb.Strut({X(x - 3.6f), -0.9f, 0.6f}, {X(x - 3.6f), -2.0f, 0.6f}, 0.06f, grey, SM_METAL);
                mb.Strut({X(x - 3.6f), -0.9f, -0.6f}, {X(x - 3.6f), -2.0f, -0.6f}, 0.06f, grey, SM_METAL);
            }
        }
        return;
    }

    // ---- 前後に並ぶモジュール（前から）
    pma({0, y, Z(11.15f)}, F);                                                   // PMA-2 と、その先のドッキング口 IDA-2
    mb.Lathe({0, y, Z(13.0f)}, F, {{0, 0.8f}, {0.3f, 0.8f}, {0.3f, 0.62f}, {0.5f, 0.62f}}, 28, silver, SM_METAL);
    module({0, y, Z(4.45f)}, F, 6.7f, 2.2f, silver, 4);                            // ハーモニー
    module({0, y, Z(-4.05f)}, F, 8.5f, 2.15f, silver, 6);                          // デスティニー
    mb.Lathe({0, y - 2.1f, Z(-1.6f)}, D, {{0, 0.42f}, {0.12f, 0.42f}}, 20, dark, SM_METAL);   // 観測窓
    module({0, y, Z(-9.52f)}, F, 5.47f, 2.28f, silver, 3);                         // ユニティ
    pma({0, y, Z(-9.52f)}, A);                                                    // PMA-1
    {   // ザーリャ: 前に球形のドッキング区画、胴は直径 2.9 m、両側の細長い燃料タンクを含めて 4.1 m
        Vector3 o = {0, y, Z(-11.38f)};
        mb.Lathe(o, A, {{0, 0.75f}, {0.4f, 1.05f}, {1.0f, 1.2f}, {1.7f, 1.2f}, {2.2f, 1.0f}}, 32, beige, SM_PAINT);
        mb.Lathe(o, A, {{2.2f, 1.1f}, {2.9f, 1.45f}, {10.4f, 1.45f}, {11.3f, 1.2f}, {12.56f, 1.1f}}, 40, white, SM_PAINT);
        for (float s : {3.0f, 5.4f, 7.8f, 10.3f}) mb.Lathe(o, A, {{s - 0.05f, 1.49f}, {s + 0.05f, 1.49f}}, 40, grey, SM_METAL);
        for (int k = 0; k < 8; k++) {   // 燃料タンク 16 本のうち、外から見える並び
            float a = PI / 8 + PI / 4 * k;
            if (fabsf(cosf(a)) < 0.5f) continue;
            for (int e = 0; e < 2; e++)
                mb.Lathe({cosf(a) * 1.72f, y + sinf(a) * 1.72f, o.z + 3.3f + e * 3.5f}, A, {{0, 0.12f}, {0.2f, 0.3f}, {2.9f, 0.3f}, {3.1f, 0.12f}}, 14, silver, SM_METAL);
        }
        for (int s = -1; s <= 1; s += 2) {   // 2007 年にたたんだ太陽電池
            mb.Tube({s * 1.4f, y, o.z + 3.0f}, {s * 2.5f, y, o.z + 3.0f}, 0.1f, 8, grey, SM_METAL);
            mb.Box({s * 2.75f, y, o.z + 3.0f}, {0.28f, 0.3f, 1.65f}, dark, SM_PAINT);
        }
        // ラスヴェット（前の地球の側の口。長さ 6 m・直径 2.35 m）
        Vector3 q = {0, y - 1.15f, o.z + 1.35f};
        mb.Lathe(q, D, {{0, 0.7f}, {0.5f, 0.8f}, {0.9f, 1.17f}, {4.9f, 1.17f}, {5.4f, 0.8f}, {6.0f, 0.7f}}, 32, white, SM_PAINT);
        for (float s : {1.0f, 2.9f, 4.8f}) mb.Lathe(q, D, {{s - 0.04f, 1.2f}, {s + 0.04f, 1.2f}}, 32, grey, SM_METAL);
        mb.Box({0, q.y - 3.2f, q.z + 1.35f}, {0.6f, 1.1f, 0.2f}, silver, SM_PAINT);
    }
    {   // ズヴェズダ: 球形の移乗区画、直径 2.9 m と 4.2 m の作業区画、エンジンのある後ろの区画
        Vector3 o = {0, y, Z(-23.94f)};
        mb.Lathe(o, A, {{0, 0.75f}, {0.4f, 1.0f}, {0.9f, 1.12f}, {1.9f, 1.12f}, {2.6f, 0.95f}}, 32, beige, SM_PAINT);
        mb.Lathe(o, A, {{2.6f, 1.2f}, {2.9f, 1.45f}, {6.4f, 1.45f}, {7.6f, 2.1f}, {12.5f, 2.1f}, {13.0f, 1.9f}}, 40, white, SM_PAINT);
        for (float s : {3.0f, 6.3f}) mb.Lathe(o, A, {{s - 0.05f, 1.49f}, {s + 0.05f, 1.49f}}, 40, grey, SM_METAL);
        for (float s : {7.7f, 10.4f, 12.4f}) mb.Lathe(o, A, {{s - 0.05f, 2.14f}, {s + 0.05f, 2.14f}}, 40, grey, SM_METAL);
        mb.Lathe(o, A, {{12.9f, 0.75f}, {13.2f, 0.75f}}, 24, dark, SM_METAL);
        for (int s = -1; s <= 1; s += 2) {
            mb.Lathe({s * 1.25f, y - 0.6f, o.z + 12.9f}, A, {{0, 0.2f}, {0.45f, 0.42f}}, 16, dark, SM_METAL);              // 主エンジン
            mb.Tube({s * 1.9f, y, Z(-23.94f) + 10.56f}, {s * 2.3f, y, Z(-23.94f) + 10.56f}, 0.25f, 12, grey, SM_METAL);     // 翼の付け根
            mb.Box({s * 1.5f, y + 1.55f, o.z + 9.0f}, {0.35f, 0.12f, 0.9f}, silver, SM_METAL);
        }
        mb.Tube({0, y + 2.0f, o.z + 11.4f}, {0, y + 3.3f, o.z + 11.8f}, 0.05f, 6, grey, SM_METAL);                       // 中継衛星へのアンテナ
        mb.Dish({0, y + 3.4f, o.z + 11.8f}, {0, 1, 0.3f}, 0.55f, 0.15f, white, SM_PAINT);
        // ポイスク（天頂の側。長さ 4.05 m・直径 2.55 m）
        Vector3 q = {0, y + 1.05f, o.z + 1.4f};
        mb.Lathe(q, U, {{0, 0.7f}, {0.5f, 0.8f}, {1.0f, 1.27f}, {2.9f, 1.27f}, {3.5f, 0.85f}, {4.05f, 0.7f}}, 32, beige, SM_PAINT);
        for (int s = -1; s <= 1; s += 2) mb.Lathe({s * 1.2f, q.y + 1.95f, q.z}, {(float)s, 0, 0}, {{0, 0.55f}, {0.12f, 0.5f}}, 20, grey, SM_METAL);   // 船外へのハッチ
    }
    {   // ナウカ（ズヴェズダの地球の側。長さ 13.12 m・直径 4.25 m）と、先端のプリチャル（直径 3.3 m の球形の結合区画）
        Vector3 o = {0, y - 1.05f, ISS_NK_Z - 1.0f};
        mb.Lathe(o, D, {{0, 0.75f}, {0.5f, 1.05f}, {1.1f, 1.2f}, {1.9f, 1.2f}, {2.3f, 1.45f}, {5.2f, 1.45f}, {6.2f, 2.1f}, {11.4f, 2.1f}, {12.3f, 1.4f}, {13.12f, 0.8f}}, 40, white, SM_PAINT);
        for (float s : {2.4f, 5.1f}) mb.Lathe(o, D, {{s - 0.05f, 1.49f}, {s + 0.05f, 1.49f}}, 40, grey, SM_METAL);
        for (float s : {6.3f, 8.8f, 11.3f}) mb.Lathe(o, D, {{s - 0.05f, 2.14f}, {s + 0.05f, 2.14f}}, 40, grey, SM_METAL);
        for (int s = -1; s <= 1; s += 2) mb.Tube({s * 1.4f, ISS_NK_Y, o.z}, {s * 2.0f, ISS_NK_Y, o.z}, 0.2f, 12, grey, SM_METAL);   // 翼の付け根
        for (int k = 0; k < 3; k++) mb.Box({0, o.y - 7.2f - k * 1.6f, o.z + 2.75f}, {1.4f, 0.75f, 0.04f}, rad, SM_PAINT);      // 放熱板
        // 欧州のロボットアーム（長さ 11.3 m。たたんだ置き方は目安）
        mb.Tube({1.55f, o.y - 6.4f, o.z - 1.75f}, {1.55f, o.y - 11.4f, o.z - 1.75f}, 0.13f, 10, white, SM_PAINT);
        mb.Tube({1.15f, o.y - 6.4f, o.z - 2.1f}, {1.15f, o.y - 11.4f, o.z - 2.1f}, 0.13f, 10, white, SM_PAINT);
        mb.Tube({1.55f, o.y - 11.4f, o.z - 1.75f}, {1.15f, o.y - 11.4f, o.z - 2.1f}, 0.17f, 10, grey, SM_METAL);
        Vector3 q = {0, o.y - 13.12f, o.z};
        mb.Lathe(q, D, {{0, 0.8f}, {0.7f, 0.9f}, {1.1f, 1.3f}, {1.7f, 1.6f}, {2.5f, 1.65f}, {3.3f, 1.55f}, {3.9f, 1.2f}, {4.3f, 0.75f}, {4.91f, 0.72f}}, 32, white, SM_PAINT);
        for (Vector3 d : {F, A, R, L}) mb.Lathe({q.x + d.x * 1.5f, q.y - 2.5f, q.z + d.z * 1.5f}, d, {{0, 0.75f}, {0.4f, 0.72f}, {0.5f, 0.55f}}, 24, silver, SM_METAL);
    }
    // ---- ハーモニーの左右と上: コロンバス（右舷）、きぼう（左舷）、PMA-3
    const float zh = Z(8.9f);
    port({0, y, zh}, R, 2.0f, 0.45f, false);
    module({2.45f, y, zh}, R, 6.9f, 2.25f, silver, 5);
    for (int k = 0; k < 2; k++) mb.Box({9.75f, y + (k ? 1.2f : -1.2f), zh}, {0.55f, 0.6f, 0.7f}, white, SM_PAINT);                 // 船外の実験装置
    port({0, y, zh}, L, 2.0f, 0.45f, false);
    module({-2.45f, y, zh}, L, 11.2f, 2.2f, silver, 8);                                                                              // きぼう船内実験室
    module({-6.0f, y + 2.15f, zh}, U, 3.9f, 2.2f, silver, 3);                                                                        // 船内保管室
    for (float dx : {-0.75f, 0.75f}) mb.Lathe({-13.6f, y + 0.55f, zh + dx}, L, {{0, 0.32f}, {0.1f, 0.32f}}, 20, glass, SM_GLASS);      // 窓 2 つ
    mb.Lathe({-13.6f, y - 0.7f, zh}, L, {{0, 0.8f}, {0.3f, 0.8f}}, 24, grey, SM_METAL);                                                // エアロック
    mb.Box({-16.7f, y - 1.2f, zh}, {2.8f, 1.0f, 2.4f}, white, SM_PAINT);                                                              // 船外実験プラットフォーム
    for (int k = 0; k < 4; k++)
        for (int s = -1; s <= 1; s += 2)
            mb.Box({-14.7f - k * 1.35f, y - 0.95f, zh + s * 3.0f}, {0.5f, 0.6f, 0.65f}, (k + (s > 0)) & 1 ? gold : silver, (k + (s > 0)) & 1 ? SM_METAL : SM_PAINT);
    mb.Tube({-13.3f, y + 1.7f, zh - 0.9f}, {-14.2f, y + 2.0f, zh - 0.9f}, 0.2f, 12, white, SM_PAINT);                                  // ロボットアーム 9.9 m
    mb.Tube({-14.2f, y + 2.0f, zh - 0.9f}, {-17.9f, y + 3.4f, zh - 0.9f}, 0.14f, 10, white, SM_PAINT);
    mb.Tube({-17.9f, y + 3.4f, zh - 0.9f}, {-19.6f, y + 0.4f, zh - 0.9f}, 0.14f, 10, white, SM_PAINT);
    mb.Tube({-19.6f, y + 0.4f, zh - 0.9f}, {-20.2f, y - 0.4f, zh - 0.9f}, 0.18f, 10, grey, SM_METAL);
    port({0, y, zh}, U, 2.0f, 0.35f, false);
    pma({0, y + 2.35f, zh}, U);
    mb.Lathe({0, y + 4.2f, zh}, U, {{0, 0.8f}, {0.3f, 0.8f}, {0.3f, 0.62f}, {0.5f, 0.62f}}, 28, silver, SM_METAL);
    port({0, y, zh}, D, 2.0f, 0.35f, true);
    // ---- ユニティの左右と上: クエスト（右舷）、トランクウィリティー（左舷）、Z1 トラス
    const float zu = Z(-7.0f);
    port({0, y, zu}, R, 2.05f, 0.4f, false);
    mb.Lathe({2.45f, y, zu}, R, {{0, 1.0f}, {0.3f, 1.3f}, {0.8f, 2.0f}, {2.9f, 2.0f}, {3.4f, 1.2f}}, 36, silver, SM_PAINT);              // クエスト（装備の区画）
    mb.Lathe({2.45f, y, zu}, R, {{3.3f, 1.0f}, {5.5f, 1.0f}}, 28, white, SM_PAINT);                                                     // 船外へ出る区画
    for (int k = 0; k < 4; k++) {                                                                                                     // 酸素・窒素のタンク
        float a = PI / 4 + PI / 2 * k;
        mb.Lathe({3.5f, y + sinf(a) * 2.35f, zu + cosf(a) * 2.35f}, R, {{0, 0.15f}, {0.2f, 0.45f}, {1.3f, 0.45f}, {1.5f, 0.15f}}, 18, white, SM_PAINT);
    }
    port({0, y, zu}, L, 2.05f, 0.4f, false);
    module({-2.45f, y, zu}, L, 6.7f, 2.24f, silver, 4);                                                                               // トランクウィリティー
    mb.Lathe({-9.15f, y, zu}, L, {{0, 1.0f}, {0.3f, 1.0f}, {0.5f, 1.05f}, {1.6f, 1.05f}, {1.9f, 0.7f}}, 28, white, SM_PAINT);            // ビショップ・エアロック
    {
        const float xt = -7.0f;
        port({xt, y, zu}, D, 2.0f, 0.3f, false);                                                                                      // キューポラ（直径 3 m・高さ 1.5 m、窓 7 枚）
        mb.Lathe({xt, y - 2.3f, zu}, D, {{0, 1.45f}, {0.55f, 1.5f}}, 36, white, SM_PAINT);
        mb.Prism({xt, y - 2.8f, zu}, {xt, y - 2.95f, zu}, 1.45f, 6, 0, grey, SM_METAL);
        for (int k = 0; k < 6; k++) {
            float a0 = PI / 3 * k, a1 = PI / 3 * (k + 1), am = (a0 + a1) / 2;
            Vector3 t = {-sinf(am), 0, cosf(am)}, n = {cosf(am), 0, sinf(am)};
            Vector3 c = {xt + n.x * 1.02f, y - 3.33f, zu + n.z * 1.02f}, up = Vector3Normalize(Vector3{n.x * 0.55f, 0.75f, n.z * 0.55f});
            Vector3 out = Vector3CrossProduct(t, up);
            if (Vector3DotProduct(out, n) < 0) out = Vector3Negate(out);
            mb.OBox(c, Vector3Scale(t, 0.62f), Vector3Scale(up, 0.46f), Vector3Scale(out, 0.05f), silver, SM_METAL);
            mb.OBox(Vector3Add(c, Vector3Scale(out, 0.03f)), Vector3Scale(t, 0.46f), Vector3Scale(up, 0.34f), Vector3Scale(out, 0.04f), glass, SM_GLASS);
        }
        mb.Lathe({xt, y - 3.55f, zu}, D, {{0, 0.72f}, {0.18f, 0.62f}}, 28, silver, SM_METAL);
        mb.Lathe({xt, y - 3.7f, zu}, D, {{0, 0.42f}, {0.06f, 0.42f}}, 28, glass, SM_GLASS);
        port({xt, y, zu}, F, 2.0f, 0.4f, false);
        module({xt, y, zu - 2.4f}, F, 6.6f, 2.28f, silver, 5);                                                                       // レオナルド
        port({xt, y, zu}, A, 2.0f, 0.3f, false);
        mb.Lathe({xt, y, zu + 2.3f}, A, {{0, 0.9f}, {0.4f, 1.3f}, {0.8f, 1.6f}, {3.3f, 1.6f}, {3.8f, 1.2f}, {4.0f, 0.8f}}, 32, white, SM_PAINT);   // ビーム（膨らむ区画）
        for (int k = 1; k < 5; k++) mb.Lathe({xt, y, zu + 2.3f + 0.6f * k}, A, {{0.2f, 1.63f}, {0.26f, 1.63f}}, 32, grey, SM_PAINT);
    }
    port({0, y, zu}, D, 2.05f, 0.35f, true);
    port({0, y, zu}, U, 2.05f, 0.35f, false);
    mb.Box({0, y + 4.1f, zu}, {1.7f, 1.6f, 1.7f}, silver, SM_PAINT);                                                                  // Z1 トラス
    for (int k = 0; k < 4; k++) mb.Lathe({k & 1 ? 0.8f : -0.8f, y + (k & 2 ? 4.9f : 3.4f), zu + 1.7f}, A, {{0, 0.62f}, {0.35f, 0.55f}}, 20, white, SM_PAINT);   // ジャイロ 4 基
    mb.Tube({0, y + 5.7f, zu}, {0, y + 9.2f, zu + 0.6f}, 0.07f, 8, grey, SM_METAL);
    mb.Dish({0, y + 9.4f, zu + 0.6f}, {0.2f, 1, -0.2f}, 0.92f, 0.25f, white, SM_PAINT);                                                 // 高利得アンテナ（直径 1.8 m）
    // ---- トラスの中央（S3〜P3）
    const std::vector<Vector2> hex = {{2.15f, 0.9f}, {0.4f, 2.2f}, {-2.0f, 1.2f}, {-2.0f, -1.2f}, {0.4f, -2.2f}, {2.15f, -0.9f}};
    IssTruss(mb, -6.7f, 6.7f, ISS_TY, ISS_TZ, hex, 6, truss);
    for (int s = -1; s <= 1; s += 2) {
        for (int e = -1; e <= 1; e += 2) mb.Strut({s * 1.6f, y + 1.9f, ISS_TZ + e * 1.6f}, {s * 2.2f, ISS_TY - 2.0f, ISS_TZ + e * 1.2f}, 0.1f, grey, SM_METAL);   // デスティニーへの脚
        IssTruss(mb, s * 6.7f, s * 20.4f, ISS_TY, ISS_TZ, hex, 6, truss);
        IssTruss(mb, s * 20.4f, s * 26.9f, ISS_TY, ISS_TZ, {{1.9f, 1.3f}, {-1.9f, 1.5f}, {-1.9f, -1.5f}, {1.9f, -1.3f}}, 3, truss);
        mb.Lathe({s * 26.4f, ISS_TY, ISS_TZ}, {(float)s, 0, 0}, {{0, 1.6f}, {0.5f, 1.6f}}, 40, silver, SM_METAL);
        for (int k = 0; k < 5; k++)                                                                                                  // 機器の箱
            mb.Box({s * (1.4f + k * 1.15f), ISS_TY - 0.3f + 0.5f * (k & 1), ISS_TZ + (k & 1 ? 0.7f : -0.6f)}, {0.48f, 0.7f, 0.6f}, k % 3 ? silver : white, SM_PAINT);
        mb.Box({s * 9.2f, ISS_TY - 0.2f, ISS_TZ}, {0.8f, 1.1f, 1.1f}, white, SM_PAINT);
        mb.Lathe({s * 17.8f, ISS_TY, ISS_TZ - 0.2f}, {(float)s, 0, 0}, {{-1.0f, 0.4f}, {-0.6f, 0.95f}, {0.6f, 0.95f}, {1.0f, 0.4f}}, 24, white, SM_PAINT);        // アンモニア・窒素のタンク
        // 大きな放熱板 3 枚（1 枚 23 × 3.4 m、8 段。後ろへ伸ばす）
        mb.Box({s * 13.5f, ISS_TY - 0.2f, ISS_TZ + 2.5f}, {5.6f, 0.35f, 0.35f}, grey, SM_METAL);
        for (int k = -1; k <= 1; k++) {
            float x = s * 13.5f + k * 3.75f;
            for (int j = 0; j < 8; j++) mb.Box({x, ISS_TY - 0.2f, ISS_TZ + 4.4f + j * 2.85f}, {1.7f, 0.06f, 1.36f}, rad, SM_PAINT);
            for (int e = -1; e <= 1; e += 2) mb.Strut({x + e * 0.9f, ISS_TY - 0.32f, ISS_TZ + 2.8f}, {x + e * 0.9f, ISS_TY - 0.32f, ISS_TZ + 25.7f}, 0.05f, grey, SM_METAL);
        }
        for (int e = -1; e <= 1; e += 2) {                                                                                           // 交換部品の台（ELC。上下に 1 枚ずつ）
            float yy = ISS_TY + e * 2.6f;
            if (s > 0 && e > 0) continue;                                                                                             // 右舷の上は AMS-02
            mb.Box({s * 23.4f, yy, ISS_TZ}, {2.2f, 0.12f, 2.1f}, grey, SM_METAL);
            for (int k = 0; k < 5; k++)
                mb.Box({s * (21.9f + (k % 3) * 1.45f), yy + e * 0.55f, ISS_TZ + (k < 3 ? -1.0f : 0.95f)}, {0.6f, 0.42f, 0.7f}, k & 1 ? silver : white, SM_PAINT);
        }
        for (int e = 0; e < 2; e++) mb.Strut({s * 0.2f, ISS_TY - 1.5f + e * 1.2f, ISS_TZ - 2.35f}, {s * 26.0f, ISS_TY - 1.5f + e * 1.2f, ISS_TZ - 2.35f}, 0.06f, silver, SM_METAL);   // 台車のレール
    }
    mb.Lathe({23.6f, ISS_TY + 2.0f, ISS_TZ}, U, {{0, 1.2f}, {0.5f, 1.8f}, {2.0f, 1.8f}, {2.8f, 1.3f}}, 24, silver, SM_METAL);             // AMS-02（反物質などの観測装置）
    for (int k = 0; k < 4; k++) mb.Box({23.6f + (k & 1 ? 1.9f : -1.9f), ISS_TY + 3.1f, ISS_TZ + (k & 2 ? 1.2f : -1.2f)}, {0.05f, 1.1f, 0.9f}, white, SM_PAINT);
    // 台車（5.7 × 4.5 × 2.9 m）とカナダアーム2（長さ 17.6 m・太さ 0.36 m）、デクスター。置き場所と曲げ方は目安
    mb.Box({3.6f, ISS_TY - 0.6f, ISS_TZ - 3.0f}, {2.1f, 1.3f, 0.5f}, silver, SM_METAL);
    {
        const Vector3 j[] = {{3.6f, ISS_TY + 0.3f, ISS_TZ - 3.6f}, {3.6f, ISS_TY + 0.6f, ISS_TZ - 5.0f}, {9.0f, ISS_TY + 5.0f, ISS_TZ - 6.2f}, {15.4f, ISS_TY + 1.8f, ISS_TZ - 6.6f}, {15.9f, ISS_TY + 0.4f, ISS_TZ - 6.6f}};
        for (int k = 0; k < 4; k++) mb.Tube(j[k], j[k + 1], 0.18f, 14, white, SM_PAINT);
        for (int k = 0; k < 5; k++) mb.Lathe({j[k].x, j[k].y, j[k].z + 0.35f}, F, {{0, 0.26f}, {0.7f, 0.26f}}, 16, k == 4 ? dark : grey, SM_METAL);
    }
    mb.Tube({1.0f, ISS_TY - 0.6f, ISS_TZ - 3.2f}, {1.0f, ISS_TY - 0.6f, ISS_TZ - 5.4f}, 0.3f, 12, white, SM_PAINT);
    for (int s = -1; s <= 1; s += 2) {
        mb.Tube({1.0f + s * 0.4f, ISS_TY - 0.4f, ISS_TZ - 5.2f}, {1.0f + s * 1.1f, ISS_TY - 1.6f, ISS_TZ - 5.4f}, 0.12f, 10, white, SM_PAINT);
        mb.Tube({1.0f + s * 1.1f, ISS_TY - 1.6f, ISS_TZ - 5.4f}, {1.0f + s * 0.8f, ISS_TY - 2.9f, ISS_TZ - 5.4f}, 0.1f, 10, white, SM_PAINT);
    }
    (void)black;
}

// ハッブル宇宙望遠鏡。-Z が筒の先（開口）、±X が太陽電池、±Y が高利得アンテナ。寸法は NASA の Media Reference Guide: 長さ 13.2 m、
// 前の筒（遮光筒・前部シェル、各 4 m）は直径 3.1 m、後ろ（機器の区画 1.5 m と後部シュラウド）は 4.2 m、ふたは直径 3 m で最大 105° 開く。
// 太陽電池は 1 枚 7.1 × 2.6 m。手すり・扉・止め具の細かい位置は目安
const float HST_WING_Z = -0.4f;
inline void HubbleParts(ShipMeshBuilder& mb, int part) {
    const Color foil = {204, 206, 212, 255}, foil2 = {188, 191, 198, 255}, white = {228, 228, 224, 255}, grey = {140, 143, 150, 255},
                dark = {44, 46, 52, 255}, black = {14, 14, 17, 255}, rail = {206, 172, 52, 255}, cell = {30, 38, 78, 255}, line = {120, 126, 146, 255},
                back = {176, 176, 172, 255};
    const Vector3 A = {0, 0, 1}, F = {0, 0, -1};
    if (part == PM_HUBBLE_WING) {   // 受光面が +Y。原点は回転の軸の上
        for (int s = -1; s <= 1; s += 2) {
            mb.Tube({s * 1.5f, 0, 0}, {s * 2.75f, 0, 0}, 0.09f, 12, grey, SM_METAL);
            mb.Lathe({s * 2.55f, 0, 0}, {(float)s, 0, 0}, {{0, 0.16f}, {0.2f, 0.16f}}, 16, dark, SM_METAL);
            const float x = s * 4.1f, w = 1.3f, h = 3.55f;
            mb.Box({x, -0.03f, 0}, {w, 0.012f, h}, back, SM_PAINT);
            for (int k = 0; k < 4; k++) {     // 枠の中に 4 枚ずつ 2 列
                float z = -h + h / 4 + k * h / 2;
                for (int e = -1; e <= 1; e += 2) {
                    mb.Quad({x + e * w / 2, 0.002f, z}, {0, 0, h / 4 - 0.035f}, {w / 2 - 0.035f, 0, 0}, cell, SM_GLASS);
                    for (int j = 1; j < 8; j++) mb.Quad({x + e * w / 2, 0.007f, z - h / 4 + j * h / 16}, {0, 0, 0.006f}, {w / 2 - 0.035f, 0, 0}, line, SM_PAINT);
                    for (int j = 1; j < 5; j++) mb.Quad({x + e * w / 2 - w / 2 + j * w / 5, 0.007f, z}, {0, 0, h / 4 - 0.035f}, {0.005f, 0, 0}, line, SM_PAINT);
                }
            }
            for (int e = -1; e <= 1; e++) mb.Strut({x + e * w, -0.02f, -h}, {x + e * w, -0.02f, h}, 0.03f, grey, SM_METAL);
            for (int k = 0; k <= 4; k++) mb.Strut({x - w, -0.02f, -h + k * h / 2}, {x + w, -0.02f, -h + k * h / 2}, 0.03f, grey, SM_METAL);
        }
        return;
    }
    // 筒の外側と、開口の内側（黒い遮光板の輪と、奥の副鏡・主鏡）
    mb.Lathe({0, 0, -6.6f}, A, {{4.0f, 1.55f}, {8.0f, 1.55f}}, 48, foil, SM_METAL);
    {
        std::vector<std::vector<Vector3>> P(2), Q(2);
        for (int i = 0; i < 48; i++) {
            float a = 2 * PI * i / 48, c = cosf(a), n = sinf(a);
            P[0].push_back({c * 1.55f, n * 1.55f, -6.6f}); P[1].push_back({c * 1.55f, n * 1.55f, -2.6f});
            Q[0].push_back({c * 1.5f, n * 1.5f, -2.65f}); Q[1].push_back({c * 1.5f, n * 1.5f, -6.6f});
        }
        mb.Grid(P, true, std::vector<std::vector<Color>>(2, std::vector<Color>(48, foil)), SM_METAL);
        mb.Grid(Q, true, std::vector<std::vector<Color>>(2, std::vector<Color>(48, black)), SM_PAINT);
        for (int k = 0; k < 10; k++) mb.Revolve(0, 0, {{-6.5f + k * 0.4f, 1.5f}, {-6.48f + k * 0.4f, 1.34f}}, 40, {24, 24, 28, 255}, SM_PAINT);
        mb.Revolve(0, 0, {{-6.62f, 1.5f}, {-6.62f, 1.58f}, {-6.5f, 1.58f}}, 48, grey, SM_METAL);
        mb.Disc({0, 0, -2.64f}, F, 1.5f, 40, black, SM_PAINT);
        mb.Disc({0, 0, -2.68f}, F, 1.2f, 40, {46, 52, 64, 255}, SM_GLASS);                      // 主鏡（直径 2.4 m。実際はもっと奥）
        mb.Lathe({0, 0, -2.72f}, F, {{0, 0.22f}, {1.6f, 0.16f}}, 20, black, SM_PAINT);
        mb.Lathe({0, 0, -5.0f}, F, {{0, 0.2f}, {0.35f, 0.2f}}, 20, black, SM_PAINT);                 // 副鏡
        for (int k = 0; k < 4; k++) {
            float a = PI / 4 + PI / 2 * k;
            mb.Strut({cosf(a) * 0.2f, sinf(a) * 0.2f, -5.2f}, {cosf(a) * 1.48f, sinf(a) * 1.48f, -5.2f}, 0.02f, dark, SM_METAL);
        }
    }
    for (float z : {-5.7f, -4.6f, -3.6f, -2.6f, -1.6f, 0.9f}) mb.Revolve(0, 0, {{z - 0.04f, 1.56f}, {z - 0.04f, 1.585f}, {z + 0.04f, 1.585f}, {z + 0.04f, 1.56f}}, 48, foil2, SM_METAL);   // ふたのない輪（筒の中が見えるように）
    // ふた（105° 開いた形）
    {
        const float a = 105 * DEG2RAD, c = cosf(a), n = sinf(a);
        const Vector3 h = {0, 1.62f, -6.62f}, d = {0, -c, -n}, o = {0, -n, c};    // 閉じた向き (0,-1,0) から前へ開く
        Vector3 m = Vector3Add(h, Vector3Scale(d, 1.6f));
        mb.Lathe(m, o, {{-0.04f, 1.5f}, {0.04f, 1.5f}}, 40, foil, SM_METAL);
        mb.Disc(Vector3Add(m, Vector3Scale(o, 0.05f)), o, 1.42f, 40, black, SM_PAINT);
        for (int k = -1; k <= 1; k += 2) mb.Strut({k * 0.4f, 1.5f, -6.45f}, {k * 0.4f, h.y + d.y * 0.4f, h.z + d.z * 0.4f}, 0.05f, grey, SM_METAL);
    }
    // 機器の区画（12 の面。扉ごとに分かれる）と後部シュラウド
    mb.Lathe({0, 0, 1.4f}, A, {{-0.02f, 1.55f}, {0.0f, 2.0f}, {0.02f, 2.0f}}, 48, foil2, SM_METAL);
    mb.Prism({0, 0, 1.4f}, {0, 0, 2.95f}, 2.16f, 12, PI / 12, foil2, SM_METAL);
    for (int k = 0; k < 12; k++) {
        float a = PI / 6 * k, r = 2.095f;
        Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
        mb.OBox({n.x * r, n.y * r, 2.18f}, Vector3Scale(n, 0.02f), Vector3Scale(t, 0.48f), {0, 0, 0.66f}, k % 3 == 1 ? white : foil, SM_METAL);
        mb.OBox({n.x * (r + 0.03f), n.y * (r + 0.03f), 2.18f}, Vector3Scale(n, 0.015f), Vector3Scale(t, 0.02f), {0, 0, 0.3f}, rail, SM_PAINT);
    }
    mb.Lathe({0, 0, 2.95f}, A, {{0, 2.1f}, {3.45f, 2.1f}, {3.65f, 1.95f}}, 56, foil, SM_METAL);
    for (float z : {3.05f, 4.1f, 5.2f, 6.3f}) mb.Lathe({0, 0, z}, A, {{-0.04f, 2.135f}, {0.04f, 2.135f}}, 56, foil2, SM_METAL);
    for (int k = 0; k < 4; k++) {   // 観測装置を入れ替える扉
        float a = PI / 4 + PI / 2 * k;
        Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
        mb.OBox({n.x * 2.1f, n.y * 2.1f, 4.65f}, Vector3Scale(n, 0.05f), Vector3Scale(t, 0.45f), {0, 0, 1.35f}, foil2, SM_METAL);
        for (int e = -1; e <= 1; e += 2) mb.Strut({n.x * 2.2f + t.x * e * 0.62f, n.y * 2.2f + t.y * e * 0.62f, 3.2f}, {n.x * 2.2f + t.x * e * 0.62f, n.y * 2.2f + t.y * e * 0.62f, 6.2f}, 0.018f, rail, SM_PAINT);
    }
    mb.Disc({0, 0, 6.61f}, A, 1.9f, 48, grey, SM_METAL);
    mb.Lathe({0, 0, 6.6f}, A, {{0, 0.95f}, {0.18f, 0.95f}}, 32, dark, SM_METAL);                       // 2009 年に付けた、後の宇宙船のための結合の輪
    for (int k = 0; k < 3; k++) {
        float a = PI / 2 + 2 * PI * k / 3;
        mb.Box({cosf(a) * 1.5f, sinf(a) * 1.5f, 6.68f}, {0.1f, 0.1f, 0.08f}, white, SM_PAINT);
    }
    // 筒の手すり・磁気トルカ・太陽電池の付け根・高利得アンテナ（直径 1.3 m）
    for (int k = 0; k < 6; k++) {
        float a = PI / 6 + PI / 3 * k, c = cosf(a), n = sinf(a);
        mb.Strut({c * 1.66f, n * 1.66f, -6.2f}, {c * 1.66f, n * 1.66f, 1.1f}, 0.018f, rail, SM_PAINT);
        for (int j = 0; j < 5; j++) mb.Strut({c * 1.55f, n * 1.55f, -6.0f + j * 1.7f}, {c * 1.66f, n * 1.66f, -6.0f + j * 1.7f}, 0.015f, rail, SM_PAINT);
    }
    for (int k = 0; k < 4; k++) {
        float a = PI / 4 + PI / 2 * k + 0.2f;
        mb.Tube({cosf(a) * 1.68f, sinf(a) * 1.68f, -2.3f}, {cosf(a) * 1.68f, sinf(a) * 1.68f, 0.2f}, 0.05f, 10, dark, SM_METAL);
    }
    for (int s = -1; s <= 1; s += 2) {
        mb.Box({s * 1.6f, 0, HST_WING_Z}, {0.16f, 0.26f, 0.3f}, grey, SM_METAL);
        mb.Box({0, s * 1.62f, 0.9f}, {0.16f, 0.12f, 0.2f}, grey, SM_METAL);
        mb.Tube({0, s * 1.7f, 0.9f}, {0, s * 4.35f, 0.5f}, 0.045f, 10, grey, SM_METAL);
        mb.Lathe({0, s * 4.35f, 0.5f}, F, {{-0.12f, 0.1f}, {0.2f, 0.1f}}, 14, dark, SM_METAL);
        mb.Dish({0, s * 4.35f, 0.18f}, {0, s * 0.3f, -1}, 0.65f, 0.16f, white, SM_PAINT);
        mb.Strut({0, s * 4.35f, 0.3f}, {0, s * 4.45f, -0.15f}, 0.025f, grey, SM_METAL);
    }
    mb.Tube({0.9f, 1.3f, -6.3f}, {1.15f, 1.65f, -6.3f}, 0.05f, 8, white, SM_PAINT);                   // 低利得アンテナ
}

// ジェイムズ・ウェッブ宇宙望遠鏡。-Z が太陽の向き、+Y が望遠鏡の向く向き（太陽と直角。実際は 85〜135° の間で変わる）、+Z が日よけの陰。
// 寸法は NASA の Media Kit: 主鏡 6.5 m（平行な辺の間が 1.32 m の六角形 18 枚）、副鏡 0.74 m と長さ 7.6 m の支柱 3 本、日よけ 21.2 × 14.2 m・
// 5 層（太陽の側ほど大きく平らで、中心ほど間が狭い）。主鏡の曲率半径 15.9 m。日よけの角の丸み、塔・本体・太陽電池の大きさは目安
inline void JwstParts(ShipMeshBuilder& mb) {
    const Color pink = {188, 166, 184, 255}, silver = {206, 206, 214, 255}, gold = {232, 182, 62, 255}, black = {22, 22, 26, 255}, dark = {48, 50, 56, 255},
                grey = {150, 153, 160, 255}, white = {226, 226, 224, 255}, cell = {30, 38, 80, 255}, line = {112, 118, 140, 255}, foil = {186, 188, 196, 255};
    // 日よけ: 6 つの角（左右の腕の先と、前後の台の両端）を結ぶ、辺が少しへこんだ形
    const Vector2 corner[6] = {{7.08f, 0}, {1.7f, 10.6f}, {-1.7f, 10.6f}, {-7.08f, 0}, {-1.7f, -10.6f}, {1.7f, -10.6f}};
    for (int l = 0; l < 5; l++) {
        const float k = 1 - 0.028f * l;
        for (int side = 0; side < 2; side++) {   // 太陽の側と陰の側（太陽に近い 2 層は、太陽の側が桃色がかる）
            const int R = 7, E = 10;
            std::vector<std::vector<Vector3>> P;
            for (int r = 0; r <= R; r++) {
                std::vector<Vector3> row;
                float f = (float)r / R;
                for (int e = 0; e < 6; e++)
                    for (int j = 0; j < E; j++) {
                        float t = (float)j / E, sag = 1 - 0.07f * 4 * t * (1 - t) * (e % 3 == 1 ? 0.25f : 1);
                        Vector2 a = corner[e], b = corner[(e + 1) % 6];
                        float x = (a.x + (b.x - a.x) * t) * sag * k * f, y = (a.y + (b.y - a.y) * t) * sag * k * f;
                        float crease = 0.02f * f * sinf((e * E + j) * 2 * PI / 5) * (l ? 1 : 0.6f);          // 引っ張った膜のしわ
                        row.push_back({x, y, l * (0.10f + 0.24f * f) + crease + side * 0.02f});
                    }
                P.push_back(row);
            }
            Color c = l < 2 && side == 0 ? pink : silver;
            mb.Grid(P, true, std::vector<std::vector<Color>>(R + 1, std::vector<Color>(6 * E, c)), SM_METAL);
        }
    }
    for (int s = -1; s <= 1; s += 2) {
        mb.Tube({0, 0, -0.15f}, {s * 7.05f, 0, -0.15f}, 0.09f, 10, dark, SM_METAL);                    // 左右の腕
        mb.Tube({s * 7.05f, 0, -0.25f}, {s * 6.9f, 0, 1.45f}, 0.05f, 8, grey, SM_METAL);
        mb.Box({0, s * 6.4f, -0.2f}, {1.2f, 4.1f, 0.09f}, {104, 106, 114, 255}, SM_METAL);                              // 前後の台
        mb.Box({0, s * 10.5f, 0.45f}, {1.75f, 0.07f, 0.7f}, dark, SM_METAL);
    }
    mb.OBox({0, -11.5f, -0.35f}, {1.1f, 0, 0}, {0, 0.95f, 0.25f}, {0, -0.005f, 0.02f}, silver, SM_METAL);     // 日光の圧力をつり合わせる板
    // 本体（日よけの太陽の側）、太陽電池、通信のアンテナ
    mb.Box({0, 0, -0.95f}, {1.4f, 1.4f, 0.65f}, foil, SM_METAL);
    for (int k = 0; k < 4; k++) {
        float a = PI / 2 * k;
        Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
        for (int e = -1; e <= 1; e += 2)
            mb.OBox({n.x * 1.42f + t.x * e * 0.68f, n.y * 1.42f + t.y * e * 0.68f, -0.95f}, Vector3Scale(n, 0.02f), Vector3Scale(t, 0.58f), {0, 0, 0.52f}, e > 0 ? white : dark, SM_PAINT);
    }
    mb.Lathe({0, 0, -1.6f}, {0, 0, -1}, {{0, 0.75f}, {0.18f, 0.7f}}, 32, grey, SM_METAL);
    mb.Tube({0, -1.3f, -1.3f}, {0, -2.0f, -1.55f}, 0.08f, 8, grey, SM_METAL);
    for (int k = 0; k < 5; k++) {
        float y = -2.6f - k * 1.2f;
        mb.Box({0, y, -1.6f}, {1.05f, 0.57f, 0.02f}, grey, SM_METAL);
        mb.Quad({0, y, -1.63f}, {0, 0.54f, 0}, {1.0f, 0, 0}, cell, SM_GLASS);
        for (int j = -2; j <= 2; j++) mb.Quad({0, y + j * 0.2f, -1.636f}, {0, 0.006f, 0}, {1.0f, 0, 0}, line, SM_PAINT);
        for (int j = -2; j <= 2; j++) mb.Quad({j * 0.36f, y, -1.636f}, {0, 0.54f, 0}, {0.006f, 0, 0}, line, SM_PAINT);
    }
    mb.Tube({0.8f, 0.9f, -1.6f}, {0.8f, 1.1f, -2.3f}, 0.05f, 8, grey, SM_METAL);
    mb.Dish({0.8f, 1.1f, -2.5f}, {0, 0.1f, -1}, 0.3f, 0.08f, white, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) mb.Lathe({e * 1.0f, -0.9f, -1.6f}, {(float)e * 0.4f, 0, -1}, {{0, 0.12f}, {0.35f, 0.17f}}, 14, dark, SM_METAL);   // 恒星を見る装置
    // 塔と、主鏡の後ろ（観測装置の区画・骨組み）
    const float zc = 5.35f, y0 = -0.6f, R = 15.9f;                   // 主鏡の中心
    mb.Lathe({0, -1.6f, 0.3f}, {0, 0, 1}, {{0, 0.75f}, {1.6f, 0.6f}}, 20, dark, SM_METAL);
    mb.Box({0, y0 - 2.0f, zc - 0.5f}, {1.25f, 1.05f, 1.75f}, black, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) {                                // 放熱板（陰の空へ向ける）
        mb.OBox({e * 1.55f, y0 - 2.1f, zc - 0.4f}, {0.03f, 0, 0}, {0, 0.95f, 0}, {0, 0, 1.6f}, dark, SM_PAINT);
        mb.Strut({e * 1.2f, y0 - 0.95f, zc - 2.2f}, {e * 0.4f, -1.6f, 1.7f}, 0.07f, black, SM_PAINT);
    }
    mb.OBox({0, y0 - 3.1f, zc + 0.3f}, {1.15f, 0, 0}, {0, 0.03f, 0}, {0, 0, 1.3f}, grey, SM_PAINT);
    auto at = [&](float x, float z) {                                 // 主鏡の面の上の点
        return Vector3{x, y0 + (x * x + z * z) / (2 * R), zc + z};
    };
    for (int q = -2; q <= 2; q++)
        for (int r = -2; r <= 2; r++) {
            if (abs(q + r) > 2 || (q == 0 && r == 0)) continue;
            float x = q * 1.325f * 0.8660254f, z = (r + q * 0.5f) * 1.325f;
            Vector3 p = at(x, z), n = Vector3Normalize(Vector3{-x / R, 1, -z / R});
            mb.Prism(Vector3Subtract(p, Vector3Scale(n, 0.1f)), p, 0.7565f, 6, PI / 6, gold, SM_METAL);
            mb.Prism(Vector3Subtract(p, Vector3Scale(n, 0.42f)), Vector3Subtract(p, Vector3Scale(n, 0.14f)), 0.6f, 6, PI / 6, black, SM_PAINT);
        }
    for (int q = -2; q <= 2; q++) {                                   // 鏡を支える骨組み
        float x = q * 1.1475f, h = q == -2 || q == 2 ? 1.7f : 2.7f;
        mb.Strut({x, y0 - 0.35f, zc - h}, {x, y0 - 0.35f, zc + h}, 0.08f, black, SM_PAINT);
    }
    for (int e = -2; e <= 2; e++) mb.Strut({-2.3f, y0 - 0.45f, zc + e * 1.1f}, {2.3f, y0 - 0.45f, zc + e * 1.1f}, 0.07f, black, SM_PAINT);
    mb.Lathe({0, y0 - 0.3f, zc}, {0, 1, 0}, {{0, 0.55f}, {0.45f, 0.45f}, {1.6f, 0.24f}}, 24, black, SM_PAINT);     // 三番目の鏡を収めた黒い筒
    // 副鏡と 3 本の支柱（真上と、真下から左右へ 30°）
    const Vector3 sm = {0, y0 + 7.17f, zc};
    for (float deg : {90.0f, 240.0f, 300.0f}) {
        float a = deg * DEG2RAD, r = deg == 90 ? 3.05f : 2.85f;
        Vector3 b = at(cosf(a) * r, sinf(a) * r);
        mb.Tube(b, {sm.x + cosf(a) * 0.42f, sm.y + 0.12f, sm.z + sinf(a) * 0.42f}, 0.05f, 10, black, SM_PAINT);
        mb.Lathe(b, {0, 1, 0}, {{-0.3f, 0.1f}, {0.12f, 0.1f}}, 12, dark, SM_METAL);
    }
    mb.Lathe(sm, {0, 1, 0}, {{0.02f, 0.45f}, {0.3f, 0.45f}, {0.42f, 0.25f}}, 28, black, SM_PAINT);
    mb.Disc(sm, {0, -1, 0}, 0.37f, 32, gold, SM_METAL);
}

// 太陽電池の板: 中心 c、半分の辺 a・b（a × b が受光面の向き）。na × nb の区画に線を引く
inline void SolarPanel(ShipMeshBuilder& mb, Vector3 c, Vector3 a, Vector3 b, int na, int nb, Color cell, Color back) {
    const Vector3 n = Vector3Normalize(Vector3CrossProduct(a, b)), ua = Vector3Normalize(a), ub = Vector3Normalize(b);
    const Color line = {120, 126, 146, 255};
    auto up = [&](float h) { return Vector3Add(c, Vector3Scale(n, h)); };
    mb.OBox(c, a, b, Vector3Scale(n, 0.012f), back, SM_PAINT);
    mb.Quad(up(0.014f), Vector3Scale(a, 1 - 0.02f / Vector3Length(a)), Vector3Scale(b, 1 - 0.02f / Vector3Length(b)), cell, SM_PAINT);   // ガラスの材質だと、正面から見た時に板全体が白く光る
    for (int i = 1; i < na; i++) mb.Quad(Vector3Add(up(0.018f), Vector3Scale(a, -1 + 2.0f * i / na)), Vector3Scale(ua, 0.005f), Vector3Scale(b, 0.98f), line, SM_PAINT);
    for (int i = 1; i < nb; i++) mb.Quad(Vector3Add(up(0.018f), Vector3Scale(b, -1 + 2.0f * i / nb)), Vector3Scale(a, 0.98f), Vector3Scale(ub, 0.005f), line, SM_PAINT);
}

// パーカー・ソーラー・プローブ。-Z が太陽。寸法は NASA の Press Kit: 高さ 3 m、本体の直径 1 m、耐熱シールドの直径 2.3 m・厚さ 11.4 cm、
// 太陽電池 1.12 × 0.69 m が 2 枚。電場アンテナ 2 m が 4 本、磁力計のブーム 3.5 m（磁力計は 1.9 m と 2.72 m の所）。細かい部品は目安
const float PSP_HINGE_X = 0.5f, PSP_HINGE_Z = -0.25f;
inline void ParkerParts(ShipMeshBuilder& mb, int part) {
    const Color white = {236, 236, 232, 255}, carbon = {40, 40, 43, 255}, metal = {166, 168, 174, 255}, foil = {150, 152, 158, 255}, dark = {50, 52, 58, 255},
                cell = {28, 36, 76, 255}, back = {196, 196, 192, 255}, rad = {216, 218, 220, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1};
    if (part == PM_PARKER_WING) {
        mb.Strut({0, -0.2f, 0.03f}, {0.25f, -0.2f, 0.03f}, 0.022f, metal, SM_METAL);
        mb.Strut({0, 0.2f, 0.03f}, {0.25f, 0.2f, 0.03f}, 0.022f, metal, SM_METAL);
        mb.Tube({0, -0.3f, 0.03f}, {0, 0.3f, 0.03f}, 0.03f, 10, dark, SM_METAL);
        SolarPanel(mb, {0.25f + 0.41f, 0, 0}, {0, 0.345f, 0}, {0.41f, 0, 0}, 5, 9, cell, back);
        const float t = 10 * DEG2RAD;                                  // 先の部分は少し太陽の側へ折れている（折れの角度は目安）
        SolarPanel(mb, {0.25f + 0.82f + 0.15f * cosf(t), 0, -0.15f * sinf(t)}, {0, 0.345f, 0}, {0.15f * cosf(t), 0, -0.15f * sinf(t)}, 5, 3, cell, back);
        for (int e = -1; e <= 1; e += 2) mb.Tube({0.02f, e * 0.31f, 0.03f}, {1.05f, e * 0.31f, 0.03f}, 0.012f, 6, metal, SM_METAL);   // 冷却水の管
        return;
    }
    const float zs = -1.5f, zb = zs + 0.114f;                           // シールドの前と後ろ
    mb.Lathe({0, 0, 0}, A, {{zs + 0.012f, 1.15f}, {zb, 1.13f}}, 64, carbon, SM_PAINT);
    mb.Lathe({0, 0, 0}, A, {{zs, 1.135f}, {zs + 0.014f, 1.15f}}, 64, white, SM_PAINT);
    // シールドを 6 か所で支える溶接の骨組みと、そのまわりの 4 枚の放熱板
    for (int i = 0; i < 6; i++) {
        const float a = PI / 3 * i, b0 = a - PI / 6, b1 = a + PI / 6;
        const Vector3 t = {cosf(a) * 0.88f, sinf(a) * 0.88f, zb}, l0 = {cosf(b0) * 0.5f, sinf(b0) * 0.5f, -0.35f}, l1 = {cosf(b1) * 0.5f, sinf(b1) * 0.5f, -0.35f};
        mb.Tube(t, l0, 0.018f, 8, metal, SM_METAL);
        mb.Tube(t, l1, 0.018f, 8, metal, SM_METAL);
        mb.Tube(t, {cosf(a + PI / 3) * 0.88f, sinf(a + PI / 3) * 0.88f, zb + 0.02f}, 0.014f, 8, metal, SM_METAL);
        mb.Lathe({t.x, t.y, zb}, A, {{0, 0.04f}, {0.05f, 0.04f}}, 10, dark, SM_METAL);
    }
    for (int i = 0; i < 4; i++) {
        const float a = PI / 4 + PI / 2 * i;
        const Vector3 o = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0}, d = Vector3Normalize(Vector3{-o.x * 0.36f, -o.y * 0.36f, 0.86f}), n = Vector3CrossProduct(t, d);
        const Vector3 c = {o.x * 0.74f, o.y * 0.74f, -0.88f};
        mb.OBox(c, Vector3Scale(t, 0.36f), Vector3Scale(d, 0.42f), Vector3Scale(n, 0.012f), rad, SM_PAINT);
        for (int k = -3; k <= 3; k++) {
            const Vector3 q = Vector3Add(c, Vector3Scale(t, k * 0.1f)), e = Vector3Scale(d, 0.41f), h = Vector3Scale(o, 0.018f);
            mb.Strut(Vector3Add(Vector3Subtract(q, e), h), Vector3Add(Vector3Add(q, e), h), 0.006f, metal, SM_METAL);
        }
    }
    mb.Lathe({0, 0, -0.75f}, A, {{-0.2f, 0.18f}, {-0.12f, 0.24f}, {0.12f, 0.24f}, {0.2f, 0.18f}}, 20, dark, SM_METAL);     // 冷却水のタンクとポンプ
    // 六角柱の本体
    mb.Prism({0, 0, -0.36f}, {0, 0, 1.1f}, 0.5f, 6, 0, foil, SM_METAL);
    for (int i = 0; i < 6; i++) {
        const float a = PI / 6 + PI / 3 * i, r = 0.436f;
        const Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
        for (int k = 0; k < 2; k++)
            mb.OBox({n.x * r, n.y * r, 0.02f + k * 0.68f}, Vector3Scale(n, 0.015f), Vector3Scale(t, 0.2f), {0, 0, 0.3f}, (i + k) % 3 == 0 ? white : (i + k) % 3 == 1 ? foil : dark, SM_METAL);
        const float c = PI / 3 * i;
        mb.Strut({cosf(c) * 0.5f, sinf(c) * 0.5f, -0.36f}, {cosf(c) * 0.5f, sinf(c) * 0.5f, 1.1f}, 0.012f, metal, SM_METAL);
    }
    mb.Prism({0, 0, 1.1f}, {0, 0, 1.14f}, 0.53f, 6, 0, metal, SM_METAL);
    mb.Lathe({0, 0, 1.14f}, A, {{0, 0.3f}, {0.08f, 0.3f}}, 32, metal, SM_METAL);          // ロケットとの結合の輪
    for (int i = 0; i < 6; i++) {
        const float a = PI / 6 + PI / 3 * i;
        mb.Lathe({cosf(a) * 0.4f, sinf(a) * 0.4f, 1.14f}, A, {{0, 0.02f}, {0.07f, 0.035f}}, 10, dark, SM_METAL);
    }
    for (int e = -1; e <= 1; e += 2) mb.Box({e * (PSP_HINGE_X - 0.03f), 0, PSP_HINGE_Z + 0.03f}, {0.05f, 0.24f, 0.05f}, dark, SM_METAL);
    // 高利得アンテナ、撮像装置 WISPR、粒子の観測装置
    mb.Tube({0, 0.42f, 0.55f}, {0, 0.68f, 0.55f}, 0.03f, 10, metal, SM_METAL);
    mb.Dish({0, 0.84f, 0.55f}, {0, 1, 0}, 0.3f, 0.09f, white, SM_PAINT);
    mb.Strut({0, 0.74f, 0.55f}, {0, 0.9f, 0.55f}, 0.012f, dark, SM_METAL);
    mb.Box({0.22f, -0.52f, 0.1f}, {0.15f, 0.12f, 0.2f}, white, SM_PAINT);
    mb.Lathe({0.22f, -0.64f, 0.02f}, {0, -1, 0}, {{0, 0.06f}, {0.05f, 0.07f}}, 14, dark, SM_METAL);
    mb.Lathe({0.22f, -0.64f, 0.2f}, {0, -1, 0}, {{0, 0.05f}, {0.05f, 0.06f}}, 14, dark, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {
        mb.Lathe({e * 0.36f, -0.42f, 0.7f}, {e * 0.7f, -0.7f, 0}, {{0, 0.07f}, {0.12f, 0.07f}, {0.17f, 0.05f}}, 16, e > 0 ? white : foil, SM_METAL);
        mb.Box({e * 0.34f, 0.42f, 0.82f}, {0.1f, 0.08f, 0.12f}, foil, SM_METAL);
    }
    mb.Tube({-0.62f, -0.62f, zb}, {-0.84f, -0.84f, zb + 0.02f}, 0.025f, 8, metal, SM_METAL);  // 太陽の光を直に受ける太陽風のカップ
    mb.Lathe({-0.86f, -0.86f, zb + 0.06f}, F, {{0, 0.06f}, {0.12f, 0.06f}, {0.14f, 0.05f}}, 18, metal, SM_METAL);
    // 電場アンテナ 4 本（シールドの縁の後ろから外へ）と、磁力計のブーム
    for (int i = 0; i < 4; i++) {
        const float a = (i < 2 ? 1 : -1) * (i % 2 ? 125.0f : 55.0f) * DEG2RAD, c = cosf(a), n = sinf(a);
        mb.Tube({c * 0.8f, n * 0.8f, zb + 0.1f}, {c * 1.08f, n * 1.08f, zb + 0.08f}, 0.02f, 8, metal, SM_METAL);
        mb.OBox({c * 1.05f, n * 1.05f, zb + 0.09f}, {c * 0.012f, n * 0.012f, 0}, {-n * 0.07f, c * 0.07f, 0}, {0, 0, 0.06f}, metal, SM_METAL);
        mb.Tube({c * 1.08f, n * 1.08f, zb + 0.08f}, {c * 3.06f, n * 3.06f, zb + 0.18f}, 0.006f, 6, metal, SM_METAL);
    }
    mb.Tube({0, -0.2f, 1.14f}, {0, -0.2f, 4.64f}, 0.022f, 10, dark, SM_METAL);
    for (float z : {1.9f, 2.72f}) mb.Box({0, -0.2f, 1.14f + z}, {0.05f, 0.05f, 0.07f}, white, SM_PAINT);
    mb.Tube({0, -0.32f, 1.14f + 3.08f}, {0, -0.08f, 1.14f + 3.08f}, 0.012f, 8, metal, SM_METAL);
    mb.Lathe({0, -0.2f, 4.56f}, A, {{0, 0.05f}, {0.12f, 0.05f}}, 12, white, SM_PAINT);
}

// ジュノー。-Z がアンテナの向き。部品の付く面は NAIF のフレーム定義（juno_v12.tf）: 六角形の面のうち、磁力計のブームが付く太陽電池の面を
// 0° として、太陽電池が 0°・120°・240°、いちばん大きいマイクロ波アンテナが 60°、ほかの 5 つが 300°。本体の高さ・直径 3.5 m、
// 太陽電池 2.7 × 8.9 m、アンテナ 2.5 m、ブーム 4 m は公表値。本体の段の高さと細かい部品は目安。実際は 1 分に 1〜2 回まわっている
inline void JunoParts(ShipMeshBuilder& mb) {
    const Color gold = {196, 158, 84, 255}, grey = {150, 153, 160, 255}, dark = {52, 54, 60, 255}, white = {232, 232, 228, 255}, cell = {28, 36, 78, 255},
                back = {60, 60, 66, 255}, patch = {204, 206, 210, 255}, blk = {30, 30, 34, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1};
    auto dir = [](float deg) { return Vector3{cosf(deg * DEG2RAD), -sinf(deg * DEG2RAD), 0}; };       // 探査機の X 軸からの角（-Z の側から見て左回り）
    auto at = [&](float deg, float r, float side, float z) {
        Vector3 n = dir(deg), t = dir(deg + 90);
        return Vector3{n.x * r + t.x * side, n.y * r + t.y * side, z};
    };
    const float ap = 1.516f, zf = -0.25f, za = 1.35f;                   // 面までの距離、前と後ろの甲板
    mb.Prism({0, 0, zf}, {0, 0, za}, 1.7f, 6, PI / 6, gold, SM_METAL);
    for (float z : {zf, za}) mb.Prism({0, 0, z - 0.03f}, {0, 0, z + 0.03f}, 1.75f, 6, PI / 6, grey, SM_METAL);
    for (int i = 0; i < 6; i++) mb.Strut(at(30 + 60 * i, 1.74f, 0, zf), at(30 + 60 * i, 1.74f, 0, za), 0.035f, dark, SM_METAL);
    // 放射線から電子機器を守るチタンの箱と、その上のアンテナ
    mb.Box({0, 0, zf - 0.42f}, {0.42f, 0.42f, 0.38f}, grey, SM_METAL);
    for (int i = 0; i < 4; i++) mb.OBox(at(90 * i, 0.43f, 0, zf - 0.42f), Vector3Scale(dir(90 * i), 0.012f), Vector3Scale(dir(90 * i + 90), 0.3f), {0, 0, 0.26f}, i % 2 ? white : dark, SM_METAL);
    mb.Lathe({0, 0, zf - 0.8f}, F, {{0, 0.36f}, {0.2f, 0.3f}}, 28, grey, SM_METAL);
    const float rim = -2.05f;
    mb.Dish({0, 0, rim}, F, 1.25f, 0.5f, white, SM_PAINT);
    mb.Revolve(0, 0, {{rim - 0.02f, 1.25f}, {rim - 0.02f, 1.28f}, {rim + 0.04f, 1.28f}, {rim + 0.04f, 1.25f}}, 56, white, SM_PAINT);
    for (int i = 0; i < 6; i++) {
        mb.Strut(at(60 * i + 15, 0.95f, 0, rim + 0.2f), at(60 * i, 0.45f, 0, zf - 0.05f), 0.022f, dark, SM_METAL);
        mb.Strut(at(60 * i + 15, 0.95f, 0, rim + 0.2f), at(60 * i + 30, 1.0f, 0, zf), 0.018f, dark, SM_METAL);
    }
    mb.Lathe({0, 0, rim + 0.48f}, F, {{0, 0.12f}, {0.25f, 0.09f}}, 16, grey, SM_METAL);
    mb.Lathe({0, 0, rim - 0.12f}, F, {{0, 0.2f}, {0.05f, 0.16f}}, 24, white, SM_PAINT);          // 副反射鏡
    for (int i = 0; i < 3; i++) mb.Strut(at(120 * i + 60, 0.18f, 0, rim - 0.12f), at(120 * i + 60, 0.75f, 0, rim + 0.3f), 0.014f, white, SM_PAINT);
    for (int e = 0; e < 2; e++) mb.Lathe(at(100 + 20 * e, 1.36f, 0, rim + 0.05f), F, {{0, 0.05f}, {0.14f, 0.07f}}, 12, white, SM_PAINT);
    // 太陽電池 3 枚（4 つ折り。ブームの付く 1 枚は 3 つ折り）
    for (int i = 0; i < 3; i++) {
        const float deg = 120.0f * i, r0 = 1.72f, len = 8.9f / 4, zp = zf + 0.1f;
        const int n = i ? 4 : 3;
        for (int e = -1; e <= 1; e += 2) mb.Strut(at(deg, ap, e * 0.6f, zp), at(deg, r0 + 0.02f, e * 0.6f, zp), 0.04f, dark, SM_METAL);
        for (int k = 0; k < n; k++) {
            const float h = len / 2 - 0.03f;
            SolarPanel(mb, at(deg, r0 + (k + 0.5f) * len, 0, zp), Vector3Scale(dir(deg), h), Vector3Scale(dir(deg + 90), 1.35f), 8, 11, cell, back);
            for (int e = -1; e <= 1; e += 2) {
                if (k) mb.OBox(at(deg, r0 + k * len, e * 0.8f, zp + 0.02f), Vector3Scale(dir(deg), 0.07f), Vector3Scale(dir(deg + 90), 0.05f), {0, 0, 0.025f}, grey, SM_METAL);
                mb.Strut(at(deg, r0 + k * len + 0.05f, e * 0.8f, zp + 0.035f), at(deg, r0 + (k + 1) * len - 0.05f, e * 0.8f, zp + 0.035f), 0.02f, dark, SM_METAL);
            }
        }
        for (int e = -1; e <= 1; e += 2) mb.Strut(at(deg, ap, e * 0.5f, zp + 0.6f), at(deg, r0 + 0.8f, e * 0.8f, zp + 0.04f), 0.022f, grey, SM_METAL);
        if (i == 0) {                                                   // 磁力計のブーム（先が細い 4 m の板。磁力計は 2 か所）
            const float b0 = r0 + 3 * len, b1 = b0 + 4;
            for (int e = -1; e <= 1; e += 2) {
                mb.Strut(at(0, b0, e * 0.95f, zp), at(0, b1, e * 0.18f, zp), 0.03f, grey, SM_METAL);
                for (int k = 0; k < 6; k++) {
                    auto w = [&](int j) { return 0.95f - 0.77f * j / 6; };
                    mb.Strut(at(0, b0 + 4.0f * k / 6, e * w(k), zp), at(0, b0 + 4.0f * (k + 1) / 6, -e * w(k + 1), zp), 0.016f, grey, SM_METAL);
                }
            }
            for (float r : {10.0f, 12.0f}) {
                mb.OBox(at(0, r, 0, zp), {0.12f, 0, 0}, {0, r < 11 ? 0.45f : 0.22f, 0}, {0, 0, 0.03f}, white, SM_PAINT);
                mb.OBox(at(0, r, 0, zp - 0.1f), {0.07f, 0, 0}, {0, 0.07f, 0}, {0, 0, 0.07f}, white, SM_PAINT);
            }
        }
    }
    // マイクロ波放射計のアンテナ: 60° の面いっぱいの 1.6 m 四方（円い板 5 × 5）と、300° の面の 5 つ
    auto slab = [&](float deg, float side, float z, float hw, float hh, int nx, int ny, bool round) {
        const Vector3 n = dir(deg), t = dir(deg + 90);
        mb.OBox(at(deg, ap + 0.05f, side, z), Vector3Scale(n, 0.05f), Vector3Scale(t, hw), {0, 0, hh}, white, SM_PAINT);
        for (int x = 0; x < nx; x++)
            for (int y = 0; y < ny; y++) {
                const float dx = hw * (-1 + (2 * x + 1.0f) / nx), dz = hh * (-1 + (2 * y + 1.0f) / ny);
                if (round) mb.Lathe(at(deg, ap + 0.1f, side + dx, z + dz), n, {{0, hw / nx * 0.8f}, {0.02f, hw / nx * 0.8f}}, 18, patch, SM_METAL);
                else mb.OBox(at(deg, ap + 0.102f, side + dx, z + dz), Vector3Scale(n, 0.004f), Vector3Scale(t, hw / nx * 0.7f), {0, 0, hh / ny * 0.35f}, dark, SM_PAINT);
            }
    };
    slab(60, 0, 0.55f, 0.8f, 0.8f, 5, 5, true);
    slab(300, -0.4f, 0.75f, 0.4f, 0.4f, 5, 5, true);
    slab(300, 0.42f, 0.75f, 0.36f, 0.36f, 8, 8, false);
    slab(300, -0.55f, 0.08f, 0.2f, 0.2f, 8, 8, false);
    slab(300, -0.08f, 0.08f, 0.12f, 0.12f, 6, 6, false);
    mb.Lathe(at(300, ap, 0.4f, 0.08f), dir(300), {{0, 0.05f}, {0.22f, 0.09f}}, 20, grey, SM_METAL);
    // 観測装置（180° の面。JADE・JunoCam・UVS など）、恒星を見る装置
    mb.OBox(at(180, ap + 0.14f, 0.45f, 0.3f), Vector3Scale(dir(180), 0.14f), {0, 0.22f, 0}, {0, 0, 0.2f}, blk, SM_PAINT);
    mb.OBox(at(180, ap + 0.12f, -0.4f, 0.35f), Vector3Scale(dir(180), 0.12f), {0, 0.26f, 0}, {0, 0, 0.16f}, gold, SM_METAL);
    mb.Lathe(at(180, ap + 0.24f, -0.4f, 0.35f), dir(180), {{0, 0.06f}, {0.12f, 0.07f}}, 14, blk, SM_PAINT);
    mb.OBox(at(180, ap + 0.1f, 0, 0.9f), Vector3Scale(dir(180), 0.1f), {0, 0.18f, 0}, {0, 0, 0.18f}, grey, SM_METAL);
    for (int e = 0; e < 2; e++) mb.Lathe(at(48 + 14 * e, 1.25f, 0, zf - 0.15f), dir(48 + 14 * e), {{-0.15f, 0.08f}, {0.12f, 0.08f}, {0.3f, 0.12f}}, 16, dark, SM_METAL);
    // 姿勢制御エンジンの塔（90° と 270° の角。前と後ろ）、主エンジン、電波観測の V 字のアンテナ
    for (int s = 0; s < 2; s++)
        for (int e = -1; e <= 1; e += 2) {
            const float deg = s ? 270.0f : 90.0f, z0 = e < 0 ? zf : za, z1 = z0 + e * 0.75f;
            const Vector3 h = at(deg, 1.5f, 0, z1);
            for (int k = 0; k < 3; k++) mb.Strut(h, at(deg, k ? 1.35f : 1.05f, k == 0 ? 0 : k == 1 ? 0.3f : -0.3f, z0), 0.02f, grey, SM_METAL);
            mb.Lathe(h, {0, 0, (float)e}, {{-0.08f, 0.09f}, {0.06f, 0.09f}}, 14, dark, SM_METAL);
            mb.Lathe({h.x, h.y, h.z + e * 0.06f}, {0, 0, (float)e}, {{0, 0.02f}, {0.1f, 0.05f}}, 12, grey, SM_NOZZLE);
            for (int k = -1; k <= 1; k += 2) mb.Lathe(h, dir(deg + 90 * k), {{0.06f, 0.02f}, {0.18f, 0.05f}}, 12, grey, SM_NOZZLE);
        }
    mb.Lathe({0, 0, za}, A, {{0, 0.75f}, {0.12f, 0.75f}}, 40, grey, SM_METAL);
    mb.Lathe({0, 0, za + 0.12f}, A, {{0, 0.06f}, {0.12f, 0.12f}, {0.4f, 0.28f}}, 28, dark, SM_NOZZLE);
    for (int e = -1; e <= 1; e += 2) mb.Tube(at(0, 1.1f, e * 0.15f, za + 0.05f), at(0, 1.1f, e * 2.4f, za + 1.4f), 0.012f, 8, grey, SM_METAL);
    mb.Lathe(at(180, 0.95f, 0, za + 0.03f), A, {{0, 0.18f}, {0.06f, 0.18f}}, 24, white, SM_PAINT);
}

// ロゼッタ。-Z が高利得アンテナの面（機体の +X）、+Y が観測装置の面（+Z。彗星の近くでは彗星へ向けた）、+Z が着陸機の付いた面。
// 寸法は ESA の資料: 本体 2.8 × 2.1 × 2.0 m、アンテナ 2.2 m、太陽電池 2.25 × 2.736 m が片側 5 枚で全幅 32.7 m、観測ブーム 1.3 + 2 m。
// アンテナは本体の下の三脚の先。観測装置の箱の形と並びは目安
#include "sputnik.h"
#include "philae.h"
#include "hayabusa2_capsule.h"
inline void RosettaParts(ShipMeshBuilder& mb, int part) {
    const Color foil = {52, 52, 58, 255}, gold = {186, 146, 70, 255}, grey = {150, 153, 160, 255}, dark = {38, 39, 44, 255}, white = {230, 230, 226, 255},
                cell = {30, 38, 80, 255}, back = {46, 46, 52, 255}, blade = {196, 199, 206, 255};
    const Vector3 A = {0, 0, 1}, F = {0, 0, -1}, U = {0, 1, 0};
    if (part == PM_ROSETTA_WING) {
        for (int s = -1; s <= 1; s += 2) {
            const float tip = 16.35f, w = 2.736f;
            mb.Lathe({s * 1.0f, 0, 0}, {(float)s, 0, 0}, {{0, 0.1f}, {0.2f, 0.1f}}, 16, grey, SM_METAL);
            for (int e = -1; e <= 1; e += 2) mb.Tube({s * 1.2f, -0.03f, 0}, {s * (tip - 5 * w), -0.03f, e * 0.75f}, 0.035f, 8, grey, SM_METAL);
            mb.Tube({s * (tip - 5 * w), -0.03f, -0.8f}, {s * (tip - 5 * w), -0.03f, 0.8f}, 0.035f, 8, grey, SM_METAL);
            for (int k = 0; k < 5; k++) {
                SolarPanel(mb, {s * (tip - (k + 0.5f) * w), 0, 0}, {0, 0, 1.125f}, {w / 2 - 0.025f, 0, 0}, 9, 12, cell, back);
                for (int e = -1; e <= 1; e += 2) {
                    mb.Box({s * (tip - (k + 1) * w), -0.03f, e * 0.8f}, {0.06f, 0.02f, 0.05f}, grey, SM_METAL);
                    mb.Lathe({s * (tip - (k + 0.5f) * w), 0.012f, e * 0.6f}, U, {{0, 0.05f}, {0.02f, 0.04f}}, 10, grey, SM_METAL);
                }
            }
        }
        return;
    }
    if (part == PM_PHILAE) {   // 1 × 1 × 0.8 m。脚は切り離しの後に開くので、たたんだ形
        const Vector3 c = {0, 0.1f, 1.15f};
        mb.Prism(c, {c.x, c.y, c.z + 0.72f}, 0.5f, 7, 0.2f, dark, SM_PAINT);
        for (int i = 0; i < 7; i++) {
            const float a = 0.2f + 2 * PI * (i + 0.5f) / 7;
            const Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
            if (i < 6) SolarPanel(mb, {c.x + n.x * 0.455f, c.y + n.y * 0.455f, c.z + 0.36f}, Vector3Scale(t, 0.2f), {0, 0, 0.33f}, 3, 5, {26, 30, 48, 255}, dark);
        }
        mb.Lathe({c.x, c.y, c.z + 0.72f}, A, {{0, 0.2f}, {0.12f, 0.16f}}, 20, gold, SM_METAL);
        for (int i = 0; i < 3; i++) {
            const float a = PI / 2 + 2 * PI * i / 3, k = cosf(a), n = sinf(a);
            mb.Tube({c.x + k * 0.1f, c.y + n * 0.1f, c.z + 0.84f}, {c.x + k * 0.62f, c.y + n * 0.62f, c.z + 0.7f}, 0.018f, 8, grey, SM_METAL);
            mb.Tube({c.x + k * 0.62f, c.y + n * 0.62f, c.z + 0.7f}, {c.x + k * 0.66f, c.y + n * 0.66f, c.z + 0.1f}, 0.018f, 8, grey, SM_METAL);
            for (int e = -1; e <= 1; e += 2) mb.Lathe({c.x + k * 0.67f - n * e * 0.07f, c.y + n * 0.67f + k * e * 0.07f, c.z + 0.1f}, F, {{0, 0.05f}, {0.03f, 0.03f}}, 12, grey, SM_METAL);
        }
        return;
    }
    mb.Box({0, 0, 0}, {1.0f, 1.4f, 1.05f}, foil, SM_METAL);
    mb.Box({0, 1.43f, 0.08f}, {1.04f, 0.03f, 1.18f}, gold, SM_METAL);        // 観測装置の面（着陸機の側へ張り出してひさしになる）
    mb.Box({0, -1.42f, 0}, {0.98f, 0.02f, 1.02f}, gold, SM_METAL);
    mb.Box({0, 0.1f, 0}, {1.015f, 0.02f, 1.065f}, grey, SM_METAL);
    for (int s = -1; s <= 1; s += 2) {                                       // 左右の面の羽根板（ルーバー）つき放熱板
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 3; c++) {
                const float y = r == 0 ? -0.95f : r == 1 ? -0.4f : 0.95f, z = -0.66f + c * 0.66f;
                mb.Box({s * 1.01f, y, z}, {0.012f, 0.24f, 0.29f}, white, SM_PAINT);
                for (int k = 0; k < 7; k++) mb.OBox({s * 1.032f, y - 0.2f + k * 0.066f, z}, {0.012f, s * 0.016f, 0}, {-s * 0.002f, 0.022f, 0}, {0, 0, 0.27f}, blade, SM_METAL);
            }
        mb.Lathe({s * 1.0f, 0.42f, 0}, {(float)s, 0, 0}, {{0, 0.17f}, {0.05f, 0.17f}}, 20, grey, SM_METAL);
        for (int e = -1; e <= 1; e += 2) {
            mb.Box({s * 1.02f, -1.36f, e * 0.95f}, {0.06f, 0.08f, 0.08f}, grey, SM_METAL);
            mb.Lathe({s * 1.02f, -1.44f, e * 0.95f}, {0, -1, 0}, {{0, 0.015f}, {0.1f, 0.04f}}, 12, grey, SM_NOZZLE);
        }
    }
    // 高利得アンテナと三脚
    const Vector3 hc = {0, -2.35f, -0.95f};
    mb.Dish({hc.x, hc.y, hc.z}, F, 1.1f, 0.34f, white, SM_PAINT);
    mb.Revolve(hc.x, hc.y, {{hc.z - 0.015f, 1.1f}, {hc.z - 0.015f, 1.13f}, {hc.z + 0.03f, 1.13f}, {hc.z + 0.03f, 1.1f}}, 48, white, SM_PAINT);
    mb.Lathe({hc.x, hc.y, hc.z + 0.3f}, A, {{0, 0.22f}, {0.18f, 0.16f}}, 20, dark, SM_METAL);
    mb.Lathe({hc.x, hc.y, hc.z - 0.42f}, F, {{0, 0.13f}, {0.05f, 0.1f}}, 20, white, SM_PAINT);
    for (int i = 0; i < 3; i++) {
        const float a = PI / 2 + 2 * PI * i / 3;
        mb.Strut({hc.x + cosf(a) * 0.12f, hc.y + sinf(a) * 0.12f, hc.z - 0.42f}, {hc.x + cosf(a) * 0.72f, hc.y + sinf(a) * 0.72f, hc.z + 0.18f}, 0.014f, white, SM_PAINT);
    }
    for (int e = -1; e <= 1; e++) mb.Tube({hc.x, hc.y + 0.1f, hc.z + 0.45f}, {e * 0.7f, -1.42f, e ? -0.85f : 0.2f}, 0.035f, 8, dark, SM_METAL);
    // 観測装置: MIRO（30 cm のアンテナ）、OSIRIS（着陸機の面の上の角）、VIRTIS、ROSINA、COSIMA、GIADA など
    mb.Dish({0.55f, 1.86f, -0.6f}, U, 0.15f, 0.05f, white, SM_PAINT);
    mb.Box({0.55f, 1.6f, -0.6f}, {0.12f, 0.14f, 0.12f}, grey, SM_METAL);
    mb.Lathe({0.55f, 1.09f, 1.32f}, U, {{0, 0.17f}, {0.62f, 0.17f}, {0.66f, 0.15f}}, 24, white, SM_PAINT);
    mb.Box({0.12f, 1.35f, 1.28f}, {0.16f, 0.26f, 0.16f}, white, SM_PAINT);
    mb.Box({-0.5f, 1.32f, 1.3f}, {0.24f, 0.3f, 0.2f}, gold, SM_METAL);
    mb.Lathe({-0.5f, 1.62f, 1.3f}, U, {{0, 0.1f}, {0.12f, 0.12f}}, 18, dark, SM_METAL);
    mb.Box({-0.55f, 1.64f, -0.5f}, {0.28f, 0.18f, 0.22f}, gold, SM_METAL);
    mb.Lathe({-0.55f, 1.82f, -0.5f}, U, {{0, 0.09f}, {0.2f, 0.07f}}, 18, grey, SM_METAL);
    mb.Lathe({-0.1f, 1.46f, 0.25f}, U, {{0, 0.12f}, {0.3f, 0.12f}, {0.36f, 0.06f}}, 20, grey, SM_METAL);
    mb.Box({0.5f, 1.56f, 0.2f}, {0.16f, 0.1f, 0.2f}, foil, SM_METAL);
    mb.Box({-0.62f, 1.55f, 0.35f}, {0.14f, 0.09f, 0.14f}, white, SM_PAINT);
    mb.Box({0.1f, 1.53f, -0.7f}, {0.14f, 0.07f, 0.14f}, grey, SM_METAL);
    for (int s = -1; s <= 1; s += 2) {                                       // 観測ブーム 2 本
        const Vector3 a = {s * 0.95f, 1.2f, 1.05f}, b = {s * 1.45f, 1.0f, 2.2f}, c = {s * 2.1f, 1.35f, 4.05f};
        mb.Tube(a, b, 0.038f, 10, dark, SM_METAL);
        mb.Tube(b, c, 0.038f, 10, dark, SM_METAL);
        mb.Lathe(b, {(float)s, 0, 0}, {{-0.06f, 0.06f}, {0.06f, 0.06f}}, 12, grey, SM_METAL);
        mb.Lathe(c, {0, 0, 1}, {{0, 0.06f}, {0.1f, 0.06f}}, 12, white, SM_PAINT);
        mb.Box({c.x, c.y - 0.1f, c.z - 0.3f}, {0.05f, 0.06f, 0.08f}, white, SM_PAINT);
    }
    for (int k = -1; k <= 1; k += 2) mb.Lathe({k * 0.5f, -1.44f, 0.55f}, {0, -1, 0}, {{0, 0.02f}, {0.12f, 0.05f}}, 12, grey, SM_NOZZLE);
    mb.Lathe({0, 0.1f, 1.05f}, A, {{0, 0.3f}, {0.08f, 0.3f}}, 24, grey, SM_METAL);      // 着陸機の取り付け台
}

// はやぶさ2。-Z が上の面（平面アンテナと太陽電池の受光面。機体の +Z）、+Y がイオンエンジンの面（+X）、-Y がカプセルの面（-X）。
// 寸法は JAXA の資料: 本体 1.0 × 1.6 × 1.25 m、太陽電池を開いた幅 6 m・長さ 4.23 m。部品の並びは同じ資料の図に合わせた。
// アンテナの直径・採取筒の長さ・細かい部品の大きさは図から読んだ目安
inline void Hayabusa2Parts(ShipMeshBuilder& mb, int part) {
    const Color gold = {206, 164, 74, 255}, gold2 = {176, 136, 58, 255}, black = {40, 41, 46, 255}, grey = {152, 155, 162, 255}, dark = {30, 31, 35, 255},
                white = {226, 226, 224, 255}, cell = {24, 40, 98, 255}, back = {40, 40, 45, 255}, plate = {118, 121, 126, 255};
    const Vector3 T = {0, 0, -1}, D = {0, 0, 1};
    if (part == PM_HAYABUSA2_CAPSULE || part == PM_HAYABUSA2_STOWED) {   // 直径 40 cm
        mb.Lathe({0, -0.8f, 0.2f}, {0, -1, 0}, {{0, 0.2f}, {0.05f, 0.2f}, {0.1f, 0.17f}, {0.15f, 0.11f}, {0.18f, 0.05f}}, 32, {188, 132, 66, 255}, SM_METAL);
        if (part == PM_HAYABUSA2_CAPSULE) return;
    }
    mb.Box({0, 0, 0}, {0.5f, 0.8f, 0.625f}, gold, SM_METAL);
    for (int s = -1; s <= 1; s += 2) {                                       // 左右の面: 黒い放熱板のつぎはぎ
        static const float R[][4] = {{-0.55f, -0.3f, 0.17f, 0.2f}, {-0.2f, -0.35f, 0.13f, 0.17f}, {0.12f, -0.28f, 0.14f, 0.24f}, {0.5f, -0.33f, 0.2f, 0.18f},
                                     {-0.6f, 0.2f, 0.12f, 0.2f}, {-0.3f, 0.12f, 0.13f, 0.14f}, {0.02f, 0.2f, 0.14f, 0.15f}, {0.36f, 0.12f, 0.15f, 0.2f}, {0.65f, 0.18f, 0.09f, 0.2f}};
        for (const auto& r : R) mb.Box({s * 0.504f, r[0], r[1]}, {0.006f, r[2], r[3]}, black, SM_PAINT);
        mb.Box({s * 0.54f, 0.5f, 0.45f}, {0.04f, 0.1f, 0.09f}, gold2, SM_METAL);
        // 太陽電池: 2 本の腕の先の 3 枚つなぎ。打ち上げの時は、3 枚を重ねて側面にたたむ（重なりの順と位置は推定）
        const float zp = -0.42f, x0 = 1.62f, hw = 0.69f, hy = 0.695f;
        if (part == PM_HAYABUSA2_STOWED) {
            for (int k = 0; k < 3; k++) SolarPanel(mb, {s * (0.60f + 0.06f * k), 0, 0.10f}, {0, hy * s, 0}, {0, 0, hw}, 10, 14, cell, back);
            for (int a = -1; a <= 1; a += 2)
                for (int b = -1; b <= 1; b += 2) mb.Tube({s * 0.5f, a * 0.45f, 0.10f + b * 0.42f}, {s * 0.76f, a * 0.45f, 0.10f + b * 0.42f}, 0.04f, 12, grey, SM_METAL);
            continue;
        }
        for (int e = -1; e <= 1; e += 2) mb.Strut({s * 0.5f, e * 0.42f, zp}, {s * x0, e * 0.42f, zp}, 0.022f, dark, SM_METAL);
        mb.Strut({s * 1.12f, -0.42f, zp}, {s * 1.12f, 0.42f, zp}, 0.02f, dark, SM_METAL);
        for (int k = -1; k <= 1; k++) {
            SolarPanel(mb, {s * (x0 + hw), k * 1.42f, zp}, {0, hy, 0}, {hw, 0, 0}, 10, 14, cell, back);
            for (int e = -1; e <= 1; e += 2) {
                if (k < 1) mb.Box({s * (x0 + hw) + e * 0.42f, k * 1.42f + 0.71f, zp}, {0.035f, 0.06f, 0.02f}, grey, SM_METAL);
                for (int j = -1; j <= 1; j += 2) mb.Lathe({s * (x0 + hw) + e * 0.42f, k * 1.42f + j * 0.42f, zp - 0.014f}, T, {{0, 0.045f}, {0.012f, 0.045f}, {0.05f, 0.015f}}, 10, grey, SM_METAL);
            }
        }
    }
    // 上の面: 平面アンテナ 2 枚（X 帯と Ka 帯。左右に並ぶ）、向きを変えられる中利得アンテナ、低利得アンテナ
    for (int s = -1; s <= 1; s += 2) {
        const Vector3 c = {s * 0.42f, s > 0 ? -0.03f : 0.03f, -0.625f};
        for (int i = 0; i < 6; i++) {
            const float a = PI / 3 * i;
            mb.Strut({c.x * 0.75f + cosf(a) * 0.16f, c.y + sinf(a) * 0.2f, c.z}, {c.x + cosf(a) * 0.3f, c.y + sinf(a) * 0.3f, c.z - 0.18f}, 0.014f, gold2, SM_METAL);
        }
        mb.Lathe({c.x, c.y, c.z - 0.18f}, T, {{0, 0.385f}, {0.03f, 0.41f}, {0.05f, 0.41f}}, 48, plate, SM_PAINT);
    }
    mb.Lathe({0.1f, 0.62f, -0.625f}, T, {{0, 0.1f}, {0.12f, 0.08f}}, 16, gold2, SM_METAL);
    mb.Lathe({0.1f, 0.62f, -0.745f}, T, {{0, 0.05f}, {0.05f, 0.09f}, {0.12f, 0.09f}, {0.17f, 0.05f}}, 18, gold, SM_METAL);
    mb.Lathe({0.1f, 0.62f, -0.9f}, T, {{0, 0.04f}, {0.13f, 0.1f}}, 4, dark, SM_PAINT);
    mb.Lathe({0, -0.45f, -0.625f}, T, {{0, 0.04f}, {0.14f, 0.04f}, {0.17f, 0.02f}}, 14, gold2, SM_METAL);
    mb.Box({0.12f, -0.68f, -0.65f}, {0.07f, 0.06f, 0.03f}, white, SM_PAINT);
    mb.Box({-0.22f, -0.68f, -0.65f}, {0.1f, 0.05f, 0.03f}, gold2, SM_METAL);
    // カプセルの面: 恒星を見る装置 2 つ、放熱板、カプセルの台
    mb.Box({0.13f, -0.806f, -0.12f}, {0.34f, 0.006f, 0.12f}, black, SM_PAINT);
    mb.Box({0.0f, -0.806f, -0.44f}, {0.42f, 0.006f, 0.12f}, black, SM_PAINT);
    for (int e = 0; e < 2; e++) {
        const Vector3 o = {-0.32f + e * 0.24f, -0.72f, -0.5f}, d = Vector3Normalize(Vector3{0, -1, -0.25f + 0.1f});
        mb.Lathe(o, d, {{0, 0.07f}, {0.12f, 0.07f}, {0.3f, 0.1f}}, 20, gold, SM_METAL);
        mb.Disc(Vector3Add(o, Vector3Scale(d, 0.302f)), d, 0.085f, 20, dark, SM_PAINT);
    }
    mb.Lathe({0, -0.79f, 0.2f}, {0, -1, 0}, {{0, 0.23f}, {0.02f, 0.23f}}, 32, gold2, SM_METAL);
    mb.Box({-0.44f, -0.83f, 0.22f}, {0.05f, 0.03f, 0.17f}, grey, SM_METAL);
    // イオンエンジンの面: 4 台
    mb.Box({0, 0.84f, 0.05f}, {0.32f, 0.04f, 0.32f}, black, SM_METAL);
    for (int i = 0; i < 4; i++) {
        const Vector3 o = {i % 2 ? 0.14f : -0.14f, 0.88f, i / 2 ? 0.19f : -0.09f};
        mb.Lathe(o, {0, 1, 0}, {{0, 0.09f}, {0.06f, 0.09f}, {0.08f, 0.075f}}, 24, grey, SM_METAL);
        mb.Disc({o.x, o.y + 0.082f, o.z}, {0, 1, 0}, 0.055f, 20, {96, 100, 112, 255}, SM_METAL);
        mb.Box({o.x + (i % 2 ? 0.12f : -0.12f), 0.93f, o.z}, {0.02f, 0.05f, 0.02f}, white, SM_PAINT);
    }
    // 下の面: 採取筒、衝突装置、カメラ・レーザー高度計、目印の球、小型ローバの筒
    mb.Lathe({0, -0.52f, 0.625f}, D, {{0, 0.13f}, {0.08f, 0.12f}}, 24, grey, SM_METAL);
    const int horn = mb.Count();
    mb.Lathe({0, -0.52f, 0.7f}, D, {{0, 0.075f}, {0.34f, 0.075f}}, 20, dark, SM_PAINT);
    for (int k = 0; k < 6; k++) mb.Lathe({0, -0.52f, 0.72f + k * 0.06f}, D, {{0, 0.085f}, {0.015f, 0.085f}}, 20, grey, SM_METAL);
    mb.Lathe({0, -0.52f, 1.04f}, D, {{0, 0.09f}, {0.42f, 0.09f}, {0.46f, 0.11f}}, 24, {120, 112, 92, 255}, SM_METAL);
    mb.Revolve(0, -0.52f, {{1.5f, 0.1f}, {1.56f, 0.13f}, {1.62f, 0.2f}, {1.625f, 0.17f}, {1.56f, 0.09f}}, 32, grey, SM_METAL);
    if (part == PM_HAYABUSA2_STOWED) mb.Shift(horn, {0, 0, -0.62f});   // 採取筒は打ち上げの 2 日後に伸ばした
    mb.Lathe({0, 0.1f, 0.625f}, D, {{0, 0.3f}, {0.04f, 0.3f}}, 36, grey, SM_METAL);
    mb.Lathe({0, 0.1f, 0.665f}, D, {{0, 0.16f}, {0.16f, 0.16f}, {0.2f, 0.13f}}, 28, gold2, SM_METAL);
    mb.Box({-0.33f, -0.55f, 0.7f}, {0.1f, 0.12f, 0.075f}, white, SM_PAINT);
    mb.Lathe({-0.33f, -0.55f, 0.775f}, D, {{0, 0.065f}, {0.04f, 0.065f}}, 18, dark, SM_METAL);
    mb.Lathe({0.32f, -0.6f, 0.625f}, D, {{0, 0.08f}, {0.2f, 0.08f}}, 20, black, SM_METAL);
    for (int k = 0; k < 5; k++) mb.Lathe({0.4f, -0.3f + k * 0.14f, 0.625f}, D, {{0, 0.05f}, {0.07f, 0.05f}, {0.1f, 0.03f}}, 14, white, SM_PAINT);
    for (int k = 0; k < 2; k++) mb.Lathe({-0.36f, 0.5f - k * 0.24f, 0.625f}, D, {{0, 0.1f}, {0.08f, 0.1f}}, 20, gold2, SM_METAL);
    // 姿勢制御エンジン 12 台（8 つの角と、左右の面の中ほど）
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sy = -1; sy <= 1; sy += 2) {
            for (int sz = -1; sz <= 1; sz += 2) {
                mb.Box({sx * 0.5f, sy * 0.8f, sz * 0.6f}, {0.045f, 0.045f, 0.06f}, gold2, SM_METAL);
                mb.Lathe({sx * 0.5f, sy * 0.8f, sz * 0.66f}, {sx * 0.3f, sy * 0.3f, (float)sz}, {{0, 0.015f}, {0.05f, 0.018f}, {0.14f, 0.045f}}, 12, dark, SM_NOZZLE);
            }
            mb.Lathe({sx * 0.5f, sy * 0.76f, 0.05f}, {(float)sx, sy * 0.4f, 0}, {{0, 0.015f}, {0.05f, 0.018f}, {0.13f, 0.04f}}, 12, dark, SM_NOZZLE);
        }
}

inline Vector3 VLerp(Vector3 a, Vector3 b, float f) { return Vector3Add(a, Vector3Scale(Vector3Subtract(b, a), f)); }
// 原子力電池（RTG）: a から b への筒に、長さいっぱいの放熱フィン n 枚。R はフィンの先までの半径
inline void RtgUnit(ShipMeshBuilder& mb, Vector3 a, Vector3 b, float R, int n) {
    const Color body = {46, 47, 52, 255}, fin = {62, 63, 70, 255}, cap = {120, 122, 128, 255};
    const Vector3 d = Vector3Normalize(Vector3Subtract(b, a)), t = fabsf(d.y) < 0.9f ? Vector3{0, 1, 0} : Vector3{1, 0, 0};
    const Vector3 u = Vector3Normalize(Vector3CrossProduct(d, t)), v = Vector3CrossProduct(d, u);
    const float L = Vector3Distance(a, b), r = R * 0.62f;
    mb.Lathe(a, d, {{0, r * 0.7f}, {0.03f, r}, {L - 0.03f, r}, {L, r * 0.7f}}, 24, body, SM_METAL);
    for (float f : {0.02f, 0.5f, 0.98f}) mb.Lathe(Vector3Add(a, Vector3Scale(d, L * f - 0.012f)), d, {{0, r * 1.06f}, {0.024f, r * 1.06f}}, 24, cap, SM_METAL);
    for (int i = 0; i < n; i++) {
        const float g = 2 * PI * i / n;
        const Vector3 o = Vector3Add(Vector3Scale(u, cosf(g)), Vector3Scale(v, sinf(g))), w = Vector3CrossProduct(d, o);
        for (int k = 0; k < 2; k++)
            mb.OBox(Vector3Add(VLerp(a, b, 0.265f + 0.47f * k), Vector3Scale(o, (r + R) / 2)), Vector3Scale(d, L * 0.225f), Vector3Scale(o, (R - r) / 2), Vector3Scale(w, 0.005f), fin, SM_METAL);
    }
}
// 折りたたみ式の細長い骨組みのブーム: 三角断面（縦の棒 3 本、段ごとの横棒と斜めの棒）
inline void MastBoom(ShipMeshBuilder& mb, Vector3 a, Vector3 b, float r, int bays, float rod, Color c) {
    const Vector3 d = Vector3Normalize(Vector3Subtract(b, a)), t = fabsf(d.z) < 0.9f ? Vector3{0, 0, 1} : Vector3{1, 0, 0};
    const Vector3 u = Vector3Normalize(Vector3CrossProduct(d, t)), v = Vector3CrossProduct(d, u);
    auto P = [&](int k, int i) {
        const float g = 2 * PI * i / 3;
        return Vector3Add(VLerp(a, b, (float)k / bays), Vector3Add(Vector3Scale(u, cosf(g) * r), Vector3Scale(v, sinf(g) * r)));
    };
    for (int i = 0; i < 3; i++) {
        mb.Strut(P(0, i), P(bays, i), rod, c, SM_METAL);
        for (int k = 0; k <= bays; k++) {
            mb.Strut(P(k, i), P(k, i + 1), rod * 0.7f, c, SM_METAL);
            if (k < bays) mb.Strut(P(k, i), P(k + 1, i + 1), rod * 0.5f, c, SM_METAL);
        }
    }
}
// 4 本 1 組の小さな姿勢制御エンジン（dirs の向きへ噴く）
inline void ThrusterPod(ShipMeshBuilder& mb, Vector3 c, float h, const std::vector<Vector3>& dirs, Color box) {
    mb.Box(c, {h, h, h}, box, SM_METAL);
    for (const Vector3& d : dirs) mb.Lathe(Vector3Add(c, Vector3Scale(d, h)), d, {{0, h * 0.2f}, {h * 0.4f, h * 0.22f}, {h * 1.1f, h * 0.48f}}, 12, {150, 146, 140, 255}, SM_NOZZLE);
}

// ガリレオの大気圏突入機（減速モジュール）: 直径 1.26 m・高さ 0.86 m、前は 45° の円錐の前面シールド、後ろは丸い後部カバー（NASA の値）。
// 色と札の並びは組み立ての写真から。o はシールドの縁の中心、ax は先の向き
inline void GalileoProbeShell(ShipMeshBuilder& mb, Vector3 o, Vector3 ax) {
    const Color amber = {188, 124, 48, 255}, blk = {36, 34, 34, 255}, rim = {74, 70, 68, 255}, back = {58, 44, 36, 255}, tag = {214, 212, 204, 255}, line = {96, 60, 26, 255};
    const Vector3 t = fabsf(ax.y) < 0.9f ? Vector3{0, 1, 0} : Vector3{1, 0, 0}, u = Vector3Normalize(Vector3CrossProduct(ax, t)), v = Vector3CrossProduct(ax, u), bk = Vector3Negate(ax);
    auto P = [&](float d, float r, float g) { return Vector3Add(Vector3Add(o, Vector3Scale(ax, d)), Vector3Add(Vector3Scale(u, r * cosf(g)), Vector3Scale(v, r * sinf(g)))); };
    mb.Lathe(o, ax, {{-0.04f, 0.632f}, {0, 0.632f}}, 56, rim, SM_METAL);
    mb.Lathe(o, ax, {{0, 0.631f}, {0.21f, 0.421f}}, 56, blk, SM_METAL);
    mb.Lathe(o, ax, {{0.21f, 0.421f}, {0.475f, 0.157f}, {0.505f, 0.118f}, {0.53f, 0.062f}, {0.539f, 0.015f}}, 56, amber, SM_METAL);
    for (int i = 0; i < 24; i++) {
        const float g = 2 * PI * i / 24, w = 0.012f;
        const Vector3 n = Vector3Normalize(Vector3Add(ax, Vector3Subtract(P(0, 1, g), o))), s = Vector3CrossProduct(n, ax);
        const Vector3 sl = Vector3Normalize(Vector3CrossProduct(n, s));
        mb.Quad(Vector3Add(P(0.212f, 0.421f, g), Vector3Scale(n, 0.004f)), Vector3Scale(s, w), Vector3Scale(sl, 0.016f), tag, SM_PAINT);
        if (i % 2 == 0) {
            mb.Quad(Vector3Add(P(0.07f, 0.562f, g), Vector3Scale(n, 0.004f)), Vector3Scale(s, 0.05f), Vector3Scale(sl, 0.016f), tag, SM_PAINT);
            mb.Strut(P(0.215f, 0.419f, g + 0.13f), P(0.475f, 0.159f, g + 0.13f), 0.004f, line, SM_METAL);
        }
    }
    std::vector<Vector2> cap;                                           // 後部カバー: 球の一部
    for (int k = 0; k <= 8; k++) {
        const float a = asinf(0.57f / 0.72f) * (1 - k / 8.0f);
        cap.push_back({0.04f + 0.72f * cosf(a) - 0.72f * cosf(asinf(0.57f / 0.72f)), 0.72f * sinf(a) + 0.001f});
    }
    mb.Lathe(o, bk, cap, 56, back, SM_METAL);
    mb.Lathe(o, bk, {{0.04f, 0.60f}, {0.06f, 0.575f}}, 56, rim, SM_METAL);
    mb.Lathe(o, bk, {{0.30f, 0.17f}, {0.322f, 0.16f}}, 28, rim, SM_METAL);                                    // パラシュートを撃ち出す口のふた
    {
        const Vector3 n = Vector3Normalize(Vector3Add(Vector3Scale(bk, 0.85f), Vector3Scale(u, 0.53f)));      // 点検の口
        mb.Lathe(Vector3Add(Vector3Add(o, Vector3Scale(ax, 0.40f)), Vector3Scale(n, 0.712f)), n, {{0, 0.11f}, {0.012f, 0.105f}}, 24, rim, SM_METAL);
    }
    for (int i = 0; i < 3; i++) mb.OBox(P(-0.05f, 0.60f, 2 * PI * i / 3 + 0.3f), Vector3Scale(ax, 0.03f), Vector3Scale(u, 0.03f), Vector3Scale(v, 0.03f), {176, 140, 72, 255}, SM_METAL);
}

// ふたの無い回転体（端をふさがない Lathe）。prof を dir の向きに並べると外向き、逆に並べると内向きの面になる
inline void OpenLathe(ShipMeshBuilder& mb, Vector3 o, Vector3 dir, const std::vector<Vector2>& prof, int segs, Color c, ShipMat m) {
    const Vector3 t = fabsf(dir.y) < 0.9f ? Vector3{0, 1, 0} : Vector3{1, 0, 0}, u = Vector3Normalize(Vector3CrossProduct(dir, t)), v = Vector3CrossProduct(dir, u);
    auto ring = [&](Vector2 p) {
        std::vector<Vector3> r;
        for (int i = 0; i < segs; i++) {
            const float a = 2 * PI * i / segs;
            r.push_back(Vector3Add(Vector3Add(o, Vector3Scale(dir, p.x)), Vector3Add(Vector3Scale(u, cosf(a) * p.y), Vector3Scale(v, sinf(a) * p.y))));
        }
        return r;
    };
    for (size_t k = 0; k + 1 < prof.size(); k++) mb.Grid({ring(prof[k]), ring(prof[k + 1])}, true, std::vector<std::vector<Color>>(2, std::vector<Color>(segs, c)), m);
}

// ホイヘンスの前面シールド（直径 2.7 m、半頂角 60°、先の丸みの半径 1.25 m）と後部カバー。ESA の値で、降下モジュールとの位置は NASA の論文の断面図から。
// o は降下モジュールの輪の中心、ax は先の向き。mli: 大気に入るまで全体を包む断熱材。cover: 後部カバーを付けるか
inline void HuygensShell(ShipMeshBuilder& mb, Vector3 o, Vector3 ax, bool mli, bool cover, bool front = true) {
    const Color amber = {194, 138, 60, 255}, tile = {142, 98, 62, 255}, line = mli ? Color{146, 98, 38, 255} : Color{92, 62, 40, 255}, sil = {206, 204, 196, 255};
    const Vector3 t = fabsf(ax.y) < 0.9f ? Vector3{0, 1, 0} : Vector3{1, 0, 0}, u = Vector3Normalize(Vector3CrossProduct(ax, t)), v = Vector3CrossProduct(ax, u), bk = Vector3Negate(ax);
    auto P = [&](float d, float r, float g) { return Vector3Add(Vector3Add(o, Vector3Scale(ax, d)), Vector3Add(Vector3Scale(u, r * cosf(g)), Vector3Scale(v, r * sinf(g)))); };
    std::vector<Vector2> f = {{-0.265f, 1.335f}, {-0.226f, 1.35f}, {-0.02f, 0.99f}, {0.193f, 0.625f}};        // 縁 → 円錐 → 球の先
    for (int k = 5; k >= 0; k--) f.push_back({0.36f - 1.25f * (1 - cosf(PI / 6 * k / 6)), 1.25f * sinf(PI / 6 * k / 6) + 0.001f});
    const Color c = mli ? amber : tile;
    const ShipMat m = mli ? SM_METAL : SM_PAINT;
    if (front) {
    OpenLathe(mb, o, ax, f, 64, c, m);
    OpenLathe(mb, o, bk, {{0.265f, 1.335f}, {0.03f, 0.95f}, {-0.16f, 0.60f}, {-0.29f, 0.30f}, {-0.32f, 0.01f}}, 64, mli ? amber : sil, m);   // シールドの裏
    const int n = mli ? 12 : 24;
    for (int i = 0; i < n; i++) {                                       // 断熱材の合わせ目・耐熱タイルの目地
        const float g = 2 * PI * i / n;
        mb.Strut(P(-0.224f, 1.352f, g), P(0.195f, 0.627f, g), 0.006f, line, m);
        if (i % 2 == 0 || mli) mb.Strut(P(0.195f, 0.627f, g), P(0.345f, 0.19f, g), 0.006f, line, m);
        for (const Vector2 q : {Vector2{-0.02f, 0.99f}, {0.193f, 0.625f}, {-0.226f, 1.35f}}) mb.Strut(P(q.x + 0.002f, q.y + 0.001f, g), P(q.x + 0.002f, q.y + 0.001f, g + 2 * PI / n), 0.005f, line, m);
    }
    if (mli) mb.Lathe(o, ax, {{0.345f, 0.233f}, {0.363f, 0.225f}}, 32, {232, 230, 224, 255}, SM_PAINT);       // 熱を逃がす白い板（0.17 m²）
    }
    if (!cover) return;
    const Color b = mli ? amber : Color{198, 192, 180, 255};
    const std::vector<Vector2> h = {{0.10f, 0.80f}, {0.16f, 0.77f}, {0.30f, 0.71f}, {0.47f, 0.58f}, {0.56f, 0.47f}, {0.60f, 0.30f}, {0.61f, 0.05f}};
    mb.Lathe(o, bk, h, 48, b, m);
    for (int i = 0; i < 12; i++)
        for (size_t k = 0; k + 1 < h.size(); k++) mb.Strut(P(-h[k].x - 0.002f, h[k].y + 0.002f, PI / 6 * i), P(-h[k + 1].x - 0.002f, h[k + 1].y + 0.002f, PI / 6 * i), 0.005f, mli ? line : Color{150, 146, 138, 255}, m);
    mb.Lathe(o, bk, {{0.605f, 0.15f}, {0.622f, 0.145f}}, 24, mli ? line : Color{170, 166, 158, 255}, SM_METAL);        // 最初のパラシュートを撃ち出す所
    for (int i = 0; i < 3; i++) mb.Lathe(P(-0.14f, 0.80f, 2 * PI * i / 3), bk, {{0, 0.05f}, {0.05f, 0.05f}, {0.09f, 0.025f}}, 14, sil, SM_METAL);   // カッシーニとつなぐ金具
}

// カッシーニ: 探査機の座標のまま（-Z が高利得アンテナ、+Y が磁力計のブーム、+X が観測装置の台、-X がホイヘンス）。全高 6.8 m、アンテナの
// 直径 4 m、ブーム 11 m（10.5 m のマスト）、電波観測のアンテナ 3 本は各 10 m（NAIF の資料の向き）。細かい部品の形と位置は、JPL の図から読んだ目安
inline void CassiniParts(ShipMeshBuilder& mb, bool huygens) {
    const Color gold = {186, 140, 58, 255}, blk = {40, 38, 38, 255}, grey = {150, 153, 160, 255}, dark = {58, 60, 66, 255}, white = {230, 230, 226, 255},
                louver = {176, 180, 188, 255}, amber = {150, 104, 40, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1};
    auto dir = [](float deg) { return Vector3{cosf(deg * DEG2RAD), sinf(deg * DEG2RAD), 0}; };
    auto at = [&](float deg, float r, float side, float z) {
        const Vector3 n = dir(deg), t = dir(deg + 90);
        return Vector3{n.x * r + t.x * side, n.y * r + t.y * side, z};
    };
    // 高利得アンテナ（裏に補強の輪と 12 本の支え）、副反射鏡の三脚、低利得アンテナ
    mb.Dish({0, 0, -0.75f}, F, 2.0f, 0.75f, white, SM_PAINT);
    mb.Revolve(0, 0, {{-0.76f, 1.99f}, {-0.78f, 2.02f}, {-0.72f, 2.03f}, {-0.70f, 1.98f}}, 64, white, SM_PAINT);
    mb.Revolve(0, 0, {{-0.10f, 1.2f}, {0.02f, 1.2f}, {0.02f, 1.12f}, {-0.02f, 1.12f}}, 48, grey, SM_PAINT);
    for (int i = 0; i < 12; i++) {
        const float g = 30.0f * i;
        mb.Strut(at(g, 1.88f, 0, -0.60f), at(g, 1.16f, 0, -0.02f), 0.022f, grey, SM_PAINT);
        mb.Strut(at(g, 1.16f, 0, 0), at(g + 15, 0.92f, 0, 0.5f), 0.02f, dark, SM_METAL);
        mb.Strut(at(g + 30, 1.16f, 0, 0), at(g + 15, 0.92f, 0, 0.5f), 0.02f, dark, SM_METAL);
    }
    mb.Lathe({0, 0, 0.02f}, F, {{0, 0.30f}, {0.10f, 0.28f}, {0.14f, 0.2f}, {0.34f, 0.16f}}, 24, grey, SM_METAL);
    for (int i = 0; i < 9; i++) mb.Box({-0.32f + 0.08f * i, 0.36f, -0.12f}, {0.032f, 0.05f, 0.09f}, louver, SM_METAL);   // レーダーの給電部
    mb.Lathe({0, 0, -1.36f}, F, {{0, 0.36f}, {0.05f, 0.36f}, {0.10f, 0.2f}}, 32, white, SM_PAINT);
    mb.Lathe({0, 0, -1.46f}, F, {{0, 0.1f}, {0.14f, 0.1f}}, 16, white, SM_PAINT);
    for (int i = 0; i < 3; i++) {
        const float g = 120.0f * i + 30;
        for (int e = -1; e <= 1; e += 2) mb.Strut(at(g, 1.02f, e * 0.22f, -0.2f), at(g + e * 30, 0.3f, 0, -1.37f), 0.02f, white, SM_PAINT);
        mb.Strut(at(g, 0.28f, 0, -1.42f), {0, 0, -1.8f}, 0.01f, white, SM_PAINT);
    }
    mb.Lathe({0, 0, -1.76f}, F, {{0, 0.035f}, {0.08f, 0.045f}, {0.14f, 0.02f}}, 12, white, SM_PAINT);
    // 十二角形の電子機器室（区画ごとの板と放熱のよろい戸）、その下の上部機器室（少しすぼまる）
    mb.Prism({0, 0, 0.45f}, {0, 0, 1.0f}, 0.98f, 12, 0, blk, SM_METAL);
    for (float z : {0.45f, 1.0f}) mb.Prism({0, 0, z - 0.025f}, {0, 0, z + 0.025f}, 1.02f, 12, 0, gold, SM_METAL);
    for (int i = 0; i < 12; i++) {
        const float g = 30.0f * i + 15, r = 0.955f;
        mb.OBox(at(g, r, 0, 0.72f), Vector3Scale(dir(g), 0.02f), Vector3Scale(dir(g + 90), 0.215f), {0, 0, 0.2f}, i % 3 == 0 ? grey : gold, SM_METAL);
        if (i % 3 == 0)
            for (int k = 0; k < 8; k++) mb.OBox(at(g, r + 0.028f, 0, 0.56f + 0.046f * k), Vector3Scale(dir(g), 0.008f), Vector3Scale(dir(g + 90), 0.19f), {0, 0, 0.017f}, louver, SM_METAL);
    }
    mb.OBox(at(-75, 1.08f, 0, 0.55f), Vector3Scale(dir(-75), 0.14f), Vector3Scale(dir(15), 0.24f), {0, 0, 0.3f}, louver, SM_METAL);   // レーダーの電子機器
    mb.OBox(at(-75, 1.225f, 0, 0.55f), Vector3Scale(dir(-75), 0.006f), Vector3Scale(dir(15), 0.21f), {0, 0, 0.012f}, dark, SM_PAINT);
    mb.Lathe({0, 0, 1.02f}, A, {{0, 0.96f}, {0.12f, 0.96f}, {0.55f, 0.76f}, {0.66f, 0.76f}}, 12, gold, SM_METAL);
    // 推進モジュール: 円筒と継ぎ目の帯、縦の配管、ヘリウムのタンク、球形のヒドラジンのタンク
    mb.Lathe({0, 0, 1.68f}, A, {{0, 0.72f}, {1.85f, 0.72f}}, 40, blk, SM_METAL);
    for (int k = 0; k < 6; k++) mb.Lathe({0, 0, 1.70f + 0.35f * k}, A, {{0, 0.735f}, {0.035f, 0.735f}}, 40, k % 2 ? dark : gold, SM_METAL);
    for (int i = 0; i < 10; i++) mb.Tube(at(36.0f * i + 8, 0.745f, 0, 1.72f), at(36.0f * i + 8, 0.745f, 0, 3.5f), 0.012f, 6, grey, SM_METAL);
    mb.Lathe(at(105, 0.98f, 0, 2.05f), A, {{0, 0.06f}, {0.08f, 0.19f}, {0.22f, 0.24f}, {1.05f, 0.24f}, {1.19f, 0.19f}, {1.27f, 0.06f}}, 24, blk, SM_METAL);
    for (float z : {2.35f, 3.0f}) mb.Strut(at(105, 0.7f, 0, z), at(105, 0.8f, 0, z), 0.05f, grey, SM_METAL);
    {
        std::vector<Vector2> ball;
        for (int k = 0; k <= 16; k++) ball.push_back({-0.36f * cosf(PI * k / 16), 0.36f * sinf(PI * k / 16) + 0.0005f});
        const Vector3 c = at(-62, 1.16f, 0, 2.75f);
        mb.Revolve(c.x, c.y, [&] { auto q = ball; for (auto& e : q) e.x += c.z; return q; }(), 28, white, SM_PAINT);
        for (int e = -1; e <= 1; e += 2)
            for (float z : {2.35f, 3.15f}) mb.Strut(at(-62, 0.7f, e * 0.3f, z), at(-62, 0.98f, e * 0.18f, 2.75f + (z - 2.75f) * 0.45f), 0.022f, white, SM_PAINT);
    }
    mb.OBox(at(-20, 0.80f, 0, 2.75f), Vector3Scale(dir(-20), 0.04f), Vector3Scale(dir(70), 0.26f), {0, 0, 0.62f}, louver, SM_METAL);     // 推進系の機器の覆い
    // 下部機器室: 短い円筒、リアクション・ホイール、傾いた遮光板の付いた RTG 3 基
    mb.Lathe({0, 0, 3.53f}, A, {{0, 0.8f}, {0.05f, 0.84f}, {0.5f, 0.84f}, {0.58f, 0.7f}, {0.72f, 0.55f}}, 36, amber, SM_METAL);
    for (int i = 0; i < 3; i++) {
        const float g = 20 + 120.0f * i;
        const Vector3 a = at(g, 1.0f, 0, 3.66f), b = at(g, 2.05f, 0, 4.0f), ax = Vector3Normalize(Vector3Subtract(b, a)), sd = dir(g + 90), up = Vector3CrossProduct(sd, ax);
        RtgUnit(mb, a, b, 0.21f, 8);
        for (int e = -1; e <= 1; e += 2) {
            mb.Strut(at(g, 0.8f, e * 0.22f, 3.58f), Vector3Add(a, Vector3Scale(sd, e * 0.1f)), 0.025f, grey, SM_METAL);
            mb.Strut(at(g, 0.8f, e * 0.22f, 3.95f), Vector3Add(a, Vector3Scale(sd, e * 0.1f)), 0.025f, grey, SM_METAL);
        }
        const float sg = up.z < 0 ? 1.0f : -1.0f;                       // 遮光板はアンテナの側。3 枚の板で曲げる
        for (int k = -1; k <= 1; k++) {
            const float q = 38 * DEG2RAD * k;
            const Vector3 n = Vector3Add(Vector3Scale(up, sg * cosf(q)), Vector3Scale(sd, sinf(q))), w = Vector3CrossProduct(ax, n);
            mb.OBox(Vector3Add(VLerp(a, b, 0.5f), Vector3Scale(n, 0.34f)), Vector3Scale(ax, 0.56f), Vector3Scale(w, 0.12f), Vector3Scale(n, 0.005f), louver, SM_METAL);
        }
        mb.Lathe(at(g + 60, 0.84f, 0, 3.72f), dir(g + 60), {{0, 0.17f}, {0.05f, 0.19f}, {0.14f, 0.19f}, {0.19f, 0.12f}}, 24, dark, SM_METAL);
    }
    // 姿勢制御エンジン 4 組（白い支柱の先）
    for (int i = 0; i < 4; i++) {
        const float g = 45 + 90.0f * i;
        const Vector3 c = at(g, 1.75f, 0, 4.35f);
        for (int e = -1; e <= 1; e++) mb.Strut(at(g, e ? 0.82f : 0.7f, e * 0.32f, e ? 3.6f : 4.1f), c, 0.022f, white, SM_PAINT);
        const float sy = sinf(g * DEG2RAD) > 0 ? 1.0f : -1.0f;
        ThrusterPod(mb, c, 0.085f, {A, {0, sy, 0}}, blk);
        ThrusterPod(mb, Vector3Add(c, {0.0f, 0.0f, -0.18f}), 0.07f, {A, {0, sy, 0}}, dark);
    }
    // 主エンジン 2 基（首振りの台と、折りたたみ式の覆いの枠）
    for (int e = -1; e <= 1; e += 2) {
        const float x = 0.27f * e;
        mb.Box({x, 0, 4.28f}, {0.12f, 0.12f, 0.06f}, dark, SM_METAL);
        mb.Revolve(x, 0, {{4.30f, 0.06f}, {4.40f, 0.05f}, {4.46f, 0.07f}, {4.60f, 0.14f}, {4.76f, 0.19f}, {4.90f, 0.22f}, {4.90f, 0.21f}, {4.62f, 0.12f}, {4.46f, 0.05f}}, 28, dark, SM_NOZZLE);
        for (int k = 0; k < 4; k++) mb.Strut({x + 0.1f * cosf(PI / 2 * k), 0.1f * sinf(PI / 2 * k), 4.3f}, {x + 0.06f * cosf(PI / 2 * k + 0.8f), 0.06f * sinf(PI / 2 * k + 0.8f), 4.46f}, 0.01f, grey, SM_METAL);
    }
    for (int i = 0; i < 9; i++) {                                      // たたんだ覆い（-Y の側）
        const float g = PI + PI * i / 8, h = PI + PI * (i + 1) / 8;
        if (i < 8)
            for (int k = 0; k < 3; k++)
                mb.Strut({0.62f * cosf(g), 0.38f * sinf(g) - 0.05f * k, 4.18f + 0.05f * k}, {0.62f * cosf(h), 0.38f * sinf(h) - 0.05f * k, 4.18f + 0.05f * k}, 0.018f, gold, SM_METAL);
    }
    // 磁力計のブーム（+Y）: 収納筒と 10.5 m のマスト、磁力計 2 か所
    mb.Lathe({0, 0.55f, 0.28f}, {0, 1, 0}, {{0, 0.15f}, {0.05f, 0.17f}, {0.75f, 0.17f}, {0.8f, 0.2f}, {0.86f, 0.2f}}, 24, gold, SM_METAL);
    MastBoom(mb, {0, 1.4f, 0.28f}, {0, 11.9f, 0.28f}, 0.1f, 60, 0.008f, gold);
    for (float y : {6.4f, 11.95f}) {
        mb.Box({0, y, 0.28f}, {0.11f, 0.09f, 0.11f}, gold, SM_METAL);
        for (int e = -1; e <= 1; e += 2) mb.Lathe({0.11f * e, y, 0.28f}, {(float)e, 0, 0}, {{0, 0.07f}, {0.08f, 0.07f}}, 16, y < 7 ? white : gold, SM_METAL);
    }
    // 電波・プラズマ波のアンテナ 3 本: ブームをはさむ 120° の V 字（X-Y 面から 37° アンテナ側へ起こした面）と、+Z から 37° の 1 本
    {
        const Vector3 o = {0, 1.0f, 1.2f};
        const float c37 = cosf(37 * DEG2RAD), s37 = sinf(37 * DEG2RAD);
        mb.Box({0, 0.98f, 1.2f}, {0.16f, 0.14f, 0.13f}, dark, SM_METAL);
        for (Vector3 d : {Vector3{0.8660f, 0.5f * c37, -0.5f * s37}, Vector3{-0.8660f, 0.5f * c37, -0.5f * s37}, Vector3{0, s37, c37}}) {
            mb.Lathe(o, d, {{0.1f, 0.05f}, {0.42f, 0.05f}}, 12, grey, SM_METAL);
            mb.Tube(Vector3Add(o, Vector3Scale(d, 0.4f)), Vector3Add(o, Vector3Scale(d, 10.0f)), 0.0143f, 6, grey, SM_METAL);
        }
    }
    // +X の観測装置の台: 望遠・広角カメラ、赤外分光計、可視赤外の分光計、紫外分光計（どれも -Y を向く。放熱板は +X）、恒星カメラ 2 台（+X）
    mb.Box({0.98f, 0.0f, 1.95f}, {0.05f, 0.55f, 0.75f}, blk, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {
        mb.Strut({0.93f, 0.45f * e, 1.3f}, {0.8f, 0.4f * e, 1.0f}, 0.03f, grey, SM_METAL);
        mb.Strut({0.93f, 0.45f * e, 2.6f}, {0.6f, 0.35f * e, 2.9f}, 0.03f, grey, SM_METAL);
    }
    auto scope = [&](float x, float z, float y0, float y1, float r, Color c) {   // -Y を向く筒
        mb.Lathe({x, y0, z}, {0, -1, 0}, {{0, r * 0.9f}, {0.04f, r}, {y0 - y1, r}}, 24, c, SM_PAINT);
        mb.Lathe({x, y1, z}, {0, -1, 0}, {{0, r * 1.08f}, {0.03f, r * 1.08f}}, 24, grey, SM_METAL);
        mb.Disc({x, y1 - 0.032f, z}, {0, -1, 0}, r * 0.9f, 24, {12, 12, 16, 255}, SM_GLASS);
    };
    scope(1.17f, 2.12f, 0.42f, -0.52f, 0.125f, white);                  // 望遠カメラ
    scope(1.14f, 2.42f, 0.15f, -0.34f, 0.08f, white);                   // 広角カメラ
    scope(1.24f, 1.55f, 0.1f, -0.42f, 0.27f, gold);                     // 赤外分光計（口径 50 cm）
    mb.Box({1.2f, 0.32f, 1.55f}, {0.17f, 0.2f, 0.24f}, gold, SM_METAL);
    scope(1.14f, 2.72f, 0.2f, -0.36f, 0.115f, gold);                    // 可視赤外の分光計
    mb.Box({1.13f, 0.36f, 2.66f}, {0.12f, 0.16f, 0.14f}, gold, SM_METAL);
    mb.Box({1.12f, -0.1f, 1.92f}, {0.08f, 0.36f, 0.045f}, dark, SM_METAL);   // 紫外分光計
    for (float z : {2.12f, 2.42f}) mb.Lathe({1.24f, 0.32f, z}, {1, 0, 0}, {{0, 0.05f}, {0.1f, 0.13f}, {0.12f, 0.13f}}, 20, louver, SM_METAL);
    mb.Lathe({1.24f, 0.36f, 2.68f}, {1, 0, 0}, {{0, 0.08f}, {0.08f, 0.22f}, {0.1f, 0.22f}}, 24, white, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) mb.Lathe({1.0f, 0.62f, 1.75f + 0.13f * e}, {1, 0, 0}, {{0, 0.06f}, {0.18f, 0.06f}, {0.3f, 0.09f}}, 16, dark, SM_METAL);
    // -X の側: 粒子と場の観測装置の台、塵の計測器、ラングミュア・プローブ
    mb.OBox(at(215, 1.32f, 0, 0.92f), Vector3Scale(dir(215), 0.32f), Vector3Scale(dir(305), 0.32f), {0, 0, 0.03f}, grey, SM_METAL);
    for (int e = -1; e <= 1; e += 2) mb.Strut(at(215, 0.94f, e * 0.25f, 0.65f), at(215, 1.6f, e * 0.28f, 0.9f), 0.02f, grey, SM_METAL);
    mb.OBox(at(215, 1.42f, 0.16f, 1.1f), Vector3Scale(dir(215), 0.15f), Vector3Scale(dir(305), 0.12f), {0, 0, 0.14f}, gold, SM_METAL);
    mb.OBox(at(215, 1.4f, -0.16f, 0.78f), Vector3Scale(dir(215), 0.14f), Vector3Scale(dir(305), 0.12f), {0, 0, 0.1f}, dark, SM_METAL);
    mb.Lathe(at(215, 1.4f, 0.14f, 0.78f), {-1, 0, 0}, {{0, 0.09f}, {0.2f, 0.09f}, {0.26f, 0.12f}}, 18, grey, SM_METAL);
    mb.OBox({0.35f, -1.12f, 1.25f}, {0.24f, 0, 0}, {0, 0.13f, 0}, {0, 0, 0.17f}, gold, SM_METAL);                                       // 高速中性粒子カメラ（-Y）
    for (int k = 0; k < 9; k++) mb.Box({0.15f + 0.05f * k, -1.27f, 1.25f}, {0.008f, 0.03f, 0.14f}, louver, SM_METAL);
    mb.Lathe(at(150, 1.0f, 0, 1.3f), Vector3Normalize({-0.7f, 0.7f, -0.2f}), {{0, 0.12f}, {0.14f, 0.12f}, {0.16f, 0.22f}, {0.5f, 0.22f}}, 28, gold, SM_METAL);
    mb.Tube(at(195, 1.0f, 0, 0.9f), {-2.2f, -0.35f, 0.75f}, 0.012f, 6, grey, SM_METAL);
    mb.Lathe({-2.2f, -0.35f, 0.75f}, {-1, 0, 0}, {{-0.03f, 0.02f}, {0, 0.035f}, {0.03f, 0.02f}}, 12, gold, SM_METAL);
    // ホイヘンスを支える輪と枠（切り離した後も残る）、ホイヘンス（直径 2.7 m。前面シールドが外を向く）
    const Vector3 X = {-1, 0, 0};
    mb.Lathe({-0.8f, 0, 2.4f}, X, {{0, 0.62f}, {0.1f, 0.62f}}, 36, grey, SM_METAL);
    for (int i = 0; i < 6; i++) {
        const float g = PI / 3 * i + PI / 6;
        mb.Strut({-0.85f, 0.6f * cosf(g), 2.4f + 0.6f * sinf(g)}, {-0.45f, 0.55f * (cosf(g) > 0 ? 1.0f : -1.0f), 2.4f + 0.85f * sinf(g)}, 0.028f, grey, SM_METAL);
    }
    if (huygens) {
        HuygensShell(mb, {-1.51f, 0, 2.4f}, X, true, true);
    }
}

// ニュー・ホライズンズ: 探査機の +Y（アンテナ）が -Z、+X（RTG）が +X、+Z（Alice・Ralph の側）が +Y。全体で 3.2 × 2.2 × 2.7 m、アンテナの直径
// 2.1 m（APL の値）。細かい部品の形と位置は、APL の図と NAIF の配置図から読んだ目安
inline void NewHorizonsParts(ShipMeshBuilder& mb) {
    const Color gold = {198, 152, 56, 255}, seam = {150, 110, 38, 255}, grey = {150, 153, 160, 255}, dark = {52, 54, 60, 255}, white = {232, 232, 228, 255},
                blk = {22, 22, 26, 255}, louver = {180, 184, 192, 255}, copper = {150, 96, 62, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1}, B = {-1, 0, 0};
    const float zf = -0.30f, za = 0.38f;                                // アンテナ側と反対側の甲板
    const std::vector<Vector2> body = {{-0.88f, -1.0f}, {-0.88f, 1.0f}, {-0.42f, 1.18f}, {0.9f, 0.36f}, {0.9f, -0.36f}, {-0.42f, -1.18f}};
    mb.Extrude(body, zf, za, gold, SM_METAL);
    for (size_t i = 0; i < body.size(); i++) {                          // 断熱材の合わせ目と、面ごとの留め具の列
        const Vector2 p = body[i], q = body[(i + 1) % body.size()];
        const float L = std::hypot(q.x - p.x, q.y - p.y);
        Vector3 n = {(q.y - p.y) / L, (p.x - q.x) / L, 0};
        if (n.x * p.x + n.y * p.y < 0) n = Vector3Negate(n);
        for (float z : {zf, za}) mb.Strut({p.x, p.y, z}, {q.x, q.y, z}, 0.014f, seam, SM_METAL);
        mb.Strut({p.x, p.y, zf}, {p.x, p.y, za}, 0.014f, seam, SM_METAL);
        const int m = (int)(L / 0.17f);
        for (int k = 1; k < m; k++)
            for (float z : {zf + 0.06f, za - 0.06f})
                mb.OBox({p.x + (q.x - p.x) * k / m + n.x * 0.004f, p.y + (q.y - p.y) * k / m + n.y * 0.004f, z}, Vector3Scale(n, 0.005f), {-n.y * 0.014f, n.x * 0.014f, 0}, {0, 0, 0.014f}, louver, SM_METAL);
    }
    // アンテナ: 円すいの台、直径 2.1 m の皿、3 組の支柱、副反射鏡、中利得・低利得のアンテナ
    const float rim = -0.86f;
    mb.Lathe({0, 0, zf}, F, {{0, 0.62f}, {0.14f, 0.5f}, {0.16f, 0.5f}}, 36, gold, SM_METAL);
    for (int i = 0; i < 12; i++) mb.Strut({0.66f * cosf(PI * i / 6), 0.66f * sinf(PI * i / 6), zf}, {0.55f * cosf(PI * (i + 0.5f) / 6), 0.55f * sinf(PI * (i + 0.5f) / 6), zf - 0.2f}, 0.014f, grey, SM_METAL);
    mb.Dish({0, 0, rim}, F, 1.05f, 0.40f, white, SM_PAINT);
    mb.Revolve(0, 0, {{rim - 0.005f, 1.045f}, {rim - 0.012f, 1.06f}, {rim + 0.03f, 1.062f}, {rim + 0.03f, 1.035f}}, 56, gold, SM_METAL);
    mb.Lathe({0, 0, rim + 0.40f}, F, {{0, 0.09f}, {0.16f, 0.05f}, {0.26f, 0.075f}}, 20, blk, SM_METAL);
    mb.Lathe({0, 0, -1.33f}, F, {{0, 0.17f}, {0.02f, 0.19f}, {0.06f, 0.15f}}, 28, white, SM_PAINT);
    mb.Dish({0, 0, -1.50f}, F, 0.15f, 0.06f, white, SM_PAINT);         // 中利得アンテナ（直径 30 cm）
    mb.Lathe({0, 0, -1.40f}, F, {{0, 0.04f}, {0.05f, 0.04f}}, 12, grey, SM_METAL);
    for (int i = 0; i < 3; i++) {
        const float g = 2 * PI * i / 3 + PI;
        const Vector3 foot = {0.72f * cosf(g), 0.72f * sinf(g), rim + 0.21f};
        for (int e = -1; e <= 1; e += 2) mb.Strut(foot, {0.17f * cosf(g + e * 0.9f), 0.17f * sinf(g + e * 0.9f), -1.36f}, 0.012f, gold, SM_METAL);
        mb.Strut({0.15f * cosf(g), 0.15f * sinf(g), -1.38f}, {0, 0, -1.66f}, 0.007f, gold, SM_METAL);
    }
    mb.Lathe({0, 0, -1.62f}, F, {{0, 0.03f}, {0.05f, 0.045f}, {0.09f, 0.045f}, {0.12f, 0.02f}}, 14, copper, SM_METAL);
    // RTG（長さ 1.14 m）: 六角の台枠から +X へ
    const float rx = 1.16f;
    for (int i = 0; i < 6; i++) {
        const float g = PI * i / 3 + PI / 6, h = PI * (i + 1) / 3 + PI / 6;
        const Vector3 p = {rx - 0.02f, 0.30f * cosf(g), 0.04f + 0.30f * sinf(g)}, q = {rx - 0.02f, 0.30f * cosf(h), 0.04f + 0.30f * sinf(h)};
        mb.Strut(p, q, 0.02f, louver, SM_METAL);
        for (int e = -1; e <= 1; e += 2) mb.Strut(p, {0.9f, 0.3f * (cosf(g) + 0.3f * e > 0 ? 1.0f : -1.0f), sinf(g) > 0 ? za - 0.04f : zf + 0.04f}, 0.014f, grey, SM_METAL);
        mb.Strut(p, {rx + 0.02f, 0.12f * cosf(g), 0.04f + 0.12f * sinf(g)}, 0.016f, louver, SM_METAL);
    }
    RtgUnit(mb, {rx, 0, 0.04f}, {rx + 1.14f, 0, 0.04f}, 0.211f, 8);
    // -X の面: LORRI（口径 21 cm の望遠鏡と開いたふた）、恒星カメラ 2 台、面の下の機器
    mb.Lathe({-0.88f, -0.45f, 0.02f}, B, {{0, 0.19f}, {0.03f, 0.19f}}, 32, seam, SM_METAL);
    mb.Lathe({-0.91f, -0.45f, 0.02f}, B, {{0, 0.15f}, {0.05f, 0.15f}}, 32, dark, SM_METAL);
    mb.Disc({-0.962f, -0.45f, 0.02f}, B, 0.125f, 32, blk, SM_GLASS);
    mb.OBox({-1.0f, -0.70f, 0.02f}, {0.11f, -0.06f, 0}, {0, 0, 0.17f}, {0.005f, 0.009f, 0}, gold, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {
        const Vector3 d = Vector3Normalize({-1, 0.35f * e, 0.12f * e});
        mb.Lathe({-0.86f, 0.42f + 0.16f * e, 0.12f}, d, {{0, 0.075f}, {0.08f, 0.075f}, {0.22f, 0.11f}}, 20, copper, SM_METAL);
        mb.Disc(Vector3Add({-0.86f, 0.42f + 0.16f * e, 0.12f}, Vector3Scale(d, 0.223f)), d, 0.09f, 20, blk, SM_GLASS);
    }
    mb.Box({-0.9f, 0.42f, -0.05f}, {0.03f, 0.13f, 0.08f}, louver, SM_METAL);
    // +Y の角の面: Ralph（下）と Alice（上）。どちらも -X を見る
    mb.Box({-0.68f, 1.19f, 0.20f}, {0.20f, 0.13f, 0.17f}, white, SM_PAINT);
    mb.Lathe({-0.88f, 1.20f, 0.20f}, B, {{0, 0.12f}, {0.10f, 0.12f}}, 28, dark, SM_METAL);
    mb.Disc({-0.982f, 1.20f, 0.20f}, B, 0.10f, 28, blk, SM_GLASS);
    mb.Lathe({-0.60f, 1.30f, 0.20f}, {0.12f, 1, 0}, {{0, 0.05f}, {0.05f, 0.22f}, {0.065f, 0.22f}}, 32, white, SM_PAINT);   // Ralph の放熱板
    mb.Box({-0.66f, 1.16f, -0.12f}, {0.20f, 0.10f, 0.08f}, grey, SM_METAL);
    mb.Box({-0.88f, 1.16f, -0.12f}, {0.03f, 0.035f, 0.035f}, blk, SM_PAINT);
    mb.Box({-0.60f, 1.265f, -0.12f}, {0.09f, 0.012f, 0.06f}, white, SM_PAINT);
    // -Y の角: SWAP（太陽風。外へ張り出す）と、甲板の上の PEPSSI
    mb.Box({-0.70f, -1.19f, 0.02f}, {0.13f, 0.10f, 0.16f}, white, SM_PAINT);
    mb.Lathe({-0.72f, -1.29f, 0.02f}, {0, -1, 0}, {{0, 0.10f}, {0.06f, 0.10f}, {0.08f, 0.07f}, {0.13f, 0.07f}, {0.15f, 0.11f}, {0.21f, 0.11f}}, 28, copper, SM_METAL);
    mb.Box({-0.74f, -0.86f, zf - 0.08f}, {0.09f, 0.09f, 0.08f}, gold, SM_METAL);
    mb.Lathe({-0.76f, -0.86f, zf - 0.17f}, {-0.5f, 0, -1}, {{0, 0.07f}, {0.05f, 0.11f}, {0.09f, 0.11f}}, 24, louver, SM_METAL);
    // 斜めの 2 面の放熱板、下の甲板の放熱のよろい戸・塵の計測器・ロケットとつなぐ輪、上の甲板の機器
    for (int e = -1; e <= 1; e += 2) {
        const Vector3 t = Vector3Normalize({1.32f, -0.82f * e, 0}), n = {0.82f / 1.554f, 1.32f / 1.554f * e, 0};
        auto on = [&](float s, float z, float h) { return Vector3{-0.42f + t.x * s + n.x * h, 1.18f * e + t.y * s + n.y * h, z}; };
        mb.OBox(on(0.45f, 0.04f, 0.008f), Vector3Scale(t, 0.17f), {0, 0, 0.24f}, Vector3Scale(n, 0.01f), {170, 126, 52, 255}, SM_PAINT);
        mb.OBox(on(1.1f, 0.0f, 0.006f), Vector3Scale(t, 0.10f), {0, 0, 0.12f}, Vector3Scale(n, 0.008f), grey, SM_METAL);
    }
    for (int e = -1; e <= 1; e += 2) {
        mb.Box({-0.1f, 0.62f * e, za + 0.012f}, {0.22f, 0.16f, 0.012f}, dark, SM_METAL);
        for (int k = 0; k < 12; k++) mb.Box({-0.29f + 0.0345f * k, 0.62f * e, za + 0.03f}, {0.013f, 0.145f, 0.006f}, louver, SM_METAL);
    }
    mb.Box({-0.64f, 0.0f, za + 0.012f}, {0.15f, 0.23f, 0.012f}, white, SM_PAINT);
    mb.Lathe({0, 0, za}, A, {{0, 0.40f}, {0.10f, 0.40f}, {0.10f, 0.44f}, {0.14f, 0.44f}}, 48, grey, SM_METAL);
    mb.Disc({0, 0, za + 0.143f}, A, 0.38f, 40, gold, SM_METAL);
    mb.Lathe({0, 0, za + 0.143f}, A, {{0, 0.05f}, {0.03f, 0.05f}}, 14, copper, SM_METAL);     // 反対向きの低利得アンテナ
    for (const Vector2& q : {Vector2{-0.55f, 0.62f}, Vector2{0.62f, 0.12f}, Vector2{0.55f, -0.22f}}) mb.Box({q.x, q.y, zf - 0.04f}, {0.09f, 0.06f, 0.04f}, louver, SM_METAL);
    // 姿勢制御エンジン 16 基（小さい 12、大きい 4）
    for (int e = -1; e <= 1; e += 2) {
        ThrusterPod(mb, {-0.80f, 0.90f * e, zf - 0.05f}, 0.035f, {B, {0, (float)e, 0}}, grey);
        ThrusterPod(mb, {-0.80f, 0.84f * e, za + 0.05f}, 0.035f, {B, {0, (float)e, 0}, A}, grey);
        ThrusterPod(mb, {0.72f, 0.42f * e, zf - 0.05f}, 0.035f, {{1, 0, 0}, {0, (float)e, 0}}, grey);
        ThrusterPod(mb, {0.72f, 0.42f * e, za + 0.05f}, 0.035f, {{0, (float)e, 0}}, grey);
    }
}

// ボイジャー 1・2 号: -Z が直径 3.7 m のアンテナ、+X が科学機器のブーム、+Y が 13 m の磁力計ブーム、-X が RTG。ブームの並びと各機器の位置は
// JPL の図から読んだもの、細かい部品の形と寸法、10 m のアンテナ 2 本の正確な向きは目安
// stow: 打ち上げの時の形。科学機器と RTG のブームは付け根で折れて後ろ（+Z）へ、磁力計のマストは筒の中、10 m のアンテナは巻いてある
inline void VoyagerParts(ShipMeshBuilder& mb, bool stow = false) {
    const Color white = {230, 229, 222, 255}, blk = {36, 36, 40, 255}, grey = {146, 149, 156, 255}, dark = {60, 62, 68, 255}, louver = {180, 184, 192, 255},
                gold = {214, 172, 72, 255}, foil = {176, 140, 62, 255}, glass = {10, 10, 14, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1};
    auto dir = [](float deg) { return Vector3{cosf(deg * DEG2RAD), sinf(deg * DEG2RAD), 0}; };
    auto at = [&](float deg, float r, float side, float z) {
        const Vector3 n = dir(deg), t = dir(deg + 90);
        return Vector3{n.x * r + t.x * side, n.y * r + t.y * side, z};
    };
    // アンテナ: 皿（裏に 24 本の筋）、中央の給電部、3 本の支柱と副反射鏡、先の低利得アンテナ
    const float rim = -0.62f, dep = 0.55f, zf = 0.10f, za = 0.57f;
    mb.Dish({0, 0, rim}, F, 1.85f, dep, white, SM_PAINT);
    mb.Revolve(0, 0, {{rim - 0.005f, 1.84f}, {rim - 0.015f, 1.865f}, {rim + 0.035f, 1.87f}, {rim + 0.03f, 1.825f}}, 64, white, SM_PAINT);
    auto zd = [&](float r) { return rim + dep * (1 - r * r / (1.85f * 1.85f)); };
    for (int i = 0; i < 24; i++)
        for (int k = 0; k < 4; k++) {
            const float r0 = 0.5f + 0.335f * k, r1 = r0 + 0.335f;
            mb.Strut(at(15.0f * i, r0, 0, zd(r0) + 0.014f), at(15.0f * i, r1, 0, zd(r1) + 0.014f), 0.008f, grey, SM_PAINT);
        }
    mb.Lathe({0, 0, rim + dep}, F, {{0, 0.20f}, {0.10f, 0.18f}, {0.12f, 0.10f}, {0.42f, 0.13f}}, 24, white, SM_PAINT);
    mb.Lathe({0, 0, -1.42f}, F, {{0, 0.24f}, {0.03f, 0.27f}, {0.09f, 0.2f}, {0.12f, 0.12f}}, 32, white, SM_PAINT);
    mb.Lathe({0, 0, -1.54f}, F, {{0, 0.07f}, {0.12f, 0.07f}, {0.14f, 0.11f}, {0.17f, 0.11f}}, 20, white, SM_PAINT);
    for (int i = 0; i < 3; i++)
        for (int e = -1; e <= 1; e += 2) mb.Strut(at(120.0f * i + 60, 1.12f, e * 0.16f, zd(1.13f)), at(120.0f * i + 60 + 20 * e, 0.25f, 0, -1.43f), 0.016f, white, SM_PAINT);
    for (int i = 0; i < 10; i++) {                                      // 本体とアンテナをつなぐ骨組み
        mb.Strut(at(36.0f * i, 0.85f, 0, zf), at(36.0f * i + 18, 0.95f, 0, zd(0.95f) + 0.01f), 0.014f, grey, SM_METAL);
        mb.Strut(at(36.0f * i + 36, 0.85f, 0, zf), at(36.0f * i + 18, 0.95f, 0, zd(0.95f) + 0.01f), 0.014f, grey, SM_METAL);
    }
    // 十角形の本体（差し渡し 1.78 m、高さ 47 cm。中央は燃料タンクの入る穴）。区画ごとの覆いと放熱のよろい戸
    const float ap = 0.89f, R = ap / cosf(PI / 10);
    mb.Prism({0, 0, zf}, {0, 0, za}, R, 10, 0, blk, SM_METAL);
    for (float z : {zf, za}) mb.Prism({0, 0, z - 0.015f}, {0, 0, z + 0.015f}, R + 0.015f, 10, 0, grey, SM_METAL);
    for (int i = 0; i < 10; i++) {
        const float g = 36.0f * i + 18;
        mb.Strut(at(g + 18, R + 0.005f, 0, zf), at(g + 18, R + 0.005f, 0, za), 0.014f, grey, SM_METAL);
        const bool lv = i == 1 || i == 3 || i == 6 || i == 8;
        mb.OBox(at(g, ap + 0.012f, 0, (zf + za) / 2), Vector3Scale(dir(g), 0.012f), Vector3Scale(dir(g + 90), 0.235f), {0, 0, 0.195f}, lv ? dark : blk, SM_METAL);
        if (lv)
            for (int k = 0; k < 11; k++) mb.OBox(at(g, ap + 0.034f, 0, zf + 0.065f + 0.034f * k), Vector3Scale(dir(g), 0.006f), Vector3Scale(dir(g + 90), 0.21f), {0, 0, 0.0125f}, louver, SM_METAL);
    }
    // 金のレコード（覆いの円板。直径 30 cm）
    {
        const float g = 54 + 180, r = ap + 0.024f;
        mb.Lathe(at(g, r, 0, 0.335f), dir(g), {{0, 0.165f}, {0.018f, 0.165f}, {0.018f, 0.152f}, {0.024f, 0.152f}}, 48, gold, SM_METAL);
        for (float q : {0.12f, 0.08f, 0.04f}) mb.Lathe(at(g, r + 0.024f, 0, 0.335f), dir(g), {{0, q}, {0.0015f, q}}, 40, q == 0.08f ? gold : Color{190, 148, 56, 255}, SM_METAL);
    }
    // 後ろの面: ヒドラジンの球形タンク、打ち上げの時の上段とつなぐ骨組みの残り、姿勢制御エンジン 16 基
    mb.Lathe({0, 0, za + 0.01f}, A, {{0, 0.42f}, {0.02f, 0.42f}}, 36, dark, SM_METAL);
    mb.Lathe({0, 0, za + 0.03f}, A, {{0, 0.355f}, {0.06f, 0.33f}, {0.12f, 0.28f}, {0.18f, 0.19f}, {0.21f, 0.06f}}, 36, foil, SM_METAL);
    for (int i = 0; i < 4; i++) {
        const float g = 45 + 90.0f * i;
        const Vector3 tip = at(g, 0.62f, 0, za + 0.62f);
        for (int e = -1; e <= 1; e += 2) mb.Strut(at(g + 28 * e, 0.86f, 0, za), tip, 0.02f, louver, SM_METAL);
        mb.Strut(at(g, 0.42f, 0, za), tip, 0.014f, louver, SM_METAL);
        mb.Lathe(tip, A, {{-0.03f, 0.03f}, {0.05f, 0.03f}, {0.05f, 0.05f}, {0.07f, 0.05f}}, 14, louver, SM_METAL);
        ThrusterPod(mb, at(g + 9, 0.98f, 0, za + 0.06f), 0.04f, {dir(g + 99), dir(g - 81), A}, grey);
    }
    for (int i = 0; i < 4; i++) mb.Lathe(at(90.0f * i + 20, 0.74f, 0, za + 0.01f), A, {{0, 0.022f}, {0.04f, 0.02f}, {0.12f, 0.045f}}, 14, dark, SM_NOZZLE);
    // カメラの較正に使う白い板（電力の余りを熱にして捨てる放熱板を兼ねる。磁力計ブームの反対側）と、カノープス・センサー 2 台、太陽センサー
    {
        const Vector3 c = at(-72, 1.02f, 0, za + 0.34f), n = Vector3Normalize({0.75f, -0.35f, 0.55f}), u = Vector3Normalize(Vector3CrossProduct(A, n)), v = Vector3CrossProduct(n, u);
        mb.OBox(c, Vector3Scale(u, 0.36f), Vector3Scale(v, 0.27f), Vector3Scale(n, 0.01f), white, SM_PAINT);
        for (int e = -1; e <= 1; e += 2) mb.Strut(Vector3Add(c, Vector3Add(Vector3Scale(u, 0.28f * e), Vector3Scale(v, -0.2f))), at(-72 + 14 * e, 0.88f, 0, za), 0.014f, grey, SM_METAL);
    }
    for (int e = -1; e <= 1; e += 2) mb.Lathe(at(-108, 0.72f, 0.14f * e, za + 0.09f), dir(-108), {{0, 0.06f}, {0.12f, 0.06f}, {0.3f, 0.085f}}, 16, dark, SM_METAL);
    mb.Strut(at(126, 0.9f, 0, 0.3f), at(126, 1.35f, 0, 0.02f), 0.016f, grey, SM_METAL);
    mb.Box(at(126, 1.38f, 0, 0.0f), {0.06f, 0.06f, 0.09f}, dark, SM_METAL);
    // 三角の骨組みのブーム: p0（本体側）から p1 まで
    auto truss = [&](Vector3 p0, Vector3 p1, float w0, float w1, int n) {
        const Vector3 d = Vector3Normalize(Vector3Subtract(p1, p0)), s = Vector3Normalize(Vector3CrossProduct(A, d)), u = Vector3CrossProduct(d, s);
        auto P = [&](int k, int i) {
            const float f = (float)k / n, w = w0 + (w1 - w0) * f;
            return Vector3Add(VLerp(p0, p1, f), Vector3Add(Vector3Scale(s, i == 0 ? 0.0f : i == 1 ? w : -w), Vector3Scale(u, i == 0 ? w : -w * 0.6f)));
        };
        for (int i = 0; i < 3; i++) {
            mb.Strut(P(0, i), P(n, i), 0.016f, grey, SM_METAL);
            for (int k = 0; k <= n; k++) {
                mb.Strut(P(k, i), P(k, (i + 1) % 3), 0.01f, grey, SM_METAL);
                if (k < n) mb.Strut(P(k, i), P(k + 1, (i + 1) % 3), 0.01f, grey, SM_METAL);
            }
        }
    };
    // たたむ: 足した部分を、付け根 h のまわりに後ろ（+Z）へ倒す
    size_t v0 = mb.Count();
    auto fold = [&](Vector3 h, float a) {
        if (stow) mb.TurnFrom(v0, h, a);
        v0 = mb.Count();
    };
    // 科学機器のブーム（+X）: 低エネルギー粒子・宇宙線・プラズマの計測器と、先の首振り台
    const float bz = 0.42f;
    truss({0.92f, 0, bz}, {3.0f, 0, bz + 0.12f}, 0.19f, 0.12f, 7);
    mb.Box({1.72f, 0.02f, bz + 0.28f}, {0.10f, 0.10f, 0.09f}, blk, SM_METAL);
    mb.Lathe({1.72f, 0.12f, bz + 0.30f}, {0, 1, 0}, {{0, 0.06f}, {0.12f, 0.06f}}, 16, louver, SM_METAL);
    mb.Box({2.12f, 0.26f, bz + 0.12f}, {0.15f, 0.12f, 0.12f}, blk, SM_METAL);
    for (int k = 0; k < 4; k++) mb.Lathe({2.02f + 0.07f * k, 0.36f, bz + 0.06f + 0.05f * (k % 2)}, Vector3Normalize({k < 2 ? -0.5f : 0.5f, 1, k % 2 ? 0.6f : -0.4f}), {{0, 0.028f}, {0.14f, 0.034f}}, 12, gold, SM_METAL);
    mb.Lathe({2.68f, 0.18f, bz + 0.05f}, Vector3Normalize({0.1f, 0.5f, -1}), {{0, 0.16f}, {0.12f, 0.2f}, {0.2f, 0.13f}, {0.24f, 0.13f}}, 6, foil, SM_METAL);
    // 首振り台: 望遠カメラ（焦点距離 1.5 m）と広角カメラ、赤外分光計（口径 51 cm）、紫外分光計、偏光計
    const Vector3 c = {3.14f, 0, bz + 0.12f}, L = {0, 0, 1}, sx = {1, 0, 0};
    mb.Lathe({3.0f, 0, bz + 0.12f}, sx, {{0, 0.10f}, {0.06f, 0.14f}, {0.2f, 0.14f}, {0.24f, 0.1f}}, 24, dark, SM_METAL);
    mb.Box({c.x + 0.05f, 0, c.z}, {0.09f, 0.46f, 0.10f}, blk, SM_METAL);
    auto scope = [&](float x, float y, float z0, float z1, float r, Color col) {
        mb.Lathe({x, y, z0}, L, {{0, r * 0.8f}, {0.04f, r}, {z1 - z0, r}}, 28, col, SM_METAL);
        mb.Lathe({x, y, z1}, L, {{0, r * 1.07f}, {0.025f, r * 1.07f}}, 28, grey, SM_METAL);
        mb.Disc({x, y, z1 + 0.027f}, L, r * 0.92f, 28, glass, SM_GLASS);
    };
    scope(c.x + 0.10f, 0.32f, c.z - 0.42f, c.z + 0.56f, 0.125f, white);
    scope(c.x + 0.12f, 0.60f, c.z - 0.22f, c.z + 0.32f, 0.085f, white);
    mb.Box({c.x + 0.1f, 0.47f, c.z - 0.3f}, {0.13f, 0.27f, 0.12f}, blk, SM_METAL);
    mb.Dish({c.x + 0.12f, -0.38f, c.z + 0.24f}, L, 0.255f, 0.09f, foil, SM_METAL);
    mb.Lathe({c.x + 0.12f, -0.38f, c.z - 0.3f}, L, {{0, 0.12f}, {0.2f, 0.14f}, {0.44f, 0.2f}, {0.46f, 0.262f}, {0.55f, 0.262f}, {0.55f, 0.255f}}, 32, foil, SM_METAL);
    mb.Lathe({c.x + 0.12f, -0.38f, c.z + 0.28f}, L, {{0, 0.05f}, {0.05f, 0.05f}}, 14, dark, SM_METAL);
    for (int i = 0; i < 3; i++) mb.Strut({c.x + 0.12f + 0.24f * cosf(2.094f * i), -0.38f + 0.24f * sinf(2.094f * i), c.z + 0.24f}, {c.x + 0.12f, -0.38f, c.z + 0.31f}, 0.007f, grey, SM_METAL);
    mb.Box({c.x + 0.12f, -0.02f, c.z + 0.12f}, {0.07f, 0.08f, 0.24f}, blk, SM_METAL);
    mb.Box({c.x + 0.12f, -0.02f, c.z + 0.365f}, {0.05f, 0.05f, 0.006f}, glass, SM_GLASS);
    scope(c.x + 0.12f, -0.74f, c.z - 0.12f, c.z + 0.22f, 0.075f, dark);
    fold({1.05f, 0, bz}, 84 * DEG2RAD);
    // RTG のブーム（-X）: 縦に並んだ 3 基（各 直径 40 cm、長さ 51 cm）と、外側を支える枠
    const Vector3 r0 = {-1.62f, 0, bz + 0.06f}, rd = Vector3Normalize({-1, 0, 0.12f});
    truss({-0.92f, 0, bz}, r0, 0.26f, 0.15f, 3);
    for (int i = 0; i < 3; i++) {
        const Vector3 a = Vector3Add(r0, Vector3Scale(rd, 0.05f + 0.56f * i));
        RtgUnit(mb, a, Vector3Add(a, Vector3Scale(rd, 0.51f)), 0.20f, 6);
        mb.Lathe(Vector3Add(a, Vector3Scale(rd, -0.04f)), rd, {{0, 0.16f}, {0.03f, 0.16f}}, 24, louver, SM_METAL);
    }
    const Vector3 re = Vector3Add(r0, Vector3Scale(rd, 1.72f));
    mb.Lathe(re, rd, {{0, 0.2f}, {0.03f, 0.23f}, {0.06f, 0.23f}}, 28, louver, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {
        mb.Strut(Vector3Add(re, {0.55f, 0.21f * e, 0.0f}), {-1.75f, 0.15f * e, bz + 0.52f}, 0.013f, louver, SM_METAL);
        mb.Strut({-1.75f, 0.15f * e, bz + 0.52f}, {-0.95f, 0.2f * e, za}, 0.013f, louver, SM_METAL);
    }
    mb.Strut({-1.75f, -0.15f, bz + 0.52f}, {-1.75f, 0.15f, bz + 0.52f}, 0.013f, louver, SM_METAL);
    fold({-1.05f, 0, bz}, -84 * DEG2RAD);
    // 磁力計のブーム（+Y、13 m）: 収納筒、三角断面のマスト、低磁場の磁力計（中ほどと先）、付け根の高磁場の磁力計 2 台
    mb.Lathe({0, 0.88f, 0.34f}, {0, 1, 0}, {{0, 0.13f}, {0.03f, 0.15f}, {0.5f, 0.15f}, {0.54f, 0.17f}, {0.58f, 0.17f}}, 24, louver, SM_METAL);
    if (!stow) MastBoom(mb, {0, 1.45f, 0.34f}, {0, 13.9f, 0.34f}, 0.11f, 72, 0.007f, louver);
    if (!stow) for (float y : {7.4f, 13.95f}) mb.Box({0, y, 0.34f}, {0.075f, 0.075f, 0.075f}, white, SM_PAINT);
    for (int e = 0; e < 2; e++) mb.Box({0.24f - 0.03f * e, 1.0f + 0.4f * e, 0.34f}, {0.05f, 0.05f, 0.05f}, white, SM_PAINT);
    // 電波・プラズマ波の 10 m のアンテナ 2 本（直角の V 字。付け根は磁力計ブームと RTG の間）
    const Vector3 pb = at(145, 0.98f, 0, za - 0.02f);
    mb.Box(pb, {0.09f, 0.09f, 0.07f}, dark, SM_METAL);
    if (!stow) for (float g : {110.0f, 200.0f}) {
        const Vector3 d = Vector3Normalize({cosf(g * DEG2RAD), sinf(g * DEG2RAD), 0.12f});
        mb.Tube(Vector3Add(pb, Vector3Scale(d, 0.05f)), Vector3Add(pb, Vector3Scale(d, 10.0f)), 0.0065f, 6, grey, SM_METAL);
    }
}
// パイオニア 10・11 号: -Z が直径 2.74 m のアンテナ、+Y が観測装置の区画と磁力計のブーム（中心から 6.6 m）、そこから 120° ずつの
// 2 本の支柱の先（中心から 3 m）に RTG を 2 基ずつ。本体は 1 辺 71 cm・厚さ 36 cm の六角形、全長 2.9 m（NASA SP-349）。細かい部品は目安
inline void PioneerParts(ShipMeshBuilder& mb) {
    const Color white = {230, 229, 222, 255}, foil = {186, 176, 150, 255}, gold = {196, 158, 84, 255}, grey = {146, 149, 156, 255}, dark = {52, 54, 60, 255},
                louver = {184, 188, 196, 255}, blk = {24, 24, 28, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1};
    auto dir = [](float deg) { return Vector3{cosf(deg * DEG2RAD), sinf(deg * DEG2RAD), 0}; };
    auto at = [&](float deg, float r, float side, float z) {
        const Vector3 n = dir(deg), t = dir(deg + 90);
        return Vector3{n.x * r + t.x * side, n.y * r + t.y * side, z};
    };
    // アンテナ（深さ 46 cm）と、裏に並ぶ流星物質の検出板、給電部、3 本の支柱の先の中利得アンテナ
    const float rim = -0.64f, dep = 0.46f, R = 1.37f;
    auto zd = [&](float r) { return rim + dep * (1 - r * r / (R * R)); };
    mb.Dish({0, 0, rim}, F, R, dep, white, SM_PAINT);
    mb.Revolve(0, 0, {{rim - 0.004f, R - 0.01f}, {rim - 0.012f, R + 0.015f}, {rim + 0.03f, R + 0.02f}, {rim + 0.028f, R - 0.025f}}, 56, white, SM_PAINT);
    for (int i = 0; i < 12; i++) {
        const float g = 30.0f * i + 15, r = 1.02f, sl = 2 * dep * r / (R * R);
        const Vector3 n = Vector3Normalize(Vector3Add(Vector3Scale(dir(g), sl), A)), t = dir(g + 90), u = Vector3CrossProduct(t, n);
        for (int e = -1; e <= 1; e += 2)
            mb.OBox(Vector3Add(at(g, r, e * 0.115f, zd(r)), Vector3Scale(n, 0.02f)), Vector3Scale(t, 0.10f), Vector3Scale(u, 0.19f), Vector3Scale(n, 0.006f), gold, SM_METAL);
    }
    mb.Lathe({0, 0, rim + dep}, F, {{0, 0.10f}, {0.30f, 0.10f}, {0.32f, 0.06f}, {0.62f, 0.06f}}, 20, grey, SM_METAL);
    mb.Lathe({0, 0, -1.62f}, F, {{0, 0.10f}, {0.02f, 0.17f}, {0.05f, 0.17f}, {0.07f, 0.09f}}, 28, white, SM_PAINT);
    mb.Box({0, 0, -1.78f}, {0.07f, 0.07f, 0.08f}, foil, SM_METAL);
    mb.Lathe({0, 0, -1.86f}, F, {{0, 0.045f}, {0.10f, 0.05f}, {0.34f, 0.15f}}, 24, white, SM_PAINT);
    for (int i = 0; i < 3; i++) mb.Strut(at(120.0f * i + 90, 1.0f, 0, zd(1.0f)), at(120.0f * i + 90, 0.13f, 0, -1.66f), 0.014f, white, SM_PAINT);
    // 本体と観測装置の区画、アンテナを支える骨組み、よろい戸、ロケットとつなぐ輪、後ろの低利得アンテナ
    const float ap = 0.71f * 0.8660f;
    std::vector<Vector2> bay = {{-0.355f, ap}, {0.355f, ap}, {0.60f, ap + 0.24f}, {0.36f, ap + 0.50f}, {-0.36f, ap + 0.50f}, {-0.60f, ap + 0.24f}}, hex;
    for (int i = 0; i < 6; i++) hex.push_back({0.71f * cosf(PI / 3 * i), 0.71f * sinf(PI / 3 * i)});
    for (const auto& P : {hex, bay}) {
        mb.Extrude(P, 0, 0.36f, foil, SM_METAL);
        for (size_t i = 0; i < P.size(); i++) {
            const Vector2 q = P[i], w = P[(i + 1) % P.size()];
            for (float z : {0.0f, 0.36f}) mb.Strut({q.x, q.y, z}, {w.x, w.y, z}, 0.012f, grey, SM_METAL);
            mb.Strut({q.x, q.y, 0}, {q.x, q.y, 0.36f}, 0.012f, grey, SM_METAL);
        }
    }
    for (int i = 0; i < 6; i++) {
        mb.Strut(at(60.0f * i, 0.70f, 0, 0), at(60.0f * i + 30, 0.62f, 0, zd(0.62f) + 0.01f), 0.014f, grey, SM_METAL);
        mb.Strut(at(60.0f * i + 60, 0.70f, 0, 0), at(60.0f * i + 30, 0.62f, 0, zd(0.62f) + 0.01f), 0.014f, grey, SM_METAL);
        if (i != 1) mb.OBox(at(60.0f * i + 30, ap + 0.012f, 0, 0.18f), Vector3Scale(dir(60.0f * i + 30), 0.01f), Vector3Scale(dir(60.0f * i + 120), 0.28f), {0, 0, 0.13f}, i % 2 ? gold : grey, SM_METAL);
        for (int k = 0; k < 7; k++) mb.OBox(at(60.0f * i, 0.33f + 0.043f * k, 0, 0.375f), Vector3Scale(dir(60.0f * i), 0.017f), Vector3Scale(dir(60.0f * i + 90), 0.06f + 0.012f * k), {0, 0, 0.006f}, louver, SM_METAL);
    }
    mb.OBox(at(-60, 0.66f, 0, -0.10f), Vector3Scale(dir(-60), 0.004f), Vector3Scale(dir(30), 0.114f), {0, 0, 0.076f}, {222, 178, 74, 255}, SM_METAL);   // 金の銘板（23 × 15 cm）
    mb.Lathe({0, 0, 0.36f}, A, {{0, 0.30f}, {0.30f, 0.30f}, {0.30f, 0.33f}, {0.34f, 0.33f}}, 40, grey, SM_METAL);
    mb.Lathe({0, 0, 0.70f}, A, {{0, 0.05f}, {0.28f, 0.05f}, {0.30f, 0.09f}, {0.42f, 0.07f}}, 20, white, SM_PAINT);
    // RTG: 3 本の棒の支柱の先に 2 基ずつ
    for (int e = -1; e <= 1; e += 2) {
        const float g = 90 + 120.0f * e;
        const Vector3 d = dir(g);
        for (int k = 0; k < 3; k++) {
            const Vector3 a = at(g, ap, k == 0 ? 0 : k == 1 ? 0.24f : -0.24f, k ? 0.04f : 0.33f), b = at(g, 2.36f, k == 0 ? 0 : k == 1 ? 0.10f : -0.10f, k ? 0.12f : 0.27f);
            mb.Strut(a, b, 0.016f, grey, SM_METAL);
            const Vector3 a2 = at(g, ap, k == 0 ? 0.24f : k == 1 ? -0.24f : 0, k == 2 ? 0.33f : 0.04f), b2 = at(g, 2.36f, k == 0 ? 0.10f : k == 1 ? -0.10f : 0, k == 2 ? 0.27f : 0.12f);
            for (float f : {0.33f, 0.66f, 1.0f}) mb.Strut(VLerp(a, b, f), VLerp(a2, b2, f), 0.011f, grey, SM_METAL);
        }
        for (int k = 0; k < 2; k++) RtgUnit(mb, Vector3Add(Vector3Scale(d, 2.40f + 0.33f * k), {0, 0, 0.18f}), Vector3Add(Vector3Scale(d, 2.68f + 0.33f * k), {0, 0, 0.18f}), 0.255f, 6);
    }
    // 磁力計のブーム（3 段の折りたたみ）
    for (int k = 0; k < 3; k++) {
        const float y0 = ap + 0.5f + 1.81f * k;
        mb.Tube({0, y0, 0.2f}, {0, y0 + 1.81f, 0.2f}, 0.018f - 0.003f * k, 8, grey, SM_METAL);
        mb.Box({0, y0, 0.2f}, {0.035f, 0.035f, 0.035f}, dark, SM_METAL);
    }
    mb.Lathe({0, 6.52f, 0.2f}, {0, 1, 0}, {{0, 0.05f}, {0.04f, 0.075f}, {0.14f, 0.075f}, {0.18f, 0.05f}}, 18, white, SM_PAINT);
    // 観測装置: 小惑星・流星物質の望遠鏡 4 本、撮像偏光計、荷電粒子の計測器。姿勢制御エンジン 3 組（アンテナの縁）、恒星センサー
    for (int k = 0; k < 4; k++) {
        const Vector3 o = {-0.13f + 0.26f * (k % 2), ap + 0.30f + 0.17f * (k / 2), 0.36f}, d = Vector3Normalize({0.0f, 0.5f, 0.85f});
        mb.Lathe(o, d, {{0, 0.07f}, {0.16f, 0.075f}}, 18, grey, SM_METAL);
        mb.Disc(Vector3Add(o, Vector3Scale(d, 0.163f)), d, 0.062f, 18, blk, SM_GLASS);
    }
    mb.Lathe({0.50f, ap + 0.38f, 0.18f}, Vector3Normalize({0.8f, 0.5f, 0.1f}), {{0, 0.09f}, {0.14f, 0.09f}, {0.16f, 0.06f}, {0.32f, 0.06f}}, 20, dark, SM_METAL);
    for (int k = 0; k < 3; k++) mb.Lathe({-0.28f + 0.2f * k, ap + 0.5f, 0.10f}, {0, 1, 0}, {{0, 0.045f}, {0.08f, 0.045f}, {0.10f, 0.03f}}, 14, k == 1 ? gold : dark, SM_METAL);
    mb.Lathe({-0.52f, ap + 0.40f, 0.24f}, Vector3Normalize({-0.8f, 0.6f, 0}), {{0, 0.05f}, {0.2f, 0.07f}}, 16, white, SM_PAINT);
    for (int i = 0; i < 2; i++) {
        const float g = 180.0f * i;
        ThrusterPod(mb, at(g, 1.42f, 0, rim + 0.04f), 0.04f, {F, A}, grey);
        mb.Strut(at(g, 1.40f, 0, rim + 0.05f), at(g, 0.72f, 0, 0.05f), 0.010f, grey, SM_METAL);
    }
    ThrusterPod(mb, at(270, 1.42f, 0, rim + 0.04f), 0.04f, {{1, 0, 0}, {-1, 0, 0}}, grey);
}

// ガリレオ: -Z がアンテナ、+Y が観測装置と磁力計のブーム（中心から 11 m）、±X が RTG のブーム。機体の全高 6.2 m（NASA の値）。
// 高利得アンテナは 1991 年 4 月に開きかけて止まったので、形を 2 つに分けて重ねる。部品の並びは JPL の図、開いた角度と細かい形は目安
inline void GalileoParts(ShipMeshBuilder& mb, int model) {
    const Color gold = {186, 146, 72, 255}, blk = {34, 34, 38, 255}, grey = {150, 153, 160, 255}, dark = {58, 60, 66, 255}, white = {230, 230, 226, 255},
                louver = {180, 184, 192, 255}, shade = {70, 64, 58, 255}, netc = {168, 142, 92, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1};
    auto dir = [](float deg) { return Vector3{cosf(deg * DEG2RAD), sinf(deg * DEG2RAD), 0}; };
    auto at = [&](float deg, float r, float side, float z) {
        const Vector3 n = dir(deg), t = dir(deg + 90);
        return Vector3{n.x * r + t.x * side, n.y * r + t.y * side, z};
    };
    const float hub = -1.38f;
    if (model == PM_GALILEO_HGA_STOWED || model == PM_GALILEO_HGA_STUCK) {
        // 18 本の骨（長さ 2.4 m 弱）と、間に張った金メッキの金網。引っかかった骨 3 本の側は開きが小さい
        const int K = 8;
        std::vector<std::vector<Vector3>> P(K + 1);
        for (int k = 0; k <= K; k++)
            for (int j = 0; j < 72; j++) {
                const float g = 5.0f * j, s = 2.05f * k / K, near = std::max(0.0f, cosf((g - 200) * DEG2RAD));
                const float open = model == PM_GALILEO_HGA_STOWED ? 0.0f : (42 - 30 * near * near) * DEG2RAD;
                const float bend = open * (1 - 0.35f * k / K);           // 先へ行くほど立ち上がる放物面の骨
                float r = 0.20f + s * sinf(bend), z = hub - s * cosf(bend);
                const float w = (j % 4 == 0 ? 0.0f : j % 4 == 2 ? 1.0f : 0.7f);
                r = std::max(0.13f, r - w * (model == PM_GALILEO_HGA_STOWED ? 0.05f : 0.10f) * k / K);      // 骨の間の金網のたるみ
                P[k].push_back(at(g, r, 0, z));
            }
        mb.Grid(P, true, std::vector<std::vector<Color>>(K + 1, std::vector<Color>(72, netc)), SM_METAL);
        for (int j = 0; j < 18; j++)
            for (int k = 0; k < K; k++) mb.Strut(P[k][4 * j], P[k + 1][4 * j], 0.012f, dark, SM_METAL);
        return;
    }
    // アンテナの中央の塔: 副反射鏡の台、先の日よけの円板、低利得アンテナ
    mb.Lathe({0, 0, hub + 0.12f}, F, {{0, 0.30f}, {0.14f, 0.24f}, {0.2f, 0.10f}, {1.75f, 0.09f}}, 24, grey, SM_METAL);
    mb.Lathe({0, 0, -2.98f}, F, {{0, 0.16f}, {0.04f, 0.24f}, {0.10f, 0.2f}}, 28, white, SM_PAINT);
    mb.Lathe({0, 0, -3.10f}, F, {{0, 0.05f}, {0.14f, 0.05f}, {0.16f, 0.12f}, {0.20f, 0.12f}, {0.22f, 0.05f}, {0.40f, 0.03f}}, 20, white, SM_PAINT);
    // 本体の日よけ（直径 約 3.8 m の円板）と支え
    mb.Lathe({0, 0, -1.02f}, F, {{0, 1.88f}, {0.02f, 1.90f}, {0.10f, 0.9f}, {0.12f, 0.34f}}, 48, shade, SM_PAINT);
    for (int i = 0; i < 16; i++) {
        mb.Strut(at(22.5f * i, 1.88f, 0, -1.045f), at(22.5f * i, 0.36f, 0, -1.145f), 0.012f, gold, SM_METAL);
        mb.Strut(at(22.5f * i, 1.88f, 0, -1.02f), at(22.5f * i + 11.25f, 0.88f, 0, -0.45f), 0.012f, grey, SM_METAL);
    }
    mb.Tube({0, 0, -0.4f}, {0, 0, hub + 0.1f}, 0.32f, 24, gold, SM_METAL);
    // 回転部: 十角形の電子機器室、よろい戸、推進モジュール（タンク 4 個と 10 N のエンジンの腕 2 本）
    mb.Prism({0, 0, -0.45f}, {0, 0, 0.0f}, 0.98f, 10, 0, blk, SM_METAL);
    for (float z : {-0.45f, 0.0f}) mb.Prism({0, 0, z - 0.018f}, {0, 0, z + 0.018f}, 1.0f, 10, 0, grey, SM_METAL);
    for (int i = 0; i < 10; i++) {
        const float g = 36.0f * i + 18, ap = 0.98f * cosf(PI / 10);
        mb.OBox(at(g, ap + 0.012f, 0, -0.225f), Vector3Scale(dir(g), 0.012f), Vector3Scale(dir(g + 90), 0.24f), {0, 0, 0.17f}, i % 2 ? dark : gold, SM_METAL);
        if (i % 2)
            for (int k = 0; k < 9; k++) mb.OBox(at(g, ap + 0.032f, 0, -0.365f + 0.035f * k), Vector3Scale(dir(g), 0.006f), Vector3Scale(dir(g + 90), 0.21f), {0, 0, 0.013f}, louver, SM_METAL);
    }
    mb.Lathe({0, 0, 0.0f}, A, {{0, 0.52f}, {0.75f, 0.52f}, {0.82f, 0.42f}, {0.98f, 0.42f}}, 32, gold, SM_METAL);
    for (int i = 0; i < 4; i++) {
        const Vector3 c = at(90.0f * i + 45, 0.72f, 0, 0.42f);
        std::vector<Vector2> ball;
        for (int k = 0; k <= 14; k++) ball.push_back({c.z - 0.37f * cosf(PI * k / 14), 0.37f * sinf(PI * k / 14) + 0.0005f});
        mb.Revolve(c.x, c.y, ball, 24, i % 2 ? blk : gold, SM_METAL);
        const Vector3 h = at(90.0f * i, 0.72f, 0, 0.35f);
        mb.Lathe({h.x, h.y, 0.15f}, A, {{0, 0.04f}, {0.05f, 0.12f}, {0.38f, 0.12f}, {0.43f, 0.04f}}, 16, grey, SM_METAL);
    }
    for (int i = 0; i < 2; i++) {
        const float g = 155 + 180.0f * i;
        const Vector3 c = at(g, 1.95f, 0, 0.42f);
        for (int e = -1; e <= 1; e++) mb.Strut(at(g, e ? 0.9f : 0.55f, e * 0.25f, e ? 0.02f : 0.75f), c, 0.02f, grey, SM_METAL);
        mb.OBox(c, Vector3Scale(dir(g), 0.13f), Vector3Scale(dir(g + 90), 0.16f), {0, 0, 0.24f}, gold, SM_METAL);
        mb.OBox(at(g, 1.79f, 0, 0.42f), Vector3Scale(dir(g), 0.006f), Vector3Scale(dir(g + 90), 0.3f), {0, 0, 0.36f}, louver, SM_METAL);
        ThrusterPod(mb, at(g, 2.1f, 0, 0.42f), 0.06f, {A, F, dir(g + 90), dir(g - 90), dir(g)}, dark);
    }
    // RTG のブーム 2 本（中心から 5 m）
    for (int i = 0; i < 2; i++) {
        const float g = 180.0f * i;
        const Vector3 a0 = at(g, 0.92f, 0, -0.15f), e0 = at(g, 3.72f, 0, 0.22f), d = Vector3Normalize(Vector3Subtract(e0, a0)), sd = dir(g + 90);
        for (int e = -1; e <= 1; e += 2) {
            const Vector3 p = Vector3Add(a0, Vector3Scale(sd, 0.26f * e)), q = Vector3Add(e0, Vector3Scale(sd, 0.14f * e));
            mb.Strut(p, q, 0.02f, grey, SM_METAL);
            mb.Strut(Vector3Add(a0, {0, 0, 0.42f}), q, 0.016f, grey, SM_METAL);
            const Vector3 p2 = Vector3Add(a0, Vector3Scale(sd, -0.26f * e)), q2 = Vector3Add(e0, Vector3Scale(sd, -0.14f * e));
            for (int k = 0; k < 8; k++) mb.Strut(VLerp(p, q, k / 8.0f), VLerp(p2, q2, (k + 1) / 8.0f), 0.009f, grey, SM_METAL);
        }
        for (int k = 0; k <= 8; k++) mb.Strut(Vector3Add(VLerp(a0, e0, k / 8.0f), Vector3Scale(sd, 0.26f - 0.015f * k)), Vector3Add(VLerp(a0, e0, k / 8.0f), Vector3Scale(sd, -0.26f + 0.015f * k)), 0.011f, grey, SM_METAL);
        const Vector3 r0 = Vector3Add(e0, Vector3Scale(d, 0.08f)), r1 = Vector3Add(r0, Vector3Scale(d, 1.14f)), up = Vector3CrossProduct(d, sd);
        RtgUnit(mb, r0, r1, 0.211f, 8);
        const float sg = up.z < 0 ? 1.0f : -1.0f;
        for (int k = -1; k <= 1; k++) {                                 // 太陽の側の遮光板
            const float q = 40 * DEG2RAD * k;
            const Vector3 n = Vector3Add(Vector3Scale(up, sg * cosf(q)), Vector3Scale(sd, sinf(q))), w = Vector3CrossProduct(d, n);
            mb.OBox(Vector3Add(VLerp(r0, r1, 0.5f), Vector3Scale(n, 0.33f)), Vector3Scale(d, 0.58f), Vector3Scale(w, 0.12f), Vector3Scale(n, 0.005f), shade, SM_PAINT);
        }
        mb.OBox(at(g + 22, 1.0f, 0, 0.12f), Vector3Scale(dir(g + 22), 0.09f), Vector3Scale(dir(g + 112), 0.09f), {0, 0, 0.07f}, dark, SM_METAL);
    }
    // 観測装置のブーム（中心から 3 m）と磁力計のマスト（11 m まで）、プラズマ波のアンテナ（V 字）
    {
        const Vector3 a = {0, 0.94f, -0.2f}, b = {0, 3.0f, -0.42f}, e = {0, 11.0f, -0.42f};
        for (int k = 0; k < 4; k++) {
            const float sx = k % 2 ? 1.0f : -1.0f, z = k / 2 ? 0.16f : -0.12f;
            mb.Strut({0.26f * sx, a.y, a.z + z}, {0.12f * sx, b.y, b.z + z * 0.8f}, 0.02f, grey, SM_METAL);
            for (int q = 0; q < 5; q++) {
                const float f0 = q / 5.0f, f1 = (q + 1) / 5.0f;
                mb.Strut({sx * (0.26f - 0.14f * f0), a.y + 2.06f * f0, a.z - 0.22f * f0 + z}, {-sx * (0.26f - 0.14f * f1), a.y + 2.06f * f1, a.z - 0.22f * f1 + z}, 0.010f, grey, SM_METAL);
                mb.Strut({sx * (0.26f - 0.14f * f0), a.y + 2.06f * f0, a.z - 0.22f * f0 - 0.12f}, {sx * (0.26f - 0.14f * f0), a.y + 2.06f * f0, a.z - 0.22f * f0 + 0.16f}, 0.010f, grey, SM_METAL);
            }
        }
        mb.Box({0.30f, 2.1f, -0.52f}, {0.14f, 0.16f, 0.14f}, gold, SM_METAL);                       // 高エネルギー粒子
        mb.Lathe({0.30f, 2.1f, -0.66f}, F, {{0, 0.10f}, {0.12f, 0.10f}}, 18, dark, SM_METAL);
        mb.Lathe({-0.30f, 2.3f, -0.28f}, {-1, 0, 0}, {{0, 0.16f}, {0.10f, 0.19f}, {0.24f, 0.19f}, {0.28f, 0.12f}}, 24, gold, SM_METAL);   // プラズマ
        mb.Lathe({0.24f, 1.35f, 0.02f}, Vector3Normalize({0.5f, 0.4f, 0.8f}), {{0, 0.10f}, {0.10f, 0.13f}, {0.32f, 0.21f}, {0.34f, 0.21f}}, 24, white, SM_PAINT);   // 塵
        mb.Box({-0.26f, 1.4f, 0.02f}, {0.13f, 0.15f, 0.11f}, dark, SM_METAL);                       // 重イオン
        mb.Lathe({0, 2.95f, -0.42f}, {0, 1, 0}, {{0, 0.15f}, {0.55f, 0.15f}, {0.6f, 0.18f}, {0.66f, 0.18f}}, 24, gold, SM_METAL);
        MastBoom(mb, {0, 3.6f, b.z}, e, 0.11f, 44, 0.008f, louver);
        for (float y : {6.9f, 10.98f}) mb.Box({0, y, b.z}, {0.08f, 0.07f, 0.08f}, white, SM_PAINT);
        for (int k = -1; k <= 1; k += 2) mb.Tube({0, 11.0f, b.z}, {3.1f * k, 11.0f + 0.9f, b.z}, 0.008f, 6, grey, SM_METAL);   // 端から端まで 6.6 m
        for (int k = -1; k <= 1; k += 2) mb.Strut({0.1f * k, 1.0f, 0.1f}, {0.13f * k, 2.7f, -0.3f}, 0.012f, grey, SM_METAL);
    }
    mb.Lathe(at(110, 0.95f, 0, 0.02f), dir(110), {{0, 0.07f}, {0.18f, 0.07f}, {0.30f, 0.10f}}, 16, dark, SM_METAL);          // 恒星センサー
    mb.OBox(at(235, 1.05f, 0, -0.18f), Vector3Scale(dir(235), 0.12f), Vector3Scale(dir(325), 0.1f), {0, 0, 0.17f}, gold, SM_METAL);   // 極紫外の分光計
    // 非回転部: 軸受け、機器室、首振り台、突入機と交信するアンテナ、主エンジン（突入機の後ろに隠れている）
    mb.Lathe({0, 0, 0.98f}, A, {{0, 0.48f}, {0.06f, 0.5f}, {0.12f, 0.5f}, {0.16f, 0.44f}}, 36, grey, SM_METAL);
    mb.Prism({0, 0, 1.14f}, {0, 0, 1.52f}, 0.72f, 8, PI / 8, blk, SM_METAL);
    for (int i = 0; i < 8; i++) mb.OBox(at(45.0f * i, 0.678f, 0, 1.33f), Vector3Scale(dir(45.0f * i), 0.012f), Vector3Scale(dir(45.0f * i + 90), 0.23f), {0, 0, 0.15f}, i % 2 ? gold : dark, SM_METAL);
    mb.Lathe({0, 0, 1.52f}, A, {{0, 0.60f}, {0.05f, 0.64f}, {0.30f, 0.64f}, {0.33f, 0.60f}}, 36, grey, SM_METAL);
    mb.Lathe({0, 0, 1.50f}, A, {{0, 0.07f}, {0.10f, 0.10f}, {0.30f, 0.22f}}, 24, dark, SM_NOZZLE);
    {
        const float g = -28;
        const Vector3 c = at(g, 1.35f, 0, 1.62f), t = dir(g + 90), n = dir(g);
        for (int e = -1; e <= 1; e += 2) mb.Strut(at(g, 0.68f, e * 0.2f, 1.25f), at(g, 1.12f, e * 0.12f, 1.6f), 0.03f, grey, SM_METAL);
        mb.Strut(at(g, 0.68f, 0, 1.5f), at(g, 1.12f, 0, 1.62f), 0.03f, grey, SM_METAL);
        mb.OBox(c, Vector3Scale(n, 0.24f), Vector3Scale(t, 0.38f), {0, 0, 0.12f}, blk, SM_METAL);
        auto scope = [&](float s, float r, float len, float up, Color col) {   // 首振り台の筒（横向き）
            const Vector3 o = Vector3Add(at(g, 1.2f, s, 1.62f + up), {0, 0, 0});
            mb.Lathe(o, n, {{0, r * 0.85f}, {0.05f, r}, {len, r}, {len, r * 1.08f}, {len + 0.03f, r * 1.08f}}, 24, col, SM_METAL);
            mb.Disc(Vector3Add(o, Vector3Scale(n, len + 0.032f)), n, r * 0.9f, 24, {12, 12, 16, 255}, SM_GLASS);
        };
        scope(0.12f, 0.13f, 0.72f, 0.20f, white);                       // カメラ（口径 17.6 cm）
        scope(-0.20f, 0.15f, 0.50f, 0.20f, gold);                       // 近赤外の分光計
        scope(0.36f, 0.08f, 0.44f, 0.16f, dark);                        // 紫外の分光計
        scope(-0.36f, 0.06f, 0.40f, -0.02f, grey);                      // 偏光・放射計
        mb.Lathe(Vector3Add(at(g, 1.16f, -0.2f, 1.86f), {0, 0, 0}), A, {{0, 0.06f}, {0.05f, 0.16f}, {0.07f, 0.16f}}, 22, louver, SM_METAL);
    }
    {
        const float g = 150;
        const Vector3 c = at(g, 1.55f, 0, 1.72f), n = Vector3Normalize(Vector3Add(Vector3Scale(dir(g), 0.35f), A));
        mb.Strut(at(g, 0.68f, 0, 1.3f), c, 0.035f, grey, SM_METAL);
        mb.Strut(at(g, 0.66f, 0.2f, 1.48f), c, 0.02f, grey, SM_METAL);
        mb.Dish(Vector3Add(c, Vector3Scale(n, 0.2f)), n, 0.55f, 0.16f, white, SM_PAINT);          // 突入機との交信（直径 1.1 m）
        mb.Lathe(Vector3Add(c, Vector3Scale(n, 0.04f)), n, {{0, 0.03f}, {0.36f, 0.03f}, {0.38f, 0.07f}, {0.42f, 0.07f}}, 14, grey, SM_METAL);
    }
    if (model == PM_GALILEO_PROBE) {                                    // 大気圏突入機（直径 1.26 m、高さ 0.86 m。前面シールドが +Z）
        GalileoProbeShell(mb, {0, 0, 2.16f}, A);
        for (int i = 0; i < 3; i++) mb.Strut(at(120.0f * i, 0.62f, 0, 1.83f), at(120.0f * i, 0.60f, 0, 2.16f), 0.022f, grey, SM_METAL);
    }
}

// メッセンジャー: 探査機の -Y（日よけ）が -Z、+X が +X、+Z（ロケットとつなぐ輪と観測装置）が -Y、-Z（主エンジン）が +Y。
// 本体 1.42 × 1.27 × 1.85 m、日よけ 2.54 × 1.82 m、太陽電池 1.5 × 1.65 m、磁力計のブーム 3.6 m（APL・NASA の値）。細かい部品は目安
inline void MessengerParts(ShipMeshBuilder& mb, int model) {
    const Color gold = {190, 150, 72, 255}, grey = {150, 153, 160, 255}, dark = {56, 58, 64, 255}, white = {232, 231, 224, 255}, blk = {26, 26, 30, 255},
                orange = {176, 104, 48, 255}, louver = {184, 188, 196, 255};
    const Vector3 U = {0, 1, 0}, D = {0, -1, 0}, B = {0, 0, 1};
    if (model == PM_MESSENGER_WING) {                                   // 太陽電池: 3 分の 2 が鏡、残りが電池の横縞
        for (int e = -1; e <= 1; e += 2) {
            const float x = 2.25f * e;
            mb.Tube({0.74f * e, 0, 0}, {1.5f * e, 0, 0}, 0.03f, 12, grey, SM_METAL);
            mb.Lathe({1.0f * e, 0, 0}, {(float)e, 0, 0}, {{0, 0.06f}, {0.14f, 0.06f}}, 16, gold, SM_METAL);
            mb.Box({x, 0, 0}, {0.75f, 0.825f, 0.012f}, dark, SM_PAINT);
            for (int k = 0; k < 15; k++) mb.Box({x, -0.77f + 0.11f * k, -0.014f}, {0.735f, 0.05f, 0.003f}, k % 3 == 1 ? Color{30, 38, 78, 255} : Color{122, 130, 150, 255}, k % 3 == 1 ? SM_PAINT : SM_METAL);
            for (int k = 1; k < 10; k++) mb.Box({x - 0.75f + 0.15f * k, 0, -0.018f}, {0.003f, 0.82f, 0.001f}, dark, SM_PAINT);
            for (int k = -1; k <= 1; k++) mb.Box({x, 0.5f * k, 0.022f}, {0.7f, 0.02f, 0.012f}, grey, SM_METAL);
        }
        return;
    }
    // 日よけ: セラミックの布を張った円筒の一部と、裏のチタンの枠
    const float zc = 0.27f, R = 1.07f, y0 = -1.30f, y1 = 1.24f, half = 58.3f;
    auto arc = [&](float g, float r, float y) { return Vector3{r * sinf(g * DEG2RAD), y, zc - r * cosf(g * DEG2RAD)}; };
    for (int s = 0; s < 2; s++) {
        std::vector<std::vector<Vector3>> P(3);
        for (int k = 0; k <= 24; k++) {
            const float g = -half + 2 * half * k / 24, cut = 0.16f * powf(fabsf(g) / half, 3);   // 上下の角は少し落とす
            P[0].push_back(arc(g, R - 0.03f * s, y0 + cut));
            P[1].push_back(arc(g, R - 0.03f * s, 0));
            P[2].push_back(arc(g, R - 0.03f * s, y1 - cut));
        }
        mb.Grid(P, false, std::vector<std::vector<Color>>(3, std::vector<Color>(25, s ? Color{206, 200, 184, 255} : white)), SM_PAINT);
    }
    for (int k = 0; k < 24; k++) {
        const float a = -half + 2 * half * k / 24, b = -half + 2 * half * (k + 1) / 24;
        for (float y : {-0.95f, 0.0f, 0.95f}) mb.Strut(arc(a, R - 0.05f, y), arc(b, R - 0.05f, y), 0.012f, grey, SM_METAL);
    }
    for (float g : {-half + 1, -25.0f, 25.0f, half - 1}) {
        mb.Strut(arc(g, R - 0.05f, y0 + 0.18f), arc(g, R - 0.05f, y1 - 0.18f), 0.014f, grey, SM_METAL);
        for (float y : {-0.7f, 0.7f}) mb.Strut(arc(g, R - 0.05f, y), {g > 0 ? 0.62f : -0.62f, y * 0.9f, fabsf(g) > 40 ? -0.1f : -0.5f}, 0.014f, grey, SM_METAL);
    }
    // 本体: 複合材の箱と、上下に見える 3 個の燃料タンク、ヘリウムのタンク
    const float hz = 0.50f, z0 = 0.09f;                                 // 奥行きは日よけの後ろに収まる 1.0 m と、前後の機器で 1.27 m
    mb.Box({0, 0, z0}, {0.71f, 0.80f, hz}, blk, SM_METAL);
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sz = -1; sz <= 1; sz += 2) mb.Strut({0.71f * sx, -0.8f, z0 + hz * sz}, {0.71f * sx, 0.8f, z0 + hz * sz}, 0.018f, gold, SM_METAL);
    for (float y : {-0.8f, 0.8f}) {
        mb.Box({0, y, z0}, {0.73f, 0.02f, hz + 0.02f}, grey, SM_METAL);
        for (int e = -1; e <= 1; e++) {
            const float s = y > 0 ? 1.0f : -1.0f;
            mb.Lathe({0.44f * e, y, z0 + (e ? 0.0f : 0.12f)}, {0, s, 0}, {{0, 0.27f}, {0.08f, 0.255f}, {0.15f, 0.21f}, {0.20f, 0.13f}, {0.225f, 0.03f}}, 28, orange, SM_METAL);
        }
    }
    mb.Lathe({0, 0.84f, -0.18f}, U, {{0, 0.06f}, {0.05f, 0.14f}, {0.18f, 0.17f}, {0.31f, 0.14f}, {0.36f, 0.05f}}, 24, orange, SM_METAL);
    // 主エンジン（ノズルが +Y を向く）と、まわりの小さなエンジン
    for (int i = 0; i < 3; i++) mb.Strut({0.3f * cosf(2.094f * i), 0.82f, 0.22f + 0.3f * sinf(2.094f * i)}, {0.08f * cosf(2.094f * i), 1.08f, 0.22f + 0.08f * sinf(2.094f * i)}, 0.014f, grey, SM_METAL);
    mb.Lathe({0, 0.98f, 0.22f}, U, {{0, 0.07f}, {0.12f, 0.07f}, {0.14f, 0.035f}, {0.2f, 0.07f}, {0.32f, 0.13f}, {0.46f, 0.17f}}, 28, dark, SM_NOZZLE);
    for (int i = 0; i < 4; i++) {
        const float sx = i % 2 ? 1.0f : -1.0f, sz = i / 2 ? 1.0f : -1.0f;
        mb.Lathe({0.6f * sx, 0.82f, z0 + 0.4f * sz}, U, {{0, 0.03f}, {0.05f, 0.025f}, {0.16f, 0.055f}}, 14, dark, SM_NOZZLE);
        ThrusterPod(mb, {0.62f * sx, -0.86f, z0 + 0.42f * sz}, 0.032f, {{sx, 0, 0}, {0, 0, sz}}, grey);
        ThrusterPod(mb, {0.62f * sx, 0.70f, z0 + (hz + 0.04f) * sz}, 0.03f, {{sx, 0, 0}, {0, 0, sz}}, grey);
    }
    // ロケットとつなぐ輪と、その中の観測装置（-Y の側）: カメラ、レーザー高度計、X 線・ガンマ線・大気の分光計
    for (int s = 0; s < 2; s++) {
        std::vector<std::vector<Vector3>> P(2);
        for (int k = 0; k < 40; k++) {
            const float g = 2 * PI * k / 40, r = s ? 0.57f : 0.60f;
            P[0].push_back({r * cosf(g), -0.82f, z0 + r * 0.86f * sinf(g)});
            P[1].push_back({r * cosf(g), -1.08f, z0 + r * 0.86f * sinf(g)});
        }
        mb.Grid(P, true, std::vector<std::vector<Color>>(2, std::vector<Color>(40, orange)), SM_METAL);
    }
    mb.Box({-0.22f, -0.92f, z0 - 0.12f}, {0.11f, 0.09f, 0.08f}, gold, SM_METAL);
    for (int e = -1; e <= 1; e += 2) mb.Lathe({-0.22f + 0.05f * e, -1.0f, z0 - 0.12f}, D, {{0, 0.035f}, {0.09f, 0.035f}}, 14, blk, SM_METAL);
    for (int k = 0; k < 4; k++) mb.Lathe({0.12f + 0.15f * (k % 2), -0.86f, z0 - 0.24f + 0.15f * (k / 2)}, D, {{0, 0.05f}, {0.05f, 0.05f}, {0.16f, 0.068f}}, 18, louver, SM_METAL);
    mb.Box({0.18f, -0.90f, z0 + 0.2f}, {0.13f, 0.07f, 0.09f}, orange, SM_METAL);
    for (int k = 0; k < 3; k++) mb.Box({0.09f + 0.09f * k, -0.98f, z0 + 0.2f}, {0.035f, 0.03f, 0.05f}, gold, SM_METAL);
    mb.Box({-0.2f, -0.92f, z0 + 0.18f}, {0.08f, 0.1f, 0.07f}, dark, SM_METAL);
    mb.Lathe({-0.68f, -0.9f, z0 + 0.1f}, D, {{0, 0.09f}, {0.05f, 0.11f}, {0.16f, 0.11f}, {0.2f, 0.07f}, {0.27f, 0.07f}}, 22, {206, 160, 48, 255}, SM_METAL);
    // 平らなアンテナ（日よけの端で太陽の側を向くものと、反対の端で後ろを向くもの）、低利得アンテナ、恒星カメラ 2 台、側面の機器
    mb.OBox(arc(-half - 5, R + 0.01f, 0.25f), Vector3{0.07f, 0, 0}, {0, 0.42f, 0}, {0, 0, 0.02f}, white, SM_PAINT);
    mb.Strut(arc(-half, R - 0.05f, 0.25f), arc(-half - 5, R, 0.25f), 0.02f, grey, SM_METAL);
    mb.Box({0.80f, 0.12f, z0 + hz + 0.02f}, {0.07f, 0.42f, 0.02f}, white, SM_PAINT);
    for (int k = 0; k < 8; k++) {
        mb.Box({0.80f, -0.24f + 0.102f * k, z0 + hz + 0.043f}, {0.055f, 0.005f, 0.003f}, grey, SM_METAL);
        mb.OBox(Vector3Add(arc(-half - 5, R + 0.01f, -0.11f + 0.102f * k), {0, 0, -0.022f}), {0.055f, 0, 0}, {0, 0.005f, 0}, {0, 0, 0.002f}, grey, SM_METAL);
    }
    for (float x : {-0.15f, 0.62f}) mb.Lathe({x, 1.14f, x < 0 ? -0.66f : 0.45f}, U, {{0, 0.02f}, {0.14f, 0.02f}, {0.15f, 0.045f}, {0.22f, 0.035f}}, 14, white, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) mb.Lathe({0.70f, 0.52f + 0.13f * e, z0 + 0.25f}, Vector3Normalize({0.8f, 0.15f * e, 0.55f}), {{0, 0.05f}, {0.16f, 0.05f}, {0.28f, 0.08f}}, 16, dark, SM_METAL);
    for (int k = 0; k < 5; k++) mb.Box({-0.42f + 0.28f * (k % 3), -0.42f + 0.5f * (k / 3), z0 + hz + 0.05f}, {0.11f, 0.15f, 0.045f}, k % 2 ? gold : grey, SM_METAL);
    for (int k = 0; k < 4; k++) mb.Box({-0.735f, -0.5f + 0.36f * k, z0}, {0.025f, 0.14f, 0.3f}, k % 2 ? louver : gold, SM_METAL);
    mb.Box({0.735f, -0.4f, z0 - 0.05f}, {0.025f, 0.22f, 0.28f}, louver, SM_METAL);
    // 磁力計のブーム（日よけの反対の側へ 2 節で伸びる）と、磁力計の小さな日よけ
    const Vector3 b0 = {0.1f, 0.05f, z0 + hz}, bd = Vector3Normalize({0.06f, -0.12f, 1});
    mb.Box(b0, {0.05f, 0.05f, 0.05f}, grey, SM_METAL);
    mb.Tube(b0, Vector3Add(b0, Vector3Scale(bd, 1.8f)), 0.022f, 10, dark, SM_METAL);
    mb.Tube(Vector3Add(b0, Vector3Scale(bd, 1.8f)), Vector3Add(b0, Vector3Scale(bd, 3.6f)), 0.018f, 10, dark, SM_METAL);
    mb.Box(Vector3Add(b0, Vector3Scale(bd, 1.8f)), {0.035f, 0.035f, 0.045f}, grey, SM_METAL);
    mb.Box(Vector3Add(b0, Vector3Scale(bd, 3.64f)), {0.04f, 0.04f, 0.06f}, gold, SM_METAL);
    mb.Lathe(Vector3Add(b0, Vector3Scale(bd, 3.45f)), B, {{0, 0.15f}, {0.012f, 0.15f}}, 24, white, SM_PAINT);
}

// ドーン: 探査機の +X（アンテナの面）が -Z、+Y（太陽電池の軸）が +X、+Z（観測装置の面）が -Y。本体 1.64 × 1.27 × 1.77 m、アンテナの直径
// 1.52 m、太陽電池 8.3 × 2.3 m が 2 枚で端から端まで 19.7 m、イオンエンジンの直径 30 cm（NASA・JPL の値）。細かい部品の形と位置は目安
inline void DawnParts(ShipMeshBuilder& mb, int model) {
    const Color gold = {188, 148, 70, 255}, grey = {150, 153, 160, 255}, dark = {56, 58, 64, 255}, white = {230, 230, 226, 255}, blk = {26, 26, 30, 255},
                louver = {184, 188, 196, 255}, seam = {140, 106, 48, 255};
    const Vector3 F = {0, 0, -1}, U = {0, 1, 0}, D = {0, -1, 0};
    if (model == PM_DAWN_WING) {                                        // 5 枚の板と、三角の付け根
        for (int e = -1; e <= 1; e += 2) {
            const float x0 = 19.7f / 2 - 8.3f, w = 8.3f / 5;
            mb.Lathe({0.80f * e, 0, 0}, {(float)e, 0, 0}, {{0, 0.09f}, {0.14f, 0.09f}, {0.16f, 0.06f}, {0.24f, 0.06f}}, 20, grey, SM_METAL);
            for (int k = -1; k <= 1; k += 2) mb.Strut({1.0f * e, 0, 0}, {x0 * e, 0, 0.85f * k}, 0.03f, grey, SM_METAL);
            mb.Strut({x0 * e, 0, -0.9f}, {x0 * e, 0, 0.9f}, 0.025f, grey, SM_METAL);
            for (int k = 0; k < 5; k++) {
                SolarPanel(mb, {(x0 + w * (k + 0.5f)) * e, 0, 0}, {0, 0, 1.15f}, {w / 2 - 0.02f, 0, 0}, 14, 9, {30, 38, 80, 255}, {62, 62, 68, 255});
                if (k) for (float z : {-0.75f, 0.75f}) mb.Box({(x0 + w * k) * e, 0.005f, z}, {0.045f, 0.022f, 0.05f}, grey, SM_METAL);
            }
        }
        return;
    }
    const float hx = 0.82f, hy = 0.885f, hz = 0.635f;
    mb.Box({0, 0, 0}, {hx, hy, hz}, gold, SM_METAL);
    for (int a = -1; a <= 1; a += 2)
        for (int b = -1; b <= 1; b += 2) {
            mb.Strut({hx * a, -hy, hz * b}, {hx * a, hy, hz * b}, 0.012f, seam, SM_METAL);
            mb.Strut({-hx, hy * a, hz * b}, {hx, hy * a, hz * b}, 0.012f, seam, SM_METAL);
            mb.Strut({hx * a, hy * b, -hz}, {hx * a, hy * b, hz}, 0.012f, seam, SM_METAL);
        }
    for (int e = -1; e <= 1; e += 2) {                                  // 太陽電池の付く面の放熱板
        for (int k = -1; k <= 1; k += 2) mb.Box({(hx + 0.012f) * e, 0.48f * k, 0}, {0.012f, 0.30f, 0.52f}, white, SM_PAINT);
        for (int k = 0; k < 10; k++) mb.Box({(hx + 0.028f) * e, 0.25f + 0.05f * k, 0}, {0.005f, 0.019f, 0.48f}, louver, SM_METAL);
        ThrusterPod(mb, {0.72f * e, hy + 0.04f, 0.5f}, 0.035f, {U, {(float)e, 0, 0}, {0, 0, 1}}, grey);
        ThrusterPod(mb, {0.72f * e, hy + 0.04f, -0.5f}, 0.035f, {U, {(float)e, 0, 0}, F}, grey);
        ThrusterPod(mb, {0.72f * e, -hy - 0.04f, 0.5f}, 0.035f, {D, {(float)e, 0, 0}}, grey);
    }
    // 高利得アンテナ
    mb.Lathe({0, -0.08f, -hz}, F, {{0, 0.34f}, {0.10f, 0.30f}}, 28, grey, SM_METAL);
    mb.Dish({0, -0.08f, -hz - 0.36f}, F, 0.76f, 0.26f, white, SM_PAINT);
    mb.Lathe({0, -0.08f, -hz - 0.33f}, F, {{0, 0.768f}, {0.035f, 0.772f}}, 48, white, SM_PAINT);
    mb.Dish({0, -0.08f, -hz - 0.37f}, F, 0.76f, 0.26f, white, SM_PAINT);
    mb.Lathe({0, -0.08f, -hz - 0.10f}, F, {{0, 0.07f}, {0.22f, 0.05f}}, 18, grey, SM_METAL);
    mb.Lathe({0, -0.08f, -hz - 0.62f}, F, {{0, 0.10f}, {0.03f, 0.12f}, {0.05f, 0.08f}}, 24, white, SM_PAINT);
    for (int i = 0; i < 3; i++) mb.Strut({0.52f * cosf(2.094f * i + 0.5f), -0.08f + 0.52f * sinf(2.094f * i + 0.5f), -hz - 0.24f}, {0.09f * cosf(2.094f * i + 0.5f), -0.08f + 0.09f * sinf(2.094f * i + 0.5f), -hz - 0.63f}, 0.010f, white, SM_PAINT);
    // イオンエンジン 3 基: 底の中央、アンテナの側、その反対側（首振りの枠付き。穴の開いた格子が黒く見える）
    auto ion = [&](Vector3 o, Vector3 d) {
        d = Vector3Normalize(d);
        const Vector3 u = Vector3Normalize(Vector3CrossProduct(d, {1, 0, 0})), v = Vector3CrossProduct(d, u);
        mb.Lathe(o, d, {{0, 0.10f}, {0.05f, 0.17f}, {0.20f, 0.205f}, {0.31f, 0.205f}, {0.33f, 0.19f}}, 32, louver, SM_METAL);
        mb.Disc(Vector3Add(o, Vector3Scale(d, 0.333f)), d, 0.15f, 32, {40, 42, 52, 255}, SM_METAL);
        for (float r : {0.05f, 0.10f}) mb.Lathe(Vector3Add(o, Vector3Scale(d, 0.333f)), d, {{0, r}, {0.003f, r - 0.012f}}, 28, dark, SM_METAL);
        mb.Lathe(Vector3Add(o, Vector3Add(Vector3Scale(d, 0.28f), Vector3Scale(u, 0.23f))), Vector3Subtract(d, Vector3Scale(u, 0.4f)), {{0, 0.02f}, {0.09f, 0.02f}}, 10, grey, SM_METAL);
        for (int i = 0; i < 6; i++) {
            const float g = PI / 3 * i;
            const Vector3 w = Vector3Add(Vector3Scale(u, cosf(g)), Vector3Scale(v, sinf(g)));
            mb.Strut(Vector3Add(o, Vector3Add(Vector3Scale(w, 0.215f), Vector3Scale(d, 0.17f))), Vector3Add(o, Vector3Add(Vector3Scale(w, 0.27f), Vector3Scale(d, -0.06f))), 0.012f, grey, SM_METAL);
        }
    };
    ion({0, hy + 0.06f, 0}, U);
    ion({0, hy - 0.12f, -hz - 0.10f}, {0, 0.80f, -0.60f});
    ion({0, hy - 0.12f, hz + 0.10f}, {0, 0.80f, 0.60f});
    mb.Lathe({0, hy, 0}, U, {{0, 0.47f}, {0.05f, 0.47f}, {0.05f, 0.44f}, {0.06f, 0.44f}}, 40, grey, SM_METAL);
    // 観測装置の面（-Y）: カメラ 2 台、可視赤外の分光計、ガンマ線・中性子の検出器、恒星カメラ 2 台、低利得アンテナ
    for (int e = -1; e <= 1; e += 2) {
        const Vector3 o = {0.20f * e - 0.25f, -hy, -0.32f};
        mb.Box({o.x, o.y - 0.09f, o.z}, {0.10f, 0.09f, 0.10f}, blk, SM_METAL);
        mb.Lathe({o.x, o.y - 0.18f, o.z}, D, {{0, 0.06f}, {0.06f, 0.06f}, {0.22f, 0.095f}}, 22, white, SM_PAINT);
        mb.Disc({o.x, o.y - 0.403f, o.z}, D, 0.082f, 22, blk, SM_GLASS);
        mb.Lathe({0.52f + 0.02f * e, -hy + 0.02f, 0.18f + 0.22f * e}, Vector3Normalize({0.6f, -0.75f, 0.25f * e}), {{0, 0.07f}, {0.14f, 0.07f}, {0.30f, 0.11f}}, 18, dark, SM_METAL);
    }
    mb.Box({-0.22f, -hy - 0.17f, 0.30f}, {0.24f, 0.17f, 0.21f}, gold, SM_METAL);
    mb.Lathe({-0.30f, -hy - 0.34f, 0.26f}, D, {{0, 0.09f}, {0.12f, 0.09f}}, 22, dark, SM_METAL);
    mb.Box({-0.22f, -hy - 0.18f, 0.52f}, {0.21f, 0.15f, 0.01f}, white, SM_PAINT);
    mb.Box({0.50f, -hy - 0.10f, -0.38f}, {0.10f, 0.10f, 0.13f}, white, SM_PAINT);
    for (const Vector3& q : {Vector3{0.68f, -hy, -0.56f}, Vector3{-0.68f, hy, -0.2f}}) mb.Lathe(q, {0, q.y > 0 ? 1.0f : -1.0f, 0}, {{0, 0.03f}, {0.10f, 0.03f}, {0.12f, 0.06f}, {0.16f, 0.05f}}, 16, white, SM_PAINT);
    mb.Lathe({0.70f, 0.74f, -hz}, F, {{0, 0.03f}, {0.08f, 0.03f}, {0.10f, 0.06f}, {0.14f, 0.05f}}, 16, white, SM_PAINT);
    for (int k = 0; k < 4; k++) mb.Box({-0.45f + 0.3f * k, -0.2f, hz + 0.03f}, {0.12f, 0.28f, 0.03f}, k % 2 ? louver : gold, SM_METAL);
}
// オシリス・レックス: 探査機の +X（アンテナの面）が -Z、+Y（太陽電池の軸）が +X、+Z（観測装置とカプセルの面）が -Y。全体は 2.43 × 2.43 ×
// 3.15 m、太陽電池の端から端まで 6.17 m・面積 8.5 m2（NASA の値）、配置は NAIF の座標の定義と組み立ての写真から。細かい部品は目安
inline void OsirisRexParts(ShipMeshBuilder& mb, int model) {
    const Color foil = {176, 174, 172, 255}, blk = {30, 30, 34, 255}, grey = {150, 153, 160, 255}, dark = {58, 60, 66, 255}, gold = {196, 152, 62, 255},
                white = {232, 231, 226, 255}, seam = {128, 126, 126, 255};
    const Vector3 F = {0, 0, -1}, U = {0, 1, 0}, D = {0, -1, 0};
    const float top = -0.95f, bot = 0.95f;                              // -Y が観測装置の面
    if (model == PM_OSIRIS_REX_WING) {
        for (int e = -1; e <= 1; e += 2) {
            mb.Lathe({1.06f * e, 0, 0}, {(float)e, 0, 0}, {{0, 0.08f}, {0.12f, 0.08f}, {0.14f, 0.05f}, {0.30f, 0.05f}}, 18, grey, SM_METAL);
            for (int k = -1; k <= 1; k += 2) mb.Strut({1.26f * e, -0.02f, 0}, {1.42f * e, -0.02f, 0.5f * k}, 0.025f, grey, SM_METAL);
            SolarPanel(mb, {2.225f * e, 0, 0}, {0, 0, 1.23f}, {0.86f, 0, 0}, 24, 14, {26, 32, 62, 255}, {34, 34, 38, 255});
            for (float z : {-0.6f, 0.6f}) mb.Box({2.225f * e, -0.025f, z}, {0.84f, 0.012f, 0.03f}, dark, SM_METAL);
            for (float z : {-0.4f, 0.4f}) mb.Box({2.225f * e, 0.016f, z}, {0.84f, 0.003f, 0.012f}, gold, SM_METAL);
        }
        return;
    }
    if (model == PM_OSIRIS_REX_CAPSULE) {                               // 直径 81 cm、高さ 50 cm。前面シールド（円錐）が外を向く
        mb.Lathe({0, top - 0.06f, -0.10f}, D, {{0, 0.20f}, {0.04f, 0.27f}, {0.24f, 0.405f}, {0.28f, 0.405f}}, 40, {190, 164, 120, 255}, SM_PAINT);
        mb.Lathe({0, top - 0.34f, -0.10f}, D, {{0, 0.405f}, {0.03f, 0.40f}, {0.17f, 0.20f}, {0.215f, 0.09f}, {0.225f, 0.005f}}, 40, white, SM_PAINT);
        return;
    }
    // 本体: 中央の筒を囲む箱（断熱材の折り目つき）
    std::vector<Vector2> sec = {{-0.95f, -0.42f}, {-0.72f, -0.62f}, {0.72f, -0.62f}, {0.95f, -0.42f}, {0.95f, 0.62f}, {0.72f, 0.86f}, {-0.72f, 0.86f}, {-0.95f, 0.62f}};
    for (size_t i = 0; i < sec.size(); i++) {
        const Vector2 a = sec[i], b = sec[(i + 1) % sec.size()];
        const Vector3 c = {(a.x + b.x) / 2, 0, (a.y + b.y) / 2}, h = {(b.x - a.x) / 2, 0, (b.y - a.y) / 2}, n = Vector3Normalize(Vector3CrossProduct(h, U));
        mb.OBox(c, h, {0, bot, 0}, Vector3Scale(n, 0.02f), i == 1 || i == 5 ? foil : i % 2 ? foil : Color{160, 158, 158, 255}, SM_METAL);
        const int folds = std::max(1, (int)(Vector3Length(h) * 2 / 0.3f));
        for (int k = 0; k <= folds; k++) mb.Strut(Vector3Add(Vector3Add(c, Vector3Scale(h, -1 + 2.0f * k / folds)), {0, top, 0}), Vector3Add(Vector3Add(c, Vector3Scale(h, -1 + 2.0f * k / folds)), {0, bot, 0}), 0.018f, seam, SM_METAL);
    }
    for (float y : {top, bot}) mb.OBox({0, y, 0.12f}, {0.93f, 0, 0}, {0, 0.03f, 0}, {0, 0, 0.72f}, y < 0 ? Color{206, 204, 198, 255} : dark, SM_METAL);
    // 高利得アンテナ（直径 2 m。前に円錐の膜がかかる）
    mb.Lathe({0, 0, -0.62f}, F, {{0, 0.45f}, {0.08f, 0.55f}, {0.26f, 0.95f}, {0.30f, 1.0f}, {0.33f, 1.0f}}, 56, dark, SM_METAL);
    mb.Lathe({0, 0, -0.95f}, F, {{0, 1.0f}, {0.02f, 0.99f}, {0.50f, 0.10f}, {0.53f, 0.05f}, {0.54f, 0.004f}}, 56, {196, 194, 192, 255}, SM_PAINT);
    for (int i = 0; i < 12; i++) {
        const float g = PI / 6 * i;
        mb.Strut({0.985f * cosf(g), 0.985f * sinf(g), -0.972f}, {0.1f * cosf(g), 0.1f * sinf(g), -1.452f}, 0.006f, {168, 166, 166, 255}, SM_PAINT);
    }
    // 試料を採る腕（たたんだ形。採取の間だけ伸ばす）: 肩は観測装置の面の後ろの端、肘は下、先の採取器は面の上へ戻る
    const Vector3 sh = {0, top - 0.10f, 0.99f}, el = {0, top + 1.42f, 0.99f}, wr = {0.16f, top - 0.16f, 0.99f};
    mb.Box({0, top + 0.02f, 0.90f}, {0.14f, 0.10f, 0.08f}, grey, SM_METAL);
    mb.Tube(sh, el, 0.042f, 14, white, SM_PAINT);
    mb.Tube({0.16f, el.y, el.z}, wr, 0.038f, 14, white, SM_PAINT);
    for (const Vector3& j : {sh, el}) mb.Lathe({-0.07f, j.y, j.z}, {1, 0, 0}, {{0, 0.075f}, {0.29f, 0.075f}}, 20, dark, SM_METAL);
    mb.Lathe({0.08f, wr.y, wr.z}, {1, 0, 0}, {{0, 0.06f}, {0.14f, 0.06f}}, 18, dark, SM_METAL);
    mb.Lathe({0.16f, wr.y, wr.z - 0.03f}, F, {{0, 0.04f}, {0.07f, 0.05f}, {0.09f, 0.10f}, {0.12f, 0.16f}, {0.22f, 0.16f}, {0.23f, 0.12f}}, 28, {214, 212, 208, 255}, SM_METAL);
    mb.Box({0, top + 0.75f, 0.90f}, {0.24f, 0.05f, 0.05f}, grey, SM_METAL);
    // 観測装置の面（-Y）: カメラ 3 台（一番大きい PolyCam の口径 20 cm）、レーザー高度計、赤外・可視の分光計、X 線の分光計、恒星カメラ
    auto cam = [&](float x, float z, float r, float len, Color c) {
        mb.Lathe({x, top - 0.02f, z}, D, {{0, r}, {len, r}, {len, r * 1.1f}, {len + 0.03f, r * 1.1f}}, 24, c, SM_METAL);
        mb.Disc({x, top - 0.053f - len, z}, D, r * 0.92f, 24, {12, 12, 16, 255}, SM_GLASS);
    };
    cam(-0.62f, 0.52f, 0.14f, 0.44f, gold);
    cam(-0.60f, 0.16f, 0.07f, 0.26f, gold);
    cam(-0.76f, 0.02f, 0.045f, 0.20f, gold);
    cam(0.60f, 0.56f, 0.11f, 0.24f, foil);
    mb.Box({0.62f, top - 0.14f, 0.18f}, {0.18f, 0.12f, 0.15f}, white, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) mb.Lathe({0.62f + 0.08f * e, top - 0.26f, 0.18f}, D, {{0, 0.05f}, {0.05f, 0.05f}}, 16, blk, SM_METAL);
    mb.Box({0.64f, top - 0.13f, -0.26f}, {0.13f, 0.11f, 0.17f}, foil, SM_METAL);
    mb.Lathe({0.64f, top - 0.24f, -0.26f}, D, {{0, 0.07f}, {0.10f, 0.09f}}, 20, dark, SM_METAL);
    mb.Box({-0.66f, top - 0.16f, -0.30f}, {0.10f, 0.14f, 0.10f}, foil, SM_METAL);
    mb.Box({-0.66f, top - 0.32f, -0.30f}, {0.11f, 0.02f, 0.11f}, gold, SM_METAL);
    for (int e = -1; e <= 1; e += 2) mb.Lathe({0.80f * e, top + 0.12f, 0.80f}, Vector3Normalize({0.75f * e, -0.35f, 0.75f}), {{0, 0.07f}, {0.12f, 0.07f}, {0.28f, 0.11f}}, 20, foil, SM_METAL);
    mb.Lathe({0, top - 0.03f, -0.10f}, D, {{0, 0.34f}, {0.05f, 0.34f}, {0.05f, 0.30f}}, 36, grey, SM_METAL);     // カプセルの台
    for (int i = 0; i < 3; i++) mb.Strut({0.33f * cosf(2.094f * i), top, -0.10f + 0.33f * sinf(2.094f * i)}, {0.26f * cosf(2.094f * i), top - 0.09f, -0.10f + 0.26f * sinf(2.094f * i)}, 0.02f, grey, SM_METAL);
    // 中・低利得アンテナ、側面の放熱板
    mb.Lathe({0.55f, 0.55f, 0.88f}, {0, 0, 1}, {{0, 0.04f}, {0.06f, 0.05f}, {0.18f, 0.12f}}, 20, white, SM_PAINT);
    for (float z : {-0.66f, 0.92f}) mb.Lathe({-0.62f, 0.72f, z}, {0, 0, z < 0 ? -1.0f : 1.0f}, {{0, 0.03f}, {0.10f, 0.03f}, {0.12f, 0.055f}, {0.15f, 0.05f}}, 16, white, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) {
        mb.Box({0.98f * e, -0.35f, 0.10f}, {0.015f, 0.42f, 0.36f}, e > 0 ? blk : white, SM_PAINT);
        mb.Box({0.99f * e, 0.55f, 0.10f}, {0.05f, 0.14f, 0.14f}, grey, SM_METAL);
        for (float z : {-0.5f, 0.74f}) ThrusterPod(mb, {0.90f * e, bot + 0.04f, z}, 0.04f, {U, {(float)e, 0, 0}, {0, 0, z < 0 ? -1.0f : 1.0f}}, grey);
        ThrusterPod(mb, {0.90f * e, top - 0.02f, 0.70f}, 0.035f, {{(float)e, 0, 0}, {0, 0, 1}}, grey);
    }
    // 底: ロケットとつなぐ輪、主エンジン 4 基、軌道修正のエンジン 6 基
    mb.Lathe({0, bot, 0.12f}, U, {{0, 0.62f}, {0.10f, 0.60f}, {0.26f, 0.60f}, {0.26f, 0.57f}, {0.10f, 0.57f}}, 44, {168, 170, 176, 255}, SM_METAL);
    for (int i = 0; i < 4; i++) mb.Lathe({0.24f * cosf(PI / 2 * i + 0.785f), bot + 0.05f, 0.12f + 0.24f * sinf(PI / 2 * i + 0.785f)}, U, {{0, 0.05f}, {0.06f, 0.03f}, {0.16f, 0.07f}, {0.32f, 0.115f}}, 22, dark, SM_NOZZLE);
    for (int i = 0; i < 6; i++) mb.Lathe({0.46f * cosf(PI / 3 * i), bot + 0.04f, 0.12f + 0.46f * sinf(PI / 3 * i)}, U, {{0, 0.025f}, {0.06f, 0.018f}, {0.17f, 0.045f}}, 14, dark, SM_NOZZLE);
}

// DART: 探査機の -Z（カメラの面。小惑星の側）が -Z、+Y（太陽電池の軸）が +X、-X が +Y。本体 1.2 × 1.3 × 1.3 m、太陽電池は 1 枚 8.5 m で
// 合わせて 22 m2（APL の値）。左右の翼は対角の角に付く（NAIF の座標の定義）。細かい部品の形と位置は目安
constexpr float DART_WING_Y = 0.70f;                                    // 翼の軸の、本体の中心からのずれ（右の翼が +Y、左の翼が -Y）
inline void DartParts(ShipMeshBuilder& mb, int model) {
    const Color gold = {198, 146, 52, 255}, seam = {146, 104, 36, 255}, grey = {150, 153, 160, 255}, dark = {54, 56, 62, 255}, white = {234, 234, 230, 255},
                blk = {24, 24, 28, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1};
    if (model == PM_DART_WING) {                                        // 巻き取り式の翼 1 枚（根元から +X へ伸びる）
        const float x0 = 0.45f, L = 8.5f, w = 0.74f;
        mb.Tube({-0.12f, 0, 0}, {x0 - 0.1f, 0, 0}, 0.05f, 14, grey, SM_METAL);
        mb.Box({x0 - 0.05f, 0, 0}, {0.05f, 0.05f, w + 0.10f}, dark, SM_METAL);
        for (int e = -1; e <= 1; e += 2) mb.Tube({x0, -0.02f, (w + 0.05f) * e}, {x0 + L, -0.02f, (w + 0.05f) * e}, 0.035f, 12, {186, 190, 196, 255}, SM_METAL);
        mb.Tube({x0 + L, -0.02f, -w - 0.14f}, {x0 + L, -0.02f, w + 0.14f}, 0.085f, 18, {206, 208, 206, 255}, SM_METAL);
        for (int k = 0; k < 9; k++) {
            const float c = x0 + 0.24f + (L - 0.45f) / 9 * (k + 0.5f), h = (L - 0.45f) / 18 - 0.035f;
            SolarPanel(mb, {c, 0, 0}, {0, 0, w - 0.03f}, {h, 0, 0}, 8, 6, {24, 40, 62, 255}, {112, 92, 50, 255});
            mb.Box({c + h + 0.035f, 0.004f, 0}, {0.03f, 0.009f, w - 0.03f}, gold, SM_METAL);
        }
        for (int k = 0; k < 3; k++) mb.Box({x0 + L - 1.35f, 0.018f, -0.2f + 0.14f * k}, {0.34f, 0.004f, 0.03f}, white, SM_METAL);   // 集光式の試験の区画
        return;
    }
    const float hx = 0.65f, hy = 0.60f, hz = 0.65f;
    mb.Box({0, 0, 0}, {hx, hy, hz}, gold, SM_METAL);
    for (int a = -1; a <= 1; a += 2)
        for (int b = -1; b <= 1; b += 2) {
            mb.Strut({hx * a, -hy, hz * b}, {hx * a, hy, hz * b}, 0.012f, seam, SM_METAL);
            mb.Strut({-hx, hy * a, hz * b}, {hx, hy * a, hz * b}, 0.012f, seam, SM_METAL);
            mb.Strut({hx * a, hy * b, -hz}, {hx * a, hy * b, hz}, 0.012f, seam, SM_METAL);
        }
    for (int e = -1; e <= 1; e += 2) {                                  // ±Y の面の白い放熱板
        for (int k = -1; k <= 1; k += 2) mb.Box({0.05f * e + 0.28f * k, (hy + 0.015f) * e, 0}, {0.27f, 0.012f, 0.56f}, white, SM_PAINT);
        // 太陽電池の軸の台
        mb.OBox({(hx + 0.06f) * e, DART_WING_Y * e, 0}, {0.10f, 0, 0}, {0, 0.09f, 0}, {0, 0, 0.12f}, grey, SM_METAL);
        mb.Strut({hx * e, hy * e, 0.3f}, {(hx + 0.06f) * e, DART_WING_Y * e, 0.08f}, 0.02f, grey, SM_METAL);
        mb.Strut({hx * e, hy * e, -0.3f}, {(hx + 0.06f) * e, DART_WING_Y * e, -0.08f}, 0.02f, grey, SM_METAL);
        for (int k = -1; k <= 1; k += 2) {
            ThrusterPod(mb, {(hx - 0.05f) * e, 0.48f * k, hz + 0.05f}, 0.04f, {A, {(float)e, 0, 0}, {0, (float)k, 0}}, grey);
            ThrusterPod(mb, {(hx + 0.04f) * e, -0.48f * e, 0.55f * k}, 0.035f, {{(float)e, 0, 0}, {0, 0, (float)k}}, grey);
        }
    }
    // カメラ DRACO（口径 20.8 cm）、電池の箱、恒星カメラ
    mb.Lathe({0, 0.06f, -hz}, F, {{0, 0.20f}, {0.06f, 0.20f}, {0.08f, 0.15f}, {0.46f, 0.15f}, {0.46f, 0.165f}, {0.49f, 0.165f}, {0.49f, 0.135f}, {0.20f, 0.13f}}, 32, blk, SM_METAL);
    mb.Disc({0, 0.06f, -hz - 0.21f}, F, 0.128f, 28, {18, 20, 28, 255}, SM_GLASS);
    mb.Lathe({0, 0.06f, -hz - 0.21f}, F, {{0, 0.045f}, {0.20f, 0.045f}, {0.205f, 0.002f}}, 16, dark, SM_METAL);
    for (int i = 0; i < 3; i++) mb.Strut({0.045f * cosf(2.094f * i), 0.06f + 0.045f * sinf(2.094f * i), -hz - 0.38f}, {0.135f * cosf(2.094f * i), 0.06f + 0.135f * sinf(2.094f * i), -hz - 0.38f}, 0.006f, dark, SM_METAL);
    mb.Box({0.30f, 0.30f, -hz - 0.07f}, {0.14f, 0.13f, 0.07f}, dark, SM_METAL);
    mb.Box({-0.32f, -0.28f, -hz - 0.05f}, {0.15f, 0.16f, 0.05f}, gold, SM_METAL);
    mb.Lathe({-hx + 0.02f, 0.10f, -0.30f}, Vector3Normalize({-0.9f, 0, -0.4f}), {{0, 0.06f}, {0.12f, 0.06f}, {0.26f, 0.10f}}, 20, dark, SM_METAL);
    // 高利得アンテナ: 平らな円板。+X の面から腕で張り出し、-X 側と前の間を向く（向きは NAIF の座標の定義の 52°）
    const Vector3 n = Vector3Normalize({sinf(52.47f * DEG2RAD), -cosf(52.47f * DEG2RAD), 0}), hc = {hx + 0.34f, -hy - 0.10f, 0.12f};
    mb.Strut({hx, -hy + 0.1f, 0.12f}, Vector3Subtract(hc, Vector3Scale(n, 0.05f)), 0.035f, grey, SM_METAL);
    mb.Strut({hx, -hy + 0.1f, -0.2f}, Vector3Subtract(hc, Vector3Scale(n, 0.05f)), 0.018f, grey, SM_METAL);
    mb.Lathe(Vector3Subtract(hc, Vector3Scale(n, 0.05f)), n, {{0, 0.08f}, {0.03f, 0.40f}, {0.06f, 0.42f}, {0.075f, 0.42f}}, 44, dark, SM_METAL);
    mb.Disc(Vector3Add(hc, Vector3Scale(n, 0.026f)), n, 0.42f, 44, {200, 186, 150, 255}, SM_PAINT);
    for (float r : {0.10f, 0.20f, 0.30f, 0.39f}) mb.Lathe(Vector3Add(hc, Vector3Scale(n, 0.026f)), n, {{0, r}, {0.004f, r}, {0.004f, r - 0.012f}}, 44, {150, 132, 90, 255}, SM_PAINT);
    // イオンエンジン NEXT-C（後ろ）と、ロケットとつなぐ輪
    mb.Lathe({0, 0, hz}, A, {{0, 0.47f}, {0.10f, 0.47f}, {0.10f, 0.44f}, {0.02f, 0.44f}}, 44, grey, SM_METAL);
    mb.Lathe({0, 0, hz}, A, {{0, 0.16f}, {0.08f, 0.24f}, {0.34f, 0.29f}, {0.46f, 0.29f}, {0.48f, 0.27f}}, 40, {176, 178, 184, 255}, SM_METAL);
    mb.Disc({0, 0, hz + 0.483f}, A, 0.20f, 40, {44, 46, 58, 255}, SM_METAL);
    mb.Lathe({0, 0, hz + 0.482f}, A, {{0, 0.27f}, {0.004f, 0.20f}}, 40, grey, SM_METAL);
    for (int i = 0; i < 6; i++) mb.Strut({0.44f * cosf(PI / 3 * i), 0.44f * sinf(PI / 3 * i), hz + 0.02f}, {0.29f * cosf(PI / 3 * i + 0.3f), 0.29f * sinf(PI / 3 * i + 0.3f), hz + 0.36f}, 0.012f, grey, SM_METAL);
    // LICIACube を入れた放出箱（2022 年 9 月 11 日に切り離した後は、ふたの開いた箱が残る。取り付けの位置は目安）
    mb.Box({0.10f, hy + 0.14f, 0.30f}, {0.17f, 0.11f, 0.22f}, white, SM_PAINT);
    mb.Box({0.10f, hy + 0.14f, 0.075f}, {0.14f, 0.08f, 0.006f}, model == PM_DART_LICIA ? grey : blk, model == PM_DART_LICIA ? SM_METAL : SM_PAINT);
    if (model != PM_DART_LICIA) mb.OBox({0.10f, hy + 0.27f, -0.02f}, {0.16f, 0, 0}, {0, 0.03f, -0.09f}, {0, 0.006f, 0.002f}, white, SM_PAINT);
}

// LICIACube: 10 × 20 × 30 cm の 6U キューブサット（ASI の値）。両側に太陽電池パネル、-Z にカメラ LEIA と LUKE。パネルの大きさは目安
inline void LiciaCubeParts(ShipMeshBuilder& mb) {
    const Color grey = {168, 170, 176, 255}, dark = {48, 50, 56, 255}, gold = {190, 148, 70, 255}, blk = {18, 18, 22, 255};
    const Vector3 F = {0, 0, -1};
    mb.Box({0, 0, 0}, {0.094f, 0.044f, 0.146f}, gold, SM_METAL);
    for (int a = -1; a <= 1; a += 2)
        for (int b = -1; b <= 1; b += 2) mb.Box({0.096f * a, 0.046f * b, 0}, {0.004f, 0.004f, 0.15f}, grey, SM_METAL);
    for (float z : {-0.148f, 0.148f}) mb.Box({0, 0, z}, {0.098f, 0.048f, 0.002f}, dark, SM_METAL);
    mb.Lathe({0.045f, 0, -0.15f}, F, {{0, 0.036f}, {0.03f, 0.036f}, {0.03f, 0.030f}, {0.008f, 0.030f}}, 24, dark, SM_METAL);
    mb.Disc({0.045f, 0, -0.159f}, F, 0.030f, 24, blk, SM_GLASS);
    mb.Lathe({-0.045f, 0.01f, -0.15f}, F, {{0, 0.018f}, {0.016f, 0.018f}, {0.016f, 0.014f}, {0.004f, 0.014f}}, 18, dark, SM_METAL);
    mb.Disc({-0.045f, 0.01f, -0.155f}, F, 0.014f, 18, blk, SM_GLASS);
    mb.Box({0, -0.0505f, 0.02f}, {0.07f, 0.0015f, 0.07f}, {214, 206, 186, 255}, SM_PAINT);          // 平らなアンテナ
    for (int i = 0; i < 4; i++) mb.Lathe({i % 2 ? 0.06f : -0.06f, i / 2 ? 0.026f : -0.026f, 0.15f}, {0, 0, 1}, {{0, 0.006f}, {0.012f, 0.010f}}, 12, dark, SM_NOZZLE);
    for (int e = -1; e <= 1; e += 2) {
        for (float z : {-0.1f, 0.1f}) mb.Box({0.104f * e, 0.046f, z}, {0.008f, 0.004f, 0.012f}, grey, SM_METAL);
        for (int k = 0; k < 2; k++) {
            const float x = (0.165f + 0.103f * k) * e;
            mb.Box({x, 0.046f, 0}, {0.050f, 0.0012f, 0.148f}, dark, SM_PAINT);
            for (int j = 0; j < 7; j++) mb.Box({x, 0.0478f, -0.126f + 0.042f * j}, {0.047f, 0.0006f, 0.0195f}, {28, 36, 78, 255}, SM_PAINT);
        }
    }
}

// ルーシー: 探査機の +X（アンテナの面）が -Z、+Y が +X、+Z（首振り台の付く側）が -Y。太陽電池は機体に固定で、受光面がアンテナと同じ向き。
// 幅 15.82 m、太陽電池の直径 7.3 m、アンテナの直径 2 m、奥行き 2 m、高さ 3.95 m（NASA の値）、配置は NAIF の座標の定義。細かい部品は目安
inline void LucyParts(ShipMeshBuilder& mb) {
    const Color foil = {178, 172, 170, 255}, seam = {130, 126, 126, 255}, grey = {150, 153, 160, 255}, dark = {52, 54, 60, 255}, white = {232, 231, 226, 255},
                blk = {24, 24, 28, 255}, gold = {190, 148, 70, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1}, U = {0, 1, 0};
    const float y0 = -0.55f, y1 = 1.65f, hx = 0.62f, za = -0.45f, zb = 0.62f;      // 本体の上（首振り台の側）と下、前と後ろ
    mb.Box({0, (y0 + y1) / 2, (za + zb) / 2}, {hx, (y1 - y0) / 2, (zb - za) / 2}, foil, SM_METAL);
    for (int k = 0; k <= 4; k++) {
        const float x = -hx + 2 * hx * k / 4, z = za + (zb - za) * k / 4;
        for (float zz : {za, zb}) mb.Strut({x, y0, zz}, {x, y1, zz}, 0.016f, seam, SM_METAL);
        for (float xx : {-hx, hx}) mb.Strut({xx, y0, z}, {xx, y1, z}, 0.016f, seam, SM_METAL);
    }
    for (float y : {y0, 0.35f, y1})
        for (int e = -1; e <= 1; e += 2) {
            mb.Strut({-hx, y, e > 0 ? zb : za}, {hx, y, e > 0 ? zb : za}, 0.014f, seam, SM_METAL);
            mb.Strut({hx * e, y, za}, {hx * e, y, zb}, 0.014f, seam, SM_METAL);
        }
    // 高利得アンテナ（前に円錐の膜がかかる）
    mb.Lathe({0, 0.05f, za}, F, {{0, 0.38f}, {0.08f, 0.50f}, {0.26f, 0.95f}, {0.30f, 1.0f}, {0.34f, 1.0f}}, 56, dark, SM_METAL);
    mb.Lathe({0, 0.05f, za - 0.34f}, F, {{0, 1.0f}, {0.02f, 0.99f}, {0.55f, 0.10f}, {0.58f, 0.05f}, {0.59f, 0.004f}}, 56, {198, 190, 188, 255}, SM_PAINT);
    for (int i = 0; i < 12; i++) mb.Strut({0.985f * cosf(PI / 6 * i), 0.05f + 0.985f * sinf(PI / 6 * i), za - 0.362f}, {0.1f * cosf(PI / 6 * i), 0.05f + 0.1f * sinf(PI / 6 * i), za - 0.892f}, 0.006f, {170, 162, 162, 255}, SM_PAINT);
    // 太陽電池: 10 の三角の布を扇のように開いた円板。付け根は中心の軸と、本体の上下からの支え
    const float cx = 15.82f / 2 - 3.65f, R = 3.65f, yc = 0.30f, zp = 0.0f;
    for (int e = -1; e <= 1; e += 2) {
        const Vector3 c = {cx * e, yc, zp};
        const int N = 10;
        for (int i = 0; i < N; i++) {
            const float g0 = 2 * PI * i / N, g1 = 2 * PI * (i + 1) / N;
            auto P = [&](float g, float r, float z) { return Vector3{c.x + r * cosf(g), c.y + r * sinf(g), zp + z}; };
            // 布は骨と骨の間で平ら（外周は十角形）。表は電池、裏は暗い布
            for (int s = 0; s < 2; s++) {
                const float z = s ? 0.012f : -0.012f;
                std::vector<std::vector<Vector3>> G(2);
                for (int k = 0; k <= 1; k++) for (float r : {0.16f, R - 0.03f}) G[k].push_back(P(k ? g1 : g0, r, z));
                mb.Grid(G, false, std::vector<std::vector<Color>>(2, std::vector<Color>(2, s ? Color{74, 72, 76, 255} : Color{32, 38, 70, 255})), SM_PAINT);
            }
            mb.Strut(P(g0, 0.12f, 0), P(g0, R, 0), 0.022f, grey, SM_METAL);
            mb.Strut(P(g0, R - 0.02f, 0), P(g1, R - 0.02f, 0), 0.012f, grey, SM_METAL);
            const float gm = (g0 + g1) / 2, ap = (R - 0.03f) * cosf(PI / N);
            const Vector3 n = {cosf(gm), sinf(gm), 0}, t = {-sinf(gm), cosf(gm), 0};
            for (int k = 1; k < 12; k++) {                              // 電池の列
                const float d = ap * k / 12, w = d * tanf(PI / N) - 0.03f;
                if (w > 0.03f) mb.OBox(Vector3Add(Vector3Add(c, Vector3Scale(n, d)), {0, 0, -0.015f}), Vector3Scale(n, 0.006f), Vector3Scale(t, w), {0, 0, 0.001f}, {120, 126, 146, 255}, SM_PAINT);
            }
            for (int k = -3; k <= 3; k++) {
                const float s = 0.30f * k, d0 = std::max(0.25f, (fabsf(s) + 0.03f) / tanf(PI / N));
                if (d0 < ap) mb.OBox(Vector3Add(Vector3Add(c, Vector3Add(Vector3Scale(n, (d0 + ap) / 2), Vector3Scale(t, s))), {0, 0, -0.015f}), Vector3Scale(n, (ap - d0) / 2), Vector3Scale(t, 0.005f), {0, 0, 0.001f}, {120, 126, 146, 255}, SM_PAINT);
            }
        }
        mb.Lathe({c.x, c.y, zp + 0.08f}, F, {{0, 0.20f}, {0.12f, 0.20f}, {0.14f, 0.16f}}, 28, dark, SM_METAL);
        // たたんだ布をはさんでいた細長い板（中心から本体の側へ）
        mb.OBox({c.x - (R * 0.5f) * e, yc, zp + 0.07f}, {R * 0.5f, 0, 0}, {0, 0.14f, 0}, {0, 0, 0.022f}, dark, SM_PAINT);
        for (float y : {-0.35f, 1.0f}) mb.Strut({hx * e, y, zp + 0.10f}, {(cx - R * 0.72f) * e, yc, zp + 0.10f}, 0.035f, grey, SM_METAL);
        mb.Strut({hx * e, yc, zp + 0.12f}, {(cx - R * 0.8f) * e, yc, zp + 0.10f}, 0.045f, grey, SM_METAL);
        for (float y : {y0 + 0.1f, y1 - 0.1f}) ThrusterPod(mb, {(hx + 0.05f) * e, y, zb - 0.08f}, 0.045f, {{(float)e, 0, 0}, A, {0, y < 0 ? -1.0f : 1.0f, 0}}, grey);
        mb.Lathe({(hx - 0.05f) * e, y1 - 0.15f, za + 0.12f}, Vector3Normalize({0.8f * e, 0.45f, -0.3f}), {{0, 0.03f}, {0.06f, 0.022f}, {0.15f, 0.05f}}, 14, dark, SM_NOZZLE);
        mb.Box({(hx + 0.015f) * e, 1.15f, 0.10f}, {0.012f, 0.36f, 0.34f}, white, SM_PAINT);
    }
    // 底: 主エンジンとロケットとつなぐ輪
    mb.Lathe({0, y1, 0.08f}, U, {{0, 0.47f}, {0.14f, 0.47f}, {0.14f, 0.44f}, {0.02f, 0.44f}}, 44, {120, 130, 160, 255}, SM_METAL);
    mb.Lathe({0, y1, 0.08f}, U, {{0, 0.10f}, {0.08f, 0.06f}, {0.18f, 0.12f}, {0.34f, 0.20f}, {0.52f, 0.25f}}, 30, dark, SM_NOZZLE);
    // 首振り台（-Y の側）: 観測装置はどれも後ろ（+Z）を向く。高倍率カメラ、追尾カメラ 2 台、赤外の分光計、可視・赤外の分光撮像器
    const float yp = y0 - 0.62f;
    mb.Tube({0, y0, 0.12f}, {0, y0 - 0.22f, 0.12f}, 0.17f, 24, grey, SM_METAL);
    mb.Lathe({-0.16f, y0 - 0.27f, 0.12f}, {1, 0, 0}, {{0, 0.15f}, {0.32f, 0.15f}}, 24, dark, SM_METAL);
    for (int e = -1; e <= 1; e += 2) mb.Strut({0.35f * e, y0, 0.12f}, {0.1f * e, y0 - 0.22f, 0.12f}, 0.03f, grey, SM_METAL);
    mb.Box({0.02f, y0 - 0.38f, 0.16f}, {0.74f, 0.03f, 0.36f}, blk, SM_METAL);
    mb.Box({0.02f, yp - 0.02f, -0.18f}, {0.74f, 0.33f, 0.025f}, blk, SM_METAL);
    mb.Lathe({0.46f, yp + 0.02f, -0.15f}, A, {{0, 0.13f}, {0.10f, 0.17f}, {0.72f, 0.17f}, {0.72f, 0.155f}, {0.30f, 0.15f}}, 32, white, SM_PAINT);
    mb.Disc({0.46f, yp + 0.02f, 0.16f}, A, 0.15f, 28, blk, SM_GLASS);
    for (int k = 0; k < 2; k++) {
        const float x = 0.14f - 0.13f * k;
        mb.Box({x, yp - 0.12f, -0.02f}, {0.05f, 0.06f, 0.14f}, white, SM_PAINT);
        mb.Lathe({x, yp - 0.12f, 0.12f}, A, {{0, 0.035f}, {0.14f, 0.05f}}, 18, dark, SM_METAL);
        mb.Disc({x, yp - 0.12f, 0.262f}, A, 0.045f, 18, blk, SM_GLASS);
    }
    mb.Box({-0.12f, yp + 0.08f, 0.0f}, {0.13f, 0.11f, 0.16f}, dark, SM_METAL);
    mb.Lathe({-0.12f, yp + 0.08f, 0.16f}, A, {{0, 0.10f}, {0.20f, 0.10f}, {0.20f, 0.085f}, {0.04f, 0.08f}}, 24, dark, SM_METAL);
    mb.Box({-0.40f, yp + 0.04f, 0.02f}, {0.07f, 0.20f, 0.18f}, white, SM_PAINT);
    mb.Box({-0.66f, yp - 0.02f, 0.02f}, {0.15f, 0.22f, 0.20f}, gold, SM_METAL);
    mb.OBox({-0.66f, yp - 0.08f, 0.32f}, {0.10f, 0, 0}, {0, 0.10f, 0}, {0, 0, 0.11f}, foil, SM_METAL);
    mb.Box({-0.66f, yp - 0.08f, 0.432f}, {0.08f, 0.08f, 0.002f}, blk, SM_PAINT);
    mb.Lathe({-0.81f, yp - 0.02f, 0.02f}, {-1, 0, 0}, {{0, 0.12f}, {0.08f, 0.30f}, {0.10f, 0.30f}}, 28, white, SM_PAINT);
    // 中・低利得アンテナ、恒星カメラ 2 台
    mb.Lathe({0.42f, y1 - 0.25f, za}, F, {{0, 0.04f}, {0.08f, 0.05f}, {0.20f, 0.11f}}, 20, white, SM_PAINT);
    mb.Lathe({-0.42f, y1 - 0.2f, zb}, A, {{0, 0.03f}, {0.10f, 0.03f}, {0.12f, 0.055f}, {0.15f, 0.05f}}, 16, white, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) mb.Lathe({0.22f * e, 0.55f, zb}, Vector3Normalize({0.45f * e, 0, 0.9f}), {{0, 0.07f}, {0.12f, 0.07f}, {0.30f, 0.11f}}, 20, foil, SM_METAL);
    mb.Box({0, 0.0f, zb + 0.03f}, {0.40f, 0.26f, 0.03f}, white, SM_PAINT);
}

// サイキ: 探査機の +Z（アンテナの面）が -Z、+Y（太陽電池の軸）が +X、+X が +Y（観測装置の面 -X が -Y）。本体は高さ 4.9 m（2 m のブームを含む）・
// 幅 2.2 m・奥行き 2.4 m、太陽電池は端から端まで 25 m・幅 7.3 m の十字形（JPL の値）。配置は NAIF の座標の定義と写真から。細かい部品は目安
inline void PsycheParts(ShipMeshBuilder& mb, int model) {
    const Color blk = {38, 38, 44, 255}, seam = {70, 70, 78, 255}, grey = {150, 153, 160, 255}, dark = {56, 58, 64, 255}, white = {232, 232, 228, 255},
                gold = {200, 154, 50, 255}, silver = {190, 192, 198, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1}, U = {0, 1, 0}, D = {0, -1, 0};
    if (model == PM_PSYCHE_WING) {                                      // 5 枚の板を十字に並べた翼 2 枚
        const float w = 3.08f, h = 7.3f / 3, x0 = 12.5f - 3 * w;
        for (int e = -1; e <= 1; e += 2) {
            mb.Lathe({1.02f * e, 0, 0}, {(float)e, 0, 0}, {{0, 0.12f}, {0.16f, 0.12f}, {0.18f, 0.07f}, {0.30f, 0.07f}}, 20, grey, SM_METAL);
            for (int k = -1; k <= 1; k += 2) mb.Strut({1.28f * e, 0, 0}, {x0 * e, 0, 1.0f * k}, 0.04f, dark, SM_METAL);
            mb.Strut({x0 * e, 0, -1.1f}, {x0 * e, 0, 1.1f}, 0.035f, dark, SM_METAL);
            auto pan = [&](float x, float z) {
                SolarPanel(mb, {x * e, 0, z}, {0, 0, h / 2 - 0.03f}, {w / 2 - 0.03f, 0, 0}, 16, 12, {44, 38, 76, 255}, {52, 52, 58, 255});
                for (int k = -1; k <= 1; k += 2) mb.Box({x * e, -0.03f, z + 0.6f * k}, {w / 2 - 0.05f, 0.018f, 0.03f}, dark, SM_METAL);
            };
            for (int k = 0; k < 3; k++) pan(x0 + w * (k + 0.5f), 0);
            for (int k = -1; k <= 1; k += 2) pan(x0 + w * 1.5f, h * k);
            for (int k = 1; k < 3; k++) for (float z : {-0.8f, 0.8f}) mb.Box({(x0 + w * k) * e, 0, z}, {0.05f, 0.025f, 0.05f}, grey, SM_METAL);
            for (int k = -1; k <= 1; k += 2) for (float q : {-1.0f, 1.0f}) mb.Box({(x0 + w * 1.5f + q) * e, 0, h / 2 * k}, {0.05f, 0.025f, 0.05f}, grey, SM_METAL);
        }
        return;
    }
    // 本体: 黒い断熱材に包まれた箱（アンテナの側が -Z）。側面によろい戸のような放熱板
    const float hx = 1.0f, hy = 1.0f, z0 = -1.25f, z1 = 1.25f;
    mb.Box({0, 0, 0}, {hx, hy, z1}, blk, SM_PAINT);
    for (int a = -1; a <= 1; a += 2)
        for (int b = -1; b <= 1; b += 2) {
            mb.Strut({hx * a, hy * b, z0}, {hx * a, hy * b, z1}, 0.022f, gold, SM_METAL);
            mb.Strut({-hx, hy * a, z1 * b}, {hx, hy * a, z1 * b}, 0.018f, gold, SM_METAL);
            mb.Strut({hx * a, -hy, z1 * b}, {hx * a, hy, z1 * b}, 0.018f, gold, SM_METAL);
        }
    for (int e = -1; e <= 1; e += 2) {
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 3; j++)
                if ((i * 3 + j) % 5 != 3) {
                    const float y = -0.62f + 0.62f * j, z = -0.85f + 0.56f * i;
                    mb.Box({(hx + 0.012f) * e, y, z}, {0.012f, 0.24f, 0.21f}, (i + j) % 3 ? silver : white, SM_PAINT);
                    for (int k = 0; k < 6; k++) mb.Box({(hx + 0.027f) * e, y, z - 0.175f + 0.07f * k}, {0.004f, 0.23f, 0.026f}, silver, SM_METAL);
                }
        for (int k = 0; k <= 5; k++) mb.Strut({-hx + 0.4f * k, (hy + 0.004f) * e, z0}, {-hx + 0.4f * k, (hy + 0.004f) * e, z1}, 0.010f, seam, SM_PAINT);
    }
    // 高利得アンテナ（直径 2 m）
    const float zd = z0 - 0.45f;
    mb.Lathe({0, -0.05f, z0}, F, {{0, 0.34f}, {0.20f, 0.30f}}, 28, grey, SM_METAL);
    mb.Dish({0, -0.05f, zd}, F, 1.0f, 0.34f, {206, 208, 210, 255}, SM_PAINT);
    mb.Revolve(0, -0.05f, {{zd - 0.006f, 0.99f}, {zd - 0.014f, 1.015f}, {zd + 0.03f, 1.02f}, {zd + 0.028f, 0.98f}}, 56, silver, SM_METAL);
    mb.Lathe({0, -0.05f, zd + 0.34f}, F, {{0, 0.08f}, {0.20f, 0.05f}}, 18, grey, SM_METAL);
    mb.Lathe({0, -0.05f, zd - 0.36f}, F, {{0, 0.15f}, {0.03f, 0.17f}, {0.06f, 0.10f}}, 28, white, SM_PAINT);
    for (int i = 0; i < 3; i++) {
        const float g = 2.094f * i + 0.5236f;
        mb.Strut({0.72f * cosf(g), -0.05f + 0.72f * sinf(g), zd + 0.16f}, {0.13f * cosf(g), -0.05f + 0.13f * sinf(g), zd - 0.37f}, 0.014f, white, SM_PAINT);
    }
    // 2 m のブーム 2 本（アンテナの両わきの角から前へ）: ガンマ線・中性子の分光計と、磁力計 2 台
    for (int e = -1; e <= 1; e += 2) {
        const Vector3 tip = {1.02f * e, -0.78f, z0 - 2.0f}, base = {0.86f * e, -0.82f, z0};
        for (int k = 0; k < 3; k++) {
            const float g = 2.094f * k;
            const Vector3 o = {0.13f * cosf(g), 0.13f * sinf(g), 0};
            mb.Strut(Vector3Add(base, Vector3Scale(o, 1.4f)), Vector3Add(tip, Vector3Scale(o, 0.5f)), 0.022f, blk, SM_PAINT);
            const float g2 = 2.094f * (k + 1);
            const Vector3 o2 = {0.13f * cosf(g2), 0.13f * sinf(g2), 0};
            for (int q = 0; q < 6; q++) mb.Strut(VLerp(Vector3Add(base, Vector3Scale(o, 1.4f)), Vector3Add(tip, Vector3Scale(o, 0.5f)), q / 6.0f),
                                                 VLerp(Vector3Add(base, Vector3Scale(o2, 1.4f)), Vector3Add(tip, Vector3Scale(o2, 0.5f)), (q + 1) / 6.0f), 0.012f, seam, SM_PAINT);
        }
        if (e < 0) {
            mb.Lathe(Vector3Add(tip, {0, 0, 0.12f}), F, {{0, 0.12f}, {0.05f, 0.15f}, {0.34f, 0.15f}, {0.38f, 0.10f}}, 26, gold, SM_METAL);
            mb.Box(VLerp(base, tip, 0.62f), {0.16f, 0.13f, 0.12f}, silver, SM_METAL);
            mb.Lathe(Vector3Add(tip, {0, -0.14f, 0}), D, {{0, 0.09f}, {0.10f, 0.09f}, {0.14f, 0.05f}}, 20, white, SM_PAINT);
        } else {
            for (float f : {0.55f, 1.0f}) mb.Lathe(Vector3Add(VLerp(base, tip, f), {0, -0.05f, 0}), D, {{0, 0.09f}, {0.14f, 0.09f}, {0.17f, 0.06f}}, 20, silver, SM_METAL);
        }
    }
    // 光通信の実験装置 DSOC（口径 22 cm の望遠鏡と、金色の長い日よけ）
    {
        const Vector3 o = {-0.45f, hy - 0.05f, z0 - 0.05f}, d = Vector3Normalize({-0.12f, 0.30f, -1});
        mb.Box({o.x, o.y, z0 - 0.02f}, {0.24f, 0.22f, 0.10f}, silver, SM_METAL);
        mb.Lathe(o, d, {{0, 0.16f}, {0.12f, 0.20f}, {0.95f, 0.20f}, {0.95f, 0.185f}, {0.30f, 0.18f}}, 30, gold, SM_METAL);
        mb.Disc(Vector3Add(o, Vector3Scale(d, 0.40f)), d, 0.18f, 28, blk, SM_GLASS);
        for (int e = -1; e <= 1; e += 2) mb.Strut({o.x + 0.28f * e, o.y - 0.05f, z0}, Vector3Add(o, Vector3Scale(d, 0.5f)), 0.018f, dark, SM_METAL);
    }
    // 観測装置の面（-Y）: 撮像器 2 台（前へ長い日よけ）と、+Y の面の恒星カメラ 2 台、低利得アンテナ 3 本
    for (int e = -1; e <= 1; e += 2) {
        const float x = 0.28f * e + 0.1f;
        mb.Box({x, -hy - 0.10f, 0.55f}, {0.15f, 0.10f, 0.16f}, silver, SM_METAL);
        mb.Lathe({x, -hy - 0.18f, 0.55f}, D, {{0, 0.12f}, {0.30f, 0.12f}, {0.30f, 0.105f}, {0.06f, 0.10f}}, 26, white, SM_PAINT);
        mb.Disc({x, -hy - 0.25f, 0.55f}, D, 0.10f, 26, blk, SM_GLASS);
        mb.Lathe({0.45f * e, hy, -0.75f}, Vector3Normalize({0.35f * e, 1, -0.15f}), {{0, 0.08f}, {0.12f, 0.08f}, {0.30f, 0.13f}}, 20, silver, SM_METAL);
        mb.Lathe({-0.62f, hy * e, 0.95f}, {0, (float)e, 0}, {{0, 0.035f}, {0.12f, 0.035f}, {0.14f, 0.07f}, {0.18f, 0.06f}}, 16, white, SM_PAINT);
        for (float y : {-0.85f, 0.85f}) ThrusterPod(mb, {(hx + 0.03f) * e, y, z1 + 0.02f}, 0.045f, {{(float)e, 0, 0}, A, {0, y < 0 ? -1.0f : 1.0f, 0}}, grey);
    }
    mb.Lathe({0.75f, 0.55f, z1}, A, {{0, 0.035f}, {0.12f, 0.035f}, {0.14f, 0.07f}, {0.18f, 0.06f}}, 16, white, SM_PAINT);
    // ホール推進機: ±Y の面から出た 2 節の腕の先に 2 基ずつ（外径 約 30 cm）
    for (int e = -1; e <= 1; e += 2) {
        const Vector3 b = {-0.55f * e, (hy + 0.12f) * e, 0.80f}, j = {0.30f * e, (hy + 0.24f) * e, 0.98f};
        mb.Lathe({b.x, hy * e, b.z}, {0, (float)e, 0}, {{0, 0.15f}, {0.18f, 0.15f}, {0.20f, 0.11f}}, 24, silver, SM_METAL);
        mb.Tube(b, j, 0.06f, 14, dark, SM_METAL);
        mb.Lathe({j.x, j.y - 0.10f * e, j.z}, {0, (float)e, 0}, {{0, 0.11f}, {0.20f, 0.11f}}, 22, silver, SM_METAL);
        const Vector3 d = Vector3Normalize({0, 0.35f * e, 1}), v = {1, 0, 0}, c = Vector3Add(j, {0.12f * e, 0.06f * e, 0.16f});
        mb.OBox(c, {0.40f, 0, 0}, Vector3Scale(Vector3CrossProduct(d, v), 0.18f), Vector3Scale(d, 0.05f), dark, SM_METAL);
        for (int k = -1; k <= 1; k += 2) {
            const Vector3 o = Vector3Add(Vector3Add(c, Vector3Scale(v, 0.20f * k)), Vector3Scale(d, 0.04f));
            mb.Lathe(o, d, {{0, 0.15f}, {0.13f, 0.15f}, {0.14f, 0.135f}}, 32, silver, SM_METAL);
            mb.Lathe(Vector3Add(o, Vector3Scale(d, 0.10f)), d, {{0.04f, 0.135f}, {0.04f, 0.09f}, {0, 0.09f}}, 32, {214, 206, 190, 255}, SM_PAINT);
            mb.Disc(Vector3Add(o, Vector3Scale(d, 0.10f)), d, 0.09f, 28, {26, 26, 32, 255}, SM_PAINT);
            mb.Lathe(Vector3Add(o, Vector3Scale(d, 0.09f)), d, {{0, 0.045f}, {0.05f, 0.045f}, {0.055f, 0.002f}}, 20, dark, SM_METAL);
        }
    }
    mb.Lathe({0, 0, z1}, A, {{0, 0.60f}, {0.16f, 0.60f}, {0.16f, 0.57f}, {0.02f, 0.57f}}, 48, silver, SM_METAL);          // ロケットとつなぐ輪
    mb.Lathe({0, 0, z1}, A, {{0, 0.52f}, {0.06f, 0.44f}, {0.10f, 0.25f}, {0.11f, 0.01f}}, 36, gold, SM_METAL);              // キセノンのタンクの端
}
// ベピコロンボ: 探査機の座標のまま（+Z が観測装置の面で、巡航中は運搬用の MTM が付く。+Y が太陽の側、-Y が放熱板、-Z にみおと日よけ
// MOSIF）。積み重ねた全体は 3.9 × 3.6 × 6.3 m、MTM の翼は端から端まで約 30 m、MPO は 2.4 × 2.2 × 1.7 m で放熱板の幅 3.7 m・翼 7.5 m、みおは
// 直径 1.8 m・高さ 1.1 m（ESA の値）。配置は NAIF の座標の定義と、組み立ての図と写真から。細かい部品の形と位置、翼の幅は目安
const Vector3 BEPI_WING_AT = {0, 1.12f, -0.55f}, BEPI_WING_AX = {0, 0.9135f, 0.4067f}, BEPI_HGA_AT = {1.95f, 0.85f, -0.30f};
const float BEPI_MTM_Z = 1.95f;
inline void BepiColomboParts(ShipMeshBuilder& mb, int model) {
    const Color white = {226, 226, 222, 255}, cloth = {204, 205, 206, 255}, seam = {166, 168, 172, 255}, grey = {150, 153, 160, 255}, dark = {56, 58, 64, 255},
                silver = {192, 194, 200, 255}, blk = {34, 34, 40, 255}, cell = {40, 44, 84, 255}, osr = {206, 210, 220, 255}, foil = {196, 152, 60, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1}, U = {0, 1, 0}, D = {0, -1, 0}, R = {1, 0, 0};
    // 熱に耐えるため、電池の列の間に鏡の列を挟んだ板（中心 c、長さの半分 a、幅の半分 b）
    auto hotPanel = [&](Vector3 c, Vector3 a, Vector3 b, int rows, Color back) {
        SolarPanel(mb, c, a, b, rows * 2, 6, cell, back);
        const Vector3 n = Vector3Normalize(Vector3CrossProduct(a, b));
        for (int i = 0; i < rows; i++)
            mb.Quad(Vector3Add(Vector3Add(c, Vector3Scale(n, 0.021f)), Vector3Scale(a, -1 + (2.0f * i + 1.5f) / rows)), Vector3Scale(a, 0.27f / rows), Vector3Scale(b, 0.97f), osr, SM_METAL);
    };
    if (model == PM_BEPI_MTM_WING) {                          // 5 枚ずつの翼 2 枚（+Y が受光面、軸は X）
        const float x0 = 2.55f, w = (15.0f - x0) / 5;
        for (int e = -1; e <= 1; e += 2) {
            mb.Lathe({1.62f * e, 0, 0}, {(float)e, 0, 0}, {{0, 0.14f}, {0.14f, 0.14f}, {0.16f, 0.08f}, {0.34f, 0.08f}}, 20, grey, SM_METAL);
            for (int k = -1; k <= 1; k += 2) mb.Strut({1.94f * e, 0, 0}, {x0 * e, 0, 0.72f * k}, 0.035f, silver, SM_METAL);
            mb.Strut({x0 * e, 0, -0.80f}, {x0 * e, 0, 0.80f}, 0.03f, silver, SM_METAL);
            for (int k = 0; k < 5; k++) {
                hotPanel({(x0 + w * (k + 0.5f)) * e, 0, 0}, {0, 0, 0.86f}, {w / 2 - 0.03f, 0, 0}, 5, white);
                if (k) for (float z : {-0.55f, 0.55f}) mb.Box({(x0 + w * k) * e, 0, z}, {0.05f, 0.022f, 0.045f}, grey, SM_METAL);
            }
        }
        return;
    }
    if (model == PM_BEPI_MPO_WING) {                          // MPO の翼（-Z へ伸び、+Y が受光面。原点は付け根）
        mb.Lathe({0, 0, 0.06f}, F, {{0, 0.11f}, {0.16f, 0.11f}, {0.18f, 0.06f}, {0.30f, 0.06f}}, 20, grey, SM_METAL);
        for (int k = -1; k <= 1; k += 2) mb.Strut({0, 0, -0.24f}, {0.46f * k, 0, -0.95f}, 0.03f, white, SM_PAINT);
        mb.Strut({-0.52f, 0, -0.95f}, {0.52f, 0, -0.95f}, 0.03f, white, SM_PAINT);
        for (int k = 0; k < 3; k++) {
            const float L = (7.5f - 0.95f) / 3;
            hotPanel({0, 0, -0.95f - L * (k + 0.5f)}, {0, 0, L / 2 - 0.03f}, {0.55f, 0, 0}, 5, white);
            if (k) for (float x : {-0.35f, 0.35f}) mb.Box({x, 0, -0.95f - L * k}, {0.045f, 0.022f, 0.05f}, grey, SM_METAL);
        }
        return;
    }
    if (model == PM_BEPI_HGA) {                               // 直径 1 m の高利得アンテナ（-Z を地球へ向けて回る。原点は首）
        mb.Dish({0, 0, -0.30f}, F, 0.5f, 0.15f, {214, 212, 206, 255}, SM_PAINT);
        mb.Revolve(0, 0, {{-0.304f, 0.492f}, {-0.310f, 0.508f}, {-0.280f, 0.510f}, {-0.282f, 0.488f}}, 48, silver, SM_METAL);
        mb.Lathe({0, 0, -0.16f}, F, {{0, 0.05f}, {0.10f, 0.035f}}, 16, grey, SM_METAL);
        mb.Lathe({0, 0, -0.52f}, F, {{0, 0.075f}, {0.03f, 0.085f}, {0.045f, 0.05f}}, 22, white, SM_PAINT);
        for (int i = 0; i < 3; i++) {
            const float g = 2.094f * i + 0.5f;
            mb.Strut({0.40f * cosf(g), 0.40f * sinf(g), -0.25f}, {0.06f * cosf(g), 0.06f * sinf(g), -0.53f}, 0.010f, white, SM_PAINT);
        }
        mb.Lathe({0, 0, 0.05f}, F, {{0, 0.09f}, {0.20f, 0.09f}, {0.22f, 0.05f}}, 18, dark, SM_METAL);
        return;
    }
    // MPO の本体: 白い耐熱の布に包まれた箱と、-Y の面の大きな放熱板（両わきへ張り出し、斜めの面で本体につながる）
    const float hx = 1.05f, hy = 1.05f, hz = 0.85f;
    mb.Box({0, 0.01f, 0}, {hx, hy - 0.01f, hz}, cloth, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) {
        mb.Extrude({{1.04f * e, 0.15f}, {1.04f * e, -hy + 0.02f}, {1.80f * e, -hy + 0.02f}}, -hz + 0.02f, hz - 0.02f, cloth, SM_PAINT);
        for (int k = -2; k <= 2; k++) {
            mb.Strut({(hx + 0.003f) * e, 0.18f, 0.33f * k}, {(hx + 0.003f) * e, hy, 0.33f * k}, 0.008f, seam, SM_PAINT);
            mb.Strut({0.42f * k, hy + 0.003f, -hz}, {0.42f * k, hy + 0.003f, hz}, 0.008f, seam, SM_PAINT);
        }
        for (float z : {-0.42f, 0.42f}) mb.Strut({-hx, hy + 0.003f, z * e}, {hx, hy + 0.003f, z * e}, 0.007f, seam, SM_PAINT);
    }
    mb.Box({0, -hy - 0.02f, 0}, {1.85f, 0.04f, hz}, silver, SM_METAL);
    for (int i = 0; i < 40; i++) mb.OBox({0, -hy - 0.075f, -hz + 0.03f + 1.64f * i / 39}, {1.82f, 0, 0}, {0, 0.012f, 0.006f}, {0, -0.002f, 0.004f}, osr, SM_METAL);   // よろい戸のような鏡の板
    for (int k = -1; k <= 1; k += 2) mb.Box({0, -hy - 0.07f, (hz - 0.005f) * k}, {1.86f, 0.03f, 0.015f}, white, SM_PAINT);
    for (int k = 0; k < 3; k++) mb.Lathe({-0.55f + 0.42f * k, -hy - 0.06f, -0.35f + 0.22f * k}, D, {{0, 0.10f}, {0.09f, 0.12f}, {0.09f, 0.10f}, {0.02f, 0.09f}}, 24, white, SM_PAINT);   // 恒星カメラ
    // 高利得アンテナの腕（首の先の皿は別に描く）、中利得アンテナの腕、低利得アンテナ、磁力計のブーム（2.8 m、先と途中に磁力計）
    mb.Lathe({hx, 0.70f, -0.30f}, R, {{0, 0.13f}, {0.10f, 0.13f}, {0.12f, 0.07f}}, 20, silver, SM_METAL);
    mb.Tube({hx + 0.08f, 0.70f, -0.30f}, BEPI_HGA_AT, 0.045f, 12, white, SM_PAINT);
    mb.Lathe(Vector3Add(BEPI_HGA_AT, {-0.09f, 0, 0}), R, {{0, 0.07f}, {0.18f, 0.07f}}, 18, dark, SM_METAL);
    {
        const Vector3 a = {-hx, 0.55f, -0.55f}, b = {-1.75f, 1.35f, -0.25f};
        mb.Lathe(a, {-1, 0, 0}, {{0, 0.09f}, {0.08f, 0.09f}}, 18, silver, SM_METAL);
        mb.Tube(a, b, 0.030f, 10, white, SM_PAINT);
        mb.Box(b, {0.07f, 0.07f, 0.07f}, dark, SM_METAL);
        mb.Lathe(b, Vector3Normalize({-0.4f, 1, 0}), {{0.05f, 0.05f}, {0.16f, 0.05f}, {0.36f, 0.12f}, {0.36f, 0.10f}, {0.18f, 0.03f}}, 24, white, SM_PAINT);
        const Vector3 m0 = {-hx, -0.70f, -0.70f}, m1 = {-2.75f, -2.60f, -1.55f};
        mb.Lathe(m0, {-1, 0, 0}, {{0, 0.07f}, {0.10f, 0.07f}}, 16, silver, SM_METAL);
        mb.Tube(m0, m1, 0.022f, 10, dark, SM_METAL);
        for (float f : {0.66f, 1.0f}) mb.Lathe(VLerp(m0, m1, f), Vector3Normalize(Vector3Subtract(m1, m0)), {{-0.07f, 0.07f}, {0.07f, 0.07f}}, 18, white, SM_PAINT);
        for (int e = -1; e <= 1; e += 2) mb.Lathe({0.75f * e, hy, 0.55f}, U, {{0, 0.03f}, {0.10f, 0.03f}, {0.12f, 0.06f}, {0.16f, 0.05f}}, 14, white, SM_PAINT);
    }
    for (int e = -1; e <= 1; e += 2)
        for (int k = -1; k <= 1; k += 2) ThrusterPod(mb, {(hx + 0.04f) * e, 0.85f, 0.72f * k}, 0.045f, {{(float)e, 0, 0}, {0, 0, (float)k}}, silver);
    // 観測装置の面（+Z）: のぞき口。MTM を切り離した後に見える
    for (int i = 0; i < 6; i++) {
        const float x = -0.70f + 0.46f * (i % 4), y = i < 4 ? 0.45f : -0.30f, r = i % 3 == 0 ? 0.15f : i % 3 == 1 ? 0.09f : 0.12f;
        mb.Lathe({x, y, hz}, A, {{0, r}, {0.06f, r}, {0.06f, r * 0.82f}, {0.01f, r * 0.8f}}, 26, white, SM_PAINT);
        mb.Disc({x, y, hz + 0.015f}, A, r * 0.8f, 26, blk, SM_GLASS);
    }
    mb.Lathe({0, -0.05f, hz}, A, {{0, 0.62f}, {0.09f, 0.62f}, {0.09f, 0.59f}, {0.01f, 0.59f}}, 48, silver, SM_METAL);   // MTM とつなぐ輪
    // 日よけ MOSIF: 斜めに切った円すいの筒（太陽の側 +Y が高い）。みおが離れた後も、外れずに付いている
    {
        const int N = 64, M = 7;
        std::vector<std::vector<Vector3>> O, I;
        std::vector<std::vector<Color>> CO, CI;
        for (int r = 0; r <= M; r++) {
            std::vector<Vector3> o, q;
            for (int i = 0; i < N; i++) {
                const float g = 2 * PI * i / N, h = (1.95f + 0.62f * sinf(g)) * r / M, rad = 1.02f + 0.27f * h;
                o.push_back({rad * cosf(g), rad * sinf(g), -hz - 0.10f - h});
                q.push_back({(rad - 0.035f) * cosf(-g), (rad - 0.035f) * sinf(-g), -hz - 0.10f - (1.95f - 0.62f * sinf(g)) * r / M});
            }
            for (int i = 0; i < N; i++) { const float g = -2 * PI * i / N, rad = 1.02f + 0.27f * (1.95f + 0.62f * sinf(g)) * r / M - 0.035f; q[i].x = rad * cosf(g); q[i].y = rad * sinf(g); }
            O.push_back(o); I.push_back(q);
            CO.push_back(std::vector<Color>(N, cloth)); CI.push_back(std::vector<Color>(N, {92, 90, 88, 255}));
        }
        mb.Grid(O, true, CO, SM_PAINT);
        mb.Grid(I, true, CI, SM_PAINT);
        for (int i = 0; i < N; i++) {
            mb.Strut(O[M][i], O[M][(i + 1) % N], 0.022f, white, SM_PAINT);
            if (i % 8 == 0) mb.Strut(O[0][i], O[M][i], 0.009f, seam, SM_PAINT);
        }
        mb.Lathe({0, 0, -hz}, F, {{0, 0.98f}, {0.11f, 1.03f}}, 48, foil, SM_METAL);
        mb.Lathe({0, 0, -hz - 0.10f}, F, {{0, 0.60f}, {0.06f, 0.60f}}, 40, dark, SM_METAL);
    }
    // みお: 太陽電池と鏡を貼った八角柱と、上のアンテナ
    if (model != PM_BEPICOLOMBO_MPO) {
        const float z0 = -hz - 0.22f, z1 = z0 - 1.05f, r = 0.90f;
        mb.Lathe({0, 0, z0 + 0.08f}, F, {{0, 0.45f}, {0.08f, 0.45f}}, 32, silver, SM_METAL);
        mb.Prism({0, 0, z0}, {0, 0, z1}, r, 8, PI / 8, {52, 58, 104, 255}, SM_PAINT);
        for (int i = 0; i < 8; i++) {
            const float g = PI / 4 * i, ap = r * cosf(PI / 8), hw = r * sinf(PI / 8);
            const Vector3 n = {cosf(g), sinf(g), 0}, s = {-sinf(g), cosf(g), 0};
            for (int k = 0; k < 6; k++) mb.Quad(Vector3Add(Vector3Scale(n, ap + 0.006f), {0, 0, z0 - 0.10f - 0.17f * k}), Vector3Scale(s, hw * 0.95f), {0, 0, -0.035f}, osr, SM_METAL);
            mb.Strut(Vector3Add(Vector3Scale(n, ap), Vector3Add(Vector3Scale(s, hw), {0, 0, z0})), Vector3Add(Vector3Scale(n, ap), Vector3Add(Vector3Scale(s, hw), {0, 0, z1})), 0.014f, white, SM_PAINT);
        }
        mb.Prism({0, 0, z1}, {0, 0, z1 - 0.01f}, r * 0.92f, 8, PI / 8, foil, SM_METAL);
        mb.Lathe({0, 0, z1}, F, {{0, 0.20f}, {0.24f, 0.20f}, {0.26f, 0.10f}, {0.36f, 0.10f}}, 26, white, SM_PAINT);
        mb.Lathe({0, 0, z1 - 0.36f}, U, {{-0.03f, 0.40f}, {0.02f, 0.40f}}, 40, white, SM_PAINT);
    }
    if (model != PM_BEPICOLOMBO) return;
    // 運搬用のモジュール MTM: 太陽の側が細い八角の箱、鏡の放熱板、燃料タンク、イオンエンジン 4 基（+Z）
    const float m0 = hz + 0.12f, m1 = BEPI_MTM_Z + 0.80f;
    const std::vector<Vector2> hull = {{-1.25f, -1.65f}, {1.25f, -1.65f}, {1.55f, -1.30f}, {1.55f, 0.55f}, {0.75f, 1.70f}, {-0.75f, 1.70f}, {-1.55f, 0.55f}, {-1.55f, -1.30f}};
    mb.Extrude(hull, m0 + 0.06f, m1, cloth, SM_PAINT);
    for (size_t i = 0; i < hull.size(); i++) {
        const Vector2 p = hull[i], q = hull[(i + 1) % hull.size()];
        for (float z : {m0 + 0.06f, m1}) mb.Strut({p.x, p.y, z}, {q.x, q.y, z}, 0.022f, silver, SM_METAL);
        mb.Strut({p.x, p.y, m0 + 0.06f}, {p.x, p.y, m1}, 0.020f, silver, SM_METAL);
        for (int k = 1; k < 4; k++) mb.Strut({p.x + (q.x - p.x) * k / 4, p.y + (q.y - p.y) * k / 4, m0 + 0.08f}, {p.x + (q.x - p.x) * k / 4, p.y + (q.y - p.y) * k / 4, m1}, 0.008f, seam, SM_PAINT);
    }
    mb.Lathe({0, -0.05f, hz + 0.08f}, A, {{0, 0.75f}, {0.12f, 1.05f}}, 40, silver, SM_METAL);
    for (int k = 0; k < 12; k++) mb.Box({-1.15f + 2.3f * k / 11, -1.665f, (m0 + m1) / 2 + 0.03f}, {0.085f, 0.012f, 0.80f}, k % 2 ? osr : silver, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {
        mb.Box({1.56f * e, -0.75f, (m0 + m1) / 2}, {0.012f, 0.42f, 0.72f}, osr, SM_METAL);
        for (int k = -1; k <= 1; k += 2) ThrusterPod(mb, {1.52f * e, -1.45f, BEPI_MTM_Z + 0.70f * k}, 0.06f, {{(float)e, 0, 0}, {0, -1, 0}, {0, 0, (float)k}}, silver);
        ThrusterPod(mb, {0.95f * e, 1.62f, m1 - 0.12f}, 0.06f, {{(float)e, 0, 0}, {0, 1, 0}, A}, silver);
    }
    mb.Lathe({0, -0.05f, m1}, A, {{0, 1.02f}, {0.10f, 1.02f}, {0.10f, 0.97f}, {0.0f, 0.97f}}, 56, silver, SM_METAL);
    mb.Lathe({0, -0.05f, m1}, A, {{0, 0.80f}, {0.05f, 0.70f}, {0.06f, 0.01f}}, 44, dark, SM_METAL);
    for (int i = 0; i < 4; i++) {
        const Vector3 o = {i % 2 ? 0.34f : -0.34f, (i / 2 ? 0.34f : -0.34f) - 0.05f, m1 + 0.02f};
        const Vector3 d = Vector3Normalize({o.x * 0.12f, (o.y + 0.05f) * 0.12f, 1});
        mb.Lathe(o, d, {{0, 0.10f}, {0.03f, 0.19f}, {0.20f, 0.19f}, {0.21f, 0.165f}}, 36, silver, SM_METAL);
        mb.Lathe(Vector3Add(o, Vector3Scale(d, 0.212f)), d, {{0, 0.165f}, {0.003f, 0.125f}}, 36, white, SM_PAINT);
        mb.Disc(Vector3Add(o, Vector3Scale(d, 0.218f)), d, 0.125f, 32, {70, 70, 80, 255}, SM_METAL);
        mb.Lathe(Vector3Add(o, Vector3Add(Vector3Scale(d, 0.10f), {o.x > 0 ? 0.22f : -0.22f, 0, 0})), d, {{0, 0.03f}, {0.14f, 0.03f}, {0.16f, 0.02f}}, 14, grey, SM_METAL);   // 中和器
    }
}

// JUICE: 探査機の座標の -X（高利得アンテナ）が -Z、+Y（太陽電池の軸）が +X、+Z（観測装置の面）が +Y。太陽電池は 2.5 × 3.5 m が 10 枚、広げて 27 × 7.7 m、
// アンテナの直径 2.5 m、RIME のアンテナ 16 m、磁力計のブーム 10.6 m（観測装置の面から 141°）、ラングミュア・プローブの腕 3 m が 4 本（ESA の値と、NAIF の
// 座標の定義の向き）。箱の寸法と細かい部品の形・位置、プローブの腕の仰角は目安
const Vector3 JUICE_MGA_AT = {-1.62f, 1.05f, -0.55f};
inline void JuiceParts(ShipMeshBuilder& mb, int model) {
    const Color foil = {128, 130, 142, 255}, seam = {92, 94, 104, 255}, grey = {150, 153, 160, 255}, dark = {52, 54, 60, 255}, white = {236, 236, 232, 255},
                silver = {190, 192, 198, 255}, blk = {30, 30, 36, 255}, gold = {190, 146, 62, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1}, U = {0, 1, 0}, D = {0, -1, 0};
    if (model == PM_JUICE_WING) {                             // 十字に並ぶ 5 枚の翼 2 枚（+Y が受光面、軸は X）
        const float w = 3.5f, h = 7.7f / 3, x0 = 13.5f - 3 * w;
        for (int e = -1; e <= 1; e += 2) {
            mb.Lathe({1.22f * e, 0, 0}, {(float)e, 0, 0}, {{0, 0.15f}, {0.18f, 0.15f}, {0.20f, 0.08f}, {0.34f, 0.08f}}, 22, grey, SM_METAL);
            for (int k = -1; k <= 1; k += 2) {
                mb.Strut({1.54f * e, 0, 0}, {x0 * e, 0, 0.95f * k}, 0.045f, gold, SM_METAL);
                mb.Strut({2.3f * e, 0, 0.5f * k}, {x0 * e, 0, 0}, 0.02f, dark, SM_METAL);
            }
            mb.Strut({x0 * e, 0, -1.15f}, {x0 * e, 0, 1.15f}, 0.045f, gold, SM_METAL);
            auto pan = [&](float x, float z) {
                SolarPanel(mb, {x * e, 0, z}, {0, 0, h / 2 - 0.035f}, {w / 2 - 0.035f, 0, 0}, 18, 14, {30, 30, 42, 255}, {48, 48, 54, 255});
                for (int k = -1; k <= 1; k++) mb.Quad({x * e, 0.020f, z + 0.62f * k}, {w / 2 - 0.05f, 0, 0}, {0, 0, 0.012f}, {166, 92, 58, 255}, SM_PAINT);   // 赤茶色の配線
                for (int k = 0; k < 6; k++) mb.Box({(x - 1.2f + 0.48f * k) * e, 0.026f, z + (k % 2 ? 0.34f : -0.78f)}, {0.05f, 0.006f, 0.035f}, {196, 176, 140, 255}, SM_PAINT);
                for (int k = -1; k <= 1; k += 2) mb.Box({x * e, -0.03f, z + 0.7f * k}, {w / 2 - 0.06f, 0.018f, 0.03f}, dark, SM_METAL);
            };
            for (int k = 0; k < 3; k++) pan(x0 + w * (k + 0.5f), 0);
            for (int k = -1; k <= 1; k += 2) pan(x0 + w * 1.5f, h * k);
            for (int k = 1; k < 3; k++) for (float z : {-0.85f, 0.85f}) mb.Box({(x0 + w * k) * e, 0, z}, {0.055f, 0.026f, 0.06f}, gold, SM_METAL);
            for (int k = -1; k <= 1; k += 2) for (float q : {-1.15f, 1.15f}) mb.Box({(x0 + w * 1.5f + q) * e, 0, h / 2 * k}, {0.06f, 0.026f, 0.055f}, gold, SM_METAL);
        }
        return;
    }
    if (model == PM_JUICE_MGA) {                              // 中利得アンテナ（-Z を地球へ向けて回る。原点は首）
        mb.Dish({0, 0, -0.18f}, F, 0.27f, 0.09f, white, SM_PAINT);
        mb.Lathe({0, 0, 0.05f}, F, {{0, 0.07f}, {0.12f, 0.07f}, {0.15f, 0.04f}}, 18, grey, SM_METAL);
        mb.Lathe({0, 0, -0.29f}, F, {{0, 0.04f}, {0.02f, 0.045f}}, 16, white, SM_PAINT);
        for (int i = 0; i < 3; i++) mb.Strut({0.2f * cosf(2.094f * i), 0.2f * sinf(2.094f * i), -0.15f}, {0.03f * cosf(2.094f * i), 0.03f * sinf(2.094f * i), -0.29f}, 0.006f, white, SM_PAINT);
        return;
    }
    // 本体: 灰色の断熱材に包まれた箱
    const float hx = 1.20f, hy = 1.60f, hz = 1.10f;
    mb.Box({0, 0, 0}, {hx, hy, hz}, foil, SM_METAL);
    for (int a = -1; a <= 1; a += 2) {
        for (int b = -1; b <= 1; b += 2) {
            mb.Strut({hx * a, -hy, hz * b}, {hx * a, hy, hz * b}, 0.024f, seam, SM_METAL);
            mb.Strut({-hx, hy * a, hz * b}, {hx, hy * a, hz * b}, 0.020f, seam, SM_METAL);
            mb.Strut({hx * a, hy * b, -hz}, {hx * a, hy * b, hz}, 0.020f, seam, SM_METAL);
            mb.Box({hx * a, 0.95f * b, (hz + 0.02f) * 1}, {0.14f, 0.40f, 0.03f}, dark, SM_METAL);   // 太陽電池の板を留めていた台
        }
        for (int k = -2; k <= 2; k++) {
            mb.Strut({(hx + 0.003f) * a, 0.55f * k, -hz}, {(hx + 0.003f) * a, 0.55f * k, hz}, 0.009f, seam, SM_METAL);
            mb.Strut({0.42f * k, -hy, (hz + 0.003f) * a}, {0.42f * k, hy, (hz + 0.003f) * a}, 0.009f, seam, SM_METAL);
        }
        for (int i = 0; i < 6; i++) mb.Box({(hx + 0.02f) * a, -1.1f + 0.72f * (i / 2), i % 2 ? 0.55f : -0.55f}, {0.018f, 0.27f, 0.38f}, i % 5 ? silver : white, SM_PAINT);   // 放熱板
    }
    // 高利得アンテナ（内太陽系では日よけも兼ねる）、副反射鏡の支え、中利得アンテナの腕
    const float zd = -hz - 0.62f;
    mb.Lathe({0, 0.05f, -hz}, F, {{0, 0.42f}, {0.18f, 0.36f}}, 30, grey, SM_METAL);
    for (int i = 0; i < 6; i++) mb.Strut({0.75f * cosf(PI / 3 * i), 0.05f + 0.75f * sinf(PI / 3 * i), -hz}, {0.85f * cosf(PI / 3 * i), 0.05f + 0.85f * sinf(PI / 3 * i), zd + 0.20f}, 0.022f, grey, SM_METAL);
    mb.Dish({0, 0.05f, zd}, F, 1.25f, 0.40f, white, SM_PAINT);
    mb.Revolve(0, 0.05f, {{zd - 0.006f, 1.24f}, {zd - 0.016f, 1.262f}, {zd + 0.03f, 1.266f}, {zd + 0.028f, 1.235f}}, 64, silver, SM_METAL);
    mb.Lathe({0, 0.05f, zd + 0.39f}, F, {{0, 0.10f}, {0.24f, 0.06f}}, 20, grey, SM_METAL);
    mb.Lathe({0, 0.05f, zd - 0.42f}, F, {{0, 0.15f}, {0.03f, 0.17f}, {0.07f, 0.09f}}, 28, white, SM_PAINT);
    for (int i = 0; i < 4; i++) {
        const float g = PI / 2 * i + PI / 4;
        mb.Strut({0.95f * cosf(g), 0.05f + 0.95f * sinf(g), zd + 0.16f}, {0.13f * cosf(g), 0.05f + 0.13f * sinf(g), zd - 0.43f}, 0.015f, white, SM_PAINT);
    }
    mb.Lathe({-hx, 1.05f, -0.55f}, {-1, 0, 0}, {{0, 0.10f}, {0.08f, 0.10f}}, 18, silver, SM_METAL);
    mb.Tube({-hx, 1.05f, -0.55f}, JUICE_MGA_AT, 0.035f, 12, silver, SM_METAL);
    // 観測装置の面（+Y）: カメラ JANUS、分光計 MAJIS、レーザー高度計 GALA、サブミリ波の SWI、航法カメラ 2 台
    mb.Box({0.55f, hy + 0.16f, 0.45f}, {0.30f, 0.16f, 0.36f}, dark, SM_METAL);
    mb.Lathe({0.55f, hy + 0.30f, 0.45f}, U, {{0, 0.16f}, {0.24f, 0.18f}, {0.24f, 0.155f}, {0.04f, 0.15f}}, 28, silver, SM_METAL);
    mb.Disc({0.55f, hy + 0.36f, 0.45f}, U, 0.15f, 26, blk, SM_GLASS);
    mb.Box({-0.15f, hy + 0.17f, 0.55f}, {0.28f, 0.17f, 0.30f}, silver, SM_METAL);
    mb.OBox({-0.15f, hy + 0.40f, 0.72f}, {0.24f, 0, 0}, {0, 0.12f, 0.08f}, {0, -0.01f, 0.015f}, white, SM_PAINT);
    mb.Lathe({-0.75f, hy, 0.45f}, U, {{0, 0.17f}, {0.26f, 0.17f}, {0.26f, 0.15f}, {0.05f, 0.14f}}, 28, white, SM_PAINT);
    mb.Disc({-0.75f, hy + 0.08f, 0.45f}, U, 0.14f, 26, blk, SM_GLASS);
    mb.Box({-0.55f, hy + 0.14f, -0.45f}, {0.20f, 0.14f, 0.20f}, gold, SM_METAL);
    mb.Dish({-0.55f, hy + 0.42f, -0.45f}, Vector3Normalize({0, 1, -0.4f}), 0.15f, 0.05f, silver, SM_METAL);
    for (int k = 0; k < 2; k++) mb.Lathe({0.85f, hy, -0.15f - 0.30f * k}, U, {{0, 0.06f}, {0.12f, 0.06f}, {0.26f, 0.09f}, {0.26f, 0.075f}}, 18, silver, SM_METAL);
    mb.Box({0.10f, hy + 0.10f, -0.70f}, {0.34f, 0.10f, 0.22f}, silver, SM_METAL);
    mb.Box({hx + 0.13f, 1.15f, 0.55f}, {0.13f, 0.22f, 0.20f}, gold, SM_METAL);                    // 紫外線の分光計 UVS と、粒子の観測装置 PEP
    mb.Box({-hx - 0.12f, 1.20f, 0.60f}, {0.12f, 0.20f, 0.24f}, dark, SM_METAL);
    mb.Lathe({-hx - 0.22f, 1.20f, 0.60f}, {-1, 0, 0}, {{0, 0.10f}, {0.10f, 0.12f}}, 20, silver, SM_METAL);
    // RIME のアンテナ: 観測装置の面の上を、アンテナの軸と平行に両側へ 8 m ずつ（太さ 4 cm、継ぎ目つき）
    mb.Box({0.15f, hy + 0.14f, 0}, {0.09f, 0.14f, 0.09f}, silver, SM_METAL);
    mb.Tube({0.15f, hy + 0.30f, -8.0f}, {0.15f, hy + 0.30f, 8.0f}, 0.02f, 10, {206, 206, 204, 255}, SM_PAINT);
    for (int k = -1; k <= 1; k += 2) for (float z : {1.35f, 4.7f}) mb.Lathe({0.15f, hy + 0.30f, z * k}, A, {{-0.07f, 0.035f}, {0.07f, 0.035f}}, 14, dark, SM_METAL);
    // 磁力計のブーム: 下の後ろの角から、斜め下の後ろへ。途中と先に磁力計、電波のアンテナ 3 組（1 組 2.5 m）
    {
        const Vector3 a = {-0.75f, -1.35f, hz + 0.06f}, d = {0, -0.7771f, 0.6293f}, b = Vector3Add(a, Vector3Scale(d, 10.6f));
        mb.Box({-0.75f, -1.35f, hz + 0.05f}, {0.13f, 0.13f, 0.07f}, silver, SM_METAL);
        mb.Tube(a, b, 0.035f, 14, blk, SM_PAINT);
        for (float f : {0.34f, 0.67f}) mb.Lathe(VLerp(a, b, f), d, {{-0.10f, 0.06f}, {0.10f, 0.06f}}, 16, silver, SM_METAL);
        for (float f : {0.70f, 0.97f, 1.0f}) mb.Box(Vector3Add(VLerp(a, b, f), {0, 0.08f, 0.05f}), {0.07f, 0.07f, 0.07f}, gold, SM_METAL);
        const Vector3 c = VLerp(a, b, 0.86f), u = {1, 0, 0}, v = Vector3CrossProduct(d, u);
        mb.Box(c, {0.08f, 0.08f, 0.08f}, silver, SM_METAL);
        for (int i = 0; i < 3; i++) {
            const float g = PI / 3 * i;
            const Vector3 q = Vector3Normalize(Vector3Add(Vector3Add(Vector3Scale(u, cosf(g)), Vector3Scale(v, sinf(g))), Vector3Scale(d, i == 1 ? 0.5f : -0.3f)));
            mb.Tube(Vector3Subtract(c, Vector3Scale(q, 1.25f)), Vector3Add(c, Vector3Scale(q, 1.25f)), 0.008f, 6, silver, SM_METAL);
        }
    }
    // ラングミュア・プローブの腕 4 本（3 m）
    {
        const Vector3 o[4] = {{hx, 1.35f, 0.95f}, {-hx, 1.35f, -0.75f}, {-hx, -1.35f, -0.35f}, {hx, 1.35f, -0.95f}};
        const Vector3 n[4] = {{0.848f, 0.75f, 0.530f}, {-1, 1.0f, 0}, {-1, -1.0f, 0}, {0.743f, 0.75f, -0.669f}};
        for (int i = 0; i < 4; i++) {
            const Vector3 e = Vector3Add(o[i], Vector3Scale(Vector3Normalize(n[i]), 3.0f));
            mb.Box(o[i], {0.06f, 0.06f, 0.06f}, silver, SM_METAL);
            mb.Tube(o[i], e, 0.014f, 8, silver, SM_METAL);
            mb.Lathe(e, U, {{-0.05f, 0.012f}, {-0.035f, 0.035f}, {0, 0.05f}, {0.035f, 0.035f}, {0.05f, 0.012f}}, 16, gold, SM_METAL);
        }
    }
    // 下の面（-Y）: 主エンジン 425 N と、姿勢制御エンジン。恒星カメラ 3 台、低利得アンテナ 2 本
    mb.Lathe({0, -hy, 0}, D, {{0, 0.80f}, {0.10f, 0.80f}, {0.10f, 0.75f}, {0.01f, 0.75f}}, 48, silver, SM_METAL);
    mb.Lathe({0, -hy, 0}, D, {{0, 0.10f}, {0.14f, 0.07f}, {0.22f, 0.10f}, {0.42f, 0.22f}, {0.62f, 0.28f}, {0.62f, 0.265f}, {0.42f, 0.20f}, {0.22f, 0.05f}}, 32, {118, 112, 106, 255}, SM_NOZZLE);
    for (int a = -1; a <= 1; a += 2)
        for (int b = -1; b <= 1; b += 2) {
            ThrusterPod(mb, {1.08f * a, -hy - 0.05f, 0.98f * b}, 0.06f, {D, {(float)a, 0, 0}, {0, 0, (float)b}}, silver);
            ThrusterPod(mb, {1.10f * a, hy - 0.20f, (hz + 0.05f) * b}, 0.045f, {{(float)a, 0, 0}, {0, 0, (float)b}}, silver);
        }
    const Vector3 st[3] = {{-0.78f, -0.41f, 0.48f}, {-0.26f, 0.08f, 0.96f}, {0.85f, -0.37f, 0.37f}};
    for (int i = 0; i < 3; i++) {
        const Vector3 o = {i == 2 ? 0.75f : i ? -0.15f : -0.70f, -0.55f, hz};
        mb.Box(o, {0.12f, 0.12f, 0.06f}, silver, SM_METAL);
        mb.Lathe(o, st[i], {{0.05f, 0.07f}, {0.18f, 0.08f}, {0.40f, 0.14f}, {0.40f, 0.125f}, {0.2f, 0.06f}}, 22, dark, SM_PAINT);
    }
    for (int e = -1; e <= 1; e += 2) mb.Lathe({0.35f * e, 1.30f, hz * e}, {0, 0, (float)e}, {{0, 0.03f}, {0.12f, 0.03f}, {0.14f, 0.06f}, {0.18f, 0.05f}}, 16, white, SM_PAINT);
}

// エウロパ・クリッパー: 探査機の座標の -Y（高利得アンテナ）が -Z、+Z（観測装置の棚の側）が +Y、+X が -X。原点は太陽電池の軸。高さ 約 5 m、端から端まで 30.5 m、
// アンテナの直径 3.1 m、推進モジュールは高さ 3 m・直径 1.5 m、磁力計のブーム 8.5 m（NAIF の座標の定義の向き）。レーダー REASON のアンテナは
// 17.6 m が 2 本と 2.76 m が 4 本で、太陽電池の下の縁に付いて一緒に回る。配置は NAIF の図と NASA の画像から。細かい部品の形と位置は目安
inline void EuropaClipperParts(ShipMeshBuilder& mb, int model) {
    const Color foil = {158, 160, 170, 255}, seam = {116, 118, 128, 255}, grey = {150, 153, 160, 255}, dark = {46, 47, 54, 255}, white = {232, 232, 228, 255},
                silver = {194, 196, 202, 255}, blk = {28, 28, 34, 255}, copper = {168, 112, 70, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1}, U = {0, 1, 0}, D = {0, -1, 0};
    if (model == PM_EUROPA_CLIPPER_WING) {                    // 5 枚ずつの翼 2 枚（+Y が受光面、-Z が下の縁）と REASON のアンテナ
        const float x0 = 1.65f, w = (15.25f - x0) / 5, h = 2.05f;
        for (int e = -1; e <= 1; e += 2) {
            mb.Lathe({0.80f * e, 0, 0}, {(float)e, 0, 0}, {{0, 0.17f}, {0.20f, 0.17f}, {0.22f, 0.09f}, {0.34f, 0.09f}}, 24, grey, SM_METAL);
            for (int k = -1; k <= 1; k += 2) {
                mb.Strut({1.12f * e, 0, 0}, {x0 * e, 0, 1.55f * k}, 0.05f, dark, SM_METAL);
                mb.Strut({1.12f * e, 0, 0}, {x0 * e, 0, 0.55f * k}, 0.035f, dark, SM_METAL);
            }
            mb.Strut({x0 * e, 0, -h}, {x0 * e, 0, h}, 0.045f, dark, SM_METAL);
            for (int k = 0; k < 5; k++) {
                const float x = x0 + w * (k + 0.5f);
                SolarPanel(mb, {x * e, 0, 0}, {0, 0, h - 0.02f}, {w / 2 - 0.035f, 0, 0}, 26, 16, {30, 34, 60, 255}, {44, 44, 50, 255});
                for (int j = -1; j <= 1; j++) mb.Quad({x * e, 0.021f, 0.98f * j}, {w / 2 - 0.05f, 0, 0}, {0, 0, 0.018f}, {176, 178, 184, 255}, SM_PAINT);
                for (int j = 0; j < 8; j++) mb.Box({(x - 0.95f + 0.63f * (j % 4)) * e, 0.027f, j < 4 ? 1.45f : -0.50f}, {0.035f, 0.006f, 0.035f}, silver, SM_METAL);
                for (int j = -1; j <= 1; j += 2) mb.Box({x * e, -0.035f, 1.2f * j}, {w / 2 - 0.08f, 0.022f, 0.035f}, dark, SM_METAL);
                if (k) for (float z : {-1.5f, 0.0f, 1.5f}) mb.Box({(x0 + w * k) * e, 0, z}, {0.055f, 0.03f, 0.07f}, grey, SM_METAL);
            }
            const float xh = x0 + w * 2.5f;                    // HF: 板と直角に、両側へ 8.8 m ずつ
            mb.Box({xh * e, 0, -h - 0.12f}, {0.14f, 0.12f, 0.12f}, silver, SM_METAL);
            mb.Tube({xh * e, -8.8f, -h - 0.18f}, {xh * e, 8.8f, -h - 0.18f}, 0.020f, 10, copper, SM_METAL);
            for (float x : {x0 + w * 0.5f, x0 + w * 1.5f}) {   // VHF: 2 本の平行な棒（2.76 m）
                mb.Box({x * e, 0, -h - 0.10f}, {0.08f, 0.08f, 0.10f}, silver, SM_METAL);
                for (int k = -1; k <= 1; k += 2) mb.Tube({(x + 0.09f * k) * e, -1.38f, -h - 0.18f}, {(x + 0.09f * k) * e, 1.38f, -h - 0.18f}, 0.014f, 8, copper, SM_METAL);
                for (float y : {-1.38f, 1.38f}) mb.Strut({(x - 0.09f) * e, y, -h - 0.18f}, {(x + 0.09f) * e, y, -h - 0.18f}, 0.012f, copper, SM_METAL);
            }
        }
        return;
    }
    // 推進モジュール（円筒）と、その上の電子機器の金庫・観測装置の棚
    mb.Lathe({0, -2.0f, 0}, U, {{0, 0.70f}, {0.10f, 0.75f}, {2.95f, 0.75f}, {3.05f, 0.80f}}, 44, foil, SM_METAL);
    for (int i = 0; i < 12; i++) mb.Strut({0.755f * cosf(PI / 6 * i), -1.9f, 0.755f * sinf(PI / 6 * i)}, {0.755f * cosf(PI / 6 * i), 0.95f, 0.755f * sinf(PI / 6 * i)}, 0.010f, seam, SM_METAL);
    for (float y : {-1.2f, -0.2f, 0.7f}) mb.Lathe({0, y, 0}, U, {{-0.02f, 0.765f}, {0.02f, 0.765f}}, 44, seam, SM_METAL);
    for (int i = 0; i < 5; i++) mb.Strut({0.56f * cosf(1.257f * i + 0.6f), -1.85f, 0.80f + 0.05f * i}, {0.50f * cosf(1.257f * i + 0.6f), 0.85f, 0.80f + 0.04f * i}, 0.022f, copper, SM_METAL);   // 熱を運ぶ管
    mb.Box({0, 1.62f, 0.05f}, {0.80f, 0.56f, 0.72f}, foil, SM_METAL);
    for (int a = -1; a <= 1; a += 2)
        for (int b = -1; b <= 1; b += 2) {
            mb.Strut({0.80f * a, 1.62f + 0.56f * b, -0.67f}, {0.80f * a, 1.62f + 0.56f * b, 0.77f}, 0.02f, seam, SM_METAL);
            mb.Strut({0.80f * a, 1.06f, 0.05f + 0.72f * b}, {0.80f * a, 2.18f, 0.05f + 0.72f * b}, 0.02f, seam, SM_METAL);
        }
    mb.Box({0.81f, 1.62f, 0.10f}, {0.012f, 0.14f, 0.09f}, copper, SM_METAL);                       // 金庫のふたの、詩を刻んだタンタルの板
    // 高利得アンテナ: 銀色の膜で覆った皿（内太陽系では日よけも兼ねる）
    {
        const float zd = -1.45f;
        const int N = 96;
        std::vector<std::vector<Vector3>> P;
        std::vector<std::vector<Color>> C;
        for (int r = 0; r <= 8; r++) {
            std::vector<Vector3> row;
            std::vector<Color> cr;
            for (int i = 0; i < N; i++) {
                const float g = 2 * PI * i / N, f = r / 8.0f, rad = 0.16f + (1.55f - 0.16f) * f, fold = (i % 4 < 2 ? 0.012f : -0.012f) * sinf(PI * f);
                row.push_back({rad * cosf(g), rad * sinf(g), zd - 0.20f * (1 - f) + fold});
                const unsigned char s = (unsigned char)(i % 4 < 2 ? 190 : 176);
                cr.push_back({s, s, (unsigned char)(s + 6), 255});
            }
            P.push_back(row); C.push_back(cr);
        }
        mb.Grid(P, true, C, SM_PAINT);
        mb.Dish({0, 0, zd + 0.02f}, F, 1.55f, 0.48f, grey, SM_PAINT);
        mb.Revolve(0, 0, {{zd - 0.01f, 1.535f}, {zd - 0.02f, 1.56f}, {zd + 0.05f, 1.565f}, {zd + 0.045f, 1.53f}}, 72, silver, SM_METAL);
        mb.Lathe({0, 0, zd - 0.19f}, F, {{0, 0.17f}, {0.05f, 0.15f}, {0.06f, 0.06f}}, 28, white, SM_PAINT);
        for (int i = 0; i < 8; i++) mb.Strut({1.10f * cosf(PI / 4 * i + 0.39f), 1.10f * sinf(PI / 4 * i + 0.39f), zd + 0.27f}, {0.60f * cosf(PI / 4 * i + 0.39f), 0.95f * sinf(PI / 4 * i + 0.39f), -0.45f}, 0.028f, dark, SM_METAL);
    }
    // 観測装置の棚（+Z の側、衛星へ向く面）: 狭角・広角カメラ、赤外の E-THEMIS と MISE、紫外の UVS。上の端に質量分析計 MASPEX と塵の SUDA
    mb.Box({0, 1.55f, 0.95f}, {0.72f, 0.95f, 0.08f}, silver, SM_METAL);
    mb.Lathe({-0.35f, 0.95f, 1.02f}, A, {{0, 0.20f}, {0.40f, 0.20f}, {0.40f, 0.18f}, {0.06f, 0.17f}}, 32, white, SM_PAINT);
    mb.Disc({-0.35f, 0.95f, 1.10f}, A, 0.17f, 30, blk, SM_GLASS);
    mb.Lathe({0.40f, 2.10f, 1.02f}, A, {{0, 0.09f}, {0.16f, 0.09f}, {0.16f, 0.075f}, {0.03f, 0.07f}}, 24, dark, SM_PAINT);
    mb.Disc({0.40f, 2.10f, 1.06f}, A, 0.07f, 22, blk, SM_GLASS);
    mb.Box({0.32f, 1.55f, 1.17f}, {0.20f, 0.18f, 0.15f}, foil, SM_METAL);
    mb.Lathe({0.32f, 1.55f, 1.32f}, A, {{0, 0.11f}, {0.12f, 0.11f}, {0.12f, 0.095f}, {0.02f, 0.09f}}, 24, silver, SM_METAL);
    mb.Box({-0.30f, 1.62f, 1.18f}, {0.24f, 0.20f, 0.16f}, foil, SM_METAL);
    mb.OBox({-0.30f, 1.86f, 1.22f}, {0.24f, 0, 0}, {0, 0.10f, 0.09f}, {0, -0.01f, 0.012f}, white, SM_PAINT);
    mb.Box({-0.30f, 2.25f, 1.12f}, {0.14f, 0.16f, 0.10f}, dark, SM_METAL);
    mb.Lathe({-0.30f, 2.25f, 1.22f}, A, {{0, 0.06f}, {0.14f, 0.06f}, {0.14f, 0.05f}}, 18, silver, SM_METAL);
    mb.Box({0.30f, 2.36f, 0.25f}, {0.28f, 0.18f, 0.30f}, foil, SM_METAL);
    mb.Lathe({0.30f, 2.54f, 0.25f}, U, {{0, 0.12f}, {0.22f, 0.08f}, {0.26f, 0.10f}}, 24, silver, SM_METAL);
    mb.Lathe({-0.35f, 2.18f, 0.05f}, U, {{0, 0.16f}, {0.10f, 0.16f}, {0.12f, 0.20f}, {0.52f, 0.20f}, {0.52f, 0.18f}, {0.16f, 0.17f}}, 30, silver, SM_METAL);
    mb.Box({0, -0.55f, 0.90f}, {0.62f, 1.05f, 0.03f}, white, SM_PAINT);                            // 熱を逃がす放熱板とよろい戸
    for (int k = 0; k < 14; k++) mb.Box({0, -1.52f + 0.15f * k, 0.94f}, {0.60f, 0.052f, 0.010f}, silver, SM_METAL);
    // プラズマの観測装置 PIMS（上と下）、恒星カメラ、低利得・ファンビーム・中利得アンテナ
    for (int e = -1; e <= 1; e += 2) {
        const Vector3 o = e > 0 ? Vector3{0.35f, 2.30f, -0.72f} : Vector3{-0.35f, -1.95f, 0.88f};
        mb.Box(o, {0.12f, 0.14f, 0.12f}, foil, SM_METAL);
        mb.Lathe(Vector3Add(o, {0, 0.12f * e, 0}), {0, (float)e, 0}, {{0, 0.10f}, {0.10f, 0.10f}, {0.12f, 0.07f}}, 22, silver, SM_METAL);
        mb.Lathe(Vector3Add(o, {0, 0, -0.10f * e}), {0, 0, (float)-e}, {{0, 0.10f}, {0.10f, 0.10f}, {0.12f, 0.07f}}, 22, silver, SM_METAL);
        mb.Lathe({0.62f * e, 1.75f, -0.62f}, Vector3Normalize({0.6f * e, 0.5f, -0.5f}), {{0, 0.07f}, {0.14f, 0.07f}, {0.34f, 0.12f}, {0.34f, 0.105f}}, 20, white, SM_PAINT);
        mb.Lathe({0.55f * e, -1.75f, 0.70f * e}, {0, 0, (float)e}, {{0, 0.03f}, {0.12f, 0.03f}, {0.14f, 0.065f}, {0.18f, 0.055f}}, 16, white, SM_PAINT);
        mb.Box({0.70f, 1.95f, -0.72f + 0.30f * (e > 0)}, {0.05f, 0.10f, 0.06f}, white, SM_PAINT);
    }
    // 推進: 下の輪に 4 組に分けた 27.5 N のエンジン 24 基
    mb.Lathe({0, -2.0f, 0}, D, {{0, 0.78f}, {0.10f, 0.78f}, {0.10f, 0.72f}, {0.01f, 0.72f}}, 48, silver, SM_METAL);
    for (int i = 0; i < 4; i++) {
        const float g = PI / 2 * i + PI / 4;
        const Vector3 n = {cosf(g), 0, sinf(g)}, s = {-sinf(g), 0, cosf(g)}, c = Vector3Add(Vector3Scale(n, 0.92f), {0, -1.92f, 0});
        mb.OBox(c, Vector3Scale(n, 0.12f), {0, 0.09f, 0}, Vector3Scale(s, 0.28f), foil, SM_METAL);
        for (int k = 0; k < 6; k++) {
            const bool down = k < 4;
            const Vector3 o = Vector3Add(Vector3Add(c, Vector3Scale(s, down ? -0.21f + 0.14f * k : (k == 4 ? -0.24f : 0.24f))), down ? Vector3{0, -0.09f, 0} : Vector3Scale(n, 0.10f));
            mb.Lathe(o, down ? D : Vector3Normalize(Vector3Add(n, Vector3Scale(s, k == 4 ? -0.8f : 0.8f))), {{0, 0.022f}, {0.05f, 0.024f}, {0.15f, 0.055f}, {0.15f, 0.050f}, {0.05f, 0.015f}}, 16, {126, 120, 114, 255}, SM_NOZZLE);
        }
    }
    // 磁力計のブーム: 推進モジュールの下から、アンテナの側へ斜め下に 8.5 m
    {
        const Vector3 a = {0, -1.75f, -0.72f}, d = {0, -0.342f, -0.940f}, b = Vector3Add(a, Vector3Scale(d, 8.5f));
        mb.Lathe(Vector3Add(a, Vector3Scale(d, 0.02f)), d, {{0, 0.20f}, {0.45f, 0.20f}}, 28, silver, SM_METAL);
        MastBoom(mb, Vector3Add(a, Vector3Scale(d, 0.45f)), b, 0.13f, 34, 0.011f, {70, 72, 82, 255});
        for (float f : {0.42f, 0.70f, 1.0f}) mb.Lathe(Vector3Add(VLerp(a, b, f), {0, 0.02f, 0}), d, {{-0.07f, 0.10f}, {0.07f, 0.10f}}, 20, white, SM_PAINT);
    }
}

// ヘラ: 探査機の座標の +X（高利得アンテナ）が -Z、+Z（小惑星へ向ける観測装置の面）が +Y、+Y（太陽電池の軸）が -X。本体は一辺約 1.6 m（高さ 1.7 m）、端から端まで
// 11.5 m、太陽電池は 3 枚ずつで合わせて 14 m²、アンテナの直径 1.13 m（ESA の Media Kit）。配置は Media Kit と設計の図から。細かい部品は目安
inline void HeraParts(ShipMeshBuilder& mb, int model) {
    const Color foil = {66, 66, 74, 255}, seam = {104, 106, 114, 255}, grey = {150, 153, 160, 255}, dark = {48, 50, 56, 255}, white = {232, 232, 228, 255},
                silver = {192, 194, 200, 255}, blk = {28, 28, 34, 255}, gold = {200, 154, 58, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1}, U = {0, 1, 0}, D = {0, -1, 0};
    if (model == PM_HERA_WING) {
        const float w = 1.35f, h = 1.73f / 2, x0 = 5.75f - 3 * w;
        for (int e = -1; e <= 1; e += 2) {
            mb.Lathe({0.80f * e, 0, 0}, {(float)e, 0, 0}, {{0, 0.10f}, {0.12f, 0.10f}, {0.14f, 0.06f}, {0.24f, 0.06f}}, 20, grey, SM_METAL);
            for (int k = -1; k <= 1; k += 2) {
                mb.OBox({(1.02f + x0) / 2 * e, 0, 0.30f * k}, {(x0 - 1.02f) / 2 * e, 0, 0.28f * k}, {0, 0.018f, 0}, {-0.028f * k, 0, 0.040f}, grey, SM_METAL);
                mb.Box({x0 * e, 0, 0.60f * k}, {0.05f, 0.026f, 0.08f}, silver, SM_METAL);
            }
            for (int k = 0; k < 3; k++) {
                const float x = x0 + w * (k + 0.5f);
                SolarPanel(mb, {x * e, 0, 0}, {0, 0, h}, {w / 2 - 0.02f, 0, 0}, 14, 10, {36, 40, 78, 255}, {50, 50, 56, 255});
                for (int j = 0; j < 4; j++) mb.Lathe({(x + (j % 2 ? 0.34f : -0.34f)) * e, 0.012f, j / 2 ? 0.5f : -0.5f}, U, {{0, 0.045f}, {0.014f, 0.045f}}, 14, silver, SM_METAL);
                if (k) for (float z : {-0.55f, 0.55f}) mb.Box({(x0 + w * k) * e, 0, z}, {0.045f, 0.024f, 0.05f}, silver, SM_METAL);
            }
        }
        return;
    }
    const float hx = 0.80f, hy = 0.85f, hz = 0.80f;
    mb.Box({0, 0, 0}, {hx, hy, hz}, foil, SM_METAL);
    for (int a = -1; a <= 1; a += 2) {
        for (int b = -1; b <= 1; b += 2) {
            mb.Strut({hx * a, -hy, hz * b}, {hx * a, hy, hz * b}, 0.020f, silver, SM_METAL);
            mb.Strut({-hx, hy * a, hz * b}, {hx, hy * a, hz * b}, 0.018f, silver, SM_METAL);
            mb.Strut({hx * a, hy * b, -hz}, {hx * a, hy * b, hz}, 0.018f, silver, SM_METAL);
        }
        for (int k = -1; k <= 1; k++) {
            mb.Strut({0.40f * k, -hy, (hz + 0.003f) * a}, {0.40f * k, hy, (hz + 0.003f) * a}, 0.008f, seam, SM_METAL);
            mb.Strut({-hx, 0.42f * k, (hz + 0.003f) * a}, {hx, 0.42f * k, (hz + 0.003f) * a}, 0.008f, seam, SM_METAL);
        }
        mb.Box({(hx + 0.012f) * a, 0.42f, 0}, {0.012f, 0.28f, 0.60f}, white, SM_PAINT);             // 放熱板
        mb.Box({(hx + 0.012f) * a, -0.48f, 0}, {0.012f, 0.24f, 0.60f}, silver, SM_METAL);
    }
    // 高利得アンテナ
    {
        const float yh = -0.12f, zd = -hz - 0.34f;
        mb.Lathe({0, yh, -hz}, F, {{0, 0.22f}, {0.16f, 0.17f}}, 26, grey, SM_METAL);
        mb.Dish({0, yh, zd}, F, 0.565f, 0.17f, white, SM_PAINT);
        mb.Revolve(0, yh, {{zd - 0.004f, 0.558f}, {zd - 0.010f, 0.573f}, {zd + 0.02f, 0.576f}, {zd + 0.018f, 0.555f}}, 52, silver, SM_METAL);
        mb.Lathe({0, yh, zd + 0.17f}, F, {{0, 0.05f}, {0.12f, 0.03f}}, 16, grey, SM_METAL);
        mb.Lathe({0, yh, zd - 0.21f}, F, {{0, 0.07f}, {0.02f, 0.08f}, {0.04f, 0.04f}}, 22, dark, SM_METAL);
        for (int i = 0; i < 3; i++) {
            const float g = 2.094f * i + PI / 2;
            mb.Strut({0.42f * cosf(g), yh + 0.42f * sinf(g), zd + 0.08f}, {0.06f * cosf(g), yh + 0.06f * sinf(g), zd - 0.22f}, 0.010f, white, SM_PAINT);
        }
    }
    // 観測装置の面（+Y）: カメラ AFC 2 台、赤外の TIRI、分光の HyperScout-H、レーザー高度計 PALT、監視カメラ、小型衛星ユウェンタスとミラニの放出箱
    mb.Box({0, hy + 0.012f, 0}, {hx - 0.03f, 0.012f, hz - 0.03f}, gold, SM_METAL);
    for (float x : {0.50f, -0.16f}) {
        mb.Box({x, hy + 0.10f, 0.60f}, {0.09f, 0.08f, 0.09f}, silver, SM_METAL);
        mb.Lathe({x, hy + 0.17f, 0.60f}, U, {{0, 0.06f}, {0.08f, 0.06f}, {0.20f, 0.10f}, {0.20f, 0.088f}, {0.08f, 0.05f}}, 24, dark, SM_PAINT);
    }
    mb.Box({0.18f, hy + 0.14f, 0.58f}, {0.11f, 0.12f, 0.14f}, silver, SM_METAL);
    mb.Lathe({0.18f, hy + 0.26f, 0.58f}, U, {{0, 0.07f}, {0.07f, 0.07f}, {0.07f, 0.055f}, {0.01f, 0.05f}}, 22, white, SM_PAINT);
    mb.Box({0.58f, hy + 0.12f, 0.18f}, {0.08f, 0.10f, 0.12f}, grey, SM_METAL);
    mb.Lathe({0.58f, hy + 0.22f, 0.18f}, U, {{0, 0.05f}, {0.05f, 0.05f}, {0.05f, 0.04f}}, 18, dark, SM_PAINT);
    for (int k = 0; k < 2; k++) {
        const Vector3 o = k ? Vector3{-0.52f, hy + 0.17f, 0.45f} : Vector3{0.45f, hy + 0.17f, -0.20f};
        mb.Box(o, {0.13f, 0.15f, 0.19f}, silver, SM_METAL);
        for (int e = -1; e <= 1; e += 2) mb.Box(Vector3Add(o, {0.135f * e, 0, 0}), {0.006f, 0.12f, 0.15f}, {34, 60, 44, 255}, SM_PAINT);
        mb.Box(Vector3Add(o, {0, 0.156f, 0}), {0.11f, 0.008f, 0.17f}, k ? Color{34, 60, 44, 255} : gold, SM_METAL);
    }
    mb.Lathe({-0.05f, hy, -0.12f}, U, {{0, 0.085f}, {0.34f, 0.085f}, {0.34f, 0.072f}, {0.04f, 0.07f}}, 24, white, SM_PAINT);
    mb.Box({-0.55f, hy + 0.10f, -0.45f}, {0.045f, 0.08f, 0.045f}, dark, SM_METAL);
    mb.Lathe({0.10f, hy, -0.60f}, U, {{0, 0.03f}, {0.16f, 0.03f}, {0.18f, 0.06f}, {0.23f, 0.05f}}, 16, white, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) mb.Lathe({0.30f * e, hy - 0.05f, hz}, Vector3Normalize({0.4f * e, 0.45f, 1}), {{0, 0.06f}, {0.12f, 0.06f}, {0.28f, 0.11f}, {0.28f, 0.10f}}, 20, silver, SM_METAL);   // 恒星カメラ
    // 下の面（-Y）: ロケットとつなぐ輪と、中の円に並ぶ 10 N のエンジン 6 基、角の姿勢制御エンジン 16 基、低利得アンテナ
    mb.Lathe({0, -hy, 0}, D, {{0, 0.60f}, {0.10f, 0.60f}, {0.10f, 0.565f}, {0.01f, 0.565f}}, 48, silver, SM_METAL);
    mb.Lathe({0, -hy, 0}, D, {{0, 0.55f}, {0.012f, 0.55f}}, 44, gold, SM_METAL);
    for (int i = 0; i < 6; i++) mb.Lathe({0.42f * cosf(PI / 3 * i), -hy, 0.42f * sinf(PI / 3 * i)}, D, {{0, 0.03f}, {0.06f, 0.02f}, {0.17f, 0.055f}, {0.17f, 0.050f}, {0.07f, 0.012f}}, 18, {126, 120, 114, 255}, SM_NOZZLE);
    for (int a = -1; a <= 1; a += 2)
        for (int b = -1; b <= 1; b += 2)
            for (int c = -1; c <= 1; c += 2) ThrusterPod(mb, {(hx + 0.03f) * a, 0.74f * c, (hz - 0.06f) * b}, 0.040f, {{(float)a, 0, 0}, {0, (float)c, 0}}, silver);
    mb.Lathe({0.62f, -hy, -0.62f}, D, {{0, 0.03f}, {0.10f, 0.03f}, {0.12f, 0.06f}, {0.17f, 0.05f}}, 16, white, SM_PAINT);
    (void)A;
}
// NEAR シューメーカー: -Z が高利得アンテナと太陽電池の側、+Z が下の板、+Y が観測装置の向き。差し渡し 1.7 m の八角柱、直径 1.5 m の固定の
// アンテナ（磁力計はその給電部の上）、1.83 × 1.22 m の太陽電池 4 枚（NASA / APL の値）。配置は APL の図から。細かい部品の形と位置は目安
inline void NearParts(ShipMeshBuilder& mb) {
    const Color gold = {204, 160, 70, 255}, gold2 = {174, 132, 54, 255}, white = {230, 230, 226, 255}, grey = {152, 155, 162, 255}, dark = {48, 50, 56, 255},
                silver = {194, 196, 202, 255}, blk = {28, 28, 34, 255}, cell = {28, 40, 92, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1}, U = {0, 1, 0}, D = {0, -1, 0};
    auto oct = [](float r) {
        std::vector<Vector2> p;
        for (int i = 0; i < 8; i++) p.push_back({r / cosf(PI / 8) * cosf(PI / 4 * i + PI / 8), r / cosf(PI / 8) * sinf(PI / 4 * i + PI / 8)});
        return p;
    };
    const float R = 0.80f, H = 0.78f;
    mb.Extrude(oct(R), -H, H, gold, SM_METAL);
    for (float z : {-H, H}) mb.Extrude(oct(0.87f), z - 0.025f, z + 0.025f, silver, SM_METAL);          // 上下の板
    for (int i = 0; i < 8; i++) {
        const float g = PI / 4 * i, h = g + PI / 8, rc = R / cosf(PI / 8) + 0.004f;
        mb.Strut({rc * cosf(h), rc * sinf(h), -H}, {rc * cosf(h), rc * sinf(h), H}, 0.012f, gold2, SM_METAL);
        const Vector3 n = {cosf(g), sinf(g), 0}, s = {-sinf(g), cosf(g), 0};
        for (float z : {-0.26f, 0.26f}) mb.OBox(Vector3Add(Vector3Scale(n, R + 0.002f), {0, 0, z}), Vector3Scale(n, 0.004f), Vector3Scale(s, 0.32f), {0, 0, 0.006f}, gold2, SM_METAL);
        if (i % 2) mb.OBox(Vector3Add(Vector3Scale(n, R + 0.006f), {0, 0, 0}), Vector3Scale(n, 0.006f), Vector3Scale(s, 0.24f), {0, 0, 0.20f}, white, SM_PAINT);   // 放熱板
    }
    // 高利得アンテナ、3 本の支えと、その先の磁力計
    const float zd = -H - 0.30f;
    mb.Lathe({0, 0, -H}, F, {{0, 0.52f}, {0.03f, 0.52f}, {0.055f, 0.30f}}, 40, gold, SM_METAL);
    mb.Dish({0, 0, zd}, F, 0.75f, 0.24f, white, SM_PAINT);
    mb.Revolve(0, 0, {{zd - 0.004f, 0.742f}, {zd - 0.012f, 0.758f}, {zd + 0.025f, 0.762f}, {zd + 0.02f, 0.738f}}, 60, silver, SM_METAL);
    for (int i = 0; i < 3; i++) {
        const float g = 2.094f * i + PI / 2;
        mb.Strut({0.60f * cosf(g), 0.60f * sinf(g), zd + 0.07f}, {0.05f * cosf(g), 0.05f * sinf(g), zd - 0.52f}, 0.013f, white, SM_PAINT);
    }
    mb.Lathe({0, 0, zd - 0.46f}, F, {{0, 0.10f}, {0.03f, 0.11f}, {0.07f, 0.06f}, {0.10f, 0.06f}}, 26, grey, SM_METAL);
    mb.Lathe({0, 0, zd - 0.56f}, F, {{0, 0.045f}, {0.14f, 0.045f}, {0.17f, 0.02f}}, 18, gold, SM_METAL);
    // 太陽電池 4 枚: 風車のように、軸を少しずらして付く
    for (int i = 0; i < 4; i++) {
        const float g = PI / 2 * i + PI / 4;
        const Vector3 o = {cosf(g), sinf(g), 0}, s = {-sinf(g), cosf(g), 0};
        auto at = [&](float r, float w, float z) { return Vector3Add(Vector3Add(Vector3Scale(o, r), Vector3Scale(s, w)), {0, 0, z}); };
        const float zp = -H - 0.10f, r0 = 1.10f, w0 = 0.16f;
        SolarPanel(mb, at(r0 + 0.915f, w0, zp), Vector3Scale(s, 0.61f), Vector3Scale(o, 0.915f), 12, 18, cell, {190, 192, 196, 255});
        for (int e = -1; e <= 1; e += 2) {
            mb.Strut(at(0.84f, w0 + 0.30f * e, -H), at(r0 + 0.05f, w0 + 0.42f * e, zp + 0.01f), 0.022f, silver, SM_METAL);
            mb.OBox(at(0.84f, w0 + 0.30f * e, -H - 0.04f), Vector3Scale(o, 0.04f), Vector3Scale(s, 0.05f), {0, 0, 0.035f}, dark, SM_METAL);
            mb.OBox(at(r0 + 0.03f, w0 + 0.42f * e, zp + 0.02f), Vector3Scale(o, 0.05f), Vector3Scale(s, 0.04f), {0, 0, 0.025f}, silver, SM_METAL);
        }
        mb.Lathe(at(r0 + 1.80f, w0, zp - 0.01f), F, {{0, 0.03f}, {0.05f, 0.03f}}, 14, gold, SM_METAL);  // 先の太陽センサー
    }
    mb.Box({-0.62f, 0.30f, -H - 0.07f}, {0.07f, 0.06f, 0.05f}, gold, SM_METAL);                         // 太陽の X 線を測る装置
    for (int e = -1; e <= 1; e += 2) mb.Lathe({0.72f * e, -0.28f, -H - 0.02f}, F, {{0, 0.05f}, {0.07f, 0.05f}, {0.12f, 0.02f}}, 16, white, SM_PAINT);
    // 主エンジン 450 N（横の面）
    mb.Lathe({0, -R + 0.02f, 0}, D, {{0, 0.30f}, {0.04f, 0.30f}, {0.05f, 0.24f}}, 36, silver, SM_METAL);
    mb.Lathe({0, -R - 0.03f, 0}, D, {{0, 0.06f}, {0.05f, 0.045f}, {0.16f, 0.13f}, {0.34f, 0.19f}, {0.34f, 0.18f}, {0.12f, 0.06f}}, 36, {92, 88, 86, 255}, SM_NOZZLE);
    // 下の板の観測装置（どれも +Y を見る）: カメラ MSI、赤外分光計 NIS、レーザー高度計 NLR、X 線・ガンマ線分光計 XGRS
    const float zb = H + 0.025f;
    mb.Lathe({0, 0, zb}, A, {{0, 0.47f}, {0.16f, 0.47f}, {0.16f, 0.44f}, {0.01f, 0.44f}}, 48, silver, SM_METAL);   // ロケットとつなぐ輪
    mb.Lathe({0, 0, zb}, A, {{0, 0.43f}, {0.012f, 0.43f}}, 40, gold, SM_METAL);
    mb.Box({0.34f, 0.58f, zb + 0.10f}, {0.09f, 0.14f, 0.10f}, dark, SM_METAL);
    mb.Lathe({0.34f, 0.70f, zb + 0.10f}, U, {{0, 0.065f}, {0.16f, 0.075f}, {0.16f, 0.062f}, {0.03f, 0.055f}}, 24, blk, SM_PAINT);
    mb.Box({0.04f, 0.62f, zb + 0.10f}, {0.11f, 0.11f, 0.10f}, grey, SM_METAL);
    mb.Box({0.04f, 0.74f, zb + 0.10f}, {0.05f, 0.02f, 0.06f}, blk, SM_PAINT);
    mb.Box({-0.26f, 0.62f, zb + 0.09f}, {0.09f, 0.11f, 0.09f}, gold, SM_METAL);
    mb.Lathe({-0.26f, 0.72f, zb + 0.09f}, U, {{0, 0.05f}, {0.07f, 0.05f}, {0.07f, 0.04f}, {0.01f, 0.035f}}, 20, silver, SM_METAL);
    mb.Box({-0.60f, 0.30f, zb + 0.10f}, {0.11f, 0.12f, 0.10f}, dark, SM_METAL);
    for (int k = 0; k < 3; k++) mb.Lathe({-0.67f + 0.07f * k, 0.41f, zb + 0.12f}, U, {{0, 0.03f}, {0.07f, 0.03f}}, 12, silver, SM_METAL);
    mb.Lathe({-0.62f, -0.10f, zb}, A, {{0, 0.09f}, {0.26f, 0.09f}, {0.30f, 0.05f}}, 24, white, SM_PAINT);
    mb.Lathe({0.60f, -0.45f, zb + 0.08f}, D, {{0, 0.07f}, {0.12f, 0.07f}, {0.28f, 0.11f}, {0.28f, 0.10f}}, 24, dark, SM_PAINT);   // 恒星カメラ（反対向き）
    mb.Box({0.64f, 0.12f, zb + 0.07f}, {0.10f, 0.16f, 0.07f}, gold, SM_METAL);
    // 姿勢制御エンジン
    for (int i = 0; i < 4; i++) {
        const float g = PI / 2 * i + PI / 4;
        ThrusterPod(mb, {0.90f * cosf(g), 0.90f * sinf(g), H}, 0.036f, {{cosf(g), sinf(g), 0}, {0, 0, 1}}, silver);
        ThrusterPod(mb, {0.90f * cosf(g), 0.90f * sinf(g), -H + 0.03f}, 0.028f, {{cosf(g), sinf(g), 0}}, silver);
    }
}
// スターダスト: -Z が高利得アンテナと太陽電池の側、+Y が塵の盾の側、-Y が試料回収カプセルの側。本体は 1.7 × 0.66 × 0.66 m、直径 0.6 m の
// アンテナ、本体と平行に並ぶ端から端まで 4.8 m・合わせて 6.6 m2 の太陽電池 2 枚、直径 0.8 m・高さ 0.5 m のカプセル（NASA / JPL の値）。
// 配置は NAIF の座標の定義の図と組み立ての写真から。細かい部品の形と位置は目安
inline void StardustParts(ShipMeshBuilder& mb, int model) {
    const Color gold = {206, 160, 66, 255}, gold2 = {172, 126, 48, 255}, white = {232, 232, 228, 255}, grey = {152, 155, 162, 255}, dark = {46, 48, 54, 255},
                silver = {194, 196, 202, 255}, blk = {28, 28, 34, 255}, cell = {26, 34, 78, 255}, nex = {186, 132, 74, 255}, shell = {150, 96, 58, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1}, U = {0, 1, 0}, D = {0, -1, 0};
    if (model == PM_STARDUST_CAPSULE || model == PM_STARDUST_OPEN) {
        const float yb = -0.90f;
        mb.Lathe({0, yb, 0}, D, {{0, 0.28f}, {0.17f, 0.405f}, {0.19f, 0.405f}}, 44, shell, SM_PAINT);       // 背面カバー
        auto shield = [&](Vector3 o, Vector3 d) { mb.Lathe(o, d, {{0, 0.405f}, {0.03f, 0.405f}, {0.20f, 0.20f}, {0.27f, 0.10f}, {0.295f, 0.03f}}, 44, white, SM_PAINT); };
        if (model == PM_STARDUST_CAPSULE) shield({0, yb - 0.195f, 0}, D);
        else {                                                                                              // 開いた形: 前面シールドが下へ開き、採集器が上へ出る
            shield({0, yb - 0.60f, 0.42f}, A);
            mb.Lathe({0, yb - 0.60f, 0.42f}, F, {{0, 0.36f}, {0.03f, 0.36f}}, 40, silver, SM_METAL);
            for (int e = -1; e <= 1; e += 2) mb.Strut({0.16f * e, yb - 0.17f, 0.36f}, {0.16f * e, yb - 0.32f, 0.42f}, 0.02f, grey, SM_METAL);
            mb.Lathe({0, yb - 0.19f, 0}, D, {{0, 0.36f}, {0.012f, 0.36f}}, 40, silver, SM_METAL);
            const float yc = yb - 0.30f, zc = -0.74f;
            for (int e = -1; e <= 1; e += 2) mb.Strut({0.05f * e, yc, 0.10f}, {0.05f * e, yc, zc + 0.20f}, 0.014f, silver, SM_METAL);
            mb.Box({0, yc, 0.10f}, {0.09f, 0.10f, 0.04f}, grey, SM_METAL);
            // エアロゲルの枠（1000 cm2 あまり）と、その中の 1 つ 2 × 4 cm の仕切り
            mb.Lathe({0, yc - 0.022f, zc}, U, {{0, 0.205f}, {0.044f, 0.205f}}, 40, silver, SM_METAL);
            for (int s = -1; s <= 1; s += 2)
                for (int i = -4; i <= 4; i++)
                    for (int k = -8; k <= 8; k++) {
                        const float x = 0.042f * i, z = 0.022f * k;
                        if (sqrtf((fabsf(x) + 0.018f) * (fabsf(x) + 0.018f) + (fabsf(z) + 0.009f) * (fabsf(z) + 0.009f)) > 0.198f) continue;
                        mb.Quad({x, yc + 0.0245f * s, zc + z}, {0.018f, 0, 0}, {0, 0, -0.009f * s}, {150, 184, 210, 255}, SM_PAINT);
                    }
        }
        return;
    }
    const float h = 0.33f, L = 0.85f;
    mb.Box({0, 0, 0}, {h, L, h}, gold, SM_METAL);
    for (int a = -1; a <= 1; a += 2) {
        for (int b = -1; b <= 1; b += 2) mb.Strut({h * a, -L, h * b}, {h * a, L, h * b}, 0.012f, gold2, SM_METAL);
        for (float y : {-0.42f, 0.02f, 0.45f}) {
            mb.Box({(h + 0.003f) * a, y, 0}, {0.004f, 0.006f, h}, gold2, SM_METAL);
            mb.Box({0, y, (h + 0.003f) * a}, {h, 0.006f, 0.004f}, gold2, SM_METAL);
        }
        mb.Box({(h + 0.010f) * a, -0.20f, 0.02f}, {0.010f, 0.19f, 0.22f}, white, SM_PAINT);                   // 放熱板
        mb.Box({(h + 0.010f) * a, 0.24f, -0.02f}, {0.010f, 0.17f, 0.18f}, silver, SM_METAL);
        // 太陽電池: 3 つの板がつながった 1 枚。前の端に塵の盾
        const float x = 0.92f, zp = -0.40f, w = 0.343f, y1 = 2.20f, seg = 1.6f;
        for (int k = 0; k < 3; k++) {
            SolarPanel(mb, {x * a, y1 - seg * (k + 0.5f), zp}, {0, seg / 2 - 0.012f, 0}, {w, 0, 0}, 20, 8, cell, {60, 58, 62, 255});
            for (int e = -1; e <= 1; e += 2) if (k) mb.Box({x * a + 0.24f * e, y1 - seg * k, zp}, {0.03f, 0.05f, 0.022f}, silver, SM_METAL);
        }
        for (float y : {-0.45f, 0.40f}) {
            mb.Strut({h * a, y, -0.30f}, {(x - w) * a, y, zp + 0.01f}, 0.026f, silver, SM_METAL);
            mb.Strut({h * a, y, -0.05f}, {(x - w + 0.03f) * a, y, zp + 0.02f}, 0.016f, silver, SM_METAL);
        }
        mb.Box({x * a, y1 + 0.13f, zp}, {w + 0.02f, 0.10f, 0.14f}, nex, SM_PAINT);
        mb.Box({x * a, y1 + 0.24f, zp}, {w + 0.03f, 0.008f, 0.15f}, {202, 160, 104, 255}, SM_PAINT);
        for (int e = -1; e <= 1; e += 2) mb.Strut({(x + 0.25f * e) * a, y1 - 0.02f, zp + 0.02f}, {(x + 0.25f * e) * a, y1 + 0.05f, zp + 0.02f}, 0.02f, silver, SM_METAL);
    }
    // 本体の塵の盾（複合材の板と、布の層を重ねたもの）: 八角形
    {
        std::vector<Vector3> c0, c1;
        const float hx = 0.44f, z0 = -0.62f, z1 = 0.50f, cut = 0.16f;
        const Vector2 p[8] = {{-hx + cut, z0}, {hx - cut, z0}, {hx, z0 + cut}, {hx, z1 - cut}, {hx - cut, z1}, {-hx + cut, z1}, {-hx, z1 - cut}, {-hx, z0 + cut}};
        auto plate = [&](float y, float t, float s, Color c) {
            const float zm = (z0 + z1) / 2;
            for (int i = 0; i < 8; i++) {
                const Vector2 a = {p[i].x * s, zm + (p[i].y - zm) * s}, b = {p[(i + 1) % 8].x * s, zm + (p[(i + 1) % 8].y - zm) * s};
                const Vector3 mid = {(a.x + b.x) / 2, y, (a.y + b.y) / 2}, e = {(b.x - a.x) / 2, 0, (b.y - a.y) / 2};
                mb.Quad(mid, e, {0, t, 0}, c, SM_PAINT);
            }
            for (int s2 = -1; s2 <= 1; s2 += 2) {                                                            // 八角形は 3 つの帯で塗る
                const Vector3 n = {0, 0, -(float)s2};
                const float yy = y + t * s2;
                mb.Quad({0, yy, zm}, {(hx - cut) * s, 0, 0}, Vector3Scale(n, (z1 - z0) / 2 * s), c, SM_PAINT);
                for (int e = -1; e <= 1; e += 2) {
                    mb.Quad({(hx - cut / 2) * s * e, yy, zm}, {cut / 2 * s, 0, 0}, Vector3Scale(n, ((z1 - z0) / 2 - cut) * s), c, SM_PAINT);
                    for (int q = -1; q <= 1; q += 2)
                        for (int k = 0; k < 6; k++)
                            mb.Quad({(hx - cut + cut * (k + 0.5f) / 6) * s * e, yy, zm + q * ((z1 - z0) / 2 - cut + cut * (1 - (k + 0.5f) / 6) / 2) * s}, {cut / 12 * s, 0, 0}, Vector3Scale(n, cut * (1 - (k + 0.5f) / 6) / 2 * s), c, SM_PAINT);
                }
            }
        };
        plate(1.23f, 0.012f, 1.0f, {206, 164, 108, 255});
        for (int k = 0; k < 3; k++) plate(1.16f - 0.07f * k, 0.008f, 0.985f, nex);
        plate(0.95f, 0.016f, 0.97f, dark);
        for (int a = -1; a <= 1; a += 2)
            for (int b = -1; b <= 1; b += 2) mb.Strut({0.28f * a, L, 0.27f * b}, {0.30f * a, 1.23f, 0.30f * b}, 0.018f, silver, SM_METAL);
        mb.Lathe({0, 1.24f, -0.06f}, U, {{0, 0.42f}, {0.05f, 0.42f}, {0.05f, 0.395f}, {0.004f, 0.395f}}, 44, silver, SM_METAL);   // ロケットとつなぐ輪
        mb.Lathe({0.20f, 1.243f, 0.34f}, U, {{0, 0.09f}, {0.03f, 0.09f}}, 26, silver, SM_METAL);                 // 塵の数を測る DFMI
        mb.Lathe({-0.05f, 1.243f, 0.36f}, U, {{0, 0.05f}, {0.03f, 0.05f}}, 20, silver, SM_METAL);
    }
    // 高利得アンテナ（固定）、中・低利得アンテナ
    mb.Lathe({0, 0.12f, -h}, F, {{0, 0.16f}, {0.10f, 0.12f}}, 24, gold2, SM_METAL);
    mb.Dish({0, 0.12f, -h - 0.24f}, F, 0.30f, 0.12f, white, SM_PAINT);
    mb.Revolve(0, 0.12f, {{-h - 0.244f, 0.295f}, {-h - 0.25f, 0.305f}, {-h - 0.225f, 0.308f}, {-h - 0.23f, 0.293f}}, 44, silver, SM_METAL);
    for (int i = 0; i < 3; i++) {
        const float g = 2.094f * i + PI / 2;
        mb.Strut({0.25f * cosf(g), 0.12f + 0.25f * sinf(g), -h - 0.20f}, {0.03f * cosf(g), 0.12f + 0.03f * sinf(g), -h - 0.42f}, 0.007f, silver, SM_METAL);
    }
    mb.Lathe({0, 0.12f, -h - 0.40f}, F, {{0, 0.03f}, {0.02f, 0.045f}, {0.04f, 0.02f}}, 20, dark, SM_METAL);
    mb.Lathe({-0.17f, 0.62f, -h}, Vector3Normalize({0, 0.12f, -1}), {{0, 0.03f}, {0.08f, 0.03f}, {0.18f, 0.075f}, {0.18f, 0.068f}}, 20, silver, SM_METAL);
    mb.Lathe({0.18f, 0.62f, -h}, F, {{0, 0.02f}, {0.10f, 0.02f}, {0.12f, 0.035f}, {0.15f, 0.03f}}, 16, white, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) mb.Lathe({0.20f * e, -0.74f, h - 0.02f}, Vector3Normalize({0, -1, 1}), {{0, 0.02f}, {0.12f, 0.02f}, {0.14f, 0.035f}, {0.17f, 0.03f}}, 16, white, SM_PAINT);
    // 下の面（+Z）: 塵の成分を測る CIDA、撮影カメラと鏡・盾ごしに見る潜望鏡、恒星カメラ、姿勢制御エンジン 4 組
    mb.Box({0.12f, 0.36f, h + 0.13f}, {0.15f, 0.14f, 0.13f}, silver, SM_METAL);
    mb.Lathe({0.12f, 0.48f, h + 0.13f}, U, {{0, 0.10f}, {0.18f, 0.10f}, {0.20f, 0.08f}}, 26, grey, SM_METAL);
    mb.Box({0.12f, 0.04f, h + 0.10f}, {0.11f, 0.17f, 0.09f}, gold, SM_METAL);
    mb.Box({-0.18f, 0.30f, h + 0.08f}, {0.08f, 0.22f, 0.08f}, blk, SM_PAINT);
    mb.Lathe({-0.18f, 0.52f, h + 0.08f}, U, {{0, 0.06f}, {0.16f, 0.06f}}, 22, dark, SM_METAL);
    mb.Lathe({-0.27f, 0.74f, h + 0.08f}, {1, 0, 0}, {{0, 0.085f}, {0.18f, 0.085f}}, 26, silver, SM_METAL);
    mb.Strut({-0.18f, 0.78f, h + 0.16f}, {-0.18f, 1.26f, h + 0.24f}, 0.045f, dark, SM_PAINT);
    mb.Box({-0.18f, 1.29f, h + 0.25f}, {0.055f, 0.05f, 0.05f}, silver, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {
        const Vector3 d = Vector3Normalize({0, (float)e, 1});
        const Vector3 o = {-0.02f, e > 0 ? 0.06f : -0.42f, h + 0.02f};
        mb.Lathe(o, d, {{0, 0.05f}, {0.10f, 0.05f}, {0.22f, 0.085f}, {0.22f, 0.077f}}, 22, dark, SM_PAINT);
    }
    for (int a = -1; a <= 1; a += 2)
        for (int b = -1; b <= 1; b += 2) {
            mb.Box({0.27f * a, 0.66f * b, h + 0.03f}, {0.05f, 0.09f, 0.03f}, silver, SM_METAL);
            for (int k = 0; k < 4; k++)
                mb.Lathe({0.27f * a, (0.60f + 0.04f * k) * b, h + 0.06f}, Vector3Normalize({k % 2 ? 0.5f * a : 0.0f, k / 2 ? 0.4f * b : 0.0f, 1}), {{0, 0.008f}, {0.02f, 0.008f}, {0.07f, 0.02f}}, 12, {150, 146, 140, 255}, SM_NOZZLE);
        }
}
// ディープ・インパクト: -Z が太陽電池の受光面、+Y が機体の長い軸（NAIF の座標の +X）、-X・-Y の斜め 45° が望遠鏡の向き。衝突機込みで長さ
// 3.3 m・幅 1.7 m・高さ 2.3 m、2.8 × 2.8 m（角を落として 7.2 m2）の太陽電池、口径 30 cm の HRI と 12 cm の MRI（NASA / JPL の値）。
// 2 軸で回る高利得アンテナは別に描く（直径 1 m は目安）。配置は NAIF の座標の定義の図と NASA の図から。細かい部品の形と位置は目安
const float DI_HGA_Y = 1.27f, DI_IMPACTOR_Y = -1.20f;
inline void DeepImpactParts(ShipMeshBuilder& mb, int model) {
    const Color foil = {92, 88, 104, 255}, seam = {128, 124, 140, 255}, gold = {200, 150, 58, 255}, white = {230, 230, 226, 255}, grey = {152, 155, 162, 255},
                dark = {46, 48, 54, 255}, silver = {194, 196, 202, 255}, blk = {28, 28, 34, 255}, cell = {28, 38, 88, 255}, tube = {176, 96, 44, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1}, U = {0, 1, 0}, D = {0, -1, 0};
    if (model == PM_DEEP_IMPACT_HGA) {                        // 原点は回る軸、-Z が向き
        mb.Lathe({-0.07f, 0, 0}, {1, 0, 0}, {{0, 0.06f}, {0.14f, 0.06f}}, 22, grey, SM_METAL);
        mb.Lathe({0, 0, -0.04f}, F, {{0, 0.05f}, {0.08f, 0.05f}, {0.10f, 0.20f}, {0.13f, 0.20f}}, 26, grey, SM_METAL);
        mb.Dish({0, 0, -0.34f}, F, 0.5f, 0.17f, dark, SM_PAINT);
        mb.Revolve(0, 0, {{-0.345f, 0.49f}, {-0.352f, 0.508f}, {-0.325f, 0.51f}, {-0.33f, 0.488f}}, 52, silver, SM_METAL);
        for (int i = 0; i < 4; i++) {
            const float g = PI / 2 * i + PI / 4;
            mb.Strut({0.36f * cosf(g), 0.36f * sinf(g), -0.26f}, {0.05f * cosf(g), 0.05f * sinf(g), -0.64f}, 0.009f, dark, SM_PAINT);
        }
        mb.Lathe({0, 0, -0.60f}, F, {{0, 0.06f}, {0.03f, 0.07f}, {0.06f, 0.04f}, {0.12f, 0.035f}}, 22, grey, SM_METAL);
        return;
    }
    const float y0 = -0.70f, y1 = 0.62f, zf = 0.52f;
    // 本体: 六角形の断面（長い軸は Y）
    {
        const Vector2 p[6] = {{0.62f, -0.26f}, {0.62f, 0.26f}, {0.30f, zf}, {-0.62f, zf}, {-0.62f, -0.26f}, {-0.30f, -zf}};
        for (int i = 0; i < 6; i++) {
            const Vector2 a = p[i], b = p[(i + 1) % 6];
            const Vector3 mid = {(a.x + b.x) / 2, (y0 + y1) / 2, (a.y + b.y) / 2}, e = {(b.x - a.x) / 2, 0, (b.y - a.y) / 2}, n = Vector3Normalize({b.y - a.y, 0, a.x - b.x});
            mb.OBox(Vector3Subtract(mid, Vector3Scale(n, 0.012f)), e, {0, (y1 - y0) / 2, 0}, Vector3Scale(n, 0.012f), foil, SM_METAL);
            for (float y : {y0 + 0.02f, -0.25f, 0.20f, y1 - 0.02f}) mb.OBox({mid.x + n.x * 0.004f, y, mid.z + n.z * 0.004f}, e, {0, 0.007f, 0}, Vector3Scale(n, 0.005f), seam, SM_METAL);
            mb.Strut({a.x, y0, a.y}, {a.x, y1, a.y}, 0.014f, seam, SM_METAL);
        }
        for (float y : {y0, y1}) {                                                                        // 上下のふた（四角と三角を帯で塗る）
            for (int k = 0; k < 26; k++) {
                const float z = -zf + 2 * zf * (k + 0.5f) / 26, u = (fabsf(z) - 0.26f) / (zf - 0.26f);
                float xa = -0.62f, xb = 0.62f;
                if (u > 0 && z > 0) xb = 0.62f - 0.32f * u;
                if (u > 0 && z < 0) xb = 0.62f - 0.92f * u, xa = -0.62f + 0.32f * u;
                mb.Quad({(xa + xb) / 2, y, z}, {(xb - xa) / 2, 0, 0}, {0, 0, (y > 0 ? -1 : 1) * zf / 26}, y > 0 ? silver : foil, SM_METAL);
            }
        }
        for (float x : {-0.35f, 0.10f}) mb.Box({x, 0.0f, zf + 0.006f}, {0.17f, 0.24f, 0.006f}, white, SM_PAINT);   // 放熱板
    }
    // 太陽電池（角を落とした正方形）。本体の太陽の側
    {
        const float H = 1.4f, cut = 0.57f, zp = -0.80f, xc = 0.25f, yc = 0.0f;
        std::vector<Vector2> p = {{xc + H - cut, yc + H}, {xc + H, yc + H - cut}, {xc + H, yc - H + cut}, {xc + H - cut, yc - H}, {xc - H + cut, yc - H}, {xc - H, yc - H + cut}, {xc - H, yc + H - cut}, {xc - H + cut, yc + H}};
        mb.Extrude(p, zp - 0.015f, zp + 0.015f, {104, 108, 122, 255}, SM_PAINT);
        const int n = 28;
        const float d = 2 * H / n;
        for (int k = 0; k < n; k++) {
            const float y = -H + d * (k + 0.5f), far = fabsf(y) + d / 2, w = std::min(H, 2 * H - cut - far) - 0.02f;
            mb.Quad({xc, yc + y, zp - 0.018f}, {0, d / 2 - 0.005f, 0}, {w, 0, 0}, cell, SM_PAINT);
        }
        for (int i = -7; i <= 7; i++) {
            const float x = 0.185f * i, w = std::min(H, 2 * H - cut - fabsf(x)) - 0.03f;
            mb.Quad({xc + x, yc, zp - 0.021f}, {0, w, 0}, {0.004f, 0, 0}, {120, 126, 146, 255}, SM_PAINT);
        }
        for (float x : {0.55f, 0.85f}) mb.Quad({xc + x - 0.7f, yc, zp + 0.018f}, {0.01f, 0, 0}, {0, 1.25f, 0}, dark, SM_PAINT);
        for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) {
            mb.Strut({0.28f * a, 0.45f * b, -0.40f}, {0.42f * a, 0.55f * b, zp + 0.015f}, 0.022f, silver, SM_METAL);
            mb.Lathe({xc + 0.9f * a, yc + 0.7f * b, zp + 0.012f}, A, {{0, 0.05f}, {0.02f, 0.05f}}, 14, silver, SM_METAL);
        }
    }
    // 高利得アンテナの支え
    for (int i = 0; i < 4; i++) {
        const float g = PI / 2 * i + PI / 4;
        mb.Strut({0.40f * cosf(g), y1, 0.34f * sinf(g)}, {0.06f * cosf(g), DI_HGA_Y - 0.12f, 0.06f * sinf(g)}, 0.028f, silver, SM_METAL);
    }
    mb.Lathe({0, DI_HGA_Y - 0.15f, 0}, U, {{0, 0.085f}, {0.08f, 0.085f}, {0.10f, 0.055f}, {0.15f, 0.055f}}, 24, grey, SM_METAL);
    // 観測装置の台（太陽電池と平行の板）と、斜め 45° を向く望遠鏡 HRI・MRI、赤外分光計
    const Vector3 b = Vector3Normalize({-1, -1, 0}), s = Vector3Normalize({-1, 1, 0});
    auto P = [&](float al, float si, float z) { return Vector3Add(Vector3Add(Vector3Scale(b, al), Vector3Scale(s, si)), {0, 0, z}); };
    mb.OBox(P(0.02f, -0.06f, 0.70f), Vector3Scale(b, 0.60f), Vector3Scale(s, 0.52f), {0, 0, 0.035f}, gold, SM_METAL);
    for (int i = -1; i <= 1; i += 2) for (int k = -1; k <= 1; k += 2) mb.Strut(P(0.35f * i, -0.06f + 0.30f * k, 0.50f), P(0.42f * i, -0.06f + 0.36f * k, 0.68f), 0.022f, silver, SM_METAL);
    const Vector3 h0 = P(-0.52f, -0.28f, 0.98f), m0 = P(-0.20f, 0.24f, 0.88f);
    mb.Lathe(h0, b, {{0, 0.16f}, {0.10f, 0.20f}, {0.62f, 0.20f}, {0.64f, 0.215f}, {0.70f, 0.215f}, {0.72f, 0.205f}, {1.50f, 0.205f}, {1.50f, 0.190f}, {0.80f, 0.175f}}, 40, tube, SM_METAL);
    mb.Lathe(Vector3Add(h0, Vector3Scale(b, 1.46f)), b, {{0, 0.212f}, {0.04f, 0.212f}}, 40, dark, SM_PAINT);
    mb.Disc(Vector3Add(h0, Vector3Scale(b, 1.502f)), b, 0.19f, 36, blk, SM_PAINT);
    mb.Lathe(m0, b, {{0, 0.08f}, {0.06f, 0.10f}, {0.40f, 0.10f}, {0.42f, 0.115f}, {0.80f, 0.115f}, {0.80f, 0.10f}, {0.46f, 0.09f}}, 30, dark, SM_PAINT);
    mb.Disc(Vector3Add(m0, Vector3Scale(b, 0.802f)), b, 0.10f, 26, blk, SM_PAINT);
    mb.OBox(P(-0.42f, 0.06f, 0.90f), Vector3Scale(b, 0.18f), Vector3Scale(s, 0.12f), {0, 0, 0.14f}, silver, SM_METAL);
    mb.OBox(P(-0.62f, -0.28f, 1.02f), Vector3Scale(b, 0.14f), Vector3Scale(s, 0.22f), {0, 0, 0.20f}, dark, SM_METAL);
    mb.Lathe(P(-0.62f, -0.28f, 1.22f), A, {{0, 0.17f}, {0.02f, 0.17f}}, 30, white, SM_PAINT);                  // 分光計を冷やす放熱板
    for (int e = 0; e < 2; e++) mb.Lathe(P(-0.36f + 0.02f * e, 0.36f - 0.02f * e, 0.80f + 0.17f * e), Vector3Normalize(Vector3Add(Vector3Scale(s, 1.0f), {0, 0, 0.35f + 0.3f * e})), {{0, 0.06f}, {0.12f, 0.06f}, {0.30f, 0.10f}, {0.30f, 0.09f}}, 22, dark, SM_PAINT);   // 恒星カメラ
    // 塵の盾（進む向き +Y の側）、低利得アンテナ、衝突機と話す S 帯のアンテナ、姿勢制御と軌道修正のエンジン
    mb.Box({0.0f, y1 + 0.05f, 0.0f}, {0.64f, 0.010f, 0.30f}, {196, 160, 110, 255}, SM_PAINT);
    mb.OBox(P(-0.72f, -0.06f, 0.80f), Vector3Scale(b, 0.012f), Vector3Scale(s, 0.50f), {0, 0, 0.16f}, {196, 160, 110, 255}, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) {
        mb.Strut({0.52f, y1 - 0.05f, 0.30f * e}, {0.58f, y1 + 0.10f, 0.62f * e}, 0.018f, silver, SM_METAL);
        mb.Lathe({0.58f, y1 + 0.10f, 0.60f * e}, {0, 0, (float)e}, {{0, 0.05f}, {0.05f, 0.05f}, {0.07f, 0.03f}}, 18, white, SM_PAINT);
    }
    mb.Box({-0.63f, -0.30f, -0.05f}, {0.012f, 0.14f, 0.14f}, white, SM_PAINT);
    for (int a = -1; a <= 1; a += 2) for (int c = -1; c <= 1; c += 2) ThrusterPod(mb, {0.56f * a, y0 + 0.02f, 0.34f * c}, 0.036f, {D, {(float)a, 0, 0}}, silver);
    mb.Lathe({0, y0, 0}, D, {{0, 0.46f}, {0.05f, 0.46f}, {0.05f, 0.43f}, {0.004f, 0.43f}}, 44, silver, SM_METAL);   // 衝突機とつなぐ輪
}
// ディープ・インパクトの衝突機: 直径・長さとも約 1 m、372 kg（そのうち 113 kg が銅）。-Z が前（銅のかたまりと、狙いを定めるカメラ ITS の側）、
// 横に姿勢制御エンジンと恒星カメラ（配置は NAIF の座標の定義の図と NASA の図から。細かい部品の形と位置は目安）
inline void DiImpactorParts(ShipMeshBuilder& mb) {
    const Color copper = {190, 112, 62, 255}, foil = {206, 142, 54, 255}, foil2 = {170, 108, 40, 255}, silver = {194, 196, 202, 255}, dark = {46, 48, 54, 255},
                blk = {28, 28, 34, 255}, white = {230, 230, 226, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1};
    mb.Lathe({0, 0, -0.18f}, F, {{0, 0.47f}, {0.08f, 0.46f}, {0.15f, 0.42f}, {0.21f, 0.35f}, {0.25f, 0.26f}, {0.28f, 0.14f}}, 48, copper, SM_METAL);    // 前の銅のかたまり
    for (int k = 0; k < 3; k++) mb.Lathe({0, 0, -0.20f - 0.05f * k}, F, {{0, 0.476f - 0.012f * k}, {0.012f, 0.476f - 0.012f * k}}, 48, {150, 84, 46, 255}, SM_METAL);
    std::vector<Vector2> hex;
    for (int i = 0; i < 6; i++) hex.push_back({0.5f * cosf(PI / 3 * i), 0.5f * sinf(PI / 3 * i)});
    mb.Extrude(hex, -0.18f, 0.40f, foil, SM_METAL);
    for (int i = 0; i < 6; i++) {
        const float g = PI / 3 * i + PI / 6;
        const Vector3 n = {cosf(g), sinf(g), 0}, s = {-sinf(g), cosf(g), 0};
        mb.Strut({hex[i].x, hex[i].y, -0.18f}, {hex[i].x, hex[i].y, 0.40f}, 0.011f, foil2, SM_METAL);
        for (float z : {-0.16f, 0.11f, 0.38f}) mb.OBox(Vector3Add(Vector3Scale(n, 0.434f), {0, 0, z}), Vector3Scale(n, 0.005f), Vector3Scale(s, 0.25f), {0, 0, 0.006f}, foil2, SM_METAL);
        if (i % 2) mb.OBox(Vector3Add(Vector3Scale(n, 0.438f), {0, 0, 0.10f}), Vector3Scale(n, 0.006f), Vector3Scale(s, 0.17f), {0, 0, 0.17f}, white, SM_PAINT);
        else mb.OBox(Vector3Add(Vector3Scale(n, 0.46f), {0, 0, 0.12f}), Vector3Scale(n, 0.035f), Vector3Scale(s, 0.13f), {0, 0, 0.14f}, silver, SM_METAL);
    }
    mb.Lathe({0.24f, 0, -0.30f}, F, {{0, 0.085f}, {0.18f, 0.085f}, {0.18f, 0.07f}, {0.06f, 0.062f}}, 28, dark, SM_PAINT);     // ITS（口径 12 cm）
    mb.Disc({0.24f, 0, -0.42f}, F, 0.062f, 24, blk, SM_PAINT);
    mb.Lathe({0, 0, 0.40f}, A, {{0, 0.42f}, {0.05f, 0.42f}, {0.05f, 0.39f}, {0.006f, 0.39f}}, 44, silver, SM_METAL);
    mb.Box({0.10f, 0.08f, 0.45f}, {0.13f, 0.10f, 0.05f}, dark, SM_METAL);
    mb.Lathe({-0.18f, -0.10f, 0.40f}, A, {{0, 0.11f}, {0.10f, 0.11f}, {0.13f, 0.07f}}, 26, silver, SM_METAL);
    for (int e = -1; e <= 1; e += 2) mb.Box({-0.10f, 0.22f * e, 0.47f}, {0.07f, 0.05f, 0.012f}, white, SM_PAINT);             // S 帯のアンテナ
    mb.Lathe({0.02f, -0.40f, 0.30f}, Vector3Normalize({0.2f, -1, 0.5f}), {{0, 0.05f}, {0.10f, 0.05f}, {0.22f, 0.08f}, {0.22f, 0.07f}}, 20, dark, SM_PAINT);
    ThrusterPod(mb, {0.47f, 0.27f, 0.20f}, 0.034f, {Vector3Normalize({0.87f, 0.5f, 0})}, silver);
    ThrusterPod(mb, {0.47f, -0.27f, 0.20f}, 0.034f, {Vector3Normalize({0.87f, -0.5f, 0})}, silver);
    for (int e = -1; e <= 1; e += 2) ThrusterPod(mb, {-0.44f, 0.26f * e, 0.36f}, 0.030f, {A, {0, (float)e, 0}}, silver);
}
// ユリシーズ: -Z が回る軸で高利得アンテナ（地球）の側、+X に原子力電池、-X の側に長さ 5.6 m のブーム。ブームをたたんだ全体で 3.2 × 3.3 × 2.1 m、
// 直径 1.65 m のアンテナ、軸の向きの 7.5 m のアンテナ（ESA の値）。配置は ESA / NASA の図と写真から。細かい部品の形と位置は目安
inline void UlyssesParts(ShipMeshBuilder& mb) {
    const Color gold = {210, 160, 62, 255}, gold2 = {176, 126, 44, 255}, grey = {152, 155, 162, 255}, dark = {46, 48, 54, 255}, silver = {194, 196, 202, 255},
                blk = {30, 30, 36, 255}, white = {230, 230, 226, 255}, dish = {196, 194, 190, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1};
    const float z0 = -0.30f, z1 = 0.42f;
    // 本体: 主な箱と、アンテナの下の一段高い部分、張り出した装置の区画
    mb.Box({-0.05f, 0, (z0 + z1) / 2}, {0.95f, 1.18f, (z1 - z0) / 2}, gold, SM_METAL);
    mb.Box({0.10f, 0, z0 - 0.08f}, {0.62f, 0.70f, 0.08f}, gold2, SM_METAL);
    mb.Box({-1.08f, -0.30f, 0.10f}, {0.09f, 0.62f, 0.26f}, gold2, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {
        for (float x : {-0.60f, -0.15f, 0.35f}) mb.Box({x, 1.183f * e, (z0 + z1) / 2}, {0.007f, 0.005f, 0.36f}, gold2, SM_METAL);
        for (float y : {-0.75f, 0.0f, 0.75f}) mb.Box({e > 0 ? 0.903f : -1.003f, y, (z0 + z1) / 2}, {0.005f, 0.007f, 0.36f}, gold2, SM_METAL);
        mb.Box({-0.35f, 1.19f * e, 0.06f}, {0.20f, 0.010f, 0.24f}, white, SM_PAINT);                      // 放熱板
        mb.Box({0.62f, 1.19f * e, 0.06f}, {0.18f, 0.010f, 0.26f}, blk, SM_PAINT);
        for (float x : {-1.0f, 0.90f}) mb.Strut({x, 1.18f * e, z0}, {x, 1.18f * e, z1}, 0.016f, gold2, SM_METAL);
        // 端から端まで 72.5 m の線のアンテナを繰り出した箱（線は太さ数 mm なので描かない）
        mb.Box({0.05f, 1.30f * e, 0.05f}, {0.13f, 0.12f, 0.12f}, gold, SM_METAL);
        mb.Lathe({-0.07f, 1.42f * e, 0.05f}, {1, 0, 0}, {{0, 0.13f}, {0.03f, 0.13f}, {0.03f, 0.08f}, {0.21f, 0.08f}, {0.21f, 0.13f}, {0.24f, 0.13f}}, 26, grey, SM_METAL);
    }
    // 高利得アンテナと、給電部を支える 3 本の足
    const float zd = -0.80f;
    mb.Lathe({0.05f, 0, z0 - 0.16f}, F, {{0, 0.34f}, {0.09f, 0.26f}}, 36, gold2, SM_METAL);
    mb.Dish({0.05f, 0, zd}, F, 0.825f, 0.24f, dish, SM_PAINT);
    mb.Revolve(0.05f, 0, {{zd - 0.004f, 0.815f}, {zd - 0.012f, 0.833f}, {zd + 0.022f, 0.836f}, {zd + 0.018f, 0.812f}}, 60, dark, SM_METAL);
    for (int i = 0; i < 3; i++) {
        const float g = 2.094f * i + PI;
        const Vector3 a = {0.05f + 0.56f * cosf(g), 0.56f * sinf(g), zd + 0.13f};
        mb.Lathe(Vector3Add(a, {0, 0, 0}), Vector3Normalize({-0.45f * cosf(g), -0.45f * sinf(g), -1}), {{0, 0.12f}, {0.012f, 0.12f}}, 24, gold, SM_METAL);
        mb.Strut(a, {0.05f + 0.06f * cosf(g), 0.06f * sinf(g), zd - 0.66f}, 0.018f, blk, SM_PAINT);
    }
    mb.Lathe({0.05f, 0, zd - 0.60f}, F, {{0, 0.10f}, {0.03f, 0.11f}, {0.12f, 0.07f}, {0.24f, 0.06f}, {0.26f, 0.03f}, {0.34f, 0.018f}}, 26, silver, SM_METAL);
    // 原子力電池（長さ約 1.1 m）と、熱を避けて離す支え
    for (int i = 0; i < 4; i++) {
        const float g = PI / 2 * i + PI / 4;
        mb.Strut({0.90f, 0.30f * cosf(g), 0.04f + 0.26f * sinf(g)}, {1.10f, 0.10f * cosf(g), 0.04f + 0.10f * sinf(g)}, 0.018f, silver, SM_METAL);
    }
    mb.Lathe({1.09f, 0, 0.04f}, {1, 0, 0}, {{0, 0.13f}, {0.03f, 0.13f}}, 28, silver, SM_METAL);
    RtgUnit(mb, {1.12f, 0, 0.04f}, {2.25f, 0, 0.04f}, 0.21f, 8);
    mb.Box({0.93f, 0, 0.04f}, {0.012f, 0.50f, 0.32f}, silver, SM_METAL);                                   // 熱よけの板
    // 横のブーム（2 本の管を V の字に組み、ちょうつがいで伸ばす）: 先端に磁力計 VHM、途中に FGM、ガンマ線バースト GRB、電波の受信コイル
    {
        const float zb = 0.12f, xe = -0.98f - 5.6f;
        const Vector3 el = {-2.9f, 0.45f, zb};
        for (int e = -1; e <= 1; e += 2) mb.Strut({-0.98f, 0.45f + 0.34f * e, zb}, {el.x + 0.06f, el.y + 0.03f * e, zb}, 0.020f, silver, SM_METAL);
        mb.Lathe({el.x, el.y, zb - 0.09f}, A, {{0, 0.06f}, {0.18f, 0.06f}}, 20, grey, SM_METAL);
        for (int e = -1; e <= 1; e += 2) {
            mb.Box({-1.00f, 0.45f + 0.34f * e, zb}, {0.05f, 0.05f, 0.06f}, grey, SM_METAL);
            mb.Strut({el.x, el.y, zb + 0.03f * e}, {xe, el.y, zb + 0.03f * e}, 0.013f, silver, SM_METAL);
        }
        for (int k = 1; k < 9; k++) mb.Box({el.x + (xe - el.x) * k / 9, el.y, zb}, {0.012f, 0.016f, 0.045f}, grey, SM_METAL);
        mb.Lathe({xe, el.y, zb}, {-1, 0, 0}, {{0, 0.05f}, {0.05f, 0.07f}, {0.22f, 0.07f}, {0.28f, 0.03f}}, 22, blk, SM_PAINT);
        mb.Lathe({xe + 1.25f, el.y, zb}, {-1, 0, 0}, {{0, 0.065f}, {0.24f, 0.065f}}, 22, blk, SM_PAINT);
        mb.Box({el.x + 0.40f, el.y + 0.04f, zb - 0.13f}, {0.10f, 0.08f, 0.10f}, gold, SM_METAL);
        mb.Lathe({el.x + 0.40f, el.y + 0.04f, zb - 0.23f}, F, {{0, 0.075f}, {0.06f, 0.075f}, {0.09f, 0.04f}}, 22, white, SM_PAINT);
        for (int e = -1; e <= 1; e += 2) mb.Strut({el.x - 0.55f, el.y - 0.22f * e, zb - 0.06f}, {el.x - 0.55f, el.y + 0.22f * e, zb - 0.06f + 0.10f * e}, 0.013f, dark, SM_PAINT);
    }
    // -X の面と角の観測装置: 太陽風の SWOOPS・SWICS、宇宙線の COSPIN、低エネルギー粒子の HI-SCALE・EPAC、気体の GAS、塵の DUST
    mb.Lathe({-0.96f, -0.98f, 0.10f}, Vector3Normalize({-1, -0.7f, 0}), {{0, 0.20f}, {0.10f, 0.22f}, {0.26f, 0.22f}, {0.26f, 0.20f}, {0.06f, 0.17f}}, 36, silver, SM_METAL);
    mb.Lathe({-1.17f, -0.52f, 0.08f}, {-1, 0, 0}, {{0, 0.14f}, {0.10f, 0.14f}, {0.16f, 0.08f}}, 26, dark, SM_METAL);
    mb.Lathe({-1.17f, -0.14f, 0.08f}, {-1, 0, 0}, {{0, 0.12f}, {0.08f, 0.12f}, {0.12f, 0.07f}}, 26, grey, SM_METAL);
    mb.Box({-1.04f, 0.98f, 0.10f}, {0.08f, 0.16f, 0.16f}, dark, SM_METAL);
    for (int k = 0; k < 3; k++) mb.Lathe({-1.10f, 0.88f + 0.10f * k, 0.10f + 0.06f * (k % 2)}, Vector3Normalize({-1, 0.3f * (k - 1), 0.2f}), {{0, 0.035f}, {0.14f, 0.045f}}, 16, silver, SM_METAL);
    mb.Box({-0.70f, 1.27f, 0.12f}, {0.17f, 0.09f, 0.18f}, dark, SM_METAL);
    for (int k = 0; k < 3; k++) mb.Lathe({-0.82f + 0.12f * k, 1.35f, 0.10f}, {0, 1, 0}, {{0, 0.045f}, {0.06f, 0.045f}}, 18, silver, SM_METAL);
    mb.Box({-0.72f, -1.26f, 0.16f}, {0.14f, 0.08f, 0.14f}, silver, SM_METAL);
    // 下の面: ロケットとつなぐ輪、軸の向きの長さ 7.5 m のアンテナ、姿勢制御エンジン 2 組
    mb.Lathe({0, 0, z1}, A, {{0, 0.52f}, {0.10f, 0.52f}, {0.10f, 0.48f}, {0.006f, 0.48f}}, 48, silver, SM_METAL);
    mb.Lathe({0, 0, z1}, A, {{0, 0.10f}, {0.18f, 0.10f}, {0.20f, 0.05f}}, 22, grey, SM_METAL);
    mb.Tube({0, 0, z1 + 0.2f}, {0, 0, z1 + 7.5f}, 0.010f, 8, silver, SM_METAL);
    for (int e = -1; e <= 1; e += 2) ThrusterPod(mb, {0.70f, 1.24f * e, 0.30f}, 0.045f, {{0, (float)e, 0}, A, F, {1, 0, 0}}, silver);
}
// はやぶさ: -Z が高利得アンテナと太陽電池の側、+Y がイオンエンジンの面、-Y がカプセルの面、+Z が採取筒の側。本体は約 1 × 1.6 m（高さ 1.1 m）、
// 太陽電池の端から端まで 5.7 m・合わせて 12 m2、カプセルは直径 40 cm・高さ 20 cm（JAXA と NASA の値）。アンテナの直径 1.6 m と採取筒の長さ約
// 1 m、細かい部品の形と位置は目安。配置は JAXA の図と、NASA の探査機の説明から
inline void HayabusaParts(ShipMeshBuilder& mb, int model) {
    const Color gold = {202, 156, 66, 255}, gold2 = {168, 124, 46, 255}, blk = {36, 37, 42, 255}, grey = {152, 155, 162, 255}, dark = {46, 48, 54, 255},
                silver = {194, 196, 202, 255}, white = {230, 230, 226, 255}, cell = {28, 44, 104, 255}, osr = {150, 154, 168, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1}, U = {0, 1, 0}, D = {0, -1, 0};
    const float hx = 0.50f, hy = 0.80f, hz = 0.55f;
    if (model == PM_HAYABUSA_CAPSULE) {
        mb.Lathe({0, -hy - 0.02f, 0.10f}, D, {{0, 0.20f}, {0.07f, 0.20f}, {0.12f, 0.175f}, {0.16f, 0.13f}, {0.19f, 0.07f}, {0.20f, 0.02f}}, 40, {186, 130, 62, 255}, SM_METAL);
        return;
    }
    mb.Box({0, 0, 0}, {hx, hy, hz}, gold, SM_METAL);
    for (int a = -1; a <= 1; a += 2)
        for (int b = -1; b <= 1; b += 2) {
            mb.Strut({hx * a, -hy, hz * b}, {hx * a, hy, hz * b}, 0.013f, gold2, SM_METAL);
            mb.Strut({hx * a, hy * b, -hz}, {hx * a, hy * b, hz}, 0.013f, gold2, SM_METAL);
        }
    for (int s = -1; s <= 1; s += 2) {
        // 左右の面: 放熱板
        for (const auto& r : {std::array<float, 4>{-0.50f, -0.12f, 0.18f, 0.24f}, {-0.05f, -0.22f, 0.20f, 0.18f}, {0.46f, -0.14f, 0.20f, 0.24f}, {-0.05f, 0.26f, 0.24f, 0.18f}, {0.52f, 0.32f, 0.14f, 0.12f}})
            mb.Box({(hx + 0.006f) * s, r[0], r[1]}, {0.006f, r[2], r[3]}, osr, SM_METAL);
        // 太陽電池: 2 本の腕の先に、3 枚つなぎの板が本体と平行に並ぶ
        const float zp = -0.48f, x0 = 1.40f, hw = 0.725f, hl = 0.69f;
        for (int e = -1; e <= 1; e += 2) mb.Strut({hx * s, 0.26f * e, zp}, {x0 * s, 0.26f * e, zp}, 0.024f, white, SM_PAINT);
        for (float x : {0.80f, 1.12f}) mb.Strut({x * s, -0.26f, zp}, {x * s, 0.26f, zp}, 0.018f, white, SM_PAINT);
        for (int k = -1; k <= 1; k++) {
            const float y = k * 1.40f;
            SolarPanel(mb, {(x0 + hw) * s, y, zp}, {0, hl, 0}, {hw, 0, 0}, 11, 12, cell, {58, 58, 64, 255});
            for (int e = -1; e <= 1; e += 2) {
                if (k < 1) mb.Box({(x0 + hw) * s + 0.44f * e, y + 0.70f, zp}, {0.04f, 0.05f, 0.022f}, silver, SM_METAL);
                mb.Lathe({(x0 + hw) * s + 0.40f * e, y + 0.02f, zp - 0.012f}, F, {{0, 0.04f}, {0.03f, 0.03f}}, 14, silver, SM_METAL);
            }
        }
    }
    // 上の面: 高利得アンテナ、3 本の支えと、その先の低利得アンテナ・太陽センサー、中利得アンテナ 2 つ
    const float zd = -hz - 0.30f;
    mb.Lathe({0, 0, -hz}, F, {{0, 0.26f}, {0.07f, 0.20f}}, 32, gold2, SM_METAL);
    mb.Dish({0, 0, zd}, F, 0.80f, 0.22f, white, SM_PAINT);
    mb.Revolve(0, 0, {{zd - 0.004f, 0.79f}, {zd - 0.012f, 0.808f}, {zd + 0.02f, 0.812f}, {zd + 0.016f, 0.786f}}, 60, silver, SM_METAL);
    for (int i = 0; i < 6; i++) mb.Strut({0.22f * cosf(PI / 3 * i), 0.22f * sinf(PI / 3 * i), -hz - 0.05f}, {0.60f * cosf(PI / 3 * i), 0.60f * sinf(PI / 3 * i), zd + 0.125f}, 0.012f, silver, SM_METAL);
    for (int i = 0; i < 3; i++) {
        const float g = 2.094f * i + PI / 2;
        mb.Strut({0.36f * cosf(g), 0.36f * sinf(g), zd + 0.17f}, {0.07f * cosf(g), 0.07f * sinf(g), zd - 0.60f}, 0.018f, white, SM_PAINT);
    }
    mb.Lathe({0, 0, zd - 0.58f}, F, {{0, 0.10f}, {0.02f, 0.12f}, {0.05f, 0.12f}, {0.06f, 0.05f}}, 28, silver, SM_METAL);
    mb.Lathe({0, 0, zd - 0.54f}, A, {{0, 0.07f}, {0.05f, 0.05f}}, 20, dark, SM_METAL);
    mb.Lathe({0.04f, 0.03f, zd - 0.64f}, F, {{0, 0.03f}, {0.05f, 0.03f}, {0.07f, 0.015f}}, 16, white, SM_PAINT);
    mb.Box({-0.05f, -0.03f, zd - 0.66f}, {0.03f, 0.03f, 0.025f}, dark, SM_METAL);
    for (int e = -1; e <= 1; e += 2) mb.Lathe({0.40f * e, -0.70f, -hz}, F, {{0, 0.03f}, {0.08f, 0.03f}, {0.20f, 0.075f}, {0.20f, 0.066f}}, 20, silver, SM_METAL);
    // イオンエンジンの面（+Y）: 4 台と中和器
    mb.Box({0, hy + 0.02f, 0.06f}, {0.40f, 0.02f, 0.40f}, silver, SM_METAL);
    mb.Box({0, hy + 0.045f, 0.06f}, {0.35f, 0.010f, 0.35f}, blk, SM_PAINT);
    for (int i = 0; i < 4; i++) {
        const Vector3 o = {i % 2 ? 0.165f : -0.165f, hy + 0.05f, 0.06f + (i / 2 ? 0.165f : -0.165f)};
        mb.Lathe(o, U, {{0, 0.095f}, {0.09f, 0.095f}, {0.10f, 0.08f}}, 30, silver, SM_METAL);
        mb.Disc({o.x, o.y + 0.102f, o.z}, U, 0.055f, 24, {92, 98, 116, 255}, SM_METAL);
        mb.Box({o.x + (i % 2 ? 0.125f : -0.125f), o.y + 0.06f, o.z}, {0.022f, 0.05f, 0.022f}, white, SM_PAINT);
    }
    // カプセルの面（-Y）: カプセルの受け台、恒星カメラ、放熱板、+Z を見る近赤外分光器 NIRS
    mb.Lathe({0, -hy, 0.10f}, D, {{0, 0.235f}, {0.02f, 0.235f}}, 40, silver, SM_METAL);
    for (int e = -1; e <= 1; e += 2) mb.Box({0.33f * e, -hy - 0.006f, -0.26f}, {0.12f, 0.006f, 0.16f}, osr, SM_METAL);
    mb.Box({0, -hy - 0.05f, -0.34f}, {0.09f, 0.05f, 0.09f}, blk, SM_METAL);
    mb.Lathe({0, -hy - 0.10f, -0.34f}, D, {{0, 0.06f}, {0.16f, 0.085f}, {0.16f, 0.075f}}, 22, dark, SM_PAINT);
    mb.Box({0.36f, -hy - 0.06f, 0.34f}, {0.08f, 0.06f, 0.18f}, blk, SM_METAL);
    mb.Lathe({0.36f, -hy - 0.06f, 0.52f}, A, {{0, 0.04f}, {0.06f, 0.04f}}, 16, silver, SM_METAL);
    // 下の面（+Z）: 採取筒（布の筒と金属の輪、先の広がった口）、カメラ AMICA、レーザー高度計 LIDAR、X 線の XRS、目印の球 3 つ、ローバ MINERVA
    const float ys = 0.0f;
    mb.Lathe({0, ys, hz}, A, {{0, 0.14f}, {0.06f, 0.12f}, {0.16f, 0.09f}}, 28, silver, SM_METAL);
    mb.Lathe({0, ys, hz + 0.16f}, A, {{0, 0.078f}, {0.74f, 0.078f}}, 26, {112, 92, 52, 255}, SM_PAINT);
    for (int k = 0; k < 6; k++) mb.Lathe({0, ys, hz + 0.18f + 0.138f * k}, A, {{0, 0.088f}, {0.020f, 0.088f}}, 26, silver, SM_METAL);
    mb.Revolve(0, ys, {{hz + 0.88f, 0.080f}, {hz + 0.93f, 0.105f}, {hz + 1.00f, 0.17f}, {hz + 1.005f, 0.15f}, {hz + 0.94f, 0.085f}}, 32, silver, SM_METAL);
    mb.Box({-0.30f, 0.34f, hz + 0.09f}, {0.10f, 0.13f, 0.09f}, gold2, SM_METAL);
    mb.Lathe({-0.30f, 0.34f, hz + 0.18f}, A, {{0, 0.055f}, {0.10f, 0.065f}, {0.10f, 0.055f}, {0.02f, 0.045f}}, 22, blk, SM_PAINT);
    mb.Box({0.30f, 0.34f, hz + 0.08f}, {0.11f, 0.13f, 0.08f}, gold, SM_METAL);
    mb.Lathe({0.30f, 0.34f, hz + 0.16f}, A, {{0, 0.075f}, {0.08f, 0.075f}, {0.08f, 0.065f}, {0.01f, 0.06f}}, 24, dark, SM_METAL);
    mb.Box({0.30f, -0.12f, hz + 0.05f}, {0.10f, 0.10f, 0.05f}, dark, SM_METAL);
    for (int k = 0; k < 3; k++) mb.Lathe({-0.36f, 0.02f - 0.15f * k, hz}, A, {{0, 0.055f}, {0.06f, 0.055f}, {0.09f, 0.03f}}, 18, white, SM_PAINT);
    mb.Lathe({-0.14f, -0.50f, hz}, A, {{0, 0.07f}, {0.12f, 0.07f}}, 6, cell, SM_PAINT);
    mb.Lathe({0.16f, -0.52f, hz}, A, {{0, 0.03f}, {0.05f, 0.03f}, {0.07f, 0.055f}, {0.11f, 0.045f}}, 18, white, SM_PAINT);
    // 2 液式の姿勢制御エンジン 12 基
    for (int a = -1; a <= 1; a += 2)
        for (int b = -1; b <= 1; b += 2) {
            for (int c = -1; c <= 1; c += 2) ThrusterPod(mb, {(hx + 0.03f) * a, 0.72f * b, 0.46f * c}, 0.036f, {{0, 0, (float)c}}, gold2);
            ThrusterPod(mb, {(hx + 0.03f) * a, (hy - 0.02f) * b, 0.0f}, 0.036f, {{0, (float)b, 0}}, gold2);
        }
}

// マンガルヤーン（Mars Orbiter Mission）。-Z が地球。寸法は ISRO の値: 本体 約 1.5 m の立方体、高利得アンテナの直径 2.2 m、太陽電池 1.4 × 1.8 m が 3 枚。
// 配置は ISRO の図と組み立ての写真から: 3 枚は本体の面（-X）と平行に並び、真ん中の板を軸で支える。アンテナは反対の面（+X）の下の端で開く。
// 観測装置とエンジンの細かい位置は目安
inline void MomParts(ShipMeshBuilder& mb, int model) {
    const Color foil = {206, 160, 62, 255}, seam = {168, 126, 44, 255}, metal = {166, 168, 174, 255}, dark = {46, 48, 54, 255}, white = {232, 232, 228, 255},
                silver = {196, 198, 204, 255}, blk = {28, 30, 34, 255}, cell = {34, 42, 78, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1};
    if (model == PM_MOM_WING) {   // +Y が受光面、-X が軸の向き
        mb.Lathe({-0.75f, 0, 0}, {-1, 0, 0}, {{0, 0.11f}, {0.05f, 0.11f}, {0.06f, 0.06f}, {0.16f, 0.06f}}, 22, silver, SM_METAL);
        for (int k = -1; k <= 1; k += 2) mb.OBox({-1.17f, 0, 0.26f * k}, {-0.30f, 0, 0.20f * k}, {0, 0.016f, 0}, {0.03f * k, 0, 0.05f}, blk, SM_METAL);
        mb.Box({-1.46f, 0, 0}, {0.03f, 0.022f, 0.80f}, blk, SM_METAL);
        for (int k = -1; k <= 1; k++) {
            const float z = 1.84f * k;
            SolarPanel(mb, {-2.20f, 0, z}, {0, 0, 0.90f}, {0.70f, 0, 0}, 18, 8, cell, {40, 40, 44, 255});
            for (int j = 0; j < 4; j++) mb.Lathe({-2.20f + (j % 2 ? 0.40f : -0.40f), 0.012f, z + (j / 2 ? 0.52f : -0.52f)}, {0, 1, 0}, {{0, 0.04f}, {0.012f, 0.04f}}, 14, silver, SM_METAL);
            if (k) for (float x : {-2.65f, -1.75f}) mb.Box({x, -0.004f, 0.92f * k}, {0.05f, 0.022f, 0.05f}, silver, SM_METAL);
            mb.Strut({-2.86f, -0.02f, z}, {-1.54f, -0.02f, z}, 0.010f, white, SM_PAINT);   // 裏の配線
        }
        return;
    }
    const float h = 0.75f;
    mb.Box({0, 0, 0}, {h, h, h}, foil, SM_METAL);
    for (int a = -1; a <= 1; a += 2) {
        for (int b = -1; b <= 1; b += 2) {
            mb.Strut({h * a, h * b, -h}, {h * a, h * b, h}, 0.016f, seam, SM_METAL);
            mb.Strut({h * a, -h, h * b}, {h * a, h, h * b}, 0.016f, seam, SM_METAL);
            mb.Strut({-h, h * a, h * b}, {h, h * a, h * b}, 0.016f, seam, SM_METAL);
        }
        for (int k = -1; k <= 1; k++) mb.Strut({0.38f * k, (h + 0.002f) * a, -h}, {0.38f * k, (h + 0.002f) * a, h}, 0.007f, seam, SM_METAL);
        mb.Box({-0.30f, (h + 0.012f) * a, 0.28f}, {0.26f, 0.012f, 0.34f}, white, SM_PAINT);   // 放熱板
    }
    // 上の面（-Z）: 燃料タンクの頭、星を見るカメラ、姿勢制御の輪、+X の縁に立つ板と中利得アンテナ
    mb.Revolve(-0.12f, 0, {{-h, 0.47f}, {-h - 0.12f, 0.46f}, {-h - 0.26f, 0.38f}, {-h - 0.36f, 0.24f}, {-h - 0.40f, 0.001f}}, 40, foil, SM_METAL);
    mb.Revolve(-0.12f, 0, {{-h, 0.52f}, {-h - 0.03f, 0.52f}, {-h - 0.03f, 0.46f}}, 40, seam, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {
        mb.Lathe({-0.50f, 0.52f * e, -h}, Vector3Normalize({-0.5f, 0.6f * e, -0.6f}), {{0, 0.06f}, {0.10f, 0.06f}, {0.26f, 0.11f}, {0.26f, 0.10f}}, 22, dark, SM_METAL);
        mb.Lathe({0.34f, 0.56f * e, -h}, F, {{0, 0.16f}, {0.05f, 0.16f}, {0.06f, 0.12f}, {0.08f, 0.04f}}, 28, {214, 206, 172, 255}, SM_PAINT);
    }
    {
        std::vector<Vector2> p = {{-0.72f, 0}, {0.72f, 0}, {0.28f, 0.62f}, {-0.28f, 0.62f}};   // 台形の板（y, 上への高さ）
        for (int s = 0; s < 2; s++) {
            const float x = 0.70f + 0.05f * s;
            mb.Quad({x, 0, -h - 0.31f}, {0, 0.28f, 0}, {0, 0, s ? 0.31f : -0.31f}, foil, SM_METAL);
            for (int e = -1; e <= 1; e += 2) mb.Face({x, 0.28f * e, -h}, {x, 0.72f * e, -h}, {x, 0.28f * e, -h - 0.62f}, {s ? 1.0f : -1.0f, 0, 0}, foil, SM_METAL);
        }
        for (size_t i = 1; i < 4; i++) mb.Strut({0.725f, p[i].x, -h - p[i].y}, {0.725f, p[(i + 1) % 4].x, -h - p[(i + 1) % 4].y}, 0.026f, seam, SM_METAL);
        mb.Lathe({0.62f, 0, -h - 0.50f}, F, {{0, 0.05f}, {0.16f, 0.05f}, {0.40f, 0.12f}, {0.40f, 0.108f}, {0.18f, 0.04f}}, 26, {198, 152, 70, 255}, SM_METAL);
        mb.Box({0.62f, 0, -h - 0.45f}, {0.09f, 0.09f, 0.05f}, metal, SM_METAL);
    }
    // 高利得アンテナ（裏は断熱材）。+X の面の下の端のヒンジで開く（打ち上げの時は面に沿って立てる）
    {
        if (model == PM_MOM_STOWED) {
            const Vector3 c = {h + 0.12f, 0, -0.45f};
            mb.Dish(c, {-1, 0, 0}, 1.10f, 0.26f, {206, 208, 212, 255}, SM_PAINT);
            mb.Lathe(c, {1, 0, 0}, {{-0.05f, 1.095f}, {-0.05f, 1.112f}, {0.012f, 1.108f}, {0.10f, 0.96f}, {0.19f, 0.64f}, {0.25f, 0.30f}, {0.27f, 0}}, 64, foil, SM_METAL);
            for (int e = -1; e <= 1; e += 2) {
                mb.Box({h + 0.05f, 0.42f * e, h - 0.10f}, {0.05f, 0.06f, 0.10f}, dark, SM_METAL);
                mb.Strut({h + 0.06f, 0.42f * e, h - 0.10f}, {c.x + 0.25f, 0.30f * e, c.z + 0.6f}, 0.030f, dark, SM_METAL);
                mb.Strut({c.x + 0.25f, 0.30f * e, c.z + 0.6f}, {c.x + 0.30f, 0.30f * e, c.z - 0.5f}, 0.022f, dark, SM_METAL);
            }
        } else {
        const Vector3 c = {2.02f, 0, h - 0.10f};
        mb.Dish(c, F, 1.10f, 0.26f, {206, 208, 212, 255}, SM_PAINT);
        mb.Revolve(c.x, c.y, {{c.z - 0.004f, 1.088f}, {c.z - 0.012f, 1.108f}, {c.z + 0.05f, 1.112f}, {c.z + 0.05f, 1.095f}}, 64, foil, SM_METAL);
        for (int e = -1; e <= 1; e += 2) {
            mb.Box({h + 0.05f, 0.42f * e, h - 0.10f}, {0.05f, 0.06f, 0.10f}, dark, SM_METAL);
            mb.Strut({h + 0.05f, 0.42f * e, h - 0.03f}, {c.x - 0.55f, 0.30f * e, c.z + 0.31f}, 0.030f, dark, SM_METAL);
            mb.Strut({c.x - 0.55f, 0.30f * e, c.z + 0.31f}, {c.x + 0.45f, 0.30f * e, c.z + 0.31f}, 0.022f, dark, SM_METAL);
        }
        }
        // 給電部は本体の側から皿を見下ろす（位置は目安）
        mb.Box({h + 0.06f, 0, -0.34f}, {0.06f, 0.10f, 0.08f}, metal, SM_METAL);
        mb.Lathe({h + 0.13f, 0, -0.30f}, Vector3Normalize({0.80f, 0, 1}), {{0, 0.05f}, {0.08f, 0.05f}, {0.22f, 0.10f}, {0.22f, 0.09f}}, 22, dark, SM_METAL);
    }
    if (model == PM_MOM_STOWED)   // 太陽電池 3 枚は -X の面に重ねてたたむ（面の間は推定）
        for (int k = 0; k < 3; k++) SolarPanel(mb, {-h - 0.07f - 0.045f * k, 0, 0.02f}, {0, 0, 0.90f}, {0, 0.70f, 0}, 18, 8, cell, {40, 40, 44, 255});
    // 観測装置（+Y の面）: カラーカメラ MCC、メタンの MSM、熱赤外の TIS。上の面の近くに MENCA、LAP
    mb.Box({0.42f, h + 0.02f, -0.18f}, {0.24f, 0.015f, 0.46f}, dark, SM_METAL);
    mb.Box({0.40f, h + 0.09f, -0.48f}, {0.08f, 0.06f, 0.08f}, silver, SM_METAL);
    mb.Lathe({0.40f, h + 0.15f, -0.48f}, {0, 1, 0}, {{0, 0.05f}, {0.10f, 0.05f}, {0.10f, 0.04f}, {0.01f, 0.035f}}, 20, dark, SM_PAINT);
    mb.Box({0.40f, h + 0.12f, -0.20f}, {0.12f, 0.09f, 0.10f}, {214, 184, 60, 255}, SM_METAL);
    for (int e = -1; e <= 1; e += 2) mb.Lathe({0.40f + 0.055f * e, h + 0.21f, -0.20f}, {0, 1, 0}, {{0, 0.04f}, {0.06f, 0.04f}, {0.06f, 0.032f}, {0.005f, 0.03f}}, 18, dark, SM_PAINT);
    mb.Box({0.40f, h + 0.10f, 0.12f}, {0.09f, 0.07f, 0.10f}, {214, 184, 60, 255}, SM_METAL);
    mb.Lathe({0.40f, h + 0.17f, 0.12f}, {0, 1, 0}, {{0, 0.055f}, {0.12f, 0.055f}, {0.12f, 0.045f}, {0.01f, 0.04f}}, 20, silver, SM_METAL);
    mb.Box({-0.30f, h + 0.07f, -0.36f}, {0.11f, 0.05f, 0.09f}, {214, 184, 60, 255}, SM_METAL);
    mb.Lathe({-0.30f, h + 0.05f, -0.47f}, F, {{0, 0.035f}, {0.16f, 0.035f}, {0.17f, 0.02f}}, 16, silver, SM_METAL);
    mb.Box({-0.62f, 0.05f, -h - 0.05f}, {0.05f, 0.12f, 0.05f}, metal, SM_METAL);
    // 下の面（+Z）: ロケットとつなぐ輪、440 N の主エンジン、22 N のエンジン 8 基、低利得アンテナ
    mb.Lathe({0, 0, h}, A, {{0, 0.47f}, {0.10f, 0.47f}, {0.10f, 0.435f}, {0.01f, 0.435f}}, 48, silver, SM_METAL);
    mb.Lathe({0, 0, h}, A, {{0, 0.43f}, {0.012f, 0.43f}}, 40, foil, SM_METAL);
    mb.Lathe({0, 0, h}, A, {{0, 0.09f}, {0.10f, 0.08f}, {0.16f, 0.035f}, {0.24f, 0.08f}, {0.36f, 0.13f}, {0.46f, 0.155f}, {0.46f, 0.145f}, {0.24f, 0.07f}, {0.17f, 0.02f}}, 32, {120, 112, 104, 255}, SM_NOZZLE);
    for (int a = -1; a <= 1; a += 2)
        for (int b = -1; b <= 1; b += 2) {
            mb.Strut({0.58f * a, 0.58f * b, h}, {0.70f * a, 0.70f * b, h + 0.16f}, 0.025f, metal, SM_METAL);
            ThrusterPod(mb, {0.70f * a, 0.70f * b, h + 0.17f}, 0.045f, {{0, 0, 1}, {(float)a, 0, 0}}, silver);
        }
    mb.Lathe({-0.35f, -0.60f, h}, A, {{0, 0.03f}, {0.20f, 0.03f}, {0.22f, 0.055f}, {0.28f, 0.045f}}, 16, {198, 152, 70, 255}, SM_METAL);
}

// 天問 1 号。-Z が地球、+Y が着陸機のカプセル。寸法は Li ほか 2021（Space Science Reviews）: 太陽電池を開いた全体 13.6 × 4.2 × 1.6 m、アンテナの直径 2.5 m、
// レーダーのアンテナ 5 m が 2 組、磁力計のブーム 3 m。六角の本体、カプセルと太陽電池の比は公表の図から読んだ値。レーダーのアンテナの付く所は目安
inline void Tianwen1Parts(ShipMeshBuilder& mb, int model) {
    const Color foil = {204, 164, 78, 255}, seam = {164, 128, 54, 255}, metal = {164, 166, 172, 255}, dark = {48, 50, 56, 255}, white = {234, 234, 230, 255},
                silver = {196, 198, 204, 255}, shell = {226, 226, 220, 255}, line = {186, 186, 182, 255}, tank = {112, 112, 118, 255};
    const Vector3 F = {0, 0, -1}, U = {0, 1, 0}, D = {0, -1, 0};
    if (model == PM_TIANWEN1_WING) {
        const float w = 1.38f, x0 = 6.80f - 3 * w;
        for (int e = -1; e <= 1; e += 2) {
            mb.Lathe({1.82f * e, 0, 0}, {(float)e, 0, 0}, {{0, 0.11f}, {0.08f, 0.11f}, {0.09f, 0.06f}, {0.20f, 0.06f}}, 22, silver, SM_METAL);
            for (int k = -1; k <= 1; k += 2) mb.Strut({2.00f * e, 0, 0.03f * k}, {x0 * e, 0, 0.72f * k}, 0.028f, dark, SM_METAL);
            mb.Strut({2.36f * e, 0, -0.42f}, {2.36f * e, 0, 0.42f}, 0.022f, dark, SM_METAL);
            mb.Strut({x0 * e, 0, -0.80f}, {x0 * e, 0, 0.80f}, 0.024f, dark, SM_METAL);
            for (int k = 0; k < 3; k++) {
                const float x = x0 + w * (k + 0.5f);
                SolarPanel(mb, {x * e, 0, 0}, {0, 0, 0.80f}, {w / 2 - 0.025f, 0, 0}, 16, 9, {30, 44, 92, 255}, {58, 58, 62, 255});
                for (int j = 0; j < 4; j++) mb.Lathe({(x + (j % 2 ? 0.44f : -0.44f)) * e, 0.012f, j / 2 ? 0.52f : -0.52f}, U, {{0, 0.04f}, {0.012f, 0.04f}}, 14, silver, SM_METAL);
                if (k) for (float z : {-0.55f, 0.55f}) mb.Box({(x0 + w * k) * e, 0, z}, {0.05f, 0.024f, 0.05f}, silver, SM_METAL);
            }
        }
        return;
    }
    // 六角の本体（±X が平らな面）
    const float R = 2.10f, yb = -0.72f, yt = 0.72f;
    auto hex = [&](int i, float r, float y) { const float a = PI / 6 + PI / 3 * i; return Vector3{r * cosf(a), y, r * sinf(a)}; };
    for (int i = 0; i < 6; i++) {
        const Vector3 a = hex(i, R, 0), b = hex(i + 1, R, 0), m = Vector3Scale(Vector3Add(a, b), 0.5f), h = Vector3Scale(Vector3Subtract(b, a), 0.5f), n = Vector3Normalize(m);
        mb.Quad(m, h, {0, -yt, 0}, foil, SM_METAL);
        mb.Face({0, yt, 0}, hex(i, R, yt), hex(i + 1, R, yt), U, foil, SM_METAL);
        mb.Face({0, yb, 0}, hex(i, R, yb), hex(i + 1, R, yb), D, foil, SM_METAL);
        mb.Strut(hex(i, R, yb), hex(i, R, yt), 0.026f, seam, SM_METAL);
        mb.Strut(hex(i, R, yt), hex(i + 1, R, yt), 0.026f, seam, SM_METAL);
        mb.Strut(hex(i, R, yb), hex(i + 1, R, yb), 0.034f, dark, SM_METAL);
        for (int k = -1; k <= 1; k++) {
            const Vector3 p = Vector3Add(Vector3Add(m, Vector3Scale(h, 0.5f * k)), Vector3Scale(n, 0.003f));
            mb.Strut(Vector3Add(p, {0, yb, 0}), Vector3Add(p, {0, yt, 0}), 0.008f, seam, SM_METAL);
        }
        // 放熱板と機器の箱
        if (fabsf(n.x) < 0.9f) {
            mb.OBox(Vector3Add(Vector3Add(m, Vector3Scale(h, 0.42f)), Vector3Scale(n, 0.012f)), Vector3Scale(h, 0.34f), {0, 0.42f, 0}, Vector3Scale(n, 0.012f), white, SM_PAINT);
            mb.OBox(Vector3Add(Vector3Add(m, Vector3Scale(h, -0.50f)), Vector3Add(Vector3Scale(n, 0.06f), {0, 0.30f, 0})), Vector3Scale(h, 0.16f), {0, 0.13f, 0}, Vector3Scale(n, 0.06f), dark, SM_METAL);
        }
        // 下の縁の姿勢制御エンジン
        const Vector3 t = hex(i, R - 0.16f, yb);
        for (int k = -1; k <= 1; k += 2)
            mb.Lathe(Vector3Add(t, Vector3Scale(Vector3Normalize(h), 0.09f * k)), D, {{0, 0.035f}, {0.07f, 0.025f}, {0.20f, 0.06f}, {0.20f, 0.054f}, {0.08f, 0.012f}}, 18, tank, SM_NOZZLE);
    }
    // 下: 燃料タンク 4 つと 3000 N の主エンジン
    for (int i = 0; i < 4; i++) {
        const float a = PI / 4 + PI / 2 * i;
        mb.Lathe({0.72f * cosf(a), yb, 0.72f * sinf(a)}, D, {{0, 0.58f}, {0.16f, 0.56f}, {0.32f, 0.47f}, {0.45f, 0.32f}, {0.53f, 0.14f}, {0.55f, 0.001f}}, 32, tank, SM_METAL);
    }
    mb.Lathe({0, yb, 0}, D, {{0, 0.36f}, {0.30f, 0.30f}, {0.40f, 0.12f}, {0.55f, 0.08f}, {0.66f, 0.14f}, {0.86f, 0.22f}, {1.08f, 0.27f}, {1.08f, 0.255f}, {0.66f, 0.12f}, {0.56f, 0.02f}}, 36, {92, 90, 92, 255}, SM_NOZZLE);
    // 着陸機と探査車を包むカプセル: 先の丸い白いカバーを外に、開き 70° の円錐の前面シールドを周回機の側に
    mb.Lathe({0, yt, 0}, U, {{0, 0.80f}, {0.16f, 0.80f}, {0.16f, 0.90f}}, 44, dark, SM_METAL);
    mb.Lathe({0, 0, 0}, U, {{0.74f, 0.40f}, {0.80f, 0.70f}, {1.10f, 1.52f}, {1.15f, 1.55f}}, 64, {150, 104, 66, 255}, SM_PAINT);
    mb.Lathe({0, 0, 0}, U, {{1.15f, 1.55f}, {1.20f, 1.55f}, {1.24f, 1.53f}, {1.60f, 1.46f}, {2.00f, 1.33f}, {2.36f, 1.15f}, {2.66f, 0.92f}, {2.88f, 0.66f}, {2.98f, 0.46f}, {3.03f, 0.36f}, {3.03f, 0.001f}}, 64, shell, SM_PAINT);
    for (int i = 0; i < 8; i++) {
        const float a = PI / 4 * i + 0.2f, c = cosf(a), s = sinf(a);
        mb.Strut({1.468f * c, 1.60f, 1.468f * s}, {1.338f * c, 2.00f, 1.338f * s}, 0.008f, line, SM_PAINT);
        if (i % 2) mb.Lathe({1.44f * c, 1.68f, 1.44f * s}, Vector3Normalize({c, 0.25f, s}), {{0, 0.07f}, {0.035f, 0.07f}, {0.035f, 0.05f}, {0.01f, 0.04f}}, 18, dark, SM_METAL);
        else mb.OBox({1.235f * c, 2.215f, 1.235f * s}, {-0.13f * s, 0, 0.13f * c}, Vector3Scale(Vector3Normalize({-0.5f * c, 1, -0.5f * s}), 0.14f), Vector3Scale(Vector3Normalize({c, 0.5f, s}), 0.02f), line, SM_PAINT);
    }
    // 高利得アンテナ（左右を切り落とした直径 2.5 m の皿）。2 軸の腕で本体の横に出る
    {
        const Vector3 c = {-1.35f, 0.04f, -2.55f};
        const float r = 1.25f, wx = 1.12f, dp = 0.34f;
        std::vector<std::vector<Vector3>> P;
        std::vector<std::vector<Color>> C;
        for (int i = 0; i <= 12; i++) {
            P.push_back({}); C.push_back({});
            for (int j = 0; j <= 56; j++) {
                const float a = 2 * PI * j / 56, q = std::min(r, std::min(wx / std::max(1e-3f, fabsf(cosf(a))), 0.90f / std::max(1e-3f, fabsf(sinf(a))))) * i / 12, x = q * cosf(a), y = q * sinf(a);
                P.back().push_back({c.x + x, c.y + y, c.z + dp * (1 - (x * x + y * y) / (r * r))});
                C.back().push_back({206, 208, 212, 255});
            }
        }
        mb.Grid(P, false, C, SM_PAINT);
        for (int j = 0; j < 56; j++) mb.Strut(P[12][j], P[12][j + 1], 0.016f, metal, SM_METAL);
        mb.Lathe({c.x, c.y, c.z + dp}, F, {{0, 0.09f}, {0.10f, 0.07f}, {0.42f, 0.04f}, {0.46f, 0.07f}, {0.52f, 0.06f}}, 22, white, SM_PAINT);
        for (int i = 0; i < 4; i++) {
            const float a = PI / 4 + PI / 2 * i;
            mb.Strut({c.x + 0.72f * cosf(a), c.y + 0.72f * sinf(a), c.z + 0.22f}, {c.x + 0.05f * cosf(a), c.y + 0.05f * sinf(a), c.z - 0.16f}, 0.013f, dark, SM_METAL);
        }
        mb.Lathe({c.x, c.y, c.z + dp + 0.01f}, {0, 0, 1}, {{0, 0.20f}, {0.12f, 0.16f}, {0.20f, 0.10f}}, 26, metal, SM_METAL);
        mb.Strut({c.x, c.y, c.z + dp + 0.18f}, {-0.95f, 0.04f, -1.60f}, 0.06f, metal, SM_METAL);
        mb.Box({-0.93f, 0.04f, -1.62f}, {0.14f, 0.14f, 0.10f}, silver, SM_METAL);
    }
    // 観測装置: 高解像度カメラ HiRIC と中解像度カメラ MoRIC（+Z の側の面）
    {
        const Vector3 n = {0.5f, 0, 0.866f}, s = {0.866f, 0, -0.5f};
        auto at = [&](float u, float y, float d) { return Vector3Add(Vector3Add(Vector3Scale(n, 1.82f + d), Vector3Scale(s, u)), {0, y, 0}); };
        mb.OBox(at(0.05f, 0.05f, 0.10f), Vector3Scale(s, 0.30f), {0, 0.40f, 0}, Vector3Scale(n, 0.10f), dark, SM_METAL);
        mb.Lathe(at(0.05f, 0.05f, 0.20f), n, {{0, 0.24f}, {0.30f, 0.24f}, {0.30f, 0.21f}, {0.03f, 0.20f}}, 36, {60, 52, 40, 255}, SM_PAINT);
        mb.OBox(at(-0.42f, -0.36f, 0.08f), Vector3Scale(s, 0.09f), {0, 0.09f, 0}, Vector3Scale(n, 0.08f), silver, SM_METAL);
        mb.Lathe(at(-0.42f, -0.36f, 0.16f), n, {{0, 0.06f}, {0.10f, 0.06f}, {0.10f, 0.05f}, {0.01f, 0.045f}}, 20, dark, SM_PAINT);
        for (int k = 0; k < 2; k++) mb.Lathe(at(0.62f, 0.45f - 0.34f * k, 0), Vector3Normalize(Vector3Add(n, {0, 0.5f, 0})), {{0, 0.06f}, {0.12f, 0.06f}, {0.30f, 0.12f}, {0.30f, 0.11f}}, 22, silver, SM_METAL);   // 恒星センサー
    }
    // レーダーのアンテナ（2.5 m の棒を 2 本ずつ、2 組）、磁力計のブーム、低利得アンテナ
    mb.Strut({-1.62f, yt, -0.60f}, {-2.10f, yt + 2.45f, -0.72f}, 0.016f, silver, SM_METAL);
    mb.Strut({0.30f, yb, -1.75f}, {0.34f, yb - 2.50f, -1.85f}, 0.016f, silver, SM_METAL);
    mb.Strut({-0.30f, yb, 1.75f}, {-0.34f, yb - 2.50f, 1.85f}, 0.016f, silver, SM_METAL);
    mb.Strut({1.62f, yt, 0.60f}, {2.10f, yt + 2.45f, 0.72f}, 0.016f, silver, SM_METAL);
    MastBoom(mb, {1.50f, yb + 0.10f, 1.05f}, {3.30f, yb - 0.70f, 3.30f}, 0.05f, 14, 0.006f, metal);
    mb.Box({3.30f, yb - 0.70f, 3.30f}, {0.06f, 0.06f, 0.06f}, white, SM_PAINT);
    mb.Box({2.42f, yb - 0.31f, 2.20f}, {0.05f, 0.05f, 0.05f}, white, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) mb.Lathe({1.55f, yt, -0.72f * e}, U, {{0, 0.05f}, {0.34f, 0.04f}, {0.36f, 0.08f}, {0.42f, 0.07f}, {0.44f, 0.001f}}, 18, white, SM_PAINT);
}

// あかつき。-Z が地球（平面アンテナ）、+X が太陽電池の軸。寸法は JAXA の値: 本体 1.04 × 1.45 × 1.40 m、太陽電池の端から端まで 5.1 m（1 枚 約 1.4 m²）。
// 平面アンテナの直径（約 0.9 m）、太陽電池の縦横の比、カメラの位置は JAXA の図と写真から読んだ目安
inline void AkatsukiParts(ShipMeshBuilder& mb, int model) {
    const Color foil = {188, 146, 60, 255}, seam = {146, 110, 42, 255}, metal = {164, 166, 172, 255}, dark = {40, 42, 48, 255}, white = {234, 232, 228, 255},
                silver = {198, 200, 206, 255}, osr = {206, 212, 220, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1}, U = {0, 1, 0};
    const float hx = 0.52f, hy = 0.70f, hz = 0.725f;
    if (model == PM_AKATSUKI_STOWED)   // 太陽電池は側面にたたむ（位置は推定）
        for (int e = -1; e <= 1; e += 2) {
            SolarPanel(mb, {(hx + 0.15f) * e, 0, 0}, {0, 0.51f * e, 0}, {0, 0, 0.70f}, 7, 14, {34, 36, 52, 255}, {52, 50, 48, 255});
            for (int a = -1; a <= 1; a += 2)
                for (int b = -1; b <= 1; b += 2) mb.Tube({hx * e, 0.30f * a, 0.42f * b}, {(hx + 0.18f) * e, 0.30f * a, 0.42f * b}, 0.03f, 12, silver, SM_METAL);
        }
    if (model == PM_AKATSUKI_WING) {
        for (int e = -1; e <= 1; e += 2) {
            mb.Lathe({hx * e, 0, 0}, {(float)e, 0, 0}, {{0, 0.09f}, {0.10f, 0.09f}, {0.11f, 0.045f}, {0.24f, 0.045f}}, 22, silver, SM_METAL);
            mb.Tube({0.74f * e, 0, 0}, {1.50f * e, 0, 0}, 0.028f, 12, dark, SM_METAL);
            mb.Box({1.49f * e, 0, 0}, {0.06f, 0.05f, 0.09f}, silver, SM_METAL);
            SolarPanel(mb, {2.04f * e, 0, 0}, {0, 0, 0.70f}, {0.51f, 0, 0}, 14, 7, {34, 36, 52, 255}, {52, 50, 48, 255});
            for (int j = 0; j < 4; j++) mb.Lathe({(2.04f + (j % 2 ? 0.30f : -0.30f)) * e, 0.012f, j / 2 ? 0.42f : -0.42f}, U, {{0, 0.028f}, {0.012f, 0.028f}}, 12, silver, SM_METAL);
        }
        return;
    }
    mb.Box({0, 0, 0}, {hx, hy, hz}, foil, SM_METAL);
    for (int a = -1; a <= 1; a += 2) {
        for (int b = -1; b <= 1; b += 2) {
            mb.Strut({hx * a, hy * b, -hz}, {hx * a, hy * b, hz}, 0.022f, silver, SM_METAL);
            mb.Strut({hx * a, -hy, hz * b}, {hx * a, hy, hz * b}, 0.016f, seam, SM_METAL);
            mb.Strut({-hx, hy * a, hz * b}, {hx, hy * a, hz * b}, 0.016f, seam, SM_METAL);
        }
        for (int k = -1; k <= 1; k++) mb.Strut({-hx, (hy + 0.002f) * a, 0.36f * k}, {hx, (hy + 0.002f) * a, 0.36f * k}, 0.007f, seam, SM_METAL);
        // 太陽電池の付く面（±X）は、いつも太陽と直角なので放熱板が並ぶ
        for (int i = -1; i <= 1; i += 2)
            for (int j = -1; j <= 1; j++) mb.Box({(hx + 0.010f) * a, 0.36f * i, 0.45f * j}, {0.010f, 0.27f, 0.20f}, osr, SM_PAINT);
        // 中利得アンテナ（ホーン）
        mb.Lathe({(hx + 0.02f) * a, 0.36f, -0.52f}, Vector3Normalize({(float)a, 0, -0.5f}), {{0, 0.045f}, {0.10f, 0.045f}, {0.24f, 0.10f}, {0.24f, 0.09f}}, 22, silver, SM_METAL);
    }
    // 地球の側の面: 送信用の平面アンテナと、受信用の小さい平面アンテナ
    mb.Lathe({-0.02f, -0.18f, -hz}, F, {{0, 0.32f}, {0.05f, 0.32f}, {0.06f, 0.44f}, {0.10f, 0.45f}, {0.105f, 0.44f}, {0.105f, 0.001f}}, 56, white, SM_PAINT);
    mb.Lathe({0.10f, 0.49f, -hz}, F, {{0, 0.11f}, {0.05f, 0.11f}, {0.06f, 0.15f}, {0.09f, 0.15f}, {0.092f, 0.001f}}, 32, white, SM_PAINT);
    // カメラの面（+Y）: 主エンジンの側から IR2・IR1・UVI・LIR が並び、LAC は別の縁。低利得アンテナの丸いふくらみ
    mb.Box({-0.32f, hy + 0.03f, 0.52f}, {0.16f, 0.03f, 0.16f}, white, SM_PAINT);
    mb.Box({-0.32f, hy + 0.065f, 0.52f}, {0.10f, 0.006f, 0.12f}, dark, SM_PAINT);
    mb.Box({-0.32f, hy + 0.03f, 0.14f}, {0.15f, 0.03f, 0.14f}, white, SM_PAINT);
    mb.Box({-0.32f, hy + 0.065f, 0.14f}, {0.09f, 0.006f, 0.10f}, dark, SM_PAINT);
    mb.Box({-0.32f, hy + 0.04f, -0.20f}, {0.10f, 0.04f, 0.10f}, dark, SM_METAL);
    mb.Lathe({-0.32f, hy + 0.08f, -0.20f}, U, {{0, 0.05f}, {0.06f, 0.05f}, {0.06f, 0.04f}, {0.005f, 0.036f}}, 20, silver, SM_METAL);
    mb.Lathe({-0.32f, hy, -0.52f}, U, {{0, 0.10f}, {0.16f, 0.10f}, {0.16f, 0.085f}, {0.02f, 0.08f}}, 28, dark, SM_PAINT);
    mb.Lathe({0.36f, hy, -0.50f}, U, {{0, 0.06f}, {0.14f, 0.06f}, {0.14f, 0.05f}, {0.02f, 0.045f}}, 20, dark, SM_PAINT);
    mb.Lathe({0.20f, hy, 0.18f}, U, {{0, 0.22f}, {0.06f, 0.21f}, {0.13f, 0.16f}, {0.17f, 0.08f}, {0.18f, 0.001f}}, 32, foil, SM_METAL);
    for (int e = -1; e <= 1; e += 2) mb.Lathe({0.30f, hy * e, 0.58f}, {0, (float)e, 0}, {{0, 0.03f}, {0.16f, 0.03f}, {0.18f, 0.055f}, {0.24f, 0.045f}, {0.26f, 0.001f}}, 18, white, SM_PAINT);
    // 反対の面（-Y）: 恒星センサー 2 台と放熱板
    mb.Box({0, -hy - 0.010f, 0.10f}, {0.36f, 0.010f, 0.38f}, osr, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) mb.Lathe({0.28f * e, -hy, -0.50f}, Vector3Normalize({0.5f * e, -1, 0}), {{0, 0.05f}, {0.10f, 0.05f}, {0.26f, 0.10f}, {0.26f, 0.09f}}, 22, silver, SM_METAL);
    // 主エンジンの面（+Z）: 500 N のセラミックのエンジンと、つなぐ輪、角の姿勢制御エンジン（23 N と 3 N）
    mb.Lathe({0, 0, hz}, A, {{0, 0.36f}, {0.06f, 0.36f}, {0.06f, 0.33f}, {0.01f, 0.33f}}, 44, silver, SM_METAL);
    mb.Lathe({0, 0, hz}, A, {{0, 0.325f}, {0.014f, 0.325f}}, 40, foil, SM_METAL);
    mb.Lathe({0, 0, hz}, A, {{0, 0.10f}, {0.06f, 0.09f}, {0.12f, 0.045f}, {0.20f, 0.09f}, {0.32f, 0.145f}, {0.44f, 0.175f}, {0.44f, 0.165f}, {0.20f, 0.08f}, {0.13f, 0.02f}}, 34, {196, 194, 188, 255}, SM_PAINT);
    for (int a = -1; a <= 1; a += 2)
        for (int b = -1; b <= 1; b += 2) {
            ThrusterPod(mb, {(hx + 0.05f) * a, (hy - 0.06f) * b, hz - 0.04f}, 0.040f, {{0, 0, 1}, {0, (float)b, 0}}, silver);
            ThrusterPod(mb, {(hx + 0.05f) * a, (hy - 0.06f) * b, -hz + 0.04f}, 0.040f, {{0, 0, -1}, {0, (float)b, 0}}, silver);
        }
}

// ヴィーナス・エクスプレス。-Z が大きいアンテナ HGA1 の面（機体の +X）、+Y が観測装置の面（+Z）、±X が太陽電池。寸法は ESA の値: 本体 1.5 × 1.8 × 1.4 m、
// HGA1 直径 1.3 m、HGA2 直径 0.3 m（反対の面）、太陽電池 5.7 m²、端から端まで約 8 m。配置は NAIF の座標の定義の図から。細かい部品は目安
inline void VenusExpressParts(ShipMeshBuilder& mb, int model) {
    const Color foil = {206, 158, 52, 255}, seam = {160, 118, 36, 255}, metal = {164, 166, 172, 255}, dark = {46, 48, 54, 255}, white = {234, 234, 230, 255},
                silver = {198, 200, 206, 255}, osr = {204, 210, 220, 255}, grey = {92, 92, 96, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1}, U = {0, 1, 0}, D = {0, -1, 0};
    const float hx = 0.90f, hy = 0.70f, hz = 0.75f;
    if (model == PM_VENUS_EXPRESS_WING) {
        for (int e = -1; e <= 1; e += 2) {
            mb.Lathe({hx * e, 0, 0}, {(float)e, 0, 0}, {{0, 0.10f}, {0.08f, 0.10f}, {0.09f, 0.05f}, {0.20f, 0.05f}}, 22, silver, SM_METAL);
            // 真ん中の抜けた台形の枠
            mb.Box({1.16f * e, 0, 0}, {0.10f, 0.018f, 0.20f}, grey, SM_PAINT);
            for (int k = -1; k <= 1; k += 2) {
                const Vector3 a = {1.22f * e, 0, 0.17f * k}, b = {1.58f * e, 0, 0.63f * k}, c = {2.08f * e, 0, 0.63f * k};
                mb.OBox(VLerp(a, b, 0.5f), Vector3Scale(Vector3Subtract(b, a), 0.54f), {0, 0.016f, 0}, Vector3Scale(Vector3Normalize({-0.46f * e, 0, 0.36f * k}), 0.09f), grey, SM_PAINT);
                mb.OBox(VLerp(b, c, 0.5f), Vector3Scale(Vector3Subtract(c, b), 0.5f), {0, 0.016f, 0}, {0, 0, 0.12f}, grey, SM_PAINT);
            }
            mb.Box({2.02f * e, 0, 0}, {0.07f, 0.017f, 0.74f}, grey, SM_PAINT);
            for (int k = 0; k < 2; k++) {
                const float x = 2.10f + 0.95f * (k + 0.5f);
                SolarPanel(mb, {x * e, 0, 0}, {0, 0, 0.75f}, {0.465f, 0, 0}, 12, 12, {44, 48, 104, 255}, {70, 70, 74, 255});
                for (int j = 0; j < 6; j++) mb.Quad({(x - 0.465f + 0.155f * (j + 0.5f)) * e, 0.020f, 0}, {0.030f, 0, 0}, {0, 0, 0.73f}, osr, SM_PAINT);   // セルの間の、熱を返す鏡の列
                mb.Box({x * e, 0.004f, 0}, {0.465f, 0.018f, 0.012f}, grey, SM_PAINT);
                for (float z : {-0.5f, 0.5f}) mb.Box({(2.10f + 0.95f * k) * e, 0, z}, {0.045f, 0.024f, 0.05f}, silver, SM_METAL);
            }
        }
        return;
    }
    mb.Box({0, 0, 0}, {hx, hy, hz}, foil, SM_METAL);
    for (int a = -1; a <= 1; a += 2) {
        for (int b = -1; b <= 1; b += 2) {
            mb.Strut({hx * a, hy * b, -hz}, {hx * a, hy * b, hz}, 0.018f, seam, SM_METAL);
            mb.Strut({hx * a, -hy, hz * b}, {hx * a, hy, hz * b}, 0.018f, seam, SM_METAL);
            mb.Strut({-hx, hy * a, hz * b}, {hx, hy * a, hz * b}, 0.018f, seam, SM_METAL);
        }
        for (int k = -1; k <= 1; k++) mb.Strut({0.45f * k, -hy, (hz + 0.002f) * a}, {0.45f * k, hy, (hz + 0.002f) * a}, 0.007f, seam, SM_METAL);
        // 太陽電池の付く面の放熱板
        for (int k = -1; k <= 1; k += 2) mb.Box({(hx + 0.010f) * a, -0.10f, 0.42f * k}, {0.010f, 0.48f, 0.24f}, osr, SM_PAINT);
        mb.Box({0.32f * a, -0.50f, -hz - 0.010f}, {0.28f, 0.14f, 0.010f}, osr, SM_PAINT);
    }
    // HGA1（-Z）。少し上へ 5° 傾く
    {
        const Vector3 d = Vector3Normalize({0, 0.087f, -1}), c = {0, 0.12f, -hz - 0.36f};
        auto along = [&](float s) { return Vector3Add(c, Vector3Scale(d, s)); };
        mb.Lathe({0, 0.09f, -hz}, d, {{0, 0.24f}, {0.13f, 0.18f}}, 28, metal, SM_METAL);
        mb.Dish(c, d, 0.65f, 0.20f, {150, 150, 154, 255}, SM_PAINT);
        mb.Lathe(c, d, {{-0.02f, 0.655f}, {0.008f, 0.658f}, {0.008f, 0.640f}}, 56, dark, SM_METAL);
        mb.Lathe(along(0.24f), d, {{0, 0.05f}, {0.02f, 0.085f}, {0.05f, 0.08f}, {0.07f, 0.04f}}, 24, {96, 66, 48, 255}, SM_METAL);
        for (int i = 0; i < 3; i++) {
            const float a = 2.094f * i + PI / 2;
            const Vector3 r = {cosf(a), sinf(a), 0};
            mb.Strut(Vector3Add(along(-0.10f), Vector3Scale(r, 0.46f)), Vector3Add(along(0.25f), Vector3Scale(r, 0.06f)), 0.011f, dark, SM_METAL);
        }
    }
    // HGA2（+Z、反対の面の上の端）
    {
        const Vector3 c = {-0.42f, hy + 0.10f, hz + 0.22f};
        mb.Strut({-0.42f, hy - 0.10f, hz}, {-0.42f, hy + 0.08f, hz + 0.14f}, 0.030f, metal, SM_METAL);
        mb.Dish(c, A, 0.15f, 0.045f, {150, 150, 154, 255}, SM_PAINT);
        mb.Lathe(Vector3Add(c, {0, 0, -0.045f}), A, {{0, 0.016f}, {0.10f, 0.014f}, {0.11f, 0.03f}, {0.12f, 0.028f}}, 16, dark, SM_METAL);
    }
    // 観測装置の面（+Y）: カメラ VMC、分光の VIRTIS・PFS・SPICAV、プラズマの ASPERA、磁力計 VMAG の 1 m のブーム
    mb.Box({0, hy + 0.012f, 0}, {hx - 0.05f, 0.012f, hz - 0.05f}, {54, 54, 60, 255}, SM_PAINT);
    mb.Box({0.50f, hy + 0.14f, 0.38f}, {0.24f, 0.12f, 0.24f}, foil, SM_METAL);                          // VIRTIS
    mb.Lathe({0.42f, hy + 0.26f, 0.34f}, U, {{0, 0.09f}, {0.12f, 0.09f}, {0.12f, 0.075f}, {0.01f, 0.07f}}, 24, dark, SM_PAINT);
    mb.Lathe({0.62f, hy + 0.26f, 0.44f}, U, {{0, 0.05f}, {0.09f, 0.05f}, {0.09f, 0.04f}, {0.01f, 0.036f}}, 18, dark, SM_PAINT);
    mb.Box({-0.05f, hy + 0.13f, 0.36f}, {0.20f, 0.11f, 0.22f}, silver, SM_METAL);                       // PFS
    mb.Lathe({-0.05f, hy + 0.24f, 0.36f}, U, {{0, 0.10f}, {0.08f, 0.10f}, {0.08f, 0.085f}, {0.01f, 0.08f}}, 24, dark, SM_PAINT);
    mb.Box({0.46f, hy + 0.10f, -0.32f}, {0.22f, 0.08f, 0.18f}, foil, SM_METAL);                         // SPICAV
    for (int k = -1; k <= 1; k++) mb.Box({0.46f + 0.13f * k, hy + 0.185f, -0.32f}, {0.045f, 0.010f, 0.07f}, dark, SM_PAINT);
    mb.Box({-0.06f, hy + 0.08f, -0.30f}, {0.09f, 0.06f, 0.10f}, silver, SM_METAL);                       // VMC
    for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) mb.Lathe({-0.06f + 0.04f * a, hy + 0.14f, -0.30f + 0.045f * b}, U, {{0, 0.028f}, {0.07f, 0.028f}, {0.07f, 0.022f}, {0.005f, 0.02f}}, 14, dark, SM_PAINT);
    mb.Box({-0.62f, hy + 0.12f, 0.10f}, {0.10f, 0.10f, 0.10f}, white, SM_PAINT);                         // ASPERA
    mb.Lathe({-0.62f, hy + 0.22f, 0.10f}, U, {{0, 0.07f}, {0.05f, 0.09f}, {0.10f, 0.07f}, {0.11f, 0.001f}}, 22, silver, SM_METAL);
    mb.Tube({-0.72f, hy, -0.50f}, {-0.98f, hy + 0.97f, -0.62f}, 0.014f, 10, dark, SM_METAL);
    mb.Box({-0.98f, hy + 0.98f, -0.62f}, {0.035f, 0.035f, 0.035f}, silver, SM_METAL);
    mb.Lathe({0.70f, hy, -0.60f}, U, {{0, 0.03f}, {0.34f, 0.022f}, {0.36f, 0.04f}, {0.42f, 0.03f}}, 16, white, SM_PAINT);   // 低利得アンテナ
    for (int e = -1; e <= 1; e += 2) mb.Lathe({0.30f * e, -0.05f, hz}, Vector3Normalize({0.6f * e, 0.3f, 1}), {{0, 0.06f}, {0.12f, 0.06f}, {0.28f, 0.11f}, {0.28f, 0.10f}}, 22, silver, SM_METAL);   // 恒星センサー
    // 下の面（-Y）: 400 N の主エンジンと、角の 10 N のエンジン 8 基、つなぐ輪
    mb.Lathe({0, -hy, 0}, D, {{0, 0.48f}, {0.08f, 0.48f}, {0.08f, 0.45f}, {0.01f, 0.45f}}, 48, silver, SM_METAL);
    mb.Lathe({0, -hy, 0}, D, {{0, 0.445f}, {0.014f, 0.445f}}, 44, foil, SM_METAL);
    mb.Lathe({0, -hy, 0}, D, {{0, 0.10f}, {0.06f, 0.09f}, {0.12f, 0.035f}, {0.20f, 0.08f}, {0.34f, 0.13f}, {0.44f, 0.15f}, {0.44f, 0.14f}, {0.20f, 0.07f}, {0.13f, 0.02f}}, 32, {112, 106, 100, 255}, SM_NOZZLE);
    mb.Lathe({0.30f, -hy, 0.62f}, D, {{0, 0.03f}, {0.30f, 0.022f}, {0.32f, 0.04f}, {0.38f, 0.03f}}, 16, white, SM_PAINT);
    for (int a = -1; a <= 1; a += 2)
        for (int b = -1; b <= 1; b += 2) {
            mb.Box({(hx - 0.06f) * a, -hy - 0.07f, (hz - 0.04f) * b}, {0.075f, 0.08f, 0.075f}, white, SM_PAINT);
            for (int k = -1; k <= 1; k += 2) mb.Lathe({(hx - 0.06f) * a + 0.035f * k, -hy - 0.15f, (hz - 0.04f) * b}, D, {{0, 0.012f}, {0.03f, 0.012f}, {0.10f, 0.030f}, {0.10f, 0.026f}, {0.04f, 0.006f}}, 14, dark, SM_NOZZLE);
        }
}

// MMX。-Z が大きいアンテナの面（機体の +X）、+Y が主エンジンの側（+Z）、-Y が着陸脚の側、±X が太陽電池。寸法は JAXA の Press Kit（2026 年）: 高さ 5.3 m、奥行き 4.5 m、
// 幅 9.0 m。3 つのモジュール・アンテナ・太陽電池・脚の大きさと位置は、同じ資料の 3 面の図から読んだ値。収納時の脚と太陽電池のたたみ方は公表されていないので目安
const float MMX_WING_Y = -0.72f, MMX_WING_Z = -0.70f;
inline void MmxParts(ShipMeshBuilder& mb, int model) {
    const Color foil = {206, 170, 54, 255}, seam = {158, 124, 36, 255}, amber = {190, 104, 40, 255}, metal = {164, 166, 172, 255}, dark = {38, 40, 44, 255},
                white = {232, 232, 228, 255}, silver = {198, 200, 206, 255}, leg = {44, 44, 48, 255}, cell = {38, 36, 46, 255}, back = {150, 152, 156, 255}, nozzle = {120, 112, 100, 255};
    const Vector3 F = {0, 0, -1}, A = {0, 0, 1}, U = {0, 1, 0}, D = {0, -1, 0};
    if (model == PM_MMX_WING) {
        for (int e = -1; e <= 1; e += 2) {
            mb.Box({1.82f * e, 0, 0}, {0.14f, 0.13f, 0.13f}, dark, SM_METAL);
            mb.Tube({1.90f * e, 0, 0}, {2.14f * e, 0, 0}, 0.045f, 14, silver, SM_METAL);
            for (int k = -1; k <= 1; k++) {
                const float z = 1.44f * k;
                SolarPanel(mb, {3.315f * e, 0, z}, {0, 0, 0.70f}, {1.185f, 0, 0}, 12, 20, cell, back);
                mb.Box({3.315f * e, 0.006f, z}, {0.014f, 0.016f, 0.70f}, silver, SM_METAL);
                for (int j = 0; j < 4; j++) mb.Lathe({(3.315f + (j % 2 ? 0.72f : -0.72f)) * e, 0.012f, z + (j / 2 ? 0.40f : -0.40f)}, U, {{0, 0.04f}, {0.014f, 0.04f}}, 14, silver, SM_METAL);
                if (k) for (float x : {2.55f, 4.05f}) mb.Box({x * e, 0, 0.72f * k}, {0.05f, 0.026f, 0.05f}, silver, SM_METAL);
            }
        }
        return;
    }
    const bool stowed = model == PM_MMX_STOWED;
    // 往路モジュール: 円筒、±X の 2 組の金色のタンク、±Z の細長い銀色のタンク、主エンジン 4 基
    mb.Lathe({0, 0.02f, 0}, U, {{0, 0.80f}, {0.10f, 0.80f}, {0.10f, 0.64f}, {0.16f, 0.62f}, {1.95f, 0.62f}, {2.00f, 0.72f}, {2.08f, 0.72f}, {2.08f, 0.001f}}, 48, foil, SM_METAL);
    for (int k = 1; k < 6; k++) mb.Lathe({0, 0.02f + 0.33f * k, 0}, U, {{0, 0.622f}, {0.008f, 0.632f}, {0.016f, 0.622f}}, 48, seam, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {
        for (int k = -1; k <= 1; k += 2) mb.Lathe({0.84f * e, 0.78f, 0.27f * k}, U, {{0, 0.001f}, {0.03f, 0.13f}, {0.10f, 0.22f}, {0.20f, 0.25f}, {0.60f, 0.25f}, {0.70f, 0.22f}, {0.77f, 0.13f}, {0.80f, 0.001f}}, 30, amber, SM_METAL);
        for (float y : {0.92f, 1.44f}) mb.Box({0.68f * e, y, 0}, {0.06f, 0.03f, 0.50f}, dark, SM_METAL);
        mb.Lathe({0, 0.24f, 0.82f * e}, U, {{0, 0.001f}, {0.03f, 0.10f}, {0.10f, 0.17f}, {0.18f, 0.19f}, {1.28f, 0.19f}, {1.36f, 0.17f}, {1.43f, 0.10f}, {1.46f, 0.001f}}, 30, silver, SM_METAL);
        for (float y : {0.50f, 1.34f}) mb.Box({0, y, 0.68f * e}, {0.20f, 0.025f, 0.06f}, dark, SM_METAL);
        for (int k = -1; k <= 1; k += 2) {
            const Vector3 o = {0.62f * e, 1.92f, 0.62f * k};
            mb.Strut({0.40f * e, 1.70f, 0.40f * k}, o, 0.035f, dark, SM_METAL);
            mb.Strut({0.44f * e, 2.05f, 0.44f * k}, o, 0.025f, dark, SM_METAL);
            mb.Lathe(o, U, {{-0.12f, 0.06f}, {0.06f, 0.06f}, {0.12f, 0.03f}, {0.24f, 0.07f}, {0.44f, 0.13f}, {0.72f, 0.18f}, {0.72f, 0.172f}, {0.24f, 0.06f}, {0.13f, 0.02f}}, 28, nozzle, SM_METAL);
        }
    }
    // 復路モジュール: 八角の本体（-1.55 から 0）、角の復路用エンジン 4 基
    {
        std::vector<Vector3> lo, hi;
        const float P[8][2] = {{1.30f, -0.62f}, {1.30f, 0.62f}, {0.66f, 1.32f}, {-0.66f, 1.32f}, {-1.30f, 0.62f}, {-1.30f, -0.62f}, {-0.66f, -1.32f}, {0.66f, -1.32f}};
        for (auto& p : P) { lo.push_back({p[0], -1.52f, p[1]}); hi.push_back({p[0], 0.02f, p[1]}); }
        for (int i = 0; i < 8; i++) {
            const int j = (i + 1) % 8;
            const Vector3 m = Vector3Scale(Vector3Add(Vector3Add(lo[i], lo[j]), Vector3Add(hi[i], hi[j])), 0.25f), a = Vector3Scale(Vector3Subtract(lo[j], lo[i]), 0.5f), n = Vector3Normalize({m.x, 0, m.z});
            mb.Quad(m, a, {0, -0.77f, 0}, foil, SM_METAL);
            mb.Face({0, 0.02f, 0}, hi[i], hi[j], U, foil, SM_METAL);
            mb.Face({0, -1.52f, 0}, lo[i], lo[j], D, foil, SM_METAL);
            mb.Strut(lo[i], hi[i], 0.022f, seam, SM_METAL);
            mb.Strut(hi[i], hi[j], 0.022f, seam, SM_METAL);
            mb.Strut(lo[i], lo[j], 0.022f, seam, SM_METAL);
            for (int k = -1; k <= 1; k++) {
                const Vector3 p = Vector3Add(Vector3Add(m, Vector3Scale(a, 0.5f * k)), Vector3Scale(n, 0.003f));
                mb.Strut(Vector3Add(p, {0, -0.77f, 0}), Vector3Add(p, {0, 0.77f, 0}), 0.007f, seam, SM_METAL);
            }
        }
        for (int e = -1; e <= 1; e += 2) {
            mb.Box({1.42f * e, -0.70f, 0.45f}, {0.12f, 0.46f, 0.34f}, dark, SM_METAL);                              // 機器の箱と放熱板
            mb.Box({1.545f * e, -0.70f, 0.45f}, {0.010f, 0.42f, 0.30f}, silver, SM_METAL);
            mb.Box({0.62f * e, -0.45f, -1.33f}, {0.20f, 0.26f, 0.016f}, white, SM_PAINT);
            for (int k = -1; k <= 1; k += 2) {
                const Vector3 o = {1.04f * e, 0.10f, 1.04f * k};
                mb.Strut({0.90f * e, 0, 0.90f * k}, o, 0.04f, dark, SM_METAL);
                mb.Lathe(o, U, {{-0.10f, 0.05f}, {0.05f, 0.05f}, {0.10f, 0.025f}, {0.20f, 0.06f}, {0.36f, 0.11f}, {0.54f, 0.145f}, {0.54f, 0.138f}, {0.20f, 0.05f}, {0.11f, 0.015f}}, 26, nozzle, SM_METAL);
                ThrusterPod(mb, {1.52f * e, -0.05f, 0.95f * k}, 0.055f, {{(float)e, 0, 0}, {0, 1, 0}, {0, 0, (float)k}}, silver);
                mb.Strut({1.10f * e, -0.05f, 0.85f * k}, {1.48f * e, -0.05f, 0.95f * k}, 0.03f, dark, SM_METAL);
            }
        }
    }
    // 高利得アンテナ（直径 約 1.6 m、黒い皿）と、その上の横に出る中利得アンテナ（約 0.85 m）
    auto dish = [&](Vector3 c, float r, float dp) {
        mb.Dish(c, F, r, dp, {58, 58, 62, 255}, SM_PAINT);
        mb.Revolve(c.x, c.y, {{c.z - 0.004f, r - 0.012f}, {c.z - 0.010f, r + 0.004f}, {c.z + 0.02f, r + 0.006f}, {c.z + 0.018f, r - 0.012f}}, 56, dark, SM_METAL);
        mb.Lathe({c.x, c.y, c.z + dp}, F, {{0, 0.09f * r}, {0.02f, 0.05f * r}}, 16, metal, SM_METAL);
        const float zf = c.z - 0.40f * r;
        mb.Lathe({c.x, c.y, zf}, F, {{0, 0.05f * r}, {0.02f, 0.14f * r}, {0.06f, 0.12f * r}, {0.10f, 0.05f * r}}, 22, foil, SM_METAL);
        for (int i = 0; i < 3; i++) {
            const float a = 2.094f * i + PI / 2;
            mb.Strut({c.x + 0.62f * r * cosf(a), c.y + 0.62f * r * sinf(a), c.z + dp * 0.60f}, {c.x + 0.06f * r * cosf(a), c.y + 0.06f * r * sinf(a), zf}, 0.011f, dark, SM_METAL);
        }
    };
    mb.Lathe({0, -0.72f, -1.32f}, F, {{0, 0.26f}, {0.10f, 0.20f}}, 28, metal, SM_METAL);
    dish({0, -0.72f, -1.62f}, 0.785f, 0.20f);
    mb.Strut({0.40f, 0, -0.95f}, {0.52f, 0.50f, -1.22f}, 0.045f, dark, SM_METAL);
    mb.Box({0.52f, 0.52f, -1.22f}, {0.09f, 0.09f, 0.07f}, metal, SM_METAL);
    dish({0.52f, 0.55f, -1.42f}, 0.425f, 0.11f);
    // 試料を持ち帰るカプセル SRC（大きいアンテナの反対の面）
    mb.Lathe({0, -1.45f, 1.28f}, A, {{0, 0.38f}, {0.46f, 0.38f}, {0.46f, 0.36f}}, 36, amber, SM_METAL);
    mb.Lathe({0, -1.45f, 1.74f}, A, {{0, 0.33f}, {0.04f, 0.33f}, {0.12f, 0.29f}, {0.22f, 0.18f}, {0.28f, 0.001f}}, 36, foil, SM_METAL);
    // 探査モジュール: 観測装置を並べた台。カメラ TENGOO・OROCHI、分光計 MIRS・MEGANE、LIDAR、MSA、ローバー IDEFIX、採取装置
    mb.Prism({0, -1.80f, 0}, {0, -1.52f, 0}, 1.22f, 8, PI / 8, foil, SM_METAL);
    mb.Box({-0.15f, -1.83f, 0.15f}, {0.62f, 0.03f, 0.55f}, white, SM_PAINT);
    mb.Box({0.0f, -1.98f, -0.52f}, {0.26f, 0.175f, 0.22f}, dark, SM_METAL);                                   // ローバー IDEFIX
    for (int e = -1; e <= 1; e += 2) for (int k = -1; k <= 1; k += 2) mb.Lathe({0.27f * e, -2.00f, -0.52f + 0.13f * k}, {(float)e, 0, 0}, {{0, 0.10f}, {0.04f, 0.10f}, {0.045f, 0.04f}}, 20, silver, SM_METAL);
    mb.Box({0.62f, -1.98f, -0.38f}, {0.20f, 0.15f, 0.18f}, leg, SM_METAL);                                      // OROCHI
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) mb.Lathe({0.62f + 0.11f * (i - 1), -2.13f, -0.38f + 0.10f * (j - 1)}, D, {{0, 0.032f}, {0.05f, 0.032f}, {0.05f, 0.026f}, {0.005f, 0.024f}}, 14, dark, SM_PAINT);
    mb.Lathe({-0.72f, -1.80f, -0.40f}, D, {{0, 0.14f}, {0.42f, 0.14f}, {0.42f, 0.12f}, {0.03f, 0.115f}}, 28, amber, SM_METAL);   // TENGOO
    mb.Box({-0.68f, -1.93f, 0.08f}, {0.16f, 0.11f, 0.14f}, amber, SM_METAL);                                     // MEGANE
    mb.Lathe({-0.68f, -2.04f, 0.08f}, D, {{0, 0.09f}, {0.16f, 0.09f}, {0.18f, 0.06f}}, 20, silver, SM_METAL);
    mb.Box({-0.66f, -1.92f, 0.52f}, {0.14f, 0.10f, 0.13f}, silver, SM_METAL);                                    // LIDAR
    mb.Lathe({-0.66f, -2.02f, 0.52f}, D, {{0, 0.10f}, {0.14f, 0.10f}, {0.14f, 0.085f}, {0.01f, 0.08f}}, 24, dark, SM_PAINT);
    mb.Box({0.95f, -1.93f, 0.02f}, {0.13f, 0.11f, 0.18f}, dark, SM_METAL);                                       // MIRS
    mb.Box({-0.05f, -1.94f, -1.02f}, {0.12f, 0.12f, 0.10f}, amber, SM_METAL);                                    // MSA
    mb.Lathe({0.10f, -1.80f, 0.30f}, D, {{0, 0.09f}, {0.40f, 0.09f}, {0.42f, 0.055f}, {0.62f, 0.055f}, {0.62f, 0.04f}}, 24, silver, SM_METAL);   // 採取装置 C-SMP の筒と腕
    mb.Strut({0.45f, -1.90f, 0.60f}, {0.05f, -2.08f, 0.12f}, 0.045f, leg, SM_METAL);
    mb.Strut({0.05f, -2.08f, 0.12f}, {0.52f, -2.10f, 0.05f}, 0.040f, leg, SM_METAL);
    mb.Lathe({0.45f, -1.80f, 0.60f}, D, {{0, 0.08f}, {0.15f, 0.08f}, {0.16f, 0.04f}}, 20, dark, SM_METAL);
    mb.Box({0.52f, -2.10f, 0.05f}, {0.06f, 0.06f, 0.06f}, metal, SM_METAL);
    // 着陸脚 4 本（太い 1 本と細い 2 本で 1 つの足を支える）
    for (int a = -1; a <= 1; a += 2)
        for (int b = -1; b <= 1; b += 2) {
            const float s = stowed ? 1.42f : 1.98f;
            const Vector3 foot = {s * a, -2.58f, s * b}, top = {1.00f * a, -1.38f, 1.00f * b}, l1 = {1.08f * a, -1.70f, 0.30f * b}, l2 = {0.30f * a, -1.70f, 1.08f * b};
            mb.Strut(top, foot, 0.050f, leg, SM_METAL);
            mb.Strut(top, VLerp(top, foot, 0.45f), 0.072f, leg, SM_METAL);
            mb.Strut(l1, foot, 0.034f, leg, SM_METAL);
            mb.Strut(l2, foot, 0.034f, leg, SM_METAL);
            for (Vector3 p : {top, l1, l2}) mb.Box(p, {0.07f, 0.06f, 0.07f}, metal, SM_METAL);
            mb.Lathe({foot.x, -2.65f, foot.z}, U, {{0, 0.001f}, {0, 0.17f}, {0.03f, 0.21f}, {0.05f, 0.21f}, {0.07f, 0.10f}, {0.13f, 0.06f}}, 28, {206, 208, 212, 255}, SM_PAINT);
        }
    if (stowed)   // 打ち上げの間は、3 枚を重ねて本体の横にたたむ
        for (int e = -1; e <= 1; e += 2) {
            mb.Box({1.62f * e, MMX_WING_Y, MMX_WING_Z}, {0.09f, 0.11f, 0.11f}, dark, SM_METAL);
            for (int k = 0; k < 3; k++) {
                if (e > 0) SolarPanel(mb, {(1.72f + 0.045f * k), MMX_WING_Y + 0.10f, -0.05f}, {0, 1.185f, 0}, {0, 0, 0.70f}, 20, 12, cell, back);
                else SolarPanel(mb, {-(1.72f + 0.045f * k), MMX_WING_Y + 0.10f, -0.05f}, {0, 0, 0.70f}, {0, 1.185f, 0}, 12, 20, cell, back);
            }
        }
}

// チャンドラヤーン 3 号（ISRO の値: 着陸機の本体 2.0 × 2.0 × 1.166 m、800 N のエンジン 4 基、58 N のスラスタ 8 基、440 N のエンジンの推進モジュール）。
// 形と配置は ISRO の多面図から読んだ目安。着陸機は -Z が上で、原点は脚の下の端の 2 m 上（地表に残る探査機を置く高さ）。
// 図の軸: +Yaw が +Y（計器の面）、-Yaw が -Y（探査車の出る斜面）、+Pitch が -X（推進モジュールの太陽電池の側）
inline void Chandrayaan3Parts(ShipMeshBuilder& mb, int model) {
    const Color foil = {206, 160, 66, 255}, seam = {150, 110, 40, 255}, grey = {168, 171, 178, 255}, dark = {58, 60, 66, 255}, white = {228, 228, 222, 255},
                cell = {26, 34, 78, 255}, tank = {214, 178, 74, 255}, wheel = {150, 92, 50, 255}, carbon = {52, 53, 58, 255}, copper = {168, 104, 52, 255};
    const Vector3 U = {0, 0, -1}, D = {0, 0, 1};
    auto lander = [&](float dz) {   // dz: -Z へずらす量
        const float zb = 0.95f - dz, zt = zb - 1.166f;                  // 本体の底と上面
        auto ring = [&](float z, float h, float c) {
            return std::vector<Vector3>{{h, -h + c, z}, {h, h - c, z}, {h - c, h, z}, {-h + c, h, z}, {-h, h - c, z}, {-h, -h + c, z}, {-h + c, -h, z}, {h - c, -h, z}};
        };
        const auto lo = ring(zb, 1.0f, 0.3f), hi = ring(zt, 0.80f, 0.26f);
        for (int i = 0; i < 8; i++) {                                   // 下へ広がる八角の本体
            const int j = (i + 1) % 8;
            const Vector3 out = Vector3Normalize({lo[i].x + lo[j].x, lo[i].y + lo[j].y, -0.35f});
            mb.Face(lo[i], lo[j], hi[j], out, foil, SM_METAL);
            mb.Face(lo[i], hi[j], hi[i], out, foil, SM_METAL);
            mb.Face(lo[i], lo[j], {0, 0, zb}, D, dark, SM_METAL);
            mb.Face(hi[i], hi[j], {0, 0, zt}, U, grey, SM_PAINT);
            mb.Strut(Vector3Scale(lo[i], 1.0f), hi[i], 0.012f, seam, SM_METAL);
            mb.Strut(hi[i], hi[j], 0.014f, dark, SM_METAL);
            mb.Strut(lo[i], lo[j], 0.014f, dark, SM_METAL);
        }
        // 太陽電池: ±X の面は 1 枚、計器の面（+Y）は中央を空けた 2 枚
        for (int e = -1; e <= 1; e += 2) {
            const Vector3 b = Vector3Scale({0.24f * e, 0, 1.25f}, 0.5f);
            SolarPanel(mb, {0.985f * e, 0, (zb + zt) / 2 + 0.03f}, e > 0 ? Vector3{0, 0.92f, 0} : Vector3{0, -0.92f, 0}, b, 12, 8, cell, white);
            SolarPanel(mb, {0.54f * e, 0.965f, (zb + zt) / 2 + 0.05f}, {-0.30f, 0, 0}, {0, 0.105f, 0.54f}, 4, 7, cell, white);
        }
        // 計器の面: 腕の先の速度を測るカメラ、土に刺す温度計 ChaSTE、Ka バンド高度計のアンテナ
        mb.OBox({0.0f, 1.08f, zt + 0.16f}, {0.05f, 0, 0}, {0, 0.24f, 0}, {0, 0, 0.05f}, grey, SM_METAL);
        mb.Box({0, 1.36f, zt + 0.17f}, {0.05f, 0.06f, 0.05f}, dark, SM_METAL);
        mb.Lathe({0, 1.36f, zt + 0.22f}, D, {{0, 0.03f}, {0.05f, 0.035f}}, 12, {28, 28, 32, 255}, SM_GLASS);
        mb.Tube({0.08f, 0.93f, zt + 0.32f}, {0.08f, 1.02f, zt + 0.86f}, 0.022f, 8, {150, 60, 44, 255}, SM_METAL);
        mb.Box({0.08f, 0.95f, zt + 0.34f}, {0.06f, 0.05f, 0.06f}, grey, SM_METAL);
        for (float x : {-0.12f, 0.10f}) {
            mb.Box({x, 1.06f, zb - 0.16f}, {0.08f, 0.05f, 0.05f}, grey, SM_METAL);
            mb.Lathe({x, 1.06f, zb - 0.11f}, D, {{0, 0.03f}, {0.07f, 0.06f}}, 14, white, SM_PAINT);
        }
        // 探査車の出る面（-Y）: たたんだ斜面と 2 本のレール、地震計 ILSA、星を見る装置、着陸点を探すカメラ
        const Vector3 rs = {0, -0.10f, 0.54f};
        mb.OBox({0, -0.95f, (zb + zt) / 2 + 0.02f}, {0.36f, 0, 0}, rs, {0, -0.02f, -0.0037f}, {196, 178, 160, 255}, SM_PAINT);
        for (int e = -1; e <= 1; e += 2) mb.OBox({0.27f * e, -0.985f, (zb + zt) / 2 + 0.02f}, {0.035f, 0, 0}, Vector3Scale(rs, 1.06f), {0, -0.03f, -0.0055f}, grey, SM_METAL);
        for (float f : {-0.6f, -0.2f, 0.2f, 0.6f}) mb.Strut({-0.24f, -0.985f - 0.1f * f, (zb + zt) / 2 + 0.02f + 0.54f * f}, {0.24f, -0.985f - 0.1f * f, (zb + zt) / 2 + 0.02f + 0.54f * f}, 0.012f, grey, SM_METAL);
        mb.Box({0, -1.0f, (zb + zt) / 2 - 0.06f}, {0.10f, 0.05f, 0.12f}, {214, 142, 40, 255}, SM_METAL);
        for (int k = 0; k < 4; k++) {
            const float z = zt + 0.20f + 0.25f * k;
            mb.Box({0.55f, -0.90f - 0.045f * k, z}, {0.06f, 0.06f, 0.06f}, k % 2 ? dark : grey, SM_METAL);
            mb.Lathe({0.55f, -0.96f - 0.045f * k, z}, {0.25f, -1, 0.2f}, {{0, 0.035f}, {0.10f, 0.045f}, {0.11f, 0.03f}}, 12, dark, SM_METAL);
        }
        mb.Strut({-0.55f, -0.93f, zt + 0.35f}, {-0.62f, -1.25f, zt + 0.42f}, 0.025f, grey, SM_METAL);          // RAMBHA のブーム（目安）
        mb.Lathe({-0.62f, -1.25f, zt + 0.42f}, U, {{-0.03f, 0.012f}, {0, 0.035f}, {0.03f, 0.012f}}, 12, white, SM_METAL);
        // 角の、レーザーの高度計（LASA）と速度計（LDV）
        mb.OBox({0.80f, -0.86f, zt + 0.16f}, {0.09f, 0.09f, 0}, {-0.08f, 0.08f, 0.05f}, {0.03f, -0.03f, 0.10f}, {120, 100, 84, 255}, SM_METAL);
        mb.OBox({0.93f, -0.93f, zb - 0.24f}, {0.07f, 0.07f, 0}, {-0.06f, 0.06f, 0}, {0, 0, 0.08f}, {110, 92, 78, 255}, SM_METAL);
        for (int e = -1; e <= 1; e += 2) mb.Lathe({0.93f + 0.035f * e, -0.93f + 0.035f * e, zb - 0.16f}, D, {{0, 0.03f}, {0.05f, 0.034f}}, 12, {28, 28, 32, 255}, SM_GLASS);
        // 上面: 燃料タンクの丸い覆い、姿勢を変えるはずみ車、反射器を載せた台とアンテナ
        mb.Lathe({0, 0, zt}, U, {{0, 0.40f}, {0.16f, 0.40f}, {0.27f, 0.375f}, {0.38f, 0.31f}, {0.47f, 0.20f}, {0.52f, 0.09f}, {0.53f, 0.03f}}, 36, tank, SM_METAL);
        mb.Lathe({0, 0, zt}, U, {{0, 0.43f}, {0.04f, 0.43f}}, 36, grey, SM_METAL);
        mb.Lathe({0, 0, zt - 0.53f}, U, {{0, 0.05f}, {0.05f, 0.05f}}, 14, grey, SM_METAL);
        for (int i = 0; i < 4; i++) {
            const float g = PI / 2 * i + 0.35f, cg = cosf(g), sg = sinf(g);
            const Vector3 n = Vector3Normalize({cg, sg, -0.7f}), c = {0.60f * cg, 0.60f * sg, zt - 0.10f};
            mb.Strut({0.60f * cg, 0.60f * sg, zt}, c, 0.03f, dark, SM_METAL);
            mb.Lathe(c, n, {{0, 0.09f}, {0.02f, 0.115f}, {0.06f, 0.115f}, {0.08f, 0.09f}}, 22, wheel, SM_METAL);
            const float h = g + PI / 4;                                 // 覆いを押さえる帯
            Vector3 p = {0.42f * cosf(h), 0.42f * sinf(h), zt};
            for (const Vector2 q : {Vector2{0.41f, 0.17f}, {0.385f, 0.28f}, {0.32f, 0.39f}, {0.21f, 0.48f}, {0.06f, 0.545f}}) {
                const Vector3 e = {q.x * cosf(h), q.x * sinf(h), zt - q.y};
                mb.Strut(p, e, 0.014f, grey, SM_METAL);
                p = e;
            }
        }
        const Vector3 top = {0.30f, -0.52f, zt - 0.62f};
        for (const Vector2 q : {Vector2{0.66f, -0.60f}, {0.02f, -0.72f}, {0.44f, -0.38f}}) mb.Strut({q.x, q.y, zt}, {top.x + (q.x - top.x) * 0.35f, top.y + (q.y - top.y) * 0.35f, top.z}, 0.014f, grey, SM_METAL);
        mb.Lathe(top, U, {{0, 0.19f}, {0.02f, 0.19f}}, 3, grey, SM_METAL);
        for (int i = 0; i < 3; i++) mb.Tube({top.x + 0.09f * cosf(2.1f * i), top.y + 0.09f * sinf(2.1f * i), top.z - 0.02f}, {top.x + 0.09f * cosf(2.1f * i), top.y + 0.09f * sinf(2.1f * i), top.z - (i ? 0.10f : 0.20f)}, 0.025f, 10, white, SM_PAINT);
        mb.Lathe({-0.42f, -0.62f, zt}, U, {{0, 0.06f}, {0.03f, 0.06f}, {0.05f, 0.03f}}, 16, {176, 196, 214, 255}, SM_GLASS);      // NASA のレーザー反射器（位置は目安）
        mb.Strut({-0.60f, 0.56f, zt}, {-0.78f, 0.80f, zt - 0.20f}, 0.03f, dark, SM_METAL);
        mb.Box({-0.78f, 0.80f, zt - 0.22f}, {0.10f, 0.03f, 0.08f}, dark, SM_METAL);
        // 底: 輪、4 基の主エンジン、8 基の小さなスラスタ
        mb.Lathe({0, 0, zb}, D, {{0, 0.52f}, {0.10f, 0.50f}}, 36, copper, SM_METAL);
        for (int i = 0; i < 4; i++) {
            const float cg = cosf(PI / 2 * i), sg = sinf(PI / 2 * i);
            const Vector3 e = {0.66f * cg, 0.66f * sg, zb};
            mb.Lathe(e, D, {{0, 0.07f}, {0.08f, 0.07f}, {0.12f, 0.05f}, {0.20f, 0.09f}, {0.32f, 0.135f}, {0.46f, 0.165f}}, 24, {158, 160, 166, 255}, SM_METAL);
            mb.Disc({e.x, e.y, zb + 0.462f}, D, 0.15f, 24, {34, 32, 32, 255}, SM_PAINT);
            const float cd = i & 1 ? 1.0f : -1.0f, sd = i & 2 ? 1.0f : -1.0f;
            for (int k = 0; k < 2; k++)
                mb.Lathe({cd * (k ? 0.62f : 0.80f), sd * (k ? 0.80f : 0.62f), zb}, D, {{0, 0.03f}, {0.05f, 0.022f}, {0.14f, 0.05f}}, 12, grey, SM_METAL);
            // 脚: 角の太い緩衝の柱、底からの 2 本の支え、皿の形の足
            const Vector3 a = {cd * 0.80f, sd * 0.80f, zb - 0.36f}, f = {cd * 1.485f, sd * 1.485f, zb + 0.96f}, m = VLerp(a, f, 0.68f);
            mb.Tube(a, m, 0.045f, 12, {74, 84, 72, 255}, SM_METAL);
            mb.Tube(VLerp(a, f, 0.60f), VLerp(a, f, 0.72f), 0.056f, 12, grey, SM_METAL);
            mb.Tube(m, f, 0.030f, 12, wheel, SM_METAL);
            for (int k = 0; k < 2; k++) mb.Tube({cd * (k ? 0.28f : 0.90f), sd * (k ? 0.90f : 0.28f), zb - 0.02f}, m, 0.022f, 8, {214, 186, 78, 255}, SM_METAL);
            mb.Lathe({f.x, f.y, zb + 0.93f}, D, {{0, 0.17f}, {0.12f, 0.17f}}, 24, grey, SM_METAL);
            for (int k = 0; k < 6; k++) mb.Strut({f.x, f.y, zb + 0.922f}, {f.x + 0.165f * cosf(PI / 3 * k), f.y + 0.165f * sinf(PI / 3 * k), zb + 0.922f}, 0.012f, dark, SM_METAL);
        }
    };
    if (model == PM_VIKRAM) {
        lander(0);
        return;
    }
    // 推進モジュール: 幅 1.8 m・高さ 1.06 m の箱、着陸機を載せる直径 1.2 m の筒と円錐、+Pitch の側に固定した太陽電池 2.9 × 1.6 m
    // （筒の上の輪を 937 mm の規格と見て、図の比から読んだ目安）
    const float z0 = model == PM_CH3_STACK ? 1.02f : 0.30f, z1 = z0 + 1.06f, h = 0.905f;   // 上面と底
    mb.Box({0, 0, (z0 + z1) / 2}, {h, h, 0.53f}, foil, SM_METAL);
    for (int e = -1; e <= 1; e += 2)
        for (int k = 0; k < 2; k++) {
            const float s = k ? 1.0f : -1.0f;
            mb.Strut({h * e, h * s, z0}, {h * e, h * s, z1}, 0.012f, seam, SM_METAL);
            for (float z : {z0, z1}) {
                mb.Strut({-h, h * s, z}, {h, h * s, z}, 0.012f, seam, SM_METAL);
                mb.Strut({h * s, -h, z}, {h * s, h, z}, 0.012f, seam, SM_METAL);
            }
            for (int i = 1; i < 6; i++) mb.Strut({h * e, s * h * (0.3f * i - 0.9f), z0 + 0.01f}, {h * e, s * h * (0.3f * i - 0.9f), z1 - 0.01f}, 0.004f, seam, SM_METAL);
        }
    mb.Lathe({0, 0, z0}, U, {{0, 0.63f}, {0.03f, 0.63f}}, 48, grey, SM_METAL);
    mb.Lathe({0, 0, z0}, U, {{0.03f, 0.595f}, {1.00f, 0.595f}}, 48, carbon, SM_PAINT);
    mb.Lathe({0, 0, z0 - 0.96f}, U, {{0, 0.615f}, {0.08f, 0.615f}}, 48, grey, SM_METAL);
    mb.Lathe({0, 0, z0 - 1.04f}, U, {{0, 0.595f}, {0.33f, 0.475f}}, 48, carbon, SM_PAINT);
    if (model == PM_CH3_PM) mb.Disc({0, 0, z0 - 1.372f}, U, 0.455f, 36, {26, 26, 28, 255}, SM_PAINT);
    for (int i = 0; i < 24; i++) {
        const float g = 2 * PI * i / 24;
        mb.Box({0.60f * cosf(g), 0.60f * sinf(g), z0 - 0.46f}, {0.012f, 0.012f, 0.012f}, grey, SM_METAL);
    }
    SolarPanel(mb, {-h - 0.10f, 0, z0 + 0.34f}, {0, -1.47f, 0}, {0, 0, 0.80f}, 14, 8, cell, white);
    for (int e = -1; e <= 1; e += 2) {
        for (float z : {z0 + 0.12f, z1 - 0.12f}) mb.Strut({-h, 0.7f * e, z}, {-h - 0.09f, 0.7f * e, z}, 0.02f, grey, SM_METAL);
        mb.OBox({0.10f, e * (h + 0.26f), z0 + 0.10f}, {0.07f, 0, 0}, {0, 0.26f, 0}, {0, 0, 0.05f}, grey, SM_METAL);          // 追跡のアンテナの腕
        mb.Lathe({0.10f, e * (h + 0.52f), z0 + 0.10f}, {0, (float)e, 0}, {{0, 0.03f}, {0.04f, 0.05f}, {0.16f, 0.022f}}, 14, white, SM_PAINT);
    }
    for (float z : {z0 + 0.30f, z0 + 0.70f})                            // -Yaw の面の加圧用の気体のタンク 2 本
        for (int k = 0; k < 2; k++) mb.Lathe({k ? 0.05f : 0.049f, -h - 0.05f, z}, {k ? 1.0f : -1.0f, 0, 0}, {{0, 0.16f}, {0.20f, 0.16f}, {0.29f, 0.12f}, {0.34f, 0.05f}}, 24, {188, 176, 160, 255}, SM_METAL);
    for (int k = 0; k < 2; k++) {                                       // 星を見る装置
        const Vector3 o = {0.55f, -h - 0.02f, z0 + 0.45f + 0.24f * k}, d = Vector3Normalize({0.3f, -1, k ? 0.5f : -0.3f});
        mb.Lathe(o, d, {{0, 0.05f}, {0.12f, 0.05f}, {0.24f, 0.075f}}, 16, dark, SM_METAL);
    }
    mb.Box({h + 0.05f, 0.52f, z0 + 0.22f}, {0.06f, 0.10f, 0.08f}, {70, 104, 66, 255}, SM_METAL);              // SHAPE（地球の光を見る装置）
    mb.Lathe({h + 0.11f, 0.52f, z0 + 0.20f}, {1, 0, 0}, {{0, 0.03f}, {0.05f, 0.035f}}, 14, {28, 28, 32, 255}, SM_GLASS);
    mb.Box({h + 0.03f, 0.55f, z0 + 0.46f}, {0.04f, 0.07f, 0.07f}, grey, SM_METAL);
    for (int k = 0; k < 4; k++) mb.Strut({h + 0.01f, k < 2 ? 0.25f : -0.8f, z0 + 0.2f + 0.10f * k + (k < 2 ? 0.45f : -0.15f)}, {h + 0.01f, k < 2 ? 0.85f : -0.2f, z0 + 0.2f + 0.10f * k + (k < 2 ? 0.45f : -0.15f)}, 0.008f, grey, SM_METAL);
    // 底: 440 N のエンジンと支えの骨組み、角の小さなスラスタの組
    mb.Lathe({0, 0, z1}, D, {{0, 0.60f}, {0.05f, 0.60f}}, 40, copper, SM_METAL);
    for (int i = 0; i < 6; i++) mb.Strut({0.52f * cosf(PI / 3 * i), 0.52f * sinf(PI / 3 * i), z1 + 0.05f}, {0.10f * cosf(PI / 3 * i), 0.10f * sinf(PI / 3 * i), z1 + 0.26f}, 0.016f, grey, SM_METAL);
    mb.Lathe({0, 0, z1 + 0.18f}, D, {{0, 0.08f}, {0.12f, 0.08f}, {0.18f, 0.05f}, {0.26f, 0.13f}, {0.38f, 0.20f}}, 28, white, SM_METAL);
    mb.Lathe({0, 0, z1 + 0.56f}, D, {{0, 0.13f}, {0.16f, 0.16f}, {0.36f, 0.18f}}, 28, dark, SM_METAL);
    for (int e = -1; e <= 1; e += 2)
        for (int k = -1; k <= 1; k += 2) {
            const Vector3 c = {0.72f * e, 0.72f * k, z1 + 0.05f};
            mb.Box(c, {0.09f, 0.09f, 0.04f}, grey, SM_METAL);
            for (int i = 0; i < 3; i++) mb.Lathe({c.x + (i - 1) * 0.07f, c.y + (i == 1 ? 0.06f : -0.03f) * k, c.z + 0.04f}, Vector3Normalize({0.3f * (i - 1), 0.2f * k, 1}), {{0, 0.022f}, {0.05f, 0.018f}, {0.14f, 0.045f}}, 12, white, SM_METAL);
        }
    if (model == PM_CH3_STACK) lander(0.95f + 0.45f);   // 着陸機の底の輪を円錐の上に
}

// SLIM（JAXA の値: 高さ 2.4 m・縦 1.7 m・横 2.7 m。主エンジン 2 基、補助スラスタ 12 基、衝撃を吸う 5 つの脚）。形と配置は JAXA の外観図から
// 読んだ目安。-Z が上（タンクとロケットにつなぐ輪）、+Z が主エンジン、+Y が太陽電池、-Y が脚、+X が JAXA の -X（ノズルの外れた側）。
// 立った時は一番下の足が原点の 2 m 下（地表に残る探査機を置く高さ。着地の後は src/app/render3d.h で逆立ちにする）
inline void SlimParts(ShipMeshBuilder& mb, int model) {
    const Color gold = {212, 172, 60, 255}, seam = {158, 122, 36, 255}, grey = {160, 163, 170, 255}, silver = {196, 198, 204, 255}, blk = {34, 34, 38, 255},
                cell = {22, 24, 38, 255}, rim = {196, 176, 156, 255}, ceramic = {78, 86, 94, 255};
    const Vector3 U = {0, 0, -1}, D = {0, 0, 1};
    // 本体: 燃料タンクの筒と、左右の箱
    mb.Lathe({0, 0.08f, 1.30f}, U, {{0, 0.50f}, {1.42f, 0.50f}}, 40, gold, SM_METAL);
    mb.Lathe({0, 0.08f, -0.12f}, U, {{0, 0.50f}, {0.09f, 0.46f}, {0.18f, 0.37f}, {0.25f, 0.23f}, {0.28f, 0.06f}}, 40, gold, SM_METAL);
    mb.Lathe({0, 0.08f, -0.10f}, U, {{0, 0.535f}, {0.10f, 0.535f}, {0.10f, 0.505f}}, 48, silver, SM_METAL);   // ロケットにつなぐ輪
    for (int e = -1; e <= 1; e += 2) {
        mb.Box({0.72f * e, 0.075f, 0.58f}, {0.38f, 0.325f, 0.60f}, gold, SM_METAL);
        for (float z : {-0.02f, 1.18f}) {
            mb.Strut({0.40f * e, -0.25f, z}, {1.10f * e, -0.25f, z}, 0.010f, seam, SM_METAL);
            mb.Strut({1.10f * e, -0.25f, z}, {1.10f * e, 0.40f, z}, 0.010f, seam, SM_METAL);
        }
        for (float x : {0.42f, 0.76f, 1.10f}) mb.Strut({x * e, -0.252f, -0.02f}, {x * e, -0.252f, 1.18f}, 0.007f, seam, SM_METAL);
        mb.Quad({1.103f * e, 0.08f, 0.45f}, {0, 0.18f, 0}, {0, 0, 0.26f}, silver, SM_PAINT);                 // 放熱の面
    }
    for (int i = 0; i < 9; i++) {                                       // 筒の断熱材の縦の合わせ目
        const float g = PI + PI * (i + 0.5f) / 9;
        mb.Strut({0.503f * cosf(g), 0.08f + 0.503f * sinf(g), -0.10f}, {0.503f * cosf(g), 0.08f + 0.503f * sinf(g), 1.28f}, 0.005f, seam, SM_METAL);
    }
    // 太陽電池: タンクの丸みに沿って曲がる薄いシート（+X の側の上の角は電池の無い板）
    auto Y = [](float x) { return std::max(0.40f, 0.08f + std::sqrt(std::max(0.0f, 0.25f - x * x))) + 0.014f; };
    float extra = 0;
    auto patch = [&](float x0, float x1, float z0, float z1, float lift, Color c, ShipMat m) {
        const float y0 = extra > 0 ? extra : Y(x0), y1 = extra > 0 ? extra : Y(x1);
        const Vector3 a = {x0, y0 + lift, z0}, b = {x1, y1 + lift, z0}, p = {x1, y1 + lift, z1}, q = {x0, y0 + lift, z1};
        const Vector3 out = Vector3Normalize({y0 - y1, x1 - x0, 0});
        mb.Face(a, b, p, out, c, m);
        mb.Face(a, p, q, out, c, m);
    };
    auto module = [&](float x0, float x1, float z0, float z1) {
        const int n = 4;
        for (int i = 0; i < n; i++) patch(x0 + (x1 - x0) * i / n, x0 + (x1 - x0) * (i + 1) / n, z0, z1, 0, rim, SM_PAINT);
        for (int i = 0; i < n; i++)
            for (int k = 0; k < 3; k++) {
                const float dx = (x1 - x0 - 0.024f) / n, dz = (z1 - z0 - 0.024f) / 3;
                patch(x0 + 0.012f + dx * i + 0.004f, x0 + 0.012f + dx * (i + 1) - 0.004f, z0 + 0.012f + dz * k + 0.004f, z0 + 0.012f + dz * (k + 1) - 0.004f, 0.004f, cell, SM_PAINT);
            }
    };
    const float col[8] = {-1.08f, -0.76f, -0.43f, -0.10f, 0.23f, 0.52f, 0.81f, 1.10f};
    for (int i = 0; i < 7; i++)
        for (int k = i < 4 ? 0 : 2; k < 4; k++) module(col[i], col[i + 1], 0.02f + 0.24f * k, 0.02f + 0.24f * (k + 1));
    for (int i = 4; i < 7; i++) patch(col[i] + 0.02f, col[i + 1], 0.0f, 0.47f, 0, silver, SM_PAINT);
    // 下の段: 左右の斜めの面に着陸レーダーのアンテナ、黒い底板
    const std::vector<Vector2> low = {{-0.42f, 0.66f}, {0.42f, 0.66f}, {1.12f, 0.12f}, {1.12f, -0.22f}, {0.72f, -0.42f}, {-0.72f, -0.42f}, {-1.12f, -0.22f}, {-1.12f, 0.12f}};
    mb.Extrude(low, 1.00f, 1.40f, gold, SM_METAL);
    for (size_t i = 0; i < low.size(); i++) {
        const Vector2 a = low[i], b = low[(i + 1) % low.size()];
        for (float z : {1.00f, 1.40f}) mb.Strut({a.x, a.y, z}, {b.x, b.y, z}, 0.010f, seam, SM_METAL);
        mb.Strut({a.x, a.y, 1.00f}, {a.x, a.y, 1.40f}, 0.010f, seam, SM_METAL);
    }
    std::vector<Vector2> base;
    for (const Vector2& p : low) base.push_back({p.x * 0.82f, p.y * 0.86f});
    mb.Extrude(base, 1.40f, 1.47f, blk, SM_METAL);
    mb.Box({0, -0.56f, 1.30f}, {0.24f, 0.22f, 0.16f}, gold, SM_METAL);     // 一番下の脚の付く背骨
    mb.Box({0, -0.56f, 1.48f}, {0.24f, 0.20f, 0.02f}, blk, SM_METAL);
    extra = 0.668f;                                                     // 下の段の平らな面の 2 枚
    module(-0.36f, 0.0f, 1.02f, 1.24f);
    module(0.0f, 0.36f, 1.02f, 1.24f);
    for (int e = -1; e <= 1; e += 2) {
        const Vector3 n = Vector3Normalize({0.61f * e, 0.79f, 0.25f});
        mb.Lathe({0.75f * e, 0.41f, 1.20f}, n, {{0, 0.20f}, {0.03f, 0.20f}}, 8, silver, SM_PAINT);
        mb.Lathe({1.10f * e, -0.02f, 1.08f}, {(float)e, 0, 0}, {{0, 0.09f}, {0.03f, 0.09f}, {0.25f, 0.018f}}, 20, grey, SM_METAL);   // S バンドアンテナ
        mb.Box({1.02f * e, 0.30f, 1.14f}, {0.09f, 0.07f, 0.08f}, gold, SM_METAL);                             // 航法カメラ
        mb.Lathe({1.04f * e, 0.32f, 1.22f}, Vector3Normalize({0.2f * e, 0.2f, 1}), {{0, 0.035f}, {0.05f, 0.04f}}, 14, {24, 24, 28, 255}, SM_GLASS);
    }
    mb.Lathe({-1.06f, 0.30f, 0.0f}, Vector3Normalize({-0.45f, 0.15f, -1}), {{0, 0.08f}, {0.03f, 0.08f}, {0.24f, 0.018f}}, 20, grey, SM_METAL);
    mb.Lathe({0.42f, 0.60f, 1.12f}, {0, 1, 0}, {{0, 0.035f}, {0.02f, 0.035f}, {0.035f, 0.015f}}, 16, {176, 196, 214, 255}, SM_GLASS);   // NASA の反射器
    mb.Box({0.62f, -0.30f, 0.45f}, {0.15f, 0.05f, 0.22f}, silver, SM_METAL);                                  // 分光カメラ（位置は目安）
    mb.Lathe({0.62f, -0.35f, 0.36f}, {0, -1, 0}, {{0, 0.07f}, {0.10f, 0.07f}}, 20, blk, SM_METAL);
    if (model == PM_SLIM) {                                             // 着地の直前に放した小型ロボット 2 機の入れ物
        mb.Box({-1.02f, -0.34f, 1.24f}, {0.10f, 0.12f, 0.14f}, {150, 62, 44, 255}, SM_PAINT);
        mb.Box({-1.13f, -0.34f, 1.24f}, {0.015f, 0.10f, 0.11f}, silver, SM_METAL);
    }
    // 主エンジン: 横の力を打ち消し合うように、少し外へ傾く
    for (int e = -1; e <= 1; e += 2) {
        const Vector3 d = Vector3Normalize({0.10f * e, 0, 1}), o = {0.27f * e, 0.0f, 1.46f};
        mb.Lathe(o, d, {{0, 0.085f}, {0.10f, 0.085f}, {0.12f, 0.055f}}, 24, grey, SM_METAL);
        if (e > 0 && model != PM_SLIM) {
            mb.Lathe(Vector3Add(o, Vector3Scale(d, 0.12f)), d, {{0, 0.055f}, {0.03f, 0.062f}}, 24, blk, SM_METAL);   // 折れたノズルの根元
            continue;
        }
        mb.Lathe(Vector3Add(o, Vector3Scale(d, 0.12f)), d, {{0, 0.055f}, {0.08f, 0.090f}, {0.18f, 0.128f}, {0.30f, 0.155f}, {0.42f, 0.172f}}, 32, ceramic, SM_PAINT);
        mb.Disc(Vector3Add(o, Vector3Scale(d, 0.541f)), d, 0.158f, 32, {24, 24, 26, 255}, SM_PAINT);
    }
    auto thr = [&](float x, float y, float dx, float dy) {
        mb.Strut({x, y, 1.46f}, {x + dx * 0.05f, y + dy * 0.05f, 1.52f}, 0.022f, grey, SM_METAL);
        mb.Lathe({x + dx * 0.05f, y + dy * 0.05f, 1.51f}, Vector3Normalize({dx * 0.3f, dy * 0.3f, 1}), {{0, 0.022f}, {0.04f, 0.017f}, {0.13f, 0.045f}}, 14, silver, SM_METAL);
    };
    for (int i = -1; i <= 1; i++) {
        thr(0.20f * i, 0.46f, (float)i, 1);
        thr(0.18f * i, -0.66f, (float)i, -1);
        for (int e = -1; e <= 1; e += 2) thr(0.80f * e, -0.06f + 0.15f * i, (float)e, 0);
    }
    // 脚: 骨組みの先の、衝撃を吸う丸い足（アルミの格子を断熱材で包んだもの）
    auto foot = [&](Vector3 p, float r) {
        mb.Lathe(p, {0, -1, 0}, {{-r, r * 0.45f}, {-r * 0.7f, r * 0.85f}, {0, r}, {r * 0.6f, r * 0.8f}, {r, r * 0.3f}}, 20, gold, SM_METAL);
        mb.Lathe({p.x, p.y + r, p.z}, {0, 1, 0}, {{0, r * 0.4f}, {0.05f, r * 0.4f}}, 14, grey, SM_METAL);
    };
    const Vector3 mainFoot = {0, -0.80f, 1.86f};
    foot(mainFoot, 0.14f);
    for (int e = -1; e <= 1; e += 2) {
        mb.Strut({0.20f * e, -0.45f, 1.46f}, {0, -0.76f, 1.80f}, 0.03f, seam, SM_METAL);
        const Vector3 up = {0.80f * e, -0.68f, 0.18f}, dn = {1.06f * e, -0.66f, 1.26f}, mid = {0, -0.62f, 1.18f};
        foot(up, 0.11f);
        foot(dn, 0.11f);
        for (float x : {0.60f, 1.0f}) mb.Strut({x * e, -0.25f, 0.18f}, {up.x, up.y + 0.10f, up.z}, 0.022f, gold, SM_METAL);
        for (float x : {0.72f, 1.10f}) mb.Strut({x * e, -0.25f, 1.24f}, {dn.x, dn.y + 0.10f, dn.z}, 0.022f, gold, SM_METAL);
        mb.Strut({up.x, up.y + 0.06f, up.z}, mid, 0.020f, gold, SM_METAL);
        mb.Strut({up.x, up.y + 0.06f, up.z}, {dn.x, dn.y + 0.06f, dn.z}, 0.020f, gold, SM_METAL);
        mb.Strut({dn.x, dn.y + 0.06f, dn.z}, mid, 0.020f, gold, SM_METAL);
    }
}

// ホイヘンス（ESA の値: 直径 2.7 m の前面シールド、直径 1.3 m の降下モジュール、36 枚の回転羽根。パラシュートは円盤・すき間・帯の形で、主 8.3 m、
// 安定用 3.03 m、3 本の吊り索の高さ 3.88 m は NASA の論文）。+Z が下。パラシュートの色・ひもの長さと、細かい部品の位置は目安
inline void HuygensParts(ShipMeshBuilder& mb, int model) {
    const Vector3 D = {0, 0, 1}, U = {0, 0, -1};
    const float zr = 0.12f;                                             // 輪の高さ（底は 0.35。地面に置く高さと合わせる）
    if (model == PM_HUYGENS_COAST || model == PM_HUYGENS_ENTRY) {
        HuygensShell(mb, {0, 0, zr}, D, model == PM_HUYGENS_COAST, true);
        return;
    }
    const Color al = {186, 176, 146, 255}, seam = {132, 124, 100, 255}, grey = {166, 168, 172, 255}, dark = {52, 52, 56, 255}, silver = {206, 206, 204, 255};
    auto P = [&](float g, float r, float z) { return Vector3{r * cosf(g), r * sinf(g), z}; };
    auto O = [&](float g, float x, float y, float z) { return Vector3Add(Vector3Scale({cosf(g), sinf(g), 0}, x), Vector3Add(Vector3Scale({-sinf(g), cosf(g), 0}, y), Vector3{0, 0, z})); };
    mb.Lathe({0, 0, zr}, U, {{0.02f, 0.645f}, {0.05f, 0.635f}, {0.36f, 0.565f}, {0.38f, 0.545f}}, 48, al, SM_METAL);     // 後ろの円錐と上の板
    mb.Lathe({0, 0, zr}, D, {{-0.025f, 0.665f}, {0.03f, 0.665f}}, 48, silver, SM_METAL);                         // 中央の輪
    mb.Lathe({0, 0, zr}, D, {{0.03f, 0.64f}, {0.08f, 0.62f}, {0.14f, 0.54f}, {0.19f, 0.40f}, {0.22f, 0.22f}, {0.23f, 0.08f}}, 48, al, SM_METAL);   // 前の丸い底
    for (int i = 0; i < 24; i++) {                                      // びょうの並ぶ縦の合わせ目
        const float g = 2 * PI * i / 24;
        mb.Strut(P(g, 0.638f, zr - 0.05f), P(g, 0.568f, zr - 0.355f), i % 2 ? 0.004f : 0.008f, seam, SM_METAL);
        for (int k = 0; k < 6; k++) mb.Box(P(g + 0.03f, 0.634f - 0.0115f * k, zr - 0.07f - 0.052f * k), {0.005f, 0.005f, 0.005f}, silver, SM_METAL);
    }
    for (int i = 0; i < 36; i++) {                                      // 降りる間に機体を回す 36 枚の羽根
        const float g = 2 * PI * i / 36;
        mb.OBox(P(g, 0.615f, zr + 0.095f), {0.035f * cosf(g), 0.035f * sinf(g), 0}, Vector3Add(O(g, 0, 0.018f, 0), {0, 0, 0.040f}), O(g, 0, 0.0025f, -0.001f), silver, SM_METAL);
    }
    for (int i = 0; i < 4; i++) {                                       // レーダー高度計のアンテナ 4 枚
        const float g = PI / 2 * i + 0.45f;
        mb.OBox(O(g, 0.79f, 0, zr - 0.02f), O(g, 0.12f, 0, -0.03f), O(g, 0, 0.10f, 0), O(g, 0.002f, 0, 0.008f), silver, SM_METAL);
        for (int e = -1; e <= 1; e += 2) mb.OBox(O(g, 0.76f, 0.10f * e, zr + 0.02f), O(g, 0.09f, 0, 0), O(g, 0, 0.003f, 0), {0, 0, 0.035f}, grey, SM_METAL);
    }
    for (int i = 0; i < 3; i++) {                                       // シールドとカバーを留めていた金具
        const float g = 2 * PI * i / 3;
        mb.OBox(O(g, 0.71f, 0, zr), O(g, 0.05f, 0, 0), O(g, 0, 0.045f, 0), {0, 0, 0.05f}, grey, SM_METAL);
        mb.Tube(O(g, 0.72f, 0, zr - 0.05f), O(g, 0.72f, 0, zr - 0.13f), 0.022f, 10, dark, SM_METAL);
    }
    for (int e = 0; e < 2; e++) {                                       // 大気の性質を測る HASI の、開いたブーム 2 本
        const float g = PI * e + 1.30f;
        mb.Tube(O(g, 0.66f, 0, zr), O(g, 1.06f, 0, zr - 0.05f), 0.012f, 8, silver, SM_METAL);
        mb.Tube(O(g, 1.0f, -0.07f, zr - 0.045f), O(g, 1.0f, 0.07f, zr - 0.045f), 0.008f, 6, silver, SM_METAL);
        for (int k = -1; k <= 1; k += 2) mb.Lathe(O(g, 1.0f, 0.08f * k, zr - 0.045f), O(g, 1, 0, 0), {{0, 0.035f}, {0.004f, 0.035f}}, 14, silver, SM_METAL);
    }
    mb.OBox(O(2.2f, 0.69f, 0, zr + 0.02f), O(2.2f, 0.06f, 0, 0), O(2.2f, 0, 0.06f, 0), {0, 0, 0.09f}, dark, SM_METAL);     // 降りる間の景色を撮る DISR
    mb.Lathe(O(2.2f, 0.75f, 0, zr + 0.05f), Vector3Normalize(O(2.2f, 1, 0, 0.7f)), {{0, 0.03f}, {0.025f, 0.03f}}, 14, {24, 24, 28, 255}, SM_GLASS);
    mb.Lathe({0.12f, 0.05f, zr + 0.21f}, D, {{0, 0.035f}, {0.025f, 0.03f}}, 14, dark, SM_METAL);                 // 底の、気体を取り込む口
    // 上の板: パラシュートの入れ物、送信のアンテナ 2 本、角の輪
    const float zt = zr - 0.38f;
    mb.OBox({0.10f, 0.05f, zt - 0.075f}, {0.24f, 0.06f, 0}, {-0.04f, 0.16f, 0}, {0, 0, 0.075f}, silver, SM_METAL);
    mb.OBox({0.10f, 0.05f, zt - 0.152f}, {0.22f, 0.055f, 0}, {-0.035f, 0.14f, 0}, {0, 0, 0.004f}, model == PM_HUYGENS_MAIN || model == PM_HUYGENS_MAIN_FS ? Color{196, 184, 156, 255} : dark, SM_PAINT);
    mb.Lathe({-0.18f, 0.30f, zt}, U, {{0, 0.09f}, {0.15f, 0.09f}, {0.155f, 0.08f}}, 20, silver, SM_METAL);
    for (const Vector2 q : {Vector2{-0.36f, -0.12f}, {0.08f, 0.40f}}) mb.Lathe({q.x, q.y, zt}, U, {{0, 0.04f}, {0.01f, 0.032f}, {0.17f, 0.018f}}, 14, dark, SM_PAINT);
    for (int i = 0; i < 6; i++) mb.Tube(P(1.05f * i + 0.5f, 0.48f, zt), P(1.05f * i + 0.5f, 0.48f, zt - 0.06f), 0.014f, 8, silver, SM_METAL);
    if (model == PM_HUYGENS_MAIN_FS) HuygensShell(mb, {0, 0, zr}, D, false, false);
    if (model == PM_HUYGENS) return;
    // パラシュート: 3 本の吊り索 → 回り継ぎ手 → 円盤・すき間・帯の傘（開いた口の直径は公称の約 0.7 倍）
    const bool main = model != PM_HUYGENS_STAB;
    const float D0 = main ? 8.3f : 3.03f, R = D0 * 0.35f, z1 = zt - 3.88f, z2 = z1 - (main ? 1.5f : 3.0f), z3 = z2 - D0 * (main ? 1.0f : 1.3f);   // 帯の下の端
    const Color canopy = main ? Color{236, 236, 232, 255} : Color{232, 132, 72, 255}, cord = {206, 200, 170, 255};
    for (int i = 0; i < 3; i++) mb.Tube(P(2 * PI * i / 3 + PI / 3, 0.52f, zt), {0, 0, z1}, 0.012f, 5, cord, SM_PAINT);
    mb.Tube({0, 0, z1 + 0.05f}, {0, 0, z1 - 0.20f}, 0.04f, 12, grey, SM_METAL);
    mb.Tube({0, 0, z1}, {0, 0, z2}, 0.016f, 6, cord, SM_PAINT);
    const float band = D0 * 0.12f, gap = D0 * 0.042f, zd = z3 - band - gap;
    std::vector<Vector2> dome;
    auto skin = [&](const std::vector<Vector2>& pf, float z) {          // 布: ふたの無い回転体。縫い目が外へ少しふくらむ
        const int n = 48;
        std::vector<std::vector<Vector3>> rows;
        std::vector<std::vector<Color>> cols;
        for (const Vector2& p : pf) {
            std::vector<Vector3> r;
            std::vector<Color> c;
            for (int i = 0; i < n; i++) {
                r.push_back(P(2 * PI * i / n, p.y * (i % 2 ? 1.012f : 0.99f), z - p.x));
                c.push_back((i / 2) % 6 == 0 ? Color{(unsigned char)(canopy.r * 0.93f), (unsigned char)(canopy.g * 0.93f), (unsigned char)(canopy.b * 0.93f), 255} : canopy);
            }
            rows.push_back(r);
            cols.push_back(c);
        }
        mb.Grid(rows, true, cols, SM_PAINT);
    };
    skin({{0, R}, {band, R * 1.01f}}, z3);
    for (int k = 0; k <= 8; k++) dome.push_back({sinf(PI / 2 * k / 8) * R * 0.52f, std::max(cosf(PI / 2 * k / 8), 0.06f) * R});
    skin(dome, zd);
    for (int i = 0; i < 24; i++) {
        const float g = 2 * PI * i / 24;
        mb.Strut({0, 0, z2}, P(g, R, z3), main ? 0.007f : 0.004f, cord, SM_PAINT);
        mb.Strut(P(g, R, z3), P(g, R * 0.998f, zd), main ? 0.007f : 0.004f, cord, SM_PAINT);
    }
}

// ---- キュリオシティとパーシビアランス（+X が前、+Y が右、-Z が上、原点は車輪の接地面。NAIF の車体の座標と同じ向き） ----
// 寸法は NASA の報道資料（車体 3.0 × 2.7〜2.8 × 2.2 m、車輪の直径 0.5 m と踏み面の歯 24・48 枚、原子力電池 64 × 66 cm、高利得アンテナ 0.3 m、
// 前面シールド 4.5 m、パラシュートの全長 50 m・開いた直径 16 m・吊りひも 80 本、吊りひも 3 本と配線、8 基のエンジン、燃料タンク 3・ヘリウムタンク 2）。
// 配置は NAIF の座標の定義の図、JPL の設計図と組み立ての写真から。細かい部品の形と位置は目安
static const float ROVER_DECK = 1.10f;   // 車体の上面の高さ m（降下段の付く高さ）
inline Vector3 RvP(float x, float y, float h) { return {x, y, -h}; }

// 車輪: 直径と幅、踏み面の歯。side は外側の向き（+1 / -1）
inline void RoverWheel(ShipMeshBuilder& mb, Vector3 c, bool m20, float side) {
    const Color rim = m20 ? Color{112, 114, 118, 255} : Color{104, 104, 108, 255}, tread = m20 ? Color{136, 138, 142, 255} : Color{128, 128, 132, 255};
    const Color spoke = {186, 186, 188, 255}, hub = {74, 76, 80, 255};
    const float R = m20 ? 0.256f : 0.244f, W = m20 ? 0.17f : 0.20f;
    const Vector3 ax = {0, 1, 0};
    OpenLathe(mb, c, ax, {{-W, R - 0.012f}, {-W * 0.6f, R - 0.002f}, {0, R}, {W * 0.6f, R - 0.002f}, {W, R - 0.012f}}, 48, rim, SM_METAL);
    OpenLathe(mb, c, ax, {{W, R - 0.022f}, {-W, R - 0.022f}}, 48, hub, SM_METAL);
    for (int e = -1; e <= 1; e += 2) OpenLathe(mb, c, {0, (float)e, 0}, {{W, R - 0.012f}, {W, R - 0.03f}}, 48, tread, SM_METAL);
    auto at = [&](float a, float y, float r) { return Vector3{c.x + cosf(a) * r, c.y + y, c.z + sinf(a) * r}; };
    const int n = m20 ? 48 : 24, seg = m20 ? 2 : 4;
    for (int i = 0; i < n; i++) {
        const float a = 2 * PI * i / n;
        auto off = [&](int k) { return m20 ? (k == 1 ? 0.05f : 0.0f) : (k % 2 ? 0.13f : 0.0f); };   // わずかな弓形（48 枚）/ 山形（24 枚）
        for (int k = 0; k < seg; k++)
            mb.Strut(at(a + off(k), -W + 2 * W * k / seg, R + 0.003f), at(a + off(k + 1), -W + 2 * W * (k + 1) / seg, R + 0.003f), 0.0065f, tread, SM_METAL);
    }
    mb.Lathe({c.x, c.y - side * 0.06f, c.z}, {0, side, 0}, {{-0.10f, 0.07f}, {0, 0.085f}, {0.06f, 0.085f}, {0.09f, 0.05f}}, 18, hub, SM_METAL);   // 駆動モーター
    const int ns = 10;
    for (int i = 0; i < ns; i++) {   // 弓なりのチタンのスポーク
        const float a = 2 * PI * i / ns;
        Vector3 q = at(a, side * 0.02f, 0.07f);
        for (int k = 1; k <= 3; k++) {
            const float u = k / 3.0f;
            const Vector3 p = at(a + 0.42f * sinf(u * PI) * 0.5f + 0.18f * u, side * (0.02f + 0.06f * sinf(u * PI)), 0.07f + (R - 0.095f) * u);
            mb.Strut(q, p, 0.0085f, spoke, SM_METAL);
            q = p;
        }
    }
}

// ロッカー・ボギー。stowed: 打ち上げからスカイクレーンの途中までの、車輪をたたんで持ち上げた形（位置は目安）
inline void RoverMobility(ShipMeshBuilder& mb, bool m20, bool stowed) {
    const Color tube = {66, 68, 72, 255}, joint = {150, 150, 154, 255}, act = {92, 94, 98, 255};
    const float r = m20 ? 0.263f : 0.25f, yw = m20 ? 1.17f : 1.18f;
    for (int e = -1; e <= 1; e += 2) {
        const float s = (float)e, lift = stowed ? 0.50f : 0.0f, yy = stowed ? 1.0f : yw, xx = stowed ? 0.72f : 1.06f;
        const Vector3 wf = RvP(xx, yy * s, r + lift), wm = RvP(0, yy * s, r + lift - (stowed ? 0.06f : 0)), wr = RvP(-xx, yy * s, r + lift);
        for (const Vector3& w : {wf, wm, wr}) RoverWheel(mb, w, m20, s);
        const float yi = (yy - (m20 ? 0.24f : 0.27f)) * s;   // 車輪の内側の腕
        const Vector3 piv = RvP(0.24f, 0.70f * s, 0.84f), bog = RvP(-0.46f, 0.80f * s, 0.78f + lift * 0.45f);
        const float ht = stowed ? r + lift + 0.30f : 0.70f;
        const Vector3 af = RvP(xx, yi, ht), ar = RvP(-xx, yi, ht);
        mb.Tube(RvP(0.24f, 0.56f * s, 0.84f), RvP(0.24f, 0.76f * s, 0.84f), 0.10f, 18, joint, SM_METAL);   // 車体の横の軸
        mb.Tube(RvP(0.24f, 0.76f * s, 0.84f), RvP(0.24f, 0.785f * s, 0.84f), 0.065f, 18, tube, SM_METAL);
        mb.Tube(piv, af, 0.046f, 12, tube, SM_METAL);
        mb.Tube(piv, bog, 0.046f, 12, tube, SM_METAL);
        mb.Tube(RvP(-0.46f, 0.74f * s, 0.78f + lift * 0.45f), RvP(-0.46f, 0.87f * s, 0.78f + lift * 0.45f), 0.065f, 16, joint, SM_METAL);
        mb.Tube(bog, ar, 0.040f, 12, tube, SM_METAL);
        const Vector3 mh = {wm.x, yi, wm.z};
        mb.Tube(bog, {mh.x, mh.y, mh.z - 0.10f}, 0.040f, 12, tube, SM_METAL);
        mb.Tube({mh.x, mh.y, mh.z - 0.12f}, mh, 0.045f, 12, act, SM_METAL);
        mb.Tube(mh, wm, 0.05f, 12, act, SM_METAL);
        const Vector3 ends[2][2] = {{af, wf}, {ar, wr}};
        for (auto& p : ends) {   // 四隅の車輪の向きを変えるモーターと、車輪を支える腕
            const Vector3 a = p[0], w = p[1];
            mb.Lathe({a.x, a.y, a.z + 0.07f}, {0, 0, -1}, {{0, 0.075f}, {0.10f, 0.075f}, {0.105f, 0.092f}, {0.13f, 0.092f}, {0.135f, 0.060f}, {0.24f, 0.055f}, {0.25f, 0.03f}}, 18, act, SM_METAL);
            mb.OBox({a.x, a.y, (a.z + 0.07f + w.z) * 0.5f}, {0.045f, 0, 0}, {0, 0.022f, 0}, {0, 0, fabsf(w.z - a.z - 0.07f) * 0.5f}, joint, SM_METAL);
            mb.Tube({w.x, a.y, w.z}, w, 0.05f, 12, act, SM_METAL);
        }
        mb.Strut(RvP(-0.10f, 0.63f * s, 1.15f), RvP(0.18f, 0.72f * s, 0.90f), 0.018f, joint, SM_METAL);   // 差動の棒と左右のロッカーをつなぐ
    }
    mb.Lathe(RvP(-0.10f, 0, ROVER_DECK), {0, 0, -1}, {{0, 0.10f}, {0.03f, 0.10f}, {0.035f, 0.07f}, {0.075f, 0.07f}}, 20, joint, SM_METAL);
    for (int e = -1; e <= 1; e += 2) mb.OBox(RvP(-0.10f, 0.32f * e, 1.15f), {0.045f, 0, 0}, {0, 0.32f, 0}, {0, 0, 0.018f}, tube, SM_METAL);
}

// カメラの塔。o は根元、u は塔の向き、f はカメラの向き
inline void RoverMast(ShipMeshBuilder& mb, Vector3 o, Vector3 u, Vector3 f, bool m20) {
    const Color white = {232, 230, 224, 255}, gray = {150, 150, 154, 255}, dark = {40, 40, 44, 255}, cu = {158, 92, 52, 255};
    const Vector3 r = Vector3Negate(Vector3CrossProduct(f, u));   // 車体の左の側（立てた時）
    auto P = [&](float h, float a, float b) { return Vector3Add(o, Vector3Add(Vector3Scale(u, h), Vector3Add(Vector3Scale(f, a), Vector3Scale(r, b)))); };
    auto box = [&](float h, float a, float b, float dh, float da, float db, Color c, ShipMat m) { mb.OBox(P(h, a, b), Vector3Scale(f, da), Vector3Scale(r, db), Vector3Scale(u, dh), c, m); };
    mb.Lathe(o, u, {{0, 0.085f}, {0.10f, 0.085f}, {0.11f, 0.060f}, {0.20f, 0.060f}}, 20, gray, SM_METAL);
    mb.Tube(P(0.20f, 0, 0), P(0.62f, 0, 0), 0.046f, 18, white, SM_PAINT);
    for (float h : {0.24f, 0.40f, 0.56f}) mb.Tube(P(h, 0, 0), P(h + 0.018f, 0, 0), 0.053f, 18, gray, SM_METAL);
    mb.Lathe(P(0.62f, 0, 0), u, {{0, 0.058f}, {0.06f, 0.072f}, {0.10f, 0.072f}, {0.12f, 0.05f}, {0.17f, 0.05f}}, 20, gray, SM_METAL);
    mb.Tube(P(0.66f, 0, 0), P(0.685f, 0, 0), 0.085f, 20, cu, SM_METAL);                    // 巻いた配線
    // 風と気温を測る 2 本の棒（パーシビアランスの方が長い）
    const float bl = m20 ? 0.30f : 0.17f, bh = m20 ? 0.44f : 0.40f;
    mb.Tube(P(bh, 0.03f, 0.02f), P(bh, 0.03f + bl * 0.5f, 0.02f + bl * 0.87f), 0.016f, 10, white, SM_PAINT);
    mb.Tube(P(bh + 0.05f, 0.03f, -0.02f), P(bh + 0.05f, 0.03f + bl, -0.04f), 0.016f, 10, white, SM_PAINT);
    // カメラの棚と、レーザーの望遠鏡の箱
    box(0.805f, 0.02f, 0, 0.018f, 0.10f, 0.24f, white, SM_PAINT);
    box(0.95f, -0.01f, 0, m20 ? 0.125f : 0.115f, 0.17f, m20 ? 0.205f : 0.195f, white, SM_PAINT);
    box(0.95f, -0.01f, 0, 0.004f, 0.173f, m20 ? 0.208f : 0.198f, {196, 194, 188, 255}, SM_PAINT);
    const float wr = m20 ? 0.078f : 0.062f;
    mb.Lathe(P(0.955f, 0.16f, 0.09f), f, {{0, wr + 0.016f}, {0.012f, wr + 0.016f}, {0.014f, wr}}, 28, gray, SM_METAL);
    mb.Disc(P(0.955f, 0.1755f, 0.09f), f, wr, 28, dark, SM_GLASS);
    for (int e = -1; e <= 1; e += 2) {
        const float b = 0.122f * e;
        box(0.745f, 0.04f, b, 0.046f, 0.075f, 0.050f, m20 ? white : Color{206, 204, 198, 255}, SM_PAINT);   // 左右のマストカム
        box(0.745f, 0.1155f, b, m20 ? 0.032f : (e > 0 ? 0.026f : 0.034f), 0.002f, m20 ? 0.032f : (e > 0 ? 0.026f : 0.034f), dark, SM_GLASS);
        for (int k = 0; k < (m20 ? 1 : 2); k++) {   // 航法カメラ
            const float h = m20 ? 0.75f : 0.765f - 0.042f * k;
            mb.Tube(P(h, -0.02f, 0.212f * e), P(h, 0.09f, 0.212f * e), m20 ? 0.026f : 0.018f, 12, gray, SM_METAL);
            mb.Disc(P(h, 0.0905f, 0.212f * e), f, m20 ? 0.018f : 0.012f, 12, dark, SM_GLASS);
        }
    }
}

// ローバー。mast: 塔と高利得アンテナを立てた形、stowed: 車輪をたたんだ形
inline void MarsRover(ShipMeshBuilder& mb, bool m20, bool mast, bool stowed) {
    const Color white = {230, 228, 220, 255}, shade = {198, 196, 190, 255}, gray = {146, 146, 150, 255}, dark = {54, 54, 58, 255}, black = {28, 28, 32, 255};
    const Color gold = {188, 150, 78, 255}, cu = {156, 90, 50, 255}, alu = {196, 196, 198, 255};
    auto box = [&](float x, float y, float h, float dx, float dy, float dh, Color c, ShipMat m) { mb.Box(RvP(x, y, h), {dx, dy, dh}, c, m); };
    RoverMobility(mb, m20, stowed);
    const float xf = m20 ? 0.92f : 0.84f, xb = -0.74f, xm = (xf + xb) / 2, xh = (xf - xb) / 2;
    // 車体
    box(xm, 0, 0.88f, xh, 0.60f, 0.215f, white, SM_PAINT);
    box(xm, 0, 1.097f, xh + 0.012f, 0.612f, 0.006f, shade, SM_PAINT);
    box(xm, 0, 0.662f, xh - 0.03f, 0.57f, 0.006f, m20 ? gold : alu, SM_METAL);
    for (float x : {-0.35f, 0.05f, 0.45f}) box(x, 0, 0.655f, 0.012f, 0.55f, 0.008f, gray, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {
        const float s = (float)e;
        for (float x : {-0.50f, -0.10f, 0.55f}) box(x, 0.603f * s, 0.88f, 0.16f, 0.004f, 0.16f, shade, SM_PAINT);
        for (float x : {-0.71f, -0.31f, 0.36f, xf - 0.04f})
            for (float h : {0.71f, 1.04f}) mb.Tube(RvP(x, 0.60f * s, h), RvP(x, 0.612f * s, h), 0.012f, 8, gray, SM_METAL);
        mb.Strut(RvP(-0.68f, 0.625f * s, 1.02f), RvP(0.20f, 0.625f * s, 1.00f), 0.012f, cu, SM_METAL);   // 側面の配線
        mb.Strut(RvP(0.20f, 0.625f * s, 1.00f), RvP(0.30f, 0.68f * s, 0.92f), 0.012f, cu, SM_METAL);
    }
    // 原子力電池（後ろへ斜めに上がる）と、左右の熱を受け渡す板
    {
        const float an = 0.62f;
        const Vector3 d = {-cosf(an), 0, -sinf(an)}, n = {-sinf(an), 0, cosf(an)}, y = {0, 1, 0}, b = RvP(-0.80f, 0, 0.96f);
        auto Q = [&](float k, float a, float w) { return Vector3Add(b, Vector3Add(Vector3Scale(d, k), Vector3Add(Vector3Scale(n, a), Vector3Scale(y, w)))); };
        mb.Lathe(b, d, {{-0.08f, 0.10f}, {0.02f, 0.12f}, {0.03f, 0.150f}, {0.60f, 0.150f}, {0.62f, 0.11f}, {0.66f, 0.09f}}, 24, shade, SM_PAINT);
        for (int i = 0; i < 8; i++) {
            const float a = 2 * PI * (i + 0.5f) / 8;
            const Vector3 rr = Vector3Add(Vector3Scale(n, cosf(a)), Vector3Scale(y, sinf(a))), tt = Vector3CrossProduct(d, rr);
            mb.OBox(Vector3Add(Q(0.32f, 0, 0), Vector3Scale(rr, 0.232f)), Vector3Scale(d, 0.27f), Vector3Scale(rr, 0.085f), Vector3Scale(tt, 0.005f), white, SM_PAINT);
        }
        for (int e = -1; e <= 1; e += 2) {
            const float s = 0.40f * e;
            mb.OBox(Q(0.34f, 0.02f, s), Vector3Scale(d, 0.40f), Vector3Scale(n, 0.27f), Vector3Scale(y, 0.014f), white, SM_PAINT);
            for (int k = 0; k < 5; k++) {   // 板の外側を折り返して走る冷却管
                const float a = -0.20f + 0.11f * k;
                mb.Strut(Q(-0.02f, a, s + 0.021f * e), Q(0.70f, a, s + 0.021f * e), 0.007f, alu, SM_METAL);
                if (k < 4) mb.Strut(Q(k % 2 ? -0.02f : 0.70f, a, s + 0.021f * e), Q(k % 2 ? -0.02f : 0.70f, a + 0.11f, s + 0.021f * e), 0.007f, alu, SM_METAL);
            }
            mb.Strut(RvP(-0.72f, s, 1.08f), Q(0.10f, -0.22f, s), 0.016f, gray, SM_METAL);
            mb.Strut(RvP(-0.72f, s, 0.72f), Q(0.30f, 0.24f, s), 0.016f, gray, SM_METAL);
        }
        mb.OBox(Q(0.34f, -0.27f, 0), Vector3Scale(d, 0.02f), Vector3Scale(y, 0.40f), Vector3Scale(n, 0.012f), white, SM_PAINT);
        mb.OBox(Q(0.70f, -0.25f, 0), Vector3Scale(d, 0.02f), Vector3Scale(y, 0.40f), Vector3Scale(n, 0.012f), white, SM_PAINT);
    }
    // 右後ろの UHF アンテナ（らせんを収めた筒）と低利得アンテナ
    mb.Tube(RvP(-0.60f, 0.40f, 1.10f), RvP(-0.60f, 0.40f, 1.36f), 0.022f, 10, white, SM_PAINT);
    box(-0.60f, 0.40f, 1.17f, 0.06f, 0.06f, 0.07f, white, SM_PAINT);
    mb.Lathe(RvP(-0.60f, 0.40f, 1.36f), {0, 0, -1}, {{0, 0.05f}, {0.01f, 0.072f}, {0.22f, 0.072f}, {0.235f, 0.055f}}, 20, gray, SM_PAINT);
    mb.Lathe(RvP(-0.42f, 0.08f, 1.10f), {0, 0, -1}, {{0, 0.03f}, {0.16f, 0.025f}, {0.17f, 0.045f}, {0.20f, 0.045f}, {0.24f, 0.02f}}, 14, white, SM_PAINT);
    // 左の高利得アンテナ（六角形の板。上陸してから立てる）
    {
        const Vector3 g = RvP(-0.36f, -0.40f, 1.10f);
        mb.Lathe(g, {0, 0, -1}, {{0, 0.07f}, {0.08f, 0.07f}, {0.09f, 0.045f}, {mast ? 0.24f : 0.12f, 0.045f}}, 16, gray, SM_METAL);
        const Vector3 dir = mast ? Vector3Normalize({0.35f, -0.35f, -0.87f}) : Vector3{0, 0, -1}, c = Vector3Add(g, {0, 0, mast ? -0.30f : -0.16f});
        mb.Prism(c, Vector3Add(c, Vector3Scale(dir, 0.028f)), 0.16f, 6, 0, white, SM_PAINT);
        mb.Prism(Vector3Add(c, Vector3Scale(dir, 0.028f)), Vector3Add(c, Vector3Scale(dir, 0.032f)), 0.145f, 6, 0, {204, 176, 132, 255}, SM_PAINT);
        mb.Tube(Vector3Subtract(c, Vector3Scale(dir, 0.06f)), c, 0.04f, 12, gray, SM_METAL);
    }
    // 上面の部品
    if (m20) {
        box(0.30f, -0.30f, 1.115f, 0.15f, 0.12f, 0.014f, shade, SM_PAINT);
        box(-0.40f, 0.30f, 1.16f, 0.10f, 0.09f, 0.055f, {150, 96, 52, 255}, SM_METAL);
        mb.Lathe(RvP(0.40f, 0.20f, 1.10f), {0, 0, -1}, {{0, 0.075f}, {0.10f, 0.075f}, {0.11f, 0.05f}}, 18, white, SM_PAINT);     // 塵と日射の計測器
        mb.Lathe(RvP(0.70f, 0.02f, 1.10f), {0, 0, -1}, {{0, 0.02f}, {0.03f, 0.022f}, {0.036f, 0.012f}}, 14, gold, SM_METAL);        // レーザーの反射器
        // 前に突き出た、採取管とビットの回転棚（丸い口と黒い覆い）
        mb.Lathe(RvP(xf - 0.16f, -0.06f, 1.02f), Vector3Normalize({0.75f, 0, -0.66f}), {{0, 0.23f}, {0.10f, 0.23f}, {0.12f, 0.20f}}, 32, dark, SM_PAINT);
        mb.Lathe(Vector3Add(RvP(xf - 0.16f, -0.06f, 1.02f), Vector3Scale(Vector3Normalize({0.75f, 0, -0.66f}), 0.12f)), Vector3Normalize({0.75f, 0, -0.66f}), {{0, 0.15f}, {0.015f, 0.14f}}, 28, alu, SM_METAL);
        box(xf + 0.003f, -0.06f, 0.80f, 0.004f, 0.34f, 0.10f, black, SM_PAINT);                                                     // 内側の試料の作業場の口
        for (int k = 0; k < 6; k++) mb.Tube(RvP(xf, -0.34f + 0.112f * k, 0.80f), RvP(xf + 0.02f, -0.34f + 0.112f * k, 0.80f), 0.026f, 12, gray, SM_METAL);
        box(-0.79f, 0, 0.72f, 0.05f, 0.30f, 0.05f, gray, SM_PAINT);                                                                  // 地中レーダーのアンテナ
    } else {
        mb.Lathe(RvP(0.52f, 0.12f, 1.10f), {0, 0, -1}, {{0, 0.06f}, {0.05f, 0.06f}, {0.06f, 0.075f}, {0.085f, 0.075f}}, 20, gray, SM_METAL);   // SAM の試料の口
        mb.Lathe(RvP(0.52f, -0.06f, 1.10f), {0, 0, -1}, {{0, 0.06f}, {0.05f, 0.06f}, {0.06f, 0.075f}, {0.085f, 0.075f}}, 20, gray, SM_METAL);
        mb.Lathe(RvP(0.68f, -0.24f, 1.10f), {0, 0, -1}, {{0, 0.055f}, {0.07f, 0.055f}, {0.08f, 0.08f}, {0.10f, 0.08f}}, 20, dark, SM_METAL);   // CheMin の口
        box(0.22f, 0.26f, 1.112f, 0.09f, 0.07f, 0.012f, shade, SM_PAINT);
        box(-0.44f, 0.24f, 1.17f, 0.11f, 0.10f, 0.065f, white, SM_PAINT);                                                             // 環境計の箱
        mb.Lathe(RvP(0.20f, -0.10f, 1.10f), {0, 0, -1}, {{0, 0.045f}, {0.012f, 0.045f}, {0.016f, 0.02f}, {0.05f, 0.02f}}, 16, dark, SM_PAINT);   // 日時計の較正板
        for (int k = 0; k < 5; k++) box(xf + 0.012f, -0.28f + 0.05f * k, 0.86f, 0.014f, 0.017f, 0.055f, dark, SM_PAINT);          // 予備のビットの箱など
        box(xf + 0.006f, 0.20f, 0.80f, 0.008f, 0.14f, 0.09f, shade, SM_PAINT);
    }
    for (int k = 0; k < 7; k++) mb.Strut(RvP(-0.02f + 0.09f * k, 0.44f + 0.05f * sinf(k * 1.3f), 1.107f), RvP(0.07f + 0.09f * k, 0.44f + 0.05f * sinf((k + 1) * 1.3f), 1.107f), 0.011f, cu, SM_METAL);
    // 前と後ろの障害物のカメラ
    for (int e = -1; e <= 1; e += 2) {
        for (int k = 0; k < 2; k++) {
            const float y = 0.10f * e + 0.045f * (k ? 1 : -1);
            mb.Lathe(RvP(xf, y, 0.70f), Vector3Normalize({1, 0, 0.9f}), {{-0.02f, 0.02f}, {0.05f, 0.02f}}, 12, gray, SM_METAL);
            mb.Lathe(RvP(xb, 0.45f * e + 0.045f * (k ? 1 : -1), 0.74f), Vector3Normalize({-1, 0, 0.9f}), {{-0.02f, 0.02f}, {0.05f, 0.02f}}, 12, gray, SM_METAL);
        }
    }
    // ロボットアーム（走る時の、車体の前にたたんだ形）と、先の回転する工具の台
    {
        const Vector3 sh = RvP(xf + 0.06f, -0.40f, 0.86f), el = RvP(xf + 0.17f, 0.46f, 0.80f), wr = RvP(xf + 0.30f, -0.18f, 0.90f);
        mb.Lathe(RvP(xf + 0.06f, -0.40f, 0.70f), {0, 0, -1}, {{0, 0.07f}, {0.10f, 0.08f}, {0.22f, 0.08f}, {0.24f, 0.06f}}, 18, gray, SM_METAL);
        box(xf + 0.01f, -0.40f, 0.80f, 0.03f, 0.11f, 0.12f, gray, SM_METAL);
        mb.Tube(sh, el, 0.050f, 16, gray, SM_METAL);
        mb.Tube(RvP(xf + 0.10f, 0.46f, 0.80f), RvP(xf + 0.36f, 0.46f, 0.80f), 0.075f, 18, dark, SM_METAL);
        mb.Tube(RvP(xf + 0.30f, 0.46f, 0.82f), wr, 0.042f, 16, gray, SM_METAL);
        mb.Tube(RvP(xf + 0.30f, -0.18f, 0.80f), RvP(xf + 0.30f, -0.18f, 1.02f), 0.065f, 18, dark, SM_METAL);
        const Vector3 t = RvP(xf + 0.32f, -0.42f, 0.96f);
        mb.Tube(wr, t, 0.05f, 14, gray, SM_METAL);
        mb.Tube({t.x, t.y, t.z + 0.10f}, {t.x, t.y, t.z - 0.10f}, 0.10f, 22, gray, SM_METAL);
        auto tb = [&](float dx, float dy, float dh, float a, float b, float c, Color k) { mb.Box({t.x + dx, t.y + dy, t.z - dh}, {a, b, c}, k, SM_PAINT); };
        if (m20) {
            tb(0.14f, -0.12f, 0.02f, 0.09f, 0.10f, 0.13f, white);                                   // PIXL
            mb.Disc({t.x + 0.231f, t.y - 0.12f, t.z}, {1, 0, 0}, 0.06f, 20, gray, SM_METAL);
            tb(-0.04f, -0.20f, 0.05f, 0.10f, 0.08f, 0.15f, {120, 146, 152, 255});                   // SHERLOC
            for (int k = 0; k < 5; k++) tb(0.02f + 0.045f * k, 0.10f, 0.10f, 0.008f, 0.06f, 0.10f, cu);
            mb.Tube({t.x + 0.02f, t.y + 0.02f, t.z - 0.06f}, {t.x + 0.02f, t.y + 0.02f, t.z + 0.24f}, 0.075f, 20, dark, SM_METAL);   // 岩をくり抜くドリル
            mb.Tube({t.x + 0.02f, t.y + 0.02f, t.z + 0.24f}, {t.x + 0.02f, t.y + 0.02f, t.z + 0.31f}, 0.02f, 12, alu, SM_METAL);
        } else {
            mb.Tube({t.x + 0.02f, t.y - 0.02f, t.z - 0.06f}, {t.x + 0.02f, t.y - 0.02f, t.z + 0.22f}, 0.065f, 20, dark, SM_METAL);   // ドリル
            mb.Tube({t.x + 0.02f, t.y - 0.02f, t.z + 0.22f}, {t.x + 0.02f, t.y - 0.02f, t.z + 0.30f}, 0.014f, 10, alu, SM_METAL);
            tb(0.13f, -0.04f, 0.02f, 0.07f, 0.09f, 0.10f, gray);                                    // 試料をふるう箱
            tb(-0.02f, -0.15f, 0.02f, 0.06f, 0.05f, 0.07f, white);                                  // 接写カメラ
            mb.Tube({t.x - 0.04f, t.y + 0.08f, t.z}, {t.x - 0.04f, t.y + 0.17f, t.z}, 0.045f, 16, gold, SM_METAL);   // X 線の分析器
        }
    }
    const Vector3 mo = RvP(xf - 0.14f, 0.46f, ROVER_DECK);
    if (mast) RoverMast(mb, mo, {0, 0, -1}, {1, 0, 0}, m20);
    else RoverMast(mb, {mo.x, mo.y - 0.02f, mo.z - 0.09f}, {-1, 0, 0}, {0, 0, -1}, m20);   // 上面に寝かせた塔（置き方は目安）
}

// 突入カプセルの背面カバー（縁は z = -0.46、上は z = -2.6）。open: パラシュートを撃ち出した後
static const float EDL_RIM = 0.46f, EDL_TOP = 2.62f;
inline void EdlBackshell(ShipMeshBuilder& mb, bool open) {
    const Color shell = {226, 226, 220, 255}, seam = {184, 184, 180, 255}, in = {38, 38, 42, 255}, hole = {62, 62, 66, 255}, cork = {176, 138, 82, 255};
    const Vector3 up = {0, 0, -1}, o = {0, 0, 0};
    const std::vector<Vector2> out = {{0.46f, 2.245f}, {0.56f, 2.20f}, {1.16f, 1.85f}, {1.62f, 1.50f}, {1.94f, 1.18f}, {2.06f, 1.02f}, {2.09f, 0.86f}};
    OpenLathe(mb, o, up, out, 64, shell, SM_PAINT);
    OpenLathe(mb, o, up, {{2.09f, 0.86f}, {2.54f, 0.74f}, {2.62f, 0.70f}}, 64, shell, SM_PAINT);
    std::vector<Vector2> inn;
    for (int i = (int)out.size() - 1; i >= 0; i--) inn.push_back({out[i].x - 0.03f, out[i].y - 0.05f});
    OpenLathe(mb, o, up, inn, 48, in, SM_PAINT);
    OpenLathe(mb, o, up, {{0.46f, 2.245f}, {0.43f, 2.195f}}, 64, cork, SM_PAINT);
    mb.Disc({0, 0, -2.06f}, {0, 0, 1}, 0.97f, 40, in, SM_PAINT);
    if (open) {
        OpenLathe(mb, o, up, {{2.62f, 0.70f}, {2.12f, 0.66f}}, 64, in, SM_PAINT);
        mb.Disc({0, 0, -2.12f}, up, 0.66f, 40, in, SM_PAINT);
        mb.Lathe({0, 0, -2.12f}, up, {{0, 0.24f}, {0.34f, 0.24f}}, 24, {150, 150, 154, 255}, SM_METAL);   // パラシュートを撃ち出した筒
    } else {
        mb.Disc({0, 0, -2.62f}, up, 0.70f, 64, shell, SM_PAINT);
        OpenLathe(mb, o, up, {{2.622f, 0.42f}, {2.622f, 0.40f}}, 32, seam, SM_PAINT);
    }
    auto R = [&](float h) { for (size_t k = 0; k + 1 < out.size(); k++) if (h <= out[k + 1].x) return out[k].y + (out[k + 1].y - out[k].y) * (h - out[k].x) / (out[k + 1].x - out[k].x); return out.back().y; };
    auto spot = [&](float a, float h, float r, Color c) {   // 面に沿った丸い口
        const float e = 0.02f, sl = (R(h + e) - R(h - e)) / (2 * e);
        const Vector3 n = Vector3Normalize({cosf(a), sinf(a), sl}), p = {cosf(a) * R(h), sinf(a) * R(h), -h};
        mb.Disc(Vector3Add(p, Vector3Scale(n, 0.006f)), n, r * 1.35f, 20, seam, SM_PAINT);
        mb.Disc(Vector3Add(p, Vector3Scale(n, 0.009f)), n, r, 20, c, SM_PAINT);
    };
    for (int q = 0; q < 2; q++)
        for (int k = 0; k < 6; k++) spot(PI * q + (k - 2.5f) * 0.20f, 0.72f, 0.055f, hole);   // 捨てるおもりなどの口
    for (int q = 0; q < 4; q++)
        for (int k = 0; k < 2; k++) spot(PI / 4 + PI / 2 * q + (k ? 0.09f : -0.09f), 1.50f, 0.045f, hole);   // 姿勢を変える 8 基の小さいエンジンの口
    for (float a : {PI * 0.5f, PI * 1.5f}) spot(a, 0.95f, 0.13f, {150, 152, 150, 255});
    auto patch = [&](float a0, float da, float h0, float h1, float off, Color c) {   // 面に沿った四角い板
        std::vector<std::vector<Vector3>> G(2);
        for (int k = 0; k <= 6; k++) {
            const float a = a0 + da * (1 - k / 3.0f);
            G[0].push_back({cosf(a) * (R(h0) + off), sinf(a) * (R(h0) + off), -h0 - off * 0.6f});
            G[1].push_back({cosf(a) * (R(h1) + off), sinf(a) * (R(h1) + off), -h1 - off * 0.6f});
        }
        mb.Grid(G, false, std::vector<std::vector<Color>>(2, std::vector<Color>(7, c)), SM_PAINT);
    };
    for (int q = 0; q < 2; q++) {   // 点検の口のふた
        patch(PI * q, 0.145f, 1.19f, 1.55f, 0.006f, seam);
        patch(PI * q, 0.133f, 1.205f, 1.535f, 0.010f, shell);
    }
}

// 前面シールド（直径 4.5 m、70° の円錐。PICA のタイル。継ぎ目の位置は目安）
inline void EdlHeatshield(ShipMeshBuilder& mb) {
    const Color pica = {146, 106, 66, 255}, seam = {104, 74, 46, 255}, in = {44, 44, 48, 255};
    const Vector3 dn = {0, 0, 1};
    std::vector<Vector2> prof = {{-0.46f, 2.235f}, {-0.40f, 2.25f}, {-0.34f, 2.22f}, {0.254f, 0.59f}};   // 70° の円錐に、半径 1.125 m の丸い先
    for (int k = 1; k <= 5; k++) {
        const float a = (20.0f - 4.0f * k) * DEG2RAD, rn = 1.725f;
        prof.push_back({0.254f + rn * (cosf(a) - cosf(20 * DEG2RAD)), std::max(0.001f, rn * sinf(a))});
    }
    OpenLathe(mb, {0, 0, 0}, dn, prof, 64, pica, SM_PAINT);
    mb.Disc({0, 0, -0.44f}, {0, 0, -1}, 2.2f, 48, in, SM_PAINT);
    auto zc = [&](float r) { return r > 0.59f ? -0.34f + (2.22f - r) / (2.22f - 0.59f) * 0.594f : 0.254f + 0.104f * (1 - r * r / (0.59f * 0.59f)); };
    for (int i = 0; i < 24; i++) {
        const float a = 2 * PI * i / 24, r0 = i % 2 ? 1.15f : 0.55f;
        mb.Strut({cosf(a) * r0, sinf(a) * r0, zc(r0)}, {cosf(a) * 2.2f, sinf(a) * 2.2f, zc(2.2f)}, 0.006f, seam, SM_PAINT);
    }
    for (float r : {0.55f, 1.15f, 1.70f}) OpenLathe(mb, {0, 0, 0}, dn, {{zc(r + 0.008f) + 0.004f, r + 0.008f}, {zc(r - 0.008f) + 0.004f, r - 0.008f}}, 64, seam, SM_PAINT);
}

// 降下段。原点はローバーの上面に付く所で、-Z が上、+X がローバーの前
inline void SkycraneStage(ShipMeshBuilder& mb) {
    const Color alu = {200, 200, 204, 255}, foil = {212, 212, 214, 255}, crease = {164, 164, 170, 255}, carbon = {44, 44, 48, 255}, noz = {168, 164, 158, 255};
    const Color cu = {170, 120, 60, 255}, brass = {186, 164, 108, 255}, spool = {118, 78, 50, 255};
    auto hex = [&](float r, float h, int i) { const float a = PI / 3 * i + PI / 6; return RvP(cosf(a) * r, sinf(a) * r, h); };
    std::vector<Vector2> plate;
    for (int i = 0; i < 6; i++) plate.push_back({hex(1.02f, 0, i).x, hex(1.02f, 0, i).y});
    mb.Extrude(plate, -0.36f, -0.40f, alu, SM_METAL);
    for (int i = 0; i < 6; i++) {
        const Vector3 a = hex(0.90f, 0.98f, i), b = hex(0.90f, 0.98f, i + 1), c = hex(1.0f, 0.40f, i), d = hex(1.0f, 0.40f, i + 1);
        mb.Tube(a, b, 0.036f, 8, alu, SM_METAL);
        mb.Tube(a, c, 0.030f, 8, alu, SM_METAL);
        mb.Tube(i % 2 ? a : b, i % 2 ? d : c, 0.020f, 8, alu, SM_METAL);
        mb.Lathe({a.x, a.y, a.z + 0.03f}, {0, 0, -1}, {{0, 0.055f}, {0.09f, 0.055f}}, 12, alu, SM_METAL);
        mb.Strut(a, RvP(0, 0, 0.95f), 0.014f, alu, SM_METAL);
    }
    for (int i = 0; i < 3; i++) {   // ローバーに付く 3 か所の足
        const float a = 2 * PI * i / 3 + PI;
        mb.Tube(RvP(cosf(a) * 0.45f, sinf(a) * 0.45f, 0.02f), RvP(cosf(a) * 0.62f, sinf(a) * 0.62f, 0.38f), 0.030f, 10, alu, SM_METAL);
    }
    auto wrap = [&](Vector3 c, float r, Color k) {   // 断熱材で包んだ球のタンク
        std::vector<Vector2> p;
        for (int j = 0; j <= 10; j++) { const float a = PI * j / 10 - PI / 2; p.push_back({sinf(a) * r * 1.04f, std::max(0.001f, cosf(a) * r)}); }
        OpenLathe(mb, c, {0, 0, -1}, p, 20, k, SM_METAL);
        for (int j = 0; j < 5; j++) { const float h = (-0.7f + 0.35f * j) * r; OpenLathe(mb, c, {0, 0, -1}, {{h, sqrtf(r * r - h * h) + 0.012f}, {h + 0.02f, sqrtf(r * r - h * h) + 0.012f}}, 20, crease, SM_METAL); }
    };
    for (int i = 0; i < 3; i++) { const float a = 2 * PI * i / 3 + PI / 3; wrap(RvP(cosf(a) * 0.58f, sinf(a) * 0.58f, 0.74f), 0.315f, foil); }
    for (int i = 0; i < 2; i++) { const float a = 2 * PI * i / 3 + PI * 2 / 3; wrap(RvP(cosf(a) * 0.66f, sinf(a) * 0.66f, 0.66f), 0.20f, foil); }
    // 吊りひもを巻いた円錐の巻き枠と、ひもの出る速さを抑えるブレーキ（長さ 2/3 m）
    mb.Lathe(RvP(0, 0, 0.22f), {0, 0, -1}, {{0, 0.17f}, {0.03f, 0.17f}, {0.035f, 0.155f}, {0.44f, 0.085f}, {0.45f, 0.12f}, {0.47f, 0.12f}}, 24, spool, SM_METAL);
    for (int k = 0; k < 9; k++) OpenLathe(mb, RvP(0, 0, 0.27f + 0.042f * k), {0, 0, -1}, {{-0.012f, 0.150f - 0.0072f * k}, {0, 0.162f - 0.0072f * k}, {0.012f, 0.150f - 0.0072f * k}}, 24, {206, 190, 160, 255}, SM_PAINT);
    mb.Lathe(RvP(0, 0, 0.69f), {0, 0, -1}, {{0, 0.14f}, {0.18f, 0.14f}}, 24, brass, SM_METAL);
    // 四隅に 2 基ずつの主エンジン
    for (int q = 0; q < 4; q++) {
        const float a = (q % 2 ? -1 : 1) * (q < 2 ? 0.93f : PI - 0.93f);
        const Vector3 rd = {cosf(a), sinf(a), 0}, tg = {-sinf(a), cosf(a), 0};
        auto E = [&](float r, float t, float h) { return Vector3Add(Vector3Add(Vector3Scale(rd, r), Vector3Scale(tg, t)), Vector3{0, 0, -h}); };
        mb.OBox(E(1.50f, 0, 0.36f), Vector3Scale(tg, 0.27f), Vector3Scale(rd, 0.05f), {0, 0, 0.045f}, alu, SM_METAL);
        for (int e = -1; e <= 1; e += 2) {
            mb.Tube(E(1.50f, 0.24f * e, 0.38f), E(0.86f, 0.30f * e, 0.96f), 0.026f, 8, alu, SM_METAL);
            mb.Tube(E(1.48f, 0.22f * e, 0.34f), E(0.94f, 0.34f * e, 0.38f), 0.026f, 8, alu, SM_METAL);
            const Vector3 ax = Vector3Normalize(Vector3Add(Vector3Scale(rd, 0.16f), {0, 0, 1}));
            mb.Lathe(E(1.50f, 0.165f * e, 0.32f), ax, {{0, 0.04f}, {0.04f, 0.095f}, {0.20f, 0.095f}, {0.22f, 0.06f}, {0.26f, 0.045f}}, 20, noz, SM_METAL);
            OpenLathe(mb, E(1.50f, 0.165f * e, 0.32f), ax, {{0.26f, 0.045f}, {0.32f, 0.078f}, {0.42f, 0.110f}, {0.54f, 0.130f}}, 24, noz, SM_METAL);
            OpenLathe(mb, E(1.50f, 0.165f * e, 0.32f), ax, {{0.54f, 0.126f}, {0.42f, 0.105f}, {0.28f, 0.045f}}, 24, noz, SM_NOZZLE);
            mb.Strut(E(1.44f, 0.12f * e, 0.42f), E(1.0f, 0.10f * e, 0.46f), 0.014f, cu, SM_METAL);
        }
        mb.OBox(E(1.38f, 0, 0.52f), Vector3Scale(tg, 0.12f), Vector3Scale(rd, 0.09f), {0, 0, 0.06f}, foil, SM_METAL);   // 弁の箱
        for (int k = 0; k < 2; k++)   // 姿勢を保つ小さいエンジン
            mb.Lathe(E(1.58f, k ? 0.20f : -0.20f, 0.45f), Vector3Normalize(Vector3Add(rd, Vector3Scale(tg, k ? 0.8f : -0.8f))), {{0, 0.012f}, {0.03f, 0.02f}, {0.08f, 0.035f}}, 12, noz, SM_METAL);
    }
    // 前に張り出した着陸レーダー（6 枚の円いアンテナ）と、黒い支え
    mb.OBox(RvP(1.50f, 0, 0.06f), {0.15f, 0, 0.03f}, {0, 0.46f, 0}, {-0.03f, 0, 0.15f}, foil, SM_METAL);
    mb.OBox(RvP(1.56f, 0, -0.06f), {0.17f, 0, 0}, {0, 0.36f, 0}, {0, 0, 0.09f}, foil, SM_METAL);
    for (int k = 0; k < 4; k++) mb.OBox(RvP(1.50f, -0.36f + 0.24f * k, 0.07f), {0.158f, 0, 0.032f}, {0, 0.008f, 0}, {-0.032f, 0, 0.158f}, crease, SM_METAL);
    const float dz[6][5] = {{1.52f, 0, 0, 0, 1}, {1.60f, -0.24f, 0, -0.35f, 1}, {1.60f, 0.24f, 0, 0.35f, 1}, {1.72f, -0.14f, 0.55f, -0.1f, 1}, {1.72f, 0.14f, 0.55f, 0.1f, 1}, {1.42f, 0.30f, -0.2f, 0.2f, 1}};
    for (auto& p : dz) mb.Lathe(RvP(p[0], p[1], -0.14f), Vector3Normalize({p[2], p[3], p[4]}), {{0, 0.10f}, {0.05f, 0.10f}, {0.06f, 0.085f}}, 22, {120, 122, 128, 255}, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {
        mb.Tube(RvP(1.44f, 0.34f * e, 0.18f), RvP(0.80f, 0.42f * e, 0.96f), 0.026f, 8, carbon, SM_PAINT);
        mb.Tube(RvP(1.44f, 0.30f * e, 0.14f), RvP(0.88f, 0.10f * e, 0.38f), 0.026f, 8, carbon, SM_PAINT);
    }
    // 後ろの電子機器の箱と、横の無線の箱・アンテナ
    mb.Box(RvP(-1.12f, 0, 0.55f), {0.13f, 0.34f, 0.19f}, carbon, SM_PAINT);
    for (int k = 0; k < 7; k++) mb.Box(RvP(-1.265f, -0.30f + 0.10f * k, 0.55f), {0.018f, 0.006f, 0.18f}, {70, 70, 74, 255}, SM_PAINT);
    mb.Box(RvP(0.10f, -1.06f, 0.55f), {0.20f, 0.10f, 0.15f}, foil, SM_METAL);
    mb.Box(RvP(0.10f, 1.06f, 0.55f), {0.18f, 0.10f, 0.13f}, carbon, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) mb.Lathe(RvP(0.42f * e, 1.10f, 0.62f), Vector3Normalize({0.1f * e, 0.5f, -0.86f}), {{0, 0.12f}, {0.03f, 0.13f}, {0.035f, 0.05f}, {0.06f, 0.05f}}, 24, {136, 138, 142, 255}, SM_METAL);
    mb.Tube(RvP(-0.30f, -0.72f, 0.98f), RvP(-0.30f, -0.72f, 1.30f), 0.012f, 8, carbon, SM_PAINT);
}

// 円板・隙間・帯の形のパラシュート。背面カバーの上の端から全長 50 m、80 本の吊りひも。m20: 2 進数で言葉と座標を縫い込んだ柄
// （NASA の図 PIA24431 で読み取った並び。下から見て時計回り、7 桁の数の前に 3 枚の白、1 が橙、余りの組はすべて橙）
inline void EdlParachute(ShipMeshBuilder& mb, bool m20) {
    const Color wh = {238, 234, 224, 255}, og = {226, 112, 48, 255}, line = {214, 208, 190, 255};
    const int N = 80;
    const int ring[4][8] = {{4, 1, 18, 5, -1, -1, -1, -1},            // DARE（いちばん内側）
                            {20, 25, -1, -1, 13, 9, 7, 8},             // MIGHTY（5 組めから始まって一回りする）
                            {-1, -1, 20, 8, 9, 14, 7, 19},             // THINGS
                            {34, 11, 58, 14, 118, 10, 31, 23}};        // 北緯 34°11′58″、西経 118°10′31″（JPL の座標）
    auto color = [&](int rg, int g) {
        if (m20) {
            const int v = ring[rg][g / 10], b = g % 10;
            return v < 0 || (b >= 3 && (v >> (9 - b)) & 1) ? og : wh;
        }
        // キュリオシティ: 白い円板と橙の帯に、目印の色違いの筋（風洞の写真と NASA の想像図。並びは目安）
        const bool lone = g == 5 || g == 46, tick = g == 25 || g == 27 || g == 29 || g == 64 || g == 66;
        if (rg == 3) return lone || tick ? wh : og;
        return (lone && rg > 0) || (tick && rg == 2) ? og : wh;
    };
    const float R = 8.0f, skirt = EDL_TOP + 41.8f, bandTop = skirt + 2.6f, disk = bandTop + 0.95f, rise = EDL_TOP + 50.0f - disk, conf = EDL_TOP + 6.0f;
    auto pt = [&](float a, float r, float h) { return Vector3{cosf(a) * r, -sinf(a) * r, -h}; };
    auto gore = [&](int g, float r0, float h0, float r1, float h1, float puff, Color c) {   // 縫い目の間が少しふくらむ 1 枚
        std::vector<std::vector<Vector3>> P(2);
        for (int k = 0; k < 3; k++) {
            const float a = 2 * PI * (g + 0.5f * k) / N, b = k == 1 ? 1 + puff : 1;
            P[0].push_back(pt(a, r0 * b, h0));
            P[1].push_back(pt(a, r1 * b, h1));
        }
        mb.Grid(P, false, std::vector<std::vector<Color>>(2, std::vector<Color>(3, c)), SM_PAINT);
    };
    const float edge = R * 0.95f, u0 = 0.09f;
    const int M = 11;
    auto prof = [&](float u) { return Vector2{edge * sinf(u * PI / 2 * 0.94f) / sinf(PI / 2 * 0.94f), disk + rise * (cosf(u * PI / 2 * 0.94f) - cosf(PI / 2 * 0.94f)) / (1 - cosf(PI / 2 * 0.94f))}; };
    for (int g = 0; g < N; g++) {
        for (int k = 0; k < M; k++) {
            const float a = u0 + (1 - u0) * k / M, b = u0 + (1 - u0) * (k + 1) / M;
            const Vector2 p = prof(a), q = prof(b);
            gore(g, p.x, p.y, q.x, q.y, 0.012f, color(k < 3 ? 0 : k < 7 ? 1 : 2, g));
        }
        gore(g, R * 0.985f, bandTop, R, bandTop - 1.3f, 0.012f, color(3, g));
        gore(g, R, bandTop - 1.3f, R * 0.975f, skirt, 0.012f, color(3, g));
        const float a = 2 * PI * g / N;
        mb.Strut(pt(a, edge, disk), pt(a, R * 0.985f, bandTop), 0.012f, line, SM_PAINT);
        mb.Strut(pt(a, R * 0.975f, skirt), pt(a, 0.05f, conf), 0.010f, line, SM_PAINT);
    }
    mb.Tube({0, 0, -conf}, {0, 0, -(EDL_TOP + 2.2f)}, 0.05f, 10, line, SM_PAINT);   // 1 本にまとまったひもと、カバーに付く 3 本
    for (int i = 0; i < 3; i++) {
        const float a = 2 * PI * i / 3;
        mb.Tube({0, 0, -(EDL_TOP + 2.2f)}, {cosf(a) * 0.68f, sinf(a) * 0.68f, -EDL_TOP}, 0.035f, 8, line, SM_PAINT);
    }
}

// ---- スピリット・オポチュニティ・フェニックス・インサイト（-Z が上） ----
// 寸法は NASA の報道資料（突入カプセルの直径 2.65 m・高さ 1.6 m、着陸機を吊るひも 20 m、ローバー 1.6 × 2.3 × 1.5 m、フェニックスの甲板 1.5 m・
// 太陽電池を開いた幅 5.52 m・腕 2.35 m・気象の塔の上まで 2.2 m、インサイトの甲板 1.56 m・幅 6.00 m・太陽電池 2.15 m・腕 1.8 m・
// パラシュートは背面カバーの上 26 m まで）。配置は NAIF の座標の定義の図、組み立てと試験の写真、火星での自撮りから。細かい部品の形と位置は目安

// 凸多角形の板（上面 h、厚さ th）と、上面の格子の線（x の向きに sx、y の向きに sy おき。0 なら引かない）
inline void PanelPoly(ShipMeshBuilder& mb, const std::vector<Vector2>& p, float h, float th, float sx, float sy, Color cell, Color line) {
    mb.Extrude(p, -h, -(h - th), cell, SM_PAINT);
    auto cut = [&](int ax, float v) {   // 座標 ax = v の直線と多角形の交わり
        float lo = 1e9f, hi = -1e9f;
        for (size_t i = 0; i < p.size(); i++) {
            const Vector2 a = p[i], b = p[(i + 1) % p.size()];
            const float a0 = ax ? a.y : a.x, b0 = ax ? b.y : b.x, a1 = ax ? a.x : a.y, b1 = ax ? b.x : b.y;
            if ((a0 - v) * (b0 - v) >= 0) continue;
            const float q = a1 + (b1 - a1) * (v - a0) / (b0 - a0);
            lo = std::min(lo, q);
            hi = std::max(hi, q);
        }
        if (hi - lo < 0.02f) return;
        const float m = (lo + hi) / 2, d = (hi - lo) / 2;
        if (ax) mb.Quad({m, v, -h - 0.0015f}, {d, 0, 0}, {0, -0.0022f, 0}, line, SM_PAINT);
        else mb.Quad({v, m, -h - 0.0015f}, {0.0022f, 0, 0}, {0, -d, 0}, line, SM_PAINT);
    };
    for (int k = -60; k <= 60; k++) {
        if (sx > 0) cut(0, (k + 0.5f) * sx);
        if (sy > 0) cut(1, (k + 0.5f) * sy);
    }
}

// 直径 2.65 m の突入カプセル。rim は合わせ目の高さ。mer: スピリット・オポチュニティ（青い帯と黒い筋）、そうでなければフェニックス・インサイト
// （上の筒に巻いた UHF アンテナと、横のエンジンを出す 4 か所の切り欠き）
// 前面シールド（70° の円錐。SLA-561 の断熱材）。合わせ目の高さ rim
inline void SmallShield(ShipMeshBuilder& mb, float rim, bool mer) {
    const Color in = mer ? Color{150, 104, 56, 255} : Color{54, 52, 50, 255}, sla = {176, 142, 96, 255};
    std::vector<Vector2> p = {{0.0f, 1.325f}, {0.03f, 1.325f}, {0.065f, 1.30f}, {0.43f, 0.30f}};
    for (int k = 1; k <= 5; k++) { const float a = (20.0f - 4.0f * k) * DEG2RAD, rn = 0.877f; p.push_back({0.43f + rn * (cosf(a) - cosf(20 * DEG2RAD)), std::max(0.001f, rn * sinf(a))}); }
    OpenLathe(mb, {0, 0, -rim}, {0, 0, 1}, p, 56, sla, SM_PAINT);
    mb.Disc({0, 0, -rim}, {0, 0, -1}, 1.28f, 40, in, SM_PAINT);
}
static const float SMALL_SHELL_H = 1.06f;   // 合わせ目から上の端まで
inline void SmallShell(ShipMeshBuilder& mb, float rim, bool mer, bool shield, bool open) {
    const Color shell = mer ? Color{232, 230, 224, 255} : Color{226, 222, 208, 255}, in = mer ? Color{150, 104, 56, 255} : Color{54, 52, 50, 255};
    const Color steel = {190, 190, 194, 255}, dark = {40, 40, 44, 255}, blue = {44, 96, 160, 255};
    const Vector3 o = {0, 0, -rim}, up = {0, 0, -1};
    const std::vector<Vector2> out = {{0.0f, 1.325f}, {0.05f, 1.318f}, {0.86f, 0.50f}, {0.90f, 0.42f}};
    OpenLathe(mb, o, up, out, 56, shell, SM_PAINT);
    OpenLathe(mb, o, up, {{0.88f, 0.38f}, {0.84f, 0.45f}, {0.03f, 1.28f}, {0.0f, 1.285f}}, 56, in, SM_PAINT);
    OpenLathe(mb, o, up, {{0.0f, 1.285f}, {-0.002f, 1.325f}}, 56, steel, SM_METAL);
    OpenLathe(mb, o, up, {{0.90f, 0.42f}, {0.92f, 0.40f}, {SMALL_SHELL_H, 0.38f}}, 40, mer ? blue : dark, SM_PAINT);
    if (open) {
        OpenLathe(mb, o, up, {{SMALL_SHELL_H, 0.38f}, {SMALL_SHELL_H, 0.34f}, {0.92f, 0.34f}}, 40, steel, SM_METAL);
        mb.Disc({0, 0, -rim - 0.92f}, up, 0.34f, 32, dark, SM_PAINT);
        mb.Lathe({0, 0, -rim - 0.92f}, up, {{0, 0.12f}, {0.12f, 0.12f}}, 20, steel, SM_METAL);
    } else mb.Disc({0, 0, -rim - SMALL_SHELL_H}, up, 0.38f, 40, shell, SM_PAINT);
    mb.Disc({0, 0, -rim - 0.88f}, {0, 0, 1}, 0.38f, 32, in, SM_PAINT);
    auto R = [&](float h) { return h < 0.05f ? 1.32f : 1.318f + (h - 0.05f) / 0.81f * (0.50f - 1.318f); };
    const float nl = sqrtf(1 + 1.0099f * 1.0099f);
    auto N = [&](float a) { return Vector3{cosf(a) / nl, sinf(a) / nl, -1.0099f / nl}; };
    auto P = [&](float a, float h, float off) { return Vector3Add({cosf(a) * R(h), sinf(a) * R(h), -rim - h}, Vector3Scale(N(a), off)); };
    auto hole = [&](float a, float h, float r) {
        mb.Disc(P(a, h, 0.006f), N(a), r * 1.3f, 20, steel, SM_METAL);
        mb.Disc(P(a, h, 0.009f), N(a), r, 20, dark, SM_PAINT);
    };
    if (mer) {
        for (int i = 0; i < 6; i++) hole(PI / 3 * i + 0.5f, 0.26f, 0.05f);          // 空気抜きと、小さいロケットの口
        for (int i = 0; i < 3; i++) {
            const float a = 2 * PI * i / 3;
            hole(a + 0.18f, 0.60f, 0.055f);
            for (int e = -1; e <= 1; e += 2) mb.Strut(P(a + 0.035f * e, 0.10f, 0.002f), P(a + 0.075f * e, 0.84f, 0.002f), 0.009f, dark, SM_PAINT);
        }
    } else {
        for (int i = 0; i < 4; i++) {   // 横のエンジンの切り欠き
            const float a = PI / 4 + PI / 2 * i;
            const Vector3 t = {-sinf(a), cosf(a), 0};
            mb.OBox(P(a, 0.20f, -0.012f), Vector3Scale(t, 0.13f), Vector3Scale(Vector3CrossProduct(N(a), t), 0.085f), Vector3Scale(N(a), 0.022f), dark, SM_PAINT);
            for (int e = -1; e <= 1; e += 2) mb.Lathe(P(a + 0.045f * e, 0.20f, 0.0f), N(a), {{0, 0.02f}, {0.05f, 0.04f}}, 12, steel, SM_METAL);
        }
        for (int i = 0; i < 8; i++) {
            const float a = 2 * PI * i / 8;
            mb.OBox({cosf(a) * 0.392f, sinf(a) * 0.392f, -rim - 0.99f}, {cosf(a) * 0.006f, sinf(a) * 0.006f, 0}, {-sinf(a) * 0.09f, cosf(a) * 0.09f, 0}, {0, 0, 0.045f}, {176, 130, 74, 255}, SM_METAL);
        }
    }
    for (int i = 0; i < 6; i++) {   // 前面シールドを留める金具
        const float a = PI / 3 * i + 0.2f;
        mb.OBox({cosf(a) * 1.322f, sinf(a) * 1.322f, -rim - 0.02f}, {cosf(a) * 0.012f, sinf(a) * 0.012f, 0}, {-sinf(a) * 0.035f, cosf(a) * 0.035f, 0}, {0, 0, 0.03f}, steel, SM_METAL);
    }
    if (shield) SmallShield(mb, rim, mer);
}

// スピリットの背面カバーの、着地の前に速さを落とす 3 本のロケット
inline void MerRockets(ShipMeshBuilder& mb, float rim) {
    for (int k = 0; k < 3; k++) {
        const float a = 2 * PI * k / 3 + 0.5f;
        mb.Tube({cosf(a) * 0.98f, sinf(a) * 0.98f, -rim - 0.12f}, {cosf(a) * 0.55f, sinf(a) * 0.55f, -rim - 0.62f}, 0.065f, 16, {168, 52, 44, 255}, SM_PAINT);
        mb.Lathe({cosf(a) * 0.98f, sinf(a) * 0.98f, -rim - 0.12f}, {cosf(a) * 0.65f, sinf(a) * 0.65f, 0.76f}, {{0, 0.03f}, {0.09f, 0.055f}}, 14, {120, 120, 124, 255}, SM_METAL);
    }
}
// 円板・隙間・帯の形のパラシュート。z = -top から上へ全長 total、開いた半径 R、N 枚の布。円板は橙と白の縞、band: 帯も縞（そうでなければ白）
inline void StripedChute(ShipMeshBuilder& mb, float top, float R, float total, int N, bool band) {
    const Color wh = {240, 236, 226, 255}, og = {226, 112, 44, 255}, line = {214, 208, 190, 255};
    const float skirt = top + total - 1.06f * R, bandTop = skirt + 0.34f * R, disk = bandTop + 0.12f * R, rise = top + total - disk, conf = top + 2.2f;
    auto pt = [&](float a, float r, float h) { return Vector3{cosf(a) * r, -sinf(a) * r, -h}; };
    auto gore = [&](int g, float r0, float h0, float r1, float h1, Color c) {
        std::vector<std::vector<Vector3>> P(2);
        for (int k = 0; k < 3; k++) {
            const float a = 2 * PI * (g + 0.5f * k) / N, b = k == 1 ? 1.018f : 1;
            P[0].push_back(pt(a, r0 * b, h0));
            P[1].push_back(pt(a, r1 * b, h1));
        }
        mb.Grid(P, false, std::vector<std::vector<Color>>(2, std::vector<Color>(3, c)), SM_PAINT);
    };
    const float w = PI / 2 * 0.94f, edge = R * 0.95f;
    auto prof = [&](float u) { return Vector2{edge * sinf(u * w) / sinf(w), disk + rise * (cosf(u * w) - cosf(w)) / (1 - cosf(w))}; };
    for (int g = 0; g < N; g++) {
        const Color c = g % 2 ? wh : og, b = band ? c : wh;
        const int M = 9;
        for (int k = 0; k < M; k++) {
            const Vector2 p = prof(0.08f + 0.92f * k / M), q = prof(0.08f + 0.92f * (k + 1) / M);
            gore(g, p.x, p.y, q.x, q.y, c);
        }
        gore(g, R * 0.985f, bandTop, R, (bandTop + skirt) / 2, b);
        gore(g, R, (bandTop + skirt) / 2, R * 0.975f, skirt, b);
        const float a = 2 * PI * g / N;
        mb.Strut(pt(a, edge, disk), pt(a, R * 0.985f, bandTop), 0.008f, line, SM_PAINT);
        mb.Strut(pt(a, R * 0.975f, skirt), pt(a, 0.03f, conf), 0.007f, line, SM_PAINT);
    }
    mb.Tube({0, 0, -conf}, {0, 0, -(top + 0.9f)}, 0.025f, 10, line, SM_PAINT);
    for (int i = 0; i < 3; i++) { const float a = 2 * PI * i / 3; mb.Tube({0, 0, -(top + 0.9f)}, {cosf(a) * 0.36f, sinf(a) * 0.36f, -top}, 0.018f, 8, line, SM_PAINT); }
}

// ふくらんだエアバッグ: 四面体の着陸機の 4 つの面に、6 つの球を三角に並べた袋を 1 つずつ（全体の大きさ約 5 m）。h は中心の高さ
inline void MerAirbags(ShipMeshBuilder& mb, float h) {
    const Color bag = {232, 224, 206, 255}, seam = {206, 128, 82, 255};
    const float R = 0.86f;
    for (int f = 0; f < 4; f++) {
        const float a0 = 2 * PI * f / 3, s = 2 * sqrtf(2.0f) / 3;
        const Vector3 n = f == 3 ? Vector3{0, 0, 1} : Vector3{cosf(a0) * s, sinf(a0) * s, -1.0f / 3};
        const Vector3 u = f == 3 ? Vector3{1, 0, 0} : Vector3Normalize(Vector3Subtract({0, 0, -1}, Vector3Scale(n, 1.0f / 3))), v = Vector3CrossProduct(n, u);
        for (int k = 0; k < 6; k++) {
            const float a = PI / 3 * k + (f == 3 ? PI : 0), q = k % 2 ? 0.68f : 1.36f, d = k % 2 ? 1.20f : 1.06f;
            const Vector3 c = Vector3Add({0, 0, -h}, Vector3Add(Vector3Scale(n, d), Vector3Add(Vector3Scale(u, cosf(a) * q), Vector3Scale(v, sinf(a) * q))));
            const Vector3 ax = Vector3Normalize(Vector3Add(n, Vector3Add(Vector3Scale(u, cosf(a) * 0.35f), Vector3Scale(v, sinf(a) * 0.35f))));
            const Vector3 e = Vector3Normalize(Vector3CrossProduct(ax, fabsf(ax.z) < 0.9f ? Vector3{0, 0, 1} : Vector3{1, 0, 0})), g = Vector3CrossProduct(ax, e);
            std::vector<Vector2> p;
            for (int j = 0; j <= 12; j++) { const float t = PI * j / 12; p.push_back({-cosf(t) * R, std::max(0.001f, sinf(t) * R)}); }
            // 縫い目の間が少しふくらむ球
            std::vector<std::vector<Vector3>> G;
            const int L = 8, M = 4 * L;
            for (const Vector2& w : p) {
                std::vector<Vector3> row;
                for (int j = 0; j < M; j++) {
                    const float b = 2 * PI * j / M, r = w.y * (0.985f + 0.03f * fabsf(sinf(b * L / 2)));
                    row.push_back(Vector3Add(Vector3Add(c, Vector3Scale(ax, w.x)), Vector3Add(Vector3Scale(e, cosf(b) * r), Vector3Scale(g, sinf(b) * r))));
                }
                G.push_back(row);
            }
            mb.Grid(G, true, std::vector<std::vector<Color>>(G.size(), std::vector<Color>(M, bag)), SM_PAINT);
            for (int j = 0; j < L; j++)
                for (int i = 5; i < 11; i++) {
                    const float b = 2 * PI * j / L;
                    auto S = [&](int m) { return Vector3Add(Vector3Add(c, Vector3Scale(ax, p[m].x * 1.004f)), Vector3Add(Vector3Scale(e, cosf(b) * p[m].y * 0.99f), Vector3Scale(g, sinf(b) * p[m].y * 0.99f))); };
                    mb.Strut(S(i), S(i + 1), 0.013f, seam, SM_PAINT);
                }
            OpenLathe(mb, Vector3Add(c, Vector3Scale(ax, R)), ax, {{-0.004f, 0.13f}, {0.008f, 0.12f}, {0.002f, 0.10f}}, 16, seam, SM_PAINT);
        }
    }
}

// 四面体にたたんだ着陸機（しぼんだエアバッグの包みを外に付けた形）。底の高さ h
inline void MerLanderFolded(ShipMeshBuilder& mb, float h) {
    const Color frame = {70, 70, 74, 255}, bag = {224, 214, 194, 255}, strap = {150, 120, 84, 255}, alu = {186, 186, 190, 255};
    const float r = 0.92f, H = 1.18f;
    Vector3 b[6];   // 角を落とした底の三角形
    for (int i = 0; i < 6; i++) { const float a = 2 * PI * (i / 2) / 3 + (i % 2 ? 0.16f : -0.16f) + PI / 3; b[i] = {cosf(a) * r, sinf(a) * r, -h}; }
    const Vector3 top = {0, 0, -h - H};
    auto T = [&](int i) { return VLerp(b[i], top, 0.84f); };
    for (int i = 0; i < 6; i++) {
        const int j = (i + 1) % 6;
        const Vector3 m = VLerp(b[i], b[j], 0.5f), out = {m.x, m.y, 0};
        mb.Face(b[i], b[j], T(j), out, frame, SM_PAINT);
        mb.Face(b[i], T(j), T(i), out, frame, SM_PAINT);
        mb.Tube(b[i], T(i), 0.022f, 8, alu, SM_METAL);
        mb.Tube(b[i], b[j], 0.022f, 8, alu, SM_METAL);
        if (i % 2) {   // 広い 3 つの面に、折りたたんだ袋
            const Vector3 n = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(b[j], b[i]), Vector3Subtract(T(i), b[i])));
            const Vector3 o = Vector3DotProduct(n, out) > 0 ? n : Vector3Negate(n);
            for (int k = 0; k < 7; k++) {
                const float t0 = 0.05f + 0.115f * k, t1 = t0 + 0.105f, in = 0.10f;
                const Vector3 p0 = VLerp(VLerp(b[i], T(i), t0), VLerp(b[j], T(j), t0), in), p1 = VLerp(VLerp(b[i], T(i), t0), VLerp(b[j], T(j), t0), 1 - in);
                const Vector3 q0 = VLerp(VLerp(b[i], T(i), t1), VLerp(b[j], T(j), t1), in), q1 = VLerp(VLerp(b[i], T(i), t1), VLerp(b[j], T(j), t1), 1 - in);
                const Vector3 a = Vector3Scale(Vector3Add(p0, q0), 0.5f), c = Vector3Scale(Vector3Add(p1, q1), 0.5f);
                mb.Tube(Vector3Add(a, Vector3Scale(o, 0.03f)), Vector3Add(c, Vector3Scale(o, 0.03f)), 0.066f + 0.008f * (k % 2), 12, bag, SM_PAINT);
            }
            for (float t : {0.3f, 0.7f}) mb.Strut(Vector3Add(VLerp(b[i], b[j], t), Vector3Scale(o, 0.108f)), Vector3Add(VLerp(T(i), T(j), t), Vector3Scale(o, 0.108f)), 0.012f, strap, SM_PAINT);
        }
    }
    for (int k = 0; k < 5; k++) {   // 底の袋
        const float y = -0.44f + 0.22f * k, x = 0.62f - 0.30f * fabsf(y);
        mb.Tube({-x, y, -h + 0.05f}, {x, y, -h + 0.05f}, 0.10f, 12, bag, SM_PAINT);
    }
    mb.Lathe(top, {0, 0, -1}, {{-0.19f, 0.15f}, {-0.05f, 0.15f}, {-0.03f, 0.06f}, {0.02f, 0.06f}}, 18, alu, SM_METAL);   // ひもの付く所
}

// スピリット・オポチュニティのローバー（+X が前、+Y が右、原点は車輪の接地面）。base: 接地面の高さ
inline void MerRover(ShipMeshBuilder& mb, float base) {
    const size_t first = mb.Count();
    const Color cell = {30, 32, 46, 255}, grid = {104, 104, 116, 255}, edge = {150, 140, 116, 255}, gold = {176, 128, 60, 255}, alu = {190, 190, 194, 255};
    const Color white = {230, 228, 220, 255}, dark = {48, 48, 52, 255}, tread = {58, 56, 56, 255}, hub = {196, 168, 120, 255};
    auto P = [](float x, float y, float h) { return Vector3{x, y, -h}; };
    // 車輪（直径 0.25 m）とロッカー・ボギー
    const float r = 0.125f;
    for (int e = -1; e <= 1; e += 2) {
        const float s = (float)e, y = 0.53f * s, yi = 0.40f * s;
        for (int k = 0; k < 3; k++) {
            const float x = k == 0 ? 0.68f : k == 1 ? -0.10f : -0.72f, yy = k == 1 ? 0.56f * s : y;
            const Vector3 c = P(x, yy, r), ax = {0, 1, 0};
            OpenLathe(mb, c, ax, {{-0.08f, r - 0.025f}, {-0.05f, r - 0.005f}, {0, r}, {0.05f, r - 0.005f}, {0.08f, r - 0.025f}}, 36, tread, SM_METAL);
            for (int q = 0; q < 30; q++) {
                const float a = 2 * PI * q / 30;
                mb.Strut({c.x + cosf(a) * (r - 0.002f), c.y - 0.055f, c.z + sinf(a) * (r - 0.002f)}, {c.x + cosf(a) * (r - 0.002f), c.y + 0.055f, c.z + sinf(a) * (r - 0.002f)}, 0.0028f, {96, 94, 92, 255}, SM_METAL);
            }
            mb.Lathe(c, {0, s, 0}, {{0.02f, 0.10f}, {0.055f, 0.098f}, {0.066f, 0.075f}, {0.060f, 0.045f}, {0.074f, 0.04f}, {0.078f, 0.02f}}, 28, hub, SM_METAL);
            for (int q = 0; q < 5; q++) {   // 外側のうず巻きの切れ込み
                const float a = 2 * PI * q / 5;
                Vector3 w = {c.x + cosf(a) * 0.045f, c.y + 0.068f * s, c.z + sinf(a) * 0.045f};
                for (int j = 1; j <= 3; j++) {
                    const float b = a + 0.32f * j, rr = 0.045f + 0.016f * j;
                    const Vector3 z = {c.x + cosf(b) * rr, c.y + (0.068f - 0.002f * j) * s, c.z + sinf(b) * rr};
                    mb.Strut(w, z, 0.005f, {150, 84, 48, 255}, SM_PAINT);
                    w = z;
                }
            }
            mb.Lathe(c, {0, -s, 0}, {{0.0f, 0.05f}, {0.10f, 0.045f}, {0.12f, 0.03f}}, 16, dark, SM_METAL);
        }
        const Vector3 piv = P(0.10f, 0.36f * s, 0.40f), bog = P(-0.42f, 0.42f * s, 0.30f);
        mb.Tube(P(0.10f, 0.24f * s, 0.40f), P(0.10f, 0.40f * s, 0.40f), 0.05f, 16, alu, SM_METAL);
        const Vector3 kf = P(0.55f, yi, 0.36f), kr = P(-0.70f, yi, 0.32f), km = P(-0.12f, yi, 0.28f);
        mb.Tube(piv, kf, 0.024f, 12, alu, SM_METAL);
        mb.Tube(piv, bog, 0.024f, 12, alu, SM_METAL);
        mb.Tube(bog, kr, 0.020f, 12, alu, SM_METAL);
        mb.Tube(bog, km, 0.020f, 12, alu, SM_METAL);
        mb.Tube(P(-0.42f, 0.38f * s, 0.30f), P(-0.42f, 0.46f * s, 0.30f), 0.035f, 14, dark, SM_METAL);
        for (const Vector3& k : {kf, kr}) mb.Lathe({k.x, k.y, k.z + 0.05f}, {0, 0, -1}, {{0, 0.035f}, {0.10f, 0.035f}, {0.12f, 0.02f}}, 14, dark, SM_METAL);
        mb.Tube(kf, P(0.68f, 0.43f * s, r), 0.020f, 10, alu, SM_METAL);
        mb.Tube(kr, P(-0.72f, 0.43f * s, r), 0.020f, 10, alu, SM_METAL);
        mb.Tube(km, P(-0.10f, 0.45f * s, r), 0.020f, 10, alu, SM_METAL);
        mb.OBox(P(-0.02f, 0.245f * s, 0.52f), {0.10f, 0, 0}, {0, 0.012f, 0}, {0, 0, 0.05f}, dark, SM_PAINT);
    }
    // 保温の箱（下がすぼまり、金色の断熱の膜で包む）
    mb.Extrude({{0.40f, -0.24f}, {0.40f, 0.24f}, {-0.36f, 0.24f}, {-0.36f, -0.24f}}, -0.34f, -0.62f, gold, SM_METAL);
    mb.Extrude({{0.34f, -0.20f}, {0.34f, 0.20f}, {-0.30f, 0.20f}, {-0.30f, -0.20f}}, -0.27f, -0.34f, gold, SM_METAL);
    for (int k = 0; k < 6; k++) for (int e = -1; e <= 1; e += 2) mb.OBox(P(-0.28f + 0.125f * k, 0.243f * e, 0.48f), {0.004f, 0, 0}, {0, 0.004f, 0}, {0.012f, 0, 0.125f}, {128, 88, 36, 255}, SM_METAL);
    mb.Box(P(-0.40f, 0, 0.52f), {0.03f, 0.16f, 0.07f}, white, SM_PAINT);
    // 太陽電池の甲板と、開いた 5 枚の翼
    const float h = 0.68f, th = 0.018f;
    std::vector<std::vector<Vector2>> pan = {{{0.44f, 0.30f}, {0.44f, -0.30f}, {0.22f, -0.45f}, {-0.50f, -0.45f}, {-0.50f, 0.45f}, {0.22f, 0.45f}}, {{-0.51f, 0.30f}, {-0.86f, 0.14f}, {-0.86f, -0.14f}, {-0.51f, -0.30f}}};
    for (int e = -1; e <= 1; e += 2) {
        const float s = (float)e;
        pan.push_back({{0.20f, 0.46f * s}, {-0.12f, 1.15f * s}, {-0.58f, 1.15f * s}, {-0.50f, 0.46f * s}});
        pan.push_back({{0.46f, 0.29f * s}, {0.62f, 0.36f * s}, {0.44f, 0.80f * s}, {0.08f, 0.76f * s}, {0.225f, 0.455f * s}});
    }
    for (auto& p : pan) {
        PanelPoly(mb, p, h, th, 0.062f, 0.034f, cell, grid);
        for (size_t i = 0; i < p.size(); i++) mb.Strut(P(p[i].x, p[i].y, h - th / 2), P(p[(i + 1) % p.size()].x, p[(i + 1) % p.size()].y, h - th / 2), 0.0105f, edge, SM_PAINT);
    }
    for (int e = -1; e <= 1; e += 2) mb.Strut(P(-0.15f, 0.25f * e, 0.60f), P(-0.30f, 0.95f * e, 0.655f), 0.012f, alu, SM_METAL);
    // カメラの塔（上の端が 1.5 m）
    const float mx = 0.40f, my = 0.05f;
    mb.Lathe(P(mx, my, 0.66f), {0, 0, -1}, {{0, 0.075f}, {0.05f, 0.07f}, {0.06f, 0.055f}, {0.14f, 0.055f}, {0.15f, 0.065f}, {0.19f, 0.065f}, {0.20f, 0.045f}, {0.56f, 0.045f}, {0.58f, 0.055f}, {0.62f, 0.055f}}, 24, white, SM_PAINT);
    mb.Tube(P(mx, my - 0.13f, 1.33f), P(mx, my + 0.13f, 1.33f), 0.058f, 22, white, SM_PAINT);
    for (int e = -1; e <= 1; e += 2) mb.Tube(P(mx, my + 0.13f * e, 1.33f), P(mx, my + 0.155f * e, 1.33f), 0.048f, 20, alu, SM_METAL);
    mb.OBox(P(mx + 0.01f, my, 1.405f), {0.045f, 0, 0}, {0, 0.18f, 0}, {0, 0, 0.012f}, alu, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {
        mb.OBox(P(mx + 0.01f, my + 0.15f * e, 1.448f), {0.045f, 0, 0}, {0, 0.030f, 0}, {0, 0, 0.030f}, dark, SM_PAINT);   // パノラマカメラ（間隔 30 cm）
        mb.Lathe(P(mx + 0.055f, my + 0.15f * e, 1.448f), {1, 0, 0}, {{0, 0.024f}, {0.035f, 0.024f}}, 16, alu, SM_METAL);
        mb.Disc(P(mx + 0.0915f, my + 0.15f * e, 1.448f), {1, 0, 0}, 0.018f, 16, {24, 24, 30, 255}, SM_GLASS);
        mb.OBox(P(mx + 0.01f, my + 0.08f * e, 1.443f), {0.035f, 0, 0}, {0, 0.022f, 0}, {0, 0, 0.024f}, alu, SM_METAL);      // 航法カメラ
        mb.Lathe(P(mx + 0.045f, my + 0.08f * e, 1.443f), {1, 0, 0}, {{0, 0.017f}, {0.03f, 0.017f}}, 14, dark, SM_METAL);
    }
    // 低利得・高利得アンテナと日時計
    mb.Lathe(P(0.05f, -0.24f, h), {0, 0, -1}, {{0, 0.030f}, {0.05f, 0.030f}, {0.06f, 0.015f}, {0.30f, 0.013f}, {0.31f, 0.020f}, {0.45f, 0.018f}}, 14, white, SM_PAINT);
    mb.Lathe(P(-0.34f, 0.26f, h), {0, 0, -1}, {{0, 0.05f}, {0.04f, 0.05f}, {0.05f, 0.035f}, {0.14f, 0.035f}}, 16, alu, SM_METAL);
    { const Vector3 d = Vector3Normalize({-0.45f, 0.30f, -0.80f}), c = P(-0.36f, 0.27f, h + 0.20f); mb.Lathe(c, d, {{-0.05f, 0.035f}, {0, 0.05f}, {0.005f, 0.14f}, {0.035f, 0.14f}}, 30, {176, 146, 98, 255}, SM_METAL); }
    mb.Lathe(P(-0.40f, -0.30f, h), {0, 0, -1}, {{0, 0.012f}, {0.20f, 0.008f}}, 8, white, SM_PAINT);   // UHF アンテナ
    mb.Box(P(-0.14f, 0.18f, h + 0.012f), {0.04f, 0.04f, 0.012f}, white, SM_PAINT);
    mb.Lathe(P(-0.14f, 0.18f, h + 0.024f), {0, 0, -1}, {{0, 0.012f}, {0.03f, 0.004f}}, 10, dark, SM_PAINT);
    // 前の腕（走る時の、甲板の下へたたんだ形）と、先の 4 つの装置
    const Vector3 s0 = P(0.42f, 0, 0.52f), el = P(0.70f, 0.20f, 0.47f), wr = P(0.68f, -0.10f, 0.45f);
    mb.Lathe(P(0.42f, 0, 0.46f), {0, 0, -1}, {{0, 0.035f}, {0.12f, 0.035f}}, 14, alu, SM_METAL);
    mb.Tube(s0, el, 0.020f, 12, {120, 150, 118, 255}, SM_METAL);
    mb.Tube(P(0.70f, 0.20f, 0.44f), P(0.70f, 0.20f, 0.50f), 0.032f, 14, alu, SM_METAL);
    mb.Tube(el, wr, 0.018f, 12, alu, SM_METAL);
    for (int k = 0; k < 4; k++) { const float a = PI / 2 * k + 0.4f; mb.Tube(wr, Vector3Add(wr, {cosf(a) * 0.10f, 0, sinf(a) * 0.10f}), k ? 0.028f : 0.038f, 14, k % 2 ? alu : dark, SM_METAL); }
    for (int e = -1; e <= 1; e += 2) for (int k = 0; k < 2; k++) mb.Lathe(P(e > 0 ? 0.40f : -0.37f, -0.05f + 0.10f * k, 0.40f), Vector3Normalize({(float)e, 0, 0.8f}), {{0, 0.014f}, {0.04f, 0.014f}}, 10, dark, SM_METAL);
    mb.Shift(first, {0, 0, -base});
}

// 花びらを開いた着陸台と、しぼんだエアバッグ。上面の高さ h
inline void MerLanderOpen(ShipMeshBuilder& mb, float h) {
    const Color frame = {74, 74, 78, 255}, alu = {186, 186, 190, 255}, cloth = {222, 210, 186, 255}, grid = {122, 108, 86, 255}, bag = {214, 184, 152, 255}, cable = {204, 112, 48, 255};
    const float ri = 0.46f, L = 0.92f;   // 三角形の台の内接円の半径と、開いた花びらの長さ
    std::vector<Vector2> base;
    for (int i = 0; i < 6; i++) { const float a = 2 * PI * (i / 2) / 3 + (i % 2 ? 0.16f : -0.16f) + PI / 3; base.push_back({cosf(a) * 0.92f, sinf(a) * 0.92f}); }
    mb.Extrude(base, -h, -h + 0.05f, frame, SM_PAINT);
    for (int k = 0; k < 3; k++) {
        const float a = 2 * PI * k / 3;
        const Vector2 d = {cosf(a), sinf(a)}, t = {-sinf(a), cosf(a)};
        auto Q = [&](float x, float y) { return Vector2{d.x * x + t.x * y, d.y * x + t.y * y}; };
        const std::vector<Vector2> pet = {Q(ri + 0.03f, -0.66f), Q(ri + 0.03f, 0.66f), Q(ri + L, 0.14f), Q(ri + L, -0.14f)};
        mb.Extrude(pet, -h + 0.01f, -h + 0.05f, frame, SM_PAINT);
        for (int i = 0; i < 4; i++) mb.Strut({pet[i].x, pet[i].y, -h}, {pet[(i + 1) % 4].x, pet[(i + 1) % 4].y, -h}, 0.018f, alu, SM_METAL);
        for (float x : {0.62f, 0.84f, 1.06f}) { const float w = 0.66f - (x - ri) / L * 0.50f; mb.Strut({Q(x, -w).x, Q(x, -w).y, -h}, {Q(x, w).x, Q(x, w).y, -h}, 0.014f, alu, SM_METAL); }
        mb.Strut({Q(0.5f, 0.3f).x, Q(0.5f, 0.3f).y, -h - 0.012f}, {Q(1.25f, -0.05f).x, Q(1.25f, -0.05f).y, -h - 0.012f}, 0.010f, cable, SM_PAINT);
        // 花びらの間に張った布（格子の縫い目）
        const Vector2 p0 = Q(ri + 0.06f, 0.66f), p1 = Q(ri + L, 0.14f);
        const float b = a + 2 * PI / 3;
        const Vector2 d2 = {cosf(b), sinf(b)}, t2 = {-sinf(b), cosf(b)};
        const Vector2 q0 = {d2.x * (ri + 0.06f) - t2.x * 0.66f, d2.y * (ri + 0.06f) - t2.y * 0.66f}, q1 = {d2.x * (ri + L) - t2.x * 0.14f, d2.y * (ri + L) - t2.y * 0.14f};
        auto C = [&](float u, float v, float lift) { const Vector2 x = {p0.x + (p1.x - p0.x) * u, p0.y + (p1.y - p0.y) * u}, y = {q0.x + (q1.x - q0.x) * u, q0.y + (q1.y - q0.y) * u}; return Vector3{x.x + (y.x - x.x) * v, x.y + (y.y - x.y) * v, -h + 0.02f + 0.10f * sinf(v * PI) * u - lift}; };
        std::vector<std::vector<Vector3>> G;
        for (int i = 0; i <= 5; i++) { std::vector<Vector3> row; for (int j = 0; j <= 6; j++) row.push_back(C(i / 5.0f, j / 6.0f, 0)); G.push_back(row); }
        mb.Grid(G, false, std::vector<std::vector<Color>>(6, std::vector<Color>(7, cloth)), SM_PAINT);
        for (int i = 1; i <= 5; i++) for (int j = 0; j < 6; j++) mb.Strut(C(i / 5.0f, j / 6.0f, 0.004f), C(i / 5.0f, (j + 1) / 6.0f, 0.004f), 0.005f, grid, SM_PAINT);
        for (int j = 1; j < 6; j++) for (int i = 0; i < 5; i++) mb.Strut(C(i / 5.0f, j / 6.0f, 0.004f), C((i + 1) / 5.0f, j / 6.0f, 0.004f), 0.005f, grid, SM_PAINT);
    }
    // 縁のまわりに引き込まれた、しわの寄った袋（断面が不ぞろいな輪）
    std::vector<std::vector<Vector3>> G;
    const int na = 120, nb = 12;
    for (int j = 0; j < nb; j++) {
        std::vector<Vector3> row;
        const float b = 2 * PI * j / nb;
        for (int i = 0; i < na; i++) {
            const float a = 2 * PI * i / na, fold = 0.5f + 0.5f * sinf(41 * a + 2.3f * sinf(5 * a) + 0.8f * sinf(b)), big = sinf(7 * a + 1.3f) * 0.5f + sinf(11 * a) * 0.5f;
            const float w = 0.25f + 0.06f * big + 0.035f * fold, t = 0.125f + 0.035f * big + 0.025f * fold;
            const float R = 1.27f + 0.13f * cosf(3 * a) + 0.03f * sinf(9 * a) + w * cosf(b), h2 = std::max(0.0f, t + (sinf(b) > 0 ? 1.25f : 0.95f) * t * sinf(b));
            row.push_back({cosf(a) * R, sinf(a) * R, -h2});
        }
        G.push_back(row);
    }
    G.push_back(G[0]);
    mb.Grid(G, true, std::vector<std::vector<Color>>(nb + 1, std::vector<Color>(na, bag)), SM_PAINT);
}

// フェニックス・インサイトの着陸機。±X が太陽電池（東西）、+Y が作業場の向き（フェニックスは北、インサイトは南なので後で 180° 回す）
// legs: 0 = たたんだ脚、1 = 開いた脚。open: 太陽電池を開き、塔と腕を伸ばした形。ground: インサイトの地震計などを地面に置いた後
static const float LEG_DECK = 1.04f;   // 甲板の上面の高さ m
inline void LegLander(ShipMeshBuilder& mb, bool ins, int legs, bool open, bool ground) {
    const size_t first = mb.Count();
    const Color top = ins ? Color{92, 92, 98, 255} : Color{214, 208, 196, 255}, rimc = {170, 98, 52, 255}, foil = {186, 122, 52, 255}, amber = {150, 78, 34, 255};
    const Color alu = {194, 194, 198, 255}, dark = {46, 46, 50, 255}, white = {232, 230, 224, 255}, blue = {50, 58, 84, 255}, black = {26, 26, 30, 255};
    const float D = LEG_DECK, R = ins ? 0.78f : 0.75f;
    auto P = [](float x, float y, float h) { return Vector3{x, y, -h}; };
    // 甲板（角を落とした形）
    std::vector<Vector2> dk;
    for (int i = 0; i < 12; i++) { const float a = PI / 6 * i + PI / 12; dk.push_back({cosf(a) * R * 1.02f, sinf(a) * R * 1.02f}); }
    mb.Extrude(dk, -D, -D + 0.035f, top, SM_PAINT);
    for (int i = 0; i < 12; i++) mb.Strut(P(dk[i].x, dk[i].y, D - 0.02f), P(dk[(i + 1) % 12].x, dk[(i + 1) % 12].y, D - 0.02f), 0.018f, rimc, SM_PAINT);
    // 甲板の下の機器の箱、燃料タンク、配管
    std::vector<Vector2> bx;
    for (int i = 0; i < 8; i++) { const float a = PI / 4 * i + PI / 8; bx.push_back({cosf(a) * 0.52f, sinf(a) * 0.44f}); }
    mb.Extrude(bx, -(D - 0.035f), -(D - 0.34f), foil, SM_METAL);
    for (int i = 0; i < 8; i++) mb.Strut(P(bx[i].x, bx[i].y, D - 0.04f), P(bx[i].x * 0.98f, bx[i].y * 0.98f, D - 0.34f), 0.010f, amber, SM_METAL);
    for (int e = -1; e <= 1; e += 2) {
        std::vector<Vector2> p;
        for (int j = 0; j <= 10; j++) { const float a = PI * j / 10 - PI / 2; p.push_back({sinf(a) * 0.235f, std::max(0.001f, cosf(a) * 0.235f)}); }
        OpenLathe(mb, P(0.50f * e, 0, D - 0.27f), {0, 0, -1}, p, 22, amber, SM_METAL);
        mb.Tube(P(0.50f * e, 0, D - 0.285f), P(0.50f * e, 0, D - 0.255f), 0.243f, 22, foil, SM_METAL);
        mb.Box(P(0.12f * e, 0.55f, D - 0.12f), {0.07f, 0.06f, 0.06f}, alu, SM_METAL);
    }
    mb.Lathe(P(0, 0, D - 0.34f), {0, 0, 1}, {{0, 0.20f}, {0.03f, 0.20f}, {0.035f, 0.15f}}, 24, alu, SM_METAL);   // 着陸レーダー
    // 12 基の降下エンジン（脚の間に 4 基ずつ）と、横の 4 か所の小さいエンジン
    for (int k = 0; k < 3; k++)
        for (int j = 0; j < 4; j++) {
            const float a = PI / 2 + PI / 3 + 2 * PI * k / 3 + (j - 1.5f) * 0.19f + PI;
            const Vector3 c = P(cosf(a) * 0.60f, sinf(a) * 0.60f, D - 0.24f);
            mb.Lathe(c, {0, 0, 1}, {{-0.10f, 0.02f}, {0, 0.03f}, {0.02f, 0.018f}}, 12, alu, SM_METAL);
            OpenLathe(mb, c, {0, 0, 1}, {{0.02f, 0.018f}, {0.06f, 0.036f}, {0.13f, 0.052f}}, 16, alu, SM_METAL);
            OpenLathe(mb, c, {0, 0, 1}, {{0.13f, 0.049f}, {0.06f, 0.033f}, {0.02f, 0.012f}}, 16, black, SM_NOZZLE);
        }
    for (int k = 0; k < 4; k++) {
        const float a = PI / 4 + PI / 2 * k;
        mb.OBox(P(cosf(a) * 0.70f, sinf(a) * 0.70f, D - 0.12f), {cosf(a) * 0.05f, sinf(a) * 0.05f, 0}, {-sinf(a) * 0.09f, cosf(a) * 0.09f, 0}, {0, 0, 0.05f}, alu, SM_METAL);
        for (int e = -1; e <= 1; e += 2) mb.Lathe(P(cosf(a) * 0.75f - sinf(a) * 0.05f * e, sinf(a) * 0.75f + cosf(a) * 0.05f * e, D - 0.12f), {cosf(a), sinf(a), 0.35f}, {{0, 0.012f}, {0.07f, 0.03f}}, 12, alu, SM_METAL);
    }
    // 3 本の脚（作業場の側に 2 本、反対側に 1 本）
    for (int k = 0; k < 3; k++) {
        const float a = -PI / 2 + 2 * PI * k / 3;
        auto L = [&](float r, float t, float h) { return P(cosf(a) * r - sinf(a) * t, sinf(a) * r + cosf(a) * t, h); };
        const bool dep = legs == 1;
        const Vector3 foot = dep ? L(1.22f, 0, 0.035f) : L(0.66f, 0, 0.30f), hip = L(0.68f, 0, D - 0.06f), mid = VLerp(hip, foot, 0.62f);
        mb.Tube(hip, mid, 0.042f, 16, alu, SM_METAL);
        for (int j = 0; j < 6; j++) { const Vector3 q = VLerp(hip, mid, 0.12f + 0.15f * j); mb.Tube(q, VLerp(hip, mid, 0.17f + 0.15f * j), 0.047f, 16, dark, SM_PAINT); }
        mb.Tube(mid, foot, 0.030f, 14, alu, SM_METAL);
        for (int e = -1; e <= 1; e += 2) mb.Tube(L(0.46f, 0.30f * e, D - 0.32f), VLerp(hip, foot, 0.90f), 0.020f, 10, blue, SM_METAL);
        mb.Lathe({foot.x, foot.y, foot.z + 0.035f}, {0, 0, -1}, {{0, 0.10f}, {0.012f, 0.145f}, {0.03f, 0.15f}, {0.036f, 0.13f}, {0.05f, 0.05f}, {0.08f, 0.04f}}, 28, dark, SM_METAL);
    }
    // 太陽電池
    const float ar = ins ? 1.075f : 0.90f, ax = (ins ? 3.0f : 2.76f) - ar * 0.985f, ah = D - 0.03f;
    for (int e = -1; e <= 1; e += 2) {
        const float s = (float)e;
        if (!open) {   // 扇のようにたたんだ形
            for (int k = 0; k < 6; k++) mb.Box(P(s * (0.765f + 0.011f * k), 0, D - 0.13f), {0.004f, 0.50f - 0.02f * k, 0.12f}, k % 2 ? Color{196, 160, 84, 255} : Color{34, 32, 40, 255}, SM_PAINT);
            mb.Box(P(s * 0.835f, 0, D - 0.13f), {0.007f, 0.46f, 0.10f}, white, SM_PAINT);
            continue;
        }
        const Color cell = ins ? Color{34, 30, 38, 255} : Color{30, 28, 32, 255}, spar = ins ? Color{196, 120, 60, 255} : Color{206, 190, 132, 255}, bk = {190, 156, 84, 255};
        const Vector3 c = P(s * ax, 0, ah);
        auto V = [&](float i, float r, float dh) { const float a = 2 * PI * i / 10 + PI / 10; return P(c.x + cosf(a) * r, sinf(a) * r, ah + dh); };
        std::vector<Vector2> pg;
        for (int i = 0; i < 10; i++) { pg.push_back({V((float)i, ar, 0).x, V((float)i, ar, 0).y}); }
        mb.Extrude(pg, -ah, -(ah - 0.006f), cell, SM_PAINT);
        mb.Extrude(pg, -(ah - 0.007f), -(ah - 0.010f), bk, SM_PAINT);
        for (int i = 0; i < 10; i++) {
            mb.Strut(V((float)i, 0.05f, 0.004f), V((float)i, ar, 0.004f), 0.012f, spar, SM_PAINT);
            mb.Strut(V((float)i, ar, 0), V(i + 1.0f, ar, 0), 0.012f, spar, SM_PAINT);
            const int rows = ins ? 13 : 11;
            for (int k = 2; k < rows; k++) { const float q = (float)k / rows; mb.Quad(VLerp(V((float)i, ar * q, 0.002f), V(i + 1.0f, ar * q, 0.002f), 0.5f), Vector3Scale(Vector3Subtract(V(i + 1.0f, ar * q, 0.002f), V((float)i, ar * q, 0.002f)), 0.49f), Vector3Scale(Vector3Normalize(Vector3Subtract(c, VLerp(V((float)i, ar, 0), V(i + 1.0f, ar, 0), 0.5f))), 0.0018f), {112, 108, 116, 255}, SM_PAINT); }
            for (float w : {0.33f, 0.67f}) { const Vector3 q = VLerp(V((float)i, ar, 0.002f), V(i + 1.0f, ar, 0.002f), w); mb.Strut(VLerp(P(c.x, 0, ah + 0.002f), q, 0.3f), q, 0.0015f, {112, 108, 116, 255}, SM_PAINT); }
            for (int k = 0; k < 2; k++) {   // 電池の無い四角い所
                const float q = k ? 0.78f : 0.52f; const Vector3 m = VLerp(V((float)i, ar * q, 0.003f), V(i + 1.0f, ar * q, 0.003f), k ? 0.32f : 0.62f);
                const Vector3 rd = Vector3Normalize(Vector3Subtract(m, P(c.x, 0, ah + 0.003f)));
                mb.Quad(m, Vector3Scale(rd, 0.026f), Vector3Scale(Vector3CrossProduct({0, 0, -1}, rd), 0.034f), {204, 170, 118, 255}, SM_PAINT);
            }
        }
        mb.Lathe(P(c.x, 0, ah), {0, 0, -1}, {{-0.03f, 0.05f}, {0.02f, 0.05f}, {0.03f, 0.03f}}, 20, spar, SM_METAL);
        for (int q = -1; q <= 1; q += 2) mb.Tube(P(s * 0.66f, 0.16f * q, D - 0.06f), P(s * ax, 0.02f * q, ah - 0.03f), 0.014f, 10, alu, SM_METAL);   // 支える腕
    }
    if (ins) {
        // 地震計（SEIS）・風よけの覆い（WTS）・熱の探査機（HP3）。甲板の上、または腕で地面に置いた後
        const float gx1 = 0.0f, gy1 = 1.95f, gx2 = 1.05f, gy2 = 1.65f;   // 置いた後の写真から（間はおよそ 1 m）
        const Vector3 sc = ground ? P(gx1, gy1, 0.0f) : P(0.02f, 0.10f, D), hc = ground ? P(gx2, gy2, 0.0f) : P(0.46f, 0.20f, D), wc = ground ? P(gx1, gy1, 0.13f) : P(0.02f, -0.40f, D);
        if (!ground) {
            mb.Prism(sc, {sc.x, sc.y, sc.z - 0.16f}, 0.20f, 6, 0, {176, 74, 32, 255}, SM_METAL);
            mb.Lathe({sc.x, sc.y, sc.z - 0.16f}, {0, 0, -1}, {{0, 0.19f}, {0.06f, 0.12f}, {0.07f, 0.03f}, {0.12f, 0.02f}, {0.14f, 0.03f}}, 6, {196, 88, 40, 255}, SM_METAL);
        }
        mb.Lathe(wc, {0, 0, -1}, {{0.0f, 0.36f}, {0.06f, 0.355f}, {0.14f, 0.32f}, {0.21f, 0.25f}, {0.26f, 0.15f}, {0.28f, 0.03f}, {0.33f, 0.018f}, {0.35f, 0.03f}}, 36, {214, 212, 206, 255}, SM_PAINT);
        if (ground) {   // 覆いの裾（ひだのある膜と鎖の重り）と 3 本の足、甲板に残った台
            OpenLathe(mb, sc, {0, 0, -1}, {{0.0f, 0.37f}, {0.03f, 0.35f}, {0.06f, 0.365f}, {0.09f, 0.345f}, {0.13f, 0.355f}}, 36, {166, 122, 74, 255}, SM_PAINT);
            for (int k = 0; k < 3; k++) { const float a = 2 * PI * k / 3 + PI / 2; mb.Strut({wc.x + cosf(a) * 0.34f, wc.y + sinf(a) * 0.34f, wc.z}, {wc.x + cosf(a) * 0.44f, wc.y + sinf(a) * 0.44f, 0}, 0.012f, alu, SM_METAL); }
            mb.Lathe(P(0.02f, -0.40f, D), {0, 0, -1}, {{0, 0.30f}, {0.02f, 0.29f}}, 30, dark, SM_PAINT);
        }
        mb.Lathe(hc, {0, 0, -1}, {{0, 0.11f}, {0.30f, 0.11f}, {0.31f, 0.09f}, {0.36f, 0.02f}, {0.40f, 0.03f}}, 22, {150, 152, 156, 255}, SM_METAL);
        for (int e = -1; e <= 1; e += 2) mb.Box({hc.x + 0.10f * e, hc.y, hc.z - 0.02f}, {0.03f, 0.18f, 0.02f}, dark, SM_PAINT);
        if (ground) {   // 甲板からのびる平たいケーブル
            const Vector3 a = P(0.18f, 0.74f, D - 0.05f), b = P(0.22f, 0.98f, 0.02f), c = P(gx1, gy1 - 0.36f, 0.02f), a2 = P(0.46f, 0.62f, D - 0.05f), b2 = P(0.62f, 0.92f, 0.02f);
            mb.Strut(a, b, 0.018f, {196, 150, 90, 255}, SM_PAINT); mb.Strut(b, c, 0.018f, {196, 150, 90, 255}, SM_PAINT);
            mb.Strut(a2, b2, 0.012f, {196, 150, 90, 255}, SM_PAINT); mb.Strut(b2, hc, 0.012f, {196, 150, 90, 255}, SM_PAINT);
        }
        for (int e = -1; e <= 1; e += 2) {   // 風と気温の計測器の腕、電波の角（RISE）
            mb.Tube(P(0.56f * e, -0.20f, D), P(0.56f * e, -0.20f, D + 0.10f), 0.02f, 10, alu, SM_METAL);
            mb.Tube(P(0.56f * e, -0.20f, D + 0.10f), P(0.66f * e, 0.06f, D + 0.12f), 0.014f, 8, white, SM_PAINT);
            mb.Lathe(P(0.42f * e, -0.56f, D), Vector3Normalize({0.75f * e, -0.1f, -0.60f}), {{0, 0.03f}, {0.06f, 0.035f}, {0.18f, 0.075f}, {0.185f, 0.05f}}, 18, white, SM_PAINT);
        }
        mb.Lathe(P(-0.12f, -0.56f, D), {0, 0, -1}, {{0, 0.05f}, {0.02f, 0.05f}, {0.03f, 0.015f}, {0.20f, 0.012f}, {0.21f, 0.045f}, {0.23f, 0.045f}}, 16, alu, SM_METAL);   // 気圧の取り入れ口
        mb.Lathe(P(-0.52f, -0.36f, D), {0, 0, -1}, {{0, 0.03f}, {0.24f, 0.03f}, {0.26f, 0.015f}}, 14, white, SM_PAINT);                                                // UHF アンテナ
        mb.Box(P(-0.46f, 0.06f, D + 0.05f), {0.10f, 0.12f, 0.05f}, alu, SM_METAL);
        // 腕（肩は作業場の側の右の角）
        const Vector3 sh = P(-0.50f, 0.46f, D + 0.08f);
        mb.Lathe(P(-0.50f, 0.46f, D), {0, 0, -1}, {{0, 0.06f}, {0.05f, 0.06f}, {0.06f, 0.05f}, {0.13f, 0.05f}}, 16, dark, SM_METAL);
        const Vector3 el = open ? P(-0.42f, 0.95f, D + 0.80f) : P(0.36f, 0.62f, D + 0.10f), wr = open ? P(-0.36f, 1.60f, D + 0.18f) : P(-0.34f, 0.66f, D + 0.10f);
        mb.Tube(sh, el, 0.026f, 14, dark, SM_PAINT);
        mb.Tube({el.x - 0.05f, el.y, el.z}, {el.x + 0.05f, el.y, el.z}, 0.04f, 14, alu, SM_METAL);
        mb.Tube(el, wr, 0.024f, 14, dark, SM_PAINT);
        const Vector3 m = VLerp(el, wr, 0.72f);
        mb.Box({m.x, m.y, m.z - 0.05f}, {0.035f, 0.045f, 0.035f}, alu, SM_METAL);                          // 腕のカメラ
        mb.Extrude({{wr.x - 0.06f, wr.y - 0.02f}, {wr.x + 0.06f, wr.y - 0.02f}, {wr.x + 0.05f, wr.y + 0.10f}, {wr.x - 0.05f, wr.y + 0.10f}}, wr.z, wr.z + 0.07f, alu, SM_METAL);   // すくい
        if (open) for (int k = 0; k < 5; k++) { const float a = 2 * PI * k / 5; mb.Strut({wr.x, wr.y - 0.04f, wr.z + 0.10f}, {wr.x + cosf(a) * 0.035f, wr.y - 0.04f + sinf(a) * 0.035f, wr.z + 0.20f}, 0.005f, alu, SM_METAL); }   // つかむ 5 本の指
    } else {
        // 顕微鏡と化学の装置（MECA）、8 つの炉のある分析装置（TEGA）、カナダの気象計
        mb.Box(P(0.05f, 0.12f, D + 0.10f), {0.20f, 0.13f, 0.10f}, {120, 118, 116, 255}, SM_PAINT);
        mb.Box(P(0.05f, 0.12f, D + 0.205f), {0.19f, 0.12f, 0.006f}, {168, 166, 160, 255}, SM_PAINT);
        for (int k = 0; k < 4; k++) mb.Box(P(-0.08f + 0.085f * k, 0.12f, D + 0.215f), {0.03f, 0.07f, 0.008f}, dark, SM_PAINT);
        mb.Box(P(0.42f, 0.22f, D + 0.07f), {0.13f, 0.12f, 0.07f}, white, SM_PAINT);
        for (int k = 0; k < 4; k++) for (int e = -1; e <= 1; e += 2) mb.OBox(P(0.42f + 0.068f * e, 0.14f + 0.055f * k, D + 0.165f), {0.055f, 0, -0.035f * e}, {0, 0.022f, 0}, {0.004f * e, 0, 0.006f}, dark, SM_PAINT);
        mb.Box(P(0.02f, -0.24f, D + 0.12f), {0.16f, 0.15f, 0.12f}, white, SM_PAINT);
        mb.Box(P(0.36f, -0.26f, D + 0.05f), {0.10f, 0.14f, 0.05f}, {176, 172, 166, 255}, SM_PAINT);
        mb.Lathe(P(0.02f, -0.24f, D + 0.24f), {0, 0, -1}, {{0, 0.05f}, {0.03f, 0.05f}, {0.05f, 0.03f}}, 16, {206, 170, 78, 255}, SM_METAL);   // ライダーの窓
        // ステレオカメラの塔（SSI）
        const Vector3 sb = P(-0.40f, 0.20f, D);
        if (open) {
            for (int k = 0; k < 3; k++) { const float a = 2 * PI * k / 3; mb.Tube({sb.x + cosf(a) * 0.07f, sb.y + sinf(a) * 0.07f, sb.z}, {sb.x + cosf(a) * 0.05f, sb.y + sinf(a) * 0.05f, sb.z - 0.78f}, 0.007f, 8, alu, SM_METAL); }
            for (int j = 0; j < 7; j++) for (int k = 0; k < 3; k++) {
                const float a = 2 * PI * k / 3, b = 2 * PI * (k + 1) / 3, h0 = 0.05f + 0.115f * j, r0 = 0.07f - 0.02f * h0 / 0.78f;
                mb.Strut({sb.x + cosf(a) * r0, sb.y + sinf(a) * r0, sb.z - h0}, {sb.x + cosf(b) * r0, sb.y + sinf(b) * r0, sb.z - h0}, 0.004f, alu, SM_METAL);
            }
            mb.Tube({sb.x, sb.y, sb.z - 0.78f}, {sb.x, sb.y, sb.z - 0.86f}, 0.045f, 16, white, SM_PAINT);
            mb.Box({sb.x, sb.y, sb.z - 0.91f}, {0.13f, 0.05f, 0.05f}, white, SM_PAINT);
            for (int e = -1; e <= 1; e += 2) { mb.Box({sb.x + 0.075f * e, sb.y + 0.051f, sb.z - 0.91f}, {0.030f, 0.004f, 0.032f}, dark, SM_GLASS); }
        } else mb.Lathe(sb, {0, 0, -1}, {{0, 0.08f}, {0.14f, 0.08f}, {0.16f, 0.06f}, {0.24f, 0.06f}}, 18, white, SM_PAINT);
        // 気象の塔（甲板の上 1.14 m。3 か所の温度計と、つり下げた風の標識）
        const Vector3 wb = P(0.34f, -0.50f, D);
        if (open) {
            mb.Lathe(wb, {0, 0, -1}, {{0, 0.03f}, {0.04f, 0.03f}, {0.05f, 0.010f}, {1.02f, 0.007f}}, 12, alu, SM_METAL);
            for (float q : {0.25f, 0.50f, 0.98f}) mb.Tube({wb.x, wb.y, wb.z - q}, {wb.x + 0.09f, wb.y - 0.03f, wb.z - q}, 0.005f, 8, dark, SM_PAINT);
            mb.Strut({wb.x, wb.y, wb.z - 1.02f}, {wb.x, wb.y, wb.z - 1.14f}, 0.004f, alu, SM_METAL);
            mb.Strut({wb.x, wb.y, wb.z - 1.14f}, {wb.x + 0.05f, wb.y, wb.z - 1.14f}, 0.004f, alu, SM_METAL);
            mb.Tube({wb.x + 0.05f, wb.y, wb.z - 1.13f}, {wb.x + 0.05f, wb.y, wb.z - 1.05f}, 0.006f, 8, {236, 190, 90, 255}, SM_PAINT);
        }
        for (int k = 0; k < 5; k++) mb.Tube(P(-0.30f, -0.48f, D + 0.05f * k), P(-0.30f, -0.48f, D + 0.05f * k + 0.03f), 0.04f, 14, white, SM_PAINT);   // UHF アンテナ
        // 長さ 2.35 m の腕と、先のすくい
        const Vector3 sh = P(-0.52f, 0.42f, D + 0.10f);
        mb.Lathe(P(-0.52f, 0.42f, D), {0, 0, -1}, {{0, 0.065f}, {0.05f, 0.065f}, {0.06f, 0.05f}, {0.15f, 0.05f}}, 16, alu, SM_METAL);
        const Vector3 el = open ? P(-0.34f, 1.40f, D + 0.68f) : P(0.44f, 0.58f, D + 0.10f), wr = open ? P(-0.22f, 2.02f, 0.24f) : P(-0.40f, 0.60f, D + 0.16f);
        mb.Tube(sh, el, 0.030f, 14, {206, 184, 150, 255}, SM_METAL);
        mb.Tube({el.x - 0.05f, el.y, el.z}, {el.x + 0.05f, el.y, el.z}, 0.045f, 14, dark, SM_METAL);
        mb.Tube(el, wr, 0.026f, 14, {206, 184, 150, 255}, SM_METAL);
        const Vector3 m = VLerp(el, wr, 0.70f);
        mb.Box({m.x, m.y - 0.05f, m.z}, {0.04f, 0.035f, 0.05f}, {190, 110, 60, 255}, SM_METAL);
        mb.Extrude({{wr.x - 0.055f, wr.y - 0.05f}, {wr.x + 0.055f, wr.y - 0.05f}, {wr.x + 0.045f, wr.y + 0.07f}, {wr.x - 0.045f, wr.y + 0.07f}}, wr.z - 0.02f, wr.z + 0.13f, alu, SM_METAL);
        for (int k = 0; k < 5; k++) mb.Strut({wr.x - 0.04f + 0.02f * k, wr.y + 0.05f, wr.z + 0.13f}, {wr.x - 0.04f + 0.02f * k, wr.y + 0.06f, wr.z + 0.16f}, 0.005f, dark, SM_METAL);
    }
    if (ins) mb.TurnZ(first);
}

inline Mesh GenProbeMesh(int model) {
    ShipMeshBuilder mb;
    const Color white = {226, 224, 216, 255}, gold = {176, 140, 62, 255}, metal = {120, 122, 128, 255};
    const Color dark = {44, 44, 48, 255}, black = {28, 28, 30, 255}, panel = {40, 52, 92, 255};
    // 原子力電池 (RTG): フィンの付いた黒い円柱
    auto rtg = [&](Vector3 a, Vector3 b, float r) {
        mb.Tube(a, b, r * 0.55f, 10, dark, SM_METAL);
        Vector3 d = Vector3Subtract(b, a);
        Vector3 t = fabsf(d.y) < 0.9f * Vector3Length(d) ? Vector3{0, 1, 0} : Vector3{1, 0, 0};
        Vector3 u = Vector3Normalize(Vector3CrossProduct(d, t)), v = Vector3Normalize(Vector3CrossProduct(d, u));
        for (int i = 0; i < 4; i++) {   // 放熱フィン
            float ang = PI * i / 4;
            Vector3 o = Vector3Add(Vector3Scale(u, cosf(ang)), Vector3Scale(v, sinf(ang)));
            for (int sgn = -1; sgn <= 1; sgn += 2) {
                Vector3 off = Vector3Scale(o, sgn * r * 0.8f);
                mb.Tube(Vector3Add(a, off), Vector3Add(b, off), r * 0.12f, 4, dark, SM_METAL);
            }
        }
    };
    switch (model) {
    case PM_PIONEER:
        PioneerParts(mb);
        break;
    case PM_GALILEO:
    case PM_GALILEO_PROBE:
    case PM_GALILEO_HGA_STOWED:
    case PM_GALILEO_HGA_STUCK:
        GalileoParts(mb, model);
        break;
    case PM_CASSINI:
    case PM_CASSINI_HUYGENS:
        CassiniParts(mb, model == PM_CASSINI_HUYGENS);
        break;
    case PM_NEW_HORIZONS:
        NewHorizonsParts(mb);
        break;
    case PM_PARKER:
    case PM_PARKER_WING:
        ParkerParts(mb, model);
        break;
    case PM_JUNO:
        JunoParts(mb);
        break;
    case PM_ROSETTA:
    case PM_ROSETTA_WING:
    case PM_PHILAE:
        RosettaParts(mb, model);
        break;
    case PM_HAYABUSA2:
    case PM_HAYABUSA2_CAPSULE:
    case PM_HAYABUSA2_STOWED:
        Hayabusa2Parts(mb, model);
        break;
    case PM_OSIRIS_REX:
    case PM_OSIRIS_REX_WING:
    case PM_OSIRIS_REX_CAPSULE:
        OsirisRexParts(mb, model);
        break;
    case PM_JUPITER_PROBE:
        GalileoProbeShell(mb, {0, 0, 0.09f}, {0, 0, -1});
        break;
    case PM_LICIACUBE:
        LiciaCubeParts(mb);
        break;
    case PM_DART:
    case PM_DART_LICIA:
    case PM_DART_WING:
        DartParts(mb, model);
        break;
    case PM_MESSENGER:
    case PM_MESSENGER_WING:
        MessengerParts(mb, model);
        break;
    case PM_DAWN:
    case PM_DAWN_WING:
        DawnParts(mb, model);
        break;
    case PM_NEAR:
        NearParts(mb);
        break;
    case PM_STARDUST:
    case PM_STARDUST_CAPSULE:
    case PM_STARDUST_OPEN:
        StardustParts(mb, model);
        break;
    case PM_DEEP_IMPACT:
    case PM_DEEP_IMPACT_HGA:
        DeepImpactParts(mb, model);
        break;
    case PM_ULYSSES:
        UlyssesParts(mb);
        break;
    case PM_HAYABUSA:
    case PM_HAYABUSA_CAPSULE:
        HayabusaParts(mb, model);
        break;
    case PM_MOM:
    case PM_MOM_STOWED:
    case PM_MOM_WING:
        MomParts(mb, model);
        break;
    case PM_TIANWEN1:
    case PM_TIANWEN1_WING:
        Tianwen1Parts(mb, model);
        break;
    case PM_VIKRAM:
    case PM_CH3_PM:
    case PM_CH3_STACK:
        Chandrayaan3Parts(mb, model);
        break;
    case PM_SLIM:
    case PM_SLIM_LOST:
        SlimParts(mb, model);
        break;
    case PM_AKATSUKI:
    case PM_AKATSUKI_WING:
    case PM_AKATSUKI_STOWED:
        AkatsukiParts(mb, model);
        break;
    case PM_VENUS_EXPRESS:
    case PM_VENUS_EXPRESS_WING:
        VenusExpressParts(mb, model);
        break;
    case PM_H3:
    case PM_H3_2SRB:
    case PM_H3_CORE:
    case PM_H3_CORE_OPEN:
    case PM_H3_STAGE2:
        H3Stage2(mb);
        if (model == PM_H3_STAGE2) break;
        H3Stage1(mb);
        if (model != PM_H3_CORE_OPEN) H3Fairing(mb, false);
        // SRB-3: 1 組目は 45° と 225°、2 組目は 135° と 315°（どちらが先に離れたかは描き分けの目安）
        if (model == PM_H3)
            for (int k : {0, 2}) H3Srb(mb, PI / 4 + PI / 2 * k);
        if (model == PM_H3 || model == PM_H3_2SRB)
            for (int k : {1, 3}) H3Srb(mb, PI / 4 + PI / 2 * k);
        break;
    case PM_H3_SRB:
        H3Srb(mb, PI / 4);
        break;
    case PM_H3_FAIRING:
        H3Fairing(mb, true);
        break;
    case PM_H3_STAGE1:
        H3Stage1(mb);
        break;
    case PM_H2A:
    case PM_H2A_CORE:
    case PM_H2A_CORE_OPEN:
    case PM_H2A_STAGE2:
        H2Stage2(mb);
        if (model == PM_H2A_STAGE2) break;
        H2Stage1(mb);
        if (model != PM_H2A_CORE_OPEN) H2Fairing(mb, false);
        if (model == PM_H2A)
            for (int e = -1; e <= 1; e += 2) H2Srb(mb, PI / 2 * e);
        break;
    case PM_H2D:
    case PM_H2D_CORE:
    case PM_H2D_CORE_OPEN:
    case PM_H2D_S2X:
    case PM_H2D_S2L:
    case PM_H2D_S2:
        H2Stage2(mb);
        H2DSlimMount(mb);
        if (model == PM_H2D_S2) break;
        H2DLower(mb, false);
        H2DCone(mb);
        if (model == PM_H2D_CORE_OPEN || model == PM_H2D_S2X) XrismParts(mb, H2Z(H2D_XR));
        if (model == PM_H2D_S2X || model == PM_H2D_S2L) break;
        H2Stage1(mb);
        if (model != PM_H2D_CORE_OPEN) H2DUpper(mb, false);
        if (model == PM_H2D)
            for (int e = -1; e <= 1; e += 2) H2Srb(mb, PI / 2 * e);
        break;
    case PM_H2D_FAIRING: H2DUpper(mb, true); break;
    case PM_H2D_LOWER: H2DLower(mb, true); break;
    case PM_H2D_CONE: H2DCone(mb); break;
    case PM_XRISM: XrismParts(mb, H2Z(H2D_XR)); break;
    case PM_H2A_SRB: H2Srb(mb, PI / 2); break;
    case PM_H2A_FAIRING: H2Fairing(mb, true); break;
    case PM_H2A_STAGE1: H2Stage1(mb); break;
    case PM_LVM3:
    case PM_LVM3_CORE:
    case PM_LVM3_CORE_OPEN:
    case PM_LVM3_C25:
        LvmC25(mb);
        if (model == PM_LVM3_C25) break;
        LvmL110(mb);
        if (model != PM_LVM3_CORE_OPEN) LvmFairing(mb, false);
        if (model == PM_LVM3) {
            LvmS200(mb, IND_SW, "ISRO");
            LvmS200(mb, IND_NE, "INDIA");
        }
        break;
    case PM_LVM3_S200: LvmS200(mb, IND_SW, "ISRO"); break;
    case PM_LVM3_S200B: LvmS200(mb, IND_NE, "INDIA"); break;
    case PM_LVM3_FAIRING: LvmFairing(mb, true); break;
    case PM_LVM3_L110: LvmL110(mb); break;
    case PM_VOSTOK_K: case PM_VOSTOK_K_CORE: case PM_VOSTOK_K_OPEN: case PM_VOSTOK_K_S3: case PM_VOSTOK: case PM_VOSTOK_BOOSTER: case PM_VOSTOK_FAIRING: case PM_VOSTOK_CORE:
    case PM_VOSTOK_STAGE3: case PM_VOSTOK_MODULE: case PM_VOSTOK_BALL: case PM_VOSTOK_BURNT: case PM_VOSTOK_BURNT_OPEN: case PM_VOSTOK_DROGUE: case PM_VOSTOK_CHUTE:
    case PM_GAGARIN_FALL: case PM_GAGARIN_CHUTE: case PM_GAGARIN:
        VostokParts(mb, model);
        break;
    case PM_SPUT_K: case PM_SPUT_K_CORE: case PM_SPUTNIK: case PM_SPUT_CORE: case PM_SPUT_NOSE: case PM_SPUT_BOOSTER:
        SputnikParts(mb, model - PM_SPUT_K);
        break;
    case PM_H2C_FRESH: case PM_H2C_BURNT: case PM_H2C_FRONT: case PM_H2C_BACK: case PM_H2C_BOX: case PM_H2C_CHUTE:
        BuildH2c(mb, model - PM_H2C_FRESH);
        break;
    case PM_PHILAE_BODY: case PM_PHILAE_LEG:
        BuildPhilae(mb, model - PM_PHILAE_BODY);
        break;
    case PM_LUNO: case PM_LUNO_WHEEL: case PM_LUNO_LID: case PM_LUNO_STAGE: case PM_LUNO_RAMP:
        BuildLunokhod(mb, model - PM_LUNO);
        break;
    case PM_HELI: case PM_HELI_UPPER: case PM_HELI_LOWER: case PM_HELI_DISC_U: case PM_HELI_DISC_L:
        BuildIngenuity(mb, model - PM_HELI);
        break;
    case PM_STS_STACK: case PM_STS_ASCENT: case PM_STS_ORB: case PM_STS_OPEN: case PM_STS_GEAR: case PM_STS_TANK: case PM_STS_SRB_R: case PM_STS_SRB_L:
        ShuttleParts(mb, model);
        break;
    case PM_VENERA: case PM_VENERA_BUS: case PM_VEN_SPHERE: case PM_VEN_BURNT: case PM_VEN_BRAKE: case PM_VEN_LANDER: case PM_VEN_LANDED:
    case PM_VEN_UPPER: case PM_VEN_LOWER: case PM_VEN_CHUTES: case PM_VEN_GROUND: case PM_VEN_ROCKS1: case PM_VEN_ROCKS2: case PM_VEN_ROCKS3: case PM_VEN_ROCKS4:
        VeneraParts(mb, model);
        break;
    case PM_TITAN: case PM_TITAN_CORE: case PM_TITAN_S2: case PM_TITAN_S2_OPEN: case PM_TITAN_CENTAUR: case PM_TITAN_PM:
    case PM_TITAN_SRM: case PM_TITAN_FAIRING: case PM_TITAN_STAGE1: case PM_TITAN_STAGE2: case PM_TITAN_CENTAUR_EMPTY:
        TitanParts(mb, model);
        break;
    case PM_VOYAGER_STOWED: VoyagerParts(mb, true); break;
    case PM_PSLV:
    case PM_PSLV_AIRLIT:
    case PM_PSLV_CORE:
    case PM_PSLV_S2:
    case PM_PSLV_S2_OPEN:
    case PM_PSLV_S3:
    case PM_PSLV_PS4:
        PslvPs4(mb);
        if (model == PM_PSLV_PS4) break;
        PslvPs3(mb);
        if (model == PM_PSLV_S3) break;
        PslvPs2(mb);
        if (model == PM_PSLV_S2_OPEN) break;
        PslvFairing(mb, false);
        if (model == PM_PSLV_S2) break;
        PslvPs1(mb);
        for (int k = model == PM_PSLV ? 0 : model == PM_PSLV_AIRLIT ? 4 : 6; k < 6; k++) PslvStrap(mb, PslvStrapAngle(k));
        break;
    case PM_PSLV_STRAP: PslvStrap(mb, 0); break;
    case PM_PSLV_PS1: PslvPs1(mb); break;
    case PM_PSLV_FAIRING: PslvFairing(mb, true); break;
    case PM_PSLV_PS2: PslvPs2(mb); break;
    case PM_PSLV_PS3: PslvPs3(mb); break;
    case PM_MMX:
    case PM_MMX_STOWED:
    case PM_MMX_WING:
        MmxParts(mb, model);
        break;
    case PM_DI_IMPACTOR:
        DiImpactorParts(mb);
        break;
    case PM_JWST:
        JwstParts(mb);
        break;
    case PM_ISS:
    case PM_ISS_OUTER:
    case PM_ISS_WING:
    case PM_ISS_IROSA:
    case PM_ISS_RSWING:
        IssParts(mb, model);
        break;
    case PM_BEPICOLOMBO:
    case PM_BEPICOLOMBO_MCS:
    case PM_BEPICOLOMBO_MPO:
    case PM_BEPI_MTM_WING:
    case PM_BEPI_MPO_WING:
    case PM_BEPI_HGA:
        BepiColomboParts(mb, model);
        break;
    case PM_JUICE:
    case PM_JUICE_WING:
    case PM_JUICE_MGA:
        JuiceParts(mb, model);
        break;
    case PM_EUROPA_CLIPPER:
    case PM_EUROPA_CLIPPER_WING:
        EuropaClipperParts(mb, model);
        break;
    case PM_LUCY:
        LucyParts(mb);
        break;
    case PM_PSYCHE:
    case PM_PSYCHE_WING:
        PsycheParts(mb, model);
        break;
    case PM_HERA:
    case PM_HERA_WING:
        HeraParts(mb, model);
        break;
    case PM_APOLLO_CSM:
    case PM_CSM_BAY:
        ApolloCSM(mb, 0, true, true, model == PM_CSM_BAY);
        break;
    case PM_APOLLO_SM:   // 司令・機械船と同じ座標
    case PM_SM_BAY:
        ApolloCSM(mb, 0, true, false, model == PM_SM_BAY);
        break;
    case PM_SUBSAT_STOWED:
    case PM_SUBSAT: {
        // 子衛星: 長さ 31 in（0.79 m）、差し渡し 14 in（0.36 m）の六角柱で、側面は太陽電池。底のまわりに 120° おきに 3 本の
        // ブームが付き、放つと 5 ft（1.52 m）に開く。1 本の先に磁力計（NASA の写真 S71-39481 の説明、15 号の Mission Report）。
        // 原点が底、-Z が上。上の S バンドのアンテナと磁力計の大きさ、たたんだブームの形（側面に沿わせる）は推定
        const Color cells = {34, 42, 86, 255}, frame = {176, 178, 184, 255}, metal = {150, 150, 156, 255}, white = {232, 232, 228, 255}, dark = {40, 40, 44, 255};
        const float r = 0.178f, h = r * cosf(PI / 6);
        mb.Prism({0, 0, 0}, {0, 0, -0.79f}, r, 6, 0, frame, SM_METAL);
        mb.Disc({0, 0, 0.002f}, {0, 0, 1}, r, 6, metal, SM_METAL);
        mb.Disc({0, 0, -0.792f}, {0, 0, -1}, r, 6, metal, SM_METAL);
        for (int k = 0; k < 6; k++) {   // 側面の太陽電池（1 面に 2 列 × 5 段）
            const float a = PI / 6 + PI / 3 * k;
            const Vector3 n = {cosf(a), sinf(a), 0}, t = {-sinf(a), cosf(a), 0};
            for (int i = 0; i < 2; i++)
                for (int j = 0; j < 5; j++) {
                    const Vector3 c = {n.x * (h + 0.003f) + t.x * (i - 0.5f) * 0.082f, n.y * (h + 0.003f) + t.y * (i - 0.5f) * 0.082f, -0.105f - 0.146f * j};
                    mb.OBox(c, Vector3Scale(n, 0.003f), Vector3Scale(t, 0.037f), {0, 0, 0.066f}, cells, SM_GLASS);
                    for (int g = -1; g <= 1; g++) mb.OBox(Vector3Add(c, Vector3Add(Vector3Scale(n, 0.0032f), {0, 0, g * 0.033f})), Vector3Scale(n, 0.0006f), Vector3Scale(t, 0.037f), {0, 0, 0.0012f}, frame, SM_METAL);
                }
        }
        // S バンドのアンテナ（反対の端）と、粒子の検出器
        mb.Tube({0, 0, -0.79f}, {0, 0, -0.93f}, 0.014f, 12, metal, SM_METAL);
        mb.Lathe({0, 0, -0.93f}, {0, 0, -1}, {{0, 0.001f}, {0, 0.055f}, {0.11f, 0.055f}, {0.11f, 0.001f}}, 24, white, SM_PAINT);
        mb.Box({0.07f, 0.05f, 0.03f}, {0.035f, 0.025f, 0.03f}, metal, SM_METAL);
        mb.Lathe({-0.06f, -0.05f, 0}, {0, 0, 1}, {{0, 0.028f}, {0.06f, 0.028f}, {0.06f, 0.018f}}, 16, dark, SM_PAINT);
        for (int k = 0; k < 3; k++) {
            const float a = 2 * PI * k / 3;
            const bool open = model == PM_SUBSAT;
            const Vector3 n = {cosf(a), sinf(a), 0};
            const Vector3 root = {n.x * 0.185f, n.y * 0.185f, -0.02f}, tip = open ? Vector3{n.x * 1.70f, n.y * 1.70f, -0.02f} : Vector3{n.x * 0.200f, n.y * 0.200f, -0.76f};
            const Vector3 mid = VLerp(root, tip, 0.5f), d = Vector3Normalize(Vector3Subtract(tip, root));
            mb.Box(root, {0.022f, 0.022f, 0.022f}, metal, SM_METAL);
            mb.Tube(root, tip, 0.009f, 12, metal, SM_METAL);
            mb.Tube(Vector3Subtract(mid, Vector3Scale(d, 0.03f)), Vector3Add(mid, Vector3Scale(d, 0.03f)), 0.016f, 14, frame, SM_METAL);   // 途中のちょうつがい
            if (k == 0) mb.Lathe(tip, d, {{-0.01f, 0.012f}, {0, 0.034f}, {0.05f, 0.034f}, {0.06f, 0.012f}}, 18, white, SM_PAINT);   // 磁力計
            else mb.Box(tip, {0.020f, 0.020f, 0.020f}, metal, SM_METAL);   // 釣り合いのおもり
        }
        break;
    }
    case PM_SIM_BAY:
    case PM_SIM_BAY_EMPTY:
    case PM_SIM_BAY17:
        SimBay(mb, model == PM_SIM_BAY17, model == PM_SIM_BAY_EMPTY);
        break;
    case PM_SIM_DOOR: {
        // 機械船の側面に沿って曲がった、厚さ 25 mm の蜂の巣の板（15 号の Flight Journal）。原点が外の面の真ん中で、+X が外向き、Z が
        // 長さの向き。裏は蜂の巣の板の裏張りと、縁を切り離す火薬の紐の溝
        const Color skin = {190, 193, 199, 255}, inner = {158, 150, 124, 255}, edge = {120, 122, 128, 255}, rib = {176, 170, 148, 255};
        const float R = 1.956f, L = SIM_LEN * 0.5f;
        const size_t k0 = mb.Count();
        CurvedPatch(mb, 0, SIM_HALF, -L, R, L, R, skin, SM_METAL, 16);
        CurvedPatch(mb, 0, SIM_HALF, -L, R - 0.025f, L, R - 0.025f, inner, SM_METAL, 16);
        for (int e = -1; e <= 1; e += 2) {
            const float a = SIM_HALF * e;
            Face4(mb, {cosf(a) * R, sinf(a) * R, -L}, {cosf(a) * R, sinf(a) * R, L}, {cosf(a) * (R - 0.025f), sinf(a) * (R - 0.025f), L}, {cosf(a) * (R - 0.025f), sinf(a) * (R - 0.025f), -L}, {-sinf(a) * e, cosf(a) * e, 0}, edge, SM_METAL);
            for (int k = 0; k < 16; k++) {
                const float a0 = SIM_HALF * (k / 8.0f - 1), a1 = SIM_HALF * ((k + 1) / 8.0f - 1);
                Face4(mb, {cosf(a0) * R, sinf(a0) * R, L * e}, {cosf(a1) * R, sinf(a1) * R, L * e}, {cosf(a1) * (R - 0.025f), sinf(a1) * (R - 0.025f), L * e}, {cosf(a0) * (R - 0.025f), sinf(a0) * (R - 0.025f), L * e}, {0, 0, (float)e}, edge, SM_METAL);
            }
            CurvedPatch(mb, a * 0.93f, 0.012f, -L + 0.05f, R - 0.029f, L - 0.05f, R - 0.029f, rib, SM_METAL);
            CurvedPatch(mb, 0, SIM_HALF * 0.94f, (L - 0.09f) * e - 0.02f, R - 0.029f, (L - 0.09f) * e + 0.02f, R - 0.029f, rib, SM_METAL);
        }
        mb.Shift(k0, {-R, 0, 0});
        break;
    }
    case PM_EVA_SUIT:
    case PM_EVA_SUIT_RED:
    case PM_EVA_HATCH_CREW:
        EvaSuit(mb, model != PM_EVA_HATCH_CREW, model == PM_EVA_SUIT_RED);
        break;
    case PM_LRV: LunarRover(mb); break;
    case PM_MOON_SUIT + 0:
    case PM_MOON_SUIT + 1:
    case PM_MOON_SUIT + 2:
    case PM_MOON_SUIT + 3:
    case PM_MOON_SUIT + 4:
    case PM_MOON_SUIT + 5:
    case PM_MOON_SUIT + 6:
    case PM_MOON_SUIT + 7:
    case PM_MOON_SUIT + 8:
    case PM_MOON_SUIT + 9:
    case PM_MOON_SUIT + 10:
    case PM_MOON_SUIT + 11: MoonSuit(mb, (model - PM_MOON_SUIT) / 2, (model - PM_MOON_SUIT) % 2 != 0); break;
    case PM_LRV_HGA: LrvAntenna(mb); break;
    case PM_ALSEP_CS: AlsepStation(mb); break;
    case PM_ALSEP_ANT: AlsepAntenna(mb); break;
    case PM_ALSEP_RTG: AlsepRtg(mb); break;
    case PM_ALSEP_PSE: AlsepSeismometer(mb); break;
    case PM_LRRR:
    case PM_LRRR300: LaserReflector(mb, model == PM_LRRR300); break;
    case PM_LRRR_STAND:
    case PM_LRRR300_STAND: ReflectorStand(mb, model == PM_LRRR300_STAND); break;
    case PM_EASEP_PSE: EaselSeismometer(mb); break;
    case PM_LUNAR_FLAG:
    case PM_LUNAR_FLAG12: LunarFlag(mb, model == PM_LUNAR_FLAG12); break;
    case PM_SIM_BOOM: SimBoom(mb, SIM_BOOM_L, 0.025f, {196, 198, 204, 255}); break;
    case PM_SIM_HF: SimBoom(mb, SIM_HF_L, 0.012f, {196, 198, 204, 255}); break;
    case PM_SIM_GAMMA:   // ガンマ線分光計（円筒）
        mb.Lathe({0, 0, 0}, {0, 0, -1}, {{-0.05f, 0.001f}, {-0.05f, 0.10f}, {0.35f, 0.10f}, {0.40f, 0.06f}, {0.40f, 0.001f}}, 28, {230, 230, 226, 255}, SM_PAINT);
        break;
    case PM_SIM_MASS:   // 質量分析計（箱）
        mb.Box({0, 0, -0.10f}, {0.15f, 0.16f, 0.12f}, {58, 66, 88, 255}, SM_METAL);
        mb.Box({0, 0.17f, -0.10f}, {0.06f, 0.02f, 0.05f}, {200, 200, 204, 255}, SM_METAL);
        break;
    case PM_SIM_YAGI: SimYagi(mb); break;
    case PM_EVA_HOSE: SimBoom(mb, 1, 0.022f, {232, 230, 222, 255}); break;
    case PM_CM_HATCHWAY: {
        // ハッチの口: 円錐の側面の少し外に、暗い口とまわりの枠・気密の輪（側面は切り抜かず、上に重ねる）
        const Color dark = {14, 14, 16, 255}, frame = {150, 152, 158, 255}, seal = {190, 186, 170, 255};
        auto pl = [&](float hw, float hh, float off, Color c, ShipMat m) {
            const float dz = hh * 0.8390f, r0 = CmConeR(HATCH_ZC + dz) + off, r1 = CmConeR(HATCH_ZC - dz) + off;
            CurvedPatch(mb, CSM_MINUS_Z, hw / CmConeR(HATCH_ZC), HATCH_ZC + dz, r0, HATCH_ZC - dz, r1, c, m);
        };
        pl(HATCH_W * 0.5f + 0.015f, HATCH_H * 0.5f + 0.015f, 0.018f, frame, SM_METAL);
        pl(HATCH_W * 0.5f - 0.015f, HATCH_H * 0.5f - 0.015f, 0.022f, seal, SM_PAINT);
        pl(HATCH_W * 0.5f - 0.035f, HATCH_H * 0.5f - 0.035f, 0.026f, dark, SM_PAINT);
        break;
    }
    case PM_CM_HATCH: {
        // ハッチの扉: 原点がちょうつがいの真ん中、+X が閉じた時の外向き、+Y がちょうつがいから扉の反対の縁へ、Z が母線の向き。
        // 側面に沿って曲がり、厚さ 0.1 m。外に丸い窓、内側に留め金の列と、開け閉めの取っ手
        const Color outer = {204, 207, 213, 255}, inner = {172, 174, 170, 255}, metal = {150, 152, 158, 255}, dark = {30, 30, 33, 255}, glass = {24, 34, 52, 255};
        const float r = CmConeR(HATCH_ZC), g = HATCH_W * 0.5f / r, W = HATCH_W, H = HATCH_H * 0.5f;
        auto X = [&](float y) { const float a = (y - W * 0.5f) / r; return r * (cosf(a) - cosf(g)); };   // 側面の曲がり
        const int N = 14;
        for (int k = 0; k < N; k++) {
            const float y0 = W * k / N, y1 = W * (k + 1) / N, x0 = X(y0), x1 = X(y1);
            Face4(mb, {x0, y0, -H}, {x1, y1, -H}, {x1, y1, H}, {x0, y0, H}, {1, 0, 0}, outer, SM_METAL);
            Face4(mb, {x0 - 0.1f, y0, -H}, {x1 - 0.1f, y1, -H}, {x1 - 0.1f, y1, H}, {x0 - 0.1f, y0, H}, {-1, 0, 0}, inner, SM_PAINT);
            for (int e = -1; e <= 1; e += 2) {
                Face4(mb, {x0, y0, H * e}, {x1, y1, H * e}, {x1 - 0.1f, y1, H * e}, {x0 - 0.1f, y0, H * e}, {0, 0, (float)e}, metal, SM_METAL);
                if (k % 2 == 0) mb.Box({x0 - 0.108f, y0 + 0.03f, (H - 0.03f) * e}, {0.012f, 0.012f, 0.018f}, metal, SM_METAL);
            }
        }
        for (int e = 0; e < 2; e++) {
            const float y = e ? W : 0;
            Face4(mb, {0, y, -H}, {0, y, H}, {-0.1f, y, H}, {-0.1f, y, -H}, {0, e ? 1.0f : -1.0f, 0}, metal, SM_METAL);
            const float x = e ? X(W * 0.5f) + 0.004f : X(W * 0.5f) - 0.104f, s = e ? 1.0f : -1.0f;
            mb.Disc({x, W * 0.5f, 0}, {s, 0, 0}, 0.14f, 32, dark, SM_PAINT);
            mb.Disc({x + s * 0.004f, W * 0.5f, 0}, {s, 0, 0}, 0.115f, 32, glass, SM_GLASS);
            mb.Tube({-0.05f, -0.01f, e ? 0.16f : -0.24f}, {-0.05f, -0.01f, e ? 0.24f : -0.16f}, 0.022f, 14, metal, SM_METAL);   // ちょうつがい
        }
        mb.Box({-0.10f, W * 0.78f, 0.12f}, {0.035f, 0.06f, 0.08f}, metal, SM_METAL);   // 開け閉めの箱と取っ手
        mb.Tube({-0.14f, W * 0.78f, 0.12f}, {-0.16f, W * 0.78f, -0.16f}, 0.012f, 10, metal, SM_METAL);
        break;
    }
    case PM_APOLLO_LM:
        ApolloLM(mb, true, true);   // 原点が接地点（月面に降りた時に軌跡の点が月面になる）
        break;
    case PM_LM_ASCENT:
        ApolloLM(mb, true, false);   // 下降段の上に載った位置のまま
        break;
    case PM_LM_DESCENT:
        ApolloLM(mb, false, true);   // 月面に残る下降段: 原点が接地点
        break;
    case PM_APOLLO_CSM_LM:
    case PM_APOLLO_CSM_LMG:
    case PM_APOLLO_CSM_LMA:
    case PM_CSM_LM_BAY:
    case PM_CSM_LMG_BAY:
    case PM_CSM_LMA_BAY: {
        // ドッキングした形: 司令船の先端に、月着陸船の上の口（天頂の側を +Z に向けて、司令船の上下の軸のまわりに半回転した
        // 向き。離れた月着陸船を司令船の向きから半回転して描くと重なる）。月から戻った後は上昇段だけ。脚は月を回る軌道で
        // 切り離しの前に開く（PM_APOLLO_CSM_LMG）
        const bool bay = model == PM_CSM_LM_BAY || model == PM_CSM_LMG_BAY || model == PM_CSM_LMA_BAY;
        ApolloCSM(mb, 0, true, true, bay);
        const size_t k = mb.Count();
        ApolloLM(mb, true, model != PM_APOLLO_CSM_LMA && model != PM_CSM_LMA_BAY, model == PM_APOLLO_CSM_LMG || model == PM_CSM_LMG_BAY);
        mb.TurnY(k);
        mb.Shift(k, {0, 0, -CSM_PORT - LM_PORT_H});
        break;
    }
    case PM_SIVB_LM:
    case PM_SIVB_EMPTY:
        // 司令船が離れた後の第3段（原点は底）。アダプターの残った部分の上に、脚をたたんだ月着陸船が天頂の側を前へ
        // 向けて載る。司令船がドッキングした時に、ドッキングした形（PM_APOLLO_CSM_LM を半回転した向き）と重なる
        SaturnStage(mb, 0, 3, false);
        if (model == PM_SIVB_LM) {
            const size_t k = mb.Count();
            ApolloLM(mb, true, true, false);
            mb.TurnZ(k);
            mb.Shift(k, {0, 0, -SIVB_LM_BASE});
        }
        break;
    case PM_SLA_PANEL:
        SlaPanel(mb);
        break;
    case PM_SIC_SPENT:   // 切り離した各段（それぞれ、切り離す前のサターンの形と同じ座標）
        SaturnStage(mb, 0, 1);
        break;
    case PM_SII_RING_SPENT:
        SaturnRing(mb, 0);
        break;
    case PM_SII_SPENT:
        SaturnCone(mb, SaturnStage(mb, -SATURN_RING_LEN, 2));
        break;
    case PM_LM_JETT:
        ApolloLM(mb, true, true);
        break;
    case PM_APOLLO_CM_LM: {
        // 機械船を切り離した後、月着陸船とつながったままの司令船（13 号）。月着陸船は PM_APOLLO_CSM_LM と同じく回した形
        const float tip = ApolloCM(mb, 1.5f);
        const size_t k = mb.Count();
        ApolloLM(mb, true, true);
        mb.TurnY(k);
        mb.Shift(k, {0, 0, tip - LM_PORT_H});
        break;
    }
    case PM_HUYGENS_ENTRY:
    case PM_HUYGENS_COAST:
    case PM_HUYGENS_MAIN_FS:
    case PM_HUYGENS_MAIN:
    case PM_HUYGENS_STAB:
    case PM_HUYGENS:
        HuygensParts(mb, model);
        break;
    case PM_EDL_ENTRY:
    case PM_EDL_CHUTE:
    case PM_EDL_CHUTE_M20:
    case PM_EDL_BACKSHELL:
    case PM_EDL_BACKSHELL_M20: {
        const bool m20 = model == PM_EDL_CHUTE_M20 || model == PM_EDL_BACKSHELL_M20, bare = model == PM_EDL_BACKSHELL || model == PM_EDL_BACKSHELL_M20;
        EdlBackshell(mb, model != PM_EDL_ENTRY);
        if (!bare) EdlHeatshield(mb);
        if (model != PM_EDL_ENTRY) EdlParachute(mb, m20);
        mb.Shift(0, {0, 0, -0.35f});   // たたんだローバーと降下段が収まる高さへ
        if (bare) {
            const size_t k = mb.Count();
            SkycraneStage(mb);
            mb.Shift(k, {0, 0, -ROVER_DECK});
            MarsRover(mb, m20, false, true);
        }
        break;
    }
    case PM_MARS_ROVER:
    case PM_MSL_LANDED:
    case PM_MSL_STOWED:
        MarsRover(mb, false, model == PM_MARS_ROVER, model == PM_MSL_STOWED);
        break;
    case PM_M20_ROVER:
    case PM_M20_LANDED:
    case PM_M20_STOWED:
        MarsRover(mb, true, model == PM_M20_ROVER, model == PM_M20_STOWED);
        break;
    case PM_MER_ENTRY:
    case PM_MER_CHUTE:
    case PM_MER_BACKSHELL:
    case PM_MER_BRIDLE:
    case PM_MER_AIRBAG_DESC:
    case PM_AIRBAG: {
        // 着陸機を吊るひもは 20 m。パラシュートの開いた半径 5 m と全長 30 m、ふくらんだエアバッグの大きさ約 5 m は目安
        const bool hung = model == PM_MER_BRIDLE || model == PM_MER_AIRBAG_DESC;
        const float mid = 2.06f, apex = model == PM_MER_AIRBAG_DESC ? mid + 0.62f : 0.40f + 1.20f;   // ひもの付く高さ
        if (model == PM_AIRBAG || model == PM_MER_AIRBAG_DESC) MerAirbags(mb, mid);
        else MerLanderFolded(mb, hung ? 0.40f : 0.36f);
        if (model == PM_AIRBAG) break;
        const float rim = hung ? apex + 20.0f - 0.86f : 0.52f;
        if (hung) mb.Tube({0, 0, -apex}, {0, 0, -rim - 0.88f}, 0.012f, 8, {206, 196, 170, 255}, SM_PAINT);
        SmallShell(mb, rim, true, model == PM_MER_ENTRY || model == PM_MER_CHUTE, model != PM_MER_ENTRY);
        if (model == PM_MER_BACKSHELL || hung) MerRockets(mb, rim);
        if (model != PM_MER_ENTRY) StripedChute(mb, rim + SMALL_SHELL_H, 5.0f, 30.0f, 48, false);
        break;
    }
    case PM_MER_ROVER:
        MerRover(mb, 0);
        break;
    case PM_MER_LANDED:   // 花びらを開いた着陸台に載ったローバー（降りるまで）
        MerLanderOpen(mb, 0.36f);
        MerRover(mb, 0.36f);
        break;
    case PM_LEG_ENTRY:
    case PM_LEG_CHUTE:
    case PM_LEG_BACKSHELL:
    case PM_INS_BACKSHELL:
        // フェニックスとインサイトは同じ設計の突入カプセルとパラシュート（背面カバーの上 26 m まで、布 40 枚。開いた半径 4 m は目安）
        SmallShell(mb, 0.64f, false, model == PM_LEG_ENTRY || model == PM_LEG_CHUTE, model != PM_LEG_ENTRY);
        if (model == PM_LEG_BACKSHELL || model == PM_INS_BACKSHELL) LegLander(mb, model == PM_INS_BACKSHELL, 1, false, false);
        if (model != PM_LEG_ENTRY) StripedChute(mb, 0.64f + SMALL_SHELL_H, 4.0f, 26.0f, 40, true);
        break;
    case PM_LEG_POWERED:
    case PM_INS_POWERED:
    case PM_PHX_LANDED:
    case PM_INSIGHT_LANDED:
    case PM_INSIGHT_WORK:
        LegLander(mb, model != PM_LEG_POWERED && model != PM_PHX_LANDED, 1, model != PM_LEG_POWERED && model != PM_INS_POWERED, model == PM_INSIGHT_WORK);
        break;
    case PM_DESCENT_STAGE:
        SkycraneStage(mb);
        break;
    case PM_BRIDLES: {
        // スカイクレーンの吊りひも 3 本と配線（長さ 1 m。原点はローバーの上面）。降下段の中央の巻き枠から、上面の 3 か所へ広がる
        const Color line = {226, 222, 208, 255};
        for (int k = 0; k < 3; k++) {
            const float b = 2 * PI * k / 3 + PI;
            mb.Tube({cosf(b) * 0.45f, sinf(b) * 0.45f, 0}, {cosf(b) * 0.07f, sinf(b) * 0.07f, -1}, 0.010f, 8, line, SM_PAINT);
        }
        mb.Tube({-0.30f, 0.12f, 0}, {-0.02f, 0.03f, -1}, 0.014f, 8, {60, 60, 60, 255}, SM_PAINT);
        break;
    }
    case PM_APOLLO_CM:
    case PM_CM_DROGUE:
    case PM_CM_MAIN:
    case PM_CM_MAIN_FAIL:
    case PM_CM_CHARRED:
    case PM_CM_SPLASH: {
        const bool cold = model == PM_APOLLO_CM;   // 大気に入る前の銀色の姿
        const float tip = ApolloCM(mb, 1.5f, !cold, cold || model == PM_CM_CHARRED, false);
        if (model == PM_CM_DROGUE || model == PM_CM_MAIN || model == PM_CM_MAIN_FAIL) ApolloChutes(mb, tip, model != PM_CM_DROGUE, model == PM_CM_MAIN_FAIL ? APOLLO_CHUTE_FAILED : -1);
        break;
    }
    case PM_CM_APEX: ApolloApex(mb, 1.5f); break;
    case PM_ORION_APEX: OrionApex(mb); break;
    case PM_ORION_BARE: OrionCM(mb, true, false); break;
    case PM_EDL_SHELL_CHUTE:
    case PM_EDL_SHELL_CHUTE_M20:
        EdlBackshell(mb, true);
        EdlParachute(mb, model == PM_EDL_SHELL_CHUTE_M20);
        mb.Shift(0, {0, 0, -0.35f});
        break;
    case PM_EDL_SHIELD:
        EdlHeatshield(mb);
        mb.Shift(0, {0, 0, -0.35f});
        break;
    case PM_MER_SHELL_CHUTE:
        SmallShell(mb, 0.52f, true, false, true);
        MerRockets(mb, 0.52f);
        StripedChute(mb, 0.52f + SMALL_SHELL_H, 5.0f, 30.0f, 48, false);
        break;
    case PM_LEG_SHELL_CHUTE:
        SmallShell(mb, 0.64f, false, false, true);
        StripedChute(mb, 0.64f + SMALL_SHELL_H, 4.0f, 26.0f, 40, true);
        break;
    case PM_MER_SHIELD: SmallShield(mb, 0.52f, true); break;
    case PM_LEG_SHIELD: SmallShield(mb, 0.64f, false); break;
    case PM_HUYGENS_COVER: HuygensShell(mb, {0, 0, 0.12f}, {0, 0, 1}, false, true, false); break;
    case PM_HUYGENS_SHIELD: HuygensShell(mb, {0, 0, 0.12f}, {0, 0, 1}, false, false); break;
    case PM_CM_MAIN_CHUTES:
        ApolloChutes(mb, APOLLO_CM_TIP, true);
        break;
    case PM_CM_FAILED_CANOPY:
        ApolloChutes(mb, APOLLO_CM_TIP, true, -1, APOLLO_CHUTE_FAILED);
        break;
    case PM_CM_MAIN_CHUTES_FAIL:
        ApolloChutes(mb, APOLLO_CM_TIP, true, APOLLO_CHUTE_FAILED);
        ApolloChutes(mb, APOLLO_CM_TIP, true, -1, APOLLO_CHUTE_FAILED, APOLLO_CHUTE_SQUEEZE);
        break;
    case PM_SLS:
    case PM_SLS_CORE:
    case PM_SLS_CORE_LAS:
    case PM_SLS_CORE_OPEN:
    case PM_ICPS_ORION:
    case PM_ICPS_ORION_SA:
    case PM_ORION:
        OrionCM(mb);
        OrionESM(mb, model == PM_ICPS_ORION_SA || model == PM_ORION);
        if (model == PM_ORION) break;
        SlsIcps(mb, model == PM_ICPS_ORION || model == PM_ICPS_ORION_SA);
        if (model == PM_ICPS_ORION || model == PM_ICPS_ORION_SA) break;
        SlsCore(mb);
        if (model == PM_SLS) {
            SlsSrb(mb, 1);
            SlsSrb(mb, -1);
        }
        if (model == PM_SLS || model == PM_SLS_CORE) {
            for (int k = 0; k < 3; k++) OrionSaj(mb, 2 * PI / 3 * k);
        }
        if (model != PM_SLS_CORE_OPEN) OrionLas(mb);
        break;
    case PM_ORION_CM:
    case PM_ORION_DROGUE:
    case PM_ORION_MAIN:
        OrionCM(mb, model != PM_ORION_CM, model == PM_ORION_CM);
        if (model != PM_ORION_CM) OrionChutes(mb, model == PM_ORION_MAIN);
        break;
    case PM_ORION_CHARRED:
        OrionCM(mb, true, true);
        break;
    case PM_ORION_SPLASH:
        OrionCM(mb, true, false);
        OrionBalloons(mb);
        break;
    case PM_SRB_SPENT:
        SlsSrb(mb, 1);
        break;
    case PM_CORE_SPENT:
        SlsCore(mb);
        break;
    case PM_LAS_SPENT:
        OrionLas(mb);
        break;
    case PM_SAJ_PANEL:
        OrionSaj(mb, 0);
        break;
    case PM_ICPS_SPENT:
        SlsIcps(mb, true);
        break;
    case PM_MAIN_CHUTES:
        OrionChutes(mb, true);
        break;
    case PM_ESM_SPENT:
        OrionESM(mb, true);
        break;
    case PM_SATURN_V:
    case PM_SATURN_SII_RING:
    case PM_SATURN_SII_LES:
    case PM_SATURN_SII:
    case PM_SATURN_SIVB: {
        // 原点が機体の底（打ち上げの軌跡の点）。S-IC を切り離した後は段間リングの底（リングを捨てた後もその位置）、
        // S-II を切り離した後は S-IVB の底
        float z = 0;
        if (model == PM_SATURN_V) z = SaturnStage(mb, 0, 1);   // 発射台では、エンジンのノズルの下端が原点
        if (model != PM_SATURN_SIVB) {
            z = model == PM_SATURN_V || model == PM_SATURN_SII_RING ? SaturnRing(mb, z) : z - SATURN_RING_LEN;
            z = SaturnCone(mb, SaturnStage(mb, z, 2));
        }
        z = SaturnStage(mb, z, 3);
        const float zs = z;
        ApolloCSM(mb, z - CSM_SM_AFT, false);
        if (model == PM_SATURN_V || model == PM_SATURN_SII_RING || model == PM_SATURN_SII_LES) ApolloLes(mb, zs);   // 脱出塔と司令船の覆い（S-II の点火の後に切り離す）
        break;
    }
    case PM_CSS:
    case PM_CSS_CORE:
    case PM_CSS_W_FWD:
    case PM_CSS_W:
    case PM_CSS_M_FWD: {
        // 天宮。天和: 前から、球形のドッキング区画、細い居住区画（直径 2.8 m）、太い作業区画（4.2 m）、後ろの機器の区画と口
        const Color body = {230, 230, 226, 255}, ring = {168, 170, 174, 255};
        const float h = CSS_HUB;
        mb.Revolve(0, 0, {{h - 1.4f, 0.65f}, {h - 1.0f, 1.0f}, {h - 0.5f, 1.32f}, {h, 1.4f}, {h + 0.6f, 1.3f}, {h + 1.2f, 1.05f}, {h + 1.4f, 1.05f}}, 28, body, SM_PAINT);
        mb.Disc({0, 0, h - 1.4f}, {0, 0, -1}, 0.65f, 20, dark, SM_METAL);
        mb.Tube({0, 0, h + 1.4f}, {0, 0, h + 6.4f}, 1.4f, 28, body, SM_PAINT);
        mb.Revolve(0, 0, {{h + 6.4f, 1.4f}, {h + 7.3f, 2.1f}}, 32, body, SM_PAINT);
        mb.Tube({0, 0, h + 7.3f}, {0, 0, h + 12.9f}, 2.1f, 32, body, SM_PAINT);
        for (float z : {7.4f, 10.1f, 12.8f}) mb.Tube({0, 0, h + z - 0.05f}, {0, 0, h + z + 0.05f}, 2.13f, 32, ring, SM_METAL);
        mb.Revolve(0, 0, {{h + 12.9f, 2.1f}, {h + 13.3f, 1.4f}, {h + 14.6f, 1.4f}}, 28, ring, SM_METAL);
        mb.Tube({0, 0, h + 14.6f}, {0, 0, h + 15.2f}, 0.8f, 20, dark, SM_METAL);
        for (int k = 0; k < 4; k++) {   // 主エンジン 4 基
            float a = PI / 4 + PI / 2 * k;
            mb.Tube({cosf(a) * 1.1f, sinf(a) * 1.1f, h + 14.6f}, {cosf(a) * 1.1f, sinf(a) * 1.1f, h + 15.0f}, 0.2f, 10, dark, SM_METAL);
        }
        mb.Tube({0, -1.3f, h}, {0, -1.9f, h}, 0.65f, 20, dark, SM_METAL);   // 地球の側の口
        for (int sx = -1; sx <= 1; sx += 2) mb.Tube({sx * 1.2f, 0, h}, {sx * CSS_PORT, 0, h}, 0.8f, 20, ring, SM_METAL);
        mb.Tube({0, 2.1f, h + 11.5f}, {0, 3.2f, h + 11.5f}, 0.06f, 6, metal, SM_METAL);   // 中継衛星へのアンテナ
        mb.Dish({0, 3.3f, h + 11.5f}, {0, 1, 0}, 0.6f, 0.15f, white, SM_PAINT);
        // 長さ 10 m のロボットアーム（折りたたんで天和の上に置いた形。普段の置き方は目安）
        mb.Tube({0.5f, 2.1f, h + 8.0f}, {0.5f, 2.6f, h + 8.0f}, 0.2f, 10, body, SM_PAINT);
        mb.Tube({0.5f, 2.6f, h + 8.0f}, {0.5f, 3.4f, h + 3.4f}, 0.17f, 10, body, SM_PAINT);
        mb.Tube({0.5f, 3.4f, h + 3.4f}, {0.5f, 1.4f, h + 0.6f}, 0.17f, 10, body, SM_PAINT);
        const Vector3 fwd = {0, 0, h - 1.4f}, right = {CSS_PORT, 0, h}, left = {-CSS_PORT, 0, h};
        if (model == PM_CSS_W_FWD) CssLab(mb, fwd, {0, 0, -1}, true);
        if (model == PM_CSS || model == PM_CSS_W || model == PM_CSS_M_FWD) CssLab(mb, right, {1, 0, 0}, true);
        if (model == PM_CSS) CssLab(mb, left, {-1, 0, 0}, false);
        if (model == PM_CSS_M_FWD) CssLab(mb, fwd, {0, 0, -1}, false);
        break;
    }
    case PM_CSS_WING_CORE:
    case PM_CSS_WING_LAB: {
        // 天宮の太陽電池（幕を 2 枚並べた翼が両側に 1 つずつ）。問天・夢天: 端から端まで 55.4 m・1 つの翼 110 m²（公表値は「55 m 以上」と
        // 110 m²）。天和: 面積はその半分ほど（「問天は天和の 2 倍あまり」）で、翼の長さ 12.6 m は目安
        const bool lab = model == PM_CSS_WING_LAB;
        const Color cell = {58, 36, 28, 255}, line = {150, 98, 48, 255}, edge = {206, 100, 40, 255}, mast = {150, 150, 154, 255};
        const float z0 = lab ? 2.7f : 2.0f, z1 = lab ? 27.7f : 14.6f, w = lab ? 1.1f : 1.03f, gap = 0.25f;
        for (int s = -1; s <= 1; s += 2) {
            mb.Tube({0, 0, 0}, {0, 0, s * z1}, 0.09f, 8, mast, SM_METAL);
            for (float z : {z0, z1}) mb.Box({0, 0, s * z}, {gap + 2 * w, 0.06f, 0.08f}, mast, SM_METAL);
            for (int k = -1; k <= 1; k += 2) {
                float x = k * (gap + w);
                mb.Box({x, 0, s * (z0 + z1) / 2}, {w, 0.012f, (z1 - z0) / 2}, cell, SM_GLASS);
                for (float z : {z0 + 0.3f, z1 - 0.3f}) mb.Box({x, 0, s * z}, {w, 0.02f, 0.25f}, edge, SM_PAINT);
                int n = (int)((z1 - z0) / 0.6f);
                for (int j = 1; j < n; j++) mb.Box({x, 0, s * (z0 + (z1 - z0) * j / n)}, {w, 0.018f, 0.02f}, line, SM_PAINT);
            }
        }
        break;
    }
    case PM_HUBBLE:
    case PM_HUBBLE_WING:
        HubbleParts(mb, model);
        break;
    default:
        VoyagerParts(mb);
        break;
    }
    return mb.Build();
}

// 胴体断面（超楕円）の寸法表: z, 半幅, 半高, 中心の高さ
struct HullStation { float z, w, h, cy; };

static const char* SHIP_VS = R"(
#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;
out vec3 fragObj;
out vec3 fragWorld;
out vec3 fragNormal;
out vec4 fragColor;
flat out int fragMat;
uniform vec4 chuteCut;     // パラシュートの側（z < x）だけを縮める: x・y の倍率 y、z の倍率 z。w: 0 なし、1 縮める、2 傘の側だけ描く、
                           // 3 反対の側を高さ z の点へ縮める（エアバッグ。倍率 y）、4 反対の側だけ描く
uniform float chuteLift;   // その側をずらす長さ m（ひもで吊り下ろす途中）
void main() {
    vec3 pos = vertexPosition;
    if (chuteCut.w > 2.5) {
        if (pos.z > chuteCut.x) { if (chuteCut.w < 3.5) pos = vec3(0.0, 0.0, chuteCut.z) + (pos - vec3(0.0, 0.0, chuteCut.z)) * chuteCut.y; }
        else if (chuteCut.w > 3.5) pos = vec3(0.0, 0.0, chuteCut.x);
    } else if (chuteCut.w > 0.5) {
        if (pos.z < chuteCut.x) pos = vec3(pos.xy * chuteCut.y, chuteCut.x + (pos.z - chuteCut.x) * chuteCut.z + chuteLift);
        else if (chuteCut.w > 1.5) pos = vec3(0.0, 0.0, chuteCut.x);
    }
    fragObj = vertexPosition;
    fragWorld = vec3(matModel * vec4(pos, 1.0));
    fragNormal = normalize(vec3(matNormal * vec4(vertexNormal, 0.0)));
    fragColor = vertexColor;
    fragMat = int(vertexTexCoord.x + 0.5);
    gl_Position = mvp * vec4(pos, 1.0);
}
)";

static const char* SHIP_FS = R"(
#version 330
in vec3 fragObj;
in vec3 fragWorld;
in vec3 fragNormal;
in vec4 fragColor;
flat in int fragMat;
uniform vec3 sunDir;      // ワールド（カメラ相対）での太陽方向
uniform vec3 sunColor;    // 影に入ると 0
uniform vec3 fillDir;     // 近くの天体からの照り返し
uniform vec3 fillColor;
uniform float hazeClear;  // もやが晴れて見える球の半径 km（SM_GROUND）
uniform float fillWrap;   // 曇り空の光の回り込み（0: 上から、1: 雲や もやの中で四方から。ベネラ 9 号）
uniform vec3 engineColor;
uniform float engineGlow; // 0..1
uniform float navBlink;   // 0..1
uniform vec4 partGlow;    // 自機の噴射口の組ごとの強さ
uniform vec2 charring;    // 焦げた形を重ねる時の濃さ（0 は普通に描く）と、機体の大きさ m
out vec4 finalColor;
uniform float exposure;    // 明るさの自動調整の倍率（UpdateExposure）。0.75 までは掛けたまま、それより明るい所はなめらかに 1 へ寄せる（白く飛ばない）
vec3 expo(vec3 c) {
    if (exposure <= 1.0) return c;
    vec3 e = c * exposure;
    return mix(e, 0.75 + 0.25 * (1.0 - exp(-(e - 0.75) / 0.25)), step(0.75, e));
}

void main() {
    vec3 N = normalize(fragNormal);
    if (!gl_FrontFacing) N = -N;
    vec3 V = normalize(-fragWorld);
    vec3 L = normalize(sunDir);
    vec3 H = normalize(L + V);
    vec3 albedo = fragColor.rgb;

    if (fragMat == 3) {   // ノズル: 中心ほど明るく
        float r = length(fragObj.xy - vec2(sign(fragObj.x) * 3.35, -0.3)) / 0.9;
        vec3 hot = mix(vec3(1.0), engineColor, smoothstep(0.0, 0.8, r));
        float k = 0.15 + 1.6 * engineGlow;
        finalColor = vec4(hot * k * (1.1 - 0.5 * r), 1.0);
        return;
    }
    if (fragMat == 5) {   // 自機の噴射口と光る輪（own_ship.h の ShipGlow の組ごとの強さ）
        int g = int(fragColor.r * 3.0 + 0.5);
        float r = g == 2 ? length(fragObj.xy) / 0.74 : g == 1 ? length(vec2(abs(fragObj.x) - 1.45, fragObj.y)) / 1.3 : g == 0 ? 0.2 : 0.62;
        float w = g == 0 ? partGlow.x : g == 1 ? partGlow.y : g == 2 ? partGlow.z : partGlow.w;
        vec3 hot = mix(vec3(1.0), engineColor, smoothstep(0.0, 0.8, r));
        finalColor = vec4(mix(vec3(0.05), hot * (0.15 + 1.6 * engineGlow) * (1.1 - 0.5 * r), w), 1.0);
        return;
    }
    if (fragMat == 4) {   // 航法灯
        finalColor = vec4(albedo * (0.25 + 1.6 * navBlink), 1.0);
        return;
    }

    if (fragMat == 7) {   // 曇り空の下の地面と岩: 光は空全体から届く（地形の描き方と同じ明るさ）
        float dist = length(fragWorld), w = hazeClear * 0.25 + 1e-6, x = dist - hazeClear;   // 自機のまわりの球の中はもやが晴れる（地形と同じ）
        dist = x <= -w ? 0.0 : x >= w ? x : (x + w) * (x + w) / (4.0 * w);
        vec3 tr = exp(-vec3(0.45, 1.05, 2.3) * dist);   // 金星の地表の空気のかすみ（HAZE_WORLDS と同じ。1 km あたり）
        finalColor = vec4(expo(mix(fillColor / 1.2, albedo * fillColor * (1.3333 * (0.60 + 0.40 * dot(N, normalize(fillDir)))), tr)), 1.0);
        return;
    }

    float shininess = 48.0, specK = 0.35;
    vec3 specTint = vec3(1.0);
    if (fragMat == 0) {
        // パネルライン
        float lz = 1.0 - smoothstep(0.0, 0.03, abs(fract(fragObj.z / 2.6 + 0.5) - 0.5));
        float lx = 1.0 - smoothstep(0.0, 0.025, abs(fract(fragObj.x / 1.9 + 0.5) - 0.5));
        albedo *= 1.0 - 0.18 * max(lz, lx * step(0.9, abs(N.y)));
    } else if (fragMat == 1) {
        shininess = 70.0; specK = 0.7; specTint = albedo * 1.6 + 0.25;
    } else if (fragMat == 2) {
        shininess = 220.0; specK = 1.4;
    }

    float ndl = max(dot(N, L), 0.0);
    float spec = pow(max(dot(N, H), 0.0), shininess) * specK * step(0.0, dot(N, L));
    vec3 col = albedo * sunColor * ndl + specTint * sunColor * spec;
    col += albedo * fillColor * mix(max(dot(N, normalize(fillDir)), 0.0), 0.62 + 0.38 * dot(N, normalize(fillDir)), fillWrap);
    // 柔らかい補助光（視線方向から）。宇宙では影側が真っ黒になり形が読めないため
    col += albedo * (0.03 + 0.09 * max(dot(N, V), 0.0));
    col += vec3(0.22, 0.30, 0.45) * pow(1.0 - max(dot(N, V), 0.0), 3.0) * 0.28;  // 輪郭光

    if (fragMat == 2) {   // ガラス: 簡易な環境反射 + フレネル
        vec3 R = reflect(-V, N);
        vec3 env = mix(vec3(0.01, 0.015, 0.03), vec3(0.10, 0.14, 0.22), R.y * 0.5 + 0.5);
        float fres = 0.08 + 0.92 * pow(1.0 - max(dot(N, V), 0.0), 5.0);
        col = mix(col, env + sunColor * pow(max(dot(R, L), 0.0), 400.0) * 3.0, fres);
    }
    col = col / (1.0 + 0.15 * col);   // ハイライトの白飛びを抑える
    finalColor = vec4(expo(col), charring.x <= 0.0 ? 1.0 : clamp(charring.x * 1.7 - 0.7 * clamp(0.5 - 0.5 * fragObj.z / charring.y, 0.0, 1.0), 0.0, 1.0));
}
)";
