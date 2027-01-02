---
type: doc
status: proposed
area: project
tags: [discovery, bug-hunt, deferred]
---

# Discovery sweep — deferred candidates (evidence recorded, fixes gated)

**Proposed** — findings from the 2026-12-29 discovery bug hunt that are real but not yet
fixed, each with the exact repro and gate that would convict it. Fixed in the same sweep
(PRs #17–#29): audio resample stride + NaN speed, sidebar NULL texture table, event
param/depth clamps, save-load clamps, font/texture handle guards, scaler 1px clamp,
bind-cache invalidation, archive fallback validity, path-map textual closure,
check-context `--fix` claim, dbg_mem realloc counts.

## 1. Suspend lock race (`src/callbacks.c:44-47` + `src/save.c:65-76`) — fixed by #88

**Fixed (#88, CHG-88):** the pending flag moved to `src/save.c` beside the guard
counter; `save_suspend_arm()` locks first and never reads guard state, and
`save_suspend_claim()` refuses while a write is in flight, so the drain can
neither consume a press nor unlock mid-write. Regression test:
`test_suspend_press_during_guard_survives` in `tests/unit/test_save_load.c`.
The original finding is kept below for the record.

`suspendCallback` (kernel thread) check-then-act is non-atomic: test
`!save_suspend_blocked() && !g_suspend_save_pending`, set pending, then
`hal_power_lock_suspend()`. The main thread can enter `save_guard_begin()` between the
test and the lock; the drain (`callbacks.c:59-61`) then clears pending and unlocks,
releasing the guard's only lock while a write is in flight (`scePowerLock` ref-counts
nothing itself, per `hal_power.c:33`). Second fire during drain has the symmetric hole.
`g_suspend_save_pending`/`g_save_io_in_flight` are plain shared ints across threads.

**Gate:** host unit test with counting `hal_power_lock/unlock_suspend` stubs, simulating
the interleave (guard-begin between callback test and lock); assert unlocks never exceed
outstanding guard locks. Fix shape: single lock owner (callback locks; guard only sets a
flag the drain honours), or a lock-ordered critical section in `save_guard_begin`.
Hardware-adjacent behaviour — confirm on PSP/PPSSPP after any fix.

## 2. Hand-scoring terminator equality (`src/events_score.c:852,861`)

`if (counter == hand.card_count)` then unguarded `hand.cards[counter]` at :861. The joker
loop at :871 correctly uses `>=`. Safe while `card_count` never shrinks during
`SCORE_HAND` and the counter steps by exactly 1 — no live shrink path was found in the
hunt, so this is asymmetry evidence, not a proven live bug.

**Gate:** host scoring test that decrements `hand.card_count` mid-phase (or a code-reading
proof no effect can) driving `SCORE_HAND` under ASan. If reachable, `==` → `>=` is the
one-character fix with the test as regression.

## 3. Deck-info index guards (`src/draw_deck_info.c:91-95,246-247,268-269`)

Per-suit bucket loop indexes `card_count[card->suit]` unchecked (the counting loop above
it is equality-based and safe), and `current_card_y` has no upper bound (`< 4`) before
indexing `in_current_deck[y][x]`. Both latent: suits are 0–3 by construction and input
clamps y to 0–3. No host suite links `draw_deck_info.c`, so there is currently no way to
exercise either path host-side.

**Gate:** link `draw_deck_info.c` into a host suite (quad-capture stubs, as in
`test_text_seam`), seed a card with `suit=7` / set `current_card_y=9`, run under ASan.
Fix if convicted: range-check suit before bucketing; bound y like x.

## 4. HAL callback re-registration (`src/hal/hal_power.c:52-57`, `src/hal/hal_kernel.c:41-45`)

Neither register function guards re-entry: a second call overwrites the global fn-pointer
and creates a second kernel callback (leaked first UID, both shims fire → duplicate
suspend callback). `hal_kernel_register_exit_callback` also lacked the `cbid >= 0` check
its power twin has. Latent: both are called exactly once at boot (`setup_callbacks`).

**Gate:** host test with counting `sceKernelCreateCallback`/`scePowerRegisterCallback`
stubs (pattern exists: PSP SDK headers via pspdev, or `tests/unit/stubs/` shims):
register twice, assert one live UID. Fix: early-return when already registered; add the
missing `cbid >= 0` check.

## 5. Graphics bind-cache stale texture (fixed by invalidation, harness landed #92)

`graphics_destroy_texture()` freeing a slot without invalidating
`g_current_set_texture` could leave the GE sampling freed pixels after a same-slot
reload (cache hit skips `sceGuTexImage`). PR #28 invalidates the cache on destroy.

**Harness proof (#92, CHG-92):** `tests/unit/test_graphics_bind_cache.c` links the real
`src/graphics.c` (with `src/texture_stats.c`) against host GE stubs
(`tests/unit/stubs/pspgu.h`, plus minimal `stb_image.h` / `stb_truetype.h` stubs) and
counts `sceGuTexImage` binds. It asserts a re-bind is issued after destroy+reload of the
currently bound slot at the same filter, that destroying another slot leaves the cache
alone, and that a raw bind invalidates everything. Removing the
`bind_cache_invalidate_for()` call from `graphics_destroy_texture()` makes the suite
fail; the cache helpers in isolation remain pinned by `tests/unit/test_bind_cache.c`
against `src/graphics_bind_cache.inc`. The edit gate maps `src/graphics.c` to this
suite (`make path-map`), so a destroy-path edit selects it.

## Not bugs (checked, recorded so they are not re-hunted)

- `audio.c` resample upper clamp and SFX index bounds — correct once sanitised.
- Runinfo scroll clamps, menu dealing divisions (literal denominators), `anim_track`
  duration normalisation — all guarded.
- `dbg_mem` byte counters never decrementing — documented conservative semantics
  (`mem_measure.c` redefines them as ever-allocated upper bounds); only the alloc/free
  *counts* were drifting (fixed).
- Save-load `fread` handling, profile sanitisation, newer-save rejection, `.bak`
  recovery — checked clean in the sweep.
