<!--
freshness: { owner: "oldaying", reviewed: "2026-12-12" }
-->

# ADR-0073: the hit-test surface lands — px_text_hit (pixel x → byte offset), the edit surface's companion; the boundary off-by-one the H6 leg caught pre-ship

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/accepted/`'s sibling. The current authoritative
status is in the `## HISTORY` log and the lifecycle subdirectory under
which the file is filed.

Date: 2026-12-12

## When to use this decision

This decision applies to text EDITING affordances: click-to-position a
caret, drag selection, click-to-focus-between-glyphs. It governs the
pixel→offset mapping contract that every editor-style surface needs
next to the text layer (ADR-0072's wrap + this hit test compose into
click-to-caret on wrapped paragraphs).

## When NOT to use this decision

Not applicable to the shaping layer's cluster back-maps (bidi runs /
ligature-internal carets need HarfBuzz cluster mapping — the registered
residual), not to mouse selection semantics (the a11y interaction
layer owns multi-hit drag), not to IME preedit positioning (the IME
layer's own anchor logic).

## Status

Proposed

## Context

The text stack's first two layers (rendering: codepoint + shaped;
line breaking: UAX #14-lite) landed this cycle (ADR-0070/0072). The
third leg an edit surface needs — WHICH character did the user click —
was absent. The mapping rule that matters: pixel x against the
cumulative advance walk, with the boundary rule (an x exactly at a
character boundary belongs to which side) needing a deliberate
choice — and the suite's boundary-walk leg (H6) caught the first
implementation choosing WRONG (the classic off-by-one) before any
commit shipped it.

## Decision

1. `int px_text_hit(utf8_str, font, int x)` — the byte offset whose
   character's advance contains x; the SAME advance walk as
   px_text_measure (the single-source rule, third consumer of the
   shared walk).
2. The boundary-to-next rule: an x exactly equal to the cumulative
   width of chars 0..i belongs to character i+1 (the caret goes
   BEFORE the next char). Implemented as strictly-greater (w > x)
   in the walk — a >= would return the PREVIOUS character on exact
   boundaries, which is precisely the off-by-one H6 caught.
3. x beyond the full width → strlen (the past-the-end caret); x <= 0
   → 0 (the start caret); '\n'/'\r' contribute no width (controls
   are invisible to the hit walk).
4. LTR contract: offsets are logical-order byte positions. RTL/bidi
   visual runs need the shaping layer's cluster back-map — this
   API's registered residual, not silently pretended.
5. Byte-safety: on multibyte UTF-8 the walk lands on sequence STARTS
   by construction (the walk advances by whole codepoints) — a caret
   never points mid-sequence. H5 asserts it.

## The off-by-one the H6 leg caught pre-ship (the falsifier record)

The first implementation used `w >= x` as the containment test. On an
x exactly at a boundary (the cumulative width of chars 0..i), the
walk satisfied >= at the END of char i — returning char i's offset,
i.e. the caret BEFORE the boundary when the boundary-to-next rule
demands char i+1. The suite's H6 leg (boundary x_i must hit offset
i+1) failed for every interior boundary; flipping the test to
strictly-greater (w > x: the boundary x no longer satisfies after
char i, so the walk proceeds to char i+1 and returns its offset)
fixed every boundary at once, with H1 (just-before-boundary → i) and
H2 (monotonicity) confirming the other side of the rule. The
fifth consecutive pre-ship catch by the suite-first discipline
(0066/0068/0069/0072 lineage).

Essence Check: Q1 — none of the four axes (edit plumbing).
Engineering decision, no essence impact; see Alternatives Considered.
Paradigm Check: Not paradigm-level — no default re-assignment. See
Alternatives Considered.

## Consequences

### Positive
- Click-to-caret composes from two primitives (wrap's spans + hit's
  offsets) with no extra state — the edit surface's minimum viable
  geometry.
- The boundary rule is now SPECIFIED, not accidental: H1+H6 pin both
  sides of the boundary, and H2 pins global monotonicity — the
  invariant a selection drag depends on.
- Byte-safety by construction (whole-codepoint walk) — verified as
  H5, not assumed.

### Negative
- LTR-only: a Hebrew/Arabic paragraph hit through this API returns
  logical offsets that do not match visual order (the honest
  residual; the shaping layer's cluster map is the eventual fix —
  composing wrap+shape+hit for bidi needs all three).

### Neutral
- Hit precision is the font's integer advances (sub-pixel x maps to
  the containing advance; no interpolation — the measure walk's
  granularity).

## Refutation Criteria

This decision is wrong if: (1) test_text_hit's 11 checks fail
(especially H6 boundary-to-next and H2 monotonicity); (2) any hit
returns a mid-sequence byte (the byte-safety rule broken — H5);
(3) wrap+hit round-trip produces an offset outside the span (the
composition invariant — H7). The ADR that replaces this one must
cite which leg fired.

## Regression Clause

If a successor reopens this decision, the function shape and the
boundary-to-next rule survive (frozen API + the rule the H6 leg
bought); the single-source walk survives unconditionally (the
measure/draw/hit trio must keep sharing it); a successor may only add
the shaped cluster-map variant — never change the LTR logical-offset
semantics without a new name.

## Alternatives Considered

1. **Boundary-to-previous (>= as first written).** Rejected by the
   H6 leg itself: the caret at a boundary belongs before the NEXT
   char (the typing position a user perceives); the suite caught the
   wrong choice in the same batch.
2. **Shaped-cluster hit (HarfBuzz back-map first).** Deferred: needs
   the shaped path's cluster arrays kept per draw — a real successor
   surface; today's LTR contract is honest about the gap.
3. **Float sub-pixel x with interpolation.** Rejected: the advance
   walk is integer pixels; interpolation would imply precision the
   fonts do not state.
4. **No hit API (apps compute their own).** Rejected: every
   editable-text peer ships one; wrap+hit is the minimum edit
   geometry.

## Validation

tests/test_text_hit.c — 11 checks ALL PASS: H6 boundary-to-next
(single-source), H1 just-before-boundary, H2 monotonicity sweep, H3
past-the-end, H4 zero/negative guards, H5 CJK sequence-start safety,
H7 wrap+hit round-trip inside spans, H8 NULL guards. Wired into
Makefile + CMakeLists (fontconfig gate block) + tests/MANIFEST.

## CAVEATS

The hit is on the codepoint path: the walk mirrors measure, so a font with strong kerning places the caret 1-2px off where the shaped path would. Clicks right of the last advance return strlen (past-the-end), clicks left of the first return 0 — there is no 'nearest glyph' mode.

## Known issues

1. RTL runs hit-test in LOGICAL order (left-to-right walk over logical offsets) — clicking between two Arabic glyphs returns an offset that does not match the visual order the shaped path drew; the fix is ADR-0075's shaped hit (the residual this ADR registered). 2. Grapheme clusters (combining marks) anchor at the cluster START: a click on a combining mark's advance returns the base's offset.

## Paradigm Check

### P1. No re-assignment: hit-testing is edit-surface geometry; it reuses the measure walk rather than adding an input-layer pipeline.
### P2. No escape: pure computation (string + font metrics → offset).
### P3. Not polymorphic across backends; polymorphic across FONTS (bitmap vs TTF), pinned by the default-font parity legs.
### P4. Invariant: monotonic in x on LTR text (never returns a smaller offset for a larger x); pinned by the monotonicity leg.
### P5. Trade-off: pixel-accurate glyph-bbox hit-testing (precise, needs glyph boxes) vs advance-interval walk (cheap, composes with measure). Advance won; the bbox variant is a successor if a use case demands it.
### P6. Falsifiable: any monotonicity, boundary or parity leg refutes the walk.
### P7. Claims the LTR advance-interval behavior exactly; the RTL residual is explicitly out (and now closed by 0075).

## References

- Planex src/text_wrap.c (measure walk) — the shared walk this hit rides (its third consumer).
- Planex docs/decisions/proposed/ADR-0074 — the caret/selection visuals that consume hit's output (the closed loop).
- Planex docs/decisions/proposed/ADR-0075 — the shaped variant that closes this ADR's registered RTL blind spot.

## HISTORY

- 2026-12-12 — Proposed (the edit surface's companion; the boundary
  off-by-one caught by the H6 leg in the same batch).
