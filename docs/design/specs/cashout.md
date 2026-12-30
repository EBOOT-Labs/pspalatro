---
type: doc
status: done
area: project
tags: [cashout]
---

# Screen: Cash Out

**Current** — Screen: Cash Out.
**Purpose:** Show round earnings breakdown and confirm money added to wallet before proceeding to shop.
**Source:** `LAYER_CASH_OUT`, `game_go_to_stage(INGAME, INGAME_WON)` → `SUBSTAGE_INGAME_WON`
**Build approach:** approved v2 wireframe `docs/design/wireframes/cashout-rewards.html`; `ScreenDef` root + direct-draw header/ledger/medallion in `src/ui/ui_cashout.c` + sidebar via `ui_build_sidebar()`
**Last revised:** 2026-12-30 — v2 (larger type, gold-coin payout medallion)

---

## 1. Layout (approved v2)

```
┌──────────────────────────────────────────────────┐
│ sidebar   │ owned jokers / consumables (top row)  │
│ 4,0       │                                       │
│ 100×272   │  ┌─ panel 112,82 300×190 ─────────┐  │
│           │  │ ROUND REWARDS        [SMALL BLIND]│ │
│           │  │ ─────────────────────────────── │  │
│           │  │ • Blind  ······· $3   │   (coin) │  │
│           │  │ • Hands  ······· $2   │    $16   │  │
│           │  │ • Interest ····· $1   │ EARNED   │  │
│           │  │ • Jokers ······· $8   │ THIS     │  │
│           │  │   ├ Rocket ····· $2   │ ROUND    │  │
│           │  │   ├ Golden Joker  $4  │          │  │
│           │  │   └ To the Moon   $2  │          │  │
│           │  │ ─────────────────────────────── │  │
│           │  │            [ Continue ]          │  │
│           │  └──────────────────────────────────┘ │
└──────────────────────────────────────────────────┘
```

The overlay still draws over the panel's rect `112,82 300×190` with no backdrop
of its own: sidebar, owned row and deck stay visible. The surface is inset 2 px
inside frame 32 (red ring visible), dark teal `#0E191A` with a 1 px pale edge.

### Geometry (screen coords, relative to the 300×190 overlay)

| Element | X | Y | W | H | Notes |
|---------|---|---|---|---|-------|
| Overlay 59 / panel ZSTACK | 112 | 82 | 300 | 190 | identical rect; `panel` matches overlay |
| Surface | 114 | 84 | 296 | 186 | inset 2 inside 32; rounded 3 |
| Header (`header`, UI_OBJECT) | 122 | 90 | 280 | 14 | panel-relative `10,8 280×14` |
| Header rule | 122 | 106 | 280 | 1 | panel y=24; 62% gold then dim fade |
| Ledger (`ledger`, UI_OBJECT) | 122 | 107 | 184 | 131 | panel-relative `10,25 184×131` |
| Medallion (`total`, UI_OBJECT) | 308 | 107 | 94 | 131 | panel-relative `196,25 94×131`; 2 px gap + 1 px divider at x=308 |
| Continue (`continue_button`, UI_BUTTON) | 184 | 240 | 156 | 24 | panel-relative `72,158 156×24`; centred on x=262 |

All children are absolute in the panel `UI_ZSTACK`; the entry slide-offset applies
to the whole subtree via `anim_off_y`, and the direct-draw functions add
`n->anim_off_y` themselves.

### Ledger rows (collected live each frame)

`cashout_collect_rows()` reads `g_game_state.cashout` + `setup.selected_back`:

| Order | Kind | Label | Visible when | Row |
|-------|------|-------|--------------|-----|
| 1 | BLIND | `Blind` | always | main 14 px, red bullet |
| 2 | HANDS | `Hands` | always | main 14 px, green bullet |
| 3 | DISCARDS | `Discards` | Green Deck only | main 14 px, cyan bullet |
| 4 | INTEREST | `Interest` | always | main 14 px, gold bullet |
| 5 | JOKERS | `Jokers` | `cash_out_jokers > 0` | main 14 px, purple bullet |
| 6 | ROCKET | `Rocket` | jokers shown and `> 0` | sub 9 px, amber bracket |
| 7 | GOLDEN | `Golden Joker` | jokers shown and `> 0` | sub 9 px |
| 8 | MOON | `To the Moon` | jokers shown and `> 0` | sub 9 px |
| 9 | SATELLITE | `Satellite` | jokers shown and `> 0` | sub 9 px |

Negative pre-stage sentinels (`-1`) display as `$0`. Main rows use
`FONT_ROLE_BODY` 0.95 (labels) / 1.0 (gold values); sub-rows use BODY 0.78 /
0.82. Dotted leaders are 1 px dots every 3 px. The list is vertically centred
in the 131 px body: full stack = 5×14 + 4×9 = 106 px; empty-joker stack = 42 px.
Max row height fits with 25 px to spare (the wireframe's fit check).

### Gold-coin medallion (`total`)

- 1 px amber divider at the column's left edge (x=308, 16% alpha).
- 48 px coin, centred on x≈355: bright rim `#FFE98A` (48), dark ring `#B87717`
  (45), gold face `#F0B334` (41), lighter centre `#FFDC63` (34), white shine
  ellipse; embossed `$` in `FONT_ROLE_LARGE` 1.05 (`#87520C` over a 1 px pale
  `#FFF6BC` highlight).
- Payout amount: `g_cashout_total_display` formatted `$%.0f` in
  `FONT_ROLE_LARGE` 0.95, bright gold `#FFE07A`.
- Caption `EARNED THIS ROUND` in `FONT_ROLE_TINY` 1.0, muted gold `#C9AA6B`.
- Block (48 + 3 + 15·0.95 + 2 + 6 ≈ 73 px) is vertically centred in the 131 px
  column. `total` carries `.ref_ptr=&g_cashout_total_display` / `UI_REF_FLOAT`
  for inspectability; the draw reads the tweened float directly.

### Header

- 4 px gold diamond at x=122, title `ROUND REWARDS` in BODY 0.85 gold `#FFD36B`.
- Right chip `SMALL BLIND` / `BIG BLIND` / `BOSS BLIND` (or `ROUND`) in TINY 1.0,
  muted `#B7C4C0` on translucent dark pill `#1E2D2E` (h 12, radius 6).
- Rule y=106: `62%` gold `#FFD36B` @ alpha 150, remaining `38%` alpha 38.

### Continue button

`UI_BUTTON` `156×24`, solid-rounded radius 3, gold fill `#EAB548`, dark label
`Continue` (BODY 0.9), emboss 1, 1.5 px drop shadow, 1 px border; focus ring is
the standard white hairline. Input stays passive (`game_input_update_cash_out`),
the coroutine owns the transition.

## 2. Build

- **Root:** `ui_zstack` with `ui_panel_build(SIDEBAR_PHASE_CASHOUT)` (sidebar,
  owned row, deck, frame 32, overlay 59), `ui_build_sidebar()`, then
  `ui_build_from_def(overlay, cashout_def, ...)`.
- **Defs:** `panel` (UI_ZSTACK), `header` (UI_OBJECT → `draw_cashout_header`),
  `ledger` (UI_OBJECT → `draw_cashout_list`), `total` (UI_OBJECT →
  `draw_cashout_medal`), `continue_button` (UI_BUTTON).
- `draw_cashout_surface()` is attached to `panel` after build and paints the
  1 px pale edge + dark teal surface inset 2 px.
- Tree sorted, focus list built (Continue is the only focusable), IDs published.
- Conditional row visibility is no longer stored on nodes; `cashout_collect_rows()`
  re-evaluates it every frame.

## 3. Input

Unchanged: cashout input is passive; the payout coroutine advances automatically
and the overlay is non-dismissible. Focus zone `INPUT_FOCUSED_ZONE_CASH_OUT_PANEL`
points at Continue.

## 4. Visual styling

| Property | Value |
|----------|-------|
| Background | Universal in-game green felt (`draw_stage_background`) |
| Surface | inset 2 px rounded dark teal `#0E191A` (alpha 250) with pale 1 px edge |
| Frame 32 | red ring + `#304050` frame remains visible around the overlay |
| Row text | BODY 0.95 labels cream `#FFF6E2`; values 1.0 gold `#FFD36B` |
| Sub-row text | BODY 0.78 / 0.82 amber `#FFC47A` / `#FFD08A` |
| Coin | layered solid circles + LARGE `$`; payout LARGE 0.95 `#FFE07A` |
| Button | `#EAB548` gold, dark `#281E08` label, 3 px radius, emboss |
| CRT/vignette | global in `draw_core.c`, not duplicated here |

All colours are `COLOR_CASHOUT_*` in `src/colors.h`.

## 5. Transitions

| From | To | Animation |
|------|----|-----------|
| In-Game (WON) | Cash Out | 20-frame ease-out slide-up inside 32 (`panel_overlay_entry_offset`); reduced motion parks settled |
| Cash Out | Shop | confirm → pane slide-off → shop init (#1676) |

Money count-up: pre-cashout wealth → post-cashout wealth over 0.3 s via the
shared sidebar money track; the medallion's `$` uses its own 0.3 s tween on
`g_cashout_total_display` (#1621), snapping to 0 when `cash_out_value == 0`.

## 6. State variables

`g_game_state.cashout.*` unchanged (`cash_out_blind/hands/discards/interest/
jokers/rocket/golden/moon/satellite/value/done`). Display-only float
`g_cashout_total_display`; entry frame `g_cashout_entry_frame`.

## 7. Agent notes

- **Files:** `src/ui/ui_cashout.c` (defs + direct draws), `src/colors.h`
  (`COLOR_CASHOUT_*`), `src/events_actions.c` (payout coroutine unaffected),
  `tests/unit/test_cashout_components.c` (geometry + ledger model tests).
- **Tests:** overlay rect, header/ledger/total/button geometry and non-overlap,
  full 9-row stack <= 131 px, Green/Red Deck row visibility, negative sentinel
  clamp, entry curve, sidebar composition.
- **Layout helper:** `cashout_collect_rows()` and `cashout_rows_height()` are
  pure-ish (read globals only) and included by the unit test via textual
  `#include "../../src/ui/ui_cashout.c"`.

## 8. Approved wireframe

`docs/design/wireframes/cashout-rewards.html` (v2) — typical and max-row states.

## 9. Interest & Economy Mechanics

### Interest Formula

Base formula: `interest = floor(wealth / 5)` capped at $5 per round.
- $1 interest earned for every $5 held at end of round
- Maximum base interest: $5 (requires $25+)

### Interest Cap Modifiers

| Voucher | Cap | Max wealth required |
|---------|-----|---------------------|
| None (base) | $5 | $25 |
| Seed Money | $10 | $50 |
| Seed Money + Money Tree | $20 | $100 |

### To The Moon Interaction

To The Moon joker: Extra $1 interest per $5 held (in addition to base).

| Setup | Per $5 interest | Max per round | Wealth needed |
|-------|----------------|---------------|---------------|
| Base | $1 | $5 | $25 |
| Base + To The Moon | $2 | $10 | $25 |
| Seed Money | $1 | $10 | $50 |
| Seed Money + To The Moon | $2 | $20 | $50 |
| Seed Money + Money Tree | $1 | $20 | $100 |
| Seed Money + Money Tree + To The Moon | $2 | $40 | $100 |

### Interest Disabling

Interest is completely disabled by:
- **Green Deck**: `Earn no Interest` deck modifier
- **The Omelette challenge**: All blinds give no reward money, extra hands no money, no interest
- **Mad World challenge**: Extra hands no money, no interest
- Any run with `modifiers.no_interest = true`

When interest is disabled, Seed Money, Money Tree, and To The Moon are useless (and banned in The Omelette).

### Interest Timing

- Interest is calculated at the END of the round, as part of cashout
- Interest uses wealth BEFORE economy jokers that trigger "at end of round" (Golden Joker, Rocket, Satellite)
- Interest DOES include:
  - Gold cards held in hand at end of round ($3 each)
  - Reserved Parking money (face cards held in hand)
  - Any other money earned DURING the round
- Economy jokers that fire after the round ends do NOT count towards interest for that round

### Source References

- Interest cap stored in: `g_game_state.economy.interest_cap` or similar
- Interest calculation: cashout stage in scoring coroutine
- Green Deck no-interest flag: `g_game_state.modifiers.no_interest`
- Interest field in cashout struct: `g_game_state.cashout.cash_out_interest`
- Wealth: `g_game_state.economy.wealth`

### See Also

- `vouchers.md` — Seed Money, Money Tree voucher details
- `stakes.md` — stake modifiers that interact with economy
- `decks.md` — Green Deck no-interest mechanic
- `shop-pricing.md` — shop economy system
