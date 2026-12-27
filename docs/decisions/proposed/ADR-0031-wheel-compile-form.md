<!--
freshness: { owner: "oldaying", reviewed: "2026-12-04" }
-->

# ADR-0031: The wheel compiles — the estimate-target form of intent compilation, the P34/P38 re-verdict

> Filed under `decisions/proposed/` per the lifecycle. Essence Check included: this decision touches the intent-compilation semantics and adds the eighth public API value type.

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is **Proposed**. Upon acceptance, the status becomes **Accepted** and the file moves from `decisions/proposed/` to `decisions/accepted/`. The current authoritative status is in the `## HISTORY` log and the lifecycle subdirectory under which the file is filed.

Date: 2026-12-04

## When to use this decision

This decision applies to any code path that routes, compiles, or consumes wheel/scroll events (`PX_EV_WHEEL`, `src/app.c`'s wheel case, `px_afford_compile_wheel`, `px_wheel_intent`, `on_wheel_intent`) and to the AFFORDS-edge convention for scrollable containers (`px_declare(g, region, PX_REL_AFFORDS, estimate)`). It governs what "the wheel adjusts" means in Planex vocabulary.

## When NOT to use this decision

Do not apply this decision to multi-touch scrolling (P29/P30: touch channels are NG-6, and simultaneous trajectories need arbitration that the single-pointer wheel does not), to gesture recognition (fling/momentum — L12's remaining half), or to Ctrl+wheel zoom semantics (the modifier's meaning is app knowledge; the compile passes modifiers through untranslated). Do not use it to make scroll positions undo-graph records — the wheel adjusts view state, which is inert to the undo graph by the same discipline as drag previews.

## Status

Proposed

## Context

L16/ADR-0022's census table left exactly one desktop event class raw-only: the wheel (`PX_EV_WHEEL` → `on_wheel`, "the only surface", L12 owning the abstraction question). ADR-0022's own retirement conditions for a raw callback: a compile form exists AND a real example routes that class through the graph AND the corpus re-score supports it. The 2026-12 essence audit named the mechanism behind the debt (its D2 finding): wheel intents were unserializable, unreplayable, unaudited — they bypassed the intent-value pipeline that pointer (ADR-0017), keyboard (ADR-0020), and drag (ADR-0021) events already ride.

The corpus carried the visible cost: P34 (infinite scroll) and P38 (scroll position) both scored ⚠️ forced on "wheel events landed (v0.6) but position-as-transient-state has no abstraction". The root insight of this ADR: those are two debts, not one. The ROUTING debt (no compile form) is closable with the machinery that already exists — the target-kind principle ADR-0021 pinned ("the target's kind selects the form; there is no second affordance vocabulary"). The STATE debt (position-as-transient) is closable by the app, not the framework: a scroll position is an Estimate like any other; what was missing was the compiled wheel intent that writes it through a value contract.

## Essence Check

1. **Which essence axis does this serve?** Distance-minimality (E4 in the audit framework): the gulf between "what my finger did" (ticks over a spot) and "what the app must adjust" (which region's view state, by how much). Hutchins, Hollan & Norman (1985), "Direct Manipulation Interfaces", *Human-Computer Interaction* 1(4), pp. 311-338 — the semantic/articulatory distance split is exactly the compile's product: the region label is the semantic layer, the ticks and coordinates the articulatory layer. Also the intent axiom (A3, from the first-principles derivation): every channel should compile; a channel that bypasses the pipeline outsources Norman's execution-gulf translation to every app — the same finding (D-A1) that promoted intent compilation in the first place.
2. **What is the minimal mechanism?** One interpretation rule and one value type. The rule: an AFFORDS edge whose target is a live `px_estimate` means "this region affords wheel adjustment of this estimate" — the third form of the SAME relation (closure → press, interaction → drag, estimate → wheel), zero new vocabulary. The value type: `px_wheel_intent` { embedded region label, signed ticks, modifiers } — the same value contract as the pointer/key/drag intents.
3. **What does it NOT add?** No new relation kind, no new abstraction, no scroll-position framework state (the offset is the APP's Estimate — the framework never writes estimates), no gesture recognizer, no multi-touch arbitration.
4. **How is it falsifiable?** `tests/test_wheel.c` w1-w11 pin the compile, the value contract (survives region free), the z-scan-down bubbling, the miss/fallback contract, the last-declared-first rule, the live-filtered lifetime path, all three projections, and the exact app-level routing decision. The corpus invariant recomputes to 42/20/6 in CI.
5. **Scope boundary?** The unit conversion (ticks → pixels/items/zoom) is deliberately the app's; the compile translates WHERE, the hook decides WHAT. Wheel adjustments are view state — inert to the undo graph (same discipline as drag previews); undoable scrolling remains expressible by routing through a closure the app triggers itself.

## Decision

1. The target-kind principle gains its third form: an AFFORDS edge to a live `px_estimate` declares wheel-receivability. `px_region_affords_estimate(g, r)` is the pure query (the sibling of `px_region_affords_process`/`_closure`), consumed by the a11y projection (`PX_A11Y_STATE_SCROLLABLE`, the DRAGGABLE discipline) and the hint renderer (the third color).
2. `px_afford_compile_wheel(g, x, y, dy, modifiers, &out)` resolves the wheel: it scans the registry TOPMOST-FIRST for the first region containing (x, y) that affords an estimate — the deliberate asymmetry with the closure form. A press belongs to the topmost object (you press the item you see); a wheel adjustment belongs to the scrollable CONTAINER (wheel events bubble in every major toolkit; the z-scan-down is bubbling expressed as one registry pass). On a hit it fills `px_wheel_intent` (embedded label + ticks + modifiers — payload, never routing keys) and returns the LAST-declared estimate target (the pinned last-declared-first rule). On a miss it returns NULL with `*out` zeroed — the fallback contract.
3. `px_app_run`'s `PX_EV_WHEEL` case compiles before dispatch (the same order as pointer-downs and key-downs): a resolved wheel goes to the new semantic hook `on_wheel_intent(intent, target_estimate, user)` — the `on_focus` precedent (a payload hook, not a raw-coordinate one). Unresolved wheels — and apps that set no hook — fall back to the raw `on_wheel`, which hereby retires from "the only surface" to "the fallback" (ADR-0022's doctrine), satisfying the first two retirement conditions.
4. The wheel event class gains a headless script entry (`'w <dy>'` in headless.c, plus `'m <x> <y>'` to place the cursor) — the 't'/'T'/'e' precedent: a channel is only testable if its event class is scriptable headless. This also discharges ADR-0022's drift guard for the wheel retroactively.
5. `examples/scroll_list.c` is the retirement-condition example: a scrollable palette (finite, clamped) and an endless feed (unbounded — P34), both wheel-routed through the graph with the offset as an Estimate the render reads (position-as-state, P38's retire), the bubbling asymmetry demonstrated live (a press on the row compiles the row; a wheel over the same row bubbles to the list), and the raw fallback exercised over undeclared space.
6. Corpus P34 (infinite scroll) and P38 (scroll position) re-score ⚠️→✅ (distribution 40/22/6 → 42/20/6); the corpus, `tests/test_completeness.c` constants, and the Grand Summary update in the same commit, per the closing rule.
7. `PX_A11Y_STATE_SCROLLABLE` (bit 1<<7) rides the element description in the AT-SPI2 bridge, the DRAGGABLE posture (the atk enum has no scrollable state either).

## Consequences

### Positive

- Every desktop event class the graph can serve, it serves: pointer, keyboard, drag, wheel — the audit's "mixed routing surface" (D2's residual) closes for the wheel; the remaining raw-only classes (non-activation keys, IME) are declared and owned by ADR-0020/0022's ledger.
- Wheel intents are values: serializable, replayable, auditable — the D2 residual named in the essence audit is gone for this channel.
- P34/P38 flip on real-application evidence (the scroll_list example), the same evidence bar every previous flip cleared (palette_afford for clicks, designer_tools for drags).
- The scrollable affordance is visible on all three channels: pixels (the hint renderer's third color), a11y (SCROLLABLE), and routing (the compile) — one graph, three honest projections, the ADR-0030 pattern extended.
- Scroll position becomes state by demonstration: the example's render reads the offset Estimate; the framework adds no scroll abstraction (L12's remaining half — touch and gesture recognition — stays honestly open).

### Negative

- The API surface grows by one value type, two functions, one hook, one query, and one a11y state bit — the leak-budget ledger gains six rows to keep honest.
- The bidirectional `px_query` semantics mean a reversed declaration (estimate AFFORDS region) also declares wheel-receivability — consistent with every other afford form, but a documentation duty (the corpus of examples never declares reversed edges).
- Wheel adjustments are not undo-graph records (view state, not acts). An app that needs undoable scrolling must route it through a closure — one more step than the direct hook.

## Alternatives Considered

### Alternative A — the wheel triggers the region's afforded closure (reuse the closure form)

Rejected: it conflates affordances semantically — a scroll over a button would "click" it. Gibson's affordance is one concept per (object, act) pair; pressing and scrolling are different acts, so they must be different declarations. Reusing the closure edge would make the graph lie about what a scroll does.

### Alternative B — a framework scroll abstraction (scroll position as framework state, scrollbar widgets, momentum)

The "real" answer every major toolkit eventually grows. Rejected for this round: it forecloses the app's choice of position semantics (items vs pixels vs zoom), adds state the framework would own and write (Planex frameworks write nothing — estimates are app-owned), and the corpus evidence shows the compile form + position-as-Estimate already expresses both P34 and P38 cleanly. The heavier machinery has an admission bar (a real app needing it) that one example does not clear.

### Alternative C — keep the raw callback, declare it permanent

Honest but wrong: ADR-0022 itself named the wheel "the standing raw-only debt" and set the retirement conditions; declaring permanence would contradict the project's own doctrine (the drift guard exists precisely so raw-only stays transitional).

## Refutation Criteria

This decision is refuted if any of the following is demonstrated:

1. A wheel over a containing region that affords an estimate resolves to a DIFFERENT target than the last-declared estimate on the topmost estimate-affording containing region (w3/w5 pin the rule; any divergence is a bug).
2. A compiled wheel intent that fails to survive region free (capture after free names a stale or empty label) — the value contract (w2) is the whole point of the retirement.
3. A crash or sanitizer report from a freed estimate target (w6: the live registry must filter by pointer identity, never dereference).
4. A wheel event that reaches `on_wheel` (the fallback) while the cursor is over a declared estimate-affording region and the app set the hook — the routing precedence would be inverted (w11 pins the exact decision).
5. The corpus and test distributions disagree after this commit — the same-commit rule is machine-checked.

## Regression Clause

Successors inheriting this decision must keep: (a) the target-kind principle (no second affordance vocabulary — a fourth form must be a new target kind, argued in its own ADR); (b) the z-scan-down for wheels (a successor wanting topmost-only wheel resolution must argue why bubbling is wrong, against the every-toolkit precedent); (c) the value contract (embedded label, ticks/modifiers as payload); (d) the fallback discipline (unresolved wheels fall to `on_wheel`; the app stays sovereign over the undeclared); (e) the unit conversion stays app-side — a successor that makes the framework write estimates must first refute the "framework writes nothing" invariant in front of the admission bar.

## CAVEATS

- Multi-touch scrolling (two-finger trackpad gestures report as wheels on some platforms) is NOT arbitrated: two fingers still arrive as one dy stream — the P30 boundary stands.
- Ctrl+wheel zoom routes through the SAME compile (modifiers ride the value untranslated); an app with distinct scroll/zoom estimates on one region gets the last-declared one and must query `px_query` itself for modifier-disambiguated routing — a documented boundary, not a hidden default.
- The a11y bit rides the description text in the AT-SPI2 bridge (no atk scrollable state); a state-carrying AtkObject subclass would upgrade it — the values posture.

## Known issues

- `on_wheel_intent` receives the target estimate as a convenience; multi-estimate regions with modifier semantics still need app-side `px_query` (the boundary above). No framework answer exists yet; the ledger names it.
- The headless `'w'` script entry carries no modifiers (plain wheels only); a modifier-carrying entry (`'W <dy>'`) is trivially added when a test or example needs it — the 'T' (Shift+Tab) precedent.
- Win32/Cocoa backends report wheel deltas in different units (WHEEL_DELTA quanta vs line counts); the backends normalize to ticks or the app pays the conversion — a backend-side duty not yet pinned by tests on those platforms (the L9 posture: capacity, not design).

## HISTORY

- 2026-12-04: Proposed. Code + tests + example + corpus re-score + docs land together (changelog [Unreleased], v0.9 line).

## References

- Code: [`src/hit.c` ↔ retired at 32d520f](https://github.com/oldaying/Planex/blob/32d520f/src/hit.c) (the wheel compile + the pure query), `src/app.c` (`../../../src/present/app.c`, in the archive tag) (the routing case), `src/headless.c` (`../../../src/present/headless.c`, in the archive tag) (the 'w'/'m' script entries), `include/planex/planex.h` (`../../../include/planex/planex.h`, in the archive tag) (the wheel section), `include/planex/app.h` (`../../../include/planex/app.h`, in the archive tag) (the hook)
- Tests: `tests/test_wheel.c` (`../../../tests/test_wheel.c`, in the archive tag) (w1-w11), `examples/scroll_list.c` (`../../../examples/scroll_list.c`, in the archive tag) (+ `.expected`)
- Corpus: P34, P38 (re-scored ⚠️→✅); `docs/reference/ui-pattern-corpus.md` closing rule
- ADRs: [ADR-0017](../accepted/ADR-0017-intent-compilation-promotion.md) (the compile step this extends), [ADR-0020](../accepted/ADR-0020-v08-keyboard-channel.md) (the second channel; the same discipline), [ADR-0021](../accepted/ADR-0021-v08-drag-begin-afford.md) (the target-kind principle this inherits), [ADR-0022](../accepted/ADR-0022-v08-dual-path-adjudication.md) (the census + retirement conditions this discharges)
- Limitations: [L12](../../concepts/state/limitations.md) (partially closed: wheel positions; touch/gesture remain), [L16](../../concepts/state/limitations.md) (the wheel row: retired to fallback)
[- External prior art: Hutchins, Hollan & Norman (1985), "Direct Manipulation Interfaces", *Human-Computer Interaction* 1(4), 311-338; Shneiderman (1983), "Direct Manipulation: A Step Beyond Programming Languages", IEEE Computer 16(8), 57-69; Smith, Irby, Kimball, Verplank & Harslem (1982), "Designing the Star User Interface", BYTE 7(4); Ashby (1956), *An Introduction to Cybernetics*, Chapman & Hall, p. 207 ("only variety can destroy variety") — the matrix-completion law this ADR's cell instantiates (see the requisite variety](../../reference/glossary.md#requisite-variety) glossary entry): each compiled form is one more cell of user-input variety the framework absorbs as a typed value, and the residual ledger's retirement order is a diversity ordering, not an age ordering.
