/* graphics_bind_cache.inc — the texture-bind cache discipline, extracted so a
 * host test can pin it (graphics.c itself is not host-linkable). Included by
 * graphics.c; included textually by tests/unit/test_bind_cache.c, following
 * the graphics_text.inc precedent.
 *
 * The cache remembers the last (texture, filter) actually bound so
 * graphics_set_texture() can early-out on a repeat. Two invalidations matter:
 *  - destroying the bound slot: a reload commonly reoccupies the same slot
 *    index, and a stale hit would skip the sceGuTexImage bind and sample the
 *    freed pixels (the #28 fix);
 *  - raw 4:4:4 binds bypass the slot system entirely (invalidate-all). */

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
