# ADR-0086: P41 (flexbox/grid) re-scored ⚠️→✅ — the shapes as solver declarations, and a stale verdict corrected

## Status

Proposed (v0.10.5)

## Context

Corpus P41 (flexbox/grid) was ⚠️ forced with the verdict text "No
constraint solver in Planex" — a claim that went **stale** the day
ADR-0083 landed the solver (v0.10.2) and **dishonest by its own
precedent**: ADR-0083 cites GTK4's GtkConstraintLayout as the
comparable shape, and GtkConstraintLayout is THE flexbox/grid
answer in that ecosystem. The corpus's falsifiability contract
(prerequisite 3) requires verdicts to track reality; a verdict
that names a missing mechanism which exists is exactly the drift
the audit regime exists to catch. The 2026-12 cognitive-dimensions
audit caught a similar drift in P39's note (the `PX_REL_BELOW`
enum member that never existed); this is the same class of fix,
applied to a whole verdict.

## Decision

1. **Re-score P41 ⚠️→✅** grounded in `examples/flex_grid.c`
   (deterministic headless, 9 checks). Distribution 42/20/6 →
   43/19/6; Category E 2/6 → 3/6 ✅. `tests/test_completeness.c`
   updated in the same commit (the same-commit rule).
2. **The shapes, expressed honestly**:
   - Row of equal children: child width a REQUIRED equality
     ((W − (n−1)·g)/n) with a declared minimum floor.
   - Grid 2×2: sequential solves — column widths first, then row
     heights; each an equality with its minimum as a REQUIRED
     floor. (Two solves, a declared dependency — not hidden.)
   - Flex-grow: the growing child's width a REQUIRED lower bound
     (it takes ALL the extra space by contract), the app's
     preference a soft.
3. **The boundary demonstrated in-code, not hidden**: the solver's
   general form `a·x REL b·y + c` is single-y — a position chain
   (x1 = x0 + w + gap) needs three terms, so it degrades to a GE
   chain (x1 ≥ x0 + gap, single-y offsets) plus a folded pin
   (x1 ≥ fold(w) + gap) after the width solve. Positions are
   folded after the solve: declare, solve, read — the same line
   GTK4's constraint guide draws.

## Alternatives Considered

1. **Leaving the verdict as-is (solver exists but "isn't a layout
   engine").** Rejected: the verdict text names a missing solver,
   not a missing layout engine; the falsifiability contract does
   not permit verdicts whose stated reason is false. If the honest
   verdict were "no layout engine", the row would say that — and
   the demo shows the core shapes (equal, grid, grow) do NOT need
   one.
2. **Building a flexbox engine on top of the solver.** Rejected:
   the full flexbox spec (wrap, baseline, justify variants,
   min/max cascade) is a layout engine, not an abstraction —
   NG-5's widgets-emerge ruling applies. The demo expresses the
   shapes; the app folds results. Successor questions stay
   registered (below).
3. **Re-scoring as ⚠️ with corrected text ("solver exists but
   chains need folding").** Considered and rejected: the fold is
   the documented read step of every constraint-based layout
   system (GTK4's own guide does exactly this); charging it
   against P41 while P36/P38's app-side derivations count as
   clean would be an inconsistent standard.

## Consequences

- The corpus distribution invariant moves to 43 ✅ + 19 ⚠️ + 6 ❌;
  both the corpus and `test_completeness.c` change together (CI
  enforces the same-commit rule).
- `flex_grid.c` joins the evidence set as a Claimed-clean example
  (the completeness test verifies the file exists; the expected
  output pins the 9 checks).
- The solver's single-y general form is now a **documented,
  demonstrated** boundary rather than an implicit one — the
  two-variable-sum chain (x1 = x0 + w + g) is the named shape a
  successor (aux-variable auto-introduction, or incremental
  Cassowary) would absorb.
- No framework change: this ADR re-scores a verdict and adds a
  demo; the solver, regions, and estimates are untouched.

## Validation

- `examples/flex_grid.c`: exit 0; 9/9 checks (row 96 exact, row
  fills container, grid rc=1, cells 146×76, grid fills width,
  grow rc=1, grow takes exactly 204, chain rc=1, chain lands at
  the fold 114); `.expected` pins the output.
- `make check-completeness` green with the new distribution.
- Full battery post-change: make 41/41 both feature sets, ctest
  46/46, tape/completeness/docs/build-sync/examples green.

## Refutation Criteria

This decision is wrong if: the row/grid/grow shapes cannot be
expressed without app-side arithmetic beyond the documented fold
(the demo's 9 checks are the standing refutation); the equal-child
or grow contracts drift from the REQUIRED-tier semantics (the
`.expected` output pins the exact values); or the fold is shown
insufficient for a real layout load (that would reopen P41 with
the honest "layout engine" verdict text, via a new ADR).

## Regression Clause

A successor may absorb the fold (aux variables for two-var sums,
or the registered incremental-Cassowary port) but must keep the
demo's shapes exact: row 96, grid 146×76, grow 204, chain 114 —
the same values from the same declarations. A verdict re-score
back to ⚠️ requires a new ADR naming the specific shape that
broke, not a reversion to the stale "no solver" text.

## CAVEATS

Not claimed: wrap, baseline alignment, justify-content variants
beyond equal+gap, per-child min/max cascade, content-driven
intrinsic sizing (the solver has no measure function — text
metrics would come from the font layer, a different seam). The
demo solves per layout pass, not incrementally — ADR-0083's
registered successor question, unchanged.

## Known issues

1. Sequential grid solves (columns then rows) serialize a
   dependency that a full constraint system would express
   jointly; at demo scale the two solves are deterministic and
   exact. Joint expression needs the multi-var sum form (see
   Consequences).
2. `flex_grid.c` folds positions in app code after the solve —
   the documented read step, but it means layout invalidation
   (container resize) re-runs the whole solve. Incremental
   solving is the successor question.

## HISTORY

- 2026-12-15: proposed (P41 re-scored; the stale verdict corrected;
  the single-y boundary demonstrated).

## References

- docs/reference/ui-pattern-corpus.md — P41 row (verdict flipped)
- ADR-0083 (proposed) — the solver; the GTK4 precedent; the
  successor questions
- ADR-0085 (proposed) — the solver's first in-library consumer
  (resize_panel.c); the linkage fix
- GTK4 ConstraintLayout guide — "define constraints, solve, read
  the solution" — the fold's precedent
- The 2026-12 cognitive-dimensions audit — the drift class this
  fix applies to a whole verdict (P39's note fix was the same
  class, smaller)

## Paradigm Check

### P1. No layer moved: solver, regions, estimates untouched; a verdict re-scored and a demo added. No new abstraction.
### P2. No new platform escape: the demo is headless-deterministic (solver + printf, no backend).
### P3. Every rung identical: compiles and passes with and without FT/HB/fontconfig (no render dependency).
### P4. The invariants each have a leg: row exactness (checks 1-2), grid exactness (3-5), grow contract (6-7), the single-y boundary (8-9) — each pinned in .expected.
### P5. The trade-off is named: fold-vs-engine (Alternatives 2), re-score-vs-corrected-text (Alternative 3) — the standard applied matches P36/P38's precedent.
### P6. Falsifiable: the refutation shape is concrete (a real layout load the fold cannot serve reopens P41 with honest text).
### P7. Claims exactly what shipped: the shapes expressed, the boundary demonstrated, the engine explicitly not claimed (CAVEATS lists the unclaimed flexbox features).
