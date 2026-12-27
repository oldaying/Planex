<!--
freshness: { owner: "oldaying", reviewed: "2026-12-04" }
-->

# ADR-0034: The keyboard adjusts — the process form for the focus channel, the channel×form matrix's last desktop cell

> Filed under `decisions/proposed/` per the lifecycle. Essence Check included: this decision touches the intent-compilation semantics and adds the ninth public API value type.

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is **Proposed**. Upon acceptance, the status becomes **Accepted** and the file moves from `decisions/proposed/` to `decisions/accepted/`. The current authoritative status is in the `## HISTORY` log and the lifecycle subdirectory under which the file is filed.

Date: 2026-12-04

## When to use this decision

This decision applies to any code path that routes, compiles, or consumes arrow-key events (`PX_EV_KEY_DOWN`/`PX_EV_KEY_UP` with `ev.key` carrying `PX_KEY_UP/DOWN/LEFT/RIGHT`, `src/app.c`'s keyboard cases, `px_afford_compile_focus_process`, `px_adjust_intent`) and to the AFFORDS-edge convention for keyboard-adjustable regions (`px_declare(g, region, PX_REL_AFFORDS, interaction)` — the SAME edge the pointer process form reads). It governs what "the keyboard adjusts" means in Planex vocabulary.

## When NOT to use this decision

Do not apply this decision to shortcuts and app-defined key bindings (the full key-table design — non-spatial routing keys — remains the L16 residual this ADR deliberately leaves open), to text keys (they ride `on_key`, the raw-key fallback, by ADR-0022's census), or to IME commit (a text channel, not a routing concern). Do not use it to make the framework interpret direction (which arrow means "increase" is app semantics: the compile translates WHERE, the app decides WHAT — the ADR-0031 unit-conversion split).

## Status

Proposed

## Context

The channel×form matrix has one empty desktop cell. The pointer channel compiles both forms — a press to a closure (ADR-0017) and a drag to a process (ADR-0021). The keyboard channel compiles one — Enter/Space to a closure through the focus ring (ADR-0020). The wheel channel compiles the estimate-target form (ADR-0031). What does not exist anywhere is the keyboard's continuous-intent form: arrow-key adjustment. ADR-0021's CAVEATS registered the debt in its own words: *"arrow-key adjustment (the keyboard's continuous-intent form) is unmodeled, and process-only regions are honestly absent from the focus ring until it exists."* ADR-0022's census table carries the same debt in its "Keyboard — everything else" row: `on_key` is "the only surface" for arrows.

Two judgements sharpen the debt. First, the a11y argument: the keyboard is the canonical accessibility channel, and the arrow-key adjustment contract is not optional in any serious standard — WAI-ARIA's slider pattern requires arrow keys, ISO 9241-110:2020 E4 (appropriate interaction distance) and E6 (suitability for individual user needs) both name multi-channel operation of the same control. A slider that drags but does not arrow-adjust is not a slider for a keyboard user; for a motor-impaired user the distance from "I want it brighter" to the adjust action is infinite — no path exists at all. The distance vocabulary is Hutchins, Hollan & Norman's (1985): direct manipulation lives or dies by the distance between intention and act, and a channel with no compiled act makes the distance infinite (References). Second, the matrix argument: the same AFFORDS edge a pointer drag already reads (`px_declare(g, slider, PX_REL_AFFORDS, slider_drag)`) contains everything a keyboard compile needs — the target's kind selects the form (ADR-0021's target-kind principle, ADR-0031's third extension of it). The debt is not missing data; it is a missing reader — Gibson's (1979) affordance made literal: the offer is per-(object, act), the slider-plus-adjust pair was declared the day the edge was written, and only the keyboard's act had no perceiver (the pointer's half has had one since ADR-0021).

## Essence Check

1. **Which essence axis does this serve?** Distance-minimality (E4) and the channel axiom (A3): every channel should compile. The keyboard user's adjustment intent currently bypasses the intent-value pipeline — unserializable, unreplayable, unaudited — exactly the D2 finding ADR-0031 closed for wheels. Also E1/E6 (a11y, ISO 9241-110): the arrow-adjust contract is the a11y channel's canonical form; WAI-ARIA slider requires it.
2. **What is the minimal mechanism?** One compile rule, one value type, one routing state, four named keys. The rule: the focused region's AFFORDS edge targeting a `px_interaction` compiles an arrow key to that process — the routing key is the FOCUS (the keyboard channel's spatial key, ADR-0020's precedent), the target's kind selects the form (ADR-0021's principle). The value type: `px_adjust_intent` { embedded region label, key }. The state: a loop-local keyboard process reference in `px_app_run` (the `focus` precedent). The keys: `PX_KEY_UP/DOWN/LEFT/RIGHT` — backend-neutral named keys on `px_event.key`, mapped from X11 keysyms / Win32 VKs / Cocoa selectors / headless script.
3. **What does it NOT add?** No new relation kind, no new abstraction, no key-binding table, no framework interpretation of direction, no new a11y state bit (the focus ring gains process-only regions; `PX_A11Y_STATE_DRAGGABLE` already projects afford-process).
4. **How is it falsifiable?** `tests/test_v08.c` sections H–I pin the compile, the value contract (survives region free), the miss/fallback contract, the focus-ring inclusion of process-only regions, and the exact app-level routing state machine (begin / repeat-sample / key-up commit / supersede-by-new-key / Tab-cancels). The randomized property run (V-series precedent) pins compile determinism and the routing decision's equivalence with a reference model.
5. **Scope boundary?** Direction semantics (which arrow means increase, RTL flipping, step size) is app-side: the payload carries the key untranslated — the ADR-0031 modifiers split. Shortcuts and text keys stay raw (the L16 residual, named precondition: the full key-table design).

## Decision

1. The focus ring's membership rule widens honestly: a region joins the ring iff it affords **at least one compiled form — a closure OR a process**. This discharges ADR-0021's recorded exclusion ("process-only regions are honestly absent from the focus ring until it exists"); the ring becomes the projection of "the keyboard can reach this region", which is what a focus ring means. ADR-0020's creation-order ring semantics are unchanged; `tests/test_v08.c` a4's afford-nothing region stays off the ring (it affords nothing either kind).
2. `px_afford_compile_focus_process(g, focused, key, &out)` resolves the keyboard's process form: the focused region's last-declared AFFORDS edge whose target is a live `px_interaction` wins (the pinned last-declared-first rule, `px_afford_compile_process`'s sibling with the routing key flipped from position to focus). On a hit it fills `px_adjust_intent` — embedded region label + the named key as payload, never a routing key — and returns the process. On a miss (no focus, focus affords no process, NULL graph) it returns NULL with `*out` zeroed: the fallback contract.
3. `px_app_run`'s keyboard routing gains the adjustment state machine, the pointer stream's exact mirror: an arrow KEY_DOWN with no live keyboard process compiles, resets, begins, and samples (the press IS the first sample); a repeated same-key KEY_DOWN samples (OS key repeat is the hold); a different-key KEY_DOWN first cancels the live one ("superseded by a new key" — the pointer's one-gesture-per-channel rule) then routes normally; the matching KEY_UP samples the release and COMMITS. Tab, Enter, Space during a live keyboard process cancel it first, then route as before — the keyboard channel speaks a new key, the gesture is over. Cross-channel on the SAME process object: a pointer-down that compiles a process the keyboard is holding cancels the keyboard's hold first, and vice versa — one process object, one owning channel.
4. `px_event` gains four framework named keys — `PX_KEY_UP`, `PX_KEY_DOWN`, `PX_KEY_LEFT`, `PX_KEY_RIGHT` (0x1001–0x1004, above every backend's keycode range so no raw keycode can alias one) — delivered via `ev.key` by every backend: X11 maps the arrow keysyms, Win32 the `VK_*` quartet, Cocoa the `move*:` selectors, headless the new script entries `'a <u|d|l|r>'` (press) and `'A <u|d|l|r>'` (release) — the 't'/'T'/'e' precedent: a channel is only testable if its event class is scriptable headless.
5. The dual-form rule does NOT cross to the keyboard: on a region affording both a closure and a process, Enter/Space still compiles the closure and arrows still compile the process. The pointer's process-owns-the-down rule exists because one button press is ambiguous (tap vs drag); the keyboard's key classes are disjoint BEFORE the press — no ambiguity, no resolution needed. The keyboard channel is strictly more expressive than the pointer channel here, and this ADR records that difference as designed, not accidental.
6. `examples/designer_tools.c` — the ADR-0021 evidence app — gains the keyboard half: the same slider, the same `slider_drag` process, the same AFFORDS edge, now driven by both channels (pointer drags AND arrow keys); the swatch stays Enter-activatable; the script gains a Tab-walk through the widened ring (the slider is now a focus stop) and a hold-and-release arrow segment. One control, two channels, one graph.
7. ADR-0022's census row splits: arrows leave "Keyboard — everything else" and gain their form row (`on_key` = fallback when focus affords no process); the residual — shortcuts, text keys, IME commit — stays declared with its named precondition (the full key-table design). L16 updates in the same commit; the corpus P36 evidence upgrades in place (the drag slider is now also keyboard-adjustable — dual-channel, same control); the distribution does not change (no pattern flips; the honest record).

## Consequences

### Positive

[- The channel×form matrix is complete on the desktop: pointer {closure, process}, keyboard {closure, process}, wheel {estimate}. Every desktop event class the graph can serve, it serves — ADR-0022's "standing raw-only remainder" shrinks to shortcuts + text keys + IME, each declared with its precondition. In Ashby's terms (1956, *An Introduction to Cybernetics*, Chapman & Hall, p. 207 — "only variety can destroy variety"): the framework's repertoire of compiled forms now matches the desktop's repertoire of input variety, cell for cell; the residual's retirement order is a diversity ordering, not an age ordering (see the requisite variety](../../reference/glossary.md#requisite-variety) glossary entry).
- Keyboard adjustment intents are values: serializable, replayable, auditable — the D2 discipline, extended to the last desktop channel.
- Process-only regions (a slider is the canonical case) join the focus ring: keyboard users and screen-reader users reach them by Tab — the E1 deliverable, no new a11y bit needed (DRAGGABLE already projects the affordance; the ring now projects the reachability).
- The same process object serves both channels (one control, two input paths) — demonstrated, not asserted, in the widened evidence app.
- A tap of an arrow key is a complete micro-process (begin + one sample + key-up commit); a hold is a longer one (repeat-samples between down and up). ARIA-style discrete stepping and hold-to-scrub fall out of ONE mechanism — no second keyboard ontology.

### Negative

- The API surface grows by one value type, one compile function, and four named-key constants; the focus-ring membership rule changes behavior for `intent_graph` apps (a process-only region becomes a Tab stop — apps that relied on the old ring order see a new stop inserted in creation order; UPGRADING.md gains the note).
- `px_app_run`'s keyboard case grows a state machine (loop-local `kb_active` + `kb_key`): more states to test, more transitions to document — paid down by sections H–I (11 tests).
- OS key repeat is indistinguishable from a re-press on some backends (X11 core protocol carries no repeat flag): the same-key-repeat rule treats both as samples — correct for held-key scrubbing, but a backend that collapses rapid distinct presses into one hold would be wrong. Headless tests pin the rule; real backends inherit it.
- The cross-channel supersede rule (same process object, two channels) adds an arbitration case to `px_app_run` — the honest cost of letting one control serve two channels.

## Alternatives Considered

### Alternative A — compile arrows to the focused region's afforded closure (reuse the closure form)

Rejected: it conflates act classes — an adjustment is not an activation (Gibson's per-(object, act) pairs; the ADR-0031 Alternative-A reasoning verbatim). A slider whose arrows "clicked" it would make the graph lie about what the keyboard did.

### Alternative B — the full key-table design now (non-spatial routing keys, app-declared bindings)

The complete answer for shortcuts, accelerators, and text keys. Rejected for this round: it is a NEW routing-key ontology (the region is not the key), which the form commitments (one graph, no second ontology) require to be argued in its own ADR against the admission bar — a real application needing app-declared bindings, which does not exist in the corpus yet. The named precondition stays on the L16 residual; this ADR deliberately narrows to the four spatial adjustment keys, whose routing key (the focus) the graph already owns.

### Alternative C — treat each arrow press as a discrete closure (ARIA-stepping as one-shot acts)

Rejected: it loses the trajectory. The pointer's drag is a process because adjustment is continuous — the preview is derived per frame from the sample stream, the commit is one estimate write. A keyboard user holding an arrow is doing THE SAME THING one sample at a time; modeling each press as an isolated act would force per-press estimate writes (the estimate-write inflation the process form exists to prevent) and lose hold-to-scrub entirely.

### Alternative D — leave it to the app (raw `on_key`, app-side state machine)

Rejected: routing must be graph data (ADR-0021's begin-seam argument verbatim). An app-side keyboard adjuster would re-derive focusability, re-walk the AFFORDS edges, and re-implement the begin/commit discipline — the exact hand-wiring the process form retired for pointers.

## Refutation Criteria

This decision is refuted if any of the following is demonstrated:

1. A focused region that affords a process fails to compile an arrow (or compiles a different process than the last-declared AFFORDS interaction target) — h2/h4 pin the rule.
2. A compiled adjust intent that fails to survive region free (capture after free names a stale or empty label) — the value contract (h3).
3. A process-only region absent from the focus ring (or an afford-nothing region present on it) — h1 and a4 pin both sides of the widened rule.
4. A key-up of the held arrow that does not commit (or commits a process the keyboard is not holding) — i3 pins the release; a Tab during a hold that does not cancel (i5); a different arrow mid-hold that does not supersede (i4).
5. A pointer drag and a keyboard hold on the SAME process object that interleave samples instead of superseding — i8 pins the cross-channel rule.
6. An arrow on a closure-only focus that reaches anything but `on_key` — the fallback contract (i7).

## Regression Clause

Successors inheriting this decision must keep: (a) the focus routing key (keyboard events route by focus, never by position — a successor routing arrows by cursor position must argue why the keyboard channel's spatial model should change); (b) the value contract (embedded label, key as payload); (c) the key-class separation (Enter/Space = activation, arrows = adjustment — a successor merging them must re-argue the dual-form rule against the no-ambiguity argument); (d) the cross-channel supersede rule on one process object; (e) shortcuts/text keys raw-side (the full key-table design is a separate ADR's precondition, not a back door — a successor adding a binding table without that ADR breaks the ADR-0024 discipline).

## CAVEATS

- Direction semantics (which arrow increases, step size, RTL flipping, Home/End/PgUp/PgDn) are NOT modeled: the payload carries the key untranslated; the app derives meaning from the trajectory (the ADR-0031 unit-conversion split, inherited verbatim).
- `px_app_run`'s built-in quit keys ('q'/'Q'/ESC) bypass process settlement: a held arrow + 'q' ends the run with the process unsettled (terminal handling is idempotent; the bridges do not fire). Apps needing ESC-cancels-process semantics must intercept before `px_app_run` or own their loop (the designer_tools posture).
- X11 key repeat arrives as repeated KeyPress events (no core-protocol repeat flag): the same-key-repeat rule treats re-press and hold identically — correct for scrubbing, documented for precision.
- The focus-ring widening changes Tab order for `intent_graph` apps: process-only regions become stops. Apps that enumerated the old ring see new entries — the UPGRADING note; `intent_graph` NULL apps are byte-identical (the ADR-0022 opt-in discipline, untouched).

## Known issues

- `focus_ring_walk` is O(regions × edges) per Tab press (unchanged by this ADR; more focusable regions means a longer walk per press, not per frame — the ADR-0021 known-issues posture: fine at UI scale, deferred until measured).
- The headless `'a'` script entry carries no modifiers (plain arrows only) — the 'T' precedent; a modifier-carrying entry is trivially added when a test needs it.
- Cocoa's arrow delivery rides `doCommandBySelector:` (the text-input client path); the mapping is code-complete but untested on macOS — the L5 posture (capacity, not shape).
- Win32 `WM_KEYUP` for arrows is mapped but the queue is single-slot (`has_queued`); a rapid down/up pair on other keys can drop the up — pre-existing, unchanged by this ADR, recorded here because the keyboard process form makes key-up events load-bearing for the first time.

## HISTORY

- 2026-12-04: Proposed. Code + tests + evidence-app widening + headless script entries + census/corpus/docs land together (changelog [Unreleased], the v0.9 kernel-deepening line's follow-on).

## References

- Code: [`src/hit.c` ↔ retired at 32d520f](https://github.com/oldaying/Planex/blob/32d520f/src/hit.c) (the focus-process compile + the widened focusability), `src/app.c` (`../../../src/present/app.c`, in the archive tag) (the keyboard state machine), `src/headless.c` (`../../../src/present/headless.c`, in the archive tag) (the 'a'/'A' script entries), `src/x11.c` (`../../../src/present/x11.c`, in the archive tag) / `src/win32.c` (`../../../src/present/win32.c`, in the archive tag) / `src/cocoa.c` (`../../../src/present/cocoa.c`, in the archive tag) (the named-key mappings), `include/planex/planex.h` (`../../../include/planex/planex.h`, in the archive tag) (the adjust-intent section), `include/planex/window.h` (`../../../include/planex/window.h`, in the archive tag) (the named keys)
- Tests: `tests/test_v08.c` (h1–h5, i1–i8; a4's comment widened), `examples/designer_tools.c` (`../../../examples/designer_tools.c`, in the archive tag) (+ `.expected`)
- Corpus: P36 (evidence upgraded in place — dual-channel slider); `docs/reference/ui-pattern-corpus.md` distribution unchanged (42/20/6)
- ADRs: [ADR-0020](../accepted/ADR-0020-v08-keyboard-channel.md) (the focus routing key this inherits), [ADR-0021](../accepted/ADR-0021-v08-drag-begin-afford.md) (the process form + the CAVEATS debt this discharges; the target-kind principle), [ADR-0022](../accepted/ADR-0022-v08-dual-path-adjudication.md) (the census row this splits; the retirement conditions), [ADR-0031](ADR-0031-wheel-compile-form.md) (the third form; the app-side-semantics split this inherits)
- Limitations: [L16](../../concepts/state/limitations.md) (the arrows row: raw-only → fallback; the residual narrows to shortcuts + text keys + IME)
- External prior art: W3C WAI-ARIA Authoring Practices Guide, Slider Pattern (arrow keys required); ISO 9241-110:2020 §6.4 (appropriate interaction distance), §6.9 (suitability for individual user needs); Hutchins, Hollan & Norman (1985), "Direct Manipulation Interfaces", *Human-Computer Interaction* 1(4), 311-338; Gibson (1979), *The Ecological Approach to Visual Perception* (affordances as per-(object, act) pairs); Ashby (1956), *An Introduction to Cybernetics*, Chapman & Hall, p. 207 ("only variety can destroy variety") — the law-level citation for the matrix-completion argument (Consequences above): a regulator's response repertoire must match its disturbance repertoire, and the channel×form matrix is this repo's variety ledger
