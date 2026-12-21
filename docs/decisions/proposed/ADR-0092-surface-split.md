# ADR-0092: The bounded de-monolithization of planex_surface.c

## Status

Proposed (2026-12-20)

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

- **ADR-0056's retirement checker vs. this split (resolved on the
  split's own landing day, by CI)**: check_adoption_quarantine's
  LEG 1c forbade the nine retired FILE NAMES from reappearing in
  src/ — and this ADR deliberately reused all nine. The checker
  was upgraded (same round): a family file is identified by its
  two markers (`#include "surface_internal.h"` + the ADR-0092
  citation in the header comment); a name-squatter without both
  still fires the RETIREMENT VIOLATION (drill-verified both
  ways). The names came home; the tombstones stay legible.

- `px__band` is a new external symbol (was file-static). It is not in
  `planex.h` and not part of the consumer surface; the static library
  makes no visibility promise either way. If a future consumer links
  `px__band` they depend on an internal face at their own risk — the
  symbol name's double underscore marks it.
- The split files carry the monolith's banners, which speak of
  "ports src/relation.c" in the historical sense — the file named in
  the banner IS now this file. The banners stay verbatim as
  port-of-origin citations; a future cleanup may retitle them.

## Alternatives Considered

**Alternative 1: split by mechanical line count (ten ~290-line
files) instead of by the section banners.** Equal chunks would be
easier to script. Rejected: the monolith's own §1–§9 banners were
already the subsystem boundaries WITH their port-of-origin
citations — cutting anywhere else would have severed the
banner-carries-the-citation discipline and produced files with no
historical identity.

**Alternative 2: keep the monolith, add section-folders** — the
SQLite amalgamation route (one translation unit forever, generated
from fragments). Rejected for the split direction itself: the
audit's phase-2 goal was human navigation of the tree (the
2,891-line file was the tree's largest); an amalgamation mode can
be ADDED later if the performance question (SQLite's 5-10%
single-file claim) ever measures nonzero here — the family files
remain the sources of truth either way.

**Alternative 3: one commit for the whole split.** Rejected: the
audit's own risk control ("any step that fails reverts THAT step,
not the chain") requires per-leg commits, each independently
green — five legs, five verifications, five revert points.

## Refutation Criteria

1. Any leg's nm-diff shows a public symbol changed or lost (the
   split was supposed to be invisible) — refuted, revert that leg.
2. Any manifest suite / tape-battery / fuzz leg fails after a leg
   — refuted at that leg's boundary.
3. The 18-warning baseline moves (new warnings from the split
   files) — the "pure physical reorganization" claim is false.
4. A consumer's link breaks because a family file is missing from
   a build list (the baseline classic_arm find proved this class
   is real; check-build-sync + the full cmake rebuild are the
   standing guards).

## Regression Clause

Reverting this ADR restores the pre-split monolith from git
history (8985d9f^); the family files, surface_internal.h, both
build-list edits, and the baseline Makefile's CLASSIC_SRCS
extension revert together. The revert itself must keep
check-build-sync green and the 29-suite manifest green — the same
bar the split had to clear.

## CAVEATS

- `px__band` is a new external symbol (the monolith's `band()` was
  static); internal to the surface family, absent from planex.h —
  registered in Known issues.
- The family files carry the monolith's banners verbatim, which
  speak of "ports src/relation.c" in the historical sense — the
  file named in each banner IS now that file. A future cleanup
  may retitle them; verbatim-carriage was the split's own rule.
- The compile-time effect (single-file edit no longer recompiles
  eight subsystems) is observed but unbenchmarked; the SQLite
  5-10% performance question remains untested and unclaimed.

## HISTORY

- 2026-12-20: Proposed (legs 1–5 landed same day, one commit each).

## References

- `src/surface_internal.h` + the nine family files + the 43-line
  glue file (this ADR's artifact)
- The five leg commits (92cd1c6, 2ab1dfd, 8ac9d61, 5dbc657,
  4708a67) — each with its own verification record
- The repository audit (2026-12-20) §7.2 — the split order

## Paradigm Check

### P1. No layer moved: physical file reorganization inside src/; public API (planex.h) untouched, symbol set proven identical.
### P2. No new platform escape: plain C17 files, no new dependencies, no build-system dialects.
### P3. Every rung identical: both build tracks (make, cmake) carry the family; check-build-sync holds at every leg.
### P4. The invariants each have a leg: nm-diff per leg; 29-suite + battery + fuzz per leg; warning-count parity against the 8985d9f baseline build.
### P5. The trade-off is named: banner-cut vs line-count (Alt 1); split vs amalgamation (Alt 2); five legs vs one commit (Alt 3).
### P6. Falsifiable: the refutation criteria name the symbol-diff, the suite failure, and the warning drift — each with its revert point.
### P7. Claims exactly what shipped: 2891→43+9 files, symbols identical, warnings 18=18; the px__band addition and the unbenchmarked performance effect are both stated, not buried.
