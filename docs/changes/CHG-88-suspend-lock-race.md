---
type: doc
status: done
area: project
tags: [chg, suspend, save, callbacks, 88]
---

# CHG-88-suspend-lock-race

| Field | Value |
|-------|-------|
| Created | 2027-01-02 |
| Last updated | 2027-01-02 |
| Owner | build agent |

Issue: https://github.com/EBOOT-Labs/pspalatro/issues/88

## Context

`suspendCallback` (`src/callbacks.c`, PSP callback thread) armed the
save-on-suspend checkpoint with a check-then-act against main-thread state:
test `!save_suspend_blocked() && !g_suspend_save_pending`, set pending, then
`hal_power_lock_suspend()`. The main thread could enter `save_guard_begin()`
(`src/save.c`) between the test and the lock, so the drain
(`save_pending_suspend_drain()`) could clear pending and unlock while a save
write was in flight. Worse, a press that arrived while the guard was held
read `save_suspend_blocked() == true`, armed nothing, and fired the instant
the guard unlocked — the deferred suspend ran with no checkpoint save at
all. `g_suspend_save_pending` and `g_save_io_in_flight` were plain shared
ints owned by different files on different threads (discovery-deferred
candidates §1).

## Approach

- Single owner in `src/save.c`: the pending flag moved beside
  `g_save_io_in_flight`, behind two functions the two threads call instead of
  touching each other's state.
- `save_suspend_arm()` (callback thread) takes the power-lock hold FIRST,
  then sets pending, and never reads the guard counter — a guard entering at
  any point cannot stale-date the decision, and a drain interposing between
  lock and pending-set simply sees "nothing pending" and retries next frame
  (no unlock-before-lock, no leaked hold). A second fire while pending takes
  no second hold.
- `save_suspend_claim()` (main-thread drain) refuses while a write is in
  flight: the drain keeps the request and its hold and retries next frame, so
  it can neither consume the request nor unlock mid-write. The checkpoint
  runs once the write completes; only then does the drain unlock.
- `src/callbacks.c` keeps logging/deferral observation and calls the two
  functions; the HAL refcount (`src/hal/hal_power.c`, unchanged) still keeps
  the one kernel lock held until both owners release.
- Behaviour change, intended: a press during a save write now arms and
  checkpoints after the write completes, instead of being dropped. The
  checkpoint self-gates (coroutine mid-flight, stage, guard) exactly as
  before, so the extra drain is a safe no-op when nothing is owed.

## Tasks

- [x] Move `g_suspend_save_pending` to `src/save.c`; add `save_suspend_arm()` /
      `save_suspend_claim()` (declared in `src/save.h`).
- [x] `suspendCallback` arms via `save_suspend_arm()`; drain claims via
      `save_suspend_claim()`. `suspendCallback` is non-static so the host
      suite drives the real callback.
- [x] Host regression test in `tests/unit/test_save_load.c` (links
      `src/callbacks.c` now): press mid-write, drain during the write,
      guard end, drain — asserts the callback hold survives the guard and
      unlocks never exceed outstanding locks. Fails pre-fix (hold gone at
      guard end), passes post-fix.
- [x] Host stubs gained `PSP_POWER_CB_POWER_SWITCH` and `SceSize` so
      `callbacks.c` compiles host-side.
- [x] `make path-map` regenerated (`src/callbacks.c` → `test_save_load`) and
      the now-stale allowlist entry for `src/callbacks.c` removed.

## Verification

- [x] `test_save_load` suite: new #88 test asserts-fails on the pre-fix
      callbacks/save logic, passes after; whole suite OK.
- [x] `make edit-gate EDIT_GATE_ARGS="--base HEAD --budget 540"` passes.
- [x] No visual/UI change (power-path logic only; PPSSPP/real-hardware
      suspend remains bench territory per the deferred-candidates gate note).

## Context sync

- [x] No — internal ownership move within the save/callback pair; no key
      file, workflow or architecture change. `docs/plans/discovery-deferred-candidates.md`
      §1 marked fixed by #88 so it is not re-hunted.
- [x] `bash scripts/check-chg-record.sh` judged by the edit gate.

## Notes

Lock-first ordering is load-bearing: pending-then-lock would let a drain
interpose, consume the request and unlock a hold that does not exist yet,
leaking the callback's later lock forever. The remaining plain-int discipline
matches the existing HAL refcount comment (single-core PSP; every interleave
of the two new functions is benign by the ordering above). A kernel critical
section was considered and rejected: it would need a new HAL wrapper and
cannot be exercised on hardware here, while the ordering argument is fully
covered by the host interleave test.

## See Also

- [[docs/README|Documentation Map]]
- [[HOME|Back to Home]]
