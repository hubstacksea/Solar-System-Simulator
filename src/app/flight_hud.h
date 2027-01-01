// 飛んでいる時の計器。箱を使わず四隅と下の中央に文字だけを置く。コックピットの視点では、まん中を囲む速度と高度の弧も出す

// 地上の表示で集めた文字（DrawGroundView が入れる）
struct GroundText { std::string where, place, target, rise; bool imagined = false; };
static GroundText g_gndText;

static void TxtR(const char* s, float right, float y, float size, Color c) { Txt(s, right - TxtW(s, size), y, size, c); }
// エンジンの最高速度
static std::string HudVmaxText(const Engine& e) {
    char b[64];
    double v = e.vmax / 1000.0;
    if (e.dialUnit == 3) { snprintf(b, sizeof b, "%.3g %s", v / LY_KM, T(UI_LY_PER_S)); return b; }
    if (e.dialUnit == 2) { snprintf(b, sizeof b, "%.5g c", v / C_KMS); return b; }
    if (e.dialUnit == 0) return Grouped(v * 3600, 0) + " km/h";
    return Grouped(v, v < 10 ? 1 : 0) + " km/s";
}

static void HudSpeedText(const App& app, std::string* num, std::string* unit, std::string* sub) {
    double v = app.ship.speed, a = std::fabs(v);
    char b[64];
    sub->clear();
    if (ENGINES[app.ship.engine].dialUnit == 3 && a > 0.001 * LY_KM) {
        snprintf(b, sizeof b, "%.4f", v / LY_KM);
        *num = b;
        *unit = T(UI_LY_PER_S);
    } else if (a < 1) {
        *num = Grouped(v * 3600, a * 3600 < 99.95 && a > 0 ? 1 : 0);
        *unit = "km/h";
    } else if (a < 0.1 * C_KMS) {
        *num = Grouped(v, a < 100 ? 2 : 0);
        *unit = "km/s";
        if (a > 0.001 * C_KMS) { snprintf(b, sizeof b, "%.4f c", v / C_KMS); *sub = b; }
    } else {
        double k = a / C_KMS;
        snprintf(b, sizeof b, "%.4f", v / C_KMS);
        *num = k >= 1000 ? Grouped(v / C_KMS, 0) : k >= 2 ? Grouped(v / C_KMS, 1) : std::string(b);
        *unit = "c";
    }
}

// 速度のメーター: 横に並んだ、右へ行くほど高くなる縦棒を、最高速度に対する今の速さの分だけ左から光らせる
static void DrawSpeedBars(float x0, float x1, float base, double u, Color lit) {
    const float pitch = 7, w = 3.6f;
    const int n = std::max(16, (int)((x1 - x0 + pitch - w) / pitch));
    const float p = (x1 - x0 - w) / (n - 1);
    for (int i = 0; i < n; i++) {
        float h = 3 + 15.0f * i / (n - 1), x = x0 + p * i;
        float on = (float)std::max(0.0, std::min(1.0, u * n - i));   // 境目の棒は、途中の明るさで滑らかに
        if (i == 0 && u > 0) on = std::max(on, 0.35f);               // 動いていれば 1 本目は光る
        DrawRectangleRec({x - 1, base - h - 1, w + 2, h + 2}, {0, 0, 0, (unsigned char)(80 + 60 * g_hudDay)});
        DrawRectangleRec({x, base - h, w, h}, Fade(HUD_SUB, 0.3f + 0.35f * g_hudDay));
        if (on > 0) DrawRectangleRec({x, base - h, w, h}, Fade(lit, on));
    }
}

// 下の中央: 速度とエンジン。区切りの線は 1〜8 のエンジン
static void DrawHudEngine(const App& app, bool arc) {
    const Cam& c = app.cam;
    const Engine& e = ENGINES[app.ship.engine];
    std::string num, unit, sub;
    HudSpeedText(app, &num, &unit, &sub);
    double u = std::fabs(app.ship.speed) / (e.vmax / 1000.0);
    bool over = !app.physics && u > 1.001, rev = app.ship.speed < 0;
    std::string note = over ? T(UI_OVERSPEED) : rev ? T(UI_REVERSE) : std::string(T(UI_MAXSPD)) + " " + HudVmaxText(e);
    if (HudDetail()) {
        char b[64];
        snprintf(b, sizeof b, "   %s m/s%s", Grouped(e.accel, e.accel < 100 ? 1 : 0).c_str(), g_jpFont ? "²" : "^2");
        note += b;
    }
    Color nc = over ? Color{255, 110, 90, 255} : rev ? Color{255, 180, 90, 255} : HUD_SUB;
    char name[96];
    snprintf(name, sizeof name, "%d  %s", app.ship.engine + 1, TR(e.jp, e.en));
    if (!arc) {
        Rectangle r0 = EngineButtonRect(c, 0);
        float cx = c.W * 0.5f, by = r0.y + r0.height - 14;
        float gap = app.cockpit ? 16 : 40;   // 自機の噴射の炎を避ける
        float uw = TxtW(unit.c_str(), 17);
        Rectangle r7 = EngineButtonRect(c, ENGINE_COUNT - 1);
        DrawSpeedBars(r0.x, r7.x + r7.width, by - 3, u, over || rev ? nc : HUD_OWN);
        const float ty = by - 20;   // 文字はメーターの上
        TxtR(unit.c_str(), cx - gap, ty - 26, 17, HUD_SUB);
        TxtR(num.c_str(), cx - gap - uw - 7, ty - 49, 46, over ? nc : HUD_INK);
        if (!sub.empty()) TxtR(sub.c_str(), cx - gap - uw - 9, ty - 64, 15, HUD_SUB);
        Txt(name, cx + gap, ty - 48, 19, HUD_ENG);
        Txt(note.c_str(), cx + gap, ty - 24, 16, nc);
        for (int i = 0; i < ENGINE_COUNT; i++) {
            Rectangle r = EngineButtonRect(c, i);
            const bool on = i == app.ship.engine;
            DrawRectangleRec({r.x, by + 1, r.width, 6}, {0, 0, 0, 90});
            DrawRectangleRec({r.x, by + 2, r.width, 4}, on ? HUD_ENG : Fade(HUD_SUB, 0.36f));
        }
        return;
    }
    // 操縦席: 下の弧にエンジン
    float R = HudArcR(c);
    Vector2 o = HudArcCtr(c);
    for (int i = 0; i < ENGINE_COUNT; i++) {
        float a = 128 - 76 * (i + 0.5f) / ENGINE_COUNT, h = 76.0f / ENGINE_COUNT * 0.44f;
        bool on = i == app.ship.engine;
        DrawRing(o, R - 7, R + 2, a - h - 0.4f, a + h + 0.4f, 12, {0, 0, 0, 90});
        DrawRing(o, R - (on ? 5.0f : 3.0f), R, a - h, a + h, 12, on ? HUD_ENG : Fade(HUD_SUB, 0.42f));
        char b[4];
        snprintf(b, sizeof b, "%d", i + 1);
        TxtC(b, o.x + std::cos(a * (float)DEG) * (R + 13), o.y + std::sin(a * (float)DEG) * (R + 13) - 7, 14, on ? HUD_ENG : HUD_SUB);
    }
    TxtC(name + 3, o.x, std::min(c.H - 24, o.y + R + 24), 19, HUD_ENG);
}

// 操縦席: 左に速度（今のエンジンの最高速度まで）、右に高度（対数）。高度が 100 万 km を超えたらターゲットまでの距離
static void DrawHudArcs(const App& app, int nearest, double alt, double tdist) {
    const Cam& c = app.cam;
    float R = HudArcR(c);
    Vector2 o = HudArcCtr(c);
    const Engine& e = ENGINES[app.ship.engine];
    auto at = [&](float a, float r) { return Vector2{o.x + std::cos(a * (float)DEG) * r, o.y + std::sin(a * (float)DEG) * r}; };
    auto ticks = [&](bool left, Color col) {
        DrawRing(o, R - 9, R + 5, left ? 142.0f : -38.0f, left ? 218.0f : 38.0f, 48, {0, 0, 0, 70});   // 明るい地面の上でも見えるように
        for (int i = 0; i <= 20; i++) {
            float a = left ? 142 + 76 * i / 20.0f : 38 - 76 * i / 20.0f;
            bool big = i % 5 == 0;
            DrawLineEx(at(a, R), at(a, R + (big ? 12.0f : 6.0f)), 3.0f, {0, 0, 0, 70});
            DrawLineEx(at(a, R), at(a, R + (big ? 11.0f : 5.0f)), 1.2f, Fade(col, big ? 0.9f : 0.5f));
        }
        DrawRing(o, R - 1, R + 1, left ? 142.0f : -38.0f, left ? 218.0f : 38.0f, 48, Fade(col, 0.5f));
    };
    ticks(true, HUD_OWN);
    double vmax = e.vmax / 1000.0, u = std::min(1.0, std::fabs(app.ship.speed) / vmax);
    bool over = !app.physics && std::fabs(app.ship.speed) > vmax * 1.001;
    if (u > 0.002) DrawRing(o, R - 7, R - 2, 142, (float)(142 + 76 * u), 48, over ? Color{255, 110, 90, 255} : HUD_OWN);
    std::string num, unit, sub, top = HudVmaxText(e);
    HudSpeedText(app, &num, &unit, &sub);
    Vector2 q = at(218, R + 16), z = at(142, R + 16);
    TxtR(top.c_str(), q.x, q.y - 9, 14, HUD_SUB);
    TxtR("0", z.x, z.y - 7, 14, HUD_SUB);
    float lx = o.x - R - 18;
    LabelPlate(lx - std::max(TxtW(num.c_str(), 42), 60.0f), o.y - 30, std::max(TxtW(num.c_str(), 42), 60.0f), sub.empty() ? 66 : 84, 1);
    TxtR(num.c_str(), lx, o.y - 30, 42, HUD_INK);
    TxtR((app.ship.speed < 0 ? std::string(T(UI_REVERSE)) + "  " + unit : over ? std::string(T(UI_OVERSPEED)) + "  " + unit : unit).c_str(), lx, o.y + 15, 17, over ? Color{255, 110, 90, 255} : HUD_SUB);
    if (!sub.empty()) TxtR(sub.c_str(), lx, o.y + 36, 15, HUD_SUB);
    if (app.showInfo) return;   // 右は天体の情報に譲る
    bool far = alt > 1e6;
    Color rc = far ? HUD_TGT : HUD_INK;
    double d = far ? tdist : alt, lo = far ? 4 : -2, hi = far ? 10 : 6;   // log10 km
    if (far && d > 1e10) { lo = 10; hi = 16; }
    ticks(false, far ? HUD_TGT : HUD_SUB);
    double w = std::max(0.0, std::min(1.0, (std::log10(std::max(d, 1e-9)) - lo) / (hi - lo)));
    if (w > 0.002) DrawRing(o, R - 7, R - 2, (float)(38 - 76 * w), 38, 48, Fade(rc, 0.85f));
    q = at(-38, R + 16); z = at(38, R + 16);
    Txt(FmtDist(std::pow(10.0, hi)).c_str(), q.x, q.y - 9, 14, HUD_SUB);
    Txt(FmtDist(std::pow(10.0, lo)).c_str(), z.x, z.y - 7, 14, HUD_SUB);
    std::string ds = FmtDist(std::max(0.0, d));
    size_t sp = ds.rfind(' ');
    float rx = o.x + R + 18;
    std::string un = (sp == std::string::npos ? "" : ds.substr(sp + 1)) + "  " + (far ? TR(app.B[app.target].d.jp, app.B[app.target].d.en) : std::string(T(UI_ALT)) + " " + TR(app.B[nearest].d.jp, app.B[nearest].d.en));
    LabelPlate(rx, o.y - 30, std::max(TxtW(un.c_str(), 17), TxtW(ds.substr(0, sp).c_str(), 35)), 66, 1);
    Txt(ds.substr(0, sp).c_str(), rx, o.y - 24, 35, rc);
    Txt(un.c_str(), rx, o.y + 15, 17, HUD_SUB);
}

// 上の中央の方位。機首の向きの文字は詳細表示の時だけ。照準の横線は機体の傾き
static void DrawHudCompass(const App& app, float half, float y) {
    const Cam& c = app.cam;
    CompassFrame cf = GetCompass(app);
    float cx = c.W * 0.5f;
    const double range = 50;
    for (int deg = -180; deg <= 540; deg += 5) {
        double dd = deg - cf.heading;
        if (std::fabs(dd) > range) continue;
        float x = (float)(cx + dd / range * half), al = 1 - 0.78f * (float)(std::fabs(dd) / range);
        DrawLineEx({x, y}, {x, y + (deg % 45 == 0 ? 9.0f : deg % 15 == 0 ? 7.0f : 4.0f)}, 1.2f, Fade(HUD_INK, al));
        if (deg % 45) continue;
        int d = ((deg % 360) + 360) % 360;
        char b[16];
        snprintf(b, sizeof b, "%d°", d);
        TxtC(cf.local ? T((UiId)(UI_DIR0 + d / 45 * 2)) : b, x, y + 11, 16, Fade(HUD_INK, al));
    }
    V3 td = app.B[app.target].pos - c.pos;
    double th = std::atan2(Dot(td, cf.east), Dot(td, cf.north)) / DEG - cf.heading;
    while (th > 180) th -= 360;
    while (th < -180) th += 360;
    float tx = (float)(cx + std::max(-range, std::min(range, th)) / range * half);
    DrawCircleV({tx, y - 3}, 3, HUD_TGT);
    DrawTriangle({cx, y - 1}, {cx + 5, y - 9}, {cx - 5, y - 9}, HUD_OWN);
    if (HudDetail()) {
        char b[160];
        snprintf(b, sizeof b, "%s %.1f°   %s %+.1f°   %s %+.1f°", cf.local ? T(UI_HEADING) : T(UI_ECL_LON), cf.heading,
                 cf.local ? T(UI_PITCH) : T(UI_ECL_LAT), cf.pitch, T(UI_ROLL), cf.roll);
        TxtC(b, cx, y + 32, 15, HUD_SUB);
    }
    float rr = (float)(cf.roll * DEG);
    Vector2 o = {cx, c.H * 0.5f}, d = {std::cos(rr), -std::sin(rr)};
    Color k = Fade(HUD_OWN, 0.75f);
    Color sh = {0, 0, 0, 100};
    DrawLineEx({o.x - d.x * 21, o.y - d.y * 21}, {o.x - d.x * 8, o.y - d.y * 8}, 3.4f, sh);
    DrawLineEx({o.x + d.x * 21, o.y + d.y * 21}, {o.x + d.x * 8, o.y + d.y * 8}, 3.4f, sh);
    DrawCircleLinesV(o, 4, sh);
    DrawCircleLinesV(o, 3, k);
    DrawLineEx({o.x - d.x * 20, o.y - d.y * 20}, {o.x - d.x * 9, o.y - d.y * 9}, 1.4f, k);
    DrawLineEx({o.x + d.x * 20, o.y + d.y * 20}, {o.x + d.x * 9, o.y + d.y * 9}, 1.4f, k);
}

static void DrawFlightHud(App& app) {
    const Cam& c = app.cam;
    const Ship& s = app.ship;
    const Engine& e = ENGINES[s.engine];
    V3 sw = ShipWorld(app);
    const bool arc = HudArc(app);
    int nearest = 0;
    double nearestAlt = 1e300;
    for (size_t i = 0; i < app.B.size(); i++) {
        if (!app.B[i].active) continue;
        if (app.B[i].d.kind == KIND_PROBE && Len(sw - app.B[i].pos) > 100) continue;   // 探査機・人工衛星は、すぐそばの時だけ
        V3 rel = sw - app.B[i].pos;
        double d = Len(rel), alt = d - SurfaceRadius(app.B[i], rel * (1.0 / d));
        if (alt < nearestAlt) { nearestAlt = alt; nearest = (int)i; }
    }
    nearestAlt = std::max(0.0, nearestAlt);
    const Body& tb = app.B[app.target];
    double tdist = std::max(0.0, SurfaceDist(tb, sw));
    g_gndText = {};
    DrawGroundView(app);   // 地平線と方位、流星。文字は g_gndText へ
    const GroundText& G = g_gndText;
    char b[320];
    // 左上: 今いる所
    const float M = c.W < 700 ? 14.0f : 26.0f;
    std::vector<std::pair<std::string, Color>> L, Rr;
    std::string head = TR(app.B[nearest].d.jp, app.B[nearest].d.en);
    if (!G.where.empty()) {
        if (!G.place.empty()) head = G.place;
        L.push_back({G.where, HUD_SUB});
        if (G.imagined) L.push_back({T(UI_GND_IMAGINED), {255, 190, 140, 255}});
    }
    if (G.where.empty() || nearestAlt > 0.1) L.push_back({std::string(T(UI_ALT)) + " " + FmtDist(nearestAlt), HUD_SUB});
    if (app.frameLock || s.ref != nearest)
        L.push_back({std::string(T(UI_FRAME)) + " " + (app.frameLock ? T(UI_FRAME_SHIP) : TR(app.B[s.ref].d.jp, app.B[s.ref].d.en)), HUD_SUB});
    if (app.physics && Massive(app.B[s.ref])) {
        double peri, apo, period;
        const char* nm = TR(app.B[s.ref].d.jp, app.B[s.ref].d.en);
        if (OrbitInfo(app, &peri, &apo, &period)) {
            snprintf(b, sizeof b, T(UI_HUD_APSIDES), FmtDist(peri).c_str(), FmtDist(apo).c_str());
            L.push_back({b, HUD_OWN});
            snprintf(b, sizeof b, T(UI_HUD_PERIOD), FmtDuration(period).c_str(), nm);
            L.push_back({b, HUD_OWN});
        } else {
            snprintf(b, sizeof b, T(UI_PHYS_ESCAPE), nm);
            L.push_back({b, HUD_OWN});
        }
    }
    // 右上: ターゲット
    snprintf(b, sizeof b, "%s ・ %s %s", FmtDist(tdist).c_str(), T(UI_LIGHT), FmtDuration(tdist / C_KMS).c_str());
    Rr.push_back({b, HUD_SUB});
    if (!G.target.empty()) {   // 名前は上にあるので省く
        std::string nm = TR(tb.d.jp, tb.d.en), t = G.target;
        if (t.compare(0, nm.size(), nm) == 0) t = t.substr(std::min(t.size(), nm.size() + 3));
        Rr.push_back({t, HUD_SUB});
    }
    if (!G.rise.empty()) Rr.push_back({G.rise, HUD_SUB});
    const float right = c.W - M - (app.touchUI ? TouchButtonRect(c, TB_MENU).width + 12 : 0);
    const float half = std::min(150.0f, c.W * 0.16f), colw = c.W * 0.5f - half - M - 14;
    const bool tight = colw < 190;   // 狭い画面: 方位は左右の文字の下へ
    const float cw = tight ? c.W * 0.5f - M - 8 : colw;
    float hs = FitSize(head.c_str(), 23, cw), ly = 16 + 30, ry = ly;
    Txt(head.c_str(), M, 16, hs, HUD_INK);
    for (auto& l : L) { Txt(l.first.c_str(), M, ly, FitSize(l.first.c_str(), 17, cw), l.second); ly += 23; }
    float rw = cw - (c.W - M - right);
    TxtR(TR(tb.d.jp, tb.d.en), right, 16, FitSize(TR(tb.d.jp, tb.d.en), 23, rw), HUD_TGT);
    for (auto& l : Rr) { TxtR(l.first.c_str(), right, ry, FitSize(l.first.c_str(), 17, rw), l.second); ry += 23; }
    g_hudTopL = ly; g_hudTopR = ry;
    g_hudArrowTop = tight ? std::max(ly, ry) + 64 : 88;
    DrawHudCompass(app, half, tight ? std::max(ly, ry) + 14 : 24);
    g_hudGlobe = {};
    // 球のミニマップの高さは、上の行が増えたり減ったりしても動かないよう、出うる行の数で決める
    int slots = (c.H < 500 ? 2 : 3) + (G.imagined ? 1 : 0) + (app.physics ? 2 : 0);
    DrawMiniGlobe(app, nearest, nearestAlt, std::max(ly, 46 + 23.0f * slots) + 8);
    // 左下: 日時と時間の進み
    const float low = app.touchUI && c.W < 700 ? c.H - 92 : app.touchUI ? std::min(c.H, TouchButtonRect(c, TB_WARP).y - 8) : c.H - 14;
    int level = TimeLevel(app);
    std::string ts = app.paused ? T(UI_PAUSED) : level == 1 ? std::string(T(UI_REALTIME)) + " ×1" : level == 0 ? T(UI_TIME_FROZEN) : TimeScaleName(app);
    Color tc = app.paused ? Color{255, 160, 80, 255} : level == 1 ? HUD_GO : level == 0 ? Color{150, 200, 255, 255} : level < 0 ? Color{255, 190, 140, 255} : HUD_TGT;
    std::string date = FmtDate(app.tDays);
    float y = low - 44;
    if (c.W < 700 && !app.touchUI) y -= 72;   // 狭い画面では下の中央の上の段へ
    g_hudTourLow = app.touchUI ? std::min(y, TouchButtonRect(c, TB_WARP).y) - 10 : 0;
    Txt(date.c_str(), M, y, 18, HUD_INK);
    if (g_skyEpochYears != 0) ts += std::string("   ") + T(UI_SKY_EPOCH_SHORT) + " " + SkyEpochText();
    Txt(ts.c_str(), M, y + 23, 17, tc);
#if defined(__EMSCRIPTEN__)
    if (int pend = DeferredAssetsPending(); pend > 0) {
        snprintf(b, sizeof b, T(UI_LOADING), pend);
        Txt(b, M, y - 46, 15, HUD_TGT);
    }
#endif
    if (HudDetail()) {
        if (app.autoRes < 1) snprintf(b, sizeof b, T(UI_FPS_AUTORES), GetFPS(), (int)(app.autoRes * 100 + 0.5f));
        else snprintf(b, sizeof b, "%d FPS", GetFPS());
        Txt(b, M, y - 44, 14, HUD_SUB);
    }
    double hint = std::max(0.0, std::min(1.0, (22 - GetTime()) / 2));   // 操作の案内は始めの 20 秒だけ
    if ((hint > 0 || HudDetail()) && !app.touchUI && !app.tourOn)
        Txt(T(UI_HUD_HINT), M, y - 23, 15, Fade(HUD_SUB, HudDetail() ? 1.0f : (float)hint));
    // 右下: 到着までの時間か、自動操縦の様子
    double scale = ShipTimeScale(app);
    auto eta = [&](double sec) {
        std::string r = FmtDuration(sec);
        if (scale > 1 && std::isfinite(sec) && r != "---") r += std::string(" (") + T(UI_REAL_TIME_ETA) + " " + FmtDuration(sec / scale) + ")";
        return r;
    };
    if (!app.showInfo) {
        float ex = c.W - M, ey = y, ew = c.W < 700 ? c.W * 0.5f - M : c.W * 0.5f - 190 - M;
        std::string l1, l2;
        Color k1 = HUD_INK, k2 = HUD_SUB;
        if (app.autopilot) {
            l1 = std::string(T(UI_AP)) + "  " + T((UiId)app.apPhase);
            l2 = std::string(T(UI_AP_REMAIN)) + " " + FmtDist(app.apRemain) + (app.apAutoEngine ? std::string(" ・ ") + T(UI_AP_AUTO_ENGINE) : "");
            k1 = HUD_GO;
            if (s.speed > 0) TxtR((std::string(T(UI_ETA)) + " " + eta(tdist / s.speed)).c_str(), ex, ey - 23, 16, HUD_SUB);
        } else {
            std::string m = std::string(T(UI_ETA_MAX)) + " " + eta(tdist / (e.vmax / 1000.0));
            if (s.speed > 0) { l1 = std::string(T(UI_ETA)) + " " + eta(tdist / s.speed); l2 = m; }
            else l2 = m;
        }
        TxtR(l1.c_str(), ex, ey, FitSize(l1.c_str(), 18, ew), k1);
        TxtR(l2.c_str(), ex, ey + 23, FitSize(l2.c_str(), 16, ew), k2);
    }
    DrawHudEngine(app, arc);
    if (arc) {
        g_shadeOn = false;   // 弧の数値は自分の地がある
        DrawHudArcs(app, nearest, nearestAlt, tdist);
        g_shadeOn = true;
    }
    DrawTouchButtons(app);
    DrawToast(app);
}
