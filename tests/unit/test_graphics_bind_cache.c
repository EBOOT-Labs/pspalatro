/* test_graphics_bind_cache.c — #92: regression harness for the graphics
 * bind-cache invalidation (discovery-deferred-candidates §5, PR #28 fix).
 *
 * This suite links the REAL src/graphics.c (plus src/texture_stats.c, its
 * host-linkable release path) instead of restating the cache. The GE is
 * stubbed (tests/unit/stubs/pspgu.h, force-included for this target) and
 * sceGuTexImage is the bind counter: every real bind the production
 * graphics_set_texture() issues lands here exactly once.
 *
 * The pin that matters: bind a slot, destroy it, reload into the SAME slot
 * index, bind again at the same filter — a sceGuTexImage MUST be issued.
 * Deleting the bind_cache_invalidate_for() call from
 * graphics_destroy_texture() in src/graphics.c makes that step fail (the
 * stale cache hit skips the bind and the GE would sample the freed pixels),
 * while the helper-level discipline stays pinned by test_bind_cache.c.
 * Asserting the plain cache hit first keeps the test honest: if the cache
 * itself were deleted, the no-rebind step would fail instead. */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "global.h" /* g_textures, graphics_* prototypes, GU_* host constants */
#include "draw_work.h"
#include "hal/hal_kernel.h"
#include "pspgu.h" /* host GU stub declarations (stubs/, via -Istubs) */
#include "stb_image.h"
#include "stb_truetype.h"

/* ── Bind counters and GE/HAL stubs ───────────────────────────────────── */

static int g_teximage_binds;
static int g_counted_work_binds;

void sceGuTexImage(int mipmaps, int w, int h, int stride, const void *data) {
    (void)mipmaps;
    (void)w;
    (void)h;
    (void)stride;
    (void)data;
    g_teximage_binds++;
}

void draw_work_add_bind(void) {
    g_counted_work_binds++;
}

void draw_work_add_batch(void) {
}

void draw_work_add_quad(float area, uint32_t color) {
    (void)area;
    (void)color;
}

void sceGuInit(void) {
}
void sceGuStart(int op, void *list) {
    (void)op;
    (void)list;
}
void sceGuFinish(void) {
}
void sceGuSync(int mode, int func) {
    (void)mode;
    (void)func;
}
void *sceGuGetMemory(unsigned int size) {
    static unsigned char arena[8192];
    (void)size; /* never reached with live quads in this suite (flush early-outs) */
    return arena;
}
void sceGuDisplay(int state) {
    (void)state;
}
void *sceGuSwapBuffers(void) {
    static unsigned char frame[16];
    return frame;
}
void sceGuDrawBuffer(int format, void *buf, int stride) {
    (void)format;
    (void)buf;
    (void)stride;
}
void sceGuDispBuffer(int w, int h, void *buf, int stride) {
    (void)w;
    (void)h;
    (void)buf;
    (void)stride;
}
void sceGuOffset(int x, int y) {
    (void)x;
    (void)y;
}
void sceGuViewport(int cx, int cy, int w, int h) {
    (void)cx;
    (void)cy;
    (void)w;
    (void)h;
}
void sceGuScissor(int x, int y, int w, int h) {
    (void)x;
    (void)y;
    (void)w;
    (void)h;
}
void sceGuEnable(int state) {
    (void)state;
}
void sceGuDisable(int state) {
    (void)state;
}
void sceGuFrontFace(int order) {
    (void)order;
}
void sceGuShadeModel(int model) {
    (void)model;
}
void sceGuBlendFunc(int op, int src, int dst, int a, int b) {
    (void)op;
    (void)src;
    (void)dst;
    (void)a;
    (void)b;
}
void sceGuClearColor(unsigned int color) {
    (void)color;
}
void sceGuClear(int mask) {
    (void)mask;
}
void sceGuTexMode(int format, int swizzle, int mipmap, int autoflip) {
    (void)format;
    (void)swizzle;
    (void)mipmap;
    (void)autoflip;
}
void sceGuTexFunc(int effect, int color_src) {
    (void)effect;
    (void)color_src;
}
void sceGuTexFilter(int min, int mag) {
    (void)min;
    (void)mag;
}
void sceGuTexScale(float u, float v) {
    (void)u;
    (void)v;
}
void sceGuTexOffset(float u, float v) {
    (void)u;
    (void)v;
}
void sceGuClutMode(int format, int shift, int mask, int auto_load) {
    (void)format;
    (void)shift;
    (void)mask;
    (void)auto_load;
}
void sceGuClutLoad(int num_blocks, const void *clut) {
    (void)num_blocks;
    (void)clut;
}
void sceGumMatrixMode(int mode) {
    (void)mode;
}
void sceGumLoadIdentity(void) {
}
void sceGumTranslate(const ScePspFVector3 *pos) {
    (void)pos;
}
void sceGumRotateZ(float angle) {
    (void)angle;
}
void sceGumOrtho(float left, float right, float bottom, float top, float near, float far) {
    (void)left;
    (void)right;
    (void)bottom;
    (void)top;
    (void)near;
    (void)far;
}
void sceGumDrawArray(int prim, int flags, int count, const void *indices, const void *verts) {
    (void)prim;
    (void)flags;
    (void)count;
    (void)indices;
    (void)verts;
}
void *sceGeEdramGetAddr(void) {
    static unsigned char edram[16];
    return edram;
}

void hal_kernel_dcache_writeback_invalidate_all(void) {
}
void hal_kernel_dcache_writeback_range(const void *ptr, unsigned int size) {
    (void)ptr;
    (void)size;
}

/* stb loaders are never called here (dropped by --gc-sections); fail safe. */
unsigned char *stbi_load(const char *filename, int *x, int *y, int *comp, int req_comp) {
    (void)filename;
    (void)x;
    (void)y;
    (void)comp;
    (void)req_comp;
    return NULL;
}
unsigned char *stbi_load_from_memory(const unsigned char *buffer, int len, int *x, int *y, int *comp, int req_comp) {
    (void)buffer;
    (void)len;
    (void)x;
    (void)y;
    (void)comp;
    (void)req_comp;
    return NULL;
}
void stbi_image_free(void *retval) {
    (void)retval;
}
int stbtt_GetFontOffsetForIndex(const unsigned char *data, int index) {
    (void)data;
    (void)index;
    return 0;
}
int stbtt_InitFont(stbtt_fontinfo *font, const unsigned char *data, int offset) {
    (void)font;
    (void)data;
    (void)offset;
    return 0;
}
void stbtt_GetFontVMetrics(const stbtt_fontinfo *font, int *ascent, int *descent, int *line_gap) {
    (void)font;
    if (ascent)
        *ascent = 0;
    if (descent)
        *descent = 0;
    if (line_gap)
        *line_gap = 0;
}
float stbtt_ScaleForPixelHeight(const stbtt_fontinfo *font, float height) {
    (void)font;
    (void)height;
    return 0.0f;
}
int stbtt_FindGlyphIndex(const stbtt_fontinfo *font, int codepoint) {
    (void)font;
    (void)codepoint;
    return 0;
}
void stbtt_GetCodepointHMetrics(const stbtt_fontinfo *font, int codepoint, int *advance_width, int *left_side_bearing) {
    (void)font;
    (void)codepoint;
    if (advance_width)
        *advance_width = 0;
    if (left_side_bearing)
        *left_side_bearing = 0;
}
void stbtt_GetCodepointBitmapBox(const stbtt_fontinfo *font, int codepoint, float scale_x, float scale_y, int *x0,
                                 int *y0, int *x1, int *y1) {
    (void)font;
    (void)codepoint;
    (void)scale_x;
    (void)scale_y;
    if (x0)
        *x0 = 0;
    if (y0)
        *y0 = 0;
    if (x1)
        *x1 = 0;
    if (y1)
        *y1 = 0;
}
void stbtt_MakeCodepointBitmap(const stbtt_fontinfo *font, unsigned char *output, int out_w, int out_h, int out_stride,
                               float scale_x, float scale_y, int codepoint) {
    (void)font;
    (void)output;
    (void)out_w;
    (void)out_h;
    (void)out_stride;
    (void)scale_x;
    (void)scale_y;
    (void)codepoint;
}

/* ── Scenario ─────────────────────────────────────────────────────────── */

static unsigned char g_pixels[64];
static const unsigned short g_raw_pixels[4] = {0, 0, 0, 0};

static int failures = 0;

static void expect_binds(int want, const char *what) {
    if (g_teximage_binds != want || g_counted_work_binds != want) {
        fprintf(stderr, "FAIL: %s (sceGuTexImage binds=%d, draw_work binds=%d, want %d)\n", what, g_teximage_binds,
                g_counted_work_binds, want);
        failures++;
    }
}

/* Occupy a slot the way a loader leaves it: live, carray-owned (no free on
 * release, so the static pixels survive the destroy/reload cycle), 4444. */
static void seed_slot(int slot) {
    memset(&g_textures[slot], 0, sizeof(g_textures[slot]));
    g_textures[slot].in_use = true;
    g_textures[slot].owns_data = false;
    g_textures[slot].width = 4;
    g_textures[slot].height = 4;
    g_textures[slot].data = g_pixels;
    g_textures[slot].palette = NULL;
    g_textures[slot].format = GU_PSM_4444;
}

int main(void) {
    const int slot = 5;
    const int other = 9;

    seed_slot(slot);
    seed_slot(other);

    /* First bind of the slot reaches the GE exactly once. */
    graphics_set_texture(slot, GU_LINEAR);
    expect_binds(1, "first bind issues sceGuTexImage");

    /* The cache itself works: an identical repeat bind is a hit, no rebind. */
    graphics_set_texture(slot, GU_LINEAR);
    expect_binds(1, "repeat bind is a cache hit");

    /* Destroying a different slot (or an out-of-range one) must not disturb
     * the bound slot's cache entry. */
    graphics_destroy_texture(other);
    graphics_destroy_texture(-1);
    graphics_destroy_texture(MAX_TEXTURES);
    graphics_set_texture(slot, GU_LINEAR);
    expect_binds(1, "destroying another slot leaves the cache alone");

    /* The #92 regression: destroy the BOUND slot, reload into the same index
     * (what the loaders do), and bind again at the same filter. The reload
     * must rebind — a stale hit here is the freed-pixels bug. */
    graphics_destroy_texture(slot);
    if (g_textures[slot].in_use) {
        fprintf(stderr, "FAIL: destroy did not release the bound slot\n");
        failures++;
    }
    seed_slot(slot);
    graphics_set_texture(slot, GU_LINEAR);
    expect_binds(2, "destroy+reload of the bound slot rebinds");

    /* The filter is part of the cache key. */
    graphics_set_texture(slot, GU_NEAREST);
    expect_binds(3, "filter change rebinds");
    graphics_set_texture(slot, GU_NEAREST);
    expect_binds(3, "repeat at the new filter is a cache hit");

    /* A raw 4:4:4 bind bypasses the slot system and invalidates everything:
     * rebinding the slot afterwards must reach the GE again, even at the
     * filter that was cached before the raw bind. */
    graphics_set_raw_4444(g_raw_pixels, 2, 2, GU_LINEAR);
    expect_binds(4, "raw bind issues sceGuTexImage");
    graphics_set_texture(slot, GU_NEAREST);
    expect_binds(5, "slot rebinds after a raw bind invalidated the cache");

    if (failures) {
        printf("FAIL: graphics bind-cache harness (%d expectation(s) failed)\n", failures);
        return 1;
    }
    printf("PASS: graphics bind cache rebinds after destroy+reload through src/graphics.c\n");
    printf("OK: graphics bind cache (real graphics.c, counting sceGuTexImage)\n");
    return 0;
}
