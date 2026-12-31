<!--
freshness: { owner: "oldaying", reviewed: "2026-12-31" }
-->

# ADR-0124: The staged write — composition as a turn

## Status

Proposed (2026-12-31)

## Context

The 2026-12-31 from-zero instrument redesign set leg B: input-method composition must become a first-class kernel capability. The survey's evidence (every platform grepped from a saved primary — Wayland's text-input-v3, Windows IMM, Android's InputConnection, Apple's NSTextInputClient, Chromium's TextInputClient, Qt's QInputMethodEvent): every platform models composition as provisional marked text plus committed text, updates are wholesale replacements, state is staged and applied atomically, the preedit must never touch the undo stack, and the caret must not move when the composition finishes. None of them generalize their transaction to the rest of the UI state — the world kernel already has one: K2's turn.

Without a staged write, the two claims the platform contracts force — "the preedit is visible" and "the preedit never enters history" — are mutually exclusive: a turn's buffered acts are invisible to the present until commit (the projection aside), and committing per keystroke pierces the ledger with dozens of acts and dozens of undo steps — exactly what Qt's documentation forbids.

## Decision

1. **`world_turn_stage(t, id, verb, fields_json)` joins K2's buffered face** ([src/world/world.c](../../../src/world/world.c)). A staged write is a provisional replacement of ONE object's fields: an input method's preedit, staged keystroke by keystroke, visible through the turn's PROVISIONAL world (`world_turn_get`, the projection) while the ledger stands still.

2. **Re-staging the same object REPLACES the earlier stage** — the buffered entry is replaced in place (verb and fields both; the position kept). A composition is ONE provisional state updated wholesale, never a history of keystrokes: at commit the staged object lands as exactly ONE `world.act` — one undo step. The preedit never touches the undo stack, because there is nothing in the stack to touch.

3. **The mixed forms refuse.** A staged write and a buffered act (or erase) on the same object cannot share a turn: neither order was chosen, so both sides refuse (`world_turn_stage` returns 0 when a buffered act exists for the object; `world_turn_act`/`world_turn_erase` return 0 when a staged write does).

4. **Availability is K4's, at stage time, against the PROVISIONAL state** — the same rule the buffered acts follow at buffer time. Staging reads the object: it joins the read-set, and a stale read refuses a staged commit exactly like an act's (conflicts listed, nothing applied; the actor's override commits it).

5. **The kernel refuses to know the input method exists.** The consumer's composition discipline — the text/selection/composing-region field convention the TYPES carry, the caret rules, finish-on-focus-loss — lives above the two ends the kernel provides (commit, abort). The position-boundary rule was deliberately NOT kernelized: checking field offsets would be a second grammar, the thing ADR-0108's payload-deserializer rejection already refused; the types own it (the cluster-boundary tightening is the redesign's leg C).

6. **Eleven battery laws pin it** (K2.21–K2.27): the stage lands and the present does not move; the re-stage replaces; the ledger stands still while the turn is open; the mixed forms refuse from both sides; the aborted composition never happened; a committed composition lands exactly ONE act (the last stage's fields); one undo step returns the pre-composition text; the stale read refuses; the override commits; the committed act rides the frame's change stream like any act. One fault scenario (three stages: replace, replace, an unread object — the read-set's growth arm included), three fault laws (a refused stage leaves the turn OPEN, the ledger byte-identical, the provisional state consistent with the stages that landed). The campaign draws the staged write under the twin oracle (sub-ops 7/8, invariant I14: the re-stage replaces, the twins agree). Mutant M47 (the re-stage appends instead of replacing) — killed.

7. **The census rows move, machine-paired** (check 8): Laws 269, Mutants 45, Campaign ops 24, invariants 14, Fault laws 44, Fault scenarios 31, Public functions 98. Version **v0.23.1**.

## Essence Check

### Q1. Which essence axis does this decision affect?

The conversation axis (K2): a gesture is a transaction — now including the gesture a text entry actually is, keystroke by keystroke under an input method. The axis was always about optimistic concurrency; composition is the same claim at typing cadence.

### Q2. Does it compress or increase human cognitive bandwidth?

Compression: one operation replaces the per-keystroke commit dance (open-turn, commit, undo-stack noise) with one provisional state the consumer replaces wholesale — the discipline every platform already documents, expressed as the kernel's own transaction. The consumer's mental model: stage what the IME says, commit when it commits, abort when it cancels.

### Q3. Is there a gap between the claim and the implementation?

The kernel half is pinned law by law. The residual is the consumer half (limitations A12): no XIM/Wayland/IMM/TSF/NSTextInputClient adapter feeds it, and the end-to-end with a live input method is unverifiable here. The battery drives the channel through a scripted fake-IME contract instead — the two ends, honestly tested, without pretending a bus exists.

### Q4. What is the cost, and who can verify it?

One buffered-entry flag and one entry point; the commit path is unchanged (a staged entry is one buffered act by the time commit walks). Anyone verifies with `make test_world fault_world`; the campaign draws it nightly. The adapters, when they land, pay a CI round-trip per platform — the win32 leg's standing cost.

### Q5. What are the counterexamples?

Two text fields composing simultaneously (one turn, one in-flight act — the single-turn rule A9 already registers) would show the single-turn constraint is a text-model limit; a platform `done` that requires commit-and-begin-atomically (R-B1 in the redesign) would demand chained turns. Both would fail laws loudly, not silently.

The figurehead: Harris, Marlow, Peyton Jones & Herlihy (PPoPP'05) — validate-before-install; the composition is just the newest passenger of that transaction, and it rides without a new seat.

## Verification

- `make test_world` — **269/269 laws** (K2.21–K2.27 new; the staged write's whole contract).
- `make fault_world` — **768/768 law evaluations over 574 runs**, both modes; the "turn stage" scenario held.
- `scripts/mutation_baseline.sh` — **45/45 killed** (M47 new: the re-stage that appends).
- `make fuzz_world` — 20,000 iterations, all fourteen invariants held (I14 new).
- `make check-coverage` — PASS at the unchanged floors (the staged write's own refusal arms covered by the scenario's unread-object stage).
- ASan+UBSan: battery, fault battery, campaign — clean.
- All gates green (build-sync, docs incl. the census's moved rows, essence, deprecation, compression, links, sections, lifecycle, adoption, freshness — the API reference names the 98th declaration).

## Consequences

### Positive

- Text entry under an input method is expressible in the kernel's own transaction: the thesis's "an act is an optimistic transaction" now includes typing.
- The preedit/undo contract every platform documents is pinned by law instead of re-derived per app.
- The mechanism is one flag on the existing buffer — no new commit path, no new entry kind.

### Negative

- One more buffered form to document (and one more refusal pair: the mixed forms).
- The campaign's turn op grew two sub-ops; the twin oracle pays a little per iteration.

### Neutral but real

- The staged entry keeps its position in the buffer (the re-stage does not move to the end) — a chosen rule, now a law.
- The field convention (text, selection, composing region) is the types' vocabulary; the kernel never reads it.

## Known issues

- **Issue**: the IME adapters do not exist. **Why accepted**: the consumer half is the registered next leg of the instrument redesign (A12); the kernel half is what the thesis owns.
- **Issue**: the position-boundary discipline is not enforced by the kernel. **Why accepted**: enforcing it means parsing field payloads — a second grammar, refused at ADR-0108. The types own it; the cluster-boundary tooling arrives with leg C.
- **Issue**: one turn, one composing object. **Why accepted**: the single-turn rule (A9) predates this leg and is unchanged; a real dual-composition workload would reopen it.

## Alternatives Considered

### Commit per keystroke
What: open a turn per preedit update and commit immediately. Why rejected: history pierced with dozens of acts, dozens of undo steps — Qt's own documentation forbids the preedit influencing the undo stack; the ledger would record noise, not acts.

### Merge all buffered acts per object at commit
What: generalize — every buffered act on one object folds into one act at commit. Why rejected: it changes every gesture's undo granularity (a 100-step drag becomes one step), a change to ADR-0114's decision that this leg has no mandate to make. The merge is confined to the EXPLICIT staged form.

### Application-side buffering
What: the app buffers the composition outside the turn. Why rejected: the screen would show something the world does not hold — "the shown object IS the acted object" gains an exception; the projection law (K5) exists to refuse exactly that.

### The kernel-side position grammar
What: validate sel/comp offsets at the gate. Why rejected: a second grammar inside the kernel (the payload deserializer ADR-0108 already refused); the types already own the field vocabulary.

## Refutation Criteria

This decision is wrong if: (a) a committed composition lands more than one act, or one undo step fails to restore the pre-composition state — the transaction is lying about its granularity; (b) the re-stage appends — the composition became a history of keystrokes; (c) a real platform `done` cannot be expressed without observing an intermediate state that violates the platform's own apply-order — the two ends are insufficient; (d) a dual-composition workload appears and the single-turn rule blocks it — the constraint is the wrong shape for text.

## Regression Clause

If a successor reopens this decision, the invariants that survive: a staged write never moves the ledger while the turn is open; the re-stage replaces; one object, one act, one undo step; the mixed forms refuse. What may be reopened: the position of the replaced entry, the single-turn rule under dual composition, and the adapter half.

## Paradigm Check

### P1. What problem does the system solve?
The ledger that records acts a human means — now including the half-formed act an input method is still shaping.

### P2. What are the system's boundaries?
The kernel stops at the two ends; the input method, its bus, its candidate window, its focus policy are consumers.

### P3. What are the system's primary abstractions?
Unchanged: the turn is the turn. The staged write is one more thing a turn can hold.

### P4. What is persistent, what is transient?
The committed composition is persistent (one act); the preedit is transient (the turn's provisional world, never the ledger).

### P5. Who may change what?
The kernel owns the staged write's discipline; the types own the field vocabulary; the adapter consumer owns the platform contract.

### P6. How does the system perceive itself?
The turn's read-set still proves the base unchanged — staging is reading, and a stale base refuses the composition like any act.

### P7. Through what channel does a human perceive change?
The provisional world (what the projection shows while the turn is open) — the preedit is visible because K5 already presents the turn's buffered state; nothing new was built for that half.

## CAVEATS

- The staged entry's verb is the LAST stage's verb (a stage call is a complete provisional state: verb and fields together).
- The re-stage keeps the entry's original position in the buffer — a chosen rule, pinned by the one-act law.
- The fault scenario's law states the CONTRACT (which stages reported landing), not an inference about which one refused — the first draft got that wrong and the battery corrected it.
- What a live input method actually does remains unverified until the adapters land; the scripted fake-IME contract tests the kernel's two ends only.

## HISTORY

- 2026-12-31: Proposed and landed in one batch (the staged write; v0.23.1). The instrument's scars: the fault scenario's first law asserted the wrong contract (a refused stage does NOT poison the turn — the next one may land; rewritten to the contract, not the inference), and the coverage union caught the read-set growth arm unvisited until the scenario stopped pre-reading its object.

## References

- Code: [src/world/world.c](../../../src/world/world.c) (`world_turn_stage`, the mixed-form refusals); [include/planex/world.h](../../../include/planex/world.h) (the declaration and its contract); [tests/test_world.c](../../../tests/test_world.c) (K2.21–K2.27); [tests/fault_world.c](../../../tests/fault_world.c) (the "turn stage" scenario); [tests/fuzz_world.c](../../../tests/fuzz_world.c) (sub-ops 7/8, I14).
- The charter: [docs/reference/testing.md](../../../docs/reference/testing.md) — the census's moved rows.
- The redesign: the 2026-12-31 from-zero instrument survey (Wayland text-input-unstable-v3's staged-and-atomic `done`; Windows IMM's cancellation rule; Android's `setComposingText`/`finishComposingText`; Apple's `NSTextInputClient`; Chromium's `TextInputClient`; Qt's `QInputMethodEvent` undo rules — every quote grepped from a saved primary in the workspace's instrument research).
- The tradition: T. Harris, S. Marlow, S. Peyton Jones, M. Herlihy, "Composable Memory Transactions", PPoPP'05 — validate-before-install; the composition rides the transaction the kernel already had.
