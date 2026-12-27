<!--
freshness: { owner: "oldaying", reviewed: "2026-12-03" }
-->

# ADR-0029: Redo is the undo graph's reverse stack — the P20 re-verdict

> Filed under `decisions/proposed/` per the lifecycle. Essence Check included: this decision touches the Closure/undo semantics.

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is **Proposed**. Upon acceptance, the status becomes **Accepted** and the file moves from `decisions/proposed/` to `decisions/accepted/`. The current authoritative status is in the `## HISTORY` log and the lifecycle subdirectory under which the file is filed.

Date: 2026-12-03

## When to use this decision

This decision applies to any code path that implements or consumes the undo/redo machinery (`src/undo.c`, the `px_undo*` / `px_redo*` API surface, and the corpus P20 verdict). It governs how redo is derived (snapshot restoration, not re-execution) and how the two stacks compose (linear history).

## When NOT to use this decision

Do not apply this decision to time travel (P21: jump to an arbitrary point) or branching history (P22: fork) — those need a history structure, not a second stack, and remain forced/cannot on the corpus. Do not apply it to loop-level `px_replay` (the intent-stream replay API): replay is re-execution by design, redo is state restoration — the two are deliberately not merged.

## Status

Proposed

## Context

The corpus's P20 row has said since v0.5: "Planex has undo but NOT redo — needs reverse stack" (grounded in limitations L4). L4's own text called redo "trivially implementable on top of the existing `px_undo_record` snapshot infrastructure" — an honest claim that stayed unimplemented through v0.8. The 2026-12 essence cross-check named this the fourth-highest-impact deviation: single-sided reversibility completes only half of the direct-manipulation contract (Shneiderman 1983: "rapid, incremental, reversible actions"; IEEE Computer 16(8), pp. 57-69) and breaks the Star pairing of UNDO/AGAIN as universal commands (Smith, Irby, Kimball, Verplank & Harslem, "Designing the Star User Interface", BYTE, April 1982).

The design constraint comes from what undo already is: `px_undo_record` snapshots only the Estimates reachable from the triggering Closure via `PX_REL_TRIGGERS` edges — the scoped, graph-derived snapshot that simultaneously proves Relation's necessity (ADR-0002). Any redo that re-triggers closures instead of restoring snapshots would re-execute application actions (side effects, async work) — semantically a different operation, already covered by `px_closure_replay`. The missing half is not re-execution; it is the mirror restoration.

## Essence Check

1. **Which essence axis does this serve?** User sovereignty over the loop (E6 in the audit framework; ISO 9241-110:2020 "controllability", §7.4 — the operator can reverse the effects of an action). Reversibility is one of the direct-manipulation criteria from Shneiderman (1983), and in Norman's own terms the machine-side half of the action loop must keep the evaluation stage reversible: Norman (1986), "Cognitive Engineering", in *User Centered System Design*, Lawrence Erlbaum Associates, pp. 31-61 — the seven-stage model this project's Closure is built on — treats "undoing" as the recovery path that keeps the gulf of evaluation traversable when evaluation fails. A one-way undo door is half a commitment.
2. **What is the minimal mechanism?** A second stack plus one capture-on-pop step. No new abstraction, no new relation kind, no change to what `px_undo_record` snapshots — redo reuses the snapshot discipline wholesale.
3. **What does it NOT add?** No new abstraction: the corpus's abstraction set is untouched (P20 moves within the existing set). No branching: linear history is kept deliberately (the redo branch dies on any new action — the simpler discipline; branching is P22, a different pattern with a different cost).
4. **How is it falsifiable?** `tests/test_redo.c` r1-r8 pin the toggle (undo∘redo = id in both orders), the linear-history invalidation, multi-entry atomicity, and the freed-Estimate lifetime path. The corpus invariant (40/22/6) recomputes in CI.
5. **Scope boundary?** Estimates only — the same scope undo has. A redo of non-Estimate effects (window moves, external I/O) is out of scope and remains undo's documented residual, not extended here.

## Decision

Redo ships as the undo mechanism read backward (`src/undo.c`):

1. `px_undo()` captures the CURRENT values of the entries it is about to restore (live-filtered via `px__estimate_is_live`) onto a redo stack, then restores — the capture happens BEFORE the restore, which is what makes undo/redo a toggle.
2. `px_redo()` is the exact mirror: it pops the redo stack, re-captures the state it is about to overwrite back onto the undo stack, then restores. Undo and redo toggle indefinitely without re-running any closure action — state restoration, never re-execution.
3. A new `px_undo_record` invalidates the redo stack: history is linear (restoring a dead branch would teleport state to a point no causal record reaches).
4. `px_redo_count()` / `px_redo_clear()` mirror the undo queries; `px_undo_clear()` clears both stacks.
5. Both restore paths are live-filtered — the 2026-10 audit fix's record-time discipline, extended to the restore path: an Estimate freed mid-history drops out instead of being restored through.
6. Corpus P20 re-scored ⚠️→✅ (distribution 40/22/6); the corpus and `tests/test_completeness.c` update in the same commit, per the closing rule. Evidence: `tests/test_redo.c` + `examples/undo_via_graph.c` tests 8-9.

## Consequences

### Positive

- Reversibility is symmetric: undo, redo, and the toggle are all first-class, tested, and documented (L4 advances to MOSTLY RESOLVED).
- The Star UNDO/AGAIN pairing and the direct-manipulation reversibility criterion are no longer half-true of the library.
- The redo path inherits and hardens the undo safety discipline (live-filtered restores — r8 pins a case the undo path had only as a documented residual).

### Negative

- Memory: peak snapshot memory doubles in the worst case (a redo stack as deep as the undo stack was). The same order as undo itself; no new allocation pattern.
- API surface grows by three functions (`px_redo`, `px_redo_count`, `px_redo_clear`) — the leak-budget ledger gains three rows to keep honest.
- Linear history means an undo followed by a new action silently discards the redo branch; users of tree-shaped editors (Emacs undo-tree, git) may expect branch preservation. P22 remains the honest answer for that expectation.

## Alternatives Considered

### Alternative A — redo as re-execution (`px_closure_replay` the captured intent)

The planex.h doc block already sketches "undo → replay = redo". Rejected as the redo semantics: replay re-RUNS the action (side effects, async, non-idempotent actions all re-fire), which is a different operation with a different contract — replay stays what it is (the ADR-0003 no-AI-integration-adjacent "drive the closure" surface), and redo stays pure state restoration. Merging them would make undo's guarantee depend on action idempotence — a leak of the worst kind.

### Alternative B — a persistent history structure (undo-tree / intent log, closing P21/P22 too)

A real history tree would close time travel (P21) and branching (P22) in one move. Rejected for now: it changes the storage model (log/journal instead of snapshot stacks), forfeits the "trivially implementable" scope, and P22's corpus row already names the missing precondition (no fork abstraction, no multi-writer). The reverse stack is the honest minimal step; the tree is a future decision with its own ADR when its time comes.

### Alternative C — no redo (declare it a non-goal)

Honest but wrong: unlike the desktop metaphor (NG-5, a declared position), one-sided reversibility is a gap the project's own corpus calls "forced" and its own limitations call "trivially implementable" — a non-goal record would contradict both.

## Refutation Criteria

This decision is refuted if any of the following is demonstrated:

1. A P20-shaped case (undo, then new action, then redo) where `px_redo()` restores state that the causal record does not reach — i.e. the linear-history rule fails.
2. Any `px_redo()`/`px_undo()` sequence that re-executes a closure action (observable via the action callback's side effects) — redo must be pure state restoration.
3. A crash or sanitizer report from the freed-Estimate path (r8) — the live filter must hold on both restore paths.
4. The corpus and test distributions disagree after this commit — the same-commit rule is machine-checked by `check_doc_freshness.sh` now.

## Regression Clause

Successors inheriting this decision must keep: (a) redo as snapshot restoration, never re-execution; (b) linear history (new action kills the redo branch) unless a successor ADR explicitly admits branching and re-scores P22; (c) live-filtered restores on both paths; (d) the corpus/test same-commit rule for any further re-verdict. A successor that wants replay-based redo must first refute Alternative A's rejection (the idempotence leak argument).

## CAVEATS

- This does NOT close L4 entirely: loop-level `px_replay` (intent-stream replay) remains open.
- Non-Estimate effects remain outside undo/redo's scope (the long-standing residual, unchanged here).
- The redo stack is process-global like the undo stack — single-threaded single-app, same as everything else in the library.

## Known issues

- Peak snapshot memory doubles in the worst case (undo stack + a redo stack as deep); the same allocation pattern as undo, but twice. Not yet measured on a realistic app — the E-series residency leg is the instrument when it matters.
- The linear-history choice (redo dies on new action) is a known UX expectation mismatch for users of tree-shaped undo systems (Emacs undo-tree, git); recorded as a deliberate scope decision (P22 stays honestly cannot) rather than an oversight.
- `px_redo_count` reports stack depth, not restorability: entries freed mid-history drop out live-filtered, so a redone step can restore fewer Estimates than the count suggests (r8 demonstrates the drop-out).

## HISTORY

- 2026-12-03: Proposed. Code + tests + corpus re-score + docs land together (changelog [Unreleased], v0.9 line).

## References

- Code: [`src/undo.c` ↔ retired at 32d520f](https://github.com/oldaying/Planex/blob/32d520f/src/undo.c) (reverse stack), `include/planex/planex.h` (`../../../include/planex/planex.h`, in the archive tag) (undo section), `tests/test_redo.c` (`../../../tests/test_redo.c`, in the archive tag), `examples/undo_via_graph.c` (`../../../examples/undo_via_graph.c`, in the archive tag) (tests 8-9)
- Corpus: P20 (re-scored), P21/P22 (out of scope, unchanged); `docs/reference/ui-pattern-corpus.md` closing rule
- ADRs: [ADR-0002](../accepted/ADR-0002-relation-necessity-pending-undo.md) (Relation necessity via undo), [ADR-0017](../accepted/ADR-0017-intent-compilation-promotion.md) (intent-as-value consequences), [ADR-0024](../validated/ADR-0024-adr-four-column-discipline.md) (four-column discipline this ADR follows)
- Limitations: [L4](../../concepts/state/limitations.md)
- External prior art: Norman (1986), "Cognitive Engineering", in *User Centered System Design*, Lawrence Erlbaum Associates; Shneiderman (1983), "Direct Manipulation: A Step Beyond Programming Languages", IEEE Computer 16(8); Smith, Irby, Kimball, Verplank & Harslem (1982), "Designing the Star User Interface", BYTE; ISO 9241-110:2020 §7.4 (controllability)
