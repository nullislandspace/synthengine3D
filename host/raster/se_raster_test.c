// =====================================================================
//  SynthEngine3D  --  raster test (make -C host raster)
// ---------------------------------------------------------------------
//  Compiles the REAL se_scene.c for the host and draws random scenes
//  with it twice: on one core, and on two (se_scene_options_t.dual_core,
//  here two threads). Colour and depth must come out byte for byte the
//  same. SE_RASTER_HASH=1 prints a hash per scene instead, to compare
//  two versions of the engine.
// =====================================================================
#include "../../src/se_scene.c"

#include <stdio.h>

// What se_scene.c takes from the rest of the engine: no light here.
bool  se_light_is_on = false;
float se_light_face_shade(float x0, float y0, float z0, float x1, float y1, float z1, float x2, float y2, float z2,
                          float camx, float camy, float camz) {
    (void)x0; (void)y0; (void)z0; (void)x1; (void)y1; (void)z1; (void)x2; (void)y2; (void)z2;
    (void)camx; (void)camy; (void)camz;
    return 1.0f;
}
uint32_t se_light_shade_tri(uint32_t argb, float x0, float y0, float z0, float x1, float y1, float z1, float x2,
                            float y2, float z2, float camx, float camy, float camz) {
    (void)x0; (void)y0; (void)z0; (void)x1; (void)y1; (void)z1; (void)x2; (void)y2; (void)z2;
    (void)camx; (void)camy; (void)camz;
    return argb;
}

#define FB_PIXELS (DISPLAY_LOG_W * DISPLAY_RAW_STRIDE)
static uint16_t s_fb_a[FB_PIXELS], s_fb_b[FB_PIXELS];
static uint32_t s_ds_a[FB_PIXELS];
static uint16_t s_dz_a[SCENE_DZ_PIXELS];
static uint16_t s_texels[2][64 * 64];
static uint32_t s_seed;

static float rnd(float lo, float hi) {
    s_seed = s_seed * 1664525u + 1013904223u;
    return lo + (hi - lo) * (float)(s_seed >> 8) / 16777215.0f;
}

// `plain`: without the shaded copies (se_scene.c), every pixel shaded as it is drawn.
static void draw_scene(uint32_t seed, uint16_t* px, bool dual, bool plain) {
    static uint8_t* of;  // which copy each triangle draws from: out of the way for a plain scene
    if (s_shaded_of != NULL) of = s_shaded_of;
    s_shaded_of     = plain ? NULL : of;
    s_shaded_failed = plain;
    static se_texture_t tex[2];
    for (int i = 0; i < 2; i++) {
        tex[i].texels = s_texels[i];
        // Small ones are drawn from shaded copies, 64 x 64 are not.
        bool const small = seed % 4 != 3;
        tex[i].w = tex[i].h = small ? 32 : 64;
        tex[i].w_log2       = small ? 5 : 6;
        tex[i].cutout       = i == 1;
    }
    s_seed        = seed;
    pax_buf_t buf = {px, (seed & 4) != 0};
    scene_set_options(&(se_scene_options_t){.frustum_cull = true, .depth_order = (seed & 1) != 0, .dual_core = dual});
    scene_set_render_scale((seed & 2) ? 2 : 1);
    se_viewport_t const vp = {(int)rnd(0, 300), (int)rnd(0, 200), (int)rnd(1, 500), (int)rnd(1, 280)};
    scene_set_viewport((seed % 5) == 0 ? &vp : NULL);
    se_scene_set_tint((seed % 3) == 0 ? 20 : 32, 32);
    scene_begin(&buf);
    render_set_camera_6dof(0, 0, 0, rnd(-3, 3), rnd(-1, 1), rnd(-1, 1));
    int const   n = (int)rnd(0, 400);
    float const u = seed % 7 == 0 ? -2.0f : 0.0f;  // now and then left of the texture's edge
    for (int i = 0; i < n; i++) {
        float v[9];
        float const cx = rnd(-8, 8), cy = rnd(-8, 8), cz = rnd(-8, 8), r = i % 7 == 0 ? 8.0f : 1.0f;
        for (int k = 0; k < 9; k++) v[k] = (k % 3 == 0 ? cx : k % 3 == 1 ? cy : cz) + rnd(-r, r);
        uint32_t const argb = 0xFF000000u | (uint32_t)rnd(0, 16777215.0f);
        if (i % 3 == 0) {
            scene_tri(v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], argb, 0);
        } else {
            se_tex_vertex_t const tv[3] = {{v[0], v[1], v[2], rnd(u, 4), rnd(u, 4)},
                                           {v[3], v[4], v[5], rnd(u, 4), rnd(u, 4)},
                                           {v[6], v[7], v[8], rnd(u, 4), rnd(u, 4)}};
            uint32_t const fl = i % 3 == 1 ? 0 : i % 2 ? SE_TRI_BLEND : SE_TRI_GLOW(8);
            scene_textured_tri(tv, &tex[i % 5 == 0], fl);
        }
        if (i % 16 == 0) scene_line(v[0], v[1], v[2], v[3], v[4], v[5], argb);
        if (i % 16 == 1) scene_point(v[0], v[1], v[2], argb);
    }
    scene_render(SE_RENDER_ZBUFFER);
}

static uint32_t fnv(uint32_t h, void const* data, size_t n) {
    uint8_t const* p = data;
    for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 0x01000193u;
    return h;
}

int main(int argc, char** argv) {
    int const  scenes = argc > 1 ? atoi(argv[1]) : 300;
    bool const hash   = getenv("SE_RASTER_HASH") != NULL;
    s_seed            = 7;
    for (int t = 0; t < 2; t++)
        for (int i = 0; i < 64 * 64; i++) s_texels[t][i] = (uint16_t)(t && i % 3 == 0 ? 0 : rnd(1, 65535));
    scene_init();
    if (!scene_textured_reserve()) return 1;
    int64_t drawn = 0, copied = 0;
    for (int i = 1; i <= scenes; i++) {
        // Both buffers and both depth planes start from the same bytes:
        // what a scene leaves alone has to be left alone by both.
        memset(s_fb_a, 0x5A, sizeof(s_fb_a));
        memset(s_fb_b, 0x5A, sizeof(s_fb_b));
        memset(s_ds, 0, sizeof(s_ds_a));
        uint16_t const frame = s_frame;
        draw_scene((uint32_t)i, s_fb_a, false, true);
        int64_t const px1 = s_stat_tri_px + s_stat_ttri_px;
        drawn += px1;
        memcpy(s_ds_a, s_ds, sizeof(s_ds_a));
        if (s_dz != NULL) memcpy(s_dz_a, s_dz, sizeof(s_dz_a));
        if (hash) {
            uint32_t h = fnv(0x811C9DC5u, s_fb_a, sizeof(s_fb_a));
            h          = fnv(h, s_ds_a, sizeof(s_ds_a));
            printf("%d %08x\n", i, (unsigned)fnv(h, s_dz_a, sizeof(s_dz_a)));
            continue;
        }
        // From the copies, on one core and on two; the second time they are
        // there already.
        for (int k = 0; k < 2; k++) {
            memset(s_fb_b, 0x5A, sizeof(s_fb_b));
            memset(s_ds, 0, sizeof(s_ds_a));
            s_frame = frame;  // the same stamp, so the stamped depth compares
            draw_scene((uint32_t)i, s_fb_b, k == 1, false);
            for (int j = 0; j < SHADED_SLOTS; j++) copied += s_shaded[j].texels != NULL && s_shaded[j].used == s_shaded_pass;
            if (memcmp(s_fb_a, s_fb_b, sizeof(s_fb_a)) != 0 || memcmp(s_ds_a, s_ds, sizeof(s_ds_a)) != 0 ||
                (s_dz != NULL && memcmp(s_dz_a, s_dz, sizeof(s_dz_a)) != 0) ||
                px1 != s_stat_tri_px + s_stat_ttri_px) {
                printf("scene %d: %s a different picture\n", i, k ? "two cores draw" : "the shaded copies give");
                return 1;
            }
        }
    }
    if (!hash) printf("raster test OK: %d scenes, %lld pixels, one core and two alike, %lld shaded copies drawn from\n",
                      scenes, (long long)drawn, (long long)copied);
    if (!hash && copied == 0) return 1;
    return 0;
}
