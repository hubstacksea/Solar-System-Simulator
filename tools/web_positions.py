#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""ブラウザ版の天体の位置が、デスクトップ版と同じかを確かめる（公開したブラウザ版のビルドだけで計算が壊れていないか）。

ブラウザ版を URL の dump= / only= で開き（tools/web_smoke.py。コンソールに POS の行が出る）、同じ時刻のデスクトップ版の
--dump-positions と、全天体の位置を比べる。時刻は、紀元前 2900 年・アポロ 11 号・カッシーニ・ロゼッタ・チャンドラヤーン 3 号・
アポフィスの地球接近・2150 年・西暦 2900 年。データの範囲にいるか（active）がそろい、位置の差が LIMIT_KM か、描く座標の原点からの
距離の REL_LIMIT 倍の大きい方に収まれば合格（計算は同じ倍精度。三角関数などの実装の違いで最後の桁だけ違う）。

使い方: python3 tools/web_positions.py <デスクトップ版の実行ファイル> <ブラウザ版のページの URL> <出力ディレクトリ>
  例: python3 tools/web_positions.py build/solar_voyager https://hubstacksea.github.io/Solar-System-Simulator/ shots-pos
終了コード: 合格 0、不合格 1
"""
import math
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
# J2000 からの日数（世界時）
TIMES = [-1789998.6, -11120.33, 1648.0, 5419.3, 8634.25, 10695.92, 54787.5, 328707.3]
LIMIT_KM = 0.001
REL_LIMIT = 1e-11


def parse(text):
    out = {}
    for l in text.splitlines():
        m = re.search(r"POS (\S+) \S+ (\d) (\S+) (\S+) (\S+) (.+)$", l)
        if m:
            out[(round(float(m.group(1)), 6), m.group(6).strip())] = (m.group(2) == "1", tuple(float(m.group(k)) for k in (3, 4, 5)))
    return out


def main():
    exe, url, out = sys.argv[1], sys.argv[2], sys.argv[3]
    os.makedirs(out, exist_ok=True)
    ts = ",".join("%.6f" % t for t in TIMES)
    desk = parse(subprocess.run([exe, "--dump-positions", ts], capture_output=True, text=True, timeout=600).stdout)
    r = subprocess.run([sys.executable, os.path.join(HERE, "web_smoke.py"), out, url, "?dump=%s|log:POS-END" % ts],
                       capture_output=True, text=True, timeout=1800)
    print(r.stdout.strip())
    log = os.path.join(out, "page0.log")
    web = parse(open(log, encoding="utf-8").read()) if os.path.exists(log) else {}
    bad, worst, worst_at = [], 0.0, ""
    for k, (act, p) in desk.items():
        if k not in web:
            bad.append("%s %.2f: missing in the browser" % (k[1], k[0]))
            continue
        wact, q = web[k]
        if wact != act:
            bad.append("%s %.2f: active %d / %d" % (k[1], k[0], act, wact))
        d = math.dist(p, q)
        lim = max(LIMIT_KM, REL_LIMIT * math.hypot(*p))
        if d / lim > worst:
            worst, worst_at = d / lim, "%s %.2f: %.3g km" % (k[1], k[0], d)
        if d > lim:
            bad.append("%s %.2f: %.3g km apart" % (k[1], k[0], d))
    extra = len(set(web) - set(desk))
    if not desk or extra:
        bad.append("desktop %d positions, browser %d extra" % (len(desk), extra))
    print("%s  %d positions, worst share of the limit %.2f (%s)%s" % (
        "FAIL" if bad else "PASS", len(desk), worst, worst_at, "" if not bad else "\n  " + "\n  ".join(bad[:20])))
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
