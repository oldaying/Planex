<!--
freshness: { owner: "oldaying", reviewed: "2026-12-12" }
-->

# ADR-0074: the edit-visual surface lands — px_draw_caret + px_draw_selection (+ px_text_prefix_width), the visible affordances the geometry stack was missing

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the
lifecycle subdirectory under which the file is filed.

Date: 2026-12-12

## When to use this decision

This decision applies to the VISIBLE half of text editing: the caret
bar and the selection highlight. When an app has wrapped text and
click-to-position geometry (ADR-0072/0073) and needs to SHOW the
insertion point or the selected run, these two primitives are the
whole of it.

## When NOT to use this decision

Not applicable to text INPUT (IME composition, key events — the
interaction layer), not to clipboard copy-of-selection (ADR-0064
owns the clipboard; the app composes selection→clipboard itself),
not to RTL run mirroring (the shaping cluster-map residual shared
with ADR-0073).

## Status

Proposed

## Context

The edit geometry stack landed (measure → wrap → hit across
ADR-0072/0073): WHERE the caret belongs is now computable. The
visible affordances were absent — nothing drew the bar, nothing
highlighted a run. Two subtleties made this its own decision rather
than two trivial wrappers: (1) the fb layer's fill_rect is OPAQUE —
a selection overlay must keep glyphs readable, so alpha compositing
needed a deliberate home; (2) the closed loop (click → hit → caret
at the clicked x) only holds if caret geometry rides the SAME advance
walk as measure and hit — the single-source rule's fourth consumer.

## Decision

1. `px_text_prefix_width(line, font, byte_len)` — the first byte_len
   bytes' pixel width. The advance walk shared with measure/hit
   (single-source: the walk's fourth consumer). Public because both
   visual primitives ride it and apps need it for arbitrary anchors.
2. `px_draw_caret(fb, x, y, line, font, offset, rgba)` — a 1px
   vertical bar at prefix-width(offset), ascent..descent tall around
   the SAME baseline y the draw path takes. Returns the bar's x.
   Clamps offset to [0, strlen]; bounds-safe outside fb (vline clips).
3. `px_draw_selection(fb, x, y, line, font, from, to, rgba)` — the
   run highlight [prefix(from), prefix(to)], per-pixel source-over
   compositing (out = src·a + dst·(1−a)) INSIDE this module: the fb
   layer's fill_rect is opaque, so the blend lives here. from>to
   normalizes (swap). Empty run → 0. Returns the run's width.
4. Composability contract: all take ONE LINE (the wrapped span) —
   the paragraph composition (which line, which y) is the app's
   wrap+hit loop, matching the layer's orthogonality discipline.
5. Implementation: src/edit_visual.c, CORE_SRCS (no optional deps).

## Consequences

### Positive
- The edit surface is now complete end-to-end: click → hit → offset
  → caret AT the clicked x, drag → run → highlighted translucent
  overlay that keeps the glyphs readable. E7 pins the loop.
- Single-source holds across FOUR consumers (measure, wrap, hit,
  prefix) — the walk is one function family in practice; any advance
  change that would skew any of them trips the corresponding leg.
- The blend is honest 8-bit integer source-over (readable at any
  alpha), not a hack that erases glyphs (E5's two-sided check).

### Negative
- Integer 8-bit blend (no premultiplied precision): at very low alpha
  (<0x20) rounding shows banding on gradients — registered residual;
  the a11y contrast gates own the minimum-alpha policy.
- LTR contract inherited from hit (RTL runs: the same shaping
  cluster-map residual).
- The caret is a plain bar (no blink state — the app owns timers;
  the primitive is stateless by design).

### Neutral
- Selection drawn over glyph pixels changes their perceived color
  (intended — that is what a selection IS); the E5 leg pins "blended,
  not erased" so the intent is verified, not assumed.

## Refutation Criteria

This decision is wrong if: (1) test_edit_visual's 19 checks fail
(especially E1 single-source, E4 run geometry, E5 blend two-sidedness,
E7 closed loop); (2) any selection pixel equals the pure overlay color
(opaque erase — the readability invariant); (3) caret at hit's offset
lands more than one containing advance from the clicked x (the loop
broken). The ADR that replaces this one must cite which leg fired.

## Regression Clause

If a successor reopens this decision, the three function shapes and
the single-source walk survive (frozen API); the source-over blend
survives unconditionally (the readability invariant); a successor
may only add run-features (RTL mirrors via the cluster map, rounded
selection caps) — never revert the blend to an opaque fill.

## Alternatives Considered

1. **Opaque selection (XOR/invert like classic X11).** Rejected:
   inverts glyph pixels — unreadable on some palettes and
   backend-dependent (the a11y contrast gates would fail it).
2. **Caret/selection inside the fb layer (px_fb_draw_selection).**
   Rejected: the fb layer is pixels, this is text-geometry-aware
   (needs the font's advances) — layering places it with the text
   family; the blend stays local to the module.
3. **A full editor widget (caret state + blink + drag loop).**
   Deferred: state machines are the interaction layer's job (the
   app-frame owns callbacks); the two primitives + wrap + hit are
   the complete geometry an editor widget composes.
4. **Nothing (apps draw their own bars).** Rejected: every
   text-editing peer ships caret/selection primitives; the closed
   loop with hit is only verifiable if they share the walk.

## Validation

tests/test_edit_visual.c — 19 checks ALL PASS: E1 prefix monotonic +
single-source, E2 caret placement (0/mid/end + monotonic), E3 visible
pixels, E4 run width == prefix(b)−prefix(a), E5 blend two-sidedness
(!= bg AND != pure overlay), E6 swap normalization, E7 hit→caret
closed loop within one advance, E8 empty run, E9 guards. Wired into
Makefile + CMakeLists (fontconfig gate) + tests/MANIFEST.

## CAVEATS

The selection blend is integer 8-bit source-over: at very low alpha (<0x20) rounding can band on gradients; the a11y contrast gates own the minimum-alpha policy, this surface does not. The caret is a stateless bar: no blink, no IME preedit anchoring (mid-cluster anchors are the text-input layer's). All three functions take ONE LINE (the wrapped span) — the paragraph loop (which line, which y) is the app's composition.

## Known issues

1. LTR contract: on RTL runs drawn by the shaped path, prefix_width walks logical order, so a caret at a shaped-hit offset will sit at the LOGICAL x — composing shaped-draw with this caret needs the run-level mirror that ADR-0075's map provides; the pairing contract (shaped draw ↔ shaped hit) is documented in the suite's closed-loop leg. 2. The fb layer's fill_rect is opaque — the blend living in this module is deliberate; if the fb layer ever grows an alpha fill, this module should switch to it and delete the local blend.

## Paradigm Check

### P1. No re-assignment: the visuals are edit-surface affordances; they ride the existing walk rather than becoming a widget layer.
### P2. No escape: pure pixel compositing against the fb surface, computed in-repo.
### P3. Not polymorphic across backends; the polymorphic point is the FONT (ascent/descent feeding the bar height), pinned by the default-font legs.
### P4. Invariants: single-source (prefix == measure at full length) and the closed loop (hit(x) → caret within one advance); both pinned by the 19-check suite.
### P5. Trade-off: XOR-invert selection (classic X11, backend-dependent) vs source-over overlay (portable, readable). Overlay won; the cost is the local blend the fb layer does not yet provide.
### P6. Falsifiable: any of the 19 legs — especially the blend two-sidedness (E5) and closed loop (E7) — refutes the surface.
### P7. Claims the LTR overlay behavior exactly as pinned; no claim about RTL mirrors (0075's domain) or blink/IME (the interaction layer's).

## References

- Planex src/text_wrap.c (measure walk) — the shared walk prefix_width rides (its fourth consumer).
- Planex docs/decisions/proposed/ADR-0073 (hit) — the upstream that produces this surface's offsets.
- Porter & Duff 1984, "Compositing Digital Images" — the source-over operator the blend implements (integer form).

## HISTORY

- 2026-12-12 — Proposed (the edit surface's visible half; the
  geometry stack's fourth single-source consumer).
