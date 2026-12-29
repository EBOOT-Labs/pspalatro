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
| R1 | Audio-on init | PENDING-OWNER | debug log not retrieved; ear check pending | Relaunch: `cat` the per-build debug log via fileio, then `bench-log-report.py` |
| R2 | Power/suspend | PENDING-OWNER | needs physical POWER press + resume | Capture automatable after trigger |
| R3 | Save during power loss | PENDING-OWNER | needs battery pull at each phase | Post-boot log/file checks automatable |
| R4 | Memory-stick FAT | PENDING-OWNER | needs second stick | — |
| R5 | VRAM/framebuffer | PENDING-OWNER | no dump command in pspsh surface; in-game TGA dump needs owner trigger (SELECT+SQUARE), then retrieve via fileio and run golden compare | — |
| R6 | CPU frequency | PENDING-OWNER | `clock_readback` lives in the debug log (not retrieved); overclock variant needs settings change + reboot | Log half fully automatable on relaunch |
| R7 | Input on silicon | PENDING-OWNER | PAD readout is DEBUG-overlay only; needs screen capture or human eyes | — |

## Relaunch instruction (exact)

1. On the PSP: launch PSPalatro, keep it awake (disable auto-sleep or tap a button
   periodically — the link flapped within minutes, consistent with suspend).
2. Confirm on host: `lsusb | grep 054c` and `/tmp/usbhostfs.log` showing the connection.
3. Re-run the pty driver (`build/pspsh_driver.py` in the worktree, copied to host
   `/tmp/`): `help <category>`, `modlist`, `thstat`, `meminfo`, `ls ms0:/PSP/GAME/PSPalatro/`,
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

## Failures

| Row | Observed | Expected | Issue |
|-----|----------|----------|-------|
| — (session) | USB hostfs connect/waiting flapping; probes after `meminfo` unanswered | stable enumerate while game stays launched | relaunch per above; possibly PSP sleep timer |

## What this pass did not cover

Everything except the command surface and one `meminfo` capture. No gameplay was
driven beyond pspsh commands; no perf traces (#2922–#2924) were captured — those need
the owner play actions listed in the perf prep (transitions under logging, audio soak).
