<!--
freshness: { owner: "oldaying", reviewed: "2026-12-28" }
-->

# ADR-0100: The compaction leg — the ledger learns to fold without lying

## Status

Proposed (2026-12-28)

## Context

ADR-0097 registered the gap in its Known Issues: "no compaction; the ledger grows one entry per frame … compaction is memory management within L2, designed against the band's ADR-0051 precedent in a later leg." One `present.frame` entry per frame means a long session's ledger is unbounded — the registered cost of v1's audit-first design, paid per day.

The precedent is real and tested. The band kernel shipped `px_tape_compact` (the archived `src/act/tape_kernel.c` §4b, at tag `legacy-band-kernel-2026-12-28`): keep the newest window, fold the prefix into ONE snapshot entry, renumber the retained entries, remap cross-segment justification pointers to the snapshot. Its battery pinned the shape. Two of its choices, however, are things Acta's laws exist to forbid:

1. **Renumbering.** The band rewrote every retained entry's seq (`orig - cut + 1`). Acta's L1 says an entry's identity IS its logical instant; compaction that renumbers forges identities — and orphans every `acta_seq` the app holds (commands return them, justifications cite them, `acta_why` walks them).
2. **The dangling cut-pointer.** The band's snapshot carried `just = (cut,)` — a justification pointing into the folded past, at an entry that no longer exists. Acta's justification discipline is backward-only pointers to *visible* history; a pointer into the fold is a pointer to nowhere.

The band also had one thing Acta lacks: its machines held their own state, so folding the band could not silently reset them. Acta's machine states and protocol openness ARE folds of the ledger — compaction that folds the wrong prefix changes live behavior invisibly. That hazard is new, and this ADR's guard against it is new.

The design question: **what does "memory management within L2" mean when state ≡ fold is the law?** The answer has four parts, and each part is a decision below: seqs never renumber (the coordinate system survives), the epoch is one atomic record (the folded past participates in every fold exactly once), the caller's checkpoint rides the marker (the band's snapshot lesson — without it, folding silently changes what a state-fold computes), and the audit text is handed to the caller (the kernel never silently destroys the record it exists to keep).

The lineage this design belongs to is older than the band kernel: O'Neil, Cheng, Gawlick & O'Neil's Log-Structured Merge-Tree ("The Log-Structured Merge-Tree (LSM-Tree)", Acta Informatica 33(1):351–385, 1996) is the database community's answer to exactly this problem — an append-only log whose memory must stay bounded while its history stays recoverable. The LSM answer is compaction as custody transfer: old segments merge into colder tiers and leave the hot window, and correctness lives in the handoff discipline (tombstones, sequence numbers, checksums), never in pretending the old data is still hot. Acta's archive handoff is the same move one level up the abstraction ladder: the caller is the cold tier, the seq coordinate system is the sequence number that never renumbers, the epoch's FNV is the checksum, and the checkpoint is the tombstone-free state summary the fold restores from. What Acta adds over both the band and the LSM is the guard: neither had machinery whose live state was a fold of the very log being compacted.

## Decision

1. **`acta_compact(a, keep, checkpoint_json, archive_out)`** folds the confirmed prefix `[1..head-keep]` into the epoch — ONE marker record, kind `acta.compact`, seq = the fold floor — keeping the newest `keep` entries live. Physical storage shrinks (the folded records' strings are freed; the array re-bases); the seq coordinate system does not move. Returns the new floor; 0 when the window is not full (idempotent); -1 on precondition violation (nothing folded).
2. **Seqs are never renumbered.** Live records keep their identities; `acta_at(s)` for a folded `s` returns the epoch — every act inside the fold answers as one atomic record, never a forged identity. Justifications that cite the folded past resolve to the epoch; `acta_why` chains end there (the epoch carries no justification — honest termination, not the band's dangling pointer).
3. **The caller's checkpoint rides the marker.** `checkpoint_json` (arbitrary JSON, or NULL) is embedded verbatim in the epoch's payload `{"folded":N,"segments":K,"fnv":"...","checkpoint":...}`. The app's fold pattern is: *on the epoch, restore from its checkpoint; on other entries, fold as before.* Without this, compaction would silently change what a state-fold computes — the band's snapshot lesson (ADR-0051's §4b), kept.
4. **The audit handoff is explicit.** The kernel never silently destroys audit data: when `archive_out` is non-NULL it receives the newly folded segment's canonical dump (the same line format `acta_dump` prints, true seqs, stitchable in order across repeated compactions; caller frees). A caller that passes NULL explicitly declines the archive; the segment's FNV-1a rides the marker's payload either way — the handoff is verifiable against the text, the same hash family the kernel's signatures use.
5. **Live machinery is guarded, structurally.** A fold is refused (-1, nothing folded) when any registered interactor's last transition entry lies inside the window (folding it would silently reset the machine to its initial state — the hazard the band never had) or any protocol handle's open entry lies inside the window (v1's conservative stance: protocols are session-scoped; a closed protocol whose open entry folded is still refused — the refusal is cheap, the reasoning about folded closures is not). Folding *below* a live machine's last transition is fine and pinned by law.
6. **The fold is the undo floor.** `acta_undo` stops at the epoch (`acta_floor()` reports it; `acta_can_undo` respects it): the folded past is one atomic record, and the caller who needs it back reads the archive they were handed. Compaction trades undo depth for memory, and the trade is visible in the API, not hidden in a heuristic.
7. **Compaction requires the confirmed present** (`cursor == head`): an undone tail is the caller's live decision, not the kernel's to fold (the band's precondition, kept). Repeated compaction merges into the same single marker; the payload counts the segments.
8. **Version v0.13.0** (architecture line: still v9 — L2's contract is kept, not changed; the route doc's L2 section gains the compaction note). The battery grows from 64 to **75 laws** (L2.13–L2.22: floor, no-renumbering + checkpoint, the-epoch-is-one-record, the byte-identical archive handoff, cross-boundary why-chains, the undo floor, state ≡ fold with the epoch as one record, the confirmed-present precondition, the machine guard and its below-the-transition positive, the protocol guard in isolation). The mutation baseline grows from 5 to **6** (M6: the confirmed-present guard neutered, killed by L2.20).

## Essence Check

### Q1. Which essence axis does this decision affect?

The state axis — not by moving state (state ≡ fold is untouched as the *definition*) but by bounding what the fold must traverse: one epoch record instead of an unbounded prefix. The audit axis is affected too: audit depth becomes a caller-owned quantity (the archive) rather than a kernel-guaranteed one (the entries).

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions:** "long sessions grow unboundedly" retires; one mental model covers the whole story (the epoch IS a checkpoint — the same word, the same payload, for the app's state and the kernel's fold); the refusal rules are three sentences; the archive is the same format the dump prints.

**Increases:** one more concept (the epoch) and one more precondition set; the app must decide *when* to compact and *what* the checkpoint says — the kernel refuses to guess; consumers of `acta_at` must expect `acta.compact` where an arbitrary folded kind used to be.

**Net assessment:** compresses — the alternative to compaction is not "no concept," it is "unbounded memory," which is a concept with a worse failure mode.

### Q3. Is there a gap between the claim and the implementation?

Claim: the ledger folds without lying (no renumbering, no dangling pointers, no silent audit loss, no live machinery orphaned) and state ≡ fold still holds. Implementation: eleven battery laws pin every clause (L2.13–L2.22, including the byte-identical archive handoff and the guard's refusal-then-permission pair); M6 pins the confirmed-present guard; the `floor <= old_base` empty-segment no-op is kernel code (a repeated compaction with an unchanged window rewrites nothing — found by the law block's own first draft, which the size_t underflow of the naive form would have corrupted). Residual: the epoch's checkpoint is caller-supplied — the kernel certifies the fnv of the *audit text*, not the correctness of the *checkpoint*; that is the app's side of the contract, by design.

### Q4. What is the cost, and who can verify it?

- **Cost:** undo below the floor is gone (the registered trade); `acta_at` on a folded seq returns the epoch, not the original act (the app reads its archive for that); ~200 lines of new kernel code in core.c; the machine/protocol guards make `acta_compact` O(interactors + protocols) in the scan.
- **Who can verify:** anyone running `make test_acta` (75/75) or `bash scripts/mutation_baseline.sh` (6/6); the archive handoff is verifiable by hand — compact with an archive, diff it against the pre-compaction dump's prefix.

### Q5. What are the counterexamples?

- An app that needs unbounded undo: it must not compact, or must re-apply its archive — the counterexample stands and is the registered cost.
- An app whose state-fold cannot be checkpointed (state too entangled with per-entry semantics): compaction degrades its fold to "epoch + live" — the checkpoint field exists precisely for this app to fill; if it cannot, that is evidence its state was never a fold of the ledger in the first place.
- Real-time compaction pressure at 240 fps: the guards scan on every call; the app chooses the cadence (the kernel schedules nothing — same passivity as everywhere else).

**Scope statement:** this decision covers the ledger's memory management. It does not cover on-disk persistence (the archive is text in the caller's hands; a session-restore format is a future leg), nor cross-session compaction, nor the epoch's visualization (the pixel channel renders the frame, not the ledger).

## Verification

- [x] `make test_acta` → 75/75, ALL LAWS VERIFIED (L2.13–L2.22 are this ADR's eleven).
- [x] `bash scripts/mutation_baseline.sh` → 6/6 (M6: the confirmed-present guard neutered, killed by L2.20).
- [x] ASan + LeakSanitizer clean over the battery and both tours (the compaction block's first draft found a real size_t-underflow corruption — the naive `floor < old_base` fold — fixed as the empty-segment no-op before this box was checked).
- [x] The archive handoff verified byte-identical to the pre-compaction dump's folded prefix (L2.16).
- [x] The guards verified both ways: refusal when the machinery is inside the window (L2.21/L2.22), permission when it is above it (L2.21b, segments merging into one epoch).

## Consequences

### Positive

Long sessions stop growing without bound while keeping the whole audit trail in existence (the caller's archive) and verifiable (the marker's fnv); the seq coordinate system is stable for the session's life — app-held references never go stale; the checkpoint pattern gives apps one honest answer to "what was the state at the fold."

### Negative

Undo below the floor is gone (the registered trade, visible in the API); `acta_at` on folded seqs answers the epoch — a consumer that wants per-act history after compaction must read the archive; the machine/protocol refusal rules make some legal-looking folds fail (conservative by design, and the refusal is total: nothing folds).

### Neutral but real

The battery count and the mutation count both moved (75, 6) — snapshots, not claims; the epoch's payload format (`folded/segments/fnv/checkpoint`) is now load-bearing for archives — a future format change owes a version field and a migration note.

## Known issues

- **Issue**: the checkpoint is caller-supplied; the kernel cannot validate it. **Why accepted**: the kernel does not know app state — that is the architecture's whole point; the fnv certifies the audit text, the checkpoint certifies itself only by the app's own discipline. **Tracking**: none needed; the contract is documented at the API. **Mitigation**: apps that checkpoint deterministically (a fold of their own) can re-derive and compare.
- **Issue**: the protocol guard is conservative (refuses even closed protocols whose open entry would fold). **Why accepted**: reasoning about a folded open entry's closure semantics is exactly the class of subtlety v1 should not ship; the refusal is cheap and total. **Tracking**: a future ADR may relax it with a closure-aware guard. **Mitigation**: close and drop protocols before compacting (session-scoped by design).
- **Issue**: no persistence format for the archive (the caller gets text; re-loading a session from an archive is not in the kernel). **Tracking**: the session-restore leg. **Mitigation**: the text is the dump format — stitchable, diffable, greppable.

## Alternatives Considered

### Port the band's compaction verbatim (renumber + dangling cut-pointer)

What: `px_tape_compact`'s shape, adapted to acta_seq. Why rejected: renumbering forges identities (L1) and orphans app-held seqs; the cut-pointer is a justification into nonexistence. The band's battery pinned its own shape; Acta's laws pin a different one — this ADR is the deliberate divergence, with the band cited as the precedent it is.

### Snapshots instead of folds (state checkpointing only)

What: periodically write the app's state to a side channel; keep every entry. Why rejected: it solves nothing the ledger cares about (memory still unbounded — the entries ARE the memory), and a side-channel snapshot is a second truth source — the exact defect the 2025 redesign removed.

### Copy-on-compaction (keep the folded entries in a cold arena, invisible but present)

What: move folded entries to a separate allocation the accessors ignore; "compaction" becomes memory-tiering. Why rejected: the entries would still exist (no memory saved, only hidden), and the invisibility would be a lie the dump and the fold both have to maintain — complexity in service of nothing.

### Auto-compaction at a size threshold

What: the kernel compacts itself when the ledger crosses N entries. Why rejected: the kernel is passive by contract (L2: the caller owns the cadence; L5's frame cadence is the app's loop); auto-compaction would fold at a moment the app cannot predict, with a checkpoint the app cannot have written yet. The decision of *when* is the app's; the mechanism is the kernel's.

## Refutation Criteria

This decision is wrong if: (a) a law must be weakened to accommodate compaction (a fold that requires lying about seqs, justification reachability, or fold semantics refutes the design, not the implementation); (b) the guards prove too strict to use in practice (evidence: real sessions that cannot compact at all because live machinery never leaves the window — then the refusal rules throttle the feature to death and a closure-aware protocol guard becomes mandatory, not optional); or (c) the archive handoff drifts from the dump format (evidence: a caller's stitched archive that is not a valid dump of the folded prefix — then the "same format" claim is false and the archive owes its own format contract).

## Regression Clause

If a successor reopens this decision, four invariants survive for every compaction mechanism they still govern: seqs are never renumbered; the folded prefix answers as one record (never zero, never many); audit text is handed to the caller or explicitly declined (never silently destroyed); live machinery is never orphaned (a fold that would reset a machine or a protocol is refused or made safe by a mechanism that is itself law-pinned). A successor may change the marker's payload, the guard's precision, and the archive's format — each with its own ADR; it may not remove the four invariants without naming the measured cost and citing the failed law.

## Paradigm Check

### P1. What problem does the system solve?

Coupling through a shared, attested record — over time. Compaction is the record learning to grow old without growing unbounded: the attestation is preserved (the archive + fnv), the shared part (the live window) stays hot.

### P2. What are the system's boundaries?

The ledger ends at the fold floor for undo and per-act queries; the archive is outside the kernel, in the caller's hands. Persistence (archive → new session) is outside.

### P3. What are the system's primary abstractions?

The eight laws, unchanged. The epoch is not a ninth abstraction — it is L2's memory management wearing the entry's own shape (kind, payload, seq), which is why every existing consumer (fold, dump, why) handles it without a special case beyond the floor rules.

### P4. What is persistent, what is transient?

The live window persists in the kernel; the folded prefix persists in the caller's archive (its existence and integrity are kernel-attested, its content is caller-owned); the physical array is an implementation detail the seq coordinate system deliberately survives.

### P5. Who may change what? (the permission model)

Unchanged in form: everything mutates through `acta_commit`. Compaction is not a mutation of history — it is a custody transfer (entries → archive text) plus a re-base of physical storage, gated on the caller's own confirmed present and the live machinery's safety.

### P6. How does the system perceive itself?

By folding its ledger — now one epoch record plus the live window; the marker's payload IS the ledger's self-description of what it folded (count, segments, fnv, checkpoint).

### P7. Through what channel does a human perceive change?

The dump: one `acta.compact` line where N lines were. The undo stack: shallower by exactly the folded count, reported by `acta_floor`.

## CAVEATS

- "The ledger compacts" is a claim about live-session memory, not about durability: nothing in this ADR persists anything anywhere; the archive is the caller's responsibility from the moment of the handoff.
- The epoch's checkpoint field is load-bearing for app-state correctness after compaction, and the kernel does not validate it — an app that writes a wrong checkpoint has a wrong state with a perfect audit trail of its wrongness. That is the honest failure mode, not an accident.
- The guards scan on every call; a session with thousands of interactors pays a proportional scan per compaction attempt. The battery pins correctness, not the scan's cost — a measured need owes an index, not a guess.

## HISTORY

- 2026-12-28: Proposed and landed in one batch (the band-tail compaction's Acta successor, as ADR-0097 registered; the battery at 75 laws, the mutation baseline at 6, the version at v0.13.0). The law block's own first draft found the empty-segment underflow in the naive fold — fixed as the `floor <= old_base` no-op before landing, the same find-fix-pin discipline the battery exists to force.

## References

- Code: [src/acta/core.c](https://github.com/oldaying/Planex/blob/76db42f/src/acta/core.c) (acta_compact, acta_floor, the offset-aware accessors); [src/acta/present.c](https://github.com/oldaying/Planex/blob/76db42f/src/acta/present.c) + [src/acta/protocol.c](https://github.com/oldaying/Planex/blob/76db42f/src/acta/protocol.c) (the foldable guards); [include/planex/acta.h](https://github.com/oldaying/Planex/blob/76db42f/include/planex/acta.h) (the compaction section); [tests/test_acta.c](https://github.com/oldaying/Planex/blob/76db42f/tests/test_acta.c) (L2.13–L2.22); [scripts/mutation_baseline.sh](../../../scripts/mutation_baseline.sh) (M6)
- The precedent: the archived `px_tape_compact` (tag `legacy-band-kernel-2026-12-28`, `src/act/tape_kernel.c` §4b) and ADR-0051 (the tape paradigm's derivation direction — the compaction's research lineage)
- The registration this leg closes: ADR-0097 (its Verification section's compaction leg; its Known Issues' "no compaction" entry)
- The laws kept: ADR-0097's L1/L2 (identity ≡ instant; state ≡ fold) — the two laws the band's renumbering shape would have broken
