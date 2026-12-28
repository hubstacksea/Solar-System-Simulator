// 地球の砂丘: 起伏を毎コマ全画素で計算すると重いので、カメラの周りを 8 段の細かさ（1 画素 5〜640 m）のタイルに描きためる。
// 模様は地面に固定で、動いた時に新しく入った所だけ描き足す
struct DuneTiles {
    static const int N = 8, T = 128, LV = 8, SIDE = 3120;
    unsigned fbo = 0, tex = 0;
    Shader fs{};
    int l[7]{}, g[7]{};
    Image maps[2]{}, map{};   // 地球・火星。map, mapTex は今の天体のもの
    Texture2D mapTexs[2]{}, mapTex{};
    int body = -1;
    double R = 6378137.0;
    int face = -1;
    bool on = false;
    V3 A, U, V;
    double cu = 0, cv = 0, au = 0, av = 0;   // カメラの真下の面の座標、砂丘の有無を調べた所
    int anyFace = -1;
    bool any = false;
    long long key[LV][N * N]{};
    float ready[LV]{};
};
static DuneTiles g_dn;

// 起動時（ブラウザ版は地図が届いた時）に読む。向き・間隔・高さの地図は tools/make_dune_asset.py
static void LoadDunes(App& app) {
    DuneTiles& D = g_dn;
    if (D.fbo || !EarthDunesPng().data || !MarsDunesPng().data) return;
    D.maps[0] = LoadImageFromMemory(".png", EarthDunesPng().data, (int)EarthDunesPng().size);
    D.maps[1] = LoadImageFromMemory(".png", MarsDunesPng().data, (int)MarsDunesPng().size);
    for (int k = 0; k < 2; k++) {
        if (!D.maps[k].data) return;
        D.mapTexs[k] = LoadTextureFromImage(D.maps[k]);
        SetTextureFilter(D.mapTexs[k], TEXTURE_FILTER_BILINEAR);
    }
    D.fs = LoadShaderFromMemory(GlslForPlatform(DUNE_VS).c_str(), GlslForPlatform(DUNE_FS).c_str());
    const char* F[7] = {"org", "vp", "duneA", "duneU", "duneV", "texture9", "duneK"};
    for (int k = 0; k < 7; k++) D.l[k] = GetShaderLocation(D.fs, F[k]);
    const char* G[7] = {"duneP", "texture9", "duneA", "duneU", "duneV", "duneR", "duneK"};
    for (int k = 0; k < 7; k++) D.g[k] = PlanetLoc(app, G[k]);
    D.tex = rlLoadTexture(nullptr, D.SIDE, D.SIDE, RL_PIXELFORMAT_UNCOMPRESSED_R8G8B8A8, 1);
    for (int p : {RL_TEXTURE_MAG_FILTER, RL_TEXTURE_MIN_FILTER}) rlTextureParameters(D.tex, p, RL_TEXTURE_FILTER_LINEAR);
    for (int p : {RL_TEXTURE_WRAP_S, RL_TEXTURE_WRAP_T}) rlTextureParameters(D.tex, p, RL_TEXTURE_WRAP_CLAMP);
    D.fbo = rlLoadFramebuffer();
    rlFramebufferAttach(D.fbo, D.tex, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0);
}
static void UnloadDunes() {
    DuneTiles& D = g_dn;
    if (!D.fbo) return;
    rlUnloadFramebuffer(D.fbo);
    rlUnloadTexture(D.tex);
    for (int k = 0; k < 2; k++) UnloadTexture(D.mapTexs[k]), UnloadImage(D.maps[k]);
    UnloadShader(D.fs);
    D = {};
}
// 地球を描く直前に、読む画像と位置をシェーダへ渡す
static void DuneUniforms(App& app, int body) {
    const DuneTiles& D = g_dn;
    if (!D.fbo) return;
    bool on = body == D.body && D.on;
    float p[4] = {on ? 1.0f : 0.0f, (float)D.cu, (float)D.cv, 0};
    const int slot = 12;   // 立体の雲の画像（11）の次
    PlanetUniform(app, D.g[0], p, SHADER_UNIFORM_VEC4);
    PlanetUniform(app, D.g[1], &slot, SHADER_UNIFORM_INT);
    if (!on) return;
    Vector3 a = ToF(D.A), u = ToF(D.U), v = ToF(D.V);
    PlanetUniform(app, D.g[2], &a, SHADER_UNIFORM_VEC3);
    PlanetUniform(app, D.g[3], &u, SHADER_UNIFORM_VEC3);
    PlanetUniform(app, D.g[4], &v, SHADER_UNIFORM_VEC3);
    float K[2] = {(float)D.R, D.body == B_MARS ? 125.0f : 250.0f};
    PlanetUniform(app, D.g[6], K, SHADER_UNIFORM_VEC2);
    PlanetUniform(app, D.g[5], D.ready, SHADER_UNIFORM_VEC4, 2);
    rlActiveTextureSlot(slot);
    rlEnableTexture(D.tex);
    rlActiveTextureSlot(0);
}

// 面の座標 (u, v) の辺りの地図（周り 1 マスを含む）に砂丘があるか
static bool DuneSandAt(double u, double v) {
    V3 p = Norm(g_dn.A + g_dn.U * u + g_dn.V * v);
    int W = g_dn.map.width, H = g_dn.map.height;
    int x = (int)std::floor((std::atan2(-p.z, p.x) / (2 * PI) + 0.5) * W), y = (int)std::floor((0.5 - std::atan2(p.y, std::hypot(p.x, p.z)) / PI) * H);
    const unsigned char* d = (const unsigned char*)g_dn.map.data;
    for (int j = -1; j <= 1; j++)
        for (int i = -1; i <= 1; i++)
            if (d[(std::min(H - 1, std::max(0, y + j)) * W + (x + i + W) % W) * 4 + 3] > 14) return true;
    return false;
}

// カメラの周りのタイルのうち、足りないものを 1 コマに 8 枚まで描き足す
static void UpdateDunes(App& app, int body) {
    DuneTiles& D = g_dn;
    if (!D.fbo) return;
    const Body& b = app.B[body];
    if (body != D.body) {   // 近いほうの天体だけ
        if (Len(app.cam.pos - b.pos) - b.d.radius > 1500) return;
        D.body = body, D.map = D.maps[body == B_MARS], D.mapTex = D.mapTexs[body == B_MARS], D.R = b.d.radius * 1000, D.face = D.anyFace = -1;
    }
    D.on = false;
    V3 r = app.cam.pos - b.pos;
    double cw = std::cos(b.spin), sw = std::sin(b.spin), R = b.d.radius, alt = Len(r) - R;
    if (alt > 1500) return;
    V3 X = b.ex * cw - b.ez * sw, Z = b.ex * sw + b.ez * cw;
    V3 m = Norm(V3(Dot(r, X), Dot(r, b.pole) * MapLatScale(b.d), Dot(r, Z)));
    // 立方体の面。継ぎ目は砂漠の少ない経度に置き、行き過ぎても少しは同じ面を使う
    double lo0 = 20 * PI / 180;
    auto axes = [&](int f, V3& a, V3& u, V3& v) {
        if (f < 4) {
            double o = lo0 + f * PI / 2;
            a = V3(std::cos(o), 0, -std::sin(o)), u = V3(-std::sin(o), 0, -std::cos(o)), v = V3(0, 1, 0);
        } else a = V3(0, f == 4 ? 1 : -1, 0), u = V3(1, 0, 0), v = V3(0, 0, 1);
    };
    int best = 0;
    double bd = -2;
    for (int f = 0; f < 6; f++) {
        V3 a, u, v;
        axes(f, a, u, v);
        double k = Dot(m, a) + (f == D.face ? 0.08 : 0.0);
        if (k > bd) bd = k, best = f;
    }
    if (best != D.face) {
        D.face = best;
        axes(best, D.A, D.U, D.V);
        for (auto& q : D.key) std::fill(q, q + D.N * D.N, -1LL);
        std::fill(D.ready, D.ready + D.LV, 0.0f);
    }
    D.cu = Dot(m, D.U) / Dot(m, D.A), D.cv = Dot(m, D.V) / Dot(m, D.A);
    // いちばん粗い段の範囲に砂丘が無ければ、何も描かない
    auto tile = [&](int L) { return 5.0 * (1 << L) * D.T / D.R; };
    double w7 = tile(7) * 4.5;
    bool& any = D.any;
    if (D.anyFace != D.face || std::max(std::fabs(D.cu - D.au), std::fabs(D.cv - D.av)) > w7 * 0.05) {   // 動いた時だけ調べ直す
        D.anyFace = D.face, D.au = D.cu, D.av = D.cv, any = false;
        for (int j = 0; j <= 48 && !any; j++)
            for (int i = 0; i <= 48 && !any; i++) any = DuneSandAt(D.cu + w7 * (i / 24.0 - 1), D.cv + w7 * (j / 24.0 - 1));
    }
    if (!any) return;
    D.on = true;
    int minL = (int)std::floor(std::log2(std::max(1.0, std::max(0.0, alt - 3) * 1000 * 0.0009 * 0.7 / 5)));
    int left = 8;
    unsigned prev = 0;
    int W = 0, H = 0;
    bool begun = false;
    for (int L = D.LV - 1; L >= std::min(minL, D.LV - 1); L--) {
        double t = tile(L), x = D.cu / t, y = D.cv / t, ok = 3.4;
        long long x0 = (long long)std::floor(x + 0.5) - 4, y0 = (long long)std::floor(y + 0.5) - 4;
        std::vector<std::pair<double, std::pair<long long, long long>>> todo;
        for (long long j = y0; j < y0 + D.N; j++)
            for (long long i = x0; i < x0 + D.N; i++) {
                int s = (int)((j & 7) * 8 + (i & 7));
                if (D.key[L][s] == ((j + (1LL << 30)) << 32 | (i + (1LL << 30)))) continue;
                double dx = std::max(0.0, std::max(i - x, x - i - 1)), dy = std::max(0.0, std::max(j - y, y - j - 1));
                todo.push_back({std::max(dx, dy), {i, j}});
            }
        std::sort(todo.begin(), todo.end());
        size_t n = 0;
        for (; n < todo.size() && left > 0; n++, left--) {
            long long i = todo[n].second.first, j = todo[n].second.second;
            int s = (int)((j & 7) * 8 + (i & 7));
            if (!begun) {
                begun = true;
                rlDrawRenderBatchActive();
                prev = rlGetActiveFramebuffer();
                W = prev ? app.lowRes.texture.width : GetRenderWidth(), H = prev ? app.lowRes.texture.height : GetRenderHeight();
                rlDisableDepthTest(), rlDisableBackfaceCulling(), rlDisableColorBlend();
                rlEnableFramebuffer(D.fbo);
                Vector3 a = ToF(D.A), u = ToF(D.U), v = ToF(D.V);
                SetShaderValue(D.fs, D.l[2], &a, SHADER_UNIFORM_VEC3);
                SetShaderValue(D.fs, D.l[3], &u, SHADER_UNIFORM_VEC3);
                SetShaderValue(D.fs, D.l[4], &v, SHADER_UNIFORM_VEC3);
                float K[2] = {(float)D.R, body == B_MARS ? 125.0f : 250.0f};
                SetShaderValue(D.fs, D.l[6], K, SHADER_UNIFORM_VEC2);
            }
            float vp[2] = {(float)((L % 3) * 1040 + (int)(i & 7) * 130), (float)((L / 3) * 1040 + (int)(j & 7) * 130)};
            float org[3] = {(float)(i * D.T - 1), (float)(j * D.T - 1), (float)(t / D.T)};
            rlViewport((int)vp[0], (int)vp[1], 130, 130);
            BeginShaderMode(D.fs);
            SetShaderValue(D.fs, D.l[0], org, SHADER_UNIFORM_VEC3);
            SetShaderValue(D.fs, D.l[1], vp, SHADER_UNIFORM_VEC2);
            SetShaderValueTexture(D.fs, D.l[5], D.mapTex);
            rlBegin(RL_QUADS);
            rlVertex2f(-1, -1), rlVertex2f(1, -1), rlVertex2f(1, 1), rlVertex2f(-1, 1);
            rlEnd();
            EndShaderMode();
            D.key[L][s] = (j + (1LL << 30)) << 32 | (i + (1LL << 30));
        }
        if (n < todo.size()) ok = std::min(ok, todo[n].first);
        float want = (float)(ok * t * D.R), step = (float)(0.25 * t * D.R);
        D.ready[L] = std::min(want, D.ready[L] + step);
    }
    for (int L = 0; L < std::min(minL, D.LV - 1); L++) D.ready[L] = 0;
    for (int L = D.LV - 2; L >= 0; L--) D.ready[L] = std::min(D.ready[L], D.ready[L + 1]);
    if (begun) {
        rlDrawRenderBatchActive();
        rlEnableFramebuffer(prev);
        rlViewport(0, 0, W, H);
        rlEnableColorBlend(), rlEnableDepthTest(), rlEnableBackfaceCulling();
    }
}
