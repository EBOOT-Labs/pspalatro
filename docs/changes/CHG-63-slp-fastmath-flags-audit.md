---
type: doc
status: done
area: project
tags: [chg, compiler, psp-gcc, slp, fast-math, 63]
---

# CHG-63-slp-fastmath-flags-audit

| Field | Value |
|-------|-------|
| Created | 2027-01-02 |
| Last updated | 2027-01-02 |
| Owner | build agent |

Issue: https://github.com/EBOOT-Labs/pspalatro/issues/63

## Context

The shipped PSP flags (`-O3 -fno-tree-vectorize -fno-tree-slp-vectorize`,
no fast-math) are a workaround for ex-private #2667: on a PSP-3000,
`-O2` with SLP on died at the first INGAME update and `-Ofast` without
vectorisation died at the menu→blinds transition (bisect table in
`docs/changes/CHG-2667-optimization-flags-poweroff.md`). Public #63
(ex-private #2684) asks for the faulty instruction/function, an upstream
report if it is a compiler bug, and flag recovery as far as evidence
allows. Slices 1–3 are recorded in
`docs/plans/2684-slp-fastmath-miscompile.md`: the SLP report was inspected
by hand, both suspect buffers proved 4-aligned, and the isolated SLP
pattern was legal — but the reports lived in a gitignored `build/2684/`
of a dead worktree, and the remaining slice-4 hardware bisect had no
in-tree harness.

## Approach

- `scripts/analyze-2667-flags.py` regenerates the four variant objects
  from the Makefile's own compile line (only optimisation flags swapped)
  and audits them mechanically: SLP site counts, a whole-object scan for
  widened accesses with misaligned immediates, `ins` inventory per build,
  `lwl/lwr/swl/swr` set equality SLP-on vs SLP-off, volatile refusals in
  the vectoriser report, and float-mnemonic deltas shipped→`-Ofast`. It
  writes `build/2684/2667-flags-report.{md,json}` and changes nothing in
  the tree. `--selftest` drives every parser against fixtures.
- `scripts/2667-bisect-build.sh` builds one slice-4 EBOOT variant per
  invocation through a new Makefile `EXTRA_CFLAGS` append hook (last flag
  wins; the flag stamp derives from `CFLAGS`, so variants rebuild through
  the stamp). Variants cover the two dying baselines, their surviving
  controls, and three fast-math component arms (`fm-finite`, `fm-unsafe`,
  `fm-rest`), each with a manifest (flags, `make version`, git HEAD,
  sha256) under `build/2667-bisect/<variant>/`. It never deploys.
- The plan doc gains a dated slice-4-prep update with the audit numbers,
  candidate eliminations/re-ranking in the current tree, and the revised
  hardware order (fast-math components globally before per-function).
- **No shipped flag changes and no source changes.** No site is convicted
  host-side, so no upstream report is warranted and no flag is relaxed;
  slice 4 still needs PSP hardware (see Notes).

## Tasks

- [x] Add `scripts/analyze-2667-flags.py` with fixture selftest; wire
      `check-2667-flags` via `tests/unit/checks/2667-flags.mk` so the
      pooled check phase runs it.
- [x] Add the `EXTRA_CFLAGS` hook to the Makefile beside the shipped
      `CFLAGS`, with the #2667 comment pointing at the two scripts.
- [x] Add `scripts/2667-bisect-build.sh` (variant table, toolchain/art
      preconditions judged env-missing, manifest with EBOOT sha256).
- [x] Record the 2027-01-02 audit and revised bisect order in
      `docs/plans/2684-slp-fastmath-miscompile.md`.
- [ ] Slice 4 on hardware: component bisect, then per-function bisect in
      the recorded order; only a twice-passing site/component may relax a
      flag (blocked here — no console/PSPLink session in this environment).

## Verification

- [x] `python3 scripts/analyze-2667-flags.py --selftest` passes (6 cases:
      misaligned scan, `ins` inventory, unaligned-sequence counts, vec
      report stats x2, float-delta ranking).
- [x] Full audit run (psp-gcc 15.2.0): 338 SLP basic-block instances, 0
      loop vectorisations, 983 volatile refusals; exactly 1
      misaligned-immediate widened access (`lhu t7,2423(t3)` in
      `automated_event_add_booster_card`, folds even through its +1 base
      register); `ins` totals 71/124/60/71 (shipped/`-O2`+SLP/`-O2`-noslp/
      `-Ofast`); `lwl/lwr/swl/swr` sets identical SLP on/off at `-O2`.
- [x] `bash scripts/2667-bisect-build.sh o2-noslp` builds an EBOOT.PBP
      end-to-end with manifest + sha256 (the compile line shows the
      appended `-O2` after the shipped `-O3`).
- [x] `make -C tests/unit check-2667-flags` passes and the target appears
      in the derived check-phase pool (`gen_check_targets.sh --phase`).
- [x] `make edit-gate` passes on this tree.
- [ ] Hardware slice 4 (above) — the only remaining acceptance item;
      it cannot run in a host-only environment.

## Context sync

- [x] No — no key file, workflow command or architecture change. The
  shipped flags quoted in `docs/project/CONTEXT.md` and `AGENTS.md` are
  unchanged (still `-O3 -fno-tree-vectorize -fno-tree-slp-vectorize`);
  the new scripts are recorded in the #2684 plan, which `docs/README.md`
  already indexes.

## Notes

- The audit's one misaligned-immediate hit is the known false shape: the
  compiler computed the base as (address)+1 and compensated in the
  immediate (2423+1=2424), the same fold the December owner probe noted
  for this function. Field-offset probes with psp-gcc (`Card.rank` 140,
  `enhancement` 144, `debuffed` 148; `Tag.orbital_hand` 2 on an even
  `GameState.tags`; `UINode.expand_w` 88) show every byte pair SLP merges
  starts even.
- Two mechanisms this pass eliminates rather than suspects: `lwl/lwr`
  sets do not move with SLP at `-O2`, and the surviving shipped object
  executes `ins` on hardware (`ui_draw.part.0` every frame,
  `stbi__parse_png_file` at boot), so neither instruction class is the
  trigger by itself.
- Candidate changes against the December ranking, all from the current
  tree's report: `game_update_ingame_hand` has no SLP site any more (S3
  exonerated by enumeration), the `dbg_mem.c` site is gone behind
  `volatile` refusals (S4), `graphics_draw_rotated_quad` has no
  fast-math codegen delta (F2 downgraded), and the largest fast-math
  deltas sit in `game_draw_blind_select` / `game_input_update_blind`
  (new F0, first executed at the recorded `-Ofast` death transition).
- The `o2-noslp` sanity EBOOT was built in this container after touching
  the prebuilt (gitignored) `assets/generated/svg-out/eboot_icon.png` /
  `eboot_bg.png` so the absent local SVG converter was not invoked; no
  tracked file changed. On a machine with `rsvg-convert` the script
  needs no such step.

## See Also

- [[docs/plans/2684-slp-fastmath-miscompile|Plan #2684]]
- [[docs/changes/CHG-2667-optimization-flags-poweroff|CHG-2667]]
- [[docs/README|Documentation Map]]
- [[HOME|Back to Home]]
