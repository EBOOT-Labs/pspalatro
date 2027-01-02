# Security Policy

## Reporting a Vulnerability

If you discover a security vulnerability in PSPalatro, please report it privately via GitHub private vulnerability reporting:

https://github.com/EBOOT-Labs/pspalatro/security/advisories/new

**Do not** report security vulnerabilities through public GitHub issues, discussions, or pull requests, and do not disclose details publicly before a fix is available.

You should receive a response within 48 hours. If you don't, please follow up via the same private advisory.

## Scope

This security policy covers:
- The PSPalatro binary (`EBOOT.PBP`) and its source code in `src/`
- Build scripts and tooling in `scripts/` and `tests/`
- GitHub Actions workflows in `.github/workflows/` (`.github/workflows/ci.yml`, `.github/workflows/golden-dispatch.yml`)

It does **not** cover:
- The Balatro `.love` game assets (these are copyrighted and user-provided)
- Third-party toolchains (PSPSDK, libzip, etc.) — report those to their respective projects

## Supported Versions

| Version | Supported |
|---------|-----------|
| latest  | ✅ Yes |
| older   | ❌ No (use latest) |
