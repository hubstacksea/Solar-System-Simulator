#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""時とともに古くなるデータを新しくする: ΔT の観測値と、ISS・ハッブル・天宮の軌道要素（TLE）。

1. ΔT（地球時 − UT1）: IERS EOP 20 C04（パリ天文台。UT1 − UTC の日ごとの値）と、JPL Horizons の TDB − UTC（5 日ごと）から
   ΔT = (TDB − UTC) − (UT1 − UTC) を求め、1962.25 年から C04 の最後の日まで 0.25 年ごとの表にして、src/app/bodies.h の
   DELTA_T_LAST・DELTA_T_SLOPE（最後の 1.6 年の変化）・DELTA_T_OBS を書き換える
2. TLE: CelesTrak の最新の TLE（ISS 25544、ハッブル 20580、天宮 48274）で、src/solar_data.h の SATELLITES の軌道要素の行を書き換える
3. README（日本語・英語）と THIRD_PARTY_NOTICES.md の、ΔT の観測値の終わりの月と TLE の日付を書き換える

その後は、ビルドし直して tools/fetch_ephem_ref.py で照合の参照の位置を取り直し、tools/run_checks.py を流す。

使い方: python3 tools/update_time_data.py 作業ディレクトリ
（作業ディレクトリにダウンロードしたものを置く。毎回新しく取る）
"""
import datetime
import json
import os
import re
import sys
import urllib.parse
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")
UA = "solar-voyager-tools"
C04_URL = "https://hpiers.obspm.fr/iers/eop/eopc04/eopc04.1962-now"
SATS = [("ISS", 25544), ("Hubble", 20580), ("Tiangong", 48274)]   # 天宮は天和の番号
MONTHS = ["January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"]


def fetch(url, path):
    data = urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": UA}), timeout=300).read()
    with open(path, "wb") as f:
        f.write(data)
    return data.decode("utf-8", "replace")


def year_of_mjd(mjd):
    return 2000 + (mjd + 2400000.5 - 2451545.0) / 365.25


def delta_t(work):
    """[(年, ΔT 秒)]（5 日ごと）と C04 の最後の日"""
    dut, last = {}, None
    for l in fetch(C04_URL, os.path.join(work, "eopc04.txt")).splitlines():
        if l.startswith("#") or not l.strip():
            continue
        f = l.split()
        dut[round(float(f[4]))] = float(f[7])
        last = datetime.date(int(f[0]), int(f[1]), int(f[2]))
    # Horizons の TDB − UT は、1962 年 1 月 20 日からが観測に基づく値
    q = {"format": "json", "COMMAND": "'10'", "CENTER": "'500@399'", "EPHEM_TYPE": "OBSERVER", "QUANTITIES": "'30'",
         "CSV_FORMAT": "YES", "START_TIME": "'1962-01-20'", "STOP_TIME": "'%s'" % last.isoformat(), "STEP_SIZE": "'5 d'",
         "TIME_TYPE": "UT", "CAL_FORMAT": "JD"}
    res = json.loads(fetch("https://ssd.jpl.nasa.gov/api/horizons.api?" + urllib.parse.urlencode(q), os.path.join(work, "tdb_ut.json")))["result"]
    rows = res[res.index("$$SOE") + 5:res.index("$$EOE")].strip().splitlines()
    out = []
    for l in rows:
        f = l.split(",")
        mjd = round(float(f[0]) - 2400000.5)
        if mjd in dut:
            out.append((year_of_mjd(mjd), float(f[3]) - dut[mjd]))
    assert len(out) > 4000, len(out)
    return out, last


def delta_t_table(obs):
    def at(y):
        for (y0, v0), (y1, v1) in zip(obs, obs[1:]):
            if y0 <= y <= y1:
                return v0 + (v1 - v0) * (y - y0) / (y1 - y0)
    ys = [1962.25 + k / 4 for k in range(int((obs[-1][0] - 1962.25) * 4) + 1)]
    vals = [at(y) for y in ys]
    err = 0.0
    for y, v in obs:
        if ys[0] <= y <= ys[-1]:
            k = min(int((y - 1962.25) * 4), len(vals) - 2)
            err = max(err, abs(vals[k] + (vals[k + 1] - vals[k]) * (y - ys[k]) * 4 - v))
    tail = obs[-120:]   # 最後の 1.6 年の変化（最小二乗の傾き）
    mx = sum(y for y, _ in tail) / len(tail)
    mv = sum(v for _, v in tail) / len(tail)
    slope = sum((y - mx) * (v - mv) for y, v in tail) / sum((y - mx) ** 2 for y, _ in tail)
    return vals, slope, err


def tle(work, norad):
    text = fetch("https://celestrak.org/NORAD/elements/gp.php?CATNR=%d&FORMAT=TLE" % norad, os.path.join(work, "tle_%d.txt" % norad))
    l1, l2 = [l for l in text.splitlines() if l[:2] in ("1 ", "2 ")][:2]
    for l in (l1, l2):   # 行末のチェックサム
        s = sum(int(c) if c.isdigit() else (1 if c == "-" else 0) for c in l[:68]) % 10
        assert s == int(l[68]), ("checksum", l)
    yy, doy = int(l1[18:20]), float(l1[20:32])
    year = 2000 + yy if yy < 57 else 1900 + yy
    ep = datetime.datetime(year, 1, 1) + datetime.timedelta(days=doy - 1)
    epoch = (ep - datetime.datetime(2000, 1, 1, 12)).total_seconds() / 86400
    ndot = float(l1[33:43])
    return {"epoch": epoch, "when": ep, "n": float(l2[52:63]), "ndot": ndot, "e": float("0." + l2[26:33].strip()),
            "i": float(l2[8:16]), "node": float(l2[17:25]), "argp": float(l2[34:42]), "M": float(l2[43:51])}


def rep(path, pattern, repl, count=1):
    s = open(path, encoding="utf-8").read()
    s2, n = re.subn(pattern, repl, s, flags=re.S)
    assert n == count, (path, pattern[:60], n)
    with open(path, "w", encoding="utf-8") as f:
        f.write(s2)


def main():
    work = sys.argv[1]
    os.makedirs(work, exist_ok=True)
    obs, last = delta_t(work)
    vals, slope, err = delta_t_table(obs)
    B = os.path.join(ROOT, "src", "app", "bodies.h")
    body = ",\n".join("    " + ", ".join("%.2f" % v for v in vals[i:i + 12]) for i in range(0, len(vals), 12))
    rep(B, r'static const char\* const DELTA_T_LAST = "[0-9-]+";', 'static const char* const DELTA_T_LAST = "%s";' % last.isoformat())
    rep(B, r"static const double DELTA_T_SLOPE = [-0-9.]+;", "static const double DELTA_T_SLOPE = %.3f;" % slope)
    rep(B, r"(static const double DELTA_T_OBS\[\] = \{\n).*?(\};)", lambda m: m.group(1) + body + m.group(2))
    print("ΔT: %d values to %s (last %.2f s, slope %.3f s/yr, interpolation error %.3f s)" % (len(vals), last, vals[-1], slope, err))

    S = os.path.join(ROOT, "src", "solar_data.h")
    whens = []
    for name, norad in SATS:
        t = tle(work, norad)
        whens.append(t["when"])
        row = "%.6f, %.8f, %.3e, %.8f, %.4f, %.4f, %.4f, %.4f},  // %s" % (
            t["epoch"], t["n"], t["ndot"], t["e"], t["i"], t["node"], t["argp"], t["M"], t["when"].strftime("%Y-%m-%dT%H:%M:%S"))
        row = re.sub(r"(\d)e([-+])0*(\d)", r"\1e\g<2>0\3", row)   # 5.372e-05 の形
        rep(S, r'(\{"[^"]*", "%s", \d+, [-\d.]+,[^\n]*\n\s*)[^\n]*' % re.escape(name), lambda m: m.group(1) + row)
        print("TLE %s: epoch %s" % (name, t["when"]))

    # README: ΔT の観測値の終わりの月と、TLE の日付（いちばん早いもの）
    w = min(whens)
    rep(os.path.join(ROOT, "README.md"), r"from 1962 to [A-Z][a-z]+ \d{4}", "from 1962 to %s %d" % (MONTHS[last.month - 1], last.year))
    rep(os.path.join(ROOT, "README.ja.md"), r"1962 年〜\d{4} 年 \d+ 月", "1962 年〜%d 年 %d 月" % (last.year, last.month))
    rep(os.path.join(ROOT, "README.md"), r"TLE of \d+ [A-Z][a-z]+ \d{4}", "TLE of %d %s %d" % (w.day, MONTHS[w.month - 1], w.year))
    rep(os.path.join(ROOT, "README.ja.md"), r"TLE、\d{4} 年 \d+ 月 \d+ 日", "TLE、%d 年 %d 月 %d 日" % (w.year, w.month, w.day))
    rep(os.path.join(ROOT, "THIRD_PARTY_NOTICES.md"), r"\) as of \d+ [A-Z][a-z]+ \d{4}, obtained by",
        ") as of %d %s %d, obtained by" % (w.day, MONTHS[w.month - 1], w.year))
    print("next: rebuild, python3 tools/fetch_ephem_ref.py build/solar_voyager <work>, python3 tools/run_checks.py")


if __name__ == "__main__":
    main()
