#!/usr/bin/env bash
# check_ci_state.sh — the CI-state verdict and its landing-gate wiring (#2589),
# driven against a stub `gh`. No network, no token, no runner.
#
# WHY THIS EXISTS
#
# `check-ci-runs.py` distinguishes RAN PASS / RAN FAIL / PENDING / NO RUNS /
# UNKNOWN, and for a week it distinguished nothing because it was never run. Wiring
# it exposed a second problem: the repository's Actions state had flipped to
# enabled (#93), so a gate asserting the old disabled state failed every branch
# for the correct state, while an empty PR check list — the workflow did not
# run, nothing judged — read like the expected state.
#
# So the state is asked directly (`actions/permissions`) and asserted. These cases
# pin both directions: the corpus says enabled, so enabled passes AND disabled
# fails with the documents to fix, and the generic `--expect disabled` logic
# still fails on an enabled repo. An unreadable API is UNKNOWN — nothing judged —
# because a merge gate must not depend on network access.
#
# Usage: check_ci_state.sh

set -u

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
CHECK="$ROOT/scripts/check-ci-runs.py"
GATE="$ROOT/scripts/gates/landing-gate.sh"

fails=0
pass() { printf 'PASS: %s\n' "$1"; }
fail() { printf 'FAIL: %s\n' "$1"; fails=$((fails + 1)); }

for f in "$CHECK" "$GATE"; do
    [ -f "$f" ] || { printf 'FATAL: missing %s\n' "$f" >&2; exit 2; }
done

WORK="$(mktemp -d "${TMPDIR:-/tmp}/ci-state-check.XXXXXX")" || exit 2
trap 'rm -rf "$WORK"' EXIT
mkdir -p "$WORK/bin"

# A stub gh: answers actions/permissions from $PERM_JSON, everything else empty.
cat > "$WORK/bin/gh" <<'STUB'
#!/usr/bin/env bash
case "$*" in
    *actions/permissions*)
        if [ "${PERM_RC:-0}" != "0" ]; then
            echo "gh: Not Found (HTTP 404)" >&2
            exit "${PERM_RC}"
        fi
        printf '%s' "${PERM_JSON}"
        exit 0
        ;;
    *) exit 0 ;;
esac
STUB
chmod +x "$WORK/bin/gh"
export PATH="$WORK/bin:$PATH"

# run <expect> — runs the check with a given permissions payload; sets RC and OUT.
run_expect() {
    OUT="$(PERM_JSON="$1" PERM_RC="${2:-0}" python3 "$CHECK" --expect "$3" --repo scotthawes/PSP-latro 2>&1)"
    RC=$?
}

run_expect '{"enabled":true}' 0 enabled
if [ "$RC" -eq 0 ]; then
    pass "enabled passes when Actions is enabled"
else
    fail "enabled should pass on {\"enabled\":true}, got rc=$RC: $OUT"
fi
case "$OUT" in
    *"runs are expected"*) pass "the pass says runs are expected on every PR, rather than a bare ok" ;;
    *) fail "the pass does not say runs are expected: $OUT" ;;
esac
case "$OUT" in
    *"nothing judged"*) pass "the pass says an empty check list is nothing judged, not pending or green" ;;
    *) fail "the pass does not distinguish empty from pending: $OUT" ;;
esac

run_expect '{"enabled":false}' 0 enabled
if [ "$RC" -eq 1 ]; then
    pass "enabled fails when Actions is disabled"
else
    fail "expected rc 1 when the state contradicts the corpus, got $RC: $OUT"
fi
case "$OUT" in
    *ci.yml*) pass "the failure names a document that is now wrong" ;;
    *) fail "the failure does not name the documents to fix: $OUT" ;;
esac

# The generic both-directions logic is retained: --expect disabled still fails
# on an enabled repo (and passes on a disabled one).
run_expect '{"enabled":true}' 0 disabled
if [ "$RC" -eq 1 ]; then
    pass "disabled fails when Actions is actually enabled"
else
    fail "expected rc 1 for --expect disabled on an enabled repo, got $RC: $OUT"
fi
case "$OUT" in
    *ci.yml*) pass "the disabled failure names a document that is now wrong" ;;
    *) fail "the disabled failure does not name the documents to fix: $OUT" ;;
esac

run_expect '{"enabled":false}' 0 disabled
if [ "$RC" -eq 0 ]; then
    pass "disabled passes when Actions is disabled"
else
    fail "expected rc 0 for --expect disabled on a disabled repo, got $RC: $OUT"
fi

run_expect '' 1 enabled
if [ "$RC" -eq 3 ]; then
    pass "an unreadable permissions payload is UNKNOWN (3), not a failure"
else
    fail "expected rc 3 on an unreadable API, got $RC: $OUT"
fi

# The default stays exactly as it was: no --expect, no runs → NO RUNS (4).
OUT="$(PERM_JSON='{"enabled":false}' python3 "$CHECK" --repo scotthawes/PSP-latro --branch some-branch 2>&1)"
RC=$?
if [ "$RC" -eq 4 ]; then
    pass "with no --expect the old verdict is unchanged (NO RUNS = 4)"
else
    fail "the default path changed: rc=$RC (expected 4): $OUT"
fi

# And the wiring: a stage that never runs is the bug this issue is about.
if grep -q -- '--expect enabled' "$GATE"; then
    pass "the landing gate asserts the CI state (--expect enabled)"
else
    fail "the landing gate does not assert the CI state"
fi
if grep -q -- '--expect disabled' "$GATE"; then
    fail "the landing gate still asserts the stale --expect disabled state"
else
    pass "the landing gate no longer asserts --expect disabled"
fi
if grep -A6 -- '--expect enabled' "$GATE" | grep -q 'C_VERDICT="skipped"'; then
    pass "the landing gate treats UNKNOWN as skipped, never as a failure"
else
    fail "the landing gate does not tolerate an UNKNOWN CI state"
fi

if [ "$fails" -ne 0 ]; then
    printf 'check-ci-state: %d case(s) failed\n' "$fails"
    exit 1
fi
printf 'check-ci-state: all cases behave\n'
