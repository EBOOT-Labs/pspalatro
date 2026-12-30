#include "global.h"
#include "game_api.h"

static void shop_exit_to_blinds(void) {
    // #2927: reference G.FUNCS.toggle_shop runs ending_shop jokers (Perkeo)
    // before the shop closes (button_callbacks.lua:2424-2430).
    game_apply_ending_shop_jokers();
    game_save_run();
    game_go_to_stage(GAME_STAGE_BLINDS, GAME_SUBSTAGE_BLINDS_DEFAULT);
}

// First reachable shop item going right/down from the action column:
// singles shelf first, then voucher, then booster row, then the deck edge.
static void shop_focus_first_goods(void) {
    int first = game_util_get_first_shop_single_index();
    if (first >= 0) {
        g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_SINGLES;
        g_game_state.ui_anim.highlighted_item = first;
        return;
    }
    if (g_game_state.shop.voucher_available) {
        g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_VOUCHER;
        g_game_state.ui_anim.highlighted_item = 0;
        return;
    }
    int b = game_util_get_first_shop_booster_index();
    if (b >= 0) {
        g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_BOOSTERS;
        g_game_state.ui_anim.highlighted_item = b;
        return;
    }
    g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_DECK;
}

// ── Shop next round zone ────────────────────────────────────────────────────

void game_input_update_shop_next_round(bool no_input) {
    if (!no_input) {
        // TRIANGLE shortcut: Next Round from any zone
        if (input_was_button_pressed(INPUT_BUTTON_TRIANGLE)) {
            shop_exit_to_blinds();
            return;
        }

        if (input_was_button_pressed(INPUT_BUTTON_CROSS)) {
            shop_exit_to_blinds();
        }

        // UP → JOKERS zone (if owned), DOWN → SHOP_REROLL
        if (input_was_button_repeated(INPUT_BUTTON_DOWN)) {
            g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_REROLL;
        } else if (input_was_button_repeated(INPUT_BUTTON_UP)) {
            if (game_util_focus_top_row()) {
                // focused jokers or consumables in the top row
            } else {
                // no jokers/consumables — stay on next round
            }
        } else if (input_was_button_repeated(INPUT_BUTTON_RIGHT)) {
            shop_focus_first_goods();
        } else if (input_was_button_repeated(INPUT_BUTTON_LEFT)) {
            g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_RUN_INFO;
        }
    }
}

// ── Shop reroll zone ────────────────────────────────────────────────────────

void game_input_update_shop_reroll(bool no_input) {
    if (!no_input) {
        // TRIANGLE shortcut: Next Round from any zone
        if (input_was_button_pressed(INPUT_BUTTON_TRIANGLE)) {
            shop_exit_to_blinds();
            return;
        }

        // CIRCLE → next round zone
        if (input_was_button_pressed(INPUT_BUTTON_CIRCLE)) {
            g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_NEXT_ROUND;
            return;
        }

        // UP → SHOP_NEXT_ROUND, DOWN → SHOP_SINGLES (wrap)
        if (input_was_button_repeated(INPUT_BUTTON_UP)) {
            g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_NEXT_ROUND;
        } else if (input_was_button_repeated(INPUT_BUTTON_DOWN)) {
            // A sold-out singles shelf must not swallow DOWN when the voucher
            // or booster row still has something to focus.
            shop_focus_first_goods();
        } else if (input_was_button_repeated(INPUT_BUTTON_RIGHT)) {
            shop_focus_first_goods();
        } else if (input_was_button_repeated(INPUT_BUTTON_LEFT)) {
            g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_RUN_INFO;
        }

        if (input_was_button_pressed(INPUT_BUTTON_CROSS)) {
            audio_play_sfx(SFX_BUTTON, 0.6f);
            game_shop_reroll();
        }
    }
}

// ── Shop singles zone ───────────────────────────────────────────────────────

void game_input_update_shop_singles(bool no_input) {
    if (!no_input) {
        // TRIANGLE shortcut: Next Round from any zone
        if (input_was_button_pressed(INPUT_BUTTON_TRIANGLE)) {
            shop_exit_to_blinds();
            return;
        }

        // CIRCLE → next round zone
        if (input_was_button_pressed(INPUT_BUTTON_CIRCLE)) {
            g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_NEXT_ROUND;
            return;
        }

        // UP → SHOP_REROLL (wrap), DOWN → SHOP_BOOSTERS
        if (input_was_button_repeated(INPUT_BUTTON_UP)) {
            audio_play_sfx(SFX_HIGHLIGHT, 0.3f);
            g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_REROLL;
        } else if (input_was_button_repeated(INPUT_BUTTON_DOWN)) {
            audio_play_sfx(SFX_HIGHLIGHT, 0.3f);
            // #2888: every direction must move; the bottom row is voucher +
            // boosters, so visit whichever of the two is actually on offer.
            int b = game_util_get_first_shop_booster_index();
            if (b >= 0) {
                g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_BOOSTERS;
                g_game_state.ui_anim.highlighted_item = b;
            } else if (g_game_state.shop.voucher_available) {
                g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_VOUCHER;
                g_game_state.ui_anim.highlighted_item = 0;
            } else {
                g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_NEXT_ROUND;
            }
        } else if (input_was_button_repeated(INPUT_BUTTON_RIGHT)) {
            audio_play_sfx(SFX_HIGHLIGHT, 0.3f);
            int next = shop_find_next_available(g_game_state.ui_anim.highlighted_item,
                                                g_game_state.shop.total_items, shop_item_avail);
            if (next >= 0) {
                g_game_state.ui_anim.highlighted_item = next;
            } else {
                // At or past last available item — transition to voucher zone
                if (g_game_state.shop.voucher_available) {
                    g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_VOUCHER;
                    g_game_state.ui_anim.highlighted_item = 0;
                } else if (g_game_state.shop.booster_count > 0) {
                    g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_BOOSTERS;
                    g_game_state.ui_anim.highlighted_item = game_util_get_first_shop_booster_index();
                } else {
                    g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_DECK;
                }
            }
        } else if (input_was_button_repeated(INPUT_BUTTON_LEFT)) {
            audio_play_sfx(SFX_HIGHLIGHT, 0.3f);
            if (g_game_state.ui_anim.highlighted_item > 0) {
                int prev = shop_find_prev_available(g_game_state.ui_anim.highlighted_item,
                                                    g_game_state.shop.total_items, shop_item_avail);
                if (prev >= 0) {
                    g_game_state.ui_anim.highlighted_item = prev;
                    return;
                }
            }
            // At the leftmost remaining card (including a hole at index 0),
            // leave the singles row for the action column instead of sinking.
            g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_NEXT_ROUND;
        }

        if (input_was_button_pressed(INPUT_BUTTON_RIGHT_TRIGGER)) {
            audio_play_sfx(SFX_BUTTON, 0.6f);
            game_shop_buy_highlighted_item(false);
        }

        if (input_was_button_pressed(INPUT_BUTTON_LEFT_TRIGGER)) {
            audio_play_sfx(SFX_BUTTON, 0.6f);
            game_shop_buy_highlighted_item(true);
        }
    }
}

// ── Shop boosters zone ──────────────────────────────────────────────────────

void game_input_update_shop_boosters(bool no_input) {
    if (!no_input) {
        // TRIANGLE shortcut: Next Round from any zone
        if (input_was_button_pressed(INPUT_BUTTON_TRIANGLE)) {
            shop_exit_to_blinds();
            return;
        }

        // CIRCLE → next round zone
        if (input_was_button_pressed(INPUT_BUTTON_CIRCLE)) {
            g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_NEXT_ROUND;
            return;
        }

        // UP → SHOP_SINGLES, DOWN → SHOP_VOUCHER
        if (input_was_button_repeated(INPUT_BUTTON_UP)) {
            int first = game_util_get_first_shop_single_index();
            if (first >= 0) {
                g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_SINGLES;
                g_game_state.ui_anim.highlighted_item = first;
            } else {
                // No cards above: climb to Reroll, never an absent singles slot.
                g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_REROLL;
            }
        } else if (input_was_button_repeated(INPUT_BUTTON_DOWN)) {
            // #2888: as above — no voucher must not swallow the key.
            if (g_game_state.shop.voucher_available) {
                g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_VOUCHER;
                g_game_state.ui_anim.highlighted_item = 0;
            } else {
                g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_NEXT_ROUND;
            }
        } else if (input_was_button_repeated(INPUT_BUTTON_RIGHT)) {
            int next = shop_find_next_available(g_game_state.ui_anim.highlighted_item,
                                                g_game_state.shop.booster_count, shop_booster_avail);
            if (next >= 0)
                g_game_state.ui_anim.highlighted_item = next;
            else
                g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_DECK;
        } else if (input_was_button_repeated(INPUT_BUTTON_LEFT)) {
            // #2040: LEFT leaves the booster row for the voucher, so it must
            // carry the same `voucher_available` guard DOWN already has twelve
            // lines above — the rule was applied at one call site and missed at
            // the other two in this same function.
            //
            // Without it, focus lands on a zone that owns no card: shop.c:483
            // only gives the voucher a focus frame when it is visible and
            // shop.c:835 only draws the buy prompt then, so the player sits on a
            // phantom zone with nothing highlighted and no way off it. Reachable
            // as soon as game_shop_buy_voucher() clears voucher_available
            // (game_shop.c:898) while boosters remain unbought.
            int _to_voucher = g_game_state.shop.voucher_available;
            int _to_next = INPUT_FOCUSED_ZONE_SHOP_NEXT_ROUND;
            int prev = -1;
            if (g_game_state.ui_anim.highlighted_item > 0) {
                prev = shop_find_prev_available(g_game_state.ui_anim.highlighted_item,
                                                g_game_state.shop.booster_count, shop_booster_avail);
            }
            if (prev >= 0) {
                g_game_state.ui_anim.highlighted_item = prev;
            } else {
                g_game_state.input_state.input_focused_zone =
                    _to_voucher ? INPUT_FOCUSED_ZONE_SHOP_VOUCHER : _to_next;
            }
        }

        if (input_was_button_pressed(INPUT_BUTTON_RIGHT_TRIGGER)) {
            audio_play_sfx(SFX_BUTTON, 0.6f);
            game_buy_booster();
        }
    }
}

// ── Shop voucher zone ───────────────────────────────────────────────────────

void game_input_update_shop_voucher(bool no_input) {
    if (!no_input) {
        // TRIANGLE shortcut: Next Round from any zone
        if (input_was_button_pressed(INPUT_BUTTON_TRIANGLE)) {
            shop_exit_to_blinds();
            return;
        }

        // CIRCLE → next round zone
        if (input_was_button_pressed(INPUT_BUTTON_CIRCLE)) {
            g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_NEXT_ROUND;
            return;
        }

        if (input_was_button_repeated(INPUT_BUTTON_LEFT)) {
            // ponytail: #642 — check the helper result, not just item_count:
            // both sold → -1 → fall through to Next Round instead of landing on it
            int first = game_util_get_first_shop_single_index();
            if (first >= 0) {
                g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_SINGLES;
                g_game_state.ui_anim.highlighted_item = first;
            } else {
                g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_NEXT_ROUND;
            }
        } else if (input_was_button_repeated(INPUT_BUTTON_RIGHT)) {
            int b = game_util_get_first_shop_booster_index();
            if (b >= 0) {
                g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_BOOSTERS;
                g_game_state.ui_anim.highlighted_item = b;
            } else {
                g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_DECK;
            }
        }
        // UP → SHOP_BOOSTERS, else the first card / Reroll; DOWN → SHOP_NEXT_ROUND
        else if (input_was_button_repeated(INPUT_BUTTON_UP)) {
            int b = game_util_get_first_shop_booster_index();
            if (b >= 0) {
                g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_BOOSTERS;
                g_game_state.ui_anim.highlighted_item = b;
            } else {
                int first = game_util_get_first_shop_single_index();
                if (first >= 0) {
                    g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_SINGLES;
                    g_game_state.ui_anim.highlighted_item = first;
                } else {
                    g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_REROLL;
                }
            }
        } else if (input_was_button_repeated(INPUT_BUTTON_DOWN)) {
            g_game_state.input_state.input_focused_zone = INPUT_FOCUSED_ZONE_SHOP_NEXT_ROUND;
        }

        if (input_was_button_pressed(INPUT_BUTTON_RIGHT_TRIGGER)) {
            audio_play_sfx(SFX_BUTTON, 0.6f);
            game_shop_buy_voucher();
        }
    }
}
