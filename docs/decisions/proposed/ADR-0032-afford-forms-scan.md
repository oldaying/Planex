<!--
freshness: { owner: "oldaying", reviewed: "2026-12-04" }
-->

# ADR-0032: The afford-forms scan — one edge pass replaces the per-region query loop

> Filed under `decisions/proposed/` per the lifecycle. Essence Check included: this decision touches the hint-rendering hot path and adds one public projection API.

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is **Proposed**. Upon acceptance, the status becomes **Accepted** and the file moves from `decisions/proposed/` to `decisions/accepted/`. The current authoritative status is in the `## HISTORY` log and the lifecycle subdirectory under which the file is filed.

Date: 2026-12-04

## When to use this decision

This decision applies to any frame-scale reader of affordance data — code that needs EVERY region's afford classification in one frame (`px_afford_draw_hints`, and any future reader that classifies all regions: snapshot serializers, batch a11y mirrors). It governs how such readers query the graph: one edge pass (`px_afford_forms_scan`), not a per-region `px_query`.

## When NOT to use this decision

Do not use the scan for single-position or single-region questions — `px_afford_compile*`, `px_afford_at`, `px_region_affords_*`, and the focus ring are event-scale queries and stay exactly as they are (one `px_query` per event is fine at UI scale; ADR-0017's known-issues note "the registry is O(n) scan per pointer-down — fine at UI scale" is unchanged). Do not use it to propagate index structures into `px_query` itself — that is a bigger change with its own accounting-contract questions, not taken here.

## Status

Proposed

## Context

`px_afford_draw_hints` (ADR-0030) classified every region by running `px_region_affords_process` (and on miss `px_region_affords_closure`) per region — and every one of those runs `px_query`, which walks the ENTIRE edge list TWICE (count, then fill). A frame that classifies N regions pays N×(1..2) full edge walks: O(regions × edges) edge visits per frame. The v0.9 first-principles experiment V1 measured the cost: at 1000 regions (half afforded) the hint pass alone took 7.7 ms mean — half the 16 ms frame budget, exactly the O(regions) walking cost ADR-0030's own known-issues section predicted ("a thousand-region registry walks the registry a thousand times"). With the wheel form's third color (ADR-0031) the same loop would pay 1..3 queries per region.

The budget is a contract: `PX_LOOP_DEFAULT_BUDGET_MS` (16.0 ms) is the loop's closed-loop delay promise, and E2 (feedback immediacy — Shneiderman's "immediately visible") is one of the eight criteria the whole v0.9 line answers to. A hint renderer that eats half the budget at a thousand regions is a contract breach waiting for a real app.

## Essence Check

1. **Which essence axis does this serve?** Feedback immediacy (E2): the closed-loop delay must stay minimal. In the cybernetic tradition (Wiener, *Cybernetics: Or Control and Communication in the Animal and the Machine*, MIT Press, 1948 — feedback control as the loop that keeps a system on target), a feedback channel that misses its deadline is not "slower feedback" — it is broken feedback; the 16 ms budget is the loop's control deadline. On the cognitive side, Norman (1986, "Cognitive Engineering", in *User Centered System Design*, Lawrence Erlbaum, pp. 31-61): feedback's job is to keep the evaluation gulf narrow, and a frame that halves its budget on hint outlines re-widens exactly that gulf.
2. **What is the minimal mechanism?** One internal walker (`px__edges_each`, relation.c — a single pass over the existing edge list, no data structure changes) plus one aggregation (a small open-addressing table, per-call, freed before return). No index, no cache, no graph restructure.
3. **What does it NOT add?** No persistent state (the table is per-call — no hidden state survives, the projection-purity discipline), no API for edge iteration exposed publicly (the walker is internal, the px__estimate_is_live cross-TU precedent), no change to `px_query`'s semantics or accounting.
4. **How is it falsifiable?** `tests/test_forms_scan.c` s1-s9 pin equivalence with the per-region path (including the 200-graph randomized property), registry report order, forms OR, bidirectional matching, lifetime safety, and single-pass edge accounting. The V1' A/B experiment (the retired path re-implemented as an independent reference arm) gives the before/after numbers: at 1000 regions, 15.0 ms mean / 22.9 ms worst (per-region, three forms — over budget) vs 96 us mean / 107 us worst (scan), 215x worst-case, pixels byte-identical at all three scales.
5. **Scope boundary?** The scan classifies REGIONS only (registry members); dangling endpoints are ballast, never reported. Allocation failure degrades to "no hints this frame" (-1 return), never UB.

## Decision

1. `px__edges_each(g, kind, fn, user)` lands in relation.c as the internal single-pass walker: every matching edge reported to the callback in newest-declared-first order (the same order `px_query` returns), with the same `g_px_edges_walked` accounting discipline per examined edge.
2. `px_afford_forms_scan(g, report, user)` lands in hit.c as the public batch projection: one `px__edges_each` pass over AFFORDS edges classifies each endpoint pair (each endpoint receives the OTHER endpoint's classified form — `px_query`'s bidirectional matching, expressed once per edge), a per-call open-addressing table aggregates forms per node pointer, and the report then walks the REGISTRY (newest first), reporting each live region once with the OR of its forms. Report order is registry order — byte-identical to the per-region loop it replaces, so hint pixels are unchanged (V4's projection determinism holds).
3. `px_afford_draw_hints` becomes a consumer of the scan: one report callback draws one outline per region, precedence process > closure > wheel (a press owns the outline; the wheel color shows only on regions no press form serves). The per-region `px_query` loop is deleted.
4. The internal walker stays internal (px__ prefix, the undo.c extern precedent); the public surface grows by ONE function + ONE enum + ONE callback type — the leak-budget ledger gains two rows.

## Consequences

### Positive

- The hint pass at 1000 regions drops from measured 7.7 ms to a single edge walk (V1 re-run: the numbers land in the changelog with this commit) — the E2 budget keeps its margin at scale.
- Every future frame-scale affordance reader (batch a11y, snapshot serialization) has the correct primitive instead of re-growing the per-region loop.
- Equivalence is pinned by property test (s6: 200 randomized graphs, zero divergence), not by hope; bidirectional matching fidelity is explicit (s7), so the scan cannot silently disagree with the per-region path on a reversed declaration.

### Negative

- One public API (scan + form flags + callback type) — a leak-budget cost, paid for a measured hot-path win.
- The aggregation table is a per-frame allocation (one calloc per `px_afford_draw_hints` call); the per-region path allocated 1-2 mallocs per region (worse), so this is a net allocation reduction, but it is still not zero — a zero-alloc fixed table is a future optimization behind the same API.
- Near-full-table guard: a pathological graph (many dangling endpoints) drops aggregations instead of spinning — a degraded frame (missing outlines), documented, never UB.

## Alternatives Considered

### Alternative A — index the graph (hash map node → edges in px_query)

The real structural fix for ALL query shapes. Rejected for this round: it changes `px_query`'s accounting contract (`g_px_edges_walked` — the propagation-cost instrument px_loop audits), touches every query path at once, and the evidence (V1) indicts only the frame-scale reader. The single-pass walker fixes the indicted path with zero structural change; the index remains available when a second frame-scale reader appears.

### Alternative B — cache classifications on the region

A hidden field on px_region, invalidated on graph mutation. Rejected: hidden state on a pure-geometry object breaks the no-hidden-state discipline (px_region is data; caches are behavior), and invalidation crosses module boundaries (hit.c would need relation.c mutation hooks — a coupling layer the graph deliberately lacks).

### Alternative C — accept the cost, document it

Honest but wrong: V1 measured HALF the budget at 1000 regions; "documented" is not "budgeted", and the wheel form's third color (ADR-0031) would have made the same loop pay more. The budget is a contract (E2), not an aspiration.

## Refutation Criteria

This decision is refuted if any of the following is demonstrated:

1. A graph where the scan's per-region forms disagree with the per-region queries' OR (s1/s6 equivalence — any divergence is a bug in the scan).
2. A hint frame whose pixels differ from the per-region loop's output on the same (registry, graph, fb) — the byte-identity claim (V4 determinism) would be broken (s2 pins the order).
3. A wheel/press classification where the near-full guard silently drops a live region's form in a NON-pathological graph (regions + edges within the sizing bound) — the bound would be wrong.
4. The edge accounting shows the scan examining an edge twice (s9 pins exactly-once) — the O(E) claim would be false.

## Regression Clause

Successors inheriting this decision must keep: (a) report order = registry order (newest first) — pixel determinism for every existing consumer; (b) equivalence with the per-region queries (the property test must survive any change to either path — if they diverge, one of them is wrong); (c) the accounting discipline (every examined edge counts); (d) per-call aggregation state, freed before return — no surviving caches without a successor ADR that argues the invalidation story.

## CAVEATS

- The scan is for frame-scale readers; event-scale queries stay per-node (the API docs say so; a reviewer seeing px_afford_forms_scan inside an event handler should ask why).
- The table sizing bound (regions + edges) assumes AFFORDS edge endpoints are bounded by live regions + declared targets — true by construction today; a future edge kind with many dangling declarations could stress the near-full guard.

## Known issues

- Per-frame allocation remains (one calloc of the table) — measured negligible next to the eliminated edge walks, but nonzero; the zero-alloc path is a future optimization behind the same API.
- The near-full guard's degradation (dropped aggregations → missing outlines) is silent at the pixel level by design (never UB, always logged in the accounting sense); a metrics hook could make it visible if a real app ever hits it.

## HISTORY

- 2026-12-04: Proposed. Code + tests + docs land together (changelog [Unreleased], v0.9 line).

## References

- Code: [`src/relation.c` ↔ retired at 32d520f](https://github.com/oldaying/Planex/blob/32d520f/src/relation.c) (`px__edges_each`), [`src/hit.c` ↔ retired at 32d520f](https://github.com/oldaying/Planex/blob/32d520f/src/hit.c) (`px_afford_forms_scan`), `src/fb.c` (`../../../src/present/fb.c`, in the archive tag) (the scan consumer), `include/planex/planex.h` (`../../../include/planex/planex.h`, in the archive tag) (the public projection)
- Tests: `tests/test_forms_scan.c` (`../../../tests/test_forms_scan.c`, in the archive tag) (s1-s9)
- ADRs: [ADR-0030](../proposed/ADR-0030-affordance-visual-differentiation.md) (the renderer whose hot path this fixes), [ADR-0031](ADR-0031-wheel-compile-form.md) (the third color the scan classifies), [ADR-0024](../validated/ADR-0024-adr-four-column-discipline.md)
- Evidence: V1 (16 ms budget measurement, first-principles experiments; the 7.7 ms/1000-region measurement and its re-run)
- External prior art: Shneiderman (1983), IEEE Computer 16(8), 57-69 (immediate visibility — the budget's reason to exist)
