---
type: doc
status: done
area: project
tags: [install, psp, beginners]
---

# Installing PSPalatro on a real PSP

**Current** — a plain-English walkthrough. No programming knowledge assumed.

> **The short version:** there is no ready-made download to copy to your PSP yet.
> You build the game on a computer (Mac or Linux, a few commands), then copy
> one folder to your memory card — exactly like other PSP homebrew. The whole
> thing takes about 15 minutes once the toolchain is installed.

## What you need

1. **A PSP with custom firmware (CFW)** that can run homebrew — the same setup
   you used for Vice City / NFS Underground 2. (Tested on a PSP-3000, firmware
   6.61, ARK-4.) If your other homebrew shows up under **Game → Memory Stick**,
   you are ready.
2. **Your own copy of Balatro** (Steam etc.). This project ships no Balatro
   art, audio or code — legally it cannot. The build extracts the card art
   from *your* copy's `game.love` file, and the game needs that file on the
   card to boot. You do **not** share or upload it anywhere.
3. **A Mac or Linux computer** with a terminal, plus `git`, Python 3.11+ and
   the PSP toolchain (`pspdev`). Windows users: use WSL2 or a Mac/Linux box —
   the build commands below are written for those.
4. **Your PSP memory card** readable on the computer (card reader, or USB
   mode from the PSP).

## Step 1 — install the toolchain (once only)

macOS:

```bash
brew install pspdev/pspdev/pspdev
psp-gcc --version   # should print a version, not an error
```

Linux: install pspdev per <https://pspdev.github.io/> (the Docker image
`pspdev/pspdev` also works if you build inside it — see
[`pspsdk/building.md`](pspsdk/building.md)).

```bash
python3 --version               # 3.11 or newer
python3 -c "import PIL"         # prints nothing if Pillow is installed
pip3 install Pillow             # if the line above errored
```

## Step 2 — get the code and your Balatro art

```bash
git clone https://github.com/EBOOT-Labs/pspalatro.git
cd pspalatro
mkdir -p "Balatro V0.11"
cp /path/to/your/game.love "Balatro V0.11/game.love"
```

Not sure where `game.love` is? On Steam it lives in the Balatro install
folder (right-click Balatro → Manage → Browse local files). It is the one
file named `game.love`. You can also skip the copy and point at it later:

```bash
make assets-from-game LOVE_ARCHIVE=/path/to/game.love
```

Then build once, so every later step has something to copy:

```bash
make assets-from-game    # only needed the first time; extracts 20 art files
make EBOOT.PBP
```

If `make EBOOT.PBP` stops and names a missing step, do that step and re-run —
it never fails silently deeper in the build.

## Step 3 — copy it to your memory card (one command)

Plug the card in, find where your computer mounts it, then:

```bash
# macOS example — replace LOGIK with your card's name in Finder
make deploy PSP_GAME_DIR=/Volumes/LOGIK/PSP/GAME/PSPalatro

# Linux example
make deploy PSP_GAME_DIR=/media/$USER/<CARD>/PSP/GAME/PSPalatro
```

That copies everything the game needs into one folder,
`PSP/GAME/PSPalatro/` on the card: `EBOOT.PBP` (the game), `Balatro.exe`
(your `game.love`, renamed — the game cannot boot without it), the fonts and
the textures. Copying just `EBOOT.PBP` on its own will **not** work.

Do this from a normal clone (as in Step 2), not a linked worktree: the folder
name `PSPalatro` is compiled into the build, so the folder on the card must
be named exactly `PSPalatro`.

## Step 4 — play

1. Eject the card properly (or disconnect USB) and put it back in the PSP.
2. On the PSP: **Game → Memory Stick → PSPalatro**, press **X**.
3. First run is the same as Balatro on any platform: new run, pick a blind,
   play hands. Controls are on screen; **HOME** (the PSP button) exits.

## Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| Not listed under Game → Memory Stick | Folder not at `PSP/GAME/PSPalatro`, or no CFW homebrew support | Re-run Step 3 and check the folder name; confirm your other homebrew still launches |
| Red/black screen at start, stops at `archive_open` | `Balatro.exe` missing beside `EBOOT.PBP` | Re-run Step 3 — it must warn-free copy your `game.love`; check `Balatro V0.11/game.love` exists |
| `psp-gcc: command not found` | Toolchain not installed / not on PATH | Redo Step 1, open a fresh terminal |
| Build stops naming `assets-from-game` | First-time art extraction not done | Run `make assets-from-game` (Step 2) |
| Crashes in PPSSPP but you want the PSP | Known: this build is verified in the PPSSPP emulator and on host tests; the full real-hardware pass is still open (see [`STATUS.md`](STATUS.md)) | Report it with your PSP model + firmware — that is exactly the missing evidence (#1063) |

Still stuck? Open an issue with: your PSP model and firmware, your computer
OS, and the exact error text from Step 2/3. "It doesn't work" alone can't be
debugged.

## See also

- [`project/WORKFLOWS.md`](project/WORKFLOWS.md) — every build/test command
- [`pspsdk/building.md`](pspsdk/building.md) — toolchain and build reference
- [`STATUS.md`](STATUS.md) — where the port stands, hardware pass included
- [[docs/README|Documentation Map]]
