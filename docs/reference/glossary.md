# Glossary

> **Applies to**: v0.23.0. Definitions for Planex-specific terminology. Terms are listed alphabetically.
>
> Since v0.11.0 (ADR-0098) the shipping kernel is world; entries describing the archived legacy surface (the band kernel, the seven-abstraction face, their identifiers) are kept as vocabulary history — each such identifier mention carries an inline enum-allow marker, and the archived tree itself lives at tag `legacy-band-kernel-2026-12-28`. The world kernel's own core vocabulary (world, entry, cursor, fold, justification, tick) has machine-paired entries below.
>
> Refreshed from v0.4 to the v0.8 vocabulary by the 2026-12 doc-alignment pass (see [ADR-0030](../decisions/proposed/ADR-0030-affordance-visual-differentiation.md) and the changelog): the Closure is 5-stage, the abstraction count is 7, Perception is a first-class abstraction, and the intent-compilation terms (Region / AFFORDS / px_loop / px_interaction) now have entries.
>
> Nine theory entries added 2026-12-04 by the systems-level research pass (paradigm, level of abstraction, metacommunication, requisite variety, strong concept, second-order understanding, cognitive dimensions, algebraic semiotics, boundary object — each traced to a primary source). Each carries a **Load status** field — the three-level registry from the same pass: *load-bearing* (a repo hook + a traceable citation + a falsifiable commitment), *suggested* (registered, awaiting an ADR trigger), *background* (registered, not currently bearing weight). The full theory-side registry lives in [theory-load-registry.md](../concepts/background/theory-load-registry.md).

Planex uses several terms in ways that may differ from common UI library usage. This glossary is the canonical source of definitions — if a term is used in the docs without explanation, it should be defined here.

For the theoretical foundations of these terms, see [Why Four Abstractions](../concepts/canonical/why-four-abstractions.md) and the ADRs in [../decisions/](../decisions/).

---

## A

<a id="action"></a>
### Action

The third stage of a Closure. A function (`px_action_fn`) that mutates Estimates when the Closure is triggered. Receives the Intent and user data as arguments.

**Not the same as an Event** — Events in React fire callbacks that immediately mutate state; Actions are part of a structured 5-stage interaction with explicit Intent, Perception, and Evaluation.

---

<a id="adoption"></a>
### Adoption

The continuation path for a restored conversation ([ADR-0105](../decisions/proposed/ADR-0105-the-adopt-leg.md)): `world_protocol_adopt(a, open_seq)` wraps a `protocol.open` entry that is already history in a live handle. The handle is a **lens, not a store** — every answer (is_open, complete, cancel, the compaction guard) is the same fold a fresh handle's answers come from; adoption caches nothing, so undo re-opens an adopted promise exactly as it re-opens a fresh one. Refuses invisible seqs, wrong kinds, folded lifecycles (the [epoch](#epoch) answers as itself), and nameless opens. The lens vocabulary is the documented contract for every handle, fresh ones included.

---

<a id="algebraic-semiotics"></a>
### Algebraic semiotics

Joseph Goguen's formal treatment of interface meaning ("An Introduction to Algebraic Semiotics, with Application to User Interface Design", in Nehaniv (ed.), *Computation for Metaphors, Analogy, and Agents*, Springer LNCS 1560, 1999): a **sign system** is a vocabulary of constructors plus a grammar plus a semantic dictionary, and a **semiotic morphism** is a structure-preserving translation between two sign systems. Partial or lossy morphisms are first-class citizens — a "low-fidelity" rendering is a morphism that preserves some constructors and drops others, with the preserved structure stating exactly what survived.

Planex hook: every Perception channel is (formally) a semiotic morphism from the Estimate state's sign system into the channel's — pixels, a11y tree, JSON snapshot, log text each preserve different constructors of the same source. The typed-Presentation speculation (ADR-0016's Option B) would make the morphism itself typed. **Load status: background** — the vocabulary is registered; the typed-Presentation ADR does not exist yet, and Option B's startup is its named trigger.

---

<a id="archive"></a>
### Archive

The folded prefix as TEXT in the caller's hands: when [compaction](#compaction) folds `[1..floor]`, it hands out the segment's canonical dump lines (`seq|tick|actor|kind|just=[..]|payload`, one line per entry, true seqs, stitchable in order across repeated compactions — ADR-0100). Since [ADR-0103](../decisions/proposed/ADR-0103-the-restore-leg.md) the archive is a recovery asset, not a receipt: `world_restore` replays stitched archive text (plus the dump's live tail) back through the single gate, and `dump . restore = identity`. The caller owns the archive's custody — the kernel certifies each segment's FNV in the epoch marker but stores nothing.

---

## B

<a id="acta"></a>
### Acta

*Historical term (v0.11.0–v0.19.0; the kernel took its thesis's name at v0.20.0, [ADR-0115](../decisions/proposed/ADR-0115-the-kernel-name-leg.md)).* The kernel's name through the Acta era ([ADR-0097](../decisions/proposed/ADR-0097-the-acta-kernel.md)): an append-only, attested ledger of acts where **state ≡ fold over the visible prefix** and the entry's identity IS its logical instant ([tick](#tick)) — Latin for "the recorded acts" (the *Acta Diurna*, Rome 59 BC — history's first public daily record). The public face was `planex/acta.h` (now [world.h](../../include/planex/world.h)). The substrate's ontology survived every rename; the name did not survive the world session ([ADR-0114](../decisions/proposed/ADR-0114-the-world-session.md)) — the ledger became the world's medium, not its identity. See also: [Band](#band), [Tape](#tape) (the earlier substrates' names), [World](#world) (the successor name).

---

<a id="band"></a>
### Band

*Historical term (v0.6–v0.10; the archived tree lives at tag `legacy-band-kernel-2026-12-28`).* The kernel substrate of the legacy line ([ADR-0056](../decisions/proposed/ADR-0056-tape-kernel-retirement-stage4-migration-into-src.md)): an append-only array of [Entries](#entry) with a [cursor](#cursor) — the one-primitive ontology (Entry / append-only tape / cursor / fold / justification) that every legacy kernel operation was expressed over; the seven-abstraction public API ran on it. Its successor is the [world](#world) ledger — same ontology (append-only entries + cursor + fold + justification), new face, new laws. See also: Tape.

---

<a id="behavior"></a>
### Behavior

Borrowed from Conal Elliott's FRP. A time-varying value, formally `Time → a`. In Planex, an Estimate with animation is a Behavior — its value depends on the current time when sampled.

**Not a separate type** in Planex — Estimate subsumes both static values and continuous behaviors.

---

<a id="boundary-object"></a>
### Boundary object

Sociology of science's name for an object that is shared across multiple social worlds and is simultaneously **plastic** (adaptable to local needs) and **robust** (recognizable across worlds) — Susan Leigh Star & James Griesemer, "Institutional Ecology, Translations and Boundary Objects", *Social Studies of Science* 19(3), 1989, 387–420.

Planex hook: intent-as-value is the repo's boundary object — the same `px_intent`-carrying value is read by the user (who understands the goal), the framework (which routes it), the a11y channel (which announces it), and the audit log (which verifies it), without per-audience deformation. If a provenance story (who meant this, when, through which channel) is ever speculized, boundary object is its vocabulary. **Load status: background** — registered for the provenance speculation; no mechanism exists today.

---

## C

<a id="compaction"></a>
### Compaction

Law 2's memory management ([ADR-0100](../decisions/proposed/ADR-0100-the-compaction-leg.md)): `world_compact(a, keep, checkpoint, &archive)` folds the confirmed prefix [1..head-keep] into ONE `world.epoch` epoch marker, keeping the newest `keep` entries live. Seqs are never renumbered (an entry's identity is its instant — the band kernel renumbered; world refuses); the caller's state checkpoint rides the marker's payload (the band's snapshot lesson, ADR-0051 §4b); the folded segment's canonical dump is handed to the caller (the kernel never silently destroys audit data — its FNV-1a rides the marker either way); live machinery is guarded (a machine's last transition or a protocol's open entry inside the window refuses the fold); the fold is the undo floor. The band-tail compaction's world successor, as ADR-0097 registered.

---

<a id="closure"></a>
<a id="checkpoint"></a>
### Checkpoint

The fold's state claim, recorded in the [epoch](#epoch) marker's payload. Two kinds, deliberately distinct ([ADR-0107](../decisions/proposed/ADR-0107-the-certified-checkpoint.md)): the CALLER's checkpoint (`world_compact`'s `checkpoint_json`, arbitrary JSON the kernel records verbatim and never vouches for — the app's state domain is the app's) and the KERNEL's digest (`world_checkpoint`: registered machines' states, registered protocols' name/identity/openness, the cursor — the folds the compaction guards keep invariant, so the digest before a fold equals the digest after it). `world_compact_k` records the kernel's; `world_checkpoint_certified` re-checks it (true right after the fold, false once the session commits past it, re-true on undo back to the folded cursor). The certification detects DRIFT, not forgery — the FNV family's honesty, restated.

---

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

<a id="cognitive-dimensions"></a>
### Cognitive dimensions

Thomas Green & Marian Petre's usability vocabulary for **notations** — not for users, for the information artefact itself: viscosity (how much work one small change costs), hidden dependencies (what links are not visible), premature commitment (what must be decided early), progressive evaluation (can you check partial work), role expressiveness (do the parts say what they do), abstraction gradient, error-proneness, and kin. From "Cognitive Dimensions of Notations" (People and Computers V, Cambridge University Press, 1989) and the framework paper (Green & Petre, *Journal of Visual Languages & Computing* 7(2), 1996, 131–174). The dimensions are discussion tools for auditing, not measurements.

Planex hook: the public API is a notation, and the repo has run the audit — see [`2026-12-04-api-cognitive-dimensions-audit.md`](../research/2026-12-04-api-cognitive-dimensions-audit.md) (which dimension each existing mechanism already governs, and which dimensions stay open). **Load status: load-bearing** — the audit exists and cites this framework.

---

<a id="cursor"></a>
### Cursor

The ledger's "now": the position in the entry sequence that separates the settled past from the hypothetical future. Undo and redo are cursor moves — O(1), no inverse operations (the undo-is-cursor law); replay re-reads from it. On the world kernel the cursor is the fold bound (`world_fold` reads `prefix[1..cursor]`; `world_undo`/`world_redo` move it) and a new act after undo truncates the unconfirmed tail — one history, never two.

---

## D

<a id="damage"></a>
### Damage

The repair readout's WHERE ([ADR-0106](../decisions/proposed/ADR-0106-the-damage-leg.md)): the bounding box of everything that owes ink after a frame — every added/removed/changed node's declared [rect](#raster), unioned, with a changed node contributing BOTH its old and its new area (the vacated area repaints too). Rectless nodes and zero-extent rects owe nothing. The box rides the frame entry's payload (`"damage":[x,y,w,h]` or `null`) — ledger-first-class like the rest of the readout — and is the natural region for `world_raster_render_region`: what changed is all that owes ink. Not the platform compositors' damage region: derived from the tree's typed diff, never from pixel memory.

---

<a id="depends-on"></a>
### DEPENDS_ON

A Relation kind. Declares that one Estimate's value is derived from another's. When the source changes, the derived Estimate is automatically recomputed.

```c
px_declare(graph, source_estimate, PX_REL_DEPENDS_ON, derived_estimate); <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->
```

**Not the same as React's dependency arrays** — React's `useEffect([deps])` is a hint to the renderer; Planex's DEPENDS_ON is a first-class relation in a queryable graph.

---

<a id="affords"></a>
### AFFORDS

The Relation kind behind intent compilation (v0.7, [ADR-0017](../decisions/accepted/ADR-0017-intent-compilation-promotion.md)):

```c
px_declare(graph, region, PX_REL_AFFORDS, closure);   /* or a px_interaction */ <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->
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

<a id="derive"></a>
### Derive

A registered derived value of the [world](#world) session (K3, [ADR-0114](../decisions/proposed/ADR-0114-the-world-session.md)): a pure function of what it reads through the tracked reader `world_read`, recomputed by `world_settle` exactly when its tracked dependencies moved — each at most once per settle, dependencies before dependents, an unchanged value propagating nothing (the early cutoff: the value stamp moves only when the value moves). A dependency cycle is refused, loudly: the members read NaN until their inputs change. `world_frame_end` settles FIRST, so the frame the human sees carries settled values by construction.

---

## E

<a id="epoch"></a>
### Epoch

The single marker record compaction leaves for a folded prefix (ADR-0100): kind `world.epoch`, seq = the fold floor, no justification (why-chains end at it, honestly), payload `{"folded":N,"segments":K,"fnv":"...","checkpoint":...}`. Every act inside the folded range answers `world_at` as the epoch — one atomic record, never renumbered lies. Repeated compactions merge into the same marker (the payload counts the segments; the per-call archives stitch in order).

---

<a id="entry"></a>
### Entry

One append-only record of one act — on the world kernel: a kind string ("count.inc", "act.command", "present.frame"), a payload, an actor (human/machine), and a [justification](#justification) pointing at prior entries (`world_entry` is the machine form). Strictly monotone sequence, never reused — the entry's sequence number IS its [tick](#tick) (L1: one causal order).

---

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

The fifth stage of a Closure. A function (`px_eval_fn`) that returns `bool` — true if the Goal was achieved, false otherwise. If false, the runtime auto-sets the Closure's status to `PX_CLOSURE_FAILED` and generates feedback text. <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->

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

<a id="fold"></a>
### Fold

The band's read side: a reduction over the entry sequence (`px_tape_fold`), the shape every kernel read takes — the signal projection (attention), the ledger (what happened), the arrangement (where things are). Folds are the mechanism behind [Perception](#perception) projections and [replay](#tape): a projection is a fold whose output is presentation. Fold-locality is a pinned law (100k-entry fold at bounded cost).

---

## G

<a id="goal"></a>
### Goal

The first stage of a Closure. A human-readable string describing what the interaction is trying to achieve:

```c
px_closure_new("increment counter", PX_INTENT_REQUEST, ...); <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->
```

Goals are not just for documentation — they're shown in error messages when Evaluation fails: `"evaluation failed: goal \"increment counter\" not achieved"`.

---

## I

<a id="px-adjust-intent"></a>
### px_adjust_intent

The keyboard channel's intent value (v0.9, [ADR-0034](../decisions/proposed/ADR-0034-keyboard-process-form.md)) — the compile product of the keyboard process form: `{ region (embedded label), key }`. The label is embedded so the value survives capture/replay after the region's death; the named key (`PX_KEY_UP/DOWN/LEFT/RIGHT`) is payload — direction, step size, RTL flipping are the app's semantics (the ADR-0031 unit-conversion split), never routing keys (the routing key was the focus). Compiled by `px_afford_compile_focus_process` — the same AFFORDS edge the pointer's process form reads: one control, two channels, one graph. <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->

---

<a id="intent"></a>
### Intent

The second stage of a Closure. A **typed value** — one of:

- `PX_INTENT_ASSERT` — "X is true" (speaker asserts a fact) <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->
- `PX_INTENT_REQUEST` — "do X" (speaker requests an action) <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->
- `PX_INTENT_PROMISE` — "I will do X" (speaker promises future action) <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->
- `PX_INTENT_DECLARE` — "X is done" (speaker declares completion) <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->
- `PX_INTENT_EXPRESS` — "I feel X" (speaker expresses state) <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->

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

## J

<a id="justification"></a>
### Justification

Every entry carries one: pointers to the prior entries that explain it (the cause of a state, the cut that produced a snapshot). The justification graph is why the band is auditable — an entry without its justification is a protocol violation (a pinned law), and compaction's re-aiming rules (cross-segment pointers re-point at the snapshot) exist to preserve it. Undo reads justifications backward; [replay](#tape) follows them forward.

---

## L

<a id="label-defense"></a>
### Label defense

[The two-layer pattern (v0.9, [ADR-0033](../decisions/proposed/ADR-0033-label-defense.md)) that retires ADR-0017's "label typos fail silently at runtime" known issue. The compile-time half: a per-app label constant table](#define APP_L_…) shared by the `px_region_new` declaration and every `strcmp` comparison — a typo'd macro cannot compile. The setup-time half: `px_region_find_by_label(label)` resolves labels once at startup — a NULL names the typo'd label visibly, instead of a silent miss at click time.

---

<a id="level-of-abstraction"></a>
### Level of abstraction

Luciano Floridi's methodological unit ("The Method of Levels of Abstraction", ch. 3 of *The Philosophy of Information*, Oxford University Press, 2011; earlier paper in *Minds and Machines*, 2008): a **Level of Abstraction (LoA)** is a finite set of controlled observables plus the questions they can answer, and two analysts at different LoAs are not contradicting each other — they are just not at the same level.

Planex hook: the multi-channel Perception doctrine is (formally) a family of LoAs over the same Estimates — pixels, a11y tree, JSON snapshot, log text each expose a different controlled-observable set, and the multi-denotation consistency claim (same source, different channels) is the internal consistency constraint of the LoA family. **Load status: load-bearing** — the naming is new (2026-12-04), the engineering it names has shipped since v0.4.

---

## M

<a id="metacommunication"></a>
### Metacommunication

Clarisse Sieckenius de Souza's re-description of HCI (*The Semiotic Engineering of Human-Computer Interaction*, MIT Press, 2005): the designer cannot be present at use time, so the interface acts as the **designer's deputy** delivering a one-shot message to the user — "here is my understanding of who you are, what you want to do, and how; this is the system I therefore built for you, and this is how you can or should use it". HCI quality is the quality of that metacommunication.

Planex hook: the docs tree (README, how-to, intent.md, this glossary, limitations) is not an appendix to the code — it IS the metacommunication, and the governance around it (claims are falsifiable, implementation is checkable, gates are mechanical) is metacommunication verifiability engineering. **Load status: load-bearing** — the naming is new (2026-12-04); the honest-governance practice it names is the repo's founding discipline.

---

<a id="mint"></a>
### Mint

The kernel's identity authority for [world](#world) objects (K1, [ADR-0114](../decisions/proposed/ADR-0114-the-world-session.md)): `world_create` assigns the id — monotonic per session, starting at 1, never rewound by undo or abort, resynced past every restored id by `world_restore`. A caller-supplied id is identity forged in a payload, uncheckable; the mint is one comparison per create and makes collision structurally impossible. The count an aborted create spends is gone forever — reclaiming it would rewind the mint, and a rewound mint can collide with a restored session's ids.

---

## P

<a id="paradigm"></a>
### Paradigm

Thomas Kuhn's unit of disciplinary organization (*The Structure of Scientific Revolutions*, University of Chicago Press, 1962) — the exemplars a community shares. HCI's twist, from the three-paradigms paper (Harrison, Tatar & Sengers, "The Three Paradigms of HCI", CHI 2007 alt.chi) and the waves narrative (Bødker, NordiCHI '06; interactions 22(5), 2015): HCI's paradigms (human factors / engineering; classical cognitivism; phenomenologically-situated) coexist in the present tense — they stack, they do not succeed one another Kuhn-style.

Planex hook: the four-schools choice in [alternative-perspectives.md](../concepts/background/alternative-perspectives.md) is a paradigm-coordinate position (adopting the cognitive and mathematical/linguistic cores of paradigm two, the frame-budget engineering of paradigm one, seeds of three in the prototype tree); the Path C lineage's failure mode is mostly **host death**, not refutation — ideas have no age, only condition-match. **Load status: load-bearing** — this entry gives the discipline-structure citation the lineage docs already argued from.

---

<a id="perception"></a>
### Perception

The **4th first-class abstraction** (promoted v0.4, [ADR-0005](../decisions/accepted/ADR-0005-promote-perception-to-fourth-abstraction.md)) — the machine→user direction. A pure function that *denotes* state into a channel: pixels, a11y announcements, or log text. Multiple Perceptions can denote the same Estimates (multi-denotation is the a11y/test-snapshot differentiator — see `examples/multi_perception.c`).

**Historical note:** until v0.4, Perception was a Closure stage described as a no-op placeholder (the superseded [ADR-0001](../decisions/superseded/ADR-0001-perception-currently-noop.md)); that era ended with the promotion. This entry tracked the old wording until the 2026-12 doc-alignment pass — the drift the doc-freshness gate now prevents.

---

<a id="presented-world"></a>
### Presented world

What settlement and the frame build against (K3, [ADR-0114](../decisions/proposed/ADR-0114-the-world-session.md)): **the visible present PLUS the open [turn](#turn)'s buffered acts**. This is why a gesture in flight moves what the frame shows (the human sees the dragged object move) — the buffered acts are invisible to the LEDGER but visible to settlement and presentation, which is the whole difference between "committed" and "in flight". Committing or aborting moves the derived values back or forward through the same stamps; nothing is invalidated by hand anywhere.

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
### PX_REL_* <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->

Relation kind constants (the `px_rel_kind` enum in `include/planex/planex.h` — this list is the same order as the enum; see the header for the authoritative set):

- `PX_REL_BESIDE` — spatial (A is beside B in layout) <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->
- `PX_REL_DEPENDS_ON` — value derivation (A's value depends on B) <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->
- `PX_REL_TRIGGERS` — causal (A triggering causes B to fire) <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->
- `PX_REL_AFFORDS` — intent compilation (input on A resolves to B; the 6th abstraction's relation, v0.7) <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->
- `PX_REL_CONTAINS` — structural (A contains B) <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->
- `PX_REL_VARIES_WITH` — temporal (A varies with B) <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->
- `PX_REL_WITHDRAWS_FOR` — Zuhandenheit, 3-place, v3 prototype (A withdrawn from actor B) <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->
- `PX_REL_PRESENTS_FOR` — breakdown, 3-place, v3 prototype (A present to actor B) <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->
- `PX_REL_INTERPRETS_AS` — semiotics, 3-place, v3 prototype (A is read by actor B as C) <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->

---

<a id="requisite-variety"></a>
### Requisite variety

W. Ross Ashby's law (*An Introduction to Cybernetics*, Chapman & Hall, 1956, p. 207): **only variety can destroy variety** — a regulator's repertoire of responses must be at least as rich as the disturbances it must absorb, or it loses control.

Planex hook: the channel×form matrix is the repo's variety ledger. Each compiled form (pointer {closure, process}, keyboard {closure, process}, wheel {estimate} — ADR-0017/0021/0020/0031/0034) is one more cell of user-input variety the framework can absorb as typed values; the standing residuals (shortcuts, text keys, IME) are named variety gaps, and their retirement order is (per the law) a diversity ordering, not an age ordering. Cited by ADR-0031 and ADR-0034 as the matrix-completion law. **Load status: load-bearing** — the matrix cells and the residual ledger both exist and cite it.

---

## R

<a id="raster"></a>
### Raster

Law 5's display channel ([ADR-0099](../decisions/proposed/ADR-0099-the-raster-leg.md)): a deterministic software raster (`world_raster_*`) that projects the last committed frame — the SAME tree walk `world_serialize` renders — into pixels and a byte-deterministic 24-bit BMP. The channel's law is **declared visuals**: it invents nothing; a node paints a box iff it declared a rect (flag `bg`, default white), ink iff it declared text (flag `fg`, default black, the 8x16 bitmap face), the canvas clears to the root's `bg`. Tree order is paint order (the same rule the hit tie-break encodes), and a rect covers exactly the pixels `world_hit` would hit. Ported from the archived `fb.c`/`font.c` at tag `legacy-band-kernel-2026-12-28` — a deliberate port, not an inheritance.

---

<a id="relation"></a>
### Relation

One of the core abstractions. A first-class, queryable graph connecting Estimates, Closures, Regions, and Interactions. Modeled on Sketchpad's constraint graph and Christopher Alexander's semilattice concept.

**Not the same as React's component tree** — a tree can only express containment; a graph can express dependency, causality, spatial layout, grouping, and affordance uniformly.

See [ADR-0002](../decisions/accepted/ADR-0002-relation-necessity-pending-undo.md): the necessity question it left open is closed — undo-via-graph (and since v0.9 redo, the same mechanism read backward, [ADR-0029](../decisions/proposed/ADR-0029-redo-reverse-stack.md)) is the proof.

---

<a id="restore"></a>
### Restore

Law 2's persistence half ([ADR-0103](../decisions/proposed/ADR-0103-the-restore-leg.md)): `world_restore(a, archive_text)` replays canonical dump lines into the session THROUGH THE SINGLE GATE — every restored entry is a real entry (auditable, undoable, re-dumpable), assigned the seq the archive claims. The parser refuses, atomically: a first seq that is not `head+1` (a foreign history), a tick that disagrees with its seq (L1: no second clock), an epoch line (a compacted dump is not a stitched archive — hand the segments plus the live tail), a malformed line, or a future-citing justification; the operation requires the confirmed present. The typed header is rebuilt from the payload (the writers' inverse table), so machine-state folds land where the original's did. What restore does not rebuild: projections, mounts, protocol handles — history is the medium; live objects are re-derived.

---

## S

<a id="second-order-understanding"></a>
### Second-order understanding

Klaus Krippendorff's epistemology of design (*The Semantic Turn: A New Foundation for Design*, CRC Press, 2005): first-order understanding is how the artefact works; **second-order** is how its users understand it — and designed artefacts exist for their users' understanding, so the semantic properties (what it says to the user) are first properties, not decoration.

Planex hook: the vocabulary discipline is second-order understanding made institutional — the routing-surface doctrine (one vocabulary, declared fallbacks), this glossary's term governance, and the `check_terms` gate (any term used in `canonical/` must link to its definition) all treat the words the user faces as a first-class governed object. **Load status: load-bearing** — the discipline predates the naming; the naming is 2026-12-04.

---

<a id="semilattice"></a>
### Semilattice

A graph-theoretic structure where each node can have multiple parents, contrasting with a tree where each node has at most one parent. From Christopher Alexander's "A City is Not a Tree" (1965).

Planex's Relation is a semilattice, not a tree. This is why Relation can express multi-source dependencies (`all_valid` depending on multiple field estimates) that a tree cannot.

---

<a id="settlement"></a>
### Settlement

K3's discipline ([ADR-0114](../decisions/proposed/ADR-0114-the-world-session.md)): [derives](#derive) recompute by tracked dependency, each at most once per settle, dependencies before dependents, unchanged values not propagated. The shape is the build systems' lesson (Mokhov, Mitchell & Peyton Jones, "Build Systems à la Carte", JFP 30, 2020 — scheduler and rebuilder separate; minimality is "at most once, only on changed inputs"), one stratum down in the kernel's C. `world_frame_end` settles FIRST: present after settle is the law.

---

<a id="projection"></a>
### Projection

K5's mechanism ([ADR-0117](../decisions/proposed/ADR-0117-the-projection-leg.md)): `world_node_object` binds a frame node to an object's id, and at `world_frame_end` — after settle, before any walk — the type's `present` fn fills the node from the object's fields AT THE PRESENTED REVISION. The shown object IS the acted object, by construction (Hutchins, Hollan & Norman, 1985: "the same object as both an input and output entity"); the presentation is a projection of the world, never a second copy of it (the third edition's first law). An object absent at the revision leaves the frame entirely — the diff, the serializer, and the paint-order array skip it with its subtree: one frame, three walks, one rule.

---

<a id="strong-concept"></a>
### Strong concept

Kristina Höök & Jonas Löwgren's unit of interaction-design research knowledge ("Strong Concepts: Intermediate-Level Knowledge in Interaction Design Research", *ACM Transactions on Computer-Human Interaction* 19(3), Article 23, 2012): knowledge that sits **between** particular design instances and general theory — abstract enough to transfer across design situations, concrete enough to be argued with (a strong concept can meet a counterexample; a fashionable label cannot).

Planex hook: ADR-0011's essence-justified admission (tradition traceability + constitutive orthogonality + denotational semantics) is strong-concept governance in engineering form — the admission bar makes each abstraction arguable (Refutation Criteria in every ADR-0024+ decision) and the host-separability claim makes it transferable. Cited in [ADR-0011](../decisions/accepted/ADR-0011-essence-justified-abstraction-exempts-rule-of-three.md)'s References as the methodological backing. **Load status: load-bearing**.

---

<a id="region"></a>
### Region

Pure data — a rectangle plus a label (`px_region_new`). It exists to be the `a` node of an AFFORDS edge (v0.7, ADR-0017): the compile step (pointer, key, or drag) resolves a physical input against the region registry and the graph's AFFORDS edges, turning "where you acted" into "what you meant". Regions are a process-global registry scanned most-recently-declared-first (z-order by declaration order).

---

## T

<a id="tape"></a>
### Tape

*Historical term.* Synonym for the [band](#band) — the name carried by the paradigm's research lineage (the ADR-0051/0052 stratum work). Retired with the legacy line (ADR-0098): the header and the `tape-battery`/`tape-bench` targets it named live in the archived tree at tag `legacy-band-kernel-2026-12-28`.

---

<a id="tick"></a>
### Tick

The world kernel's single causal order (L1, [ADR-0097](../decisions/proposed/ADR-0097-the-acta-kernel.md)): an [entry](#entry)'s identity IS its logical instant — there is no second time source (the synchronous-languages lesson: order suffices; a second clock corrupts). Wall-clock milliseconds are display-only metadata on the entry, never causal order. `world_now` reads the cursor as the current tick; behaviors are pure functions of the tick (L3).

---

<a id="triggers"></a>
### TRIGGERS

A Relation kind. Declares that triggering one Closure causes another to fire:

```c
px_declare(graph, submit_closure, PX_REL_TRIGGERS, save_closure); <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; the term is kept as vocabulary history) -->
```

Distinct from `DEPENDS_ON` (value derivation) — TRIGGERS is about causal flow, not data flow.

---

<a id="turn"></a>
### Turn

The world session's transaction (K2, [ADR-0114](../decisions/proposed/ADR-0114-the-world-session.md)): one open turn per session holds the visible present's seq (the base), a read-set, and buffered acts — the gesture's atoms, invisible to the ledger until commit. Commit validates every read object still resolves to its base stamp (a stale read refuses loudly, nothing applied; Harris, Marlow, Peyton Jones & Herlihy, "Composable Memory Transactions", PPoPP'05); the conflicts are queryable; `world_turn_force` is the actor's explicit override; abort leaves the ledger byte-identical. The direct-manipulation gesture — pick up, move, drop — is a turn (Hutchins, Hollan & Norman, 1985).

---

## V

<a id="vocabulary"></a>
### Vocabulary

K4's verb table ([ADR-0114](../decisions/proposed/ADR-0114-the-world-session.md)): `world_vocab_define` binds a type to its verbs; each verb's `afforded` predicate is a function of the object's CURRENT fields; the mutation faces (`world_act`, `world_turn_act`) check it at ACT time — a locked object refuses `move` at the gate, not later in the app. `world_affordances` reads the same fold the world reads: **no second store exists to drift** (an app-side affordance table is exactly the mirror the design refuses).

---

## W

<a id="world"></a>
### World

The kernel itself since v0.20.0 ([ADR-0115](../decisions/proposed/ADR-0115-the-kernel-name-leg.md)): `world_open` opens a world — an append-only, attested ledger of acts where **state ≡ fold over the visible prefix**, one mutation gate (`world_commit`), one clock, one serializer per frame; undo/redo are [cursor](#cursor) motions that behavior machines and machine promises fold back with; the public face is [world.h](../../include/planex/world.h) and the 258-law battery (`make test_world`) pins it. The name is the thesis's own: the interface is a world, the world is a ledger (through v0.19.0 the kernel was named [Acta](#acta)). And the kernel's noun (K1, [ADR-0114](../decisions/proposed/ADR-0114-the-world-session.md)): objects with [kernel-minted](#mint) identity, mutated only through the single gate (`world.create` / `world.act` / `world.erase` entries — auditable, undoable, foldable like everything else). **The world is a fold over entries**, not a store beside the ledger: `world__at` resolves an object as the epoch's in-memory snapshot plus a scan of the live window; undo rolls the world for free (it is the cursor); compaction hands the epoch the world snapshot so the fold's cost stays O(live window); restore replays the entries and resyncs the mint. The third-edition thesis in one line: the interface is a world, the world is a ledger.

---

## See also

- [Why Four Abstractions](../concepts/canonical/why-four-abstractions.md) — manifesto
- [API Reference](api.md) — function-level documentation
- [Limitations](../concepts/state/limitations.md) — where these terms exceed current implementation
- [ADR index](../decisions/README.md) — decisions about these terms
