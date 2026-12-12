<!--
freshness: { owner: "oldaying", reviewed: "2026-12-05" }
-->

# ADR-0035: The conversation kernel spike — the turn (instant coherence) and repair as a protocol move, as the paradigm review's registered instrument

> Filed under `decisions/proposed/` per the lifecycle. Essence Check included: this decision touches the paradigm-level question (the derivation track's semantics), though it changes no shipping API. The research record behind it is [2026-12-05-paradigm-archaeology-review.md](../../research/2026-12-05-paradigm-archaeology-review.md).

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is **Proposed**. Upon acceptance, the status becomes **Accepted** and the file moves from `decisions/proposed/` to `decisions/accepted/`. The current authoritative status is in the `## HISTORY

- 2026-12-11 — RETIRED from the tree by ADR-0058: the whole
  `conv/` research line (the kernel spike and the tape line it
  grew into) leaves the working set. The spike's question was
  ANSWERED and harvested before deletion: the role mapping and
  the protocol states were promoted into shipping semantics
  (ADR-0048's disposition; the tape kernel IS the shipping kernel
  since ADR-0056, promoted from this line's own `conv/tape/c`
  leg). This ADR's prose stands as the record; its file links are
  git-history anchors now (the files live at SHA 2ccdc65 and
  earlier). The deletion-before-green discipline: this memo's own
  two suites ran 9/9 + the C evidence leg green on the deletion
  day, recorded in ADR-0058's Status.
` log and the lifecycle subdirectory under which the file is filed.

Date: 2026-12-05

## When to use this decision

This decision applies to the paradigm-level question: whether the shipping engine's per-write push (`src/estimate.c`), the derivation track's per-record tick (`slice/`, `v5/`), or the turn (instant) should ground the NEXT re-derivation — and whether v4's enumerated additions (Interpretant / Perlocution / Breakdown) are better derived as protocol states than admitted as abstractions. Anyone evaluating R-series directions, the ADR-0009 disposition, or the coherence hazards named below applies this ADR. The instrument itself is `conv/` (the conversation kernel, `cnv_` namespace).

## When NOT to use this decision

This decision does NOT govern the shipping API, the channel×form matrix, the focus ring, or any v0.x feature work — it registers a research instrument and a set of testable claims, not a migration. It does not decide the seven shipping abstractions are wrong (they stand); it does not commit the repo to a paradigm change (promotion has its own criteria, below). Do not cite this ADR as authorization to modify `src/estimate.c`'s notification semantics — that would be a shipping decision requiring its own ADR and its own evidence.

## Status

Accepted — 2026-12-07 (all three promotion criteria fired: (a) the E2 tearing leg, (b) ADR-0046, (c) ADR-0048; see Decision 6 for the firing citations). The quarantine (Decision 8c) SURVIVES acceptance: `conv/` remains a derivation instrument, and any shipping change still requires its own shipping ADR citing the measured evidence.

## Context

The paradigm archaeology review ([2026-12-05-paradigm-archaeology-review.md](../../research/2026-12-05-paradigm-archaeology-review.md)) asked: can a paradigm excavated from UI thought history REPLACE the current one, where the current one is now two tracks — the shipping seven (essence-enumerated typed values + denotation pipeline) and the intent-flow derivation (append-only log, causal cuts, tiered joins, attention ledger)? The review's verdict, in one paragraph:

1. Every MECHANISM-level candidate (records/views in the Eve line, immediate mode, solver constraints) is parity-or-absorbed — the intent-flow track has already independently re-derived Eve's temporal-database-plus-views core, minus the ecosystem bet that killed Eve; the rest were adjudicated by the Path C lineage record.
2. But the repo's own method is under-derived at the justification level: the essence-ENUMERATION method (survey N traditions, converge on categories) produced 5 categories (v2), then 9 (v3), then 10 (v4-clean), each wave's growth bounded only by survey effort — and v4-clean's own limitations section admits the sample is Western-Anglophone and that a different sample changes the convergence set. Enumeration is paradigm-neutral bookkeeping; it cannot answer "why this SET," and the four deferred candidates (D1-D4) are the standing symptom: they do not fit the enumeration game, so they are deferred indefinitely.
3. The missing lineages (verified absent from the theory-load registry: Pask's conversation theory — the cybernetic tradition's own account of what a conversation is, the line that runs from Ashby and Bateson and Maturana through Pask to the speech-act tradition the repo already registers (Winograd/Flores, Searle); Powers' perceptual control theory with Farrell & Hollands' and Taylor's interface application; the synchronous languages' instant and causality; FrTime and the self-adjusting computation line's glitch-freedom; Tanimoto's liveness; Laurel's enactment) converge on ONE generative principle the repo's two tracks are already reaching without naming it: **UI is a conversation — an inner loop of coherent turns and an outer loop of offer → uptake → repair — and the seven abstractions are the conversation's medium while the intent-flow is its record.**

Two concrete engine findings ground the "what's missing" half:

- **The shipping engine pushes per write.** `px_estimate_set` fires observers and auto-invokes perceptions immediately (the v0.5 Phase 2 design), so two sets in sequence expose the intermediate state to every channel; the aggregate channel (a total's a11y announcement, a status line) tears. `px_loop_pause`/`resume` is the MANUAL mitigation — the discipline exists, the theorem does not. A diamond A,B → C recomputes C once per source change (the classic multi-source glitch).
- **The derivation engine pulls per query but ticks per record.** `if5`/`ifl` folds cannot tear a read — but the clock is one tick per submitted record. There is no way to say "these N writes are ONE move, ONE visible state": no turn.

Both engines lack the same joint. That joint is what this ADR registers an instrument for — following the ADR-0025 precedent (the instrument is registered before it exists; here it is registered together with its suites).

## Decision

1. **Register the conversation kernel spike** at `conv/` (namespace `cnv_`, zero-dependency C17, integer-only, fixed arenas, no allocation — the slice discipline carried over; NOT wired into the root build or CI, the v4/v5/slice status). It exists as of this ADR with two suites, 24/24 green: `test_cnv_instant` (13) and `test_cnv_protocol` (11).
2. **The three falsifiable claims (the instrument's purpose):**
   - **T1 (instant coherence).** Writes staged inside one turn become visible together, exactly once, at commit — an observer of an aggregate can never see a half-applied pair. The hazard class is not mitigated (the `px_loop_pause` posture) but unrepresentable.
   - **T2 (glitch-free propagation).** Every derived word recomputes at most once per turn, in dependency-level order (FrTime's topological leveling, in C17), with change-driven memoization; every observer fires at most once per turn, strictly after all values are final.
   - **T3 (repair as a protocol move).** Breakdown is not an 8th abstraction: it is the CONTESTED state of the uptake protocol (offer → uptake → agree/contest → repair), DERIVED from the uptake comparison — `cnv_breakdown_count()` has no setter anywhere. v4's Interpretant / Perlocution / Breakdown are the demonstrated uptake, the surprise debit, and the contested position — protocol roles, not enumerated essence categories.
3. **The degenerate case is kept, not deleted:** `CNV_POLICY_EAGER` runs the SAME instant cycle once per write — the shipping engine's shape — and the suites assert it tears (`e1`) and double-derives (`e2`). If EAGER ever stops tearing, T1 is claiming to remove a hazard that does not exist; the guard is the theorem's honesty.
4. **The derivation claim is registered as a claim, not a result:** the seven shipping abstractions + v4's three are all ROLES of one conversation structure (the mapping table is in `conv/include/planex/cnv.h`), which is why this is a paradigm question rather than an engine question. The D1-D4 deferrals under this frame: affordance-as-relation = the OFFERED word (an affordance is an offer under negotiation); situatedness = an uptake's surprise is read against the CURRENT claim; breakdown = CONTESTED (absorbed); embodiment = the control hierarchy's plant side — honestly still unrepresented (the instrument covers Layers 1-3 semantics only).
5. **The theory-load registry gains suggested-level rows** for the excavated lineages (Pask; Powers + Farrell & Hollands + Taylor; Berry/Halbwachs synchronous; Cooper-Krishnamurthi FrTime + Acar/Adapton/Mokhov incremental; Tanimoto liveness; Laurel; Beaudouin-Lafon instruments), each with its primary source and named trigger — the vocabulary-level landing of the archaeology. The Engelbart row already exists implicitly through ui-essence-layers' Layer 6; Tanimoto's trigger is the E-series residency leg's scale.
6. **Promotion criteria (the falsifiable path out of Proposed):** the conversational paradigm graduates from instrument to derivation direction only if: (a) the shipping coherence hazard is MEASURED real in a corpus app (an aggregate channel tearing — the E-series residency leg is the natural carrier) — **FIRED 2026-12-07, the E2 tearing leg** ([measurements/e2-tearing-leg/](../../../instruments/intentflow/observations/e2-tearing-leg/)): 500 torn aggregate announcements in 500 logical moves under the shipping engine's per-write push (a 1:1 rate, reproducible on any checkout), the named manual mitigation (`px_loop_pause`/`resume`) measured NOT to cover the v0.5 Phase 2 auto-invoke seam (the pause arm tears identically), and the diamond double-fire counted (1000 recomputes for 500 moves); (b) at least one vNN extension re-expresses as protocol moves over turns with less code than its current form — **FIRED, ADR-0046** (the chunk suite's AO battery: repairs 6 vs 4, breakdowns 6 vs 4, surprise 9 vs 7); (c) the ADR-0009 disposition cites the turn/uptake semantics as the derivation principle rather than another enumerated category list — **FIRED, ADR-0048**. All three fired: the paradigm graduates from instrument to derivation direction. The quarantine clause (Decision 8c) survives this graduation — the instrument's semantics still do not leak into the shipping API without a shipping ADR citing the measured evidence, and this clause does not allow a successor to waive it.

## Essence Check

1. **Which essence axis does this serve?** The semantic interface at the paradigm level: what a "state change" is (a turn), what "understanding" is (a demonstrated uptake), and what "breakdown" is (a contested protocol position). No shipping axis changes.
2. **What is the minimal mechanism?** One kernel, three concepts: the turn, the level-ordered propagation over declared dependencies, and the uptake protocol's state machine. No new shipping abstraction, no shipping API change, no new vocabulary promoted into canonical/ — the claims live in an instrument's tests.
3. **What does it NOT add?** No 8th abstraction (the point of T3 is that the enumerated candidates were roles, not categories); no change to `px_estimate_set`, `px_loop`, or the if5 core; no claim the seven are wrong — the mapping table claims they are DERIVED (which, if it survives, is the stronger defense).
4. **How is it falsifiable?** The two suites are the falsifiers: T1/T2 die if any torn pair or double derive appears under the turn policy (a2/b1), or if the eager degenerate case stops tearing (e1 — the vacuity guard); T3 dies if a CONTESTED state can be produced by any path other than a mismatched uptake (i3 pins the derived arithmetic). The paradigm claim dies if the mapping table cannot express a corpus pattern (promotion criterion b).
5. **Scope boundary?** Layers 1-3 semantics, instrument scale (fixed arenas, integer values, single conversation). Embodiment (D1) stays deferred — the control hierarchy's plant side is named as out of scope, not silently dropped. This ADR does not govern the shipping engine; a future shipping change to notification semantics cites this ADR only as evidence, not as authority.

## Consequences

### Positive

- The coherence hazard class (torn aggregates, diamond double-fires) gets a demonstrated alternative with the manual discipline (`px_loop_pause`) upgraded to a structural theorem — while the degenerate case stays representable and tested, so the claim is honest about what it removes.
- v4's Interpretant / Perlocution / Breakdown are derived as protocol roles instead of admitted as categories — if the mapping survives, ADR-0009's disposition gains a principle (the conversation) where it currently has a list (nine categories).
- The uptake ledger (surprise, repairs, breakdowns — all derived counters) is the conversation-scale form of v5's attention economy (INITIATIVE/SURPRISE debits), giving the R-series a named outer-loop semantics.
- The archaeology's seven missing lineages land in the registry with named triggers, not as prose in a frozen doc.

### Negative

- A fourth prototype tree (`v4/`, `slice/`, `v5/`, now `conv/`) to maintain at instrument grade; the repo's surface grows by ~1,300 lines of non-shipping code.
- The turn model is a REAL semantic constraint (batched visibility) that, if promoted, changes `px_estimate_set`'s contract — the ADR is honest that this is a cost to be argued in a future shipping ADR, not a free upgrade.
- The paradigm claim (Decision 4) is unproven at corpus scale; a mapping table in a header is an assertion until a pattern class is re-expressed with it (promotion criterion b).

### Neutral

- `CNV_POLICY_EAGER` intentionally reproduces a hazard class the shipping docs already acknowledge (the batch-updates rationale in `px_loop_pause`); the spike demonstrates it in one file rather than leaving it implicit in two engines' documentation.

## Alternatives Considered

### Alternative A — register nothing; keep the review's findings as a research doc

Rejected: the repo's own precedent (ADR-0025) is that a falsification instrument is registered BEFORE or WITH its construction, so that the instrument's claims are citable by number and its promotion path is written before advocacy begins. A paradigm claim left in prose is exactly the "assertion without a falsifier" the doc gates exist to prevent.

### Alternative B — fix the shipping engine now (turn-batched `px_estimate_set`)

Rejected for this round: batching changes the shipping notification contract for every existing caller, and the hazard has not yet been MEASURED in a corpus app (promotion criterion a). The spike quarantine is the honest order: demonstrate the theorem, measure the hazard, then argue the shipping change with evidence. (Also the Path C record: changing engine semantics and claiming a paradigm at the same time is Eve's failure mode 1 at library scale.)

### Alternative C — add the turn to v5 instead of a new tree

Rejected for now: v5's master discipline is "extend the slice, never alter it," enforced by the differential on the registered observation surface — but the turn ALTERS observable semantics (tick granularity), so it cannot enter v5 as an extension. A new instrument tree is the same quarantine discipline applied one level up.

## Refutation Criteria

This decision is refuted if any of the following is demonstrated:

1. A torn pair (half-applied turn state) observed by any observer under the turn policy — `test_cnv_instant` a2 fails.
2. A derived word recomputing more than once per committed turn under the turn policy — b1 fails.
3. The eager policy FAILS to reproduce the hazard class (no torn pair, no double derive) — e1/e2 fail, and T1/T2 are claiming to remove a hazard that does not exist.
4. A CONTESTED state reached by any path other than a mismatched uptake (a setter, a direct write) — T3's derived-state property is broken; i3 fails.
5. On promotion review: the corpus's real aggregate channels (the a11y announcements, the status lines) show NO measurable tearing under the current shipping engine — then the turn removes nothing measurable and the promotion criteria fail honestly.
6. On promotion review: no vNN extension re-expresses over turns + protocol moves with less code — then the mapping is a renaming, not a derivation, and the paradigm claim dies (the drop-in replacement verdict, by the review's own standard).

## Regression Clause

If a successor supersedes this ADR, it inherits: (a) the derived-state property — breakdown remains a protocol position with no setter, never re-enters as a primitive flag or an enumerated abstraction (the v4 trio stays derived or gets re-argued against this clause); (b) the degenerate-case containment — the eager (per-write) mode remains representable and tested, never silently deleted, so any successor theorem about coherence carries its own vacuity guard; (c) the quarantine — the instrument's semantics do not leak into the shipping API without a shipping ADR that cites measured evidence (criterion a), which this clause does not allow a successor to waive.

## CAVEATS

- Instrument scale: fixed arenas (64 words, 4096 log entries), integer values, single conversation, single writer. None of these are library-grade claims; they are the capacities of a falsification instrument.
- The mapping table (Decision 4) is the ADR's most falsifiable and least proven element — it is registered as a CLAIM with a promotion path, not as a result. A mapping is a derivation only when something previously expressed differently re-expresses over it with measurable economy (criterion b).
- Embodiment (D1) is not absorbed by this frame — the control hierarchy's plant side is out of scope, named, not hidden. Situatedness and affordance-as-relation are given readings, not implementations.
- The spike does not link, include, or depend on any shipping source; nothing in `conv/` runs in CI. Its green suites are reproducible by `make` in `conv/` on any checkout with a C17 compiler.

## Known issues

- `cnv_value_at` is a backward scan over the log (O(n_log); fine at instrument scale, a fold or per-word journal would be the library-grade form — the v5 pattern). Landed by [ADR-0037](../proposed/ADR-0037-epoch-journal-tw5.md): the per-word epoch journal (the library-grade form this issue named), with the degenerate scan kept public as the measured fallback.
- A policy switch mid-turn is legal and the mixed turn commits its staged remainder through the instant cycle; the combination is tested only implicitly (the policy tests open their own turns). Registered, not pinned.
- The uptake protocol resolves claims by exact integer equality (teach-back as demonstration); a tolerance-bearing claim (an interval uptake) is a library-grade question the instrument does not answer.

## HISTORY

- 2026-12-07: Accepted — promotion criterion (a) fired by the E2 tearing leg ([measurements/e2-tearing-leg/](../../../instruments/intentflow/observations/e2-tearing-leg/), the corpus-idiom instrument on the shipping engine: 500 torn aggregate announcements per 500 logical moves, the pause discipline measured outside the auto-invoke seam's reach, the diamond double-fire counted), joining (b) (ADR-0046) and (c) (ADR-0048). The quarantine survives (Decision 8c); no shipping change is licensed without its own ADR.
- 2026-12-05: Proposed. The kernel + both suites (24/24) + the paradigm archaeology research record + the registry's suggested rows land together (changelog [Unreleased]).

## References

- Code: `conv/include/planex/cnv.h` (the API, the mapping table, the theorems), `conv/src/cnv_core.c` (the turn cycle, the level-ordered propagation, the uptake protocol), `conv/tests/test_cnv_instant.c` (13), `conv/tests/test_cnv_protocol.c` (11)
- Research record: [2026-12-05-paradigm-archaeology-review.md](../../research/2026-12-05-paradigm-archaeology-review.md) — the excavation, the evaluation matrix, the verdict, and the verified reading list
- Related ADRs: ADR-0009 (the essence re-derivation this ADR offers a principle for), ADR-0010 (the honesty downgrade this ADR builds on), ADR-0012 (the v4 pressure test), ADR-0025 (the register-the-instrument precedent), ADR-0026 (the extend-never-alter discipline Alternative C cites), ADR-0008 (the loop whose pause/resume discipline T1 upgrades to a theorem)
- External (the excavated lineages; primary sources in the research record's verified reading list):
  - Pask, *Conversation Theory: Applications in Education and Epistemology* (Elsevier, 1976) — teach-back; understanding as demonstrated agreement over entailments
  - Powers, *Behavior: The Control of Perception* (Benchmark, 1973); Farrell & Hollands, "Perceptual control and layered protocols in interface design," *IJHCS* 50(2), 1999; Taylor, "Layered protocols for computer-human dialogue. I: Principles," *IJMMS* 28(3), 1988
  - Berry & Gonthier, "The ESTEREL synchronous programming language: design, semantics, implementation," *Science of Computer Programming* 19(2), 1992; Halbwachs, Caspi, Raymond & Pilaud, "The synchronous data flow programming language LUSTRE," *Proc. IEEE* 79(9), 1991 — the instant, causality, coherence
  - Cooper & Krishnamurthi, "Embedding dynamic dataflow in a call-by-value language," *PLDI 2004* (FrTime) — the leveling algorithm T2 miniaturizes, and the embedded-in-C host problem
  - Acar, Blelloch & Harper, "Adaptive functional programming," *POPL 2002*; Hammer et al., "Adapton: composable, demand-driven incremental computation," *PLDI 2014*; Mokhov, Mitchell & Peyton Jones, "Build systems à la carte," *ICFP 2018* — the incremental-computation theory both engines invoke without citing
  - Tanimoto, "A perspective on the evolution of live programming," *LIVE 2013* — the liveness scale the E-series residency leg measures on
  - Laurel, *Computers as Theatre* (Addison-Wesley, 1991); Engelbart, *Augmenting Human Intellect: A Conceptual Framework* (SRI, 1962); Beaudouin-Lafon, "Instrumental interaction: an interaction model for designing post-WIMP user interfaces," *CHI 2000*; Granger, "Two years of Eve" (2016), the records/views line the derivation track independently re-derived
