# ADR-0092: The bounded de-monolithization of planex_surface.c

- **Status**: Proposed
- **Date**: 2026-12-20
- **Supersedes**: none (executes the audit roadmap's phase 2)
- **Related**: ADR-0055 (the v6-backed surface, whose port created the monolith), ADR-0056 (the tape kernel), ADR-0061a (the MANIFEST discipline), the repository audit's §7.2 (the split order)

## Context

The repository audit (2026-12-20) found `src/planex_surface.c` at 2,891
lines carrying nine subsystems — the largest file in the tree, the
"god file" the audit's phase-2 roadmap ordered split. The monolith's
own section banners (§1–§9) each cite the historical file the section
ported from (relation.c, estimate.c, closure.c, perception.c, undo.c,
feedback.c, interaction.c, hit.c, layout.c — the nine files ADR-0056's
kernel port had folded in). The split order came from the audit's 7.2:
leaf subsystems first (no internal dependencies), then the
observer-coupled strata (estimate/derived), last the mutually
cross-referencing core (closure/undo/perception — which in fact proved
section-local).

The audit's acceptance bar, adopted verbatim: every leg lands with the
full battery green (29 manifest suites, 108-law tape battery, the fuzz
campaign, check-examples) and the linked symbol set unchanged — the
split is a pure physical reorganization, invisible to every consumer.

## Decision

Split `planex_surface.c` into the nine family files its own banners
name, in five legs, one commit each, each leg independently verified
before the next:

1. **Leg 1** — the leaves: `feedback.c` (§6, 373 ln), `interaction.c`
   (§7, 312 ln), `layout.c` (§9, 179 ln). New `src/surface_internal.h`
   holds the family's shared plumbing: the band factory `px__band()`
   (was the monolith's `static band()`) and the `px_strdup` shim.
2. **Leg 2** — `hit.c` (§8, 441 ln).
3. **Leg 3** — the audit's "wait on these": `perception.c` (§4,
   281 ln), `undo.c` (§5, 242 ln).
4. **Leg 4** — the observer tangle: `estimate.c` (§2, 515 ln, the
   largest family), `closure.c` (§3, 305 ln).
5. **Leg 5** — `relation.c` (§1, 206 ln); `planex_surface.c` remains
   as a 43-line glue file owning exactly what the family shares and no
   subsystem may own: the process-global band and the teardown face.

What travels with each section: its banner (the port-of-origin
citation), verbatim. What bridges the files: `surface_internal.h`,
whose declarations are the cross-section faces the monolith already
had as public symbols but never in `planex.h` —
`px__perception_clear_cache` / `px__perception_interpret_and_discard`
(§4's cache discipline, consumed by §6), `px__estimate_is_live` (§2's
liveness probe, consumed by §5), `px__edges_each` (§1's edge walk,
consumed by §8), `px__band` (the factory). §2→§4's invoke-on-set
keeps the in-body `extern` declaration the monolith used, carried
over verbatim — not promoted to the header, per minimal-touch.

Both build lists (Makefile `CORE_SRCS`, CMakeLists `CORE_SOURCES`)
grow the new files in the same commit as each split — the
check-build-sync gate holds throughout.

## Verification (the audit's bar, per leg)

- Manifest 29/29 through the make track, x11 backend, under Xvfb.
- 108-law tape battery green (`make BACKEND=headless tape-battery`).
- Fuzz campaign: `fuzz_edit_visual` 20,000 iterations, ASan+UBSan
  clean, all invariants hold.
- `check-examples`: 20 PASS (output drift gate).
- cmake track: clean rebuild, `test_slice_calibration`,
  `test_v5_differential` (the MASTER GATE), v5c render suites green.
- Symbols: the 157 public text symbols of the monolith's object are
  IDENTICAL across the split (nm-diff clean on every leg). The single
  addition, `px__band`, is the family's internal factory — declared in
  `surface_internal.h`, absent from `planex.h`.
- Warnings: 18 in the pre-split baseline, 18 after (all pre-existing,
  in untouched files); the header's `px_strdup` became `static
  inline` after the out-of-line static produced 18 unused-function
  warnings in files that never strdup.

## Consequences

- The largest file in the tree is now 515 lines (estimate.c); the
  average family file is ~317. `planex_surface.c` at 43 lines is pure
  glue.
- Unit compile time drops (one file's edit no longer recompiles eight
  other subsystems' object code); the audit's SQLite single-file
  performance note remains untested and unclaimed.
- The audit's phase-2 item "CI blind spot" was already closed by
  ADR-0091's X11 make-track gate; this ADR closes the remaining
  phase-2 item (the god file). Phase 3 (deprecation registry,
  deprecation-cycle table) remains open.

## Known issues

- `px__band` is a new external symbol (was file-static). It is not in
  `planex.h` and not part of the consumer surface; the static library
  makes no visibility promise either way. If a future consumer links
  `px__band` they depend on an internal face at their own risk — the
  symbol name's double underscore marks it.
- The split files carry the monolith's banners, which speak of
  "ports src/relation.c" in the historical sense — the file named in
  the banner IS now this file. The banners stay verbatim as
  port-of-origin citations; a future cleanup may retitle them.

## HISTORY

- 2026-12-20: Proposed (legs 1–5 landed same day, one commit each).
