# #2667/#2684 (public #63): the SLP/fast-math elimination audits in
# scripts/analyze-2667-flags.py, driven against fixtures so they prove their
# verdicts without a PSP toolchain or hardware. The full audit (variant
# compiles at shipped/-O2+SLP/-O2-noslp/-Ofast) is manual:
# `python3 scripts/analyze-2667-flags.py` writes build/2684/2667-flags-report.
check-2667-flags:
	@python3 ../../scripts/analyze-2667-flags.py --selftest
	@bash ../../scripts/2667-bisect-build.sh --list >/dev/null
