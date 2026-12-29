// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 宇宙から見た地球の縁の空気の層（昼は青い縁、太陽が縁に沈む前後は橙から青へ移る薄明の帯）。
// main.cpp の一部で、render3d.h が読み込む（単体ではコンパイルしない）
//
// 視線に沿って、日が当たる空気が散らす光を足す（シェーダ AIRLIMB_VS）。画素ごとに計算すると重いので、縁に沿った輪の網目の
// 頂点でだけ計算し、間は補間する（色は縁に沿ってなめらかで、変わるのは高さの方向。輪は低い所ほど細かい）

static const float LIMB_H[] = {-156, -110, -75, -50, -32, -20, -12, -6, -2.5f, -0.8f, -0.01f,   // 視線が一番低くなる高さ km（負は地面に当たる）
                               0.01f, 1, 2, 3.5f, 5, 7, 9, 11, 13.5f, 16, 19, 22, 25, 29, 33, 38, 44, 51, 60, 70, 80};

static void LoadLimbAir(App& app) {
    app.limbShader = LoadShaderFromMemory(GlslForPlatform(AIRLIMB_VS).c_str(), GlslForPlatform(AIRLIMB_FS).c_str());
    static const char* N[] = {"camP", "pole", "sunP", "level", "axE", "axF"};
    for (int k = 0; k < 6; k++) app.locLimb[k] = GetShaderLocation(app.limbShader, N[k]);
    const int NA = 384, NH = sizeof LIMB_H / sizeof LIMB_H[0];
    Mesh& m = app.limbMesh;
    m.vertexCount = (NA + 1) * NH, m.triangleCount = NA * (NH - 1) * 2;
    m.vertices = (float*)MemAlloc(m.vertexCount * 3 * sizeof(float));
    m.indices = (unsigned short*)MemAlloc(m.triangleCount * 3 * sizeof(unsigned short));
    float* v = m.vertices;
    unsigned short* q = m.indices;
    for (int i = 0; i <= NA; i++)
        for (int j = 0; j < NH; j++) *v++ = (float)std::cos(2 * PI * i / NA), *v++ = (float)std::sin(2 * PI * i / NA), *v++ = LIMB_H[j];
    for (int i = 0; i < NA; i++)
        for (int j = 0; j + 1 < NH; j++) {
            int a = i * NH + j, c = a + NH;
            for (int k : {a, a + 1, c + 1, a, c + 1, c}) *q++ = (unsigned short)k;
        }
    UploadMesh(&m, false);
}
static void UnloadLimbAir(App& app) {
    UnloadShader(app.limbShader);
    UnloadMesh(app.limbMesh);
}

// 地球と雲の直後、大気光・夜光雲・オーロラの前に描く
static void DrawLimbAir(App& app) {
    const Cam& c = app.cam;
    const Body& b = app.B[B_EARTH];
    if (!app.limbShader.id || !b.active || GetRelativity(app).on) return;
    V3 rel = CamRel(c, b.pos) * -1;   // 地球の中心から見たカメラ
    double r = Len(rel), R = b.d.radius, px = std::max(0.0, r - R) / c.focal;   // px: 縁での 1 画素の長さ km（およそ）
    double in = std::max(0.0, std::min(1.0, (r - SurfaceRadius(b, Norm(rel)) - 25) / 35));   // 大気の中では空の描き方（SKY_FS）に任せる
    if (in <= 0 || px > 60 || (Dot(rel * (-1 / r), c.fwd) < 0 && r > R * 3)) return;
    // 楕円体を球にする座標（極の向きに a/b 倍）、単位 km
    double k = R / (R - 21.385);
    V3 o = rel + b.pole * (Dot(rel, b.pole) * (k - 1)), ds = app.B[B_SUN].pos - c.pos;
    V3 sun = Norm(app.B[B_SUN].pos - b.pos);
    sun = Norm(sun + b.pole * (Dot(sun, b.pole) * (k - 1)));
    V3 u = Norm(o), e = Cross(u, sun);
    e = Len(e) > 1e-4 ? Norm(e) : Norm(Cross(u, std::fabs(u.x) < 0.7 ? V3(1, 0, 0) : V3(0, 1, 0)));
    // 露出: 太陽が縁に沈むと、目が慣れて暗い薄明の帯まで見える（40 倍は見た目で決めた目安）
    double dep = (std::asin(std::min(1.0, R / r)) - AngleBetween(ds, b.pos - c.pos)) / DEG;
    double x = std::max(0.0, std::min(1.0, (dep + 1) / 6));
    float gain = (float)std::pow(40.0, x * x * (3 - 2 * x));
    Vector3 of = ToF(o), sd = ToF(sun), ef = ToF(e), ff = ToF(Cross(e, u));
    float pole[4] = {(float)b.pole.x, (float)b.pole.y, (float)b.pole.z, (float)(1 / k - 1)};
    float lv[4] = {(float)(in * in * (3 - 2 * in) * std::min(1.0, (60 - px) / 20)), gain, (float)R, 0};
    SetPassProjection(c, 1.0, 1e6);
    rlDisableDepthTest();
    rlDisableBackfaceCulling();
    BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
    SetShaderValue(app.limbShader, app.locLimb[0], &of, SHADER_UNIFORM_VEC3);
    SetShaderValue(app.limbShader, app.locLimb[1], pole, SHADER_UNIFORM_VEC4);
    SetShaderValue(app.limbShader, app.locLimb[2], &sd, SHADER_UNIFORM_VEC3);
    SetShaderValue(app.limbShader, app.locLimb[3], lv, SHADER_UNIFORM_VEC4);
    SetShaderValue(app.limbShader, app.locLimb[4], &ef, SHADER_UNIFORM_VEC3);
    SetShaderValue(app.limbShader, app.locLimb[5], &ff, SHADER_UNIFORM_VEC3);
    Material mat = app.mat;
    mat.shader = app.limbShader;
    DrawMesh(app.limbMesh, mat, MatrixIdentity());
    EndBlendMode();
    rlEnableBackfaceCulling();
    rlEnableDepthTest();
}
