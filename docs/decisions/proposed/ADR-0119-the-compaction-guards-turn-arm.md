<!--
freshness: { owner: "oldaying", reviewed: "2026-12-29" }
-->

# ADR-0119: The compaction guard's turn arm — a gesture in flight holds its base

## Status

Proposed (2026-12-29)

## Context

The turn's validation (ADR-0114, K2) compares each read object's stamp at the visible present against its stamp **at the turn's base** — the PPoPP'05 rule: validate against the version you read. The stamps are answerable because `world__at(id, upto)` resolves any prefix `[1..upto]`: the epoch's in-memory snapshot covers `[1..floor]`, the live window covers the rest.

Compaction, however, is the caller's call, and nothing connected the two: a fold that passes an open turn's base (`base < floor`) makes the base prefix **unanswerable** — `world__at` returns -1 below the floor — and the validation then lists *every* read as a conflict. The repro (the ADR's Verification records it): a turn opened at base 3, three machine acts crossing the base, `world_compact(a, 0, …)` folding to floor 6 — the commit refuses with `conflicts=1` for an object nobody touched. The refusal is "loud", but it lies about the reason: the conflicts list conflates *another actor changed it* (K2's honest meaning) with *the base world can no longer be consulted*. The campaign had drawn this conjunction for two versions (compaction while a turn is open, I10) and held the invariants — twins agree — but "deterministic" is not "correct", and nothing pinned which one this was.

The house has a precedent for exactly this shape: ADR-0100's compaction guards. A registered machine whose last transition sits inside the fold window refuses the fold; ADR-0104 extended the stance to promise lifecycles (fold whole or wait). The turn's read-set is the third member of the class — live session state that *references the prefix by seq* — and the stance's original reasoning transfers verbatim: the refusal is cheap (the fold waits one gesture), the alternative is a conflicts list that misstates its own reason.

## Decision

1. **`world__turns_foldable(a, floor)`** (world.c, the file that owns the turn): a fold is refused when an open or confirm-awaiting turn's base would be passed — `base < floor`. The statuses: OPEN and CONFIRM hold live read-sets (CONFIRM awaits the actor's force-or-abort decision — its reads are still held); COMMITTED and ABORTED turns are spent (open_turn is already NULL at both, so the guard reads the live one only). A floor at or below the base folds freely: the epoch's world snapshot answers `[1..floor]`, so the base's stamps stay consultable — K2.18 pins a commit validating cleanly across such a fold.

2. **The unprovable path stays as defense-in-depth**: `turn_validate` keeps its folded-base behavior (every read conflicts → refuse loudly; force is the actor's override) rather than erroring on it. The guard makes the path unreachable through legal compaction; it cannot arise through restore (a restored session has no open turn) — but a future caller of the internal faces or a guard regression degrades to a loud refusal, never a silent wrong commit. The repro's shape (fold past base → conflicts) is what a guard bug would look like; now it is what a guard *test* looks like.

3. **Version v0.21.2** (a guard refinement: no new API, the compaction accept set narrows — ADR-0104's precedent shape). The battery grows 200 → **203 laws** (K2.16 the refusal, nothing folded; K2.17 the fold proceeds once the gesture is spent; K2.18 the floor-at-or-below-base folds and the turn still commits cleanly). The mutation baseline grows 19 → **20** (M20 on world.c: the status check neutered — killed by K2.16: a fold past an open turn's base would proceed). The campaign needs no change — its compaction-while-turn-open draws now meet the refusal, and `fx == fy` already pins that both twins refuse identically.

## Essence Check

### Q1. Which essence axis does this decision affect?

The state axis at the memory boundary — the same seam ADR-0100 cut and ADR-0104 widened: what may fold. The audit axis is untouched (the archive holds the entries either way; restore rebuilds the fold). The tradition is specific: Fowler, *Patterns of Enterprise Application Architecture*, Addison-Wesley, 2002 — the Event Sourcing pattern's appendix demand that snapshots never invalidate the events a live reader still addresses by sequence (the discipline ADR-0100's stance descends from); and Harris, Marlow, Peyton Jones & Herlihy, "Composable Memory Transactions", PPoPP'05 — validation against the version read is only meaningful while that version is still consultable, which is precisely what the guard keeps true.

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: the conflicts list means one thing again (real divergence); "why did my turn refuse after a compaction" stops being a question; the guard composes with the existing two arms under one mental rule (live state referencing the prefix holds it). Cost: a session that holds a gesture open for a long time blocks folding the `[base…]` prefix — the same trade every guard here makes, and only that slice (the prefix before the base folds freely).

### Q3. Is there a gap between the claim and the implementation?

The claim "a fold never passes an open turn's base" is pinned in both directions: the refusal (K2.16: -1, floor 0, nothing folded) and the legal folds (K2.17 after the gesture is spent; K2.18 with the floor at or below the base, the turn committing cleanly — proving the base stayed answerable). M20 kills the neutered guard. The honest residual: the *degraded* validation semantics (all-conflicts) still exist behind the guard for misuse of internal faces — stated, kept, and unreachable by any public path.

### Q4. What is the cost, and who can verify it?

One comparison per compaction attempt (`open_turn` is a single pointer). Anyone verifies with `make test_world` (203 laws), `scripts/mutation_baseline.sh` (20/20), and `make fuzz_world` (the campaign's compaction-during-turn draws now ride the refusal; twin agreement already covered).

### Q5. What are the counterexamples?

A caller who wants to fold past a live gesture's base anyway: refused — abort or commit the gesture first (the fold then proceeds, K2.17); the alternative is a validation that cannot consult its own baseline. A caller who wants the conflicts list to distinguish "unprovable" from "divergent": that vocabulary existed only behind this guard's absence — with the guard, "unprovable" no longer arises through the public path, so no third conflict reason is owed.

## Verification

- `make test_world` — **203/203 laws** (K2.16/K2.17/K2.18 new).
- `scripts/mutation_baseline.sh` — **20/20 killed** (M20: the guard's status check neutered, killed by K2.16).
- `make fuzz_world` — 20,000 iterations, all invariants held (compactions during open turns now include refusals; twin agreement was already pinned by `fx == fy`).
- The repro that characterized the pre-guard behavior (base 3; three machine acts crossing it; `world_compact(a, 0, …)`): before the guard — `compact=6`, `commit=0`, `conflicts=1` (an untouched object listed as conflicting); after — `compact=-1`, floor 0, nothing folded.
- All gates green: build-sync, doc-freshness, essence, deprecation, compression, links, sections, lifecycle, terms, orphans.

## Consequences

### Positive

The turn's conflicts list means what K2 said it means; compaction composes with gestures under one rule; the third member of the "live state holds the prefix" family (machines, promises, turns) is guarded like the others.

### Negative

A long-held gesture (a minutes-long drag in a future real UI) pins the `[base…]` prefix against folding — memory management waits for the human. The stance is deliberate and precedented; the escape (abort/commit) is the gesture's own lifecycle.

### Neutral but real

The guard reads `open_turn`'s status, so any future change to turn statuses must re-visit the OPEN/CONFIRM set.

## Known issues

- **Issue**: the degraded validation (folded base ⇒ every read conflicts) still exists behind the guard. **Why accepted**: it is unreachable through the public API (the guard refuses the only producer; restore opens no turns), and as failure behavior it is a loud refusal with the force override — never a silent wrong commit. **Tracking**: none. **Mitigation**: K2.16 pins the guard; a guard regression shows up as that law failing or M20 surviving.
- **Issue**: a CONFIRM-state turn also blocks the fold. **Why accepted**: CONFIRM holds a live read-set awaiting the actor's decision — the same state an OPEN turn holds. **Tracking**: none. **Mitigation**: none needed (K2.17's spent-turn fold covers both outcomes).

## Alternatives Considered

### Pin the degraded path instead of guarding (laws around the all-conflict behavior)

What: keep the fold legal, add battery laws stating "a folded base lists every read". Why rejected: it legalizes a conflicts list that lies about its reason — K2's vocabulary ("another actor changed it") would gain a silent second meaning. The repo's own ADR-0100 reasoning refuses this trade.

### Resolve the base from the epoch snapshot when base < floor

What: `world__at(id, base)` below the floor answers from the snapshot at the floor instead of -1. Why rejected: the snapshot is the world at the *floor*, not at the base — entries between base and floor would be invisible to the comparison, so a real change in `(base, floor]` would read as "unchanged": a false negative, the worst class. The honest answer below the floor is "unanswerable", and the guard makes the question not arise.

### Guard at commit time (validate refuses if base < floor)

What: leave compaction free; make commit detect the unanswerable base and refuse with a distinct reason. Why rejected: it re-opens the "conflicts list with two meanings" vocabulary and leaves the turn holding a base the ledger can no longer serve — worse state to sit in than a refused fold.

## Refutation Criteria

This decision is wrong if: (a) any fold passes an open turn's base (evidence: any battery law or campaign iteration where `floor > open_turn->base` after a successful compaction — then the guard is not guarding, and M20 surviving is the symptom); (b) the guard ever refuses a fold it should allow (evidence: K2.17 or K2.18 failing — a spent gesture or a below-base floor blocked — then the guard over-reaches and starves compaction); or (c) the epoch's snapshot ever mis-serves a base exactly at the floor (evidence: K2.18's clean commit failing — the boundary reading `base >= floor` would be wrong by one).

## Regression Clause

If a successor reopens this decision, the invariants that survive: the fold never passes state that addresses the prefix by sequence (machines, promises, turns — the family); a refused fold is total (nothing folded, floor unchanged); the epoch's world snapshot answers `[1..floor]` so floors at or below a base are always legal. A successor may add turn nesting (each nested turn's base guards), or a "fold up to base-1" partial (already what a legal floor gives); they may not resolve a base below the floor from the snapshot, or let the conflicts list carry a second meaning.

## Paradigm Check

### P1. What problem does the system solve?

Coupling through a shared record; the guard keeps the record's memory management from sawing off the branch a live gesture is standing on.

### P2. What are the system's boundaries?

Unchanged: the guard is one clause in the compaction precondition, in the file that owns the guarded state.

### P3. What are the system's primary abstractions?

The eight laws and five faces unchanged; the turn gains a fold-grain property (like the promise's in ADR-0104): its base is fold-refusing state.

### P4. What is persistent, what is transient?

The archive persists the entries; the turn is transient session state whose *base reference* transiently holds the prefix — the guard is the coupling made explicit.

### P5. Who may change what? (the permission model)

Unchanged; the caller still owns compaction timing — the guard only tells it when the answer would be dishonest.

### P6. How does the system perceive itself?

By folding its ledger; the guard is the fold declining to forget a past it is still being asked about.

### P7. Through what channel does a human perceive change?

None directly — a compaction that waits one gesture; the human's gesture is never refused by it.

## CAVEATS

- "A fold never passes a turn's base" is TRUE for public compaction; the internal faces can still be misused to produce the degraded path, which then behaves as a loud refusal (kept deliberately as defense-in-depth).
- A held gesture pins `[base…]` against folding — by design; the memory cost is bounded by the gesture's lifetime.
- The guard's status set (OPEN, CONFIRM) is a contract: future turn states must decide their foldability when they are added.

## HISTORY

- 2026-12-29: Proposed and landed in one batch (the compaction guard's turn arm; v0.21.2). The leg began as a suspected correctness hole and the repro kept refusing to confess it: the first attempt folded *to* the turn's base and the commit validated cleanly — because the epoch's world snapshot (ADR-0114's own compaction hook) answers prefixes *up to and including* the floor, a fact no battery law had ever needed to state out loud. The hole only appeared with the fold *past* the base (machine acts crossing it first), and it was not a wrong commit but a lying refusal — an untouched object listed as "conflicting" because its baseline had become unanswerable. The design choice (guard, not a third conflict reason) followed ADR-0100's precedent before any code was written; the boundary (base == floor folds, base < floor refuses) was pinned by K2.18 before the mutant was written against it.

## References

- Code: [src/world/world.c](../../../src/world/world.c) (`world__turns_foldable` — the guard, its owner file); [src/world/core.c](../../../src/world/core.c) (the compaction precondition's third arm); [src/world/world_internal.h](../../../src/world/world_internal.h) (the declaration); [tests/test_world.c](../../../tests/test_world.c) (K2.16–K2.18); [scripts/mutation_baseline.sh](../../../scripts/mutation_baseline.sh) (M20)
- The stance it extends: ADR-0100 (the compaction guards: live machinery referencing the prefix refuses the fold — "the refusal is cheap, the reasoning about folded closures is not"); ADR-0104 (the promise arm: lifecycles fold whole); ADR-0114 (the turn whose base is the guarded reference; the epoch's world snapshot that makes floors at-or-below a base answerable)
- The validation it protects: Harris, Marlow, Peyton Jones & Herlihy, "Composable Memory Transactions", PPoPP'05 (validate against the version you read — a baseline the ledger can no longer serve is a baseline the validation can no longer mean)
- The campaign that drew the conjunction for two versions without pinning its reason: ADR-0101/0116 (I10 — the twins agreed the behavior was deterministic; this ADR's repro is what "deterministic but which one?" resolved to)
