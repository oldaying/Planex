# ADR-0077: the shape cache — a line shaped once, replayed from cache

## Status

Proposed (v0.10.1)

## Context

ADR-0070 (the shaped-text surface) registered, in its Known issues #1:
*"The shaped path is slower than the codepoint path (a full HB shape
per draw) — the cache exists for rasterization, not for shaping; a
shape-cache is the successor surface ADR-0075 registered."* The
2026-12-13 restoration cycle left all four workflows green at
67b19fc; ADR-0076 (PRIMARY selection) was the first post-restoration
surface. This is the second, chosen from the successor inventory
because the infrastructure precedent already exists in-repo: the
per-face glyph-raster cache (`g_shaped_tables`, direct-mapped, 256
slots) is exactly the pattern a line-shape cache needs, and the
editor-loop reality (the same line redrawn per keystroke/caret blink)
makes shaping the dominant per-frame cost it eliminates.

## Decision

Cache the shaped glyph STREAM (the array of `{gid, x_off, y_off, adv}`
records) per `(face, original-string)` pair. On a hit, the draw
replays the stream directly — no `hb_buffer`, no `hb_shape`, no
FriBidi reorder (the stream is the *visual* order; replaying it is
the whole point). On a miss, the pipeline shapes as before and the
walk collects the stream, then stores it with the drawn width.

The registry mirrors the glyph cache's shape: per-face tables
(`g_shape_tables`, 16 faces), 32 lines each, direct-mapped on a
31-multiplier string hash. A collision evicts — the honest degrade
is cost (one re-shape), never incorrectness (the SC4 leg asserts
this under a 48-line eviction storm). `px_shaped_cache_clear_all`
(the `px_font_free` hook) now frees the text copies, the rec
streams, and resets the tables — SC3 asserts a fresh font re-shapes
correctly after a clear.

Both full-rung branches are wired: the FriBidi branch (cache keyed
by the ORIGINAL logical string — the visual stream is a function of
it) and the no-FriBidi LTR branch (raw string key). The degraded
rungs (no FT/HB) have no shaping and therefore no cache — nothing
changes there.

## Alternatives Considered

1. **Cache at the width level only (the measure path).** Rejected:
   the draw would still shape per call; the dominant cost stays.
2. **Key by (face, string hash) without storing text.** Rejected:
   hash-only keys collide semantically (different strings, same
   hash) and would render the WRONG stream — a correctness bug
   wearing a cache's clothes. The slot stores its text copy and
   `strcmp` confirms (the same discipline as the glyph cache's
   `key == gid` check).
3. **LRU with age bits.** Rejected for now: 32 lines per face
   covers an editor's visible working set; direct-mapped eviction
   is one re-shape, measured in microseconds, vs. the bookkeeping
   cost and bug surface of aging. A successor may upgrade the
   policy; the Regression Clause keeps the door open.

## Consequences

`px_fb_draw_text_shaped` gains a lookup at entry (full rung only)
and a store at exit; between them the existing walk collects the
stream (one `if (stream)` per glyph — negligible). Memory: 32
lines/face of `(text copy + n*12-byte recs)` — bounded, freed on
`clear_all`. The public API is unchanged; the width contract is
byte-identical (the stored width is the drawn width).

## Validation

`tests/test_shape_cache.c` (SC1-SC4): SC1 hit-identity (width AND
pixel-identical replay — the cache that alters rendering is wrong,
however fast); SC2 cross-line independence; SC4 a 48-line eviction
storm (every hit equals a fresh miss, pixel-verified); SC3 clear_all
via `px_font_free` then a fresh font re-shaping correctly. The suite
self-degrades to SKIP on the no-FT/HB rungs (Windows CI prints the
informative line; Linux runs the full assertions).

## Refutation Criteria

This decision is wrong if: a hit replays a different rendering than
a fresh miss would (SC1/SC4 fail — the likeliest shape is a stale
entry after text mutation, which the immutable-per-call contract
excludes but only the legs prove); or clear_all leaks (the shadow
arrays' ownership); or the no-FriBidi branch and the FriBidi branch
disagree for the same string (cross-branch key inconsistency).

## Regression Clause

A successor may upgrade the eviction policy (LRU/ARC), grow the
table, or move the cache into the `px_font` object (killing the
face-keyed registry). The hit-identity invariant (SC1: a hit's
rendering is pixel-identical to a miss's) survives unconditionally;
clear_all's completeness (SC3) survives; no successor may return a
stale stream for changed text.

## CAVEATS

The cache is per-process, not per-font-object: two `px_font` handles
on the same FT_Face share a table (by design — the face is the
shaping domain). A font whose file changes on disk beneath the same
face pointer (unsupported usage everywhere in this repo) would read
stale entries: the documented boundary, same as the glyph cache.

## Known issues

1. The hash is 31-multiplier on bytes: fine for cache indexing
   (strcmp confirms), never for identity (the slot stores text).
2. Very long lines (a whole paragraph as one "line") evict the
   table rapidly; the wrap surface (ADR-0072) composes per-span
   draws, which is the correct granularity — documented here so
   nobody "optimizes" by caching the paragraph.

## HISTORY

- 2026-12-13: proposed (second post-restoration surface; closes
  ADR-0070's Known issue #1 registration and the ADR-0075 deferral
  that first named the shape-cache).

## References

- ADR-0070 (the shaped-text surface) — the registration this closes;
  the pipeline whose result is now cached.
- ADR-0075 (the shaped hit) — the deferral that first named the
  shape-cache as a successor.
- HarfBuzz manual, §Buffers — `hb_buffer_get_glyph_infos/positions`,
  the stream this cache stores.
- The in-repo precedent: `g_shaped_tables` (the glyph raster cache,
  ADR-0070's infrastructure block) — the direct-mapped pattern this
  ADR mirrors.

## Paradigm Check

### P1. No re-assignment: the cache lives inside the shaping surface (same file, same layer); it adds a memoization, not a boundary.
### P2. No new escape: HarfBuzz/FriBidi/FreeType were already escaped-to by ADR-0070; the cache is pure in-repo state beneath them.
### P3. Not polymorphic across backends — it exists only on the full rung; the test self-degrades (SKIP) below it, the same policy as every shaping surface.
### P4. The invariant: hit rendering == miss rendering, pixel-identical (SC1/SC4); plus clear_all completeness (SC3). Both machine-checked.
### P5. Trade-off: direct-mapped eviction (simple, occasional re-shape) vs LRU bookkeeping (complex, marginal gain at 32 lines). Direct-mapped won; the Regression Clause lets a successor revisit.
### P6. Falsifiable: SC1/SC4 are the refutation legs (a cache that alters rendering fails them loudly); the Refutation Criteria name the three shapes including cross-branch key drift.
### P7. Claims exactly what the legs assert: hit-identity, bounded eviction, clear-completeness. No claim about hash strength (documented as index-only) or cross-process sharing.
