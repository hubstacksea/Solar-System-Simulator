#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""はやぶさ2 の再突入カプセルの道（2020-12-05）を、公表されている値から計算し、src/hayabusa2_capsule_path.h に書く。

公表値: 17:27:39.5 UTC に高さ 200 km、空気に対して 11.58 km/s・-12.0°、遠くでの速さ 4.35 km/s（J-STAGE tastj 19/4、arXiv:2611.16291）、
  200 km から 71.5 秒後に 56.0 km・10.2 km/s、83.1 秒後に 45.9 km・7.0 km/s（加熱と減速の最大。J-STAGE tjsass 67/6）、
  高さ 57 km でクーパーピディのほぼ真上（西へ 1 km 以内）、方位 321° から来る（arXiv:2111.02235）、高さ 約 10 km で開傘、
  17:32 ビーコン受信、17:54 着地（JAXA 2020-12-06 の会見資料）
推定: 抵抗の係数（上の高さと速さに合わせて解く）、傘で降りる速さ（着地の時刻に合わせる）、風（無し）。着地点の正確な座標は公表されていない
"""
import math
import os

import numpy as np
from scipy.integrate import solve_ivp
from scipy.optimize import least_squares

HERE = os.path.dirname(os.path.abspath(__file__))
D = math.pi / 180
MU, A, F, W = 398600.4418, 6378.137, 1 / 298.257223563, 7.292115e-5
ENTRY = 11 * 3600 + 57 * 60 + 39.5          # 分離 05:30:00 UTC からの秒
LAND = 12 * 3600 + 24 * 60.0
PEDY = (-29.011, 134.755)
MASS, AREA = 16.0, math.pi * .2 ** 2
H = np.array([0, 5, 10, 15, 20, 30, 40, 50, 60, 70, 75, 80, 85, 90, 95, 100, 110, 120, 150, 200.])
RHO = np.array([1.225, .736, .4135, .1948, .0889, .0184, 4.0e-3, 1.03e-3, 3.1e-4, 8.28e-5, 3.99e-5, 1.85e-5, 8.22e-6, 3.42e-6, 1.39e-6, 5.6e-7,
                9.7e-8, 2.2e-8, 2.1e-9, 2.5e-10])


def rho(h):
    return math.exp(np.interp(h, H, np.log(RHO)))


def pos(la, lo, h):
    s, c = math.sin(la * D), math.cos(la * D)
    n = A / math.sqrt(1 - F * (2 - F) * s * s)
    return np.array([(n + h) * c * math.cos(lo * D), (n + h) * c * math.sin(lo * D), (n * (1 - F) ** 2 + h) * s])


def geo(p):
    lo, r = math.atan2(p[1], p[0]), math.hypot(p[0], p[1])
    la = math.atan2(p[2], r * (1 - F) ** 2)
    for _ in range(5):
        n = A / math.sqrt(1 - F * (2 - F) * math.sin(la) ** 2)
        h = r / math.cos(la) - n
        la = math.atan2(p[2], r * (1 - F * (2 - F) * n / (n + h)))
    return la / D, lo / D, r / math.cos(la) - A / math.sqrt(1 - F * (2 - F) * math.sin(la) ** 2)


def enu(la, lo):
    sa, ca, so, co = math.sin(la * D), math.cos(la * D), math.sin(lo * D), math.cos(lo * D)
    return np.array([-so, co, 0]), np.array([-sa * co, -sa * so, ca]), np.array([ca * co, ca * so, sa])


OM = np.array([0, 0, W])


def fly(la, lo, az, cd, stop=10.0):
    """地球に固定した座標で、200 km から高さ stop まで"""
    e, n, u = enu(la, lo)
    v = 11.58 * (math.cos(12 * D) * (e * math.sin(az * D) + n * math.cos(az * D)) - u * math.sin(12 * D))

    def f(t, y):
        p, v = y[:3], y[3:]
        r, s = np.linalg.norm(p), np.linalg.norm(v)
        m = s * 1000 / 300
        c = cd if m > 3 else cd * .85 if m < .8 else cd * 1.05     # 遅くなってからの抵抗は目安
        a = -MU * p / r ** 3 - 2 * np.cross(OM, v) - np.cross(OM, np.cross(OM, p)) - v * (rho(geo(p)[2]) * s * 1000 * c * AREA / MASS / 2)
        return np.r_[v, a]

    ev = lambda t, y: geo(y[:3])[2] - stop
    ev.terminal = True
    return solve_ivp(f, (0, 900), np.r_[pos(la, lo, 200), v], events=ev, rtol=1e-9, atol=1e-8, max_step=.5, dense_output=True)


def at(s, t):
    y = s.sol(t)
    la, lo, h = geo(y[:3])
    e, n, _ = enu(la, lo)
    return la, lo, h, np.linalg.norm(y[3:]), math.degrees(math.atan2(y[3:] @ e, y[3:] @ n)) % 360


def miss(x):
    s = fly(*x, stop=40)
    hh = [geo(y[:3])[2] for y in s.y.T]
    la, lo, h, v, az = at(s, np.interp(-57, -np.array(hh), s.t))
    a, b = at(s, 71.5), at(s, 83.1)
    return [(la - PEDY[0]) * 111, (lo - (PEDY[1] - .005)) * 97, (az - 141) * 5, (a[2] - 56.0) * .3, (a[3] - 10.2) * 2, (b[2] - 45.9) * .3, (b[3] - 7.0) * 2]


def main():
    x = least_squares(miss, [-26.0, 132.2, 141, 1.1], diff_step=1e-4, x_scale=[1, 1, 1, .1]).x
    s = fly(*x)
    chute = s.t[-1]
    print("entry lat %.3f lon %.3f az %.1f, Cd %.2f, chute %.1f s after 200 km" % (*x, chute))
    for t in (59, 71.5, 83.1, 112):
        print("  %5.1f s: %.2f %.2f h %.1f km v %.2f km/s az %.1f" % ((t,) + at(s, t)))
    # 遠くでの速さと向き（J2000 の赤経・赤緯に近い値。歳差は 0.3° ほど）
    jd = 7643.5 + 17.460972 / 24   # 2020-12-05 17:27:39.5 UTC の J2000 からの日数（2020-12-05 00:00 = 7643.5）
    th = (280.46061837 + 360.98564736629 * jd) * D
    y = s.y[:, 0]
    rot = np.array([[math.cos(th), -math.sin(th), 0], [math.sin(th), math.cos(th), 0], [0, 0, 1]])
    r, v = rot @ y[:3], rot @ (y[3:] + np.cross(OM, y[:3]))
    en = v @ v / 2 - MU / np.linalg.norm(r)
    back = solve_ivp(lambda t, q: np.r_[q[3:], -MU * q[:3] / np.linalg.norm(q[:3]) ** 3], (0, -40 * 86400), np.r_[r, v], rtol=1e-10, atol=1e-6).y[3:, -1]
    print("  v inf %.3f km/s, RA %.1f Dec %.1f (published 4.35, 177.1, -55.3)" % (math.sqrt(2 * en), math.degrees(math.atan2(back[1], back[0])) % 360, math.degrees(math.asin(back[2] / np.linalg.norm(back)))))
    # 傘: 開いてから着地まで。地面の高さは約 0.1 km
    la, lo, h, vv, az = at(s, chute)
    rows = [(ENTRY + t,) + at(s, t)[:3] for t in list(np.arange(0, 50, 5)) + list(np.arange(50, chute, 1.0)) + [chute]]
    need = LAND - ENTRY - chute

    def drop(k):
        out, t, hh, vz, vx, x = [], 0., h, vv * 1000, vv * 0, 0.
        # 開いた直後: 落ちる速さ（ほぼ真下）から、傘のつり合いの速さ k/√密度 へ
        while hh > .1:
            vt = k / math.sqrt(rho(hh) / 1.225)
            vz += (9.8 - 9.8 * (vz / vt) ** 2) * .05 if vz > vt * 1.02 else 0
            vz = max(vz, vt) if vz > vt * 1.02 else vt
            hh -= vz * .05 / 1000
            t += .05
            out.append((t, hh))
        return out

    lo_k, hi_k = 2., 20.
    for _ in range(40):
        k = (lo_k + hi_k) / 2
        if drop(k)[-1][0] > need:
            lo_k = k
        else:
            hi_k = k
    o = drop(k)
    print("  at chute %.1f m/s, touchdown %.1f m/s, landing %.3f %.3f" % (vv * 1000, k, la, lo))
    for t, hh in o[::40] if len(o) < 4000 else [q for i, q in enumerate(o) if (q[0] < 20 and i % 20 == 19) or i % 1200 == 1199] + [o[-1]]:
        rows.append((ENTRY + chute + t, la, lo, hh))
    e, n, u = enu(x[0], x[1])
    with open(os.path.join(HERE, "../src/hayabusa2_capsule_path.h"), "w") as f:
        f.write("// tools/hayabusa2_capsule_path.py が書いたもの。はやぶさ2 のカプセル: 分離 2020-12-05 05:30:00 UTC からの秒, 北緯（測地）, 東経, 高さ km\n#pragma once\n")
        f.write("static const double H2C_ENTRY = %.1f, H2C_CHUTE = %.2f, H2C_LAND = %.1f;   // 高さ 200 km、開傘、着地\n" % (ENTRY, ENTRY + chute, LAND))
        f.write("static const double H2C_V[3] = {%.6f, %.6f, %.6f};   // 200 km での、回る地球に対する速さ km/s（東・北・上）\n" % (y[3:] @ e, y[3:] @ n, y[3:] @ u))
        f.write("static const double H2C_PATH[][4] = {\n" + "".join("    {%.2f, %.5f, %.5f, %.4f},\n" % r for r in rows) + "};\n")
    print(len(rows), "rows")


if __name__ == "__main__":
    main()
