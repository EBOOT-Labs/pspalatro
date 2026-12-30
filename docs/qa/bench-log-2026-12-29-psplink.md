---
type: doc
status: done
area: project
tags: [bench, log, hardware]
---

# Hardware bench log — 2026-12-29 (PSPLink session, device dropped mid-pass)

**Current** — partial entry from the first live PSPLink session. The device
enumerated and answered shell commands, then the USB link began flapping
(connect/waiting cycles in the hostfs log) and real probes stopped answering.
Rows below mark exactly what was captured vs what remains for the relaunch.

## Run identity

| field | value |
|-------|-------|
| Device | PSP (USB 054c:01c9, PSPLink autoloaded); model/region UNKNOWN — not captured |
| Firmware | UNKNOWN — not captured |
| Memory Stick | UNKNOWN — not captured |
| Build | UNKNOWN — owner launched the installed PSPalatro; `make version` of that build not captured |
| Build flags | UNKNOWN |
| Log | not retrieved (device dropped before fileio reads) |
| Operator | agent session via host pve1 (192.168.0.169, usbhostfs_pc + pspsh pty driver) |
| Captured at | 2026-12-29 ~23:10–23:20 host time (usbhostfs log timestamps) |

## Captured evidence

pspsh command surface (verbatim `help`): categories `thread module memory fileio
debugger misc`. Working probe: `meminfo` (one full capture before the drop):

```
Memory Partitions:
1  | 0x88000000 |   3145728 |    344064 |    318464 | 000C
2  | 0x08800000 |  41943040 |  16871680 |  16810240 | 000F   <- user partition: 16.1 MiB free, max block 16,810,240 B
5  | 0x08400000 |   4194304 |   4194304 |   4194304 | 000F
8  | 0x8BF00000 |   1048576 |    697344 |    697344 | 000C
```

Game state at capture: menu (`ui_screen: built 'menu'` in shell output).
Issued but no output before the drop (inconclusive — slow vs flapping link):
`modlist`, `sysstat`, `thlist`, `thstat`, `modstat`. No screenshot/dump command
appears in the enumerated categories; the in-game SELECT+SQUARE TGA dump
(`ms0:/PSP/GAME/PSPalatro/screen.tga`) remains the framebuffer path and needs a
human trigger.

## Rows

| # | Subsystem | Verdict | Evidence | Notes |
|---|-----------|---------|----------|-------|
| R1 | Audio-on init | PASS-log-only / PENDING-OWNER (ears) | `audio_callback_len 1024/1024` PASS in _9 prefix/full/session-18/19 logs; spikes persist 14–18% of frames `audio_us`>50ms in every sample (132/928; 3,491/23,498=14.9%; 1,160/8,252=14.1%; 116/648=17.9%) with 1–4 underruns — prima facie audible-dropout evidence, cause unmeasured | Owner: ~5 min audio-on play (ideally PSPLink-disconnected), clicks/dropouts y/n; ear half is load-bearing and could convert R1 to FAIL |
| R2 | Power/suspend | PENDING-OWNER | No `suspend_cb` ever observed in any log (_2, _9 full/prefix, s18, s19) | Owner: POWER once mid-round + resume, round intact y/n, capture log |
| R3 | Save during power loss | PENDING-OWNER | No battery pull at any phase (tmp / dst→bak / tmp→dst); no `cksum_fail`/recovery evidence | Owner: pull at dst→bak first (highest risk), reboot, loaded vs recovered-from-.bak, cp log + stick files |
| R4 | Memory-stick FAT | PENDING-OWNER | Single stick only; stick type UNKNOWN | Owner: save cycle + boot on second stick (UMA vs PRO Duo), cp log |
| R5 | VRAM/framebuffer | HOLD | `scrshot` 480×272 BMP path proven; Mac compare done 3×: menu ~78% over tolerance = FAIL-as-measured but Worker A regional analysis attributes it to animation-phase delta (uncontrolled compare proves nothing either way); scoped screens have Mac frames but no captures; on-stick SELECT+SQUARE `screen.tga` never fired | Single owner action: navigate to booster/booster_hand/ingame/runinfo and `scrshot` each in one pspsh window; menu regression proof additionally needs same-condition deterministic frame-120 recapture (≤653 px), not a live scrshot. No re-record indicated |
| R6 | CPU frequency | PASS-log (stock) / PENDING-OWNER + ADJUDICATION | `clock_readback 333/166/166` (sessions 7/12/18/19) + `devstat` 0x14D=333/0xA6=166 consistent (sessions 3/8/14/17) | **Adjudication needed:** template expects 222/111/166 default → 333/333/166 OC; this device stock-reads 333/166/166 (matches neither). Owner/template decision: confirm model's stock table and amend expected default, or record 333/166/166 as stock baseline + define OC tuple. Then: OC-on readback + felt-fps/thermals |
| R7 | Input on silicon | PENDING-OWNER | No PAD readout banked; no DEBUG overlay capture (49+ menu presses in logs, no rest-state Lx/Ly/BTN) | Owner: DEBUG build, PAD at rest 30 s + full stick travel, note/photo of overlay |

Worker 2 audit summary: **0 of 7 rows closable on existing evidence** — R1/R6 log halves banked; everything remaining is an owner trigger (ears, switch, battery, second stick, navigation, OC toggle) or the R6 adjudication. Consistent with the session-10 audit.

## Relaunch instruction (exact)

1. On the PSP: launch PSPalatro, keep it awake (disable auto-sleep or tap a button
   periodically — the link flapped within minutes, consistent with suspend).
2. Confirm on host: `lsusb | grep 054c` and the host's usbhostfs log showing the connection.
3. Re-run the pty driver (`build/pspsh_driver.py` in the worktree, copied to the host's
   temp dir): `help <category>`, `modlist`, `thstat`, `meminfo`, `ls ms0:/PSP/GAME/PSPalatro/`,
   `cat` the per-build debug log, then `scripts/bench-log-report.py` on it host-side.
4. For R5: owner presses SELECT+SQUARE in-game, then retrieve `screen.tga` via fileio.

## Session 2 (same day, device re-enumerated Dev022–025)

Relaunched by owner after the first drop. One command per pspsh session
(30s drain each; shorter waits silently truncate — the link is slow, not dead).

**Captured:**
- `ver` → `PSPLink v3.2.1`.
- `modlist` → 58 modules (kernel set + ARKCompatLayer/Stargate/Legacy_Software_Loader;
  full list in session output). Game present.
- `thlist` → 30 threads, incl. `main_thread` ×2, `user_main`, `update_thread`,
  `tick_thread`, `GV`, `audiot0–3`, `PspLink`, `USBThread`, PRXShotModern workers.
- `sysstat` → `System Status: 0x00000000`, `Idle Clocks: 0xF1064C`,
  `Resume Count: 26781`, `Thread Switch: 105580`, `VFPU Switch: 1`.
- `help misc` → `scrshot`, `devstat` (model/clocks/battery), `pspver`, `power`,
  `clock`, `usbstat` all exist. `pspver`/`devstat` issued but produced no output
  before the link silenced again — retry on next window.
- `scrshot` issued once: no output, no file found host-side afterwards
  (hostfs root `/root` searched). Inconclusive — likely needs the game thread
  to cooperate or a quieter link; retry with `ls` verification in-window.

Rows unchanged (still PENDING-OWNER): R1 (log fetch + ears), R2 (physical switch),
R3 (battery pull), R4 (card swap), R5 (needs owner SELECT+SQUARE TGA or a working
`scrshot` capture), R6 (`devstat`/`clock_readback` retry), R7 (overlay/eyes).

## Exit diagnosis (USB-storage inspection, same day)

Read-only mount of the stick (owner in USB storage mode at the time) gave the
missing evidence. No game-side USB handling exists in PSPalatro (no
`sceUsb*` calls anywhere in `src/`), so the exit cannot be the game's USB code.

- **Version skew (root cause):** the stick's `seplugins/psplink/psplink.prx`
  (108,998 B, md5 `4d595b62…`) contains version string **v3.2.1** — despite its
  copy date of today 23:05. The host tools (`pspsh`, `usbhostfs_pc`, built today
  22:06 from psplinkusb **v4.0.1**) speak a newer protocol. Sessions degrade
  exactly along that seam: `help`/`meminfo` answer, heavier commands
  (`modlist`/`thlist` loops) stall, then the link flaps and the game exits.
- **Game build on stick:** `PSP/GAME/PSPALATRO/EBOOT.PBP` dated Dec 24 22:17 —
  the v0.16.0+15 release build, not a dev/RENDER_TEST build.
- **Log evidence:** the last full session log (`debug_…_2.log`, 49MB) ends with a
  clean `debug_log_shutdown` after a 68,831µs `audio_us` spike at frame 86630 —
  no `suspend_cb` events anywhere in it. Every launch since (~23:08–23:18)
  produced a **zero-byte** log (`_3`…`_9`): the game dies before the first log
  flush when the v4 host client connects to the v3.2.1 plugin.
- **Fix (owner one-step, next USB window):** replace the stick plugin with the
  matched v4.0.1 build already staged on the host at `/root/psplink.prx`
  (md5 `0dfed4b4…`, built from psplinkusb v4.0.1 with the local pspdev):
  back up the old `psplink.prx`, copy the new one to
  `ms0:/seplugins/psplink/psplink.prx`, eject, relaunch PSPalatro, and re-run
  the pspsh session (`help` + `meminfo` + `modlist` in one session, device
  still enumerated 60s later = fixed). The game-side HOME-exit callback
  (`callbacks.c`) remains the likely exit path once the link breaks — it is
  by-design behaviour, not the bug.

## Session 3 (matched v4.0.1 plugin on stick, stability proven by chief)

Stick plugin replaced with the matched v4.0.1 build (old v3.2.1 backed up
host-side as `/root/psplink-v3.2.1.bak`). One pspsh session then ran
`help`+`meminfo`+`modlist` consecutively at menu (chief-verified stability).
This session banked, one command per pspsh session:

- `thlist` → 31 threads (full list captured): game threads `main_thread` ×2,
  `user_main`, `update_thread`, `tick_thread`, `GV`, `audiot0–3`; PSPLink
  threads `PspLink`, `PspLinkIdle`, `USBThread` (the Idle thread is new in
  v4 — a plausible part of why v3.2.1 sessions wedged).
- `devstat` → `DEV1 00000002 0000014D 000000A6 00000001 00000001 00000001
  00000064 0000106C 00000018` — fields undecoded by the shell; tentatively
  0x14D=333 (cpu MHz), 0xA6=166 (bus MHz) match the log's `clock_readback`,
  0x64=100 (battery %), 0x106C=4204 (mV). Treat as raw until decoded.
- `pspver` → `Version: 6.6.0 (0x06060010)` (firmware 6.60).
- `ver` (session 2) → PSPLink v3.2.1 was the *old* plugin; v4 stick plugin
  not yet re-queried with `ver` in this session.
- `ls ms0:/PSP/GAME/PSPalatro/`, bare `ls`, `scrshot`: issued, **no output**
  within 30s each (fileio stalls in this build/session state; `scrshot`
  produced no file host-side). R5 capture remains owner-triggered TGA path.

Row updates: R6 log-half evidence exists from the Dec 24 session log
(`clock_readback 333/166/166` at boot, default clocks) — overclock variant +
felt-fps/thermals still PENDING-OWNER. R1 log-half still needs the fileio
fetch (stalls; retry next window, or read the log over USB storage as before).

## Session 4 (fileio working; device dropped after)

One multi-command session (`thstat`, then `ls`) answered both:

- `thstat` → usage only: `Usage: uid|@name` (needs a `uid` or `@threadname`
  argument; bare `thstat` is not a snapshot command in v4).
- `ls ms0:/PSP/GAME/PSPALATRO/` → **full listing worked this time**
  (session-3 `ls` stall did not reproduce). Notable entries:
  `EBOOT.PBP` 24-12-2026 22:17 (release build, matches USB-storage read),
  `debug_v9_2ba513e.log` … `_3.log` (Dec 24 sessions), older zero-byte
  candidates under `_v0.16.0+15_81dfc4e_*` from the v3-skew window.
  The current-launch log was not yet `cat`ed when the link dropped.

Remaining for next window (in order): `ls` again to find the newest
`debug_*.log`, `cat` its tail (R1 `audio_callback_len`, R6 `clock_readback`),
`thstat @main_thread` + `thstat @user_main`, `clock`, `scrshot` + `ls` verify.
R5/Slice B still needs the owner SELECT+SQUARE TGA trigger (no working pspsh
screenshot path yet) or a successful `scrshot`+verify.

## Session 5 (scrshot syntax found; device dropped before file fetch)

One session (`thstat @main_thread`, `ls ms0:/PSP/GAME/PSPALATRO/`, `scrshot`):

- `thstat @main_thread` → **no output at all** (the `@name` form parses but
  returns nothing for this thread in v4; try `thstat @user_main` or a numeric
  UID from `thlist` next window).
- `ls` full listing banked host-side (session transcript, 108 lines).
  Newest log in the dir: `debug_v0.16.0+15_81dfc4e_9.log`, 469,284 B,
  29-12-2026 23:18 (the post-fix launches _3–_8 are still zero-byte;
  _9 is the first non-empty post-fix log).
- `scrshot` bare → **`Usage: file [pri]`** — it needs a filename argument.
  Next window: `scrshot host0:/screen.tga` (or an ms0 path), then verify the
  file exists host-side. This is the R5/Slice-B capture path if it works.
- `cp ms0:…_9.log host0:/debug9.log` issued next: no output, file absent
  host-side, device dropped. `cp` therefore also did not complete; the
  R1/R6 log evidence for _9 is already partially in hand from the _2 log
  read over USB storage (audio_callback_len 1024/1024, clock_readback
  333/166/166 at boot). Re-fetch _9 next window via `cp` retry or USB storage.

Exact next-window commands, in order: `thstat @user_main`; `thstat <uid from
thlist>`; `scrshot host0:/screen.tga`; `ls host0:/`; `cp` _9 log retry;
`cat` tail if cp works.

## Session 6 (scrshot WORKS; ver confirms v4.0.1 on device)

One batched session after a warmup `ver`:

- `ver` → **PSPLink v4.0.1** (matched plugin confirmed on device).
- `scrshot host0:/screen.tga` → `frame_addr 0x4088000, frame_width 512,
  pixel_format 3 output host0:/screen.tga`; file landed host-side:
  **391,734 bytes**, also visible in `ls host0:/`. Copied to the worktree's
  gitignored `build/screen-session6.tga` for offline decode. Format decode
  (pixel_format 3 = 8888) not yet validated locally — do not treat the file
  as a verified TGA until decoded. This is the R5/Slice-B capture path.
- `thstat @user_main` → works:
  `THR1 042E5955 800040FF 00000004 088044B4 0AF80000 00040000 00000020
  00000020 00000004 00C8A17D 00000000 024C23BE` + `NAME 757365725F6D61696E`
  (hex "user_main"). Fields undecoded; raw banked.
- `cp` of the _9 log: issued after capture, no output, device dropped
  (no enumeration on the follow-up check). Log fetch still pending;
  USB-storage read of _9 remains the fallback.

Next window: decode `screen-session6.tga` host-side (R5 compare vs goldens,
Slice-B sidebar eyeball input — owner eyes still gate), retry log fetch,
`thstat` for `main_thread`/`update_thread`/`audiot0` by the `@user_main`
form that works.

## Session 7 (capture decoded; _9 log fetched — R1 PASS, R6 default readback)

- `screen.tga` verified on host (`/root/screen.tga`, 391,734 B), fetched to
  gitignored `build/screen-session7.tga`. **Pillow decode: the file is
  actually a BMP** (format BMP, mode RGB, **480×272** — native PSP game
  resolution, despite the `.tga` name and `frame_width 512` in the shell
  banner). Dominant sampled colour is a red/pink menu wash; no sidebar
  assessment is made from stats alone — owner eyeball of the decoded frame
  (gitignored `build/screen-session7.png`) remains the Slice-B gate input.
- `cp ms0:…_9.log host0:/debug9.log` **worked this time** (after warmup
  `ver`): landed at 416,434 B host-side (note: smaller than the 469,284 B
  directory listing — possibly the listing included a still-open file or
  the cp raced the game appending; treat _9 tail as possibly truncated).
  Fetched to gitignored `build/debug9.log`.
- `scripts/bench-log-report.py build/debug9.log`: 4,720 events, 928 frames
  (~15 s). **R1 PASS**: `audio_callback_len length 1024 vs expected 1024`,
  1 line, no mismatch. **R6**: `clock_readback cpu 333 / bus 166 / mem 166`
  (the script's "UNEXPECTED vs 222" is its default expectation for an
  overclock-test config; 333/166/166 is the stock boot readback, consistent
  with `devstat`). Boot: 11 init steps, 0 failures; 1 WARN, 0 ERROR; no
  save faults; no `suspend_cb` (R2 needs the physical switch).

Row updates: **R1 log-half PASS** (ear check still owner), **R6 default-half
evidenced** (overclock variant + felt/thermals still owner). R5: frame
capture path proven (`scrshot` BMP 480×272) — host golden compare against
the menu frame is the next offline step, not yet run.

## Session 8 (clock/devstat/ls; device SURVIVED the session)

Batched `ver`, `clock`, `devstat`, `ls` in one session:

- `ver` → PSPLink v4.0.1. Bare `clock` → no output (needs args; raw
  `devstat` below is the usable clock evidence in this build).
- `devstat` → `DEV1 00000002 0000014D 000000A6 00000001 00000001 00000001
  00000064 00001070 00000018`. Vs session 3: only the voltage-like field
  moved (`0x106C`→`0x1070`, 4204→4208 if mV). `0x14D`=333 and `0xA6`=166
  unchanged — consistent with the _9 log's `clock_readback 333/166/166`.
  `0x64`=100 (battery %). Still raw/undecoded by shell docs; do not over-claim.
- `_9` log now **1,533,953 B** (was 469,284 B at session 5 listing, 416,434 B
  when cp'd in session 7): the game was still appending during the cp, which
  explains the session-7 size discrepancy. The fetched copy may be a prefix
  of the final file; R1/R6 lines already in it are unaffected.
- **Device still enumerated after the session finished** (post-check
  `lsusb` present) — first session in this series to end without a drop.
  `scrshot` skipped per brief (same menu screen).

Host-side items from the brief were completed in session 7 and are not
redone: PIL decode (480×272 BMP, `build/screen-session7.png` gitignored),
`bench-log-report.py` on _9 (R1 PASS, R6 default 333/166/166).

## Offline slice (no device; R5 compare attempt + _9 rerun)

- **Device poll**: absent at poll time — `thstat` remainder skipped silently
  per brief.
- **R5 compare — blocked on fixtures, correctly**: `golden.json`'s `menu`
  entry (`sha256 544f7dd7…`, tolerance per-pixel max-channel diff **8**,
  max-diff-pixel-ratio **0.005**, frame index 120) records
  `game_build: v1_1f2c2f4 (public snapshot; frames not published)`. No
  golden frame files exist in this tree (fixture policy #2617), so
  `tests/integration/golden/compare_frames.py` has nothing to compare
  against here; the Mac capture clone holds frames locally and is the
  place this compare can run. **Not fabricated.** What is established:
  the captured screen is the **main menu** (shell `ui_screen: built 'menu'`
  at capture; 480×272 geometry matches the comparator's frame;
  capture mean RGB (125.2, 93.5, 98.5) over 130,560 px). Pixel-diff
  verdict: **PENDING-FIXTURE** (run `compare_frames.py` where frames live).
- **_9 rerun** (`bench-log-report.py` on the fetched 416,434 B prefix copy
  in gitignored `build/debug9.log`; the full 1.53 MB file was not re-fetched
  this slice): unchanged verdicts — R1 1024/1024 PASS; R6 stock
  `clock_readback 333/166/166` (script's 222 expectation is the OC-test
  config, not a failure of the stock readback); boot clean.

Row updates: **R5 PENDING-FIXTURE** (capture path proven, compare needs the
frame-holding clone); R1/R6 unchanged from session 7.

## Session 9 (thstat suite complete; Worker A R5 compare = FAIL vs golden)

Device Dev035, one batched session (`ver` warmup + four `thstat`), device
still enumerated afterwards. Raw `THR1` lines (fields undecoded):

- `@update_thread` → `THR1 042D095B 800000FF 00000004 0880C09C 0AFFF000
  00001000 00000011 00000011 00000001 00000000 00000000 0000004B`
- `@audiot0` → `THR1 042CA303 800000FF 00000004 08903250 0AFEF000 00010000
  00000012 00000012 00000004 02F4F679 00000000 00039200`
- `@tick_thread` → `THR1 0450D94F 00000000 00000004 8822A4B0 882E3600
  00000500 00000012 00000012 00000002 00000000 00000000 00000049`
- `@main_thread` → `THR1 0187B57F 00000000 00000004 8822042C 882E4800
  00008000 00000001 00000001 00000002 00000000 00000000 0016107F`
  (answers now; session 5's silence for this name did not reproduce.)

**R5 compare (Worker A, Mac clone, read-only):** menu capture
(`build/screen-session7.png`, converted RGB+alpha0 raw — conversion
verified byte-exact against golden PNG→raw) vs `menu_frame_120.raw`,
tolerance 8 / ratio 0.005: **102,253/130,560 px over tolerance,
ratio 0.783188, max_channel_diff 255, mean_abs 13.8493, bbox full-frame
→ FAIL**. This is a live-PSP capture vs the deterministic PPSSPP
frame-120 golden: evidence of timing/animation divergence, **not** a
re-record basis and not a rendering-regression verdict on its own.
Scoped screens booster/booster_hand/ingame/runinfo: frames present on
the Mac clone (hashes match `golden.json`) but **no captures exist** —
owner navigates + `scrshot` per screen; diffs not fabricated.
Rerun command (Mac clone): `python3 tests/integration/golden/compare_frames.py
--pairs "build/screen-session7-rgba0.raw:tests/integration/golden/menu_frame_120.raw"
--tolerance 8 --ratio 0.005 --screen menu`.

Worker B (#2684 slice-4 bisect prep) integrated as its own doc PR from
`agent/psp-worker-bisect-prep` (see PR list); not part of this log's rows.

## Session 10 + Workers C/D (perf quantification; row audit; no row closable yet)

Live capture (Dev036): `scrshot host0:/screen-s10.tga` landed (391,734 B,
gitignored `build/screen-session10.tga`); `meminfo` identical to sessions
1/3 (user partition free 16,871,680 B / max block 16,810,240 B). Device
survived the session again.

**Worker C — measured from the _9 prefix copy** (416,434 B of 1,533,953 B;
4,720 events, 928 `frame_end`, menu-only ~15 s):
- Frame times: `total_us` med 1,934 / max 163,187 µs; `draw_us` med 1,005 /
  max 4,710 (0/928 frames draw >16.7 ms; draw = 52% of median frame —
  #67 menu baseline); `update_us` med 92 / max 10,059.
- **#66 audio**: bimodal — 132/928 frames (14.2%) `audio_us` >50 ms on a
  ~7-frame cadence (spike medians: audio 69,534 µs, total 71,440 µs,
  update/draw at idle → spikes are audio-attributable arithmetically);
  1 `audio_underrun` (f58); callback length still 1024/1024. Same order as
  _2's isolated 68,831 µs spike, but periodic here. Cause/cadence and
  persistence without PSPLink/in gameplay: NOT yet measured.
- **#65**: not present in _9 (no transition occurred; menu only). Prior
  v4468 transition figures remain banked text, not recomputed.
- Memory: user partition 40.2% free (matches _9 `free_kb`), fragmentation
  ~60 KiB. Owner capture list for #65/#66/#67 (transition route, 10-min
  audio soak, 5 s holds on densest screens, exit-game-before-`cp`, clean
  no-PSPLink repeat) is in Worker C's report to the lead session.

**Worker D — row audit**: refreshed Rows table above. **Closable-now
rows: none** (R1 ears and R6 overclock/feel are unmet human-sense
criteria; R5's banked compare fails; R2/R3/R4/R7 never triggered).
Flagged a criteria conflict to resolve: `hardware-bench.md` R6 expects
222/111/166 default then 333 overclocked, but this device stock-reads
333/166/166 — template expectation vs device reality needs owner/template
adjudication before R6 can be marked PASS-full.

## Session 11 + Workers E/F (Slice C NO-GO verified; 2684 run-sheet ready)

Live capture (Dev037): `scrshot host0:/screen-s11.tga` landed (391,734 B,
gitignored `build/screen-session11.tga`); device still enumerated after.
No screen-change claim is made (owner navigation state unknown).

**Worker E — Slice C checklist verification vs current tree: NO-GO**
(prep ~95% accurate; no asset deletion attempted):
- All 14 sidebar PNGs, manifest entries (`assets/manifest.json:180-332`),
  generators, enum, tests and script refs still exist as the prep lists;
  every named make target/script in the verification sequence exists.
- Two prep defects: `src/draw_core.c` lines drifted +2 (load now `:561`,
  reload `:1290`, from post-prep commit `062f49aa` blind-chip #8 — the only
  post-prep commit touching listed files); and the prep **omits
  `shop_info_118x100`** (`sidebar.h:12`, `draw_gameplay.c:572`,
  manifest `:389`, generator `:186`) — dead like the other 13 but never
  dispositioned; unwiring `g_shop_tex_names[]` wholesale would orphan it.
- Blockers: Slice B eyeball verdict still unrecorded; full-14 vs bg-only
  scope decision still open; `shop_info` gap. No new code blockers.

**Worker F — #2684 slice-4 run-sheet fire-ready** (draft in worker
worktree `.chief-report.md`; PR #75 merge pending):
- Pre-flight (enumeration, plugin md5 `0dfed4b4…`, `ver`=v4.0.1, usbhostfs,
  toolchain, skew check, rollback EBOOT staged); baselines per Makefile
  (`-Ofast` arm dies ~f1063, `-O2` SLP-on arm ~f139); one
  `optimize(...)` toggle per candidate F1–F4/S1–S4 with PASS (≥2× death
  frame + clean exit + rendered scrshot) / FAIL / INCONCLUSIVE criteria.
- Per-run capture: `scrshot host0:/screen-<CAND>.tga`, `thstat @user_main`,
  `cp` newest `debug_*.log` only after game exit. Blockers stated:
  `crash/2667-qa` not in-tree (manual New Run→blind→CROSS substitute;
  RENDER_TEST/QA builds are smoke-only); device model/firmware still
  unconfirmed in this log (`pspver` gave 6.6.0 in session 3; model text
  not captured — do not assert PSP-3000 until captured).

## Independent verification reruns (Workers W1/W2, 2026-12-30)

- **W1 (Mac R5 compare rerun)**: menu capture vs `menu_frame_120.raw`
  reproduced **exactly** — 102,253/130,560 px over tolerance, ratio
  0.783188, mean_abs 13.8493, max 255, full-frame bbox, FAIL; conversion
  byte-verified again (golden PNG→RGBA0 == golden raw, 0 differing bytes);
  all five scoped `.raw` frames present and sha256-match `golden.json`.
  No delta vs session 9. No commits from the Mac clone.
- **W2 (perf parse rerun)**: every Worker C number **MATCH** — total med
  1,934/max 163,187 µs; audio spikes 132/928 (14.22%, gaps 7×112/8×16/
  6×2/2×1); spike medians audio 69,534/total 71,440 µs; update med 92/
  max 10,059; draw med 1,005/max 4,710, 0/928 >16.7 ms; 1 underrun f58;
  callback 1024/1024; no transition events (#65 absent). Added: draw_work
  steady-state 208 quads/27 batches/30 binds; memory cross-check —
  `free_kb 16476/max_block_kb 16416` in-log matches `meminfo` to <300 B,
  fragmentation exactly 60.00 KiB, no growth over 928 frames. No deltas.

## Follow-through wave (Workers A/B, 2026-12-30): R5 verdict + perf table

**Worker A — R5 diff characterization.** Rerun reproduced exactly
(102,253/130,560 px, ratio 0.783188, FAIL; conversion byte-verified).
Regional split of over-tolerance pixels: row thirds 0.840/0.846/0.663,
halves 0.788/0.779, corners 0.766–0.853, flat-background pixels 48% over,
signed mean Δ only +2.9/−1.4/−2.1 per channel, best shift (0,0).
Discriminators: not a capture artifact (exact conversion, alpha Δ=0,
all permutations worse); not localized asset/text divergence (corners
as bad as centre, no tint shift). **Verdict: animation-phase delta —
expected live-vs-golden difference, not regression evidence**; equally,
the uncontrolled comparison proves nothing either way. Proof of
regression requires a same-condition recapture (deterministic
frame-120 dump, same build) at ≤0.5% over tolerance (≤653 px).

**Worker B — perf table from the _9 prefix** (416,434 B of 1,533,953 B;
928 frames, menu-only; all prior numbers cross-checked, no deltas
beyond draw-median rounding):

| Field (µs) | Overall med/p95/max | Spike frames (132) | Normal (796) |
|---|---|---|---|
| total | 1934/72849/163187 | 71429/79393/163187 | 1880/9094/22937 |
| audio | 78/70625/162243 | 69529/76703/162243 | 78/6822/11117 |
| update | 92/5547/10059 | 79/760/7308 | 92/5734/10059 |
| draw | 1004/1403/4710 | 998/1408/1534 | 1005/1403/4710 |
| input | 604/698/814 | 21/23/167 | 606/700/814 |

- **#66**: spikes never consecutive; cadence med 7 frames (gaps 7×112/
  8×16). If persisted at 60 fps: ~8.6 stalls/s × ~70 ms → effective
  rate collapses toward the spike-frame `fps` field median 14.0.
- **#67**: draw identical on spike vs normal frames → draw does not
  contribute to frame spikes (menu steady state). Top draw frame
  (#928, 4710 µs) is the prefix's last frame — truncation suspect.
- **#65**: no transition event in prefix; top `update_us` frames are
  run-wide (f16–f906), not boot artefacts; `update_us` is bimodal
  (60 frames >1000 µs, all >5000). Proving fields for a future
  transition capture listed in Worker B's report.
- **Memory**: flat — `free_kb` 16476 at every sample f59–899, slope 0.

Device poll this window: no enumeration (parked; cable/port remedy from
the close-out section still applies before any further live capture).

## Session 12 (USB-storage harvest, 2026-12-30): full _9 log retrieved

Read-only stick mount via host (no writes; unmounted clean afterwards,
device still enumerated):

- **Plugin swap persisted**: `seplugins/psplink/psplink.prx` md5
  `0dfed4b479bf84eb87f7f3987a435c55` — the matched v4.0.1 build.
- **`screen.tga` absent on stick**: the SELECT+SQUARE in-game dump was
  never triggered; all banked captures arrived via pspsh `scrshot` to
  host0. R5 trigger evidence: negative.
- **Newest log is still `_9`, now 10,858,578 B (2026-12-30 12:07)** —
  the same launch file kept appending across sessions 8–12 (the earlier
  469 KB → 416 KB → 1.53 MB sizes were snapshots of one growing file).
  Fetched whole to gitignored `build/debug9-full.log`.
- `bench-log-report.py` on the full log: **118,793 events, 23,498
  frames (~392 s)**. R1 log-half re-confirmed at 25× the prefix sample
  (`audio_callback_len 1024/1024`, 1 line); R6 stock readback unchanged
  (333/166/166); boot 13 init steps, 0 failures, 0 ERROR, 4 WARN.
- New full-log stats: audio spikes persist — **3,491/23,498 frames
  (14.9%) `audio_us` >50 ms**, `audio_underrun` ×4 (all 4 WARN lines).
  `screen`/`snapshot` samples (392): **stage 0 throughout** — the whole
  392 s was menu; no transition (#65 still unmeasured), 49 input
  presses (menu navigation during pspsh sessions).

Rows: R1/R6 unchanged in verdict, now evidenced on the full log rather
than the prefix. No row moves to closable (see session-10 audit).

## Session 13 (R5 official compare, Mac clone): s6/s7/s10/s11 all ~78% FAIL

Official `compare_frames.py` on the Mac frame-holding clone (tolerance 8,
ratio 0.005), captures converted to raw RGBA8888 alpha=0 (conversion
byte-verified in earlier sessions), results written only to the Mac
clone's gitignored `build/` — no fixtures touched or committed:

| Capture | px over tol / 130,560 | ratio | mean_abs | verdict |
|---|---|---|---|---|
| screen-session6 (BMP) | 102,253 | 0.783188 | 13.8493 | FAIL |
| screen-session7 (PNG) | 102,253 | 0.783188 | 13.8493 | FAIL |
| screen-session10 (BMP) | 101,620 | 0.778339 | 11.8782 | FAIL |
| screen-session11 (BMP) | 101,559 | 0.777872 | 11.9033 | FAIL |

s6 and s7 are the *same capture file* (identical md5 `f350885e…`) decoded
two ways — identical results confirm decode equivalence. s10/s11 (later
menu scrshots) land within 0.6 pp of s6/s7: the ~78% figure is a stable
property of live-menu-vs-deterministic-frame-120 comparison, consistent
with the Worker A phase-delta verdict (session 11 wave). Scoped screens
(booster:9, booster_hand:14, ingame:2, runinfo:8): **HOLD** — frames
exist on the Mac clone but no captures exist; owner navigates + `scrshot`
per screen. No re-record is indicated by this evidence; documenting the
owner commands only: on Mac, `make golden-update GOLDEN_UPDATE_ARGS='--screens "menu:0 ..."'`
per `tests/integration/golden/README.md` **iff** a same-condition
deterministic recapture is ever commissioned — not recommended on
live-capture evidence alone.

## Session 14 (remaining thstat complete; _9 size discrepancy flagged)

Batched session after usbhostfs restart (`Connected to device`), device
still enumerated afterwards. Raw `THR1` lines:

- `@GV` → `THR1 04504531 00000000 00000004 882290A8 882E4400 00000800
  00000020 00000020 00000002 00000000 00000000 0000C715`
- `@audiot1` → `THR1 042AF90B 800000FF 00000004 08903250 0AFDF000 00010000
  00000012 00000012 00000004 02F4F679 00000000 0002080A`
- `@audiot2` → `THR1 042D7311 800000FF 00000004 08903250 0AFCF000 00010000
  00000012 00000012 00000004 02F4F679 00000000 00029A4A`
- `@audiot3` → `THR1 00CABC17 800000FF 00000004 08903250 0AF70000 00010000
  00000012 00000012 00000004 02F4F679 00000000 0003A254`

That completes the game-thread `thstat` set (user_main, main_thread,
update_thread, tick_thread, GV, audiot0–3 across sessions 6/9/14).
Bare `clock` again produced no output; the following line is `devstat`:
`DEV1 00000002 0000014D 000000A6 00000001 00000001 00000000 00000064
00001040 00000019` — vs session 8: field 6 `1→0`, voltage-like field
`0x1070→0x1040`, last field `0x18→0x19`. Raw/undecoded; no claim beyond
the 333/166 clock fields being unchanged.

**_9 size discrepancy (unresolved, recorded verbatim):** the session-12
USB-storage mount showed `_9` at 10,858,578 B dated 2026-12-30 12:07;
this pspsh `ls` shows `_9` at **3,584,239 B dated 29-12-2026 23:18**.
Same filename, incompatible size/date. Possible causes (stick swap,
PSPLink fileio stale view, hostfs caching) are not discriminated by
available evidence — flagged for the next window; do not merge the two
numbers. No `ui_screen` line appeared in this session's output, so the
current screen for the s14 scrshot (391,734 B, gitignored
`build/screen-session14.tga`) is not identified from shell evidence.

Human rows unchanged: R2/R3/R4/R7 PENDING-OWNER.

## Session 15 (flapping link — partial, both attempts died)

Device Dev061 enumerated but the bridge cycled Connected/waiting
(marginal cable contact per the close-out diagnosis). Two attempts,
both dead:

- Attempt 1 (`clock`, `devstat`, `ls`, `scrshot`): commands echoed,
  **no outputs at all**; no `screen-s15.tga` host-side. Device still
  enumerated at session end.
- Attempt 2 (`devstat`, `scrshot`): same — echoes only, no output, no
  capture file. Link too marginal for even a two-command batch.

Nothing captured this window; _9 discrepancy (session 14) unresolved.
No further retries per window instructions. Human rows unchanged.

## Session 16 (cable reseated by owner — still resetting)

Owner reseated/plugged the cable and relaunched. Result: enumerated
(Dev062, hostfs `Connected`), batched session (`ver`, `devstat`, `ls`,
`scrshot`) echoed commands but produced **no device output and no
capture file**. Host `dmesg` shows the pattern persists at the same
hub port:

```
usb 1-2.4: New USB device found ... Product: "PSP" Type B   (t=172553.9)
usb 1-2.4: reset high-speed USB device number 62             (t=172564.9, +11 s)
usb 1-2.4: reset high-speed USB device number 62             (t=172565.1)
usb 1-2.4: reset high-speed USB device number 62             (t=172565.4)
```

Reseating at the same hub port (1-2.4) did not fix it. Remaining
remedy per the close-out checklist: different known-good **data**
cable and/or a **direct rear port bypassing the VIA hub**, then the
10 s-clean-enumeration stability criterion before any pspsh session.

## Session 17 (blocked before device contact: host SSH key missing)

Chief verified Dev062 enumerated, but this session could not reach the
host at all: `~/.ssh/id_ed25519_github` is **absent** in the agent
environment (`~/.ssh/` recreated with only `known_hosts`; no ssh-agent,
no key found on disk), so `ssh root@192.168.0.169` fails at
authentication before any pspsh work. No commands were issued to the
device; nothing captured. This is an environment/access regression,
not a device or cable data point — sessions 15–16 cable evidence
stands separately.

To resume: restore the host-authorized key to
`~/.ssh/id_ed25519_github` (or re-authorize this environment's key on
pve1), then re-run the session-14 batch shape. The `_9` size
discrepancy (session 14) remains unresolved.

## Session 18 (USB-storage harvest #2: new menu-only log; no screen.tga)

Owner sequence: launched PSPalatro (PSPLink Type-B enumerated, then
disconnected), played briefly, exited to XMB, selected USB Connection.
Harvest via read-only mount (clean unmount, device remained enumerated
afterwards). Host SSH auth worked from this session.

- **`screen.tga` still absent** — SELECT+SQUARE was not triggered during
  this play window either. R5 on-stick trigger evidence remains negative;
  all captures remain pspsh `scrshot` to host0.
- **Newest log: `_9` again, now 3,760,863 B (2026-12-30 13:39)** — smaller
  than the 10,858,578 B harvested in session 12. The file appears to have
  been truncated/restarted by a later boot under the same name (the
  session-14 pspsh view, 3,584,239 B, is consistent with this lineage,
  while the session-12 harvest's 11 MB copy — preserved in gitignored
  `build/debug9-full.log` — may reflect a different stick state or a
  same-name rotation the naming scheme does not discriminate). Recorded
  as unresolved-but-contained: both copies are banked locally.
- Analysis of the new log (41,721 events, **8,252 frames ~138 s**):
  `bench-log-report.py` — R1 `audio_callback_len 1024/1024` PASS again,
  R6 stock 333/166/166, boot 12 steps 0 failures, 0 ERROR. Parse:
  audio spikes **1,160/8,252 (14.1%)** (same ~14–15% band as full _9),
  1 underrun, **stage 0 in all 138 screen samples, 0 stage changes** —
  menu-only again; no transition/shop window (#65 still unmeasured),
  no suspend events.

Rows unchanged. Next window needs an actual run start (menu → blinds →
hand/shop) inside one launch for #65, plus SELECT+SQUARE at a
gameplay moment for the on-stick `screen.tga`.

## Session 19 (USB harvest #3: first stage transitions in log)

Owner relaunched, played briefly (first window this series to leave the
menu in-log), exited to XMB → USB Connection. Read-only harvest, clean
unmount, device still enumerated after.

- `_9` now **305,734 B (2026-12-30 13:46)** — the file restarts/shrinks
  across launches (10.86 MB @s12 → 3.76 MB @s18 → 0.31 MB now); each
  launch's copy is banked in gitignored `build/` before the next
  overwrites it. The s12 full log (23,498 frames) remains the largest
  banked sample.
- New log: 3,433 events, **648 frames (~11 s)**. R1 `audio_callback_len
  1024/1024` PASS; R6 stock 333/166/166 (report's 222 expectation is
  the OC-test default). Audio spikes **116/648 (17.9%)**, 2 underruns
  in this short window — spike rate at/above the banked 14–15% band.
- **Stage samples: MENU(0)×7, BLINDS(1)×3, stage-2×8** — first
  non-menu evidence in any harvested log: the menu→blinds→run
  transition executed. Too brief (648 frames) for #65 percentiles;
  the perf-mining subagent's by-stage table (running) will quantify
  what this window allows.
- `screen.tga` still absent on stick (SELECT+SQUARE not triggered).

Rows unchanged pending worker drafts (perf mining + R-row audit both
running; integration as session 20).

## Session 20 (perf mining, full _9 log: 23,498 frames)

Read-only mining of gitignored `build/debug9-full.log` (session-12
harvest; 118,793 events). All prior banked numbers cross-check MATCH
(callback 1024/1024, stock 333/166/166, memory flat). New findings:

- **Prefix ≠ full log launch:** `debug9.log` (416 KB) is NOT a prefix of
  `debug9-full.log` — first-event `t` differs by 42,433,079 (≈11.8 h),
  first-frame values differ, first-928 spike counts differ (132 vs 157).
  They are different launches; prefix stats (draw med 1004.5 µs) need
  not match full-log values (draw med 1353 µs) — cross-run difference,
  not a within-log trend.
- **#65 by sub-stage (stage 0 only; zero game-stage transitions):**
  menu sub-stage switches ARE present — splash→default (~f240), run
  setup, options, settings (8 press-driven + splash auto). Per-bucket
  `update_us` med/p95/max: splash(240f) 90/5463/9550; menu-default
  (22,684f) 95/5650/150991; run-setup(429f) 180/6342/79633;
  options(50f) 94/5593/6526; settings(95f) 94/14490/384565.
  Largest updates cluster in settings f3220–3243 (376–385 ms) —
  menu-navigation spikes, not game transitions. **#65 game-transition
  measurement remains unpopulated** (session 19's 648-frame log has
  the first stage samples but is far too short for percentiles).
- **#66 cadence confirmed stable, no drift:** 3,491/23,498 spikes
  (14.86%); gaps: 7×2397, 8×406, 6×351, 5×120, 4×128, 3×80, ≤2×8
  (prefix's "never consecutive" does NOT hold full-log: 6 gap-1 pairs,
  clustered f2597–3245). Halves 15.02% vs 14.69%; quarters
  14.64–15.34% — stable. Underruns all 4: f58/run424, f2638/run2,
  f3238/run11, f3298/run10 (none itself a spike frame). Spike-frame
  `fps` field median 13.83 vs normal 441.89.
- **#67 draw:** overall med 1353/p95 1643/p99 2086/max 10270 µs,
  0/23,498 >16.7 ms. By sub-stage draw med: splash 663, menu-default
  1351, run-setup 1999, options 1946.5, settings 4290 µs (settings
  draw_work 760 quads/106 batches/103 binds vs menu steady
  217/28/30). Correlation draw↔audio: none (Pearson 0.0024; top-10
  draw overlap 2/10 vs 1.486 chance, p=0.45).
- **Memory:** `free_kb` 16476 and `max_block_kb` 16416 at all 391
  samples — slope exactly 0, fragmentation exactly 60 KiB throughout.

## Session 21 (storage re-harvest: no new data)

Re-harvested during a continued storage-mode window (Dev073): plugin
md5 `0dfed4b4…` re-verified persisted; newest log is the same `_9`
(305,734 B, 2026-12-30 13:46) as session 19 — md5
`5b573decec475b82c0ff8937b7d30abf` **byte-identical** to the s19 copy.
No launch occurred between the s19 harvest and this one (device stayed
in USB mode); `screen.tga` still absent. Analysis therefore unchanged
from sessions 19–20; no re-run needed. Clean unmount; device remained
enumerated afterwards.

## Session 22 (EBOOT install attempt: stick unreachable, block device never forms)

Fresh current-main EBOOT built (main `59aec08f`; 11,048,036 B, sha256
`e159b564…`, md5 `db838a439efe884fbba3ea2ec6c8936a`, staged in worktree
`build/EBOOT-install.PBP` + host `/root/EBOOT-install.PBP`). Install
sequence against the stick in USB storage mode:

- Backup taken and verified: host `/root/psp-backup-20261230-140003/
  EBOOT.PBP` md5 `07d16911096e7629599b0b66a1af064f` == stick's old EBOOT.
- Replacement `cp` + `sync` issued, but the verify read found
  **EBOOT.PBP missing on the stick** and the device dropped mid-window.
- Owner replugged (new hub port **1-2.2**, Dev096); two mount-retry
  loops (RO and RW, ~4 min total) **never mounted**: kernel binds
  usb-storage then resets the device every ~20 s
  (`reset high-speed USB device number 96`) before any `/dev/sd*`
  block node appears in `lsblk`. Failure evidence banked in session
  transcript; no writes landed this window.

**Stick EBOOT state is UNKNOWN** (complete, truncated, or missing —
the interrupted copy cannot be distinguished until a mount succeeds).
Safe assets: old EBOOT backed up on host (hash-verified), new EBOOT
staged on host + worktree (hash-verified), owner saves/data untouched
by any successful write. Next attempt needs a link that stays up:
direct rear port (not hub 1-2.2/1-2.4), known data cable, device
enumerated with `/dev/sda` visible in `lsblk` for 10 s+ — then mount,
inspect, restore-or-install, md5-verify, clean unmount.

## Session 23 (repair attempt: block device never forms)

Owner replugged (rear-port attempt; host still paths via 1-2.2) and
re-entered USB mode twice. Auth OK. Pattern across ~15 min: device
Dev096 `054c:02d2` present, usb-storage binds, then kernel resets it
every ~21 s (`reset high-speed USB device number 96`); a sysfs
`authorized` toggle forced a re-bind and SCSI rescans were issued —
**no `/dev/sd*` node ever appeared** (`lsblk` shows only nvme), so no
mount, no read, no write this window. A 50-iteration mount-watch loop
expired unmounted; final dmesg tail shows the reset cadence continuing
at 178818–178881 with no READ CAPACITY completion.

Stick EBOOT state remains **unknown** (session 22's interrupted copy).
Backups intact host-side (old EBOOT `07d16911…`, new build staged
`e159b564…`). Next attempt: PSP-side USB-mode toggle (exit to XMB,
re-select USB Connection) was advised; if resets persist, suspect the
cable/PSP USB transceiver path rather than the hub (both hub ports
1-2.4 and 1-2.2, and a claimed rear port, show the same reset cadence
once bound).

## Session 24 (persistent install loop exhausted: 150 attempts, 0 mounts)

Owner-directed persistent retry: a detached host script
(`/root/install-loop.sh`, log `/root/install-loop.log`) looped up to
150 attempts (~25 min from 14:28 GMT): on any `/dev/sd*1` appearance,
mount RW, copy staged EBOOT via `EBOOT.PBP.new` + rename-over, sync,
md5-verify on stick (target `db838a43…`), clean unmount. Staged file
hash-verified on host before launch (sha256 `e159b564…` =
worktree `build/EBOOT-install.PBP`).

**Result: EXHAUSTED — zero mounts in 150 attempts.** The block device
never formed in any attempt (device renumbered 096→097 during the
window, usb-storage binds followed by `reset high-speed USB device`
on hub port 1-2.2, final state `USB disconnect` with nothing
enumerated). No SUCCESS is claimed; **no write to the stick has ever
landed** in sessions 22–24. Stick EBOOT state remains unknown from
session 22's interrupted copy. Old-EBOOT backup intact at host
`/root/psp-backup-20261230-140003/` (not overwritten, per instruction).

The failure is now firmly below the filesystem layer: the PSP's USB
mass-storage enumeration stalls between usb-storage bind and SCSI
READ CAPACITY on this host/hub/cable combination, while the same
host mounted the same stick successfully in sessions 12 and 18–19
earlier today. Discriminators for the owner: different cable,
different host port (true rear, not hub), or another host — the
install completes in seconds once `/dev/sda1` appears.

## Session 25 (parked: no enumeration in ~25 min poll)

Host SSH auth OK (`pve1`). Polled `lsusb` for `054c` (either mode) at
~20 s cadence for ~25 min: **never enumerated**. Last kernel USB
activity remains the session-24 disconnect (180135). Nothing to
harvest or capture. Parked per instructions.

Relaunch instruction for next window: connect PSP (direct rear port
preferred, known data cable), either launch PSPalatro (PSPLink mode)
or select USB Connection in XMB (storage mode), leave plugged in and
awake — harvests/captures resume the moment `054c` appears.

## Session 26 (parked: cable swap to rear port, still no enumeration)

Owner swapped to a direct rear port and relaunched PSPalatro during
this window. Polled `lsusb` for `054c` (either mode) every ~15 s for
~25 min (host commands bounded with host-side `timeout` per the
pve1-overload note; load itself measured low, 0.39–1.33): **never
enumerated**. Kernel tail evidence: zero new USB activity — last
`usb 1-2.2` lines remain the session-24 resets/disconnect
(180049–180135); the only recent dmesg is unrelated VM networking.
The PSP has not appeared on the bus at all since session 24, on
either hub port or the claimed rear port — pointing upstream of the
hub theory (cable, PSP USB connector/transceiver, or PSP not
actually entering USB/PSPLink mode). Parked; bench log and chief
gates updated. Stick EBOOT state remains unknown (session 22); the
install completes in seconds once enumeration + block device appear.

## Session 27 (parked: no enumeration in ~25 min, either mode)

Owner launched PSPalatro during this window. Auth OK (host-side
`timeout`-bounded probes). Polled `lsusb` for `054c` (01c9 PSPLink,
then either mode on re-check) every ~15 s for ~25 min: **never
enumerated**. Kernel tail unchanged — last USB lines remain session
24's `usb 1-2.2` resets/disconnect (180049–180135); no new USB
activity at all. Same signature as session 26: the PSP is not
reaching the bus in either mode since session 24. Parked.

## Session 28 (parked: third consecutive no-enumeration window)

~25 min poll (either mode, ~15 s cadence, bounded probes; load low
0.48): never enumerated. Kernel tail still ends at session 24's
`usb 1-2.2` disconnect (180135) — the PSP has not appeared on the bus
since the install-attempt window (sessions 26–28, three windows).
Parked; no usbhostfs restart was needed (nothing to serve).

## Failures

| Row | Observed | Expected | Issue |
|-----|----------|----------|-------|
| — (session) | USB hostfs connect/waiting flapping; probes after `meminfo` unanswered | stable enumerate while game stays launched | relaunch per above; possibly PSP sleep timer |

## What this pass did not cover

Everything except the command surface and one `meminfo` capture. No gameplay was
driven beyond pspsh commands; no perf traces (#2922–#2924) were captured — those need
the owner play actions listed in the perf prep (transitions under logging, audio soak).
