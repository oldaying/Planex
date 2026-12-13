<!--
freshness: { owner: "oldaying", reviewed: "2026-12-12" }
-->

# ADR-0075: the shaped hit-test lands — px_text_hit_shaped (visual x → logical byte offset through the shaping pipeline), closing ADR-0073's registered RTL blind spot

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the
lifecycle subdirectory under which the file is filed.

Date: 2026-12-12

## When to use this decision

This decision applies to hit-testing text that was DRAWN via
px_fb_draw_text_shaped (ADR-0070) — bidi paragraphs, mixed RTL/LTR
lines, any text whose visual order diverges from logical order. The
codepoint hit (ADR-0073) remains correct for pure-LTR lines (HS1
asserts parity).

## When NOT to use this decision

Not applicable to pure-LTR hit-testing (the codepoint hit is the
cheaper same-answer walk — parity is the floor, not a coincidence),
not to cluster-INTERNAL carets (positioning INSIDE a ligature or a
grapheme cluster: the caret anchors at cluster boundaries —
mid-cluster anchors are the text-input layer's IME domain).

## Status

Proposed

## Context

ADR-0073 registered the blind spot honestly: the codepoint hit walks
LOGICAL order left-to-right; an RTL run drawn via the shaped path
READS right-to-left — so clicking between two Arabic glyphs returned
an offset that did not match what the user saw. The fix needs the
shaping pipeline's own knowledge: the FriBidi reorder (logical→visual
map) and HarfBuzz's cluster values (visual codepoint indices). The
back-map has four steps and each can be wrong independently — hence
its own ADR with its own falsifier legs (HS3/HS4).

## Decision

1. `int px_text_hit_shaped(utf8_str, font, x)` — the logical byte
   offset at visual x, through the SAME pipeline the shaped draw
   uses: FriBidi log2vis (with the map output KEPT this time — the
   draw discards it, the hit needs it), HarfBuzz shape on the visual
   string (MONOTONE_GRAPHEMES clusters — the draw path's own
   setting), walk the visual glyph advances, the glyph whose
   [cx, cx+adv) contains x reports its cluster (visual index) →
   map_v2l → logical codepoint index → the decoder's pre-image byte
   offset (a table built during the logical decode — the offsets
   ARE sequence starts by construction).
2. Byte-safety: hits land on UTF-8 sequence starts because the
   returned offset is always a PRE-IMAGE TABLE entry (the byte
   position where each logical codepoint began) — never arithmetic
   inside a multibyte sequence. HS3/HS5 assert it on Arabic and a
   mixed paragraph.
3. Degradation ladder (the family contract): default bitmap font →
   the codepoint hit verbatim (ASCII — same walk); no HarfBuzz/
   FreeType → the codepoint hit (the honest LTR assumption,
   documented); no FriBidi → HB clusters ≈ logical indices (the
   LTR-only case, documented). HS7 pins the default-font rung.
4. Caret anchoring at CLUSTER boundaries: a click inside a glyph's
   advance anchors at the cluster's start offset (grapheme
   boundaries — never mid-cluster).

## Consequences

### Positive
- The edit surface works on the SAME text the shaped path renders:
  click between Arabic glyphs → the offset the user's eye means
  (HS4's divergence leg proves it is a genuine back-map, not a
  delegation).
- Byte-safety by construction (pre-image table) — asserted, not
  assumed, on both pure RTL and mixed paragraphs.
- LTR parity floor (HS1): where there is no bidi the two hit
  functions agree — the pipelines cannot silently drift apart.

### Negative
- Cluster-internal anchoring is out of scope (IME preedit needs
  mid-cluster carets — the text-input layer's domain, honestly
  registered rather than half-implemented).
- The visual walk is a full shape() per query (no hit cache) — the
  edit surface's per-click cost is one HarfBuzz shape call; a
  hit-cache is a successor surface when profiling demands it.

### Neutral
- On RTL runs the returned logical offsets DECREASE as x grows
  (visual right-to-left) — the caller composing with wrap+caret
  draws the caret via prefix_width (logical) which mirrors the run
  correctly only if the run's span is drawn by the shaped path too;
  the composition contract (shaped draw ↔ shaped hit) is the honest
  pairing, pinned by the suite's closed-loop leg.

## Refutation Criteria

This decision is wrong if: (1) test_text_hit_shaped's 13 checks fail
(especially HS1 parity — the two hits disagreeing on pure LTR — or
HS3/HS5 byte-safety — a mid-sequence offset); (2) HS4's divergence
leg passes but the offset is not a valid pre-image (garbage mapping);
(3) the default-font degrade returns something other than the
codepoint hit. The ADR that replaces this one must cite which leg
fired.

## Regression Clause

If a successor reopens this decision, the four-step back-map shape
survives (frozen API), the pre-image byte-safety survives
unconditionally (it is what makes carets never point mid-sequence),
and LTR parity survives (the two hits must agree on pure LTR — the
consistency floor). A successor may only add the hit-cache or the
mid-cluster anchoring — never remove the degradation ladder.

## Alternatives Considered

1. **Fix inside the codepoint hit (detect RTL in px_text_hit).**
   Rejected: the codepoint hit does not shape — without the visual
   glyph stream it cannot know where the drawn glyphs sit; guessing
   from codepoint ranges re-implements bidi badly.
2. **Return VISUAL offsets (keep logical in the caller).** Rejected:
   every caller then re-maps; the logical offset is the one the
   edit surface (selection, clipboard, IME) needs — the API returns
   the useful coordinate.
3. **Cache the shape per line (draw returns the map).** Deferred:
   the clean composition today; the hit-cache is a successor surface
   when a profiler shows the per-click shape cost matters.
4. **FriBidi's own fribidi_vis2log as the whole implementation.**
   Rejected: it maps codepoint indices, but the HIT needs the glyph
   ADVANCE walk (which glyph contains x) — the cluster step is
   HarfBuzz's; FriBidi's map is one leg of the four.

## Validation

tests/test_text_hit_shaped.c — 13 checks ALL PASS: HS1 LTR parity
with the codepoint hit, HS2 closed loop within one advance, HS3
Arabic byte-safety, HS4 genuine divergence from the codepoint walk
(the not-a-no-op falsifier), HS5 mixed-paragraph sequence starts,
HS6 guards (NULL/zero/negative/far-right), HS7 default-font
degradation parity. Wired into Makefile + CMakeLists (the shaping
block) + tests/MANIFEST.

## CAVEATS

One full HarfBuzz shape per query (no hit cache) — the per-click cost is one shape call; a cache is the registered successor surface when profiling demands it. Cluster-INTERNAL anchoring is out of scope: IME preedit's mid-cluster carets are the text-input layer's domain, honestly registered rather than half-implemented.

## Known issues

1. The back-map walks the VISUAL stream, so on RTL runs the returned logical offsets DECREASE as x grows — callers composing with prefix_width (logical walk) must pair this hit with the shaped draw, never with the codepoint caret (the pairing contract, pinned by the suite's HS2 leg). 2. With no FriBidi the rung assumes LTR (clusters ≈ logical indices) — on bidi text in that degraded build the hit degrades to the codepoint behavior; the build-time feature test is the honesty gate.

## Paradigm Check

### P1. No re-assignment: this is the edit-surface's RTL companion; it joins the hit family on the shaping pipeline rather than moving layer boundaries.
### P2. Escape into HarfBuzz/FriBidi is the entire decision — the back-map IS the pipeline's own knowledge, inverted.
### P3. The degradation ladder mirrors the shaping family (full / no-FriBidi / no-HB-FT): three rungs of one surface, pinned by HS7's degrade-parity leg.
### P4. Invariants: byte-safety by construction (pre-image table entries — never mid-sequence) and LTR parity (the two hits agree on pure LTR); pinned by HS3/HS5 and HS1.
### P5. Trade-off: cache the shape per line (fast, stale-risk) vs shape per query (simple, honest). Per-query won; the cache is a successor surface.
### P6. Falsifiable: any of the 13 legs — especially HS4 (genuine divergence from the codepoint walk: the not-a-no-op falsifier) and HS1 (parity floor).
### P7. Claims the back-map's behavior exactly as the 13 checks pin it; explicitly no claim about mid-cluster anchoring or hit caches.

## References

- HarfBuzz manual, §Buffers — cluster levels; MONOTONE_GRAPHEMES carries the visual index this back-map consumes.
- FriBidi fribidi_log2vis — the map output this hit KEEPS (the draw discards it; the hit needs it).
- Planex docs/decisions/proposed/ADR-0073 (the codepoint hit) — the LTR parity floor HS1 asserts against.

## HISTORY

- 2026-12-12 — Proposed (the RTL blind spot ADR-0073 registered,
  closed with the shaping pipeline's own back-map; the pre-image
  byte-safety asserted by two legs).
