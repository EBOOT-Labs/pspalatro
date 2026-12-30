/* test_draw_deck_info.c — host tests for the deck-info view's index guards
 * (deferred candidate §3). Links the REAL src/draw_deck_info.c plus the real
 * util_cards/util_deck predicates; everything else is stubbed here or in
 * test_stubs.c. The pre-fix failures are intra-struct overwrites (no ASan
 * trap), so the assertions are sentinel values, not crash expectations:
 * a suit=7 card incremented rank_count[3] (card_count[7] aliases it). */

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "global.h"

struct GameState g_game_state;

/* Strong stubs for symbols draw_deck_info.c pulls from files this suite does
 * not link (graphics.c / game.c / game_util.c / draw_core.c). */
void graphics_set_offscreen_render_target(void) {
}
void graphics_unset_offscreen_render_target(void) {
}
void ui_create_subpage_draw(struct UINode *root) {
    (void)root;
}
void game_set_card_name(struct Card *card, char *name, size_t name_size) {
    (void)card;
    snprintf(name, name_size, "Card");
}
int game_util_get_card_original_chips(struct Card *card) {
    (void)card;
    return 10;
}
struct TexCoords g_ui_assets_tex_coords[UI_ASSETS_COUNT];
struct TexCoords g_enhancement_tex_coords[CARD_ENHANCEMENT_COUNT];
const char *g_enhancement_hint[CARD_ENHANCEMENT_COUNT];
const char *g_edition_hint[CARD_EDITION_COUNT];

static void test_out_of_range_suit_is_skipped(void) {
    static struct Card bad;
    memset(&bad, 0, sizeof(bad));
    bad.suit = 7;
    bad.rank = CARD_RANK_ACE;

    memset(&g_game_state, 0, sizeof(g_game_state));
    g_game_state.full_deck.cards[0] = &bad;
    g_game_state.full_deck.card_count = 1;
    g_game_state.deck_info.partial = false;

    game_draw_offscreen_deck_info();

    for (int s = 0; s < 4; s++)
        assert(g_game_state.deck_info.card_count[s] == 0);
    assert(g_game_state.deck_info.rank_count[3] == 0); /* alias target of card_count[7] */
    printf("PASS: out-of-range suit is skipped, no bucket corruption\n");
}

/* Sweep 4: a NULL hole in the deck array (count exceeds filled entries)
 * must be skipped, never dereferenced — the rank comparator already
 * NULL-guards, these loops did not. */
static void test_null_card_hole_is_skipped(void) {
    memset(&g_game_state, 0, sizeof(g_game_state));
    g_game_state.full_deck.cards[0] = NULL;
    g_game_state.full_deck.card_count = 1;
    g_game_state.deck_info.partial = false;

    game_draw_offscreen_deck_info();

    for (int s = 0; s < 4; s++)
        assert(g_game_state.deck_info.card_count[s] == 0);
    printf("PASS: NULL card hole is skipped, no deref\n");
}

static void test_current_card_y_out_of_range_draws_hint_line_only(void) {
    memset(&g_game_state, 0, sizeof(g_game_state));
    g_game_state.deck_info.partial = true;
    g_game_state.deck_info.current_card_x = 0;
    g_game_state.deck_info.current_card_y = 9; /* beyond the 4 suit rows */
    g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_DECK_INFO_CARD;

    /* Must complete without touching in_current_deck[9][...] (UBSan bounds
     * would report it pre-fix; the run target fails on runtime errors). */
    game_draw_deck_info();
    printf("PASS: current_card_y out of range draws without OOB read\n");
}

int main(void) {
    test_out_of_range_suit_is_skipped();
    test_null_card_hole_is_skipped();
    test_current_card_y_out_of_range_draws_hint_line_only();
    printf("OK: deck-info index guards\n");
    return 0;
}
