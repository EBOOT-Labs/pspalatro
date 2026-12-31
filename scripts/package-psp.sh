#!/usr/bin/env bash
# package-psp.sh — one ready-to-copy PSPalatro folder (zip) for memory cards.
#
# For non-technical players the ideal install is: download one zip, unzip it,
# drop the folder on the card, add one file (their own game.love renamed to
# Balatro.exe — the game cannot boot without it, and the archive itself is
# never distributed by this project). That is what this script produces:
# build/PSPalatro-<version>.zip containing a single PSPalatro/ folder.
#
#   bash scripts/package-psp.sh                 # build (make deploy) + zip
#   bash scripts/package-psp.sh --from-dir DIR  # zip an already-deployed DIR
#
# Files nothing loads are stripped from the zip (they stay in a normal
# `make deploy`, so PPSSPP/golden runs are unchanged):
#   rounded_rect*.png          drawn procedurally in memory, files unused
#   felt_*.png, splash_square.png  only the palettised .t8 twins are loaded
#   font_3x6.*                 the loaded 3x6 font is font_atarismall.*
#   eboot_icon.png, eboot_bg.png   already embedded inside EBOOT.PBP at build
#   shop_panel.png, sidebar_blind_select.png, sidebar_ingame.png,
#   sidebar_shop.png           retired bakes — only sidebar_bg.png loads
#   settings.ini               the game reads/writes its own in the save dir
#   chips.png                  loaded from inside Balatro.exe in a normal
#                              build; only CARD_VISUAL_TEST reads the loose file
#   every manifest role=carray PNG (atlases, sidebar tiles, shop panels):
#                              baked into EBOOT.PBP .rodata and loaded from
#                              there first (graphics_load_texture_by_key);
#                              the loose copy is only a fallback/hot-reload
#                              source, derived from assets/manifest.json
# Balatro.exe (the renamed game.love) is removed if present and replaced by
# PUT-YOUR-GAME.LOVE-HERE.txt — never ship the licensed archive itself.
set -euo pipefail

ROOT=$(git rev-parse --show-toplevel 2>/dev/null) || { echo "package-psp: not inside a checkout" >&2; exit 2; }
cd "$ROOT"

FROM_DIR=""
case "${1:-}" in
  "") ;;
  --from-dir) FROM_DIR="${2:-}"; [ -n "$FROM_DIR" ] || { echo "package-psp: --from-dir needs a directory" >&2; exit 2; } ;;
  *) echo "usage: scripts/package-psp.sh [--from-dir DIR]" >&2; exit 2 ;;
esac

VERSION=$(git rev-list --count HEAD 2>/dev/null || echo dev)
STAGE="build/package/PSPalatro"
ZIP="build/PSPalatro-v${VERSION}.zip"

rm -rf build/package
mkdir -p "$STAGE"
if [ -n "$FROM_DIR" ]; then
  cp -R "$FROM_DIR"/. "$STAGE"/
else
  make deploy PSP_GAME_DIR="$ROOT/$STAGE" >/tmp/package-psp-deploy.log 2>&1 \
    || { tail -5 /tmp/package-psp-deploy.log >&2; echo "package-psp: deploy failed (see /tmp/package-psp-deploy.log)" >&2; exit 1; }
fi

[ -f "$STAGE/EBOOT.PBP" ] || { echo "package-psp: FAILED — no EBOOT.PBP in $STAGE" >&2; exit 1; }
[ ! -f "$STAGE/anim_frames.bin" ] || { echo "package-psp: FAILED — anim_frames.bin must not ship (OOM)" >&2; exit 1; }

# Strip files nothing loads, and the licensed archive itself.
rm -f "$STAGE"/rounded_rect.png "$STAGE"/rounded_rect_border.png "$STAGE"/rounded_rect_white.png \
      "$STAGE"/felt_paint.png "$STAGE"/splash_square.png "$STAGE"/felt_boss.png "$STAGE"/felt_pack.png \
      "$STAGE"/font_3x6.fnt "$STAGE"/font_3x6.png "$STAGE"/Balatro.exe \
      "$STAGE"/eboot_icon.png "$STAGE"/eboot_bg.png \
      "$STAGE"/shop_panel.png "$STAGE"/sidebar_blind_select.png \
      "$STAGE"/sidebar_ingame.png "$STAGE"/sidebar_shop.png \
      "$STAGE"/settings.ini "$STAGE"/chips.png
# Strip carray-role PNGs (baked into the EBOOT; see header).
python3 - <<'PY'
import json, pathlib
stage = pathlib.Path("build/package/PSPalatro")
manifest = json.load(open("assets/manifest.json"))["textures"]
for t in manifest:
    if t.get("role") == "carray":
        for f in stage.rglob(pathlib.Path(t["src"]).name):
            f.unlink()
PY

cat > "$STAGE/PUT-YOUR-GAME.LOVE-HERE.txt" <<'TXT'
Almost done — one file to add:
Copy your own Balatro "game.love" into this folder and rename it to:
    Balatro.exe
(not "Balatro.exe.exe" — turn on file extensions if unsure.)
Then copy this whole PSPalatro folder to your PSP memory card at PSP/GAME/
and launch it from Game > Memory Stick. See docs/install-psp.md.
TXT

rm -f "$ZIP"
python3 - "$ZIP" <<'PY' || { echo "package-psp: FAILED — zip failed" >&2; exit 1; }
import sys, zipfile, pathlib
zip_path, root = pathlib.Path(sys.argv[1]), pathlib.Path("build/package")
with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED) as z:
    for p in sorted(root.rglob("*")):
        if p.is_file():
            z.write(p, p.relative_to(root))
PY

echo "package-psp: $ZIP ($(du -h "$ZIP" | cut -f1))"
echo "  folder: PSPalatro/ — players add their game.love as Balatro.exe, then copy to PSP/GAME/"
