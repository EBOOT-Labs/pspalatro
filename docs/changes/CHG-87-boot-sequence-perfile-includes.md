---
type: doc
status: done
area: project
tags: [template]
---

# CHG-87-boot-sequence-perfile-includes

| Field | Value |
|-------|-------|
| Created | 2027-01-02 |
| Last updated | 2027-01-02 |
| Owner | build agent |

## Context

`src/boot_sequence.c` had no includes of its own: it was written for the unity
build, where `src/main.c` includes it after `graphics.c` and every symbol it
uses is already declared. The per-file dev build (`DEV_PERFILE_TU`, driven by
`make dev` and therefore by `make edit-gate`) compiles it as its own
translation unit, so the standalone compile failed with unknown types
(`uint8_t`), undeclared identifiers (`MAX_TEXTURES`, `g_textures`,
`COLOR_WHITE`, `GU_PSM_T8`, `SCREEN_WIDTH`) and implicit-function declarations
(`graphics_end_draw`, `graphics_destroy_texture`, `texture_stats_slot_add`,
`hal_rtc_*`, `hal_kernel_*`). That blocked the edit gate for every code change.

## Approach

Add the minimal includes the file actually uses to the top of
`src/boot_sequence.c`, following the pattern of the other unity-included,
per-file-compiled sources (`src/graphics.c`, `src/texture_stats.c`):

- `global.h` — graphics API, texture registry (`externs.h`), colours, types
- `texture_stats.h` — `texture_stats_slot_add`
- `hal/hal_rtc.h` — `hal_rtc_get_tick`, `hal_rtc_get_tick_resolution`
- `hal/hal_kernel.h` — `hal_kernel_dcache_writeback_invalidate_all`,
  `hal_kernel_delay_thread`
- `<stdlib.h>` / `<string.h>` — `calloc`/`free`/`memalign` and
  `memset`/`strlen`/`strchr`, declared directly rather than reached
  transitively

`debug_log.h` was considered from the issue's candidate list and left out:
the file calls no `debug_log_*` or `DEBUG_*` symbol, and the standalone
compile passes without it. Every added header is pragma-once or
include-guarded, so the unity build (which includes this file after
`graphics.c`) sees repeats as no-ops. No Makefile change, no behaviour change:
the diff is includes and the comment above them.

## Tasks

- [x] Reproduce the standalone per-file compile failure on the base tree
- [x] Add the self-contained includes to `src/boot_sequence.c`
- [x] Verify the per-file compile has no implicit declarations (strict flags)
- [x] Verify the unity translation unit still compiles (`src/main.o`)
- [x] Run `make edit-gate EDIT_GATE_ARGS="--base HEAD --budget 540"`

## Verification

- [x] Per-file: `make build/dev/src/boot_sequence.o` compiles under
      `DEV_PERFILE_TU`; a stricter recompile with `-Wall -Wextra
      -Werror=implicit-function-declaration -Werror=implicit-int
      -Werror=int-conversion` is warning-free, and `psp-nm -u` on the object
      lists only symbols declared in the included headers
- [x] Unity: `make src/main.o` builds the unity TU including the edited file
- [x] `make edit-gate EDIT_GATE_ARGS="--base HEAD --budget 540"` passes
      (per-file `make dev` link ok; `src/boot_sequence.c` is allowlisted in
      the path map as PSP boot/preview code with no host suite)
- [x] No visual/UI change to verify — includes and comments only, no
      runtime behaviour change

## Context sync

- [x] No — change is internal, no context update needed
- [ ] Yes — updated:
  - [ ] `docs/project/CONTEXT.md` (if key files or constraints changed)
  - [ ] `docs/project/REFERENCES.md` (if skills or docs added/removed)
  - [ ] `docs/project/WORKFLOWS.md` (if build/test/deploy commands changed)
  - [ ] `docs/ARCHITECTURE.md` (if layer structure changed)
  - [ ] Ran `bash scripts/check-context.sh` — passed

## Notes

The file stays unity-included from `src/main.c`; making it self-contained
does not move it out of the unity TU, it only stops the per-file build from
depending on include order inside that TU.

## See Also

- [[docs/README|Documentation Map]]
- [[HOME|Back to Home]]
