---
type: doc
status: done
area: project
tags: [template]
---

# CHG-87-boot-sequence-self-contained

| Field | Value |
|-------|-------|
| Created | 2027-01-02 |
| Last updated | 2027-01-02 |
| Owner | build agent |

## Context

`src/boot_sequence.c` is compiled as its own translation unit by the per-file
dev build (`DEV_PERFILE_TU`; `make dev` / `make edit-gate`), but it carried no
includes of its own — it was written for the unity build, where `src/main.c`
includes it after `graphics.c` and every declaration it uses is already
visible. Compiled standalone it failed with undeclared identifiers and implicit
function declarations (`graphics_end_draw`, `graphics_destroy_texture`,
`texture_stats_slot_add`, `hal_rtc_*`, `hal_kernel_*`, `MAX_TEXTURES`,
`g_textures`, `NULL`, …). Because `make edit-gate` builds the per-file dev
objects, this blocked the edit gate for every code change (see also the
note in CHG-80).

## Approach

Add the minimal includes the file actually uses to the top of
`src/boot_sequence.c`, following the pattern of the other per-file sources
(e.g. `src/texture_stats.c`, `src/graphics.c`):

- `global.h` — foundation types, `SCREEN_*`, the graphics and `game_boot_*`
  declarations (via `graphics_api.h`), `MAX_TEXTURES` / `g_textures` /
  `g_texture_count` (via `externs.h`), and the PSP/host libc headers.
- `texture_stats.h` — `texture_stats_slot_add`.
- `hal/hal_rtc.h` — `hal_rtc_get_tick` / `hal_rtc_get_tick_resolution`.
- `hal/hal_kernel.h` — `hal_kernel_dcache_writeback_invalidate_all`,
  `hal_kernel_delay_thread`.

`debug_log.h` (listed in #87 as a candidate) is deliberately not included:
the file references no debug-log symbol, which the per-file compile and the
resulting undefined-symbol list confirm. Every added header is guarded
(`#pragma once` / include guard), so the unity build — where `main.c` has
already included them — is unaffected. No Makefile change, no behaviour
change: the diff is includes and one explanatory comment.

## Tasks

- [x] Reproduce the per-file failure (`make build/dev/src/boot_sequence.o`)
- [x] Add the self-contained includes to `src/boot_sequence.c`
- [x] Verify the per-file compile has no implicit declarations (strict flags)
- [x] Verify the unity build still compiles (`src/main.o`) and the dev build links
- [x] Run `make edit-gate EDIT_GATE_ARGS="--base HEAD --budget 540"`

## Verification

- [x] Per-file compile clean, including with
      `-Wall -Wextra -Werror=implicit-function-declaration -Werror=implicit-int`
      under `-DDEV_PERFILE_TU`; undefined symbols are exactly the graphics,
      HAL, texture-stats and libc entry points declared by the new includes
- [x] `make -j8 dev` links (`build/dev/pspalatro_dev.elf`)
- [x] Unity TU compiles (`make src/main.o`)
- [x] `make edit-gate EDIT_GATE_ARGS="--base HEAD --budget 540"` passes
      (`src/boot_sequence.c` is allowlisted in
      `tests/gates/path-map.overlay.toml`, so the gate is build-only here)
- [x] No visual/UI or runtime change — includes/comments only

## Context sync

- [x] No — change is internal, no context update needed
- [ ] Yes — updated:
  - [ ] `docs/project/CONTEXT.md` (if key files or constraints changed)
  - [ ] `docs/project/REFERENCES.md` (if skills or docs added/removed)
  - [ ] `docs/project/WORKFLOWS.md` (if build/test/deploy commands changed)
  - [ ] `docs/ARCHITECTURE.md` (if layer structure changed)
  - [ ] Ran `bash scripts/check-context.sh` — passed

## Notes

Fresh checkouts need the gitignored game-derived art before any dev build:
`make worktree-assets` (derives from `/root/.balatro-ref/game.love` here)
provisioned it before the reproduction compile.

## See Also

- [[docs/README|Documentation Map]]
- [[HOME|Back to Home]]
