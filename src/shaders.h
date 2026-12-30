// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// 天体描画用シェーダ (GLSL 330)。テクスチャ無しで手続き的に模様を生成する。
//  - 近づくほど細かいオクターブを足す（画素より小さい模様は打ち切る）ので、地表付近でも模様が潰れない
//  - 地形の高さの勾配を解析的に求めて法線を揺らし、山やクレーターの陰影を付ける
//  - 天体ごとの特徴（月の海、火星の極冠、木星の大赤斑、地球の大陸・雲・夜景など）を detail.x で描き分ける
#pragma once

// 頂点・フラグメントシェーダで共通の部分（隣り合う文字列リテラルとしてシェーダの文字列につなぐ）
#define NOISE_GLSL R"(
#define MAP_STYLE int(mapInfo2.x + 0.5)   // 地図の表面模様の種類
// ---- 整数ハッシュ（座標が大きくても劣化しないので、地表付近の細かいオクターブでも使える）
uint hashu(ivec3 c) {
    uvec3 v = uvec3(c) * uvec3(1597334673u, 3812015801u, 2798796415u);
    uint n = (v.x ^ v.y ^ v.z) * 1597334673u;
    n ^= n >> 15; n *= 2246822519u; n ^= n >> 13; n *= 3266489917u; n ^= n >> 16;
    return n;
}
float hash1(ivec3 c) { return float(hashu(c) >> 8u) * (1.0 / 16777216.0); }

float vnoise(vec3 x) {
    vec3 fl = floor(x);
    ivec3 i = ivec3(fl);
    vec3 f = x - fl;
    vec3 u = f * f * (3.0 - 2.0 * f);
    float a = hash1(i), b = hash1(i + ivec3(1, 0, 0)), c = hash1(i + ivec3(0, 1, 0)), d = hash1(i + ivec3(1, 1, 0));
    float e = hash1(i + ivec3(0, 0, 1)), g = hash1(i + ivec3(1, 0, 1)), h = hash1(i + ivec3(0, 1, 1)), k = hash1(i + ivec3(1, 1, 1));
    return mix(mix(mix(a, b, u.x), mix(c, d, u.x), u.y), mix(mix(e, g, u.x), mix(h, k, u.x), u.y), u.z);
}

// 値ノイズと解析的な勾配 (x: 値 0..1, yzw: 勾配)
vec4 noisedAt(ivec3 i, vec3 w) {   // i: 格子のセル、w: セルの中の位置
    vec3 u = w * w * (3.0 - 2.0 * w);
    vec3 du = 6.0 * w * (1.0 - w);
    float a = hash1(i), b = hash1(i + ivec3(1, 0, 0)), c = hash1(i + ivec3(0, 1, 0)), d = hash1(i + ivec3(1, 1, 0));
    float e = hash1(i + ivec3(0, 0, 1)), f = hash1(i + ivec3(1, 0, 1)), g = hash1(i + ivec3(0, 1, 1)), h = hash1(i + ivec3(1, 1, 1));
    float k1 = b - a, k2 = c - a, k3 = e - a;
    float k4 = a - b - c + d, k5 = a - c - e + g, k6 = a - b - e + f;
    float k7 = -a + b + c - d + e - f - g + h;
    float v = a + k1 * u.x + k2 * u.y + k3 * u.z + k4 * u.x * u.y + k5 * u.y * u.z + k6 * u.z * u.x + k7 * u.x * u.y * u.z;
    vec3 dv = du * vec3(k1 + k4 * u.y + k6 * u.z + k7 * u.y * u.z,
                        k2 + k5 * u.z + k4 * u.x + k7 * u.z * u.x,
                        k3 + k6 * u.x + k5 * u.y + k7 * u.x * u.y);
    return vec4(v, dv);
}
vec4 noised(vec3 x) {
    vec3 fl = floor(x);
    return noisedAt(ivec3(fl), x - fl);
}

// 3D 格子のセルに 1 つずつ置く円形の模様（クレーター・火山・黒点）。無ければ false
bool cellSpotAt(ivec3 c, vec3 f, float density, float rmin, float rmax, out vec3 d, out float r, out float rnd) {
    d = vec3(0.0); r = 1.0; rnd = 0.0;
    if (hash1(c + ivec3(5, 71, 29)) > density) return false;
    float sz = hash1(c + ivec3(41, 13, 97));
    r = mix(rmin, rmax, sz * sz);
    vec3 ctr = vec3(r * 1.7) + vec3(hash1(c + ivec3(1, 2, 3)), hash1(c + ivec3(4, 5, 6)), hash1(c + ivec3(7, 8, 9))) * (1.0 - 3.4 * r);
    d = f - ctr;
    rnd = hash1(c + ivec3(11, 12, 13));
    return true;
}
bool cellSpot(vec3 p, float F, float density, vec3 salt, float rmin, float rmax, out vec3 d, out float r, out float rnd) {
    vec3 q = p * F + salt, fl = floor(q);
    return cellSpotAt(ivec3(fl), q - fl, density, rmin, rmax, d, r, rnd);
}

)"

// 標高データより細かい手続きの起伏の高さ（地形の格子の頂点用。値はフラグメントシェーダの陰影の起伏と同じ式の、周波数 fLo より
// 細かい部分）。sp: 格子点の間隔（単位球の長さ）。それより細かいものは省く。bodies.h の CPU 版（BodyBumps）と同じ計算
#define BUMPS_GLSL R"(
float bandW(float f, float sp, float fLo) { return (1.0 - smoothstep(0.15, 0.5, f * sp)) * smoothstep(0.5, 1.0, f / fLo); }
// fbm（オクターブはすべて）
float fbm0(vec3 p, float f, int oct, float gain, vec3 o) {
    float s = 0.0, a = 1.0;
    for (int i = 0; i < oct; i++) {
        s += a * (vnoise(p * f + o + float(i) * 7.13) * 2.0 - 1.0);
        a *= gain; f *= 2.03;
    }
    return s;
}
float fbmBand(vec3 p, float f, int oct, float gain, vec3 o, float sp, float fLo) {
    float s = 0.0, a = 1.0;
    for (int i = 0; i < oct && f * sp < 0.5; i++) {
        float w = bandW(f, sp, fLo);
        if (w > 0.0) s += a * w * (vnoise(p * f + o + float(i) * 7.13) * 2.0 - 1.0);
        a *= gain; f *= 2.03;
    }
    return s;
}
// クレーターの断面: x（中心からの距離 / 半径）の高さと傾き dh（深さ 1 あたり）。s: 新しさ。1 は新しいお椀形（深さ / 直径
// 約 0.2）。小さいほど崩れて浅く（0 で 0.3 倍）、底は埋まって平らに、縁は低くなる（火星: 風で運ばれた塵・砂が積もり、削られる）
float craterShape(float x, float s, out float dh) {
    float k = mix(0.3, 1.0, s), rim = 0.25 * mix(0.3, 1.0, s), fl = (1.0 - s) * 0.55;
    if (x < 1.0) { dh = x * x > fl ? 2.0 * x * k : 0.0; return (max(x * x, fl) - 1.0 + rim) * k; }
    float t = (x - 1.0) * 3.5, e = exp(-t * t);
    dh = -rim * 7.0 * t * e * k;
    return rim * e * k;
}
// クレーターの新しさ: worn = 0 はすべて新しい。worn = 1（火星）はほとんどが崩れていて、新しいものは 4 分の 1 ほど（rnd^2 > 0.56 は
// rnd > 0.75 で、光条のある新しいクレーターと同じもの）
float craterFresh(float rnd, float worn) { return mix(1.0, rnd * rnd, worn); }
// クレーターの多さに層ごと（小さい層へ）に掛ける値: worn = 1 では小さいものほど埋まって消え、0.8 倍ずつ（目安）
float craterLayerK(float worn) { return mix(1.0, 0.8, worn); }
// 崩れたクレーターの天体: 火星（塵・砂）と、カリスト（氷が昇華して縁が崩れ、直径 1 km より小さいクレーターが少ない）
float craterWorn(int style) { return style == 3 || style == 7 ? 1.0 : 0.0; }
// 冥王星のスプートニク平原（中心 北緯 20°・東経 180°、南北 約 1050 km・東西 約 800 km の窒素の氷の盆地）の割合。
// 縁は場所で ±7% ほど揺らす
float plutoSP(vec3 p, vec3 o) {
    vec3 n = normalize(p);
    float la = degrees(atan(n.y, length(n.xz))) - 20.0, lo = mod(degrees(atan(-n.z, n.x)) + 360.0, 360.0) - 180.0;
    float e = (la / 26.0) * (la / 26.0) + (lo / 20.0) * (lo / 20.0) + (vnoise(n * 12.0 + o + 5.0) - 0.5) * 0.3;
    return 1.0 - smoothstep(0.85, 1.0, e);
}
// 地図のある天体の、地図より細かいクレーターの多さに掛ける値。表面が若いほど少ない（値はクレーターの数からの目安）:
// イオは火山の噴出物で埋まり 0、エウロパ（年代 約 6000 万年）・タイタン（雨・風で削られる）・トリトン（約 1 億年）は
// 月の高地の数 % ほど、エンケラドゥスの南極地域（南緯 55° より南）とスプートニク平原は 0
float mapCraterK(int style, vec3 p, vec3 o) {
    if (style == 4) return 0.0;
    if (style == 5) return 0.03;
    if (style == 25) return 0.02;
    if (style == 12) return 0.08;
    if (style == 11) return smoothstep(-0.87, -0.77, normalize(p).y);
    if (style == 10) return 1.0 - plutoSP(p, o);
    return 1.0;
}
float cratersBand(vec3 p, float density, float F0, vec3 salt, float sp, float fLo, float worn) {
    float s = 0.0, F = F0, dk = density;
    for (int i = 0; i < 16 && F * 1.7 * sp < 0.5; i++, F *= 2.2, dk *= craterLayerK(worn)) {
        vec3 d; float r, rnd;
        if (!cellSpot(p, F, dk, salt + float(i) * 31.7, 0.08, 0.29, d, r, rnd)) continue;
        float x = length(d) / r;
        if (x >= 1.7) continue;
        float dh, h = craterShape(x, craterFresh(rnd, worn), dh);
        s += bandW(F / (2.0 * r), sp, fLo) * h * 0.4 * r / F;
    }
    return s;
}
// 火星の崖（細かい標高の傾き s（tan）が大きい所。マリネリス渓谷の壁・クレーターの内壁など）の、データより細かい形（手続き。
// 値はどれも HiRISE などの画像の見た目からの目安）:
//  - 地層の段: 標高 STRATA_M ごとに、3 割が平らな棚、7 割が急な崖（傾きは最大でデータの 2.1 倍）。層の高さは場所で ±90 m ほど波打つ
//  - 尾根と溝: 鋭い尾根の並ぶノイズ（振幅は傾きに比例し、傾き 0.5 で最初のオクターブ ±570 m ほど）
// 崖の割合は傾き 7°〜19° で 0 から 1 へ
const float STRATA_M = 250.0;
float cliffWall(float s) { return smoothstep(0.12, 0.35, s); }
float cliffRidgeA(float s) { return cliffWall(s) * 0.8 * min(s, 0.8) / 1200.0; }   // 尾根と溝の振幅（単位球の長さ）
// 点 p（単位球）・標高 hm m の地層の番号（小数）
float strataT(float hm, vec3 p, vec3 o) { return hm / STRATA_M + (vnoise(p * 300.0 + o + 91.0) - 0.5) * 0.7; }
// 段にした地層の番号と、傾きの倍率 dd
float strataStep(float t, out float dd) {
    float i = floor(t), x = clamp((t - i - 0.3) / 0.7, 0.0, 1.0);
    dd = 6.0 * x * (1.0 - x) / 0.7;
    return i + x * x * (3.0 - 2.0 * x);
}
// 段の強さ: 崖の割合。間隔 spM m より細かい段（急な崖（傾き 0.8）での幅 STRATA_M / 0.8）は消す（傾きは遠くでは画素の
// 大きさでならされて小さく出るので、傾きによらず消す）
float strataK(float s, float spM) { return cliffWall(s) * (1.0 - smoothstep(0.15, 0.5, spM * 0.8 / STRATA_M)); }
// 尾根の鋭いノイズ（値 −0.5..0.5）の、周波数 fLo より細かい部分
float ridgeBand(vec3 p, float f, int oct, float gain, vec3 o, float sp, float fLo) {
    float s = 0.0, a = 1.0;
    for (int i = 0; i < oct && f * sp < 0.5; i++) {
        float w = bandW(f, sp, fLo);
        if (w > 0.0) s += a * w * (0.5 - abs(vnoise(p * f + o + float(i) * 7.13) * 2.0 - 1.0));
        a *= gain; f *= 2.03;
    }
    return s;
}
// 岩石・氷天体の手続きの表面の値: 起伏の強さ・クレーターの多さ・月と水星の海・冥王星のハート
void rockyParams(vec3 p, int style, vec3 o, out float rough, out float dens, out float mare, out float heart) {
    rough = 1.0; dens = 0.55; mare = 0.0; heart = 0.0;
    if (style == 1 || style == 2) {   // 月・水星: 海（平らで暗い溶岩平原）
        mare = smoothstep(0.05, 0.25, fbm0(p, 1.3, 4, 0.55, o + 9.0));
        if (style == 2) mare *= 0.45;
        dens = mix(0.6, 0.22, mare);
        rough = mix(1.0, 0.3, mare);
    }
    else if (style == 3) { dens = 0.35; rough = 1.3; }   // 火星
    else if (style == 4) { dens = 0.0; rough = 0.6; }    // イオ: 火山活動でクレーターが無い
    else if (style == 5) { dens = 0.06; rough = 0.35; }  // エウロパ: 若い氷の表面
    else if (style == 6) { dens = 0.4; }
    else if (style == 7) { dens = 0.85; }                // カリスト: クレーターだらけ
    else if (style == 10) { dens = 0.3; }
    else if (style == 12) { dens = 0.12; rough = 0.7; }
    else if (style == 24) { dens = 0.02; rough = 0.8; }  // 金星: 若い溶岩平原でクレーターがほとんど無い
    else if (style == 25) { dens = 0.02; rough = 0.5; }  // タイタン: 雨と風で削られ、クレーターがほとんど無い
    if (style == 10) {   // 冥王星のハート（スプートニク平原）は平らでクレーターが無い
        vec3 h0 = normalize(vec3(0.82, 0.30, 0.48)), h1 = normalize(vec3(0.70, 0.12, 0.70));
        float edge = fbm0(p, 9.0, 4, 0.5, o + 21.0) * 0.012;
        heart = max(smoothstep(0.955, 0.965, dot(p, h0) + edge), smoothstep(0.935, 0.945, dot(p, h1) + edge));
        rough *= 1.0 - 0.85 * heart;
    }
}
float rockyBand(vec3 p, int style, vec3 o, float sp, float fLo) {
    float rough, dens, mare, heart;
    rockyParams(p, style, o, rough, dens, mare, heart);
    float T = fbmBand(p, 3.0, 26, 0.48, o, sp, fLo) * (0.022 * rough);
    return T + (dens > 0.0 ? cratersBand(p, dens * (1.0 - heart), 5.0, o * 0.37, sp, fLo, 0.0) : 0.0);
}
// 月の海（暗い所）の割合。c は地表の色
float moonDark(vec3 c) { return 1.0 - smoothstep(0.12, 0.3, dot(pow(c, vec3(1.3)) * 1.25, vec3(0.333))); }
)"

// 地図の緯度（頂点・フラグメントシェーダの両方で、使う所より前に置く）
#define MAPDIR_GLSL R"(
uniform float mapLatK;
// 地図（正距円筒図法）を引く向き: 球のメッシュの点 p（楕円体では y を縮める前）の y に 1 + mapLatK を掛ける（地球の地図は
// 測地緯度、ほかの天体は惑星中心緯度。CPU の MapLatScale）
vec3 mapDir(vec3 p) { return normalize(vec3(p.x, p.y * (1.0 + mapLatK), p.z)); }
// 地図の緯度 rad。asin(y) は極の近くで y のわずかな誤差を大きく広げる（float の丸めだけで南緯 89.9° では 60 m ほど、GPU の
// asin の近似ではさらに大きく、地表の標高を数百 m 離れた所から引いて地形が CPU の高さとずれた）ので、atan で求める
float mapLat(vec3 p) { vec3 m = mapDir(p); return atan(m.y, length(m.xz)); }
)"

// 細かい標高（地球 1 分角・月 16 ピクセル/度・火星 32 ピクセル/度）。CPU がカメラの真下を中心に展開した窓（texture4。bodies.h の DetailMap と
// 同じ計算）
#define DETAIL_GLSL R"(
uniform sampler2D texture4;
uniform vec4 detA;   // xy: 窓の左上（全球の 1 分角の画素）, z: 窓の一辺の画素数, w: 縁でなじませる幅（画素）
uniform vec4 detB;   // xy: 全球の画素数, z: 窓の 1 画素の経度方向の全球の画素数（0 は窓なし。1 より大きい極の窓は経度 360° を覆う）,
                     // w: 値の形式（1 地球の高さコード, 2 上位・下位バイト 0.5 m 単位で −10000 m から）
const float EARTH_RM = 6378137.0;
// 窓の中の位置 l（画素）と重み（窓の外は 0、縁から detA.w 画素で 1）。uv は全球の画像の座標
float detWeight(vec2 uv, out vec2 l) {
    l = vec2(0.0);
    if (detB.z < 0.5) return 0.0;
    l = vec2((uv.x * detB.x - detA.x) / detB.z - 0.5, uv.y * detB.y - 0.5 - detA.y);
    if (detB.z > 1.0) l.x -= detA.z * floor(l.x / detA.z);
    else l.x -= detB.x * floor(l.x / detB.x + 0.5);
    vec2 e = min(l, detA.z - 1.0 - l);
    if (detB.z > 1.0) e.x = 1e30;
    // 極に届く窓は、極の側の縁ではなじませない（全球のデータの端）
    e.y = min(detA.y > 0.5 ? l.y : 1e30, detA.y + detA.z < detB.y - 0.5 ? detA.z - 1.0 - l.y : 1e30);
    return clamp(min(e.x, e.y) / detA.w, 0.0, 1.0);
}
// 窓の画像の値 → m（地球は陸 128..255 = 0..8900 m、海は海面）
float detDecode(vec4 t) {
    if (detB.w > 1.5) return (t.r * 255.0 * 256.0 + t.a * 255.0) * 0.5 - 10000.0;
    float v = t.r * 255.0, s = (v - 128.0) / 127.0;
    return v >= 127.5 ? s * s * 8900.0 : 0.0;
}
// 窓の画素 l の標高 m（4 画素の双線形。CPU と同じ）
float detHeight(vec2 l) {
    ivec2 i = ivec2(floor(l)), n = ivec2(int(detA.z) - 1);
    vec2 f = l - floor(l);
    ivec2 a = clamp(i, ivec2(0), n), b = clamp(i + 1, ivec2(0), n);
    if (detB.z > 1.0) { a.x = (i.x % (n.x + 1) + n.x + 1) % (n.x + 1); b.x = (a.x + 1) % (n.x + 1); }   // 極の窓は経度方向に一周する
    float h00 = detDecode(texelFetch(texture4, a, 0)), h10 = detDecode(texelFetch(texture4, ivec2(b.x, a.y), 0));
    float h01 = detDecode(texelFetch(texture4, ivec2(a.x, b.y), 0)), h11 = detDecode(texelFetch(texture4, b, 0));
    return mix(mix(h00, h10, f.x), mix(h01, h11, f.x), f.y);
}
// 窓の画素 l の標高の傾き（tan。両隣の画素の差。CPU の DetailMap::Slope と同じ）。lat: 緯度 rad、R: 半径 m
float detSlope(vec2 l, float lat, float R) {
    float dy = 3.1415927 * R / detB.y, dx = 6.2831853 * R * detB.z / detB.x * max(cos(lat), 0.05);
    float gx = (detHeight(l + vec2(1.0, 0.0)) - detHeight(l - vec2(1.0, 0.0))) / (2.0 * dx);
    float gy = (detHeight(l + vec2(0.0, 1.0)) - detHeight(l - vec2(0.0, 1.0))) / (2.0 * dy);
    return length(vec2(gx, gy));
}
// 地域だけのもっと細かい標高（火星のオリンポス山など。texture5。bodies.h の DetailMap の boxes と同じ計算）。細かい標高の窓の
// 中にあり、その上に重ねる。値の形式は 0.5 m 単位で −10000 m から
uniform sampler2D texture5;
uniform vec4 detC;   // xy: 窓の左上（全球の画素）, z: 窓の一辺の画素数, w: 縁でなじませる幅（画素）
uniform vec4 detD;   // xy: 全球の画素数, z: 1 で窓あり
uniform vec4 detE;   // 地域の長方形（全球の画素）: xy 左上, zw 右下
// 窓の中の位置 l（画素）と重み（窓と地域の外は 0、縁から detC.w 画素で 1）
float det2Weight(vec2 uv, out vec2 l) {
    l = vec2(0.0);
    if (detD.z < 0.5) return 0.0;
    vec2 g = uv * detD.xy - 0.5;
    l = g - detC.xy;
    l.x -= detD.x * floor(l.x / detD.x + 0.5);
    vec2 b = g - detE.xy;
    b.x -= detD.x * floor(b.x / detD.x + 0.5);
    vec2 e = min(min(l, detC.z - 1.0 - l), min(b, detE.zw - detE.xy - 1.0 - b));
    return clamp(min(e.x, e.y) / detC.w, 0.0, 1.0);
}
float det2Decode(vec4 t) { return (t.r * 255.0 * 256.0 + t.a * 255.0) * 0.5 - 10000.0; }
float det2Height(vec2 l) {
    ivec2 i = ivec2(floor(l)), n = ivec2(int(detC.z) - 1);
    vec2 f = l - floor(l);
    ivec2 a = clamp(i, ivec2(0), n), b = clamp(i + 1, ivec2(0), n);
    float h00 = det2Decode(texelFetch(texture5, a, 0)), h10 = det2Decode(texelFetch(texture5, ivec2(b.x, a.y), 0));
    float h01 = det2Decode(texelFetch(texture5, ivec2(a.x, b.y), 0)), h11 = det2Decode(texelFetch(texture5, b, 0));
    return mix(mix(h00, h10, f.x), mix(h01, h11, f.x), f.y);
}
float det2Slope(vec2 l, float lat, float R) {
    float dy = 3.1415927 * R / detD.y, dx = 6.2831853 * R / detD.x * max(cos(lat), 0.05);
    float gx = (det2Height(l + vec2(1.0, 0.0)) - det2Height(l - vec2(1.0, 0.0))) / (2.0 * dx);
    float gy = (det2Height(l + vec2(0.0, 1.0)) - det2Height(l - vec2(0.0, 1.0))) / (2.0 * dy);
    return length(vec2(gx, gy));
}
// 標高 h（m）に、地域だけのもっと細かい標高を重みで混ぜる。s: 間隔（単位球の長さ。それに合わせた縮小画像から引く）
float det2Mix(vec2 uv, float s, float h, out float w2, out vec2 l2) {
    w2 = det2Weight(uv, l2);
    if (w2 <= 0.0) return h;
    float lod = log2(max(s * detD.y / 3.1415927, 1.0));
    return mix(h, lod > 0.0 ? det2Decode(textureLod(texture5, (l2 + 0.5) / detC.z, lod)) : det2Height(l2), w2);
}
// 月と火星の極の細かい標高（texture6。極中心の平射図法、月は緯度 85° より極側で 1 画素 80 m、火星は 80° より極側で 460 m。
// bodies.h の PolarMap と同じ計算）。球のメッシュの点 o の画素 l と重み（範囲の外は 0、縁から detF.w 画素で 1）
uniform sampler2D texture6;
uniform vec4 detF;   // x: 一辺の画素数, y: 1 画素の大きさ（単位球の長さ）, z: 極（1 北, −1 南, 0 は使わない）, w: 縁でなじませる幅（画素）
float polarWeight(vec3 o, out vec2 l) {
    l = vec2(0.0);
    vec3 m = mapDir(o);
    if (detF.z == 0.0 || m.y * detF.z < 0.5) return 0.0;
    float k = 2.0 / (1.0 + m.y * detF.z) / detF.y, c = (detF.x - 1.0) * 0.5;
    l = vec2(c - m.z * k, c + detF.z * m.x * k);
    vec2 e = min(l, detF.x - 1.0 - l);
    return clamp(min(e.x, e.y) / detF.w, 0.0, 1.0);
}
float polarDecode(vec4 t) { return (t.r * 255.0 * 256.0 + t.a * 255.0) * 0.5 - 10000.0; }
// 画素 l の標高 m。lod が 0 より大きければ縮小画像から（間隔に合わせて）、そうでなければ 4 画素の双線形（CPU と同じ）
float polarHeight(vec2 l, float lod) {
    if (lod > 0.0) return polarDecode(textureLod(texture6, (l + 0.5) / detF.x, lod));
    ivec2 i = ivec2(floor(l)), n = ivec2(int(detF.x) - 1);
    vec2 f = l - floor(l);
    ivec2 a = clamp(i, ivec2(0), n), b = clamp(i + 1, ivec2(0), n);
    float h00 = polarDecode(texelFetch(texture6, a, 0)), h10 = polarDecode(texelFetch(texture6, ivec2(b.x, a.y), 0));
    float h01 = polarDecode(texelFetch(texture6, ivec2(a.x, b.y), 0)), h11 = polarDecode(texelFetch(texture6, b, 0));
    return mix(mix(h00, h10, f.x), mix(h01, h11, f.x), f.y);
}
// 1 分角より細かい山肌（手続き。地形の格子の高さと陰影の両方に使う）。x: 高さ（単位球の長さ）, yzw: 勾配。
// 振幅は標高の傾き s（tan）で決め、急な山ほど険しく、平野は穏やかにする。h: 標高 m（海面の近くでは 0 へ）。
// sp: 頂点・画素の間隔（単位球の長さ）。それより細かいオクターブは省く。fLo: 標高データにある周波数（地域だけのもっと
// 細かい標高の中では、それより粗いオクターブは実際の地形と重なるので省く。bandW）
vec4 earthBumps(vec3 p, float s, float h, float sp, float fLo, int oct, vec3 o) {
    float a = (0.003 + 0.6 * min(s, 1.0)) / 3200.0 * clamp(h / 50.0, 0.0, 1.0), f = 3200.0;
    vec4 r = vec4(0.0);
    for (int i = 0; i < oct; i++) {
        if (f * sp >= 0.5 || a <= 0.0) break;
        float w = bandW(f, sp, fLo);
        if (w > 0.0) {
            vec4 n = noised(p * f + o + float(i) * 7.13);
            r += a * w * vec4(n.x * 2.0 - 1.0, n.yzw * 2.0 * f);
        }
        a *= 0.5; f *= 2.03;
    }
    return r;
}
)"

// 火星の極冠の季節の霜（marsfrost.h）。q: 地点の緯度 rad・経度 rad、wob: 縁の乱れ（度）
#define MARS_FROST_GLSL R"(
uniform vec4 frost[2];    // 北・南: xy 中心の極からのずれ（経度 0°・東経 90° の向き、度）, z 縁までの余緯度（度）, w 濃さ
float marsFrost(float lat, float lon, float wob, float soft) {
    vec4 f = lat > 0.0 ? frost[0] : frost[1];
    float d = length((90.0 - abs(degrees(lat))) * vec2(cos(lon), sin(lon)) - f.xy) + wob;
    return f.w * (1.0 - smoothstep(f.z - soft, f.z + soft, d));
}
// 南の春に霜が残ったまま暗く見える地域（南緯 75〜85°・東経 50〜210°。霜の上に塵が噴き出す。Titus & Kieffer の TES の観測）
float marsCryptic(float lat, float lon) {
    float d = degrees(lat), e = mod(degrees(lon), 360.0);
    return smoothstep(-87.0, -84.0, d) * (1.0 - smoothstep(-76.0, -73.0, d)) * smoothstep(40.0, 65.0, e) * (1.0 - smoothstep(195.0, 220.0, e))
         * smoothstep(10.0, 14.0, frost[1].z) * (1.0 - smoothstep(32.0, 35.0, frost[1].z)) * step(frost[1].x, 50.0);
}
const vec3 FROST = vec3(0.90, 0.87, 0.84);   // 塵の混じった二酸化炭素の霜の色（画面の値。目安）
)"

// 海氷の密接度: 12 か月の地表の色の画像（4 列 × 3 行）の A から、今の月 month（0 が 1 月の中ごろ）の値。px: 1 画素の大きさ（天体の半径 = 1）
// 極では経度方向の微分が大きく、textureGrad だと隣の月まで混ざるので、段は緯度方向の大きさで決める
#define MONTHLY_ICE_GLSL R"(
float monthlyIce(sampler2D t, vec2 uv, float month, float px) {
    float lod = clamp(log2(px * 162.97), 0.0, 6.0), m = floor(month);   // 1 テクセルは π / 512
    vec2 e = 0.5 * exp2(ceil(lod)) / vec2(1024.0, 512.0), q = clamp(uv, e, 1.0 - e);
    int a = int(m) % 12, b = (a + 1) % 12;
    return mix(textureLod(t, (vec2(float(a % 4), float(a / 4)) + q) / vec2(4.0, 3.0), lod).a,
               textureLod(t, (vec2(float(b % 4), float(b / 4)) + q) / vec2(4.0, 3.0), lod).a, month - m);
}
)"

#define RING_ARC_GLSL R"(// 海王星のアダムズ環の弧（勇気・自由・平等・友愛。弧の並びと長さは目安）。弧のある所で τ を何倍にするか
float adamsArcs(vec2 q, float arc) {
    float a = degrees(mod(atan(q.y, q.x) - arc + 6.2831853, 6.2831853));
    float k = 0.0;
    k += 1.0 - smoothstep(1.0, 2.0, abs(a - 2.0));     // 勇気
    k += 1.0 - smoothstep(2.0, 3.0, abs(a - 11.0));    // 自由
    k += 1.0 - smoothstep(1.0, 2.0, abs(a - 19.0));    // 平等
    k += 1.0 - smoothstep(0.5, 1.5, abs(a - 23.0));
    k += 1.0 - smoothstep(4.0, 6.0, abs(a - 33.0));    // 友愛
    return 1.0 + 30.0 * k;
}
)"

static const char* PLANET_VS = R"(
#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;
uniform mat4 matView;
uniform mat4 matProjection;
uniform float relBeta;   // 光速に近い時の見え方の β（0 なら何もしない）
uniform vec3 relDir;     // 進む向き（カメラからの相対座標）
// 地表近くの地形の格子（terrA.x > 0 の時）: 頂点は (u, φ)。カメラの真下の向き c を中心に、c からの角度 θ の輪
// （輪ごとの θ は terrRing。CPU で決める）を φ の向きに並べ、標高の分だけ持ち上げる。座標は赤道半径を 1 とし、原点は真下の
// 楕円体の上の点（カメラの近くでも桁落ちしないよう、そこからの差を求める）
uniform vec4 terrA;      // x: 1 で格子, y: θa, z: lnK（輪の θ の基本の並び θa (exp(u lnK) − 1)。シェーダでは使わない）,
                         // w: 高さの形式（1 地球の高さコード, 2 上位・下位バイト 0.5 m 単位, 3 上位・下位バイト 1 m 単位）
uniform vec4 terrRing[61];   // 輪 i の θ（4 つずつ詰める）
uniform vec4 terrStep[61];   // 輪 i の 1 周の頂点の間引き（2 の累乗。その数ずつの頂点を同じ位置に重ねる）
// 地面に固定した格子（terrA.x が 2 の時）: 面 p = F + u A + v B の上の正方形の格子を、カメラを中心に、段ごとに 2 倍ずつ粗く並べる。
// 頂点は (i, j)（段の中心からの番号）。格子点は地面に固定なので、カメラが動いても山の頂を拾ったり外したりしない
uniform vec4 clipA;      // x: 間隔 g, y: 段の全体を隣の段へ寄せる割合, zw: カメラから見た段の中心（間隔を 1 とする）
uniform vec3 clipP, clipU, clipV;   // カメラの真下の点の p、u と v の向き
uniform vec4 terrB;      // xyz: 真下の向き c（本体の座標系の球面の点）, w: 極半径 / 赤道半径
uniform vec4 terrC;      // xyz: c に垂直な向き, w: 1 m あたりの長さ（1 / 赤道半径 m）
uniform vec4 terrD;      // x, y: 標高の画像の幅と高さ, z: 輪の数, w: 1 周の頂点の数
uniform vec4 terrE;      // データより細かい手続きの起伏: x 半径 m, y 全球の標高の周波数, z 種類（0 なし, 1 月, 2 地図のある天体）,
                         // w 細かい標高（窓）の周波数
uniform sampler2D texture0;  // 月: 地表の色（海はクレーターが少ない）
uniform sampler2D texture1;
uniform sampler2D texture2;  // 地図のある天体: 撮影された範囲（R）と液体の湖・海（A）
uniform vec4 params;     // z: 天体ごとのシード（フラグメントシェーダと同じ）
uniform vec4 mapInfo;    // y: 地図の種類（2 模様だけ）
uniform vec4 mapInfo2;   // x: 撮影されていない所の表面模様の種類, z: 1 なら撮影範囲の画像のアルファが液体
out vec3 fragObj;
out vec3 fragNormal;
out vec3 fragWorld;
out float fragAlt;   // 地形の高さ km（金星のもやの計算に使う。地形でなければ 0）。火星では季節の霜の量
out vec3 fragDc;     // 地形の格子の中心（真下の点）から見た点の位置（単位球）。地形でなければ 0
out float fragShade; // 地形の影: 日なたの割合（地形の格子の頂点で求めて補間する。地形でなければ 1）
uniform vec3 lightDirObj;  // 本体（自転込み）の座標系での太陽方向
uniform float sunAng;      // 太陽の視半径 rad
)" MAPDIR_GLSL R"(
float terrDecode(vec4 t) {
    if (terrA.w < 1.5) {   // 陸 128..255 = 0..8900 m（平方根で詰めてある）。海は海面（0）
        float v = t.r * 255.0, s = (v - 128.0) / 127.0;
        return v >= 127.5 ? s * s * 8900.0 : 0.0;
    }
    float v = t.r * 255.0 * 256.0 + t.a * 255.0;
    return terrA.w > 2.5 ? v - 32768.0 : v * 0.5 - 10000.0;
}
// 標高 m。頂点の間隔が画素より細かい所は CPU 側と同じく 4 画素の値から双線形に補間し、粗い所は縮小した画像を使う
float terrHeight(vec3 d, float lod) {
    float lat = mapLat(d), lon = atan(-d.z, d.x);
    vec2 uv = vec2(lon / 6.2831853 + 0.5, 0.5 - lat / 3.1415927);
    if (lod > 0.0) return terrDecode(textureLod(texture1, uv, lod));
    vec2 xy = uv * terrD.xy - 0.5, f = fract(xy);
    ivec2 i0 = ivec2(floor(xy)), wh = ivec2(terrD.xy);
    int x0 = i0.x < 0 ? i0.x + wh.x : (i0.x >= wh.x ? i0.x - wh.x : i0.x), x1 = x0 + 1 >= wh.x ? 0 : x0 + 1;
    int y0 = clamp(i0.y, 0, wh.y - 1), y1 = clamp(i0.y + 1, 0, wh.y - 1);
    float h00 = terrDecode(texelFetch(texture1, ivec2(x0, y0), 0)), h10 = terrDecode(texelFetch(texture1, ivec2(x1, y0), 0));
    float h01 = terrDecode(texelFetch(texture1, ivec2(x0, y1), 0)), h11 = terrDecode(texelFetch(texture1, ivec2(x1, y1), 0));
    return mix(mix(h00, h10, f.x), mix(h01, h11, f.x), f.y);
}
)" NOISE_GLSL BUMPS_GLSL DETAIL_GLSL MARS_FROST_GLSL R"(
// 火星の崖（頂点ごとに bodyHeight で決める）: 崖の割合（cliffWall。急な斜面ではクレーターが崩れて残らない）と尾根と溝の振幅（cliffRidgeA）
float g_cliff = 0.0, g_wall = 0.0;
float g_craterK = 1.0;   // 地図のある天体のクレーターの多さに掛ける値（mapCraterK。頂点ごとに bodyHeight で決める）
// データより細かい手続きの起伏（単位球の長さ。地球は山肌の振幅を掛ける前の値）を、点 q で、L より細かいものを省いて求める
float bumpAt(vec3 q, float L, float fLo, vec3 o) {
    if (terrA.w < 1.5) {   // 地球の山肌（earthBumps の値を振幅で割ったもの）
        float r = 0.0, a = 1.0, f = 3200.0;
        for (int i = 0; i < 7; i++) {
            if (f * L >= 0.5) break;
            float w = bandW(f, L, fLo);
            if (w > 0.0) r += a * w * (vnoise(q * f + o + float(i) * 7.13) * 2.0 - 1.0);
            a *= 0.5; f *= 2.03;
        }
        return r;
    }
    vec3 n = mapDir(q);
    vec2 uv = vec2(atan(-n.z, n.x) / 6.2831853 + 0.5, 0.5 - atan(n.y, length(n.xz)) / 3.1415927);
    float h;
    if (terrE.z < 1.5) {   // 月: 海（暗い所）はクレーターが少なく平ら
        float dark = moonDark(textureLod(texture0, uv, 0.0).rgb);
        h = cratersBand(q, mix(0.55, 0.2, dark), 260.0, o * 0.37, L, fLo, 0.0) +
            fbmBand(q, 600.0, 20, 0.48, o, L, fLo) * (mix(0.004, 0.0015, dark) / 260.0);
    } else {               // 地図のある天体: 撮影された所は細かいクレーターと山肌、撮影されていない所は手続きの表面
        vec4 m = textureLod(texture2, uv, 0.0);
        float fine = 0.0, ph = 0.0;
        int st = MAP_STYLE;
        if (m.r > 0.0) fine = cratersBand(q, 0.35 * g_craterK, 260.0, o * 0.37, L, fLo, craterWorn(st)) * (1.0 - g_cliff) +
                              fbmBand(q, 600.0, 20, 0.48, o, L, fLo) * (0.003 / 260.0) +
                              (g_wall > 0.0 ? g_wall * ridgeBand(q, 1200.0, 7, 0.5, o + 43.0, L, fLo) : 0.0);
        if (m.r < 1.0 || mapInfo.y > 1.5) ph = rockyBand(q, MAP_STYLE, o, L, fLo);
        h = mix(ph, fine, m.r);
        if (mapInfo2.z > 0.5) h *= 1.0 - m.a;   // 液体の湖・海は平ら
    }
    return h;
}
// 地形の格子の頂点の手続きの起伏。頂点はカメラと一緒に地表の上を滑るので、頂点の位置で直接求めると細かい起伏を拾ったり
// 外したりして、飛ぶと縁が波打つ。標高の縮小画像と同じく、地表に固定した格子点（間隔は一番細かい Lmin の 2 の累乗倍で、
// 頂点の間隔の LAT_K 倍以上）で求めて補間し、隣の段となめらかにつなぐ。sp: 頂点の間隔、Lmin: 20 m（CPU と同じ）
const float LAT_K = 1.0;
// 格子点（3 次元の格子、間隔 L）の値を 3 重線形に補間する。bumpAt を呼ぶ所は 1 つだけにする（8 点 × 2 段を別々に書くと、
// ブラウザ（Windows の Chrome は WebGL を Direct3D に変換する）でシェーダの変換が終わらず起動しなくなった）
float vertexBumps(vec3 d, float sp, float Lmin, float fLo, vec3 o) {
    float lv = log2(max(LAT_K * sp / Lmin, 1.0)), n = floor(lv), t = lv - n;
    int levels = t < 0.001 ? 1 : 2;
    float r = 0.0;
    for (int k = 0; k < 16; k++) {
        int lvl = k >> 3;
        if (lvl >= levels) break;
        float L = Lmin * exp2(n + float(lvl));
        vec3 g = d / L, i = floor(g), f = g - i;
        vec3 c = vec3(float(k & 1), float((k >> 1) & 1), float((k >> 2) & 1));
        vec3 w3 = mix(1.0 - f, f, c);
        float w = w3.x * w3.y * w3.z * (lvl == 0 ? 1.0 - (levels == 2 ? t : 0.0) : t);
        r += w * bumpAt((i + c) * L, L, fLo, o);
    }
    return r;
}
// 地球: カメラの周り（1 分角の窓の中）は細かい標高と、それより細かい山肌を足した高さ m。sp は頂点の間隔、hm は全球の標高
float earthDetailHeight(vec3 d, float sp, float hm) {
    float lat = mapLat(d), lon = atan(-d.z, d.x);
    vec2 l;
    float w = detWeight(vec2(lon / 6.2831853 + 0.5, 0.5 - lat / 3.1415927), l);
    if (w <= 0.0) return hm;
    float lod = log2(max(sp * detB.y / 3.1415927, 1.0));
    float hd = lod > 0.0 ? detDecode(textureLod(texture4, (l + 0.5) / detA.z, lod)) : detHeight(l), w2;
    vec2 l2;
    float hb = det2Mix(vec2(lon / 6.2831853 + 0.5, 0.5 - lat / 3.1415927), sp, mix(hm, hd, w), w2, l2);
    if (3200.0 * LAT_K * sp >= 0.5) return hb;   // 山肌の一番粗いオクターブも格子点の間隔より細かい
    vec3 o = vec3(params.z, params.z * 1.37, params.z * 0.71);
    float sl = mix(detSlope(l, lat, EARTH_RM), w2 > 0.0 ? det2Slope(l2, lat, EARTH_RM) : 0.0, w2);
    float a = (0.003 + 0.6 * min(sl, 1.0)) / 3200.0 * clamp(hb / 50.0, 0.0, 1.0);   // earthBumps の振幅
    float fLo = mix(detB.y, detD.y, w2) / 6.2831853;
    return max(0.0, hb + a * vertexBumps(d, sp, 20.0 / EARTH_RM, fLo, o) * EARTH_RM * w);
}
// 地球以外: カメラの周り（月・火星の窓の中）は細かい標高。データより細かい手続きの起伏（クレーター・山肌）を足した高さ m
float bodyHeight(vec3 d, float sp, float hm) {
    float lat = mapLat(d), lon = atan(-d.z, d.x);
    vec2 uv = vec2(lon / 6.2831853 + 0.5, 0.5 - lat / 3.1415927), l;
    float w = detWeight(uv, l), w2 = 0.0;
    vec2 l2 = vec2(0.0);
    if (w > 0.0) {
        float lod = log2(max(sp * detB.y / 3.1415927, 1.0));
        hm = mix(hm, lod > 0.0 ? detDecode(textureLod(texture4, (l + 0.5) / detA.z, lod)) : detHeight(l), w);
        hm = det2Mix(uv, sp, hm, w2, l2);
    }
    vec2 lq;
    float wq = polarWeight(d, lq);   // 極
    if (wq > 0.0) hm = mix(hm, polarHeight(lq, log2(max(sp / detF.y, 1.0))), wq);
    if (terrE.z < 0.5) return hm;
    vec3 o = vec3(params.z, params.z * 1.37, params.z * 0.71);
    g_cliff = 0.0; g_wall = 0.0;
    g_craterK = terrE.z > 1.5 ? mapCraterK(MAP_STYLE, d, o) : 1.0;
    if (w > 0.0 && MAP_STYLE == 3) {   // 火星の崖: 地層の段と尾根・溝（細かい標高の窓の中だけ）
        float s = mix(detSlope(l, lat, terrE.x), w2 > 0.0 ? det2Slope(l2, lat, terrE.x) : 0.0, w2);
        float k = strataK(s, sp * terrE.x) * w, t = strataT(hm, d, o), dd;
        if (k > 0.0) hm += k * STRATA_M * (strataStep(t, dd) - t);
        g_cliff = cliffWall(s) * w; g_wall = cliffRidgeA(s) * w;
    }
    float fLo = mix(mix(terrE.y, terrE.w, w), detD.y / 6.2831853, w2);
    // 極の標高が無い時は detF.y が 0。0 で割った値は重み 0 で混ぜても NaN になり、起伏が抜けて CPU の高さとずれる
    if (wq > 0.0) fLo = mix(fLo, 0.5 / detF.y, wq);
    return hm + vertexBumps(d, sp, 20.0 / terrE.x, fLo, o) * terrE.x;
}
// 地形の影に使う標高 m: 全球の標高と細かい標高の窓だけ（手続きの起伏は入れない。bumpAt を呼ぶ所を増やさないためでもある）。
// s: 調べる間隔（単位球の長さ）。それに合わせて縮小した画像から引く
float dataHeight(vec3 d, float s) {
    float h = terrHeight(d, log2(max(s * terrD.y / 3.1415927, 1.0)));
    float lat = mapLat(d), lon = atan(-d.z, d.x);
    vec2 l;
    vec2 uv = vec2(lon / 6.2831853 + 0.5, 0.5 - lat / 3.1415927), l2;
    float w = detWeight(uv, l), w2;
    if (w > 0.0) {
        float lod = log2(max(s * detB.y / 3.1415927, 1.0));
        h = det2Mix(uv, s, mix(h, lod > 0.0 ? detDecode(textureLod(texture4, (l + 0.5) / detA.z, lod)) : detHeight(l), w), w2, l2);
    }
    vec2 lq;
    float wq = polarWeight(d, lq);   // 極
    if (wq > 0.0) h = mix(h, polarHeight(lq, log2(max(s / detF.y, 1.0))), wq);
    return h;
}
// 地形の影（太陽高度 20° より低い時）: 頂点から太陽の方向へ地面に沿って 16 歩たどり（歩幅は頂点の間隔か標高の 1 画素から
// 広げ、最大で 150 km か高さ 8 km の山の影の長さまで）、太陽へ向かう光線より高い所があれば影にする。光線の高さは球面が
// 下がる分も入れ、影の縁は太陽の視半径と標高の 1 画素分の高さの不確かさでぼかす。高さは実際の値（陰影の起伏の強調は入れない）。
// 画素ごとに求めると描画が 2 倍ほど重くなったので頂点で求める。d: 頂点の向き（単位球）、sp: 頂点の間隔。戻り値は日なたの割合
float vertexShadow(vec3 d, float sp) {
    vec3 Lo = normalize(lightDirObj);
    float se = dot(d, Lo);
    if (se > 0.34 || se < -0.03) return 1.0;
    vec3 sh = Lo - d * se;
    float ce = length(sh);
    if (ce < 1e-4) return 1.0;
    sh /= ce;
    float te = se / ce, R = terrE.x;
    float pxm = max(sp, 3.1415927 / max(max(detB.z > 0.5 ? detB.y : 0.0, detD.z > 0.5 ? detD.y : 0.0), terrD.y)) * R;
    float h0 = dataHeight(d, pxm / R);
    float dmax = max(min(150000.0, 8000.0 / max(te, 0.01)), pxm * 2.0), q = pow(dmax / pxm, 1.0 / 15.0), dist = pxm, lit = 1.0;
    for (int k = 0; k < 16; k++) {
        float a = dist / R;
        vec3 dk = d * cos(a) + sh * sin(a);
        float hr = h0 + dist * te + dist * dist / (2.0 * R);
        lit = min(lit, clamp(0.5 + (hr - dataHeight(dk, dist * (1.0 - 1.0 / q) / R)) / (dist * 2.0 * sunAng + 0.15 * pxm), 0.0, 1.0));
        if (lit <= 0.0) break;
        dist *= q;
    }
    return lit;
}

// 火星の季節の霜の量。縁は数百 km〜数十 km の凹凸で乱す（乱れ方は手続き）。フラグメントシェーダで求めると、大きな
// シェーダがレジスタの上限を超え、霜の無い所まで火星全体が 3 割ほど重くなった（Intel の内蔵 GPU）ので、頂点で求めて補間する
float vertexFrost(vec3 d) {
    float lat = mapLat(d);
    if (abs(lat) < 0.75) return 0.0;
    float lon = atan(-d.z, d.x);
    if (marsFrost(lat, lon, -2.6, 0.6) <= 0.0) return 0.0;
    float n = 0.0, a = 1.3, f = 14.0;
    for (int i = 0; i < 6; i++) { n += a * (vnoise(d * f + 91.0) * 2.0 - 1.0); a *= 0.6; f *= 2.03; }
    return marsFrost(lat, lon, n, 0.6) * (1.0 - 0.6 * marsCryptic(lat, lon) * smoothstep(-0.5, 0.6, n));
}
void main() {
    vec3 pos = vertexPosition, nrm = vertexNormal;
    fragObj = vertexPosition;
    fragAlt = 0.0;
    fragShade = 1.0;
    fragDc = vec3(0.0);
    if (terrA.x > 0.5) {
        vec3 c = terrB.xyz, d, dc;
        float sp;
        if (terrA.x > 1.5) {
            // 段の外の縁に近い頂点は、隣の（2 倍粗い）段の格子点へ少しずつ寄せる（縁では粗い段と同じ形になり、すき間が出ない）
            vec2 ij = vertexPosition.xy, a = abs(ij + clipA.zw);
            float m = max(clipA.y, clamp((max(a.x, a.y) - terrD.z * 0.32) / (terrD.z * 0.18 - 3.0), 0.0, 1.0));
            ij -= fract(ij * 0.5) * 2.0 * m;
            vec2 q2 = (ij + clipA.zw) * clipA.x;
            vec3 q = q2.x * clipU + q2.y * clipV, p = clipP + q;
            float l0 = length(clipP), l1 = length(p);
            d = p / l1;
            dc = q / l1 - clipP * (dot(2.0 * clipP + q, q) / ((l0 + l1) * l0 * l1));   // d − c を桁落ちなしで
            sp = clipA.x * (1.0 + m) / l1;
        } else {
        int ri = int(vertexPosition.x * terrD.z + 0.5);
        int si = int(vertexPosition.y / 6.2831853 * terrD.w + 0.5), stp = int(terrStep[ri >> 2][ri & 3] + 0.5);
        float th = terrRing[ri >> 2][ri & 3], ph = float(si / stp * stp) * 6.2831853 / terrD.w;
        vec3 e1 = terrC.xyz, e2 = cross(e1, c);
        vec3 t = cos(ph) * e1 + sin(ph) * e2;
        float st = sin(th), s2 = sin(0.5 * th), cm1 = -2.0 * s2 * s2;   // cos θ − 1
        d = c * (1.0 + cm1) + t * st;
        dc = c * cm1 + t * st;
        // 頂点の間隔（間引いた後の、隣の輪との間と 1 周の向きの大きい方）が標高の 1 画素の何倍か。間隔より細かい起伏まで
        // 引くと、カメラが動いて頂点が地表の上を滑る時に遠くの起伏が波打つので、間隔に合わせて縮小した画像から引く
        int rp = max(ri - 1, 0), rn = min(ri + 1, int(terrD.z + 0.5));
        float dth = max(terrRing[rn >> 2][rn & 3] - th, th - terrRing[rp >> 2][rp & 3]);
        sp = max(dth, st * 6.2831853 * float(stp) / terrD.w);
        }
        float lod = log2(max(sp * terrD.y / 3.1415927, 1.0));
        vec3 E = vec3(1.0, terrB.w, 1.0);
        float hm = terrHeight(d, lod);
        hm = terrA.w < 1.5 ? earthDetailHeight(d, sp, hm) : bodyHeight(d, sp, hm);
        float h = hm * terrC.w;
        fragAlt = hm * 0.001;
        pos = E * dc + normalize(E * d) * h;
        nrm = vec3(d.x, d.y / terrB.w, d.z);
        fragObj = d;
        fragDc = dc;
        fragShade = vertexShadow(d, sp);
    }
    if (mapInfo.w > 0.0 && int(mapInfo2.x + 0.5) == 3) fragAlt = vertexFrost(normalize(fragObj));
    fragWorld = vec3(matModel * vec4(pos, 1.0));
    fragNormal = normalize(vec3(matNormal * vec4(nrm, 0.0)));
    if (relBeta <= 0.0) {
        gl_Position = mvp * vec4(pos, 1.0);
        return;
    }
    // 光行差: カメラから見た頂点の向きを、距離はそのままで進む向きへ寄せる（cos θ′ = (cos θ + β) / (1 + β cos θ)）。
    // 陰影は元の位置（fragWorld）で計算する
    vec3 w = fragWorld;
    float L = length(w);
    vec3 d = w / max(L, 1e-30);
    float ct = dot(d, relDir), ct2 = (ct + relBeta) / (1.0 + relBeta * ct);
    vec3 perp = d - relDir * ct;
    float pl = length(perp);
    if (pl > 1e-7) d = relDir * ct2 + perp * (sqrt(max(0.0, 1.0 - ct2 * ct2)) / pl);
    gl_Position = matProjection * matView * vec4(d * L, 1.0);
}
)";

// 大気の中から見た空の色（地球・火星。惑星のシェーダの地面のかすみ・大気の外の天体と SKY_FS で同じ式）
#define AIR_SKY_GLSL R"(
// 薄明の空の明るさ（0〜1。散乱の強さに掛ける）: 目は明るさの比で感じるので、天頂の空の明るさ（太陽高度ごとの目安。
// 日の入り 約 500 cd/m²、市民薄明の終わり 約 3、航海薄明の終わり 約 0.01、天文薄明の終わり 約 0.0003。render3d.h の
// TwilightLogLum と同じ）の対数で決める。太陽が地平線より上は今までどおり。vis: 見えている太陽の割合（日食で欠けると減る。
// 明るさは同じく対数で弱める。半分欠けてもほとんど変わらず、皆既では太陽高度 −9° の薄明ほど（皆既の空の明るさは昼の
// 1 万〜10 万分の 1 ほど）
float twilightLight(float sunEl, float vis) {
    const float H[8] = float[8](-18.0, -15.0, -12.0, -9.0, -6.0, -3.0, 0.0, 10.0);
    const float L[8] = float[8](-3.5, -3.0, -2.0, -0.8, 0.5, 1.6, 2.7, 3.6);
    float h = degrees(asin(clamp(sunEl, -1.0, 1.0))), logL = L[0];
    if (h >= H[7]) logL = L[7];
    else if (h > H[0])
        for (int i = 0; i < 7; i++)
            if (h <= H[i + 1]) {
                logL = mix(L[i], L[i + 1], (h - H[i]) / (H[i + 1] - H[i]));
                break;
            }
    logL += log(max(vis, 1e-5)) / log(10.0);
    return max(smoothstep(-0.17, 0.03, sunEl) * vis, clamp((logL + 3.5) / 7.1, 0.0, 1.0));
}
// 火星の塵（dust 1）: 塵の粒は光の波長より大きく、日光を色によらずほぼ同じだけ遮るので、地平線近くの太陽の光も赤くならない
// （レイリー散乱の色で弱めない）。青い光は他の色より太陽の方向の近くに散らされるので、太陽のまわりが青白く光り、太陽が低い
// ほど目立つ（キュリオシティが撮った日の入り）。日が沈んだ後は、太陽の真上の地平線のあたりに青い光が残る。上空の塵が夜の側まで
// 光を散らすので、薄明は地球より長い（NASA: 日の入り後も最大 2 時間ほど。太陽高度を 0.6 倍して地球の薄明の明るさを使う
// 目安で、天文薄明の終わりは太陽高度 約 −30°）。青い光の広がりと強さは写真に合わせた目安
const float DUST_TWILIGHT = 0.6;
const float AUR_A = 4.0, AUR_W = 0.3, DUST_EXT = 0.15;   // 青い光の強さと広がり（rad）、低い日光を遮る塵
const vec3 AUR_C = vec3(0.1, 0.35, 1.0);                 // 青い光の色
vec3 airSky(vec3 v, vec3 up, vec3 L, float dens, vec3 beta, vec3 mieT, vec3 oz, float vis, float dust) {
    float mu = max(dot(v, up), 0.0), sunEl = dot(L, up), cosT = dot(v, L);
    float storm = max(dust - 1.0, 0.0) * dens;   // 1 を超える分: いつもより多い塵（季節と砂嵐。marsdust.h）
    dust = min(dust, 1.0);
    float airV = dens / (mu + 0.06);
    // 地平線近くの太陽の光は、上空の薄い空気を通って散乱する分が多いので、空気の量に上限を付ける。
    // 高い空の光は上空で散乱したもので、太陽の光が通ってきた空気が少ない（夕方でも天頂は赤くならない）
    // オゾンの層は高い所にあるので、夕方は高い空の光も長い距離を通る（天頂が青紫になる）
    float airS = min(dens / (max(sunEl, 0.0) + 0.06), 7.0) * (1.0 - 0.7 * sqrt(mu));
    float airO = min(1.0 / (max(sunEl, 0.0) + 0.03), 25.0) * min(dens * 4.0, 1.0);
    // 火星: 太陽が低いと日光が通る塵が増え（天頂方向の空気 1 つ分より多い分）、空が暗くなる
    vec3 sunCol = exp(-mix(beta, vec3(dot(beta, vec3(1.0 / 3.0))), dust) * airS - DUST_EXT * dust * max(airS - 1.0, 0.0) - oz * airO);
    // 散らす向き: 空気（レイリー散乱）は前後に同じ。火星の塵は前へ多く散らすので、太陽が低い時は太陽と反対側の空が暗い
    float low = 1.0 - smoothstep(0.0, 0.3, max(sunEl, 0.0));
    vec3 ray = sunCol * (1.0 - exp(-beta * airV)) * 0.75 * (1.0 + cosT * cosT) * mix(1.0, 0.6 + 0.4 * cosT, dust * low);
    float g = max(cosT, 0.0);
    vec3 mie = sunCol * mieT * (0.12 * pow(g, 6.0) + 0.5 * pow(g, 60.0)) * (1.0 - exp(-0.3 * airV));
    if (dust > 0.0) {   // 太陽のまわりの青い光
        vec3 c = normalize(L - up * min(sunEl, 0.0));   // 日の入り後は太陽の真上の地平線
        float th = acos(clamp(dot(v, c), -1.0, 1.0)), w = AUR_W + 0.6 * max(-sunEl, 0.0);
        float lowA = 1.0 - smoothstep(0.0, 0.5, sunEl);   // 太陽高度 30° より上では目立たない
        mie += sunCol * AUR_C * AUR_A * lowA * exp(-th * th / (w * w)) * (1.0 - exp(-0.5 * airV)) * dust;
    }
    if (storm > 0.0) {
        // 塵が濃いと日光は何度も散らされ、空全体が塵の色で光る。塵は青を吸収するので、濃いほど暗く赤い（2 流近似の透過の
        // 目安。目の慣れの分だけ弱めてある）。太陽とまわりの光は隠れる
        vec3 deep = vec3(0.35, 0.243, 0.155) * exp(-storm * vec3(0.05, 0.10, 0.19)) / sqrt(1.0 + 0.17 * storm);
        deep *= (0.3 + 0.7 * smoothstep(-0.05, 0.6, sunEl)) * (0.75 + 0.25 * mu + 0.5 * pow(g, 4.0) * exp(-0.35 * storm));
        float hid = exp(-storm * min(1.0 / (max(sunEl, 0.0) + 0.15), 4.0));
        ray = mix(ray, deep, 1.0 - exp(-storm * 0.5 / (mu + 0.15)));
        mie *= hid;
    }
    float tEl = sunEl < 0.0 ? sunEl * mix(1.0, DUST_TWILIGHT, dust) : sunEl;
    return 1.0 - exp(-(ray * 3.0 + mie) * twilightLight(tEl, vis));   // 明るい所が白く飛ばないように丸める
}
)"

// 地球の立体の雲（clouds.h）の濃さ。雲の多い所は NASA の雲の分布の画像から、形と高さは推定。b: 地球と一緒に回る座標 km
// （楕円体を球に直したもの）、base: 辺りの地面の平均の高さ km、R: 地球の半径 km
#define CLOUD_GLSL R"(
const float CLOUD_LO = 1.1, CLOUD_HI = 2.9, CLOUD_NEAR = 45.0, CLOUD_MID = 66.0, CLOUD_FAR = 90.0;   // 雲底と雲の頂の高さ km、平らな雲へ移る距離 km（MID まで両方が重なる）
// むらの立体の絵（64³ を 8×8 に並べた 1 枚。r,g: 大きな形の隣り合う 2 層, b,a: 細かい形）。x: 大きな形, y: 細かい形
vec2 cloudNoise(sampler2D tex, vec3 q) {
    q = fract(q) * 64.0;
    float z = floor(q.z);
    vec4 t = textureLod(tex, (vec2(mod(z, 8.0), floor(z / 8.0)) * 66.0 + 1.0 + q.xy) / 528.0, 0.0);
    return mix(t.rb, t.ga, q.z - z);
}
float cloudCover(sampler2D map, vec3 b) {
    vec3 u = normalize(b);
    return textureLod(map, vec2(atan(-u.z, u.x) / 6.2831853 + 0.5, 0.5 - asin(u.y) / 3.14159265), 0.0).r;
}
uniform vec4 cloudClear;   // 空を見るために移った地上の場所 km（w 1 で有効）。まわり約 70 km は晴れにする
// 辺りの雲の多さ 0〜0.92（画像の値 cov に、数十 km のむらを足す）
float cloudAmount(sampler2D tex, vec3 b, float cov) {
    // 空を覆う割合が、平らな雲の濃さ（PLANET_FS の smoothstep(0.12, 0.8, cv)）と同じになる量（真下を見て測った覆う割合の逆の式）
    float x = smoothstep(0.12, 0.8, cov) * 2.0 - 1.0, x2 = x * x, big = cloudNoise(tex, b / 41.0).x;
    return smoothstep(0.0, 0.06, cov) * clamp(0.52 + 0.15 * x + 0.2 * x * x2 * x2 + (big - 0.5) * 0.5, 0.0, 0.92) * (cloudClear.w > 0.5 ? smoothstep(70.0, 110.0, distance(b, cloudClear.xyz)) : 1.0);
}
float cloudDens(sampler2D tex, vec3 b, float c, float smoothK, float base, float R) {   // 0〜1。c: cloudAmount、smoothK 1 で細かい形を省く
    float h = (length(b) - R - base - CLOUD_LO) / (CLOUD_HI - CLOUD_LO);
    if (c <= 0.02 || h <= 0.0 || h >= 1.0) return 0.0;
    float top = 0.35 + 0.65 * c, g = smoothstep(0.0, 0.07, h) * (1.0 - smoothstep(top * 0.35, top, h));   // 平らな底と丸い頂
    float d = cloudNoise(tex, b / 7.3).x * g - (1.0 - c);
    if (d <= 0.0) return 0.0;
    d /= c;
    if (smoothK < 1.0) d -= (1.0 - cloudNoise(tex, b / 1.35).y) * 0.55 * (1.0 - smoothK) * (1.0 - d);
    return clamp(d * 1.8, 0.0, 1.0);
}
)"

static const char* PLANET_FS = R"(
#version 330
in vec3 fragObj;
in vec3 fragNormal;
in vec3 fragWorld;
in float fragAlt;
uniform vec3 lightDir;     // ワールド空間（カメラ相対）での太陽方向
uniform vec3 lightDirObj;  // 本体（自転込み）/ 環の座標系での太陽方向
uniform float relBeta;     // 光速に近い時の見え方の β と進む向き（頂点シェーダと同じ。色のドップラー効果に使う）
uniform vec3 relDir;
uniform vec4 earthLit;     // 月の夜側を照らす地球の光（地球照）: xyz 地球の向き, w 強さ（月のほかと、目が暗さに慣れていない時は 0）
uniform float oppB0;       // 衝効果の強さ B0（大気の無い天体は 1、ほかは 0）
uniform vec4 sunInfo;      // 太陽の黒点: x 活動の強さ（負なら既定の模様）, y 黒点の平均の緯度 deg, z 緯度の広がり deg
uniform vec4 scars[20];    // 木星の衝突痕（シューメーカー・レビー第 9 彗星）: xyz 本体座標の向き, w 半径 rad
uniform vec4 scarInfo;     // x 衝突痕の数, y 濃さ
uniform vec4 occ[4];       // 影を落とす天体: xyz 中心（fragWorld と同じ座標）, w 半径（負なら大気あり）
uniform int occN;
uniform float sunAng;      // 太陽の視半径 rad
uniform vec3 color1;
uniform vec3 color2;
uniform vec3 atmColor;
uniform vec4 params;       // x: 種別（4 環, 5 上空のもや）, y: 縞の数 / 環の基準半径km, z: シード, w: 大気の強さ
uniform vec4 ringInfo;     // 環: x 不透明度の表の内側 km, y 表の幅 km, z 海王星のアダムズ環の弧の位置 rad（無ければ -1）,
                           //     w 1 なら画素より細い環を濃くする（天王星・海王星）
uniform vec4 detail;       // x: 表面模様の種類, y: 1 画素の大きさの係数, z: 時刻（日）, w: 雲の濃さ
uniform mat4 matNormal;
uniform sampler2D texture0;  // 地球・月: 地表の色 (Blue Marble / LROC)
uniform sampler2D texture1;  // 地球: R 標高・水深, G 夜景, B 海陸マスク, A 海氷 / 月・火星: R 標高上位, A 下位
uniform sampler2D texture2;  // 地図のある天体: 撮影された範囲（1: あり）
uniform sampler2D texture3;  // 土星と環: 環の不透明度（半径 72,000〜142,500 km） / 地球: 12 か月の地表の色と、A に海氷
uniform vec4 mapInfo;        // 地図: x 1 / 平均の明るさ, y 種類（0 カラー, 1 白黒, 2 模様だけ）, z 標高（0 なし, 1 0.5 m 単位, 2 1 m 単位）, w 半径 km
uniform vec4 mapInfo2;       // 地図: x 撮影されていない所に使う表面模様の種類, y 地図を東へずらす角度 rad（木星の大赤斑）,
                             // z 1 なら撮影範囲の画像のアルファが液体の湖・海の割合（タイタン）
                             // 地球: z 今の月（0 = 1 月中旬、12 で一周）, w 季節の色と雲の画像あり
// 大気（地球・火星）: atmBeta は天頂方向の空気 1 つ分で散乱する割合（0 なら大気なし）。日光は太陽が低いほど赤くなる
// atmHaze: x カメラの位置の空気の濃さ（0 ならかすみなし）, y 描画座標 1 あたりの km, z スケールハイト km,
//          w 見えている太陽の割合（日食）
uniform vec3 atmBeta;
uniform vec4 atmExt;     // 地面の照らし方: xyz 日光を遮る天頂方向の光学的厚さ（色ごと）, w 散らされた光のうち地面へ向かう割合
uniform vec3 atmAlb;     // 散らす割合（単一散乱アルベド。火星の塵は青い光を吸収する）
uniform vec3 atmMie;
uniform vec3 atmOzone;
uniform vec4 atmHaze;
uniform float atmDust;   // 火星の塵（1。AIR_SKY_GLSL。地面を照らす薄明も長い）
uniform vec4 hazeAir;    // 金星の雲・タイタンのもやの下の地表: x 1 で有効, y 描画の 1 単位の長さ km, z カメラの高度 km,
                         // w もやの粒の散乱 1/km（カメラのいる高さの。層の中か下か）
uniform float hazeClear; // 自機のまわりの、もやが晴れて見える球の半径 km（0 ならなし）
uniform vec3 hazeSky;    // 層の下の空の明るさ（色ごと。雲と厚い大気で散らされた日光）
uniform vec4 hazeBeta;   // 空気のレイリー散乱（地表、1/km、色ごと）, w: 空気の濃さが 1/e になる高さ km
uniform vec3 camUp;
// 大気の中から見た、大気の外の天体（地上から見た月など）: thruAir xyz その場所の真上, w 空気の濃さ（0 なら大気の外）,
// thruExt xyz 天頂方向の光学的厚さ（atmExt と同じ）, w 見えている太陽の割合（日食）, thruBeta・thruMie・thruOzone は空の色の値
uniform vec4 thruAir;
uniform vec4 thruExt;
uniform vec3 thruBeta;
uniform vec3 thruMie;
uniform vec3 thruOzone;
uniform float thruDust;   // カメラのいる大気が火星の塵（1。AIR_SKY_GLSL）
uniform float thruNight;  // 夜の目の慣れ（0: 昼の空, 1: 夜の空）。暗い空では月などを明るく見る
in vec3 fragDc;      // 地形の格子の中心から見た点の位置（単位球）
// 地形の格子で描く時の、地面の細かい起伏の格子（NEAR_*）。単精度では単位球の上の位置が月で約 10 cm 刻みになり、小さな
// クレーターが四角く崩れるので、格子の中心のセルとその中の位置を CPU（倍精度）で求めておき、そこからの差（nearP）で計算する
uniform int nearOn;
uniform ivec3 nearI[39];
uniform vec3 nearF[39];
uniform vec4 nearSite;   // アポロの着陸地点: xyz 格子の中心から見た位置、w 1 m の長さ（0 なら近くに無い）
vec3 g_dp = vec3(0.0);
const int NEAR_CRATER = 0, NEAR_FBM = 16, NEAR_ROCK = 36;
// k 番目の格子（細かさ F）のセル c と、その中の位置 f
void nearCell(int k, float F, out ivec3 c, out vec3 f) {
    vec3 q = nearF[k] + g_dp * F, fl = floor(q);
    c = nearI[k] + ivec3(fl);
    f = q - fl;
}
in float fragShade;  // 地形の影（頂点シェーダの vertexShadow）
out vec4 finalColor;
uniform float exposure;    // 明るさの自動調整の倍率（UpdateExposure）。0.75 までは掛けたまま、それより明るい所はなめらかに 1 へ寄せる（白く飛ばない）
vec3 expo(vec3 c) {
    if (exposure <= 1.0) return c;
    vec3 e = c * exposure;
    return mix(e, 0.75 + 0.25 * (1.0 - exp(-(e - 0.75) / 0.25)), step(0.75, e));
}

const float PI = 3.14159265;
)" AIR_SKY_GLSL R"(
float fw;      // 1 画素の大きさ（単位球の長さ）
float g_ray;   // 新しいクレーターの明るさ（光条）
float g_liquid = 0.0;   // 液体の湖・海の割合（タイタン）
float g_cloudSh = 0.0;  // 立体の雲の影の濃さ
// 海の波（waves.h）
uniform vec4 waveK[9];      // 長い波ごと: xy 波数 rad/m（東・北）, z 振幅 m, w カメラの真下での位相
uniform vec4 waveInfo;      // x: 描く割合（0 なら波なし）, z: 海面の傾きの分散（さざ波まで全部）
uniform vec3 waveE, waveN;  // カメラの真下での東と北
uniform vec4 waveL[10];     // むらの層ごと: xy・zw 模様の 2 つの軸（東・北の 1 m あたり）。0〜2 波の群れ, 3〜6 短い波, 7〜9 白波
uniform ivec2 waveI[10];    // 層ごとの、真下での格子のセルと、その中の位置（海面に固定するため CPU で倍精度で求める）
uniform vec2 waveF[10];
float g_shore = 0.0;        // 岸の近さ（0 沖 〜 1 岸）。波を小さくする
bool seaWaves() { return waveInfo.x > 0.0 && nearOn != 0; }
float seaRange() { return length(fragWorld) * atmHaze.y; }   // カメラからの距離 km
float g_ice = 0.0;      // 氷と雪の割合（地球の氷床・海氷、火星の極冠）
float g_floor = 0.0;    // 崩れたクレーターの埋まった平らな底の割合（火星。暗い砂がたまる）

// 地図の色が白い（明るく色みが少ない）割合。氷と雪の目安
float whiteness(vec3 c) {
    float mx = max(max(c.r, c.g), c.b), mn = min(min(c.r, c.g), c.b);
    return smoothstep(0.55, 0.75, mn) * (1.0 - smoothstep(0.12, 0.25, (mx - mn) / max(mx, 1e-3)));
}

)" MAPDIR_GLSL NOISE_GLSL BUMPS_GLSL DETAIL_GLSL CLOUD_GLSL MARS_FROST_GLSL R"(
uniform sampler2D texture7;   // 立体の雲のむら（CLOUD_GLSL）
uniform vec4 cloudVol;        // 立体の雲: x 1 で描く（2 なら texture8 も使う）, y 辺りの地面の平均の高さ km, z 地球の半径 km, w カメラが雲の下にいる割合
uniform sampler2D texture8;   // 先に描いた立体の雲の小さい画像（CLOUD_FS）
// 周波数 f の模様の重み: 画素より細かくなったら消す
float lodW(float f) { return 1.0 - smoothstep(0.15, 0.5, f * fw); }

// 近づくほどオクターブが増える fbm（値はおおよそ -1..1）。o はシード（拡大後に足すので精度を落とさない）
float fbmL(vec3 p, float f, int oct, float gain, vec3 o) {
    float s = 0.0, a = 1.0;
    for (int i = 0; i < oct; i++) {
        float w = lodW(f);
        if (w <= 0.0) break;
        s += a * w * (vnoise(p * f + o + float(i) * 7.13) * 2.0 - 1.0);
        a *= gain; f *= 2.03;
    }
    return s;
}

// 勾配付き fbm (x: 値, yzw: p についての勾配)
vec4 fbmD(vec3 p, float f, int oct, float gain, vec3 o) {
    vec4 s = vec4(0.0);
    float a = 1.0;
    for (int i = 0; i < oct; i++) {
        float w = lodW(f);
        if (w <= 0.0) break;
        vec4 n = noised(p * f + o + float(i) * 7.13);
        s += a * w * vec4(n.x * 2.0 - 1.0, n.yzw * 2.0 * f);
        a *= gain; f *= 2.03;
    }
    return s;
}
// 勾配付きの尾根の鋭いノイズ（ridgeBand の全部のオクターブ。x: 値, yzw: p についての勾配）
vec4 ridgeD(vec3 p, float f, int oct, float gain, vec3 o) {
    vec4 s = vec4(0.0);
    float a = 1.0;
    for (int i = 0; i < oct; i++) {
        float w = lodW(f);
        if (w <= 0.0) break;
        vec4 n = noised(p * f + o + float(i) * 7.13);
        float v = n.x * 2.0 - 1.0;
        s += a * w * vec4(0.5 - abs(v), -sign(v) * n.yzw * 2.0 * f);
        a *= gain; f *= 2.03;
    }
    return s;
}

// クレーター 1 層 (x: 高さ[半径単位], yzw: 勾配)。お椀形の凹みと盛り上がった縁
vec4 craterLayerAt(ivec3 c, vec3 f, float F, float density, float worn) {
    vec3 d; float r, rnd;
    if (!cellSpotAt(c, f, density, 0.08, 0.29, d, r, rnd)) return vec4(0.0);
    float dist = length(d);
    float x = dist / r;
    if (x >= 1.7) return vec4(0.0);
    float fr = craterFresh(rnd, worn), dh, h = craterShape(x, fr, dh);
    float w = lodW(F / (2.0 * r));
    // 埋まった底の砂は縁へ向かって薄れる（平均の量は、縁で切った時とほぼ同じ）
    if (fr < 1.0) g_floor += w * (1.0 - fr) * (1.0 - smoothstep(0.6, 1.4, x * x / ((1.0 - fr) * 0.55)));
    float depth = 0.4 * r;
    // 若いクレーターほど明るい（内部と周囲の噴出物）
    if (rnd > 0.75) g_ray += w * (x < 1.0 ? 0.5 : 0.8 * exp(-(x - 1.0) * 3.0)) * (rnd - 0.75) * 4.0;
    else g_ray -= w * 0.08 * (worn > 0.0 ? 1.0 - smoothstep(0.8, 1.2, x) : step(x, 1.0));   // 崩れたものは縁もなだらか
    vec3 dir = dist > 1e-6 ? d / dist : vec3(0.0);
    return w * vec4(h * depth / F, dh / r * depth * dir);
}

vec4 craterLayer(vec3 p, float F, float density, vec3 salt, float worn) {
    vec3 q = p * F + salt, fl = floor(q);
    return craterLayerAt(ivec3(fl), q - fl, F, density, worn);
}

vec4 craters(vec3 p, float density, float F0, vec3 salt, float worn) {
    vec4 s = vec4(0.0);
    float F = F0, dk = density;
    for (int i = 0; i < 16; i++) {
        if (lodW(F * 1.7) <= 0.0) break;
        s += craterLayer(p, F, dk, salt + float(i) * 31.7, worn);
        dk *= craterLayerK(worn);
        F *= 2.2;
    }
    return s;
}

// 地図より細かいクレーター（craters の F0 = 260）と起伏（fbmD の f = 600、20 オクターブ、0.48 倍ずつ）。地形の格子で描く時は nearCell で
// アポロの着陸地点のまわりは、手続きのクレーターのうち大きいもの（セル 2.5 m より大きい層）と岩塊の陰影を付けない（本物の写真では、
// 乗員が旗を立てたり歩いたりした所は小さな窪みと石のほかは平ら）。中心から 60〜150 m で元に戻す
float siteFlat() { return nearOn != 0 && nearSite.w > 0.0 ? 1.0 - smoothstep(60.0, 150.0, length(g_dp - nearSite.xyz) / nearSite.w) : 0.0; }
vec4 fineCraters(vec3 p, float density, vec3 o, float worn) {
    if (nearOn == 0) return craters(p, density, 260.0, o * 0.37, worn);
    float flatK = siteFlat();
    vec4 s = vec4(0.0);
    float F = 260.0, dk = density;
    for (int i = 0; i < 16; i++) {
        if (lodW(F * 1.7) <= 0.0) break;
        float k = F * nearSite.w * 2.5 < 1.0 ? 1.0 - flatK : 1.0;
        if (k > 0.0) {
            ivec3 c; vec3 f;
            nearCell(NEAR_CRATER + i, F, c, f);
            float ray = g_ray, fl = g_floor;
            s += k * craterLayerAt(c, f, F, dk, worn);
            g_ray = mix(ray, g_ray, k); g_floor = mix(fl, g_floor, k);
        }
        dk *= craterLayerK(worn);
        F *= 2.2;
    }
    return s;
}
vec4 fineBumps(vec3 p, vec3 o) {
    if (nearOn == 0) return fbmD(p, 600.0, 20, 0.48, o);
    vec4 s = vec4(0.0);
    float a = 1.0, F = 600.0;
    for (int i = 0; i < 20; i++) {
        float w = lodW(F);
        if (w <= 0.0) break;
        ivec3 c; vec3 f;
        nearCell(NEAR_FBM + i, F, c, f);
        vec4 n = noisedAt(c, f);
        s += a * w * vec4(n.x * 2.0 - 1.0, n.yzw * 2.0 * F);
        a *= 0.48; F *= 2.03;
    }
    return s;
}

// ---- 地表の素材ごとの、地図より細かい起伏（陰影だけで、地形の格子の高さには入れない）。値は vec4(高さ, p についての勾配)（単位球の長さ）
// 岩塊・樹冠: 格子のセルに 1 つずつ置く丸い塊（3 段の大きさ。小さい段ほど数が多い）。F: 一番大きい段のセルの細かさ,
// cover: 地表を覆う割合（セルに置く確率 × 塊の体積の割合 ≒ 0.033。断面の面積の割合は体積の割合に等しい）, tall: 高さ / 半径
vec4 boulders(vec3 p, float F, float cover, float tall, vec3 salt) {
    vec4 s = vec4(0.0);
    float f = F, dens = cover * 30.0;
    for (int k = 0; k < 3; k++) {
        float w = lodW(f);
        if (w <= 0.0 || dens <= 0.0) break;
        vec3 d; float r, rnd;
        ivec3 c; vec3 u;
        if (nearOn != 0) nearCell(NEAR_ROCK + k, f, c, u);
        else { vec3 q = p * f + salt + float(k) * 17.3, fl = floor(q); c = ivec3(fl); u = q - fl; }
        if (cellSpotAt(c, u, min(dens, 1.0), 0.12, 0.3, d, r, rnd)) {
            float q = r * r - dot(d, d);
            if (q > 0.0) {
                float z = sqrt(q);
                s += w * vec4(z * tall / f, -d * tall / max(z, r * 0.15));
            }
        }
        f *= 2.3;
    }
    return s;
}

// boulders が地表を覆う割合（3 段のうち画素より大きく見える段。1 段は セルに置く確率 × 球の体積の割合の平均 0.0313）
float bouldersArea(float F, float cover) {
    float a = 1.0, f = F;
    for (int k = 0; k < 3; k++, f *= 2.3) if (lodW(f) > 0.0) a *= 1.0 - min(cover * 30.0, 1.0) * 0.0313;
    return 1.0 - a;
}
// craters の g_floor の平均（崩れたクレーターの底の割合）。1 個の平均（底の球の体積 × (1 - 新しさ)。r と新しさの分布での平均
// 0.00444）に層ごとの置く確率と、平均の半径 0.15 での重みを掛けて足す
float craterFloorMean(float density, float F0, float worn) {
    float s = 0.0, F = F0, dk = density;
    for (int i = 0; i < 16 && lodW(F * 1.7) > 0.0; i++, F *= 2.2, dk *= craterLayerK(worn)) s += min(dk, 1.0) * 0.00444 * lodW(F / 0.3);
    return s;
}

// 火星の砂の細かい波（間隔 25 m。砂丘の背に乗る。大きな砂丘は duneTile）。F: 波数、k: 傾きの大きさ
vec4 sandRipples(vec3 p, float F, float k, vec3 o) {
    float w = lodW(F * 0.16);
    if (w <= 0.0) return vec4(0.0);
    vec4 b = noised(p * (F * 0.05) + o);
    vec3 a = normalize(vec3(0.8, 0.15, 0.58));
    float ph = dot(p, a) * F + b.x * 5.0;
    return k * w * (0.3 + 1.4 * b.x) * vec4((sin(ph) + 0.3 * sin(2.0 * ph)) / F, (cos(ph) + 0.6 * cos(2.0 * ph)) * (a + b.yzw * 0.25));
}

// 地球と火星の砂丘: 向き・間隔・高さの地図から求めた起伏を、カメラの周りだけ地面に固定したタイルに描きためた画像（texture9。dunes.h）
uniform sampler2D texture9;
uniform vec2 duneK;       // x: 天体の半径 m, y: 地図の間隔の下限 m
uniform vec4 duneP;       // x: 1 なら近くに砂丘がある, yz: カメラの真下の、面の座標
uniform vec3 duneA, duneU, duneV;
uniform vec4 duneR[2];   // 段ごとに、描き終えた範囲の半径 m（粗い段ほど広い）
vec4 duneTile(vec2 uv, float L) {
    vec2 c = uv * (duneK.x / 5.0 / exp2(L)), t = floor(c / 128.0);
    vec2 at = vec2(mod(L, 3.0), floor(L / 3.0)) * 1040.0 + mod(t, 8.0) * 130.0 + 1.0 + (c - t * 128.0);
    return textureLod(texture9, at / 3120.0, 0.0);
}
// 戻り値 x: 峰の明るさのむら（平均 0）, yz: 傾き / 0.65（東・北）, w: 砂丘の割合
// far: 1 画素が覆う長さ（単位球。地平線の近くでは奥行きの向きに長い）
vec4 earthDunes(vec3 p, float far) {
    vec3 m = mapDir(p), f = vec3(dot(m, duneA), dot(m, duneU), dot(m, duneV));
    if (f.x < 0.3) return vec4(0.0);
    vec2 uv = f.yz / f.x, dd = abs(uv - duneP.yz);
    float d = max(dd.x, dd.y) * duneK.x;
    float lv = clamp(max(log2(max(d, 1.0) / 960.0), log2(max(fw * 0.7, far * 0.35) * duneK.x / 5.0)), 0.0, 7.0), L = floor(lv);
    float n = dot(step(duneR[0], vec4(d)), vec4(1.0)) + dot(step(duneR[1], vec4(d)), vec4(1.0));   // まだ描いていない段の数
    if (n > 7.5) return vec4(0.0);
    float i = max(L, n), ri = duneR[int(i) / 4][int(i) % 4];
    float w = max(i == L ? smoothstep(0.3, 1.0, lv - L) : 0.0, smoothstep(0.8, 1.0, d / ri));
    vec4 c = duneTile(uv, i);
    if (w > 0.0) c = mix(c, i < 6.5 ? duneTile(uv, i + 1.0) : vec4(0.5, 0.5, 0.5, 0.0), w);
    c.rgb = c.rgb * 2.0 - 1.00392;
    return c;
}

// 平行な筋（尾根・溝）の 1 組: 向き n に垂直な面に沿う筋（球面では n を軸とする小円で、近くではほぼ直線）。F: 筋の間隔の
// 逆数（単位球の長さあたり）。間隔ごとに frac の割合だけ置き、bend（0..1。lineBend の値）で ゆるく曲げる。kind 0: 二重の
// 尾根（2 本の尾根の間に溝）、1: 尾根と溝が交互に並ぶ。値は vec4(高さ 0..1, p についての勾配)
vec4 lineSet(vec3 p, vec3 n, float F, float frac, int kind, vec3 o, float bend) {
    float w = lodW(F * (kind == 0 ? 8.0 : 2.0));
    if (w <= 0.0) return vec4(0.0);
    float u = dot(p, n) * F + 2.5 * bend;
    float i = floor(u), f = u - i;
    uint hr = hashu(ivec3(int(i), 53, int(o.y)));   // 置くか（下の 16 ビット）と高さ（上の 16 ビット）
    if (float(hr & 65535u) * (1.0 / 65536.0) > frac) return vec4(0.0);
    float h, dh;
    if (kind == 0) {
        float a = (f - 0.38) / 0.07, b = (f - 0.62) / 0.07, ea = exp(-a * a), eb = exp(-b * b);
        h = ea + eb; dh = -2.0 * (a * ea + b * eb) / 0.07;
    } else {
        h = 0.5 - 0.5 * cos(6.2831853 * f); dh = 3.1415927 * sin(6.2831853 * f);
    }
    w *= 0.3 + 0.7 * float(hr >> 16) * (1.0 / 65536.0);   // 筋ごとに高さを変える
    return w * vec4(h, dh * F * n);
}
// 筋の曲がり（間隔の逆数 F の筋の約 25 本ごとに変わる）。重いので、同じ間隔の筋の組（向きが違う）で同じ値を使う
float lineBend(vec3 p, float F, vec3 o) { return lodW(F * 2.0) > 0.0 ? vnoise(p * (F * 0.04) + o) : 0.0; }
vec3 lineDir(float k) { return normalize(vec3(sin(k * 2.4 + 0.3), cos(k * 1.7 + 1.1), sin(k * 3.1 + 2.0))); }
// 区画 i の隣（k = 0..8 で 3x3）の区画の点から q へのベクトル。点は区画の 0.18〜0.82 に置く（上と下の 16 ビット）。こうすると、
// 縁を作る点が必ず 3x3 の区画の中にある（2 つ先の区画の点までの最短の距離と、3x3 の区画の点までの最長の距離から数値で確かめた。
// 0.17 から）
vec2 cellVec(vec2 q, vec2 i, int k) {
    vec2 c = i + vec2(float(k % 3 - 1), float(k / 3 - 1));
    uint h = hashu(ivec3(ivec2(c), 11));
    return q - c - (0.18 + 0.64 * vec2(float(h & 65535u), float(h >> 16)) * (1.0 / 65536.0));
}
// 多角形の網目（冥王星のスプートニク平原の溝・トリトンのカンタロープ地形）は、中心の経度 lon0 を 0 とする経度と緯度の平面に
// 点を散らしたボロノイで作る（平面は地域の中では球面とほぼ同じ。経度の向きは kx（中心の緯度の cos）で縮める。3 次元の
// ボロノイは調べる点が 27 個で重かった）。F: 多角形の大きさの逆数（単位球の長さあたり）、lat・lon: 緯度・経度
vec2 cellQ(float lat, float lon, float lon0, float kx, float F, vec3 o) {
    float lo = mod(lon - lon0 + 9.4247780, 6.2831853) - 3.1415927;
    return vec2(lo * kx, lat) * F + o.xy;
}
// q の平面での勾配 g を p についての勾配に
vec3 cellGrad(float lat, float lon, float kx, vec2 g) {
    vec3 east = vec3(-sin(lon), 0.0, -cos(lon)), north = vec3(-sin(lat) * cos(lon), cos(lat), sin(lat) * sin(lon));
    return east * g.x * kx / max(cos(lat), 0.05) + north * g.y;
}
// ボロノイの多角形の網目。pits = false: 冥王星のスプートニク平原の、対流の多角形の境目の溝（多角形の縁（一番近い点と、ほかの
// 点との垂直二等分線）までの距離が小さい所。2 番目と 1 番目に近い点の距離の差を使うと、近い 2 点の間で溝が扇形に広がり、
// 3 本の溝が集まる所で陰影が折れた）。pits = true: トリトンのカンタロープ地形の、丸みのある窪みと間の尾根（点からの距離 r と
// 縁までの距離 e から、点で 0・縁で 1 になる r / (r + e) の上の窪み。縁で傾きが 0 なので、尾根の頂は折れ目にならない）。
// 値は vec4(高さ −1..0（溝の底・窪みの底で −1）, p についての勾配)
vec4 cellNet(float lat, float lon, float lon0, float kx, float F, bool pits, vec3 o) {
    float w = lodW(F * 10.0);
    if (w <= 0.0) return vec4(0.0);
    vec2 q = cellQ(lat, lon, lon0, kx, F, o), i = floor(q), v1 = vec2(0.0);
    float d1 = 1e9, d2 = 1e9;
    for (int k = 0; k < 9; k++) {
        vec2 v = cellVec(q, i, k);
        float d = dot(v, v);
        if (d < d1) { d2 = d1; d1 = d; v1 = v; }
        else d2 = min(d2, d);
    }
    // 縁までの距離は、2 番目と 1 番目に近い点の距離の差の半分より小さくない。なめらかな最小で縮むのは 0.015 × log 8 = 0.031 まで
    // なので、溝では差が 2 × (0.06 + 0.031) を超える所（多角形の内側の大部分）は溝の外
    if (!pits && sqrt(d2) - sqrt(d1) > 0.183) return vec4(0.0);
    // 縁（垂直二等分線）ごとの距離 ek を、なめらかな最小（幅 0.015）でまとめる（ただの最小だと、溝が集まる所で壁が折れ目で
    // 切り替わって見える）。今までの最小 m を基準に重みを足していく（配列を使わない）
    float m = 1e9, sw = 0.0;
    vec2 n = vec2(0.0);
    for (int k = 0; k < 9; k++) {
        vec2 dv = cellVec(q, i, k) - v1;
        float L = length(dv);
        if (L < 1e-6) continue;   // 一番近い点そのもの
        float ek = (dot(dv + v1, dv + v1) - d1) / (2.0 * L);
        if (ek < m) {
            float r = exp((ek - m) / 0.015);
            sw = sw * r + 1.0; n = n * r + dv / L; m = ek;
        } else {
            float r = exp((m - ek) / 0.015);
            sw += r; n += r * dv / L;
        }
    }
    float e = m - 0.015 * log(sw);   // 縁の上では負になるが、そこは溝の底・尾根の頂
    n /= sw;   // e の q についての勾配
    // 形を決める値 x とその勾配 nx: 溝は e、窪みは r / (r + e)
    float x = e, x0 = 0.0, xw = 0.06;
    vec2 nx = n;
    if (pits) {
        float r = sqrt(d1), ep = max(e, 0.0), D = r + ep + 1e-6;
        x = r / D; x0 = 0.15; xw = 0.85;
        nx = (ep * v1 / max(r, 1e-6) - (e > 0.0 ? r : 0.0) * n) / (D * D);
    }
    float s = clamp((x - x0) / xw, 0.0, 1.0);
    vec2 g = 6.0 * s * (1.0 - s) / xw * nx * F;   // q の平面での勾配
    return w * vec4(s * s * (3.0 - 2.0 * s) - 1.0, cellGrad(lat, lon, kx, g));
}
// 地図のある氷の衛星などの、地図より細かい地形（陰影だけ。値は vec4(高さ, 勾配)、単位球の長さ）。大きさ・高さは探査機の
// 画像と地形の研究からの目安:
//  - エウロパ: 二重の尾根（1 本の幅 約 1.5 km、高さ 約 200 m。小さいものは 60 m）が、場所ごとに違う向きで重なる。
//    カオス地形（地図の暗い所）には少ない
//  - ガニメデ: 明るい溝状地形に、尾根と溝が間隔 約 8 km（起伏 約 350 m）と 1.5 km（60 m）で並ぶ。帯ごとに向きが違う
//  - エンケラドゥス: 南極地域（南緯 55° より南）に、間隔 約 1.5 km・起伏 約 60 m の尾根と溝
//  - 冥王星: スプートニク平原の、窒素の氷の対流でできた多角形（大きさ 約 25 km）の境目の溝（深さ 約 100 m）
//  - トリトン: カンタロープ地形（ボイジャー 2 号の画像で東経 300°〜30°・赤道から北の撮影範囲の端まで。USGS の
//    ブベンベ地域の位置は北緯 18°・東経 335°）の、直径 30〜40 km の楕円の窪み（cavi）が並ぶ網目。窪みの深さ 約 500 m
//    （Schenk ほか 2021 で 300〜600 m、間の尾根は 400 m 以上。ボイジャーの立体視・陰影からの推定で不確か）
// R: 半径 m、rel: 地図の画素の明るさ（地図の平均を 1）、lat・lon: 緯度・経度、kC: mapCraterK の値（冥王星では平原の外の割合）
vec4 bodyRelief(vec3 p, int style, vec3 o, float R, float rel, float lat, float lon, float kC) {
    vec4 r = vec4(0.0);
    if (style == 5) {
        float c = smoothstep(0.75, 0.95, rel);   // カオス地形には少ない
        float bL = c > 0.0 ? lineBend(p, R / 12000.0, o) : 0.0, bS = c > 0.0 ? lineBend(p, R / 2500.0, o + 40.0) : 0.0;
        for (int k = 0; k < 3 && c > 0.0; k++) {
            float m = smoothstep(0.35, 0.6, vnoise(p * 5.0 + o + float(k) * 17.0));
            if (m > 0.0) r += m * (lineSet(p, lineDir(float(k)), R / 12000.0, 0.5, 0, o + float(k) * 3.1, bL) * (200.0 / R) +
                                   lineSet(p, lineDir(float(k + 4)), R / 2500.0, 0.6, 0, o + float(k) * 5.3 + 40.0, bS) * (60.0 / R));
        }
        r *= c;
    } else if (style == 6) {
        float b = smoothstep(0.95, 1.25, rel);
        float bL = b > 0.0 ? lineBend(p, R / 8000.0, o) : 0.0, bS = b > 0.0 ? lineBend(p, R / 1500.0, o + 60.0) : 0.0;
        for (int k = 0; k < 3 && b > 0.0; k++) {
            float m = smoothstep(0.5, 0.7, vnoise(p * 14.0 + o + float(k) * 23.0));
            vec3 n = lineDir(float(k + 8));
            if (m > 0.0) r += m * (lineSet(p, n, R / 8000.0, 1.0, 1, o + float(k) * 7.7, bL) * (350.0 / R) +
                                   lineSet(p, n, R / 1500.0, 1.0, 1, o + float(k) * 9.1 + 60.0, bS) * (60.0 / R));
        }
        r *= b;
    } else if (style == 11) {
        float s = 1.0 - smoothstep(-0.87, -0.77, normalize(p).y), m = smoothstep(0.4, 0.6, vnoise(p * 20.0 + o + 7.0));
        float bn = s > 0.0 ? lineBend(p, R / 1500.0, o) : 0.0;
        if (s > 0.0) r = s * (60.0 / R) * (lineSet(p, lineDir(12.0), R / 1500.0, 0.8, 1, o, bn) * m +
                                           lineSet(p, lineDir(13.0), R / 1500.0, 0.8, 1, o + 3.0, bn) * (1.0 - m));
    } else if (style == 10 || style == 12) {
        // トリトンの地域: 中心 北緯 22°・東経 345°、南北 ±24°・東西 ±48° の楕円。縁は場所で揺らす
        bool tr = style == 12;
        float la = degrees(lat) - 22.0, lo = mod(degrees(lon) + 555.0, 360.0) - 180.0;
        float s = tr ? 1.0 - smoothstep(0.8, 1.0, (la / 24.0) * (la / 24.0) + (lo / 48.0) * (lo / 48.0) +
                                                   (vnoise(p * 10.0 + o + 9.0) - 0.5) * 0.4) : 1.0 - kC;
        if (s > 0.0) r = s * ((tr ? 500.0 : 100.0) / R) * cellNet(lat, lon, tr ? -0.2617994 : 3.1415927, tr ? 0.93 : 0.94,
                                                                 R / (tr ? 35000.0 : 25000.0), tr, o + (tr ? 47.0 : 33.0));
    }
    return r;
}

// 樹冠: 丸い冠がすき間なく並ぶ凹凸（値ノイズの山を 2 段）。F: 細かさ（冠の大きさ ≒ 単位球の長さ 1 / F）
vec4 canopy(vec3 p, float F, vec3 o) {
    vec4 s = vec4(0.0);
    float a = 1.0;
    for (int k = 0; k < 2; k++) {
        float w = lodW(F);
        if (w <= 0.0) break;
        vec4 n = noised(p * F + o + float(k) * 5.3);
        s += a * w * vec4(n.x / F, n.yzw);
        a *= 0.5; F *= 2.1;
    }
    return s;
}

// 雪の風紋（サスツルギ）: 風の向き a に沿って伸ばしたノイズ。F: 細かさ
vec4 sastrugi(vec3 p, float F, vec3 a, vec3 o) {
    float w = lodW(F);
    if (w <= 0.0) return vec4(0.0);
    vec3 q = p * F;
    vec4 n = noised(q - a * (dot(q, a) * 0.85) + o);
    return w * vec4((n.x - 0.5) / F, n.yzw - a * (dot(n.yzw, a) * 0.85));
}

// 地図の uv（経度・地図の緯度）
vec2 mapUV(vec3 p) { return vec2(atan(-p.z, p.x) / (2.0 * PI) + 0.5, 0.5 - mapLat(p) / PI); }
// 極の近くの標高の勾配: 経度・緯度の差分では東西の傾きを cos(緯度) で割るので、極の近く（緯度 87° より極側）では東西の傾きを
// 抑えていて陰影が平らになった。cos(緯度) が 0.1 より小さい所（緯度 84° より極側）では、地表に沿った 2 つの向き t1・t2 に
// 単位球の長さ s ずらした 4 点の差分に移していく（縮小画像は s に合わせて引く。標高の行は経度方向にも緯度方向の 1 画素の幅で
// 平均してある）。poleK: 移す割合
float poleK(float lat) { return smoothstep(0.1, 0.05, cos(lat)); }
void poleTangents(vec3 p, out vec3 t1, out vec3 t2) { t1 = normalize(cross(vec3(1.0, 0.0, 0.0), p)); t2 = cross(p, t1); }
// 極の細かい標高（polarWeight）: 陰影の勾配 grad と標高 hm を、地表に沿った 2 つの向きの差分（極でも使える。poleK）と混ぜる。
// fw: 画素の大きさ（単位球の長さ）, R: 半径 m
void polarGradient(vec3 p, float fw, float R, inout vec3 grad, inout float hm) {
    vec2 lq;
    float wq = polarWeight(p, lq);
    if (wq <= 0.0) return;
    vec3 t1, t2;
    poleTangents(p, t1, t2);
    float s = max(detF.y, fw), lod = max(log2(s / detF.y), 0.001);
    vec2 la, lb, lc, ld;
    polarWeight(normalize(p + t1 * s), la); polarWeight(normalize(p - t1 * s), lb);
    polarWeight(normalize(p + t2 * s), lc); polarWeight(normalize(p - t2 * s), ld);
    float a = polarHeight(la, lod) - polarHeight(lb, lod);
    float b = polarHeight(lc, lod) - polarHeight(ld, lod);
    grad = mix(grad, (t1 * a + t2 * b) / (2.0 * s * R), wq);
    hm = mix(hm, polarHeight(lq, lod), wq);
}

// 緯度・経度 (lon は -PI..PI)
vec2 latLon(vec3 p) { return vec2(atan(p.y, length(p.xz)), atan(p.z, p.x)); }
float lonDiff(float a, float b) { float d = a - b; return d - 2.0 * PI * floor((d + PI) / (2.0 * PI)); }

// ---------------------------------------------------------------- 岩石・氷天体
// base: 地表の色, 戻り値: 高さと勾配
vec4 rocky(vec3 p, int style, vec3 o, out vec3 base) {
    g_ray = 0.0;
    float macro = fbmL(p, 2.2, 5, 0.5, o + 3.0);
    float rough, dens, mare, heart;   // 起伏の強さ・クレーターの多さ・月と水星の海・冥王星のハート（スプートニク平原）
    rockyParams(p, style, o, rough, dens, mare, heart);

    vec4 T = fbmD(p, 3.0, 26, 0.48, o) * (0.022 * rough);
    vec4 C = dens > 0.0 ? craters(p, dens * (1.0 - heart), 5.0, o * 0.37, 0.0) : vec4(0.0);
    float tone = clamp(0.5 + macro * 0.6 + T.x * 6.0, 0.0, 1.0);
    vec3 c1 = color1, c2 = color2;
    base = mix(c2, c1, tone);

    if (style == 1 || style == 2) {
        base = mix(base, c2 * 0.72, mare * 0.85);
    } else if (style == 3) {   // 火星: 暗色の地域と極冠
        float dark = smoothstep(0.0, 0.3, fbmL(p, 1.6, 6, 0.55, o + 15.0));
        base = mix(base, c2 * 0.7, dark * 0.7);
        float cap = smoothstep(0.87, 0.9, abs(p.y) + fbmL(p, 8.0, 5, 0.5, o + 4.0) * 0.03);
        base = mix(base, vec3(0.95, 0.93, 0.90), cap);
    } else if (style == 4) {   // イオ: 硫黄の斑と火山（黒い火口と赤い噴出物の輪）
        base = mix(base, vec3(0.98, 0.96, 0.82), smoothstep(0.1, 0.4, macro) * 0.6);
        base = mix(base, c2, smoothstep(0.0, 0.35, fbmL(p, 4.0, 6, 0.5, o + 17.0)) * 0.7);
        for (int k = 0; k < 2; k++) {
            vec3 d; float r, rnd;
            if (cellSpot(p, 7.0 * float(k + 1), 0.55, o + float(k) * 9.1, 0.12, 0.3, d, r, rnd)) {
                float x = length(d) / r;
                base = mix(base, vec3(0.80, 0.30, 0.12), (1.0 - smoothstep(0.4, 1.6, x)) * 0.7 * rnd);
                base = mix(base, vec3(0.07, 0.05, 0.04), 1.0 - smoothstep(0.15, 0.3, x));
            }
        }
    } else if (style == 5) {   // エウロパ: 赤茶色の筋（リネア）とカオス地形
        base = mix(c1, c2, smoothstep(0.15, 0.5, macro) * 0.45);
        float lin = 0.0;
        for (int k = 0; k < 4; k++) {
            float f = 2.5 * pow(2.3, float(k));
            float n = fbmL(p, f, 3, 0.45, o + float(k) * 13.0);
            float width = 0.012 + fw * f * 0.5;
            lin = max(lin, (1.0 - smoothstep(0.0, width, abs(n))) * lodW(f * 8.0) * (1.0 - float(k) * 0.18));
        }
        base = mix(base, c2 * 0.85, lin * 0.75);
    } else if (style == 6) {   // ガニメデ: 暗い古い地域と明るい溝状地形
        float dark = smoothstep(-0.05, 0.15, macro);
        float groove = sin(dot(p, normalize(vec3(0.3, 1.0, 0.5))) * 140.0 + fbmL(p, 6.0, 3, 0.5, o) * 8.0);
        base = mix(c1 * (0.92 + 0.08 * groove * lodW(25.0)), c2, dark);
    } else if (style == 7) {   // カリスト: 暗い表面に明るいクレーター
        base = mix(c2, c1, tone * 0.45);
        g_ray *= 2.0;
    } else if (style == 9) {   // イアペトゥス: 先行半球（西経 90°、本体 +Z 側）が真っ黒な二色の衛星
        float dark = smoothstep(-0.12, 0.12, p.z + fbmL(p, 5.0, 5, 0.5, o) * 0.15);
        base = mix(c1, c2, dark);
    } else if (style == 10) {  // 冥王星: 明るいハートと赤黒い赤道帯
        float band = (1.0 - smoothstep(0.0, 0.35, abs(p.y + 0.05))) * smoothstep(-0.15, 0.2, macro + 0.15);
        base = mix(base, vec3(0.30, 0.17, 0.12), band * 0.85);
        base = mix(base, vec3(0.96, 0.93, 0.88), heart);
    } else if (style == 11) {  // エンケラドゥス: 南極の「虎の縞」
        float st = sin(dot(p.xz, vec2(0.8, 0.6)) * 36.0 + fbmL(p, 10.0, 3, 0.5, o) * 2.0);
        float tiger = (1.0 - smoothstep(0.0, 0.25, abs(st) - 0.0)) * (1.0 - smoothstep(-0.86, -0.78, p.y));
        base = mix(base, vec3(0.55, 0.72, 0.82), tiger * 0.8);
    } else if (style == 12) {  // トリトン: ピンク色の南極冠
        base = mix(base, vec3(0.92, 0.80, 0.76), (1.0 - smoothstep(-0.4, -0.2, p.y + macro * 0.15)));
    }
    base *= clamp(1.0 + g_ray * 0.5, 0.5, 1.8);
    return T + C;
}

// ---------------------------------------------------------------- ガス惑星・厚い大気
vec3 gas(vec3 p, int style, vec3 o) {
    if (style == 24) {
        // 金星の雲は自転（243 日）よりずっと速く、約 4 日で一周する（超回転）。自転と同じ向きに、差の分だけ回す
        float a = fract(detail.z * (1.0 / 4.0 - 1.0 / 243.025)) * 6.2831853;
        float ca = cos(a), sa = sin(a);
        p = vec3(ca * p.x + sa * p.z, p.y, -sa * p.x + ca * p.z);
    }
    vec2 ll = latLon(p);
    float lat = ll.x, lon = ll.y;
    float warp = fbmL(p * vec3(1.0, 3.5, 1.0), 2.5, 6, 0.55, o);
    float y = p.y + warp * 0.035 + fbmL(p * vec3(1.0, 2.0, 1.0), 14.0, 6, 0.5, o + 5.0) * 0.006;
    float b1 = sin(y * params.y * PI) * 0.5 + 0.5;
    float b2 = sin(y * params.y * PI * 2.7 + 1.3) * 0.5 + 0.5;
    vec3 base = mix(color1, color2, b1 * 0.75 + b2 * 0.25);
    // 細かな乱流（近づくほど細かく）
    float fine = fbmL(p * vec3(1.0, 2.5, 1.0), 24.0, 16, 0.55, o + 9.0);
    base *= 1.0 + fine * 0.07;

    if (style == 20) {        // 木星: 茶色の縞・大赤斑・白斑
        base = mix(base, vec3(0.55, 0.38, 0.27), smoothstep(0.6, 0.95, b1) * 0.45);
        float la = -22.4 * PI / 180.0;
        float dl = lonDiff(lon, 1.2) * cos(la);
        float e = length(vec2(dl / 0.13, (lat - la) / 0.065));
        float swirl = fbmL(vec3(dl * 8.0, (lat - la) * 14.0, e * 2.0), 3.0, 6, 0.5, o + 2.0);
        vec3 grs = mix(vec3(0.78, 0.40, 0.26), vec3(0.88, 0.58, 0.42), swirl * 0.5 + 0.5);
        base = mix(base, grs, 1.0 - smoothstep(0.85, 1.05, e));
        base = mix(base, vec3(0.95, 0.90, 0.82), smoothstep(0.9, 1.05, e) * (1.0 - smoothstep(1.05, 1.3, e)) * 0.5);
        for (int k = 0; k < 3; k++) {
            float lo = -33.0 * PI / 180.0;
            float d2 = length(vec2(lonDiff(lon, 2.4 + float(k) * 0.55) * cos(lo) / 0.035, (lat - lo) / 0.022));
            base = mix(base, vec3(0.97, 0.95, 0.92), (1.0 - smoothstep(0.7, 1.0, d2)) * 0.85);
        }
    } else if (style == 21) { // 土星: 淡い縞と北極の六角形
        base = mix(base, color1, 0.25);
        float colat = acos(clamp(p.y, -1.0, 1.0));
        float seg = mod(lon + PI / 6.0, PI / 3.0) - PI / 6.0;
        float hexR = 0.27 / cos(seg);
        base = mix(base, vec3(0.55, 0.60, 0.62), (1.0 - smoothstep(hexR - 0.01, hexR + 0.01, colat)) * 0.6);
    } else if (style == 22) { // 天王星: ほぼ一様
        base = mix(color1, color2, (b1 * 0.75 + b2 * 0.25) * 0.25) * (1.0 + fine * 0.02);
    } else if (style == 23) { // 海王星: 淡い縞と、まばらな白い筋雲
        // 見た目の色と濃淡は、ボイジャー 2 号の画像を本当の色に戻した研究（Irwin et al. 2024, MNRAS 527, 11521）の像に合わせる
        // （有名な濃い青は、模様を見せるために強調した画像）
        base = mix(color1, color2, b1 * 0.35 + b2 * 0.15 + 0.5 * smoothstep(0.55, 0.95, abs(p.y))) * (1.0 + fine * 0.02);
        // 大暗斑: 1989 年にボイジャー 2 号が見つけ、1994 年のハッブルの観測では消えていた。見つかる前はいつからあったか不明（1986 年からとする）
        float dsk = smoothstep(-5100.0, -4800.0, detail.z) * (1.0 - smoothstep(-2700.0, -2200.0, detail.z));
        if (dsk > 0.0) {
            float la = -20.0 * PI / 180.0;
            vec2 q = vec2(lonDiff(lon, -0.8) * cos(la) / 0.26, (lat - la) / 0.11);
            float e = length(q) + warp * 0.12;
            base = mix(base, base * vec3(0.84, 0.90, 0.96), (1.0 - smoothstep(0.6, 1.05, e)) * dsk);
            float rim = exp(-pow((length(q - vec2(0.0, 0.1)) - 1.15) / 0.12, 2.0)) * smoothstep(0.2, 0.9, -q.y);   // 南の縁の明るい雲
            base = mix(base, vec3(0.90, 0.96, 0.98), rim * 0.5 * smoothstep(-0.3, 0.5, warp + fine) * dsk);
        }
        // 筋雲: 東西に細く伸びた白い雲が、中緯度にまばらに集まる
        float where = smoothstep(0.5, 0.75, vnoise(p * 2.6 + o + 21.0)) * smoothstep(0.2, 0.4, abs(p.y)) * (1.0 - smoothstep(0.6, 0.75, abs(p.y)));
        float streak = smoothstep(0.25, 0.9, fbmL(p * vec3(1.0, 11.0, 1.0) + warp * 0.05, 5.0, 8, 0.55, o + 11.0));
        base = mix(base, vec3(0.92, 0.97, 0.98), streak * where * 0.8);
    } else if (style == 24) { // 金星: 雲の V 字模様
        float wave = sin(lon * 2.0 - abs(lat) * 5.0 + warp * 3.0);
        base = mix(color2, color1, clamp(0.55 + wave * 0.18 + fine * 0.6, 0.0, 1.0));
    } else if (style == 25) { // タイタン: 一様なもや、極付近がやや暗い
        base = mix(color1, color2, smoothstep(0.3, 0.9, abs(p.y)) * 0.6) * (1.0 + fine * 0.03);
    }
    return base;
}

// ---------------------------------------------------------------- 地球
// 雲: 経度方向にゆっくり流れる。地表付近では見えなくする（detail.w）
float earthClouds(vec3 p, vec3 o, float bias) {
    if (detail.w <= 0.0) return 0.0;
    float ang = detail.z * 0.15;
    float cs = cos(ang), sn = sin(ang);
    vec3 pc = vec3(cs * p.x - sn * p.z, p.y, sn * p.x + cs * p.z);
    float w = fbmL(pc, 3.0, 4, 0.5, o + 17.0);
    float cl = fbmL(pc + w * 0.06, 4.0, 18, 0.52, o + 23.0);
    float wisp = fbmL(pc, 30.0, 12, 0.55, o + 29.0);
    return smoothstep(0.15 + bias, 0.55 + bias, cl + wisp * 0.25 + 0.12 * cos(p.y * PI * 3.0)) * detail.w;
}

// カメラの周りの細かい標高の窓（地球・月・火星）の、uv の標高 m（hd）と勾配（sl: 東・北の向きの tan。半径 R m）。
// 間隔は 1 画素か画面の 1 画素の大きい方。戻り値は窓の重み（窓の外は 0）
float detGradient(vec3 p, vec2 uv, vec2 dx, vec2 dy, float lat, float R, out vec2 sl, out float hd) {
    vec2 l;
    float w = detWeight(uv, l);
    sl = vec2(0.0); hd = 0.0;
    if (w <= 0.0) return 0.0;
    vec2 k = vec2(detB.x / detB.z, detB.y) / detA.z, gx = dx * k, gy = dy * k;
    vec2 sd = max(vec2(detB.z / detB.x, 1.0 / detB.y), vec2(fw / (2.0 * PI * max(cos(lat), 0.05)), fw / PI));
    vec2 q = (l + 0.5) / detA.z, sq = sd * k;
    float hE = detDecode(textureGrad(texture4, q + vec2(sq.x, 0.0), gx, gy));
    float hW = detDecode(textureGrad(texture4, q - vec2(sq.x, 0.0), gx, gy));
    float hN = detDecode(textureGrad(texture4, q - vec2(0.0, sq.y), gx, gy));
    float hS = detDecode(textureGrad(texture4, q + vec2(0.0, sq.y), gx, gy));
    hd = detDecode(textureGrad(texture4, q, gx, gy));
    sl = vec2((hE - hW) / (2.0 * sd.x) / (2.0 * PI * max(cos(lat), 0.05)), (hN - hS) / (2.0 * sd.y) / PI) / R;
    float pk = poleK(lat);
    if (pk > 0.0) {   // 極の近く（poleK）
        vec3 t1, t2;
        poleTangents(p, t1, t2);
        float s = max(PI / detB.y, fw), lod = log2(s * detB.y / PI), lon = (uv.x - 0.5) * 2.0 * PI;
        vec2 la, lb, lc, ld;
        detWeight(mapUV(p + t1 * s), la); detWeight(mapUV(p - t1 * s), lb);
        detWeight(mapUV(p + t2 * s), lc); detWeight(mapUV(p - t2 * s), ld);
        float a = detDecode(textureLod(texture4, (la + 0.5) / detA.z, lod)) - detDecode(textureLod(texture4, (lb + 0.5) / detA.z, lod));
        float b = detDecode(textureLod(texture4, (lc + 0.5) / detA.z, lod)) - detDecode(textureLod(texture4, (ld + 0.5) / detA.z, lod));
        vec3 g = (t1 * a + t2 * b) / (2.0 * s * R);
        vec3 east = vec3(-sin(lon), 0.0, -cos(lon)), north = vec3(-sin(lat) * cos(lon), cos(lat), sin(lat) * sin(lon));
        sl = mix(sl, vec2(dot(g, east), dot(g, north)), pk);
    }
    vec2 l2;
    float w2 = det2Weight(uv, l2);
    if (w2 > 0.0) {   // 地域だけのもっと細かい標高
        k = detD.xy / detC.z; gx = dx * k; gy = dy * k;
        sd = max(1.0 / detD.xy, vec2(fw / (2.0 * PI * max(cos(lat), 0.05)), fw / PI));
        q = (l2 + 0.5) / detC.z; sq = sd * k;
        hE = det2Decode(textureGrad(texture5, q + vec2(sq.x, 0.0), gx, gy));
        hW = det2Decode(textureGrad(texture5, q - vec2(sq.x, 0.0), gx, gy));
        hN = det2Decode(textureGrad(texture5, q - vec2(0.0, sq.y), gx, gy));
        hS = det2Decode(textureGrad(texture5, q + vec2(0.0, sq.y), gx, gy));
        hd = mix(hd, det2Decode(textureGrad(texture5, q, gx, gy)), w2);
        sl = mix(sl, vec2((hE - hW) / (2.0 * sd.x) / (2.0 * PI * max(cos(lat), 0.05)), (hN - hS) / (2.0 * sd.y) / PI) / R, w2);
    }
    return w;
}

// 高さコード → m。陸 128..255 = 0..8900 m、海 127..0 = 0..-11000 m（平方根で詰めてある）
float earthHeightM(float c) {
    float v = c * 255.0;
    float t = v >= 127.5 ? (v - 128.0) / 127.0 : (127.0 - v) / 127.0;
    return v >= 127.5 ? t * t * 8900.0 : -t * t * 11000.0;
}

// 0〜1 の乱数 u で選ぶ畑の色の倍率（緑の作物・実った作物・土・牧草。4 つの平均は 1）
vec3 cropTint(float u) {
    return u < 0.25 ? vec3(0.86, 1.00, 0.84) : u < 0.5 ? vec3(1.15, 1.08, 1.02) : u < 0.75 ? vec3(1.06, 0.95, 1.00) : vec3(0.93, 0.97, 1.14);
}
// 街（city）と畑の区画の、色の倍率（平均 1）。lo: p の経度。配置は手続きで、実際の道路・建物・畑とは一致しない。px: 1 画素の長さ m。
// 約 2〜6 km の地域ごとに向きと大きさの違う四角い区画を並べる。地域の境は wob（m）だけずらして曲げる
vec3 landPattern(vec3 p, float lo, vec2 wob, float px, bool city) {
    const float R = 6378137.0;
    // 北米の中部・西部（西経 83° より西）の畑は、1 マイル四方の区画に沿った南北・東西の大きな畑。ほかは地域ごとに違う（目安）
    bool grid = !city && p.y > 0.42 && p.x < 0.122 * p.z && p.z > 0.0;
    float S = city ? 1900.0 : grid ? 6437.0 : 3500.0;
    if (grid) wob = vec2(0.0);
    // 地域の番号 id と、その中心を原点にした平らな座標 q（m）
    float la = asin(clamp(p.y, -1.0, 1.0));
    float j = floor((la * R + wob.x) / S), lc = (j + 0.5) * S / R, cl = max(cos(lc), 0.02);
    float dl = 6.2831853 / max(1.0, floor(6.2831853 * R * cl / S));
    float i = floor((lo + wob.y / (R * cl)) / dl), oc = (i + 0.5) * dl;
    ivec3 id = ivec3(int(i), int(j), city ? 21 : 5);
    vec2 sc = sin(vec2(lc, oc)), cc = cos(vec2(lc, oc));
    vec3 d = (p - vec3(cc.x * cc.y, sc.x, -cc.x * sc.y)) * R;
    vec2 q = vec2(dot(d, vec3(-sc.y, 0.0, -cc.y)), dot(d, vec3(-sc.x * cc.y, cc.x, sc.x * sc.y)));
    float a = grid ? 0.0 : hash1(id + ivec3(0, 0, 1)) * 1.5707963, u = hash1(id), v = hash1(id + ivec3(0, 0, 2));
    vec2 r = vec2(cos(a), sin(a));
    q = vec2(dot(q, r), q.y * r.x - q.x * r.y);
    vec2 sz = city ? vec2(70.0 + 60.0 * u, 45.0 + 35.0 * v) : grid ? vec2(402.3, 804.7) : vec2(1.0, 1.4 + 1.6 * v) * (70.0 + 210.0 * u * u);
    float w = 1.0 - smoothstep(0.2, 0.9, px / min(sz.x, sz.y));
    // 区画 c と、その中の位置 f。区画の乱数 h0 と h1
    float row = floor(q.y / sz.y);
    if (!city && !grid) q.x += fract(row * 0.618 + u) * sz.x;
    vec2 c = vec2(floor(q.x / sz.x), row), f = q - c * sz;
    ivec3 k = ivec3(int(c.x) + id.x * 977, int(c.y) + id.y * 991, 27);
    float h0 = hash1(k), h1 = hash1(k + ivec3(0, 0, 1)), ap = max(px, 0.3);
    if (!city) {   // 畑: 区画ごとに作物の色が違い、畝の筋があり、境に細い道か畦がある
        vec3 t = cropTint(h0) * (0.90 + 0.20 * h1) * (1.0 + 0.07 * sin(f.x * 6.2831853 / 5.0) * (1.0 - smoothstep(0.15, 0.4, px / 5.0)));
        float hw = grid ? 5.0 : 2.5, e = min(min(f.x, sz.x - f.x), min(f.y, sz.y - f.y));
        float line = clamp((hw - e) / ap + 0.5, 0.0, 1.0) * min(1.0, 2.0 * hw / px);
        return mix(vec3(1.0), mix(t, vec3(0.80, 0.84, 0.80), line), w);
    }
    // 街: 道路（幅の半分 4 m、5 本ごとの大通りは 12 m）が街区を囲む
    vec2 m5 = mod(c, 5.0), rl = 4.0 + 8.0 * step(m5, vec2(0.5)), rh = 4.0 + 8.0 * step(vec2(3.5), m5);
    vec2 e2 = min(f - rl, sz - rh - f);
    float in0 = clamp(min(e2.x, e2.y) / ap + 0.5, 0.0, 1.0);
    // 街区を 2 列に分け、間口 12〜30 m の敷地ごとに屋根の色と明るさを変える（大きな建物は街区を 1〜2 棟で占める）
    vec3 t = vec3(0.80 + 0.40 * h1);
    vec2 ls = sz / (h0 > 0.85 ? vec2(2.0, 1.0) : vec2(3.0 + floor(4.0 * h1), 2.0)), lt = floor(f / ls), g = f - lt * ls;
    float wl = 1.0 - smoothstep(0.15, 0.5, px / min(ls.x, ls.y));
    float b = hash1(k + ivec3(int(lt.x) * 131, int(lt.y) * 137, 40)), h = fract(b * 61.7);
    vec3 roof = (h < 0.2 ? vec3(1.24, 0.95, 0.90) : h < 0.35 ? vec3(0.90, 1.02, 1.20) : vec3(1.0)) * (0.55 + 0.95 * b);
    vec2 g2 = min(g, ls - g);
    float bd = clamp((min(g2.x, g2.y) - 1.5 - 2.0 * h) / ap + 0.5, 0.0, 1.0);
    t = mix(t, mix(vec3(0.62, 0.70, 0.62), roof, bd), wl);
    if (h0 < 0.07) t = vec3(0.62, 0.95, 0.60);   // 公園
    vec2 ra = 1.0 - 11.2 / sz;   // 街区の割合（道路の幅の平均は (8 × 4 + 24) / 5 = 11.2 m）
    return mix(vec3(1.0), mix(vec3(0.70), t, in0) / mix(0.70, 0.96, ra.x * ra.y), w);
}

)" MONTHLY_ICE_GLSL R"(
// 実データの地球。大陸・標高・夜景は NASA のデータ、テクスチャより細かい部分は手続きで補う
// base: 地表の色, specMask: 海の反射, lights: 夜景, 戻り値: 高さと勾配
vec4 earthTex(vec3 p, vec3 o, float ndlG, out vec3 base, out float specMask, out float lights, out float cloud) {
    // 本体座標: X 軸がグリニッジ子午線、Y 軸が北極、東経は -Z 方向
    float lat = mapLat(p);
    float lon = atan(-p.z, p.x);
    vec2 uv = vec2(lon / (2.0 * PI) + 0.5, 0.5 - lat / PI);
    // 経度 ±180° の継ぎ目で微分が跳ばないようにする
    vec2 dx = dFdx(uv), dy = dFdy(uv);
    dx.x -= floor(dx.x + 0.5); dy.x -= floor(dy.x + 0.5);
    vec3 tc = textureGrad(texture0, uv, dx, dy).rgb;
    vec4 td = textureGrad(texture1, uv, dx, dy);
    float ice = td.a;   // 海氷の密接度（海面のうち氷に覆われた割合）
    if (mapInfo2.w > 0.5) {
        // 季節: 12 か月の地表の色（texture3 に 4 列 × 3 行）から今の月の色と 4 月の色の差を足す（雪・緑・乾季）
        vec2 tuv = clamp(uv, vec2(0.001, 0.002), vec2(0.999, 0.998));
        vec2 gx = dx / vec2(4.0, 3.0), gy = dy / vec2(4.0, 3.0);
        float m0 = floor(mapInfo2.z), f = mapInfo2.z - m0;
        int a = int(m0) % 12, b = (a + 1) % 12;
        vec3 ca = textureGrad(texture3, (vec2(float(a % 4), float(a / 4)) + tuv) / vec2(4.0, 3.0), gx, gy).rgb;
        vec3 cb = textureGrad(texture3, (vec2(float(b % 4), float(b / 4)) + tuv) / vec2(4.0, 3.0), gx, gy).rgb;
        vec3 apr = textureGrad(texture3, (vec2(3.0, 0.0) + tuv) / vec2(4.0, 3.0), gx, gy).rgb;
        tc = clamp(tc + mix(ca, cb, f) - apr, 0.0, 1.0);
        ice = monthlyIce(texture3, uv, mapInfo2.z, fw);
    }

    const float R = 6378137.0;   // 起伏の陰影は実際の傾きのまま（強調しない）
    vec3 east = vec3(-sin(lon), 0.0, -cos(lon));
    vec3 north = vec3(-sin(lat) * cos(lon), cos(lat), sin(lat) * sin(lon));
    float hm = earthHeightM(td.r);
    // カメラの周り（1 分角の窓の中）: 細かい標高の勾配。傾き s は細かい山肌の振幅に使う
    vec2 sl;
    float dm, dw = detGradient(p, uv, dx, dy, lat, R, sl, dm), s = length(sl);
    vec3 grad = vec3(0.0);
    if (dw < 1.0) {   // 標高の勾配（中心差分。間隔は 1 テクセルか 1 画素の大きい方）。窓の中では使わないので読まない
        vec2 texel = 1.0 / vec2(textureSize(texture1, 0));
        vec2 st = max(texel, vec2(fw / (2.0 * PI * max(cos(lat), 0.05)), fw / PI));
        float hE = earthHeightM(textureGrad(texture1, uv + vec2(st.x, 0.0), dx, dy).r);
        float hW = earthHeightM(textureGrad(texture1, uv - vec2(st.x, 0.0), dx, dy).r);
        float hN = earthHeightM(textureGrad(texture1, uv - vec2(0.0, st.y), dx, dy).r);
        float hS = earthHeightM(textureGrad(texture1, uv + vec2(0.0, st.y), dx, dy).r);
        float dhdLon = (hE - hW) / (2.0 * st.x) / (2.0 * PI) / R;
        float dhdLat = (hN - hS) / (2.0 * st.y) / PI / R;
        grad = east * dhdLon / max(cos(lat), 0.05) + north * dhdLat;
    }
    if (dw > 0.0) {
        grad = mix(grad, east * sl.x + north * sl.y, dw);
        if (hm > 0.0 || dm > 0.0) hm = mix(hm, dm, dw);
    }

    // 海岸線: ぼかしたマスクの 0.5 を境にし、テクセルより細かい所はノイズで入り組ませる（マスクが 0 か 1 の所、
    // つまり海岸から離れた所はノイズで境を越えないので求めない）。以下の模様も、掛ける重みが 0 の所では求めない
    float coastNoise = td.b > 0.0 && td.b < 1.0 ? fbmL(p, 700.0, 16, 0.55, o + 41.0) : 0.0;
    float m = td.b + coastNoise * 0.22;
    float aa = max(fwidth(m), 0.002);
    float land = smoothstep(0.5 - aa, 0.5 + aa, m);

    // 陸の色: テクスチャ（海の部分は周囲の陸の色で埋めてあるので、海岸でも青が混ざらない）
    vec3 lc = land > 0.0 ? tc * (0.88 + 0.24 * (fbmL(p, 700.0, 9, 0.5, o + 5.0) * 0.5 + 0.5)) : tc;
    // 海の色: 水深で浅瀬を明るく
    float depth = clamp(-hm / 3000.0, 0.0, 1.0);
    vec3 oc = mix(vec3(0.08, 0.24, 0.34), vec3(0.03, 0.07, 0.20), smoothstep(0.0, 0.4, depth));
    if (ice > 0.0 && land < 1.0) {   // 近づくと、密接度の割合だけを氷盤が覆い、残りが水面になる（氷盤の形は手続き）
        // 密な氷には曲がった細い割れ目（リード）、まばらな氷には離れた氷盤。c = 氷盤の割合 × 割れ目を除いた割合
        float k = lodW(900.0), l = max(ice, 0.9), c = clamp(ice / l, 0.002, 0.995);
        if (k > 0.0) {
            float w = 0.44 * (1.0 - l), n = fbmL(p, 900.0, 10, 0.5, o + 47.0) + 0.21 * log(c / (1.0 - c));
            float r = abs(fbmL(p, 420.0, 10, 0.5, o + 53.0));
            ice = mix(ice, smoothstep(-0.06, 0.06, n) * smoothstep(0.6 * w, 1.4 * w + 1e-4, r), k);
        }
    }
    oc = mix(oc, vec3(0.88, 0.91, 0.95), ice);
    base = mix(oc, lc, land);
    specMask = (1.0 - land) * (1.0 - ice);
    g_ice = max(ice * (1.0 - land), whiteness(tc) * land);   // 海氷と、白い陸（氷床・積雪）

    // 夜景: 実データ。近づくと街の明かりの粒に分かれる
    lights = td.g * land > 0.0 ? td.g * land * clamp(1.0 + 1.2 * fbmL(p, 900.0, 12, 0.6, o + 13.0), 0.0, 2.0) : 0.0;
    if (mapInfo2.w > 0.5) {
        // 雲: NASA Blue Marble の雲の分布（texture2）に、画像より細かい筋を手続きで足す
        // 立体の雲（clouds.h）を描く時は、近くの雲をそちらに任せて、遠いほどこの平らな雲に移す
        float cv = textureGrad(texture2, uv, dx, dy).r;
        float ck = cloudVol.x > 0.5 ? smoothstep(CLOUD_NEAR, CLOUD_MID, length(fragWorld) * atmHaze.y) : detail.w;
        float wisp = cv > 0.0 && ck > 0.0 ? fbmL(p, 300.0, 12, 0.55, o + 29.0) : 0.0;
        cloud = smoothstep(0.12, 0.8, cv + wisp * 0.1 * cv) * ck;
    } else {
        cloud = earthClouds(p, o, 0.12);   // 実データの地表が見えるよう少なめ
    }

    // 陸の土地の使われ方（データの色と明かりからの推定）
    float lum = dot(tc, vec3(0.333)), px = fw * R, city = 0.0, farm = 0.0;
    if (land > 0.0 && px < 200.0) {
        // 街は夜の明かりの強い所。畑は、まわり約 300 km に明かりがあり（人の住む地方）、暗い森でも砂・氷でも急な斜面でもない所
        float flat_ = 1.0 - smoothstep(0.06, 0.18, dw * s);
        city = smoothstep(0.45, 0.8, td.g) * flat_ * (1.0 - g_ice);
        farm = smoothstep(0.5, 3.0, textureLod(texture1, uv, 6.0).g * 255.0) * smoothstep(0.11, 0.17, lum)
                                  * (1.0 - smoothstep(0.44, 0.52, lum)) * flat_ * (1.0 - g_ice) * (1.0 - city);
        farm *= smoothstep(0.06, 0.10, tc.r - tc.b) * (1.0 - smoothstep(2500.0, 3500.0, hm));   // 色みの薄い所（雪・岩）と高山を除く
        farm *= smoothstep(25000.0, 40000.0, length(p - vec3(0.142255, 0.477925, 0.866805)) * R);   // ケネディ宇宙センターの周りは湿地の保護区
    }
    // 起伏: データの勾配 + テクセルより細かい山肌（標高が高いほど険しい）
    float rough = (0.03 + 0.3 * clamp(hm / 4000.0, 0.0, 1.0)) / 1400.0;
    vec4 h = vec4(hm / R, grad) * land;
    // 窓の中は 1 分角より細かい山肌（地形の格子の高さと同じ。陰影は画素まで細かく。平らな街と畑は約 100 m・25 m まで）
    vec2 l2;
    float fLo = dw > 0.0 ? mix(detB.y, detD.y, det2Weight(uv, l2)) / (2.0 * PI) : 0.0;
    if (land > 0.0) h += mix(dw < 1.0 ? fbmD(p, 700.0, 18, 0.5, o) * rough : vec4(0.0),
                             dw > 0.0 ? earthBumps(p, s, max(hm, 0.0), fw, fLo, city > 0.5 ? 5 : farm > 0.5 ? 7 : 16, o) : vec4(0.0), dw) * land;
    // 地表の色から素材を推定して細かい起伏を足す（土地被覆の実測ではなく色からの推定）: 森（樹冠 約 8 m と 4 m の凹凸。くぼみは暗い）、白い所は雪と氷（風に沿って伸びた風紋 約 20 m と 5 m）
    if (land > 0.0) {
        float forest = (1.0 - smoothstep(0.16, 0.26, lum)) * smoothstep(-0.03, 0.02, tc.g - tc.r);
        forest *= (1.0 - farm) * (1.0 - city);
        if (city + farm > 0.0) {
            vec4 n = noised(p * (R / 700.0) + o);   // x: 明るさのむら, yz: 地域の境のずれ（1 回の計算で両方に使う）
            n.x -= 0.5;
            // 近くの街は灰色に寄せる（明るさはそのまま。地図の色は粗く、街も周りの緑や土の色が混ざっている）
            float nk = 1.0 - smoothstep(25.0, 200.0, px);
            base = mix(base, dot(base, vec3(0.333)) * vec3(1.03, 1.0, 0.97), 0.65 * nk * city * land);
            bool town = city > 0.5 + 0.8 * n.x;
            base *= mix(vec3(1.0), landPattern(p, lon, n.yz * 250.0, px, town) * (1.0 + nk * 0.26 * n.x * lodW(R / 700.0)),
                        (town ? 1.0 : farm / max(1.0 - city, 0.3)) * land * (1.0 - smoothstep(100.0, 200.0, px)));
        }
        vec4 m = vec4(0.0);
        if (forest > 0.0) {
            vec4 cr = canopy(p, R / 8.0, o * 0.61);
            m += cr * (0.5 * forest);
            // くぼみを暗く、冠の上を明るく。地図の色は樹冠の陰も含めた平均なので、平均の明るさは変えない
            // （canopy の値の平均は 1 段目 0.5、2 段目 0.5 / 2.1 に、遠くで画素より細かくなって消える割合を掛けたもの）
            float w1 = lodW(R / 8.0), cm = 0.5 * w1 + (w1 > 0.0 ? 0.5 * 0.5 / 2.1 * lodW(R / 8.0 * 2.1) : 0.0);
            // 木の種類と林の若さのむら（約 400 m・90 m。値の平均は 0）
            float cl = (vnoise(p * (R / 400.0) + o) - 0.5) * lodW(R / 400.0) + 0.7 * (vnoise(p * (R / 90.0) + o + 3.0) - 0.5) * lodW(R / 90.0);
            base *= mix(vec3(1.0), (1.0 + 0.7 * (cr.x * (R / 8.0) - cm)) * (1.0 + cl * vec3(0.8, 0.55, 0.3)), forest * land);
        }
        if (g_ice > 0.0) {
            vec3 e = cross(vec3(0.0, 1.0, 0.0), p);
            e = length(e) > 1e-3 ? normalize(e) : vec3(1.0, 0.0, 0.0);
            vec3 wa = normalize(e * 0.6 + cross(p, e) * 0.8);
            m += (sastrugi(p, R / 20.0, wa, o + 71.0) * 0.2 + sastrugi(p, R / 5.0, wa, o + 73.0) * 0.3) * g_ice;
        }
        h += m * land;
    }
    if (seaWaves() && land < 1.0) g_shore = smoothstep(0.02, 0.35, textureLod(texture1, uv, 1.5).b);
    // 波（main の seaK）を描く所では、遠くから見る時の細かい凹凸は使わない
    if (land < 1.0 && !(waveInfo.x >= 1.0 && nearOn != 0 && land <= 0.0 && ice <= 0.0 && seaRange() < 25.0)) h += fbmD(p, 20000.0, 14, 0.55, o + 31.0) * (1.5e-6 * (1.0 - land));
    return h;
}

// 環を垂直に見た時の不透明度 1 - exp(-τ)（中心からの距離 km）。土星は Voyager 2 PPS の掩蔽観測
// （assets/saturn_rings.png）、ほかの惑星は起動時に作った表
float ringDensity(float rkm) {
    // 範囲の判定より先に読む（分岐の中で読むと縮小画像の段階が決まらないことがある）
    float u = (rkm - ringInfo.x) / ringInfo.y;
    float v = texture(texture3, vec2(clamp(u, 0.0, 1.0), 0.5)).r;
    return (u <= 0.0 || u >= 1.0) ? 0.0 : v;
}

)" RING_ARC_GLSL R"(
// 他の天体の影（日食・月食・衛星の影）。太陽の視半径を考えて本影と半影を分ける
// red: 大気のある天体の本影の深さ（月食の赤銅色に使う）
float occShadow(vec3 P, vec3 L, out float red) {
    float lit = 1.0;
    red = 0.0;
    for (int i = 0; i < occN; i++) {
        vec3 v = occ[i].xyz - P;
        float t = dot(v, L);
        if (t <= 0.0) continue;
        float sep = length(v - L * t) / t;   // 太陽の中心と天体の中心の角距離
        float ao = abs(occ[i].w) / t;        // 天体の視半径
        float cover = min(1.0, ao * ao / (sunAng * sunAng));
        float k = smoothstep(abs(ao - sunAng), ao + sunAng, sep);
        lit *= mix(1.0 - cover, 1.0, k);
        if (occ[i].w < 0.0) red = max(red, (1.0 - k) * cover);
    }
    return lit;
}

// 実データの月。色は LROC、標高は LOLA。テクスチャより細かいクレーターは手続きで補う
float moonHeightM(vec4 t) { return (t.r * 255.0 * 256.0 + t.a * 255.0) * 0.5 - 10000.0; }
// 地図の標高 m（mapInfo.z が 2 なら 1 m 単位で -32768 m から。凹凸の大きいベスタ・カロン）
float mapHeightM(vec4 t) { return mapInfo.z > 1.5 ? (t.r * 255.0 * 256.0 + t.a * 255.0) - 32768.0 : moonHeightM(t); }

vec4 moonTex(vec3 p, vec3 o, out vec3 base) {
    g_ray = 0.0;
    // 本体座標: X 軸が経度 0°（地球を向く側）、Y 軸が北極、東経は -Z 方向
    float lat = mapLat(p);
    float lon = atan(-p.z, p.x);
    vec2 uv = vec2(lon / (2.0 * PI) + 0.5, 0.5 - lat / PI);
    vec2 dx = dFdx(uv), dy = dFdy(uv);
    dx.x -= floor(dx.x + 0.5); dy.x -= floor(dy.x + 0.5);
    // 地図の色（NASA SVS CGI Moon Kit。LROC WAC の Hapke 正規化モザイクを、見た目に合わせて調整したもの）の明暗差はそのまま。
    // 1.062 倍は、以前の明暗差の強調（1.3 乗して 1.25 倍）と面積の平均の明るさをそろえる値
    vec3 raw = textureGrad(texture0, uv, dx, dy).rgb, tc = raw * 1.062;

    vec2 texel = 1.0 / vec2(textureSize(texture1, 0));
    vec2 st = max(texel, vec2(fw / (2.0 * PI * max(cos(lat), 0.05)), fw / PI));
    float hE = moonHeightM(textureGrad(texture1, uv + vec2(st.x, 0.0), dx, dy));
    float hW = moonHeightM(textureGrad(texture1, uv - vec2(st.x, 0.0), dx, dy));
    float hN = moonHeightM(textureGrad(texture1, uv - vec2(0.0, st.y), dx, dy));
    float hS = moonHeightM(textureGrad(texture1, uv + vec2(0.0, st.y), dx, dy));
    float hm = moonHeightM(textureGrad(texture1, uv, dx, dy));
    const float R = 1737400.0;   // 起伏の陰影は実際の傾きのまま（強調しない。地球と同じ）
    float dhdLon = (hE - hW) / (2.0 * st.x) / (2.0 * PI) / R;
    float dhdLat = (hN - hS) / (2.0 * st.y) / PI / R;
    vec3 east = vec3(-sin(lon), 0.0, -cos(lon));
    vec3 north = vec3(-sin(lat) * cos(lon), cos(lat), sin(lat) * sin(lon));
    vec3 grad = east * dhdLon / max(cos(lat), 0.05) + north * dhdLat;
    if (poleK(lat) > 0.0) {   // 極の近く（poleK）
        vec3 t1, t2;
        poleTangents(p, t1, t2);
        float s = max(PI * texel.y, fw), lod = log2(s / (PI * texel.y));
        float a = moonHeightM(textureLod(texture1, mapUV(p + t1 * s), lod)) - moonHeightM(textureLod(texture1, mapUV(p - t1 * s), lod));
        float b = moonHeightM(textureLod(texture1, mapUV(p + t2 * s), lod)) - moonHeightM(textureLod(texture1, mapUV(p - t2 * s), lod));
        grad = mix(grad, (t1 * a + t2 * b) / (2.0 * s * R), poleK(lat));
    }
    // カメラの周り（16 ピクセル/度の窓の中）: 細かい標高
    vec2 sl;
    float hd, dw = detGradient(p, uv, dx, dy, lat, R, sl, hd);
    if (dw > 0.0) {
        grad = mix(grad, east * sl.x + north * sl.y, dw);
        hm = mix(hm, hd, dw);
    }
    polarGradient(p, fw, R, grad, hm);   // 極の細かい標高

    // 海（暗い所）はクレーターが少なく平ら
    float dark = moonDark(raw);
    vec4 C = fineCraters(p, mix(0.55, 0.2, dark), o, 0.0);
    vec4 T = fineBumps(p, o) * (mix(0.004, 0.0015, dark) / 260.0);
    base = tc * (0.92 + 0.16 * (fbmL(p, 900.0, 16, 0.5, o + 5.0) * 0.5 + 0.5)) * (1.0 + g_ray * 0.35);
    // 岩塊: Diviner の岩の多さ（地表を 1 m ほどより大きな岩が覆う割合）だけ置く。直径 1〜12 m。新しい岩は砂より明るい
    vec4 Bk = vec4(0.0);
    if (mapInfo2.w > 0.5) {
        float ra = pow(textureGrad(texture2, uv, dx, dy).r, 2.0) * 0.5;
        float k = 1.0 - siteFlat();
        if (k > 0.0) Bk = boulders(p, R / 20.0, ra, 0.6, o * 0.53) * k;
        base *= 1.0 + 0.2 * k * step(1e-10, Bk.x);
    }
    return vec4(hm / R, grad) + C + T + Bk;
}

// 探査機の画像による地図のある天体（水星・火星・ケレス・ベスタ・衛星・冥王星など）。月と同じ並びの地図を貼る。
// 色は天体の色に合わせて明るさをそろえ、撮影されていない所は手続き的な表面にする。
// 細かい起伏は手続き的に足す（撮影された範囲では大きなクレーターを作らず、地図の模様と食い違わないようにする）
// 地図の色: 地図の 1 画素が画面の 1 画素より大きく写る近さでは、双線形補間だと画素の境目で明るさの傾きが折れて
// 四角いモザイクに見えるので、Catmull-Rom の 3 次補間（双線形の 9 回の読み出しで求める）に切り替える
vec3 mapColor(vec2 uv, vec2 dx, vec2 dy) {
    vec2 ts = vec2(textureSize(texture0, 0));
    vec3 c = textureGrad(texture0, uv, dx, dy).rgb;
    float k = 1.0 - smoothstep(0.5, 1.0, max(length(dx * ts), length(dy * ts)));
    if (k <= 0.0) return c;
    vec2 sp = uv * ts;
    vec2 t1 = floor(sp - 0.5) + 0.5, f = sp - t1;
    vec2 w0 = f * (-0.5 + f * (1.0 - 0.5 * f)), w1 = 1.0 + f * f * (-2.5 + 1.5 * f);
    vec2 w2 = f * (0.5 + f * (2.0 - 1.5 * f)), w3 = f * f * (-0.5 + 0.5 * f);
    vec2 w12 = w1 + w2;
    vec2 a = (t1 - 1.0) / ts, b = (t1 + w2 / w12) / ts, e = (t1 + 2.0) / ts;
    vec3 r = (textureLod(texture0, vec2(a.x, a.y), 0.0).rgb * w0.x + textureLod(texture0, vec2(b.x, a.y), 0.0).rgb * w12.x
            + textureLod(texture0, vec2(e.x, a.y), 0.0).rgb * w3.x) * w0.y
           + (textureLod(texture0, vec2(a.x, b.y), 0.0).rgb * w0.x + textureLod(texture0, vec2(b.x, b.y), 0.0).rgb * w12.x
            + textureLod(texture0, vec2(e.x, b.y), 0.0).rgb * w3.x) * w12.y
           + (textureLod(texture0, vec2(a.x, e.y), 0.0).rgb * w0.x + textureLod(texture0, vec2(b.x, e.y), 0.0).rgb * w12.x
            + textureLod(texture0, vec2(e.x, e.y), 0.0).rgb * w3.x) * w3.y;
    return mix(c, clamp(r, 0.0, 1.0), k);
}

vec4 mapTex(vec3 p, vec3 o, out vec3 base) {
    g_ray = 0.0;
    float lat = mapLat(p);
    float lon = atan(-p.z, p.x);
    vec2 uv = vec2(lon / (2.0 * PI) + 0.5, 0.5 - lat / PI);
    vec2 dx = dFdx(uv), dy = dFdy(uv);
    dx.x -= floor(dx.x + 0.5); dy.x -= floor(dy.x + 0.5);
    vec3 tc = mapColor(uv, dx, dy);
    float cov = textureGrad(texture2, uv, dx, dy).r;
    // 手続き的な表面は撮影されていない所（cov < 1）か、明暗を手続き的に塗り分ける天体だけ、地図の細かい起伏は撮影
    // された所（cov > 0）だけ求める（混ぜる重みが 0 の側は結果に効かない。火星などほぼ全体が撮影された天体で重い rocky を省く）
    vec3 pb = vec3(0.0);
    vec4 ph = vec4(0.0);
    if (cov < 1.0 || mapInfo.y > 1.5) ph = rocky(p, MAP_STYLE, o, pb);
    float L1 = dot(color1, vec3(0.333));
    vec3 mb;
    if (mapInfo.y > 1.5) mb = pb * tc.r * mapInfo.x;          // 模様だけ（明暗は手続き的な塗り分け）
    else if (mapInfo.y > 0.5) mb = color1 * tc.r * mapInfo.x;  // 白黒: 天体の色で着色
    else mb = tc * L1 * mapInfo.x;                             // カラー: 明るさだけ天体に合わせる
    bool mars = MAP_STYLE == 3;
    // 火星: TES の夜の熱慣性から素材を見分け、細かい起伏を足す。熱慣性が低い所は細かい塵が積もって小さな凹凸が埋まり、
    // 高い所は岩・岩盤（岩塊 直径 1〜12 m）。砂の波（さざ波 波長 25 m・砂丘 300 m）は、観測で砂丘地帯と分かっている所
    // （USGS の砂丘データベース。地図のアルファ）だけ（熱慣性が中ほどでも、砂とは限らず固まった地面のことも多い）。
    // 砂丘は動いて新しいので、小さなクレーターは描かない。クレーターは塵・砂で埋まり削られて、ほとんどが浅く崩れている
    // （craterFresh）。極冠は表面が若くクレーターがほとんど無い。
    // 崖（cliffWall）は岩がむき出し: クレーターは崩れて残らず、塵も積もらず、岩塊（崩れた岩くず）が多い
    vec4 mat = vec4(0.0), C = vec4(0.0);
    float dust = 0.0, sand = 0.0, rock = 0.0, R = mapInfo.w * 1000.0;
    g_floor = 0.0;
    vec2 sl = vec2(0.0);   // カメラの周り（火星の 32 ピクセル/度の窓の中）の細かい標高 hd と勾配 sl
    float hd = 0.0, dw = mapInfo.z > 0.5 ? detGradient(p, uv, dx, dy, lat, R, sl, hd) : 0.0;
    float cs = length(sl), cliff = mars ? cliffWall(cs) * dw : 0.0;
    if (mars) {
        g_ice = whiteness(tc) * smoothstep(55.0, 65.0, abs(degrees(lat)));   // 極冠: 白い所（緯度 60° より極側）
        if (mapInfo2.w > 0.5) {
            vec2 tm = textureGrad(texture3, uv, dx, dy).ra;
            float ti = 20.0 * pow(125.0, tm.x);
            dust = 1.0 - smoothstep(120.0, 220.0, ti);
            sand = smoothstep(0.1, 0.5, tm.y) * (1.0 - g_ice);
            rock = smoothstep(350.0, 700.0, ti) * (1.0 - sand);   // 砂丘の砂は岩を覆う
        }
        dust *= 1.0 - cliff;
        rock = max(rock, 0.4 * cliff * (1.0 - sand));
    }
    // 地図の画素の明るさ（地図の平均を 1）。ガニメデの明るい溝状地形（約 20 億年）は暗い地域（約 40 億年）よりクレーターが
    // 半分ほど（頂点の高さには入れない。ガニメデは標高データが無く地形の格子を作らない）
    int st = MAP_STYLE;
    float rel = dot(tc, vec3(0.333)) * mapInfo.x, kC0 = mapCraterK(st, p, o), kC = kC0;
    if (st == 6) kC *= 1.0 - 0.55 * smoothstep(0.95, 1.25, rel);
    if (cov > 0.0) C = fineCraters(p, 0.35 * kC, o, craterWorn(st)) * (1.0 - g_ice) * (1.0 - sand) * (1.0 - cliff);
    vec4 Tn = fineBumps(p, o);
    if (mars) {
        // 地図（1 画素 約 5 km）より細かい明るさのむら mot（値はどれも HiRISE などの画像の見た目からの目安）:
        //  - 暗い砂の吹きだまり: 低い所（手続きの起伏の谷）にたまる、風下へ伸びた斑（濃い所で周りの 0.8 倍）。
        //    塵の積もった所には無い
        //  - 崩れたクレーターの埋まった底: 暗い砂がたまる（0.75 倍。平均では 0.2% ほど）
        //  - 岩塊: 玄武岩で周りより暗い（0.82 倍。岩の多い所で地表の 9% ほどを覆い、平均では 1.6% ほど）
        //  - ゆるやかなむら ±8%
        //  - 崖: むき出しの岩で 0.9 倍。地層ごとに ±12% の縞
        // 地図の画素の平均の明るさが変わらないよう、斑・底・岩塊の分は割り戻す（画素より細かくなって消える遠くでは割り戻さない）。
        // 砂丘の砂の暗さは地図の色に入っている（砂丘地帯の地図は色の地図より粗いので、地図より細かい明暗にはならない）
        float Rm = R;
        float bc = 0.12 * rock * (1.0 - g_ice);
        if (rock > 0.0) mat = boulders(p, Rm / 20.0, bc, 0.6, o * 0.53);
        float bare = (1.0 - dust) * (1.0 - g_ice);
        // 風の向き wd に約 4 倍伸びた形で、縁はなだらかに薄れる。平均の割合 0.152 は同じ式を乱数で 20 万点数えた値
        vec3 wd = normalize(mix(vec3(0.8, 0.15, 0.58), vec3(0.45, 0.3, 0.84), vnoise(p * 9.0 + o)));
        float drift = smoothstep(0.05, 0.7, fbmL(p - wd * (0.75 * dot(p, wd)), 9000.0, 12, 0.5, o + 71.0) * 0.6 - Tn.x * 0.5) * bare;
        float mot = (1.0 - 0.2 * drift) / (1.0 - 0.2 * 0.152 * bare * lodW(9000.0));
        float fm = cov > 0.0 ? 0.25 * (1.0 - g_ice) * craterFloorMean(0.35 * kC, 260.0, craterWorn(st)) : 0.0;
        mot *= (1.0 - 0.25 * clamp(g_floor, 0.0, 1.0) * (1.0 - g_ice)) / (1.0 - fm);
        mot *= (1.0 - 0.18 * step(1e-10, mat.x)) / (1.0 - 0.18 * (rock > 0.0 ? bouldersArea(Rm / 20.0, bc) : 0.0));
        if (sand > 0.0) mat += sandRipples(p, 6.2832 * Rm / 25.0, 0.1, o + 61.0) * sand;
        mot *= 1.0 + 0.08 * fbmL(p, 2000.0, 14, 0.55, o + 83.0);
        if (cliff > 0.0) {   // 地層の縞（隣の層と境目の 2 割でなじませる。段と同じく細かすぎる所は消す）
            float t = strataT(hd, p, o), i = floor(t);
            float b = mix(hash1(ivec3(int(i), 17, 29)), hash1(ivec3(int(i) + 1, 17, 29)), smoothstep(0.8, 1.0, t - i));
            mot *= (1.0 - 0.1 * cliff) * (1.0 + strataK(cs, fw * R) * dw * (0.24 * b - 0.12));
        }
        mot = mix(mot, 1.0, g_ice);
        // 火星の地図（Viking MDIM 2.1 に NASA Ames が色を付けたもの）は暗い地域が青灰色に塗られているので、色合いだけを明るさに
        // 応じた反射スペクトルの目安に置き換える（反射率の比 赤:緑:青 は明るい塵 1 : 0.55 : 0.29、暗い砂 1 : 0.73 : 0.55。Mars
        // Pathfinder・ローバーのパノラマカメラなどの観測の概数。地図と同じ画面の色の値（sRGB、およそ 1/2.2 乗）に直して使う）。
        // 明るさ（3 色の平均）は地図の値に細かいむらを掛けたもの。極冠の氷は変えない
        vec3 hue = mix(vec3(1.0, 0.87, 0.76), vec3(1.0, 0.76, 0.57), smoothstep(0.6, 1.1, dot(tc, vec3(0.333)) * mapInfo.x * mot));
        mb = mix(hue * (dot(mb, vec3(0.333)) * mot / dot(hue, vec3(0.333))), mb, g_ice);
    } else if (cov > 0.0) mat = bodyRelief(p, st, o, R, rel, lat, lon, kC0);
    vec4 fine = vec4(0.0);
    if (cov > 0.0) fine = (C + Tn * (0.003 / 260.0)) * (1.0 - 0.6 * dust) + mat;
    vec4 h = mix(ph, fine, cov);
    if (mapInfo.z > 0.5) {
        vec2 texel = 1.0 / vec2(textureSize(texture1, 0));
        vec2 st = max(texel, vec2(fw / (2.0 * PI * max(cos(lat), 0.05)), fw / PI));
        float hE = mapHeightM(textureGrad(texture1, uv + vec2(st.x, 0.0), dx, dy));
        float hW = mapHeightM(textureGrad(texture1, uv - vec2(st.x, 0.0), dx, dy));
        float hN = mapHeightM(textureGrad(texture1, uv - vec2(0.0, st.y), dx, dy));
        float hS = mapHeightM(textureGrad(texture1, uv + vec2(0.0, st.y), dx, dy));
        float hm = mapHeightM(textureGrad(texture1, uv, dx, dy));
        float dhdLon = (hE - hW) / (2.0 * st.x) / (2.0 * PI) / R;
        float dhdLat = (hN - hS) / (2.0 * st.y) / PI / R;
        vec3 east = vec3(-sin(lon), 0.0, -cos(lon));
        vec3 north = vec3(-sin(lat) * cos(lon), cos(lat), sin(lat) * sin(lon));
        vec3 grad = east * dhdLon / max(cos(lat), 0.05) + north * dhdLat;
        if (poleK(lat) > 0.0) {   // 極の近く（poleK）
            vec3 t1, t2;
            poleTangents(p, t1, t2);
            float s = max(PI * texel.y, fw), lod = log2(s / (PI * texel.y));
            float a = mapHeightM(textureLod(texture1, mapUV(p + t1 * s), lod)) - mapHeightM(textureLod(texture1, mapUV(p - t1 * s), lod));
            float b = mapHeightM(textureLod(texture1, mapUV(p + t2 * s), lod)) - mapHeightM(textureLod(texture1, mapUV(p - t2 * s), lod));
            grad = mix(grad, (t1 * a + t2 * b) / (2.0 * s * R), poleK(lat));
        }
        if (dw > 0.0) {
            grad = mix(grad, east * sl.x + north * sl.y, dw);
            hm = mix(hm, hd, dw);
        }
        polarGradient(p, fw, R, grad, hm);   // 極の細かい標高
        if (cliff > 0.0) {   // 火星の崖: 地層の段（頂点の bodyHeight と同じ）と尾根・溝
            float k = strataK(cs, fw * R) * dw, t = strataT(hm, p, o), dd, st = strataStep(t, dd);
            h += vec4(k * STRATA_M / R * (st - t), 0.0, 0.0, 0.0) + cov * cliffRidgeA(cs) * dw * ridgeD(p, 1200.0, 7, 0.5, o + 43.0);
            grad *= 1.0 + k * (dd - 1.0);
        }
        h += vec4(hm / R, grad);
    }
    base = mix(pb, mb, cov) * (0.94 + 0.12 * (fbmL(p, 900.0, 16, 0.5, o + 5.0) * 0.5 + 0.5));
    if (mapInfo2.z > 0.5) {   // 液体の湖・海: 平らで暗い（光の映り込みは照明のところで）
        g_liquid = textureGrad(texture2, uv, dx, dy).a;
        h = mix(h, vec4(h.x, 0.0, 0.0, 0.0), g_liquid);
        base = mix(base, vec3(0.02), g_liquid);
    }
    return h;
}

// 地図のあるガス惑星（木星・土星）: 雲の模様を貼る。撮影されていない所は手続き的な雲。地図は mapInfo2.y だけ回す（大赤斑を今の経度に合わせる）
vec3 gasMap(vec3 p, vec3 o) {
    vec3 pb = gas(p, MAP_STYLE, o);
    float lat = mapLat(p);
    float lon = atan(-p.z, p.x) + mapInfo2.y;
    vec2 uv = vec2(lon / (2.0 * PI) + 0.5, 0.5 - lat / PI);
    vec2 dx = dFdx(uv), dy = dFdy(uv);
    dx.x -= floor(dx.x + 0.5); dy.x -= floor(dy.x + 0.5);
    vec3 tc = textureGrad(texture0, uv, dx, dy).rgb;
    float cov = textureGrad(texture2, uv, dx, dy).r;
    return mix(pb, tc * dot(color1, vec3(0.333)) * mapInfo.x, cov);
}

// ---------------------------------------------------------------- 太陽
// 温度 T の黒体の明るさと、温度 Tref の黒体の明るさの比（R・G・B の代表の波長 610・550・465 nm）
vec3 planckRatio(float T, float Tref) {
    const vec3 X = vec3(23587.0, 26160.0, 30942.0);   // hc / (λ k)（K）
    return (exp(X / Tref) - 1.0) / (exp(X / T) - 1.0);
}
// 周辺減光（中心を 1）: 灰色大気の近似（深さ τ の温度 T⁴ = ¾ Teff⁴ (τ + ⅔)、見える明るさは τ = μ の黒体。エディントン・バービエ）。
// 縁は 550 nm で中心の 33%（観測は 30%。Allen's Astrophysical Quantities）、青ほど暗く赤ほど明るい（縁が赤みを帯びる）
vec3 limbDark(float mu) {
    const float Teff = 5772.0;
    return planckRatio(Teff * pow(0.75 * (mu + 2.0 / 3.0), 0.25), Teff * pow(1.25, 0.25));
}
// 粒状斑: 対流の粒（直径 1,000〜1,500 km）。明るい粒と、間の暗い筋。明るさの差は 1 割ほど（標準偏差）。画素より細かい間は
// 平均の明るさにならす（見分けられない。1 AU からは円盤の 1/1,400 ほど）。値は平均 0
float granulation(vec3 p, vec3 o) {
    const float F = 530.0;   // 単位球あたりの粒の間隔の数（太陽の半径 695,700 km / 約 1,300 km）
    float w = lodW(F);
    if (w <= 0.0) return 0.0;
    vec3 q = p * F + o;
    // 境目を曲げる（直線の多角形にしない）。ノイズの勾配の向きへずらす
    q += noised(q * 0.6).yzw * 0.24;
    q += noised(q * 2.3 + 3.0).yzw * 0.09 * lodW(F * 2.5);
    vec3 fl = floor(q);
    ivec3 c = ivec3(fl);
    vec3 f = q - fl;
    float d1 = 9.0, d2 = 9.0, id = 0.0;
    for (int z = -1; z <= 1; z++)
        for (int y = -1; y <= 1; y++)
            for (int x = -1; x <= 1; x++) {
                ivec3 cc = c + ivec3(x, y, z);
                vec3 pt = vec3(x, y, z) + vec3(hash1(cc), hash1(cc + ivec3(17, 3, 5)), hash1(cc + ivec3(7, 29, 11)));
                float d = length(pt - f);
                if (d < d1) {
                    d2 = d1;
                    d1 = d;
                    id = hash1(cc + ivec3(3, 31, 7));
                } else if (d < d2) d2 = d;
            }
    // 粒は中心ほど明るく、明るさは粒ごとに違う。粒の縁はなだらかに暗い筋へ落ちる（DKIST・ひのでの画像の見た目からの目安）。
    // 筋は画素より細くならないように遠くほど太く淡くする（k）。粒の中の細かいむらは、見分けられる時だけ
    float W = clamp(1.2 * F * fw, 0.18, 0.6), k = (W - 0.18) / 0.42;
    float dark = 0.6 + 0.22 * k, cell = 0.9 + 0.25 * id - 0.15 * d1;
    cell += 0.10 * lodW(F * 6.0) * (vnoise(q * 4.0 + 5.0) * 2.0 - 1.0);
    float g = mix(dark, cell, smoothstep(0.0, W, d2 - d1));
    // 平均（k の 2 次式）と標準偏差（k = 0 で 0.149）は、同じ式を乱数で 6 万点数えた値。平均 0・標準偏差 0.1 に
    return w * (g - (0.8458 + k * (0.1335 * k - 0.1183))) * 0.67;
}
// 黒点の形（セルの中の位置 d、半影の半径の目安 r、amp: 縁のいびつさ）。pen: 半影の割合、umb: 本影の割合、fil: 半影の筋 -1..1。
// 半影は中心から外へ向かう細い筋の集まりで、縁はほつれる。本影は半影と別のいびつな形で、中心から少しずれる。F: セルの細かさ
// 縁のゆがみは、向きごとの波の重ね合わせ（ノイズより式が軽く、シェーダの準備が短い）
float spotWave(vec3 u, vec3 sd) {
    vec3 a = sin(u * 3.1 + sd + 1.7 * sin(u.yzx * 2.3 + sd.zxy)), b = sin(u.zxy * 7.3 + sd.yzx + 1.3 * a);
    return (a.x + a.y + a.z) * 0.33 + (b.x + b.y + b.z) * 0.13;
}
void spotShape(vec3 d, float r, float rnd, float amp, float F, out float pen, out float umb, out float fil) {
    vec3 sd = vec3(rnd * 50.0, rnd * 83.0, rnd * 31.0), dir = normalize(d + vec3(1e-6));
    float x = length(d) / r;
    fil = (vnoise(dir * 26.0 + sd + x * 2.5) - 0.5) * 2.2 * lodW(26.0 * F / r);
    pen = 1.0 - smoothstep(0.86, 1.0, x / (1.0 + amp * spotWave(dir, sd)) + 0.12 * fil);
    vec3 du = d / r - (fract(sd * 7.31) - 0.5) * 0.4 * amp;
    float eu = 0.42 * (1.0 + 1.2 * amp * spotWave(normalize(du + vec3(1e-6)), sd + 20.0));
    umb = pen * (1.0 - smoothstep(eu - 0.04, eu + 0.04, length(du) + 0.035 * fil));
}
// 恒星の表面。surf: 0 太陽型, 1 赤色矮星, 2 高温の星, 3 白色矮星, 4 褐色矮星, 5 速く自転する高温の星。flare: 整数部がフレアの通し番号、小数部が明るさ
vec3 sun(vec3 p, float mu, vec3 o, int surf, float flare) {
    if (surf == 4) {
        // 褐色矮星: 木星のような雲の帯と、明るさの変化から分かっている濃淡のまだらな雲（自ら弱く光る）
        float warp = fbmL(p * vec3(1.0, 3.5, 1.0), 2.5, 6, 0.55, o);
        float y = p.y + warp * 0.05;
        float band = sin(y * 9.0 * PI) * 0.5 + 0.5;
        float patchy = fbmL(p * vec3(1.0, 2.2, 1.0), 5.0, 6, 0.5, o + 4.0);
        float fine = fbmL(p * vec3(1.0, 2.5, 1.0), 24.0, 10, 0.55, o + 9.0);
        vec3 c = mix(color2 * 0.45, color1 * 1.2, clamp(0.3 + band * 0.45 + patchy * 0.8, 0.0, 1.0)) * (1.0 + fine * 0.1);
        return c * (0.35 + 0.65 * pow(mu, 0.6));
    }
    if (surf == 2 || surf == 3 || surf == 5) {
        // 高温の星・白色矮星: 対流による粒状斑がほとんどなく、なめらか。白色矮星は周辺減光が弱く、縁まで青白い
        float g = fbmL(p, 20.0, 6, 0.5, o);
        vec3 c = mix(color2, color1, clamp(0.85 + g * 0.08, 0.0, 1.0));
        float limb = surf == 3 ? 0.75 + 0.25 * pow(mu, 0.5) : 0.5 + 0.5 * pow(mu, 0.5);
        c *= limb * (surf == 3 ? vec3(0.92 + 0.08 * mu, 0.96 + 0.04 * mu, 1.05) : vec3(1.0));
        if (surf == 5) {
            // 重力減光: 速い自転で赤道がふくらみ、重力が弱い赤道は冷たく暗く（アルタイルは約 6,900 K）、極は熱く明るく
            // 青白い（約 8,700 K）。明るさは温度の 4 乗で、赤道は極の 4 割ほど（Monnier et al. 2007 の干渉計の像）
            float w = pow(abs(p.y), 1.5);
            c *= mix(vec3(1.0, 0.88, 0.74) * 0.62, vec3(0.95, 1.02, 1.15) * 1.2, w);
        }
        return c;
    }
    // 太陽型・赤色矮星（対流のある星）: 一様な色に粒状斑（周辺ほど弱い）。超粒状斑は普通の光では見えない
    vec3 c = color1 * (1.0 + granulation(p, o) * (0.4 + 0.6 * mu));
    // 黒点: 大きさの違う 2 段の格子のうち、一番近い黒点を描く。形（spotShape）は太陽型と赤色矮星で共通（式を 1 か所だけにして、
    // シェーダの準備の時間を延ばさない）
    bool cyc = sunInfo.x >= 0.0, dwarf = surf == 1;
    float dens = dwarf ? 0.4 : cyc ? 0.5 * sunInfo.x : 0.35, best = 9.0, r = 1.0, rnd = 0.0, F = 1.0;
    vec3 d = vec3(0.0);
    for (int k = 0; k < 2 && dens >= 0.003; k++) {
        vec3 dk; float rk, sk, Fk = dwarf ? 2.2 + 2.0 * float(k) : 9.0 * float(k + 1);
        if (cellSpot(p, Fk, dens, o + float(k) * (dwarf ? 4.1 : 5.3), dwarf ? 0.18 : 0.06, dwarf ? 0.4 : 0.2, dk, rk, sk) && length(dk) / rk < best) {
            best = length(dk) / rk; d = dk; r = rk; rnd = sk; F = Fk;
        }
    }
    float lat = degrees(atan(abs(p.y), length(p.xz)));
    if (best < 1.7) {
        float pen, umb, fil, belt = 1.0;
        spotShape(d, r, rnd, dwarf ? 0.45 : 0.3, F, pen, umb, fil);
        // 温度と明るさ（黒体の比）: 太陽は表面 5,772 K、半影 約 5,450 K、本影 約 4,000 K。赤色矮星の黒点は表面より 100〜250 K 低い（目安）
        vec3 pc = dwarf ? planckRatio(2900.0, 3000.0) : planckRatio(5450.0, 5772.0);
        vec3 uc = dwarf ? planckRatio(2750.0, 3000.0) : planckRatio(4000.0, 5772.0);
        if (!dwarf) {
            // 太陽は低緯度帯だけ。活動周期に合わせて数と緯度が変わる（周期の初めは高い緯度、終わりは赤道近く）
            belt = cyc ? exp(-pow((lat - sunInfo.y) / sunInfo.z, 2.0))
                       : smoothstep(0.08, 0.15, abs(p.y)) * (1.0 - smoothstep(0.45, 0.55, abs(p.y)));
            // 群れの小さな黒点（半影の無い小黒点）: 大きな黒点の東か西の側に並ぶ
            vec3 east = normalize(vec3(p.z, 0.0, -p.x) + vec3(1e-6)), north = cross(p, east);
            float wob = 1.0 + 0.4 * spotWave(d / r * 4.0, vec3(rnd * 40.0));
            for (int j = 0; j < 5; j++) {
                vec4 h = fract(rnd * vec4(61.7, 137.3, 211.9, 0.0) + float(j) * vec4(0.618, 0.755, 0.570, 0.0));
                float an = (h.x - 0.5) * 1.6 + (rnd < 0.5 ? 0.0 : PI);
                vec3 q = d / r - (east * cos(an) + north * sin(an)) * (1.15 + 0.3 * h.y);
                umb = max(umb, 1.0 - smoothstep(0.75, 1.0, length(q) / ((0.06 + 0.14 * h.z * h.z) * wob)));
            }
        }
        c = mix(c, color1 * pc * (1.0 + (dwarf ? 0.12 : 0.3) * fil), pen * belt);
        c = mix(c, color1 * uc, umb * belt);
    }
    if (dwarf) {   // 赤色矮星: 極のまわりにも黒点の帽子がある
        float cap = smoothstep(0.78, 0.9, abs(p.y) + 0.06 * (vnoise(p * 8.0 + o + 9.0) * 2.0 + vnoise(p * 21.0 + o + 9.0) - 1.5));
        c = mix(c, color1 * planckRatio(2800.0, 3000.0), cap);
    }
    // 白斑: 黒点の帯に多く、周辺部でだけ見える（普通の光での明るさの差は縁の近くで 1〜2 割）
    float facBelt = cyc ? exp(-pow((lat - sunInfo.y) / (sunInfo.z * 1.5), 2.0)) : 1.0 - smoothstep(25.0, 40.0, lat);
    float fac = smoothstep(0.2, 0.55, fbmL(p, 18.0, 5, 0.5, o + 7.0)) * pow(1.0 - mu, 2.0) * facBelt * (cyc ? 0.3 + 0.7 * min(1.0, sunInfo.x) : 1.0);
    c *= 1.0 + fac * 0.2;
    c *= limbDark(mu);
    if (flare > 0.0) {
        // フレア: 低〜中緯度の 1 か所が青白く強く光り、まわりに 2 本の光の帯（フレアリボン）が伸びる
        int n = int(flare);
        float a = fract(flare);
        float lon = hash1(ivec3(n, 17, 3)) * 6.2832, lat = (hash1(ivec3(n, 5, 11)) - 0.5) * 1.6;
        vec3 fc = vec3(cos(lat) * cos(lon), sin(lat), cos(lat) * sin(lon));
        vec3 side = normalize(cross(fc, vec3(0.0, 1.0, 0.0)));
        vec3 q = p - fc * dot(p, fc);
        float u = dot(q, side), v = length(q - side * u);
        float core = exp(-dot(p - fc, p - fc) / 0.004);
        float ribbon = exp(-pow((v - 0.035) / 0.012, 2.0)) * exp(-u * u / 0.006) * (0.6 + 0.6 * (vnoise(p * 80.0 + o + float(n)) * 2.0 - 1.0));
        c += vec3(1.3, 1.4, 1.7) * a * (core * 2.5 + ribbon * 1.2) * step(0.0, dot(p, fc));
    }
    return c;
}

// ドップラー効果（光速に近い時）: 進む向きの前方は青く明るく、後方は赤く暗く（背景の星と同じ見た目の近似）
vec3 doppler(vec3 c) {
    if (relBeta <= 0.0) return c;
    float ct = dot(normalize(fragWorld), relDir), ct2 = (ct + relBeta) / (1.0 + relBeta * ct);
    float D = sqrt(1.0 - relBeta * relBeta) / (1.0 - relBeta * ct2);
    float kb = clamp((D - 1.0) * 0.5, 0.0, 0.85), kr = clamp((1.0 - D) * 1.5, 0.0, 1.0);
    vec3 blue = mix(c, vec3(0.59, 0.75, 1.0) * max(max(c.r, c.g), c.b), kb);
    return mix(blue, vec3(1.0, 0.35, 0.24) * dot(c, vec3(0.333)), kr) * min(1.0, D * D * D);
}

// 波のむらの層 i の値と、模様の 2 つの軸での勾配
// 平面の値ノイズ（短い波は 1 画素で何層も求めるので、立体のものの半分以下の計算で済ませる）
vec3 waveNoise(int i, vec2 x) {
    vec2 q = vec2(dot(waveL[i].xy, x), dot(waveL[i].zw, x)) + waveF[i], fl = floor(q), w = q - fl;
    uvec2 c = uvec2(ivec2(fl) + waveI[i]) * uvec2(1597334677u, 3812015801u), d = c + uvec2(1597334677u, 3812015801u);
    uvec4 h = uvec4(c.x ^ c.y, d.x ^ c.y, c.x ^ d.y, d.x ^ d.y);
    h = (h ^ (h >> 15u)) * 2246822519u;
    h ^= h >> 13u;
    vec4 v = vec4(h & 0xffffu) / 65535.0;
    vec2 u = w * w * (3.0 - 2.0 * w), du = 6.0 * w * (1.0 - w);
    float k1 = v.y - v.x, k2 = v.z - v.x, k3 = v.x - v.y - v.z + v.w;
    return vec3(v.x + k1 * u.x + k2 * u.y + k3 * u.x * u.y, du * vec2(k1 + k3 * u.y, k2 + k3 * u.x));
}

void main() {
    int kind = int(params.x + 0.5);
    int style = int(detail.x + 0.5);
    vec3 V = normalize(-fragWorld);

    if (cloudVol.x > 1.5) {   // 手前の厚い雲に完全に隠れる地面は計算しない（重ねる時に使う 3×3 画素がどれも不透明で、雲が十分手前の時）
        vec2 sz = vec2(textureSize(texture8, 0)), q = gl_FragCoord.xy * 0.5;
        if (textureLod(texture8, (q - 0.75) / sz, 0.0).g + textureLod(texture8, (q + 0.75) / sz, 0.0).g
          + textureLod(texture8, (q + vec2(0.75, -0.75)) / sz, 0.0).g + textureLod(texture8, (q + vec2(-0.75, 0.75)) / sz, 0.0).g > 3.9999) {
            vec4 c = texelFetch(texture8, ivec2(q), 0);
            if (0.02 * exp2((c.b * 255.0 + c.a) / 255.0 * 13.0) * 1.2 + 0.3 < length(fragWorld) * atmHaze.y) {
                finalColor = vec4(0.8, 0.8, 0.8, 1.0);
                return;
            }
        }
    }

    if (kind == 6) {   // 金星の雲・タイタンのもやの層を下から見た空（一様に明るい曇り空）
        finalColor = vec4(doppler(hazeSky), 1.0);
        return;
    }

    if (kind == 5) {   // タイタンの上空のもや（本体より一回り大きな殻。縁でだけ見える青い層）
        vec3 Nh = normalize(fragNormal);
        float muH = abs(dot(Nh, V));
        float litH = clamp(dot(Nh, normalize(lightDir)) + 0.35, 0.0, 1.0);
        float aH = pow(1.0 - muH, 6.0) * params.w * litH;
        if (aH <= 0.003) discard;
        finalColor = vec4(doppler(color1 * (0.4 + 0.6 * litH)), clamp(aH, 0.0, 1.0));
        return;
    }

    if (kind == 4) {   // 環
        float rkm = length(fragObj.xz) * params.y;
        float d = ringDensity(rkm);
        fw = length(fragWorld) * detail.y;
        // 観測（34 km ごと）より細かい環の筋（近づくほど細かく）
        float ringlets = 0.0, a = 0.5, f = 0.03;
        for (int i = 0; i < 9; i++) {
            float w = lodW(f * params.y);
            if (w <= 0.0) break;
            ringlets += a * w * vnoise(vec3(rkm * f, 0.0, float(i) * 3.1));
            a *= 0.6; f *= 2.7;
        }
        d *= 0.85 + 0.3 * ringlets;
        if (ringInfo.z > -0.5 && abs(rkm - 62932.0) < 60.0) d = 1.0 - exp(log(1.0 - min(d, 0.99)) * adamsArcs(fragObj.xz, ringInfo.z));
        if (ringInfo.w > 0.5) {
            // 細い環は遠くで画素の中に薄まって消えるので、表の 1 目盛りより画素が大きいほど濃くする（写真で細い線に見えるように）
            float spread = clamp(fwidth(rkm) / (ringInfo.y / 4096.0), 1.0, 64.0);
            d = 1.0 - exp(log(1.0 - min(d, 0.99)) * pow(spread, 0.75));
        }
        if (d <= 0.002) discard;
        // 斜めに見るほど光が環を通る距離が長くなり、不透明になる
        vec3 Nr = normalize(mat3(matNormal) * vec3(0.0, 1.0, 0.0));
        float muV = abs(dot(normalize(-fragWorld), Nr));
        float tau = -log(1.0 - min(d, 0.993));
        float alpha = 1.0 - exp(-tau / max(muV, 0.03));
        vec3 Lo = normalize(lightDirObj);
        vec3 P = fragObj;
        float b = dot(P, Lo);
        float c = dot(P, P) - 1.0;
        float h = b * b - c;
        float shadow = (h > 0.0 && (-b - sqrt(h)) > 0.0) ? 0.06 : 1.0;
        float lit = 0.2 + 0.8 * pow(abs(Lo.y), 0.35);
        vec3 col = mix(color2, color1, clamp(d, 0.0, 1.0)) * lit * shadow;
        finalColor = vec4(doppler(col), clamp(alpha, 0.0, 1.0) * 0.97);
        return;
    }

    vec3 Ng = normalize(fragNormal);
    vec3 p = normalize(fragObj);
    // 三角形の中では球の内側に入る分を戻す（normalize と同じ）
    if (nearOn != 0) g_dp = fragDc - fragObj * (dot(fragObj - fragDc, fragDc) + 0.5 * dot(fragDc, fragDc));
    vec3 o = vec3(params.z, params.z * 1.37, params.z * 0.71);
    float mu = max(dot(Ng, V), 0.0);
    fw = max(length(fragWorld) * detail.y / max(mu, 0.25), 1e-8);

    if (kind == 0) {
        finalColor = vec4(doppler(sun(p, mu, o, int(params.y + 0.5), params.w)), 1.0);
        return;
    }

    vec3 L = normalize(lightDir);
    float ndlG = dot(Ng, L);
    float eclRed;
    float sh = occShadow(fragWorld, L, eclRed);
    if (style == 21) {   // 土星: 環の影
        vec3 Lo = normalize(lightDirObj);
        if (abs(Lo.y) > 1e-4 && p.y * Lo.y < 0.0) {
            vec3 q = p - Lo * (p.y / Lo.y);
            sh *= 1.0 - 0.85 * clamp(ringDensity(length(q.xz) * 60268.0), 0.0, 1.0);
        }
    }
    if (cloudVol.x > 0.5 && ndlG > 0.0) {   // 立体の雲の影: 太陽の方へたどって、雲の低い所と中ほどを通る 2 点の濃さから
        float ck = 1.0 - smoothstep(CLOUD_NEAR, CLOUD_FAR, length(fragWorld) * atmHaze.y);
        if (ck > 0.0) {
            vec3 Lo = normalize(lightDirObj), g = p * (cloudVol.z + fragAlt);
            float up = max(dot(p, Lo), 0.08), cov = cloudCover(texture2, p), h = cloudVol.y + CLOUD_LO - fragAlt;
            vec3 g1 = g + Lo * (max(h + 0.3, 0.0) / up);
            float c = cloudAmount(texture7, g1, cov), od = 0.0;
            if (c > 0.02) od = cloudDens(texture7, g1, c, 1.0, cloudVol.y, cloudVol.z)
                             + cloudDens(texture7, g + Lo * (max(h + 0.75, 0.0) / up), c, 1.0, cloudVol.y, cloudVol.z);
            g_cloudSh = (1.0 - exp(-od * 5.0)) * ck;
            sh *= 1.0 - 0.6 * g_cloudSh;
        }
    }
    vec3 base;
    vec4 hgt = vec4(0.0);
    float specMask = 0.0, lights = 0.0, cloud = 0.0;
    if (kind == 1) {
        hgt = style == 13 ? moonTex(p, o, base) : style == 14 ? mapTex(p, o, base) : rocky(p, style, o, base);
        if (style == 14 && MAP_STYLE == 3 && fragAlt > 0.0) {   // 火星の季節の霜（量は頂点で求める）。厚さは 1 m ほどなので、下の起伏と明暗は残す
            vec3 c = FROST * dot(color1, vec3(0.333)) * mapInfo.x;
            base = mix(base, max(base, c * (0.78 + 0.22 * smoothstep(0.1, 0.8, dot(base, vec3(0.333)) / dot(c, vec3(0.333))))), 0.88 * fragAlt);
        }
    }
    else if (kind == 2) {
        base = style == 14 ? gasMap(p, o) : gas(p, style, o);
        // 衝突痕: 黒っぽい芯と、そのまわりの暗い輪（大きな破片の痕で見られた形）
        for (int i = 0; i < 20; i++) {
            if (float(i) >= scarInfo.x) break;
            float r = scars[i].w;
            float a = acos(clamp(dot(p, scars[i].xyz), -1.0, 1.0)) / max(r, 1e-4);
            float core = 1.0 - smoothstep(0.35, 0.6, a), ring = exp(-pow((a - 0.95) / 0.12, 2.0)) * 0.6;
            float dk = clamp(core + ring, 0.0, 1.0) * scarInfo.y * (0.8 + 0.2 * fbmL(p, 40.0, 4, 0.5, o + float(i)));
            base = mix(base, vec3(0.16, 0.12, 0.10), dk);
        }
    }
    else if (style == 31) hgt = earthTex(p, o, ndlG, base, specMask, lights, cloud);
    else {   // 地球の地図を読めなかった時（埋め込んであるので普段は起きない）: 天体の色だけ
        hgt = vec4(0.0); base = color1; specMask = 0.0; lights = 0.0; cloud = 0.0;
    }

    // 海の波: 傾きの和。1 画素より細かい波は、傾きの散らばり（mss）に回す
    float seaK = 0.0, mss = waveInfo.z, foam = 0.0;
    vec3 seaN = p;
    vec2 wx = vec2(dot(fragDc, waveE), dot(fragDc, waveN)) * 6378137.0, wax = dFdx(wx), way = dFdy(wx);   // 真下からの東・北 m
    if (style == 31 && seaWaves()) seaK = waveInfo.x * (1.0 - smoothstep(25.0, 60.0, seaRange()));
    if (seaK * specMask > 0.0) {
        float crest = 0.0, px2 = dot(wax, wax) + dot(way, way), calm = mix(1.0, 0.3, g_shore);
        vec2 slope = vec2(0.0);
        // 長い波（波長 183〜10 m）: 位相と振幅を場所でずらし、同じ間隔の波が並ばず、群れになって峰が途切れるようにする
        vec3 jt = vec3(waveNoise(0, wx).x, waveNoise(1, wx).x, px2 < 700.0 ? waveNoise(2, wx).x : 0.5) - 0.5;
        for (int i = 0; i < 9; i++) {
            vec2 k = waveK[i].xy;
            float a = dot(k, wax), b = dot(k, way), w = 1.0 - 0.14 * (a * a + b * b);   // 1 画素より細かくなる波は消す
            if (w <= 0.0) break;   // 後の波ほど短い
            w *= w;
            float s = i % 2 == 0 ? 1.0 : -1.0, ph = dot(k, wx) + waveK[i].w + (i < 3 ? -9.0 * jt.x * s : 11.0 * jt.y * s + 5.0 * jt.z + 3.6 * jt.x);
            float h = waveK[i].z * w * calm * (1.0 + 1.4 * (i < 3 ? jt.y : jt.z) * s);
            slope += k * h * cos(ph);
            crest += h * length(k) * sin(ph);
            mss -= 0.5 * dot(k, k) * h * h;
        }
        // 短い波（約 9 m から 1 m 足らず）: 風の向きに直角に伸びた、形のそろわない波
        float cs = mix(1.0, 0.6, g_shore);
        for (int i = 3; i < 7; i++) {
            float w = 1.0 - 0.5 * px2 * dot(waveL[i].xy, waveL[i].xy);
            if (w <= 0.0) break;
            w *= w * cs;
            vec3 n = waveNoise(i, wx);
            slope += (n.y * normalize(waveL[i].xy) + n.z * 0.6 * normalize(waveL[i].zw)) * 0.115 * w;
            crest += (n.x - 0.5) * 0.12 * w;
            mss -= 0.0032 * w * w;
        }
        mss = max(mss, 0.004);
        // 白波: 砕けうる峰の一部だけ。遠くでは平均の割合（風速 7 m/s で海面の約 0.3%）
        float nf = 1.0 - smoothstep(0.6, 4.0, sqrt(px2));
        if (nf > 0.0 && crest > 0.01) {
            float c0 = crest + (waveNoise(7, wx).x - 0.5) * 0.55 - 0.44;
            if (c0 > -0.15) {
                float det = waveNoise(8, wx).x * 0.6 + waveNoise(9, wx).x * 0.4;
                foam = smoothstep(0.0, 0.10, c0 + (det - 0.5) * 0.3) * smoothstep(0.35, 0.6, det);
            }
        }
        foam = mix(0.003 * calm, foam, nf);
        vec3 sg = waveE * slope.x + waveN * slope.y;
        seaN = normalize(p - sg);
        hgt.yzw = mix(hgt.yzw, sg, seaK * specMask);
    } else seaK = 0.0;

    float pFar = length(fwidth(p));
    if (duneP.x > 0.5 && specMask < 0.5) {   // 砂丘。抱える値の少ないここで足す（地表の計算の中に入れると、砂丘の無い所まで遅くなる）
        vec4 du = earthDunes(p, pFar);
        vec3 e = normalize(vec3(p.z, 0.0, -p.x));
        hgt.yzw += (e * du.y + cross(p, e) * du.z) * 0.65;
        base *= 1.0 + 0.16 * du.x;
    }
    // 高さの勾配で法線を揺らす（球面の接線成分だけ使う）
    vec3 gt = hgt.yzw - p * dot(hgt.yzw, p);
    vec3 n0 = normalize(mat3(matNormal) * p);
    vec3 nb = normalize(mat3(matNormal) * normalize(p - gt));
    vec3 N = normalize(Ng + (nb - n0));
    float ndl = max(dot(N, L), 0.0) * smoothstep(-0.06, 0.02, ndlG) * sh;
    ndl *= fragShade;   // 地形の影（頂点シェーダ）
    float muN = max(dot(N, V), 0.05);
    // 大気を通ってきた日光（太陽が真上の時を白として、低いほど道のりが長く弱まる。地球は青が散らされて朝夕は赤く、
    // 火星は塵が色によらず遮るのでほぼ白いまま暗くなる）
    float am = min(1.0 / (max(ndlG, 0.0) + 0.06), 7.0);
    vec3 sunTint = exp(-atmExt.xyz * max(am - 1.0, 0.0) - atmOzone * max(min(1.0 / (max(ndlG, 0.0) + 0.03), 25.0) - 1.0, 0.0));
    // 空からの光: 遮られた日光のうち散らされて地面へ向かう分（1 回散乱の目安。地球は青く、火星は塵が青を吸収して赤茶）。
    // 上を向いた面ほど多く受ける。太陽が真上の時の直射と空の光の和を色ごとに白とする（カメラが晴れた昼の光に色を合わせる
    // のと同じ。真昼の地面の色と明るさは今までと同じで、日陰は空の色、朝夕は直射が弱まって空の光の色に寄る）
    vec3 skyL = vec3(0.0), gnorm = vec3(1.0);
    if (atmExt.w > 0.0) {
        vec3 tz = exp(-atmExt.xyz);
        gnorm = 1.0 / (1.0 + atmExt.w * atmAlb * (1.0 - tz) / tz);
        float el = max(ndlG, 0.0) + 0.02 * smoothstep(-0.1 / mix(1.0, DUST_TWILIGHT, min(atmDust, 1.0)), 0.0, ndlG);   // 日が沈んだ後も薄明の空がしばらく照らす
        skyL = atmExt.w * atmAlb * (1.0 - exp(-atmExt.xyz * am)) / tz * el * (0.5 + 0.5 * dot(N, n0)) * sh;
    }

    vec3 col;
    if (kind == 1 && style != 3) {
        // 大気の無い天体: ランベルトとロンメル・ゼーリガーの中間（満月が縁まで明るく見える）
        float ls = 2.0 * ndl / (ndl + muN);
        // 衝効果: 砂粒の影が太陽を背にすると隠れて急に明るくなる（Hapke の影隠しの項 B0 / (1 + tan(g/2) / h)。
        // 月の目安 B0 = 1, h = 0.06。位相角 45° で 1 になるよう割る）。大気のある天体（火星）は oppB0 = 0
        float tg = tan(acos(clamp(dot(L, V), -1.0, 1.0)) * 0.5);
        float opp = (1.0 + oppB0 / (1.0 + tg / 0.06)) / (1.0 + oppB0 / (1.0 + 0.41421 / 0.06));
        col = base * ((mix(ndl, ls * 0.5, 0.5) * 1.15 * opp * sunTint + skyL) * gnorm + 0.012 + earthLit.w * max(dot(N, earthLit.xyz), 0.0));
    } else if (kind == 2) {
        col = base * (ndl * 1.05 + 0.015) * (0.8 + 0.2 * sqrt(mu));
    } else {
        col = base * ((ndl * 1.05 * sunTint + skyL) * gnorm + 0.012);
    }
    // 雲の下から見る雲の影の中: 雲で散らされた光が空全体から届き、目もその暗さに慣れる分（明るさは推定）
    if (g_cloudSh > 0.0) col += base * g_cloudSh * cloudVol.w * 0.75 * max(ndlG, 0.0) * (0.35 + 0.65 * max(dot(N, n0), 0.0) * max(dot(N, n0), 0.0));

    if (g_ice > 0.0) {
        // 氷と雪: 太陽の方を（逆光で）浅く見るほど明るい前方散乱（雪の反射の強い向き）と、なめらかな面の照り返し
        float fwdS = pow(max(-dot(L, V), 0.0), 3.0) * (1.0 - muN);
        float nh = max(dot(N, normalize(L + V)), 0.0);
        col += (base * fwdS * 1.5 + pow(nh, 60.0) * 0.12) * sunTint * ndl * g_ice;
    }

    if (kind == 3) {
        vec3 H = normalize(L + V);
        float nh = max(dot(N, H), 0.0);
        col += vec3(1.0, 0.96, 0.88) * sunTint * specMask * (1.0 - seaK) * (pow(nh, 90.0) * 0.6 + pow(nh, 12.0) * 0.04) * step(0.0, ndlG) * sh;
        // 夜景の画像は 1 画素が数 km なので、地上近く（1 画素が数百 m より細かい）では引き伸ばされた光の塊になる。そこでは弱める
        lights *= mix(0.04, 1.0, smoothstep(1e-5, 8e-5, fw));
        col += vec3(1.0, 0.72, 0.38) * lights * 1.4 * (1.0 - smoothstep(-0.18, 0.02, ndlG)) * (1.0 - cloud);
        vec3 cl = max(ndlG, 0.0) * sh * sunTint + 0.01;
        col = mix(col, cl, cloud * 0.92);
        col = mix(col, atmColor * max(ndlG, 0.0), 0.12 * (1.0 - mu) * params.w);   // 大気による青み
    }

    if (hazeAir.x > 0.5) {
        // 金星の雲・タイタンのもやの下: 日光は散らされて空全体から届く（影はできず、上を向いた面ほど少し明るい）
        col = base * hazeSky * (0.75 + 0.25 * dot(N, n0)) * 1.6;
        // 液体の湖・海: 平らな液面に空の光が映る（液体メタンの屈折率 約 1.29 のフレネル反射。斜めに見るほど明るい）
        if (g_liquid > 0.0) {
            float fr = 0.016 + 0.984 * pow(1.0 - max(dot(n0, V), 0.0), 5.0);
            col = mix(col, hazeSky * fr, g_liquid);
        }
        // もや: 空気のレイリー散乱（地表の値 hazeBeta、高さ hazeBeta.w ごとに 1/e。視線の通る高さで平均）と、もやの粒の散乱。
        // 遠いほど地面の色が消え、空と同じ光になる（光が何度も散らされるので、散らされた光は空の明るさとする）
        float dist = length(fragWorld) * hazeAir.y, hc = hazeAir.z, hp = fragAlt, dh = hc - hp, H = hazeBeta.w;
        float rho = abs(dh) > 0.01 ? (exp(-hp / H) - exp(-hc / H)) * H / dh : exp(-hc / H);
        // 自機のまわりの球の中はもやが晴れ、球の外に出てからの分だけかすむ（縁は半径の 1/4 の幅でなめらかに）
        float w = hazeClear * 0.25 + 1e-6, x = dist - hazeClear;
        dist = x <= -w ? 0.0 : x >= w ? x : (x + w) * (x + w) / (4.0 * w);
        vec3 tr = exp(-(hazeBeta.rgb * rho + hazeAir.w) * dist);
        finalColor = vec4(doppler(col * tr + hazeSky * (1.0 - tr)), 1.0);
        return;
    }

    // 月食: 地球の大気で曲げられた赤い光がわずかに届く
    col += base * vec3(0.32, 0.10, 0.04) * eclRed * max(ndlG, 0.0);
    float rim = pow(1.0 - mu, 3.0) * params.w;
    col += atmColor * rim * clamp(ndlG + 0.25, 0.0, 1.0);

    // 露出は地面の照り返しだけに掛ける（かすみは空と同じ明るさのまま重ね、地平線で空とつながるように）
    col = expo(col);
    if (seaK > 0.0) {   // 海面: 空の映り込み（フレネル反射）と、傾きの散らばりで広がる太陽の照り返し（Cox & Munk）
        vec3 Ns = normalize(mat3(matNormal) * seaN);
        float nv = max(dot(Ns, V), 0.02), sg = sqrt(mss);
        float F = 0.02 + 0.98 * pow(1.0 - nv, 5.0 * exp(-2.69 * sg)) / (1.0 + 22.7 * pow(sg, 1.5));   // 荒い面での平均の反射率
        vec3 Rv = reflect(-V, Ns);
        Rv = normalize(Rv + n0 * (max(-dot(Rv, n0), 0.0) * 2.0 + 0.6 * sg));   // 下を向く映り込みは隣の波に当たるので、空へ向ける
        vec3 sky = airSky(Rv, n0, L, 1.0, atmBeta, atmMie, atmOzone, atmHaze.w, atmDust);
        vec3 H = normalize(L + V);
        float ch = max(dot(H, Ns), 0.05), fh = 0.02 + 0.98 * pow(1.0 - max(dot(H, V), 0.0), 5.0);
        // 浅い角度では手前の波が後ろを隠す分、弱める（分母の sg）
        float gl = fh * exp((1.0 - 1.0 / (ch * ch)) / mss) / (4.0 * (max(dot(n0, V), 0.0) + 0.6 * sg) * mss * ch * ch * ch * ch) * smoothstep(-0.01, 0.02, ndlG) * sh;
        vec3 w = mix(col * (1.0 - F) + sky * F, vec3(0.75) * (ndl * sunTint + skyL * 0.8 + 0.01), clamp(foam, 0.0, 1.0));
        w += (1.0 - exp(-gl / (1.0 + 0.6 * gl) * sunTint)) * (1.0 - 0.6 * w);
        col = mix(col, w, seaK * specMask * (1.0 - cloud));
    }
    // 大気の中から見た地面のかすみ: 遠いほど地面の色が薄れ、その方向の空の色（AIR_SKY_GLSL。地面の向こうまで空気が
    // 続く時の明るさ）に近づく。地面の光が通り抜ける割合 T で、地面の色と空の色を混ぜる（空の光を足すだけだと、空の光は
    // 空気が少なくても頭打ちに近づくので、遠くの山肌に地面の光と空の光が両方乗り、地平線の空より明るく白く飛んでいた）
    if (atmHaze.x > 0.0) {
        float air = atmHaze.x * length(fragWorld) * atmHaze.y / atmHaze.z;
        vec3 v = normalize(fragWorld);
        vec3 sky = airSky(v, camUp, L, atmHaze.x, atmBeta, atmMie, atmOzone, atmHaze.w, atmDust);
        float storm = max(atmDust - 1.0, 0.0);
        col *= mix(vec3(1.0), vec3(1.0, 0.76, 0.52), 1.0 - exp(-0.4 * storm));   // 濃い塵を通った光は青が少ない
        vec3 T = exp(-(atmBeta + 0.02 + storm) * air);
        col = col * T + sky * (1.0 - T);
    }
    // 大気の中から見た、大気の外の天体: その向きの空気で弱まり（空気の量は Kasten & Young 1989 の式。地平線で天頂の約 38 倍、
    // オゾンの層は高さ 22 km の薄い層として約 12 倍）、手前の空気が散らす日光（その向きの空の明るさ。AIR_SKY_GLSL）が
    // 重なる。昇ったばかりの月は暗く橙に、昼の月は淡く、欠けた側は空の色になる。夜は目が暗さに慣れるので明るく（thruNight）
    if (thruAir.w > 0.0) {
        vec3 v = normalize(fragWorld), up = thruAir.xyz;
        float dens = thruAir.w, mu = max(dot(v, up), 0.0);
        float el = degrees(asin(mu));
        float X = 1.0 / (mu + 0.50572 * pow(el + 6.07995, -1.6364));
        float cosE = sqrt(1.0 - mu * mu) * 0.99656;   // 地球の半径 6,371 km / (6,371 + 22) km
        float Xo = 1.0 / sqrt(1.0 - cosE * cosE);
        vec3 T = exp(-thruExt.xyz * X * dens - thruOzone * Xo * min(dens * 4.0, 1.0));
        vec3 sky = airSky(v, up, L, dens, thruBeta, thruMie, thruOzone, thruExt.w, thruDust);
        // 夜は明るさを持ち上げる（暗い所は約 2.7 倍、明るい所はなめらかに 1 へ。白く飛ばさず、月の海は見分けられる）
        vec3 lifted = (1.0 - exp(-2.5 * col)) / (1.0 - exp(-2.5));
        col = mix(col, lifted, thruNight) * T + sky;
    }
    finalColor = vec4(doppler(col), 1.0);
}
)";

// 大気の中から見た空の色（地球・火星）。カメラを囲む球に描き、視線の方向ごとに単一散乱の近似で色を求める:
//  - レイリー散乱（地球は青、火星は塵で黄褐色）: 視線方向の空気の量が多いほど、太陽の光の色で明るくなる
//  - ミー散乱: 太陽のまわりの明るい光（火星では太陽のまわりが青白く、日の入りの後も青い光が残る）
//  - 太陽の光は、太陽の方向の空気の量に応じて赤くなる（朝焼け・夕焼け）。太陽が沈むと暗くなる
// アルファは空の明るさから決め、昼は背景の星を隠し、夜は透明になる
static const char* SKY_VS = R"(
#version 330
in vec3 vertexPosition;
uniform mat4 mvp;
out vec3 fragDir;
void main() {
    fragDir = vertexPosition;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";

static const char* SKY_FS = R"(
#version 330
in vec3 fragDir;
uniform vec3 up;        // その場所の真上
uniform vec3 sunDir;
uniform vec3 beta;      // 天頂方向の空気 1 つ分で散乱する割合（色ごと）
uniform vec3 mieTint;
uniform vec3 ozone;     // 天頂方向の空気 1 つ分でオゾンが吸収する割合（黄緑〜橙を吸収し、夕方の空を青紫に保つ）
uniform float density;  // 高さによる空気の濃さ（地表 1）
uniform float sunVis;   // 見えている太陽の割合（日食で欠けると減る）
uniform float dust;     // 火星の塵（1。AIR_SKY_GLSL）
out vec4 finalColor;
)" AIR_SKY_GLSL R"(
void main() {
    vec3 col = airSky(normalize(fragDir), up, sunDir, density, beta, mieTint, ozone, sunVis, dust);
    float a = clamp(max(col.r, max(col.g, col.b)) * 2.5, 0.0, 1.0);
    a = max(a, 1.0 - exp(-max(dust - 1.0, 0.0) * density / (max(dot(normalize(fragDir), up), 0.0) + 0.1)));   // 濃い塵は星も隠す
    finalColor = vec4(min(col / max(a, 1e-3), vec3(1.0)), a);
}
)";

// 黄道光と大気光（skyglow.h）。明るさ S10 → 画面の明るさ: 天の川の画像と同じ物差しと階調（render3d.h の DrawMilkyWay は 170 / 255 倍）
#define GLOW_GLSL R"(
uniform vec3 airUp;    // カメラのいる場所の真上
uniform vec3 airExt;   // 天頂方向の光学的厚さ（大気の外では 0）
float airMass(vec3 d) {   // Kasten & Young 1989
    float mu = max(dot(d, airUp), 0.0);
    return 1.0 / (mu + 0.50572 * pow(degrees(asin(min(mu, 1.0))) + 6.07995, -1.6364));
}
// 空いっぱいに広がる光は、視線から散らされて減る分をほかの向きから散らされた光が補うので、点の光より弱まり方が小さい
// （f 倍の厚さ。Noll ほか 2012 の式 19・24）
// 淡い階調の縞を消す細かい揺らぎ
float grain() { return (fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) - 0.5) / 255.0; }
)"

static const char* ZODI_FS = R"(
#version 330
in vec3 fragDir;
uniform sampler2D texture0;   // 基準の式との比の対数（横: 太陽からの黄経の差 0〜180°、縦: 緯度 −90〜90°）
uniform vec3 axX;             // 太陽の向き
uniform vec3 axY;
uniform vec3 axZ;             // 塵の面に垂直な向き
uniform vec4 hide;            // 近くの天体に隠れる向き: xyz 天体の中心の向き, w 視半径の余弦
uniform float adapt;          // 露出（skyglow.h の ZodiExposure）
uniform vec4 level;           // x: 比の対数の最大, y: テクスチャの幅, z: 引く光 S10, w: 見える割合
out vec4 finalColor;
)" GLOW_GLSL R"(
float innerS10(vec3 d) {   // skyglow.h の ZodiInnerS10 と同じ
    float r = max(length(d.yz), 1e-6), e = max(degrees(atan(r, d.x)), 0.27);
    float K = 1.62 * pow(e / 50.0, 0.091);
    float q = pow(pow(abs(d.y) / r, 1.25) + pow(K * abs(d.z) / r, 1.25), 0.8);
    return 5.4547e6 * pow(e * q, -2.337);
}
void main() {
    vec3 v = normalize(fragDir);
    if (dot(v, hide.xyz) > hide.w) discard;
    vec3 d = vec3(dot(v, axX), dot(v, axY), dot(v, axZ));
    float e = degrees(atan(length(d.yz), d.x)), w = 1.0 - smoothstep(100.0, 160.0, e);
    float base = log(150.0 + innerS10(d) * w);
    vec2 uv = vec2(degrees(atan(abs(d.y), d.x)) / 180.0, degrees(asin(clamp(d.z, -1.0, 1.0))) / 180.0 + 0.5);
    float t = texture(texture0, (uv * 72.0 + 0.5) / 73.0).r;
    float s10 = t > 0.0 ? exp(base + level.x + (t - 1.0) * level.y) : 0.0;
    // 色は日光とほぼ同じ（わずかに赤い）
    vec3 light = vec3(1.0, 0.94, 0.85) * s10;
    float lg = log(max(s10 * 1.28, 1.0)) / log(10.0);
    light *= exp(-airExt * airMass(v) * clamp(lg < 2.244 ? 1.407 * lg - 2.692 : 0.527 * lg - 0.715, 0.0, 0.75));
    float y = max(light.r, max(light.g, light.b)), x = max(y - level.z, 0.0) / 820.0 * adapt;
    float s = 0.6 * (1.0 - exp(-pow(x, 1.0 / 1.5) * 0.667 / 0.6)) * level.w;   // 明るい所はなめらかに頭打ち
    finalColor = vec4(s > 0.0 ? clamp(pow(light / max(y, 1e-6), vec3(1.0 / 1.5)) * s + grain(), 0.0, 1.0) : vec3(0.0), 1.0);
}
)";

// 大気光: 高さごとに光る薄い球の殻を重ね、視線が殻の中を通る長さを足す。天頂の明るさは Noll ほか 2012（チリのパラナル山での
// 平均）: 酸素の緑の線 190 レイリー・高さ 97 km、ナトリウム 43 レイリー・92 km、酸素の赤い線 190 レイリー・270 km、
// 連続光 4.3 レイリー/nm・90 km。目の感度で S10 に直した値。層の厚さは目安（緑の線の半値幅はロケットの観測で 6〜11 km）
static const char* AIRGLOW_FS = R"(
#version 330
in vec3 fragDir;
uniform vec3 camP;    // 地球の中心から見たカメラ km（楕円体を球に直した座標）
uniform vec4 pole;    // 極の向きと、その向きに伸ばす割合
uniform vec3 sunP;
uniform vec4 level;   // x: 見える割合, y: 1 画素の長さ km, z: 地球の半径 km, w: 1 なら地球より後に描く
out vec4 finalColor;
)" GLOW_GLSL R"(
float P, B, T0;        // 視線と地球の中心の距離、一番近づく所までの長さ、地面に当たる長さ
float inside(float r) {   // 視線のうち半径 r の球の中を通る長さ
    float h2 = (r - P) * (r + P);
    if (h2 <= 0.0) return 0.0;
    float h = sqrt(h2);
    return max(min(B + h, T0) - max(B - h, 0.0), 0.0);
}
// 高さ h・厚さ（標準偏差）s km の層を通る長さ / 天頂の長さ。画素より薄い層は画素の幅に広げる
float layer(float h, float s) {
    s = max(s, level.y * 0.6);
    float a = inside(level.z + h - 2.45 * s), sum = 0.0, tot = 0.0;
    for (int i = 0; i < 7; i++) {
        float x = -2.1 + 0.7 * float(i), w = exp(-0.5 * x * x), b = inside(level.z + h + (x + 0.35) * s);
        sum += w * (b - a);
        tot += w;
        a = b;
    }
    return sum / (tot * 0.7 * s);
}
float night(vec3 d, float h) {   // 視線が層を通る所で太陽が沈んでいるか
    float r = level.z + h, k = max((r - P) * (r + P), 0.0), t = B - sqrt(k);
    if (t < 0.0) t = B + sqrt(k);
    if (P > level.z) t = max(B, 0.0);   // 縁
    return 1.0 - smoothstep(-0.26, -0.12, dot(normalize(camP + d * t), sunP));
}
void main() {
    vec3 v = normalize(fragDir);
    vec3 d = normalize(v + pole.xyz * dot(v, pole.xyz) * pole.w);
    B = -dot(camP, d);
    P = length(cross(camP, d));
    if (P > level.z + 370.0 + 3.0 * level.y || (B < 0.0 && dot(camP, camP) > (level.z + 370.0) * (level.z + 370.0))) discard;
    float hg = (level.z - P) * (level.z + P);
    T0 = hg > 0.0 && B > 0.0 ? max(B - sqrt(hg), 0.0) : 1e9;
    vec3 light = vec3(0.0);
    float e = layer(97.0, 3.5), g = layer(90.5, 4.5), f = layer(270.0, 35.0);
    if (e + g + f <= 0.0) discard;
    float n = night(d, 95.0);
    light += (e * vec3(12.5, 59.0, 0.0) + g * vec3(128.0, 108.0, 88.0)) * n;   // 緑の線、連続光とナトリウム
    light += f * vec3(65.0, 0.0, 0.0) * night(d, 270.0);                       // 赤い線
    // 縁の一番明るい所が中くらいの明るさになる露出で、明るさに比例させる。天頂 1 つ分の光は引く（背景を黒く保つ）
    if (level.w > 0.5) {   // 縁のすぐ上では、奥の半分の光が低い所の濃い空気に遮られる
        float air = P > level.z && B > 0.0 ? 75.0 * exp(-(P - level.z) / 8.5) : 0.0;   // 見上げる向き（B < 0）では、低い所を通らない
        light *= 0.5 + 0.5 * exp(-vec3(0.15, 0.20, 0.32) * air);
    } else {
        float X = airMass(v);
        light *= exp(-airExt * X * clamp(1.669 * log(X) / log(10.0) - 0.146, 0.0, 1.0));
    }
    vec3 c = max(light - vec3(140.0, 170.0, 90.0), 0.0) / 13000.0;
    c = 0.8 * (1.0 - exp(-c / 0.8)) * level.x;
    finalColor = vec4(max(c.r, c.g) > 0.0 ? clamp(c + grain(), 0.0, 1.0) : vec3(0.0), 1.0);
}
)";

// 宇宙から見た地球の縁の空気の層（limbair.h）: 視線に沿って、日が当たる空気が散らす光を足す（レイリー散乱・エーロゾル、オゾンの吸収）。
// 頂点ごとに計算する。頂点の xy: 縁に沿った向き, z: 視線が一番低くなる高さ km
static const char* AIRLIMB_VS = R"(
#version 330
in vec3 vertexPosition;
uniform mat4 mvp;
uniform vec3 camP;    // 地球の中心から見たカメラ km（楕円体を球に直した座標）
uniform vec4 pole;    // 極の向きと、球の座標から元の向きへ戻す割合
uniform vec3 sunP;
uniform vec4 level;   // x: 見える割合, y: 露出, z: 地球の半径 km
uniform vec3 axE;     // カメラの真下の向きに垂直な 2 つの向き
uniform vec3 axF;
out vec4 vCol;        // 画面の色（アルファを掛けたもの）と、後ろの光を遮る割合
out vec3 vDir;
out float vTau;
const vec3 RAY = vec3(0.05, 0.10, 0.22), OZ = vec3(0.025, 0.022, 0.002);   // 天頂方向の光学的厚さ（650・550・450 nm）
const float AER = 0.10, HR = 8.0, HA = 1.3, TOP = 80.0, ZO = 22.0;         // エーロゾル、高さの目盛り、オゾンの層の高さ（目安）
float chap(float x, float mu) { float c = sqrt(1.5707963 * x); return c / ((c - 1.0) * mu + 1.0); }   // 斜めの空気の量（チャップマン関数の近似）
// 半径 r から太陽の向き（天頂角の余弦 mu）へ抜けるまでの空気の量（天頂方向の全量 = 1）
float column(float r, float mu, float H) {
    float R = level.z;
    if (mu >= 0.0) return exp(-(r - R) / H) * chap(r / H, mu);
    float p = r * sqrt(max(1.0 - mu * mu, 0.0));
    return max(2.0 * exp(-max(p - R, -2.0 * H) / H) * chap(p / H, 0.0) - exp(-(r - R) / H) * chap(r / H, -mu), 0.0);
}
float ozone(float r, float mu) {
    float ro = level.z + ZO, p = r * sqrt(max(1.0 - mu * mu, 0.0));
    float m = 1.0 / sqrt(max(1.0 - p * p / (ro * ro), 0.0) + 0.004), above = smoothstep(ZO - 9.0, ZO + 9.0, r - level.z);
    return m * (mu >= 0.0 ? 1.0 - above : (1.0 - smoothstep(ZO - 4.0, ZO + 9.0, p - level.z)) * (1.0 + above));
}
void main() {
    float R = level.z, L = length(camP), h = vertexPosition.z, P = R + h, sn, cs;
    if (P < L) { sn = P / L; cs = sqrt((L - P) * (L + P)) / L; }
    else { float a = (P - L) / TOP * 0.45; sn = cos(a); cs = -sin(a); P = L * sn; }   // 層の中から見上げる向き
    vec3 d = camP / L * -cs + (axE * vertexPosition.x + axF * vertexPosition.y) * sn;
    float B = L * cs, rt = R + TOP, q = sqrt(max((rt - P) * (rt + P), 0.0)), t0 = max(B - q, 0.0), t1 = max(B + q, t0), w = 1.0;
    if (h < 0.0) {   // 地面に当たる視線: 縁の近くだけ重ねる（内側の青みは惑星のシェーダにある）
        float g = sqrt(-h * (2.0 * R + h));
        t1 = max(B - g, t0);
        w = 1.0 - smoothstep(0.0, 0.22, g / R);
    }
    const int N = 16;
    float dt = (t1 - t0) / float(N), ct = dot(d, sunP);
    float pr = 0.1875 * (1.0 + ct * ct), pa = 0.1275 / pow(1.49 - 1.4 * ct, 1.5);   // 散らす向き（エーロゾルは前へ強い）
    vec3 tau = vec3(0.0), sum = vec3(0.0);
    for (int i = 0; i < N; i++) {
        vec3 x = camP + d * (t0 + (float(i) + 0.5) * dt);
        float r = length(x), z = max(r - R, 0.0), mu = dot(x, sunP) / r, zo = (z - ZO) / 8.0;
        vec3 br = RAY * exp(-z / HR) / HR;
        float ba = AER * exp(-z / HA) / HA;
        vec3 ext = (br + ba + OZ * exp(-zo * zo) / 14.18) * dt;
        float lit = mu >= 0.0 ? 1.0 : smoothstep(-1.0, 3.0, r * sqrt(max(1.0 - mu * mu, 0.0)) - R);   // 地球の影
        vec3 ts = RAY * column(r, mu, HR) + AER * column(r, mu, HA) + OZ * ozone(r, mu);
        // 何度も散らされた光（強さは写真の昼の縁の白さに合わせた目安）
        vec3 ms = (0.27 * smoothstep(-0.10, 0.45, mu) + 0.3 * smoothstep(0.1, 0.6, mu)) * exp(-(RAY * 0.3 + OZ * 0.6) * min(1.0 / (max(mu, 0.0) + 0.06), 12.0));
        sum += ((br * pr + ba * pa) * lit * exp(-ts - tau - 0.5 * ext) + (br + ba) * ms * exp(-0.3 * tau - 0.15 * ext)) * dt;
        tau += ext;
    }
    float y = max(sum.r, max(sum.g, sum.b)), s = 1.0 - exp(-1.25 * pow(y * level.y, 0.62));   // 明るい所はなめらかに頭打ち
    vCol = vec4(sqrt(sum / max(y, 1e-9)) * s, 1.0 - dot(exp(-tau), vec3(0.3333))) * w * level.x;
    vTau = tau.g;
    vDir = d + pole.xyz * dot(d, pole.xyz) * pole.w;
    gl_Position = mvp * vec4(normalize(vDir) * 1e5, 1.0);
}
)";
static const char* AIRLIMB_FS = R"(
#version 330
in vec4 vCol;
in vec3 vDir;
in float vTau;
uniform vec3 sunP;
out vec4 finalColor;
void main() {
    // 太陽はとても明るいので、空気で弱まっても円盤は白く写る
    float sa = degrees(acos(clamp(dot(normalize(vDir), sunP), -1.0, 1.0)));
    float a = vCol.a * mix(smoothstep(0.3, 2.5, sa), 1.0, clamp(vTau / 6.0, 0.0, 1.0));
    float g = (fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) - 0.5) / 255.0;   // 階調の縞を消す
    finalColor = vec4(clamp(vCol.rgb + g * step(0.002, vCol.a), 0.0, 1.0), clamp(a, 0.0, 1.0));
}
)";

// 地球のオーロラ（aurora.h）。磁気の極を囲む普通の日の帯の明るさ（天頂 キロレイリー）の絵を、高さの分布（緑の線は 115 km で最も明るい。
// 赤い線は 240 km。上へ長く尾を引く形で、厚さは目安）に沿って視線の上で足す。明るさは大気光と同じ単位（S10）と露出
static const char* AURORA_FS = R"(
#version 330
in vec3 fragDir;
uniform sampler2D texture0;   // 左: 北半球, 右: 南半球（極が中心、縁が余緯度 50°）。r: 緑の線, g: 赤い線（平方根）
uniform vec3 camP;    // 地球の中心から見たカメラ km（楕円体を球に直した座標）
uniform vec4 pole;    // 極の向きと、その向きに伸ばす割合
uniform vec3 sunP;
uniform vec3 axX;     // 経度 0° と東経 90° の向き
uniform vec3 axY;
uniform vec4 level;   // x: 見える割合, y: 1 画素の長さ km, z: 地球の半径 km, w: 0 地上の物差し 〜 1 宇宙の物差し
out vec4 finalColor;
)" GLOW_GLSL R"(
vec2 band(vec3 u) {   // 向き u の地点の天頂の明るさ キロレイリー
    float z = dot(u, pole.xyz), day = dot(u, sunP);
    if (abs(z) < 0.65 || day > -0.12) return vec2(0.0);   // 余緯度 49° より外と、日の当たる空
    float c = acos(min(abs(z), 1.0)) / 0.872665;
    vec2 q = vec2(dot(u, axX), dot(u, axY));
    q = q / max(length(q), 1e-6) * c * 0.5 + 0.5;
    vec2 t = texture(texture0, vec2(q.x * 0.5 + (z < 0.0 ? 0.5 : 0.0), q.y)).rg;
    return t * t * vec2(2.5, 0.5) * (1.0 - smoothstep(-0.26, -0.12, day));
}
// 緑の線（と、一緒に出る窒素の青 427.8・470.9 nm）・赤い線 1 キロレイリーの S10
const vec3 GREEN = vec3(66.0, 310.0, 45.0), RED = vec3(310.0, 0.0, 0.0);
// 暗い所では目が色を感じにくいので、天の川くらいの明るさでは灰色に、その 10 倍以上で元の色になるように寄せる（度合いは目安）。
// 赤い線は暗い所を見る細胞にほとんど感じないので、灰色では暗くする
vec3 eye(vec3 l) {
    float m = max(l.r, max(l.g, l.b));
    return mix(vec3(dot(l, vec3(0.1, 0.85, 0.05))), l, 0.12 + 0.88 * smoothstep(6.4, 9.2, log(max(m, 1.0))));   // 600〜10000 S10
}
void main() {
    vec3 v = normalize(fragDir);
    vec3 d = normalize(v + pole.xyz * dot(v, pole.xyz) * pole.w);
    float B = -dot(camP, d), P = length(cross(camP, d)), top = level.z + 420.0, r2 = dot(camP, camP);
    if (P > top || (B < 0.0 && r2 > top * top)) discard;
    float hs = sqrt((top - P) * (top + P)), t0 = max(B - hs, 0.0), t1 = B + hs, g2 = (level.z - P) * (level.z + P);
    if (g2 > 0.0 && B > 0.0) t1 = max(B - sqrt(g2), 0.0);
    vec2 H = max(vec2(14.0, 45.0), vec2(level.y * 0.6)), H0 = vec2(115.0, 240.0);
    // 光る高さより下は飛ばす（地球に一番近づく所の手前と奥の 2 区間に分ける）
    float tm = clamp(B, t0, t1), low = level.z + max(H0.x - 2.2 * H.x, 0.0), sl = sqrt(max((low - P) * (low + P), 0.0));
    vec3 light = vec3(0.0);
    float air = P > level.z && B > 0.0 ? level.w * 75.0 * exp(-(P - level.z) / 8.5) : 0.0;   // 縁の奥の半分を遮る低い所の空気
    vec3 through = exp(-vec3(0.15, 0.20, 0.32) * air);
    vec2 rh = vec2(level.z) + H0, cs = sqrt(max(1.0 - P * P / (rh * rh), 0.0));   // 光る高さを横切る角度の余弦
    float hc = sqrt(r2) - level.z;
    if (cs.x > (B > 0.0 || hc < 75.0 ? 0.18 : 0.6) && (B <= 0.0 || P < level.z)) {   // 縁より内側と、大気の中から見上げる空: 層を 1 回だけ横切り、一番明るい高さの 1 点で決まる（カメラより上か下の分だけ）
        vec2 F = exp(-exp(-(vec2(hc) - H0) / H)), up = B > 0.0 ? -cs : cs;
        vec2 t = B + rh * up, w = (B > 0.0 ? F : 1.0 - F) / cs;
        vec2 g = band((camP + d * t.x) / rh.x);
        float q = w.y > 0.01 ? band((camP + d * t.y) / rh.y).y : 0.0;
        light = g.x * w.x * GREEN + q * w.y * RED;
    } else for (int k = 0; k < 2; k++) {
        float a = k == 0 ? t0 : max(tm, B + sl), b = k == 0 ? min(tm, B - sl) : t1;
        if (b - a < 0.01) continue;
        int n = P > level.z + 190.0 ? 3 : b - a < 1000.0 ? 5 : 8;   // 上の方は赤い線だけでなめらか
        float ds = (b - a) / float(n), h = sqrt(P * P + (a - B) * (a - B)) - level.z;
        vec2 F = exp(-exp(-(vec2(h) - H0) / H)), sum = vec2(0.0);
        for (int i = 0; i < 8; i++) {
            if (i >= n) break;
            float t = a + ds * float(i + 1), h1 = sqrt(P * P + (t - B) * (t - B)) - level.z, dh = h1 - h, hm = 0.5 * (h + h1);
            vec2 F1 = exp(-exp(-(vec2(h1) - H0) / H)), y = (vec2(hm) - H0) / H;
            vec2 w = abs(dh) > 1.0 ? (F1 - F) / dh : exp(-y - exp(-y)) / H;   // 高さの分布の、この区間での平均
            if (w.x + w.y > 1e-5) sum += w * ds * band((camP + d * (t - 0.5 * ds)) / (level.z + hm));
            h = h1;
            F = F1;
        }
        light += (sum.x * GREEN + sum.y * RED) * (k == 0 ? vec3(1.0) : through);
    }
    vec3 raw = light;
    light = eye(light);
    float y = max(light.r, max(light.g, light.b));
    if (y < 1.0) discard;
    // 宇宙から: 真下に見える帯（天の川くらいの明るさ）は天の川と同じ物差しで、その何倍も明るい縁は大気光と同じ露出で描く
    float limb = smoothstep(level.z, level.z + 60.0, P) * smoothstep(0.0, 800.0, B);
    vec3 space = pow(light / y, vec3(1.0 / 1.5)) * (1.0 - 0.8 * limb) * 0.3 * (1.0 - exp(-pow(y / 820.0, 1.0 / 1.5) * 0.667 / 0.3))
               + 0.5 * (1.0 - exp(-light / 13000.0 / 0.5));
    vec3 ground = vec3(0.0);
    if (level.w < 1.0) {   // 天の川・黄道光と同じ物差し
        float X = airMass(v);
        vec3 l = raw * exp(-airExt * X * clamp(1.669 * log(X) / log(10.0) - 0.146, 0.0, 1.0));
        l = eye(l);
        float m = max(l.r, max(l.g, l.b));
        ground = pow(l / max(m, 1e-6), vec3(1.0 / 1.5)) * 0.6 * (1.0 - exp(-pow(m / 820.0, 1.0 / 1.5) * 0.667 / 0.6));
    }
    finalColor = vec4(clamp(mix(ground, space, level.w) * level.x + grain(), 0.0, 1.0), 1.0);
}
)";

// 夜光雲（nlc.h）。高さ 83 km の薄い層を視線が横切る 1〜2 点で、その場所の雲の濃さと日の当たり方から明るさを求める
static const char* NLC_FS = R"(
#version 330
in vec3 fragDir;
uniform vec3 camP;
uniform vec4 pole;
uniform vec3 sunP;
uniform vec4 level;   // x: 見える割合, y: 1 画素の長さ km, z: 地球の半径 km, w: 1 地上の物差し 〜 0 宇宙の物差し
uniform vec3 axX;     // 雲と一緒に流れる経度の軸
uniform vec3 axY;
uniform vec2 clim[9]; // 緯度 47.5〜87.5° の出る割合と平均の明るさ 1e-6 /sr
uniform vec4 drift;   // x: 形を変える時間, y: 夏の半球（1 北, -1 南）, z: 1 画素の角度 rad
uniform float skyL;   // 空の明るさ log10(cd/m2)
out vec4 finalColor;
)" GLOW_GLSL R"(
float h31(ivec3 p) {
    uint n = uint(p.x) * 1597334677u ^ uint(p.y) * 3812015801u ^ uint(p.z) * 2798796415u;
    n = (n ^ (n >> 15)) * 2246822519u;
    n = (n ^ (n >> 13)) * 3266489917u;
    return float((n ^ (n >> 16)) >> 8) / 16777216.0;
}
float vn(vec3 p) {
    vec3 i = floor(p), f = p - i;
    f = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    ivec3 c = ivec3(i);
    return mix(mix(mix(h31(c), h31(c + ivec3(1, 0, 0)), f.x), mix(h31(c + ivec3(0, 1, 0)), h31(c + ivec3(1, 1, 0)), f.x), f.y),
               mix(mix(h31(c + ivec3(0, 0, 1)), h31(c + ivec3(1, 0, 1)), f.x), mix(h31(c + ivec3(0, 1, 1)), h31(c + ivec3(1, 1, 1)), f.x), f.y), f.z);
}
// 波の筋: 波長 w km、向きは場所ごとにゆっくり変わる。山は細く明るい。px: 1 画素の長さ km
float waves(vec2 q, float ph, float w, float px) {
    float s = 0.5 + 0.5 * cos(6.2832 * (q.x / w + ph));
    return mix(0.36, s * s, 1.0 - smoothstep(0.08, 0.25, px / w));
}
// 天頂の向きの明るさ（265 nm の 1e-6 /sr）。u: 層を横切る点の向き、px: そこでの 1 画素の長さ km
float cloud(vec3 u, float px) {
    float z = dot(u, pole.xyz) * drift.y;
    if (z < 0.70) return 0.0;
    float la = clamp((degrees(asin(min(z, 1.0))) - 47.5) / 5.0, 0.0, 7.999);
    int i = int(la);
    vec2 cl = mix(clim[i], clim[i + 1], la - float(i));
    if (cl.x < 0.001) return 0.0;
    vec3 p = vec3(dot(u, axX), dot(u, axY), z) * 6461.0;
    vec3 t = vec3(drift.x, drift.x * 0.61, -drift.x * 0.37);
    // 広がり（数百〜千 km の群れ）: 雑音の順位が出る割合より上の所に雲がある
    float n = vn(p / 850.0 + t) * 0.55 + vn(p / 330.0 + t * 1.7 + 9.0) * 0.30 + vn(p / 120.0 + t * 3.1 + 31.0) * 0.15;
    // 上から何割か（雑音の分布を測って合わせた式。出る割合 0.5〜80% で確かめた）
    float x = (n - 0.5) / 0.1289;
    if (x > 0.0) x *= 0.905 + 0.0285 * x * x;
    float a = 1.0 - 1.0 / (1.0 + exp(1.5976 * x + 0.070566 * x * x * x)) / cl.x;
    if (a <= 0.0) return 0.0;
    float dens = min(-log(1.0 - min(a, 0.995)), 4.0);      // 明るさは指数分布（平均 1）
    // 筋: 細長く伸びた薄い膜、大きい帯（波長 約 40 km）、所々の細かい波（約 7 km）
    vec2 q = vec2(dot(p.xy, vec2(0.8, 0.6)), dot(p, vec3(-0.45, 0.6, 0.66)));
    float th = 1.6 * (vn(p / 1500.0 + 77.0) - 0.5), cs = cos(th), sn = sin(th);
    vec2 e = vec2(q.x * cs + q.y * sn, q.y * cs - q.x * sn);
    float w1 = vn(p / 130.0 + t * 2.0 + 5.0) - 0.5, w2 = vn(p / 45.0 + 57.0 - t * 3.0) - 0.5;
    e.x += w1 * 60.0 + w2 * 14.0;
    float veil = vn(vec3(e.x / 34.0, e.y / 190.0, 3.0 + drift.x * 2.0)) * 0.6 + vn(vec3(e.x / 11.0, e.y / 80.0, 8.0 - drift.x * 4.0)) * 0.4;
    float f1 = 1.0 - smoothstep(4.0, 12.0, px), f2 = 1.0 - smoothstep(1.0, 3.0, px);
    float thin = vn(vec3(e.x / 3.6, e.y / 30.0, 21.0 + drift.x * 7.0));
    veil = mix(0.5, veil + (thin - 0.5) * 0.35 * f2, 0.35 + 0.65 * f1);
    float bandy = smoothstep(0.35, 0.7, vn(p / 210.0 + 41.0 + t)), rip = smoothstep(0.55, 0.75, vn(p / 60.0 + 13.0 + t * 4.0));
    float big = waves(vec2(e.x, 0.0), drift.x * 1.3, 40.0, px);
    float fine = waves(vec2(e.y + w2 * 9.0 + 0.15 * e.x, 0.0), drift.x * 5.0, 7.0, px);
    float s = smoothstep(0.18, 0.85, veil);
    return cl.y * dens * (0.12 + 1.9 * s * s) * mix(1.0, 0.45 + 1.5 * big, 0.7 * bandy) * mix(1.0, 0.6 + 1.1 * fine, 0.6 * rip);
}
float lit(vec3 u) {   // 日の当たり方: 日光が通る一番低い高さ（低いと空気とオゾンに遮られる）
    float s = dot(u, sunP), g = (level.z + 83.0) * sqrt(max(1.0 - s * s, 0.0)) - level.z;
    return s > 0.0 ? 1.0 : smoothstep(4.0, 32.0, g);
}
void main() {
    vec3 v = normalize(fragDir);
    vec3 d = normalize(v + pole.xyz * dot(v, pole.xyz) * pole.w);
    float B = -dot(camP, d), P = length(cross(camP, d)), hw = max(0.8, level.y * 0.6);
    float r1 = level.z + 83.0 - hw, r2 = level.z + 83.0 + hw, rc = level.z + 83.0;
    if (P >= r2) discard;
    float s2 = sqrt((r2 - P) * (r2 + P)), s1 = P < r1 ? sqrt((r1 - P) * (r1 + P)) : 0.0, sc = P < rc ? sqrt((rc - P) * (rc + P)) : 0.5 * s2;
    float len = (s2 - s1) / (2.0 * hw), g2 = (level.z - P) * (level.z + P);
    float T0 = g2 > 0.0 && B > 0.0 ? B - sqrt(g2) : 1e9;
    float ct = dot(d, sunP), ph = 0.75 * (1.0 + ct * ct) * (1.0 + 0.8 * pow(max(ct, 0.0), 3.0));   // 氷の粒（半径 約 50 nm）は前へやや多く散らす
    float sum = 0.0, air = P > level.z && B > 0.0 ? 75.0 * exp(-(P - level.z) / 8.5) : 0.0;
    for (int k = 0; k < 2; k++) {
        float t = k == 0 ? B - sc : B + sc;
        if (t <= 0.0 || t > T0) continue;
        vec3 u = normalize(camP + d * t);
        float l = lit(u);
        if (l <= 0.0) continue;
        float c = cloud(u, t * drift.z * min(len, 12.0));
        sum += c * l * (k == 1 && level.w < 1.0 ? exp(-0.25 * air) : 1.0);
    }
    if (sum <= 0.0) discard;
    // 可視光（550 nm）の明るさ: 1e-6 /sr × (265/550)^4 × 太陽の照度 128,000 lx = cd/m2
    float L = sum * len * ph * 1e-6 * 0.0539 * 128000.0;
    // 地上: 薄明の空と同じく、明るさの対数の差で目立ち方が決まる。強さは写真に合わせた目安。色は、上空のオゾンが赤と黄を吸うので
    // 青白い（濃い所ほど白い）。地平線の近くでは低い空気で少し黄色くなる
    float X = airMass(v), z = clamp(1.669 * log(X) / log(10.0) - 0.146, 0.0, 1.0);
    vec3 thr = exp(-airExt * X * z);
    float g = 0.85 * (1.0 - exp(-0.55 * log(1.0 + L * thr.g / pow(10.0, skyL))));
    vec3 warm = pow(thr / max(thr.g, 1e-4), vec3(0.22));
    vec3 ground = g * mix(vec3(0.42, 0.72, 1.0), vec3(0.80, 0.94, 1.0), g) * warm;
    float o = 0.6 * (1.0 - exp(-0.10 * log(1.0 + L / 0.02)));
    vec3 space = o * mix(vec3(0.16, 0.52, 1.0), vec3(0.72, 0.92, 1.0), smoothstep(0.1, 0.5, o));
    vec3 c = mix(space, ground, level.w) * level.x;
    finalColor = vec4(clamp(c + grain(), 0.0, 1.0), 1.0);
}
)";

// 木星と土星のオーロラ（giant_aurora.h）。帯の中心の線からの距離の絵から帯の明るさを求め、高さの分布に沿って視線の上で足す
static const char* GIANT_AURORA_FS = R"(
#version 330
in vec3 fragDir;
uniform sampler2D texture0;   // 左: 北半球, 右: 南半球（極が中心、縁が余緯度 50°）。r: 帯の線からの距離（0.5 が線の上、外へ正、±5°）, g: 帯に沿ったむら
uniform vec3 camP;    // 惑星の中心から見たカメラ km（楕円体を球に直した座標）
uniform vec4 pole;    // 極の向きと、その向きに伸ばす割合
uniform vec3 sunP;
uniform vec3 axX;     // 絵の右と上の向き
uniform vec3 axY;
uniform vec4 level;   // x: 見える割合, y: 1 画素の長さ km, z: 惑星の半径 km
uniform vec4 shape;   // x: 一番明るい高さ km, y: 高さの幅 km, z: 帯の幅（標準偏差 km）, w: 帯より極側に広がる淡い光の割合
uniform vec3 low;     // 天頂から見た帯の真ん中の明るさ S10（下の方と上の方の色）
uniform vec3 high;
out vec4 finalColor;
float grain() { return (fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) - 0.5) / 255.0; }
float band(vec3 u, float blur) {   // blur: 1 歩・1 画素の長さ km。帯より長い時は、明るさの合計を保って帯を広げる
    float z = dot(u, pole.xyz), day = dot(u, sunP);
    if (abs(z) < 0.65 || day > 0.0) return 0.0;
    float c = acos(min(abs(z), 1.0)) / 0.872665;
    vec2 q = vec2(dot(u, axX), dot(u, axY));
    q = q / max(length(q), 1e-6) * c * 0.5 + 0.5;
    vec2 t = texture(texture0, vec2(clamp(q.x, 0.003, 0.997) * 0.5 + (z < 0.0 ? 0.5 : 0.0), q.y)).rg;
    float d = (t.r - 0.5) * 10.0 * 0.0174533 * level.z, w = sqrt(shape.z * shape.z + blur * blur);
    float arc = shape.z / w * exp(-0.5 * d * d / (w * w)) * (0.4 + 1.2 * t.g);
    return (arc + shape.w * (1.0 - smoothstep(-2.0 * w, 0.0, d))) * (1.0 - smoothstep(-0.15, 0.0, day));
}
vec3 eye(vec3 l) {   // 地球のオーロラと同じ: 暗い所では色を感じにくい
    float m = max(l.r, max(l.g, l.b));
    return mix(vec3(dot(l, vec3(0.1, 0.85, 0.05))), l, 0.12 + 0.88 * smoothstep(6.4, 9.2, log(max(m, 1.0))));
}
float below(float h) { return exp(-exp(-(h - shape.x) / shape.y)); }   // 高さ h より下で出る光の割合
void main() {
    vec3 v = normalize(fragDir);
    vec3 d = normalize(v + pole.xyz * dot(v, pole.xyz) * pole.w);
    float B = -dot(camP, d), P = length(cross(camP, d)), top = level.z + shape.x + 5.0 * shape.y, r2 = dot(camP, camP);
    if (P > top || (B < 0.0 && r2 > top * top)) discard;
    float hs = sqrt((top - P) * (top + P)), t0 = max(B - hs, 0.0), t1 = B + hs, g2 = (level.z - P) * (level.z + P);
    bool disc = g2 > 0.0 && B > 0.0;
    if (disc) t1 = max(B - sqrt(g2), 0.0);
    int n = disc ? 12 : 32;
    float ds = (t1 - t0) / float(n), h = sqrt(P * P + (t0 - B) * (t0 - B)) - level.z, F = below(h), blur = max(level.y, 0.4 * ds * P / level.z);
    vec3 light = vec3(0.0);
    for (int i = 0; i < 32; i++) {
        if (i >= n) break;
        float t = t0 + ds * float(i + 1), h1 = sqrt(P * P + (t - B) * (t - B)) - level.z, dh = h1 - h, hm = 0.5 * (h + h1), F1 = below(h1);
        float y = (hm - shape.x) / shape.y, w = abs(dh) > 0.02 * shape.y ? (F1 - F) / dh : exp(-y - exp(-y)) / shape.y;
        if (w * ds > 1e-4) light += w * ds * band((camP + d * (t - 0.5 * ds)) / (level.z + hm), blur) * mix(low, high, smoothstep(0.0, 3.0, y));
        h = h1;
        F = F1;
    }
    light = eye(light);
    float y = max(light.r, max(light.g, light.b));
    if (y < 1.0) discard;
    // 明るさの物差しは宇宙から見た地球のオーロラと同じ
    vec3 c = pow(light / y, vec3(1.0 / 1.5)) * 0.3 * (1.0 - exp(-pow(y / 820.0, 1.0 / 1.5) * 0.667 / 0.3)) + 0.5 * (1.0 - exp(-light / 13000.0 / 0.5));
    finalColor = vec4(clamp(c * level.x + grain(), 0.0, 1.0), 1.0);
}
)";

// 砂丘のタイルを描く（dunes.h）
static const char* DUNE_VS = R"(
#version 330
in vec3 vertexPosition;
void main() { gl_Position = vec4(vertexPosition.xy, 0.0, 1.0); }
)";
static const char* DUNE_FS = R"(
#version 330
out vec4 finalColor;
uniform vec3 org;      // xy: タイルの左下の画素の番号, z: 1 画素の大きさ（面の座標）
uniform vec2 vp;       // タイルの画像の中の位置
uniform vec3 duneA, duneU, duneV;
)" NOISE_GLSL R"(
float fw;
float lodW(float f) { return 1.0 - smoothstep(0.15, 0.5, f * fw); }
// 地球の砂丘: 標高の実測（90 m）から求めた向き・間隔・高さの地図（texture9）に従う列。場所ごとの平面波を複素数で混ぜ、位相を
// 断面の形に直す（向きや間隔が場所で変わっても途切れず、列の合流や終わりが自然にできる）
uniform sampler2D texture9;
uniform vec2 duneK;       // x: 天体の半径 m, y: 地図の間隔の下限 m
// S: 平面波を置く間隔 m、sc: 間隔に掛ける倍率、da: 向きのずれ、jit: 向きのばらつき。戻り値 xy: 複素数の値, zw: 位相の勾配（東・北）
vec4 duneWave(vec3 p, float la, float lo, float S, float sc, float lmin, float da, float jit, int salt) {
    float R = duneK.x;
    float y = la * R / S, fy = fract(y), wy = smoothstep(0.0, 1.0, fy);
    vec2 G = vec2(0.0), gr = vec2(0.0), gi = vec2(0.0);
    for (int r = 0; r < 2; r++) {
        float j = floor(y) + float(r), lc = j * S / R, cl = max(cos(lc), 0.02), n = max(1.0, floor(6.2831853 * R * cl / S)), x = lo / 6.2831853 * n;
        float wx = smoothstep(0.0, 1.0, fract(x)), sl = sin(lc);
        for (int c = 0; c < 2; c++) {
            float i = floor(x) + float(c), oc = i / n * 6.2831853, co = cos(oc), so = sin(oc);
            i = mod(i, n);
            vec4 d = textureLod(texture9, vec2(oc / 6.2831853 + 0.5, 0.5 - lc / 3.14159265), 0.0);
            vec2 e = d.rg * 2.0 - 1.0004;
            ivec3 id = ivec3(int(i), int(j), salt);
            float th = (duneK.y < 200.0 ? 1.0 : 0.5) * atan(e.y, e.x) + da + (hash1(id) - 0.5) * jit * (1.15 - min(length(e) * 1.15, 1.05));
            float k = 6.2831853 / max(duneK.y * exp2(d.b * 5.0) * sc, lmin) * (0.93 + 0.14 * hash1(id + ivec3(0, 0, 13)));
            vec3 q3 = (p - vec3(cl * co, sl, -cl * so)) * R;
            vec2 q = vec2(dot(q3, vec3(-so, 0.0, -co)), dot(q3, vec3(-sl * co, cl, sl * so)));
            vec2 kv = k * vec2(cos(th), sin(th));
            float ph = dot(q, kv) + 6.2831853 * hash1(id + ivec3(0, 0, 7)), w = (r == 0 ? 1.0 - wy : wy) * (c == 0 ? 1.0 - wx : wx);
            vec2 z = w * vec2(cos(ph), sin(ph));
            G += z; gr -= kv * z.y; gi += kv * z.x;
        }
    }
    return vec4(G, (G.x * gi - G.y * gr) / max(dot(G, G), 0.02));
}
// 断面: 峰が細く谷が広い。戻り値 x: 0〜1 の高さ, yz: 勾配（1/m）
vec3 duneRidge(vec4 g, float sharp) {
    float a = length(g.xy), c = g.x / max(a, 1e-4), s = g.y / max(a, 1e-4), u = 0.5 + 0.5 * c, k = smoothstep(0.05, 0.4, a);
    float h = pow(u, sharp);
    return vec3(h, -0.5 * sharp * pow(max(u, 1e-3), sharp - 1.0) * s * g.zw) * k;
}
// 火星の砂丘の断面: 風上はなだらか、風下（位相の進む側）は幅 f の急な斜面で、峰は鋭い
vec3 duneSlip(vec4 g, float f, float e) {
    float a = length(g.xy), u = fract(atan(g.y, g.x) / 6.2831853), k = smoothstep(0.05, 0.4, a), t = u / (1.0 - f);
    float h = t < 1.0 ? t * t * (3.0 - 2.0 * t) * 0.6 + 0.4 * t : (1.0 - u) / f;
    // 斜面の境目は、画素の段が見えないよう幅 e だけなだらかに（e: 画素の大きさ / 間隔）
    float w = smoothstep(-e, e, u + f - 1.0) * (1.0 - smoothstep(-e, e, u - 1.0)) + 1.0 - smoothstep(-e, e, u);
    float tt = clamp(t, 0.0, 1.0), d = mix((3.6 * tt * (1.0 - tt) + 0.4) / (1.0 - f), -1.0 / f, w);
    return vec3(h, d / 6.2831853 * g.zw) * k;
}
// 砂丘の起伏。戻り値 x: 高さ m, yz: 傾き（東・北）, w: 砂丘の割合。tone: 峰の明るさのむら（平均 0）
vec4 earthDunes(vec3 p, float la, float lo, vec2 uv, vec3 o, out float tone) {
    float R = duneK.x;
    tone = 0.0;
    vec4 d = textureLod(texture9, uv, 0.0);
    float H = d.a * d.a * 300.0, on = smoothstep(1.0, 4.0, H), lam = duneK.y * exp2(d.b * 5.0), coh = length(d.rg * 2.0 - 1.0004);
    float w1 = lodW(R / lam * 1.5);
    if (on <= 0.0 || w1 <= 0.0) return vec4(0.0, 0.0, 0.0, on);
    vec4 b = noised(p * (R / 2300.0) + o);   // 峰の蛇行と、高さのむら
    float bent = clamp(1.3 - coh, 0.15, 1.0);
    vec3 r = vec3(0.0);
    float far = smoothstep(0.55, 0.75, coh);   // よくそろった長い列は、平面波を広い間隔で置く
    vec3 q = p + b.yzw * (0.10 * lam / R * bent);
    if (duneK.y < 200.0) {   // 火星: 峰は間隔の 2 倍ほどごとに三日月形に曲がる
        float n = log2(lam / 125.0), var, i = floor(n), F = R / (260.0 * exp2(i));
        float m = n - i;
        vec4 c1 = noised(p * F + o * 3.0), c2 = noised(p * F * 0.5 + o * 3.0);
        vec4 c = vec4(mix(c1.x, c2.x, m), (c1.yzw * (1.0 - m) + c2.yzw * 0.5 * m) * F / R);
        var = 0.12 + 1.76 * smoothstep(0.2, 0.8, noised(p * F * 0.8 + o * 5.0).x);
        b.x = (var / 1.15 - 0.65) / 0.7;   // 下の amp が H × var になる
        q = p + b.yzw * (0.06 * lam / R);
        vec4 g = duneWave(q, la, lo, lam < 700.0 ? 3000.0 : 7000.0, 1.0, duneK.y, 0.0, 0.35, 3);
        float A = 6.2831853 * (0.6 + 1.3 * clamp(1.0 - coh, 0.0, 0.7)), t = A * (c.x - 0.5);   // 峰の位置を左右に揺らす
        g.xy = vec2(g.x * cos(t) - g.y * sin(t), g.x * sin(t) + g.y * cos(t));
        g.zw += A * vec2(dot(c.yzw, vec3(-sin(lo), 0.0, -cos(lo))), dot(c.yzw, vec3(-sin(la) * cos(lo), cos(la), sin(la) * sin(lo))));
        r = duneSlip(g, clamp(max(2.5 * fw * R / lam, H / lam * 1.6 * var), 0.03, 0.5), clamp(2.2 * fw * R / lam, 0.002, 0.2));   // 崩れる角度は同じなので、高い所ほど急斜面が広い
    } else {
        if (far < 1.0) r += (1.0 - far) * duneRidge(duneWave(q, la, lo, 3000.0, 1.0, 300.0, 0.0, 1.2, 3), 1.7);
        if (far > 0.0) r += far * duneRidge(duneWave(q, la, lo, 11000.0, 1.0, 300.0, 0.0, 0.5, 5), 1.9);
        float star = 1.0 - smoothstep(0.25, 0.6, coh);
        if (star > 0.0) {   // そろっていない所は、別の向きの峰が重なり、塊や星の形になる
            vec3 t = duneRidge(duneWave(p + b.yzw * (0.22 * lam / R), la, lo, 1900.0, 1.6, 300.0, 1.1, 2.6, 11), 1.0);
            float m = mix(1.0, 0.45 + 0.9 * t.x, star);
            r = vec3(r.x * m, r.yz * m + r.x * t.yz * (0.9 * star));
        }
    }
    float amp = H * (0.65 + 0.7 * b.x) * 1.15 * w1;
    r *= amp;
    tone = (r.x / max(H, 1.0) - 0.38 * w1) * on;
    float w2 = lodW(R / 110.0 * 1.5);
    if (w2 > 0.0) {   // 大きな砂丘の背に乗る小さな砂丘（間隔 約 60〜180 m。90 m の標高には写らないので推定）
        float l2 = clamp(lam / 8.0, 60.0, 180.0);
        vec3 t = duneRidge(duneWave(p + noised(p * (R / 260.0) + o).yzw * (16.0 / R), la, lo, 330.0, 0.125, 60.0, 0.45, 2.4, 17), 1.2);
        r += t * (l2 / 42.0 * w2 * (0.25 + 0.75 * smoothstep(0.05, 0.5, r.x / max(H, 1.0))));
    }
    r.yz *= 0.65 / max(0.65, length(r.yz));   // 砂の崩れる角（約 33°）より急にしない
    return vec4(r * on, on);
}

void main() {
    vec2 c = (org.xy + gl_FragCoord.xy - vp) * org.z;
    vec3 p = normalize(duneA + duneU * c.x + duneV * c.y);
    fw = org.z * 0.7;   // 画面側で遠いほど粗い段に混ぜるので、ここでは消し過ぎない
    float la = atan(p.y, length(p.xz)), lo = atan(-p.z, p.x), tone;
    vec4 d = earthDunes(p, la, lo, vec2(lo / 6.2831853 + 0.5, 0.5 - la / 3.14159265), vec3(61.0), tone);
    finalColor = vec4(vec3(clamp(tone, -1.0, 1.0), d.yz / 0.65) * 0.5 + 0.50196, d.w);
}
)";

// 地球の立体の雲（clouds.h）。1: 小さい画像に、雲の層を通る視線を刻んで明るさ・濃さ・奥行きを求める
static const char* CLOUD_FS = R"(
#version 330
in vec3 fragDir;
uniform sampler2D texture0;   // むらの立体の絵
uniform sampler2D covMap;     // 雲の分布
uniform vec3 axX;
uniform vec3 axZ;
uniform vec3 camP;    // 地球の中心から見たカメラ km（楕円体を球に直した座標）
uniform vec4 pole;    // 極の向きと、その向きに伸ばす割合
uniform vec3 sunP;
uniform vec4 level;   // x: 地球の半径 km, y: 辺りの地面の平均の高さ km
out vec4 finalColor;          // r: 明るさ, g: 濃さ, b・a: 奥行き（対数）
)" CLOUD_GLSL R"(
float dens(vec3 b, float c, float k) { return cloudDens(texture0, b, c, k, level.y, level.x); }
void main() {
    vec3 v = normalize(fragDir);
    vec3 d = normalize(v + pole.xyz * dot(v, pole.xyz) * pole.w);
    float B = -dot(camP, d), P2 = dot(camP, camP) - B * B, r = length(camP), R0 = level.x + level.y + CLOUD_LO, R1 = level.x + level.y + CLOUD_HI;
    finalColor = vec4(0.0);
    float q1 = R1 * R1 - P2, q0 = R0 * R0 - P2, qg = level.x * level.x - P2, t0, t1;
    if (q1 <= 0.0) return;
    if (r > R1) { if (B <= 0.0) return; t0 = B - sqrt(q1); t1 = q0 > 0.0 ? B - sqrt(q0) : B + sqrt(q1); }
    else if (r > R0) { t0 = 0.0; t1 = q0 > 0.0 && B > 0.0 ? B - sqrt(q0) : B + sqrt(q1); }
    else { if (qg > 0.0 && B > 0.0) return; t0 = B + sqrt(q0); t1 = B + sqrt(q1); }
    if (t0 > CLOUD_FAR) return;
    t1 = min(t1, CLOUD_FAR);
    mat3 M = mat3(vec3(axX.x, pole.x, axZ.x), vec3(axX.y, pole.y, axZ.y), vec3(axX.z, pole.z, axZ.z));   // 地球と一緒に回る座標へ
    vec3 o = M * camP, e = M * d, L = M * sunP;
    float c0 = cloudCover(covMap, o + e * t0), c1 = cloudCover(covMap, o + e * t1);
    // 2×2 画素で 4 通りにずらし、重ねる時にならす
    float jit = (mod(gl_FragCoord.x, 2.0) < 1.0 ? 0.0 : 0.5) + (mod(gl_FragCoord.y, 2.0) < 1.0 ? 0.125 : 0.375);
    float ph = 0.55 + 0.9 * pow(max(dot(d, sunP), 0.0), 8.0);
    float T = 1.0, sum = 0.0, tw = 0.0, ws = 0.0;
    // 遠いほど粗く刻む（(t + 1) が等比）。雲に入ったら 1 つ戻って細かく進み、抜けたら元の幅に戻す
    float k = log((t1 + 1.0) / (t0 + 1.0)) / 28.0, u = k * jit;
    float span = log((t1 + 1.0) / (t0 + 1.0));
    int fine = 0;
    for (int i = 0; i < 180; i++) {
        if (u >= span) break;
        float t = (t0 + 1.0) * exp(u) - 1.0;
        vec3 p = o + e * t;
        float c = cloudAmount(texture0, p, mix(c0, c1, (t - t0) / max(t1 - t0, 1e-3))), de = dens(p, c, smoothstep(6.0, 22.0, t));
        // 粗い刻み kc は、小さな雲しかない所（c が小さい）では、飛び越えて切れ目ができないように狭く。細かい刻み kf は雲が不透明になる厚さほど
        float kc = min(k, (c > 0.02 && c < 0.5 ? 0.14 + 0.014 * t : 0.9) / (min(t, 40.0) + 1.0)), kf = min(kc, (0.05 + 0.007 * t) / (t + 1.0)), st = fine > 0 ? kf : kc;
        if (de > 0.0 && fine == 0) {
            fine = int(kc / kf) + 2;
            u = max(u - kc + kf, 0.0);
            continue;
        }
        u += st;
        if (de <= 0.0) { fine = max(fine - 1, 0); continue; }
        fine = max(fine, 3);
        float ds = (t + 1.0) * st;
        float od = (dens(p + L * 0.12, c, 1.0) * 0.28 + dens(p + L * 0.55, c, 1.0) * 0.66) * 22.0;
        float h = (length(p) - R0) / (CLOUD_HI - CLOUD_LO);
        // 日光（何度も散らされる分をゆるい減り方で足す）と、空の光（上ほど明るい）
        float lit = (0.65 * exp(-od) + 0.35 * exp(-od * 0.22)) * (0.75 + 0.45 * ph) * 0.85 + 0.16 + 0.22 * h;
        float w = T * (1.0 - exp(-de * 28.0 * ds));
        sum += w * lit; tw += w * t; ws += w;
        T -= w;
        if (T < 0.02) { ws += T; sum += T * lit; tw += T * t; break; }
    }
    if (ws < 0.004) return;
    float A = ws * (1.0 - smoothstep(CLOUD_MID - 6.0, CLOUD_FAR, tw / ws)), z = clamp(log2(tw / ws / 0.02) / 13.0, 0.0, 1.0) * 255.0;
    finalColor = vec4(clamp(sum / ws * 0.8, 0.0, 1.0), A, floor(z) / 255.0, fract(z));
}
)";

// 2: 小さい画像を 3×3 でならして引き伸ばし、日光と空の色・手前の空気のかすみを付けて重ねる。奥行きを書くので、手前の山には隠れる
static const char* CLOUD_MIX_FS = R"(
#version 330
in vec3 fragDir;
uniform sampler2D texture0;
uniform vec4 proj;    // x: near, y: far, z: 1 km の長さ, w: 小さい画像の倍率
uniform vec3 fwd;
uniform vec3 camUp;
uniform vec4 air;     // x: 空気の濃さ, y: 高さの目盛り km, z: 見えている太陽の割合, w: 露出（PLANET_FS の exposure）
uniform vec3 beta;
uniform vec3 mie;
uniform vec3 ozone;
uniform vec3 sunP;
out vec4 finalColor;
)" AIR_SKY_GLSL R"(
void main() {
    vec2 q = gl_FragCoord.xy * proj.w - 1.0, f = fract(q);
    ivec2 i = ivec2(floor(q)), mx = textureSize(texture0, 0) - 1;
    float A = 0.0, S = 0.0, Z = 0.0;
    for (int k = 0; k < 9; k++) {
        ivec2 u = ivec2(k % 3, k / 3);
        vec4 c = texelFetch(texture0, clamp(i + u, ivec2(0), mx), 0);
        float w = 0.25 * (u.x == 1 ? 1.0 : u.x == 0 ? 1.0 - f.x : f.x) * (u.y == 1 ? 1.0 : u.y == 0 ? 1.0 - f.y : f.y) * c.g;
        A += w; S += w * c.r; Z += w * (c.b * 255.0 + c.a) / 255.0;
    }
    if (A < 0.004) discard;
    float t = 0.02 * exp2(Z / A * 13.0), z = t * proj.z * dot(normalize(fragDir), fwd);
    gl_FragDepth = clamp(proj.y / (proj.y - proj.x) * (1.0 - proj.x / max(z, 1e-9)), 0.0, 1.0);
    float el = dot(sunP, camUp), as = min(1.0 / (max(el, 0.0) + 0.06), 7.0) * 0.6;
    vec3 sun = exp(-beta * as - ozone * min(1.0 / (max(el, 0.0) + 0.03), 25.0) * 0.7) * 1.35 * twilightLight(el, air.z);
    sun = mix(sun, vec3(dot(sun, vec3(0.3, 0.5, 0.2))) * vec3(0.98, 1.0, 1.04), 0.6 * smoothstep(0.1, 0.5, el));
    vec3 c = 1.0 - exp(-S / A * sun * 2.8), v = normalize(fragDir);
    // 遠い雲ほど、地面に貼った平らな雲（PLANET_FS の cl と expo）と同じ明るさに寄せる（移り変わる所で段差ができないように）
    vec3 fl = (max(el, 0.0) * air.z * exp(-beta * max(as / 0.6 - 1.0, 0.0) * 0.6) + 0.01) * (0.35 + 0.65 * S / A / 0.75);
    if (air.w > 1.0) {
        fl *= air.w;
        fl = mix(fl, 0.75 + 0.25 * (1.0 - exp(-(fl - 0.75) / 0.25)), step(0.75, fl));
    }
    c = mix(c, min(fl, 1.0), smoothstep(12.0, 45.0, t));
    vec3 T = exp(-(beta + 0.02) * air.x * t / air.y);
    c = c * T + airSky(v, camUp, sunP, air.x, beta, mie, ozone, air.z, 0.0) * (1.0 - T);
    finalColor = vec4(c, A);
}
)";
// 太陽のまぶしさ（2D）を、太陽の前の雲の濃さだけ弱める
static const char* CLOUD_GLARE_FS = R"(
#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform sampler2D covMap;   // 立体の雲の小さい画像
uniform vec2 sunPx;         // 太陽の位置（小さい画像の画素）
out vec4 finalColor;
void main() {
    float a = 0.0;
    ivec2 mx = textureSize(covMap, 0) - 1;
    for (int k = 0; k < 9; k++) a += texelFetch(covMap, clamp(ivec2(sunPx) + ivec2(k % 3, k / 3) - 1, ivec2(0), mx), 0).g / 9.0;
    finalColor = texture(texture0, fragTexCoord) * fragColor;
    finalColor.a *= 1.0 - a;
}
)";

// 宇宙から見た雷（lightning.h）: 雲の中で光り、雲の厚い所を通して見える
static const char* LIGHTNING_VS = R"(
#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp;
out vec3 fragPos;
out vec2 fragUV;
out float fragA;
void main() {
    fragPos = vertexPosition; fragUV = vertexTexCoord; fragA = vertexColor.r * 4.0;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";
static const char* LIGHTNING_FS = R"(
#version 330
in vec3 fragPos;
in vec2 fragUV;       // 光の半径を 1 とした位置
in float fragA;       // 明るさ
uniform sampler2D texture0;   // 雲の分布
uniform vec3 camP;    // 地球の中心（描画座標）
uniform vec3 axX;     // 地球と一緒に回る座標の軸
uniform vec3 axY;
uniform vec3 axZ;
out vec4 finalColor;
float hash3(vec3 p) { p = fract(p * 0.3183099 + 0.1); p *= 17.0; return fract(p.x * p.y * p.z * (p.x + p.y + p.z)); }
float vn(vec3 x) {
    vec3 i = floor(x), f = fract(x);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(mix(hash3(i), hash3(i + vec3(1, 0, 0)), f.x), mix(hash3(i + vec3(0, 1, 0)), hash3(i + vec3(1, 1, 0)), f.x), f.y),
               mix(mix(hash3(i + vec3(0, 0, 1)), hash3(i + vec3(1, 0, 1)), f.x), mix(hash3(i + vec3(0, 1, 1)), hash3(i + vec3(1, 1, 1)), f.x), f.y), f.z);
}
void main() {
    float r2 = dot(fragUV, fragUV);
    if (r2 > 9.0) discard;
    vec3 q = fragPos - camP, u = normalize(vec3(dot(q, axX), dot(q, axY), dot(q, axZ)));
    vec2 uv = vec2(atan(-u.z, u.x) / 6.2831853 + 0.5, 0.5 - asin(clamp(u.y, -1.0, 1.0)) / 3.14159265);
    float cov = smoothstep(0.08, 0.6, textureLod(texture0, uv, 0.0).r);
    // 雲のこぶ（約 7 km と 3 km）で光の通り方がむらになる
    float px = fwidth(fragUV.x) + fwidth(fragUV.y), k = 1.0 - smoothstep(0.3, 0.9, px);
    float lump = mix(1.0, 0.45 + 0.75 * vn(u * 900.0) + 0.35 * (vn(u * 2100.0) - 0.5), k);
    float g = exp(-r2) + 0.18 * exp(-r2 * 0.42);
    g *= smoothstep(9.0, 5.0, r2);
    float a = fragA * g * lump * (0.6 + 0.4 * cov);   // 雲の画像は 1 日の姿なので、薄い所でも雷雲はあるとする
    finalColor = vec4((1.0 - exp(-a * vec3(1.25, 1.42, 1.75))), 1.0);
}
)";

// 衛星の噴水・噴煙（plumes.h）。天体を中心に天体と一緒に回る座標（半径 1）で、視線に沿って明るさを足す。天体に隠れる所と、
// 天体の影の中は計算で除く
#define PLUME_GLSL R"(
uniform vec3 axX;          // 天体と一緒に回る座標の軸（描画座標）
uniform vec3 axY;
uniform vec3 axZ;
uniform vec3 camP;         // カメラの位置（天体と一緒に回る座標、半径 1）
uniform vec3 sunP;         // 太陽の向き（同上）
// 点 p に日光が当たる割合（天体の影。縁は w だけぼかす）
float lit(vec3 p, float w) {
    float a = dot(p, sunP);
    return a > 0.0 ? 1.0 : smoothstep(1.0 - w, 1.0 + w, length(p - sunP * a));
}
// 向き d の視線が天体（半径 1 の球）に当たる距離（当たらなければ -1）。back: 後ろの地面の明るさの目安（面の明るさ alb）
float hitBody(vec3 d, float alb, out float back) {
    float tc = -dot(camP, d);
    vec3 m = camP + d * tc;
    float h2 = 1.0 - dot(m, m);
    back = 0.0;
    if (h2 <= 0.0 || tc <= 0.0) return -1.0;
    float t = max(tc - sqrt(h2), 0.0);
    back = alb * max(0.0, dot(camP + d * t, sunP));
    return t;
}
)"

// エンケラドゥス: 98 個の噴流を細い円錐（解析的な積分）、まわりに広がる粒を 9 つの広い円錐（視線を刻む）で表す。画素ごとに計算すると
// 重い（内蔵 GPU で 1 フレーム 40 ms）ので、画面に張った格子の頂点で計算して補間する。天体の縁で途切れないよう、天体より手前の分と
// 向こうの分を分けて求め、向こうの分を隠すかどうかだけを画素ごとに決める
static const char* GEYSER_VS = R"(
#version 330
in vec3 vertexPosition;    // 格子の中の位置 0..1
uniform vec4 rect;         // 格子を張る範囲（画面の座標 -1..1）: 左, 下, 右, 上
uniform vec3 viewX;        // カメラの右・上（画面の端までの長さ）と前（描画座標）
uniform vec3 viewY;
uniform vec3 viewZ;
uniform float cell;        // 格子の間隔の半分の角度 rad
uniform vec4 jetP[98];     // 噴流の口の向き, w: 割合
uniform vec4 jetA[98];     // 噴き出す向き
uniform vec4 wide[9];      // 広がる粒の口の向き, w: 割合
out vec3 fragDir;
out vec2 fragSum;          // 手前の分, 向こうの分
)" PLUME_GLSL R"(
const float R_EN = 252.1;
// 高さ z（半径 1）の明るさ（幅で積分した I/F、高さ 85 km を 1 とする）。測定（高さ 50〜450 km）は Z = sqrt(z / (1 + z)) に
// ほぼ比例して減る。1500 km までになめらかに消す（その先は E 環へ広がる）
float profile(float z) {
    float Z = sqrt(max(z, 0.0) / (1.0 + max(z, 0.0)));
    return max(0.0, 1.926 - 1.852 * Z) * (1.0 - smoothstep(2.5, 5.0, z));
}
float narrow(float z) { return 0.7 * exp(-z * R_EN / 120.0); }   // 細い噴流に残っている割合（目安）

// 広がる粒（半角 約 15°（1σ）の円錐）の、距離 ta から tb までの和。口の近くを細かく刻む（tm・dm: 最も近づく所の距離と間隔）
float spread(vec3 o, vec3 d, float ta, float tb, float tm, float dm) {
    if (tb <= ta) return 0.0;
    const int N = 9;
    float a0 = atan((ta - tm) / dm), da = (atan((tb - tm) / dm) - a0) / float(N), sum = 0.0;
    for (int k = 0; k < N; k++) {
        float tt = tan(a0 + (float(k) + 0.5) * da);
        vec3 p = o + d * (tm + dm * tt);
        float r = length(p), z = max(r - 1.0, 0.0);
        float pr = profile(z) * (1.0 - narrow(z)) * lit(p, 0.01);
        float sg = 14.0 / R_EN + 0.27 * z, v = 0.0;
        for (int i = 0; i < 9; i++) {
            vec3 e = p - wide[i].xyz * r;
            v += wide[i].w * exp(-dot(e, e) / (2.0 * sg * sg));
        }
        sum += pr * v / (6.2832 * sg * sg) * dm * (1.0 + tt * tt) * da;
    }
    return sum;
}
void main() {
    vec2 n = mix(rect.xy, rect.zw, vertexPosition.xy);
    gl_Position = vec4(n, 0.0, 1.0);
    fragDir = viewZ + viewX * n.x + viewY * n.y;
    vec3 w = normalize(fragDir);
    vec3 d = vec3(dot(w, axX), dot(w, axY), dot(w, axZ)), o = camP;
    fragSum = vec2(0.0);
    float tc = -dot(o, d);
    vec3 m = o + d * tc;
    float m2 = dot(m, m);
    if (m2 >= 36.0) return;
    float ht = sqrt(36.0 - m2), hs = sqrt(max(1.0 - m2, 0.0));   // 噴水の届く球と、天体を通る長さの半分
    if (dot(o + d * max(tc, 0.0), o + d * max(tc, 0.0)) < 5.8) {
        for (int i = 0; i < 98; i++) {
            vec3 p = jetP[i].xyz, a = jetA[i].xyz, w0 = o - p;
            float b = dot(d, a), D = dot(d, w0), E = dot(a, w0), den = max(1.0 - b * b, 0.004);
            float s = clamp((E - b * D) / den, 0.0, 1.5);
            float t = b * s - D, tp = max(t, 0.0);
            vec3 q = p + a * s;
            float sg = 0.6 / R_EN + 0.07 * s;                       // 太さ: 半角 約 4°（1σ）
            float px = cell * tp, s2 = sg * sg + px * px;           // 格子より細かい噴流は格子の太さで（明るさの合計は同じ）
            vec3 e = o + d * tp - q;
            float g = dot(e, e) / (2.0 * s2);
            if (g > 12.0) continue;
            float z = length(q) - 1.0;
            float v = jetP[i].w * profile(z) * narrow(z) * exp(-g) / (2.5066 * sqrt(s2) * sqrt(den))
                    * smoothstep(-1.0, 1.0, t / sg + 0.5) * lit(q, 0.004 + sg);
            float f = smoothstep(-0.5, 0.5, (tc - t) / sqrt(s2));
            fragSum += v * vec2(f, 1.0 - f);
        }
    }
    float tm = dot(vec3(0.0, -1.0, 0.0) - o, d), dm = max(length(o + d * tm - vec3(0.0, -1.0, 0.0)), 0.12);
    fragSum.x += spread(o, d, max(tc - ht, 0.0), tc - hs, tm, dm);
    fragSum.y += spread(o, d, max(tc + hs, 0.0), tc + ht, tm, dm);
}
)";
static const char* GEYSER_FS = R"(
#version 330
in vec3 fragDir;
in vec2 fragSum;
uniform vec2 info;         // x: 明るさ, y: 表示で持ち上げる倍率
out vec4 finalColor;
)" PLUME_GLSL R"(
void main() {
    vec3 w = normalize(fragDir);
    vec3 d = vec3(dot(w, axX), dot(w, axY), dot(w, axZ));
    float back, tHit = hitBody(d, 0.95, back);
    float I = max(tHit >= 0.0 ? fragSum.x : fragSum.x + fragSum.y, 0.0) * info.x / 252.1;
    // 散乱の強さ（散乱角 22°（位相角 158°）を 1 とする）。氷の粒は光を前へ強く散らす。g = 0.94 は、散乱角 2.4° の全体の明るさ
    // （Ingersoll & Ewald 2011: 5,400 km²）が 22° の約 135 倍になることに合わせた値。90° より後ろは推定
    const float g = 0.94;
    I *= pow((1.0 + g * g - 2.0 * g * 0.92718) / (1.0 + g * g - 2.0 * g * dot(d, sunP)), 1.5);
    I *= mix(info.y, 1.0, clamp(back * 1.5, 0.0, 1.0));             // 明るい地面の手前では持ち上げない
    I = I / (1.0 + I);
    float v = pow(pow(back, 2.2) + I, 0.4545) - back;
    v += (fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) - 0.5) / 255.0;   // 8 bit の段を目立たなく
    finalColor = vec4(vec3(0.93, 0.97, 1.0) * max(v, 0.0), 0.0);
}
)";

// 大気圏突入の光（app/reentry.h）。機体の前で押し縮められた空気の層、縁から後ろへ流れて細くくびれてから広がる尾、赤熱したシールドを、
// 視線に沿って足し合わせる。長さは機体の半径を 1 とし、原点はシールドの先、+Z が後ろ
static const char* ENTRY_VS = R"(
#version 330
in vec3 vertexPosition;
uniform mat4 mvp;
out vec3 fragDir;
void main() {
    fragDir = vertexPosition;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";
static const char* ENTRY_FS = R"(
#version 330
in vec3 fragDir;           // カメラから見た向き（描画座標）
uniform vec3 camP;         // カメラの位置（突入の座標, m）
uniform vec4 shape;        // x 半径 m, y シールドの奥行き, z 後ろの端, w 後ろの端の半径（半径 1。負なら球形）
uniform vec3 glow;         // x 明るさ, y 尾の明るさが 1/e になる長さ, z 尾の終わり（半径 1）
uniform vec3 wall;         // シールドの表面の赤熱
uniform vec3 capCol;       // 前の空気の色
uniform vec3 wakeCol;      // 尾の色
uniform float clock;       // 秒
uniform vec3 axX;
uniform vec3 axY;
uniform vec3 axZ;
out vec4 finalColor;
float h3(vec3 p) { p = fract(p * vec3(0.1031, 0.1030, 0.0973)); p += dot(p, p.yzx + 33.33); return fract((p.x + p.y) * p.z); }
float noise3(vec3 p) {
    vec3 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(mix(h3(i), h3(i + vec3(1, 0, 0)), f.x), mix(h3(i + vec3(0, 1, 0)), h3(i + vec3(1, 1, 0)), f.x), f.y),
               mix(mix(h3(i + vec3(0, 0, 1)), h3(i + vec3(1, 0, 1)), f.x), mix(h3(i + vec3(0, 1, 1)), h3(i + vec3(1, 1, 1)), f.x), f.y), f.z);
}
// 前の面の位置（shape.w が負: 球形の機体）
float front(float r) { return shape.w < 0.0 ? 1.0 - sqrt(max(1.0 - r * r, 0.0)) : shape.y * r * r; }
// 機体の中か
bool inside(vec3 p) {
    if (shape.w < 0.0) return length(p - vec3(0.0, 0.0, 1.0)) < 1.0;
    float r = length(p.xy), z0 = shape.y;
    if (p.z < shape.y * r * r || p.z > shape.z) return false;
    return p.z < z0 ? r < 1.0 : r < mix(1.0, shape.w, (p.z - z0) / (shape.z - z0));
}
// 尾の光る所の半径: 縁から後ろの端の少し後ろまで細くくびれ、その後ゆっくり広がる
float wakeR(float z) {
    if (shape.w < 0.0 && z < 1.0) return sqrt(max(z * (2.0 - z), 0.0)) + 0.08;   // 球の前の半分に沿う
    float y0 = shape.y, n = shape.z + 1.0, k = clamp((z - y0) / (n - y0), 0.0, 1.0);
    return z < n ? mix(1.08, 0.50, k * k * (3.0 - 2.0 * k)) : 0.50 * pow(z / n, 0.42);
}
vec3 emit(vec3 p) {
    float r = length(p.xy), z = p.z, y0 = shape.w < 0.0 ? 0.5 : shape.y, soft = shape.w < 0.0 ? 0.45 : 0.1;
    vec3 e = vec3(0.0);
    // 前の空気の層: 衝撃波（シールドの少し前。縁の外では後ろへ曲がる）と機体の間
    float q = max(r - 1.0, 0.0), zs = front(min(r, 1.0)) - 0.07 * (1.0 + 0.8 * r * r) + q * (1.1 + 1.4 * q);
    float rho = length(p - vec3(0.0, 0.0, 1.0)) - 1.0;   // 球の表面からの高さ
    float layer = shape.w < 0.0 ? (1.0 - smoothstep(0.04, 0.12, rho)) * exp(-max(z - y0, 0.0) / 0.45) : smoothstep(0.0, 0.05, z - zs) * exp(-max(z - y0, 0.0) / 0.45) * (1.0 - smoothstep(0.02, 0.42, q));
    e += capCol * layer * 3.6 / (1.0 + 0.12 * glow.x);
    // 縁から後ろへ流れる光の筋と尾
    if (z > y0 - soft) {
        float R = wakeR(z), back = smoothstep(shape.z - 0.3, shape.z + 2.0, z);
        float w = mix(0.13, 0.55 * R, back), d = (shape.w < 0.0 && z < 1.0 ? rho - 0.08 : r - mix(R, 0.0, back)) / w;
        float body = exp(-d * d);
        body *= smoothstep(y0 - soft, y0 + 0.05 + soft, z) * pow(1.0 - smoothstep(0.25, 1.0, z / glow.z), 1.5);
        if (body > 0.004) {
            float flow = clock * 9.0;
            vec2 u = p.xy / max(R, 0.2);
            float s = noise3(vec3(u * 3.4, z * 0.30 - flow)) * 0.6 + noise3(vec3(u * 7.5 + 11.0, z * 0.55 - flow * 1.7)) * 0.4;
            float puff = 0.5 + 0.35 * sin(z * 0.9 - flow * 2.3 + 2.0 * u.x) * sin(z * 0.37 - flow * 1.1 + 1.6 * u.y);
            float near = exp(-(z - y0) / 2.2), far = exp(-z / glow.y);
            e += mix(wakeCol, capCol, 0.65 * near) * body * (0.12 + 1.75 * s * s * (0.5 + puff)) * (0.9 * near / (1.0 + 0.45 * glow.x) + 0.42 * far);
        }
    }
    return e;
}
void main() {
    vec3 rd = normalize(vec3(dot(fragDir, axX), dot(fragDir, axY), dot(fragDir, axZ)));
    vec3 ro = camP / shape.x, col = vec3(0.0);
    // まぶしさ: 前の空気の層のまわりのにじみ
    vec3 c0 = vec3(0.0, 0.0, 0.15) - ro;
    float tc = max(dot(c0, rd), 0.0), d2 = dot(c0 - rd * tc, c0 - rd * tc);
    col += capCol * glow.x * 0.035 / (1.0 + 2.2 * d2) * max(0.0, 1.0 - d2 / 5.5);
    // 光のある円錐台の範囲を、軸に近い所を細かく刻んで進む
    float rm = max(1.6, wakeR(glow.z) * 1.7), a = dot(rd.xy, rd.xy), b = dot(ro.xy, rd.xy), c = dot(ro.xy, ro.xy) - rm * rm, dd = b * b - a * c;
    if (dd > 0.0 && a > 1e-9) {
        dd = sqrt(dd);
        float t0 = max((-b - dd) / a, 0.0), t1 = (-b + dd) / a;
        float za = (-0.35 - ro.z) / rd.z, zb = (glow.z - ro.z) / rd.z;
        t0 = max(t0, min(za, zb));
        t1 = min(t1, max(za, zb));
        float t = t0, k0 = 0.4 + 0.6 * fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));   // 縞が出ないよう、最初の刻みをずらす
        for (int i = 0; i < 72 && t < t1; i++) {
            vec3 p = ro + rd * t;
            float r = length(p.xy);
            // 機体のまわりは細かく、尾の中は太さに合わせて、光の無い所は光の縁の近くまで一度に進む
            float back = max(p.z - shape.z - 0.5, 0.0), R = max(1.75 * wakeR(max(p.z, 0.0)), 1.75 - 0.30 * back);
            float h = clamp(0.065 + 0.03 * back, 0.065, 0.09 * R + 0.02), gap = max(r - R - 0.02 * back, -p.z - 0.3);
            if (shape.w < 0.0) {   // 球: 光は表面のすぐそばだけなので、そこまで一度に進む
                float W = wakeR(max(p.z, 0.0));
                h = clamp(0.075 + 0.08 * back, 0.075, 0.26 * W + 0.02);
                gap = max(p.z < 1.0 ? length(p - vec3(0.0, 0.0, 1.0)) - 1.42 : r - mix(W + 0.34, 1.4 * W, smoothstep(shape.z - 0.3, shape.z + 2.0, p.z)), -p.z - 0.3);
            }
            h = min(max(h, 0.75 * gap) * k0, t1 - t);
            k0 = 1.0;
            bool hit = inside(ro + rd * (t + h));
            if (hit) {   // 機体の表面まで
                float lo = 0.0, hi = h;
                for (int k = 0; k < 6; k++) { float m = 0.5 * (lo + hi); if (inside(ro + rd * (t + m))) hi = m; else lo = m; }
                h = hi;
            }
            col += emit(ro + rd * (t + 0.5 * h)) * glow.x * h;
            t += h;
            if (hit) {   // 前の面は赤熱している
                p = ro + rd * t;
                col += wall * (0.65 + 0.45 * exp(-2.0 * dot(p.xy, p.xy))) * (shape.w < 0.0 ? pow(max(1.0 - p.z, 0.0), 1.5) : 1.0 - smoothstep(shape.y - 0.02, shape.y + 0.10, p.z));
                break;
            }
        }
    }
    finalColor = vec4(1.0 - exp(-col), 1.0);
}
)";

// イオ: 噴出口から仰角 35° 以上へ一様に飛び出した粒が弾道で落ちる時の濃さ（傘の形は、粒の道が折り返す所に集まるため）。噴煙を囲む
// 箱の裏の面だけを描くので、カメラが中にいても外にいても 1 画素に 1 回で済む
static const char* PLUME_VS = R"(
#version 330
in vec3 vertexPosition;
uniform mat4 mvp;
out vec3 fragDir;
void main() {
    fragDir = vertexPosition;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";
static const char* PLUME_FS = R"(
#version 330
in vec3 fragDir;           // カメラから見た向き（描画座標）
uniform float bright;      // 明るさ
uniform vec4 vent;         // 噴出口の向き, w: 高さ（半径 1）
uniform vec3 look;         // x 濃さ, y 巨大な噴煙（1。中心の柱が薄い）, z 視線の刻みの数
out vec4 finalColor;
)" PLUME_GLSL R"(
// イオの噴煙の濃さ。r: 噴出口からの水平の距離, z: 高さ（噴煙の高さを 1 とする）
float fountain(float r, float z) {
    float q = 1.0 - z - r * r * 0.25;
    if (z < 0.0 || q < -0.06) return 0.0;
    float S = sqrt(max(q, 0.0) + 0.03 * (1.0 - max(q, 0.0))), v = 0.0;   // 0.03: 飛び出す速さのばらつき（噴出口では 0）
    for (int k = 0; k < 2; k++) {
        float h = 2.0 * (k == 0 ? 1.0 + S : 1.0 - S);
        v += smoothstep(0.55, 0.85, h / max(r, 1e-5)) / (r * r + h * h + 1e-4);
    }
    return v / S * smoothstep(-0.06, 0.06, q) * mix(1.0, smoothstep(0.1, 0.9, length(vec2(r, z))), look.y);
}

void main() {
    vec3 w = normalize(fragDir);
    vec3 d = vec3(dot(w, axX), dot(w, axY), dot(w, axZ)), o = camP;
    float back, tHit = hitBody(d, 0.75, back);
    // 噴出口を中心に、噴煙の高さの 2.3 倍の球の中
    float H = vent.w;
    vec3 c = vent.xyz;
    float tm = dot(c - o, d);
    vec3 e = o + d * tm - c;
    float rb = 2.3 * H, rr = rb * rb - dot(e, e);
    if (rr <= 0.0) discard;
    // 噴煙の上端の高さの球の中だけを刻む
    float tc = -dot(o, d), top = 1.0 + 1.07 * H;
    vec3 m = o + d * tc;
    float hr = top * top - dot(m, m);
    if (hr <= 0.0) discard;
    hr = sqrt(hr);
    rr = sqrt(rr);
    float t0 = max(max(tm - rr, tc - hr), 0.0), t1 = min(tm + rr, tc + hr);
    if (tHit >= 0.0) t1 = min(t1, tHit);
    if (t1 <= t0) discard;
    float dm = max(length(e), 0.01 * H), a0 = atan((t0 - tm) / dm), a1 = atan((t1 - tm) / dm);
    int N = int(look.z);
    float jit = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
    float tau = 0.0, I = 0.0;
    for (int k = 0; k < N; k++) {
        float tt = tan(mix(a0, a1, (float(k) + jit) / float(N)));
        vec3 p = o + d * (tm + dm * tt);
        float dt = dm * (1.0 + tt * tt) * (a1 - a0) / float(N) / H;
        float r = length(p), z = (r - 1.0) / H;
        float x = length(p / r - c) / H;
        float dn = fountain(x, z) * look.x * dt;
        if (dn <= 0.0) continue;
        I += exp(-tau) * (1.0 - exp(-dn)) * lit(p, 0.002);
        tau += dn;
    }
    I *= bright;
    float a = 1.0 - exp(-tau);
    float b2 = back * (1.0 - a);
    float v = pow(pow(b2, 2.2) + I, 0.4545) - b2;
    finalColor = vec4(vec3(0.92, 0.96, 1.0) * v, a);
}
)";

// 惑星の環を近くから見た時の描き方（ringice.h）と、土星の環の氷の粒。粒を大きさの倍ごとに 8 つの組に分け、組ごとの格子を視線でたどる
static const char* RINGICE_FS = R"(
#version 330
in vec3 fragDir;
uniform sampler2D texture0;   // 環の不透明度
uniform vec3 axX;
uniform vec3 axY;
uniform vec3 axZ;
uniform vec4 camP;       // 環の座標でのカメラ: x, z は km、y は面からの高さ m、w は 1 画素の角度
uniform vec3 sunL;
uniform vec3 fwd;
uniform vec4 ringInfo;   // x: 表の内側 km, y: 表の幅 km, z: 平らな環を描く範囲の手前の端 km, w: 土星の半径 km
uniform vec3 c1;
uniform vec3 c2;
uniform ivec3 cellBase[8];
uniform vec3 cellFrac[8];
uniform float share[8];  // 組ごとの、光をさえぎる割合
uniform vec4 wake;       // xy: ウェイクを横切る向き, z: 強さ
uniform vec4 wakeBase;
uniform vec4 opt;        // x: 1 なら細い環を濃くする（天王星・海王星）, y: 海王星の弧の位置 rad（無ければ -1）, z: 1 なら氷の粒を描く
out vec4 finalColor;
)" NOISE_GLSL RING_ARC_GLSL R"(
float fw;
float g_tau;             // 面に垂直な光学的厚さ
float lodW(float f) { return 1.0 - smoothstep(0.15, 0.5, f * fw); }
int layers(int k) { return k < 2 ? 1 : k == 2 ? 2 : k == 3 ? 3 : k == 4 ? 4 : k == 5 ? 6 : k == 6 ? 10 : 16; }
float cellSize(int k) { return k == 0 ? 24.0 : 10.0 / float(layers(k)); }
float topR(int k) { return 8.0 / float(1 << k); }

// 平らな環（PLANET_FS の kind 4）と同じ濃さ
float density(float rkm, float d, float spread, vec2 q) {
    float u = (rkm - ringInfo.x) / ringInfo.y;
    if (u <= 0.0 || u >= 1.0) return 0.0;
    float n = 0.0, a = 0.5, f = 0.03;
    for (int i = 0; i < 9; i++) {
        float w = lodW(f * ringInfo.w);
        if (w <= 0.0) break;
        n += a * w * vnoise(vec3(rkm * f, 0.0, float(i) * 3.1));
        a *= 0.6; f *= 2.7;
    }
    d *= 0.85 + 0.3 * n;
    if (opt.y > -0.5 && abs(rkm - 62932.0) < 60.0) d = 1.0 - exp(log(1.0 - min(d, 0.99)) * adamsArcs(q, opt.y));
    if (opt.x > 0.5) d = 1.0 - exp(log(1.0 - min(d, 0.99)) * pow(spread, 0.75));
    return d;
}
// ウェイクの濃淡（平均 1）。p: カメラからの位置 m
float wakeAt(vec2 p, float t) {
    if (wake.z <= 0.0) return 1.0;
    float w = 1.0 - smoothstep(0.08, 0.35, t * camP.w / 55.0);
    if (w <= 0.0) return 1.0;
    vec2 q = wakeBase.zw + vec2(dot(p, wake.xy) / 55.0, dot(p, vec2(-wake.y, wake.x)) / 260.0);
    vec2 g = floor(q), f = q - g; f = f * f * (3.0 - 2.0 * f);
    ivec3 i = ivec3(ivec2(wakeBase.xy) + ivec2(g), 77);
    float n = mix(mix(hash1(i), hash1(i + ivec3(1, 0, 0)), f.x), mix(hash1(i + ivec3(0, 1, 0)), hash1(i + ivec3(1, 1, 0)), f.x), f.y);
    return mix(1.0, 0.25 + 1.5 * smoothstep(0.15, 0.85, n), w * wake.z);
}
float occupy(int k) {
    float s = cellSize(k), a = topR(k) * 0.72;
    return min(0.85, g_tau * share[k] * s * s / (float(layers(k)) * 3.1416 * a * a));
}
float drawFar(int k) { return topR(k) * 0.72 / camP.w / 1.4; }   // 半径が 1.4 画素になる距離

// 組 k の粒に当たるか。o, d: カメラからの位置 m と向き
float vnoiseAt(vec3 x, ivec3 o) { vec3 f = floor(x); return noisedAt(ivec3(f) + o, x - f).x; }
bool march(int k, vec3 o, vec3 d, float t0, float t1, int steps, bool shadowRay, inout float best, inout vec3 N, inout float seed) {
    float s = cellSize(k), half_ = 0.5 * s * float(layers(k)), y0 = camP.y + o.y;
    float a = (-half_ - y0) / d.y, b = (half_ - y0) / d.y;
    t0 = max(t0, min(a, b)); t1 = min(min(t1, max(a, b)), best);
    if (t0 >= t1) return false;
    float p = occupy(k);
    if (p < 1e-4) return false;
    vec3 g0 = cellFrac[k] + o / s, dg = d / s, g = g0 + dg * (t0 + 1e-3 * s);
    vec3 c = floor(g), st = sign(d), inv = 1.0 / max(abs(dg), vec3(1e-9));
    vec3 tm = ((c + max(st, 0.0)) - g0) * st * inv;
    int ny = layers(k);
    for (int i = 0; i < steps; i++) {
        ivec3 id = cellBase[k] + ivec3(c);
        if (id.y >= 0 && id.y < ny) {
            uint h = hashu(id * 8 + ivec3(k, 0, 0));
            float r0 = float(h & 1023u) / 1023.0;
            if (r0 < p * 1.85) {
                float r1 = float((h >> 10) & 1023u) / 1023.0, r2 = float((h >> 20) & 1023u) / 1023.0;
                uint h2 = h * 747796405u + 2891336453u; h2 ^= h2 >> 15;
                float r3 = float(h2 & 1023u) / 1023.0, r4 = float((h2 >> 10) & 1023u) / 1023.0, r5 = float((h2 >> 20) & 1023u) / 1023.0;
                float rad = topR(k) * exp2(-r1), room = max(0.5 * s - rad * 1.0, 0.0);
                vec3 ctr = (c + 0.5 - cellFrac[k]) * s + (vec3(r2, r3, r4) - 0.5) * 2.0 * room * vec3(1.0, k == 0 ? 0.5 : 1.0, 1.0);
                float dist = length(ctr);
                rad = min(rad, max(dist - 1.5, 0.0) * 0.7);   // カメラにぶつかる粒は、中に入らないよう縮める
                if (r0 < p * wakeAt(ctr.xz, dist) && (shadowRay || dist < drawFar(k) * (0.6 + 0.4 * r5))) {
                    // 少しつぶれた、向きのばらばらな楕円体
                    vec3 ax = normalize(vec3(r5, r3, r2) - 0.5 + 1e-3);
                    float sq = 0.35 * r4;
                    vec3 oc = o - ctr, e = d + ax * dot(d, ax) * sq, q = oc + ax * dot(oc, ax) * sq;
                    float A = dot(e, e), B = dot(q, e), C = dot(q, q) - rad * rad, D = B * B - A * C;
                    if (D > 0.0) {
                        float t = (-B - sqrt(D)) / A;
                        if (rad > 6.0 * dist * camP.w && !shadowRay) {   // 大きく見える粒はでこぼこの形に
                            ivec3 o3 = ivec3(h & 4095u);
                            for (int j = 0; j < 3; j++) {
                                vec3 m = normalize(q + e * t) * 1.7 + 8.0;
                                float R2 = rad * (0.72 + 0.28 * vnoiseAt(m, o3)); 
                                D = B * B - A * (dot(q, q) - R2 * R2);
                                if (D <= 0.0) break;
                                t = (-B - sqrt(D)) / A;
                            }
                            if (D <= 0.0) t = -1.0;
                        }
                        if (t > t0 && t < best) {
                            best = t;
                            vec3 n = q + e * t;
                            N = normalize(n + ax * dot(n, ax) * sq); seed = r5 + float(k);
                            return true;
                        }
                    }
                }
            }
        }
        float tn = min(tm.x, min(tm.y, tm.z));
        if (tn > t1) return false;
        if (tm.x <= tn) { c.x += st.x; tm.x += inv.x; }
        else if (tm.y <= tn) { c.y += st.y; tm.y += inv.y; }
        else { c.z += st.z; tm.z += inv.z; }
    }
    return false;
}

void main() {
    vec3 v = normalize(fragDir), d = vec3(dot(v, axX), dot(v, axY), dot(v, axZ));
    if (abs(d.y) < 1e-6) d.y = d.y < 0.0 ? -1e-6 : 1e-6;
    float a = (-5.0 - camP.y) / d.y, b = (5.0 - camP.y) / d.y, t0 = max(min(a, b), 0.0), t1 = max(a, b);
    // 濃さを読む所: 層に入った所。層の中からは、見通せる距離（約 20 m）の先
    float tm = t0 > 0.0 ? 0.5 * (t0 + t1) : min(0.5 * t1, 20.0), far = ringInfo.z * 1000.0 / max(dot(v, fwd), 0.05);
    vec2 q = camP.xz + d.xz * tm * 0.001;
    // 微分を使う読み方は、画素を捨てる前に行う
    float rkm = length(q), dt = texture(texture0, vec2(clamp((rkm - ringInfo.x) / ringInfo.y, 0.0, 1.0), 0.5)).r;
    float spread = clamp(fwidth(rkm) / (ringInfo.y / 4096.0), 1.0, 64.0);
    if (t1 <= 0.0 || tm > far) discard;
    fw = max(tm, 1.0) * 0.001 * camP.w / ringInfo.w / clamp(abs(d.y), 0.02, 1.0);
    float D = density(rkm, dt, spread, q);
    if (D <= 0.002) discard;
    g_tau = -log(1.0 - min(D, 0.993));

    vec3 L = normalize(sunL), P = vec3(q.x, camP.y * 0.001, q.y) / ringInfo.w;
    float sb = dot(P, L), sh = sb * sb - dot(P, P) + 1.0;
    float shadow = (sh > 0.0 && (-sb - sqrt(sh)) > 0.0) ? 0.06 : 1.0;
    vec3 base = mix(c2, c1, D) * shadow;
    float lit = 0.2 + 0.8 * pow(abs(L.y), 0.35);

    // 粒。大きい組から調べ、見つけた所より手前だけを次の組で調べる
    float best = 1e9, seed = 0.0;
    vec3 N = vec3(0.0);
    if (opt.z > 0.5) for (int k = 0; k < 7; k++) march(k, vec3(0.0), d, max(t0 - 8.0, 0.0), drawFar(k), 80, false, best, N, seed);
    bool hit = best < 1e8;

    // 画素より細かい粒の霧。best より手前だけ
    float te = min(best, t1), od = 0.0, rest = 1.0;
    float wk = wakeAt(d.xz * tm, tm);
    if (opt.z > 0.5) for (int k = 0; k < 7; k++) {
        float s = cellSize(k), rk = topR(k) * 0.72, sk = occupy(k) * float(layers(k)) * 3.1416 * rk * rk / (s * s) / g_tau;
        rest -= sk;
        od += sk * max(0.0, te - max(t0, drawFar(k) * 0.8));
    }
    od = (od + rest * max(0.0, te - t0)) * 0.1;
    float A = 1.0 - exp(-g_tau * wk * min(od, 33.0));
    vec3 col = base * lit;
    if (hit) {
        vec3 p = d * best;
        // 表面の細かい凹凸（組の大きさに合わせた 2 段）
        float s = topR(int(seed)) * 0.3;
        vec3 pl = N * topR(int(seed)) * 0.7;   // 粒と一緒の座標（カメラが動いても模様が流れない）
        if (best * camP.w < s * 0.7) {
            ivec3 o = ivec3(fract(seed) * 1000.0);
            float s0 = s * 2.4;
            vec3 n0 = noisedAt(ivec3(floor(pl / s0)) + o, fract(pl / s0)).yzw;
            N = normalize(N - 0.3 * n0);
            vec3 n1 = noisedAt(ivec3(floor(pl / s)) + o, fract(pl / s)).yzw, n2 = noisedAt(ivec3(floor(pl * 3.1 / s)) + o, fract(pl * 3.1 / s)).yzw;
            N = normalize(N - 0.3 * n1 - 0.25 * n2 * (1.0 - smoothstep(0.1, 0.3, best * camP.w * 3.1 / s)));
        }
        float ndl = max(dot(N, L), 0.0), y = camP.y + p.y;
        float od2 = g_tau * wk * max(0.0, (sign(L.y) * 5.0 - y) / L.y) * 0.1, vis = 0.0;
        if (ndl > 0.0) {
            float sb2 = 1e9, sd = 0.0; vec3 sn = vec3(0.0);
            bool blocked = false;
            for (int k = 0; k < 4 && !blocked; k++) blocked = march(k, p + N * 0.02 * topR(int(seed)), L, 0.0, 40.0, 7, true, sb2, sn, sd);
            vis = blocked ? 0.0 : exp(-od2 * 0.35);
        }
        vec3 toS = -normalize(vec3(q.x, 0.0, q.y));
        float amb = 0.16 + 0.12 * exp(-od2) + 0.08 * max(dot(N, toS), 0.0);
        amb *= 0.8 + 0.4 * dot(N, normalize(L + toS * 0.5));
        vec3 cp = base * (1.25 * ndl * vis + amb) * (0.85 + 0.3 * fract(seed * 7.31));
        // 遠い粒は霧と同じ明るさに寄せる
        cp = mix(cp, base * lit, 0.6 * smoothstep(0.4, 1.0, best / drawFar(int(seed))));
        col = mix(cp, col, A);
        A = 1.0;
    }
    finalColor = vec4(col, A * mix(0.97, 1.0, hit ? 1.0 : 0.0));
}
)";

// 小惑星帯などの粒（約 10 万個）: 軌道要素から GPU で位置を求め、画面に投影して 1 画素の点で描く。
// 位置は AU 単位の float（誤差は数十 km で点の位置には影響しない）。CPU の計算（UpdateAsteroids）と同じ式
static const char* BELT_VS = R"(
#version 330
in vec4 aOrbit;   // 軌道長半径 AU, 離心率, 平均運動 rad/日, J2000 での平均近点角 rad
in vec4 aP;       // 近日点の向き（描画座標）, 種類
in vec3 aQ;       // それに直交する向き
uniform float t;          // J2000 からの日数
uniform vec3 camPos;      // カメラの位置 AU（太陽中心）
uniform vec3 camRight;
uniform vec3 camUp;
uniform vec3 camFwd;
uniform vec3 view;        // 画面の幅, 高さ, 焦点距離（画素）
out vec4 vColor;
void main() {
    float e = aOrbit.y;
    float M = mod(aOrbit.w + aOrbit.z * t, 6.2831853);
    if (M > 3.1415927) M -= 6.2831853;
    float E = M + e * sin(M) * (1.0 + e * cos(M));
    int iters = e < 0.3 ? 2 : 6;
    for (int i = 0; i < iters; i++) E -= (E - e * sin(E) - M) / (1.0 - e * cos(E));
    vec3 pos = (aP.xyz * (cos(E) - e) + aQ * (sqrt(1.0 - e * e) * sin(E))) * aOrbit.x;
    vec3 rel = pos - camPos;
    float z = dot(rel, camFwd);
    gl_PointSize = 1.0;
    if (z <= 1e-9) { gl_Position = vec4(2.0, 2.0, 2.0, 1.0); vColor = vec4(0.0); return; }   // カメラの後ろ
    float sx = view.x * 0.5 + dot(rel, camRight) / z * view.z;
    float sy = view.y * 0.5 - dot(rel, camUp) / z * view.z;
    gl_Position = vec4(sx / view.x * 2.0 - 1.0, 1.0 - sy / view.y * 2.0, 0.0, 1.0);
    int k = int(aP.w + 0.5);
    vColor = k == 1 ? vec4(235.0, 150.0, 120.0, 150.0) / 255.0 : k == 2 ? vec4(160.0, 215.0, 150.0, 130.0) / 255.0
           : k == 3 ? vec4(150.0, 185.0, 235.0, 140.0) / 255.0 : vec4(205.0, 190.0, 165.0, 120.0) / 255.0;
}
)";

static const char* BELT_FS = R"(
#version 330
in vec4 vColor;
out vec4 finalColor;
void main() { finalColor = vColor; }
)";

// 左上のパネルの下の球のミニマップ（地表の近くを飛ぶ時）: 正射図法で、中心が今いる所、北が上。地図（正距円筒図法）を引く
static const char* MINIGLOBE_VS = R"(
#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
uniform mat4 mvp;
out vec2 fragTexCoord;
void main() {
    fragTexCoord = vertexTexCoord;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";
static const char* MINIGLOBE_FS = R"(
#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform sampler2D texture1;   // 地球: 陸と海（地表のシェーダの earthData。b が陸、r が標高、a が海氷）
uniform sampler2D texture2;   // 地球: 12 か月の地表の色と海氷（A）
uniform vec4 miniCenter;   // x: 中心の緯度, y: 中心の経度（東経が正、rad）, z: 球の直径（画素）, w: 1 なら地球、2 以上なら海氷も今の月（w - 2）で描く。-1 なら火星、-2 なら金星の標高
uniform vec3 miniTint;     // 白黒の地図は天体の色で着色
uniform vec4 miniSun;      // xyz: 天体の座標系での太陽の向き, w: 薄明の幅（太陽高度の sin）
out vec4 finalColor;
)" MONTHLY_ICE_GLSL MARS_FROST_GLSL R"(
// 金星: 標高（0.5 m 単位、-10000 m から。r が上の桁、a が下の桁なので、画素ごとに読んでから混ぜる）を、低い所は暗い茶、高い所は
// 明るい黄土色に。1 画素に地図の 9 画素ほどが入るので、まわりも合わせてならし、北西からの光の陰影で山を見せる
float venusM(vec2 uv) {
    ivec2 n = textureSize(texture0, 0);
    vec2 p = uv * vec2(n) - 0.5, f = fract(p);
    ivec2 i = ivec2(floor(p));
    float v[4];
    for (int k = 0; k < 4; k++) {
        ivec2 j = i + ivec2(k & 1, k >> 1);
        vec4 t = texelFetch(texture0, ivec2((j.x + n.x) % n.x, clamp(j.y, 0, n.y - 1)), 0);
        v[k] = (t.r * 65280.0 + t.a * 255.0) * 0.5 - 10000.0;
    }
    return mix(mix(v[0], v[1], f.x), mix(v[2], v[3], f.x), f.y);
}
vec3 venusHeights(vec2 uv) {
    float s = 0.6 / miniCenter.z / 3.1415927, h = 0.0;
    vec2 d = vec2(s, 2.0 * s);
    float a = venusM(uv + vec2(-d.x, -d.y)), b = venusM(uv + vec2(d.x, -d.y)), c = venusM(uv + vec2(-d.x, d.y)), e = venusM(uv + d);
    h = (a + b + c + e) * 0.25;
    vec3 col = mix(vec3(0.24, 0.12, 0.06), vec3(0.56, 0.32, 0.14), smoothstep(-1800.0, 0.0, h));
    col = mix(col, vec3(0.86, 0.62, 0.32), smoothstep(0.0, 2200.0, h));
    col = mix(col, vec3(1.0, 0.92, 0.74), smoothstep(2200.0, 6500.0, h));
    return col * clamp(1.0 + (e - a) * 0.00022, 0.65, 1.4);
}
void main() {
    vec2 q = vec2(fragTexCoord.x * 2.0 - 1.0, 1.0 - fragTexCoord.y * 2.0);   // 右が東、上が北
    float r = length(q), aa = 2.0 / miniCenter.z;
    if (r > 1.0 + aa) discard;
    vec2 qc = q / max(r, 1.0);
    float cz = sqrt(max(1.0 - dot(qc, qc), 0.0));   // 中心から見た角度の cos
    float s0 = sin(miniCenter.x), c0 = cos(miniCenter.x);
    float lat = atan(cz * s0 + qc.y * c0, length(vec2(qc.x, cz * c0 - qc.y * s0)));   // asin は極の近くで誤差が大きい（mapLat）
    float lon = miniCenter.y + atan(qc.x, cz * c0 - qc.y * s0);
    vec2 uv = vec2(fract(lon / 6.2831853 + 0.5), 0.5 - lat / 3.1415927);
    vec2 dx = dFdx(uv), dy = dFdy(uv);
    dx.x -= floor(dx.x + 0.5); dy.x -= floor(dy.x + 0.5);
    vec3 c = textureGrad(texture0, uv, dx, dy).rgb * miniTint;
    if (miniCenter.w > 0.5) {   // 地球の色の画像は海を周りの陸の色で埋めてあるので、海は陸と海のデータで塗る
        vec4 td = textureGrad(texture1, uv, dx, dy);
        float depth = clamp((127.0 - td.r * 255.0) / 60.0, 0.0, 1.0);
        vec3 oc = mix(mix(vec3(0.08, 0.24, 0.34), vec3(0.03, 0.07, 0.20), depth), vec3(0.88, 0.91, 0.95), miniCenter.w > 1.5 ? monthlyIce(texture2, uv, miniCenter.w - 2.0, 2.0 * aa) : td.a);
        c = mix(oc, c, smoothstep(0.45, 0.55, td.b));
    }
    if (miniCenter.w < -1.5) c = venusHeights(uv);
    else if (miniCenter.w < 0.0) c = mix(c, max(c, FROST), 0.93 * marsFrost(lat, lon, 0.0, 1.0) * (1.0 - 0.4 * marsCryptic(lat, lon)));   // 火星の季節の霜
    // 昼と夜: 地図の緯度は面の向き（地球は測地緯度）なので、その向きと太陽の向きで太陽高度が決まる
    vec3 nrm = vec3(cos(lat) * cos(lon), sin(lat), -cos(lat) * sin(lon));
    float day = smoothstep(-miniSun.w, 0.0, dot(nrm, miniSun.xyz));
    c *= mix(vec3(0.50, 0.56, 0.72), vec3(1.0), day);   // 夜も地形が分かる明るさに
    c *= 0.55 + 0.45 * sqrt(cz);   // 縁を暗く
    finalColor = vec4(c, 0.7 * (1.0 - smoothstep(1.0 - aa, 1.0 + aa, r)));   // 少し透かして後ろの景色を見せる
}
)";

// 宇宙から見た火星の塵（marsdust.h）: いつもの塵（光学的厚さ 0.5。地図の色に含まれる）より多い分を、地面の上に重ねる。
// 高い山は塵の層の上に出る
static const char* MARSVEIL_FS = R"(
#version 330
in vec3 fragDir;
uniform sampler2D texture0;
uniform sampler2D heightMap;
uniform vec3 axX;
uniform vec3 axY;
uniform vec3 axZ;
uniform vec4 camP;    // 火星と一緒に回る座標でのカメラ（赤道半径 1、球に直したもの）, w: 極の向きに伸ばす割合
uniform vec3 sunL;
uniform vec4 opt;     // x 半径 km, y 塵の厚さ km, z 重ねる割合, w 標高の形式
out vec4 finalColor;
float hgt(ivec2 i, ivec2 n) {
    vec4 t = texelFetch(heightMap, ivec2((i.x + n.x) % n.x, clamp(i.y, 0, n.y - 1)), 0);
    float v = t.r * 65280.0 + t.a * 255.0;
    return opt.w > 1.5 ? v - 32768.0 : v * 0.5 - 10000.0;
}
void main() {
    vec3 v = normalize(fragDir);
    vec3 d = vec3(dot(v, axX), dot(v, axY) * camP.w, dot(v, axZ));
    float len = length(d);
    d /= len;
    float b = -dot(camP.xyz, d);
    vec3 q = camP.xyz + d * max(b, 0.0);   // 上を向く視線は、カメラの所から先
    float q2 = dot(q, q), h2 = 1.0 - q2, od, mu;
    vec3 p = q;
    bool hit = b > 0.0 && h2 > 0.0;
    if (hit) p = q - d * sqrt(h2);
    vec3 u = normalize(p);
    vec2 uv = vec2(atan(-u.z, u.x) / 6.2831853 + 0.5, 0.5 - asin(clamp(u.y, -1.0, 1.0)) / 3.14159265);
    float a = textureLod(texture0, uv, 0.0).r;
    float tau = a * a * 14.0, z = 0.0;
    if (hit) {
        if (opt.w > 0.5) {
            ivec2 n = textureSize(heightMap, 0);
            vec2 x = uv * vec2(n) - 0.5, f = fract(x);
            ivec2 i = ivec2(floor(x));
            z = mix(mix(hgt(i, n), hgt(i + ivec2(1, 0), n), f.x), mix(hgt(i + ivec2(0, 1), n), hgt(i + ivec2(1, 1), n), f.x), f.y) * 0.001;
        }
        mu = max(-dot(d, u), 0.0);
        od = max(tau - 0.5, 0.0) * exp(-z / opt.y) / (mu + 0.0228);
    } else {
        z = (sqrt(q2) - 1.0) * opt.x;
        if (z > 90.0) discard;
        // 縁の視線が通る塵は天頂方向の約 44 倍。カメラが塵の中にいる時は、カメラより先の分だけ
        float path = b > 0.0 ? 21.9 * (1.0 + tanh(b / 0.0686)) : 1.0 / (dot(d, u) + 0.0457);
        od = max(tau - 0.5, 0.0) * exp(-max(z, 0.0) / opt.y) * path;
    }
    float k = (1.0 - exp(-0.3 * od)) * opt.z;
    if (k < 0.002) discard;
    float el = dot(u, sunL), lit = pow(clamp((el + 0.1) / 1.1, 0.0, 1.0), 0.75) * smoothstep(-0.12, 0.08, el);
    finalColor = vec4(vec3(0.80, 0.545, 0.335) * lit, k);
}
)";

// 火星のつむじ風（marsdust.h）: 塵の柱を視線に沿って足す。周りの速い風で塵が巻き上がる中空の柱で、上ほど広がる
static const char* MARSDEVIL_FS = R"(
#version 330
in vec3 fragDir;
uniform vec3 base;    // 柱の根元（カメラから、km）
uniform vec3 up;
uniform vec4 size;    // x 半径 km, y 高さ km, z 強さ
uniform vec3 sunD;
uniform vec4 proj;    // x・y 近い面・遠い面, z 1 km の長さ, w 時刻 s
uniform vec3 fwd;
uniform vec3 tint;
uniform float haze;
uniform float seed;
out vec4 finalColor;
float h31(vec3 p) { p = fract(p * vec3(0.1031, 0.1030, 0.0973)); p += dot(p, p.yxz + 33.33); return fract((p.x + p.y) * p.z); }
float vn(vec3 p) {
    vec3 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(mix(h31(i), h31(i + vec3(1, 0, 0)), f.x), mix(h31(i + vec3(0, 1, 0)), h31(i + vec3(1, 1, 0)), f.x), f.y),
               mix(mix(h31(i + vec3(0, 0, 1)), h31(i + vec3(1, 0, 1)), f.x), mix(h31(i + vec3(0, 1, 1)), h31(i + vec3(1, 1, 1)), f.x), f.y), f.z);
}
void main() {
    vec3 v = normalize(fragDir), e = normalize(cross(up, abs(up.x) < 0.9 ? vec3(1, 0, 0) : vec3(0, 1, 0))), n = cross(up, e);
    vec3 o = vec3(dot(-base, e), dot(-base, up), dot(-base, n)) / size.x, d = vec3(dot(v, e), dot(v, up), dot(v, n));   // 半径を 1 とする
    float H = size.y / size.x, a = dot(d.xz, d.xz), b = dot(o.xz, d.xz), c = dot(o.xz, o.xz) - 9.0, q = b * b - a * c;
    if (q <= 0.0) discard;
    q = sqrt(q);
    float t0 = max((-b - q) / a, 0.0), t1 = (-b + q) / a;
    const int N = 32;
    float dt = (t1 - t0) / float(N), j = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
    float od = 0.0, sh = 0.0, zt = 0.0;
    for (int i = 0; i < N; i++) {
        float t = t0 + (float(i) + j) * dt;
        vec3 p = o + d * t;
        float y = p.y / H;
        if (y < 0.0 || y > 1.0) continue;
        p.xz -= vec2(sin(y * 4.0 + seed), cos(y * 3.0 + seed * 1.7)) * 0.35 * y;   // 柱はゆるく曲がる
        float r = length(p.xz), R = 0.3 + 0.9 * pow(y, 0.7), x = r / R;
        if (x > 1.6) continue;
        float an = proj.w * 0.015 / size.x + y * 5.0, cs = cos(an), sn = sin(an);
        vec3 w = vec3(p.x * cs - p.z * sn, p.y * 0.8 - proj.w * 0.005 / size.x, p.x * sn + p.z * cs);
        float m = vn(w * vec3(2.6, 1.3, 2.6) + seed) * 0.5 + vn(w * vec3(6.3, 3.1, 6.3) + seed) * 0.32 + vn(w * 13.0 + seed) * 0.18;
        m = smoothstep(0.25, 0.75, m);
        float k = (0.4 * exp(-x * x * 1.2) + exp(-(x - 0.75) * (x - 0.75) * 14.0)) * (0.2 + 1.5 * m) * (1.0 - smoothstep(1.1, 1.6, x));
        k *= (1.0 - smoothstep(0.25 + 0.4 * m, 0.55 + 0.42 * m, y)) * (0.55 + 0.9 * exp(-y * 9.0)) / R;
        od += k * dt;
        sh += k * dt * (0.75 + 0.35 * clamp(dot(normalize(vec3(p.x, 0.3, p.z)), vec3(dot(sunD, e), dot(sunD, up), dot(sunD, n))), -1.0, 1.0));
        zt += k * dt * t;
    }
    if (od < 0.004) discard;
    float z = zt / od * size.x * proj.z * dot(v, fwd);
    gl_FragDepth = clamp(proj.y / (proj.y - proj.x) * (1.0 - proj.x / max(z, 1e-9)), 0.0, 1.0);
    finalColor = vec4(tint * sh / od, (1.0 - exp(-od * 0.8 * size.z)) * haze);
}
)";

