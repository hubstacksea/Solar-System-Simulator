#!/usr/bin/env python3
"""インジェニュイティの 2〜72 回目の飛行の着陸地点の表（src/ingenuity_sites.h）を作る。

使い方: python3 tools/ingenuity_sites.py m20_heli_waypoints.json naif0012.tls m2020_168_sclkscet_refit_v20.tsc
  m20_heli_waypoints.json: NASA/JPL の MMGIS の地図データ
    https://mars.nasa.gov/mmgis-maps/M20/Layers/json/m20_heli_waypoints.json
  時計の変換: NAIF の https://naif.jpl.nasa.gov/pub/naif/MARS2020/kernels/sclk/ と generic_kernels/lsk/
時刻は探査車の時計（SCLK）で書かれているので UTC に直し、1 回目の離昇からの秒にする。
"""
import json
import os
import sys

import spiceypy as sp

T0_SCLK = 672089519.3   # 1 回目の離昇（2021-04-19 07:34:10 UTC）


def et(sclk):
    return sp.scs2e(-168, "1/%d-%05d" % (int(sclk), round(sclk % 1 * 65536)))


def main():
    for k in sys.argv[2:]:
        sp.furnsh(k)
    rows = []
    with open(sys.argv[1], encoding="utf-8") as f:
        for ft in json.load(f)["features"]:
            p = ft["properties"]
            if p["Flight"] >= 2:
                rows.append((p["Flight"], et(p["SCLK_START"]), p["Lat"], p["Lon"], p["yaw"]))
    rows.sort()
    assert [r[0] for r in rows] == list(range(2, 73)) and all(a[1] < b[1] for a, b in zip(rows, rows[1:]))
    t0 = et(T0_SCLK)
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src", "ingenuity_sites.h")
    with open(out, "w", encoding="utf-8") as f:
        f.write("// tools/ingenuity_sites.py が作る。インジェニュイティの 2〜72 回目の飛行の着陸: 1 回目の離昇からの秒、北緯・東経（度）、機首の方位（北から時計回り、度）\n"
                "// データ: NASA/JPL-Caltech（MMGIS の m20_heli_waypoints）、時計の変換は NAIF の SCLK\n#pragma once\n"
                "struct HeliSite { double s, lat, lon; float yaw; };\nstatic const HeliSite HELI_SITES[] = {\n")
        for n, e, la, lo, yaw in rows:
            f.write("    {%.1f, %.8f, %.8f, %.1ff},   // %d: %s\n" % (e - t0, la, lo, yaw, n, sp.et2utc(e, "ISOC", 0)))
        f.write("};\n")
    print(len(rows), "sites;", "liftoff", sp.et2utc(t0, "ISOC", 2))


main()
