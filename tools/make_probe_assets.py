#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""探査機の軌跡 (assets/probes.bin) を JPL Horizons から作る。

太陽中心の位置・速度（黄道座標 J2000, km, km/s）を、惑星の影響圏（シミュレータと同じ式の半径）の中では
惑星中心からの相対位置で持つ。シミュレータの惑星の位置には誤差（木星で最大 100 万 km 程度）があるので、
影響圏の中では「シミュレータの惑星 + 相対位置」として、フライバイが実際の距離・向きで起きるようにする。
点は 3 次エルミート補間（位置と速度）の誤差が許容値に収まるところまで間引く。

出力形式（リトルエンディアン）:
  uint32 探査機の数
  探査機ごと: char[32] 英語名, uint32 区間の数
    区間ごと: int32 基準天体（0: 太陽, それ以外: シミュレータの惑星番号）,
              float64[3] 区間の始まりでの基準天体の実際の位置, float64[3] 終わりでの位置（太陽中心）,
              （基準天体に 0x10000 を足した区間は、点の間を 2 体の軌道で補う。続けて float64 重力定数 [km^3/s^2]）
              uint32 点の数, 点ごとに float64 時刻 [J2000 からの日数], float64[3] 位置 [km], float32[3] 速度 [km/s]

使い方: python3 tools/make_probe_assets.py <作業ディレクトリ> [出力先=assets]
（Horizons の結果を作業ディレクトリにキャッシュする。初回は数百 MB を取得し数十分かかる。2 体の軌道で補う区間に NumPy を使う）
"""
import hashlib
import json
import math
import os
import struct
import sys
import urllib.parse
import urllib.request

UA = "SolarSystemVoyager-asset-build/1.0 (https://github.com/hubstacksea/Solar-System-Simulator)"
AU = 149597870.7
MSUN = 1.989e30
J2000 = 2451545.0

# シミュレータの天体番号: Horizons の ID, 軌道長半径 [AU], 質量 [kg]（影響圏の半径 = a (m / M)^0.4）
# 彗星・小惑星は影響圏が小さすぎるので、4 番目の値を相対位置で持つ範囲の半径 [km] にする
PLANETS = {1: (199, 0.38709927, 3.301e23), 2: (299, 0.72333566, 4.867e24), 3: (399, 1.00000261, 5.972e24), 4: (499, 1.52371034, 6.417e23),
           5: (599, 5.20288700, 1.898e27), 6: (699, 9.53667594, 5.683e26), 7: (799, 19.18916464, 8.681e25),
           8: (899, 30.06992276, 1.024e26), 9: (999, 39.48211675, 1.303e22),
           # 月（チャンドラヤーン 3 号。影響圏の半径 = 地球との距離 (月の質量 / 地球の質量)^0.4 ≒ 6.6 万 km）。地球中心の区間と
           # じかにつなぐ（月は地球の影響圏の中にあるので、地球中心の区間はこの区間の始まりで切る）
           10: (301, 0.00257, 7.342e22, 66100),
           31: (2000001, 2.77, 9.38e20, 1e6),     # ケレス（ドーン。周回に入る 2 か月前の 100 万 km から相対位置で持つ）
           32: (2000004, 2.36, 2.59e20, 1e6),     # ベスタ（ドーン）
           37: (1000012, 3.47, 1e13, 1e5),        # チュリュモフ・ゲラシメンコ彗星 (67P)
           38: ("162173;", 1.19, 4.5e11, 1e5),    # リュウグウ
           39: (2101955, 1.13, 7.3e10, 1e5),      # ベンヌ
           41: (20065803, 1.64, 5.3e11, 1e6),     # ディディモス（ディモルフォスとの重心）
           # 探査機が途中で近くを通った小惑星。Horizons では中心にできないので、太陽中心の位置の差で相対位置を作る
           43: ("951;", 2.21, 2.4e15, 5e5),       # ガスプラ（ガリレオ）
           44: ("243;", 2.86, 4.1e16, 5e5),       # イダ（ガリレオ）
           45: ("152830;", 2.19, 4.9e11, 5e5),    # ディンキネシュ（ルーシー）
           46: ("52246;", 2.38, 8e13, 5e5),       # ドナルドジョハンソン（ルーシー）
           47: ("3548;", 5.19, 2e17, 5e5),        # エウリュバテス（ルーシー、以下は木星のトロヤ群）
           48: ("15094;", 5.17, 7e15, 5e5),       # ポリュメレ
           49: ("11351;", 5.29, 3e16, 5e5),       # レウクス
           50: ("21900;", 5.12, 1e17, 5e5),       # オルス
           51: ("617;", 5.21, 1.2e18, 5e5),       # パトロクロス
           52: ("98943;", 1.03, 1e11, 5e5),       # トリフネ（はやぶさ2 の延長ミッション）
           53: ("99942;", 0.92, 6.1e10, 2e3),     # アポフィス（OSIRIS-APEX。2,000 km より近づいたら到着として周回の区間に）
           # NEAR シューメーカー・スターダスト・ディープ・インパクトが訪れた小惑星と彗星。Horizons の天体の軌道は探査機の
           # 航法の解と同じもの（中心にできる）。アンネフランクだけは中心にできないので、太陽中心の位置の差で
           54: (2000253, 2.65, 1.03e17, 5e5),     # マチルダ
           55: (2000433, 1.46, 6.687e15, 5e5),    # エロス
           56: ("5535;", 2.21, 1.4e14, 5e5),      # アンネフランク
           57: (1000107, 3.44, 2.3e13, 5e5),      # ヴィルト第 2 彗星
           58: (1000093, 3.12, 4.5e13, 5e5),      # テンペル第 1 彗星
           59: (1000041, 3.47, 2.6e11, 5e5)}      # ハートレー第 2 彗星
SMALL = {43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 56}

# 名前, Horizons ID, データの範囲, 天体への接近: (天体番号, 探す範囲の始まり, 終わり, 刻み[, 追加の指定])[, 探査機の指定]
# （時刻は Horizons が力学時 TDB として扱う。世界時より 1 分ほど進んでいる）
# 追加の指定: {"home": km}（ホームポジション、下を参照）, {"radius": km}（相対位置で持つ範囲を影響圏の代わりにこの半径に）,
#   {"tail": 分}（範囲の終わりの前のこの分だけを 1 分ごとに取る。運用の最後の突入・着地を刻みの途中で切らさないように）,
#   {"until": 時刻}（その 1 分ごとの点を、範囲の終わりより後のこの時刻まで延ばす。カッシーニは電波が途絶える少し前、
#   ロゼッタは Horizons の軌跡で核の表面に止まる時）,
#   {"align": 名前}（切り離された機体: 相対位置で持つ区間の始まりを、先に作った本体の同じ天体の区間の始まりにそろえる。
#   区間の境目の前後でシミュレータの天体の位置の誤差を足し込む時刻を同じにして、本体とのずれを出さないため）,
#   {"tol": km}（相対位置を間引く時の許容の誤差。ドーンはベスタ・ケレスの扁平な形で 2 体の軌道から外れるので、低い軌道を
#   長く回る間の点が多くなる。高度 35 km〜数千 km の軌道で目に見えない 2 km に）,
#   {"kepler": 重力定数 km^3/s^2}（点の間を 2 体の軌道で補う。両端の点からそれぞれ 2 体の軌道で進めた位置を、なめらかな重みで
#   混ぜる（両端の位置と速度はそのまま）。何年も低い軌道を回る周回機（メッセンジャー・ドーン）は、3 次の補間では近点のまわりに
#   点がたくさん要るので。シミュレータも同じ補い方をする（src/app/bodies.h の KeplerBlend）),
#   {"impact": 天体番号}（データの終わりから、その天体の 1 気圧の高さの楕円体に入るまでを 2 体の軌道で延ばす。Horizons の
#   軌跡は運用の終わりの後も続くが、その先は解によって扱いが違う（カッシーニは雲頂の下で止まりかける）ので使わない）
# 探査機の指定: {"fine": [(始まり, 終わり, 刻み)]}（太陽中心の区間も細かく取り、50 m まで間引かない。切り離しの前後で、
#   本体と切り離した機体が同じ所から離れていくように）, {"via": 天体番号}（Horizons で太陽中心の位置が求まらない機体:
#   その天体からの位置にその天体の太陽中心の位置を足す。ディープ・インパクトの衝突機）
# ホームポジション: Horizons ではその天体を中心にできず、探査機と天体の軌道も別々の解で数 km〜十数 km 食い違うので、
# 範囲の間は天体から地球の方向へこの距離の点に置く（はやぶさ2 はリュウグウの地球側 20 km を基本の待機位置にした）
PROBES = [
    ("Voyager 1", -31, "1977-09-05 14:10", "2099-12-31", [
        (3, "1977-09-05 14:10", "1977-09-15", "10m"), (5, "1979-01-01", "1979-06-01", "10m"),
        (6, "1980-09-15", "1981-01-15", "10m")]),
    ("Voyager 2", -32, "1977-08-20 15:40", "2099-12-31", [
        (3, "1977-08-20 15:40", "1977-08-30", "10m"), (5, "1979-04-15", "1979-10-01", "10m"),
        (6, "1981-06-15", "1981-10-15", "10m"), (7, "1985-12-01", "1986-03-01", "10m"),
        (8, "1989-07-01", "1989-10-15", "10m")]),
    ("Pioneer 10", -23, "1972-03-03 02:15", "2049-12-31", [
        (3, "1972-03-03 02:15", "1972-03-10", "10m"), (5, "1973-10-15", "1974-01-31", "10m")]),
    ("Pioneer 11", -24, "1973-04-06 02:35", "2049-12-31", [
        (3, "1973-04-06 02:35", "1973-04-15", "10m"), (5, "1974-10-15", "1975-01-31", "10m"),
        (6, "1979-07-15", "1979-10-31", "10m")]),
    ("Galileo", -77, "1989-10-19 01:40", "2003-09-21 18:56", [
        (3, "1989-10-19 01:40", "1989-10-25", "10m"), (2, "1990-01-25", "1990-02-25", "10m"),
        (3, "1990-11-25", "1990-12-20", "10m"), (3, "1992-11-25", "1992-12-20", "10m"),
        (43, "1991-10-27", "1991-11-01", "2m"), (44, "1993-08-26", "1993-08-31", "2m"),
        (5, "1995-09-01", "2003-09-21 18:56", "20m", {"tail": 60, "impact": 5})], {"fine": [("1995-07-12", "1995-07-16", "10m")]}),
    ("Cassini", -82, "1997-10-15 09:40", "2017-09-15 10:31", [
        (3, "1997-10-15 09:40", "1997-10-25", "10m"), (2, "1998-04-10", "1998-05-10", "10m"),
        (2, "1999-06-10", "1999-07-10", "10m"), (3, "1999-08-05", "1999-08-30", "10m"),
        (5, "2000-11-01", "2001-02-28", "10m"), (6, "2004-03-01", "2017-09-15 10:31", "20m", {"tail": 60, "until": "2017-09-15 10:32", "impact": 6})]),
    ("New Horizons", -98, "2006-01-19 20:00", "2049-12-31", [
        (3, "2006-01-19 20:00", "2006-01-25", "10m"), (5, "2007-01-15", "2007-04-15", "10m"),
        (9, "2015-06-15", "2015-08-15", "10m")]),
    ("Parker Solar Probe", -96, "2018-08-12 08:30", "2029-12-31", [
        (3, "2018-08-12 08:30", "2018-08-20", "10m")] + [
        (2, a, b, "10m") for a, b in [("2018-09-25", "2018-10-12"), ("2019-12-18", "2020-01-04"),
                                       ("2020-07-03", "2020-07-20"), ("2021-02-12", "2021-03-01"),
                                       ("2021-10-08", "2021-10-25"), ("2023-08-13", "2023-08-30"),
                                       ("2024-10-29", "2024-11-15")]]),
    ("Juno", -61, "2011-08-05 17:30", "2028-09-01", [
        (3, "2011-08-05 17:30", "2011-08-12", "10m"), (3, "2013-10-01", "2013-10-20", "10m"),
        (5, "2016-06-01", "2028-09-01", "10m")]),
    ("Rosetta", -226, "2004-03-02 09:40", "2016-09-30 10:39", [
        (3, "2004-03-02 09:40", "2004-03-10", "10m"), (3, "2005-02-25", "2005-03-15", "10m"),
        (4, "2007-02-15", "2007-03-10", "10m"), (3, "2007-11-05", "2007-11-25", "10m"),
        (3, "2009-11-05", "2009-11-25", "10m"), (37, "2014-08-06 09:00", "2016-09-30 10:39", "10m", {"tail": 60, "until": "2016-09-30 10:40:40"})]),
    ("Hayabusa2", -37, "2014-12-03 06:20", "2026-12-31", [
        (3, "2014-12-03 06:20", "2014-12-12", "10m"), (3, "2015-11-25", "2015-12-12", "10m"),
        (38, "2018-06-27 09:00", "2019-11-13 01:00", "1h", {"home": 20.0}), (3, "2020-11-28", "2020-12-12", "10m"),
        (52, "2026-07-03", "2026-07-08", "2m")]),
    ("OSIRIS-REx", -64, "2016-09-09 00:00", "2030-03-22", [
        (3, "2016-09-09 00:00", "2016-09-14", "10m"), (3, "2017-09-15", "2017-09-29", "10m"),
        (39, "2018-12-03 19:00", "2021-05-10 20:00", "10m"), (3, "2023-09-17", "2023-10-01", "10m"),
        # OSIRIS-APEX: 地球スイングバイ 2 回と、アポフィスの地球接近の翌日の地球接近、アポフィスへの到着
        (3, "2025-09-14", "2025-10-04", "10m"), (3, "2027-03-06", "2027-03-26", "10m"), (3, "2029-04-05", "2029-04-22", "10m"),
        (53, "2029-04-15", "2030-03-21", "20m")]),
    ("DART", -135, "2021-11-24 07:20", "2022-09-26 23:14", [
        (3, "2021-11-24 07:20", "2021-11-30", "10m"), (41, "2022-09-25", "2022-09-26 23:14", "1m")],
     {"fine": [("2022-09-11 12:00", "2022-09-13", "10m")]}),
    # JWST は地球から 150 万 km の L2 点の周りを回るので、全期間を地球中心の相対位置で持つ
    ("James Webb Space Telescope", -170, "2021-12-25 13:10", "2031-10-18", [
        (3, "2021-12-25 13:10", "2031-10-18", "1h", {"radius": 3e6})]),
    # 運用中の探査機（Horizons の予定軌道を含む。データの範囲は 2026 年 10 月に調べたもの）
    ("BepiColombo", -121, "2018-10-20 02:20", "2027-04-10", [
        (3, "2018-10-20 02:20", "2018-10-27", "10m"), (3, "2020-04-01", "2020-04-20", "10m"),
        (2, "2020-10-05", "2020-10-25", "10m"), (2, "2021-08-01", "2021-08-20", "10m")] + [
        (1, a, b, "10m") for a, b in [("2021-09-25", "2021-10-08"), ("2022-06-16", "2022-06-30"),
                                       ("2023-06-12", "2023-06-26"), ("2024-08-28", "2024-09-11"),
                                       ("2024-11-24", "2024-12-08"), ("2025-01-01", "2025-01-15")]] + [
        (1, "2026-09-01", "2027-04-10", "10m")]),
    ("JUICE", -28, "2023-04-14 12:50", "2031-07-21", [
        (3, "2023-04-14 12:50", "2023-04-21", "10m"), (3, "2024-08-10", "2024-08-30", "10m"),
        (2, "2025-08-20", "2025-09-10", "10m"), (3, "2026-09-20", "2026-10-10", "10m"),
        (3, "2028-12-20", "2029-02-10", "10m"), (5, "2031-05-01", "2031-07-21", "10m")]),
    ("Europa Clipper", -159, "2024-10-14 16:20", "2034-09-03", [
        (3, "2024-10-14 16:20", "2024-10-21", "10m"), (4, "2025-02-20", "2025-03-10", "10m"),
        (3, "2026-11-25", "2026-12-12", "10m"), (5, "2030-01-01", "2034-09-03", "30m")]),
    ("Lucy", -49, "2021-10-16 10:40", "2033-04-02", [
        (3, "2021-10-16 10:40", "2021-10-23", "10m"), (3, "2022-10-08", "2022-10-24", "10m"),
        (3, "2024-12-04", "2024-12-20", "10m"), (3, "2030-12-18", "2031-01-03", "10m"),
        (45, "2023-10-30", "2023-11-04", "2m"), (46, "2025-04-18", "2025-04-23", "2m"),
        (47, "2027-08-09", "2027-08-14", "2m"), (48, "2027-09-13", "2027-09-18", "2m"),
        (49, "2028-04-16", "2028-04-21", "2m"), (50, "2028-11-09", "2028-11-14", "2m"),
        (51, "2033-03-01", "2033-03-06", "2m")]),
    ("Psyche", -255, "2023-10-13 15:30", "2029-02-11", [
        (3, "2023-10-13 15:30", "2023-10-20", "10m"), (4, "2026-04-20", "2026-06-10", "10m")]),
    # ヘラ（ESA。DART が衝突したディディモスとディモルフォスを調べる。軌跡は ESA の軌道決定、2026 年 11 月 4 日まで）。
    # ディディモスのまわりは 200 万 km から相対位置で持つ（2026 年 8 月から到着まで）
    ("Hera", -91, "2024-10-07 16:20", "2026-11-04 00:50", [
        (3, "2024-10-07 16:20", "2024-10-14", "10m"), (4, "2025-03-05", "2025-03-20", "10m"),
        (41, "2026-07-20", "2026-11-04 00:50", "10m", {"radius": 2e6})]),
]
# 切り離された機体（探査機の後ろ）: ガリレオの大気圏突入機（1995 年 7 月 13 日に切り離し、12 月 7 日に木星の大気に入る。
# 軌跡は JPL の航法チームの再構成）と、DART から切り離された小型衛星 LICIACube（2022 年 9 月 11 日。衝突の約 3 分後に
# ディモルフォスから 57.7 km を通過）。切り離しの前後は本体と同じく細かく取る
PROBES += [
    ("Galileo Probe", -344, "1995-07-13 05:32", "1995-12-07 22:06", [
        (5, "1995-09-01", "1995-12-07 22:06", "10m", {"tail": 120, "align": "Galileo"})], {"fine": [("1995-07-13 05:32", "1995-07-16", "10m")]}),
    ("LICIACube", -210, "2022-09-11 23:16", "2023-04-01", [
        (41, "2022-09-25", "2022-09-28", "1m", {"align": "DART"})], {"fine": [("2022-09-11 23:16", "2022-09-13", "10m")]}),
]
# メッセンジャー（地球 1 回・金星 2 回・水星 3 回のスイングバイの後、2011 年 3 月 18 日に水星を回る軌道へ。2015 年 4 月 30 日に
# 水星に衝突）。周回の間は 5 分ごとに取り、点の間を 2 体の軌道で補って間引く（12 時間・8 時間の周期で 4 年あまり回る）。
# 軌跡は衝突の後も地下へ続くので、衝突の少し後で切る（シミュレータの地形の高さで終わりを決める）
PROBES += [
    ("MESSENGER", -236, "2004-08-03 07:20", "2015-04-30 19:20", [
        (3, "2004-08-03 07:20", "2004-08-10", "10m"), (3, "2005-07-26", "2005-08-09", "5m"),
        (2, "2006-10-17", "2006-10-31", "5m"), (2, "2007-05-29", "2007-06-12", "2m"),
        (1, "2008-01-08", "2008-01-20", "2m"), (1, "2008-09-30", "2008-10-12", "2m"), (1, "2009-09-23", "2009-10-05", "2m"),
        (1, "2011-03-01", "2015-04-30 19:20", "5m", {"kepler": 22031.78, "tail": 60, "until": "2015-04-30 19:29"})]),
    # ドーン（火星スイングバイの後、2011〜2012 年にベスタ、2015〜2018 年にケレスを回る。軌跡は 2018 年 11 月 1 日の運用の
    # 終わりまで。その後もケレスを回り続けている）
    ("Dawn", -203, "2007-09-27 12:45", "2018-11-01", [
        (3, "2007-09-27 12:45", "2007-10-05", "10m"), (4, "2009-02-11", "2009-02-25", "2m"),
        (32, "2011-05-01", "2012-10-01", "10m", {"radius": 1e6, "kepler": 17.288, "tol": 2.0}),
        (31, "2014-12-01", "2018-11-01", "10m", {"radius": 1e6, "kepler": 62.6284, "tol": 2.0})]),
    # NEAR シューメーカー（マチルダのそばを通り、地球スイングバイの後、1998 年 12 月のエロスへの軌道投入の失敗、2000 年 2 月に
    # エロスを回る軌道へ。2001 年 2 月 12 日にエロスに着陸）。軌跡は着陸の後もエロスの上に続くので、中心に一番近づいた
    # 19:45 TDB で切る（その次の 19:46 の点は、着地点を別に求めた位置で 170 m 離れている）
    ("NEAR Shoemaker", -93, "1996-02-19 02:10", "2001-02-12 19:40", [
        (3, "1996-02-19 02:10", "1996-02-26", "10m"), (54, "1997-06-25", "1997-06-30", "1m"),
        (3, "1998-01-16", "1998-01-30", "5m"), (55, "1998-12-20", "1998-12-27", "2m"),
        (55, "2000-01-01", "2001-02-12 19:40", "10m", {"tail": 60, "until": "2001-02-12 19:45"})]),
    # スターダスト（アンネフランク・ヴィルト第 2 彗星のそばを通り、2006 年 1 月 15 日に塵の入ったカプセルを地球に届けた。
    # 延長ミッション NExT で 2011 年 2 月 15 日にテンペル第 1 彗星のそばを通った）
    ("Stardust", -29, "1999-02-07 21:40", "2011-03-13", [
        (3, "1999-02-07 21:40", "1999-02-15", "10m"), (3, "2001-01-08", "2001-01-22", "5m"),
        (56, "2002-11-01", "2002-11-04", "1m"), (57, "2003-12-30", "2004-01-05", "1m"),
        (3, "2006-01-08", "2006-01-22", "5m"), (3, "2009-01-07", "2009-01-21", "5m"),
        (58, "2011-02-12", "2011-02-18", "1m")]),
    # ディープ・インパクト（2005 年 7 月 4 日に衝突機をテンペル第 1 彗星に当て、そばを通った。延長ミッション EPOXI で地球
    # スイングバイを 3 回して、2010 年 11 月 4 日にハートレー第 2 彗星のそばを通った。軌跡は 2013 年 8 月の通信の途絶まで）。
    # 衝突機は 7 月 3 日 06:00 UTC に切り離した後の軌跡（本体はその 15 分ほど後に軌道を変えた）。Horizons の衝突機の軌跡は
    # 核を突き抜けて続く（中心から 0.3 km を通る直線）ので、核の表面（半径 約 3 km）に着く 05:44:33 UTC（公表の衝突の時刻は
    # 05:44:34 UTC）の 1 秒手前、05:45:38 TDB の点まで（Horizons の時刻は 0.03 秒ずれるので、問い合わせの範囲は 05:45:39 まで）。
    # 太陽中心の位置は Horizons に無いので、彗星に対する位置から求める
    ("Deep Impact", -140, "2005-01-12 19:30", "2013-08-08", [
        (3, "2005-01-12 19:30", "2005-01-20", "10m"), (58, "2005-07-01", "2005-07-07", "1m"),
        (3, "2007-12-24", "2008-01-07", "5m"), (3, "2008-12-22", "2009-01-05", "5m"), (3, "2010-06-20", "2010-07-04", "5m"),
        (59, "2010-11-01", "2010-11-08", "1m")],
     {"fine": [("2005-07-03 05:30", "2005-07-03 07:00", "1m"), ("2005-07-03 07:00", "2005-07-05", "10m")]}),
    ("Deep Impact Impactor", -70, "2005-07-03 06:01", "2005-07-04 05:45:39", [
        (58, "2005-07-01", "2005-07-04 05:45:38", "1m", {"align": "Deep Impact", "tail": 10, "until": "2005-07-04 05:45:38"})],
     {"via": 58, "fine": [("2005-07-03 06:01", "2005-07-03 07:00", "1m"), ("2005-07-03 07:00", "2005-07-05", "10m")]}),
    # ユリシーズ（ESA・NASA。1992 年 2 月 8 日の木星スイングバイで黄道面を離れ、太陽の極の上を 6.2 年で回る軌道へ。
    # 2009 年 6 月 30 日 20:15 UTC に送信機を切って運用を終えた。Horizons の軌跡は 2009 年 6 月 29 日より後は予測）
    ("Ulysses", -55, "1990-10-06 19:05", "2009-06-30 20:30", [
        (3, "1990-10-06 19:05", "1990-10-13", "10m"), (5, "1992-01-15", "1992-03-01", "10m")],
     # 1 日ごとの点は打ち上げの時刻の刻みで、最後が 19:05 になるので、送信機を切った時（20:15 UTC）の後まで 10 分ごとに足す
     {"fine": [("2009-06-30 00:00", "2009-06-30 20:30", "10m")]}),
    # はやぶさ（JAXA。2005 年にイトカワに着地。Horizons にあるのは帰り道の 2009 年 1 月 26 日から、2010 年 6 月 13 日に
    # 大気に入る所（高度 約 190 km）までだけ。往路とイトカワのそばは、使える質の軌跡が公開されていないので入れない）
    ("Hayabusa", -130, "2009-01-26 04:21", "2010-06-13 13:52:17", [
        (3, "2010-06-05", "2010-06-13 13:52:17", "10m", {"tail": 60, "until": "2010-06-13 13:52:17"})]),
]
# インド・中国の探査機
# マンガルヤーン（インドの火星周回機 Mars Orbiter Mission。2013 年 11 月 5 日に打ち上げ、地球を回る軌道で 6 回エンジンを噴いて
# 遠地点を上げ、11 月 30 日に火星へ向かう軌道に入った。2014 年 9 月 24 日に火星を回る軌道へ。2022 年 4 月に通信が途絶えた。
# 軌跡は JPL の DSN の追跡と ISRO の軌道決定の解。2022 年 4 月より後は予測なので、そこまで）。火星を回る間は 10 分ごとに取り、
# 点の間を 2 体の軌道で補う（周期 約 3 日の長円軌道を 7 年半回る）
PROBES += [
    ("Mars Orbiter Mission", -3, "2013-11-05 09:55", "2022-04-01", [
        (3, "2013-11-05 09:55", "2013-12-04", "10m"),
        (4, "2014-09-20", "2022-04-01", "10m", {"kepler": 42828.37, "tol": 2.0})]),
    # 天問 1 号（中国の火星探査機。2020 年 7 月 23 日に打ち上げ、2021 年 2 月 10 日に火星を回る軌道へ）。Horizons の軌跡は
    # 中国の公式のものではなく、有志が電波と光で追跡して求めたもの。火星を回る軌道に入る噴射は含まず、火星に最も近づいた
    # 1 時間後で終わる
    ("Tianwen-1", -9901491, "2020-07-23 06:00", "2021-02-10 13:06", [
        (3, "2020-07-23 06:00", "2020-07-30", "10m"), (4, "2021-02-05", "2021-02-10 13:06", "1m")]),
    # チャンドラヤーン 3 号（インドの月着陸機ヴィクラムと推進モジュール。2023 年 7 月 14 日に打ち上げ、地球を回りながら遠地点を
    # 上げて 8 月 1 日に月へ向かい、8 月 5 日に月を回る軌道へ。8 月 17 日に推進モジュールと分かれ、8 月 23 日に月の南極域に着陸）。
    # 軌跡は ISRO と JPL の航法の解（着陸機の解。分かれる前は一体の機体）。地球中心の区間は月の影響圏に入った後の 8 月 4 日
    # 23:53（10 分ごとの点の上）で切り、そこから月中心。着地（12:33 UTC ごろ。Horizons では 12:32〜12:33 UT に止まる）の後、12:35 TDB まで。
    # 降下の最後の 1 時間は 1 分ごとに取る。月を回る間は点の間を 2 体の軌道で補い、間引きの許容を 20 m に
    ("Chandrayaan-3", -158, "2023-07-14 09:23", "2023-08-23 12:35", [
        (3, "2023-07-14 09:23", "2023-08-04 23:53", "10m"),
        (10, "2023-08-04 23:53", "2023-08-23 12:35", "2m", {"tail": 60, "tol": 0.02, "kepler": 4902.80})]),
    # その推進モジュール（8 月 17 日 07:45 UTC ごろに着陸機と分かれた。2 つの解の差が急に広がり始める時刻。分かれる前の解は
    # 着陸機の解と数十 m 違うので、分かれた時から使う）。軌跡は月を回る間の 8 月 24 日まで（その後 11 月に地球を回る軌道へ移った）
    ("Chandrayaan-3 Propulsion Module", -169, "2023-08-17 07:45", "2023-08-24", [
        (10, "2023-08-17 07:45", "2023-08-24", "2m", {"tol": 0.02, "kepler": 4902.80})]),
]
# 探査機ではない天体の軌跡（アポフィスは 2029 年 4 月 13 日に地球の中心から 3.8 万 km を通り、地球の重力で軌道が
# 変わる。シミュレータの軌道要素ではこの距離を表せないので、前後の期間は Horizons の軌跡で動かす）
PROBES += [("Apophis", "99942;", "2024-01-01", "2060-12-31", [(3, "2029-03-01", "2029-05-31", "10m")])]
COARSE = "1d"
# 太陽に極端に近づく機体は太陽中心の区間も細かく取る（パーカーは近日点で 1 日に 140° 近く回り込む）
COARSE_BY_PROBE = {"Parker Solar Probe": "1h", "Deep Impact Impactor": "10m"}
MAX_ROWS = 40000


# 運用の最後に突入した惑星: 重力定数 km^3/s^2, 1 気圧の赤道半径・極半径 km, 自転軸の赤経・赤緯 deg（IAU）
IMPACT = {5: (126686531.9, 71492.0, 66854.0, 268.056595, 64.495303),
          6: (37931206.2, 60268.0, 54364.0, 40.589, 83.537)}
EPS = math.radians(23.4392911)


def extend_to_cloud_tops(planet, pts):
    """データの終わり（相対位置）から、惑星の 1 気圧の楕円体に入るまでを 2 体の軌道（RK4、1 秒刻み）で延ばした点（5 秒ごとと入った時）"""
    gm, req, rpol, ra, dec = IMPACT[planet]
    ra, dec = math.radians(ra), math.radians(dec)
    x, y, z = math.cos(dec) * math.cos(ra), math.cos(dec) * math.sin(ra), math.sin(dec)
    pole = (x, y * math.cos(EPS) + z * math.sin(EPS), -y * math.sin(EPS) + z * math.cos(EPS))   # 黄道座標

    def inside(p):
        zp = sum(p[k] * pole[k] for k in range(3))
        rr = sum(c * c for c in p) - zp * zp
        return rr / req ** 2 + zp * zp / rpol ** 2 <= 1

    def acc(p):
        r3 = sum(c * c for c in p) ** 1.5
        return [-gm * c / r3 for c in p]

    def rk4(p, v, h):
        def f(pp, vv):
            return vv, acc(pp)
        k1 = f(p, v)
        k2 = f([p[i] + k1[0][i] * h / 2 for i in range(3)], [v[i] + k1[1][i] * h / 2 for i in range(3)])
        k3 = f([p[i] + k2[0][i] * h / 2 for i in range(3)], [v[i] + k2[1][i] * h / 2 for i in range(3)])
        k4 = f([p[i] + k3[0][i] * h for i in range(3)], [v[i] + k3[1][i] * h for i in range(3)])
        return ([p[i] + h / 6 * (k1[0][i] + 2 * k2[0][i] + 2 * k3[0][i] + k4[0][i]) for i in range(3)],
                [v[i] + h / 6 * (k1[1][i] + 2 * k2[1][i] + 2 * k3[1][i] + k4[1][i]) for i in range(3)])

    t, p, v = pts[-1][0], list(pts[-1][1]), list(pts[-1][2])
    out = []
    for sec in range(1, 3600):
        q, w = rk4(p, v, 1.0)
        if inside(q):   # 1 秒の中を二分して入った時を求める
            lo, hi = 0.0, 1.0
            for _ in range(30):
                m = (lo + hi) / 2
                if inside(rk4(p, v, m)[0]):
                    hi = m
                else:
                    lo = m
            q, w = rk4(p, v, hi)
            out.append((t + (sec - 1 + hi) / 86400.0, tuple(q), tuple(w)))
            return out
        p, v = q, w
        if sec % 5 == 0:
            out.append((t + sec / 86400.0, tuple(p), tuple(v)))
    raise SystemExit("1 時間たっても惑星に入らない")


def jd_of(s):
    """'YYYY-MM-DD[ hh:mm[:ss]]' → ユリウス日（Horizons は力学時 TDB として扱う）"""
    d, _, hm = s.partition(" ")
    y, m, dd = (int(x) for x in d.split("-"))
    h, mi, sec = ([int(x) for x in hm.split(":")] + [0])[:3] if hm else (0, 0, 0)
    mi += sec / 60
    if m <= 2:
        y, m = y - 1, m + 12
    a = y // 100
    b = 2 - a + a // 4
    return int(365.25 * (y + 4716)) + int(30.6001 * (m + 1)) + dd + b - 1524.5 + (h + mi / 60) / 24


def step_days(step):
    return {"m": 1 / 1440, "h": 1 / 24, "d": 1.0}[step[-1]] * int(step[:-1])


def horizons(work, cmd, center, jd0, jd1, step):
    """[(t, (x, y, z), (vx, vy, vz))] t: J2000 からの日数。結果は work にキャッシュする"""
    out = []
    n = step_days(step)
    a = jd0
    while a < jd1 - 1e-9:
        b = min(jd1, a + n * MAX_ROWS)
        q = {"format": "json", "COMMAND": "'%s'" % cmd, "CENTER": "'500@%s'" % center, "EPHEM_TYPE": "VECTORS",
             "START_TIME": "'JD%.6f'" % a, "STOP_TIME": "'JD%.6f'" % b, "STEP_SIZE": "'%s'" % step,
             "REF_PLANE": "ECLIPTIC", "REF_SYSTEM": "ICRF", "OUT_UNITS": "KM-S", "VEC_TABLE": "2",
             "CSV_FORMAT": "YES", "OBJ_DATA": "NO"}
        url = "https://ssd.jpl.nasa.gov/api/horizons.api?" + urllib.parse.urlencode(q)
        path = os.path.join(work, hashlib.sha1(url.encode()).hexdigest() + ".json")
        if not os.path.exists(path):
            print("  horizons %s @%s %s .. %s step %s" % (cmd, center, a, b, step), flush=True)
            for attempt in range(6):
                try:
                    req = urllib.request.Request(url, headers={"User-Agent": UA})
                    data = urllib.request.urlopen(req, timeout=300).read()
                    break
                except Exception as e:  # 一時的なエラーは待って再試行
                    print("  retry", attempt, e, flush=True)
                    import time
                    time.sleep(10 * (attempt + 1))
            else:
                raise SystemExit("Horizons に接続できません")
            if b"$$SOE" not in data:   # データの範囲外などのエラーはキャッシュしない
                raise SystemExit(json.loads(data)["result"][-600:])
            with open(path + ".part", "wb") as f:
                f.write(data)
            os.rename(path + ".part", path)
        with open(path, encoding="utf-8") as f:
            res = json.load(f)["result"]
        body = res.split("$$SOE")[1].split("$$EOE")[0]
        for line in body.strip().splitlines():
            v = [x.strip() for x in line.split(",")]
            t = float(v[0]) - J2000
            if out and t <= out[-1][0] + 1e-9:
                continue
            out.append((t, tuple(float(x) for x in v[2:5]), tuple(float(x) for x in v[5:8])))
        a = b
    return out


def hermite(p0, v0, p1, v1, t0, t1, t):
    h = t1 - t0
    s = (t - t0) / h
    h00, h10, h01, h11 = 2 * s ** 3 - 3 * s ** 2 + 1, s ** 3 - 2 * s ** 2 + s, -2 * s ** 3 + 3 * s ** 2, s ** 3 - s ** 2
    hs = h * 86400.0  # 速度は km/s
    return tuple(h00 * p0[k] + h10 * hs * v0[k] + h01 * p1[k] + h11 * hs * v1[k] for k in range(3))


def kepler_batch(r0, v0, dt, mu):
    """位置 r0 [km]・速度 v0 [km/s] から dt [s]（配列）だけ 2 体の軌道で進めた位置（普遍変数。Curtis の方法）"""
    import numpy as np
    r0, v0, dt = np.asarray(r0, float), np.asarray(v0, float), np.asarray(dt, float)
    rn = np.linalg.norm(r0)
    vr = np.dot(r0, v0) / rn
    alpha = 2 / rn - np.dot(v0, v0) / mu
    sm = math.sqrt(mu)

    def stumpff(z):
        c, s = np.empty_like(z), np.empty_like(z)
        pos, neg, mid = z > 1e-6, z < -1e-6, np.abs(z) <= 1e-6
        q = np.sqrt(z[pos])
        c[pos], s[pos] = (1 - np.cos(q)) / z[pos], (q - np.sin(q)) / q ** 3
        q = np.sqrt(-z[neg])
        c[neg], s[neg] = (np.cosh(q) - 1) / -z[neg], (np.sinh(q) - q) / q ** 3
        zm = z[mid]
        c[mid], s[mid] = 0.5 - zm / 24 + zm * zm / 720, 1 / 6 - zm / 120 + zm * zm / 5040
        return c, s

    chi = sm * abs(alpha) * dt
    for _ in range(50):
        z = alpha * chi * chi
        c, s = stumpff(z)
        f = rn * vr / sm * chi * chi * c + (1 - alpha * rn) * chi ** 3 * s + rn * chi - sm * dt
        fp = rn * vr / sm * chi * (1 - z * s) + (1 - alpha * rn) * chi * chi * c + rn
        d = f / fp
        chi = chi - d
        if np.all(np.abs(d) < 1e-12 * (1 + np.abs(chi))):
            break
    z = alpha * chi * chi
    c, s = stumpff(z)
    ff = 1 - chi * chi / rn * c
    gg = dt - chi ** 3 / sm * s
    return ff[:, None] * r0[None, :] + gg[:, None] * v0[None, :]


def kepler_blend(p0, v0, p1, v1, t0, t1, t, mu):
    """2 体の軌道で補った位置（t は配列）。両端から進めた位置を、重み 3s^2 - 2s^3 で混ぜる"""
    import numpy as np
    t = np.asarray(t, float)
    s = (t - t0) / (t1 - t0)
    w = (s * s * (3 - 2 * s))[:, None]
    a = kepler_batch(p0, v0, (t - t0) * 86400.0, mu)
    b = kepler_batch(p1, v1, (t - t1) * 86400.0, mu)
    return (1 - w) * a + w * b


def decimate(samples, tol, mu=None):
    """エルミート補間で間の点が tol(位置) 以内に収まる範囲で点を減らす"""
    if len(samples) <= 2:
        return samples

    def ok(i, j):
        (t0, p0, v0), (t1, p1, v1) = samples[i], samples[j]
        if mu and j > i + 1:
            import numpy as np
            mid = samples[i + 1:j]
            q = kepler_blend(p0, v0, p1, v1, t0, t1, [x[0] for x in mid], mu)
            err = np.linalg.norm(q - np.array([x[1] for x in mid]), axis=1)
            return all(e <= tol(x[1], x[0]) for e, x in zip(err, mid))
        for k in range(i + 1, j):
            t, p, _ = samples[k]
            q = hermite(p0, v0, p1, v1, t0, t1, t)
            if math.dist(p, q) > tol(p, t):
                return False
        return True

    keep = [0]
    i = 0
    n = len(samples)
    while i < n - 1:
        step = 1
        while i + step * 2 < n and ok(i, i + step * 2):
            step *= 2
        lo, hi = step, min(step * 2, n - 1 - i)
        while lo < hi:   # ok(i, i+lo) が成り立つ最大の lo
            mid = (lo + hi + 1) // 2
            if ok(i, i + mid):
                lo = mid
            else:
                hi = mid - 1
        i += lo
        keep.append(i)
    return [samples[k] for k in keep]


def soi(idx):
    _, a, m, *radius = PLANETS[idx]
    return radius[0] if radius else a * AU * (m / MSUN) ** 0.4


def home_position(work, idx, ja, jb, step, dist):
    """天体から地球の方向へ dist km の点（相対位置と、太陽中心の位置）"""
    body = horizons(work, PLANETS[idx][0], "10", ja, jb, step)
    earth = horizons(work, 399, "10", ja, jb, step)
    rel, hel = [], []
    for (t, pb, vb), (_, pe, _) in zip(body, earth):
        d = [pe[k] - pb[k] for k in range(3)]
        n = math.sqrt(sum(x * x for x in d))
        rel.append([t, tuple(x / n * dist for x in d)])
    for i, r in enumerate(rel):   # 相対速度は差分で（ほぼ 0）
        a, b = rel[max(0, i - 1)], rel[min(len(rel) - 1, i + 1)]
        dt = (b[0] - a[0]) * 86400.0
        r.append(tuple((b[1][k] - a[1][k]) / dt for k in range(3)))
    for (t, p, v), (_, pb, vb) in zip(rel, body):
        hel.append((t, tuple(pb[k] + p[k] for k in range(3)), tuple(vb[k] + v[k] for k in range(3))))
    return [tuple(r) for r in rel], hel


def main():
    work = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else "assets"
    os.makedirs(work, exist_ok=True)
    blob = struct.pack("<I", len(PROBES))
    starts = {}   # 探査機ごとの、相対位置で持つ区間の始まり {(名前, 天体番号): 時刻}
    for name, cmd, s0, s1, encounters, *more in PROBES:
        print(name, flush=True)
        popts = more[0] if more else {}
        jd0, jd1 = jd_of(s0), jd_of(s1)
        def helio_of(ja, jb, step):
            if "via" not in popts:
                return horizons(work, cmd, "10", ja, jb, step)
            c = PLANETS[popts["via"]][0]
            rel = horizons(work, cmd, c, ja, jb, step)
            body = horizons(work, c, "10", ja, jb, step)
            return [(t, tuple(p[k] + pb[k] for k in range(3)), tuple(v[k] + vb[k] for k in range(3)))
                    for (t, p, v), (_, pb, vb) in zip(rel, body)]

        helio = helio_of(jd0, jd1, COARSE_BY_PROBE.get(name, COARSE))
        windows = []   # (惑星番号, 相対位置の点, 始まりと終わりの惑星の位置)
        fine_helio = []
        fine_spans = []   # 太陽中心の区間も細かく持つ範囲
        for a, b, step in popts.get("fine", []):
            ja, jb = max(jd0, jd_of(a)), min(jd1, jd_of(b))
            fine_helio += helio_of(ja, jb, step)
            fine_spans.append((ja - J2000, jb - J2000))

        def fetch(planet, ja, jb, step, opts):
            if "home" in opts:
                return home_position(work, planet, ja, jb, step, opts["home"])
            if planet in SMALL:
                hel = helio_of(ja, jb, step)
                body = horizons(work, PLANETS[planet][0], "10", ja, jb, step)
                rel = [(t, tuple(p[k] - pb[k] for k in range(3)), tuple(v[k] - vb[k] for k in range(3)))
                       for (t, p, v), (_, pb, vb) in zip(hel, body)]
                return rel, hel
            return horizons(work, cmd, PLANETS[planet][0], ja, jb, step), helio_of(ja, jb, step)

        for planet, a, b, step, *extra in encounters:
            opts = extra[0] if extra else {}
            ja, jb = max(jd0, jd_of(a)), min(jd1, jd_of(b))
            rel, hel = fetch(planet, ja, jb, step, opts)
            if "tail" in opts:   # 終わりの前を 1 分ごとに足す（同じ時刻の点は一つに）
                je = jd_of(opts["until"]) if "until" in opts else jb   # 1 分ごとの点が終わりの時刻に乗るよう、終わりから数える
                # （問い合わせの時刻は 0.1 秒単位に丸めるので、終わりの点が落ちないよう 30 秒先まで頼んで、終わりより後は捨てる）
                # （データの終わりを越えて頼むと Horizons が断るので、探査機のデータの範囲の終わりまで）
                r2, h2 = fetch(planet, je - opts["tail"] / 1440.0, max(je, min(je + 0.5 / 1440, jd1)), "1m", opts)
                r2 = [x for x in r2 if x[0] <= je - J2000 + 1e-5]
                h2 = h2[:len(r2)]
                rel = sorted({round(x[0] * 1440): x for x in rel + r2}.values())
                hel = sorted({round(x[0] * 1440): x for x in hel + h2}.values())
            if "impact" in opts:   # 1 気圧の高さまで延ばす（太陽中心は惑星が等速で動くとして）
                ext = extend_to_cloud_tops(opts["impact"], rel)
                t1, pr, vr = rel[-1]
                _, ph, vh = hel[-1]
                pp = [ph[k] - pr[k] for k in range(3)]
                vp = [vh[k] - vr[k] for k in range(3)]
                for t, p, v in ext:
                    dt = (t - t1) * 86400.0
                    rel.append((t, p, v))
                    hel.append((t, tuple(pp[k] + vp[k] * dt + p[k] for k in range(3)), tuple(vp[k] + v[k] for k in range(3))))
                print("   extended %.0f s to the 1-bar level" % ((ext[-1][0] - t1) * 86400), flush=True)
            assert len(rel) == len(hel), (name, planet)
            R = opts.get("radius", soi(planet))
            inside = [math.sqrt(sum(x * x for x in r[1])) < R for r in rel]
            if "align" in opts:   # 本体の区間の始まりから入っているとする（そこからこの機体が影響圏を出るまで）
                ta = starts[(opts["align"], planet)]
                first = next(i for i, r in enumerate(rel) if r[0] >= ta - 1e-6)
                assert abs(rel[first][0] - ta) < 1e-6, (name, "the sample grids differ")
                for i in range(first):
                    inside[i] = False
                k = first
                while k < len(rel) and not inside[k]:   # 自分で影響圏に入るまでをつなぐ
                    inside[k] = True
                    k += 1
            k = 0
            while k < len(rel):
                if not inside[k]:
                    fine_helio.append(hel[k])
                    k += 1
                    continue
                e = k
                while e + 1 < len(rel) and inside[e + 1]:
                    e += 1
                pts = rel[k:e + 1]
                ends = [tuple(hel[i][1][j] - rel[i][1][j] for j in range(3)) for i in (k, e)]
                windows.append((planet, pts, ends, (opts.get("kepler"), opts.get("tol"))))
                starts.setdefault((name, planet), pts[0][0])
                # 区間の境目の点は太陽中心でも持つ（前後の区間とつなぐため）
                fine_helio += [hel[k], hel[e]]
                k = e + 1
        windows.sort(key=lambda w: w[1][0][0])
        spans = [(w[1][0][0], w[1][-1][0]) for w in windows]

        def outside(t):
            return all(not (a < t < b) for a, b in spans)

        allh = sorted({s[0]: s for s in helio + fine_helio if outside(s[0])}.values())
        # 太陽中心の点列を窓の位置で切り分け、窓の区間を間に挟む（境目の点は前後の区間で共有）
        segs = []
        hi = 0
        for planet, pts, ends, kt in windows:
            ta, tb = pts[0][0], pts[-1][0]
            before = [s for s in allh[hi:] if s[0] <= ta + 1e-9]
            if len(before) >= 2 and before[-1][0] - before[0][0] > 1e-6:   # 窓どうしがじかにつながる所（地球と月）には挟まない
                segs.append((0, before, None, (None, None)))
            segs.append((planet, pts, ends, kt))
            hi = next((i for i, s in enumerate(allh) if s[0] >= tb - 1e-9), len(allh))
        rest = allh[hi:]
        if len(rest) >= 2:
            segs.append((0, rest, None, (None, None)))

        blob += struct.pack("<32sI", name.encode()[:31], len(segs))
        total = 0
        for body, pts, ends, (mu, tol) in segs:
            if body == 0:   # 細かく持つ範囲は 50 m まで
                d = decimate(pts, lambda p, t: 0.05 if any(a <= t <= b for a, b in fine_spans)
                             else max(50.0, 2e-7 * math.sqrt(sum(x * x for x in p))))
            else:   # 小惑星・彗星のそばは数 km まで近づくので細かく（50 m）
                floor = tol or (0.05 if body in SMALL or body >= 54 else 0.5)
                d = decimate(pts, lambda p, t: max(floor, 1e-5 * math.sqrt(sum(x * x for x in p))), mu)
            e0, e1 = ends if ends else ((0, 0, 0), (0, 0, 0))
            if mu:   # 2 体の軌道で補う区間: 天体の番号に 0x10000 を足し、重力定数を続ける
                blob += struct.pack("<i6dd", body | 0x10000, *e0, *e1, mu) + struct.pack("<I", len(d))
            else:
                blob += struct.pack("<i6dI", body, *e0, *e1, len(d))
            for t, p, v in d:
                blob += struct.pack("<4d3f", t, *p, *v)
            total += len(d)
            print("   %-8s %s .. %s  %6d -> %5d" % ("Sun" if body == 0 else "body %d" % body,
                                                   round(pts[0][0], 2), round(pts[-1][0], 2), len(pts), len(d)))
        print("  points", total, flush=True)
    with open(os.path.join(out, "probes.bin"), "wb") as f:
        f.write(blob)
    print("wrote", len(blob), "bytes")


if __name__ == "__main__":
    main()
