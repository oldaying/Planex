# ADR-0079: cluster-level breaks — the wrap's soft opportunities gated by true shaping boundaries

## Status

Proposed (v0.10.1)

## Context

ADR-0072 (the line-breaking surface) registered, in its Known issues:
*"break opportunities are computed on codepoint classes (the
grapheme-approximation), not on shaped clusters — a break inside an
Arabic ligature is prevented only by the grapheme rule... (the
cluster-level variant is the registered successor)."* With ADR-0077
(shape cache) and ADR-0078 (hit cache) in place, the TRUE cluster
boundaries already exist in memory: the hit map's `hit_off` array IS
the per-glyph cluster-start list. This ADR wires that list into the
wrap as a gate on soft opportunities — the third and last of the
text-domain's cache-driven successors.

## Decision

Two pieces:

1. `px_text_cluster_starts(utf8, font, out, max)` in font_shaping.c
   — a query returning the TRUE cluster-start byte offsets. Served
   from the hit cache's map (the same slot that serves draw and
   hit); a cold line runs one hit (the walk memoizes the full map)
   and reads it back. Degraded rungs (bitmap font, no HB, memoize
   lost to eviction) return -1 — the caller falls back to the
   codepoint rule, behavior identical to the pre-ADR wrap.

2. The wrap's soft-opportunity recording (both BREAK_AFTER and
   BREAK_BEFORE) is gated by `is_cluster_start(byte_off)`: a binary
   search over the sorted boundary list, built once per wrap call.
   Gate off (-1) = the grapheme rule alone, the documented degrade.

The hard breaks (`\n`) and the overlong-word hard split are NOT
gated: progress must be guaranteed (W7's contract) — a hard split
may land mid-cluster when the alternative is no split at all; that
is the honest precedence, same as UAX #14's own mandate.

## Alternatives Considered

1. **Re-shape the line inside the wrap.** Rejected: the wrap runs
   per keystroke in an editor loop; re-shaping it there duplicates
   the exact cost the cache family removed. The query reads a map
   the memory already holds.
2. **Store the boundary list as a fourth array per slot.** Rejected:
   `hit_off` IS the boundary list; a fourth array would be a second
   copy of the same data, inviting drift (the class HC2 exists to
   forbid).
3. **Gate hard splits too.** Rejected: breaks progress > boundary
   purity; an unbreakable overflow line must split somewhere, and
   the split point is the width's choice, not the shaper's.

## Consequences

`px_text_wrap`'s walk gains one binary search per soft opportunity —
bounded by log2(glyphs). The gate is per-call state (`g_cs_list`,
256 entries) — single-threaded per the v0.6 window contract. Public
API: one new query function; the wrap signature is unchanged.

## Validation

The wrap suite's CL legs: CL1 every line start (beyond line 0) is a
true cluster start — asserted against the query's own list on the
full rung, SKIPped (informative) below it; CL2 the query is stable
across calls. Plus HC5, the regression leg this ADR's work forced:
a COLD hit (no preceding draw) must memoize its map — the original
hit-map attach only worked when a draw had already stored the line;
the slot now creates itself. The 21 W legs all still pass (the gate
never regressed them).

## Refutation Criteria

This decision is wrong if: a full-rung soft break lands off a
cluster start (CL1); the query and a fresh walk disagree (CL2); the
gate degrades a rung that should have it (a bitmap font's grapheme
rule IS exact there — the degrade is correct by design, documented);
or gating slows the wrap measurably (not asserted; the log-bound
search is the design answer).

## Regression Clause

A successor may age the gate list per font instead of per call, or
move the gate into the walk's own opportunity recording. The
degrade contract survives: below the full rung, and on memoize loss,
the wrap behaves exactly as the pre-ADR codepoint rule. No successor
may gate hard splits.

## CAVEATS

The gate is best-effort per call: a line evicted between the walk's
gate build and its use reads the grapheme rule (the cost-not-
incorrectness trade — a wrap may place a soft break the shaper would
forbid, never the reverse: an over-tight gate would drop breaks and
overflow lines, which the W2/W7 bounds would catch).

## Known issues

1. `g_cs_list` is 256 entries: lines with more glyphs gate on the
   first 256 boundaries (beyond that, the search misses and the
   position degrades to the grapheme rule) — an honest bound, same
   class as SHAPE_CACHE_LINES.
2. The query's cold path runs one throwaway hit (`x = 1<<20` →
   past-the-end): its return value is discarded, only the memoized
   map matters — documented so nobody "fixes" the dummy call away.

## HISTORY

- 2026-12-13: proposed (fourth post-restoration surface; the last of
  the cache-family successors — draw (0077), hit (0078), and now
  wrap read from one slot).

## References

- ADR-0072 (the line-breaking surface) — the registration this
  closes; the wrap whose opportunities are now gated.
- ADR-0077 / ADR-0078 (the cache family) — the registry and the map
  this ADR reads from.
- Unicode UAX #29 (text segmentation) — the grapheme rule the
  degraded rung falls back to.
- HarfBuzz manual, §Clusters — MONOTONE_GRAPHEMES, the boundary
  semantics the map carries.

## Paradigm Check

### P1. No re-assignment: the gate lives inside the wrap's own walk; the query lives in the shaping surface beside its cache. Both stay in their layers.
### P2. No new escape: the boundary list is read from state the cache family already holds; nothing new is called.
### P3. Full rung gates; the degraded rungs keep the codepoint rule — CL1 SKIPs below it, asserting nothing it cannot (the honest-suite policy).
### P4. The invariants: soft breaks land on true cluster starts (CL1); the query equals a fresh walk (CL2); cold-hit memoization works (HC5 — the regression this ADR's work caught in its sibling).
### P5. Trade-off: gate hard splits too (boundary purity) vs progress guaranteed. Progress won, the UAX #14 mandate; the gate covers exactly the soft class.
### P6. Falsifiable: CL1/CL2/HC5 are the refutation legs; the Refutation Criteria name the over-tight-gate failure mode (dropped breaks → overflow) as one W2/W7 would catch.
### P7. Claims the gate on the full rung and the identical-to-legacy degrade below it; no claim about sub-256-glyph lines (the documented honest bound).
