// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// Solar System Voyager — 実スケール太陽系 3D シミュレータ
//
//  * 単位: 距離 km / 速度 km/s / 時間 s（天体暦は日）
//  * 位置はすべて double で保持し、描画時にカメラ相対へ変換してから float にする
//  * 天体は「スケール空間」で描画する: 天体ごとに距離 100 単位へ縮小し、専用の near/far と
//    深度クリアで描画する（遠い順）。これで 30m の自機から数十億 km まで破綻なく描ける
//  * 惑星の位置は PC の時刻 (UTC) から J2000 軌道要素 + ケプラー方程式で計算する
// 円周率は倍精度の値で（raylib.h・raymath.h・rlgl.h は PI が無い時だけ単精度の 3.1415927 を定める。それだと角度・周期が
// 2.8e-8 だけ大きくなり、経過時間に比例してずれる。2026 年で地球の自転の角度が 約 0.1°、1 周 572 日の軌道の周期が 1.4 秒）
#define PI 3.14159265358979323846
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cmath>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cctype>
#include <future>
#include <map>
#include <set>
#include <string>
#include <thread>
#include <vector>
#ifndef _WIN32
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "embedded_assets.h"
#include "font_loader.h"
#include "platform_paths.h"
#include "shaders.h"
#include "ship_model.h"
#include "launch_site.h"
#include "own_ship.h"
#include "solar_data.h"
#include "vsop87_data.h"
#include "sound.h"

#ifdef _WIN32
#define SIM_GLAPI __stdcall
#else
#define SIM_GLAPI
#endif
extern "C" void SIM_GLAPI glClear(unsigned int mask);  // 深度だけをクリアするため直接呼ぶ
extern "C" void SIM_GLAPI glDrawArrays(unsigned int mode, int first, int count);   // 点の描画（rlgl には無い）
static const unsigned int GL_POINTS_MODE = 0x0000;
static const unsigned int GL_DEPTH_BIT = 0x00000100;

#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
// ブラウザ版: 設定はブラウザの localStorage に保存する。画面は縦 720 ピクセル未満なら拡大した解像度で描いて
// CSS で縮める（スマホでも HUD が収まる）。指で操作する端末かどうかも調べる
EM_JS_DEPS(solar_voyager, "$stringToNewUTF8");
EM_JS(char*, WebLoadConfig, (), {
    var s = "";
    try { s = localStorage.getItem("solar_voyager.cfg") || ""; } catch (e) {}
    return stringToNewUTF8(s);
});
EM_JS(void, WebSaveConfig, (const char* s), {
    try { localStorage.setItem("solar_voyager.cfg", UTF8ToString(s)); } catch (e) {}
});
// ブラウザの言語設定の先頭が日本語か
EM_JS(int, WebPrefersJapanese, (), {
    var l = (navigator.languages && navigator.languages[0]) || navigator.language || "";
    return /^ja(-|$)/i.test(l) ? 1 : 0;
});
EM_JS(int, WebCoarsePointer, (), { return (window.matchMedia && matchMedia("(pointer: coarse)").matches) ? 1 : 0; });
// 描画の画素数とページの大きさ (CSS px) の比。縦が 720 未満のページは縦 720 相当で描いて縮め、高解像度の画面
// (devicePixelRatio > 1) ではその倍率で細かく描く（縦 1440 画素まで）
EM_JS(double, WebPixelScale, (), {
    var h = window.innerHeight, base = Math.max(1, 720 / h);
    return Math.max(base, Math.min(window.devicePixelRatio || 1, 1440 / h));
});
// 縦 720 相当に広げる分を除いた、画面の倍率による分（2D の表示の倍率に使う）
EM_JS(double, WebDpiScale, (), {
    var h = window.innerHeight, base = Math.max(1, 720 / h);
    return Math.max(base, Math.min(window.devicePixelRatio || 1, 1440 / h)) / base;
});
EM_JS(int, WebViewW, (), {
    var h = window.innerHeight, base = Math.max(1, 720 / h);
    return Math.round(window.innerWidth * Math.max(base, Math.min(window.devicePixelRatio || 1, 1440 / h)));
});
// ブラウザが画面を描き替えた間隔（requestAnimationFrame の間隔の 0.5 秒ごとの平均、秒）。GPU が追いつかない時は、
// アプリの 1 フレームの時間には出ず（GPU の処理は後回しになる）、この間隔だけが延びる
EM_JS(double, WebPresentSec, (), {
    if (!window.__svRaf) {
        var r = window.__svRaf = {n: 0, t0: performance.now(), iv: 1 / 60};
        var f = function() {
            var now = performance.now();
            r.n++;
            if (now - r.t0 >= 500) { r.iv = (now - r.t0) / r.n / 1000; r.n = 0; r.t0 = now; }
            requestAnimationFrame(f);
        };
        requestAnimationFrame(f);
    }
    return window.__svRaf.iv;
});
EM_JS(int, WebViewH, (), {
    var h = window.innerHeight, base = Math.max(1, 720 / h);
    return Math.round(h * Math.max(base, Math.min(window.devicePixelRatio || 1, 1440 / h)));
});
// 起動の進み具合（0〜1）を読み込み画面のバーに出す（web/shell.html）。重い処理の合間に一度ブラウザへ戻って
// （ASYNCIFY）バーを描き替えさせる。戻らないと、データが届いてから最初の画面までバーが止まって見える
EM_JS(void, WebLoadProgress, (double f), { if (Module.loadProgress) Module.loadProgress(f); });
EM_JS(void, WebLoadDone, (), { if (Module.loadDone) Module.loadDone(); });
static void LoadStep(double f) {
    WebLoadProgress(f);
    emscripten_sleep(0);
}
#else
static void LoadStep(double) {}
#endif

// ---------------------------------------------------------------- 各部（src/app/。この順に読み込む）
#include "app/math.h"
#include "app/strings.h"
#include "app/bodies.h"
#include "app/view.h"
#include "app/sky.h"
#include "app/ship_settings.h"
#include "app/app_state.h"
#include "app/apollo.h"
#include "app/artemis.h"
#include "app/places.h"
#include "app/events.h"
#include "app/launch.h"
#include "app/launchpad.h"
#include "app/voyage.h"
#include "app/menus.h"
#include "app/flight.h"
#include "app/render3d.h"
#include "app/eclipse_limb.h"
#include "app/hud.h"

// ---------------------------------------------------------------- main
#if !defined(__EMSCRIPTEN__) && !defined(__APPLE__)
// raylib に組み込まれた GLFW の関数（ヘッダはビルドのインクルードパスにないので、使うものだけ宣言する）
extern "C" {
struct GLFWwindow;
int glfwInit(void);
void glfwTerminate(void);
void glfwDefaultWindowHints(void);
void glfwWindowHint(int hint, int value);
GLFWwindow* glfwCreateWindow(int w, int h, const char* title, void* monitor, void* share);
void glfwDestroyWindow(GLFWwindow* w);
}

// OpenGL 3.3 のウィンドウを作れるか（画面がない・ドライバが古いなどでは作れない）
static bool ProbeGlWindow(bool msaa) {
    if (!glfwInit()) return false;
    glfwDefaultWindowHints();
    glfwWindowHint(0x00020004, 0);                   // GLFW_VISIBLE
    glfwWindowHint(0x00022002, 3);                   // GLFW_CONTEXT_VERSION_MAJOR
    glfwWindowHint(0x00022003, 3);                   // GLFW_CONTEXT_VERSION_MINOR
    glfwWindowHint(0x00022008, 0x00032001);          // GLFW_OPENGL_PROFILE = GLFW_OPENGL_CORE_PROFILE
    if (msaa) glfwWindowHint(0x0002100D, 4);         // GLFW_SAMPLES
    GLFWwindow* w = glfwCreateWindow(64, 64, "", nullptr, nullptr);
    if (w) glfwDestroyWindow(w);
    glfwTerminate();
    return w != nullptr;
}
#endif

// 全天体の位置（J2000 赤道座標 km、描く座標の原点から）と、その時刻の地球時のユリウス日を出す（POS の行。探査機と軌跡を持つ天体は
// 区間も PSEG の行で）。times: 時刻（J2000 からの日数 UT、コンマ区切り）、only: 出す天体の英語名（コンマ区切り。空はすべて）。
// --dump-positions（tools/run_checks.py の位置の照合）と、ブラウザ版の URL の dump= / only=（tools/web_positions.py。ブラウザの
// コンソールに出て、最後に POS-END の行）
static std::string g_dumpTimes, g_dumpOnly;   // URL の dump= / only=
static void DumpPositions(const std::string& times, const std::string& only) {
    std::vector<Body> B = InitBodies();
    // 打ち上げの地球固定の区間は、ここで作った天体（地形なし）で直す（ブラウザ版は地形を読んだ後に呼ばれるので、デスクトップ版の
    // --dump-positions とそろえる）。終わったら元の地形で直し戻す
    const int keepTerrain = g_probeFixedTerrain;
    BakeProbeFixed(B[B_EARTH]);
    V3 ex = EquVecToRender(1, 0, 0), ey = EquVecToRender(0, 1, 0), ez = EquVecToRender(0, 0, 1);
    std::vector<bool> shown(B.size(), only.empty());
    for (size_t i = 0; i < B.size(); i++)
        for (size_t a = 0, e; a <= only.size() && !only.empty(); a = e + 1) {
            e = only.find(',', a);
            if (e == std::string::npos) e = only.size();
            if (only.compare(a, e - a, B[i].d.en) == 0) shown[i] = true;
        }
    for (const char* p = times.c_str(); *p;) {
        char* e;
        double t = std::strtod(p, &e);
        if (e == p) break;
        UpdateBodies(B, t);
        for (const Body& b : B) {
            if (!shown[&b - &B[0]]) continue;
            printf("POS %.9f %.9f %d %.17g %.17g %.17g %s\n", t, 2451545.0 + t + DeltaTDays(t), b.active ? 1 : 0, Dot(b.pos, ex), Dot(b.pos, ey),
                   Dot(b.pos, ez), b.d.en);
            // 探査機の軌跡の区間: 基準の天体と、位置が軌跡のデータそのままか（0）、つなぎ（区間の境目でのずれの足し込み・
            // 切り離し・データの終わりの後の延長）が入るか（1）
            int pi = b.d.probe >= 0 ? b.d.probe : b.d.track;
            if (pi < 0 || pi >= (int)g_probes.size() || g_probes[pi].segs.empty()) continue;
            const ProbeTrack& tr = g_probes[pi];
            const std::vector<ProbeSeg>& S = tr.segs;
            if (t < S.front().t.front() || t > S.back().t.back()) {
                printf("PSEG %.9f -1 1 %s\n", t, b.d.en);
                continue;
            }
            size_t k = 0;
            while (k + 1 < S.size() && S[k].t.back() < t) k++;
            const ProbeSeg& sg = S[k];
            bool blend = tr.release > 0 && t < S.front().t.front() + tr.release;
            if (sg.body == B_EARTH)
                blend |= (k + 1 < S.size() && S[k + 1].body == B_MOON && S[k + 1].t.front() - t < PROBE_MOON_BLEND_DAYS) ||
                         (k > 0 && S[k - 1].body == B_MOON && t - sg.t.front() < PROBE_MOON_BLEND_DAYS);
            if (sg.body == 0)
                blend |= (k > 0 && S[k - 1].body > 0 && t - sg.t.front() < PROBE_BLEND_DAYS) ||
                         (k + 1 < S.size() && S[k + 1].body > 0 && sg.t.back() - t < PROBE_BLEND_DAYS);
            printf("PSEG %.9f %d %d %s\n", t, sg.body, blend ? 1 : 0, b.d.en);
        }
        p = *e == ',' ? e + 1 : e;
    }
    if (keepTerrain >= 0) {
        Body E = B[B_EARTH];
        E.terrain = keepTerrain;
        BakeProbeFixed(E);
    }
}

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IOLBF, 0);   // ログを 1 行ごとに書き出す（ファイルへ出している時に異常終了しても残るように）
    Options opt = ParseArgs(argc, argv);
    if (opt.checkAssets) {   // データの大きさを出し、足りないものがあれば 1 で終わる
        struct { const char* name; EmbeddedFile f; } files[] = {
            {"earth_color.jpg", EarthColorJpg()}, {"earth_data.png", EarthDataPng()}, {"earth_months.jpg", EarthMonthsJpg()}, {"earth_ice.png", EarthIcePng()}, {"earth_lightning.png", EarthLightningPng()}, {"earth_dunes.png", EarthDunesPng()}, {"mars_dunes.png", MarsDunesPng()}, {"mars_dust.png", MarsDustPng()},
            {"earth_clouds.jpg", EarthCloudsJpg()}, {"earth_detail.bin", EarthDetailBin()}, {"moon_detail.bin", MoonDetailBin()}, {"mars_detail.bin", MarsDetailBin()}, {"mars_detail2.bin", MarsDetail2Bin()}, {"mars_patches.bin", MarsPatchesBin()}, {"earth_patches.bin", EarthPatchesBin()}, {"moon_patches.bin", MoonPatchesBin()}, {"moon_south.bin", MoonSouthBin()}, {"moon_north.bin", MoonNorthBin()}, {"mars_south.bin", MarsSouthBin()}, {"mars_north.bin", MarsNorthBin()}, {"moon_color.jpg", MoonColorJpg()}, {"moon_data.png", MoonDataPng()},
            {"moon_rock.png", MoonRockPng()}, {"mars_ti.png", MarsTiPng()}, {"place_names.txt", PlaceNamesTxt()},
            {"icon.png", IconPng()}, {"stars.bin", StarsBin()}, {"probes.bin", ProbesBin()}, {"apollo.bin", ApolloBin()}, {"artemis.bin", ArtemisBin()}, {"landers.bin", LandersBin()}, {"sky.txt", SkyTxt()},
            {"shapes.bin", ShapesBin()}, {"maps.bin", MapsBin()}, {"asteroids.bin", AsteroidsBin()},
            {"saturn_rings.png", SaturnRingsPng()}, {"milkyway.jpg", MilkyWayJpg()}};
        int missing = 0;
        for (auto& e : files) {
            printf("%-18s %10zu\n", e.name, e.f.size);
            if (!e.f.data || !e.f.size) missing++;
        }
        int music = 0;
        for (int i = 0; i < MUSIC_COUNT; i++) music += MusicOgg(i).data ? 1 : 0;
        std::vector<Body> B = InitBodies();
        size_t shapes = 0;
        for (const Body& b : B) shapes += b.shape >= 0 ? 1 : 0;
        // 着陸機の表: 道（全機）、ローバーの走行（スカイクレーンとエアバッグの機体）、ホイヘンスの惰性飛行
        LoadLanderTracks();
        int tables = 0, want = 1;
        tables += g_huygensCoast ? 1 : 0;
        for (const LanderDef& L : LANDERS) {
            bool rover = L.kind == LK_SKYCRANE || L.kind == LK_AIRBAG;
            want += rover ? 2 : 1;
            tables += (L.track ? 1 : 0) + (rover && L.drive ? 1 : 0);
        }
        missing += want - tables;
        int fixes = 0;   // 水星〜火星の級数の差（VsopFix）
        for (const VsopFixTrack& f : g_vsopFix) fixes += f.t.empty() ? 0 : 1;
        fixes += g_moonFix.t.empty() ? 0 : 1;   // 月の式の差（MoonFix）
        missing += (g_probes.empty() ? 1 : 0) + (5 - fixes);   // probes.bin を戻せなかった（壊れている）か、差の軌跡が無い
        printf("music %d/%d, bodies %zu, bodies with shapes %zu, lander tables %d/%d, probe tracks %zu, planet and moon corrections %d/5, missing %d\n",
               music, MUSIC_COUNT, B.size(), shapes, tables, want, g_probes.size(), fixes, missing);
        return missing ? 1 : 0;
    }
    if (!opt.dumpPositions.empty()) {
        DumpPositions(opt.dumpPositions, opt.dumpOnly);
        return 0;
    }
    if (opt.checkMotion) {
        // 全天体の位置が途中で飛ばず、数値として壊れていないか。問題があれば 1 で終わる。3 点 t−h, t, t+h の位置の 2 階差分
        // |p(t−h) − 2p(t) + p(t+h)| が、なめらかな動きの大きさ（加速度 × h²。h が短いので小さい）を大きく超えたら飛びとみなす
        // （判定は 1 階差分の 5 % ＋ 余裕。軌道を回る動きの曲がりは h の間でずっと小さい）。
        //  1. 全天体: 1950〜2045 年の 4 万の時刻と、紀元前 3000 年〜西暦 3000 年の 1 万の時刻（乱数は固定）、探査機の区間の境目、
        //     小惑星・彗星の軌道要素を止める境目、ハレー彗星の回帰の軌道を移る所。h = 8.6 秒、余裕 10 km
        //  2. 探査機: データの全期間（回り続ける機体と進み続ける機体は終わりから 10 年先まで）を 10 分おき。天体からの位置で、
        //     同じ区間の中だけ。h = 8.6 秒、余裕は天体からの距離の 1 %（1 m〜10 km。小惑星のそばは数 km の所を回る）
        //  3. アポロ・アルテミスの宇宙船と着陸機: 飛行の間を 1 分おき、地球からの位置で。h = 2 秒、余裕 50 m（軌跡の始まりの前の
        //     2 分は、切り離しの瞬間に消えないよう始まりの位置に置いて描かないので除く）
        //  4. 火星・タイタンの着陸機の降下: 見始めから着地の 1 時間後まで 5 秒おき、降りる天体からの位置で。h = 0.5 秒、余裕 50 m
        // 2.85.0〜2.91.0 のあかつき・マンガルヤーン（2 体の軌道の計算が細長い軌道で収まらず何千万 km 外れた）と、
        // SLIM の 2024-01-16（素材の継ぎ目を混ぜる所で約 4,000 km 跳んだ）、遠い年の小惑星・彗星の NaN をここで見つける
        std::vector<Body> A = InitBodies(), Bm = A, C = A;
        int bad = 0;
        long long samples = 0;
        struct Found { int n = 0; double r = 0, t = 0, km = 0; };
        std::map<std::string, Found> found;   // 種類と名前 → 件数と、比が最大の所（時刻、2 階差分 km）
        double lastKm = 0;
        auto note = [&](const char* kind, const char* name, double r, double t) {
            Found& f = found[std::string(kind) + " " + name];
            f.n++;
            if (r > f.r) f.r = r, f.t = t, f.km = lastKm;
            bad++;
        };
        auto ratio = [&](V3 a, V3 b, V3 c, double slack) {
            lastKm = Len(a + c - b * 2);
            double r = lastKm / (0.05 * Len(c - a) + slack);
            return std::isfinite(Len(a)) && std::isfinite(Len(b)) && std::isfinite(Len(c)) && std::isfinite(r) ? r : 1e300;
        };
        {
            std::vector<double> ts;
            unsigned long long seed = 0x9E3779B97F4A7C15ull;
            auto rnd = [&]() { seed = seed * 6364136223846793005ull + 1442695040888963407ull; return (double)(seed >> 11) / 9007199254740992.0; };
            double y1950 = -18262.5, y2045 = 16436.5;
            double tmin = JdnFromDate(DATE_YEAR_MIN, 1, 1) - 2451545.5 + 1, tmax = JdnFromDate(DATE_YEAR_MAX + 1, 1, 1) - 2451545.5 - 1;
            for (int i = 0; i < 40000; i++) ts.push_back(y1950 + (y2045 - y1950) * rnd());
            for (int i = 0; i < 10000; i++) ts.push_back(tmin + (tmax - tmin) * rnd());
            const double offs[] = {-1e-3, -2e-4, 0.0, 2e-4, 1e-3};
            for (const auto& tr : g_probes)
                for (const auto& sg : tr.segs)
                    if (!sg.t.empty())
                        for (double o : offs) ts.push_back(sg.t.front() + o), ts.push_back(sg.t.back() + o);
            for (const Body& b : A)
                if (b.d.elemT0 > -1e8)
                    for (double o : offs) ts.push_back(b.d.elemT0 * 36525 + o), ts.push_back(b.d.elemT1 * 36525 + o);
            {   // ハレー彗星の回帰の軌道を移る所（隣り合う近日点の間の 1/4・1/2・3/4）
                const int n = (int)(sizeof HALLEY_APPS / sizeof HALLEY_APPS[0]);
                for (int k = 0; k < n; k++) {
                    double t0 = HALLEY_APPS[k].tp, t1 = k + 1 < n ? HALLEY_APPS[k + 1].tp : HALLEY_FIT_TP;
                    for (double f : {0.25, 0.5, 0.75, 1.0})
                        for (double o : offs) ts.push_back(t0 + (t1 - t0) * f - DeltaTDays(t0) + o);
                }
            }
            const double h = 1e-4;
            for (double t : ts) {
                UpdateBodies(A, t - h); UpdateBodies(Bm, t); UpdateBodies(C, t + h);
                samples++;
                for (size_t i = 0; i < A.size(); i++) {
                    if (!std::isfinite(Len(Bm[i].pos))) { note("nan", A[i].d.en, 1e300, t); continue; }
                    if (!A[i].active || !Bm[i].active || !C[i].active || A[i].d.apollo >= 0) continue;   // アポロは 3. で
                    double r = ratio(A[i].pos, Bm[i].pos, C[i].pos, 10);
                    if (r > 1) note("jump", A[i].d.en, r, t);
                }
            }
        }
        for (size_t i = 0; i < A.size(); i++) {   // 2. 探査機
            const BodyDef& d = A[i].d;
            if (d.probe < 0 || d.probe >= (int)g_probes.size() || g_probes[d.probe].segs.empty()) continue;
            const std::vector<ProbeSeg>& S = g_probes[d.probe].segs;
            auto zero = [](int) { return V3(); };
            double t0 = S.front().t.front(), t1 = S.back().t.back(), te = d.probeOrbits || d.probeCoast ? t1 + 3652.5 : t1;
            const double h = 1e-4;
            for (double t = t0 + h; t < te - h; t += 1.0 / 144) {
                bool a1, a2, a3;
                int s1 = -1, s2 = -1, s3 = -1;
                V3 p1 = ProbePosAt(d, t - h, zero, &a1, &s1), p2 = ProbePosAt(d, t, zero, &a2, &s2), p3 = ProbePosAt(d, t + h, zero, &a3, &s3);
                if (!a1 || !a2 || !a3 || s1 != s2 || s2 != s3) continue;
                samples++;
                double r = ratio(p1, p2, p3, std::max(1e-3, std::min(10.0, 0.01 * Len(p2))));   // 小惑星のそばは数 km の所を回る
                if (r > 1) note("probe", d.en, r, t);
            }
        }
        {   // 3. アポロ・アルテミス
            for (size_t m = 0; m < g_apollo.size(); m++) {
                const std::vector<ApolloSeg>& S = g_apollo[m].segs;
                if (S.empty()) continue;
                double a = S.front().t.front(), e = S.back().t.back();
                for (const auto& tr : g_apollo)   // 同じ飛行の機体の軌跡の間（着陸機も含めるため、全機体の範囲を少し広げて）
                    if (!tr.segs.empty() && tr.flight == g_apollo[m].flight) a = std::min(a, tr.segs.front().t.front()), e = std::max(e, tr.segs.back().t.back());
                if ((int)m > 0 && g_apollo[m - 1].flight == g_apollo[m].flight) continue;   // 飛行ごとに一度
                const double h = 2.0 / 86400;
                for (double t = a - 0.05; t < e + 0.05; t += 1.0 / 1440) {
                    UpdateBodies(A, t - h); UpdateBodies(Bm, t); UpdateBodies(C, t + h);
                    samples++;
                    for (size_t i = 0; i < A.size(); i++) {
                        const BodyDef& d = A[i].d;
                        if (d.apollo < 0 && d.lander < 0) continue;
                        if (!std::isfinite(Len(Bm[i].pos))) { note("nan", d.en, 1e300, t); continue; }
                        if (!A[i].active || !Bm[i].active || !C[i].active) continue;
                        if (d.apollo >= 0 && t - h < g_apollo[d.apollo].segs.front().t.front()) continue;
                        V3 e1 = A[B_EARTH].pos, e2 = Bm[B_EARTH].pos, e3 = C[B_EARTH].pos;   // 地球からの位置で（地球の公転の分を除く）
                        double r = ratio(A[i].pos - e1, Bm[i].pos - e2, C[i].pos - e3, 0.05);
                        if (r > 1) note("apollo", d.en, r, t);
                    }
                }
            }
        }
        for (int k = 0; k < (int)(sizeof LANDERS / sizeof LANDERS[0]); k++) {   // 4. 着陸機の降下: 見始めから着地の 1 時間後まで 5 秒おき
            const LanderDef& L = LANDERS[k];
            int bi = -1;
            for (size_t i = 0; i < A.size(); i++)
                if (A[i].d.lander == k) bi = (int)i;
            if (bi < 0) { note("lander-missing", L.table, 1e300, L.t0); continue; }
            const double h = 0.5 / 86400;
            for (double sec = L.eventS - 60; sec < L.land + 3600; sec += 5) {
                double t = L.t0 + sec / 86400;
                UpdateBodies(A, t - h); UpdateBodies(Bm, t); UpdateBodies(C, t + h);
                samples++;
                int w = LanderWorld(Bm, k);
                if (!std::isfinite(Len(Bm[bi].pos))) { note("nan", A[bi].d.en, 1e300, t); continue; }
                if (w < 0 || !A[bi].active || !Bm[bi].active || !C[bi].active) continue;
                // ベネラ 9 号は突入で 約 160 G（記録は 約 170 G）まで減速し、0.5 秒おきの差に 0.38 km の曲がりが出る
                const double slack = L.kind == LK_VENERA && sec > 0 && sec < 40 ? 0.15 : 0.05;
                double r = ratio(A[bi].pos - A[w].pos, Bm[bi].pos - Bm[w].pos, C[bi].pos - C[w].pos, slack);   // 降りる天体からの位置で
                if (r > 1) note("lander", A[bi].d.en, r, t);
            }
        }
        for (auto& f : found)
            printf("BAD %s n=%d worst %.3g at %.6f (%s, second difference %.3g km)\n", f.first.c_str(), f.second.n, f.second.r, f.second.t,
                   FmtMinute(f.second.t).c_str(), f.second.km);
        printf("motion samples %lld, bodies %zu, bad %d\n", samples, A.size(), bad);
        return bad ? 1 : 0;
    }
    if (opt.listVoyages) {   // 探査機の旅の行程を出力して終了（確認用）
        App tmp;
        tmp.B = InitBodies();
        UpdateBodies(tmp.B, 0);
        tmp.probeEvents = FindProbeEvents(tmp);
        tmp.cometEvents = FindCometEvents(tmp);
        for (const AstroEvent& ev : FindVoyages(tmp)) {
            std::vector<VoyageStep> steps;
            double len;
            clock_t wall0 = clock();
            BuildVoyage(tmp, ev.probe, ev.moon, &steps, &len);
            tmp.voyProbe = ev.probe;
            tmp.voyMain = ev.probe;
            tmp.voyLeg = ev.moon;
            tmp.voySteps = steps;
            tmp.voyLength = len;
            printf("VOYAGE %s%s steps %d length %.1f AU build %.0f ms\n", tmp.B[ev.probe].d.en, ev.moon > 1 ? (" leg" + std::to_string(ev.moon)).c_str() : "", (int)steps.size(), len / AU_KM, (clock() - wall0) * 1000.0 / CLOCKS_PER_SEC);
            for (const VoyageStep& st : steps) {
                std::string title, text;
                VoyageCardText(tmp, st, &title, &text);
                for (char& ch : text) if (ch == '\n') ch = ' ';
                printf("  %s  %s | %s\n", FmtMinute(st.t).c_str(), title.c_str(), text.c_str());
            }
        }
        return 0;
    }
    if (opt.listEvents) {
        App tmp;
        tmp.B = InitBodies();
        double t = (std::time(nullptr) - J2000_UNIX) / 86400.0 + opt.hours / 24.0;
        UpdateBodies(tmp.B, t);
        for (const AstroEvent& ev : opt.eventsPage == 3 ? FindHistoryEvents(tmp) : opt.eventsPage == 2 ? FindProbeEvents(tmp)
                                    : opt.eventsPage == 1 ? FindCometEvents(tmp) : FindEvents(tmp, t))
            printf("%s  %-34s %s\n", FmtDate(ev.t).c_str(), EventTitle(tmp, ev).c_str(), EventDetail(tmp, ev).c_str());
        return 0;
    }
    if (!std::isnan(opt.ephemJd)) {
        // 地球時のユリウス日 → 世界時の J2000 からの日数（ΔT を差し引く）。月と太陽の地心の J2000 黄経・黄緯 deg と距離 km
        std::vector<Body> B = InitBodies();
        double tt = opt.ephemJd - 2451545.0, t = tt;
        for (int k = 0; k < 5; k++) t = tt - DeltaTDays(t);
        UpdateBodies(B, t);
        auto pr = [](const char* name, V3 r) {
            double x = r.x, y = -r.z, z = r.y, d = Len(r);
            printf("%s lon %.5f lat %.5f dist %.1f\n", name, std::fmod(std::atan2(y, x) / DEG + 360, 360), std::asin(z / d) / DEG, d);
        };
        pr("MOON", B[B_MOON].pos - B[B_EARTH].pos);
        pr("SUN", B[B_SUN].pos - B[B_EARTH].pos);
        for (int i = B_MERCURY; i <= B_NEPTUNE; i++) {   // 惑星の太陽中心の位置（系の重心。地球は地球と月の重心）
            char name[16];
            snprintf(name, sizeof name, "HELIO%d", i);
            pr(name, i == B_EARTH ? PlanetPos(B[i].d, t) : SimBarycenterPos(B, i, t));
        }
        {   // 月から見た地球の向き（月面の経度・緯度 deg。秤動）
            const Body& m = B[B_MOON];
            V3 X, Z, u = Norm(B[B_EARTH].pos - m.pos);
            BodyFixedAxes(m, &X, &Z);
            printf("LIBR lon %.3f lat %.3f\n", std::atan2(-Dot(u, Z), Dot(u, X)) / DEG, std::asin(Dot(u, m.pole)) / DEG);
        }
        return 0;
    }
    if (opt.dumpMoons) {
        // 描画座標（黄道系を並べ替えたもの）のまま、時刻 = 現在 + --hours
        std::vector<Body> B = InitBodies();
        double t = (std::time(nullptr) - J2000_UNIX) / 86400.0 + opt.hours / 24.0;
        UpdateBodies(B, t);
        printf("t %.6f\n", t);
        for (const Body& b : B)
            if (b.d.parent == 0) printf("P %s %.1f %.1f %.1f\n", b.d.en, b.pos.x, b.pos.y, b.pos.z);
        for (const Body& b : B)
            if (b.d.parent > 0) {
                V3 r = b.pos - B[b.d.parent].pos;
                printf("%s %.3f %.3f %.3f\n", b.d.en, r.x, r.y, r.z);
            }
        // 太陽系の外の恒星: 番号, 太陽から見た赤経・赤緯 deg, 距離 光年, 影響圏 AU
        for (size_t i = 0; i < B.size(); i++)
            if (B[i].d.star >= 0) {
                V3 p = B[i].pos;
                const double eps = 23.4392911 * DEG;
                double xe = p.x, ye = -p.z, ze = p.y;   // 黄道座標
                double y = ye * std::cos(eps) - ze * std::sin(eps), z = ye * std::sin(eps) + ze * std::cos(eps), r = Len(p);
                printf("S %zu %s %.7f %.7f %.5f %.0f\n", i, B[i].d.en, std::fmod(std::atan2(y, xe) / DEG + 360, 360), std::asin(z / r) / DEG,
                       r / LY_KM, B[i].soi / AU_KM);
            }
        return 0;
    }
    LoadSettings();
#if defined(__EMSCRIPTEN__)
    // ブラウザ版: 大きさはページに合わせて毎フレーム自分で変える（raylib の自動の変更は縮小表示に対応しない）
    WebDecodeStart("/assets/earth_color.jpg");   // 地球の色の画像の展開を先に頼んでおく（ほかの準備と並んで進む）
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(WebViewW(), WebViewH(), "Solar System Voyager");
    g_dpiScale = (float)WebDpiScale();
#else
    // アンチエイリアス (MSAA) 付きの OpenGL を作れない環境（仮想マシンなど）では、GLFW がウィンドウを作れないまま
    // raylib が落ちる。初期化の前に印を保存しておき、前回の起動が初期化中に終わっていたら MSAA なしで始める
    bool msaa = !opt.noMsaa && GetSetting("initfail") != "1";
    if (!opt.shot) {
        SetSetting("initfail", "1");
        SaveSettings();
    }
#if !defined(__APPLE__)
    // raylib は GLFW の初期化やウィンドウの作成に失敗しても OpenGL の関数を呼んで落ちるので、先に GLFW で
    // 見えないウィンドウを作って確かめる。MSAA 付きで作れなければ MSAA なしで、それでも作れなければメッセージを出して終わる
    {
        int ok = ProbeGlWindow(msaa);
        if (!ok && msaa) ok = ProbeGlWindow(msaa = false);
        if (!ok) {
            if (!opt.shot) {
                SetSetting("initfail", "");
                SaveSettings();
            }
            fprintf(stderr, "Solar System Voyager: could not create the window (a display and OpenGL 3.3 are required)\n");
            return 1;
        }
    }
#endif
    unsigned int flags = FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | (msaa ? FLAG_MSAA_4X_HINT : 0);
#if defined(__APPLE__)
    flags |= FLAG_WINDOW_HIGHDPI;   // Retina: 座標は今までどおり（ポイント単位）で、描画だけ細かくする
#endif
    SetConfigFlags(flags);
    InitWindow(1280, 720, "Solar System Voyager");
    if (!opt.shot) {
        SetSetting("initfail", "");
        SaveSettings();
    }
#endif
    // 画面（ディスプレイ）につながらない・OpenGL 3.3 が使えないなど。GLFW が初期化できないまま
    // ウィンドウの関数を呼ぶと落ちるので、すぐに終わる
    if (!IsWindowReady()) {
#if defined(__EMSCRIPTEN__)
        WebLoadDone();
#endif
        fprintf(stderr, "Solar System Voyager: could not create the window (a display and OpenGL 3.3 are required)\n");
        return 1;
    }
#if !defined(__EMSCRIPTEN__) && !defined(__APPLE__)
    {   // 高解像度の画面: ウィンドウと 2D の表示を画面の表示倍率に合わせて大きくする（画面の 9 割まで）
        Vector2 dpi = GetWindowScaleDPI();
        g_dpiScale = std::max(1.0f, std::min(3.0f, dpi.y > 0 ? dpi.y : 1.0f));
        if (opt.dpi > 0) g_dpiScale = opt.dpi;
        if (g_dpiScale > 1.01f && (!opt.shot || opt.dpi > 0)) {
            int m = GetCurrentMonitor(), mw = GetMonitorWidth(m), mh = GetMonitorHeight(m);
            float k = std::min(g_dpiScale, std::min(mw * 0.9f / 1280, mh * 0.9f / 720));
            if (k > 1.01f) {
                int w = (int)(1280 * k), h = (int)(720 * k);
                Vector2 pos = GetMonitorPosition(m);
                SetWindowSize(w, h);
                SetWindowPosition((int)pos.x + (mw - w) / 2, (int)pos.y + (mh - h) / 2);
            }
        }
    }
#endif
    SetExitKey(KEY_NULL);
    {
        EmbeddedFile f = IconPng();
        Image icon = LoadImageFromMemory(".png", f.data, (int)f.size);
        SetWindowIcon(icon);
        UnloadImage(icon);
    }

    App app;
    app.shotMode = opt.shot != nullptr;
    app.B = InitBodies();
    app.sky = LoadSky();
    app.belt = LoadAsteroids();
    if (!SettingsLoaded() && !opt.shot) {   // 初めての起動（設定ファイルがない）: 小惑星などの粒は出さずに始める
        SetSetting("asteroids", "0");
        SaveSettings();
    }
    app.showAsteroids = GetSetting("asteroids") != "0";
    app.showMilkyWay = GetSetting("milkyway") != "0";
#if defined(__EMSCRIPTEN__)
    app.showClouds = GetSetting("clouds") == "1";   // ブラウザ版は重くならないよう、最初は切っておく
#else
    app.showClouds = GetSetting("clouds") != "0";
#endif
    if (opt.clouds >= 0) app.showClouds = opt.clouds != 0;
    if (std::string rm = GetSetting("resume_mode"); !rm.empty()) app.resumeMode = std::max(0, std::min(2, atoi(rm.c_str())));
    g_uiScaleIdx = std::max(0, std::min(2, atoi(GetSetting("textsize").c_str())));
    app.showOrbits = GetSetting("orbits") != "0";
    app.showMoonMarkers = GetSetting("markers") != "0";
    app.invertY = GetSetting("invert") == "1";
    app.physics = GetSetting("physics") == "1";

    // フォント
    std::string allText = "°²·×〜′″";
    for (int cp = 0x3041; cp <= 0x30FC; cp++) {   // 検索欄に打つひらがな・カタカナ
        int len = 0;
        const char* u = CodepointToUTF8(cp, &len);
        allText.append(u, len);
    }
    for (int i = 0; i < UI_COUNT; i++) allText += UI_JP[i];
    for (const Body& b : app.B) allText += b.d.jp;
    for (const DeepSky& o : DEEP_SKY) allText += o.jp;
    for (const Engine& e : ENGINES) allText += e.jp;
    for (const Constellation& c : app.sky.cons) allText += c.jp;
    for (const City& c : CITIES) allText += c.jp;
    for (const StarName& n : app.sky.names) allText += n.jp;
    for (const TourStop& st : TOUR) allText += st.jp;
    for (const VoyageGoal& g : VOYAGE_GOALS) {
        allText += std::string(g.targetJp) + g.titleJp + g.textJp;
        for (const char* s : {g.nameJp, g.startTitleJp, g.startTextJp})
            if (s) allText += s;
    }
    for (const auto& a : VOYAGE_ARRIVAL_TEXT) allText += a.jp;
    for (const VoyageTip& t : VOYAGE_TIPS) allText += t.jp;
    for (const VoyageLeg& l : VOYAGE_LEGS) allText += std::string(l.nameJp) + l.startTitleJp + l.startTextJp + l.endTitleJp + l.endTextJp;
    for (const VoyageScene& sc : VOYAGE_SCENES) allText += std::string(sc.titleJp) + sc.textJp;
    for (const HistoricEclipse& h : HISTORY) allText += std::string(h.jp) + h.placeJp;
    for (const ApolloMission& m : APOLLO_MISSIONS) {
        allText += std::string(m.jp) + m.noteJp;
        for (int k = 0; k < m.eventCount; k++) allText += std::string(m.events[k].jp) + m.events[k].textJp;
    }
    if (LoadPlaceNames(app)) allText += PlaceNameChars();   // ブラウザ版は地名が届いてからフォントを作り直す
    g_fontText = allText;
    g_jpFont = fontload::LoadJapaneseFont(allText, 36, &g_font);
    LoadStep(0.07);
    if (!g_jpFont) g_font = GetFontDefault();
    // 言語: 起動オプション > 保存された設定 > OS（ブラウザ版はブラウザ）の言語が日本語なら日本語、ほかは英語。
    // 日本語はフォントがある時だけ。共有リンクの lang= は後で
    std::string lang = opt.lang ? opt.lang : GetSetting("lang");
#if defined(__EMSCRIPTEN__)
    bool osJp = WebPrefersJapanese();
#else
    bool osJp = OsPrefersJapanese();
#endif
    SetLanguage(lang.empty() ? osJp : lang != "en");
    // 画質: 起動オプション > 保存された設定 > 高
    std::string q = GetSetting("quality");
    if (!q.empty()) app.quality = std::max(0, std::min(2, atoi(q.c_str())));
    if (opt.quality >= 0) app.quality = std::min(2, opt.quality);
#if defined(__EMSCRIPTEN__)
    if (WebCoarsePointer()) {   // スマホ・タブレット: 画面のボタンを出し、画質の設定がなければ低にする
        app.touchUI = true;
        if (q.empty()) app.quality = 0;
    }
#endif
    app.skyMode = std::max(0, std::min(2, atoi(GetSetting("sky").c_str())));
    if (opt.sky >= 0) app.skyMode = std::min(2, opt.sky);
    // 効果音（自動スクリーンショットでは鳴らさない）
    if (!opt.shot) {
        sfx::Init(GetSetting("sound") == "0");
        sfx::MusicInit(GetSetting("music") == "0");
    }
    LoadStep(0.09);

    app.shader = LoadShaderFromMemory(GlslForPlatform(PLANET_VS).c_str(), GlslForPlatform(PLANET_FS).c_str());
    app.locLight = PlanetLoc(app, "lightDir");
    app.locRelBeta = PlanetLoc(app, "relBeta");
    app.locSunInfo = PlanetLoc(app, "sunInfo");
    app.locScars = PlanetLoc(app, "scars");
    app.locScarCount = PlanetLoc(app, "scarInfo");
    app.locRelDir = PlanetLoc(app, "relDir");
    app.locLightObj = PlanetLoc(app, "lightDirObj");
    app.locC1 = PlanetLoc(app, "color1");
    app.locC2 = PlanetLoc(app, "color2");
    app.locAtm = PlanetLoc(app, "atmColor");
    app.locParams = PlanetLoc(app, "params");
    app.locRingInfo = PlanetLoc(app, "ringInfo");
    app.locDetail = PlanetLoc(app, "detail");
    app.locOcc = PlanetLoc(app, "occ");
    app.locOccN = PlanetLoc(app, "occN");
    app.locSunAng = PlanetLoc(app, "sunAng");
    app.locAtmBeta = PlanetLoc(app, "atmBeta");
    app.locAtmMie = PlanetLoc(app, "atmMie");
    app.locAtmOzone = PlanetLoc(app, "atmOzone");
    app.locAtmExt = PlanetLoc(app, "atmExt");
    app.locAtmAlb = PlanetLoc(app, "atmAlb");
    app.locAtmDust = PlanetLoc(app, "atmDust");
    app.locAtmHaze = PlanetLoc(app, "atmHaze");
    app.locHazeAir = PlanetLoc(app, "hazeAir");
    app.locHazeClear = PlanetLoc(app, "hazeClear");
    app.locHazeSky = PlanetLoc(app, "hazeSky");
    app.locHazeBeta = PlanetLoc(app, "hazeBeta");
    app.locCamUp = PlanetLoc(app, "camUp");
    app.locThruAir = PlanetLoc(app, "thruAir");
    app.locThruExt = PlanetLoc(app, "thruExt");
    app.locThruBeta = PlanetLoc(app, "thruBeta");
    app.locThruMie = PlanetLoc(app, "thruMie");
    app.locThruOzone = PlanetLoc(app, "thruOzone");
    app.locThruNight = PlanetLoc(app, "thruNight");
    app.locThruDust = PlanetLoc(app, "thruDust");
    app.locTerrA = PlanetLoc(app, "terrA");
    app.locTerrB = PlanetLoc(app, "terrB");
    app.locClipA = PlanetLoc(app, "clipA"), app.locClipP = PlanetLoc(app, "clipP"), app.locClipU = PlanetLoc(app, "clipU"), app.locClipV = PlanetLoc(app, "clipV");
    app.locTerrC = PlanetLoc(app, "terrC");
    app.locTerrD = PlanetLoc(app, "terrD");
    app.locTerrRing = PlanetLoc(app, "terrRing");
    app.locTerrStep = PlanetLoc(app, "terrStep");
    app.locDetA = PlanetLoc(app, "detA");
    app.locDetB = PlanetLoc(app, "detB");
    app.locDetC = PlanetLoc(app, "detC");
    app.locDetD = PlanetLoc(app, "detD");
    app.locDetE = PlanetLoc(app, "detE");
    app.locDetF = PlanetLoc(app, "detF");
    app.locTerrE = PlanetLoc(app, "terrE");
    app.locNearOn = PlanetLoc(app, "nearOn");
    app.locNearI = PlanetLoc(app, "nearI");
    app.locNearF = PlanetLoc(app, "nearF");
    app.locNearSite = PlanetLoc(app, "nearSite");
    TerrainOff(app);
    app.mat = LoadMaterialDefault();
    LoadEarthTextures(app);
    LoadStep(0.45);   // 地球の画像の展開（起動で最も重い）
    LoadMoonTextures(app);
    LoadDunes(app);
    app.milkyWay = LoadEmbeddedTexture(MilkyWayJpg(), ".jpg");
    app.deepSkyTex = MakeDeepSkyTextures();
    LoadStep(0.62);
    for (const RingSet& rs : RingSets()) {   // 環の不透明度の表と形
        app.ringTex.push_back(LoadRingTexture(rs));
        double R = app.B[rs.body].d.radius;
        app.ringMesh.push_back(GenRing((float)(rs.inner / R), (float)(rs.outer / R), 720));
    }
    app.shader.locs[SHADER_LOC_MAP_ROUGHNESS] = GetShaderLocation(app.shader, "texture3");   // DrawMesh が texture3 に割り当てる
    app.shader.locs[SHADER_LOC_MAP_OCCLUSION] = GetShaderLocation(app.shader, "texture4");   // 同じく texture4（地球の細かい標高）
    app.shader.locs[SHADER_LOC_MAP_EMISSION] = GetShaderLocation(app.shader, "texture5");    // 同じく texture5（地域だけのもっと細かい標高）
    app.shader.locs[SHADER_LOC_MAP_HEIGHT] = GetShaderLocation(app.shader, "texture6");      // 同じく texture6（極の細かい標高）
    LoadBodyMaps(app);
    app.locMapInfo = PlanetLoc(app, "mapInfo");
    app.locMapInfo2 = PlanetLoc(app, "mapInfo2");
    app.locFrost = PlanetLoc(app, "frost");
    app.locMapLatK = PlanetLoc(app, "mapLatK");
    app.locOppB0 = PlanetLoc(app, "oppB0");
    app.locEarthLit = PlanetLoc(app, "earthLit");
    app.locExposure = PlanetLoc(app, "exposure");
    app.locCloudVol = PlanetLoc(app, "cloudVol");
    app.locCloudClear = PlanetLoc(app, "cloudClear");
    app.shader.locs[SHADER_LOC_MAP_BRDF] = GetShaderLocation(app.shader, "texture7");   // 立体の雲のむら
    app.locCloudImg = PlanetLoc(app, "texture8");
    app.skyShader = LoadShaderFromMemory(GlslForPlatform(SKY_VS).c_str(), GlslForPlatform(SKY_FS).c_str());
    app.beltShader = LoadShaderFromMemory(GlslForPlatform(BELT_VS).c_str(), GlslForPlatform(BELT_FS).c_str());
    app.miniShader = LoadShaderFromMemory(GlslForPlatform(MINIGLOBE_VS).c_str(), GlslForPlatform(MINIGLOBE_FS).c_str());
    app.locMiniCenter = GetShaderLocation(app.miniShader, "miniCenter");
    app.locMiniTint = GetShaderLocation(app.miniShader, "miniTint");
    app.locMiniSun = GetShaderLocation(app.miniShader, "miniSun");
    app.locMiniData = GetShaderLocation(app.miniShader, "texture1");
    app.locMiniMonths = GetShaderLocation(app.miniShader, "texture2");
    app.locMiniFrost = GetShaderLocation(app.miniShader, "frost");
    app.locSkyUp = GetShaderLocation(app.skyShader, "up");
    app.locSkySun = GetShaderLocation(app.skyShader, "sunDir");
    app.locSkyBeta = GetShaderLocation(app.skyShader, "beta");
    app.locSkyMie = GetShaderLocation(app.skyShader, "mieTint");
    app.locSkyDensity = GetShaderLocation(app.skyShader, "density");
    app.locSkyOzone = GetShaderLocation(app.skyShader, "ozone");
    app.locSkySunVis = GetShaderLocation(app.skyShader, "sunVis");
    app.locSkyDust = GetShaderLocation(app.skyShader, "dust");
    LoadPlumes(app);
    LoadReentry(app);
    LoadSkyGlow(app);
    LoadLimbAir(app);
    LoadEclipseLimb();
    LoadAurora(app);
    LoadNlc(app);
    LoadGiantAurora(app);
    LoadLaunchPad();
    LoadGroundShadow();
    if (app.showClouds) LoadClouds();
    LoadRingIce();
    LoadMarsDust();
    app.mat.shader = app.shader;
    app.sphere = GenUVSphere(128, 256);
    app.terrainMesh = GenTerrainGrid(TERRAIN_RINGS, TERRAIN_SLICES);
    for (const Shape& sh : g_shapes) {
        double r = 1;
        for (const Body& b : app.B)
            if (b.shape >= 0 && g_shapes[b.shape].name == sh.name) r = b.d.radius;
        app.shapeMesh.push_back(ShapeMesh(sh, r));
    }
#if defined(__EMSCRIPTEN__)
    StartDeferredAssetDownloads();   // 地図・形・月などは、起動してから裏で読み込む
#endif
    LoadStep(0.63);
    app.shipShader = LoadShaderFromMemory(GlslForPlatform(SHIP_VS).c_str(), GlslForPlatform(SHIP_FS).c_str());
    app.locShipExposure = GetShaderLocation(app.shipShader, "exposure");
    {   // 露出の倍率は毎フレーム UpdateExposure で渡す。それより前に描いても暗くならないよう 1 にしておく
        float one = 1;
        PlanetUniform(app, app.locExposure, &one, SHADER_UNIFORM_FLOAT);
        SetShaderValue(app.shipShader, app.locShipExposure, &one, SHADER_UNIFORM_FLOAT);
    }
    app.locSunDir = GetShaderLocation(app.shipShader, "sunDir");
    app.locSunColor = GetShaderLocation(app.shipShader, "sunColor");
    app.locFillDir = GetShaderLocation(app.shipShader, "fillDir");
    app.locFillColor = GetShaderLocation(app.shipShader, "fillColor");
    app.locEngColor = GetShaderLocation(app.shipShader, "engineColor");
    app.locEngGlow = GetShaderLocation(app.shipShader, "engineGlow");
    app.locNavBlink = GetShaderLocation(app.shipShader, "navBlink");
    app.locPartGlow = GetShaderLocation(app.shipShader, "partGlow");
    app.shipMat = LoadMaterialDefault();
    app.shipMat.shader = app.shipShader;
    for (int i = 0; i < SP_COUNT; i++) app.shipPart[i] = GenShipPart(i);
    for (int i = 0; i < PM_COUNT; i++) {
        app.probeMesh[i] = GenProbeMesh(i);
        float r2 = 0;
        for (int k = 0; k < app.probeMesh[i].vertexCount; k++) {
            const float* v = app.probeMesh[i].vertices + 3 * k;
            r2 = std::max(r2, v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        }
        app.probeOuter[i] = std::sqrt(r2) * 0.001f;
    }
    // 探査機の大きさ（ワープで着く距離に使う）は、模型の頂点の中心からの最大の距離 km
    for (Body& b : app.B) {
        int pm = b.d.probeModel;
        if (b.d.kind != KIND_PROBE || pm < 0 || pm >= PM_COUNT) continue;
        const Mesh& m = app.probeMesh[pm];
        float r2 = 0;
        for (int k = 0; k < m.vertexCount; k++) {
            const float* v = m.vertices + 3 * k;
            r2 = std::max(r2, v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        }
        if (r2 > 0) b.outer = std::sqrt(r2) * 0.001;
        if (pm == PM_ISS) b.outer = std::hypot((double)ISS_WING_OUT, (double)app.probeOuter[PM_ISS_WING] * 1000) * 0.001;
        if (pm == PM_ROSETTA) b.outer = std::max(b.outer, (double)app.probeOuter[PM_ROSETTA_WING]);
        if (pm == PM_DAWN) b.outer = std::max(b.outer, (double)app.probeOuter[PM_DAWN_WING]);
        if (pm == PM_OSIRIS_REX) b.outer = std::max(b.outer, (double)app.probeOuter[PM_OSIRIS_REX_WING]);
        if (pm == PM_PSYCHE) b.outer = std::max(b.outer, (double)app.probeOuter[PM_PSYCHE_WING]);
        if (pm == PM_DART) b.outer = std::max(b.outer, (double)app.probeOuter[PM_DART_WING] + 0.001);
        if (pm == PM_BEPICOLOMBO) b.outer = std::max(b.outer, (double)app.probeOuter[PM_BEPI_MTM_WING]);
        if (pm == PM_JUICE) b.outer = std::max(b.outer, (double)app.probeOuter[PM_JUICE_WING]);
        if (pm == PM_EUROPA_CLIPPER) b.outer = std::max(b.outer, (double)app.probeOuter[PM_EUROPA_CLIPPER_WING]);
        if (pm == PM_HERA) b.outer = std::max(b.outer, (double)app.probeOuter[PM_HERA_WING]);
        if (pm == PM_MOM) b.outer = std::max(b.outer, (double)app.probeOuter[PM_MOM_WING]);
        if (pm == PM_TIANWEN1) b.outer = std::max(b.outer, (double)app.probeOuter[PM_TIANWEN1_WING]);
        if (pm == PM_AKATSUKI) b.outer = std::max(b.outer, (double)app.probeOuter[PM_AKATSUKI_WING]);
        if (pm == PM_VENUS_EXPRESS) b.outer = std::max(b.outer, (double)app.probeOuter[PM_VENUS_EXPRESS_WING]);
        if (pm == PM_MMX) b.outer = std::max(b.outer, (double)app.probeOuter[PM_MMX_WING] + 0.001);
        if (pm == PM_PARKER) b.outer = std::max(b.outer, 0.0019);   // 開いた太陽電池の先まで
        if (pm == PM_CSS) b.outer = std::hypot((double)CSS_LAB_WING, (double)app.probeOuter[PM_CSS_WING_LAB] * 1000) * 0.001;   // 別に描く太陽電池の先まで
    }
    for (int i = 0; i < 260; i++)
        app.dust.push_back({GetRandomValue(-1200, 1200) / 10000.0f, GetRandomValue(-1200, 1200) / 10000.0f, GetRandomValue(-1200, 1200) / 10000.0f});

    // 初期状態: PC 時刻の天体配置、地球の昼側上空から地球を見る
    app.tDays = NowDaysSinceJ2000() + opt.hours / 24.0;
    for (int i = 0; i < TIME_SCALE_COUNT; i++)
        if (TIME_SCALES[i] <= std::fabs(opt.timeScale)) app.timeIdx = i;
    app.timeSign = opt.timeScale > 0 ? 1 : opt.timeScale < 0 ? -1 : 0;
    if (app.timeSign == 0) app.timeIdx = 0;
    UpdateBodies(app.B, app.tDays);
    {
        const Body& earth = app.B[B_EARTH];
        V3 toSun = Norm(-earth.pos);
        V3 side = Norm(Cross(toSun, Y_UP));
        V3 dir = Norm(toSun * 0.55 + side * 0.83 + Y_UP * 0.1);
        app.ship.ref = B_EARTH;
        app.ship.local = dir * (earth.d.radius + 14000);
        app.ship.q = QuatFromBasis(-dir + side * -0.25, dir);
    }
    if (opt.target >= 0 && opt.target < (int)app.B.size()) app.target = opt.target;
    if ((opt.warp || opt.land) && opt.warpAnimAt < 0) WarpTo(app, app.target, opt.land);
    if (opt.gotoTarget >= 0 && opt.gotoTarget < (int)app.B.size()) app.target = opt.gotoTarget;
    if (!std::isnan(opt.atLat)) PlaceAt(app, app.target, opt.atLat, opt.atLon, opt.atAlt), app.clearSkyOn = false;
    if (opt.face) FaceTarget(app);
    if (opt.faceBody >= 0 && opt.faceBody < (int)app.B.size()) {
        V3 up = Norm(ShipWorld(app) - app.B[app.ship.ref].pos);
        app.ship.q = QuatFromBasis(app.B[opt.faceBody].pos - ShipWorld(app), up);
    }
    if (!std::isnan(opt.faceSunEl)) {
        V3 up = Norm(ShipWorld(app) - app.B[app.ship.ref].pos), sun = app.B[B_SUN].pos - ShipWorld(app);
        V3 h = Norm(sun - up * Dot(sun, up));
        app.ship.q = QuatFromBasis(h * std::cos(opt.faceSunEl * DEG) + up * std::sin(opt.faceSunEl * DEG), up);
    }
    {
        std::string share = opt.share;
#if defined(__EMSCRIPTEN__)
        char* q = WebQuery();
        if (share.empty()) share = q;
        free(q);
#endif
        // 言語: 起動オプション > URL の lang=ja / en > 保存された設定 > OS・ブラウザの言語。URL の指定は保存しない
        std::map<std::string, std::string> sq = ParseQuery(share);
        // 天体の位置をコンソールへ（tools/web_positions.py が、デスクトップ版の --dump-positions と比べる）。ブラウザ版は後から読む
        // データ（天体の形。着地した探査機の位置が変わる）が全部届いてから（下）
        g_dumpTimes = sq["dump"];
        g_dumpOnly = sq["only"];
#if !defined(__EMSCRIPTEN__)
        if (!g_dumpTimes.empty()) {
            DumpPositions(g_dumpTimes, g_dumpOnly);
            printf("POS-END\n");
            fflush(stdout);
        }
#endif
        std::string urlLang = sq["lang"];
        if (!opt.lang && (urlLang == "ja" || urlLang == "en")) SetLanguage(urlLang == "ja");
        // lang だけのリンクなど、場面の項目が無い時は前回の続きから
        bool shared = !share.empty() && ApplyShareQuery(app, share);
        if (!shared && (!opt.shot || opt.resume) && app.resumeMode > 0 && !GetSetting("resume").empty())   // 前回の続きから
            ApplyShareQuery(app, ResumeQuery(GetSetting("resume"), app.resumeMode == 2), UI_RESUMED);
    }
    if (opt.engine >= 0) app.ship.engine = std::min(opt.engine, ENGINE_COUNT - 1);
    app.cockpit = opt.cockpit;
    app.camYaw = opt.camYaw; app.camPitch = opt.camPitch; app.camDist = opt.camDist;
    app.autopilot = opt.autopilot;
    app.apAutoEngine = opt.autoEngine;
    app.showHelp = opt.help;
    app.photoMode = std::max(0, std::min(2, opt.photo));
    app.settingsOpen = opt.settings;
    if ((GetSetting("intro") != "1" && !opt.shot && app.pendingVoyage.empty() && app.pendingApollo.empty()) || opt.intro) app.introPage = 0;   // 初回だけ案内を出す
    if (opt.touch) app.touchUI = true;
    if (app.physics || opt.physics) {   // 重力モードで始める時は、今いる天体のまわりの円軌道に乗せる
        app.physics = false;
        SetPhysics(app, true);
    }
    app.probeEvents = FindProbeEvents(app);
    app.cometEvents = FindCometEvents(app);
    LoadStep(0.74);
    app.historyEvents = FindHistoryEvents(app);
    LoadStep(0.84);
    app.voyageEvents = FindVoyages(app);
    app.apolloEvents = FindApolloFlights(app);
    app.artemisEvents = FindArtemisFlights(app);
    StartPendingVoyage(app);
    LoadStep(0.93);   // 残りは最初の画面を描くまで
    app.sl9Dirs = Sl9FixedDirs(app.B);
    app.eventsPage = std::max(0, std::min(EV_PAGES - 1, opt.eventsPage));
    if (opt.showEvents) {
        OpenEventsPage(app);
        if (app.eventsPage == 0) app.eventSel = 5;
        app.eventsOpen = true;
    }
    if (opt.showDate) {
        app.dateDigits = DigitsOfTime(app.tDays).substr(0, 9);
        app.dateOpen = true;
    }
    if (!opt.shot) DisableCursor(); else app.mouseCaptured = false;
    if (opt.map) OpenMap(app);
    if (opt.mapStars) app.mapStars = true;
    g_skyEpochYears = opt.skyEpoch;
    if (!std::isnan(opt.lookRa)) app.ship.q = QuatFromBasis(EquToRender(opt.lookRa, opt.lookDec), Y_UP);
    if (!std::isnan(opt.zoomFov)) {
        app.eventZoom = true;
        app.eventZoomFov = opt.zoomFov;
    }
    app.showInfo = opt.info;
    if (opt.city >= 0 && opt.city < CITY_COUNT) GoToCity(app, opt.city, std::isnan(opt.cityEl) ? 35 : opt.cityEl);
    if (opt.frameLock) SetFrameLock(app, true, true);
    if (opt.search) {
        OpenSearch(app);
        app.searchText = opt.search;
        app.searchTab = std::max(0, std::min(SEARCH_TABS - 1, opt.searchTab));
    }

    int frame = 0;
    while (!WindowShouldClose()) {
        double dt = std::min((double)GetFrameTime(), 0.1);
        if (opt.shot) dt = 1.0 / 60.0;
        if ((IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL)) && IsKeyPressed(KEY_Q)) break;

        HandleInput(app, dt);
        if (opt.voyageTest && app.voyageOn) {
            auto report = [&](const char* what) {
                printf("VOYTEST %s t=%s card=%d query=%s\n", what, FmtDate(app.tDays).c_str(), app.voyCard, VoyageQuery(app).c_str());
            };
            if (frame == 10) report("start");
            if (frame == 20) { HandleVoyageInput(app, true, false, false); report("next"); }
            if (frame == 30) { HandleVoyageInput(app, true, false, false); report("next"); }
            if (frame == 40) { HandleVoyageInput(app, false, true, false); report("prev"); }
            if (frame == 45) {   // 巡航の速さ: ゆっくり・速いで 1 秒あたりの日数が変わる
                double normal = app.voyCruise;
                VoyageSetSpeed(app, 0);
                double slow = app.voyCruise;
                VoyageSetSpeed(app, 2);
                double fast = app.voyCruise;
                VoyageSetSpeed(app, 1);
                printf("VOYTEST speed slow=%.2f normal=%.2f fast=%.2f days/s\n", slow / 86400, normal / 86400, fast / 86400);
                VoyageGoScene(app, 1);
                printf("VOYTEST scene2 t=%s\n", FmtDate(app.tDays).c_str());
            }
            if (frame == 50) {
                HandleVoyageInput(app, false, false, true);
                printf("VOYTEST stop on=%d cockpit=%d ref=%s\n", app.voyageOn, app.cockpit, app.B[app.ship.ref].d.en);
            }
        }
        if (opt.warpAnimAt >= 0 && frame == (int)(opt.warpAnimAt * 60)) WarpToTarget(app, opt.land);
        if (opt.saveBookmark && frame == 1) SaveBookmark(app);
        if (opt.gotoEvent > 0 && frame == 60) {
            app.events = app.eventsPage == 0 ? FindEvents(app, app.tDays) : app.eventsPage == 1 ? app.cometEvents
                       : app.eventsPage == 3 ? app.historyEvents : app.eventsPage == 4 ? app.voyageEvents
                       : app.eventsPage == 5 ? app.apolloEvents : app.eventsPage == 6 ? app.artemisEvents : app.probeEvents;
            if (opt.gotoEvent <= (int)app.events.size()) {
                const AstroEvent& ev = app.events[opt.gotoEvent - 1];
                StartWarp(app, EventBody(ev), false);
                app.warpEvent = opt.gotoEvent - 1;
            }
        }
        if (opt.probeView > 0 && frame > 180 && app.B[app.target].d.probe >= 0) {
            const Body& pb = app.B[app.target];
            V3 toSun = Norm(app.B[B_SUN].pos - pb.pos), side = Norm(Cross(toSun, Y_UP));
            V3 dir = Norm(toSun * 0.6 + side * 0.7 + Y_UP * 0.4);
            SetShipWorld(app, pb.pos + dir * (opt.probeView / 1000.0));
            app.ship.speed = 0;
            app.ship.q = QuatFromBasis(dir * -1.0 - Y_UP * (0.0025 / (opt.probeView / 1000.0)), Y_UP);  // 操縦席の高さの分だけ下を向く
            app.padZoom = true;
        }
        if (opt.tour > 0 && frame == 60) {
            StartTour(app);
            if (app.tourOn && opt.tour > 1 && opt.tour <= (int)app.tourEvents.size()) {
                app.warpT = -1;   // 1 つ目へのワープを取り消して指定の場面へ
                GoTourStop(app, opt.tour - 1);
            }
        }
        if (opt.gotoBookmark > 0 && frame == 60) {
            std::vector<Bookmark> bms = LoadBookmarks(app);
            if (opt.gotoBookmark <= (int)bms.size()) {
                StartWarp(app, bms[opt.gotoBookmark - 1].body, false);
                app.warpBookmark = opt.gotoBookmark - 1;
            }
        }
        UpdateWarp(app, dt);
        UpdateTour(app, dt);
        UpdateAutopilot(app, dt);
        app.testBrake = opt.brakeAt >= 0 && frame * dt >= opt.brakeAt && (opt.stopAt < 0 || frame < (int)(opt.stopAt * 60));   // --stop-at で止めたら逆噴射もやめる
        if (opt.stopAt >= 0 && frame == (int)(opt.stopAt * 60)) app.ship.speed = 0;
        if (opt.shot && frame * dt < opt.throttleSec) {
            const Engine& e = ENGINES[app.ship.engine];
            app.ship.speed = std::min(e.vmax / 1000.0, app.ship.speed + e.accel / 1000.0 * SimDt(app, dt));
            app.ship.thrusting = true;
        }
        double simDt = SimDt(app, dt);
        if (app.physics && !app.autopilot && app.warpT < 0) {
            // 重力の計算の刻みが上限を超えるほど速い時は、時間の進みを抑える
            double maxDt = PhysicsStep(app, ShipWorld(app)) * PHYS_MAX_STEPS;
            if (simDt > maxDt) {
                simDt = maxDt;
                if (app.toastTime <= 0) Toast(app, T(UI_PHYS_SLOW));
            }
        }
        // 天体の時刻: 逆に進める時は逆へ、x0 では止める（自機は SimDt のとおり前へ進む）。探査機の旅はいつも順に
        double bodyDt = app.voyageOn ? simDt : simDt * app.timeSign;
        app.tDays += bodyDt / 86400.0;
        if (!InDateRange(app.tDays)) {   // 惑星の位置を計算できる範囲の端で止める
            double lo = JdnFromDate(DATE_YEAR_MIN, 1, 1) - 2451545.5, hi = JdnFromDate(DATE_YEAR_MAX + 1, 1, 1) - 2451545.5 - 1.0 / 86400;
            app.tDays = std::max(lo, std::min(hi, app.tDays));
            app.paused = true;
            Toast(app, T(UI_TIME_LIMIT));
        }
        // 細かい地形は天体を動かす前に読む: 地表の探査機が同じフレームのうちに新しい地形の上へ置き直され、
        // 自機が古い地形の上の探査機に合わせて置かれたまま地面に押し上げられることがない（ワープした直後など）
        UpdateDetailWindows(app);
        int spinRef = app.ship.ref;
        BodyFrame frame0 = BodyFrameOf(app.B[spinRef]);
        UpdateBodies(app.B, app.tDays);
        ApolloTdeShiftBodies(app);
        ApolloDockPort(app);
        CoRotateWithGround(app, spinRef, frame0);
        UpdateMeteors(app, dt, std::fabs(bodyDt));
        UpdateShip(app, simDt);
        UpdateVoyage(app, dt);
        UpdateRelativityView(app, dt);
        sfx::Update(app.ship.engine, app.ship.thrusting && app.warpT < 0,
                    std::fabs(app.ship.speed) * 1000.0 / ENGINES[app.ship.engine].vmax);
        {
            int track;
            float vol;
            ChooseMusic(app, &track, &vol);
            if (sfx::MusicUpdate(track, vol, (float)dt)) Toast(app, T((UiId)(UI_MUSIC_0 + track)));
        }
        UpdateCamera(app);
        if (opt.voyageTrace && app.voyageOn) {   // 前のフレームからの向き・探査機から見た位置・視野の変化
            static V3 pf, pl, pu;
            static double pfov = 0;
            static bool have = false;
            V3 f = app.cam.fwd, l = app.ship.local, u = app.cam.up;
            auto ang = [](V3 a, V3 b) { return std::atan2(Len(Cross(a, b)), Dot(a, b)) / DEG; };
            if (have) {
                printf("VOYTRACE %s card=%d turn=%.3f deg yaw=%+.3f roll=%.3f move=%.2f m fov=%.2f->%.2f rate=%.0f", FmtDate(app.tDays).c_str(),
                       app.voyCard, ang(pf, f), std::asin(std::max(-1.0, std::min(1.0, Dot(Cross(pf, f), app.cam.up)))) / DEG, ang(pu, u),
                       Len(l - pl) * 1000, pfov / DEG, app.cam.fovy / DEG, app.voyRate);
                if (app.voyPullW > 0) printf(" pull=%.3f", app.voyPullW);   // 天体から離れて軌道ごと見る見方への移り具合
                {   // 天体を回っている時の、画面の 1 秒あたりの周回数
                    const ProbeSeg* sp;
                    V3 r, v;
                    double a, period, screen;
                    if (VoyageOrbitAround(app, -1, &sp, &r, &v, &a, &period, &screen)) printf(" orbits=%.3f", app.voyRate / (period * 86400));
                }
                if (app.apolloMission >= 0) {   // アポロ: 打ち上げからの秒、追う機体、機体の形、先端と進む向き（基準天体に対して）の角度
                    int mission = -1, vehicle = -1;
                    int model = ApolloVehicleOf(app, app.voyProbe, &mission, &vehicle) ? ApolloModel(APOLLO_MISSIONS[mission], vehicle, app.tDays) : -1;
                    double get = (app.tDays - ApolloLaunch(APOLLO_MISSIONS[app.apolloMission])) * 86400;
                    V3 v = ApolloVel(app, app.voyProbe, app.tDays);
                    double nose = -1, elev = 0, dnose = 0, dside = 0;
                    static V3 pn, pr;
                    if (model >= 0) {   // 先端の水平からの角度と、前のフレームからの先端と横軸の回転
                        Quaternion q = ApolloPose(app, app.voyProbe, model);
                        V3 n = FromF(Vector3RotateByQuaternion({0, 0, -1}, q)), r = FromF(Vector3RotateByQuaternion({1, 0, 0}, q));
                        if (Len(v) > 1e-9) nose = ang(n, v);
                        int ref;
                        ApolloVel(app, app.voyProbe, app.tDays, &ref);
                        elev = 90 - ang(n, app.B[app.voyProbe].pos - app.B[ref].pos);
                        dnose = ang(pn, n);
                        dside = ang(pr, r);
                        pn = n;
                        pr = r;
                    }
                    printf(" get=%.1f probe=%d model=%d nose=%.1f elev=%.1f dnose=%.2f dside=%.2f speed=%.4f earth=%.0f", get, app.voyProbe, model, nose, elev, dnose, dside,
                           Len(v) / 86400, Len(app.B[app.voyProbe].pos - app.B[B_EARTH].pos));
                    if (model >= 0) {   // 画面の上の機体の見た目の真ん中（画素）と、見かけの大きさ（原点から最も遠い頂点までの画素）
                        double mid = 0, size = app.probeOuter[model];
                        ArtemisFrame(app, model, &mid, &size);
                        V3 cen = app.B[app.voyProbe].pos + FromF(Vector3RotateByQuaternion({0, 0, -1}, ApolloPose(app, app.voyProbe, model))) * mid;
                        V3 rel = ViewRel(app, cen);
                        Vector2 sp;
                        if (Project(app.cam, rel, &sp))
                            printf(" sx=%.0f sy=%.0f spx=%.1f", sp.x, sp.y, app.probeOuter[model] / Len(rel) * app.cam.focal);
                        else
                            printf(" sx=nan sy=nan spx=0");
                        ApolloPieces tv;   // 機体と部品が入る見方の割合と大きさ
                        if (ApolloPiecesAt(app, app.apolloMission, &tv)) printf(" camW=%.3f camSize=%.4f", tv.camW, tv.camSize);
                    }
                    int other = vehicle >= 0 ? ApolloBody(app, app.apolloMission, 1 - vehicle) : -1;   // もう一方の機体との距離（km）と、その機体の形
                    if (other >= 0 && Len(app.B[other].pos) < 1e12)
                        printf(" other=%d omodel=%d sep=%.4f", other, ApolloModel(APOLLO_MISSIONS[mission], 1 - vehicle, app.tDays), Len(app.B[other].pos - app.B[app.voyProbe].pos));
                }
                printf("\n");
            }
            pf = f;
            pu = u;
            pl = l;
            pfov = app.cam.fovy;
            have = true;
        }
        if (app.toastTime > 0) app.toastTime -= dt;

#if defined(__EMSCRIPTEN__)
        // ファイルが届くたびに組み込む。最初の画面を出すまでは組み込まない（起動中に届いた分で最初の画面が遅れる）
        if (static int lastPending = -1; frame >= 1 && DeferredAssetsPending() != lastPending) {
            lastPending = DeferredAssetsPending();
            RefreshDeferredAssets(app);
            if (lastPending == 0 && !g_dumpTimes.empty()) {
                DumpPositions(g_dumpTimes, g_dumpOnly);
                printf("POS-END\n");
                fflush(stdout);
                g_dumpTimes.clear();
            }
        }
        {   // ページの大きさが変わったら描画の大きさも合わせる
            int w = WebViewW(), h = WebViewH();
            if (w != GetScreenWidth() || h != GetScreenHeight()) SetWindowSize(w, h);
            g_dpiScale = (float)WebDpiScale();
        }
#endif
        BeginDrawing();
        // 画質「低」: 星空と 3D を縮小バッファに描いて拡大する（HUD は等倍）
#if defined(__EMSCRIPTEN__)
        UpdateAutoRes(app, GetFrameTime(), WebPresentSec());
#endif
        bool lowRes = QUALITY_SCALE[app.quality] * app.autoRes < 1.0f;
        float rk = QUALITY_SCALE[app.quality] * app.autoRes * GetRenderWidth() / std::max(1, GetScreenWidth());
#if defined(__EMSCRIPTEN__)
        if (QUALITY_SCALE[app.quality] < 1.0f) rk /= g_dpiScale;   // ブラウザ版の画質「低」: 3D は画面の倍率を掛けない画素数で（2D の表示だけ細かく）
#endif
        if (lowRes) {
            int w = std::max(1, (int)(GetScreenWidth() * rk)), h = std::max(1, (int)(GetScreenHeight() * rk));
            if (app.lowRes.texture.width != w || app.lowRes.texture.height != h) {
                if (app.lowRes.id) UnloadRenderTexture(app.lowRes);
                app.lowRes = LoadRenderTexture(w, h);
                SetTextureFilter(app.lowRes.texture, TEXTURE_FILTER_BILINEAR);
            }
            BeginTextureMode(app.lowRes);
            // rlPushMatrix は rlgl 内部の変換行列を使い続けて毎フレーム縮小が重なるので、modelview に直接掛ける
            rlLoadIdentity();
            rlScalef(rk, rk, 1);
        }
        ClearBackground({1, 2, 6, 255});
        UpdateMarsDust(app);
        UpdateExposure(app, (float)dt);
        UpdateFaintSky(app, dt);
        {
            Camera3D sky = {{0, 0, 0}, {0, 0, -1}, {0, 1, 0}, 60, CAMERA_PERSPECTIVE};
            BeginMode3D(sky);
            DrawMilkyWay(app);
            DrawZodiacalLight(app);
            EndMode3D();
            if (lowRes) rlScalef(rk, rk, 1);   // EndMode3D で modelview が単位行列に戻るので、縮小を掛け直す
        }
        UpdateSkyParallax(app.sky, (app.cam.pos - app.B[0].pos) * (1 / PC_KM), app.tDays / 365.25 + g_skyEpochYears);
        DrawDeepSky(app);
        DrawStars(app);
        DrawAsteroids(app);
        {
            Camera3D sky = {{0, 0, 0}, {0, 0, -1}, {0, 1, 0}, 60, CAMERA_PERSPECTIVE};
            BeginMode3D(sky);
            DrawSkyAtmosphere(app);   // 昼は星を隠す
            DrawAirglow(app, false);
            DrawNlc(app, false);
            DrawAurora(app, false);
            EndMode3D();
            if (lowRes) rlScalef(rk, rk, 1);
        }
        DrawSunGlowAndDots(app);  // 3D より先に描き、手前の天体や自機で隠れるようにする

        Camera3D dummy = {{0, 0, 0}, {0, 0, -1}, {0, 1, 0}, 60, CAMERA_PERSPECTIVE};
        BeginMode3D(dummy);
        if (app.showOrbits) DrawOrbits(app);
        DrawCometTails(app);
        DrawBodies(app);
        DrawOrbitsFront(app);   // 軌道の線の、天体の手前で天体に重なる所（DrawOrbits で覚えた分）
        if (app.showOrbits) DrawRoverPath(app);
        DrawProbes(app);
        if (app.photoMode < 2) DrawShipPass(app, dt);
        EndMode3D();
        if (lowRes) rlScalef(rk, rk, 1);
        DrawSunGlareOver(app);   // 大気の中から見た太陽のまぶしさは、手前の月なども覆う
        if (lowRes) {
            EndTextureMode();
            // 半透明の描画でバッファのアルファが下がっているので、ブレンドせずにそのまま写す
            Texture2D t = app.lowRes.texture;
            rlDrawRenderBatchActive();
            rlDisableColorBlend();
            DrawTexturePro(t, {0, 0, (float)t.width, -(float)t.height}, {0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()},
                           {0, 0}, 0, WHITE);
            rlDrawRenderBatchActive();
            rlEnableColorBlend();
        }

        {   // 2D の表示: 文字の大きさの設定に合わせて拡大して描く
            Cam real = app.cam;
            float k = UiScale(real);
            app.cam = UiCam(real);
            g_uiK = k;
            rlPushMatrix();
            rlScalef(k, k, 1);
            DrawSkyLabels(app);
            g_txtHalo = true;
            if (app.photoMode == 0) HudScrim(app.cam, app.voyageOn ? 130.0f : 120.0f, app.voyageOn ? 235.0f : app.tourOn ? 330.0f : 165.0f);
            if (app.warpT < 0 && app.photoMode == 0) DrawMarkers(app);
            DrawWarpEffect(app);
            DrawHUD(app);
            rlPopMatrix();
            g_uiK = 1;
            g_txtHalo = false;
            app.cam = real;
        }

        frame++;
        if (!opt.shot && frame % 1800 == 0) SaveResume(app);   // 30 秒ごと（ブラウザ版は閉じる時に保存できないので）
        if (opt.trace && frame % 60 == 0) {
            const Body& tb = app.B[app.target];
            int mt;
            float mv;
            ChooseMusic(app, &mt, &mv);
            printf("t=%3ds engine=%d speed=%.6g km/s dist=%s ap=%d phase=%s remain=%s music=%d vol=%.2f\n", frame / 60, app.ship.engine + 1, app.ship.speed,
                   FmtDist(SurfaceDist(tb, ShipWorld(app))).c_str(), app.autopilot ? 1 : 0,
                   app.autopilot ? UI_EN[app.apPhase] : "-", FmtDist(app.apRemain).c_str(), mt, mv);
            fflush(stdout);
        }
        // 確認用（--trace）: 最後の 60 フレームの機首の向きの変化と、最後のフレームのターゲットの向き・距離・方位計の値
        static V3 fwd60;
        if (opt.trace && frame == opt.frames - 60) fwd60 = app.cam.fwd;
        if (opt.trace && frame == opt.frames) {
            const Body& tb = app.B[app.target];
            V3 td = CamRel(app.cam, tb.pos);
            auto angle = [](V3 a, V3 b) { return std::atan2(Len(Cross(a, b)), Dot(a, b)) / DEG; };   // acos より 0° 付近で正確
            double ang = angle(td, app.cam.fwd), drift = angle(fwd60, app.cam.fwd);
            CompassFrame cf = GetCompass(app);
            V3 sw = ShipWorld(app);
            bool finite = std::isfinite(sw.x) && std::isfinite(sw.y) && std::isfinite(sw.z) && std::isfinite(app.cam.fwd.x);
            printf("CHECK %d|%s|active=%d|warp=%.2f|ref=%s|surf=%s|ang=%.2f|drift=%.4f|hdg=%.1f|pitch=%.1f|roll=%.1f|finite=%d\n", app.target,
                   tb.d.en, tb.active ? 1 : 0, app.warpT, app.B[app.ship.ref].d.en, FmtDist(SurfaceDist(tb, sw)).c_str(), ang, drift,
                   cf.heading, cf.pitch, cf.roll, finite ? 1 : 0);
            fflush(stdout);
        }
        bool quitAfterShot = opt.shot && frame == opt.frames;
        if (quitAfterShot) SaveScreenshot(opt.shot);
        if (opt.shot && opt.shotEvery > 0 && frame % opt.shotEvery == 0) {
            std::string f = opt.shot;
            size_t dot = f.rfind('.');
            char num[16];
            snprintf(num, sizeof num, "_%04d", frame);
            f.insert(dot == std::string::npos ? f.size() : dot, num);
            SaveScreenshot(f.c_str());
            if (opt.trace) {   // 確認用: 保存したフレームの、基準天体の表面からの高度 km
                printf("FRAME %d alt %.3f\n", frame, SurfaceDist(app.B[app.ship.ref], ShipWorld(app)));
                fflush(stdout);
            }
        }
        if (IsKeyPressed(KEY_F12)) {
            std::time_t now = std::time(nullptr);
            char name[64];
            std::strftime(name, sizeof name, "screenshot_%Y%m%d_%H%M%S.png", std::localtime(&now));
            // ピクチャ/SolarSystemVoyager に保存。できなければカレントフォルダ
            std::string dir = ScreenshotDir();
            std::string msg;
            if (!dir.empty() && SaveScreenshot((dir + name).c_str())) msg = std::string(T(UI_SHOT_SAVED)) + "SolarSystemVoyager/" + name;
            else if (SaveScreenshot(name)) msg = std::string(T(UI_SHOT_SAVED_CWD)) + name;
            else msg = std::string(T(UI_SHOT_FAILED)) + name;
            Toast(app, msg.c_str());
        }
        EndDrawing();
#if defined(__EMSCRIPTEN__)
        if (frame == 1) WebLoadDone();   // 最初の画面を描いてから読み込み画面を消す
#endif
        if (quitAfterShot) break;
    }

    if (!opt.shot) SaveResume(app);
    UnloadMesh(app.sphere);
    for (Mesh& m : app.ringMesh) UnloadMesh(m);
    for (Mesh& m : app.shapeMesh) UnloadMesh(m);
    for (Mesh& m : app.shipPart) UnloadMesh(m);
    for (Mesh& m : app.probeMesh) UnloadMesh(m);
    UnloadShader(app.shipShader);
    UnloadShader(app.shader);
    UnloadShader(app.skyShader);
    UnloadSkyGlow(app);
    UnloadLimbAir(app);
    UnloadEclipseLimb();
    UnloadClouds();
    UnloadRingIce();
    UnloadMarsDust();
    UnloadAurora(app);
    UnloadShader(app.nlcShader);
    UnloadGiantAurora(app);
    UnloadLaunchPad();
    UnloadGroundShadow();
    UnloadLightning();
    UnloadDunes();
    UnloadShader(app.plumeShader);
    UnloadShader(app.entryShader);
    UnloadShader(app.geyserMat.shader);
    UnloadMesh(app.geyserGrid);
    UnloadMesh(app.terrainMesh);
    if (g_clip.m.vaoId) UnloadMesh(g_clip.m);
    UnloadShader(app.miniShader);
    UnloadShader(app.beltShader);
    if (app.beltVao) rlUnloadVertexArray(app.beltVao);
    if (app.beltVbo) rlUnloadVertexBuffer(app.beltVbo);
    if (app.earthTex) { UnloadTexture(app.earthColor); UnloadTexture(app.earthData); }
    if (app.earthMonths.id) UnloadTexture(app.earthMonths);
    if (app.earthClouds.id) UnloadTexture(app.earthClouds);
    if (app.moonTex) { UnloadTexture(app.moonColor); UnloadTexture(app.moonData); }
    if (app.moonRock.id) UnloadTexture(app.moonRock);
    if (app.marsTi.id) UnloadTexture(app.marsTi);
    if (app.milkyWay.id) UnloadTexture(app.milkyWay);
    for (Texture2D& t : app.deepSkyTex) UnloadTexture(t);
    for (Texture2D& t : app.ringTex)
        if (t.id) UnloadTexture(t);
    for (App::BodyMap& m : app.maps) {
        UnloadTexture(m.color);
        UnloadTexture(m.mask);
        if (m.data.id) UnloadTexture(m.data);
    }
    if (app.lowRes.id) UnloadRenderTexture(app.lowRes);
    sfx::Shutdown();
    if (g_jpFont) UnloadFont(g_font);
    CloseWindow();
    return 0;
}
