#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""冥王星の軌道要素を JPL Horizons に合わせる（src/solar_data.h の冥王星の要素と RATES を出力する）。

惑星と同じ形（J2000 の軌道要素と 1 世紀あたりの変化率、src/app/bodies.h の ElementsPos）に、平均経度の T²・T³ の項を足す
（海王星との 3:2 の共鳴で、冥王星の平均経度は 約 2 万年の周期で揺れる。直線の変化率だけでは紀元前 2900 年で 10° 残る）。
Horizons の冥王星系の重心（ID 9）の太陽中心の位置（黄道座標 J2000）に、太陽から見た方向で最小二乗で合わせる:
紀元前 2900 年〜西暦 2900 年の 400 点と、今の時代を悪くしないよう 1800〜2200 年の 201 点（重み 10）。
最後に、それぞれの範囲での最大の差を出す。

使い方: python3 tools/fit_pluto.py [Horizons の応答を保存するディレクトリ]
"""
import hashlib
import json
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fit_small_bodies as F  # noqa: E402

J2000 = 2451545.0
# JPL "Approximate Positions of the Planets" の以前の版の値（1800〜2050 年向け）。合わせる時の初めの値
P0 = [39.48211675, 0.24882730, 17.14001206, 238.92903833, 224.06891629, 110.30393684,
      -0.00031596, 0.00005170, 0.00004818, 145.20780515, -0.04062942, -0.01183482, 0.0, 0.0]
STEPS = [1e-7, 1e-8, 1e-6, 1e-5, 1e-5, 1e-5, 1e-5, 1e-6, 1e-4, 1e-3, 1e-3, 1e-3, 1e-4, 1e-6]
NEAR_WEIGHT = 10.0


def samples(work, y0, y1, n):
    jds = [J2000 + ((y0 - 2000) + (y1 - y0) * k / (n - 1)) * 365.25 for k in range(n)]
    out = []
    for k in range(0, n, 50):
        tl = " ".join("'%.4f'" % j for j in jds[k:k + 50])
        path = os.path.join(work, hashlib.sha1(tl.encode()).hexdigest() + ".json") if work else None
        if path and os.path.exists(path):
            rows = json.load(open(path))
        else:
            rows = F.horizons("9", TLIST=tl, TLIST_TYPE="JD", EPHEM_TYPE="VECTORS", VEC_TABLE="1", TIME_TYPE="TDB")
            if path:
                json.dump(rows, open(path, "w"))
        out += [(float(r[0]) - J2000, np.array([float(x) for x in r[2:5]])) for r in rows]
    return out


def pos(p, t):
    T = t / 36525.0
    q = list(p[:12])
    q[3] += p[12] * T * T + p[13] * T ** 3
    return np.array(F.position(q, t))


def main():
    work = sys.argv[1] if len(sys.argv) > 1 else None
    if work:
        os.makedirs(work, exist_ok=True)
    long_ = samples(work, -2900, 2900, 400)
    near = samples(work, 1800, 2200, 201)
    S = [(t, r, 1.0) for t, r in long_] + [(t, r, NEAR_WEIGHT) for t, r in near]

    def res(p):
        return np.concatenate([w * (pos(p, t) - r) / np.linalg.norm(r) for t, r, w in S])

    p = np.array(P0)
    lam, r = 1e-3, res(p)
    cost = r @ r
    for _ in range(300):   # レーベンバーグ・マーカート法（数値微分）
        J = np.array([(res(p + np.eye(len(p))[k] * STEPS[k]) - r) / STEPS[k] for k in range(len(p))]).T
        A, g, rel = J.T @ J, J.T @ r, 0.0
        while lam < 1e12:
            dp = np.linalg.solve(A + lam * np.diag(np.diag(A)), -g)
            rq = res(p + dp)
            cq = rq @ rq
            if cq < cost:
                rel = (cost - cq) / cost
                p, r, cost, lam = p + dp, rq, cq, lam * 0.3
                break
            lam *= 10
        if rel < 1e-12:
            break

    def worst(ss, y0=-1e9, y1=1e9):
        return max(math.degrees(math.acos(min(1.0, pos(p, t) @ rr / np.linalg.norm(pos(p, t)) / np.linalg.norm(rr))))
                   for t, rr in ss if y0 <= 2000 + t / 365.25 <= y1)
    print("// tools/fit_pluto.py の出力: a [AU], e, i, L, ϖ, Ω [deg] / 変化率 /世紀と平均経度の T²・T³ の項")
    print("// 紀元前 2900 年〜西暦 2900 年で最大 %.2f°、1800〜2200 年で %.0f″、1950〜2100 年で %.0f″"
          % (worst(long_), worst(near) * 3600, worst(near, 1950, 2100) * 3600))
    print("    " + ", ".join("%.10g" % x for x in p[:6]))
    print('    {"Pluto", ' + ", ".join("%.10g" % x for x in p[6:]) + "},")


if __name__ == "__main__":
    main()
