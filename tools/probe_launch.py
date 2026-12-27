#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""探査機の打ち上げの道（tools/make_probe_assets.py から使う）。

発射台から第 2 段の第 1 回の燃焼停止までは地球固定座標（x: 経度 0°, y: 東経 90°, z: 北極。km, km/s）の点列にする
（アプリは地球の自転の式で回して置くので、発射台はアプリの地図の上の発射台の位置に乗る）。その後は Horizons の
地球中心の軌跡（打ち上げの前に公開された計画の道）を使い、探査機の軌道決定の解との継ぎ目のずれを、燃焼停止から継ぎ目までの
間に少しずつ足し込んでつなぐ。

MMX（H3 ロケット 10 号機）: JAXA「H3 ロケット 10 号機による火星衛星探査機（MMX）の打上げについて」（ロケット打上げ計画書、
2026 年 10 月）の表 2（2026 年 10 月 20 日打ち上げの場合の飛行計画）の各事象の打ち上げからの秒・高度・慣性速度を通り、
方位角 90°（真東）へ向けて飛ぶ道。点の間（事象と事象の間の高度と速さの変わり方）と、真上へ上がる時間は推定。
発射台は大型ロケット第 2 射点（The Space Devs の Launch Library の座標）
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_apollo_assets as ap  # noqa: E402（地球固定 → ICRF の回転、単調な 3 次補間）

J2000 = 2451545.0
TT_UTC = 69.184                         # TT − UTC 秒（2017 年から変わらない。その前の打ち上げは tt_utc に）
_tt_utc = [TT_UTC]
EA, EF = 6378.137, 0.0033528            # 地球の楕円体（アプリの地球と同じ）
MU_E, J2E = 398600.4418, 1.08263e-3
OMEGA_E = 7.292115e-5
DEG = math.pi / 180

# 打ち上げ: 英語名 → 発射台（測地緯度・経度）、打ち上げの時刻（UTC）、表の行（打ち上げからの秒, 高度 km, 慣性速度 km/s）、
# 推力の無い間（第 1 段の燃焼停止から第 2 段の点火まで）、第 2 段の第 1 回の燃焼停止の秒、Horizons の地球中心の軌跡に移る秒（燃焼停止の後の慣性飛行の中）、軌道決定の解に替わる時刻（TDB）、
# 真上へ上がる秒（推定）、発射台で待つ秒、発射台での軌跡の点（探査機の中心）の地面からの高さ km（アプリの H3 の形と同じ推定）
LAUNCHES = {
    "MMX": dict(pad=(30.400938, 130.97564), liftoff="2026-10-19 19:41:03",
                rows=[(116, 59, 2.1), (118, 61, 2.1), (197, 131, 3.3), (292, 208, 6.2), (299, 214, 6.2), (312, 224, 6.2)],
                coast=(292.0, 312.0), seco=640.0, join=700.0, seam="2026-10-19 20:54:10", vertical=8.0, hold=120.0, origin=0.0503),
    # H-IIA 26 号機と 17 号機。高さと速さは打上げ計画書の表、時刻は打上げ結果の実績値（計画との差は 6 秒まで）。seam は公開されている
    # 軌跡の始まり（TDB）。待機軌道は公開されていないので upper_stage が組み立てる。burn2: 第 2 回の噴射、park: 第 1 回の燃焼停止と
    # 第 2 回の点火の高さ km、marks: 飛行経路の地図から読んだ (打ち上げからの秒, 東経, 北緯)（第 1 段の燃焼停止、第 1 回の燃焼停止）、
    # late: 公開されている軌跡の打ち上げの直後の時刻のずれの目安 s、accel0: 離昇の加速 km/s²（表の推力と重さ、第 1 段は地上で 870 kN）
    "Hayabusa2": dict(pad=(30.400813, 130.977748), liftoff="2014-12-03 04:22:04", tt_utc=67.184, azimuth=97.0,
                      rows=[(93, 46, 1.6), (107, 53, 1.6), (251, 137, 2.8), (396, 202, 5.6), (404, 207, 5.6), (414, 210, 5.6)],
                      coast=(396.0, 414.0), seco=680.0, join=740.0, seam="2014-12-03 06:20", vertical=8.0, hold=120.0, origin=0.0445,
                      burn2=(5966.0, 6211.0), sep=6441.0, park=(254.0, 250.0), marks=[(396, 139.3, 29.6), (678, 155.6, 26.9)], late=1.0,
                      accel0=0.0106),
    "Akatsuki": dict(pad=(30.400813, 130.977748), liftoff="2010-05-20 21:58:22", tt_utc=66.184, azimuth=93.0,
                     rows=[(114, 52, 1.6), (124, 60, 1.6), (262, 147, 2.9), (392, 217, 5.5), (400, 223, 5.5), (410, 226, 5.5)],
                     coast=(392.0, 410.0), seco=692.0, join=752.0, seam="2010-05-21 01:00", vertical=8.0, hold=120.0, origin=0.0445,
                     burn2=(1357.0, 1585.0), sep=1649.0, park=(304.0, 300.0), marks=[(397, 138.9, 29.6), (689, 155.5, 26.5)], late=40.0,
                     accel0=0.0090),
    # H-IIA 47 号機（XRISM と一緒）。47 号機の計画書は見つからないので、時刻は三菱重工の打上げシーケンスの実測値（速報）、高さと速さと
    # 飛行経路の地図は、同じ形のロケット（H2A202）で同じ軌道（高さ 約 575 km・傾き 31°）へ上がった 30 号機（ひとみ）の打上げ計画書の
    # 値（できごとの時刻の差は 8 秒まで）。固体ロケットの燃え終わりは 2 つの資料で決め方が違うので、分離までの間を 30 号機と同じにした。
    # 表の速さは 0.1 km/s、地図の経度は 約 0.2° までしか読めないので、第 1 段の加速が推力と重さに見合う（最大 約 29 m/s²）値をその幅の中で
    # 選んだ。最後の行の高さは、30 号機の点火（燃焼停止の 14 秒後）の 330 km を、47 号機の推力の立ち上がり（18 秒後）まで延ばしたもの。
    # mass: 第 2 回の燃焼停止の重さ t の目安、drop: 2 回の噴射の間に離した重さ t（XRISM 2.3 と下のフェアリング 1.1）
    "SLIM": dict(pad=(30.400813, 130.977748), liftoff="2023-09-06 23:42:11", tt_utc=69.184, azimuth=104.0,
                 rows=[(97, 48, 1.46), (106, 56, 1.46), (247, 170, 2.46), (395, 311, 4.77), (403, 322, 4.77), (413, 335, 4.77)],
                 coast=(395.0, 413.0), seco=798.0, join=858.0, seam="2023-09-07 00:32", vertical=8.0, hold=120.0, origin=0.0445,
                 burn2=(2686.0, 2803.0), sep=2853.0, park=(579.0, 568.0), marks=[(395, 137.5, 29.65), (798, 157.5, 26.85)], late=0.002,
                 accel0=0.0106, mass=4.1, drop=3.4),
    # LVM3-M4 と PSLV-C25。表は ISRO の打ち上げ資料の計画値。公開されている軌跡が最後の噴射の直後から始まるので、injection が噴射を過去へ
    # たどる。burn: 最後の段の噴射、thrust・isp・mass: その推力 kN・比推力 s・燃え終わりの重さ t の目安、coast の始まり: 下の段の燃え終わり、
    # plan: 噴射の前の表の行（合わせる目標）、
    # pace: 表の時刻に掛ける比（公開されている軌跡は計画の表より 約 8 秒先を進んでいて、表の速さで進む道のりと合う比にした）。発射台の位置は OpenStreetMap の地図から
    "Chandrayaan-3": dict(pad=(13.71985, 80.23045), liftoff="2023-07-14 09:05:17", tt_utc=69.184, azimuth=107.0,
                          rows=[(108.10, 44.668, 1.788), (127.00, 62.171, 1.969), (194.96, 114.805, 2.560)],
                          coast=(305.0, 307.96), seco=305.0, join=965.0, pace=0.9875, seam="2023-07-14 09:23", vertical=8.0, hold=120.0, origin=0.03683,
                          burn=(307.96, 954.42), thrust=195.0, isp=443.0, mass=9.3,
                          plan=[(307.96, 176.573, 4.621), (305.56, 175.352, 4.623)], accel0=0.0055),
    # 25 秒の行（高さ 2.67 km、秒速 0.612 km）は、その前の道の形が分からないので合わせない（作った道は 3.1 km、0.608 km）。
    # 打ち上げの時刻は分までしか公表されていない（09:08 UTC）。秒は、公開されている軌跡と表の道のりが合うように決めた推定
    "Mars Orbiter Mission": dict(pad=(13.73332, 80.23476), liftoff="2013-11-05 09:08:30", tt_utc=67.184, azimuth=104.0,
                                 rows=[(70.04, 23.554, 1.43418), (92.04, 39.704, 2.02436), (112.75, 57.678, 2.38767),
                                       (117.95, 61.955, 2.41546), (201.75, 113.169, 3.62469), (264.74, 132.311, 5.37933)],
                                 coast=(378.0, 2100.5), seco=378.0, join=440.0, seam="2013-11-05 09:55", vertical=4.0, hold=120.0, origin=0.0402,
                                 burn=(2100.5, 2619.72), thrust=14.6, isp=308.0, mass=2.27,
                                 plan=[(2100.5, 271.317, 7.64204), (583.6, 194.869, 7.73088)], accel0=0.0080),
}
# 第 2 段 LE-5B-2 の推力 kN と比推力 s（真空中。打上げ計画書の表）
LE5B_THRUST, LE5B_ISP = 137.0, 448.0


def jd(s):
    d, _, hm = s.partition(" ")
    y, m, dd = (int(x) for x in d.split("-"))
    h, mi, sec = ([int(x) for x in hm.split(":")] + [0])[:3]
    if m <= 2:
        y, m = y - 1, m + 12
    a = y // 100
    return int(365.25 * (y + 4716)) + int(30.6001 * (m + 1)) + dd + 2 - a + a // 4 - 1524.5 + (h + mi / 60 + sec / 3600) / 24


def geodetic(lat, lon, h=0.0):
    la, lo = lat * DEG, lon * DEG
    e2 = EF * (2 - EF)
    n = EA / math.sqrt(1 - e2 * math.sin(la) ** 2)
    return np.array([(n + h) * math.cos(la) * math.cos(lo), (n + h) * math.cos(la) * math.sin(lo), (n * (1 - e2) + h) * math.sin(la)])


def ell_radius(u):
    """単位ベクトル u の向きの楕円体の半径"""
    c = EA * (1 - EF)
    return 1.0 / math.sqrt((1 - u[2] ** 2) / EA ** 2 + u[2] ** 2 / c ** 2)


def fixed_rot(jd_tdb):
    """地球固定 → ICRF の行列と、その時間微分（1/s）"""
    M = lambda j: ap.earth_fixed_to_icrf(j - _tt_utc[0] / 86400)
    h = 1.0 / 86400
    return M(jd_tdb), (M(jd_tdb + h) - M(jd_tdb - h)) / 2.0


def ecl_to_icrf(v):
    return ap.R1(-ap.OBL) @ np.asarray(v)


def accel(r):
    n = np.linalg.norm(r)
    z2 = (r[2] / n) ** 2
    k = 1.5 * J2E * MU_E * EA ** 2 / n ** 5
    return -MU_E * r / n ** 3 + k * r * (5 * z2 - 1) - k * np.array([0, 0, 2 * r[2]])


def rk4(r, v, dt):
    def f(s):
        return np.concatenate([s[3:], accel(s[:3])])
    s = np.concatenate([r, v])
    k1 = f(s)
    k2 = f(s + k1 * dt / 2)
    k3 = f(s + k2 * dt / 2)
    k4 = f(s + k3 * dt)
    s = s + (k1 + 2 * k2 + 2 * k3 + k4) * dt / 6
    return s[:3], s[3:]


class Path:
    """発射台を中心にした正距方位図法の平面で、発射台（向き dir0 に接する）から end（向き dir1 に接する）へ 3 次ベジェ曲線で
    結ぶ道。弧長 s から表面の単位ベクトル（地球固定）"""

    def __init__(self, pad_u, dir0, end_u, dir1, R):
        z = pad_u
        x = np.cross([0, 0, 1.0], z)
        x /= np.linalg.norm(x)
        y = np.cross(z, x)
        self.ax, self.R = (x, y, z), R

        def proj(u):
            th = math.acos(max(-1.0, min(1.0, float(np.dot(u, z)))))
            d = u - z * np.dot(u, z)
            d = d / np.linalg.norm(d) if np.linalg.norm(d) > 1e-12 else x
            return np.array([np.dot(d, x), np.dot(d, y)]) * th * R

        def tangent(u, dvec):
            e = 1e-5
            q = proj((u + dvec * e) / np.linalg.norm(u + dvec * e)) - proj(u)
            return q / np.linalg.norm(q)
        p3 = proj(end_u)
        D = np.linalg.norm(p3)
        t0 = np.array([np.dot(dir0, x), np.dot(dir0, y)])
        t0 /= np.linalg.norm(t0)
        self.P = [np.zeros(2), t0 * D / 3, p3 - tangent(end_u, dir1) * D / 3, p3]
        us = np.linspace(0, 1, 4001)
        self.us = us
        # 弧長は球の上で（平面の上の長さは、発射台から離れるにつれて横へ伸びる）
        uu = np.array([self.unit_u(u) for u in us])
        ang = np.arccos(np.clip(np.sum(uu[1:] * uu[:-1], axis=1), -1, 1))
        self.s = np.concatenate([[0], np.cumsum(ang * R)])
        self.L = self.s[-1]

    def bez(self, u):
        a, b, c, d = self.P
        return a * (1 - u) ** 3 + b * 3 * u * (1 - u) ** 2 + c * 3 * u * u * (1 - u) + d * u ** 3

    def unit(self, s):
        return self.unit_u(float(np.interp(s, self.s, self.us)))

    def unit_u(self, u):
        p = self.bez(u)
        th = np.linalg.norm(p) / self.R
        x, y, z = self.ax
        if th < 1e-12:
            return z
        d = (x * p[0] + y * p[1]) / np.linalg.norm(p)
        return z * math.cos(th) + d * math.sin(th)


def central_velocity(ts, ps):
    """等間隔の点の位置から、5 点の中心差分で速度（両端は 3 点）"""
    n = len(ps)
    h = ts[1] - ts[0]
    v = np.zeros_like(ps)
    for i in range(n):
        if 2 <= i < n - 2:
            v[i] = (ps[i - 2] - 8 * ps[i - 1] + 8 * ps[i + 1] - ps[i + 2]) / (12 * h)
        elif i == 0:
            v[i] = (-3 * ps[0] + 4 * ps[1] - ps[2]) / (2 * h)
        elif i == n - 1:
            v[i] = (3 * ps[-1] - 4 * ps[-2] + ps[-3]) / (2 * h)
        else:
            v[i] = (ps[i + 1] - ps[i - 1]) / (2 * h)
    return v


def altitude(r):
    n = float(np.linalg.norm(r))
    return n - ell_radius(r / n)


def upper_stage(L, j0, fetch, log):
    """第 1 段の燃焼停止から、公開されている軌跡の始まりまでを組み立てる（ICRF）。第 2 段の 2 回の噴射は、推力と比推力が表の値で、
    向きは時間に対して直線で変わる（速度の向きから、軌道面の中と横へ）。合わせるのは、始まりの側の表の高さと速さ・地図の位置と、終わり
    の側の公開されている軌跡を重力だけで過去へ戻したもの。戻したものの時刻のずれ（late の幅まで）は、探査機の分離から軌跡の始まりまでの
    間でなめらかに 0 にする。返り値: {打ち上げからの秒: (位置, 速度)}"""
    from scipy.optimize import least_squares
    jseam = jd(L["seam"])
    first = fetch(jseam, jseam + 2 / 1440, 2)[0]
    tseam = (jseam - j0) * 86400
    on, off = L["burn2"]
    c0, c1 = L["coast"]
    T1 = L["seco"]
    flow = LE5B_THRUST / (LE5B_ISP * 9.80665e-3)   # kg/s（推力 kN、排気の速さ km/s）

    # ---- 軌跡の始まりから重力だけで過去へ（1 秒ごと）
    hz = {}
    r, v = ecl_to_icrf(first[1]), ecl_to_icrf(first[2])
    k = int(math.ceil(tseam)) - 1
    r, v = rk4(r, v, k - tseam)
    hz[k] = (r, v)
    while k > off - 60:
        r, v = rk4(r, v, -1.0)
        k -= 1
        hz[k] = (r, v)

    def shifted(t, lag):
        """戻した軌跡の、t + lag 秒の状態"""
        n = int(round(t + lag))
        return rk4(*hz[n], t + lag - n)

    def coast(s, dt, n):
        r, v = s
        for _ in range(n):
            r, v = rk4(r, v, dt / n)
        return r, v

    def burn(s, t0, t1, m1, pitch, yaw, step, out=None):
        """t0 から t1 まで噴射。m1: 終わりの重さ t、pitch・yaw: 始まりと終わりの角度 deg（+ は地球から離れる向き、軌道の角運動量の向き）"""
        def f(t, s):
            r, v = s[:3], s[3:]
            u = (t - t0) / (t1 - t0)
            a, b = math.radians(pitch[0] + (pitch[1] - pitch[0]) * u), math.radians(yaw[0] + (yaw[1] - yaw[0]) * u)
            h = np.cross(r, v)
            h /= np.linalg.norm(h)
            d = v / np.linalg.norm(v)
            n = np.cross(d, h)
            e = (d * math.cos(a) + n * math.sin(a)) * math.cos(b) + h * math.sin(b)
            return np.concatenate([v, accel(r) + LE5B_THRUST / (m1 * 1000 + flow * (t1 - t)) * e])
        s = np.concatenate(s)
        n = int(round((t1 - t0) / step))
        h = (t1 - t0) / n
        for k in range(n):
            t = t0 + k * h
            k1 = f(t, s)
            k2 = f(t + h / 2, s + k1 * h / 2)
            k3 = f(t + h / 2, s + k2 * h / 2)
            k4 = f(t + h, s + k3 * h)
            s = s + (k1 + 2 * k2 + 2 * k3 + k4) * h / 6
            if out is not None:
                out[int(round(t + h))] = (s[:3], s[3:])
        return s[:3], s[3:]

    def state(t, lon, lat, h, speed, climb, az):
        """地理の位置（地心緯度）と高さ km、慣性速度 km/s、上昇角、慣性速度の方位角 deg → ICRF の状態"""
        u = np.array([math.cos(lat * DEG) * math.cos(lon * DEG), math.cos(lat * DEG) * math.sin(lon * DEG), math.sin(lat * DEG)])
        M, _ = fixed_rot(j0 + t / 86400)
        e = np.cross([0, 0, 1.0], u)
        e /= np.linalg.norm(e)
        n = np.cross(u, e)
        d = (e * math.sin(az * DEG) + n * math.cos(az * DEG)) * math.cos(climb * DEG) + u * math.sin(climb * DEG)
        return M @ (u * (ell_radius(u) + h)), M @ (d * speed)

    def where(t, r):
        M, _ = fixed_rot(j0 + t / 86400)
        u = M.T @ r
        u /= np.linalg.norm(u)
        return math.degrees(math.atan2(u[1], u[0])) % 360, math.degrees(math.asin(u[2]))
    (tm, lonm, latm), (ts, lons, lats) = L["marks"]
    # ---- 第 2 回の噴射と待機軌道。未知数: 第 1 回の燃焼停止の状態、噴射の向き、終わりの重さ、公開されている軌跡の時刻のずれ
    lons += (T1 - ts) * 0.063
    lats -= (T1 - ts) * 0.018
    vc = math.sqrt(MU_E / (6374.0 + L["park"][0]))

    def second(x, step, out=None):
        s = state(T1, *x[:2], L["park"][0], vc + x[2], x[3], x[4])
        q = coast(s, on - T1, int(math.ceil((on - T1) / 20)))
        return s, q, burn(q, on, off, x[5], x[6:8], x[8:10], step, out)

    def miss2(x):
        _, q, e = second(x, 5.0)
        r, v = shifted(off, x[10])
        return np.concatenate([(e[0] - r) / 0.05, (e[1] - v) / 1e-4,
                               [(x[0] - lons) / 0.2, (x[1] - lats) / 0.2, x[2] / 0.005, x[3] / 0.03, (altitude(q[0]) - L["park"][1]) / 1.0,
                                (x[5] - L.get("mass", 5.0)) / 0.5, (x[7] - x[6]) / 40, x[8] / 40, x[9] / 40, x[10] / L["late"]]])
    x2 = None
    for a0 in (102.0, 106.0, 110.0):
        q = least_squares(miss2, [lons, lats, 0.0, 0.0, a0, L.get("mass", 5.0), 5.0, -5.0, 0.0, 0.0, 0.0], x_scale=[1, 1, .05, .5, 1, 1, 10, 10, 10, 10, 5])
        if x2 is None or q.cost < x2.cost:
            x2 = q
    x = x2.x
    out = {}
    s1, q, e = second(x, 1.0, out)
    out[int(on)] = q
    lag = x[10]
    log("   launch: second burn: %.2f t at cutoff, pitch %.1f..%.1f, yaw %.1f..%.1f deg; the published track is %.1f s late; cost %.2f, end miss %.3f km" % (
        x[5], *x[6:10], lag, x2.cost, np.linalg.norm(e[0] - shifted(off, lag)[0])))
    inc = lambda s: math.degrees(math.acos(np.cross(*s)[2] / np.linalg.norm(np.cross(*s))))
    for t, nm, s in ((T1, "SECO1", s1), (on, "SELI2", q), (off, "SECO2", e)):
        log("   launch: %s lon %.2f lat %.2f alt %.1f km, %.3f km/s, inclination %.2f" % ((nm,) + where(t, s[0]) + (altitude(s[0]), np.linalg.norm(s[1]), inc(s))))
    # ---- 第 1 回の噴射。未知数: 点火の状態、噴射の向き（重さは第 2 回から続く）
    m1 = x[5] + flow * (off - on) / 1000 + L.get("drop", 0.0)
    hr, vr = [(h, vi) for t, h, vi in L["rows"] if t == c1][0]

    def one(y, step, out=None):
        s = state(c1, y[0], y[1], y[2], y[3], y[4], y[5])
        return s, burn(s, c1, T1, m1, y[6:8], y[8:10], step, out)

    def miss1(y):
        s, e = one(y, 5.0)
        a = coast(s, c0 - c1, 3)
        lo, la = where(tm, coast(s, tm - c1, 3)[0])
        return np.concatenate([(e[0] - s1[0]) / 0.02, (e[1] - s1[1]) / 1e-4,
                               [(lo - lonm) / 0.2, (la - latm) / 0.2, (y[2] - hr) / 1.0, (altitude(a[0]) - L["rows"][3][1]) / 1.0,
                                (y[3] - vr) / 0.05, (y[7] - y[6]) / 60, y[8] / 40, y[9] / 40]])
    q = least_squares(miss1, [lonm + 1.0, latm - 0.2, hr, vr, 3.0, 96.0, 20.0, 0.0, 0.0, 0.0], x_scale=[1, 1, 5, .1, 1, 1, 10, 10, 10, 10])
    y = q.x
    res = {}
    s0, e = one(y, 1.0, res)
    log("   launch: first burn: %.2f t at ignition, pitch %.1f..%.1f, yaw %.1f..%.1f deg; cost %.2f, end miss %.3f km" % (
        m1 + flow * (T1 - c1) / 1000, *y[6:10], q.cost, np.linalg.norm(e[0] - s1[0])))
    res[int(c1)] = s0
    r, v = s0
    for k in range(int(c1) - 1, int(c0) - 1, -1):
        r, v = rk4(r, v, -1.0)
        res[k] = (r, v)
    log("   launch: MECO lon %.2f lat %.2f alt %.1f km, %.3f km/s; ignition alt %.1f km, %.3f km/s, climb %.2f deg" % (
        where(c0, r) + (altitude(r), np.linalg.norm(v), y[2], y[3], y[4])))
    r, v = s1
    res[int(T1)] = s1
    for k in range(int(T1) + 1, int(on)):
        r, v = rk4(r, v, 1.0)
        res[k] = (r, v)
    res.update(out)
    # ---- 第 2 回の燃焼停止から: 分離までは時刻をずらしたもの、そこから軌跡の始まりまででずれを 0 に
    end = max(hz)
    for k in range(int(off) + 1, end + 1):
        u = min(1.0, max(0.0, (k - L["sep"]) / (tseam - L["sep"])))
        w, dw = 1 - u * u * (3 - 2 * u), -6 * u * (1 - u) / (tseam - L["sep"])
        a, b = shifted(k, lag) if k + lag <= end else rk4(*hz[end], k + lag - end), hz[k]
        d = a[0] - b[0]
        res[k] = (b[0] + d * w, b[1] + (a[1] - b[1]) * w + d * dw)
    return res


def injection(L, j0, fetch, log):
    """公開されている軌跡の始まりから、重力だけで最後の噴射の終わりへ、噴射（推力と比推力が一定で、向きは地平からの角度が時間に対して直線で
    変わる）を通って下の段の燃え終わりまで、過去へたどる（ICRF）。未知数: 燃え終わりの重さ、推力、向き。合わせるのは表の高さと速さ、
    発射台から打ち上げの方位へ引いた大円からのずれ。返り値は upper_stage と同じ"""
    from scipy.optimize import least_squares
    jseam = jd(L["seam"])
    first = fetch(jseam, jseam + 2 / 1440, 2)[0]
    tseam = (jseam - j0) * 86400
    on, off = L["burn"]
    c0 = L["coast"][0]
    pad = geodetic(*L["pad"])
    pad /= np.linalg.norm(pad)
    e = np.cross([0, 0, 1.0], pad)
    e /= np.linalg.norm(e)
    a = L["azimuth"] * DEG
    side = np.cross(pad, e * math.sin(a) + np.cross(pad, e) * math.cos(a))

    def move(s, t0, t1, step, push, out=None):
        """t0 から過去の t1 へ。整数秒の点を out に入れる"""
        t = t0
        while t - t1 > 1e-9:
            nt = max(t1, math.ceil(t / step - 1e-9) * step - step)
            h = nt - t
            f = lambda q, x: np.concatenate([x[3:], accel(x[:3]) + (push(q, x) if push else 0.0)])
            k1 = f(t, s)
            k2 = f(t + h / 2, s + k1 * h / 2)
            k3 = f(t + h / 2, s + k2 * h / 2)
            k4 = f(nt, s + k3 * h)
            s = s + (k1 + 2 * k2 + 2 * k3 + k4) * h / 6
            t = nt
            if out is not None and abs(t - round(t)) < 1e-9:
                out[int(round(t))] = (s[:3], s[3:])
        return s
    res = {}
    end = move(np.concatenate([ecl_to_icrf(first[1]), ecl_to_icrf(first[2])]), tseam, off, 1.0, None, res)

    def push(x):
        flow = x[1] / (L["isp"] * 9.80665e-3)

        def f(t, s):
            r, v = s[:3], s[3:]
            u = (t - on) / (off - on)
            p, y = (x[2] + (x[3] - x[2]) * u) * DEG, (x[4] + (x[5] - x[4]) * u) * DEG
            h = np.cross(r, v)
            h /= np.linalg.norm(h)
            w = r / np.linalg.norm(r)
            d = (np.cross(h, w) * math.cos(p) + w * math.sin(p)) * math.cos(y) + h * math.sin(y)
            return x[1] / (x[0] * 1000 + flow * (off - t)) * d
        return f

    def miss(x):
        s = move(end, off, on, 10.0, push(x))
        t, o = on, []
        for tp, h, vi in L["plan"]:
            s = move(s, t, tp, 10.0, None)
            t = tp
            o += [(altitude(s[:3]) - h) / 0.3, (np.linalg.norm(s[3:]) - vi) / 0.003]
        s = move(s, t, c0, 10.0, None)
        M, _ = fixed_rot(j0 + c0 / 86400)
        q = M.T @ s[:3]
        return np.array(o + [math.asin(np.dot(q, side) / np.linalg.norm(q)) * 6378 / 15, (x[0] / L["mass"] - 1) / 0.08,
                             (x[1] / L["thrust"] - 1) / 0.03, (x[3] - x[2]) / 40, x[4] / 20, x[5] / 20])
    best = None
    for g in ((25.0, -10.0), (0.0, 0.0)):
        q = least_squares(miss, [L["mass"], L["thrust"], g[0], g[1], 0.0, 0.0], x_scale=[1, L["thrust"] * 0.05, 10, 10, 5, 5])
        if best is None or q.cost < best.cost:
            best = q
    x = best.x
    log("   launch: last burn traced back: %.2f t at cutoff, %.1f kN, pitch %.1f..%.1f, yaw %.1f..%.1f deg; cost %.2f" % (*x, best.cost))
    s = move(end, off, on, 1.0, push(x), res)
    log("   launch: at ignition alt %.2f km, %.4f km/s (plan %.2f, %.4f)" % ((altitude(s[:3]), np.linalg.norm(s[3:])) + L["plan"][0][1:]))
    move(s, on, c0, 1.0, None, res)
    return res


def build(name, fetch, log=print):
    """fetch(jd0, jd1, 間の数) → [(J2000 からの日数, 位置, 速度)]（地球中心の黄道座標 J2000, km, km/s、Horizons）。
    返り値: (地球固定の点 [(日数, 位置, 速度)], 地球中心の黄道座標の点 [(日数, 位置, 速度)])。時刻は TDB"""
    L = dict(LAUNCHES[name])
    if "pace" in L:
        k = L["pace"]
        for a in ("rows", "plan"):
            L[a] = [(t * k, h, v) for t, h, v in L[a]]
        L["burn"] = tuple(t * k for t in L["burn"])
        L["coast"] = (float(round(L["coast"][0] * k)), L["coast"][1] * k)
        L["seco"] = L["coast"][0]
    _tt_utc[0] = L.get("tt_utc", TT_UTC)
    j0 = jd(L["liftoff"]) + _tt_utc[0] / 86400   # 打ち上げ（TDB）
    T1, TJ = L["seco"], L["join"]
    traced = "burn2" in L or "burn" in L
    if traced:   # 第 1 段の燃焼停止から後は組み立てた道。下で補間するのは燃焼停止まで
        res = (upper_stage if "burn2" in L else injection)(L, j0, fetch, log)
        pre = [(j0 - J2000 + k / 86400, tuple(float(q) for q in ap.icrf_to_ecl(res[k][0])), tuple(float(q) for q in ap.icrf_to_ecl(res[k][1])))
               for k in sorted(res) if k >= TJ]
        T1 = L["coast"][0]
        coast = [(float(k),) + res[k] for k in sorted(res) if T1 <= k <= TJ]
    else:
        jseam = jd(L["seam"])
        # ---- 燃焼停止から継ぎ目までの Horizons の軌跡（1 秒ごと。速度は位置の差分から（噴射の始まりと終わりで Horizons の
        #      速度が位置の変わり方と合わない所がある））
        nsec = int(round((jseam - (j0 + TJ / 86400)) * 86400)) - 1
        ja = jseam - (nsec + 1) / 86400
        raw = fetch(ja, ja + nsec / 86400, nsec)
        assert len(raw) == nsec + 1, (len(raw), nsec)
        ts = np.array([r[0] for r in raw]) * 86400
        ps = np.array([r[1] for r in raw])
        vs = central_velocity(ts, ps)
        worst = max(np.linalg.norm(vs[i] - np.array(raw[i][2])) for i in range(len(raw)))
        log("   launch: %d points from Horizons, worst velocity mismatch %.3f km/s (replaced by the differences)" % (len(raw), worst))
        # 継ぎ目のずれ: 継ぎ目の時刻の軌道決定の解 − 計画の道を 1 秒進めた位置
        after = fetch(jseam, jseam + 2 / 86400, 2)
        a0, a1, a2 = (np.array(x[1]) for x in after)
        jump_chk = np.linalg.norm(a0 - 2 * a1 + a2)
        r, v = rk4(ecl_to_icrf(ps[-1]), ecl_to_icrf(vs[-1]), 1.0)
        D = np.array(ap.icrf_to_ecl(r))
        D = a0 - D
        log("   launch: seam %.3f km (after-seam second difference %.4f km)" % (np.linalg.norm(D), jump_chk))
        tJ, tS = ts[0], jseam * 86400 - J2000 * 86400
        pre = []
        for i in range(len(raw)):
            x = (ts[i] - tJ) / (tS - tJ)
            w, dw = x * x * (3 - 2 * x), 6 * x * (1 - x) / (tS - tJ)
            pre.append((ts[i] / 86400, tuple(ps[i] + D * w), tuple(vs[i] + D * dw)))
        # ---- 燃焼停止の状態: Horizons の軌跡の始まりから重力だけで燃焼停止まで戻す（その間も地球固定の点にする）
        r = ecl_to_icrf(ps[0])
        v = ecl_to_icrf(vs[0])
        coast = [(TJ, r, v)]
        for k in range(int(TJ - T1)):
            r, v = rk4(r, v, -1.0)
            coast.append((TJ - k - 1, r, v))
        coast.reverse()

    def fixed(sec, r, v):
        M, dM = fixed_rot(j0 + sec / 86400)
        return M.T @ r, M.T @ v + dM.T @ r
    rf1, vf1 = fixed(T1, coast[0][1], coast[0][2])
    up1 = rf1 / np.linalg.norm(rf1)
    vh1 = vf1 - up1 * np.dot(vf1, up1)
    h0 = L["origin"]
    pad = geodetic(*L["pad"], h0)
    pad_u = pad / np.linalg.norm(pad)
    east = np.cross([0, 0, 1.0], pad_u)
    east /= np.linalg.norm(east)
    R0 = float(np.linalg.norm(pad))
    az = L.get("azimuth", 90.0) * DEG
    path = Path(pad_u, east * math.sin(az) + np.cross(pad_u, east) * math.cos(az), up1, vh1 / np.linalg.norm(vh1), R0)
    h1 = float(np.linalg.norm(rf1)) - ell_radius(up1)
    log("   launch: %s alt %.1f km, ground speed %.3f km/s, inertial %.3f km/s, path %.0f km" % (
        "MECO" if traced else "SECO1", h1, np.linalg.norm(vf1), np.linalg.norm(coast[0][2]), path.L))

    def unit_at(s):
        return path.unit(min(path.L, max(0.0, s)))

    def heading_cos(s):   # 道の向きと真東のなす角の余弦（地面の自転の速さを道に沿う分に）
        u0, u1 = unit_at(s), unit_at(s + 1.0)
        d = u1 - u0 - u0 * np.dot(u1 - u0, u0)
        e = np.cross([0, 0, 1.0], u0)
        return float(np.dot(d / np.linalg.norm(d), e / np.linalg.norm(e))), u0
    # 表の慣性速度 → 地面に対する速さ（上昇角 g と道の向きで。何度か繰り返して決め、組み立てた道の慣性速度が表に合うまで
    # 目標を直す）
    rows = [q for q in L["rows"] if q[0] < T1]
    # 表の値は丸めてある（高度 1 km、速さ 0.1 km/s）ので、5 秒より近い行（SRB の 2 組の分離）は平均の 1 点を目標にする
    # （2 秒の間で丸めの差を合わせると、ありえない加速度になる）
    knots = []
    for t, h, vi in rows:
        if knots and t - knots[-1][0][-1] < 5:
            knots[-1][0].append(t)
            knots[-1][1].append((h, vi))
        else:
            knots.append(([t], [(h, vi)]))
    knots = [(sum(ts) / len(ts), sum(x[0] for x in hv) / len(hv), sum(x[1] for x in hv) / len(hv)) for ts, hv in knots]
    grid = np.linspace(0.0, T1, int(T1 * 4) + 1)
    integ = lambda y: np.concatenate([[0.0], np.cumsum((y[1:] + y[:-1]) / 2 * np.diff(grid))])
    gam = {t: 0.5 for t, _, _ in knots}
    sdist = {t: 0.0 for t, _, _ in knots}
    corr = {t: 0.0 for t, _, _ in knots}
    mid = 0.0   # 最後の行と終わりの真ん中の速さの、直線からの差（"burn2" のある時。軽くなるほど加速が強まるので、ふつう負になる）
    tilt = [0.0] * (len(knots) + 1)   # 行の間ごとの上昇角の補正（"burn2" のある時。積分した高さが表に合うように）
    for it in range(30 if traced else 12):
        vg = []
        for t, h, vi in knots:
            vi = vi + corr[t]
            c, u0 = heading_cos(sdist[t])
            ue = OMEGA_E * (ell_radius(u0) + h) * math.sqrt(1 - u0[2] ** 2) * c
            b = math.cos(gam[t]) * ue
            vg.append(-b + math.sqrt(max(0.0, b * b - ue * ue + vi * vi)))
        vt = [0.0] + [r[0] for r in knots] + [T1]
        vv_ = [0.0] + vg + [float(np.linalg.norm(vf1))]
        # 速さは、推力の無い間（表の行の速さを直線でつなぐ）とその前後で別々に補間する（燃焼停止と点火で加速度が切り替わる）
        c0, c1 = L["coast"] if not traced else (T1, T1 + 1)
        ia = [k for k in range(len(vt)) if vt[k] <= c0]
        ic = [k for k in range(len(vt)) if vt[k] >= c1]
        xa, ya = [vt[k] for k in ia], [vv_[k] for k in ia]
        if traced:
            xa.insert(-1, (xa[-2] + xa[-1]) / 2)
            ya.insert(-1, (ya[-2] + ya[-1]) / 2 + mid)
        fa = ap.pchip(xa, ya, [L.get("accel0")] + [None] * (len(xa) - 1))
        fc = ap.pchip([vt[k] for k in ic], [vv_[k] for k in ic], [None] * len(ic)) if ic else None
        vf = lambda t, fa=fa, fc=fc, vt=list(vt), vv_=list(vv_): (fa(t) if t <= c0 else fc(t) if t >= c1 else float(np.interp(t, vt, vv_)))
        vv = np.array([vf(t) for t in grid])
        path_len = integ(vv)
        pl = lambda t: float(np.interp(t, grid, path_len))
        # 上昇角: 真上へ上がる間は 90°、その後は表の行どうしの高度の差と道のりの差からの平均（時間に対して減るだけ）、
        # 燃焼停止はその時の経路角
        kt = [0.0] + [r[0] for r in knots] + [T1]
        kh = [h0] + [r[1] for r in knots] + [h1]
        gt, gv = [0.0, L["vertical"]], [math.pi / 2, math.pi / 2]
        for (ta, ha), (tb, hb) in zip(zip(kt, kh), zip(kt[1:], kh[1:])):
            gt.append((max(ta, L["vertical"]) + tb) / 2)
            gv.append(math.asin(max(-1.0, min(1.0, (hb - ha) / max(pl(tb) - pl(ta), 1e-9)))) + tilt[len(gv) - 2])
        gt.append(T1)
        gv.append(math.atan2(float(np.dot(vf1, up1)), float(np.linalg.norm(vh1))))
        for k in range(1, len(gv) - (1 if "burn" in L else 0)):   # 逆にたどった道の始まりは、水平から少し上がり直していてもよい
            gv[k] = min(gv[k], gv[k - 1])
        order = sorted(range(len(gt)), key=lambda k: gt[k])
        gt, gv = [gt[k] for k in order], [gv[k] for k in order]
        gf = ap.pchip(gt, gv, [0.0] + [None] * (len(gt) - 1))
        gg = np.array([gf(t) if t > L["vertical"] else math.pi / 2 for t in grid])
        hh = h0 + integ(vv * np.sin(gg))
        if traced:
            for k in range(len(tilt)):
                got = float(np.interp(kt[k + 1], grid, hh) - np.interp(kt[k], grid, hh))
                tilt[k] += 0.5 * (kh[k + 1] - kh[k] - got) / (pl(kt[k + 1]) - pl(kt[k]))
        dd = integ(vv * np.cos(gg) * R0 / (R0 + hh))   # 地表に沿った道のり（高い所の横の速さは地表では縮む）
        herr, derr = h1 - hh[-1], path.L - dd[-1]
        if traced:
            mid += derr / (0.55 * (T1 - knots[-1][0]))
        # 地点までの道のりとの差は、進んだ道のりの割合のなめらかな関数で割り振る（始まりと燃焼停止で速さを変えず、戻らない）
        x = dd / dd[-1]
        dd = dd + derr * x * x * (3 - 2 * x)
        et = [0.0] + [r[0] for r in knots if r[0] >= 20] + [T1]
        ev = [0.0] + [r[1] - float(np.interp(r[0], grid, hh)) for r in knots if r[0] >= 20] + [herr]
        ef = ap.pchip(et, ev, [0.0] + [None] * (len(et) - 2) + [0.0])
        hh = hh + np.array([ef(x) for x in grid])
        for t, _, vi in knots:
            gam[t] = float(gf(t))
            sdist[t] = float(np.interp(t, grid, dd))
            pos = lambda x: (lambda u: u * (ell_radius(u) + float(np.interp(x, grid, hh))))(unit_at(float(np.interp(x, grid, dd))))
            M, dM = fixed_rot(j0 + t / 86400)
            corr[t] += vi - float(np.linalg.norm(M @ ((pos(t + 0.5) - pos(t - 0.5))) + dM @ pos(t)))
    hf = lambda t: float(np.interp(t, grid, hh))
    sf = lambda t: float(np.interp(t, grid, dd))
    if traced:
        log("   launch: the speed halfway from the last row to the end is %.3f km/s from the straight line" % mid)
    log("   launch: integration missed the SECO1 altitude by %.1f km and the downrange by %.1f km" % (herr, derr))
    assert np.all(np.diff(dd) >= -1e-9), "downrange goes back"
    # ---- 地球固定の点: 発射台で待つ間（1 分ごと）、上昇（1 秒ごと）、燃焼停止から Horizons の軌跡まで（1 秒ごと）
    out = []
    for k in range(int(L["hold"] // 60), 0, -1):
        out.append((-60.0 * k, pad))
    for k in range(int(T1)):
        if k == 0:
            out.append((0.0, pad))
            continue
        uu = unit_at(sf(k))
        out.append((float(k), uu * (ell_radius(uu) + hf(k))))
    if not traced:
        # 推力の無い間は重力だけの道に: 燃焼停止の状態から重力だけで点火まで進め、点火の時の組み立てた道とのずれ（位置と速度）は、
        # 点火から第 1 回の燃焼停止までの間に 3 次式で 0 へ戻す
        c0, c1 = L["coast"]

        def inertial(t):
            def P(x):
                uu = unit_at(sf(x))
                return uu * (ell_radius(uu) + hf(x))
            M, dM = fixed_rot(j0 + t / 86400)
            return M @ P(t), M @ ((P(t + 0.25) - P(t - 0.25)) / 0.5) + dM @ P(t)
        idx = {sec: i for i, (sec, _) in enumerate(out)}
        r, v = inertial(c0)
        for k in range(int(c0) + 1, int(c1) + 1):
            r, v = rk4(r, v, 1.0)
            if k < int(c1):
                M, _ = fixed_rot(j0 + k / 86400)
                out[idx[float(k)]] = (float(k), M.T @ r)
        rc, vc = inertial(c1)
        dp, dv = r - rc, v - vc
        T = T1 - c1
        for k in range(int(c1), int(T1)):
            u = (k - c1) / T
            d = dp * (2 * u ** 3 - 3 * u * u + 1) + dv * T * (u ** 3 - 2 * u * u + u)
            M, _ = fixed_rot(j0 + k / 86400)
            out[idx[float(k)]] = (float(k), out[idx[float(k)]][1] + M.T @ d)
        log("   launch: coast %.0f-%.0f s is free flight; at ignition it differs from the built path by %.3f km and %.1f m/s" % (
            c0, c1, np.linalg.norm(dp), np.linalg.norm(dv) * 1000))
    pts = []
    for i, (sec, p) in enumerate(out):
        if sec <= 0:
            v = np.zeros(3)
        else:
            a, b = out[i - 1], out[i + 1] if i + 1 < len(out) else None
            if b is None:
                b = (T1, rf1)
            v = (b[1] - a[1]) / (b[0] - a[0])
        pts.append((sec, p, v))
    for sec, r, v in coast:
        pts.append((float(sec),) + fixed(sec, r, v))
    for t, h, vi in L["rows"]:
        k = int(t)
        p = pts[[x[0] for x in pts].index(float(k))]
        uu = p[1] / np.linalg.norm(p[1])
        M, dM = fixed_rot(j0 + t / 86400)
        vin = M @ p[2] + dM @ p[1]
        log("   launch %4d s: alt %6.1f km (plan %3d), inertial %.2f km/s (plan %.1f), downrange %6.0f km, climb %4.1f deg" % (
            t, np.linalg.norm(p[1]) - ell_radius(uu), h, np.linalg.norm(vin), vi, sf(t), math.degrees(math.asin(np.dot(p[2], uu) / np.linalg.norm(p[2])))))
    t0d = j0 - J2000
    fixed_pts = [(t0d + sec / 86400, tuple(float(x) for x in p), tuple(float(x) for x in v)) for sec, p, v in pts]
    # 燃焼停止の後の地球固定の点は Horizons の軌跡の始まりの 1 点前まで（そこからは慣性の区間）
    return fixed_pts, pre
