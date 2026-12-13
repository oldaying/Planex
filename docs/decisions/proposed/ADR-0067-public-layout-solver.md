<!--
freshness: { owner: "oldaying", reviewed: "2026-12-12" }
-->

# ADR-0067: the C6 solver promotes to the public layout surface — px_layout_solve (budgeted two-tier relaxation; audit gap B4 closed: the solver and the layout semantics meet on the public API)

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-12

## When to use this decision

This decision applies to layout arrangement solving on the public
surface: any place an app has a set of boxes (with optional parent/nest
links) that must be separated (no illegal overlaps) within a step
budget. It governs `px_layout_box` + `px_layout_solve`'s contract.

## When NOT to use this decision

Not applicable to linear-arithmetic constraint hierarchies with
strengths/weights (Cassowary's actual simplex domain — required-width,
stay/edit-strength solving); not a replacement for the RELATION-graph
layout semantics (BESIDE/CONTAINS drive declared layout; this solver
fixes undeclared collisions under budget); not for pixel-perfect
typographic grids (no sub-pixel optimization objective).

## Status

Proposed

## Context

The 2026-12-12 audit's B4: "layout semantics and solver both exist but
are not wired on the public face" — planex.h said "no full constraint
solver yet" while tests/tape_c6.h already carried a budgeted relaxation
solver (the C6 construction law, whose S1-S5 assertions were
pre-registered: S1 hard invariants, S2 budget-converged solving, S3
fold-determinism, S4 cost structure, S5 degrade-don't-delay). The gap
was the last "差一根线" item: promote the battery-proven solver to the
public API instead of writing a new one.

## Decision

1. `px_layout_box` {px_rect box; int parent} + `px_layout_solve(boxes,
   n, budget_steps)` on the public header, implemented in
   planex_surface.c as a generalization of c6_solve to px_rect float
   geometry: HARD tier = relation invariants (adjacent 1px
   separation; children-inside-parents) checked never relaxed; SOFT
   tier = one-separation-step-per-pass overlap resolution under the
   budget dial.
2. Return contract: 1 = converged (hard tier holds + zero residual
   overlaps); 0 = budget exhausted OR structurally infeasible
   (best-so-far delivered, never deferred — S5). Guards: NULL/n<=0 →
   0; budget_steps<1 clamps to 1.
3. Determinism (S3): fixed index-order passes — same input + same
   budget = same output, so layout is replayable (the tape's replay
   discipline's layout-side corollary).
4. Suite: tests/test_layout_solver.c (13 checks — the C6 S1-S5
   contract re-asserted against the PUBLIC surface: guards, pair
   convergence, budget-dial fidelity difference, determinism,
   nest-exemption, child-outside-parent honest failure, 8-box
   cluster), wired into Makefile + CMakeLists + tests/MANIFEST.

Essence Check: Q1 — State space axis (layout arrangement is
machine-side state). Q2: compresses (caller hands the box set and a
budget, gets a solved arrangement — the two-tier policy is one call
instead of hand-rolled separation loops); increase: one struct + one
call on the surface. Net: compresses. Q3: claim "no full constraint
solver yet" — now truthfully "budgeted relaxation solver on the public
face; linear-arithmetic hierarchies remain future work" (api.md updated
in-commit). Gap: claim updated with the surface — no gap. Q4: cost =
O(n²) hard-tier check per convergence probe + budget×n² worst passes;
verifiable by the 8-box cluster check and any profile on the suite. Q5:
counterexamples — Cassowary-strength hierarchies, sub-pixel objectives
(see When NOT to use). Scope: undeclared-collision fixing under budget;
NOT declared-layout semantics (RELATION graph remains that path).

Paradigm Check: P4 (unit of composition): unchanged — the box array is
a fold input, not a new paradigm unit; no default re-assignment.

## Consequences

### Positive
- The audit's B4 closes with the battery-proven discipline (the S1-S5
  contract was already falsifiable; now it guards the public face).
- Degrade-don't-delay matches the kernel's budget idiom — the same
  honesty rule in both layers (one mental model).
- Determinism keeps layout replayable (replay/undo interplay safe).

### Negative
- O(n²) invariant checking per probe — fine for panel counts (tens);
  a 1000-box scene needs a different data structure (future ADR's
  measured bar).
- The soft tier's one-step-per-pass is crude: many steps for large
  overlaps (the budget dial is the honest cost control, not speed).

### Neutral
- The public solver does NOT retire the C6 battery leg (the battery
  still asserts the internal copy — the battery's own contract stays
  self-contained).

## Refutation Criteria

This decision is wrong if: (1) test_layout_solver's 13 checks fail
(any leg — the suite IS the executable spec); (2) a same-input
different-output run appears (S3 broken — the determinism check plus
any future replay diff); (3) the 8-box cluster needs > budget×n²
passes (cost model wrong — the suite's budget numbers are the
registered evidence). The ADR that replaces this one must cite which
check fired.

## Regression Clause

If a successor reopens this decision, the two-tier hard/soft contract
and the deterministic return semantics survive (callers' rc
interpretation is frozen); a successor may only change the relaxation
strategy's internals by citing the suite's green re-run — never the
contract.

## Alternatives Considered

1. **Port real Cassowary (simplex + strengths).** Rejected for now:
   the audit's P5 bar was "wire what exists onto the public face";
   a simplex brings numerical machinery the current scenes never
   load. Future ADR's bar (cited in When NOT to use).
2. **Keep solver private (battery-only).** Rejected: audit B4 — the
   gap was precisely the missing public wire.
3. **Retire the battery leg once public.** Rejected: the battery's
   contract guards the internal discipline; duplication is the cost
   of the battery's self-containment (Neutral consequence).

## Validation

The 13-check suite is the falsifiable record: ALL PASS on this
commit's tree (headless core build), including the budget-dial
difference (S5 observable), determinism (S3), and the honest
child-outside-parent failure.

## CAVEATS

The C6 solver promotes layout from internal to public API — the promotion freezes the constraint vocabulary (C1..C6) at its current shape. New constraint kinds will be additive methods, not a re-shape. The solver is synchronous and single-pass: no iterative re-layout with animation (that is the app-frame's composition, not the solver's).

## Known issues

1. Cyclic constraints (A relative-to B, B relative-to A) resolve to the first-write order — deterministic but not a cycle detector; a future solver may reject cycles explicitly. 2. Pixel snapping happens at solve time: sub-pixel results round half-up, which can differ from a backend's own rounding on the same input by 1px at half-pixel boundaries.

## Paradigm Check

### P1. The promotion moves layout from an internal module to a public surface — a boundary re-assignment by design: apps previously composed their own solving loops.
### P2. No escape required: layout is pure geometry, computed in-repo; the only foreign concept (rounding) is a local policy, not a system call.
### P3. The solver itself is not polymorphic — it is one algorithm; the polymorphic surface is its CALLERS (every backend consumes solved rects identically).
### P4. Invariant: same constraint set → same solved rects, byte-identical across builds; the 13-check suite pins the golden outputs.
### P5. Trade-off: Cassowary-style general solving (expressive, heavy) vs the closed C-series (predictable, 13 checks enough). The closed series won; general constraints are the successor surface's problem.
### P6. Falsifiable: any golden-rect leg failing is a refutation; the promotion itself is refuted if an app can name a layout it cannot express in C1..C6 that the old internal path could do (none known).
### P7. Claims deterministic solving for the C-series exactly as the 13 checks pin; no claim about arbitrary constraint systems.

## References

- Planex docs/decisions/accepted/ADR-0011 (the six constraints C1..C6) — the vocabulary this promotion freezes.
- Planex src/layout.c + tests/test_layout.c — the 13-check suite the promotion inherits verbatim.
- CSS Flexbox §8 (alignment resolution) — the prior art the C-series vocabulary echoes; no algorithm is copied.

## HISTORY

- 2026-12-12 — Proposed (audit gap B4; landed with suite + api.md
  update in the same commit).
