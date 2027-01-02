#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""リリース前の確認をまとめて実行する（ビルド済みの実行ファイルを使う。外部のライブラリは不要）。

  1. データ: --check-assets ですべての埋め込みデータを読めるか
  1b. 天体の動き: --check-motion で、全天体の位置が途中で飛ばず、数値として壊れていないか（紀元前 3000 年〜西暦 3000 年の
     時刻と区切りの時刻、探査機の全期間を 10 分おき、アポロ・アルテミスを 1 分おき、着陸機の降下を 5 秒おき。2.85.0〜2.91.0 で
     あかつき・マンガルヤーンの位置がまれに何千万 km 外れていた）
  1c. 天体の位置: --dump-positions の全天体の位置を、tools/ephem_ref.json の JPL Horizons の位置（2,298 点。
     tools/fetch_ephem_ref.py で作る）と比べ、README に書いた精度に収まるか。惑星は 60 km（火星〜冥王星は系の重心）、重心から
     惑星の中心へのずれ（衛星の位置と質量から）で 10 km、月は 6 km（式と Horizons の差の軌跡の間引きの許容 5 km）、衛星と小惑星・彗星は
     src/solar_data.h の行末に書いた最大の差の 1.1 倍 + 0.02°（ディモルフォスは DART の衝突の前 1°・後 8°）、探査機は軌跡を
     間引いた時の許容の誤差の 1.1 倍（探査機が消えていないかも）、ISS・ハッブル・天宮は軌道要素の元期の前後 6 時間で 15 km
  1d. 探査機の軌跡の継ぎ目: tools/make_probe_assets.py が Horizons の軌跡の解の継ぎ目を混ぜた窓（tools/probe_blends.json）で、
     配布する assets/probes.bin（同じ時に書いたハッシュと一致するか）の軌跡の、中心の天体の重力のほかの加速度が、重力（か
     ずれを窓で消すのに要る分）の 100 倍を超えないか。混ぜ方が壊れると何千倍にもなる（2.91.0 までの OSIRIS-REx の 2019-02-01）
  1e. 古くなるデータ: ISS・ハッブル・天宮の軌道要素（TLE）の元期が 45 日より古くないか（数日で数百 km ずれる）と、ΔT の観測値の
     終わり（src/app/bodies.h の DELTA_T_LAST）が 1 年より古くないか。古ければ tools/update_time_data.py で新しくする
  2. 日食: 9 件の日食（紀元前 763 年〜2950 年）が NASA の日食表（Espenak & Meeus, Five Millennium Catalog of
     Solar Eclipses）と、時刻 3 分・食の中心 2° 以内（緯度・経度は整数の度で出るので 1° は丸め）で合うか
  3. 歴史: イベント一覧の「歴史」のページの件数
  4. 探査機の旅: 全機体の行程が時刻の順に並び、出発から到達までそろっているか
  5. ブラウザ版のフォント: web/NotoSansJP-subset.ttf に、画面に出る文字（src の文字列と星の名前）がすべて入っているか
  6. ブラウザ版のシェーダ: 頂点シェーダで手続きの起伏（bumpAt）を呼ぶ所が 1 つだけか（何か所にも書くと、Windows の
     Chrome（WebGL を Direct3D に変換する）でシェーダの変換が終わらず起動しなくなる。2.51.0 で起きた）
  6b. ブラウザ版の位置: 手元でビルドしたブラウザ版（build-web。src・assets より新しいこと）を headless Chrome で開き、40 の時刻の
     全天体の位置がデスクトップ版と同じか（tools/web_positions.py）。公開する前に、ブラウザ版のビルドだけで計算が壊れていないか
  6c. ブラウザ版の起動時のデータの大きさ: build-web の index.data と、前の版（最新のタグ）の同じファイルの合計を、そのままと
     gzip で縮めた大きさで出す（表示だけで、合否は付けない。データを足して起動が遅くなるのに気づくため）
  7. ワープ（画面が要る）: すべての天体へワープ演出を通してワープし、着いた後にターゲットが正面（2.5° 以内）にあり、
     1 秒間で機首が動かず、位置が数値として壊れていないか
  8. 地表すれすれの光速飛行（画面が要る）: 扁平な惑星の北緯 45° の高度 20 km から光速エンジンで飛び出し、
     まだ地表すれすれ（高度 30 km 以下）にいる間に、画面の下側の明るさが急に落ちる（表面が消える）フレームがないか。
     （上昇して地平線が画面から外れたことによる暗さは数えない）
  9. 高緯度の低空飛行（画面が要る）: 月の南緯 70° を地表すれすれにジェット機で飛び、画面の下側に暗い所（地面が消えて
     見える空）が 3 割を超えるフレームがないか。描いた地形と CPU の地表の高さがずれると、地面が手前で切り取られる
     （2.70.10 で直した、シェーダの緯度を GPU の asin で求めていたずれ）。日時は固定（クレーターの影の付き方を一定にする）

使い方: python3 tools/run_checks.py [実行ファイル=build/solar_voyager] [--no-display] [--jobs N] [--web ディレクトリ=build-web] [--no-web]
画面が要る確認は DISPLAY（Linux）が必要。画面のない環境では --no-display で飛ばす。6b は Chrome が要る（ない環境では --no-web）。
"""
import concurrent.futures
import hashlib
import json
import math
import os
import re
import socket
import struct
import subprocess
import sys
import tempfile
import time
import zlib

# NASA の日食表の値（世界時 = 表の力学時 − ΔT）: (探し始める年, 日付, 世界時の時:分, 緯度, 経度)
ECLIPSES = [
    (2027.5, "2027-08-02", "10:06", 26, 33),
    (2027.5, "2028-01-26", "15:07", 3, -52),
    (1599.9, "1600-07-10", "12:34", 38, -3),
    (999.9, "1000-04-07", "08:55", 19, 41),
    (999.9, "1000-09-30", "11:19", -11, 4),
    (0.9, "0001-06-10", "03:48", 44, 121),
    (-584.0, "-0584-05-28", "14:22", 38, -45),
    (-762.3, "-0762-06-15", "08:14", 39, 54),
    (2950.0, "2950-01-09", "13:57", -13, -28),
]
HISTORY_COUNT = 18
OBLATE = [4, 5, 6, 7, 8]   # 火星・木星・土星・天王星・海王星


def run(exe, args, timeout=180, env=None):
    e = dict(os.environ)
    if env:
        e.update(env)
    return subprocess.run([exe] + args, capture_output=True, text=True, timeout=timeout, env=e).stdout


def hours_until(year):
    now = (time.time() - 946728000) / 86400
    return ((year - 2000) * 365.25 - now) * 24


def check_assets(exe):
    out = run(exe, ["--check-assets"])
    m = re.search(r"bodies (\d+).*missing (\d+)", out)
    ok = bool(m) and m.group(2) == "0"
    return ok, out.strip().splitlines()[-1] if out.strip() else "no output"


def check_motion(exe):
    out = run(exe, ["--check-motion"], timeout=1800)
    m = re.search(r"motion samples (\d+), bodies (\d+), bad (\d+)", out)
    ok = bool(m) and m.group(3) == "0"
    bad = [l for l in out.splitlines() if l.startswith("BAD ")]
    return ok, ("%s samples, %s bodies" % (m.group(1), m.group(2)) if ok else "; ".join(bad[:5]) or (out.strip().splitlines() or ["no output"])[-1])


HERE = os.path.dirname(os.path.abspath(__file__))
DIMORPHOS_IMPACT = 8304.4683354514   # 2022-09-26 23:14:24.183 UTC（J2000 からの日数）


def moon_shares(src):
    """{惑星: [(衛星, 衛星の質量 / 系の質量)]}（src/solar_data.h の MakePlanet・MakeMoon の質量）"""
    mass = {m.group(1): float(m.group(2)) for m in re.finditer(r'MakePlanet\("[^"]*", "(\w+)", [-\d.e]+, [-\d.e]+, ([-\d.e]+)', src)}
    idx = {"B_" + k.upper(): k for k in mass}
    moons = {}
    for m in re.finditer(r'MakeMoon\("[^"]*", "(\w+)", (B_\w+), [-\d.e]+, ([-\d.e]+)', src):
        if m.group(2) in idx:
            moons.setdefault(idx[m.group(2)], []).append((m.group(1), float(m.group(3))))
    return {p: [(n, w / (mass[p] + sum(x for _, x in ms))) for n, w in ms] for p, ms in moons.items()}


def ephem_limits(src):
    """src/solar_data.h の行末の最大の差 deg: 衛星（ORBITS の「最大 X°」）と小惑星・彗星（SMALL の「±X°」）"""
    sat = {m.group(1): float(m.group(2)) for m in re.finditer(r'\{"(\w+)", [^{}]*\},\s*// 最大 ([0-9.]+)°', src)}
    small = {m.group(1): float(m.group(2)) for m in re.finditer(r'\{"([^"]+)", [^{}]*\},\s*// ±([0-9.]+)°', src)}
    return sat, small


def ephem_limit(s, sat, small):
    """照合の点 s の許容: ("angle", 秒角) か ("km", km)"""
    k, b = s["kind"], s["body"]
    if k == "planet":   # 軌跡（間引きの許容 50 km。水星〜火星は VSOP87 との差の軌跡）。木星〜冥王星は系の重心と
        return "km", 60.0
    if k == "offset":   # 衛星の質量（質量比の違いで冥王星は 4 km ほど）と衛星の位置の誤差
        return "km", 10.0
    if k == "moon":   # 式と Horizons の差の軌跡（間引きの許容 5 km）
        return "km", 6.0
    if k == "satellite":
        if b == "Dimorphos":
            return "angle", 3600.0 * (1.0 if s["t"] < DIMORPHOS_IMPACT else 8.0)
        return "angle", (sat[b] * 1.1 + 0.02) * 3600
    if k == "small":
        return "angle", (small[b] * 1.1 + 0.02) * 3600
    if k == "probe":
        return "km", s["tol"] * 1.1 + 0.01
    return "km", 15.0   # tle


def check_ephem(exe):
    ref = json.load(open(os.path.join(HERE, "ephem_ref.json")))
    src = open(os.path.join(HERE, "..", "src", "solar_data.h"), encoding="utf-8").read()
    sat, small = ephem_limits(src)
    shares = moon_shares(src)
    # ISS・ハッブル・天宮の軌道要素を新しくしたら、参照も取り直す
    for name, ep in ref["tle_epochs"].items():   # 元期の読み方は tools/fetch_ephem_ref.py の tle_epoch と同じ
        m = re.search(r'"%s", \d+, [-\d.]+,[^\n]*\n\s*([-\d.]+),' % re.escape(name), src)
        if not m or abs(float(m.group(1)) - ep) > 1e-6:
            return False, "%s: TLE epoch changed; rerun tools/fetch_ephem_ref.py" % name
    ts = sorted({s["t"] for s in ref["samples"]})
    app = {}
    for k in range(0, len(ts), 400):
        out = run(exe, ["--dump-positions", ",".join("%.9f" % t for t in ts[k:k + 400])], timeout=600)
        for l in out.splitlines():
            if l.startswith("POS "):
                f = l.split(" ", 7)
                app.setdefault(round(float(f[1]), 9), {})[f[7]] = (f[3] == "1", float(f[4]), float(f[5]), float(f[6]))
    bad, worst = [], {}
    for s in ref["samples"]:
        A = app.get(round(s["t"], 9), {})
        if s["body"] not in A or s["center"] not in A:
            bad.append("%s %.2f: missing" % (s["body"], s["t"]))
            continue
        a, c = A[s["body"]], A[s["center"]]
        # 系の重心: 惑星の中心 + Σ (衛星 − 惑星) × 衛星の質量 / 系の質量（src/solar_data.h の質量）
        bary = lambda p: (p[0],) + tuple(p[i] + sum((A[mn][i] - p[i]) * q for mn, q in shares[s["body"]]) for i in (1, 2, 3))
        if "barycenter" in s:
            a = bary(a)
        if s["kind"] == "offset":   # 系の重心から見た惑星の中心
            c = bary(a)
        if not a[0] and s["kind"] in ("probe", "tle"):
            bad.append("%s %.2f: inactive" % (s["body"], s["t"]))
            continue
        v = [a[i + 1] - c[i + 1] for i in range(3)]
        r = s["ref"]
        kind, lim = ephem_limit(s, sat, small)
        if kind == "km":
            err = math.dist(v, r)
        else:
            nv, nr = math.hypot(*v), math.hypot(*r)
            err = math.degrees(math.acos(max(-1.0, min(1.0, sum(x * y for x, y in zip(v, r)) / (nv * nr))))) * 3600 if nv > 0 else 1e9
        w = worst.get(s["kind"])
        if not w or err / lim > w[0]:
            worst[s["kind"]] = (err / lim, s["body"], 2000 + s["t"] / 365.25)
        if err > lim:
            bad.append("%s %.1f: %.3g %s > %.3g" % (s["body"], 2000 + s["t"] / 365.25, err, "km" if kind == "km" else "arcsec", lim))
    info = ", ".join("%s %.0f%% (%s %.0f)" % (k, w[0] * 100, w[1], w[2]) for k, w in sorted(worst.items()))
    return not bad, ("; ".join(bad[:6]) + (" (+%d)" % (len(bad) - 6) if len(bad) > 6 else "")) if bad else \
        "%d samples, worst share of the limit: %s" % (len(ref["samples"]), info)


def probe_knots(path):
    """assets/probes.bin の探査機ごとの点の時刻（地球時。J2000 からの日数）"""
    sys.path.insert(0, HERE)
    import probes_codec
    data = probes_codec.read(path)
    off, out = 4, {}
    for _ in range(struct.unpack_from("<I", data, 0)[0]):
        name, nseg = struct.unpack_from("<32sI", data, off)
        off += 36
        ts = []
        for _ in range(nseg):
            body = struct.unpack_from("<i", data, off)[0]
            off += 4 + 48 + (8 if body & 0x10000 else 0)
            n = struct.unpack_from("<I", data, off)[0]
            off += 4
            ts += [struct.unpack_from("<d", data, off + 44 * j)[0] for j in range(n)]
            off += 44 * n
        out[name.split(b"\0")[0].decode()] = sorted(ts)
    assert off == len(data), (off, len(data))
    return out


def check_blends(exe):
    side = json.load(open(os.path.join(HERE, "probe_blends.json")))
    with open(os.path.join(HERE, "..", "assets", "probes.bin"), "rb") as f:
        if hashlib.sha256(f.read()).hexdigest() != side["probes_sha256"]:
            return False, "assets/probes.bin is not the one tools/probe_blends.json was written with; rerun tools/make_probe_assets.py"
    blends = side["blends"]
    knots = probe_knots(os.path.join(HERE, "..", "assets", "probes.bin"))
    # 窓の時刻は地球時（TDB）。アプリの ΔT で世界時にする
    mids = ["%.9f" % ((b["t0"] + b["t1"]) / 2) for b in blends]
    dtt = {}
    for k in range(0, len(mids), 2000):
        for l in run(exe, ["--dump-positions", ",".join(mids[k:k + 2000]), "--dump-only", "Earth"]).splitlines():
            f = l.split()
            if f[0] == "POS":
                dtt[f[1]] = float(f[2]) - 2451545.0 - float(f[1])
    # 窓ごとに 80 点で、前後 dt 秒の 3 点の位置の 2 階差分から加速度を求める。重力は中心の天体と、ほかの天体（太陽、地球の
    # そばは月、月のそばは地球）の潮汐の分（make_probe_assets.py と同じく、中心の天体から見た加速度）
    third = {"Sun": 1.32712440018e11, "Earth": 398600.435, "Moon": 4902.800}
    plan = {}
    for b, m in zip(blends, mids):
        h = b["dt"] / 86400.0
        off = dtt[m]
        skip = (0, 0)
        if "burn" in b:   # 実際の噴射と重なる継ぎ目: 噴射は点の間に広がるので、噴射を挟む点の間は除く（元の確かめも噴射の後から）
            ks = knots[b["probe"]]
            j = max(0, min(len(ks) - 2, sum(1 for x in ks if x <= b["burn"]) - 1))
            skip = (ks[j], ks[j + 1])
        for n in range(80):
            c = b["t0"] + h + (b["t1"] - b["t0"] - 2 * h) * (n + 0.5) / 80
            if c + h > skip[0] and c - h < skip[1]:
                continue
            c -= off
            plan.setdefault((b["probe"], b["center"]), []).append((b, ["%.9f" % (c - h), "%.9f" % c, "%.9f" % (c + h)]))
    worst, bad = (0.0, None), []
    for (probe, center), items in plan.items():
        ts = sorted({t for _, tt in items for t in tt})
        pos = {}
        for k in range(0, len(ts), 6000):
            others = [n for n in third if n != center and (n == "Sun" or center in ("Earth", "Moon"))]
            out = run(exe, ["--dump-positions", ",".join(ts[k:k + 6000]), "--dump-only", ",".join([probe, center] + others)], timeout=600)
            for l in out.splitlines():
                f = l.split(" ", 7)
                if f[0] == "POS":
                    pos.setdefault(f[1], {})[f[7]] = (f[3] == "1", [float(x) for x in f[4:7]])
        for b, tt in items:
            try:
                P = [pos[t][probe] for t in tt]
                C = [pos[t][center] for t in tt]
            except KeyError:
                bad.append("%s/%s: no position" % (probe, center))
                break
            if not all(p[0] for p in P):
                bad.append("%s %s: inactive" % (probe, tt[1]))
                continue
            r = [[p[1][i] - c[1][i] for i in range(3)] for p, c in zip(P, C)]
            s = [float(t) * 86400.0 for t in tt]
            hm, hp = s[1] - s[0], s[2] - s[1]
            acc = [2 * ((r[2][i] - r[1][i]) / hp - (r[1][i] - r[0][i]) / hm) / (hm + hp) for i in range(3)]
            n = math.hypot(*r[1])
            g = [-b["mu"] * x / n ** 3 for x in r[1]]
            for o, mu in third.items():
                if o == center or (o != "Sun" and center not in ("Earth", "Moon")):
                    continue
                q = pos[tt[1]][o][1]
                dp = [P[1][1][i] - q[i] for i in range(3)]
                dc = [C[1][1][i] - q[i] for i in range(3)]
                ep, ec = math.hypot(*dp) ** 3, math.hypot(*dc) ** 3
                g = [g[i] - mu * (dp[i] / ep - dc[i] / ec) for i in range(3)]
            ratio = math.dist(acc, g) / max(math.hypot(*g), 6 * b["offset"] / b["window"] ** 2)
            if ratio > worst[0]:
                worst = (ratio, "%s near %s %.2f" % (probe, center, b["t0"] / 365.25 + 2000))
            if ratio >= side["accel_max"]:
                bad.append("%s near %s at %s: %.0f" % (probe, center, tt[1], ratio))
    return not bad, ("; ".join(bad[:5]) + (" (+%d)" % (len(bad) - 5) if len(bad) > 5 else "")) if bad else \
        "%d blends, worst ratio %.2f (%s)" % (len(blends), worst[0], worst[1])


def check_dated(exe):
    import datetime
    today = datetime.date.today()
    src = open(os.path.join(HERE, "..", "src", "solar_data.h"), encoding="utf-8").read()
    body = open(os.path.join(HERE, "..", "src", "app", "bodies.h"), encoding="utf-8").read()
    info, bad = [], []
    for name in ("ISS", "Hubble", "Tiangong"):
        m = re.search(r'"%s", \d+, [-\d.]+,[^\n]*\n\s*([-\d.]+),' % re.escape(name), src)
        ep = datetime.date(2000, 1, 1) + datetime.timedelta(days=float(m.group(1)) + 0.5)
        age = (today - ep).days
        info.append("%s TLE %s (%d days)" % (name, ep, age))
        if age > 45:
            bad.append(name)
    last = datetime.date.fromisoformat(re.search(r'DELTA_T_LAST = "([0-9-]+)"', body).group(1))
    info.append("ΔT observed to %s" % last)
    if (today - last).days > 366:
        bad.append("ΔT")
    msg = ", ".join(info)
    return (False, msg + "; run tools/update_time_data.py") if bad else (True, msg)


def check_eclipses(exe):
    bad, notes = [], []
    for start, date, hm, lat, lon in ECLIPSES:
        out = run(exe, ["--list-events", "--hours", "%.3f" % hours_until(start)])
        line = next((l for l in out.splitlines() if l.startswith(date) and "solar eclipse " in l.lower() and "ground" not in l), None)
        if not line:
            bad.append("%s: not found" % date)
            continue
        t = line.split()[1]
        dt = (int(t[:2]) * 60 + int(t[3:5])) - (int(hm[:2]) * 60 + int(hm[3:5]))
        m = re.search(r"(\d+)°([NS]) (\d+)°([EW])", line)
        la = int(m.group(1)) * (1 if m.group(2) == "N" else -1)
        lo = int(m.group(3)) * (1 if m.group(4) == "E" else -1)
        dlon = (lo - lon + 180) % 360 - 180
        notes.append("%s %+d min, %+d°/%+d°" % (date, dt, la - lat, dlon))
        if abs(dt) > 3 or abs(la - lat) > 2 or abs(dlon) > 2:
            bad.append(notes[-1])
    return not bad, "; ".join(bad) if bad else "all within 3 min / 2° (" + ", ".join(notes) + ")"


def check_history(exe):
    out = run(exe, ["--list-events", "--events-page", "3"])
    n = len([l for l in out.splitlines() if re.match(r"^-?\d{4}-\d\d-\d\d ", l)])
    return n == HISTORY_COUNT, "%d events" % n


# 最初の場面が「Departing Earth」でない旅（ベネラ 9 号は金星に着く 2 日前から、フィラエはロゼッタから離れる所から、スプートニク 1 号は
# 専用の見出し「On the launch pad」から。src/app/voyage.h の VoyageGoal の startTitleJp）
MIDWAY_VOYAGES = {"Hayabusa", "Venera 9", "Philae", "Sputnik 1", "Lunokhod 1"}


def check_voyages(exe):
    # 探査機の旅の行程: 全機体で、時刻の順に並び、最初が出発で終わりが到達になっていること
    out = run(exe, ["--list-voyages"])
    voyages, bad = {}, []
    name = None
    for line in out.splitlines():
        m = re.match(r"VOYAGE (.+) steps (\d+) ", line)
        if m:
            name = m.group(1)
            voyages[name] = []
        elif name and line.startswith("  "):
            voyages[name].append(line.strip())
    for n, st in voyages.items():
        times = [s[:16] for s in st]
        # 最初の旅は地球の出発から（延長ミッション " leg2" は地球スイングバイから。はやぶさとベネラ 9 号は軌跡が途中から）
        if len(st) < 2 or times != sorted(times) or (" leg" not in n and n not in MIDWAY_VOYAGES and "Earth" not in st[0]):
            bad.append(n)
    if len(voyages) < 21:
        bad.append("only %d voyages" % len(voyages))
    bepi = voyages.get("BepiColombo", [""])[-1]
    if not bepi.startswith("2026-11-21") or "Arrived at Mercury" not in bepi:
        bad.append("BepiColombo arrival: " + bepi[:40])
    return not bad, "; ".join(bad) if bad else "%d voyages" % len(voyages)


def check_voyage_link(exe):
    # URL で旅の到着の場面から始まり、場面の移動・リンク・終了ができること
    with tempfile.TemporaryDirectory() as tmp:
        out = run(exe, ["--share", "?voyage=BepiColombo&scene=arrive", "--voyage-test",
                        "--shot", os.path.join(tmp, "v.png"), "--frames", "60"])
    lines = [l for l in out.splitlines() if l.startswith("VOYTEST")]
    ok = (len(lines) == 7 and "2026-11-2" in lines[0] and "voyage=BepiColombo" in lines[0]
          and "speed slow=" in lines[4] and "scene2 t=2018-10-2" in lines[5]
          and "on=0" in lines[6] and "cockpit=0" in lines[6])
    return ok, " / ".join(l.split(" ", 2)[1] for l in lines) if ok else "; ".join(lines) or "no output"


def font_chars(path):
    """TrueType フォントの cmap（形式 4 と 12）にある文字の集合（外部ライブラリなしで読む）"""
    data = open(path, "rb").read()
    n = struct.unpack(">H", data[4:6])[0]
    cmap = next(struct.unpack(">I", data[12 + 16 * i + 8:12 + 16 * i + 12])[0]
                for i in range(n) if data[12 + 16 * i:12 + 16 * i + 4] == b"cmap")
    out = set()
    for i in range(struct.unpack(">H", data[cmap + 2:cmap + 4])[0]):
        off = cmap + struct.unpack(">I", data[cmap + 4 + 8 * i + 4:cmap + 4 + 8 * i + 8])[0]
        fmt = struct.unpack(">H", data[off:off + 2])[0]
        if fmt == 4:
            seg = struct.unpack(">H", data[off + 6:off + 8])[0] // 2
            ends = struct.unpack(">%dH" % seg, data[off + 14:off + 14 + 2 * seg])
            starts = struct.unpack(">%dH" % seg, data[off + 16 + 2 * seg:off + 16 + 4 * seg])
            for s, e in zip(starts, ends):
                out.update(range(s, e + 1))   # グリフ 0 への割り当ては無いものとして扱う（部分集合のフォントには無い）
        elif fmt == 12:
            for g in range(struct.unpack(">I", data[off + 12:off + 16])[0]):
                s, e, _ = struct.unpack(">III", data[off + 16 + 12 * g:off + 28 + 12 * g])
                out.update(range(s, e + 1))
    return out


def shown_chars():
    """画面に出る文字（src の文字列リテラルの中身と assets/sky.txt・assets/place_names.txt。コメントは除く）"""
    chars = set(open("assets/sky.txt", encoding="utf-8").read()) | set(open("assets/place_names.txt", encoding="utf-8").read())
    files = [os.path.join(d, f) for d, _, fs in os.walk("src") for f in fs if f.endswith((".h", ".cpp"))]
    for path in files:
        for s in re.findall(r'"((?:[^"\\\n]|\\.)*)"|//[^\n]*|/\*.*?\*/|\'(?:[^\'\\\n]|\\.)*\'',
                            open(path, encoding="utf-8").read(), re.S):
            chars |= set(s)
    return {c for c in chars if ord(c) > 127 and c.isprintable()}


def check_webfont(exe):
    # ブラウザ版の日本語フォント（tools/make_web_font.py で作る部分集合）に、画面に出る文字がすべて入っているか
    miss = sorted(shown_chars() - {chr(c) for c in font_chars("web/NotoSansJP-subset.ttf")})
    return not miss, ("missing %d: %s (run tools/make_web_font.py)" % (len(miss), "".join(miss[:40]))) if miss \
        else "%d characters" % len(shown_chars())


def check_shader(exe):
    # 頂点シェーダ（src/shaders.h の PLANET_VS。コメントは除く）で bumpAt を呼ぶ所の数（定義は数えない）
    src = open("src/shaders.h", encoding="utf-8").read()
    vs = re.sub(r"//[^\n]*", "", src[src.index('PLANET_VS = R"('):src.index('PLANET_FS = R"(')])
    n = len(re.findall(r"\bbumpAt\s*\(", vs)) - len(re.findall(r"\bfloat\s+bumpAt\s*\(", vs))
    return n == 1, "bumpAt called from %d place(s) in PLANET_VS%s" % (n, "" if n == 1 else " (must be 1)")


def check_models(exe):
    # 探査機・宇宙船の形（src/ship_model.h の ProbeModel）のどれも、GenProbeMesh に作る case があるか。無い番号は
    # default のボイジャーの形になってしまう
    src = re.sub(r"//[^\n]*", "", open("src/ship_model.h", encoding="utf-8").read())
    names = [x.split("=")[0].strip() for x in re.search(r"enum ProbeModel \{(.*?)\n\};", src, re.S).group(1).split(",")]
    cases = set(re.findall(r"case (PM_\w+)\b", src[src.index("inline Mesh GenProbeMesh"):]))
    lack = [n for n in names if n and n not in cases and n not in ("PM_VOYAGER", "PM_MOON_SUIT_LAST", "PM_COUNT")]
    return not lack, "%d models%s" % (len(names), ", no shape for " + ", ".join(lack) if lack else "")


def body_count(exe):
    out = run(exe, ["--check-assets"])
    m = re.search(r"bodies (\d+)", out)
    return int(m.group(1)) if m else 0


def warp_one(exe, t, tmp):
    out = run(exe, ["--shot", os.path.join(tmp, "w%d.png" % t), "--frames", "400", "--target", str(t),
                    "--warp-anim", "0.5", "--trace"], timeout=240)
    line = next((l for l in out.splitlines() if l.startswith("CHECK ")), None)
    if not line:
        return t, False, "no CHECK line"
    f = dict(kv.split("=", 1) for kv in line[6:].split("|")[2:] if "=" in kv)
    ok = f.get("warp") == "-1.00" and f.get("finite") == "1" and float(f.get("ang", 99)) <= 2.5 \
        and float(f.get("drift", 99)) <= 0.05
    return t, ok, line[6:]


def check_warps(exe, jobs):
    # 並べて動かすと、まれに 1 つが時間切れになる（同じ天体を 1 つだけ動かすと 10 秒ほどで通る）。時間切れの天体は、
    # 全部が終わった後に 1 つずつやり直す（2 回目も時間切れなら失敗）
    def one(t, tmp):
        try:
            return warp_one(exe, t, tmp)
        except subprocess.TimeoutExpired:
            return t, None, "body %d: timeout" % t
    n = body_count(exe)
    bad, retry = [], []
    with tempfile.TemporaryDirectory() as tmp:
        with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
            for t, ok, info in ex.map(lambda t: one(t, tmp), range(n)):
                if ok is None:
                    retry.append(t)
                elif not ok:
                    bad.append(info)
        for t in retry:
            t, ok, info = one(t, tmp)
            if not ok:
                bad.append(info)
    note = " (retried after timeout: %s)" % ", ".join(map(str, retry)) if retry else ""
    return not bad, ("%d bodies OK" % n if not bad else "; ".join(bad[:5])) + note


def png_rows(path):
    """PNG（8 ビット RGB/RGBA）の画素の行（外部ライブラリなしで読む）と幅・高さ・1 画素のバイト数"""
    data = open(path, "rb").read()
    pos, w, h, ctype, idat = 8, 0, 0, 0, b""
    while pos < len(data):
        ln = struct.unpack(">I", data[pos:pos + 4])[0]
        typ, body = data[pos + 4:pos + 8], data[pos + 8:pos + 8 + ln]
        if typ == b"IHDR":
            w, h, _, ctype = struct.unpack(">IIBB", body[:10])
        elif typ == b"IDAT":
            idat += body
        pos += 12 + ln
    bpp = 4 if ctype == 6 else 3
    raw, stride = zlib.decompress(idat), w * bpp
    prev, rows, i = bytearray(stride), [], 0
    for y in range(h):
        ft, line = raw[i], bytearray(raw[i + 1:i + 1 + stride])
        i += 1 + stride
        for x in range(stride):
            a = line[x - bpp] if x >= bpp else 0
            b, c = prev[x], prev[x - bpp] if x >= bpp else 0
            if ft == 1: line[x] = (line[x] + a) & 255
            elif ft == 2: line[x] = (line[x] + b) & 255
            elif ft == 3: line[x] = (line[x] + (a + b) // 2) & 255
            elif ft == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append(line)
        prev = line
    return rows, w, h, bpp


def png_lower_mean(path):
    """PNG の下側（高さ 62〜89%）の明るさの平均"""
    rows, w, h, bpp = png_rows(path)
    stride = w * bpp
    sel = rows[int(h * 0.62):int(h * 0.89)]
    tot = sum(sum(r[x] + r[x + 1] + r[x + 2] for x in range(0, stride, bpp * 8)) for r in sel)
    return tot / (3 * len(sel) * (stride // (bpp * 8)))


def png_lower_dark(path):
    """PNG の下側（高さ 75〜97%）の、暗い（明るさ 12 未満の）画素の割合"""
    rows, w, h, bpp = png_rows(path)
    sel = rows[int(h * 0.75):int(h * 0.97)]
    xs = range(0, w * bpp, bpp * 8)
    return sum(r[x] + r[x + 1] + r[x + 2] < 36 for r in sel for x in xs) / (len(sel) * len(xs))


def skim_one(exe, t, tmp):
    base = os.path.join(tmp, "s%d.png" % t)
    out = run(exe, ["--shot", base, "--shot-every", "6", "--frames", "120", "--target", str(t), "--at", "45", "0", "20",
                    "--engine", "6", "--throttle", "0.15", "--trace"], timeout=240)
    alt = {int(m.group(1)): float(m.group(2)) for m in re.finditer(r"FRAME (\d+) alt ([-\d.]+)", out)}
    files = sorted(f for f in os.listdir(tmp) if f.startswith("s%d_" % t))
    frames = [int(re.search(r"_(\d+)\.png$", f).group(1)) for f in files]
    v = [png_lower_mean(os.path.join(tmp, f)) for f in files]
    low = lambda i: alt.get(frames[i], 1e9) <= 30
    drops = [frames[i] for i in range(1, len(v)) if v[i] < v[i - 1] * 0.6 and v[i - 1] > 25 and low(i) and low(i - 1)]
    return t, not drops and len(v) > 5, "body %d: %d frames, drops at %s" % (t, len(v), drops)


def check_skim(exe, jobs):
    with tempfile.TemporaryDirectory() as tmp, concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        res = list(ex.map(lambda t: skim_one(exe, t, tmp), OBLATE))
    bad = [r[2] for r in res if not r[1]]
    return not bad, "; ".join(bad) if bad else "no surface loss on %d oblate planets" % len(res)


def check_lowfly(exe):
    with tempfile.TemporaryDirectory() as tmp:
        base = os.path.join(tmp, "f.png")
        hours = (9827.0 - (time.time() - 946728000) / 86400) * 24   # 2026-11-27 12:00 UTC（J2000 からの日数）
        run(exe, ["--shot", base, "--shot-every", "60", "--frames", "720", "--hours", "%.6f" % hours, "--target", "10",
                  "--at", "-70", "0", "0.01", "--cockpit", "--photo", "1", "--engine", "4", "--throttle", "30"], timeout=600)
        files = sorted(f for f in os.listdir(tmp) if f.startswith("f_"))
        dark = [png_lower_dark(os.path.join(tmp, f)) for f in files]
    bad = [re.search(r"_(\d+)\.png$", f).group(1) for f, d in zip(files, dark) if d > 0.3]
    info = "%d frames, darkest %.2f" % (len(dark), max(dark, default=0))
    return len(dark) > 5 and not bad, info + (", ground lost at frames %s" % bad if bad else "")


def newest_mtime(*dirs):
    return max(os.path.getmtime(os.path.join(r, f)) for d in dirs for r, _, fs in os.walk(d) for f in fs)


def check_webpos(exe, web):
    # 手元でビルドしたブラウザ版（web）を開き、40 の時刻の全天体の位置がデスクトップ版と同じか（tools/web_positions.py）
    need = [os.path.join(web, f) for f in ("index.html", "index.js", "index.wasm", "index.data")]
    if not all(os.path.exists(f) for f in need):
        return False, "%s has no browser build (see README, or pass --no-web)" % web
    # プログラムは src・web より、起動時に読むデータ（index.data）は assets より新しいこと
    if min(os.path.getmtime(f) for f in need[:3]) < newest_mtime("src", "web") or os.path.getmtime(need[3]) < newest_mtime("assets"):
        return False, "%s is older than src / assets / web; rebuild it (cmake --build %s)" % (web, web)
    for f in os.listdir(os.path.join(web, "assets")):   # 後から読むデータ（ビルドの時に写したもの）
        a, b = os.path.join(web, "assets", f), os.path.join("assets", f)
        if os.path.isfile(a) and (not os.path.exists(b) or open(a, "rb").read() != open(b, "rb").read()):
            return False, "%s differs from assets/%s; rebuild %s" % (a, f, web)
    sys.path.insert(0, HERE)
    import web_positions
    with socket.socket() as so:
        so.bind(("127.0.0.1", 0))
        port = so.getsockname()[1]
    srv = subprocess.Popen([sys.executable, "-m", "http.server", "--bind", "127.0.0.1", "-d", web, str(port)],
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        for _ in range(100):
            try:
                socket.create_connection(("127.0.0.1", port), timeout=1).close()
                break
            except OSError:
                time.sleep(0.1)
        with tempfile.TemporaryDirectory() as out:
            ok, msg, _ = web_positions.compare(exe, "http://127.0.0.1:%d/" % port, out)
    finally:
        srv.terminate()
        srv.wait(timeout=30)
    return ok, msg


def web_preload(read, cmake):
    """ブラウザ版の起動時のデータ（index.data）に入るファイルの中身を、その順に（CMakeLists.txt の WEB_PRELOAD とフォント）"""
    names = re.search(r"set\(WEB_PRELOAD ([^)]*)\)", cmake).group(1).split()
    return [read("web/NotoSansJP-subset.ttf")] + [read("assets/" + n) for n in names]


def check_websize(web):
    # ブラウザ版の起動時のデータの大きさを、前の版（最新のタグ）と比べて出すだけ（合否は付けない）。index.data はファイルを
    # つないだだけのもの。GitHub Pages は gzip で送るので、その大きさ（zlib の既定の強さで縮めた値。実際の送る量とは少し違う）も
    path = os.path.join(web, "index.data")
    if not os.path.exists(path):
        return True, "%s has no browser build" % web
    data = open(path, "rb").read()
    now = "index.data %.1f MB (gzip %.1f MB)" % (len(data) / 1e6, len(zlib.compress(data, 6)) / 1e6)
    git = lambda *a: subprocess.run(["git"] + list(a), capture_output=True, cwd=os.path.join(HERE, ".."))
    tag = git("describe", "--tags", "--abbrev=0").stdout.decode().strip()
    if not tag:
        return True, now + "; no earlier release tag"
    try:
        files = web_preload(lambda f: git("show", "%s:%s" % (tag, f)).stdout, git("show", tag + ":CMakeLists.txt").stdout.decode())
    except AttributeError:
        return True, now + "; %s has no WEB_PRELOAD" % tag
    old = b"".join(files)
    return True, now + ", %s %.1f MB (gzip %.1f MB)" % (tag, len(old) / 1e6, len(zlib.compress(old, 6)) / 1e6)


def main():
    args = sys.argv[1:]
    web = args[args.index("--web") + 1] if "--web" in args else "build-web"
    exe = next((a for k, a in enumerate(args) if not a.startswith("--") and not a.isdigit() and (k == 0 or args[k - 1] != "--web")),
               "build/solar_voyager")
    display = "--no-display" not in args
    jobs = int(args[args.index("--jobs") + 1]) if "--jobs" in args else 3
    checks = [("assets", check_assets), ("motion", check_motion), ("ephem", check_ephem), ("blends", check_blends), ("dated", check_dated), ("eclipses", check_eclipses), ("history", check_history), ("voyages", check_voyages),
              ("webfont", check_webfont), ("shader", check_shader), ("models", check_models)]
    if "--no-web" not in args:
        checks += [("webpos", lambda e: check_webpos(e, web)), ("websize", lambda e: check_websize(web))]
    if display:
        checks += [("voyagelink", check_voyage_link), ("warps", lambda e: check_warps(e, jobs)), ("skim", lambda e: check_skim(e, jobs)), ("lowfly", check_lowfly)]
    failed = 0
    for name, fn in checks:
        t0 = time.time()
        try:
            ok, info = fn(exe)
        except Exception as ex:   # 実行ファイルが落ちた・時間切れなど
            ok, info = False, repr(ex)
        failed += not ok
        print("%-9s %s  (%.0f s)  %s" % (name, "PASS" if ok else "FAIL", time.time() - t0, info), flush=True)
    if not display:
        print("warps / skim / lowfly skipped (--no-display)")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
