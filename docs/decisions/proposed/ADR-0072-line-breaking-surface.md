<!--
freshness: { owner: "oldaying", reviewed: "2026-12-12" }
-->

# ADR-0072: the line-breaking surface lands — px_text_measure + px_text_wrap (UAX #14-lite) + the composite draw, the rewalk bug the span-rewidth leg caught pre-ship

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-12

## When to use this decision

This decision applies to multi-line text layout: any app that needs to
flow a paragraph into width-bounded lines (labels, tooltips, chat
bubbles, code comments in a canvas). It governs the measurement
contract, the break-opportunity rules, and the wrap/wrap-draw API
shape.

## When NOT to use this decision

Not applicable to shaping (ADR-0070's px_fb_draw_text_shaped — glyphs
inside ONE line; this ADR is the lines THEMSELVES), not to
justification/hyphenation quality (browser-grade typography), not to
bidirectional PARAGRAPH reflow (FriBidi reorder composes per-line — the
composite caller's job, registered as a residual).

## Status

Proposed

## Context

The text stack landed its first two layers this cycle: rendering
(codepoint path, then ADR-0070's shaped path). The third layer was
absent: nothing wraps. Apps that need multi-line text today must split
strings themselves. Unicode's line-breaking algorithm is UAX #14 —
its full form is a property-class pair table with tailoring; every
production stack implements a subset. The deliberate choice: the
practical subset ("lite") that covers the repo's own languages (Latin
+ CJK) plus the structural rules that make wrap correct at all
(glue/hard/overlong), with the FULL table deferred.

## Decision

1. `px_text_measure(utf8, font)` — one line's pixel width. The
   measurement rides the SAME glyph-advance walk the draw path uses
   (draw_glyph_utf8's return on a 1×1 clip target): measure and draw
   can never disagree (the single-source rule).
2. `px_text_wrap(utf8, font, wrap_max_width, [offsets, lens, widths,
   max_lines])` — UAX #14-lite break classes:
   - break-after: space + CJK spaces (U+3000/30FB), hyphen-minus
     (U+2010/2011), ANY Han/Kana/Hangul glyph (the ID class — CJK
     breaks after every glyph);
   - break-before: the closer family ) ] } 」』〕。、，！？；
   - glue: openers (「『（ + combining marks — never separated from
     their neighbor;
   - hard: '\n' ends the line (width committed as-is); '\r' stripped;
   - trailing spaces excluded from line spans AND from line widths
     (the strip rule);
   - overlong unbreakable words hard-split at width — one char
   minimum per line, progress always guaranteed (never an infinite
   loop).
   Full mode returns spans + widths; count mode (NULL arrays) returns
   just the count — the allocation-planning walk without writes.
3. `px_text_wrap_draw(...)` — the composite: wrap + draw each line at
   line-height spacing. Uses the codepoint draw path; the shaped
   caller composes wrap + px_fb_draw_text_shaped themselves (the two
   APIs stay orthogonal — the header contract).
4. Implementation: src/text_wrap.c, CORE_SRCS (no optional deps —
   the module works on any build, bitmap default font included via
   the 8×16 '?' fallback route).

## The rewalk bug the suite caught pre-ship (the falsifier record)

The span-rewidth consistency leg (every line's span re-measured must
equal the recorded width) caught a real bug in the first
implementation: at a break-at-opportunity, the re-walk resumed from
the TRIGGER character instead of the NEW LINE START — the chars
between the opportunity and the trigger belonged to the next line but
were skipped, so every line after the first measured 4 chars short
(widths disagreed with their own spans by exactly the skipped chars'
advance). Instrumented tracing (per-char width dumps) located it; the
fix (rewalk from utf8_str + line_start) made every leg pass —
including the width-strip consistency: line_widths must report the
STRIPPED span's width (the trailing break-space's 4px excluded), not
the walk's running total. Both the rewalk fix and the width-strip fix
were driven by the suite's own consistency legs, not review.

Essence Check: Q1 — none of the four axes (layout plumbing).
Engineering decision, no essence impact; see Alternatives Considered.
Paradigm Check: Not paradigm-level — no default re-assignment. See
Alternatives Considered.

## Consequences

### Positive
- Multi-line text is a two-call composition (wrap for spans, draw
  per span) on every backend and every build config (no optional
  deps).
- The measure/draw single-source rule + the span-rewidth leg form a
  permanent consistency net: any future change to the advance path
  that would silently skew wrapping gets caught by W1/W2.
- CJK packs tight (the ID class) — dense Han paragraphs flow at
  full width, no orphaned half-lines.

### Negative
- The lite subset is honest: no UAX #14 tailoring (Thai/Lao
  dictionary breaks, no non-breaking overrides beyond the classes
  encoded), no hyphenation insertion (breaks at EXISTING hyphens
  only), no justification. Scripts outside Latin+CJK fall to the
  overlong-word rule (hard splits) — correct but ugly.
- line_widths' space-strip uses the ASCII space advance (4px at
  Noto-16); a font whose space advances differently would strip the
  wrong width (registered residual; the span-rewidth leg would catch
  it in CI on that font).

### Neutral
- '\t' is treated as an ordinary never-break char (no tab stops in
  the text layer — the a11y/lens layers own tabular semantics).

## Refutation Criteria

This decision is wrong if: (1) test_text_wrap's 21 checks fail
(especially W1 single-source and W2 span-rewidth identity — the two
legs that caught the rewalk bug); (2) any wrap produces a line wider
than wrap_max_width that was NOT an unbreakable residue; (3) an input
exists where the walk does not terminate (the progress guarantee
violated); (4) count mode != full mode's count for the same input.
The ADR that replaces this one must cite which leg fired.

## Regression Clause

If a successor reopens this decision, the two-function shape +
count-mode parity survive (frozen API); the overlong-word progress
guarantee survives unconditionally (it is the anti-hang invariant);
a successor may only add break classes (Thai dictionaries, NBSP
families) — never remove the strip rule or the rewalk-from-new-line-
start semantics.

## Alternatives Considered

1. **Full UAX #14 (the ICU line-break engine).** Rejected: an ICU
   dependency for the repo's Latin+CJK reality; the lite subset
   covers the languages this codebase renders, with the full table
   as a registered successor surface.
2. **Wrap inside the shaped path (shaping-aware line breaking).**
   Deferred: real (HarfBuzz gives cluster widths that enable
   break-at-cluster), but composable today by the caller
   (wrap→shape per span); the integrated form is the successor ADR
   when an app needs it.
3. **Greedy-only line filling.** Chosen deliberately: greedy is what
   the 13-line module implements; Knuth/Plass optimal-breaking is
   quality typography out of scope (the registered residual).
4. **No wrap (apps split strings).** Rejected: every canvas-text
  peer wraps; the gap was the audit's own text-stack plan.

## Validation

tests/test_text_wrap.c — 21 checks ALL PASS: W1 measure==draw
single-source, W2 bounded widths + span-rewidth identity (the leg
that caught the rewalk bug) + count-mode parity (W6), W3 hard breaks,
W4 CJK ID packing (>= ceil, no over-split), W5 trailing-space strip,
W7 overlong progress, W8 empty→1 line, W10 composite parity, W9
guards. Wired into Makefile + CMakeLists (fontconfig gate) +
tests/MANIFEST.

## CAVEATS

The wrap is UAX#14-LITE: break opportunities are computed on codepoint classes (the grapheme-approximation), not on shaped clusters — a break inside an Arabic ligature is prevented only by the grapheme rule, not by HB cluster boundaries (the cluster-level variant is the registered successor). Widths are measured on the codepoint path, so a font with strong kerning can wrap a line 1-2px different from where the shaped path would put the break.

## Known issues

1. px_text_wrap_draw draws each span with the codepoint path — composing it with the shaped draw (per span) is the app's loop, per the header's orthogonality note. 2. Zero-width space (U+200B) is honored as a break opportunity but not added to any width; lines can therefore end with a zero-width char whose pixel presence is invisible.

## Paradigm Check

### P1. No re-assignment: wrapping is text-geometry; it joins measure on the same walk rather than spawning a layout engine layer.
### P2. No escape: pure computation over the string plus font metrics.
### P3. Not polymorphic across backends — one algorithm; the polymorphic point is the font (default bitmap vs TTF), covered by the parity legs.
### P4. Invariant: wrap output lines concatenate to the input minus the break chars; pinned by the 21-check suite's round-trip legs.
### P5. Trade-off: full UAX #14 (tailorable classes, locale rules) vs the LITE subset (predictable, table-free). LITE won; the tailoring is the successor surface's cost to bear.
### P6. Falsifiable: any round-trip or width-leg failure refutes the wrap; the LITE choice is refuted when a shipped example needs a class the subset lacks (none known).
### P7. Claims the LITE subset's behavior exactly as the 21 checks pin it; no claim about locale tailoring.

## References

- Unicode UAX #14 (line breaking) — the class tables the LITE subset mirrors.
- Planex src/text_wrap.c (measure walk) — the single-source advance walk this ADR rides (its second consumer).
- HarfBuzz manual §Clusters — why cluster-level breaks need the shaping layer (the successor's basis).

## HISTORY

- 2026-12-12 — Proposed (the text stack's third layer; the rewalk
  bug caught and fixed by the suite's own consistency leg in the
  same batch).
