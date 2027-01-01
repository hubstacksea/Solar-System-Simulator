#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""スプートニク 1 号（1957-10-04）の道を、公表されている値から計算する。計算の仕組みは vostok1_path.py（同じ発射台・同じ系統のロケット）のものを使う。

公表値: 打ち上げ 19:28:34 UTC、補助ロケットの分離 116.38 秒、エンジン停止 295.4 秒、分離 314.5 秒、離昇の重さ 267 t・推力 398 t、
  軌道 223 x 950 km・傾き 65.10°・周期 96.20 分（russianspaceweb.com の sputnik_mission・sputnik_lv）
推定: 上昇中の機首の上げ方（いちばんなめらかなもの）、段ごとの推力と燃料の配分
単独で実行すると、assets/probes.bin の "Sputnik 1" だけを計算し直して入れ替える（ほかの軌跡は 1 ビットも変えない）。
"""
import importlib.util
import datetime
import hashlib
import json
import math
import os
import struct

import numpy as np
from scipy.integrate import solve_ivp
from scipy.optimize import least_squares

import probes_codec
_s = importlib.util.spec_from_file_location("vostok1_for_sputnik", os.path.join(os.path.dirname(os.path.abspath(__file__)), "vostok1_path.py"))
V = importlib.util.module_from_spec(_s)   # 設定を書き換えて使うので、ボストークの計算とは別の写しを読む
_s.loader.exec_module(V)

HERE = os.path.dirname(os.path.abspath(__file__))
NAME = "Sputnik 1"
D = math.pi / 180
Z0 = .0275            # 球の中心は地面から 27.5 m（推定）
# 秒の原点は 1957-10-04 00:00 UT
V.JD0 = 2436115.5
V.T0 = T0 = V.T(19, 28, 34)
V.TB1, V.TF, V.TA, V.TE = 116.38, 1e9, 295.4, 295.4
V.B, V.A, V.C = (971. * 4, 306., 250.), (900., 308., 241.), (1e-9, 300., 300.)
V.MB_DRY, V.MA_DRY, V.MF, V.ME_DRY, V.MP, V.ME = 14.8, 7.0, .1, 0., .0836, 0.
V.MA, V.MB = V.fl(V.A) * V.TA, V.fl(V.B) * V.TB1
V.RES0 = 267 - (V.MB_DRY + V.MA_DRY + V.MF + V.MP + V.MA + V.MB)
V.KN = np.array([0, 12, 35, 70, 116.38, 180, 240, 295.4])
RP, RA, INC = 6378.137 + 223, 6378.137 + 950, 65.10


def ascent():
    a, e = (RP + RA) / 2, (RA - RP) / (RA + RP)

    def miss(z):
        y = V.fly(z, 4.0)
        _, _, g, i, aa, ee = V.elem(y)
        p = np.diff(z[2:]) / np.diff(V.KN[2:])
        return np.concatenate([[(aa * (1 - ee) - RP) / 1, (aa * (1 + ee) - RA) / 4, (g - .15) / .05, (i - INC) / .01], np.diff(p) * 1.0, [(z[0] - .3) / 2]])
    q = least_squares(miss, [.1, 34.6, 72, 48, 32, 20, 10, 2.], diff_step=2e-3, max_nfev=30, x_scale=[.2, .5, 5, 5, 5, 5, 5, 5],
                      bounds=([-2, 30] + [-25] * 6, [2, 40] + [90] * 6))
    o = []
    V.fly(q.x, 1.0, o)
    y = o[-1][1]
    R, v, g, i, aa, ee = V.elem(y)
    print("residual mass %.1f t, scale %.2f" % (V.RES0, q.x[0]), "pitch", np.round(q.x[1:], 1))
    print("cutoff: cost %.3f h %.1f km v %.4f km/s gamma %.2f, orbit %.0f x %.0f km, inc %.2f, period %.2f min" % (
        q.cost, V.geo(y[:3], T0 + V.TE)[2], v, g, aa * (1 - ee) - 6378.137, aa * (1 + ee) - 6378.137, i, 2 * math.pi * math.sqrt(aa ** 3 / V.MU) / 60))
    return [(T0 + k[0], k[1]) for k in o]


def track():
    up = ascent()
    s = solve_ivp(V.acc, (up[-1][0], T0 + 2.2 * 5772), up[-1][1], args=(300.,), rtol=1e-9, atol=1e-8, dense_output=True)
    q = up[:-1]
    t = up[-1][0]
    while t < s.t[-1]:
        q.append((t, s.sol(t)))
        t += 15
    P = []
    for t, y in q:
        x = t - T0
        w = min(1, x / 110)
        f = V.fix(y[:3], t)
        P.append([t, f + V.up_(f) * Z0 * (1 - w * w * (3 - 2 * w)), V.fv(y[:3], y[3:], t)])
    for i in range(1, len(P) - 1):
        if P[i][0] - T0 < 112:
            P[i][2] = ((P[i + 1][1] - P[i][1]) / (P[i + 1][0] - P[i][0]) + (P[i][1] - P[i - 1][1]) / (P[i][0] - P[i - 1][0])) / 2
    P[0][2] = np.zeros(3)
    A = np.array([[a[0], *a[1], *a[2]] for a in P])
    keep, i, n = [0], 0, len(A)

    def ok(i, j):
        if j - i < 2:
            return True
        a, b = A[i], A[j]
        h = b[0] - a[0]
        x = A[i + 1:j]
        u = ((x[:, 0] - a[0]) / h)[:, None]
        p = (2 * u**3 - 3 * u * u + 1) * a[1:4] + (u**3 - 2 * u * u + u) * h * a[4:7] + (3 * u * u - 2 * u**3) * b[1:4] + (u**3 - u * u) * h * b[4:7]
        return np.abs(p - x[:, 1:4]).max() < .002
    while i < n - 1:
        j = i + 1
        while j + 1 < n and A[j + 1, 0] - A[i, 0] <= (3 if A[i, 0] - T0 < 130 else 90) and ok(i, j + 1):
            j += 1
        keep.append(j)
        i = j
    m = A[keep]
    return np.vstack([[m[0, 0] - 120, *m[0, 1:4], 0, 0, 0], m])


def delta_t():
    """アプリの ΔT（1941〜1961 年の式。Espenak & Meeus）"""
    t = 1957.757 - 1950
    return 29.07 + .407 * t - t * t / 233 + t**3 / 2547


def blob():
    day0 = (datetime.datetime(1957, 10, 4) - datetime.datetime(2000, 1, 1, 12)).total_seconds() / 86400
    d = track()
    print(NAME, len(d), "points, delta T %.2f s" % delta_t())
    return struct.pack("<32sI", NAME.encode(), 1) + struct.pack("<i6dI", 3 | 0x20000, *([0] * 6), len(d)) + b"".join(
        struct.pack("<4d3f", day0 + (r[0] + delta_t()) / 86400, *r[1:]) for r in d)


def main():
    path = os.path.join(HERE, "..", "assets", "probes.bin")
    raw = probes_codec.decode(open(path, "rb").read())
    n = struct.unpack_from("<I", raw, 0)[0]
    at, parts = 4, []
    for _ in range(n):
        a = at
        nm, ns = struct.unpack_from("<32sI", raw, at)
        at += 36
        for _ in range(ns):
            b = struct.unpack_from("<i", raw, at)[0]
            hl = 56 + (8 if b & 0x10000 else 0)
            at += hl + 44 * struct.unpack_from("<I", raw, at + hl - 4)[0]
        parts.append((nm.split(b"\0")[0].decode(), raw[a:at]))
    parts = [p for p in parts if p[0] != NAME]
    k = [p[0] for p in parts].index("Vostok 1")
    enc = probes_codec.encode(struct.pack("<I", len(parts) + 1) + b"".join(p[1] for p in parts[:k]) + blob() + b"".join(p[1] for p in parts[k:]))
    with open(path, "wb") as f:
        f.write(enc)
    side = os.path.join(HERE, "probe_blends.json")
    j = json.load(open(side))
    j["probes_sha256"] = hashlib.sha256(enc).hexdigest()
    with open(side, "w") as f:
        json.dump(j, f, indent=0)
    print("wrote", len(enc), "bytes")


if __name__ == "__main__":
    main()
