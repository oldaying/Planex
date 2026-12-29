<!--
freshness: { owner: "oldaying", reviewed: "2026-12-28" }
-->

# ADR-0103: The restore leg — the archive learns to come back

## Status

Proposed (2026-12-28)

## Context

ADR-0100 closed law 2's memory half: `acta_compact` folds the confirmed prefix into one epoch marker and hands the folded segment to the caller as ARCHIVE TEXT — canonical dump lines, stitchable in order. Its Known Issues registered the gap honestly: "the archive is text in the caller's hands; a session-restore format (archive → new session) is not in the kernel" (the limitations ledger's A6 row). Until something reads that text back, the medium has a write side and no read side: a UI kernel whose thesis is "the only medium is a shared, ordered record of confirmed acts" cannot survive its own process boundary.

The precedent, again, is the event-sourcing fold the route doc cites (Fowler, "Event Sourcing", 2005): the log's value is that REPLAY rebuilds state — the write-ahead record and the recovery walk are one format, not two. The band kernel never had this (its snapshot stack was state, not history); the LSM lineage ADR-0100 cited has it as the cold-tier contract (an SSTable that cannot be re-read is not a tier, it is a shredder).

The design question: **what does "restore" mean when the single gate is the law?** Three cheap answers exist and all three are rejected below: a bulk loader that forges entries outside the gate, a second serialization format "for persistence" (the drift defect L5 exists to prevent, one level down), and a snapshot restore (state without history — the exact defect the 2025 redesign removed). The answer this ADR lands has one move: restore IS replay through the gate, and the archive IS the dump.

## Decision

1. **`long acta_restore(acta *a, const char *archive_text)`** replays canonical dump lines into the session THROUGH THE SINGLE GATE — every restored entry is a real entry: appended by `acta__commit`, assigned the seq the archive claims, auditable, undoable, re-dumpable. There is no bulk back door, no identity forging, no second class of record. Returns the count restored (0 for empty text), -1 on refusal.

2. **The format is the dump's, byte for byte**: `seq|tick|actor|kind|just=[..]|payload-to-end-of-line` — the same lines `acta_dump` prints and `acta_compact` hands out. No second format exists for persistence; the persistence law is `dump . restore = identity`, battery-pinned (L2.24) and campaign-pinned (I8). The parser is positional and strict: a malformed line (bad actor token, broken just list, missing fields, a leading/trailing/doubled comma) refuses the whole call.

3. **Identity honesty and the one clock.** The parser refuses a first seq that is not `head+1` (a gap, a restart, a foreign history — the session's past is not negotiable), a tick that disagrees with its seq (L1: a forged instant is a second clock, the exact corruption the law exists to prevent), and a justification that cites the future (the gate would refuse it too; refusing at validation keeps the operation atomic).

4. **The typed header is REBUILT from the payload — the writers' inverse table.** The dump has no meta column; the kernel's own committers are self-describing: dispatch writes `{"machine","on","from","to"}` into its payload, the command writes `{"on"}`, the protocol writers write `{"name"}` where `meta.machine` carried the promise's name. Restore reconstructs the header from those fields (first occurrence, value to the closing quote — the inverse of the `snprintf` that wrote it), so machine-state folds land where the original's did: battery law L2.25 pins the fields, L2.26 pins the fold (a follow-on transition on the restored session starts from the restored state). The canonicalization is stated, not hidden: an app payload carrying these keys opts into the meta rule by construction.

5. **The gate gains the ledger's text invariants** (the leg's one behavioral change to existing API): `acta_commit` now refuses a kind containing `|` or a newline, the reserved kind `acta.compact`, and a payload containing a newline. The canonical dump IS the persistence format — an entry whose dump line could not be re-parsed, or would masquerade as the fold marker, is a silent hole in the medium; refusing at the gate is loud and total. The kernel's own writers never emit these (the serializer escapes `\n`; no committer uses `|` or the reserved kind), so no existing law, tour, or campaign op changes behavior — pinned by L2.36.

6. **The epoch is not an act.** A compacted DUMP is not a stitched ARCHIVE: restore refuses `acta.compact` lines (L2.34). The caller who holds segments + the current dump stitches them — segments in hand-off order, then the dump's lines after the epoch line — and restore rebuilds the whole uncompacted history (L2.35: the stitch's dump is byte-identical to the pre-compaction dump). The checkpoint does not come back: it was memory-management metadata riding the fold, not history; the rebuilt session is uncompacted and may re-compact with a re-derived checkpoint.

7. **Restore requires the confirmed present** (`cursor == head`, compaction's precondition): an undone tail is a live decision a bulk replay must not truncate silently — the refusal preserves the tail intact (L2.32). Continuation is supported symmetrically: an archive starting at `head+1` appends to a non-empty session, and its justifications may cite the session's own past, folded or live (L2.33).

8. **What restore does NOT rebuild (the projection rule):** the last frame's projection (`acta_serialize`/`acta_hit`/the raster still answer the session's last BUILT frame until the next `acta_frame_end`), behavior objects, mounts, and protocol handles. History is the medium; projections and live objects are re-derived by the caller — the tree is a projection by law, identity is the path, and the fold is the state. Protocol handles are not re-attachable in v1: the open/closed FOLD of a restored promise is intact in history (undo it, redo it, cite it), but a live `acta_protocol*` for it would need an adopt call that does not exist yet — registered below.

9. **The campaign grows an invariant.** I8 (the round-trip): every state the vocabulary can reach must restore into a fresh session and re-dump byte-identically — the stitch material (all segments the compactions handed out, in order, plus the current dump's live tail) IS the session's whole visible history, whatever the interleavings did. The battery grows from 75 to **90 laws** (L2.23–L2.37); the mutation baseline grows from 6 to **7** (M7: the reserved-character guard neutered, killed by L2.36). Version **v0.14.0**.

## Essence Check

### Q1. Which essence axis does this decision affect?

The audit axis, completed: the record was attestable within a process (R1) and now survives the process. The state axis is untouched — restore adds no state anywhere; it replays history through the same fold.

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: one format (the dump) where a persistence design would have two; one mental model ("the archive is the ledger, textually"); the recovery story is three sentences (stitch, restore, re-mount). The refusals are each one sentence and each names the law it protects.

### Q3. Is there a gap between the claim and the implementation?

The claim is "dump . restore = identity" and it is machine-checked twice (a battery law and a campaign invariant over random interleavings). The honest residuals are in Known Issues: handles are not re-attachable, the projection is not rebuilt, and app payloads with the meta keys in nested positions get the stated canonicalization.

### Q4. What is the cost, and who can verify it?

The kernel grows one file (`src/acta/restore.c`, the parser + the replay; `acta_free_rec` shared from core.c). The parse is whole-text before the first commit (one owned copy of the archive, transient) — the bulk operation's stated price. Anyone verifies with `make test_acta` (L2.23–L2.37) and `make fuzz_acta` (I8).

### Q5. What are the counterexamples?

A caller who wants snapshots, not history: the band's answer, rejected in ADR-0100 and still rejected — restore gives the full auditable prefix, and compaction is how they make it small again. A caller who lost the early segments: refused, loudly (the first seq disagrees) — the fold needs the whole prefix; that is the law, not a limitation of the parser.

## Verification

- `make test_acta` — 90/90 laws, including L2.23 (the positive replay), L2.24 (the persistence law), L2.25/L2.26 (the meta reconstruction and the surviving machine fold), L2.27 (full-depth undo/redo over the restored prefix), L2.28–L2.33 (the refusals and the continuation), L2.34/L2.35 (the epoch refusal and the stitch recipe), L2.36/L2.37 (the gate's guard and the empty/NULL edge).
- ASan+UBSan+LSan: clean (90/90).
- `make fuzz_acta`: 8,000+ plain iterations across two seeds, 2,000 sanitized — all invariants including I8.
- `scripts/mutation_baseline.sh`: 7/7 killed (M7 new).
- `make check-examples`: both tours still golden.

## Consequences

### Positive

Sessions survive their process; the archive handed out by compaction is now a recovery asset, not a receipt; the dump's format is load-bearing (which is why it gained gate protection); the campaign's oracle count grows with the surface it must protect.

### Negative

`acta_commit` rejects three shapes it previously accepted (the text invariants) — an app that used `|` in kinds, newlines in payloads, or the reserved kind must rename them; the refusal is immediate and loud, and no kernel writer ever emitted them.

### Neutral but real

Restore holds one owned copy of the archive text during the call; the meta reconstruction is a stated canonicalization, not a stored column; protocol handles need a future adopt leg.

## Known issues

- **Issue**: protocol handles are not re-attachable to restored history. **Why accepted**: the open/closed fold is intact (entries + just pointers restored); a live handle would need an adopt API (`acta_protocol_adopt`) whose guard design (which open entry? whose name?) owes its own verification. **Tracking**: the protocol-adopt leg. **Mitigation**: resume by opening new promises; the old ones remain auditable.
- **Issue**: the frame projection is not rebuilt by restore. **Why accepted**: the tree is a projection by law (identity is the path, which survives rebuilds); rebuilding it from the frame entry's payload would be a second deserializer for the same bytes the next `acta_frame_end` produces anyway. **Tracking**: none for v1. **Mitigation**: one frame_begin/frame_end cycle rebuilds it.
- **Issue**: the meta reconstruction reads the FIRST occurrence of each key in the payload text, without JSON nesting awareness. **Why accepted**: it is the exact inverse of the kernel's writers (flat objects, no escaping in the writer's own fields); the serializer escapes quotes inside values, so kernel-written payloads cannot false-match. An APP payload embedding `"machine":"..."` deep inside a nested structure opts into the meta rule — the canonicalization is documented in the header. **Tracking**: none. **Mitigation**: apps that need exotic payloads can avoid the four key names.
- **Issue**: the parse is whole-text (atomicity's price). **Why accepted**: a half-restored ledger is the worst possible failure mode; the transient copy is bounded by the archive's own size. **Tracking**: none.

## Alternatives Considered

### A bulk loader outside the gate (write entries directly into the array)

What: an internal fast path that appends parsed records without `acta__commit`. Why rejected: it creates a second mutation path — the one discipline the whole kernel is built on (one gate, everything auditable); every future gate invariant (the text guard, just validation, truncation) would have to be duplicated in the loader or silently bypassed.

### A dedicated persistence format (a binary or richer text archive)

What: serialize entries (including meta) to a purpose-built format, separate from the dump. Why rejected: two formats for the same truth is L5's drift defect one level down — the dump would show one thing, the archive another, and "stitchable in order" (ADR-0100's hand-off contract) would need a second definition. The meta problem is solved by the writers' inverse table instead.

### Snapshot restore (checkpoint → state, no history)

What: persist the app's checkpoint and rebuild state from it, skipping the entry replay. Why rejected: state without history is the pre-redesign defect — no undo below the restore point, no why-chains, no audit; the checkpoint is metadata that rides history, never a substitute for it (ADR-0100's Decision 3, kept).

### Accept the epoch line and fold during restore

What: let restore parse `acta.compact` lines and compact the target session to match. Why rejected: the epoch's payload (segments count, FNV, checkpoint) is the ORIGINAL session's memory-management record; replaying it would forge a fold whose archive text the new session never handed out — the FNV would not verify against anything the caller holds. The stitch recipe is the honest rebuild: the caller's own segments, verifiable byte for byte.

## Refutation Criteria

This decision is wrong if: (a) the persistence law fails on any archive the kernel's own writers produce (evidence: a dump-restore-dump mismatch in the battery or the campaign — then the format is not total and the gate guard missed a shape); (b) a caller must reach for a second format to recover a session (evidence: a real recovery story the stitch recipe cannot express — then the read side is under-powered and this ADR is its failed first draft); or (c) the text invariants break a legitimate use the kernel's own ecosystem exercised (evidence: a tour, suite, or documented pattern that used the reserved shapes — then the guard is over-broad and owes a renaming escape hatch).

## Regression Clause

If a successor reopens this decision, the single-gate law survives for every restore path they still govern: restored entries are committed through `acta__commit`, assigned dense seqs the archive must agree with, and refused — atomically — when identity, clock, or causality disagrees. A successor may add streaming parse, handle adoption, and projection rebuild; they may not add a second mutation path, a second persistence format, or a restored entry class the fold treats differently.

## Paradigm Check

### P1. What problem does the system solve?

Coupling two asymmetric systems through a shared record. Restore is the record's continuity: the coupling survives the process, because the MEDIUM — the history of confirmed acts — is text that comes back.

### P2. What are the system's boundaries?

The kernel ends at the ledger and its text form; the caller owns the archive's custody (stitching, storage, checksums). Between them: one parser, one gate.

### P3. What are the system's primary abstractions?

The eight laws, unchanged. Restore is not a ninth law — it is L2's read half, the way compaction is L2's memory half.

### P4. What is persistent, what is transient?

The archive text is the persistent thing (caller-held); the parsed lines and the scan copies are transient per call; the restored entries are as persistent as any entry — which is to say, as persistent as the session, and compaction is how that stays bounded.

### P5. Who may change what? (the permission model)

Unchanged: everything mutates through `acta_commit`. Restore's only mutations are the acts it replays; its refusals change nothing at all.

### P6. How does the system perceive itself?

By folding its ledger — and now by re-folding a ledger that is byte-identical to one that folded before. The twin-session oracle grows a third session: the rebuilt one.

### P7. Through what channel does a human perceive change?

One typed presentation tree, unchanged. The human-facing difference is durability: what they did is still there after the restart.

## CAVEATS

- "Planex sessions survive restarts" is now TRUE through the caller's custody of archive text (stitch + restore) and FALSE as a turnkey persistence layer — there is no file, journal, or auto-save; the caller drives. Any doc claiming automatic persistence overreads this leg.
- The meta reconstruction is a canonicalization, not a byte-faithful header copy: entries whose payloads carry the four key names get meta by rule (the kernel's writers always match the rule; app payloads are opted in by construction).
- The gate's three new refusals change `acta_commit`'s accept set at v0.14.0. The battery, both tours, and the whole campaign vocabulary were grepped and run: nothing in-tree ever emitted the refused shapes.

## HISTORY

- 2026-12-28: Proposed and landed in one batch (the restore leg; v0.14.0). Two first-draft defects were caught by this leg's own verification before landing, both recorded here because both are lessons: (1) the replay's meta scan terminated the PAYLOAD ITSELF before the gate's strdup — the persistence law (L2.24) caught it as a truncated command line (the law was written before the bug existed, which is the point of laws); (2) the just-list parser counted non-comma CHARACTERS instead of comma-separated ITEMS, so a two-digit justification read as two items and its second slot was uninitialized garbage — the fuzz campaign's I8 caught it at iteration 0 of its first run (the campaign proving its worth on its author, ADR-0101's tradition).

## References

- Code: [src/acta/restore.c](https://github.com/oldaying/Planex/blob/76db42f/src/acta/restore.c) (the parser + the replay); [include/planex/acta.h](https://github.com/oldaying/Planex/blob/76db42f/include/planex/acta.h) (the restore group); [src/acta/core.c](https://github.com/oldaying/Planex/blob/76db42f/src/acta/core.c) (the gate's text invariants); [tests/test_acta.c](https://github.com/oldaying/Planex/blob/76db42f/tests/test_acta.c) (L2.23–L2.37); [tests/fuzz_acta.c](https://github.com/oldaying/Planex/blob/76db42f/tests/fuzz_acta.c) (I8, the round-trip oracle)
- The write side it completes: ADR-0100 (the compaction leg — the archive hand-off this leg reads back)
- The law it serves: ADR-0097 (L1 the clock, L2 the ledger); the route doc's §2 (R1: the history is attestable — now also recoverable)
- The lineage: Fowler, "Event Sourcing", martinfowler.com, 2005 (replay as the recovery walk); O'Neil et al., "The Log-Structured Merge-Tree", Acta Informatica 33(1), 1996 (ADR-0100's citation — the cold tier that must be re-readable)
