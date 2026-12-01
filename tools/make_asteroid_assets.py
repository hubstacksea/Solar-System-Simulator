#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""小惑星帯・トロヤ群・太陽系外縁天体などの粒 (assets/asteroids.bin) を JPL の小天体データベースから作る。

データ: JPL Small-Body Database Query API (https://ssd-api.jpl.nasa.gov/sbdb_query.api) の軌道要素
（太陽中心・黄道 J2000 の接触軌道要素）。選ぶ天体:
  - 小惑星帯 (MBA): 絶対等級 H < 15（明るい約 6 万個）
  - 小惑星帯の内側・外側 (IMB, MCA, OMB: ヒルダ群など): H < 16
  - 地球近傍小惑星 (NEO): H < 18
  - 木星のトロヤ群 (TJN)、ケンタウルス族 (CEN)、太陽系外縁天体 (TNO): すべて

出力形式（リトルエンディアン）:
  uint32 個数
  1 個あたり 15 バイト: float32 軌道長半径 [AU],
                       float16 離心率, 軌道傾斜角, 昇交点黄経, 近日点引数, J2000 での平均近点角 [deg],
                       uint8 種類（下位 4 ビット。0: 小惑星帯, 1: 地球近傍, 2: トロヤ群, 3: ケンタウルス族・太陽系外縁天体）と
                             共鳴（上位 4 ビット。0: なし, 1〜4: RESONANCES の番号 + 1）
（平均近点角は元期から 2 体問題の平均運動で J2000 へ戻した値。描画は目安なので精度は 0.1° 程度で足りる。
 木星・海王星と共鳴している天体は、軌道長半径からの平均運動ではなく共鳴の平均運動（惑星の平均運動の比の倍）で戻し、
 アプリもその平均運動で進める（src/app/sky.h の LoadAsteroids。比の表は同じ）。軌道長半径（接触軌道要素。秤動で揺れる）
 からの平均運動では、元期から離れるほど惑星との位置の関係が崩れ、群が軌道の上に一様に広がってしまう。
 共鳴している天体は、軌道長半径の範囲と、元期の共鳴角が秤動の範囲にあることで選ぶ（木星のトロヤ群は SBDB の分類のまま）。
 共鳴角の範囲は、元期の共鳴角の分布で群の外がほぼ空になる所。2:1・5:2 など、分布に偏りが見えない共鳴は入れない）

使い方: python3 tools/make_asteroid_assets.py <作業ディレクトリ> [出力先=assets]
必要なもの: NumPy（ダウンロード 約 20 MB）
"""
import json
import os
import sys
import urllib.parse
import urllib.request

import numpy as np

UA = "SolarSystemVoyager-asset-build/1.0 (https://github.com/hubstacksea/Solar-System-Simulator)"
API = "https://ssd-api.jpl.nasa.gov/sbdb_query.api"
J2000 = 2451545.0
GAUSS = 0.01720209895  # rad/日（太陽の重力定数の平方根）
# 木星・海王星の平均黄経 L0 + L1 T（deg、T は J2000 からのユリウス世紀。JPL の惑星の近似軌道要素）
JUPITER_L = (34.39644, 3034.74612775)
NEPTUNE_L = (-55.12002969, 218.45945325)
# 共鳴: 惑星, p, q（天体の平均運動は惑星の q/p 倍。共鳴角 p λ − q λP − (p − q) ϖ。木星の内側のヒルダ群は q > p）,
#       種類, 軌道長半径の範囲 AU, 共鳴角の秤動の中心 deg（複数可）と半幅 deg（None は範囲で選ばない）
RESONANCES = [
    (JUPITER_L, 1, 1, 2, None, None, None),                   # 木星のトロヤ群（SBDB の TJN）
    (JUPITER_L, 2, 3, 0, (3.7, 4.2), (0.0,), 100),            # ヒルダ群（離心率 0.3 未満・傾斜角 20° 未満も）
    (NEPTUNE_L, 1, 1, 3, (29.9, 30.4), (60.0, 300.0), 40),    # 海王星のトロヤ群（L4・L5）
    (NEPTUNE_L, 3, 2, 3, (39.2, 39.7), (180.0,), 120),        # 冥王星族
]
# 名前, 条件, 種類
GROUPS = [
    ("mba", {"sb-class": "MBA", "sb-cdata": '{"AND":["H|LT|15"]}'}, 0),
    ("imb_mca_omb", {"sb-class": "IMB,MCA,OMB", "sb-cdata": '{"AND":["H|LT|16"]}'}, 0),
    ("neo", {"sb-group": "neo", "sb-cdata": '{"AND":["H|LT|18"]}'}, 1),
    ("tjn", {"sb-class": "TJN"}, 2),
    ("cen_tno", {"sb-class": "CEN,TNO"}, 3),
]


def query(work, name, cond):
    path = os.path.join(work, name + ".json")
    if not os.path.exists(path):
        q = {"fields": "a,e,i,om,w,ma,epoch", "sb-kind": "a"}
        q.update(cond)
        url = API + "?" + urllib.parse.urlencode(q)
        print("download", name)
        req = urllib.request.Request(url, headers={"User-Agent": UA})
        with urllib.request.urlopen(req, timeout=900) as r, open(path + ".part", "wb") as f:
            f.write(r.read())
        os.rename(path + ".part", path)
    with open(path, encoding="utf-8") as f:
        d = json.load(f)
    rows = [r for r in d["data"] if all(x is not None for x in r)]
    return np.array(rows, dtype=np.float64)


def main():
    work = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else "assets"
    os.makedirs(work, exist_ok=True)
    parts = []
    for name, cond, kind in GROUPS:
        a = query(work, name, cond)
        a = a[(a[:, 0] > 0) & (a[:, 1] < 1)]   # 楕円軌道だけ
        rec = np.zeros(len(a), dtype=[("a", "<f4"), ("e", "<f2"), ("i", "<f2"), ("om", "<f2"), ("w", "<f2"),
                                      ("m", "<f2"), ("k", "u1")])
        rec["a"], rec["e"], rec["i"], rec["om"], rec["w"], rec["k"] = a[:, 0], a[:, 1], a[:, 2], a[:, 3], a[:, 4], kind
        n = np.degrees(GAUSS / a[:, 0] ** 1.5)  # deg/日
        # 共鳴: 書き出した軌道長半径・離心率・傾斜角（アプリと同じ値）と、元期の共鳴角で選ぶ
        ra, re, ri = rec["a"].astype(np.float64), rec["e"].astype(np.float64), rec["i"].astype(np.float64)
        pom = a[:, 3] + a[:, 4]
        lam = pom + a[:, 5]
        for k, (pl, p, q, kd, arange, centers, half) in enumerate(RESONANCES):
            if kd != kind:
                continue
            sel = np.ones(len(a), bool)
            if arange:
                sel &= (ra > arange[0]) & (ra < arange[1])
            if k == 1:
                sel &= (re < 0.3) & (ri < 20)
            if centers:
                lp = pl[0] + pl[1] * (a[:, 6] - J2000) / 36525.0
                sig = (p * lam - q * lp - (p - q) * pom) % 360.0
                near = np.zeros(len(a), bool)
                for c in centers:
                    near |= np.abs((sig - c + 180.0) % 360.0 - 180.0) < half
                sel &= near
            n[sel] = pl[1] / 36525.0 * q / p
            rec["k"][sel] = kind | ((k + 1) << 4)
        rec["m"] = (a[:, 5] - n * (a[:, 6] - J2000)) % 360.0
        parts.append(rec)
        print("%-12s %6d" % (name, len(a)))
    allrec = np.concatenate(parts)
    with open(os.path.join(out, "asteroids.bin"), "wb") as f:
        f.write(np.uint32(len(allrec)).tobytes())
        f.write(allrec.tobytes())
    print("total", len(allrec), "->", 4 + allrec.nbytes, "bytes")


if __name__ == "__main__":
    main()
