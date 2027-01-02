---
type: doc
status: done
area: project
tags: [chg, landing-gate, ci, 93]
---

# CHG-93-landing-gate-ci-state-enabled

| Field | Value |
|-------|-------|
| Created | 2027-01-02 |
| Last updated | 2027-01-02 |
| Owner | build agent |

Issue: https://github.com/EBOOT-Labs/pspalatro/issues/93

## Context

`make landing-gate` Stage C asserted the pre-flip repository state: it ran
`scripts/check-ci-runs.py --expect disabled` under a comment citing
Actions-off-by-decision (#2577). Actions is enabled on this repository and PR
CI runs (`.github/workflows/ci.yml`), so on a machine with `gh` auth and a
readable `actions/permissions` endpoint the gate reported `C: findings` for
the correct state and exited 1 — the handoff gate `AGENTS.md` requires exit 0
from could never pass. Without auth/permissions it fell back to
UNKNOWN→skipped, the nothing-judged mode Stage C exists to avoid.
`docs/project/flip-runbook.md` already recorded this exact finding.

## Approach

- **Primary fix (`--expect enabled`).** Stage C now asserts the enabled
  state and its comment/say line describe that reality. The exit mapping is
  unchanged: `0 → ok`, `3 (UNKNOWN) → skipped`, anything else → `findings`
  (gate exit 1). A flip back to disabled is now the failure Stage C catches.
- **`scripts/check-ci-runs.py` wording only.** The generic
  `--expect any|enabled|disabled` logic and every exit code are unchanged;
  the docstring, `--expect` help and pass/mismatch messages no longer name
  disabled/#2577 as the current decision, and both mismatch branches name
  `ci.yml`/`AGENTS.md`/`WORKFLOWS` as the documents to reconcile.
- **Tests inverted, both directions kept.** `tests/unit/check_ci_state.sh`
  now pins enabled-passes / disabled-fails (plus the generic
  `--expect disabled` directions), UNKNOWN=3, the default NO RUNS=4 path,
  and gate wiring for `--expect enabled` (including a negative grep for the
  stale string). `tests/unit/check_landing_gate_pixels.sh` stubs
  `{"enabled":true}` by default and adds a Stage C matrix:
  `enabled:true → C: ok`, `enabled:false → C: findings` (gate exit 1),
  `gh api` failure → `C: skipped` (gate not failed by Stage C alone). The
  fixture gained a `github` remote so `check-ci-runs.py` can resolve the
  repo the way the real gate does.
- **Current-state docs corrected.** `docs/project/WORKFLOWS.md` and
  `tests/integration/golden/README.md` no longer claim Actions is off;
  `docs/project/flip-runbook.md` keeps its dated finding list and gains a
  one-line resolution note. Historical `#2577` mentions in dated CHG records
  are left as record.

## Tasks

- [x] `scripts/gates/landing-gate.sh`: Stage C comment, say line and command
      flipped to `--expect enabled`; rc mapping preserved.
- [x] `scripts/check-ci-runs.py`: docstring/help/pass/mismatch wording made
      state-neutral with enabled as the current expectation; logic and exit
      codes unchanged.
- [x] `tests/unit/check_ci_state.sh`: directions inverted, wiring greps
      updated to `--expect enabled`.
- [x] `tests/unit/check_landing_gate_pixels.sh`: stub payload
      `{"enabled":true}`, fixture remote, Stage C stub matrix added.
- [x] Current-state claims corrected in `docs/project/WORKFLOWS.md`,
      `tests/integration/golden/README.md`; resolution noted in
      `docs/project/flip-runbook.md`.

## Verification

- [x] `bash tests/unit/check_ci_state.sh` — all cases behave (enabled pass,
      disabled fail, generic disabled directions, UNKNOWN=3, NO RUNS=4,
      wiring).
- [x] `bash tests/unit/check_landing_gate_pixels.sh` — 13 passed, 0 failed,
      including the Stage C matrix (ok / findings+exit 1 / skipped).
- [x] `bash -n` on the touched shell scripts and
      `python3 -m py_compile scripts/check-ci-runs.py`.
- [x] `make edit-gate`, `make check-docs`,
      `bash scripts/check-chg-record.sh`, and the host unit run pass (see
      the landing report for the exact commands and counts).
- [x] No visual/UI change; no emulator needed (stub `gh`, `--no-pixels`).

## Context sync

- [ ] No — change is internal, no context update needed
- [x] Yes — updated:
  - [ ] `docs/project/CONTEXT.md` (if key files or constraints changed)
  - [ ] `docs/project/REFERENCES.md` (if skills or docs added/removed)
  - [x] `docs/project/WORKFLOWS.md` (landing-gate CI-state claim corrected)
  - [ ] `docs/ARCHITECTURE.md` (if layer structure changed)
  - [x] Ran `bash scripts/check-context.sh` — passed

## Notes

The alternative `--expect any` plus a PR-head check-runs assertion was
considered and rejected for this fix: it is state-agnostic but loses the
machine check that the documented enabled decision holds, and needs a PR
head to inspect. A restricted token that cannot read
`actions/permissions` still yields UNKNOWN → Stage C skipped; that honest
skip (ADR-0003) is accepted here and a workflows/check-runs fallback is a
separate follow-up. Stage C checks the enabled state, not that checks
passed on a given PR head — `AGENTS.md` still requires waiting for the PR
jobs themselves.

## See Also

- [[docs/README|Documentation Map]]
- [[HOME|Back to Home]]
