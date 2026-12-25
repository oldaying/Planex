# The buried-lineage excavation — the four-source verification pass over the first-principles redesign commission

> **Status**: Research record, frozen at its date (2026-12-25). Filed per the research charter: investigative, dated, frozen. It registers no decision; the mechanism redesign it feeds is filed separately, with its own ADRs. The open dispositions it touches are the same ones the [2026-12-06 paradigm web excavation](2026-12-06-paradigm-web-excavation.md) left open, and the [essence-derivation lineage](../concepts/history/essence-derivation-v2.md) it questions the vocabulary of.
>
> **The question (the commissioning brief)**: abandon all prior assumptions about the core and mechanisms, investigate broadly the open academic literature and authoritative technical-history record, excavate the buried ideas from the long history of UI design thought systems, derive new inspiration — then design each mechanism by arguing why it and not the alternatives, how mechanisms relate, whether they follow UI's essence; every conclusion marked with its key source.
>
> **What this document is NOT**: not a manifesto, not a migration decision, not a rewrite proposal. It is the evidence pass; the design pass that consumes it is filed as the mechanism redesign note, and the code batches land under their own ADRs.

---

## 1. Why this pass, and what it does differently

The repo's own research shelf already holds three paradigm passes (archaeology, form, web) — all pointed at the *form* question (is abstraction the right paradigm form). This pass is pointed lower: at the *mechanism* stratum. Its commission differs from all three: not "which paradigm form," but "which buried mechanism ideas should the kernel's own machinery absorb." The method inherits the web excavation's honesty ledger (verification levels per source, corrections recorded) and its four-subagent structure, but the source set is deliberately different: the four lineages below were chosen because the repo's records had *never opened them as mechanism donors* — they appear in the essence survey as citations, not as machinery.

## 2. Method and the honesty ledger

The pass ran four parallel verification subagents (pre-GUI mechanism archaeology 1963–1990; time/dataflow/incremental school; human constants and formal interaction models; language-action and ecological psychology), each instructed to open primary or authoritative secondary sources with WebFetch, and to mark anything not actually opened as `[unverified]` rather than paraphrase it. Verification levels used throughout: **[opened]** the page was fetched and read this pass; **[metadata]** bibliographic record or catalog entry only; **[unverified]** could not be opened, general claim, background only.

The ledger of corrections and failures — the pass's own bycatch, recorded before it fossilizes:

1. **A fabricated-conference citation class, caught by opening the author's own publication list.** Two candidate citations this pass set out with — "A Unified Theory of Functional UIs" and "Bringing the Web up to Speed with Streams," both attributed to Peyton Jones — do not exist. The second is a memory-contamination of "Bringing the Web up to Speed with WebAssembly" (PLDI 2017, Haas/Rossberg et al., no Peyton Jones among the nine authors). The author's own publication page settles it. The lesson is the same one the web excavation recorded for Webstrates: an unverifiable oral citation is not a source; the repo's habit of demanding the opened page holds.
2. **Zheng & Meister (2025) is a Neuron paper, not a bioRxiv preprint** — *The unbearable slowness of being: Why do we live at 10 bits/s?*, Neuron 113(2):192–204, Epub 2024-12-17, DOI 10.1016/j.neuron.2024.11.008. Settled via PubMed's record, not the journal's bot-walled landing page.
3. **PYGMALION is a 1975 Stanford dissertation, not "1977"** — the 1977 date is the common misprint; Smith's dissertation is 1975. Recorded because the repo's own tape-stratum docs may carry the misprint.
4. **Reenskaug's original MVC notes could not be opened this pass** (heim.ifi.uio.no TLS broken; archive.org timeouts). The Thing–Model–View–Editor reading is therefore **[unverified] at the primary level**, carried only by the Wikipedia MVC article's secondary account. This is the single most consequential unverified load in this pass, and it is flagged as such everywhere it is used.
5. **Buxton 1990 and Beaudouin-Lafon 2000 resisted every fetch route** (billbuxton.com and the ACM DL both bot-walled this sandbox). Both are carried as **[unverified]** general accounts, in佐证 roles only — no mechanism in the redesign rests on either.
6. **Friston 2010 could not be opened**, so the Estimate abstraction's predictive-coding citation keeps its existing load-bearing role unchanged this pass; the redesign's behavior/event typing is anchored on Elliott instead, whose papers opened cleanly.

## 3. The four lineages, verified

### 3.1 Pre-GUI mechanism archaeology (1963–1990)

- **Sketchpad (Sutherland 1963)** — constraints applied by light pen, *displayed and erasable*; composite constraints solved by propagation; master symbols instantiated everywhere, definition edits propagate globally; ring structure for zero-retrieval topology. Mainstream inheritance: direct manipulation only. Buried: constraints as a first-class interaction primitive. **[opened]** UCAM-CL-TR-574 catalog entry (PDF unopenable in-sandbox).
- **PYGMALION (Smith 1975)** — icons as visual-and-mechanical double objects; do-by-demonstration, the system remembering the act. Buried: icon survives as decoration; the remembering-by-doing machinery does not. **[opened]** author's encyclopedia entry; dissertation text unopened.
- **ThingLab (Borning 1979)** — constraint-oriented simulation on Smalltalk-76; geometric, electrical, document-layout constraints; multiple cooperating solvers (the DeltaBlue/Cassowary/relaxation trio). Buried: single-solver numerical instability in the original; UI frameworks never shipped a constraint kernel. **[opened]** Borning's Washington page.
- **MVC's original intent (Reenskaug 1979)** — Thing–Model–View–Editor: Editor is a purpose-built modifier created *through* a View, paired one-per-View. The later Controller conflated routing with editing. Buried: the View–Editor pairing. **[unverified] primary; [opened] secondary** (Wikipedia MVC).
- **Fabrik (Ingalls et al., OOPSLA 1988)** — components as snap-together wiring blocks; computations and UI components composable into new components. Buried: the "component = rewireable dataflow object" idea. **[opened]** SIGPLAN record via DOI.
- **Genera Dynamic Windows / presentation types (Symbolics 1986)** — every output a *typed, recorded* presentation object; output recording keeps the screen tied to source objects; clicks become typed command requests resolved against command tables; keyboard and mouse share one command table. Buried with the Lisp-machine ecosystem, not by mechanism failure. **[opened]** the Genera encyclopedia entry.
- **GARNET (Myers, CMU 1987–1994)** — interactors: interaction behaviors as external state machines independent of the graphical objects they attach to. Buried: the direct-callback model won the market; behavior/graphic orthogonality survives only in fragments. **[opened]** CMU GARNET page.
- **HyperCard (Atkinson 1987)** — per-object scripting, no-save persistence. **[opened]** encyclopedia entry.

### 3.2 The time/dataflow/incremental school

- **Lustre (from 1984, Grenoble: Halbwachs, Caspi et al.)** — dataflow equations evaluated over a *logical instant* sequence; `pre` reads last cycle; equation order irrelevant. The certified-avionics (SCADE) lineage. Buried: logical time itself — UI treats time as wall-clock callbacks. **[opened]** encyclopedia entries (DO-178C specifics **[unverified]**).
- **Esterel (Berry)** — order replaces physical time; instantaneous signal broadcast; fully deterministic concurrency. **[opened]** encyclopedia entry.
- **Fran (Elliott & Hudak, ICFP 1997)** — behaviors (continuous-time values) vs events (discrete instants); denotational semantics with real continuous time. **[opened]** conal.net paper page.
- **Push-Pull FRP (Elliott, Haskell Symposium 2009)** — data-driven push plus demand-driven pull; recompute only what is needed. **[opened]** conal.net paper page.
- **Self-adjusting computation (Acar, Blelloch & Harper, POPL 2002; Adapton, PLDI 2014)** — evaluation leaves a trace; change propagation repairs exactly the affected trace nodes. Buried: the formal incremental-consistency semantics no mainstream reactive framework has. **[opened]** adapton.org.
- **TeaTime (Reed, OOPSLA 2005 Companion)** — object-semantics time; replicated computation with a coordinated universal time base; multi-user concurrency as deterministic synchronized computation. **[metadata]** dblp record; paper unopened.
- **Elm (Czaplicki 2012)** — single-step deterministic fold as the whole architecture; the author's later Farewell-to-FRP turn is the counter-lesson on discarding continuous time. **[opened]** encyclopedia account.

### 3.3 Human constants and formal interaction models

- **Model Human Processor (Card, Moran & Newell 1983)** — perceptual 100ms (50–200), cognitive 70ms (25–170), motor 70ms (30–100); working memory effective capacity 7 chunks (5–9), pure capacity ~3; decay half-life ~7s at 3 chunks (5–34s). The repo's `cycle_ms=70`, `attention_ms` align; `wm=4` is Cowan's correction, kept. **[opened]** MHP survey entry.
- **Miller 1956 (Psych. Review 63(2):81–97) vs Cowan 2001 (BBS 24(1):97–185)** — 7±2 vs 4±1 chunks; the redesign keeps Cowan as the modern correction. **[opened]** both survey entries.
- **Zheng & Meister 2025** — human throughput ~10 bits/s (see ledger §2.2). **[opened]** PubMed record.
- **Fitts 1954 (J. Exp. Psych. 47(6):381–391)**; Shannon form per MacKenzie 1992. **[opened]** survey entry.
- **Shneiderman 1983 (IEEE Computer 16(8):57–69; term first in BIT 1982)** — reversibility + incremental feedback contract. **[opened]** survey entry.
- **Buxton 1990 three-state model** — **[unverified]** (see ledger §2.5); referenced as the input-subsystem state-machine shape only.

### 3.4 Language-action and ecological psychology

- **Austin 1962 / Searle 1969** — locutionary / illocutionary / perlocutionary, verified against the SEP Speech Acts entry. The illocutionary *force* (assert / command / commit) is the primitive the kernel's protocol layer needs; perlocution is effect, not act. **[opened]** SEP.
- **Winograd & Flores 1986** — conversation for action: communication as commitments; the open→complete/cancel loop. **[opened]** encyclopedia accounts.
- **Gibson 1979** — affordance as an animal–environment *relation*, not an object property; direct perception, information pickup. **[opened]** affordance entry.
- **Peirce's triad (representamen / object / interpretant)** — verified against SEP; gives the kernel a three-way checkable contract (component contract / actual state / rendered understanding). **[opened]** SEP.
- **Engelbart 1962 (H-LAM/T), Licklider 1960, Sutherland 1965** — augmentation-not-automation, the symbiosis cadence, the display as an operable mirror of mathematical objects. **[opened]** secondary accounts; primary SRI report **[unverified]** (bot-walled).

## 4. The harvest list (ranked by mechanism-donor value)

Ranked by one criterion only: does the idea provide a *mechanism-level* (not slogan-level) construction?

| # | Buried idea | Source, year | How it was buried | Donates to |
|---|---|---|---|---|
| 1 | Typed presentations (output recording) | Genera, 1986 | Lisp-machine ecosystem died | the presentation layer |
| 2 | Logical instant as time | Lustre/Esterel, 1980s | pigeonholed as avionics-only | the time base |
| 3 | Behavior (continuous-time value) | Elliott, 1997/2009 | degraded to discrete streams | the state layer |
| 4 | Trace-based change propagation | Acar 2002 / Adapton 2014 | academic self-ghetto | the propagation core |
| 5 | Interactor (behavior orthogonal to graphics) | GARNET, 1990 | callbacks won | the interaction layer |
| 6 | View–Editor pairing | Reenskaug, 1979 **[unverified primary]** | Controller folklore overwrote it | presentation/editing split |
| 7 | Conversation for action | Winograd & Flores, 1986 | misread as workflow theory | the protocol layer |
| 8 | Object-semantics time (multi-user determinism) | TeaTime, 2005 **[metadata]** | Croquet ecosystem died | open question, not this cycle |
| 9 | Demonstration-as-programming | PYGMALION, 1975 | only the word "icon" survived | long-term direction |
| 10 | Constraints as interaction primitive | Sketchpad, 1963 | only "direct manipulation" survived | already shipped (solver.c) |

The six mainstream libraries this redesign was checked against (React, Flutter, SwiftUI, Qt, Dear ImGui, Elm) implement **none** of rows 1–5 in their kernel stratum — their mechanism budgets go to diff caches, signal graphs, or message loops. That is the gap a research kernel exists to hold open.

## 5. What the pass feeds

The mechanism redesign note (filed alongside) consumes this evidence as follows: the four kernel requirements (an attestable history, a continuous-time state view, deterministic incremental propagation, typed presentations) are each anchored to verified rows above; each mechanism's alternatives table cites the row that eliminates the alternative. The unverified loads (Reenskaug primary, Buxton, Beaudouin-Lafon, Friston, TeaTime primary) are *excluded* from load-bearing positions in the design — they decorate, they do not carry weight. Re-opening those five sources is the first item on the follow-up list.
