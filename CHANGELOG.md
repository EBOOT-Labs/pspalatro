# Changelog

All notable changes to PSPalatro are documented here.

The format is based on [Keep a Changelog](https://keepachangelog.com/),
and this project adheres to [Semantic Versioning](https://semver.org/).

---

## [Unreleased]

## [v0.17.0] — 2026-12-30

Booster-pack redesign, new EBOOT Labs boot splash, cash-out v2 reward panel,
owner-ruled shop/deck polish, a discovery-sweep fix avalanche, CI migration to
the public repo, and the first live-PSPLink hardware bench evidence. Derived
from `git log v0.16.0..v0.17.0`.

### Added
- New boot splash: the EBOOT Labs pixel boot mark eases in and dissolves into a
  centred black-and-white ASCII Jimbo typewriter. The art is embedded in the
  EBOOT (draws before archive/fonts load) and follows real loading progress, so
  it spans the boot without a black gap and fades into the game
- Cash-out rewards panel redesigned to the approved v2 wireframe: gold-coin
  payout medallion, larger ledger rows, per-source payout breakdown (blind,
  hands, interest, jokers), and updated cash-out spec
- Booster packs, redesigned to the signed-off wireframe: pick row centred
  on the **panel centre 262** (was canvas centre), flat choices for all
  pack types with the selected pack lifted −12, celestial spread, the
  owned-joker row visible inside the booster screen, and per-pack
  backdrop tints (crimson standard/buffoon, violet arcana/spectral,
  teal celestial over the dimmed felt)
- Handed-hand cards keep the C fan (angle 0°, rise 2.2) centred likewise
- Music fade-out on loss/win instead of a hard cut; near-zero music
  speed keeps a one-frame minimum (#47)
- Run-info scrollbar hugs the real panel edge (#46)
- Sort rail fill darkened so captions read (#43)
- CI on the public repo: PSP unity-TU compile job (pinned pspdev,
  object-only — derived art never reaches public runners), PPSSPP
  AppImage probe job, and a secret-gated manual golden-dispatch
  skeleton that fails loud without its secret
- Golden capture on the owner Mac proven end-to-end over SSH (secret
  route documented infeasible: 48 KB secret cap vs 54.5 MB archive;
  frames stay local per #2617)
- First live-hardware bench evidence: PSPLink v4.0.1 matched pair,
  `audio_callback_len 1024/1024` PASS (R1 log half), stock
  `clock_readback 333/166/166`, `scrshot` BMP 480×272 capture path,
  full game-dir logs fetched over USB storage
- Root README.md with build instructions, screenshot, and badges
- Community standards: LICENSE (GPLv3), CODE_OF_CONDUCT, SECURITY.md, SUPPORT.md
- Repository topics for discoverability (psp, homebrew, balatro, pspsdk, etc.)
- `make golden-status`: runtime-free preflight that reports stale golden screens
  before a sweep or re-record (#2585)
- `make status-check` / `doc-status.py --check-online`: verify the generated
  STATUS queue blocks against GitHub after closing issues; `PSP_LATRO_REF` lets
  public-sync branches check against the public mainline (#3038, #3043)
- `landing-gate --no-pixels`: explicit handoff path that keeps cold-boot markers
  and CI-state assertions while the committed pixel golden baseline is frozen
  (#2585)
- `make golden-update`: multi-screen refreshes record and verify through the
  one-boot batch capture lane; `--no-batch` keeps the per-screen path (#3041)

### Fixed
- Golden failures keep their evidence: a mismatch now retains the captured frame
  and records the bbox of the pixels that differ (#2586)
- The golden harness printed no mismatch message at all: `set -e` aborted it at the
  comparison, so `GOLDEN MISMATCH` and the could-not-audit distinction were dead
  code (#2586)
- CI pipeline: formatting check, unit tests, PSP build now pass (Issue #519)
- Asset validation: all 51 violations resolved — SVG source moved, check script adjusted (Issue #523)
- Unit test `test_ui_tree` adapted for VBOX layout refactor
- All PPSSPP launch paths now close existing PPSSPP games before launching a new one (shared `scripts/close-ppsspp.sh`); concurrent instances previously collided on the shared Memory Stick (save state, deployed EBOOT, capture paths)
- Background swirl perf: domain-warp iterations 5→3 + hoisted frame-constant rotation trig above the vertex loop (perf profile 2026-08 #1 hotspot, ~24 % of frame) — same vortex/palette/motion, ~40 % fewer VFPU trig ops per vertex

### Changed
- Shop colours (owner ruling): Next Round red, Reroll green when
  affordable; dim state unchanged
- Deck view: 6 px bottom margin (owner ruling)
- Pack opening uses the pack felt backdrop (matching boss and green felt)
  after the animated-background attempt was reverted
- Blind-chip asset cap restored to 512 px (346×512 runtime PNG) and menu music
  moved ahead of draw-texture allocation so the full texture set boots within
  the 11.5 MiB heap
- Full PSP link is green again with derived assets provisioned
  (`make worktree-assets`); legendary-joker tiles verified present in
  the derived carrays (blank legendary was a missing-carray build gap,
  code/UVs pinned correct by test)

### Fixed
- Discovery-sweep fixes (host-tested, PRs #17–#36): audio stride/NaN,
  sidebar NULL guard, check-context `--fix` removal, path-map textual
  closure, event bounds, save clamp, font/texture guards, scaler 1px
  clamp, `ui_destroy` focus purge, dbg-mem counts, texcache
  invalidation, archive fallback, facedown hint, input press-edge,
  Copy→Retry seed button, RB opens challenges, title fit, deck-view
  entry, sort fill, music fade, run-info scrollbar
- Suspend power-lock refcounted across save guard and callback (#48);
  interrupt-masked RMW + failed-callback-create guard (sweep 4)
- Tag Double no longer burned at one-slot-left/full queue (#52)
- Score hand terminator tolerates shrunk card count (#49)
- Deck-info suit/y boundary guards (#50) + NULL-card hole skips
- Shop shelf loops clamped to array bounds (#54) + buy-entry bounds
- Forged reroll fields clamped on load, reroll cost floored at $0,
  save-write counts clamped, forged shop items load unavailable,
  bind-cache invalidation discipline pinned by test
- Blind-chip citation/derivation reproducibility restored (#8 follow-up)
- Booster-pack opening: owned cards stay visible, deck pile and owned tray
  shadows render during the opening, the deck remains reachable
  (RIGHT→DECK / CROSS deck info), and revealed playing cards get a white base
  under transparent faces
- Shop navigation reaches every available item and no longer dead-ends on
  disabled or hidden entries
- Consumables and jokers no longer turn invisible after array shifts: stale
  draw events are cancelled before the shift
- Matador pays on hand-rule Boss Blind rejected hands and verifies all its
  trigger paths; The Psychic, The Eye and The Mouth now match reference
  scoring/consumption, with Cerulean Bell the sole documented hand-rule
  deviation
- Shortcut allows a one-rank gap at every step
- Boot animation ticks during archive decompression and PNG decode, and SFX
  load progress is weighted by file size so the Jimbo typewriter advances
  smoothly across the load

### Docs
- Boot sequence design reference (`docs/design/wireframes/boot-sequence.html`),
  EBOOT Labs boot mark (`eboot-labs-boot.png` / `.html`), cash-out v2 wireframe
  (`cashout-rewards.html`) and pack-background prototypes
  (`pack-open-backgrounds.html`)
- Hardware bench log (sessions 1–21): PSPLink version-skew diagnosis,
  matched v4.0.1 plugin, USB-storage harvests, perf mining
- #2684 SLP enumeration pass: 191 sites audited, none convicted —
  shipped `-O3 -fno-tree-vectorize -fno-tree-slp-vectorize` flags
  unchanged pending a hardware bisect
- Golden re-record prep + Slice C retirement prep (execution gated on
  the owner Slice B hardware look)

### Known issues
- **Perf spikes (#65–#67) only menu-baseline quantified.** Audio
  stalls: ~14–15% of frames exceed 50 ms `audio_us` on a stable
  ~7-frame cadence across 23,498 frames (cause unmeasured; ear check
  pending). Draw: menu median ~1.35 ms, no correlation with audio
  spikes. Transitions: no game-stage transition captured long enough
  for percentiles yet (first in-log transitions in session 19).
- **Golden re-records deferred.** Mac-local capture path is proven,
  but live-PSP menu captures differ from deterministic frame-120
  goldens by ~78% of pixels (animation phase) — expected, not a
  regression signal. Frames stay local per #2617; no re-record is
  indicated by current evidence.
- **PSPLink bench cable caveat.** Host kernel logs show the PSP
  disconnecting ~0.4 s after enumeration on hub port 1-2.4
  ("Cannot enable… cable is bad") — marginal cable/port contact.
  Bench rows R1–R7 remain pending a cable/port swap (known data
  cable, direct rear port) plus owner-trigger windows (power button,
  battery pull, second stick, per-screen screenshots).
- **v0.17 boot splash verified in PPSSPP only.** The EBOOT boot sequence has
  not yet been checked on PSP hardware; the card copy is ready for an owner
  check.

## [v0.14] — 2026-07-27

AI enablers, collection fixes, crash capture.

### Added
- PPSSPP crash capture pipeline for runtime testing
- Automated compile-fix retry loop (`build-with-log.sh`)
- AI enabler verification script (#708)
- Shop sell flow — visual sell prompts for owned jokers/consumables
- Redrawn shop panel textures matching the original Balatro style (4 outlined sub-bays)

### Fixed
- Collection screen: card aspect ratio in grid items, blind chips, editions icons, boss reveal timing, RNG seeding, tile carray loading from `.rodata`, seal coordinates, collection card art
- Texture corruption — 8-pixel block swizzle for all 16-bit textures (matching PSP GE expectation)
- Main menu: button order/layout per spec, focus wrap-around, dangling-pointer crash on return to menu (`g_focused_node` reset), immediate collection build
- Overlay handling: immediate hide on dismiss, baked modal panel skipped when overlay has its own background, focus border for `UI_OBJECT` types
- Settings/options/credits/stats/run_setup: compact panel redesigns and font normalization to the `FONT_ROLE` system
- Debug warp to menu while an overlay is open no longer leaves the overlay visible (#690)

### Changed
- Card atlas textures switched from ABGR4444 to ABGR1555 (memory savings)
- Menu/settings/UI revamp — compact panels, collection, stats, shop performance
- SVG assets regenerated using intrinsic SVG dimensions

## [v0.13] — 2026-07-22

Blind panel rework, baked shop textures, colour fix.

### Added
- Full SVG→PSP texture pipeline: SVG sources baked at build time (Makefile deps, texture handles, loading)
- Baked textures: 3-tier blind panels (small/big/boss), three sidebar variants (blind select, in-game, shop), shop panel with zone separators, rarity badges, CRT overlay, title logo
- Unified background colour system — original Balatro dark green felt, per-stage backgrounds (ingame=felt, shop=amber, blinds=teal)
- Animated backgrounds: spiral galaxy, pixel galaxy, cloud galaxy variants
- Credits/about screen (#308)
- `ui_reserve_children` API (#330)
- Jokers earnings line on cashout panel (#351)

### Fixed
- Shop: draw-loop triple-draw positions (#600), array overflow, stale scoring text in sidebar; sidebar now shows stat values (hands, discards, wallet, ante, round)
- Blind select: cached animated background, batched scanlines, flat UI lookup, merged focus pass
- Scorebox: centered labels, FONT_ROLE_MED fix, reroll button font
- Hands/discards titles and values: alignment, centring, overlap fixes
- Graphics: `.tex` files load from the save data path (`ms0:/PSP/SAVEDATA/PSPALATRO/`), NEAREST filtering for crisp pixel art

### Changed
- Performance: texture-batched rendering, batched hand card draws by 8BitDeck tile, single-pass shadow text (8-direction outline → 2px offset), eliminated dual-pass UI draw, dirty flags + joker hint cache
- Background system: animated background replaced by solid per-stage colors
- Blind panels: absolute positioning of child nodes matching SVG zones when baked texture is loaded

## [v0.12] — 2026-07-16

13 critical blockers fixed. First broadly playable alpha.

### Added
- Core gameplay loop: blinds, hands, discards, scoring with full poker hand detection
- 150 jokers with effects (scoring triggers, independent triggers, end-of-hand)
- Tarot, Planet, Spectral cards with full effect dispatch
- Shop system: buy/sell jokers, consumables, vouchers, booster packs
- Blind selection with 8 antes and increasing difficulty
- Boss blinds with unique mechanics
- Challenges and tags system
- Save/load: run persistence, settings, profiles, high scores
- UI framework: UINode tree with VBOX/HBOX layout, sidebar, focus navigation
- Automated event system for card animations and scoring sequences
- Title screen, main menu, credits screen
- PPSSPP emulator support via `make deploy-ppsspp`

### Fixed
- 13 critical gameplay bugs blocking full playthroughs
- Memory corruption in card rendering pipeline
- Input navigation edge cases in shop and blind select screens
- Score calculation errors with enhancement/edition/seal interactions

### Changed
- Refactored color system: ~150 raw hex values replaced with named constants
- Standardized C code style across all source files
- Unified build system with PSPSDK toolchain

### Known Issues
- Game runs at ~30 FPS (target: 60 FPS) — see Issue #496
- Several visual polish items outstanding (see Issue #463)
- Animation system needs redesign — 10+ ad-hoc approaches (see Issue #436)
- Asset textures need optimization (non-POT, 32-bit depth)
- Wiki and full documentation still in progress

---

## Template for future releases

```
## [v0.13] — YYYY-MM-DD

### Added
- 

### Fixed
- 

### Changed
- 

### Known Issues
- 
```
