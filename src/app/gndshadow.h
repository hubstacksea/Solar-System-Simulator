// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 地面に落ちる機体の影: 描いた機体の形を太陽の側から見た奥行きの画像にし、地面の影の落ちる所だけを暗くする。
// main.cpp の一部で、render3d.h が読み込む（単体ではコンパイルしない）
#pragma once
//
// 引くのは日光の分だけで、もともと日陰の地面（地形の影・太陽に背を向けた斜面）は変えない。もやの下・海の上・夜には作らない。機体どうしに落ちる影は描かない。
// 影の縁は、太陽の見かけの大きさの分だけ、影を落とす所から離れるほどぼける。影の中の明るさは、大気があれば空の光の分を残す
static const char* GSH_DEPTH_FS = R"(
#version 330
out vec4 finalColor;
void main() { finalColor = vec4(1.0); }
)";
static const char* GSH_VS = R"(
#version 330
in vec3 vertexPosition;
in vec4 vertexColor;
uniform mat4 mvp;
uniform mat4 lightVP;
out vec3 sh;
out float sunny;   // 地面に当たる日光（平らな日なたを 1 とする）
void main() {
    sunny = vertexColor.r * 4.0;
    sh = (lightVP * vec4(vertexPosition, 1.0)).xyz * 0.5 + 0.5;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";
static const char* GSH_FS = R"(
#version 330
in vec3 sh;
in float sunny;
uniform sampler2D texture0;   // 太陽から見た奥行き
uniform vec4 info;            // 奥行きの幅 ÷ 画像の幅 × 太陽の見かけの半径、奥行きの余裕、濃さ、探す半径の上限
uniform vec4 amb;             // 平らな地面で影の中に残る光の割合。w: 光の量を画面の明るさに直すべき乗
out vec4 finalColor;
void main() {
    if (any(lessThan(sh, vec3(0.0))) || any(greaterThan(sh.xy, vec2(1.0)))) discard;
    float z = sh.z - info.y, a0 = 6.2832 * fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
    float find = clamp(z * info.x, 1.6 / 2048.0, info.w), n = 0.0, zs = 0.0;
    for (int i = 0; i < 12; i++) {
        float a = a0 + 2.39996 * float(i), d = texture(texture0, sh.xy + vec2(cos(a), sin(a)) * find * sqrt((float(i) + 0.5) / 12.0)).r;
        if (d < z) { n += 1.0; zs += d; }
    }
    if (n < 0.5) discard;
    float pen = clamp((z - zs / n) * info.x, 1.3 / 2048.0, info.w), s = 0.0;
    for (int i = 0; i < 20; i++) {
        float a = a0 + 2.39996 * float(i);
        s += step(texture(texture0, sh.xy + vec2(cos(a), sin(a)) * pen * sqrt((float(i) + 0.5) / 20.0)).r, z);
    }
    vec3 left = amb.rgb / (amb.rgb + (1.0 - amb.rgb) * max(sunny, 0.0) + 1e-5);   // 日光が当たっていなければ 1（変えない）
    finalColor = vec4(mix(vec3(1.0), pow(left, vec3(amb.w)), s / 20.0 * info.z), 1.0);
}
)";
struct GshCast { const Mesh* mesh; Matrix m; Vector4 cut; float lift; double r; };
static struct {
    Shader depth{}, fs{};
    Material mat{};
    unsigned fbo = 0, tex = 0;
    int lVP, lInfo, lAmb, lCut, lLift;
    bool rec = false;
    std::vector<GshCast> list;
    Vector4 cut = {0, 1, 1, 0};
    float lift = 0;
} g_gsh;

static unsigned LoadShadowDepth(int n);   // launchpad_draw.h
static void LoadGroundShadow() {
    auto load = [](const char* v, const char* f) { return LoadShaderFromMemory(GlslForPlatform(v).c_str(), GlslForPlatform(f).c_str()); };
    g_gsh.depth = load(SHIP_VS, GSH_DEPTH_FS);
    g_gsh.fs = load(GSH_VS, GSH_FS);
    g_gsh.lVP = GetShaderLocation(g_gsh.fs, "lightVP");
    g_gsh.lInfo = GetShaderLocation(g_gsh.fs, "info");
    g_gsh.lAmb = GetShaderLocation(g_gsh.fs, "amb");
    g_gsh.lCut = GetShaderLocation(g_gsh.depth, "chuteCut");
    g_gsh.lLift = GetShaderLocation(g_gsh.depth, "chuteLift");
    g_gsh.mat = LoadMaterialDefault();
    g_gsh.mat.shader = g_gsh.depth;
    g_gsh.fbo = rlLoadFramebuffer();
    g_gsh.tex = LoadShadowDepth(2048);
    rlEnableFramebuffer(g_gsh.fbo);
    rlFramebufferAttach(g_gsh.fbo, g_gsh.tex, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_TEXTURE2D, 0);
    const bool ok = rlFramebufferComplete(g_gsh.fbo);
    rlDisableFramebuffer();
    if (!ok || !IsShaderValid(g_gsh.fs) || !IsShaderValid(g_gsh.depth)) { rlUnloadFramebuffer(g_gsh.fbo); g_gsh.fbo = 0; }
}
static void UnloadGroundShadow() {
    if (g_gsh.fbo) rlUnloadFramebuffer(g_gsh.fbo);
    if (g_gsh.tex) rlUnloadTexture(g_gsh.tex);
    UnloadShader(g_gsh.depth);
    UnloadShader(g_gsh.fs);
}
static bool GshReady() { return g_gsh.fbo != 0; }

// 影の落ちる地面: 場所 p（ワールド）から高さ h の下の天体。影ができない所（夜・もやの下・水の上・高すぎる）は -1
struct GshGround { int body = -1; double h = 0, sinEl = 0, k = 0; V3 up, sun; Vector4 amb{}; };
static GshGround GshGroundAt(const App& app, V3 p, double r) {
    GshGround g;
    int host = -1;
    for (size_t i = 1; i < app.B.size() && host < 0; i++) {
        const Body& b = app.B[i];
        if (b.d.probe >= 0 || b.d.lander >= 0 || b.d.apollo >= 0 || b.d.tleN > 0 || !b.active) continue;
        if (Len(p - b.pos) - b.d.radius < 12 + std::min(20.0, b.d.radius)) host = (int)i;
    }
    if (host < 0 || HazeWorldOf(app.B[host].d)) return g;
    const Body& b = app.B[host];
    g.h = SurfaceDist(b, p);
    const double top = r * 60;                        // 太陽の見かけの半径から、本影は大きさの約 100 倍で消える
    if (g.h > top || g.h < -r) return g;
    g.up = Norm(p - b.pos);
    g.sun = Norm(app.B[HostStar(app.B, host)].pos - p);
    g.sinEl = Dot(g.up, g.sun);
    const double low = ApolloSmooth((g.sinEl - 0.02) / 0.05), cover = 1 - SunCover(app, p, host);
    if (low <= 0 || cover <= 0) return g;
    if (host == B_EARTH) {                            // 海の上（標高 0）では作らない
        const double z = Dot(Norm(p - b.pos), b.pole), a = b.d.radius, c = a * (1 - b.d.flattening);
        if (Len(p - b.pos) - g.h < 1.0 / std::sqrt((1 - z * z) / (a * a) + z * z / (c * c)) + 0.0005) return g;
    }
    const double lit = b.shape < 0 ? 1 : ShapesSunny(app, p, app.B[HostStar(app.B, host)].pos, r);   // 崖などの影の中にいる機体は、地面に影を落とさない
    if (lit <= 0) return g;
    g.k = low * cover * lit * (1 - ApolloSmooth((g.h - top * 0.5) / (top * 0.5)));
    const float a0 = (float)(0.012 / (0.012 + 1.7 * g.sinEl));   // 大気の無い天体: 地面の照らし方（shaders.h）の最低限の明るさ
    g.amb = {a0, a0, a0, 1};
    for (const SkyAtmosphere& a : SKY_ATM)            // 空の光の割合（地面の照らし方と同じ式）
        if (a.body == host) {
            // 地形の影と同じ割合（shaders.h の skyL）。物差しは画面の明るさではなく光の量なので、画面の明るさに直す
            const double am = std::min(1 / (g.sinEl + 0.06), 7.0);
            auto f = [&](float ext, float alb) {
                const double tz = std::exp(-ext), dir = 1.05 * std::exp(-ext * std::max(am - 1, 0.0)), sky = a.down * alb * (1 - std::exp(-ext * am)) / tz;
                return (float)(sky / (dir + sky));
            };
            g.amb = {f(a.ext.x, a.alb.x), f(a.ext.y, a.alb.y), f(a.ext.z, a.alb.z), 1 / 2.2f};
        }
    g.body = host;
    return g;
}
// 影が機体の奥へ延びる長さ km（描画の奥行きの限りに足す）
static double GshReach(const App& app, V3 p, double r) {
    if (!GshReady()) return 0;
    const GshGround g = GshGroundAt(app, p, r);
    return g.body < 0 ? 0 : (std::max(0.0, g.h) + 2 * r) / g.sinEl;
}

// 地形の影の日なたの割合（shaders.h の vertexShadow と同じ歩き方。太陽が低い時だけ）。d: 地面の点の天体の中心からの向き
static double GshSunny(const Body& b, V3 d, V3 sun, double sunR) {
    const double se = Dot(d, sun), ce = std::sqrt(std::max(0.0, 1 - se * se)), R = b.d.radius;
    if (b.terrain < 0 || se > 0.34 || ce < 1e-4) return 1;
    const double cs = std::cos(b.spin), sn = std::sin(b.spin);
    const V3 X = b.ex * cs - b.ez * sn, Z = b.ex * sn + b.ez * cs;
    auto km = [&](V3 u) { return TerrainKm(b, V3(Dot(u, X), Dot(u, b.pole), Dot(u, Z)), true); };
    const V3 sh = (sun - d * se) * (1 / ce);
    const int k = DetailIndex(g_terrain[b.terrain].body);
    int rows = g_terrain[b.terrain].h;
    for (int j = 0; j < 2 && k >= 0; j++) if (g_detail[k + 3 * j].active) rows = std::max(rows, (int)g_detail[k + 3 * j].H);
    const double te = se / ce, px = PI / rows * R, h0 = km(d), far = std::max(std::min(150.0, 8 / std::max(te, 0.01)), px * 2), q = std::pow(far / px, 1 / 15.0);
    double dist = px, lit = 1;
    for (int i = 0; i < 16 && lit > 0; i++, dist *= q) {
        const double a = dist / R, hr = h0 + dist * te + dist * dist / (2 * R);
        lit = std::min(lit, std::max(0.0, std::min(1.0, 0.5 + (hr - km(d * std::cos(a) + sh * std::sin(a))) / (dist * 2 * sunR + 0.15 * px))));
    }
    return lit;
}

static void GshBegin() { g_gsh.list.clear(); g_gsh.rec = true; }
static void GshMesh(const Mesh& mesh, const Material& mat, const Matrix& m, double r) {
    DrawMesh(mesh, mat, m);
    if (g_gsh.rec) g_gsh.list.push_back({&mesh, m, g_gsh.cut, g_gsh.lift, r});
}
static void GshGroup(App& app, const std::vector<GshCast>& v, V3 o, double R, double nearK, double farK) {
    const Cam& c = app.cam;
    const V3 world = c.pos + o;
    const GshGround g = GshGroundAt(app, world, R);
    if (g.body < 0) return;
    const Body& b = app.B[g.body];
    const V3 fwd = Norm(g.sun - g.up * g.sinEl), side = Cross(g.up, fwd);   // 太陽の側の水平の向き
    const double cosEl = std::sqrt(std::max(0.0, 1 - g.sinEl * g.sinEl)), h = std::max(0.0, g.h), R1 = R * 1.05;
    const double off = h * cosEl / g.sinEl, la = R1 * 1.1 / g.sinEl + R * 0.2, range = (h + R) / g.sinEl + 2.5 * R;
    if (Len(o) / (R + off) > c.focal) return;
    const Vector3 at = ToF(o), eye = ToF(o + g.sun * (R1 * 1.2));
    const Matrix view = MatrixLookAt(eye, at, ToF(side)), proj = MatrixOrtho(-R1, R1, -R1, R1, R1 * 0.1, R1 * 0.1 + range + R1);
    const double depth = range + R1;
    rlDrawRenderBatchActive();
    const unsigned fbo = rlGetActiveFramebuffer();
    const int W = fbo ? app.lowRes.texture.width : GetRenderWidth(), H = fbo ? app.lowRes.texture.height : GetRenderHeight();
    rlEnableFramebuffer(g_gsh.fbo);
    rlViewport(0, 0, 2048, 2048);
    rlEnableDepthTest();
    rlEnableDepthMask();
    rlDisableBackfaceCulling();
    glClear(GL_DEPTH_BIT);
    rlSetMatrixProjection(proj);
    rlSetMatrixModelview(view);
    for (const GshCast& q : v) {
        SetShaderValue(g_gsh.depth, g_gsh.lCut, &q.cut, SHADER_UNIFORM_VEC4);
        SetShaderValue(g_gsh.depth, g_gsh.lLift, &q.lift, SHADER_UNIFORM_FLOAT);
        DrawMesh(*q.mesh, g_gsh.mat, q.m);
    }
    rlEnableFramebuffer(fbo);
    rlViewport(0, 0, W, H);
    SetPassProjection(c, nearK, farK);
    const double sunR = std::asin(std::min(1.0, app.B[HostStar(app.B, g.body)].d.radius / Len(app.B[HostStar(app.B, g.body)].pos - world)));
    // 影の落ちる所の地面（高さは地形から）
    const int NA = 14, NB = 8;
    static V3 p[NA + 1][NB + 1];
    static unsigned char lit[NA + 1][NB + 1];
    const V3 foot = world - g.up * h;
    for (int i = 0; i <= NA; i++)
        for (int j = 0; j <= NB; j++) {
            const V3 q = foot + fwd * (-off + la * (2.0 * i / NA - 1)) + side * (R1 * (2.0 * j / NB - 1)) - b.pos;
            const V3 d = Norm(q);
            p[i][j] = b.pos + d * SurfaceRadius(b, d) - c.pos;
        }
    int any = 0;
    for (int i = 0; i <= NA; i++)
        for (int j = 0; j <= NB; j++) {   // 地面の傾きと地形の影から、当たっている日光（平らな所の何倍か。4 倍まで）
            const V3 n = Norm(Cross(p[std::min(i + 1, NA)][j] - p[std::max(i - 1, 0)][j], p[i][std::min(j + 1, NB)] - p[i][std::max(j - 1, 0)]));
            const double k = Dot(n, g.sun) * (Dot(n, g.up) < 0 ? -1 : 1) / g.sinEl;
            lit[i][j] = k <= 0 ? 0 : (unsigned char)(255 * std::min(1.0, k / 4 * GshSunny(b, Norm(p[i][j] + c.pos - b.pos), g.sun, sunR)) + 0.5);
            any |= lit[i][j];
        }
    if (!any) return;
    const Vector4 info = {(float)(depth * std::tan(sunR) / (2 * R1)), (float)(0.00002 / depth), (float)g.k, 0.12f};
    SetShaderValueMatrix(g_gsh.fs, g_gsh.lVP, MatrixMultiply(view, proj));
    SetShaderValue(g_gsh.fs, g_gsh.lInfo, &info, SHADER_UNIFORM_VEC4);
    SetShaderValue(g_gsh.fs, g_gsh.lAmb, &g.amb, SHADER_UNIFORM_VEC4);
    BeginBlendMode(BLEND_MULTIPLIED);
    BeginShaderMode(g_gsh.fs);
    rlDisableDepthMask();
    rlSetTexture(g_gsh.tex);
    rlBegin(RL_QUADS);
    for (int i = 0; i < NA; i++)
        for (int j = 0; j < NB; j++)
            for (int k = 0; k < 4; k++) {
                const int a = i + (k == 1 || k == 2), e = j + (k > 1);
                rlColor4ub(lit[a][e], 0, 0, 255);
                rlVertex3f((float)p[a][e].x, (float)p[a][e].y, (float)p[a][e].z);
            }
    rlEnd();
    rlSetTexture(0);
    rlDrawRenderBatchActive();
    EndShaderMode();
    EndBlendMode();
    rlEnableDepthMask();
    rlEnableBackfaceCulling();
}
// 覚えた機体を、近くにある物どうしの組に分けて、組ごとに影を描く（離れた物を 1 枚に入れると影が粗くなる）
static void GshEnd(App& app, double nearK, double farK) {
    g_gsh.rec = false;
    if (g_gsh.list.empty() || !GshReady()) return;
    std::vector<GshCast>& L = g_gsh.list;
    const size_t n = L.size();
    std::vector<int> id(n);
    auto at = [&](size_t i) { return V3(L[i].m.m12, L[i].m.m13, L[i].m.m14); };
    for (size_t i = 0; i < n; i++) id[i] = (int)i;
    for (size_t i = 0; i < n; i++)
        for (size_t j = 0; j < i; j++)
            if (id[i] != id[j] && Len(at(i) - at(j)) < 1.4 * (L[i].r + L[j].r)) { const int a = id[i], b = id[j]; for (int& k : id) if (k == a) k = b; }
    for (size_t k = 0; k < n; k++) {
        std::vector<GshCast> v;
        V3 o;
        double w = 0, R = 0;
        for (size_t i = 0; i < n; i++) if (id[i] == (int)k) { v.push_back(L[i]); o = o + at(i) * L[i].r; w += L[i].r; }
        if (v.empty()) continue;
        o = o * (1 / w);
        for (const GshCast& q : v) R = std::max(R, Len(V3(q.m.m12, q.m.m13, q.m.m14) - o) + q.r);
        GshGroup(app, v, o, R, nearK, farK);
    }
}
