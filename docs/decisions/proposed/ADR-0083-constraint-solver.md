# ADR-0083: the strength-weighted linear constraint solver — the foundation layer's math leg

## Status

Proposed (v0.10.2)

## Context

ADR-0067's NOT-list registered exactly what this is: *"linear-
arithmetic constraint hierarchies with strengths/weights (Cassowary's
actual simplex domain — required-width, stay/edit-strength solving)"*
— the one foundation-layer gap left in the ledger after the seven
2026-12-13 surfaces. The strategic question this answers (asked
2026-12-13): foundation first, components later? The comparable
top projects answer it with their history: GTK4 ships a built-in
constraint solver (private to the library) as the layout
mathematics underneath GtkConstraintLayout; Flutter puts an
engine/embedder/rasterizer beneath its widget tree; Qt built the
scene graph before Quick grew; Dear ImGui is "bloat-free" drawing
commands, no component set. This repo's own ruling (NG-5) says the
same: widgets EMERGE from the abstractions; no shipped component
library. This ADR is the foundation-first line executed: the
solver, not a widget.

## Decision

`include/planex/solver.h` + `src/solver.c` (~260 lines, backend-free):

```c
px_solver* s = px_solver_new();
int w = px_solver_add_var(s, "width");
px_solver_pin(s, w, PX_SOL_GE, 40, PX_STR_REQUIRED);
px_solver_pin(s, w, PX_SOL_LE, 200, PX_STR_REQUIRED);
px_solver_pin(s, w, PX_SOL_EQ, 96, 2.0);        /* soft, weight 2 */
px_solver_solve(s, 64);                          /* 1 = converged */
double vw = px_solver_value(s, w);               /* 96 */
```

Two tiers, one contract:
- **REQUIRED**: active-projection relaxation to exact/bound within
  1e-9; infeasible → rc 0 with best-so-far kept (S5 — never deferred,
  never a crash).
- **SOFT**: grouped lexicographic by weight — the Cassowary shape
  GTK4 ships for the same problem. Weight groups in DESC order;
  each group Gauss-Seidel-relaxed; a weaker group's move applies
  only if it re-violates nothing outside its group (tentative apply
  → check → revert). NOT a weighted average: a blend lands between
  the preferences, satisfying no one.

The general form `a*x REL b*y + c` covers pins and offsets;
guards: bad indices/NaN/underweight (-1), duplicates (-1), budget
clamp <1→1, unknown value reads → 0. Deterministic: fixed sweep
order (REQUIRED first, then weights DESC, ties by declaration — S3).

## Alternatives Considered

1. **Weighted-average blending for softs.** Rejected mid-
   implementation (the SV6 first-run failure): w=5 vs w=1 on the
   same variable lands at 13.33 — neither preference. Lexicographic
   grouping is the honest form; it is what Cassowary/GTK4 compute.
2. **Full incremental simplex (Cassowary proper).** Registered as
   the successor: this two-tier relaxation converges for the
   declared-leg forms in a few steps; simplex buys incremental
   add/remove and global optimality, at the cost of a much larger
   surface. The budget dial already bounds everything.
3. **Building a widget layer first.** The user asked; the
   comparables say no. GTK4's widgets came AFTER the solver was in
   the library; Flutter's engine predates its widget catalog; NG-5
   rules the component library out of scope entirely.

## Consequences

planex.h's "no full constraint solver yet" era ends on this axis;
the solver is standalone (no fb/font/window deps), so it links
everywhere including tests. Sizing: 64 vars / 256 constraints —
enough for a screen's layout problem; the resize is a successor
question (documented in CAVEATS).

## Validation

`tests/test_solver.c` — SV1-SV9, 26 legs: lifecycle/guards;
var policy (dup, lookup, counts); pin bounds with a soft center;
offset chains (x=y+10=z+20); infeasible-required (rc 0, values
kept, printed); weight preference (w=5 fully beats w=1 → x==10 —
the leg that drove the design); budget clamp; determinism across
two identical constructions; vacuous solves. All green first run
after the rewrite (the two intermediate forms — sequential GS and
blending — were caught by SV6 exactly as designed).

## Refutation Criteria

This decision is wrong if: a weaker weight ever wins over a
stronger one on the same variable (SV6 is that leg); a required
infeasibility returns anything but rc 0 with values retained; two
identical constructions diverge (SV8); or the same problem needs
more than the budget to converge while claiming rc 1.

## Regression Clause

A successor may port real Cassowary (incremental simplex) under
this same header: the contract (REQUIRED semantics, lexicographic
soft preference, budget, determinism) must survive unchanged; the
SV legs must pass without modification. Table resizing (beyond
64/256) may arrive as a parameter or a growable form; no caller
may observe the internal arrays.

## CAVEATS

Fixed capacities (64 vars / 256 cons) with honest -1 on overflow —
a screenful of layout is comfortably inside; a full multi-window
IDE layout is the resize question. The soft tier's convergence is
empirical (no Lyapunov proof): the budget bounds the work; a
pathological weight lattice may exhaust it and return rc 1 with
near-optimal values — the honest shape for a relaxation, and the
reason simplex remains the registered successor.

## Known issues

1. Not incremental: adding a constraint after solve requires a
   fresh solve (no warm start). Cassowary's incremental edit is
   the successor's headline.
2. EQ-relaxation inside a weight group can oscillate between two
   equal-weight opposing softs; the budget cuts it and the values
   are wherever the last pass landed (deterministic, but not
   "fair" — equal weights have no priority order by design).

## HISTORY

- 2026-12-13: proposed (eighth surface; the foundation-first line —
  the strategic question's answer executed).

## References

- ADR-0067 — the NOT-list registration this closes; the S3/S5
  rules inherited.
- GTK4 GtkConstraintLayout — docs.gtk.org/gtk4/class.ConstraintLayout.html;
  the solver is private to GTK (blogs.gnome.org/gtk/2019/07/02/
  constraint-layouts) — the same shape: solver in the library,
  not exposed as a component.
- Flutter architectural overview — docs.flutter.dev/resources/
  architectural-overview (engine/embedder beneath the widget tree).
- Dear ImGui — github.com/ocornut/imgui (drawing commands; no
  component set by design).
- NG-5 (docs/concepts/canonical/non-goals.md) — this repo's own
  ruling: widgets emerge; no shipped component library.

## Paradigm Check

### P1. No re-assignment: the math leg was registered to the foundation layer (ADR-0067 NOT-list); it lands there, standalone, touching nothing.
### P2. No new platform escape: pure math, backend-free, links everywhere.
### P3. Every rung is the same code; the polymorphic legs are the semantic ones (SV5 infeasibility, SV6 lexicographic, SV8 determinism).
### P4. The invariants: REQUIRED exact-or-fail, softs lexicographic, budgeted, deterministic — each has a dedicated SV leg.
### P5. Trade-off: blend vs lexicographic. Lexicographic won — SV6 falsified the blend mid-implementation; the falsification did its job.
### P6. Falsifiable: the Refutation Criteria name the four shapes; SV6/SV8 are the standing guards.
### P7. Claims the declared-leg solver; explicitly NOT incremental simplex, NOT global optimality, NOT a component library (each named in the header comment).
