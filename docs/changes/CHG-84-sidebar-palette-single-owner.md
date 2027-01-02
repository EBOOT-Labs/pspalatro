---
type: doc
status: done
area: project
tags: [chg, sidebar, docs, 84]
---

# CHG-84-sidebar-palette-single-owner

<!-- The id above is the issue this branch serves — scaffolded by
     scripts/workflow/chg-new.sh, never typed by hand. Never take the next number
     from INDEX.md: a local max+1 cannot see a sibling branch. -->

| Field | Value |
|-------|-------|
| Created | 2027-01-02 |
| Last updated | 2027-01-02 |
| Owner | build agent |

Issue: https://github.com/EBOOT-Labs/pspalatro/issues/84

## Context

The sidebar palette had competing descriptions. The shipped component path
(`sidebar_paint_art()` in `src/ui/sidebar.c`) paints from the runtime D1/G1
`COLOR_SIDEBAR_*` constants in `src/colors.h` (`COLOR_SIDEBAR_FILL #313A3D`,
`COLOR_SIDEBAR_BAND_BG #272F32`, `COLOR_SIDEBAR_FIELD #4A565A`,
`COLOR_SIDEBAR_FRAME #BFC7D5`, `COLOR_SIDEBAR_TILE #1F2527`), while
`docs/design/component-library.md` and `docs/design/specs/sidebar.md` still
described the §6.3 teal values or an `#4F6367` rail as current, `sidebar.md`
Appendix A still called the sidebar a single baked `126×272` texture, and
`tools/generate_ui_assets.py` still carried the dead §6.3 teal constants.
This is a docs-only change: no runtime colour value, asset, test or generated
data is touched.

## Approach

- Nominate `src/colors.h` (runtime D1/G1 `COLOR_SIDEBAR_*`) as the single
  sidebar palette owner in both `docs/design/component-library.md` itself
  (generator-palette intro + §2 "Sidebar panel") and
  `docs/design/specs/sidebar.md` (top banner, §4, §6.3, §7.2, §8, Appendices
  A–B), listing only hexes read from `src/colors.h` as live.
- Mark the `tools/generate_ui_assets.py` `SIDEBAR_*` teal constants and the
  baked `assets/generated/ui/sidebar/` art dead/historical in both docs;
  retirement stays with #64 Slice C. The generator, assets and `src/` are
  not edited here.
- Reframe the historical surface hexes that remain (sidebar.md §§1–3 legacy
  overlay, §6.3 sampled provenance) as explicitly not current, so no stale
  teal or `#4F6367` rail is presented as the live palette.
- Update Appendix A from the baked `126×272` texture claim to the component
  path (`sidebar_paint_art()` / `sidebar_resolve_element()`), and Appendix B
  to match.

## Tasks

- [x] Reconcile `docs/design/component-library.md` sidebar palette to the `src/colors.h` owner; mark generator teal dead.
- [x] Reconcile `docs/design/specs/sidebar.md` (§4, §6.3, §7.2, §8, Appendix A/B, top banner) to the same owner and values.
- [x] No changes under `src/`, `assets/`, `tests/` or generated UI data.

## Verification

- [x] `make check-docs` passes.
- [x] `bash scripts/check-chg-record.sh HEAD` passes (explicit `--base HEAD`
      equivalent for this Fabro checkout, which has no `github/main` ref).
- [x] `make edit-gate EDIT_GATE_ARGS="--base HEAD"` passes (docs-only; no build).

## Context sync

- [x] Yes — updated:
  - [x] `docs/design/component-library.md` (sidebar palette owner is now `src/colors.h`)
  - [x] `docs/design/specs/sidebar.md` (live palette, component path, dead baked art)
  - [x] No key-file, workflow or architecture change; `docs/README.md` frontmatter
        status markers for both edited files unchanged (`status: done`)

## Notes

The §6.3 sampled table is retained as provenance for the non-sidebar panel
surfaces (`COLOR_PANEL_*`) with an explicit "not the live sidebar palette"
preamble; its sidebar rows are superseded by §4. The main-menu tray's
`#4F6367` in `component-library.md` is the tray's `L_BLACK`, not a sidebar
colour, and is unchanged.

## See Also

- [[docs/design/specs/sidebar|Sidebar spec]]
- [[docs/design/component-library|Component Library]]
- [[docs/README|Documentation Map]]
- [[HOME|Back to Home]]
