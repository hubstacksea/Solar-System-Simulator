// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 地球の低空の海の波。main.cpp の一部で、DrawTerrain の前に render3d.h が読み込む（単体ではコンパイルしない）
//
// 実際に基づくもの: 波の進む速さ（深い海の波。角速度 ω = √(g k)）、風波の大きさの内訳（ピアソン・モスコビッツのスペクトル）、
// 海面の傾きの散らばり（Cox & Munk。太陽の照り返しの広がり）、白波の割合（Monahan & O'Muircheartaigh 1980）。
// 推定: 風速 7 m/s と、有義波高 約 2 m のうねりを、どこの海でも同じとする（岸の近くでは小さくする）。波の向きと並びも推定。
// 海面の高さは変えず、陰影だけで描く。時間を止めれば止まり、時間を速めても波は速くしすぎない（1 コマ 0.05 秒分まで）

static const int WAVE_N = 9, WAVE_LAYERS = 10;       // 長い波（うねり 3 つと、波長 62〜10 m の風波 6 つ）、むらの層
static const double WAVE_WIND = 7, WAVE_TOP = 20;    // 風速 m/s、波を描く高度の上限 km（その 10 km 下から薄れる）

// 長い波の今の様子: 波数 rad/m（東・北）、振幅 m、角速度、カメラの真下での位相。c はカメラの真下の向き（本体の座標）
struct SeaState { double kx[WAVE_N], ky[WAVE_N], amp[WAVE_N], om[WAVE_N], ph[WAVE_N]; V3 c; };
static SeaState g_sea{};

// 天体ごとの地形を描く前に呼ぶ。c: 真下の向き（本体の座標、球面の点）、alt: 高度 km
static void SetWaves(App& app, const Body& b, V3 c, double alt) {
    static const int locK = PlanetLoc(app, "waveK"), locInfo = PlanetLoc(app, "waveInfo"), locE = PlanetLoc(app, "waveE"),
                     locN = PlanetLoc(app, "waveN"), locL = PlanetLoc(app, "waveL"), locI = PlanetLoc(app, "waveI"), locF = PlanetLoc(app, "waveF");
    const bool on = &b == &app.B[B_EARTH] && alt < WAVE_TOP;
    float info[4] = {on ? (float)std::min(1.0, (WAVE_TOP - alt) / 10) : 0.0f, 0, (float)(0.003 + 0.00512 * WAVE_WIND), 0};
    if (!on) {
        PlanetUniform(app, locInfo, info, SHADER_UNIFORM_VEC4);
        return;
    }
    double *const kx = g_sea.kx, *const ky = g_sea.ky, *const amp = g_sea.amp, *const om = g_sea.om, *const ph = g_sea.ph;
    if (om[0] == 0) {
        static const double g = 9.81, LAM[3] = {183, 141, 109},
                            DIR[WAVE_N] = {0.12, -0.10, 0.31, 1.0, 0.55, 1.4, 0.75, 1.65, 0.2};
        const double r = std::pow(10.0 / 62, 1.0 / 5);
        for (int i = 0; i < WAVE_N; i++) {
            const double lam = i < 3 ? LAM[i] : 62 * std::pow(r, i - 3), k = 2 * PI / lam;
            om[i] = std::sqrt(g * k);
            amp[i] = 0.41;   // うねり: 3 つ合わせて有義波高 約 2 m
            if (i >= 3) {
                const double s = 0.0081 * g * g / std::pow(om[i], 5) * std::exp(-0.74 * std::pow(g / (WAVE_WIND * om[i]), 4));
                amp[i] = std::sqrt(2 * s * om[i] * (std::pow(r, -0.25) - std::pow(r, 0.25)));
            }
            kx[i] = k * std::cos(DIR[i]), ky[i] = k * std::sin(DIR[i]), ph[i] = i * 2.399;
        }
    }
    // むらの層: 格子の大きさ m（向き dir とその直角）、向き、dir へ進む速さ m/s
    static const struct { double along, across, dir, speed; } LAYER[WAVE_LAYERS] = {
        {520, 520, 0.3, 0}, {130, 130, 1.2, 0}, {34, 34, 2.0, 0},
        {4.4, 7.4, 0.70, 3.7}, {2.0, 3.4, 1.25, 2.5}, {0.9, 1.5, 0.35, 1.7}, {0.42, 0.7, 1.05, 1.1},
        {9, 9, 0.5, 1.5}, {0.77, 0.77, 1.4, 0.4}, {0.24, 0.24, 0.1, 0.2}};
    // 位相と格子の位置は、自機が動いた分と時間の分だけ進める（模様は海面に固定され、地球の大きさの座標を float に渡さない）
    static double last = 0, pos[WAVE_LAYERS][2];
    V3& lastC = g_sea.c;
    const double lat = std::asin(std::max(-1.0, std::min(1.0, c.y))), lon = std::atan2(-c.z, c.x);
    const V3 E(-std::sin(lon), 0, -std::cos(lon)), N(-std::sin(lat) * std::cos(lon), std::cos(lat), std::sin(lat) * std::sin(lon));
    const double now = app.tDays * 86400, dt = std::min(0.05, std::fabs(now - last));
    V3 mv = (c - lastC) * (b.d.radius * 1000);
    if (Len(mv) > 1e5) mv = V3(0, 0, 0);   // 遠くへ移った時は、模様を続けなくてよい
    last = now, lastC = c;
    const double e = Dot(mv, E), n = Dot(mv, N);
    float K[WAVE_N][4], L[WAVE_LAYERS][4], F[WAVE_LAYERS][2];
    int I[WAVE_LAYERS][2];
    for (int i = 0; i < WAVE_N; i++) {
        ph[i] = std::fmod(ph[i] + kx[i] * e + ky[i] * n - om[i] * dt, 2 * PI);
        K[i][0] = (float)kx[i], K[i][1] = (float)ky[i], K[i][2] = (float)amp[i], K[i][3] = (float)ph[i];
    }
    for (int i = 0; i < WAVE_LAYERS; i++) {
        const auto& l = LAYER[i];
        const double cs = std::cos(l.dir), sn = std::sin(l.dir), ax[4] = {cs / l.along, sn / l.along, -sn / l.across, cs / l.across};
        pos[i][0] += ax[0] * e + ax[1] * n - l.speed / l.along * dt, pos[i][1] += ax[2] * e + ax[3] * n;
        for (int k = 0; k < 4; k++) L[i][k] = (float)ax[k];
        for (int k = 0; k < 2; k++) {
            pos[i][k] = std::fmod(pos[i][k], 1e9);
            const double fl = std::floor(pos[i][k]);
            I[i][k] = (int)fl + 1013 * i, F[i][k] = (float)(pos[i][k] - fl);
        }
    }
    const Vector3 fe = ToF(E), fn = ToF(N);
    PlanetUniform(app, locK, K, SHADER_UNIFORM_VEC4, WAVE_N);
    PlanetUniform(app, locInfo, info, SHADER_UNIFORM_VEC4);
    PlanetUniform(app, locE, &fe, SHADER_UNIFORM_VEC3);
    PlanetUniform(app, locN, &fn, SHADER_UNIFORM_VEC3);
    PlanetUniform(app, locL, L, SHADER_UNIFORM_VEC4, WAVE_LAYERS);
    PlanetUniform(app, locI, I, SHADER_UNIFORM_IVEC2, WAVE_LAYERS);
    PlanetUniform(app, locF, F, SHADER_UNIFORM_VEC2, WAVE_LAYERS);
}

// 海に浮かぶ司令船の揺れ: 長い波の、機体のある所での傾きと高さから、向き q と描く位置 model を直す。k: 揺れの割合。
// 揺れ方は推定: 機体を、周期 3.5 秒・減衰比 0.25 で起き上がる振り子とみて、波の傾きに応えさせる（うねりにはほぼ沿って傾き、
// 短い波には遅れて小さく揺れる）。海面は平らに描いているので、上下は波の高さの 3 割にとどめる（浮き上がって見えないように）
static void FloatOnSea(const App& app, V3 pos, double k, Quaternion* q, Matrix* model) {
    const Body& b = app.B[B_EARTH];
    const SeaState& w = g_sea;
    if (!(k > 0) || w.om[0] == 0) return;
    V3 X, Z, up = Norm(pos - b.pos);
    BodyFixedAxes(b, &X, &Z);
    const V3 c = Norm(V3(Dot(up, X), Dot(up, b.pole), Dot(up, Z)));
    const double lat = std::asin(std::max(-1.0, std::min(1.0, c.y))), lon = std::atan2(-c.z, c.x);
    const V3 E(-std::sin(lon), 0, -std::cos(lon)), N(-std::sin(lat) * std::cos(lon), std::cos(lat), std::sin(lat) * std::sin(lon));
    const V3 mv = (c - w.c) * (b.d.radius * 1000);
    if (Len(mv) > 5e4) return;
    double se = 0, sn = 0, h = 0;
    for (int i = 0; i < WAVE_N; i++) {
        const double p = w.ph[i] + w.kx[i] * Dot(mv, E) + w.ky[i] * Dot(mv, N);
        const double r = w.om[i] * 3.5 / (2 * PI), re = 1 - r * r, im = 2 * 0.25 * r;
        const double s = w.amp[i] / std::hypot(re, im) * std::cos(p + std::atan2(im, re));   // 位相は時間とともに減るので、遅れは足す
        se += w.kx[i] * s, sn += w.ky[i] * s;
        h += 0.3 * w.amp[i] * std::sin(p);
    }
    const V3 tilt = up - (X * E.x + b.pole * E.y + Z * E.z) * (se * k) - (X * N.x + b.pole * N.y + Z * N.z) * (sn * k);
    *q = QuaternionNormalize(QuaternionMultiply(QuaternionFromVector3ToVector3(ToF(up), ToF(Norm(tilt))), *q));
    const V3 at = V3(model->m12, model->m13, model->m14) + up * (h * k * 0.001);
    *model = MatrixMultiply(MatrixMultiply(MatrixScale(0.001f, 0.001f, 0.001f), QuaternionToMatrix(*q)), MatrixTranslate((float)at.x, (float)at.y, (float)at.z));
}
