<!--
freshness: { owner: "oldaying", reviewed: "2026-12-28" }
-->

# ADR-0107: The certified checkpoint — the kernel learns to vouch for a fold

## Status

Proposed (2026-12-28)

## Context

The limitations ledger's A4 row was the honest gap compaction shipped with: "The kernel certifies the audit text's FNV, not the checkpoint's correctness — an app that writes a wrong checkpoint has a wrong state with a perfect audit trail of its wrongness." ADR-0100 made the right trade (the kernel cannot know an app's state domain, so the checkpoint is the caller's), but the trade left the kernel mute on the one question only it can answer: **did the fold change what the kernel's own machinery sees?**

The answer exists in the kernel's folds. Every registered interactor's current state (`acta__machine_state` — what `acta_dispatch` reads), every registered protocol's open/closed answer with its promise's identity (`acta_protocol_is_open`, `open_seq`), and the cursor: that IS a state digest, it is a pure function of the visible ledger and the registry, and — the decisive property — **the compaction guards (ADR-0100's machine guard, ADR-0104's closure-aware guard) keep every one of its inputs fold-invariant.** A machine whose last transition would fold is refused; a promise that would fold split or open is refused. So the digest computed before a fold equals the digest recomputed after it. That invariance was a *consequence* of the guards; this leg makes it a *checked law*.

The lineage is Fowler's event-sourcing snapshot discipline ("Event Sourcing", martinfowler.com, 2005 — the same tradition the kernel's state ≡ fold already cites): a snapshot is only trustworthy if replaying to it and folding past it produce the same observable state — the equivalence is the claim, and an unchecked equivalence is a wish. The digest is that equivalence made checkable at runtime.

## Decision

1. **`char *acta_checkpoint(const acta *a)`** — the kernel-visible state digest, canonical JSON: `{"cursor":N,"machines":{"name":"state",...},"protocols":[["name",open_seq,"open"|"closed"],...]}`. Alphabetical by name (a function of the STATE, not of registration order); machines as an object (same name ⇒ same fold ⇒ same state, collapsing duplicates is honest), protocols as an array of rows (two handles may share a name; the promise's identity — its open seq — disambiguates). No fold field: restore rebuilds the PURE form (base 0), so the digest must not see the fold. Caller owns the text, frees with `free()`.

2. **`acta_seq acta_compact_k(acta *a, size_t keep, char **archive_out)`** — compaction whose checkpoint is the kernel digest, computed on the PRE-fold state and recorded by the epoch marker. Same contract, same guards, same archive as `acta_compact`; the only difference is who writes the checkpoint.

3. **`const char *acta_checkpoint_recorded(const acta *a)`** — the epoch marker's recorded checkpoint text (kernel-owned buffer, valid until the next call — the borrowed-pointer discipline of `acta_dump`). NULL when never compacted or the fold declined a checkpoint; a CALLER-supplied text comes back verbatim (the kernel records it, it does not vouch for it). The extraction finds the LAST `"checkpoint":` in the marker's payload (the marker's own — a caller's text may embed the same key; the kernel's terminator wins) and strips the marker's closing brace.

4. **`bool acta_checkpoint_certified(const acta *a)`** — the live self-audit: recompute the digest, compare to the record. True right after `acta_compact_k` (the compaction law, CHECKED not trusted); true after undo back to the folded cursor (the digest sees the cursor); false once the session commits past the folded state (the claim EXPIRED — it does not silently follow); false for declined and caller-supplied checkpoints.

5. **What the digest deliberately is NOT.** Not a substitute for the app's own checkpoint — the app's state domain is the app's, `acta_compact`'s `checkpoint_json` still rides the marker verbatim, and the app's fold pattern is unchanged. Not a cryptographic hash — the FNV family stays what it always was in this kernel: a change detector, not an unforgeable seal (an adversarial caller can forge the digest text; the certification is against DRIFT, not against LIES — the same honesty the signature discipline has always claimed). Not registry-complete — unregistered meta folds into the epoch and is gone (ADR-0100's stance, kept); the digest claims exactly what the guards keep true, nothing more.

6. **The const face with an explicitly-cached interior.** `acta_checkpoint_recorded` mutates a session-owned scratch buffer behind a `const acta *` — the kernel's established pattern (behavior.c's purity cache), the cast is the whole surface of the exception, visible at the mutation site.

7. **Version v0.16.0** (a new API group — minor, not patch). The battery grows from 113 to **121 laws** (L2.42–L2.48: the digest's pure-function shape with the exact canonical text pinned, the order-invariance across adoption order, the certified fold with recompute == record, the honest expiry and undo re-certification, the declined and caller-supplied refusals, the end-to-end handoff — the stitched archive restores a session whose digest equals the record). The mutation baseline grows from 10 to **11** (M11 on core.c: the certification's compare dropped, killed by L2.45 — a session that moved past the fold would still claim certified).

## Essence Check

### Q1. Which essence axis does this decision affect?

The audit axis, one turn tighter: the fold's continuity claim moves from TRUSTED (the guards imply it) to CHECKED (the digest pins it, the battery kills the mutant that forges it). No state axis change: the digest reads folds that already exist, caches nothing.

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: "is this compacted session still the session the fold recorded?" becomes one boolean with a precise expiry contract; the audit story becomes one sentence ("restore the stitched archive, re-attach the machinery, the digests must agree") instead of a re-derivation argument; `acta_compact` vs `acta_compact_k` names exactly the trust difference (your checkpoint / the kernel's).

### Q3. Is there a gap between the claim and the implementation?

The claim "the kernel vouches for its own checkpoint end-to-end" is pinned by L2.44 (recompute == record immediately after the fold — the invariance the guards imply, now checked), L2.45/L2.46 (the expiry and its undo re-certification — the cursor is an honest input), and L2.48 (the handoff: segment + live tail restores a digest-identical twin). M11 pins that the comparison actually happens.

### Q4. What is the cost, and who can verify it?

One registry walk + two qsorts per digest (bounded by the registries, not the ledger); one scratch strdup per `recorded` call. Anyone verifies with `make test_acta` (121 laws) and `scripts/mutation_baseline.sh` (11/11).

### Q5. What are the counterexamples?

A caller who wants the digest to certify an APP-state claim: refused by design — the digest covers the kernel's folds only, and `acta_compact` (the caller-checkpoint form) is unchanged. A caller who wants certification to survive further commits: refused honestly — the record names the folded state, the claim expires when the session moves on (L2.45); a fresh `acta_compact_k` re-records. A caller who forges a digest-shaped checkpoint text: the marker records it and `certified()` may answer true — the certification detects DRIFT, not forgery (the FNV family's honesty, restated in the header).

## Verification

- `make test_acta` — 121/121 laws (the eight new: L2.42–L2.48 as listed in Decision 7).
- `scripts/mutation_baseline.sh` — 11/11 killed (M11 new, killed by L2.45).
- `make fuzz_acta` — the twin-session campaign with the round-trip oracle unchanged and green (the digest is not in the fuzz vocabulary; the A7 residual leg owns that extension).
- clang-tidy (the curated set) on core.c/present.c/protocol.c: clean.
- All gates green; both build tracks build; both tours golden.

## Consequences

### Positive

- The A4 row of the limitations ledger resolves: the kernel certifies a checkpoint it fully understands, and the caller's checkpoint rides unchanged beside it.
- The compaction law ("state before == state after the fold") gains a runtime-checkable form — `acta_checkpoint_certified` — instead of living only in the battery.
- The audit handoff gains an end-to-end verification recipe that is one string comparison.

### Negative

- One more API quartet in the law-2 group (the header grows ~40 documented lines).
- `acta_checkpoint_recorded` reuses a session buffer (the `acta_dump` discipline — callers must copy if they hold it across calls; the battery learned this the hard way, see HISTORY).

### Neutral but real

- The digest is registry-scoped by design; sessions that never register machinery have digests that pin only the cursor (`{"cursor":N,"machines":{},"protocols":[]}`), which certifies exactly nothing about app state — honest, and the shape is pinned by L2.42.

## Known issues

- **Issue**: the digest does not cover app state, only the kernel's folds. **Why accepted**: the kernel cannot know an app's state domain (ADR-0100's whole stance); the certified leg covers what ONLY the kernel can certify, and the caller's checkpoint rides beside it. **Tracking**: none — this is the division of labor, not a gap.
- **Issue**: `recorded`'s borrowed buffer is reused per call. **Why accepted**: the `acta_dump` discipline, marked in the header; callers that need it across calls copy it (the battery's `dup_str` is the pattern). **Tracking**: none.
- **Issue**: certification detects drift, not forgery (FNV, not a MAC). **Why accepted**: the kernel's signature discipline has always claimed change-detection, never unforgeability; a sealed checkpoint needs a key the kernel has no place to keep. **Tracking**: the honesty is stated in the header and here.

## Alternatives Considered

### Digest the whole visible ledger (entry-by-entry)

What: hash every entry's kind/payload into the checkpoint. Why rejected: the epoch marker already carries the archive's FNV — that is the AUDIT text's certification, shipped in ADR-0100; re-doing it as the checkpoint conflates two different claims (what happened vs. what the machinery now sees) and would not be re-computable after the fold (the folded entries are gone; only the guards' invariants make the registry-scoped digest re-computable).

### Certify the caller's checkpoint against a re-derived app state

What: give the kernel a fold grammar for app payloads and verify the caller's text against it. Why rejected: the kernel would grow a second state domain — the exact defect the single-gate/single-fold architecture exists to prevent; the app's state is the app's fold, and ADR-0100's caller-checkpoint contract already carries it.

### Record the digest at the FLOOR's cursor (the state the epoch summarizes)

What: digest the state as of the fold cursor (floor), not the session head. Why rejected: not re-computable after the fold — machines' last transitions above the floor are all the fold leaves visible, and the pre-floor state is inside the epoch; the certification could never be checked post-fold. The head-state digest IS re-computable (that is the whole point), and its claim — "the fold changed nothing" — is the claim A4 actually asked for.

## Refutation Criteria

This decision is wrong if: (1) L2.44 fails on any tree where the guards accept a fold (an input the digest reads is NOT fold-invariant — a guard hole, found); (2) L2.48 fails (the handoff does not reconstruct a digest-identical twin — the archive recipe or the digest lies); (3) M11 survives (the certification does not actually compare); (4) any consumer measures the digest as a latency problem at realistic registry sizes (hundreds of handles), which would move the digest to a cache — the handle/lens discipline would then need its own ADR.

## Regression Clause

If this leg is reverted, the A4 row re-opens verbatim, the L2.42–L2.48 laws retire with it, and `acta_compact` (the caller-checkpoint form) continues to work unchanged — the certified leg is additive, not structural.

## Paradigm Check

### P1. What problem does the system solve?

The same as ever — the coupling of a slow intentional system to a fast computational one through a shared history of acts — now with a memory leg whose continuity is checkable at runtime, not just in the battery.

### P2. What are the system's boundaries?

The kernel certifies its OWN folds; the app's state domain stays the app's. The boundary is exactly the registry: what the guards protect is what the digest pins.

### P3. What are the system's primary abstractions?

The ledger, the fold, the epoch — plus the CHECKPOINT: a digest of the folds the guards keep invariant, recorded by the fold that promises to preserve them.

### P4. What is persistent, what is transient?

The digest text is persistent-by-value (it rides the epoch marker's payload through dump/restore); the recomputation is transient; the recorded-text scratch is transient-per-call (the dump-buffer discipline).

### P5. Who may change what? (the permission model)

Any caller may compute the digest (it reads only folds); only `acta_compact_k` records one as a kernel claim; `acta_compact` (caller form) is unchanged; nobody edits the record (the marker is immutable like every entry).

### P6. How does the system perceive itself?

The session can now answer "am I still the session my fold recorded?" — self-perception one level up from the fold: the fold's CONTINUITY, not just its state.

### P7. Through what channel does a human perceive change?

The audit channel: one boolean (`acta_checkpoint_certified`) with a precise expiry contract, and one string comparison for the archive handoff.

## CAVEATS

- The digest is FNV-family honesty: change detection, not unforgeability. Do not use it as a security boundary.
- `acta_checkpoint_recorded`'s buffer is reused per call; copy it if you hold it across calls.
- The certification's true window is [the fold, the next commit] (re-openable by undo to the folded cursor, and permanently re-est-able by a fresh fold). Outside that window, false is the HONEST answer, not a failure.

## HISTORY

## HISTORY

- 2026-12-28: the battery's "121/121 ALL LAWS VERIFIED" was at one point a FALSE GREEN read through a shell pipe: `./build/test_acta | tail -2` shows the summary while the pipe's exit status is tail's, not the binary's — and a mid-session kill of a background mutation-baseline run had left mutant M1 (undo's `cursor--` -> `cursor++`) injected in the working tree, which the earlier greps for mutation markers missed because M1's sed leaves no marker comment. The give-away was L2.8-L2.10 failing (undo reversed) under `stdbuf -oL` with the true exit code captured. The verification protocol now used for this leg, and recommended generally: run the battery with its exit code captured directly (no pipe between the binary and `$?`), and never launch the mutation baseline in a shell whose lifetime is shorter than the script's.
- 2026-12-28: first draft's L2.44 captured `acta_checkpoint_recorded`'s returned pointer, then called `acta_checkpoint_certified` (which re-runs `recorded` and reuses the buffer), then copied through the captured pointer — a use-after-free the battery itself hit (L2.45/L2.48 failed). The fix (capture through a FRESH call after any certified() reentry) is now the test's documented pattern. Lesson: borrowed-buffer discipline applies to the battery too, not just to apps.
- 2026-12-28: the digest's protocol rows were first drafted as a name-keyed object; two handles sharing a name would silently collapse (JSON's unique-key rule) — the promise's identity (open seq) is a row field for exactly this reason. L2.42 pins the array shape.

## References

- ADR-0100 (the compaction leg — the caller-checkpoint contract this leg certifies beside)
- ADR-0104 (the closure-aware guard — the invariant that makes the digest re-computable)
- ADR-0105 (the adopt leg — the re-attachment pattern L2.43/L2.48 lean on)
- ADR-0103 (the restore leg — the stitched-archive recipe the handoff law re-uses)
- The limitations ledger's A4 row (the gap this leg closes)
