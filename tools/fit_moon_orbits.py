#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""衛星の公転位相を JPL Horizons に合わせる（src/solar_data.h の JPL 表の phase / P などを出力する）。

軌道は JPL の平均軌道要素（https://ssd.jpl.nasa.gov/sats/elem/ の Laplace 面・傾斜角・昇交点・離心率・近点引数と、
近点と昇交点の歳差の周期）を使う。昇交点は歳差で回り（順行の衛星は逆向き）、近点引数も回る。
平均の緯度引数 L(t) = u0 + 360 t / P + c t² + A sin(2π t / T) + B cos(2π t / T)（t: J2000 からの日数、力学時）を
1980〜2070 年の 1,200 点の Horizons の位置に最小二乗で合わせる（近点引数の歳差の周期と昇交点の歳差の周期は、表の値を
もとに Horizons に合うものを選ぶ）。軌道の上の角度は L に中心差（離心率による。平均近点角
M = L − ω で 2e sin M + 5/4 e² sin 2M）を足したもの、距離は a (1 − e²) / (1 + e cos(M + 中心差))。
  - u0: J2000 での角度, P: 平均の公転周期（日）
  - c: フォボスの公転の加速（潮汐で火星に近づいていく）
  - A, B: 平均の緯度引数の周期 T の揺れ（LIBRATION。ミマスとテティスの共鳴による秤動は T = 70.56 年で、ミマスで振幅 約 44°。
    振れが大きいので 3 倍の周期の 23.52 年の項も。ミランダの 12.54 年は、ほかを合わせた後の残りの差の周期を走査して見つけたもの）
軌道面（傾斜角・昇交点と、昇交点の歳差の速さ）は、Horizons の位置の基準面からの緯度に i sin(λ − Ω0 − Ω' t) を、表の周期の
±30% の速さを細かく走査して合わせたものと表の値のうち、最後の差の小さい方を使う（90 年で軌道面が何十周も回るので、表の
3 けたの周期では軌道面の向きが大きくずれる。ミマスで軌道面から 2.6°、フォボスで 2.2°）。近点引数の歳差の速さも、
公転の方向の残りの差を表の周期の ±50% で細かく走査して、離心率の項の振幅が最大になる速さを候補に加える（候補の間を詰めるだけ
では、半年で回るミマスの近点の狭い谷を見落とし、離心率が 0.02 でなく 0.0007 になっていた）。
最後に、位置の向きの差（軌道面からのずれも含む）の最大を出す。numpy が要る。

使い方: python3 tools/fit_moon_orbits.py [Horizons の応答を保存するディレクトリ]
"""
import hashlib
import json
import math
import os
import re
import sys
import urllib.parse
import urllib.request

import numpy as np

D = math.radians
UA = "SolarSystemVoyager-orbit-fit/1.0 (https://github.com/hubstacksea/Solar-System-Simulator)"

# 名前, Horizons ID, 母天体 ID, 傾斜角, 昇交点, 基準面の極 RA/Dec（None: 母天体の赤道面）, 周期の目安（日）
MOONS = [
    ("Phobos", 401, 499, 1.1, 169.2, (317.7, 52.9), 0.31891),
    ("Deimos", 402, 499, 1.8, 54.3, (316.6, 53.5), 1.26244),
    ("Io", 501, 599, 0.0, 0.0, (268.1, 64.5), 1.769138),
    ("Europa", 502, 599, 0.5, 184.0, (268.1, 64.5), 3.551181),
    ("Ganymede", 503, 599, 0.2, 58.5, (268.2, 64.6), 7.154553),
    ("Callisto", 504, 599, 0.3, 309.1, (268.7, 64.8), 16.689018),
    ("Mimas", 601, 699, 1.6, 66.2, (40.6, 83.5), 0.942422),
    ("Enceladus", 602, 699, 0.0, 0.0, (40.6, 83.5), 1.370218),
    ("Tethys", 603, 699, 1.1, 273.0, (40.6, 83.5), 1.887802),
    ("Dione", 604, 699, 0.0, 0.0, (40.6, 83.5), 2.736915),
    ("Rhea", 605, 699, 0.3, 133.7, (40.6, 83.5), 4.517503),
    ("Titan", 606, 699, 0.3, 78.6, (36.4, 84.0), 15.945),
    ("Iapetus", 608, 699, 7.6, 86.5, (288.7, 78.9), 79.3215),
    # 天王星は逆行自転なので、衛星の公転の向きに合わせて IAU の北極と反対側の極を基準にする
    ("Miranda", 705, 799, 4.4, 100.9, (77.31, 15.18), 1.413479),
    ("Ariel", 701, 799, 0.0, 0.0, (77.31, 15.18), 2.520379),
    ("Umbriel", 702, 799, 0.1, 174.8, (77.31, 15.18), 4.144177),
    ("Titania", 703, 799, 0.1, 29.5, (77.31, 15.18), 8.705872),
    ("Oberon", 704, 799, 0.1, 76.8, (77.31, 15.18), 13.463239),
    ("Triton", 801, 899, 156.82, 177.7, None, 5.876854),
    ("Charon", 901, 999, 0.0, 0.0, None, 6.387230),
]
# JPL の平均軌道要素の、離心率・近点引数 ω [deg]・近点引数の歳差の周期 [年]・昇交点の歳差の周期 [年]（0: なし）
ELEM = {"Phobos": (0.015, 216.3, 1.1, 2.3), "Deimos": (0.000, 0.0, 0, 56.2), "Io": (0.004, 49.1, 1.333, 0),
        "Europa": (0.009, 45.0, 1.394, 30.202), "Ganymede": (0.001, 198.3, 68.301, 137.812),
        "Callisto": (0.007, 43.8, 277.921, 577.264), "Mimas": (0.020, 160.4, 0.493, 0.986),
        "Enceladus": (0.005, 119.5, 2.916, 0), "Tethys": (0.001, 335.3, 0.005, 4.982), "Dione": (0.002, 116.0, 11.698, 0),
        "Rhea": (0.001, 44.3, 33.939, 35.775), "Titan": (0.029, 78.3, 346.680, 687.370),
        "Iapetus": (0.028, 254.5, 1662.900, 3130.302), "Miranda": (0.001, 154.8, 8.939, 17.787),
        "Ariel": (0.001, 9.6, 28.901, 0), "Umbriel": (0.004, 183.4, 64.126, 129.945),
        "Titania": (0.002, 184.0, 579.928, 1644.649), "Oberon": (0.002, 132.2, 158.604, 192.798),
        "Triton": (0.000, 0.0, 0, 675.2), "Charon": (0.000, 0.0, 0, 0)}
ACCEL = {"Phobos"}   # 公転が加速していく衛星（2 次の項を合わせる）
# 軌道長半径 km（src/solar_data.h の ORBITS と同じ）
A_KM = {"Phobos": 9375, "Deimos": 23457, "Io": 421800, "Europa": 671100, "Ganymede": 1070400, "Callisto": 1882700,
        "Mimas": 186000, "Enceladus": 238400, "Tethys": 295000, "Dione": 377700, "Rhea": 527200, "Titan": 1221900,
        "Iapetus": 3561700, "Miranda": 129846, "Ariel": 190929, "Umbriel": 265986, "Titania": 436298, "Oberon": 583511,
        "Triton": 354800, "Charon": 19600}


def m_a(name):
    return A_KM[name]


# 母天体の自転軸（solar_data.h と同じ IAU の値）
PLANET_POLE = {899: (299.36, 43.46), 999: (132.99, -6.16)}
LIBRATION = {"Mimas": [70.56, 70.56 / 3], "Tethys": [70.56], "Miranda": [12.543]}   # 周期 [年]

J2000 = 2451545.0
# 1980〜2070 年の 1,200 点。間が一定だと、速く回る項（近点の歳差など）が点の上だけで合ってしまうので、54.79 日ごとの 2 組を
# ずらして重ね、間を不規則にする
SAMPLES = sorted([2444239.5 + k * 54.79 for k in range(600)] + [2444239.5 + 23.17 + k * 54.79 + 0.131 * (k % 11) for k in range(600)])
# 確かめ用の別の 300 点（合わせた点の上だけで合っていないか）
VALID = [2444239.5 + 7.7 + k * 109.3 + 0.29 * (k % 13) for k in range(300)]


def equ(ra, dec):
    return (math.cos(D(dec)) * math.cos(D(ra)), math.cos(D(dec)) * math.sin(D(ra)), math.sin(D(dec)))


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def norm(a):
    l = math.sqrt(sum(x * x for x in a))
    return tuple(x / l for x in a)


def lin(*terms):
    return tuple(sum(k * v[i] for k, v in terms) for i in range(3))


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def node_rate(m, period_yr):
    """昇交点の動き [deg/日]。順行の衛星は逆向き、逆行の衛星は順向きに回る（扁平な母天体の重力による歳差）"""
    return -math.copysign(360.0 / (period_yr * 365.25), math.cos(D(m[3]))) if period_yr else 0.0


def basis(m, t=0.0, dnode=0.0):
    """solar_data.h / src/app/bodies.h と同じ軌道面の基底 (oN, oQ)。ICRF 赤道座標。t: J2000 からの日数、dnode: 昇交点の動き [deg/日]"""
    _, _, parent, inc, node, pole, _ = m
    node = node + dnode * t
    ref = equ(*(pole if pole else PLANET_POLE[parent]))
    e1 = norm(cross((0, 0, 1), ref))
    e2 = cross(ref, e1)
    n = lin((math.cos(D(node)), e1), (math.sin(D(node)), e2))
    q = lin((math.cos(D(inc)), cross(ref, n)), (math.sin(D(inc)), ref))
    return n, q


def horizons(code, center, jds, work=None):
    if len(jds) > 50:
        return sum((horizons(code, center, jds[k:k + 50], work) for k in range(0, len(jds), 50)), [])
    q = urllib.parse.urlencode({
        "format": "json", "COMMAND": "'%d'" % code, "CENTER": "'500@%d'" % center, "EPHEM_TYPE": "VECTORS",
        "TLIST": " ".join("'%s'" % j for j in jds), "REF_PLANE": "FRAME", "REF_SYSTEM": "ICRF",
        "OUT_UNITS": "KM-S", "VEC_TABLE": "1", "CSV_FORMAT": "YES", "OBJ_DATA": "NO"})
    url = "https://ssd.jpl.nasa.gov/api/horizons.api?" + q
    path = os.path.join(work, hashlib.sha1(url.encode()).hexdigest() + ".json") if work else None
    if path and os.path.exists(path):
        res = json.load(open(path))["result"]
    else:
        data = urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": UA}), timeout=120).read()
        if path:
            with open(path, "wb") as f:
                f.write(data)
        res = json.loads(data)["result"]
    body = re.search(r"\$\$SOE\s*(.*?)\$\$EOE", res, re.S).group(1)
    out = []
    for line in body.strip().splitlines():
        f = [x.strip() for x in line.split(",")]
        out.append((float(f[2]), float(f[3]), float(f[4])))
    return out


def solve(rows, ys):
    """最小二乗（正規方程式をガウスの消去法で解く）"""
    n = len(rows[0])
    a = [[sum(r[i] * r[j] for r in rows) for j in range(n)] + [sum(r[i] * y for r, y in zip(rows, ys))] for i in range(n)]
    for i in range(n):
        piv = max(range(i, n), key=lambda k: abs(a[k][i]))
        a[i], a[piv] = a[piv], a[i]
        for k in range(n):
            if k != i:
                f = a[k][i] / a[i][i]
                a[k] = [x - f * y for x, y in zip(a[k], a[i])]
    return [a[i][n] / a[i][i] for i in range(n)]


def center_eq(e, M):
    """中心差 [deg]（平均近点角 M [deg]）"""
    return math.degrees(2 * e * math.sin(D(M)) + 1.25 * e * e * math.sin(2 * D(M)))


def mean_lat(m, c, t):
    """平均の緯度引数 L [deg]。c = (u0, 1 日の角度, 加速, 揺れの A, B, 次の揺れの A, B, ...)"""
    L = c[0] + c[1] * t + c[2] * t * t
    for k, T in enumerate(LIBRATION.get(m[0], [])):
        x = 2 * math.pi * t / (T * 365.25)
        L += c[3 + 2 * k] * math.sin(x) + c[4 + 2 * k] * math.cos(x)
    return L


def model(m, f, t):
    """合わせた値 f での、t（J2000 からの日数、力学時）の位置の向きと、距離の軌道長半径に対する比"""
    L = mean_lat(m, f["c"], t)
    M = L - (f["w0"] + f["dw"] * t)
    u = L + center_eq(f["e"], M)
    n, q = basis(m, t, f["dnode"])
    d = lin((math.cos(D(u)), n), (math.sin(D(u)), q))
    nu = D(u - (f["w0"] + f["dw"] * t))
    return d, (1 - f["e"] ** 2) / (1 + f["e"] * math.cos(nu))


def worst_of(m, f, jds, pos):
    worst, wr = 0.0, 0.0
    for jd, r in zip(jds, pos):
        d, k = model(m, f, jd - J2000)
        rr = math.sqrt(dot(r, r))
        worst = max(worst, math.degrees(math.acos(max(-1.0, min(1.0, dot(d, r) / rr)))))
        wr = max(wr, abs(rr - A_KM[m[0]] * k))
    return worst, wr


def fit_one(m, pos, dnode, dw):
    """昇交点の動き dnode と近点引数の動き dw（None: 円軌道）[deg/日] を決めた時の、最小二乗の値"""
    name, _, _, _, _, _, p0 = m
    libs, acc = LIBRATION.get(name, []), name in ACCEL
    us = []
    for jd, r in zip(SAMPLES, pos):
        t = jd - J2000
        n, q = basis(m, t, dnode)
        us.append(math.degrees(math.atan2(dot(r, q), dot(r, n))))
    c = None
    for it in range(4 if dw is not None else 1):   # 離心率の項は L から求めるので繰り返す
        rows, ys = [], []
        for jd, u in zip(SAMPLES, us):
            t = jd - J2000
            pred = (360.0 / p0 - dnode) * t   # 昇交点から測るので、昇交点が逆に回る分だけ速く進む
            ys.append(pred + (u - pred + 180) % 360 - 180)   # 目安の周期で展開した連続な角度
            row = [1.0, t] + ([t * t] if acc else [])
            for T in libs:
                x = 2 * math.pi * t / (T * 365.25)
                row += [math.sin(x), math.cos(x)]
            if c is not None:
                Lp = D(mean_lat(m, c, t) - dw * t)
                row += [math.sin(Lp), math.cos(Lp)]
            rows.append(row)
        sol = solve(rows, ys)
        k = 2
        c = [sol[0], sol[1], sol[k] if acc else 0.0]
        k += 1 if acc else 0
        c += sol[k:k + 2 * len(libs)] if libs else [0.0, 0.0]
        k += 2 * len(libs)
        X, Y = (sol[k], sol[k + 1]) if len(sol) > k else (0.0, 0.0)
    e = math.hypot(X, Y) * D(1) / 2   # 係数 [deg] = 2e [rad]
    f = {"c": c, "e": e, "w0": math.degrees(math.atan2(-Y, X)) % 360, "dw": dw or 0.0, "dnode": dnode}
    f["worst"], f["wr"] = worst_of(m, f, SAMPLES, pos)
    return f


def fit_plane(m, pos):
    """基準面からの緯度に i sin(λ − Ω0 − Ω' t) を合わせた (傾斜角, J2000 の昇交点, 昇交点の動き [deg/日])"""
    _, _, parent, _, _, pole, _ = m
    t = np.array([jd - J2000 for jd in SAMPLES])
    ref = np.array(equ(*(pole if pole else PLANET_POLE[parent])))
    e1 = np.array(norm(cross((0, 0, 1), tuple(ref))))
    e2 = np.cross(ref, e1)
    rh = np.array(pos) / np.linalg.norm(pos, axis=1)[:, None]
    beta, lam = np.degrees(np.arcsin(rh @ ref)), np.arctan2(rh @ e2, rh @ e1)
    nu0 = node_rate(m, ELEM[m[0]][3])
    best = None
    for k in range(0, 60001, 2000):   # 表の速さの ±30% を 1e-5 ずつ
        nus = nu0 * np.exp(np.linspace(-0.3, 0.3, 60001)[k:k + 2000])
        ph = lam[None, :] - np.radians(nus)[:, None] * t[None, :]
        s_, c_ = np.sin(ph), -np.cos(ph)
        ss, cc, sc = (s_ * s_).sum(1), (c_ * c_).sum(1), (s_ * c_).sum(1)
        sb, cb = (s_ * beta).sum(1), (c_ * beta).sum(1)
        det = ss * cc - sc * sc
        A, B = (cc * sb - sc * cb) / det, (ss * cb - sc * sb) / det
        res = ((beta[None, :] - A[:, None] * s_ - B[:, None] * c_) ** 2).sum(1)
        i = res.argmin()
        if best is None or res[i] < best[0]:
            best = (res[i], nus[i], A[i], B[i])
    _, nu, A, B = best
    return math.hypot(A, B), math.degrees(math.atan2(B, A)) % 360, float(nu)


def apse_scan(m, pos, dnode):
    """円軌道で合わせた残りの公転方向の差から、離心率の項の振幅が最大になる近点引数の動き [deg/日]（両方の向き）"""
    pa = ELEM[m[0]][2]
    if not pa:
        return []
    f0 = fit_one(m, pos, dnode, None)
    t = np.array([jd - J2000 for jd in SAMPLES])
    us = []
    for jd, r in zip(SAMPLES, pos):
        n, q = basis(m, jd - J2000, dnode)
        us.append(math.degrees(math.atan2(dot(r, q), dot(r, n))))
    L = np.array([mean_lat(m, f0["c"], x) for x in t])
    res = (np.array(us) - L + 180) % 360 - 180
    out = []
    w0 = 360.0 / (pa * 365.25)
    for sg in (1, -1):
        best = (0.0, None)
        grid = sg * w0 * np.exp(np.linspace(-0.5, 0.5, 200001))
        for k in range(0, len(grid), 2000):
            d = grid[k:k + 2000][:, None]
            ph = np.radians(L[None, :] - d * t[None, :])
            amp = np.hypot((np.sin(ph) * res).mean(1), (np.cos(ph) * res).mean(1))
            i = amp.argmax()
            if amp[i] > best[0]:
                best = (amp[i], float(d[i, 0]))
        out.append(best[1])
    return out


# 近点引数の歳差の周期の候補 [年]（0.25〜6,300 年。順・逆の両方の向き）
APSE_PERIODS = [10 ** (k / 20.0) for k in range(-12, 77)]


def main():
    work = sys.argv[1] if len(sys.argv) > 1 else None
    print("// tools/fit_moon_orbits.py の出力: 名前, 傾斜角 [deg], J2000 の昇交点 [deg], u0 [deg], P [日], 加速 [deg/日²], 揺れ 2 つの周期 [年]・A・B [deg], 離心率, 近点引数 ω0 [deg],")
    print("// 近点引数の歳差の周期 [年]（負: 逆向き、0: なし）, 昇交点の歳差の周期 [年]（同じ）。行末は 1980〜2070 年の合わせた 1,200 点と別の 300 点での最大の差")
    for m in MOONS:
        name = m[0]
        pos = horizons(m[1], m[2], SAMPLES, work)
        _, _, pa, pn = ELEM[name]
        best_by = {}
        planes = [(pnode, m, node_rate(m, pnode)) for pnode in sorted({0.0, pa, pn})]   # JPL の表の 2 つの周期（トリトンは
        # 近点の欄の周期が昇交点の動きと合う）と、回さない
        if pn and m[3] > 0:   # 走査して合わせた軌道面
            inc, node, nu = fit_plane(m, pos)
            planes.append(("fit", (m[0], m[1], m[2], round(inc, 4), round(node, 3), m[5], m[6]), nu))
        for pnode, mm, dnode in planes:
            best = None
            cands = [None] + [s * 360.0 / (P * 365.25) for P in APSE_PERIODS for s in (1, -1)] + apse_scan(mm, pos, dnode)
            fits = [fit_one(mm, pos, dnode, dw) for dw in cands]
            # 候補の間（周期で 12% ずつ）では、速く回る近点（ミマスは半年）が 90 年で何周もずれるので、良い 3 つのまわりを
            # 黄金分割で詰める
            for f0 in sorted([f for f in fits if f["dw"]], key=lambda f: f["worst"])[:3]:
                lo, hi = math.log(abs(f0["dw"]) / 1.13), math.log(abs(f0["dw"]) * 1.13)
                sg = math.copysign(1.0, f0["dw"])
                g = (math.sqrt(5) - 1) / 2
                a_, b_ = hi - g * (hi - lo), lo + g * (hi - lo)
                fa, fb = fit_one(mm, pos, dnode, sg * math.exp(a_)), fit_one(mm, pos, dnode, sg * math.exp(b_))
                for _ in range(30):
                    if fa["worst"] < fb["worst"]:
                        hi, b_, fb = b_, a_, fa
                        a_ = hi - g * (hi - lo)
                        fa = fit_one(mm, pos, dnode, sg * math.exp(a_))
                    else:
                        lo, a_, fa = a_, b_, fb
                        b_ = lo + g * (hi - lo)
                        fb = fit_one(mm, pos, dnode, sg * math.exp(b_))
                fits += [fa, fb]
            for f in fits:
                f["pnode"], f["m"] = pnode, mm
                if best is None or f["worst"] < best["worst"] - 1e-9:
                    best = f
            best_by[pnode] = best
        # 表の昇交点の周期を使う。ほかの候補は、最大の差を 2 割より多く減らす時だけ（点の上だけでわずかに合う、物理的に
        # 不自然な周期を選ばないように）。走査して合わせた軌道面（表の周期の ±30%）は、少しでも減らせば使う
        f = best_by[pn]
        for pnode, g in best_by.items():
            if pnode != "fit" and g["worst"] < 0.8 * f["worst"]:
                f = g
        if "fit" in best_by and best_by["fit"]["worst"] < f["worst"]:
            f = best_by["fit"]
        vw, vr = worst_of(f["m"], f, VALID, horizons(m[1], m[2], VALID, work))
        pw = 360.0 / (f["dw"] * 365.25) if f["dw"] else 0.0
        pnode_signed = 360.0 / (f["dnode"] * 365.25) if f["dnode"] else 0.0
        libs = LIBRATION.get(name, [])
        lib = [(libs[k] if k < len(libs) else 0.0, f["c"][3 + 2 * k] if k < len(libs) else 0.0, f["c"][4 + 2 * k] if k < len(libs) else 0.0)
               for k in range(2)]
        print('    {"%s", %.4f, %.3f, %.6f, %.10f, %.6e, %.4f, %.4f, %.4f, %.4f, %.4f, %.4f, %.6f, %.4f, %.10g, %.10g},  // 最大 %.2f°、距離 %.0f km（別の点で %.2f°、%.0f km）'
              % (name, f["m"][3], f["m"][4], f["c"][0] % 360, 360.0 / f["c"][1], f["c"][2], *lib[0], *lib[1], f["e"], f["w0"], pw, pnode_signed,
                 f["worst"], f["wr"], vw, vr), flush=True)


if __name__ == "__main__":
    main()
