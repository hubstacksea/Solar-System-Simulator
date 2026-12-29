// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// assets/ のファイルをアセンブラの .incbin でそのまま埋め込む（gcc / MinGW 共通）
#include "embedded_assets.h"

// 読み取り専用セクション名と、元のセクションへ戻す方法は ELF と PE (Windows) で異なる
// （macOS 版は埋め込まず .app の中のファイルを読む: embedded_assets_files.cpp）
#ifdef _WIN32
#define RODATA_SECTION ".section .rdata,\"dr\"\n"
#define END_SECTION ".text\n"
#define SYM_PREFIX ""
#else
#define RODATA_SECTION ".section .rodata\n"
#define END_SECTION ".previous\n"
#define SYM_PREFIX ""
#endif

#define INCBIN(sym, file)                                                   \
    __asm__(RODATA_SECTION                                                  \
            ".global " SYM_PREFIX #sym "\n"                                 \
            ".balign 16\n" SYM_PREFIX #sym ":\n"                            \
            ".incbin \"" ASSET_DIR "/" file "\"\n"                          \
            ".global " SYM_PREFIX #sym "_end\n" SYM_PREFIX #sym "_end:\n"   \
            ".byte 0\n"                                                     \
            END_SECTION);                                                   \
    extern "C" const unsigned char sym[], sym##_end[];

INCBIN(g_earth_color_jpg, "earth_color.jpg")
INCBIN(g_earth_data_png, "earth_data.png")
INCBIN(g_earth_months_jpg, "earth_months.jpg")
INCBIN(g_earth_ice_png, "earth_ice.png")
INCBIN(g_earth_lightning_png, "earth_lightning.png")
INCBIN(g_earth_dunes_png, "earth_dunes.png")
INCBIN(g_mars_dunes_png, "mars_dunes.png")
INCBIN(g_mars_dust_png, "mars_dust.png")
INCBIN(g_earth_clouds_jpg, "earth_clouds.jpg")
INCBIN(g_earth_detail_bin, "earth_detail.bin")
INCBIN(g_moon_detail_bin, "moon_detail.bin")
INCBIN(g_mars_detail_bin, "mars_detail.bin")
INCBIN(g_mars_detail2_bin, "mars_detail2.bin")
INCBIN(g_mars_patches_bin, "mars_patches.bin")
INCBIN(g_earth_patches_bin, "earth_patches.bin")
INCBIN(g_moon_patches_bin, "moon_patches.bin")
INCBIN(g_moon_south_bin, "moon_south.bin")
INCBIN(g_moon_north_bin, "moon_north.bin")
INCBIN(g_mars_south_bin, "mars_south.bin")
INCBIN(g_mars_north_bin, "mars_north.bin")
INCBIN(g_moon_color_jpg, "moon_color.jpg")
INCBIN(g_moon_data_png, "moon_data.png")
INCBIN(g_moon_rock_png, "moon_rock.png")
INCBIN(g_mars_ti_png, "mars_ti.png")
INCBIN(g_place_names_txt, "place_names.txt")
INCBIN(g_icon_png, "icon.png")
INCBIN(g_stars_bin, "stars.bin")
INCBIN(g_sky_txt, "sky.txt")
INCBIN(g_probes_bin, "probes.bin")
INCBIN(g_apollo_bin, "apollo.bin")
INCBIN(g_artemis_bin, "artemis.bin")
INCBIN(g_landers_bin, "landers.bin")
INCBIN(g_milkyway_jpg, "milkyway.jpg")
INCBIN(g_shapes_bin, "shapes.bin")
INCBIN(g_maps_bin, "maps.bin")
INCBIN(g_asteroids_bin, "asteroids.bin")
INCBIN(g_saturn_rings_png, "saturn_rings.png")
INCBIN(g_music_mercury, "music/holst_mercury.ogg")
INCBIN(g_music_venus, "music/holst_venus.ogg")
INCBIN(g_music_mars, "music/holst_mars.ogg")
INCBIN(g_music_jupiter, "music/holst_jupiter.ogg")
INCBIN(g_music_saturn, "music/holst_saturn.ogg")
INCBIN(g_music_uranus, "music/holst_uranus.ogg")
INCBIN(g_music_neptune, "music/holst_neptune.ogg")
INCBIN(g_music_sun, "music/grieg_morning.ogg")
INCBIN(g_music_earth, "music/beethoven_pastoral1.ogg")
INCBIN(g_music_moon, "music/debussy_clair_de_lune.ogg")

EmbeddedFile EarthColorJpg() { return {g_earth_color_jpg, (size_t)(g_earth_color_jpg_end - g_earth_color_jpg)}; }
EmbeddedFile EarthDataPng() { return {g_earth_data_png, (size_t)(g_earth_data_png_end - g_earth_data_png)}; }
EmbeddedFile EarthIcePng() { return {g_earth_ice_png, (size_t)(g_earth_ice_png_end - g_earth_ice_png)}; }
EmbeddedFile EarthMonthsJpg() { return {g_earth_months_jpg, (size_t)(g_earth_months_jpg_end - g_earth_months_jpg)}; }
EmbeddedFile EarthLightningPng() { return {g_earth_lightning_png, (size_t)(g_earth_lightning_png_end - g_earth_lightning_png)}; }
EmbeddedFile EarthDunesPng() { return {g_earth_dunes_png, (size_t)(g_earth_dunes_png_end - g_earth_dunes_png)}; }
EmbeddedFile MarsDunesPng() { return {g_mars_dunes_png, (size_t)(g_mars_dunes_png_end - g_mars_dunes_png)}; }
EmbeddedFile MarsDustPng() { return {g_mars_dust_png, (size_t)(g_mars_dust_png_end - g_mars_dust_png)}; }
EmbeddedFile EarthCloudsJpg() { return {g_earth_clouds_jpg, (size_t)(g_earth_clouds_jpg_end - g_earth_clouds_jpg)}; }
EmbeddedFile EarthDetailBin() { return {g_earth_detail_bin, (size_t)(g_earth_detail_bin_end - g_earth_detail_bin)}; }
EmbeddedFile MoonDetailBin() { return {g_moon_detail_bin, (size_t)(g_moon_detail_bin_end - g_moon_detail_bin)}; }
EmbeddedFile MarsDetailBin() { return {g_mars_detail_bin, (size_t)(g_mars_detail_bin_end - g_mars_detail_bin)}; }
EmbeddedFile MarsDetail2Bin() { return {g_mars_detail2_bin, (size_t)(g_mars_detail2_bin_end - g_mars_detail2_bin)}; }
EmbeddedFile MarsPatchesBin() { return {g_mars_patches_bin, (size_t)(g_mars_patches_bin_end - g_mars_patches_bin)}; }
EmbeddedFile EarthPatchesBin() { return {g_earth_patches_bin, (size_t)(g_earth_patches_bin_end - g_earth_patches_bin)}; }
EmbeddedFile MoonPatchesBin() { return {g_moon_patches_bin, (size_t)(g_moon_patches_bin_end - g_moon_patches_bin)}; }
EmbeddedFile MoonSouthBin() { return {g_moon_south_bin, (size_t)(g_moon_south_bin_end - g_moon_south_bin)}; }
EmbeddedFile MoonNorthBin() { return {g_moon_north_bin, (size_t)(g_moon_north_bin_end - g_moon_north_bin)}; }
EmbeddedFile MarsSouthBin() { return {g_mars_south_bin, (size_t)(g_mars_south_bin_end - g_mars_south_bin)}; }
EmbeddedFile MarsNorthBin() { return {g_mars_north_bin, (size_t)(g_mars_north_bin_end - g_mars_north_bin)}; }
EmbeddedFile MoonColorJpg() { return {g_moon_color_jpg, (size_t)(g_moon_color_jpg_end - g_moon_color_jpg)}; }
EmbeddedFile MoonDataPng() { return {g_moon_data_png, (size_t)(g_moon_data_png_end - g_moon_data_png)}; }
EmbeddedFile MoonRockPng() { return {g_moon_rock_png, (size_t)(g_moon_rock_png_end - g_moon_rock_png)}; }
EmbeddedFile MarsTiPng() { return {g_mars_ti_png, (size_t)(g_mars_ti_png_end - g_mars_ti_png)}; }
EmbeddedFile PlaceNamesTxt() { return {g_place_names_txt, (size_t)(g_place_names_txt_end - g_place_names_txt)}; }
EmbeddedFile IconPng() { return {g_icon_png, (size_t)(g_icon_png_end - g_icon_png)}; }
EmbeddedFile StarsBin() { return {g_stars_bin, (size_t)(g_stars_bin_end - g_stars_bin)}; }
EmbeddedFile ProbesBin() { return {g_probes_bin, (size_t)(g_probes_bin_end - g_probes_bin)}; }
EmbeddedFile ApolloBin() { return {g_apollo_bin, (size_t)(g_apollo_bin_end - g_apollo_bin)}; }
EmbeddedFile ArtemisBin() { return {g_artemis_bin, (size_t)(g_artemis_bin_end - g_artemis_bin)}; }
EmbeddedFile LandersBin() { return {g_landers_bin, (size_t)(g_landers_bin_end - g_landers_bin)}; }
EmbeddedFile SaturnRingsPng() { return {g_saturn_rings_png, (size_t)(g_saturn_rings_png_end - g_saturn_rings_png)}; }
EmbeddedFile AsteroidsBin() { return {g_asteroids_bin, (size_t)(g_asteroids_bin_end - g_asteroids_bin)}; }
EmbeddedFile MapsBin() { return {g_maps_bin, (size_t)(g_maps_bin_end - g_maps_bin)}; }
EmbeddedFile ShapesBin() { return {g_shapes_bin, (size_t)(g_shapes_bin_end - g_shapes_bin)}; }
EmbeddedFile MilkyWayJpg() { return {g_milkyway_jpg, (size_t)(g_milkyway_jpg_end - g_milkyway_jpg)}; }
EmbeddedFile SkyTxt() { return {g_sky_txt, (size_t)(g_sky_txt_end - g_sky_txt)}; }
EmbeddedFile MusicOgg(int i) {
    static const unsigned char* const B[MUSIC_COUNT] = {g_music_mercury, g_music_venus, g_music_mars, g_music_jupiter,
                                                        g_music_saturn, g_music_uranus, g_music_neptune,
                                                        g_music_sun, g_music_earth, g_music_moon};
    static const unsigned char* const E[MUSIC_COUNT] = {g_music_mercury_end, g_music_venus_end, g_music_mars_end, g_music_jupiter_end,
                                                        g_music_saturn_end, g_music_uranus_end, g_music_neptune_end,
                                                        g_music_sun_end, g_music_earth_end, g_music_moon_end};
    if (i < 0 || i >= MUSIC_COUNT) return {nullptr, 0};
    return {B[i], (size_t)(E[i] - B[i])};
}
void RequestAsset(const char*) {}   // 初めから実行ファイルの中にある
