# ADR-0085: the resizable panel closes P35 — five abstractions composed, and the solver's soft-tier linkage bug found and fixed by its first in-library consumer

## Status

Proposed (v0.10.4)

## Context

Corpus P35 (resizable panel, drag handle) was ⚠️ forced with the
verdict "drag-begin now afford-routes (ADR-0021) but no
resizable-panel demo exists". The routing leg (AFFORDS edge to a
process), the process leg (`px_interaction` trajectory), and the
declared-constraint leg (the ADR-0083 solver) each existed; what
was missing was the composition — a demo where a drag's outcome is
bounded by DECLARED constraints rather than app-side clamping.
This ADR records that composition and the defect its probe found:
the solver's soft tier collapsed any shape with a REQUIRED
linkage (a follow constraint between two variables) to the
required tier's initial projection, silently dropping every soft.

## Decision

1. **`examples/resize_panel.c`** — the P35 closure proof, a
   deterministic headless script of five trajectories:
   over-max drag clamps to 280; under-min clamps to 80; the free
   zone lands exactly on the desired width; a cancel mid-drag
   keeps the old width (the outcome discipline); a tap resolves
   without committing (displacement decides, not a mode). The
   solved width is an Estimate; a Perception projects it to text.
2. **The solver fix** (`src/solver.c`, the soft tier): the
   pre-v0.10.4 form rolled back any soft move whose tentative
   apply left an outside-the-group constraint violated. But a
   REQUIRED linkage (`sb EQ w`) needs the linked variable to be
   carried along by a follow-up required sweep; without it the
   linkage constraint reads as violated and the move is
   permanently blocked — every soft silently dies. The fix: apply
   the tentative move, run a bounded repair sweep of the
   requireds, THEN judge the outside-group violations; on failure
   restore the whole value vector from a snapshot (the linkage
   may have moved more than the one variable). Groups still exit
   on no-progress; the budget dial still bounds everything.
3. **SV10** (`tests/test_solver.c`): the linkage regression, five
   blocks — over-max clamp, under-min clamp, in-range exact,
   default-only (the pre-fix collapse case: w must land 180, not
   80), and determinism on the linkage form. SV1–SV9 pass
   unchanged.

## Alternatives Considered

1. **App-side clamping in the demo** (what P35's "forced" verdict
   described). Rejected: the point of the pattern is that the
   boundary is DECLARED, not re-derived per gesture — the solver
   exists precisely to be the declared-geometry mathematics
   underneath (GTK4's shape, cited by ADR-0083).
2. **Dropping the follow constraint (sb EQ w) from the probe.**
   Rejected: the follow is what makes the shape a LINKAGE — and
   the linkage is exactly the shape the first real consumer
   needs (a statusbar tracking the panel is resize_panel's own
   second region). Dropping it would have hidden the bug the
   probe was built to catch.
3. **Letting the soft tier move linked variables directly.**
   Rejected: that duplicates the constraint solver's arithmetic
   at the move site (each soft would need to know which vars are
   linked and by what affine form). The repair-sweep form keeps
   the soft tier ignorant of linkage: requireds know their own
   zero-shifts, and one bounded sweep applies them.

## Consequences

- Solver shapes with REQUIRED linkages now solve correctly:
  softs land where the weights say, bounded by the requireds.
  Pre-v0.10.4, such shapes silently collapsed to the required
  projection while still returning rc=1 — an honest-looking
  wrong answer, now impossible on these shapes (SV10 pins it).
- The repair sweep adds bounded work per tentative soft move
  (two required passes max per move, same arithmetic as the
  required tier's own loop). The budget dial still bounds the
  total; no unbounded repair can occur.
- P35 closes on the corpus (⚠️→✅); Category D moves 7/15 →
  8/15. The remaining D-forced patterns are multi-touch (NG-6),
  timing-delay composites (P31 — L11's decision criteria forbid
  implementing without user-pain evidence), scroll-position
  transients, and the swipe/pinch/knob/autocomplete cluster.

## Validation

- `tests/test_solver.c` SV10: ALL PASS (SV1–SV9 unchanged).
- `examples/resize_panel.c`: exit 0; the five-trajectory script
  asserts its own counts (solves=4, cancels=1; the tap never
  reaches the solver); `.expected` pins the full output.
- Full battery: make 41/41 both feature sets, ctest 46/46,
  tape/completeness/docs/build-sync green (post-change run).

## Refutation Criteria

This decision is wrong if: a soft ever lands outside what the
requireds permit (SV10 blocks 1–2 pin the clamps); the linked
variable diverges from its follow after any solve (each SV10
block asserts sb==w); two identical constructions diverge (SV10
block 5); or the demo's cancel path ever mutates the width (the
script's [4] pins the width standing).

## Regression Clause

A successor may port real Cassowary (incremental simplex) under
this API — ADR-0083 already registers that successor — but must
keep SV10's linkage shapes passing: linkages bounded by requireds
with softs landing by weight, determinism intact. The demo's
five-trajectory contract is frozen; a framework change that
breaks any of the five (clamp, clamp, exact, stand, no-commit)
regresses P35's verdict and must reopen this ADR.

## CAVEATS

The demo solves once per commit (not incremental — adding a
constraint after solve requires a fresh solve; ADR-0083's
registered successor question, unchanged). The trajectory's
desired width is app-derived from the handle's edge position
(last.x + half-grip), not framework-minted: the process carries
samples, the geometry interpretation is the app's. The demo is
headless-deterministic (no window backend); windowed resize with
live preview is a demo-level concern, not a framework change —
the same five calls with a paint between samples.

## Known issues

1. The solver's EQ-relaxation oscillation note (ADR-0083 Known
   issue 2) still holds: two equal-weight opposing softs on one
   variable can oscillate; the budget cuts it deterministically.
   Not changed by the linkage fix.
2. `resize_panel.c` re-declares the full constraint set per
   commit (solver_new/solve/free per gesture). At demo scale this
   is the honest simple form; an incremental solver is the
   registered successor.

## HISTORY

- 2026-12-14: proposed (P35 closed; the solver's first in-library
  consumer; the soft-tier linkage fix it found).

## References

- docs/reference/ui-pattern-corpus.md — P35 row (verdict flipped)
- docs/concepts/state/limitations.md — L11 (P35 leg closed)
- ADR-0083 (proposed) — the solver this consumes; the successor
  questions it registered
- ADR-0021 (accepted) — drag-begin afford-routing (the process
  form); ADR-0018 (accepted) — the interaction process
- GTK4 GtkConstraintLayout — the declared-constraint shape this
  composes (solver private to the library, bounds the layout)

## Paradigm Check

### P1. No layer moved: the solver stays the foundation's math leg; the demo composes existing surfaces (region, process, solver, estimate, perception). No abstraction added.
### P2. No new platform escape: the demo is headless-deterministic (same class as scroll_list); the solver fix is pure arithmetic, backend-free.
### P3. Every rung identical: the fix and the demo compile and pass with and without FT/HB/fontconfig (no render dependency — the projection is text via printf).
### P4. The invariants each have a leg: clamp (SV10 b1/b2, demo [1][2]), exact landing (SV10 b3, demo [3]), follow linkage (every SV10 block, every solve in the demo), cancel discipline (demo [4]), no-commit tap (demo [5]), determinism (SV10 b5).
### P5. The trade-off is named: repair-sweep vs linkage-aware soft moves — the sweep keeps the soft tier ignorant of linkage (documented in Alternatives); its cost is bounded (two required passes per tentative move, budget-dialed).
### P6. Falsifiable: the refutation shapes are concrete (out-of-range soft landing, divergent follow, divergent twins, cancel mutation) and each has a standing guard.
### P7. Claims exactly what shipped: P35 closes as a corpus verdict backed by one deterministic demo; the solver fix is scoped to linkage shapes; incremental solving and windowed live resize are explicitly NOT claimed (CAVEATS, successor questions).
