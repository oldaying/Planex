# The Paradigm Archaeology Review — can a buried paradigm replace the current one?

> **Status**: Research record, frozen at its date (2026-12-05). Filed per the research charter: investigative, dated, frozen. The decision it informs is [ADR-0035](../decisions/accepted/ADR-0035-conversation-kernel-spike.md); the instrument it registers is `conv/`.
>
> **The question (the commissioning brief)**: step OUTSIDE Planex's current abstraction paradigm; excavate buried ideas from the long river of UI design thought; examine whether switching to a different paradigm could replace the current one — with the explicit standard: **if every candidate is a replacement-in-kind (drop-in replacement) rather than a surpassing (), that finding itself demonstrates the current paradigm is not the uniquely most-suitable one — and the honest move is then to construct, from first principles, the paradigm the enumeration method cannot reach.**
>
> **What this document is NOT**: not a manifesto, not a decision to migrate. It is an audit of the paradigm-selection METHOD, a verified reading list, an evaluation matrix, and a construction with its own falsifiers.

---

## 1. The judgment standard (what "replace" must mean)

A candidate paradigm **replaces** the current one only if it does all three:

| # | Criterion | Name |
|---|-----------|------|
| R1 | Generates the current abstraction set as theorems or degenerate cases — the current set survives, but as derived structure, not as survey output | subsumption, not substitution |
| R2 | Absorbs what the current paradigm defers — the four D-list essence candidates, the L16 residuals, or another standing deferral | the deferral test |
| R3 | Adds at least one falsifiable capability the current set structurally lacks — demonstrable in an instrument, not asserted in prose | the new-theorem test |

A candidate that matches the current paradigm's expressiveness under a different vocabulary is a **replacement-in-kind (drop-in replacement)** — parity, not progress. A candidate that wins only a subset is a layer lens. A candidate that wins everything and loses the falsifiability machinery is a downgrade the repo's own gates would reject. This standard is the repo's own: it is ADR-0011's admission bar (arguable, transferable, tradition-grounded) applied to paradigms instead of abstractions.

**The current paradigm, stated precisely** (so the matrix has something to score against): the repo runs two tracks —

- **The shipping track**: seven essence-enumerated typed-value abstractions (Estimate / Closure / Perception / Relation / `px_loop` / intent compilation / `px_interaction`) + a denotation pipeline + the falsifiability machinery (leak budgets, compression metric, 68-pattern corpus, 16 gates, ADR discipline).
- **The derivation track**: the intent-flow core (`slice/ifl` -> `v5/if5`): append-only log as the only history structure, every state a fold over a causal cut, tiered semilattice joins, an attention ledger with INITIATIVE/SURPRISE debits, PROV on every record — determinism by construction, one tick per record.

---

## 2. What the repo already excavated (the honest inventory)

The paradigm question is not virgin territory here. The repo has already surveyed: the Path C lineage (Sketchpad -> FLEX -> Garnet -> Genera -> FRP -> Subtext -> Lively Kernel -> Eve -> Xilem, with Eve's and Subtext's failure autopsies); the 6-tradition essence survey (v2), extended by v3's three missed traditions (Peirce's semiotics, Bateson/Maturana's second-order cybernetics, Searle's level-3 perlocution); the four-schools position; the theory-load registry (16 load-bearing, 3 suggested, 4 background); and v4-clean's own methodological confession — *the ">=3 traditions converge" threshold, applied to this sample, effectively means ">=3 Western-Anglophone traditions converge"*, and a different sample changes the convergence set.

That confession is the review's opening. The enumeration method has produced: 5 categories (v2) -> 9 (v3) -> 10 (v4-clean), growth bounded only by survey effort, with the deferral list growing in step (D1-D4 + Medium-ness). Enumeration is paradigm-neutral bookkeeping: it can never answer "why this SET," only "what this sample converged on." The review therefore does not excavate for MORE CATEGORIES. It excavates for a GENERATIVE PRINCIPLE — something that produces the set, absorbs the deferrals, and predicts structure the enumeration cannot.

**A live specimen of the method's closure (found mid-review, 2026-12-05):** the essence-admission gate itself (`scripts/check_essence_admission.sh`) enforces criterion 1 (tradition citation) against a hard-coded figurehead list drawn from the 6-tradition bibliography. The citation surface is CLOSED: a newly excavated lineage (Pask, Powers, Berry, Cooper) cannot be cited into existence — an ADR mentioning only them fails the gate, and must instead cite the already-registered ancestors. This is the enumeration method fossilized in a script, and it is why the ADR-0035 landing cites the registered line (Ashby/Bateson/Maturana -> Pask; Winograd/Flores/Searle) rather than only the excavated names. Recorded as a specimen, not fixed here: widening the citation surface is its own decision (it would change what the gate falsifies).

---

## 3. The buried lineages (verified absent from the registry)

Each verified missing on 2026-12-05: no `Pask`, no `Powers`, no `Esterel`/`Lustre`, no `FrTime`, no `Tanimoto`, no `Laurel`, no `Beaudouin`, no `layered protocol`, no incremental-computation line (`Acar`/`Adapton`/`à la carte`) anywhere in the theory-load registry or canonical docs — the only matches are v4-clean's own absent-traditions list (post-WIMP: Beaudouin-Lafon) and historical derivation docs that name Bateson/Maturana without their conversation-theoretic successor.

### L1. Pask's conversation theory — the un-cited common ancestor of three registered theories

The registry holds Ashby (requisite variety), de Souza (metacommunication), Winograd/Flores (conversation for action) as load-bearing. All three descend from one body of work the registry never names: **Gordon Pask's Conversation Theory** (Pask, *Conversation Theory: Applications in Education and Epistemology*, Elsevier, 1976). Pask's claims that matter here:

1. Understanding is not information transfer; it is **agreement over entailments, achieved and verified by teach-back** — one participant demonstrates the entailment the other claimed. (This is de Souza's metacommunication made bidirectional: the designer's one-shot message becomes a two-party protocol.)
2. Conversation participants build a **shared external language** ("public language") from private ones; the conversation's work IS the construction of that lexicon. (This is Winograd/Flores' conversation for action generalized beyond speech acts.)
3. Stable conversation requires both parties to be able to **teach** — control must flow both ways. (This is Ashby's requisite variety applied to the dialogue itself.)

Why buried: Pask wrote for cybernetics and education journals; HCI inherited his descendants (Ashby via EID; de Souza's semiotic engineering; Winograd/Flores' speech acts) and lost the ancestor. The 2024 enacting-cybernetics retrospective documents the research-to-practice gap directly.

The Planex landing point: the uptake protocol's teach-back (ADR-0035's T3) is Pask's verification rule as an API; the surprise ledger is Paskian conversation economics — which `v5`'s attention ledger (INITIATIVE/SURPRISE debits) already anticipates at instrument scale without the citation.

### L2. Powers' perceptual control theory + the layered-protocol interface line

**W. T. Powers, *Behavior: The Control of Perception* (Benchmark, 1973)**: behavior is the control of perception — organisms are hierarchical negative-feedback controllers that act on the world to keep perceived variables near reference values, not stimulus-response machines. The HCI application line exists and is exactly on-point:

- **M. M. Taylor, "Layered protocols for computer-human dialogue. I: Principles," *IJMMS* 28(3), 1988**: human-computer dialogue as a stack of layered protocols (the OSI move applied to interface), each layer negotiating meaning with its peer.
- **P. S. E. Farrell & P. J. Hollands, "Perceptual control and layered protocols in interface design," *IJHCS* 50(2), 1999**: PCT + layered protocols as an interface design method — the user modeled as a hierarchy of control loops, the interface as the plant.

Why buried: PCT stayed outside mainstream cognitive science (behaviorist/associationist hegemony); the layered-protocol line stayed in defense/aerospace human factors (its application domain).

The Planex landing point: two. First, the repo's open philosophical bet — the continuous-intent speculation frames intent-as-continuous (Card/Moran/Newell, motor-planning research) versus intent-as-discrete (Searle, Winograd/Flores) as a zero-sum wager Planex "cannot resolve" — is resolved BY THE LAYERING in the PCT/protocol line: control is continuous at inner layers, utterances are discrete typed acts at the outer protocol layer. The dispute is an artifact of sampling one layer. Second, the `px_loop` budget machinery (reference, error, deadline) is a control-loop vocabulary the repo uses without the theory that makes predictions with it.

### L3. The synchronous languages — the instant, causality, coherence as theorems

**Berry & Gonthier, "The ESTEREL synchronous programming language: design, semantics, implementation," *SCP* 19(2), 1992; Halbwachs, Caspi, Raymond & Pilaud, "The synchronous data flow programming language LUSTRE," *Proc. IEEE* 79(9), 1991.** The synchronous hypothesis: a reactive system reacts to input events in logically instantaneous instants — signals broadcast within an instant, computation ordered by causality, outputs consistent per instant, determinism by construction. The synchronous line's contribution is not syntax; it is the INSTANT as an algebra: simultaneity, coherent broadcast, causality analysis as a compile-time check.

Why buried in UI: the synchronous languages conquered safety-critical embedded control (SCADE, Esterel -> Airbus) and hardware (Lustre -> Ester). UI inherited their vocabulary ("reactive") via FRP without their central theorem machinery.

The Planex landing point: both engines lack the instant. The shipping engine pushes per write (see §5, row C); the derivation engine ticks per record. Neither has "these N writes are ONE visible move." The turn in ADR-0035 is the synchronous instant at conversation scale.

### L4. FrTime and the incremental-computation line — the engineering theory of reactivity in a host language

**G. H. Cooper & S. Krishnamurthi, "Embedding dynamic dataflow in a call-by-value language," *PLDI 2004** (FrTime): the recipe for embedding a reactive dataflow graph in an imperative host — exactly Planex's problem (FRP-in-C). The quote that matters (from the paper's glitch discussion): *"To prevent glitches, the engine needs to adjust height assignments to reflect the new graph topology before performing any more updates"* — the topological-leveling algorithm ADR-0035's T2 miniaturizes. Behind it, the correctness-and-complexity theory: **Acar, Blelloch & Harper, "Adaptive functional programming," *POPL 2002** (self-adjusting computation, change propagation with complexity bounds); **Hammer, Acar, Rajagopalan & Ghahramani, "Adapton: composable, demand-driven incremental computation," *PLDI 2014** (demanded computation graphs); **Mokhov, Mitchell & Peyton Jones, "Build systems à la carte," *ICFP 2018** (the rebuild/scheduling taxonomy — verifying vs reconstructing, topological vs suspending).

Why buried: this line lives in the PL/compilers literature; UI frameworks re-derive fragments of it per generation (React's reconciler, Solid's graph, v5's fold) without the citations or the theorems.

The Planex landing point: the repo's two engines each hold HALF this theory — shipping has the push half (notify on set, derived recompute via subscriptions), v5 has the pull half (query-at-address, fold). Neither holds the coherence half (no torn states) with the complexity bound. The line is load-bearing the day an engine change proposes to touch propagation semantics.

### L5. The records/views line beyond Eve — and what the derivation track already re-derived

The repo knows Eve through its autopsy (failure modes 1 and 6). It does not know the LINE Eve descends from, or that its own derivation track has independently re-derived the line's core: **NewtonScript's soups** (Walter Smith's prototype-based store for the Apple Newton, 1994 — the app as queries over shared record soups); **HyperCard** (1987 — UI as a database of cards with scripts); **Forms/3** (Burnett et al., *JFP* 2001 — the spreadsheet paradigm's boundaries pushed to full first-order declarative evaluation); **Eve itself** ("a general purpose relational programming language, a temporal database, and an end user environment" — insert-only tables + views, per its own two-year retrospective). An append-only log whose every state is a fold over a causal cut (the intent-flow core) IS Eve's temporal database at instrument scale, with the ecosystem bet (the thing that killed Eve, failure mode 1) removed by the library form. This is not an accusation; it is the strongest possible validation of the derivation track's direction — arrived at independently, and now with its lineage known.

### L6. The performance/liveness line — Laurel, Engelbart, Tanimoto

**Brenda Laurel, *Computers as Theatre* (Addison-Wesley, 1991)**: interface as dramatic action — first-person engagement, the user as agent, design as the structuring of action toward catharsis; the v4 trio (Interpretant / Perlocution / Breakdown) is Laurel's enactment vocabulary in Peirce/Searle clothing, and Laurel's line explains the uptake half the shipping set under-models. **Engelbart, *Augmenting Human Intellect: A Conceptual Framework* (SRI, 1962)**: the augmentation-not-automation stance, and the co-evolution of artifact-language-tool systems — already implicitly cited in ui-essence-layers' Layer 6, but the 1962 framework (not just the 1968 demo) is the founding text for "UI as semantic interface between intent space and state space." **S. Tanimoto, "A perspective on the evolution of live programming" (*LIVE 2013*, extending the 1990 liveness levels)**: the four-level liveness scale (L1: no response to edits; L4: responding to edits while running). The measurements program's E-series engineering leg measures residency — time from intent to visible effect. Tanimoto's levels are the missing theoretical scale for exactly that measurement: "residency" is liveness with a stopwatch.

### L7. Instrumental interaction (registered here as a lens, not a lineage)

Beaudouin-Lafon, "Instrumental interaction: an interaction model for designing post-WIMP user interfaces," *CHI 2000* (v4-clean already names the tradition as absent): reification, polymorphism, reuse; interaction = user -> instrument -> domain object. The repo's affordance compilation + hint rendering is instrument-shaped (the AFFORDS edge reifies the act; the hint renders the instrument). It changes no conclusion below; it names the interaction layer's design lens.

---

## 4. The evaluation matrix

| Candidate paradigm | What it would replace with | R1: generates the current set? | R2: absorbs deferrals? | R3: new theorem? | Verdict |
|---|---|---|---|---|---|
| Records/views (soups -> Eve -> Forms/3) | Everything as records + queries; views as materializations | The mechanism half only; the speech-act/affordance half survives as record kinds | D3 (affordance-as-relation) partially | The repo already built the half that wins (the intent-flow track) | **Absorbed** — not a swap; the derivation track re-derived it independently, minus Eve's ecosystem bet |
| Immediate mode (Path B) | Per-frame recompute, no retained state | As a degenerate case (incremental computation with cache size 0) | None | None (loses audit/replay/a11y structure) | **Already adjudicated** (path-C-lineage; ADR-0009's Path B prototype) |
| Solver constraints (Sketchpad/ThingLab full Cassowary line) | Multi-way constraint satisfaction | Replaces the no-solver line entirely | None | The solved-layout theorem — at the cost of the lightweight library bet | **Already adjudicated** (the deliberate Path C lightweight choice) |
| Synchronous machine (Esterel/Lustre) | Everything as signals on logical instants | The TIME half: Estimate/loop/interaction as instant machinery; the semiotic half untouched | D4 (breakdown) no; the coherence hazards yes | **YES: the turn** — instant coherence as a theorem, not a `px_loop_pause` discipline | **Engine-level completion** — not a paradigm swap; supplies the missing joint to BOTH tracks (ADR-0035 T1/T2) |
| PCT / layered protocols (Powers, Taylor, Farrell & Hollands) | The whole stack as nested control loops with verbal protocol at the top | Yes — and it RESOLVES the continuous-intent wager by layering (control continuous, utterance discrete) | D1 (embodiment) partially — the plant side is exactly what PCT models; D2 (situatedness) via reference signals being internal | Not by itself — it is a justification-level re-derivation | **Re-derivation-grade principle** for the outer frame; no new mechanism by itself |
| Pask conversation theory | UI as bilateral construction of a shared language, verified by teach-back | Yes — the strongest R1 in the field: the seven as the conversation's MEDIUM, the intent-flow as its RECORD | **D1-D4 all get readings** (embodiment as the plant; situatedness as uptake-against-current-claim; affordance-as-relation as the OFFERED word; breakdown as CONTESTED) | **YES: the uptake/repair protocol** — repair as a first-class move (ADR-0035 T3), plus the teach-back gate as a verifiable-understanding mechanism | **The generative principle** — subsumption, not substitution |
| Instruments (Beaudouin-Lafon 2000) | Interaction = user->instrument->object | The interaction layer only | None new | None new (affordance compilation already reifies) | Layer lens; absorbed into the affordance line's design vocabulary |

**The matrix's verdict**: no buried paradigm replaces the current one by substitution — every mechanism-level candidate is parity-or-absorbed (R1 partial, R3 empty), exactly the outcome the commissioning brief predicted would demonstrate the current paradigm is not uniquely suitable. But the verdict does not stop at parity, because two candidates are NOT mechanism-level: the synchronous instant and the Paskian conversation do not compete with the seven abstractions — **they generate them**, absorb the deferrals the enumeration method cannot close, and add theorems (the turn, the repair move) that both engines structurally lack. By the review's own standard that is the surpassing case — and it is a principle, not a swap.

---

## 5. The two engine findings (the concrete gap the theorems close)

- **The shipping engine tears aggregates.** `px_estimate_set` notifies and auto-invokes perceptions immediately per call (the v0.5 Phase 2 design). Two sets in sequence = two channel firings, the first carrying the intermediate state — an aggregate channel (a total's a11y announcement, a status line) reads a half-applied world. `px_loop_pause`/`resume` is the manual batch-updates discipline. A diamond A,B -> C recomputes C once per source change (the multi-source glitch; the derived-estimate machinery's subscription protocol, cycle flags, and propagation-depth accounting exist to manage exactly this push shape).
- **The derivation engine cannot say "one move."** The `if5`/`ifl` fold can never tear a read — but the clock is one tick per submitted record. "These N writes are one user action, one visible state" is not expressible; every record is its own instant.

Both engines hold the coherence discipline as convention (pause/resume; per-query folds). Neither holds it as a theorem. That is the specific, demonstrated gap the conversation kernel's turn closes — with the degenerate case kept and tested (eager policy = the shipping engine's shape, asserted to tear), so the claim is honest about what it removes and the theorem can never silently become vacuous.

---

## 6. The first-principles derivation (what enumeration cannot reach)

Start from the minimum: a UI is a system that transduces between a human's goals and machine state, under interactive latency, with the human always in the loop of judgment. The five invariants any substrate must hold:

1. **Addressability** — inputs must reach things, not pixels (why Planex's affordance compilation exists).
2. **Coherence** — outputs must correspond to a complete input prefix, never a half-applied world (why batching exists as a discipline).
3. **Incrementalism** — recomputation must be sublinear in scene size (why derived estimates exist).
4. **Negotiability of meaning** — what an interface element means is established between the parties, breaks, and gets repaired (why affordance hints, undo, and breakdown detection exist as features).
5. **Recoverability** — the interaction's history must be reconstructable (why replay/undo/PROV exist).

Now the move the enumeration method cannot make: **treat the UI as a LAYERED CONVERSATION** (Pask x Taylor/Powers x synchronous instants):

- **The inner loop** is a synchronous control conversation: logically instantaneous turns (the instant), in which the human's side acts through layered controllers (Powers' hierarchy: continuous control at inner layers) whose top layer emits DISCRETE TYPED UTTERANCES (speech acts — Searle/Winograd-Flores hold at the protocol layer; Card/Moran/Newell's process view holds at the control layers — the wager dissolves).
- **The outer loop** is the language-negotiation conversation: the system offers meanings (affordances as OFFERS), the user demonstrates uptake (teach-back — understanding is demonstrated, never asserted), mismatches enter CONTESTED (breakdown as a protocol position), and repair is a move (re-offer). The conversation's ledger (surprise, repairs) is its economics.

From this one structure the current sets DERIVE rather than enumerate:

| Current element | Derived role |
|---|---|
| Estimate | the shared reference (a word of the common ground) |
| Relation | the dependency structure declared at word creation |
| Closure | the utterance -> uptake pair (one move) |
| Perception | the observer channels (fired once per turn, on change) |
| `px_loop` | the turn cycle |
| intent compilation | uptake decoding (demonstrated vs claimed — the deixis) |
| `px_interaction` | an OFFERED state held across turns (a negotiation IS a process) |
| Interpretant (v4) | the demonstrated uptake (meaning externalized by teach-back) |
| Perlocution (v4) | the surprise debit |
| Breakdown (v4) | the CONTESTED position (no setter — derived) |
| Actor (v4 struct) | the two protocol parties |
| The intent-flow core | the conversation's written record (append-only, foldable, PROV) |
| D1-D4 deferrals | the plant side (embodiment — still out of scope, now NAMED); uptake-against-current-claim (situatedness); the OFFERED word (affordance-as-relation); CONTESTED (breakdown) |

The full mapping table with the API-level correspondence is in `conv/include/planex/cnv.h`.

**What the derivation buys that enumeration cannot**: the set has a SIZE and a SHAPE (the protocol's medium), the deferrals become derived or honestly-out-of-scope instead of indefinitely deferred, the continuous-intent wager dissolves by layering, and two theorems (instant coherence, repair-as-move) become expressible and falsifiable. **What it does not buy**: embodiment stays out (Layers 1-3 semantics only); the mapping is a claim until something re-expresses over it (ADR-0035's promotion criterion b) — a mapping is a derivation only when it pays in measured economy, and until then it is a hypothesis wearing the repo's own falsifiability rules.

---

## 7. The construction (ADR-0035 + the instrument)

Per the brief's final clause — dare to construct, from first principles — the review lands its own instrument, registered by [ADR-0035](../decisions/accepted/ADR-0035-conversation-kernel-spike.md) before advocacy begins (the ADR-0025 precedent):

- `conv/` — the conversation kernel (`cnv_` namespace): zero-dependency C17, integer-only, fixed arenas, no allocation, no shipping linkage, not in root CI (the v4/v5/slice status).
- **T1 instant coherence** — `test_cnv_instant` a1-f2 (13/13): two writes one turn -> one fire, the aggregate channel reads the final pair; the half-applied pair is unrepresentable.
- **T2 glitch-free propagation** — b1/c1/d1: diamonds derive exactly once, chains fire in level order, memoization is change-driven.
- **T3 repair as a protocol move** — `test_cnv_protocol` (11/11): teach-back gates agreement; mismatch -> CONTESTED (derived, no setter); repair re-offers; the surprise ledger accumulates.
- **The degenerate case held open** — e1/e2: the eager policy (the shipping engine's shape) tears and double-derives, ON PURPOSE, in the same suite that proves the turn removes both. If eager ever stops tearing, the theorem is vacuous and the suite says so by failing.

---

## 8. What this review does NOT claim

- Not that the seven abstractions are wrong — the matrix's R1 column says the opposite: the strongest candidates CONFIRM the set as the conversation's medium.
- Not that a migration should start — the promotion criteria (ADR-0035 Decision 6) are falsifiable and unmet; the spike is quarantined exactly like v4/v5/slice.
- Not that the mapping table is a result — it is the review's most falsifiable claim, with its own promotion path (re-express a corpus pattern class over it with measured economy).
- Not that the excavated lineages are all load-bearing — they are registered at suggested level with named triggers; the registry's own demotion rule applies to every one of them.

---

## 9. The verified reading list

Every entry below was located and opened (search-snippet or full text) on 2026-12-05. * marks the seven lineages the theory-load registry was missing.

**The un-cited ancestor**
- Pask, G. *Conversation Theory: Applications in Education and Epistemology*. Elsevier, 1976. (Indexed scan maintained by Paul Pangaro: https://www.pangaro.com/pask/Pask_Conversation_Theory_(indexed).pdf)
- Gordon Pask (overview): https://en.wikipedia.org/wiki/Gordon_Pask
- Tilak, S. "Gordon Pask's Conversation Theory and Interaction of Actors Theory: Research to Practice." *enacting-cybernetics* 11, 2024. https://enacting-cybernetics.org/articles/10.58695/ec.11
- Pask's conversation theory (teach-back, entailment): https://web.cortland.edu/andersmd/learning/pask.htm

**Perceptual control + layered protocols**
- Powers, W. T. *Behavior: The Control of Perception*. Benchmark Publications, 1973. (IAPCT book page: https://www.iapct.org/publications/books/behavior-the-control-of-perception)
- Taylor, M. M. "Layered protocols for computer-human dialogue. I: Principles." *International Journal of Man-Machine Studies* 28(3), 1988. https://www.sciencedirect.com/science/article/pii/S0020737388800361
- Farrell, P. S. E. & Hollands, P. J. "Perceptual control and layered protocols in interface design." *International Journal of Human-Computer Studies* 50(2), 1999. https://www.sciencedirect.com/science/article/pii/S1071581998902592
- Layered Protocol theory tutorial (IAPCT): https://www.iapct.org/wp-content/uploads/2023/08/Paris-Tutorial.pdf

**Synchronous languages**
- Berry, G. & Gonthier, G. "The ESTEREL synchronous programming language: design, semantics, implementation." *Science of Computer Programming* 19(2), 1992. https://inria.hal.science/inria-00075711/PDF/RR-0842.pdf
- Halbwachs, N., Caspi, P., Raymond, P. & Pilaud, D. "The synchronous data flow programming language LUSTRE." *Proceedings of the IEEE* 79(9), 1991. https://ieeexplore.ieee.org/document/97300 (author page: http://www-verimag.imag.fr/~halbwach/lustre-ieee.html)
- Causality in Esterel (the instant/causality analysis): https://arxiv.org/html/1002.2868v1

**Reactivity in a host language + incremental computation**
- Cooper, G. H. & Krishnamurthi, S. "Embedding dynamic dataflow in a call-by-value language." *PLDI 2004* (FrTime). https://cs.brown.edu/people/sk/Publications/Papers/Published/ck-frtime/paper.pdf
- Acar, U. A., Blelloch, G. E. & Harper, R. "Adaptive functional programming." *POPL 2002*. https://www.cs.cmu.edu/~guyb/papers/popl02.pdf (thesis: https://www.cs.cmu.edu/~rwh/students/acar.pdf)
- Hammer, M. A., Acar, U. A., Rajagopalan, M. & Ghahramani, A. "Adapton: composable, demand-driven incremental computation." *PLDI 2014*.
- Mokhov, A., Mitchell, N. & Peyton Jones, S. "Build systems à la carte." *ICFP 2018*. https://www.microsoft.com/en-us/research/wp-content/uploads/2018/03/build-systems-a-la-carte.pdf (JFP extended: https://simon.peytonjones.org/assets/pdfs/build-systems-jfp.pdf)

**The records/views line (beyond the Eve autopsy)**
- NewtonScript (soups; prototype-based store for the Apple Newton): https://newtonscript.org and https://en.wikipedia.org/wiki/NewtonScript
- Burnett, M., et al. "Forms/3: A first-order visual language to explore the boundaries of the spreadsheet paradigm." *Journal of Functional Programming* 11(2), 2001. https://www.cambridge.org/core/journals/journal-of-functional-programming/article/forms3-a-firstorder-visual-language-to-explore-the-boundaries-of-the-spreadsheet-paradigm/66F1ACF22742EA28DD52608A5122E70F (project: https://web.engr.oregonstate.edu/~burnett/Forms3/forms3.html)
- Granger, C. "Two years of Eve." 2016. https://chris-granger.com/2016/07/21/two-years-of-eve (the insert-only-tables + views semantics: http://lambda-the-ultimate.org/node/5156)

**The performance/liveness line**
- Laurel, B. *Computers as Theatre*. Addison-Wesley, 1991. https://www.cs.cmu.edu/~social/reading/Laurel-ComputersAsTheatre.pdf
- Engelbart, D. *Augmenting Human Intellect: A Conceptual Framework*. SRI Summary Report AFOSR-3223, 1962. https://www.dougengelbart.org/pubs/augment-3906.html (scanned: https://dougengelbart.org/pubs/papers/scanned-original/1962-augment-3906-Augmenting-Human-Intellect-a-Conceptual-Framework.pdf)
- Tanimoto, S. L. "A perspective on the evolution of live programming." *LIVE 2013*. https://projectsweb.cs.washington.edu/ole/Liveness2013.pdf (level 4 liveness background: https://www.computer.org/csdl/proceedings-article/vl/1998/87120126/12OmNxvwoLO)

**Interaction model (lens)**
- Beaudouin-Lafon, M. "Instrumental interaction: an interaction model for designing post-WIMP user interfaces." *CHI 2000*. https://perso.lisn.upsaclay.fr/mbl/biblio.html (successor position: "Rethinking Interaction: From Instrumental Interaction to Human-Computer Partnerships," CHI EA 2018: https://dblp1.uni-trier.de/rec/conf/chi/Beaudouin-Lafon18.html)
- Badros, G. J. & Borning, A. "The Cassowary linear arithmetic constraint solving algorithm: interface and implementation." *TOCHI* 8(4), 2001. https://constraints.cs.washington.edu/solvers/cassowary-tochi.pdf (the solver branch the no-solver line rejected)

**The systems-programming counterpoint (the 20-KLOC expressiveness discipline)**
- Kay, A., et al. *STEPS Toward the Reinvention of Programming* progress reports, VPRI, 2007-2012. https://tinlizzie.org/IA/index.php/Papers_from_Viewpoints_Research_Institute (2007: https://worrydream.com/refs/Kay_2007_-_STEPS_2007_Progress_Report.pdf)

---

## 10. See also

- [ADR-0035](../decisions/accepted/ADR-0035-conversation-kernel-spike.md) — the decision this review informs (the instrument, the theorems, the promotion criteria)
- `conv/include/planex/cnv.h` — the mapping table and the API
- [path-C-lineage.md](../concepts/background/path-C-lineage.md) — the failure-mode record this review builds on
- [theory-load-registry.md](../concepts/background/theory-load-registry.md) — where the excavated lineages land (suggested level, named triggers)
- [continuous-intent-speculation.md](../concepts/speculation/continuous-intent-speculation.md) — the wager §6 claims the layering dissolves
- [essence-derivation-v4-clean.md](../concepts/history/essence-derivation-v4-clean.md) — the enumeration method's own confession (§2)
- [ADR-0009](../decisions/accepted/ADR-0009-essence-rederivation-v3.md) — the disposition this review offers a principle for
