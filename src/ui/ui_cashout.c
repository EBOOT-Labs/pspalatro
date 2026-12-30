// ui_cashout.c — Cash Out overlay for Balatro PSP
// Unity build: included from main.c, all types from global.h
// Uses ScreenDef declarative builder (ui_def.h).
// Approach: approved v2 wireframe (docs/design/wireframes/cashout-rewards.html):
// bigger body-face rows, left ledger + right gold-coin medallion with the
// tweened payout, gold Continue button. Surface stays in region 59 (112,82
// 300x190); sidebar, owned row and deck remain visible around it.
// Spec: docs/design/specs/cashout.md §10

#include "global.h"
#include "ui/ui_ids.h"
#include "ui/ui_screens.h"
#include "ui/ui_screen.h" // Root nickname: ui_screen.c owns the node; this file only reads/updates it.
#include "ui/ui_def.h"
#include "ui/sidebar.h"
#include "ui/panel.h"
#include "ui/panel_rects.h"
#include <stdio.h>

// ─── Cashout TOTAL display float (#1621) ─────────────────────────────────────
// Declared BEFORE the def table, because the def table's initializer takes its
// address (`.ref_ptr = &g_cashout_total_display`) and a file-scope initializer
// cannot reference a variable declared later. The PSP build caught that; the
// host suite cannot, because ui_cashout.c is in no suite's link set (the draw
// path needs the licensed archive).
// The coin amount formats this and the count-up animates it, so it must be a
// real float with a stable address — anim_track writes through a pointer for
// the life of the tween. Non-static so the wiring is inspectable.
float g_cashout_total_display = 0.0f;

// ─── Row ledger model ────────────────────────────────────────────────────────
// Visible rows are collected from live cashout state every frame: main rows use
// the 14 px body-face row, joker sub-rows the 9 px indented amber row. Keeping
// this as data (rather than tree nodes) lets the approved design centre the
// whole ledger vertically in the 131 px body as rows appear during the payout.
enum CashoutRowKind {
    CASHOUT_ROW_BLIND = 0,
    CASHOUT_ROW_HANDS,
    CASHOUT_ROW_DISCARDS,
    CASHOUT_ROW_INTEREST,
    CASHOUT_ROW_JOKERS,
    CASHOUT_ROW_ROCKET,
    CASHOUT_ROW_GOLDEN,
    CASHOUT_ROW_MOON,
    CASHOUT_ROW_SATELLITE,
};

enum { CASHOUT_MAX_ROWS = 9 };
#define CASHOUT_ROW_MAIN_H 14.0f
#define CASHOUT_ROW_SUB_H 9.0f

struct CashoutRow {
    int kind;
    const char *label;
    int amount;
    bool sub;
};

static int cashout_nonneg(int v) { return v > 0 ? v : 0; }

static int cashout_collect_rows(struct CashoutRow *rows, int max) {
    int n = 0;
#define CASHOUT_ADD(kind_, label_, amount_, sub_)                                                                      \
    do {                                                                                                               \
        if (n < max) {                                                                                                 \
            rows[n].kind = (kind_);                                                                                    \
            rows[n].label = (label_);                                                                                  \
            rows[n].amount = cashout_nonneg(amount_);                                                                  \
            rows[n].sub = (sub_);                                                                                      \
        }                                                                                                              \
        n++;                                                                                                           \
    } while (0)

    const struct CashoutState *co = &g_game_state.cashout;
    CASHOUT_ADD(CASHOUT_ROW_BLIND, "Blind", co->cash_out_blind, false);
    CASHOUT_ADD(CASHOUT_ROW_HANDS, "Hands", co->cash_out_hands, false);
    if (g_game_state.setup.selected_back == BACK_DECK_GREEN)
        CASHOUT_ADD(CASHOUT_ROW_DISCARDS, "Discards", co->cash_out_discards, false);
    CASHOUT_ADD(CASHOUT_ROW_INTEREST, "Interest", co->cash_out_interest, false);
    if (co->cash_out_jokers > 0) {
        CASHOUT_ADD(CASHOUT_ROW_JOKERS, "Jokers", co->cash_out_jokers, false);
        if (co->cash_out_rocket > 0)
            CASHOUT_ADD(CASHOUT_ROW_ROCKET, "Rocket", co->cash_out_rocket, true);
        if (co->cash_out_golden > 0)
            CASHOUT_ADD(CASHOUT_ROW_GOLDEN, "Golden Joker", co->cash_out_golden, true);
        if (co->cash_out_moon > 0)
            CASHOUT_ADD(CASHOUT_ROW_MOON, "To the Moon", co->cash_out_moon, true);
        if (co->cash_out_satellite > 0)
            CASHOUT_ADD(CASHOUT_ROW_SATELLITE, "Satellite", co->cash_out_satellite, true);
    }
#undef CASHOUT_ADD
    return n > max ? max : n;
}

static float cashout_rows_height(const struct CashoutRow *rows, int count) {
    float h = 0.0f;
    for (int i = 0; i < count; i++)
        h += rows[i].sub ? CASHOUT_ROW_SUB_H : CASHOUT_ROW_MAIN_H;
    return h;
}

static const char *cashout_chip_text(void) {
    switch (g_game_state.run.blind) {
    case GAME_BLIND_SMALL:
        return "SMALL BLIND";
    case GAME_BLIND_LARGE:
        return "BIG BLIND";
    case GAME_BLIND_BOSS:
        return "BOSS BLIND";
    default:
        return "ROUND";
    }
}

// ─── Direct-draw helpers (all coordinates include the entry-slide offset) ──
static uint32_t cashout_row_bullet_color(int kind) {
    switch (kind) {
    case CASHOUT_ROW_BLIND:
        return COLOR_CASHOUT_BULLET_BLIND;
    case CASHOUT_ROW_HANDS:
        return COLOR_CASHOUT_BULLET_HANDS;
    case CASHOUT_ROW_DISCARDS:
        return COLOR_CASHOUT_BULLET_DISCARDS;
    case CASHOUT_ROW_INTEREST:
        return COLOR_CASHOUT_BULLET_INTEREST;
    default:
        return COLOR_CASHOUT_BULLET_JOKERS;
    }
}

// Dotted leader between two x positions on a 1 px baseline.
static void cashout_dotted_leader(float x0, float x1, float y, uint32_t color) {
    for (float px = x0; px < x1; px += 3.0f)
        graphics_draw_solid_quad(px, y, 1.0f, 1.0f, color);
}

// ─── The overlay's surface ───────────────────────────────────────────────────
// Region 59 is the panel's rect (112,82 300x190). The inset surface keeps 32's
// red border visible; the 1 px pale edge reproduces the wireframe's inset rim.
static void draw_cashout_surface(struct UINode *n) {
    if (!n || n->w <= 0.0f || n->h <= 0.0f)
        return;
    float x = n->x + n->anim_off_x;
    float y = n->y + n->anim_off_y;
    graphics_set_no_texture();
    graphics_draw_rounded_solid_quad_true(x + 2.0f, y + 2.0f, n->w - 4.0f, n->h - 4.0f, 3.0f,
                                          COLOR_CASHOUT_SURFACE_EDGE);
    graphics_draw_rounded_solid_quad_true(x + 3.0f, y + 3.0f, n->w - 6.0f, n->h - 6.0f, 2.5f,
                                          COLOR_CASHOUT_SURFACE);
}

// Header: gold diamond + "ROUND REWARDS" on the left, blind chip on the right,
// and the fading gold rule at panel y+24.
static void draw_cashout_header(struct UINode *n) {
    if (!n || n->w <= 0.0f || n->h <= 0.0f)
        return;
    float x = n->x + n->anim_off_x;
    float y = n->y + n->anim_off_y;
    int f_body = g_font_slots[FONT_ROLE_BODY];
    int f_tiny = g_font_slots[FONT_ROLE_TINY];

    // 4 px rotated diamond at the title's left.
    float title_cy = y + 7.0f;
    graphics_draw_rotated_solid_quad(x, title_cy - 2.0f, 4.0f, 4.0f, 0.7853982f, COLOR_CASHOUT_GOLD);
    graphics_draw_text(f_body, "ROUND REWARDS", x + 8.0f, title_cy - 4.0f * 0.85f, 0.85f, COLOR_CASHOUT_GOLD);

    // Blind chip, right-aligned in the header row.
    const char *chip = cashout_chip_text();
    float chip_w = graphics_get_text_advance(f_tiny, chip, 1.0f) + 12.0f;
    float chip_h = 12.0f;
    float chip_x = x + n->w - chip_w;
    float chip_y = y + 1.0f;
    graphics_draw_rounded_solid_quad_true(chip_x, chip_y, chip_w, chip_h, 6.0f, COLOR_CASHOUT_CHIP_BG);
    graphics_draw_text_center(f_tiny, chip, chip_x + chip_w * 0.5f, chip_y + chip_h * 0.5f, 1.0f,
                              COLOR_CASHOUT_CHIP_TEXT);

    // Rule sits 2 px below the 14 px header, fading out to the right.
    float ry = y + 16.0f;
    graphics_draw_solid_quad(x, ry, n->w * 0.62f, 1.0f, COLOR_CASHOUT_RULE);
    graphics_draw_solid_quad(x + n->w * 0.62f, ry, n->w * 0.38f, 1.0f, COLOR_CASHOUT_RULE_DIM);
}

static void draw_cashout_main_row(float x, float w, float y, const struct CashoutRow *r) {
    int f = g_font_slots[FONT_ROLE_BODY];
    float cy = y + CASHOUT_ROW_MAIN_H * 0.5f;
    char val[16];
    snprintf(val, sizeof(val), "$%d", r->amount);

    // 4 px diamond bullet at the row's left.
    graphics_draw_rotated_solid_quad(x + 2.0f, cy - 2.0f, 4.0f, 4.0f, 0.7853982f,
                                     cashout_row_bullet_color(r->kind));

    const float label_size = 0.95f;
    const float value_size = 1.0f;
    float label_x = x + 11.0f;
    float label_w = graphics_get_text_advance(f, r->label, label_size);
    float value_w = graphics_get_text_advance(f, val, value_size);
    float value_x = x + w - value_w;

    // 6x11 glyphs are 8 px tall; place their top on the row's centre line.
    graphics_draw_text(f, r->label, label_x, cy - 4.0f * label_size, label_size, COLOR_CASHOUT_CREAM);
    graphics_draw_text(f, val, value_x, cy - 4.0f * value_size, value_size, COLOR_CASHOUT_GOLD);
    cashout_dotted_leader(label_x + label_w + 5.0f, value_x - 5.0f, floorf(cy + 2.0f), COLOR_CASHOUT_LEADER);
}

static void draw_cashout_sub_row(float x, float w, float y, const struct CashoutRow *r) {
    int f = g_font_slots[FONT_ROLE_BODY];
    float cy = y + CASHOUT_ROW_SUB_H * 0.5f;
    char val[16];
    snprintf(val, sizeof(val), "$%d", r->amount);

    // Amber tree bracket: vertical drop into a bottom horizontal arm.
    graphics_draw_solid_quad(x + 12.0f, cy - 4.0f, 1.0f, 6.0f, COLOR_CASHOUT_AMBER_BRANCH);
    graphics_draw_solid_quad(x + 12.0f, cy + 2.0f, 5.0f, 1.0f, COLOR_CASHOUT_AMBER_BRANCH);

    const float label_size = 0.78f;
    const float value_size = 0.82f;
    float label_x = x + 19.0f;
    float label_w = graphics_get_text_advance(f, r->label, label_size);
    float value_w = graphics_get_text_advance(f, val, value_size);
    float value_x = x + w - value_w;

    graphics_draw_text(f, r->label, label_x, cy - 4.4f * label_size, label_size, COLOR_CASHOUT_AMBER);
    graphics_draw_text(f, val, value_x, cy - 4.4f * value_size, value_size, COLOR_CASHOUT_AMBER_VALUE);
    cashout_dotted_leader(label_x + label_w + 5.0f, value_x - 5.0f, floorf(cy + 1.5f),
                          COLOR_CASHOUT_AMBER_LEADER);
}

// Left ledger: main rows 14 px, joker sub-rows 9 px, vertically centred in the
// 131 px body (matches the approved wireframe's fit: 5*14 + 4*9 = 106 px max).
static void draw_cashout_list(struct UINode *n) {
    if (!n || n->w <= 0.0f || n->h <= 0.0f)
        return;
    float x = n->x + n->anim_off_x;
    float y = n->y + n->anim_off_y;
    float w = n->w;

    struct CashoutRow rows[CASHOUT_MAX_ROWS];
    int count = cashout_collect_rows(rows, CASHOUT_MAX_ROWS);
    float total_h = cashout_rows_height(rows, count);
    float cy = y + floorf((n->h - total_h) * 0.5f);
    for (int i = 0; i < count; i++) {
        if (rows[i].sub) {
            draw_cashout_sub_row(x, w, cy, &rows[i]);
            cy += CASHOUT_ROW_SUB_H;
        } else {
            draw_cashout_main_row(x, w, cy, &rows[i]);
            cy += CASHOUT_ROW_MAIN_H;
        }
    }
}

static void cashout_draw_coin(float cx, float cy) {
    graphics_set_no_texture();
    // Outer bright rim, dark recessed ring, gold face, brighter centre, shine.
    graphics_draw_rounded_solid_quad_true(cx - 24.0f, cy - 24.0f, 48.0f, 48.0f, 24.0f, COLOR_CASHOUT_COIN_RIM);
    graphics_draw_rounded_solid_quad_true(cx - 22.5f, cy - 22.5f, 45.0f, 45.0f, 22.5f, COLOR_CASHOUT_COIN_DARK);
    graphics_draw_rounded_solid_quad_true(cx - 20.5f, cy - 20.5f, 41.0f, 41.0f, 20.5f, COLOR_CASHOUT_COIN_FACE);
    graphics_draw_rounded_solid_quad_true(cx - 17.0f, cy - 17.0f, 34.0f, 34.0f, 17.0f, COLOR_CASHOUT_COIN_LIGHT);
    graphics_draw_rounded_solid_quad_true(cx - 13.0f, cy - 17.5f, 16.0f, 8.0f, 4.0f, COLOR_CASHOUT_COIN_SHINE);

    int f_large = g_font_slots[FONT_ROLE_LARGE];
    // 1 px light drop under the dark $ gives the embossed coin look.
    graphics_draw_text_center(f_large, "$", cx, cy + 1.0f, 1.05f, COLOR_CASHOUT_COIN_SHINE_TEXT);
    graphics_draw_text_center(f_large, "$", cx, cy, 1.05f, COLOR_CASHOUT_COIN_SYMBOL);
}

// Right medallion: divider, 48 px gold coin, the tweened amount, caption.
static void draw_cashout_medal(struct UINode *n) {
    if (!n || n->w <= 0.0f || n->h <= 0.0f)
        return;
    float x = n->x + n->anim_off_x;
    float y = n->y + n->anim_off_y;
    int f_large = g_font_slots[FONT_ROLE_LARGE];
    int f_tiny = g_font_slots[FONT_ROLE_TINY];

    // Column divider, 1 px amber at 16% alpha.
    graphics_draw_solid_quad(x, y + 2.0f, 1.0f, n->h - 4.0f, COLOR_CASHOUT_DIVIDER);

    const float coin_d = 48.0f;
    const float amount_size = 0.95f;
    const float amount_glyph_h = 15.0f * amount_size;
    const float caption_glyph_h = 6.0f;
    const float gap_coin_amt = 3.0f, gap_amt_cap = 2.0f;
    const float block_h = coin_d + gap_coin_amt + amount_glyph_h + gap_amt_cap + caption_glyph_h;
    float top = y + floorf((n->h - block_h) * 0.5f);
    float cx = x + n->w * 0.5f + 1.0f; // balance the 1 px divider

    cashout_draw_coin(cx, top + coin_d * 0.5f);

    float amount = g_cashout_total_display;
    if (amount < 0.0f)
        amount = 0.0f;
    char amount_buf[16];
    snprintf(amount_buf, sizeof(amount_buf), "$%.0f", amount);
    float amount_cy = top + coin_d + gap_coin_amt + amount_glyph_h * 0.5f;
    graphics_draw_text_center(f_large, amount_buf, cx, amount_cy, amount_size, COLOR_CASHOUT_GOLD_BRIGHT);

    float cap_cy = top + coin_d + gap_coin_amt + amount_glyph_h + gap_amt_cap + caption_glyph_h * 0.5f;
    graphics_draw_text_center(f_tiny, "EARNED THIS ROUND", cx, cap_cy, 1.0f, COLOR_CASHOUT_CAPTION);
}

// Gold button style: 3 px radius, lit edge, slight lift shadow.
static void pb_cashout_button(struct UINode *n) {
    if (!n)
        return;
    n->solid_round = true;
    n->corner_r = 3.0f;
    n->border = 1;
    n->emboss = 1.0f;
    n->shadow_offset = 1.5f;
    n->shadow_color = RGBA_TO_PSP(0, 0, 0, 120);
}

// ─── Screen definition ───────────────────────────────────────────────────────
// Absolute children inside the 300x190 overlay (the wireframe's exact grid):
//   header x10 y8 280x14; rule at y24..25;
//   list   x10 y25 184x131; medal x196 y25 94x131 (2 px gap + 1 px divider);
//   button x72 y158 156x24 (centred in the 280 px content, 2 px below body).
// The ZSTACK panel itself spans the full overlay so 32's frame stays untouched.
static const ScreenDef cashout_def[] = {
    {.type = UI_ZSTACK,
     .expand_w = true,
     .expand_h = true,
     .no_fill = true,
     .id_str = "panel"},

    {.parent = "panel",
     .type = UI_OBJECT,
     .off_x = 10.0f,
     .off_y = 8.0f,
     .min_w = 280.0f,
     .min_h = 14.0f,
     .draw_func = draw_cashout_header,
     .id_str = "header"},

    {.parent = "panel",
     .type = UI_OBJECT,
     .off_x = 10.0f,
     .off_y = 25.0f,
     .min_w = 184.0f,
     .min_h = 131.0f,
     .draw_func = draw_cashout_list,
     .id_str = "ledger"},

    // The medallion owns the total display (the tweened float, #1621).
    {.parent = "panel",
     .type = UI_OBJECT,
     .off_x = 196.0f,
     .off_y = 25.0f,
     .min_w = 94.0f,
     .min_h = 131.0f,
     .ref_ptr = &g_cashout_total_display,
     .ref_type = UI_REF_FLOAT,
     .ref_format = "$%.0f",
     .draw_func = draw_cashout_medal,
     .id_str = "total"},

    // Continue button (cashout.md §10: one gold action, bottom centre).
    {.parent = "panel",
     .type = UI_BUTTON,
     .off_x = 72.0f,
     .off_y = 158.0f,
     .min_w = 156.0f,
     .min_h = 24.0f,
     .color = COLOR_CASHOUT_BUTTON,
     .text = "Continue",
     .text_color = COLOR_TEXT_ON_GOLD,
     .text_size = 0.9f,
     .font_id = FONT_ROLE_BODY,
     .border = 1,
     .focusable = true,
     .userdata = 900,
     .post_build = pb_cashout_button,
     .id_str = "continue_button"},
};

#define CASHOUT_DEF_COUNT (sizeof(cashout_def) / sizeof(cashout_def[0]))

// ─── Root + builder ─────────────────────────────────────────────────────────
// #2552: the screen root holds the panel's permanent regions (sidebar, owned
// row, deck, frame 32 and overlay 59); the overlay contains the payout content.
static TweenF s_cashout_total_tween;
#define CASHOUT_TOTAL_TWEEN_SECS 0.3f
static int g_cashout_entry_frame = -1; // entry frame, -1 = settled

void ui_build_cashout(void) {
    struct UINode *root = ui_screen_root(UI_SCREEN_CASHOUT);
    if (root) {
        ui_destroy(root);
        ui_screen_set_root(UI_SCREEN_CASHOUT, NULL);
        ui_build_focus_list(NULL);
    }

    root = ui_zstack(0.0f, 0.0f);
    if (!root)
        return; // #1252: pool exhaustion — retry on the next entry
    root->name = "cashout_root";
    root->expand_w = true;
    root->expand_h = true;
    root->no_fill = true; // the stage background provides the felt
    ui_screen_set_root(UI_SCREEN_CASHOUT, root);

    // Permanent in-run regions: sidebar, owned row, deck, frame 32 and overlay 59.
    ui_panel_build(root, SIDEBAR_PHASE_CASHOUT);
    ui_build_sidebar(root, SIDEBAR_PHASE_CASHOUT);

    struct UINode *overlay = ui_find_by_id(root, UI_ID_PANEL_CASHOUT_OVERLAY);
    if (overlay) {
        ui_build_from_def(overlay, cashout_def, CASHOUT_DEF_COUNT);
        struct UINode *panel = ui_find_by_name(overlay, "panel");
        if (panel) {
            panel->no_fill = true;
            panel->color = 0;
            panel->variant.draw_func = draw_cashout_surface;
        }
    }

    ui_layout(root, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    ui_panel_place(root);                     // absolute screen regions, after the flow layout
    ui_screen_publish_ids(UI_SCREEN_CASHOUT); // ADR-0004: router-owned lookup table
    ui_sort_layer_walk(root);
    ui_build_focus_list(root);
    ui_focus_first_visible();

    // #2552: entry is the shared 20-frame slide-up (panel.md §5), the same curve
    // the shop uses. Reduced motion parks it settled; a visible entry is locked.
    g_cashout_entry_frame = g_settings.reduced_motion ? PANEL_ENTRY_LOCK_FRAMES : 0;
    if (!g_settings.reduced_motion)
        panel_lock_arm(PANEL_LOCK_ENTRY);
}

// ─── Main draw entry point ───────────────────────────────────────────────────
void ui_cashout_draw(void) {
    // Background is the universal draw_stage_background() (draw_core.c runs it
    // for stage INGAME before this panel) — no bg draw here. CRT + vignette are
    // global in draw_core.c — do not duplicate here.

    struct UINode *root = ui_screen_root(UI_SCREEN_CASHOUT);
    if (!root)
        return;

    // Layout and draw
    ui_layout(root, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    ui_panel_place(root); // absolute screen regions, after the flow layout

    // Sidebar data (round score, hands, discards, money, ante, round)
    ui_update_sidebar_data(root);

    // #1591: the payout counts up instead of jumping. Same shared track the shop
    // and in-game screens use, so entering the shop afterwards cannot start a
    // second tween on the same float.
    ui_sidebar_money_tween_update(0.3f);

    // #1621: the panel's own coin total counts up on its own track. Runs after
    // the tree is built, so the medallion draws this frame's value. A fresh
    // payout starts from the previous screen's figure unless snapped when the
    // new round resets the value.
    if (g_game_state.cashout.cash_out_value == 0)
        ui_tween_snap(&s_cashout_total_tween, &g_cashout_total_display, 0.0f);
    ui_tween_to(&s_cashout_total_tween, &g_cashout_total_display, (float)g_game_state.cashout.cash_out_value,
                CASHOUT_TOTAL_TWEEN_SECS);

    // #2552: slide the overlay up inside 32 with the shared 20-frame ease-out
    // curve; sidebar, owned row, deck and frame stay put.
    struct UINode *overlay = ui_find_by_id(root, UI_ID_PANEL_CASHOUT_OVERLAY);
    if (overlay) {
        float h = overlay->h > 0.0f ? overlay->h : (float)PANEL_RECT_H;
        float off = panel_overlay_entry_offset(g_cashout_entry_frame, h);
        if (off > 0.0f)
            ui_offset_subtree_y(overlay, off);
    }
    if (g_cashout_entry_frame >= 0) {
        g_cashout_entry_frame++;
        if (g_cashout_entry_frame >= PANEL_ENTRY_LOCK_FRAMES)
            g_cashout_entry_frame = -1;
    }

    draw_screen_chrome(root);
    ui_draw(root);
    ui_draw_focus_pass(root);
}
