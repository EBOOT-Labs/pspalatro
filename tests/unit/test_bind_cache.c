/* test_bind_cache.c — pins the texture bind-cache discipline extracted to
 * src/graphics_bind_cache.inc (deferred candidate §5). graphics.c itself is
 * not host-linkable, so the cache state machine is tested here through the
 * same .inc the shipping TU includes — the graphics_text.inc precedent.
 *
 * The bug class: graphics_set_texture() early-outs on a cache hit. If the
 * bound slot is destroyed and reloaded (same index, new pixels), a stale hit
 * skips sceGuTexImage and the GE samples the freed buffer. Destroy must
 * invalidate; a raw bind must invalidate everything. */

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include "../../src/graphics_bind_cache.inc"

int main(void) {
    /* Cold cache misses. */
    assert(!bind_cache_hit(5, 1));
    assert(!bind_cache_hit(-1, 0));

    /* Remember, then hit only on exact (texture, filter) pair. */
    bind_cache_remember(5, 1);
    assert(bind_cache_hit(5, 1));
    assert(!bind_cache_hit(5, 2));
    assert(!bind_cache_hit(6, 1));

    /* Destroying a DIFFERENT slot leaves the cache alone. */
    bind_cache_invalidate_for(9);
    assert(bind_cache_hit(5, 1));

    /* Destroying the bound slot invalidates: next bind of the reloaded slot
     * must miss (and rebind) even at the same index and filter. */
    bind_cache_invalidate_for(5);
    assert(!bind_cache_hit(5, 1));
    assert(g_current_set_texture == -99);

    /* Raw bind invalidates everything; the live filter is then stored. */
    bind_cache_remember(7, 1);
    assert(bind_cache_hit(7, 1));
    bind_cache_invalidate_all();
    g_current_filter = 1;
    assert(!bind_cache_hit(7, 1));
    assert(g_current_set_texture == -99);
    assert(g_current_filter == 1);

    /* Save/compare/restore pattern used by the rotated-quad/grid/strip draws:
     * prev values are plain reads of the same statics. */
    bind_cache_remember(3, 0);
    int prev_texture = g_current_set_texture;
    int prev_filter = g_current_filter;
    bind_cache_remember(8, 1);
    assert(prev_texture != g_current_set_texture || prev_filter != g_current_filter);
    /* Restore goes through graphics_set_texture(), which early-outs only on a
     * hit — after an intervening bind it must miss and rebind. */
    assert(!bind_cache_hit(prev_texture, prev_filter));
    bind_cache_remember(prev_texture, prev_filter);
    assert(bind_cache_hit(3, 0));

    printf("PASS: bind cache hit/invalidate discipline (destroy, raw, restore)\n");
    printf("OK: bind cache (against the real graphics_bind_cache.inc)\n");
    return 0;
}
