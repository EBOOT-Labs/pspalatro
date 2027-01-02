/* graphics_bind_cache.inc — the texture-bind cache discipline plus the
 * destroy/bind paths that maintain it, extracted so a host test can pin
 * them (graphics.c itself is not host-linkable). Included by graphics.c;
 * included textually by tests/unit/test_bind_cache.c, following the
 * graphics_text.inc precedent. The including TU provides g_textures,
 * texture_slot_release(), graphics_flush_quads(), draw_work_add_bind() and
 * the sceGu*/sceGe* declarations (real GE headers on PSP, counting stubs
 * in the host test).
 *
 * The cache remembers the last (texture, filter) actually bound so
 * graphics_set_texture() can early-out on a repeat. Two invalidations matter:
 *  - destroying the bound slot: a reload commonly reoccupies the same slot
 *    index, and a stale hit would skip the sceGuTexImage bind and sample the
 *    freed pixels (the #28 fix, #92 harness);
 *  - raw 4:4:4 binds bypass the slot system entirely (invalidate-all).
 *
 * graphics_destroy_texture() and graphics_set_texture() live here, not in
 * graphics.c, so the host harness exercises the shipping destroy+reload
 * path itself — deleting the invalidation call in destroy must fail it. */

static int g_current_set_texture = -1;
static int g_current_filter = -1;

static bool bind_cache_hit(int texture, int filter) {
    return g_current_set_texture == texture && g_current_filter == filter;
}

static void bind_cache_remember(int texture, int filter) {
    g_current_set_texture = texture;
    g_current_filter = filter;
}

static void bind_cache_invalidate_for(int texture) {
    if (g_current_set_texture == texture) {
        g_current_set_texture = -99; /* sentinel no real texture/filter pair matches */
        g_current_filter = -1;
    }
}

static void bind_cache_invalidate_all(void) {
    g_current_set_texture = -99;
    g_current_filter = -1;
}

void graphics_destroy_texture(int texture) {
    if (texture < 0 || texture >= MAX_TEXTURES) {
        return;
    }
    bind_cache_invalidate_for(texture);
    // GH #1329: one release path for both flavours. It frees heap-owned pixels,
    // uncharges whichever counter owns them (carray slots used to be charged and
    // then never uncharged), and clears the slot so no stale pointer can be
    // handed to the GE.
    texture_slot_release(&g_textures[texture]);
    DEBUG_PRINTF("Texture heap: %d bytes\n", g_texture_heap_bytes);
}

void graphics_set_no_texture() {
    graphics_set_texture(-1, 0);
}

// ponytail: raw RAM texture for anim background — bypasses slot system.
// data must stay valid until next texture change.  Unswizzled GU_PSM_4444.
void graphics_set_raw_4444(const void *data, int w, int h, int filter) {
    graphics_flush_quads();
    bind_cache_invalidate_all();
    g_current_filter = filter;
    draw_work_add_bind(); // #1521: bypasses the slot cache, so it is always a real bind
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexMode(GU_PSM_4444, 0, 0, GU_FALSE);
    sceGuTexImage(0, w, h, w, data);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(filter, filter);
    sceGuTexScale(1.0f / (float)w, 1.0f / (float)h);
    sceGuTexOffset(0.0f, 0.0f);
}

void graphics_set_texture(int texture, int filter) {
    if (bind_cache_hit(texture, filter))
        return;

    /* Guard like graphics_draw_9slice(): an out-of-range handle indexed
     * g_textures[] unchecked, and a destroyed slot (width/height cleared to 0)
     * reached sceGuTexImage(0,0,...) and 1.0f/0. Invalid handles bind as
     * no-texture instead. */
    if (texture >= 0 && (texture >= MAX_TEXTURES || !g_textures[texture].in_use || g_textures[texture].width <= 0 ||
                         g_textures[texture].height <= 0))
        texture = -1;

    graphics_flush_quads();

    bind_cache_remember(texture, filter);
    draw_work_add_bind(); // #1521: a real texture state change (the early-out above skips no-ops)

    if (texture == -1) {
        sceGuDisable(GU_TEXTURE_2D);
    } else if (texture == -2) {
        sceGuEnable(GU_TEXTURE_2D);
        // FB-as-texture (deck-info offscreen target, GH #1075): the buffer is
        // drawn via graphics_set_offscreen_render_target() as GU_PSM_8888
        // (32-bit, 4 B/px — see graphics_init allocation), so it MUST be
        // sampled as 8888 too. Reading 8888-drawn data as 4444 makes the GE
        // treat every byte pair as a texel: half-res, color-shifted panel and
        // row pitch (2048 B vs 1024 B/row) diverging from the draw view.
        sceGuTexMode(GU_PSM_8888, 0, 0, GU_FALSE);
        sceGuTexImage(0, BUFFER_WIDTH, BUFFER_HEIGHT, BUFFER_WIDTH, sceGeEdramGetAddr() + (int)g_frame_buffer_2);
        sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGB);
        sceGuTexFilter(filter, filter);
        // Callers pass texel-unit UVs (draw_deck_info.c samples 0..400, 0..250
        // of the 512×272 buffer), so normalize exactly like the regular texture
        // path. Scale 1.0 treated those texel UVs as normalized [0,1] space —
        // u=400 wraps 400× across the quad → dense stripe artifacts (#1098).
        sceGuTexScale(1.0f / (float)BUFFER_WIDTH, 1.0f / (float)BUFFER_HEIGHT);
        sceGuTexOffset(0.0f, 0.0f);
    } else {
        sceGuEnable(GU_TEXTURE_2D);
        int swizzled = g_textures[texture].format == GU_PSM_T8 ? GU_FALSE : GU_TRUE;
        sceGuTexMode(g_textures[texture].format, 0, 0, swizzled);
        if (g_textures[texture].format == GU_PSM_T8 && g_textures[texture].palette != NULL) {
            sceGuClutMode(GU_PSM_8888, 0, 0xff, 0);
            sceGuClutLoad(256 / 8, g_textures[texture].palette);
        }
        sceGuTexImage(0, g_textures[texture].width, g_textures[texture].height, g_textures[texture].width,
                      g_textures[texture].data);
        sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
        sceGuTexFilter(filter, filter);
        sceGuTexScale(1.0f / (float)g_textures[texture].width, 1.0f / (float)g_textures[texture].height);
        sceGuTexOffset(0.0f, 0.0f);
    }
}
