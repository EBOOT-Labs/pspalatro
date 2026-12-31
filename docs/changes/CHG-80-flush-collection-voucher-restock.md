---
type: doc
status: done
area: project
tags: [template]
---

# CHG-80-flush-collection-voucher-restock

<!-- The id above is the issue this branch serves — scaffolded by
     scripts/workflow/chg-new.sh, never typed by hand. Never take the next number
     from INDEX.md: a local max+1 cannot see a sibling branch. -->

| Field | Value |
|-------|-------|
| Created | 2026-12-31 |
| Last updated | 2026-12-31 |
| Owner | build agent |

## Context

Two reported bugs on `EBOOT-Labs/pspalatro` (#80, #81), tracked on the org
Project #1 board:

- #80 Progression: collection discoveries (jokers/tarots/planets/spectrals) were
  only persisted to `collection.dat` opportunistically via settings saves, never
  at run end — so a run ending without opening Settings lost them on reboot,
  starving `game_discovery_total()` and locking the DISCOVER_AMOUNT decks and
  their stake chains. The gate logic itself was verified correct.
- #81 Vouchers: `game_start_shop()` redrew the voucher slot at every shop entry
  (after every blind). The restock spec (`docs/design/specs/vouchers.md`) is once
  per ante — after the Boss Blind, or on purchase.

## Approach

- #80: flush `game_save_collection()` in `profile_sync_from_run()` (invoked at
  every run end, won or lost); also `profile_save()` at suspend checkpoints so
  mid-run career counters survive quit/restart. No stake credit is added at
  checkpoints — that stays in the sync, guarded by `cash_out_done`.
- #81: guard the voucher redraw (and Voucher Tag slot) in `game_start_shop()` to
  `run.blind == GAME_BLIND_BOSS` at shop entry (the ante wrap happens later in
  `game_go_to_next_blind`) or no live voucher (run start / previous bought).
  Singles/boosters still regenerate every shop; reroll still ignores vouchers.
- Link fix: six host suites link `save_profile.c` without `save_collection.c`;
  add it to their `*_SRCS` in `tests/unit/Makefile` (previously unreferenced
  there, so the new call in the sync broke their links in CI).

## Tasks

- [x] #80: flush collection at run end + profile at checkpoints
- [x] #81: voucher restock guard (once per ante)
- [x] Add `save_collection.c` to the six affected host suites
- [x] Run host suites `test_game_shop`, `test_collection_unlock`, `test_save_load`
- [ ] Cadence/round-trip regression tests (follow-up; no coverage exists today)

## Verification

- [x] Host suites pass: `test_game_shop`, `test_collection_unlock`, `test_save_load`
- [ ] PSP build — `make edit-gate` fails locally on pre-existing `boot_sequence.c`
      errors on this base (verified identical with this diff stashed); CI's
      PSP Compile job is the build evidence for this PR
- [x] No visual/UI change to verify

## Context sync

<!-- If this change alters file ownership, key paths, or architecture docs,
     update the relevant context files and check the boxes below. -->

- [x] No — change is internal, no context update needed
- [ ] Yes — updated:
  - [ ] `docs/project/CONTEXT.md` (if key files or constraints changed)
  - [ ] `docs/project/REFERENCES.md` (if skills or docs added/removed)
  - [ ] `docs/project/WORKFLOWS.md` (if build/test/deploy commands changed)
  - [ ] `docs/ARCHITECTURE.md` (if layer structure changed)
  - [ ] Ran `bash scripts/check-context.sh` — passed

## Notes

<!-- Anything else worth recording: gotchas, alternatives considered, follow-ups. -->

## See Also

- [[docs/README|Documentation Map]]
- [[HOME|Back to Home]]
