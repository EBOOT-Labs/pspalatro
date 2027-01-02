---
type: doc
status: proposed
area: project
tags: [sidebar, assets, 2737]
---

# Prep: #2737 Slice C — retire baked sidebar assets (after Slice B look)

**Proposed** — preparation only, prepared 2026-12-29. Nothing is deleted by this doc:
Slice B (hardware look) remains the gate for actual retirement, per the owner ruling
sequence A → B → C. This records the exact file list, the verification sequence, and the
link-check evidence from a post-Slice-A tree.

## Scope finding (supersedes the plan's "six element PNGs")

Current tree has **14** committed sidebar PNGs, and all 13 element entries are equally dead
since Slice A: `sidebar_paint_art()` passes a NULL texture table, so the whole
`g_shop_tex[]` array is unused except index 0 (`ShopSignAnimation`, the shop sign — stays).
Retiring only `sidebar_bg` would leave the dead array wired; full Slice C scope is all 14
plus unwiring `g_shop_tex_names`/`SIDEBAR_TEX_*` (sign slot kept). If the owner wants only
`sidebar_bg` retired, the shop-tex unwiring drops out and `TEX_GEOM_SIDEBAR_BG_*` stays —
that is the one scope decision Slice C needs, alongside Slice B's look verdict.

## File list (verified on current main)

**Assets & manifest**
- `assets/generated/ui/sidebar/` (deleted in #64 Slice C): `sidebar_bg.png` + 13 elements (`sidebar_score_panel_127x20`,
  `score_value_box_62x17`, `sidebar_chips_mult_127x35`, `block_chips_52x31`, `block_mult_52x31`,
  `separator_x_16x16`, `btn_run_info_36x43`, `btn_options_36x43`, `tile_hands_42x28`,
  `tile_discards_42x28`, `tile_ante_42x28`, `tile_round_42x28`, `tile_wallet_85x28`)
- `assets/manifest.json` (the 14 sidebar entries, now removed): 14 matching carray entries
- `tools/generate_ui_assets.py`: `gen_sidebar_bg` (:233) + 8 element generators
  (:269-388), wired in `GROUPS['sidebar']` (:458) and `GROUPS['all']` (:465) —
  removing the group changes `--list-outputs` consumed by `Makefile:65`

**Code**
- `src/draw_core.c:556-559` load + `:1288` reload of `sidebar_bg` via `TEX_GEN_SIDEBAR`
- `src/graphics_api.h:234` `TEX_GEN_SIDEBAR` enum (removal shifts later values — all uses
  symbolic, verify at execution)
- `src/ui/sidebar.c:300` `g_sidebar_bg[0]` geometry via `TEX_GEOM_SIDEBAR_BG_W/H`
  (generated; vanishes with the manifest entry — row must go or repoint in same commit)
- `src/draw_gameplay.c:569-578` `g_shop_tex_names[]` order = `SIDEBAR_TEX_*` (`src/ui/sidebar.h:9-26`)
- Tests setting `g_tex_handles[TEX_GEN_SIDEBAR] = 7`: `test_sidebar.c`, `test_shop_builder.c:263`,
  `test_blinds_builder.c:407`, `test_ingame_screen.c:765`, `test_cashout_components.c:209`

**Tests & scripts**
- `tests/unit/test_sidebar_bake.c` (whole file, deleted in #64 Slice C) + unwiring: `tests/unit/Makefile`
  `SB_SRCS/SB_TARGET` (:315), build rule + `tex_sidebar_bg.c` prereq (:1172),
  `--only sidebar_bg` header rules (:1184-1192, incl. `tex_geometry.h` generation other
  suites ride on — rework, don't just delete)
- `scripts/check-host-tests-no-art.sh:124`, `tests/unit/check_clean_tree_build.py:92,166`,
  `tests/unit/check_test_targets.sh:23` (comment), `scripts/check-asset-pipeline.py:70-73`
  (`SUPERSEDED_SVGS["sidebar_bg"]` exception), `tools/check_asset_reachability.py:248,254`
  (hard-coded `TEX_GEN_SIDEBAR` fixture), `tests/unit/check_asset_pipeline_manifest_hint.py:54`,
  `docs/ASSETS.md:301-303`, `tools/build_textures.py:554,562` (docstring)

## Verification sequence (at execution time, after Slice B)

```sh
export PSPDEV=$PWD/pspdev
export PATH="$PSPDEV/bin:$PWD/build/host-venv/bin:$PATH"
scripts/check-toolchain-env.sh            # expect status ok
bash scripts/check-python-env.sh          # expect OK (3.11+, Pillow)
grep -rn "TEX_GEN_SIDEBAR\|test_sidebar_bake\|sidebar_bg" src tests/unit scripts tools Makefile \
  --exclude-dir=archive                   # expect: no hits outside docs/changes|archive|audit
make check-asset-pipeline && make check-asset-geometry && make check-reachability
make check-textures && make check-ui-asset-drift
make verify-assets                        # provision derived art first if absent
make check-host-tests-no-art
make -C tests/unit run                    # incl. sidebar link set
make edit-gate                            # PSP link via make dev + linked suites (exit 3 = gap)
make EBOOT.PBP                            # pack links without tex_sidebar_bg.c
```

## Link-check evidence (post-Slice-A tree, this environment)

Attempted 2026-12-29 in this worktree (`pspdev/` psp-gcc 15.2.0, toolchain script
`status:ok`, python-env OK): `make dev` fails at `Makefile:280` —
`assets/originals/atlases/Jokers_0_3.png` (game-derived — absent here; the guard refuses
it in this tree, `make assets-from-game` writes it locally) cannot be derived because no
licensed `game.love` exists here (the error itself prints the remedy: `make assets-from-game` with
the archive in place, or `make worktree-assets` from a primary checkout that has them —
neither exists in this environment). So a full PSP link proof is owner-machine work:
provision derived assets first, then the sequence above. Per-file psp-gcc compiles of the
touched TUs pass and are the ceiling here.
