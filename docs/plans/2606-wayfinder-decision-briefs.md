---
type: doc
status: done
area: project
tags: [publication, wayfinder, counsel, licence]
---

# Decision briefs: #2606 (map), #2613 (first commit), #2618 (counsel gate)

**Current** — decisions made 2026-12-29: #2618 waived by the owner (option (b): written
waiver/acceptance of the residual counsel risk); #2613 private archive read-only;
#2606 tail settled. Briefs assembled 2026-12-28 from the three wayfinder tickets
(private tracker `scotthawes/PSP-latro`; this public repo carries no issues) and
`docs/project/flip-runbook.md`.
**Tickets:** [#2606](https://github.com/scotthawes/PSP-latro/issues/2606) (map) ·
[#2613](https://github.com/scotthawes/PSP-latro/issues/2613) (grilling) ·
[#2618](https://github.com/scotthawes/PSP-latro/issues/2618) (task)

> **Decisions made 2026-12-29 (supersede the briefs below):** #2618 waived by the owner
> in writing on the ticket (option (b)) and closed; #2613 decided archive read-only,
> recorded and closed, and the private repo archived (`archived:true` verified);
> #2606 tail accepted as settled-by-doing, recorded and closed (16/16 sub-issues).
> The "Exact decision needed" sections below are the pre-decision briefs, kept as the
> record of what was asked.

## Where things actually stand (common evidence)

- The public repo **exists and is live**: `PSPalatro/pspalatro`, created 2026-12-12, public,
  default `main` at `afa5f349` (22 commits, unrelated history to the private main's
  `402432a9` — no common ancestor; the private history was never published).
- Of #2606's 16 sub-issues, all except #2613 and #2618 are **closed** (provenance inventory
  #2607, extracted-not-decompiled #2608, path-only guard #2609, corpus scrub #2611, variant B
  #2612, two-trackers #2614, all-rights-reserved #2615, build promise #2616, goldens
  harness-kept/frames-dropped #2617, refs #2622, save-states #2633, plus #2623/#2650).
- The flip executed under an explicit **owner override** on 2026-12-12 ("Gate open, owner
  override", #2618 comment): runbook steps 1–8 passed (1,796-file snapshot, 1 commit, no
  excluded path or blob), but the counsel memo "has not been recorded as read by anyone other
  than its author." So the wayfinder tickets remain formally open even though their main act
  is done.

## #2606 — Wayfinder map: publish PSPalatro as a clean public repo

**Question.** What is the destination, and which sub-tickets define the route there?
Destination (fixed in the 2026-11-23 charting session, "do not re-litigate"): a fresh public
repo reading as serious engineering with no game-derived file in tree or history, licensed art
supplied locally by the builder, and no licence claim the evidence cannot support — against
the precedent of the original repo's DMCA takedown on 2025-10-05.

**Options.** None live — the map's scope was owner-fixed (fresh repo, old repo stays private,
develop in public, assets local-only, CI on, all-rights-reserved, `PROVENANCE.md` publishes,
lawyer reads the memo before the flip).

**Recommendation.** Close the map once the two remaining sub-decisions below are recorded,
rather than leaving it open as a standing umbrella; its "not yet specified" tail is small and
itemisable:

1. Private-archive retention/rewrite of the 4 `game.love` commits.
2. Fate of `mcp-ppsspp-install/` (~3,700 `node_modules` files).
3. Develop-in-public × agent fleet/worktree/pre-push interaction (now live practice: agent
   branches + PRs #9–#11 — arguably already answered by doing it).
4. Verbatim vs slim public `AGENTS.md`.

**Exact decision needed — from the owner:** (a) accept items 3–4 as settled by current
practice, or record a contrary choice; (b) pick the private-archive disposition (see #2613).
**Unblocks:** closing #2606; nothing technical waits on the map itself.

## #2613 — First public commit: squashed snapshot or curated history

**Questions.** (1) Squashed snapshot or curated history for the first public commit?
(2) What does the private repo become afterwards? (3) What does the first commit say about
where the history went?

**Evidence.** Both shapes were built and compared on the same tip (`289ddd62`): identical tree
(`0e954fd4`); squash = 1 commit / 8.10 MiB / 0 excluded blobs surviving, curated = 4,026
commits / 33.50 MiB / 0 surviving. Two guard false-passes were found and pinned en route
(one-path-per-object `rev-list`; `git add -A` honouring the ignore file). Keeping history was
never safe: it remains reachable via `game.love` (55 MB), `build/Balatro` (61 MB),
`game_love/*.lua` and fonts regardless.

**Decision already made (owner, 2026-12-12): squashed snapshot**, executed — the public
repo's lineage is that snapshot. Blockers on paper: [#2607, #2608, #2615, #2618, #2622,
#2633] — all closed except #2618.

**Recommendation.** Record Q1 as executed/decided on the ticket. The genuinely open residue
is Q2 plus cosmetics: private repo fate (archived read-only vs asset/triage store vs deleted
once the public tree is proven — current de-facto state is "frozen archive/triage store"),
whether `docs/changes/` ships, and the first commit's message wording (the runbook notes the
default `Initial public commit` is permanent; `flip-runbook.md:114-116`).

**Exact decision needed — from the owner:** private-repo disposition (one of the three), and
whether the ticket's cosmetic sub-questions are worth recording or moot. **Unblocks:**
formally closing #2613 once #2618's gate is answered or explicitly waived in writing.

## #2618 — Counsel gate: the memo, the read, and the licence artefacts

**Questions.** (1) Does the memo say the right things? (2) Who reads it, and what does "read"
mean — written opinion, recorded call, email? Name the person/firm and the artefact proving
it. (3) Do the public artefacts (terms statement replacing `LICENSE`, `PROVENANCE.md`,
`NOTICE`, README licence section) carry the agreed wording? Closure condition, in the
ticket's own words: the memo "does not close until someone other than the author has read it."

**Evidence.** The memo exists on the private branch `research/counsel-memo` @ `78faaea4` (a
dmca-self-assessment under docs/legal there, deliberately conclusion-free; 339 source lines / 354
references / 64 files) and a counsel package exists (`legal/2618-counsel-package` @
`900de179`: README-to-counsel, Q1–Q20 with Q2 — derivative-in-part? — flagged most-unblocking,
plus provenance and Playstack-terms appendices). Missing, unchanged: **named external reader
and a durable record of the read**. The author states they cannot supply either. The flip
proceeded anyway under owner override, so this is now a retroactive-regularisation gate, not
a launch blocker. Licence position meanwhile settled by #2615 (all-rights-reserved; GPLv3
badge withdrawn) and artefacts ship in the public tree (`NOTICE`, `PROVENANCE.md`, no
`LICENSE`).

**Options.** (a) Send the package to named counsel and file the reply — closes the ticket on
its own terms. (b) Owner records a written waiver/acceptance of the residual risk, explicitly
superseding the gate — closes it honestly without counsel. (c) Leave open as standing risk
while the repo operates — the current de-facto state; honest only if the override is
reaffirmed periodically rather than silently ageing.

**Recommendation.** (a) if the repo's public exposure is expected to grow; (b) is the smallest
honest closure. Either way the decision — and the named-reader artefact if counsel is used —
must come from the owner; no agent can supply it.

**Exact decision needed — from the owner:** name the reader/firm + what artefact counts as
"read" (opinion/call/email), or record option (b)'s waiver. **Unblocks:** formal closure of
#2618 and, with it, #2613 and the #2606 map.

## Wiring

`docs/project/flip-runbook.md` remains the procedure record; this brief is the decision
record it points at. When the decisions above are made, update the three tickets, mark this
plan `done`, and note the artefact paths on #2618.
