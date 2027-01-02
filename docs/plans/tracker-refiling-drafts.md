---
type: doc
status: done
area: project
tags: [tracker, github, migration]
---

# Tracker re-filing drafts — 6 items filed as public issues #62–#67

**Historical** — public issue bodies drafted 2026-12-29 and filed in
`EBOOT-Labs/pspalatro` as #62, #63, #64, and #65–#67 (each draft below carries its
**Filed as:** line). At drafting time public repo labels verified: only `accessibility, bug,
documentation, duplicate, enhancement, good first issue, help wanted, invalid, question,
wontfix` existed — private labels (`task`, `hardware`, `performance`, `ready-for-*`,
`needs-triage`, `in-progress`) had to be dropped or created first; `hardware` and
`ready-for-human` were created for the filing. Private repo
`scotthawes/PSP-latro` is archived read-only since 2026-12-29 (#2613 disposition); its
6 open issues are frozen there and invisible to anyone following
`docs/agents/issue-tracker.md`, which names `EBOOT-Labs/pspalatro`.

Filed with `gh issue create -R EBOOT-Labs/pspalatro --title … --label … --body-file …`.
The bodies below are the drafts as filed.

## 1. ex-#1063 — Real-hardware verification bench pass R1–R7

- **Title:** Real-hardware verification bench pass R1–R7 (ex-private #1063)
- **Filed as:** #62
- **Labels:** enhancement, help wanted
- **Summary:** Real-PSP bench pass for subsystems only ever measured under PPSSPP:
  audio-on init, power/suspend, save-during-power-loss, Memory Stick FAT,
  VRAM/framebuffer, CPU frequency (222 vs 333 MHz), analog input on silicon.
- **Status:** bench kit in tree, never read off silicon (logging in `src/audio.c`,
  `src/callbacks.c` suspend drain, `src/save.c` atomic commit, `src/main.c`
  clock readback, pad overlay deadzone). Procedure: `docs/qa/hardware-bench.md`;
  template `docs/qa/bench-log-template.md`.
- **Acceptance:** every R1–R7 row recorded pass/fail with notes on real PSP (1000
  and/or 2000); battery-pull at each save phase; framebuffer dump vs PPSSPP; any
  failing row becomes its own fix issue.

## 2. ex-#2684 — psp-gcc 15.2 SLP/fast-math miscompile behind ex-#2667

- **Title:** Find psp-gcc 15.2 SLP/fast-math miscompile behind ex-private #2667, then recover flags (ex-private #2684)
- **Filed as:** #63
- **Labels:** bug
- **Summary:** Shipped flags `-O3 -fno-tree-vectorize -fno-tree-slp-vectorize` are a
  workaround: above -O2 the console powers off at run start. Two independent hardware-
  measured triggers (SLP, fast-math); exact instruction unknown, no EPC.
- **Status:** slices 1–3 landed (public PR #16, plan
  `docs/plans/2684-slp-fastmath-miscompile.md`): SLP packs the audio resample loop but
  the merged store is alignment-legal and `ins` is exonerated (69 in the surviving
  shipped object); both suspect buffers 4-aligned by type; isolated pattern's SLP
  output legal. Fast-math candidates ranked (dealing ceremony, rotated quad, anim
  tracks). Remaining: slice 4 hardware bisect (`crash/2667-qa` harness).
  2027-01-02 (#63): audit made reproducible in-tree
  (`scripts/analyze-2667-flags.py`, `scripts/2667-bisect-build.sh`; CHG-63) —
  whole-object misaligned-immediate scan finds only the known even-folding
  `lhu`, `lwl/lwr` sets identical SLP on/off, S3/S4 exonerated and F2
  downgraded by enumeration, fast-math bisect reordered component-first.
  Remaining unchanged: the slice-4 hardware run itself (no console in that
  environment); shipped flags unchanged.
- **Acceptance:** hardware-convicted repro or per-function bisect; upstream GCC report
  if compiler bug; flags relaxed as far as evidence allows; bisect table updated.

## 3. ex-#2737 — Sidebar rebuild, remaining slices B/C

- **Title:** Rebuild in-game sidebar from §6.2 bands + component library — remaining slices B/C (ex-private #2737)
- **Filed as:** #64
- **Labels:** enhancement
- **Summary:** Sidebar was one baked 100×272 texture plus absolute text nodes; rebuild
  as node tree (bands 3/19/20/21 containers, elements leaves, UI_BUTTON buttons).
- **Status:** Slice A (private PR #2742) + container sizing (private PR #3020) +
  baked-fallback deletion (public PR #14, owner ruling 2026-12-29) landed. Remaining:
  Slice B hardware look (owner-reserved), then Slice C asset retirement (prep doc in
  PR #57).
- **Acceptance:** no baked panel, no absolute text rects, palette one owner; hardware
  look confirmed, then bake/PNGs deleted with PSP build green.

## 4. ex-#2922 — Transition stalls (update_us 150–285 ms)

- **Title:** Real hardware: transition stalls — update_us spikes 150–285 ms on blind/shop/restart (ex-private #2922)
- **Filed as:** #65
- **Labels:** bug
- **Summary:** PSP-3000 capture (v4468, 6,446 frames): slow frames dominated by
  `update_us` at transitions (f1211 284ms total; 11 frames >20ms in update).
- **Status:** not investigated since filing. Next: profile transition paths
  (`blinds_step`, shop→stage, restart), confirm clean release/no-PSPLink.
- **Acceptance:** reproduction/refutation without instrumentation; cost attributed
  (I/O vs rebuild); spikes removed or documented bound landed.

## 5. ex-#2923 — Audio stalls (~210 ms, ~4.5 fps stretch)

- **Title:** Real hardware: audio_us stalls up to ~210 ms; sustained ~4.5 fps stretch (ex-private #2923)
- **Filed as:** #66
- **Labels:** bug
- **Summary:** Same capture as ex-#2922: frames 6028–6044 at `audio_us` ~160–210ms
  (draw/update small — almost entirely audio); p95 ~72ms against ~80µs median.
- **Status:** not investigated. Next: reproduce without PSPLink/USB logging; check
  callback/decoder/mixer buffering and transition blocking.
- **Acceptance:** stretch reproduced/refuted clean; blocking site identified; fix
  landed with `audio_us` p95 back to buffer-cadence range on hardware.

## 6. ex-#2924 — Draw consumes ~80% of frame (headroom)

- **Title:** Real hardware: draw ~80% of median frame, ~4–5 ms 60 fps headroom (ex-private #2924)
- **Filed as:** #67
- **Labels:** bug
- **Summary:** Same capture: median ~82fps steady-state but draw averages 9.6ms of a
  12.15ms frame; >16.7ms draw on ~2.8% of frames (transitions worst).
- **Status:** not investigated. Next: clean gameplay-only baseline (release, no
  PSPLink/logging; median/p95 filtered), profile batch/bind counts.
- **Acceptance:** baseline recorded; draw cost attributed; >16.7ms draw frames outside
  transitions eliminated or bounded; headroom documented.

## Provenance (all six)

Originally filed on private `scotthawes/PSP-latro`, archived read-only 2026-12-29
(#2613 disposition). Filed in `EBOOT-Labs/pspalatro` as #62 (ex-#1063), #63
(ex-#2684), #64 (ex-#2737), and #65–#67 (ex-#2922–#2924); #65–#67 share one
capture/log — cross-reference the three public issues. #62's private dependents
(#2038 discharged privately, #2058 answered in source) do not transfer.
