<!--
freshness: { owner: "oldaying", reviewed: "2026-12-28" }
-->

# ADR-0106: The damage leg — the readout learns where, the channel learns to re-render only that

## Status

Proposed (2026-12-28)

## Context

Two registered gaps meet in this leg. The limitations ledger's A3 row: "Full re-render per raster call … no incremental repair, no LOD wiring to the channel yet; L4's readout measures what changed, the app decides when to re-render." And ADR-0102's Known Issues: "no SHM/GPU; full-frame XPutImage per blit … the repair readout (L4) tells the app what changed; blit cadence is the app's." Both say the same thing: the kernel knows WHAT changed (the repair readout's added/removed/changed counts) but not WHERE, and the pixel channel can only paint everything.

The concept this leg derives is older than the kernel: the X Window System's exposure events (Scheifler & Gettys, *X Window System: C Library and Protocol Reference*, 1988 — the tradition's original home) told the client WHICH rectangle to repaint, because the server had forgotten the pixels; every compositing window system since carries the same answer forward. What Acta adds is the derivation: the box comes from the tree's typed diff inside the single frame gate — an audited, replayable entry in the shared record — not from the platform's memory of lost pixels.

The repair readout was always half an answer. "changed: 1" tells the caller a repair happened; it does not tell the caller which rectangle of its screen owes ink — the number a compositor, a window blitter, or a damage-tracking renderer needs. The information exists inside the kernel at frame_end (the diff walks per-path signature rows, and the rows' nodes carry rects) and then falls on the floor.

The design question: **how does a projection-only channel repaint less without becoming a truth source?** The answer has two halves that only work together: the readout grows a WHERE (the damage box — the union of every changed node's rect, both areas for a moved node), and the channel grows a region render (the same one walk, clipped). Neither caches anything; neither invents anything; the pixels remain a pure function of the committed frame.

## Decision

1. **`acta_trace` gains the damage box** (ADR-0106's readout half): `damage_x/y/w/h` + `has_damage` — the bounding box of everything that owes ink: every added/removed/changed node's declared rect, **unioned; a changed node contributes BOTH its old and its new area** (it stopped painting where it was — the vacated area repaints too); nodes without rects paint nothing and do not extend it; **a rect with non-positive extent covers no pixels (the same containment `fill_rect` and `acta_hit` use) and owes nothing**. `has_damage` is false when nothing changed or nothing that changed declared a paintable rect: no region owes a repaint.

2. **The damage box is ledger-first-class**: the frame entry's payload embeds it (`"damage":[x,y,w,h]` or `"damage":null` beside the rest of the readout) — what owed ink is part of the shared history, replayable and restorable like everything else. The tours' goldens grow the field (regenerated, byte-deterministic as ever).

3. **`acta_raster_render_region(a, r, x, y, w, h)`** (the channel half): the SAME one walk `acta_raster_render` makes — the shared `render_walk` — with every write, the canvas clear included, clipped to the sub-rectangle. **The region law: inside the region the pixels are identical to a full render; outside it they are untouched** — battery-pinned (L5.19) and campaign-pinned (the fuzz I7 grows the region comparison over random frames). The clip is transient state on the raster for the duration of one call, never between calls (the raster's persistent truth is just the pixels — the no-second-truth law, kept). Bounds clip to the raster; an empty or negative-extent region repaints nothing.

4. **The two halves compose into the window consumer's pattern** (L5.20, the leg's capstone law): keep the old raster, read the damage box, `render_region` exactly it, blit exactly it — the raster matches the new frame inside the box and preserves the old pixels outside. The damage box is integer-safe for the common case; the caller converts doubles to its pixel grid (the tours use aligned rects).

5. **Version v0.15.0** (a public struct grows fields + a new API — minor, not patch). The battery grows from 104 to **113 laws** (L4.6–L4.11: the union, the both-areas rule, the identical-frame no-op, the rectless no-op, the zero-extent no-op, the payload embedding; L5.19/L5.20a/L5.20: the region law with the empty-region no-op, the move's damage, the incremental pattern). The mutation baseline grows from 9 to **10** (M10 on present.c: the zero-extent guard neutered, killed by L4.10). The fuzz I7 grows the region-law check.

## Essence Check

### Q1. Which essence axis does this decision affect?

The audit axis (the readout now answers WHERE, and the answer is history) and the cost axis (the human-facing channel can spend ink where it is owed — the ~10 bits/s side's budget was always the constraint the constants layer prices).

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: "what changed" and "where to repaint" become one answer in one place; the window consumer's re-render loop shrinks to two calls (region render + region blit); the damage box is the same concept as the platform compositors' damage region — the vocabulary the window world already knows, now kernel-honest.

### Q3. Is there a gap between the claim and the implementation?

The region law is pinned both ways (identical inside, untouched outside, over a fixed region in the campaign and over the damage box in the battery). The honest residual: the damage box is a bounding box, not a minimal region list (a change in two distant corners repaints the strip between them through the box) — registered below.

### Q4. What is the cost, and who can verify it?

The diff loop already walked the rows; the union is O(1) per changed row. The region render saves the walk's writes, not the walk itself (the tree is walked fully either way — registered below). Anyone verifies with `make test_acta` (113 laws) and the regenerated goldens.

### Q5. What are the counterexamples?

A caller wanting per-rect damage lists: gets a bounding box — one rect, one blit; the list is a registered refinement. A caller wanting the channel to cache the previous frame and auto-diff pixels: refused — that is a second truth source, the exact defect the channel's law exists to prevent; the kernel diffs the TREE (typed, cheap, auditable), never the pixels.

## Verification

- `make test_acta` — 113/113 laws (the nine new: L4.6–L4.11, L5.19/L5.20a/L5.20).
- The goldens regenerate byte-deterministically (counter, pixels, and the window tour under a raw Xvfb — two runs `cmp`-identical, the CI smoke's own probe).
- `make fuzz_acta` — 3,000+ iterations with the region law inside I7.
- `scripts/mutation_baseline.sh` — 10/10 killed (M10 new).
- clang-tidy (the curated set) on present.c/raster.c: clean; all gates green; both build tracks build.

## Consequences

### Positive

The window leg's known cost (full-frame blits) narrows to damage-sized blits; the readout's answer is complete enough to drive compositing; the payload carries it (replay shows what the screen owed); the region render is the same code path as the full render (structural identity, not emergent).

### Negative

The frame payload grows ~30 bytes per frame entry (the damage fields); `acta_trace` grew fields (a recompile for embedded consumers — v0.x's honest price, versioned minor).

### Neutral but real

The bounding box over-covers sparse changes; the region render still walks the whole tree (the write savings are the point, not the walk savings); the caller converts the double box to its pixel grid.

## Known issues

- **Issue**: the damage box is a single bounding rectangle, not a region list. **Why accepted**: one rect is one blit decision; a list is a compositor's data structure, and the kernel's job is the honest minimal answer, not the platform's full machinery. **Tracking**: the region-list refinement (a registered future leg; the payload's JSON shape `"damage":[x,y,w,h]` deliberately leaves room for an array form). **Mitigation**: callers with truly sparse frames can diff per-subtree by mounting frames per region.
- **Issue**: the region render walks the full tree and clips the writes; it does not skip subtrees outside the region. **Why accepted**: subtree culling needs spatial indexing the tree does not carry (rects are declarations, not a BVH); the write savings already cover the blit cost, which is the window consumer's bottleneck. **Tracking**: the culling refinement, with the spatial index it would require. **Mitigation**: none needed at v1 scale.
- **Issue**: the damage box's coordinates are the tree's coordinate space; a scaled or translated display (a window resized, a zoom) must transform the box. **Why accepted**: the raster's law is already one-to-one (raster pixels ARE tree coordinates); scale/translate surfaces do not exist in the channel yet. **Tracking**: the resize leg (ADR-0102's registered next legs). **Mitigation**: transform the box with the same transform the caller applies to the raster.

## Alternatives Considered

### Pixel diffing in the channel (the raster remembers its last render)

What: the raster caches the previous frame's pixels and reports differing spans. Why rejected: a second truth source with memory — the channel's law is that pixels are a projection, never a truth; the cached diff would drift from the ledger's notion of change (an undo'd frame would "damage" everything with no entry to justify it).

### Per-node damage entries (one entry per changed node)

What: each changed node commits its own damage entry. Why rejected: the readout is ONE entry per frame by law (L4) — the frame is the audit unit; per-node entries would multiply the ledger by the tree size and make the dump unwritable.

### Dirty flags on nodes (the immediate-mode answer)

What: mark nodes dirty at set time; the render skips clean ones. Why rejected: dirty flags answer "who changed since the last paint", never "what shape was the repair" — the exact alternative L4's table rejects; and flags on the tree are state on a projection.

## Refutation Criteria

This decision is wrong if: (a) the region law fails anywhere the full render works (evidence: a pixel mismatch inside a region, in the battery or the campaign — then the clip is not equivalent to the full walk and the split was wrong); (b) the damage box misses ink a real repaint needed (evidence: a changed node whose vacated area was NOT covered — the both-areas rule is the load-bearing half, pinned by L4.7); or (c) the payload growth measurably hurts the fold (evidence: a compaction/restore cycle measurably slower at the same law count — then the damage belongs in a side channel, not the medium).

## Regression Clause

If a successor reopens this decision, the projection law survives for every channel they still govern: the damage answer lives in the readout (ledger-first-class), the channel re-renders through the SAME walk clipped — never a cached diff, never pixel memory, never a second truth. A successor may add region lists, subtree culling, and transformed damage; they may not put state in the raster or answers outside the ledger.

## Paradigm Check

### P1. What problem does the system solve?

Coupling a ~10 bits/s system to a GHz one; the budget the constants layer prices is the human's attention, and repaint is how the machine spends it. Damage-sized repaint is the budget made structural.

### P2. What are the system's boundaries?

The kernel ends at the damage box and the region render; the platform's compositor owns its own region machinery; between them: one rectangle, honestly derived.

### P3. What are the system's primary abstractions?

The eight laws, unchanged. The damage box is L4's WHERE; the region render is L5's channel with a narrowed aperture. No ninth law.

### P4. What is persistent, what is transient?

The damage box is persistent (it rides the frame entry — history remembers what the screen owed); the clip is transient (one call); the pixels remain the only channel state, as ever.

### P5. Who may change what? (the permission model)

Unchanged: the damage box is computed inside the single frame_end gate's diff; the region render mutates only pixels through the same walk.

### P6. How does the system perceive itself?

By folding its ledger — and the ledger now records not just what the repair cost but where the ink was owed; replay reproduces the screen's obligations exactly.

### P7. Through what channel does a human perceive change?

One typed presentation tree, rastered as ever — but the machine's half of the coupling now spends its frame budget where the change is, which is the whole point of a frame budget.

## CAVEATS

- "Incremental rendering" overclaims this leg: the WALK is still full-tree; the WRITES and the blit are damage-sized. A doc claiming sub-tree culling overreads it.
- The damage box is a bounding box: sparse changes overpay (the strip between two distant changes repaints). This is the registered simplicity trade, not a bug.
- The goldens changed (the payload grew the damage fields) — regenerated byte-deterministically; a consumer diffing payloads against v0.14 goldens will see the field appear, not a format break (the JSON gained a key; no key moved or renamed).

## HISTORY

- 2026-12-28: Proposed and landed in one batch (the damage leg; v0.15.0). No first-draft defects survived to verification — the leg's risk was the region render's equivalence, and the shared-walk refactor made the region law structural (the clip lives in raster_set, the walk is one function) before the battery ever ran. The goldens' diff is the leg's own semantics made visible: the first frame owes the whole tree (8,8,260,192), each click owes exactly the status bar (8,180,200,20) — the window consumer's full-frame blit narrowed 33x by the leg's own measurement.

## References

- Code: [src/acta/present.c](https://github.com/oldaying/Planex/blob/76db42f/src/acta/present.c) (the damage union in the diff loop + the payload embedding); [src/acta/raster.c](https://github.com/oldaying/Planex/blob/76db42f/src/acta/raster.c) (the shared render_walk, the transient clip, render_region); [include/planex/acta.h](https://github.com/oldaying/Planex/blob/76db42f/include/planex/acta.h) (the trace fields, the region API); [tests/test_acta.c](https://github.com/oldaying/Planex/blob/76db42f/tests/test_acta.c) (L4.6–L4.11, L5.19–L5.20); [tests/fuzz_acta.c](https://github.com/oldaying/Planex/blob/76db42f/tests/fuzz_acta.c) (I7's region law); [scripts/mutation_baseline.sh](../../../scripts/mutation_baseline.sh) (M10)
- The gaps it narrows: the limitations ledger's A3 row; ADR-0102's Known Issues (the full-frame blit)
- The laws it serves: ADR-0097 (L4 — the readout is ledger-first-class; L5 — one tree, every channel); ADR-0099 (the declared-visuals channel this leg narrows)
- The lineage: the platform compositors' damage tracking (X11's exposure events, Wayland's surface damage) — the concept the window world already knows, derived here from the repair readout instead of asserted by the platform
