<!--
freshness: { owner: "oldaying", reviewed: "2026-12-28" }
-->

# ADR-0109: The handle vocabulary — the campaign learns to keep promises

## Status

Proposed (2026-12-28)

## Context

ADR-0101's Known Issues registered the campaign's deferred half honestly: "the protocol-handle vocabulary deferred." The campaign committed raw `protocol.open` KINDS (the kernel treats kinds as opaque text — the gate's discipline got exercised), and ADR-0105 added random ADOPTION (a lens over history), but the HANDLE machinery itself — `acta_protocol_open` through a live registration, `complete`/`cancel` through the handle's just-pointer, `is_open` as a fold the handle merely reads — was never drawn. The consequence was a real blind spot in conjunction coverage: the compaction guard's protocol arm (`acta__protocols_foldable`) was only ever tested against sessions with NO registered handles (the battery pins it in isolation; the campaign's random compactions never had a live promise to refuse for). "Compact between frames, dispatch after truncation" was covered; **"compact against an open promise" — the guard's most litigated case (ADR-0100's refusal, ADR-0104's whole-lifecycle rewrite) — was not.**

The lineage is Hoare's Communicating Sequential Processes (Prentice Hall, 1985): the twin oracle's accept/reject agreement IS bisimulation — two processes are observationally equivalent when they match on every transition, refusals included, and the campaign's I9 makes the handle lenses a case study of exactly that (a lens that stored anything could drift; a lens that only folds cannot). The vocabulary question itself is ADR-0090's dual-driver discipline (the differential-testing stance: the twin is a reference implementation of itself, and disagreement is the finding). A vocabulary extension is not more code, it is more STATES — each new op multiplies the interleaving space the twins must survive byte-identically.

## Decision

1. **The vocabulary gains two ops** (14/15 of 16): a promise opened through a LIVE HANDLE (a name drawn from a fixed set, stored in a per-twin pool of four slots), and a closure — `complete` or `cancel`, drawn — through a random pool lens, followed always by the `is_open` probe. Every touch twin-agrees on accept AND reject: the return seqs (a refusal is 0 on both) and the openness answer after.

2. **The pool keeps its dead** (the deliberate state-maximizing choice): completed and folded handles stay in their slots for the rest of the session. The states the deferred vocabulary owed are precisely the ones a cleanup would delete: a closure through an already-CLOSED lens (the second complete must refuse, identically), a touch on a FOLDED promise (the epoch rules answer closed, identically), `is_open` after an undo that re-opens the promise (the fold semantics, twin-checked). An empty slot draws a no-op — the campaign does not force progress (ADR-0101's stance, kept).

3. **The compaction conjunction arrives for free**: op 7's random compactions now sometimes meet registered open promises (the guard refuses; `fx == fy` already covers refusal agreement) and whole-lifecycle windows (the fold advances past open+closure pairs; the handle answers closed through the epoch rule). No new invariant needed — I5 (the twin dumps) already pins that the entries the handle ops write agree byte-for-byte.

4. **Invariant I9 (the handle lens)**: every protocol op through a live handle agrees across the twins on accept and reject — the handle is a lens, not a store, so two identical scripts cannot make two lenses disagree. This is ADR-0105's L7.15/L7.16 (the twin-lens laws) promoted from battery isolation to campaign conjunction.

5. **Version v0.17.1** (a patch — no API change, the campaign's own surface grows; ADR-0101's v0.13.1 is the precedent). The battery count is unchanged (129 laws — the campaign is a nightly trend gate, not a per-push assertion); the nightly's `make fuzz_acta` budget is unchanged (20k iterations; the two ops join the draw at 2/16).

## Essence Check

### Q1. Which essence axis does this decision affect?

The audit axis's testing half: the campaign's coverage now includes the kernel's most stateful conversation machinery, and the guard that protects it is under conjunction coverage for the first time (a fold against a live promise, not just the battery's hand-built windows).

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: "the protocol-handle vocabulary deferred" (a caveat every reader of ADR-0101 had to carry) retires; the campaign's claim ("conjunction coverage of the kernel's input surface") becomes true without an asterisk — the input surface included handles all along.

### Q3. Is there a gap between the claim and the implementation?

The claim "handles are lenses" is now pinned under arbitrary interleavings: I9 checks accept/reject agreement on every touch, I5 checks the dumps (the entries the handle ops write), and the guard's refusals ride op 7's existing `fx == fy`. What is NOT claimed: guided fuzzing (the campaign remains a random walk — see Known issues).

### Q4. What is the cost, and who can verify it?

Two ops and a pool of eight pointers; the nightly budget is unchanged (the new ops displace draws from the existing sixteen-way split, they do not add wall time). Anyone verifies with `make fuzz_acta` (standalone, bounded) or the nightly (ASan+UBSan, 20k).

### Q5. What are the counterexamples?

A caller who wants the campaign to explore DEEP promise populations (hundreds of concurrent promises): refused — the pool is four slots by design (the interleaving space the twins must cover grows multiplicatively with the vocabulary; four slots already reach closed-lens refusals, folded-promise answers, and undo-re-opens); a population campaign would need a different budget and its own ADR.

## Verification

- `make fuzz_acta` — 20,000 iterations, all invariants held (the default seed).
- Multi-seed: seeds 7 / 12345 / 999999 / 31337 at 8k–12k iterations each — all held.
- ASan+UBSan build, 15,000 iterations (seed 555) — clean.
- `make test_acta` — 129/129 unchanged (the campaign is additive).
- All gates green; both build tracks; both tours golden.

## Consequences

### Positive

- The compaction guard's protocol arm is under campaign coverage (fold vs. live promise, the conjunction ADR-0104 rewrote the guard for).
- I9 promotes the lens discipline from battery isolation to conjunction coverage.
- ADR-0101's deferred-vocabulary caveat retires; the A7 row narrows to its true residual (guidance).

### Negative

- The vocabulary is 16 ops; every future op multiplies the interleaving space the nightly's fixed 20k budget must sample — the budget-vs-space trade is now explicit (a guided campaign is the registered answer if coverage ever stalls).

### Neutral but real

- The pool is per-harness (not per-iteration), so handle-heavy scripts cluster; the PRNG's interleaving spreads them across seeds.

## Known issues

- **Issue**: random-walk coverage, not guidance — the campaign still cannot TARGET states (e.g., "a promise closed exactly at the fold boundary"). **Why accepted**: guidance needs coverage feedback (libFuzzer's value profile or a custom distance), a different campaign architecture with its own calibration story; the random walk with the twins has held every invariant since v0.13.1. **Tracking**: ADR-0101's original scope note, kept honest here — this is the residual the A7 row now names.

## Alternatives Considered

### Grow the pool to dozens of slots

What: a large promise population per session. Why rejected: the twins' byte-identical-dump oracle runs every step; the interleaving space grows with the vocabulary, and a fixed nightly budget spread thinner over more states covers each one worse. Four slots reach every HANDLE STATE CLASS (open, closed-through-lens, folded, undo-re-opened); population size is a different question (the guard's scaling), which the battery can pin deterministically if it ever matters.

### Drive the guard directly (a compaction-after-open op)

What: an op that opens a handle then immediately compacts, forcing the refusal conjunction. Why rejected: the conjunction ALREADY arises (op 7 follows op 14 in random order); forcing it would bias the walk toward a state the battery already pins in isolation. The campaign's value is the UNPLANNED conjunction, not the planned one.

## Refutation Criteria

This decision is wrong if: (1) any multi-seed or nightly run finds a twin disagreement in the handle ops (I9 violated — the lens leaks state); (2) the nightly budget no longer reaches the handle states (coverage stalls — measure, then move to a guided campaign); (3) the pool's dead handles cause unbounded growth (they cannot — four slots, session lifetime, freed by acta_close).

## Regression Clause

If this leg is reverted, the vocabulary returns to 14 ops, I9 retires with it, and the A7 row re-widens to "the protocol-handle vocabulary deferred." Nothing in the kernel changes (the campaign is a test surface).

## Paradigm Check

### P1. What problem does the system solve?

The coupling through confirmed history — whose campaign now exercises the machinery that makes and keeps PROMISES, the conversation's machine half, under the same twin oracle as everything else.

### P2. What are the system's boundaries?

The campaign covers the kernel's input surface; it does not cover an app's use of it (the app's scripts are the app's tests). Four slots, sixteen ops, one budget — the boundary is the walk.

### P3. What are the system's primary abstractions?

The twin oracle, the op vocabulary — plus the POOL: state that exists to be kept dead (the campaign's memory of its own closed conversations).

### P4. What is persistent, what is transient?

The pool is transient per harness run (freed with the sessions); the invariants it checks (I9) are the persistent claim.

### P5. Who may change what? (the permission model)

The vocabulary changes only by ADR (this one); the ops themselves are deterministic functions of the seed — no run-to-run drift.

### P6. How does the system perceive itself?

The campaign now perceives the conversation machinery: it makes promises, keeps them, breaks them, folds them, and checks that its twin did all four identically.

### P7. Through what channel does a human perceive change?

The nightly log's invariant line (now including I9) — one line, all held, or a named failure with a seed.

## CAVEATS

- The campaign remains a random walk; coverage is probabilistic, not guaranteed. A missed state is a sampling question, not a kernel defect.
- The pool is four slots; handle-population scaling is out of scope (see Alternatives).

## HISTORY

- 2026-12-28: the first draft's PAY array lost its escaped quotes through a shell-heredoc string-mangling (the C file parsed `"{"ok":1}"`); caught by the compiler, fixed in place. Recorded because the campaign's own history (I8 at iteration 0, ADR-0103) set the precedent: the harness's birth defects are part of its story.

## References

- ADR-0101 (the campaign — the deferred vocabulary this leg closes)
- ADR-0104 (the closure-aware guard — the conjunction now under campaign coverage)
- ADR-0105 (the adopt leg — the lens discipline I9 promotes to conjunction)
- The limitations ledger's A7 row (the residual this leg narrows)
