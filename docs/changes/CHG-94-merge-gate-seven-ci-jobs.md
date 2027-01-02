---
type: doc
status: done
area: project
tags: [chg, ci, docs, 94]
---

# CHG-94-merge-gate-seven-ci-jobs

<!-- The id above is the issue this branch serves — scaffolded by
     scripts/workflow/chg-new.sh, never typed by hand. Never take the next number
     from INDEX.md: a local max+1 cannot see a sibling branch. -->

| Field | Value |
|-------|-------|
| Created | 2027-01-02 |
| Last updated | 2027-01-02 |
| Owner | build agent |

Issue: https://github.com/EBOOT-Labs/pspalatro/issues/94

## Context

`.github/workflows/ci.yml` runs seven pull-request jobs — lint, docs-gate,
unit-tests, psp-compile ("PSP Compile (unity TU, no link)"), ppsspp-probe
("PPSSPP Probe (binary only, no game boot)"), test-shadow-guards and
cold-clone — and its own header already says to wait for all seven. The two
newest lanes were added by `d1e0631` (PSP unity-TU compile) and `3f1f261`
(PPSSPP binary probe) without updating the operator docs:

- `AGENTS.md` said "five host jobs … Wait for all five to pass".
- `README.md` said the workflow has "five host jobs".
- `docs/project/WORKFLOWS.md` said it "runs five host-only jobs", that "PSP
  toolchain builds and hardware/PPSSPP smoke stay local", and its merge
  checklist required "All five public CI jobs … SUCCESS".

Following those instructions literally could merge a PR while PSP Compile or
PPSSPP Probe is red or pending — precisely the target-specific breakage the
compile lane was added to catch. The "stay local" sentence is also false for
the compile lane now (object-only compile runs in CI; only the EBOOT link and
hardware/in-emulator game smoke stay local).

## Approach

- List all seven PR jobs by their `ci.yml` display names in `AGENTS.md` and
  `docs/project/WORKFLOWS.md`, say "wait for all seven" / "All seven public
  CI jobs must be SUCCESS", and qualify the local claim: the PSP lane is
  compile-only (no EBOOT link), the PPSSPP lane boots no game, and CI does
  not produce an EBOOT.
- Say "seven PR jobs" in `README.md`, naming the object-only compile and
  binary-only probe lanes.
- Add stale-phrase guards to `scripts/check-public-surface.sh` (the Docs Gate
  step that already keeps `AGENTS.md`/`WORKFLOWS.md` steering honest) so the
  "five host jobs" / "all five" / unqualified "stay local" wording cannot
  silently return; the guard patterns are checked against the old wording as
  a teeth test.

## Tasks

- [x] Update `AGENTS.md` merge-gate line to seven PR jobs, wait for all seven.
- [x] Update `README.md` CI line to seven PR jobs with the two new lanes named.
- [x] Update `docs/project/WORKFLOWS.md` CI section and merge checklist to
      seven jobs with the compile-only / binary-only qualification.
- [x] Add stale five-job guards to `scripts/check-public-surface.sh`.
- [x] No changes to `.github/workflows/ci.yml`, `src/`, `tests/` or build files.

## Verification

- [x] `make check-docs` passes.
- [x] `bash scripts/check-public-surface.sh` passes (and its new patterns
      match the stale wording they forbid).
- [x] `bash scripts/check-chg-record.sh` passes for this record.
- [x] `bash scripts/check-context.sh` passes.
- [x] `make edit-gate` passes (docs/script-only diff; no build inputs change).

## Context sync

- [x] Yes — updated:
  - [x] `docs/project/WORKFLOWS.md` (CI job list, local-lane qualification, merge checklist)
  - [x] `AGENTS.md` and `README.md` (same seven-job statement)
  - [x] `scripts/check-public-surface.sh` (guards against the stale phrasing)
  - [x] No key-file, workflow-command or architecture change; `docs/README.md`
        frontmatter status markers for edited files unchanged (`status: done`)
  - [x] Ran `bash scripts/check-context.sh` — passed

## Notes

- `docs/project/flip-runbook.md` still quotes "5 jobs" in its dated
  measurements table and flip-time step text (measured at `f7b150c8`, file
  `status: done`; the table explicitly tells the reader to re-measure before
  quoting elsewhere). That is a historical snapshot of the completed flip,
  not a live merge instruction, so it is left as record.
- The new WORKFLOWS.md sentence keeps hardware/PPSSPP *game* smoke local;
  only the binary probe runs in CI, so no game-boot claim is made for CI.

## See Also

- [[docs/README|Documentation Map]]
- [[HOME|Back to Home]]
