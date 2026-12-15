# ADR-0087: P37 (knob/rotary) re-scored ⚠️→✅ — the verdict's own recipe, demonstrated

## Status

Proposed (v0.10.6)

## Context

Corpus P37 (knob/rotary) was ⚠️ forced with the verdict "Rotary =
drag process + app-side angle math — derivable but undemonstrated
(ADR-0018)". Every leg existed at the v0.7 promotion: the drag
process compiles presses through the graph (ADR-0021's
graph-routed begin), the trajectory carries pointer positions,
and the angle math was explicitly declared app-side territory.
What was missing was the demo — the same shape as P41 (ADR-0086:
a verdict whose stated mechanism exists, unexercised) and P35
(ADR-0085: a composition demo the parts had been waiting for).

Two verdicts earlier, v0.7 downgraded P37 from ❌ to ⚠️ on exactly
this promise: "derivable". This ADR collects on it.

## Decision

1. **Re-score P37 ⚠️→✅** grounded in `examples/knob.c`
   (deterministic headless, 5 scenarios + count asserts).
   Distribution 43/19/6 → 44/18/6; Category D 9/15 → 10/15 ✅.
   `tests/test_completeness.c` updated in the same commit (the
   same-commit rule).
2. **The recipe, demonstrated leg by leg**:
   - ROUTE: the disc AFFORDS the turn process; the press compiles
     through `px_afford_compile_process` — what turns is graph
     data, not a coordinate branch.
   - PROCESS: the turn is a `px_interaction` (begin → sample* →
     commit|cancel); cancel keeps the old angle (outcome
     discipline).
   - MATH: app-side atan2 — `angle = atan2(-(y-cy), x-cx)` in
     [0,360), the exact math the verdict named.
   - BOUND: the dial range [0°,270°] is DECLARED to the solver as
     REQUIRED pins; the gesture's desired angle is a soft weight
     (10) over the app default (2); commit = one solve — desired
     300° clamps to 270° by construction.
   - STATE: the solved angle is an Estimate.
   - VIEW: a Perception projects the angle to text.
3. **The rotary-correct tap measure**: the tap test is on the
   ANGLE delta (short way round), not pointer displacement. Near
   the disc center, 1px of travel is a huge angle; on the rim, a
   long chord can be a small angle. Displacement-based tap tests
   (resize_panel's `dx*dx < 4`) are wrong for rotary controls;
   the demo uses `< 3°` and names why in-code.
4. **The 95%-radius point**: hit-test points at the exact
   mathematical rim land on the region rect's half-open boundary
   (`y < y+h`), where `px_region_at` correctly misses. A knob
   grip is on the dial FACE; the demo places script points at
   95% of R and documents the reason.

## Alternatives Considered

1. **A rotary abstraction (px_knob)**. Rejected: the v0.7
   adjudication (ADR-0018) already decided the drag process is
   the continuous-interaction abstraction; a knob-specific layer
   would be a widget, and NG-5's widgets-emerge ruling applies.
   The demo is the proof the existing set suffices.
2. **Leaving P37 ⚠️ until a pixel-rendered knob demo exists.**
   Rejected: the corpus measures expressibility, not rendering
   polish; scroll_list (P34/P38's evidence) is the same
   headless-deterministic shape. Consistency of evidence class
   matters more than pixels.
3. **Folding the angle math into the framework (a
   px_math_angle helper)**. Rejected: the verdict explicitly
   assigns the math to the app side; absorbing it would hide the
   exact boundary this demo exists to show. Two lines of atan2 do
   not justify an abstraction (ADR-0001's bar).

## Consequences

- The corpus distribution invariant moves to 44 ✅ + 18 ⚠️ + 6 ❌;
  corpus, `test_completeness.c`, and the doc-freshness gate all
  change together in this commit.
- `knob.c` joins the evidence set; the `.expected` output pins
  the five scenarios and the count asserts (solves=4, cancels=1).
- The angle-delta tap measure is now demonstrated prior art for
   any future trajectory-measure discussions — a concrete answer
   to "which measure is right for which control".
- No framework change: no API touched; the demo consumes
  px_afford_compile_process, px_interaction, px_solver, and
  px_perception exactly as shipped.

## Validation

- `examples/knob.c`: exit 0; 5 scenarios (turn 135→45 exact;
  desired 300 clamps to 270; turn 270→10 exact; cancel keeps old
  angle; tap at 0.1° jitter resolves without committing); count
  asserts solves==4, cancels==1.
- `make check-completeness` green with the new distribution.
- Full battery post-change: make 41/41 both feature sets, ctest
  46/46, tape/completeness/docs/build-sync/examples green.

## Refutation Criteria

This decision is wrong if: the turn cannot be routed without a
coordinate branch (the demo's compile-through-graph is the
standing refutation); the dial bound needs app-side clamping
(the solver REQUIRED pins are the refutation — desired 300 never
lands); or a real knob load (continuous redraw during drag,
detents, bipolar dials) is shown to need framework support —
that would reopen P37 with the honest text, via a new ADR.

## Regression Clause

A successor may add rotary conveniences but must keep the demo's
shape: press compiles through the graph, the dial is solver
REQUIREDs, tap is angle-delta. Reverting P37 to ⚠️ requires a new
ADR naming the specific unmet load, not a reversion to
"undemonstrated" — the demonstration now exists.

## CAVEATS

Not claimed: detents (angular snap points), bipolar/center-detent
dials, continuous redraw during drag (the demo resolves on
commit, not per-sample — the render seam is P40's territory),
multi-turn (angle unwrapping past 360°). The dial disc is a
rectangular region approximation of a circle — fine for hit
routing, not for visual rendering (the fb backend's circle
coverage is separate).

## Known issues

1. The script drives the trajectory with three samples (begin,
   mid, end); a real drag's sample density would exercise the
   same begin→sample*→commit path with more samples — the process
   contract is identical, but the demo does not stress it.
2. The angle-delta tap threshold (3°) is a demo constant, not a
   framework recommendation; HIG-class guidance would derive it
   from dial size and input device. The measure (angle, not
   displacement) is what the demo pins.

## HISTORY

- 2026-12-15: proposed (P37 re-scored; the recipe demonstrated;
  the rotary tap measure named; the 95%-radius hit-test point
  documented).

## References

- docs/reference/ui-pattern-corpus.md — P37 row (verdict flipped)
- ADR-0018 (accepted) — the interaction process promotion; the
  verdict that named the recipe and downgraded P37 ❌→⚠️
- ADR-0021 (accepted) — graph-routed drag begin
- ADR-0085 (proposed) — resize_panel.c, the composition-demo
  shape this follows
- ADR-0086 (proposed) — P41, the same verdict-staleness class

## Paradigm Check

### P1. No layer moved: no API touched; a verdict re-scored and a demo added. The drag process, solver, and graph are consumed as shipped.
### P2. No new platform escape: the demo is headless-deterministic (solver + process + printf, no backend).
### P3. Every rung identical: compiles and passes with and without FT/HB/fontconfig (no render dependency).
### P4. The invariants each have a leg: routing (compile-through-graph assert), the dial bound (desired 300 → 270), outcome discipline (cancel keeps old angle), the tap measure (0.1° jitter resolves) — each pinned in .expected.
### P5. The trade-off is named: abstraction vs app-side math (Alternatives 1 and 3), evidence class consistency (Alternative 2).
### P6. Falsifiable: the refutation shape is concrete (a real knob load needing framework support reopens P37 with honest text).
### P7. Claims exactly what shipped: the recipe demonstrated; detents, multi-turn, per-sample redraw explicitly not claimed (CAVEATS).
