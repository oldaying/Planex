<!--
freshness: { owner: "oldaying", reviewed: "2026-12-03" }
-->

# ADR-0030: Affordance visual differentiation — the presentation half of the afford query

> Filed under `decisions/proposed/` per the lifecycle. Essence Check included: this decision touches the Perception presentation surface.

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is **Proposed**. Upon acceptance, the status becomes **Accepted** and the file moves from `decisions/proposed/` to `decisions/accepted/`. The current authoritative status is in the `## HISTORY` log and the lifecycle subdirectory under which the file is filed.

Date: 2026-12-03

## When to use this decision

This decision applies to any code path that renders affordance information to a pixel channel (`px_afford_draw_hints` and its readers), and to the registry-enumeration and closure-form query helpers it consumes (`px_region_first`/`px_region_next`, `px_region_affords_closure`). It governs how affordance visibility is derived and what it must never become (a declared style system).

## When NOT to use this decision

Do not apply this decision to theming, skins, or user-styled appearance — those are NG-8 (no style layer), a declared position this ADR does not revisit. Do not apply it to focus indication policy (which region is focused is the focus ring's business, ADR-0020); hints answer "where can I act?", not "where am I?". Do not apply it to hover highlight (that is px_interaction's trajectory business, P24-P28).

## Status

Proposed

## Context

The project's own layered model of UI essence ([ui-essence-layers.md](../../concepts/background/ui-essence-layers.md), Layer 4) carried an honest audit line since v0.7: the affordance query half is canonical, but "rendering does not yet visually differentiate available affordances to the user." The 2026-12 essence cross-check ranked this the single most damaging gap: the a11y channel consumed the AFFORDS graph (the derived focus ring, ADR-0020; the draggable state projection), while the pixel channel consumed none of it — a library-level violation of the visibility principle (Nielsen 1994, heuristic 1: system status visibility; Norman 1988, *The Design of Everyday Things*, visibility & feedback) that left the evaluation gulf half-open for sighted users without a screen reader.

The constraint is the project's own: Gibson's affordance vocabulary is canonical here (ADR-0017; Gibson, *The Ecological Approach to Visual Perception*, 1979 — perception picks up what the environment offers), and the Apple HIG/Star "everything visible on the screen" tradition (Smith et al. 1982) is explicitly cited in the audit. The fix must therefore consume the SAME graph the compile steps read — not add a parallel declared structure, which would be the drift the semantic-drift probe (ADR-0023) exists to catch.

## Essence Check

1. **Which essence axis does this serve?** State visibility (E3; ISO 9241-110:2020 "self-descriptiveness" — the system makes clear what can be acted on) and feedback immediacy (E2). The afford graph already answers "what can I do here?"; this decision makes the answer perceivable on the pixel channel, closing the gap the audit ranked first.
2. **What is the minimal mechanism?** One renderer + one query sibling + one registry projection: `px_afford_draw_hints` walks the registry and outlines regions that afford something; `px_region_affords_closure` is the closure-form mirror of `px_region_affords_process`; `px_region_first`/`px_region_next` expose the enumeration the walk needs. No new abstraction, no new relation kind, no stored style state.
3. **What does it NOT add?** No widget classes, no theme system (NG-8 respected), no hover/focus semantics (P24/ADR-0020 respected), no per-region hint declarations — the hints are DERIVED, not declared, so they cannot drift from the graph.
4. **How is it falsifiable?** `tests/test_afford_hints.c` h1-h10 pin: derivation (affording regions get outlined), the negative (unaffording regions get nothing), the dual-form precedence (process wins, matching the compile rule), purity (byte-identical renders), and the enumeration order. The demo `examples/afford_hints_demo.c` shows the query half and the presentation half reading one graph.
5. **Scope boundary?** The default style is a single outline color per form (PX_ACCENT/PX_SUCCESS). Anything richer (thick outlines, halos, animation) is presentation policy an app layers on top; the library stops at the derived outline.

## Decision

1. `px_afford_draw_hints(g, fb, style)` (fb.h/fb.c) outlines every region that affords something in `g` — closure targets get `style->closure_hint`, process targets get `style->process_hint`, `style == NULL` selects PX_ACCENT/PX_SUCCESS. Dual-form regions show the PROCESS hint: the compile rule says a press on them begins the process (ADR-0021), and a hint must show what will actually happen.
2. The hints derive from the AFFORDS edges alone — the app declares nothing extra. `px_undeclare` an edge and the hint disappears (pinned by h6).
3. `px_region_affords_closure(g, r)` (hit.c) becomes the public closure-form affordance query — the exact mirror of `px_region_affords_process`. The private `region_is_focusable` now delegates to it: one rule (the ADR-0020 focus-ring rule), two honest projections (a11y ring + pixel hints).
4. `px_region_first()` / `px_region_next(r)` (hit.c) expose the registry enumeration, newest-first (the z-order scan order, read forward) — the third honest projection of the one registry (z-order scan, focus ring, enumeration). Nowhere rules mirror the focus walk.
5. Rendering remains a pure function of (registry, graph, fb): window-free, backend-free, deterministic — h7 pins byte-identical frames.

## Consequences

### Positive

- The ui-essence-layers Layer 4 status advances: the query half AND the presentation half are canonical. "Where can I act?" is now a visible property of the frame, not a screen-reader privilege.
- One graph, many projections compounds: the same AFFORDS edges now serve the pointer/key/drag compiles, the focus ring, the a11y draggable state, and the pixel hints — the strongest form of the ADR-0017 claim.
- The derived-not-declared construction makes hint/graph drift structurally impossible (there is nothing to drift: no parallel structure exists).

### Negative

- Per-frame cost: the walk is O(regions) with a graph query per affording region. At the 16ms budget this is noise for desktop-scale registries but is a real cost the budget gate must keep watching as registries grow.
- Visual policy is minimal on purpose: the default outlines will not satisfy apps wanting rich affordance styling — they must draw their own hints from the same queries (the escape hatch is the point, but the default will be called spartan).
- API surface grows by four functions (one renderer + three queries) — leak-budget ledger rows to keep honest.

## Alternatives Considered

### Alternative A — a declared per-region hint flag (`px_region_set_hint(true)`)

Explicit opt-in per region. Rejected: it creates a second, parallel source of truth for affordance visibility that can (and will) drift from the AFFORDS edges — precisely the semantic-drift class ADR-0023 probes for. The a11y focus ring already proved the derived route (ADR-0020); the pixel channel should not take the worse one.

### Alternative B — fold hints into the app's own Perception functions only

Ship no renderer; document "walk px_region_first/next and draw it yourself." Rejected as the primary route: the framework's value proposition is closing gulf translation in the framework (ADR-0017's own argument — the audit found the per-app on_click outsourcing to be the anti-pattern). A per-app re-implementation of affordance outlines re-outsources it, one layer up.

### Alternative C — a full style/theme system (styled widgets, NG-8 territory)

Would subsume hints but contradicts a declared non-goal (NG-8: no style layer). Not taken; the hints renderer is deliberately the minimal mechanism that closes the Layer 4 gap without opening NG-8's door.

## Refutation Criteria

This decision is refuted if any of the following is demonstrated:

1. A case where the hint and the compile disagree — the hint shows a closure but a press compiles a process, or vice versa, on the same region (the dual-form precedence must match ADR-0021 exactly; h4 pins it).
2. A region with no AFFORDS edges getting hint pixels, or an affording region's hint surviving `px_undeclare` (h2, h6 pin both).
3. A non-deterministic render from identical (registry, graph, fb) — the purity pin (h7) fails.
4. A measurable frame-budget regression attributable to the enumeration walk at realistic registry sizes (the 16ms budget gate fires).

## Regression Clause

Successors inheriting this decision must keep: (a) hints derived from AFFORDS edges only — any parallel declaration structure requires refuting Alternative A's drift argument first; (b) dual-form precedence matching the compile rule; (c) the pure-function contract (no hidden state, no wall clock); (d) NG-8 intact (no style system smuggled in through the style struct — two colors and no policy). A successor that moves hints into a Perception-registered channel must preserve the derivation and re-point the corpus evidence.

## CAVEATS

- This is not focus indication (ADR-0020's ring stays the only focus authority); a future focused-region outline is a separate decision.
- The default colors are one proposal, not a design system; apps are expected to pass their own style.
- Hints draw 1px outlines via `px_fb_draw_rect`; sub-pixel geometry (float rects) is floored — the same convention the fb layer already documents.

## Known issues

- The O(regions) walk with a graph query per affording region runs every time hints are drawn; at the 16ms budget this is noise for desktop-scale registries, but no benchmark at realistic registry sizes (hundreds of regions) has been recorded yet — the budget gate watches, the E-series leg can settle it.
- The 1px default outline is intentionally spartan; apps wanting richer affordance styling must draw their own hints from the same queries (documented as the escape hatch, but the default will read as bare).
- Hints do not distinguish *enabled/disabled* affordances — an AFFORDS edge exists or it doesn't; conditional enablement (grey-out) has no graph vocabulary yet, so a disabled-but-present affordance still hints.

## HISTORY

- 2026-12-03: Proposed. Code + tests + demo + docs land together (changelog [Unreleased], v0.9 line).

## References

- Code: `src/fb.c` (`../../../src/present/fb.c`, in the archive tag) (`px_afford_draw_hints`), `include/planex/fb.h` (`../../../include/planex/fb.h`, in the archive tag) (style struct), [`src/hit.c` ↔ retired at 32d520f](https://github.com/oldaying/Planex/blob/32d520f/src/hit.c) (queries + enumeration), `tests/test_afford_hints.c` (`../../../tests/test_afford_hints.c`, in the archive tag), `examples/afford_hints_demo.c` (`../../../examples/afford_hints_demo.c`, in the archive tag)
- ADRs: [ADR-0017](../accepted/ADR-0017-intent-compilation-promotion.md) (the afford graph), [ADR-0020](../accepted/ADR-0020-v08-keyboard-channel.md) (the derived focus ring — the precedent), [ADR-0021](../accepted/ADR-0021-v08-drag-begin-afford.md) (the dual-form rule hints must match), [ADR-0022](../accepted/ADR-0022-v08-dual-path-adjudication.md) (the raw surface's declared status)
- Concepts: [ui-essence-layers.md](../../concepts/background/ui-essence-layers.md) Layer 4 (the status line this decision advances)
- External prior art: Gibson (1979), *The Ecological Approach to Visual Perception*; Smith, Irby, Kimball, Verplank & Harslem (1982), "Designing the Star User Interface", BYTE (everything visible); Nielsen (1994), "Enhancing the Explanatory Power of Usability Heuristics", CHI '94 (visibility heuristic); Norman (1988), *The Design of Everyday Things* (visibility/feedback)
