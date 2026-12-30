# The world route — a named road, not a fourth letter

> Vocabulary: [world](../../reference/glossary.md#world), the [tick](../../reference/glossary.md#tick), and [acta](../../reference/glossary.md#acta) — the kernel's name through v0.19.0, kept by the historical ADR file names this note links.

> **Status**: Canonical design note, dated 2026-12-27. The shipping decision is [ADR-0097](../../decisions/proposed/ADR-0097-the-acta-kernel.md); the law battery ([test_world.c](../../../tests/test_world.c), 53 laws) and the canonical tour ([world_counter.c](../../../examples/world_counter.c)) are the implementation half of this note. It consumes the [2026-12-25 buried-lineage excavation](../../research/2026-12-25-buried-lineage-excavation.md) and completes the mechanism redesign ([2026-12-25-mechanism-redesign.md](2026-12-25-mechanism-redesign.md)) by taking the last step that work left open: the face itself.
>
[> Vocabulary note: this note uses the kernel substrate's terms with their glossary meanings — entry](../../reference/glossary.md#entry)[, cursor](../../reference/glossary.md#cursor)[, fold](../../reference/glossary.md#fold)[, behavior](../../reference/glossary.md#behavior)[, justification](../../reference/glossary.md#justification)[, band](../../reference/glossary.md#band)[ — plus action](../../reference/glossary.md#action)[ and paradigm](../../reference/glossary.md#paradigm) where the argument touches them.

---

## 1. Why a name, and why not "Path D"

The [path-C lineage](../background/path-C-lineage.md) sorts sixty years of UI implementation into three answers to *"how do I build widgets?"*: Path A, the component tree; Path B, immediate mode; Path C, the constraint graph + time function + speech-act stack. A "Path D" would accept that taxonomy's question — it would be one more widget-building strategy competing on the same axis.

The commissioned route (2026-12: abandon the Path C assumptions entirely, derive the kernel and its mechanisms from UI's essence, converge the mechanism count to that essence) starts one level lower, at *"what is a UI?"* — and its answer does not mention widgets at all. What it names is the **medium**, not the method. So the route takes the medium's name:

> **Acta** — Latin: *things done; the record of acts.* (The kernel took
> the medium's name Acta at this note's date; the world session and
> ADR-0115 later gave the kernel its thesis's name — the historical
> name's etymology stays what it always was.)

The Acta Diurna ("daily acts"), published in Rome from 59 BC under Julius Caesar and recorded in Pliny the Elder's *Natural History*, was the first public, ordered, dated record of what was done in the city — posted in the Forum, readable by every party, the reference both sides could hold each other to. It is, functionally, history's first commit log. That is precisely this kernel's thesis of what a UI is (§2): the only medium the human–machine coupling has is a shared, ordered record of confirmed acts. The kernel is that record and the laws that keep it honest.

[The name is also deliberately modest. The record does not claim to be the state, the semantics, or the vision — it is the *acts*, and everything else is derived. An honest name for an architecture whose central operation is the fold](../../reference/glossary.md#fold).

## 2. The derivation, essence → laws

Every step below cites its source; the verification levels follow the excavation's honesty ledger (**[opened]** = the source was opened and read; carried entries were opened in the 2026-12-25 pass and re-checked by citation record this pass).

**The essence sentence.** A UI is the coupling between two radically asymmetric systems — a slow intentional system (human throughput ≈ **10 bits/s**; Zheng & Meister, "The unbearable slowness of being: Why do we live at 10 bits/s?", *Neuron* 113(2):192–204, 2025 **[opened]**; WM 4±1 chunks, Cowan, *BBS* 24(1):97–185, 2001 **[opened]**; cycle times 100/70/70 ms, Card, Moran & Newell, *The Psychology of Human-Computer Interaction*, 1983 **[opened]**) and a fast computational system (GHz). The coupling has exactly two directions — Norman's two gulfs (*The Psychology of Everyday Things*, Basic Books, 1988, Ch. 3 **[opened]**) — and the only medium it has is a **history of acts both sides have confirmed** (Winograd & Flores, *Understanding Computers and Cognition*, Addison-Wesley, 1986, Ch. 5 **[opened secondary]**; the event-sourcing fold, Fowler, "Event Sourcing", 2005 **[opened]**).

From that sentence, four requirements (inherited verbatim from the mechanism redesign, each still anchored):

- **R1** — the history is attestable: every step nameable, replayable, foldable to the visible state.
- **R2** — the machine side must present a continuous-time view (Elliott & Hudak, "Functional Reactive Animation", ICFP 1997 **[opened]**).
- **R3** — propagation is deterministic and incremental (the synchronous languages' logical instant **[opened]**; Acar, Blelloch & Harper, "Adaptive Functional Programming", POPL 2002 **[opened]**).
- **R4** — presentation is typed (Genera's presentation types and output recording, Symbolics 1986 **[opened]**).

And from the requirements, eight laws — the whole kernel. Each law below states what it is, which requirement breaks without it (the default-refusal gate), the alternatives it eliminates (the exclusivity gate), and its API face in [world.h](../../../include/planex/world.h).

### L1 · Tick — one causal order

[Every entry](../../reference/glossary.md#entry)'s identity IS its logical instant: one dense counter, no second clock. `wall_ms` is display metadata, never causal, never in the dump. Without it, "why did it become this" has two answers and R3's determinism half fails.

| Alternative | Rejected because |
|---|---|
| Wall-clock stamps | non-reproducible; causality inverts under skew |
| Frame numbers | a second, competing order source |
| Separate tick + seq counters | the same corruption, one level up — the world kernel merges them where the band kept two notions |

### L2 · world — the ledger, the cursor, the fold

[Append-only; state ≡ fold](../../reference/glossary.md#fold)[(prefix[1..cursor]); undo = cursor](../../reference/glossary.md#cursor) left, redo = right; a new act after undo **truncates** the unconfirmed tail — one history, never two. `world_commit` is the single mutation gate of the entire kernel. Without the ledger there is no medium at all (R1 fails).

Memory management within the law (ADR-0100): the confirmed prefix may fold into one [epoch](../../reference/glossary.md#epoch) marker — [compaction](../../reference/glossary.md#compaction) keeps seqs stable, rides the caller's [checkpoint](../../reference/glossary.md#checkpoint), hands the audit text to the caller, and becomes the undo floor. The ledger is append-only in the live window; the fold is a custody transfer, not a rewrite.

| Alternative | Rejected because |
|---|---|
| Snapshot stacks | a second source of truth — the defect the 2025 redesign removed |
| Command/inverse pairs (QUndoStack) | every command hand-writes its inverse; inverses drift |
| Fork-preserving undo (keep the tail) | two visible timelines; single truth breaks |

### L3 · Behavior — sampled state, not history

Time-varying state is a pure function of the tick, sampled per frame, writing **no** entry; it becomes history only by commit (exactly one `behavior.commit`). Elliott & Hudak's behaviors/events split, with the space-leak lesson applied (Push-Pull FRP, 2009 **[opened]**). Without it, animation and dragging are discrete lies (R2 fails).

| Alternative | Rejected because |
|---|---|
| Pure events (Elm post-FRP) | Elm's own farewell-to-FRP postmortem: continuous interaction is lost |
| Sample caches in state objects | caches the value, loses the semantics |

### L4 · Trace — propagation is ledger-first-class

Every frame commits exactly one `present.frame`[ entry](../../reference/glossary.md#entry) whose payload embeds the repair readout `{nodes, added, removed, changed, depth, sampled}` — the propagation audit lives in the medium, not in console counters. v1 ships the priced bottom rung: typed rebuild + diff (the ImGui rung, made honest by measurement); Acar-style incremental repair is the registered next depth under the same contract. Without the readout, "what did that update cost" has no answer (R3's incremental half).

| Alternative | Rejected because |
|---|---|
| Dirty-flag graphs | answers "who is dirty", never "what shape was the repair, at what cost" |
| Silent rebuild | the mainstream default; the audit vanishes |

### L5 · Present — one tree, every channel

What the human perceives is one typed presentation tree with path identity (`/counter/inc`); `world_serialize` renders it once to canonical bytes, and the frame entry's payload IS those bytes — display, a11y, and test snapshots all drain the same render, so channels cannot drift (Genera's law; the 2025 M5 unification, now the whole presentation story). Without typed presentation, a click is a coordinate (R4 fails).

| Alternative | Rejected because |
|---|---|
| Component tree + diff (React/Flutter) | identity by key patches; a11y as a bolt-on channel |
| Immediate redraw (ImGui) | no cross-frame object identity |
| Parallel channel renderers | drift by construction — the pre-redesign defect |

### L6 · Act — typed commands, behavior machines as folds

Input compiles to a typed command on a named object (`world_command`); interaction behaviors are state machines **mounted** on presentation paths (many-to-many, idempotent); a machine's current state is a **fold of its transition entries** in the visible prefix — so undo rolls behavior machines back with zero bookkeeping. GARNET's interactor insight (Myers, CMU, 1990 **[opened]**) plus the transitions-are-entries discipline (ADR-0095's M7), unified. Without it, behavior embeds in objects and is neither reusable nor auditable (R4's decode side fails).

| Alternative | Rejected because |
|---|---|
| Direct callbacks | neither composable nor auditable |
| Machines with their own state fields | undo needs compensation logic; state drifts from the ledger |
| Behavior embedded per object (HyperCard) | not reusable across objects |

### L7 · Protocol — promises with closure pointers

[Machine-side work runs open→complete/cancel; the completion's justification](../../reference/glossary.md#justification) names the promise it closes, so the promise's state is a fold — undo re-opens it, redo re-closes it, no flags anywhere. Winograd & Flores' conversation for action, mechanized. Without it, the machine's half of the conversation is invisible (R1's machine side fails).

| Alternative | Rejected because |
|---|---|
| Promises/futures (JS-class) | no protocol position, no replay, no undo |
| Scattered booleans | the pre-redesign shape; unauditable |

### L8 · Constants — the coupling's physics, cited

One config object the kernel consults: 70/100/70 ms cycles, 7000 ms attention decay (MHP 1983 **[opened]**), 4±1 chunks (Cowan 2001 **[opened]**), 10 bits/s (Zheng & Meister 2025 **[opened]**). Frame budgets and the LOD ladder derive from it. Without it, the asymmetry the essence sentence names is unpriced, and thresholds scatter into magic numbers.

| Alternative | Rejected because |
|---|---|
| No constants layer | every mainstream stratum's choice; the physics is invisible |

## 3. The convergence check (the baseline law)

The commission's baseline: the mechanism total must **converge** toward the essence, not inflate toward a feature list. The count here is **eight laws for four requirements**, and each law names the requirement that breaks without it — the same count the 2025 mechanism redesign settled (M1–M8), now expressed as the architecture itself rather than machinery beneath an older face:

| 2025 mechanism | world law | What changed |
|---|---|---|
| M1 tick | L1 | seq and tick are **one counter** now (the band kept two notions) |
| M2 ledger + cursor | L2 | truncation semantics made explicit (one history, never two) |
| M3 behavior/event | L3 | unchanged in substance; new face |
| M4 trace readouts | L4 | the readout is embedded in the frame entry (ledger-first-class by construction) |
| M5 typed presentations | L5 | the tree is the whole presentation story; one serializer |
| M6 interactors | L6 | machine state is now a **fold** (undo-correct by construction) |
| M7 commitment protocol | L7 | closure via justification pointers (undo-correct by construction) |
| M8 constants | L8 | unchanged in substance; new face |

Nothing was added. The redesign is a **re-expression with three unifications** (one clock, state-as-fold machines, one serializer) — the mechanism count did not grow, and no law is redundant: delete any row and a named requirement fails.

## 4. What this route drops, honestly

The seven-abstraction face (Estimate, Relation, Closure, Perception, px_loop, intent compilation, px_interaction) was the last Path C structure standing: it *is* the constraint graph + time function + speech-act trinity, plus four more. As **architecture** it is superseded. As **semantics**, its surviving ideas live on inside the laws, mapped:

[- Estimate](../../reference/glossary.md#estimate) → L3 (behaviors carry the time dimension; uncertainty did not survive the gates — no law needs it, so it is gone, not hidden)
[- Relation](../../reference/glossary.md#relation) → L5 paths + L2 justification chains (the graph that remains is the one the medium needs)
[- Closure](../../reference/glossary.md#closure) → L7 (the speech-act structure that earns its keep is the commitment protocol)
[- Perception](../../reference/glossary.md#perception) → L5 (one tree, every channel)
- px_loop → L4's frame cadence
- intent compilation → L6's typed command
- px_interaction → L6's mounted machines

The legacy surface keeps compiling until its removal leg ([ADR-0097](../../decisions/proposed/ADR-0097-the-acta-kernel.md) registers the schedule); nothing in world calls it, and nothing in it knows world exists.

## 5. Sources

- Zheng & Meister, "The unbearable slowness of being: Why do we live at 10 bits/s?", *Neuron* 113(2):192–204, 2025 — [opened] (PubMed record).
- Card, Moran & Newell, *The Psychology of Human-Computer Interaction*, Lawrence Erlbaum, 1983 — [opened] (the MHP chapter).
- Cowan, "The magical number 4 in short-term memory", *BBS* 24(1):97–185, 2001 — [opened] (carried from the excavation).
- Norman, *The Psychology of Everyday Things*, Basic Books, 1988, Ch. 3 — [opened] (carried).
- Winograd & Flores, *Understanding Computers and Cognition*, Addison-Wesley, 1986, Ch. 5 — [opened secondary] (carried).
- Elliott & Hudak, "Functional Reactive Animation", ICFP 1997 — [opened] (conal.net/papers/icfp97).
- Elliott, "Push-Pull Functional Reactive Programming", Haskell Symposium 2009 — [opened] (carried).
- Acar, Blelloch & Harper, "Adaptive Functional Programming", POPL 2002 — [opened] (cmu.edu/papers/popl02).
- Genera Dynamic Windows / presentation types, Symbolics, 1986 — [opened] (carried, the Genera encyclopedia entry).
- Myers, GARNET interactors, CMU, 1990 — [opened] (carried, the CMU GARNET page).
- Fowler, "Event Sourcing", martinfowler.com, 2005 — [opened] (carried).
- The world Diurna: Pliny the Elder, *Natural History*; the 1911 *Encyclopædia Britannica* entry "world Diurna" — [opened] (Wikisource).
