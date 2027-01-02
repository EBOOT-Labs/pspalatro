---
type: doc
status: done
area: project
tags: [chg, sidebar, assets, 64]
---

# CHG-64-sidebar-slice-c-retirement

<!-- The id above is the issue this branch serves — scaffolded by
     scripts/workflow/chg-new.sh, never typed by hand. Never take the next number
     from INDEX.md: a local max+1 cannot see a sibling branch. -->

| Field | Value |
|-------|-------|
| Created | 2027-01-02 |
| Last updated | 2027-01-02 |
| Owner | build agent |

Issue: https://github.com/EBOOT-Labs/pspalatro/issues/64

## Context

#64 is the public refile of private #2737: rebuild the in-game sidebar from the
§6.2 bands + component library. Slice A (delete the baked fallback before the
hardware look), the §6.2 band/element tree, container sizing, and the
palette-owner ruling (`src/colors.h` D1/G1, #84) already landed. What remained
was Slice B's hardware look and Slice C's asset retirement.

On the tree this branch started from, Slice C was fully unexecuted: 14 baked
sidebar PNGs still shipped in `assets/generated/ui/sidebar/`, still had
manifest carray entries, still had a generator group in
`tools/generate_ui_assets.py`, and the whole `g_shop_tex[]` array (16 slots)
was still loaded on every chrome draw although `sidebar_paint_art()` passes a
NULL texture table — only slot 0 (`ShopSignAnimation`, the animated shop sign)
is ever drawn. `TEX_GEN_SIDEBAR` was still enumed, loaded, and hot-reloaded in
`draw_core.c` for an art nothing reads. `tests/unit/test_sidebar_bake.c` still
guarded the retired carray, and the host `tex_geometry.h` rule still baked it
via `--only sidebar_bg`. Two residual geometry spots also carried absolute
screen literals: the boss-debuff shift in `ui_update_sidebar_data()` and (by
inset only) the blind-select prompt rows.

## Approach

- **Slice C (executed in full, the prep doc's wide scope):** delete the 14
  sidebar PNGs (directory gone), their manifest entries, the generator's
  sidebar group + `SIDEBAR_*`/`CHIPS_PILL`/`MULT_PILL` constants, the
  `TEX_GEN_SIDEBAR` enum/load/reload, the `SIDEBAR_TEX_*` slots 1–15, and
  `g_sidebar_bg[]` (row 0's `TEX_GEOM_SIDEBAR_BG_*` use and every texture
  index/UV with it). `draw_sidebar_widget_overlays()` is now procedural-only:
  a rounded fill per spacer node in its `src/colors.h` colour, exactly the
  fallback the NULL table already reached. Slot 0 (`SIDEBAR_TEX_SHOP_SIGN`)
  and the animated sign are retained unchanged.
- **`shop_info_118x100` retired with the array:** its only loader was
  `g_shop_tex_names[2]`, so unwiring the array left it unreachable under
  `tools/check_asset_reachability.py`. Its PNG, manifest entry and generator
  function go with the sidebar slots — it was a sidebar-variant texture
  (`SIDEBAR_TEX_SHOP_INFO`), drawn nowhere since Slice A.
- **Host geometry reworked, not deleted:** the `tex_geometry.h` rule now runs
  `--headers-only` with no `--only` bake and no PNG prerequisite (manifest
  sizes only), so the nine sidebar suites' clean-tree edges and the CI
  `tex-manifest` target survive. `test_sidebar_bake` is deleted and unwired
  (`SB_*` block, build rule, `targets.mk` regenerated, no-art suite list,
  clean-tree control updated).
- **Residual geometry band-derived:** the boss-debuff shift now states its
  positions as band-3 insets (`SIDEBAR_BOSS_*_INSET_Y`) against
  `sidebar_band_rect()`, with the non-boss position read back from
  `s_sidebar_elements[]` — pixel-identical (45/34 panel, 47 icon/badge,
  48/55/68 column), verified by the existing boss cases. The blind-select
  prompt rows keep their band-relative insets, now documented as phase
  offsets rather than absolute rects.
- **Docs synced to the one palette owner:** `sidebar.md` (§4, §8,
  Appendices A–B), `component-library.md`, `shop.md`, `texture-mapping.md`,
  `ARCHITECTURE.md`, `PALETTE-TRACEABILITY.md`, `ASSETS.md` (the sidebar_bg
  superseded-SVG exception is now empty — its svg-out PNG remains a design
  artefact with a committed output), `WORKFLOWS.md` and
  `RUNTIME_PNG_RELOAD.md` (3 runtime_png entries remain) no longer present
  the baked assets or the §6.3 generator palette as pending/live.
- **Slice B:** the palette half of Slice B already landed in #84
  (`src/colors.h` named single owner in both design docs); this change
  removes the last competing live-looking claim (the generator + assets) and
  touches no runtime colour value. The hardware/PPSSPP look sign-off itself
  is owner-reserved and was not run here — see Verification. No pixel-affecting
  change is made beyond deleting draws that were already unreachable (the
  baked quad died in Slice A; the procedural fills are byte-identical).

## Tasks

- [x] Delete the 14 baked sidebar PNGs and `shop_info_118x100.png`; remove all 15 manifest entries.
- [x] Remove the generator sidebar group, `gen_shop_info`, and the dead `SIDEBAR_*` palette constants.
- [x] Remove `TEX_GEN_SIDEBAR` (enum, load, hot-reload) and `SIDEBAR_TEX_*` slots 1–15; keep the shop-sign slot; shrink `g_shop_tex_names[]` to the sign.
- [x] Replace `g_sidebar_bg[]` with the procedural overlay id list; `draw_sidebar_widget_overlays(panel)` fills only.
- [x] Band-derive the boss-debuff shift; document the blind-select prompt insets as band-relative.
- [x] Delete `test_sidebar_bake.c`; rework the host `tex_geometry.h` rule to headers-only without `--only`; regenerate `targets.mk`; drop stale `TEX_GEN_SIDEBAR` handles/comments in the five suites that set them.
- [x] Clean the asset/reachability/host-no-art checkers and stale comments (`sidebar_bg` grep clean in `src/`, `tests/unit/`, `scripts/`, `tools/`, `Makefile`).
- [x] Sync design/asset docs listed in Approach; no runtime colour values changed.

## Verification

- [x] All 9 `src/ui/sidebar.c`-linked suites pass individually: `test_sidebar`, `test_blinds_builder`, `test_blinds_draw`, `test_cashout_components`, `test_hand_sequence`, `test_ingame_screen`, `test_input_rail`, `test_shop_builder`, `test_shop_screen`.
- [x] `make edit-gate EDIT_GATE_ARGS="--base HEAD"` — verdict ok: PSP `dev` build green + 16 linked suites (54s of 60s budget). (The Fabro checkout has no `github/main` ref, hence `--base HEAD`, as in CHG-84.)
- [x] `make EBOOT.PBP` links and packs (10.7 MB; the staged `tex_manifest.c` has 18 carrays, no sidebar carray). Note: this environment lacks `rsvg-convert`, so the committed `svg-out` PNGs were touched (content unchanged) to skip their reconversion rule.
- [x] Asset gates with derived art provisioned: `make check-asset-pipeline` (agrees), `make check-asset-geometry` (26 entries), `make check-textures` (byte-identical, 18 carrays), `make check-reachability` (26/26 reachable) + its `--selftest`, `make check-ui-asset-drift` (5 PNGs by pixel).
- [x] `make -C tests/unit tex-manifest` generates headers-only output (0 carrays baked); `check-clean-tree-build` passes over the 9 sidebar suites; `check_test_targets.sh` OK (126 suites wired).
- [x] `make -C tests/unit run PUBLIC_CI=1` (full host run): every host suite passed; the check phase reported 3 failures — `check-suite-erosion` (this intentional deletion; passes with `PSP_LATRO_ALLOW_SUITE_REMOVAL=1` and is stated here per that guard's escape), `check-import-park` (`sqlite3` not installed here) and `check-golden-update-batch` (no PPSSPP runtime here). The last two are environment-missing tools, untouched by this change.
- [x] Grep for the retired identifiers (`TEX_GEN_SIDEBAR`, the bake suite, the baked PNG name) is clean in `src/ tests/unit/ scripts/ tools/ Makefile`; `bash scripts/check-chg-record.sh`, `python3 scripts/check-doc-index.py`, `make check-docs` pass; `make status` regenerated and `make status-check` is clean online.
- [ ] Slice B hardware/PPSSPP look signed off by the owner (in-game, blind select, shop, cashout) — **not run here**: this environment has no real PSP and `make golden-status` reports the baseline stale-anchored (265 behind `origin/main`), so no golden re-record was attempted. This change is pixel-neutral by construction (deleted code was unreachable since Slice A; boss-shift insets reproduce the old literals exactly), so handoff is with `--no-pixels` rationale until the owner confirms the look.
- [ ] `make check-host-tests-no-art` — **not run here**: `rsync` is not installed in this environment (the script refuses to judge without it). The manifest-only headers path it protects is the same one `tex-manifest`, the clean-tree control and edit-gate exercised above.

## Context sync

- [x] Yes — updated:
  - [x] `docs/design/specs/sidebar.md`, `docs/design/component-library.md`, `docs/design/specs/shop.md` (live palette/component path, baked art retired)
  - [x] `docs/texture-mapping.md`, `docs/ARCHITECTURE.md`, `docs/design/PALETTE-TRACEABILITY.md`, `docs/ASSETS.md` (asset inventory: baked sidebar entries gone, superseded-SVG list empty)
  - [x] `docs/project/WORKFLOWS.md`, `docs/project/RUNTIME_PNG_RELOAD.md` (3 runtime_png entries)
  - [x] `docs/README.md` frontmatter status markers unchanged (all edited docs stay `status: done`)

## Notes

- Scope choice recorded: the prep doc's wide scope (all 14 PNGs + full
  `g_shop_tex` unwiring) was taken over the `sidebar_bg`-only alternative,
  because the array is dead except the sign. `shop_info_118x100` (the 15th
  array entry, outside the sidebar directory) goes with it — see Approach.
- `sidebar.c` keeps `#include "generated/tex_geometry.h"`: the nine host
  suites' clean-tree edges (`tests/unit/check_clean_tree_build.py`) are built
  on the sidebar link sets including that generated header, and the header is
  still produced (now manifest-only) for both host and PSP bakes.
- The §6.3 sampled table in `sidebar.md` is retained as provenance for the
  non-sidebar `COLOR_PANEL_*` surfaces, explicitly not the live sidebar
  palette (#84) — unchanged here.
- `docs/plans/2737-slice-c-prep.md` is left as the historical prep record.

## See Also

- [[docs/design/specs/sidebar|Sidebar spec]]
- [[docs/design/component-library|Component Library]]
- [[docs/plans/2737-slice-c-prep|Slice C prep]]
- [[docs/README|Documentation Map]]
- [[HOME|Back to Home]]
