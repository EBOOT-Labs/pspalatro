---
type: doc
status: done
area: project
tags: [chg, graphics, bind-cache, 92]
---

# CHG-92-graphics-bind-cache-harness

| Field | Value |
|-------|-------|
| Created | 2027-01-02 |
| Last updated | 2027-01-02 |
| Owner | build agent |

Issue: https://github.com/EBOOT-Labs/pspalatro/issues/92

## Context

PR #28 made `graphics_destroy_texture()` invalidate the texture bind cache, so
a slot that is destroyed and reloaded at the same index cannot be skipped by a
stale `graphics_set_texture()` cache hit (which would skip `sceGuTexImage` and
leave the GE sampling the freed pixels). The cache helpers were later
extracted to `src/graphics_bind_cache.inc` and pinned in isolation by
`tests/unit/test_bind_cache.c`, but no host harness proved the production
wiring: deleting the `bind_cache_invalidate_for()` call from
`graphics_destroy_texture()` in `src/graphics.c` left every suite green,
because no suite called the real destroy/set path. `src/graphics.c` had no
host suite at all — it was allowlisted as uncovered in the edit-gate path map
("PSP GE command layer; no host GPU path").

## Approach

- New suite `tests/unit/test_graphics_bind_cache.c` links the real
  `src/graphics.c` plus `src/texture_stats.c` (its host-linkable release
  path). The GE is stubbed and `sceGuTexImage` is the bind counter, asserted
  alongside `draw_work_add_bind` so the accounting call next to every real
  bind is pinned too.
- The scenario seeds a slot the way a loader leaves it, then walks: first
  bind (reaches the GE), repeat bind (cache hit, no rebind — this keeps the
  cache itself honest), destroy of another slot and of out-of-range handles
  (cache untouched), destroy of the bound slot + reload into the same index
  + same filter (must rebind — the #92 regression), filter change (rebinds),
  and a raw 4:4:4 bind (invalidates everything, so the next slot bind reaches
  the GE again).
- New stub headers in `tests/unit/stubs/` declare only what `graphics.c`
  uses. The GU header is force-included for this target only, because
  `types.h`'s `HOST_TEST` branch does not pull in `<pspgu.h>`; the stb stubs
  fail safe (NULL / no-op) because the loaders are dropped by `--gc-sections`
  and never called.
- `make path-map` regenerated so `src/graphics.c` maps to the new suite, and
  the now-stale allowlist entry and build-only prefix for `src/graphics.c`
  removed from `tests/gates/path-map.overlay.toml`. A destroy-path edit now
  selects this suite in `make edit-gate` instead of passing unjudged.
- No production logic changes. The only `src/graphics.c` edit is a comment
  naming the harness next to the bind-cache include it pins.

## Tasks

- [x] Add `tests/unit/test_graphics_bind_cache.c` linking real
      `src/graphics.c` + `src/texture_stats.c` with a counting
      `sceGuTexImage` stub; assert a re-bind after destroy+reload of the
      bound slot.
- [x] Add `tests/unit/stubs/pspgu.h`, `stb_image.h` and `stb_truetype.h`
      host stubs, following the existing `tests/unit/stubs/` precedent.
- [x] Wire `GBC_SRCS`/`GBC_TARGET` into `tests/unit/Makefile` (the suite is
      in `targets.mk` via `make targets`) and regenerate the path map.
- [x] Remove the stale `src/graphics.c` allowlist/prefix entries from
      `tests/gates/path-map.overlay.toml`.
- [x] Mark discovery-deferred-candidates §5 harness-landed so the finding is
      not re-hunted.

## Verification

- [x] `test_graphics_bind_cache` passes on the current tree (binds: first,
      destroy+reload, filter change, raw, post-raw), and `test_bind_cache`
      still passes.
- [x] Mutation check: with the `bind_cache_invalidate_for(texture)` call
      removed from `graphics_destroy_texture()`, the new suite fails
      (`destroy+reload of the bound slot rebinds` sees 1 bind, want 2);
      restored, it passes again.
- [x] `make edit-gate EDIT_GATE_ARGS="--base HEAD --budget 540"` passes.
- [x] No visual/UI change; PPSSPP behaviour is untouched.

## Context sync

- [x] No — no key file, workflow command or architecture change. The suite is
      discovered by the existing host gate (`make -C tests/unit test` /
      `make edit-gate` via the regenerated path map), and §5 of
      `docs/plans/discovery-deferred-candidates.md` records the harness.

## Notes

Linking the whole TU was the point of the exercise, and the price was smaller
than expected: with `-ffunction-sections`/`--gc-sections` only the
`graphics_set_texture` / `graphics_destroy_texture` / `graphics_flush_quads`
sections survive, so the stub surface is the GU entry points those call plus
fail-safe stb bodies for whatever the linker keeps. Two host-only warnings
from 32-bit PSP idioms (the EDRAM pointer cast in the `-2` bind branch, and a
`< TTF_MAX_CP` test on a byte-sized codepoint in `graphics_text.inc`) are
suppressed for this target only, with the reason on the Makefile line. The
new `stb_truetype.h` stub basename also collides with the PSP-SDK header
cited by line number in `docs/research/small-text-rendering.md`; those three
citations now use the `<local>/pspdev/...` form the same document already
uses for that header, so the docs gate resolves them to the SDK copy they
mean.

## See Also

- [[docs/README|Documentation Map]]
- [[HOME|Back to Home]]
