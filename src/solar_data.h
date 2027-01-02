// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 太陽系天体データ（実寸）
//  - 半径: km（赤道半径）、扁平率
//  - 惑星軌道: JPL "Approximate Positions of the Planets" J2000 平均軌道要素
//  - 衛星軌道: 月は簡易月位置公式、ほかは JPL の平均軌道要素（J2000）による円軌道近似
//  - 自転軸: IAU 自転軸の赤経・赤緯
#pragma once
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

#include "nearby_stars.h"

enum BodyKind { KIND_STAR = 0, KIND_ROCKY = 1, KIND_GAS = 2, KIND_EARTH = 3, KIND_PROBE = 4 };

struct Col3 { float r, g, b; };

// 表面模様の種類（シェーダの detail.x。天体ごとの特徴的な地形・模様を描き分ける）
enum SurfaceStyle {
    S_GENERIC = 0, S_MOON, S_MERCURY, S_MARS, S_IO, S_EUROPA, S_GANYMEDE, S_CALLISTO, S_ICY, S_IAPETUS,
    S_PLUTO, S_ENCELADUS, S_TRITON, S_MOON_TEX, S_MAPPED,
    S_JUPITER = 20, S_SATURN, S_URANUS, S_NEPTUNE, S_VENUS, S_TITAN,
    S_EARTH = 30, S_EARTH_TEX = 31, S_SUN = 40
};

struct BodyDef {
    const char* jp;
    const char* en;
    int parent;          // -1: 太陽（原点固定）
    double radius;       // 赤道半径 km
    double flattening;   // 扁平率
    double mass;         // kg

    // 惑星 (parent == 0): J2000 軌道要素
    double a_au = 0, e = 0, inc = 0, L0 = 0, varpi = 0, node = 0;
    // 上の要素の 1 世紀あたりの変化（JPL "Approximate Positions of the Planets" 表 1）
    double da = 0, de = 0, dinc = 0, dL = 0, dvarpi = 0, dnode = 0;
    double dL2 = 0, dL3 = 0;   // 平均経度の T²・T³ の項 deg（T: J2000 からの世紀。冥王星の、海王星との共鳴による動き）
    // 上の変化率で要素を進める範囲（J2000 からの世紀）。外では端の要素のまま（平均経度は進める）。小惑星・彗星は合わせた年の範囲
    // （変化率は短い年の範囲で合わせた値で、何百年も延ばすと離心率が 1 を超えたり負になったりして位置が求まらなくなる）
    double elemT0 = -1e9, elemT1 = 1e9;

    // 衛星: 円軌道
    double moonA = 0;       // 軌道長半径 km
    double moonPeriod = 0;  // 公転周期 日
    double moonIncl = 0;    // 傾斜角 deg（eclipticRef なら黄道面基準、それ以外は母天体赤道面基準）
    double moonNode = 0, moonPhase = 0;
    double moonPeriod2 = 0, moonChangeT = 0;  // 公転周期がこの時刻（J2000 からの日数）から moonPeriod2 に変わる（ディモルフォス）
    double moonA2 = 0;                        // その時刻からの軌道長半径 km（0: 変わらない）
    double moonPhaseJump = 0;                 // その時刻からの公転の位置（平均の角度）の差 deg
    double moonAt[3] = {0, 0, 0};             // その時刻の、母天体からの位置（ICRF 赤道座標 km）。公転の位置をこれに合わせる
    bool orbitPole = false;                   // 軌道面の極を framePoleRA・framePoleDec で与える（ディモルフォス）
    bool eclipticRef = false;
    // JPL の軌道面を使う衛星: 基準面の極（NaN なら母天体の赤道面）。moonNode は基準面が ICRF 赤道と交わる
    // 昇交点から測った昇交点経度、moonPhase は J2000 での面内の角度、lib は平均の緯度引数の周期的な揺れ 2 つ（周期 日、
    // sin と cos の振幅 deg。周期 0 は無し）
    bool jpl = false;
    double framePoleRA = 0, framePoleDec = 0;
    double libP[2] = {0, 0}, libA[2] = {0, 0}, libB[2] = {0, 0};
    // JPL の軌道面の衛星（tools/fit_moon_orbits.py で Horizons に合わせた値）: 公転の加速 deg/日²（フォボス）、離心率、
    // J2000 での近点引数 deg（昇交点から）、近点引数と昇交点経度の動き deg/日（歳差）
    double moonAcc = 0, moonE = 0, moonW0 = 0, moonDw = 0, moonDnode = 0;

    bool inheritPole = false;  // 母天体の自転軸を使う
    double poleRA = 0, poleDec = 90;
    double rotPeriod = 1;      // 自転周期 日（負: 逆行、0: 公転と同期）
    double spin0 = 0;          // J2000 での自転角 deg（地球は実際の地図の向きに合わせる）
    double w0 = NAN;           // IAU の本初子午線の角度 W（J2000）deg。あれば地図の経度 0° を実際の向きに合わせる

    int kind = KIND_ROCKY;
    Col3 c1{1, 1, 1}, c2{0.5f, 0.5f, 0.5f}, atm{0, 0, 0};
    float bands = 0;
    float atmStrength = 0;
    bool rings = false;
    bool comet = false;        // 太陽に近づくとコマと尾が出る
    bool halley = false;       // ハレー彗星: 1986 年の近日点より前は回帰ごとの軌道（HALLEY_APPS）を使う
    float cometScale = 1;      // 彗星: コマと尾の大きさ・活動を始める距離の倍率（ハレー彗星 = 1）
    int probe = -1;            // 探査機: assets/probes.bin の番号（位置は記録された軌跡から求める）
    int track = -1;            // 探査機ではない天体の軌跡（assets/probes.bin の番号）。その期間は軌道要素の代わりに使う
    bool probeCoast = false;   // 探査機: データの終わりより後も等速直線運動で外へ進む（太陽系を脱出する機体）
    int probeModel = 0;        // 探査機: 機体の形（src/ship_model.h の ProbeModel）
    bool probeEnd = false;     // 探査機: データの終わりが運用終了（天体への突入・着地）
    bool probeLanded = false;  // 探査機: データの終わりで小天体に降りて、その後も地表に残っている（ロゼッタ・NEAR シューメーカー）
    bool probeOrbits = false;  // 探査機: データの終わりの後も、最後の天体を最後の軌道のまま回り続ける（ドーン・マンガルヤーン・あかつき・ユリシーズなど。2 体の軌道で延ばした推定）
    const char* apolloTrack = nullptr;   // アポロ計画の宇宙船: assets/apollo.bin の "飛行/機体"（"Apollo 11/Columbia"）
    int apollo = -1;           // その軌跡の番号（起動時に名前で結び付ける）
    int lander = -1;           // 着陸機: 降りる天体に対する道（src/app/bodies.h の LANDERS、表は assets/landers.bin）をたどる
    // 地球を回る人工衛星（ISS・ハッブル・天宮）: 平均軌道要素 TLE（tleN > 0 の時に使う）。地球中心・J2000 赤道座標とみなす
    bool heli = false;   // インジェニュイティ（動きは ingenuity.h）
    bool philae = false; // フィラエ（動きは philae.h）
    bool h2cap = false;  // はやぶさ2 の再突入カプセル（動きは hayabusa2_capsule.h）
    bool luno = false;   // ルノホート 1 号（動きは lunokhod.h）
    bool OwnPath() const { return luno || heli || philae || h2cap; }   // 探査機の軌跡のデータではなく、自分の式で動く小さな機体
    bool spinTable = false;   // 自転の速さが変わる（チュリュモフ・ゲラシメンコ彗星。philae.h の表）
    double tleEpoch = 0, tleN = 0, tleNdot = 0;   // 元期（J2000 からの日数）, 平均運動 周/日, その変化の半分 周/日²
    double tleE = 0, tleI = 0, tleNode = 0, tleArgp = 0, tleM = 0;   // 離心率, deg
    double launch = -1e9;      // 打ち上げ（J2000 からの日数）。これより前は表示しない
    int star = -1;             // 太陽系の外の恒星: NEARBY_STARS の番号（位置は固有運動と連星の軌道から求める）
    int vsop = -1;             // 惑星: VSOP87 の級数の番号（src/vsop87_data.h。位置は軌道要素ではなく級数で求める。水星〜火星は Horizons との差を足す）
    int exo = -1;              // 太陽系の外の惑星: NEARBY_PLANETS の番号（parent はその恒星。moonA・moonPeriod も入れる）
    int style = S_GENERIC;
};

inline BodyDef MakePlanet(const char* jp, const char* en, double radius, double flat, double mass,
                          double a, double e, double inc, double L, double varpi, double node,
                          double poleRA, double poleDec, double rot,
                          int kind, Col3 c1, Col3 c2, float bands = 0, Col3 atm = {0, 0, 0}, float atmS = 0) {
    BodyDef d{};
    d.jp = jp; d.en = en; d.parent = 0;
    d.radius = radius; d.flattening = flat; d.mass = mass;
    d.a_au = a; d.e = e; d.inc = inc; d.L0 = L; d.varpi = varpi; d.node = node;
    d.poleRA = poleRA; d.poleDec = poleDec; d.rotPeriod = rot;
    d.kind = kind; d.c1 = c1; d.c2 = c2; d.bands = bands; d.atm = atm; d.atmStrength = atmS;
    return d;
}

inline BodyDef MakeMoon(const char* jp, const char* en, int parent, double radius, double mass,
                        double a, double period, double incl, int kind, Col3 c1, Col3 c2,
                        float bands = 0, Col3 atm = {0, 0, 0}, float atmS = 0) {
    BodyDef d{};
    d.jp = jp; d.en = en; d.parent = parent;
    d.radius = radius; d.flattening = 0; d.mass = mass;
    d.moonA = a; d.moonPeriod = period; d.moonIncl = incl;
    d.inheritPole = true; d.rotPeriod = 0;
    d.kind = kind; d.c1 = c1; d.c2 = c2; d.bands = bands; d.atm = atm; d.atmStrength = atmS;
    return d;
}

// 天球の (赤経, 赤緯) [deg] にある星のまわりの軌道（傾斜角・昇交点 [deg]、天球の北・東・奥の基底）の極 → 赤経・赤緯 [deg]
inline void OrbitPole(double raDeg, double decDeg, double inc, double node, double* poleRA, double* poleDec) {
    const double R = 3.14159265358979323846 / 180;
    double ra = raDeg * R, dec = decDeg * R, I = inc * R, O = node * R;
    double nN = std::sin(I) * std::sin(O), nE = -std::sin(I) * std::cos(O), nZ = std::cos(I);
    // 北 = (-sinδ cosα, -sinδ sinα, cosδ), 東 = (-sinα, cosα, 0), 奥 = (cosδ cosα, cosδ sinα, sinδ)
    double x = nN * -std::sin(dec) * std::cos(ra) + nE * -std::sin(ra) + nZ * std::cos(dec) * std::cos(ra);
    double y = nN * -std::sin(dec) * std::sin(ra) + nE * std::cos(ra) + nZ * std::cos(dec) * std::sin(ra);
    double z = nN * std::cos(dec) + nZ * std::sin(dec);
    *poleRA = std::fmod(std::atan2(y, x) / R + 360, 360);
    *poleDec = std::asin(std::max(-1.0, std::min(1.0, z))) / R;
}

// 表面温度 K → 色（黒体の色を RGB にした近似。明るい方の成分を 1 に）
inline Col3 TempColor(double teff) {
    double t = teff / 100, r, g, b;
    r = t <= 66 ? 255 : 329.698727446 * std::pow(t - 60, -0.1332047592);
    g = t <= 66 ? 99.4708025861 * std::log(t) - 161.1195681661 : 288.1221695283 * std::pow(t - 60, -0.0755148492);
    b = t >= 66 ? 255 : t <= 19 ? 0 : 138.5177312231 * std::log(t - 10) - 305.0447927307;
    auto c = [](double v) { return (float)(std::max(0.0, std::min(255.0, v)) / 255.0); };
    return {c(r), c(g), c(b)};
}

enum {
    B_SUN = 0, B_MERCURY, B_VENUS, B_EARTH, B_MARS, B_JUPITER, B_SATURN, B_URANUS, B_NEPTUNE, B_PLUTO,
    B_MOON
};

inline std::vector<BodyDef> BuildSolarSystem() {
    std::vector<BodyDef> v;

    BodyDef sun{};
    sun.jp = "太陽"; sun.en = "Sun"; sun.parent = -1;
    sun.radius = 695700; sun.mass = 1.989e30;
    sun.poleRA = 286.13; sun.poleDec = 63.87; sun.rotPeriod = 25.38;
    sun.kind = KIND_STAR; sun.c1 = {1.0f, 0.93f, 0.70f}; sun.c2 = {1.0f, 0.62f, 0.22f};
    v.push_back(sun);

    //                 名前                         半径      扁平率     質量
    //                 a[AU]        e            i[deg]       L[deg]        ϖ[deg]        Ω[deg]
    //                 自転軸RA  Dec   自転周期[日]
    v.push_back(MakePlanet("水星", "Mercury", 2439.7, 0.0, 3.301e23,
                           0.38709927, 0.20563593, 7.00497902, 252.25032350, 77.45779628, 48.33076593,
                           281.01, 61.42, 58.6461459,   // 自転は IAU の 6.1385108°/日
                           KIND_ROCKY, {0.62f, 0.60f, 0.57f}, {0.36f, 0.34f, 0.32f}));
    v.push_back(MakePlanet("金星", "Venus", 6051.8, 0.0, 4.867e24,
                           0.72333566, 0.00677672, 3.39467605, 181.97909950, 131.60246718, 76.67984255,
                           272.76, 67.16, -243.0184840,   // 自転は IAU の -1.4813688°/日
                           KIND_ROCKY, {0.95f, 0.88f, 0.68f}, {0.86f, 0.76f, 0.55f}, 3, {1.0f, 0.9f, 0.7f}, 0.6f));   // 色・帯・大気は雲の層
    v.push_back(MakePlanet("地球", "Earth", 6378.137, 0.0033528, 5.972e24,
                           1.00000261, 0.01671123, -0.00001531, 100.46457166, 102.93768193, 0.0,
                           0.0, 90.0, 360.0 / 360.98564736629,
                           KIND_EARTH, {0.06f, 0.18f, 0.45f}, {0.22f, 0.40f, 0.17f}, 0, {0.35f, 0.6f, 1.0f}, 1.2f));
    v.push_back(MakePlanet("火星", "Mars", 3396.2, 0.00589, 6.417e23,
                           1.52371034, 0.09339410, 1.84969142, -4.55343205, -23.94362959, 49.55953891,
                           317.68, 52.89, 1.0259567565,   // 自転は IAU の 350.89198226°/日（丸めると向きが年に 0.4° ずれていく）
                           KIND_ROCKY, {0.82f, 0.45f, 0.26f}, {0.52f, 0.25f, 0.14f}, 0, {0.9f, 0.6f, 0.45f}, 0.3f));
    v.push_back(MakePlanet("木星", "Jupiter", 71492, 0.06487, 1.898e27,
                           5.20288700, 0.04838624, 1.30439695, 34.39644051, 14.72847983, 100.47390909,
                           268.06, 64.50, 0.4136647247,   // 自転は雲の模様に合わせて体系 II（870.27°/日）
                           KIND_GAS, {0.90f, 0.82f, 0.68f}, {0.66f, 0.45f, 0.30f}, 14, {0.9f, 0.85f, 0.7f}, 0.3f));
    BodyDef saturn = MakePlanet("土星", "Saturn", 60268, 0.09796, 5.683e26,
                           9.53667594, 0.05386179, 2.48599187, 49.95424423, 92.59887831, 113.66242448,
                           40.59, 83.54, 0.44401,
                           KIND_GAS, {0.93f, 0.86f, 0.66f}, {0.78f, 0.67f, 0.47f}, 12, {0.95f, 0.9f, 0.7f}, 0.3f);
    saturn.rings = true;
    v.push_back(saturn);
    v.push_back(MakePlanet("天王星", "Uranus", 25559, 0.02293, 8.681e25,
                           19.18916464, 0.04725744, 0.77263783, 313.23810451, 170.95427630, 74.01692503,
                           257.31, -15.18, -0.71833,
                           KIND_GAS, {0.78f, 0.90f, 0.905f}, {0.70f, 0.83f, 0.84f}, 4, {0.75f, 0.9f, 0.95f}, 0.5f));
    v.push_back(MakePlanet("海王星", "Neptune", 24764, 0.01708, 1.024e26,
                           30.06992276, 0.00859048, 1.77004347, -55.12002969, 44.96476227, 131.78422574,
                           299.36, 43.46, 0.67125,
                           KIND_GAS, {0.68f, 0.84f, 0.90f}, {0.65f, 0.79f, 0.83f}, 6, {0.68f, 0.84f, 0.92f}, 0.5f));
    v.push_back(MakePlanet("冥王星", "Pluto", 1188.3, 0.0, 1.303e22,
                           39.48516703, 0.2489012467, 17.14014504, 238.9315599, 224.0767435, 110.3073433,
                           132.99, -6.16, 6.3872230,   // 自転は IAU の 56.3625225°/日
                           KIND_ROCKY, {0.88f, 0.80f, 0.70f}, {0.58f, 0.43f, 0.33f}));

    // ---- 衛星 ----                 母天体     半径    質量       軌道長半径  周期[日]   傾斜
    BodyDef moon = MakeMoon("月", "Moon", B_EARTH, 1737.4, 7.342e22, 384400, 27.321661, 5.145,
                            KIND_ROCKY, {0.72f, 0.71f, 0.69f}, {0.40f, 0.40f, 0.40f});
    moon.eclipticRef = true;
    moon.inheritPole = false; moon.poleRA = 269.99; moon.poleDec = 66.54;
    v.push_back(moon);

    v.push_back(MakeMoon("フォボス", "Phobos", B_MARS, 11.27, 1.0659e16, 9376, 0.31891, 1.08,
                         KIND_ROCKY, {0.45f, 0.40f, 0.36f}, {0.28f, 0.25f, 0.22f}));
    v.push_back(MakeMoon("ダイモス", "Deimos", B_MARS, 6.2, 1.4762e15, 23463, 1.26244, 1.79,
                         KIND_ROCKY, {0.55f, 0.50f, 0.44f}, {0.35f, 0.32f, 0.28f}));

    v.push_back(MakeMoon("イオ", "Io", B_JUPITER, 1821.6, 8.932e22, 421700, 1.769138, 0.05,
                         KIND_ROCKY, {0.96f, 0.88f, 0.42f}, {0.78f, 0.48f, 0.18f}));
    v.push_back(MakeMoon("エウロパ", "Europa", B_JUPITER, 1560.8, 4.800e22, 671034, 3.551181, 0.47,
                         KIND_ROCKY, {0.92f, 0.88f, 0.80f}, {0.66f, 0.52f, 0.40f}));
    v.push_back(MakeMoon("ガニメデ", "Ganymede", B_JUPITER, 2634.1, 1.4819e23, 1070412, 7.154553, 0.20,
                         KIND_ROCKY, {0.64f, 0.60f, 0.55f}, {0.38f, 0.35f, 0.31f}));
    v.push_back(MakeMoon("カリスト", "Callisto", B_JUPITER, 2410.3, 1.0759e23, 1882709, 16.689018, 0.19,
                         KIND_ROCKY, {0.48f, 0.43f, 0.37f}, {0.26f, 0.23f, 0.20f}));

    v.push_back(MakeMoon("ミマス", "Mimas", B_SATURN, 198.2, 3.75e19, 185539, 0.942422, 1.57,
                         KIND_ROCKY, {0.80f, 0.80f, 0.78f}, {0.55f, 0.55f, 0.53f}));
    v.push_back(MakeMoon("エンケラドゥス", "Enceladus", B_SATURN, 252.1, 1.08e20, 237948, 1.370218, 0.0,
                         KIND_ROCKY, {0.98f, 0.98f, 1.0f}, {0.85f, 0.88f, 0.92f}));
    v.push_back(MakeMoon("テティス", "Tethys", B_SATURN, 531.1, 6.17e20, 294619, 1.887802, 1.12,
                         KIND_ROCKY, {0.88f, 0.88f, 0.86f}, {0.65f, 0.65f, 0.63f}));
    v.push_back(MakeMoon("ディオネ", "Dione", B_SATURN, 561.4, 1.095e21, 377396, 2.736915, 0.02,
                         KIND_ROCKY, {0.82f, 0.82f, 0.80f}, {0.55f, 0.55f, 0.55f}));
    v.push_back(MakeMoon("レア", "Rhea", B_SATURN, 763.8, 2.31e21, 527108, 4.518212, 0.35,
                         KIND_ROCKY, {0.80f, 0.79f, 0.77f}, {0.52f, 0.51f, 0.50f}));
    v.push_back(MakeMoon("タイタン", "Titan", B_SATURN, 2574.7, 1.345e23, 1221870, 15.945, 0.35,
                         KIND_ROCKY, {0.86f, 0.66f, 0.32f}, {0.78f, 0.58f, 0.28f}, 2, {0.9f, 0.7f, 0.4f}, 0.8f));   // 色・帯・大気はもやの層
    v.push_back(MakeMoon("イアペトゥス", "Iapetus", B_SATURN, 734.5, 1.806e21, 3560820, 79.3215, 15.47,
                         KIND_ROCKY, {0.85f, 0.83f, 0.78f}, {0.20f, 0.16f, 0.12f}));

    v.push_back(MakeMoon("ミランダ", "Miranda", B_URANUS, 235.8, 6.4e19, 129390, 1.413479, 4.34,
                         KIND_ROCKY, {0.70f, 0.70f, 0.70f}, {0.45f, 0.45f, 0.45f}));
    v.push_back(MakeMoon("アリエル", "Ariel", B_URANUS, 578.9, 1.25e21, 191020, 2.520379, 0.04,
                         KIND_ROCKY, {0.75f, 0.74f, 0.72f}, {0.48f, 0.47f, 0.46f}));
    v.push_back(MakeMoon("ウンブリエル", "Umbriel", B_URANUS, 584.7, 1.27e21, 266000, 4.144177, 0.13,
                         KIND_ROCKY, {0.45f, 0.45f, 0.45f}, {0.28f, 0.28f, 0.28f}));
    v.push_back(MakeMoon("チタニア", "Titania", B_URANUS, 788.9, 3.4e21, 435910, 8.705872, 0.08,
                         KIND_ROCKY, {0.68f, 0.64f, 0.60f}, {0.44f, 0.41f, 0.38f}));
    v.push_back(MakeMoon("オベロン", "Oberon", B_URANUS, 761.4, 3.08e21, 583520, 13.463239, 0.07,
                         KIND_ROCKY, {0.60f, 0.55f, 0.52f}, {0.38f, 0.34f, 0.32f}));

    // トリトンは逆行軌道（傾斜角 > 90°）
    v.push_back(MakeMoon("トリトン", "Triton", B_NEPTUNE, 1353.4, 2.14e22, 354759, 5.876854, 156.885,
                         KIND_ROCKY, {0.88f, 0.82f, 0.80f}, {0.70f, 0.58f, 0.56f}));

    // カロンの質量は GM 106.10 km³/s²（Brozović & Jacobson 2024。JPL Horizons）。冥王星の中心の重心からのずれ（約 2,130 km）に効く
    v.push_back(MakeMoon("カロン", "Charon", B_PLUTO, 606.0, 1.5897e21, 19591, 6.387230, 0.0,
                         KIND_ROCKY, {0.62f, 0.60f, 0.58f}, {0.40f, 0.36f, 0.34f}));

    // ---- 準惑星・小惑星・彗星（衛星より後ろに置き、衛星の番号を変えない） ----
    // 軌道要素と変化率は tools/fit_small_bodies.py で JPL Horizons の 1980〜2070 年の位置に合わせた値
    // （行末は太陽から見た方向の最大誤差）。自転軸が分かっていないエリスと彗星は黄道北極に近い向きで代用。
    // 周期 3.3 年のエンケ彗星は木星の摂動と非重力効果で近日点の時刻が年ごとにずれ、この形では合わないので入れていない
    static const struct { const char* en; double a, e, i, L, varpi, node, da, de, di, dL, dvarpi, dnode; int y0, y1; } SMALL[] = {
        {"Ceres", 2.76734676, 0.07783857, 10.593635, 160.766441, 153.247620, 80.544086,
         -0.00007500, -0.00055623, -0.012593, 7819.405235, 1.628721, -1.476294, 1980, 2070},  // ±0.59°
        {"Vesta", 2.36159616, 0.08954289, 7.137310, 234.427570, 254.275234, 103.951720,
         0.00022280, -0.00051393, 0.005442, 9918.850838, 1.353349, -0.860247, 1980, 2070},  // ±0.36°
        {"Eris", 67.81708613, 0.43784850, 44.091072, 20.381545, 187.667891, 35.915724,
         -0.14049099, -0.00135515, 0.005773, 64.644283, -0.093700, 0.081563, 1980, 2070},  // ±0.005°
        {"Halley", 17.87123378, 0.96704123, 162.236665, 237.311611, 171.040354, 59.046541,
         -0.03386758, -0.00036089, -0.293216, 478.708185, 1.661520, 0.992647, 1980, 2070},  // ±0.24°
        {"Hale-Bopp", 222.53884755, 0.99590531, 89.433731, 53.312066, 53.014050, 282.363864,
         -3.61013831, -0.00002048, -0.608259, 12.445837, 1.618030, 1.211445, 1980, 2070},  // ±0.22°
        {"Hyakutake", 1988.32581128, 0.99988433, 124.927752, 318.334357, 318.319476, 188.099666,
         3.06403800, -0.00000317, 0.112184, 0.405531, -0.000062, -0.055328, 1980, 2070},  // ±0.13°
        // 以下の 2 つは探査機が訪れた頃だけで合わせた値（チュリュモフ・ゲラシメンコ彗星は 2012〜2018 年、
        // リュウグウは 2012〜2024 年）。木星や地球への接近で軌道が変わるので、離れた年ほどずれる
        {"Churyumov-Gerasimenko", 3.47365237, 0.63517690, 6.999529, 271.639269, 62.952908, 50.481488,
         -0.05679580, 0.03909233, 0.271663, 5580.268350, -0.559222, -2.552549, 2012, 2018},  // ±0.07°
        {"Ryugu", 1.18742232, 0.18899094, 5.909952, 34.280403, 102.779918, 252.062251,
         0.01359665, 0.00718100, -0.171581, 27738.673544, 1.422512, -2.967596, 2012, 2024},  // ±0.93°
        // ベンヌ 2014〜2026 年、イトカワ 2001〜2013 年、ディディモス 2018〜2026 年で合わせた値
        {"Bennu", 1.12599650, 0.20355427, 6.038076, 95.503060, 68.244828, 2.125642,
         -0.00020896, 0.00073091, -0.019542, 30131.459104, 0.427143, -0.574207, 2014, 2026},  // ±0.07°
        {"Itokawa", 1.32279946, 0.27968787, 1.726215, 275.922890, 232.100470, 71.019072,
         0.01221728, 0.00347865, -1.069083, 23636.574803, -2.854246, -19.306375, 2001, 2013},  // ±0.82°
        {"Didymos", 1.64890452, 0.38351127, 3.389990, 97.437843, 32.067888, 73.981297,
         -0.02360042, 0.00093012, 0.093911, 17081.506923, 2.182975, -3.933204, 2018, 2026},  // ±0.51°
        // 探査機が途中で近くを通った小惑星（探査機が通った頃で合わせた値。ガスプラ・イダは 1986〜1998 年、
        // ディンキネシュ・ドナルドジョハンソンは 2018〜2030 年、木星のトロヤ群は 2020〜2036 年）
        {"Gaspra", 2.20980857, 0.17343913, 4.101952, 119.070070, 22.814323, 253.338050,
         -0.00090869, -0.00159839, 0.039472, 10958.062162, 2.129919, -1.078551, 1986, 1998},  // ±0.15°
        {"Ida", 2.86253060, 0.04531209, 1.134717, 320.857201, 77.395780, 324.325222,
         0.00864804, 0.02593115, -0.056152, 7434.137470, 20.753787, -4.000579, 1986, 1998},  // ±0.15°
        {"Dinkinesh", 2.19136230, 0.11496068, 2.094602, 64.543813, 88.180377, 21.543851,
         0.00011548, -0.00968310, -0.004861, 11096.324531, -0.256951, -0.704091, 2018, 2030},  // ±0.07°
        {"Donaldjohanson", 2.38312110, 0.18787227, 4.417924, 197.244631, 116.214417, 262.982062,
         0.00174226, -0.00368599, 0.024463, 9783.240877, -1.746786, -0.813997, 2018, 2030},  // ±0.15°
        {"Eurybates", 5.19352569, 0.10145280, 8.079100, 119.162113, 70.507158, 43.515658,
         0.08552549, -0.03875674, -0.104022, 3021.484757, 7.073655, 0.160714, 2020, 2036},  // ±0.17°
        {"Polymele", 5.16566685, 0.10718710, 13.024425, 114.842473, 56.750968, 50.300932,
         0.09326595, -0.04075885, -0.179347, 3043.930626, -1.365106, 0.122958, 2020, 2036},  // ±0.19°
        {"Leucus", 5.29252614, 0.07320451, 11.578367, 134.636684, 52.082026, 251.077312,
         0.06347902, -0.02826107, -0.131678, 2942.800586, 5.383932, 0.059796, 2020, 2036},  // ±0.12°
        {"Orus", 5.11609316, 0.03867680, 8.470519, 76.414822, 80.059819, 258.533584,
         0.01361768, -0.00664876, -0.007992, 3108.858156, 0.763691, 0.071944, 2020, 2036},  // ±0.04°
        {"Patroclus", 5.20902552, 0.13950888, 22.039370, 329.370970, 353.369191, 44.378023,
         -0.02640468, -0.00281497, 0.086252, 3035.778001, -1.527207, -0.124792, 2020, 2036},  // ±0.05°
        // トリフネは 2018〜2030 年、アポフィスは 2029 年の地球接近より前の 2000〜2024 年で合わせた値
        // （期間を指定して合わせた小惑星・彗星は、1900〜2100 年は Horizons の軌跡で動く。assets/probes.bin）
        {"Torifune", 1.03265639, 0.21952851, 4.807843, 149.835058, 255.280826, 76.141001,
         -0.00144957, -0.00148146, 0.000347, 34323.931738, -1.707481, -2.827428, 2018, 2030},  // ±0.24°
        {"Apophis", 0.92211737, 0.19124956, 3.329630, 203.270869, 330.895168, 204.705034,
         0.00189815, 0.00020158, 0.031544, 40641.353639, -1.398585, -3.281102, 2000, 2024},  // ±1.1°
        // NEAR シューメーカー・スターダスト・ディープ・インパクトが訪れた小惑星と彗星（訪れた頃で合わせた値。マチルダは
        // 1993〜2001 年、エロスは 1994〜2006 年、アンネフランクは 1996〜2008 年、ヴィルト第 2 彗星は 1999〜2009 年、
        // テンペル第 1 彗星は 2004〜2012 年、ハートレー第 2 彗星は 2007〜2013 年。彗星はその頃の出現の軌道の解から）
        {"Mathilde", 2.64698626, 0.26641251, 6.708304, 201.987720, 336.081275, 179.862056,
         0.03669814, 0.01154515, 0.012065, 8365.917796, -3.126120, -0.869083, 1993, 2001},  // ±0.16°
        {"Eros", 1.45828550, 0.22288709, 10.829735, 180.763691, 123.044741, 304.420408,
         -0.00104817, -0.00049923, -0.009784, 20442.184050, 0.653517, -0.498631, 1994, 2006},  // ±0.07°
        {"Annefrank", 2.21263185, 0.06379402, 4.246259, 19.748394, 129.474348, 120.735651,
         0.00038459, -0.00766908, 0.000142, 10937.016798, -4.775480, -0.868894, 1996, 2008},  // ±0.06°
        {"Wild 2", 3.44450042, 0.53802764, 3.240954, 327.980506, 177.872922, 136.154884,
         0.08491159, 0.01700323, -0.032079, 5623.165751, 0.637993, -0.281867, 1999, 2009},  // ±0.12°
        {"Tempel 1", 3.12227255, 0.51927456, 10.536678, 248.685071, 247.759212, 68.988367,
         0.01736584, -0.02468670, -0.130251, 6520.031789, 1.180132, -0.669320, 2004, 2012},  // ±0.03°
        {"Hartley 2", 3.46724932, 0.69480876, 13.597695, 157.911963, 41.106389, 219.821941,
         0.01577110, -0.00036117, 0.184632, 5572.534270, -1.179025, -0.581404, 2007, 2013},  // ±0.02°
    };
    //                       名前                          半径    扁平率  質量
    //                       自転軸RA  Dec   自転周期[日]
    v.push_back(MakePlanet("ケレス", "Ceres", 482.1, 0.075, 9.384e20, 0, 0, 0, 0, 0, 0,
                           291.42, 66.76, 0.3780904165,   // 自転は IAU の 952.1532°/日
                           KIND_ROCKY, {0.46f, 0.45f, 0.43f}, {0.30f, 0.29f, 0.28f}));
    v.push_back(MakePlanet("ベスタ", "Vesta", 286.3, 0.22, 2.59e20, 0, 0, 0, 0, 0, 0,
                           309.03, 42.24, 0.2225886770,   // 自転は IAU の 1617.3329428°/日
                           KIND_ROCKY, {0.66f, 0.62f, 0.56f}, {0.42f, 0.39f, 0.35f}));
    v.push_back(MakePlanet("エリス", "Eris", 1163, 0.0, 1.647e22, 0, 0, 0, 0, 0, 0,
                           270.0, 66.56, 15.786,
                           KIND_ROCKY, {0.95f, 0.94f, 0.92f}, {0.78f, 0.77f, 0.76f}));
    // ハレー彗星の核は 15 × 7 × 7 km ほどの細長い形（assets/shapes.bin）。半径は同じ体積の球の値
    BodyDef halley = MakePlanet("ハレー彗星", "Halley", 4.6, 0.0, 2.2e14, 0, 0, 0, 0, 0, 0,
                                270.0, 66.56, 2.2,
                                KIND_ROCKY, {0.24f, 0.22f, 0.20f}, {0.12f, 0.11f, 0.10f});
    halley.comet = true;
    halley.halley = true;
    v.push_back(halley);
    // ヘール・ボップ彗星（1997 年の大彗星、核の半径 約 30 km）と百武彗星（1996 年に地球から 0.1 AU を通過）
    BodyDef haleBopp = MakePlanet("ヘール・ボップ彗星", "Hale-Bopp", 30, 0.0, 1.3e16, 0, 0, 0, 0, 0, 0,
                                  270.0, 66.56, 0.473,
                                  KIND_ROCKY, {0.24f, 0.22f, 0.20f}, {0.12f, 0.11f, 0.10f});
    haleBopp.comet = true;
    haleBopp.cometScale = 2.5f;
    v.push_back(haleBopp);
    BodyDef hyakutake = MakePlanet("百武彗星", "Hyakutake", 2.1, 0.0, 1e13, 0, 0, 0, 0, 0, 0,
                                   270.0, 66.56, 0.261,
                                   KIND_ROCKY, {0.24f, 0.22f, 0.20f}, {0.12f, 0.11f, 0.10f});
    hyakutake.comet = true;
    hyakutake.cometScale = 0.8f;
    v.push_back(hyakutake);
    // チュリュモフ・ゲラシメンコ彗星（ロゼッタが 2014〜2016 年に周回）とリュウグウ（はやぶさ2 が 2018〜2019 年に滞在）。
    // 彗星の自転軸・自転周期・本初子午線は、ESA の SPICE の彗星の姿勢（CATT_DV_257_03_______00344.BC）に、ロゼッタが核に降りた
    // 2016 年 9 月 30 日で合わせた（周期は 2015 年の近日点の後の 12.055 時間。それより前は 12.4 時間だったので、2014〜2015 年の
    // 向きは合わない）
    BodyDef cg = MakePlanet("チュリュモフ・ゲラシメンコ彗星", "Churyumov-Gerasimenko", 1.65, 0.0, 1e13, 0, 0, 0, 0, 0, 0,
                            69.3727, 64.3652, 0.50228583,
                            KIND_ROCKY, {0.22f, 0.21f, 0.20f}, {0.10f, 0.10f, 0.09f});
    cg.comet = true;
    cg.cometScale = 0.3f;
    cg.spinTable = true;
    v.push_back(cg);
    v.push_back(MakePlanet("リュウグウ", "Ryugu", 0.448, 0.0, 4.5e11, 0, 0, 0, 0, 0, 0,
                           96.4, -66.4, 0.3178,
                           KIND_ROCKY, {0.20f, 0.19f, 0.18f}, {0.10f, 0.09f, 0.09f}));
    // ベンヌ（オシリス・レックスが 2018〜2021 年に滞在）、イトカワ（初代はやぶさが 2005 年に着地）、
    // ディディモスと衛星ディモルフォス（2022 年 9 月 26 日に DART が衝突し、公転周期が 11.92 時間から 11.37 時間に縮んだ）。
    // 自転軸は IAU / DART チームの値（ディディモスは黄経 310°・黄緯 -84°）
    v.push_back(MakePlanet("ベンヌ", "Bennu", 0.245, 0.0, 7.3e10, 0, 0, 0, 0, 0, 0,
                           85.46, -60.36, 0.179002,
                           KIND_ROCKY, {0.17f, 0.16f, 0.15f}, {0.08f, 0.08f, 0.07f}));
    v.push_back(MakePlanet("イトカワ", "Itokawa", 0.162, 0.0, 3.5e10, 0, 0, 0, 0, 0, 0,
                           90.53, -66.30, 0.505515,
                           KIND_ROCKY, {0.55f, 0.52f, 0.47f}, {0.34f, 0.32f, 0.29f}));
    v.push_back(MakePlanet("ディディモス", "Didymos", 0.365, 0.0, 5.3e11, 0, 0, 0, 0, 0, 0,
                           78.22, -70.79, 0.094167,
                           KIND_ROCKY, {0.42f, 0.40f, 0.37f}, {0.26f, 0.25f, 0.23f}));
    {
        // 軌道は JPL Horizons のディモルフォス（120065803）のディディモスからの位置で求めた値: 軌道面の極（赤経・赤緯）、
        // 軌道長半径と、衝突の前（2018〜2022 年）と後（2022〜2025 年）の平均の周期、衝突の時刻の位置、衝突の後の平均の角度の差。
        // 衝突の前は 0.5° 以内。衝突の後の軌道は少し長円（1.106〜1.178 km）で、円で代えるので 7° ほどずれる
        BodyDef dim = MakeMoon("ディモルフォス", "Dimorphos", (int)v.size() - 1, 0.075, 4.3e9, 1.1784, 11.921520 / 24, 0.0,
                               KIND_ROCKY, {0.42f, 0.40f, 0.37f}, {0.26f, 0.25f, 0.23f});
        dim.orbitPole = true;
        dim.framePoleRA = 69.70;
        dim.framePoleDec = -72.70;
        dim.moonPeriod2 = 11.367589 / 24;
        dim.moonA2 = 1.1422;
        dim.moonPhaseJump = -7.03;
        dim.moonAt[0] = -0.8291; dim.moonAt[1] = -0.7754; dim.moonAt[2] = -0.3162;
        // 衝突の時刻 2022-09-26 23:14:24.183 UTC。DART は秒速 6.1 km で当たるので、秒の 3 桁まで要る（2.92.0 までは日数の小数 4 桁で
        // 3 秒早く、DART がまだ 18 km 手前の所の向きで公転の位置を合わせていたので、ディモルフォスが 72° ずれていた）
        dim.moonChangeT = 8304.4683354514;
        v.push_back(dim);
    }
    // 探査機が途中で近くを通った小惑星（並びは tools/make_probe_assets.py の番号 43〜51 と同じ）。
    // 半径・自転周期は JPL Small-Body Database。ガスプラ・イダの自転軸は IAU の値、ほかは分からないので黄道の北極に。
    // ガスプラ・イダ・ドナルドジョハンソンは実際の形（assets/shapes.bin）。ほかは球で代える
    v.push_back(MakePlanet("ガスプラ", "Gaspra", 6.1, 0.0, 2.4e15, 0, 0, 0, 0, 0, 0, 9.47, 26.70, 7.042 / 24,
                           KIND_ROCKY, {0.58f, 0.53f, 0.46f}, {0.38f, 0.34f, 0.30f}));
    v.push_back(MakePlanet("イダ", "Ida", 15.7, 0.0, 4.1e16, 0, 0, 0, 0, 0, 0, 168.76, -87.12, 4.634 / 24,
                           KIND_ROCKY, {0.58f, 0.54f, 0.47f}, {0.38f, 0.35f, 0.31f}));
    v.push_back(MakePlanet("ディンキネシュ", "Dinkinesh", 0.36, 0.0, 4.9e11, 0, 0, 0, 0, 0, 0, 270.0, 66.56, 52.67 / 24,
                           KIND_ROCKY, {0.55f, 0.51f, 0.45f}, {0.36f, 0.33f, 0.29f}));
    v.push_back(MakePlanet("ドナルドジョハンソン", "Donaldjohanson", 2.4, 0.0, 8e13, 0, 0, 0, 0, 0, 0, 270.0, 66.56, 251.0 / 24,
                           KIND_ROCKY, {0.36f, 0.34f, 0.31f}, {0.22f, 0.21f, 0.19f}));
    v.push_back(MakePlanet("エウリュバテス", "Eurybates", 31.9, 0.0, 2e17, 0, 0, 0, 0, 0, 0, 270.0, 66.56, 8.711 / 24,
                           KIND_ROCKY, {0.26f, 0.24f, 0.22f}, {0.15f, 0.14f, 0.13f}));
    v.push_back(MakePlanet("ポリュメレ", "Polymele", 10.5, 0.0, 7e15, 0, 0, 0, 0, 0, 0, 270.0, 66.56, 5.8607 / 24,
                           KIND_ROCKY, {0.34f, 0.27f, 0.22f}, {0.20f, 0.16f, 0.13f}));
    v.push_back(MakePlanet("レウクス", "Leucus", 17.1, 0.0, 3e16, 0, 0, 0, 0, 0, 0, 270.0, 66.56, 445.924 / 24,
                           KIND_ROCKY, {0.35f, 0.28f, 0.23f}, {0.21f, 0.17f, 0.14f}));
    v.push_back(MakePlanet("オルス", "Orus", 25.4, 0.0, 1e17, 0, 0, 0, 0, 0, 0, 270.0, 66.56, 13.45 / 24,
                           KIND_ROCKY, {0.33f, 0.27f, 0.22f}, {0.20f, 0.16f, 0.13f}));
    // パトロクロスはほぼ同じ大きさのメノイティオスとの連星（このシミュレータでは主星だけ）
    v.push_back(MakePlanet("パトロクロス", "Patroclus", 56.0, 0.0, 1.2e18, 0, 0, 0, 0, 0, 0, 270.0, 66.56, 102.8 / 24,
                           KIND_ROCKY, {0.30f, 0.25f, 0.21f}, {0.18f, 0.15f, 0.12f}));
    // トリフネ（はやぶさ2 が 2026 年 7 月に近くを通過。番号 52）とアポフィス（2029 年 4 月 13 日に地球の中心から 3.8 万 km を
    // 通り、OSIRIS-APEX が訪れる。番号 53）。トリフネの大きさは SBDB に値がないので、明るさからの目安（直径 約 0.5 km）
    v.push_back(MakePlanet("トリフネ", "Torifune", 0.25, 0.0, 1e11, 0, 0, 0, 0, 0, 0, 270.0, 66.56, 5.0159 / 24,
                           KIND_ROCKY, {0.56f, 0.52f, 0.46f}, {0.36f, 0.33f, 0.29f}));
    v.push_back(MakePlanet("アポフィス", "Apophis", 0.17, 0.0, 6.1e10, 0, 0, 0, 0, 0, 0, 270.0, 66.56, 30.56 / 24,
                           KIND_ROCKY, {0.60f, 0.56f, 0.50f}, {0.40f, 0.37f, 0.33f}));
    // NEAR シューメーカーが訪れたマチルダ（番号 54）とエロス（55）、スターダストが通ったアンネフランク（56）と
    // ヴィルト第 2 彗星（57）、ディープ・インパクトとスターダストが訪れたテンペル第 1 彗星（58）、ディープ・インパクトが
    // 訪れたハートレー第 2 彗星（59）。半径は同じ体積の球の値。マチルダ・エロス・ヴィルト第 2・テンペル第 1・
    // ハートレー第 2 は実際の形（assets/shapes.bin）、アンネフランクは形のモデルが無いので球（実際は 6.6 × 5.0 × 3.4 km）。
    // 自転: エロス・テンペル第 1 は IAU（NAIF pck00011）、ヴィルト第 2 は形のモデルの軸（赤経 112°・赤緯 -17°）。
    // マチルダ・アンネフランク・ハートレー第 2 の自転軸は分からない（ハートレー第 2 は 1 軸の回転ではない）ので黄道の北極に。
    // 自転周期は JPL Small-Body Database（ヴィルト第 2 は分からないので 13.5 時間の目安）。質量はマチルダ・エロスが NEAR の
    // 測定、ほかは大きさと密度の目安
    v.push_back(MakePlanet("マチルダ", "Mathilde", 26.4, 0.0, 1.03e17, 0, 0, 0, 0, 0, 0, 270.0, 66.56, 417.7 / 24,
                           KIND_ROCKY, {0.27f, 0.26f, 0.25f}, {0.15f, 0.14f, 0.13f}));
    v.push_back(MakePlanet("エロス", "Eros", 8.42, 0.0, 6.687e15, 0, 0, 0, 0, 0, 0, 11.35, 17.22, 360.0 / 1639.38864745,
                           KIND_ROCKY, {0.62f, 0.55f, 0.46f}, {0.40f, 0.35f, 0.29f}));
    v.push_back(MakePlanet("アンネフランク", "Annefrank", 2.4, 0.0, 1.4e14, 0, 0, 0, 0, 0, 0, 270.0, 66.56, 15.12 / 24,
                           KIND_ROCKY, {0.60f, 0.55f, 0.48f}, {0.39f, 0.36f, 0.31f}));
    {
        // 彗星の核の色はハレー彗星と同じ。コマと尾はチュリュモフ・ゲラシメンコ彗星と同じ大きさ（目安）
        static const struct { const char* jp; const char* en; double r, m, ra, dec, per; } NUC[] = {
            {"ヴィルト第 2 彗星", "Wild 2", 1.92, 2.3e13, 112.0, -17.0, 13.5 / 24},
            {"テンペル第 1 彗星", "Tempel 1", 2.83, 4.5e13, 255.0, 64.5, 360.0 / 212.807},
            {"ハートレー第 2 彗星", "Hartley 2", 0.58, 2.6e11, 270.0, 66.56, 18.1 / 24},
        };
        for (const auto& n : NUC) {
            BodyDef c = MakePlanet(n.jp, n.en, n.r, 0.0, n.m, 0, 0, 0, 0, 0, 0, n.ra, n.dec, n.per,
                                   KIND_ROCKY, {0.24f, 0.22f, 0.20f}, {0.12f, 0.11f, 0.10f});
            c.comet = true;
            c.cometScale = 0.3f;
            v.push_back(c);
        }
    }
    // ---- 探査機（並びは tools/make_probe_assets.py と同じ） ----
    //   coast: データの後も直進する, end: データの終わりが運用終了（天体への突入・着地）
    //   機体の形: 0 ボイジャー, 1 パイオニア, 2 ガリレオ, 4 カッシーニ, 6 ニュー・ホライズンズ, 7 パーカー,
    //             8 ジュノー, 9 ロゼッタ, 10 はやぶさ2, 11 オシリス・レックス, 12 DART, 13 JWST,
    //             16 ベピコロンボ, 17 JUICE, 18 エウロパ・クリッパー, 19 ルーシー, 20 サイキ, 21 ヘラ,
    //             99 木星の大気圏突入機, 100 LICIACube, 102 メッセンジャー, 103 ドーン, 104 NEAR シューメーカー,
    //             105 スターダスト, 106 ディープ・インパクト, 107 その衝突機, 109 ユリシーズ, 110 はやぶさ,
    //             112 マンガルヤーン, 113 天問 1 号, 114 チャンドラヤーン 3 号の着陸機, 115 その推進モジュール, 117 SLIM,
    //             118 あかつき、119 ヴィーナス・エクスプレス、120 MMX（ProbeModel）
    //   landed: データの終わりで降りた天体の地表に、その後も残る
    //   ガリレオの大気圏突入機・LICIACube・ディープ・インパクトの衝突機・チャンドラヤーン 3 号の推進モジュールは、本体から
    //   切り離された後の軌跡
    //   （src/app/bodies.h の PROBE_RELEASES）
    //   orbits: データの終わりの後も最後の天体を回り続ける（ドーンは 2018 年 11 月 1 日に運用を終えた後も、今もケレスを回っている。
    //           マンガルヤーン・あかつきも、通信が途絶えた後も火星・金星を回っているとみられる。ユリシーズ・スターダスト・
    //           ディープ・インパクト・LICIACube は、運用の後も太陽を回っている。パーカー・ソーラー・プローブはデータの終わりの
    //           2032 年 12 月 30 日の後も、同じ軌道で太陽を回り続けるとみなす）
    static const struct { const char* jp; const char* en; bool coast, end; int model; bool landed = false, orbits = false; } PROBES[] = {
        {"ボイジャー1号", "Voyager 1", true, false, 0}, {"ボイジャー2号", "Voyager 2", true, false, 0},
        {"パイオニア10号", "Pioneer 10", true, false, 1}, {"パイオニア11号", "Pioneer 11", true, false, 1},
        {"ガリレオ", "Galileo", false, true, 2}, {"カッシーニ", "Cassini", false, true, 4},
        {"ニュー・ホライズンズ", "New Horizons", true, false, 6},
        {"パーカー・ソーラー・プローブ", "Parker Solar Probe", false, false, 7, false, true},
        {"ジュノー", "Juno", false, false, 8}, {"ロゼッタ", "Rosetta", false, true, 9, true},
        {"はやぶさ2", "Hayabusa2", false, false, 10},
        {"オシリス・レックス", "OSIRIS-REx", false, false, 11}, {"DART", "DART", false, true, 12},
        {"ジェイムズ・ウェッブ宇宙望遠鏡", "James Webb Space Telescope", false, false, 13},
        {"ベピコロンボ", "BepiColombo", false, false, 16}, {"JUICE", "JUICE", false, false, 17},
        {"エウロパ・クリッパー", "Europa Clipper", false, false, 18}, {"ルーシー", "Lucy", false, false, 19},
        {"サイキ", "Psyche", false, false, 20}, {"ヘラ", "Hera", false, false, 21},
        {"ガリレオの大気圏突入機", "Galileo Probe", false, true, 99}, {"LICIACube", "LICIACube", false, false, 100, false, true},
        {"メッセンジャー", "MESSENGER", false, true, 102}, {"ドーン", "Dawn", false, false, 103, false, true},
        {"NEAR シューメーカー", "NEAR Shoemaker", false, true, 104, true}, {"スターダスト", "Stardust", false, false, 105, false, true},
        {"ディープ・インパクト", "Deep Impact", false, false, 106, false, true},
        {"ディープ・インパクトの衝突機", "Deep Impact Impactor", false, true, 107},
        {"ユリシーズ", "Ulysses", false, false, 109, false, true}, {"はやぶさ", "Hayabusa", false, true, 110},
        {"マンガルヤーン", "Mars Orbiter Mission", false, false, 112, false, true}, {"天問1号", "Tianwen-1", false, false, 113},
        {"チャンドラヤーン3号", "Chandrayaan-3", false, false, 114, true},
        {"チャンドラヤーン3号の推進モジュール", "Chandrayaan-3 Propulsion Module", false, false, 115},
        {"SLIM", "SLIM", false, false, 117, true},
        {"あかつき", "Akatsuki", false, false, 118, false, true},
        {"ヴィーナス・エクスプレス", "Venus Express", false, false, 119},
        {"MMX", "MMX", false, false, 120},
        {"スプートニク1号", "Sputnik 1", false, true, 282},
        {"ボストーク1号", "Vostok 1", false, true, 282}, {"ボストーク1号の帰還カプセル", "Vostok 1 Capsule", false, true, 290},
        {"スペースシャトル コロンビア（STS-1）", "Columbia STS-1", false, true, 325},
        {"ベネラ9号", "Venera 9", false, false, 296},
    };
    for (int i = 0; i < (int)(sizeof PROBES / sizeof PROBES[0]); i++) {
        BodyDef d{};
        d.jp = PROBES[i].jp; d.en = PROBES[i].en; d.parent = 0;
        d.radius = 0.002; d.mass = 1000;
        d.rotPeriod = 1e9;
        d.kind = KIND_PROBE; d.c1 = {0.85f, 0.82f, 0.70f}; d.c2 = d.c1;
        d.probe = i; d.probeCoast = PROBES[i].coast; d.probeModel = PROBES[i].model; d.probeEnd = PROBES[i].end;
        d.probeLanded = PROBES[i].landed;
        d.probeOrbits = PROBES[i].orbits;
        v.push_back(d);
    }
    // ---- 地球を回る人工衛星（探査機の後ろ）。軌道要素は tools/fetch_tle.py で CelesTrak から取得した値。
    // 元期から離れるほどずれる（大気の抵抗と軌道の引き上げのため、ISS は数日で数百 km、数か月で軌道上の位置が分からなくなる）
    // 軌道要素の行（元期の後の数字から行末まで）は tools/update_time_data.py が CelesTrak の最新の TLE で書き換える
    // （tools/run_checks.py は、元期が 45 日より古いと FAIL）
    static const struct { const char* jp; const char* en; int model; double launch; double epoch, n, ndot, e, i, node, argp, M; } SATELLITES[] = {
        {"国際宇宙ステーション", "ISS", 14, -407.22,   // 1998-11-20 ザーリャ打ち上げ
         9851.720956, 15.49947863, 4.199e-05, 0.00068280, 51.6325, 89.4313, 155.0755, 205.0565},  // 2026-12-22T05:18:10
        {"ハッブル宇宙望遠鏡", "Hubble", 15, -3538.0,   // 1990-04-25 放出
         9851.484533, 15.32670353, 2.442e-05, 0.00023480, 28.4719, 235.1791, 72.7088, 287.3766},  // 2026-12-21T23:37:43
        {"天宮", "Tiangong", 130, 7788.6411,   // 2021-04-29 天和打ち上げ
         9851.707892, 15.59379828, 7.771e-05, 0.00053130, 41.4697, 259.3456, 101.8702, 258.2732},  // 2026-12-22T04:59:21
    };
    for (const auto& st : SATELLITES) {
        BodyDef d{};
        d.jp = st.jp; d.en = st.en; d.parent = 0;
        d.radius = 0.002; d.mass = 4e5;
        d.rotPeriod = 1e9;
        d.kind = KIND_PROBE; d.c1 = {0.85f, 0.82f, 0.70f}; d.c2 = d.c1;
        d.probeModel = st.model; d.launch = st.launch;
        d.tleEpoch = st.epoch; d.tleN = st.n; d.tleNdot = st.ndot; d.tleE = st.e; d.tleI = st.i;
        d.tleNode = st.node; d.tleArgp = st.argp; d.tleM = st.M;
        v.push_back(d);
    }
    {   // ---- 火星のヘリコプター（人工衛星の後ろ）
        BodyDef d{};
        d.jp = "インジェニュイティ"; d.en = "Ingenuity"; d.parent = 0;
        d.radius = 0.0003; d.mass = 1.8; d.rotPeriod = 1e9;
        d.kind = KIND_PROBE; d.c1 = {0.85f, 0.82f, 0.70f}; d.c2 = d.c1;
        d.heli = true;
        v.push_back(d);
    }
    {   // ---- 月面車
        BodyDef d{};
        d.jp = "ルノホート1号"; d.en = "Lunokhod 1"; d.parent = 0;
        d.radius = 0.0012; d.mass = 756; d.rotPeriod = 1e9;
        d.kind = KIND_PROBE; d.c1 = {0.85f, 0.82f, 0.70f}; d.c2 = d.c1;
        d.luno = true;
        v.push_back(d);
    }
    {   // ---- 彗星に降りた着陸機
        BodyDef d{};
        d.jp = "フィラエ"; d.en = "Philae"; d.parent = 0;
        d.radius = 0.0008; d.mass = 97.6; d.rotPeriod = 1e9;
        d.kind = KIND_PROBE; d.c1 = {0.80f, 0.82f, 0.88f}; d.c2 = d.c1;
        d.philae = true;
        v.push_back(d);
    }
    {   // ---- はやぶさ2 が地球に届けたカプセル
        BodyDef d{};
        d.jp = "はやぶさ2のカプセル"; d.en = "Hayabusa2 Capsule"; d.parent = 0;
        d.radius = 0.0002; d.mass = 16; d.rotPeriod = 1e9;
        d.kind = KIND_PROBE; d.c1 = {0.90f, 0.72f, 0.45f}; d.c2 = d.c1;
        d.h2cap = true;
        v.push_back(d);
    }
    // ---- アポロ計画とアルテミス計画の宇宙船（人工衛星の後ろ）。軌跡は tools/make_apollo_assets.py で NASA の飛行記録から計算したもの。
    //   機体の形: 22 司令・機械船（時刻に応じてサターン V ロケットや月着陸船とつないだ形に）, 23 月着陸船
    static const struct { const char* jp; const char* en; const char* track; int model; } APOLLO[] = {
        {"アポロ8号", "Apollo 8", "Apollo 8/Apollo 8", 22},
        {"アポロ10号 司令船チャーリー・ブラウン", "Apollo 10 Charlie Brown", "Apollo 10/Charlie Brown", 22},
        {"アポロ10号 月着陸船スヌーピー", "Apollo 10 Snoopy", "Apollo 10/Snoopy", 23},
        {"アポロ11号 司令船コロンビア", "Apollo 11 Columbia", "Apollo 11/Columbia", 22},
        {"アポロ11号 月着陸船イーグル", "Apollo 11 Eagle", "Apollo 11/Eagle", 23},
        {"アポロ12号 司令船ヤンキー・クリッパー", "Apollo 12 Yankee Clipper", "Apollo 12/Yankee Clipper", 22},
        {"アポロ12号 月着陸船イントレピッド", "Apollo 12 Intrepid", "Apollo 12/Intrepid", 23},
        {"アポロ13号 司令船オデッセイ", "Apollo 13 Odyssey", "Apollo 13/Odyssey", 22},
        {"アポロ13号 月着陸船アクエリアス", "Apollo 13 Aquarius", "Apollo 13/Aquarius", 23},
        {"アポロ14号 司令船キティホーク", "Apollo 14 Kitty Hawk", "Apollo 14/Kitty Hawk", 22},
        {"アポロ14号 月着陸船アンタレス", "Apollo 14 Antares", "Apollo 14/Antares", 23},
        {"アポロ15号 司令船エンデバー", "Apollo 15 Endeavour", "Apollo 15/Endeavour", 22},
        {"アポロ15号 月着陸船ファルコン", "Apollo 15 Falcon", "Apollo 15/Falcon", 23},
        {"アポロ16号 司令船キャスパー", "Apollo 16 Casper", "Apollo 16/Casper", 22},
        {"アポロ16号 月着陸船オリオン", "Apollo 16 Orion", "Apollo 16/Orion", 23},
        {"アポロ17号 司令船アメリカ", "Apollo 17 America", "Apollo 17/America", 22},
        {"アポロ17号 月着陸船チャレンジャー", "Apollo 17 Challenger", "Apollo 17/Challenger", 23},
        // アルテミス計画（assets/artemis.bin、tools/make_artemis_assets.py）。83 はオリオン（時刻に応じて SLS や上段とつないだ形に）
        {"アルテミス I オリオン", "Artemis I Orion", "Artemis I/Orion", 83},
        {"アルテミス II オリオン「インテグリティ」", "Artemis II Integrity", "Artemis II/Orion", 83},
    };
    for (const auto& ap : APOLLO) {
        BodyDef d{};
        d.jp = ap.jp; d.en = ap.en; d.parent = 0;
        d.radius = 0.002; d.mass = 3e4;
        d.rotPeriod = 1e9;
        d.kind = KIND_PROBE; d.c1 = {0.85f, 0.82f, 0.70f}; d.c2 = d.c1;
        d.probeModel = ap.model; d.apolloTrack = ap.track;
        v.push_back(d);
    }
    // 着陸機（アポロの宇宙船の後ろ。並びは src/app/bodies.h の LANDERS と同じ）: 大気に入ってから着地するまでの道をたどり、
    // 着地した後はそこに残る（ホイヘンスはカッシーニから切り離されてから。ローバーは走り出す日まで）
    static const struct { const char* jp; const char* en; double radius, mass; } LANDER_BODIES[] = {
        {"ホイヘンス", "Huygens", 0.0014, 320},          // 前面シールドの直径 2.7 m、大気に入る時の重さ約 320 kg
        {"キュリオシティ", "Curiosity", 0.0015, 899},     // ローバーの長さ 3.0 m・重さ 899 kg（NASA）
        {"パーシビアランス", "Perseverance", 0.0015, 1025},  // ローバーの長さ 3.0 m・重さ 1,025 kg（NASA）
        {"スピリット", "Spirit", 0.0008, 185},             // ローバーの長さ 1.6 m・重さ 185 kg（NASA）
        {"オポチュニティ", "Opportunity", 0.0008, 185},
        {"フェニックス", "Phoenix", 0.0028, 350},          // 太陽電池を開いた幅 5.5 m・着陸機の重さ 350 kg（NASA）
        {"インサイト", "InSight", 0.003, 358},             // 太陽電池を開いた幅 6 m・着陸機の重さ 358 kg（NASA）
        {"ベネラ9号の着陸機", "Venera 9 Lander", 0.0012, 1560},   // 突入の球の直径 2.4 m・重さ 1,560 kg（着陸機は 660 kg）
    };
    for (int i = 0; i < (int)(sizeof LANDER_BODIES / sizeof LANDER_BODIES[0]); i++) {
        BodyDef d{};
        d.jp = LANDER_BODIES[i].jp; d.en = LANDER_BODIES[i].en; d.parent = 0;
        d.radius = LANDER_BODIES[i].radius; d.mass = LANDER_BODIES[i].mass;
        d.rotPeriod = 1e9;
        d.kind = KIND_PROBE; d.c1 = {0.85f, 0.82f, 0.70f}; d.c2 = d.c1;
        d.lander = i;
        v.push_back(d);
    }
    for (BodyDef& d : v)
        for (const auto& o : SMALL)
            if (std::strcmp(d.en, o.en) == 0) {
                d.a_au = o.a; d.e = o.e; d.inc = o.i; d.L0 = o.L; d.varpi = o.varpi; d.node = o.node;
                d.da = o.da; d.de = o.de; d.dinc = o.di; d.dL = o.dL; d.dvarpi = o.dvarpi; d.dnode = o.dnode;
                d.elemT0 = ((o.y0 - 2000) * 365.25 - 0.5) / 36525; d.elemT1 = ((o.y1 - 2000) * 365.25 - 0.5) / 36525;
            }

    // 冥王星の軌道要素の変化率 /世紀と、平均経度の T²・T³ の項（tools/fit_pluto.py で JPL Horizons の冥王星系の重心に
    // 合わせた値。紀元前 2900 年〜西暦 2900 年で最大 0.19°、1950〜2100 年で 56″。2.92.0 までは JPL "Approximate Positions of the
    // Planets" の 1800〜2050 年向けの値で、離れると海王星との共鳴の動きが入らず、西暦 0 年で 7°、紀元前 2900 年で 26° ずれていた）。
    // 2.95.0 からは冥王星の位置は Horizons の軌跡（assets/probes.bin。紀元前 2999 年〜西暦 2999 年）で、この要素は軌道の大きさや
    // 影響圏などに使う。水星〜火星の位置も軌道要素ではなく VSOP87 に Horizons との差の軌跡を足したもの、木星〜海王星は Horizons の軌跡
    static const struct { const char* en; double da, de, dinc, dL, dvarpi, dnode, dL2, dL3; } RATES[] = {
        {"Pluto", 0.00431771168, 5.659186777e-05, 9.940489342e-06, 145.185749, -0.01116619686, -0.007915217495, -0.01200507215, 1.108910294e-05},
    };
    static const char* VSOP_NAMES[] = {"Mercury", "Venus", "Earth", "Mars", "Jupiter", "Saturn", "Uranus", "Neptune"};
    for (BodyDef& d : v) {
        for (const auto& r : RATES)
            if (std::strcmp(d.en, r.en) == 0) {
                d.da = r.da; d.de = r.de; d.dinc = r.dinc; d.dL = r.dL; d.dvarpi = r.dvarpi; d.dnode = r.dnode;
                d.dL2 = r.dL2; d.dL3 = r.dL3;
            }
        for (int k = 0; k < 8; k++)
            if (std::strcmp(d.en, VSOP_NAMES[k]) == 0) d.vsop = k;
    }

    // 衛星の軌道（月以外）。軌道面の基準面は JPL Solar System Dynamics の平均軌道要素（https://ssd.jpl.nasa.gov/sats/elem/、
    // J2000）のもの。傾斜角・J2000 の昇交点と、昇交点の歳差（周期 Pnode 年、負は逆向き）は、表の値か、表の周期の ±30% で
    // Horizons に合わせた値（2.93.0 までは表の値のままで、90 年で何十周も回るうちに軌道面の向きがずれ、ミマスで 2.6°）。平均の緯度引数 L = u0 + 360 t / P + acc t² + Σ A sin(2πt/T) + B cos(2πt/T)（t: J2000 からの日数、地球時）に
    // 離心率 e による中心差を足した角度に置く（近点引数 w0 は Pw 年で回る）。これらは tools/fit_moon_orbits.py で
    // JPL Horizons の 1980〜2070 年の位置に合わせた値（行末はその向きの最大誤差）。acc はフォボスの公転の加速（潮汐）、
    // T, A, B は揺れ 2 つ（周期 年）: ミマスとテティスの共鳴による秤動（70.56 年。振れの大きいミマスは 3 倍の周期の 23.52 年も）と、
    // ミランダの 12.54 年
    // 基準面の極: 赤経・赤緯（EQ: 母天体の赤道面）。天王星は逆行自転なので公転の向きに合わせて南側の極を使う
    static const double EQ = NAN;
    static const struct { const char* en; double a, i, node, ra, dec, u0, P, acc, T1, A1, B1, T2, A2, B2, e, w0, Pw, Pnode; } ORBITS[] = {
        {"Phobos", 9375, 1.0751, 169.145, 317.7, 52.9, 46.021599, 0.3187870380, 9.443143e-09, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.015124, 216.5140, 1.131648229, -2.261705383},  // 最大 0.09°
        {"Deimos", 23457, 1.8034, 54.690, 316.6, 53.5, 204.690653, 1.2623606609, 0.000000e+00, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.000187, 150.0955, 24.08711044, -54.46382702},  // 最大 0.34°
        {"Io", 421800, 0.0000, 0.000, 268.1, 64.5, 19.908923, 1.7691377612, 0.000000e+00, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.004126, 48.7510, -1.332866707, 0},  // 最大 0.06°
        {"Europa", 671100, 0.4644, 184.065, 268.1, 64.5, 30.400791, 3.5500396469, 0.000000e+00, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.009281, 45.4159, -1.394160319, -30.23977611},  // 最大 0.14°
        {"Ganymede", 1070400, 0.2000, 58.500, 268.2, 64.6, 163.155012, 7.1535364328, 0.000000e+00, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.001828, 221.9778, 75.01249865, -137.812},  // 最大 0.17°
        {"Callisto", 1882700, 0.2227, 300.700, 268.7, 64.8, 139.689445, 16.6876870849, 0.000000e+00, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.007289, 53.1314, 279.7526306, -573.3175209},  // 最大 0.06°
        {"Mimas", 186000, 1.5735, 172.946, 40.6, 83.5, 347.381753, 0.9399625233, 0.000000e+00, 70.5600, -33.5639, 27.6145, 23.5200, 0.3412, 0.6095, 0.019667, 332.7797, 0.4927116793, -0.9861183271},  // 最大 0.44°
        {"Enceladus", 238400, 0.0000, 0.000, 40.6, 83.5, 182.240582, 1.3702180860, 0.000000e+00, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.004795, 172.4901, 2.917327082, 0},  // 最大 0.49°
        {"Tethys", 295000, 1.0915, 259.825, 40.6, 83.5, 288.566407, 1.8858459702, 0.000000e+00, 70.5600, 1.6165, -1.3296, 0.0000, 0.0000, 0.0000, 0.000336, 303.4503, 0.006804083267, -4.981701089},  // 最大 0.06°
        {"Dione", 377700, 0.0000, 0.000, 40.6, 83.5, 176.904790, 2.7369155787, 0.000000e+00, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.002203, 215.4497, 11.70687304, 0},  // 最大 0.08°
        {"Rhea", 527200, 0.3304, 352.416, 40.6, 83.5, 59.749998, 4.5159407890, 0.000000e+00, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.000956, 203.4848, 33.12834591, -35.75926246},  // 最大 0.07°
        {"Titan", 1221900, 0.3479, 23.371, 36.4, 84.0, 348.352697, 15.9445354033, 0.000000e+00, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.028701, 184.7909, 363.6499018, -762.7975949},  // 最大 0.03°
        {"Iapetus", 3561700, 7.5922, 74.766, 288.7, 78.9, 125.475081, 79.3255879177, 0.000000e+00, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.028445, 276.5002, 1654.070972, -3162.267981},  // 最大 0.17°
        {"Miranda", 129846, 4.4289, 100.848, 77.31, 15.18, 227.831089, 1.4131719406, 0.000000e+00, 12.5430, 1.0633, -0.9556, 0.0000, 0.0000, 0.0000, 0.001367, 158.6209, 8.970982379, -17.78717787},  // 最大 0.24°
        {"Ariel", 190929, 0.0000, 0.000, 77.31, 15.18, 203.121463, 2.5203792332, 0.000000e+00, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.001156, 76.0693, 55.61616513, 0},  // 最大 0.23°
        {"Umbriel", 265986, 0.1000, 174.800, 77.31, 15.18, 76.450486, 4.1438153168, 0.000000e+00, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.003755, 173.8577, 62.62862003, -129.945},  // 最大 0.12°
        {"Titania", 436298, 0.0702, 15.848, 77.31, 15.18, 265.718870, 8.7057755600, 0.000000e+00, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.001438, 204.9143, 186.6403296, -2220.043938},  // 最大 0.23°
        {"Oberon", 583511, 0.1841, 58.952, 77.31, 15.18, 293.611690, 13.4613310719, 0.000000e+00, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.001480, 121.9541, 173.6654561, -260.2500784},  // 最大 0.22°
        {"Triton", 354800, 156.8200, 177.700, EQ, EQ, 58.442380, 5.8767145547, 0.000000e+00, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.000103, 111.9604, -794.3282347, 675.2},  // 最大 0.19°
        {"Charon", 19600, 0.0000, 0.000, EQ, EQ, 304.121904, 6.3872220951, 0.000000e+00, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.0000, 0.000158, 165.6241, -877.5589999, 0},  // 最大 0.09°
    };
    for (BodyDef& d : v) {
        for (const auto& o : ORBITS) {
            if (std::strcmp(d.en, o.en) != 0) continue;
            d.jpl = true;
            d.moonA = o.a;
            d.moonIncl = o.i;
            d.moonNode = o.node;
            d.framePoleRA = o.ra;
            d.framePoleDec = o.dec;
            d.moonPhase = o.u0;
            d.moonPeriod = o.P;
            d.libP[0] = o.T1 * 365.25;
            d.libA[0] = o.A1;
            d.libB[0] = o.B1;
            d.libP[1] = o.T2 * 365.25;
            d.libA[1] = o.A2;
            d.libB[1] = o.B2;
            d.moonAcc = o.acc;
            d.moonE = o.e;
            d.moonW0 = o.w0;
            d.moonDw = o.Pw != 0 ? 360.0 / (o.Pw * 365.25) : 0;
            d.moonDnode = o.Pnode != 0 ? 360.0 / (o.Pnode * 365.25) : 0;
        }
    }
    static const struct { const char* en; int style; } STYLES[] = {
        {"Sun", S_SUN}, {"Mercury", S_MERCURY}, {"Venus", S_VENUS}, {"Earth", S_EARTH}, {"Mars", S_MARS},
        {"Jupiter", S_JUPITER}, {"Saturn", S_SATURN}, {"Uranus", S_URANUS}, {"Neptune", S_NEPTUNE},
        {"Pluto", S_PLUTO}, {"Moon", S_MOON}, {"Io", S_IO}, {"Europa", S_EUROPA}, {"Ganymede", S_GANYMEDE},
        {"Callisto", S_CALLISTO}, {"Mimas", S_ICY}, {"Enceladus", S_ENCELADUS}, {"Tethys", S_ICY},
        {"Dione", S_ICY}, {"Rhea", S_ICY}, {"Titan", S_TITAN}, {"Iapetus", S_IAPETUS}, {"Miranda", S_ICY},
        {"Ariel", S_ICY}, {"Titania", S_ICY}, {"Oberon", S_ICY}, {"Triton", S_TRITON},
    };
    // IAU の本初子午線 W = W0 + 360° × t / 自転周期（WGCCRE。自転軸もこの表の値に合わせてある）。
    // 冥王星の自転軸は右手系の北（赤緯 -6.16°）で、自転は順行（カロンの公転と同じ向き）
    static const struct { const char* en; double w0; } PRIME[] = {
        {"Mercury", 329.5988}, {"Venus", 160.20}, {"Mars", 176.630}, {"Ceres", 170.650}, {"Vesta", 285.39}, {"Pluto", 302.695},
        {"Jupiter", 43.3},   // 体系 II
        {"Churyumov-Gerasimenko", 95.566},   // 上の 2016 年 9 月 30 日の姿勢から（ここでの日数は世界時）
        // IAU の値は力学時の日数なので、ここでの世界時の日数に合わせて ΔT（2001 年・2005 年の 約 64 秒）の分を足す
        // （エロスは速く回るので 1.2°。NEAR が着地した時の地表の位置が 100 m あまり変わる）
        {"Eros", 326.07 + 1.218}, {"Tempel 1", 69.2 + 0.159},
    };
    for (BodyDef& d : v)
        for (const auto& pm : PRIME)
            if (std::strcmp(d.en, pm.en) == 0) d.w0 = pm.w0;
    // 地球の自転角: グリニッジ子午線の赤経 = グリニッジ平均恒星時 (GMST)。
    // 本体の座標系では自転角 0 の X 軸が赤経 180° を向くので、180° を引く
    v[B_EARTH].spin0 = 280.46061837 - 180.0;
    for (BodyDef& d : v)
        for (const auto& st : STYLES)
            if (std::strcmp(d.en, st.en) == 0) d.style = st.style;

    // 太陽系の外の恒星（配列の最後）。自転軸は観測で分かった星（アルタイル）はその向き、分からない星は、連星は軌道面に
    // 垂直、ほかは天の北極に
    for (size_t k = 0; k < sizeof NEARBY_STARS / sizeof NEARBY_STARS[0]; k++) {
        const NearbyStar& ns = NEARBY_STARS[k];
        BodyDef d{};
        d.jp = ns.jp; d.en = ns.en; d.parent = -1;
        d.radius = ns.radius * 695700; d.mass = ns.mass * 1.989e30;
        d.rotPeriod = ns.rotPeriod;
        d.flattening = (float)ns.flattening;   // アルタイルは速い自転でつぶれている
        d.kind = KIND_STAR; d.style = S_SUN; d.star = (int)k;
        // 表面の色: 太陽の色を、温度の色と太陽（5,772 K）の色の比で染める。太陽より熱い星は青白さを強め、模様の暗い色も
        // 明るい色に寄せる（太陽の暗い色は橙なので）。褐色矮星は可視光ではとても暗いので暗く
        Col3 tc = TempColor(ns.teff), ts = TempColor(5772);
        float p = ns.teff > 5772 ? 2.0f : 1.0f;
        float rr = std::pow(tc.r / ts.r, p), rg = std::pow(tc.g / ts.g, p), rb = std::pow(tc.b / ts.b, p);
        float dim = (ns.teff < 500 ? 0.10f : ns.kind == 2 ? 0.35f : 1.0f);
        auto paint = [&](Col3 c) {
            float r = c.r * rr, g = c.g * rg, b = c.b * rb, m = std::max(r, std::max(g, b));
            return Col3{r / m * dim, g / m * dim, b / m * dim};
        };
        Col3 c1 = paint(sun.c1), c2 = paint(sun.c2);
        float hot = (float)std::max(0.0, std::min(1.0, (ns.teff - 5772) / 3000.0)) * 0.85f;
        d.c1 = c1;
        d.c2 = {(c2.r + (c1.r - c2.r) * hot) * 0.9f, (c2.g + (c1.g - c2.g) * hot) * 0.9f, (c2.b + (c1.b - c2.b) * hot) * 0.9f};
        // 視線とのなす角 i・天球での向き PA の見えている極は、天球の北・東・奥の向きで (sin i cos PA, sin i sin PA, −cos i)。
        // 軌道の極の式（傾斜角 180° − i、昇交点 PA + 90°）と同じ形
        if (ns.poleI >= 0) OrbitPole(ns.ra, ns.dec, 180 - ns.poleI, ns.polePA + 90, &d.poleRA, &d.poleDec);
        else if (ns.P > 0) OrbitPole(ns.ra, ns.dec, ns.i, ns.node, &d.poleRA, &d.poleDec);
        v.push_back(d);
    }

    // その惑星（恒星の後）。表面は分からないので、種類と温度で塗り分け、恒星の光の色で少し染める。
    // 近い軌道の惑星は潮汐で自転と公転が同期しているとし、遠い軌道の惑星の自転周期は推定。自転軸は軌道面に垂直
    for (size_t k = 0; k < sizeof NEARBY_PLANETS / sizeof NEARBY_PLANETS[0]; k++) {
        const NearbyPlanet& np = NEARBY_PLANETS[k];
        int host = -1;
        for (size_t j = 0; j < v.size(); j++)
            if (v[j].star >= 0 && std::strcmp(v[j].en, np.host) == 0) host = (int)j;
        if (host < 0) continue;
        const NearbyStar& ns = NEARBY_STARS[v[host].star];
        BodyDef d{};
        d.jp = np.jp; d.en = np.en; d.parent = host;
        d.radius = np.radius; d.mass = np.mass * 5.9722e24;
        d.moonA = np.a * 149597870.7; d.moonPeriod = np.P;
        d.rotPeriod = np.P < 30 ? 0 : np.kind == 0 ? 1.0 : 0.45;
        d.exo = (int)k;
        OrbitPole(ns.ra, ns.dec, np.i, np.node, &d.poleRA, &d.poleDec);
        Col3 c1, c2;
        float bands = 0;
        if (np.kind == 2) { d.kind = KIND_GAS; c1 = {0.88f, 0.84f, 0.76f}; c2 = {0.70f, 0.60f, 0.50f}; bands = 14; }
        else if (np.kind == 1) { d.kind = KIND_GAS; d.style = S_URANUS; c1 = {0.62f, 0.72f, 0.80f}; c2 = {0.48f, 0.58f, 0.68f}; bands = 6; }
        else if (np.teq > 350) { d.kind = KIND_ROCKY; c1 = {0.56f, 0.49f, 0.43f}; c2 = {0.34f, 0.30f, 0.27f}; }   // 熱い岩石（玄武岩のような暗い色）
        else { d.kind = KIND_ROCKY; c1 = {0.64f, 0.58f, 0.52f}; c2 = {0.40f, 0.36f, 0.33f}; }
        const Col3& sc = v[host].c1;   // 恒星の光の色で 4 割ほど染める
        auto tint = [&](Col3 c) { return Col3{c.r * (0.6f + 0.4f * sc.r), c.g * (0.6f + 0.4f * sc.g), c.b * (0.6f + 0.4f * sc.b)}; };
        d.c1 = tint(c1); d.c2 = tint(c2); d.bands = bands;
        v.push_back(d);
    }
    return v;
}
