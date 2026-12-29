#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""火星の塵の量 (assets/mars_dust.png) を作る。

元のデータ: OpenMARS continuous MY28-35 standard database（Open University、CC BY 4.0、doi:10.21954/ou.rd.24573205）の
dustcol（可視光の光学的厚さ）と ps（地表の気圧）。火星の 2 時間ごと・緯度経度 5° ごと。
  標高 0（気圧 610 Pa）での値に直し、5 火星日ごとに平均する。期間の外で使う季節の平均（Ls 10° ごと）は、全球の砂嵐のあった
  火星年 28・34 を除いた中央値。

使い方: python3 tools/make_mars_dust_asset.py <作業フォルダ> <出力先フォルダ>
  元のファイル（約 73 GB）のうち、塵と気圧の部分だけを作業フォルダに取り出す（約 1.4 GB をダウンロード）
出力: mars_dust.png  グレー。72x36（経度 −180° から・北が上）を並べたもの。値 v: 光学的厚さ = (v / 255)² × 14。
  最後の行は文字: 枚数 季節の平均の枚数 始まりの日（J2000 から）×1e4 間隔（日）×1e4
必要なもの: numpy, h5py, Pillow
"""
import glob
import io
import json
import os
import sys
import urllib.request
from concurrent.futures import ProcessPoolExecutor

import numpy as np
from PIL import Image

SOL, STEP, COLS, NC = 1.02749125, 5, 16, 36


API = "https://api.figshare.com/v2/articles/24573205"
UA = {"User-Agent": "Mozilla/5.0 (generic client)"}


class Remote(io.RawIOBase):
    """サーバーのファイルを、必要な部分だけ読む（64 kB ごと。大きい読み込みはまとめて）"""

    def __init__(self, url):
        self.url, self.pos, self.cache = url, 0, {}
        self.locate()

    def locate(self):   # 実際の置き場所の URL は短い時間で切れるので、切れたら取り直す
        r = urllib.request.urlopen(urllib.request.Request(self.url, headers={**UA, "Range": "bytes=0-0"}), timeout=60)
        self.real, self.size = r.geturl(), int(r.headers["Content-Range"].split("/")[1])

    def seekable(self):
        return True

    def readable(self):
        return True

    def tell(self):
        return self.pos

    def seek(self, o, w=0):
        self.pos = (0, self.pos, self.size)[w] + o
        return self.pos

    def fetch(self, a, b):
        for k in range(4):
            try:
                q = urllib.request.Request(self.real, headers={**UA, "Range": "bytes=%d-%d" % (a, b - 1)})
                return urllib.request.urlopen(q, timeout=60).read()
            except OSError:
                if k == 3:
                    raise
                self.locate()

    def readinto(self, buf):
        n, B = max(0, min(len(buf), self.size - self.pos)), 1 << 16
        if n > 4 * B:
            d = self.fetch(self.pos, self.pos + n)
        else:
            d = b""
            while len(d) < n:
                i, o = divmod(self.pos + len(d), B)
                if i not in self.cache:
                    self.cache[i] = self.fetch(i * B, min(self.size, (i + 1) * B))
                d += self.cache[i][o:o + n - len(d)]
        buf[:n] = d
        self.pos += n
        return n


def extract(a):
    import h5py
    url, path = a
    if not os.path.exists(path):
        h = h5py.File(Remote(url), "r")
        np.savez(path + ".part.npz", **{k: h[k][()] for k in ("time", "Ls", "MY", "lat", "lon", "dustcol", "ps")})
        os.replace(path + ".part.npz", path)
    return path


def ls_of(t):   # Allison & McEwen 2000
    m = np.radians((19.3871 + 0.52402073 * t) % 360)
    a = 270.3871 + 0.524038496 * t
    return (a + (10.691 + 3e-7 * t) * np.sin(m) + 0.623 * np.sin(2 * m) + 0.05 * np.sin(3 * m)) % 360


def main():
    src, out = sys.argv[1:3]
    os.makedirs(src, exist_ok=True)
    files = json.load(urllib.request.urlopen(urllib.request.Request(API, headers=UA), timeout=60))["files"]
    jobs = [(f["download_url"], os.path.join(src, f["name"][:-3] + ".npz")) for f in files if f["name"].startswith("openmars_")]
    with ProcessPoolExecutor(5) as ex:
        print(len(list(ex.map(extract, jobs))), "files")
    T, L, Y, Q = [], [], [], []
    for f in glob.glob(os.path.join(src, "openmars_*.npz")):
        d = np.load(f)
        lat, lon = d["lat"], d["lon"]
        q = d["dustcol"] * 610.0 / d["ps"]
        q = q[:, np.argsort(-lat)][:, :, np.argsort(lon)]
        n = len(d["time"]) // 12
        for k in range(n):   # 1 火星日ごとの平均
            s = slice(k * 12, k * 12 + 12)
            T.append(d["time"][s].mean()), L.append(d["Ls"][s][5]), Y.append(d["MY"][s][5]), Q.append(q[s].mean(0))
    o = np.argsort(T)
    T, L, Y, Q = np.array(T, float)[o], np.array(L, float)[o], np.array(Y)[o], np.array(Q)[o]
    print("lat", np.sort(lat)[[0, -1]], "lon", np.sort(lon)[[0, -1]], "sols", len(T), T[0], T[-1], "max gap", np.diff(T).max())
    # 火星日の番号と日付の対応を、太陽の黄経 Ls から求める
    guess = -537.0   # MY24 Ls 0 = 1998-07-14
    e = [np.abs((ls_of(guess + x + T * SOL) - L + 180) % 360 - 180).mean() for x in np.arange(-5, 5, 0.05)]
    t0 = guess + float(np.arange(-5, 5, 0.05)[int(np.argmin(e))])
    print("t0", t0, "Ls error", min(e))
    n = int((T[-1] - T[0]) // STEP)
    F = []
    for k in range(n):
        s = (T >= T[0] + k * STEP) & (T < T[0] + (k + 1) * STEP)
        F.append(Q[s].mean(0) if s.any() else F[-1])
    ok = ~np.isin(Y, (28, 34))
    C = []
    for k in range(NC):
        dl = np.abs((L - k * 360 / NC + 180) % 360 - 180)
        C.append(np.median(Q[ok & (dl < 6)], axis=0))
    A = np.array(F + C)
    v = np.clip(np.sqrt(np.clip(A, 0, 14) / 14) * 255 + 0.5, 0, 255).astype("uint8")
    rows = -(-len(v) // COLS)
    im = np.zeros((rows * 36 + 1, COLS * 72), "uint8")
    for k, x in enumerate(v):
        im[k // COLS * 36:k // COLS * 36 + 36, k % COLS * 72:k % COLS * 72 + 72] = x
    head = b"%d %d %d %d\0" % (n, NC, round((t0 + (T[0] + STEP / 2) * SOL) * 1e4), round(STEP * SOL * 1e4))
    im[-1, :len(head)] = np.frombuffer(head, "uint8")
    path = os.path.join(out, "mars_dust.png")
    Image.fromarray(im, "L").save(path, optimize=True)
    print(head, im.shape, os.path.getsize(path), "bytes; max", A.max())
    w = np.cos(np.radians(np.sort(lat)[::-1]))[:, None] * np.ones(72)
    for y in range(28, 36):
        g = [(np.average(Q[i], weights=w), L[i], t0 + T[i] * SOL) for i in np.where(Y == y)[0]]
        m = max(g)
        print("MY", y, "mean %.2f" % np.mean([x[0] for x in g]), "peak %.2f Ls %.0f t %.1f" % m)


main()
