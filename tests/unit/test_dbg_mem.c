/* test_dbg_mem.c — host tests for the dbg_mem accounting counters.
 *
 * Links the REAL src/dbg_mem.c. The byte counters are deliberately
 * conservative (never decremented on free; see dbg_mem.c), but the alloc/free
 * COUNTS feed the debug overlay's leak heuristic (alloc - free == live
 * allocations, draw_core.c). realloc of a live pointer used to bump
 * alloc_count with no matching free_count, so the heuristic grew spuriously
 * on every realloc; realloc(p, 0) freed p and counted nothing.
 */

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "dbg_mem.h"

static int live(void) {
    return g_dbg_mem_alloc_count - g_dbg_mem_free_count;
}

static void test_counts_track_live_allocations(void) {
    int base = live();

    void *p = dbg_malloc(16, __FILE__, __LINE__);
    assert(p != NULL);
    assert(live() == base + 1);

    void *q = dbg_realloc(p, 64, __FILE__, __LINE__);
    assert(q != NULL);
    assert(live() == base + 1); /* realloc moves the allocation; net live unchanged */

    void *r = dbg_realloc(NULL, 8, __FILE__, __LINE__);
    assert(r != NULL);
    assert(live() == base + 2); /* realloc(NULL) acts like malloc */

    dbg_realloc(q, 0, __FILE__, __LINE__); /* frees q, like free(p) */
    assert(live() == base + 1);

    dbg_free(NULL, __FILE__, __LINE__);
    assert(live() == base + 1);

    dbg_free(r, __FILE__, __LINE__);
    assert(live() == base);

    printf("PASS: dbg_mem alloc/free counts track live allocations\n");
}

int main(void) {
    test_counts_track_live_allocations();
    printf("OK: dbg_mem accounting (against the real src/dbg_mem.c)\n");
    return 0;
}
