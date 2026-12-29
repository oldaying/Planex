<!--
freshness: { owner: "oldaying", reviewed: "2026-12-29" }
-->

# ADR-0118: The consistency audit — the book's verification clause, executable

## Status

Proposed (2026-12-29)

## Context

The world-session design argument that commissioned this whole line carries its own falsifiability clause: the architecture is not proven by its mechanisms, but by a *check* — "对任意一轮，断言呈现画面中的每个对象都能按 id 在所呈现修订号的世界里找到，并且可用动作集等于该修订号下的计算结果" (the third edition's verification clause). Through v0.21.0 the first half of that clause became *satisfiable* — ADR-0117 put the ids into the tree — but nothing *executed* it: the projection is correct because the battery pins it once, not because the running system can re-ask the question on arbitrary states.

The gap is the difference between a mechanism and an instrument. A mechanism (resolve_objects) fills the picture; an instrument re-derives the picture's honesty from the ledger, independently, on demand — the same division as ADR-0107's certified checkpoint (the compaction law checked, not trusted) and the twin oracle (determinism asked, not assumed). Without the instrument, "the shown object IS the acted object" is a claim about the code; with it, it is a query the app — or the battery, or the campaign — can run against any state, including states where the app's own discipline failed.

The affordance half of the clause ("可用动作集等于该修订号下的计算结果") stays registered, not implemented: frames do not carry affordance data, so there is nothing to check against — the clause's second half becomes executable when a later leg puts affordances in the picture (if ever). The first half executes now.

## Decision

1. **`size_t world_frame_audit(const world *a)`** — the consistency audit over the LAST committed frame, two violation classes:
   - **Provenance**: the frame's own entry left the visible prefix (undo moved past it; the tail was truncated) — the ledger withdrew the picture's claim; report 1 for the whole picture. The picture is unclaimed: presenting it is presenting withdrawn history.
   - **Ghosts**: object nodes whose id does not resolve in the PRESENTED world (the visible present + the open turn's buffered acts) — erased, undone, or an aborted buffered create. The picture shows what the world no longer has; each ghost counts.
   - 0 = the picture is the world. Nonzero = re-frame before presenting. Plain nodes (the app's words) are not the world's to audit — `obj_id == 0` is skipped by design.

2. **The check is one-directional, by design.** Every object IN the picture must be in the world — the book's clause, exactly. The world moving on past the frame (new objects, moved fields) is not a violation: that is what the next frame is for; the trace/damage machinery (ADR-0108/0110) already measures it. The audit reports the picture's lies, not its age.

3. **The instrument joins every verification tier.** Battery: five laws (K5.8 quiet on a fresh picture; K5.9/K5.9b the ghost flagged, re-framing clears it; K5.10/K5.10b withdrawn provenance flagged, redo restores it — 195 → **200 laws**). Mutation: **M19** (the audit neutered — always 0; killed by K5.9: the instrument that exists to say "no" must not answer "yes") — 18 → **19 mutants**. Campaign: the twin audit agreement joins I10 (the ghosts and provenance are state the twins must agree on). Version **v0.21.1**.

## Essence Check

### Q1. Which essence axis does this decision affect?

The audit axis, wholly: the projection's honesty moves from pinned-in-isolation to checkable-on-any-state. The tradition is the one this session line descends from — Hutchins, Hollan & Norman, "Direct Manipulation Interfaces", *Human-Computer Interaction* 1(2), 1985: "the same object as both an input and output entity" is a claim about every state, not the tested ones; the audit is that claim re-asked at runtime. The repo's own precedent is ADR-0107 (the certified checkpoint: the compaction law checked, not trusted — this leg is that discipline pointed at the picture).

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: "is my frame still honest" becomes one function call instead of a code review question; the app's re-frame policy gets a machine answer ("nonzero") instead of a convention ("after every mutation — probably"); ghost bugs (showing erased/aborted things) surface at the boundary they occur, not in QA. Cost: one more query function to know — offset by it returning a count, not a structure (nothing to interpret).

### Q3. Is there a gap between the claim and the implementation?

The claim "the picture is the world or the audit says otherwise" is pinned in both directions: the quiet case (K5.8), the ghost flagged and cleared (K5.9/K5.9b), the provenance withdrawn and restored (K5.10/K5.10b), and the neutered-instrument mutant dies (M19). The honest residuals are stated: the check is one-directional (world-side additions are not violations — by design, stated in the header); the affordance half of the book's clause is not implemented (nothing in frames to check against — registered); and an app that never re-frames never gets the answer pushed at it (the audit is a query, not a callback — the same posture as every kernel instrument).

### Q4. What is the cost, and who can verify it?

One pass over the committed frame's nodes with one fold resolution each — the same order the serializer already pays; the campaign pays it after every op. Anyone verifies with `make test_world` (200 laws), `scripts/mutation_baseline.sh` (19/19), `make fuzz_world` (the twin audit agreement), and by hand: erase an object, do not re-frame, call `world_frame_audit`.

### Q5. What are the counterexamples?

An app wanting the audit to also say the frame is STALE (the world moved but nothing was erased): refused — staleness is the trace/damage machinery's office (ADR-0108/0110), and conflating "stale" with "lying" would drown the signal. An app wanting a callback (be told when nonzero): refused — the kernel's instruments answer queries; they do not interrupt. An app wanting the affordance half checked: nothing to check yet — registered, not smuggled.

## Verification

- `make test_world` — **200/200 laws** (K5.8, K5.9/K5.9b, K5.10/K5.10b new).
- `scripts/mutation_baseline.sh` — **19/19 killed** (M19: the audit neutered, killed by K5.9).
- `make fuzz_world` — 20,000 iterations, the twin audit agreement held after every op (the audit is state the twins must agree on: ghosts and provenance included).
- ASan+UBSan on the battery: clean.
- Gates: build-sync, doc-freshness, essence, deprecation, compression, links, sections, lifecycle, terms, orphans — all green.

## Consequences

### Positive

The book's verification clause executes on any state; ghost frames (the class of bug where a picture shows erased/aborted objects) are detectable at the boundary where they occur; withdrawn-provenance pictures (undo past the frame) are detectable before the app presents withdrawn history; the campaign now conjunction-covers the instrument itself.

### Negative

None material — one function, ~30 lines, no state.

### Neutral but real

The audit reads `trace.to` as the picture's claimed revision (the readout is the frame's own record); a future kernel that changes the trace's contract must carry this reading with it.

## Known issues

- **Issue**: one-directional check. **Why accepted**: the book's clause is one-directional; staleness has its own machinery; conflating the two would drown the signal. **Tracking**: none. **Mitigation**: the header states the scope in two sentences.
- **Issue**: the affordance half of the clause is unimplemented. **Why accepted**: frames carry no affordance data — there is nothing to check against; implementing the check before the data would be a tautology. **Tracking**: registered here. **Mitigation**: re-open when a leg puts affordances in the picture.

## Alternatives Considered

### The audit as a battery-only law (no public API)

What: pin the clause in tests, expose nothing. Why rejected: a pinned law checks the states the author imagined; an instrument answers on the states the app actually reaches — the whole difference between the battery and the twin oracle that ADR-0090 drew. The app needs the query (its re-frame policy wants a machine answer).

### The audit inside frame_end (refuse to end an inconsistent frame)

What: make frame_end assert consistency. Why rejected: the audit's finding is not an error — a ghost frame between an erase and a re-frame is a legitimate in-between state (K5.9 exists); refusing would make erase-breaks-frame a hard failure of a legal sequence. The instrument reports; the policy decides.

### Bidirectional freshness (also report world-side additions)

What: count objects in the presented world absent from the picture. Why rejected: after every mutation the answer would be nonzero — the check would say "stale" for exactly the frames the next frame_end already handles, adding noise where the damage/trace machinery already measures the delta precisely.

## Refutation Criteria

This decision is wrong if: (a) the audit ever reports 0 for a picture with a ghost or withdrawn provenance (evidence: any battery law or campaign iteration where a known-absent object reads present — then the instrument lies, and M19 surviving is the symptom); (b) the audit ever reports nonzero for a fresh, world-matching picture (evidence: K5.8 failing — then it cries wolf and gets ignored); or (c) the provenance reading of `trace.to` diverges from the frame's actual entry under any legal operation (evidence: any fuzz iteration where the twins disagree — I10 covers it).

## Regression Clause

If a successor reopens this decision, the invariants that survive: the audit reads the picture from the ledger (never from a cached verdict); ghosts and provenance are its two honest findings; plain nodes are not its business. A successor may add the affordance half when frames carry affordances, or a push-mode instrument (a flag the app sets); they may not make frame_end refuse on audit findings, or move the check to a second store.

## Paradigm Check

### P1. What problem does the system solve?

Coupling through a shared record; the audit re-derives the coupling's visibility — whether what is shown is what the record says — from the record alone.

### P2. What are the system's boundaries?

Unchanged: one query function, no state, no callbacks; the instrument ends at answering.

### P3. What are the system's primary abstractions?

The eight laws and the five faces unchanged; the audit is the verification instrument over K5, not a sixth face.

### P4. What is persistent, what is transient?

Nothing persists — the audit is recomputed from the ledger and the committed frame every call; it caches nothing (caching a verdict would be the second store).

### P5. Who may change what? (the permission model)

Unchanged; the audit changes nothing — it observes, by construction.

### P6. How does the system perceive itself?

By folding its ledger; the audit is the fold asked one more question — "does the picture still follow?" — and answering from entries, not memory.

### P7. Through what channel does a human perceive change?

The frame, unchanged; the audit is what the app's code asks before presenting one.

## CAVEATS

- "The audit is quiet" is TRUE for a picture whose objects resolve and whose entry is visible; it says NOTHING about staleness — a quiet-but-old frame is honest history, and the next frame is the app's to call.
- The provenance reading (`trace.to`) is a contract: the trace IS the last built frame's record; a future change to trace semantics must carry this ADR with it.
- The affordance half of the book's clause remains unimplemented by design (nothing to check against yet); citing this ADR as "the clause is executed" without that qualifier overreads it.

## HISTORY

- 2026-12-29: Proposed and landed in one batch (the consistency audit; v0.21.1). The first draft's audit walked the BUILDING tree instead of the committed frame array — which would have audited the frame being written rather than the one a state must answer against — caught when the ghost law (K5.9) needed the *last committed* picture and the sequencing refused to cooperate; the walk re-targeted to `frame_nodes` before any law was written around the wrong reading. The provenance class arrived with its own lesson: undo-past-the-frame is reported as ONE violation for the whole picture (not per node), because the ledger withdrew the claim itself — the picture is unclaimed history, not a collection of lies; conflating the two classes would make the count meaningless.

## References

- Code: [src/world/present.c](../../../src/world/present.c) (`world_frame_audit` — the two violation classes); [include/planex/world.h](../../../include/planex/world.h) (the declaration, the one-directional contract); [tests/test_world.c](../../../tests/test_world.c) (K5.8–K5.10b); [scripts/mutation_baseline.sh](../../../scripts/mutation_baseline.sh) (M19); [tests/fuzz_world.c](../../../tests/fuzz_world.c) (the twin audit agreement)
- The clause it executes: the third-edition design argument's verification clause ("对任意一轮，断言呈现画面中的每个对象都能按 id 在所呈现修订号的世界里找到" — the first half; the affordance half registered in Known Issues)
- The stance: Hutchins, Hollan & Norman, "Direct Manipulation Interfaces", *Human-Computer Interaction* 1(2), 1985 ("the same object as both an input and output entity" — a claim about every state; the audit is the claim re-asked at runtime)
- The precedent discipline: ADR-0107 (the certified checkpoint — the law checked, not trusted); ADR-0090 (the twin oracle — determinism asked, not assumed); ADR-0117 (the projection whose honesty this instrument re-derives)
