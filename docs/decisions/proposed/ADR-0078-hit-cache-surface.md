# ADR-0078: the hit cache — a back-map memoized beside the shape stream

## Status

Proposed (v0.10.1)

## Context

ADR-0075 (the shaped hit-test) registered, in its Known issues: *"One
full HarfBuzz shape per query (no hit cache) — the per-click cost is
one shape call; a cache is the registered successor surface when
profiling demands it."* ADR-0077 (the shape cache, same day) built
the registry this ADR rides: per-face tables, direct-mapped slots
keyed by the original string, with the shaped glyph stream stored
per slot. The hit path runs the identical pipeline one more time per
click — the same shape, the same reorder, only to walk it backward.
Memoizing the *backward* view of a shape the cache already holds is
the natural completion of ADR-0077: one slot now serves both the
draw walk (forward) and the hit walk (backward).

## Decision

Extend the shape cache's line entry with a back-map: per glyph, the
pair `(hit_off, hit_adv)` — the LOGICAL byte offset a hit inside
that glyph's advance must return, and the visual advance the replay
walk consumes. The hit path checks the map first: a hit answers
directly (no hb_buffer, no shape, no FriBidi call). A miss walks as
before and attaches the map to the slot right after
(`shape_store_hitmap`; silently no-ops if the line was evicted in
between — the answer is correct either way, only the memoization is
lost).

Both full-rung branches are wired (FriBidi: the map is built from
the walk's own `map_v2l`/`byte_off` tables — exactly what a replay
would derive; no-FriBidi: `cluster` doubles as the offset, the
walk's advances as the map). The map shares the slot with the draw
stream: same key, same lifetime, freed by the same eviction and the
same `clear_all` (which now frees `hit_off`/`hit_adv` with
everything else).

## Alternatives Considered

1. **A separate hit-cache registry.** Rejected: the draw stream and
   the hit map are two views of ONE shape; separate registries would
   double the eviction pressure and invite the two views to disagree
   (the exact class HC2 exists to forbid).
2. **Cache (x → offset) pairs directly.** Rejected: the query space
   is every pixel width; a per-x table is unbounded and ages badly.
   The per-glyph map is O(glyphs) and answers every x.
3. **Replay the draw stream forward and subtract.** Rejected: the
   draw stream lacks the visual→logical back-map (FriBidi's
   `map_v2l` is the hit path's own knowledge); deriving it from the
   draw stream would re-run FriBidi — the cost this ADR removes.

## Consequences

`px_text_hit_shaped` gains a lookup at entry (full rung) and a
memoize at exit; between them the existing walk is unchanged. The
per-slot memory grows by two `int[n_glyphs]` arrays — bounded with
the slot, freed on eviction and on `clear_all`. The public API is
unchanged; the answer contract is byte-identical.

## Validation

`tests/test_hit_cache.c` (HC1-HC4): HC1 replay-identity (every x,
first hit == second hit — the wrong-cache-is-worse-than-slow-cache
invariant); HC2 draw/hit coexistence in one slot (interleaved draw
and hit, both stable); HC3 a 48-line eviction storm (every hit equals
its fresh-walk answer); HC4 clear_all → fresh font rebuilds from a
walk, never from stale. Self-degrades to SKIP below the full rung
(Windows CI prints the informative line; Linux asserts).

## Refutation Criteria

This decision is wrong if: a replayed map returns a different offset
than the walk that built it (HC1/HC3 — the likeliest shape is the
map and the stream disagreeing after interleaved use, which HC2's
pair exists to catch); or a stale map survives clear_all (HC4); or
the no-FriBidi map (cluster-as-offset) diverges from what the
FriBidi rung would compute on LTR-only text.

## Regression Clause

A successor may move the map into the draw walk itself (building it
during the store, one pipeline pass total) or age it independently
of the stream. The replay-identity invariant (HC1) and the
coexistence invariant (HC2) survive unconditionally; no successor may
let the two views of one slot disagree.

## CAVEATS

The map memoizes the ANSWER, not the query: two different x values
inside the same glyph advance return the same offset by design (the
grapheme-boundary anchoring ADR-0075 documented) — that is the hit
surface's contract, inherited verbatim, not a cache artifact.

## Known issues

1. `shape_store_hitmap` no-ops when the line was evicted between the
   walk and the memoize — a lost memoization, never a wrong answer
   (the answer was already computed by the walk).
2. The map is per-glyph, not per-x (the chosen bound); a WM that
   reports sub-advance hover positions still gets grapheme-boundary
   anchors — the documented ADR-0075 granularity, unchanged here.

## HISTORY

- 2026-12-13: proposed (third post-restoration surface; completes
  ADR-0077's registry by memoizing the backward view; closes the
  hit-cache deferral ADR-0075 registered).

## References

- ADR-0075 (the shaped hit) — the registration this closes; the
  walk whose backward view is now memoized.
- ADR-0077 (the shape cache, same day) — the registry this ADR
  extends (the slot, the eviction, the clear_all hook).
- HarfBuzz manual, §Clusters — MONOTONE_GRAPHEMES cluster values,
  the no-FriBidi map's offset source.
- FriBidi `fribidi_log2vis` map output — the visual→logical table
  the FriBidi map is built from.

## Paradigm Check

### P1. No re-assignment: the memoization lives inside the hit surface, same file, same layer; it adds a cache, not a boundary.
### P2. No new escape: the map is built from tables the existing walk already held; nothing new is called.
### P3. Full rung only; the suite self-degrades (SKIP) below it — the same policy as ADR-0077 and every shaping surface.
### P4. The invariants: replay-identity (HC1), draw/hit coexistence (HC2), clear-completeness (HC4) — all machine-checked.
### P5. Trade-off: per-glyph map (bounded, answers every x) vs per-x table (unbounded) vs re-walking the draw stream (re-runs FriBidi). The per-glyph map won on all three axes.
### P6. Falsifiable: HC1/HC3 are the refutation legs; the Refutation Criteria name the disagreement and staleness shapes.
### P7. Claims exactly the memoization of the walk's own answers; no claim about sub-advance precision (that is ADR-0075's documented granularity, inherited).
