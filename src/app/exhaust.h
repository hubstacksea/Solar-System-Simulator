// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 噴射の炎: 自機とロケットのエンジンに共通の、立体の炎。
// main.cpp の一部で、render3d.h が読み込む（単体ではコンパイルしない）
#pragma once
//
// 噴射口ごとに、噴流の軸のまわりの明るさを式で決め、画面の点ごとに視線に沿って足し合わせる。まわりの空気が薄いほど噴流は大きく
// 広がって淡くなり、濃い所では細く長いまま、衝撃波の明るい節（ショックダイヤモンド）が並ぶ。色と透け方は推進剤で変える。
// 広がる角度・長さ・明るさ・むらは、打ち上げの写真と映像からの推定。
static const char* EXHAUST_VS = R"(
#version 330
in vec3 vertexPosition;
uniform mat4 mvp;
uniform vec3 box;         // 囲む箱: 横の半分、長さ（z は 0..1）
out vec3 pos;             // 噴射口の中心から m。+z が噴流の向き
void main() {
    pos = (vertexPosition + vec3(0.0, 0.0, 0.5)) * box;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";
static const char* EXHAUST_FS = R"(
#version 330
in vec3 pos;
uniform mat4 mvp;
uniform vec3 box;
uniform vec3 eye;         // カメラの場所（pos と同じ座標）
uniform vec4 shape;       // 噴射口の半径 m、長さ m、1 m あたりの広がり、縁のなだらかさ（0 くっきり、1 真空）
uniform vec4 look;        // 明るさ、明るい芯の長さ m、衝撃波の節の強さ、むらの強さ
uniform vec4 colOut;      // 外側の色と、うしろを隠す割合
uniform vec4 colIn;       // 芯の色と、時刻（むらを流す）
uniform vec4 smoke;       // 日の当たった煙の色と濃さ
uniform sampler2D texture0;
out vec4 finalColor;
uniform float rise;       // 噴射口から離れるにつれて現れる長さ m（束ねた噴流が 1 本にまとまる所）
const int N = 16;
void main() {
    vec3 d = normalize(pos - eye);
    // 箱を通る区間
    vec3 inv = 1.0 / (d + vec3(equal(d, vec3(0.0))) * 1e-6);
    vec3 a = (vec3(-box.xy, 0.0) - eye) * inv, b = (box - eye) * inv, lo = min(a, b), hi = max(a, b);
    float t0 = max(max(max(lo.x, lo.y), lo.z), 0.0), t1 = min(min(hi.x, hi.y), hi.z);
    if (t1 <= t0) discard;
    // 軸に近い所を細かく数える（軸にいちばん近い点から見た角度を等分する）
    float s2 = max(dot(d.xy, d.xy), 1e-5), tc = -dot(eye.xy, d.xy) / s2, tm = clamp(tc, t0, t1);
    vec3 m = eye + d * tm;
    float w = max(length(m.xy), 0.5 * (shape.x + max(shape.z, 0.0) * m.z)) / sqrt(s2);
    float th0 = atan((t0 - tc) / w), th1 = atan((t1 - tc) / w), dth = (th1 - th0) / float(N);
    float dz = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
    float r0 = shape.x, L = shape.y, tau = 0.0, hot = 0.0, dust = 0.0, tw = 0.0;
    for (int i = 0; i < N; i++) {
        float th = th0 + (float(i) + dz) * dth, tn = tan(th), t = tc + w * tn, ds = w * (1.0 + tn * tn) * dth;
        vec3 p = eye + d * t;
        float z = p.z, y = z / L;
        if (z < 0.0 || y > 1.0) continue;
        float R = max(r0 + shape.z * z, r0 * 0.18), q = length(p.xy) / R;
        // むら: 軸を通る 2 つの面の模様を合わせる（継ぎ目が無い）。流れに乗って後ろへ動く
        float zz = z / (r0 * 9.0) - colIn.w;
        float n = 0.5 * (texture(texture0, vec2(p.x / R * 0.16 + 0.31, zz * 0.21)).r + texture(texture0, vec2(p.y / R * 0.16 + 0.77, zz * 0.17)).r) - 0.5;
        float rough = look.w * smoothstep(0.0, 0.35, y);
        q += n * rough * 1.1;
        float soft = exp(-2.6 * q * q), firm = 1.0 - smoothstep(0.62, 1.12, q);
        float g = mix(firm, soft, shape.w) * (1.0 - smoothstep(1.0, 1.25, q));
        float fade = 1.0 - smoothstep(0.35, 1.0, y + n * rough * 0.5);
        float thinR = r0 / R, e = g * fade * pow(thinR, 0.45 + 0.75 * shape.w) * smoothstep(-0.01, rise, z) * (1.0 + 1.3 * n * rough);
        float core = exp(-z / look.y) * exp(-3.2 * q * q);
        float cell = fract(z / (r0 * 3.1) + 0.12) - 0.5, rr = length(p.xy) / (r0 * (0.72 - 0.9 * abs(cell)));
        float node = look.z * exp(-z / (r0 * 13.0)) * exp(-rr * rr * 2.2) * smoothstep(0.5, 0.05, abs(cell));
        float k = max(e, 0.0) * ds / r0;
        tau += k;
        hot += (core * 1.7 * smoothstep(-0.01, rise, z) + node * 2.2) * ds / r0;
        dust += g * (1.0 - smoothstep(0.55, 1.0, y)) * smoothstep(0.0, 0.25, y) * (0.75 + 1.3 * n) * ds / R;
        tw += (k + 1e-6) * t;
    }
    tw /= tau + 1e-6 * float(N) + 1e-9;
    float A = 1.0 - exp(-tau * look.x), H = 1.0 - exp(-hot * look.x), S = smoke.a * (1.0 - exp(-dust * 0.9));
    vec3 c = colOut.rgb * A;
    c = c + (1.0 - c) * colIn.rgb * H;
    float al = max(A, H) * colOut.a;
    c += smoke.rgb * S * (1.0 - max(A, H));
    al = al + S * (1.0 - al);
    if (max(max(c.r, c.g), max(c.b, al)) < 0.003) discard;
    c += (dz - 0.5) / 255.0;
    finalColor = vec4(max(c, 0.0), al);
    // 奥行き: 明るさの中心。手前の機体には隠れ、奥の機体には重なる
    vec4 h = mvp * vec4((eye + d * clamp(tw, t0, t1)) / box - vec3(0.0, 0.0, 0.5), 1.0);
    gl_FragDepth = clamp(h.z / h.w * 0.5 + 0.5, 0.0, 1.0);
}
)";

// 1 つの噴流
struct ExhaustJet {
    V3 o, ax;                      // 噴射口の中心と噴流の向き（機体の座標 m）
    double r = 1, len = 10;        // 噴射口の半径と長さ m
    double spread = 0.05, soft = 0;
    double rise = 0;               // この長さをかけて現れる m（束ねたエンジンの、まとまった炎）
    double power = 1, core = 5, nodes = 0, rough = 0.6;
    Vector3 in = {1, 1, 1}, out = {1, 1, 1};
    float cover = 0;               // うしろを隠す割合
    Vector4 smoke = {0, 0, 0, 0};
};
static struct ExhaustFx {
    Shader sh{};
    Material mat{};
    Mesh box{};
    int l[8] = {};
    bool ready = false;
} g_exh;
static void LoadExhaust(Texture2D noise) {
    g_exh.sh = LoadShaderFromMemory(GlslForPlatform(EXHAUST_VS).c_str(), GlslForPlatform(EXHAUST_FS).c_str());
    const char* U[] = {"box", "eye", "shape", "look", "colOut", "colIn", "smoke", "rise"};
    for (int k = 0; k < 8; k++) g_exh.l[k] = GetShaderLocation(g_exh.sh, U[k]);
    g_exh.mat = LoadMaterialDefault();
    g_exh.mat.shader = g_exh.sh;
    g_exh.mat.maps[MATERIAL_MAP_DIFFUSE].texture = noise;
    g_exh.box = GenMeshCube(2, 2, 1);
    g_exh.ready = IsShaderValid(g_exh.sh);
}
static void UnloadExhaust() {
    UnloadMesh(g_exh.box);
    UnloadShader(g_exh.sh);
    MemFree(g_exh.mat.maps);
}

// 噴流を描く。rel: カメラから見た機体の位置 km、q: 機体の向き
static void DrawJets(V3 rel, Quaternion q, const std::vector<ExhaustJet>& jets) {
    if (!g_exh.ready || jets.empty()) return;
    rlDrawRenderBatchActive();
    const float clock = (float)std::fmod(GetTime() * 5.0, 1000.0);
    const V3 eyeM = FromF(Vector3RotateByQuaternion(ToF(rel * -1000.0), QuaternionInvert(q)));   // 機体の座標で見たカメラ m
    rlDisableDepthMask();
    rlSetBlendFactors(0x0001, 0x0303, 0x8006);   // 1, 1 - 濃さ, 足す
    BeginBlendMode(BLEND_CUSTOM);
    for (size_t k = 0; k < jets.size(); k++) {
        const ExhaustJet& j = jets[k];
        if (j.power < 0.002) continue;
        const V3 z = Norm(j.ax), x = Norm(std::fabs(z.x) < 0.9 ? Cross(z, V3(1, 0, 0)) : Cross(z, V3(0, 1, 0))), y = Cross(z, x), e = eyeM - j.o;
        const double half = std::max(j.r, j.r + j.spread * j.len) * 1.27;
        const Vector3 box = {(float)half, (float)half, (float)j.len}, eye = {(float)Dot(e, x), (float)Dot(e, y), (float)Dot(e, z)};
        const Vector4 shape = {(float)j.r, (float)j.len, (float)j.spread, (float)j.soft}, look = {(float)j.power, (float)j.core, (float)j.nodes, (float)j.rough};
        const Vector4 out = {j.out.x, j.out.y, j.out.z, j.cover}, in = {j.in.x, j.in.y, j.in.z, clock + 0.37f * k};
        SetShaderValue(g_exh.sh, g_exh.l[0], &box, SHADER_UNIFORM_VEC3);
        SetShaderValue(g_exh.sh, g_exh.l[1], &eye, SHADER_UNIFORM_VEC3);
        SetShaderValue(g_exh.sh, g_exh.l[2], &shape, SHADER_UNIFORM_VEC4);
        SetShaderValue(g_exh.sh, g_exh.l[3], &look, SHADER_UNIFORM_VEC4);
        SetShaderValue(g_exh.sh, g_exh.l[4], &out, SHADER_UNIFORM_VEC4);
        SetShaderValue(g_exh.sh, g_exh.l[5], &in, SHADER_UNIFORM_VEC4);
        SetShaderValue(g_exh.sh, g_exh.l[6], &j.smoke, SHADER_UNIFORM_VEC4);
        const float rise = (float)j.rise;
        SetShaderValue(g_exh.sh, g_exh.l[7], &rise, SHADER_UNIFORM_FLOAT);
        const V3 c = j.o + z * (0.5 * j.len);
        Matrix m = MatrixIdentity();   // 箱（±1, ±1, ±0.5）→ 機体の座標 m
        m.m0 = (float)(x.x * half); m.m1 = (float)(x.y * half); m.m2 = (float)(x.z * half);
        m.m4 = (float)(y.x * half); m.m5 = (float)(y.y * half); m.m6 = (float)(y.z * half);
        m.m8 = (float)(z.x * j.len); m.m9 = (float)(z.y * j.len); m.m10 = (float)(z.z * j.len);
        m.m12 = (float)c.x; m.m13 = (float)c.y; m.m14 = (float)c.z;
        m = MatrixMultiply(MatrixMultiply(MatrixMultiply(m, MatrixScale(0.001f, 0.001f, 0.001f)), QuaternionToMatrix(q)), MatrixTranslate((float)rel.x, (float)rel.y, (float)rel.z));
        // カメラが箱の外なら手前の面、中（と、すぐそば）なら奥の面から視線をたどる
        const double pad = 2.0;
        const bool inside = std::fabs(eye.x) < half + pad && std::fabs(eye.y) < half + pad && eye.z > -pad && eye.z < j.len + pad;
        rlEnableBackfaceCulling();
        rlSetCullFace(inside ? RL_CULL_FACE_FRONT : RL_CULL_FACE_BACK);
        DrawMesh(g_exh.box, g_exh.mat, m);
    }
    rlSetCullFace(RL_CULL_FACE_BACK);
    EndBlendMode();
    rlEnableDepthMask();
}

// 自機の噴射: 位置と太さは自機の形（ShipPose）に合わせる。色はエンジンごと。架空の機体なので、真空でも空気の中の炎のように描く
static void DrawExhaust(const ShipPose& p, Vector3 col, double glow, V3 rel, Quaternion q) {
    if (glow < 0.01) return;
    const float t = (float)GetTime();
    std::vector<ExhaustJet> jets;
    auto jet = [&](Vector3 o, float r, float full, float w, float seed, float nodes, float rough) {
        const float g = (float)glow * w;
        if (g < 0.01f) return;
        ExhaustJet j;
        j.o = FromF(o);
        j.ax = V3(0, 0, 1);
        j.r = r;
        j.len = full * (0.25 + 0.75 * g) * (1.0f + 0.035f * sinf(t * 43.0f + seed) + 0.025f * sinf(t * 71.0f));
        j.spread = -0.55 * r / j.len;
        j.soft = 0.55;
        j.power = 0.95 * std::min(1.0f, w * 1.5f) * (0.25 + 0.75 * glow);
        j.core = j.len * 0.17;
        j.nodes = nodes * (0.3 + 0.7 * glow);
        j.rough = rough;
        j.out = col;
        j.in = Vector3Lerp(col, {1, 1, 1}, 0.86f);
        j.cover = 0.25f;
        jets.push_back(j);
    };
    for (int s = -1; s <= 1; s += 2) {
        const Matrix B = ShipBlockMatrix(p, (float)s);
        for (int e = -1; e <= 1; e += 2) jet(Vector3Transform({(1.45f + 1.52f) * s, 1.0f * e, 6.2f}, B), 0.40f, 7.5f, p.glow[0], (float)(s + 2 * e), 0.5f, 0.5f);
        jet(Vector3Transform({1.45f * s, 0, 6.6f}, B), 1.0f, 19.0f, p.glow[1], (float)s, 0.9f, 0.45f);
    }
    jet({0, SHIP_MAIN_Y, ShipBellZ(p) + 4.1f}, 2.3f, 30.0f, p.glow[2], 3, 0.8f, 0.7f);
    jet({0, SHIP_MAIN_Y, 6.2f}, 1.5f + 0.5f * p.ringOut, 26.0f + 14.0f * p.ringOut, p.glow[3], 5, 0.0f, 0.18f);
    DrawJets(rel, q, jets);
    // 光る輪のまわりの、にじんだ光
    if (p.glow[3] <= 0.01f) return;
    rlPushMatrix();
    rlTranslatef((float)rel.x, (float)rel.y, (float)rel.z);
    rlMultMatrixf(MatrixToFloat(QuaternionToMatrix(q)));
    rlScalef(0.001f, 0.001f, 0.001f);
    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    for (int k = 0; k < 3; k++) {
        const Vector2 g = ShipRing(p, k);
        for (int h = 0; h < 3; h++) {
            const float w = 0.18f + 0.16f * h, al = (float)glow * p.glow[3] * (90.0f - 24.0f * h);
            const int segs = 48;
            rlBegin(RL_TRIANGLES);
            for (int i = 0; i < segs; i++) {
                const float a0 = 2 * PI * i / segs, a1 = 2 * PI * (i + 1) / segs, r = 1.8f * g.y;
                auto v = [&](float a, float d, float al) {
                    rlColor4ub((unsigned char)(col.x * 255), (unsigned char)(col.y * 255), (unsigned char)(col.z * 255), (unsigned char)al);
                    rlVertex3f(cosf(a) * (r + d), SHIP_MAIN_Y + sinf(a) * (r + d), g.x);
                };
                for (int e = -1; e <= 1; e += 2) { v(a0, 0, al); v(a1, 0, al); v(a1, w * e, 0); v(a0, 0, al); v(a1, w * e, 0); v(a0, w * e, 0); }
            }
            rlEnd();
        }
    }
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
    EndBlendMode();
    rlPopMatrix();
}
