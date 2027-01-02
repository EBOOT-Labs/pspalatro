---
type: doc
status: done
area: project
tags: [template]
---

# CHG-90-deck-info-index-guards

<!-- The id above is the issue this branch serves — scaffolded by
     scripts/workflow/chg-new.sh, never typed by hand. Never take the next number
     from INDEX.md: a local max+1 cannot see a sibling branch. -->

| Field | Value |
|-------|-------|
| Created | 2027-01-02 |
| Last updated | 2027-01-02 |
| Owner | build agent |

## Context

Issue #90 (from `docs/plans/discovery-deferred-candidates.md` §3) named two
unchecked indices in `src/draw_deck_info.c`: `card_count[card->suit]` in the
per-suit bucket loop and `in_current_deck[current_card_y][x]` with no upper
bound on y. PR #50 (`2e58dce`) landed both guards plus the
`test_draw_deck_info` host suite, but the PR body never closed #90, and a
re-audit of the file for this issue found the acceptance only partly pinned:

- the suite seeded one bad suit (7) and one bad y (9) — no boundary values
  (suit 4, y/x at their limits, negative coordinates) and no positive control
  proving a valid suit still buckets;
- the focused-card hint block indexed `g_enhancement_hint[card->enhancement]`
  and `g_edition_hint[card->edition]` with no range check at all. Both fields
  are `uint8_t`, so a forged/corrupt card carries values of 9..255 / 5..255
  straight past the table ends (UBSan: `index 99 out of bounds` at both sites).

## Approach

- Add `< CARD_ENHANCEMENT_COUNT` / `< CARD_EDITION_COUNT` bounds to the two
  hint predicates in `game_draw_deck_info()`, computed once as
  `has_enhancement_hint` / `has_edition_hint` and shared by the line-count and
  the draw sites so the two cannot drift apart again.
- Strengthen `test_draw_deck_info` around the guards that already exist:
  bad suits {4, 7, 255} with the `rank_count[3]` alias sentinel, a valid-suit
  (spades) positive control, bad cursor coordinates on both sides of both
  bounds ({0,-1}, {0,4}, {0,9}, {-1,0}, {128,0}, {9999,0}, {-5,-5}), and forged
  enhancement/edition values with in-range controls riding along.

## Tasks

- [x] Bound the enhancement/edition hint lookups in `src/draw_deck_info.c`
- [x] Extend `tests/unit/test_draw_deck_info.c`: suit boundaries + positive control
- [x] Extend cursor-coordinate cases: negative and first-invalid x/y
- [x] Add forged enhancement/edition cases (red under UBSan pre-fix, green after)
- [x] Mutation check: with the hint guards reverted the suite aborts under
      `UBSAN_OPTIONS=halt_on_error=1` (`index 99 out of bounds`);
      the suit sentinel assertion fails the same way when its guard is removed

## Verification

- [x] Host suite passes: `make -C tests/unit test_draw_deck_info` (clean stderr)
- [x] `make edit-gate EDIT_GATE_ARGS="--base HEAD --budget 540"` — verdict ok
      (dev build + the path-mapped suite, 53s)
- [x] No visual/UI change for valid state (guards reject only values no valid
      card can carry); no golden re-record needed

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

- PR #50 already landed the suit/y guards this issue names; this change does
  not re-land them. What remained was test depth on those guards and the two
  unguarded hint-table indices in the same focused-card block.

## See Also

- [[docs/README|Documentation Map]]
- [[HOME|Back to Home]]
