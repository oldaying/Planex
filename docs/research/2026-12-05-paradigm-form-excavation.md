# The paradigm-form excavation — beyond abstraction-as-form, which form should the paradigm take?

> **Status**: Research record, frozen at its date (2026-12-05). Filed per the research charter: investigative, dated, frozen. The decision it informs is a FUTURE form-level ADR (deliberately not numbered here — this document registers no decision); the open dispositions it would touch are [ADR-0009](../decisions/accepted/ADR-0009-essence-rederivation-v3.md)'s and the conditional thesis of [`abstraction-form.md`](../concepts/history/abstraction-form.md) itself. The questions it takes up are the ones the [2026-12-05 paradigm archaeology review](2026-12-05-paradigm-archaeology-review.md) left one level down.
>
> **The question (the commissioning brief)**: the abstraction paradigm is claimed not to be the most suitable paradigm FORM for Planex, and the mainstream UI libraries' engineering paradigms are claimed unsuitable as well. Excavate broadly — books, papers, communities, blogs, traditions far outside UI-land — for candidate FORMS, explicitly including non-mainstream, niche, and mutually contradictory ideas, each taken for its unique inspiration; evaluate them against the repo's own judgment standard; and recommend, with reasons.
>
[> **What this document is NOT**: not a manifesto, not a migration decision, not a rewrite proposal. The seven shipping abstractions stand; what this document examines is the FORM of the paradigm](../reference/glossary.md#paradigm) that carries them. It lands falsifiable next steps, not code.

---

## 1. The question, stated at the form level

[The archaeology review excavated paradigm **content** — what a UI *is* — and concluded by subsumption: the conversation generates the seven, which survive as its medium. That answer left the **form** untouched. A paradigm](../reference/glossary.md#paradigm)[ whose identity is *"a finite, enumerated, orthogonal, tradition-gated set of essence-justified typed values"* — the [abstraction form](../concepts/history/abstraction-form.md), carried by Estimate](../reference/glossary.md#estimate)[, Closure](../reference/glossary.md#closure)[, Perception](../reference/glossary.md#perception)[, Relation](../reference/glossary.md#relation), `px_loop`, intent compilation, and `px_interaction` — is itself a design decision with alternatives, and the repo's own record already carries that form's symptom list. None of it is secret:

1. **The enumeration confession.** 5 categories (v2) → 9 (v3) → 10 (v4-clean), growth bounded only by survey effort; the method "can never answer 'why this SET,' only 'what this sample converged on'" (the archaeology review §2, on v4-clean's own methodological caveat).
2. **The ontological downgrade.** ADR-0010: v4 satisfies 0 of 10 constitutive demands of first-principles derivation; Prerequisite 1 (ontological stability) holds only "to the extent tradition is a substitute for proof."
3. **The unengaged Wittgenstein.** v4-clean Part VII.6 registers family resemblance as the strongest anti-essentialist critique and states plainly that the derivation does not engage it: "It is not a Wittgenstein-compatible derivation."
4. **The admission-gate fossil.** The citation surface is closed — a hard-coded figurehead list in `scripts/check_essence_admission.sh`; "the enumeration method fossilized in a script" (the archaeology review §2's live specimen).
5. **The D-list.** Candidates that "do not fit the enumeration game, so they are deferred indefinitely" (D1–D4, plus the L16 residuals).

A form that can only produce these as *symptoms*, not close them, is not the most suitable form — that is the commissioning premise, and the record above is the repo's own evidence for it. The search therefore does not look for more essence categories (the archaeology review's discipline); it looks for FORMS — different answers to "what IS a paradigm, such that a UI library could be one?"

**The form-level judgment standard** (the archaeology review's R1–R3, lifted one level):

| # | Criterion | Name |
|---|-----------|------|
| F1 | Generates the current form's machinery — the three prerequisites, the fallback table, the gates — as derived structure | form subsumption, not substitution |
| F2 | Absorbs the form-level deferrals: the enumeration confession, the growth law, the closed citation surface, the D-list's ill fit | the form deferral test |
| F3 | Adds at least one falsifiable capability the current form structurally lacks | the form theorem test |

---

## 2. The adjudicated ground (so the search goes outside)

The commissioning premise's second half — mainstream UI libraries' engineering paradigms are unsuitable — is not in dispute here, because the repo already adjudicated it twice. The 2025-08-28 comparative study verified that every alternative form then on the field (DSL, component library, pattern language, data-driven config, ECS, FRP, Kay-OOP, tagless final) sacrifices at least one of the four standing constraints: (a) intent-as-value (serializable, replayable), (b) multi-channel denotation (pixels / a11y / audit log from one value), (c) semantic audit across five axes, (d) maintainer cognitive bandwidth. The archaeology review's matrix then adjudicated the mechanism-level survivors (records/views: absorbed by the derivation track; immediate mode and solver constraints: adjudicated by the Path C lineage).

Every current mainstream engineering paradigm maps onto one of those already-judged forms: the retained widget tree + signals/slots (Qt/GTK-era) is the component-library form with encapsulation inheritance; the virtual-DOM component + hooks re-render (React-era) is the component form plus data-driven config plus reactivity without the incremental-computation theory; MVU (Elm) is the DSL + FRP combination; signals-graph reactivity (Solid/Vue/Svelte) is the FRP line the archaeology review already assigned to the Cooper/FrTime/Adapton theory the two engines hold halves of; ECS is the surveyed ECS form; immediate mode was adjudicated as Path B. Nothing in the mainstream set answers the four constraints better than the current form does — and none of them even asks the form question. The interesting half of the premise is the first one, and everything below goes outside UI-land to answer it.

---

## 3. The excavated candidate forms

*Verification note: every external source below was located and opened (search-snippet or full text) on 2026-12-05. Registry-absence claims were checked against the theory-load registry the same day: Kuhn is registered (for paradigm *stacking*, the HCI sense) and Alexander is registered (for Relation's data structure) — but neither's FORM argument is registered; Naur, Kowalski, Iverson, Plan 9, Armstrong/OTP, Brand, Polanyi, Pacioli, Simon, Knuth, diSessa, Girba, and Lehman are absent entirely.*

### C1. The disciplinary matrix, corpus-first (Kuhn × Polanyi)

**The sources.** Kuhn, *The Structure of Scientific Revolutions* (1962; 2nd ed. 1970), chapter V, "The Priority of Paradigms"; and Kuhn, "Second Thoughts on Paradigms" (1977, in *The Essential Tension*), where the term is re-cut into the **disciplinary matrix** — "symbolic generalizations, models, and exemplars" — with the exemplars doing the load-bearing: a community agrees on its exemplars (the standard problem-solutions it learns from and extends) *before* and *without* agreeing on their full interpretation. Polanyi, *The Tacit Dimension* (1966): "we know more than we can tell" — the articulated generalization always trails the practice that holds it.

**The form claim.** A paradigm's carrier is not its declared ontology but its **exemplar corpus plus the community that can extend it**. The generalizations are articulated FROM the exemplars, tacit first, articulate later; asking "why this SET of generalizations" is a category error — the set is historical, and its justification is what the corpus forces.

**The Planex landing point.** The repo already holds every part of this form deployed one level too low. The 68-pattern corpus with `tests/test_completeness.c` is deployed as a *falsifier of the abstraction set* (completeness gate); the examples with `.expected` goldens are deployed as *demos*; the leak budgets and compression metric are deployed as *judges of the set*. Corpus-first inverts the order: the corpus is the paradigm's carrier; the seven are its current symbolic generalizations; ADR-0009's open disposition becomes an *articulation from the corpus* rather than an enumeration from traditions. The admission question changes from "which traditions authorize this category" to "which corpus patterns does this generalization cover" — machine-checkable, and it reopens the fossilized citation surface functionally (a coverage citation is data, not a figurehead list).

**F-score.** F1: yes — the three prerequisites become derived structure (why a set at all: the corpus's own structure; where the boundaries run: the generalizations' coverage seams; how revision proceeds: articulation cycles, with the gates occupying the role Kuhn assigns to a community's shared values). F2: the strongest in the field — the enumeration confession is answered *historically* ("these are the generalizations the corpus has forced so far"), growth becomes Kuhn-normal articulation instead of method failure, the D-list candidates enter when corpus patterns need them (measured, not enumerated), and Wittgenstein's registered-unengaged critique is finally engaged: family resemblance is *expected* among generalizations over exemplars — the form stops claiming essences it cannot defend. F3: yes — two machine-checkable theorems (§8: T-F2, T-F3). One honest caveat, Kuhn's own: without a consensus-manufacturing apparatus, corpus-first degenerates into taste (see §7).

### C2. The notation with laws (Iverson)

**The source.** Iverson, "Notation as a Tool of Thought" (1979 ACM Turing Award lecture; *CACM* 23(8), 1980; republished 2007): a notation's value is that it is "an indispensable tool for thinking better, not just to express what you already thought" — judged by five properties: *ease of expressing constructs arising in problems; suggestivity; subordination of detail; economy; amenability to formal proofs*.

**The form claim.** The paradigm's identity is its **notation's algebra**, not its ontology. The right questions stop being "which categories exist" and become "what can you SAY, with how much economy, under which laws."

[**The Planex landing point.** The repo is already half a notation-form project without the name: the 2026-12-04 cognitive dimensions](../reference/glossary.md#cognitive-dimensions) audit treats the public API as a notation (Green & Petre's framework); the compression metric (AEL/LLE, CI-gated) is Iverson's *economy* turned into a build gate; the semilattice property suite (the 1M-random-group laws, the rejected non-associative join) is *amenability to formal proofs* — for one structure. The form move: state the algebraic laws for the whole API surface, and let the corpus measure the alphabet. The set question ("why seven symbols") becomes empirical: the smallest alphabet that expresses the corpus with measured economy — and a *growing* alphabet is then a theorem about the corpus, not a survey artifact.

**F-score.** F1: yes — typed values are symbols, the denotation pipeline is the notation's semantic map (Elliott's denotational design, already registered). F2: partial — it answers the set question functionally but not the citation or D-list deferrals. F3: yes — laws as falsifiers across the whole surface (the join-law suite is the existing precedent to generalize). Verdict: the *structure* of the generalizations — a complement, not a center.

### C3. The protocol with roles (Plan 9 × OTP)

**The sources.** Pike, Presotto, Thompson & Trickey, "Plan 9 from Bell Labs" (1990/1995): per-process namespaces over one mountable tree, and 9P — *all* programs providing services speak one unified wire protocol ("everything is a file" enforced as *everything is a fileserver*). Armstrong, *Making Reliable Distributed Systems in the Presence of Software Errors* (PhD thesis, 2003): "The OTP libraries provide us with a complete set of design patterns (called behaviours)" — patterns promoted into named contract templates, plus supervision trees and let-it-crash as an error MODEL rather than defensive code.

**The form claim.** The paradigm ships as a **small protocol plus roles**; implementations are conformant speakers; the identity lives in the protocol spec, which is what moves between hosts.

**The Planex landing point.** The repo's de facto state is differential implementation of an unnamed protocol: four trees (shipping `src/`, `v4/`, the `slice/`→`v5/` derivation line, `conv/`) re-express the same claims, and the v5 client already runs golden tests against them. ADR-0035's mapping table already recasts the seven as ROLES of the conversation. The host-separability posture ("the ideas move hosts rather than die with one" — abstraction-form.md) is a *stance* in the current form; in protocol form it is a *testable claim*: write the roles down once, then conformance-test every implementation against the same goldens. Plan 9's registered critique (one untyped-text channel loses type structure) is the warning that keeps this subsumption honest: the protocol must carry the typed values INSIDE it, or the abstraction form's wins are lost at the wire.

**F-score.** F1: partial — roles are not essence types, and the mapping table is a registered claim, not a result (ADR-0035's own caveat). F2: partial — absorbs host mobility as conformance; the D-list untouched. F3: yes — differential conformance across the existing trees is already half-built (goldens). Verdict: the *delivery* form — a complement.

### C4. The overlap budget (Alexander, the form argument)

**The source.** Alexander, "A City is Not a Tree," *Architectural Forum* 122(1–2), 1965: structures forced into trees (units either disjoint or nested — no overlap) fail, because living structure is a semilattice of overlapping sets; and the asymmetry is brutal — "a tree based on 20 elements can contain at most 19 further subsets, while a semilattice based on the same 20 elements can contain more than 1,000,000 different subsets." Why designers keep making trees anyway: "the mind's first function is to reduce the ambiguity and overlap in a confusing situation… it is endowed with a basic intolerance for ambiguity." The cost: "we are trading the humanity and richness of the living city for a conceptual simplicity which benefits only designers, planners, administrators and developers." The honesty check: Harary & Rockey, "A city is not a semilattice either" (*Environment and Planning A*, 1976) — even the semilattice idealizes.

**The form claim.** Orthogonal separability — the abstraction form's Prerequisite 2 — is a TREE commitment on a domain Alexander's essay argues is overlap-shaped. Overlap must be representable and budgeted, not forbidden.

**The Planex landing point — the sharpest finding of this excavation.** The registry already cites Alexander's semilattice for Relation's DATA structure ("Relation as flat graph, not containment tree") while the abstraction SET itself is held to tree discipline: one essence per axis, admission by exclusive category, the v4 trio caught leaking at signature level (ADR-0012's two L2 constructor leaks), the D-list candidates "not fitting the enumeration game." The repo cites Alexander for the data and follows him for neither the warning nor the form. The form move: cross-abstraction overlap becomes a measured budget — a sibling of the leak budget — counting corpus patterns that require two abstractions in NON-composable ways. The candidate is falsifiable both ways, which is its value: a census reading ~0 vindicates the tree form and kills this candidate honestly; a substantial reading demotes Prerequisite 2 from axiom to budget.

**F-score.** F1: no — it deliberately attacks the current form's central commitment; that is its function (a corrective, not a subsumer). F2: yes — the D-list and the v4 leaks read exactly as Alexander's suppressed overlaps. F3: yes — the overlap census (§8, T-F1), with the falsifier pointing both ways.

### C5. The pace layers (Brand)

**The source.** Brand, *How Buildings Learn: What Happens After They're Built* (1994) — buildings as six shearing layers (site / structure / skin / services / space plan / stuff) changing at different rates; developed into the civilization-scale pace layer stack in "Pace Layering: How Complex Systems Learn and Keep Learning" (*Journal of Design and Science*, 2018): "Fast learns, slow remembers. Fast proposes, slow disposes. Fast and small instructs slow and big by accrued innovations."

**The form claim.** The paradigm is organized by **change rate**, not ontology: fast layers experiment and die cheaply; slow layers remember and constrain; identity lives in the slow layers, progress in the fast ones.

**The Planex landing point.** The repo already runs proto-shearing-layers without the name: `examples/` (fast), the corpus + ADR pipeline (medium), canonical docs (slow), the 16 gates and doc-freeze rules (glacial). The form move is small and real: declare the layers, and make each PROMOTION an explicit layer-transfer ritual with a measurable residency (the E-series residency leg measures time-from-intent-to-pixel; knowledge residency — time from corpus-pattern-accepted to generalization-re-articulated — is its analog).

**F-score.** F1: yes-ish — it names machinery that already exists rather than replacing anything. F2: partial — the 5→9→10 growth anxiety becomes layer-appropriate change (categories change at theory speed; the corpus at practice speed). F3: partial — layer-transfer rates are measurable but no new theorem. Verdict: the governance lens.

---

## 4. The sparks (deliberately unmerged; several contradict each other, and §7 holds them open)

[1. **Naur — the paradigm as a living theory.** "Programming as Theory Building" (1985): a program is not its text; it is the theory held by the people who built it, and when the theory-holders disperse, the text is a ruin documentation cannot revive. Inspiration: the docs-as-metacommunication](../reference/glossary.md#metacommunication) stance (de Souza, registered) and the ADR discipline are the theory's externalizations — a paradigm form should be judged by whether it BUILDS theory in others. (Warning aimed at C1: a corpus without theory-holders is dead weight.)
2. **Kowalski — Algorithm = Logic + Control.** (CACM 22(7), 1979.) Separating what is computed from how it is scheduled. Inspiration: the two-track architecture already IS this equation — the derivation track (append-only log, folds, determinism by construction) is the logic; the shipping engines (push semantics, scheduling) are the control — derived independently, without the citation. The falsifiable separation principle: a change to the logic must never force a control change, and vice versa.
3. **Simon — the poverty of attention.** "Designing Organizations for an Information-Rich World" (1971): "a wealth of information creates a poverty of attention, and a need to allocate that attention efficiently." The founding quote for v5's attention economy (INITIATIVE/SURPRISE debits) — registered at instrument scale, still unquoted at the source.
4. **Pacioli — the paradigm as double-entry bookkeeping.** (Summa, 1494; the sociology line: Carruthers & Espeland, "Double-Entry Bookkeeping and the Rhetoric of Economic Rationality," *AJS* 97(1), 1991, on the Weber/Sombart/Schumpeter claims.) Double-entry made imbalanced books UNREPRESENTABLE — every change balanced against a counterparty. Inspiration: the uptake ledger (surprise debits, initiative credits) is a double-entry journal; "the books balance per turn" is a conservation law the conv/ kernel could carry as a tested invariant. Note the deep rhyme: the shipping form's own leak budgets and the falsifiability gates are bookkeeping — the accounting paradigm is the buried form of the repo's self-audit discipline.
5. **Armstrong — behaviours and let-it-crash.** Design patterns promoted into contract templates (the OTP behaviours) + supervision as the error model. Inspiration: abstractions as *contract templates* rather than essence categories (a middle form between pattern language and abstraction); and breakdown handled by a supervisor layer rather than defensive code — the repair move's engine-side sibling.
6. **Kay — the curriculum form.** The STEPS reports (VPRI, 2007–2012; already in the archaeology review's reading list as the 20-KLOC discipline): the entire personal computing system as a tower of ~500-line domain-specific languages, each layer's implementation the subject of the layer above, the whole in ~20,000 lines. Inspiration: the falsifiability machinery is the rung ABOVE the abstractions — the subsystem that improves the improvers (Engelbart's bootstrapping, registered via the essence layers' Layer 6). Contradicts C1 mildly: pedagogical organization vs historical organization.
7. **diSessa & Abelson, HyperCard, and Ink & Switch — the reconstructible medium.** Boxer ("Boxer: A Reconstructible Computational Medium," *CACM* 29(9), 1986 — the spatial metaphor, one navigable space the learner opens and edits); HyperCard's "programming for the rest of us"; Ink & Switch's malleable software essay ("The original promise of personal computing was a new kind of clay," 2024). Inspiration: a paradigm whose medium is openable by its USERS — the corpus + examples + goldens are already an openable medium; the form question is who may extend the corpus (community vs maintainers). Tension with the gates: malleability vs falsifiability discipline.
8. **Knuth — the paradigm as executable literature.** "Literate Programming" (*The Computer Journal* 27(2), 1984): "The practitioner of literate programming can be regarded as an essayist, whose main concern is with exposition and excellence of style." Inspiration: the doc gates (claims falsifiable, implementation checkable) are proto-weaving; the completed form fuses docs, tests, and code into one artifact. The repo's docs are already load-bearing — this spark just names the form they half-are.
9. **Girba — the moldable paradigm.** "Moldable Tools for Object-Oriented Development" (PAUSE 2017) and "Moldable Development Patterns" (EuroPLoP 2024; arXiv:2409.18811): a tool is a custom view + action, made so cheap that every explanation becomes a tool. Inspiration: every glossary term and corpus pattern should carry a RUNNABLE view — the examples directory is already this, unrecognized.
10. **Lehman — the laws the repo already enforces.** Lehman's laws of software evolution (formulated 1974–1996; *Proc. IEEE* 68(9), 1980; METRICS '97): Continuing Change, Increasing Complexity, Conservation of Familiarity… and the E-program category — software that "mechanizes a human or societal activity," whose real specification is the world and therefore moves. Two inspirations: (a) a UI library is an E-program BY DEFINITION, which is Prerequisite 1's structural unfulfillability stated as a law; (b) the leak budget + compression metric are Conservation-of-Familiarity enforcement — the repo built Lehman's countermeasures without the citation.
11. **Wittgenstein — the form critique the repo registered but did not answer.** Family resemblance (v4-clean Part VII.6): categories bound by overlapping similarities, not necessary-and-sufficient conditions. The corpus-first form is the engagement: generalizations over exemplars are family-resemblance clusters BY DESIGN, and the overlap budget (C4) is what keeps the family measurable.
12. **Harary & Rockey — no, a city is not a semilattice either.** (*Environment and Planning A*, 1976.) Every form claim idealizes; the discipline is to carry the idealization's honesty with it. This spark is the reason every candidate above ships with a falsifier pointing at itself.

---

## 5. The evaluation matrix

| Candidate form | What carries the paradigm | F1: subsumes the abstraction form? | F2: absorbs the form deferrals? | F3: new form theorem? | Verdict |
|---|---|---|---|---|---|
| C1 Corpus-first (Kuhn × Polanyi) | The exemplar corpus (68 patterns + examples + goldens) as carrier; the seven as its articulated symbolic generalizations | **Yes** — prerequisites become derived structure; the gates become the community's shared values | **Yes** — the set answered historically; growth by articulation; citation surface reopens as corpus coverage; Wittgenstein engaged | **Yes** — corpus-coverage admission (machine-checkable); gap prediction with confirm/refute | **The center** — the generative answer |
| C2 Notation (Iverson) | The API as a notation with algebraic laws; economy measured | Yes — symbols + denotational semantics + the compression metric is already Iverson's *economy* as a gate | Partial — the set as the corpus's measured alphabet | Yes — laws as falsifiers across the whole surface | The structure of the generalizations — complement |
| C3 Protocol (Plan 9 × OTP) | A small protocol + roles; implementations as conformant speakers | Partial — roles are not essence types; ADR-0035's mapping is a claim, not a result | Partial — absorbs host mobility as testable conformance | Yes — differential conformance across the four existing trees (goldens as instrument) | The delivery form — complement |
| C4 Overlap budget (Alexander) | The set as named, budgeted overlaps | **No — by design**: it attacks Prerequisite 2, which is its function | Yes — the D-list and v4's signature leaks as suppressed overlap | Yes — the corpus overlap census, falsifiable BOTH ways | The corrective — its own falsifier is its value |
| C5 Pace layers (Brand) | Change rate as the organizing axis | Yes-ish — names machinery that already exists | Partial — growth anxiety becomes layer-appropriate change | Partial — layer-transfer residency measurable | The governance lens |

**The matrix's verdict.** No single candidate replaces the abstraction form by substitution — the repo's own standard, applied honestly, rules that out, exactly as it did for the archaeology review's content-level candidates. But one candidate is generative rather than parallel: the corpus-first form SUBSUMES the abstraction form's machinery, closes the form-level deferrals the current form structurally cannot ("why this SET" is unanswerable by enumeration, period), and adds machine-checkable theorems. The other four land as its structural complements: C2 gives the generalizations their algebra, C3 gives them a delivery that survives host changes, C4 measures what the tree form suppresses, C5 governs the whole stack's rate of change. By the R1-standard's own logic this is the surpassing case at the form level — and, as there, it is a principle (corpus-first), not a swap.

---

## 6. The recommendation: the corpus-first research-program form

**The form, stated once.** Planex's paradigm is not "a set of essence-enumerated typed abstractions" but **a research program whose carrier is the exemplar corpus and whose theory is articulated from it** (Kuhn's disciplinary matrix; Naur's living theory; Lakatos's program — the progressive kind: corpus grows, predictions land). The seven abstractions remain exactly where they are — as the corpus's CURRENT symbolic generalizations, defended by laws (C2) and measured economy, delivered as protocol roles (C3), with overlap budgeted rather than forbidden (C4), governed by pace layers (C5). Nothing in the shipping API changes. What changes is the paradigm's identity claim, and with it four standing sores close:

1. **"Why this SET" stops being unanswerable.** The set is the corpus's current articulation. The 5→9→10 growth stops being a method failure and becomes normal articulation work with a changelog.
2. **The ontological debt is paid down honestly.** ADR-0010 downgraded essence discovery to tradition-grounded rationale; corpus-first finishes the sentence: the generalizations' justification is corpus coverage plus laws — a Wittgenstein-compatible, family-resemblance-tolerant claim the repo can actually defend. An ontology's sampling bias is invisible; a corpus's is auditable data.
3. **The citation surface reopens functionally.** The admission gate's question becomes "which corpus patterns does this generalization cover" — machine-checkable data, not a hard-coded figurehead list. The archaeology review's fossil specimen gets its successor without weakening the gate.
4. **The D-list gets a principled entry path.** Deferred candidates enter when corpus patterns need them (measured), which is precisely the game they "do not fit" today.

And the deep reason this recommendation is credible rather than imported: **the repo was already drifting here.** The completeness corpus, the compression metric, the leak budgets, ADR-0035's promotion criterion (b) ("re-express a corpus pattern class… with measured economy" — a corpus-economy check), the golden tests as differential conformance: the corpus was already the arbiter of every dispute; the form was still claiming the ontology was. The excavation found the form the repo already operates.

**Honest costs.** (a) Kuhn's own caveat: corpus-first without manufactured consensus degenerates into taste — a single-maintainer program must lean HARDER on the gates (the corpus stays closed-admission; the community layer of Naur's theory is the repo's known constraint). (b) Gap prediction (T-F3) is unfalsifiable unless the grammar is written down crisply — that is C2's price of admission. (c) Overlap budgeting raises viscosity (the cognitive-dimensions audit's own axis); maintainer bandwidth is a standing constraint, and the budget must stay a budget, not a new ontology of overlaps (Harary & Rockey's warning, again). (d) The corpus inherits the Western-Anglophone sampling confession — but measurably: the corpus is data, so its bias is auditable, extendable, and falsifiable in a way an essence list never was.

---

## 7. The contradictions deliberately held open

The commissioning brief asked for ideas that may contradict each other, each taken for its inspiration. These are the live ones, unresolved on purpose:

- **Corpus-first (C1) vs the curriculum form (sparks 6).** Historical organization (the corpus carries what happened) vs pedagogical organization (the system organized as what should be learnable). STEPS would rebuild the corpus as a ladder; Kuhn would keep it a museum with a laboratory attached. The repo's doc-freeze discipline is corpus-first; its tutorials are curriculum-shaped. Both can be true at different layers (a pace-layer resolution, C5) — that is an argument to have, not to settle here.
- **Malleability (sparks 7) vs falsifiability discipline.** Boxer/HyperCard/malleable-software want the corpus open to its users; the gates keep admission closed to keep claims honest. A form answer must decide WHO may extend the corpus, and the two sparks point opposite ways.
- **Alexander (C4) vs Harary & Rockey (sparks 12).** Even the overlap-budget corrective idealizes; the census might read zero and vindicate the tree. Held open precisely because it is a measurement away from resolution (T-F1).
- **Protocol ossification (C3) vs pace layers (C5).** Plan 9's protocol froze into a niche; Brand's whole point is that the slow layer's job is to SOMETIMES refuse. A protocol that cannot refuse its speakers cannot be slow; a slow layer that cannot speak a protocol cannot be tested. The tension names a real design question for any future form ADR.

---

## 8. Falsifiable next steps (registered, not landed)

Each is instrument-shaped, in the ADR-0025/ADR-0035 pattern (register the falsifier before the advocacy). None is landed in this document.

- **T-F1 — the overlap census (C4's theorem, falsifiable both ways).** Machine-count the 68-pattern corpus for patterns requiring ≥2 abstractions in non-compositional ways (an extension of the completeness data, not a new instrument). Reads ~0 → Prerequisite 2 is vindicated and C4 dies honestly. Reads substantial → the overlap budget enters as the leak budget's sibling, with its own gate.
- **T-F2 — the corpus-coverage admission prototype (C1's theorem).** For each shipping abstraction, derive the set of corpus patterns that cite it, from the same data `test_completeness.c` recomputes. The falsifier: an abstraction whose coverage set is empty or is a strict subset of another's is over-articulated (a category the corpus does not need) — or the corpus is missing its patterns, which is itself a measured finding.
- **T-F3 — gap prediction (C1+C2's theorem, Mendeleev-style).** Write the grammar down (C2's laws + the seven's composition rules), derive 3–5 patterns the grammar says are expressible but the corpus lacks, register them as predictions with a find-or-refute window. Predicted-then-found confirms the articulation; predicted-then-refuted (grammatical but no real pattern) is an anomaly that triggers re-articulation — the form's own growth law, executed.
- **T-F4 — the protocol conformance page (C3's theorem).** One page stating the seven as roles (the ADR-0035 mapping, in spec form); then check which of the four existing trees can differential-test against the same goldens. The falsifier: if the trees cannot agree a shared golden surface, protocol form is premature and the abstraction form's stance-level portability stands.

## 9. What this review does NOT claim

- Not that the seven are wrong — the form recommendation is subsumption: they stand as the corpus's current generalizations, defended more, not less.
- Not that a migration should start — T-F1 through T-F4 are the gate; a form ADR that skips them is advocacy, not derivation.
- Not that the excavated sources are all load-bearing — they are research-record citations with named landing points; registry promotion is a decision with its own bar (the two-doors rule), and this document adds no registry rows.
- Not that mainstream paradigms are worthless — the comparative study already adjudicated what each is good FOR; this review only confirms none of them is good for the four standing constraints.

---

## 10. The verified reading list

Every entry below was located and opened (search-snippet or full text) on 2026-12-05.

**The disciplinary matrix (C1)**
- Kuhn, T. S. *The Structure of Scientific Revolutions*. 2nd ed. University of Chicago Press, 1970. (Scan: https://perso.lisn.upsaclay.fr/mbl/Stanford/CS477/papers/Kuhn-SSR-2ndEd.pdf — chapter V, "The Priority of Paradigms," p. 43)
- Kuhn, T. S. "Second Thoughts on Paradigms." In *The Essential Tension*. University of Chicago Press, 1977, p. 293ff. ("symbolic generalizations, models, and exemplars": https://www.degruyterbrill.com/document/doi/10.7208/9780226217239-013/html; reading guide: https://www.arasite.org/kuhn.htm)
- Polanyi, M. *The Tacit Dimension*. 1966. ("We know more than we can tell" — https://www.goodreads.com/author/quotes/87200.Michael_Polanyi; context: https://pmc.ncbi.nlm.nih.gov/articles/PMC12927663)

**The notation form (C2)**
- Iverson, K. E. "Notation as a Tool of Thought." 1979 ACM Turing Award Lecture; *CACM* 23(8), 1980; republished in *CACM*, 2007. (Full text: https://www.jsoftware.com/papers/tot.htm — the five properties; ACM DL: https://dl.acm.org/doi/10.1145/1283920.1283935)

**The protocol form (C3)**
- Pike, R., Presotto, D., Thompson, K. & Trickey, S. "Plan 9 from Bell Labs." 1990/1995. (https://docs.huihoo.com/plan9/Plan9.pdf; overview with the 9P-unification and the typed-channel critique: https://en.wikipedia.org/wiki/Plan_9_from_Bell_Labs)
- Armstrong, J. *Making Reliable Distributed Systems in the Presence of Software Errors*. PhD thesis, KTH, 2003. (https://erlang.org/download/armstrong_thesis_2003.pdf — behaviours as design patterns promoted into components; supervision; let-it-crash)

**The overlap budget (C4)**
- Alexander, C. "A City is Not a Tree." *Architectural Forum* 122(1), April 1965, pp. 58–62 (Part I). (Full text: https://www.patternlanguage.com/archive/cityisnotatree.html; overview: https://en.wikipedia.org/wiki/A_City_Is_Not_a_Tree)
- Harary, F. & Rockey, J. "A City is Not a Semilattice Either." *Environment and Planning A* 8, 1976. (https://kylewoodward.com/blog-data/pdfs/references/harary+rockey-environment-and-planning-a-1976A.pdf)

**The pace layers (C5)**
- Brand, S. *How Buildings Learn: What Happens After They're Built*. 1994. (The six shearing layers; overview: https://en.wikipedia.org/wiki/Pace_layers)
- Brand, S. "Pace Layering: How Complex Systems Learn and Keep Learning." *Journal of Design and Science*, issue 3, 2018. (https://jods.mitpress.mit.edu/pub/issue3-brand; republished: https://longnow.org/ideas/pace-layers)

**The sparks (§4)**
- Naur, P. "Programming as Theory Building." 1985. (https://pages.cs.wisc.edu/~remzi/Naur.pdf; discussion: https://news.ycombinator.com/item?id=20487652)
- Kowalski, R. "Algorithm = Logic + Control." *CACM* 22(7), 1979. (https://cacm.acm.org/research/algorithm-logic-control)
- Simon, H. A. "Designing Organizations for an Information-Rich World." In Greenberger (ed.), *Computers, Communications, and the Public Interest*. Johns Hopkins Press, 1971. (https://veryinteractive.net/pdfs/simon_designing-organizations-for-an-information-rich-world.pdf)
- Carruthers, B. G. & Espeland, W. N. "Double-Entry Bookkeeping and the Rhetoric of Economic Rationality." *American Journal of Sociology* 97(1), 1991. (https://www.journals.uchicago.edu/doi/pdfplus/10.1086/229739; Pacioli/1494 overview: https://markethistories.com/en/luca-pacioli-and-double-entry-bookkeeping-the-accounting-revolution-that-made-capitalism-possible-1494)
- Kay, A., Piumarta, I., et al. *STEPS Toward the Reinvention of Programming* progress reports, VPRI, 2007–2012. (Index: https://tinlizzie.org/IA/index.php/Papers_from_Viewpoints_Research_Institute; 2007 report: https://worrydream.com/refs/Kay_2007_-_STEPS_2007_Progress_Report.pdf)
- diSessa, A. A. & Abelson, H. "Boxer: A Reconstructible Computational Medium." *CACM* 29(9), 1986, pp. 859–868. (Project literature: https://boxer-project.github.io/boxer-literature/)
- *HyperCard*. Wikipedia (the "programming for the rest of us" quotation): https://en.wikipedia.org/wiki/HyperCard
- ink & switch. "Malleable Software: Restoring User Agency in a World of Locked-Down Apps." 2024. (https://www.inkandswitch.com/essay/malleable-software)
- Knuth, D. E. "Literate Programming." *The Computer Journal* 27(2), 1984, pp. 97–111. (https://academic.oup.com/comjnl/article-abstract/27/2/97/343244; PDF: http://www.literateprogramming.com/knuthweb.pdf)
- Chiş, A., Gîrba, T., Kubelka, J., Nierstrasz, O., Reichhart, S. & Syrel, A. "Moldable Tools for Object-Oriented Development." PAUSE@ECOOP 2017; and Nierstrasz, O. et al. "Moldable Development Patterns." EuroPLoP 2024. (https://arxiv.org/html/2409.18811v1)
- Lehman, M. M. "Programs, Life Cycles, and Laws of Software Evolution." *Proc. IEEE* 68(9), 1980; Lehman, Ramil, Wernick, Perry & Turski, "Metrics and Laws of Software Evolution — The Nineties View." METRICS '97. (Laws overview with the E-program category: https://en.wikipedia.org/wiki/Lehman%27s_laws_of_software_evolution)

---

## 11. See also

- [2026-12-05-paradigm-archaeology-review.md](2026-12-05-paradigm-archaeology-review.md) — the content-level excavation this document lifts one level (its R1–R3 standard is this document's F1–F3)
- [ADR-0035](../decisions/accepted/ADR-0035-conversation-kernel-spike.md) — the conversation kernel spike; its promotion criteria are corpus-economy checks, i.e., the drift this document names
- [`abstraction-form.md`](../concepts/history/abstraction-form.md) — the conditional thesis under examination (its own three-prerequisite structure is what F1 subsumes)
- [ADR-0009](../decisions/accepted/ADR-0009-essence-rederivation-v3.md) — the open disposition a corpus-first form would turn into an articulation
- [`essence-derivation-v4-clean.md`](../concepts/history/essence-derivation-v4-clean.md) — Part VII's audit (Kuhn, Lakatos, Wittgenstein) and Part VIII's self-critique: the enumeration confession at its source
- [`theory-load-registry.md`](../concepts/background/theory-load-registry.md) — where the excavated lineages would land (suggested level, named triggers) if a future form ADR promotes them
- [`ui-pattern-corpus.md`](../concepts/history/ui-pattern-corpus.md) — the corpus: the carrier the recommended form puts first
