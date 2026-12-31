<!--
freshness: { owner: "oldaying", reviewed: "2026-12-31" }
-->

# ADR-0125: The scaled raster — the pixel channel at an explicit scale

## Status

Proposed (2026-12-31)

## Context

The kernel's raster is 1:1: every logical unit is one pixel, and on a high-density display the system bitmap-stretches the result — Windows' own documentation names that the unaware application's fate: blurry. The 2026-12-31 from-zero instrument redesign set leg D: the raster must carry an explicit scale (the design's evidence — Apple's points and `backingScaleFactor`, the DIP, Android's `px = dp * (dpi / 160)`, the CSS reference pixel, Wayland's integer core scale and its n/120 fractional protocol, WebKit's 1/64-px `LayoutUnit` snapping at paint time — every quote grepped from a saved primary).

The redesign's draft said "round half away from zero, edges then widths" (the Wayland toplevel-size rule and WebKit's snapping, transplanted). The landed law is different, and the battery is why: the channel's own containment law — a rect covers the integer pixels whose top-left lies in it, the same rule `world_hit` uses — is CEILING-based, and the degeneracy constraint (a 1/1 raster must be the classic raster, byte for byte, or every golden and every pixel law moves) admits exactly one scaled form: **ceil(edge · s)**. It has every property the draft wanted — monotone edges mean adjacent logical rects paint abutting device ranges (no seam, no overlap), a 0.5-logical line at 2x is one device pixel, a 1.0 is two — and it degenerates to the channel's own law instead of replacing it. The redesign's rule was for window sizing; the channel's rule is for ink, and ink kept its own.

## Decision

1. **`world_raster_new_scaled(w, h, num, den)` and `world_raster_scale(r, &num, &den)` join L5's pixel face** ([src/world/raster.c](../../../src/world/raster.c)). The raster's pixels are DEVICE pixels; the tree's geometry — rects, text anchors, the damage box, `world_hit` — stays LOGICAL. The scale is num/den, both positive (a refused construction otherwise); `world_raster_new` is the 1/1 case.

2. **Every geometric edge maps by `ceil(edge · s)`** — the containment law, scaled: a logical rect covers the device pixels in `[ceil(lo·s), ceil(hi·s))`. The scale is computed once at construction (the one division in the channel); the product is double math and the law is the double's (deterministic; a decimal's hope is not a rule — the tree stays `double`, the LayoutUnit-style fixed-point refusal stands).

3. **The degeneracy law**: a 1/1 scaled raster renders byte-identically to the classic raster — the whole battery and all four goldens did not move. At an integer scale with INTEGER logical geometry, the scaled render is the 1:1 render's block replication (the Retina screen's own behavior for the same art); a fractional logical edge rounds through the scale instead — the containment law's truth, pinned separately.

4. **The text grid derives per font pixel**: the 8x16 cell is logical; each font pixel's device block is `[ceil(g·s), ceil((g+1)·s))` — monotone along the grid, so the blocks abut exactly at any scale, and at s=1 the block is the single classic pixel. The anchor margin (2 logical px) scales with the channel; the diacritic overlays ride the same grid.

5. **The cull compares through the scale, keeping today's exact comparison shape**: `bounds · s` against the device clip — at s=1 the product is the identity, so the WALKED counts the culling law pins did not move. Sound at any scale: a subtree's ink stays inside `[ceil(sb0·s), ceil(sb1·s))`.

6. **The region law holds in device pixels**: a region render at scale s equals the same-scale full render's region; outside untouched. The damage box stays logical; the CONSUMER maps it by ×s with one device pixel of slack, and L5.60 pins that the mapped box covers every changed pixel (two full renders at 2x, diffed, contained).

7. **Eleven battery laws** (L5.51–L5.60): degeneracy, the scaled containment, the hairline rule (0.5@2x = 1 device pixel; 1.0@2x = 2), adjacency at 3/2, block replication, the region law at scale, the damage-covering law, the text grid, the refused constructions, the query. Mutants M48 (the edge truncates — the containment loses its ceiling; killed by the adjacency law's `last == 13`) and M49 (the glyph grid stays 8x16 device; killed by the block-replication law) — **47/47**. The campaign renders twin scaled rasters at 2/1 and 3/2 under I7's twin oracle. The fault battery's raster-new scenario now routes through the scaled constructor: its refusal arms are the classic's own two allocations — no new arm, honestly stated rather than invented.

8. **The census rows move, machine-paired** (check 8): Laws 269 → **280**, Mutants 45 → **47**, Public functions 98 → **100**. Version **v0.23.2**.

## Essence Check

### Q1. Which essence axis does this decision affect?

The presentation axis (L5), pixel half: "what you can hit is what you can see" now holds at any scale — the hit is logical, the ink is device, and the containment law is the same law through the mapping. The audit axis moves with it: the LOD ladder and L8's budgets become measurable on high-density surfaces once the consumer wires the acquisition.

### Q2. Does it compress or increase human cognitive bandwidth?

Compression: one rule (`ceil(edge·s)`) instead of a per-scale layout discipline; the consumer's whole obligation is to acquire the scale per window and hand it to the raster. The hairline question ("how wide is a line?") answers itself from the containment law instead of a per-app decision.

### Q3. Is there a gap between the claim and the implementation?

The kernel half is pinned law by law. The consumer half is not built (limitations A13): no scale acquisition, no MIT-SHM/GPU path, no pacing, and no measurement on a real high-density display — the local machine has none. The consumers still blit 1:1; the scale is available to them.

### Q4. What is the cost, and who can verify it?

One int pair and one double per raster; the per-edge math is a multiply and a ceiling instead of a ceiling. Anyone verifies with `make test_world` (the degeneracy law is first among the new laws — the cheapest possible regression check); the campaign covers the twins at two scales nightly.

### Q5. What are the counterexamples?

A real workload demanding fixed-point logical geometry (the LayoutUnit road) would reopen the `double` tree — refused here; a fractional scale whose decimal expectations disagree with the double's product is not a counterexample but the rule (the CAVEAT); a GPU-only budget at 2x (R-D3 in the redesign) would narrow the frugal channel's claim to ≤1x until measured.

The figurehead: Scheifler & Gettys (X Window System, 1988) — the damage concept's own home; the scaled raster is that tradition's question asked of the world kernel: what the ink costs, per pixel, at whatever density the display has. Knuth (The TeXbook) joins by the same right: the device-independent design coordinate, rounded at the device — `ceil(edge·s)` is his rule with one edge instead of 26.6.

## Verification

- `make test_world` — **280/280 laws** (eleven new: L5.51–L5.60 as numbered in the battery).
- `make fault_world` — **768/768 law evaluations over 574 runs**, both modes; the raster-new scenario held through the scaled constructor.
- `scripts/mutation_baseline.sh` — **47/47 killed** (M48, M49 new).
- `make fuzz_world` — 20,000 iterations, all fourteen invariants held (I7's twins at 2/1 and 3/2).
- `make check-coverage` — PASS at the unchanged floors (14; the scaled path's arms covered by the laws and the rerouted scenario).
- `make check-examples` — all four stdout tours PASS (the degeneracy law's live proof: the goldens did not move).
- ASan+UBSan: battery, fault battery, campaign — clean.
- All gates green (build-sync, docs incl. the census's moved rows, essence, deprecation, compression, links, sections, lifecycle, adoption, freshness — the API reference names both new declarations).

## Consequences

### Positive

- The kernel's pixel channel stops being the "unaware application" of the density literature: the geometry is density-ready, and the 1:1 behavior is a pinned special case.
- The Retina behavior (block replication) falls out of the containment law for free — no second code path.
- The redesign's leg D lands with the consumer half cleanly carved off (A13), the same carve as legs A and B took.

### Negative

- Every geometric site in the channel now routes through the scale (a multiply per edge — measurable, not free).
- Two more public declarations to keep paired with the API reference (100, machine-checked).

### Neutral but real

- The degeneracy law makes any future geometry change pay in goldens first — by design.
- The cull's comparison keeps today's shape through the scale, at the cost of a subtler soundness argument (bounds ⊇ ink, per the Decision's clause 5).

## Known issues

- **Issue**: no consumer wires the scale yet; the windows still blit 1:1. **Why accepted**: A13 registers the consumer leg (acquisition, MIT-SHM/GPU, pacing); the kernel half is what the thesis owns.
- **Issue**: the LOD ladder's budgets have never been measured on a real high-density display. **Why accepted**: no such display exists here; the measurement is the consumer leg's, in CI or on hardware.
- **Issue**: a fractional scale's decimal expectations can disagree with the double's product by a pixel. **Why accepted**: the law is the double's, deterministic and twin-agreed; the CAVEAT states it; the LayoutUnit road was refused.

## Alternatives Considered

### Round half away from zero (the redesign's draft rule)
What: map edges by rounding, the Wayland toplevel rule. Why rejected: the channel's containment law is ceiling-based, and the degeneracy constraint (1/1 = byte-identical, or every golden moves) admits only `ceil(edge·s)`. The draft's rule was for window SIZES; the landed rule is for ink, and ink kept its own.

### Fixed-point logical geometry (LayoutUnit)
What: move the tree to 1/64-px fixed point. Why rejected: a change to L5's data model for a benefit realized only at paint time; the kernel stays `double`, the snapping is the channel's.

### Integer scales only
What: allow num/den only when the result is integral. Why rejected: Wayland's fractional scale is n/120 and Windows ships 125%/150%; the 3/2 twin renders in the campaign exist precisely to keep that case honest.

### Scale the tree, not the raster
What: pre-multiply every node's rect by s at build time. Why rejected: a second truth (the tree's geometry would depend on the target), and the damage box / hit tests would move with the display.

## Refutation Criteria

This decision is wrong if: (a) a 1/1 scaled raster differs from the classic by a pixel (the degeneracy is broken — the whole leg is then a rewrite, not a generalization); (b) two logical rects sharing an edge show a seam or an overlap at ANY scale (adjacency is the law that makes layout composable); (c) the mapped damage box fails to cover a changed pixel at some scale (the consumer's blit contract is broken); (d) a real fractional-scale display shows artifacts the double's product cannot explain (the CAVEAT was not enough).

## Regression Clause

If a successor reopens this decision, the invariants that survive: the degeneracy at 1/1; adjacency at every scale; the region law in device pixels; the damage box logical with the consumer mapping; the cull's soundness (bounds ⊇ ink through the scale). What may be reopened: the edge rule (only with a migration that moves every golden deliberately), the fixed-point tree, and the consumer half (acquisition, delivery, pacing).

## Paradigm Check

### P1. What problem does the system solve?
The ledger that shows itself — now at whatever density the display has, with one geometry and one ink rule.

### P2. What are the system's boundaries?
The kernel stops at the device pixels in memory; the scale's acquisition and the pixels' delivery are consumers.

### P3. What are the system's primary abstractions?
Unchanged. The raster gains a scale; the frame, the fold, the hit stay logical.

### P4. What is persistent, what is transient?
The frame is persistent; the pixels are transient — the scale does not enter the ledger (the dump is byte-identical at any scale, by the same law that kept the engine out of it).

### P5. Who may change what?
The consumer chooses the scale (it owns the window); the kernel maps every edge by it. The tree's authors never see a device pixel.

### P6. How does the system perceive itself?
`world_hit` answers in the tree's units at every scale — the picture is the world's, not the display's.

### P7. Through what channel does a human perceive change?
L4's readout — logical, as ever — and the damage box the consumer maps by ×s; the ink changes, the ledger does not.

## CAVEATS

- The scale product is double math; the law is the double's. A decimal's expectation (8.4 logical at 5x "should" be 42) can differ by a pixel — deterministic, twin-agreed, and stated here rather than hidden.
- The block-replication law needs INTEGER logical geometry; fractional edges round through the scale (the containment law's truth — a half-pixel edge can split a block, which is what the containment law says it should do).
- The cull keeps today's comparison shape multiplied by s: sound (bounds ⊇ ink) but not the tightest possible cull at fractional scales; the WALKED pin chose conservancy over tightness.
- What a real display shows remains unmeasured until the consumer leg lands; the laws measure the mapping, not the glass.

## HISTORY

- 2026-12-31: Proposed and landed in one batch (the scaled raster; v0.23.2). The instrument's scars: the block-identity law's first draft ran on a frame with a fractional rect — the law is only true for integer logical geometry (the probe and the battery disagreed; the law now carries its own integer frame, and the fractional half is pinned by the containment law); the first M48 mutant line carried an unescaped `*` in its sed pattern (a star quantifier, not a literal) — the baseline SKIPped it and said so, which is the baseline doing its job.

## References

- Code: [src/world/raster.c](../../../src/world/raster.c) (the scale, `sceil`, `glyph_bit`, the scaled cull); [include/planex/world.h](../../../include/planex/world.h) (the two declarations and the scale contract); [tests/test_world.c](../../../tests/test_world.c) (L5.51–L5.60); [tests/fuzz_world.c](../../../tests/fuzz_world.c) (the twin scaled renders); [tests/fault_world.c](../../../tests/fault_world.c) (the raster-new scenario through the scaled constructor).
- The charter: [docs/reference/testing.md](../../../docs/reference/testing.md) — the census's moved rows.
- The redesign: the 2026-12-31 from-zero instrument survey (Apple's High Resolution docs; Microsoft's High DPI overview and the DIP; Android's `px = dp * (dpi/160)`; W3C's reference pixel; Wayland's `scale` and the n/120 fractional protocol; WebKit's LayoutUnit — every quote grepped from a saved primary in the workspace's instrument research).
- The tradition: R. W. Scheifler & J. Gettys, "The X Window System", ACM TOIS 5(2), 1986/88 — the damage concept's home; D. E. Knuth, The TeXbook, 1984 — the design coordinate rounded at the device.
