# The paradigm family interrogation — the external selection criteria applied to the task domain, and the family combination they license

> **Status**: Research record, frozen at its date (2026-12-06). Filed per the research charter: investigative, dated, frozen. It registers no decision itself (§9); the decision it informs — the paradigm-change ADR — is [ADR-0040](../decisions/proposed/ADR-0040-family-combination-paradigm-stance.md), landing in the same window. The open dispositions it touches are the same as the [2026-12-06 impact survey](2026-12-06-paradigm-impact-survey.md)'s: [ADR-0009](../decisions/accepted/ADR-0009-essence-rederivation-v3.md)'s and the conditional thesis of [`abstraction-form.md`](../concepts/canonical/abstraction-form.md) — neither is closed by this pass.
>
> **The question (the commissioning brief, verbatim)**: 'usefirsttenfivechapterinterrogate criterion by criterion Planex the task-domain properties, derive candidate family combinations, againreturn to the repository for a paradigm changemore ADR;can be resumed then 36 paradigm surveyqueueand T-W5 aftercontinueverification.'— use Chapter 15's criteria to interrogate Planex's task-domain attributes item by item; derive the candidate family combinations; return to the repo and make the paradigm-change ADR; the ADR-0036 paradigm-check queue and the T-W5 follow-up validation can then continue.
>
> **What this document is NOT**: not a fifth frame derivation, and not a paradigm contest. The four previous passes each derived their own comparison frame before they could use it ([2026-12-05 archaeology](2026-12-05-paradigm-archaeology-review.md): R1–R3; [2026-12-05 form excavation](2026-12-05-paradigm-form-excavation.md): F1–F3; [2026-12-06 web excavation](2026-12-06-paradigm-web-excavation.md): the W-clusters; [2026-12-06 impact survey](2026-12-06-paradigm-impact-survey.md): the seven-question coordinate system). This pass does not derive a frame — it **imports** one: the HCI canon's own paradigm-selection criteria, as systematized by the companion analysis *A systematic survey of UI paradigms* (2026-12-06, this research program's external deliverable; below, "the companion report": its ch. 2 five-dimension framework D1–D5, its ch. 14 twelve-family matrix, its ch. 15 criteria C1–C8). And it points that instrument at a target the previous passes never isolated: the **task domain's intrinsic attributes** — not the paradigm space, not the repo's form. The deliverable is a family combination, not a winner.

---

## 1. The instrument (stated first, with its honesty ledger)

The companion report's ch. 15 closing paragraph states the method this pass executes. Quoted verbatim so the steps below are auditable against it:

> when concretely applied, firstwithsecondchapter'sfivedimensions framework characterizes the task domain's intrinsic properties — intent granularity, error cost, feedback needs, state scaleandinitiative expectations;againitem-by-item comparisonabovetableeliminate those failing the hardconstraint'sfamilyfamily;mostafteramong the candidate familiesindoing combination design, and with thesixchapter'sdirect manipulationevaluation [13] andfirsteightchaptertrust criteria [40][41] cross-check the combination plan'stwo.

Three steps: characterize the domain's five intrinsic attributes; eliminate families per criterion (hard constraints, **not** weighted averaging — the report is explicit that the literature supplies no weights); design combinations among the survivors and check their two ends against the direct-manipulation criticism [13] and the trust criteria [40][41].

The eight criteria, with their literature bases and this pass's verification status per source (the web excavation's four-level ledger: [fetched-prior] full text opened by an earlier pass; [landing] publisher/official page opened; [snippet] located via search-result content; [companion] cited at the level the companion report's own literature audit carries it — no claim below leans on a [companion] source beyond the criterion's own one-line statement):

| # | Criterion (the companion report's ch. 15, table 4) | Basis | Status |
|---|---|---|---|
| C1 | intent granularity — process-level intents favor low-distance direct manipulation; goal/constraint-level intents license delegation or dialogue | Maes 1994 [32]; Nardi 1993 [68] | [snippet] / [snippet] |
| C2 | error cost and reversibility — high-cost operations demand reversibility, confirmation, human-side initiative | Shneiderman 1983 [23] | [companion] |
| C3 | learning-to-expressiveness match — occasional tasks favor menus/dialogue; repetitive tasks repay commands/programming vocabularies | Shneiderman 1983 [23]; Myers 1998 [10] | [companion] |
| C4 | feedback bandwidth need — continuous spatial tasks demand continuous feedback, or the interaction degrades to command-style | Shneiderman 1983 [23] | [companion] |
| C5 | state visibility need — long-horizon, multi-turn tasks must externalize system state and common ground, or the evaluation gap is unclosable | Hutchins/Hollan/Norman 1985 [4]; Clark 1996 [31] | [companion] / [fetched-prior] |
| C6 | initiative allocation — initiative is an explicit design variable, allocated by inferred uncertainty, not a default | Horvitz 1999 [34]; Lueg et al. 2019 [70] | [fetched-prior] / [snippet] |
| C7 | verifiability and trust — the higher the abstraction level, the more explicit checkable output and error-correction channels are required | Shneiderman 2020 [41]; Amershi et al. 2019 [40] | [snippet] / [snippet] |
| C8 | composition over single-pick — real interfaces are paradigm combinations; adoption is social, and the beneficiary and the user may differ | van Dam 1997 [24]; Grudin 1994 [45] | [snippet] / [companion] |

Two of the bases are already load-bearing in this repo's own registry: Horvitz's twelve principles are the attention ledger's registered feature specification (the web excavation's W3), and Clark's grounding criterion is W1's registered bar for the uptake protocol. The remaining ten are new to the repo; the reading list (§10) carries the verification level and one URL each. What this pass accepts from the companion report — and audits only at the citation level, not by re-deriving — is the **synthesis**: that these eight, so stated, are the selection criteria. The synthesis is the companion report's; any error in a criterion's formulation is inherited, not discovered here.

## 2. Step one — the task domain's five intrinsic attributes

First the domain itself, stated as the instrument needs it. Planex's task domain is the one the [intent sheet](../concepts/canonical/intent.md) fixes: single-user, 2D, desktop-or-headless interactive applications, built in C17 with zero external dependencies, where widgets emerge from seven typed abstractions and denotation fans out to pixels / a11y / audit log. The domain has **two inhabitants**: the developer (the library's direct user, who writes against the typed vocabulary) and the end user (the developer's app's user, who touches channels). C8's beneficiary/user split lands exactly there, and the interrogation keeps both in view throughout.

**A1 intent granularity (intent granularity): dual, process-dominant.** The dominant load is process-level: every desktop channelxform cell compiled to date is incremental input — pointer {closure, process} and keyboard {closure, process} ([ADR-0021](../decisions/accepted/ADR-0021-v08-drag-begin-afford.md), [ADR-0034](../decisions/proposed/ADR-0034-keyboard-process-form.md)), the wheel's estimate-target form ([ADR-0031](../decisions/proposed/ADR-0031-wheel-compile-form.md)); the standing residuals (shortcuts, text keys, IME) are the same class. But goal-level intents are already first-class **values**: Closure carries the Goal stage first in its five-stage arc, intent compilation exists precisely to compile physical input into typed intents ([ADR-0017](../decisions/accepted/ADR-0017-intent-compilation-promotion.md)), and the derivation track logs intents as an append-only record. The domain refuses a single-granularity answer: process inputs dominate by frequency; goal expression is structural, not aspirational.

**A2 error cost (error cost): low per edit, with a named high-cost residue.** Per-edit cost is low and reversibility is structural, not bolted on: intent-as-value round-trips through serialize/replay (pillar 1's own falsifiable test), undo/redo is mechanical, and redo is the undo graph's reverse stack ([ADR-0029](../decisions/proposed/ADR-0029-redo-reverse-stack.md)). The high-cost residue is protocol-level, and it is the exact hazard `conv/` exists to prevent: half-applied worlds and silently drifting common ground between parties who disagree about the committed state ([ADR-0035](../decisions/accepted/ADR-0035-conversation-kernel-spike.md)). So: most moves are cheap and reversible by construction; the expensive class is the contested/breakdown class, where the cost is paid in trust, not bytes.

**A3 feedback needs (feedback demand): continuous, spatial, per-frame.** Perception denotes state as pure functions to pixels; the frame budget is a budgeted contract (E2), not an aspiration; `px_loop` owns lifecycle, audit, interruption, and replay. The domain's feedback law is Shneiderman's own triad — rapid, incremental, immediately visible — and the repo already enforces it as a budget.

**A4 state scale (state scale): two regimes.** Frame-scale state (the widget graph) is externalized as the interface itself — the D4 "high, state external" cell, denoted every frame. Record-scale state (the append-only intent log, the epochs, the audit channel, the conversation record) is long-horizon and multi-turn: it must survive across turns with its common ground inspectable. The two regimes are different demands: the first is satisfied by making the world visible; the second by making the **record** visible. A family that serves one regime and starves the other fails the domain at half its state.

**A5 initiative expectations (initiative expectation): mixed, uncertainty-priced, human-veto.** The end user opens most turns (input events); but the system must sometimes initiate: the repair offer is a derived protocol move with no setter (uptake, not callback), breakdown surfacing is a derived state, and Estimate carries time-plus-uncertainty with confidence first-class — prediction is in the domain's vocabulary. The derivation track already prices this: the attention-economy ledger debits INITIATIVE/SURPRISE. So the expectation is neither classic human-initiates nor system-led: it is mixed initiative, with the price mechanism already named.

## 3. Step two — the C1–C8 interrogation, item by item

Each criterion is posed against the five attributes; the verdict names which families survive it and which die. The 12-family set is the companion report's ch. 14 matrix verbatim (batch/command line, form/menu, direct manipulation/WIMP, conversational, delegation/agency, hypertext/Wiki, VR/embodied space, AR/MR, multimodal fusion, universal/situated/implicit, tangible/physiological, metaprogramming).

### C1. intent granularity [32][68]

- **The question**: are the domain's intents process-level or goal-expressible?
- **The answer**: both, process-dominant (A1). The dominant load compiles incremental input; goal-level intents exist as typed values.
- **The verdict**: direct manipulation is **mandated** for the dominant load (low expression distance for process intents); the goal-expressible half **licenses** conversation and delegation as layers, and Nardi's end-user-programming reading [68] already names the goal-expression substrate the repo actually built — a programming vocabulary over typed values. The single-family answer dies at the first criterion: a pure direct-manipulation domain has no Goal stage to type; a pure delegation domain drowns the drag.

### C2. error cost and reversibility [23]

- **The question**: what does the domain's error economy demand?
- **The answer**: reversibility by construction (A2) plus a named high-cost class (contested state) that demands confirmation with the human holding the veto.
- **The verdict**: direct manipulation's incremental reversibility is satisfied structurally (serialize/replay; the reverse stack). For the high-cost class, the confirmation mechanism already exists as a protocol move: offer -> uptake -> agree/contest — uptake IS the confirmable, human-side-initiative action. Any family that removes reversibility (batch) or removes the veto (silent delegation) fails.

### C3. learning-to-expressiveness match [23][10]

- **The question**: occasional or repetitive users? learning budget or expression budget?
- **The answer**: both populations, and they split cleanly (§2): the end user's tasks are spatial and learned-in-use; the developer's tasks are repetitive and expert — and the developer is the library's *direct* user.
- **The verdict**: for the end user, direct manipulation (low learning cost, continuous feedback). For the developer, the domain already supplies the high-expressiveness arm: a typed intent vocabulary, graph queries, and replay — a **programming-style vocabulary** [68], i.e. the metaprogramming family serving the substrate population. Menus/forms fail as a primary for the repetitive-expert population precisely where they succeed for the casual one — C3 is where the two-inhabitant domain forces a combination.

### C4. feedback bandwidth need [23]

- **The question**: does the domain contain continuous spatial tasks?
- **The answer**: yes, dominantly (A3) — the frame-budgeted pixel channel.
- **The verdict**: this is the hardest constraint in the set, and it eliminates as *primary*: batch/command (batch/line feedback), pure delegation (low, async feedback), the ambient/implicit families (peripheral, low-bandwidth). The conversational family on its own also fails here — its feedback is turn-paced (the companion report's own ch. 14 row: inround) and cannot carry a continuous spatial channel. Direct manipulation is the only surviving base. C4 is the criterion that kills the monolithic reading of the repo's own thesis — see §5, Combination D.

### C5. state visibility need [4][31]

- **The question**: does the domain have long-horizon, multi-turn tasks whose state and common ground must be external?
- **The answer**: yes — the record-scale regime (A4): the intent log, the epochs, contested-state repair across turns.
- **The verdict**: direct manipulation alone fails this half: state-in-the-screen externalizes the *world*, not the *record* of what was agreed. The conversation family supplies grounding — presentation/acceptance phases and the purpose-relative grounding criterion the web excavation already registered as the uptake protocol's own bar (W1). And the record itself (the append-only log, the audit channel as a denotation channel) supplies the externalized common ground — the hypertext family's *record-as-medium* property, absorbed as substrate rather than adopted as family.

### C6. initiative allocation [34][70]

- **The question**: is initiative a design variable here, and who may take a turn?
- **The answer**: mixed and priced (A5): the ledger debits INITIATIVE/SURPRISE; Breakdown has no setter (the system's turn exists as a derived, typed state — Lueg's fifth interaction type [70] as a protocol move, not an ambient takeover); Horvitz's allocation-by-inferred-uncertainty [34] is the principle the Estimate's confidence field already exists to serve.
- **The verdict**: classic human-only-initiative direct manipulation fails the repair case (when the world is contested, the *system* must be able to open the turn). Pure system-led delegation fails C2. The surviving form is mixed initiative with the uncertainty price explicit — which is what the ledger already is.

### C7. verifiability and trust [41][40]

- **The question**: what must exist before the domain licenses high-abstraction layers?
- **The answer**: the trust substrate is already structural: every system move is an intent value (serializable, replayable), the audit channel is one of the three standing denotation channels, and correction paths exist at both layers (undo for moves; uptake/contest for protocol). Amershi's guidelines [40] (make system actions visible; support efficient dismissal/correction; time services and interruptibility) and Shneiderman's HCAI triad [41] (reliable, safe, trustworthy — human in control) each have a named, existing mechanism to land on.
- **The verdict**: the goal-level layers are licensed **conditionally** — the condition is exactly that the checkable-output and correction channels exist, i.e. C7 converts from a criterion into a **standing release condition** on every future delegation-layer surface. This is the criterion the ADR carries forward as the licensing clause.

### C8. composition over single-pick [24][45]

- **The question**: is a single family even an admissible answer, and who adopts?
- **The answer**: no — C1 through C7 have already forced layers; and adoption is Grudin's social process [45] with the developer as adopter: any layer must be adoptable as a typed, copy-in, zero-dependency form ([ADR-0003](../decisions/accepted/ADR-0003-no-ai-integration.md)'s world, [ADR-0004](../decisions/accepted/ADR-0004-use-c-not-rust-zig-cpp.md)'s toolchain).
- **The verdict**: the deliverable of this pass is by construction a **combination**, and each layer must pass the distribution test the [impact survey](2026-12-06-paradigm-impact-survey.md) §6.3 already registered (Gabriel's single-file copy-in shape) — a paradigm layer that cannot be adopted worse-is-better is a paper layer.

## 4. The elimination matrix

The repo's own hard constraints participate in the elimination as a tenth column — the domain's non-goals are part of the domain ([non-goals.md](../concepts/canonical/non-goals.md): NG-1 no AI, NG-2 research-grade not React-replacement, NG-3 no DOM backend; plus ADR-0004's C17 and the zero-dependency discipline).

| Family | C1 | C2 | C3 | C4 | C5 | C6 | C7 | C8 | Repo hard constraints | Verdict |
|---|---|---|---|---|---|---|---|---|---|---|
| batch/command line | fails (no goal or low-distance process) | fails (reversibility bolt-on) | half-pass (expert arm) | **fails** | fails | — | — | — | — | Eliminated as primary; survives as substrate (the replayable log, the audit batch) |
| form/menu | half | pass | fails (expert arm) | half | half | pass | — | — | — | Expressible as a pattern (denotation + compiled region afford), not the paradigm |
| **direct manipulation/WIMP** | **pass** | **pass** | pass (end user) | **pass** | half (frame regime only) | fails (repair case) | pass | pass | pass (pixels, channelxform) | **The base layer** |
| **conversational** | pass (goal arm) | **pass (uptake)** | — | fails as base | **pass** | **pass (repair offer)** | **pass** | pass | pass (`conv/`, turn + protocol) | **The coordination layer** |
| **delegation/agency** | pass (goal arm) | conditional | — | fails as base | half | **pass (uncertainty-gated)** | **pass only with audit+correction** | pass | **bounded by NG-1: deterministic, typed, replayable — no model-based agency** | **Licensed as a bounded layer** |
| hypertext/Wiki | — | — | — | — | pass (record-as-medium) | — | — | fails (multi-user) | — | Substrate (the record), not a family in this domain |
| VR / embodied space | — | — | — | pass | — | — | — | — | fails (domain boundary: 2D desktop/headless) | Out of task domain |
| AR / MR | — | — | — | pass | — | — | — | — | fails (domain boundary) | Out of task domain |
| multimodal fusion | — | — | — | — | — | — | — | — | absorbed: multi-channel *denotation* is pillar 2; input channels are the channelxform matrix | Absorbed as property |
| universal/situated/implicit | — | **fails (confirmation removed)** | — | fails (bandwidth) | fails | — | fails | — | **fails NG-1's explicitness thesis (every input denotes)** | Eliminated |
| tangible/physiological | — | — | — | — | — | — | — | — | fails (hardware out of domain) | Eliminated |
| **metaprogramming** | pass | pass | **pass (developer arm)** | pass (immediate recompute ≈ the frame law) | **pass (grid-as-state ≈ record visible)** | — | pass | pass | pass (the typed vocabulary IS the library) | **The developer substrate** |

Two eliminations deserve their reasoning stated, because they are the ones a reader might contest:

- **conversational as base (C4)**: the repo's own thesis names the conversation as the channel ([ADR-0035](../decisions/accepted/ADR-0035-conversation-kernel-spike.md)). The matrix row is not a refutation of the thesis — it is a *layer assignment*: turn-paced feedback cannot carry the frame-budgeted spatial channel; the conversation is the coordination protocol **above** the base, which is exactly the "protocol, not runtime" refinement the web excavation registered (its §6 community finding, and the impact survey's cross-cutting finding 7). C4 is the first criterion in four passes that gives that refinement a *structural reason* rather than a preference.
- **delegation/agency bounded by NG-1**: the HCI family and the repo's non-goal collide on one word — *agent*. The resolution: what C1/C6/C7 license is not model-based agency but **deterministic, typed, replayable delegation** — the wheel's compile form already is a delegation-shaped surface (the user states intent at estimate-target distance and the system compiles the adjustments); the ledger already prices initiative; nothing in that layer requires an AI in the dependency tree, and NG-1's own rationale (intent-as-value justified by non-AI benefits) already draws the boundary this way.

## 5. Step three — the candidate combinations

**Combination A (the recommendation).** A four-layer stack plus one substrate:

1. **Direct manipulation — the denotation base.** The continuous spatial channel: pixels, the channelxform cells, incremental reversibility, the frame budget. (C1 process arm, C2, C4, C3 end-user arm.)
2. **Conversation — the coordination protocol.** The turn (instant coherence), offer -> uptake -> agree/contest, repair as a protocol move: the confirmation and grounding machinery for everything that crosses turns. (C2 uptake, C5 grounding, C6 repair initiative.)
3. **Delegation, uncertainty-gated and audit-conditioned — the initiative layer.** Goal-expressible moves where the system compiles or predicts (compile forms, Estimate), priced by the INITIATIVE/SURPRISE ledger, released only where the C7 condition holds (audit channel + correction path + human veto), bounded by NG-1 to deterministic typed forms. (C1 goal arm, C6, C7; ADR-0003.)
4. **Metaprogramming — the developer substrate.** The typed intent vocabulary, graph queries, replay, the mapping table: the library as an end-user-programming substrate for its adopter population. (C3 developer arm, C8.)
5. **Substrate: the append-only record.** The log, the epochs, the audit channel — the externalized common ground under every layer. (C5; the hypertext family's medium property.)

**Combination B (conservative: A minus layer 3).** Fails C6: with delegation unlicensed, the system can never open a turn except in repair, prediction has no priced expression, and the Estimate abstraction's uncertainty half idles — the ledger debits a category nothing may spend. The domain's A5 is precisely not this.

**Combination C (the silent agent: A minus layer 2).** Fails C2's confirmation and C5's grounding for exactly the high-cost class: contested state resolved by silent recompute is the trust failure the 1997 debate [35] already named, and the repo's own Breakdown-has-no-setter design exists to make it unrepresentable. Rejected outright.

**Combination D (the pure conversation — the monolithic reading of the current thesis).** Fails C4 as a *single channel*: the conversation cannot carry the frame-budgeted spatial load. Rejected **as a monolith**; survives whole as A's layer 2. This is the paradigm change the ADR registers — see §7.

## 6. The two-risk check (the method's final step)

**The direct-manipulation end — [13] Norman 2010, "Natural Interfaces Are Not Natural".** The risk: treating the base layer's directness as free/natural, so the mapping from physical gesture to typed intent becomes invisible, unlearnable, and undebuggable. The check against the repo: the mapping is *compiled and inspectable by design* — region affords and their forms are queryable (`px_query`, the forms scan), the wheel's compile form is the estimate-target form with the label defense holding the mapping literal ([ADR-0033](../decisions/proposed/ADR-0033-label-defense.md)). Directness is earned by a visible compiler, not assumed by metaphor. **Passes, conditionally**: the condition is that the compiled mapping always remains queryable — which is ADR-0032's own falsifiability posture.

**The delegation end — [40] Amershi 2019 + [41] Shneiderman 2020.** The risk: the initiative layer's moves becoming invisible, uncorrectable, or uncontrollable — the HAI failure class. The check: every delegated move must be an intent value (visible in the audit channel), reversible (undo) or contested (uptake), and priced (the ledger) — the human veto is protocol, not preference. The C7 release condition above is this check made permanent. **Passes, conditionally** — the condition is precisely what C7 turned into the standing licensing clause.

## 7. The default-diffs — what hands over to the ADR

The combination re-assigns two of the seven coordinate-system defaults ([ADR-0036](../decisions/validated/ADR-0036-paradigm-check-template.md)'s ledger):

- **P7 (through what channel does a human perceive change): re-assigned.** From *the conversation* (the single-channel reading the four passes left standing) to *the layered combination*: continuous direct-manipulation denotation as the base channel, the conversation as the coordination protocol above it, the record as the medium. The web excavation's "the conversation survives as protocol, not runtime" is thereby converted from a *finding* into a *default*; the impact survey's no-swap finding is confirmed rather than contradicted (nothing is replaced — the layers are re-titled).
- **P2 (who owns control flow): refined.** The kernel's turn cycle still owns propagation (unchanged); the initiative to *open* a turn becomes an explicitly priced design variable — mixed by default, gated by inferred uncertainty, debited in the ledger — replacing the implicit user-always-initiates default.

P1/P3/P4/P5/P6 are unchanged by this pass (log, word/typed abstraction, turns-as-epochs, gates + uptake-as-derived-state, mapping table + suites + counters). The ADR that carries these two diffs — the first default re-assignment under the ADR-0036 regime — is [ADR-0040](../decisions/proposed/ADR-0040-family-combination-paradigm-stance.md), landing in the same window as this record.

## 8. The continuation queue (what the combination arms next)

The brief's closing clause — the ADR-0036 paradigm-check queue and the T-W5 follow-up validation — is answered by mapping the standing queues onto the layers, so the next passes pick up instruments, not open questions:

| Standing queue item | Source | The layer it arms |
|---|---|---|
| T-W1 repair-order policy (self-repair before other-repair) | [web excavation](2026-12-06-paradigm-web-excavation.md) §7 | Protocol layer (C2/C6) |
| T-W2 breakdown taxonomy (impasse x validity claims) | web excavation §7 | Protocol layer (C5) |
| T-W3 session-typed uptake protocol | web excavation §7 | Protocol layer (C2) |
| T-W4 lens-law property tests (GetPut/PutGet) | web excavation §7 | The base/protocol boundary (C4/C5) |
| T-W5 **landed** as [ADR-0037](../decisions/proposed/ADR-0037-epoch-journal-tw5.md) | web excavation §7 | Substrate (the record's read economics) |
| T-W6 repair chunking | web excavation §7 | Protocol + corpus (C5) |
| T-W7 ADICO-parsed protocol page | web excavation §7 | Protocol layer (C2) |
| Impact-survey reallocation 3 (valid-time facts + differential maintenance) | [impact survey](2026-12-06-paradigm-impact-survey.md) §6.2 | Substrate — **the first reallocation already measured** (ADR-0037 is its first measured instance) |
| Impact-survey reallocation 4 (the blackboard agenda above the turn) | impact survey §6.2 | Initiative layer (C6) — the natural next reallocation the combination licenses |
| Reallocation 5 (the mapping table as metaobject layer) | impact survey §6.2 | Developer substrate (C8) |

**T-W5's follow-up validation** continues on three already-registered tracks: (a) the standing falsifier — measured probe/visit growth on the read path — re-fires the epoch suite on every future `cnv_value_at` change; (b) the named residuals in ADR-0037's Known issues (pre-horizon O(n_log) fallback, the uncounted `memmove`, the lockstep-closure load-bearing log overflow) are the library-grade compaction story's registered backlog; (c) ADR-0036's promotion wiring (`--paradigm-check` entering `docs.yml`) is where the epoch suite's standing enforcement lands. Nothing new is registered here for T-W5 — the point of this pass is that the combination *does not disturb* the substrate the epoch journals measure.

**The ADR-0036 paradigm-check queue** continues by construction: ADR-0040 is the first entry that re-assigns defaults rather than extending an instrument, so the ledger's first real diff lands with this pass; every subsequent paradigm-level ADR's P1–P7 answers accumulate against it (ADR-0036's own Positive consequence — the readable history of paradigm drift — starts having history).

The new citations (§1's ten new sources) land nowhere yet: the [theory-load registry](../concepts/background/theory-load-registry.md) is under the two-doors rule (research registers; an ADR or canonical doc adopts), and this pass adds no registry rows — the companion report's own reference apparatus carries them until an adopting doc needs a row.

## 9. What this document does NOT claim

- Not that the companion report's eight criteria are the *correct* selection instrument — this pass imports the synthesis at citation level, audited at the source level, and would inherit any error in the synthesis itself.
- Not that the combination *proves* anything about the corpus or the shipping track: layers 1, 2, and 4 describe what the repo already has, re-titled; layer 3 is a **license with a standing release condition (C7)**, not a shipped surface — no code, API, or suite moves in this pass.
- Not that ADR-0009's disposition or `abstraction-form.md`'s conditional thesis is closed — the family combination is orthogonal to both (it re-titles the channel layer; it does not adjudicate the enumerated-categories question).
- Not that the out-of-domain families (VR/AR, tangible, ambient) are *bad* — they fail this task domain's boundaries (single-user, 2D, zero-dep), which is a domain statement, not a verdict on the families.
- Not that the two-risk check replaces the repo's own gates — the check's conditions land as ADR-0040's refutation criteria, where they become falsifiable or they are decoration.

## 10. The verified reading list

Every entry was located or re-opened on 2026-12-06; the level is stated per entry.

- Maes, "Agents that Reduce Work and Information Overload," CACM 37(7), 30–40, 1994. [snippet — scholar and scienceopen records; the C1 basis]
- Nardi, *A Small Matter of Programming: Perspectives on End User Computing*, MIT Press, 1993. [landing — mitpress.mit.edu/9780262140539; the C1/C3 goal-expression and end-user-programming basis]
- Lueg, Banks, Michalek, Dimsey & Oswin, "Close Encounters of the Fifth Kind: Recognizing System-Initiated Engagement as Interaction Type," JASIST 70(6), 2019. [landing — asistdl.onlinelibrary.wiley.com/doi/abs/10.1002/asi.24136; the C6 fifth-type basis]
- Amershi, Weld, Vorvoreanu, Fourney, Nushi, et al., "Guidelines for Human-AI Interaction," CHI 2019. [landing — dl.acm.org/doi/10.1145/3290605.3300233; the C7 correction-channel basis; the camera-ready PDF at microsoft.com]
- Shneiderman, "Human-Centered Artificial Intelligence: Reliable, Safe & Trustworthy," IJHCI 36(6), 495–504, 2020. [landing — tandfonline + arXiv:2002.04087; the C7 trust basis]
- van Dam, "Post-WIMP User Interfaces," CACM 40(2), 63–67, 1997. [landing — dl.acm.org/doi/10.1145/253671.253708; the C8 combination basis]
- Norman, "Natural Interfaces Are Not Natural," interactions 17(3), 6–10, 2010. [snippet — multiple citing sources; the two-risk check's DM-end basis]
- Horvitz, "Principles of Mixed-Initiative User Interfaces," CHI 1999. [fetched-prior — full text opened by the web excavation's W3; the C6 allocation principle]
- Clark, *Using Language*, CUP, 1996. [fetched-prior — W1; the C5 grounding basis]
- Shneiderman & Maes, "Direct Manipulation vs. Interface Agents," interactions 4(6), 1997. [fetched-prior — W3; Combination C's rejection basis]
- Companion-verified (cited at the level the companion report's own literature audit carries them, no independent claim leans on them): Shneiderman 1983 [23]; Hutchins, Hollan & Norman 1985 [4]; Myers 1998 [10]; Grudin 1994 [45]; Norman 1986 [3]; Card, Moran & Newell 1983 [2]; the companion report itself: *A systematic survey of UI paradigms* (2026-12-06), ch. 2 (D1–D5), ch. 14 (the 12-family matrix), ch. 15 (C1–C8 + the closing method, quoted verbatim in §1).
