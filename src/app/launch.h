// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
#pragma once
// 探査機を打ち上げたロケット: MMX（H3 ロケット 10 号機、H3-24L）、はやぶさ2・あかつき・SLIM（H-IIA ロケット 26・17・47 号機、H2A202）、
// チャンドラヤーン 3 号（LVM3-M4）、マンガルヤーン（PSLV-C25、XL 型）、ボイジャー 1 号・2 号（タイタン IIIE・セントール）。軌跡は探査機の軌跡の始まりの打ち上げの区間
// （tools/probe_launch.py。発射台から第 2 段の第 1 回の燃焼停止までは JAXA の飛行計画）。ここでは時刻に応じたロケットの形、
// 向き、噴射、切り離した部品の動きを決める。
// 時刻は打ち上げからの秒（JAXA「H3 ロケット 10 号機による火星衛星探査機（MMX）の打上げについて」の表 2 の計画の値。
// JAXA は、実際の飛行は計画どおりで、MMX の分離は打ち上げの約 1 時間 11 分 13 秒後（計画は 12 秒後）と発表した。
// 分離はその値にする）。SRB-3 の燃焼の終わり（燃焼時間 約 110 秒）、切り離した部品の離れ方と回り方、MMX の分離の後の
// 向きの変え方は推定
struct LaunchDef {
    const char* probe;    // 探査機の英語名
    const char* liftoff;  // 打ち上げ "YYYYMMDDhhmmss"（UTC）
    double srbOut, srb1, srb2, fairing, meco, stage1, seli1, seco1, seli2, seco2, sep;
    int rocket = 0;       // 0: H3、1: H-IIA、2: LVM3、3: PSLV-XL、4: H-IIA（衛星 2 機の 4/4D-LC 型フェアリング）、5: タイタン IIIE・セントール、6: ボストーク（着地まで。LaunchModel がすべての形を決める）
    bool H2a() const { return rocket == 1 || rocket == 4; }
};
static const LaunchDef LAUNCHES[] = {
    {"MMX", "20261019194103", 110, 116, 118, 197, 292, 299, 312, 640, 3837, 4221, 4273},
    // H-IIA 26 号機・17 号機: JAXA と三菱重工の打上げ結果の実績値（17 号機の SRB-A の燃焼終了だけ計画値から。SRB-A 2 本は一緒に離れる）
    {"Hayabusa2", "20141203042204", 93, 107, 107, 251, 396, 404, 414, 680, 5966, 6211, 6441, 1},
    {"Akatsuki", "20100520215822", 114, 124, 124, 262, 392, 400, 410, 692, 1357, 1585, 1649, 1},
    // H-IIA 47 号機: 三菱重工の打上げシーケンスの実測値（速報）。fairing は上のフェアリング
    {"SLIM", "20230906234211", 92, 106, 106, 247, 395, 403, 413, 798, 2686, 2803, 2853, 4},
    // LVM3-M4: ISRO の打ち上げ資料の計画値に 0.9875 を掛けたもの（公開されている軌跡が、計画の時刻より 約 1 % 早く進んだ道に合うため）。
    // srbOut・srb1: S200 の燃焼の終わり（推定）と切り離し、meco・stage1: L110 の停止と切り離し、seli1〜seco1: C25 の燃焼
    {"Chandrayaan-3", "20230714090517", 122, 125.4, 125.4, 192.5, 301, 301.7, 304.1, 942.5, 1e9, 1e9, 957.3, 2},
    // PSLV-C25: ISRO の打ち上げ資料の計画値。打ち上げの秒は、公開されている軌跡に合う値を推定。srbOut・srb1: 地上で点火した補助ロケット 4 本の
    // 燃焼の終わり（燃焼時間 約 50 秒）と切り離し、srb2: 空中で点火した 2 本の切り離し、meco・stage1: 第 1 段の燃焼の終わり（推定）と切り離し、
    // seli1〜seco1: 第 3 段の燃焼（終わりは推定）、seli2〜seco2: 第 4 段の燃焼
    {"Mars Orbiter Mission", "20131105090830", 50, 70, 92.04, 201.75, 108, 112.75, 265.94, 378, 2100.5, 2619.72, 2656.72, 3},
    // タイタン IIIE・セントール: 実績の時刻（1 号は飛行データ報告書 TC-6、2 号は JPL Publication 83-53）。srb1・srb2: 固体ロケットの切り離し、
    // meco・stage1: 第 1 段の停止と切り離し（同時に第 2 段が点く）、seli・seco: セントールの 2 回の噴射、sep: 推進モジュールの切り離し。
    // 第 2 段と推進モジュールの時刻は TITAN_TIMES
    {"Voyager 1", "19770905125601", 118, 123.2, 123.2, 272.2, 262.2, 262.2, 484.6, 594.0, 3199.8, 3535.3, 4445.0, 5},
    {"Voyager 2", "19770820142944", 117, 121.9, 121.9, 267.0, 254.9, 254.9, 480.0, 580.6, 3149.7, 3487.7, 4397.0, 5},
    // ボストーク 1 号: 公表されている実績の時刻。seli1・seco1: 第 3 段の燃焼、seli2・seco2: 帰還の逆噴射。残りは VOS_TIMES。2 つ目は脱出の後の空のカプセル
    {"Vostok 1", "19610412060700", 119, 119.3, 119.3, 154, 298.5, 299, 299, 676, 4728.5, 4768.5, 1e9, 6},
    {"Vostok 1 Capsule", "19610412060700", 119, 119.3, 119.3, 154, 298.5, 299, 299, 676, 4728.5, 4768.5, 1e9, 6},
    // スプートニク 1 号: 公表されている実績の時刻。衛星の分離は SPUT_SEP（sputnik.h）
    {"Sputnik 1", "19571004192834", 116.4, 116.4, 116.4, 1e9, 295.4, 270, 295.4, 1e9, 1e9, 1e9, 1e9, 8},
    // スペースシャトル コロンビア（STS-1）: 固体ロケットの切り離しと主エンジンの停止は実測、噴射は計画（NASA）。seli1〜は OMS-1 と 2
    {"Columbia STS-1", "19810412120004", 126, 132, 132, 1e9, 514, 532, 634, 720, 2642, 2717, 1e9, 7},
};
// STS-1 の残りの時刻: 貨物室の扉を開く・閉じる（計画）、OMS-3・OMS-4・軌道離脱の噴射、車輪を出す（目安）、主脚の接地
static const struct { double open, close, oms3, oms3e, oms4, oms4e, deorbit, deorbitE, gear, touch; } STS_TIMES = {6300, 181920, 22846, 22886, 25532, 25571, 192480, 192640, 195628, 195647};
// ボストーク 1 号の残りの時刻（打ち上げからの秒）: 第 3 段との分離、逆噴射の向きへ回り始める、機械船の分離、焦げた姿にする（目安）、脱出、カプセルの
// 減速用と主のパラシュート（計算）とその着地、ガガーリンの主パラシュート（計算）と着地
// 脱出はカプセルの軌跡の始まり（5847.4 秒）のすぐ後にして、ガガーリンに替わるコマで必ずカプセルも描く
static const struct { double sep, turn, module, burnt, eject, drogue, chute, capLand, gChute, gLand; } VOS_TIMES = {688, 2640, 5310, 5560, 5847.41, 5868.9, 5904.7, 6145.2, 5895, 6360.1};
#include "../sts1_attitude.h"
static bool VosCapsule(const LaunchDef& l) { return l.rocket == 6 && l.probe[8] != 0; }
// タイタン IIIE の残りの時刻: 第 1 段の点火（固体ロケットの燃え終わる前）、第 2 段の停止と切り離し、セントールとの分離、推進モジュールの噴射
struct TitanTimes { double s1on, s2off, s2jett, centaur, pmOn, pmOff; };
static const TitanTimes TITAN_TIMES[2] = {{112.1, 469.9, 474.1, 3705.2, 3722.2, 3767.3}, {110.7, 462.7, 468.4, 3657.7, 3673.7, 3715.7}};
// LVM3 の L110 の点火（S200 の燃焼の途中）。PSLV の空中で点火する補助ロケットの燃焼、第 2 段の点火と切り離し、第 3 段の切り離し
static const double LVM3_L110_ON = 106.75, PSLV_AIR_ON = 25.04, PSLV_AIR_OFF = 75, PSLV_PS2_ON = 112.95, PSLV_PS2_OFF = 264.74, PSLV_PS3_OFF = 583.6;
// H-IIA 47 号機: XRISM の分離（実測値）と、SLIM を覆う下のフェアリングを開く時刻（公開されていないので、XRISM の分離の 1 分後と推定）
static const double H2D_XRISM_SEP = 849, H2D_LOWER_OPEN = 909;
static const int LAUNCH_COUNT = (int)(sizeof LAUNCHES / sizeof LAUNCHES[0]);
static const TitanTimes& TitanOf(const LaunchDef& l) { return TITAN_TIMES[std::strcmp(l.probe, "Voyager 2") == 0]; }
static double LaunchT0(const LaunchDef& l) {
    return ParseDateDigits(std::string(l.liftoff, 12)) + std::atoi(l.liftoff + 12) / 86400.0;
}
// 機体 i の打ち上げ（無ければ -1）
static int LaunchOf(const App& app, int i) {
    if (i < 0 || i >= (int)app.B.size()) return -1;
    for (int k = 0; k < LAUNCH_COUNT; k++)
        if (std::strcmp(app.B[i].d.en, LAUNCHES[k].probe) == 0) return k;
    return -1;
}
// 打ち上げからの秒 s の機体の形（探査機が離れた後は -1）
static int LaunchModel(const LaunchDef& l, double s) {
    if (s >= l.sep) return -1;
    if (l.rocket == 6) {
        const auto& v = VOS_TIMES;
        if (VosCapsule(l)) return s >= v.drogue && s < v.chute ? PM_VOSTOK_DROGUE : s >= v.chute && s < v.capLand ? PM_VOSTOK_CHUTE : PM_VOSTOK_BURNT_OPEN;
        return s < l.srb1 ? PM_VOSTOK_K : s < l.fairing ? PM_VOSTOK_K_CORE : s < l.stage1 ? PM_VOSTOK_K_OPEN : s < v.sep ? PM_VOSTOK_K_S3 : s < v.module ? PM_VOSTOK : s < v.burnt ? PM_VOSTOK_BALL
             : s < v.eject ? PM_VOSTOK_BURNT : s < v.gChute ? PM_GAGARIN_FALL : s < v.gLand ? PM_GAGARIN_CHUTE : PM_GAGARIN;
    }
    if (l.rocket == 8) return s < l.srb1 ? PM_SPUT_K : s < SPUT_SEP ? PM_SPUT_K_CORE : PM_SPUTNIK;
    if (l.rocket == 7) return s < l.srb1 ? PM_STS_STACK : s < l.stage1 ? PM_STS_ASCENT : s >= STS_TIMES.open && s < STS_TIMES.close ? PM_STS_OPEN : s >= STS_TIMES.gear ? PM_STS_GEAR : PM_STS_ORB;
    if (l.rocket == 1) return s < l.srb1 ? PM_H2A : s < l.fairing ? PM_H2A_CORE : s < l.stage1 ? PM_H2A_CORE_OPEN : PM_H2A_STAGE2;
    if (l.rocket == 4) return s < l.srb1 ? PM_H2D : s < l.fairing ? PM_H2D_CORE : s < l.stage1 ? PM_H2D_CORE_OPEN : s < H2D_XRISM_SEP ? PM_H2D_S2X : s < H2D_LOWER_OPEN ? PM_H2D_S2L : PM_H2D_S2;
    if (l.rocket == 2) return s < l.srb1 ? PM_LVM3 : s < l.fairing ? PM_LVM3_CORE : s < l.stage1 ? PM_LVM3_CORE_OPEN : PM_LVM3_C25;
    if (l.rocket == 3) return s < l.srb1 ? PM_PSLV : s < l.srb2 ? PM_PSLV_AIRLIT : s < l.stage1 ? PM_PSLV_CORE : s < l.fairing ? PM_PSLV_S2 : s < PSLV_PS2_OFF ? PM_PSLV_S2_OPEN : s < PSLV_PS3_OFF ? PM_PSLV_S3 : PM_PSLV_PS4;
    if (l.rocket == 5) {
        const TitanTimes& c = TitanOf(l);
        return s < l.srb1 ? PM_TITAN : s < l.stage1 ? PM_TITAN_CORE : s < l.fairing ? PM_TITAN_S2 : s < c.s2jett ? PM_TITAN_S2_OPEN : s < c.centaur ? PM_TITAN_CENTAUR : PM_TITAN_PM;
    }
    if (s < l.srb1) return PM_H3;
    if (s < l.srb2) return PM_H3_2SRB;
    if (s < l.fairing) return PM_H3_CORE;
    if (s < l.stage1) return PM_H3_CORE_OPEN;
    return PM_H3_STAGE2;
}
// 太陽電池をたたんだ探査機の形と、ロケットの中での向き（底をロケットの底（+Z）へ。MMX は +Y が主エンジンの側。はやぶさ2 と
// あかつき、チャンドラヤーン 3 号、マンガルヤーン、ボイジャーは初めから +Z が底。SLIM は頭の輪で載り、エンジン（+Z）が上）
static int LaunchPayload(const LaunchDef& l) {
    if (l.rocket == 5) return PM_VOYAGER_STOWED;
    if (l.rocket == 4) return PM_SLIM;
    if (l.rocket >= 2) return l.rocket == 2 ? PM_CH3_STACK : PM_MOM_STOWED;
    return l.rocket == 0 ? PM_MMX_STOWED : std::strcmp(l.probe, "Akatsuki") == 0 ? PM_AKATSUKI_STOWED : PM_HAYABUSA2_STOWED;
}
static Quaternion LaunchPayloadRot(const LaunchDef& l) { return l.rocket == 0 ? QuaternionFromAxisAngle({1, 0, 0}, PI / 2) : l.rocket == 4 ? QuaternionFromAxisAngle({1, 0, 0}, PI) : QuaternionIdentity(); }
// 探査機が外から見える（フェアリングを捨てた後。SLIM は下のフェアリングを開いた後）
static bool LaunchPayloadSeen(const LaunchDef& l, double s) { return l.rocket < 6 && s >= (l.rocket == 4 ? H2D_LOWER_OPEN : l.fairing); }
static const double LAUNCH_TURN = 120;   // 探査機がロケットから離れた後、普段の向きへ回る秒（推定）

// 機体の地球中心の位置と速度（km, km/s）
static void LaunchState(const App& app, int i, double t, V3* r, V3* v) {
    const double h = 0.5 / 86400;
    *r = PosAt(app.B, i, t) - PosAt(app.B, B_EARTH, t);
    *v = (PosAt(app.B, i, t + h) - PosAt(app.B, B_EARTH, t + h) - PosAt(app.B, i, t - h) + PosAt(app.B, B_EARTH, t - h)) * (1.0 / (2 * h * 86400));
}
// ボストーク 1 号が第 3 段から離れた後の向き。軌道では向きを保つ装置を使わずゆっくり回り（1 秒に 0.1° は推定）、逆噴射の前に、減速に必要な向き（軌道の
// 計算から。太陽の反対から 18°）に合わせる。噴射の後は 1 秒に 30° で回る。パラシュートの下では上を向く
// 大気に入ると、重い側を前にした振り子のように揺れながら回転が弱まり、FALL から 2 分ほどで落ち着く（揺れの周期 25 秒と弱まり方は推定）。
// 揺れは「風に対する角度」1 つで表すので、何回転していても、向きは途切れずにつながる
static const double VOS_FALL = 5450;   // 揺れに変わる時刻（高さ 約 95 km）
static Quaternion VostokPose(const App& app, int i, const LaunchDef& l, double t, double s) {
    const Body& E = app.B[B_EARTH];
    if (VosCapsule(l) && s > VOS_TIMES.capLand) { s = VOS_TIMES.capLand; t = LaunchT0(l) + s / 86400; }   // 着地した後は、そのままの向き
    // 速度は前後 0.5 秒の位置から出すので、脱出の瞬間（カプセルの軌跡の始まりで、ガガーリンの軌跡の曲がり目）をまたがない時刻で見る
    const double te = LaunchT0(l) + VOS_TIMES.eject / 86400, dt = 0.6 / 86400;
    V3 r, v;
    LaunchState(app, i, VosCapsule(l) ? std::max(t, te + dt) : s < VOS_TIMES.eject ? std::min(t, te - dt) : t, &r, &v);
    if (!VosCapsule(l) && s >= VOS_TIMES.eject) { const V3 up = Norm(r); return QuatFromBasis(up, Norm(Cross(E.pole, up))); }
    const V3 F0 = EclToRender(-0.79336, -0.56753, -0.22021);
    auto spin = [&](double x) {   // 軌道での回転の角度（度）
        double a = 0;
        if (x < VOS_TIMES.turn) { const double d = VOS_TIMES.turn - x; a = -0.1 * d * d / (d + 120); }
        if (x > l.seco2) { const double d = x - l.seco2; a = 30 * d * d / (d + 2); }
        return std::fmod(a, 360);
    };
    const Quaternion q0 = QuatFromBasis(F0, Y_UP);
    if (s < VOS_FALL) return QuaternionMultiply(q0, QuaternionFromAxisAngle({1, 0, 0}, (float)(spin(s) * DEG)));
    // 風下（大気に対する速度の反対。パラシュートで遅くなると真上）
    auto lee = [&](const V3& p, const V3& vel) {
        const V3 up = Norm(p), vg = vel - Cross(E.pole * (2 * PI / (E.d.rotPeriod * 86400)), p);
        const double speed = Len(vg), k = ApolloSmooth((speed - 0.03) / 0.05);
        return speed > 1e-6 ? Norm(vg * (-k / speed) + up * (1 - k)) : up;
    };
    const V3 X0 = Norm(Cross(F0, Y_UP)), back = lee(r, v);   // X0: 回転の軸
    double y = 0;
    if (s < 5800) {
        V3 r1, v1;
        LaunchState(app, i, LaunchT0(l) + VOS_FALL / 86400, &r1, &v1);
        const V3 b1 = lee(r1, v1), c1 = Norm(b1 - X0 * Dot(b1, X0)), U0 = Cross(X0, Norm(F0));
        const double a = spin(VOS_FALL) * DEG;
        const V3 f1 = Norm(F0) * std::cos(a) + U0 * std::sin(a);
        const double y0 = std::atan2(Dot(f1, Cross(X0, c1)), Dot(f1, c1)), w = 0.25, g = 0.04, x = s - VOS_FALL, y1 = y0 > 1 ? y0 - 2 * PI : y0;
        y = std::exp(-g * x) * (y1 * std::cos(w * x) + (30 * DEG + g * y1) / w * std::sin(w * x));
    }
    const V3 X = Norm(X0 - back * (Dot(X0, back) * ApolloSmooth((s - VOS_FALL) / 150))), c = Norm(back - X * Dot(back, X)), f = c * std::cos(y) + Cross(X, c) * std::sin(y);
    return QuatFromBasis(f, Cross(X, f));
}
// STS-1 の向き: 表（sts1_attitude.h）の四元数を時刻で補間し、その時の地面か軌道の向きに合わせる
static Quaternion Sts1Pose(const App& app, int i, const LaunchDef& l, double t) {
    const double s = std::max(0.0, (t - LaunchT0(l)) * 86400);
    int k = 1, hi = STS1_ATT_N - 1;
    while (k < hi) { const int m = (k + hi) / 2; if (STS1_ATT[m].s < s) k = m + 1; else hi = m; }
    const Sts1Att &a = STS1_ATT[k - 1], &b = STS1_ATT[k];
    const double u = std::max(0.0, std::min(1.0, (s - a.s) / (b.s - a.s)));
    const float w = a.f != b.f ? 0 : (float)(a.f && b.s - a.s > 20 ? ApolloSmooth(u) : u), sa = a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z < 0 ? -1.0f : 1.0f;
    const double an = std::acos(std::min(1.0, (double)std::fabs(a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z)));   // 系が変わる所は補間しない
    const float ka = an < 0.02 ? 1 - w : (float)(std::sin((1 - w) * an) / std::sin(an)), kb = sa * (an < 0.02 ? w : (float)(std::sin(w * an) / std::sin(an)));
    const Quaternion q = QuaternionNormalize({a.x * ka + b.x * kb, a.y * ka + b.y * kb, a.z * ka + b.z * kb, a.w * ka + b.w * kb});
    const Body& E = app.B[B_EARTH];
    V3 r, v;
    if (s > 0.6) LaunchState(app, i, t, &r, &v); else r = PosAt(app.B, i, t) - PosAt(app.B, B_EARTH, t);
    const V3 up = Norm(r + E.pole * (Dot(r, E.pole) * (1 / 0.99330562 - 1))), D = up * -1;
    V3 F = a.f ? Norm(v - up * Dot(v, up)) : Norm(E.pole - up * Dot(E.pole, up)), R = Cross(D, F);
    auto at = [&](Vector3 e) { const Vector3 p = Vector3RotateByQuaternion(e, q); return F * p.x + R * p.y + D * p.z; };
    return QuatFromBasis(at({1, 0, 0}), at({0, 0, -1}));
}
// ロケットの向き（-Z が前）: 地面に対して進む向き（発射台では真上）。第 2 段の第 1 回の燃焼の間に、慣性の速度の向きへ移す
// （大気の外では向きは地面と関係ないので。噴射の間の実際の姿勢の決まりは公開されていないので目安）。上は地球の北へ
static Quaternion LaunchPose(const App& app, int i, const LaunchDef& l, double t) {
    const Body& E = app.B[B_EARTH];
    if (l.rocket == 7) return Sts1Pose(app, i, l, t);
    // 発射台で待つ間は真上（速度からは決めない。軌跡の始まりの時刻では、その前の位置が無いので速度が正しく出ない）
    if (t <= LaunchT0(l)) return QuatFromBasis(Norm(PosAt(app.B, i, t) - PosAt(app.B, B_EARTH, t)), E.pole);
    V3 r, v;
    LaunchState(app, i, t, &r, &v);
    V3 up = Norm(r), w = E.pole * (2 * PI / (E.d.rotPeriod * 86400));
    V3 vg = v - Cross(w, r);
    double s = (t - LaunchT0(l)) * 86400;
    if (l.rocket == 6 && s > VOS_TIMES.sep) {
        const double k = ApolloSmooth((s - VOS_TIMES.sep) / 120);
        const Quaternion q = VostokPose(app, i, l, t, s);
        return k >= 1 ? q : QuaternionSlerp(LaunchPose(app, i, l, LaunchT0(l) + (VOS_TIMES.sep - 0.5) / 86400), q, (float)k);
    }
    if (l.rocket == 8) {   // スプートニク: 地面に対する向きから、切り離しまでに慣性の速度の向きへ。離れた後は、ゆっくり転がる（1 分に 2 回は推定）
        if (s > SPUT_SEP) {
            const Quaternion q = LaunchPose(app, i, l, LaunchT0(l) + SPUT_SEP / 86400);
            const double x = s - SPUT_SEP, a = 12 * DEG * (x - 20 * (1 - std::exp(-x / 20)));
            return QuaternionMultiply(QuaternionFromAxisAngle(Vector3Normalize({0.35f, 0.9f, 0.25f}), (float)std::fmod(a, 2 * PI)), q);
        }
        const double f = ApolloSmooth((s - 150) / 120);
        return QuatFromBasis(Len(vg) < 1e-3 ? up : Norm(vg) * (1 - f) + Norm(v) * f, E.pole);
    }
    double f = ApolloSmooth((s - l.seli1) / (l.seco1 - l.seli1));
    V3 dir = Len(vg) < 1e-3 ? up : Norm(vg) * (1 - f) + Norm(v) * f;
    return QuatFromBasis(Len(dir) > 1e-9 ? dir : up, E.pole);
}

// 旅のカメラ: 形 model の真ん中（原点から機体の底の向きへ m）と半分の長さ m（推定の形の寸法から）
static void LaunchFrame(int model, double* mid, double* half) {
    switch (model) {
    case PM_H3: case PM_H3_2SRB: case PM_H3_CORE: *mid = 18.8; *half = 31.5; return;   // フェアリングの先 -12.7 m から機体の底 +50.3 m
    case PM_H3_CORE_OPEN: *mid = 23.8; *half = 26.5; return;                           // MMX の上の端 -2.65 m から
    case PM_H3_STAGE2: *mid = 5.2; *half = 7.9; return;                                // LE-5B-3 の噴射口 +13.1 m まで
    case PM_H2A: case PM_H2A_CORE: *mid = 18.0; *half = 26.5; return;                  // フェアリングの先 -8.5 m から機体の底 +44.5 m
    case PM_H2A_CORE_OPEN: *mid = 21.8; *half = 22.7; return;
    case PM_H2A_STAGE2: *mid = 5.5; *half = 6.4; return;                               // LE-5B の噴射口 +11.9 m まで
    case PM_H2D: case PM_H2D_CORE: *mid = 15.9; *half = 28.6; return;                  // フェアリングの先 -12.7 m から
    case PM_H2D_CORE_OPEN: *mid = 16.3; *half = 28.2; return;                          // XRISM の上の端 -11.9 m から
    case PM_H2D_S2X: *mid = 0; *half = 11.9; return;
    case PM_H2D_S2L: *mid = 4.1; *half = 7.8; return;
    case PM_H2D_S2: *mid = 5.0; *half = 6.9; return;                                   // SLIM のエンジン -2.0 m から
    case PM_LVM3: case PM_LVM3_CORE: *mid = 15.1; *half = 21.8; return;                // フェアリングの先 -6.6 m から機体の底 +36.8 m
    case PM_LVM3_CORE_OPEN: *mid = 16.3; *half = 18.9; return;
    case PM_LVM3_C25: *mid = 7.6; *half = 10.3; return;                                // CE-20 の噴射口 +17.9 m まで
    case PM_PSLV: case PM_PSLV_AIRLIT: case PM_PSLV_CORE: *mid = 18.0; *half = 22.2; return;   // フェアリングの先 -4.2 m から機体の底 +40.2 m
    case PM_PSLV_S2: *mid = 8.5; *half = 12.7; return;                                 // 第 2 段の噴射口 +21.2 m まで
    case PM_PSLV_S2_OPEN: *mid = 10.0; *half = 11.2; return;
    case PM_PSLV_S3: *mid = 4.3; *half = 5.7; return;
    case PM_PSLV_PS4: *mid = 1.5; *half = 3.2; return;
    case PM_TITAN: case PM_TITAN_CORE: *mid = 17.1; *half = 24.4; return;              // フェアリングの先 -7.3 m から機体の底 +41.5 m
    case PM_TITAN_S2: *mid = 8.0; *half = 15.3; return;                                // LR91 の噴射口 +23.2 m まで
    case PM_TITAN_S2_OPEN: *mid = 10.7; *half = 12.5; return;                          // ボイジャーの上の端 -1.7 m から
    case PM_TITAN_CENTAUR: *mid = 5.3; *half = 7.1; return;                            // RL10 の噴射口 +12.4 m まで
    case PM_TITAN_PM: *mid = 0.9; *half = 3.4; return;
    case PM_VOSTOK_K: case PM_VOSTOK_K_CORE: *mid = 15.4; *half = 19.2; return;        // フェアリングの先 -3.8 m から機体の底 +34.6 m
    case PM_SPUT_K: case PM_SPUT_K_CORE: *mid = 13.0; *half = 14.8; return;
    case PM_SPUTNIK: *mid = 0; *half = 1.5; return;
    case PM_VOSTOK_K_OPEN: *mid = 16.7; *half = 17.9; return;
    case PM_VOSTOK_K_S3: *mid = 2.7; *half = 4.0; return;
    case PM_VOSTOK: *mid = 1.1; *half = 2.4; return;
    case PM_VOSTOK_BALL: case PM_VOSTOK_BURNT: case PM_VOSTOK_BURNT_OPEN: *mid = 0; *half = 1.7; return;
    case PM_VOSTOK_DROGUE: *mid = -5.6; *half = 7.0; return;
    case PM_VOSTOK_CHUTE: *mid = -13; *half = 14.5; return;
    case PM_GAGARIN_FALL: *mid = -3.0; *half = 4.2; return;
    case PM_GAGARIN_CHUTE: *mid = -5.0; *half = 6.2; return;
    case PM_GAGARIN: *mid = 0; *half = 1.6; return;
    case PM_STS_STACK: *mid = -10.5; *half = 28; return;
    case PM_STS_ASCENT: *mid = -12; *half = 27; return;
    case PM_STS_ORB: case PM_STS_OPEN: case PM_STS_GEAR: *mid = -3.5; *half = 18.5; return;
    default: *mid = 0; *half = 0; return;
    }
}
// 旅のカメラの離れ方の倍率（普段の 32 m 離れた見方に掛ける。機体の長さの 1.5 倍離れる）と、見る点（原点から機体の底の
// 向きへ km）
static double LaunchCamK(const App& app, int i, double* mid) {
    *mid = 0;
    if (app.B[i].d.probeModel == PM_VENERA) return 3 * 4.0 * 0.001 / 0.0336;   // ベネラ 9 号の母船（端から端まで 6.7 m。切り離した直後の球と同じ）
    if (app.B[i].d.lander >= 0 && LANDERS[app.B[i].d.lander].kind == LK_VENERA) {   // ベネラ 9 号の着陸機: 機体と、開いたパラシュートの大きさに合わせる
        const LanderDef& L = LANDERS[app.B[i].d.lander];
        const double s = (app.tDays - L.t0) * 86400, a = s + 3,   // 傘が開く 3 秒前から離れ始め、切り離した傘が離れてから近づく
                     h = s < VENERA9_SEP + 400 ? 4.0 : a < L.ev[0] ? 1.7 : a < L.ev[1] ? 7.6 : s < L.ev[3] + 2 ? 13.5 : 1.45;
        *mid = -0.001 * (a < L.ev[0] ? 1.0 : a < L.ev[1] ? 5.5 : s < L.ev[3] + 2 ? 11.0 : 1.0);
        return 3 * h * 0.001 / 0.0336;
    }
    int k = LaunchOf(app, i);
    if (k < 0) return 1;
    const LaunchDef& l = LAUNCHES[k];
    const double s = (app.tDays - LaunchT0(l)) * 86400;
    int model = LaunchModel(l, s);
    if (l.rocket == 6 && s > VOS_TIMES.burnt) {   // 傘が開く 1.5 秒前から離れ始め、着地して傘が倒れるまで（6 秒）待って近づく
        float z0;
        const int next = LaunchModel(l, s + 1.5), prev = LaunchModel(l, s - 6);
        if (ChuteCutZ(next, &z0)) model = next;
        else if (ChuteCutZ(prev, &z0)) model = prev;
    }
    if (model < 0) return 1;
    double m, h;
    LaunchFrame(model, &m, &h);
    *mid = m * 0.001;
    return std::max(l.rocket == 6 || l.rocket == 8 ? 0.1 : 1.0, 3 * h * 0.001 / 0.0336);
}

// 切り離した部品: 切り離した時の機体の位置と速度から、地球の重力だけで（ArtemisFree）。部品の形は機体と同じ座標なので、
// 機体の向き q0 に、部品の重心 cm のまわりの回転を重ねて置く（ArtemisPlace）
struct LaunchPart {
    int pm;
    double s, show;       // 切り離す秒、描く長さ（秒）
    float rotZ;           // 形を機体の軸のまわりに回す角度（SRB-3 の 4 本、フェアリングの 2 枚）
    V3 cm;                // 部品の回る中心（重心。フェアリングは下の端。機体の座標 m、rotZ で回す前）
    V3 dv;                // 離れる速さ m/s（機体の座標。rotZ で回す前）
    V3 spinAxis;          // 回る軸（機体の座標。rotZ で回す前）
    double spin;          // 回る速さ °/s
};
// SRB-3: 推力の無くなった 2 本ずつが外へ秒速 5 m で離れ、先端を外へ 1 秒に 3° 倒れる。フェアリング: 2 枚が外へ秒速 4 m で
// 離れ、下の端のまわりに 1 秒に 20° 開く。第 1 段: 後ろへ秒速 1 m。第 2 段: MMX を前へ押し出した分、後ろへ秒速 0.5 m
// （どれも推定。アルテミスの部品と同じ考え方）
static std::vector<LaunchPart> LaunchParts(const LaunchDef& l) {
    std::vector<LaunchPart> v;
    if (l.H2a()) {   // H-IIA: SRB-A 2 本（+Y と -Y の側）。離れ方は H3 と同じ推定
        const bool dual = l.rocket == 4;
        for (int k = 0; k < 2; k++) {
            v.push_back({PM_H2A_SRB, l.srb1, 40, (float)(PI * k), V3(0, H2A_SRB_R, H2Z(7.5f)), V3(0, 5, 0), V3(-1, 0, 0), -3});
            v.push_back({dual ? PM_H2D_FAIRING : PM_H2A_FAIRING, l.fairing, 40, (float)(PI * k), V3(2.03, 0, H2Z(dual ? H2D_LOW : H2A_FAIR)), V3(4, 0, 0), V3(0, 1, 0), -20});
            if (dual) v.push_back({PM_H2D_LOWER, H2D_LOWER_OPEN, 60, (float)(PI * k), V3(2.03, 0, H2Z(H2A_FAIR)), V3(1.5, 0, 0), V3(0, 1, 0), -8});
        }
        v.push_back({PM_H2A_STAGE1, l.stage1, 60, 0, V3(0, 0, H2Z(16.0f)), V3(0, 0, 1), V3(1, 0, 0), 0.5});
        if (dual) {   // XRISM は秒速 1 m で前へ、下のフェアリングの上の円すいは秒速 0.6 m で前へ（XRISM に追いつかない。推定）
            v.push_back({PM_XRISM, H2D_XRISM_SEP, 300, 0, V3(0, 0, H2Z(52.0f)), V3(0, 0, -1), V3(1, 0, 0), 0});
            v.push_back({PM_H2D_CONE, H2D_LOWER_OPEN, 60, 0, V3(0, 0, H2Z(47.7f)), V3(0, 0, -0.6), V3(1, 0, 0), 0.5});
        }
        v.push_back({dual ? PM_H2D_S2 : PM_H2A_STAGE2, l.sep, 300, 0, V3(0, 0, H2Z(37.0f)), V3(0, 0, 0.5), V3(1, 0, 0), 0.2});
        return v;
    }
    if (VosCapsule(l)) return v;
    if (l.rocket == 7) {   // 固体ロケットは小さなロケットで外と下へ、タンクは下へ離れて、ゆっくり回る（離れ方は推定）
        for (int e = -1; e <= 1; e += 2) v.push_back({e > 0 ? PM_STS_SRB_R : PM_STS_SRB_L, l.srb1, 60, 0, V3(STS_SRB_X * e, STS_TANK_Y, -4), V3(6 * e, -5, 2), V3(0.6, e, 0), -4.0 * e});
        v.push_back({PM_STS_TANK, l.stage1, 240, 0, V3(0, STS_TANK_Y, -14), V3(0, -1.2, 0), V3(1, 0, 0), 0.6});
        return v;
    }
    if (l.rocket == 8) {   // スプートニク: 衛星はばねで押し出され、覆いは前の横へ離れる（速さは推定）
        for (int k = 0; k < 4; k++) v.push_back({PM_SPUT_BOOSTER, l.srb1, 40, (float)(PI / 2 * k), V3(VOS_BR, 0, SpZ(6.0f)), V3(5, 0, 0), V3(0, 1, 0), -9});
        v.push_back({PM_SPUT_CORE, SPUT_SEP, 400, 0, V3(0, 0, SpZ(12.0f)), V3(0, 0, 2.5), V3(1, 0, 0), 0.3});
        v.push_back({PM_SPUT_NOSE, SPUT_SEP, 120, 0, V3(0, 0, -0.6), V3(2.2, 0, -3.0), V3(0, 1, 0), 12});
        return v;
    }
    if (l.rocket == 6) {   // ボストーク: 4 本の補助ロケットが先を外へ開いて離れる。離れ方はほかの機体と同じ推定
        for (int k = 0; k < 4; k++) v.push_back({PM_VOSTOK_BOOSTER, l.srb1, 40, (float)(PI / 2 * k), V3(VOS_BR, 0, VoZ(6.0f)), V3(5, 0, 0), V3(0, 1, 0), -9});
        for (int k = 0; k < 2; k++) v.push_back({PM_VOSTOK_FAIRING, l.fairing, 40, (float)(PI * k), V3(1.3, 0, VoZ(31.45f)), V3(4, 0, 0), V3(0, 1, 0), -20});
        v.push_back({PM_VOSTOK_CORE, l.stage1, 60, 0, V3(0, 0, VoZ(12.0f)), V3(0, 0, 1.5), V3(1, 0, 0), 0.5});
        v.push_back({PM_VOSTOK_STAGE3, VOS_TIMES.sep, 300, 0, V3(0, 0, VoZ(30.0f)), V3(0, 0, 0.5), V3(1, 0, 0), 0.2});
        v.push_back({PM_VOSTOK_MODULE, VOS_TIMES.module, 120, 0, V3(0, 0, 1.9), V3(0, 0, 0.8), V3(1, 0, 0), 30});
        return v;
    }
    if (l.rocket == 2) {   // LVM3: S200 は計画では離すためのロケットで外へ押される。離れ方はほかの機体と同じ推定
        for (int k = 0; k < 2; k++) {
            const double a = k ? IND_NE : IND_SW, c = std::cos(a), n = std::sin(a);
            v.push_back({k ? PM_LVM3_S200B : PM_LVM3_S200, l.srb1, 40, 0, V3(c * LVM_S200_R, n * LVM_S200_R, LvZ(12.0f)), V3(5 * c, 5 * n, 0), V3(-n, c, 0), -3});
            const double f = IND_SE, fc = std::cos(f), fn = std::sin(f);
            v.push_back({PM_LVM3_FAIRING, l.fairing, 40, (float)(PI * k), V3(2.03 * fc, 2.03 * fn, LvZ(LVM_FAIR)), V3(4 * fc, 4 * fn, 0), V3(-fn, fc, 0), -20});
        }
        v.push_back({PM_LVM3_L110, l.stage1, 60, 0, V3(0, 0, LvZ(14.0f)), V3(0, 0, 1), V3(1, 0, 0), 0.5});
        v.push_back({PM_LVM3_C25, l.sep, 300, 0, V3(0, 0, LvZ(28.0f)), V3(0, 0, 0.5), V3(1, 0, 0), 0.2});
        return v;
    }
    if (l.rocket == 3) {   // PSLV: 補助ロケットは 4 本、2 本の順に外へ離れる
        for (int k = 0; k < 6; k++) {
            v.push_back({PM_PSLV_STRAP, k < 4 ? l.srb1 : l.srb2, 40, PslvStrapAngle(k), V3(PSLV_SO_R, 0, PsZ(6.5f)), V3(5, 0, 0), V3(0, 1, 0), -3});
        }
        for (int k = 0; k < 2; k++) {
            const double f = IND_SE, fc = std::cos(f), fn = std::sin(f);
            v.push_back({PM_PSLV_FAIRING, l.fairing, 40, (float)(PI * k), V3(1.45 * fc, 1.45 * fn, PsZ(PSLV_FAIR)), V3(4 * fc, 4 * fn, 0), V3(-fn, fc, 0), -20});
        }
        v.push_back({PM_PSLV_PS1, l.stage1, 60, 0, V3(0, 0, PsZ(9.0f)), V3(0, 0, 1.5), V3(1, 0, 0), 0.5});
        v.push_back({PM_PSLV_PS2, PSLV_PS2_OFF, 60, 0, V3(0, 0, PsZ(27.0f)), V3(0, 0, 1.5), V3(1, 0, 0), 0.5});
        v.push_back({PM_PSLV_PS3, PSLV_PS3_OFF, 120, 0, V3(0, 0, PsZ(33.0f)), V3(0, 0, 1), V3(1, 0, 0), 0.5});
        v.push_back({PM_PSLV_PS4, l.sep, 300, 0, V3(0, 0, PsZ(37.4f)), V3(0, 0, 0.5), V3(1, 0, 0), 0.2});
        return v;
    }
    if (l.rocket == 5) {   // タイタン IIIE: 離れ方はほかの機体と同じ推定。推進モジュールは秒速 0.5 m で後ろへ
        const TitanTimes& c = TitanOf(l);
        for (int k = 0; k < 2; k++) {
            const double a = TIT_N, f = TIT_N + PI / 2;
            v.push_back({PM_TITAN_SRM, l.srb1, 40, (float)(PI * k), V3(TIT_SRM_R * std::cos(a), TIT_SRM_R * std::sin(a), TiZ(12.0f)), V3(5 * std::cos(a), 5 * std::sin(a), 0), V3(-std::sin(a), std::cos(a), 0), -3});
            v.push_back({PM_TITAN_FAIRING, l.fairing, 40, (float)(PI * k), V3(1.6 * std::cos(f), 1.6 * std::sin(f), TiZ(TIT_FAIR)), V3(4 * std::cos(f), 4 * std::sin(f), 0), V3(-std::sin(f), std::cos(f), 0), -20});
        }
        v.push_back({PM_TITAN_STAGE1, l.stage1, 60, 0, V3(0, 0, TiZ(10.0f)), V3(0, 0, 1.5), V3(1, 0, 0), 0.5});
        v.push_back({PM_TITAN_STAGE2, c.s2jett, 60, 0, V3(0, 0, TiZ(24.0f)), V3(0, 0, 1.5), V3(1, 0, 0), 0.5});
        v.push_back({PM_TITAN_CENTAUR_EMPTY, c.centaur, 300, 0, V3(0, 0, TiZ(33.0f)), V3(0, 0, 0.5), V3(1, 0, 0), 0.2});
        v.push_back({PM_TITAN_PM, l.sep, 300, 0, V3(0, 0, TiZ(39.5f)), V3(0, 0, 0.5), V3(1, 0, 0), 0.2});
        return v;
    }
    const float srbH = H3Z(7.5f);
    for (int k = 0; k < 4; k++) {
        double s = k % 2 == 0 ? l.srb1 : l.srb2;
        v.push_back({PM_H3_SRB, s, 40, (float)(PI / 2 * k), V3(H3_SRB_R * 0.7071, H3_SRB_R * 0.7071, srbH), V3(3.54, 3.54, 0),
                     V3(-0.7071, 0.7071, 0), -3});
    }
    for (int k = 0; k < 2; k++)
        v.push_back({PM_H3_FAIRING, l.fairing, 40, (float)(PI * k), V3(2.6, 0, H3Z(H3_FAIR)), V3(4, 0, 0), V3(0, 1, 0), -20});
    v.push_back({PM_H3_STAGE1, l.stage1, 60, 0, V3(0, 0, H3Z(18.0f)), V3(0, 0, 1), V3(1, 0, 0), 0.5});
    v.push_back({PM_H3_STAGE2, l.sep, 300, 0, V3(0, 0, H3Z(40.0f)), V3(0, 0, 0.5), V3(1, 0, 0), 0.2});
    return v;
}
// 時刻 t に見える部品（機体 i の打ち上げ）
// ボストーク 1 号: 今の傘を出してからの秒
static double VostokChuteAge(int pm, double s) {
    const auto& v = VOS_TIMES;
    return pm == PM_VOSTOK_DROGUE ? s - v.drogue : pm == PM_VOSTOK_CHUTE ? s - v.chute : pm == PM_GAGARIN_FALL ? s - v.eject : pm == PM_GAGARIN_CHUTE ? s - v.gChute : -1;
}
// ボストーク 1 号の外れた傘: 主パラシュートに替わる時に離れる減速用と、着地して倒れる主パラシュート（倒れ方は推定）
static void VostokChutePieces(const App& app, int i, const LaunchDef& l, double t, std::vector<ApolloPiece>* out) {
    const auto& v = VOS_TIMES;
    const bool cap = VosCapsule(l);
    const double t0 = LaunchT0(l), s = (t - t0) * 86400, e = 1e-3, sw = cap ? v.chute : v.gChute, land = cap ? v.capLand : v.gLand;
    const int small = cap ? PM_VOSTOK_DROGUE : PM_GAGARIN_FALL, big = cap ? PM_VOSTOK_CHUTE : PM_GAGARIN_CHUTE;
    double x = s - sw;
    if (x >= 0 && x < 25) out->push_back(LooseChute(small, AirDrift(app, i, B_EARTH, t0 + sw / 86400, t, 8, 0.5), LaunchPose(app, i, l, t0 + (sw - e) / 86400), x));
    x = s - land;
    if (x >= 0 && x < 600) {
        const double tO = t0 + land / 86400, h = 5.0 / 86400;
        const V3 r = PosAt(app.B, i, tO) - PosAt(app.B, B_EARTH, tO), r1 = PosAt(app.B, i, tO - h) - PosAt(app.B, B_EARTH, tO - h), up = Norm(r);
        V3 w = r - r1 - Cross(app.B[B_EARTH].pole, r) * (2 * PI * h / app.B[B_EARTH].d.rotPeriod);   // 流されていた向き
        w = w - up * Dot(w, up);
        w = Len(w) > 1e-3 ? Norm(w) : Norm(Cross(app.B[B_EARTH].pole, up));   // ほとんど流されていなければ東
        w = Cross(up, w);   // カメラを覆わない横の向きへ
        float z0 = 0;
        ChuteCutZ(big, &z0);
        Quaternion qe;
        ApolloPiece p = ChuteLayDown(app, i, tO, t, LaunchPose(app, i, l, tO - e / 86400), big, z0, cap ? 25 : 9, cap ? 8 : 5, cap ? 9 : 6, &w, &qe, SurfaceDist(app.B[B_EARTH], PosAt(app.B, i, t)) * 1000 - z0);
        p.cut = {z0, 1, 1, 2};
        out->push_back(p);
    }
}
static void LaunchPiecesAt(const App& app, int i, double t, std::vector<ApolloPiece>* out) {
    int k = LaunchOf(app, i);
    if (k < 0) return;
    const LaunchDef& l = LAUNCHES[k];
    double t0 = LaunchT0(l), s = (t - t0) * 86400;
    if (l.rocket == 6 && s > VOS_TIMES.eject) VostokChutePieces(app, i, l, t, out);
    if (s < 0 || s > l.sep + 400) return;
    for (const LaunchPart& p : LaunchParts(l)) {
        double ds = s - p.s;
        if (ds < 0 || ds > p.show) continue;
        double tp = t0 + p.s / 86400;
        // 切り離す時の機体の向き（探査機の分離は、その時のロケットの向き）
        Quaternion q0 = QuaternionMultiply(LaunchPose(app, i, l, tp), QuaternionFromAxisAngle({0, 0, 1}, p.rotZ));
        V3 dv = FromF(Vector3RotateByQuaternion(ToF(p.dv), q0)) * 0.001;
        V3 pos = ArtemisFree(app, i, tp, t, dv);
        Quaternion qr = QuaternionFromAxisAngle(ToF(p.spinAxis), (float)(p.spin * DEG * ds));
        out->push_back(ArtemisPlace(p.pm, pos, q0, p.cm, qr));
    }
}

