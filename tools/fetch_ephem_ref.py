#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""天体の位置の照合（tools/run_checks.py の ephem）に使う、JPL Horizons の参照の位置を取得して tools/ephem_ref.json に書く。

使い方: python3 tools/fetch_ephem_ref.py build/solar_voyager 作業ディレクトリ
（作業ディレクトリには Horizons の応答を保存する。2 回目からは保存したものを使う）

天体ごとに、シミュレータが合わせた年の範囲などから時刻を選び、その時刻の地球時（シミュレータの ΔT で世界時から換算）で
Horizons の、比べる相手の天体（下の「中心」）からの位置（ICRF、幾何学的な位置）を取って保存する。
- 惑星・冥王星: 紀元前 2900 年〜西暦 2900 年（太陽から。火星〜冥王星は系の重心）。木星〜冥王星は、Horizons に惑星の中心がある年に、
  系の重心から見た惑星の中心の位置も（シミュレータが衛星の位置と質量で惑星をずらす量）
- 月: 紀元前 2900 年〜西暦 2800 年の 約 100 年ごとと、日付の範囲の両端の近く（紀元前 2995・2950 年、西暦 2850・2950・2995 年）（地球から）
- 衛星: 1980〜2070 年（母天体から。ディモルフォスはディディモスから）
- 小惑星・彗星: 軌道要素を合わせた年の範囲（tools/fit_small_bodies.py）
- 探査機と、軌跡を持つ小惑星・彗星: データの範囲（tools/make_probe_assets.py）。シミュレータの軌跡の区間の基準の天体から（天体の区間は
  シミュレータの天体からの位置で持つので、天体の位置の誤差は入らない）。区間の境目でずれを足し込む間と、Horizons の軌跡の
  代わりに置いた所（はやぶさ 2 のリュウグウのそばの 20 km の待機位置）は除く。軌跡を間引いた時の許容の誤差も書く（tol）
- ISS・ハッブル・天宮: 軌道要素の元期の前後 6 時間（地球から）
アポロ・アルテミス・着陸機（Horizons にない）と、太陽系の外の恒星・惑星は照合しない。
"""
import hashlib
import json
import math
import os
import re
import subprocess
import sys
import time
import urllib.parse
import urllib.request

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fit_moon_orbits as FM  # noqa: E402
import fit_small_bodies as FS  # noqa: E402
import make_probe_assets as MP  # noqa: E402

UA = MP.UA
J2000 = 2451545.0
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "ephem_ref.json")

# 火星より外は衛星を含めた重心（火星の VSOP87 と Horizons との差の軌跡、木星〜冥王星の Horizons の軌跡は重心のもの。Horizons の惑星の中心は限られた
# 期間しかない。下の BODY_CENTER_YEARS）
PLANETS = [("Mercury", 199), ("Venus", 299), ("Earth", 399), ("Mars", 4), ("Jupiter", 5), ("Saturn", 6),
           ("Uranus", 7), ("Neptune", 8), ("Pluto", 9)]
PLANET_CENTERS = {"Mars": 499, "Jupiter": 599, "Saturn": 699, "Uranus": 799, "Neptune": 899, "Pluto": 999}
# 重心からのずれを比べる年: Horizons に惑星の中心がある期間の中の、PLANET_YEARS の年（木星 1600 年〜、土星 1750〜2250 年、天王星 1600〜2399 年、
# 海王星 1800〜2199 年、冥王星 1800〜2199 年）
BODY_CENTER_YEARS = {"Jupiter": (1625, 2500), "Saturn": (1875, 2125), "Uranus": (1625, 2375), "Neptune": (1875, 2125),
                     "Pluto": (1875, 2125)}
PLANET_YEARS = [-2900, -2000, -1000, 0, 1000, 1500, 1625, 1750, 1875, 2000, 2026, 2125, 2250, 2375, 2500, 3000 - 100]
SATS = [("ISS", -125544), ("Hubble", -48), ("Tiangong", -148274)]
# Horizons のデータが壊れている所（make_probe_assets.py と同じ直しを参照の位置にもする）: SLIM の
# 2023-12-25 23:52〜2024-01-09 00:01 TDB は、月中心の位置に地球から月へのベクトルがもう一つ足されている
EXTRA_EARTH_MOON = {"SLIM": (MP.jd_of("2023-12-25 23:52"), MP.jd_of("2024-01-09 00:01"))}


def tle_epoch(src, name):
    """src/solar_data.h の SATELLITES の、その衛星の軌道要素の元期（J2000 からの日数）"""
    return float(re.search(r'"%s", \d+, [-\d.]+,[^\n]*\n\s*([-\d.]+),' % re.escape(name), src).group(1))


def days(year):
    return (year - 2000) * 365.25


def horizons(work, cmd, jds, center=10):
    """cmd の center からの位置（ICRF 赤道座標 km）を、地球時のユリウス日 jds ごとに返す"""
    out = {}
    for k in range(0, len(jds), 50):
        part = jds[k:k + 50]
        q = {"format": "json", "COMMAND": "'%s'" % cmd, "CENTER": "'500@%s'" % center, "EPHEM_TYPE": "VECTORS", "REF_PLANE": "FRAME",
             "REF_SYSTEM": "ICRF", "VEC_TABLE": "1", "VEC_CORR": "NONE", "OUT_UNITS": "KM-S", "CSV_FORMAT": "YES",
             "TIME_TYPE": "TDB", "TLIST_TYPE": "JD", "TLIST": " ".join("'%.9f'" % j for j in part)}
        url = "https://ssd.jpl.nasa.gov/api/horizons.api?" + urllib.parse.urlencode(q)
        path = os.path.join(work, hashlib.sha1(url.encode()).hexdigest() + ".json")
        if not os.path.exists(path):
            data = urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": UA}), timeout=300).read()
            with open(path, "wb") as f:
                f.write(data)
            time.sleep(0.5)
        r = json.load(open(path))["result"]
        if "$$SOE" not in r:
            raise RuntimeError("Horizons %s: %s" % (cmd, r[:800]))
        rows = [l for l in r[r.index("$$SOE") + 5:r.index("$$EOE")].strip().splitlines()]
        if len(rows) != len(part):
            raise RuntimeError("Horizons %s: %d rows for %d times" % (cmd, len(rows), len(part)))
        for j, l in zip(part, rows):
            c = [x.strip() for x in l.split(",")]
            assert abs(float(c[0]) - j) < 1e-6, (cmd, c[0], j)
            out[j] = (float(c[2]), float(c[3]), float(c[4]))
    return out


def probe_spec(p, body, t):
    """探査機 p（MP.PROBES の行）の、時刻 t（J2000 からの日数）に天体 body のそばの区間の指定 (始め, 終わり, 間隔, 設定) か None"""
    for s in p[4]:
        if s[0] == body and MP.jd_of(s[1]) - J2000 <= t <= MP.jd_of(s[2]) - J2000:
            return s
    return None


def probe_tol(p, body, t, r):
    """make_probe_assets.py が軌跡を間引いた時の許容の誤差 km（太陽中心は 50 km か距離の 2e-7、天体のそばは決めた下限か距離の 1e-5）"""
    if body == 0:
        return max(50.0, 2e-7 * r)
    s = probe_spec(p, body, t)
    opt = s[4] if s and len(s) > 4 else {}
    floor = opt.get("tol") or (0.05 if body in MP.SMALL or body >= 54 else 0.5)
    return max(floor, 1e-5 * r)


def app_positions(exe, ts):
    """シミュレータの位置: {t: {名前: (有効, x, y, z)}}、{t: 地球時のユリウス日}、{(t, 名前): (探査機の区間の天体, つなぎか)}"""
    pos, jd, seg = {}, {}, {}
    for k in range(0, len(ts), 400):
        out = subprocess.run([exe, "--dump-positions", ",".join("%.9f" % t for t in ts[k:k + 400])], capture_output=True,
                             text=True, timeout=600).stdout
        for l in out.splitlines():
            if l.startswith("PSEG "):
                f = l.split(" ", 4)
                seg[(round(float(f[1]), 9), f[4])] = (int(f[2]), int(f[3]))
                continue
            if not l.startswith("POS "):
                continue
            f = l.split(" ", 7)
            t = round(float(f[1]), 9)
            jd[t] = float(f[2])
            pos.setdefault(t, {})[f[7]] = (f[3] == "1", float(f[4]), float(f[5]), float(f[6]))
    return pos, jd, seg


def main():
    exe, work = sys.argv[1], sys.argv[2]
    os.makedirs(work, exist_ok=True)
    plan = []   # (名前, 種類, Horizons の ID, 時刻 UT 日, 中心の名前, 中心の Horizons の ID または None（太陽）)
    for name, code in PLANETS:
        for y in PLANET_YEARS:
            # 木星〜冥王星は系の重心と（run_checks.py がシミュレータの惑星と衛星の位置から重心を求める）。重心から惑星の中心への
            # ずれ（衛星と反対の向き）は、Horizons に惑星の中心がある年（BODY_CENTER_YEARS）に、重心から見た中心の位置と比べる
            # （太陽から見た中心の位置は、衛星の暦の作られた時の惑星の暦の重心からのもので、DE441 の重心と天王星で 1,100 km 違う）
            c = code
            if name in BODY_CENTER_YEARS and BODY_CENTER_YEARS[name][0] <= y <= BODY_CENTER_YEARS[name][1]:
                plan.append((name, "offset", PLANET_CENTERS[name], days(y) + 0.37, name, code))
            plan.append((name, "planet", c, days(y) + 0.37, "Sun", None))
    for y in list(range(-2900, 2801, 100)) + [-2995, -2950, 2850, 2950, 2995]:
        plan.append(("Moon", "moon", 301, days(y) + 11.3, "Earth", 399))
    for m in FM.MOONS:
        name, code, center = m[0], m[1], m[2]
        for y in range(1980, 2071, 3):
            plan.append((name, "satellite", code, days(y) + 0.29 * (y % 7), next(n for n, c in PLANET_CENTERS.items() if c == center), center))
    for y in range(2019, 2026):   # ディモルフォス（2018〜2026 年。ディディモスからの位置）
        plan.append(("Dimorphos", "satellite", 120065803, days(y) + 17.1, "Didymos", 20065803))
    for b in FS.BODIES:
        name, cmd = b[0], b[1]
        y0, y1 = (int(b[2][:4]), int(b[3][:4])) if len(b) > 2 else (1980, 2070)
        n = 25
        for k in range(n):
            plan.append((name, "small", cmd, days(y0) + (days(y1) - days(y0)) * (k + 0.5) / n, "Sun", None))
    probe_cands = {}
    for p in MP.PROBES:   # 探査機は候補の 40 点から、軌跡のデータそのままの所（区間のつなぎの外）を 12 点選ぶ（下）
        if p[0] in BODY_CENTER_YEARS:   # 木星〜冥王星の軌跡は上の惑星の点で比べる
            continue
        name, code, a, b = p[0], p[1], MP.jd_of(p[2]) - J2000, MP.jd_of(p[3]) - J2000
        b = min(b, days(2040))
        margin = min(1.0, (b - a) / 20)
        probe_cands[name] = (code, [a + margin + (b - a - 2 * margin) * (k + 0.5) / 40 for k in range(40)])
    sat_src = open(os.path.join(HERE, "..", "src", "solar_data.h"), encoding="utf-8").read()
    for name, code in SATS:
        ep = tle_epoch(sat_src, name)
        for h in (-6, -3, 0, 3, 6):
            plan.append((name, "tle", code, ep + h / 24.0, "Earth", 399))

    ts = sorted({round(x[3], 9) for x in plan} | {round(t, 9) for _, c in probe_cands.values() for t in c})
    app, jd, seg = app_positions(exe, ts)
    names = list(next(iter(app.values())).keys())
    # 探査機: シミュレータの軌跡の区間の基準の天体からの位置で比べる（天体の区間はシミュレータの天体からの位置なので、天体の
    # 位置の誤差は入らない）。区間の境目でずれを足し込む間（つなぎ）は除く
    rows = {p[0]: p for p in MP.PROBES}
    for name, (code, cands) in probe_cands.items():
        def usable(t):
            body, blend = seg.get((round(t, 9), name), (None, 1))
            s = probe_spec(rows[name], body, t) if body else None
            return blend == 0 and not (s and len(s) > 4 and "home" in s[4])
        ok = [t for t in cands if usable(t)]
        pick = [ok[int(k * len(ok) / 12)] for k in range(min(12, len(ok)))]
        for t in pick:
            body = seg[(round(t, 9), name)][0]
            if body == 0:
                plan.append((name, "probe", code, t, "Sun", None))
            else:
                plan.append((name, "probe", code, t, names[body], MP.PLANETS[body][0]))
    full = [(name, kind, code, round(t, 9), cn, cc) for name, kind, code, t, cn, cc in plan]

    # Horizons の位置は、中心の天体から直接取る（探査機の軌跡は Horizons の天体中心の位置そのままで、太陽中心どうしの差に
    # すると、探査機の軌道の解が作られた時の惑星の暦と DE441 の違いが入る。ガリレオの木星のそばで 230 km）
    need = {}
    for name, kind, code, t, cn, cc in full:
        need.setdefault((code, cc or 10), set()).add(jd[t])
        if name in EXTRA_EARTH_MOON:
            need.setdefault((301, 399), set()).add(jd[t])
    # 太陽中心の位置が求まらない機体（ディープ・インパクトの衝突機）は、make_probe_assets.py と同じく天体からの位置に
    # その天体の太陽中心の位置を足す
    via = {p[1]: MP.PLANETS[p[5]["via"]][0] for p in MP.PROBES if len(p) > 5 and "via" in p[5]}
    for code, vc in via.items():
        if (code, 10) in need:
            js = need.pop((code, 10))
            need.setdefault((code, vc), set()).update(js)
            need.setdefault((vc, 10), set()).update(js)
    hz = {}
    for k, ((code, cen), js) in enumerate(sorted(need.items(), key=lambda x: str(x[0]))):
        print("  horizons %s from %s (%d times) %d/%d" % (code, cen, len(js), k + 1, len(need)), flush=True)
        hz[(code, cen)] = horizons(work, code, sorted(js), cen)
    # 太陽中心を確定版の表から作った探査機（スターダスト・はやぶさ2 など）は、表の期間は表の位置と比べる（Horizons は予測や計画のまま）
    states = {p[0]: p[5]["helio_states"] for p in MP.PROBES if len(p) > 5 and "helio_states" in p[5]}
    samples = []
    for name, kind, code, t, cn, cc in full:
        j = jd[t]
        if (code, cc or 10) in hz:
            p = hz[(code, cc or 10)][j]
        else:   # via
            r, h = hz[(code, via[code])][j], hz[(via[code], 10)][j]
            p = tuple(r[i] + h[i] for i in range(3))
        a, b = EXTRA_EARTH_MOON.get(name, (0, 0))
        if a <= j <= b:
            m = hz[(301, 399)][j]
            p = tuple(p[i] - m[i] for i in range(3))
        if kind == "probe" and name in states:
            tab = MP.read_states(states[name], seg[(t, name)][0])
            if tab and tab[0][0] <= j - J2000 <= tab[-1][0] and any(a <= j - J2000 <= b for a, b in MP.read_spans(states[name])):
                x, y, z = MP.track_at(tab, [r[0] for r in tab], j - J2000)[0]
                e = math.radians(84381.448 / 3600)   # 表は黄道座標
                p = (x, y * math.cos(e) - z * math.sin(e), y * math.sin(e) + z * math.cos(e))
        ref = [round(x, 6) for x in p]
        samples.append({"body": name, "kind": kind, "t": t, "jd": j, "center": cn, "ref": ref})
        if kind == "planet" and name in BODY_CENTER_YEARS:   # 系の重心と比べる
            samples[-1]["barycenter"] = 1
        if kind == "probe":
            samples[-1]["tol"] = round(probe_tol(rows[name], seg[(t, name)][0], t, sum(x * x for x in ref) ** 0.5), 4)
    sat_epochs = {name: tle_epoch(sat_src, name) for name, _ in SATS}
    with open(OUT, "w") as f:
        json.dump({"source": "JPL Horizons (DE441 and the small-body and spacecraft solutions), geometric ICRF km",
                   "generated": time.strftime("%Y-%m-%d"), "tle_epochs": sat_epochs, "samples": samples}, f, indent=0)
    print("wrote %s: %d samples" % (OUT, len(samples)))


if __name__ == "__main__":
    main()
