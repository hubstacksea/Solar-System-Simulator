#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""ベネラ 9 号（1975-10-22 に金星へ着陸）の着陸機と母船の道を、公表されている値から計算する。

探査機の軌道のデータは公開されていないので、次の値に合う飛行を組み立てる:
  大気に入る 03:53:50 UT（高さ 125 km、水平から 20.5° 下向き）、着地 05:08:23 UT、重さ 1,560 kg の直径 2.4 m の球と 660 kg の着陸機、
  高さ 65 km・62 km・50 km でのふた・主パラシュート（180 m²）・切り離し、円板のブレーキ 直径 2.1 m、着地点 31.01N 291.64E（東経）、
  母船の噴射 247.3 m/s と 922.7 m/s、軌道の長半径 62,894 km・離心率 0.8792・傾き 34°10'・近点引数 314°35'・近点 03:01:17 UT
  （russianspaceweb.com の venera75、D. P. Mitchell の V_Lavochkin2、NASA が訳した Kosmicheskie Issledovaniya 14(5) の論文
  19770020229、Wikipedia の Venera 9 と Atmosphere of Venus（温度と気圧の表））
金星へ近づく速さと来た向きは、打ち上げた時の地球と着いた時の金星の位置（JPL Horizons）を結ぶ軌道から求める。
推定: 抵抗の係数（降りる時間に合わせて解く）、風、近点の時刻（噴射の大きさに合わせて 8 分遅らせる）と昇交点の向き、切り離しの 10 分後の噴射。
単独で実行すると、assets/landers.bin と assets/probes.bin のベネラ 9 号だけを計算し直して入れ替え（ほかは 1 ビットも変えない）、
src/app/bodies.h に書く値（LANDERS と VeneraCoast）を出す。
"""
import datetime
import hashlib
import json
import math
import os
import re
import struct

import numpy as np
from scipy.integrate import solve_ivp
from scipy.optimize import brentq, fsolve, least_squares

import probes_codec

HERE = os.path.dirname(os.path.abspath(__file__))
PROBE, TABLE = "Venera 9", "VENERA9"
D = math.pi / 180
MU, R, MU_SUN = 324858.592, 6051.8, 1.32712440018e11


def day(*a):
    return (datetime.datetime(*a) - datetime.datetime(2000, 1, 1, 12)).total_seconds() / 86400


# JPL Horizons（太陽中心、J2000 赤道座標、km と km/s）: 1975-06-08 03:00 の地球と、1975-10-22 03:54 の金星
EARTH = np.array([-33973460.43931076, -135778437.1539908, -58876527.11136758, 28.5591191030206, -6.223893889989634, -2.697446122919386])
VENUS = np.array([49486678.2245082, 88620375.70492679, 36729276.13261382, -31.23539437567762, 13.78354572598686, 8.177295428542633])
CRUISE = 136.05 * 86400
TE = day(1975, 10, 22, 3, 53, 50)       # 大気に入る時刻
LAND = 74 * 60 + 33.0                   # 着地まで 秒
SEP = 2 * 86400.0                       # 切り離しは 2 日前
BURN = 600.0                            # 母船が道を変えるのは切り離しの何秒後か（推定）
LAT, LON, GROUND = 31.01, 291.64, 2.0   # 着地点（ground: 6051.8 km の球からの高さ km）
ENTRY, ANGLE = 125.0, 20.5 * D
LATE = 8.0                              # 近点を公表値から遅らせる分

# 金星の大気（高さ km、温度 °C、気圧 気圧）
AIR_H = np.array([0, 5, 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 80, 90, 100.0])
AIR_T = np.array([462, 424, 385, 348, 306, 264, 222, 180, 143, 110, 75, 27, -10, -30, -43, -76, -104, -112]) + 273.15
AIR_P = np.array([92.1, 66.65, 47.39, 33.04, 22.52, 14.93, 9.851, 5.917, 3.501, 1.979, 1.066, .5314, .2357, .09765, .0369, .00476, .0003736,
                  .0000266]) * 101325
LOG_RHO = np.log(AIR_P * .04345 / (8.314 * AIR_T))


def rho(h):
    return math.exp(np.interp(h, AIR_H, LOG_RHO)) if h < 100 else math.exp(LOG_RHO[-1] + (LOG_RHO[-1] - LOG_RHO[-2]) / 10 * (h - 100))


def wind(h):   # 西向き m/s（目安）
    return np.interp(h, [0, 10, 20, 40, 50, 60, 65, 75], [0.5, 3, 25, 38, 60, 85, 95, 95])


# 金星の自転（IAU）と座標
A0, DE = 272.76 * D, 67.16 * D
Z = np.array([math.cos(DE) * math.cos(A0), math.cos(DE) * math.sin(A0), math.sin(DE)])
N0 = np.array([-math.sin(A0), math.cos(A0), 0])
Q0 = np.cross(Z, N0)
EPS = 84381.448 / 3600 * D


def axes(t):
    w = (160.20 - 1.4813688 * t) * D
    x = N0 * math.cos(w) + Q0 * math.sin(w)
    return x, np.cross(Z, x)


def to_inertial(p, t):
    x, y = axes(t)
    return x * p[0] + y * p[1] + Z * p[2]


def to_fixed(p, t):
    x, y = axes(t)
    return np.array([x @ p, y @ p, Z @ p])


def ecl(q):
    c, s = math.cos(EPS), math.sin(EPS)
    return np.array([q[0], c * q[1] + s * q[2], -s * q[1] + c * q[2]])


def two_body(r, v, dt, mu=MU, rtol=1e-11, atol=1e-6):
    y = solve_ivp(lambda t, y: np.concatenate([y[3:], -mu * y[:3] / np.linalg.norm(y[:3]) ** 3]), (0, dt), np.concatenate([r, v]), rtol=rtol, atol=atol).y[:, -1]
    return y[:3], y[3:]


def approach():
    """金星へ来る向き（来た方を向く単位ベクトル）と、遠くでの速さ km/s"""
    end = lambda v: two_body(EARTH[:3], v, CRUISE, MU_SUN, 1e-10, 1e-3)
    v = fsolve(lambda v: (end(v)[0] - VENUS[:3]) / 1e6, EARTH[3:] * .92, xtol=1e-10)
    vinf = end(v)[1] - VENUS[3:]
    n = np.linalg.norm(vinf)
    return -vinf / n, n


def descend(disc, chute, speed):
    """大気に入ってから着地まで: 行 (秒, 高さ km, 進んだ角度, 風で西へ流れた角度)、できごとの秒、着地の速さ m/s、最大の減速 G"""
    area = math.pi * 1.2 ** 2

    def f(t, y):
        h, v, g, x = y
        q = rho(h) * (v * 1000) ** 2 / 2 / (1560 / area) / 1000
        gr = MU / (R + h) ** 2
        return [v * math.sin(g), -q - gr * math.sin(g), (v / (R + h) - gr / v) * math.cos(g), v * math.cos(g) / (R + h)]

    cap = lambda t, y: y[0] - 65
    cap.terminal = True
    a = solve_ivp(f, (0, 400), [ENTRY, speed, -ANGLE, 0], events=cap, rtol=1e-9, max_step=.25)
    rows = [(a.t[i], a.y[0, i], a.y[3, i], 0.) for i in range(len(a.t))]
    t, h, v, g, x = a.t[-1], a.y[0, -1], a.y[1, -1] * 1000, a.y[2, -1], a.y[3, -1]
    vz, vx, w, west, dt, k, ev = -v * math.sin(g), v * math.cos(g), 0., 0., .05, 0, {"cap": t}
    while h > GROUND:
        s = t - ev["cap"]
        gr = MU / (R + h) ** 2 * 1000
        if h > 62 and "main" not in ev:   # 上半分の殻と小さなパラシュート
            b = 1560 / area if s < 2 else 1000 / (.62 * math.pi * 2.2 ** 2 * min(1, (s - 2) / 2) + area * .8)
        else:
            if "main" not in ev:
                ev["main"], ev["shell"] = t, t + 4
            if h > 50:
                b = 660 / (chute * 180 * min(1, .15 + (t - ev["main"]) / 3) + disc * math.pi * 1.05 ** 2)
            else:
                ev.setdefault("drop", t)
                b = 660 / (disc * math.pi * 1.05 ** 2)
        q = rho(h) * math.hypot(vz, vx) / 2 / b
        vz += (gr - q * vz) * dt
        vx -= q * vx * dt
        w += (wind(h) - w) * min(1, dt * max(q, .02))
        h -= vz * dt / 1000
        x += vx * dt / 1000 / (R + h)
        west += w * dt / 1000 / (R + h)
        t += dt
        k += 1
        every = 5 if t - ev["cap"] < 60 or ("drop" in ev and t - ev["drop"] < 60) else 60
        if k % every == 0 or h <= GROUND:
            rows.append((t, h, x, west))
    ev["land"] = t
    return rows, ev, vz, np.max(-np.gradient(a.y[1], a.t)) * 1000 / 9.81


_cache = {}


def lander():
    """着陸機の表 (秒, 高さ km, 東経, 緯度)、できごと、大気に入る時の位置・速度（黄道座標 J2000）"""
    if _cache:
        return _cache
    u, n = approach()
    r0 = R + ENTRY
    speed = math.sqrt(n * n + 2 * MU / r0)

    def miss(p):
        ev = descend(*p, speed)[1]
        return [(ev["land"] - ev["drop"] - 55 * 60) / 60, (ev["land"] - LAND) / 60]

    p = least_squares(miss, [1.02, .6], bounds=([.6, .3], [1.6, 1.2]), diff_step=.01).x
    rows, ev, vl, peak = descend(*p, speed)
    # 着地点から、進んだ角度と風の流れを戻して、大気に入る所を決める。道の向きは来た向きから
    ahead, west = rows[-1][2:]
    ll = lambda la, lo: np.array([math.cos(la * D) * math.cos(lo * D), math.cos(la * D) * math.sin(lo * D), math.sin(la * D)])
    q1, uf = ll(LAT, LON + math.degrees(west) / math.cos(LAT * D)), to_fixed(u, TE)
    sep = math.acos(q1 @ uf)
    hv = r0 * speed * math.cos(ANGLE)
    ecc, par = math.sqrt(1 + (hv * n / MU) ** 2), hv ** 2 / MU
    ang = -math.acos((par / r0 - 1) / ecc) + math.acos(-1 / ecc)
    tang = q1 * math.cos(sep) - uf
    tang /= np.linalg.norm(tang)
    at = lambda s: q1 * math.cos(s) + tang * math.sin(s)
    tab = []
    for t, h, x, w in rows:
        q = at(x - ahead)
        la = math.asin(q[2]) / D
        tab.append((t, h, (math.atan2(q[1], q[0]) / D - math.degrees(w) / math.cos(la * D)) % 360, la))
    qe, te = at(-ahead), q1 * math.sin(ahead) + tang * math.cos(ahead)
    r = ecl(to_inertial(qe * r0, TE))
    v = ecl(to_inertial((te * math.cos(ANGLE) - qe * math.sin(ANGLE)) * speed, TE))
    print("Venera 9: disc %.3f chutes %.3f, touchdown %.1f m/s after %.1f s, peak %.0f g, approach angle off by %.2f deg"
          % (p[0], p[1], vl, ev["land"], peak, (ang + ahead - sep) / D))
    _cache.update(tab=tab, ev=ev, r=r, v=v, u=ecl(u), n=n)
    return _cache


def kepler(r0, v0, dt):
    """2 体の軌道で dt 秒進めた位置と速度（bodies.h の KeplerProp と同じ式）"""
    rn, sm = np.linalg.norm(r0), math.sqrt(MU)
    vr, al = r0 @ v0 / rn, 2 / rn - v0 @ v0 / MU

    def st(z):
        if z > 1e-6:
            q = math.sqrt(z)
            return (1 - math.cos(q)) / z, (q - math.sin(q)) / q ** 3
        if z < -1e-6:
            q = math.sqrt(-z)
            return (math.cosh(q) - 1) / -z, (math.sinh(q) - q) / q ** 3
        return .5 - z / 24 + z * z / 720, 1 / 6 - z / 120 + z * z / 5040

    def f(x):
        c, s = st(al * x * x)
        return rn * vr / sm * x * x * c + (1 - al * rn) * x ** 3 * s + rn * x - sm * dt

    b = 1.0
    while f(b) * f(-b) > 0:
        b *= 1.7
    x = brentq(f, -b, b, xtol=1e-13, rtol=1e-15, maxiter=300)
    c, s = st(al * x * x)
    r = r0 * (1 - x * x / rn * c) + v0 * (dt - x ** 3 / sm * s)
    q = np.linalg.norm(r)
    return r, r0 * (sm / (q * rn) * (al * x ** 3 * s - x)) + v0 * (1 - x * x / q * c)


def orbiter():
    """母船の道（金星中心）: 着陸機と一緒、離れてから噴射まで、金星をかすめる道、金星を回る軌道 9 周"""
    L = lander()
    a, ec, inc, om = 62894., .8792, 34.1667 * D, 314.583 * D
    peri = day(1975, 10, 22, 3, 1, 17)
    pole, no, qo = ecl(Z), ecl(N0), ecl(Q0)

    def orbit(node, t):
        m = math.sqrt(MU / a ** 3) * (t - peri) * 86400
        e = brentq(lambda e: e - ec * math.sin(e) - m, -3 * math.pi, 3 * math.pi)
        c, s = math.cos(e), math.sin(e)
        k = math.sqrt(MU * a) / (a * (1 - ec * c))
        p0 = no * math.cos(node) + qo * math.sin(node)
        qn = np.cross(pole, p0) * math.cos(inc) + pole * math.sin(inc)
        p, q = p0 * math.cos(om) + qn * math.sin(om), -p0 * math.sin(om) + qn * math.cos(om)
        f = math.sqrt(1 - ec * ec)
        return p * (a * (c - ec)) + q * (a * f * s), k * (-p * s + q * f * c)

    # 昇交点の向き（基準が公表されていない）は、来た向きが軌道の面に入り、近点が来た向きから 180° より手前の所に
    def off(node):
        p0 = no * math.cos(node) + qo * math.sin(node)
        return (-np.cross(pole, p0) * math.sin(inc) + pole * math.cos(inc)) @ L["u"]

    nodes = [brentq(off, i * D, (i + 5) * D) for i in range(0, 360, 5) if off(i * D) * off((i + 5) * D) < 0]
    turn = lambda o: math.atan2(np.cross(L["u"], orbit(o, peri)[0]) @ np.cross(*orbit(o, peri)), L["u"] @ orbit(o, peri)[0] * np.linalg.norm(np.cross(*orbit(o, peri)))) % (2 * math.pi)
    node = min(nodes, key=turn)
    ts, tp = TE - SEP / 86400 + BURN / 86400, peri + LATE / 1440
    dur = (tp - ts) * 86400
    rs, vs = two_body(*two_body(L["r"], L["v"], -SEP), BURN)
    r2, v2 = orbit(node, tp)
    guess = v2 / np.linalg.norm(v2) * math.sqrt(L["n"] ** 2 + 2 * MU / np.linalg.norm(r2))
    vb = fsolve(lambda v: (two_body(r2, v, -dur)[0] - rs) / 1e4, guess, xtol=1e-11)
    print("Venera 9 orbiter: node %.1f deg, burns %.1f and %.1f m/s" % (node / D, np.linalg.norm(two_body(r2, vb, -dur)[1] - vs) * 1000, np.linalg.norm(v2 - vb) * 1000))
    north, sep = np.array([0, 0, 1.0]), TE - SEP / 86400
    coast = lambda t: kepler(L["r"], L["v"], (t - TE) * 86400)
    A, B, C, O = [], [], [], []
    for k in range(7):   # 着陸機の原点は母船の原点の 1 m 北（球の中心は 2 m 北）
        t = min(sep - .3 + .05 * k, sep) if k < 6 else sep
        r, v = coast(t)
        A.append((t, r - north * .001, v))
    for k in range(0, int(BURN) + 1, 30):   # 毎秒 0.4 m で離れる
        r, v = coast(sep + k / 86400)
        B.append((sep + k / 86400, r - north * (.001 + .0004 * k), v - north * .0004))
    gap = B[-1][1] - kepler(r2, vb, -dur)[0]
    for x in sorted(set([k * 3600. for k in range(int(dur // 3600) + 1)] + [dur - x for x in (2400, 1500, 900, 500, 240, 0)])):
        if dur - x < 60 and x != dur:
            continue
        r, v = kepler(r2, vb, x - dur)
        w = max(0, 1 - x / 7200.)
        C.append((ts + x / 86400, r + gap * w * w * (3 - 2 * w), v))
    T = 2 * math.pi * math.sqrt(a ** 3 / MU)
    near = [0, 300, 700, 1300, 2200, 3600, 5400, 8000, 12000, 18000, 26000, 38000]
    far = [52000, 38000, 26000, 18000, 12000, 8000, 5400, 3600, 2200, 1300, 700, 300]
    for k in range(24 * 9 + 1):
        m = k % 24
        x = k // 24 * T + (near[m] if m < 12 else T - far[m - 12])
        O.append((tp + x / 86400, *kepler(r2, v2, x)))
    return [A, B, C, O]


def delta_t(t):
    """アプリの ΔT（日）。src/app/bodies.h の観測値の表から"""
    if "obs" not in delta_t.__dict__:
        s = open(os.path.join(HERE, "..", "src", "app", "bodies.h"), encoding="utf-8").read()
        i = s.index("DELTA_T_OBS[] = {")
        delta_t.obs = [float(x) for x in re.findall(r"\d+\.\d+", re.sub(r"//[^\n]*", "", s[i:s.index("};", i)]))]
    f = (2000 + t / 365.25 - 1962.25) * 4
    k = int(f)
    return (delta_t.obs[k] + (delta_t.obs[k + 1] - delta_t.obs[k]) * (f - k)) / 86400


def tdb(ut):
    t = ut
    for _ in range(4):
        t = ut + delta_t(t)
    return t


def blob():
    """probes.bin（圧縮前）に入れる母船の道"""
    segs = orbiter()
    out = struct.pack("<32sI", PROBE.encode(), len(segs))
    for s in segs:
        assert all(a[0] < b[0] for a, b in zip(s, s[1:]))
        out += struct.pack("<i6dd", 2 | 0x10000, *([0] * 6), MU) + struct.pack("<I", len(s))
        out += b"".join(struct.pack("<4d3f", tdb(t), *r, *v) for t, r, v in s)
    return out


def main():
    L = lander()
    path = os.path.join(HERE, "..", "assets", "landers.bin")
    raw = open(path, "rb").read()
    at, parts = 4, []
    for _ in range(struct.unpack_from("<I", raw, 0)[0]):
        nm, cols, rows, size = struct.unpack_from("<32sIII", raw, at)
        end = at + 44 + cols * rows * size
        if nm.split(b"\0")[0].decode() != TABLE:
            parts.append(raw[at:end])
        at = end
    parts.append(struct.pack("<32sIII", TABLE.encode(), 4, len(L["tab"]), 4) + b"".join(struct.pack("<4f", *r) for r in L["tab"]))
    with open(path, "wb") as f:
        f.write(struct.pack("<I", len(parts)) + b"".join(parts))

    path = os.path.join(HERE, "..", "assets", "probes.bin")
    raw = probes_codec.decode(open(path, "rb").read())
    at, parts = 4, []
    for _ in range(struct.unpack_from("<I", raw, 0)[0]):
        a = at
        nm, ns = struct.unpack_from("<32sI", raw, at)
        at += 36
        for _ in range(ns):
            hl = 56 + (8 if struct.unpack_from("<i", raw, at)[0] & 0x10000 else 0)
            at += hl + 44 * struct.unpack_from("<I", raw, at + hl - 4)[0]
        parts.append((nm.split(b"\0")[0].decode(), raw[a:at]))
    parts = [p for p in parts if p[0] != PROBE]
    k = [p[0] for p in parts].index("Vostok 1 Capsule") + 1   # src/solar_data.h の PROBES の順
    enc = probes_codec.encode(struct.pack("<I", len(parts) + 1) + b"".join(p[1] for p in parts[:k]) + blob() + b"".join(p[1] for p in parts[k:]))
    with open(path, "wb") as f:
        f.write(enc)
    side = os.path.join(HERE, "probe_blends.json")
    j = json.load(open(side))
    j["probes_sha256"] = hashlib.sha256(enc).hexdigest()
    with open(side, "w") as f:
        json.dump(j, f, indent=0)
    print("LANDERS: %.9f, %.1f, {%s}" % (TE, L["ev"]["land"], ", ".join("%.1f" % L["ev"][k] for k in ("cap", "main", "shell", "drop", "land"))))
    print("VeneraCoast: R0", ["%.12g" % x for x in L["r"]], "V0", ["%.12g" % x for x in L["v"]])


if __name__ == "__main__":
    main()
