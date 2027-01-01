// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 打ち上げの発射場の描画: 施設（影・投光器・炎の照り返し付き）、離昇で開く腕、炎、煙。
// main.cpp の一部で、render3d.h が DrawProbes の前に読み込む（単体ではコンパイルしない）
#pragma once
//
// 腕の時刻は公表されている手順から: 乗員の通路は打ち上げの 5 分前に引き込み済み、第1段の 2 本は点火の前、残りは離昇と同時に
// 2〜5 秒で開く。エンジンの始動は 8.9 秒前。腕が開く角度、煙の量・速さ・広がり、炎の見た目は、写真からの推定。
// 煙は時刻だけで決まる粒（状態を持たない）なので、止めても戻しても同じ形になる
static const char* PAD_VS = R"(
#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp;
uniform vec4 hinge;       // 付け根の場所と回す角
uniform float tilt;       // 立てた柱を後ろへ倒す角
out vec3 pos;             // 発射場の座標 m
out vec3 nrm;
out vec4 col;
flat out int mat;
vec3 turn(vec3 p) {
    float c = cos(tilt), s = sin(tilt);
    p = vec3(p.x, p.y * c + p.z * s, p.z * c - p.y * s);
    c = cos(hinge.w); s = sin(hinge.w);
    return vec3(p.x * c + p.z * s, p.y, p.z * c - p.x * s);
}
void main() {
    pos = turn(vertexPosition) + hinge.xyz;
    nrm = turn(vertexNormal);
    col = vertexColor;
    mat = int(vertexTexCoord.x + 0.5);
    gl_Position = mvp * vec4(pos, 1.0);
}
)";
static const char* PAD_DEPTH_FS = R"(
#version 330
out vec4 finalColor;
void main() { finalColor = vec4(1.0); }
)";
static const char* PAD_FS = R"(
#version 330
in vec3 pos;
in vec3 nrm;
in vec4 col;
flat in int mat;
uniform vec3 eye;
uniform vec3 sun;         // 太陽の向き（発射場の座標）
uniform vec3 sunColor;    // 沈んでいれば 0
uniform vec3 sky;         // 空の光
uniform vec3 haze;        // 遠くのかすみの色
uniform vec4 fire;        // 炎の中心の高さ・強さ・下の端・上の端
uniform float lamps;      // 投光器（夜 1）
uniform float exposure;
uniform mat4 shadowVP;
uniform float shadowOn;
uniform float groundR;     // 地面の板の半径
uniform sampler2D texture0;   // むら
uniform sampler2D texture1;   // 太陽から見た奥行き
out vec4 finalColor;
vec3 expo(vec3 c) {
    if (exposure <= 1.0) return c;
    vec3 e = c * exposure;
    return mix(e, 0.75 + 0.25 * (1.0 - exp(-(e - 0.75) / 0.25)), step(0.75, e));
}
float shade(vec3 p) {
    if (shadowOn < 0.5) return 1.0;
    vec4 q = shadowVP * vec4(p, 1.0);
    vec3 s = q.xyz / q.w * 0.5 + 0.5;
    if (any(lessThan(s, vec3(0.002))) || any(greaterThan(s, vec3(0.998)))) return 1.0;
    float a = 0.0, t = 1.0 / 2048.0;
    for (int i = 0; i < 4; i++) {
        vec2 o = vec2(float(i & 1) - 0.5, float(i >> 1) - 0.5) * 1.3 * t;
        a += step(s.z - 0.0012, texture(texture1, s.xy + o).r);
    }
    return a * 0.25;
}
void main() {
    vec3 V = eye - pos;
    float d = length(V);
    V /= d;
    vec3 N = normalize(nrm), alb = col.rgb;
    if (dot(N, V) < 0.0) N = -N;
    float alpha = 1.0;
    float n1 = texture(texture0, pos.xz * 0.031).r, n2 = texture(texture0, pos.xz * 0.0041 + 0.3).r;
    if (mat == 1) {          // コンクリート: 継ぎ目と汚れ
        vec2 g = abs(N.y) > 0.5 ? pos.xz : vec2(pos.x + pos.z, pos.y * 1.5);
        vec2 j = abs(fract(g / 7.6) - 0.5) * 7.6;
        float w = 0.05 + d * 0.0012, line = max(smoothstep(3.8 - w, 3.8, j.x), smoothstep(3.8 - w, 3.8, j.y));
        alb *= (0.76 + 0.16 * n1) * (0.80 + 0.22 * n2) * (1.0 - 0.30 * line * clamp(1.0 - d / 900.0, 0.0, 1.0));
        if (pos.y > 11.0) alb *= mix(0.62, 1.0, smoothstep(10.0, 34.0, length(pos.xz)));   // 噴射の焦げ
    } else if (mat == 2) {   // 草と砂
        float n3 = texture(texture0, mat2(0.8, 0.6, -0.6, 0.8) * pos.xz * 0.00137).r;
        alb = mix(alb * 0.62, vec3(0.42, 0.39, 0.30), 0.7 * smoothstep(0.50, 0.78, n3 * 0.6 + n2 * 0.25 + n1 * 0.15)) * (0.68 + 0.45 * n1);
        alpha = 1.0 - smoothstep(groundR * 0.55, groundR * 0.98, length(pos.xz) + (n2 - 0.5) * groundR * 0.25);
    } else if (mat == 3) {   // 砂利
        alb *= 0.74 + 0.5 * texture(texture0, pos.xz * 0.11).r;
    } else if (mat == 5) {   // ひだのある板
        float a = abs(N.y) > 0.5 ? 0.0 : (abs(N.x) > 0.5 ? pos.z : pos.x);
        float r = abs(fract(a / 1.9) - 0.5) * 2.0;
        alb *= mix(1.0, 0.72 + 0.34 * smoothstep(0.70, 0.86, r), clamp(1.0 - d / 1500.0, 0.0, 1.0)) * (0.88 + 0.2 * n1);
    }
    float lit = max(dot(N, sun), 0.0);
    vec3 c = alb * sunColor * (lit > 0.0 ? lit * shade(pos + N * 0.25) : 0.0);
    c += alb * sky * (0.62 + 0.38 * N.y);
    c += alb * sunColor * 0.10 * max(0.0, 0.4 - 0.6 * N.y);   // 地面の照り返し
    if (lamps > 0.0) {       // 投光器: まわりの 4 か所からロケットと塔へ
        for (int k = 0; k < 4; k++) {
            vec3 l = vec3(k < 2 ? 105.0 : -105.0, 14.0, (k & 1) == 0 ? 95.0 : -115.0) - pos;
            float r2 = dot(l, l);
            c += alb * vec3(1.0, 0.97, 0.90) * lamps * 1.05 * (0.25 + 0.75 * max(dot(N, l) / sqrt(r2), 0.0)) * 12000.0 / (12000.0 + r2) * smoothstep(260.0, 40.0, length(pos.xz)) * 1.5;
        }
    }
    if (fire.y > 0.0) {      // 炎の光（縦に長いので、いちばん近い高さの点から）
        vec3 l = vec3(0.0, clamp(pos.y, fire.z, fire.w), 0.0) - pos;
        float r2 = dot(l, l);
        c += alb * vec3(1.0, 0.62, 0.30) * fire.y * (0.22 + 0.78 * max(dot(N, l) / sqrt(r2 + 1.0), 0.0)) * 5200.0 / (900.0 + r2);
    }
    if (mat == 4) c = mix(alb * 0.75, vec3(1.0, 0.97, 0.88) * (alb.g < 0.5 ? alb : vec3(1.0)) * 1.4, max(lamps, 0.0));
    c = mix(c, haze, 1.0 - exp(-d / 21000.0));
    c = c / (1.0 + 0.18 * max(max(c.r, c.g), c.b));
    finalColor = vec4(expo(c), alpha);
}
)";
static const char* PAD_FX_VS = R"(
#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp;
uniform vec4 ground;      // 上の向きとカメラの高さ m
out vec2 uv;
out vec4 col;
out float height;
void main() {
    uv = vertexTexCoord;
    col = vertexColor;
    height = dot(vertexPosition, ground.xyz) * 1000.0 + ground.w;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";
// 煙: 粒ごとの丸い板。むらの模様で縁を崩し、模様の傾きと丸みから日の当たり方を決める
static const char* PAD_SMOKE_FS = R"(
#version 330
in vec2 uv;
in vec4 col;              // 炎の照り返し、色の具合、模様の番号、濃さ
in float height;
uniform sampler2D texture0;
uniform vec3 sunV;        // 画面の右・上・手前で見た太陽の向き
uniform vec3 sunColor;
uniform vec3 sky;
uniform float exposure;
out vec4 finalColor;
void main() {
    float r = length(uv);
    if (r >= 1.0) discard;
    float a = col.b * 47.0, ca = cos(a), sa = sin(a);
    mat2 R = mat2(ca, sa, -sa, ca);
    vec2 p = R * uv * 0.19 + col.b * vec2(7.3, 3.1);
    float n = texture(texture0, p).r, e = 0.012;
    vec2 g = vec2(texture(texture0, p + vec2(e, 0.0)).r - n, texture(texture0, p + vec2(0.0, e)).r - n) * R;
    float n2 = texture(texture0, p * 2.7 + 0.37).r;
    float body = 1.0 - r * r, dens = smoothstep(0.0, 0.55, body - 1.05 * (0.72 - n) * (0.35 + r)) * smoothstep(0.0, 0.16, body);
    float al = dens * col.a * smoothstep(-2.0, 6.0, height);
    if (al < 0.004) discard;
    vec3 N = normalize(vec3(uv * 0.8 - g * 5.0, sqrt(body) * 0.8 + 0.35));
    float l = clamp(dot(N, sunV) * 0.50 + 0.50, 0.0, 1.0) * (0.86 + 0.28 * n2);
    vec3 tone = mix(vec3(0.92, 0.90, 0.87), vec3(0.80, 0.68, 0.53), col.g);
    float low = 0.72 + 0.28 * smoothstep(0.0, 70.0, height);
    vec3 c = tone * (sunColor * l * low * 0.82 + sky * (0.95 + 0.25 * N.y));
    float heat = col.r * (0.55 + 0.75 * n);
    c += vec3(1.0, 0.53, 0.20) * heat * 1.35 + vec3(1.0, 0.80, 0.55) * heat * heat * 0.8;
    c /= max(1.0, 0.45 + 0.60 * max(max(c.r, c.g), c.b));
    if (exposure > 1.0) c *= mix(exposure, 1.0, clamp(max(c.r, c.g), 0.0, 1.0));
    finalColor = vec4(c, al);
}
)";
// F-1 の炎（足す描き方）。col.r: 0 炎の柱、1 まわりのにじみ
static const char* PAD_FLAME_FS = R"(
#version 330
in vec2 uv;               // 柱: 横 -1..1、縦 0（噴射口）..1（先）。にじみ: -1..1
in vec4 col;
in float height;
uniform sampler2D texture0;
uniform float clock;
uniform float len;        // 柱の長さ m
out vec4 finalColor;
void main() {
    if (col.r > 0.5) {
        float g = max(0.0, 1.0 - length(uv));
        finalColor = vec4(vec3(1.0, 0.58, 0.24) * g * g * col.a, 0.0);
        return;
    }
    float y = uv.y * len, x = uv.x * 1.7;
    float n = texture(texture0, vec2(x * 0.10 + 0.2, y * 0.0040 - clock * 0.71)).r;
    float n2 = texture(texture0, vec2(x * 0.23 - 0.4, y * 0.0105 - clock * 1.63)).r;
    float w = mix(0.62, 1.0, smoothstep(0.0, 0.55, uv.y)) * (0.80 + 0.42 * (n - 0.5) * smoothstep(0.0, 0.25, uv.y) + 0.10);
    float r = abs(x) / (w * 1.15);
    float edge = 1.0 - smoothstep(0.55, 1.0, r + (n2 - 0.5) * 0.35 * smoothstep(0.02, 0.4, uv.y));
    float tail = 1.0 - smoothstep(0.55, 1.0, uv.y + (n - 0.5) * 0.35);
    float k = edge * tail * col.a;
    float core = (1.0 - smoothstep(0.0, 0.85, r)) * (0.75 + 0.5 * n2);
    vec3 c = mix(mix(vec3(1.0, 0.56, 0.18), vec3(1.0, 0.70, 0.36), col.g), mix(vec3(1.0, 0.95, 0.80), vec3(1.0, 0.98, 0.90), col.g), clamp(core * (2.3 + 1.2 * col.g) - uv.y * 0.3, 0.0, 1.0));
    // 噴射口のすぐ下は、タービンの排気の薄い膜で少し暗い
    c *= 0.85 + 0.6 * max(col.g, smoothstep(0.0, 0.08, uv.y));
    finalColor = vec4(c / max(1.0, max(c.r, c.g)) * k, k * 0.94);
}
)";

static struct {
    bool ready = false;
    Shader fs{}, depth{}, smoke{}, flame{};
    Material mat{}, dmat{};
    int l[12], hingeL, tiltL, hingeD, tiltD, s[5], f[4];
    Texture2D noise{};
    unsigned fbo = 0, dtex = 0;
    PadSite site[PAD_KINDS];
    bool built[PAD_KINDS] = {};
} g_pad;

// 縦横につながる 256 画素のむら（5 段の勾配の雑音）
static Texture2D PadNoise() {
    const int N = 256;
    std::vector<unsigned char> px(N * N);
    auto g = [](unsigned x, unsigned y, unsigned o, float dx, float dy) {   // 格子点ごとの傾き（勾配の雑音）
        unsigned v = x * 374761393u + y * 668265263u + o * 1274126177u;
        v = (v ^ (v >> 13)) * 1274126177u;
        const float t = ((v ^ (v >> 16)) & 0xffff) / 65536.0f * 2 * PI;
        return cosf(t) * dx + sinf(t) * dy;
    };
    for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
            float sum = 0, w = 1;
            for (int o = 0, c = 6; o < 5; o++, c *= 2, w *= 0.52f) {
                const float u = (float)x * c / N, v = (float)y * c / N;
                const int i = (int)u, j = (int)v;
                const float a = u - i, b = v - j, p = a * a * a * (a * (a * 6 - 15) + 10), q = b * b * b * (b * (b * 6 - 15) + 10);
                auto e = [&](int m, int n) { return g((i + m) % c, (j + n) % c, o, a - m, b - n); };
                sum += w * ((e(0, 0) * (1 - p) + e(1, 0) * p) * (1 - q) + (e(0, 1) * (1 - p) + e(1, 1) * p) * q);
            }
            px[y * N + x] = (unsigned char)(255 * std::max(0.0f, std::min(1.0f, sum * 0.62f + 0.5f)));
        }
    Image im = {px.data(), N, N, 1, PIXELFORMAT_UNCOMPRESSED_GRAYSCALE};
    Texture2D t = LoadTextureFromImage(im);
    GenTextureMipmaps(&t);
    SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(t, TEXTURE_WRAP_REPEAT);
    return t;
}

// 影の奥行きの画像。raylib の rlLoadTextureDepth は、WebGL 2 では無効な組み合わせの形式で作ろうとして失敗する（ブラウザ版では
// 影が出なかった）ので、ブラウザ版では大きさの決まった形式で作る
#if defined(__EMSCRIPTEN__)
extern "C" void glGenTextures(int n, unsigned int* ids);
extern "C" void glBindTexture(unsigned int target, unsigned int id);
extern "C" void glTexParameteri(unsigned int target, unsigned int name, int v);
extern "C" void glTexImage2D(unsigned int target, int level, int internal, int w, int h, int border, unsigned int format, unsigned int type, const void* data);
static unsigned LoadShadowDepth(int n) {
    const unsigned T2D = 0x0DE1;
    unsigned id = 0;
    glGenTextures(1, &id);
    glBindTexture(T2D, id);
    glTexImage2D(T2D, 0, 0x81A6, n, n, 0, 0x1902, 0x1405, nullptr);   // GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT
    for (unsigned k : {0x2801u, 0x2800u}) glTexParameteri(T2D, k, 0x2600);   // MIN・MAG_FILTER: GL_NEAREST
    for (unsigned k : {0x2802u, 0x2803u}) glTexParameteri(T2D, k, 0x812F);   // WRAP_S・WRAP_T: GL_CLAMP_TO_EDGE
    glBindTexture(T2D, 0);
    return id;
}
#else
static unsigned LoadShadowDepth(int n) { return rlLoadTextureDepth(n, n, false); }
#endif

static void LoadLaunchPad() {
    auto load = [](const char* v, const char* f) { return LoadShaderFromMemory(GlslForPlatform(v).c_str(), GlslForPlatform(f).c_str()); };
    g_pad.fs = load(PAD_VS, PAD_FS);
    g_pad.depth = load(PAD_VS, PAD_DEPTH_FS);
    g_pad.smoke = load(PAD_FX_VS, PAD_SMOKE_FS);
    g_pad.flame = load(PAD_FX_VS, PAD_FLAME_FS);
    const char* U[] = {"eye", "sun", "sunColor", "sky", "haze", "fire", "lamps", "exposure", "shadowVP", "shadowOn", "groundR"};
    for (int k = 0; k < 11; k++) g_pad.l[k] = GetShaderLocation(g_pad.fs, U[k]);
    g_pad.hingeL = GetShaderLocation(g_pad.fs, "hinge");
    g_pad.tiltL = GetShaderLocation(g_pad.fs, "tilt");
    g_pad.hingeD = GetShaderLocation(g_pad.depth, "hinge");
    g_pad.tiltD = GetShaderLocation(g_pad.depth, "tilt");
    const char* S[] = {"ground", "sunV", "sunColor", "sky", "exposure"};
    for (int k = 0; k < 5; k++) g_pad.s[k] = GetShaderLocation(g_pad.smoke, S[k]);
    const char* F[] = {"ground", "clock", "len"};
    for (int k = 0; k < 3; k++) g_pad.f[k] = GetShaderLocation(g_pad.flame, F[k]);
    g_pad.noise = PadNoise();
    LoadExhaust(g_pad.noise);   // 噴射の炎も同じむらを使う
    g_pad.mat = LoadMaterialDefault();
    g_pad.mat.shader = g_pad.fs;
    g_pad.mat.maps[MATERIAL_MAP_DIFFUSE].texture = g_pad.noise;
    g_pad.dmat = LoadMaterialDefault();
    g_pad.dmat.shader = g_pad.depth;
    // 影の奥行きの画像
    g_pad.fbo = rlLoadFramebuffer();
    g_pad.dtex = LoadShadowDepth(2048);
    rlEnableFramebuffer(g_pad.fbo);
    rlFramebufferAttach(g_pad.fbo, g_pad.dtex, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_TEXTURE2D, 0);
    const bool ok = rlFramebufferComplete(g_pad.fbo);
    rlDisableFramebuffer();
    if (!ok) { rlUnloadFramebuffer(g_pad.fbo); g_pad.fbo = 0; }
    if (g_pad.fbo) g_pad.mat.maps[MATERIAL_MAP_SPECULAR].texture = Texture2D{g_pad.dtex, 2048, 2048, 1, 19};
    g_pad.ready = IsShaderValid(g_pad.fs) && IsShaderValid(g_pad.smoke);
}
static void UnloadLaunchPad() {
    UnloadExhaust();
    if (g_pad.fbo) rlUnloadFramebuffer(g_pad.fbo);
    if (g_pad.dtex) rlUnloadTexture(g_pad.dtex);
    UnloadTexture(g_pad.noise);
    for (Shader s : {g_pad.fs, g_pad.depth, g_pad.smoke, g_pad.flame}) UnloadShader(s);
    for (PadSite& s : g_pad.site) {
        std::vector<std::vector<Mesh>*> all = {&s.ground, &s.site, &s.launcher, &s.far, &s.mask};
        for (PadPart& a : s.parts) all.push_back(&a.mesh);
        for (auto* v : all) for (Mesh& m : *v) UnloadMesh(m);
    }
}
static const PadSite& PadSiteOf(const App& app, const PadFrame& f) {
    const int k = f.kind;
    if (!g_pad.built[k]) {
        float x, y = 0, z;
        if (k >= PAD_TNSC) {   // 組立棟は第2射点の西北西 約 400 m（向きは目安）、LVM3 の組立棟は南西 約 950 m。その場所の地形の高さに置く
            x = k == PAD_SLP ? -678 : k == PAD_TNSC ? -385 : -587;
            z = k == PAD_SLP ? 670 : k == PAD_TNSC ? -95 : -109;
            const Body& e = app.B[B_EARTH];
            PadTrack tr;
            if (PadTrackOf(app, f.body, &tr)) {
                const V3 p = tr.p->front(), up = Norm(p), east = Norm(V3(-up.y, up.x, 0)), south = Cross(east, up);
                const V3 q = p + (east * x + south * z) * 0.001;
                y = (float)((EarthHeight(TerrainLift(e, q)) - EarthHeight(q) - EarthHeight(TerrainLift(e, p)) + EarthHeight(p)) * 1000);
            }
        } else {
            // 発射台と組立棟の緯度・経度（39A 28.6084 N 80.6043 W、39B 28.6272 N 80.6209 W、組立棟 28.5861 N 80.6508 W）
            const bool b = k != PAD_39A && k != PAD_39S;
            const double lat = b ? 28.6272 : 28.6084, lon = b ? -80.6209 : -80.6043;
            x = (float)((-80.6508 - lon) * 97750);
            z = (float)((lat - 28.5861) * 110850);
        }
        g_pad.site[k] = GenPadSite(k, x, y, z);
        g_pad.built[k] = true;
    }
    return g_pad.site[k];
}

// 発射場の場面。shared: ロケットが近くにいて、奥行きを共有する
struct PadScene {
    PadFrame f;
    bool on = false, shared = false;
    double near = 0.001, far = 9;
    V3 sun;                      // 発射場の座標で
    Vector3 sunColor{}, sky{}, haze{};
    double lamps = 0, fire = 0;  // fire: エンジンの強さ
};

// ロケットの補助光: 夜は投光器、離昇の後は炎の照り返し
static void PadCraftFill(const App& app, const PadScene& p, int body, Vector3* c) {
    if (!p.on || p.f.body != body) return;
    const double h = p.f.rocketY, near = 1 - ApolloSmooth((h - 60) / 200);
    const Vector3 lamp = {1.20f, 1.18f, 1.10f}, glow = {0.42f, 0.30f, 0.18f};
    const float a = (float)(p.lamps * near), b = (float)(p.fire * std::max(0.0, 1 - h / 1500) * (0.4 + 0.6 * p.lamps) * (p.f.kind >= PAD_SLS ? 1.7 : 1));
    *c = {c->x * (1 - a) + lamp.x * a + glow.x * b, c->y * (1 - a) + lamp.y * a + glow.y * b, c->z * (1 - a) + lamp.z * a + glow.z * b};
}

static void DrawPadPieces(const PadSite& s, Material& mat, int hingeLoc, int tiltLoc, double T, const Matrix& m, bool depth) {
    auto draw = [&](const std::vector<Mesh>& v, Vector4 h, float tilt) {
        SetShaderValue(mat.shader, hingeLoc, &h, SHADER_UNIFORM_VEC4);
        SetShaderValue(mat.shader, tiltLoc, &tilt, SHADER_UNIFORM_FLOAT);
        for (const Mesh& q : v) DrawMesh(q, mat, m);
    };
    if (!depth) { draw(s.ground, {0, 0, 0, 0}, 0); draw(s.far, {0, 0, 0, 0}, 0); }
    draw(s.site, {0, 0, 0, 0}, 0);
    draw(s.launcher, {0, 0, 0, 0}, 0);
    for (const PadPart& a : s.parts) draw(a.mesh, {a.at.x, a.at.y, a.at.z, a.a0 + (a.a1 - a.a0) * (float)PadSmooth(a.t0, a.t1, T)}, a.tilt * (float)PadSmooth(a.s0, a.s1, T));
}

static bool PadLighting(const App& app, PadScene* p) {
    const V3 d = Norm(app.B[B_SUN].pos - p->f.o);
    p->sun = V3(Dot(d, p->f.e), Dot(d, p->f.u), Dot(d, p->f.s));
    const double el = std::asin(p->sun.y) / DEG;
    const float day = (float)PadSmooth(-7, 14, el), sun = (float)PadSmooth(-0.8, 7, el), warm = 1 - (float)PadSmooth(2, 28, el);
    p->sunColor = {1.02f * sun, (0.97f - 0.20f * warm) * sun, (0.88f - 0.42f * warm) * sun};
    p->sky = {0.30f * day + 0.006f, 0.35f * day + 0.007f, 0.43f * day + 0.010f};
    p->haze = {(0.62f + 0.10f * warm) * day + 0.004f, (0.71f - 0.04f * warm) * day + 0.005f, (0.80f - 0.20f * warm) * day + 0.008f};
    p->lamps = 1 - day;
    p->fire = PadEngine(p->f.kind, p->f.T);
    return sun > 0.02f;
}

static void DrawPadFire(App& app, const PadScene& p);
static Quaternion PadPose(const App& app, const PadFrame& f) {
    return f.flight < APOLLO_COUNT ? ApolloPose(app, f.body, f.model) : LaunchPose(app, f.body, LAUNCHES[f.flight - APOLLO_COUNT], app.tDays);
}
// 発射場が地平線の下に隠れているか（地球だけで見る。Occluded は、カメラの前を横切るロケット自身もさえぎる天体に数えてしまう）
static bool PadBehindEarth(const App& app, V3 from, V3 to) {
    const V3 oc = app.B[B_EARTH].pos - from, d = to - from;
    const double L = Len(d), t = Dot(oc, d) / L;
    if (t < 0 || t > L) return false;
    return Len(oc - d * (t / L)) < std::min(app.B[B_EARTH].d.radius, 0.9995 * std::min(Len(oc), Len(app.B[B_EARTH].pos - to)));
}

static void DrawLaunchPads(App& app, PadScene* p) {
    if (!g_pad.ready) return;
    for (int k = 0; k < PAD_FLIGHTS && !p->on; k++)
        if (std::fabs(app.tDays - PadLiftoff(k)) < 1.05 && PadFrameOf(app, k, &p->f)) p->on = true;
    if (!p->on) return;
    const Cam& c = app.cam;
    const V3 rel = ViewRel(app, p->f.o);
    const double dist = Len(rel);
    if (dist > 60 || PadBehindEarth(app, c.pos, p->f.o + p->f.u * 0.1)) { p->on = false; return; }
    const double rd = Len(CamRel(c, app.B[p->f.body].pos));
    p->shared = app.B[p->f.body].active && p->f.rocketY < 1500 && p->f.T < 60;
    p->near = std::max(0.0008, std::min(0.02, (p->shared ? std::min(dist, std::max(0.0, rd - 0.12)) : dist) * 0.01));
    p->far = dist + 7;
    const bool sunUp = PadLighting(app, p);
    const PadSite& s = PadSiteOf(app, p->f);
    const PadDim& dim = PAD_DIM[p->f.kind];
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    Matrix vp = MatrixIdentity();
    const bool shadow = sunUp && g_pad.fbo && dist < 6;
    if (shadow) {
        const unsigned fbo = rlGetActiveFramebuffer();
        const int W = fbo ? app.lowRes.texture.width : GetRenderWidth(), H = fbo ? app.lowRes.texture.height : GetRenderHeight();
        rlEnableFramebuffer(g_pad.fbo);
        rlViewport(0, 0, 2048, 2048);
        rlEnableDepthTest();
        rlEnableDepthMask();
        glClear(GL_DEPTH_BIT);
        const Vector3 at = {0, 70, -10};
        const Matrix view = MatrixLookAt(Vector3Add(at, Vector3Scale(ToF(p->sun), 600)), at, {0, 1, 0.001f}), proj = MatrixOrtho(-125, 125, -125, 125, 50, 1150);
        vp = MatrixMultiply(view, proj);
        rlSetMatrixProjection(proj);
        rlSetMatrixModelview(view);
        DrawPadPieces(s, g_pad.dmat, g_pad.hingeD, g_pad.tiltD, p->f.T, MatrixIdentity(), true);
        if (p->shared) {
            const Quaternion q = PadPose(app, p->f);
            auto L = [&](Vector3 a) { const V3 w = FromF(Vector3RotateByQuaternion(a, q)); return ToF(V3(Dot(w, p->f.e), Dot(w, p->f.u), Dot(w, p->f.s))); };
            const Vector3 x = L({1, 0, 0}), y = L({0, 1, 0}), z = L({0, 0, 1}), t = ToF(p->f.origin);
            const Matrix rm = {x.x, y.x, z.x, t.x, x.y, y.y, z.y, t.y, x.z, y.z, z.z, t.z, 0, 0, 0, 1};
            const Vector4 h0 = {0, 0, 0, 0};
            const float t0 = 0;
            SetShaderValue(g_pad.depth, g_pad.hingeD, &h0, SHADER_UNIFORM_VEC4);
            SetShaderValue(g_pad.depth, g_pad.tiltD, &t0, SHADER_UNIFORM_FLOAT);
            DrawMesh(app.probeMesh[p->f.model], g_pad.dmat, rm);
        }
        rlEnableFramebuffer(fbo);
        rlViewport(0, 0, W, H);
    }
    SetPassProjection(c, p->near, p->far);
    ClearDepth();
    const Vector3 X = Vector3Scale(ToF(p->f.e), 0.001f), Y = Vector3Scale(ToF(p->f.u), 0.001f), Z = Vector3Scale(ToF(p->f.s), 0.001f), O = ToF(rel);
    const Matrix model = {X.x, Y.x, Z.x, O.x, X.y, Y.y, Z.y, O.y, X.z, Y.z, Z.z, O.z, 0, 0, 0, 1};
    const Vector3 eye = ToF(p->f.ToLocal(c.pos)), sun = ToF(p->sun);
    const double hf = p->f.rocketY;
    const Vector4 fire = {0, (float)(p->fire * (p->f.kind == PAD_LC1 ? 0.42 : 1.0) * std::max(0.0, 1 - hf / 900) * (1.0 + 0.6 * p->lamps)), (float)std::max(dim.base + 2.0, std::min(hf - 60, 4000.0)), (float)std::max(dim.base + 4.0, hf - 6)};
    const float groundR = p->f.kind == PAD_LC1 ? 640.0f : p->f.kind >= PAD_TNSC ? 192.0f : 1200.0f;
    const float lamps = (float)p->lamps, on = shadow ? 1.0f : 0.0f;
    const Shader& f = g_pad.fs;
    SetShaderValue(f, g_pad.l[0], &eye, SHADER_UNIFORM_VEC3);
    SetShaderValue(f, g_pad.l[1], &sun, SHADER_UNIFORM_VEC3);
    SetShaderValue(f, g_pad.l[2], &p->sunColor, SHADER_UNIFORM_VEC3);
    SetShaderValue(f, g_pad.l[3], &p->sky, SHADER_UNIFORM_VEC3);
    SetShaderValue(f, g_pad.l[4], &p->haze, SHADER_UNIFORM_VEC3);
    SetShaderValue(f, g_pad.l[5], &fire, SHADER_UNIFORM_VEC4);
    SetShaderValue(f, g_pad.l[6], &lamps, SHADER_UNIFORM_FLOAT);
    SetShaderValue(f, g_pad.l[7], &app.exposure, SHADER_UNIFORM_FLOAT);
    SetShaderValueMatrix(f, g_pad.l[8], vp);
    SetShaderValue(f, g_pad.l[9], &on, SHADER_UNIFORM_FLOAT);
    SetShaderValue(f, g_pad.l[10], &groundR, SHADER_UNIFORM_FLOAT);
    if (!s.mask.empty()) {   // 溝のある発射場: まわりの地面の奥行きだけを先に描き、地面の下の溝が手前の地面を透けて見えないように
        const Vector4 h0 = {0, 0, 0, 0};
        const float t0 = 0;
        SetShaderValue(g_pad.depth, g_pad.hingeD, &h0, SHADER_UNIFORM_VEC4);
        SetShaderValue(g_pad.depth, g_pad.tiltD, &t0, SHADER_UNIFORM_FLOAT);
        rlDrawRenderBatchActive();
        rlColorMask(false, false, false, false);
        for (const Mesh& m : s.mask) DrawMesh(m, g_pad.dmat, model);
        rlColorMask(true, true, true, true);
    }
    DrawPadPieces(s, g_pad.mat, g_pad.hingeL, g_pad.tiltL, p->f.T, model, false);
    rlEnableBackfaceCulling();
    if (!p->shared) DrawPadFire(app, *p);
}

// 固体ロケットの煙の道: 上がる機体が通った所（発射場の座標 m）を、道のりの等しくない決まった間隔の点で
struct PadTrailPoint { V3 p; double tb, gap; };
static const std::vector<PadTrailPoint>& PadTrail(const App& app, const PadFrame& f) {
    static int made = -1;
    static std::vector<PadTrailPoint> v;
    if (made == f.flight) return v;
    made = f.flight;
    v.clear();
    PadTrack tr;
    if (!PadTrackOf(app, f.body, &tr)) return v;
    const Body& E = app.B[B_EARTH];
    const V3 p0 = tr.p->front(), up = Norm(p0), east = Norm(V3(-up.y, up.x, 0)), south = Cross(east, up), o = PadGroundPoint(E, p0);
    const double t0 = PadLiftoff(f.flight), noz = PadNoz(f), km = PadLiftKm(p0, f.kind) + (noz - PAD_DIM[f.kind].noz) * 0.001;
    auto at = [&](double T) {
        const V3 p = HermiteAt(*tr.t, *tr.p, *tr.v, std::min(t0 + T / 86400, tr.t->back())), d = (TerrainLift(E, p) + PadLift(p, p0, km) - o) * 1000.0;
        return V3(Dot(d, east), Dot(d, up), Dot(d, south));
    };
    double L = 0, next = 0;
    V3 prev = at(0);
    for (double T = 0; T < 85; T += 0.05) {
        const V3 p = at(T), step = p - prev;
        const double len = Len(step);
        while (len > 0 && L + len >= next) {
            const double w = (next - L) / len;
            const V3 dir = step * (1 / len);
            const double gap = 7 + 0.0125 * next;
            v.push_back({prev + step * w - dir * noz, T - 0.05 * (1 - w), gap});
            next += gap;
        }
        L += len;
        prev = p;
    }
    return v;
}

// 煙の粒: 生まれた時刻と番号だけで、今の場所・大きさ・濃さが決まる
struct PadPuff { V3 p; float r, heat, tone, seed, a; bool trail; double depth; };
static void PadPuffs(const App& app, const PadScene& p, std::vector<PadPuff>* out) {
    const double T = p.f.T;
    const int kind = p.f.kind;
    const bool solid = !PadKero(kind);
    if (T < -8.7 || T > 150) return;
    const PadDim& dim = PAD_DIM[kind];
    auto rnd = [](int k, int j) { double v = std::sin(k * 127.1 + j * 311.7) * 43758.5453; return v - std::floor(v); };
    const double hf = p.f.rocketY, glow = p.fire * std::max(0.0, 1 - hf / 700), size = kind == PAD_SLP ? 0.85 : kind == PAD_LC41 ? 0.95 : kind == PAD_LC1 ? 0.8 : kind >= PAD_TNSC ? 0.72 : 1;
    auto add = [&](V3 at, double r, double tone, double seed, double a, bool trail = false) {
        const double d2 = at.x * at.x + (at.z) * (at.z) + std::pow(std::max(0.0, at.y - std::max(dim.nozzle - 8.0, hf)), 2);
        PadPuff q;
        q.p = at;
        q.r = (float)r;
        q.heat = (float)std::min(1.0, glow * ((1.15 + 0.9 * p.lamps) * std::exp(-std::sqrt(d2) / 62)));
        if (trail) q.heat = (float)std::max((double)q.heat, p.fire * (std::exp(-Len(at - p.f.rocket) / 90) + (0.10 + 0.30 * p.lamps) * std::exp(-Len(at - p.f.rocket) / 420)));
        q.tone = (float)tone;
        q.seed = (float)seed;
        q.a = (float)a;
        q.trail = trail;
        out->push_back(q);
    };
    // 溝・煙道の端から噴き出す煙: 出口の場所と向き、強さ。サターン V は溝の北と南、今の 39B は炎のよけ板が北向きなのでほとんど北、
    // 種子島は東の煙道の口。固体ロケットの煙は白く多い
    struct Vent { double x, z, dx, dz, power, wide; int n; };
    static const Vent VS[] = {{0, 74, 0, 1, 1, 1, 105}, {0, -78, 0, -1, 1, 1, 105}}, VH[] = {{0, -78, 0, -1, 1.35, 1.3, 135}, {0, 80, 0, 1, 0.75, 1.0, 75}}, VN[] = {{0, -78, 0, -1, 1.35, 1.35, 150}, {0, 74, 0, 1, 0.45, 0.8, 40}},
                      VT[] = {{54, 0, 1, 0, 1.15, 0.85, 120}}, VB[] = {{34, 0, 1, 0, 1.0, 0.8, 130}},
                      VI2[] = {{33, -33, 0.707, -0.707, 1.1, 0.85, 90}, {-33, 33, -0.707, 0.707, 1.1, 0.85, 90}},   // 第2射点・第1射点の溝は北東と南西へ
                      VI1[] = {{29, -25, 0.753, -0.658, 1.0, 0.8, 85}, {-24, 30, -0.619, 0.785, 1.0, 0.8, 85}},
                      V41[] = {{30, 5.4, 0.984, 0.177, 1.35, 1.0, 125}, {-12, 14, -0.45, 0.893, 0.7, 0.8, 60}};   // 発射施設 41: 東の口へ多く（写真から）
    const Vent* V = kind < PAD_SLS ? VS : kind == PAD_SLS ? VN : kind == PAD_39S ? VH : kind == PAD_SLP ? VI2 : kind == PAD_FLP ? VI1 : kind == PAD_LC41 ? V41 : kind == PAD_LC1 ? VB : VT;
    const int vents = kind >= PAD_TNSC && !PadSolid(kind) ? 1 : 2;
    for (int j = 0; j < vents; j++)
        for (int k = 0; k < V[j].n; k++) {
            const int id = k + j * 500;
            const double u = (k + rnd(id, 0) * 0.8) / V[j].n;
            // 固体ロケットの機体は、点火の前は水の湯気だけで、離昇から 7 秒ほどに集まる
            const double tb = !solid ? -8.5 + 20.5 * u : u < 0.12 ? -5.8 + 5.8 * u / 0.12 : -0.1 + 8.6 * std::pow((u - 0.12) / 0.88, 1.25), a = T - tb;
            if (a <= 0 || (PadSolid(kind) && tb < -0.1)) continue;
            const double pow = (!solid ? std::min(1.0, 0.35 + (tb + 8.5) / 5) * (tb > 7 ? 1 - (tb - 7) / 9 : 1) : tb < -0.1 ? 0.25 : 1 - 0.55 * std::max(0.0, tb - 2) / 6.5) * V[j].power;
            const double run = ((20 + 130 * rnd(id, 1)) * pow * (1 - std::exp(-a / (solid ? 2.0 : 2.6))) + 2.6 * a) * size;
            const double rise = (8 + 5 * rnd(id, 2)) * size * a * (1 - std::exp(-a / 3.5)) * (a > 14 ? 14 / a + (1 - 14 / a) * 0.35 : 1);
            const double wide = (rnd(id, 3) - (V[j].dx != 0 ? 0.5 : 0.62)) * (20 + 95 * (1 - std::exp(-a / 6))) * V[j].wide * size;
            const double r = (7 + 34 * (1 - std::exp(-a / 5.0)) + 0.55 * a) * size * (solid && tb < -0.1 ? 0.6 : 1);
            const double fade = std::min(1.0, a / 0.5) * (1 - ApolloSmooth((a - 34) / 90)) * (solid && tb < -0.1 ? 0.55 : 0.92);
            const double tone = solid ? 0.02 + 0.16 * rnd(id, 4) : 0.25 + 0.65 * rnd(id, 4) * (tb < -2 ? 1.0 : 0.8);
            if (kind == PAD_LC1) {   // 溝の底から、東へ上りながら。離昇の前の弱い炎では少ない
                const double q = tb < -3 ? 0.35 : 1;
                add(V3(V[j].x + run * 1.25, -36 + 36 * std::min(1.0, run / 150) + rise * (0.4 + 0.6 * q) * 0.8 + r * 0.30, wide * 0.55), r * (0.5 + 0.5 * q), tone, rnd(id, 5), fade * q);
                continue;
            }
            if (V[j].dx != 0 && V[j].dz != 0) {
                add(V3(V[j].x + V[j].dx * run - V[j].dz * wide - 2.2 * std::max(0.0, a - 5), 5 * size + rise + r * 0.35, V[j].z + V[j].dz * run + V[j].dx * wide), r, tone, rnd(id, 5), fade);
                continue;
            }
            add(V3(V[j].x + V[j].dx * run + (V[j].dx != 0 ? 0 : wide) - 2.2 * std::max(0.0, a - 5), 5 * size + rise + r * 0.35, V[j].z + V[j].dz * run + (V[j].dx != 0 ? wide : 0)), r, tone, rnd(id, 5), fade);
        }
    // 移動発射台の下と上のまわりを這う煙と、床の水の湯気
    const int M = kind == PAD_LC1 ? 0 : solid ? 110 : 84;
    for (int k = 0; k < M; k++) {
        const int id = 2000 + k;
        const double u = (k + rnd(id, 0)) / M, tb = !solid ? -7.0 + 19.0 * u : u < 0.15 ? -5.5 + 5.5 * u / 0.15 : 9.0 * std::pow((u - 0.15) / 0.85, 1.2), a = T - tb;
        if (a <= 0 || (PadSolid(kind) && tb < 0)) continue;
        const double th = 2 * PI * rnd(id, 1), run = (24 + 62 * rnd(id, 2)) * (1 - std::exp(-a / 2.6)) * size, r = (4 + 19 * (1 - std::exp(-a / 5)) + 0.5 * a) * size * (solid && tb < 0 ? 0.6 : 1);
        const double y = dim.base + 2 + r * 0.3 + (3.2 + 3 * rnd(id, 3)) * a * (1 - std::exp(-a / 5));
        const double fade = std::min(1.0, a / 0.6) * (1 - ApolloSmooth((a - 24) / 60)) * (solid && tb < 0 ? 0.5 : 0.80);
        add(V3(std::cos(th) * (13 * size + run) * 0.6 - 2.2 * std::max(0.0, a - 4), y, std::sin(th) * (13 * size + run)), r, solid ? 0.02 + 0.14 * rnd(id, 4) : 0.12 + 0.4 * rnd(id, 4), rnd(id, 5), fade);
    }
    // 固体ロケットの後ろに残る煙の柱（炎の先から。高さ 9〜14 km で薄く消していく）
    if (!solid) return;
    const std::vector<PadTrailPoint>& tr = PadTrail(app, p.f);
    const double flame = (kind == PAD_SLS || kind == PAD_39S) ? 62 : 44;
    for (size_t k = 0; k < tr.size(); k++) {
        const PadTrailPoint& q = tr[k];
        if (q.tb > T) break;
        const double a = T - q.tb, back = Len(q.p - p.f.rocket);
        const int id = 5000 + (int)k;
        const double r = std::max(((kind == PAD_SLS || kind == PAD_39S) ? 11.0 : 7.5), q.gap * 0.85) + ((kind == PAD_SLS || kind == PAD_39S) ? 13 : 9) * (1 - std::exp(-a / 6)) + 0.35 * a;
        const double fade = ApolloSmooth((back - flame * 0.6 - r * 0.7) / (flame + 1.2 * r)) * (1 - ApolloSmooth((a - 26) / 34)) * (1 - ApolloSmooth((q.p.y - 9000) / 5000)) * 0.86;
        if (fade < 0.01) continue;
        const double j = 0.35 * r * std::min(1.0, a / 5);
        add(q.p + V3((rnd(id, 1) - 0.5) * 2 * j - 1.6 * a, (rnd(id, 2) - 0.5) * j, (rnd(id, 3) - 0.5) * 2 * j), r, 0.02 + 0.12 * rnd(id, 4), rnd(id, 5), fade, true);
    }
}

static void DrawPadFire(App& app, const PadScene& p) {
    const Cam& c = app.cam;
    const double T = p.f.T, hf = p.f.rocketY;
    const int kind = p.f.kind;
    const bool solid = !PadKero(kind);
    const PadDim& dim = PAD_DIM[kind];
    std::vector<PadPuff> puffs;
    PadPuffs(app, p, &puffs);
    const double fw = app.B[p.f.body].active && T < 60 ? PadFlameW(hf * 0.001) * p.fire * (T < 0 && !solid ? 0.55 + 0.45 * PadSmooth(-6, -2, T) : 1) : 0;
    if (puffs.empty() && fw <= 0) return;
    const V3 o = ViewRel(app, p.f.o);
    auto W = [&](V3 q) { return o + (p.f.e * q.x + p.f.u * q.y + p.f.s * q.z) * 0.001; };
    const Vector4 ground = {(float)p.f.u.x, (float)p.f.u.y, (float)p.f.u.z, (float)p.f.ToLocal(c.pos).y + (p.f.kind == PAD_LC1 ? 44.0f : 0.0f)};
    SetPassProjection(c, p.near, p.far);
    rlEnableDepthTest();
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    auto vert = [&](V3 q, float u, float v) { rlTexCoord2f(u, v); rlVertex3f((float)q.x, (float)q.y, (float)q.z); };
    auto flame = [&](double fw, bool halos) {
        const float clock = (float)std::fmod(T + 100, 1000), len = (float)(((kind == PAD_SLS || kind == PAD_39S) ? 112 : kind >= PAD_TNSC ? 82 : 78) + (kind >= PAD_TNSC ? 50 : 70) * std::min(1.0, hf / 1500)) * (solid && T < -0.15 ? 0.3f : 1.0f);
        rlSetBlendFactors(0x0001, 0x0303, 0x8006);   // 1, 1 - 濃さ, 足す
        BeginBlendMode(BLEND_CUSTOM);
        BeginShaderMode(g_pad.flame);
        SetShaderValue(g_pad.flame, g_pad.f[0], &ground, SHADER_UNIFORM_VEC4);
        SetShaderValue(g_pad.flame, g_pad.f[1], &clock, SHADER_UNIFORM_FLOAT);
        SetShaderValue(g_pad.flame, g_pad.f[2], &len, SHADER_UNIFORM_FLOAT);
        rlSetTexture(g_pad.noise.id);
        rlBegin(RL_QUADS);
        const Quaternion pose = PadPose(app, p.f);
        const V3 top = W(p.f.rocket), ax = FromF(Vector3RotateByQuaternion({0, 0, 1}, pose)), rx = FromF(Vector3RotateByQuaternion({1, 0, 0}, pose));
        // 炎の柱: サターン V・H3・PSLV は 1 本にまとまり、SLS・H-IIA・LVM3・タイタンは固体ロケットごとに 2 本
        const int cols = (kind == PAD_SLS || kind == PAD_39S) || PadYoshinobu1(kind) || kind == PAD_SLP || kind == PAD_LC41 ? 2 : 1;
        const V3 apart = kind == PAD_39S ? rx * (double)STS_SRB_X : kind == PAD_SLS ? rx * ART_SRB_X : kind == PAD_LC41 ? FromF(Vector3RotateByQuaternion({cosf(TIT_N), sinf(TIT_N), 0}, pose)) * (double)TIT_SRM_R : kind == PAD_SLP ? FromF(Vector3RotateByQuaternion({cosf(IND_NE), sinf(IND_NE), 0}, pose)) * (double)LVM_S200_R : FromF(Vector3RotateByQuaternion({0, 1, 0}, pose)) * (double)H2A_SRB_R;
        const double half = ((kind == PAD_SLS || kind == PAD_39S) ? 9.5 : kind == PAD_SLP ? 9.0 : kind == PAD_LC41 ? 9.0 : kind == PAD_FLP ? 8.6 : kind == PAD_LC1 ? 7.4 : kind >= PAD_LP1 ? 7.6 : kind == PAD_TNSC ? 10.5 : 13.5) * 0.001 * (solid && T < -0.15 ? 0.45 : 1);
        for (int k = 0; k < cols; k++) {
            const V3 at = cols == 2 ? top + apart * ((k ? 1 : -1) * 0.001) : top, mid = at + ax * (len * 0.0004);
            V3 side = Cross(ax, mid);
            side = Len(side) > 1e-9 ? Norm(side) : c.right;
            rlColor4ub(0, solid ? 255 : 0, 0, (unsigned char)(255 * std::min(1.0, fw)));
            const V3 end = at + ax * (len * 0.001);
            vert(at - side * half, -1, 0); vert(end - side * half, -1, 1); vert(end + side * half, 1, 1); vert(at + side * half, 1, 0);
        }
        // にじみ: 炎のまわりと、発射台の床に当たった所
        auto halo = [&](V3 at, double r, double k) {
            const V3 x = c.right * (r * 0.001), y = c.up * (r * 0.001);
            rlColor4ub(255, 0, 0, (unsigned char)(255 * std::min(1.0, k)));
            vert(at - x - y, -1, -1); vert(at + x - y, 1, -1); vert(at + x + y, 1, 1); vert(at - x + y, -1, 1);
        };
        if (halos) halo(top + ax * 0.030, 60, (0.18 + 0.30 * p.lamps) * fw);
        const double floor = halos ? std::max(0.0, 1 - (hf - dim.nozzle) / 130) : 0;
        if (floor > 0) {
            halo(W(V3(0, dim.deck0 - 2, 0)) - c.fwd * 0.014, kind >= PAD_TNSC ? 32 : 46, 0.85 * fw * floor);
            if (kind == PAD_LC1) halo(W(V3(30, -22, 0)), 40, 0.8 * fw * floor);
            else if (kind == PAD_LC41) halo(W(V3(34, 6, 6)), 32, 0.8 * fw * floor);
            else if (PadIndia(kind))
                for (int e = -1; e <= 1; e += 2) halo(W(V3(36 * e, 6, -34 * e)), 28, 0.8 * fw * floor);
            else if (kind >= PAD_TNSC) halo(W(V3(60, 6, 0)), 30, 0.8 * fw * floor);
            if (kind < PAD_SLS) halo(W(V3(0, 9, 84)), 40, 0.7 * fw * floor);
            if (kind < PAD_TNSC) halo(W(V3(0, 7, -84)), 40, 0.7 * fw * floor);
        }
        rlEnd();
        rlSetTexture(0);
        EndShaderMode();
        EndBlendMode();
    };
    if (fw > 0) flame(fw, true);
    if (!puffs.empty()) {
        for (PadPuff& q : puffs) q.depth = Dot(W(q.p), c.fwd);
        std::sort(puffs.begin(), puffs.end(), [](const PadPuff& a, const PadPuff& b) { return a.depth > b.depth; });
        const V3 sd = p.f.e * p.sun.x + p.f.u * p.sun.y + p.f.s * p.sun.z;
        const Vector3 sunV = {(float)Dot(sd, c.right), (float)Dot(sd, c.up), (float)-Dot(sd, c.fwd)};
        BeginBlendMode(BLEND_ALPHA);
        BeginShaderMode(g_pad.smoke);
        SetShaderValue(g_pad.smoke, g_pad.s[0], &ground, SHADER_UNIFORM_VEC4);
        SetShaderValue(g_pad.smoke, g_pad.s[1], &sunV, SHADER_UNIFORM_VEC3);
        SetShaderValue(g_pad.smoke, g_pad.s[2], &p.sunColor, SHADER_UNIFORM_VEC3);
        SetShaderValue(g_pad.smoke, g_pad.s[3], &p.sky, SHADER_UNIFORM_VEC3);
        SetShaderValue(g_pad.smoke, g_pad.s[4], &app.exposure, SHADER_UNIFORM_FLOAT);
        const double leave = app.voyageOn && app.voyProbe == p.f.body ? solid ? (kind == PAD_SLS || kind == PAD_39S) ? PadSmooth(8, 11.5, T) : PadSmooth(3.5, 7, T) : PadSmooth(14, 17.5, T) : 0;
        rlSetTexture(g_pad.noise.id);
        rlBegin(RL_QUADS);
        for (const PadPuff& q : puffs) {
            const V3 at = W(q.p);
            const double r = q.r * 0.001, d = Len(at);
            // カメラが中に入る粒と、塔のそばから上空へ移る間のカメラの前をふさぐ粒は薄く
            const double a = q.a * ApolloSmooth(q.trail ? (d / r - 1.1) / 2.2 : (d / r - 0.35) / 1.0) * (1 - (q.trail ? 0 : leave) * (1 - ApolloSmooth((d - 0.15) / 0.35)));
            if (q.depth < -r || a < 0.01) continue;
            const V3 x = c.right * r, y = c.up * r;
            auto b = [](float v) { return (unsigned char)(255 * std::max(0.0f, std::min(1.0f, v))); };
            rlColor4ub(b(q.heat), b(q.tone), b(q.seed), b((float)a));
            vert(at - x - y, -1, -1); vert(at + x - y, 1, -1); vert(at + x + y, 1, 1); vert(at - x + y, -1, 1);
        }
        rlEnd();
        rlSetTexture(0);
        EndShaderMode();
        EndBlendMode();
    }
    if (fw > 0 && !puffs.empty() && (solid || hf < 400)) flame(fw * (solid ? 0.85 : 0.88 * (1 - ApolloSmooth((hf - 150) / 250))), false);   // まぶしい炎は、手前の薄い煙を通しても見える
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}
