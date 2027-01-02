// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 探査機の旅: 地球を出発してから目標に着くまでを探査機のそばから追う。何もない間は時間を速く進め、
// 出発・地球の重力圏の脱出・スイングバイ・目的外の天体への接近・到着では等倍まで落として知らせを出す。
// 行程は軌跡のデータ（assets/probes.bin）から作る。URL の ?voyage=名前&scene=場面 でその場面から始まる。
// main.cpp の一部で、main.cpp が決まった順に読み込む（単体ではコンパイルしない）

// 時間の進み方: できごとの前後 VOY_HOLD_SEC 秒は等倍、そこから離れるほど指数的に速くする（時定数 VOY_RAMP_SEC 秒）
static const double VOY_HOLD_SEC = 8.0, VOY_RAMP_SEC = 1.5;
static const double VOY_CARD_LEAD_SEC = 3000.0;      // できごとの知らせを出す範囲（前後のシミュレータの秒。実時間で 10 秒ほど）
// 巡航の速さの目安: 全行程をこの実時間 [秒] で進む速さ（ゆっくり・標準・速い。[ ] キーで切り替え）
static const double VOY_CRUISE_WALL_SEC[3] = {600.0, 240.0, 60.0};
static const double VOY_SCENE_LEAD_DAYS = 1.0;       // 場面を指定した時は、これだけ前から始める

// 終点を軌跡から決められない探査機（目標の天体がシミュレータにないか、到着の前にデータが終わる）
struct VoyageGoal {
    const char* probe;
    const char* date;       // "YYYYMMDDhhmm"（nullptr: データの終わり、"": 目標の天体への最接近）
    const char* body;       // 目標の天体の英語名（nullptr: なし）
    bool escape;            // 地球の重力圏の脱出を行程に入れるか
    const char* targetJp;
    const char* targetEn;
    const char* titleJp;
    const char* titleEn;
    const char* textJp;
    const char* textEn;
    // 地球を出発しない旅（軌跡のデータが途中から始まる。はやぶさ）: 旅の名前と、始まりの見出し・説明
    const char* nameJp = nullptr;
    const char* nameEn = nullptr;
    const char* startTitleJp = nullptr;
    const char* startTitleEn = nullptr;
    const char* startTextJp = nullptr;
    const char* startTextEn = nullptr;
};
// （NEAR シューメーカーとドーンの時刻は、イベント一覧の到着と同じ events.h の PROBE_ARRIVALS の軌道投入の時刻）
static const VoyageGoal VOYAGE_GOALS[] = {
    {"Parker Solar Probe", "202412241153", "Sun", true, "太陽", "the Sun", "太陽に最も近づいた", "Closest approach to the Sun",
     "7 回の金星スイングバイで軌道を縮め、太陽の表面から 約 610 万 km まで近づいた。\n人工物で最も太陽に近く、最も速い", 
     "Seven Venus flybys shrank its orbit until it came within about 6.1 million km of the Sun's surface,\nthe closest and fastest any human-made object has been"},
    {"James Webb Space Telescope", "202201241900", nullptr, false, "L2 点", "L2", "L2 点の周回軌道に到着",
     "Arrived in orbit around L2", "地球から 約 150 万 km 先、太陽と反対側の L2 点を回る軌道に入った。\nここで主鏡と観測装置を極低温に保って観測する",
     "It entered orbit around L2, about 1.5 million km from Earth on the side away from the Sun,\nwhere its mirror and instruments stay cryogenically cold"},
    {"Lucy", "", "Patroclus", true, "パトロクロス", "Patroclus", "トロヤ群の連星パトロクロスに到達",
     "Reached the Trojan binary Patroclus", "木星と同じ軌道を回るトロヤ群小惑星を巡る旅の最後の目標。パトロクロスはほぼ同じ大きさの\nメノイティオスと互いを回る連星（このシミュレータでは主星だけ。形は球で代えている）",
     "The last stop of its tour of Jupiter's Trojan asteroids: Patroclus, which orbits its near-twin Menoetius\n(only the primary is shown here, as a sphere)"},
    {"Psyche", nullptr, nullptr, true, "小惑星プシケ", "asteroid Psyche", "小惑星プシケへ向かう途中",
     "On the way to asteroid Psyche", "金属に富む小惑星プシケには 2029 年に着く予定。軌跡のデータはその手前までなので、ここで旅を終える",
     "It is due to reach the metal-rich asteroid Psyche in 2029. The trajectory data ends before that, so the voyage ends here"},
    {"MMX", nullptr, nullptr, true, "火星", "Mars", "火星へ向かう途中", "On the way to Mars",
     "2027 年 8 月に火星に着く予定。公開されている軌跡は 2027 年 1 月 16 日までなので、ここで旅を終える\n（2026 年 12 月 6 日より後は JAXA の予測）",
     "It is due to reach Mars in August 2027. The published trajectory ends on 16 January 2027, so the voyage ends here\n(after 6 December 2026 it is JAXA's prediction)"},
    {"JUICE", nullptr, "Jupiter", true, "木星", "Jupiter", "木星に到着する直前", "Just before reaching Jupiter",
     "2031 年 7 月に木星を回る軌道に入る予定。軌跡のデータはその手前までなので、ここで旅を終える",
     "It is due to enter orbit around Jupiter in July 2031. The trajectory data ends just before that, so the voyage ends here"},
    {"NEAR Shoemaker", "200002141533", "Eros", true, "エロス", "Eros", "エロスを回る軌道に入る", "Entering orbit around Eros",
     "2000 年 2 月 14 日、小惑星を回る初めての探査機になった。1 年かけて、長さ 34 km の\nピーナツのような形の小惑星の形・重力・成分を調べた",
     "On 14 February 2000 it became the first spacecraft to orbit an asteroid. Over a year it mapped the shape,\ngravity and composition of this 34 km peanut-shaped asteroid"},
    {"Stardust", "", "Wild 2", true, "ヴィルト第 2 彗星", "Comet Wild 2", "ヴィルト第 2 彗星の核のそばを通過", "Flyby of Comet Wild 2",
     "2004 年 1 月 2 日、核から 237 km を秒速 6.1 km で通り、エアロゲルで彗星の塵を集めた（JPL Horizons の彗星の\n軌道では 約 280 km）。直径 約 4 km の核には底の平らなくぼ地が並び、あちこちからガスと塵が噴き出していた",
     "On 2 January 2004 it passed 237 km from the nucleus at 6.1 km/s, catching comet dust in aerogel (about 280 km with\nJPL Horizons' orbit of the comet). The 4 km nucleus was covered in flat-floored hollows, with jets of gas and dust"},
    {"Deep Impact", "", "Tempel 1", true, "テンペル第 1 彗星", "Comet Tempel 1", "テンペル第 1 彗星の核のそばを通過",
     "Flyby of Comet Tempel 1",
     "衝突の 14 分後、核から 約 500 km を通り、衝突で噴き上がった塵の雲を撮った。塵が濃すぎてクレーターは\n見えなかった（2011 年にスターダストが、直径 約 150 m のクレーターを撮った）",
     "14 minutes after the impact it passed about 500 km from the nucleus, imaging the cloud of debris. The dust was too thick\nto see the crater (in 2011 Stardust photographed it: about 150 m across)"},
    {"Dawn", "201107160447", "Vesta", true, "ベスタ", "Vesta", "ベスタを回る軌道に入る", "Captured into orbit around Vesta",
     "2011 年 7 月 16 日、ベスタの重力にとらえられて回り始めた。小惑星帯で 2 番目に重い天体で、\n南極には直径 約 500 km の巨大な衝突盆地レアシルビアがある",
     "On 16 July 2011 Vesta's gravity captured it into orbit. Vesta is the second most massive body in the asteroid belt,\nwith the giant Rheasilvia impact basin, about 500 km across, at its south pole"},
    // ユリシーズの極の上の時刻は、軌跡で太陽の緯度（自転軸は IAU の値）が最も高くなった時
    {"Ulysses", "199409130300", "Sun", true, "太陽の南極の上空", "above the Sun's south pole", "太陽の南極の上空に達した",
     "Over the Sun's south pole",
     "1994 年 9 月 13 日、太陽の南緯 80.2° の上空、太陽から 2.3 AU に達した。太陽の極の上を飛んだ初めての探査機。\n活動の極小期で、極の上には秒速 約 750 km の速い太陽風が吹いていた",
     "On 13 September 1994 it reached 80.2° south of the Sun's equator, 2.3 AU from the Sun: the first spacecraft to fly over\nthe Sun's poles. It was solar minimum, and fast solar wind of about 750 km/s streamed from the pole"},
    {"Hayabusa", nullptr, "Earth", false, "地球", "Earth", "地球の大気に突入", "Entering Earth's atmosphere",
     "2010 年 6 月 13 日 13:51 UTC（日本時間 22:51）、秒速 約 12 km で大気に入った。本体は燃え尽き、カプセルは\nオーストラリアのウーメラ砂漠に降りた。7 年、約 60 億 km の旅（軌跡のデータは高度 約 190 km まで）",
     "At 13:51 UTC on 13 June 2010 it hit the atmosphere at about 12 km/s. The spacecraft burned up; the capsule came down\nin the Woomera desert in Australia, after a 7-year journey of about 6 billion km (the trajectory data stops at about 190 km up)",
     "はやぶさ（地球への帰還）", "Hayabusa (return to Earth)", "地球への帰り道", "On the way home",
     "2003 年 5 月に打ち上げ、2005 年 11 月に小惑星イトカワに着地して試料を取った。旅はここ、2009 年 1 月の\n帰り道の途中から（往路とイトカワのそばは、使える質の軌跡が公開されていないので入れていない）",
     "Launched in May 2003, it touched down on asteroid Itokawa in November 2005 to collect samples. The voyage picks up here,\non the way home in January 2009 (no usable trajectory of the outbound trip or the stay at Itokawa has been published)"},
    // 天問 1 号の軌跡は有志の観測から求めたもので、火星を回る軌道に入る噴射を含まない（火星への最接近で旅を終える）
    {"Tianwen-1", "", "Mars", true, "火星", "Mars", "火星を回る軌道に入る", "Entering orbit around Mars",
     "2021 年 2 月 10 日 11:52 UTC、エンジンを噴いて減速し、火星を回る軌道に入った。5 月 14 日 23:18 UTC には着陸機が\nユートピア平原に降り、探査車「祝融」が走り出した（この軌跡は有志の観測から求めた非公式のもので、軌道に入る\n噴射を含まないので、火星に最も近づいた所で旅を終える）",
     "At 11:52 UTC on 10 February 2021 it fired its engine and was captured into orbit around Mars. At 23:18 UTC on 14 May\nits lander touched down on Utopia Planitia and the Zhurong rover drove off (this trajectory is an unofficial one derived from\nvolunteers' observations and does not include the capture burn, so the voyage ends at closest approach)"},
    {"Chandrayaan-3", nullptr, "Moon", false, "月", "the Moon", "月の南極域に着陸", "Landing near the Moon's south pole",
     "2023 年 8 月 23 日 12:33 UTC ごろ、南緯 69.4° の高地に着陸した。月の南極域への初めての着陸で、インドは\n月に軟着陸した 4 番目の国になった。探査車プラギャンが 約 100 m 走り、地表に硫黄があることを確かめた",
     "Around 12:33 UTC on 23 August 2023 it touched down on the highlands at 69.4° south: the first landing in the Moon's\nsouth polar region, making India the fourth country to soft-land on the Moon. The Pragyan rover drove about 100 m\nand confirmed sulphur in the soil"},
    // SLIM の着地の時刻・場所・姿勢は JAXA と Wikipedia から
    {"Vostok 1", "196104120753", "Earth", false, "地球へ帰還", "back on Earth", "ガガーリンが着地", "Gagarin lands",
     "10:53（モスクワ時間）、サラトフ州スメロフカ村の畑に降り立った。打ち上げから 106 分。農婦と孫娘が最初に出会った\n（パラシュートで降りたことは、当時は公表されなかった）",
     "At 10:53 Moscow time he touched down in a field near Smelovka in the Saratov region, 106 minutes after liftoff.\nA farm woman and her granddaughter were the first to meet him (that he landed by his own parachute was not disclosed then)",
     "ガガーリンの初飛行", "Gagarin's first flight"},
    {"Columbia STS-1", "198104141822", "Earth", false, "地球へ帰還", "back on Earth", "コロンビアが着陸", "Columbia lands",
     "4 月 14 日 18:21 UTC、カリフォルニア州エドワーズ空軍基地の乾いた湖に、時速 約 340 km で滑り込んだ。54 時間 21 分、\n地球を 37 周の旅だった（軌道から帰って、再び飛べる初めての宇宙船）",
     "At 18:21 UTC on 14 April it touched down at about 340 km/h on the dry lake at Edwards Air Force Base, California, after\n54 h 21 min and 37 orbits: the first spacecraft to come back from orbit able to fly again",
     "スペースシャトルの初飛行（STS-1）", "First Space Shuttle flight (STS-1)"},
    {"Venera 9", "197510220511", "Venus", false, "金星", "Venus", "金星の地表の、初めての写真", "The first pictures from the surface of Venus",
     "着地の 2 分後から、片方のカメラが足元の岩と、右上に地平線の写る帯の形の写真を送り始めた（もう片方は覆いが外れなかった）。\n地表は 約 460 ℃、90 気圧。母船が見えなくなるまで 53 分間、データを送り続けた",
     "Two minutes after landing one camera began sending a panorama of the rocks at its feet with the horizon in the corner\n(the other camera's cover never came off). At about 460 °C and 90 atmospheres it kept sending data for 53 minutes,\nuntil its mother ship moved out of range",
     "ベネラ9号（金星の着陸）", "Venera 9 (landing on Venus)", "金星まであと 2 日あまり", "Two days from Venus",
     "ソ連のベネラ 9 号は 1975 年 6 月 8 日にバイコヌールから打ち上げられ、金星へ来た。直径 2.4 m の球の中に着陸機が入っている\n（ここからの道は、公表された時刻・突入の角度・噴射の大きさから計算した推定）",
     "The Soviet Venera 9 left Baikonur on 8 June 1975. Its lander rides inside the 2.4 m sphere\n(from here on the path is an estimate computed from the published times, entry angle and burns)"},
    {"Sputnik 1", "195710042105", "Earth", false, "地球を 1 周", "once around the Earth", "世界が聞いた「ピッ、ピッ」", "\"Beep, beep\" heard around the world",
     "96 分で地球を 1 周し、発射場の受信所に再び信号が届いた。それを待ってから、成功が世界に伝えられた。\n電池は 3 週間もち、1958 年 1 月 4 日、大気に落ちて燃えつきた",
     "After 96 minutes it came round again and its signal returned to the launch site. Only then was the news given to the world.\nIts batteries lasted three weeks; it fell back and burned up on 4 January 1958",
     "スプートニク 1 号（世界初の人工衛星）", "Sputnik 1, the first satellite", "発射台の上で", "On the launch pad",
     "1957 年 10 月 4 日の深夜（現地時間）、バイコヌール。弾道ミサイル R-7 の先に、直径 58 cm、重さ 83.6 kg の球を載せた\n（ここからの道は、公表された時刻と軌道に合う推定）",
     "Late at night on 4 October 1957 (local time), Baikonur. An R-7 missile carries a 58 cm, 83.6 kg ball\n(the path from here is an estimate fitted to the published times and orbit)"},
    {"Hayabusa2 Capsule", "202012051755", "Earth", false, "ウーメラの夜空", "the night sky over Woomera", "ウーメラの砂漠に着地", "Landing in the Woomera desert",
     "日本時間 12 月 6 日 2 時 54 分。電波を頼りに着地点を割り出し、夜明け前の 4 時 47 分、ヘリコプターが見つけた。\n中には小惑星リュウグウの砂や石が 約 5.4 g 入っていた",
     "17:54 UTC. Guided by its radio beacon, a helicopter found it at 19:47 UTC, before dawn.\nInside were about 5.4 g of sand and pebbles from the asteroid Ryugu",
     "はやぶさ2 のカプセルの帰還", "Hayabusa2's capsule comes home", "はやぶさ2 から離れる", "Leaving Hayabusa2",
     "2020 年 12 月 5 日 05:30 UTC（日本時間 14:30）、地球まで 22 万 km。直径 40 cm、重さ 16 kg のカプセルを秒速 約 20 cm で放した。\nこの後はやぶさ2 は向きを変えて地球をかすめ、次の小惑星へ向かう",
     "5 December 2020, 05:30 UTC, 220,000 km from Earth. Hayabusa2 releases its 40 cm, 16 kg capsule at about 20 cm/s,\nthen changes course to skim past Earth toward its next asteroid"},
    {"Philae", "201411121732", "Churyumov-Gerasimenko", false, "彗星の表面", "the comet's surface", "彗星の上で止まる", "At rest on the comet",
     "17:31:17 UTC、最初の接地から 1 km あまり離れた「アビドス」で、横倒しに近い姿勢で止まった。\n崖の陰で日がほとんど当たらず、電池が切れるまでの 約 64 時間、観測を続けた。2016 年 9 月、ロゼッタの写真に姿が見つかった",
     "At 17:31:17 UTC it stopped at \"Abydos\", over 1 km from its first touchdown, tipped almost onto its side.\nIn the shade of a cliff it worked for about 64 hours until its battery ran out. Rosetta's camera found it in September 2016",
     "フィラエの彗星着陸", "Philae lands on a comet", "ロゼッタから離れる", "Leaving Rosetta",
     "2014 年 11 月 12 日 08:35 UTC。10 年かけて彗星に着いた探査機ロゼッタが、重さ 約 100 kg の着陸機フィラエを放した。\n核の中心から 22.6 km。エンジンは無く、7 時間かけてゆっくり落ちていく",
     "12 November 2014, 08:35 UTC. Ten years after launch, Rosetta lets go of its 100 kg lander Philae\n22.6 km from the centre of the comet. With no engine, it will fall slowly for seven hours"},
    {"Ingenuity", "", "Mars", false, "火星の空", "the sky of Mars", "地球の外での、初めての動力飛行", "The first powered flight on another world",
     "39.1 秒の飛行だった。高さ 約 3 m、その場で 約 95° 向きを変えて、降りた所は離昇した所から 5 cm しか離れていない。\n地球に記録が届いたのは 約 3 時間後。この後 2024 年 1 月までに、全部で 72 回飛んだ",
     "The flight lasted 39.1 seconds: up to about 3 m, a turn of some 95° on the spot, and down within 5 cm of where it began.\nThe data reached Earth about three hours later. By January 2024 it had flown 72 times",
     "インジェニュイティの初飛行（火星）", "Ingenuity's first flight (Mars)", "飛び立つ 1 分前", "One minute before liftoff",
     "2021 年 4 月 19 日、火星のジェゼロ・クレーター。重さ 1.8 kg のヘリコプターを、63 m 東から探査車パーシビアランスが見守る。\n空気の濃さは地球の 100 分の 1 ほどしかない",
     "19 April 2021, Jezero crater, Mars. The rover Perseverance watches the 1.8 kg helicopter from 63 m to the east.\nThe air is only about a hundredth as dense as on Earth"},
    {"Lunokhod 1", "", "Moon", false, "月の雨の海", "Mare Imbrium on the Moon", "ふたを開けて、太陽の光を受ける", "Opening the lid to the Sun",
     "おけの形の体のふたを開けると、内側の太陽電池に日が当たる。夜はふたを閉じ、放射性物質の熱で寒さをしのいだ。\n3 か月の予定が 10 か月あまり動き、10.5 km を走った（ふたを開ける速さは推定）",
     "The lid of its tub-shaped body opens and the solar cells inside face the Sun. At night it closed the lid and kept warm\nwith a radioactive heater. Planned for three months, it worked for more than ten and drove 10.5 km (lid speed estimated)",
     "ルノホート 1 号（月を走った初めての車）", "Lunokhod 1, the first rover on the Moon", "月へ降りる", "Coming down to the Moon",
     "1970 年 11 月 17 日、雨の海。ルナ 17 号が、重さ 756 kg の無人の車を載せて降りていく。高さ 20 m・秒速 2.5 m まで\n主エンジンで減速し、そこから小さいエンジン 2 基に替える（それより上の降り方は推定）",
     "17 November 1970, Mare Imbrium. Luna 17 descends with a 756 kg robot car on top. The main engine brakes to 2.5 m/s\nat 20 m, then two small engines take over (the descent above that is an estimate)"},
    {"SLIM", nullptr, "Moon", false, "月", "the Moon", "神酒の海の西に着陸", "Landing west of Mare Nectaris",
     "2024 年 1 月 19 日 15:20 UTC（日本時間 20 日 0:20）、シオリ・クレーターのそばに着陸し、日本は月に軟着陸した 5 番目の国に\nなった。目標の 100 m 以内に降りたが、降りる途中でエンジンのノズルが 1 つ外れ、接地の後に転んで、\nエンジンを上にした逆立ちの姿勢で止まり、太陽電池が西を向いた。\n直前に放した小型ロボット LEV-1・LEV-2（SORA-Q）が月面で動き、LEV-2 が逆立ちした SLIM を撮った",
     "At 15:20 UTC on 19 January 2024 it touched down beside the crater Shioli, making Japan the fifth country to soft-land on\nthe Moon. It came down within 100 m of its target, but lost an engine nozzle on the way, tumbled after touchdown and came\nto rest upside down, engines up, with its solar cells facing west. The small robots LEV-1 and LEV-2 (SORA-Q), released just before, worked on the surface and\nLEV-2 photographed the upturned SLIM"},
};
// 打ち上げ（ロケットが発射台を離れた）時刻 "YYYYMMDDhhmm[ss]"（UTC）。公開されている軌跡は、ロケットから離れた後の
// 数十分〜2 日後から始まるので、旅の出発のカードにこの時刻を出し、「出発から」もここから数える。
// 出典: JPL Horizons の各探査機の説明。無いものと Horizons の日付が違うボイジャー 1 号（9 月 6 日）は NASA の NSSDCA・
// ミッションのページ（ガリレオ・ユリシーズはスペースシャトルの発射の時刻）。マンガルヤーンの秒は推定
// （分までしか公表されていない。tools/probe_launch.py）
struct ProbeLaunch { const char* probe; const char* t; };
static const ProbeLaunch PROBE_LAUNCHES[] = {
    {"Pioneer 10", "197203030149"}, {"Pioneer 11", "197304060211"},
    {"Voyager 2", "19770820142944"}, {"Voyager 1", "19770905125601"},
    {"Galileo", "198910181653"}, {"Ulysses", "19901006114715"},
    {"NEAR Shoemaker", "19960217204317"}, {"Cassini", "199710150843"},
    {"Stardust", "19990207210415"}, {"Hayabusa", "200305090429"},
    {"Rosetta", "20040302071751"}, {"MESSENGER", "20040803061556"},
    {"Deep Impact", "20050112184708"}, {"New Horizons", "200601191900"},
    {"Dawn", "200709271134"}, {"Juno", "201108051625"},
    {"Hayabusa2", "20141203042204"}, {"OSIRIS-REx", "201609082305"},
    {"Parker Solar Probe", "201808120731"}, {"BepiColombo", "201810200145"},
    {"Lucy", "202110160934"}, {"DART", "20211124062102"},
    {"James Webb Space Telescope", "202112251220"}, {"JUICE", "202304141214"},
    {"Psyche", "20231013141943"}, {"Hera", "202410071452"},
    {"Mars Orbiter Mission", "20131105090830"}, {"Tianwen-1", "202007230441"}, {"Chandrayaan-3", "20230714090517"},
    {"Venera 9", "197506080237"}, {"SLIM", "20230906234211"}, {"Akatsuki", "20100520215822"},
    {"Venus Express", "20051109033334"}, {"MMX", "20261019194103"},
    {"Europa Clipper", "202410141606"},
};
static double ProbeLaunchT(const BodyDef& d) {
    for (const ProbeLaunch& l : PROBE_LAUNCHES)
        if (std::strcmp(l.probe, d.en) == 0)   // 秒まで分かるものは秒も
            return ParseDateDigits(std::string(l.t, 12)) + (std::strlen(l.t) == 14 ? std::atoi(l.t + 12) / 86400.0 : 0.0);
    return NAN;
}

static const VoyageGoal* FindVoyageGoal(const BodyDef& d) {
    for (const VoyageGoal& g : VOYAGE_GOALS)
        if (std::strcmp(g.probe, d.en) == 0) return &g;
    return nullptr;
}

// 2 番目からの区間: 延長ミッション（地球スイングバイ（試料のカプセルの分離）から次の目標まで）と、運用の終わりなどの
// 決まった時刻から始まる区間
struct VoyageLeg {
    const char* probe;
    const char* start;      // 出発にする地球への最接近の日付 "YYYYMMDD"（±3 日で探す）か、始まりの時刻 "YYYYMMDDhhmm"（UTC）
    const char* body;       // 目標の天体の英語名
    const char* nameJp;
    const char* nameEn;
    const char* startTitleJp;
    const char* startTitleEn;
    const char* startTextJp;
    const char* startTextEn;
    const char* endTitleJp;
    const char* endTitleEn;
    const char* endTextJp;
    const char* endTextEn;
    // 終わり: nullptr は目標の天体への到着か最接近、"" はデータの終わり（突入・着地）、"scene" は区間の最後の場面
    const char* end = nullptr;
};
static const VoyageLeg VOYAGE_LEGS[] = {
    {"Ulysses", "199409130300", "Sun", "ユリシーズ（太陽の両極を巡る）", "Ulysses (over both poles of the Sun)",
     "太陽の両極を巡る", "Over both poles of the Sun",
     "黄道面にほぼ垂直な軌道（傾き 79°）で太陽を 6.2 年で回り、南と北の極の上を交互に通る。\n11 年の太陽活動の周期の極小期・極大期・次の極小期に、3 回ずつ両極を巡った",
     "On an orbit tilted 79° to the ecliptic it circled the Sun every 6.2 years, passing over the south and north poles in turn:\nthree times each, at solar minimum, solar maximum and the next minimum of the 11-year cycle",
     "", "", "", "", "scene"},
    {"Hayabusa2", "20201205", "Torifune", "はやぶさ2（延長ミッション）", "Hayabusa2 (extended mission)",
     "カプセルを届けて延長ミッションへ", "Capsule delivered; on to the extended mission",
     "リュウグウの試料の入ったカプセルを分離してオーストラリアに届け、本体は地球をかすめて次の旅へ",
     "It released the capsule with the Ryugu samples, which landed in Australia, and swung past Earth on to its next voyage",
     "小惑星トリフネの近くを通過", "Flyby of asteroid Torifune",
     "延長ミッションで最初に近づく小惑星。このあと 2031 年に小惑星 1998 KY26 に着く予定",
     "The first asteroid of the extended mission; it is due to reach asteroid 1998 KY26 in 2031"},
    {"OSIRIS-REx", "20230924", "Apophis", "OSIRIS-APEX（延長ミッション）", "OSIRIS-APEX (extended mission)",
     "カプセルを届けて延長ミッションへ", "Capsule delivered; on to the extended mission",
     "ベンヌの試料の入ったカプセルを分離してユタ州に届け、本体は OSIRIS-APEX と名前を変えてアポフィスへ",
     "It released the capsule with the Bennu samples, which landed in Utah, and set off for Apophis as OSIRIS-APEX",
     "アポフィスに到着", "Arrived at Apophis",
     "2029 年 4 月 13 日に地球の中心から 3.8 万 km を通ったばかりのアポフィスに着き、\n地球の重力で表面や自転がどう変わったかを調べる",
     "It reaches Apophis just after its 13 April 2029 pass 38,000 km from Earth's center,\nto study how Earth's gravity changed its surface and spin"},
    {"Galileo", "200309201200", "Jupiter", "ガリレオ（運用の終わり）", "Galileo (end of mission)",
     "最後の周回", "The final orbit",
     "燃料が尽きる前に、地下に海があるかもしれないエウロパに将来ぶつかって\n地球の微生物で汚すことのないよう、木星の大気へ突入させた",
     "Before its propellant ran out, it was steered into Jupiter so that it could never crash into Europa,\nwhose subsurface ocean might harbour life, and contaminate it with microbes from Earth",
     "木星の大気に突入", "Plunge into Jupiter",
     "2003 年 9 月 21 日 18:57 UTC、大気に対して秒速 48.2 km で木星に突入し、14 年の運用を終えた。\n雲頂の 約 3,400 km 上から雲頂（1 気圧の高さ）までの最後の 約 2 分半は、2 体の軌道で延ばした推定",
     "At 18:57 UTC on 21 September 2003 it hit Jupiter's atmosphere at 48.2 km/s, ending 14 years of operations.\nThe last 2.5 minutes, from about 3,400 km above the cloud tops down to the 1-bar level, are a two-body extrapolation",
     ""},
    {"Cassini", "200412250130", "Titan", "カッシーニ（ホイヘンスのタイタン着陸）", "Cassini (Huygens lands on Titan)",
     "ホイヘンスを切り離す前", "Before releasing Huygens",
     "ESA の着陸機ホイヘンスは、カッシーニに付いて 7 年かけて土星まで来た。カッシーニはタイタンに\nぶつかる軌道に乗ってからホイヘンスを切り離し、3 日後に自分だけ軌道を変えた",
     "ESA's Huygens probe rode on Cassini for seven years to reach Saturn. Cassini lined up on a course\nthat would hit Titan, released Huygens, and three days later changed its own course",
     "", "", "", "", "scene"},
    {"Cassini", "201709120000", "Saturn", "カッシーニ（グランドフィナーレ）", "Cassini (Grand Finale)",
     "最後の周回", "The final orbit",
     "4 月からの「グランドフィナーレ」で、土星と環の間を 22 回くぐり抜けた。9 月 11 日のタイタンへの\n最後の接近で軌道が曲がり、土星の大気へ落ちる道に入った",
     "In the Grand Finale that began in April it dived 22 times through the gap between Saturn and its rings.\nA last distant pass by Titan on 11 September bent its path into Saturn's atmosphere",
     "土星の大気に突入", "Plunge into Saturn",
     "2017 年 9 月 15 日、最後まで大気を測って送りながら突入し、20 年の運用を終えた。軌跡のデータは雲頂の\n約 1,500 km 上までで、雲頂（1 気圧の高さ）までの最後の 約 6 分は 2 体の軌道で延ばした推定（実際の機体は途中で燃え尽きた）",
     "On 15 September 2017 it plunged in, sampling the atmosphere to the end, after 20 years of operations. The trajectory data stops\nabout 1,500 km above the cloud tops; the last 6 minutes down to the 1-bar level are a two-body extrapolation (the craft itself burned up on the way)",
     ""},
    {"Rosetta", "201609292050", "Churyumov-Gerasimenko", "ロゼッタ（運用の終わり）", "Rosetta (end of mission)",
     "彗星への降下を始める", "Starting the descent to the comet",
     "太陽から遠ざかって電気が足りなくなる前に、彗星の核に降ろして運用を終えることにした。\n高度 約 19 km から 14 時間かけて降り、最後まで間近の写真と測定を送った",
     "Before it drifted too far from the Sun to have enough power, it was set down on the comet's nucleus.\nIt descended from about 19 km over 14 hours, sending close-up images and measurements to the end",
     "彗星に着地", "Touchdown on the comet",
     "2016 年 9 月 30 日、マアト地域の「サイス」に秒速 約 90 cm で着地し、12 年の運用を終えた。\n2014 年 11 月に着陸機フィラエが降りたのも同じ核",
     "On 30 September 2016 it touched down at Sais in the Ma'at region at about 90 cm/s, ending 12 years of operations.\nIts lander Philae had come down on the same nucleus in November 2014",
     ""},
    {"NEAR Shoemaker", "200102121500", "Eros", "NEAR シューメーカー（エロスへの着地）", "NEAR Shoemaker (landing on Eros)",
     "エロスへの降下を始める", "Starting the descent to Eros",
     "1 年の観測を終え、着陸のために作られていない機体で、エロスに降りてみることにした。\n高度 約 35 km から 4 時間あまりで 5 回エンジンを噴いて降り、最後まで間近の写真を送った",
     "After a year of mapping, the team tried setting down on Eros a spacecraft never designed to land.\nFrom about 35 km up it fired its engine five times over four hours, sending close-up images to the end",
     "エロスに着地", "Touchdown on Eros",
     "2001 年 2 月 12 日 19:44 UTC、秒速 1.5〜1.8 m で着地した。小惑星への初めての着地で、その後 2 週間あまり\n地表からガンマ線で成分を測り続けた。機体は今もエロスの地表にある（このシミュレータでは軌跡と形のモデルの\nずれで、1 分ほど早く地表に着く）",
     "At 19:44 UTC on 12 February 2001 it touched down at 1.5 to 1.8 m/s, the first landing on an asteroid. For two more weeks\nit measured the surface composition with its gamma-ray spectrometer. It is still there today (here it reaches the surface\nabout a minute early, from the mismatch between the trajectory and the shape model)",
     ""},
    {"Stardust", "20060115", "Tempel 1", "スターダスト NExT（延長ミッション）", "Stardust-NExT (extended mission)",
     "カプセルを届けて延長ミッションへ", "Capsule delivered; on to the extended mission",
     "ヴィルト第 2 彗星の塵と星間の塵を入れたカプセルを分離してユタ州に届け、本体は地球をかすめて次の旅へ。\nカプセルは秒速 12.9 km で大気に入った。地球に戻った人工物で最も速い",
     "It released the capsule with dust from Wild 2 and from interstellar space, which landed in Utah, and swung past Earth\non to its next voyage. The capsule hit the atmosphere at 12.9 km/s, the fastest return of any human-made object",
     "テンペル第 1 彗星の核のそばを通過", "Flyby of Comet Tempel 1",
     "2011 年 2 月 15 日、核から 181 km を通った。2005 年にディープ・インパクトの衝突機がつくった\n直径 約 150 m のクレーターを撮った。同じ彗星を 2 回訪れた初めての例",
     "On 15 February 2011 it passed 181 km from the nucleus, photographing the crater about 150 m across\nleft by Deep Impact's impactor in 2005: the first return visit to a comet"},
    {"Deep Impact", "20071231", "Hartley 2", "EPOXI（延長ミッション）", "EPOXI (extended mission)",
     "地球スイングバイで延長ミッションへ", "On to the extended mission with an Earth flyby",
     "衝突機を見送った本体は、延長ミッション EPOXI として 3 回の地球スイングバイで向きを変え、\nハートレー第 2 彗星へ向かう。途中では望遠鏡で、恒星の前を横切る系外惑星も観測した",
     "Its impactor spent, the flyby craft became EPOXI and used three Earth flybys to head for Comet Hartley 2.\nOn the way its telescope also watched exoplanets crossing in front of their stars",
     "ハートレー第 2 彗星の核のそばを通過", "Flyby of Comet Hartley 2",
     "2010 年 11 月 4 日、核から 694 km を通った。長さ 2.2 km のピーナツのような形の核から、\n二酸化炭素のガスが氷のかけらを吹き飛ばしていた",
     "On 4 November 2010 it passed 694 km from the nucleus. From the 2.2 km peanut-shaped nucleus,\njets of carbon dioxide were blasting out chunks of ice"},
    {"Dawn", "201209050626", "Ceres", "ドーン（ケレスへ）", "Dawn (on to Ceres)", "ベスタを離れてケレスへ", "Leaving Vesta for Ceres",
     "1 年あまり回ったベスタを、イオンエンジンでゆっくり離れた。2 つの天体を回る初めての探査機になるため、\n小惑星帯で一番大きい準惑星ケレスへ 2 年半かけて向かう",
     "After more than a year at Vesta it spiralled slowly away on its ion engines, bound for the dwarf planet Ceres,\nthe largest body in the asteroid belt, to become the first spacecraft to orbit two worlds",
     "ケレスを回る軌道に入る", "Captured into orbit around Ceres",
     "2015 年 3 月 6 日、ケレスから 約 6 万 km の所で重力にとらえられ、準惑星を回る初めての探査機になった。\nオッカトル・クレーターの明るい点は、地下の塩水から残った炭酸ナトリウムだと分かった",
     "On 6 March 2015, about 60,000 km out, Ceres's gravity captured it: the first spacecraft to orbit a dwarf planet.\nThe bright spots in Occator crater turned out to be sodium carbonate left behind by briny water from below"},
    {"MESSENGER", "201504300000", "Mercury", "メッセンジャー（運用の終わり）", "MESSENGER (end of mission)",
     "最後の周回", "The final orbits",
     "燃料が尽き、太陽の重力に引かれて軌道の一番低い所がだんだん下がってきた。最後の数週間は、燃料タンクを\n押すためのヘリウムガスを噴いて高度を保ち、地表すれすれから観測を続けた",
     "With its propellant gone, the Sun's pull kept lowering the low point of its orbit. In the last weeks it vented the helium\nused to pressurize its tanks to stay up a little longer, observing from just above the surface",
     "水星に衝突", "Impact on Mercury",
     "2015 年 4 月 30 日 19:26 UTC、秒速 3.91 km で北緯 54° 付近の地表に衝突し、11 年の運用を終えた。直径 約 16 m の\nクレーターができたとみられる。地球からは見えない側だった（このシミュレータでは軌跡（JPL Horizons）と地形の高さの\nずれで、1 分ほど遅れて地表に着く）",
     "At 19:26 UTC on 30 April 2015 it struck the surface near 54°N at 3.91 km/s, ending 11 years of operations. It is thought\nto have made a crater about 16 m across, on the side of Mercury hidden from Earth (here it reaches the surface about\na minute late, from the mismatch between the trajectory from JPL Horizons and the terrain heights)",
     ""},
};

// 区間の中の場面（切り離しや、切り離した機体の突入・着地・通過）。follow: その機体を、場面の followSec 秒前（前の
// 場面の 2 秒後より前にはしない。続けて追う場面は大きな値にして前の場面からつなぐ）から追う。区間の最後の場面なら
// 旅の終わりまで、そうでなければ知らせを出す間
struct VoyageScene {
    const char* probe;
    int leg;
    const char* when;       // "YYYYMMDDhhmmss"（UTC）か "release:名前"（切り離した機体の軌跡の始まり）
    const char* body;       // 見る天体の英語名（nullptr: なし）
    const char* follow;     // 追う機体の英語名（nullptr: 旅の探査機）
    double followSec;
    const char* titleJp;
    const char* titleEn;
    const char* textJp;
    const char* textEn;
};
static const VoyageScene VOYAGE_SCENES[] = {
    {"Sputnik 1", 1, "19571004192834", "Earth", nullptr, 0, "宇宙時代の始まり", "The space age begins",
     "19:28:34 UTC に打ち上げ。補助ロケット 1 本の推力が遅れて機体が傾きかけたが、自動で止められる寸前に持ち直した",
     "Liftoff at 19:28:34 UTC. One strap-on was late to reach full thrust and the rocket began to tilt, recovering a split second before an automatic shutdown"},
    {"Sputnik 1", 1, "19571004193030", "Earth", nullptr, 0, "補助ロケットを切り離す", "Strap-on boosters separate",
     "116 秒後、4 本の補助ロケットが外へ開いて離れた。中央の機体のエンジンだけで、軌道まで加速を続ける",
     "At 116 seconds the four strap-ons swing outward and away. The core stage alone pushes on to orbit"},
    {"Sputnik 1", 1, "19571004193348", "Earth", nullptr, 0, "世界初の人工衛星", "The first satellite",
     "打ち上げの 314.5 秒後、ばねで押し出された。磨いた球から 4 本のアンテナが開き、20 MHz と 40 MHz で信号を出し始める。\n地上から肉眼で見えた光の点は、後ろを飛ぶ長さ 26 m の機体の方だった",
     "At 314.5 seconds springs push it free. Four antennas swing out from the polished ball, and it starts beeping at 20 and 40 MHz.\nThe moving light people saw with the naked eye was really the 26 m rocket stage flying behind"},
    {"Hayabusa2 Capsule", 1, "20201205172739", "Earth", nullptr, 0, "大気圏へ", "Reaching the atmosphere",
     "高さ 200 km。秒速 約 11.6 km、水平から 12° 下向きに飛び込む。弾道ミサイルの弾頭より速い",
     "200 km up, diving in at about 11.6 km/s, 12 degrees below the horizontal"},
    {"Hayabusa2 Capsule", 1, "20201205172848", "Earth", nullptr, 0, "火球になる", "A fireball",
     "高さ 約 60 km。前の空気は 1 万度を超え、シールドの表面は 約 3,000 K になる。\n地上からは金星より明るい 約 -5 等の流れ星に見え、53 秒間光った",
     "About 60 km up, the air ahead passes 10,000 degrees and the heat shield reaches about 3,000 K.\nFrom the ground it was a magnitude -5 meteor, brighter than Venus, glowing for 53 seconds"},
    {"Hayabusa2 Capsule", 1, "20201205173151", "Earth", nullptr, 0, "傘を開く", "Parachute out",
     "高さ 約 10 km で前後のシールドを捨て、十字の形の傘を開いた。試料の入った箱だけが、電波を出しながらゆっくり降りる",
     "About 10 km up it throws off both heat shields and opens a cross-shaped parachute.\nOnly the box with the samples drifts down, its radio beacon calling"},
    {"Philae", 1, "20141112084500", "Churyumov-Gerasimenko", nullptr, 0, "脚を開く", "Unfolding the legs",
     "08:45 から 09:01 にかけて、3 本の脚をゆっくり開いた。体の中の円盤を回して姿勢を保ち、体は 約 9 分で 1 回転する",
     "Between 08:45 and 09:01 it slowly unfolds its three legs. A spinning wheel inside keeps it steady as it turns once in about nine minutes"},
    {"Philae", 1, "20141112150000", "Churyumov-Gerasimenko", nullptr, 0, "彗星が近づく", "The comet draws near",
     "差し渡し 約 4 km の核が迫る。引力は地球の 1 万分の 1 ほど。落ちる速さは人が歩くくらい",
     "The nucleus, some 4 km across, fills the view. Its gravity is about a ten-thousandth of Earth's, and Philae falls at walking pace"},
    {"Philae", 1, "20141112153404", "Churyumov-Gerasimenko", nullptr, 0, "最初の接地、そして跳ねる", "Touchdown, and a bounce",
     "15:34:04 UTC、秒速 約 1 m で「アギルキア」に接地。ところが、体を留める銛が撃てず、押さえつけるガスも出なかった。\n秒速 約 38 cm で跳ね返り、2 時間近い大きなジャンプになる",
     "At 15:34:04 UTC it touched down at \"Agilkia\" at about 1 m/s. But its harpoons did not fire and its hold-down thruster failed.\nIt bounced off at about 38 cm/s, into a leap lasting nearly two hours"},
    {"Philae", 1, "20141112162000", "Churyumov-Gerasimenko", nullptr, 0, "くぼ地の縁に当たる", "Clipping a rim",
     "16:20 UTC ごろ、くぼ地の縁に当たったと考えられている。回り方が変わり、もう一度上がった\n（跳ねている間の道と体の向きは推定）",
     "Around 16:20 UTC it is thought to have struck the rim of a depression, changing its spin and sending it up again\n(its path and attitude during the bounces are estimates)"},
    {"Philae", 1, "20141112172526", "Churyumov-Gerasimenko", nullptr, 0, "2 回目の接地", "Second touchdown",
     "17:25:26 UTC。今度は秒速数 cm の小さな跳ね返りで、6 分後に止まる",
     "17:25:26 UTC. This time the bounce is only a few centimetres per second, and it comes to rest six minutes later"},
    {"Lunokhod 1", 1, "19701117034650", "Moon", nullptr, 0, "着陸", "Landing",
     "03:46:50 UTC、秒速 約 2 m で接地した。この後、まわりを写して、障害物が無いことを確かめる", "At 03:46:50 UTC it touched down at about 2 m/s. Next it photographed its surroundings to check that the way was clear"},
    {"Lunokhod 1", 1, "19701117062100", "Moon", nullptr, 0, "斜路を降ろす", "Lowering the ramps",
     "前と後ろの両方に斜路がある。片方に岩があっても、もう片方から降りられる（時刻と動きは推定）", "There are ramps at both ends, so a rock on one side would not trap the rover (time and motion estimated)"},
    {"Lunokhod 1", 1, "19701117062800", "Moon", nullptr, 0, "月面へ走り出す", "Driving onto the Moon",
     "06:28 UTC。地球から 5 人の乗員が、3 秒近く遅れて届く白黒の画像を見ながら操縦した（降りた向きは推定）", "06:28 UTC. A crew of five on Earth steered it by black-and-white pictures, with a delay of almost three seconds\n(the direction it drove off is an estimate)"},
    {"Lunokhod 1", 1, "19701117062840", "Moon", nullptr, 0, "初めてのわだち", "The first wheel tracks",
     "直径 51 cm の金網の車輪 8 つが、時速 0.8 km で進む。わだちは、今も月を回る探査機の写真に写っている", "Eight wire-mesh wheels 51 cm across roll at 0.8 km/h. The tracks can still be seen in pictures from lunar orbit"},
    {"Ingenuity", 1, "20210419073350", "Mars", nullptr, 0, "ローターを回す", "Spinning up the rotors",
     "直径 1.21 m の 2 組のローターを、互いに逆向きに回す。薄い空気で体を持ち上げるため、毎分 2,537 回転まで上げる\n（回り始める時刻は推定）",
     "Two rotors 1.21 m across turn in opposite directions. To lift off in such thin air they must reach 2,537 rpm\n(the moment they start is an estimate)"},
    {"Ingenuity", 1, "20210419073410", "Mars", nullptr, 0, "離昇", "Liftoff",
     "07:34:10 UTC、地面を離れた。秒速 1 m で上がり、高さ 約 3 m で止まる。すべて機体のコンピューターが操縦する",
     "At 07:34:10 UTC it left the ground, climbing at 1 m/s to hover about 3 m up, flown entirely by its own computer"},
    {"Ingenuity", 1, "20210419073421", "Mars", nullptr, 0, "その場で向きを変える", "Turning on the spot",
     "空中で止まったまま、5 秒かけて 約 95° 回る。南東からの風に、少し傾いて耐えている",
     "Hovering in place it turns some 95° in five seconds, leaning slightly into the wind from the southeast"},
    {"Ingenuity", 1, "20210419073445", "Mars", nullptr, 0, "降りる", "Coming down",
     "秒速 1 m でまっすぐ降り、そのままの速さで接地する", "It descends straight down at 1 m/s and keeps that speed to the ground"},
    {"Venera 9", 1, "19751020035400", "Venus", "Venera 9 Lander", 2, "着陸機を切り離す", "The lander separates",
     "大気に入る 2 日前、重さ 1,560 kg の球を切り離した。球はこのまま金星へ落ち、母船は 10 分後の噴射（秒速 247 m）で\n金星をかすめる道へ移る（10 分は推定）",
     "Two days before entry the 1,560 kg sphere separated. It fell on toward Venus, while the mother ship burned\n(247 m/s, here ten minutes later, an estimate) to miss the planet"},
    {"Venera 9", 1, "19751022035400", "Venus", "Venera 9 Lander", 600, "金星の大気に突入", "Entering the atmosphere of Venus",
     "高さ 125 km、秒速 10.7 km、水平から 20.5° の角度で大気に入った。最大で 約 170 G の力がかかり、\n1 分もたたないうちに秒速 約 250 m まで遅くなった（光の強さと色は推定）",
     "It hit the atmosphere 125 km up at 10.7 km/s, 20.5° below the horizontal. Deceleration peaked at about 170 g,\nand in under a minute it slowed to about 250 m/s (the brightness and colour of the glow are estimates)"},
    {"Venera 9", 1, "19751022035430", "Venus", "Venera 9 Lander", 1e+09, "パラシュートを開く", "Parachutes open",
     "高さ 65 km で球の上半分が外れ、減速用のパラシュートが開いた（傘の色と形は推定）",
     "At 65 km the top half of the sphere came away and a braking parachute opened (its colour and shape are estimates)"},
    {"Venera 9", 1, "19751022035508", "Venus", "Venera 9 Lander", 1e+09, "雲の中へ", "Into the clouds",
     "高さ 62 km で 3 つの主パラシュート（合わせて 180 m²）を開き、球の下半分を落とした。硫酸の雲の中を 約 20 分かけて降り、\n雲の濃さと光の強さを測った",
     "At 62 km three main parachutes (180 m² in all) opened and the lower half of the sphere dropped away. For about 20 minutes\nit sank through clouds of sulphuric acid, measuring their density and the light"},
    {"Venera 9", 1, "19751022041323", "Venus", "Venera 9 Lander", 1e+09, "パラシュートを捨てる", "Cutting the parachutes loose",
     "高さ 50 km、雲の底でパラシュートを切り離した。下の空気はとても濃いので、直径 2.1 m の円板だけでゆっくり落ちる。\n熱い大気の中にいる時間を短くするため",
     "At 50 km, the bottom of the clouds, it let the parachutes go. The air below is so thick that a 2.1 m disc was brake enough,\nand falling faster meant less time in the heat"},
    {"Venera 9", 1, "19751022050823", "Venus", "Venera 9 Lander", 1e+09, "金星に着陸", "Landing on Venus",
     "着地の輪で秒速 約 7 m の衝撃を受け止め、岩だらけの 約 20° の斜面に降りた（地球に届いたのは 5 分後の 5:13 UTC）。\nここで初めて、ほかの惑星の地表から写真が送られる（斜面の形と岩の並びは推定）",
     "Its crushable ring took the 7 m/s impact on a boulder-strewn slope of about 20° (the news reached Earth 5 minutes later,\nat 05:13 UTC). The first pictures from the surface of another planet would come from here (the lie of the slope and rocks is an estimate)"},
    {"Columbia STS-1", 1, "19810412120004", "Earth", nullptr, 0, "スペースシャトル、初めての打ち上げ", "The first Space Shuttle lifts off",
     "1981 年 4 月 12 日 12:00:04 UTC、ジョン・ヤングとロバート・クリッペンを乗せたコロンビアが上がった。白いタンクは初めの 2 回だけ",
     "At 12:00:04 UTC on 12 April 1981 Columbia lifted off with John Young and Robert Crippen. Only the first two tanks were painted white"},
    {"Columbia STS-1", 1, "19810412120210", "Earth", nullptr, 0, "固体ロケットを切り離す", "The solid rockets separate",
     "2 分 12 秒後、高さ 約 53 km で 2 本の固体ロケットが離れた",
     "At 2 min 12 s, about 53 km up, the two solid rockets fell away"},
    {"Columbia STS-1", 1, "19810412120850", "Earth", nullptr, 0, "外部タンクを切り離す", "The external tank separates",
     "8 分 34 秒後に主エンジンが止まり、その 18 秒後にタンクが離れた",
     "The main engines stopped at 8 min 34 s and the tank separated 18 s later"},
    {"Columbia STS-1", 1, "19810412141500", "Earth", nullptr, 0, "貨物室の扉を開く", "The payload bay doors open",
     "扉の内側の放熱板で熱を逃がす。高さ 約 245 km",
     "Radiators inside the doors shed the ship's heat. About 245 km up"},
    {"Columbia STS-1", 1, "19810414172750", "Earth", nullptr, 0, "軌道を離れる噴射", "The deorbit burn",
     "尾を前に向けて 160 秒噴射し、秒速 約 90 m 減速した",
     "Flying tail-first, a 160 s burn took about 90 m/s off its speed"},
    {"Columbia STS-1", 1, "19810414175300", "Earth", nullptr, 0, "大気圏に突入", "Into the atmosphere",
     "迎え角 40° で腹を前にして、秒速 約 7.4 km で大気に入った",
     "At a 40° angle of attack, belly first, it met the air at about 7.4 km/s"},
    {"Columbia STS-1", 1, "19810414181600", "Earth", nullptr, 0, "滑空して旋回する", "Gliding round to the runway",
     "エンジンを使わずに滑空し、滑走路へ向けて大きく回る",
     "Gliding without engines, it circles round to line up with the runway"},
    {"Columbia STS-1", 1, "19810414182030", "Earth", nullptr, 0, "車輪を出して着陸へ", "Wheels down for landing",
     "着陸の 19 秒ほど前に車輪を出した",
     "The wheels came down about 19 s before touchdown"},
    // ガガーリンのボストーク 1 号。時刻はモスクワ時間（UTC + 3 時間）で説明する。道は公表された軌道・時刻・減速の値から計算した推定
    {"Vostok 1", 1, "19610412060700", "Earth", nullptr, 0, "「パイェーハリ！（さあ行こう）」", "\"Poyekhali!\" (Off we go!)",
     "1961 年 4 月 12 日 9:07（モスクワ時間）、バイコヌールからユーリ・ガガーリン（27 歳）を乗せたボストーク 1 号が上がった。\n初めて人が宇宙へ向かう。ロケットは全長 約 38 m（飛行の道は、公表された軌道と時刻から計算した推定。発射台の細部と、腕の開く速さも推定）",
     "At 9:07 Moscow time on 12 April 1961, Vostok 1 lifted off from Baikonur with Yuri Gagarin, aged 27: the first human to head for\nspace. The rocket stood about 38 m tall (the path is an estimate computed from the published orbit and times; pad details are too)"},
    {"Vostok 1", 1, "19610412060859", "Earth", nullptr, 0, "補助ロケットを切り離す", "Strap-on boosters separate",
     "1 分 59 秒後、4 本の補助ロケットが燃え尽き、花が開くように離れた。中央の機体は燃え続ける",
     "At 1 min 59 s the four strap-on boosters burned out and fell away like opening petals. The core burned on"},
    {"Vostok 1", 1, "19610412060934", "Earth", nullptr, 0, "フェアリングを捨てる", "The fairing opens",
     "2 分 34 秒後、宇宙船を包むフェアリングが開いた。ガガーリンは足元の丸窓から地球を見た",
     "At 2 min 34 s the fairing opened, and Gagarin could see the Earth through the round window at his feet"},
    {"Vostok 1", 1, "19610412061159", "Earth", nullptr, 0, "第 3 段に点火", "The third stage takes over",
     "4 分 59 秒後、中央の機体を切り離し、第 3 段（ブロック E）が 6 分あまり燃える",
     "At 4 min 59 s the core dropped away and the third stage, Block E, burned for just over six minutes"},
    {"Vostok 1", 1, "19610412061828", "Earth", nullptr, 0, "人類初の軌道飛行", "The first human in orbit",
     "9:18、第 3 段から離れ、高さ 約 180〜330 km の軌道に入った。無重力でも飲み食いし、書き物ができることを確かめた。\n操縦は地上と自動の装置が受け持ち、手動の操作は暗証番号で封じてあった",
     "At 9:18 Vostok 1 left its third stage in an orbit about 180 to 330 km high. Gagarin ate, drank and wrote in weightlessness.\nAutomatic systems flew the ship; the manual controls were locked behind a code"},
    {"Vostok 1", 1, "19610412070200", "Earth", nullptr, 0, "軌道のいちばん高い所", "The top of the orbit",
     "高さ 約 330 km。太平洋の夜を抜け、南大西洋で日の出を迎える",
     "About 330 km up. After the night over the Pacific, sunrise comes over the South Atlantic"},
    {"Vostok 1", 1, "19610412072548", "Earth", nullptr, 0, "帰還の逆噴射", "Retrofire",
     "10:25、アフリカ西岸の沖の上空で約 40 秒噴射し、秒速 132 m 減速した。噴射が終わると、宇宙船は 1 秒に 30° の速さで\n回り始めた（噴射の向きは、着地点に合うように計算した推定）",
     "At 10:25, off the west coast of Africa, a burn of about 40 s took 132 m/s off its speed. When it ended the ship began to spin\nat 30° per second (the direction of the burn is an estimate, computed to match the landing point)"},
    {"Vostok 1", 1, "19610412073530", "Earth", nullptr, 0, "機械船がようやく離れる", "The service module finally lets go",
     "すぐに離れるはずの機械船が電線でつながったままになり、10 分ほど一緒に回りながら落ちた。\n10:35 ごろ、大気の熱で電線が切れてカプセルが自由になった",
     "The service module should have separated at once but stayed attached by a bundle of wires, and the two tumbled together for\nabout ten minutes until the heat of the atmosphere burned the wires through at about 10:35"},
    {"Vostok 1", 1, "19610412073930", "Earth", nullptr, 0, "大気圏に突入", "Through the atmosphere",
     "球形のカプセルは炎に包まれ、ガガーリンは体重の 8 倍ほどの力を受けた。後に「私は火の玉の中にいた」と語っている",
     "Flames wrapped the round capsule and Gagarin felt about eight times his weight. He later said he had been inside a ball of fire"},
    {"Vostok 1", 1, "19610412074427", "Earth", nullptr, 0, "高度 7 km で脱出", "Ejecting at 7 km",
     "カプセルの着地は人には激しすぎるので、高度 7 km でハッチを飛ばし、座席ごと脱出した。\nここからカプセルとガガーリンは別々に降りる（パラシュートの開き方と色は推定）",
     "The capsule hit the ground too hard for a person, so at 7 km the hatch blew off and he ejected in his seat.\nFrom here he and the capsule came down separately (how the parachutes opened, and their colours, are estimates)"},
    {"Vostok 1", 1, "19610412074924", "Earth", "Vostok 1 Capsule", 90, "カプセルが着地", "The capsule lands",
     "空のカプセルは大きなパラシュートで、ガガーリンより先に、約 1.5 km 離れた所に降りた",
     "The empty capsule came down under its large parachute ahead of Gagarin, about 1.5 km away"},
    {"Ulysses", 2, "19950731070000", "Sun", nullptr, 0, "太陽の北極の上空に", "Over the Sun's north pole",
     "1995 年 7 月 31 日、北緯 80.2° に達した。3 月の近日点のまわりで、南極から北極まで 1 年足らずで駆け抜けた。\n極小期の太陽風は、赤道の近くは遅く、緯度が 約 20° より高い所ではどこでも秒速 約 750 km だった",
     "On 31 July 1995 it reached 80.2° north. Around perihelion in March it swept from the south pole to the north in under a year.\nAt solar minimum the wind was slow near the equator but about 750 km/s everywhere above about 20° latitude"},
    {"Ulysses", 2, "20001123220000", "Sun", nullptr, 0, "2 周目: 太陽の南極の上空に", "Second orbit: over the south pole",
     "2000 年 11 月、活動の極大期に南極の上へ戻った。極の上にも遅く乱れた太陽風が吹き、極の磁場は\n向きが入れ替わる途中だった",
     "In November 2000 it returned over the south pole at solar maximum. Slow, disturbed wind blew even over the pole,\nand the polar magnetic field was in the middle of reversing"},
    {"Ulysses", 2, "20011011050000", "Sun", nullptr, 0, "2 周目: 太陽の北極の上空に", "Second orbit: over the north pole",
     "2001 年 10 月、北極の上へ。太陽の磁場の南北の向きが、6 年前とは入れ替わっていた", 
     "In October 2001 it passed over the north pole. The Sun's magnetic field had flipped since its visit six years earlier"},
    {"Ulysses", 2, "20070207010000", "Sun", nullptr, 0, "3 周目: 太陽の南極の上空に", "Third orbit: over the south pole",
     "2007 年 2 月、次の極小期に南極の上へ。極の速い太陽風は 12 年前と同じように吹いていたが、\n圧力は 約 20% 低かった",
     "In February 2007, at the next solar minimum, it was over the south pole again. Fast wind streamed from the pole as\n12 years before, but its pressure was about 20% lower"},
    {"Ulysses", 2, "20080113100000", "Sun", nullptr, 0, "3 周目: 太陽の北極の上空に", "Third orbit: over the north pole",
     "2008 年 1 月、最後の北極の上の通過。3 周で太陽の両極を 3 回ずつ巡った",
     "January 2008 brought its last pass over the north pole, completing three visits to each pole"},
    {"Ulysses", 2, "20090630201500", "Sun", nullptr, 0, "運用の終わり", "End of mission",
     "原子力電池の出力が年々落ち、燃料のヒドラジンが凍るおそれが出てきた。予定の 5 年を大きく超える\n18 年あまり働き、2009 年 6 月 30 日 20:15 UTC に送信機を切った。今も太陽の極を巡る軌道を回っている\n（運用の後の位置は、最後の軌道のまま回るとした推定）",
     "As its RTG's output declined year by year, its hydrazine fuel was in danger of freezing. After more than 18 years,\nfar beyond its planned 5, its transmitter was switched off at 20:15 UTC on 30 June 2009. It still circles over the Sun's poles\n(its position after the mission is an estimate assuming its last orbit continues)"},
    {"Hayabusa", 1, "20100613105100", "Earth", nullptr, 0, "カプセルを切り離す", "Capsule released",
     "地球から 約 7 万 km、日本時間 19:51 に、イトカワの微粒子が入ったカプセルを切り離した。カプセルの軌跡の\nデータは無いので、ここでは本体だけを描いている（カプセルは本体とほぼ同じ道で大気に入った）",
     "About 70,000 km from Earth, at 19:51 JST, it released the capsule holding grains from Itokawa. There is no trajectory\ndata for the capsule, so only the spacecraft is shown (the capsule entered the atmosphere on almost the same path)"},
    {"Galileo", 1, "release:Galileo Probe", "Galileo Probe", nullptr, 0, "大気圏突入機を切り離す", "Atmospheric probe released",
     "木星に着く 5 か月前に大気圏突入機を切り離した。突入機はそのまま木星へ向かい、本体は 2 週間後に\nエンジンを噴いて木星を回る軌道へ向かう道に移った（切り離しの直後の 2 日は、別々に求めた二つの軌跡の\n15 km の違いを本体の位置に寄せてつないでいる）",
     "Five months before arrival it released its atmospheric probe, which flew on toward Jupiter; two weeks later\nthe orbiter fired its engine to head for orbit instead (for the first two days the 15 km difference between\nthe two separately reconstructed trajectories is blended out toward the orbiter's position)"},
    {"Galileo", 1, "19951207220444", "Jupiter", "Galileo Probe", 300, "大気圏突入機が木星に突入", "The probe enters Jupiter's atmosphere",
     "秒速 47.6 km で大気に入り、前面シールドで減速してパラシュートを開いた。\n58 分間、大気の成分や風を測り、上空の本体へ送り続けた",
     "It hit the atmosphere at 47.6 km/s, slowed behind its heat shield and opened its parachute.\nFor 58 minutes it measured the composition and winds and relayed them to the orbiter overhead"},
    {"Cassini", 2, "release:Huygens", "Huygens", nullptr, 0, "ホイヘンスを切り離す", "Huygens released",
     "2004 年 12 月 25 日、ホイヘンスを切り離した。回転して姿勢を保ちながら、\n20 日かけて 約 400 万 km 先のタイタンへ惰性で飛ぶ",
     "On 25 December 2004 Huygens separated. Spinning to hold its attitude,\nit coasted for 20 days to Titan, about 4 million km away"},
    {"Cassini", 2, "20050114090553", "Titan", "Huygens", 300, "タイタンの大気に突入", "Entering Titan's atmosphere",
     "高度 1,270 km、秒速 約 6 km で大気に入り、前面シールドで減速した。大気に入るまでの道は\nJPL Horizons の予測の軌道、ここからは降下の再構成（DTWG）",
     "It entered the atmosphere at 1,270 km altitude at about 6 km/s, braking behind its heat shield. The path up to here is\nJPL Horizons' predicted trajectory; from here on it follows the reconstructed descent (DTWG)"},
    {"Cassini", 2, "20050114091023", "Titan", "Huygens", 1e9, "パラシュートを開く", "Parachute deployed",
     "直径 8.3 m の主パラシュートを開いて前面シールドを外し、15 分後に直径 3 m の\n安定用パラシュートに替えて、2 時間半かけて降りた",
     "It opened its 8.3 m main parachute and dropped the heat shield, then 15 minutes later\nswitched to a 3 m stabilizer parachute for the 2.5-hour descent"},
    {"Cassini", 2, "20050114113811", "Titan", "Huygens", 1e9, "タイタンに着陸", "Landing on Titan",
     "秒速 約 4.5 m で、凍った小石の散らばる平地に降りた。地球から最も遠い天体への着陸。\n着地の後も 72 分間データを送り続けた",
     "It touched down at about 4.5 m/s on a plain strewn with icy pebbles, the most distant landing ever made.\nIt kept sending data for 72 minutes after landing"},
    {"DART", 1, "release:LICIACube", "LICIACube", nullptr, 0, "LICIACube を切り離す", "LICIACube released",
     "衝突の 15 日前に、イタリア宇宙機関の小型衛星 LICIACube を切り離した。\n衝突の後にディモルフォスのそばを通り、噴き出したちりを撮る",
     "Fifteen days before impact it released LICIACube, a small satellite of the Italian Space Agency,\nto fly past Dimorphos after the impact and photograph the debris"},
    {"DART", 1, "20220926231711", "Dimorphos", "LICIACube", 600, "LICIACube がディモルフォスのそばを通過", "LICIACube flies past Dimorphos",
     "衝突の 約 3 分後、ディモルフォスから 57.7 km を通り、衝突で噴き出したちりが広がる様子を撮った\n（このシミュレータのディモルフォスは公転の位置が近似なので、ここでの距離は少し違う）",
     "About 3 minutes after the impact it passed 57.7 km from Dimorphos, photographing the plume of debris thrown out\nby the impact (Dimorphos's orbital position is approximate in this simulator, so the distance here differs slightly)"},
    {"Deep Impact", 1, "release:Deep Impact Impactor", "Deep Impact Impactor", nullptr, 0, "衝突機を切り離す", "Impactor released",
     "衝突の 24 時間前に、重さ 372 kg の衝突機を切り離した。本体は 12 分後にエンジンを噴いて減速し、\n衝突の 14 分後に核から 約 500 km を通る道に移った（切り離しの直後の 2 時間あまりは、別々に求めた\n二つの軌跡の 0.4 km の違いを本体の位置に寄せてつないでいる）",
     "24 hours before impact it released the 372 kg impactor. Twelve minutes later the flyby craft fired its engine to slow down,\nso as to pass about 500 km from the nucleus 14 minutes after the impact (for the first two hours or so the 0.4 km\ndifference between the two separately reconstructed trajectories is blended out toward the flyby craft's position)"},
    {"Deep Impact", 1, "20050704054433", "Tempel 1", "Deep Impact Impactor", 300, "衝突機がテンペル第 1 彗星に衝突",
     "The impactor hits Tempel 1",
     "最後の 1 時間半に 3 回、自分のカメラで核を見ながら軌道を直し、秒速 10.3 km で衝突した。噴き上がった\n細かい塵から、核の表面が粉のような物質で覆われていることが分かった（軌跡のデータは表面の 約 3 km 手前まで）",
     "In its last 90 minutes it steered itself three times, watching the nucleus with its own camera, and struck at 10.3 km/s.\nThe fine dust thrown up showed the surface was covered in powdery material (the trajectory data stops about 3 km short of the surface)"},
    // マンガルヤーン・チャンドラヤーン 3 号の噴射の時刻は、軌跡の加速度から 2 体の重力の分を引いた残りが表れた時（ISRO の
    // 発表の時刻と 1 分以内で合う）
    // マンガルヤーンの打ち上げ: 時刻・高度・慣性速度は ISRO の打ち上げ資料の表（計画）。打ち上げの秒は推定。切り離しの場面は 3 秒前から
    {"Mars Orbiter Mission", 1, "20131105090830", "Earth", nullptr, 0, "シュリーハリコータから打ち上げ", "Liftoff from Sriharikota",
     "2013 年 11 月 5 日 14:38（インド時間）、PSLV ロケット C25 号機がサティシュ・ダワン宇宙センターの第 1 射点から上がった。\n"
     "全長 44.4 m。固体の第 1 段と補助ロケット 4 本で離昇し、約 25 秒後に残りの 2 本も点く。東南東（方位角 104°）へ飛ぶ\n"
     "（打ち上げの秒と、探査機が離れるまでの細かい道は、公表されている高さ・速さと計算から作った推定）",
     "At 14:38 India time on 5 November 2013, PSLV-C25 lifted off from the First Launch Pad at the Satish Dhawan Space Centre.\n"
     "It stood 44.4 m tall. Its solid first stage and four strap-ons lit on the pad, the other two about 25 s later; it flew east-southeast, azimuth 104°\n"
     "(the exact second of liftoff and the detailed path until separation are estimates computed from published altitudes and speeds)"},
    {"Mars Orbiter Mission", 1, "20131105090937", "Earth", nullptr, 0, "補助ロケットを切り離す", "Strap-on separation",
     "地上で点火した補助ロケット 4 本を、打ち上げの 1 分 10 秒後に切り離した（高さ 約 24 km、秒速 1.4 km）。\n"
     "空中で点火した 2 本は 1 分 32 秒後に離れる（どの 2 本が後から点くかと、離れていく動きは推定）",
     "The four strap-ons lit on the ground were dropped 1 min 10 s after liftoff (about 24 km up, at 1.4 km/s).\n"
     "The two lit in flight follow at 1 min 32 s (which two light later, and the way they all drift away, are estimates)"},
    {"Mars Orbiter Mission", 1, "20131105091019", "Earth", nullptr, 0, "第 1 段を切り離す", "First stage separation",
     "1 分 53 秒後、燃え尽きた第 1 段を切り離した（高さ 約 58 km、秒速 2.4 km）。\n"
     "すぐに第 2 段のヴィカースエンジンが点く。常温で保存できる液体の燃料を使う",
     "At 1 min 53 s the spent first stage was dropped (about 58 km up, at 2.4 km/s).\n"
     "The second stage's Vikas engine, which burns liquid propellants storable at room temperature, lit at once"},
    {"Mars Orbiter Mission", 1, "20131105091148", "Earth", nullptr, 0, "フェアリングを開く", "Fairing separation",
     "3 分 22 秒後、高さ 約 113 km で、探査機を包んでいた直径 3.2 m のフェアリングを 2 つに割って捨てた。\n"
     "アンテナと太陽電池は、まだたたんである（割れて離れていく動きと、たたみ方の細部は推定）",
     "At 3 min 22 s, about 113 km up, the 3.2 m wide fairing around the spacecraft split in two and fell away.\n"
     "Its antenna and solar panels were still folded (how the halves drift away and the folding details are estimates)"},
    {"Mars Orbiter Mission", 1, "20131105091251", "Earth", nullptr, 0, "第 2 段を切り離す", "Second stage separation",
     "4 分 25 秒後、高さ 約 132 km、秒速 5.4 km で第 2 段を切り離した。固体の第 3 段が点き、2 分ほどで\n"
     "秒速 7.7 km まで加速する（第 3 段が燃え終わる時刻は推定）",
     "At 4 min 25 s, about 132 km up and at 5.4 km/s, the second stage was dropped. The solid third stage lit and in\n"
     "about two minutes took it to 7.7 km/s (when the third stage burned out is an estimate)"},
    {"Mars Orbiter Mission", 1, "20131105091810", "Earth", nullptr, 0, "第 3 段を切り離す", "Third stage separation",
     "9 分 44 秒後、高さ 約 195 km で第 3 段を切り離した。ここから 25 分あまり、エンジンを噴かずに飛ぶ。\n"
     "ふつうの PSLV は 約 20 分で衛星を離すが、火星へ向かう道に合う場所で最後の噴射をするため、今回は長く待つ",
     "At 9 min 44 s, about 195 km up, the third stage was dropped. It then coasted for over 25 minutes without thrust,\n"
     "(most PSLV flights release their satellites within about 20 minutes) so that the last burn came at the right place for Mars"},
    {"Mars Orbiter Mission", 1, "20131105094327", "Earth", nullptr, 0, "第 4 段の噴射", "Fourth stage burn",
     "35 分後、太平洋の上空で第 4 段の 2 基のエンジンを点け、8 分 39 秒かけて秒速 9.8 km まで加速した。\n"
     "目標は高さ 250 × 23,500 km の長円の軌道",
     "At 35 min, over the Pacific, the two engines of the fourth stage lit and burned for 8 min 39 s, reaching 9.8 km/s.\n"
     "The target was an elliptical orbit 250 by 23,500 km high"},
    {"Mars Orbiter Mission", 1, "20131105095244", "Earth", nullptr, 0, "マンガルヤーンを分離", "Mangalyaan separates",
     "44 分 17 秒後、高さ 約 380 km で探査機が第 4 段から離れ、地球を回る長円の軌道に入った。\n"
     "ここからは公開されている軌跡（離れた後の向きの変え方と、アンテナと太陽電池を開く時刻は推定）",
     "At 44 min 17 s, about 380 km up, the spacecraft separated from the fourth stage into an elliptical orbit around Earth.\n"
     "From here the trajectory is the published one (how it turns afterwards and when it opens its antenna and panels are estimates)"},
    {"Mars Orbiter Mission", 1, "20131130191900", "Earth", nullptr, 0, "火星へ向かう噴射", "Burn for Mars",
     "地球を回りながら、近地点でエンジンを噴くたびに遠地点を高さ 約 19 万 km まで上げてきた。11 月 30 日 19:19 UTC\n（インド時間 12 月 1 日 0:49）から 23 分の 6 回目の噴射で、地球を離れて火星へ向かう道に乗った",
     "Circling Earth, it had raised its apogee to about 190,000 km with a burn at each perigee. A sixth burn of 23 minutes\nfrom 19:19 UTC on 30 November (00:49 on 1 December in India) sent it away from Earth on the way to Mars"},
    // ボイジャーの打ち上げ: 時刻は実績値、高さと速さは tools/probe_launch.py の計算（推定）。切り離しの場面は 3 秒前から
    {"Voyager 2", 1, "19770820142944", "Earth", nullptr, 0, "発射施設 41 から打ち上げ", "Liftoff from Launch Complex 41",
     "1977 年 8 月 20 日 14:29:44 UTC、タイタン IIIE・セントール ロケットがケープカナベラルの発射施設 41 から上がった。\n"
     "全長 48.8 m。2 本の固体ロケットだけで離昇し、東南東（方位角 108°）へ飛ぶ\n"
     "（探査機がロケットから離れるまでの細かい道は、公表されている時刻と重さ、推力から計算した推定）",
     "At 14:29:44 UTC on 20 August 1977, a Titan IIIE-Centaur lifted off from Launch Complex 41 at Cape Canaveral.\n"
     "The 48.8 m tall rocket left the pad on its two solid boosters alone, flying east-southeast, azimuth 108°\n"
     "(the detailed path until separation is an estimate computed from the published times, weights and thrust)"},
    {"Voyager 2", 1, "19770820143143", "Earth", nullptr, 0, "固体ロケットを切り離す", "Solid rocket separation",
     "燃え尽きた固体ロケット 2 本を、約 2 分 2 秒後に切り離した（高さ 約 41 km、秒速 1.7 km。高さと速さは推定）。\n"
     "その 約 11 秒前から、第 1 段の液体エンジンが燃え始めている",
     "The two spent solid rockets were dropped about 2 min 2 s after liftoff (about 41 km up, at 1.7 km/s; both are estimates).\n"
     "The liquid-fuelled first stage had lit about 11 s earlier"},
    {"Voyager 2", 1, "19770820143356", "Earth", nullptr, 0, "第 1 段とフェアリングを捨てる", "First stage and shroud drop away",
     "約 4 分 15 秒後、第 2 段が点くと同時に第 1 段を切り離し、その 約 12 秒後に直径 4.3 m のフェアリングを 2 つに割って捨てた。\n"
     "中には、ブームを後ろへ折りたたんだ ボイジャー 2 号 が載っている（離れていく動きは推定）",
     "At about 4 min 15 s the second stage lit and the first stage fell away; about 12 s later the 4.3 m wide shroud split in two.\n"
     "Inside rode Voyager 2 with its booms folded back (how the parts drift away is an estimate)"},
    {"Voyager 2", 1, "19770820143729", "Earth", nullptr, 0, "セントールに点火", "Centaur takes over",
     "約 7 分 48 秒後に第 2 段を切り離し、液体水素と液体酸素で動く上段セントールの 2 基のエンジンが点いた。\n"
     "約 101 秒噴いて、高さ 約 167 km の、地球を回る待機軌道に入った",
     "The second stage was dropped at about 7 min 48 s, and the two engines of the Centaur upper stage, burning liquid hydrogen and oxygen, lit.\n"
     "They ran for about 101 s to reach a parking orbit some 167 km up"},
    {"Voyager 2", 1, "19770820152211", "Earth", nullptr, 0, "木星へ向かう噴射", "The burn for Jupiter",
     "待機軌道を 約 43 分回った後、インド洋の東の上空でセントールが再び点火した。\n"
     "5 分半あまりの噴射で、地球の重力を振り切る速さになった",
     "After about 43 minutes in the parking orbit, the Centaur lit again over the eastern Indian Ocean.\n"
     "A burn of just over five and a half minutes took it past escape speed"},
    {"Voyager 2", 1, "19770820153039", "Earth", nullptr, 0, "推進モジュールで最後の加速", "Final kick from the propulsion module",
     "約 1 時間 1 分後、ボイジャー 2 号 がセントールから離れ、16 秒後に自分の固体モーターに点火した。\n"
     "42 秒で秒速 約 2 km を足し、木星へ届く速さになった（向きは推定）",
     "At about 1 h 1 min Voyager 2 left the Centaur, and 16 s later it fired its own solid motor.\n"
     "In 42 s the motor added about 2 km/s, enough to reach Jupiter (the attitude is an estimate)"},
    {"Voyager 2", 1, "19770820154258", "Earth", nullptr, 0, "推進モジュールを切り離す", "Propulsion module separation",
     "燃え尽きた推進モジュールを、約 1 時間 13 分後に切り離した。ここからは公開されている軌跡。\n"
     "ブームとアンテナはこの頃までに広げている（ここでは切り離しの 2 分後に広げた形になる）",
     "The spent propulsion module was dropped about 1 h 13 min after liftoff. From here the trajectory is the published one.\n"
     "The booms and antennas were deployed around this time (here they appear two minutes after the separation)"},
    {"Voyager 1", 1, "19770905125601", "Earth", nullptr, 0, "発射施設 41 から打ち上げ", "Liftoff from Launch Complex 41",
     "1977 年 9 月 5 日 12:56:01 UTC、タイタン IIIE・セントール ロケットがケープカナベラルの発射施設 41 から上がった。\n"
     "全長 48.8 m。2 本の固体ロケットだけで離昇し、ほぼ真東（方位角 92°）へ飛ぶ\n"
     "（探査機がロケットから離れるまでの細かい道は、公表されている時刻と重さ、推力から計算した推定）",
     "At 12:56:01 UTC on 5 September 1977, a Titan IIIE-Centaur lifted off from Launch Complex 41 at Cape Canaveral.\n"
     "The 48.8 m tall rocket left the pad on its two solid boosters alone, flying almost due east, azimuth 92°\n"
     "(the detailed path until separation is an estimate computed from the published times, weights and thrust)"},
    {"Voyager 1", 1, "19770905125801", "Earth", nullptr, 0, "固体ロケットを切り離す", "Solid rocket separation",
     "燃え尽きた固体ロケット 2 本を、約 2 分 3 秒後に切り離した（高さ 約 39 km、秒速 1.8 km。高さと速さは推定）。\n"
     "その 約 11 秒前から、第 1 段の液体エンジンが燃え始めている",
     "The two spent solid rockets were dropped about 2 min 3 s after liftoff (about 39 km up, at 1.8 km/s; both are estimates).\n"
     "The liquid-fuelled first stage had lit about 11 s earlier"},
    {"Voyager 1", 1, "19770905130020", "Earth", nullptr, 0, "第 1 段とフェアリングを捨てる", "First stage and shroud drop away",
     "約 4 分 22 秒後、第 2 段が点くと同時に第 1 段を切り離し、その 約 10 秒後に直径 4.3 m のフェアリングを 2 つに割って捨てた。\n"
     "中には、ブームを後ろへ折りたたんだ ボイジャー 1 号 が載っている（離れていく動きは推定）",
     "At about 4 min 22 s the second stage lit and the first stage fell away; about 10 s later the 4.3 m wide shroud split in two.\n"
     "Inside rode Voyager 1 with its booms folded back (how the parts drift away is an estimate)"},
    {"Voyager 1", 1, "19770905130352", "Earth", nullptr, 0, "セントールに点火", "Centaur takes over",
     "約 7 分 54 秒後に第 2 段を切り離し、液体水素と液体酸素で動く上段セントールの 2 基のエンジンが点いた。\n"
     "約 109 秒噴いて、高さ 約 167 km の、地球を回る待機軌道に入った",
     "The second stage was dropped at about 7 min 54 s, and the two engines of the Centaur upper stage, burning liquid hydrogen and oxygen, lit.\n"
     "They ran for about 109 s to reach a parking orbit some 167 km up"},
    {"Voyager 1", 1, "19770905134918", "Earth", nullptr, 0, "木星へ向かう噴射", "The burn for Jupiter",
     "待機軌道を 約 43 分回った後、インド洋の東の上空でセントールが再び点火した。\n"
     "5 分半あまりの噴射で、地球の重力を振り切る速さになった",
     "After about 43 minutes in the parking orbit, the Centaur lit again over the eastern Indian Ocean.\n"
     "A burn of just over five and a half minutes took it past escape speed"},
    {"Voyager 1", 1, "19770905135743", "Earth", nullptr, 0, "推進モジュールで最後の加速", "Final kick from the propulsion module",
     "約 1 時間 2 分後、ボイジャー 1 号 がセントールから離れ、17 秒後に自分の固体モーターに点火した。\n"
     "45 秒で秒速 約 2 km を足し、木星へ届く速さになった（向きは推定）",
     "At about 1 h 2 min Voyager 1 left the Centaur, and 17 s later it fired its own solid motor.\n"
     "In 45 s the motor added about 2 km/s, enough to reach Jupiter (the attitude is an estimate)"},
    {"Voyager 1", 1, "19770905141003", "Earth", nullptr, 0, "推進モジュールを切り離す", "Propulsion module separation",
     "燃え尽きた推進モジュールを、約 1 時間 14 分後に切り離した。ここからは公開されている軌跡。\n"
     "ブームとアンテナはこの頃までに広げている（ここでは切り離しの 2 分後に広げた形になる）",
     "The spent propulsion module was dropped about 1 h 14 min after liftoff. From here the trajectory is the published one.\n"
     "The booms and antennas were deployed around this time (here they appear two minutes after the separation)"},
    // チャンドラヤーン 3 号の打ち上げ: 高度と慣性速度は ISRO の打ち上げ資料の表（計画）、時刻はその 0.9875 倍（launch.h）。切り離しの場面は 3 秒前から
    {"Chandrayaan-3", 1, "20230714090517", "Earth", nullptr, 0, "シュリーハリコータから打ち上げ", "Liftoff from Sriharikota",
     "2023 年 7 月 14 日 14:35:17（インド時間）、LVM3 ロケット 4 号機がサティシュ・ダワン宇宙センターの第 2 射点から上がった。\n"
     "全長 43.5 m、インドで一番強いロケット。大きな固体ロケット S200 2 本だけで離昇し、東南東（方位角 107°）へ飛ぶ\n"
     "（探査機が離れるまでの細かい道は、公表されている高さ・速さと計算から作った推定）",
     "At 14:35:17 India time on 14 July 2023, LVM3-M4 lifted off from the Second Launch Pad at the Satish Dhawan Space Centre.\n"
     "India's most powerful rocket, 43.5 m tall, left the pad on its two big S200 solid boosters alone, flying east-southeast, azimuth 107°\n"
     "(the detailed path until separation is an estimate computed from published altitudes and speeds)"},
    {"Chandrayaan-3", 1, "20230714090719", "Earth", nullptr, 0, "S200 を切り離す", "S200 booster separation",
     "燃え尽きた S200 2 本を、打ち上げの 約 2 分 5 秒後に切り離した（高さ 約 62 km、秒速 2.0 km）。\n"
     "その 約 19 秒前から、真ん中の L110 のヴィカースエンジン 2 基が燃え始めている（離れていく動きは推定）",
     "The two spent S200s were dropped about 2 min 5 s after liftoff (about 62 km up, at 2.0 km/s).\n"
     "The two Vikas engines of the L110 core had lit about 19 s earlier (the way the boosters drift away is an estimate)"},
    {"Chandrayaan-3", 1, "20230714090826", "Earth", nullptr, 0, "フェアリングを開く", "Fairing separation",
     "約 3 分 13 秒後、高さ 約 115 km で、探査機を包んでいた直径 5 m のフェアリングを 2 つに割って捨てた。\n"
     "中には、推進モジュールの上に着陸機ヴィクラムを重ねた姿で載っている（離れていく動きは推定）",
     "At about 3 min 13 s, some 115 km up, the 5 m wide fairing around the spacecraft split in two and fell away.\n"
     "Inside, the Vikram lander sat on top of the propulsion module (how the halves drift away is an estimate)"},
    {"Chandrayaan-3", 1, "20230714091016", "Earth", nullptr, 0, "L110 を切り離す", "L110 core separation",
     "約 5 分 2 秒後、高さ 約 175 km、秒速 4.6 km で L110 を切り離した。\n"
     "続いて、液体水素と液体酸素で動く C25 の CE-20 エンジンが点き、11 分近く噴き続ける",
     "At about 5 min 2 s, some 175 km up and at 4.6 km/s, the L110 core was dropped.\n"
     "The CE-20 engine of the C25 upper stage, burning liquid hydrogen and oxygen, then lit and ran for nearly 11 minutes"},
    {"Chandrayaan-3", 1, "20230714092111", "Earth", nullptr, 0, "チャンドラヤーン 3 号を分離", "Chandrayaan-3 separates",
     "約 15 分 57 秒後、探査機が C25 から離れ、高さ 約 170 × 36,500 km の長円の軌道に入った。\n"
     "ここからは公開されている軌跡（離れた後の向きの変え方は推定）",
     "At about 15 min 57 s the spacecraft separated from the C25 into an elliptical orbit about 170 by 36,500 km high.\n"
     "From here the trajectory is the published one (how it turns afterwards is an estimate)"},
    {"Chandrayaan-3", 1, "20230731183300", "Earth", nullptr, 0, "月へ向かう噴射", "Burn for the Moon",
     "2 週間あまり地球を回りながら、エンジンを噴くたびに遠地点を 3.6 万 km から 12.7 万 km まで上げてきた。\n7 月 31 日 18:33 UTC（インド時間 8 月 1 日 0:03）から 約 20 分、近地点で噴いて月へ向かう道に乗った",
     "For over two weeks it circled Earth, raising its apogee from 36,000 to 127,000 km with each burn.\nFrom 18:33 UTC on 31 July (00:03 on 1 August in India) a burn of about 20 minutes at perigee sent it toward the Moon"},
    {"Chandrayaan-3", 1, "20230805134300", "Moon", nullptr, 0, "月を回る軌道に入る", "Captured into lunar orbit",
     "8 月 5 日、月に最も近い所で 約 30 分エンジンを噴いて減速し、高さ 約 180 × 18,000 km の長円の軌道に入った。\nそれから 10 日かけて、高さ 約 150 km のほぼ円い軌道まで下げた",
     "On 5 August a burn of about 30 minutes at closest approach slowed it into an elliptical orbit about 180 × 18,000 km high.\nOver the next ten days it lowered this to a nearly circular orbit about 150 km up"},
    {"Chandrayaan-3", 1, "release:Chandrayaan-3 Propulsion Module", "Moon", nullptr, 0, "推進モジュールと分かれる",
     "Separation from the propulsion module",
     "8 月 17 日、探査車プラギャンを積んだ着陸機ヴィクラムが推進モジュールと分かれた。推進モジュールは月を回りながら\n地球の光を観測し、着陸機は自分のエンジンで高さ 約 30 × 130 km の軌道まで下げた（分かれた直後の 2 時間あまりは、\n別々に求めた二つの軌跡の 0.2 km の違いを着陸機の位置に寄せてつないでいる）",
     "On 17 August the Vikram lander, carrying the Pragyan rover, separated from the propulsion module, which stayed in orbit\nto observe Earth's light. Vikram used its own engines to lower its orbit to about 30 × 130 km (for the first two hours or so\nthe 0.2 km difference between the two separately reconstructed trajectories is blended out toward the lander's position)"},
    {"Chandrayaan-3", 1, "20230823121400", "Moon", nullptr, 0, "着陸に向けて降り始める", "Starting the powered descent",
     "高さ 約 30 km から、4 基のエンジンで減速を始めた。約 19 分かけて降り、高さ 150 m ほどで一度止まって\n着陸する場所を確かめてから降りた",
     "From about 30 km up it began braking with its four engines. The descent took about 19 minutes; at around 150 m\nit hovered to check the landing spot before setting down"},
    // MMX の打ち上げ: 時刻は JAXA の打上げ計画書の表 2（計画。JAXA は飛行が計画どおりだったと発表）、MMX の分離は発表の実際の時刻。
    // 切り離しの場面は、切り離す瞬間が見えるよう 3 秒前から。高度と慣性速度は表 2、パーキング軌道の高さは Horizons の計画の道
    {"MMX", 1, "20261019194103", "Earth", nullptr, 0, "種子島から打ち上げ", "Liftoff from Tanegashima",
     "2026 年 10 月 20 日 4:41:03（日本時間）、H3 ロケット 10 号機が種子島宇宙センターの大型ロケット第 2 射点から上がった。\n"
     "第 1 段の LE-9 エンジン 2 基と固体ロケットブースタ SRB-3 4 本の初めての「H3-24L」形態で、全長 約 63 m、MMX を除いた重さ 約 575 トン。\n"
     "すぐに真東（方位角 90°）へ向きを変えて太平洋の上を飛ぶ（ここから第 2 段の第 1 回の燃焼停止までの道は計画の値から作った）",
     "At 04:41:03 Japan time on 20 October 2026, H3 flight 10 lifted off from Yoshinobu Launch Pad 2 at the Tanegashima Space Center.\n"
     "It was the first H3-24L: two LE-9 first-stage engines, four SRB-3 solid boosters, about 63 m tall and about 575 tonnes without MMX.\n"
     "It soon turned due east (azimuth 90°) out over the Pacific (the path up to the second stage's first cutoff is built from the flight plan)"},
    {"MMX", 1, "20261019194256", "Earth", nullptr, 0, "SRB-3 を切り離す", "SRB-3 separation",
     "燃え尽きた SRB-3 を 2 本ずつ、打ち上げの 1 分 56 秒後と 1 分 58 秒後に切り離した（高さ 約 60 km、秒速 2.1 km）。\n"
     "4 本で最大 約 9,200 kN の推力を約 110 秒出した（離れていく動きは推定）",
     "The spent SRB-3s were dropped in pairs, 1 min 56 s and 1 min 58 s after liftoff (about 60 km up, at 2.1 km/s).\n"
     "Together the four had given up to about 9,200 kN for about 110 seconds (the way they drift away is an estimate)"},
    {"MMX", 1, "20261019194417", "Earth", nullptr, 0, "フェアリングを開く", "Fairing separation",
     "3 分 17 秒後、高さ 約 131 km で、MMX を包んでいた長さ 約 16 m のロングフェアリング（この号機が初めて）を 2 つに割って\n"
     "捨てた。空気がほとんど無くなり、もう MMX を守らなくてよい（割れて離れていく動きは推定）",
     "At 3 min 17 s, about 131 km up, the 16 m long fairing (first flown on this mission) split in two and fell away.\n"
     "The air was thin enough that MMX no longer needed shielding (the way the halves drift away is an estimate)"},
    {"MMX", 1, "20261019194559", "Earth", nullptr, 0, "第 1 段を切り離す", "First stage separation",
     "4 分 52 秒後に LE-9 を止め、4 分 59 秒後に第 1 段を切り離した（高さ 約 214 km、秒速 6.2 km）。\n"
     "5 分 12 秒後から第 2 段の LE-5B-3 エンジンで加速する",
     "The LE-9s shut down at 4 min 52 s and the first stage separated at 4 min 59 s (about 214 km up, at 6.2 km/s).\n"
     "From 5 min 12 s the second stage's LE-5B-3 engine took over"},
    {"MMX", 1, "20261019195143", "Earth", nullptr, 0, "地球を回る軌道に", "Into parking orbit",
     "10 分 40 秒後に第 2 段のエンジンを止め、高さ 約 330 km で地球を回る軌道に入った（秒速 7.7 km）。\n"
     "火星へ向かう噴射の位置まで、地球のまわりを 約 210° 回る（53 分）",
     "At 10 min 40 s the second stage shut down, coasting in a parking orbit about 330 km up (at 7.7 km/s).\n"
     "It coasted about 210° around Earth (53 minutes) to the point for the burn toward Mars"},
    {"MMX", 1, "20261019204500", "Earth", nullptr, 0, "火星へ向かう噴射", "Burn for Mars",
     "1 時間 3 分 57 秒後、大西洋の上空で第 2 段のエンジンをもう一度点け、6 分 24 秒噴いて秒速 11.2 km まで加速した。\n"
     "地球の重力を振り切り、火星へ向かう道に乗る",
     "At 1 h 3 min 57 s, over the Atlantic, the second stage fired again for 6 min 24 s, reaching 11.2 km/s:\n"
     "fast enough to break free of Earth on the way to Mars"},
    {"MMX", 1, "20261019205213", "Earth", nullptr, 0, "MMX を分離", "MMX separates",
     "1 時間 11 分 13 秒後（日本時間 5:52:16）、高さ 約 590 km で MMX が第 2 段から離れた。打ち上げは成功した。\n"
     "ここからは JAXA の軌道決定の軌跡（離れた後の向きの変え方と、太陽電池パドルを開く時刻は推定）",
     "At 1 h 11 min 13 s (05:52:16 Japan time), about 590 km up, MMX separated from the second stage: a successful launch.\n"
     "From here the trajectory is JAXA's orbit determination (how it turns afterwards and when it opens its solar paddles are estimates)"},
    // はやぶさ2・あかつきの打ち上げ: 時刻は JAXA と三菱重工の打上げ結果の実績値、高度と慣性速度は打上げ計画書の表（計画）。切り離しの場面は 3 秒前から
    {"Hayabusa2", 1, "20141203042204", "Earth", nullptr, 0, "種子島から打ち上げ", "Liftoff from Tanegashima",
     "2014 年 12 月 3 日 13:22:04（日本時間）、H-IIA ロケット 26 号機が種子島宇宙センターの大型ロケット第 1 射点から上がった。\n"
     "第 1 段の LE-7A エンジン 1 基と固体ロケットブースタ SRB-A 2 本の形態で、全長 53 m、はやぶさ2 を除いた重さ 286 トン。\n"
     "南東寄りの東（方位角 97°）へ飛ぶ（はやぶさ2 が離れるまでの道は、公表されている高さ・速さ・地図の位置と計算から作った）",
     "At 13:22:04 Japan time on 3 December 2014, H-IIA flight 26 lifted off from Yoshinobu Launch Pad 1 at the Tanegashima Space Center.\n"
     "With one LE-7A first-stage engine and two SRB-A solid boosters it stood 53 m tall and weighed 286 tonnes without Hayabusa2.\n"
     "It flew just south of east, azimuth 97° (the path until separation is computed from published altitudes, speeds and map positions)"},
    {"Hayabusa2", 1, "20141203042348", "Earth", nullptr, 0, "SRB-A を切り離す", "SRB-A separation",
     "燃え尽きた SRB-A 2 本を、打ち上げの 1 分 47 秒後に切り離した（高さ 約 53 km、秒速 1.6 km）。\n"
     "2 本で最大 約 5,000 kN の推力を 1 分半ほど出した（離れていく動きは推定）",
     "The two spent SRB-As were dropped 1 min 47 s after liftoff (about 53 km up, at 1.6 km/s).\n"
     "Together they had given up to about 5,000 kN for about a minute and a half (the way they drift away is an estimate)"},
    {"Hayabusa2", 1, "20141203042612", "Earth", nullptr, 0, "フェアリングを開く", "Fairing separation",
     "4 分 11 秒後、高さ 約 137 km で、はやぶさ2 を包んでいた長さ 12 m のフェアリングを 2 つに割って捨てた。\n"
     "太陽電池は、まだ両側にたたんである（割れて離れていく動きと、たたみ方の細部は推定）",
     "At 4 min 11 s, about 137 km up, the 12 m long fairing around Hayabusa2 split in two and fell away.\n"
     "The solar panels were still folded against its sides (how the halves drift away and the folding details are estimates)"},
    {"Hayabusa2", 1, "20141203042845", "Earth", nullptr, 0, "第 1 段を切り離す", "First stage separation",
     "6 分 36 秒後に LE-7A を止め、6 分 44 秒後に第 1 段を切り離した（高さ 約 207 km、秒速 5.6 km）。\n"
     "6 分 54 秒後から第 2 段の LE-5B エンジンで加速する",
     "The LE-7A shut down at 6 min 36 s and the first stage separated at 6 min 44 s (about 207 km up, at 5.6 km/s).\n"
     "From 6 min 54 s the second stage's LE-5B engine took over"},
    {"Hayabusa2", 1, "20141203043327", "Earth", nullptr, 0, "地球を回る軌道に", "Into parking orbit",
     "11 分 20 秒後に第 2 段のエンジンを止め、高さ 約 250 km で地球を回る軌道に入った（秒速 7.8 km）。\n"
     "日本の上空へ戻るまで、1 時間 28 分かけて地球をほぼ 1 周する",
     "At 11 min 20 s the second stage shut down, coasting in a parking orbit about 250 km up (at 7.8 km/s).\n"
     "It coasted for 1 h 28 min, almost once around Earth, until it was back near Japan"},
    {"Hayabusa2", 1, "20141203060120", "Earth", nullptr, 0, "地球を離れる噴射", "Burn to leave Earth",
     "1 時間 39 分 26 秒後、東シナ海の上空で第 2 段のエンジンをもう一度点け、4 分 5 秒噴いて秒速 11.8 km まで加速した。\n"
     "地球の重力を振り切り、1 年後の地球スイングバイへ向かう道に乗る",
     "At 1 h 39 min 26 s, over the East China Sea, the second stage fired again for 4 min 5 s, reaching 11.8 km/s:\n"
     "fast enough to break free of Earth, on a path back to an Earth swingby a year later"},
    {"Hayabusa2", 1, "20141203060922", "Earth", nullptr, 0, "はやぶさ2 を分離", "Hayabusa2 separates",
     "1 時間 47 分 21 秒後（日本時間 15:09:25）、高さ 約 900 km ではやぶさ2 が第 2 段から離れた。打ち上げは成功した。\n"
     "この後、一緒に載っていた しんえん2・ARTSAT2-DESPATCH・PROCYON も離れた（離れた後の向きの変え方と、太陽電池を開く時刻は推定）",
     "At 1 h 47 min 21 s (15:09:25 Japan time), about 900 km up, Hayabusa2 separated from the second stage: a successful launch.\n"
     "Its companions Shin'en 2, ARTSAT2-DESPATCH and PROCYON followed (how it turns and when it opens its panels are estimates)"},
    {"Akatsuki", 1, "20100520215822", "Earth", nullptr, 0, "種子島から打ち上げ", "Liftoff from Tanegashima",
     "2010 年 5 月 21 日 6:58:22（日本時間）、H-IIA ロケット 17 号機が種子島宇宙センターの大型ロケット第 1 射点から上がった。\n"
     "第 1 段の LE-7A エンジン 1 基と固体ロケットブースタ SRB-A 2 本の形態で、全長 53 m、重さ 約 290 トン。\n"
     "東（方位角 93°）へ飛ぶ（あかつきが離れるまでの道は、公表されている高さ・速さ・地図の位置と計算から作った）",
     "At 06:58:22 Japan time on 21 May 2010, H-IIA flight 17 lifted off from Yoshinobu Launch Pad 1 at the Tanegashima Space Center.\n"
     "With one LE-7A first-stage engine and two SRB-A solid boosters it stood 53 m tall and weighed about 290 tonnes.\n"
     "It flew east, azimuth 93° (the path until separation is computed from published altitudes, speeds and map positions)"},
    {"Akatsuki", 1, "20100520220023", "Earth", nullptr, 0, "SRB-A を切り離す", "SRB-A separation",
     "燃え尽きた SRB-A 2 本を、打ち上げの 2 分 4 秒後に切り離した（高さ 約 60 km、秒速 1.6 km）。\n"
     "推力を抑えて長く燃える型で、2 本で最大 約 4,500 kN を 約 2 分出した（離れていく動きは推定）",
     "The two spent SRB-As were dropped 2 min 4 s after liftoff (about 60 km up, at 1.6 km/s).\n"
     "A longer-burning, lower-thrust version, together they gave up to about 4,500 kN for about 2 minutes (their drift is an estimate)"},
    {"Akatsuki", 1, "20100520220241", "Earth", nullptr, 0, "フェアリングを開く", "Fairing separation",
     "4 分 22 秒後、高さ 約 147 km で、あかつきを包んでいた長さ 12 m のフェアリングを 2 つに割って捨てた。\n"
     "太陽電池は、まだ両側にたたんである（割れて離れていく動きと、たたみ方の細部は推定）",
     "At 4 min 22 s, about 147 km up, the 12 m long fairing around Akatsuki split in two and fell away.\n"
     "The solar panels were still folded against its sides (how the halves drift away and the folding details are estimates)"},
    {"Akatsuki", 1, "20100520220459", "Earth", nullptr, 0, "第 1 段を切り離す", "First stage separation",
     "6 分 32 秒後に LE-7A を止め、6 分 40 秒後に第 1 段を切り離した（高さ 約 223 km、秒速 5.5 km）。\n"
     "6 分 50 秒後から第 2 段の LE-5B エンジンで加速する",
     "The LE-7A shut down at 6 min 32 s and the first stage separated at 6 min 40 s (about 223 km up, at 5.5 km/s).\n"
     "From 6 min 50 s the second stage's LE-5B engine took over"},
    {"Akatsuki", 1, "20100520220957", "Earth", nullptr, 0, "地球を回る軌道に", "Into parking orbit",
     "11 分 32 秒後に第 2 段のエンジンを止め、高さ 約 300 km で地球を回る軌道に入った（秒速 7.7 km）。\n"
     "赤道の近くの噴射の位置まで、太平洋の上を 11 分ほど飛ぶ",
     "At 11 min 32 s the second stage shut down, coasting in a parking orbit about 300 km up (at 7.7 km/s).\n"
     "It coasted for about 11 minutes over the Pacific to the point for the next burn, near the equator"},
    {"Akatsuki", 1, "20100520222049", "Earth", nullptr, 0, "金星へ向かう噴射", "Burn for Venus",
     "22 分 37 秒後、太平洋の上空で第 2 段のエンジンをもう一度点け、3 分 48 秒噴いて秒速 11.7 km まで加速した。\n"
     "地球の重力を振り切り、金星へ向かう道に乗る",
     "At 22 min 37 s, over the Pacific, the second stage fired again for 3 min 48 s, reaching 11.7 km/s:\n"
     "fast enough to break free of Earth on the way to Venus"},
    {"Akatsuki", 1, "20100520222548", "Earth", nullptr, 0, "あかつきを分離", "Akatsuki separates",
     "27 分 29 秒後（日本時間 7:25:51）、高さ 約 450 km であかつきが第 2 段から離れた。打ち上げは成功した。\n"
     "15 分後には、太陽の光の圧力で進む実験機イカロスも離れた（離れた後の向きの変え方と、太陽電池を開く時刻は推定）",
     "At 27 min 29 s (07:25:51 Japan time), about 450 km up, Akatsuki separated from the second stage: a successful launch.\n"
     "The solar sail IKAROS followed 15 minutes later (how Akatsuki turns and when it opens its panels are estimates)"},
    // SLIM の打ち上げ: 時刻は三菱重工の打上げシーケンスの実測値（速報）、高さと速さは同じ軌道へ上がった 30 号機（ひとみ）の打上げ計画書の表から。
    // 下のフェアリングを開く時刻は推定。切り離しの場面は 3 秒前から
    {"SLIM", 1, "20230906234211", "Earth", nullptr, 0, "種子島から打ち上げ", "Liftoff from Tanegashima",
     "2023 年 9 月 7 日 8:42:11（日本時間）、H-IIA ロケット 47 号機が種子島宇宙センターの大型ロケット第 1 射点から上がった。\n"
     "2 階建ての長いフェアリングで全長 約 57 m。上に X 線天文衛星 XRISM、下に SLIM が載っている。東南東（方位角 104°）へ飛ぶ\n"
     "（道は、同じ軌道へ上がった「ひとみ」の計画の高さ・速さと、計算から作った推定）",
     "At 08:42:11 Japan time on 7 September 2023, H-IIA flight 47 lifted off from Yoshinobu Launch Pad 1 at the Tanegashima Space Center.\n"
     "With its long two-storey fairing it stood about 57 m tall: the X-ray observatory XRISM above, SLIM below. It flew east-southeast,\n"
     "azimuth 104° (the path is an estimate, computed from the plan for Hitomi, launched into the same orbit in 2016)"},
    {"SLIM", 1, "20230906234354", "Earth", nullptr, 0, "SRB-A を切り離す", "SRB-A separation",
     "燃え尽きた固体ロケット SRB-A 2 本を、打ち上げの 1 分 46 秒後に切り離した（高さ 約 56 km、秒速 約 1.5 km）。\n"
     "第 1 段の LE-7A エンジンは燃え続ける（離れていく動きは推定）",
     "The two spent SRB-A solid boosters were dropped 1 min 46 s after liftoff (about 56 km up, at about 1.5 km/s).\n"
     "The first stage's LE-7A engine burned on (the way they drift away is an estimate)"},
    {"SLIM", 1, "20230906234615", "Earth", nullptr, 0, "上のフェアリングを開く", "Upper fairing separation",
     "4 分 7 秒後、高さ 約 170 km で、XRISM を包んでいた長さ 10 m の上のフェアリングを捨てた。\n"
     "SLIM は、XRISM を載せた下のフェアリングの中にまだ隠れている（XRISM は簡単な形で描いている）",
     "At 4 min 7 s, about 170 km up, the 10 m long upper fairing around XRISM split in two and fell away.\n"
     "SLIM stayed hidden inside the lower fairing, which carries XRISM on top (XRISM is drawn in simplified form)"},
    {"SLIM", 1, "20230906234851", "Earth", nullptr, 0, "第 1 段を切り離す", "First stage separation",
     "6 分 35 秒後に LE-7A を止め、6 分 43 秒後に第 1 段を切り離した（高さ 約 320 km、秒速 約 4.8 km）。\n"
     "6 分 53 秒後から第 2 段の LE-5B エンジンで加速する",
     "The LE-7A shut down at 6 min 35 s and the first stage separated at 6 min 43 s (about 320 km up, at about 4.8 km/s).\n"
     "From 6 min 53 s the second stage's LE-5B engine took over"},
    {"SLIM", 1, "20230906235532", "Earth", nullptr, 0, "XRISM の軌道に", "Into XRISM's orbit",
     "13 分 18 秒後に第 2 段のエンジンを止め、高さ 約 575 km、傾き 31° の円い軌道に入った（秒速 7.6 km）",
     "At 13 min 18 s the second stage shut down in a circular orbit about 575 km up, inclined 31° (at 7.6 km/s)"},
    {"SLIM", 1, "20230906235617", "Earth", nullptr, 0, "XRISM を分離", "XRISM separates",
     "14 分 9 秒後（日本時間 8:56:20）、X 線天文衛星 XRISM が先に離れた。高さ 7.9 m、重さ 約 2.3 トンで、\n"
     "銀河団などの熱いガスを X 線で調べる（離れる速さは推定。この後の XRISM は描いていない）",
     "At 14 min 9 s (08:56:20 Japan time) the X-ray observatory XRISM left first. 7.9 m tall and about 2.3 tonnes, it studies the hot gas\n"
     "of galaxy clusters and more in X-rays (its drift is an estimate, and it is not shown after this)"},
    {"SLIM", 1, "20230906235717", "Earth", nullptr, 0, "SLIM を覆うフェアリングを開く", "Lower fairing separation",
     "XRISM が離れた後、SLIM を覆っていた下のフェアリングも捨てた。SLIM はエンジンを上、頭を下にして第 2 段に載っている\n"
     "（開いた時刻は公開されていないので推定。ここでは XRISM の分離の 1 分後）",
     "After XRISM left, the lower fairing around SLIM was discarded too. SLIM rides the second stage upside down, engines up\n"
     "(the time has not been published; here it is assumed to be one minute after XRISM's separation)"},
    {"SLIM", 1, "20230907002647", "Earth", nullptr, 0, "月へ向かう長い軌道へ", "Burn for a long orbit toward the Moon",
     "44 分 46 秒後、南太平洋のイースター島の東で第 2 段のエンジンをもう一度点け、1 分 57 秒噴いた。\n"
     "秒速 7.6 km から 10.4 km まで加速し、地球から最も遠い所が 約 98,000 km の長い軌道に乗った",
     "At 44 min 46 s, over the South Pacific east of Easter Island, the second stage fired again for 1 min 57 s.\n"
     "It sped up from 7.6 to 10.4 km/s, into a long orbit reaching about 98,000 km from Earth"},
    {"SLIM", 1, "20230907002941", "Earth", nullptr, 0, "SLIM を分離", "SLIM separates",
     "47 分 33 秒後（日本時間 9:29:44）、高さ 約 610 km で SLIM が第 2 段から離れた。打ち上げは成功した。\n"
     "ここから先の道は JAXA の軌道決定による（離れた後に太陽電池を太陽へ向ける動きは推定）",
     "At 47 min 33 s (09:29:44 Japan time), about 610 km up, SLIM separated from the second stage: a successful launch.\n"
     "From here the path is JAXA's orbit determination (how it turns its solar cells to the Sun is an estimate)"},
    // SLIM の場面の時刻は、直した軌跡（tools/make_probe_assets.py の REPAIR）で、月に最も近づいた時、地球から最も遠い時、
    // 加速度から 2 体の重力の分を引いた残りが表れた時（噴射）。月を回る軌道に入る噴射の終わりは JAXA の発表（16:51 日本時間）と合う
    {"SLIM", 1, "20231004064800", "Moon", nullptr, 0, "月でスイングバイ", "Lunar swingby",
     "地球を回る長円の軌道で、近地点の噴射を 3 回重ねて月へ向かい、10 月 4 日に月の上空 約 5,000 km を通った。\n月の重力で軌道を大きく広げ、遠回りして月へ戻る道に乗った（燃料を節約するため）",
     "After three perigee burns on its elongated Earth orbit it headed for the Moon, passing about 5,000 km above it on 4 October.\nThe Moon's gravity flung it onto a wide orbit, a long way round back to the Moon that saved fuel"},
    {"SLIM", 1, "20231106014100", "Earth", nullptr, 0, "地球から最も遠い所", "Farthest from Earth",
     "11 月 6 日、地球から 約 138 万 km（月までの 3.6 倍）まで離れた。ここでは太陽の重力も効いて軌道が変わり、\n12 月の終わりに月に追いつく道になる",
     "On 6 November it reached about 1.38 million km from Earth, 3.6 times as far as the Moon. Out here the Sun's gravity\nalso shapes the orbit, bending it onto a path that catches up with the Moon at the end of December"},
    {"SLIM", 1, "20231225074700", "Moon", nullptr, 0, "月を回る軌道に入る", "Captured into lunar orbit",
     "12 月 25 日 07:47 UTC から 約 4 分エンジンを噴いて減速し、07:51 UTC（日本時間 16:51）に、月の両極の上を通る\n高さ 約 600 × 4,000 km の長円の軌道に入った（1 周 約 6.4 時間）",
     "From 07:47 UTC on 25 December a burn of about four minutes slowed it, and at 07:51 UTC it was in an elliptical orbit\nabout 600 × 4,000 km high passing over the Moon's poles (one lap takes about 6.4 hours)"},
    {"SLIM", 1, "20240114082800", "Moon", nullptr, 0, "高さ 600 km の円い軌道へ", "Down to a circular orbit 600 km up",
     "1 月 14 日、月に最も近い所で 約 5 分噴いて遠月点を下げ、高さ 約 600 km のほぼ円い軌道にした",
     "On 14 January a burn of about five minutes at its lowest point brought the far end down, leaving a nearly circular orbit\nabout 600 km up"},
    {"SLIM", 1, "20240119134000", "Moon", nullptr, 0, "近月点を 15 km へ", "Lowest point down to 15 km",
     "1 月 17 日までに近月点を 150 km へ、19 日 13:40 UTC の噴射で 15 km へ下げ、着陸に向けた軌道に入った\n（16〜17 日に近月点を 150 km へ下げた噴射は軌跡のデータに無く、この 1 日の道は推定でつないでいる）",
     "By 17 January it had lowered its closest approach to 150 km, and a burn at 13:40 UTC on the 19th took it down to 15 km,\nready for landing (the burn down to 150 km on the 16th or 17th is missing from the trajectory data, so that day's path\nis an estimate)"},
    {"SLIM", 1, "20240119145900", "Moon", nullptr, 0, "着陸に向けて降り始める", "Starting the powered descent",
     "近月点の 15 km から 2 基の主エンジンで減速を始めた。月面の写真をクレーターの地図と照らして自分の位置を求め、\n目標へ向かって降りる（軌跡のデータは着地した後に月面より 6.4 km 上、着陸地点から 約 1 km の所にあるので、\n降りる間に少しずつ着陸地点へ寄せている）",
     "From 15 km up it began braking with its two main engines, matching its camera images against a crater map to find its\nposition and steer for the target (the trajectory data ends 6.4 km above the surface and about 1 km from the landing site,\nso it is moved there gradually during the descent)"},
    // あかつきの噴射の時刻は JPL Horizons の説明（2010 年）と JAXA の発表（2015 年）。軌跡の加速度の表れた時と 1 分以内で合う
    {"Akatsuki", 1, "20101206234900", "Venus", nullptr, 0, "金星を回る軌道に入る噴射", "The orbit insertion burn",
     "12 月 6 日 23:49 UTC（日本時間 7 日 8:49）、金星を回る軌道に入るため主エンジンを噴き始めたが、燃料を押す配管の弁が\n塩の結晶で詰まり、"
     "約 2 分半で止まった（予定は 12 分）。減速が足りず、金星の上空 約 550 km を通り過ぎた",
     "At 23:49 UTC on 6 December (08:49 on the 7th in Japan) it began its burn into Venus orbit, but a valve in the line\npressurizing the fuel "
     "was jammed by salt deposits and the engine stopped after about two and a half minutes of a planned\n12. Without enough braking it flew past "
     "about 550 km above Venus"},
    {"Akatsuki", 1, "20151206235100", "Venus", nullptr, 0, "5 年ぶりにもう一度", "A second try, five years on",
     "主エンジンは壊れて使えないので、姿勢を変えるための小さなエンジン 4 基を、12 月 6 日 23:51 UTC（日本時間 7 日 8:51）から\n"
     "20 分あまり噴いて減速した",
     "With its main engine broken, it slowed down by firing four small thrusters meant for turning the spacecraft,\nfor just over 20 minutes "
     "from 23:51 UTC on 6 December (08:51 on the 7th in Japan)"},
    // ヴィーナス・エクスプレスの噴射の時刻は ESA の発表（終わりが 10:07 中央ヨーロッパ夏時間）と、軌跡の加速度の表れた時
    {"Venus Express", 1, "20060411071000", "Venus", nullptr, 0, "金星を回る軌道に入る噴射", "The orbit insertion burn",
     "4 月 11 日 7 時すぎ（UTC）から 400 N の主エンジンを 約 50 分噴き、金星に対する速さを 15% 落として、金星を回る\n"
     "長い長円の軌道（遠い所は 33 万 km）に入った",
     "From just after 07:00 UTC on 11 April it fired its 400 N main engine for about 50 minutes, cutting its speed relative to\n"
     "Venus by 15% and dropping into a long elliptical orbit reaching 330,000 km out"},
    {"Venus Express", 1, "20060507133000", "Venus", nullptr, 0, "24 時間で回る軌道へ", "Into the 24-hour orbit",
     "4 月 15 日から 5 月 6 日までの 7 回の噴射で遠い所を下げ、5 月 7 日、高さ 約 250 × 66,000 km、1 周 24 時間の\n"
     "観測の軌道に入った。金星に最も近づくのは北極の近くの上空",
     "Seven burns between 15 April and 6 May lowered its far point, and on 7 May it reached its working orbit, about\n"
     "250 × 66,000 km high and 24 hours per lap. Its closest approach comes over the north polar region"},
};
static int BodyByName(const App& app, const char* en) {
    if (!en) return -1;
    for (size_t k = 0; k < app.B.size(); k++)
        if (std::strcmp(app.B[k].d.en, en) == 0) return (int)k;
    return -1;
}
// 場面の時刻（見つからなければ NaN）
static double VoyageSceneT(const VoyageScene& sc) {
    if (std::strncmp(sc.when, "release:", 8) == 0) {
        const char* n = sc.when + 8;
        if (std::strcmp(n, "Huygens") == 0) return HuygensRelease();
        double t = ProbeTrackStart(n, NAN);
        return t;
    }
    std::string w = sc.when;
    if (w.size() != 14) return NAN;
    return ParseDateDigits(w.substr(0, 12)) + std::stoi(w.substr(12, 2)) / 86400.0;
}
// 到着の場面の説明（イベント一覧の名場面に説明の無い探査機）
static const struct { const char* probe; const char* jp; const char* en; } VOYAGE_ARRIVAL_TEXT[] = {
    {"Hera", "DART が 2022 年に衝突したディモルフォスを調べに来た ESA の探査機。衝突でできたクレーターの大きさと深さ、\n衝突で形が変わったかを、2 機の小型衛星（ミラニとユベンタス）とともに調べる",
     "ESA's probe to study Dimorphos after DART's 2022 impact: the size and depth of the crater and whether the impact\nreshaped it, together with two CubeSats (Milani and Juventas)"},
    {"MESSENGER", "水星を回った初めての探査機。水星の極のクレーターの、日の当たらない底に氷があることを確かめ、\n4 年あまりで表面全体の地図を作った",
     "The first spacecraft to orbit Mercury. It confirmed water ice on the permanently shadowed floors of polar craters\nand mapped the whole surface over four years"},
};

// 巡航中に順に出すひとこと（探査機そのもの・目的・エピソード）。leg: 区間（1 が最初の旅、2 が延長ミッション）
static const struct VoyageTip { const char* probe; int leg; const char* jp; const char* en; } VOYAGE_TIPS[] = {
    {"Pioneer 10", 1, "重さ 258 kg。太陽から遠く太陽電池では電気が足りないので、プルトニウムの崩壊熱で発電する\n原子力電池（RTG）を 4 基積んでいる",
     "It weighs 258 kg. Sunlight is too weak out there for solar panels, so four RTGs make electricity\nfrom the heat of decaying plutonium"},
    {"Pioneer 10", 1, "初めて小惑星帯を通り抜けた探査機。通る前は、ちりにぶつかって壊れるのではと心配されていた",
     "The first spacecraft to cross the asteroid belt. Before it did, many feared dust impacts would destroy it"},
    {"Pioneer 10", 1, "機体には、人の姿と太陽系の中の地球の場所を刻んだ金属の板（パイオニア銘板）が付いている",
     "It carries a metal plaque engraved with human figures and the location of Earth in the solar system"},
    {"Pioneer 10", 1, "最後に信号を受けたのは 2003 年 1 月。今はおうし座のアルデバランの方向へ進み続けている",
     "Its last signal was received in January 2003. It is still coasting toward Aldebaran in Taurus"},
    {"Pioneer 10", 1, "TRW 社が作り、1972 年 3 月 3 日にアトラス・セントール ロケットでケープカナベラルから打ち上げた",
     "Built by TRW, it was launched on an Atlas-Centaur from Cape Canaveral on 3 March 1972"},
    {"Pioneer 10", 1, "1973 年 12 月、初めて木星のそばを通った探査機になった。地球とは直径 2.74 m のパラボラアンテナで通信した",
     "In December 1973 it became the first spacecraft to fly past Jupiter. It talked to Earth through a 2.74 m dish"},

    {"Pioneer 11", 1, "パイオニア10号の双子の探査機。同じ形で、パイオニア銘板も同じものを積んでいる",
     "The twin of Pioneer 10, with the same design and the same plaque"},
    {"Pioneer 11", 1, "木星の重力で向きを変えて土星へ向かった、初めての探査機。土星では細い F 環を見つけた",
     "The first spacecraft to use Jupiter's gravity to head for Saturn, where it discovered the narrow F ring"},
    {"Pioneer 11", 1, "1995 年に電力が尽きて運用を終えた。今はわし座の方向へ進んでいる",
     "Its power ran out in 1995. It is now heading toward the constellation Aquila"},
    {"Pioneer 11", 1, "重さ 259 kg。1973 年 4 月 6 日、アトラス・セントール ロケットでケープカナベラルから打ち上げた",
     "It weighs 259 kg and was launched on an Atlas-Centaur from Cape Canaveral on 6 April 1973"},
    {"Pioneer 11", 1, "1979 年 9 月、初めて土星のそばを通った探査機になった。雲の上 約 2 万 km まで近づいた",
     "In September 1979 it became the first spacecraft to fly past Saturn, passing about 20,000 km above the clouds"},

    {"Voyager 2", 1, "木星・土星・天王星・海王星が同じ側に並ぶ、約 175 年に一度の配置を使った「グランドツアー」。\n天王星と海王星を訪れた探査機は今もボイジャー2号だけ",
     "Its \"Grand Tour\" used an alignment of Jupiter, Saturn, Uranus and Neptune that comes about once in 175 years.\nIt is still the only spacecraft to have visited Uranus and Neptune"},
    {"Voyager 2", 1, "打ち上げはボイジャー1号より 16 日早い。ボイジャー1号の方が速い軌道で、先に木星に着いた",
     "It launched 16 days before Voyager 1, which took a faster path and reached Jupiter first"},
    {"Voyager 2", 1, "地球の音や画像、55 の言語のあいさつ、世界の音楽を収めた金色のレコード（ゴールデンレコード）を積んでいる",
     "It carries the Golden Record: sounds and images of Earth, greetings in 55 languages and music from around the world"},
    {"Voyager 2", 1, "2018 年 11 月、太陽風の届く範囲（太陽圏）を出て恒星間空間に入った",
     "In November 2018 it left the heliosphere, the bubble of the solar wind, and entered interstellar space"},
    {"Voyager 2", 1, "NASA のジェット推進研究所（JPL）が作った。1977 年 8 月 20 日、タイタン IIIE・セントール ロケットで\nケープカナベラルから打ち上げた",
     "Built by NASA's Jet Propulsion Laboratory (JPL), it was launched on a Titan IIIE-Centaur from Cape Canaveral\non 20 August 1977"},
    {"Voyager 2", 1, "重さ約 0.8 トン。電気は 3 基の原子力電池（RTG）でつくり、地球とは直径 3.7 m のパラボラアンテナで通信する",
     "It weighs about 0.8 tonnes. Three RTGs make its electricity, and a 3.7 m dish talks to Earth"},
    {"Voyager 2", 1, "1986 年 1 月に天王星、1989 年 8 月に海王星のそばを通った。海王星では北極の上 約 4,950 km まで近づいた",
     "It flew past Uranus in January 1986 and Neptune in August 1989, passing about 4,950 km above Neptune's north pole"},
    {"Voyager 2", 1, "海王星の衛星トリトンで、地面から黒い噴煙が高く噴き上がっているのを見つけた",
     "At Neptune's moon Triton it found dark plumes shooting high above the surface"},

    {"Voyager 1", 1, "土星では衛星タイタンのそばを通ることを選び、その重力で惑星の並ぶ面から北へはじき出された。\nそのため土星が最後の惑星になった",
     "At Saturn it was sent close to Titan, whose gravity flung it north out of the plane of the planets,\nso Saturn was its last planet"},
    {"Voyager 1", 1, "1990 年 2 月、約 60 億 km 先から振り返って地球を撮った。光の筋の中の小さな点の写真は\n「ペイル・ブルー・ドット」と呼ばれる",
     "In February 1990 it looked back from about 6 billion km and photographed Earth as a tiny dot in a sunbeam,\nthe \"Pale Blue Dot\""},
    {"Voyager 1", 1, "2012 年 8 月、人工物で初めて恒星間空間に入った。地球から最も遠くにある人工物で、今も信号を送っている",
     "In August 2012 it became the first human-made object in interstellar space. It is the most distant one\nand still sends signals home"},
    {"Voyager 1", 1, "NASA のジェット推進研究所（JPL）が作った。1977 年 9 月 5 日、タイタン IIIE・セントール ロケットで\nケープカナベラルから打ち上げた",
     "Built by NASA's Jet Propulsion Laboratory (JPL), it was launched on a Titan IIIE-Centaur from Cape Canaveral\non 5 September 1977"},
    {"Voyager 1", 1, "重さ約 0.8 トン。ボイジャー2号と同じ形で、同じゴールデンレコードを積んでいる",
     "It weighs about 0.8 tonnes and is identical to Voyager 2, with the same Golden Record on board"},
    {"Voyager 1", 1, "1979 年 3 月の木星の接近で撮った写真から、衛星イオで噴火している火山が見つかった。\n地球の外で初めて見つかった活火山",
     "Its images from the March 1979 Jupiter flyby revealed erupting volcanoes on Io, the first active volcanoes\nfound beyond Earth"},

    {"Galileo", 1, "スペースシャトル・アトランティスから打ち上げた。上段のロケットの力が足りなかったので、金星と地球で 3 回の\nスイングバイを重ねて木星へ向かった",
     "It was launched from the Space Shuttle Atlantis. With a weak upper stage, it needed three gravity assists\nat Venus and Earth to reach Jupiter"},
    {"Galileo", 1, "途中で傘のような主アンテナが開かなくなり、小さなアンテナとデータの圧縮で観測を続けた",
     "Its umbrella-like main antenna failed to open, so it carried on with a small antenna and data compression"},
    {"Galileo", 1, "1993 年、小惑星イダのまわりを回る小さな衛星ダクティルを見つけた。小惑星の衛星の初めての発見",
     "In 1993 it found Dactyl circling the asteroid Ida, the first known moon of an asteroid"},
    {"Galileo", 1, "1994 年、シューメーカー・レビー第 9 彗星のかけらが木星にぶつかるのを、地球からは見えない側を直接見た",
     "In 1994 it had a direct view of fragments of Comet Shoemaker-Levy 9 striking the side of Jupiter hidden from Earth"},
    {"Galileo", 1, "木星に着く 5 か月前に切り離した突入機が、木星の大気に入って直接測った。\n2003 年には、生命がいるかもしれないエウロパを汚さないよう、本体も木星に突入させて運用を終えた",
     "A probe released five months before arrival plunged into Jupiter's atmosphere and measured it directly.\nIn 2003 the orbiter itself was sent into Jupiter so it could never contaminate Europa"},
    {"Galileo", 1, "JPL が作り、1989 年 10 月 18 日にスペースシャトルで打ち上げた。木星の大気に入る突入機を含めて重さ約 2.6 トン",
     "Built by JPL, it was launched by the Space Shuttle on 18 October 1989. With its atmospheric probe it weighed\nabout 2.6 tonnes"},
    {"Galileo", 1, "1991 年 10 月、小惑星ガスプラのそばを通った。小惑星に近づいて撮影した初めての探査機",
     "In October 1991 it flew past the asteroid Gaspra, the first spacecraft to see an asteroid up close"},
    {"Galileo", 1, "1995 年 12 月、初めて木星を回る軌道に入った探査機になった。磁場の観測から、\nエウロパの氷の下には塩水の海があると考えられるようになった",
     "In December 1995 it became the first spacecraft to orbit Jupiter. Its magnetic field measurements suggested\na salty ocean under Europa's ice"},

    {"Cassini", 1, "NASA・ESA・イタリア宇宙機関の共同の探査機。燃料を入れると約 5.7 トンで、惑星探査機でも最大級",
     "A joint mission of NASA, ESA and the Italian Space Agency. Fully fuelled it weighed about 5.7 tonnes,\none of the largest planetary probes"},
    {"Cassini", 1, "ESA の着陸機ホイヘンスを積んでいて、2005 年 1 月にタイタンに降ろした。地球の月以外の衛星への初めての着陸",
     "It carried ESA's Huygens probe, which landed on Titan in January 2005, the first landing on a moon other than ours"},
    {"Cassini", 1, "木星のそばを通った時は、木星を回っていたガリレオと同時に木星を観測した",
     "Passing Jupiter, it observed the planet together with Galileo, which was orbiting there"},
    {"Cassini", 1, "燃料が尽きる前の 2017 年 9 月、衛星を汚さないよう土星の大気に飛び込んで運用を終えた（グランドフィナーレ）",
     "In September 2017, before its fuel ran out, it dived into Saturn's atmosphere so it could never contaminate\nthe moons (the Grand Finale)"},
    {"Cassini", 1, "JPL が作り、1997 年 10 月 15 日にタイタン IVB・セントール ロケットでケープカナベラルから打ち上げた。\n高さ約 6.8 m",
     "Built by JPL, it was launched on a Titan IVB-Centaur from Cape Canaveral on 15 October 1997.\nIt stands about 6.8 m tall"},
    {"Cassini", 1, "2004 年 7 月 1 日に土星を回る軌道に入り、それから 13 年あまり土星を回った",
     "It entered orbit around Saturn on 1 July 2004 and circled it for more than 13 years"},
    {"Cassini", 1, "2005 年、衛星エンケラドゥスの南極から水蒸気や氷の粒が噴き出しているのを見つけた。氷の下に海がある証拠になった",
     "In 2005 it found water vapour and ice grains jetting from Enceladus's south pole, evidence of an ocean under the ice"},
    {"Cassini", 1, "最後の 5 か月で、土星と環の間のすき間を 22 回くぐった",
     "In its last five months it dived 22 times through the gap between Saturn and its rings"},

    {"Rosetta", 1, "名前は、古代エジプトの文字を解読する手がかりになったロゼッタ・ストーンから。\n着陸機フィラエの名前は、解読を助けたオベリスクが見つかったナイル川のフィラエ島から",
     "It is named after the Rosetta Stone, the key to Egyptian hieroglyphs. Its lander Philae is named after\nthe Nile island whose obelisk also helped the decipherment"},
    {"Rosetta", 1, "電気は太陽電池でつくるので、太陽から遠く離れて電気が足りなくなる間は、ほとんどの機器を止めて眠った。\n眠っていたのは 2011 年 6 月から 2014 年 1 月までの 31 か月。目覚めの合図が届いた時、管制室は歓声に包まれた",
     "It ran on solar power, so while it was too far from the Sun it shut nearly everything down and slept for\n31 months, June 2011 to January 2014. The control room cheered when its wake-up signal arrived"},
    {"Rosetta", 1, "途中で小惑星シュテインス（2008 年）とルテティア（2010 年）のそばを通って撮影した",
     "On the way it flew past and imaged the asteroids Steins (2008) and Lutetia (2010)"},
    {"Rosetta", 1, "2016 年 9 月、2 年あまり回った彗星の核の表面にゆっくり降りて運用を終えた",
     "In September 2016, after more than two years in orbit, it was set down gently on the comet's nucleus"},
    {"Rosetta", 1, "ドイツのアストリウム社を中心に作り、2004 年 3 月 2 日にアリアン 5 ロケットで\n南米のフランス領ギアナにあるクールーから打ち上げた",
     "Built with Astrium Germany as prime contractor, it was launched on an Ariane 5 from Kourou, French Guiana,\non 2 March 2004"},
    {"Rosetta", 1, "重さ約 3 トンで、その半分あまりは燃料。2 枚の太陽電池パネルは端から端まで約 32 m",
     "It weighed about 3 tonnes, more than half of it propellant. Its two solar wings span about 32 m tip to tip"},
    {"Rosetta", 1, "2014 年 8 月、初めて彗星を回る探査機になった。11 月 12 日に降ろしたフィラエは、体を固定する銛が働かず\n2 回跳ね、日の当たりにくい崖の陰に止まった",
     "In August 2014 it became the first spacecraft to orbit a comet. Philae, released on 12 November, failed to fire\nits anchoring harpoons, bounced twice and came to rest in the shadow of a cliff"},

    {"New Horizons", 1, "地球を出る時の速さは、打ち上げた探査機で最も速い。月の軌道を 9 時間ほどで横切った",
     "It left Earth faster than any other spacecraft launched, crossing the Moon's orbit in about nine hours"},
    {"New Horizons", 1, "冥王星を見つけたクライド・トンボーの遺灰の一部を積んでいる",
     "It carries some of the ashes of Clyde Tombaugh, who discovered Pluto"},
    {"New Horizons", 1, "打ち上げから 7 か月後の 2006 年 8 月、冥王星は惑星から準惑星に分け直された",
     "Seven months after launch, in August 2006, Pluto was reclassified from planet to dwarf planet"},
    {"New Horizons", 1, "木星のスイングバイで冥王星までの旅が約 3 年短くなった。冥王星のあと、2019 年 1 月 1 日に\nカイパーベルト天体アロコスのそばも通った",
     "The Jupiter flyby cut about three years off the trip. After Pluto it flew past the Kuiper belt object Arrokoth\non 1 January 2019"},
    {"New Horizons", 1, "ジョンズ・ホプキンズ大学応用物理研究所（APL）が作った。重さ 478 kg で、グランドピアノほどの大きさ",
     "Built by the Johns Hopkins Applied Physics Laboratory (APL), it weighs 478 kg and is about the size\nof a grand piano"},
    {"New Horizons", 1, "2006 年 1 月 19 日、アトラス V ロケットでケープカナベラルから打ち上げた。電気は 1 基の原子力電池（RTG）でつくる",
     "It was launched on an Atlas V from Cape Canaveral on 19 January 2006. A single RTG makes its electricity"},
    {"New Horizons", 1, "2015 年 7 月 14 日、冥王星の表面から約 1 万 2,500 km を通った。集めたデータをすべて地球に送るのに\n1 年以上かかった",
     "On 14 July 2015 it passed about 12,500 km from Pluto's surface. Sending all the data home took more\nthan a year"},

    {"Juno", 1, "木星まで行った探査機で初めて、太陽電池だけで動く。長さ約 9 m の太陽電池パネルが 3 枚",
     "The first spacecraft to work at Jupiter on solar power alone, with three solar arrays about 9 m long"},
    {"Juno", 1, "木星の強い放射線から電子機器を守るため、壁の厚さ約 1 cm のチタンの箱に入れている",
     "Its electronics sit in a titanium vault with walls about 1 cm thick to survive Jupiter's radiation"},
    {"Juno", 1, "木星の極の上を通る細長い軌道を回り、雲の下の構造や重力、磁場を調べる。\n機体にはガリレオ・ガリレイ、ユーピテル、ユーノーの 3 体のレゴ人形が乗っている",
     "From a long orbit over Jupiter's poles it studies the planet's interior, gravity and magnetic field.\nIt also carries three LEGO figures: Galileo Galilei, Jupiter and Juno"},
    {"Juno", 1, "ロッキード・マーチン社が作り、2011 年 8 月 5 日にアトラス V ロケットでケープカナベラルから打ち上げた。\n燃料を入れた重さは約 3.6 トン",
     "Built by Lockheed Martin, it was launched on an Atlas V from Cape Canaveral on 5 August 2011.\nFully fuelled it weighed about 3.6 tonnes"},
    {"Juno", 1, "2016 年 7 月 4 日（アメリカ時間）、木星を回る軌道に入った",
     "It entered orbit around Jupiter on 4 July 2016 (US time)"},
    {"Juno", 1, "カメラ JunoCam の画像は誰でも使えるように公開され、世界中の人が処理して木星の雲の絵を作っている",
     "Raw images from its JunoCam camera are published for anyone to use, and people around the world process them\ninto pictures of Jupiter's clouds"},

    {"Hayabusa2", 1, "イオンエンジンで小惑星リュウグウへ向かった。初代はやぶさのトラブルの経験を生かして作られた",
     "Ion engines carried it to the asteroid Ryugu. It was built on the lessons of the troubled first Hayabusa"},
    {"Hayabusa2", 1, "2018 年、小型ローバー MINERVA-II1 の 2 台が、小惑星の表面を初めて跳ねて移動した",
     "In 2018 its two MINERVA-II1 rovers became the first to hop across the surface of an asteroid"},
    {"Hayabusa2", 1, "2019 年、2 kg の銅の塊を秒速 2 km で撃ち込んで人工のクレーターを作り、その近くに降りて\n地下から飛び出した物質も集めた",
     "In 2019 it fired a 2 kg copper projectile at 2 km/s to make an artificial crater, then touched down nearby\nto collect material thrown up from below the surface"},
    {"Hayabusa2", 1, "地球に届けた試料は約 5.4 g。アミノ酸などの有機物が見つかった",
     "It delivered about 5.4 g of samples, in which amino acids and other organic molecules were found"},
    {"Hayabusa2", 1, "NEC が作り、2014 年 12 月 3 日に H-IIA ロケットで種子島宇宙センターから打ち上げた。重さ約 600 kg",
     "Built by NEC, it was launched on an H-IIA from the Tanegashima Space Center on 3 December 2014.\nIt weighed about 600 kg"},
    {"Hayabusa2", 1, "ドイツとフランスが作った小型の着陸機 MASCOT も積んでいて、2018 年 10 月にリュウグウの表面に降ろした",
     "It also carried MASCOT, a small German-French lander, which it set down on Ryugu in October 2018"},
    {"Hayabusa2", 1, "試料を入れたカプセルは、2020 年 12 月 6 日（日本時間）にオーストラリアのウーメラ砂漠に着地した",
     "The sample capsule landed in the Woomera desert in Australia on 6 December 2020 (Japan time)"},
    {"Hayabusa2", 2, "延長ミッションの最後の目標、小惑星 1998 KY26 は 10 分ほどで 1 回転する、とても速く自転する小さな小惑星",
     "The final target of the extended mission, 1998 KY26, is a small asteroid that spins once about every 10 minutes"},
    {"Hayabusa2", 2, "1998 KY26 に着くまでに、地球のスイングバイを 2 回重ねる",
     "It will swing past Earth twice more before reaching 1998 KY26"},
    {"Hayabusa2", 2, "1998 KY26 に着くのは 2031 年の予定。打ち上げから 16 年あまりの旅になる",
     "It is due to reach 1998 KY26 in 2031, more than 16 years after launch"},

    {"OSIRIS-REx", 1, "目標のベンヌは、22 世紀後半に地球にぶつかる可能性がわずかにある小惑星",
     "Its target Bennu is an asteroid with a small chance of hitting Earth in the late 22nd century"},
    {"OSIRIS-REx", 1, "2020 年 10 月の採取で腕の先を表面に押し当てると、表面は思ったよりずっと柔らかく、\nそのまま沈み込みかけた。ベンヌの表面は固まっていない石の山だった",
     "When it pressed its sampling head to the surface in October 2020, the ground was far softer than expected\nand it began to sink in. Bennu's surface is loosely packed rubble"},
    {"OSIRIS-REx", 1, "試料が多く取れすぎてふたがきちんと閉まらず、少しこぼれていた。地球に届いたのは約 122 g",
     "It collected so much that the lid could not close properly and some escaped. About 122 g reached Earth"},
    {"OSIRIS-REx", 1, "ロッキード・マーチン社が作り、2016 年 9 月 8 日にアトラス V ロケットでケープカナベラルから打ち上げた。\n燃料を入れた重さは約 2.1 トン",
     "Built by Lockheed Martin, it was launched on an Atlas V from Cape Canaveral on 8 September 2016.\nFully fuelled it weighed about 2.1 tonnes"},
    {"OSIRIS-REx", 1, "ベンヌは直径約 500 m の、そろばん玉のような形の小惑星。表面から小石が宇宙へ飛び出しているのも見つかった",
     "Bennu is a spinning-top-shaped asteroid about 500 m across. The spacecraft even saw pebbles being flung\nfrom its surface into space"},
    {"OSIRIS-REx", 1, "試料のカプセルは 2023 年 9 月 24 日、アメリカのユタ州の砂漠に着地した。NASA が小惑星の試料を持ち帰ったのは初めて",
     "The sample capsule landed in the Utah desert on 24 September 2023, NASA's first asteroid sample return"},
    {"OSIRIS-REx", 2, "アポフィスは 2004 年の発見の直後、2029 年に地球にぶつかる確率が 2.7% と計算されて注目された\n（今は衝突しないことがわかっている）",
     "Soon after its discovery in 2004, Apophis was briefly given a 2.7% chance of hitting Earth in 2029\n(it is now known it will not)"},
    {"OSIRIS-REx", 2, "2029 年 4 月 13 日の接近では、アポフィスはヨーロッパやアフリカから肉眼で見えるほど明るくなる",
     "During the 13 April 2029 approach, Apophis will be visible to the naked eye from Europe and Africa"},
    {"OSIRIS-REx", 2, "試料を届けた後、延長ミッションでは名前を OSIRIS-APEX（オシリス・エイペックス）に変えた",
     "After delivering its sample, the spacecraft was renamed OSIRIS-APEX for its extended mission"},

    {"Parker Solar Probe", 1, "太陽側に厚さ約 11 cm の炭素の熱シールドがあり、表面が 1,000℃ を超えても、陰の機器は室温ほどに保たれる",
     "A carbon heat shield about 11 cm thick faces the Sun. Its front exceeds 1,000 °C while the instruments\nbehind it stay near room temperature"},
    {"Parker Solar Probe", 1, "名前は太陽風を予言した物理学者ユージン・パーカーから。存命中の人の名前が付いた初めての NASA の探査機",
     "It is named after Eugene Parker, who predicted the solar wind, the first NASA spacecraft named after a living person"},
    {"Parker Solar Probe", 1, "2021 年 4 月、初めて太陽のコロナの中に入った。最も近い所では秒速 190 km を超える",
     "In April 2021 it became the first spacecraft to fly through the Sun's corona. At its closest it moves\nat more than 190 km/s"},
    {"Parker Solar Probe", 1, "APL が作り、2018 年 8 月 12 日にデルタ IV ヘビー ロケットでケープカナベラルから打ち上げた。重さ約 700 kg",
     "Built by APL, it was launched on a Delta IV Heavy from Cape Canaveral on 12 August 2018. It weighs about 700 kg"},
    {"Parker Solar Probe", 1, "金星のスイングバイを 7 回重ねて、太陽にだんだん近づいた。2024 年 12 月 24 日には\n太陽の表面から約 610 万 km まで近づいた",
     "Seven Venus flybys brought it ever closer to the Sun. On 24 December 2024 it passed about 6.1 million km\nfrom the Sun's surface"},
    {"Parker Solar Probe", 1, "パーカー博士への献辞の板と、一般から寄せられた 113 万人あまりの名前を収めたメモリーカードを積んでいる",
     "It carries a plaque dedicated to Dr Parker and a memory card with more than 1.13 million names sent in\nby the public"},

    {"BepiColombo", 1, "ESA の MPO と JAXA の「みお」の 2 機の水星探査機を重ねて運び、水星に着いてから分かれる",
     "It carries two Mercury orbiters stacked together, ESA's MPO and JAXA's Mio, which separate on arrival"},
    {"BepiColombo", 1, "太陽に向かって落ちると速くなりすぎるので、地球 1 回・金星 2 回・水星 6 回のスイングバイで\n少しずつブレーキをかける",
     "Falling toward the Sun makes it too fast, so it brakes with gravity assists: one at Earth, two at Venus\nand six at Mercury"},
    {"BepiColombo", 1, "名前は、水星の自転と公転の関係を解き明かし、マリナー10号が水星に何度も近づける軌道を考えたジュゼッペ・コロンボから",
     "It is named after Giuseppe Colombo, who explained Mercury's spin-orbit resonance and devised\nthe orbit that let Mariner 10 return to Mercury again and again"},
    {"BepiColombo", 1, "電気推進のエンジンの不調で、水星を回る軌道に入るのは 2025 年 12 月から 2026 年 11 月に延びた",
     "A problem with its electric propulsion delayed its arrival in Mercury orbit from December 2025 to November 2026"},
    {"BepiColombo", 1, "2026 年 11 月 21 日に水星を回る軌道に入った。不具合で噴射が早く止まり、予定の 58 時間ではなく\n75 時間で回る軌道になったが、2 機は予定どおり 12 月 9 日に分かれた。みおを太陽の熱から守ってきた\n日よけは、12 月 16 日に外す予定だったが、まだ MPO に付いている（2026 年 12 月 23 日の時点）",
     "It entered Mercury orbit on 21 November 2026. A glitch cut the burn short, giving a 75-hour orbit instead of\nthe planned 58 hours, but the two orbiters parted on 9 December as planned. The sunshield that protected Mio\nwas due to be released on 16 December but is still attached to MPO (as of 23 December 2026)"},
    {"BepiColombo", 1, "水星を回る軌道に入った後は、噴射を重ねて軌道を小さくしていき、2027 年 2 月下旬には 1 周 約 3 時間になる\n"
     "（この軌跡は 2026 年 12 月に JPL Horizons から取ったもので、その後の部分は予定）",
     "After entering Mercury orbit it shrinks the orbit with burn after burn, down to about 3 hours per lap by late February 2027\n"
     "(this trajectory was taken from JPL Horizons in December 2026; the part after that is the plan)"},
    {"BepiColombo", 1, "エアバス社を中心に 16 か国の 80 あまりの会社が作り、2018 年 10 月 20 日にアリアン 5 ロケットで\nフランス領ギアナのクールーから打ち上げた",
     "Built by more than 80 companies in 16 countries led by Airbus, it was launched on an Ariane 5 from Kourou,\nFrench Guiana, on 20 October 2018"},
    {"BepiColombo", 1, "打ち上げ時の重さは約 4.1 トン。電気推進のエンジンを持つ運搬用のモジュール（MTM）が 2 機を運び、\n水星に着く前の 2026 年 9 月 3 日に切り離した",
     "It weighed about 4.1 tonnes at launch. A transfer module (MTM) with electric engines carried the two orbiters\nand was cast off on 3 September 2026, before arrival"},

    {"Lucy", 1, "名前は約 320 万年前の人類の祖先の化石「ルーシー」から。トロヤ群小惑星は惑星ができた頃の\n「化石」と考えられている",
     "It is named after \"Lucy\", the 3.2-million-year-old fossil of a human ancestor; the Trojan asteroids\nare thought to be fossils of planet formation"},
    {"Lucy", 1, "直径 7 m あまりの円い太陽電池パネルを 2 枚、扇のように広げている",
     "It unfurled two round solar arrays, each more than 7 m across, like folding fans"},
    {"Lucy", 1, "2023 年 11 月、小惑星ディンキネシュに小さな衛星セラムを見つけた。セラムは 2 つの塊がくっついた形だった",
     "In November 2023 it found that the asteroid Dinkinesh has a small moon, Selam, which turned out\nto be two lobes stuck together"},
    {"Lucy", 1, "1 機でこれまでで最も多くの小惑星を訪れる。木星の前と後ろの 2 つのトロヤ群を両方巡る",
     "It will visit more asteroids than any other mission, touring both Trojan swarms ahead of and behind Jupiter"},
    {"Lucy", 1, "ロッキード・マーチン社が作り、2021 年 10 月 16 日にアトラス V ロケットでケープカナベラルから打ち上げた。\n燃料を入れた重さは約 1.5 トン",
     "Built by Lockheed Martin, it was launched on an Atlas V from Cape Canaveral on 16 October 2021.\nFully fuelled it weighed about 1.5 tonnes"},
    {"Lucy", 1, "化石のルーシーの名前は、ビートルズの歌「ルーシー・イン・ザ・スカイ・ウィズ・ダイアモンズ」から",
     "The fossil Lucy was itself named after the Beatles song \"Lucy in the Sky with Diamonds\""},
    {"Lucy", 1, "未来の人へのメッセージの板を積んでいる。ビートルズのメンバーなどの言葉と、打ち上げの日の惑星の位置の図",
     "It carries a plaque for future generations, with words from the Beatles and others and a diagram\nof the planets' positions on launch day"},

    {"DART", 1, "小惑星の軌道を体当たりで変えられるかを確かめる、初めての惑星防衛の実験",
     "The first planetary defence test: can an impact change an asteroid's orbit?"},
    {"DART", 1, "衝突の様子は、15 日前に切り離したイタリアの小型衛星 LICIACube が撮影した",
     "The Italian CubeSat LICIACube, released 15 days earlier, photographed the impact"},
    {"DART", 1, "2022 年 9 月 26 日の衝突で、ディモルフォスがディディモスを回る周期は約 33 分短くなった",
     "The impact on 26 September 2022 shortened Dimorphos's orbit around Didymos by about 33 minutes"},
    {"DART", 1, "APL が作り、2021 年 11 月 24 日にファルコン 9 ロケットでカリフォルニア州のバンデンバーグから打ち上げた。\n重さ約 600 kg",
     "Built by APL, it was launched on a Falcon 9 from Vandenberg, California, on 24 November 2021.\nIt weighed about 600 kg"},
    {"DART", 1, "最後はカメラ DRACO の画像を見ながら自分で狙いを定め、秒速約 6.1 km でぶつかった",
     "In its final hours it steered itself using images from its DRACO camera and struck at about 6.1 km/s"},

    {"James Webb Space Telescope", 1, "主鏡は金でおおった 18 枚の六角形の鏡を合わせた直径 6.5 m。ロケットに入るよう折りたたんで打ち上げた",
     "Its 6.5 m mirror is made of 18 gold-coated hexagonal segments, folded to fit inside the rocket"},
    {"James Webb Space Telescope", 1, "テニスコートほどの 5 層の日よけで太陽・地球・月の光と熱をさえぎり、赤外線で遠い宇宙の\n初期の銀河を見る",
     "A five-layer sunshield the size of a tennis court blocks the light and heat of the Sun, Earth and Moon,\nso it can see the earliest galaxies in infrared"},
    {"James Webb Space Telescope", 1, "2021 年 12 月 25 日にアリアン 5 で打ち上げた。軌道がとても正確で燃料が節約でき、\n20 年以上観測できる見込み",
     "It launched on an Ariane 5 on 25 December 2021. The launch was so accurate that the saved fuel\nshould let it work for more than 20 years"},
    {"James Webb Space Telescope", 1, "NASA・ESA・カナダ宇宙庁の共同の宇宙望遠鏡。ノースロップ・グラマン社が中心になって作った。重さ約 6.2 トン",
     "A joint telescope of NASA, ESA and the Canadian Space Agency, built with Northrop Grumman as prime contractor.\nIt weighs about 6.2 tonnes"},
    {"James Webb Space Telescope", 1, "太陽と反対側、地球から約 150 万 km 先のラグランジュ点 L2 のまわりを回る。打ち上げから約 1 か月で着いた",
     "It orbits the L2 Lagrange point, about 1.5 million km from Earth on the side away from the Sun,\nwhich it reached about a month after launch"},
    {"James Webb Space Telescope", 1, "日よけは長さ約 21 m・幅約 14 m。打ち上げ後、2 週間ほどかけて少しずつ広げた",
     "Its sunshield is about 21 m by 14 m and was unfolded step by step over about two weeks after launch"},

    {"JUICE", 1, "ESA の木星氷衛星探査機。最後はガニメデを回る、地球の月以外の衛星を回る初めての探査機になる",
     "ESA's Jupiter Icy Moons Explorer. It will end up orbiting Ganymede, the first spacecraft to orbit a moon\nother than ours"},
    {"JUICE", 1, "2024 年 8 月、月と地球のそばを 1 日おいて続けて通る、初めての「月・地球スイングバイ」をした",
     "In August 2024 it made the first lunar-Earth flyby, passing the Moon and then Earth a day later"},
    {"JUICE", 1, "打ち上げ後、長さ 16 m のレーダーのアンテナが引っかかって開かず、機体を揺らすなどして 1 か月後に開いた",
     "After launch its 16 m radar antenna was stuck; it was freed a month later, in part by jolting the spacecraft"},
    {"JUICE", 1, "エアバス社が作り、2023 年 4 月 14 日にアリアン 5 ロケットでクールーから打ち上げた。\n燃料を入れた重さは約 6 トン",
     "Built by Airbus, it was launched on an Ariane 5 from Kourou on 14 April 2023. Fully fuelled it weighed\nabout 6 tonnes"},
    {"JUICE", 1, "太陽電池パネルは合わせて約 85 平方メートル。木星のあたりでは太陽の光の強さが地球の約 27 分の 1 しかない",
     "Its solar arrays total about 85 square metres: at Jupiter sunlight is only about 1/27 as strong as at Earth"},
    {"JUICE", 1, "木星には 2031 年 7 月に着き、2034 年 12 月にガニメデを回る軌道に入る予定",
     "It is due to reach Jupiter in July 2031 and to enter orbit around Ganymede in December 2034"},

    {"Psyche", 1, "目標の小惑星プシケは、惑星になりかけた天体の金属の核がむき出しになったものかもしれない",
     "Its target, asteroid Psyche, may be the exposed metal core of a planet-building body"},
    {"Psyche", 1, "ホール効果スラスターという電気推進で進む。キセノンを使い、青い光を出す",
     "It is driven by Hall-effect thrusters, electric engines that use xenon and glow blue"},
    {"Psyche", 1, "レーザー光で地球と通信する実験（深宇宙光通信）も載せていて、2023 年 12 月には約 3,100 万 km 先から猫の動画を送った",
     "It also carries a laser communication experiment (Deep Space Optical Communications) that in December 2023\nsent a cat video from about 31 million km away"},
    {"Psyche", 1, "JPL が中心になり、機体の本体はマクサー社が作った。2023 年 10 月 13 日にファルコン・ヘビー ロケットで\nケネディ宇宙センターから打ち上げた",
     "Led by JPL, with the main body built by Maxar, it was launched on a Falcon Heavy from Kennedy Space Center\non 13 October 2023"},
    {"Psyche", 1, "燃料を入れた重さは約 2.7 トン。火星のスイングバイ（2026 年 5 月）で向きを変え、2029 年に小惑星プシケに着く予定",
     "Fully fuelled it weighed about 2.7 tonnes. A Mars flyby in May 2026 bends its path toward Psyche,\nwhich it is due to reach in 2029"},

    {"Hera", 1, "ESA の初めての惑星防衛のミッション。名前はギリシア神話の女神ヘラから",
     "ESA's first planetary defence mission, named after the Greek goddess Hera"},
    {"Hera", 1, "2025 年 3 月の火星スイングバイで、火星の小さな衛星ダイモスを撮影した",
     "During its March 2025 Mars flyby it imaged the small Martian moon Deimos"},
    {"Hera", 1, "DART の衝突で、ディモルフォスがどれほど重く、どれほど動いたかを測り、体当たりの効果を確かめる",
     "It will measure Dimorphos's mass and how much it moved, to work out exactly how effective DART's impact was"},
    {"Hera", 1, "ドイツのブレーメンにある OHB 社を中心に作り、2024 年 10 月 7 日にファルコン 9 ロケットで\nケープカナベラルから打ち上げた。燃料を入れた重さは約 1.1 トン",
     "Built by a consortium led by OHB in Bremen, Germany, it was launched on a Falcon 9 from Cape Canaveral\non 7 October 2024. Fully fuelled it weighed about 1.1 tonnes"},

    {"Europa Clipper", 1, "NASA が作った惑星探査機で最大。太陽電池パネルを広げると端から端まで約 30 m",
     "The largest planetary spacecraft NASA has built: about 30 m across with its solar arrays deployed"},
    {"Europa Clipper", 1, "エウロパの氷の下の海が生命のすめる環境かを調べる。木星を回りながらエウロパのそばを約 50 回通る",
     "It will investigate whether the ocean under Europa's ice could support life, flying past Europa about 50 times\nwhile orbiting Jupiter"},
    {"Europa Clipper", 1, "機体には詩人エイダ・リモンが書いた詩と、世界中から寄せられた 260 万人あまりの名前が載っている",
     "It carries a poem by Ada Limón and the names of more than 2.6 million people from around the world"},
    {"Europa Clipper", 1, "JPL と APL が作り、2024 年 10 月 14 日にファルコン・ヘビー ロケットでケネディ宇宙センターから打ち上げた。\n燃料を入れた重さは約 6 トンで、その半分近くが燃料",
     "Built by JPL and APL, it was launched on a Falcon Heavy from Kennedy Space Center on 14 October 2024.\nFully fuelled it weighed about 6 tonnes, nearly half of it propellant"},
    {"Europa Clipper", 1, "木星には 2030 年 4 月に着く予定。途中で火星（2025 年 3 月）と地球（2026 年 12 月）でスイングバイする",
     "It is due to reach Jupiter in April 2030, after gravity assists at Mars (March 2025) and Earth (December 2026)"},

    {"NEAR Shoemaker", 1, "NASA の「ディスカバリー計画」（少ない費用で早く作る探査機の計画）の最初のミッション。APL が作り、\n1996 年 2 月 17 日にデルタ II ロケットでケープカナベラルから打ち上げた。重さ約 800 kg",
     "The first mission of NASA's Discovery Program of low-cost, quickly built probes. Built by APL, it was launched\non a Delta II from Cape Canaveral on 17 February 1996. It weighed about 800 kg"},
    {"NEAR Shoemaker", 1, "名前は「地球に近づく小惑星へのランデブー」（Near Earth Asteroid Rendezvous）の頭文字。\n2000 年に、惑星科学者ユージン・シューメーカーの名前が加えられた",
     "Its name stands for Near Earth Asteroid Rendezvous. In 2000 it was renamed in honour of\nthe planetary scientist Eugene Shoemaker"},
    {"NEAR Shoemaker", 1, "1997 年 6 月に近づいた小惑星マチルダは真っ黒で、密度は水の 1.3 倍ほどしかない。\n中はすき間だらけの岩の寄せ集めと考えられる",
     "Mathilde, which it passed in June 1997, is pitch black and only about 1.3 times as dense as water,\nprobably a loose pile of rubble full of voids"},
    {"NEAR Shoemaker", 1, "1998 年 12 月 20 日、エロスを回る軌道に入るためのエンジンの噴射が途中で止まり、エロスを通り過ぎた。\n立て直した後、1 年あまり太陽を回ってエロスに戻ってきた",
     "On 20 December 1998 the engine burn to enter orbit around Eros aborted, and it sailed past.\nAfter recovering, it circled the Sun for another year and came back"},
    {"NEAR Shoemaker", 1, "エロスは 1898 年に見つかった、地球に近づく小惑星として最初に知られた天体",
     "Eros, discovered in 1898, was the first asteroid found to come close to Earth"},
    {"NEAR Shoemaker", 2, "エロスを回った 1 年で、16 万枚あまりの写真を撮った",
     "In its year in orbit around Eros it took more than 160,000 images"},
    {"NEAR Shoemaker", 2, "着陸用の脚は無いので、2 枚の太陽電池パネルの縁と機体の底で地表に触れて止まった",
     "Having no landing legs, it came to rest on the edges of two solar panels and the bottom of its body"},

    {"Stardust", 1, "塵を集めるのは、テニスラケットのような枠に並べたエアロゲル。ほとんどが空気のとても軽いガラスの泡で、\n秒速 6 km でぶつかる塵を壊さずに受け止める",
     "Dust was caught in aerogel set in a frame like a tennis racket: an ultralight glass foam that is almost all air,\nable to stop grains arriving at 6 km/s without destroying them"},
    {"Stardust", 1, "ロッキード・マーティン社が作り、1999 年 2 月 7 日にデルタ II ロケットでケープカナベラルから打ち上げた。\n重さ約 390 kg",
     "Built by Lockheed Martin, it was launched on a Delta II from Cape Canaveral on 7 February 1999.\nIt weighed about 390 kg"},
    {"Stardust", 1, "彗星へ向かう途中で、太陽系の外から流れ込む星間の塵も、エアロゲルの裏側で集めた",
     "On the way to the comet it also collected interstellar dust streaming into the solar system, on the back of its aerogel"},
    {"Stardust", 1, "2002 年の小惑星アンネフランクへの接近は、ヴィルト第 2 彗星の前の予行演習だった\n（このシミュレータのアンネフランクは形のデータが無いので、球で代えている）",
     "The 2002 flyby of asteroid Annefrank was a rehearsal for Wild 2\n(this simulator has no shape model for Annefrank, so it is shown as a sphere)"},
    {"Stardust", 1, "持ち帰った彗星の塵からは、太陽のすぐ近くの高い温度でできた鉱物や、アミノ酸のグリシンが見つかった",
     "The comet dust it brought back contained minerals formed at high temperatures close to the Sun,\nand the amino acid glycine"},
    {"Stardust", 2, "NExT は「テンペル第 1 彗星の新しい探査」（New Exploration of Tempel 1）の頭文字",
     "NExT stands for New Exploration of Tempel 1"},
    {"Stardust", 2, "2011 年 3 月 24 日、残った燃料を噴き切って運用を終えた。今も太陽を回っている\n（データの後の位置は、最後の軌道のまま回るとした推定）",
     "On 24 March 2011 it burned the last of its propellant and was switched off. It still orbits the Sun\n(its position after the data is an estimate assuming its last orbit continues)"},

    {"Deep Impact", 1, "ボール・エアロスペース社が作り、2005 年 1 月 12 日にデルタ II ロケットでケープカナベラルから打ち上げた。\n衝突機を含めた重さは約 1 トン",
     "Built by Ball Aerospace, it was launched on a Delta II from Cape Canaveral on 12 January 2005.\nWith its impactor it weighed about 1 tonne"},
    {"Deep Impact", 1, "重さ 372 kg の衝突機のうち 113 kg は、前に付けた銅の板。彗星には銅がほとんど無いので、\n噴き上がった物質を測る時に区別しやすい",
     "113 kg of the 372 kg impactor was copper plating at the front: comets contain almost no copper,\nso it would not be confused with the comet's own material"},
    {"Deep Impact", 1, "彗星の核の表面の下に何があるかを、穴を開けて確かめる初めての実験。衝突はアメリカの独立記念日の\n7 月 4 日で、「宇宙の花火」と呼ばれた",
     "The first experiment to dig into a comet to see what lies beneath the surface. The impact came on 4 July,\nUS Independence Day, and was dubbed cosmic fireworks"},
    {"Deep Impact", 1, "衝突機には、一般から寄せられた約 62 万人の名前を記録した CD が積まれていた",
     "The impactor carried a CD with the names of about 620,000 members of the public"},
    {"Deep Impact", 2, "EPOXI は、系外惑星の観測（EPOCh）と彗星の探査（DIXI）の 2 つの計画の名前を合わせたもの",
     "EPOXI combines the names of its two parts: an exoplanet survey (EPOCh) and a comet flyby (DIXI)"},
    {"Deep Impact", 2, "ハートレー第 2 彗星は大きさの割に水を多く出す、とても活発な彗星。核から飛び出す氷のかけらが\n水を補っていると考えられる",
     "Hartley 2 gives off far more water than a nucleus its size should: chunks of ice blown off the nucleus\nare thought to supply the extra"},
    {"Deep Impact", 2, "2013 年 8 月に連絡が途絶えた。機体の時計の数が上限に達して、コンピュータが再起動を繰り返したとみられる。\n今も太陽を回っている（データの後の位置は、最後の軌道のまま回るとした推定）",
     "Contact was lost in August 2013, apparently when its clock counter overflowed and the computers kept rebooting.\nIt still orbits the Sun (its position after the data is an estimate assuming its last orbit continues)"},

    {"MESSENGER", 1, "名前は「水星の表面・宇宙環境・地球化学・測距」の英語の頭文字（MErcury Surface, Space ENvironment,\nGEochemistry, and Ranging）で、英語の「使者」にかけている",
     "Its name, MErcury Surface, Space ENvironment, GEochemistry, and Ranging, spells out \"messenger\""},
    {"MESSENGER", 1, "水星のまわりでは日差しが地球の 11 倍にもなる。セラミックの布の日よけを常に太陽へ向け、\n機器を室温に保った",
     "Sunlight at Mercury is up to 11 times stronger than at Earth. A ceramic-cloth sunshade always faced the Sun,\nkeeping the instruments at room temperature"},
    {"MESSENGER", 1, "APL が作り、2004 年 8 月 3 日にデルタ II ロケットでケープカナベラルから打ち上げた。\n重さ約 1.1 トンで、その半分あまりが燃料",
     "Built by APL, it was launched on a Delta II from Cape Canaveral on 3 August 2004.\nIt weighed about 1.1 tonnes, more than half of it propellant"},
    {"MESSENGER", 1, "水星を回るには、太陽へ落ちていく速さを抑えなければならない。地球・金星・水星で 6 回のスイングバイを重ね、\n6 年半かけて減速した",
     "To orbit Mercury it had to shed the speed it gained falling toward the Sun. It took six gravity assists at Earth,\nVenus and Mercury, and six and a half years"},
    {"MESSENGER", 1, "水星を訪れたのは、1974〜75 年のマリナー10号以来 30 年あまりぶり。マリナー10号が撮れなかった\n残りの半分の表面も撮った",
     "It was the first visit to Mercury since Mariner 10 in 1974-75, more than 30 years earlier,\nand it imaged the half of the surface Mariner 10 never saw"},
    {"MESSENGER", 2, "4 年あまりで水星を 4,000 回あまり回り、27 万枚あまりの写真を撮った",
     "In just over four years it circled Mercury more than 4,000 times and took more than 270,000 images"},
    {"MESSENGER", 2, "水星の表面のあちこちに、明るく浅いくぼみ（ホロウ）を見つけた。揮発しやすい物質が抜けてできたと\n考えられ、今もできつつあるのかもしれない",
     "It found bright, shallow hollows all over the surface, thought to form as volatile material escapes;\nsome may still be forming today"},

    {"Dawn", 1, "イオンエンジンでキセノンのイオンを秒速 約 30 km で噴き出して進む。力は紙 1 枚の重さほどだが、\n何年も噴き続け、合わせて秒速 約 11.5 km も速さを変えた。探査機が自分のエンジンで変えた速さで最大",
     "Its ion engines shot out xenon ions at about 30 km/s. The thrust was about the weight of a sheet of paper,\nbut over years it added up to a change of about 11.5 km/s, more than any other spacecraft's own engines"},
    {"Dawn", 1, "JPL が運用し、オービタル・サイエンシズ社が作った。2007 年 9 月 27 日にデルタ II ロケットで\nケープカナベラルから打ち上げた。重さ約 1.2 トン",
     "Operated by JPL and built by Orbital Sciences, it was launched on a Delta II from Cape Canaveral\non 27 September 2007. It weighed about 1.2 tonnes"},
    {"Dawn", 1, "太陽電池パネルは端から端まで約 20 m。太陽から遠い小惑星帯でもイオンエンジンを動かせるよう大きく作った",
     "Its solar arrays spanned about 20 m, big enough to run the ion engines in the asteroid belt far from the Sun"},
    {"Dawn", 1, "名前の「ドーン（夜明け）」は、太陽系ができたばかりの頃の姿を残すベスタとケレスを調べることから",
     "Its name means the dawn of the solar system, whose early days Vesta and Ceres preserve"},
    {"Dawn", 1, "地球に落ちてくる隕石のうち HED 隕石と呼ばれる仲間はベスタから来たと考えられていて、\nドーンの観測で確かめられた",
     "The HED meteorites that fall to Earth were thought to come from Vesta, and Dawn confirmed it"},
    {"Dawn", 2, "ケレスでは、高さ 約 4 km の孤立した山「アフナ山」を見つけた。泥のような氷が噴き出してできた\n氷の火山と考えられている",
     "At Ceres it found Ahuna Mons, a lone mountain about 4 km high, thought to be an ice volcano\nbuilt by erupting muddy ice"},
    {"Dawn", 2, "姿勢を変えるための燃料ヒドラジンが尽きて、2018 年 11 月 1 日に運用を終えた。今もケレスを回っていて、\n少なくとも 20 年は落ちない（運用の後の位置は、最後の軌道のまま回るとした推定）",
     "It ran out of hydrazine for pointing and fell silent on 1 November 2018. It still orbits Ceres and will not crash\nfor at least 20 years (its position after the mission is an estimate assuming its last orbit continues)"},

    {"Ulysses", 1, "ESA が作り、1990 年 10 月 6 日にスペースシャトル・ディスカバリーから送り出した。重さ約 370 kg。\n2 段の上段ロケットで、当時の人工物で最も速く地球を離れた",
     "Built by ESA, it was deployed from the Space Shuttle Discovery on 6 October 1990. It weighed about 370 kg,\nand two upper stages sent it away from Earth faster than any spacecraft before it"},
    {"Ulysses", 1, "太陽の極の上へ行くには、地球の公転の速さ（秒速 30 km）ごと向きを変えなければならず、ロケットでは\nとても足りない。そこで木星の重力で、黄道面の外へ投げ上げてもらった",
     "Flying over the Sun's poles means turning Earth's whole 30 km/s orbital speed sideways, far beyond any rocket.\nSo Jupiter's gravity was used to fling it out of the plane of the planets"},
    {"Ulysses", 1, "太陽から 5 AU まで離れるので、太陽電池ではなく原子力電池（RTG）1 基で電気をまかなった",
     "Since it would travel 5 AU from the Sun, its power came not from solar panels but from a single RTG"},
    {"Ulysses", 1, "名前は、ダンテの『神曲』の中で「人の住まない世界」を目指して船出するユリシーズ（オデュッセウス）から",
     "It is named after Ulysses (Odysseus) in Dante's Inferno, who sails off in search of the uninhabited world"},
    {"Ulysses", 2, "1996 年、思いがけず百武彗星の尾を横切った。核から 3.8 AU（約 5.7 億 km）も離れた所で、\n彗星の尾の長さの当時の記録になった",
     "In 1996 it unexpectedly crossed the tail of Comet Hyakutake 3.8 AU (about 570 million km) from the nucleus,\nsetting what was then the record for the length of a comet's tail"},
    {"Ulysses", 2, "太陽系の外から流れ込む星間のヘリウムの原子や塵も、直接とらえて測った",
     "It also caught and measured interstellar helium atoms and dust streaming into the solar system"},
    {"Ulysses", 2, "太陽風の磁場の強さ（太陽から外への向きの成分）は、極の上でも赤道の近くでもほぼ同じだと分かった",
     "It found that the strength of the solar wind's outward magnetic field is about the same over the poles as near the equator"},
    {"Ulysses", 2, "ESA と NASA の共同の計画。機体は ESA、打ち上げと原子力電池は NASA が受け持った",
     "A joint ESA-NASA mission: ESA built the spacecraft, NASA provided the launch and the RTG"},

    {"Hayabusa", 1, "2003 年 5 月 9 日に M-V ロケットで鹿児島の内之浦から打ち上げた。重さ約 510 kg。\nイオンエンジンで小惑星へ行き、試料を持ち帰る技術を試す探査機だった",
     "It was launched on an M-V rocket from Uchinoura, Kagoshima, on 9 May 2003. It weighed about 510 kg,\nand was built to test ion-engine travel to an asteroid and the return of samples"},
    {"Hayabusa", 1, "イトカワは長さ 約 535 m の、ラッコのような形の小惑星。名前は日本のロケット開発の父、糸川英夫から",
     "Itokawa is a sea-otter-shaped asteroid about 535 m long, named after Hideo Itokawa, the father of Japanese rocketry"},
    {"Hayabusa", 1, "イトカワを離れる前に燃料が漏れ、2005 年 12 月から 7 週間ほど通信が途絶えた。立て直しに時間が\nかかり、帰りは予定の 2007 年から 3 年延びた",
     "Before leaving Itokawa it sprang a fuel leak, and contact was lost for about seven weeks from December 2005.\nRecovery took so long that its return slipped three years, from 2007 to 2010"},
    {"Hayabusa", 1, "2009 年 11 月、動いていたイオンエンジンが止まった。壊れていない部分どうし（A の中和器と B のイオン源）を\nつないで動かし、帰り道を続けた",
     "In November 2009 its working ion engine failed. Engineers combined the healthy parts of two engines\n(the neutralizer of A and the ion source of B) and kept it heading home"},
    {"Hayabusa", 1, "カプセルからはイトカワの微粒子 約 1,500 個が見つかった。小惑星の物質を地球に持ち帰った初めての例",
     "About 1,500 grains from Itokawa were found in the capsule: the first material ever brought back from an asteroid"},

    {"Mars Orbiter Mission", 1, "インド宇宙研究機関（ISRO）の初めての惑星探査機。2013 年 11 月 5 日、PSLV ロケットで\nシュリーハリコータから打ち上げた。重さ 1,340 kg（そのうち燃料が 852 kg）",
     "The Indian Space Research Organisation's first planetary mission, launched on a PSLV rocket from Sriharikota\non 5 November 2013. It weighed 1,340 kg, 852 kg of it propellant"},
    {"Mars Orbiter Mission", 1, "PSLV は火星へ直接送るには力が足りないので、まず地球を回る長円の軌道に入り、近地点で\nエンジンを噴いて少しずつ遠地点を上げてから火星へ向かった",
     "The PSLV was not powerful enough to send it straight to Mars, so it first went into an elongated Earth orbit and raised\nits apogee step by step with burns at perigee before heading for Mars"},
    {"Mars Orbiter Mission", 1, "費用は 約 45 億ルピー（約 7,400 万ドル）。宇宙を舞台にしたハリウッド映画の制作費より安いと話題になった",
     "It cost about 4.5 billion rupees (about 74 million dollars), less than some Hollywood space films"},
    {"Mars Orbiter Mission", 1, "大気のメタンを測る装置やカラーカメラなど、5 つの観測装置（合わせて 15 kg）を積んでいる",
     "It carries five instruments weighing 15 kg in all, including a methane sensor and a colour camera"},
    {"Mars Orbiter Mission", 1, "火星を回る軌道は高さ 約 370 × 8 万 km の長円で、1 周 約 3 日。遠い所からは、火星の全体を\n1 枚の写真に収められる",
     "Its Martian orbit is an ellipse about 370 × 80,000 km high, taking about three days per lap. From the far end\nit can fit the whole planet in a single picture"},
    {"Mars Orbiter Mission", 1, "火星を回る間の軌跡は JPL Horizons のものを直して使っている。いくつもの解をつないだもので、継ぎ目で\n"
     "位置が跳ぶ所が 約 270 か所（多くは数十 km、大きい所は 1,000 km あまり）あり、重力の計算でつないだ（継ぎ目の前後 数時間〜1 日の道は推定）",
     "Its trajectory around Mars is a repaired version of the JPL Horizons one, which is stitched from many solutions and\n"
     "jumps at about 270 seams, mostly by tens of km and at most by just over 1,000 km. Those were joined with gravity\n"
     "calculations (a few hours to a day around each seam is an estimate)"},
    {"Mars Orbiter Mission", 1, "2022 年 4 月に通信が途絶え、10 月に ISRO が運用の終わりを発表した。今も火星を回っているとみられる\n"
     "（データの後の位置は、最後の軌道のまま回るとした推定）",
     "Contact was lost in April 2022, and ISRO declared the mission over that October. It is thought to still orbit Mars\n"
     "(its position after the data is an estimate assuming its last orbit continues)"},

    {"Tianwen-1", 1, "中国の初めての火星探査機。周回機・着陸機・探査車をまとめて送り、1 回の旅で周回・着陸・走行の\nすべてを成し遂げた",
     "China's first Mars mission. It sent an orbiter, lander and rover together and achieved orbiting, landing\nand roving all on its first attempt"},
    {"Tianwen-1", 1, "2020 年 7 月 23 日、長征 5 号ロケットで海南島の文昌から打ち上げた。重さ 約 5 トン",
     "It was launched on a Long March 5 from Wenchang on Hainan Island on 23 July 2020, weighing about 5 tonnes"},
    {"Tianwen-1", 1, "名前の「天問」は、古代中国の詩人 屈原が、天と自然について 170 あまりの問いを連ねた詩から",
     "Its name, \"Questions to Heaven\", comes from a poem by the ancient Chinese poet Qu Yuan that asks over 170 questions about the sky and nature"},
    {"Tianwen-1", 1, "この軌跡は中国の公式のものではない。世界の有志がアマチュアの電波望遠鏡で探査機の電波を受け、\n位置を求めたもの",
     "This trajectory is not an official Chinese one: volunteers around the world picked up the spacecraft's signals\nwith amateur radio telescopes and worked out its position"},
    {"Tianwen-1", 1, "2020 年 10 月 9 日、太陽を回る途中で大きくエンジンを噴き（深宇宙機動）、火星へ向かう道を整えた",
     "On 9 October 2020, partway around the Sun, it made a large burn (a deep-space manoeuvre) to set its course for Mars"},
    {"Tianwen-1", 1, "探査車「祝融」の名前は、中国の神話の火の神から。重さ 240 kg で、火星の地面を 1.9 km 走った",
     "The Zhurong rover is named after the god of fire in Chinese mythology. Weighing 240 kg, it drove 1.9 km across Mars"},

    {"Chandrayaan-3", 1, "2019 年のチャンドラヤーン 2 号の着陸機は、着陸の直前に高さ 約 2 km で通信が途絶え、月面に墜落した。\n3 号はそのやり直しで、脚を丈夫にし、着陸できる範囲を広げて作られた",
     "Chandrayaan-2's lander lost contact about 2 km up just before landing in 2019 and crashed. Chandrayaan-3 was the retry,\nwith sturdier legs and a larger landing zone"},
    {"Chandrayaan-3", 1, "2023 年 7 月 14 日、LVM3 ロケットでシュリーハリコータから打ち上げた。重さ 3,900 kg（推進モジュール\n2,148 kg、着陸機と探査車 1,752 kg）",
     "It was launched on an LVM3 rocket from Sriharikota on 14 July 2023, weighing 3,900 kg (propulsion module 2,148 kg,\nlander and rover 1,752 kg)"},
    {"Chandrayaan-3", 1, "強いロケットで一気に月へ向かわず、地球を回りながら少しずつ軌道を広げて、燃料を節約した",
     "Instead of flying straight to the Moon on a powerful rocket, it saved fuel by widening its Earth orbit step by step"},
    {"Chandrayaan-3", 1, "着陸機ヴィクラムの名前は、インドの宇宙開発の父 ヴィクラム・サラバイから。探査車プラギャンは\nサンスクリット語で「知恵」",
     "The Vikram lander is named after Vikram Sarabhai, father of the Indian space programme; Pragyan means \"wisdom\" in Sanskrit"},
    {"Chandrayaan-3", 1, "着陸機と探査車は、月の昼の 1 日（地球の 約 14 日）だけ働くように作られている。着陸した場所は\n「シヴァ・シャクティ・ポイント」と名付けられた",
     "The lander and rover were built to work for one lunar day (about 14 Earth days). The landing site was named\nShiv Shakti Point"},

    {"SLIM", 1, "2023 年 9 月 7 日 8:42（日本時間）、X 線天文衛星 XRISM と一緒に H-IIA ロケット 47 号機で種子島から打ち上げた。\n打ち上げの時の重さ 約 590 kg の小さな着陸機",
     "It was launched from Tanegashima at 08:42 Japan time on 7 September 2023 on H-IIA flight 47, together with the X-ray\nastronomy satellite XRISM. A small lander of about 590 kg at launch"},
    {"SLIM", 1, "「月面のスナイパー」と呼ばれ、狙った所の 100 m 以内に降りる「ピンポイント着陸」を確かめるための機体。\nこれまでの着陸は、数 km〜十数 km の広さの範囲のどこかを狙うものだった",
     "Nicknamed the \"Moon Sniper\", it was built to prove a pinpoint landing within 100 m of a chosen spot; earlier landings\naimed only somewhere inside a zone kilometres across"},
    {"SLIM", 1, "月へ真っすぐ向かわず、月のスイングバイと太陽の重力を使って 4 か月かけて大回りし、燃料を節約した",
     "Rather than heading straight for the Moon, it took four months looping out with a lunar swingby and the Sun's gravity,\nsaving fuel"},
    {"SLIM", 1, "この軌跡は JPL Horizons のものを直して使っている。いくつもの解をつないだもので、継ぎ目で位置が跳んだり、\n2 週間分の位置がずれていたりする所があり、そこを重力の計算でつないだ（継ぎ目の前後数時間〜1 日の道は推定）",
     "This trajectory is a repaired version of the JPL Horizons one, which is stitched from many solutions: it jumps at the\nseams and is offset for two weeks. Those parts were joined with gravity calculations (a few hours to a day around each\nseam is an estimate)"},
    {"SLIM", 1, "逆立ちの姿勢で止まったが、9 日後に西から日が当たって目を覚まし、月の夜を 3 回越えた。最後に応答したのは\n2024 年 4 月",
     "Though it came to rest upside down, it woke nine days later when the sunlight came from the west, and survived three lunar\nnights. It last answered in April 2024"},
    {"Akatsuki", 1, "2010 年 5 月 21 日 6:58（日本時間）、H-IIA ロケット 17 号機で種子島から打ち上げた。太陽の光の圧力で進む\n"
     "帆の実験機 IKAROS も同じロケットで打ち上げた。重さ 約 500 kg の、日本の初めての金星探査機",
     "It was launched from Tanegashima at 06:58 Japan time on 21 May 2010 on H-IIA flight 17, together with IKAROS, an experiment\n"
     "in sailing on the pressure of sunlight. At about 500 kg it was Japan's first Venus probe"},
    {"Akatsuki", 1, "金星は分厚い雲に覆われ、雲の上では秒速 約 100 m の風が吹いて、4 日ほどで金星を一周する（金星の自転は\n"
     "243 日）。この「スーパーローテーション」の仕組みを、赤外線と紫外線のカメラで雲を撮って調べる",
     "Venus is covered in thick cloud, and at the cloud tops winds of about 100 m/s carry the atmosphere round the planet in\n"
     "about four days (Venus itself turns once in 243). It photographs the clouds in infrared and ultraviolet to study\n"
     "this \"super-rotation\""},
    {"Akatsuki", 1, "高利得アンテナは直径 1.6 m の平らな板。皿の形だと太陽の光を一点に集めて熱くなるので、平らにした",
     "Its high-gain antenna is a flat plate 1.6 m across: a dish would focus sunlight and overheat, so it was made flat"},
    {"Akatsuki", 1, "金星を通り過ぎた後は、金星より内側（太陽から 0.61〜0.74 AU）を 203 日で回った。金星は 225 日で回るので、\n"
     "5 年たってもう一度追いつく。作られた時の想定より太陽に近く、熱に耐えながら待った",
     "After missing Venus it circled the Sun inside Venus's orbit (0.61–0.74 AU) every 203 days. Venus takes 225, so the\n"
     "two met again five years later. It waited out the heat, closer to the Sun than it had been designed for"},
    {"Akatsuki", 1, "金星を回る間の軌跡は JPL Horizons のものを直して使っている。いくつもの解をつないだもので、継ぎ目で\n"
     "位置が数 km〜百数十 km 跳ぶので、重力の計算でつないだ（継ぎ目の前後 数時間〜1 日の道は推定）",
     "The trajectory around Venus is a repaired version of the JPL Horizons one, which is stitched from many solutions and\n"
     "jumps by a few km to over a hundred km at the seams. Those were joined with gravity calculations (a few hours to a day\n"
     "around each seam is an estimate)"},
    {"Akatsuki", 1, "2024 年 4 月に通信が途絶え、2025 年 9 月 18 日に JAXA が運用を終えた。今も金星を回っているとみられる\n"
     "（データの後の位置は、最後の軌道のまま回るとした推定）",
     "Contact was lost in April 2024, and JAXA ended its operations on 18 September 2025. It is thought to still orbit Venus\n"
     "(its position after the data is an estimate assuming its last orbit continues)"},
    {"Venus Express", 1, "ESA の初めての金星探査機。2005 年 11 月 9 日、バイコヌールからソユーズ・フレガートで打ち上げた。重さ 1,270 kg\n"
     "（そのうち燃料 570 kg）",
     "ESA's first Venus mission, launched from Baikonur on a Soyuz-Fregat on 9 November 2005. It weighed 1,270 kg,\n"
     "570 kg of it propellant"},
    {"Venus Express", 1, "火星を回るマーズ・エクスプレスと同じ設計で、同じ会社が作った。金星は太陽に近く暑いので、断熱材を\n"
     "黒から金色に替え、熱を逃がす板を大きくした",
     "It shared the design of Mars Express and was built by the same industrial teams. Venus is closer to the Sun and hotter,\n"
     "so the insulation was changed from black to gold and the radiators were made larger"},
    {"Venus Express", 1, "南極の上で形を変えながら渦を巻く雲、オゾンの層、水素と酸素が宇宙へ逃げていくようす、最近の火山活動の\n"
     "手がかりなどを見つけた",
     "It found a shape-shifting vortex swirling over the south pole, an ozone layer, hydrogen and oxygen escaping to space, and hints of\n"
     "recent volcanic activity"},
    {"Venus Express", 1, "予定の 500 日を越えて 8 年あまり金星を回った。2014 年 6〜7 月には最も近い所を 約 130 km まで下げ、\n"
     "大気の上の方をかすめて調べた（この軌跡は 10 分ごとの点なので、そこまでの低さは描けていない）",
     "Planned for 500 days, it orbited Venus for over eight years. In June and July 2014 it lowered its closest approach to\n"
     "about 130 km to probe the upper atmosphere (the trajectory here has points every 10 minutes, so it does not show it\n"
     "dipping that low)"},
    {"Venus Express", 1, "2014 年 11 月、最も近い所を上げる噴射の途中で燃料が尽きたとみられ、28 日に通信が途絶えた。\n"
     "軌跡はこの日まで。その後もデータを載せない電波（搬送波）が 2015 年 1 月中旬まで受かっていて、\nその後に金星の大気に落ちた",
     "In November 2014 it apparently ran out of propellant midway through burns to raise its closest approach, and contact\n"
     "was lost on the 28th. The trajectory ends there; its bare carrier signal was still picked up until mid-January 2015,\n"
     "after which it fell into Venus's atmosphere"},
    {"MMX", 1, "2026 年 10 月 20 日 4:41:03（日本時間）、H3 ロケット 10 号機で種子島から打ち上げた。約 1 時間 11 分後に分離し、\n"
     "火星へ向かう道に入った。打ち上げの時の重さ 約 4.5 トン",
     "It was launched from Tanegashima at 04:41:03 Japan time on 20 October 2026 on H3 flight 10. It separated about 1 hour\n"
     "11 minutes later, on its way to Mars. It weighed about 4.5 tonnes at launch"},
    {"MMX", 1, "JAXA の火星衛星探査計画（Martian Moons eXploration）。火星の衛星フォボスの砂を 10 g 以上持ち帰り、フォボスと\n"
     "ダイモスが、捕まった小惑星なのか、火星に大きな天体がぶつかって飛び散ったかけらからできたのかを確かめる",
     "JAXA's Martian Moons eXploration. It is to bring back at least 10 g of material from Phobos, to find out whether Phobos\n"
     "and Deimos are captured asteroids or formed from debris thrown out when a large body struck Mars"},
    {"MMX", 1, "往路・探査・復路の 3 つのモジュールを重ねた機体。火星を回る軌道に入った後に往路モジュールを切り離し、\n"
     "地球へは復路モジュールだけで帰る（機体の細かい部品の形は目安）",
     "The spacecraft stacks three modules: propulsion, exploration and return. The propulsion module is dropped after it\n"
     "enters orbit around Mars, and only the return module flies home (the shapes of its small parts are approximate here)"},
    {"MMX", 1, "フランス（CNES）とドイツ（DLR）が作ったローバー IDEFIX（約 25 kg）を積む。本体より先にフォボスに降り、\n"
     "100 日ほど表面を走って調べる",
     "It carries IDEFIX, a rover of about 25 kg built by France (CNES) and Germany (DLR). It lands on Phobos before the\n"
     "spacecraft and explores the surface for about 100 days"},
    {"MMX", 1, "予定: 2027 年 8 月に火星に着き、フォボスの近くを回る擬似周回軌道から調べてから、フォボスに降りて試料を\n"
     "採る。ダイモスも観測し、2030 年に火星を離れ、2031 年に地球へ帰ってカプセルをオーストラリアで回収する",
     "The plan: reach Mars in August 2027, study Phobos from a quasi-satellite orbit around it, then land to take samples.\n"
     "It will also observe Deimos, leave Mars in 2030, and return in 2031 with the capsule recovered in Australia"},
    {"MMX", 1, "分離の後の軌跡は JAXA の軌道決定（JPL Horizons）。2026 年 12 月 6 日までは追跡で決めたもの、その後は予測。\n"
     "火星までの軌跡はまだ公開されていないので、2027 年 1 月 16 日までを描く",
     "After separation the trajectory is JAXA's orbit determination (via JPL Horizons): tracked up to 6 December 2026 and\n"
     "predicted after that. The path the rest of the way to Mars has not been published yet, so it is drawn up to 16 January 2027"},
    {"MMX", 1, "打ち上げの道: 第 2 段の第 1 回の燃焼停止までは JAXA の飛行計画（各事象の時刻・高度・速度、方位角）を通るように作り、\n"
     "事象の間は推定。その後は Horizons にある打ち上げ前の計画の道を、分離の後の実際の軌跡へ 12.6 km 寄せてつないだ",
     "The launch path: up to the second stage's first cutoff it is built to pass through JAXA's flight plan (time, altitude and\n"
     "speed at each event, and the azimuth), estimated in between; after that it is the pre-launch planned path in Horizons,\n"
     "shifted by 12.6 km to join the actual trajectory after separation"},
};

// 探査機 d の区間 leg（1 が最初の旅、2 以降が延長ミッション）
static const VoyageLeg* FindVoyageLeg(const BodyDef& d, int leg) {
    int n = 1;
    for (const VoyageLeg& l : VOYAGE_LEGS)
        if (std::strcmp(l.probe, d.en) == 0 && ++n == leg) return &l;
    return nullptr;
}

// 旅の探査機（名前・ひとこと・共有のリンクに使う。追っている機体 voyProbe は場面で切り離した機体に替わる）
static int VoyageMainBody(const App& app) { return app.apolloMission < 0 && app.voyMain >= 0 ? app.voyMain : app.voyProbe; }

// 探査機 i の打ち上げの時刻: 旅に書いた打ち上げの時刻か、地球から始まる軌跡の始まり。分からなければ NAN
static double VoyageLaunchT(const App& app, int i) {
    if (app.B[i].d.luno) return LUNO_T0;
    if (app.B[i].d.heli) return HELI_T0;
    if (app.B[i].d.philae) return PHILAE_T0;
    if (app.B[i].d.h2cap) return H2C_T0;
    const int lk = LaunchOf(app, i);
    if (lk >= 0 && LAUNCHES[lk].rocket >= 6) return LaunchT0(LAUNCHES[lk]);   // ボストーク 1 号: 分と秒で数えるので、軌跡の始まり（2 分前）ではなく離昇から
    const BodyDef& d = app.B[i].d;
    double t = ProbeLaunchT(d);
    if (std::isfinite(t)) return t;
    if (d.probe >= 0 && d.probe < (int)g_probes.size() && !g_probes[d.probe].segs.empty() && g_probes[d.probe].segs.front().body == B_EARTH)
        return g_probes[d.probe].segs.front().t.front();
    return NAN;
}

// 地球から出発する軌跡を持つ探査機か（地球を回る人工衛星は除く）。途中から始まる軌跡は、始まりの説明があれば
static bool VoyageCapable(const App& app, int i) {
    const BodyDef& d = app.B[i].d;
    if (d.kind != KIND_PROBE || d.tleN > 0 || d.probe < 0 || d.probe >= (int)g_probes.size()) return false;
    const std::vector<ProbeSeg>& S = g_probes[d.probe].segs;
    const VoyageGoal* g = FindVoyageGoal(d);
    if (std::strcmp(d.en, "Vostok 1 Capsule") == 0) return false;   // ガガーリンの旅の中で追う
    return !S.empty() && (S.front().body == B_EARTH || (g && g->startTitleJp));
}

// 区間の出発の時刻（最初の旅は軌跡の始まり、延長ミッションは地球への最接近の 6 時間前か決まった時刻）。見つからなければ NaN
static double VoyageStart(const App& app, int i, int leg) {
    const std::vector<ProbeSeg>& S = g_probes[app.B[i].d.probe].segs;
    if (leg <= 1) return S.front().t.front();
    const VoyageLeg* l = FindVoyageLeg(app.B[i].d, leg);
    if (!l) return NAN;
    double day = ParseDateDigits(l->start);
    if (std::strlen(l->start) == 12) return day + 1e-6;   // 決まった時刻（丸めで 1 分前の表示にならないよう 0.1 秒足す）
    for (const AstroEvent& ev : app.probeEvents)
        if (ev.probe == i && ev.kind == EV_FLYBY && ev.body == B_EARTH && std::fabs(ev.t - day) < 3) return ev.t - 0.25;
    return NAN;
}

// 旅の終点: 時刻・目標の天体・できごとの種類（EV_ARRIVE / EV_FLYBY / EV_IMPACT。到着しないものは EV_END）
static bool VoyageEnd(const App& app, int i, int leg, double* t, int* body, int* kind) {
    const std::vector<ProbeSeg>& S = g_probes[app.B[i].d.probe].segs;
    double dataEnd = S.back().t.back();
    *body = -1;
    *kind = EV_END;
    if (leg > 1) {   // 延長ミッション: 出発より後の、目標の天体への到着か最接近
        const VoyageLeg* l = FindVoyageLeg(app.B[i].d, leg);
        double t0 = VoyageStart(app, i, leg);
        if (!l || !std::isfinite(t0)) return false;
        if (l->end) {   // データの終わり（突入・着地の直前）か、区間の最後の場面
            *body = BodyByName(app, l->body);
            *kind = EV_IMPACT;
            *t = dataEnd - 0.5 / 86400;
            if (std::strcmp(l->end, "scene") == 0) {
                *kind = EV_ARRIVE;
                *t = NAN;
                for (const VoyageScene& sc : VOYAGE_SCENES)
                    if (sc.leg == leg && std::strcmp(sc.probe, app.B[i].d.en) == 0) *t = VoyageSceneT(sc);
            }
            return std::isfinite(*t) && *t > t0;
        }
        for (const AstroEvent& ev : app.probeEvents)
            if (ev.probe == i && ev.t > t0 && (ev.kind == EV_ARRIVE || ev.kind == EV_FLYBY) &&
                std::strcmp(app.B[ev.body].d.en, l->body) == 0) {
                *t = ev.t;
                *body = ev.body;
                *kind = ev.kind;
                return true;
            }
        return false;
    }
    if (const VoyageGoal* g = FindVoyageGoal(app.B[i].d)) {
        *t = g->date && g->date[0] ? ParseDateDigits(g->date) : dataEnd - 1.0 / 86400;
        if (g->body)
            for (size_t k = 0; k < app.B.size(); k++)
                if (std::strcmp(app.B[k].d.en, g->body) == 0) *body = (int)k;
        if (g->date && !g->date[0])
            for (const AstroEvent& ev : app.probeEvents)
                if (ev.probe == i && ev.body == *body && ev.kind == EV_FLYBY) {
                    *t = ev.t;
                    *kind = EV_FLYBY;
                }
        return true;
    }
    const AstroEvent* last = nullptr;
    for (const AstroEvent& ev : app.probeEvents) {
        if (ev.probe != i) continue;
        if (ev.kind == EV_ARRIVE || ev.kind == EV_IMPACT) { last = &ev; break; }
        if (ev.kind == EV_FLYBY) last = &ev;
    }
    if (!last) return false;
    *t = last->t;
    *body = last->body;
    *kind = last->kind;
    if (last->kind == EV_IMPACT) *t = dataEnd - 0.5 / 86400;   // 衝突の直前（データの最後の点が衝突の瞬間）
    return true;
}

// 行程を作る。巡航中は 1 日ごと、惑星の近くでは 30 分ごとに調べる
static void BuildVoyage(const App& app, int i, int leg, std::vector<VoyageStep>* steps, double* length) {
    steps->clear();
    *length = 0;
    const BodyDef& d = app.B[i].d;
    const std::vector<ProbeSeg>& S = g_probes[d.probe].segs;
    double t0 = VoyageStart(app, i, leg), tEnd;
    int endBody, endKind;
    if (!std::isfinite(t0) || !VoyageEnd(app, i, leg, &tEnd, &endBody, &endKind)) return;
    const VoyageGoal* goal = leg <= 1 ? FindVoyageGoal(d) : nullptr;
    const VoyageLeg* vleg = leg > 1 ? FindVoyageLeg(d, leg) : nullptr;
    bool fromDate = vleg && std::strlen(vleg->start) == 12;   // 決まった時刻から（地球を出発しない）
    std::vector<Body> B = app.B;
    for (Body& b : B) b.orbit.clear();   // 軌道の線は引かないので計算を省く
    auto distTo = [&](int k, double t) {
        UpdateBodies(B, t);
        return Len(B[i].pos - B[k].pos);
    };
    // 岩石の天体に降りるか衝突して終わる区間（ロゼッタ・NEAR シューメーカー・メッセンジャー）: 描いている地表（形のモデルか地形）
    // から 1 m の高さに着いた時を終わりにする（形のモデルや地形の細かさの分、軌跡の終わりは地表から数 m ずれる。メッセンジャーの
    // 軌跡は衝突の後も地下へ続く）
    if (vleg && vleg->end && !vleg->end[0] && endBody > 0 && B[endBody].d.kind == KIND_ROCKY) {
        auto alt = [&](double t) {
            UpdateBodies(B, t);
            V3 d = B[i].pos - B[endBody].pos;
            return Len(d) - SurfaceRadius(B[endBody], Norm(d));
        };
        double a = tEnd - 600.0 / 86400, b = tEnd;
        if (alt(a) > 0.001 && alt(b) < 0.001) {
            for (int it = 0; it < 40; it++) {
                double m = (a + b) / 2;
                (alt(m) > 0.001 ? a : b) = m;
            }
            tEnd = a;
        }
    }
    auto helioSpeed = [&](double t) {   // km/s
        const double h = 0.02;
        UpdateBodies(B, t - h);
        V3 a = B[i].pos - B[B_SUN].pos;
        UpdateBodies(B, t + h);
        return Len(B[i].pos - B[B_SUN].pos - a) / (2 * h * 86400);
    };

    VoyageStep launch;
    launch.kind = VS_LAUNCH;
    launch.t = t0;
    launch.body = fromDate ? endBody : S.front().body == B_EARTH ? B_EARTH : -1;
    steps->push_back(launch);

    // スイングバイ・到着（探査機のできごとの一覧から）。速さの変化は惑星の影響圏の出入りで比べる
    int swingbys = 0;
    for (const AstroEvent& ev : app.probeEvents) {
        if (ev.probe != i || ev.kind != EV_FLYBY || ev.t >= tEnd - 1e-6 || ev.t <= t0 + 0.5) continue;
        VoyageStep st;
        if (ev.body > B_PLUTO) {   // 小惑星: 実際の軌跡での距離（スイングバイではない）
            st.kind = VS_FLYBY;
            st.t = ev.t;
            st.body = ev.body;
            st.dist = ev.dist;
            steps->push_back(st);
            continue;
        }
        st.kind = VS_SWINGBY;
        st.t = ev.t;
        st.body = ev.body;
        st.dist = ev.dist;
        for (const ProbeSeg& sg : S)
            if (sg.body == ev.body && sg.t.front() <= ev.t && ev.t <= sg.t.back()) {
                st.vIn = helioSpeed(sg.t.front() + 0.05);
                st.vOut = helioSpeed(sg.t.back() - 0.05);
            }
        steps->push_back(st);
        swingbys++;
    }

    // 目標の小惑星そのものが途中で地球の静止衛星の軌道（中心から 42,164 km）より内側を通る（アポフィス）
    for (const AstroEvent& ev : app.cometEvents)
        if (ev.kind == EV_COMET_EARTH && ev.moon != 1 && ev.body == endBody && ev.t > t0 && ev.t < tEnd && ev.dist < 42164) {
            VoyageStep st;
            st.kind = VS_TARGET_EARTH;
            st.t = ev.t;
            st.body = ev.body;
            st.dist = ev.dist;
            st.vIn = distTo(ev.body, ev.t);   // 探査機からの距離
            steps->push_back(st);
        }

    // 地球の重力圏の脱出・目的外の天体への接近・飛行距離: 軌跡をたどって調べる
    bool wantEscape = (!goal || goal->escape) && !fromDate, escaped = false;
    struct Near { int body; double r, d0, d1, t0, t1; };
    std::vector<Near> cand;
    for (size_t k = 1; k < B.size(); k++) {
        const BodyDef& o = B[k].d;
        if ((int)k <= B_PLUTO && o.parent == 0) continue;   // 惑星は上のスイングバイで
        if ((int)k == endBody || o.kind == KIND_PROBE || o.kind == KIND_STAR) continue;
        bool listed = false;   // 軌跡で最接近を持つ天体は上で入れた
        for (const AstroEvent& ev : app.probeEvents)
            if (ev.probe == i && ev.body == (int)k) listed = true;
        if (listed) continue;
        if (HostStar(B, (int)k) != B_SUN) continue;
        cand.push_back({(int)k, std::max(o.radius * 100.0, o.parent > 0 ? 0.0 : 200000.0), 1e300, 1e300, t0, t0});
    }
    V3 prevPos;
    bool havePrev = false;
    double t = t0;
    while (t < tEnd) {
        UpdateBodies(B, t);
        int segBody = 0;
        for (const ProbeSeg& sg : S)
            if (sg.t.front() <= t && t <= sg.t.back()) segBody = sg.body;
        V3 pos = B[i].pos;
        if (havePrev) *length += Len(pos - B[B_SUN].pos - prevPos);
        prevPos = pos - B[B_SUN].pos;
        havePrev = true;
        double dEarth = Len(pos - B[B_EARTH].pos);
        if (wantEscape && !escaped && dEarth > B[B_EARTH].soi) {
            escaped = true;
            double a = std::max(t0, t - 1.0), b = t;
            for (int it = 0; it < 30; it++) {
                double m = (a + b) / 2;
                (distTo(B_EARTH, m) > B[B_EARTH].soi ? b : a) = m;
            }
            VoyageStep st;
            st.kind = VS_ESCAPE;
            st.t = b;
            st.body = B_EARTH;
            st.dist = B[B_EARTH].soi;
            st.vOut = helioSpeed(b);
            steps->push_back(st);
            UpdateBodies(B, t);
        }
        for (Near& n : cand) {
            int par = B[n.body].d.parent;
            if (par > 0 && par != segBody) {   // 母天体の近くにいない間の衛星は調べない
                n.d0 = n.d1 = 1e300;
                continue;
            }
            double dk = Len(pos - B[n.body].pos);
            if (n.d1 < n.d0 && n.d1 <= dk && n.d1 < std::max(n.r * 5, 5e6)) {   // 極小を挟んだので細かく探す
                double a = n.t0, b = t;
                double tm = MinimizeT([&](double x) { return distTo(n.body, x); }, a, b), dm = distTo(n.body, tm);
                if (dm < n.r && tm < tEnd - 0.1 && (!fromDate || tm > t0 + 0.1)) {   // 決まった時刻から始まる区間は、始まりで切れた接近を除く
                    VoyageStep st;
                    st.kind = VS_NEAR;
                    st.t = tm;
                    st.body = n.body;
                    st.dist = dm;
                    steps->push_back(st);
                }
                UpdateBodies(B, t);
            }
            n.t0 = n.t1;
            n.t1 = t;
            n.d0 = n.d1;
            n.d1 = dk;
        }
        t += segBody > 0 ? 1.0 / 48 : 1.0;
    }

    // 延長ミッションの区間: 到着の行の回数と距離は打ち上げから数えるので、打ち上げからこの区間の始まりまでの分を足す
    // （地球から始まる軌跡で、到着の行を出す区間だけ。数え方は上と同じ。位置は探査機と太陽だけ求める）
    if (leg > 1 && !(vleg && vleg->end) && S.front().body == B_EARTH) {
        double tl = S.front().t.front();
        for (const AstroEvent& ev : app.probeEvents)
            if (ev.probe == i && ev.kind == EV_FLYBY && ev.body <= B_PLUTO && ev.t > tl + 0.5 && ev.t <= t0 + 0.5) swingbys++;
        bool have = false;
        V3 prev;
        for (double u = tl;; ) {
            double uu = std::min(u, t0);
            int segBody = 0;
            for (const ProbeSeg& sg : S)
                if (sg.t.front() <= uu && uu <= sg.t.back()) segBody = sg.body;
            V3 p = PosAt(B, i, uu) - PosAt(B, B_SUN, uu);
            if (have) *length += Len(p - prev);
            prev = p;
            have = true;
            if (uu >= t0) break;
            u += segBody > 0 ? 1.0 / 48 : 1.0;
        }
    }

    VoyageStep end;
    end.kind = VS_ARRIVE;
    end.t = tEnd;
    end.body = endBody;
    end.count = swingbys;
    end.evKind = endKind;
    if (endBody >= 0) end.dist = distTo(endBody, tEnd);
    if (!(vleg && vleg->end && std::strcmp(vleg->end, "scene") == 0)) steps->push_back(end);   // 最後の場面で終わる区間は場面が終わり

    // 区間の中の場面
    for (int k = 0; k < (int)(sizeof VOYAGE_SCENES / sizeof VOYAGE_SCENES[0]); k++) {
        const VoyageScene& sc = VOYAGE_SCENES[k];
        if (sc.leg != std::max(1, leg) || std::strcmp(sc.probe, d.en) != 0) continue;
        double ts = VoyageSceneT(sc);
        if (!std::isfinite(ts) || ts <= t0) continue;
        VoyageStep st;
        st.kind = VS_SCENE;
        st.t = ts;
        st.count = k;
        st.body = BodyByName(app, sc.body);
        st.follow = BodyByName(app, sc.follow);
        st.followFrom = ts - sc.followSec / 86400;
        if (st.body >= 0) st.dist = distTo(st.body, ts);
        steps->push_back(st);
    }
    std::stable_sort(steps->begin(), steps->end(), [](const VoyageStep& a, const VoyageStep& b) { return a.t < b.t; });
    for (size_t k = 1; k < steps->size(); k++) {   // 追い始めるのは前の場面の 2 秒後より後
        VoyageStep& st = (*steps)[k];
        if (st.follow >= 0) st.followFrom = std::max(st.followFrom, (*steps)[k - 1].t + 2.0 / 86400);
    }
}

// 時刻 t に追う機体: 探査機の旅はその探査機（切り離した機体を追う場面ではその機体）、アポロ計画はその時刻より前の
// 最後のできごとの機体
static int VoyageFocusAt(const App& app, double t) {
    if (app.apolloMission < 0) {
        int f = app.voyMain >= 0 ? app.voyMain : app.voyProbe;
        // 旅の終わりの前に、追う機体のデータが終わって（衝突）から 20 秒たったら旅の探査機に戻す（ディープ・インパクトの
        // 衝突機の 14 分後に、本体が核のそばを通る）
        auto ended = [&](int b) {
            const BodyDef& d = app.B[b].d;
            if (!d.probeEnd || d.probe < 0 || d.probe >= (int)g_probes.size() || g_probes[d.probe].segs.empty()) return false;
            // 着地した機体（地球に固定した軌跡。ボストークのカプセル）は、軌跡が終わると地面に付いて回らなくなるので、終わる前に戻す
            const ProbeSeg& sg = g_probes[d.probe].segs.back();
            return t > sg.t.back() + (sg.fp.empty() ? 20.0 : -1.0) / 86400;
        };
        for (size_t k = 0; k < app.voySteps.size(); k++) {
            const VoyageStep& st = app.voySteps[k];
            bool last = k + 1 == app.voySteps.size();
            if (st.follow >= 0 && t >= st.followFrom && (last || (t <= st.t + VOY_CARD_LEAD_SEC / 86400 && !ended(st.follow))))
                f = st.follow;
        }
        return f;
    }
    const ApolloMission& m = APOLLO_MISSIONS[app.apolloMission];
    int v = 0;
    for (int k = 0; k < m.eventCount; k++)
        if (ApolloT(m, m.events[k].get) <= t + 1e-9) v = m.events[k].vehicle;
    int b = ApolloBody(app, app.apolloMission, v);
    // 記録が終わった機体（月面に落とした上昇段、太陽を回る軌道へ送った上昇段など）は追わず、もう一方の機体を追う
    // （記録の外の機体は遠くに置かれていて、追うとカメラが何百光年も飛ぶ）
    auto inData = [&](int i) {
        int tr = i >= 0 ? app.B[i].d.apollo : -1;
        if (tr < 0 || tr >= (int)g_apollo.size() || g_apollo[tr].segs.empty()) return false;
        return t >= g_apollo[tr].segs.front().t.front() - 120.0 / 86400 && t <= g_apollo[tr].segs.back().t.back();
    };
    if (b >= 0 && !inData(b)) {
        int o = ApolloBody(app, app.apolloMission, 1 - v);
        if (o >= 0 && inData(o)) b = o;
    }
    return b >= 0 ? b : app.voyProbe;
}

// 右上の図の原点: 探査機の旅は太陽、アポロ計画は地球
// 地球と月のまわりの旅（アポロ・アルテミス計画と、月へ行く探査機の旅。チャンドラヤーン 3 号）: 右上の図を地球中心にする
static bool VoyageGeo(const App& app) {
    if (app.apolloMission >= 0) return true;
    int i = VoyageMainBody(app);
    const VoyageGoal* g = i >= 0 && app.voyLeg <= 1 ? FindVoyageGoal(app.B[i].d) : nullptr;
    return g && g->body && (std::strcmp(g->body, "Moon") == 0 || std::strcmp(g->body, "Earth") == 0);
}
static int VoyageOrigin(const App& app) { return VoyageGeo(app) ? B_EARTH : B_SUN; }

// 右上の小さな全体図のために、全行程の位置（原点から）を等間隔の時刻で求めておく。アポロ計画では月の位置も
static void SampleVoyageTrack(App& app) {
    const int N = 1500;
    std::vector<Body> B = app.B;
    for (Body& b : B) b.orbit.clear();
    double t0 = app.voySteps.front().t, t1 = app.voySteps.back().t;
    app.voyTrack.clear();
    app.voyTrackT.clear();
    app.voyStepPos.clear();
    app.voyMoonTrack.clear();
    int o = VoyageOrigin(app);
    for (int k = 0; k <= N; k++) {
        double t = t0 + (t1 - t0) * k / N;
        UpdateBodies(B, t);
        app.voyTrack.push_back(B[VoyageFocusAt(app, t)].pos - B[o].pos);
        app.voyTrackT.push_back(t);
        if (VoyageGeo(app)) app.voyMoonTrack.push_back(B[B_MOON].pos - B[o].pos);
    }
    for (const VoyageStep& st : app.voySteps) {
        UpdateBodies(B, st.t);
        app.voyStepPos.push_back(B[VoyageFocusAt(app, st.t)].pos - B[o].pos);
    }
}

// イベント一覧の「探査機の旅」のページ。ev.t は出発、ev.body は目標、ev.dist は到着の時刻
// ev.moon は区間（1 が最初の旅、2 以降が延長ミッション）
static std::vector<AstroEvent> FindVoyages(const App& app) {
    std::vector<AstroEvent> out;
    for (size_t i = 0; i < app.B.size(); i++) {
        if (!VoyageCapable(app, (int)i)) continue;
        for (int leg = 1; leg == 1 || FindVoyageLeg(app.B[i].d, leg); leg++) {
            AstroEvent ev;
            int kind;
            ev.t = VoyageStart(app, (int)i, leg);
            if (!std::isfinite(ev.t) || !VoyageEnd(app, (int)i, leg, &ev.dist, &ev.body, &kind)) continue;
            ev.kind = EV_VOYAGE;
            ev.probe = (int)i;
            ev.moon = leg;
            out.push_back(ev);
        }
    }
    std::sort(out.begin(), out.end(), [](const AstroEvent& a, const AstroEvent& b) { return a.t < b.t; });
    return out;
}

static std::string VoyageTargetName(const App& app, int i, int leg, int body) {
    if (const VoyageGoal* g = leg <= 1 ? FindVoyageGoal(app.B[i].d) : nullptr) return TR(g->targetJp, g->targetEn);
    return body >= 0 ? TR(app.B[body].d.jp, app.B[body].d.en) : "";
}

// アポロ: 機体の形に合わせたカメラの離れ方の倍率（サターン V は 110 m、月着陸船は 7 m）と、見る点の機体の底からの高さ km
// （原点が機体の底の形では中ほど。アルテミスの形は原点が上の端なので負）
static void ApolloCamFit(const App& app, double* k, double* mid) {
    int mission, vehicle;
    int model = ApolloVehicleOf(app, app.voyProbe, &mission, &vehicle) ? ApolloModel(APOLLO_MISSIONS[mission], vehicle, app.tDays) : PM_APOLLO_CSM;
    if (model == PM_APOLLO_CM || model == PM_CM_DROGUE || model == PM_ORION_CM || model == PM_ORION_DROGUE) {   // 傘が開く前から離れ始める（画面に収まるように）
        const bool art = IsArtemis(APOLLO_MISSIONS[mission]);
        const int next = ApolloModel(APOLLO_MISSIONS[mission], vehicle, app.tDays + (art ? 3.0 : 1.5) / 86400);
        if (next == PM_CM_DROGUE || next == PM_CM_MAIN || next == PM_ORION_DROGUE || next == PM_ORION_MAIN) model = next;
    }
    double outer = model >= 0 ? app.probeOuter[model] : 0.006;
    *mid = model == PM_SATURN_V || model == PM_APOLLO_LM || model == PM_LM_JETT || model == PM_LM_ASCENT ? outer * 0.45 : 0.0;
    ArtemisFrame(app, model, mid, &outer);   // アルテミスの形は原点が上の端（司令船の底）なので、真ん中は後ろ（負）
    *k = std::max(1.0, outer / 0.008);
}

// アポロ: 地面の近くの見方へ移す割合。天体固定の区間（打ち上げ・月面への降下と上昇・着水）で、高度 600 m から 100 m の間に
// 上空での見方から移る（UpdateVoyage で、画面の 1 秒ほどかけて追う。時間を速めて降りる時に一気に振り向かないように）
static double ApolloGroundWant(const App& app) {
    const Body& b = app.B[app.voyProbe];
    int gb = ApolloFixedBody(b.d, app.tDays);
    return gb < 0 ? 0.0 : ApolloSmooth((0.6 - SurfaceDist(app.B[gb], b.pos)) / 0.5);
}

// 探査機が天体を回っている時の 2 体の軌道: その時の点の位置と速度（天体の中心から）から、周期 *period（日）と長半径 *a（km）。
// *screen: 前後の場面の間で、画面の 1 秒に 0.5 周より速くなる時間（画面の秒）。時間の速さは、場面から Δ 秒の所で
// (Δ − VOY_HOLD_SEC) / VOY_RAMP_SEC 倍、上限は巡航の速さ（UpdateVoyageRate と同じ。下の抑え方は入れない）で、周期は今のままとして
// 数える。*capped: その間を 1 秒に 0.5 周に抑えた時にかかる時間（画面の秒）。
// body: 回っている天体がこの番号の時だけ（−1 ならどの天体でも）。アポロ・アルテミスの旅と、天体を回っていない時は false
static bool VoyageOrbitAround(const App& app, int body, const ProbeSeg** seg, V3* r, V3* v, double* a, double* period, double* screen,
                              double* capped = nullptr) {
    if (app.apolloMission >= 0 || app.voyProbe < 0) return false;
    const BodyDef& d = app.B[app.voyProbe].d;
    if (d.probe < 0 || d.probe >= (int)g_probes.size() || g_probes[d.probe].segs.empty()) return false;
    bool act;
    int k = -1;
    ProbePosAt(d, app.tDays, [&](int i) { return app.B[i].pos; }, &act, &k);
    if (!act || k < 0) return false;
    const ProbeSeg& s = g_probes[d.probe].segs[k];
    if (s.body <= 0 || (body >= 0 && s.body != body) || s.mu <= 0 || s.t.empty()) return false;
    size_t i = std::min(s.t.size() - 1, (size_t)(std::lower_bound(s.t.begin(), s.t.end(), app.tDays) - s.t.begin()));
    *r = s.p[i], *v = s.v[i];
    double en = Dot(*v, *v) / 2 - s.mu / Len(*r);
    if (en >= 0) return false;
    *a = -s.mu / (2 * en), *period = 2 * PI * std::sqrt(*a * *a * *a / s.mu);
    *seg = &s;
    *screen = 1e9;
    if (capped) *capped = 1e9;
    double tp = -1e18, tn = 1e18;
    for (const VoyageStep& st : app.voySteps) {
        if (st.t <= app.tDays) tp = std::max(tp, st.t);
        else tn = std::min(tn, st.t);
    }
    if (tp > -1e17 && tn < 1e17) {
        double R = 0.5 * *period * 86400, C = app.voyCruise, G = (tn - tp) * 86400;
        double dc = VOY_HOLD_SEC + VOY_RAMP_SEC * C, peak = std::min(C, (G / 2 - VOY_HOLD_SEC) / VOY_RAMP_SEC);
        *screen = peak <= R ? 0 : 2 * VOY_RAMP_SEC * std::log(peak / R) + (G > 2 * dc ? (G - 2 * dc) / C : 0);
        double dr = VOY_HOLD_SEC + VOY_RAMP_SEC * R;   // 場面からこの秒より離れると 0.5 周より速くなる
        if (capped) *capped = G > 2 * dr ? (G - 2 * dr) / R : 0;
    }
    return true;
}
// 天体を短い周期で回る間を、時間を 1 秒に 0.5 周に抑えて見せる時にかかる時間の上限（画面の秒）。それより長くなる時は抑えずに、
// 天体から離れて軌道ごと見る見方にする（旅の速さ「速い」の SLIM の 600 km の円い軌道（5 日）は、抑えると 90 秒ほどかかる）
static const double VOY_CAP_MAX_SEC = 6;

// 見ている天体を短い周期で回っている間（チャンドラヤーン 3 号・SLIM の月を回る軌道）: 時間を速めていると画面の 1 秒に何周も
// して、探査機のそばのカメラからは天体が画面のあちこちへ飛んで見える。画面の 1 秒あたりの周回数が 0.5 から 0.7 になる間に、
// 天体から離れて軌道ごと見る見方へ移す（地球を回りながら軌道を広げる間は速くても 1 秒に 0.45 周ほどで、そばから見たまま）。
// 移る割合は、UpdateVoyageRate で移る間に時間を抑える前の速さ（App::voyRateFree）で決める。移る間と戻る間（画面の 5 秒ずつ）は、
// UpdateVoyageRate で時間を 1 秒に 0.5 周までに抑える（2.92.0 までは抑えず、移る途中も天体が飛び回った。その速さが続く時間が
// 12 秒より短い時は離れて見る見方を使わなかったので、旅の速さ「速い」のビーナス・エクスプレスでは 7 秒ほど 1 秒に 3 周していた）。
// 抑えても VOY_CAP_MAX_SEC より長くならない時は引かず（メッセンジャーの最後の水星の軌道）、その間ずっと 1 秒に 0.5 周に抑える。
// 戻り値: 移る割合。*dir: 天体からカメラへの向き（軌道の面の日の当たる側の斜め上から）、*dist: 天体の中心からの距離 km、
// *normal: 軌道の面の法線
static double VoyageOrbitPull(const App& app, int aimBody, V3* dir, double* dist, V3* normal) {
    const ProbeSeg* sp;
    V3 r, v;
    double a, period, screen, capped;
    if (aimBody <= 0 || !VoyageOrbitAround(app, aimBody, &sp, &r, &v, &a, &period, &screen, &capped) || capped <= VOY_CAP_MAX_SEC) return 0;
    const ProbeSeg& s = *sp;
    double x = std::max(0.0, std::min(1.0, (app.voyRateFree / (period * 86400) - 0.5) / 0.2));
    double w = x * x * (3 - 2 * x);
    if (w <= 0) return 0;
    V3 h = Cross(r, v);
    double e = Len(Cross(v, h) * (1.0 / s.mu) - Norm(r));
    const Body& o = app.B[aimBody];
    V3 toSun = Norm(app.B[B_SUN].pos - o.pos), n = Norm(h);
    *normal = n;
    if (Dot(n, toSun) < 0) n = n * -1.0;
    *dir = Norm(n * 0.8 + toSun * 0.6);
    *dist = std::max(a * (1 + e), o.d.radius) * 2.6;   // 遠い点が画面の高さの 3 分の 2 ほどに入る
    return w;
}

// 打ち上げの場面: 発射台のそばのカメラを、ふだんの見方 s に重ねる
static void VeneraSite(const Body& w, V3 pos, V3* up, V3* dn, V3* normal);
static Quaternion VeneraPose(const App& app, int i, double s);
static void PadCameraBlend(App& app, const Body& b, Ship& s) {
    PadFrame pad;   // 打ち上げ: 発射台のそばの低い所から。塔を過ぎたら、機体を画面の同じ所に見たまま、ふだんの見方へ移る
    if (PadFrameOfBody(app, app.voyProbe, &pad) && PadCamW(pad) > 0) {
        const double w = PadCamW(pad);
        V3 eye, target;
        PadCamera(pad, &eye, &target);
        V3 dir = Norm(target - eye), right = Norm(Cross(dir, V3(0, 1, 0))), up = Cross(right, dir);
        if (app.voyLookYaw != 0 || app.voyLookPitch != 0) {   // 見回し: その場で向きを変える
            const double y = app.voyLookYaw, p = std::max(-1.45, std::min(1.45, std::asin(dir.y) + app.voyLookPitch));
            const V3 h = Norm(V3(dir.x, 0, dir.z)) * std::cos(y) + right * std::sin(y);
            dir = h * std::cos(p) + V3(0, std::sin(p), 0);
            up = Cross(Norm(Cross(dir, V3(0, 1, 0))), dir);
        }
        auto turn = [&](V3 v) { return pad.e * v.x + pad.u * v.y + pad.s * v.z; };
        const Quaternion q0 = QuatFromBasis(Norm(turn(dir)), turn(up));
        const V3 c0 = pad.ToWorld(eye) - turn(up) * 0.0025 - b.pos;   // 操縦席の目の高さ（UpdateCamera）の分を引く
        if (w >= 1) {
            s.q = q0;
            s.local = c0;
        } else {
            // 機体の見える所（カメラの座標）と向きを別々に移す
            const Vector3 r0 = Vector3RotateByQuaternion(ToF(c0 * -1000.0), QuaternionInvert(q0)), r1 = Vector3RotateByQuaternion(ToF(s.local * -1000.0), QuaternionInvert(s.q));
            const double l0 = Vector3Length(r0), l1 = Vector3Length(r1), l = std::exp(std::log(l1) * (1 - w * w) + std::log(l0) * w * w);
            const Vector3 r = Vector3Scale(Vector3Normalize(Vector3Lerp(Vector3Scale(r1, (float)(1 / l1)), Vector3Scale(r0, (float)(1 / l0)), (float)w)), (float)l);
            s.q = QuaternionSlerp(s.q, q0, (float)w);
            // 発射場の地面の下にもぐらないよう、機体の見える向きのまま近寄る（カメラを地面から 5 m より上に）
            const V3 rw = FromF(Vector3RotateByQuaternion(r, s.q));
            const double drop = Dot(rw, pad.u), room = pad.ToLocal(b.pos).y - 5;
            s.local = rw * (drop > room && room > 0 ? -0.001 * room / drop : -0.001);
        }
        app.voyLowCam = std::max(app.voyLowCam, w);
    }
}

// 探査機のそばのカメラの向きと位置: 探査機を画面の右上に入れて（左上と下は表示で埋まる）、見たい方向 dir を正面にする
// フィラエ: 初めは離れていくロゼッタを、次に近づく彗星を、機体のすぐ後ろから見る。接地の前からは、地面の近くで斜め上から見る
static void PlacePhilaeCamera(App& app) {
    Ship& s = app.ship;
    const PhilaeLink& L = PhilaeOf(app.B);
    const Body& b = app.B[app.voyProbe];
    const Body& w = app.B[L.comet];
    const double t = (app.tDays - PHILAE_T0) * 86400;
    const V3 up = Norm(b.pos - w.pos), sun = Norm(app.B[B_SUN].pos - b.pos);
    const V3 ros = Norm(app.B[L.rosetta].pos - b.pos);
    auto tilt = [](V3 d, V3 to, double a) { const V3 n = to - d * Dot(d, to); return Len(n) > 1e-6 ? Norm(d * std::cos(a) + Norm(n) * std::sin(a)) : d; };
    // 見る向き: ロゼッタの方 → 彗星の方 → 地面を斜めに見下ろす向き（日の当たる側から）
    V3 h = up * Dot(up, sun) - sun;                     // 日を背にした水平の向き
    h = Len(h) > 1e-3 ? Norm(h) : Norm(Cross(up, w.pole));
    const V3 side = Cross(up, h);
    const V3 ground = Norm(Norm(h * 0.62 + side * 0.78) * std::cos(0.36) - up * std::sin(0.36));
    const double a = PhilaeSmooth((t - 240) / 420), g = PhilaeSmooth((t - (PHILAE_TD1 - 2400)) / 2200);
    auto turn = [](V3 p, V3 q, double k) {              // p から q へ最短で回す
        const double an = std::acos(std::max(-1.0, std::min(1.0, Dot(p, q))));
        V3 n = q - p * Dot(p, q);
        if (Len(n) < 1e-6) n = Cross(p, Y_UP);
        return p * std::cos(an * k) + Norm(n) * std::sin(an * k);
    };
    V3 dir = turn(turn(tilt(ros, sun, -0.10), tilt(up * -1.0, sun, -0.16), a), ground, g);
    V3 upv = Y_UP * (1 - g) + up * g;
    if (app.voyLookYaw != 0 || app.voyLookPitch != 0) {
        const V3 r = Norm(Cross(dir, upv)), u = Cross(r, dir);
        const double y = app.voyLookYaw, p = app.voyLookPitch;
        dir = Norm((dir * std::cos(y) + r * std::sin(y)) * std::cos(p) + u * std::sin(p));
    }
    const double R = 0.0050 + 0.0010 * g;
    const V3 mid = b.pos + up * (0.0002 * g);
    V3 cam = mid - dir * R;
    if (g > 0) {
        const double low = SurfaceDist(w, cam);
        if (low < 0.0012) cam = cam + up * (0.0012 - low);
    }
    const V3 right = Norm(Cross(dir, upv));
    s.q = QuatFromBasis(Norm(Norm(mid - cam) - right * 0.10 + Cross(right, dir) * 0.05), upv);
    s.local = cam - b.pos - ShipUp(s) * 0.0025;
    app.voyLowCam = 1;
}
// はやぶさ2 のカプセル: 初めは離れていくはやぶさ2 を、次に近づく地球を後ろから、突入では横から、傘の下では傘まで入る離れた所から見る
static void PlaceH2cCamera(App& app) {
    Ship& s = app.ship;
    const H2cLink& L = H2cOf(app.B);
    const Body& b = app.B[app.voyProbe];
    const Body& e = app.B[B_EARTH];
    const double t = (app.tDays - H2C_T0) * 86400;
    const V3 up = Norm(b.pos - e.pos), sun = Norm(app.B[B_SUN].pos - b.pos);
    const double f0 = PhilaeSmooth((t - 120) / 240), f1 = PhilaeSmooth((t - (H2C_ENTRY - 1500)) / 1400), f2 = PhilaeSmooth((t - (H2C_CHUTE - 25)) / 25), f3 = PhilaeSmooth((t - H2C_LAND + 40) / 38);
    auto turn = [](V3 p, V3 q, double k) {
        const double an = std::acos(std::max(-1.0, std::min(1.0, Dot(p, q))));
        V3 n = q - p * Dot(p, q);
        if (Len(n) < 1e-6) n = Cross(p, Y_UP);
        return p * std::cos(an * k) + Norm(n) * std::sin(an * k);
    };
    const V3 along = Norm(L.dir - up * Dot(L.dir, up)), side = Cross(up, along);   // 進む向き（水平）と、その左
    const V3 back = Norm(L.dir * -1.0 - sun * 0.35), earth = Norm(up * -1.0 - sun * 0.30);
    const V3 entry = Norm(side * 0.86 + along * 0.45 - up * 0.16), chute = Norm(side * 0.95 + along * 0.2 + up * 0.10), land = Norm(side * 0.95 + along * 0.2 - up * 0.16);
    V3 dir = turn(turn(turn(turn(back, earth, f0), entry, f1), chute, f2), land, f3);
    V3 upv = Y_UP * (1 - f1) + up * f1;
    if (app.voyLookYaw != 0 || app.voyLookPitch != 0) {
        const V3 r = Norm(Cross(dir, upv)), u = Cross(r, dir);
        const double y = app.voyLookYaw, p = app.voyLookPitch;
        dir = Norm((dir * std::cos(y) + r * std::sin(y)) * std::cos(p) + u * std::sin(p));
    }
    const double R = 0.0022 + 0.0008 * f1 + 0.0075 * f2 - 0.0030 * f3;
    const V3 mid = b.pos + up * (0.0026 * f2 - 0.0010 * f3);
    V3 cam = mid - dir * R;
    if (f2 > 0) {
        const double low = SurfaceDist(e, cam);
        if (low < 0.0012) cam = cam + up * (0.0012 - low);
    }
    const V3 right = Norm(Cross(dir, upv));
    s.q = QuatFromBasis(Norm(Norm(mid - cam) - right * 0.10 + Cross(right, dir) * 0.05), upv);
    s.local = cam - b.pos - ShipUp(s) * 0.0025;
    app.voyLowCam = 1;
}
static void PlaceVoyageCamera(App& app, V3 dir) {
    Ship& s = app.ship;
    s.ref = app.voyProbe;
    s.speed = 0;
    s.thrusting = false;
    if (app.voyLookYaw != 0 || app.voyLookPitch != 0) {   // 見回している分だけ向きを回す（探査機は画面の同じ所に残る）
        V3 right = Cross(dir, Y_UP);
        right = Len(right) > 1e-6 ? Norm(right) : V3(1, 0, 0);
        V3 up = Cross(right, dir);
        double y = app.voyLookYaw, p = app.voyLookPitch;
        dir = Norm((dir * std::cos(y) + right * std::sin(y)) * std::cos(p) + up * std::sin(p));
    }
    V3 upHint = app.apolloMission >= 0 ? app.voyUp : Y_UP;   // アポロ: 近くの天体から外向き（ApolloUpWant を滑らかにしたもの）
    if (app.apolloMission < 0) {
        // 画面の上は黄道の北。見る向きが黄道の極の近くを通ると、見る向きに垂直にした黄道の北が急に回る（SLIM の
        // 2023-12-25 13:30 ごろは 1 フレームに 16°、チャンドラヤーン 3 号で 7°）ので、前のフレームの上から回る速さを
        // 1 フレーム（画面の 1/60 秒）に 1.5° までにする（遅れた分は後で追いつく）。頭出しの時はすぐ黄道の北に
        V3 want = Y_UP - dir * Dot(Y_UP, dir), prev = app.voyUpCam - dir * Dot(app.voyUpCam, dir);
        if (Len(want) < 1e-9) want = Len(prev) > 1e-9 ? prev : Cross(dir, V3(1, 0, 0));
        want = Norm(want);
        if (app.voyPullStepDt > 0 && Len(prev) > 1e-6) {
            prev = Norm(prev);
            double lim = 1.5 * DEG * app.voyPullStepDt * 60, ang = std::atan2(Dot(Cross(prev, want), dir), Dot(prev, want));
            if (std::fabs(ang) > lim) {
                double a = ang > 0 ? lim : -lim;
                want = prev * std::cos(a) + Cross(dir, prev) * std::sin(a);
            }
        }
        upHint = want;
        app.voyUpCam = want;
    }
    s.q = QuatFromBasis(dir, upHint);
    s.local = ShipFwd(s) * -0.032 - ShipRight(s) * 0.009 - ShipUp(s) * 0.005;
    if (app.voyPullW <= 0) app.voyPullPhiOk = false, app.voyPullDPrevOk = false;
    if (app.apolloMission < 0 && app.voyPullW > 0 && app.voyPullBody >= 0 && app.voyPullDist > 0.032) {
        // 天体から離れて軌道ごと見る見方（VoyageOrbitPull）。移る割合の前半で、探査機のそばから見る向きのまま後ろへ
        // 引いて（離れ方を 32 m から天体の中心からの距離へ比で）、後半で天体の中心を見ながら回り込んで、軌道を日の当たる側の
        // 斜め上から見る向きにする
        auto smooth = [](double x) { x = std::max(0.0, std::min(1.0, x)); return x * x * (3 - 2 * x); };
        double w = app.voyPullW, wr = smooth(w / 0.5), wd = smooth((w - 0.5) / 0.5);
        double r0 = 0.032, R = r0 * std::pow(app.voyPullDist / r0, wr);
        V3 dn = ShipFwd(s), df = app.voyPullDir * -1.0;
        V3 tn = s.local + dn * r0, tf = app.B[app.voyPullBody].pos - app.B[app.voyProbe].pos;
        // 見る点: 引く間は見る向きの線の上（天体の中心にいちばん近い点）へ移し、見る向きは探査機のそばから見る向き（夜側を
        // 通る時は昼側の縁の方）のままにする。回り込む間に天体の中心へ移す
        V3 tr = dn * std::max(r0, Dot(tf, dn));
        V3 look = tn + (tr - tn) * ((R - r0) / (app.voyPullDist - r0));
        look = look + (tf - look) * wd;
        // 回り込む向きは、軌道の面の法線のまわり（2 つの向きの間を最短で回すと、探査機が天体の向こう側にいて 2 つが逆向きに
        // 近い時に、回る軸が定まらずに 1 フレームで何度も振れる。探査機のそばから見る向きは天体の方へ向くので、法線とは
        // 同じ向きにならない）。回す角度は前のフレームから続くように（180° を超えても）とる
        auto rot = [](V3 v, V3 ax, double t) { return v * std::cos(t) + Cross(ax, v) * std::sin(t) + ax * (Dot(ax, v) * (1 - std::cos(t))); };
        V3 ax = app.voyPullN, p0 = dn - ax * Dot(dn, ax), p1 = df - ax * Dot(df, ax);
        double phi = std::atan2(Dot(Cross(p0, p1), ax), Dot(p0, p1));
        if (app.voyPullPhiOk && wd > 0 && wd < 0.999) phi += 2 * PI * std::round((app.voyPullPhi - phi) / (2 * PI));
        app.voyPullPhi = phi;
        app.voyPullPhiOk = true;
        V3 d = rot(dn, ax, phi * wd) + (df - rot(dn, ax, phi)) * wd;   // 法線の向きの成分の違いは割合に応じて足す
        d = Len(d) > 1e-9 ? Norm(d) : df;
        // 画面の上も同じように回し、黄道の北へ移す（黄道の北だけを上にすると、見る向きが天体の極の上を通る時に、上が
        // 定まらずに画面が大きく回る）
        V3 up = rot(ShipUp(s), ax, phi * wd) * (1 - wd) + Y_UP * wd;
        // 移る間に、向きが 1 フレーム（画面の 1/60 秒）に 1.5° より速く回らないようにする（そばからの向きと離れての向きが
        // 逆に近いと、足し合わせた向きが途中で短くなって速く回る。チャンドラヤーン 3 号の戻る時は 3.2°）。遅れた分は後で追いつく
        if (app.voyPullDPrevOk && app.voyPullStepDt > 0) {
            double lim = 1.5 * DEG * app.voyPullStepDt * 60, ang = std::atan2(Len(Cross(app.voyPullDPrev, d)), Dot(app.voyPullDPrev, d));
            if (ang > lim) {
                V3 axr = Cross(app.voyPullDPrev, d);
                if (Len(axr) > 1e-12) d = Norm(rot(app.voyPullDPrev, Norm(axr), lim));
            }
        }
        app.voyPullDPrev = d;
        app.voyPullDPrevOk = true;
        s.q = QuatFromBasis(d, Len(up) > 1e-9 ? Norm(up) : Y_UP);
        s.local = look - d * R;
    }
    const int vl = app.apolloMission < 0 ? app.B[app.voyProbe].d.lander : -1;
    const bool venM = app.apolloMission < 0 && app.B[app.voyProbe].d.probeModel == PM_VENERA;
    // ベネラ 9 号の母船と、切り離した直後の球: 日の当たる側の斜め上から見る
    const double venW = venM ? 1 : vl >= 0 && LANDERS[vl].kind == LK_VENERA ? 1 - ApolloSmooth(((app.tDays - LANDERS[vl].t0) * 86400 - VENERA9_SEP - 700) / 3000) : 0;
    if (vl >= 0 && LANDERS[vl].kind == LK_VENERA) {   // ベネラ 9 号の着陸機: 機体の大きさに合わせて離れ、降りる間は横から見る
        const LanderDef& L = LANDERS[vl];
        const Body& b = app.B[app.voyProbe];
        const Body& w = app.B[LanderWorld(app.B, vl)];
        const double sx = (app.tDays - L.t0) * 86400, wv = sx > 0 ? 1 : ApolloSmooth(std::log(500 / std::max(20.0, -sx)) / std::log(25.0)), g = ApolloSmooth((sx - L.land + 25) / 20);
        V3 up, dn, nm;
        VeneraSite(w, b.pos, &up, &dn, &nm);
        const V3 mid = FromF(Vector3RotateByQuaternion({0, 0, (float)app.voyLaunchMid}, VeneraPose(app, app.voyProbe, sx)));
        s.local = s.local * app.voyLaunchK + mid;
        if (wv > 0) {
            const V3 v = LanderVelocity(app.B, vl, L.t0 + 5.0 / 86400), h0 = Norm(v - up * Dot(v, up));   // 突入の時に進む向き
            V3 dir = Norm(Cross(up, h0) * -0.80 + h0 * -0.60 - up * 0.10);
            dir = Norm(dir * (1 - g) + Norm(dn * -0.62 + Cross(up, dn) * 0.78 - up * 0.10) * g);   // 着地: 斜面の下の側から、丘と地平線の両方を見る
            if (app.voyLookYaw != 0 || app.voyLookPitch != 0) {
                const V3 right = Norm(Cross(dir, up)), upv = Cross(right, dir);
                const double y = app.voyLookYaw, p = app.voyLookPitch;
                dir = Norm((dir * std::cos(y) + right * std::sin(y)) * std::cos(p) + upv * std::sin(p));
            }
            s.q = QuaternionSlerp(s.q, QuatFromBasis(dir, up), (float)wv);
            const V3 right = Norm(Cross(dir, up));
            s.local = s.local * (1 - wv) + (mid - (dir + right * (0.20 * (1 - 0.5 * g))) * (0.0336 * app.voyLaunchK * (1 + 0.15 * g))) * wv;
        }
        if (sx < -3600) s.local = s.local - mid;
        app.voyLowCam = 1;
        s.local = s.local - ShipUp(s) * 0.0025;   // 操縦席の目の高さ（UpdateCamera）の分を引く
        if (sx > L.land - 120) {   // 丘と地面から 1 m より上
            const V3 c = b.pos + s.local + ShipUp(s) * 0.0025, o = b.pos - up * std::max(0.0, SurfaceDist(w, b.pos)), d = c - o;
            const double need = VenHill((float)(Dot(d, dn) * 1000), (float)(Dot(d, Cross(up, dn)) * 1000)) * 0.001 + 0.0016, have = Dot(d, up);
            if (have < need) s.local = s.local + up * (need - have);
        }
    }
    if (venW > 0) {
        const V3 sun = Norm(app.B[B_SUN].pos - app.B[app.voyProbe].pos);
        V3 dir = Norm(sun * -0.80 + Norm(Cross(Y_UP, sun)) * 0.52 - Y_UP * 0.30);
        if (app.voyLookYaw != 0 || app.voyLookPitch != 0) {
            const V3 right = Norm(Cross(dir, Y_UP)), upv = Cross(right, dir);
            const double y = app.voyLookYaw, p = app.voyLookPitch;
            dir = Norm((dir * std::cos(y) + right * std::sin(y)) * std::cos(p) + upv * std::sin(p));
        }
        s.q = QuaternionSlerp(s.q, QuatFromBasis(dir, Y_UP), (float)venW);   // 回り込む間も、機体からの距離を保つ
        // 見る点: 切り離しから 14 秒かけて、母船から球へ移す（8 秒後に追う相手が母船から球へ替わっても、画面が動かないように）
        static const int bus = BodyByName(app, "Venera 9"), ball = BodyByName(app, "Venera 9 Lander");
        const double sep = (app.tDays - VeneraSepT()) * 86400, w = venM && !app.B[ball].active ? 0 : ApolloSmooth(sep / 14);
        const V3 me = app.B[app.voyProbe].pos;
        const V3 mid = (app.B[bus].pos + Y_UP * 0.0006 - me) * (1 - w) +
                       (w > 0 ? app.B[ball].pos + Y_UP * ((0.0010 - 0.0020 * ApolloSmooth((app.voyLaunchK - 0.152) / 0.2)) * venW) - me : V3()) * w;
        app.voyLowCam = 1;   // 機体のすぐそばまで寄る（離れ方は上の倍率で決める）
        s.local = mid - (ShipFwd(s) * 0.0330 + ShipRight(s) * (0.009 - 0.0036 * venW) + ShipUp(s) * (0.005 * (1 - venW))) * app.voyLaunchK - ShipUp(s) * 0.0025;
    }
    if (app.apolloMission < 0 && app.B[app.voyProbe].d.heli) {   // インジェニュイティ: 西の地面の近くから、探査車のいる東を見る。機体が上がると見上げる
        const Body& b = app.B[app.voyProbe];
        const Body& w = app.B[MarsIndex(app.B)];
        const double h = HeliHeight((app.tDays - HELI_T0) * 86400) * 0.001;
        const V3 up = Norm(b.pos - w.pos), east = Norm(Cross(w.pole, up)), north = Cross(up, east), o = b.pos - up * h;
        const double k = HeliSmooth(h / (HELI_HOVER * 0.001));   // 上がるにつれて下がり、機体と地面の影の両方を入れる
        V3 cam = o - (east * 0.94 + north * 0.34) * (0.0023 + 0.0033 * k) + up * 0.00110;
        const V3 mid = o + up * (0.00030 + h * (0.93 - 0.36 * k));
        V3 dir = Norm(mid - cam);
        if (app.voyLookYaw != 0 || app.voyLookPitch != 0) {   // 見回し: 機体のまわりを回る
            const double R = Len(mid - cam), y = app.voyLookYaw + std::atan2(Dot(dir, north), Dot(dir, east)), p = std::asin(Dot(dir, up)) + app.voyLookPitch;
            dir = (east * std::cos(y) + north * std::sin(y)) * std::cos(p) + up * std::sin(p);
            cam = mid - dir * R;
        }
        const V3 right = Norm(Cross(dir, up));
        s.q = QuatFromBasis(Norm(dir - right * (0.13 - 0.05 * k)), up);
        const double low = SurfaceDist(w, cam);
        if (low < 0.00105) cam = cam + up * (0.00105 - low);
        s.local = cam - b.pos - ShipUp(s) * 0.0025;
        app.voyLowCam = 1;
    }
    if (app.apolloMission < 0 && app.B[app.voyProbe].d.luno) {   // ルノホート: 日の当たる側の斜め前の低い所から。走り出したら車について行く
        const Body& b = app.B[app.voyProbe];
        const Body& w = app.B[B_MOON];
        const double t = (app.tDays - LUNO_T0) * 86400, go = LunoSmooth((t + 20) / 50), lid = LunoSmooth((t - LunoStop() + 15) / 25);
        const LunoState L = LunoAt(w, t);
        auto W = [&](V3 v) { return BodyFixedToWorld(w, v, w.spin); };
        const V3 up = W(L.o), base = w.pos + W(L.base);
        const V3 mid = (base + up * 0.00150) * (1 - go) + (b.pos + up * 0.00075 - W(L.fwd) * (0.0012 * (1 - lid))) * go;
        const double AZ = 48;
        const double az = AZ * DEG, R = (0.0098 - 0.0022 * go - 0.0018 * lid);
        V3 dir = Norm((W(L.fwd) * std::cos(az) + W(L.right) * std::sin(az)) * -1.0 - up * (0.16 + 0.10 * LunoSmooth(LunoHeight(t) / 60)));
        if (app.voyLookYaw != 0 || app.voyLookPitch != 0) {
            const V3 f = W(L.fwd), r = W(L.right);
            const double y = app.voyLookYaw + std::atan2(Dot(dir, r), Dot(dir, f)), p = std::asin(Dot(dir, up)) + app.voyLookPitch;
            dir = (f * std::cos(y) + r * std::sin(y)) * std::cos(p) + up * std::sin(p);
        }
        V3 cam = mid - dir * R;
        s.q = QuatFromBasis(dir, up);
        const double low = SurfaceDist(w, cam);
        if (low < 0.0011) cam = cam + up * (0.0011 - low);
        s.local = cam - b.pos - ShipUp(s) * 0.0025;
        app.voyLowCam = 1;
    }
    if (app.apolloMission < 0 && app.B[app.voyProbe].d.philae) PlacePhilaeCamera(app);
    if (app.apolloMission < 0 && app.B[app.voyProbe].d.h2cap) PlaceH2cCamera(app);
    int lk = app.apolloMission < 0 ? LaunchOf(app, app.voyProbe) : -1;
    if (lk >= 0) {
        // 打ち上げのロケット: 機体の大きさに合わせて離れ、機体の真ん中を見る。探査機がロケットから離れて向きを変え終えるまでは、
        // 機体の横から少し見下ろし（画面の上は空。地平線が見える）、その後 30 秒で普段の見方へ移す。カメラは地面から 30 m より
        // 下へ行かない
        const LaunchDef& l = LAUNCHES[lk];
        const Body& E = app.B[B_EARTH];
        Quaternion qr = LaunchPose(app, app.voyProbe, l, app.tDays);
        V3 mid = FromF(Vector3RotateByQuaternion({0, 0, (float)app.voyLaunchMid}, qr));
        s.local = s.local * app.voyLaunchK + mid;
        double sx = (app.tDays - LaunchT0(l)) * 86400, w = 1 - ApolloSmooth((sx - l.sep - LAUNCH_TURN) / 30);
        if (w > 0) {
            V3 u = Norm(app.B[app.voyProbe].pos - E.pos), f = FromF(Vector3RotateByQuaternion({0, 0, -1}, qr));
            V3 hd = f - u * Dot(f, u);
            // 真上へ上がる間は東。傾くにつれて、進む向きへ少しずつ移す（しきいで切り替えると、北東へ上がるボストークで見る向きが 53° 飛ぶ）
            const double lean = ApolloSmooth((Len(hd) - 0.02) / 0.70);
            hd = Norm(Norm(Cross(E.pole, u)) * (1 - lean) + (Len(hd) > 1e-6 ? Norm(hd) : V3()) * lean);
            if (l.rocket >= 6 && sx > l.seli1) {   // ボストークとシャトル: 機体は回るので、進む向きから
                V3 r, v;
                LaunchState(app, app.voyProbe, app.tDays, &r, &v);
                v = v - Cross(E.pole * (2 * PI / (E.d.rotPeriod * 86400)), r);
                const double k = ApolloSmooth((sx - l.seli1) / 40);   // 機首の向きから 40 秒かけて移す（すぐに切り替えると、シャトルで見る向きが 7° 飛ぶ）
                hd = Norm(hd * (1 - k) + Norm(v - u * Dot(v, u) + Norm(Cross(E.pole, u)) * 0.02) * k);
            }
            V3 L = Norm(Cross(u, hd));                           // 進む向きの右（種子島からは南）から見る。発射場のそばのカメラと同じ側
            L = Norm(L * std::cos(8 * DEG) - u * std::sin(8 * DEG));
            if (app.voyLookYaw != 0 || app.voyLookPitch != 0) {   // 見回している分
                V3 right = Norm(Cross(L, u)), upv = Cross(right, L);
                double y = app.voyLookYaw, p = app.voyLookPitch;
                L = Norm((L * std::cos(y) + right * std::sin(y)) * std::cos(p) + upv * std::sin(p));
            }
            Quaternion ql = QuatFromBasis(L, u);
            s.q = QuaternionSlerp(s.q, ql, (float)w);
            s.local = s.local * (1 - w) + (mid - L * (0.0336 * app.voyLaunchK)) * w;
        }
        const bool low = l.rocket == 6 && sx > 5000;   // 降りてきたカプセルとガガーリンは小さいので、地面のそばまで下げる
        app.voyLowCam = low ? 1 : l.rocket == 7 ? ApolloSmooth((sx - 195590) / 50) : l.rocket == 8 ? ApolloSmooth((sx - 298) / 10) : 0;   // 直径 58 cm の衛星のそばまで寄る
        if (l.rocket == 6 || l.rocket == 8) s.local = s.local - ShipUp(s) * 0.0025;   // 操縦席の目の高さ（UpdateCamera）の分を引く
        V3 cam = app.B[app.voyProbe].pos + s.local;
        double alt = SurfaceDist(E, cam);
        const double minAlt = l.rocket == 7 ? 0.03 - 0.025 * ApolloSmooth((sx - 195590) / 50) : 0.03;   // 着陸するシャトルは低い所から
        if (!low && alt < minAlt) s.local = s.local + Norm(cam - E.pos) * (minAlt - alt);
        PadCameraBlend(app, app.B[app.voyProbe], s);
        cam = app.B[app.voyProbe].pos + s.local;
        alt = SurfaceDist(E, cam);
        const double floorKm = low ? -0.0012 : 0.002;
        if (alt < floorKm) s.local = s.local + Norm(cam - E.pos) * (floorKm - alt);
    }
    if (app.apolloMission >= 0) {
        // アポロ: 機体の大きさに合わせて離れ、機体の中ほどを見る（ApolloCamFit を UpdateVoyage で滑らかにしたもの）。
        // 地面の近くではカメラを地面より上に保つ
        const Body& b = app.B[app.voyProbe];
        double k = app.voyCamK;
        V3 mid = V3();
        if (app.voyCamMid != 0) {
            int mission, vehicle;
            int model = ApolloVehicleOf(app, app.voyProbe, &mission, &vehicle) ? ApolloModel(APOLLO_MISSIONS[mission], vehicle, app.tDays) : -1;
            if (model >= 0) mid = FromF(Vector3RotateByQuaternion({0, 0, -1}, ApolloPose(app, app.voyProbe, model))) * app.voyCamMid;
        }
        app.voyPush = V3();
        ApolloPieces tv;   // 離れていく部品（第3段・切り離した段）: 機体と部品の間を、両方が入る距離から見る
        if (ApolloPiecesAt(app, app.apolloMission, &tv) && tv.camW > 0 && (tv.pair || app.voyProbe == ApolloBody(app, app.apolloMission, 0))) {
            if (Len(tv.camShift) > 0) {
                // 右下へ離れる時は 2 機の真ん中、ほぼ真横へ離れる時（13 号）は、部品が右上の図に隠れないように部品の側を見る
                V3 n = Norm(tv.camShift);
                tv.camTarget = tv.camTarget + tv.camShift * (ApolloSmooth((Dot(n, ShipRight(s)) + 0.3) / 0.6) * (1 + ApolloSmooth((Dot(n, ShipUp(s)) + 0.5) / 0.4)));
            }
            mid = mid * (1 - tv.camW) + (tv.camTarget - b.pos) * tv.camW;
            app.voyPush = (tv.camTarget - b.pos) * tv.camW;
            k = k * (1 - tv.camW) + tv.camSize * 1.3 / 0.034 * tv.camW;
        }
        s.local = mid + s.local * k;
        double w = app.voyGroundW;
        if (w > 0) {
            // 地面の近く: カメラは地面から 15 m より下には行けない（自機の視点の決まり）ので、少し離れた 16 m 以上の高さから
            // 機体の中ほどを見下ろす（ApolloGroundWant）
            int gb;
            ApolloVel(app, app.voyProbe, app.tDays, &gb);
            const Body& o = app.B[gb];
            V3 up = Norm(b.pos - o.pos);
            double alt = SurfaceDist(o, b.pos);
            V3 h = ShipFwd(s) - up * Dot(ShipFwd(s), up);
            h = Len(h) > 1e-9 ? Norm(h) : Norm(Cross(up, V3(1, 0, 0)));
            V3 side = Norm(Cross(h, up));
            V3 cam = h * (-0.045 * k) - side * (0.010 * k) + up * std::max(0.016 - alt, Dot(mid, up) + 0.004);
            Quaternion q = QuatFromBasis(Norm(mid - cam), up);
            s.q = QuaternionSlerp(s.q, q, (float)w);
            s.local = s.local * (1 - w) + cam * w;
        }
        MoonwalkView mw;   // 月面の宇宙飛行士: 旗のそばの低い所から
        app.voyLowCam = 0;
        if (MoonwalkCam(app, app.apolloMission, &mw)) {
            s.q = QuaternionSlerp(s.q, QuatFromBasis(Norm(mw.target - mw.cam), mw.up), (float)mw.w);
            s.local = s.local * (1 - mw.w) + (mw.cam - ShipUp(s) * 0.0025 - b.pos) * mw.w;   // 操縦席の目の高さ（UpdateCamera）の分を引く
            app.voyLowCam = mw.w;
        }
        PadCameraBlend(app, b, s);
        int fixedBody = ApolloFixedBody(b.d, app.tDays);
        if (fixedBody >= 0) {
            const Body& o = app.B[fixedBody];
            V3 cam = b.pos + s.local, up = Norm(cam - o.pos);
            double alt = SurfaceDist(o, cam), minAlt = fixedBody == B_EARTH ? 0.03 - 0.028 * app.voyLowCam : 0.002 - 0.004 * app.voyLowCam;
            if (alt < minAlt) s.local = s.local + up * (minAlt - alt);
        }
    }
}

// アポロ: 画面の上にしたい向き。近くの天体（地球か月）から外向き。見る向き dir がその向きに近い（天体を真下や真上に
// 見る）と上下が決まらず、少し動くだけで画面が半回転してしまうので、近づくにつれて進む向き（真上を見る時はその逆）を
// 上にする方へ連続的に移す（見る向きが天頂を越えても、上にしたい向きは画面の中で同じ側に残る）
static V3 ApolloUpWant(const App& app, V3 dir) {
    int ref;
    V3 v = ApolloVel(app, app.voyProbe, app.tDays, &ref);
    V3 u = ApolloUpHint(app, app.voyProbe, app.tDays);
    V3 h = ApolloFixedBody(app.B[app.voyProbe].d, app.tDays) >= 0 ? ApolloGroundDir(app, app.voyProbe, app.tDays, v, u) : v - u * Dot(v, u);
    if (Len(h) < 1e-9) h = Cross(app.B[ref].pole, u);
    if (Len(h) < 1e-9) return u;
    double c = Len(Cross(dir, u)), w = std::max(0.0, std::min(1.0, c / 0.4));
    double k = 1 - w * w * (3 - 2 * w);
    return Norm(u + Norm(h) * (Dot(dir, u) > 0 ? -k : k));
}

// 今見たい方向: 知らせを出しているできごとの天体、なければ次のできごとの天体、それもなければ進む向き
static V3 ApolloAimDir(const App& app, int* bodyOut);
static V3 VoyageAimDir(const App& app, int* bodyOut = nullptr) {
    if (app.apolloMission >= 0) return ApolloAimDir(app, bodyOut);
    const Body& p = app.B[app.voyProbe];
    int body = -1;
    if (app.voyCard >= 0) body = app.voySteps[app.voyCard].body;
    if (body < 0)
        for (const VoyageStep& st : app.voySteps)
            if (st.t > app.tDays && st.body >= 0) { body = st.body; break; }
    if (bodyOut) *bodyOut = body;
    if (body >= 0) {
        const Body& o = app.B[body];
        V3 d = o.pos - p.pos;
        double r = Len(d);
        // 近くで夜側を通る時は、昼側の縁（三日月形に光る部分）の方を見る。夜側の深さと近さに応じて中心から縁へ
        // 連続的に寄せる（切り替えで画面が飛ばないように）。遠い時や恒星は中心を
        if (body != B_SUN && r > 1e-6 && r < o.d.radius * 8) {
            V3 out = Norm(d * -1.0), toSun = Norm(app.B[B_SUN].pos - o.pos);
            double facing = Dot(out, toSun);
            V3 side = toSun - out * facing;
            if (facing < 0 && Len(side) > 1e-9) {
                auto smooth = [](double x) { x = std::max(0.0, std::min(1.0, x)); return x * x * (3 - 2 * x); };
                double w = smooth(-facing / 0.3) * smooth((o.d.radius * 8 - r) / (o.d.radius * 2));
                d = o.pos + Norm(side) * (o.d.radius * w) - p.pos;
            }
        }
        // 衛星: 時間を速めている間は母天体のまわりを何周も回り、追うとカメラが左右に振れる。画面の上で
        // 1 周が短く（10 秒より短い）、振れの見かけの大きさ（衛星の軌道の見かけの半径）も見て分かる間は
        // 母天体の方を見て、時間が遅くなるにつれて衛星へ寄せる
        if (o.d.parent > 0 && o.d.moonA > 0 && o.d.moonPeriod > 0 && r > 1e-6) {
            auto ramp = [](double x, double lo, double hi) {
                x = std::max(0.0, std::min(1.0, (x - lo) / (hi - lo)));
                return x * x * (3 - 2 * x);
            };
            const Body& host = app.B[o.d.parent];
            double perSec = app.voyRate / (o.d.moonPeriod * 86400);              // 画面の 1 秒あたりの周回数
            double swing = std::atan(std::min(1.0, o.d.moonA / r)) / DEG;        // 振れの見かけの大きさ deg
            double w = 1 - ramp(perSec, 0.02, 0.1) * ramp(swing, 0.02, 0.08);
            d = host.pos + (p.pos + d - host.pos) * w - p.pos;
        }
        if (Len(d) > 1e-6) return Norm(d);
    }
    return Len(p.pos - app.B[B_SUN].pos) > 1e-6 ? Norm(app.voyAim) : V3(1, 0, 0);   // 目標のない巡航は今の向きのまま
}

// アポロ計画の見る向き: 知らせを出しているか次のできごとの向き（天体か、進む向き）。地面の近く（打ち上げ・月面・突入）では
// 水平に近い向きにして、カメラが地面の下に入らないように機体の横から見る
static V3 ApolloAimDir(const App& app, int* bodyOut) {
    const Body& p = app.B[app.voyProbe];
    int look = AP_LOOK_FWD;
    if (app.voyCard >= 0) look = app.voySteps[app.voyCard].body;
    else
        for (const VoyageStep& st : app.voySteps)
            if (st.t > app.tDays) { look = st.body; break; }
    if (bodyOut) *bodyOut = look;
    int ref;
    V3 v = ApolloVel(app, app.voyProbe, app.tDays, &ref);
    V3 up = Norm(p.pos - app.B[ref].pos);
    V3 dir = look >= 0 ? Norm(app.B[look].pos - p.pos) : Len(v) > 1e-9 ? Norm(v) : up;
    double fw = ApolloFixedFade(p.d, app.tDays, 10.0);
    if (fw > 0) {
        // 進む向きを見る時と、見る天体が真上・真下にある時は、地面に対して水平に進む向き（止まっている間も揺れない）。
        // 区間の前後は 10 秒かけて普通の見方と移し合う（軌道に入って真下の地球を見る時に、カメラが一度に振り下ろされないように）
        if (ApolloFixedBody(p.d, app.tDays) < 0) v = v - ApolloSpinVel(app.B[ref], p.pos - app.B[ref].pos);   // 地面に対する速度
        V3 h = look >= 0 ? dir - up * Dot(dir, up) : V3();
        if (Len(h) < 0.2) h = ApolloGroundDir(app, app.voyProbe, app.tDays, v, up);
        if (Len(h) < 1e-9) h = Cross(app.B[ref].pole, up);
        double tilt = std::max(0.0, std::min(1.0, (Len(v) / 86400 - 0.005) / 0.045));   // 止まっている間（月面・発射台）は水平に
        V3 g = Norm(Norm(h) + up * (0.15 * tilt * tilt * (3 - 2 * tilt)));
        V3 r = g * fw + dir * (1 - fw);
        dir = Len(r) > 1e-9 ? Norm(r) : g;
    }
    // 離れていく部品（月着陸船を引き出す手順の第3段、切り離したサターンの段）: 機体と部品を横から（日の当たる側から、
    // 少し後ろ寄りに）見る
    ApolloPieces tv;
    if (ApolloPiecesAt(app, app.apolloMission, &tv) && tv.camW > 0 && (tv.pair || app.voyProbe == ApolloBody(app, app.apolloMission, 0))) {
        V3 a = FromF(Vector3RotateByQuaternion({0, 0, -1}, tv.axis)), sun = Norm(app.B[B_SUN].pos - tv.camTarget);
        V3 side = sun - a * Dot(sun, a);
        if (Len(side) < 0.2) side = Cross(a, Y_UP);
        V3 d = Len(tv.look) > 0 ? tv.look : Norm(Norm(side) * -1.0 + a * 0.25);
        // 2 つの向きの間を同じ速さで回して移す（足し合わせると、逆に近い向きどうし（地球を見る向きと横から見る向き）の
        // 間では、半分の所で 1 フレームに何度も振れる）
        double th = std::acos(std::max(-1.0, std::min(1.0, Dot(dir, d)))), sn = std::sin(th);
        if (sn > 1e-3) dir = Norm(dir * (std::sin((1 - tv.camW) * th) / sn) + d * (std::sin(tv.camW * th) / sn));
        else if (th < 1) dir = d;
    }
    return dir;
}

static void PrepareVoyageLocal(App& app, int k);
// 時刻 t に応じた時間の速さと、出す知らせを決める（dt: 前のフレームからの画面の秒。頭出しの時は 0）
static void UpdateVoyageRate(App& app, double dt = 0) {
    const double day = 86400.0;
    double rate = app.voyCruise;
    int card = -1;
    for (size_t k = 0; k < app.voySteps.size(); k++) {
        double delta = (app.tDays - app.voySteps[k].t) * day;
        const double hold = k == 0 && delta > 0 && (app.apolloMission >= 0 || LaunchOf(app, app.voyProbe) >= 0) ? 26 : VOY_HOLD_SEC;   // 打ち上げは塔を過ぎて見方が移るまで
        rate = std::min(rate, std::max(1.0, (std::fabs(delta) - hold) / VOY_RAMP_SEC));
        // 近い場面が続く時（ガリレオの到着と突入機の突入は 11 分差）は、一番近い場面の知らせ
        if (std::fabs(delta) < VOY_CARD_LEAD_SEC && (card < 0 || std::fabs(delta) <= std::fabs(app.tDays - app.voySteps[card].t) * day))
            card = (int)k;
    }
    if (app.apolloMission >= 0) {   // サターンの段間リングを捨てる時も、場面と同じように時間をゆっくりにする
        double tA, tR, tB;
        if (ApolloStagingTimes(APOLLO_MISSIONS[app.apolloMission], &tA, &tR, &tB))
            rate = std::min(rate, std::max(1.0, (std::fabs(app.tDays - tR) * day - VOY_HOLD_SEC) / VOY_RAMP_SEC));
    }
    if (app.apolloMission >= 0 && APOLLO_MISSIONS[app.apolloMission].tde) {
        // 月着陸船を引き出す手順: ドッキング（やり直しの接触も）と引き出しも、場面と同じように時間をゆっくりにする
        const ApolloMission& m = APOLLO_MISSIONS[app.apolloMission];
        const ApolloTde& d = *m.tde;
        auto slow = [&](const char* get) {
            if (get) rate = std::min(rate, std::max(1.0, (std::fabs(app.tDays - ApolloT(m, get)) * day - VOY_HOLD_SEC) / VOY_RAMP_SEC));
        };
        slow(d.dock);
        slow(d.eject);
        for (int k = 0; k < d.keyCount; k++)
            if (d.keys[k].gap == 0) slow(d.keys[k].get);
        // 2 機を入れる見方から戻す間は、戻るのが画面で 2 秒ほどかかる速さまでにする（時間を速めたまま戻すと、カメラが
        // 1 フレームで何百 m も寄り、続けて振り向く）。滑らかな移り方の傾きは最大で平均の 1.5 倍なので、画面の 1 秒あたり
        // 0.75 まで
        const double h = 1.0 / 86400;
        double slope = std::fabs(ApolloTdeCamW(app, app.apolloMission, app.tDays + h) - ApolloTdeCamW(app, app.apolloMission, app.tDays - h)) / 2;
        if (slope > 0) rate = std::min(rate, std::max(1.0, 0.75 / slope));
    }
    if (app.apolloMission >= 0 && APOLLO_MISSIONS[app.apolloMission].lunar) {
        // 月を回る軌道での切り離しとドッキング: 接触（固くつながる前）も場面と同じように時間をゆっくりにし、2 機を入れる見方へ
        // 移る間と戻す間は、月着陸船を引き出す手順と同じく、画面の 1 秒あたり 0.75 までの移り方にする
        const ApolloMission& m = APOLLO_MISSIONS[app.apolloMission];
        if (m.lunar->contact)
            rate = std::min(rate, std::max(1.0, (std::fabs(app.tDays - ApolloT(m, m.lunar->contact)) * day - VOY_HOLD_SEC) / VOY_RAMP_SEC));
        // 2 機を入れる見方の間は、入れる大きさ（2 機の間）が画面の 1 秒あたり半分より速く変わらないようにする
        const double h = 1.0 / 86400;
        ApolloPieces a, b;
        double wa = ApolloRdvView(app, app.apolloMission, app.tDays + h, &a), wb = ApolloRdvView(app, app.apolloMission, app.tDays - h, &b);
        double slope = std::fabs(wa - wb) / 2;
        if (slope > 0) rate = std::min(rate, std::max(1.0, 0.75 / slope));
        double grow = wa > 0 && wb > 0 ? std::fabs(a.camSize - b.camSize) / 2 : 0;
        if (grow > 0) rate = std::min(rate, std::max(1.0, 0.5 * std::min(a.camSize, b.camSize) / grow));
        // ドッキングの前に 2 機が 400 m まで近づく（見方を移し始める）前から、時間をゆっくりにしておく（速めたまま入ると、
        // 1 フレームの間に見方が大きく移る）。そこまでの時間 Δ 秒から、できごとの前と同じように Δ / 1.5 + 20 倍まで
        double ga, gb;
        ApolloRdvView(app, app.apolloMission, app.tDays + h, nullptr, &ga);
        ApolloRdvView(app, app.apolloMission, app.tDays - h, nullptr, &gb);
        double closing = (gb - ga) / 2;   // km/s
        if (ga > 0.4 && gb > 0 && closing > 0) rate = std::min(rate, std::max(1.0, (ga - 0.4) / closing / VOY_RAMP_SEC + 20));
    }
    if (app.apolloMission >= 0) {
        // 機械船の切り離し（13 号は月着陸船の切り離しも）と上昇段の切り離しと子衛星: 2 機を入れる見方へ移る間と戻す間は画面の 1 秒あたり 0.25 まで（横から
        // 見る向きと普段の向きの違いが大きく、0.75 では 1 フレームで 10° 回る）、入れる大きさは 1 秒あたり半分まで。切り離しの向きへ回る間（切り離しの 10 分前から 4 分）は、
        // 噴射の前に向きを変える時と同じように、回り始めと回り終わりの前後で時間をゆっくりにする
        const ApolloMission& m = APOLLO_MISSIONS[app.apolloMission];
        const double h = 1.0 / 86400;
        ApolloPieces a, b;
        double wa = ApolloSepView(app, app.apolloMission, app.tDays + h, &a), wb = ApolloSepView(app, app.apolloMission, app.tDays - h, &b);
        double slope = std::fabs(wa - wb) / 2;
        if (slope > 0) rate = std::min(rate, std::max(1.0, 0.25 / slope));
        double grow = wa > 0 && wb > 0 ? std::fabs(a.camSize - b.camSize) / 2 : 0;
        if (grow > 0) rate = std::min(rate, std::max(1.0, 0.5 * std::min(a.camSize, b.camSize) / grow));
        auto slow = [&](double t) { rate = std::min(rate, std::max(1.0, (std::fabs(app.tDays - t) * day - VOY_HOLD_SEC) / VOY_RAMP_SEC)); };
        bool stack = true;
        double ts = ApolloSmSepT(m, &stack);
        if (!stack) {
            slow(ts - SMSEP_TURN0 / day);
            slow(ts - (SMSEP_TURN0 - SMSEP_TURN) / day);
        }
        // 月を回る軌道での上昇段の切り離し（場面になっていない号が多い）: 切り離しの時と、司令船が回り始める時と回り終わる時
        double ta = ApolloAscJettT(m);
        if (std::isfinite(ta)) {
            slow(ta);
            for (double s : {-AJ_TURN0, -AJ_TURN0 + AJ_TURN, AJ_HOLD, AJ_HOLD + AJ_BACK}) slow(ta + s / day);
        }
        // 子衛星を放つ時と、司令船が回り始める時と回り終わる時
        double tss = ApolloSubsatT(m);
        if (std::isfinite(tss)) {
            double t0 = ApolloSubsatTurnT(m);
            for (double tt : {tss, t0, t0 + SS_TURN / day, tss + SS_HOLD / day, tss + (SS_HOLD + SS_BACK) / day}) slow(tt);
        }
        // 地球へ戻る途中の船外活動: ハッチを開ける時と閉める時、司令船操縦士が外へ出始める時と中へ入り終わる時。その間は 30 倍まで
        // （機器室への行き来の 1〜2 分が画面で数秒）
        if (m.eva) {
            const ApolloEva& e = *m.eva;
            double t0 = ApolloT(m, e.open), t1 = ApolloT(m, e.close);
            slow(t0);
            slow(t1);
            slow(ApolloT(m, e.keys[0].get));
            slow(ApolloT(m, e.keys[e.keyCount - 1].get));
            if (app.tDays > t0 - EVA_FADE / day && app.tDays < t1 + EVA_FADE / day) rate = std::min(rate, EVA_RATE);
        }
    }
    {   // パラシュート: 出す 3 秒前から開き切るまで時間等倍で、その前後も場面と同じようにゆっくりに
        auto chute = [&](double t, double len) {
            const double d = (app.tDays - t) * day, x = d < -3 ? -3 - d : d > len ? d - len : 0;
            rate = std::min(rate, std::max(1.0, x / VOY_RAMP_SEC));
        };
        if (app.apolloMission >= 0) {
            const ApolloMission& m = APOLLO_MISSIONS[app.apolloMission];
            const bool art = IsArtemis(m);
            const double td = ApolloShapeChange(m, art ? PM_ORION_CM : PM_APOLLO_CM, art ? PM_ORION_DROGUE : PM_CM_DROGUE);
            const double tm = ApolloShapeChange(m, art ? PM_ORION_DROGUE : PM_CM_DROGUE, art ? PM_ORION_MAIN : PM_CM_MAIN);
            if (std::isfinite(td)) chute(td, art ? 18 : 12);
            if (std::isfinite(tm)) chute(tm, art ? 21 : 14);
        } else if (const int k = LaunchOf(app, app.voyProbe); k >= 0 && LAUNCHES[k].rocket == 6) {
            const double t0 = LaunchT0(LAUNCHES[k]);
            const auto& v = VOS_TIMES;
            if (VosCapsule(LAUNCHES[k])) {
                chute(t0 + v.drogue / day, 3);
                chute(t0 + v.chute / day, 6);
            } else {
                chute(t0 + v.gChute / day, 5);
                chute(t0 + v.gLand / day, 9);
            }
        }
        if (app.B[app.voyProbe].d.luno) {   // ルノホート: 斜路が降りる間と、走っている間、ふたが開く間は 4 倍まで
            const double d = (app.tDays - LUNO_T0) * day;
            for (const auto& w : {std::pair<double, double>{LUNO_RAMP, LUNO_RAMP + 42}, {-3, LunoStop() + 55}})
                rate = std::min(rate, std::max(d > 30 && d < LunoStop() - 12 ? 5.0 : 3.0, (d < w.first ? w.first - d : d > w.second ? d - w.second : 0) / VOY_RAMP_SEC));
        }
        if (app.B[app.voyProbe].d.h2cap) chute(H2C_T0 + H2C_CHUTE / day, 4);
    }
    if (app.apolloMission >= 0)   // 月面の宇宙飛行士: 始まりと終わりの前後もゆっくりに
        for (const Moonwalk& w : MOONWALKS) {
            const ApolloMission& m = APOLLO_MISSIONS[app.apolloMission];
            if (std::strcmp(w.mission, m.name) != 0) continue;
            const double a = ApolloT(m, w.from), b = ApolloT(m, w.to), d = app.tDays < a ? a - app.tDays : app.tDays > b ? app.tDays - b : 0;
            // 立っている間は 4 倍まで、歩いている間は 1.5 倍まで
            double cap = 4;
            for (const MoonwalkMan& man : w.man)
                for (int i = 0; i + 1 < man.n; i++) {
                    if (man.k[i].pose != MW_WALK) continue;
                    const double wa = ApolloT(m, man.k[i].get), wb = ApolloT(m, man.k[i + 1].get);
                    const double s = app.tDays < wa ? wa - app.tDays : app.tDays > wb ? app.tDays - wb : 0;
                    cap = std::min(cap, 1.5 + s * day / 4);
                }
            rate = std::min(rate, std::max(cap, d * day / VOY_RAMP_SEC));
        }
    rate = std::min(rate, ArtemisRateCap(app));   // アルテミス II の手動操縦の試験の間
    {   // 天体を短い周期で回る間は、離れて軌道ごと見る見方を使わない時（抑えても長くならない）と、その見方へ移る間と戻る間は、
        // 画面の 1 秒に 0.5 周まで（探査機のそばから見たまま 1 秒に何周もすると、天体が画面のあちこちへ飛んで見える。VoyageOrbitPull）
        app.voyRateFree = rate;
        const ProbeSeg* sp;
        V3 r, v, pd, pn;
        double a, period, screen, capped, pdist;
        if (VoyageOrbitAround(app, -1, &sp, &r, &v, &a, &period, &screen, &capped)) {
            double half = std::max(1.0, 0.5 * period * 86400);
            if (capped <= VOY_CAP_MAX_SEC) rate = std::min(rate, half);
            else if ((app.voyPullW > 0 || VoyageOrbitPull(app, app.voyAimBody, &pd, &pdist, &pn) > 0) && app.voyPullW < 1) rate = std::min(rate, half);
        }
    }
    if (app.apolloMission >= 0 && app.voyProbe >= 0) {
        // 主エンジンの噴射（場面になっていない回避や軌道修正も）: 機体は噴射の前後 4 分かけて噴射の向きと回り合うので、
        // 噴射の始まりと終わりの前後は場面と同じように時間をゆっくりにする（速めたままだと 1 フレームで何十度も振り回される）
        const BodyDef& bd = app.B[app.voyProbe].d;
        if (bd.apollo >= 0 && bd.apollo < (int)g_apollo.size())
            for (const ApolloBurn& bn : g_apollo[bd.apollo].burns) {
                if (bn.engine == AP_ENG_RCS || bn.engine == AP_ENG_LM_RCS) continue;
                double delta = std::min(std::fabs(app.tDays - bn.t0), std::fabs(app.tDays - bn.t1)) * day;
                rate = std::min(rate, std::max(1.0, (delta - VOY_HOLD_SEC) / VOY_RAMP_SEC));
            }
        // 機体の向きが回る速さ（前後 30 秒の向きの差）から、画面の 1 秒あたり 60° まで（地球や月の近くを速めたまま通ると、
        // 進む向きと天体から外向きに合わせた機体が 1 フレームで 3° 以上回る）
        int mission, vehicle;
        int model = ApolloVehicleOf(app, app.voyProbe, &mission, &vehicle) ? ApolloModel(APOLLO_MISSIONS[mission], vehicle, app.tDays) : -1;
        if (model >= 0) {
            const double hs = 30;
            Quaternion qa = ApolloPose(app, app.voyProbe, model, app.tDays - hs / day), qb = ApolloPose(app, app.voyProbe, model, app.tDays + hs / day);
            double c = std::fabs(qa.x * qb.x + qa.y * qb.y + qa.z * qb.z + qa.w * qb.w);
            double turn = 2 * std::acos(std::min(1.0, c)) / DEG / (2 * hs);   // 度 / 秒
            if (turn > 1e-9) rate = std::min(rate, std::max(1.0, 60.0 / turn));
        }
    }
    if (app.apolloMission >= 0) {
        // アポロ: できごとが続くので、できごとの 20 秒前から次のできごとまでそのできごとの知らせを出す（30 分たったら消す）
        card = -1;
        for (size_t k = 0; k < app.voySteps.size(); k++) {
            double delta = (app.tDays - app.voySteps[k].t) * day;
            if (delta >= -20) card = delta < 1800 ? (int)k : -1;
        }
    }
    // アポロ: 時間を速める時は画面の 1 秒あたり 4 倍まで（できごとの後に速める普段の速め方は 1 秒あたり 2 倍ほど。2 機を入れる
    // 見方の制限が外れた時などに、1 フレームで何十倍にも跳ばないように）
    if (app.apolloMission >= 0 && dt > 0) rate = std::min(rate, std::max(1.0, app.voyRate) * std::exp(dt * std::log(4.0)));
    if (app.voyDone) rate = 1;
    // 拡大図の軌跡は、場面に近づいた時に一度だけ求める（巡航の速さで 1 日以内）
    for (size_t k = 0; k < app.voySteps.size(); k++)
        if (!app.voyLocal[k].ready && std::fabs(app.tDays - app.voySteps[k].t) < (app.apolloMission >= 0 ? 0.25 : 3.0))
            PrepareVoyageLocal(app, (int)k);
    if (card < 0 && app.voyDone) card = (int)app.voySteps.size() - 1;
    app.voyRate = rate;
    app.voyCard = card;
}

static void StopVoyage(App& app) {
    if (!app.voyageOn) return;
    app.voyageOn = false;
    app.apolloMission = -1;
    app.cockpit = app.voySavedCockpit;
    SetTimeLevel(app, 1);
    app.paused = false;
    app.eventZoom = false;
    if (app.voySavedPhysics) SetPhysics(app, true);
    UpdateReferenceFrame(app);
    Toast(app, T(UI_VOY_STOPPED));
}

// 時刻 t へ移す（場面の頭出し）
static void VoyageJump(App& app, double t) {
    app.tDays = t;
    app.voyDone = false;
    UpdateBodies(app.B, app.tDays);
    UpdateVoyageRate(app);
    app.voyProbe = VoyageFocusAt(app, app.tDays);
    app.voyAim = VoyageAimDir(app, &app.voyAimBody);
    app.voyAimPrevWant = app.voyAim;
    {   // 天体から離れて軌道ごと見る見方は、頭出しの時はすぐその見方に
        V3 pd;
        V3 pn;
        double pdist = 0, pw = VoyageOrbitPull(app, app.voyAimBody, &pd, &pdist, &pn);
        app.voyPullW = pw;
        app.voyPullBody = pw > 0 ? app.voyAimBody : -1;
        app.voyPullPhiOk = false, app.voyPullDPrevOk = false, app.voyPullStepDt = 0;
        if (pw > 0) app.voyPullDir = pd, app.voyPullDist = pdist, app.voyPullN = pn;
    }
    app.voyLaunchK = LaunchCamK(app, app.voyProbe, &app.voyLaunchMid);
    if (app.apolloMission >= 0) {
        app.voyUp = app.voyUpPrevWant = ApolloUpWant(app, app.voyAim);
        ApolloCamFit(app, &app.voyCamK, &app.voyCamMid);
        app.voyGroundW = ApolloGroundWant(app);
    }
    PlaceVoyageCamera(app, app.voyAim);
}

// 巡航の速さ（0: ゆっくり, 1: 標準, 2: 速い）
static void VoyageSetSpeed(App& app, int speed) {
    app.voySpeed = std::max(0, std::min(2, speed));
    if (app.voySteps.size() < 2) return;
    double days = app.voySteps.back().t - app.voySteps.front().t;
    app.voyCruise = std::max(app.apolloMission >= 0 || days < 1 ? 0.001 : 0.2, std::min(80.0, days / VOY_CRUISE_WALL_SEC[app.voySpeed])) * 86400.0;
}

// 旅の名前（延長ミッションはその名前）
static std::string VoyageName(const App& app, int i, int leg) {
    if (app.apolloMission >= 0) return TR(APOLLO_MISSIONS[app.apolloMission].jp, APOLLO_MISSIONS[app.apolloMission].en);
    if (const VoyageLeg* l = leg > 1 ? FindVoyageLeg(app.B[i].d, leg) : nullptr) return TR(l->nameJp, l->nameEn);
    if (const VoyageGoal* g = leg <= 1 ? FindVoyageGoal(app.B[i].d) : nullptr; g && g->nameJp) return TR(g->nameJp, g->nameEn);
    return TR(app.B[i].d.jp, app.B[i].d.en);
}

// 探査機 i の区間 leg の旅を始める。scene: 場面の番号（0 が出発、負なら末尾から）。t が有効ならその時刻から
static bool StartVoyage(App& app, int i, int leg, int scene, double t) {
    if (!VoyageCapable(app, i)) return false;
    std::vector<VoyageStep> steps;
    double length;
    BuildVoyage(app, i, leg, &steps, &length);
    if (steps.size() < 2) return false;
    if (app.tourOn) app.tourOn = false;
    app.autopilot = false;
    app.warpT = -1;
    app.voySavedPhysics = app.physics;
    if (app.physics) SetPhysics(app, false);
    app.voySavedCockpit = app.voyageOn ? app.voySavedCockpit : app.cockpit;
    if (app.mouseCaptured) {   // 旅の間は下のタイムラインを押せるよう、マウスを捕まえない（見回すのは左ドラッグ）
        app.mouseCaptured = false;
        EnableCursor();
    }
    app.voyageOn = true;
    app.voyProbe = i;
    app.voyMain = i;
    app.voyLeg = leg;
    app.voySteps = steps;
    app.voyLength = length;
    app.voyLocal.assign(steps.size(), App::VoyLocal());
    app.voyLookYaw = app.voyLookPitch = app.voyLookHold = 0;
    app.cockpit = true;       // 自機は描かない
    app.paused = false;
    SetTimeLevel(app, 1);
    app.eventZoom = false;
    app.frameLock = false;
    app.target = i;
    SampleVoyageTrack(app);
    double t0 = steps.front().t, t1 = steps.back().t;
    VoyageSetSpeed(app, app.voySpeed);
    int n = (int)steps.size();
    if (scene < 0) scene = n + scene;
    scene = std::max(0, std::min(n - 1, scene));
    double start = std::isfinite(t) && t >= t0 && t <= t1 ? t : scene == 0 ? t0 : std::max(t0, steps[scene].t - (t1 - t0 < 1 ? 20.0 / 86400 : VOY_SCENE_LEAD_DAYS));
    // 前のできごとを跨がないよう、直前のできごとの少しあとより前には戻らない
    if (!std::isfinite(t)) {
        if (scene > 0) start = std::max(start, steps[scene - 1].t + VOY_CARD_LEAD_SEC / 86400.0);
        start = std::min(start, steps[scene].t);
    }
    VoyageJump(app, start);
    return true;
}

// ブラウザ版: 形のモデルか地図（地形）が起動の後に届いたら、地表に降りるか衝突して終わる区間（ロゼッタ・NEAR シューメーカー・
// メッセンジャー）の終わりの時刻を、届いた地表で求め直す
static void RefreshVoyageSurface(App& app) {
    if (!app.voyageOn || app.apolloMission >= 0 || app.voyMain < 0) return;
    const VoyageLeg* l = FindVoyageLeg(app.B[app.voyMain].d, app.voyLeg);
    if (!l || !l->end || l->end[0]) return;
    std::vector<VoyageStep> steps;
    double length;
    BuildVoyage(app, app.voyMain, app.voyLeg, &steps, &length);
    if (steps.size() != app.voySteps.size()) return;
    app.voySteps = steps;
    app.voyLength = length;
    app.voyDone = false;
    SampleVoyageTrack(app);
}

// アポロ計画の飛行 mission を始める。scene: 場面の番号（0 が打ち上げ、負なら末尾から）。t が有効ならその時刻から
static bool StartApollo(App& app, int mission, int scene, double t) {
    if (mission < 0 || mission >= APOLLO_COUNT) return false;
    const ApolloMission& m = APOLLO_MISSIONS[mission];
    int csm = ApolloBody(app, mission, 0);
    if (csm < 0 || app.B[csm].d.apollo < 0) return false;
    std::vector<VoyageStep> steps;
    for (int k = 0; k < m.eventCount; k++) {
        const ApolloEvent& e = m.events[k];
        VoyageStep st;
        st.kind = VS_APOLLO;
        st.t = ApolloT(m, e.get);
        st.body = e.look;
        st.count = k;
        // 右上の拡大図: 月の影響圏の中なら月のまわり、地球の近く（高度 2,000 km まで）なら地球のまわり
        int b = ApolloBody(app, mission, e.vehicle);
        V3 pe = PosAt(app.B, b, st.t), pm = PosAt(app.B, B_MOON, st.t), pg = PosAt(app.B, B_EARTH, st.t);
        st.mapBody = Len(pe - pm) < app.B[B_MOON].soi ? B_MOON : Len(pe - pg) < app.B[B_EARTH].d.radius + 2000 ? B_EARTH : -1;
        steps.push_back(st);
    }
    // 打ち上げの少し前から（発射台のロケット）
    steps.front().t = std::max(steps.front().t, ApolloLaunch(m));
    if (app.tourOn) app.tourOn = false;
    app.autopilot = false;
    app.warpT = -1;
    app.voySavedPhysics = app.voyageOn ? app.voySavedPhysics : app.physics;
    if (app.physics) SetPhysics(app, false);
    app.voySavedCockpit = app.voyageOn ? app.voySavedCockpit : app.cockpit;
    if (app.mouseCaptured) {
        app.mouseCaptured = false;
        EnableCursor();
    }
    app.voyageOn = true;
    app.apolloMission = mission;
    app.voyProbe = csm;
    app.voyMain = -1;
    app.voyLeg = 1;
    app.voySteps = steps;
    app.voyLength = 0;
    app.voyLocal.assign(steps.size(), App::VoyLocal());
    app.voyLookYaw = app.voyLookPitch = app.voyLookHold = 0;
    app.cockpit = true;
    app.paused = false;
    SetTimeLevel(app, 1);
    app.eventZoom = false;
    app.frameLock = false;
    app.target = csm;
    SampleVoyageTrack(app);
    VoyageSetSpeed(app, app.voySpeed);
    int n = (int)steps.size();
    if (scene < 0) scene = n + scene;
    scene = std::max(0, std::min(n - 1, scene));
    double t0 = steps.front().t - 30.0 / 86400, t1 = steps.back().t;   // 打ち上げの 30 秒前から
    app.voySteps.front().t = steps.front().t;
    double start = std::isfinite(t) && t >= t0 && t <= t1 ? t : scene == 0 ? t0 : steps[scene].t - 60.0 / 86400;
    if (!std::isfinite(t) && scene > 0) start = std::max(start, steps[scene - 1].t + 1.0 / 86400);
    app.voyProbe = VoyageFocusAt(app, start);
    VoyageJump(app, start);
    return true;
}

// URL の voyage= と scene= から始める（起動時に一度）。scene: launch / arrive / 場面の番号（1 から）
static void StartPendingVoyage(App& app) {
    if (!app.pendingApollo.empty()) {   // アポロ計画: apollo=11 など。アルテミス計画は ApplyShareQuery で "Artemis II" などにしてある
        int mission = -1;
        for (int k = 0; k < APOLLO_COUNT; k++)
            if ("Apollo " + app.pendingApollo == APOLLO_MISSIONS[k].name || app.pendingApollo == APOLLO_MISSIONS[k].name) mission = k;
        const std::string& sc = app.pendingScene;
        int scene = sc == "end" || sc == "arrive" ? -1 : sc.empty() || sc == "launch" ? 0 : std::max(1, atoi(sc.c_str())) - 1;
        if (mission >= 0 && scene > 0) scene = ApolloSceneIndex(APOLLO_MISSIONS[mission], scene);
        if (mission < 0 || !StartApollo(app, mission, scene, app.pendingVoyageT)) Toast(app, T(UI_VOY_NOT_FOUND));
        app.pendingApollo.clear();
        return;
    }
    if (app.pendingVoyage.empty()) return;
    auto lower = [](std::string v) {
        for (char& ch : v) ch = (char)std::tolower((unsigned char)ch);
        return v;
    };
    int who = -1;
    for (size_t k = 0; k < app.B.size(); k++)
        if (VoyageCapable(app, (int)k) && lower(app.pendingVoyage) == lower(app.B[k].d.en)) who = (int)k;
    int scene = 0;
    const std::string& sc = app.pendingScene;
    if (sc == "arrive" || sc == "end") scene = -1;
    else if (!sc.empty() && sc != "launch") scene = std::max(1, atoi(sc.c_str())) - 1;
    if (who < 0 || !StartVoyage(app, who, std::max(1, app.pendingLeg), scene, app.pendingVoyageT)) Toast(app, T(UI_VOY_NOT_FOUND));
    app.pendingVoyage.clear();
}

// 場面 k へ移る（その場面の 1 日前から。前の場面の知らせが終わった後から）
static void VoyageGoScene(App& app, int k) {
    const std::vector<VoyageStep>& S = app.voySteps;
    if (k < 0 || k >= (int)S.size()) return;
    double t = k == 0 ? S[0].t : std::max(S[0].t, S[k].t - VOY_SCENE_LEAD_DAYS);
    if (k > 0) t = std::min(S[k].t, std::max(t, S[k - 1].t + VOY_CARD_LEAD_SEC / 86400.0));
    VoyageJump(app, t);
}

// 画面下のタイムライン（出発から到着までを時刻で等分した棒）の位置
static Rectangle VoyageTimelineRect(const Cam& c) {
    return {c.W < 700 ? 20.0f : 32.0f, c.H - 62, c.W - (c.W < 700 ? 40 : 64), 10};
}
static float VoyageTimelineX(const App& app, Rectangle r, double t) {
    double t0 = app.voySteps.front().t, t1 = app.voySteps.back().t;
    return r.x + r.width * (float)std::max(0.0, std::min(1.0, (t - t0) / std::max(1e-9, t1 - t0)));
}
// p（2D の表示の座標）にある場面の番号。点から 9 ピクセル以内で一番近いもの。無ければ -1
static int VoyageTimelineScene(const App& app, Rectangle r, Vector2 p) {
    int best = -1;
    float bd = 9;
    for (size_t k = 0; k < app.voySteps.size(); k++) {
        float d = std::fabs(p.x - VoyageTimelineX(app, r, app.voySteps[k].t));
        if (d < bd && std::fabs(p.y - (r.y + r.height / 2)) < 14) { bd = d; best = (int)k; }
    }
    return best;
}
// タイムラインを押した: 場面の点ならその場面へ、ほかの所ならその時刻へ。押したなら true
static bool VoyageTimelineClick(App& app, Vector2 p) {
    Rectangle r = VoyageTimelineRect(UiCam(app.cam));
    if (!CheckCollisionPointRec(p, {r.x - 10, r.y - 12, r.width + 20, r.height + 24})) return false;
    int k = VoyageTimelineScene(app, r, p);
    if (k >= 0) VoyageGoScene(app, k);
    else {
        double t0 = app.voySteps.front().t, t1 = app.voySteps.back().t;
        VoyageJump(app, t0 + (t1 - t0) * std::max(0.0f, std::min(1.0f, (p.x - r.x) / r.width)));
    }
    return true;
}

static void VoyageCardText(const App& app, const VoyageStep& st, std::string* title, std::string* text);
static void DrawVoyageTimeline(const App& app) {
    const Cam& c = app.cam;
    Rectangle r = VoyageTimelineRect(c);
    float cy = r.y + r.height / 2, now = VoyageTimelineX(app, r, app.tDays);
    HudShade(r.x, cy, r.width, 1, 0.5f);
    DrawLineEx({r.x - 1, cy + 1}, {r.x + r.width + 1, cy + 1}, 4.0f, {0, 0, 0, 90});
    DrawLineEx({r.x, cy}, {r.x + r.width, cy}, 2.0f, Fade(HUD_SUB, 0.5f));
    DrawLineEx({r.x, cy}, {now, cy}, 2.0f, HUD_TGT);
    for (size_t k = 0; k < app.voySteps.size(); k++) {
        float x = VoyageTimelineX(app, r, app.voySteps[k].t);
        bool done = app.voySteps[k].t <= app.tDays;
        Color col = done ? HUD_TGT : Color{150, 162, 178, 255};
        DrawCircleV({x, cy}, (int)k == app.voyCard ? 5.0f : 3.5f, col);
    }
    DrawCircleV({now, cy}, 7.5f, {3, 7, 13, 255});
    DrawCircleV({now, cy}, 5.5f, HUD_INK);
    // マウスを乗せた場面の見出し
    Vector2 m = Vector2Scale(GetMousePosition(), 1 / UiScale(c));
    int k = app.mouseCaptured || app.touchUI ? -1 : VoyageTimelineScene(app, r, m);
    if (k >= 0) {
        std::string title, text;
        VoyageCardText(app, app.voySteps[k], &title, &text);
        std::string s = FmtDay(app.voySteps[k].t) + "  " + title;
        float w = TxtW(s.c_str(), 14) + 16, x = std::max(4.0f, std::min(c.W - w - 4, VoyageTimelineX(app, r, app.voySteps[k].t) - w / 2));
        DrawRectangleRounded({x, r.y - 34, w, 22}, 0.3f, 6, {0, 8, 20, 235});
        Txt(s.c_str(), x + 8, r.y - 31, 14, {255, 230, 170, 255});
    }
}

// 次・前の場面へ
static void VoyageSkip(App& app, int dir) {
    int n = (int)app.voySteps.size();
    if (dir > 0) {
        for (int k = 0; k < n; k++)
            if (app.voySteps[k].t > app.tDays + VOY_HOLD_SEC / 86400.0) {
                // ふつうは 1 日前へ。もう 1 日を切っていたら、等倍になる少し前（実時間で数秒）まで進める
                double t = app.voySteps[k].t - VOY_SCENE_LEAD_DAYS;
                if (t <= app.tDays) t = app.voySteps[k].t - 2 * VOY_HOLD_SEC / 86400.0;
                VoyageJump(app, std::max(app.tDays, t));
                return;
            }
        return;
    }
    for (int k = n - 1; k >= 0; k--)
        if (app.voySteps[k].t < app.tDays - 30.0 / 86400.0) {
            VoyageJump(app, k == 0 ? app.voySteps[0].t : std::max(app.voySteps[0].t, app.voySteps[k].t - VOY_SCENE_LEAD_DAYS));
            return;
        }
}

// 毎フレーム: 時間の速さを決め、カメラを探査機に付ける
static void UpdateVoyage(App& app, double dt) {
    if (!app.voyageOn) return;
    int prevProbe = app.voyProbe;
    app.voyProbe = VoyageFocusAt(app, app.tDays);   // 追う機体（アポロは司令船か月着陸船、探査機は切り離した機体を追う場面も）
    // 見回した向きは、操作をやめて 3 秒たつと滑らかに自動の向きへ戻る
    if (app.voyLookHold > 0) app.voyLookHold -= dt;
    else {
        double k = std::exp(-dt * 2.0);
        app.voyLookYaw *= k;
        app.voyLookPitch *= k;
        if (std::fabs(app.voyLookYaw) < 1e-4 && std::fabs(app.voyLookPitch) < 1e-4) app.voyLookYaw = app.voyLookPitch = 0;
    }
    double tEnd = app.voySteps.back().t;
    if (!app.voyDone && app.tDays >= tEnd) {
        // データの終わりで探査機が消える時は、その場で時間を止める。飛び続ける時は少し見せてから完了に
        std::vector<Body> B = app.B;
        for (Body& b : B) b.orbit.clear();
        UpdateBodies(B, tEnd + VOY_HOLD_SEC / 86400.0);
        bool ends = !B[app.voyProbe].active;
        if (ends || app.tDays >= tEnd + VOY_HOLD_SEC / 86400.0) {
            app.voyDone = true;
            if (ends) {
                app.paused = true;
                app.tDays = tEnd;
                UpdateBodies(app.B, app.tDays);
            }
        }
    }
    UpdateVoyageRate(app, dt);
    int aimBody;
    V3 want = VoyageAimDir(app, &aimBody);
    // カメラの向き: 同じ天体を追っている間は、その天体の見かけの動きの分だけ回す（毎秒 20° まで。通過の直後に
    // 時間が速まって天体が後ろへ飛び去る時に、振り回されないように）。残りのずれは 0.4 秒ほどで滑らかに詰める
    // （毎秒 40° まで）。見る天体が変わった時も、この詰め方で振り向く
    auto rotateToward = [](V3 v, V3 to, double maxAngle) {
        double c = std::max(-1.0, std::min(1.0, Dot(v, to)));
        double ang = std::acos(c);
        if (ang < 1e-9) return v;
        V3 perp = to - v * c;
        if (Len(perp) < 1e-12) return v;
        double step = std::min(ang, maxAngle);
        return Norm(v * std::cos(step) + Norm(perp) * std::sin(step));
    };
    V3 aim = app.voyAim;
    if (aimBody == app.voyAimBody && aimBody >= 0) {
        double moved = std::acos(std::max(-1.0, std::min(1.0, Dot(app.voyAimPrevWant, want))));
        if (moved > 1e-9) {   // 前のフレームの見たい向きから今の見たい向きへの回転を、今の向きにも掛ける
            V3 axis = Cross(app.voyAimPrevWant, want);
            if (Len(axis) > 1e-12) {
                axis = Norm(axis);
                // アポロで回っている天体（地球か月）を見ている時は、周回の動き（1 フレームで 10° まで）を制限しない（時間を
                // 速めると毎秒 100° 以上動き、追いつけないと見る向きが真下を外れて、画面が回ってしまう）。打ち上げ・着陸の後で
                // 見方が変わる時の飛びは、下で滑らかに詰める
                // アルテミス: 切り離しの見方（機体と部品を横から見る）へ移る間と戻る間は、見たい向きの変わりもその移り方なので制限する
                // （制限しないと、見方が戻る間に 1 フレームで 9° 回る）
                int ref = -1;
                if (app.apolloMission >= 0) ApolloVel(app, app.voyProbe, app.tDays, &ref);
                ApolloPieces tv;
                bool sepView = app.apolloMission >= 0 && APOLLO_MISSIONS[app.apolloMission].program == PROG_ARTEMIS &&
                               ApolloPiecesAt(app, app.apolloMission, &tv) && tv.camW > 0;
                double a = aimBody == ref && moved < 10 * DEG && !sepView ? moved : std::min(moved, 20 * DEG * dt);
                aim = aim * std::cos(a) + Cross(axis, aim) * std::sin(a) + axis * (Dot(axis, aim) * (1 - std::cos(a)));
                aim = Norm(aim);
            }
        }
    }
    double gap = std::acos(std::max(-1.0, std::min(1.0, Dot(aim, want))));
    app.voyAim = rotateToward(aim, want, std::min(gap * (1 - std::exp(-dt / 0.4)), 40 * DEG * dt));
    app.voyAimBody = aimBody;
    app.voyAimPrevWant = want;
    if (app.apolloMission >= 0) {
        // 画面の上: 見る向きのまわりの回転（傾き）として、近くの天体から外向き（離れると黄道の北、ApolloUpHint）へ寄せる。周回で回る分（1 フレームで
        // 10° まで）はそのまま追い、基準天体や追う機体が変わった時の飛びは 0.5 秒ほどで詰める。天体を真下や真上に見る間は
        // 外向きの向きが画面の上で定まらないので、近づくにつれて寄せるのを弱め、今の傾きのままにする
        V3 d = app.voyAim;
        auto perp = [&](V3 v) { V3 p = v - d * Dot(v, d); return Len(p) > 1e-9 ? Norm(p) : V3(); };
        auto roll = [&](V3 a, V3 b) { return std::atan2(Dot(Cross(a, b), d), Dot(a, b)); };   // a から b へ、d のまわりの角度
        auto rot = [&](V3 v, double a) { return Norm(v * std::cos(a) + Cross(d, v) * std::sin(a)); };
        V3 u = ApolloUpHint(app, app.voyProbe, app.tDays);
        double w = ApolloSmooth(Len(Cross(d, u)) / 0.4);
        V3 up = perp(u), prev = perp(app.voyUpPrevWant), cur = perp(app.voyUp);
        if (Len(cur) == 0) cur = perp(ApolloUpWant(app, d));
        if (w > 0 && Len(up) > 0) {
            if (Len(prev) > 0 && std::fabs(roll(prev, up)) < 10 * DEG) cur = rot(cur, roll(prev, up) * w);
            cur = rot(cur, roll(cur, up) * (1 - std::exp(-dt / 0.5)) * w);
        }
        app.voyUp = cur;
        app.voyUpPrevWant = u;
        // 機体の形が変わった時（段の切り離し・ドッキングなど）、離れ方と見る点を 1 秒ほどかけて移す
        double k, mid, f = 1 - std::exp(-dt / 0.6);
        ApolloCamFit(app, &k, &mid);
        if (APOLLO_MISSIONS[app.apolloMission].program == PROG_ARTEMIS && app.voyCamK > 0 && k > 0) {
            // アルテミス: 離れ方は 1 秒に 2 倍までで変える（パラシュートが開いた時と着水で消えた時に、10〜20 倍の大きさの違いを
            // 一気に寄ったり引いたりしないように）
            double lk = std::log(app.voyCamK), step = (std::log(k) - lk) * f, lim = std::log(2.0) * dt;
            app.voyCamK = std::exp(lk + std::max(-lim, std::min(lim, step)));
        } else {
            app.voyCamK += (k - app.voyCamK) * f;
        }
        app.voyCamMid += (mid - app.voyCamMid) * f;
        // 追う機体が変わった時（月面の月着陸船から上空の司令船へなど）は、すぐその機体の見方にする。地面の近くの見方を
        // 上空の機体に混ぜると、真下の月を見ていて水平の向きが定まらず、カメラがフレームごとに飛ぶ
        double gw = ApolloGroundWant(app);
        app.voyGroundW = app.voyProbe != prevProbe ? gw : app.voyGroundW + (gw - app.voyGroundW) * (1 - std::exp(-dt / 1.0));
    }
    {   // 打ち上げのロケット: 段を切り離して形が変わった時、離れ方を 1 秒ほどかけて移す
        double mid, k = LaunchCamK(app, app.voyProbe, &mid), f = 1 - std::exp(-dt / 0.6);
        app.voyLaunchK += (k - app.voyLaunchK) * f;
        app.voyLaunchMid += (mid - app.voyLaunchMid) * f;
    }
    {
        // 天体から離れて軌道ごと見る見方（VoyageOrbitPull）: 移る割合は画面の 5 秒で 0 から 1 まで動く速さで追う（引いて回り込む
        // 間に、見る向きが 1 フレームで何度も回らないように）。向きと距離（比で）は 1.5 秒ほどで追い、
        // 軌道を下げる噴射で遠い点が変わった時や、日の当たる側が軌道の面の裏表で入れ替わった時に一度に動かないようにする
        V3 pd, pn;
        double pdist = 0, pw = VoyageOrbitPull(app, aimBody, &pd, &pdist, &pn), f = 1 - std::exp(-dt / 1.5);
        if (pw > 0 && (app.voyPullBody != aimBody || app.voyPullW <= 0)) {
            if (app.voyPullW > 0 && app.voyPullBody >= 0) pw = 0;   // 別の天体の見方から戻している途中は、戻り切ってから
            else app.voyPullBody = aimBody, app.voyPullDir = pd, app.voyPullDist = pdist, app.voyPullN = pn;
        }
        if (pw > 0) {
            double c = std::max(-1.0, std::min(1.0, Dot(app.voyPullDir, pd))), th = std::acos(c);
            V3 perp = pd - app.voyPullDir * c;
            if (th > 1e-9 && Len(perp) > 1e-12) app.voyPullDir = Norm(app.voyPullDir * std::cos(th * f) + Norm(perp) * std::sin(th * f));
            app.voyPullDist *= std::pow(pdist / app.voyPullDist, f);
            app.voyPullN = Dot(pn, app.voyPullN) < 0 ? pn * -1.0 : pn;   // 回す軸の向きは前のフレームと揃える
        }
        app.voyPullW += std::max(-dt / 5.0, std::min(dt / 5.0, pw - app.voyPullW));
        app.voyPullStepDt = dt;
        if (pw <= 0 && app.voyPullW <= 0) app.voyPullW = 0, app.voyPullBody = -1;
    }
    app.target = app.voyCard >= 0 && app.voySteps[app.voyCard].body >= 0 ? app.voySteps[app.voyCard].body : app.voyProbe;
    PlaceVoyageCamera(app, app.voyAim);
    // 小惑星のそば: 小さくて普通の視野では点にしか見えないので、画面の 4 分の 1 ほどの大きさになるまでズームする
    app.eventZoom = false;
    if (app.voyCard >= 0) {
        const VoyageStep& st = app.voySteps[app.voyCard];
        if (st.body > B_PLUTO && (st.kind == VS_FLYBY || st.kind == VS_ARRIVE || st.kind == VS_SCENE) && app.B[st.body].d.kind != KIND_PROBE) {
            const Body& o = app.B[st.body];
            double d = Len(o.pos - app.B[app.voyProbe].pos);
            double ang = 2 * std::atan(std::max(o.d.radius, o.outer) / std::max(d, 1e-6)) / DEG;
            app.eventZoom = true;
            app.eventZoomFov = std::max(0.5, std::min(60.0, ang * 4));
        }
    }
}

// できごとの見出しと説明
static void VoyageCardText(const App& app, const VoyageStep& st, std::string* title, std::string* text) {
    char b[320];
    auto name = [&](int i) { return std::string(TR(app.B[i].d.jp, app.B[i].d.en)); };
    const BodyDef& pr = app.B[VoyageMainBody(app)].d;
    *text = "";
    switch (st.kind) {
        case VS_SCENE: {
            const VoyageScene& sc = VOYAGE_SCENES[st.count];
            *title = TR(sc.titleJp, sc.titleEn);
            *text = TR(sc.textJp, sc.textEn);
            break;
        }
        case VS_APOLLO: {
            const ApolloEvent& e = APOLLO_MISSIONS[app.apolloMission].events[st.count];
            *title = TR(e.jp, e.en);
            *text = TR(e.textJp, e.textEn);
            return;
        }
        case VS_LAUNCH:
            if (const VoyageLeg* l = FindVoyageLeg(pr, app.voyLeg)) {
                *title = TR(l->startTitleJp, l->startTitleEn);
                *text = TR(l->startTextJp, l->startTextEn);
                break;
            }
            if (const VoyageGoal* g = app.voyLeg <= 1 ? FindVoyageGoal(pr) : nullptr; g && g->startTitleJp) {
                *title = TR(g->startTitleJp, g->startTitleEn);
                *text = TR(g->startTextJp, g->startTextEn);
                break;
            }
            *title = T(UI_VOY_LAUNCH);
            snprintf(b, sizeof b, T(UI_VOY_LAUNCH_D), TR(pr.jp, pr.en));
            *text = b;
            if (double tl = ProbeLaunchT(pr); std::isfinite(tl) && st.t - tl > 1.0 / 1440) {   // 軌跡が打ち上げより後から始まる
                int m = (int)std::lround((st.t - tl) * 1440);
                char gap[64];
                if (m < 60) snprintf(gap, sizeof gap, T(UI_VOY_GAP_M), m);
                else if (m < 1440) snprintf(gap, sizeof gap, T(UI_VOY_GAP_HM), m / 60, m % 60);
                else snprintf(gap, sizeof gap, T(UI_VOY_GAP_DH), m / 1440, (m % 1440) / 60);
                snprintf(b, sizeof b, T(UI_VOY_LAUNCH_T), FmtMinute(tl).c_str(), gap);
                *text += b;
            }
            break;
        case VS_ESCAPE:
            *title = T(UI_VOY_ESCAPE);
            snprintf(b, sizeof b, T(UI_VOY_ESCAPE_D), FmtDist(st.dist).c_str(), st.vOut);
            *text = b;
            break;
        case VS_SWINGBY:
            snprintf(b, sizeof b, T(UI_VOY_SWINGBY), name(st.body).c_str());
            *title = b;
            snprintf(b, sizeof b, T(UI_VOY_SWINGBY_D), FmtDist(st.dist - app.B[st.body].d.radius).c_str(), st.vIn, st.vOut);
            *text = b;
            break;
        case VS_FLYBY:
            snprintf(b, sizeof b, T(app.B[st.body].d.comet ? UI_VOY_FLYBY_COMET : UI_VOY_FLYBY), name(st.body).c_str());
            *title = b;
            snprintf(b, sizeof b, T(UI_VOY_FLYBY_D), FmtDist(st.dist).c_str(), app.B[st.body].d.radius * 2);
            *text = b;
            break;
        case VS_TARGET_EARTH:
            snprintf(b, sizeof b, T(UI_VOY_TARGET_EARTH), name(st.body).c_str());
            *title = b;
            snprintf(b, sizeof b, T(UI_VOY_TARGET_EARTH_D), FmtDist(st.dist).c_str(), FmtDist(st.vIn).c_str());
            *text = b;
            break;
        case VS_NEAR:
            snprintf(b, sizeof b, T(UI_VOY_NEAR), name(st.body).c_str());
            *title = b;
            snprintf(b, sizeof b, T(UI_VOY_NEAR_D), FmtDist(st.dist).c_str());
            *text = b;
            break;
        default: {
            const VoyageGoal* g = app.voyLeg <= 1 ? FindVoyageGoal(pr) : nullptr;
            if (const VoyageLeg* l = FindVoyageLeg(pr, app.voyLeg)) {
                *title = TR(l->endTitleJp, l->endTitleEn);
                *text = TR(l->endTextJp, l->endTextEn);
            } else if (g) {
                *title = TR(g->titleJp, g->titleEn);
                *text = TR(g->textJp, g->textEn);
            } else {
                UiId id = st.evKind == EV_IMPACT ? UI_VOY_IMPACT : st.evKind == EV_FLYBY ? UI_VOY_REACHED : UI_VOY_ARRIVED;
                snprintf(b, sizeof b, T(id), name(st.body).c_str());
                *title = b;
                for (const TourStop& ts : TOUR)
                    if (ts.page == 2 && std::strcmp(ts.who, pr.en) == 0 && ts.body && std::strcmp(ts.body, app.B[st.body].d.en) == 0 &&
                        ts.kind == st.evKind)
                        *text = TR(ts.jp, ts.en);
                for (const auto& a : VOYAGE_ARRIVAL_TEXT)
                    if (text->empty() && std::strcmp(a.probe, pr.en) == 0) *text = TR(a.jp, a.en);
            }
            const VoyageLeg* lg = FindVoyageLeg(pr, app.voyLeg);
            if (lg && lg->end) break;   // 運用の終わりなどの区間には、出発からの年数と飛んだ距離を付けない
            if (g && g->startTitleJp) break;   // 地球を出発しない旅も（打ち上げからの飛行距離が分からない）
            // 月への旅も（年は 0.1 に満たず、太陽に対する飛行距離はほとんど地球の公転の分）
            if (st.body == B_MOON) break;
            double launch = VoyageLaunchT(app, VoyageMainBody(app));
            if (!std::isfinite(launch)) break;
            if (st.t - launch < 1) {   // 1 日に満たない旅（ボストーク 1 号）: 分と、地球を回った距離で
                double km = 0;
                V3 prev;
                for (int k = 0; k <= 400; k++) {
                    const double t = launch + (st.t - launch) * k / 400;
                    const V3 p = PosAt(app.B, VoyageMainBody(app), t) - PosAt(app.B, B_EARTH, t);
                    if (k) km += Len(p - prev);
                    prev = p;
                }
                snprintf(b, sizeof b, T(UI_VOY_SUMMARY_ORBIT), (int)std::lround((st.t - launch) * 1440), Grouped(std::round(km / 100) * 100, 0).c_str());
                *text += (text->empty() ? "" : "\n") + std::string(b);
                break;
            }
            double years = (st.t - launch) / 365.25;   // 延長ミッションの区間も、打ち上げから（スイングバイ・飛行距離も）
            snprintf(b, sizeof b, T(UI_VOY_SUMMARY), years, st.count, app.voyLength / AU_KM);
            *text += (text->empty() ? "" : "\n") + std::string(b);
            break;
        }
    }
    if (st.kind != VS_LAUNCH && st.t > NowDaysSinceJ2000()) *title += T(UI_VOY_PLANNED);   // まだ起きていない（予定の軌道）
}

static std::vector<std::string> SplitLines(const std::string& s) {
    std::vector<std::string> lines;
    for (size_t a = 0; a <= s.size() && !s.empty();) {
        size_t e = std::min(s.find('\n', a), s.size());
        lines.push_back(s.substr(a, e - a));
        a = e + 1;
    }
    return lines;
}

// 時間の速さの表示（x1 / 1 秒あたり何日）
static std::string VoyageRateText(const App& app) {
    if (app.paused) return T(UI_PAUSED);
    if (app.voyRate < 1.5) return std::string("x1 (") + T(UI_REALTIME) + ")";
    char b[64];
    if (app.voyRate < 600) snprintf(b, sizeof b, "x%.0f", app.voyRate);
    else if (app.voyRate < 3600) snprintf(b, sizeof b, T(UI_VOY_RATE_MIN), app.voyRate / 60);
    else if (app.voyRate < 86400) snprintf(b, sizeof b, T(UI_VOY_RATE_H), app.voyRate / 3600);
    else snprintf(b, sizeof b, T(UI_VOY_RATE_D), app.voyRate / 86400);
    return b;
}

// 右上の小さな全体図: 太陽系を真上から見て（右が春分点の方向）、全行程が収まる縮尺で、惑星の軌道と位置、
// 探査機の通ってきた道（明るく）とこれから通る道（暗く）、場面の場所、今の位置を描く
static Rectangle VoyageMapRect(const Cam& c) {
    float s = std::max(130.0f, std::min(230.0f, std::min(c.W * 0.2f, c.H * 0.34f)));
    return {c.W - s - 16, c.W < 700 ? 92.0f : 12.0f, s, s};
}

// 天体の近くの拡大図に切り替える場面（太陽と、天体のない場面は除く）。場面の前後 span 日の間
static int VoyageLocalStep(const App& app) {
    for (size_t k = 0; k < app.voySteps.size(); k++) {
        const VoyageStep& st = app.voySteps[k];
        if ((st.mapBody >= 0 ? st.mapBody : st.body) <= B_SUN || !app.voyLocal[k].ready) continue;
        if (std::fabs(app.tDays - st.t) < app.voyLocal[k].span) return (int)k;
    }
    return -1;
}

// 場面 k の拡大図の道を求める: 最接近の距離の数倍まで離れる時間の範囲で、探査機と天体の位置。
// 全体図と同じく太陽に対して止まった見方で描くので、天体も図の中を動き、探査機の進む向きは全体図と同じになる
static void PrepareVoyageLocal(App& app, int k) {
    App::VoyLocal& L = app.voyLocal[k];
    if (L.ready) return;
    L.ready = true;
    const VoyageStep& st = app.voySteps[k];
    int body = st.mapBody >= 0 ? st.mapBody : st.body, o = VoyageOrigin(app);
    if (body <= B_SUN) return;
    std::vector<Body> B = app.B;
    for (Body& b : B) b.orbit.clear();
    auto relAt = [&](double t) {
        UpdateBodies(B, t);
        return B[VoyageFocusAt(app, t)].pos - B[body].pos;
    };
    // 最接近の距離の 4 倍（地球の出発・脱出は重力圏の半径まで）離れるまでの時間を、前後それぞれ探す
    double d0 = std::max(Len(relAt(st.t)), app.B[body].d.radius * 2);
    double reach = st.kind == VS_LAUNCH || st.kind == VS_ESCAPE ? app.B[B_EARTH].soi * 1.3 : d0 * 4;
    double t0 = app.voySteps.front().t, t1 = app.voySteps.back().t;
    auto edge = [&](double dir) {
        double h = 1.0 / 1440, hmax = VoyageGeo(app) ? 2.0 / 24 : 60.0;   // 1 分から倍々に（地球と月のまわりは前後 2 時間まで）
        while (h < hmax && Len(relAt(std::max(t0, std::min(t1, st.t + dir * h)))) < reach) h *= 2;
        return std::min(h, hmax);
    };
    double before = std::min(edge(-1), st.t - t0), after = std::min(edge(1), t1 - st.t);
    if (st.kind == VS_LAUNCH) before = 0;
    L.span = std::max(before, after);
    relAt(st.t);
    L.center = B[body].pos - B[o].pos;
    // 月を回るアポロ（と月へ行く探査機）は、月も動くと周回の輪がずれて重なり螺旋のようになるので、月から見た道にする
    L.follow = VoyageGeo(app) && body == B_MOON;
    const int N = 400;
    for (int j = 0; j <= N; j++) {
        double t = st.t - before + (before + after) * j / N;
        relAt(t);
        V3 c = L.follow ? B[body].pos - B[o].pos : L.center;
        L.t.push_back(t);
        L.rel.push_back(B[VoyageFocusAt(app, t)].pos - B[o].pos - c);
        L.body.push_back(B[body].pos - B[o].pos - c);
    }
}

// 色の透明度に掛ける（右上の図の切り替えのフェード）
static Color Alpha(Color c, float a) {
    c.a = (unsigned char)(c.a * std::max(0.0f, std::min(1.0f, a)));
    return c;
}

// 天体の近くの拡大図（場面 ls の天体のあたりを、全体図と同じ向き・同じ見方で拡大）。fa は透明度
static void DrawVoyageMapLocal(const App& app, Rectangle r, int ls, float fa) {
    const App::VoyLocal& L = app.voyLocal[ls];
    const VoyageStep& st = app.voySteps[ls];
    const Body& o = app.B[st.mapBody >= 0 ? st.mapBody : st.body];
    // 探査機と天体の道がちょうど収まる正方形を、図の中心に置く
    double x0 = -o.d.radius, x1 = o.d.radius, z0 = -o.d.radius, z1 = o.d.radius;
    for (const std::vector<V3>* v : {&L.rel, &L.body})
        for (const V3& p : *v) {
            x0 = std::min(x0, p.x), x1 = std::max(x1, p.x);
            z0 = std::min(z0, p.z), z1 = std::max(z1, p.z);
        }
    double range = std::max(x1 - x0, z1 - z0) * 0.5 * 1.08, mx = (x0 + x1) * 0.5, mz = (z0 + z1) * 0.5;
    float cx = r.x + r.width * 0.5f, cy = r.y + r.height * 0.5f + 6, R = r.width * 0.5f - 10;
    double k = R / range;
    auto proj = [&](V3 p) { return Vector2{(float)(cx + (p.x - mx) * k), (float)(cy + (p.z - mz) * k)}; };
    Rectangle in = {r.x + 2, r.y + 2, r.width - 4, r.height - 4};
    const V3 sun = L.follow ? o.pos - L.center : app.B[VoyageOrigin(app)].pos;   // 天体から見た道では、今の天体が中心
    // 天体の通る道（細く）と、今の天体
    Color oc = BodyColor(o, 0.9f);
    Color ol = oc;
    ol.a = 90;
    for (size_t j = 1; j < L.body.size(); j++) {
        Vector2 a = proj(L.body[j - 1]), b = proj(L.body[j]);
        if (CheckCollisionPointRec(a, in) && CheckCollisionPointRec(b, in)) DrawLineEx(a, b, 1.0f, Alpha(ol, fa));
    }
    Vector2 oc2 = proj(o.pos - sun - L.center);
    // 天体の点の大きさは、天体から見た道が収まる縮尺での大きさ（実際の縮尺では小さすぎて見えないので）
    double near = o.d.radius * 1.5;
    for (size_t j = 0; j < L.rel.size(); j++) {
        V3 d = L.rel[j] - L.body[j];
        near = std::max(near, std::sqrt(d.x * d.x + d.z * d.z));
    }
    if (CheckCollisionPointRec(oc2, in)) DrawCircleV(oc2, std::max(2.5f, (float)(o.d.radius * R / (near * 1.08))), Alpha(oc, fa));
    for (size_t j = 1; j < L.rel.size(); j++) {
        Vector2 a = proj(L.rel[j - 1]), b = proj(L.rel[j]);
        if (!CheckCollisionPointRec(a, in) || !CheckCollisionPointRec(b, in)) continue;
        bool past = L.t[j] <= app.tDays;
        DrawLineEx(a, b, past ? 1.8f : 1.0f, past ? Alpha({255, 196, 120, 230}, fa) : Alpha({255, 196, 120, 70}, fa));
    }
    Vector2 me = proj(app.B[app.voyProbe].pos - sun - L.center);
    if (CheckCollisionPointRec(me, in)) {
        DrawCircleV(me, 3.0f, Alpha({120, 255, 170, 255}, fa));
        DrawCircleLinesV(me, 4.0f + 2.0f * (float)std::fabs(std::sin(GetTime() * 3)), Alpha({120, 255, 170, 220}, fa));
    }
    char b[96];
    snprintf(b, sizeof b, T(L.follow ? UI_VOY_MAP_FROM : UI_VOY_MAP_NEAR), TR(o.d.jp, o.d.en));
    Txt(b, r.x + 8, r.y + 5, 13, Alpha({170, 200, 230, 255}, fa));
    double unit = std::pow(10.0, std::floor(std::log10(range * 0.6)));
    float bw = (float)(unit * k);
    DrawLineEx({r.x + 10, r.y + r.height - 10}, {r.x + 10 + bw, r.y + r.height - 10}, 1.5f, Alpha({170, 200, 230, 220}, fa));
    Txt(FmtDist(unit).c_str(), r.x + 14 + bw, r.y + r.height - 18, 12, Alpha({170, 200, 230, 220}, fa));
}

// 全行程の全体図。fa は透明度
static void DrawVoyageMapWhole(const App& app, Rectangle r, float fa) {
    double range = 0;
    for (const V3& p : app.voyTrack) range = std::max(range, std::sqrt(p.x * p.x + p.z * p.z));
    bool geo = VoyageGeo(app);
    range = std::max(range * 1.08, geo ? 20000.0 : 0.05 * AU_KM);
    float cx = r.x + r.width * 0.5f, cy = r.y + r.height * 0.5f + 6, R = r.width * 0.5f - 10;
    double k = R / range;
    auto proj = [&](V3 p) { return Vector2{(float)(cx + p.x * k), (float)(cy + p.z * k)}; };
    // 枠の外にはみ出す線や点は描かない（切り抜きは HUD の拡大と座標が合わないので使わない）
    Rectangle in = {r.x + 2, r.y + 2, r.width - 4, r.height - 4};
    auto line = [&](Vector2 a, Vector2 b, float w, Color col) {
        if (CheckCollisionPointRec(a, in) && CheckCollisionPointRec(b, in)) DrawLineEx(a, b, w, col);
    };
    auto dot = [&](Vector2 a, float rad, Color col) {
        if (CheckCollisionPointRec(a, in)) DrawCircleV(a, rad, col);
    };
    const V3 sun = app.B[VoyageOrigin(app)].pos;
    if (geo) {   // 地球中心: 月の通る道（細く）と今の月、中心の地球
        const Body& moon = app.B[B_MOON];
        Color col = BodyColor(moon, 0.8f);
        col.a = 90;
        for (size_t j = 1; j < app.voyMoonTrack.size(); j++) line(proj(app.voyMoonTrack[j - 1]), proj(app.voyMoonTrack[j]), 1.0f, Alpha(col, fa));
        col.a = 230;
        dot(proj(moon.pos - sun), 3.0f, Alpha(col, fa));
    }
    // 惑星の軌道と今の位置（全体図の外まで広がる軌道も、図の中の部分は描く）
    for (int i = 1; i <= B_PLUTO && !geo; i++) {
        const Body& b = app.B[i];
        if (b.orbit.size() < 2 || b.d.a_au * AU_KM * (1 - 0.25) > range * 1.5) continue;
        Color col = BodyColor(b, 0.8f);
        col.a = 90;
        Vector2 prev = proj(b.orbit[0]);
        for (size_t j = 1; j < b.orbit.size(); j++) {
            Vector2 q = proj(b.orbit[j]);
            line(prev, q, 1.0f, Alpha(col, fa));
            prev = q;
        }
        col.a = 230;
        dot(proj(b.pos - sun), 2.5f, Alpha(col, fa));
    }
    DrawCircleV({cx, cy}, 3.5f, geo ? Alpha(BodyColor(app.B[B_EARTH], 1.0f), fa) : Alpha({255, 220, 120, 255}, fa));
    // 探査機の道
    size_t now = 0;
    while (now + 1 < app.voyTrackT.size() && app.voyTrackT[now + 1] <= app.tDays) now++;
    for (size_t j = 1; j < app.voyTrack.size(); j++) {
        bool past = j <= now;
        line(proj(app.voyTrack[j - 1]), proj(app.voyTrack[j]), past ? 1.8f : 1.0f,
                   past ? Alpha({255, 196, 120, 230}, fa) : Alpha({255, 196, 120, 70}, fa));
    }
    // 場面の場所（済んだものは白、これからのものは灰色。知らせを出している場面は黄色）
    for (size_t j = 0; j < app.voyStepPos.size(); j++) {
        bool done = app.voySteps[j].t <= app.tDays;
        Color col = (int)j == app.voyCard ? Color{255, 220, 80, 255} : done ? Color{230, 235, 245, 220} : Color{130, 140, 160, 200};
        dot(proj(app.voyStepPos[j]), (int)j == app.voyCard ? 3.5f : 2.2f, Alpha(col, fa));
    }
    // 今の位置（点滅する輪）
    Vector2 me = proj(app.B[app.voyProbe].pos - sun);
    float pulse = 4.0f + 2.0f * (float)std::fabs(std::sin(GetTime() * 3));
    dot(me, 3.0f, Alpha({120, 255, 170, 255}, fa));
    if (CheckCollisionPointRec(me, in)) DrawCircleLinesV(me, pulse, Alpha({120, 255, 170, 220}, fa));
    // 見出しと縮尺（1 / 10 AU の棒）
    Txt(T(UI_VOY_MAP), r.x + 8, r.y + 5, 13, Alpha({170, 200, 230, 255}, fa));
    double unit = range > 8 * AU_KM ? 10 * AU_KM : range > 0.8 * AU_KM ? AU_KM : 0.1 * AU_KM;
    float bw = (float)(unit * k);
    char b[32];
    snprintf(b, sizeof b, "%g AU", unit / AU_KM);
    if (geo) {   // 地球と月のまわりは km で
        unit = std::pow(10.0, std::floor(std::log10(range * 0.6)));
        bw = (float)(unit * k);
        snprintf(b, sizeof b, "%s", FmtDist(unit).c_str());
    }
    DrawLineEx({r.x + 10, r.y + r.height - 10}, {r.x + 10 + bw, r.y + r.height - 10}, 1.5f, Alpha({170, 200, 230, 220}, fa));
    Txt(b, r.x + 14 + bw, r.y + r.height - 18, 12, Alpha({170, 200, 230, 220}, fa));
}

// 右上の小さな図。全体図と拡大図が切り替わる時は 0.6 秒かけて重ねて入れ替える
static void DrawVoyageMap(const App& app) {
    if (!app.voyMap || app.voyTrack.empty() || app.B[app.voyProbe].d.OwnPath()) return;   // 2 分の飛行は全体図に表せない
    Rectangle r = VoyageMapRect(app.cam);
    DrawRectangleRounded(r, 0.04f, 6, {3, 7, 13, 135});
    // 表示中の図（-1: 全体図, 0 以上: その場面の拡大図）と、フェードで消えていく図。旅が変わったら最初から
    static int shown = -2, fading = -2, key = -1;
    static double fadeStart = -1e9;
    int mode = VoyageLocalStep(app);
    int k = VoyageMainBody(app) * 16 + app.voyLeg;
    if (key != k || shown == -2) {
        key = k;
        shown = fading = mode;
        fadeStart = -1e9;
    }
    if (mode != shown) {
        fading = shown;
        shown = mode;
        fadeStart = GetTime();
    }
    float f = (float)std::min(1.0, (GetTime() - fadeStart) / 0.6);
    f = f * f * (3 - 2 * f);
    auto draw = [&](int m, float a) {
        if (m >= 0 && m < (int)app.voySteps.size()) DrawVoyageMapLocal(app, r, m, a);
        else DrawVoyageMapWhole(app, r, a);
    };
    if (f < 1) draw(fading, 1 - f);
    draw(shown, f < 1 ? f : 1.0f);
}

// 巡航中のひとこと（できごとの知らせと同じ左下に）。1 つを VOY_TIP_SEC 秒ずつ順に出し、知らせの間は消える。
// 止めている間は進めない。知らせで途中までしか出せなかったひとことは、次の巡航でもう一度出す
static const double VOY_TIP_SEC = 14.0;
// 幅に収まらない行を折り返す（英語は空白で、日本語は句読点の後を優先して文字の間で）
static std::vector<std::string> WrapLine(const std::string& s, float size, float maxw) {
    std::vector<std::string> out;
    size_t start = 0;
    while (start < s.size()) {
        if (TxtW(s.substr(start).c_str(), size) <= maxw) {
            out.push_back(s.substr(start));
            break;
        }
        size_t fit = start, brk = 0, i = start;
        while (i < s.size()) {
            size_t n = i + 1;
            while (n < s.size() && (s[n] & 0xC0) == 0x80) n++;
            if (TxtW(s.substr(start, n - start).c_str(), size) > maxw) break;
            if (s[i] == ' ' && !g_jp) brk = i;
            else if (s.compare(i, 3, "、") == 0 || s.compare(i, 3, "。") == 0) brk = n;
            fit = i = n;
        }
        size_t end = brk > start ? brk : fit;
        // 日本語の「2014 年 1 月」のような数字と単位の間では切らない
        auto ascii = [&](size_t k) { return k < s.size() && (unsigned char)s[k] < 0x80; };
        if (g_jp && brk <= start)
            while (end > start + 1 && (ascii(end) || ascii(end - 1)))
                do end--; while (end > start && (s[end] & 0xC0) == 0x80);
        if (end <= start) end = std::max(fit, start + 1);
        out.push_back(s.substr(start, end - start));
        start = end;
        while (start < s.size() && s[start] == ' ') start++;
    }
    return out;
}

static void DrawVoyageTip(const App& app, bool want, float w) {
    std::vector<const VoyageTip*> tips;
    const BodyDef& pr = app.B[VoyageMainBody(app)].d;
    for (const VoyageTip& t : VOYAGE_TIPS)
        if (t.leg == app.voyLeg && std::strcmp(t.probe, pr.en) == 0) tips.push_back(&t);
    static int key = -1, idx = 0;
    static double shown = 0;
    static float vis = 0;
    int k = VoyageMainBody(app) * 16 + app.voyLeg;
    if (key != k) {
        key = k;
        idx = 0;
        shown = 0;
        vis = 0;
    }
    if (tips.empty()) return;
    float dt = GetFrameTime();
    if (want && !app.paused) shown += dt;
    if (!want && shown > VOY_TIP_SEC * 0.5) {   // ほぼ読めたものは済んだことにする
        idx++;
        shown = 0;
    }
    if (shown >= VOY_TIP_SEC) {
        idx++;
        shown = 0;
    }
    vis = want ? std::min(1.0f, vis + dt * 3) : std::max(0.0f, vis - dt * 5);
    if (vis <= 0) return;
    // 1 つずつの入れ替わりもフェードで
    float a = vis * (float)std::max(0.0, std::min(1.0, std::min(shown / 0.5, (VOY_TIP_SEC - shown) / 0.5)));
    if (!want) a = vis;
    const VoyageTip& t = *tips[idx % tips.size()];
    // 狭い画面（スマホのブラウザなど）で収まらない時は、改行をつないで枠の幅で折り返し直す
    std::vector<std::string> lines = SplitLines(TR(t.jp, t.en));
    const float tfs = 18.0f;
    bool fits = true;
    for (const std::string& l : lines) fits = fits && TxtW(l.c_str(), tfs) <= w - 36;
    if (!fits) {
        std::string all;
        for (const std::string& l : lines) all += (all.empty() || g_jp ? "" : " ") + l;
        lines = WrapLine(all, tfs, w - 36);
    }
    const Cam& c = app.cam;
    char b[96];
    snprintf(b, sizeof b, T(UI_VOY_TIP), TR(pr.jp, pr.en), idx % (int)tips.size() + 1, (int)tips.size());
    float x = VoyageTimelineRect(c).x - 4, y = VoyageTimelineRect(c).y - 14 - lines.size() * 25.0f;
    Txt(b, x, y - 24, 15, Alpha(HUD_SUB, a));
    for (size_t i = 0; i < lines.size(); i++) Txt(lines[i].c_str(), x, y + i * 25.0f, 18, Alpha(HUD_INK, a));
}

static void DrawVoyageHud(const App& app) {
    const Cam& c = app.cam;
    const Body& p = app.B[app.voyProbe];
    char b[320];
    int nextIdx = -1;
    for (size_t k = 0; k < app.voySteps.size(); k++)
        if (app.voySteps[k].t > app.tDays) { nextIdx = (int)k; break; }
    const Rectangle tl = VoyageTimelineRect(c);
    const float hx = tl.x - 4;
    float x = hx, y = 20;
    Txt(VoyageName(app, VoyageMainBody(app), app.voyLeg).c_str(), x, y - 4, 27, HUD_INK); y += 30;
    // 打ち上げからの経過（延長ミッションなどの 2 番目からの区間も、軌跡の始まりの打ち上げから。軌跡が途中から始まる旅は
    // 打ち上げの時刻から）
    double launch = app.apolloMission < 0 ? VoyageLaunchT(app, VoyageMainBody(app)) : NAN;
    if (!std::isfinite(launch)) launch = app.voySteps.front().t;
    double elapsed = std::max(0.0, app.tDays - launch);
    Txt(FmtDate(app.tDays).c_str(), x, y, 17, HUD_SUB); y += 23;
    if (app.apolloMission >= 0) {   // 打ち上げからの経過時間（時:分:秒）
        double get = (app.tDays - ApolloLaunch(APOLLO_MISSIONS[app.apolloMission])) * 86400;
        int gs = (int)std::floor(std::fabs(get));
        snprintf(b, sizeof b, T(UI_APOLLO_GET), get < 0 ? "-" : "", gs / 3600, gs / 60 % 60, gs % 60, TR(p.d.jp, p.d.en));
    } else {
        int ey = (int)(elapsed / 365.25);
        const int es = (int)std::floor(std::fabs(app.tDays - launch) * 86400 + 0.5);
        if (p.d.philae || p.d.h2cap) snprintf(b, sizeof b, T(UI_VOY_SINCE_RELEASE), std::max(0, es) / 3600, std::max(0, es) / 60 % 60, std::max(0, es) % 60);
        else if (p.d.luno) snprintf(b, sizeof b, T(app.tDays < launch ? UI_VOY_TO_DRIVE : UI_VOY_SINCE_DRIVE), es / 60, es % 60);
        else if (p.d.heli) snprintf(b, sizeof b, T(app.tDays < launch ? UI_VOY_TO_LIFTOFF : UI_VOY_SINCE_LIFTOFF), es / 60, es % 60);
        else if (!app.voySteps.empty() && app.voySteps.back().t - launch < 1) snprintf(b, sizeof b, T(app.tDays < launch ? UI_VOY_TO_LAUNCH : UI_VOY_ELAPSED_MIN), es / 60, es % 60);
        else snprintf(b, sizeof b, T(UI_VOY_ELAPSED), ey, (int)(elapsed - ey * 365.25));
    }
    Txt(b, x, y, 17, HUD_SUB);
    std::string rate = VoyageRateText(app);
    static const UiId SPEED[3] = {UI_VOY_SPEED_SLOW, UI_VOY_SPEED_NORMAL, UI_VOY_SPEED_FAST};
    Txt((rate + "   " + T(SPEED[app.voySpeed])).c_str(), hx, tl.y + 22, 17, app.paused ? Color{255, 160, 80, 255} : app.voyRate < 1.5 ? HUD_GO : HUD_TGT);
    if (nextIdx >= 0) {
        std::string t, d;
        VoyageCardText(app, app.voySteps[nextIdx], &t, &d);
        double left = app.voySteps[nextIdx].t - app.tDays;
        std::string when = left > 1 ? std::to_string((int)left) + T(UI_VOY_DAYS) : FmtDuration(left * 86400);
        snprintf(b, sizeof b, T(UI_VOY_NEXT), t.c_str(), when.c_str());
        float rs = std::min(17.0f, std::max(10.0f, 17 * c.W * 0.6f / TxtW(b, 17)));
        Txt(b, tl.x + tl.width + 4 - TxtW(b, rs), tl.y + 22, rs, HUD_INK);
    }

    g_shadeOn = false;   // 全体図は自分の地がある
    DrawVoyageMap(app);
    g_shadeOn = true;

    // できごとの知らせ（右下の空いた所まで使えるよう、左下に）
    bool showCard = app.voyCard >= 0;
    if (showCard) {
        const VoyageStep& st = app.voySteps[app.voyCard];
        std::string title, text;
        VoyageCardText(app, st, &title, &text);
        std::vector<std::string> lines = SplitLines(text);
        // 幅に収まらない行は折り返す
        std::vector<std::string> wr;
        for (const std::string& l : lines)
            for (const std::string& q : WrapLine(l, 18, tl.width)) wr.push_back(q);
        float ty = tl.y - 14 - wr.size() * 25.0f;
        snprintf(b, sizeof b, T(UI_VOY_STEP), app.voyCard + 1, (int)app.voySteps.size());
        Txt((std::string(b) + "   " + FmtMinute(st.t) + " UTC").c_str(), hx, ty - 57, 15, HUD_SUB);
        Txt(title.c_str(), hx, ty - 36, 25, HUD_TGT);
        for (size_t i = 0; i < wr.size(); i++) Txt(wr[i].c_str(), hx, ty + i * 25.0f, 18, HUD_INK);
    }
    DrawVoyageTip(app, !showCard && !app.voyDone, std::min(c.W - 24, 880.0f));
    DrawVoyageTimeline(app);
    const char* keys = T(app.voyDone ? UI_VOY_KEYS_DONE : UI_VOY_KEYS);
    {   // 旅の始めの 12 秒と、終わった後、詳細表示の時だけ
        static int key = -1;
        static double since = 0;
        int k = VoyageMainBody(app) * 16 + app.voyLeg;
        if (key != k) { key = k; since = GetTime(); }
        float al = HudDetail() || app.voyDone ? 1.0f : (float)std::max(0.0, std::min(1.0, 12 - (GetTime() - since)));
        float ks = std::min(14.0f, 14.0f * tl.width / TxtW(keys, 14));
        if (al > 0 && !app.touchUI && c.W >= 700) Txt(keys, (c.W - TxtW(keys, ks)) / 2, c.H - 17, ks, Alpha(HUD_SUB, al));
    }
#if defined(__EMSCRIPTEN__)
    if (int pend = DeferredAssetsPending(); pend > 0) {
        snprintf(b, sizeof b, T(UI_LOADING), pend);
        Txt(b, 14, c.H - 70, 14, {255, 210, 120, 230});
    }
#endif
}

// 旅の間のキー入力。自機の操縦は受け付けない
static void HandleVoyageInput(App& app, bool next, bool prev, bool quit) {
    if (quit) { StopVoyage(app); return; }
    if (next) {
        if (app.voyDone) StopVoyage(app);
        else VoyageSkip(app, 1);
    }
    if (prev) VoyageSkip(app, -1);
}
