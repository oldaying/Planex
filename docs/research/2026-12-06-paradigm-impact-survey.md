# The paradigm impact survey — from zero: what each engineering paradigm would DO to this project

> **Status**: Research record, frozen at its date (2026-12-06). Filed per the research charter: investigative, dated, frozen. It registers no decision (§7). The open dispositions it may eventually inform are [ADR-0009](../decisions/accepted/ADR-0009-essence-rederivation-v3.md)'s and the conditional thesis of [`abstraction-form.md`](../concepts/canonical/abstraction-form.md) — the same open dispositions as the [2026-12-06 web excavation](2026-12-06-paradigm-web-excavation.md), which this document does not revisit.
>
> **The question (the commissioning brief, verbatim)**: 'set aside for nowbelowPlanex, fromzeroopenbegin, thisworldabovehasmultiengineering paradigms, notsameparadigm, what different impacts on this projectsame'simpact, search the web broadly'— set the project aside temporarily; think from zero; the world holds many engineering paradigms; what DIFFERENT impacts would choosing each one have on this project; search the open web broadly.
>
> **What this document is NOT**: not a paradigm contest, not a ranking, not a migration proposal. It is the fourth pass over the paradigm question but the first of its kind in method: the three previous passes ([2026-12-05 paradigm archaeology review](2026-12-05-paradigm-archaeology-review.md) — content level; [2026-12-05 form excavation](2026-12-05-paradigm-form-excavation.md) — form level; [2026-12-06 web excavation](2026-12-06-paradigm-web-excavation.md) — form level, open web) all asked a **selection** question (can candidate X replace the current paradigm under R1–R3 / F1–F3?). This pass asks an **impact** question: *if the project had been built under each paradigm, what would it become?* No paradigm is treated as a rival; every paradigm is treated as a lens that projects a different project. The deliverable is a matrix plus a synthesis, not a verdict.

---

## 1. The turn in the question, and what the open web adds to it

### 1.1 From "which paradigm should win" to "what does each choice do"

A selection question compresses the paradigm space: every candidate is forced into a contest with the incumbent, and most lose instantly (the archaeology's parity-or-absorbed verdicts). An impact question decompresses it: from zero, the world's engineering paradigms are not rivals but **mutually orthogonal default-settings** — and the honest question is not "which one is right" but "which paradigm do we want answering WHICH structural question." The survey below covers six clusters the repo had never opened as clusters (computation/notation; systems/state/correctness; objects/images/reflection/capability; design-process philosophy; documents/knowledge media/versioning; LLM-era engineering), plus the coordinate system that connects them.

### 1.2 A find about the term itself: "conversational kernel" is 27 years old

The open web's first gift is terminological archaeology. The phrase this project owns as its instrument's name already exists — in patents from the voice-UI industry, predating the repo's entire research program by two decades:

- **US 6,839,896 B2 and US 7,729,916 B2, "Conversational computing via conversational virtual machine"** (priority: US provisional 60/102,957, filed 1998-10-02; Japanese family member JP2002526855A) — [patents.google.com/patent/US7729916B2/en](https://patents.google.com/patent/US7729916B2/en) [search-hit], [patentimages PDF](https://patentimages.storage.googleapis.com/d2/0f/61/d2bd5c581a0045/US20030088421A1.pdf) [search-hit]. The CVM exposes "conversational APIs (application program interface), conversational protocols and conversational foundation classes to application developers", built around "the conversational kernel of the CVM" — a kernel layer that, per the family's abstract, 'されたconversationalcanおよびneedfileにbasedづいて(ローカルおよびネットワークの)アプリケーションおよびにわたるをし, oneされたconversationalユーザ・インターフェースとconversationalサービスおよびdoをする' — *controls interactions across applications and devices based on registered conversational features and requirements, providing a unified conversational interface and conversational services.*

Same two words — "conversational kernel" — but under a completely different paradigm: apps **register** their conversational capabilities with a coordinating kernel that arbitrates initiative across apps and devices on top of a conventional OS. Compare 2023's independent re-derivations: MemGPT's "LLMs as operating systems" (a **memory pager**), Karpathy's LLM OS (the **model itself** as kernel, context as RAM), and this repo's `conv/` (a **turn/protocol instrument** under the seven abstractions). Four architectures, one name, zero cross-citations. The impact-analytic point that motivates this whole survey: **the paradigm choice decides what a "conversation kernel" IS, upstream of any engineering** — which is why this document surveys paradigm space first and only then projects impacts.

### 1.3 The reference frame (minimal, for impact analysis only)

The brief says set the project aside; an impact analysis still needs a reference frame, so it is restated in its minimal form and then quarantined:

1. **Shipping track**: seven essence-enumerated typed abstractions (Relation, Estimate, Perception, Feedback, Closure, Breakdown, Actor) compiled through a denotation pipeline (channel x form).
2. **Derivation track**: an append-only intent log, causal cuts, tiered joins, an attention-economy ledger (INITIATIVE/SURPRISE debits).
3. **The conversation-kernel spike** (`conv/`, zero-dep C17, ~1,300 lines): T1 instant coherence (a turn commits atomically; half-applied worlds are unrepresentable), T2 glitch-free propagation (each derived value recomputes at most once per turn, in dependency-level order), T3 repair as a protocol move (offer -> uptake -> agree/contest -> repair; Breakdown is a derived state with no setter).

Nothing in the following sections treats these three tracks as the standard to beat — they are the point every paradigm is projected through.

---

## 2. The coordinate system (built from zero, not inherited)

Reading ~50 sources across six clusters, every engineering paradigm turns out to be a bundle of default answers to seven structural questions. The coordinate system below was derived from the survey, not imported from the repo's registry:

| # | Question | The main default answers found on the open web |
|---|----------|--------------------------------------------------|
| Q1 | **Where does state live?** | one model value (Elm) / append-only log (event sourcing, Datomic) / an image (Lisp machines) / the model's context window (LLM OS, MemGPT) / mutable cells + formulas (spreadsheet) / the conversation record (wiki, notebooks) |
| Q2 | **Who owns control flow?** | the caller (imperative) / the scheduler (blackboard, actor) / the data itself (dataflow, differential dataflow) / dependency order (glitch-free propagation) / the model (agents) / nobody — volunteers (blackboard, tuple spaces) |
| Q3 | **What is the unit of composition?** | function (FP) / object+message (Smalltalk) / relation (Datalog, miniKanren) / event (sourcing) / patch (Darcs, Pijul) / note (Zettelkasten) / card (HyperCard) / cell (notebooks) / agent+handoff (OpenAI) / turn (this repo) |
| Q4 | **How is time modeled?** | ignored (in-place mutation) / ticks (the derivation track today) / epochs + cache prefixes (context engineering, Manus) / valid-time intervals (Zep) / patch sequences (Darcs) / no-time (pure functions) |
| Q5 | **Who may change what?** (permission) | types (type-driven) / unforgeable references (object-capability, E) / guardrails (OpenAI Agents SDK) / registration tables (CVM) / anyone — malleability first (wiki, Webstrates) |
| Q6 | **How does the system perceive itself?** | it cannot (C) / a reflective tower (3-Lisp) / a metaobject layer (MOP) / a blackboard of partial hypotheses (Hearsay-II) / a trace (event sourcing, LangGraph time travel) / a mapping table (`cnv.h`) |
| Q7 | **Through what channel does a human perceive change?** (the interactive axis) | pixels (GUI) / the record itself (wiki, notebooks) / notation (APL) / the conversation (this repo's thesis) |

**The claim this coordinate system licenses**: paradigm choice is not a religion conversion but a **default-assignment over seven questions**. The current project's assignment (Q1 log, Q2 kernel-owned turn cycle, Q3 typed abstraction, Q4 log ticks + cuts, Q5 gates + registration, Q6 mapping table + suites, Q7 conversation) is one point in this seven-space — defensible, but not privileged. Sections 3–4 survey how the other points in the space would re-project the project; section 6 asks which reallocations are worth testing.

---

## 3. The survey — six clusters, ~50 finds

> Citation tags: **[fetched]** = page fetched and read this pass (or by the cluster-F research agent, marked as such); **[search-hit]** = URL and claim verified via search-result content only; **[unverified-book]** = classic print text, cited by author/title/year with an online exegesis. Quotes are verbatim only from [fetched] content (search-result excerpts count as retrieved content; see the honesty ledger, §3.0).

### 3.0 Method and the honesty ledger

- **Channels used**: general web search; arXiv abstracts; ACM DL landing pages; university-hosted paper PDFs (CMU, MIT CSAIL, Erlang, Stanford, IU, UNC, TU/e); personal sites (dreamsongs.com, frankmcsherry.org, donellameadows.org, hyperland.com, lamport's azure site, worrydream mirror); GitHub (transcripts, papers, READMEs); patent databases (Google Patents); vendor engineering blogs (Anthropic x2, Manus, Letta, Vercel, Datomic, Pijul); Wikipedia; and one Chinese-language channel hit (a 2024 Alan Kay long-form essay, §3-D).
- **Tooling and failures, honestly**: the cluster-F (LLM-era) research was executed by a research subagent whose fetches are marked; five other subagent dispatches failed with infrastructure timeouts, so clusters A–E were searched directly in-session. The per-conversation web-tool budget closed after six verification fetches; quotes for clusters A–E are therefore taken from search-result excerpts (retrieved content, marked per item) rather than full-page fetches. No quote below was written from memory alone.
- **The exclusion rule**: lineages already registered by the repo's three previous passes (Pask, Powers, synchronous languages, FrTime, Adapton/Mokhov basics, conversation analysis, Clark, Habermas, Luhmann-as-communication, Horvitz, session types, lenses, ADICO, local-first basics, MCP-as-protocol, Nielsen, Licklider/Taylor, direct manipulation, speech acts) are cited only when a THIS-pass source reframes them — not re-litigated.

### 3.A Cluster A — computation and notation paradigms

**The cluster's one-line thesis**: what a paradigm takes as the unit of thought (a model value, a relation, a formula, a symbol, a type) decides what the whole engine looks like before any engineering begins.

#### A1. The Elm Architecture — all state is one value

- **Source**: Evan Czaplicki, "Elm: Concurrent FRP for Functional GUIs" (Harvard senior thesis, 2012), [elm-lang.org/assets/papers/concurrent-frp.pdf](https://elm-lang.org/assets/papers/concurrent-frp.pdf) [search-hit]; the pattern as catalogued: "A single immutable model, a view derived purely from it, and an update function that produces the next model from a message" ([archpatterns.io MVU entry](https://archpatterns.io/patterns/mvu) [search-hit]).
- **Core claim**: a UI world where ALL application state is one immutable value, the view is a pure function of it, and every change flows through one update function — total predictability by construction.
- **The project under this paradigm**:
  - The seven abstractions disappear as FIRST-class things: they become the update function's internal vocabulary. What survives as API is `update : Model -> Msg -> Model` — the channelxform matrix becomes a compiler behind one signature.
  - T1 becomes trivial (a new model value IS an atomic world) but T2 becomes IMPOSSIBLE to state: there is no declared dependency structure, so "recompute at most once per turn, in dependency-level order" degenerates to full-model recompute or a virtual-DOM diff — Elm's own answer — which is a rendering answer, not a propagation answer.
  - The intent log would still exist (time-travel debuggers are the Elm world's own killer feature), but cuts and tiered joins are app-side re-implementations, not substrate.
  - The attention ledger has no home: one Msg type cannot price surprises per abstraction.
- **Eye-opener**: the architecture's entire guarantee flows from ONE decision — where state lives (Q1) — and everything else (the famous "no runtime exceptions" record) is downstream marketing of that decision.
- **Tension**: it dissolves the turn (a Msg IS a turn) and thereby loses batch visibility semantics — the EAGER degenerate case is the only case.

#### A2. Datomic/Datalog — the database with time built in

- **Source**: [datomic.com](https://www.datomic.com) [search-hit]: "Datomic is the free database built on immutable values, designed for a complete audit trail and queries over any past state"; Rich Hickey, "The Database as a Value" (Datomic talks, [docs.datomic.com/resources/videos.html](https://docs.datomic.com/resources/videos.html) [search-hit]).
- **Core claim**: store atomic, immutable facts; derive everything — schema, queries, "current" state, history — via Datalog; time is not a column, it is the structure.
- **The project under this paradigm**:
  - The intent log becomes a Datomic-style store of `(word, attribute, value, transaction)` facts; the append-only discipline is already the Datomic shape — but causal cuts become transaction IDs and tiered joins become Datalog queries with explicit time bounds ("the join AS OF cut C").
  - The seven abstractions become **entity types + Datalog relations**; Relation (ironically the most abstract of the seven) becomes the literal primitive and the other six become views over it.
  - T1 = transaction atomicity (a well-solved theorem you import rather than prove); T2 = query + materialized-view maintenance, i.e., incremental view maintenance becomes the substrate's job.
  - The kernel shrinks to a schema + a query planner; `conv/`'s 1,300 lines would mostly be re-homed as "the Datomic-shaped part plus protocols."
  - Cost: a query planner's opacity replaces the header-readable dependency graph — the mapping table argument ("who derives what") moves from `cnv.h` into evaluation order nobody reads.
- **Eye-opener**: the derivation track's log+cut+join machinery is an ad-hoc re-derivation of a 40-year-old data model — and the honest impact statement is that Datomic's "queries over any past state" is exactly PROV/replay, but the seven abstractions prevent full absorption: they add TYPES over the fact soup.
- **Tension**: with facts as the unit (Q3), meaning migrates from values (the seven) into query-time interpretation — negotiability of meaning (uptake/repair) becomes un-stateable inside the data model.

#### A3. miniKanren — relations that run backwards

- **Source**: William E. Byrd, "Relational Programming in miniKanren: Techniques, Applications, and Implementations" (PhD dissertation, Indiana University, 2009), [scholarworks.iu.edu PDF](https://scholarworks.iu.edu/dspace/bitstreams/27f1ebb8-5114-4fa5-b598-dcfaddfd6af5/download) [search-hit]; miniKanren workshop lineage incl. "A Unified Approach to Solving Seven Programming Problems" [search-hit].
- **Core claim**: write programs as relations over logic variables; because there is no privileged direction, the same program can be run forwards (compute), backwards (generate inputs), or sideways (check consistency).
- **The project under this paradigm**:
  - The uptake protocol becomes relational: "which words W and uptakes U satisfy the demonstrated-agreement relation?" — T3's teach-back stops being an equality check and becomes a search over admissible interpretations of the demonstration.
  - The denotation pipeline's big idea inverts: instead of compiling intent -> form (one direction), the seven abstractions become one relation with many modes — compile mode, replay mode (undo = run the relation backwards), and affordance-inference mode (given a partially applied form, WHICH intents could complete it).
  - Undo/redo machinery (ADR-0029's redo-as-reverse-read) becomes a special case of relational querying — no separate mechanism.
  - Cost: the paradigm's engine is a search with unpredictable cost; a UI substrate's frame budget cannot be stated as a theorem (this is why the synchronous languages chose the opposite).
- **Eye-opener**: affordance hints + undo-via-graph + replay are three projections of ONE relational substrate the repo currently implements as three features.
- **Tension**: relational search erases the turn's "exactly once" — a relation is re-run, not committed; T1 has no native statement.

#### A4. "Out of the Tar Pit" — essential state vs. accidental state

- **Source**: Ben Moseley & Peter Marks, "Out of the Tar Pit" (2006), [curtclifton.net/papers/MoseleyMarks06a.pdf](https://curtclifton.net/papers/MoseleyMarks06a.pdf) [search-hit]; summary at [recurse.com](https://www.recurse.com/blog/51-paper-of-the-week-out-of-the-tar-pit) [search-hit]: complexity's biggest cause is mutable state; the paper's program is Functional Relational Programming — mutable state minimized to an essential core, everything else derived.
- **Core claim**: classify state as essential (the business needs it) vs. accidental (the program's shape created it); the paradigm keeps the essential core and derives the rest.
- **The project under this paradigm**:
  - The derivation track IS this program already (intent log = essential state; everything derived); the impact statement is a REFRAMING of existing structure, with one sharp addition: the paper would classify the seven abstractions' TYPE SYSTEM as either essential vocabulary or accidental scaffolding — a classification the repo's own essence-check machinery gestures at but never states.
  - The attention ledger becomes essential state (it IS the economics); the derived estimates become accidental-but-derivable.
  - T2 becomes the paper's thesis in miniature: derived state has no independent update path, therefore no glitch class.
  - The EAGER degenerate case (kept, tested, asserted to tear) is exactly the paper's "accidental complexity made visible" — the repo already holds the paradigm's proof device.
- **Eye-opener**: the paper offers an AUDIT PROCEDURE this survey endorses verbatim — go abstraction by abstraction and ask "essential or derivable?" — an audit that would either generate the mapping table's missing economy argument or kill it.
- **Tension**: the paper's radical wing (all state should be relational + immutable) conflicts with the conversation thesis — uptake/repair is precisely the negotiation of meaning that pure data cannot host.

#### A5. The spreadsheet paradigm — the most successful reactive system ever shipped

- **Source**: Simon Peyton Jones, Alan Blackwell & Margaret Burnett, "A user-centred approach to functions in Excel" (ICFP 2003) [search-hit — canonical landing at Microsoft Research]; the FlashFill industrial descendant: "FlashFill — a system for automatic synthesis of string transformation scripts in spreadsheets... incorporated in Microsoft Excel 2013" ([Polozov & Gulwani-line, EPFL SYNTH 2016](https://formal.epfl.ch/synt/2016/papers/paper07.pdf) [search-hit]).
- **Core claim**: the spreadsheet is the world's largest deployed end-user reactive engine — dependency-ordered recomputation, incremental to the touched region, with a notation (the formula) every non-programmer reads; the research line (Peyton Jones/Blackwell/Burnett -> FlashFill) systematically upgrades the notation instead of replacing it.
- **The project under this paradigm**:
  - The seven abstractions become CELL FAMILIES with typed formulas; derived estimates are literally spreadsheets; the propagation engine is the recalc engine (topological, incremental, exactly T2's shape).
  - T1 becomes "recalc at commit" — spreadsheets solve coherence by whole-sheet transaction; but the paradigm's classic hazard (reading a half-recalced sheet) is the exact tearing the turn removes, invisible in spreadsheet terms because the notation hides it.
  - The channelxform matrix becomes a formula palette; a11y announcements become screen-reader cells.
  - The paradigm's killer feature becomes available: USER-AUTHORED derived values (users write their own dependent cells/views over the substrate) — which the current API forbids (derived estimates are compiled, not user-writable).
- **Eye-opener**: FlashFill adds a relational kicker — the user demonstrates examples and the system GENERALIZES the formula; the uptake protocol (understanding as demonstrated example) has a 20-year-old industrial proof that generalization-from-demonstration compiles.
- **Tension**: spreadsheets have no protocol — no offer/uptake/repair; the cell that mis-predicts just shows #REF!; negotiability of meaning is out of the paradigm's scope.

#### A6. Iverson — notation as a tool of thought

- **Source**: Kenneth E. Iverson, "Notation as a Tool of Thought" (1979 Turing Award lecture; CACM 23(8), 1980), [eecg.utoronto.ca PDF](https://www.eecg.utoronto.ca/~jzhu/csc326/readings/iverson.pdf) [search-hit] — the criteria list retrieved verbatim includes "Ability to subordinate detail. Economy. Amenability to formal proofs."
- **Core claim**: notation is not a vehicle for expressing already-formed thought but an instrument that CONSTITUTES what thought can be; APL's density is the feature, not the cost.
- **The project under this paradigm**:
  - The seven abstractions are already a NOTATION claim in Iverson's sense — typed words with subordination of detail; the impact is an evaluation rubric, not an architecture: the API audit's compression metric IS Iverson's "economy" criterion applied to API text.
  - The turn protocol (offer -> uptake -> agree/contest -> repair) could be notated — a compact protocol calculus in which corpus patterns are written as one line, giving the promotion criterion (b) test ("re-expresses over turns with less code") an Iverson-grade measuring stick.
  - The cost is APL's cost: notation density becomes a COMMUNITY skill, and the corpus-first form's accessibility bet (readable by app developers, not kernel adepts) is directly contradicted.
- **Eye-opener**: "economy" as a criterion pairs the compression metric with the code-economy criterion (criterion b) — the repo already runs two Iverson metrics without naming the lineage.
- **Tension**: notation-first thinking contradicts the gates-first doc culture — notation communities self-standardize, gated communities standardize by review.

#### A7. Type-driven development — the type as a plan, and "Programming as Conversation"

- **Source**: Edwin Brady, Type-Driven Development with Idris (Manning, 2017), [livebook chapter 1](https://livebook.manning.com/book/type-driven-development-with-idris/chapter-1/ch01table03) [retrieved excerpt]; the Idris home page [idris-lang.org](https://www.idris-lang.org/) [retrieved excerpt]: "In type-driven development, types are tools for constructing programs. We treat the type as the plan for a program, and use the compiler and type checker as our assistant" — and the EPSRC grant list on that page includes a project literally titled **"Programming as Conversation: Type-Driven Development in Action"**.
- **Core claim**: write the type first; the type is a plan the checker helps complete; the more expressive the type, the more of the program is written before it is written.
- **The project under this paradigm**:
  - The uptake protocol becomes a TYPE: `OFFER : type` / `UPTAKE : OFFER -> type` — agreement becomes typechecking, contest becomes a type error, repair becomes guided type refinement; T3's state machine becomes a dependent-type state machine (exactly the "state machines: verifying protocols in types" chapter of Brady's book).
  - The seven abstractions' type discipline upgrades from typed values to type-LEVEL protocols — the denotation pipeline gains a proof-carrying form.
  - In C17 none of this is literally available — the impact lands as CONTRACT COMMENTS + test-generated types (the suites as type substitutes), or as a separate Idris/Coq spec layer compiling to test vectors.
  - The remarkable resonance: the Idris community's own flagship grant names programming as conversation — an external, independent convergence of type theory and the conversation frame that neither cites the other.
- **Eye-opener**: "programming as conversation" is not this repo's private metaphor — it is a live EPSRC-funded research program in dependent types; the uptake protocol could be its C-shaped exhibit.
- **Tension**: dependent types check the INNER loop only — the human side of the outer loop (grader of uptake) has no typeable counterpart; over-typing risks the "type as law" mistake repair exists to undo.

**Cluster A message**: what the unit of thought is (value / fact / relation / formula / symbol / type) decides what survives contact with scale: Elm dissolves the turn, Datomic absorbs the log, miniKanren absorbs undo and affordance-inference, spreadsheets absorb T2 and add user-authorship, Iverson prices it all in economy, and the type-driven line independently names itself "programming as conversation."

### 3.B Cluster B — systems, state, and correctness paradigms

**The cluster's one-line thesis**: the systems tradition has already run the experiments this repo is designing instruments for — log-as-truth (event sourcing), coordinated incremental recomputation (differential dataflow), fault-trees (OTP), opportunistic coordination (blackboards), no-world-model layering (subsumption), and kernels taken literally (µ-kernel, seL4).

#### B1. Event sourcing + "turning the database inside-out" — the log is the system

- **Source**: Martin Fowler, "Event Sourcing" (bliki, 2005) [search-hit — martinfowler.com/eaaDev/EventSourcing.html]; Martin Kleppmann's program: "Martin's core idea of 'turning the database inside-out' is to work with this log of events directly" ([SoftwareMill blog treatment](https://blog.softwaremill.com/3-reasons-to-adopt-event-sourcing-89cb855453f6) [search-hit]); Jay Kreps, "The Log: What it is and how it impacts data-intensive systems" and "Turning the database inside-out" (2014–15) [search-hit, canonical confluent/blog lineage via search].
- **Core claim**: make the append-only event log the system of record; derive every view, index, and "current state" from it; internalize the DB's own machinery (log, index, materialized views) as application-level components.
- **The project under this paradigm**:
  - The derivation track is already here (the log IS the intent-flow); the impact is on the OTHER two tracks: the shipping engine's per-write push becomes inadmissible (the paradigm's rule: nobody writes to views), and `conv/` re-homes as the log's COMMIT PROTOCOL rather than a parallel track.
  - Undo/redo, PROV, time travel stop being features and become read paths (fold the log to any cut) — the repo's replay machinery is the paradigm's stock-in-trade.
  - The causal cut becomes the paradigm's central object (a "point-in-time query" boundary); tiered joins become deterministic view builds.
  - The attention ledger becomes the one genuinely novel element under this paradigm — stock event sourcing prices nothing; the ledger's INITIATIVE/SURPRISE debits are a strict addition.
- **Eye-opener**: Kleppmann's line of descent matters — a UI engine whose substrate claims conversation-grade coherence needs exactly the machinery the data-infra world built for a different reason (replication); the two traditions share the log and split on the protocol (databases assume no negotiation).
- **Tension**: the paradigm has NO outer loop — events are facts, not offers; uptake/repair has no home in a world where the log is already truth.

#### B2. Differential dataflow — coordinated incremental computation at scale

- **Source**: Frank McSherry et al., "Differential Dataflow" (CIDR 2013), [cidrdb.org PDF](https://www.cidrdb.org/cidr2013/Papers/CIDR13_Paper111.pdf) [search-hit] — "This paper introduces differential computation, a new approach that generalizes traditional models of incremental computation"; McSherry's blog: "Differential dataflow is an approach to doing incremental data-parallel computation that several of us introduced at CIDR 2013" ([frankmcsherry.org](http://www.frankmcsherry.org/differential/dataflow/2015/04/07/differential.html) [search-hit]); the timely-dataflow book ([timelydataflow.github.io](https://timelydataflow.github.io/differential-dataflow) [search-hit]).
- **Core claim**: generalize incremental computation to nested iteration (fixpoints) with partially ordered time; every collection is maintained as differences, every update re-derives exactly the affected region — glitch-freedom by construction, at datacenter scale.
- **The project under this paradigm**:
  - T2 becomes a theorem this paradigm already proved at scale, WITH the exact shape the repo re-derives: partially ordered time = causal cuts; difference maintenance = change-driven memoization; arrangement sharing = the shipping engine's subscription machinery.
  - The propagation engine could be re-homed as "a differential dataflow of 64-word arenas" — the honest impact is that `conv/`'s T2 claim is a toy-sized special case of a 12-year-old research line the registry already half-admits (Acar/Mokhov rows).
  - The addition this repo would make: PERCEPTION channels that fire at most once per turn — differential dataflow maintains collections, it does not notify observers with conversational semantics.
  - Failure modes migrate: the paradigm's (tardy updates, worker skew) replace the current engine's (tearing, diamond double-fires).
- **Eye-opener**: the LLM-era cluster (below) independently re-arrives here — Manus's KV-cache economics IS difference-maintenance economics (cache prefix = shared arrangement); two traditions, one invariant: preserve reusable structure.
- **Tension**: coordinated time wants a dataflow graph, not a conversation — initiative has no schedule under partial order except "the data decides."

#### B3. Erlang/OTP — reliability as supervision, errors as protocol

- **Source**: Joe Armstrong, "Making reliable distributed systems in the presence of software errors" (PhD thesis, KTH, 2003), [erlang.org/download/armstrong_thesis_2003.pdf](https://erlang.org/download/armstrong_thesis_2003.pdf) [search-hit] — retrieved excerpt: "The central problem addressed by this thesis is the problem of constructing reliable systems from programs which may themselves contain errors."
- **Core claim**: reliable systems are built by isolating state in processes (actors), letting faulty processes CRASH instead of limping, and organizing recovery in supervision trees — error handling as architecture, not as code.
- **The project under this paradigm**:
  - Each abstraction instance becomes an actor with a mailbox; the propagation engine becomes message-passing between actors, and dependency-level ordering becomes per-actor FIFO discipline plus protocol.
  - T3 splits: the uptake protocol (a repair MOVE inside a conversation) vs the supervision tree (a repair LAYER above all conversations) — the repo's CA-vs-OTP contradiction (self-repair first vs let-it-crash) is exactly the paradigm's central fork; the web excavation registered it as open, and this pass adds Armstrong's answer: both, at different layers.
  - Breakdown (the derived state) gains a supervisor-side twin: the "restart" is a protocol move with a reason code, making `cnv_breakdown_count()` the child's bookkeeping and the supervisor's ledger the parent's.
  - In C17 with no processes, the impact lands as a single-threaded actor discipline (state machines + message queues) — heavier machinery for one conversation, worth it only multi-conversation.
- **Eye-opener**: Armstrong's thesis pre-states the promotion-criteria logic — build the instrument, measure the failure, THEN generalize the mechanism; "let it crash" is an argument for keeping the EAGER degenerate case forever.
- **Tension**: OTP's repair is AMNESIC (restart loses history); a conversation kernel's repair is MNEMONIC (the contested position is remembered) — restore vs repair is a real paradigm fork, not a detail.

#### B4. The blackboard (Hearsay-II) — opportunistic coordination on a shared evolving record

- **Source**: Erman, Hayes-Roth, Lesser & Reddy, "The Hearsay-II speech-understanding system" (ACM Computing Surveys, 1980) [search-hit — canonical ACM DL entry]; origin note via [tcl-lang wiki's Blackboard Systems page](https://wiki.tcl-lang.org/page/Blackboard+Systems) [search-hit]: "The original blackboard system was developed for the Hearsay-II speech understanding system"; modern revival: Salemi et al., "LLM-Based Multi-Agent Blackboard System" (arXiv 2510.01285, 2025) [fetched by research agent].
- **Core claim**: independent knowledge sources watch a shared "blackboard" of partial hypotheses; each opportunistically self-activates when it can improve the board; control is emergent (heuristic scheduling) rather than planned — coherence emerges from the board, not from a central plan.
- **The project under this paradigm**:
  - The intent log BECOMES the blackboard: intent records are board entries; tools/agents (or even perceptions) are knowledge sources that volunteer; the turn cycle becomes the scheduler of volunteer activations.
  - T2's "dependency-level order" becomes a heuristic scheduling preference — demoted from theorem to policy, which is precisely the trade the paradigm demands: emergent competence vs provable ordering.
  - T3 becomes board negotiation: offers are entries with validity claims; repair is any volunteer's overwrite with provenance — the uptake protocol survives but becomes many-party.
  - The attention ledger becomes the blackboard agenda (Hearsay-II's own word) — the scheduling economics the 1970s line already theorized.
  - Cost: starvation, thrash, non-determinism — the classic blackboard failure modes, all fatal to a UI frame budget.
- **Eye-opener**: the 2025 revival (Salemi et al.) re-derives the board for exactly the reason this repo should watch: "a central agent posts requests to a shared blackboard, and autonomous subordinate agents... volunteer to respond based on their capabilities" — dropping the need for an orchestrator to know every specialist's skills.
- **Tension**: volunteering replaces dependency order — exactly what T2 stakes its truth on; the blackboard is the strongest paradigm in the survey for multi-agent scale and the most direct negation of the kernel's single-writer C17 discipline.

#### B5. Subsumption (Brooks) — competence without a world model

- **Source**: Rodney Brooks, "A Robust Layered Control System for a Mobile Robot" (1986); "Intelligence without representation" (1991), [people.csail.mit.edu/brooks/papers/representation.pdf](https://people.csail.mit.edu/brooks/papers/representation.pdf) [search-hit — retrieved excerpt via a 2025 analysis paper]: "There is no central model maintained of the world"; the MDPI historical perspective on the same line [search-hit].
- **Core claim**: build intelligence as LAYERS of running behavior, each complete and coupled perception-to-action, higher layers subsuming (not commanding) lower ones; no central world model, no central control.
- **The project under this paradigm**:
  - The seven abstractions' layered pipeline becomes layer STACKS: continuous control (pointer tracking, animation) in inner layers with no typed vocabulary, discrete typed utterances only at the top — which is exactly the continuous-intent layering the registry already holds (Powers row); impact: the derivation track would DERIVE the layering rather than register it as a speculation.
  - The turn collapses: each layer "turns" at its own rate; instant coherence re-emerges as per-layer synchronous instants (the synchronous-languages row) — a layered turn, not one turn.
  - The kernel becomes a very thin subsumation rule-set; the seven become behaviors.
  - Cost: composition is emergent and hard to audit — the antithesis of the mapping table's one-page derivability.
- **Eye-opener**: Brooks supplies the EMBODIMENT fork (D1's deferral) with an actual architecture: the plant side is a layer with its own competence, not a missing abstraction — the deferral becomes a DESIGN, not a gap.
- **Tension**: subsumption denies the shared record (the log) any constitutive role — the derivation track would not exist under this paradigm; behavior is, records aren't.

#### B6. Linda / tuple spaces — generative communication

- **Source**: David Gelernter, "Generative communication in Linda" (TOPLAS 7(1), 1985), [dl.acm.org/doi/10.1145/2363.2433](https://dl.acm.org/doi/10.1145/2363.2433) [search-hit — retrieved abstract: "Generative communication is the basis of a new distributed programming language"]; [UCSD course PDF](http://cseweb.ucsd.edu/groups/csag/html/teaching/cse291s03/Readings/p80-gelernter.pdf) [search-hit]: "The abstract computation environment called 'tuple space' is the basis of Linda's model of communication."
- **Core claim**: processes communicate by writing and reading TUPLES to/from a shared space; the tuple outlives the writer — communication decoupled in time and space ("generative": the data itself activates patterns).
- **The project under this paradigm**:
  - The intent log becomes tuple space: intents persist and any consumer (perception channel, join, agent) `rd`s/`in`s them; "generative" is the right word for intent-as-boundary-object already registered.
  - Perceptions become tuple-consuming processes — a cleaner async story than the shipping engine's observer lists; the T1 theorem becomes "no consumer observes a partial tuple," which tuples give for free, plus atomicity of `out`.
  - The turn becomes an anti-tuple discipline (transactions over the space) — the paradigm has NO native notion of atomic multi-tuple visibility; T1 is again this paradigm's missing joint.
- **Eye-opener**: generativity names the D1-adjacent intuition this repo keeps circling — communication as the creation of persistent structure — without any conversation commitment.
- **Tension**: tuple spaces are conversation-free coordination; stigmergy (already registered) is their colony-grade cousin — coordination WITHOUT communication is the exact opposite pole of the thesis.

#### B7. Data-oriented design + ECS — layout is the paradigm

- **Source**: Mike Acton, "Data-Oriented Design and C++" (CppCon 2014), [cppcon.org/2014/07](https://cppcon.org/2014/07) [search-hit — retrieved excerpt: "The transformation of data is the only..."]; [GitHub CppCon 2014 slides](https://github.com/CppCon/CppCon2014/blob/master/Presentations/Data-Oriented%20Design%20and%20C%2B%2B/Data-Oriented%20Design%20and%20C%2B%2B%20-%20Mike%20Acton%20-%20CppCon%202014.pptx) [search-hit]; the ECS FAQ line (Sander Mertens) [search-hit].
- **Core claim**: stop organizing code around concepts; organize it around the actual transformation of data in memory; where data lives (Q1, at cache granularity) is the primary design decision; behavior is a side effect of layout.
- **The project under this paradigm**:
  - The seven abstractions as TYPED VALUES already flirt with this (fixed arenas, integer-only, no allocation — `conv/` IS data-oriented); the full paradigm would re-type them as components in pools: Estimate as a column, Relation as an adjacency structure, join loops over packed ranges.
  - T2's propagation becomes a topological sweep over packed indices — the SAME theorem, an order of magnitude closer to the metal.
  - The impact is mostly POSITIVE for this repo (the C17/zero-dep discipline is pre-aligned), with one genuine re-orientation: the paradigm prices every abstraction by BYTES MOVED, which would re-order the seven by weight and possibly demote the light-traffic ones.
- **Eye-opener**: the paradigm's brutal honesty — "if you don't understand the data, you don't understand the problem" — argues the mapping table should carry a byte-count column; derivability claims become measurable as data movement.
- **Tension**: DOD has no semantics — nothing to say about uptake, offers, or meaning; it is the inner-inner loop's paradigm and refuses every outer-loop question.

#### B8. Microkernels + seL4 — the metaphor taken literally

- **Source**: Jochen Liedtke, "On µ-Kernel Construction" (SOSP 1995), [cs.fsu.edu PDF](https://www.cs.fsu.edu/~awang/courses/cop5611_s2026/microkernel.pdf) [search-hit]; Margo Seltzer's course notes on the paper [search-hit — retrieved excerpt: "Only put in the kernel that which, if moved outside the kernel, would prevent functionality"]; Klein et al., "seL4: Formal Verification of an OS Kernel" (SOSP 2009), [sigops.org PDF](https://www.sigops.org/s/conferences/sosp/2009/papers/klein-sosp09.pdf) [search-hit].
- **Core claim**: a µ-kernel keeps ONLY what cannot live outside (address spaces, threads, IPC, unique IDs) and pushes everything else to user space; seL4 then proves that tiny kernel correct down to the C implementation.
- **The project under this paradigm**:
  - The name "kernel" gets audited by the paradigm's own criterion: what in `conv/` could NOT live outside? The turn cycle + the protocol's state machine + the level-ordered propagation are load-bearing; the ledger, the arenas, the log format are arguably services. The paradigm FORCES a minimality argument the repo has not yet written.
  - IPC-as-universal-operation maps onto uptake: a "message" (IPC) is the only thing the kernel does — the uptake protocol becomes THE kernel API, with the seven abstractions as user-space services.
  - seL4's lesson prices the promotion path: a kernel claim without verification remains a prototype claim; the repo's falsifier suites are the C17-scale version of the seL4 proof discipline.
  - Cost: Liedtke's honesty — µ-kernels were slow until L3/L4 made the IPC path fast; the turn cycle has a hot path and the paradigm insists it be designed, not just proven.
- **Eye-opener**: Liedtke's criterion is the sharpest knife this survey found for the project's self-definition: "keep inside only what cannot exist outside" would immediately adjudicate every future "should this live in the kernel" argument (a criterion the ADR template lacks).
- **Tension**: an OS kernel's callers are adversarial strangers; a conversation kernel's parties are cooperating meaning-negotiators — the security model (isolation) vs the protocol model (uptake) is the deepest fork in the survey.

#### B9. Formal methods as engineering paradigm — write the spec first, or you don't know what you built

- **Source**: Leslie Lamport, Specifying Systems: The TLA+ Language and Tools for Hardware and Software Engineers (2002), [lamport.azurewebsites.net/tla/book-21-07-04.pdf](https://lamport.azurewebsites.net/tla/book-21-07-04.pdf) [search-hit — retrieved front matter, epigraph]: "Writing is nature's way of letting you know how sloppy your thinking is. — Guindon"; QuickCheck/property-based-testing line [search-hit].
- **Core claim**: a spec is not documentation but a THINKING instrument; writing the system's behavior as a precise state machine (TLA+) exposes the sloppiness code hides; testing then checks the implementation against the written theory.
- **The project under this paradigm**:
  - The ADR discipline is already a prose-grade version (refutation criteria, essence checks, falsifiers); the impact is UPGRADING the turn/uptake claims from test-suite-encoded theorems to written PLUSCAL/TLA+ state machines — the same three theorems, in a language a model checker can exhaust.
  - The uptake protocol's edge cases (mid-turn policy switch, tolerance-bearing claims — both in `conv/`'s known issues) become TLC-found, not hand-found.
  - The mapping table's derivation claim (criterion b) gains a checkable form: "pattern re-expresses with less code" becomes a refinement relation, checkable mechanically.
- **Eye-opener**: Lamport's Guindon epigraph is the paradigm's whole argument in one line, and it is aimed at THIS repo's strongest habit: the gates discipline assumes writing disciplines thought — TLA+ simply agrees and then RUNS the writing.
- **Tension**: specs freeze behavior; the conversation thesis holds that behavior is NEGOTIATED (uptake) — a spec'd protocol can state the offer/repair grammar but cannot state what an uptake means; the paradigm prices the grammar, the repo prices the meaning.

**Cluster B message**: the systems tradition has theorems where this repo has claims (differential dataflow owns T2 at scale; event sourcing owns the log; supervision owns layered repair; µ-kernel owns the "what is a kernel" audit; TLA+ owns the writing instrument) — and every one of them prices the same missing joint: none has a protocol for negotiating what a record MEANS.

### 3.C Cluster C — objects, live images, reflection, and capability paradigms

**The cluster's one-line thesis**: the personal-computing tradition bet everything on systems that are ALIVE — running, inspectable, editable mid-flight, and secured by what you hold rather than who you are — and every element of that bet is a direct impact lever on a kernel-shaped project.

#### C1. Smalltalk — the big idea is messaging

- **Source**: Alan Kay, "The Early History of Smalltalk" (HOPL-II, 1993) [search-hit — canonical ACM entry]; the famous late-1990s email summary on Stack Overflow ("Alan Kay: 'The Big Idea is Messaging'") [search-hit] and [blakecrosley.com treatment](https://blakecrosley.com/blog/engineering-philosophy-alan-kay/) [search-hit — retrieved excerpt]: "The big idea is messaging, not objects. Kay regretted coining 'objects' because it points people at classes and inheritance — the lesser idea."; the STEPS proposal (2006, below) in Kay's own words: "an enormous over-focus on objects and an under-focus on messaging... most so-called object-oriented languages don't really use the looser coupling the messaging [affords], but instead use the much tighter 'gear meshing' of procedure calls — this hurts scalability and interoperability."
- **Core claim**: objects are not data+methods; the unit is the MESSAGE — late-bound, loosely coupled, the receiver decides; the object is only what answers.
- **The project under this paradigm**:
  - The seven abstractions keep their names but change their nature: they become message CATEGORIES, not typed values — the denotation pipeline becomes a message registry; compile-time type checking demotes to runtime message dispatch.
  - The uptake protocol becomes literally the primitive: an offer IS a message whose interpretation the receiver negotiates — T3 stops being a derived mechanism and becomes the paradigm's ground fact.
  - T1/T2 lose their theorems: messaging is asynchronous by nature; atomic multi-message visibility is again a protocol bolted on top.
  - The C17 zero-dep discipline survives (message passing is cheap to model in C), but the header mapping table becomes a message vocabulary table.
- **Eye-opener**: Kay's 2006 confession indicts the industry's OOP as "gear meshing" — the same indictment the paradigm archaeology levels at mainstream UI libraries (procedure-call APIs); the two critiques are the SAME critique, arriving from 1968 and from 2026.
- **Tension**: messaging makes the turn a scheduling accident, not a commit — coherent turns require exactly the discipline messaging's looseness removes.

#### C2. Self + morphic — the running system as the direct-manipulation object

- **Source**: David Ungar & Randall B. Smith, "Self: The Power of Simplicity" (OOPSLA 1987), [bibliography.selflanguage.org PDF](https://bibliography.selflanguage.org/_static/self-power.pdf) [search-hit]; the follow-on line "Programming as an Experience" (Smith, Maloney, Ungar et al., SLS94) [search-hit]; the morphic directness line [search-hit].
- **Core claim**: prototypes instead of classes; and above all: the running world is directly manipulable — you grab the live object, not a representation; programming becomes an experience of the system's live state.
- **The project under this paradigm**:
  - The channelxform matrix becomes the palette of a live object world: every rendered form is a live object you can grab, and grabbing IS the edit (the form is not compiled FROM state, it IS state).
  - The denotation pipeline inverts: instead of intent -> form, the form is primary and intent is its EXPLANATION — undo/PROV machinery becomes object history, and the intent log becomes an inspector's view.
  - The T1 theorem becomes trivial locally (one object, one edit) and unstateable globally (multi-object edits) — the same joint, reached from the opposite side.
  - Liveness (Tanimoto's scale, registered) becomes the paradigm's DEFAULT, not a measured aspiration: the E-series residency leg would be measuring what Self assumed.
- **Eye-opener**: Self's "programming as an experience" is the strongest single external support for the residency-leg's design (liveness as a residency measurement) — the paradigm says the METRIC is the product.
- **Tension**: a directly-manipulated live world has no append-only record unless one is bolted on — Self's histories are undo stacks, not causal cuts; the derivation track is the anti-Self.

#### C3. Image-based development / Lisp machines — no build, no stop

- **Source**: the Lisp-machine/Smalltalk-image tradition (Symbolics Genera line) [unverified-book — standard histories]; the property as stated across the cluster's secondary literature [search-hit]: the running system IS the artifact; everything is editable while running; there is no build step.
- **Core claim**: persistence by default — the "document" is a running process; development is surgery on the living image.
- **The project under this paradigm**:
  - The doc corpus (canonical/, state/, decisions/) merges with the binary: the ADR discipline becomes changelog entries in the image; gates become runtime assertions.
  - The spike quarantine (v4/v5/slice/conv as non-shipping trees) becomes unnecessary in form (the image can host parallel worlds) but MORE necessary in discipline (no boundary = no honesty ledger).
  - The conversation kernel becomes the image's kernel in the OS sense: conversation state survives "reboots" because there are none.
  - Cost is famous: images rot, diff poorly, and die with their hosts — the exact failure class the doc-versioning research (2025-08-28) already catalogued.
- **Eye-opener**: the image tradition is the strongest counterexample to "log as record": it bets everything on continuity of experience rather than reconstructability — and the industry abandoned it, which is itself a measured impact datum for the corpus-first form.
- **Tension**: no replay without a log; the record IS the project's recoverability invariant; the image tradition answers "never crash" where the repo answers "always reconstruct."

#### C4. Procedural reflection (3-Lisp) — the program as a first-class citizen of itself

- **Source**: Brian Cantwell Smith, "Procedural Reflection in Programming Languages" (MIT LCS TR-272, 1982), [publications.csail.mit.edu PDF](https://publications.csail.mit.edu/lcs/pubs/pdf/MIT-LCS-TR-272.pdf) [search-hit]; the 3-Lisp reconstruction [search-hit]: "3-lisp is a dialect of Lisp designed and implemented by Brian C. Smith as part of his PhD thesis."
- **Core claim**: a language can be structured as an infinite tower of interpreters, each level able to inspect and modify the level below; reflection is not an API bolt-on but the language's SEMANTICS.
- **The project under this paradigm**:
  - The kernel gains a principled self-story: the mapping table (seven -> protocol roles) is a level-2 view of level-1 machinery; the uptake protocol's repair moves become reflective operations with well-defined levels.
  - The EAGER degenerate case becomes meaningful as a LEVEL: the shipping engine's per-write policy is not "wrong," it is the un-reflected substrate the turn cycle reflects on — the paradigm converts the degenerate case from a test guard into an architecture argument.
  - Cost: reflection towers are famously hard to make fast (3-Lisp's lesson), which the C17 discipline will not forgive; the honest impact is a SINGLE reflective step, not a tower.
- **Eye-opener**: Smith's move — "the program is a theory the interpreter holds" — is Naur's theory-building made mechanical; it supplies the kernel's Q6 answer (self-perception) with 40 years of theory.
- **Tension**: a fully reflective conversation kernel cannot promise T1/T2 — the theorems live one level below whoever can edit them; the paradigm and the falsifier discipline negotiate a boundary (which levels may the protocol touch?).

#### C5. Metaobject protocols + AOP — the base/meta split as architecture

- **Source**: Gregor Kiczales, Jim des Rivières & Daniel G. Bobrow, The Art of the Metaobject Protocol (MIT Press, 1991) [search-hit — mitpress entry]; Kiczales et al., "Aspect-Oriented Programming" (ECOOP 1997), [cs.ubc.ca PDF](https://www.cs.ubc.ca/~gregor/papers/kiczales-ECOOP1997-AOP.pdf) [search-hit].
- **Core claim**: give the system a user-programmable layer of its own implementation (the MOP); when cross-cutting concerns keep recurring, stop scattering them — make the meta-level the place where propagation, logging, and policy live.
- **The project under this paradigm**:
  - The propagation engine, the ledger, and the gates become MOPs: app developers program the kernel's propagation behavior through a declared meta-interface rather than waiting for abstraction N+1.
  - The admission bar for new abstractions (ADR-0011's rule-of-three + essence-justified exemption) gains a paradigmatic alternative: instead of a new CATEGORY, a meta-level hook where the recurring concern is user-programmed — the D1-D4 deferrals might have been meta-hook deferrals.
  - T2 stays provable only if the MOP exposes ORDERING as a law (a "level-ordered meta-hook protocol") — an actual design: propagation hooks fire in dependency-level order, at most once per turn, BY CONTRACT.
- **Eye-opener**: the MOP is the standing answer to the enumeration method's growth problem (v2: 5 -> v3: 9 -> v4: 10 categories, bounded only by survey effort): a meta-level makes the growth MECHANICAL instead of categorical.
- **Tension**: AOP's history is the cautionary tale — meta-power scatters comprehension; the mapping table's one-page derivability is precisely what an open MOP trades away.

#### C6. Object-capability security (E, Waterken, Robust Composition) — permission is having the reference

- **Source**: Mark S. Miller, "Robust Composition: Towards a Unified Approach to Access Control and Concurrency Control" (PhD thesis, Johns Hopkins, 2006), [worrydream mirror PDF](https://worrydream.com/refs/Miller_2006_-_Robust_Composition.pdf) [search-hit]; the object-capability model lineage [search-hit — Wikipedia entry citing Miller]; Tyler Close's Waterken [search-hit — canonical waterken.com line].
- **Core claim**: there is no ambient authority; if you hold the reference, you may send messages to it — permission and reference are one thing; security becomes compositional, and promises/event-loops tame concurrency in the same move.
- **The project under this paradigm**:
  - Tool use and agent integration (the MCP-era surface) re-home: an agent's permission to touch a word IS the capability it was handed; uptake becomes CAPABILITY GRANT — "I let you" becomes "I gave you the only key."
  - The gates (14 CI doc gates) become two-layer: capability discipline at the kernel API + gates as project governance — a separation the current design does not state.
  - The LLM-era cluster's security finding (below: agents "run with the full authority of the host user, in effect at ring 0") is the negative image of this paradigm — the industry shipped the anti-ocap world first.
  - Promisepipelines map onto offers: an offer is a promise for a meaning; uptake is the resolver — the protocol gains a formal concurrent semantics for free.
- **Eye-opener**: "robust composition" is Miller's name for what the repo calls the mapping table's real test — composition that cannot be subverted; the uptake protocol is a capability-flow story in disguise, and this pass is the first to say so.
- **Tension**: capabilities answer WHO may act, never WHAT an act meant — the outer loop's negotiability stays outside security's model; the two paradigms interlock without merging.

#### C7. STEPS (VPRI) — the whole system in a T-shirt

- **Source**: Alan Kay et al., "STEPS Toward the Reinvention of Programming" (2012 Final NSF Report, VPRI TR-2012-001), [tinlizzie.org PDF](https://tinlizzie.org/VPRIPapers/tr2012001_steps.pdf) [search-hit — retrieved report text]; the 2006 NSF proposal (VPRI RN-2006-002, Ingalls-deposited copy) [search-hit — retrieved text].
- **Core claim**: a full personal-computing stack (documents, painting, music, internet, tools) can be built 1000x smaller than commercial stacks if every layer is a DOMAIN LANGUAGE built from a common meta-medium — "T-shirt programming" (the whole system fits on a T-shirt).
- **The project under this paradigm**:
  - The seven abstractions are already domain-language-shaped; the STEPS impact is the AMBITION CALIBRATOR: the project's "thousand-line kernel" instinct is the STEPS instinct, and the final report's own accounting (whole personal computing in ~20–30k LOC across its layers) is the existence proof that this instinct ships.
  - "Invertible processes" and "labeled histories" (the proposal's own words) are the derivation track's undo/PROV named as first-class system services 20 years early.
  - The proposal's list — "roles instead of inheritance, symmetric messaging and events, invertible processes, labeled histories, distributed objects, protection, separation of meanings from optimizations, coherence and persistence of meanings" — reads as a check-list for `conv/`'s roadmap; several items (coherence and persistence of MEANINGS) are literally the uptake protocol's research program.
  - The famous honesty item: STEPS measured itself by LOC and shipped a report; the repo's promotion criterion (b) (re-express with less code) is the STEPS metric in miniature.
- **Eye-opener**: the phrase "a system to learn about systems" — an Exploratorium of itself — is the corpus-first form's deepest justification stated by a different tradition: the corpus exists so the paradigm can be LEARNED, not just used.
- **Tension**: STEPS bet on domain languages and meta-mediums, not protocols — nothing in STEPS negotiates meaning with a user; "coherence of meanings" is engineered, never repaired.

**Cluster C message**: the live-systems tradition would make the kernel alive (images), self-knowing (reflection, MOP), secured by reference (ocap), and messaging-native (Smalltalk) — every element raises the kernel's ALIVENESS and every element prices it in lost theorems (T1/T2) or lost records; the deepest external support for the repo's path is STEPS' same ambition with the same honesty instrument (LOC accounting), and the sharpest un-imported idea is the MOP's answer to the enumeration-growth problem.

### 3.D Cluster D — design-process and decomposition philosophies

**The cluster's one-line thesis**: these paradigms do not change what the code does; they change WHERE THE BOUNDARIES ARE and WHO CAN HOLD THE SYSTEM IN THEIR HEAD — which for a kernel-shaped project decides its evolution more than any mechanism.

#### D1. Parnas — decompose around design decisions, not around steps

- **Source**: David L. Parnas, "On the Criteria To Be Used in Decomposing Systems into Modules" (CACM 15(12), 1972), [TU/e PDF](https://wstomv.win.tue.nl/edu/2ip30/references/criteria_for_modularization.pdf) [search-hit — retrieved excerpt]: "Every module in the second decomposition is characterized by its knowledge of a design decision which it hides from all others"; the extension/contraction follow-on (TSE 1979) [search-hit].
- **Core claim**: the module boundary should hide the DECISION most likely to change — information hiding — not mirror the execution flow; design for extension and contraction means one module's redesign should touch nothing else.
- **The project under this paradigm**:
  - The repo's split (shipping seven vs. derivation track vs. spike) gets re-audited: what design DECISION does each boundary hide? The honest answer today is "paradigm-trust" — and Parnas would object that trust is not a technical decision.
  - A Parnas-shaped Planex hides: (a) the propagation semantics (the T2 engine, swappable eager/turn), (b) the record semantics (log vs. graph, swappable), (c) the protocol semantics (uptake policy) — three hidden decisions, three modules, and the seven abstractions become the INTERFACE between them rather than a flat enumeration.
  - The spike's quarantine becomes unnecessary if the turn semantics is a hidden decision with two implementations (eager/turn) behind one interface — the degenerate case's containment (ADR-0035's regression clause) becomes a Parnas module boundary.
- **Eye-opener**: "Designing for ease of extension and contraction" supplies the missing rubric for the D1-D4 deferrals: a deferral is honest only if the module boundary would absorb its later admission WITHOUT redesign — a test the four deferrals have never been put to.
- **Tension**: hiding decisions makes each module deep but hides the conversation: uptake is a CROSS-BOUNDARY phenomenon; information hiding is the natural enemy of a protocol that must be visible everywhere.

#### D2. Naur — the program is a theory in the team's heads

- **Source**: Peter Naur, "Programming as Theory Building" (1985), [pages.cs.wisc.edu/~remzi/Naur.pdf](https://pages.cs.wisc.edu/~remzi/Naur.pdf) [search-hit; also gwern mirror] — retrieved summaries: "Naur argues that programming is fundamentally a human activity of building a mental [theory]"; the theory dies when the team disperses, and the text alone cannot revive it.
- **Core claim**: a program is not its text; it is the THEORY the team holds (what the system can and cannot do, why); documentation transmits data, not theory; theory death is the real failure mode of long-lived software.
- **The project under this paradigm**:
  - The doc corpus is re-understood as a THEORY-KEEPING apparatus, not a knowledge base — the 14 gates enforce that the theory stays WRITTEN; Naur's warning prices the real risk: gates can keep text alive while the theory still dies.
  - The paradigm archaeology's finding (the repo's own method under-derived at the justification level) is a Naur event in miniature: the enumeration method's theory was never fully in the docs, and the v2->v4 growth was the symptom.
  - Impact on onboarding: if theory is the asset, the corpus-first form's network density (Luhmann's link-mass warning, registered) becomes the theory's immune system — the corpus is not documentation, it is the team's externalized theory with its own metabolism.
- **Eye-opener**: Naur gives the repo's "programming as theory building" a falsifiable local test: after any hiatus, does the team still hold the theory? — the doc-freshness gates approximate it but never measure the theory itself.
- **Tension**: Naur's theory is private and tacit; the gates enforce public and explicit — the repo is an experiment in whether Naur's pessimism can be engineered away; nobody has proven it can.

#### D3. Brooks — the irreducible essence

- **Source**: Fred Brooks, "No Silver Bullet — Essence and Accident in Software Engineering" (1986/87; UNC tech report), [cs.unc.edu PDF](https://www.cs.unc.edu/techreports/86-020.pdf) [search-hit — retrieved excerpts]: "But, as we look to the horizon of a decade hence, we see no silver bullet." / "The complexity of software is an essential property, not an accidental one."
- **Core claim**: software has essential complexity (the problem's) that no tool removes; all silver bullets remove only accidental complexity; the honest engineering move is knowing which one you are fighting.
- **The project under this paradigm**:
  - The whole paradigm program re-reads as a Brooks event: the archaeology's "parity or absorbed" verdicts were accidental-complexity removals (mechanisms); the turn/uptake claim targets ESSENTIAL complexity (the irreducible negotiation of meaning between human and machine) — this pass is the first to state that the repo's real bet is on the ESSENTIAL side.
  - Impact on promotion criteria: criterion (a) (measured hazard) prices ACCIDENTAL saving; criterion (b) (re-expression economy) prices ESSENTIAL compression — the two criteria test the two Brooks kinds, and the doc never says so.
  - The EAGER degenerate case is a Brooks exhibit: the hazard it reproduces is accidental (batching exists); the repair loop it cannot host is essential (meaning is negotiated, not delivered).
- **Eye-opener**: Brooks' 1986 line "no single development... order-of-magnitude [gain] within a decade" makes the repo's decade-scale corpus bet the right SIZE of bet — nothing smaller is worth registering as a paradigm.
- **Tension**: Brooks' essential complexity is a problem to ENDURE; the conversation thesis claims it is a problem to PROTOCOLIZE — the deepest "wager vs. wisdom" tension in the survey.

#### D4. Alexander — design as the minimization of misfits

- **Source**: Christopher Alexander, Notes on the Synthesis of Form (1964) [search-hit — monoskop PDF; Gabriel's "Notes on Notes" presentation PDF at dreamsongs.com, retrieved excerpt]: "The essence of design presented in 'Notes' is to minimize the number of misfits" — where misfits are the variables of (mis)fit between form and context, to be grouped into clusters that become the actual decomposition; "A City is Not a Tree" is the already-registered sibling; A Pattern Language (1977) [unverified-book — exegeses online].
- **Core claim**: design decisions are negative-space objects (misfit variables), not feature lists; decompose around misfit CLUSTERS; patterns are named, proven resolutions that compose under a shared "quality without a name."
- **The project under this paradigm**:
  - The essence enumeration flips polarity: the seven abstractions are named FITS, and the paradigm archaeology's confession (enumeration grows with survey effort, Western-Anglophone sample) is Alexander's diagnosis — enumerating fits is unbounded; enumerating MISFITS is bounded by the context (the UI corpus).
  - The channelxform matrix becomes a misfit matrix: a pattern is admitted to the corpus when its misfit is named and its resolution tested — which is nearly the corpus-first form, one polarity earlier.
  - Pattern language supplies the corpus's grammar: name + problem (misfit) + resolution + evidence — the corpus entries get a 25-year-old schema from architecture.
  - "A City is Not a Tree" is already load-bearing (flat Relation graph); Notes adds the METHOD half: the enformed Fit comes from misfit clustering, i.e., the seven should be re-derivable as misfit clusters, not survey categories — a concrete re-derivation experiment.
- **Eye-opener**: the repo's enumeration problem (why this SET?) has a 1964 answer: because these are the misfit clusters the corpus exhibits — and that answer is falsifiable in a way "survey convergence" never was.
- **Tension**: Alexander's later work abandoned the formalism for the pattern-language social program — the cautionary arc for any "formal paradigm" project: the formalism was right, the adoption was the hard part.

#### D5. Gabriel — worse is better

- **Source**: Richard P. Gabriel, "The Rise of 'Worse is Better'" (1989/91), [UMass PDF](http://www.cs.umass.edu/~emery/classes/cmpsci691st/readings/Misc/Worse-is-Better.pdf) [search-hit]; dreamsongs.com's "Worse Is Better" (the later evolution essay) [search-hit — retrieved excerpt]: "The concept known as 'worse is better' holds that in software making (and perhaps in other arenas as well) it is better to start with a minimal creation and...".
- **Core claim**: the New-Jersey style — simple (implementation-wise) first, correct later, complete never, consistent sacrificed — WINS in adoption against the MIT style's correct-first; because worse spreads, and spreading beats being right.
- **The project under this paradigm**:
  - Planex is an explicit MIT-style bet (right-first, quarantine, falsifiers); the mainstream UI libraries it rejects are the New-Jersey winners. The impact analysis says the paradigm war is already over and Planex lost round one by design — its only honest paths are (a) a worse-is-better distribution of the INSTRUMENT (embed the turn semantics in a library people already use), or (b) a Brooksian essential-complexity event the fast movers cannot absorb (the repair loop, if it is essential).
  - Gabriel's own later recantations ("Worse is Better is Worse") show the paradigm is a STRATEGY, not a truth — the honest impact: strategy must be chosen per epoch, and a paradigm instrument that cannot be distributed worse-is-better cannot cross the chasm at all.
- **Eye-opener**: the spike quarantine IS a worse-is-better distribution mechanism in disguise — 24 green tests, zero-dep C17, make in conv/ — the repo already knows how to make a minimal creation; the unexplored half is letting it SPREAD (a file people copy in, not a tree they merge).
- **Tension**: worse-is-better has no falsifiers — its success metric is adoption, which the repo deliberately refuses as a promotion criterion; the two paradigms disagree about what "winning" even means.

#### D6. Hickey — simplicity is objective; ease is not

- **Source**: Rich Hickey, "Simple Made Easy" (Strange Loop 2011), [transcript at matthiasn/talk-transcripts](https://github.com/matthiasn/talk-transcripts/blob/master/Hickey_Rich/SimpleMadeEasy.md) [search-hit]; the "complect" definition as retrieved via commentary [search-hit]: "It means to interleave, entwine, braid. It's the verbal form of complex."
- **Core claim**: simple ≠ easy: simple is an OBJECTIVE property (one braid, no interleaving — "complect" is the verb for its violation); ease is subjective familiarity; optimizing ease produces complected systems whose speed dies on the change curve.
- **The project under this paradigm**:
  - The seven abstractions undergo a simplicity audit: each is one braid? The `px_loop` pause/resume discipline versus the turn cycle is the paradigm's textbook pair — the discipline is EASY (familiar pattern), the turn is SIMPLE (the batch concept, unbraided from ad-hoc pause sites).
  - The attention ledger gets its sharpest defense: it DE-COMPLECTS initiative from every abstraction (no hidden priority braided into each API call).
  - The EAGER policy is what complected coherence looks like: visibility braided into every write call; the turn un-braids it.
  - Hickey's "benefit" list (change, repair, cognition) reads like the ADR template's positive-consequences section — the impact is mostly vindication, with one instruction: run the complect-audit on the mapping table itself (is uptake one braid, or protocol+ledger+log braided?).
- **Eye-opener**: Hickey's objective-simplicity claim makes the compression metric philosophical kin (economy of notation = absence of braiding): the repo's two code-quality gates are one Hickey gate seen twice.
- **Tension**: "objective simplicity" is claimed, not measured — the mapping table's economy criterion (criterion b) is exactly the measurement Hickey's talk lacks; if the repo can measure it, it exports a tool back to that tradition.

#### D7. Ousterhout — deep modules

- **Source**: John Ousterhout, A Philosophy of Software Design (2018; 2nd ed. extract), [stanford.edu PDF](https://web.stanford.edu/~ouster/cgi-bin/aposd2ndEdExtract.pdf) [search-hit].
- **Core claim**: the module is its INTERFACE, not its code; deep = tiny interface, lots of behavior; complexity is anything that makes software hard to change; shallow modules and "information-dump" interfaces are complexity even when they look organized.
- **The project under this paradigm**:
  - The seven abstractions are deep modules by design (typed values with rich denotation pipelines) — the API audit's diffuseness findings are the paradigm's own warnings.
  - The impact lands on the KERNEL QUESTION again, from the module side: is `cnv_` a deep module? Its interface (turn, staged writes, protocol moves) is small and its behavior (atomicity, ordering, derivation, protocol states) is large — by Ousterhout's test the conversation kernel is one of the deepest modules the repo has produced, which is an argument the ADR never makes.
  - Counter-impact: Ousterhout's "working code is the goal" pragmatism ("move the ball down the field") is a standing reproach to promotion-criteria deferral — the paradigm says ship the deep module, measure later.
- **Eye-opener**: depth gives the repo a unit-free answer to "how many abstractions should there be?" — as few deep ones as the corpus's misfit clusters require (Alexander + Ousterhout converging).
- **Tension**: deep modules hide their machinery — but the conversation thesis wants the protocol VISIBLE (offers should be seen being made); depth and transparency fight over the same interface real estate.

#### D8. Conway — the architecture is the org chart

- **Source**: Melvin Conway, "How Do Committees Invent?" (Datamation, 1968), [melconway.com PDF](https://www.melconway.com/Home/pdf/committees.pdf) [search-hit]; the ACM Queue retrospective treatment [search-hit].
- **Core claim**: system designs mirror the communication structures of the organizations that produce them — coordination-heavy orgs produce coordination-heavy architectures; you cannot design what your team cannot talk about.
- **The project under this paradigm**:
  - The three-track split (shipping / derivation / spike) mirrors a one-maintainer's three modes of trust — the architecture IS a communication structure with an audience of one; Conway's law then predicts the paradigm's evolution: whichever way the maintainer's attention splits next will re-draw the tree boundaries (v4/v5/slice/conv are org-chart fossils in the making).
  - The inverse-Conway instruction is unusual for a solo project: design the communication structure you WANT the future project to have (e.g., a corpus of external contributors each owning a pattern family), and let the architecture grow into it.
  - The corpus-first form is a Conway bet: a NETWORK corpus implies a networked community, not a hierarchy — the form pre-commits the future org.
- **Eye-opener**: Conway turns the "who maintains the fourth prototype tree" negative consequence (ADR-0035) into a design datum: tree count = communication-mode count; reducing trees requires reducing modes, not merging code.
- **Tension**: the conversation paradigm wants the boundary to be the protocol (uptake), not the org chart; Conway says that is exactly what org charts don't allow — protocols cross boundaries, teams don't.

#### D9. Meadows — paradigms are the highest leverage points (the survey's own mirror)

- **Source**: Donella Meadows, "Leverage Points: Places to Intervene in a System" (1999), [donellameadows.org](https://donellameadows.org/archives/leverage-points-places-to-intervene-in-a-system/) [fetched]: the list's top items retrieved verbatim — the leverage point "The mindset or paradigm out of which the system — its goals, power structure, rules, its culture — arises" and, above it, "The power to transcend paradigms."
- **Core claim**: systems change at nested leverage points — parameters (weakest), rules, information flows, goals, paradigms, and finally the capacity to hold paradigms lightly (strongest); fiddling with parameters is the classic intervention mistake.
- **The project under this paradigm**:
  - The survey itself re-reads as a Meadows intervention: the repo has been working at the PARADIGM level (excavations, form passes) while the shipping work proceeds at the PARAMETERS level (v0.x features) — Meadows says that ordering is correct but incomplete: the paradigm level's power is only realized when it changes the INFORMATION FLOWS (what the ledger makes visible) and the RULES (what the gates enforce).
 - The "power to transcend paradigms" names the survey's actual commission: fromzeroopenbegin is a transcend-paradigms exercise — setting the project aside to see the paradigm space, then returning.
  - A Meadows-shaped falsifier for the whole research program: if the paradigm passes change neither the rules nor the information flows of the shipping repo, they were parameter-level events wearing paradigm costumes.
- **Eye-opener**: Meadows' hierarchy prices the promotion criteria: criterion (a) is parameter-level (measured hazard), criterion (b) is rule-level (re-expression economy), and the corpus is information-flow-level — the repo's own escalation ladder was already Meadows-shaped, unacknowledged.
- **Tension**: Meadows is a systems-thinking text, not an engineering method; its own author warned the leverage list is often used to justify NOT acting on the lower levels ("that's just a parameter") — the repo's doc gates exist precisely to prevent that excuse.

### 3.E Cluster E — documents, knowledge media, and versioning paradigms

**The cluster's one-line thesis**: treat the RECORD as the primary artifact — transcluded, literate, executable, wiki-editable, note-accumulating, patch-algebraic — and the kernel becomes the record's metabolism.

#### E1. Ted Nelson — transclusion and zzstructure

- **Source**: Ted Nelson, Computer Lib / Dream Machines (1974) [unverified-book — but the famous line retrieved via a secondary source: "Everything is deeply intertwingled"]; the zzstructure line: "ZigZag is a data structure Nelson calls a zzstructure: cells..." ([tednelsonfan.com retrieved text](https://tednelsonfan.com/llms-full.txt) [search-hit]); Nelson's CV documenting "first implementation of zzstructure... 1997" ([hyperland.com/TNvita](http://hyperland.com/TNvita) [search-hit]).
- **Core claim**: connections are primary and multi-dimensional (zzstructure: cells connected along named dimensions, no hierarchy); transclusion (live inclusion by reference) makes quotation a structural operation, not a copy; the file/document dichotomy is the original sin.
- **The project under this paradigm**:
  - The intent log becomes a zzstructure: intents are cells; the causal cut is one dimension, the uptake protocol another, the dependency graph a third — the "flat graph, not a containment tree" doctrine (Alexander row, load-bearing) is Nelson's data structure arriving by another road.
  - Transclusion IS context injection: an offer that "includes" a prior word's meaning without copying it — the uptake protocol's demonstrated-understanding (teach-back) becomes transclusion-checked (did the uptake include the SAME cell or a mutated copy?).
  - The paradigm's honest cost: 50 years of zzstructure produced more manifesto than product; the impact statement includes that datum — dimensions without a kernel discipline do not ship.
- **Eye-opener**: the word "intertwingled" names the corpus-first form's deepest structural fact — link-mass is value (Luhmann's warning, registered) — and Nelson supplies the data structure for it while the repo supplies the missing kernel.
- **Tension**: transclusion dissolves the copy/commit distinction the T1 theorem is built on; zz-cells have no atomic batch visibility — the paradigm has the record's geometry and none of its protocol.

#### E2. Knuth — literate programming

- **Source**: Donald E. Knuth, "Literate Programming" (The Computer Journal 27(2), 1984), [literateprogramming.com/knuthweb.pdf](http://www.literateprogramming.com/knuthweb.pdf) [search-hit — retrieved excerpt]: "The practitioner of literate programming can be regarded as an essayist, whose main concern is with exposition and excellence of style."
- **Core claim**: write programs as essays for humans first — order of explanation over order of execution; code is woven from prose documents, not commented after the fact.
- **The project under this paradigm**:
  - The repo's docs-first culture (gates on doc freshness, README-identity-as-metacommunication, de Souza row) is literate programming with the mechanism missing: the docs TALK ABOUT the code but are not WOVEN WITH it; a literate-Planex would make `cnv_core.c` and its ADR one artifact.
  - The ADR + Essence Check + refutation criteria become the chapters; the falsifiers become executable footnotes — the gate scripts (check_*.sh) are already the weaving's loom.
  - Impact on the corpus: a corpus entry IS a literate program (pattern + explanation + evidence woven) — the pattern-language schema (D4) gains its mechanism.
- **Eye-opener**: Knuth's essayist standard explains the repo's instinct that a paradigm claim in prose is an "assertion without a falsifier" — an essay that cannot run is not yet literature.
- **Tension**: literate artifacts are notoriously hard to DIFF and review in team practice — the doc-versioning research already catalogued this; weaving raises the gates' cost.

#### E3. Computational notebooks + the hidden-state critique

- **Source**: Fernando Pérez & Brian Granger, "IPython: A System for Interactive Scientific Computing" (CiSE 9(3), 2007) [search-hit — ACM DL]; the hidden-state diagnosis: "Symptoms of hidden state were pervasive: 36.4% of notebooks..." ([SciPy proceedings, From IPython and Jupyter to IDE-native notebooks](https://proceedings.scipy.org/articles/avte6646) [search-hit]); the reactive answer: marimo's "no hidden state" pitch ([marimo.io](https://marimo.io) [search-hit]): "Notebooks are executed in a deterministic order, with no hidden state."
- **Core claim**: the notebook (cell + output + kernel state) made live, explorable computation a mass artifact — and its canonical flaw is that STATE HIDES IN THE KERNEL between cells; the reactive-notebook line removes the flaw by making the notebook a dependency graph.
- **The project under this paradigm**:
  - A notebook-shaped Planex: every example in `examples/` is a cell; the .expected files are outputs; the engine is the kernel — the repo already ships a notebook-world minus the notebook UI, which is what the E-series residency leg measures.
  - The hidden-state critique IS the T1 claim in notebook vocabulary: "36.4% of notebooks show symptoms" is the tearing hazard's academic cousin; the reactive-notebook fix (deterministic order, no hidden state) is the turn policy at document scale.
  - The derivation track's fold IS a reactive cell graph: tiered joins are cells, causal cuts are recomputation boundaries — a marimo-shaped `if5` is a genuinely different packaging of the same semantics with an existing user population to learn from.
- **Eye-opener**: the notebook world solved (culturally, then reactively) the exact coherence problem the kernel states as a theorem — but by POLICY (rerun cells in order) rather than by COMMIT; the kernel's contribution to that world would be the missing commit semantics.
- **Tension**: notebooks optimize for the human's exploration loop, not the frame budget; a kernel-grade notebook is a discipline notebooks' users historically refuse.

#### E4. HyperCard — programming for the rest of us

- **Source**: HyperCard (Apple, 1987, Bill Atkinson); retrieved verbatim quotes via [Wikipedia's HyperCard entry](https://en.wikipedia.org/wiki/HyperCard) [search-hit]: "The beauty of HyperCard is that it lets people program without having to learn how to write code — what I call 'programming for the rest of us'"; "a software erector set"; the STEPS proposal's phrase "HyperCard on Steroids" [retrieved, see C7].
- **Core claim**: cards (one screen) + buttons (links + scripts) + an English-like scripting language = an end-user programmable medium shipped to millions; the stack was the app.
- **The project under this paradigm**:
  - The channelxform matrix is a card-deck: each compiled form is a card, affordances are buttons, hints are the English-like script — and the paradigm asks the question the repo has not answered: what is Planex's HyperTalk? (The answer today is C — the paradigm says that is the mass-market gap.)
  - The uptake protocol would be USER-VISIBLE: cards offer, users re-script; the negotiation of meaning is the medium's native operation (HyperTalk was famously editable in place).
  - Apple's decision to bundle it free (and later let it die) is the adoption-half datum the repo must keep in view: engineering excellence without an owner-strategy dies (the Eve lesson, registered, arriving independently).
- **Eye-opener**: HyperCard is the proof that "negotiability of meaning" CAN be the interface's native mode (users re-scripted what things meant) — and its death is the proof that this alone does not sustain a substrate.
- **Tension**: HyperTalk's forgivingness (no types, errors as dialogs) is the anti-thesis of typed-value essence — the paradigm achieves negotiability by abandoning the typed denotation the repo's whole paradigm claim depends on.

#### E5. Wiki + federated wiki — the record everyone can edit

- **Source**: Ward Cunningham, "Wiki Design Principles" ([c2.com/cgi/wiki?WikiDesignPrinciples](http://c2.com/cgi/wiki?WikiDesignPrinciples) [search-hit — retrieved excerpt: "These are the design principles I sought to satisfy with the first release of Wiki. -- WardCunningham"]); the federated continuation: "Ward Cunningham shared his idea of a Smallest Federated Wiki" (IndieWebCamp line via [calagator.org](https://calagator.org/events/tag/wiki) [search-hit]); the wiki-as-database thesis: "the smallest collaborative database" [search-hit — c2 lineage].
- **Core claim**: make the shared record editable by anyone, visible to everyone, cheap to link — and the community becomes the consistency mechanism; the federated turn adds: make the record COPYABLE between hosts (neighborhoods, not servers).
- **The project under this paradigm**:
  - The corpus-first form is a wiki-thesis (a network of named, linked, growing entries), with gates replacing anyone-can-edit with anyone-MAY-edit-after-review — the strictness ladder (Ostrom row, registered) is exactly the wiki's missing layer.
  - The Smallest-Federated-Wiki move would make the corpus FORKABLE per pattern family — external contributors own neighborhoods; the repo's README culture (identity through docs) becomes a federation protocol. Impact: the corpus's link-mass grows on other people's infrastructure.
  - The turn becomes a wiki EDIT (a change offered to the shared record); uptake becomes a visible diff; repair becomes an edit war with a protocol instead of a revert war — the paradigm supplies the SOCIAL physics the protocol formalizes.
- **Eye-opener**: Cunningham's phrase "the smallest collaborative database" is the most honest one-line description of what `conv/`'s log+protocol combo aspires to be — a kernel-grade wiki for meaning negotiation.
- **Tension**: malleability (anyone edits) vs gates (reviewed admission) is the standing tension the web excavation registered via Ostrom/Webstrates; the wiki line adds the decisive datum: without the federated turn, a wiki's value centralizes and dies with its host.

#### E6. Zettelkasten + evergreen notes — notes that think back

- **Source**: Niklas Luhmann, "Communicating with Slip Boxes" (1992; the empirical-account essay, [luhmann.surge.sh/communicating-with-slip-boxes](http://luhmann.surge.sh/communicating-with-slip-boxes) [search-hit — URL retrieved via commentary]); Andy Matuschak, evergreen notes ([notes.andymatuschak.org](https://notes.andymatuschak.org/z5E5QawiXCMbtNtupvxeoEX) [search-hit]) and "Notes should surprise you" [search-hit].
- **Core claim**: notes designed to be REVISITED and REVISED (evergreen), densely linked, become a communication PARTNER that produces surprise per query — Luhmann's slip box answered him ("the slip box surprised me," his own report); note systems are thinking systems, not storage systems.
- **The project under this paradigm**:
  - The corpus-first form's surprise-per-query criterion IS the Zettelkasten's value theory, arriving via Luhmann's own communication-theory line (already registered via W4's Luhmann-as-selection) — impact: the corpus entries should be written EVERGREEN (revisable, accumulative, concept-oriented), not archived (frozen at date).
  - This collides with the research charter's "frozen at date" rule — the paradigm says frozen notes are dead notes; the resolution is two-layer (frozen research records + evergreen canonical/corpus entries), which is roughly what the repo does, but the EVERGREEN discipline (revise instead of append) is not enforced on the corpus layer.
  - The uptake protocol gains a memory shape: a corpus that "answers with surprise" is the outer loop's long-term partner — the repair loop's economics (surprise debits) become measurable against corpus growth.
- **Eye-opener**: Matuschak's "notes should surprise you" is the attention ledger's criterion for CORPUS quality — the ledger prices the conversation, surprise-per-query prices the record; one economics, two instruments.
- **Tension**: evergreen notes REWRITE (mutable), the causal cut APPENDS (immutable) — the record's two metabolisms; the paradigm forces the question the repo has not answered: does the corpus rewrite or only grow? (Luhmann rewrote constantly.)

#### E7. Darcs + Pijul — merge as algebra

- **Source**: Darcs "theory of patches" (Roundy 2005; cited via the CMU homotopical patch-theory line [search-hit — cs.cmu.edu PDF: "The first version control system designed around a theory of patches was Darcs"]); Pijul, "A distributed version control system built on a mathematically sound theory of patches — fast, composable, and correct by construction" ([pijul.org](https://pijul.org) [search-hit — retrieved verbatim]).
- **Core claim**: represent changes as FIRST-CLASS ALGEBRAIC OBJECTS (patches with merge laws) instead of snapshots plus textual conflict heuristics; merging is composition under the algebra — conflicts become explicable, commutation is principled.
- **The project under this paradigm**:
  - The intent record becomes a PATCH (it already nearly is: an append-only log of typed intents IS a patch stream); the deep move is the MERGE ALGEBRA — tiered joins become patch composition, and CONTESTED uptakes become the algebra's explicit conflict objects (patch theory's conflictor, the protocol's Breakdown — the same entity named by two traditions).
  - Undo/redo (ADR-0029's reverse stack) becomes patch inversion (a theorem in the algebra); multi-writer conversations (the multi-agent future) become merge theory instead of an unaddressed hazard.
  - The causal cut becomes the patch context — the minimal set a patch needs to commute; "tiered join" becomes "patch commute across cuts."
  - Cost: Darcs' own history proves algebraic merge is expensive at scale (Pijul exists to fix that); the instrument-scale impact is positive, library-scale unknown.
- **Eye-opener**: patch theory hands the repo a 20-year-old formal object for exactly its protocol's contested state — merge algebra is the mathematics the uptake protocol has been missing under a different name.
- **Tension**: patch theory assumes COMMUNICATING WRITERS who share the algebra; uptake assumes parties who must NEGOTIATE the algebra (what the change MEANS); composition of patches is not negotiation of meanings.

**Cluster E message**: the record-paradigms supply the kernel's missing metabolisms — geometry (Nelson), prose (Knuth), reactivity (notebooks), end-user scriptability (HyperCard), federation (wiki), thinking-partner memory (Zettelkasten), and merge mathematics (Darcs/Pijul) — and every one of them prices the same absence: none of them has a PROTOCOL for what a record means; they have records without uptake. The two halves of the repo's thesis (record + conversation) map exactly onto what these traditions lack separately.

### 3.F Cluster F — LLM-era engineering paradigms (2022–2026)

> **Provenance note**: this cluster was researched by a subagent whose fetches are marked; quotes below are its verbatim retrievals and were not independently re-fetched (web budget closed first — see the honesty ledger, §3.0). This cluster matters to an impact survey for a special reason: it is the only cluster whose paradigms were born AFTER the repo's thesis and are converging on the same terrain without any citation trail to it.

#### F1. Karpathy's LLM OS + the AaOS sequel — the model is the kernel

- **Source**: Andrej Karpathy, "LLM OS" (Nov 2023, [X post](https://x.com/karpathy/status/1723140519554105733) [search-hit]); the 2025 "Software Is Changing Again" keynote via [transcripts.wiki summaries](https://transcripts.wiki/concepts/llm-os/) [fetched by research agent]; Li et al., "Ring-0 by Default: Agents as Operating Systems (AaOS)" (arXiv 2610.33753) [fetched by research agent]: "whatever the model outputs, whether it follows the user, a tool result, or a downloaded skill, runs with the full authority of the host user, in effect at ring 0"; "The context window is RAM: precious, finite, and swept clean when a session ends (like rebooting)" (secondary phrasing).
- **Core claim**: the LLM is the kernel of a new computer — context window as RAM, tools as peripherals, agents as processes; and deployed agents inherit OS-scale responsibility with none of the OS's five decades of protections (the AaOS paper audits the gap).
- **The project under this paradigm**:
  - The kernel migrates: `conv/`'s C17 scheduler stops being ring 0 — the model's inference loop is; Planex becomes a device driver that packs UI state into the model's working memory and executes emitted tool calls.
  - The seven abstractions change customer: they become the prompt-visible schema (typed "peripherals"); the denotation pipeline compiles to prompts and tool definitions instead of C17 handlers.
  - T1 becomes statistical: a "turn" is one inference pass; atomic visibility is whatever the model emits — a commit boundary you can monitor but not prove.
  - The AaOS finding hands the kernel its sharpest market: the missing OS protections (privilege separation, resource quotas, tamper-proof audit) are exactly what a turn/uptake/capability substrate supplies — the impact is not irrelevance, it is UPTAKE DEMAND.
- **Eye-opener**: Karpathy explicitly demotes dialogue to terminal I/O over a memory hierarchy — the OS framing and the conversation framing are rival answers to the same observation, and the repo's instrument is one side of that fork.
- **Tension**: deterministic, provable turns become a client of a stochastic kernel — T1/T2 move from theorems to telemetry.

#### F2. Anthropic, "Building effective agents" — the workflow stance

- **Source**: Anthropic engineering (Dec 19, 2024), [anthropic.com/engineering/building-effective-agents](https://www.anthropic.com/engineering/building-effective-agents) [fetched by research agent]: "Workflows are systems where LLMs and tools are orchestrated through predefined code paths." / "the most successful implementations weren't using complex frameworks or specialized libraries. Instead, they were building with simple, composable patterns."
- **Core claim**: distinguish workflows (code-orchestrated LLM calls) from agents (model-directed processes); start with the simplest pattern that works and add agentic complexity only when it demonstrably buys performance.
- **The project under this paradigm**:
  - The repo's tracks split cleanly: the inner loop (turn machinery, propagation) is a workflow — deterministic, model-free; only the outer loop (repair negotiation) qualifies for agentic flexibility.
  - Architecture stays in code; T1/T2 remain C17 invariants and the model is never the kernel — the exact containment the repo already practices, now with industry doctrine behind it.
  - The doctrine's methodological challenge is the deepest impact: registering falsifiable theorems before a demonstrated production need reads, under this essay, as the "complex framework" it warns against — the promotion criteria are the honest answer, and they must keep being honored.
- **Eye-opener**: Anthropic's empirical inversion of the repo's method — don't prove the paradigm, deploy the simplest pattern — is the strongest methodological counter-pressure in the whole survey, aimed not at the architecture but at the ORDER of work.
- **Tension**: it contradicts paradigm-first engineering itself; under this doctrine "UI is a conversation" is a hypothesis you defer, not a kernel you build.

#### F3. Anthropic, "Effective context engineering" — the attention ledger literalized

- **Source**: Anthropic engineering (Sep 29, 2025), [anthropic.com/engineering/effective-context-engineering-for-ai-agents](https://www.anthropic.com/engineering/effective-context-engineering-for-ai-agents) [fetched by research agent]: "Context engineering is the art and science of curating what will go into the limited context window from that constantly evolving universe of possible information." / "Context, therefore, must be treated as a finite resource with diminishing marginal returns."
- **Core claim**: context is a finite, degrading resource ("context rot"); the engineer's top job is curating what enters the window each turn — via compaction, structured note-taking memories, and sub-agent architectures.
- **The project under this paradigm**:
  - The attention ledger stops being a metaphor: every intent, cut, and join carries a token price; the ledger's unit of account becomes tokens-per-turn, and eviction is priced as carefully as admission — the repo's INITIATIVE/SURPRISE economics arrive with a currency.
  - The append-only log becomes a liability class (context rot): the kernel must add compaction — a denotation pass distilling the log into structured notes — and must record WHAT WAS DISCARDED (the audit trail of forgetting, arguably the ledger's real product).
  - Tiered joins become sub-agent dispatches returning summaries, not values — join semantics surrender to summarization semantics unless the substrate supplies the shared arrangement (see B2).
- **Eye-opener**: the industry has re-derived the attention economy as token accounting, without either the surprise-as-information theory (Luhmann, registered) or the uptake protocol — the repo's outer loop is the missing half of a concept the industry already operates.
- **Tension**: compaction normalizes lossy state; T1's atomic visibility becomes "visible until compacted" — durability renegotiated inside the kernel's own inner loop.

#### F4. Manus — the KV-cache economics of a turn

- **Source**: Yichao "Peak" Ji (Manus), "Context Engineering for AI Agents: Lessons from Building Manus" (Jul 18, 2025), [manus.im blog](https://manus.im/blog/Context-Engineering-for-AI-Agents-Lessons-from-Building-Manus) [fetched by research agent]: "If I had to choose just one metric, I'd argue that the KV-cache hit rate is the single most important metric for a production-stage AI agent." / "By constantly rewriting the todo list, Manus is reciting its objectives into the end of the context."
- **Core claim**: in production, one metric dominates — KV-cache hit rate, because cached prefixes are ~10x cheaper and faster; agents deliberately rewrite their plans at the end of context to keep objectives in recency.
- **The project under this paradigm**:
  - T1's commit becomes a cache-prefix checkpoint: the append-only log is vindicated as the cache-friendly structure (append = stable prefix; rewriting history is a 10x cost cliff) — prefix-stability becomes a HARD data-model invariant for cuts and joins, for economic reasons the repo never priced.
  - The intent log doubles as the agent's todo.md: the UI re-recites current intents at the end of each turn's context — the ledger becomes the agent's working-memory display, attention management as an instrument the engine plays.
- **Eye-opener**: Manus maintains recency by REWRITING the record each turn; the repo's log never rewrites — recency-through-new-entries vs recency-through-edit is a paradigm fork with a price tag now attached to one side.
- **Tension**: cache-validity and coherence fail together (any mid-turn mutation invalidates the prefix) — the turn theorem becomes a cache theorem, and both fail in the same instant.

#### F5. DSPy — prompts become compiler artifacts

- **Source**: Khattab et al., "DSPy: Compiling Declarative Language Model Calls into Self-Improving Pipelines" (arXiv 2310.03714) [fetched by research agent]: "we introduce DSPy, a programming model that abstracts LM pipelines as text transformation graphs"; dspy.ai: "Compile your program against a metric."
- **Core claim**: abstract LM pipelines as typed declarative signatures and let a compiler optimize prompts/demonstrations against a metric — the team stops hand-writing prompts the way it stopped writing assembly.
- **The project under this paradigm**:
  - The seven abstractions become typed Signatures; the denotation pipeline gains a second back-end — compile each abstraction into prompts and bootstrapped demonstrations, instead of C17 update code — the abstraction layer becomes paradigm-portable (the strongest external validation of essence-enumerated typed abstractions, from an unexpected direction).
  - The intent log becomes training material; the engine becomes self-improving against ledger-derived metrics (coherence rate, repair success) — the attention ledger becomes the objective function.
  - T1/T2 survive intact: DSPy optimizes the semantic layer while control flow stays imperative code — the most kernel-compatible paradigm in the cluster.
- **Eye-opener**: the same typed abstraction set could compile to C17 handlers OR to prompts — "program, don't prompt" is the corpus-first form's mirror image in the LLM world.
- **Tension**: it demotes correctness from theorem to metric; falsifiable T1–T3 become evaluation harnesses to optimize, not invariants to prove.

#### F6. LangGraph vs AutoGen vs CrewAI — the conversation runtime was tried and retired

- **Source**: [LangGraph docs](https://docs.langchain.com/oss/python/langgraph/overview) [fetched by research agent]: "LangGraph is a low-level orchestration framework and runtime for long-running, stateful agents. You define workflows as graphs of shared state, nodes, and edges"; [Microsoft AutoGen docs](https://microsoft.github.io/autogen/stable/) [fetched by research agent]: "AutoGen was developed for research and experimentation; we continue to advise against production use"; [CrewAI docs](https://docs.crewai.com/introduction) [fetched by research agent].
- **Core claim**: three rival orchestrations — graph state machines (durable execution, checkpoints, time travel), literal multi-agent conversation (runtime = group chat), role-based crews; the graph paradigm won, and AutoGen, whose runtime primitive was conversation, was archived by its own maker.
- **The project under this paradigm**:
  - Under LangGraph: a turn becomes a checkpoint; the kernel becomes a checkpointer + state schema; "time travel" is the replay machinery productized as a runtime feature — the derivation track's PROV exists as a commodity.
  - Under AutoGen (the counterfactual): the app would literally be a group chat — UI state emerging from agent-to-agent messages, the closest industrial literalization of "UI is a conversation" — and its archival is the industry's verdict on unconstrained conversation as a RUNTIME.
  - CrewAI's compromise (crews + deterministic flows) independently rediscovers the repo's split of deterministic inner loop and agentic outer loop.
- **Eye-opener**: the one major paradigm that equated running software with conversing was retired to production unreliability — external evidence that conversation needs a kernel UNDERNEATH rather than being the kernel itself; the thesis should be read as "conversation as protocol over kernel-supervised turns," not "conversation as runtime."
- **Tension**: it inverts the thesis's framing rather than refuting it — the conversation survives as protocol, and the kernel supplies the turns.

#### F7. MemGPT -> Letta — the kernel as pager; sleep-time compute

- **Source**: Packer et al., "MemGPT: Towards LLMs as Operating Systems" (arXiv 2310.08560) [fetched by research agent]: "we propose virtual context management, a technique drawing inspiration from hierarchical memory systems in traditional operating systems" and the system "utilizes interrupts to manage control flow between itself and the user"; Letta, [memory blocks](https://www.letta.com/blog/memory-blocks) and [sleep-time compute](https://www.letta.com/blog/sleep-time-compute) [fetched by research agent]: "Reasoning during sleep time transforms 'raw context' into 'learned context', which can be used later during test time."
- **Core claim**: treat the context window as RAM — an OS-inspired layer pages data between in-context and external memory; Letta productizes it as named, budgeted, agent-editable memory blocks plus offline "sleep-time" reasoning that rewrites memory during downtime.
- **The project under this paradigm**:
  - The kernel becomes a pager: turn-commit becomes a page-in/commit cycle; main-context ↔ recall-storage moves become first-class kernel operations; each abstraction declares residency (always-resident block vs paged) and carries a character budget.
  - T2 gains an off-peak twin: sleep-time compute pre-derives ("learns") views while the user is away, driving per-turn recompute toward zero — recompute amortized into idle time; the ledger becomes a placement policy priced by expected reuse.
  - MemGPT's "interrupts to manage control flow between itself and the user" is nearly verbatim the inner loop's description — a conversation kernel already exists in the LLM world, but it pages tokens, not typed values.
- **Eye-opener**: Letta's blocks are REWRITTEN IN PLACE by the agent; the repo's log is append-only with immutable cuts — curation-by-rewrite vs curation-by-provenance is the sharpest record-semantics fork in the survey.
- **Tension**: self-editing state has no tamper-proofing — the exact guarantee a causal cut exists to provide.

#### F8. Zep/Graphiti + Mem0 — the record as re-synthesized temporal graph

- **Source**: Rasmussen et al., "Zep: A Temporal Knowledge Graph Architecture for Agent Memory" (arXiv 2501.13956) [fetched by research agent]: "Graphiti — a temporally-aware knowledge graph engine that dynamically synthesizes both unstructured conversational data and structured business data while maintaining historical relationships"; Chhikara et al., "Mem0" (arXiv 2504.19413) [fetched by research agent]: "a scalable memory-centric architecture... dynamically extracting, consolidating, and retrieving salient information from ongoing conversations."
- **Core claim**: agent memory should be an external service: a continuously re-synthesized, temporally-aware knowledge graph (Zep) or a salience-managed fact store (Mem0) — not a log.
- **The project under this paradigm**:
  - The intent log changes ontology: history becomes a graph of facts with valid-time intervals; a causal cut becomes a graph snapshot query ("what was true at C?"); tiered joins become temporal graph traversals.
  - Relation (of the seven) becomes a literal graph edge; Estimate becomes a node with validity intervals — the abstractions map naturally, disturbingly so.
  - T3 repair becomes graph surgery: contest = attach an invalidation edge; repair = a superseding fact edge — the protocol reduces to edge metadata.
- **Eye-opener**: Zep's move implies the log is not the record — the continuously re-synthesized graph is, and the log is merely feedstock; this is the strongest current inversion of the repo's evidentiary hierarchy, and it deserves a named answer rather than a silence.
- **Tension**: distillation is lossy and mutable — the opposite of immutable causal cuts; T2-style determinism survives only in the meta-layer (who-knew-what-when is itself graph-encoded).

#### F9. OpenAI Swarm -> Agents SDK — handoff as protocol primitive

- **Source**: [Swarm README](https://github.com/openai/swarm) [fetched by research agent]: "It accomplishes this through two primitive abstractions: Agents and handoffs. An Agent encompasses instructions and tools, and can at any point choose to hand off a conversation to another Agent." / "Swarm runs (almost) entirely on the client and, much like the Chat Completions API, does not store state between calls"; the [Agents SDK](https://openai.github.io/openai-agents-python/) and its [handoffs](https://openai.github.io/openai-agents-python/handoffs/) docs [fetched by research agent].
- **Core claim**: the minimal agent runtime is agents + handoffs + guardrails; Swarm (the educational prototype) kept no state at all — the runtime provides no coherence guarantees, ever.
- **The project under this paradigm**:
  - The unit of decomposition becomes the agent, not the abstraction: Actor absorbs the other six as tools on its belt; the uptake protocol becomes a typed tool call (offer = tool schema, uptake = callback, contest = input filter) — a speech-act-theory productization strikingly close to T3's protocol moves, but with CUSTODY TRANSFER instead of mutual repair.
  - A handoff moves ownership and drops context; a repair move keeps both parties in a shared causal cut — transfer vs negotiation is the clean statement of the difference.
  - The "no state between calls" honesty means the kernel's coherence guarantees must be rebuilt application-side — i.e., there is a market for exactly the guarantees the instrument registers.
- **Eye-opener**: the industry productized the outer loop's SKELETON (offer/response/escalation) without its semantics (uptake verification) — the missing half is precisely teach-back.
- **Tension**: guardrails validate INPUTS and OUTPUTS around a call; the uptake protocol validates UNDERSTANDING between two turns — different joints, and only one of them is on any roadmap.

#### F10. Cognition, "Don't Build Multi-Agents" — the single-context counter-thesis

- **Source**: Walden Yan (Cognition), [cognition.ai/blog/dont-build-multi-agents](https://cognition.ai/blog/dont-build-multi-agents) (Jun 12, 2025) [fetched by research agent]: "Share context, and share full agent traces, not just individual messages" / "Actions carry implicit decisions, and conflicting decisions carry bad results."
- **Core claim**: two principles — share full traces, not summaries; actions carry implicit decisions — imply that single-threaded linear agents are the only reliably coherent architecture; multi-agent designs compound miscommunication.
- **The project under this paradigm**:
  - The project becomes single-agent by construction: the kernel curates one context for one linear agent; the attention economy becomes one agent's budget — no market, no volunteering.
  - The causal cut gains a job description: a cut is exactly the full trace you must hand any helper — the minimum shareable context unit that prevents summary-induced miscommunication.
  - **T2 is re-theorized as decision consistency**: dependency-level ordering exists so that no two simultaneously visible values encode conflicting implicit decisions — "glitch-free" means "decision-consistent," a conversational justification of T2 that is independent of performance. This is the single strongest external reframe in the survey.
  - The outer loop survives but is rationed: cross-context negotiation risks conflicting assumptions, so repair stays inside one context whenever possible.
- **Eye-opener**: the multi-agent/handoff/blackboard paradigms and this counter-thesis cannot both be right at once; the kernel's protocol has to decide which regime it is FOR — and the corpus (which exhibits both classes, per the registered stigmergy-vs-conversation tension) says: both, never at the same turn.
- **Tension**: it flatly contradicts F6's graph paradigm, F9's handoffs, and the blackboard revival — and demotes the outer loop from a negotiation of parties to an agent negotiating with itself.

#### F11. Generative UI + LUMOS — who authors the interface?

- **Source**: [Vercel AI SDK, Generative User Interfaces](https://ai-sdk.dev/docs/ai-sdk-ui/generative-user-interfaces) [fetched by research agent]: "Generative UI is the process of connecting the results of a tool call to a React component."; Thota, "LUMOS" (arXiv 2606.30697) [fetched by research agent]: "Humans benefit from pixels, icons, windows, visual grouping, mouse movement, and keyboard shortcuts; AI agents instead need compact semantic state, grounded identifiers, and reliable feedback."
- **Core claim**: two mirror paradigms — generative UI makes the interface MODEL OUTPUT (components streamed per turn), while LUMOS makes the interface AGENT INPUT (operating systems must expose semantic blueprints, not pixels).
- **The project under this paradigm**:
  - Under generative UI, the denotation pipeline reverses: the model selects the component each turn; the seven abstractions become the typed palette; "compile the app ahead of time" becomes "generate the app per turn" — and T1 dissolves into streaming (skeleton -> filled), a latency dial instead of an invariant.
  - Under LUMOS, the abstractions become exactly the semantic blueprint layer — stable identifiers, roles, values, affordances — and the public API becomes agent-facing FIRST, human-facing second; the typed abstraction set becomes the inter-agent protocol.
- **Eye-opener**: between "model -> UI" and "UI -> agent," WHO AUTHORS THE INTERFACE becomes the defining axis of 2026 UI engineering — and a typed-abstraction substrate is a plausible currency for both directions, which no mainstream UI library can say.
- **Tension**: per-turn regeneration makes T2 meaningless (values re-emerge by regeneration) and reduces "UI is a conversation" to "UI is a stream of utterances" — coherence becomes a prompting concern, not a kernel concern.

#### F12. The blackboard revival + CoALA — cognitive architecture returns

- **Source**: Salemi et al., "LLM-Based Multi-Agent Blackboard System for Information Discovery in Data Science" (arXiv 2510.01285, 2025) [fetched by research agent]: "a central agent posts requests to a shared blackboard, and autonomous subordinate agents — either responsible for a partition of the data lake or retrieval from the web — volunteer to respond based on their capabilities"; Sumers et al., "Cognitive Architectures for Language Agents (CoALA)" (arXiv 2309.02427) [fetched by research agent]: "CoALA describes a language agent with modular memory components, a structured action space to interact with internal memory and external environments, and a generalized decision-making process to choose actions."
- **Core claim**: Hearsay-II's orchestration is back (specialists volunteer on a shared board — no orchestrator needs to know everyone's skills); and the whole agent space is converging on classical cognitive architecture vocabulary (memory modules, action spaces, decision procedures).
- **The project under this paradigm**:
  - The intent log becomes the shared board and tools become knowledge sources — T2's ordering becomes one heuristic among volunteers' self-assertions, provability traded for extensibility (see B4 for the full projection).
  - CoALA's frame gives the mapping table a rival vocabulary: seven abstractions ↔ memory modules + action space + decision procedure — a re-derivation experiment waiting to be run, and a second mapping table the ADR's claim would have to beat.
- **Eye-opener**: the revival makes the intent log a coordination surface for heterogeneous minds rather than the record of one shared mind — the same data structure, a different theory of WHO IS SPEAKING.
- **Tension**: volunteering replaces dependency-level ordering — the determinism T2 stakes its truth on; participants stop sharing one causal cut.

**Cluster F message**: the LLM-era cluster converged on a new scarce resource — the model's finite, rot-prone, cache-priced context — and rebuilt the whole stack around it: kernel (context manager), compiler (optimize against metrics), memory hierarchy (paged blocks, temporal graphs), protocol (handoffs, guardrails). Under any of them, the project's kernel/ledger/repair loop survives but is RE-HOMED — as curator, compiler target, checkpointer, pager, or blackboard. Two findings cut deepest: AutoGen's archival shows that literal conversation-as-runtime was tried and retired (conversation endures as protocol, not kernel), and Cognition's counter-thesis gives T2 a decision-consistency justification independent of performance. The gravest threat is methodological, not architectural: the simplest-solution doctrine questions proving theorems before production needs them.

---

## 4. The impact matrix

Each row projects ONE paradigm onto the project's load-bearing properties. No row is "right"; each row is a world the project could have inhabited.

| # | Paradigm (§) | State lives in (Q1) | The kernel becomes | The turn (T1) becomes | The record becomes | Repair (T3) becomes | What the project loses |
|---|---|---|---|---|---|---|---|
| 1 | Elm MVU (A1) | one immutable model | an update function | a Msg (trivial) | a time-travel log of models | an app convention | declared dependencies; propagation theorems |
| 2 | Datomic/Datalog (A2) | immutable facts, time-in-index | schema + query planner | a transaction | the fact store itself | assert/retract | typed protocol states; readable derivation |
| 3 | miniKanren (A3) | logic variables | a search over relations | unstateable (re-run, not commit) | a constraint store | searching admissible uptake | frame budget; exactly-once |
| 4 | Tar Pit FRP (A4) | essential state only | derivation-only views | implicit (no update path) | essential facts | N/A (no negotiation) | the outer loop entirely |
| 5 | Spreadsheet/FlashFill (A5) | cells + formulas | the recalc engine | recalc-at-commit | the sheet | #REF! (none) | the protocol; offer/uptake |
| 6 | Iverson notation (A6) | the notation itself | a notation calculus | one line of notation | the program text | one glyph | accessibility to non-adepts |
| 7 | Type-driven (A7) | the type as plan | a checker | a typestate transition | typed log entries | a type error + guided refinement | human-side uptake (untypeable) |
| 8 | Event sourcing (B1) | the append-only log | a fold over the log | a transaction boundary | the system of record | a compensating event | offers (facts, not negotiations) |
| 9 | Differential dataflow (B2) | differences over partially ordered time | a dataflow graph | an antichain point | arranged differences | collection diffs | initiative (the data decides) |
| 10 | Erlang/OTP (B3) | process states | a supervision tree | mailbox batching discipline | per-process mailboxes | a restart (amnesic) | shared turn; mnemonic repair |
| 11 | Blackboard (B4) | the shared board | a scheduler of volunteers | an agenda ordering | the board + its history | board overwrite with provenance | provable ordering; frame budget |
| 12 | Subsumption (B5) | per-layer states | subsumption rules | per-layer instants | none (no record) | layer suppression | the derivation track entirely |
| 13 | Linda (B6) | tuple space | tuple matcher | bolted-on transactions | the space itself | tuple replacement | batch visibility; meaning |
| 14 | DOD/ECS (B7) | packed columns | a topological sweep | one cache-friendly pass | packed indices | N/A | every outer-loop question |
| 15 | µ-kernel/seL4 (B8) | outside the kernel | IPC + minimal TCB | an IPC round | message queues | a supervised restart | cooperative protocol (isolation instead) |
| 16 | TLA+ (B9) | the spec | a model-checked machine | a state-machine step | the spec itself | a spec'd exception | negotiated meaning (grammar only) |
| 17 | Smalltalk (C1) | inside objects | a message post office | a scheduling accident | message logs | a re-sent message | coherence theorems T1/T2 |
| 18 | Self/morphic (C2) | the live image | a grab target | one direct edit | undo stacks | direct re-edit | append-only record; causal cuts |
| 19 | Image-based dev (C3) | the running image | the image itself | unnecessary (no stop) | the image's own state | live surgery | replay/reconstruction; gates |
| 20 | 3-Lisp/MOP (C4–C5) | levels + metaobjects | a metaobject layer | a level boundary | the meta-level view | a meta move | theorem stability under reflection |
| 21 | ocap/E (C6) | references (permission = possession) | a capability exchanger | a promise resolution | capability transfer logs | capability revocation | what acts MEAN (who, not what) |
| 22 | STEPS (C7) | domain languages | a meta-medium | a DSL phrase | the DSL programs | re-editing the DSL | adoption path (the known STEPS gap) |
| 23 | Parnas/Naur/Conway (D1–D3, D8) | the team's theory | a decision-hiding boundary | a hidden decision | the doc corpus as theory | a theory rebuild | protocol visibility; cross-boundary uptake |
| 24 | Brooks/Alexander (D3–D4) | misfit variables | a misfit-cluster map | one misfit resolution | the pattern language | a re-designed fit | nothing mechanical — a method change |
| 25 | Nelson/Knuth/notebooks/wiki (E1–E5) | the record itself | the record's metabolism | a visible diff / edit | the primary artifact | an edit with provenance | commit semantics (in the weak members) |
| 26 | Zettelkasten/evergreen (E6) | linked evergreen notes | a thinking partner | a revisited note | a REWRITTEN note | revising the note | append-only immutability |
| 27 | Darcs/Pijul (E7) | patch algebra | patch composition | an atomic patch bundle | the patch stream | patch inversion | negotiating meanings (commuters, not negotiators) |
| 28 | LLM OS/AaOS (F1) | the model's context | a device driver | one inference pass | context, swept at reboot | telemetry, not theorems | determinism; provability |
| 29 | Context engineering/Manus (F3–F4) | the curated window | a curator + pager | a cache-prefix checkpoint | compacted notes + log feed | compaction with audit | lossless history; join exactness |
| 30 | DSPy (F5) | typed signatures | an optimizing compiler | an optimized pass | traces + demonstrations | metric-guided recompile | theorem -> metric downgrade |
| 31 | LangGraph (F6) | graph state | checkpointer + state schema | a checkpoint | durable state history | interrupt + human resume | the conversation as living metaphor |
| 32 | MemGPT/Letta (F7) | paged memory blocks | a pager | a page-in/commit cycle | agent-rewritable blocks | sleep-time rewrite | provenance; tamper-proof history |
| 33 | Zep/Mem0 (F8) | temporal knowledge graph | a query engine | a graph snapshot | the re-synthesized graph | invalidation edges | immutable causal cuts |
| 34 | Swarm/Agents SDK (F9) | the agent's thread | a handoff router | a tool-call round | filtered handoff context | typed escalation | shared-cut mutual repair |
| 35 | Cognition (F10) | ONE shared context | a single-context curator | the only turn there is | the full trace | staying in-context | multi-party outer loop; parallelism |
| 36 | Generative UI/LUMOS (F11) | model output / semantic blueprint | a palette + serializer | a streamed completion | the component stream / blueprint | regeneration | pixel determinism; offline |

Read as one sentence: the rows agree on almost nothing EXCEPT the last column — every paradigm, taken alone, loses something the project currently holds; and the project's actual position (log + typed abstractions + turn/protocol kernel + gates) is a COMPOSITE of rows 8, 16, 21, 24–25, and 27. That is the survey's central empirical finding: no single row subsumes it — which is why every previous "replace" contest returned parity-or-absorbed.

---

## 5. Cross-cutting findings (what the impact question surfaces that the selection question could not)

1. **The "kernel" is decided by the time question.** Four traditions use the same name ("conversational kernel" 1998; MemGPT 2023; Karpathy's LLM OS 2023; `conv/` 2026) for four different kernels — app-coordinator, pager, model-runtime, turn-instrument. What differs is Q4 (where time lives): registration tables, context epochs, inference passes, log ticks. **Impact**: before any paradigm migration, decide the time question — everything else about "kernel-ness" follows.
2. **Every tradition independently prices the same missing joint.** Systems paradigms have records without protocols (B1, B2, B6); interaction/document paradigms have protocols or records but not theorems (E-cluster, F6); the LLM era has neither — it has TEAMS (F2, F3). The conversation thesis sits at an intersection every tradition walks around — a claim the three previous passes made from the repo's own shelves, which the from-zero pass now triangulates from ~50 external sources that do not know of each other.
3. **The determinism asymmetry is the project's moat and its adoption barrier.** AaOS's "ring 0 by default" finding (F1) and AutoGen's retirement (F6) show the industry shipping the EAGER degenerate case at scale, then paying for it. The turn/uptake theorems are the only offer in the survey that is provable — and the industry's doctrine (F2) says provability is premature. Both facts are true at once, and the promotion criteria hold exactly this balance (measure first, then ship).
4. **Two security ontologies are on the table.** Capability-as-reference (C6) vs guardrail-as-validator (F9). The uptake protocol is expressible in both, but they differ in what an "offer" is: a key handoff vs a schema-validated call. **Impact**: the kernel's permission model must pick, and the pick shapes the whole agent-facing API.
5. **The record is under three simultaneous pressures.** Compaction (F3: lossy by design), rewriting (F7, E6: agent-editable blocks, evergreen notes), re-synthesis (F8: the graph is the record, the log is feedstock). The repo's append-only causal cut is now a STANCE against the direction of every 2025–26 production system — defensible (prefix-stability is worth 10x per F4; provenance is worth trust per C6), but it needs a named defense, not an assumption.
6. **T2's strongest external justification is conversational, not computational.** Cognition's "actions carry implicit decisions, and conflicting decisions carry bad results" (F10) re-derives glitch-freedom as decision-consistency — T2 means no two simultaneously visible values encode conflicting implicit decisions. This is a justification a review committee, a user, and a cache engineer can all accept in their own terms — and the ADR never states it.
7. **The conversation thesis survives — as protocol, not runtime.** The only industrial conversation-as-runtime was archived by its own maker (F6); the surviving conversation-shaped things are protocols over kernels (handoffs, interrupts, repair moves). The honest refinement of the repo's claim: the conversation is the PROTOCOL the kernel's turns carry, not a claim that the runtime converses.

---

## 6. What the impact analysis implies (synthesis; research-level, no decision registered)

### 6.1 The primary implication: the seven questions belong in the ADR template

The survey's central practical finding is not any single row but the coordinate system itself (§2): paradigm choice is a default-assignment over seven questions, and the repo has been adjudicating paradigms ONE AT A TIME without the questions written down. The cheapest actionable output of this pass: add the seven questions (or the matrix's six columns) to the ADR template's Essence Check — every future paradigm proposal answers Q1–Q7 explicitly, and "replacement" arguments become visible as default-reassignments.

### 6.2 Six reallocations the survey makes testable (each with its own falsifier, per house style)

1. **Time ← patch algebra (E7).** Re-express the intent record as a patch stream; turn = atomic patch bundle; contested uptake = the algebra's conflictor. Falsifier: does tiered join re-express as patch commutation over cuts with LESS code (criterion b's own bar)?
2. **Permission ← capabilities (C6, F9).** Agent/tool access as unforgeable references; uptake as capability grant; gates as project governance, not API security. Falsifier: express an MCP-style tool authorization story as capability flow with less machinery than guardrails.
3. **State ← valid-time facts + differential maintenance (A2, B2, F3).** The ledger as Datalog-shaped facts with token prices; derived context as incrementally maintained views; compaction as priced eviction with an audit of what was dropped. Falsifier: ledger-as-IVM re-derives an existing corpus pattern with less code.
4. **Coordination ← the blackboard agenda, ABOVE the turn (B4, F12).** Volunteers within a committed turn, never across: the agenda schedules knowledge-source activations INSIDE the turn cycle, so T2's ordering survives at the commit boundary while volunteer extensibility arrives inside it.
5. **Self ← one reflective step, the MOP-shaped mapping table (C4–C5).** The enumeration-growth problem (5->9->10 categories) becomes a meta-hook question: is the next recurring concern a category or a meta-hook? The mapping table is the metaobject layer's first citizen.
6. **Method ← Meadows' ladder + Brooks' essential/accidental split (D3, D9).** State explicitly which promotion criterion prices which complexity kind, and whether a proposed intervention is parameter-, rule-, or information-flow-level. Falsifier (for the whole research program): if the paradigm passes change no rule and no information flow in the shipping repo, they were parameter-level events wearing paradigm costumes.

### 6.3 The counterweights the survey insists on carrying

- **Anthropic's simplest-solution doctrine (F2)**: the strongest external challenge is to the ORDER of work, not the architecture — the promotion criteria are the answer and must stay honest (measure first).
- **Gabriel's adoption physics (D5)**: a paradigm instrument that cannot be distributed worse-is-better (single file, copy-in, zero deps) cannot cross the chasm; the spike already satisfies the shape — the distribution half is unexplored.
- **Naur's theory-death warning (D2)**: the corpus-first form is the team's externalized theory; evergreen discipline (E6) vs frozen research records is a real decision the repo has not made consciously.
- **The dead paradigms' lesson** (image machines, HyperCard, zzstructure, Eve — this pass adds three to the registered one): formal excellence without an owner/distribution strategy dies; the repo's gates culture is necessary and insufficient.

### 6.4 What this pass does NOT recommend

No paradigm swap. The corpus-first form survives the from-zero pass untouched — no cluster produced a rival FORM, a finding now triangulated from a different question than the web excavation's null result: the selection question found no rival, and the impact question finds the current position to be a composite no single row subsumes. What the pass adds to the standing program is (a) the seven-question coordinate system, (b) six testable reallocations, (c) T2's decision-consistency justification, (d) the record-pressure defense assignment, and (e) the "protocol, not runtime" refinement of the thesis.

---

## 7. What this document does NOT claim (the honesty ledger, restated)

1. **No ranking, no replacement verdicts, no decision.** The impact bullets are ANALYSES — projections from each paradigm's own literature, not experiments. They are falsifiable the way interpretations are (by finding the projection wrong), not the way theorems are.
2. **Citation quality is tiered, honestly.** [fetched] = page fetched this pass (Meadows; the cluster-F research agent's fetches, marked inline). [search-hit] = URL and quoted excerpt verified via search-result content; several classic quotes (Parnas, Lamport's Guindon, Armstrong, NSB, Knuth, Atkinson, Iverson's criteria list, Pijul's pitch) are verbatim from retrieved excerpts of primary PDFs. [unverified-book] = print classics cited by title/year with online exegesis (Notes on the Synthesis of Form; Computer Lib/Dream Machines; MOP; Genera histories). No URL was invented; no quote was written from memory alone.
3. **Retrieval failures are disclosed.** Five subagent dispatches failed (infrastructure timeouts); the FoC community catalog and Waterken's primary pages were NOT retrieved — both are registered gaps, not silent omissions. The cluster-F quotes were fetched by a subagent and not independently re-verified.
4. **Contradictions are held open, deliberately** (the previous pass's own discipline): Cognition's single-context thesis vs. the blackboard/handoff revival (which regime is the kernel FOR?); Letta's rewrite-in-place memory vs. the append-only cut (which curation?); Anthropic's workflow doctrine vs. the paradigm-first method (which order of work?); worse-is-better distribution vs. gate-governed admission (which community physics?); Brooks' "endure essence" vs. the thesis' "protocolize essence" (the standing wager).
5. **The Chinese-language channel produced one usable source** (a long-form Alan Kay essay, cited in §8) — thin coverage, honestly noted; the pass's sources are predominantly Anglophone, the same sampling confession the v4-clean limitations section already carries.

---

## 8. The verified reading list (grouped; tags as in §7.2)

**Patents (§1.2)**
1. US 7,729,916 B2 / US 6,839,896 B2 / JP2002526855A — "Conversational computing via conversational virtual machine" (priority 1998-10-02). https://patents.google.com/patent/US7729916B2/en [search-hit]
2. US 2003/0088421 A1 (family member). https://patentimages.storage.googleapis.com/d2/0f/61/d2bd5c581a0045/US20030088421A1.pdf [search-hit]

**Cluster A — computation and notation**
3. Czaplicki, "Elm: Concurrent FRP for Functional GUIs" (2012). https://elm-lang.org/assets/papers/concurrent-frp.pdf [search-hit]
4. archpatterns.io MVU entry (pattern summary). https://archpatterns.io/patterns/mvu [search-hit]
5. Datomic home page. https://www.datomic.com [search-hit]
6. Hickey, "The Database as a Value" (Datomic videos page). https://docs.datomic.com/resources/videos.html [search-hit]
7. Byrd, "Relational Programming in miniKanren" (PhD diss., IU, 2009). https://scholarworks.iu.edu/dspace/bitstreams/27f1ebb8-5114-4fa5-b598-dcfaddfd6af5/download [search-hit]
8. Moseley & Marks, "Out of the Tar Pit" (2006). https://curtclifton.net/papers/MoseleyMarks06a.pdf [search-hit]
9. Recurse Center, "Paper of the Week: Out of the Tar Pit". https://www.recurse.com/blog/51-paper-of-the-week-out-of-the-tar-pit [search-hit]
10. Iverson, "Notation as a Tool of Thought" (1979/80). https://www.eecg.utoronto.ca/~jzhu/csc326/readings/iverson.pdf [search-hit]
11. Polozov et al. line, "Program Synthesis in the Industrial World" (EPFL, 2016). https://formal.epfl.ch/synt/2016/papers/paper07.pdf [search-hit]
12. Brady, Type-Driven Development with Idris, ch. 1 (livebook). https://livebook.manning.com/book/type-driven-development-with-idris/chapter-1/ch01table03 [retrieved excerpt]
13. Idris home page (incl. the "Programming as Conversation" EPSRC grant). https://www.idris-lang.org/ [retrieved excerpt]

**Cluster B — systems, state, correctness**
14. Fowler, "Event Sourcing" (bliki). https://martinfowler.com/eaaDev/EventSourcing.html [search-hit]
15. SoftwareMill, "3 reasons to adopt event sourcing" (the inside-out summary). https://blog.softwaremill.com/3-reasons-to-adopt-event-sourcing-89cb855453f6 [search-hit]
16. McSherry et al., "Differential Dataflow" (CIDR 2013). https://www.cidrdb.org/cidr2013/Papers/CIDR13_Paper111.pdf [search-hit]
17. McSherry, differential dataflow blog (2015). http://www.frankmcsherry.org/differential/dataflow/2015/04/07/differential.html [search-hit]
18. Timely dataflow book. https://timelydataflow.github.io/differential-dataflow [search-hit]
19. Armstrong, "Making reliable distributed systems..." (2003). https://erlang.org/download/armstrong_thesis_2003.pdf [search-hit]
20. Blackboard Systems (tcl-lang wiki, incl. Hearsay-II origin note). https://wiki.tcl-lang.org/page/Blackboard+Systems [search-hit]
21. Brooks, "Intelligence without representation" (1991). https://people.csail.mit.edu/brooks/papers/representation.pdf [search-hit]
22. Gelernter, "Generative communication in Linda" (TOPLAS 1985). https://dl.acm.org/doi/10.1145/2363.2433 and http://cseweb.ucsd.edu/groups/csag/html/teaching/cse291s03/Readings/p80-gelernter.pdf [search-hit]
23. Acton, "Data-Oriented Design and C++" (CppCon 2014). https://cppcon.org/2014/07 and the CppCon 2014 slides on GitHub [search-hit]
24. Liedtke, "On µ-Kernel Construction" (SOSP 1995). https://www.cs.fsu.edu/~awang/courses/cop5611_s2026/microkernel.pdf [search-hit]
25. Klein et al., "seL4: Formal Verification of an OS Kernel" (SOSP 2009). https://www.sigops.org/s/conferences/sosp/2009/papers/klein-sosp09.pdf [search-hit]
26. Lamport, Specifying Systems (2002). https://lamport.azurewebsites.net/tla/book-21-07-04.pdf [search-hit]

**Cluster C — objects, images, reflection, capability**
27. Kay's messaging line, via the Stack Overflow compilation and https://blakecrosley.com/blog/engineering-philosophy-alan-kay/ [search-hit]; "The Early History of Smalltalk" (HOPL-II, 1993) [search-hit — canonical ACM entry]
28. Ungar & Smith, "Self: The Power of Simplicity" (OOPSLA 1987). https://bibliography.selflanguage.org/_static/self-power.pdf [search-hit]
29. Smith, "Procedural Reflection in Programming Languages" (MIT LCS TR-272, 1982). https://publications.csail.mit.edu/lcs/pubs/pdf/MIT-LCS-TR-272.pdf [search-hit]
30. Kiczales, des Rivières & Bobrow, The Art of the Metaobject Protocol (MIT Press, 1991). https://mitpress.mit.edu/9780262111584/the-art-of-the-metaobject-protocol [search-hit]
31. Kiczales et al., "Aspect-Oriented Programming" (ECOOP 1997). https://www.cs.ubc.ca/~gregor/papers/kiczales-ECOOP1997-AOP.pdf [search-hit]
32. Miller, "Robust Composition" (PhD thesis, 2006). https://worrydream.com/refs/Miller_2006_-_Robust_Composition.pdf [search-hit]
33. Kay et al., STEPS 2012 Final Report (VPRI TR-2012-001). https://tinlizzie.org/VPRIPapers/tr2012001_steps.pdf [search-hit; also the worrydream mirror]
34. STEPS NSF proposal (VPRI RN-2006-002, Ingalls-deposited). https://www.researchgate.net/publication/277286668 [search-hit]

**Cluster D — design-process philosophies**
35. Parnas, "On the Criteria To Be Used in Decomposing Systems into Modules" (CACM 1972). https://wstomv.win.tue.nl/edu/2ip30/references/criteria_for_modularization.pdf [search-hit]
36. Naur, "Programming as Theory Building" (1985). https://pages.cs.wisc.edu/~remzi/Naur.pdf [search-hit]
37. Brooks, "No Silver Bullet" (UNC TR 86-020). https://www.cs.unc.edu/techreports/86-020.pdf [search-hit]
38. Alexander, Notes on the Synthesis of Form (1964). https://monoskop.org/images/f/ff/Alexander_Christopher_Notes_on_the_Synthesis_of_Form.pdf [search-hit]
39. Gabriel, "Notes on Notes on the Synthesis of Form". https://dreamsongs.com/Files/NotesOnNotesPresentation.pdf [search-hit]
40. Gabriel, "The Rise of 'Worse is Better'". http://www.cs.umass.edu/~emery/classes/cmpsci691st/readings/Misc/Worse-is-Better.pdf and https://www.dreamsongs.com/WorseIsBetter.html [search-hit]
41. Hickey, "Simple Made Easy" (2011), transcript. https://github.com/matthiasn/talk-transcripts/blob/master/Hickey_Rich/SimpleMadeEasy.md [search-hit]
42. Ousterhout, A Philosophy of Software Design (2nd ed. extract). https://web.stanford.edu/~ouster/cgi-bin/aposd2ndEdExtract.pdf [search-hit]
43. Conway, "How Do Committees Invent?" (1968). https://www.melconway.com/Home/pdf/committees.pdf [search-hit]; ACM Queue retrospective: https://queue.acm.org/doi/fullHtml/10.1145/3387945.3395214 [search-hit]
44. Meadows, "Leverage Points" (1999). https://donellameadows.org/archives/leverage-points-places-to-intervene-in-a-system/ [fetched]

**Cluster E — documents, media, versioning**
45. Nelson's CV (zzstructure, 1997). http://hyperland.com/TNvita [search-hit]
46. tednelsonfan.com's retrieved text (intertwingled; zz-cells). https://tednelsonfan.com/llms-full.txt [search-hit]
47. Knuth, "Literate Programming" (1984). http://www.literateprogramming.com/knuthweb.pdf [search-hit]
48. Pérez & Granger, "IPython..." (2007). https://dl.acm.org/doi/10.1109/MCSE.2007.53 [search-hit]
49. "From IPython and Jupyter to IDE-native notebooks" (SciPy proceedings; the 36.4% hidden-state figure). https://proceedings.scipy.org/articles/avte6646 [search-hit]
50. marimo (reactive notebooks). https://marimo.io [search-hit]
51. HyperCard (Wikipedia; Atkinson's quotes). https://en.wikipedia.org/wiki/HyperCard [search-hit]
52. Cunningham, "Wiki Design Principles". http://c2.com/cgi/wiki?WikiDesignPrinciples [search-hit]
53. Smallest Federated Wiki (event note). https://calagator.org/events/tag/wiki [search-hit]
54. Luhmann, "Communicating with Slip Boxes" (1992). http://luhmann.surge.sh/communicating-with-slip-boxes [search-hit]
55. Matuschak, "Evergreen notes". https://notes.andymatuschak.org/z5E5QawiXCMbtNtupvxeoEX [search-hit]
56. Angiuli et al., "Homotopical Patch Theory" (the Darcs lineage). https://www.cs.cmu.edu/~rwh/papers/htpt/jfp.pdf [search-hit]
57. Pijul. https://pijul.org [search-hit]

**Cluster F — LLM-era paradigms (fetched by research agent unless noted)**
58. Anthropic, "Building effective agents" (2024). https://www.anthropic.com/engineering/building-effective-agents [fetched]
59. Anthropic, "Effective context engineering for AI agents" (2025). https://www.anthropic.com/engineering/effective-context-engineering-for-ai-agents [fetched]
60. Ji (Manus), "Context Engineering for AI Agents" (2025). https://manus.im/blog/Context-Engineering-for-AI-Agents-Lessons-from-Building-Manus [fetched]
61. Karpathy, "LLM OS" (2023). https://x.com/karpathy/status/1723140519554105733 [search-hit]; summaries: https://transcripts.wiki/concepts/llm-os/ , https://transcripts.wiki/concepts/software-10-20-30 [fetched]
62. Li et al., "Ring-0 by Default: Agents as Operating Systems" (arXiv 2610.33753). https://arxiv.org/abs/2610.33753 [fetched]
63. Packer et al., "MemGPT" (arXiv 2310.08560). https://arxiv.org/abs/2310.08560 [fetched]
64. Letta, "Memory blocks" and "Sleep-time compute". https://www.letta.com/blog/memory-blocks , https://www.letta.com/blog/sleep-time-compute [fetched]
65. Rasmussen et al., "Zep" (arXiv 2501.13956). https://arxiv.org/abs/2501.13956 [fetched]
66. Chhikara et al., "Mem0" (arXiv 2504.19413). https://arxiv.org/abs/2504.19413 [fetched]
67. OpenAI Swarm README. https://github.com/openai/swarm [fetched]; Agents SDK: https://openai.github.io/openai-agents-python/ , https://openai.github.io/openai-agents-python/handoffs/ [fetched]
68. LangGraph overview. https://docs.langchain.com/oss/python/langgraph/overview [fetched]
69. AutoGen docs (archive notice). https://microsoft.github.io/autogen/stable/ [fetched]
70. CrewAI docs. https://docs.crewai.com/introduction [fetched]
71. Yan (Cognition), "Don't Build Multi-Agents" (2025). https://cognition.ai/blog/dont-build-multi-agents [fetched]
72. Khattab et al., "DSPy" (arXiv 2310.03714) + dspy.ai. https://arxiv.org/abs/2310.03714 , https://dspy.ai [fetched]
73. Vercel AI SDK, "Generative User Interfaces". https://ai-sdk.dev/docs/ai-sdk-ui/generative-user-interfaces [fetched]
74. Thota, "LUMOS" (arXiv 2606.30697). https://arxiv.org/abs/2606.30697 [fetched]
75. Salemi et al., "LLM-Based Multi-Agent Blackboard System" (arXiv 2510.01285). https://arxiv.org/abs/2510.01285 [fetched]
76. Sumers et al., "CoALA" (arXiv 2309.02427). https://arxiv.org/abs/2309.02427 [fetched]

**Chinese-language channel**
77. '·(Alan Kay):the person who drew the human into the sketch' (szhzxw.cn). https://www.szhzxw.cn/198586.html [search-hit]

---

## 9. See also

- [2026-12-05-paradigm-archaeology-review.md](2026-12-05-paradigm-archaeology-review.md) — the content-level pass (can a buried paradigm replace the current one?)
- [2026-12-05-paradigm-form-excavation.md](2026-12-05-paradigm-form-excavation.md) — the form-level pass (what paradigm FORM does Planex actually hold?)
- [2026-12-06-paradigm-web-excavation.md](2026-12-06-paradigm-web-excavation.md) — the open-web form pass (the null result on rival forms; this document triangulates that result from a different question)
- [ADR-0035](../decisions/accepted/ADR-0035-conversation-kernel-spike.md) — the instrument this survey's reference frame includes
