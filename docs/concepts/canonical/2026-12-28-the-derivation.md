# The derivation — UI essence from a primary definition to the kernel's mechanisms

> **Status**: Canonical position paper. Date: 2026-12-28 (the derivation's
> own date); landed 2027-01-02 by [ADR-0135](../../decisions/proposed/ADR-0135-the-derivation-is-canonical.md).
> The research record it renders — in Chinese, with the complete evidence
> ledger, the not-obtained list and the correction ledger — is
> [`research/2026-12-28-ui-essence-derivation-memo.md`](../../research/2026-12-28-ui-essence-derivation-memo.md);
> every quotation below is carried from it verbatim. The kernel this
> derivation commissioned is [the world route](2026-12-27-world-route.md)'s;
> the four gates are [the mechanism redesign](2026-12-25-mechanism-redesign.md)'s.
>
> **What this document is**: the first principle stated in full. The
> [intent page](intent.md) carries its two answers in one screen; this page
> carries the argument — a primary definition, the constants of one party,
> five necessary conditions, three mechanisms and four laws each through
> the four gates, one formula, and the five-step answer to *how to do UI*.
> **What it is not**: not a survey (that is the research record), not a
> claim that the kernel implements every consequence (that is
> [`state/limitations.md`](../state/limitations.md)).

---

## 1. Method, gates and evidence discipline

### 1.1 The commission and its baseline

The commission: set the project aside as a starting point; begin from zero;
survey the public academic literature and the technical history; excavate the
buried ideas of UI design; then take *UI essence derivation* as the first
principle and answer *what a UI is* and *how to do UI* — for every mechanism
answering *why it and not another*, and saying how the mechanisms connect.

The commissioning baseline, in the owner's words:

> 「加机制」本身不产生价值，机制的总量必须向「UI 的本质」收敛，而不是向「创新清单」膨胀。
>
> *Adding a mechanism produces no value by itself; the total of mechanisms
> must converge toward the essence of UI, not swell toward a list of
> innovations.*

And the four hard gates it fixed (a candidate that fails any one is dropped):

1. **Default refusal.** A new mechanism is *not added* unless it is shown
   that without it the UI essence breaks at some point.
2. **Essence necessity.** Every mechanism must be *deduced* from the first
   principle of what a UI is — not induced from "every other system has one".
3. **The exclusivity argument.** Every mechanism must answer "why it and
   not the other candidates (or no mechanism)".
4. **Evidence-chain discipline.** Every conclusion names a primary source
   (title, venue, year, institution); a second-hand paraphrase does not count.

The gates are used as a test procedure: §2 derives what a UI is and the
**necessary conditions** that follow from it; §3 takes each candidate
mechanism through the four gates; §4 states how the mechanisms connect and
runs the convergence test; §5 answers *how to do UI* with the admitted
mechanisms; §6 lists the refused candidates and their re-admission triggers;
§7 is the evidence ledger, the correction ledger and the not-obtained list;
§8 is an after-the-fact comparison with the kernel that already existed.

### 1.2 Notation

- **Quotations** are verbatim, followed by a bracketed source (author, year,
  venue, page or section); most under forty words, a few definitional
  sentences longer. Every quotation was taken from a primary publication
  the derivation actually opened.
- **Grades.** `[full text]` = the original publication's text was read (or a
  scanned page was transcribed by eye, noted); `[landing page]` = only the
  publisher's or author's abstract; `[metadata]` = bibliographic data only;
  `[second-hand]` = seen only paraphrased in another work. Only `[full text]`
  counts as a design basis; the others go to §7.3 and support no conclusion.
- **Inference.** Any synthesis, analogy or design choice made by the analyst
  is marked **inference** and kept apart from what a source says.
- **How the texts were opened.** The web tools of the derivation session were
  rate-limited throughout; every `[full text]` was retrieved as the original
  file (PDF/PS/HTML) and read after local text extraction; a few PDFs with
  garbled text layers (the Fran paper's first four pages) were transcribed by
  eye from rendered pages, pages 1–2 re-checked by the analyst. No site
  requiring login was visited, no credential used, no repository cloned or
  modified. **"Primary" is judged by whether the original publication's text
  was read, not by the retrieval tool** — recorded as such in §7.

### 1.3 Scope surveyed

| Batch | Topic | Representative sources | Status |
|---|---|---|---|
| A | Primary definitions of UI (medium, purpose) | Sutherland 1963; Engelbart 1962; Kay & Goldberg 1977 | full text read |
| B | The human constants (cognition and time) | Card/Moran/Newell 1983; Hutchins/Hollan/Norman 1985; Shneiderman 1983; Miller 1968; Card/Robertson/Mackinlay 1991; Hollan/Hutchins/Kirsh 2000; Kirsh/Maglio 1994 | see §7 |
| A2 | Lineages buried by the GUI mainstream (constraints, presentation types, generic commands, interactors, command objects) | Sketchpad; Genera/CLIM; Xerox Star; Garnet; Amulet; ThingLab | full text read (Pygmalion, Fabrik, the original MVC note not obtained) |
| C | Machine-side candidate mechanisms (synchronous languages, incremental computation, versioning, build systems, event sourcing, session types) | Lustre; Esterel; FRP; AFP; Adapton; differential dataflow; Naiad; Build Systems à la carte; Honda et al. | full text read (Datalog, TQuel, Hoare, Abowd & Dix not obtained) |
| D | The organization of dialogue (turns, repair, grounding) | Sacks/Schegloff/Jefferson 1974; Schegloff et al. 1977; Clark & Brennan 1991 | full text read (Austin, Searle, Winograd & Flores, Pask, Laurel not obtained) |
| E | UI software-architecture history | Coutaz 1997 (PAC); Myers 1990 (interactors); Garnet; Amulet | full text read (Seeheim, Arch, Dix, Myers 1995, Buxton, Cassowary not obtained) |

Expectations corrected by primary sources, contradictions between sources,
and every not-obtained item are collected in §7.

---

## 2. What a UI is: from primary definitions to necessary conditions

### 2.1 The starting point: the primary definitions first, then the synthesis

**Definition A (the interface is all the mechanisms a dialogue uses).**

> "The key notion, perhaps, is that the user and the computer engage in a communicative dialogue whose purpose is the accomplishment of some task."
> "It can be termed a dialogue because both the computer and the user have access to the stream of symbols flowing back and forth to accomplish the communication; each can interrupt, query, and correct the communication at various points in the process."
> "All the mechanisms used in this dialogue constitute the interface: the physical devices, such as keyboards and displays, as well as computer's programs for controlling the interaction."
> — Card, Moran & Newell 1983, *The Psychology of Human-Computer Interaction*, Lawrence Erlbaum Associates, §1.1, p. 4 (Xerox PARC and Carnegie-Mellon University; the publisher's preview text layer, read to p. 32).

The same page asserts that this character will not be lost to technical evolution: "human-computer interaction is unlikely ever to lose this character of a conversational dialogue." (p. 5)

**This is the first principle the derivation adopts, and it is not the analyst's synthesis** — it is the HCI founding textbook's own definition. Four elements: **a stream of symbols both parties can access**, **a purpose (the accomplishment of a task)**, three abilities (**interrupt, query, correct**), and "the interface = **all the mechanisms** this dialogue uses". The derivation departs from here, not from any system's feature list.

**Definition B (the loop).** "a graphical input coupled to some kind of computation which is in turn coupled to graphical output is a truly powerful tool for education and design." [Sutherland 1963, *Sketchpad: A Man-Machine Graphical Communication System*, MIT PhD thesis, January 1963; the Cambridge University Computer Laboratory electronic edition UCAM-CL-574 (2003, proofread by Sutherland), p. 130] — the title itself says "communication system".

**Definition C (purpose and ownership).** "By "augmenting human intellect" we mean increasing the capability of a man to approach a complex problem situation, to gain comprehension to suit his particular needs, and to derive solutions to problems." "We assume that it is our H-LAM/T system (Human using Lauguage [sic], Artifacts, Methodology, in which he is Trained) that has the capability and that performs the process in any instance of use of this repertoire." [Engelbart 1962, *Augmenting Human Intellect: A Conceptual Framework*, SRI Summary Report, I.A and II.C; a third-party transcription plus the official page fragment] — the capability belongs to the whole system "human + language + artifacts + methodology + training"; the interface's duty is to let the human gain comprehension "to suit his particular needs".

**Definition D (the medium is alive).** "Moreover, this new "metamedium" is active—it can respond to queries and experiments—so that the messages may involve the learner in a two-way conversation." [Kay & Goldberg 1977, *Personal Dynamic Media*, IEEE *Computer*, March 1977, pp. 31–41, Xerox PARC, p. 31]

**Definition E (the interface's unit is a "thread of interaction").** A PAC agent "is intended to convey a thread of interaction" [Coutaz 1997, DSV-IS'97, Springer, pp. 15–32, §3, Clips-IMAG Grenoble].

Four definitions point at one structure — the loop (B), the purpose (C), two-wayness (D), the unit of a thread (E) — and the one taken *as* the definition of the interface is A: **a communicative dialogue and all the mechanisms it uses.**

### 2.2 The human constants: what kind of processor one party is

Definition A does not say what limits the two parties; chapter 2 of the same book does. The values (original figure 2.1, p. 26, checked by eye) are "typical [range]", never constants:

| Human parameter | Value | Source |
|---|---|---|
| Perceptual processor cycle τP | 100 [50–200] ms | fig. 2.1, p. 26 |
| Cognitive processor cycle τC | 70 [25–170] ms | fig. 2.1, p. 26 |
| Working-memory capacity | 3 [2.5–4.1] chunks (another measure 7 [5–9]) | fig. 2.1, p. 26 |
| Working-memory decay (3 chunks) | 7 [5–34] s | fig. 2.1, p. 26 |

Three quotable regularities:

- **Experience has a quantum.** "Two brief pulses of light within a cycle combine their intensities in a more complicated way, but still give a single percept. Thus there is a basic quantum of experience; and the present is not an instantaneous dividing line between past and future, but has itself duration." [Card et al. 1983, p. 32]
- **Deliberate action is serial.** "Thus the cognitive system can be aware of many things, but cannot do more than one deliberate thing at a time." [Card, Moran & Newell 1986, *The Model Human Processor, An Engineering Model of Human Performance*, in *Handbook of Perception and Human Performance* Vol. 1, Wiley, §4.2.3, p. 45-10 — the 1986 restatement of the 1983 model, a scan hosted by a third-party course site, checked by eye]. Cross-task corroboration of the magnitude: "In contrast, central processing appears to be strictly serial: When faced with two tasks in competition, individuals consistently encounter a "psychological refractory period" before being able to perform the second task" [Zheng & Meister 2025, *The unbearable slowness of being: Why do we live at 10 bits/s?*, Neuron 113(2):192–204, Caltech, §7.2 — a review argument, not a new experiment].
- **Action to perception has loop latency.** "The feedback loop from action to perception is sufficiently long (200~500 msec) that rapid behavioral acts such as typing and speaking must be executed in bursts of preprogrammed motor instructions" [Card et al. 1986, §3.1, p. 45-6]. Primary corroboration of the capacity ceiling: "A single, central capacity limit averaging about four chunks is implicated along with other, noncapacity-limited sources." [Cowan 2001, *The magical number 4 in short-term memory*, Behavioral and Brain Sciences 24(1):87–114, University of Missouri].

(*Perception* and its kin are the ordinary words here, not the retired line's abstraction of that name — [`perception`](../../reference/glossary.md#perception) in the glossary's sense.)

And one primary constraint on the designer's side — what makes "the actions the user perceives to be possible" matter more than "what is true": "The designer cares more about what actions the user perceives to be possible than what is true." [Norman 1999, *Affordance, Conventions, and Design*, interactions 6(3):38–43].

**Inference (two primary statements joined).** Lustre decouples the clock from physical time and defines the basic clock as "setting the minimal "grain" of time within which a program cannot discriminate external events, and which corresponds to its response time." [Halbwachs, Caspi, Raymond & Pilaud 1991, Proceedings of the IEEE 79(9):1305–1320]. Card et al. define the human present as a quantum of experience with duration. The two "grains" are the two sides of one interface loop: a machine instant shorter than the human quantum is meaningless; one longer than working-memory decay drops the dialogue. **Inference**: the logical time of an interface should be measured in *a turn the human can discriminate*, not in physical time. No single source says this; it is the joining of two primary statements, and this derivation takes it as the origin of laws three and four (§3.5).

### 2.3 The organization of dialogue: turns, grounding, repair

Definition A says only "can interrupt, query, correct"; how the dialogue itself is organized needs the conversation-analysis literature:

1. **Turns.** "Transitions (from one turn to a next) with no gap and no overlap are common." [Sacks, Schegloff & Jefferson 1974, Language 50(4):696–735, §4.4] Turn-taking is "locally managed, party-administered, interactionally controlled, and sensitive to recipient design" (the abstract).
2. **Grounding.** "In communication, common ground cannot be properly updated without a process we shall call grounding." "The contributor and his or her partners mutually believe that the partners have understood what the contributor meant to a criterion sufficient for current purposes. This is called the grounding criterion." [Clark & Brennan 1991, APA, pp. 127–149] and "people ultimately seek positive evidence of understanding."
3. **Repair.** "An Organization of repair operates in conversation, addressed to recurrent problems in speaking, hearing, and understanding."; "self-correction and other-correction are related organizationally, with self-correction preferred to other-correction."; "In sum: self-initiated repairs yield self-correction, and opportunities for self-initiation come first." [Schegloff, Jefferson & Sacks 1977, Language 53(2):361–382, the abstract and §5.3]

**Inference.** Definition A's "interrupt, query, correct" correspond to these three organizations — interrupt to turns (N2), query to a visible vocabulary of actions (N3), correct to repair (N4); "both have access to the stream" corresponds to common ground (N1). So *what a UI is* has a complete primary answer:

> **A UI is a communicative dialogue between a human and a machine whose purpose is the accomplishment of a task, together with all the mechanisms that dialogue uses; one of its parties is a processor that perceives in quanta of about 100 ms, does one deliberate thing at a time, and holds three or four chunks for a few seconds.**

### 2.4 Necessary conditions: five places where it breaks

Putting definition A's four elements together with the human constants yields the **necessary conditions** of the dialogue. Each is stated with what the human sees when it breaks:

| # | Necessary condition | Derived from | What the break looks like |
|---|---|---|---|
| **N1 The same stream is visible** | There is a state both parties can access; what the human sees is what it is now | Definition A "both … have access to the stream"; §2.2's working-memory capacity and decay (common ground cannot be carried in the head — it must be external, and must stay true) | The picture the human acts on disagrees with the real state; or the human must remember what need not be remembered |
| **N2 Turns do not overlap** | The machine's reaction to a turn is settled whole before present, before the next turn is taken | Sacks et al. "no overlap"; §2.2's quantum of experience (two inconsistent pictures inside one quantum are fused into one percept) and serial action | Intermediate states flash; or the before and after of one operation interleave |
| **N3 Queryable** | What can be done to a seen object is computable from *what it is* | Definition A "query"; Norman 1999 "user perceives to be possible" | The available actions hide inside each widget, unshowable and untestable; a new object type needs a new set of controller code |
| **N4 Correctable** | A turn can be aborted before it completes and returned to before afterwards; the initiator first | Definition A "interrupt, … correct"; Schegloff et al. "self-initiated … come first" | One wrong step can only be continued; or "make it as before" must be hand-written per command |
| **N5 No gap** | The reaction completes within the human constants, or the thread of dialogue is lost | Sacks et al. "no gap"; §2.2's loop latency and working-memory decay | The human cannot tell whether the machine received anything, and resends or leaves |

N1, N2, N4 and N5 are fixed by the structure of dialogue and the human constants; N3 by the ability to query. **There is no sixth**: presentational style, medium, number of collaborators and raw performance are not among them (§2.6).

### 2.5 The buried ideas (what the excavation actually found)

Each item below is in the primary text and is the idea a mechanism was derived from. Calling them *buried* is the analyst's experience-based judgment — in common interface frameworks they are usually not first-class in the kernel; no bibliometric evidence was taken, so this section is narrative, not conclusion.

1. **The interface = all the mechanisms of a dialogue; interrupt, query, correct** (Card et al. 1983, p. 4) → the one-to-one correspondence of N1–N4 with the three mechanisms.
2. **Constraints drawn on the drawing, erasable.** "The conditions themselves are displayed on the drawing so that they may be erased or changed with the light pen language." "Not only does displaying abstractions make it possible for the human user to know that they exist, but also displaying abstractions makes it possible for him to aim at them with the light pen and, for example, erase them." [Sutherland 1963] → rules are visible objects, not dark knowledge in code (N3).
3. **The output history records types; the display is the vocabulary.** "Each time output is done to a dynamic window, one or more presentations are created and saved in the window's history." "It is this classification and translation that gives you context-dependent mouse sensitivity practically "for free."" [Symbolics, *Programming the User Interface* (Genera 8.x)]; "Since the type of the object is known, CLIM knows which operations are appropriate to perform on it." [*CLIM Release 2.0*, Symbolics manual] → the machine side of N3.
4. **Generic commands interpreted by type.** "Star achieves simplicity without sacrificing functionality by having a small set of generic commands apply to all types of data" "Each type of data object interprets a generic command in a way that is appropriate for it." [Johnson, Roberts, Verplank, Smith, Irby, Beard & Mackey 1989, IEEE Computer 22(9), an unofficial mirror] → few verbs × an open set of types.
5. **Interactors: few behaviors, look-independent, with start/stop/abort.** "The observation that makes Interactors feasible is that there are only a few distinct behaviors used in graphical user interfaces." [Myers 1990]; "They are entirely ‘‘look’’ independent; any graphics can be attached to a particular ‘‘feel’’" [Myers et al. 1990, IEEE Computer 23(11):71–85] → M2.
6. **Commands as explicit objects, repeatable on new objects** [Myers & Kosbie 1996, CHI'96] → "a command is a value" in M1.
7. **Repair: self-repair first** [Schegloff et al. 1977] → abort precedes undo, and undo belongs to the initiator.
8. **The clock is not bound to physical time; grain = response time** [Halbwachs et al. 1991] → laws three and four.
9. **Incremental must equal full; eager increment is unfit for interaction** [Acar et al. 2002; Hammer, Khoo Yit Phang, Hicks & Foster 2014, *Adapton*, PLDI 2014, pp. 156–166, University of Maryland] → the admission condition in §6.
10. **Scheduler and rebuilder separated; "at most once"** [Mokhov, Mitchell & Peyton Jones 2020, *Build Systems à la carte*, JFP 30:e11] → M3's settlement.

### 2.6 What is not of the essence

- **Presentational style.** Interactors are "look-independent" (Myers et al. 1990): "looking good" can be replaced without touching behavior; so it is not a kernel mechanism.
- **The medium's content.** Kay & Goldberg's metamedium says the kinds of medium are open; the more open the types, the more a by-type vocabulary is needed (N3) — but the medium itself is not a mechanism.
- **Performance.** Fran separates semantics from implementation precisely so that optimization cannot contaminate semantics (Elliott & Hudak 1997, pp. 1–2); performance is an implementation constraint, not a mechanism (law four).
- **Collaboration.** Definition A's two parties are "the user and the computer"; Clark & Brennan's grounding was measured between humans, and this derivation borrows only its grounding criterion — multi-party dialogue is not brought into the kernel (§6).

---

## 3. Mechanisms: each through the four gates

Only three candidate mechanisms and the four laws that constrain them are examined here. The candidate list comes from §2's five necessary conditions, not from any existing system's list. Each mechanism passes the gates in the same order: **① where it breaks without it** (default refusal), **② the deduction from *what a UI is*** (essence necessity), **③ why it and not another or none** (exclusivity), **④ the evidence chain**.

The skeleton of all conclusions first, argued below:

| Mechanism | Answers | One-line definition | Verdict |
|---|---|---|---|
| **M1 The command ledger** | N4 correctable | State is not a mutated thing but fold(history); the history is a totally ordered record of committed turns, with a cursor that may move within it | admitted |
| **M2 The gesture session** | N4 (repair before commit) + N2 (the unit of a turn) | A gesture is "a turn in progress": its intermediate state is a provisional suffix that is not on the ledger; commit appends it, abort discards it | admitted |
| **M3 Projection [settlement](../../reference/glossary.md#settlement)** | N1 shared state stays true + N2 no overlap | Every visible quantity is a function of the state; at a turn's end each is evaluated at most once in dependency order, and nothing is presented until all have settled | admitted |
| **Law one — total order and entry** | N4's exactness | The ledger is a totally ordered sequence; non-deterministic inputs (time, randomness, external readings) must enter as data with the command | admitted |
| **Law two — the display is the [projection](../../reference/glossary.md#projection)** | N1 | No mutable state that exists only in the display | admitted |
| **Law three — one turn, one settlement** | N2 | Before the next event is taken, the current turn must have settled | admitted |
| **Law four — the budget** | N5 | Settlement must complete within the human constants; a measured breach of the budget is the *only* license to admit an optimization | admitted |
| Incremental / self-adjusting computation, multi-way constraints, partially ordered versions, session types, continuous-time FRP, Datalog, … | — | — | refused by default (triggers in §6) |

The three mechanisms and four laws reduce to one sentence: **a UI is a function of the record of a dialogue** — the ledger is the record, the [fold](../../reference/glossary.md#fold) is what the record means, and settlement is the closing of each turn in the dialogue.

### 3.1 M1 — The command ledger: state = fold(history)

**Definition.**

- **Turn.** One complete action of one party on the shared state. The human's turn is a committed command; the machine's turn is its complete reaction (the settled picture) to that command.
- **Ledger T = ⟨t₁, …, tₙ⟩.** An append-only sequence of committed turns. Each tᵢ is a **value** (command name, target, arguments, and all non-deterministic inputs the turn used — law one), not an opaque program.
- **Fold.** Sₖ = fold(t₁ … tₖ), S₀ the initial state. **State is not mutated into being; it is computed**; the state at any moment is determined uniquely by "up to which slot".
- **[Cursor](../../reference/glossary.md#cursor) h ≤ n.** The currently adopted position; the current state S = fold(t₁ … t_h).
  - **Undo** = h ← h−1; **redo** = h ← h+1; **a new command** = truncate everything after h and append.
  - **Repeat** = append an old command from the ledger again as a value, optionally on a new target (which must satisfy the same type; end of 3.1).
- **Snapshot.** A cache of the fold at a slot. An implementation detail that changes no semantics.

**① Where it breaks without it: repair.** Without a ledger, state can only be mutated in place, so repair has only two roads: hand-write an inverse for every command, or forbid repair. Two primary sources show that forbidding repair was never viable and "mutate in place + inverses" was costly from the start:

- The earliest commercial GUI specification already needed abort: "Move is a mode. If the user wishes to abort it after pressing the MOVE key, he may do so by invoking Stop before specifying the destination. The original selection will become highlighted again and will remain unchanged." [Xerox 1981, *STAR Release 1 Product Software Functional Specification* 596P81779 v5.3, §Move] "Make it as before" is a requirement on state, not on a button.
- The interactor model states it as a general rule: "There may also be an abort event that will prematurely cause it to exit and restore the status as if it had not started. All Interactors are able to restore the state if an abort event happens." [Myers 1990, *A New Model for Handling Input*, ACM TOIS 8(3):289–320, §6.1.1, Carnegie Mellon University] "as if it had not started" is the colloquial form of "state = fold(prefix)".

Where it breaks: once state can only be mutated, "make it as before" must be implemented and kept correct by each command's author; one wrong command and N4 breaks at that command — and N4 is an inherent part of the organization of dialogue (see ②).

**② The deduction from *what a UI is*.** Conversation analysis lists repair as a **standing organization** of conversation, not error handling: "An Organization of repair operates in conversation, addressed to recurrent problems in speaking, hearing, and understanding." [Schegloff, Jefferson & Sacks 1977] Since a UI is a dialogue (§2), repair is not an optional feature; and "repairing a turn" is literally "returning the shared state to before that turn began" — which requires that state be **re-derivable from a record**. Writing that requirement as a definition yields "state = fold(history)"; the ledger is its minimal data structure.

The same organization orders repair's **priority**, which decides who may repair: "self-initiated repairs yield self-correction, and opportunities for self-initiation come first." **Inference**: undo/redo belong to the party that initiated the turn (the user); the machine must not change state on the user's behalf without leaving a visible turn.

**③ Why it and not …**

| Candidate | Verdict | Reason |
|---|---|---|
| No mechanism (mutate in place + an inverse per command) | refused | (a) "make it as before" degrades into a per-command manual obligation, guaranteed by no structure; (b) aborting a gesture (M2) needs "everything after the prefix can be discarded" anyway, so the inverse approach still needs a second structure; (c) on undo-then-redo, a command's non-deterministic inputs (new object ids, time) must be stored separately to be "the same" again |
| Per-command inverse objects (Amulet command objects) | insufficient alone; its "command as explicit run-time object" absorbed | Amulet: "A key feature of the Amulet design is that all graphical objects and behaviors of those objects are explicitly represented at run-time." [Myers et al. 1997, *Amulet*, IEEE TSE 23(6):347–365]. It proved a command must be a **value**; but its undo is "an inverse transform applied to the current state", not "return to that slot in history"; the ledger makes the latter the definition |
| Snapshots / checkpoints | not a mechanism; admitted as a cache | Semantically a snapshot is a cache of the fold; taken as "the real history" it offers no command values, and repeat (on a new target) is impossible |
| Partially ordered versions / version stamps (Naiad, differential dataflow) | refused by default | They solve "version coordination when many streams advance concurrently" [McSherry et al. 2013, CIDR, Microsoft Research Silicon Valley: "the state of the computation varies according to a partially ordered set of versions rather than a totally ordered sequence of versions as is standard for incremental computation"; Murray et al. 2013, SOSP, pp. 439–455]. A single-party dialogue's history is totally ordered; partial order has no break to mend here; trigger in §6 |
| Database transaction logs, temporal databases (TQuel) | not cited | primary text not obtained (§7) |

**The exclusivity of the ledger over inverses (inference, each point tied to a primary basis):**

1. **Exactness by construction.** The state after undo is not "the output of an inverse transform" but, by definition, fold(prefix). This is isomorphic to the correctness demand of the incremental-computation literature: "the adapted output is the same as the output of a complete re-evaluation with the changed inputs." [Acar, Blelloch & Harper 2002, *Adaptive Functional Programming*, POPL 2002, pp. 247–259, Carnegie Mellon University] — there "the incremental path must equal the full path"; here "the undo path equals the full path by definition".
2. **The determinism requirement becomes explicit.** The synchronous dataflow languages write determinism as a language property: "results in deterministic programs from both functional and temporal points of view." [Halbwachs et al. 1991, *Lustre*, IMAG/LGI-2 Grenoble and VERILOG] For repeat to reach the same state, the fold must be deterministic — this yields law one directly.
3. **One structure carries four repairs.** Abort, undo, redo and repeat are all "where the cursor is on the history"; none needs an extra data structure. Amulet lists them as one group of capabilities: "the user can select any previous operation and selectively undo it, repeat it on the same objects, or repeat it on new objects." [Myers & Kosbie 1996, *Reusable Hierarchical Command Objects*, CHI'96, pp. 260–267] Under the ledger, "selectively undo the i-th" = fold(the sequence without tᵢ); commands need no selective-undo method of their own.
4. **The performance concern demotes to implementation.** A full fold costs O(n), absorbable by snapshot caches; the semantics is still the fold. The Fran paper draws the division most clearly: "we provide them with a formal denotational semantics … to allow precise, implementation-independent reasoning about events before they occur." [Elliott & Hudak 1997, *Functional Reactive Animation*, ICFP 1997, Microsoft Research and Yale University, pp. 1–2, transcribed by eye and re-checked]

**④ Evidence chain.** "State = event sequence" stated outright: Fowler 2005, *Event Sourcing*, martinfowler.com (a practitioner article, the author's own note "This material is very much in draft form"; **not an academic source**, used only for the term). Repair as standing organization, self-repair first: Schegloff et al. 1977. Abort "as if it had not started": Myers 1990 §6.1.1; Xerox 1981. Commands as explicit run-time objects, undo/redo/repeat as a group: Myers et al. 1997; Myers & Kosbie 1996. Incremental equals full as the definition of correctness: Acar et al. 2002. Determinism (functional and temporal): Halbwachs et al. 1991. Semantics separated from implementation: Elliott & Hudak 1997. The domain of partial-order versions: McSherry et al. 2013; Murray et al. 2013. All `[full text]`.

**Boundary — what M1 does not promise.**

- (*Restore*, in the quotations above, is the interactor literature's word for returning to a prior state — not the kernel's [`restore`](../../reference/glossary.md#restore) of an archive.)
- It does not promise "history kept forever": the ledger may be trimmed, the state past the trim point carried by a snapshot; a storage policy, not a semantic change.
- It does not promise "every product exposes undo": exposure is the product's decision; the kernel's duty is to make repair possible **without adding a mechanism**.
- It does not handle multi-party writes. With several writers the ledger needs several streams — the trigger for the partial-order mechanism, outside this design (§6).

### 3.2 M2 — The gesture session: a turn in progress

**Definition.**

- **Gesture session**: the stretch of a turn in progress between a "start event" and a "stop/abort event". During the session each device event (a move, a key …) yields a **provisional turn**, which enters the **provisional suffix** P = ⟨p₁, …, pₘ⟩ and not the ledger.
- The visible state during the session = fold(T[1..h] ++ P); stop appends P to the ledger as one command and clears it; abort discards P.
- **Ownership of the turn**: a running session receives events before other candidates; events it accepts are not passed down.
- **Nesting**: P is a stack. An inner session's commit merges its turns into the outer suffix; an inner abort discards only its own turns.

**① Where it breaks without it: repair before commit, and the unit of a turn.** If every device event is committed directly ("commit as you drag"), two breaks appear:

1. **Repair is postponed until after commit.** The user cannot see the consequence before "making up their mind", and can only undo after committing — the reverse of the "opportunities for self-initiation come first" order (see ②).
2. **Abort degrades into many undos.** Aborting one drag becomes undoing N committed commands, every intermediate frame pollutes the history, and "redo" loses its meaning. Myers's interactor model defines abort as restoration rather than compensation precisely to avoid this: "All Interactors are able to restore the state if an abort event happens." [Myers 1990, §6.1.1]

The unit of the turn comes from "which device events make one turn". Conversation analysis finds that turns have units: "Transitions (from one turn to a next) with no gap and no overlap are common." [Sacks et al. 1974] **Inference**: carried to the interface, *a device event is not a turn; a gesture is* — one press to one release is one of the user's action units. Without a session mechanism the kernel cannot know where the human's turn ends, and N2 (no overlap) cannot be decided at the granularity of gestures.

**② The deduction from *what a UI is*.** The grounding criterion of dialogue: "The contributor and his or her partners mutually believe that the partners have understood what the contributor meant to a criterion sufficient for current purposes." [Clark & Brennan 1991] **Inference**: for an action that can go wrong and needs a human to judge "is this enough", the most economical design is to let the initiator see the consequence before deciding whether it counts — the provisional suffix is the machine-side implementation of "see the consequence first"; commit is the initiator declaring "this turn counts".

The organization of repair orders the sequence: "self-initiated repairs yield self-correction, and opportunities for self-initiation come first." [Schegloff et al. 1977, §5.3] **Inference**: an abortable gesture = "the initiator's first self-repair opportunity, before the turn completes"; undo = "the second opportunity, after it completes". The two are two instants of one organization, so M2 and M1 share one structure (the suffix and the ledger) rather than being two mechanisms.

Star's retrospective gives the historical version of the same lesson: "A system has modes if user-actions differ in effects or availability in different situations. Tesler has argued that modes in interactive computer systems are undesirable because they restrict what functions are available at any given point and force users to keep track of what state the system is in in order to know what effect their actions will have." [Johnson et al. 1989, IEEE Computer 22(9), an unofficial mirror; the IEEE original unchecked] The 1981 specification's Move needed an explicit Stop to abort (3.1 ①) — **inference**: the difference between a mode and a session is not "whether there is state" but "whether the state is visible and necessarily ends at a stop event". A session satisfies both: its provisional suffix is visible through the projection (M3), and its end is bounded by the stop event.

**③ Why it and not …**

| Candidate | Verdict | Reason |
|---|---|---|
| No mechanism (every device event commits) | refused | the two breaks of ① |
| Global modes (a command puts the system in a state until the user "exits") | refused | the 1981 specification's "Move is a mode" is this road; the 1989 retrospective admits "it is not completely modeless" and lists Move/Copy's two arguments as residual modes. A mode asks the user to remember an invisible system state; a session's provisional state is visible and necessarily closes at a stop event |
| One thread per gesture (multithreaded dialogue) | demoted to implementation | Myers: "Interactors also support multiple input devices operating at the same time and multithreaded dialogues." (1990, abstract); Coutaz: a PAC agent "is intended to convey a thread of interaction" [Coutaz 1997, DSV-IS'97]. Threads provide concurrency, not the provisional/committed distinction; without the suffix discipline two threads committing at once reproduce overlap |
| Session types (typed interaction protocols) | the notation borrowed, not a run-time mechanism | Honda, Kubo & Vasconcelos: "guaranteeing the compatibility of interaction patterns between processes in a well-typed program" [1998, *Language Primitives and Type Discipline for Structured Communication-Based Programming*, ESOP'98, LNCS 1381:122–138]. It describes the legal order of turns (start → (move)* → stop | abort), exactly the shape of the gesture protocol; but the kernel need not run on it — law three and the session stack already guarantee the order |
| Gesture state kept by each widget | refused | the projection (M3) must see one state for "the display is the projection" to hold; state scattered across widgets makes the provisional suffix invisible, unabortable, unnestable |

**Where ownership of the turn comes from.** Myers's priority rule — "When an Interactor is running (between the start and stop events), it is usually given a higher priority than other Interactors. This means that it will be sent events before other Interactors. If it accepts the events, then they are not sent to lower priority Interactors. Therefore, for example, if the stop event for a running interactor is the same as the start event for another Interactor, the running one will get the event by default." [Myers 1990, §6.8.3] **Inference**: this is exactly conversation analysis's characterization of turn organization — "locally managed, party-administered, interactionally controlled, and sensitive to recipient design" [Sacks et al. 1974]. The turn is managed locally (by the running session), held by the acting party (the gesture object), and determined in interaction — not allocated by a global scheduler following a script.

**④ Evidence chain.** Gestures have start/stop/abort and abort restores the prior state: Myers 1990, §6.1.1, §6.8.3. Interactors are look-independent, any graphics attachable: Myers et al. 1990, *…The Garnet User Interface Development Environment*, IEEE Computer 23(11):71–85 — "They are entirely ‘‘look’’ independent; any graphics can be attached to a particular ‘‘feel’’". Graphical objects do not respond to input directly; interactors are separate objects: Myers et al. 1997 (the Amulet reference manual CMU-CS-95-166-R2): "Amulet’s graphical objects do not directly respond to input events. Instead, you create invisible interactor objects and attach them to graphical objects to respond to input." Turn transitions with "no gap and no overlap"; turn organization locally managed: Sacks et al. 1974. Self-repair first: Schegloff et al. 1977. The grounding criterion "sufficient for current purposes": Clark & Brennan 1991. Modes force users to track system state; Star's residual modes: Johnson et al. 1989 (unofficial mirror; IEEE edition to be checked); Xerox 1981. Threads carry interaction: Coutaz 1997. Typed protocols guarantee only compatibility of turn order: Honda et al. 1998. All `[full text]`.

**Boundary — what M2 does not promise.**

- It does not fix how many gestures exist. Myers's observation — "The observation that makes Interactors feasible is that there are only a few distinct behaviors used in graphical user interfaces." (1990, §1) — **inference**: gesture *forms* are therefore a small closed set while command *meanings* are an open set; the dividing line falls exactly on M1's "a command is a value": gestures produce provisional turns, command types give them meaning.
- It does not fix keyboard focus, pointer capture or other OS details; those are sources of session-start events, not sessions.

### 3.3 M3 — Projection settlement: visible quantities are functions of state, presented after settlement

**Definition.**

- **Projection**: every visible quantity v is the value of a function v = fᵥ(S), S = fold(committed prefix ++ provisional suffix). No mutable quantity "existing only in the display" is allowed (law two).
- **Settlement**: at a turn's end, the visible quantities *to be presented now* are evaluated in dependency order; each at most once within the turn; nothing is presented until all have been evaluated (law three).
- **On demand**: a quantity that is neither presented nor depended on by what is presented is not evaluated.

**① Where it breaks without it: the shared state stops being true, turns interleave.** If the display is "updated in passing" by code here and there, there are two states (the true state and the display state) and nothing guarantees they agree. Two primary sources give the two roads to this break:

- **Drift.** Sketchpad takes "change one place, seen everywhere" as a system guarantee: "Any change in the definition of a symbol is at once seen wherever that symbol appears." [Sutherland 1963] The guarantee holds only if every appearance is a function of the definition; if each appearance is a separately mutated copy, it fails. The live-programming literature states the same problem as an inconsistency between "the executing version and the latest version": "Another issue is that there may be semantic inconsistencies between an execution and the latest version of the program." [Tanimoto 2013, *A Perspective on the Evolution of Live Programming*, LIVE 2013, University of Washington] (**analogy**: there a program and its execution, here a state and its display; what they share is two things that should be one, evolving separately.)
- **Interleaving.** If a turn's consequences are presented one after another, the human sees contradictory pictures within one perceptual quantum and fuses them into one percept: "Two brief pulses of light within a cycle … still give a single percept." [Card et al. 1983, p. 32]

Both breaks land on N1/N2: the shared state the human acts on stops being true.

**② The deduction from *what a UI is*.** Definition A presupposes that "both the computer and the user have access to the stream of symbols flowing back and forth". The machine's access is a read of state; the human's access is only through the display. If the display is not a function of state, the human does not access the same stream — N1 breaks. And by N2 the machine's turn ends only when "settlement is complete": Esterel calls this the "conceptual instantaneousness" of a reaction: "The reaction is conceptually instantaneous, and a reaction is also called an instant." [Berry 2002, *The Constructive Semantics of Pure Esterel*, Draft Version 3, Centre de Mathématiques Appliquées, Ecole des Mines de Paris and INRIA, §2.1; the Berry & Gonthier 1992 original not opened] "Instantaneous" does not mean instantaneous in time but **complete as a whole before the next turn arrives**; the ordering within it is not of time but of causality: "The ordering implicit in the then word is not that of time, since everything is conceptually instantaneous, but that of sequential causality." (ibid.) — the causal order is the dependency order of settlement.

**③ Why it and not …**

| Candidate | Verdict | Reason |
|---|---|---|
| No mechanism (code updates the display in passing) | refused | the drift and interleaving of ① |
| Multi-way constraint solving (Sketchpad's relaxation, ThingLab) | refused by default | Sketchpad needed it because the constraints themselves define the drawing and the system does not know in advance which variable to solve for; its relaxation is iterative approximation: "Choose a variable. Re-evaluate it to reduce the total error introduced by all constraints in the system. Choose another variable and repeat." [Sutherland 1963]. The typical interface relationship is "a base quantity changed by a command, derived quantities following" — one-way suffices; Garnet: "most systems that have been designed for the development of user interfaces use one-way constraints because of their simplicity and efficiency." [Myers et al. 1990]. Trigger in §6: only when some derived quantity must be dragged directly by the user and its inverse transform is not unique — and then it is a **declared** choice, not an implicit solver |
| Eager push (update every derived quantity after a change) | refused by default | Adapton's critique of prior incremental computation: "A second major problem with prior IC approaches is that they are ill-suited to interactive computations, because they are inherently eager. When an input value is changed, all values derived from that input are updated. But in many interaction scenarios, users may not need such updates." [Hammer et al. 2014, PLDI 2014]. This is isomorphic to the grounding criterion: a reaction need only be "to a criterion sufficient for current purposes" [Clark & Brennan 1991] — compute only what the current purpose needs |
| Incremental / self-adjusting computation | refused by default; admitted by budget | it must save execution traces and replay them by timestamp: "The change propagation algorithm interprets a trace to determine the correct order in which to propagate changes…" [Acar et al. 2002]. An optimization, not semantics; admitted only after the budget (law four) is *measured* broken, and only under the equivalence test (3.4) |
| Continuous-time FRP (behaviors as functions of time) | the concept borrowed, the kernel not entered | Fran: "Values, called behaviors, that vary over continuous time are the chief values of interest." [Elliott & Hudak 1997, p. 2, transcribed by eye and re-checked]. Its target is animation; an interface kernel's turns are discrete events. One sentence is borrowed: "a behavior is semantically a function", i.e. the projection is a function |
| Datalog / fixed point | not cited | primary text not obtained (§7) |

**Why "on demand + dependency order + once per turn" is the default**: it is the simplest thing that satisfies N1 and N2. On demand matches the grounding criterion (compute what the current purpose needs) and Garnet's practice: "Garnet currently provides one-way constraints and uses lazy evaluation." (1990). Push-Pull FRP writes the effect of demand as "values are recomputed only when necessary, and reactions are nearly instantaneous." [Elliott 2009, *Push-Pull Functional Reactive Programming*, Haskell Symposium 2009, LambdaPix]. Dependency order and "at most once" are taken from the build systems' definition of minimality: "a minimal build system must rebuild only out-of-date keys and at most once." [Mokhov et al. 2020, JFP 30:e11] — a turn's settlement *is* a minimal build: the quantities to present are the target keys, the dirt after the command is the change, the result one consistent frame. "At most once" is not only about time here: a quantity computed twice may be presented twice with different values — interleaving again.

**④ Evidence chain.** Change one place, seen everywhere: Sutherland 1963 (the Cambridge electronic edition). Two things that should be one evolving separately: Tanimoto 2013 (used as analogy). The perceptual quantum: Card et al. 1983, p. 32 and fig. 2.1, p. 26. Reactions conceptually instantaneous; the order is causal: Berry 2002, §2.1. The synchronous assumption: Halbwachs et al. 1991. One-way constraints and lazy evaluation: Myers et al. 1990. The grounding criterion: Clark & Brennan 1991. Eager increment unfit for interaction: Hammer et al. 2014. Increment = interpreting a trace: Acar et al. 2002. Behaviors as functions of time: Elliott & Hudak 1997. Recompute only when necessary: Elliott 2009. Minimal builds, at most once: Mokhov et al. 2020. All `[full text]`.

**Boundary — what M3 does not promise.**

- It does not fix what the projection looks like; interactors are "look-independent", so appearance can change while behavior does not.
- It does not promise a fixed frame rate; presentation happens only at turn boundaries, never in between.
- It does not handle progress display for "long machine turns": an in-progress task is itself part of state (entered as an event) and its progress is one of its projections.

### 3.4 The corollary: a visible vocabulary of actions by type (N3)

Not a fourth mechanism but the read-side corollary of M1 and M3: if a command is a **typed value** (M1), "what can be done to type τ" is a projection (M3): vocab(τ) = { c ∈ command registry : applies(c, τ) }.

- **① Where it breaks**: if the gesture → command mapping is hard-wired into each widget, "what can be done" can be neither shown nor tested; a new object type needs a new set of controllers. Myers's diagnosis of MVC: "programmers have found that the code for the controller and view are often tightly interlinked; creating a new view usually requires creating a corresponding new controller." [Myers 1990, §2] — N3 breaks.
- **② Deduction**: definition A's "query" requires that the human can ask "what is this, what can I do to it"; the answer must be determined by *what it is*.
- **③ Exclusivity**: hand-written handlers per widget → not derivable (above); a table by type → few verbs valid for an open set of types. Xerox Star: "Star achieves simplicity without sacrificing functionality by having a small set of generic commands apply to all types of data" "Each type of data object interprets a generic command in a way that is appropriate for it." [Johnson et al. 1989]. CLIM: "Since the type of the object is known, CLIM knows which operations are appropriate to perform on it." [*CLIM Release 2.0*]. Genera's output history keeps types, making context-dependent operations "practically "for free."" [*Programming the User Interface*]. It also makes "repeat on another object" checkable: before repeating, test applies(c, τ′). Amulet: "repeat it on new objects." [Myers & Kosbie 1996]
- **④ Evidence**: the four full-text sources above; and Sketchpad's "display abstractions to aim at them": "displaying abstractions makes it possible for him to aim at them with the light pen and, for example, erase them." [Sutherland 1963] — the 1963 form: show the system's own rules so a human can point at them and act.

### 3.5 The laws that constrain the mechanisms: four, no more

Mechanisms are data structures and operations; laws are the constraints that make them actually satisfy the necessary conditions. Four laws, one per break; there is no fifth, because §2 derived only five necessary conditions and the three mechanisms with these four laws cover them.

#### Law one — Total order and [entry](../../reference/glossary.md#entry)

**Statement.** The ledger is a totally ordered sequence; any non-deterministic input that affects state — a time reading, a random number, an external system's return, a newly generated identifier — must enter **as data** with that turn.

- **Where it breaks**: if the fold reads anything outside the ledger (the current clock, a random source, an external service), it is not a function: undo then redo does not return to the same state, M1's "exactness by construction" fails, and repeat cannot reproduce the original turn.
- **Deduction**: from N4's exactness and N1's "same stream" — whatever influenced the shared state must be in the stream both parties can access.
- **Exclusivity**: three common alternatives refused. (a) Read the environment when the command executes: non-deterministic, and after undo the redo may read a different world; (b) log external events without treating them as state inputs: a log can be viewed but not folded; (c) the wall clock as order: the synchronous languages' clock "is not necessarily bound to physical time" [Halbwachs et al. 1991] — order should be given by turns; the merge of several device streams must have a fixed bias, Push-Pull FRP: "Temporal merging ensures a time-ordered result and has a left-bias in the case of simultaneity" [Elliott 2009] — **inference**: device events with identical timestamps must still have a deterministic order of entry.
- **Evidence**: determinism = "from both functional and temporal points of view" [Halbwachs et al. 1991]; "all changes as an event sequence" [Fowler 2005, a practitioner article]; the incremental path must equal the full path [Acar et al. 2002].

#### Law two — The display is the projection

**Statement.** No mutable state exists "only in the display"; every visible quantity is a function of fold(committed prefix ++ provisional suffix).

- **Where it breaks**: M3's ① (drift, interleaving).
- **Deduction**: N1's "same stream": the human can access state only through the display, so the display must *be* that stream.
- **Exclusivity**: a cache is allowed (it caches function values); a "display model" that can be reassigned is not.
- **Evidence**: Fran treats presentation as a subsystem rendering a model: "Model-based systems contain a presentation sub-system able to render any model that can be constructed within the system." [Elliott & Hudak 1997, p. 2, transcribed by eye and re-checked]; Sketchpad's "change one place, seen everywhere" [Sutherland 1963].

#### Law three — One turn, one settlement

**Statement.** Before the next event is taken, the current turn must have settled and been presented; presentation happens only at turn boundaries.

- **Where it breaks**: interleaving; two turns' pictures enter one perceptual quantum.
- **Deduction**: N2 no overlap. The synchronous languages' statement is this law: "In practice, the synchronous hypothesis amounts to assuming that the program is able to react to an external event, before any further event occurs." [Halbwachs et al. 1991] The human side is serial deliberate action: "cannot do more than one deliberate thing at a time." [Card et al. 1986, §4.2.3]
- **Exclusivity**: multithreaded concurrent settlement (refused: reproduces overlap); batching events (refused: makes gaps); presenting at a device's raw frequency (refused: shorter than the perceptual quantum is meaningless — stimuli within one quantum fuse into one percept [Card et al. 1983, p. 32]).
- **Evidence**: as above; Esterel's conceptual instant and causal order [Berry 2002].

#### Law four — The budget, and the only verification obligation

**Statement.** Settlement must complete within the magnitude of the human action–perception loop. The kernel **does not hard-code** a time threshold; a *measured* breach of the budget is the **only** license to admit any optimization; an admitted optimization must pass the equivalence test.

- **Primary bases of the magnitude (all ranges, all measuring different quantities)**:
  - the action-to-perception loop: "sufficiently long (200~500 msec)" [Card et al. 1986, §3.1, p. 45-6];
  - the perceptual cycle: 100 [50–200] ms [Card et al. 1983, fig. 2.1, p. 26, checked by eye];
  - working-memory decay (3 chunks): 7 [5–34] s [same figure] — beyond this magnitude with no visible reaction, the thread of dialogue is lost (N5);
  - the synchronous languages' grain: "corresponds to its response time" [Halbwachs et al. 1991].
- **Explicitly not used**: the 0.1 s / 1 s / 10 s three thresholds circulated in the interface literature (Miller 1968, AFIPS '68) and the constants of Card, Robertson & Mackinlay 1991 — the derivation session **could not open the originals**, so they are not a basis here; their standing is left until they are opened.
- **Deduction**: N5 no gap; N2's "before" needs a magnitude to have content.
- **Exclusivity**:
  - a threshold written as a kernel constant: refused — the primary values above are all "typical + range", and perceptual cycle, action loop and memory decay measure different quantities; one constant cannot satisfy them all;
  - always optimize: refused — incremental computation must save and interpret traces [Acar et al. 2002], eager updates do work the user does not need [Hammer et al. 2014]; the default is "do not optimize";
  - never optimize: also refused — when the budget is measurably breached, N5 breaks there, and optimization becomes necessary.
- **The only verification obligation**: an admitted optimization's output must equal the reference path's (full fold + on-demand settlement) — word for word the correctness demand of the incremental-computation literature: "the adapted output is the same as the output of a complete re-evaluation with the changed inputs." [Acar et al. 2002] The build systems give the cheapest legitimate optimization as an example — stop propagating when a result is unchanged: "When it executes a task and the result is unchanged from the previous build, it is unnecessary to execute the dependent tasks" [Mokhov et al. 2020].
- **Inference**: this equivalence test is the **only** verification mechanism the UI essence requires of the kernel, because N1 demands "the display is true" and the only test of "the display is true" is comparison with the reference path. Other verification apparatus (tests, gates, documents) belongs to engineering governance; it is not deduced from *what a UI is* and does not enter this kernel.

---

## 4. How the mechanisms connect, and the convergence test

### 4.1 One formula

The three mechanisms and four laws are not seven independent decisions; they are seven components of one formula:

> **display = settle( fold( committed prefix ++ provisional suffix ) ), within budget**

| Component | From | Answers |
|---|---|---|
| committed prefix | M1 the command ledger (+ law one: total order, non-deterministic inputs entered) | N4 correctable |
| `++ provisional suffix` | M2 the gesture session | N4 (correction before commit), N2 (the unit of a turn) |
| fold | M1 | N4's exactness |
| settle | M3 projection settlement (+ law two: the display is the projection; law three: one turn one settlement) | N1 same stream visible, N2 no overlap |
| within budget | law four | N5 no gap |
| (read-side corollary) the vocabulary of actions for type τ | 3.4: commands are typed values, the vocabulary is a projection | N3 queryable |

### 4.2 How the mechanisms mesh

- **M2 grows on M1.** The provisional suffix is "the next stretch of the ledger". A session's commit appends the suffix to the ledger, abort drops it — the session has no storage format of its own; it works at the ledger's boundary. **Inference**: this is why abort, undo, redo and repeat need no four mechanisms — they are all "where the boundary is".
- **M3 reads the merged state of M1 + M2**: S = fold(prefix ++ suffix). The picture during a gesture and the picture after release take **the same** settlement path; the only difference is whether the suffix is still there. **Inference**: this guarantees "the preview is what the commit gets" — if preview and commit took different paths, "while dragging it is here, after release it jumps there" would occur and N1 would break at the instant of release.
- **M3 depends on M1's determinism**: only if the fold is deterministic (law one) can on-demand settlement avoid recomputing everything each turn; only if the display is the projection (law two) does "compute only what is to be presented" miss nothing that should change.
- **Law three constrains the M2/M3 boundary**: every provisional turn of a session is also a turn — settled before presentation. "Continuous feedback while dragging" is therefore not a separate mechanism but law three's expression on small turns.
- **Law four constrains every mechanism's implementation**: the budget decides whether optimization is admitted, and the reference frame of optimization is the formula itself (full fold + on-demand settlement).
- **3.4's vocabulary is the queryable face of M1's data model**: commands are typed values, so "what can be done" can be computed like "what to display" — and displayed (Star's generic commands, Genera's context-dependent operations).

### 4.3 The convergence test: delete any one, where does it break

| Delete | Breaks | What the break looks like |
|---|---|---|
| M1 the command ledger | N4 | "make it as before" only via per-command inverses; repeat and returning to any slot in history are impossible |
| M2 the gesture session | N4 (before commit), N2 (gesture granularity) | every device event commits; abort degrades into many undos; the kernel cannot know where the human's turn ends |
| M3 projection settlement | N1, N2 | two states drift apart; intermediate states interleave into one perceptual quantum |
| Law one total order and entry | N4 exactness, N1 | undo then redo does not return to the same state; repeat is irreproducible |
| Law two the display is the projection | N1 | hidden state in the display can change without the human noticing |
| Law three one turn one settlement | N2 | two turns' pictures fuse into one false percept |
| Law four the budget | N5 | reaction slower than the human action–perception loop; the human resends or leaves; optimization loses its admission criterion |
| 3.4 the typed vocabulary | N3 | what can be done can be neither shown nor tested |

Each item corresponds to exactly one necessary condition of §2; none corresponds to "another system has it". That is the test of *convergence toward the essence*: **the total (3 mechanisms + 4 laws + 1 corollary + 1 verification obligation) equals the number of necessary conditions covered, not the length of a feature list.**

### 4.4 Word by word against definition A

Card et al. define the interface as all the mechanisms of a dialogue and give the dialogue three abilities. Every mechanism of this kernel maps to a word of the definition:

| Definition A's word | Where it lands in the kernel |
|---|---|
| "both … have access to the stream" | the ledger (the foldable record of the stream) + projection settlement (the human's channel of access) + law two (what is accessed *is* the stream) |
| "interrupt" | M2: the machine's turn in progress is also a session and can be aborted (the long-task scenario, 5.3) |
| "query" | 3.4's typed vocabulary; projection on demand (the state can be asked at any moment) |
| "correct" | M1's cursor motions (undo/redo/repeat) + M2's abort |
| "purpose is the accomplishment of some task" | law four's budget and on-demand settlement: do only the work the current purpose needs [Clark & Brennan 1991; Hammer et al. 2014] |
| one party is a processor that "cannot do more than one deliberate thing at a time" | law three; the session's ownership of the turn |

---

## 5. How to do UI: answered with the admitted mechanisms

### 5.1 The general answer

**To do UI is to make a dialogue that can be interrupted, queried and corrected possible — and to equip it with only the mechanisms that make that dialogue possible.** Concretely, five steps:

1. **Build the domain as a foldable command ledger** (M1 + law one): everything that changes state — including time readings and external returns — is a typed value in the ledger; state is given by the fold.
2. **Let every turn in progress be a session** (M2): a human gesture and a machine's long task alike — intermediate results are a provisional suffix that is not on the ledger; commit appends, abort discards; the running session owns the turn.
3. **Let everything visible be a projection** (M3 + law two + law three): visible quantities are all functions of state, evaluated in dependency order at most once per turn, presented after settlement; one frame per turn.
4. **Let "what can be done" be a computable vocabulary** (3.4): commands are registered by type; what can be done to a seen object is computed from its type and can be shown.
5. **Do not optimize by default**; admit an optimization only when the budget is measurably breached, and require it to be equivalent to the reference path (law four).

### 5.2 A minimal formal specification (semantic layer, no implementation language)

```
Types
  Cmd     = { name : command name, target : object, args : parameters, inputs : non-deterministic inputs }  // a typed value
  Ledger  = List[Cmd], cursor h ≤ length
  Session = { owner : initiator, turns : List[Cmd] }; session stack S₁ … Sₖ (S₁ outermost)
  State   = the accumulation of fold(Cmd); Frame = the values of a set of named visible quantities

Invariant (law one)   the ledger is totally ordered; fold reads only Cmd, never the environment
Invariant (law two)   every value v in Frame = fᵥ(state())
Invariant (law three) before the next event, state() has settled and been presented; one frame per turn
Invariant (law four)   settlement time within budget; optimizations admitted only after a measured breach, and equivalent to the reference path

State
  state()  = fold( ledger[1..h] ++ turns(S₁) ++ … ++ turns(Sₖ) )      // provisional suffixes follow the ledger, outer session to inner

Ledger operations (M1)
  append(c)      truncate the tail after h, append c, h ← h+1                         // a new command voids the redo tail
  undo()/redo()  h ← h−1 / h ← h+1
  repeat(i, t′)  if applies(name(cᵢ), type(t′)) then append(cᵢ retargeted to t′, inputs re-entered)
  vocab(τ)       { c ∈ registry : applies(c, τ) }                                       // 3.4, itself a projection

Session operations (M2)
  open(s)        push; from now on events go to the top session first
  push(s, c)     append c to s.turns (a provisional turn — settled and presented like any other)
  commit(s)      pop; if the stack is non-empty, merge s.turns into the new top, else append each
  abort(s)       pop; discard s.turns

Event loop (law three)
  loop: e ← take one event; hand it to the top session (or, with no session, look up the vocabulary by the hit
              object's type, interpret as a command and append);
        settle the quantities to be presented (dependency order, each at most once this turn); present one frame.
```

Nothing in this specification is a thread, a solver, an incremental cache or a multi-party stream. Any of them may appear in an implementation — but that means one of §6's triggers has occurred.

### 5.3 Six scenarios, no new mechanism

| Scenario | How it runs in the specification | What it does not need |
|---|---|---|
| Dragging an object | press opens; each move pushes a provisional move command → state() includes it → settle → present; release commits; Esc aborts. Dragging and release take the same settlement path, so the preview is what the commit gets | no "preview mode", no per-command inverse |
| Undo, redo | move h; the state is given by definition, not the output of an inverse transform | no undo stack, no memento |
| Repeat the same operation on another object | repeat: test applies, then append a copy of the old command | no "repeatable" method on commands |
| A machine's long task (search, import, render) | a **machine session**: open; progress is a projection of the session state; the completion event commits, the result entering as data (law one); the user's "stop" aborts, returning to the last committed state — definition A's "interrupt" | no cancellation protocol, no mutable background state |
| An external result arrives asynchronously | the result enters the event queue, is processed at a turn boundary, and is entered as a machine-initiated command | no callback mutating state directly (that would break laws one and three) |
| Rules and validation | violations of invariants are a projection (a function of the fold) and can be displayed; "does this command apply to this object" is decided by applies | no constraint solver (the trigger in §6) |

### 5.4 The implementer's checklist (each answerable by a test)

1. Delete every mutable state that exists only in the display — is the picture unchanged? (law two)
2. Fold the recorded ledger in a fresh process — is the state byte-identical to the picture? (law one, M1)
3. Press abort mid-gesture — is the state byte-identical to before it began? (M2)
4. Is undo–redo–undo idempotent? Does a new command void the redo tail? (M1)
5. Two events with identical timestamps — is their order of entry fixed? (law one)
6. Is exactly one frame presented per turn, and after settlement? (law three, M3)
7. For every displayed type, can the vocabulary be computed and shown? (3.4)
8. Is measured settlement time within budget? If not, measure first and then decide on optimization — do not optimize first. (law four)
9. Has every admitted optimization passed the equivalence test against the reference path (full fold + on-demand settlement)? (law four)
10. Before adding a new mechanism: which component of the 4.1 formula and which necessary condition of §2 is it? If you cannot point, do not add. (the four gates)

---

## 6. The candidates refused by default, and their re-admission triggers

The first gate is default refusal. This section lists every candidate examined in the survey that did **not** pass, each with its reason for refusal and "the condition under which it becomes necessary". A candidate whose trigger has not occurred does not enter the kernel; when its trigger occurs it must enter carrying its own equivalence test.

| Candidate | What it is (source) | Why refused by default | Re-admission trigger | Must satisfy on admission |
|---|---|---|---|---|
| Incremental / self-adjusting computation | save execution traces, replay the affected part by timestamp after a change [Acar et al. 2002, CMU] | an optimization, not a change of semantics; the semantics is given by "fold + on-demand settlement" | law four: settlement *measured* outside the budget | value-for-value equivalence with the reference path (that paper's own definition of correctness) |
| Demand-driven incremental computation | recompute only the parts observers need [Hammer et al. 2014] | same; its motive (eager updates doing useless work) is already solved more simply by on-demand settlement | same; or the projection graph grows until "on demand" is itself the bottleneck | same |
| Build systems' early cutoff | stop propagating when a result is unchanged [Mokhov et al. 2020] | the cheapest optimization, but still not semantics | same | same |
| Multi-way constraint solving | relaxation by iteration; choice of solution needs theory [Sutherland 1963; Borning 2026, *Constraints and Constraint Solvers in ThingLab*, a draft on the author's page, University of Washington; the ThingLab 1981 original not opened] | the typical interface relationship is one-way [Myers et al. 1990]; a solver hides "which solution was chosen", violating N3 | a derived quantity must be manipulated directly by the user and its inverse transform is not unique | the choice of solution must be a declared, visible preference — never an implicit solve |
| Partially ordered versions / version stamps / differential computation | versions advance in a partial order, not a total one [McSherry et al. 2013, CIDR, Microsoft Research Silicon Valley; Murray et al. 2013, SOSP] | a single-party dialogue's history is totally ordered | multi-party writes (collaboration); or selective undo requiring the history to be *reordered* | the total-order invariant must be explicitly replaced, never quietly relaxed |
| Continuous-time FRP | behaviors as functions of continuous time [Elliott & Hudak 1997; Elliott 2009] | an interface kernel's turns are discrete events; continuous time is the need of animation and media | a product needs continuous animation or continuous media | behaviors must be functions of state (law two); sampling only at settlement |
| Session types | guarantee the compatibility of interaction patterns [Honda et al. 1998] | a notation, not a run-time mechanism | borrowed only when gesture protocols need static checking | no run-time component |
| Threads / multithreaded dialogue | interactors support several devices at once and multithreaded dialogues [Myers 1990]; PAC agents carry interaction threads [Coutaz 1997] | threads provide concurrency, not the provisional/committed distinction; concurrent commits reproduce overlap | only when device drivers and rendering need threads, as implementation | commits only through the ledger's single entrance (law three) |
| Multi-agent fusion (PAC's "glue" agents) | compose scattered actions across agents into one command [Coutaz 1997, §4.2] | the need of multimodal products, not of the UI's essence | a product with several modalities to fuse | the fused result enters as a command (M1) |
| Event sourcing's full infrastructure (snapshots, projection subscriptions, event upgrading) | the practitioner engineering around "state = event sequence" [Fowler 2005] | only "all changes saved as an event sequence" entered the kernel; the rest is operations | when storage and distribution become engineering problems | snapshots only as caches of the fold |
| Time thresholds as kernel constants | see law four | the primary values are "typical + range" and measure different quantities [Card et al. 1983, fig. 2.1] | none | — |
| Governance apparatus (gates, rules, decision records) | engineering practice | not deduced from *what a UI is* | engineering needs | not counted in the kernel's convergence count |
| Datalog, temporal databases (TQuel), CSP, Hoare 1985 | see §7's not-obtained list | primary text not obtained, so not a basis; no corresponding break was found in the literature that was read | none | — |

**Not refused, but narrowed:**

- Sketchpad's "constraints drawn on the drawing" is narrowed here to "violations of invariants are a displayable projection", because the necessity of the solver did not pass the gates.
- Amulet's hierarchy of command objects (low-level commands calling high-level ones): only "a command is an explicit value" is absorbed; the hierarchy is an application's way of composing, not a kernel mechanism.
- PAC's three-facet division (presentation / abstraction / control) is isomorphic to this design — abstraction ≈ the ledger and the fold, presentation ≈ the projection, control ≈ the session and settlement — but it is an architectural style, not a kernel mechanism. Coutaz's description of the control facet — "Controls serve as the glue mechanism to express coordination as well as data model transformations between the abstract and concrete perspectives." [Coutaz 1997, §4.2] — is exactly where M2 and M3 sit.

---

## 7. The evidence ledger

The complete ledger is the research record's (§7 of the memo): every source, how it was opened, every not-obtained item, every correction. What the canonical claim depends on is summarized here so that a reader can see its basis and its holes without leaving the page.

### 7.1 Discipline

1. **Grades.** Only `[full text]` counts as a design basis. Landing-page, metadata-only and second-hand items support no conclusion and are listed in 7.3.
2. **No credential used, no site requiring login visited, no repository cloned or modified.** The survey did not touch the commissioning party's repository; the comparison in §8 used only conclusions already verified in a previous analysis.
3. **Quotation checking.** The verbatim quotations were re-hit against the texts by the analyst (word-for-word after normalizing hyphens and whitespace); a few garbled PDF text layers were transcribed by eye from rendered pages and re-checked (Fran 1997 pp. 1–2; Kay & Goldberg p. 31; Clark & Brennan pp. 128–129; Card et al. fig. 2.1).
4. **Inference.** Every synthesis, analogy and design choice is marked **inference**; the two most important — defining the interface as a dialogue and deducing a kernel from it, and joining the machine's "grain" to the human's "quantum of experience" — are the analyst's synthesis of primary statements, no source's own words.

### 7.2 The cited primary sources (all `[full text]`)

Card, Moran & Newell 1983 (*The Psychology of Human-Computer Interaction*, Lawrence Erlbaum; the publisher's preview text layer to p. 32, fig. 2.1 by eye) · Card, Moran & Newell 1986 (*The Model Human Processor*, Wiley handbook ch. 45; a scan on a third-party course page, pp. 45-6 and 45-10 by eye) · Cowan 2001 (*The magical number 4 in short-term memory*, BBS 24(1):87–114, University of Missouri) · Norman 1999 (*Affordance, Conventions, and Design*, interactions 6(3):38–43, the author's site; the ACM edition not opened) · Zheng & Meister 2025 (*…Why do we live at 10 bits/s?*, Neuron 113(2):192–204, Caltech) · Sutherland 1963 (*Sketchpad*, MIT PhD thesis; Cambridge UCAM-CL-574) · Engelbart 1962 (*Augmenting Human Intellect*, SRI Summary Report; a third-party transcription plus the official page fragment; the report number is inconsistent between sources — AFOSR-3223 vs AFOSR-3233 — unresolved) · Kay & Goldberg 1977 (*Personal Dynamic Media*, IEEE Computer, Xerox PARC; the VPRI archive's author draft) · Sacks, Schegloff & Jefferson 1974 (Language 50(4):696–735, ISCA archive) · Schegloff, Jefferson & Sacks 1977 (Language 53(2):361–382, ISCA archive) · Clark & Brennan 1991 (*Grounding in Communication*, APA, pp. 127–149, the Stanford author archive) · Halbwachs, Caspi, Raymond & Pilaud 1991 (*Lustre*, Proc. IEEE 79(9):1305–1320, IMAG/LGI-2 Grenoble and VERILOG) · Berry 2002 (*The Constructive Semantics of Pure Esterel*, Draft v3, Ecole des Mines de Paris and INRIA; the Berry & Gonthier 1992 original not opened) · Elliott & Hudak 1997 (*Functional Reactive Animation*, ICFP 1997, Microsoft Research and Yale; garbled text layer, transcribed by eye, pp. 1–2 re-checked) · Elliott 2009 (*Push-Pull Functional Reactive Programming*, Haskell Symposium 2009, conal.net) · Tanimoto 2013 (*A Perspective on the Evolution of Live Programming*, LIVE 2013, University of Washington) · Acar, Blelloch & Harper 2002 (POPL 2002, pp. 247–259, CMU) · Hammer, Khoo Yit Phang, Hicks & Foster 2014 (*Adapton*, PLDI 2014, pp. 156–166, University of Maryland) · McSherry, Murray, Isaacs & Isard 2013 (*Differential Dataflow*, CIDR 2013, Microsoft Research Silicon Valley) · Murray, McSherry, Isaacs, Isard, Barham & Abadi 2013 (*Naiad*, SOSP 2013, pp. 439–455, Microsoft Research) · Mokhov, Mitchell & Peyton Jones 2020 (*Build Systems à la carte*, JFP 30:e11) · Fowler 2005 (*Event Sourcing*, martinfowler.com — **a practitioner article**, the author's own "very much in draft form" note; used only for the term) · Honda, Kubo & Vasconcelos 1998 (ESOP'98, LNCS 1381:122–138) · Myers 1990 (*A New Model for Handling Input*, ACM TOIS 8(3):289–320, CMU) · Myers et al. 1990 (*…The Garnet User Interface Development Environment*, IEEE Computer 23(11):71–85) · Myers et al. 1997 (*Amulet*, IEEE TSE 23(6):347–365; the reference manual CMU-CS-95-166-R2) · Myers & Kosbie 1996 (*Reusable Hierarchical Command Objects*, CHI'96, pp. 260–267) · Johnson, Roberts, Verplank, Smith, Irby, Beard & Mackey 1989 (*The Xerox "Star": A Retrospective*, IEEE Computer 22(9) — **an unofficial mirror**; the IEEE edition unchecked) · Xerox 1981 (*STAR Release 1 Product Software Functional Specification* 596P81779 v5.3, bitsavers scan) · Symbolics (*Programming the User Interface*, Genera 8.x, 1986 Vol. A; *CLIM Release 2.0*; bitsavers scans, OCR text layer) · Coutaz 1997 (*PAC-ing the Architecture of Your User Interface*, DSV-IS'97, Springer, pp. 15–32, Clips-IMAG Grenoble) · Borning 2026 (*Constraints and Constraint Solvers in ThingLab*, a 2026-11-12 draft, University of Washington; an informal draft with tool-generated appendices, stated by the author).

Obtained but not used as a basis: Miller 1956 (a third-party transcription, York University); Cowan 2001 only as corroboration of the capacity ceiling.

### 7.3 Not obtained (supports no conclusion)

| Category | Literature | Actual status |
|---|---|---|
| Cognition and the human constants | Hutchins, Hollan & Norman 1985 (*Direct Manipulation Interfaces*, HCI 1(4)) — the original "two gulfs" sentences | metadata only (publisher 403) |
| | Shneiderman 1983/1982 — the definition of direct manipulation | metadata only |
| | Norman 1988 (*The Psychology of Everyday Things*) | the author's site's bibliography only |
| | Hollan, Hutchins & Kirsh 2000 (distributed cognition); Kirsh & Maglio 1994; Kirsh 2010; Zhang 1997; Larkin & Simon 1987 | registry abstracts only |
| | **Miller 1968 (AFIPS '68) — the 0.1/1/10 s thresholds; Card, Robertson & Mackinlay 1991 (CHI '91) — the constants** | metadata only; the former's registered title is *Response time in man-computer conversational transactions* |
| | Guiard 1987; Beaudouin-Lafon 2000; Morales Díaz 2022 (MexIHC '22, single author) | abstracts or metadata only |
| Prehistory | Pygmalion (Smith 1975); ThingLab 1981 (TOPLAS 3(4)); Fabrik 1988; Reenskaug 1979; Boxer | no primary text |
| Architecture history | Seeheim (1985); Arch (1992); Dix 1991; **Myers 1995 (actually TOCHI 2(1):64–103; the technical report link timed out)**; Buxton 1990; Cassowary 2001; Peyton Jones et al. 2003 | metadata only |
| Language action | Austin 1962; Searle 1969/1975; **Winograd & Flores 1986**; Pask 1976; Laurel 1991; Suchman 1987 | landing page or metadata only (the books not opened) |
| Machine side | Berry & Gonthier 1992 original; Datalog surveys; TQuel; Hoare 1985; Honda 1993; Abowd & Dix 1992 | metadata only |
| Version checks | the Star retrospective's IEEE edition; Card et al. 1983 past p. 33 and the original GOMS chapter | not opened |

### 7.4 The correction ledger (where the departure's expectations were corrected by primary sources)

Myers 1995's venue is TOCHI 2(1), not TOCS 14(2) · PAC 1997 has one author (Coutaz), not the co-author list the lead gave · Card, Robertson & Mackinlay 1991 is CHI '91, not UIST · Morales Díaz 2022 is single-author, MexIHC '22, not CHI · Adapton's and Naiad's author lists differ from the departure's lists (author pages, project pages and Crossref are authoritative) · Sketchpad does not use the word "propagation" (its own terms: relaxation, one pass method) · **Sketchpad already has one-way constraints, with a divergence warning** — not a later invention of higher-order constraint systems · Star's "modeless" must be qualified: the 1981 specification says "Move is a mode.", the 1989 retrospective says modes were avoided but "not completely modeless" · The Garnet input-model paper's title is *A New Model for Handling Input* (TOIS 1990), not CHI 1990 · "Composing Reactive Animations" is a tutorial on conal.net, not a conference paper · Card et al. 1983's readable range is the publisher's preview to p. 32; the "1983 edition" scans online are the 1986 handbook restatement · Fran 1997's PDF text layer is garbled; quotations come from eye transcription (a first transcription error was corrected on review) · Engelbart 1962's report number is inconsistent between the official page and the transcription, unresolved · **Miller 1956's "7" is not a constant**: Cowan 2001 tightens pure capacity to about four chunks, and Card et al.'s values are "typical + range" — hence this derivation's refusal to write any such number as a kernel constant · One Clark & Brennan sentence: a survey transcription read "the common ground cannot …"; eye-checking scan p. 128 showed no "the" in the original; corrected (found by human review after the automated match of 85 English quotations).

---

## 8. After the fact: how it stands to the kernel that already existed

**This section took no part in the derivation.** It was written after all of it, using only conclusions verified in the previous repository analysis (header comments and code), to answer a natural question: how far is the kernel derived from zero from the kernel that already existed ([Acta](../../reference/glossary.md#acta), v0.14.1)? Anything marked "to be checked" was not re-read.

| Derived from zero | The existing kernel | Judgment |
|---|---|---|
| M1 the command ledger (fold + cursor) | L2 ACTA: "state ≡ fold(prefix[1..cursor]); undo/redo are cursor motions; a new act after undo truncates the unconfirmed tail" | **the same.** An independently derived kernel coincides with the existing one at the core — independent corroboration of L2 |
| Law one, law three | L1 [TICK](../../reference/glossary.md#tick): one causal order, `wall_ms` display-only | **consistent.** To be checked: do all non-deterministic inputs (external returns, generated identifiers) enter as [entry](../../reference/glossary.md#entry) data |
| M2 the gesture session | L3 BEHAVIOR (sampled per frame, no entry until commit); L7 PROTOCOL (open → complete/cancel); L6's behavior machines | **three implementations of one mechanism**: all three are "a turn in progress, provisional, entering on commit". This design sees them as one thing (the session stack). To be checked: are behavior-machine transitions part of the provisional suffix, or committed history — if committed, undo would undo interactor state too |
| M3 projection settlement + law two | L5 PRESENT: a typed presentation tree; "every channel serializes the same canonical bytes" | **consistent** (the same bytes = the same stream visible). To be checked: settlement in dependency order, each quantity at most once; presentation strictly after settlement, one frame per turn |
| — (M3's cache) | L4 TRACE: every frame commits a `present.frame` entry; the [raster](../../reference/glossary.md#raster) channel renders "the last present.frame in the ledger" | **the cache is necessary; entering *history* by default does not pass the first gate.** Keeping "the frame the human saw" is necessary — hit testing and channel agreement must be against the presented frame, not a recomputed one — but writing *every* frame into the ledger as history is, by law two, the entry of derived data, necessary only when "frame readings are inputs to later state" or "the presentation code's version may change and replay is irreproducible". A preliminary check found dispatch by entry kind only at `protocol.complete`/`protocol.cancel` and the [compaction](../../reference/glossary.md#compaction) path, and no fold reading `present.frame` (grep only, not read line by line) |
| 3.4 the typed vocabulary | L6 ACT: "input compiles to a typed command on a named object" | **consistent on the command side.** To be checked: whether "what can be done to a type" exists as a queryable, displayable projection |
| Law four the budget | L8 CONSTANTS: `{70, 100, 70, 7000, 4, 10}` with sources; the budget ladder's four rungs | **partly consistent, partly at odds.** Consistent: the budget as the quantity that decides trade-offs. At odds: (1) the primary values are "typical + range" (70 [25–170], 100 [50–200], 70 [30–100] ms) — single constants drop the ranges; (2) the ladder's multipliers (≤2×, ≤4×) have no primary basis in the literature read and should be marked as design choices; (3) 10 bits/s is a throughput, not the same quantity as response time |
| Law four's equivalence test | the goldens and the fuzz campaign's invariants | **consistent**: the reference path is the fold; "any optimized path = the reference path" should be written as an explicit test obligation |

**The difference, in sum.** Derived independently and already present: one core (ledger + fold + cursor), the total-order law, the one-turn-one-settlement law, the typed presentation tree. Four things this design would do: unify L3, L7 and the behavior machines into one "session stack" mechanism (two fewer parallel concepts); promote "display = the settled projection" from an implicit practice to a law, with at-most-once and one-frame-per-turn; audit L4 and, if frame readings are not state inputs, demote it to a cache/log outside the ledger; change L8's constants to "ranged configuration" and mark the ladder multipliers as design choices. What this design would not touch: the governance apparatus (gates, rules, decision records) is outside the scope of *what a UI is*; its staying or going is decided by engineering need, and it is not counted in the kernel's convergence count.

---

## See also

- [`2026-12-27-world-route.md`](2026-12-27-world-route.md) — the kernel this derivation commissioned: essence sentence → four requirements → eight laws.
- [`2026-12-25-mechanism-redesign.md`](2026-12-25-mechanism-redesign.md) — the four gates as the mechanism redesign states them.
- [`intent.md`](intent.md) — the one-page orientation: the two questions in one screen.
- [`non-goals.md`](non-goals.md) — what the project declines, in the same spirit of default refusal.
- [`../../research/2026-12-28-ui-essence-derivation-memo.md`](../../research/2026-12-28-ui-essence-derivation-memo.md) — the record, in the original, with the complete ledger.
