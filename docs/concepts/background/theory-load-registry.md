# Theory Load Registry — which theories bear weight here, on what conditions

> **Status**: A background registry (descriptive of the literature side, per this directory's charter). Registers every theory the repo cites, at one of three load levels, with its promotion/demotion condition. First compiled 2026-12-04 by the systems-level research pass (paradigm / ontology / theory layers); the pass's own record is frozen in the reports the glossary's theory entries cite. Rows may land later through the two doors (an ADR or doc governance): 2026-12-07, ADR-0042 adopts the two T-W2 lineages (Habermas, Soar) and pays the T-W1 landing's registration debt (CA 1977) in the same window; 2026-12-07, ADR-0043 adopts session types (Honda 1993; Honda, Kubo & Vasconcelos 1998) as the T-W3 landing's lineage; 2026-12-07, ADR-0044 adopts the two T-W7 lineages (Crawford & Ostrom's ADICO grammar, Searle's status functions) — the three rows the load-bearing table now closes with.
>
> **The governing principle** (from the same pass): *ideas have no age, only condition-match*. A theory is not adopted because it is recent, nor rejected because it is old; it is registered with the conditions under which it holds, fails, and would enter or leave this repo. Most retired ideas in the Path C lineage died with their **host**, not by **refutation** — the distinction this registry exists to preserve.

## The three load levels

| Level | Definition (all three required to claim it) | What it may do |
|---|---|---|
| **load-bearing** | a repo hook (code, test, gate, or named mechanism) + a traceable primary source + a falsifiable commitment (something concrete breaks if the theory misleads) | justify design decisions; anchor ADR citations |
| **suggested** | a registered landing point with a named trigger (usually "when ADR-X starts" or "when a real application demands it") | be cited in the ADR that fires its trigger |
| **background** | registered vocabulary only; no mechanism reads it today | name things; await a trigger |

A background-level entry is not useless — it is *not currently bearing weight*. The reverse also holds: nothing stays load-bearing by tenure; every entry's demotion condition names what would retire it.

## Load-bearing (the theory side of shipped decisions)

| Theory (primary source) | Repo hook | Falsifiable commitment |
|---|---|---|
| Norman's gulfs & action stages (Norman, *The Design of Everyday Things*, Basic Books, 1986; Hutchins, Hollan & Norman, "Direct Manipulation Interfaces", *HCI* 1(4), 1985, 311–338) | Closure's 5 machine-side stages; the semantic/pragmatic distance vocabulary in the compile ADRs | the 5-stage structure is what `px_closure_replay` round-trips; break the stages, break the replay |
| Speech acts (Searle, "A Taxonomy of Illocutionary Acts", Minnesota Studies VII, 1975, 344–369; Winograd & Flores, *Understanding Computers and Cognition*, Ablex, 1986; Austin, *How to Do Things with Words*, Clarendon Press, 1962) | `PX_INTENT_*` five-kind vocabulary | intent kinds are serializable values whose type the audit log trusts |
| Denotational FRP (Elliott & Hudak, "Functional Reactive Animation", ICFP 1997, 263–273; Elliott, "Denotational Design with Type Class Morphisms", LambdaPix TR-2009-01) | Estimate = `Time → a` + confidence; Perception as pure function | the frame budget test fails if denotation stops being pure |
| Free-energy principle (Friston, *Nature Reviews Neuroscience* 11(2), 2010, 127–138) | `confidence` field + the predict → observe → update loop (`px_estimate_predict` / `px_estimate_surprise`, v0.6 — the "confidence is decorative" audit finding retired by leak-budgets.md) | `test_v06_interaction.c` section G (4 tests) |
| Affordances as relations (Gibson, *The Ecological Approach to Visual Perception*, Houghton Mifflin, 1979; Chemero, "An Outline of a Theory of Affordances", *Ecological Psychology* 15(2), 2003, 181–195; Norman, "Affordance, Conventions, and Design", *interactions* 6(3), 1999, 38–43) | `PX_REL_AFFORDS` as an edge; conventions carry the hint colors (ADR-0030) | the compile forms and their tests (`test_v08`, `test_wheel`) |
| CSP + statecharts (Hoare, *Communicating Sequential Processes*, Prentice Hall International, 1985; Harel, "Statecharts", *Science of Computer Programming* 8(3), 1987, 231–274) | `px_loop`; `px_interaction`'s phase machine | loop audit + replay; the bridges fire on transitions only |
| Not a tree (Alexander, "A City is Not a Tree", 1965) | Relation as flat graph, not containment tree | undo-via-graph (ADR-0029's redo reads the same mechanism backward) |
| Interactor (Myers, "A New Model for Handling Input", *ACM TOIS* 8(3), 1990, 289–320) | `px_interaction` begin → sample* → commit\|cancel | the inert hot path property the process tests pin |
| Requisite variety (Ashby, *An Introduction to Cybernetics*, Chapman & Hall, 1956, p. 207) | the channel×form matrix; the residual ledger (cited by ADR-0031/0034) | each compiled form's compile test; the residual census in L16 |
| Cognitive dimensions (Green, "Cognitive Dimensions of Notations", *People and Computers V*, CUP, 1989; Green & Petre, *JVLC* 7(2), 1996, 131–174) | the API audit ([`../../research/2026-12-04-api-cognitive-dimensions-audit.md`](../../research/2026-12-04-api-cognitive-dimensions-audit.md)); compression metric governs diffuseness; label defense governs error-proneness | the gates (`check-compression`, `check-examples`) |
| Levels of abstraction (Floridi, *The Philosophy of Information*, OUP, 2011, ch. 3) | the four Perception channels as an LoA family | the multi-denotation consistency claim |
| Metacommunication (de Souza, *The Semiotic Engineering of Human-Computer Interaction*, MIT Press, 2005) | the docs tree's identity (README, `canonical/intent.md`); the doc gates as verifiability engineering | the 14 CI gates |
| Second-order understanding (Krippendorff, *The Semantic Turn*, CRC Press, 2005) | vocabulary governance: glossary + `check_terms` gate | the gate itself |
| Paradigm stacking (Kuhn, *The Structure of Scientific Revolutions*, U Chicago Press, 1962; Harrison, Tatar & Sengers, "The Three Paradigms of HCI", CHI 2007 alt.chi; Bødker, NordiCHI '06 + *interactions* 22(5), 2015) | the four-schools position; the host-death reading of the Path C lineage | the lineage's failure-mode taxonomy |
| Strong concepts (Höök & Löwgren, *ACM TOCHI* 19(3), Article 23, 2012) | ADR-0011's admission bar | Refutation Criteria in every ADR-0024+ decision |
| Critical technical practice (Agre, "Toward a Critical Technical Practice", in Bowker et al. (eds.), Lawrence Erlbaum, 1997, 131–157) | the ADR + gate posture itself | the gates; the Essence Check sections |
| Repair organization (Schegloff, Jefferson & Sacks, "The Preference for Self-Correction in the Organization of Repair in Conversation", Language 53(2), 1977) | the repair-order policy pair, the slot machine, and the role-asymmetric grounds in the conversation kernel (ADR-0041) | the repair suite's T battery — the registered T-W1 falsifier fires the day the two orders measure equal everywhere on resolution cost |
| Validity claims (Habermas; Finlayson, "Jürgen Habermas", SEP 2023 + the IEP entry, both opened full-text by the 2026-12-06 web excavation) | the typed offer and the claim-matched repair resources in the conversation kernel (ADR-0042) | the taxonomy suite's X + Y batteries — a rightness contest resolved by a re-offer, or a corpus breakdown class fitting no (impasse × validity) cell, breaks the reading |
| Impasse detection (Soar: The Soar Users Manual, ch. "The Soar Architecture") | the derived impasse axis in the conversation kernel (ADR-0042) | the taxonomy suite's W battery — a contested state classified without its deriving event is a setter, and W5 pins that none exists |
| Session types (Honda, "Types for Dyadic Interaction", CONCUR 1993; Honda, Kubo & Vasconcelos, "A Two-Process Calculus of Multiparty Session Types", ESOP 1998) | the session-typed uptake protocol in the conversation kernel (ADR-0043): the checker, the two type readings, the branch table | the session suite's AA + AB batteries — a kernel-legal script the canonical type rejects, or a kernel-illegal one it accepts, fires the registered T-W3 falsifier |
| The institutional grammar (Crawford & Ostrom, "A Grammar of Institutions", APSR 89(3), 1995 — the ADICO syntax verified via open secondary sources, per the 2026-12-06 web excavation's honesty ledger; the primary text is paywalled) | the ADICO layer in the conversation kernel (ADR-0044): the parser (the strategy/norm/rule typology as a verdict), the page (the protocol's law as 17 statements), the census | the ADICO suite's AH battery — a kernel protocol rule the grammar cannot parse fires the registered T-W7 falsifier |
| Status functions (Searle, Making the Social World, OUP, 2010 — the X-counts-as-Y-in-C formula and the Declaration passage via SEP's page-cited quotes, per the same ledger; Guala's regulative critique as the boundary) | the counts-as declarations in the conversation kernel (ADR-0044): the five-event constitutive table, one status per protocol move (the no-setter discipline as an institution) | the ADICO suite's AK battery — a protocol-driven ground-state change no declaration constitutes (a residual transition) breaks the transition cover |

## Suggested (registered, trigger not yet fired)

| Theory (primary source) | Landing point | Named trigger |
|---|---|---|
| Ecological interface design (Vicente & Rasmussen, *IEEE T-SMC* 22(4), 1992, 589–606) | constraint-level presentation on top of the convention layer | a real application whose users must read work-domain constraints; see [`../speculation/presentation-constraint-layer-speculation.md`](../speculation/presentation-constraint-layer-speculation.md) |
| Joint cognitive systems + GOMS family (Hollnagel & Woods, *JCS*, CRC Press, 2005; Card, Moran & Newell, *The Psychology of HCI*, LEA, 1983) | the E-series human-leg experiment design (the commissioning-kit registration: ADR-0027 §7, delivered as the runbook of ADR-0028 Decision 7) | when the E-series human leg is designed |
| Algebraic semiotics (Goguen, "An Introduction to Algebraic Semiotics", Springer LNCS 1560, 1999, 242–291) | typed Presentation; Perception channels as semiotic morphisms | ADR-0016's Option B startup; glossary entry at background until then |
| Conversation theory (Pask, *Conversation Theory: Applications in Education and Epistemology*, Elsevier, 1976) | the uptake protocol's teach-back and surprise ledger ([`conv/`](../../../conv/include/planex/cnv.h), ADR-0035's T3) — the un-cited common ancestor of three load-bearing rows above (Ashby, de Souza, Winograd/Flores) | ADR-0035's promotion criterion (b): a corpus pattern class re-expresses as protocol moves over turns |
| Perceptual control + layered protocols (Powers, *Behavior: The Control of Perception*, Benchmark, 1973; Taylor, *IJMMS* 28(3), 1988; Farrell & Hollands, *IJHCS* 50(2), 1999) | the loop-budget machinery's control-theoretic vocabulary; the continuous-intent layering (control continuous at inner layers, typed utterances discrete at the protocol layer — the speculation's wager resolved by layering) | the continuous-intent speculation's A→B→C decision firing (its own decision criteria) |
| The synchronous instant (Berry & Gonthier, *SCP* 19(2), 1992; Halbwachs, Caspi, Raymond & Pilaud, *Proc. IEEE* 79(9), 1991) | the turn — instant coherence as a theorem rather than a batching discipline ([`conv/`](../../../conv/include/planex/cnv.h), ADR-0035's T1) | ADR-0035's promotion criterion (a): the shipping coherence hazard measured real in a corpus app |
| Embedded reactivity + incremental computation (Cooper & Krishnamurthi, *PLDI 2004*, FrTime's topological leveling; Acar, Blelloch & Harper, *POPL 2002*; Hammer et al., *PLDI 2014*; Mokhov, Mitchell & Peyton Jones, *ICFP 2018*) | the propagation engine's correctness-and-complexity theory — levels, change propagation, the rebuild taxonomy | any future engine change touching propagation semantics (the shipping push half or the v5 fold half) |
| Liveness levels (Tanimoto, "A perspective on the evolution of live programming", *LIVE 2013*, extending the 1990 levels) | the E-series engineering leg's residency measurement scale (residency is liveness with a stopwatch) | when the E-series human leg is designed (the JCS row's twin trigger) |
| Enactment (Laurel, *Computers as Theatre*, Addison-Wesley, 1991) | the uptake half's design theory — the v4 trio's enactment vocabulary in its original form | the ADR-0009 disposition (if the interpretant line survives its own promotion) |

## Background (registered vocabulary; no mechanism reads it)

| Theory (primary source) | Why background | Promotion condition |
|---|---|---|
| Calm technology / ubiquitous computing (Weiser, *Scientific American* 265(3), 1991, 94–104; Weiser & Brown, in *Beyond Calculation*, Springer, 1997, 75–85) | the founding conditions (multi-device, environment-embedded, attention economy) do not intersect the desktop single-window boundary | none foreseeable; registered as the paradigm-level counter-example to chase |
| Activity theory (Vygotsky, *Mind in Society*, Harvard UP, 1978) | no measurable mechanism landing point (multi-subject, long-horizon analyses) | a multi-subject corpus class would need it first |
| Distributed cognition (Hutchins, *Cognition in the Wild*, MIT Press, 1995; Hollan, Hutchins & Kirsh, *ACM TOCHI* 7(2), 2000, 174–196) | inspiration-level citation in `why-four-abstractions.md` already; no mechanism reads it | a tool-mediated-work pattern class in the corpus |
| Boundary objects (Star & Griesemer, *Social Studies of Science* 19(3), 1989, 387–420) | intent-as-value already is the boundary object; the vocabulary adds a name, not a mechanism | the provenance speculation (if ever speculized beyond naming) |

## How entries move

Promotion and demotion both run through the same two doors: an **ADR** (for anything that touches design or code) or **doc governance** (for vocabulary-level moves, like this pass's nine glossary entries). A demotion from load-bearing requires saying what breaks without the theory — if the answer is "nothing the tests can see," the entry was never load-bearing. Entries citing theories whose *host* died (a platform, a formalism with no surviving implementation) stay registered with the host-death note, and are available for re-hosting — that is the registry's whole point.

## See also

- [`../../reference/glossary.md`](../../reference/glossary.md) — the nine theory entries with their Load status fields
- [`../../research/2026-12-04-api-cognitive-dimensions-audit.md`](../../research/2026-12-04-api-cognitive-dimensions-audit.md) — the cognitive-dimensions audit (one load-bearing entry's hook)
- [`alternative-perspectives.md`](alternative-perspectives.md) — the four-schools position (the paradigm-level ancestor of this registry)
- [`path-C-lineage.md`](path-C-lineage.md) — the host-death vs refutation record this registry generalizes
