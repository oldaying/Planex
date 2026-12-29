<!--
freshness: { owner: "oldaying", reviewed: "2026-12-28" }
-->

# ADR-0104: The closure-aware compaction guard — a promise folds whole

## Status

Proposed (2026-12-28)

## Context

ADR-0100's protocol guard was deliberately conservative, and said so in its own Decision 5: "v1's conservative stance: protocols are session-scoped; a closed protocol whose open entry folded is still refused — the refusal is cheap, the reasoning about folded closures is not." The limitations ledger carried the debt as row A5 (Low severity): a session that opens and completes many promises cannot fold ANY of them — the ledger keeps every promise's two entries live forever, which is exactly the unbounded-growth problem compaction exists to solve, one abstraction over.

The reasoning ADR-0100 deferred is now done, and it has a shape the cheap stance could not see: **the hazard is not folding a promise — it is folding HALF of one.** Once a promise's open entry is inside the epoch and its closure entry is still live, the ledger cannot honestly answer "is it open?": the closure walk (`acta__protocol_closed`) scans the live window, so a live closure is visible (closed ✓) — but UNDO below that closure makes the promise open again while its open entry stays folded, and a second fold would then strand the closure's just-pointer semantics in the archive. The split state has no honest answer; the design question is how to make sure it never arises.

The lineage note: this is the same atomicity move the epoch itself makes (ADR-0100: "the folded past is one atomic record"). A promise is the smallest unit of meaning in L7 — Winograd & Flores' conversation for action has exactly two terminal moves (complete, cancel) — so the promise, not the entry, is the fold's atom.

## Decision

1. **A promise's lifecycle folds WHOLE or not at all.** `acta__protocols_foldable` (protocol.c) now allows an open entry to fold iff the promise is visibly closed AND its closure entry is inside the same fold window (`closure <= floor`). A still-open promise's open entry still refuses the fold outright (ADR-0100's stance, kept — completing a promise whose open entry folded would commit a closure whose just-pointer resolves to the epoch while the archive holds the real target; the refusal is the honest shape). A promise that would fold SPLIT (open inside, closure live) refuses — the fold waits until the window covers both.

2. **Folded promises answer by the guard's invariant.** `acta_protocol_is_open` gains the epoch rule: an open entry inside the fold (`open_seq <= base`) is the guard's own proof the promise closed before the fold — the closure lives in the archive, not the live window, so the closure walk cannot see it; the answer comes from the invariant (closed, atomically, with the rest of the epoch). `acta_protocol_complete` and `acta_protocol_cancel` answer the same way: 0, no entry — the promise is done, the atom is the epoch, nothing remains to close.

3. **Already-folded handles are skipped, structurally.** A handle whose open entry is inside the epoch (folded by a previous compaction under this rule) is skipped at the guard's top — its lifecycle is atomic inside the epoch, there is nothing left to guard, and the closure scan must not index before the live window (the first draft of this ADR's guard forgot that and would have scanned out of bounds on the SECOND compaction; the invariant note in the code is the scar).

4. **Version v0.14.1** (a guard refinement: no new API, the compaction accept set grows). The battery grows from 90 to **95 laws** (L2.38–L2.41b: the whole-fold positive with the closed answers, the split refusal, the atomicity at the undo floor, the still-open refusal kept, and the same-promise-folds-once-closed positive). The mutation baseline grows from 7 to **8** and gains its first non-core.c target (M8 on protocol.c: the split-refusal dropped — killed by L2.39; the script's mutants are now name|file|script triples).

## Essence Check

### Q1. Which essence axis does this decision affect?

The state axis at the memory boundary: folds may now cross a promise, provided they take it whole. The audit axis is unchanged — the archive holds both entries either way; restore (ADR-0103) rebuilds the promise's lifecycle from it exactly as before.

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: one rule replaces a case analysis ("lifecycles are atomic — open AND closure, or neither"); the is_open answer for a folded promise needs no scan because the guard already proved it; long-running promise-heavy sessions stop growing unboundedly.

### Q3. Is there a gap between the claim and the implementation?

The claim "a promise folds whole" is pinned in both directions (L2.38 the positive, L2.39 the split refusal), the folded answers are pinned (L2.38's is-open/complete/cancel assertions), and the undo-floor atomicity is pinned (L2.40). The residual gap is honesty itself: undo cannot re-open a promise whose lifecycle is inside the epoch — that is the epoch's existing contract, now stated for promises too.

### Q4. What is the cost, and who can verify it?

The guard's closure scan is O(live window) per folding promise — the same order the machine guard already pays. Anyone verifies with `make test_acta` (95 laws) and `scripts/mutation_baseline.sh` (8/8).

### Q5. What are the counterexamples?

A caller who wants to undo into a promise's mid-life after folding it: cannot — the epoch is atomic by contract (ADR-0100's registered cost, extended from entries to promises). A caller who wants the split fold anyway: refused, loudly, because the split state has no honest is-open answer — the refusal IS the design.

## Verification

- `make test_acta` — 95/95 laws, including L2.38 (whole fold + the three closed answers), L2.39 (split refusal), L2.40 (folds whole at floor 6; undo stops at the epoch without resurrecting), L2.41/L2.41b (the still-open refusal kept; the same promise folds once closed).
- `make fuzz_acta` — 3,000+ iterations post-change (the twins' compaction success set grows identically on both sides).
- ASan+UBSan on the battery: clean.
- `scripts/mutation_baseline.sh` — 8/8 killed (M8 new, the first protocol.c target; the script restructured for per-mutant files).
- `make check-examples` — both tours still golden; all gates (build-sync, doc-freshness, essence, deprecation, compression, links, lifecycle, sections) green.

## Consequences

### Positive

Promise-heavy long sessions compact fully; the protocol guard now reasons about closures instead of refusing to; the baseline covers protocol.c; the "atom of the fold" vocabulary generalizes (machines may earn the same rule in a later leg if their state machines grow terminal markers).

### Negative

A session that completes a promise and then wants to undo back into its mid-life must do so BEFORE folding it — the trade is the same one every epoch boundary already makes, but it is new at the promise grain.

### Neutral but real

The guard's closure scan runs per compaction attempt per folding promise (bounded by the live window); the is_open/complete/cancel epoch rules add one comparison each.

## Known issues

- **Issue**: undo cannot re-open a promise whose lifecycle folded. **Why accepted**: the epoch is one atomic record (ADR-0100's contract); a promise folding whole means exactly that its mid-life is inside that record. **Tracking**: none — this IS the contract. **Mitigation**: fold after the promise stops mattering, or not at all (compaction is the caller's call).
- **Issue**: the closure scan assumes the closure entry, when visible, is in the LIVE window (it indexes `a->entries[s - 1 - base]`). **Why accepted**: the guard maintains that invariant (an open entry above the base implies its closure above the base — nothing folds below the base without this guard's blessing), and the skip rule for already-folded handles keeps the index in range; the first draft's missing skip was caught in design review before any run. **Tracking**: none. **Mitigation**: the skip is the first clause of the loop, with the invariant stated in place.

## Alternatives Considered

### Fold any closed promise (closure live or folded)

What: allow the open entry to fold whenever the promise is closed, wherever the closure is. Why rejected: the split state (open folded, closure live) is exactly the state whose is-open answer breaks under undo — the closure walk would say closed while the visible prefix says open. The split state has no honest answer; refusing it is cheaper than patching every reader.

### Cache the closure seq on the handle

What: store `closure_seq` when the promise closes; is_open reads the cache. Why rejected: a cache is state, and the whole point of L7 is that the handle holds NO state — openness is a fold of the visible prefix (undo re-opens promises for free BECAUSE nothing is cached). The epoch rule answers from an invariant, not a cache; the difference is that invariants survive undo.

### Drop the guard entirely (protocols are just entries)

What: let compaction fold across promises freely; the archive has everything. Why rejected: the live handle's semantics (is_open, complete, cancel) must answer from the ledger; a promise whose open entry is inside the epoch and whose closure is gone answers from neither. The guard is what makes "the ledger is the truth" survive the fold.

## Refutation Criteria

This decision is wrong if: (a) a folded promise ever answers OPEN (evidence: any battery law or campaign iteration where is_open is true for a handle with `open_seq <= floor` — then the invariant is not invariant and this ADR is its failed first draft); (b) the split refusal blocks a real workload (evidence: a caller who must fold a promise-heavy prefix but cannot because one closure sits at the head — then the window discipline needs a boundary exception with its own verification); or (c) the guard's scan misindexes under repeated compactions (evidence: any sanitizer finding in acta__protocols_foldable — then the skip rule is incomplete).

## Regression Clause

If a successor reopens this decision, the atomicity law survives for every fold path they still govern: a promise's lifecycle enters the epoch whole or not at all, and the live faces (is_open, complete, cancel) answer folded promises from the guard's invariant, never from a cache. A successor may add promise-adoption for restored sessions (ADR-0103's registered gap), terminal-marked machine folding, or window-boundary exceptions; they may not create a split-fold state or cache closure state on the handle.

## Paradigm Check

### P1. What problem does the system solve?

Coupling through a shared record; the record must stay bounded without lying. This leg removes the last class of entries the fold refused on principle rather than on semantics.

### P2. What are the system's boundaries?

The kernel ends at the ledger and its fold; the archive holds whole promises; the live window holds whole promises; the boundary between them never cuts one.

### P3. What are the system's primary abstractions?

The eight laws, unchanged. The promise (L7) gains a fold-grain property, not a new law: it is the fold's atom.

### P4. What is persistent, what is transient?

The archive persists the promise's two entries; the handle is transient session state; the closed/open answer is derived — from the live window when the promise is live, from the guard's invariant when it is folded.

### P5. Who may change what? (the permission model)

Unchanged: everything mutates through `acta_commit`; the fold still requires the confirmed present; the guard still refuses what the ledger could not answer honestly afterward.

### P6. How does the system perceive itself?

By folding its ledger; a folded promise is one atomic part of that fold, and its state is the guard's proof, re-derivable from the archive by restore.

### P7. Through what channel does a human perceive change?

One typed presentation tree, unchanged. The difference is durability and boundedness, both invisible until they are the whole game.

## CAVEATS

- "Promises fold" is now TRUE when closed-and-whole and still FALSE for open or split promises — any doc claiming unconditional promise folding overreads this leg.
- The undo-floor trade is now promise-grained: a folded promise cannot be re-opened by undo, by design. This is the epoch's contract, restated; it was true of every folded entry since ADR-0100 and is now visibly true of promises.
- The guard's invariant (open above base ⇒ closure above base) is maintained by the guard itself; a future kernel change that folds protocol entries by another path must take this ADR's rule with it.

## HISTORY

- 2026-12-28: Proposed and landed in one batch (the closure-aware guard; v0.14.1). The first draft's guard forgot the already-folded-handle skip and would have indexed before the live window on the second compaction — caught in design review before any run, recorded here because the invariant note in the code is the scar. The mutation baseline grew its first non-core.c target (M8) and was restructured for per-mutant files (name|file|script triples).

## References

- Code: [src/acta/protocol.c](https://github.com/oldaying/Planex/blob/76db42f/src/acta/protocol.c) (the closure-aware guard + the three epoch rules); [include/planex/acta.h](https://github.com/oldaying/Planex/blob/76db42f/include/planex/acta.h) (the compaction precondition's protocol clause, the is_open/complete contract notes); [tests/test_acta.c](https://github.com/oldaying/Planex/blob/76db42f/tests/test_acta.c) (L2.38–L2.41b); [scripts/mutation_baseline.sh](../../../scripts/mutation_baseline.sh) (M8, the multi-file restructure)
- The stance it refines: ADR-0100 Decision 5 (the conservative guard and its registered reasoning); the limitations ledger's A5 row (closed by this leg)
- The law it serves: ADR-0097 (L7 — the commitment protocol); the route doc's L7 table (closure by justification pointer)
- The atomicity precedent: ADR-0100 ("the folded past is one atomic record"); Winograd & Flores, *Understanding Computers and Cognition*, Addison-Wesley, 1986, Ch. 5 (the conversation for action's two terminal moves — why the promise is the atom)
