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

## Findings from executing slices 1–3 (2026-12-29, psp-gcc 15.2.0 userland install)

Toolchain: official `pspdev` debian tarball (release `v20261203`) extracted to the
gitignored worktree `pspdev/`; `psp-gcc --version` = 15.2.0; `scripts/check-toolchain-env.sh`
→ `status: ok`. All objects/reports under gitignored `build/2684/`. No code fix is landed —
no site below is evidenced as the faulty instruction, and the shipped flags are unchanged.

**Slice 1 — SLP report + disassembly diff (done, per-file and unity TU).**

- Per-file `src/audio.c` at `-O2` vs `-O2 -fno-tree-slp-vectorize`: SLP succeeds on the
  resample loop (`src/audio.c:329-330`, `vector(2) short`). The SLP codegen packs both
  channels with two `ins` instructions and one merged `sw t0,-4(a1)` store, where the
  scalar codegen emits two `lh` loads + two `sh` stores. The same shape appears in the
  unity TU (`src/main.c` includes `audio.c` at line 39).
- **The merged store is alignment-legal by construction:** `g_audio_buffer` is a static
  `.bss` object in a section with alignment 4 (`psp-readelf`: `.bss.g_audio_buffer` align 4),
  chunks stride 4096 bytes, and `data` is `int16_t[...]` since #2726 (`src/audio.c:30-34`).
  The plan's candidate-1 hypothesis (2-mod-4 chunk base) is therefore **weakened**: if this
  store faults on Allegrex, it is not a source alignment bug.
- **`ins` is not the culprit:** the shipped-flags unity object (`-O3 -fno-tree-vectorize
  -fno-tree-slp-vectorize`, the surviving configuration) contains 69 `ins` instructions;
  `-O2` SLP-on has 122, `-O2 -fno-tree-slp-vectorize` 58. Allegrex executes `ins` in the
  surviving build, so its presence in the SLP loop does not explain the power-off.
- Unity SLP successes are numerous (top sites by report count: `src/ui/ui.c:91` bool-pair
  stores in `ui_create`, `src/dbg_mem.c:51`, `src/ui/ui_screen.c:104/111`,
  `src/game_state.c:624`). The `ui.c:91` pair (`expand_w`/`expand_h`) sits at offset 88/89
  in `struct UINode` (`src/ui.h:50ff`) — an even offset in a 4-aligned struct, so the merged
  `sh` is also alignment-legal on its face. No site examined so far emits a provably
  misaligned widened access; the faulty instruction is still not convicted.

**Slice 2 — alignment proof (done by construction/readelf).** Both suspect buffers are
4-aligned by type: audio chunks (above) and the `Card` pool (`struct Cards` in
`src/types.h:320-323`, embedded in static `g_game_state`; `struct Card` begins with the
all-float `DrawObject`). If a future hardware bisect convicts an SLP access on either, that
would make it a compiler bug, not a source alignment bug — the upstream-report trigger.

**Slice 3 — minimal repro (not yet convicted).** The isolated paired-short pattern (extracted
from `src/audio.c:326-330`) does not by itself prove a bad instruction: its SLP output
(merged `sw` via `ins`) is legal for the types involved. A repro needs the specific site the
hardware bisect convicts first; extracting patterns speculatively would not be evidence.

**Fast-math candidates (from code reading, for the slice-4 hardware bisect).** The `-Ofast`
death is at the menu→blinds transition (~frame 1063), i.e. first-executed code, not the
always-running juice/springs. Ranked: (1) the dealing ceremony in `src/screen/menu.c:273-306`
(first run at transition ticks 15–55: divisions by constants, `ease_out_cubic`, float→int
sinks); (2) `graphics_draw_rotated_quad` (`src/graphics.c:1278-1362`, called 8×/frame during
dealing; exact `angle == 0.0f` compare and `roundf` lowering are fast-math-sensitive);
(3) `anim_update` tracks first armed at the stage switch (`src/game_state.c:932,994,1029,1067`).

**Next step is slice 4 (hardware):** per-function `optimize("no-fast-math")` bisect starting
with the dealing block, then `graphics_draw_rotated_quad`, then `anim_update` — and, for SLP,
per-function SLP-off bisect over the unity report's top sites (`ui_create`, audio resample)
on a PSP-3000 with the `crash/2667-qa` harness. Until a site is convicted on hardware, no
flag relaxation is evidenced.

## Verification for the eventual fix

- The #2667 hardware bisect table re-run with the relaxed flags (all rows survive, clean exit).
- Minimal repro (slice 3) attached to the upstream report / issue before any flag is relaxed.
- `make edit-gate` on the fix commit; landing/release gates judged on the final tree.

## Slice 4 execution prep (2026-12-30, Worker B doc-only pass)

Scope note: PR #16 (merged, slices 1–3) recorded above is the baseline; no additional
site is convicted by this prep. An unrelated blank-legendary report was triaged
elsewhere as correct code/UVs with the texture absent from the owner build (missing
carray) — a build-asset gap, not a compiler miscompile; it neither implicates nor
exonerates any candidate below and must not be used as a slice-4 pass/fail signal.

### Environment prerequisites (cite, do not re-derive)

- Console: PSP-3000-class, 6.61/ARK-4 as in the original bisect (`Makefile:406-417`).
- PSPLink: matched **v4.0.1** host (`pspsh`/`usbhostfs_pc`) **and** stick plugin
  `ms0:/seplugins/psplink/psplink.prx` — see
  `docs/qa/bench-log-2026-12-29-psplink.md` Sessions 2–3 (v3.2.1 stick plugin vs
  v4.0.1 host wedged the link and zeroed debug logs; matched v4.0.1 ran
  `help`+`meminfo`+`modlist` in one session). Do not start a bisect on a skewed pair.
- Toolchain: psp-gcc 15.2.0 (`pspdev/` tarball v20261203, `scripts/check-toolchain-env.sh` → ok);
  `export PSPDEV=$PWD/pspdev` for scripts that need it.
- Shipped flags to bisect *from*: `-march=allegrex -G0 -O3 -fno-tree-vectorize
  -fno-tree-slp-vectorize` (`Makefile:425`). Test builds change **one** variable
  from a known-dying baseline (`-Ofast`+no-vectorize for fast-math; `-O2` SLP-on
  for SLP) — never bisect from the shipped flags alone, and never ship a relaxation
  from a single surviving run.

### Harness steps (exact)

The `crash/2667-qa` harness is **not in this tree**: it is a probe worktree
(scripted WARP BLINDS → CROSS with durable markers), per
`docs/changes/CHG-2667-optimization-flags-poweroff.md` ("live in the
`crash/2667-qa` worktree"). In-tree nearest equivalents (PPSSPP/host only, do
not substitute for hardware): `tests/integration/qa_case.sh`,
`tests/integration/qa_script.example.txt`,
`tests/integration/save_states/qa_scripts/`. Slice-4 run procedure:

1. Rebuild the candidate EBOOT with exactly one change (per-function attribute
   or single global flag), record `make version`, flags, and SHA in the run log.
2. Deploy to the stick; launch via the matched-PSPLink session; confirm
   `help`+`meminfo`+`modlist` answer in one session (skew check, bench log Session 3).
3. Drive the scripted WARP BLINDS → CROSS run; the durable markers / per-build
   debug log (`ms0:/PSP/GAME/PSPalatro/debug_*.log`, fetched via PSPLink `fileio`
   or USB storage) are the frame-progress evidence. `-Ofast` death was
   ~frame 1063 at menu→blinds; `-O2` SLP death was ~frame 139, first INGAME update.
4. Run ≥ the known death frame of the baseline (recommend 2× margin), then a
   clean exit. A run that dies before baseline death frame = candidate still dying.
5. Capture a golden frame at the transition (SELECT+SQUARE TGA →
   `ms0:/PSP/GAME/PSPalatro/screen.tga`, retrieved via fileio) to prove the
   dealing/INGAME frame actually rendered, not merely that the process lagged.
6. If it dies: record last log line/frame, whether markers advanced past the
   candidate's first execution, and any PSPLink exception/EPC text if the
   session surfaces it (user mode usually gives none — power-off is the signal;
   absence of EPC is expected, not a failed capture).

### Per-function bisect order

Fast-math arm (baseline `-Ofast -fno-tree-vectorize -fno-tree-slp-vectorize`, dies
~f1063 menu→blinds; add `optimize("no-fast-math")` to one function at a time):

| Rank | Function / site | Rationale |
|---|---|---|
| F1 | Dealing ceremony, `src/screen/menu.c:273-306` (loop body; `ease_out_cubic` at `:281`, def `src/ease.h:22`) | First executed at the death transition; constant divisions, `cosf`, float→int sinks are exactly what `-ffast-math` rewrites (reciprocal, flush/cmp folding). |
| F2 | `graphics_draw_rotated_quad`, `src/graphics.c:1299-1362` (exact `angle == 0.0f` at `:1303`; `roundf` ×4 at `:1338-1341`) | Called 8×/frame during dealing; equality-on-float and `roundf` lowering are fast-math-sensitive (finite-math-only assumes no NaN, may fold the compare). |
| F3 | `anim_update`, `src/anim_track.c:67` (called every frame `src/draw_core.c:1031`; `EASE_OUT_CUBIC` at `anim_track.c:88`); tracks armed at `src/game_state.c:932,994,1029,1067` | Runs always, but the stage-switch-armed tracks first execute meaningful easing at the transition. |
| F4 | Logo/title ease sites `src/screen/menu.c:156,164` and `src/screen/blinds.c:33` | Same `ease_out_cubic`/`CLAMP` shape as F1; only if F1–F3 all pass individually (then culprit is shared inlined helper, test `ease_out_cubic` itself). |

SLP arm (baseline `-O2` SLP-on, dies ~f139 first INGAME; add
`optimize("no-tree-slp-vectorize")` to one function at a time; note
`audio_update` SLP-off already saved `-O2` once, before being dropped because it
did not save `-Ofast` — that is evidence for SLP, not for fast-math):

| Rank | Function / site | Rationale |
|---|---|---|
| S1 | `audio_update` resample/mix, `src/audio.c:326-330,382-399` (`sample_t{short l,r}` `:200-202`) | Strongest prior evidence; paired short ops → `ins`+merged `sw`. Alignment-legal per slices 1–2, so a conviction = compiler bug (upstream-report trigger). |
| S2 | `ui_create` bool-pair stores, `src/ui/ui.c:91` (`expand_w/expand_h`, offsets 88/89 `src/ui.h:50ff`) | Top unity SLP-report count; runs at UI build (menu), earlier than INGAME — if S2-off alone saves `-O2`, death frame will move, which localises it. |
| S3 | `game_update_ingame_hand` paired writes, `src/screen/ingame.c:441-450` (`final_x/y`, `x/y`, `spring_vx/vy` into `DrawObject` `src/types.h:197-219`; springs `:432-433`) | Adjacent float pairs on pool `Card`s; first INGAME update is the `-O2` death point. |
| S4 | Remaining unity top SLP sites: `src/dbg_mem.c:51`, `src/ui/ui_screen.c:104,111`, `src/game_state.c:624` | Lower counts / less plausible shapes; bisect only if S1–S3 exonerated one-by-one. |

Method per candidate: cumulative-off is *not* the first pass — one function off
per build, baseline otherwise. If every single-function build still dies, switch
to cumulative-off (add functions in rank order) to find the smallest saving set,
then remove members one at a time. If cumulative-all-off still dies, the trigger
is not in the ranked set (or is in inlined code attributed to callers) — record
that and stop; do not relax flags.

### Capture / pass–fail per candidate

Capture for every build (pass or fail): build id (`make version` + flags diff),
last debug-log lines + last frame/marker, golden TGA at transition (pass only),
PSPLink session transcript, and any exception/EPC text if present.

- **PASS (candidate implicated / exonerated-as-sole-trigger):** baseline dies at
  its known frame; this one-change build passes that frame by 2×, reaches clean
  exit, and the golden frame shows the transition rendered. → Candidate is the
  trigger (for fast-math: convict; then slice 3 minimal repro from this site).
- **FAIL (candidate exonerated as sole trigger):** build still dies at/before
  baseline death frame with markers not advancing past candidate's first run.
  Record and move to next rank; do not retry same candidate with same attribute.
- **INCONCLUSIVE:** link skew (bench-log Session 2 symptoms), zero-byte log,
  device suspend, or death frame varies >±10% between repeats — fix environment
  (matched v4.0.1, awake device) and rerun; never count as pass or fail.
- Two consecutive PASS builds required before any flag relaxation is proposed,
  and slice 5 (recovery + frame-time measurement) still applies.

### SLP enumeration pass (2026-12-30, host-side, psp-gcc 15.2.0)

Method: the unity TU (`src/main.c`) compiled at `-O2` (SLP on, vectorize
off-removed) with `-fopt-info-vec-all` using the Makefile's exact compile
line (`make -n src/main.o`, `-O3`→`-O2`, both `-fno-tree-*` dropped) into
gitignored `build/2684/unity-O2.o` + report. Shipped flags unchanged.

- **191 successful SLP sites** (`optimized: basic block part vectorized`),
  mostly `width=2` (paired halfword/bool/char ops) with a `width=4` minority.
  Highest counts: `src/ui/ui.c:91` ×115 (the `expand_w/expand_h` pair in
  `ui_create`), `src/screen/blinds.c:214` ×12 (same pair), `src/screen/
  stats.c:228/235` ×6/×7 (same pair), `src/game_state.c:624` ×5 (`width=4`,
  `stage_state` int triple in `game_go_back_to_previous_stage`), plus a long
  tail across `save_run.c`, `game.c`, `ui_builders.c`, `shop.c`, `stats.c`.
  The audio resample SLP site is now at `src/audio.c:370` (`width=4`; the
  `326-330` refs above predate the gain/resample rework).
- **Alignment audit of the top/early sites — all legal by construction:**
  `expand_w/expand_h` sit at offsets 88/89 in `struct UINode` (`src/ui.h:65`)
  inside the static `g_node_pool[384]` array (`src/ui/ui_pool.c:24`), whose
  element alignment is ≥4, so the merged halfword store lands on an even
  address. `game_state.c:624`'s int triple is in the static `g_game_state`.
  Audio chunks are 4-aligned by type/section (slice 2 above). No site
  examined emits a provably misaligned widened access.
- **Fast-math code reading (F1/F2)**: the dealing loop (`menu.c:273-306`)
  and `graphics_draw_rotated_quad` (`graphics.c:1303` `angle == 0.0f`,
  `roundf` ×4 at `:1338-1341`) show no UB and no NaN-dependent logic that
  `-ffinite-math-only` would obviously corrupt; `angle` derives from
  `(1-eased)*2π` and is finite on every reachable path read. This weakens,
  but does not exonerate, the F1/F2 ranking — a miscompile need not be
  visible as source UB.
- **Conclusion: still NOT convicted.** Host-side enumeration is exhausted
  to the point of diminishing returns: the remaining step is slice 4
  (hardware per-function bisect on a PSP-3000-class console with the
  `crash/2667-qa` harness, or its manual substitute). **No flag recovery
  is evidenced**; shipped flags stay `-O3 -fno-tree-vectorize
  -fno-tree-slp-vectorize` (no fast-math). Do not relax flags on this
  pass. Blockers for slice 4 as of 2026-12-30: harness not in-tree,
  and the bench PSPLink link is electrically marginal (see
  `docs/qa/bench-log-2026-12-29-psplink.md` close-out: hub port 1-2.4
  contact) — fix cable/port before any bisect session.

## Slice 4 prep update (2027-01-02, public #63 pass)

Host-side only again — this pass had psp-gcc 15.2.0 but **no PSP hardware**,
so slice 4 itself still has not run and the shipped flags are unchanged.
What changed: the hand audits above are now one reproducible script, two
hypotheses are eliminated mechanically, two ranked candidates are
exonerated by enumeration in the current tree, and the hardware bisect
order is revised (fast-math components before functions).

**In-tree tooling (new):**

- `scripts/analyze-2667-flags.py` regenerates the four variant objects
  (shipped / `-O2`+SLP / `-O2`-noslp / `-Ofast`-noslp, built from the
  Makefile's own compile line with only the optimisation flags swapped)
  into gitignored `build/2684/` and writes `2667-flags-report.{md,json}`.
  `--selftest` drives every parser against fixtures (wired as
  `check-2667-flags` in `tests/unit/checks/2667-flags.mk`).
- `scripts/2667-bisect-build.sh <variant>` builds one slice-4 EBOOT per
  variant through the new Makefile `EXTRA_CFLAGS` append hook (last flag
  wins; `STAMP_CFLAGS` derives from `CFLAGS`, so variants rebuild through
  the stamp), copying `EBOOT.PBP` + `pspalatro.elf` + a manifest (variant,
  flags, `make version`, git HEAD, sha256) to
  `build/2667-bisect/<variant>/`. Variants: `shipped`, `o2-slp`,
  `o2-noslp`, `ofast-noslp`, and the fast-math component arms `fm-finite`
  (`-ffinite-math-only`), `fm-unsafe` (`-funsafe-math-optimizations`) and
  `fm-rest` (the remaining five `-ffast-math` components). The
  `crash/2667-qa` harness is still not in-tree; the manual substitute and
  pass/fail criteria in "Slice 4 execution prep" above still govern the
  run itself.

**Audit results (2027-01-02 run, psp-gcc 15.2.0):**

- SLP at `-O2`: **338** basic-block instances, **0** loop vectorisations;
  top sites unchanged (`src/ui/ui.c:91` ×115, `src/screen/blinds.c:214`
  ×12, `src/screen/stats.c:235/228`, `src/game_state.c:624`).
- **Misaligned-immediate scan: exactly 1 hit** in the whole `-O2`+SLP
  object — `lhu t7,2423(t3)` in `automated_event_add_booster_card`. The
  base register is computed as (partial address)+1 (`addiu t5,t5,1` then
  `addu`), so the effective offset is 2424, even. This confirms the owner
  probe by construction: no SLP widened access in the unity object carries
  a provably misaligned effective address at the encoding level GCC chose.
- **Field-offset probe** (psp-gcc `offsetof` array-size trick, same
  method as the slice-2 readelf pass): every byte/bool pair SLP merges
  starts at an even offset — `Card.rank` 140 / `enhancement` 144 /
  `debuffed` 148 (+`played_this_ante` 149, `forced_selection` 150),
  `Tag.orbital_hand` 2 with `GameState.tags` at 0x61728 (even),
  `UINode.expand_w` 88, `Texture.in_use` 0, `Font.in_use` 0.
- **`ins` exonerated more firmly:** totals shipped=71, `-O2`+SLP=124,
  `-O2`-noslp=60, `-Ofast`=71. The shipped object carries `ins` in
  `ui_draw.part.0` (per-frame draw) and `stbi__parse_png_file` /
  `stbi__load_main` (boot texture loads) — code that executes on hardware
  in the surviving build, not just dead paths (the slice-1 wording).
- **`lwl/lwr` eliminated for both arms:** identical totals *and*
  per-function sets between `-O2` SLP-on and SLP-off (lwl 63, lwr 61,
  swl 39, swr 39); shipped `-O3` carries more (85/82/38/38) and survives.
- **Volatile:** the `-O2` report carries 983 `missed: not vectorized:
  volatile type` refusals — GCC does not merge volatile accesses, so a
  merged volatile store is not the shape either.

**Candidate re-ranking from this enumeration:**

- **S3 (`game_update_ingame_hand` float pairs) exonerated in the current
  tree:** the report has no SLP template at `src/screen/ingame.c:442-450`
  (the conditional pairs are not vectorised), so there is no merged
  `swc1` there to convict. Drop S3 unless the cumulative pass revives it.
- **S4 (`dbg_mem.c:51`) gone:** the site no longer exists in that form;
  the counters are `volatile` and refused (above).
- **S1 (`audio_update`) stands but is unproven in current code:** the
  SLP site is now `src/audio.c:373` (merged `sw`, section-aligned 4) and
  the December "SLP-off on `audio_update` saved `-O2`" observation predates
  the audio rework. Note the tension: audio decode runs from the menu, so
  a fault in the resample loop must explain why death waited for the first
  INGAME update (~f139) — the hardware bisect has to re-establish S1, not
  inherit it.
- **F2 (`graphics_draw_rotated_quad`) downgraded:** shipped vs `-Ofast`
  diff for the wrapper is empty and for `.part.0` is register/scheduling
  churn only (mov/neg), no division, reciprocal, compare or `roundf`
  change. The `angle == 0.0f` at `src/graphics.c:1312` compiles the same.
- **F1 (`game_draw_splash`, the dealing loop) stands** for the unsafe-math
  arm: `div.s` −8 / `mul.s` +7 (constant-division → reciprocal rewrites)
  plus compare rewrites in exactly that function.
- **New fast-math candidate F0 — blind-select frame:** the largest
  float-mnemonic deltas shipped→`-Ofast` are `game_draw_blind_select`
  (mul −33, trunc −20) and `game_input_update_blind` (c.lt +30, bc1tl +24).
  Both first execute at the menu→blinds transition, i.e. at the recorded
  `-Ofast` death point (~f1063), which F1–F3 did not explain as directly.

**Revised slice-4 order.** Fast-math arm first bisects *components*
globally (`fm-finite` / `fm-unsafe` / `fm-rest`, 3 EBOOTs from
`2667-bisect-build.sh`): only the component that dies goes per-function,
in the order F0 (`game_draw_blind_select`, `game_input_update_blind`) →
F1 (`game_draw_splash`) → F3 (`anim_update`, delta near-nil so last).
If `fm-rest` dies, split it into its five flags the same way. SLP arm
order is now S1 (`audio_update`) → S2 (`ui_create` inlined sites + the
`expand_w/expand_h` builders) → cumulative-off over the report's top
sites; S3/S4 above are dropped unless cumulative-off is the only saver.

**Still blocked, unchanged:** no PSP-3000-class console or matched
PSPLink session in this environment, and the bench link was electrically
marginal at last report. No site is convicted, no upstream GCC report is
warranted yet (the one candidate instruction pattern is alignment-legal),
and **no flag is relaxed**: shipped flags stay `-O3 -fno-tree-vectorize
-fno-tree-slp-vectorize` (no fast-math) until a hardware bisect convicts a
site or clears a component twice.

