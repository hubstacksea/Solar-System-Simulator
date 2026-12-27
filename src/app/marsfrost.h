// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 季節で変わる火星の極冠。main.cpp の一部で、render3d.h が読み込む（単体ではコンパイルしない）
//
// 火星の地図には夏に残る氷だけが写っているので、冬に積もる二酸化炭素の霜を、季節（太陽の黄経 Ls。0° が北の春分）に合わせて重ねる。
// 霜の範囲は円で近似する。春から夏に縮む間の大きさと中心は、マーズ・リコネッサンス・オービターの MARCI カメラの画像に当てはめた
// 楕円の値の、年をまたいだ中央値（Acharya, Smith & Calvin。北 doi:10.5281/zenodo.7058237、火星年 29〜35。南
// doi:10.5281/zenodo.11554384、火星年 28〜31。CC BY 4.0）。秋から冬に広がる間は極が暗く同じデータが無いので、最も広い時の
// 緯度（約 50°）へ向けて広がる目安の値。毎年同じとする

struct MarsFrostRow { float ls, lat, x, y, amount; };   // 縁の緯度、中心の極からのずれ（経度 0°・東経 90° の向き、度）、霜の濃さ
static const MarsFrostRow MARS_FROST_N[] = {
    {2.5f, 60.2f, 0.65f, 0.37f, 1}, {7.5f, 60.7f, 0.75f, 0.19f, 1}, {12.5f, 61.8f, 0.94f, 0.12f, 1}, {17.5f, 62.7f, 1.05f, 0.22f, 1},
    {22.5f, 63.9f, 1.06f, 0.19f, 1}, {27.5f, 65.0f, 1.12f, 0.12f, 1}, {32.5f, 65.9f, 1.12f, 0.06f, 1}, {37.5f, 66.9f, 1.12f, 0, 1},
    {42.5f, 68.0f, 1.24f, 0.06f, 1}, {47.5f, 69.5f, 1.24f, 0.25f, 1}, {52.5f, 70.5f, 1.0f, 0.37f, 1}, {57.5f, 71.6f, 1.0f, 0.5f, 1},
    {62.5f, 73.0f, 0.81f, 0.87f, 1}, {67.5f, 74.4f, 0.62f, 1.5f, 1}, {78, 78, 0.6f, 1.5f, 0.8f}, {92, 82, 0.5f, 1, 0},
    // ここから目安: 秋分の頃に極のまわりから積もり始め、冬至の少し後に最も広い
    {165, 86, 0, 0, 0}, {180, 80, 0, 0, 0.6f}, {200, 70, 0, 0, 1}, {220, 63, 0, 0, 1}, {240, 58, 0, 0, 1}, {270, 53.5f, 0, 0, 1},
    {300, 52, 0.2f, 0, 1}, {330, 54.5f, 0.4f, 0.2f, 1}, {348, 57.5f, 0.6f, 0.3f, 1}};
static const MarsFrostRow MARS_FROST_S[] = {
    {0, 82, 0, 0, 0.5f}, {15, 74, 0, 0, 1}, {40, 63, 0, 0, 1}, {60, 57, 0, 0, 1}, {90, 51.5f, 0, 0, 1}, {120, 50, 0, 0, 1}, {150, 51.5f, 0, 0, 1},
    // ここから観測
    {175, 54.9f, -0.94f, -0.22f, 1}, {185, 56.8f, -0.72f, -0.87f, 1}, {195, 58.6f, 0.36f, -0.87f, 1}, {205, 60.7f, 0.94f, -0.79f, 1},
    {215, 63.0f, 1.16f, -0.94f, 1}, {225, 66.0f, 1.23f, -1.16f, 1}, {235, 69.4f, 2.17f, -1.37f, 1}, {245, 73.1f, 4.77f, -1.95f, 1},
    {255, 76.2f, 6.79f, -1.81f, 1}, {265, 79.7f, 6.28f, -3.54f, 1}, {275, 81.2f, 6.28f, -2.67f, 1}, {285, 82.9f, 5.34f, -2.09f, 1},
    {295, 84.2f, 4.7f, -1.95f, 1}, {305, 85.5f, 3.32f, -2.02f, 0.8f}, {315, 86.1f, 2.82f, -2.1f, 0.4f}, {325, 86.5f, 2.17f, -2.17f, 0},
    {345, 86.5f, 0, 0, 0}};

// 火星の季節: 太陽の黄経 Ls（度、0〜360）
static double MarsLs(const App& app) {
    const Body &m = app.B[B_MARS], &sun = app.B[B_SUN];
    static double lastT = 1e300, ls = 0;
    if (app.tDays == lastT) return ls;
    lastT = app.tDays;
    V3 r = m.pos - sun.pos, n = Norm(Cross(r, PosAt(app.B, B_MARS, app.tDays + 5) - PosAt(app.B, B_SUN, app.tDays + 5)));
    if (Dot(n, m.pole) < 0) n = n * -1;   // 時間を逆に進めても同じ向き（公転の軸は北極の側）
    V3 s = Norm(r * -1), e = Norm(Cross(m.pole, n));   // e: 北の春分の時の太陽の向き
    ls = std::fmod(std::atan2(Dot(s, Cross(n, e)), Dot(s, e)) / DEG + 360, 360.0);
    return ls;
}
// 今の霜: x・y 中心のずれ（度）, z 縁までの余緯度（度）, w 濃さ。前後の行の間をなめらかに補間する
template <int N>
static void MarsFrostAt(const MarsFrostRow (&T)[N], double ls, float out[4]) {
    int k = 0;
    while (k < N && T[k].ls <= ls) k++;
    const MarsFrostRow &a = T[(k + N - 1) % N], &b = T[k % N];
    double span = std::fmod(b.ls - a.ls + 360, 360.0), f = std::fmod(ls - a.ls + 360, 360.0) / span;
    out[0] = (float)(a.x + (b.x - a.x) * f), out[1] = (float)(a.y + (b.y - a.y) * f);
    out[2] = (float)(90 - (a.lat + (b.lat - a.lat) * f)), out[3] = (float)(a.amount + (b.amount - a.amount) * f);
}
// 霜の値をシェーダーへ渡す形にする: 0 北, 1 南
static void MarsFrost(const App& app, float out[2][4]) {
    const double ls = MarsLs(app);
    MarsFrostAt(MARS_FROST_N, ls, out[0]);
    MarsFrostAt(MARS_FROST_S, ls, out[1]);
}
