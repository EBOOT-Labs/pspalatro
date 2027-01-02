---
type: doc
status: done
area: project
tags: [sidebar]
---

# Sidebar — Run Status Panel (all game phases)

**Wireframe:** [sidebar.html](../wireframes/sidebar.html) — the agreed layout, numbered container by container (100 × 272, bands 77 / 20 / 58 / 92).

**Current** — Sidebar — Run Status Panel (all game phases).
**Purpose:** Shared left sidebar displayed during blind select, in-game, and shop phases.
**Source:** Balatro JSON `left_sidebar_dashboard`
**Build approach:** `manual_tree` (ui/sidebar.c)
**Dimensions:** 100px × 272px (leftmost portion of 480×272 screen; 4px inset, so its
footprint ends at x=104 and the play area starts there)

> **Current design (D1/G1, #2813/#84) — single palette owner: `src/colors.h`.** The
> rail and its containers are painted by the component path (`sidebar_paint_art()` in
> `src/ui/sidebar.c`) from the runtime D1/G1 `COLOR_SIDEBAR_*` constants in
> `src/colors.h` — the only live sidebar palette: `COLOR_SIDEBAR_FILL` `#313A3D` rail,
> `COLOR_SIDEBAR_BAND_BG` `#272F32` bands, `COLOR_SIDEBAR_FIELD` `#4A565A` fields,
> `COLOR_SIDEBAR_TILE` `#1F2527` tiles, `COLOR_SIDEBAR_FRAME` `#BFC7D5` fallback rail
> rule, and the reference's red/orange buttons (`COLOR_BUTTON_RED` / `COLOR_BUTTON_ORANGE`
> in `src/colors.h`). The blind container follows `create_UIBox_HUD_blind`: a centred
> name button, then a body with the blind icon beside a text panel ("Score at least",
> target, reward); boss debuff lines sit above them. Its fill follows
> `get_blind_main_colour` — Small = blue ×0.6, Big = orange ×0.6, a boss = its
> `boss_colour` — in three darkening steps. Chips and mult are solid blue/red blocks
> (`COLOR_SIDEBAR_CHIPS_TEXT` / `COLOR_SIDEBAR_MULT_TEXT`). See
> `docs/changes/CHG-2813-sidebar-rail-d1.md`; the §6 geometry is otherwise unchanged.
> **§4 below is the authoritative live-palette table.**

> **Which art is on screen, and which colours are current (#84; supersedes the #1917
> review note).** There is one live pipeline, and it is not the baked generator:
>
> - **Live** — the component path: `sidebar_paint_art()` paints the panel, §6.1 bands
>   and elements procedurally from `src/colors.h` (rects resolved by
>   `sidebar_resolve_element()`), and text/pill accents are the named `COLOR_SIDEBAR_*`
>   constants. No baked PNG drives a live sidebar colour.
> - **Dead / historical** — `tools/generate_ui_assets.py` → `assets/generated/ui/sidebar/`
>   and its `SIDEBAR_*` constants (§6.3 teal), plus the `assets/generated/svg/sidebar_*.svg`
>   art. The `SIDEBAR_BAKED=1` fallback was deleted in #2737 Slice A; the remaining baked
>   assets are pending retirement in **#64 Slice C**. Editing the generator palette does
>   not recolour the shipped sidebar.
>
> **The hexes in sections 1–3 are historical/reference colours and no longer describe
> what ships. §4 (the `src/colors.h` owner) is authoritative.** Grepping a §§1–3
> surface hex finds only superseded reference/generator art. Live geometry is §6.1
> (100 px bands); §§1–3 keep only their zone/overlay history.

---

## 1. Layout

```
┌──────────────────────────────────────────────────┐
│╔═ SIDEBAR (126px) ═══════════════════════════════╗│
│║  Choose your        (phase-dependent header)    ║│  y=8-58   Zone 1
│║  next Blind / SHOP / Small Blind                ║│  (runtime text, no bg)
│║                                                  ║│
│║  ┌── Round score ─────────── ○ ──┐             ║│  y=80-98  Zone 2
│║  │  #1f3230 parent               │             ║│  score capsule: 80×12px
│║  │  ┌── capsule #1f3230 (80×12) ┐│             ║│  at x=42-122, y=83-95
│║  │  │  Round score    ○  0      ││             ║│
│║  │  └──────────────────────────┘│             ║│
│║  └──────────────────────────────┘             ║│
│║                                                  ║│
│║  ┌── ZONE 3: parent #121e1c (60px) ──────────┐  ║│  y=100-160 Zone 3
│║  │                                             │  ║│  capsules 30px at bottom
│║  │  ── 28px tray space above ──                │  ║│  (y=128-158, 2px margin)
│║  │                                             │  ║│
│║  │  ┌─ #1a2a28 (30px) ─┐ ┌10┐ ┌─ #231919 ─┐  │  ║│
│║  │  │  chips           │ │  │ │  mult     │  │  ║│
│║  │  └──────────────────┘ └──┘ └──────────┘  │  ║│
│║  └───────────────────────────────────────────┘  ║│
│║                                                  ║│
│║  ┌── ZONE 4: 2-column, 3-row (y=168-250) ────┐  ║│
│║  │ ┌Col1┐ ┌Col2───────────────────────────┐   │  ║│
│║  │ │ Run│ │ Hands tile #1a2a28            │   │  ║│  Row 1: y=168
│║  │ │Info│ │ Discards tile #1a2a28         │   │  ║│
│║  │ ├────┤ ├──────────────────────────────┤   │  ║│
│║  │ │Opts│ │ Wallet tile #1a2a28           │   │  ║│  Row 2: y=197
│║  │ ├────┤ ├──────────────────────────────┤   │  ║│
│║  │ │    │ │ Ante tile #1a2a28            │   │  ║│  Row 3: y=226
│║  │ │    │ │ Round tile #1a2a28           │   │  ║│
│║  │ └────┘ └──────────────────────────────┘   │  ║│
│║  └───────────────────────────────────────────┘  ║│
│╚══════════════════════════════════════════════════╝│
│                                                    │
│               PLAYFIELD (x=127-480)                 │
└──────────────────────────────────────────────────┘
```

> **Colours in this diagram are historical, not current (#84).** This is the legacy
> 126 px reference/overlay layout. The live sidebar is the 100 px component path in
> §6.1/§8, painted by `sidebar_paint_art()` from `src/colors.h` (§4 is the live
> palette table); no panel, pill or button in the shipped draw is a PNG from
> `tools/generate_ui_assets.py`. The single-tile texture description below belongs to
> that dead baked era (pending retirement, #64 Slice C).

---

## 2. Zones (exact coordinates)

> Legacy 126-wide overlay geometry, kept for zone-boundary history. Its surface
> hexes below are historical (see the banner above) — live colours are §4 and live
> band geometry is §6.1.

**Bounding box:** X: 0 to 126 | Y: 0 to 272 — sidebar is an isolated vertical column

| Zone | Name | X_min | Y_min | X_max | Y_max | W | H | Parent bg | Purpose |
|:----:|------|:----:|:----:|:----:|:----:|:--:|:--:|:---------:|---------|
| 1 | Primary Header Selection Panel | 4 | 8 | 122 | 58 | 118 | 50 | (transparent) | Phase layout prompt (blind select / in-game / shop) |
| 2 | Live Performance Scorebox | 4 | 80 | 120 | 98 | 116 | 18 | `#1f3230` | Score badge + 80×12 capsule at x=42-122; 2px right margin |
| 3 | Computational Multiplier Calculator | 4 | 100 | 122 | 160 | 118 | 60 | `#121e1c` | 30px capsules bottom-aligned (y=128-158), 10px pillar |
| 4 | Action & Telemetry Grid (merged) | 4 | 168 | 122 | 250 | 118 | 82 | — | 2-column, 3-row (see below) |

### Zone 1 — Primary Header Selection Panel (y=8-58)
- **Parent box:** `widget_container_header_panel` — transparent, no borders, 118×50
- **Layout:** Vertical stack, children centred at X=63 (sidebar midpoint)
- **Child 1 — `txt_box_line1`:** y=12-24 — static text "Choose your" (or phase variant)
- **Child 2 — `txt_box_line2`:** y=26-38 — dynamic phrase "next Blind" (or phase variant)
- **Text styling:** Centre-aligned, font 11px (`text_size=0.7f` on BODY), `#FFFFFF`, double-draw shadow at [+1,+1]
- **Shadow:** Second pass renders text in `#111111` at X+1,Y+1 before the crisp white text
- **Varies by phase:** Blind select = "Choose your / next Blind"; In-game = blind name + score; Shop = "SHOP" marquee

### Zone 2 — Live Performance Scorebox (y=80-98)
- **Parent box:** `widget_container_score_badge` — 116×18 at x=4 (right edge 120, 2px sidebar
  margin), bg `#1f3230` (`MID_TEAL`, the generated
  `score_value_box_62x17.png` overlay), border `#374e4c` (`LIGHT_TEAL`), `rx=3`
- **Layout:** Split horizontal row — left label, right data
- **Left panel — `box_score_label`:** x=8-60, y=84-94 — static "Round score" in `#A0A0A0`, font 7, left-aligned
- **Right panel — `box_score_telemetry`:** x=80-118, y=84-94 — horizontal row, right-to-left ordering
  - **Icon asset:** x=88-96, y=84-92 — 8×8: the run's **stake** sprite (chips atlas, `CHG-1642`), white (no tint)
  - **Dynamic value:** x=96-120, y=83-95 — active score "0" in `#FFFFFF`, font 10 bold, right-aligned (`CHG-1636` widened this from x=100-118 to a 24px box so a ≥4-digit score fits)
  - **Growth:** As score increases (0→15,400), number expands leftward toward chip icon

### Zone 3 — Computational Multiplier Calculator (y=100-160)
- **Parent tray:** `#121e1c` — the sidebar background itself; no separate tray fill is drawn
- **Capsules:** 30px tall, bottom-aligned with 2px margin (y=128-158)
- **Left capsule:** chips — fill `#1a2a28` (`DARK_TEAL`), border `#374e4c`, at x=8-58, w=50
  (reference `#0066ee`, not shipped)
- **Center pillar:** 10px at x=58-68, parent bg exposed, plus the teal `X` separator glyph
- **Right capsule:** mult — fill `#231919`, border `#643c3c`, at x=68-118, w=50
  (reference `#ef233c`, not shipped)

### Zone 4 — Action & Telemetry Grid (merged, y=168-250)
**2-column, 3-row layout.** Every small box is the same generated tile texture (fill `#1a2a28`,
border `#374e4c`, 2px top accent `#2a6c60`) — the reference's darker-parent/lighter-inner pair is
one fill here.

#### Column 1 (x=4-40, w=36)
- **Row 1:** Run Info — tile, 38px tall (y=168-206) (reference `#ef233c`, not shipped)
- **Row 2:** Options — the *same* tile texture as Run Info, 38px tall (y=210-248)
  (reference `#F08A00`, not shipped)

#### Column 2 (x=45-120, w=75 max; right edge 120 = 2px sidebar margin)
- **Row 1 (y=168-192):** Hands — one 36×24px tile; Discards — one 34×24px tile (x=86-120)
- **Row 2 (y=197-221):** Cash wallet — a 75×24px tile (x=45-120)
- **Row 3 (y=226-250):** Ante — one 36×24px tile; Round — one 34×24px tile (x=86-120)

---

## 3. Header variants (phase-dependent)

### Blind select header
```
┌─────────────────────────┐
│  Choose your            │  font 11, white
│  next Blind             │
└─────────────────────────┘
```

### In-game header (active blind summary)
```
┌─────────────────────────┐
│  Small Blind            │  #0055D4 blue bg, font 11 bold white
│  ┌───────────────────┐  │
│  │ 🟠 chip icon      │  │  #111111 bg
│  │ Score at least    │  │  font 6, #A0A0A0
│  │ ○ 300             │  │  font 11, #F24444 red bold
│  │ Reward: $$$       │  │  font 7, #F3C828 yellow
│  └───────────────────┘  │
└─────────────────────────┘
```

**Coordinates:**

| Element | X | Y | W | H | Notes |
|---------|---|---|---|---|-------|
| Blind badge bg | 4 | 66 | 122 | 88 | `#0055D4`, border_radius 3 |
| Blind name | 8 | 70 | 60 | 82 | font 11, bold, white |
| Objectives bg | 8 | 86 | 118 | 110 | `#111111`, border_radius 2 |
| Chip icon | 10 | 90 | 30 | 100 | `chip_small_blind_blue` |
| "Score at least" | 34 | 92 | 80 | 100 | font 6, `#A0A0A0` |
| Target score | 34 | 100 | 80 | 112 | font 11, `#F24444`, bold |
| Reward text | 10 | 115 | 80 | 122 | font 7, `#F3C828` |

> **#1666 / follow-up:** the block above is the reference's `create_UIBox_HUD_blind()`. Its coordinate
> table here cannot place a node — read as X/Y/W/H its rows contradict each other (the first row's 88
> is a height, the rows below it carry y-max values) and y=90 is inside zone 2's score capsule — so
> `CHG-1666` recorded it as unbuilt. The box is drawn now (`CHG-1670`), compressed, and the port's own
> rectangles are the ones to read:
>
> | Element | node (userdata) | X | Y | W | H | Notes |
> |---------|-----------------|---|---|---|---|-------|
> | Header box | 23 | 4 | 8 | 118 | 70 | `COLOR_SIDEBAR_OBJECTIVES_BOX` (`#111111`), rounded 4 |
> | Blind name | 3 | 6 | 10 | 114 | 14 | in-game row; blind select keeps x4/y12 (`"Choose your"`) |
> | Debuff line 1 | 27 | 6 | 26 | 114 | 8 | boss blinds only; row collapses otherwise |
> | Debuff line 2 | 28 | 6 | 34 | 114 | 8 | boss blinds only |
> | Blind chip badge | 24 | 8 | 42 | 34 | 34 | y 34 when there are no debuff lines (row centred) |
> | "Score at least" | 25 | 46 | 44 | 72 | 8 | y 36 without the debuff block |
> | Target score | 4 | 46 | 52 | 72 | 14 | in-game row, `#F24444`; y 44 without the block |
> | Reward line | 26 | 46 | 66 | 72 | 10 | `Reward: $N`, or `No Reward` under Red Stake+ |
>
> The badge is the blind's own `children.animatedSprite` — BlindChips.png cell
> `G.P_BLINDS[<blind>].pos` (`run.blind` here), untinted, at the blind-select card's 34px rather than
> the reference's 1.5 units: zone 1 is 50px and the box needs ~84px at that mapping, so the header
> grows into the empty band above zone 2 (y 78, the panel starts at y 80). The name row's coloured
> band is not drawn — the port has no per-blind colour table, and a band colour would be invented.
> Zone 2's x=88, y=84 8x8 glyph is the *stake* sprite, a different one (`CHG-1642`; moved from
> x=90 by `CHG-1775` to clear the value box). Records:
> `docs/changes/CHG-1666-sidebar-blind-badge-dead-path.md`,
> `docs/changes/CHG-1670-sidebar-hud-blind-box.md`.

### Shop header (marquee sign)
```
┌─────────────────────────┐
│  ┌───────────────────┐  │
│  │      SHOP         │  │  font 22 bold, #F3C828 gold
│  │   (bulb border)   │  │  bg #111111, border #D2232A red
│  └───────────────────┘  │
│   Improve your run!     │  font 9, #F3C828 gold
└─────────────────────────┘
```

**Coordinates:**

| Element | X | Y | W | H | Notes |
|---------|---|---|---|---|-------|
| Marquee sign bg | 4 | 15 | 118 | 54 | `#111111`, bulb border `#D2232A`; 5px top spacer above the info box |
| SHOP text | — | — | — | — | Centered in marquee, font 22 bold, `#F3C828` |
| Subtitle | — | — | — | — | Below marquee, font 9, `#F3C828` |

---

## 4. Colors

**Single owner: `src/colors.h`.** The only live sidebar palette is the runtime
D1/G1 `COLOR_SIDEBAR_*` constants in `src/colors.h` (#84). The component path —
`sidebar_paint_art()` painting the panel/bands and `draw_sidebar_widget_overlays()`
painting each element in its node colour (`src/ui/sidebar.c`) — reads every sidebar
surface and accent from those constants; no baked PNG or generator constant drives a
live sidebar colour. Every hex in the table below is read from `src/colors.h`.

| Role | Hex (live) | Source (`src/colors.h`) |
|------|:----------:|---------------------------|
| Rail / panel fill | `#313A3D` | `COLOR_SIDEBAR_FILL` — `sidebar_paint_art()` panel fill |
| Frame / rail rule | `#BFC7D5` | `COLOR_SIDEBAR_FRAME` — 1 px fallback rule in `sidebar_paint_art()`; the live border is blind-tinted via `s_rail_border` |
| Bands (blind body, score, hand; foot stays open) | `#272F32` | `COLOR_SIDEBAR_BAND_BG` — the §6.1 band containers |
| Info box / score pill ground | `#272F32` | `COLOR_SIDEBAR_BAND_BG` |
| Raised value fields (sprite row, blind text panel, inner fields 26–30) | `#4A565A` | `COLOR_SIDEBAR_FIELD` |
| Stat tiles (Hands, Discards, wallet, Ante, Round) | `#1F2527` | `COLOR_SIDEBAR_TILE` |
| Blind name strip | `#173A5E` | `COLOR_SIDEBAR_BLIND_TINT` — fallback; tinted by the blind at runtime |
| Objectives box | `#111111` | `COLOR_SIDEBAR_OBJECTIVES_BOX` |
| Chips pill / text | `#0099FF` | `COLOR_SIDEBAR_CHIPS_TEXT` — solid pill and value text |
| Mult pill / text | `#FF5555` | `COLOR_SIDEBAR_MULT_TEXT` — solid pill and value text |
| Run Info overlay | `#FE5F55` | `COLOR_BUTTON_RED` (in `src/colors.h`) |
| Options overlay | `#FDA200` | `COLOR_BUTTON_ORANGE` (in `src/colors.h`) |
| Money text; ante numerator | `#FFBB55` | `COLOR_SIDEBAR_MONEY_TEXT` — the ante numerator shares it |
| Label text | `#A0A0A0` | `COLOR_SIDEBAR_LABEL` |
| Target score | `#F24444` | `COLOR_SIDEBAR_TARGET_RED` |
| Shop sign gold | `#F3C828` | `COLOR_SIDEBAR_SIGN_GOLD` — marquee subtitle (§3) |
| Stake glyph | `#FFFFFF` | chips atlas cell, no tint (`CHG-1642`) — sprite, not a palette surface |

> **Dead generator palette — not live (#84, #64 Slice C).** `tools/generate_ui_assets.py`
> still carries the §6.3 teal art constants `SIDEBAR_FILL` `#2C3536`, `SIDEBAR_BAND`
> `#1A2123`, `SIDEBAR_FIELD` `#2B3635`, `SIDEBAR_PILL` `#2E3338`, `SIDEBAR_FRAME`
> `#3A4E51` (and the `CHIPS_PILL`/`MULT_PILL` accents). They bake the dead
> `assets/generated/ui/sidebar/` PNGs, whose single-tile-UV overlay draw belonged to
> the deleted baked era; the assets are pending retirement in #64 Slice C. Do not edit
> the generator to recolour the sidebar — edit `src/colors.h`. (History: #2736 moved
> the baked elements off the shop greys onto §6.3 values so the value fields kept
> contrast against the band in `4444`; that bake-era rationale no longer describes a
> live draw.) `test_sidebar.c` asserts the accents on the built nodes, not on the
> constants.

---

## 5. Input buttons

| Button | Input | Widget ID |
|--------|-------|-----------|
| Run Info | SELECT | `btn_run_info` |
| Options | START | `btn_options` |

---

## 6. Agreed design (21 Oct)

**Wireframe:** [sidebar.html](../wireframes/sidebar.html). Every number below is what that file draws.

### 6.1 Bands — fixed rects, every phase

| # | band | x | y | w | h |
|---|---|---|---|---|---|
| 1 | sidebar | 4 | 0 | 100 | 272 |
| 3 | blind body | 8 | 8 | 92 | 77 |
| 19 | score | 8 | 88 | 92 | 20 |
| 20 | hand | 8 | 111 | 92 | 58 |
| 21 | foot | 8 | 172 | 92 | 92 |

Inset 8 px top and bottom, 2 px horizontal for element width and 2 px for the tinted edges. Gaps are distributed by the sidebar, never by stretching a band.

**Gaps come from one scale — 8 / 4 / 2 / 1** — region, container, inner, hair. A 6 px gap in an
earlier draft of the blind panels was an artefact of hand-patching, not a decision; §7.1 uses 4.

**One exception, and it is arithmetic rather than a choice:** the four bands total 247 px inside
272 − 8 − 8 = 256, leaving **9 px over three gaps — 3 each**. That 3 is a remainder the sidebar
distributes, not a gap on the scale; anywhere a gap is *chosen* it is one of the four.

### 6.2 Containers and elements

| # | element | inside | note |
|---|---|---|---|
| 2 | blind name strip | 3 | tinted `#173A5E` |
| 23 | sprite row | 3 | tinted, holds 4 and 5 |
| 4 | blind badge | 23 | **atlas cell**, not a per-blind PNG |
| 5 | info box | 23 | score-at-least / value / reward |
| 6 | score labels | 19 | **text only**, no fill |
| 7 | score pill | 19 | stake dot + value |
| 24 | row 1 | 20 | element 8 |
| 25 | row 2 | 20 | elements 9, 22, 10 |
| 26–30 | value fields | tiles | 2 px inset in their parent |
| 11 | Run Info | 21 | two rows: "Run" over "Info" |
| 12 | Options | 21 | one row |
| 13–17 | tiles | 21 | header band + value field |

Bands **3, 19, 20, 21 never change size in any phase.** 3 is empty but reserved on blind select. In the shop, 20 holds the next-blind preview and 2 becomes the shop sign.

### 6.3 Palette — sampled, with RGBA4444

> **Live sidebar colours are not this sampled table (#84).** The only live sidebar
> palette owner is `src/colors.h` (D1/G1, §4): `COLOR_SIDEBAR_FILL` `#313A3D`,
> `COLOR_SIDEBAR_BAND_BG` `#272F32`, `COLOR_SIDEBAR_FIELD` `#4A565A`,
> `COLOR_SIDEBAR_TILE` `#1F2527`, `COLOR_SIDEBAR_FRAME` `#BFC7D5`. The table below is
> the 21 Oct sampled provenance: retained for the non-sidebar panel surfaces (play
> area, panel-32 frame, card face, booster, table, zone shadow — the `COLOR_PANEL_*`
> family, see `panel.md`) and as the history of the sidebar sampled values that
> D1/G1 superseded. Do not read its sidebar rows as current sidebar colours, and do
> not "correct" a `COLOR_PANEL_*` constant toward the sampled column — `src/colors.h`
> already records the quantised value the screen shows.

| surface | sampled | on PSP |
|---|---|---|
| play area | `#3A5B47` (58,91,71) | (48,80,64) |
| sidebar | `#2C3536` (44,53,54) | (32,48,48) |
| bands, tiles, info box | `#1A2123` (26,33,35) | (16,32,32) |
| value fields | `#2B3635` (43,54,53) | (32,48,48) |
| score pill | `#2E3338` (46,51,56) | (32,48,48) |
| panel frame (32) | `#3A4E51` (58,78,81) | (48,64,80) |
| card face (shop, joker) | `#424E54` (66,78,84) — `G.C.SET.Joker` | (64,64,80) |
| booster pack | `#646EB7` (100,110,183) — `G.C.BOOSTER` | (96,96,176) |
| table (play area) | `#374244` (55,66,68) — `G.C.BACKGROUND.C` | (48,64,64) |
| zone shadow | `#22222222` (34,34,34 at 13%) — `G.C.UI.TRANSPARENT_DARK` | alpha 2 of 15 |
| blind tint (2, 23, edges) | `#173A5E` | (16,48,80) |
| chips | `#0099FF` | (0,144,240) |
| mult | `#FF5555` | (240,80,80) |
| money / ante numerator | `#FFBB55` | (240,176,80) |
| Run Info | `#E95448` | (224,80,64) |
| Options | `#E19434` | (224,144,48) |

**For these sampled source values, the hardware collapsed three into one.** The
sampled sidebar, value-field and score-pill values all land on `(32,48,48)`; the
sampled bands, tiles and info box all land on `(16,32,32)` — so the sampled panel
had **two visible levels plus the accent colours**, whatever the source values said.
Recorded here so a later reader does not "correct" a panel constant toward a
screenshot the screen cannot produce. This collapse describes the sampled
provenance above only; the live D1/G1 sidebar constants are the separate `src/colors.h`
values in §4, and the sampled sidebar rows must not be revived as current colours.

---

## 7. Screen regions and phases (21 Oct)

Four regions never move. Everything else is contents or an overlay.

| region | x | y | w | h | notes |
|---|---|---|---|---|---|
| sidebar | 4 | 0 | 100 | 272 | bands swap occupants |
| **play area** | **104** | **0** | **376** | **272** | content starts where the panel ends: `CANVAS_X = SIDEBAR_X + SIDEBAR_W` |
| owned row — jokers · consumables | 108 | 4 | 368 | 70 | spans **over** the deck column |
| deck column | 420 | 82 | 56 | 190 | starts at the panel's top; a card placeholder at its foot |
| **panel 32** | **112** | **82** | **300** | **190** | 8 px clear left/top/right, **none below** |

The play area is **376 px**, not 358: narrowing the panel from 118 to 100 gives the
18 px to the playfield, so the canvas starts at 104 (where the panel ends) and ends at
480. `CANVAS_X` and `CANVAS_W` are derived from `SIDEBAR_X + SIDEBAR_W` and
`SCREEN_WIDTH`, not typed, so a future width change moves the content with the panel
instead of leaving a strip of empty felt between them. The deck column is anchored to
the canvas's right edge for the same reason; the hand spline ends at the deck column and
therefore takes the whole gain.

> **What the build found (21 Oct).** This specification said both *"the play area keeps
> 358 px"* and *"gains 18 from the 118-wide panel"*, and a build obeyed the first, so the
> narrowing changed nothing a player could see. The two cannot both hold: the panel's shrink
> either pays for content or becomes a gutter. It pays for content — `CANVAS_X = 104`,
> `CANVAS_W = 376` — and the sentence that said "keeps 358" is gone.

**The panel's rect is derived:** content area − owned row − deck column − gutters. It is not a chosen number, so a change to either neighbour resizes it rather than overlapping it.

**Numbers are assigned once in the approved drawings.** Every numbered element has a stable
number, a number is never reused, and the drawings read from the approved wireframes rather
than assigning their own. §6 and this section are the prose counterpart, not a second
assignment. No generated rect table is in the tree: the draft generator (#2532 / PR #2544)
was closed because it did not reproduce the approved drawings.

> **Not yet drawn:** the shop's own numbers, **32–52**, lost their only drawing when
> `shop-panel.html` was deleted, and `shop-overlay.html` carries no numbers. The shop's
> numbering exists in the deleted file's history and in this prose, not in a current
> drawing. 53–68 are drawn in `panel-by-phase.html`.

**32 owns the frame; 47 owns the contents.** 32 carries the red border — **three sides only, no bottom rule** — and the lighter frame colour. 47 is a separate container, spans 32's full width, meets its top edge, and is **as tall as its contents**, leaving frame visible beneath it.

### 7.1 The phases

| phase | 32 | 47 |
|---|---|---|
| Blind select | **invisible** | three blind panels, 1:1:1, 4 px gap |
| In game | **invisible** | table (53) + dock (54) — never both occupants of 54 at once |

> **What the build found.** "32 is invisible in game" and "the border takes the colour of
> the top slot's occupant" read as a contradiction until 54 was understood to take turns:
> the panel has no frame because the table and dock *are* its contents.
| Shop | visible | shop drawn **over** it |
| Cash-out | visible | payout breakdown + Continue, drawn **over** it |

**Empty is a state, not an absence.** A region with nothing to show keeps its rect and draws nothing — the panel stays put when a phase has no contents, and no band or region moves because a sibling is empty.

### 7.2 Colour rules

- **The border takes the colour of the top slot's occupant.** A blind tints it, the shop sign paints it red, an empty slot leaves it neutral and effectively invisible.
- **Container colour differences were mostly invisible on the PSP (sampled values).**
  The §6.3 sampled `#2C3536`, `#2B3635` and `#2E3338` all quantise to (32,48,48);
  `#1A2123` and `#192627` to (16,32,32) — the sampled panel had **two visible levels
  plus accents**. That is provenance for the panel constants in §6.3, not the live
  sidebar palette: live sidebar container colours are the D1/G1 `src/colors.h`
  constants in §4.

**Wireframes:** [sidebar.html](../wireframes/sidebar.html) · [sidebar-phases.html](../wireframes/sidebar-phases.html) · [panel-by-phase.html](../wireframes/panel-by-phase.html) · [shop-overlay.html](../wireframes/shop-overlay.html)

## 8. Agent notes

- **The component path is the shipped draw (#2737, #84).** The panel, its four §6.1 bands and every
  element are drawn at runtime — a rounded fill with a 1 px frame, each element a 9-slice surface
  in its node colour (the D1/G1 `COLOR_SIDEBAR_*` constants in `src/colors.h`, §4 — the only
  live sidebar palette owner). The baked `SIDEBAR_BAKED=1` fallback was deleted in Slice A
  (owner ruling 2026-12-29, before the hardware look); the baked texture/assets are dead and
  pending retirement in #64 Slice C.
- **Layout is container-sized (#2737, #3019):** every row in `s_sidebar_elements[]` stores an
  inset inside its §6.1 band, and the accessors resolve it against `sidebar_band_rect()` to the
  absolute rect in `Appendix A`. No row stores an absolute screen coordinate, so a band and its
  occupants move together, via `sidebar_resolve_element()`.
- The baked texture was shared across ALL phases (blind select, in-game, shop, cashout)
  while the fallback existed — dead history, pending #64 Slice C retirement.
- Zone 1 was empty in the baked texture (dead) — phase-specific text renders at runtime
  in the component path.
- Shop phase: draw_sidebar_sign() draws SHOP marquee ON TOP of the panel
- In-game phase: blind badge tree nodes render blind name + score
- Blind select phase: "Choose your" / "next Blind" tree nodes render header
- All game metrics update via `g_game_state` struct in `ui_update_sidebar_data()`
- Text uses BMFont with double-draw shadow (#111111 at [+1,+1]) for readability
- There is no `TEX_GEN_SIDEBAR` fallback: `sidebar_paint_art()` always paints the panel
  procedurally and calls `draw_sidebar_widget_overlays(panel, NULL, 0, true)` for the
  elements. The `TEX_GEN_SIDEBAR` handle may still load the dead baked art (`draw_core.c`)
  pending #64 Slice C; it does not drive the shipped sidebar.
- Recolour the live sidebar in `src/colors.h` (`COLOR_SIDEBAR_*`), never in
  `tools/generate_ui_assets.py`: its `SIDEBAR_*` generator constants are dead §6.3 teal
  (§4), and `make regen-ui-assets` rewrites only the dead baked PNGs. Editing an SVG
  under `assets/generated/svg/` likewise does **not** reach the sidebar — Appendix B.

## Appendix A — Runtime overlay coordinates (component path)

> Implementation detail of the build that exists today, kept because `ui_update_sidebar_data()`
> still writes these rects. **Design geometry is §6 and §7.**

The shipped sidebar is **not** a single baked 126×272 texture. It is painted by the
component path: `sidebar_paint_art()` draws the panel and §6.1 bands, and every
element rect below is resolved at runtime from its band-relative inset by
`sidebar_resolve_element()` against `sidebar_band_rect()` (#3019) — no row stores an
absolute screen coordinate. The table is kept as the resolved legacy-overlay
geometry (zone boundaries); where it and the code disagree, the code is the port
(see the note below). The baked 126×272 art (`TEX_GEN_SIDEBAR` / `sidebar_bg.png`,
Appendix B) is dead and pending retirement in #64 Slice C.

```
Zone 1 header:  x=4, y=8, w=118, h=50    → runtime "Choose your / next Blind" labels
Zone 2 score:   x=4, y=80, w=116, h=18   → "Round score" (x=6) + value "0"; right edge 120
Zone 3 chips:   x=4, y=102, w=118, h=14  → chips "0" (x=30, y=105)
Zone 3 mult:    x=66, y=102, w=56, h=14  → mult "0" (x=92, y=105)
Zone 3 pillar:  x=60, y=100, w=4, h=60   → "X" glyph at (x=62, y=115)

Zone 4 Run Info:  x=4, y=168, w=36, h=38  → "Run"/"Info" labels at x=8 (2px tile inset), y=181/195
Zone 4 Options:   x=4, y=210, w=36, h=38  → "Options" label at x=8 (2px tile inset), y=224
Zone 4 Hands:     x=47, y=170, w=32, h=20  → "4" value at y=175 (centred: (18-12)/2=3)
Zone 4 Discards:  x=88, y=170, w=32, h=20  → "4" value at y=175; tile w=34 (x=86-120)
Zone 4 Cash:      x=47, y=199, w=73, h=20  → "$10" value (inner container); tile w=75 (x=45-120)

Zone 5 Ante:  x=47, y=228, w=32, h=20  → "1/8" value
Zone 5 Round: x=88, y=228, w=32, h=20  → "0" value; tile w=34 (x=86-120)
```

> **Note (#1717):** this table is the reference's overlay set, kept for the zone boundaries. The
> rectangles the port writes each frame are in `ui_update_sidebar_data()` (`src/ui/sidebar.c`), and
> where the two disagree the code is the port — e.g. the chips/mult values are at x=23 and x=83,
> y=137 (centred in the pills at y=128-158), not at y=102.

## Appendix B — Baked vs runtime split (component path shipped; baked dead)

> Which layer draws what in the build that exists today. **Design is §6.** The baked
> layer below is dead history pending retirement in #64 Slice C (#84); it draws
> nothing live.

| Layer | Content | Source |
|-------|---------|--------|
| **Runtime — component path (live)** — `sidebar_paint_art()` | The sidebar panel fill, 1 px frame, §6.1 bands and every element surface, tinted from `src/colors.h` (§4) | `src/ui/sidebar.c` (`sidebar_paint_art()` → `draw_sidebar_widget_overlays(panel, NULL, 0, true)`, the procedural 9-slice fallback with no texture table); §6.3 teal generator constants are not read |
| **Dead baked** — full-sidebar quad (`TEX_GEN_SIDEBAR`, 126×272) | Formerly the sidebar background (fill, right edge, left gradient — no widgets, no text); now unused by the shipped draw, pending #64 Slice C retirement | `assets/generated/ui/sidebar/sidebar_bg.png`, written by `tools/generate_ui_assets.py` (`gen_sidebar_bg`, dead `SIDEBAR_*` constants); manifest role `carray`, `load_key` `sidebar_bg`; handle loaded in `src/draw_core.c` |
| **Dead baked** — widget overlay quads | Formerly score badge, chips/mult pills, `X` separator, stat/wallet tiles, Run Info/Options buttons as PNGs; now painted procedurally by the component path above | the sibling PNGs in `assets/generated/ui/sidebar/` (dead generator output, #64 Slice C) |
| **Runtime** (tree nodes via `ui_update_sidebar_data()`) | All text: header, score values, hand/discard counts, money, ante, round | `src/ui/sidebar.c` |
| **Runtime** (sign overlay via `draw_sidebar_sign()`) | SHOP marquee sign texture | `sidebar.c` |
| **Runtime** (stake glyph) | The run's stake sprite in the score capsule (zone 2), from the chips atlas | `src/ui/sidebar.c`, `TEX_CHIPS` (`CHG-1642`) |

`assets/generated/svg/sidebar_ingame.svg` (with `sidebar_bg.svg`, `sidebar_shop.svg`,
`sidebar_blind_select.svg`) is a design artefact: it is converted to `assets/generated/svg-out/*.png`
by the build, but no runtime path loads those PNGs — and neither does the generator's baked
output reach the live sidebar any more. The shipped sidebar is the `sidebar_paint_art()`
component path above.

## See Also
- [[docs/design/specs/_template|Spec Template]]
- [[docs/architecture/game-systems|Game Systems]]
- [[docs/feature-parity|Feature Parity]]

---

