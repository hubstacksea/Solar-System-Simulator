#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""アルテミス計画の宇宙船オリオンの軌跡 (assets/artemis.bin) を作る。形式は assets/apollo.bin と同じ（tools/make_apollo_assets.py）。

飛行の大部分は、NASA ジョンソン宇宙センターの航法チームが求めた実際の軌道（JPL Horizons の -1023 アルテミス I・-1024 アルテミス II）を
使う。Horizons の軌道は数日ごとの軌道決定の解をつないだもので、つなぎ目で数 km〜25 km 跳び、噴射の前後の数分は補間が揺れる
（1 分ごとの速度が重力だけで進めた値から数十 m/s ずれる）。そこで、揺れていない時刻の位置（約 3 時間ごと）を通るように、地球・月・
太陽の重力（地球と月は扁平 J2 も）で積分し直す。噴射は、前後の慣性飛行の状態を 3 次エルミート曲線でつなぐ（噴射の時刻と長さは
NASA の発表。Horizons の軌道の速度の変化と合うことを確かめる）。

Horizons の軌道が始まる前（打ち上げから、アルテミス I は月への噴射の後まで、アルテミス II はオリオンが上段から離れるまで）は、
発表の値から組み立てる（推定を含む）:
  - 上段 ICPS の噴射（RL10 の推力と比推力で積分）: アルテミス I は、月への噴射を発表の長さ（約 18 分、進行方向）とし、Horizons の
    軌道の始まりから逆向きに積分して、噴射の前の軌道の遠地点・近地点を上げる噴射の前の近地点・中央の段のエンジン停止の時の高度が
    発表の値になる点火の時刻・質量・近地点を上げる噴射の長さを求める（エンジン停止の時の速さは発表と 3 m/s 以内で合う）。
    アルテミス II は、遠地点を上げる噴射の後の近地点が地表の高さ（上段を大気に落とすため）で、噴射が近地点をまたぐので、
    中央の段のエンジン停止の状態（発表の高度・距離・軌道を Horizons の軌道面に置く）から前向きに組み立て、遠地点を上げる噴射は
    推力の向きのピッチを時間に対して直線的に変えたものとして、点火の時刻・長さ・ピッチ・ヨーを Horizons の軌道の始まりの位置と
    速度に合わせる
  - 打ち上げ: 中央の段のエンジン停止の状態まで、発射台からの高度・距離・速さの発表の値（アルテミス II は SLS Reference Guide の表。
    アルテミス I は Mehta ほか 2024 と JANNAF 2024 の値と、同じ表の距離と速さ）を通る地球固定座標の道
  - 大気圏への突入: 揚抗比・質量・空気抵抗から運動方程式で解き、傾け角（バンク角）で発表の場所へ届かせる。アルテミス I は
    大気の上層で跳ね返るスキップ突入（突入点の状態・跳ね返りの最高高度・パラシュートと着水の位置は Orion Artemis I Entry
    Performance, AAS 24-174 の値）。アルテミス II は、突入点から着水点までの距離の発表の値（1,956 statute miles）で着水点を決める

出典: JPL Horizons（-1023, -1024, 301, 10）。NASA の各ミッションのプレスキット、ブログ、SLS Reference Guide（Artemis II）、
Orion Reference Guide、AAS 24-174、JANNAF 2024（Artemis I SLS performance）、Mehta ほか 2024（SciTech, SLS base aerothermal）。
いずれも米国政府の著作物。

使い方: python3 tools/make_artemis_assets.py <作業ディレクトリ> [出力先=assets] [号 ...]
（号（1, 2）を指定するとその号だけ計算し直す。none なら計算し直さずに書き出すだけ。Horizons の結果と計算した飛行を作業ディレクトリに
キャッシュする。tools/make_apollo_assets.py の関数を使うので、NumPy が必要）
"""
import datetime
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_apollo_assets as ap   # noqa: E402
from make_apollo_assets import (B_EARTH as E, MU_E, RE, FT, DEG, Track, Ephem, add_inertial, add_burn, burn,   # noqa: E402
                                to_fixed, unit_ll, earth_radius, geodetic_to_geocentric, pchip, GroundPath,
                                surface_motion, still, earth_fixed_to_icrf, rho, report, ENG_MAIN, ENG_RCS)

TT_UTC = 69.184       # TT − UTC 秒（2017 年から変わらない。tools/make_apollo_assets.py の式は 1973 年までしか扱わない）
MI = 1.609344         # statute mile → km
LBF = 4.4482216       # N
G0 = 9.80665


class Flight(ap.Flight):
    """make_apollo_assets.Flight と同じ。時刻の TT − UTC だけ 2022 年以降の値に"""

    def jd(self, get):
        u = self.get0 + get / 86400
        return u, u + TT_UTC / 86400


def utc_get(F, y, mo, d, h, mi, s=0.0):
    """UTC の時刻 → 打ち上げからの秒"""
    return (ap.jd_utc(y, mo, d, h, mi, s) - F.get0) * 86400


def get_str(F, get):
    t = datetime.datetime(2000, 1, 1, 12) + datetime.timedelta(days=F.get0 - ap.J2000 + get / 86400)
    return t.strftime("%m-%d %H:%M:%S")


def orbit_alt(r, v):
    """地球中心の状態の、接触軌道の近地点・遠地点の高度 km（赤道半径から）"""
    rn, vn = np.linalg.norm(r), np.linalg.norm(v)
    a = 1 / (2 / rn - vn * vn / MU_E)
    h = np.linalg.norm(np.cross(r, v))
    e = math.sqrt(max(0.0, 1 - h * h / (MU_E * a)))
    return a * (1 - e) - RE, a * (1 + e) - RE


# ---------------------------------------------------------------- Horizons の軌道
class Orion:
    """Horizons の 1 分ごとの状態（地球中心 ICRF）。clean[k]: 前後 4 分に補間の揺れやつなぎ目がない点"""

    def __init__(self, F, work, cmd, jd0, jd1):
        e = Ephem(work, cmd, jd0 + TT_UTC / 86400, jd1 + TT_UTC / 86400, "1m")
        self.g = (e.t - TT_UTC / 86400 - F.get0) * 86400
        self.p, self.v = e.p, e.v
        n = len(self.g)
        bad = np.zeros(n, bool)
        for k in range(n - 1):
            r1, v1 = F.propagate(self.p[k], self.v[k], E, self.g[k], self.g[k + 1])
            if np.linalg.norm(self.v[k + 1] - v1) > 3e-5 or np.linalg.norm(self.p[k + 1] - r1) > 3e-3:
                bad[k] = bad[k + 1] = True
        self.clean = np.array([not bad[max(0, k - 4):k + 5].any() for k in range(n)])
        report("Horizons %s: %d points %s .. %s, clean %d" % (cmd, n, get_str(F, self.g[0]), get_str(F, self.g[-1]), int(self.clean.sum())))

    def state(self, k):
        return self.g[k], self.p[k].copy(), self.v[k].copy()

    def anchors(self, t0, t1, spacing=3 * 3600.0):
        """t0〜t1 の揺れていない点を、ほぼ spacing 秒ごとに（両端にいちばん近いものを含む）"""
        ks = [k for k in range(len(self.g)) if t0 <= self.g[k] <= t1 and self.clean[k]]
        if not ks:
            return []
        out = [ks[0]]
        for k in ks[1:]:
            if self.g[k] - self.g[out[-1]] >= spacing:
                out.append(k)
        if out[-1] != ks[-1]:
            if self.g[ks[-1]] - self.g[out[-1]] < spacing / 3 and len(out) > 1:
                out[-1] = ks[-1]
            else:
                out.append(ks[-1])
        return out


def coast_through(F, trk, H, ks, r0=None, v0=None, g0=None):
    """揺れていない点 ks（Horizons の番号）を順に通る慣性飛行。始まりは (g0, r0, v0)（無ければ ks[0] の状態）。
    各区間は始まりの速度を直して次の点を通す（make_apollo_assets.coast）。終わりの状態を返す"""
    if g0 is None:
        g0, r0, v0 = H.state(ks[0])
        ks = ks[1:]
    for k in ks:
        g1, r1, _ = H.state(k)
        if g1 <= g0 + 1:
            continue
        r0, v0, _ = ap.coast(F, trk, E, g0, r0, v0, g1, r1)
        g0 = g1
    return g0, r0, v0


def coast_to(F, trk, g0, r0, v0, g1, record=True):
    """g0 から g1 まで（逆向きも可）重力だけで進める。record なら軌跡に加える（時刻の順に）"""
    r, v, pts = F.propagate(r0, v0, E, g0, g1, record=True)
    if record:
        add_inertial(F, trk, E, pts if g1 >= g0 else pts[::-1])
    return r, v


# ---------------------------------------------------------------- 上段 ICPS の噴射（逆向きに積分）
def icps_burn_back(F, r1, v1, t1, T, m1, thrust, isp, step=2.0, pitch=0.0):
    """噴射の終わり t1 の状態から、長さ T 秒の噴射（推力 thrust N、比推力 isp 秒、進行方向から軌道面の中で上へ pitch rad）の
    前の状態へ逆向きに積分する。
    m1 は終わりの質量 kg。返り値: 始まりの状態と、時刻の順の点 [(t, r, v)] と推力の加速度 [(t, a km/s²)]"""
    mdot = thrust / (isp * G0)
    n = max(2, int(math.ceil(T / step)))
    h = -T / n
    t, r, v = t1, r1.copy(), v1.copy()

    def tdir(rr, vv):
        u = vv / np.linalg.norm(vv)
        n = rr - u * np.dot(rr, u)
        return u * math.cos(pitch) + n / np.linalg.norm(n) * math.sin(pitch)

    def acc(tt, rr, vv):
        m = m1 + mdot * (t1 - tt)
        return F.accel(rr, F.jd(tt)[1], E) + tdir(rr, vv) * thrust / m / 1000
    pts, thr = [(t, r.copy(), v.copy())], [(t, tdir(r, v) * thrust / m1 / 1000)]
    for _ in range(n):
        k1v, k1r = acc(t, r, v), v
        k2v, k2r = acc(t + h / 2, r + k1r * h / 2, v + k1v * h / 2), v + k1v * h / 2
        k3v, k3r = acc(t + h / 2, r + k2r * h / 2, v + k2v * h / 2), v + k2v * h / 2
        k4v, k4r = acc(t + h, r + k3r * h, v + k3v * h), v + k3v * h
        r = r + (k1r + 2 * k2r + 2 * k3r + k4r) * h / 6
        v = v + (k1v + 2 * k2v + 2 * k3v + k4v) * h / 6
        t += h
        pts.append((t, r.copy(), v.copy()))
        thr.append((t, tdir(r, v) * thrust / (m1 + mdot * (t1 - t)) / 1000))
    return r, v, pts[::-1], thr[::-1]


def solve(fun, x0, steps, tol=1e-3, iters=30):
    """fun(x) = 0 となる x（ニュートン法、差分のヤコビ行列）。x0, steps は同じ長さの列"""
    x = np.array(x0, float)
    for _ in range(iters):
        f = np.array(fun(x))
        if np.max(np.abs(f)) < tol:
            break
        J = np.zeros((len(f), len(x)))
        for j in range(len(x)):
            d = np.zeros(len(x))
            d[j] = steps[j]
            J[:, j] = (np.array(fun(x + d)) - f) / steps[j]
        dx = np.linalg.lstsq(J, f, rcond=None)[0]
        k = np.max(np.abs(dx) / (np.array(steps) * 20))   # 1 回に差分の幅の 20 倍まで
        x = x - dx / max(1.0, k)
    return x


# ---------------------------------------------------------------- 打ち上げ（地球固定座標）
PAD_39B = (28.6272, -80.6209)   # 39B 発射台（測地緯度・経度）


def sls_ascent(F, trk, rows, get_meco, r_meco, v_meco, hold_from=-3 * 3600.0):
    """発射台から中央の段のエンジン停止まで。rows: [(打ち上げからの秒, 高度 km, 進んだ道のり km, 地面に対する速さ km/s)]。
    SLS Reference Guide の表の「進んだ距離」は道のり（55 秒で 8.2 km・高度 7.85 km。その後の増え方も表の速さと合う）。
    行どうしの高度の差と道のりの差から区間ごとの平均の上昇角を求め、上昇角を時間に対して単調に補間して（打ち上げは真上、
    エンジン停止はその時の経路角）、表の速さと掛けて高度と地表に沿った距離を積分する。エンジン停止の高度と地点までの距離との
    差は、両端で速さが変わらない形で全体に割り振る。道は地表に沿って、エンジン停止の地点で地面に対する速度の向きに接する
    （GroundPath）"""
    rf1, vf1 = to_fixed(F, E, get_meco, r_meco, v_meco)
    up1 = rf1 / np.linalg.norm(rf1)
    vh1 = vf1 - up1 * np.dot(vf1, up1)
    latc = geodetic_to_geocentric(PAD_39B[0])
    pad_u = unit_ll(latc, PAD_39B[1])
    path = GroundPath(up1, pad_u, -vh1 / np.linalg.norm(vh1), RE)   # エンジン停止の地点から発射台へ逆にたどる道
    lat1 = math.asin(up1[2]) / DEG
    R1 = earth_radius(lat1)
    h1 = float(np.linalg.norm(rf1)) - R1
    # 発射塔を離れる 7 秒までは真上（表の 7 秒の道のりは 0.1 マイルに丸めてあり、角度を決められない）
    knots = [(r[0], r[1], r[2]) for r in rows[:-1] if r[0] >= 7]
    gt, gv = [0.0, knots[0][0]], [math.pi / 2, math.pi / 2]
    for (ta, ha, pa), (tb, hb, pb) in zip(knots, knots[1:]):
        gt.append((ta + tb) / 2)
        gv.append(math.asin(max(-1.0, min(1.0, (hb - ha) / max(pb - pa, 1e-9)))))
    gt.append(get_meco)
    gv.append(math.atan2(float(np.dot(vf1, up1)), float(np.linalg.norm(vh1))))
    for k in range(1, len(gv)):   # 上昇角は減るだけ（表の丸めで増える区間は前の値に）
        gv[k] = min(gv[k], gv[k - 1])
    gf = pchip(gt, gv, [0.0] + [None] * (len(gt) - 1))
    vt = [0.0] + [r[0] for r in rows[:-1] if r[3] is not None] + [get_meco]
    vs = [0.0] + [r[3] for r in rows[:-1] if r[3] is not None] + [float(np.linalg.norm(vf1))]
    vf = pchip(vt, vs, [0.0] + [None] * (len(vt) - 1))
    grid = np.linspace(0.0, get_meco, int(get_meco * 4) + 1)
    vv = np.array([vf(t) for t in grid])
    gg = np.array([gf(t) for t in grid])
    integ = lambda y: np.concatenate([[0.0], np.cumsum((y[1:] + y[:-1]) / 2 * np.diff(grid))])
    hh, dd = integ(vv * np.sin(gg)), integ(vv * np.cos(gg))
    u = grid / get_meco
    w = 3 * u * u - 2 * u ** 3
    herr, derr = h1 - hh[-1], path.L - dd[-1]
    dd = dd + derr * w
    # 高度は表の各行の高度を通るように、行ごとの差を単調な 3 次補間でつないで足す（両端は上昇率を変えない）
    et = [0.0] + [r[0] for r in rows[:-1] if r[0] >= 20] + [get_meco]
    ev = [0.0] + [r[1] - float(np.interp(r[0], grid, hh)) for r in rows[:-1] if r[0] >= 20] + [herr]
    ef = pchip(et, ev, [0.0] + [None] * (len(et) - 2) + [0.0])
    hh = hh + np.array([ef(x) for x in grid])
    hf = lambda t: float(np.interp(t, grid, hh))
    sf = lambda t: float(np.interp(t, grid, dd))
    report("ascent: MECO lat %.3f lon %.3f alt %.1f km, ground speed %.3f km/s (inertial %.3f), downrange %.0f km; "
           "integration missed the altitude by %.1f km and the downrange by %.1f km" % (
               lat1, math.atan2(up1[1], up1[0]) / DEG, h1, np.linalg.norm(vf1), np.linalg.norm(v_meco), path.L, herr, derr))
    for r in rows[:-1]:
        report("   ascent %6.1f s  alt %7.2f km (table %7.2f)  downrange %7.1f km  climb %.0f deg" % (
            r[0], hf(r[0]), r[1], sf(r[0]), math.degrees(gf(r[0]))))

    def r_of(t):
        u = path.unit(path.L - sf(t))
        lat = math.asin(u[2]) / DEG
        return earth_radius(lat) + hf(t)
    pad_pos = pad_u * earth_radius(latc)
    trk.add(E, 1, still(hold_from, 0.0, pad_pos))
    pts = surface_motion(F, E, 0.0, get_meco, lambda s: path.unit(path.L - s), sf, r_of)
    pts[0] = (0.0, pad_pos, np.zeros(3))
    pts[-1] = (get_meco, rf1, vf1)
    trk.add(E, 1, pts)
    add_burn(trk, -6.0, get_meco)   # RS-25 は打ち上げの 6 秒前に始動
    # 確かめ: 途中の地面に対する速さ
    for row in rows[:-1]:
        k = min(range(len(pts)), key=lambda j: abs(pts[j][0] - row[0]))
        report("   check %6.1f s: speed %.3f km/s (table %s)" % (row[0], np.linalg.norm(pts[k][2]), "%.3f" % row[3] if row[3] else "-"))


# ---------------------------------------------------------------- 大気圏への突入
CM_AREA = math.pi * 2.515 ** 2   # 耐熱シールドの直径 16.5 ft（5.03 m）
CM_CD = 1.3


def fly_entry(F, r0, v0, g0, mass, ld, bank_of, h_stop, record=False, step=1.0, dens=1.0):
    """突入点の状態（地球中心 ICRF）から、傾け角 bank_of(秒, 高度 km, 上昇率 km/s) で、高度 h_stop km まで（地球の自転で
    回る大気に対する速度で空気の力を求める。4 次のルンゲ・クッタ）"""
    beta = mass / (CM_CD * CM_AREA)
    wi = earth_fixed_to_icrf(F.jd(g0)[0]) @ np.array([0, 0, ap.OMEGA_E])
    flat = 1 / 298.257
    t, r, v = g0, r0.copy(), v0.copy()
    out, gmax, hmax_skip, falling = [], 0.0, -1.0, False

    def alt(rr):
        n = np.linalg.norm(rr)
        return n - 6378.137 * (1 - flat * (rr[2] / n) ** 2)

    def acc(tt, rr, vv):
        n = np.linalg.norm(rr)
        h = alt(rr)
        g = -MU_E * rr / n ** 3
        va = vv - np.cross(wi, rr)
        sp = np.linalg.norm(va) * 1000
        dmag = 0.5 * dens * rho(h) * sp * sp / beta / 1000
        dv = -va / np.linalg.norm(va)
        upv = rr / n
        lv = upv - dv * np.dot(upv, dv)
        lv /= np.linalg.norm(lv)
        side = np.cross(dv, lv)
        b = bank_of(tt - g0, h, float(np.dot(vv, upv)))
        return g + dv * dmag + (lv * math.cos(b) + side * math.sin(b)) * dmag * ld, dmag * math.sqrt(1 + ld * ld)
    while True:
        a1, gl = acc(t, r, v)
        gmax = max(gmax, gl / 9.80665e-3)
        h = alt(r)
        vr = float(np.dot(v, r)) / np.linalg.norm(r)
        if vr < 0:
            falling = True
        elif falling is False and t > g0 + 30:
            pass
        if t > g0 + 60 and vr > 0:
            hmax_skip = max(hmax_skip, h)
        if record:
            out.append((t, r.copy(), v.copy()))
        if h < h_stop or t - g0 > 3000:
            return t, r, v, out, gmax, hmax_skip
        k1v, k1r = a1, v
        k2v, k2r = acc(t + step / 2, r + k1r * step / 2, v + k1v * step / 2)[0], v + k1v * step / 2
        k3v, k3r = acc(t + step / 2, r + k2r * step / 2, v + k2v * step / 2)[0], v + k2v * step / 2
        k4v, k4r = acc(t + step, r + k3r * step, v + k3v * step)[0], v + k3v * step
        r = r + (k1r + 2 * k2r + 2 * k3r + k4r) * step / 6
        v = v + (k1v + 2 * k2v + 2 * k3v + k4v) * step / 6
        t += step


def miss_of(F, g_end, r_end, target, ei_u):
    """着いた所（地球中心 ICRF）と目標（測地緯度, 経度）の、突入点から目標への大円に沿った距離と横のずれ km"""
    rf = earth_fixed_to_icrf(F.jd(g_end)[0]).T @ r_end
    u = rf / np.linalg.norm(rf)
    tgt = unit_ll(geodetic_to_geocentric(target[0]), target[1])
    nrm = np.cross(ei_u, tgt)
    nrm /= np.linalg.norm(nrm)
    full = math.acos(np.dot(ei_u, tgt))
    side = math.asin(np.dot(u, nrm))
    along = math.atan2(np.dot(u, np.cross(nrm, ei_u)), np.dot(u, ei_u))
    return (along - full) * RE, side * RE


def entry_orion(F, trk, g_ei, r_ei, v_ei, target, h_drogue, get_drogue, get_main, h_main, get_splash, mass, ld, skip_apogee=None, dens=1.0):
    """突入から着水まで。傾け角は 3 つの値: 最初の上昇率が負から正に変わるまで b1（スキップ突入では跳ね返りの最高高度
    skip_apogee km に合わせる。直接の突入では 0 = 揚力を真上）、その後 b2（目標までの距離に合わせる）、途中の trev 秒で左右を
    入れ替える（横のずれを合わせる）"""
    ei_f = earth_fixed_to_icrf(F.jd(g_ei)[0]).T @ r_ei
    ei_u = ei_f / np.linalg.norm(ei_f)

    def bank_fn(b1, b2, trev, sgn, trev2=1e9):
        st = {"phase": 0}   # 0: 最初の降下, 1: 跳ね返って上昇, 2: 2 度目の降下

        def f(s, h, vr):
            if st["phase"] == 0 and vr > 0 and s > 20:
                st["phase"] = 1
            elif st["phase"] == 1 and vr < 0:
                st["phase"] = 2
            b = b1 if skip_apogee is not None and st["phase"] < 2 else b2
            return sgn * (b if s < trev or s >= trev2 else -b)
        return f

    def run(b1, b2, trev, sgn=1, record=False, trev2=1e9):
        return fly_entry(F, r_ei, v_ei, g_ei, mass, ld, bank_fn(b1, b2, trev, sgn, trev2), h_drogue, record, dens=dens)
    b1 = 0.0
    if skip_apogee is not None:
        lo, hi = 0.0, math.pi / 2   # 傾けるほど揚力の上向きが減り、跳ね返りが低い
        for _ in range(16):
            mid = (lo + hi) / 2
            hm = run(mid, mid, 1e9)[5]
            lo, hi = (mid, hi) if hm > skip_apogee else (lo, mid)
        b1 = (lo + hi) / 2
        report("   entry: first-pass bank %.1f deg -> skip apogee %.1f km (record %.1f)" % (b1 / DEG, run(b1, b1, 1e9)[5], skip_apogee))

    def along(b2, trev, sgn, trev2=1e9):
        t, r, v, _, _, _ = run(b1, b2, trev, sgn, trev2=trev2)
        return miss_of(F, t, r, target, ei_u)

    def solve_b2(trev, sgn, trev2=1e9):
        lo, hi = 0.0, math.pi * 0.95   # 傾けるほど手前に落ちる
        for _ in range(13):
            mid = (lo + hi) / 2
            lo, hi = (mid, hi) if along(mid, trev, sgn, trev2)[0] > 0 else (lo, mid)
        return (lo + hi) / 2
    # 左右を入れ替える時刻と最初に倒す向き: 50 秒ごとに試し、横のずれが最も小さいもの（距離はそれぞれで合わせる）。
    # 最後にその前後を 10 秒ごとに
    best = None
    for sgn in (1, -1):
        for trev in np.arange(0.0, 1000.0, 50.0):
            b2 = solve_b2(trev, sgn)
            m = along(b2, trev, sgn)
            if best is None or math.hypot(*m) < math.hypot(*best[0]):
                best = (m, b2, trev, sgn)
    for trev in np.arange(max(0.0, best[2] - 40), best[2] + 41, 10.0):
        b2 = solve_b2(trev, best[3])
        m = along(b2, trev, best[3])
        if math.hypot(*m) < math.hypot(*best[0]):
            best = (m, b2, trev, best[3])
    trev, sgn = best[2], best[3]
    # 2 度目の入れ替え（横のずれの残りを合わせる）
    trev2 = 1e9
    for t2 in np.arange(trev + 50, 1000.0, 20.0):
        b2 = solve_b2(trev, sgn, t2)
        m = along(b2, trev, sgn, t2)
        if math.hypot(*m) < math.hypot(*best[0]):
            best, trev2 = (m, b2, trev, sgn), t2
    b2 = best[1]
    t, r, v, pts, gmax, hsk = run(b1, b2, trev, sgn, record=True, trev2=trev2)
    report("entry: bank %.1f then %.1f deg (side %+d), reverse +%.0f s and +%.0f s, at drogue +%.0f s (record +%.0f), miss %.1f / %.1f km, max %.2f g, skip %.1f km" % (
        b1 / DEG, b2 / DEG, sgn, trev, min(trev2, 9999), t - g_ei, get_drogue - g_ei, best[0][0], best[0][1], gmax, hsk))
    # 地球固定に直して加える（ドローグを開く時刻のずれは、突入からの時間を伸び縮みさせて合わせる）
    scale = (get_drogue - g_ei) / (t - g_ei)
    fpts = []
    for (tt, rr, vv) in pts:
        rf, vf = to_fixed(F, E, tt, rr, vv)
        fpts.append((g_ei + (tt - g_ei) * scale, rf, vf / scale))
    trk.add(E, 1, fpts)
    # パラシュート（make_apollo_assets.entry と同じ）: ドローグを開いた所から着水点へ。主パラシュートを開く時刻と高度、着水の時刻を通る
    g0, rf0, vf0 = fpts[-1]
    up0 = rf0 / np.linalg.norm(rf0)
    vh = vf0 - up0 * np.dot(vf0, up0)
    splash_u = unit_ll(geodetic_to_geocentric(target[0]), target[1])
    path = GroundPath(up0, splash_u, vh / np.linalg.norm(vh), RE)
    Rs = earth_radius(geodetic_to_geocentric(target[0]))
    h0 = np.linalg.norm(rf0) - Rs
    hf = pchip([g0, get_main, get_splash], [h0, h_main, 0.0], [float(np.dot(vf0, up0)), None, -0.0077])
    v0h = float(np.linalg.norm(vh))
    tau = 20.0
    total = v0h * tau * (1 - math.exp(-(get_splash - g0) / tau))
    s_of = lambda tt: path.L * (v0h * tau * (1 - math.exp(-(tt - g0) / tau))) / total if total > 0 else 0.0
    report("chute: drift %.2f km" % path.L)
    trk.add(E, 1, surface_motion(F, E, g0, get_splash, path.unit, s_of, lambda tt: Rs + hf(tt)))
    trk.add(E, 1, still(get_splash, get_splash + 3600.0, splash_u * Rs))


def to_altitude(F, r, v, g, h_km):
    """慣性飛行で、地球の楕円体からの高度が h_km になる時刻と状態（下降中）"""
    flat = 1 / 298.257

    def alt(rr):
        n = np.linalg.norm(rr)
        return n - 6378.137 * (1 - flat * (rr[2] / n) ** 2)
    step = 10.0
    while alt(r) > h_km:
        r2, v2 = F.propagate(r, v, E, g, g + step)
        if alt(r2) < h_km:
            if step < 0.01:
                break
            step /= 4
            continue
        r, v, g = r2, v2, g + step
    return g, r, v


# ---------------------------------------------------------------- 噴射の記録
def orion_burns(F, trk, H, plan, t_end=None):
    """Horizons の軌道に沿って、噴射 plan [(点火 GET, 長さ 秒, エンジン)] の前後をつなぐ。各噴射の前後の揺れていない点から
    噴射の時刻まで重力で進め、点火と停止の状態をエルミート曲線でつなぐ（噴射の前後の慣性飛行は、揺れていない点を約 3 時間ごとに
    通る）。t_end までの点を使い、最後の揺れていない点の状態を返す。最初の揺れていない点の状態も返す"""
    t_end = H.g[-1] if t_end is None else t_end
    edges = [H.g[0]] + [x for b in plan for x in (b[0], b[0] + b[1])] + [t_end]
    first = None
    for i in range(len(plan) + 1):
        a, b = edges[2 * i], edges[2 * i + 1]
        # この慣性飛行の区間の揺れていない点（噴射の前後 10 分は除く）
        ks = []
        for mg in (600, 240, 60):   # 噴射の前後の余白（短い区間は狭める）
            ks = H.anchors(a + (mg if i > 0 else 0), b - (mg if i < len(plan) else 0))
            if ks:
                break
        if not ks and i == 0:
            ks = [0]   # 最初の噴射までが短い（アルテミス II は Horizons の軌道の始まりの 30 秒後に上段から離れる）
        if not ks:   # 揺れていない点がない短い区間: 真ん中の点
            ks = [int(np.argmin(np.abs(H.g - (a + b) / 2)))]
        if not ks:
            raise SystemExit("no clean anchor between %s and %s" % (get_str(F, a), get_str(F, b)))
        gk, rk, vk = H.state(ks[0])
        if i == 0:
            first = (gk, rk, vk)
            g, r, v = gk, rk, vk
        else:
            # 噴射の停止の状態: 最初の揺れていない点から重力で逆向きに進めたもの。噴射はその状態へつなぐ
            rc, vc = F.propagate(rk, vk, E, gk, a)
            ign, T, eng = plan[i - 1]
            rp, vp = F.propagate(r, v, E, ign, a)   # 噴射しなかった場合（重力の分を除いた速度の変化を見る）
            dvb = 1000 * np.linalg.norm(vc - vp)
            report("burn %s  %5.1f s  dv %7.2f m/s (%.3f m/s2)" % (get_str(F, ign), T, dvb, dvb / max(T, 1e-6)))
            burn_eng(F, trk, ign, r, v, a, rc, vc, eng)
            coast_to(F, trk, a, rc, vc, gk)   # 停止から最初の揺れていない点まで（その点へ戻る）
            g, r, v = gk, rk, vk
        g, r, v = coast_through(F, trk, H, ks[1:], r, v, g)
        if i < len(plan):
            r, v = coast_to(F, trk, g, r, v, plan[i][0])
            g = plan[i][0]
    return first, (g, r, v)


def burn_eng(F, trk, g0, r0, v0, g1, r1, v1, eng):
    """噴射（エンジンを指定）。make_apollo_assets.burn と同じで、エンジンの種類だけ plan の値にする"""
    n0 = len(trk.burns)
    burn(F, trk, E, g0, r0, v0, g1, r1, v1)
    if len(trk.burns) > n0:
        b = trk.burns[-1]
        trk.burns[-1] = (b[0], b[1], eng) + tuple(b[3:])


# ---------------------------------------------------------------- 打ち上げから Horizons の軌道まで（逆向きに組み立てる）
RL10B2 = (24750 * LBF, 465.5)    # ICPS の RL10B-2（アルテミス I）: 推力 N、比推力 秒（SLS Reference Guide、L3Harris）
RL10C2 = (24750 * LBF, 460.9)    # RL10C-2（アルテミス II）


def icps_phase(F, g_anchor, r_anchor, v_anchor, ign1, ign2, meco_get, engine, cons, T2=None, x0=(1100.0, 30.0), free_ign=False):
    """上段 ICPS の 2 回の噴射（ign1: 近地点を上げる噴射、ign2: 遠地点を上げる噴射か月への噴射の点火 GET）を、Horizons の軌道の
    始まりの状態から逆向きに求める。求めるのは 2 回目の噴射の長さ・終わりの質量と 1 回目の噴射の長さで、cons の発表の値に合わせる
    （"apo2" / "peri2": 2 回目の前の軌道の遠地点・近地点、"peri1": 1 回目の前の近地点、"meco": エンジン停止の時の高度 km）。
    T2 を与えると 2 回目の噴射の長さはその値にし、代わりに点火の時刻を求める（ign2 は初めの値）。free_ign なら長さと点火の時刻の
    両方を求める。
    返り値: エンジン停止の状態と、時刻の順に加える部品（慣性飛行と噴射）"""
    thrust, isp = engine
    mdot = thrust / (isp * G0)

    def run(x):
        if free_ign:
            i2, T, m1, Tp = ign2 + x[0], x[1], x[2] * 1000, x[3]
        elif T2 is not None:
            i2, T, m1, Tp = ign2 + x[0], T2, x[1] * 1000, x[2]
        else:
            i2, T, m1, Tp = ign2, x[0], x[1] * 1000, x[2]
        rc2, vc2 = F.propagate(r_anchor, v_anchor, E, g_anchor, i2 + T)
        r2, v2, pts2, thr2 = icps_burn_back(F, rc2, vc2, i2 + T, T, m1, thrust, isp)
        rc1, vc1 = F.propagate(r2, v2, E, i2, ign1 + Tp)
        r1, v1, pts1, thr1 = icps_burn_back(F, rc1, vc1, ign1 + Tp, Tp, m1 + mdot * T, thrust, isp, step=0.5)
        rm, vm = F.propagate(r1, v1, E, ign1, meco_get)
        return dict(T=T, m1=m1, Tp=Tp, i2=i2, r2=r2, v2=v2, pts2=pts2, thr2=thr2, rc2=rc2, vc2=vc2, r1=r1, v1=v1, pts1=pts1, thr1=thr1,
                    rc1=rc1, vc1=vc1, rm=rm, vm=vm)

    def alt(F, r, get):
        rf, _ = to_fixed(F, E, get, r, np.zeros(3))
        return np.linalg.norm(rf) - earth_radius(math.asin(rf[2] / np.linalg.norm(rf)) / DEG)

    def resid(x):
        s = run(x)
        out = []
        pe2, apo2 = orbit_alt(s["r2"], s["v2"])
        pe1, _ = orbit_alt(s["r1"], s["v1"])
        for k, val in cons.items():
            out.append({"apo2": apo2, "peri2": pe2, "peri1": pe1, "meco": alt(F, s["rm"], meco_get)}[k] - val)
        return out
    if free_ign:
        x = solve(resid, [0.0, x0[0], x0[1], 25.0], [2.0, 2.0, 0.1, 0.5], tol=0.05)
    else:
        x = solve(resid, [x0[0] if T2 is None else 0.0, x0[1], 25.0], [2.0, 0.1, 0.5], tol=0.05)
    res_x = resid(x)
    s = run(x)
    ign2 = s["i2"]
    pe2, apo2 = orbit_alt(s["r2"], s["v2"])
    pe2b, apo2b = orbit_alt(s["rc2"], s["vc2"])
    pe1, apo1 = orbit_alt(s["r1"], s["v1"])
    pe1b, apo1b = orbit_alt(s["rc1"], s["vc1"])
    T, m1, Tp = s["T"], s["m1"], s["Tp"]
    report("ICPS burn 2: ignition %s, %.1f s, end mass %.0f kg (start %.0f kg), dv %.1f m/s, orbit %.1f x %.1f -> %.1f x %.1f km" % (
        get_str(F, ign2), T, m1, m1 + mdot * T, isp * G0 * math.log((m1 + mdot * T) / m1), pe2, apo2, pe2b, apo2b))
    m0 = m1 + mdot * T
    report("ICPS burn 1: ignition %s, %.1f s, dv %.1f m/s, orbit %.1f x %.1f -> %.1f x %.1f km" % (
        get_str(F, ign1), Tp, isp * G0 * math.log((m0 + mdot * Tp) / m0), pe1, apo1, pe1b, apo1b))
    report("   constraints: %s -> residuals %s" % (cons, ["%.2f" % e for e in res_x]))
    return (s["rm"], s["vm"]), [("coast", meco_get, s["rm"], s["vm"], ign1), ("burn", ign1, ign1 + Tp, s["pts1"], s["thr1"]),
                                ("coast", ign1 + Tp, s["rc1"], s["vc1"], ign2), ("burn", ign2, ign2 + T, s["pts2"], s["thr2"]),
                                ("coast", ign2 + T, s["rc2"], s["vc2"], g_anchor)]


def icps_burn_fwd(F, r0, v0, t0, T, m0, thrust, isp, step=0.5):
    """長さ T 秒の噴射（進行方向）を前向きに積分する。返り値: 終わりの状態、点、推力の加速度"""
    mdot = thrust / (isp * G0)
    n = max(2, int(math.ceil(T / step)))
    h = T / n
    t, r, v = t0, r0.copy(), v0.copy()

    def acc(tt, rr, vv):
        return F.accel(rr, F.jd(tt)[1], E) + vv / np.linalg.norm(vv) * thrust / (m0 - mdot * (tt - t0)) / 1000
    pts, thr = [(t, r.copy(), v.copy())], [(t, v / np.linalg.norm(v) * thrust / m0 / 1000)]
    for _ in range(n):
        k1v, k1r = acc(t, r, v), v
        k2v, k2r = acc(t + h / 2, r + k1r * h / 2, v + k1v * h / 2), v + k1v * h / 2
        k3v, k3r = acc(t + h / 2, r + k2r * h / 2, v + k2v * h / 2), v + k2v * h / 2
        k4v, k4r = acc(t + h, r + k3r * h, v + k3v * h), v + k3v * h
        r = r + (k1r + 2 * k2r + 2 * k3r + k4r) * h / 6
        v = v + (k1v + 2 * k2v + 2 * k3v + k4v) * h / 6
        t += h
        pts.append((t, r.copy(), v.copy()))
        thr.append((t, v / np.linalg.norm(v) * thrust / (m0 - mdot * (t - t0)) / 1000))
    return r, v, pts, thr


def icps_burn_steer(F, r0, v0, t0, T, m0, thrust, isp, p0, p1, y0, step=2.0):
    """長さ T 秒の噴射を前向きに積分する。推力の向きは進行方向から、軌道面の中で上へ p0 + p1 (t − t0)/T rad、軌道面の外へ y0 rad
    （上段の誘導の向きは公表されていないので、時間に対して直線的に変わるピッチで近似する）"""
    mdot = thrust / (isp * G0)
    n = max(2, int(math.ceil(T / step)))
    h = T / n
    t, r, v = t0, r0.copy(), v0.copy()

    def tdir(tt, rr, vv):
        u = vv / np.linalg.norm(vv)
        up = rr - u * np.dot(rr, u)
        up /= np.linalg.norm(up)
        side = np.cross(u, up)
        p = p0 + p1 * (tt - t0) / T
        return (u * math.cos(p) + up * math.sin(p)) * math.cos(y0) + side * math.sin(y0)

    def acc(tt, rr, vv):
        return F.accel(rr, F.jd(tt)[1], E) + tdir(tt, rr, vv) * thrust / (m0 - mdot * (tt - t0)) / 1000
    pts, thr = [(t, r.copy(), v.copy())], [(t, tdir(t, r, v) * thrust / m0 / 1000)]
    for _ in range(n):
        k1v, k1r = acc(t, r, v), v
        k2v, k2r = acc(t + h / 2, r + k1r * h / 2, v + k1v * h / 2), v + k1v * h / 2
        k3v, k3r = acc(t + h / 2, r + k2r * h / 2, v + k2v * h / 2), v + k2v * h / 2
        k4v, k4r = acc(t + h, r + k3r * h, v + k3v * h), v + k3v * h
        r = r + (k1r + 2 * k2r + 2 * k3r + k4r) * h / 6
        v = v + (k1v + 2 * k2v + 2 * k3v + k4v) * h / 6
        t += h
        pts.append((t, r.copy(), v.copy()))
        thr.append((t, tdir(t, r, v) * thrust / (m0 - mdot * (t - t0)) / 1000))
    return r, v, pts, thr


def meco_from_table(F, normal, get, alt, down_km, peri, apo):
    """中央の段のエンジン停止の状態を、発表の高度・発射台からの距離・軌道（近地点・遠地点の高度 km）と、軌道面の法線から作る。
    位置は、発射台をその時刻の軌道面に写した点から、軌道面に沿って down_km 先（地上の距離の発表の値を角度に）。速度は軌道の値から、
    上昇中（経路角が正）とする"""
    u_, _ = F.jd(get)
    latc = geodetic_to_geocentric(PAD_39B[0])
    P = earth_fixed_to_icrf(u_) @ (unit_ll(latc, PAD_39B[1]) * earth_radius(latc))
    n = normal / np.linalg.norm(normal)
    u0 = P - n * np.dot(P, n)
    u0 /= np.linalg.norm(u0)
    w = np.cross(n, u0)
    th = down_km / RE
    u = u0 * math.cos(th) + w * math.sin(th)
    rn = earth_radius(math.asin(u[2]) / DEG) + alt
    rp, ra = RE + peri, RE + apo
    a = (rp + ra) / 2
    e = (ra - rp) / (ra + rp)
    vv = math.sqrt(MU_E * (2 / rn - 1 / a))
    fpa = math.acos(min(1.0, math.sqrt(MU_E * a * (1 - e * e)) / (rn * vv)))
    return u * rn, vv * (math.cos(fpa) * np.cross(n, u) + math.sin(fpa) * u)


def add_parts(F, trk, parts):
    for p in parts:
        if p[0] == "coast":
            _, g0, r0, v0, g1 = p
            coast_to(F, trk, g0, r0, v0, g1)
        else:
            _, g0, g1, pts, thr = p
            add_inertial(F, trk, E, pts)
            add_burn(trk, g0, g1, thr)
            b = trk.burns[-1]
            trk.burns[-1] = (b[0], b[1], ENG_MAIN) + tuple(b[3:])


def ascent_report(F, r, v, get):
    rf, vf = to_fixed(F, E, get, r, v)
    pe, apo = orbit_alt(r, v)
    up = rf / np.linalg.norm(rf)
    lat = math.asin(up[2]) / DEG
    report("MECO %s: alt %.1f km, ground speed %.4f km/s, inertial %.4f km/s, orbit %.1f x %.1f km, lat %.2f lon %.2f" % (
        get_str(F, get), np.linalg.norm(rf) - earth_radius(lat), np.linalg.norm(vf), np.linalg.norm(v), pe, apo, lat,
        math.atan2(up[1], up[0]) / DEG))


# ---------------------------------------------------------------- 飛行ごと
AUX = 4   # オリオンの補助エンジン（8 基、各 490 N。主エンジンと同じく機体の向きを変えて噴く）


def artemis1(work):
    """アルテミス I（2022 年 11 月 16 日 06:47:44 UTC 打ち上げ。無人で月を遠くから逆向きに回る軌道へ）"""
    F = Flight(work, (2022, 11, 16, 6, 47, 44.0), 26.0)
    trk = Track("Orion")
    H = Orion(F, work, "-1023", ap.jd_utc(2022, 11, 16, 8, 47), ap.jd_utc(2022, 12, 11, 17, 19))
    U = lambda *a: utc_get(F, *a)
    # オリオンの噴射: 時刻は NASA のブログとプレスキット（中部・東部時間を UTC に）。Horizons の軌道の速度の変化の位置で確かめた
    # （遠い逆行軌道に入る噴射は、ブログの 1 つが「4:52 p.m. CST」と書くが、Horizons の速度の変化は 21:52 UTC で、EST が正しい）。
    # 長さは発表の値。発表のない噴射は、Horizons の軌道の速度の変化を補助エンジン 8 基（約 0.17 m/s²）か姿勢制御の噴射口で割った長さ
    OMS = ENG_MAIN
    plan = [
        (U(2022, 11, 16, 14, 35, 15), 200.0, AUX),   # 外向きの軌道修正 1（MET 7:47:31。35 m/s）
        (U(2022, 11, 17, 11, 32, 0), 2.0, AUX),      # 外向きの軌道修正 2（6:32 a.m. EST）
        (U(2022, 11, 20, 12, 12, 0), 5.0, AUX),      # 外向きの軌道修正 3
        (U(2022, 11, 21, 6, 43, 30), 2.0, AUX),      # 外向きの軌道修正 4
        (U(2022, 11, 21, 12, 44, 0), 150.0, OMS),    # 月の近くを通る噴射（7:44 a.m. EST、2 分 30 秒）
        (U(2022, 11, 22, 6, 2, 0), 5.9, AUX),        # 外向きの軌道修正 5（12:02 a.m. CST、5.9 秒）
        (U(2022, 11, 24, 21, 52, 0), 16.0, AUX),     # 外向きの軌道修正 6
        (U(2022, 11, 25, 21, 52, 10), 88.0, OMS),    # 遠い逆行軌道に入る噴射（4:52 p.m. EST、1 分 28 秒、363 ft/s）
        (U(2022, 11, 30, 21, 54, 0), 80.0, AUX),     # 軌道の保持の噴射
        (U(2022, 12, 1, 21, 53, 0), 105.0, OMS),     # 遠い逆行軌道を離れる噴射（4:53 p.m. EST、1 分 45 秒、454 ft/s）
        (U(2022, 12, 2, 3, 54, 0), 5.0, ENG_RCS),    # 帰りの軌道修正 1（9:54 p.m. CST、5 秒）
        (U(2022, 12, 4, 16, 43, 0), 3.0, AUX),       # 帰りの軌道修正 2（10:43 a.m. CST）
        (U(2022, 12, 5, 10, 43, 0), 4.0, AUX),       # 帰りの軌道修正 3
        (U(2022, 12, 5, 16, 43, 0), 207.0, OMS),     # 月の近くを通る帰りの噴射（11:43 a.m. EST、3 分 27 秒）
        (U(2022, 12, 10, 20, 20, 0), 9.0, AUX),      # 帰りの軌道修正 5
        (U(2022, 12, 11, 12, 20, 0), 8.0, ENG_RCS),  # 帰りの軌道修正 6（6:20 a.m. CST、8 秒）
    ]
    # 打ち上げ〜ICPS: 中央の段のエンジン停止は 8 分 1 秒（JANNAF 2024。高度 161.7 km、地面に対して 7,796.74 m/s、軌道 1,801 x
    # 29.4 km）。近地点を上げる噴射は MET 0:52:56、月への噴射は MET 1:29:27 から約 18 分（プレスキット、JANNAF）
    k0 = H.anchors(H.g[0], plan[0][0] - 600)[0]
    g_a, r_a, v_a = H.state(k0)
    meco = 481.0
    (rm, vm), parts = icps_phase(F, g_a, r_a, v_a, 3176.0, 5367.0, meco, RL10B2, {"apo2": 1801.0, "peri1": 29.4, "meco": 161.7}, T2=1080.0)
    ascent_report(F, rm, vm, meco)
    # 上昇: Mehta ほか 2024 の値（最大動圧 43,000 ft、固体ロケットの切り離し T+132 秒 158,000 ft、脱出塔を捨てる T+210 秒 288,000 ft）。
    # 発射台からの距離は、同じ SLS のアルテミス II の表（SLS Reference Guide）の、その時刻の値（推定）
    # 速さもアルテミス II の表のその時刻の値、421 秒の行（最大の加速度）は高度・道のりも含めてアルテミス II の表の値（推定。
    # 固体ロケットの切り離しの直前の「約 4,000 mph」は NASA の発表）
    MPH = MI / 3600
    rows = [(7.0, 468 * FT, 0.1 * MI, 70 * MPH), (55.0, 25745 * FT, 5.1 * MI, 710 * MPH), (71.0, 43000 * FT, 9.1 * MI, 1041 * MPH),
            (132.0, 158000 * FT, 47.0 * MI, 3010 * MPH), (210.0, 288000 * FT, 128.0 * MI, 4530 * MPH),
            (421.0, 431633 * FT, 605 * MI, 13207 * MPH), (meco, None, 860.0 * MI, None)]
    sls_ascent(F, trk, rows, meco, rm, vm)
    add_parts(F, trk, parts)
    # Horizons の軌道（噴射を含む）。最後は機械船を切り離す前の 16:30 UTC まで
    _, (g, r, v) = orion_burns(F, trk, H, plan, U(2022, 12, 11, 16, 30, 0))
    # 突入点（AAS 24-174 の表 1: 高度 400,000 ft、測地緯度 -25.82847°、経度 -120.08071°、慣性速度 36,062.6568 ft/s、
    # 経路角 -5.66367°、方位角 4.65389°。時刻はブログの 11:20:14 a.m. CST）。司令船を持ち上げる噴射（機械船を切り離した後。
    # Horizons の速度の変化から 17:03:40 UTC ごろ）で突入点の位置へ
    g_ei = U(2022, 12, 11, 17, 20, 14)
    r_ei_rec, v_ei_rec = state_geodetic(F, g_ei, -25.82847, -120.08071, 400000 * FT, 36062.6568 * FT, -5.66367, 4.65389)
    rp, vp = F.propagate(r, v, E, g, g_ei)
    report("EI check: coast from last anchor misses the record by %.1f km, speed %.4f vs %.4f km/s" % (
        np.linalg.norm(rp - r_ei_rec), np.linalg.norm(vp), np.linalg.norm(v_ei_rec)))
    g_raise = U(2022, 12, 11, 17, 3, 40)
    r1, v1 = coast_to(F, trk, g, r, v, g_raise)
    v1b = F.shoot(r1, v1, E, g_raise, g_ei, r_ei_rec)
    report("CM raise burn: %.2f m/s" % (1000 * np.linalg.norm(v1b - v1)))
    rb, vb = F.propagate(r1, v1b, E, g_raise, g_raise + 20)
    burn_eng(F, trk, g_raise, r1, v1, g_raise + 20, rb, vb, ENG_RCS)
    r_e, v_e = coast_to(F, trk, g_raise + 20, rb, vb, g_ei)
    report("EI: speed %.4f km/s (record %.4f), flight path %.3f deg (record -5.664), position %.2f km from the record" % (
        np.linalg.norm(v_e), 36062.6568 * FT, 90 - math.degrees(math.acos(np.dot(r_e, v_e) / np.linalg.norm(r_e) / np.linalg.norm(v_e))),
        np.linalg.norm(r_e - r_ei_rec)))
    # 突入（AAS 24-174）: 跳ね返りの最高高度 287.4 kft、ドローグ・パラシュート 22,274 ft（北緯 27.34817°・西経 118.12188°）、
    # 主パラシュート 6,352 ft、着水（北緯 27.34852°・西経 118.10181°）。時刻はブログ（ドローグ 11:36:06、主パラシュート 11:37:26 CST）と
    # Horizons の着水 17:40:30 UTC。突入は表の状態から（速度は計算の 2.6 m/s 上）。質量は司令船の打ち上げの時 20,500 lb と着水の時
    # 18,200 lb（Orion Reference Guide）の間（推定）、揚抗比は 0.27（推定）、大気の密度は標準大気の 0.9 倍（AAS 24-174 の航法の推定）
    entry_orion(F, trk, g_ei, r_ei_rec, v_ei_rec, (27.34852, -118.10181), 22274 * FT, U(2022, 12, 11, 17, 36, 6), U(2022, 12, 11, 17, 37, 26),
                6352 * FT, U(2022, 12, 11, 17, 40, 30), 19350 * 0.4536, 0.27, skip_apogee=287400 * FT, dens=0.9)
    return "Artemis I", F, [trk]


def state_geodetic(F, get, lat, lon, alt, vel, fpa, az):
    """測地緯度・経度・高度 km、慣性速度 km/s・経路角・方位角（測地の地平に対して）→ 地球中心 ICRF"""
    u, _ = F.jd(get)
    ME = earth_fixed_to_icrf(u)
    a, f = 6378.137, 1 / 298.257223563
    e2 = f * (2 - f)
    la, lo = lat * DEG, lon * DEG
    N = a / math.sqrt(1 - e2 * math.sin(la) ** 2)
    pf = np.array([(N + alt) * math.cos(la) * math.cos(lo), (N + alt) * math.cos(la) * math.sin(lo), (N * (1 - e2) + alt) * math.sin(la)])
    up = np.array([math.cos(la) * math.cos(lo), math.cos(la) * math.sin(lo), math.sin(la)])
    east = np.array([-math.sin(lo), math.cos(lo), 0.0])
    north = np.cross(up, east)
    fp, h = fpa * DEG, az * DEG
    vf = vel * (math.sin(fp) * up + math.cos(fp) * (math.cos(h) * north + math.sin(h) * east))
    return ME @ pf, ME @ vf


def artemis2(work):
    """アルテミス II（2026 年 4 月 1 日 22:35:12 UTC 打ち上げ。4 人が乗り、月の裏を回って帰る）"""
    F = Flight(work, (2026, 4, 1, 22, 35, 12.0), 10.0)
    trk = Track("Orion")
    H = Orion(F, work, "-1024", ap.jd_utc(2026, 4, 2, 1, 59), ap.jd_utc(2026, 4, 10, 23, 50))
    U = lambda *a: utc_get(F, *a)
    OMS = ENG_MAIN
    # 噴射: 時刻は NASA のブログと Horizons の説明、長さは発表の値。上段から離れた後の手動操縦の試験の間の小さな噴射は、Horizons の
    # 速度の変化（離れた後の約 6 分で 1.2 m/s、終わりの約 6 分で 2.0 m/s）をまとめたもの
    plan = [
        (U(2026, 4, 2, 1, 59, 30), 360.0, ENG_RCS),  # 上段から離れて手動操縦の試験（MET 3:24:18）
        (U(2026, 4, 2, 3, 3, 30), 330.0, ENG_RCS),   # 試験の終わり、離れていく
        (U(2026, 4, 2, 3, 25, 0), 120.0, AUX),       # 上段から離れる噴射（MET 4:50、約 2 分）
        (U(2026, 4, 2, 12, 8, 40), 43.0, AUX),       # 近地点を上げる噴射（43 秒）
        (U(2026, 4, 2, 23, 49, 39), 350.0, OMS),     # 月への噴射（7:49 p.m. EDT、5 分 50 秒）
        (U(2026, 4, 6, 3, 3, 17), 18.0, AUX),        # 外向きの軌道修正（11:03 p.m. EDT、18 秒）
        (U(2026, 4, 8, 0, 3, 30), 15.0, ENG_RCS),    # 帰りの軌道修正 1（8:03 p.m. EDT、15 秒）
        (U(2026, 4, 10, 2, 53, 0), 9.0, AUX),        # 帰りの軌道修正 2（10:53 p.m. EDT、9 秒）
        (U(2026, 4, 10, 18, 53, 0), 8.0, AUX),       # 帰りの軌道修正 3（2:53 p.m. EDT、8 秒）
    ]
    # 打ち上げ〜ICPS: 遠地点を上げる噴射の後の軌道は近地点が地表（プレスキットの表「43,730 x 0 statute miles」。上段を大気に
    # 落とすため）で、噴射は近地点をまたいで約 20 分続く。上段の誘導の向きが分からず、逆向きの積分では決まらないので、前向きに
    # 組み立てる。中央の段のエンジン停止 8:06（SLS Reference Guide の表: 高度 511,884 ft、発射台から 885 mi、軌道 1,381 x 17 mi）を
    # Horizons の軌道面に置き、近地点を上げる噴射（MET 0:49:50、Horizons の説明）で近地点を 185 km に（長さを求める）。遠地点を上げる
    # 噴射は、推力の向きのピッチを時間に対して直線的に変えたものとし、点火の時刻・長さ・ピッチ・ヨーを、Horizons の軌道の始まりの
    # 位置と速度に合うように求める。質量は、上段の満載 72,197 lb、オリオン（打ち上げの時 78,000 lb から脱出塔 17,000 lb を除く）、
    # アダプター 1,800 lb（SLS Reference Guide、Orion Reference Guide。推定を含む）
    g_a, r_a, v_a = H.state(0)
    th, isp = RL10C2
    mdot = th / (isp * G0)
    rr, vv = F.propagate(r_a, v_a, E, g_a, 7000.0)
    meco = 486.0
    rm, vm = meco_from_table(F, np.cross(rr, vv), meco, 511884 * FT, 885 * MI, 17 * MI, 1381 * MI)
    ascent_report(F, rm, vm, meco)
    m0 = (72197 + 61000 + 1800) * 0.4536
    i1 = 2990.0
    r1, v1 = F.propagate(rm, vm, E, meco, i1)
    Tp = solve(lambda x: [orbit_alt(*icps_burn_fwd(F, r1, v1, i1, x[0], m0, th, isp)[:2])[0] - 185.0], [30.0], [0.5], tol=0.01)[0]
    r2, v2, pts1, thr1 = icps_burn_fwd(F, r1, v1, i1, Tp, m0, th, isp)
    report("ICPS perigee raise: %.1f s, dv %.1f m/s, orbit %.1f x %.1f -> %.1f x %.1f km" % (
        Tp, isp * G0 * math.log(m0 / (m0 - mdot * Tp)), *orbit_alt(r1, v1), *orbit_alt(r2, v2)))
    m_arb = m0 - mdot * Tp

    def arb(x, record=False):
        d, T, p0, p1, y0 = x
        ign = 6477.0 + d
        rs, vs = F.propagate(r2, v2, E, i1 + Tp, ign)
        rc, vc, pts, thr = icps_burn_steer(F, rs, vs, ign, T, m_arb, th, isp, p0, p1, y0, step=2.0 if record else 4.0)
        re, ve = F.propagate(rc, vc, E, ign + T, g_a)
        return (re, ve) if not record else (ign, T, rs, vs, rc, vc, pts, thr, re, ve)
    x = solve(lambda x: list(arb(x)[0] - r_a) + list((arb(x)[1] - v_a) * 1000), [0.0, 1150.0, 0.2, 0.2, 0.0],
              [2.0, 2.0, 0.01, 0.01, 0.002], tol=0.1, iters=40)
    ign2, T2, rs, vs, rc, vc, pts2, thr2, re, ve = arb(x, record=True)
    report("ICPS apogee raise: ignition %s (MET %.0f s), %.1f s, pitch %.1f -> %.1f deg, yaw %.2f deg, dv %.0f m/s, end mass %.0f kg, "
           "orbit %.1f x %.1f -> %.1f x %.1f km; at the Horizons start %.2f km / %.2f m/s off" % (
               get_str(F, ign2), ign2, T2, x[2] / DEG, (x[2] + x[3]) / DEG, x[4] / DEG, isp * G0 * math.log(m_arb / (m_arb - mdot * T2)),
               m_arb - mdot * T2, *orbit_alt(rs, vs), *orbit_alt(rc, vc), np.linalg.norm(re - r_a), 1000 * np.linalg.norm(ve - v_a)))
    MPH = MI / 3600
    rows = [(7.0, 468 * FT, 0.1 * MI, 70 * MPH), (55.0, 25745 * FT, 5.1 * MI, 710 * MPH), (71.0, 43795 * FT, 9.1 * MI, 1041 * MPH),
            (124.0, 139757 * FT, 39 * MI, 2989 * MPH), (128.0, 148384 * FT, 43 * MI, 3006 * MPH), (208.0, 286146 * FT, 126 * MI, 4487 * MPH),
            (421.0, 431633 * FT, 605 * MI, 13207 * MPH), (481.0, 502630 * FT, 860 * MI, 17261 * MPH), (meco, None, 885 * MI, None)]
    sls_ascent(F, trk, rows, meco, rm, vm)
    coast_to(F, trk, meco, rm, vm, i1)
    add_parts(F, trk, [("burn", i1, i1 + Tp, pts1, thr1)])
    coast_to(F, trk, i1 + Tp, r2, v2, ign2)
    add_parts(F, trk, [("burn", ign2, ign2 + T2, pts2, thr2)])
    ap.coast_blend(F, trk, E, ign2 + T2, rc, vc, g_a, r_a)   # 残りの差（0.2 km ほど）を Horizons の軌道の始まりまでに滑らかに
    _, (g, r, v) = orion_burns(F, trk, H, plan, U(2026, 4, 10, 23, 20, 0))
    # 機械船の切り離し 23:33、司令船を持ち上げる噴射 23:36（19 秒、3.0 m/s）。Horizons の最後の点（23:48:51 UTC）の位置を通す
    g_raise = U(2026, 4, 10, 23, 36, 40)
    gL, rL, _ = H.state(len(H.g) - 1)
    r1, v1 = coast_to(F, trk, g, r, v, g_raise)
    v1b = F.shoot(r1, v1, E, g_raise, gL, rL)
    report("CM raise burn: %.2f m/s" % (1000 * np.linalg.norm(v1b - v1)))
    rb, vb = F.propagate(r1, v1b, E, g_raise, g_raise + 19)
    burn_eng(F, trk, g_raise, r1, v1, g_raise + 19, rb, vb, ENG_RCS)
    coast_to(F, trk, g_raise + 19, rb, vb, gL)
    rL2, vL2 = F.propagate(rb, vb, E, g_raise + 19, gL)
    g_ei, r_e, v_e = to_altitude(F, rL2, vL2, gL, 400000 * FT)
    coast_to(F, trk, gL, rL2, vL2, g_ei)
    report("EI %s (NASA 7:53 p.m. EDT = 23:53 UTC), speed %.4f km/s, flight path %.3f deg" % (
        get_str(F, g_ei), np.linalg.norm(v_e), 90 - math.degrees(math.acos(np.dot(r_e, v_e) / np.linalg.norm(r_e) / np.linalg.norm(v_e)))))
    # 着水点: 突入点から 1,956 statute miles（NASA のブログ）先、突入の時の進む向きの大円上（推定）
    rf, vf = to_fixed(F, E, g_ei, r_e, v_e)
    u0 = rf / np.linalg.norm(rf)
    vh = vf - u0 * np.dot(vf, u0)
    th = 1956 * MI / RE
    tgt = u0 * math.cos(th) + vh / np.linalg.norm(vh) * math.sin(th)
    lat_t = math.atan(math.tan(math.asin(tgt[2])) / (1 - 1 / 298.257) ** 2) / DEG
    lon_t = math.atan2(tgt[1], tgt[0]) / DEG
    report("splashdown target %.3f N %.3f E" % (lat_t, lon_t))
    # 突入（ブログ）: ドローグ・パラシュート 23,400 ft（8:03 p.m. EDT）、主パラシュート 5,400 ft（8:04 p.m.）、着水 8:07 p.m. EDT。
    # 秒は発表がないので 0 秒とする。質量は司令船の打ち上げの時 22,900 lb と着水の時 20,500 lb（Orion Reference Guide）の間（推定）
    entry_orion(F, trk, g_ei, r_e, v_e, (lat_t, lon_t), 23400 * FT, U(2026, 4, 11, 0, 3, 0), U(2026, 4, 11, 0, 4, 0),
                5400 * FT, U(2026, 4, 11, 0, 7, 0), 21700 * 0.4536, 0.27)
    return "Artemis II", F, [trk]


MISSIONS = {"1": artemis1, "2": artemis2}


def main():
    """使い方: make_artemis_assets.py <作業ディレクトリ> [出力先] [号 ...]（号を指定するとその号だけ計算し直す。none なら書き出すだけ）"""
    import pickle
    work = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else "assets"
    keys = sys.argv[3:] or list(MISSIONS)
    if keys == ["none"]:
        keys = []
    os.makedirs(work, exist_ok=True)
    for key in keys:
        print("== Artemis", key, flush=True)
        flight = MISSIONS[key](work)
        with open(os.path.join(work, "artemis_%s.pkl" % key), "wb") as f:
            pickle.dump(flight, f)
    flights = []
    for key in MISSIONS:
        path = os.path.join(work, "artemis_%s.pkl" % key)
        if os.path.exists(path):
            with open(path, "rb") as f:
                flights.append(pickle.load(f))
    flights.sort(key=lambda fl: fl[1].get0)
    ap.write(os.path.join(out, "artemis.bin"), flights)


if __name__ == "__main__":
    main()
