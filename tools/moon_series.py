#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""シミュレータの月の式（src/app/bodies.h の MoonGeoPos。Meeus 47 章と長期の補正、歳差）を NumPy で同じに計算する。
tools/make_probe_assets.py が、この式と Horizons の月の差の軌跡（MOON_FIX）を作るのに使う。係数の表は src/app/bodies.h から読む。
式を変えたら、ここも同じに変えて軌跡を作り直す（違うと tools/run_checks.py の ephem の月が外れる）
"""
import os
import re

import numpy as np

SRC = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src", "app", "bodies.h")


def tables():
    """src/app/bodies.h の MOON_LR・MOON_B（D, M, M', F の倍数と係数）"""
    s = open(SRC, encoding="utf-8").read()
    lr = s.split("static const MoonTermLR MOON_LR[] = {")[1].split("};")[0]
    b = s.split("static const MoonTermB MOON_B[] = {")[1].split("};")[0]
    LR = np.array([[float(x) for x in m] for m in re.findall(r"\{(-?\d+), (-?\d+), (-?\d+), (-?\d+), (-?\d+), (-?\d+)\}", lr)])
    B = np.array([[float(x) for x in m] for m in re.findall(r"\{(-?\d+), (-?\d+), (-?\d+), (-?\d+), (-?\d+)\}", b)])
    return LR, B


LR, BT = tables()
DEG = np.pi / 180


def moon_equ_j2000(tt):
    """月の地心位置 km（J2000 赤道座標）。tt: 地球時の J2000 からの日数（配列）"""
    T = np.asarray(tt, float) / 36525.0; T2, T3, T4 = T*T, T*T*T, T*T*T*T
    Lp = 218.3164477 + 481267.88123421 * T - 0.0015786 * T2 + T3 / 538841 - T4 / 65194000
    D = 297.8501921 + 445267.1114034 * T - 0.0018819 * T2 + T3 / 545868 - T4 / 113065000
    M = 357.5291092 + 35999.0502909 * T - 0.0001535 * T2 + T3 / 24490000
    Mp = 134.9633964 + 477198.8675055 * T + 0.0087414 * T2 + T3 / 69699 - T4 / 14712000
    F = 93.2720950 + 483202.0175233 * T - 0.0036539 * T2 - T3 / 3526000 + T4 / 863310000
    A1 = 119.75 + 131.849 * T; A2 = 53.09 + 479264.290 * T; A3 = 313.45 + 481266.484 * T
    E = 1 - 0.002516 * T - 0.0000074 * T2
    sd = lambda d: np.sin(d * DEG); cd = lambda d: np.cos(d * DEG)
    ek = lambda m: np.ones_like(T) if m == 0 else (E if abs(m) == 1 else E * E)
    sl = 3958 * sd(A1) + 1962 * sd(Lp - F) + 318 * sd(A2); sr = np.zeros_like(T)
    sb = -2235 * sd(Lp) + 382 * sd(A3) + 175 * sd(A1 - F) + 175 * sd(A1 + F) + 127 * sd(Lp - Mp) - 115 * sd(Lp + Mp)
    for d_, m_, mp_, f_, l_, r_ in LR:
        a = D * d_ + M * m_ + Mp * mp_ + F * f_; k = ek(m_)
        sl = sl + l_ * sd(a) * k; sr = sr + r_ * cd(a) * k
    for d_, m_, mp_, f_, b_ in BT:
        sb = sb + b_ * sd(D * d_ + M * m_ + Mp * mp_ + F * f_) * ek(m_)
    lam = Lp + sl * 1e-6; bet = sb * 1e-6; r = 385000.56 + sr * 1e-3
    lam = lam - (-0.3582 * T - 0.000436 * T2 - 0.0039442 * T3) / 3600.0
    eps = 23.43929111 - 0.0130042 * T - 1.64e-7 * T2 + 5.04e-7 * T3
    x = r * cd(bet) * cd(lam); y = r * cd(bet) * sd(lam); z = r * sd(bet)
    ex, ey, ez = x, y * cd(eps) - z * sd(eps), y * sd(eps) + z * cd(eps)
    a_s = DEG / 3600.0
    zeta = (2306.2181 * T + 0.30188 * T2 + 0.017998 * T3) * a_s
    zz = (2306.2181 * T + 1.09468 * T2 + 0.018203 * T3) * a_s
    th = (2004.3109 * T - 0.42665 * T2 - 0.041833 * T3) * a_s
    def r3(a, x, y):
        c, s = np.cos(a), np.sin(a); return c * x + s * y, -s * x + c * y
    def r2(a, x, z):
        c, s = np.cos(a), np.sin(a); return c * x - s * z, s * x + c * z
    X, Y, W = ex, ey, ez
    X, Y = r3(zz, X, Y); X, W = r2(-th, X, W); X, Y = r3(zeta, X, Y)
    return np.stack([X, Y, W], 1)


def equ_to_ecl(v):
    """J2000 赤道座標 → J2000 黄道座標（src/app/math.h の EquVecToRender と同じ傾き）"""
    e = 23.4392911 * DEG
    return np.stack([v[:, 0], v[:, 1] * np.cos(e) + v[:, 2] * np.sin(e), -v[:, 1] * np.sin(e) + v[:, 2] * np.cos(e)], 1)
