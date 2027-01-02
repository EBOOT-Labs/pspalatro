#!/usr/bin/env bash
# 2667-bisect-build.sh — build one slice-4 hardware-bisect EBOOT variant.
#
# ex-#2667 was neutralised by flags, not root-caused (#2684, public issue
# #63): `-O2` with SLP dies at the first INGAME update and `-Ofast` without
# vectorisation dies at the menu->blinds transition on a PSP-3000, while the
# shipped `-O3 -fno-tree-vectorize -fno-tree-slp-vectorize` survives. The
# remaining step is a hardware bisect; this script builds each variant
# EBOOT (one flag change from a known baseline, via the Makefile's
# EXTRA_CFLAGS hook) with a manifest, so a run on the console can be tied to
# an exact artifact. It never deploys and never relaxes the shipped flags.
#
# Variants (EXTRA_CFLAGS appended after the shipped CFLAGS; last flag wins):
#   shipped      (none)                                  surviving control
#   o2-slp       -O2 -ftree-slp-vectorize                SLP dying baseline (~f139)
#   o2-noslp     -O2                                     SLP surviving control
#   ofast-noslp  -Ofast -fno-tree-vectorize
#                -fno-tree-slp-vectorize                 fast-math dying baseline (~f1063)
#   fm-finite    -ffinite-math-only                      fast-math component arms:
#   fm-unsafe    -funsafe-math-optimizations             bisect the components
#   fm-rest      -fno-math-errno -fno-rounding-math      globally BEFORE going
#                -fno-signaling-nans -fcx-limited-range  per-function (7 EBOOTs
#                -fexcess-precision=fast                 vs dozens of attributes)
#
# Run procedure, pass/fail criteria and the per-function order after the
# component arms: docs/plans/2684-slp-fastmath-miscompile.md, "Slice 4
# execution prep". Console + matched PSPLink v4.0.1 prerequisites are cited
# there; do not start a session on a skewed link.
#
# Usage:
#   bash scripts/2667-bisect-build.sh --list
#   bash scripts/2667-bisect-build.sh <variant>
#
# Output: build/2667-bisect/<variant>/{EBOOT.PBP,pspalatro.elf,manifest.txt}
# Exit:   0 built, 1 build failure, 2 usage / environment missing.

set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."

variant="${1:-}"
case "$variant" in
  --list|"")
    cat <<'EOF'
shipped      (none)                                  surviving control
o2-slp       -O2 -ftree-slp-vectorize                SLP dying baseline (~frame 139)
o2-noslp     -O2                                     SLP surviving control
ofast-noslp  -Ofast -fno-tree-vectorize -fno-tree-slp-vectorize
                                                     fast-math dying baseline (~frame 1063)
fm-finite    -ffinite-math-only                      fast-math component arm
fm-unsafe    -funsafe-math-optimizations             fast-math component arm
fm-rest      -fno-math-errno -fno-rounding-math -fno-signaling-nans
             -fcx-limited-range -fexcess-precision=fast
                                                     fast-math component arm (the rest)
EOF
    [ -n "$variant" ] && exit 0
    echo "usage: bash scripts/2667-bisect-build.sh <variant>" >&2
    exit 2
    ;;
esac

case "$variant" in
  shipped)     extra="" ;;
  o2-slp)      extra="-O2 -ftree-slp-vectorize" ;;
  o2-noslp)    extra="-O2" ;;
  ofast-noslp) extra="-Ofast -fno-tree-vectorize -fno-tree-slp-vectorize" ;;
  fm-finite)   extra="-ffinite-math-only" ;;
  fm-unsafe)   extra="-funsafe-math-optimizations" ;;
  fm-rest)     extra="-fno-math-errno -fno-rounding-math -fno-signaling-nans -fcx-limited-range -fexcess-precision=fast" ;;
  *) echo "2667-bisect-build: unknown variant '$variant' (try --list)" >&2; exit 2 ;;
esac

# Environment preconditions, judged the way check-toolchain-env.sh judges
# them: a missing toolchain or missing derived art is not a build failure.
if ! bash scripts/check-toolchain-env.sh | grep -q '"status":"ok"'; then
  echo "2667-bisect-build: env-missing: no PSP toolchain on PATH (psp-config); install PSPSDK / pspdev first" >&2
  exit 2
fi
if [ ! -d assets/originals/atlases ]; then
  echo "2667-bisect-build: env-missing: derived game art absent (assets/originals/atlases/); run 'make worktree-assets' first" >&2
  exit 2
fi

out="build/2667-bisect/$variant"
mkdir -p "$out"

echo "2667-bisect-build: variant=$variant EXTRA_CFLAGS='${extra:-<shipped>}'"
make EBOOT.PBP EXTRA_CFLAGS="$extra"
cp EBOOT.PBP "$out/EBOOT.PBP"
cp pspalatro.elf "$out/pspalatro.elf"

if command -v sha256sum >/dev/null 2>&1; then
  sha="$(sha256sum "$out/EBOOT.PBP" | cut -d' ' -f1)"
else
  sha="$(shasum -a 256 "$out/EBOOT.PBP" | cut -d' ' -f1)"
fi
{
  echo "variant: $variant"
  echo "EXTRA_CFLAGS: ${extra:-<none, shipped flags>}"
  echo "git_HEAD: $(git rev-parse HEAD 2>/dev/null || echo unknown)"
  echo "make_version: $(make version 2>/dev/null | tr '\n' ';' | sed 's/;*$//')"
  echo "built_utc: $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "EBOOT.PBP_sha256: $sha"
} >"$out/manifest.txt"

echo "2667-bisect-build: wrote $out/EBOOT.PBP (sha256 $sha) and $out/manifest.txt"
echo "next: deploy ONLY this EBOOT to the stick, confirm matched PSPLink v4.0.1"
echo "      (help+meminfo+modlist in one session), then run >=2x the baseline"
echo "      death frame with a golden capture at the transition. See"
echo "      docs/plans/2684-slp-fastmath-miscompile.md (Slice 4 prep)."
