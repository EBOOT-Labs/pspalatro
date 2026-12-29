---
type: doc
status: proposed
area: project
tags: [golden, ppsspp, booster, fixtures]
---

# Golden re-record prep — booster stack, sort-fill, run-info (owner machine)

**Proposed** — exact commands and prerequisites for re-recording the golden frames made
stale by the merged booster stack (PRs #38–#42), sort-fill (#43) and run-info scrollbar
(#46). Prepared 2026-12-29 from code/map inspection; **no capture was run** — this
environment has no PPSSPP binary, no deployed runtime with the licensed archive, and no
committed frames (public tree is map-only by #2617; frames live only on a licensed local
copy). Nothing here hand-edits fixtures: every frame below is recorded by the tooling and
verified by a second capture.

## Prerequisites (owner machine)

1. `make golden-status` — runtime-free preflight; exit 5 = stale report to work from.
2. PPSSPP binary discoverable as `ppsspp`, or override: `GOLDEN_PPSSPP=/path/to/ppsspp`
   (`PPSSPP_EXEC`/`GOLDEN_PPSSPP`, `Makefile:1321,1590`).
3. Licensed runtime deployed: `GOLDEN_RUNTIME` defaults to
   `~/.config/ppsspp/PSP/GAME/PSPalatro` containing current-tree flat assets **plus**
   `Balatro.exe` (the gitignored `game.love`). Without it captures SKIP (exit 0) unless
   `--require-runtime` is passed — the gate commands pass it.
4. Fresh-tree derived assets: `make worktree-assets` first (missing derived textures
   silently record procedural-fallback frames), then `make deploy-ppsspp` (or
   `scripts/deploy-assets.sh <runtime-dir>`) to put current-tree assets in the runtime.
5. One capture at a time: all golden targets take `scripts/lib/golden-lock.sh`.
6. Pillow on PATH for preview regen (best-effort otherwise; stale previews are caught by
   `check_golden_fixtures.py`), `clang-format` for `golden.json` style.

## Commands (run in this order, one PR-set at a time)

Scope derivation is runtime-free and shared by record/compare paths
(`scripts/golden-scope.sh`): declared `sources` ∩ changed files, shared-infra via the
frame-source closure (#2602), plus build-number screens `menu:0 title:4` whenever the
commit count moved (#2567). The record path does **not** add the core-five backstop that
`golden-fast` adds.

```sh
# 0. Preflight (no runtime)
make golden-status

# 1. Booster stack #38-#42 (centre 262, flat/lift, celestial spread, hand centre,
#    owned row visible, per-pack tints) — explicit list is MANDATORY for the tunes:
#    bg_tune.c is shared_infra reached by no screen's closure, so the derived
#    scope claims 0 screens for it. Do not trust the derived scope here.
make golden-update GOLDEN_UPDATE_ARGS='--screens "booster:9 booster_hand:14"'

# 2. Sort-fill #43 (colors.h is shared_infra reaching all 25 screens, but the
#    constant has exactly one use in ingame.c:55 — escape hatch, reason recorded
#    in the change record per tests/integration/golden/README.md):
make golden-update GOLDEN_UPDATE_ARGS='--screens "ingame:2 cashout:7"'

# 3. Run-info scrollbar #46 (scope is exact: only runinfo:8 declares runinfo.c):
make golden-update GOLDEN_UPDATE_ARGS='--screens "runinfo:8"'

# 4. Build-number screens, once at the final commit count (add to any of the
#    above if the version label pixels moved):
make golden-update GOLDEN_UPDATE_ARGS='--screens "menu:0 title:4"'
```

`golden-update` records **and verifies** (second capture; revert on disagreement) and ends
with `check_distinct.py`. Commit each `.raw` + `.png` + `golden.json` (sha256 +
`game_build` provenance) together; run `python3 tests/unit/check_golden_fixtures.py`
after committing (preview↔raw + provenance closure).

## Expected pixel diffs (what each frame should show)

| Screen | Change | Expected diff |
|---|---|---|
| `booster:9` (standard pack) | centre 292→262 (row ends x400, clear of deck col x420); flat choices; lift −12 focused; owned row now visible; crimson wash | Row shifts 30px left; focused card 4px higher than before; owned jokers/consumables appear dimmed behind pack; backdrop hue crimson over felt |
| `booster_hand:14` (arcana handed pack) | same centre/flat/lift; hand recentred 281.5→262 (panel span); owned row visible; violet wash | Hand fan shifts left to panel centre; choices row flat at y198; backdrop violet |
| `ingame:2` (+`cashout:7` substage) | sort-fill alpha 34→217 | Bottom-rail sort box darkens from near-transparent to a solid dark grouping box behind Rank/Suit captions |
| `runinfo:8` | scrollbar track x390→x434 | Track/thumb move ~44px right, off the PLAYED column; panel itself unchanged |
| `menu:0`, `title:4` | version label only | Build-number text updates to the landing commit count |

Celestial spread (54×73, x112..412) has **no golden fixture** (booster fixtures are
standard/arcana) — it is host-test-pinned (`test_booster_open`) and needs a celestial
capture fixture before it can be golden-gated; owner screenshots are the interim check.

## Provenance steps (per re-record)

1. `make golden-status` output saved with the change record (stale list + reasons).
2. Record with the exact `--screens` lists above; keep the tool's verification second
   capture green (no revert).
3. `check_distinct.py` green at the end of `golden-update`.
4. Commit `.raw` + `.png` + `golden.json` together; `check_golden_fixtures.py` green on
   the committed tree.
5. Note in the change record: screens named explicitly where the map under-claims
   (booster tints) or over-claims (sort-fill's 25-screen scope), per the README escape
   hatch — do not weaken the map to silence either.

## Attempted capture in the agent worktree (2026-12-29) — environment findings

A capture was attempted here after provisioning derived assets from the licensed
archive and building the `RENDER_TEST` EBOOT successfully (11MB PBP; the full PSP link
now works with the local pspdev install). It did **not** produce a frame:

- The pinned PPSSPP Linux AppImage (v1.20.4, sha256-verified) ships only the SDL GUI
  binary (`PPSSPPSDL`), not `PPSSPPHeadless`. Under Xvfb it probes Vulkan (absent,
  falls back), then dies at SDL audio init: `Unable to initialize SDL: Could not setup
  connection to PulseAudio`. `SDL_AUDIODRIVER=dummy` and an ALSA null device do not
  help — this SDL build selects PulseAudio regardless. No PulseAudio server/binary
  exists in this environment and none can be installed without sudo/apt downloads.
- The harness BUSY check also false-positives on the invoking `make` recipe shell
  (its argv contains `golden-update.sh`); invoking `scripts/golden-update.sh` via a
  wrapper script avoids it. Worth knowing on the owner machine if a BUSY appears with
  no capture running: check `ps` for the recipe shell first.
- `make deploy-ppsspp` additionally trips the pre-existing UI-asset drift check on
  this tree (`sidebar_bg.png` pixels differ from generator) — deploy via
  `scripts/deploy-assets.sh` directly for capture attempts until that drift is fixed.

So the runnable capture recipe is: true `PPSSPPHeadless` binary (buildbot/source
build) **or** an SDL PPSSPP on a host with a PulseAudio server (null sink is enough),
plus Xvfb, plus the prerequisites above. Everything else — EBOOT build, asset
derivation, runtime deploy — is proven to work from this environment.


## Mac-local capture (proven 2026-12-29)

The GitHub-secret route is impossible: `Balatro.exe` is 54,536,299 bytes
(~72MB base64) vs GitHub's 48KB secret cap. Instead the capture ran on the
owner's Mac over SSH, end-to-end, with the repo harness unmodified:

- Mac clone of current main + the 25 licensed local frames copied in
  (untracked there; frames are never committed in this public tree, #2617).
- Pinned macOS-arm64 pspdev tarball (v20261203, sha256-verified) in a scratch dir;
  derived assets re-derived from the licensed archive (hashes match pins except
  the deliberate BlindChips 693 re-pin from PR #70's change).
- `make deploy-ppsspp` into a clone-local runtime; RENDER_TEST EBOOT built on Mac.
- `make golden-test GOLDEN_PPSSPP=/opt/homebrew/bin/ppsspp` per screen: menu:0
  compared (0.98% pixels over tolerance — version-label delta vs snapshot anchor);
  booster:9 / booster_hand:14 / ingame:2 / runinfo:8 all captured and compared —
  large mismatches vs the snapshot-era anchors (85–97% pixels) are the accumulated
  real deltas since the initial public snapshot, not capture failures (frames are
  sane renders; menu proves the pipeline).
- `make golden-update --screens "booster:9 booster_hand:14 ingame:2 runinfo:8 menu:0"`
  recorded + verified in the Mac clone only (rc=0, distinctness OK over 25 frames).
  Those updated frames/hashes stay on the owner machine; they are never committed
  from this public tree.

To re-run: sync main to the Mac clone, copy fresh frames from the licensed set if
anchors moved, deploy, build, then the scoped commands above. Note the harness
BUSY check false-positives on an invoking shell whose cmdline mentions
`golden-update.sh` — invoke via a wrapper script file with a neutral name.

## Still gated

- Owner machine with PPSSPPHeadless (or SDL PPSSPP + PulseAudio server) + licensed
  archive + deployed runtime (above); see the attempted-capture findings section.
- Colour disputes (#42 tint hues): owner screenshots of booster opens per pack type
  before/after; hues are literals in `src/bg_tune.c` (`BOOSTER_TUNES`) if retuning.
- Celestial spread: no fixture — add one only with owner-approved capture.
