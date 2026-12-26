#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""月ごとの海氷の広がり (assets/earth_ice.png) を作る。

データ: NSIDC Sea Ice Index, Version 4 (G02135) の月平均の海氷密接度（25 km 格子の極心平射図法、GeoTIFF）
  Fetterer, F., Knowles, K., Meier, W. N., Savoie, M., Windnagel, A. K. & Stafford, T. (2025). Sea Ice Index
  (G02135, Version 4). Boulder, Colorado USA. National Snow and Ice Data Center.
  https://doi.org/10.7265/a98x-0f50
2016〜2025 年の 10 年の、同じ月どうしの平均を使う（特定の年の氷ではない）。

出力: earth_ice.png  1024x512 の 12 か月を 4 列 × 3 行に並べたグレー（0〜255 = 密接度 0〜100%）。
      並びと図法は earth_months.jpg と同じ。海岸から 100 km までの陸は、海岸線で途切れないよう近くの海の値で埋める。
      それより内陸（湖）は元データにないので、earth_months.jpg（先に作っておく）の白さから決める。

使い方: python3 tools/make_sea_ice_asset.py <作業ディレクトリ> [出力先=assets]
必要なもの: Pillow, numpy, scipy（ダウンロード 約 146 MB）
"""
import os
import struct
import sys
import urllib.request
from concurrent.futures import ThreadPoolExecutor

import numpy as np
from PIL import Image
from scipy import ndimage

UA = "Mozilla/5.0 (generic asset build)"
BASE = "https://noaadata.apps.nsidc.org/NOAA/G02135/%s/monthly/geotiff/%02d_%s/%s"
MON = "Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec".split()
YEARS = range(2016, 2026)
TW, TH = 1024, 512
# 格子: 幅, 高さ, 左端 x, 上端 y (m), 下向きの経度
GRID = {"N": (304, 448, -3850000.0, 5850000.0, -45.0), "S": (316, 332, -3950000.0, 4350000.0, 0.0)}
CELL = 25000.0


def fetch(work, h, y, m):
    name = "%s_%d%02d_concentration_v4.0.tif" % (h, y, m)
    path = os.path.join(work, name)
    if not os.path.exists(path):
        url = BASE % ("north" if h == "N" else "south", m, MON[m - 1], name)
        with urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": UA}), timeout=120) as r:
            data = r.read()
        with open(path + ".part", "wb") as f:
            f.write(data)
        os.rename(path + ".part", path)
    return path


def read(path, w, h):
    """無圧縮・16 bit・帯に分かれた TIFF だけを読む"""
    d = open(path, "rb").read()
    ifd, = struct.unpack_from("<I", d, 4)
    tag = {}
    for i in range(struct.unpack_from("<H", d, ifd)[0]):
        t, ty, c, v = struct.unpack_from("<HHII", d, ifd + 2 + 12 * i)
        if ty in (3, 4):
            size = {3: 2, 4: 4}[ty] * c
            tag[t] = struct.unpack_from("<%d%s" % (c, "HI"[ty - 3]), d, v if size > 4 else ifd + 10 + 12 * i)
    assert (tag[256][0], tag[257][0], tag[258][0], tag[259][0]) == (w, h, 16, 1), path
    a = np.frombuffer(b"".join(d[o:o + n] for o, n in zip(tag[273], tag[279])), "<u2")
    return a[:h * w].reshape(h, w)   # 最後の帯は余った行を含む


def cells(h):
    """正距円筒図法の各画素の、極心平射図法の格子での位置（行, 列）。Hughes 1980 の楕円体、標準緯線 70°"""
    w, _, x0, y0, lon0 = GRID[h]
    lat = np.radians(90 - (np.arange(TH) + 0.5) * 180 / TH) * (1 if h == "N" else -1)
    lon = np.radians((np.arange(TW) + 0.5) * 360 / TW - 180 - lon0)
    a, e = 6378273.0, 0.081816153

    def t(p):
        return np.tan(np.pi / 4 - p / 2) / ((1 - e * np.sin(p)) / (1 + e * np.sin(p))) ** (e / 2)
    ts = np.radians(70)
    rho = a * np.cos(ts) / np.sqrt(1 - (e * np.sin(ts)) ** 2) * t(np.clip(lat, -1.4, None)) / t(ts)
    x = rho[:, None] * np.sin(lon)[None]
    y = rho[:, None] * np.cos(lon)[None] * (-1 if h == "N" else 1)
    return (y0 - y) / CELL - 0.5, (x - x0) / CELL - 0.5, lat > np.radians(25)


def main():
    work = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else "assets"
    os.makedirs(work, exist_ok=True)
    jobs = [(h, y, m) for h in "NS" for y in YEARS for m in range(1, 13)]
    with ThreadPoolExecutor(6) as ex:
        paths = dict(zip(jobs, ex.map(lambda j: fetch(work, *j), jobs)))
    atlas = np.zeros((TH * 3, TW * 4), np.uint8)
    # 確認用: 正距円筒図法の画素の面積 (100 万 km²)
    area = 510.07 * (np.sin(np.radians(90 - np.arange(TH) * 180 / TH)) - np.sin(np.radians(90 - (np.arange(TH) + 1) * 180 / TH))) / 2 / TW
    months = np.asarray(Image.open(os.path.join(out, "earth_months.jpg")).convert("RGB").resize((TW * 4, TH * 3), Image.BOX)).min(2).astype(int)
    lakes = (90 - (np.arange(TH) + 0.5) * 180 / TH > 35)[:, None]   # 湖の氷は北緯 35° より北だけ
    covered = np.zeros((TH, TW), bool)
    for h in "NS":
        w, hh = GRID[h][:2]
        row, col, ok = cells(h)
        inside = (row > -1) & (row < hh) & (col > -1) & (col < w) & ok[:, None]
        every = np.stack([[read(paths[h, y, m], w, hh) for y in YEARS] for m in range(1, 13)]).astype(float)
        # 陸に囲まれ、一年中 0 の水面は湖（元データは湖の氷を測っていない）なので、陸と同じに扱う
        water = (every <= 1000).any((0, 1))
        part, n = ndimage.label(water, np.ones((3, 3)))
        ever = ndimage.maximum(np.where(every <= 1000, every, 0).max((0, 1)), part, np.arange(n + 1))
        lake = water & (ever[part] < 150)
        for m in range(1, 13):
            a = every[m - 1]
            sea = (a <= 1000).any(0) & ~lake
            v = np.where(a <= 1000, a, np.nan)
            v[v < 150] = 0   # 15% より薄い所は、海氷の範囲に数えない（観測の雑音）
            with np.errstate(all="ignore"):
                mean = np.nansum(v, 0) / np.maximum(np.isfinite(v).sum(0), 1) / 1000
            # 陸・海岸と、衛星から見えない北極点の周りは、いちばん近い海の値
            dist, i = ndimage.distance_transform_edt(~sea, return_indices=True)
            full = mean[i[0], i[1]]
            p = ndimage.map_coordinates(full, [row, col], order=1, mode="nearest") * inside
            near = ndimage.map_coordinates(dist, [row, col], order=1, mode="nearest") < 4
            near |= np.abs(90 - (np.arange(TH)[:, None] + 0.5) * 180 / TH) > 86 if h == "N" else False
            p = np.where(near, p, 0)
            inlake = ndimage.map_coordinates(lake.astype(float), [row, col], order=0) * inside > 0
            p[inlake] = 0
            covered[inside & near & ~inlake] = True
            s = ndimage.map_coordinates(sea.astype(float), [row, col], order=0, mode="nearest") * inside
            y0, x0 = (m - 1) // 4 * TH, (m - 1) % 4 * TW
            tile = atlas[y0:y0 + TH, x0:x0 + TW]
            np.maximum(tile, np.round(p * 255).astype(np.uint8), out=tile)
            if h == "S":
                c = months[y0:y0 + TH, x0:x0 + TW]
                np.copyto(tile, np.clip((c - 150) * 4, 0, 255).astype(np.uint8), where=~covered & lakes)
            print(h, MON[m - 1], "氷の面積 %.2f 百万 km²" % (p * s * area[:, None]).sum())
    Image.fromarray(atlas, "L").save(os.path.join(out, "earth_ice.png"), optimize=True)
    print("done:", out)


if __name__ == "__main__":
    main()
