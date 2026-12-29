---
type: doc
status: proposed
area: project
tags: [owner-bugs, visual, golden]
---

# Owner bug reports — visual/layout fix plans (2026-12-29 sweep)

**Proposed** — per-report disposition for the visual items from the owner's 2026-12-29
bug-form submission (15 reports). Logic items were fixed separately (facedwon hint #15,
input press-edge #5, game-over Retry #2-part, RB challenges #6, title fit #7,
deck-view entry #14-part). This doc covers what remains and the exact gate each needs.
No pixel values are guessed here: every item names the file:line to change and the
golden/screenshot comparison that proves it.

## Not bugs in code (dispositions, no change proposed)

- **#4 Skip boss blind** — by design (#642): boss row omits Skip entirely
  (`src/screen/blinds.c:411`); DOWN-to-skip and TRIANGLE shortcut are boss-guarded
  (`src/input/input_game.c:370,400-405,440-446`); boss offers Reroll via Director's Cut
  instead. Matches Balatro. If the reporter was on Small/Big, check the `show_skip`
  setting (`blinds.c:765`, default true).
- **#10 Stickers in shop** — ability stickers (eternal/perishable/rental) are triple-gated
  by stake (`src/game_state.c:531-542` → `src/game_items.c:50-62`); the win sticker is
  gated by the "Display Stake Stickers" setting (default OFF, `src/game_state.c:34`) and,
  when on, shows the profile-wide highest-stake-won badge exactly as the reference does
  (`src/card_render.c:268-282`). If the setting is ON on the reporter's install, the
  observed sticker is that badge. Owner call: leave reference-faithful, or gate the win
  sticker to the current stake/deck (needs a `joker_win_sticker_cell` signature change +
  profile schema for deck dimension — not a small patch).

## Visual items — fix plan per report

### #1 PSP library icons/art
Code always packs an authored icon+PIC1 and the build refuses empty/non-PNG `ICON0`
(`Makefile:675`, `scripts/check-eboot-icon.py:130-136`). The original press-kit art was
deliberately replaced (#2634: game-derived, excluded #2609) and is opt-in via
`make PSP_EBOOT_ICON=assets/ICON0.PNG`. **Gate:** verify the deployed PBP with
`scripts/check-eboot-icon.py` — a blank icon means a stale PBP, not current code.
Restoring original art is a licensing decision for the owner, not a bug fix.

### #2 (remaining) Game-over summary design + music fade
Summary is 8 flat labels (`src/screen/endgame.c:83-144`) — blandness is a golden
judgement: capture game-over golden, iterate layout in `endgame.c` only.
Music: loss switches instantly to a different track at full volume
(`src/game_state.c:910,1190`; no fade-out exists in `src/audio.c`). **Gate:** add a
fade-out primitive in `audio.c` (gain ramp over N frames in `audio_update`), call it on
loss, verify by ear + `test_audio` gain assertions. Needs owner listen-check.

### #3 Pack-opening transition/colours/music
One fixed booster backdrop tune for every pack (`src/bg_tune.c:76-82`, applied :153);
booster screen is a generic overlay + drop-spring (`src/screen/booster.c:31,48-53`);
no booster music context (shop music continues, `src/game_state.c:919`); card size
49×66 at `BOOSTER_CARD_SCALE 1.43` (`src/draw_api.h:38-40`). **Plan:** per-pack-type
backdrop tint keyed by pack type in `bg_tune.c`; transition fade in `booster.c`;
**gate:** booster/booster_hand goldens (`make golden-fast`) diffed per pack type +
owner screenshot for sizing/focus-box complaints. Do not tune colours blind.

### #8 Blind chip quality
Chip cell is downscaled to ~16px at load (`src/draw_core.c:427-451`), then drawn
upscaled to 34px on blind cards (`src/screen/blinds.c:242,334-340`) and 24px as the
sidebar badge (`src/ui/sidebar.c:1158-1178`) — a 2×+ upscale, blur expected from the
pipeline. **Gate:** ingame/blinds golden at native res; if the badge is the offender,
raise the atlas pre-scale (`draw_core.c:427-451`) for the chip row or draw badge at
native cell size. Owner screenshot naming badge-vs-card-chip would settle attempts.

### #9 Sort-hand white-on-white
Caption is white (`src/screen/ingame.c:86`); its fill `COLOR_RAIL_SORT_FILL` is
RGBA(34,34,34,**34**) — alpha 0x22≈13% (`src/colors.h:221`), ringed by near-white
(`colors.h:222`). On light felt the white text sits on effectively nothing.
**Plan:** raise the fill alpha (and/or darken) in `colors.h:221`; **gate:** ingame
golden bottom-rail crop before/after (`make golden-fast` scoped to ingame).

### #11 Shop button colours
Deliberate design (#2748): Next Round hard-coded green (`src/screen/shop.c:1358`);
Reroll red at build (:1381) but recoloured per-frame green-when-affordable /
blue-grey `COLOR_REROLL_DIM` when not (:1569). Reporter's expected (next=red,
preroll=green) is a colour-swap decision in exactly those three lines.
**Gate:** shop golden screenshot for all three states (unfocused, reroll affordable,
unaffordable). Owner call on final colour assignment.

### #12 Run-info legibility
Rows are 12px at 0.50f type; CHIPS/MULT/PLAYED columns are 36/32/40px
(`src/screen/runinfo.c:83-97,108-147`); the scrollbar track is drawn at the panel's
right edge over the PLAYED column (`runinfo.c:244`), and its width constant is centred
independently of the 400px build panel (:26-28 vs :237-238).
**Plan:** inset scrollbar inside panel width (or move PLAYED column left), widen
columns at the expense of the hand-name flex column; **gate:** runinfo golden +
owner screenshot at native res. Host-side, `test_text_fit`-style advance assertions
can pin column widths once chosen.

### #13 Deck at bottom edge
By construction and asserted: `PANEL_DECK_CARD_Y = SCREEN_HEIGHT - CARD_HEIGHT` = 226
(`src/ui/panel_rects.h:167-168`), `_Static_assert(... == SCREEN_HEIGHT)` in
`src/ui/panel.c:55`. Meeting the expected margin = change the constant (e.g. −6px) and
the assert together, then re-check ingame layout goldens that pin the deck rect.
Small, safe, but purely a taste constant — owner picks the margin.

### #14 (remaining) Deck-view alignment/readability
Cards overlap (30px wide at ≤23px step, `src/deck_info_geometry.h:19-40`) and rows are
centred per-suit so axes differ by count (:48-54). Geometry is host-pinned by
`tests/unit/test_deck_info_geometry.c`. **Plan:** pick step/centering policy, update
geometry + its test together; **gate:** deck_info golden at native res + owner
screenshot. Entry navigation was fixed separately (LEFT/RIGHT enter card zone).

## Method note

For every visual item above the honest gate is the same: scoped golden capture
(`make golden-fast` / `make golden-update GOLDEN_UPDATE_ARGS='--screens "..."'` for the
named screens only), diff, owner screenshot for anything the golden can't judge
(music, feel, exact colour preference). No pixel values in this doc are guesses to
implement blind.
