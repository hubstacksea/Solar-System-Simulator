#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""場所と月ごとの雷の多さ (assets/earth_lightning.png) を作る。

場所ごとの年間の回数: NASA Earth Observatory "Patterns of Lightning Activity"（2006-06-23）の図。1995〜2002 年に衛星の OTD と LIS が
  数えた雷（1 km2・1 年あたり）を、ハンメル図法の色で表したもの。色の目盛り（対数で 0.1〜70）から数に戻す。
  https://earthobservatory.nasa.gov/images/6679/patterns-of-lightning-activity
月ごとの増減: 地上の観測網 WWLLN による WGLC の 2010〜2025 年の月平均（Kaplan, J. O. & Lau, K. H.-K.）。
  https://doi.org/10.5281/zenodo.20277101
  地上の観測網は場所によって見落とす割合が違うので、回数そのものは使わず、同じ場所の中の月の割合だけを使う。
全体の回数は、衛星の観測の平均（毎秒 46 回。Cecil ほか 2014, doi:10.1016/j.atmosres.2012.06.028）に合わせる。
  季節の増減も、同じ論文の 2 月 約 35 回・8 月 約 60 回に合わせる（間はなめらかな波とする）。

出力: earth_lightning.png  360x180（経度 −180° から・北が上、1° ごと）の 12 か月を 4 列 × 3 行に並べたグレー。
      回数/km2/年 = (値 / 255)^3 × 200

使い方: python3 tools/make_lightning_asset.py <作業ディレクトリ> [出力先=assets]
必要なもの: Pillow, numpy, scipy, h5py（ダウンロード 約 28 MB）
"""
import os
import sys
import urllib.request

import h5py
import numpy as np
from PIL import Image
from scipy import ndimage

UA = "Mozilla/5.0 (generic asset build)"
EO = "https://assets.science.nasa.gov/content/dam/science/esd/eo/images/imagerecords/6000/6679/"
FILES = {"global_lightning_lrg.jpg": EO + "global_lightning_lrg.jpg", "global_lightning.jpg": EO + "global_lightning.jpg",
         "wglc_climatology_30m_monthly.nc": "https://zenodo.org/api/records/20277101/files/wglc_climatology_30m_monthly.nc/content"}
W, H = 360, 180
TOTAL = 46.0   # 回/秒
LOW, HIGH = 35.0, 60.0   # 全体の回数が最も少ない 2 月と、最も多い 8 月（回/秒。Cecil ほか 2014）
LEGEND = (142, 398, 292, 301)   # 小さい図の目盛りの帯: 左, 右, 上, 下（枠の内側）
LO, HI = 0.1, 70.0


def fetch(work):
    for name, url in FILES.items():
        path = os.path.join(work, name)
        if os.path.exists(path):
            continue
        with urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": UA}), timeout=120) as r:
            data = r.read()
        with open(path + ".part", "wb") as f:
            f.write(data)
        os.rename(path + ".part", path)


def satellite(work):
    """図から、1° ごとの年間の回数（/km2）"""
    leg = np.asarray(Image.open(os.path.join(work, "global_lightning.jpg")).convert("RGB")).astype(float)
    x0, x1, y0, y1 = LEGEND
    bar = np.median(leg[y0 + 2:y1 - 2, x0 + 1:x1 - 1], 0)
    bar = ndimage.gaussian_filter1d(bar, 1.0, axis=0)
    val = LO * (HI / LO) ** (np.arange(len(bar)) / (len(bar) - 1.0))
    im = np.asarray(Image.open(os.path.join(work, "global_lightning_lrg.jpg")).convert("RGB")).astype(float)
    h, w = im.shape[:2]
    # 灰色（0.1 未満）と、海岸線・緯線・経線の黒い線は彩度が低い。陰影で明るさが変わるので、色あいを重く見て目盛りと比べる
    mx, mn = im.max(2), im.min(2)
    sat = (mx - mn) / np.maximum(mx, 1)

    def feat(c):
        m = c.mean(-1, keepdims=True)
        return np.concatenate([(c - m) / np.maximum(m, 25) * 100, m * 0.25], -1)

    fb, fi = feat(bar), feat(im).reshape(-1, 4)
    idx = np.concatenate([((c[:, None] - fb[None]) ** 2).sum(-1).argmin(1) for c in np.array_split(fi, 64)]).reshape(h, w)
    v = val[idx]
    v[(sat < 0.12) & (mx > 100)] = 0.0
    line = (sat < 0.35) & (mx < 100)
    v[line] = np.nan
    # 線の画素は、まわりの線でない画素の平均で埋める
    ok = np.isfinite(v)
    num = ndimage.uniform_filter(np.where(ok, v, 0.0), 7)
    den = ndimage.uniform_filter(ok.astype(float), 7)
    v = np.where(ok, v, num / np.maximum(den, 1e-3))
    # 線のふちは混ざった色が「とても多い」に化けるので、まわり（約 2.5°）の中央値の 2.5 倍までに抑える
    v = np.minimum(v, ndimage.median_filter(v, 13) * 2.5)
    # ハンメル図法から緯度・経度へ。1° の中を 6 × 6 点で平均する
    n = 6
    la = np.radians(90 - (np.arange(H * n) + 0.5) / n)[:, None]
    lo = np.radians((np.arange(W * n) + 0.5) / n - 180)[None, :]
    d = np.sqrt(1 + np.cos(la) * np.cos(lo / 2))
    x = np.cos(la) * np.sin(lo / 2) / d
    y = np.sin(la) / d
    s = ndimage.map_coordinates(v, [(1 - y) / 2 * h - 0.5, (1 + x) / 2 * w - 0.5 + 0 * y], order=1, mode="nearest")
    return s.reshape(H, n, W, n).mean((1, 3))


def months(work):
    """月ごとの割合（12 か月の平均が 1）。まわり約 4° をならす"""
    with h5py.File(os.path.join(work, "wglc_climatology_30m_monthly.nc")) as f:
        d, lat = np.maximum(f["density"][:].astype(float), 0), f["lat"][:]
    if lat[0] < lat[-1]:
        d = d[:, ::-1]
    d = d.reshape(12, H, 2, W, 2).mean((2, 4))
    s = ndimage.gaussian_filter(d, (0, 4, 4), mode=("nearest", "nearest", "wrap"))
    s += ndimage.gaussian_filter(d, (0, 12, 12), mode=("nearest", "nearest", "wrap")) * 0.02 + 1e-7
    return s / s.mean(0)


def main():
    work = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else "assets"
    os.makedirs(work, exist_ok=True)
    fetch(work)
    sat, mon = satellite(work), months(work)
    area = 6371.0 ** 2 * np.radians(1) ** 2 * np.cos(np.radians(90 - (np.arange(H) + 0.5)))[:, None]
    sec = 365.25 * 86400
    raw = (sat * area).sum() / sec
    print("図から読み取った全体の回数: 毎秒 %.1f 回（%.0f 回に合わせる）" % (raw, TOTAL))
    dens = sat[None] * mon * (TOTAL / raw)
    tot = (dens * area).sum((1, 2)) / sec
    print("月ごと（観測網の割合のまま） 回/秒:", " ".join("%.0f" % x for x in tot))
    want = LOW + (HIGH - LOW) * (0.5 - 0.5 * np.cos(2 * np.pi * (np.arange(12) - 1) / 12))
    dens *= (want * TOTAL / want.mean() / tot)[:, None, None]
    print("月ごと 回/秒:", " ".join("%.0f" % x for x in (dens * area).sum((1, 2)) / sec))
    code = np.clip(np.rint(np.cbrt(dens / 200.0) * 255), 0, 255).astype(np.uint8)
    atlas = np.zeros((3 * H, 4 * W), np.uint8)
    for m in range(12):
        atlas[m // 4 * H:(m // 4 + 1) * H, m % 4 * W:(m % 4 + 1) * W] = code[m]
    Image.fromarray(atlas, "L").save(os.path.join(out, "earth_lightning.png"), optimize=True)
    return sat * TOTAL / raw, dens


if __name__ == "__main__":
    main()
