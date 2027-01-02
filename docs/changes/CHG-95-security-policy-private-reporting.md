---
type: doc
status: done
area: project
tags: [chg, security, docs]
---

# CHG-95-security-policy-private-reporting

| Field | Value |
|-------|-------|
| Created | 2027-01-02 |
| Last updated | 2027-01-02 |
| Owner | build agent |

Issue: https://github.com/EBOOT-Labs/pspalatro/issues/95

## Context

`SECURITY.md` contradicted itself and the repo state in three ways
(verified live on 2027-01-02):

- It forbade reporting through public GitHub issues, then instructed
  reporters to "open a GitHub Issue with the label `security`" — a label
  that does not exist (`GET /repos/EBOOT-Labs/pspalatro/labels` lists 20
  labels, none named `security`) — or to contact the maintainer via the
  GitHub profile with no address given, while promising a response
  within 48 hours.
- `GET /repos/EBOOT-Labs/pspalatro/private-vulnerability-reporting`
  returned `{"enabled": false}`: there was no private GitHub intake
  despite the policy's premise.
- It claimed no workflow file is committed and CI is refused
  account-wide, while `.github/workflows/ci.yml` and
  `.github/workflows/golden-dispatch.yml` are both committed on `main`
  and Actions is enabled (`.github/workflows/ci.yml` header). The stale
  line removed the most security-relevant automation in the repo —
  pinned toolchain downloads with sha256 in `ci.yml` — from scope.

## Approach

- `SECURITY.md` reporting instructions replaced with a single private
  channel: GitHub private vulnerability reporting at
  `https://github.com/EBOOT-Labs/pspalatro/security/advisories/new`.
  The "open a GitHub Issue with the label `security`" route and the
  vague profile-contact fallback are removed; the prohibition on public
  issues/discussions/pull requests (and on pre-fix public disclosure)
  is kept and is now consistent with the instruction that follows it.
  The 48-hour response promise is kept, now tied to following up via
  the same private advisory.
- Scope line fixed to name the committed workflows
  `.github/workflows/ci.yml` and `.github/workflows/golden-dispatch.yml`
  as covered. No job count is restated (adjacent stale-count issue #94
  is out of scope; #93 likewise untouched).
- Out-of-scope list (licensed `.love` assets, third-party toolchains)
  and the Supported Versions table are unchanged, as specified.

## Tasks

- [x] Verify the three claims live: PVR `enabled: false`, no `security`
      label, both workflow files committed.
- [x] Rewrite `SECURITY.md` reporting section to the single private
      PVR channel; remove the public-issue/label instruction.
- [x] Fix the workflow scope line to name `ci.yml` and
      `golden-dispatch.yml`; drop the "no workflow file / CI refused"
      claim.
- [x] Leave out-of-scope list and Supported Versions unchanged.
- [x] This change record and its `INDEX.md` row (id 95 is at/below the
      #2479 cutover, so the row goes to the table, not a fragment).

## Verification

- [x] `make check-docs` — exit 0 (221 documents reachable, every
      backticked repo path resolves, including the new workflow paths).
- [x] `bash scripts/check-chg-record.sh` — exit 0 (1 record, 1 row).
- [x] `make edit-gate` — exit 0, verdict ok (doc-only diff: 0 host
      suites linked, no build).
- [x] No source/build change (policy text only); no visual verification
      applicable.

## Context sync

- [x] No — root policy text only; no key-file, workflow, or architecture
      change, and no `docs/` context file names the old reporting route.

## Notes

**Blocker — PVR enablement is a maintainer repo-setting action and is
not done by this change.** On 2027-01-02 the live setting still read
`{"enabled": false}`. Enabling it was attempted via
`PUT /repos/EBOOT-Labs/pspalatro/private-vulnerability-reporting` and
refused with `403 Resource not accessible by integration` — this run's
token has no repo admin. No monitored private email address exists to
publish instead: none is named in `SECURITY.md`, `SUPPORT.md`,
`README.md`, or `CONTRIBUTING.md`, and the org (`EBOOT-Labs`) and its
member profiles expose no email, so inventing an address was rejected.
Per the #95 triage spec, a maintainer must enable private vulnerability
reporting for `EBOOT-Labs/pspalatro` (confirming
`private-vulnerability-reporting.enabled == true`) before this text is
merged/closed as complete; until then the previous public-issue route
is at least no longer instructed. This change must not be read as
claiming PVR is already enabled.

Flagged, deliberately not fixed here (separate follow-ups per triage):
the dormant `.github/workflows*` `ABSENT` entries with the stale
"CI is refused account-wide" rationale in
`scripts/check-doc-index.py`, and the adjacent stale CI-state claims in
#93 / #94 (including any job count — the new scope line restates none).

## See Also

- [[docs/README|Documentation Map]]
- [[HOME|Back to Home]]
