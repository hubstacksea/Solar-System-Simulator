// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 大気圏突入の光（描き方は shaders.h の ENTRY_FS）。main.cpp の一部で、render3d.h が plumes.h の後に読み込む（単体ではコンパイルしない）
#pragma once
//
// 秒速 数〜11 km で大気に入った機体は、前の空気を押し縮めて数千〜1 万度に熱し、熱せられた空気と、耐熱シールドから溶けて
// 出た物が光りながら後ろへ流れる。光の強さは、軌跡の速さと高さの空気の濃さから、公表されている加熱の近似式で求める:
//  - 対流の加熱: Sutton & Graves（NASA TR R-376, 1971）。係数は地球 1.7415e-4、火星 1.9027e-4、タイタンは窒素なので地球と同じ
//  - 熱い空気の放射の加熱（地球）: Tauber & Sutton（J. Spacecraft and Rockets 28, 1991）。秒速 9 km より速い間だけ効く
//  - シールドの表面の温度: 受けた熱をそのまま放射する時の温度（放射率 0.85。実際は溶けて熱を逃がすので少し低い）
// 光の色、後ろへ伸びる尾の形と長さ、加熱から見た目の明るさへの換算は推定
struct AirTable { int n; double h[16], rho[16]; };   // 高さ km と密度 kg/m³（間は対数で補う）
// 米国標準大気 1976
static const AirTable AIR_EARTH = {15, {0, 20, 30, 40, 50, 60, 70, 75, 80, 85, 90, 95, 100, 110, 120},
    {1.225, 0.0889, 0.0184, 4.0e-3, 1.03e-3, 3.10e-4, 8.28e-5, 3.99e-5, 1.85e-5, 8.22e-6, 3.42e-6, 1.39e-6, 5.60e-7, 9.7e-8, 2.2e-8}};
// 火星とタイタンは目安の値（火星は季節と塵で、タイタンは高さで大きく変わる）
static const AirTable AIR_MARS = {12, {0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 120},
    {0.0155, 6.5e-3, 2.6e-3, 9.6e-4, 3.4e-4, 1.1e-4, 3.4e-5, 1.0e-5, 2.7e-6, 7e-7, 1.8e-7, 1.3e-8}};
static const AirTable AIR_TITAN = {12, {0, 50, 100, 150, 200, 250, 300, 350, 400, 450, 500, 600},
    {5.4, 0.66, 0.024, 5.4e-3, 1.7e-3, 5.6e-4, 1.9e-4, 7.6e-5, 3.3e-5, 1.5e-5, 7e-6, 1.7e-6}};
// 金星: 表の値（温度と気圧）から求めた密度
static const AirTable AIR_VENUS = {16, {0, 10, 20, 30, 40, 50, 55, 60, 65, 70, 75, 80, 85, 90, 95, 100},
    {66.4, 37.9, 20.5, 10.5, 4.43, 1.62, 0.937, 0.474, 0.213, 0.0849, 0.0349, 0.0128, 0.00379, 1.17e-3, 3.4e-4, 8.75e-5}};
static double AirAt(const AirTable& a, double h) {
    if (h >= a.h[a.n - 1]) {   // 表の上は、最後の 2 点の傾きで薄くする
        const int k = a.n - 1;
        return a.rho[k] * std::pow(a.rho[k] / a.rho[k - 1], (h - a.h[k]) / (a.h[k] - a.h[k - 1]));
    }
    int k = 1;
    while (k < a.n - 1 && a.h[k] < h) k++;
    const double u = std::max(0.0, (h - a.h[k - 1]) / (a.h[k] - a.h[k - 1]));
    return a.rho[k - 1] * std::pow(a.rho[k] / a.rho[k - 1], u);
}

// 突入する機体の形（m）。nose: シールドの先の位置（モデル座標の +Z）、r: 半径、sag: 先から縁までの奥行き、
// end・rEnd: 後ろの端までの長さとその半径、rn: 加熱の式に使う先の丸みの半径。rEnd が負: 球
struct EntryShape { double nose, r, sag, end, rEnd, rn; int air; };   // air: 0 地球、1 火星、2 タイタン、3 金星
static bool EntryShapeOf(int pm, EntryShape* s) {
    switch (pm) {
    case PM_APOLLO_CM: case PM_CM_CHARRED: *s = {1.95, 1.956, 0.45, 3.15, 0.42, 4.69, 0}; return true;
    case PM_ORION_CM: case PM_ORION_CHARRED: *s = {0.30, 2.51, 0.40, 3.05, 0.82, 6.0, 0}; return true;
    case PM_VOSTOK: case PM_VOSTOK_BALL: case PM_VOSTOK_BURNT: case PM_VOSTOK_BURNT_OPEN: *s = {1.15, 1.15, 1.15, 2.30, -1.0, 1.15, 0}; return true;
    case PM_STS_ORB: *s = {16.5, 3.4, 1.6, 15.0, 5.0, 0.9, 0}; return true;   // 軌道船: 機首から翼まで（向きは進む向き。目安）
    case PM_H2C_FRESH: case PM_H2C_BURNT: *s = {H2C_MID, 0.2, 0.117, 0.2, 0.1, 0.2, 0}; return true;
    case PM_EDL_ENTRY: *s = {0.01, 2.25, 0.76, 2.98, 0.72, 1.125, 1}; return true;
    case PM_MER_ENTRY: *s = {-0.07, 1.325, 0.45, 1.42, 0.40, 0.66, 1}; return true;
    case PM_LEG_ENTRY: *s = {-0.19, 1.325, 0.45, 1.42, 0.40, 0.66, 1}; return true;
    case PM_VEN_SPHERE: case PM_VEN_BURNT: *s = {0.20, 1.20, 1.20, 2.40, -1.0, 1.20, 3}; return true;
    case PM_HUYGENS_COAST: case PM_HUYGENS_ENTRY: *s = {0.48, 1.35, 0.60, 1.05, 0.40, 1.25, 2}; return true;
    default: return false;
    }
}

// 突入の加熱 W/cm²（conv: 対流、rad: 空気の放射）と、シールドの表面の温度 K
struct EntryHeat { double conv = 0, rad = 0, wall = 0; };
static EntryHeat EntryHeating(const EntryShape& s, double altKm, double speed) {   // speed: 空気に対する速さ m/s
    const AirTable& a = s.air == 0 ? AIR_EARTH : s.air == 1 ? AIR_MARS : s.air == 3 ? AIR_VENUS : AIR_TITAN;
    const double rho = AirAt(a, altKm);
    EntryHeat q;
    q.conv = (s.air == 1 ? 1.9027e-4 : s.air == 3 ? 1.896e-4 : 1.7415e-4) * std::sqrt(rho / s.rn) * speed * speed * speed * 1e-4;
    if (s.air == 0 && speed > 8800) {
        static const double V[] = {8800, 9000, 9250, 9500, 9750, 10000, 10250, 10500, 10750, 11000, 11500, 12000};
        static const double F[] = {0, 1.5, 4.3, 9.7, 19.5, 35, 55, 81, 115, 151, 238, 359};
        int k = 1;
        while (k < 11 && V[k] < speed) k++;
        const double f = F[k - 1] + (F[k] - F[k - 1]) * std::min(1.0, (speed - V[k - 1]) / (V[k] - V[k - 1]));
        q.rad = 4.736e4 * std::pow(s.rn, std::min(0.6, 1.072e6 * std::pow(speed, -1.88) * std::pow(rho, -0.325))) * std::pow(rho, 1.22) * f;
    }
    if (s.air == 3)   // 金星: Craig & Lyne (2005) の近似式（W/m² を W/cm² に）
        q.rad = (speed < 10028 ? 8.497e-63 * std::pow(speed, 18) : 2.195e-22 * std::pow(speed, 7.9)) * std::pow(rho, 1.2) * std::pow(s.rn, 0.49) * 1e-4;
    q.wall = std::pow((q.conv + q.rad) * 1e4 / (0.85 * 5.67e-8), 0.25);
    return q;
}

// 機体 i が時刻 t に受けている加熱（突入の形でなければ false）
static bool EntryHeatOf(const App& app, int i, int pm, EntryShape* s, EntryHeat* q) {
    if (!EntryShapeOf(pm, s)) return false;
    const Body& b = app.B[i];
    int k;
    double v;
    if (b.d.lander >= 0) {
        k = LanderWorld(app.B, b.d.lander);
        v = Len(LanderVelocity(app.B, b.d.lander, app.tDays)) * 1000;
    } else {
        k = B_EARTH;
        const V3 rel = b.pos - app.B[k].pos;
        if (Len(rel) > app.B[k].d.radius + 200) return false;
        int ref;
        V3 vel;
        if (b.d.apollo < 0) {   // 探査機（ボストーク 1 号）: 軌跡の差分から
            const double h = 0.5 / 86400;
            vel = (PosAt(app.B, i, app.tDays + h) - PosAt(app.B, k, app.tDays + h) - PosAt(app.B, i, app.tDays - h) + PosAt(app.B, k, app.tDays - h)) * (1 / (2 * h));
        } else vel = ApolloVel(app, i, app.tDays, &ref);
        if (ApolloFixedBody(b.d, app.tDays) < 0) vel = vel - ApolloSpinVel(app.B[k], rel);   // 慣性の区間: 地球と回る空気に対する速さへ
        v = Len(vel) / 86.4;
    }
    const double alt = Len(b.pos - app.B[k].pos) - app.B[k].d.radius;
    if (alt > (s->air == 2 ? 900 : 200)) return false;
    *q = EntryHeating(*s, std::max(0.0, alt), v);
    return q->conv + q->rad > 0.5;
}

// 熱い空気の見た目の明るさ（1 で昼の景色と同じくらい。換算は推定）。火星の二酸化炭素の光は赤外線と紫外線が主なので、目には弱い
static double EntryGlow(const EntryShape& s, const EntryHeat& q) {
    const double k = std::max(0.0, std::min(1.0, (q.conv + q.rad - 0.5) / 4));   // 光り始めをなめらかに
    return 1.1 * std::pow((q.conv * (s.air == 1 ? 0.10 : 0.3) + q.rad) / 20, 0.7) * k * k * (3 - 2 * k);
}

static void LoadReentry(App& app) {
    app.entryShader = LoadShaderFromMemory(GlslForPlatform(ENTRY_VS).c_str(), GlslForPlatform(ENTRY_FS).c_str());
    static const char* U[] = {"camP", "shape", "glow", "wall", "capCol", "wakeCol", "clock", "axX", "axY", "axZ"};
    for (int k = 0; k < 10; k++) app.locEntry[k] = GetShaderLocation(app.entryShader, U[k]);
}

// 突入の光を機体に重ねて描く（rel: カメラから見た機体の位置 km、q: 機体の向き）
static void DrawReentry(App& app, const EntryShape& s, const EntryHeat& h, V3 rel, Quaternion q) {
    const double g = EntryGlow(s, h);
    if (g < 0.004 && h.wall < 850) return;
    const Cam& c = app.cam;
    // 突入の座標（m）: 原点はシールドの先、+Z が後ろ（モデルの -Z）、X はモデルの X
    const V3 X = FromF(Vector3RotateByQuaternion({1, 0, 0}, q)), Z = FromF(Vector3RotateByQuaternion({0, 0, -1}, q)), Y = Cross(Z, X);
    const V3 o = rel - Z * (s.nose * 0.001);
    const double wake = s.r * (5 + 30 * std::min(1.0, g / 5));   // 尾の明るさが 1/e になる長さ
    const double len = wake * 4.2, half = s.r * 2.6 + len * 0.045;
    if (Dot(rel, c.fwd) < -len * 0.001) return;
    const float cam[3] = {(float)(-Dot(o, X) * 1000), (float)(-Dot(o, Y) * 1000), (float)(-Dot(o, Z) * 1000)};
    const float shape[4] = {(float)s.r, (float)(s.sag / s.r), (float)(s.end / s.r), (float)(s.rEnd / s.r)};
    const float glow[3] = {(float)g, (float)(wake / s.r), (float)(len / s.r)};
    // シールドの表面の赤熱（R・G・B。1600 K で昼の景色と同じくらいの明るさ）
    const float wall[3] = {(float)std::min(6.0, std::pow(h.wall / 1550, 11)), (float)std::min(4.5, 0.32 * std::pow(h.wall / 1650, 14)), (float)std::min(3.5, 0.18 * std::pow(h.wall / 1750, 19))};
    // 地球: 強いほど白く、弱いと桃〜橙。火星とタイタンはシアン（CN）の青紫が混じる
    const float w = (float)std::min(1.0, g / 4);
    const Vector3 cap = s.air == 0 ? Vector3Lerp({1.0f, 0.52f, 0.40f}, {1.0f, 0.74f, 0.56f}, w) : s.air == 1 || s.air == 3 ? Vector3{0.86f, 0.78f, 1.0f} : Vector3{0.66f, 0.46f, 1.0f};
    const Vector3 tail = s.air == 0 ? Vector3Lerp({1.0f, 0.38f, 0.20f}, {1.0f, 0.52f, 0.25f}, w) : s.air == 1 || s.air == 3 ? Vector3{0.95f, 0.58f, 0.62f} : Vector3{0.60f, 0.42f, 0.95f};
    // 流れの時刻: 時間を速めても筋が 1 フレームごとに飛んでちらつかないよう、1 フレームに進むのは 1/50 秒まで。止めている間は止まる
    static double flowT = 0, lastDays = app.tDays;
    flowT = std::fmod(flowT + std::max(-0.02, std::min(0.02, (app.tDays - lastDays) * 86400)) + 1000, 1000);
    lastDays = app.tDays;
    const float clock = (float)flowT;
    const Shader& sh = app.entryShader;
    SetPassProjection(c, 1e-5, 100);
    rlDisableDepthTest();
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    rlSetBlendFactors(0x0001, 0x0301, 0x8006);   // 1, 1 - 元の色, 足す（重なっても白飛びまでなめらかに）
    BeginBlendMode(BLEND_CUSTOM);
    BeginShaderMode(sh);
    SetShaderValue(sh, app.locEntry[0], cam, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, app.locEntry[1], shape, SHADER_UNIFORM_VEC4);
    SetShaderValue(sh, app.locEntry[2], glow, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, app.locEntry[3], wall, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, app.locEntry[4], &cap, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, app.locEntry[5], &tail, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, app.locEntry[6], &clock, SHADER_UNIFORM_FLOAT);
    const Vector3 ax[3] = {ToF(X), ToF(Y), ToF(Z)};
    for (int k = 0; k < 3; k++) SetShaderValue(sh, app.locEntry[7 + k], &ax[k], SHADER_UNIFORM_VEC3);
    // 光の入る箱の、カメラから見て奥の面だけ（中にカメラが入っても描ける）
    const float lo[3] = {(float)-half, (float)-half, (float)(-s.r * 1.2)}, hi[3] = {(float)half, (float)half, (float)len};
    rlBegin(RL_QUADS);
    for (int a = 0; a < 3; a++)
        for (int e = 0; e < 2; e++) {
            if (e ? cam[a] > hi[a] : cam[a] < lo[a]) continue;   // 手前の面
            const int u = (a + 1) % 3, v = (a + 2) % 3;
            for (int k = 0; k < 4; k++) {
                float p[3];
                p[a] = e ? hi[a] : lo[a];
                p[u] = k == 1 || k == 2 ? hi[u] : lo[u];
                p[v] = k >= 2 ? hi[v] : lo[v];
                const V3 w3 = o + (X * p[0] + Y * p[1] + Z * p[2]) * 0.001;
                rlVertex3f((float)w3.x, (float)w3.y, (float)w3.z);
            }
        }
    rlEnd();
    rlDrawRenderBatchActive();
    EndShaderMode();
    EndBlendMode();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
    rlEnableDepthTest();
}
