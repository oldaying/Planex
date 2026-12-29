<!--
freshness: { owner: "oldaying", reviewed: "2026-12-28" }
-->

# ADR-0105: The adopt leg — a restored promise gets its handle back

## Status

Proposed (2026-12-28)

## Context

ADR-0103 closed the archive→session direction and registered its residual honestly: "protocol handles are not re-attachable to restored history; resume by opening new promises." The gap is real for exactly one class of caller — the session that ends MID-CONVERSATION. A promise was open when the process died (a save in flight, a request awaiting its machine half); restore rebuilds the fold perfectly (the open entry, the closure pointers, the undo semantics), but no live `acta_protocol*` points at it, and the only path was to open a NEW promise and let the old one hang open in history forever — unauditable as "still pending" by any live query, and a growing population of zombie promises in any long-lived checkpointed app.

The design question: **what does it mean to attach a handle to history?** The cheap answer — rebuild a handle with cached state — is the defect L7 exists to prevent (the handle holds NO state; openness is a fold, which is why undo re-opens promises for free). The answer this ADR lands has one move, the same move restore made: the handle is a LENS, not a store. Adoption validates that the entry is what it claims to be, registers the lens, and every answer afterward comes from the same folds a fresh handle's answers come from.

## Decision

1. **`acta_protocol *acta_protocol_adopt(acta *a, acta_seq open_seq)`** wraps a `protocol.open` entry that is already history in a live handle — the restored session's continuation path. Restore rebuilds the FOLD; adopt re-attaches the CONVERSATION. Validations (each a NULL refusal): the session non-NULL; the seq visible (`1 <= open_seq <= cursor`); the entry's kind is `protocol.open`; the payload carries a `"name"` (the kernel's writers always write it — the same scanner restore uses for the meta reconstruction, now shared as `acta__payload_value`, reads it back; a hand-committed open without a name cannot close honestly, because the closure payload names its promise).

2. **The epoch rule comes for free.** A promise whose lifecycle folded (ADR-0104) refuses adoption without a special case: `acta_at` answers the epoch (kind `acta.compact`), so the kind check IS the epoch rule — a folded lifecycle is atomic, there is no conversation left to attach. The same check refuses folded-but-closed and would-be-adopted entries under any future fold shape.

3. **The handle is a lens, not a store.** `is_open`, `complete`, `cancel`, and the compaction guard treat an adopted handle identically to a fresh one — because nothing about the handle differs except its provenance: `open_seq` points at history the caller did not create through this handle. Adopting the same entry twice yields two handles with the same answers; closing through one lens closes the promise for every lens (they look at one fold). Undo re-opens the adopted promise exactly as it re-opens a fresh one — adoption caches nothing.

4. **The guard sees adopted handles.** Registration is the same registry `acta_protocol_open` uses (the shared `register_protocol` helper): an adopted OPEN promise refuses compaction (ADR-0100's stance via ADR-0104's guard), and an adopted CLOSED promise folds whole. A restored session's promise population is therefore first-class for memory management, not a shadow the guard cannot see.

5. **Version v0.14.2.** The battery grows from 95 to **104 laws** (L7.8–L7.16: the re-attachment positive, the guard participation while open, the closure through the gate with the adopted just-pointer and the name, undo-re-opens, the whole fold once closed with the folded-complete refusal, the wrong-kind/invisible refusals, the folded refusal, the twin-lens pair). The mutation baseline grows from 8 to **9** (M9 on protocol.c: the adopt kind-check neutered, killed by L7.13 — without it, any history would be adoptable as a promise). The fuzz vocabulary grows op 13 (a random seq adopted on both twins; the twins must agree on accept AND reject, and their lenses must agree on is_open).

## Essence Check

### Q1. Which essence axis does this decision affect?

The audit axis's last mile: a restored conversation is not just readable (ADR-0103) but CONTINUABLE — the machine half of a Winograd & Flores conversation for action can answer for its past self. No state axis change: the handle stores nothing the fold does not already hold.

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: "resume by opening new promises" (a workaround with a zombie population) becomes "adopt what you had" (one call, no zombies); the handle/lens vocabulary generalizes — every handle is now understood as a lens over a fold, adoption just points one at older history.

### Q3. Is there a gap between the claim and the implementation?

The claim "the handle is a lens" is pinned by the twins (L7.15/L7.16: same answers, one closure closes all) and by undo (L7.11: re-opens an adopted promise — nothing was cached). The guard participation is pinned both ways (L7.9 refusal while open, L7.12 whole fold once closed).

### Q4. What is the cost, and who can verify it?

One validation walk per adopt (kind check + payload scan) and one registry slot; `acta__payload_value` shared from restore.c (the const-face scanner; find_value rebased on it — no duplicated grammar). Anyone verifies with `make test_acta` (104 laws) and `scripts/mutation_baseline.sh` (9/9).

### Q5. What are the counterexamples?

A caller who wants to adopt a promise in ANOTHER session's history: refused — the seq must be visible in THIS session (restore the archive first; the medium is the transfer, not shared memory). A caller who wants the handle to resurrect a folded promise: refused by the epoch rule — the fold is atomic by ADR-0104's contract, and the archive + restore is the resurrection path.

## Verification

- `make test_acta` — 104/104 laws (L7.8–L7.16 as listed in Decision 5).
- `make fuzz_acta` — 3,000+ iterations post-change with the adopt op in the vocabulary (twin agreement on accept/reject and is_open).
- `scripts/mutation_baseline.sh` — 9/9 killed (M9 new).
- clang-tidy (the curated set) on protocol.c/restore.c: clean.
- All gates green; both build tracks build; both tours golden.

## Consequences

### Positive

Mid-conversation sessions survive their process END TO END (restore + adopt + continue); the zombie-promise population cannot arise; the lens vocabulary clarifies what every handle was all along; the guard's registry is honest about adopted promises.

### Negative

None behavioral: the API is additive; no existing call changes meaning.

### Neutral but real

Adopted handles are registry entries the guard must walk (same cost as fresh ones); double adoption is permitted and documented (two lenses, one fold) rather than deduplicated — deduplication would require an identity the fold does not provide and the caller already holds (the seq).

## Known issues

- **Issue**: adoption is per-handle, not per-population — a session restoring N open promises makes N adopt calls (or folds the ledger to find them). **Why accepted**: the kernel does not know which promises the caller wants to continue; a bulk adopt-all would adopt conversations the app considers dead. **Tracking**: none. **Mitigation**: the caller folds for `protocol.open` entries without visible closures and adopts the ones it wants (the L7 battery block is the recipe).
- **Issue**: a hand-committed `protocol.open` whose payload lacks a `"name"` refuses adoption. **Why accepted**: the closure payload names its promise (`{"name":...}`); an anonymous promise cannot be closed honestly by the kernel's writers. **Tracking**: none. **Mitigation**: open promises through `acta_protocol_open` (the writer always names them).

## Alternatives Considered

### Rebuild-with-cache (a handle that stores open/closed)

What: adopt constructs a handle with the promise's current state cached at adoption time. Why rejected: a cache is state, and the handle holding state is the pre-redesign defect — undo would not re-open the cached promise (L7.11 exists to pin this), and the cache would drift from the fold the first time the cursor moved.

### Bulk adopt-all (restore returns the promise population)

What: `acta_restore` gains an out-param listing open promises; or an `acta_protocol_adopt_all`. Why rejected: the kernel would choose which conversations continue — a policy decision that belongs to the caller; and the population query is already a three-line fold. Adoption stays one promise per call, deliberately.

### Allow adopting from the archive directly (session-to-session)

What: adopt(a, other_session, open_seq). Why rejected: the medium is the transfer (ADR-0103's law); a direct cross-session pointer would make the ledger's "visible prefix" a lie (citing history the session never confirmed) and would duplicate restore's stitch-and-replay discipline with none of its verification.

## Refutation Criteria

This decision is wrong if: (a) an adopted handle ever disagrees with a fresh handle over the same fold (evidence: any battery law or twin iteration where the lenses diverge — then the handle is storing something and this ADR is its failed first draft); (b) adoption resurrects a folded lifecycle (evidence: a successful adopt of a seq at or below the floor — then the epoch rule leaks); or (c) the guard misclassifies an adopted promise (evidence: a compaction that splits an adopted lifecycle or folds an adopted open promise — then registration is not the same registry).

## Regression Clause

If a successor reopens this decision, the lens law survives for every attach path they still govern: a handle holds no state, every answer is a fold, adoption validates provenance (visible, the right kind, nameable) and refuses what the fold holds atomically. A successor may add population queries, adoption of machine interactors (the same shape, one day), or cross-process handles over a shared medium; they may not put state on the handle or bypass the epoch rule.

## Paradigm Check

### P1. What problem does the system solve?

Coupling through a shared record; the conversation is the coupling's machine half, and a conversation that dies with the process is a broken promise in the most literal sense. Adoption is how the record keeps its promises across death.

### P2. What are the system's boundaries?

The kernel ends at the ledger and its handles-as-lenses; the caller owns the decision of which conversations continue; between them: one validated seq.

### P3. What are the system's primary abstractions?

The eight laws, unchanged. Adoption is L7's provenance rule, not a ninth law: a handle may point at history it did not create, provided the history is what it claims.

### P4. What is persistent, what is transient?

The entries persist (in the ledger and, past a fold, the archive); the handle is transient and stateless; the answers are derived, always.

### P5. Who may change what? (the permission model)

Unchanged: closures still commit through the single gate; adoption mutates nothing at all — it reads history and registers a lens.

### P6. How does the system perceive itself?

By folding its ledger; adoption adds no perception, only another pair of eyes at an older depth.

### P7. Through what channel does a human perceive change?

One typed presentation tree, unchanged. The difference is that "save complete?" asked after a restart can be answered, and closed, for real.

## CAVEATS

- Adoption continues VISIBLE conversations only. A promise whose lifecycle folded is gone as a conversation (closed, atomically — ADR-0104); the archive + restore path rebuilds it if the caller needs it, and only then may it be adopted.
- "The handle is a lens" is now the documented contract for ALL handles (fresh ones included); a future handle that caches state violates this ADR even if adoption itself is untouched.
- The payload scanner reads the FIRST `"name":"` occurrence without nesting awareness — the same stated canonicalization as restore's meta reconstruction (ADR-0103's Known Issues carry it).

## HISTORY

- 2026-12-28: Proposed and landed in one batch (the adopt leg; v0.14.2). The battery block's first draft had a flow bug — the guard-refusal law ran after a redo that had re-closed the promise, asserting a refusal the guard (correctly, per ADR-0104) would not give; caught by re-reading the law against the fold before running, rewritten to a linear story (open → refuse → close → undo/reopen → fold whole). The lesson: a law about a guard must be checked against the guard's own ADR, not just against the expected output.

## References

- Code: [src/acta/protocol.c](https://github.com/oldaying/Planex/blob/76db42f/src/acta/protocol.c) (adopt + the shared register_protocol); [src/acta/restore.c](https://github.com/oldaying/Planex/blob/76db42f/src/acta/restore.c) (acta__payload_value, the shared scanner; find_value rebased on it); [include/planex/acta.h](https://github.com/oldaying/Planex/blob/76db42f/include/planex/acta.h) (the adopt contract); [tests/test_acta.c](https://github.com/oldaying/Planex/blob/76db42f/tests/test_acta.c) (L7.8–L7.16); [tests/fuzz_acta.c](https://github.com/oldaying/Planex/blob/76db42f/tests/fuzz_acta.c) (op 13); [scripts/mutation_baseline.sh](../../../scripts/mutation_baseline.sh) (M9)
- The gap it closes: ADR-0103's Known Issues ("protocol handles are not re-attachable"); the limitations ledger's A6 residual
- The laws it serves: ADR-0097 (L7 — the commitment protocol); ADR-0104 (the closure-aware guard — the epoch rule adoption inherits for free); ADR-0103 (restore — the fold adoption points into)
- The lineage: Winograd & Flores, *Understanding Computers and Cognition*, Addison-Wesley, 1986, Ch. 5 (the conversation for action — a conversation survives its participants' restart only if the record does, and only if someone can still speak for it)
