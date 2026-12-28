#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""地球の砂丘の向き・間隔・高さの地図 (assets/earth_dunes.png) を作る。

使い方: python3 tools/make_dune_asset.py <作業フォルダ> [出力フォルダ]
  作業フォルダに約 7.5 GB をダウンロードする（済んだものは使い回す）。NumPy・SciPy・Pillow が必要

元データ:
  砂丘のある所と型: GSDP30 (Zheng ほか 2024, https://doi.org/10.5281/zenodo.13907012, CC BY 4.0)。30 m、2017 年ごろの衛星画像から分類
  標高: Copernicus DEM GLO-90 (https://registry.opendata.aws/copernicus-dem/)。90 m
方法: 0.1° ごとに 17.8 km 四方の標高を取り出し、大きな傾きを除いて、間隔 250 m〜5 km の起伏の傾きのスペクトルから
  向き（起伏が変わる向き）・そろい具合・平均の間隔・高さを測る。砂丘が半分に満たない所は、いちばん近い、砂丘の多い所の値を使う
  （近くの岩山の起伏を砂丘と取り違えないように）
出力: earth_dunes.png  3600x1800（経度 −180° から・北が上、0.1° ごと）RGBA。
  R, G: そろい具合 × (cos 2θ, sin 2θ) を −1〜1 → 1〜255（128 が 0。θ は東から北へ測った、起伏が変わる向き）
  B: log2(間隔 m / 250) / 5 を 0〜1 → 0〜255、A: √(高さ m / 300) を 0〜1 → 0〜255（0 は砂丘なし）
"""
import io, os, sys, time, urllib.request, zipfile
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
import numpy as np
from PIL import Image
from scipy.ndimage import distance_transform_edt, map_coordinates, uniform_filter

Image.MAX_IMAGE_PIXELS = None
GSDP = "https://zenodo.org/api/records/13907012/files/GSDP30.zip/content"
DEM = "https://copernicus-dem-90m.s3.amazonaws.com/"
R = 6378137.0
# GSDP30 の値: 0 単純な三日月形 1 複合三日月形 2 単純な列 3 複合の列 4 ドーム 5 星 6 網目 7 樹枝状 8 砂の平原 9 その他 10 放物線形
DUNES = [0, 1, 2, 3, 4, 5, 6, 7, 10]
ROUND = [4, 5, 6]   # 決まった向きを持たない型
N, D = 192, 92.77   # 標高を調べる窓の画素数と、1 画素の大きさ m

w = np.hanning(N)[:, None] * np.hanning(N)[None]
_k = np.fft.fftfreq(N, D)
KX, KY = np.meshgrid(_k, -_k)
K, A = np.hypot(KX, KY), np.arctan2(KY, KX)
BAND = (K > 1 / 5000) & (K < 1 / 250)
yy, xx = np.mgrid[:N, :N] - (N - 1) / 2
M = np.stack([np.ones(N * N), xx.ravel(), yy.ravel(), xx.ravel() ** 2, yy.ravel() ** 2, (xx * yy).ravel()], 1)
PI = np.linalg.pinv(M)


def fetch(url, path):
    if os.path.exists(path):
        return
    for k in range(5):
        try:
            req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0 (generic client)"})
            with urllib.request.urlopen(req, timeout=120) as r, open(path + ".part", "wb") as f:
                while chunk := r.read(1 << 20):
                    f.write(chunk)
            os.rename(path + ".part", path)
            return
        except OSError:
            if k == 4:
                raise
            time.sleep(3 * (k + 1))


def type_counts(arg):
    """GSDP30 の 1 枚（Web メルカトル、30 m）を、0.1° ごとの型の画素数にする（縦横とも 4 画素に 1 つ）"""
    path, name = arg
    im = Image.open(io.BytesIO(zipfile.ZipFile(path).read(name)))
    t, (sx, sy) = im.tag_v2[33922], im.tag_v2[33550][:2]
    a = np.asarray(im)[2::4, 2::4]
    lo = np.degrees((t[3] + (np.arange(a.shape[1]) + .5) * sx * 4) / R)
    la = np.degrees(np.arctan(np.sinh((t[4] - (np.arange(a.shape[0]) + .5) * sy * 4) / R)))
    c, r = np.floor((lo + 180) * 10).astype(int), np.floor((90 - la) * 10).astype(int)
    r0, c0 = r.min(), c.min()
    o = np.zeros((r.max() - r0 + 1, c.max() - c0 + 1, 11), "uint32")
    for i in range(o.shape[0]):
        b = a[r == r0 + i]
        m = (np.broadcast_to(c - c0, b.shape) * 11 + np.minimum(b, 10)).ravel()
        o[i] = np.bincount(m, minlength=o.shape[1] * 11).reshape(-1, 11)
    return r0, c0, o


def tile_name(a, o):
    return "Copernicus_DSM_COG_30_%s%02d_00_%s%03d_00_DEM" % ("SN"[a >= 0], abs(a), "WE"[o >= 0], abs(o))


def measure(arg):
    """1° の区画の中の、砂丘のある 0.1° のマスを測る。(行, 列, 向き, そろい具合, 間隔, 高さ) の並び"""
    folder, a, o, cells = arg
    parts = {}
    for i in (-1, 0, 1):
        for j in (-1, 0, 1):
            p = os.path.join(folder, f"{a + i}_{o + j}.tif")
            if os.path.exists(p):
                parts[i, j] = np.asarray(Image.open(p), dtype=np.float32)
    if (0, 0) not in parts:
        return []
    W = parts[0, 0].shape[1]
    Z = np.zeros((3600, 3 * W), np.float32)   # 高緯度では横の画素が少ない。無い隣（海など）は 0 m
    for (i, j), z in parts.items():
        if z.shape[1] != W:   # 緯度の境目で横の画素数が変わる
            z = np.asarray(Image.fromarray(z).resize((W, 1200), Image.BILINEAR))
        Z[(1 - i) * 1200:(2 - i) * 1200, (j + 1) * W:(j + 2) * W] = z
    out = []
    for r, c in cells:
        la = 90 - (r + .5) / 10
        y = (a + 2 - la) * 1200 + yy * D / (111320 / 1200)
        x = ((c + .5) / 10 - 180 - (o - 1)) * W + xx * D / (111320 * np.cos(np.radians(la)) / W)
        z = map_coordinates(Z, [y, x], order=1, mode="nearest")
        z = z - (M @ (PI @ z.ravel())).reshape(N, N)
        P = np.abs(np.fft.fft2(z * w)) ** 2 / (w ** 2).sum() / N ** 2 * BAND
        Q = P * K ** 2   # 傾きのスペクトル
        q = Q.sum()
        if q <= 0:
            continue
        e = (Q * np.exp(2j * A)).sum() / q
        out.append((r, c, e.real, e.imag, np.exp(-(Q * np.log(np.where(K > 0, K, 1))).sum() / q), 2 * np.sqrt(2 * P.sum())))
    return out


def main():
    work = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(__file__), "..", "assets")
    dem = os.path.join(work, "dem")
    os.makedirs(dem, exist_ok=True)
    gz, tl, cache = (os.path.join(work, f) for f in ("GSDP30.zip", "tileList.txt", "types.npy"))
    fetch(GSDP, gz)
    fetch(DEM + "tileList.txt", tl)
    if not os.path.exists(cache):
        T = np.zeros((1800, 3600, 11), "uint32")
        with ProcessPoolExecutor() as ex:
            for r, c, o in ex.map(type_counts, [(gz, n) for n in zipfile.ZipFile(gz).namelist() if n.endswith(".tif")]):
                T[r:r + o.shape[0], c:c + o.shape[1]] += o
        np.save(cache, T)
    T = np.load(cache).astype(float)
    T /= np.maximum(T.sum(2), 1)[..., None]
    frac = T[..., DUNES].sum(2)
    cells = {}
    need = set()
    for r, c in np.argwhere(frac > .08):
        la, lo, k = 90 - (r + .5) / 10, (c + .5) / 10 - 180, 9.5 / 111.3
        cells.setdefault((int(np.floor(la)), int(np.floor(lo))), []).append((r, c))
        need |= {(int(np.floor(la + i * k)), int(np.floor(lo + j * k / np.cos(np.radians(la))))) for i in (-1, 0, 1) for j in (-1, 0, 1)}
    have = set(l.strip() for l in open(tl))
    jobs = [(DEM + f"{tile_name(*t)}/{tile_name(*t)}.tif", os.path.join(dem, "%d_%d.tif" % t)) for t in sorted(need) if tile_name(*t) in have]
    print(len(cells), "tiles with dunes,", len(jobs), "elevation tiles", flush=True)
    with ThreadPoolExecutor(8) as ex:
        list(ex.map(lambda j: fetch(*j), jobs))
    V = np.zeros((1800, 3600, 4))   # e.real, e.imag, 間隔, 高さ
    with ProcessPoolExecutor() as ex:
        for q in ex.map(measure, [(dem, a, o, v) for (a, o), v in cells.items()], chunksize=4):
            for r, c, *v in q:
                V[r, c] = v
    good = (frac > .5) & (V[..., 3] > 0)
    some = (frac > .08) & (V[..., 3] > 0)
    ii = distance_transform_edt(~good, return_distances=False, return_indices=True)
    F = np.where(good[..., None], V, V[tuple(ii)])
    e, ln, h = F[..., 0] + 1j * F[..., 1], F[..., 2], F[..., 3]
    g = good.astype(float)   # 高さのむらを、隣どうしで少しならす
    sm = uniform_filter(np.where(good, np.log(np.maximum(V[..., 3], 1)), 0), 3) / np.maximum(uniform_filter(g, 3), 1e-9)
    h = np.where(good, np.exp(sm), h)
    e = e * (1 - .7 * T[..., ROUND].sum(2) / np.maximum(frac, 1e-9) * (frac > 0))
    # 分類では砂丘なのに 90 m の標高では低い所は 4 m とする
    H = np.where(some, np.maximum(h, 4) * np.clip((frac - .05) / .35, 0, 1) ** 2, 0)
    near = distance_transform_edt(~some) <= 3   # 境目の外 3 マスは向きと間隔だけ続ける（補間のため）
    e, ln = np.where(near, e, 0), np.where(near, ln, 575)
    img = np.stack([128 + 127 * e.real, 128 + 127 * e.imag, np.clip(np.log2(np.maximum(ln, 250) / 250) / 5, 0, 1) * 255,
                    np.sqrt(np.clip(H / 300, 0, 1)) * 255], 2).round().astype("uint8")
    p = os.path.join(out, "earth_dunes.png")
    Image.fromarray(img, "RGBA").save(p, optimize=True)
    print("earth_dunes.png %d bytes, %d cells, median spacing %.0f m, height %.0f m (90%%: %.0f m)" % (
        os.path.getsize(p), some.sum(), np.median(ln[some]), np.median(h[good]), np.percentile(h[good], 90)))


if __name__ == "__main__":
    main()
