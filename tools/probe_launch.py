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
TT_UTC = 69.184                         # TT − UTC 秒（2017 年から変わらない）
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
}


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
    M = lambda j: ap.earth_fixed_to_icrf(j - TT_UTC / 86400)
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


def build(name, fetch, log=print):
    """fetch(jd0, jd1, 間の数) → [(J2000 からの日数, 位置, 速度)]（地球中心の黄道座標 J2000, km, km/s、Horizons）。
    返り値: (地球固定の点 [(日数, 位置, 速度)], 地球中心の黄道座標の点 [(日数, 位置, 速度)])。時刻は TDB"""
    L = LAUNCHES[name]
    j0 = jd(L["liftoff"]) + TT_UTC / 86400   # 打ち上げ（TDB）
    jseam = jd(L["seam"])
    T1, TJ = L["seco"], L["join"]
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
    path = Path(pad_u, east, up1, vh1 / np.linalg.norm(vh1), R0)
    h1 = float(np.linalg.norm(rf1)) - ell_radius(up1)
    log("   launch: SECO1 alt %.1f km, ground speed %.3f km/s, inertial %.3f km/s, path %.0f km" % (
        h1, np.linalg.norm(vf1), np.linalg.norm(coast[0][2]), path.L))

    def unit_at(s):
        return path.unit(min(path.L, max(0.0, s)))

    def heading_cos(s):   # 道の向きと真東のなす角の余弦（地面の自転の速さを道に沿う分に）
        u0, u1 = unit_at(s), unit_at(s + 1.0)
        d = u1 - u0 - u0 * np.dot(u1 - u0, u0)
        e = np.cross([0, 0, 1.0], u0)
        return float(np.dot(d / np.linalg.norm(d), e / np.linalg.norm(e))), u0
    # 表の慣性速度 → 地面に対する速さ（上昇角 g と道の向きで。何度か繰り返して決め、組み立てた道の慣性速度が表に合うまで
    # 目標を直す）
    rows = L["rows"]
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
    for it in range(12):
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
        c0, c1 = L["coast"]
        ia = [k for k in range(len(vt)) if vt[k] <= c0]
        ic = [k for k in range(len(vt)) if vt[k] >= c1]
        fa = ap.pchip([vt[k] for k in ia], [vv_[k] for k in ia], [None] * len(ia))
        fc = ap.pchip([vt[k] for k in ic], [vv_[k] for k in ic], [None] * len(ic))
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
            gv.append(math.asin(max(-1.0, min(1.0, (hb - ha) / max(pl(tb) - pl(ta), 1e-9)))))
        gt.append(T1)
        gv.append(math.atan2(float(np.dot(vf1, up1)), float(np.linalg.norm(vh1))))
        for k in range(1, len(gv)):
            gv[k] = min(gv[k], gv[k - 1])
        order = sorted(range(len(gt)), key=lambda k: gt[k])
        gt, gv = [gt[k] for k in order], [gv[k] for k in order]
        gf = ap.pchip(gt, gv, [0.0] + [None] * (len(gt) - 1))
        gg = np.array([gf(t) if t > L["vertical"] else math.pi / 2 for t in grid])
        hh = h0 + integ(vv * np.sin(gg))
        dd = integ(vv * np.cos(gg) * R0 / (R0 + hh))   # 地表に沿った道のり（高い所の横の速さは地表では縮む）
        herr, derr = h1 - hh[-1], path.L - dd[-1]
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
    for t, h, vi in rows:
        k = int(t)
        p = pts[[x[0] for x in pts].index(float(k))]
        uu = p[1] / np.linalg.norm(p[1])
        M, dM = fixed_rot(j0 + t / 86400)
        vin = M @ p[2] + dM @ p[1]
        log("   launch %4d s: alt %6.1f km (plan %3d), inertial %.2f km/s (plan %.1f), downrange %6.0f km, climb %4.1f deg" % (
            t, np.linalg.norm(p[1]) - ell_radius(uu), h, np.linalg.norm(vin), vi, sf(t), math.degrees(gf(t))))
    t0d = j0 - J2000
    fixed_pts = [(t0d + sec / 86400, tuple(float(x) for x in p), tuple(float(x) for x in v)) for sec, p, v in pts]
    # 燃焼停止の後の地球固定の点は Horizons の軌跡の始まりの 1 点前まで（そこからは慣性の区間）
    return fixed_pts, pre
