# Glossary

> **Applies to**: v0.8.0. Definitions for Planex-specific terminology. Terms are listed alphabetically.
>
> Refreshed from v0.4 to the v0.8 vocabulary by the 2026-12 doc-alignment pass (see [ADR-0030](../decisions/proposed/ADR-0030-affordance-visual-differentiation.md) and the changelog): the Closure is 5-stage, the abstraction count is 7, Perception is a first-class abstraction, and the intent-compilation terms (Region / AFFORDS / px_loop / px_interaction) now have entries.

Planex uses several terms in ways that may differ from common UI library usage. This glossary is the canonical source of definitions — if a term is used in the docs without explanation, it should be defined here.

For the theoretical foundations of these terms, see [Why Four Abstractions](../concepts/canonical/why-four-abstractions.md) and the ADRs in [../decisions/](../decisions/).

---

## A

<a id="action"></a>
### Action

The third stage of a Closure. A function (`px_action_fn`) that mutates Estimates when the Closure is triggered. Receives the Intent and user data as arguments.

**Not the same as an Event** — Events in React fire callbacks that immediately mutate state; Actions are part of a structured 5-stage interaction with explicit Intent, Perception, and Evaluation.

---

## B

<a id="behavior"></a>
### Behavior

Borrowed from Conal Elliott's FRP. A time-varying value, formally `Time → a`. In Planex, an Estimate with animation is a Behavior — its value depends on the current time when sampled.

**Not a separate type** in Planex — Estimate subsumes both static values and continuous behaviors.

---

## C

<a id="closure"></a>
### Closure

One of the core abstractions. A first-class object representing the execution side of an interaction, restructured since v0.4 (ADR-0005) to **5 stages** — Don Norman's model with the human-side stages left to the human:

1. Goal (human-readable description)
2. Intent (a typed value — see Intent)
3. Action (function that mutates state)
4. Execution (runtime invokes the action)
5. Evaluation (function checking if goal was achieved)

Status transitions: `IDLE → RUNNING → DONE` or `IDLE → RUNNING → FAILED`.

The user-side stages of Norman's loop (Perceive → Interpret → Evaluate against the goal) are the user's job; the machine-side half is the Closure, the other half is Perception (the machine→user channel).

**Not the same as a JavaScript closure** (a function capturing lexical scope). Planex Closures are named after the "closing" of an interaction loop, not after lexical closures.

---

<a id="confidence"></a>
### Confidence

A field on every Estimate, type `double` between 0.0 and 1.0. Inspired by Karl Friston's predictive coding — state is not a known value, it's an estimate with uncertainty.

Currently most Estimates use confidence 1.0 (full certainty). The field exists for future use cases: probabilistic state, sensor fusion, Bayesian inference.

---

## D

<a id="depends-on"></a>
### DEPENDS_ON

A Relation kind. Declares that one Estimate's value is derived from another's. When the source changes, the derived Estimate is automatically recomputed.

```c
px_declare(graph, source_estimate, PX_REL_DEPENDS_ON, derived_estimate);
```

**Not the same as React's dependency arrays** — React's `useEffect([deps])` is a hint to the renderer; Planex's DEPENDS_ON is a first-class relation in a queryable graph.

---

<a id="affords"></a>
### AFFORDS

The Relation kind behind intent compilation (v0.7, [ADR-0017](../decisions/accepted/ADR-0017-intent-compilation-promotion.md)):

```c
px_declare(graph, region, PX_REL_AFFORDS, closure);   /* or a px_interaction */
```

An AFFORDS edge says: input landing on this `a` (usually a Region) resolves to this affordance (a Closure for discrete acts, or a `px_interaction` for processes). The focus ring, the pointer/key/drag compile steps, the a11y draggable state, and the affordance hint renderer all read the SAME edges — one relation, many projections.

---

<a id="declare"></a>
<a id="afford-forms-scan"></a>
### Afford-forms scan

`px_afford_forms_scan` (v0.9, [ADR-0032](../decisions/proposed/ADR-0032-afford-forms-scan.md)) — the frame-scale reader of affordance data: ONE pass over the AFFORDS edges classifies every region's form set (closure / process / wheel), reported once per region in registry order. The replacement for per-region `px_query` loops in frame-scale readers (the hint renderer); equivalence with the per-region path is property-tested. Event-scale questions still use the per-node queries.

---

### Declare

A machine-initiated Intent kind: "X is done". Transitions a Closure from RUNNING to DONE. See also: Promise, Fail.

Used for async workflows — when the system finishes an async operation (e.g. file save), it calls `px_closure_declare()` to mark the Closure complete.

---

## E

<a id="estimate"></a>
### Estimate

One of the core abstractions. State with time and uncertainty. Fields:

- value (current snapshot)
- confidence (0.0 to 1.0)
- timestamp (when last sampled)
- animation state (start, end, duration, easing)

Subsumes both static values and Conal's Behaviors (`Time → a`).

**Not the same as React's `useState`** — useState is a discrete snapshot with no time or confidence. Estimate carries both.

---

<a id="evaluation"></a>
### Evaluation

The fifth stage of a Closure. A function (`px_eval_fn`) that returns `bool` — true if the Goal was achieved, false otherwise. If false, the runtime auto-sets the Closure's status to `PX_CLOSURE_FAILED` and generates feedback text.

This is Norman's "Gulf of Evaluation" made machine-checkable. React callbacks return `void` — there's no built-in way to know if the action succeeded.

---

<a id="execution"></a>
### Execution

The fourth stage of a Closure. The runtime invokes the Action function. Distinct from Action itself because Execution is the runtime's responsibility — the user only writes the Action, the runtime schedules it.

---

## F

<a id="fail"></a>
### Fail

A machine-initiated Intent kind: "X failed". Transitions a Closure from RUNNING to FAILED. Generates feedback text for the user.

See also: Promise, Declare.

---

## G

<a id="goal"></a>
### Goal

The first stage of a Closure. A human-readable string describing what the interaction is trying to achieve:

```c
px_closure_new("increment counter", PX_INTENT_REQUEST, ...);
```

Goals are not just for documentation — they're shown in error messages when Evaluation fails: `"evaluation failed: goal \"increment counter\" not achieved"`.

---

## I

<a id="px-adjust-intent"></a>
### px_adjust_intent

The keyboard channel's intent value (v0.9, [ADR-0034](../decisions/proposed/ADR-0034-keyboard-process-form.md)) — the compile product of the keyboard process form: `{ region (embedded label), key }`. The label is embedded so the value survives capture/replay after the region's death; the named key (`PX_KEY_UP/DOWN/LEFT/RIGHT`) is payload — direction, step size, RTL flipping are the app's semantics (the ADR-0031 unit-conversion split), never routing keys (the routing key was the focus). Compiled by `px_afford_compile_focus_process` — the same AFFORDS edge the pointer's process form reads: one control, two channels, one graph.

---

<a id="intent"></a>
### Intent

The second stage of a Closure. A **typed value** — one of:

- `PX_INTENT_ASSERT` — "X is true" (speaker asserts a fact)
- `PX_INTENT_REQUEST` — "do X" (speaker requests an action)
- `PX_INTENT_PROMISE` — "I will do X" (speaker promises future action)
- `PX_INTENT_DECLARE` — "X is done" (speaker declares completion)
- `PX_INTENT_EXPRESS` — "I feel X" (speaker expresses state)

These are **speech act types** from Winograd/Flores' "Conversation for Action" theory.

**Critical:** Intent is a value, not a function. This is Planex's defining design choice — see [ADR-0001](../decisions/superseded/ADR-0001-perception-currently-noop.md) and [ADR-0003](../decisions/accepted/ADR-0003-no-ai-integration.md) for consequences.

In React, `onClick={() => submit()}` — the intent is hidden inside the function. In Planex, the intent is a value that can be serialized, replayed, audited.

---

<a id="intent-compilation"></a>
### Intent compilation

The **6th abstraction** (v0.7, [ADR-0017](../decisions/accepted/ADR-0017-intent-compilation-promotion.md)) — the decode side of intent space: region + AFFORDS graph queries (`px_region_at`, `px_afford_at`, `px_afford_compile`, since v0.8 `px_afford_compile_focus` / `px_afford_compile_process`, and since v0.9 `px_afford_compile_wheel` — the estimate-target form, [ADR-0031](../decisions/proposed/ADR-0031-wheel-compile-form.md) — plus `px_afford_compile_focus_process` — the keyboard process form, arrows through the focus, [ADR-0034](../decisions/proposed/ADR-0034-keyboard-process-form.md)). It answers "what does this input denote?" — the compile step that keeps Norman's execution-gulf translation in the framework instead of outsourcing it to every app's `on_click(ev.x, ev.y)`. One relation, three forms: the target's kind selects the form (closure → press, interaction → drag, estimate → wheel adjustment); the keyboard channel reads the same forms through the focus (Enter/Space → closure, arrows → process — the key classes are disjoint before the press).

---

<a id="px-interaction"></a>
### px_interaction

The **7th abstraction** (v0.7, [ADR-0018](../decisions/accepted/ADR-0018-interaction-process-promotion.md)) — the process side of intent space: a trajectory (ring-buffered samples) plus a phase machine with an inert hot path, answering "what is the user doing over time?" (hover, drag, commit, cancel). An AFFORDS edge can target one (the process form — drag-ability as graph data, ADR-0021).

---

<a id="interpretation"></a>
### Interpretation

The user's cognitive act of interpreting what they perceive. Not modeled in code — this is the user's job, not Planex's. Listed for completeness: Norman's model keeps the full 7 stages; Planex's Closure implements the 5 machine-side stages and hands the user-side stages to Perception's channels (pixels, a11y, log).

---

## L

<a id="label-defense"></a>
### Label defense

The two-layer pattern (v0.9, [ADR-0033](../decisions/proposed/ADR-0033-label-defense.md)) that retires ADR-0017's "label typos fail silently at runtime" known issue. The compile-time half: a per-app label constant table (`#define APP_L_…`) shared by the `px_region_new` declaration and every `strcmp` comparison — a typo'd macro cannot compile. The setup-time half: `px_region_find_by_label(label)` resolves labels once at startup — a NULL names the typo'd label visibly, instead of a silent miss at click time.

---

## P

<a id="perception"></a>
### Perception

The **4th first-class abstraction** (promoted v0.4, [ADR-0005](../decisions/accepted/ADR-0005-promote-perception-to-fourth-abstraction.md)) — the machine→user direction. A pure function that *denotes* state into a channel: pixels, a11y announcements, or log text. Multiple Perceptions can denote the same Estimates (multi-denotation is the a11y/test-snapshot differentiator — see `examples/multi_perception.c`).

**Historical note:** until v0.4, Perception was a Closure stage described as a no-op placeholder (the superseded [ADR-0001](../decisions/superseded/ADR-0001-perception-currently-noop.md)); that era ended with the promotion. This entry tracked the old wording until the 2026-12 doc-alignment pass — the drift the doc-freshness gate now prevents.

---

<a id="promise"></a>
### Promise

A machine-initiated Intent kind: "I will do X". Transitions a Closure from IDLE to RUNNING. Used to express async workflows — when an async operation starts, the system calls `px_closure_promise()` to mark the Closure as in-progress.

See also: Declare, Fail.

---

<a id="px-loop"></a>
### px_loop

The **5th abstraction** (v0.4, [ADR-0008](../decisions/accepted/ADR-0008-feedback-as-fifth-essence-category.md)) — feedback / closed-loop coupling: lifecycle, audit, interruption, and replay, with a 16ms frame budget that overruns loudly. Where Petzold-style message loops are implicit and unauditable, px_loop is a first-class, inspectable value.

---

<a id="px-wheel-intent"></a>
### px_wheel_intent

The wheel channel's intent value (v0.9, [ADR-0031](../decisions/proposed/ADR-0031-wheel-compile-form.md)) — the compile product of the estimate-target form: `{ region (embedded label), delta (signed ticks), modifiers }`. The label is embedded so the value survives capture/replay after the region's death; ticks and modifiers are payload (the unit conversion is the app's semantics), never routing keys. Compiled by `px_afford_compile_wheel` — which scans DOWN the z-order to the scrollable container (bubbling as one registry pass), the deliberate asymmetry with the press forms.

---

<a id="px-rel"></a>
### PX_REL_*

Relation kind constants:

- `PX_REL_DEPENDS_ON` — value derivation (A's value depends on B)
- `PX_REL_TRIGGERS` — causal (A triggering causes B to fire)
- `PX_REL_AFFORDS` — intent compilation (input on A resolves to B; the 6th abstraction's relation, v0.7)
- `PX_REL_BESIDE` — spatial (A is beside B in layout)
- `PX_REL_BELOW` — spatial (A is below B in layout)
- `PX_REL_CONTAINS` — structural (A contains B)
- `PX_REL_GROUP_WITH` — semantic (A and B belong to same logical group)

See `include/planex/planex.h` for the complete list.

---

## R

<a id="relation"></a>
### Relation

One of the core abstractions. A first-class, queryable graph connecting Estimates, Closures, Regions, and Interactions. Modeled on Sketchpad's constraint graph and Christopher Alexander's semilattice concept.

**Not the same as React's component tree** — a tree can only express containment; a graph can express dependency, causality, spatial layout, grouping, and affordance uniformly.

See [ADR-0002](../decisions/accepted/ADR-0002-relation-necessity-pending-undo.md): the necessity question it left open is closed — undo-via-graph (and since v0.9 redo, the same mechanism read backward, [ADR-0029](../decisions/proposed/ADR-0029-redo-reverse-stack.md)) is the proof.

---

## S

<a id="semilattice"></a>
### Semilattice

A graph-theoretic structure where each node can have multiple parents, contrasting with a tree where each node has at most one parent. From Christopher Alexander's "A City is Not a Tree" (1965).

Planex's Relation is a semilattice, not a tree. This is why Relation can express multi-source dependencies (`all_valid` depending on multiple field estimates) that a tree cannot.

---

<a id="region"></a>
### Region

Pure data — a rectangle plus a label (`px_region_new`). It exists to be the `a` node of an AFFORDS edge (v0.7, ADR-0017): the compile step (pointer, key, or drag) resolves a physical input against the region registry and the graph's AFFORDS edges, turning "where you acted" into "what you meant". Regions are a process-global registry scanned most-recently-declared-first (z-order by declaration order).

---

## T

<a id="triggers"></a>
### TRIGGERS

A Relation kind. Declares that triggering one Closure causes another to fire:

```c
px_declare(graph, submit_closure, PX_REL_TRIGGERS, save_closure);
```

Distinct from `DEPENDS_ON` (value derivation) — TRIGGERS is about causal flow, not data flow.

---

## See also

- [Why Four Abstractions](../concepts/canonical/why-four-abstractions.md) — manifesto
- [API Reference](api.md) — function-level documentation
- [Limitations](../concepts/state/limitations.md) — where these terms exceed current implementation
- [ADR index](../decisions/README.md) — decisions about these terms
