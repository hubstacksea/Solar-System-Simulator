#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""README の画像のうち、地表の見え方（光り方・地図の色・露出）や自機の形が変わると撮り直すものを、毎回同じ場面で撮る。

日時はすべて固定（PC の時刻によらない）。場所と向きは天体に固定した座標の共有リンク（at=）で指定する。

使い方: python3 tools/retake_gallery.py <実行ファイル> <出力先フォルダ> [名前 ...] [--apply]
  名前を省くとすべて撮る。--apply を付けると docs/screenshots/<名前>.jpg に書き出す（1280x720、JPEG 品質 88）
必要なもの: Pillow（--apply の時だけ）
"""
import datetime
import math
import os
import shutil
import subprocess
import sys


def at(body, r_km, lat, lon, alt_km, az, pitch, t):
    """天体の緯度・経度（度、球として）・高度に置き、方位 az・俯角 pitch（度）を向く共有リンク（t は J2000 からの日数）"""
    la, lo = math.radians(lat), math.radians(lon)
    up = (math.cos(la) * math.cos(lo), math.sin(la), -math.cos(la) * math.sin(lo))
    north = (-math.sin(la) * math.cos(lo), math.cos(la), math.sin(la) * math.sin(lo))
    east = (-math.sin(lo), 0.0, -math.cos(lo))
    a, p = math.radians(az), math.radians(pitch)
    h = [north[i] * math.cos(a) + east[i] * math.sin(a) for i in range(3)]
    fwd = [h[i] * math.cos(p) + up[i] * math.sin(p) for i in range(3)]
    u2 = [up[i] * math.cos(p) - h[i] * math.sin(p) for i in range(3)]
    pos = [up[i] * (r_km + alt_km) for i in range(3)]
    return "?t=%s&at=%s,%s&p=1" % (t, body, ",".join("%.6f" % x for x in pos + fwd + u2))


def hours(iso):
    """--hours に渡す、今から iso（UTC）までの時間"""
    now = datetime.datetime.now(datetime.timezone.utc)
    return "%.6f" % ((datetime.datetime.fromisoformat(iso).replace(tzinfo=datetime.timezone.utc) - now).total_seconds() / 3600)


def j2000(iso):
    """旅のリンクの t= に渡す、2000 年 1 月 1 日 12 時（UTC）からの日数"""
    return (datetime.datetime.fromisoformat(iso) - datetime.datetime(2000, 1, 1, 12)).total_seconds() / 86400


def event(day):
    """--goto-event に渡す、天文イベントの番号（一覧は今日から始まるので、日付から引く）"""
    r = subprocess.run([os.path.abspath(sys.argv[1]), "--list-events"], capture_output=True, text=True, timeout=120)
    return str(next(i for i, ln in enumerate((ln for ln in r.stdout.splitlines() if "UTC" in ln), 1) if ln.startswith(day)))


def city(en):
    """--city に渡す、地上の場所の番号（場所を足すとずれるので、英語名の始まりから引く）"""
    src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src", "app", "places.h"), encoding="utf-8").read()
    table = src[src.index("static const City CITIES[] = {"):]
    return str(table[:table.index('", "' + en)].count('{"') - 1)


def earth_alt(lat, alt_km):
    """地球の楕円体の上 alt_km の点の、半径 6378.137 km の球としての高度"""
    a, b, l = 6378.137, 6356.752, math.radians(lat)
    r = math.sqrt(((a * a * math.cos(l)) ** 2 + (b * b * math.sin(l)) ** 2) / ((a * math.cos(l)) ** 2 + (b * math.sin(l)) ** 2))
    return r + alt_km - a


BODIES = {}


def body(en):
    """--target に渡す天体の番号（天体を足すとずれるので、英語名から引く）"""
    if not BODIES:
        r = subprocess.run([os.path.abspath(sys.argv[1]), "--dump-positions", "9800"], capture_output=True, text=True, timeout=120)
        names = [ln.split(None, 7)[7].strip() for ln in r.stdout.splitlines() if ln.startswith("POS ")]
        BODIES.update({n: str(i) for i, n in enumerate(names)})
    return BODIES[en]


COCKPIT = ["--cockpit", "--photo", "2"]
# 名前: (起動オプション, 仕上げ（None: そのまま / "half": 2 倍の画素で撮って縮める / "crop": 2 倍の画素で撮って中央を切り出す）)
SHOTS = {
    "sunset": (lambda: ["--frames", "30", "--hours", hours("2026-10-29 02:09"), "--target", "3", "--at", "35", "-134", "0.1",
                        "--face-sun", "3"], None),
    # 海の夕日（太陽高度 約 2°）
    "sunset_sea": (lambda: ["--frames", "30", "--hours", hours("2026-10-29 03:42"), "--target", "3", "--at", "30", "-160", "3",
                            "--face-sun", "2", "--photo", "2"], None),
    "earth_day": (lambda: ["--frames", "150", "--hours", hours("2026-11-17 03:00"), "--target", "3", "--at", "36", "138", "3000"],
                  None),
    "earth_alps": (lambda: ["--frames", "240", *COCKPIT, "--share", at("Earth", 6378.137, 43, 9, 300, 0, -40, 9816.95)], None),
    "haze": (lambda: ["--frames", "30", "--hours", hours("2026-10-29 02:39"), "--target", "3", "--at", "35", "139", "10",
                      "--photo", "1"], None),   # 日本の上空 10 km
    "mars_sky": (lambda: ["--frames", "30", "--hours", hours("2026-10-29 08:09"), "--target", "4", "--at", "0", "0", "0.1",
                          "--face-sun", "20"], None),   # 太陽高度 約 20°
    "mars_map": (lambda: ["--frames", "220", "--photo", "2", "--hours", hours("2026-10-29 15:43"), "--target", "4", "--warp"],
                 None),   # マリネリス峡谷が正面
    "moon": (lambda: ["--frames", "150", "--hours", hours("2026-11-24 12:00"), "--target", "10", "--at", "0", "0", "4500", "--face"],
             None),   # 月の表側（満月の前日）
    "moon_terrain": (lambda: ["--frames", "300", *COCKPIT, "--share", at("Moon", 1737.4, 25.9, 3.3, 0.5, 50, -3, 9819.0)], None),
    "mars_terrain": (lambda: ["--frames", "300", *COCKPIT, "--share", at("Mars", 3395.4, -12.5, -66, 3, 100, -8, 9816.9)], None),
    # エベレストの南 32 km の上空から、エベレスト・ローツェの山塊を見る（地形を見せるため、立体の雲は切る）
    "earth_mountains": (lambda: ["--frames", "240", "--clouds", "0", *COCKPIT, "--share",
                                 at("Earth", 6378.137, 27.70, 86.90, earth_alt(27.70, 7.0), 5, 1, 9816.58)], None),
    # エウロパの二重の尾根（太陽高度が低く、尾根の陰影が出る時刻）と、冥王星のスプートニク平原の多角形
    "europa_ridges": (lambda: ["--frames", "300", *COCKPIT, "--share", at("Europa", 1560.8, 10, -90, 15, 0, -15, 9830.55)], None),
    "pluto_sputnik": (lambda: ["--frames", "300", *COCKPIT, "--share", at("Pluto", 1188.3, 15, 178, 12, 270, -12, 9831.35)], None),
    # トリトンのカンタロープ地形（太陽高度が低く、窪みの陰影が出る時刻）
    "triton_cantaloupe": (lambda: ["--frames", "300", *COCKPIT, "--share", at("Triton", 1353.4, 22, -15, 150, 270, -45, 9832.9)], None),
    "lunar_eclipse": (lambda: ["--frames", "200", "--hours", hours("2028-12-31 16:52"), "--target", "10", "--warp", "--face",
                                   "--photo", "1"], None),   # 2028 年 12 月 31 日の皆既月食の最大（天体の名前が月に重なるので表示を隠す）
    # プロキシマ・ケンタウリのフレア（明るさが最大の 13:50:12 に撮る）と、プロキシマ・ケンタウリ b の地上（都市 39）
    "red_dwarf_flare": (lambda: ["--frames", "200", "--photo", "2", "--hours", hours("2026-10-31 19:47:50"), "--target", body("Proxima Centauri"),
                               "--warp"], None),   # フレアが手前の面で光っている時
    "voyager2_neptune": (lambda: ["--frames", "260", "--photo", "2", "--share", "?voyage=Voyager%202&t=-3781.345"], None),   # 最接近の直前
    "uranus_rings": (lambda: ["--frames", "200", "--photo", "2", "--hours", hours("2026-12-20 00:00"), "--target", body("Uranus"), "--warp"], None),
    # 速い自転でつぶれたアルタイル。光は楕円の縁から広がる
    "altair": (lambda: ["--frames", "200", "--hours", hours("2026-11-28 20:40"), "--target", body("Altair"), "--warp"], None),
    "proxima_b_ground":(lambda: ["--frames", "200", "--hours", hours("2026-11-05 22:23:09"), "--city", city("Proxima Centauri b")], None),
    # 歴史上の天文現象（イベント一覧の 4 ページ目。並びは固定）: 1054 年の超新星（明け方）と、ガリレオの見た木星（夕方）
    "supernova_1054": (lambda: ["--frames", "400", "--events-page", "3", "--goto-event", "5"], None),
    "galileo_1610": (lambda: ["--frames", "400", "--events-page", "3", "--goto-event", "12"], None),
    # 自機と計器の写る場面
    "earth_night": (lambda: ["--frames", "150", "--hours", hours("2026-11-16 22:00"), "--target", "3", "--at", "48", "10", "1500"], None),
    "solar_eclipse": (lambda: ["--frames", "400", "--hours", hours("2026-11-28 00:00"), "--goto-event", "18"], None),   # 2027 年 8 月 2 日
    "eclipse_ground": (lambda: ["--frames", "400", "--hours", hours("2026-11-28 00:00"), "--goto-event", "17", "--photo", "2"], None),   # 地上から
    "historic_eclipse": (lambda: ["--frames", "400", "--events-page", "3", "--goto-event", "16"], None),   # 1919 年（エディントン）
    "shoemaker_levy9": (lambda: ["--frames", "400", "--events-page", "3", "--goto-event", "17"], None),
    "saturn": (lambda: ["--frames", "200", "--hours", hours("2026-11-16 03:49:30"), "--target", "6", "--warp"], None),
    "halley": (lambda: ["--frames", "400", "--events-page", "1", "--goto-event", "8"], None),
    "hyakutake": (lambda: ["--frames", "400", "--events-page", "1", "--goto-event", "22"], None),
    "constellations": (lambda: ["--frames", "150", "--hours", hours("2026-11-16 03:49:26"), "--sky", "2"], None),
    "sirius": (lambda: ["--frames", "200", "--hours", hours("2026-10-31 06:03:12"), "--target", body("Sirius A"), "--warp", "--info"], None),
    "sirius_b": (lambda: ["--frames", "400", "--hours", hours("2026-11-01 00:00"), "--tour", "20"], None),
    "brown_dwarf": (lambda: ["--frames", "200", "--hours", hours("2026-10-31 13:20:09"), "--target", body("Luhman 16 B"), "--warp"], None),
    "exoplanet": (lambda: ["--frames", "200", "--hours", hours("2026-10-31 06:37:57"), "--target", body("Epsilon Eridani b"), "--warp",
                           "--info"], None),
    "hyperdrive": (lambda: ["--frames", "150", "--hours", hours("2026-10-31 13:58:17"), "--target", body("Alpha Centauri A"), "--face",
                            "--engine", "7", "--throttle", "10"], None),
    "relativistic": (lambda: ["--frames", "592", "--hours", hours("2026-10-31 23:36:32"), "--target", body("Alpha Centauri A"), "--face",
                              "--engine", "6", "--throttle", "9.9"], None),
    "frame_lock": (lambda: ["--frames", "60", "--hours", hours("2026-10-30 09:40"), "--target", "3", "--at", "0", "120", "8000", "--look", "147", "-8",
                            "--frame-lock", "--timescale", "600"], None),
    "body_info": (lambda: ["--frames", "200", "--hours", hours("2026-11-16 01:37:30"), "--target", "5", "--warp", "--info"], None),
    # 火星の上空の共有リンク（写真モードではないので p=1 を外す）
    "share_link": (lambda: ["--frames", "120", "--share", at("Mars", 3389.5, 15.3, 0, 2306, 180, -89.5, 9800.2535).replace("&p=1", "")], None),
    "first_run": (lambda: ["--frames", "120", "--hours", hours("2026-10-29 07:33:58"), "--intro"], None),
    "settings_large": (lambda: ["--frames", "120", "--hours", hours("2026-10-30 07:00"), "--settings"], None),   # 文字の大きさは「特大」
    "apollo15_undock": (lambda: ["--frames", "400", "--photo", "2", "--share", "?apollo=15&scene=10"], None),
    "apollo15_landing": (lambda: ["--frames", "600", "--photo", "2", "--share", "?apollo=15&scene=12"], None),
    # 深宇宙での船外活動（飛行士が科学機器室に立っているところ。打ち上げから 242:11:30）
    "apollo15_eva": (lambda: ["--frames", "30", "--photo", "2", "--share", "?apollo=15&t=-10375.84340278"], None),
    # アルテミス計画: アルテミス II の固体ロケットの切り離しの直前、手動操縦の試験で上段に近づいたところ（離れて 40 分後）、
    # 離昇の 4 秒後（ケネディ宇宙センター 39A）
    "apollo11_launch": (lambda: ["--frames", "40", "--photo", "2", "--share", "?apollo=11&t=-11125.93606481&p=1"], None),
    # 月の裏を回るところ（地球から最も遠い時）、アルテミス I の月の裏側の上空（最接近）
    # ボストーク 1 号: 離昇の 2.9 秒後と、大気圏突入（06:07:00 UTC から 5605 秒後）
    "vostok1_launch": (lambda: ["--frames", "60", "--photo", "2", "--share", "?voyage=Vostok%201&t=-14143.245105324&p=1"], None),
    "vostok1_entry": (lambda: ["--frames", "60", "--photo", "2", "--share", "?voyage=Vostok%201&t=-14143.180266204&p=1"], None),
    # スペースシャトルの初飛行: 離昇の 2.4 秒後と、着陸して止まる直前（12:00:04 UTC から 195700 秒後）
    "sts1_launch": (lambda: ["--frames", "60", "--photo", "2", "--share", "?voyage=Columbia%20STS-1&t=-6837.999925926&p=1"], None),
    "sts1_landing": (lambda: ["--frames", "60", "--photo", "2", "--share", "?voyage=Columbia%20STS-1&t=-6835.734907407&p=1"], None),
    # インジェニュイティの初飛行: 離昇の 1.6 秒後と、空中で静止しているところ（20 秒後）
    "ingenuity_liftoff": (lambda: ["--frames", "60", "--photo", "2", "--share", "?voyage=Ingenuity&t=7778.815411517&p=1"], None),
    "ingenuity_hover": (lambda: ["--frames", "60", "--photo", "2", "--share", "?voyage=Ingenuity&t=7778.815624479&p=1"], None),
    # ルノホート 1 号: 斜路を降りるところ（19 秒後）と、走った後にふたを開けたところ（200 秒後）
    "lunokhod1_ramp": (lambda: ["--frames", "60", "--photo", "2", "--share", "?voyage=Lunokhod%201&t=-10637.230347222&p=1"], None),
    "lunokhod1_lid": (lambda: ["--frames", "60", "--photo", "2", "--share", "?voyage=Lunokhod%201&t=-10637.228240741&p=1"], None),
    "sputnik1_launch": (lambda: ["--frames", "60", "--photo", "2", "--share", "?voyage=Sputnik%201&t=-15428.688483796&p=1"], None),
    "sputnik1_orbit": (lambda: ["--frames", "60", "--photo", "2", "--share", "?voyage=Sputnik%201&t=-15428.653773148&p=1"], None),
    "philae_descent": (lambda: ["--frames", "60", "--photo", "2", "--share", "?voyage=Philae&t=5428.996527778&p=1"], None),
    "philae_touchdown": (lambda: ["--frames", "60", "--photo", "2", "--share", "?voyage=Philae&t=5429.148645833&p=1"], None),
    "hayabusa2_capsule_release": (lambda: ["--frames", "60", "--photo", "2", "--share", "?voyage=Hayabusa2%20Capsule&t=7643.729861111&p=1"], None),
    "hayabusa2_capsule_entry": (lambda: ["--frames", "60", "--photo", "2", "--share", "?voyage=Hayabusa2%20Capsule&t=7644.228298611&p=1"], None),
    # 計器の写る場面
    "geminids": (lambda: ["--frames", "320", "--hours", hours("2026-12-14 15:14"), "--target", "5", "--city", "0", "--timescale", "600"], None),
    "gravity_mode": (lambda: ["--frames", "60", "--hours", hours("2026-10-29 06:55:08"), "--physics", "--cam", "90", "25", "45000000"], None),
    "ground_view": (lambda: ["--frames", "30", "--hours", hours("2026-10-30 20:30"), "--target", "2", "--city", "0"], None),
    "interstellar_warp": (lambda: ["--frames", "130", "--hours", hours("2026-10-31 06:03:18"), "--target", body("Sirius A"), "--warp-anim", "0.5"], None),
    "warp": (lambda: ["--frames", "60", "--hours", hours("2026-10-28 08:10:55"), "--target", "5", "--lang", "en", "--warp-anim", "0.5"], None),
    "mercury_transit": (lambda: ["--frames", "400", "--goto-event", event("2032-11-13")], None),
    "probe_view": (lambda: ["--frames", "200", "--hours", hours("2026-12-23 14:43:10"), "--target", body("Juno"), "--warp"], None),
    "touch": (lambda: ["--frames", "400", "--touch", "--dpi", "1.3", "--tour", "8"], "half"),
    "voyage_bepicolombo": (lambda: ["--frames", "60", "--share", "?voyage=BepiColombo&t=%.9f" % j2000("2026-11-21 17:00")], None),
    "voyage_dinkinesh": (lambda: ["--frames", "200", "--share", "?voyage=Lucy&t=%.9f" % j2000("2023-11-01 16:54:22")], None),
    "venera9_chutes": (lambda: ["--frames", "60", "--photo", "2", "--share", "?voyage=Venera%209&t=-8837.336574074&p=1"], None),
    "venera9_landed": (lambda: ["--frames", "60", "--photo", "2", "--share", "?voyage=Venera%209&t=-8837.284375000&p=1"], None),
    # もやの晴れる球の中の地面: 金星（ベネラ 13 号の着陸地点）とタイタン（ホイヘンスの着陸地点の上空 約 5 km）、降りるホイヘンス
    "venus_surface": (lambda: ["--frames", "280", *COCKPIT, "--share", at("Venus", 6051.8, -7.5, -57, 1.5, 0, -12, -6515.4)], None),
    "titan_surface": (lambda: ["--frames", "280", *COCKPIT, "--share", at("Titan", 2574.73, -10.573, 167.665, 5, 0, -14, 1839.9)], None),
    "huygens_descent": (lambda: ["--frames", "280", "--dpi", "2", *COCKPIT, "--share",
                                 "?t=1839.977778&at=Huygens,-0.0313618,-0.0450034,-0.0092629,0.5793914,0.8103391,0.0874990,"
                                 "0.1708588,-0.0157870,-0.9851690&p=1&fov=17"], "half"),
    "artemis2_launch": (lambda: ["--frames", "560", "--photo", "2", "--share", "?artemis=2&scene=2"], None),
    # 大気圏突入の 80 秒ほど後（光が最も強い頃）
    "artemis2_entry": (lambda: ["--frames", "20", "--photo", "2", "--share", "?artemis=2&t=9596.496400"], None),
    "artemis2_prox": (lambda: ["--frames", "200", "--photo", "2", "--share", "?artemis=2&t=9587.6100"], None),
    # 最接近の 2 時間前。機体の後ろと月の両方に日が当たる向き
    "artemis2_flyby": (lambda: ["--frames", "260", "--photo", "2", "--share", "?t=9592.37166667&at=Artemis%20II%20Integrity,-0.0176310,-0.0058583,-0.0097891,0.8395737,0.2789664,0.4661479,-0.2438952,0.9603009,-0.1354155&p=1&fov=46"], None),
    # 最接近の 35 分前。太陽を背に、奥に地球
    "artemis1_flyby": (lambda: ["--frames", "260", "--photo", "2", "--share", "?t=8360.01578704&at=Artemis%20I%20Orion,0.0104966,-0.0072470,-0.0166824,-0.4998363,0.3450940,0.7944015,0.1837805,0.9385681,-0.2920867&p=1&fov=46"], None),
    # スカイクレーン: 着地の 8.5 秒前のパーシビアランス（中心から 3391.6015 km）の南 69 m・上 55.5 m から北へ 34.7° 見下ろす
    # （着陸機は地形の上に降ろすので、地表の高さが変わると合わせ直す）
    "perseverance_skycrane": (lambda: ["--frames", "200", "--zoom", "7.6", "--dpi", "2", *COCKPIT, "--share",
                                       at("Mars", 3391.6015, 18.444626 - math.degrees(0.069 / 3391.6015), 77.450789, 0.0555, 0, -34.7,
                                          "%.8f" % (7719.36375947 - 8.5 / 86400)) + "&tg=Perseverance"], "half"),
    # エアバッグをふくらませてひもに吊られているスピリット（最初に地面に当たる 4.5 秒前。スピリットからの位置で撮る）
    "spirit_airbags": (lambda: ["--frames", "260", "--dpi", "2", *COCKPIT, "--share",
                                "?t=%.8f&at=Spirit,0.0450820,-0.0000274,0.0216243,-0.7174464,-0.2354803,-0.6556064,"
                                "0.6384722,-0.5986873,-0.4836599&p=1&fov=56" % (1463.68439725 - 4.5 / 86400)], "half"),
}


def main():
    args = [a for a in sys.argv[1:] if a != "--apply"]
    exe, out = os.path.abspath(args[0]), args[1]
    names = args[2:] or list(SHOTS)
    os.makedirs(out, exist_ok=True)
    for n in names:
        opts, finish = SHOTS[n]
        png = os.path.join(out, n + ".png")
        run = exe
        if n == "settings_large":   # 設定ファイルは実行ファイルの隣に置くので、写しで動かして普段の設定に触らない
            tmp = os.path.join(out, "large")
            os.makedirs(tmp, exist_ok=True)
            run = shutil.copy2(exe, tmp)
            with open(os.path.join(tmp, "solar_voyager.cfg"), "w") as f:
                f.write("lang=ja\ntextsize=2\n")
        r = subprocess.run([run, "--shot", png, *opts()], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=600)
        print(n, r.returncode)
        if "--apply" in sys.argv:
            from PIL import Image
            im = Image.open(png).convert("RGB")
            if finish == "half":
                im = im.resize((1280, 720), Image.LANCZOS)
            elif finish == "crop":
                w, h = im.size
                im = im.crop((w // 2 - 640, h // 2 - 360, w // 2 + 640, h // 2 + 360))
            assert im.size == (1280, 720), (n, im.size)
            im.save(os.path.join("docs", "screenshots", n + ".jpg"), quality=88, optimize=True)


if __name__ == "__main__":
    main()
