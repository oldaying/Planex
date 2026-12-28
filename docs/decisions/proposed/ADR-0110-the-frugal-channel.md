<!--
freshness: { owner: "oldaying", reviewed: "2026-12-28" }
-->

# ADR-0110: The frugal channel — regions, culling, and the ladder, wired

## Status

Proposed (2026-12-28)

## Context

ADR-0106 gave the readout a WHERE (the damage box) and the channel a region render — but the limitations ledger's A3 row kept three honest residuals: "the damage answer is one bounding rectangle (not a region list), the walk is still full-tree (no subtree culling — that needs a spatial index the tree does not carry), and the LOD ladder is still unwired to the channel."

Each residual is a real frugality gap. One bounding box: two disjoint changes (a status bar and a clock) force a full-width repaint through no fault of either — the union pays for the gap between them. Full-tree walk: the region render narrowed the WRITES but visited every node to decide; a tree with a panel off-region still paid for the panel's traversal. The unwired ladder: `acta_budget_decide` existed since ADR-0097 (the frame-budget ladder over ACTA_CONSTANTS), but the raster had no way to render AT a rung — the ladder decided nothing the channel obeyed.

The spatial index A3 said the tree "does not carry" turns out to be one post-order pass away: the subtree summary (the union of every rect in a subtree, plus its node count), computed once per frame at commit. Every node paints only inside its own rect (the declared-visuals law), so a subtree's possible ink is exactly within its bounds — the cull is structural, not heuristic.

The lineage is the X Window System's exposure discipline (Scheifler & Gettys, "X Window System", DEC 1987/Prentice Hall 1988 — the damage leg's own ancestor): the server tracks exposed REGIONS, not one box, and clients repaint the exposed list. And the ladder's lineage is the LOD discipline of flight simulators (Clark, "Hierarchical Geometric Models for Visible Surface Algorithms", CACM 19(10), 1976 — the original level-of-detail paper): when the budget tightens, degrade DETAIL, never correctness.

## Decision

1. **The damage REGION LIST** (`acta_trace.regions[ACTA_DAMAGE_MAX][4]` + `nregions`): the owed ink as a merged list of up to 8 rectangles. Regions merge when they overlap OR touch (adjacent regions paint cheaper as one clip); over the cap, the CLOSEST pair merges (smallest union-area increase, ties to scan order — deterministic by construction). `damage_x/y/w/h` remain the union of the regions — the one-box consumers' convenience, unchanged since ADR-0106, now exactly the list's fold. `nregions == 0` iff `has_damage == false`. The regions ride the frame payload as `"regions":[[x,y,w,h],...]` beside the box — ledger-first-class, replayable, restorable.

2. **Subtree summaries, computed at commit** (`present.c`'s `subtree_summarize`, post-order at `frame_push` time): each node carries its subtree's bounding box and node count. The raster's walk reads them off the committed nodes — no second structure, no lazy invalidation. A subtree whose bounds miss the clip is skipped WHOLESALE (advance by `nsub` — the flat frame array holds each subtree contiguously): the cull changes the WORK, never the pixels (a node paints only inside its own rect, so a fully-clipped subtree owes no ink anywhere).

3. **The frugality probe** (`int acta_raster_walked(const acta_raster *r)`): how many nodes the last render walk VISITED. The culling law's observable — the battery pins it (full render walks nframe nodes; a region that misses a subtree walks fewer), profilers read it, apps do not need it.

4. **The ladder, wired** (`void acta_raster_render_lod(a, r, x, y, w, h, acta_lod lod)`): the region render at an earned rung —
   - `ACTA_LOD_FULL`: fills + text (byte-identical to `acta_raster_render` / `render_region`);
   - `ACTA_LOD_REDUCED`: fills + one placeholder bar per text LINE (the line's cell extent, clipped to the node's own rect — wireframe honesty: cheaper than glyphs, the same footprint, so the degraded frame's layout is inspectable and the upgrade repaints exactly the bar area);
   - `ACTA_LOD_SKELETAL`: fills only (bare structure — no text ink);
   - `ACTA_LOD_STALE`: nothing (the frame is dropped; the caller keeps the last raster).
   `w/h < 0` means the whole canvas. The RUNG is the caller's decision: the app measures cost and budget (against ACTA_CONSTANTS) and calls `acta_budget_decide`; the kernel stays clock-free (L1 — wall_ms is display-only, and the ladder's inputs are the app's measurements, not the kernel's).

5. **The walk is unified**: `render_walk(a, r, mode)` is the ONE code path — the full render, the region render, and every ladder rung differ only in the clip and the mode. The region law (inside the region, identical pixels) remains structural, not emergent; the rung law (FULL is byte-identical) is the same code by construction.

6. **The window consumer demonstrates the wiring** (`examples/acta_window.c`): the tour's declared cost model (12/30/80 ms against a 16.6 ms budget) drives the ladder across all three steps — FULL with 4 regions, REDUCED with 1 region, STALE dropping the frame (the raster keeps its pixels; the HISTORY is untouched — a dropped frame drops pixels, never acts). A real app measures its own render+blit time; the tour keeps the golden golden.

7. **Version v0.18.0** (a public struct grows fields + a new API — minor). The battery grows from 129 to **139 laws** (L4.20–L4.23: the two-disjoint-regions positive with the union as the fold, the touching merge, the cap with the union unaffected, the payload embedding; L5.21–L5.26: the full-walk baseline, the cull with the region law intact, the FULL-rung identity, SKELETAL's bare fills with zero glyph pixels, REDUCED's placeholder bars, STALE's nothing). The mutation baseline grows from 12 to **14** (M13 on raster.c: the cull dropped, killed by L5.22; M14 on present.c: the cap dropped, killed by L4.22 — raster.c joins the mutant files). The three tours' goldens regenerate (the payload gains the `"regions"` key; the window tour gains the ladder lines).

## Essence Check

### Q1. Which essence axis does this decision affect?

The propagation axis's frugality half: the readout's WHERE is now region-grained, the channel's WORK is now region-shaped (not just its writes), and the human-contract axis's budget ladder (L8's constants) finally commands something. Degradation is the coupling's honesty: when the machine cannot afford the full truth, it degrades DETAIL (bars for glyphs, fills for text) — never the ledger.

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: "two widgets changed on opposite sides" now costs two small repaints, not one full-width one — the damage report matches the intuition of what changed; the ladder is one call for the app instead of a hand-rolled degradation scheme (the placeholder bar is a KERNEL decision, so every app degrades the same way); `walked` makes "the channel is frugal" a number, not a claim.

### Q3. Is there a gap between the claim and the implementation?

The culling law is pinned by L5.22 (walked falls below the node count while the region law holds — the cull cannot change pixels); the cap by L4.22 (over-cap merges, the union unaffected); the rung law by L5.23 (FULL is byte-identical), L5.24/L5.25 (SKELETAL: zero glyph pixels; REDUCED: bars, not glyphs), L5.26 (STALE: nothing). M13/M14 pin that the cull and the cap are actually enforced.

### Q4. What is the cost, and who can verify it?

The summaries are one post-order pass per frame (O(n), folded into the existing frame_push); the region list is bounded by the cap (8 rects — constant); the merge is O(1) amortized per added rect (touching merges as they arrive; the cap's closest-pair scan only fires over-cap). Anyone verifies with `make test_acta` (139 laws) and `scripts/mutation_baseline.sh` (14/14).

### Q5. What are the counterexamples?

A caller who wants the regions RESTORED (a full region list, unbounded): refused — a damage list that grew with the tree would be a second tree; over the cap the union is the honest answer (the box never under-reports). A caller who wants the KERNEL to measure cost: refused by L1 (the kernel is clock-free; the app's measurements drive the ladder). A caller who wants per-node LOD (a rung per subtree): refused — the ladder is frame-grained (the budget is the frame's, not the node's); per-node degradation is a policy the app can build ON the ladder (render the frame SKELETAL, then REDUCED the regions that matter most).

## Verification

- `make test_acta` — 139/139 laws (the ten new: L4.20–L4.23, L5.21–L5.26).
- `scripts/mutation_baseline.sh` — 14/14 killed (M13/M14 new; raster.c joins the mutant files).
- `make check-examples` — both stdout tours golden (regenerated: the payload gains `"regions"`).
- The window tour under Xvfb — regenerated golden, two runs byte-identical; the ladder lines show FULL(4 regions) / REDUCED(1 region) / STALE(drop).
- `make fuzz_acta` — 20,000 iterations, all invariants held (I7's twin-render check covers the unified walk).
- All gates green; cmake track 18/18.

## Consequences

### Positive

- Disjoint changes cost disjoint repaints — the A3 residual's headline fix, measured by the window tour (4 regions re-rendered, 2 nodes walked on the click step).
- The cull makes the region render's WORK proportional to the region, not the tree.
- The ladder is real: every app gets the same degradation vocabulary (bars, fills, drop) for one call.
- `walked` gives frugality an observable — the culling law is a number, not a story.

### Negative

- `acta_trace` grows 132 bytes (8 rects) — the struct is embedded per consumer (recompile; the ABI break is the minor version's cost).
- The placeholder bar's look is a KERNEL decision (one bar per line, the cell extent) — apps that want a different degraded look get to choose between bars and nothing.

### Neutral but real

- The summaries ride the committed nodes (a struct `acta_node` layout change — the dependency-tracked build from ADR-0108 makes this safe on the local track now).
- Touching regions merge; a caller who wants them separate for audit reasons reads the payload's list (the merge is the RENDER's frugality, not the audit's truth — the box is the audit's whole truth).

## Known issues

- **Issue**: the cap merges by proximity, so the region list is not canonical across apps with different rect layouts. **Why accepted**: the list is a RENDER hint (bounded, deterministic for a given frame); the audit truth is the box (exact). **Tracking**: none.
- **Issue**: REDUCED's bar covers the line extent, so multi-line text degrades to a stack of bars — the line COUNT is visible, the words are not. **Why accepted**: that is the point (layout inspectable, glyphs dropped); the words are in the ledger.

## Alternatives Considered

### A dirty-rects cache (the channel tracks its own history)

What: the raster remembers its last pixels and diffs against the new render. Why rejected: a second truth source about what is on screen (the ledger's damage answer exists precisely so the channel does NOT need one), and the pixel diff costs more than the region render it would save.

### Per-node LOD flags (the tree declares its degradation)

What: nodes carry a "degradable" flag; the walk decides per node. Why rejected: the budget is the FRAME's (the ladder's contract); per-node policy is an app concern the app can build on top (render SKELETAL, then REDUCED the important regions). The kernel's vocabulary stays four rungs, frame-grained.

### A real spatial index (an R-tree over the nodes)

What: build a proper spatial index at commit. Why rejected: the subtree summary IS the index the flat array needs — one post-order pass, no extra structure, no invalidation discipline. An R-tree buys better asymptotics for overlapping trees; UI trees are shallow and sparse, and the constant factors would eat the win.

## Refutation Criteria

This decision is wrong if: (1) L5.22 fails (the cull changes pixels — the structural argument is wrong); (2) L4.22 fails (the cap's merge changes the union — the fold is not exact); (3) the FULL rung differs anywhere from the classic render (L5.23 — the unified walk is not unified); (4) a consumer measures the summaries as a bottleneck (they should be noise against the walk); (5) M13 or M14 survives.

## Regression Clause

If this leg is reverted, A3 re-widens to its three residuals, the L4.20–L4.23/L5.21–L5.26 laws retire, and the payload returns to the box-only shape (the goldens revert with it). The subtree summaries may stay (harmless, one pass) or revert with the leg.

## Paradigm Check

### P1. What problem does the system solve?

The coupling through confirmed history — whose channel now spends ink, work, and detail in proportion to what changed and what the human's budget affords, instead of in proportion to the tree's size.

### P2. What are the system's boundaries?

The kernel computes WHAT is owed (regions) and provides the DEGRADATION vocabulary (the rungs); the app measures cost and chooses the rung. The screen's pixel delta remains the channel's business, not the ledger's.

### P3. What are the system's primary abstractions?

The ledger, the fold, the damage answer — now region-grained — plus the LADDER: the frame-budget rungs, wired to the one walk, commanding the channel's detail.

### P4. What is persistent, what is transient?

The regions ride the frame entry (persistent, replayable); the summaries are per-frame derivations (recomputed at every commit); the clip and the walked count are transient per call.

### P5. Who may change what? (the permission model)

Only `acta_frame_end` writes regions (the readout's law); only `subtree_summarize` writes summaries (at commit); the raster's walk reads both and writes pixels. The app chooses the rung; the kernel never measures time (L1).

### P6. How does the system perceive itself?

The frame knows WHERE it owes ink at region granularity, and the channel knows how much it can afford to pay — the coupling's two ends negotiating through a shared, ledger-first-class answer.

### P7. Through what channel does a human perceive change?

Same channel, frugal spending: two disjoint changes are two repaints; a tight budget degrades to bars, then fills, then keeps the last frame — every step honest about what it dropped (the layout stays inspectable until the drop).

## CAVEATS

- `acta_trace` grew: embedded consumers recompile (the ABI break is the minor version).
- The region list is a bounded render hint (cap 8), not an audit structure — the union box is the audit's whole truth.
- STALE keeps the LAST raster's pixels; the app that wants a blank on drop paints it itself.

## HISTORY

- 2026-12-28: the battery's first draft of L5.24 counted non-white pixels to prove SKELETAL drops text — and found the metric blind: glyphs recolor pixels the colored fills already inked, so "ink" could not see them. The fix (count BLACK pixels, the glyphs' own color) is the committed form; the lesson (a degradation law needs a metric that can SEE the degradation) is recorded here.
- 2026-12-28: the first draft's frugal tree put the "far" subtree OFF-raster, expecting the full render to visit it — but the cull (correctly!) treats an off-canvas subtree as missing the clip. The committed law builds the far subtree ON the raster and uses a left-half region to cull it: the culling law is about the CLIP, not the canvas.
- 2026-12-28: M14's first run SKIPped (pattern not found): the sed pattern's `*` is a BRE quantifier — the star in `*nr` needed escaping. The mutation script's patterns now escape their stars; the SKIP-vs-KILLED distinction caught the drift before it lied.

## References

- ADR-0106 (the damage leg — the box this leg refines into regions)
- ADR-0097 (the ladder's constants and its unwired status this leg closes)
- ADR-0108 (the dependency-tracked build that made the struct changes safe)
- Scheifler & Gettys, the X Window System (1987/1988) — exposure regions
- Clark, "Hierarchical Geometric Models for Visible Surface Algorithms", CACM 19(10), 1976 — LOD
- The limitations ledger's A3 row (the residuals this leg closes)
