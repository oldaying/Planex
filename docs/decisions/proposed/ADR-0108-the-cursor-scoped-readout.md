<!--
freshness: { owner: "oldaying", reviewed: "2026-12-28" }
-->

# ADR-0108: The cursor-scoped readout — the trace diff learns whose transition it is describing

## Status

Proposed (2026-12-28)

## Context

The limitations ledger's A8 row was a small, sharp dishonesty the readout shipped with since ADR-0097: "Trace diff is build-scoped, not cursor-scoped. After undo, the next frame's readout compares against the pre-undo build; treat `added/removed/changed` as build-pipeline metrics, not present-state metrics."

The scenario that exposes it: frame F1 commits at seq 5; an act commits at 6; frame F2 commits at 7; the user undoes to cursor 6 (F2's entry is now in the invisible tail, but F2's TREE is still the last built tree in memory); the app builds frame F3 from the visible state. The pre-ADR-0108 readout diffed F3 against **F2** — the build pipeline's last output — because that tree was what `acta_frame_end` had in hand. But the LEDGER's truth is different: the visible prefix [1..6] contains F1, not F2; F2 belongs to a history the cursor has left. A readout that answers "what changed?" against a frame that is not part of the visible present describes the build pipeline's accident, not the state's transition — and its `just` pointer (which cited the pre-undo frame's seq) certified that accident.

The lineage is the oldest one this kernel has: **state ≡ fold over the visible prefix** (ADR-0097's L2; Fowler, "Event Sourcing", martinfowler.com, 2005 — the fold and its cursor are one mechanism, and the discipline has always been that the fold answers from the replayable history alone). If state is cursor-scoped, the propagation readout (L4) — the thing that TELLS the world what the state just did — must be cursor-scoped by the same law. A build-scoped diff is a second truth source about "what changed", and second truth sources are what this architecture exists to prevent.

## Decision

1. **The kernel keeps one signature table per frame it builds** (`struct acta_fsig`, opaque in the public face, owned by present.c): the sorted `sigrow` set the diff already computes (path, content signature, declared rect — ADR-0106's damage material), stored under the frame entry's seq at `acta_frame_end`, with **owned path copies** — the table must outlive the tree it was collected from (that tree retires at the next frame).

2. **The diff base is cursor-scoped**: the last table whose seq lies in the VISIBLE prefix (`base < seq <= cursor` at build time). `trace.from` names that frame (0 when none — a first-frame readout: everything added). The frame entry's `just` cites the same seq — the readout's claim and its citation finally agree. In the no-undo case (cursor == head, the common path) the visible base IS the last built frame: **the behavior is exactly the old one**, the generalization only moves the post-undo case.

3. **Table lifecycle is lazy and exact.** A lazy GC at every `frame_end` drops tables for entries that can never be visible frames again: `seq <= base` (folded — `acta_at` answers the epoch, the frame is gone as a frame) and `seq > n` (truncated away). The one case the seq-keyed GC cannot see — an OLD table at seq k surviving beside the NEW frame that just took seq k after a truncation — is dropped at store time (`seq >= the new seq` dies), where the replacement is known (see HISTORY: the battery's first draft caught this as a correctness-by-accident).

4. **Restored frames have no tables — honestly.** Restore replays payloads, not derivations; rebuilding a table from a frame payload would need a tree deserializer (a second grammar to keep in sync — rejected). A restored session's first frame is therefore a first-frame readout (from 0, everything added): **over-wide, never under-wide** — for the damage-driven channel an over-reported box repaints pixels that were already right; an under-reported one leaves stale ink. The conservative direction is the safe one, and the `from` field names the actual base, so the readout never lies about which frame it diffed against.

5. **The damage box follows the visible base** (no separate rule): a changed node owes both its old area (the base's row) and its new one — the same both-areas law as ADR-0106, now measured against the visible baseline. After an undo + reframe, the box covers the visible transition (F1→F3), which is a superset of the on-screen delta (F2→F3): repaint-correct, possibly over-wide — the same conservative direction.

6. **The Makefile learns header dependencies** (`-MMD -MP` + the `.d` include): the struct `acta` grew fields, and a stale object compiled against the OLD layout links happily beside new ones — the offsets disagree and the result is a segfault a fresh-tree build (CI, cmake) can never reproduce. The lesson is recorded in HISTORY; the fix is three lines in the local track (cmake already tracked dependencies).

7. **Version v0.17.0** (the readout's semantics change — `trace.from`, the frame payload's `from` field after an undo, and the frame entry's `just` all change meaning in the post-undo case; a minor bump, not a patch). The battery grows from 121 to **129 laws** (L4.12–L4.19: the first-frame no-base, the no-undo previous-frame base with the both-areas box, THE undo scenario — a frame matching the visible baseline owes nothing, the just-names-the-base citation, the redo re-serve, the truncated-table fallback, the folded-frame retirement, the restored-session first-frame readout). The mutation baseline grows from 11 to **12** (M12 on present.c: the base lookup's cursor bound dropped — killed by L4.14, the undo scenario itself).

## Essence Check

### Q1. Which essence axis does this decision affect?

The propagation axis (L4) joins the state axis (L2) in honoring the cursor: state ≡ fold over the visible prefix, and now the readout that DESCRIBES the state's transition is also a function of the visible prefix alone. One notion of "now", everywhere.

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: "added/removed/changed" become ONE thing (a description of the visible state's transition) instead of two things depending on whether an undo happened (a build-pipeline metric after undo, a state metric otherwise — a caveat users had to carry in their heads). The readout's `from` and the entry's `just` now say the same thing — one citation discipline, not two that can disagree.

### Q3. Is there a gap between the claim and the implementation?

The claim "the readout is cursor-scoped" is pinned by L4.14 (the undo scenario: a frame matching the visible baseline owes NOTHING — the pre-undo build would have reported the move), L4.15 (the just agrees with from), L4.16/L4.17 (redo re-serves; truncation falls back), L4.18/L4.19 (the fold retires; restore starts fresh). M12 pins that the bound is actually enforced.

### Q4. What is the cost, and who can verify it?

One table per frame in the live window (sorted rows + owned paths — bounded by the window, dropped with its entries: the fold and truncation already bound the ledger, the tables ride the same bounds) and one pass over the table array per frame_end (the array is window-bounded). Anyone verifies with `make test_acta` (129 laws) and `scripts/mutation_baseline.sh` (12/12).

### Q5. What are the counterexamples?

A caller who wants the PIXEL delta (what literally changed on screen since the last blit, including undone frames' ghosts): refused — the screen is the channel's business, the ledger's readout describes the ledger's present; the channel can diff rasters if it needs pixel truth. A caller who wants diff bases that survive compaction: refused honestly — a folded frame is not a frame anymore (the epoch answers `acta_at`); the readout after a total fold is a first-frame readout, over-wide and honest about its base.

## Verification

- `make test_acta` — 129/129 laws (the eight new: L4.12–L4.19 as listed in Decision 7).
- `scripts/mutation_baseline.sh` — 12/12 killed (M12 new, killed by L4.14).
- `make fuzz_acta` — 20,000 iterations, all invariants held (the twins build identical frame histories; the cursor-scoped base is a pure function of the visible prefix, so twin agreement is unchanged).
- `make check-examples` — both tours golden (neither tour builds a frame after an undo; the no-undo path is byte-identical to the old behavior).
- cmake track: build + 18/18 ctest.
- All gates green (docs, essence, deprecation, build-sync, compression, terms).

## Consequences

### Positive

- The A8 row resolves: `added/removed/changed` are present-state metrics, unconditionally.
- The frame entry's `just` and the readout's `from` agree — one citation discipline.
- The signature tables are the first step of a repair index (ADR-0097's registered "incremental repair" depth can build on them — the bases are already materialized).

### Negative

- Memory: one table per frame in the live window (bounded by the window; the same bound the entries already obey).
- The post-undo readout can be over-wide (damage covers the visible transition, not the pixel delta) — the safe direction, but a real cost when the visible transition is much wider than the pixel delta.

### Neutral but real

- The readout after restore is conservative (first-frame). A future leg could rebuild tables from frame payloads with a tree deserializer; the cost (a second grammar) is registered here as the reason it was not done.

## Known issues

- **Issue**: restored sessions' first frames over-report (from 0). **Why accepted**: over-wide is repaint-safe; under-wide leaves stale ink; the alternative is a payload tree parser (a second grammar to keep in sync with the serializer). **Tracking**: the repair-index leg, if it ever materializes, is the natural home.
- **Issue**: the damage box after undo + reframe can be wider than the pixel delta. **Why accepted**: the ledger's readout is not the screen's accountant; the channel can diff rasters for pixel truth. **Tracking**: none — it is the correct semantics, the width is the price of honesty.

## Alternatives Considered

### Keep the build-scoped diff; document harder

What: leave the readout as-is and expand the caveat. Why rejected: the caveat IS the defect — a readout whose meaning depends on whether an undo happened is a second truth source about "what changed", and every consumer must carry the caveat forever. The fix is cheaper than the caveat's total cost.

### Diff against the last VISIBLE frame's tree (keep trees, not tables)

What: retain per-frame TREES for the visible window and diff tree-vs-tree. Why rejected: a tree is the whole node structure (children arrays, flag arrays, strings) — retaining one per frame multiplies memory by the frame count and keeps mutable structures alive past their frame; the diff only needs the sorted row set (paths + signatures + rects), which is exactly the table.

### Rebuild bases from frame payloads (the deserializer)

What: parse the frame entry's serialized tree back into rows at lookup time. Why rejected: a second grammar (the serializer's inverse) that must track every serializer change forever — the check_essence discipline would demand its own conformance battery, for a corner (restore) whose conservative answer is already safe.

## Refutation Criteria

This decision is wrong if: (1) L4.14 fails (the post-undo readout still describes the build pipeline — the cursor bound is not enforced); (2) any consumer measures the tables as unbounded growth (a leak in the GC: tables outliving their entries — the window bound is the contract); (3) the no-undo path's bytes change (a golden moved without an undo in its history — the generalization must be invisible there); (4) M12 survives.

## Regression Clause

If this leg is reverted, the A8 row re-opens verbatim, the L4.12–L4.19 laws retire, and the readout returns to build-scoped diffing (the trees are still there — `frame_nodes` remains the render/hit/serialize truth; only the DIFF base changes). The Makefile's dependency tracking stays regardless: it fixes a build hazard this leg hit, not a feature.

## Paradigm Check

### P1. What problem does the system solve?

The coupling through shared, confirmed history — whose READOUT now honors the same "now" as the state itself: the cursor, one notion, everywhere.

### P2. What are the system's boundaries?

The ledger's visible prefix bounds the readout's knowledge, exactly as it bounds the state. The screen's pixel delta is outside the boundary (the channel's business).

### P3. What are the system's primary abstractions?

The ledger, the fold, the cursor — plus the FRAME TABLE: a frame's diffable essence, materialized once at commit, keyed by the instant it became true.

### P4. What is persistent, what is transient?

The tables are derived-persistent: they persist exactly as long as their entries are visible-frame candidates, and die with the entry (fold, truncation). Nothing cached survives its cause.

### P5. Who may change what? (the permission model)

Only `acta_frame_end` writes tables (the single-gate discipline, one level up: the table is the committed frame's derivation, written at commit time). Nothing else mutates them; every consumer reads.

### P6. How does the system perceive itself?

The readout — the system's self-description of change — now perceives the same present the state does. After an undo, it does not hallucinate a transition from a history the cursor has left.

### P7. Through what channel does a human perceive change?

Unchanged machinery (the trace struct, the payload) with honest semantics: `from` names the frame the diff actually used, and that frame is always one the visible present contains.

## CAVEATS

- Post-undo damage can be over-wide (covers the visible transition, not the pixel delta). Safe for repaint; not a pixel-diff API.
- Restored sessions start table-less: their first frame reports from 0 with everything added.
- The tables are an internal derivation, not an API; nothing outside present.c may rely on their layout.

## HISTORY

- 2026-12-28: the battery's first draft caught a correctness-by-accident in the store path: after an undo + reframe, the OLD frame's table at seq k survived beside the NEW frame's table at the same seq k (the truncation reused the seq), and the base lookup "worked" only because the array's append order put the newer table last. The store path now drops `seq >= the new seq` explicitly — the seq-keyed GC cannot distinguish the two tables by key alone, and relying on array order would be an invariant nobody wrote down.
- 2026-12-28: the leg's development hit the stale-object hazard that became Decision 6: a struct `acta` layout change left five objects compiled against the old offsets; the linked battery segfaulted while a fresh-tree build (ASan, CI, cmake) passed clean — the most reproducible-looking intermittent fault that was never intermittent. The Makefile now tracks header dependencies (`-MMD -MP`); the lesson is also why this ADR recommends never diagnosing a segfault without a clean build first.

## References

- ADR-0097 (the kernel — the readout's original build-scoped caveat, registered as A8)
- ADR-0100 (compaction — the fold that retires sub-floor tables)
- ADR-0106 (the damage box — the both-areas law the visible base now measures)
- The limitations ledger's A8 row (the gap this leg closes)
