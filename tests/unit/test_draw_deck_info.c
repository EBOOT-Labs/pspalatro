/* test_draw_deck_info.c — host tests for the deck-info view's index guards
 * (deferred candidate §3). Links the REAL src/draw_deck_info.c plus the real
 * util_cards/util_deck predicates; everything else is stubbed here or in
 * test_stubs.c. The pre-fix failures are intra-struct overwrites (no ASan
 * trap), so the assertions are sentinel values, not crash expectations:
 * a suit=7 card incremented rank_count[3] (card_count[7] aliases it). The
 * focused-card hint lookups (g_enhancement_hint/g_edition_hint) are pinned the
 * same way: forged values past the table ends are UBSan bounds errors. */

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
    /* suit is uint8_t, so the forged range is 4..255: probe the first invalid
     * value, the aliasing case the original suite pinned (card_count[7] aliases
     * rank_count[3]), and the uint8_t maximum. */
    static const uint8_t bad_suits[] = {4, 7, 255};
    static struct Card bad;

    for (size_t k = 0; k < sizeof(bad_suits) / sizeof(bad_suits[0]); k++) {
        memset(&bad, 0, sizeof(bad));
        bad.suit = bad_suits[k];
        bad.rank = CARD_RANK_ACE;

        memset(&g_game_state, 0, sizeof(g_game_state));
        g_game_state.full_deck.cards[0] = &bad;
        g_game_state.full_deck.card_count = 1;
        g_game_state.deck_info.partial = false;

        game_draw_offscreen_deck_info();

        for (int s = 0; s < 4; s++)
            assert(g_game_state.deck_info.card_count[s] == 0);
        assert(g_game_state.deck_info.rank_count[3] == 0); /* alias target of card_count[7] */
    }
    printf("PASS: out-of-range suit is skipped, no bucket corruption\n");
}

static void test_valid_suit_is_bucketed(void) {
    /* Positive control for the suit guard: the highest valid suit (3) must
     * still bucket, so a guard mutated to reject valid suits fails here. */
    static struct Card good;
    memset(&good, 0, sizeof(good));
    good.suit = CARD_SUIT_SPADES;
    good.rank = CARD_RANK_ACE;

    memset(&g_game_state, 0, sizeof(g_game_state));
    g_game_state.full_deck.cards[0] = &good;
    g_game_state.full_deck.card_count = 1;
    g_game_state.deck_info.partial = false;

    game_draw_offscreen_deck_info();

    assert(g_game_state.deck_info.card_count[CARD_SUIT_SPADES] == 1);
    assert(g_game_state.deck_info.cards[CARD_SUIT_SPADES][0] == &good);
    printf("PASS: valid suit is bucketed\n");
}

static void test_current_card_coords_out_of_range(void) {
    /* current_card_x/y are plain ints: probe both sides of both bounds
     * (negative, first-invalid and far-out) at y and at x. Each draw must
     * complete without touching in_current_deck[y][x] (UBSan bounds would
     * report it pre-fix; the run target fails on runtime errors). */
    static const struct {
        int x, y;
    } bad_coords[] = {{0, -1}, {0, 4}, {0, 9}, {-1, 0}, {DECK_INFO_MAX_SUIT_CARDS, 0}, {9999, 0}, {-5, -5}};

    for (size_t k = 0; k < sizeof(bad_coords) / sizeof(bad_coords[0]); k++) {
        memset(&g_game_state, 0, sizeof(g_game_state));
        g_game_state.deck_info.partial = true;
        g_game_state.deck_info.current_card_x = bad_coords[k].x;
        g_game_state.deck_info.current_card_y = bad_coords[k].y;
        g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_DECK_INFO_CARD;

        game_draw_deck_info();
    }
    printf("PASS: current_card_x/y out of range draws without OOB read\n");
}

static void test_forged_enhancement_edition_are_not_indexed(void) {
    /* The focused-card hint indexes g_enhancement_hint[enhancement] and
     * g_edition_hint[edition]; both fields are uint8_t, so a forged card can
     * carry any value past the table ends. In-range controls ride along so
     * the guards cannot over-reject valid cards. */
    static const struct {
        uint8_t enhancement, edition;
    } cases[] = {{99, CARD_EDITION_BASE},
                 {CARD_ENHANCEMENT_NONE, 99},
                 {CARD_ENHANCEMENT_BONUS, CARD_EDITION_FOIL}};

    for (size_t k = 0; k < sizeof(cases) / sizeof(cases[0]); k++) {
        memset(&g_game_state, 0, sizeof(g_game_state));
        g_game_state.deck_info.partial = true;
        g_game_state.deck_info.current_card_x = 0;
        g_game_state.deck_info.current_card_y = 0;
        g_game_state.deck_info.current_card.enhancement = cases[k].enhancement;
        g_game_state.deck_info.current_card.edition = cases[k].edition;
        g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_DECK_INFO_CARD;

        game_draw_deck_info();
    }
    printf("PASS: forged enhancement/edition are not indexed\n");
}

int main(void) {
    test_out_of_range_suit_is_skipped();
    test_valid_suit_is_bucketed();
    test_current_card_coords_out_of_range();
    test_forged_enhancement_edition_are_not_indexed();
    printf("OK: deck-info index guards\n");
    return 0;
}
