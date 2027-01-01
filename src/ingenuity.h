// 火星のヘリコプター インジェニュイティ: 機体の形（ship_model.h の GenProbeMesh から使う）と、初飛行の動き。
// 寸法は NASA の公表値（高さ 0.49 m、ローターの直径 1.21 m、胴体 13.6 × 19.5 × 16.3 cm、脚 38.4 cm、太陽電池 42.5 × 16.5 cm）と、
// NASA の 3D モデルから測った部品の高さ。形は自作。原点は足の裏の高さの真ん中、-Z が上、+Y が機首、単位 m
#pragma once
#include <algorithm>
#include <cmath>
#include "ingenuity_sites.h"

static const double HELI_T0 = 7778.815392998;                 // 離昇 2021-04-19 07:34:09.96 UTC（J2000 からの日数）
static const double HELI_LAND = 39.1;                         // 着地（離昇からの秒。NASA の飛行記録）
static const double HELI_FROM = -60, HELI_TO = 62;            // 旅で見せる間（離昇からの秒）
static const double HELI_DEPLOY = -15.4854 * 86400;           // 探査車から地面に降ろした時（4 月 4 日。離昇からの秒）
static const double HELI_LAT0 = 18.44486301, HELI_LON0 = 77.45101915, HELI_LAT1 = 18.44486374, HELI_LON1 = 77.45101959;
static const double HELI_HOVER = 3.25;                        // 静止の高さ m（飛行データの図）
static const double HELI_RPM = 2537;

inline double HeliSmooth(double x) { x = x < 0 ? 0 : x > 1 ? 1 : x; return x * x * (3 - 2 * x); }
// 足の裏の高さ m。上昇は 2 秒かけて秒速 1 m へ、降下は秒速 1 m のまま接地する
inline double HeliHeight(double s) {
    if (s <= 0 || s >= HELI_LAND) return 0;
    auto up = [](double t) { return t < 2 ? 0.25 * t * t : t < 3.75 ? t - 1 : t < 4.75 ? HELI_HOVER - 0.5 * (4.75 - t) * (4.75 - t) : HELI_HOVER; };
    const double left = HELI_LAND - s;   // 接地まで
    return std::min(up(s), left < 2.75 ? left : left < 3.75 ? HELI_HOVER - 0.5 * (3.75 - left) * (3.75 - left) : HELI_HOVER);
}
// 2 回目からの飛行の着陸地点のうち、s 秒にいる所。まだなら nullptr。2 回目からの飛行そのものは描かず、着陸の時刻に次の地点へ移す
inline const HeliSite* HeliSiteAt(double s) {
    const HeliSite *a = HELI_SITES, *e = a + sizeof HELI_SITES / sizeof HELI_SITES[0];
    const HeliSite* p = std::upper_bound(a, e, s, [](double x, const HeliSite& h) { return x < h.s; });
    return p == a ? nullptr : p - 1;
}
// 機首の方位（北から時計回り、度）: 11〜16 秒にその場で 95° 回る
inline double HeliHeading(double s) {
    if (const HeliSite* h = HeliSiteAt(s)) return h->yaw;
    return -90.48 + 95.0 * HeliSmooth((s - 11) / 5);
}
// 風（平均 3.5 m/s、南東 126° から）へ傾く角度（度）
inline double HeliTilt(double s) { return 2.5 * HeliSmooth(s / 3) * HeliSmooth((HELI_LAND - s) / 2.5); }
// ローターの回転の速さ（1 が毎分 2,537 回転）。回り始めと止まるまでの長さは推定。着地の 3 秒後に落とし始める
inline double HeliSpin(double s) { return s < 20 ? HeliSmooth((s + 20) / 12) : 1 - HeliSmooth((s - HELI_LAND - 3) / 9); }
// ローターの角度（回転数）。速さを積分したもの
inline double HeliTurns(double s) {
    auto I = [](double x) { x = x < 0 ? 0 : x; return x > 1 ? x - 0.5 : x * x * x - x * x * x * x / 2; };
    const double a = 12 * I((s + 20) / 12), b = 9 * I((s - HELI_LAND - 3) / 9);
    return (a - b) * HELI_RPM / 60;
}

static const float HELI_UP_Z = 0.437f, HELI_LO_Z = 0.340f;    // 上下のローターの高さ
static const Color HELI_DARK = {38, 38, 42, 255}, HELI_ALU = {176, 176, 180, 255}, HELI_FOIL = {176, 158, 126, 255};

inline Vector3 HeliP(float x, float y, float up) { return {x, y, -up}; }

// 羽根 2 枚: 付け根は細く、半径の 1/4 で最も幅が広く（約 12 cm）、先へ細くなる。dir: 回る向き（上から見て +1 が反時計回り）
inline void HeliBlades(ShipMeshBuilder& mb, float z, int dir) {
    static const float R[] = {0.050f, 0.085f, 0.120f, 0.160f, 0.220f, 0.300f, 0.380f, 0.460f, 0.530f, 0.580f, 0.600f, 0.605f};
    static const float C[] = {0.026f, 0.034f, 0.070f, 0.108f, 0.120f, 0.106f, 0.088f, 0.070f, 0.055f, 0.042f, 0.026f, 0.008f};
    const int n = sizeof R / sizeof R[0], m = 14;
    for (int b = 0; b < 2; b++) {
        std::vector<std::vector<Vector3>> P(n);
        std::vector<std::vector<Color>> K(n);
        const float sg = b ? -1.0f : 1.0f;
        for (int i = 0; i < n; i++) {
            const float tw = (22 - 16 * R[i] / 0.605f) * DEG2RAD;   // ねじり（付け根ほど立つ）
            for (int k = 0; k <= m; k++) {
                const float a = 2 * PI * k / m, u = 0.5f * cosf(a), t = 0.055f * sinf(a) * (1 - 0.55f * u) + 0.03f * (1 - 4 * u * u);
                const float x = (u - 0.15f) * C[i], h = t * C[i] * 0.9f + 0.0008f * sinf(a);
                const float c = cosf(tw), s = sinf(tw);
                P[i].push_back(HeliP(sg * R[i], sg * dir * -(x * c - h * s) , z + 0.012f * R[i] - x * s + h * c));
                const unsigned char g = (unsigned char)((i + k) % 2 ? 46 : 36);   // 炭素繊維の織り目
                K[i].push_back({g, g, (unsigned char)(g + 3), 255});
            }
        }
        mb.Grid(P, false, K, SM_METAL);
        mb.Tube(HeliP(sg * 0.014f, 0, z), HeliP(sg * 0.062f, 0, z), 0.0105f, 14, HELI_ALU, SM_METAL);   // 付け根の軸受け
        mb.Strut(HeliP(sg * 0.050f, dir * 0.020f, z - 0.005f), HeliP(sg * 0.030f, dir * 0.024f, z - 0.045f), 0.0022f, HELI_ALU, SM_METAL);   // 角度を変える棒
    }
    mb.Lathe(HeliP(0, 0, z), {0, 0, -1}, {{-0.014f, 0.004f}, {-0.014f, 0.019f}, {0.012f, 0.019f}, {0.016f, 0.014f}, {0.016f, 0.0005f}}, 28, HELI_DARK, SM_METAL);
}

inline void BuildIngenuity(ShipMeshBuilder& mb, int part) {   // 0: 機体、1: 上のローター、2: 下のローター、3・4: 回っている時の円
    if (part == 1) return HeliBlades(mb, HELI_UP_Z, 1);
    if (part == 2) return HeliBlades(mb, HELI_LO_Z, -1);
    if (part >= 3) {
        const float z = part == 3 ? HELI_UP_Z : HELI_LO_Z;
        mb.Lathe(HeliP(0, 0, z), {0, 0, -1}, {{0.001f, 0.06f}, {0.004f, 0.30f}, {0.0075f, 0.605f}}, 96, {66, 66, 70, 255}, SM_PLAIN);
        return;
    }
    // 胴体: 断熱のフィルムで包んだ箱。角を落とし、面を少しでこぼこにする
    {
        const int n = 48, rows = 9;
        std::vector<std::vector<Vector3>> P(rows);
        std::vector<std::vector<Color>> C(rows);
        static const float H[rows] = {0.142f, 0.142f, 0.147f, 0.175f, 0.205f, 0.235f, 0.262f, 0.268f, 0.268f}, W[rows] = {0.02f, 0.92f, 1, 1, 1, 1, 1, 0.93f, 0.02f};
        for (int i = 0; i < rows; i++)
            for (int k = 0; k <= n; k++) {
                const float a = 2 * PI * k / n, c = cosf(a), s = sinf(a), e = powf(powf(fabsf(c), 9) + powf(fabsf(s), 9), -1.0f / 9);
                const float w = W[i] * (1 + 0.014f * sinf(a * 7 + i * 1.9f) * sinf(i * 2.3f + a * 3));
                P[i].push_back(HeliP(c * e * 0.070f * w, s * e * 0.080f * w, H[i]));
                const float g = 0.90f + 0.10f * sinf(a * 11 + i * 2.7f);
                C[i].push_back({(unsigned char)(HELI_FOIL.r * g), (unsigned char)(HELI_FOIL.g * g), (unsigned char)(HELI_FOIL.b * g), 255});
            }
        mb.Grid(P, false, C, SM_METAL);
    }
    mb.Box(HeliP(0, 0, 0.274f), {0.085f, 0.088f, 0.005f}, HELI_DARK, SM_PLAIN);                      // 脚の付く炭素繊維の板
    mb.Box(HeliP(0, 0.052f, 0.140f), {0.040f, 0.020f, 0.003f}, HELI_DARK, SM_PLAIN);                 // 下を見るカメラと高度計
    for (int k = -1; k <= 1; k += 2) mb.Tube(HeliP(k * 0.020f, 0.052f, 0.140f), HeliP(k * 0.020f, 0.052f, 0.131f), 0.008f, 18, {20, 20, 24, 255}, SM_GLASS);
    mb.Tube(HeliP(0, 0.079f, 0.158f), HeliP(0, 0.088f, 0.154f), 0.009f, 18, {20, 20, 24, 255}, SM_GLASS);   // カラーのカメラ（斜め前）
    // 脚: 板の四隅から斜めに。付け根の関節、炭素繊維の管、足の皿
    for (int k = 0; k < 4; k++) {
        const float x = k & 1 ? 1.0f : -1.0f, y = k & 2 ? 1.0f : -1.0f;
        const Vector3 a = HeliP(x * 0.074f, y * 0.076f, 0.277f), j = HeliP(x * 0.100f, y * 0.102f, 0.268f), f = HeliP(x * 0.318f, y * 0.318f, 0.016f);
        mb.Tube(a, j, 0.0095f, 14, HELI_DARK, SM_METAL);
        mb.Tube(j, Vector3Lerp(j, f, 0.13f), 0.0105f, 14, HELI_ALU, SM_METAL);
        mb.Tube(Vector3Lerp(j, f, 0.12f), f, 0.0062f, 14, HELI_DARK, SM_METAL);
        const Vector3 t = HeliP(x * 0.340f, y * 0.340f, 0.0f);
        mb.Lathe(t, Vector3Normalize(Vector3Subtract(j, t)), {{0.000f, 0.0005f}, {0.001f, 0.017f}, {0.007f, 0.019f}, {0.030f, 0.0085f}, {0.046f, 0.0066f}}, 22, HELI_ALU, SM_METAL);
    }
    // 柱、上下のローターの角度を変える仕組み（斜板）とモーター
    mb.Tube(HeliP(0, 0, 0.279f), HeliP(0, 0, 0.480f), 0.0075f, 20, HELI_ALU, SM_METAL);
    for (const float z : {HELI_LO_Z, HELI_UP_Z}) {
        mb.Lathe(HeliP(0, 0, z), {0, 0, -1}, {{-0.060f, 0.008f}, {-0.060f, 0.021f}, {-0.050f, 0.024f}, {-0.040f, 0.024f}, {-0.036f, 0.016f}, {-0.026f, 0.016f}, {-0.024f, 0.008f}}, 30, HELI_ALU, SM_METAL);
        for (int k = 0; k < 3; k++) {
            const float a = 2 * PI * k / 3 + 0.4f;
            mb.Box(HeliP(cosf(a) * 0.026f, sinf(a) * 0.026f, z - 0.052f), {0.006f, 0.006f, 0.010f}, HELI_DARK, SM_PLAIN);
        }
    }
    for (int k = -1; k <= 1; k += 2) mb.Strut(HeliP(k * 0.011f, 0.004f, 0.285f), HeliP(k * 0.009f, 0.004f, 0.400f), 0.0016f, {150, 92, 52, 255}, SM_PLAIN);   // 電線
    // 太陽電池: 長い辺が左右。2 枚のうち前後に 3 列ずつ、真ん中に無線のアンテナ
    mb.Box(HeliP(0, 0, 0.4845f), {0.2125f, 0.0825f, 0.0022f}, {196, 168, 128, 255}, SM_PLAIN);
    for (int i = 0; i < 10; i++)
        for (int r = 0; r < 4; r++) {
            const float x = -0.189f + 0.042f * i, y = -0.0605f + 0.0403f * r;
            if ((r == 1 || r == 2) && (i >= 4 && i <= 5)) continue;
            mb.Box(HeliP(x, y, 0.4872f), {0.0196f, 0.0188f, 0.0009f}, {24, 26, 44, 255}, SM_GLASS);
        }
    mb.Tube(HeliP(0, 0, 0.486f), HeliP(0, 0, 0.494f), 0.012f, 20, {190, 150, 70, 255}, SM_METAL);
    mb.Strut(HeliP(0.022f, 0, 0.487f), HeliP(0.022f, 0, 0.560f), 0.0011f, HELI_ALU, SM_METAL);
}
