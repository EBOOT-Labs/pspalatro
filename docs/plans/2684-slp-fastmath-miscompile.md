---
type: doc
status: proposed
area: project
tags: [compiler, psp-gcc, slp, fast-math, 2667]
---

# Plan: #2684 — root-cause the psp-gcc 15.2 SLP / fast-math miscompile, then recover the flags

**Proposed** — scoped findings and slices from the 2026-12-28 autonomous pass. No fix is
landed by this plan; it records what is established, why the remaining step cannot be done
host-side, and the exact evidence/hardware needed next.
**Issue:** https://github.com/scotthawes/PSP-latro/issues/2684 (private tracker; the public
mirror repo carries no issues)

## Goal

#2667 was fixed by flags, not by root cause: the shipped build is
`-march=allegrex -G0 -O3 -fno-tree-vectorize -fno-tree-slp-vectorize` (`Makefile:425`, bisect
table in the comment at `Makefile:406-417`). That costs vectorisation and fast-math on a
333 MHz, frame-sensitive target. #2684 asks for the faulty instruction/function, an upstream
report if it is a compiler bug, and then recovering the flags as far as evidence allows.

## What is established (hardware bisect, `docs/changes/CHG-2667-optimization-flags-poweroff.md:40-54`)

| Build | Result |
|---|---|
| `-O0`, `-O1` | survives |
| `-O2` (IEEE, SLP on) | dies, ~frame 139, first INGAME update |
| `-O2 -fno-tree-slp-vectorize` | survives |
| `-Ofast -fno-tree-vectorize -fno-tree-slp-vectorize` | dies — fast-math is a second trigger |
| `-O3 -fno-tree-vectorize -fno-tree-slp-vectorize` | survives (shipped) |

- The crashing `-O2` vectoriser report has **zero loop vectorisations; every hit is SLP**.
  `-fno-strict-aliasing` changes nothing, so aliasing is excluded.
- A per-function `optimize("no-tree-slp-vectorize")` on `audio_update` made `-O2` survive but
  did not save the `-Ofast` release, so it was not shipped.
- Owner probe comment on #2684 (2026-12-24): `lwl/lwr` hazard sets move with `-O2` vs `-O3`,
  not with either crash trigger (surviving build already carries 20 hazard sites); the one
  misaligned-immediate candidate (`lhu` in `automated_event_add_booster_card`) folds to a
  4-aligned effective offset; a `-fsanitize=alignment` build no longer fits the heap carve.
- **Not known:** the exact instruction/function. No hardware EPC in user mode; no minimal
  source reproducer.

## Why this pass lands no fix (host-reproducibility check)

- The fault is Allegrex-specific: the game survives PPSSPP, and host (`-DHOST_TEST`) builds
  use a different compiler and an ISA that tolerates unaligned accesses Allegrex rejects. A
  host unit test over the suspect loops would pass under both flag sets and prove nothing.
- This environment has **no `psp-gcc`/`psp-config`** (checked PATH, `~/pspdev`, `/opt/pspdev`,
  shallow filesystem search), so the compile-time SLP report / disassembly diff — the one
  step needing no hardware — also cannot run here. It needs a PSPSDK-equipped machine.

## Candidate sites for the SLP trigger (first INGAME update runs `audio_update()` first)

1. **`audio_update()` — strongest, already implicated.** Paired `short l/r` loads and stores in
   the resample/mix loops (`src/audio.c:326-330`, `382-399`) over `sample_t {short l, r}`
   (`src/audio.c:200-202`) are the classic SLP shape (two isomorphic short ops fused into one
   32-bit access). Source buffers are static arrays (`src/audio.c:208-209`, aligned), but
   `dst` is a cast of a byte buffer (`src/audio.c:342`) and the distribute loop `memcpy`s into
   it (`src/audio.c:343`): if a chunk `data[]` can be 2-mod-4, an SLP-combined `sw` faults on
   Allegrex while host/PPSSPP shrug. That SLP-off on this one function saved `-O2` points here.
2. **`game_update_ingame_hand()` paired float writes** (`src/screen/ingame.c:441-450`): adjacent
   `final_x/final_y`, `x/y`, `spring_vx/spring_vy` writes into `DrawObject`'s run of floats
   (`src/types.h:197-219`), on heap/pool `Card`s whose alignment the compiler cannot prove.
3. **Paired `SpringState` updates** (`src/types.h:237-238`, used at `src/screen/ingame.c:432-433`).

The fast-math trigger's function(s) are unknown; per-function attributes were already shown
insufficient for it (`CHG-2667:63-65`).

## Proposed fix slices (in order)

1. **SLP report + disassembly diff (no hardware, needs PSPSDK).** Regenerate the
   `-fopt-info-vec-all` / `-fdump-tree-slp-details` report for `-O2` vs
   `-O2 -fno-tree-slp-vectorize` (the CHG's report was inspected but not preserved in-tree),
   then `psp-objdump -d` diff the top SLP-hit functions, starting with `audio_update`, looking
   for a combined `lw/sw/lwc2` on a possibly 2-mod-4 address.
2. **Alignment proof.** Establish the alignment of the audio chunk `data[]` buffers and of
   `Card` pool allocations. If either can be 2-mod-4, the fix may be source-level alignment
   (`__attribute__((aligned(4)))` / allocator) rather than a compiler bug — which decides
   whether an upstream report is warranted at all.
3. **Minimal C repro.** Extract the convicted pattern (paired short/float ops on a cast buffer)
   into a standalone file, compile with psp-gcc 15.2 `-O2`, confirm the bad instruction in
   isolation. Only then report upstream (target mips/allegrex, SLP).
4. **Hardware re-bisect at function granularity** for the fast-math trigger, using the
   `crash/2667-qa` harness (scripted WARP BLINDS → CROSS with durable markers; probe worktree,
   not in this tree). Needs a PSP-3000-class console.
5. **Recover flags last.** Only after 1–4: re-enable SLP and/or fast-math per-function or
   globally as far as the evidence allows, re-run the hardware bisect table, and measure the
   frame-time difference before/after on device.

## Exact decision / hardware needed

- **Hardware:** one PSP (3000-class, as in the original bisect) running the `crash/2667-qa`
  QA script — irreplaceable for slices 4–5 and for confirming any fix.
- **Toolchain:** a PSPSDK + psp-gcc 15.2.0 environment for slices 1–3 (CI's host jobs do not
  provide it; this session's environment does not have it).
- **Decision (maintainer):** none needed to start slices 1–3 — they are read-only analysis.
  Recovering fast-math (slice 5) is a performance-vs-risk call to make only with the
  frame-time measurements in hand.
- **Out of scope:** changing the shipped flags on suspicion; shipping per-function attributes
  (already shown insufficient for the fast-math trigger).

## Verification for the eventual fix

- The #2667 hardware bisect table re-run with the relaxed flags (all rows survive, clean exit).
- Minimal repro (slice 3) attached to the upstream report / issue before any flag is relaxed.
- `make edit-gate` on the fix commit; landing/release gates judged on the final tree.
