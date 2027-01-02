---
type: doc
status: proposed
area: project
tags: [ui, sidebar, cleanup, 2737]
---

# Plan: #2737 — remove the baked sidebar fallback (remaining slices)

**Proposed** — scoped slice breakdown from the 2026-12-28 autonomous pass. No code change is
landed by this plan: the one host-testable slice is sequenced behind a maintainer decision
(see below), and the look-dependent slices need hardware/PPSSPP.
**Issue:** https://github.com/scotthawes/PSP-latro/issues/2737 (private tracker; the public
mirror repo carries no issues)
**Spec:** `docs/design/specs/sidebar.md` §6.1–§6.3, §8 Agent notes

## What is already landed (do not redo)

- **Component path is the shipped draw** (PR #2742, `33259f03`): panel fill/frame from
  `colors.h`, the four §6.1 bands from `s_sidebar_bands[]` (`src/ui/sidebar.c:322-327`),
  elements via the 9-slice fallback with a 1 px frame (§6.3 colours). The baked PNGs are only
  reached under `SIDEBAR_BAKED=1` (`src/ui/sidebar.c:632`, branch at `:657-685`).
- **Container-sized layout** (PR #3020 / #3019): all 47 rows of `s_sidebar_elements[]` store
  band-local insets resolved against `sidebar_band_rect()` (`src/ui/sidebar.c:363-449`); no
  absolute screen coordinates remain.
- §6.2 structure is otherwise complete: blind container, score label/pill, bands 20/21 rows,
  shop preview — per the subagent audit of `sidebar.c` against `sidebar.md:320-337`.

## Remaining work, as ordered slices

### Slice A — delete the dead baked fallback (host-testable, pixel-neutral)

The component branch is already the default, so removing the `#else` baked branch changes no
drawn pixels. Scope:

- `src/ui/sidebar.c`: make the `#ifndef SIDEBAR_BAKED` branch unconditional; delete the
  `#else` branch (`:657-685`) and `g_sidebar_bg[]` (`:297-312`) if unused afterwards; check
  whether `ui_sidebar_art_quad()` (`:620`-ish) becomes dead and remove only if caller-free.
- `tests/unit/test_sidebar.c`: make the component-path assertions unconditional (drop the
  `#ifdef SIDEBAR_BAKED` halves at `:1649` and `:1869`).
- Verify on host: `test_sidebar` plus the suites `tests/gates/path-map.toml` links to
  `sidebar.c` (`test_ingame_screen`, `test_shop_builder`, `test_blinds_draw`,
  `test_blinds_builder`, `test_shop_screen`, `test_cashout_components`,
  `test_hand_sequence`, `test_input_rail`). Existing coverage: band table, element table,
  overflow, §6.3 accents, paint order, no-baked-quad assertion.
- Assumption kept: the shop sign's animated texture (`draw_sidebar_sign()`,
  `src/ui/sidebar.c:704-735`) stays — it is animated art, not chrome; deleting it is its own
  decision, not part of this slice.

### Slice B — hardware look (needs PSP/PPSSPP + golden re-record)

Validate/tune the component path's colours, radii and 1 px frames on real output:
rail/band fills (`src/ui/sidebar.c:641-655`), overlay node colours (`:1897-1918`). Any look
change re-records only the affected goldens (diff-scoped `make golden-update`; sidebar
appears in blinds/ingame/shop screens) — never a full sweep. The prototype that chose this
direction is on throwaway branch `prototype/sidebar-look`, not in main.

### Slice C — retire baked assets (needs PSP link check)

Once nothing loads them: remove `sidebar_bg.png` generation (`tools/generate_ui_assets.py`),
the `TEX_GEN_SIDEBAR` load (`src/draw_core.c:559`), the six element PNGs, and
`tests/unit/test_sidebar_bake.c` (deleted in #64 Slice C). Host suites link `draw_core.c` only partially, so this
slice needs a PSP build (`make edit-gate` in a PSPSDK environment) to prove the link.

## Exact decision / hardware needed per slice

- **Slice A — maintainer decision (the blocker for this pass):** the owner's #2737 comments
  sequence fallback deletion *after* the hardware look ("deleting the bake … once the
  hardware look confirms"; `SIDEBAR_BAKED=1` kept "as the A/B and rollback",
  `docs/design/specs/sidebar.md:429-437`). Deleting it now is pixel-neutral and host-verifiable,
  but it removes the rollback path before the look is confirmed. A one-line decision —
  "delete before hardware look" or "hardware look first" — unblocks it.
- **Slice B — hardware:** a real PSP (or PPSSPP with the golden harness) for the look
  comparison; the owner reserved this step ("Hardware look is yours").
- **Slice C — toolchain:** PSPSDK/psp-gcc for the link check; no hardware needed.

## Verification for the eventual slices

- Slice A: host suites above pass; `git diff` shows no pixel-affecting change (deleted code
  was unreachable in the default build).
- Slice B: diff-scoped golden re-record for the touched screens only; hardware/PPSSPP look
  signed off by the maintainer.
- Slice C: `make edit-gate` green in a PSPSDK environment; no remaining references to the
  retired assets (`grep` clean).
