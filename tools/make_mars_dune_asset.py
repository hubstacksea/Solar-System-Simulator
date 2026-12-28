#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""火星の砂丘の向き・間隔・高さの地図 (assets/mars_dunes.png) を作る。

使い方: python3 tools/make_mars_dune_asset.py <作業フォルダ> [出力フォルダ]
  作業フォルダに約 3.3 GB をダウンロードする（途中で止めても、済んだものは使い回す）。NumPy・SciPy・Pillow が必要

元データ:
  砂丘のある所と、風下の斜面の向き: USGS Mars Global Digital Dune Database（パブリックドメイン。OFR 2007-1158, 2010-1170, 2012-1259）
  画像: 火星全体の CTX の画像 beta01 (NASA/JPL/MSSS/The Murray Lab。あらゆる目的で自由に使える, https://murray-lab.caltech.edu/CTX/)。
    Esri が配っているタイルの、約 20 m の段を使う
方法: 砂丘地帯の中を 10 km（北緯 65° 以北は 16 km）ごとに、10.2 km 四方の画像の濃淡のスペクトルから、峰に直角な向き・そろい具合・
  間隔を測る。確かでない点（そろっていない・画像のノイズに近い・砂丘の縁）は軽くし、周りの点と混ぜて 0.1° ごとの地図にする
推定: 高さは場所ごとの実測がないので、間隔の 6%（砂丘が地面の一部だけの所は低く）とする。風下がどちら側かは USGS の斜面の向きから選ぶ
出力: mars_dunes.png  3600x1800（経度 −180° から・北が上、0.1° ごと）RGBA。
  R, G: そろい具合 × (cos θ, sin θ) を −1〜1 → 1〜255（128 が 0。θ は東から北へ測った、風下の向き）
  B: log2(間隔 m / 125) / 5 を 0〜1 → 0〜255、A: √(高さ m / 300) を 0〜1 → 0〜255（0 は砂丘なし）
"""
import csv, http.client, io, json, math, os, random, struct, sys, time, urllib.error, urllib.request, zipfile
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
import numpy as np
from PIL import Image
from scipy.ndimage import distance_transform_edt, gaussian_filter, map_coordinates
from scipy.spatial import cKDTree

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_surface_props import RemoteFile, dune_cover

URL = "https://astro.arcgis.com/arcgis/rest/services/OnMars/CTX/MapServer/tile/%d/%d/%d"
SLIP = [   # 風下の斜面の向き: (zip, 中のファイル名の終わり, 緯度・経度・方位・数の列)
    ("https://pubs.usgs.gov/of/2007/1158/Shapefiles.zip", "Geocentric/Average_Slipface.dbf",
     ("Dune_Lati", "Dune_Long", "SFa_Azimut", "SFa_Count")),
    ("https://pubs.usgs.gov/of/2010/1170/NP_Dunes_DVD.zip", "Geocentric/NP_Average_Slipface_Fix.dbf",
     ("Avg_Lati", "Avg_Long", "SF_Az_Geog", "SFa_Count")),
    ("https://pubs.usgs.gov/of/2012/1259/SP_DataForNon-GIS-Users.zip", "SP_Average_Slipface.txt", (2, 1, 5, 4)),
]
RM = 3396190.0
Z = 10                # タイルの段（赤道で約 20 m）
N, M = 512, 20.0      # 測る窓の画素数と、1 画素の大きさ m
WORK = ""             # 作業フォルダ（子のプロセスにも渡す）
COVER = None

W = np.hanning(N)[:, None] * np.hanning(N)[None]
_f = np.fft.fftfreq(N, M)
FX, FY = np.meshgrid(_f, -_f)
K, A = np.hypot(FX, FY), np.arctan2(FY, FX)
LK = np.log(np.where(K > 0, K, 1))
BINS = np.arange(np.log(1 / 2600), np.log(1 / 140), 0.12)


def tile(y, x):
    """タイルのファイル名（取れなければ None、画像の無い所は空のファイル）"""
    path = os.path.join(WORK, "ctx", "%d_%d_%d" % (Z, y, x))
    if os.path.exists(path):
        return path
    for k in range(5):
        try:
            req = urllib.request.Request(URL % (Z, y, x), headers={"User-Agent": "Mozilla/5.0 (generic client)"})
            b = urllib.request.urlopen(req, timeout=30).read()
            if b[-8:-4] == b"IEND":   # 途中で切れた PNG は取り直す
                break
        except urllib.error.HTTPError as e:
            if e.code == 404:
                b = b""
                break
            if e.code in (403, 429):
                raise
        except (OSError, http.client.HTTPException):
            pass
        time.sleep(1 + 2 * k)
    else:
        return None
    part = "%s.%d.part" % (path, os.getpid())
    with open(part, "wb") as f:
        f.write(b)
    os.replace(part, path)
    return path


def grid(la, lo):
    """中心から東・北へ M メートル間隔の N x N 点の緯度・経度（正距方位図法）"""
    x = (np.arange(N) - N / 2 + 0.5) * M / RM
    X, Y = np.meshgrid(x, -x)
    c = np.hypot(X, Y)
    s, p = np.sinc(c / np.pi), math.radians(la)
    lat = np.arcsin(np.cos(c) * math.sin(p) + Y * s * math.cos(p))
    lon = np.arctan2(X * s, math.cos(p) * np.cos(c) - Y * s * math.sin(p))
    return np.degrees(lat), (np.degrees(lon) + lo + 180) % 360 - 180


def patch(lat, lon):
    r = 180 / 2 ** Z / 512
    yi = np.round((90 - lat) / r - 0.5).astype(int)
    xi = np.round((lon + 180) / r - 0.5).astype(int) % (512 * 2 ** (Z + 1))
    key = yi // 512 * 100000 + xi // 512
    o = np.zeros((N, N), "float32")
    with ThreadPoolExecutor(4) as p:
        files = list(p.map(lambda k: (k, tile(int(k) // 100000, int(k) % 100000)), np.unique(key)))
    for k, f in files:
        if f is None or os.path.getsize(f) < 100:
            continue
        a = np.asarray(Image.open(f).convert("LA"))
        q = key == k
        v = a[yi[q] % 512, xi[q] % 512]
        o[q] = np.where(v[:, 1] > 0, v[:, 0], 0)
    return o


def measure(p):
    """[緯度, 経度, 間隔 m, そろい具合 × cos 2θ, × sin 2θ, ノイズに対する強さ, 砂丘の割合]。測れなければ緯度と経度だけ"""
    G = gaussian_filter
    lat, lon = grid(*p)
    m = map_coordinates(COVER, [(90 - lat) * 10 - 0.5, (lon + 180) * 10 - 0.5], order=1, mode="nearest").astype("float32")
    a = patch(lat, lon)
    ok = a > 0
    if ok.mean() < 0.6:
        return list(p)
    d = np.where(ok, a - G(a, 30) / np.maximum(G(ok * 1.0, 30), 1e-3), 0)   # 明るさの大きなむらを除き、濃淡の強さをそろえる
    s = np.sqrt(G(d * d, 60) / np.maximum(G(ok * 1.0, 60), 1e-3))
    d = np.clip(d / np.maximum(s, 1), -3, 3) * (G(ok * 1.0, 3) > 0.98) * G(np.clip(m * 2 - 0.4, 0, 1), 4)
    P = np.abs(np.fft.fft2(d * W)) ** 2
    P[K == 0] = 0
    if P.sum() <= 0:
        return list(p)
    noise = np.median(P[(K > 1 / 60) & (K < 1 / 42)]) / np.log(2)
    P = np.maximum(P - 2.2 * noise, 0)
    E = np.array([(P * np.exp(-0.5 * ((LK - b) / 0.16) ** 2)).sum() for b in BINS])
    band = np.exp(-0.5 * ((LK - BINS[(E * np.exp(0.1 * BINS)).argmax()]) / 0.35) ** 2)
    q = band * P
    if q.sum() <= 0:
        return list(p)
    e = (q * np.exp(2j * A)).sum() / q.sum()
    lam = math.exp(-(q * LK).sum() / q.sum())
    return [*p, round(lam, 1), round(float(e.real), 3), round(float(e.imag), 3),
            round(float(q.sum() / (band * noise).sum()), 1), round(float(m.mean()), 2)]


def points():
    r, km = [], RM / 1000
    for la in np.arange(-88, 88, 1.0):
        d = 16.0 if la >= 65 else 10.0
        dl = np.degrees(d / km)
        for a in np.arange(np.ceil(la / dl) * dl, la + 1, dl):
            n = max(1, int(2 * np.pi * km * np.cos(np.radians(a)) / d))
            for lo in (np.arange(n) + 0.5) / n * 360 - 180:
                i, j = int((90 - a) * 10), int((lo + 180) * 10) % 3600
                k = max(1, int((3 if la < 65 else 2) / np.cos(np.radians(a)) / 2))
                if COVER[max(0, i - 1):i + 2].take(range(j - k, j + k + 1), axis=1, mode="wrap").mean() > 0.25:
                    r.append((round(float(a), 3), round(float(lo), 3)))
    return r


def init(work, cover):
    global WORK, COVER
    WORK, COVER = work, cover


def survey(work, cover):
    """全部の点を測る（結果は points.jsonl に書き足していく）"""
    path = os.path.join(work, "points.jsonl")
    read = lambda: [json.loads(s) for s in open(path)] if os.path.exists(path) else []
    done = {tuple(q[:2]) for q in read()}
    todo = [p for p in points() if p not in done]
    random.Random(1).shuffle(todo)
    print("points to measure:", len(todo), flush=True)
    with ProcessPoolExecutor(5, initializer=init, initargs=(work, cover)) as ex, open(path, "a") as f:
        for i, r in enumerate(ex.map(measure, todo, chunksize=2)):
            f.write(json.dumps(r) + "\n")
            if i % 200 == 199:
                f.flush()
                print(i + 1, flush=True)
    return np.array(sorted(q for q in read() if len(q) == 7))


def slipfaces(work):
    """USGS の、風下の斜面の向き [緯度, 経度, 方位, 測った斜面の数]"""
    o = []
    for url, member, col in SLIP:
        path = os.path.join(work, os.path.basename(member))
        if not os.path.exists(path):
            with zipfile.ZipFile(io.BufferedReader(RemoteFile(url), 1 << 18)) as z:
                name = [n for n in z.namelist() if n.endswith(member) and "__MACOSX" not in n][0]
                data = z.read(name)
            with open(path, "wb") as f:
                f.write(data)
        if path.endswith(".txt"):
            n = len(o)
            for r in csv.reader(open(path, encoding="latin1"), delimiter="\t"):
                try:
                    o.append([float(r[c]) for c in col])
                except (ValueError, IndexError):   # 見出しと空の行
                    pass
            assert len(o) > n, path
            continue
        b = open(path, "rb").read()
        n, head, size = struct.unpack("<IHH", b[4:12])
        fields, at = {}, 1
        for q in range(32, head - 1, 32):
            if b[q] == 13:
                break
            fields[b[q:q + 11].split(b"\0")[0].decode()] = (at, b[q + 16])
            at += b[q + 16]
        for k in range(n):
            rec = b[head + k * size:head + (k + 1) * size]
            o.append([float(rec[fields[c][0]:sum(fields[c])]) for c in col])
    o = np.array(o)
    o[:, 1] = (o[:, 1] + 180) % 360 - 180
    return o[(o[:, 3] > 0) & (np.abs(o[:, 0]) > 0.01)]


def vec(la, lo):
    la, lo = np.radians(la), np.radians(lo)
    return np.stack([np.cos(la) * np.cos(lo), np.cos(la) * np.sin(lo), np.sin(la)], -1)


def build(P, slip, f):
    km = RM / 1000
    coh = np.hypot(P[:, 3], P[:, 4])
    w0 = (np.clip((coh - 0.05) / 0.3, 0.03, 1) * np.clip(P[:, 5] / 30, 0.05, 1) * np.clip(P[:, 6] * 2, 0.1, 1)
          * np.where((P[:, 2] > 1300) & (coh < 0.55), 0.03, 1))   # 広くてそろっていないものは、砂丘より地形のことが多い
    good = w0 > 0.08
    print("points %d, reliable %d" % (len(P), good.sum()))
    P, w0 = P[good], w0[good]
    X = vec(P[:, 0], P[:, 1])
    T, ln = cKDTree(X), np.log(P[:, 2])
    e = P[:, 3] + 1j * P[:, 4]
    e /= np.maximum(np.abs(e), 1e-3) / np.minimum(np.abs(e) * 1.3, 1)
    med = np.array([np.median(ln[n]) for n in T.query_ball_point(X, 45 / km)])   # 周り 45 km とかけ離れた間隔は寄せる
    ln = np.clip(ln, med - 0.35, med + 0.35)
    r, c = np.nonzero(f > 0.01)
    lat = 90 - (r + 0.5) / 10
    q = vec(lat, (c + 0.5) / 10 - 180)
    d, i = T.query(q, k=6)
    reach = np.where(np.abs(lat) > 65, 12, 6)[:, None]   # 混ぜる広さ km。クレーターの中の砂丘は狭い所で向きが変わる
    w = w0[i] * np.exp(-0.5 * (d * km / reach) ** 2) + 1e-9 * np.exp(-d * km / 50) + 1e-30
    s = w.sum(1)
    lam, E = np.exp((w * ln[i]).sum(1) / s), (w * e[i]).sum(1) / s
    H = 0.06 * lam * np.clip(f[r, c] / 0.35, 0, 1) ** 0.7
    sd, si = cKDTree(vec(slip[:, 0], slip[:, 1])).query(q, k=5)
    lee = ((np.exp(-sd * km / 60) * np.sqrt(slip[si, 3]) + 1e-30) * np.exp(1j * np.radians(90 - slip[si, 2]))).sum(1)
    th = np.angle(E) / 2
    th = np.where(np.cos(th - np.angle(lee)) < 0, th + np.pi, th)
    E = np.abs(E) * np.exp(1j * th)
    m = np.zeros((1800, 3600, 4))
    m[..., :3] = 128, 128, np.log2(500 / 125) / 5 * 255
    m[r, c] = np.stack([128 + 127 * E.real, 128 + 127 * E.imag, np.clip(np.log2(lam / 125) / 5, 0, 1) * 255,
                        np.sqrt(np.clip(H / 300, 0, 1)) * 255], -1)
    dist, ix = distance_transform_edt(f <= 0.01, return_indices=True)   # 縁の外 2 マスは、向きと間隔だけ続ける
    g = (dist > 0) & (dist <= 2.5)
    m[g, :3] = m[ix[0][g], ix[1][g], :3]
    print("cells %d (%d of them more than 120 km from a reliable point), spacing 10/50/90%%: %s m" % (
        len(r), (d[:, 0] * km > 120).sum(), np.percentile(lam, [10, 50, 90]).round()))
    return m.round().astype("uint8")


def main():
    work = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets")
    os.makedirs(os.path.join(work, "ctx"), exist_ok=True)
    init(work, dune_cover(work, 3600, 1800))
    P = survey(work, COVER)
    path = os.path.join(out, "mars_dunes.png")
    Image.fromarray(build(P, slipfaces(work), COVER), "RGBA").save(path, optimize=True)
    print("mars_dunes.png %d bytes" % os.path.getsize(path))


if __name__ == "__main__":
    main()
