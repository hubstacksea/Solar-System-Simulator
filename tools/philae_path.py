#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""フィラエの切り離しから最終着地までの道と、チュリュモフ・ゲラシメンコ彗星の 2014〜2016 年の自転の表（src/philae_path.h）を、
公表されている値から計算する。ESA の軌道ファイル（非営利に限る条件）は使わない。

使い方: python3 tools/philae_path.py
計算: 核の形のモデル（assets/shapes.bin）を一定の密度で満たした重力の中で、ロゼッタの位置（JPL Horizons）から落とす
  （Jurado et al. 2016, Acta Astronautica 125, 65 と同じ考え方。同じ方法で、実際の着地点との差は約 10 m と書かれている）。
公表値: 切り離し 08:35:00 UTC・秒速 18.76 cm、接地 15:34:04、衝突 16:20、2 回目の接地 17:25:26、停止 17:31:17、目標の着地点 J
  （緯度 15°・経度 335°）、接地の速さ 約 1.01 m/s、自転周期 12.4043 時間（Jurado et al. 2016）、最後の場所の座標（2.4491, -0.0703,
  -0.3554）km、彗星の GM 666.2 m^3/s^2、自転周期の移り変わり（Jorda et al. 2016、ESA）
推定: 最初の接地点（目標の J とする。実際は約 120 m 離れていた）、16:20 に当たった場所、2 回目に接地した場所（最後の場所から 約 30 m）
"""
import multiprocessing
import os
import struct

import numpy as np
from scipy.integrate import solve_ivp

HERE = os.path.dirname(os.path.abspath(__file__))
SHAPES = os.path.join(HERE, "..", "assets", "shapes.bin")
TD1, HIT, TD2, END = 25144.0, 27900.0, 31826.0, 32177.0   # 切り離しからの秒
GM = 666.2e-9          # km^3/s^2
SEP = .1876            # 切り離しの速さ m/s
PERIOD = 12.4043 * 3600
W = 2 * np.pi / PERIOD
RELEASE = 5428.857638889                                  # J2000 からの日数（世界時）
# ロゼッタ（彗星の中心から。J2000 赤道座標 km、km/s）: JPL Horizons、2014-11-12 08:35:00 UTC
R0 = np.array([10.74014458060265, 19.95150041580200, .9635344743728638])
VR = np.array([-5.7584e-4, -6.1906e-4, -5.4131e-5])
_a, _d = np.radians(69.3727), np.radians(64.3652)          # アプリの自転軸
Z = np.array([np.cos(_d) * np.cos(_a), np.cos(_d) * np.sin(_a), np.sin(_d)])
N = np.array([-np.sin(_a), np.cos(_a), 0])
Q = np.cross(Z, N)


def shape():
    d = open(SHAPES, "rb").read()
    o, n = 4, struct.unpack_from("<I", d)[0]
    for _ in range(n):
        name, sc, nv, nf, nlon, nlat = struct.unpack_from("<32sfIIHH", d, o)
        o += 48
        v = np.frombuffer(d, "<i2", nv * 3, o).reshape(-1, 3) * float(sc)
        o += nv * 6
        f = np.frombuffer(d, "<u2", nf * 3, o).reshape(-1, 3)
        o += nf * 6 + nlon * nlat * 4
        if name.startswith(b"Churyumov"):
            return v[f[:, 0]], v[f[:, 1]], v[f[:, 2]]


def near(tri, p):
    """点 p から面までの符号つきの距離と、外向きの法線"""
    A, B, C = tri
    best = (9e9, 1, None)
    for k in np.argpartition(((CEN - p) ** 2).sum(1), 24)[:24]:
        a, b, c = A[k], B[k], C[k]
        n = np.cross(b - a, c - a)
        n /= np.linalg.norm(n)
        q = p - n * ((p - a) @ n)
        u, w = np.linalg.lstsq(np.c_[b - a, c - a], q - a, rcond=None)[0]
        if u < 0 or w < 0 or u + w > 1:
            q = min((x + np.clip((p - x) @ (y - x) / ((y - x) @ (y - x)), 0, 1) * (y - x) for x, y in ((a, b), (b, c), (c, a))), key=lambda z: np.linalg.norm(z - p))
        h = np.linalg.norm(p - q)
        if h < best[0]:
            best = (h, 1 if (p - q) @ n > 0 else -1, n)
    return best[0] * best[1], best[2]


TRI = shape()
A, B, C = TRI
CEN = (A + B + C) / 3


def fill(h):
    """形の中を間隔 h km の点で満たす"""
    g, pts = np.arange(-2.6, 2.7, h) + h * .13, []
    d = (B[:, 0] - A[:, 0]) * (C[:, 1] - A[:, 1]) - (B[:, 1] - A[:, 1]) * (C[:, 0] - A[:, 0])
    ok = np.abs(d) > 1e-12
    a, b, c, d = A[ok], B[ok], C[ok], d[ok]
    for x in g:
        for y in g:
            u = ((x - a[:, 0]) * (c[:, 1] - a[:, 1]) - (y - a[:, 1]) * (c[:, 0] - a[:, 0])) / d
            w = ((b[:, 0] - a[:, 0]) * (y - a[:, 1]) - (b[:, 1] - a[:, 1]) * (x - a[:, 0])) / d
            k = (u >= 0) & (w >= 0) & (u + w <= 1)
            z = np.sort(a[k, 2] + u[k] * (b[k, 2] - a[k, 2]) + w[k] * (c[k, 2] - a[k, 2]))
            for lo, hi in zip(z[::2], z[1::2]):
                pts += [(x, y, q) for q in g[(g > lo) & (g < hi)]]
    return np.array(pts)


M = fill(.16)


def rot(f, s):
    """J2000 → 核に固定した座標（f: 切り離しの時の自転の角度）"""
    X = N * np.cos(f + W * s) + Q * np.sin(f + W * s)
    return np.array([X, np.cross(Z, X), Z])


def fly(r, v, f, s0, s1, dense=False):
    def g(s, y):
        m = rot(f, s)
        d = M - m @ y[:3]
        r2 = (d * d).sum(1) + 1e-4
        return np.r_[y[3:], m.T @ (GM / len(M) * (d / r2[:, None] ** 1.5).sum(0))]
    return solve_ivp(g, (s0, s1), np.r_[r, v], rtol=1e-8, atol=1e-10, method="DOP853", dense_output=dense)


def shoot(a, b, f, s0, s1, v=None):
    """固定した座標の点 a から b へ、s0 から s1 で着く初めの速さ（J2000）"""
    r, X = rot(f, s0).T @ a, rot(f, s1).T @ b
    v = (X - r) / (s1 - s0) if v is None else v
    h = 1e-2 / (s1 - s0)
    for _ in range(12):
        y = fly(r, v, f, s0, s1).y[:3, -1]
        e = y - X
        if np.linalg.norm(e) < 1e-6:
            return v
        J = np.array([(fly(r, v + k, f, s0, s1).y[:3, -1] - y) / h for k in np.eye(3) * h]).T
        v = v - np.linalg.solve(J, e)
    return None


def fixed(y, f, s):
    m = rot(f, s)
    p = m @ y[:3]
    return p, m @ y[3:] - np.cross([0, 0, W], p)


def surf(lat, lon):
    la, lo = np.radians(lat), np.radians(lon)
    d = np.array([np.cos(la) * np.cos(lo), np.cos(la) * np.sin(lo), np.sin(la)])
    h, E1, E2 = np.cross(d, C - A), B - A, C - A
    q = (E1 * h).sum(1)
    q[np.abs(q) < 1e-15] = 1e-15
    u, k = -(A * h).sum(1) / q, np.cross(-A, E1)
    w, t = (k @ d) / q, (E2 * k).sum(1) / q
    return d * t[(u >= 0) & (w >= 0) & (u + w <= 1) & (t > 0)].max()


def lift(p, m):
    """表面から m メートルの所へ"""
    for _ in range(4):
        h, n = near(TRI, p)
        p = p + n * (m / 1000 - h)
    return p


def clear(a, v, f, s0, s1):
    """途中の表面からの高さの最小 m（両端の近くを除く）"""
    o = fly(rot(f, s0).T @ a, v, f, s0, s1, True).sol
    return min(near(TRI, fixed(o(s), f, s)[0])[0] for s in np.linspace(s0, s1, 11)[1:-1]) * 1000


def descent(p1):
    """切り離しの速さが公表値になる自転の角度"""
    prev, out = None, []
    v = None
    for deg in range(60, 261, 20):
        f = np.radians(deg)
        v = shoot(rot(f, 0) @ R0, p1, f, 0, TD1, v)
        g = np.linalg.norm(v - VR) * 1000 - SEP
        if prev and prev[1] * g < 0:
            (fa, ga, va), fb, gb = prev, f, g
            for _ in range(7):
                fc = fa - ga * (fb - fa) / (gb - ga)
                vc = shoot(rot(fc, 0) @ R0, p1, fc, 0, TD1, va)
                gc = np.linalg.norm(vc - VR) * 1000 - SEP
                if abs(gc) < 1e-5:
                    break
                if gc * ga > 0:
                    fa, ga, va = fc, gc, vc
                else:
                    fb, gb = fc, gc
            p, u = fixed(fly(R0, vc, fc, 0, TD1).y[:, -1], fc, TD1)
            up = near(TRI, p)[1]
            out.append((fc, vc, np.linalg.norm(u) * 1000, np.degrees(np.arccos(-(u @ up) / np.linalg.norm(u)))))
        prev = (f, g, v)
    return out


def spin_table(f):
    """アプリの自転の式（2016-09-30 に合わせた W と 12.055 時間の周期）へ足す角度。公表されている周期の移り変わりを積分し、
    着陸の日の角度（f）と 2016-09-30 の角度の両方に合うよう、残りを間に配る"""
    per = lambda t: np.interp(t, [5417, 5617, 5700, 5875], [12.4041, 12.4304, 12.305, 12.055])
    T0, T1 = 5116.0, 6117.0
    t = np.arange(T0, T1 + .05, .1)
    r = 360 * 24 / per(t) - 360 / .50228583
    c = np.concatenate([[0], np.cumsum((r[1:] + r[:-1]) / 2 * np.diff(t))])
    c -= c[-1]
    want = np.degrees(f) - 95.566 - 360 * (RELEASE / .50228583 % 1)
    miss = (want - np.interp(RELEASE, t, c) + 180) % 360 - 180
    print("自転: 公表の周期だけでは着陸の日に %.0f 度ずれる分を、着陸から 2016-09-30 までの間に配る" % miss)
    c += miss * np.clip((T1 - t) / (T1 - RELEASE), 0, 1)
    k = np.arange(T0, T1, 10.0)
    return T0, np.append(np.interp(k, t, c), [0.0])


def bounce(f, p1, end, la, lo):
    h = lift(surf(la, lo), 1.0)
    d = h - end
    p2 = lift(end + d / np.linalg.norm(d) * .03, .5)
    a, b = shoot(p1, h, f, TD1, HIT), shoot(h, p2, f, HIT, TD2)
    if a is None or b is None:
        return None
    i = fixed(fly(rot(f, TD1).T @ p1, a, f, TD1, HIT).y[:, -1], f, HIT)[1] * 1000
    o = fixed(np.r_[rot(f, HIT).T @ h, b], f, HIT)[1] * 1000
    up = fixed(np.r_[rot(f, TD1).T @ p1, a], f, TD1)[1] * 1000
    k = np.linalg.norm(o) / np.linalg.norm(i)
    low = min(clear(p1, a, f, TD1, HIT), clear(h, b, f, HIT, TD2))
    # 速さは当たって増えない。地面に潜らない。接地の後の速さは公表の 0.33〜0.38 m/s に近い
    cost = np.linalg.norm(o - i) + 3 * max(0, k - .95) + 3 * abs(np.linalg.norm(up) - .35) + max(0, 2 - low) * .1
    print("  候補 %d %d: 費用 %.2f 接地後 %.2f 衝突 %.2f→%.2f 高さ %.0f m" % (la, lo, cost, np.linalg.norm(up), np.linalg.norm(i), np.linalg.norm(o), low), flush=True)
    return cost, la, lo, h, p2, a, b, np.linalg.norm(up), np.linalg.norm(i), np.linalg.norm(o), low


def main():
    p1 = lift(surf(15, 335), .45)
    end = lift(np.array([2.4491, -.0703, -.3554]), .5)
    sol = min(descent(p1), key=lambda o: o[3])      # もう 1 つの解は、面の裏側から当たる
    f, v0 = sol[:2]
    print("切り離しの角度 %.2f 度、接地 %.3f m/s、面の法線から %.0f 度" % (np.degrees(f) % 360, sol[2], sol[3]))
    # 16:20 に当たった場所: 縁の候補のうち、地面に潜らず、当たる前後の速さの変わり方がいちばん小さい所（推定）
    with multiprocessing.get_context("fork").Pool(4) as pool:
        got = [g for g in pool.starmap(bounce, [(f, p1, end, la, lo) for la in (6, 2, -2, -6) for lo in (342, 346, 350, 354)]) if g]
    best = min(got, key=lambda g: g[0])
    _, la, lo, h, p2, a, b, u0, u1, u2, low = best
    print("衝突の場所 緯度 %d 経度 %d: 接地の後 %.3f、衝突の前 %.3f → 後 %.3f m/s、途中の高さ最小 %.1f m" % (la, lo, u0, u1, u2, low))
    c = shoot(p2, end, f, TD2, END)
    rows = []
    for (s0, s1, r, v, n) in ((0, TD1, R0, v0, 46), (TD1, HIT, rot(f, TD1).T @ p1, a, 16), (HIT, TD2, rot(f, HIT).T @ h, b, 22), (TD2, END, rot(f, TD2).T @ p2, c, 6)):
        o = fly(r, v, f, s0, s1, True).sol
        rows += [(s, *fixed(o(s), f, s)) for s in np.linspace(s0, s1, n)]
    print("2 回目の接地の前 %.3f m/s、後 %.3f m/s、最後の小さい跳ね %.1f m" % (np.linalg.norm(rows[-7][2]) * 1000, np.linalg.norm(rows[-6][2]) * 1000, np.linalg.norm(p2 - end) * 1000))
    T0, spin = spin_table(f)
    with open(os.path.join(HERE, "..", "src", "philae_path.h"), "w") as o:
        o.write("// tools/philae_path.py が、公表されている値から計算する。手で直さない\n#pragma once\n"
                "// フィラエの道: 切り離し（2014-11-12 08:35:00 UTC）からの秒、核に固定した座標の位置 km、速さ m/s\n"
                "struct PhilaePt { double s, p[3]; float v[3]; };\nstatic const PhilaePt PHILAE_PATH[] = {\n")
        for s, p, v in rows:
            o.write("    {%.1f, {%.5f, %.5f, %.5f}, {%.4ff, %.4ff, %.4ff}},\n" % (s, *p, *(v * 1000)))
        o.write("};\n// 最初の接地点と最後の場所の面の向き（外向き。核に固定した座標）\n")
        for k, p in (("PHILAE_N1", p1), ("PHILAE_NE", end)):
            o.write("static const double %s[3] = {%.4f, %.4f, %.4f};\n" % (k, *near(TRI, p)[1]))
        o.write("// 彗星の自転: 一定の周期の式へ足す角度 度（J2000 からの日数 T0 から 10 日ごと。最後は 2016-09-30 で 0）\n")
        o.write("static const double CG_SPIN_T0 = %.1f, CG_SPIN_STEP = 10.0;\nstatic const float CG_SPIN[] = {" % T0)
        o.write(", ".join(("\n    " if i % 10 == 0 else "") + "%.2ff" % v for i, v in enumerate(spin)) + "};\n")


if __name__ == "__main__":
    main()
