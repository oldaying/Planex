# The mechanism redesign — the eight mechanisms the buried lineages fund

> **Status**: Canonical design note, dated 2026-12-25. This is the design pass consuming [2026-12-25-buried-lineage-excavation.md](../../research/2026-12-25-buried-lineage-excavation.md); the shipping decision it proposes is [ADR-0095](../../decisions/proposed/ADR-0095-deterministic-conversation-mechanisms.md). It sits *inside* the ADR-0094 three-plane frame — every mechanism below is assigned to a plane — and amends no plane boundary. It follows the repo's honesty rules: every load-bearing citation below was opened in the excavation pass; unverified loads are named and barred from carrying weight.

---

## 1. The derivation, from evidence to requirements

The excavation pass returned ten buried mechanism ideas with verified sources. Composed, they yield one sentence that the current docs' essence layers imply but never state this sharply:

**A UI is a coupling held by feedback between two asymmetric systems — a ~10-bits/s intentional system and a GHz computational system — and the only medium the coupling has is a history of acts both sides have confirmed.**

From this sentence, four kernel requirements fall out, each anchored to an opened source (excavation §3–4):

[- **R1 — the history is attestable**: every step of the coupling must be nameable, replayable, and foldable to the visible state. Anchors: the conversation-for-action loop (Winograd & Flores 1986, [opened] secondary); the band](../../reference/glossary.md#band)'s own 108-law practice.
- **R2 — the machine side must present a continuous-time view of state**: animation, dragging, inertia are continuous phenomena and cannot honestly be assembled from discrete events. Anchor: Fran's behavior semantics (Elliott & Hudak ICFP 1997, [opened]).
- **R3 — propagation must be deterministic and incremental**: the slow side's "why did it become this" must have one answer, and the repair must touch only the affected part. Anchors: the synchronous languages' logical instant (Lustre/Esterel, [opened]); self-adjusting computation's change propagation (Acar et al. POPL 2002, [opened]).
- **R4 — presentation must be typed**: a click is a command to *a typed object*, not a coordinate. Anchor: Genera's presentation types and output recording (Symbolics, [opened]).

[The six mainstream kernel strata checked (React, Flutter, SwiftUI, Qt, Dear ImGui, Elm) allocate their mechanism budget to diff caches, signal graphs, or message loops — engineering compensations for R1–R4, not the requirements themselves. Planex's current seven-abstraction surface covers R1 fully (the band), R2 partially (Estimate](../../reference/glossary.md#estimate)[ has trajectories but no continuous sampling semantics), R3 not at all (propagation is unformalized), R4 on the query side only (AFFORDS](../../reference/glossary.md#affords) in, presentations out). This note redesigns the mechanism layer to close those gaps *without* moving plane boundaries.

## 2. The eight mechanisms (M1–M8), each with its alternatives table

### M1 — Logical time axis ([tick](../../reference/glossary.md#tick))

A monotone logical instant replaces wall-clock as the order of everything: entries, samples, propagation, frames. Wall time survives only as an animation sampling domain, never as causal order. *Plane 1 property of every act.*

| Alternative | Provenance | Why rejected |
| --- | --- | --- |
| Wall-clock stamps | every mainstream event system | non-reproducible; causality can invert under clock skew |
| Frame numbers | game loops | a second, competing order source alongside logical events |
| Vector clocks | distributed systems | UI has no partial-order need at single seat |

**Links**: tick orders M2's entries, samples M3's behaviors, paces M4's traces, numbers M5's frames, scales M7's protocol transitions. **Essence**: R3's determinism half. **Sources**: Lustre/Esterel [opened]; the band's Seq already is one — this mechanism *names* what the code does and demotes `wall_ms` from causal to display-only.

### M2 — Attestable ledger (declarative undo as cursor motion)

[All change is append-only; state ≡ fold](../../reference/glossary.md#fold)[(ledger[0..cursor]); undo is cursor](../../reference/glossary.md#cursor)-left, redo cursor-right, reproject is re-fold. Zero inverse operations, zero compensation logic. *This is the band, restated as the single undo mechanism.*

| Alternative | Provenance | Why rejected |
| --- | --- | --- |
| Snapshot stacks | the current `px_undo` | two sources of truth vs the ledger — the exact defect the redesign removes |
| Command/inverse pairs | Qt QUndoStack | every command hand-writes its inverse; inverses drift |
| Graph-driven snapshots | the current `undo.c` | a third coexisting mechanism; folded into the cursor path here |

**Links**: M2 is M1's container, M4's trace host, M7's act store. **Essence**: R1 complete — every step attested (the `just` pointers) and replayable. **Sources**: the 108-law battery's own practice; output recording [opened] as the isomorphic precedent.

### M3 — Continuous-time state (behavior / event typing)

[State splits into two types: **behavior** (a function of tick or sample time — animation paths, drag intermediates, scroll positions) and **event** (discrete committed entries). Behavior evaluation writes no entry](../../reference/glossary.md#entry); it is sampled into frames. Events are always appended. *Plane 2, on plane-1 ticks.*

| Alternative | Provenance | Why rejected |
| --- | --- | --- |
| Pure behaviors | early FRP implementations | the space-leak history; Elliott's own fix is the push-pull split |
| Pure events | Elm post-FRP | discards continuous interaction — Elm's own farewell postmortem |
| Sample caches | current Estimate | caches the value, loses the semantics |

**Links**: behaviors sample on M1's ticks; samples render through M5; sample commits enter M2 as events. **Essence**: R2. **Sources**: Elliott ICFP 1997 [opened], Push-Pull 2009 [opened]. The Estimate family becomes the behavior container; its Friston citation is demoted to annotation until that source is opened.

### M4 — Trace propagation (incremental, auditable)

Evaluation leaves a trace (Adapton-shaped named-thunk dependency records); change propagation repairs exactly the affected trace nodes; trace nodes are first-class ledger-referable objects, so *what changed, how far, at what cost* is auditable. The propagation counters the loop already carries become trace readouts, not decorations. *Plane 2→3 boundary, formalized.*

| Alternative | Provenance | Why rejected |
| --- | --- | --- |
| Dirty-flag graphs | React-class reactive | answers "who is dirty," never "what shape was the repair, at what cost" |
| Full recompute per frame | ImGui | kept *only* as the LOD bottom rung — the escape hatch, correctly priced |
| Trace + change propagation | Acar/Adapton | **adopted** |

**Links**: the trace paces on M1; lives in M2; feeds M5's incremental frames. **Essence**: R3's incremental half. **Sources**: Acar et al. POPL 2002 [opened]; adapton.org [opened]. Frame-budget overruns drop LOD rungs — the existing ladder, kept.

### M5 — Typed presentations

Presentation output is a typed, identified, hittable presentation tree, not a pixel stream. A frame serializes the tree; a click compiles to a typed command on the object hit (the existing afford compiler absorbs this role); a11y, audit, and test snapshots are channel serializers of the *same* tree, not sibling render functions. *Plane 3, reading plane 2.*

| Alternative | Provenance | Why rejected |
| --- | --- | --- |
| Component tree + diff | React/Flutter | identity by key patches; a11y as a bolt-on channel |
| Immediate redraw | ImGui | no cross-frame object identity |
[| Parallel channel functions | current Perception](../../reference/glossary.md#perception) | channels share no identity; drift by construction |

**Links**: reads M2/M3, is hit by M6's machines, commands through M7. **Essence**: R4; Peirce's triad gives the checking structure (contract / state / interpreted understanding — three separately testable sides, [opened] SEP). **Sources**: Genera [opened].

### M6 — Interactors (behavior machines, orthogonal to graphics)

Interaction behaviors (hover, press, drag, hold) are independent state machines mounted on presentation objects; one machine serves many objects, one object accepts many machines; machines communicate only on transitions (transition → entry, sampling → behavior), zero work on the hot path. *Plane 3, the existing interaction family's semantics kept verbatim, its mounting model renamed.*

| Alternative | Provenance | Why rejected |
| --- | --- | --- |
| Direct callbacks | mainstream | behavior neither composable nor auditable |
| Behavior embedded in objects | HyperCard | not reusable across objects |

**Links**: machines mount on M5's objects; their begin-sample-commit-cancel cycle is the existing ADR-0018 discipline; the View–Editor pairing (Reenskaug [unverified primary] — barred from load-bearing) survives as a *naming convention only*: every presentation object may name a paired editor. **Essence**: behavior is a relation (Gibson: the object offers, the behavior takes), not an object property. **Sources**: GARNET [opened]; Gibson affordance [opened].

### M7 — The commitment protocol

Commands are typed, serializable acts with illocutionary force (request / assert / commit / declare); machine-side async work runs an explicit open→complete/cancel protocol machine; transitions are entries; user-visible machine state is protocol position, not scattered booleans. The existing `promise/declare/fail` triad is promoted to the protocol machine; session-type conformance stays as the optional guard, demoted from mandatory (the __gap__ hardline softens to a lint, not a wall).

| Alternative | Provenance | Why rejected |
| --- | --- | --- |
| Promises/futures | JS-class | no protocol position, no replay |
| Workflow engines | enterprise | weight without essence |

**Links**: acts enter M2, pace on M1, present through M5's channels. **Essence**: R1's machine-side half. **Sources**: SEP Speech Acts [opened]; Winograd & Flores [opened secondary].

### M8 — The human-constants contract layer

The verified constants — MHP's 100/70/70 ms cycles, 7 s decay; Cowan's 4±1; Zheng & Meister's 10 bits/s — become one config object the kernel consults; frame budget, attention ledger, LOD thresholds all derive from it. The current `PX_TAPE_PHYSICS` is exactly this shape; the excavation verified its numbers to the digit and adds the bandwidth constant. <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098) -->

| Alternative | Provenance | Why rejected |
| --- | --- | --- |
| No constants layer | all six mainstream strata | the coupling's physical asymmetry is unpriced; thresholds scatter as magic numbers |

**Links**: M8 prices M4's frame budget and M7's feedback deadlines (≈170 ms to any in-progress acknowledgment — perceptual + cognitive cycle, with Shneiderman's reversibility/incremental contract [opened] as corroboration). **Essence**: the coupling's physical parameters, one place. **Sources**: MHP/Cowan/Zheng-Meister/Fitts [opened].

## 3. Mechanism-to-plane map (the ADR-0094 compatibility clause)

| Mechanism | Plane | One-way rule |
| --- | --- | --- |
| M1 tick, M2 ledger, M7 acts | 1 (ACT) | committed prefix immutable |
| M3 behaviors, M4 traces | 2 (MEANING) | pure folds of committed prefix |
| M5 presentations, M6 interactors | 3 (PRESENT) | rebuildable from 1+2 |
| M8 constants | kernel-wide config | consulted by all, owned by none |

No mechanism crosses a plane boundary upward; the redesign is *within-plane machinery*, so ADR-0094's one-way rule is strengthened, not amended. The seven-abstraction doc surface inherits the mapping (the machine-checkable registry lives at plane-registry.md (`../../reference/plane-registry.md`, in the archive tag)[): Relation](../../reference/glossary.md#relation)[→M5's graph, Estimate](../../reference/glossary.md#estimate)[→M3's container, Closure](../../reference/glossary.md#closure)[→M7's acts, Perception](../../reference/glossary.md#perception)→M5's channels, px_loop→M4's audit, intent compilation→M5's hit path, px_interaction→M6.

## 4. Migration order (three legs, each battery-gated)

1. **Leg A (M1+M2)**: name the Seq as tick, demote `wall_ms` to display-only, route `px_undo` through cursor folding, retire the snapshot-stack dual. Closes the two structural defects (irreproducibility, dual truth). No public API shape changes.
2. **Leg B (M8+M4)**: constants object revision per the excavation's digits; trace counters formalized as the propagation readouts.
3. **Leg C (M5's typed presentations, minimal)**: afford compile retargeted from coordinates to presentation objects, one channel serializer family.

Each leg ships with its own law battery extension, per the repo's differential-baseline discipline.
