<!--
freshness: { owner: "first-principles-derivation", reviewed: "2026-12-02" }
-->

# ADR-0029: px_redo — close the intent-as-value round-trip

## Status

**Proposed** — Date: 2026-12-02

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-02

## When to use this decision

This decision applies to any code path that calls `px_undo()` and may
subsequently need to reverse that undo. It is the second half of the
intent-as-value round-trip whose first half (`px_undo`, ADR-0002) landed
in v0.3. It applies whenever the "intent is a value, enables undo/redo/
replay" claim in `planex.h` line 432 is invoked against a real caller.

## When NOT to use this decision

Do not apply this decision to cross-closure replay (an AI agent sending
an intent from closure A to closure B) — that path uses
`px_closure_replay(c, intent)` directly and is unaffected by the redo
stack. Do not apply it to `px_loop` replay (audit/replay of trigger→
perception sequences for testing) — that is the feedback-abstraction
replay, not the undo-abstraction redo, and the two are deliberately
distinct (see ADR-0008).

## Context

`planex.h` line 431-432 states the project's central design lever:

> Intent is a *value*, not a callback — this enables undo/redo,
> replay, AI-agent driving, and time travel.

The undo half landed in v0.3 (`src/undo.c`, ADR-0002): `px_undo_record`
snapshots only the Estimates reachable via `PX_REL_TRIGGERS` from the
triggering Closure (the minimal-snapshot proof that Relation is
necessary), and `px_undo` restores the last snapshot.

The redo half was **not** shipped. The header's own comment
(`planex.h` lines 509-514) sketched the pattern a caller would have to
re-implement each time:

```
   1. px_closure_trigger(c, &payload, sizeof(payload));  // apply
   2. px_intent captured = px_closure_last_intent(c);     // capture
   3. px_undo();                                          // revert
   4. px_closure_replay(c, captured);                      // redo
```

This sketch has three problems that make it unsuitable as the shipped
form of the claim:

1. **It pollutes undo history.** `px_closure_replay` calls
   `px_closure_trigger`, which calls `px_undo_record` when undo is
   enabled. So step 4 pushes a *new* undo snapshot — the redo is
   recorded as if it were a fresh user action. A subsequent `px_undo`
   undoes the redo, but the counts are wrong and the round-trip is not
   a clean shuttle.
2. **It requires the caller to manage a redo stack by hand.** Every
   caller that wants redo must capture `last_intent`, store it, decide
   when to replay vs. not, and clear the stash on new actions. This is
   exactly the kind of per-app re-implementation the seven abstractions
   exist to eliminate.
3. **It makes the round-trip untestable as a unit.** There is no
   in-tree test that asserts undo→redo→undo returns to the same state,
   because the mechanism to do so does not exist as an API.

[limitations.md](../../concepts/state/limitations.md) L4 records this
gap explicitly: "`px_replay()` and `px_redo()` remain unimplemented ...
Users looking for full 'undo/redo round-trip' or 'intent stream replay'
still need to wait for the follow-up."

This ADR closes the redo half. (The `px_replay` half — intent-stream
replay across closures — remains open and is NOT claimed by this ADR;
see CAVEATS.)

## Decision

Ship `px_redo()` and `px_redo_count()` as first-class undo-abstraction
API, implemented as a parallel redo stack in `src/undo.c`. The redo
stack is a pure stack shuttle of the existing `px_undo_snapshot` type —
no new record format, no new allocation strategy, no graph query at
redo time.

Three semantics, each load-bearing:

1. **`px_undo()` moves its snapshot onto the redo stack instead of
   freeing it.** Before restoring, it captures the *current* values of
   the same Estimates into a redo record (the symmetric image of the
   undo snapshot: undo holds "value before the action", redo holds
   "value before the undo" = "value the action produced"). Allocation
   failure of the redo record is non-fatal — the undo still restores,
   only the redo half of the round-trip is lost.

2. **`px_redo()` pops the redo stack, captures the current values back
   onto the undo stack, then restores the redo snapshot's values.** It
   does **NOT** call `px_undo_record`. This is the asymmetry that makes
   redo a true round-trip rather than a re-trigger: redo requires no
   bound graph (the snapshot already carries its target list) and does
   not pollute undo history.

3. **`px_undo_record` (i.e. any new Closure trigger) clears the redo
   stack.** Standard editor semantics: after the user undoes A→B→C
   back to A, then performs a new action D, the redo path to B and C
   is gone — the user took a different branch. This clear happens only
   on a successful push (n > 0), so a no-op trigger does not silently
   erase a valid redo branch.

`px_undo_clear()` clears both stacks together — a stale redo branch
pointing at Estimates whose values have since moved would be a latent
bug source.

## Essence Check (mandatory for abstraction-affecting decisions)

### Q1. Which essence axis does this decision affect?

- [x] Intent space (user → machine direction)

The undo/redo round-trip is the intent-as-value claim made operational.
Redo is the reverse-direction half of the same intent value: undo
retracts an intent, redo re-asserts it. This is squarely the intent
space.

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions (cognitive bandwidth reduced):**
- Callers no longer re-implement the redo pattern per app. One API,
  one semantic, tested in-tree. The "intent is a value, enables
  undo/redo" claim becomes a call site, not a homework assignment.
- The round-trip is now unit-testable. `test_redo_basic_round_trip`
  asserts undo→redo→undo returns to the same state in 6 lines; before,
  no such assertion was possible because the mechanism did not exist.

**Increases (cognitive bandwidth added):**
- A second stack (`g_redo_stack`) and a second counter
  (`g_redo_count`) enter the mental model. Callers who inspect undo
  state must now reason about redo state too. Mitigated by the
  symmetric design (same struct, same lifecycle, clear together).

**Net assessment:** Compresses. The per-app redo re-implementation
was strictly more cognitive load than one symmetric stack pair.

### Q3. Is there a gap between the claim and the implementation?

- **Claim** (planex.h line 431-432): "Intent is a value, not a
  callback — this enables undo/redo, replay, AI-agent driving, and
  time travel."
- **Implementation** (before this ADR): undo shipped; redo was a
  comment sketch the caller re-implemented; replay shipped
  (`px_closure_replay`); AI-agent driving and time travel unaddressed.
- **Gap** (before): the "redo" word in the claim was unimplemented as
  API. **After this ADR: the redo word is implemented and tested.**
  The "replay" word was already implemented. "AI-agent driving" and
  "time travel" remain aspirational and are NOT claimed by this ADR.

**Post-ADR state:** Claim ≥ Implementation for the undo/redo/replay
subset of the claim. The remaining two words (AI-agent driving, time
travel) stay explicitly future work.

### Q4. What is the cost, and who can verify it?

- **Cost:** Each undo now allocates a redo snapshot (one `calloc` for
  the struct, one `calloc` for the entries array, plus the per-entry
  value/confidence capture). Memory footprint of an undo step roughly
  doubles while the redo branch is live (the snapshot exists on both
  stacks during the undo→redo window). The redo branch is freed on
  the next new action, so the steady-state cost is zero — only
  during active undo/redo navigation does the doubled footprint apply.
- **Who can verify:** Any caller running an undo-heavy workload under
  a memory profiler.
- **Verification scenario:** Trigger 1000 closures with undo enabled,
  undo all 1000, measure peak RSS. Compare against the same workload
  with redo disabled (the pre-ADR build). The delta is the cost. The
  ADR's claim is that this delta is ≤ 2× the per-snapshot footprint
  and zero in steady state (after a new action clears the redo
  branch). If a profiler shows the redo branch NOT being freed on a
  new action, that is a bug, not a cost — file it.

### Q5. What are the counterexamples?

- **Counterexample 1 — cross-closure replay.** An AI agent captures
  an intent from closure A and replays it on closure B. This is
  `px_closure_replay` territory, not `px_redo`. Redo is same-closure,
  same-snapshot; cross-closure is the caller's responsibility.
- **Counterexample 2 — branching undo (multiple futures).** Some
  editors (Emacs undo, vim's undotree) keep a tree of undo branches
  so the user can navigate to any past state, not just the linear
  redo. `px_redo` is linear — one redo branch, discarded on new
  action. A tree-undo would be a separate ADR and a separate data
  structure; this ADR does not preclude it but does not provide it.
- **Counterexample 3 — Estimates freed mid-round-trip.** If an
  Estimate in a snapshot is freed between `px_undo` and `px_redo`,
  `px_redo` skips it (the `px__estimate_is_live` registry check).
  The redo restores the surviving Estimates; the freed one is
  silently dropped. This matches the undo safety fix (2026-10 audit)
  and is documented in `undo.c`, but a caller expecting exact-count
  round-trip through a freeing window will see fewer restorations.

**Scope statement:** This decision applies to same-closure, linear
undo/redo of Estimate state via the TRIGGERS relation. It does NOT
apply to cross-closure replay, branching undo trees, or replay of
Estimates freed mid-round-trip (those are skipped, not restored).

## Refutation Criteria (mandatory for ADR-0024 and later)

This decision is wrong if a subsequent leak-budget audit shows the
redo stack introducing an L2 semantic leak — the place that shows up
is `scripts/compression_metric.sh` and the
`docs/concepts/canonical/leak-budgets.md` census. Specifically: if a
caller can observe that `px_redo` re-triggered `px_undo_record` (i.e.
redo polluted undo history), or that a new action did NOT clear the
redo branch (i.e. the discard semantics silently broke), the ADR is
refuted and must be superseded. The 6 tests in
`tests/test_core.c` under `[Redo / round-trip]` are the executable
form of these criteria; a regression that flips any of them is the
observable refutation. The ADR that replaces this one must cite the
failing test and the audit run.

A second refutation path: if the Q4 cost claim (redo branch freed on
new action, steady-state zero) is measured false by a profiler — i.e.
the redo branch leaks — the ADR's cost model is refuted even if no
semantic leak is found. The verification scenario is the 1000-trigger
RSS comparison named in Q4.

## Regression Clause (mandatory for ADR-0024 and later)

If a successor supersedes this ADR (e.g. to introduce branching undo,
or to merge undo/redo into a single time-travel abstraction), the
following must NOT silently return:

- **The round-trip closure.** A successor must preserve a tested
  undo→redo→undo path that returns to the same state. It may
  re-implement the mechanism (tree, log, CRDT) but may not drop the
  round-trip test — `test_redo_basic_round_trip` survives as a
  behavioral contract even if its internals change.
- **The no-pollution invariant.** A successor's redo must not call
  `px_undo_record` (or its successor's equivalent) — redo that
  pollutes undo history is the bug this ADR fixed, and a successor
  that re-introduces it inherits the bug.

What MAY survive only as a documented special case: the linear,
single-branch redo semantics. A tree-undo successor may demote linear
redo to "the degenerate single-branch case of the tree", but must
document the demotion rather than delete the linear path silently.

## Alternatives Considered

### Alternative 1: Leave redo as a comment sketch (status quo)

- **What:** Do not ship `px_redo`. Keep the `planex.h` lines 509-514
  pattern as the documented way to redo; every caller re-implements.
- **Why rejected:** The claim "intent is a value, enables undo/redo"
  is on the README's first page. Shipping half of it and asking
  callers to hand-roll the other half is exactly the kind of
  claim-implementation gap limitations.md L4 exists to surface. The
  gap was already documented; this ADR closes it.

### Alternative 2: Implement redo via `px_closure_replay`

- **What:** `px_redo()` captures `last_intent` at undo time, then on
  redo calls `px_closure_replay(c, captured)`.
- **Why rejected:** `px_closure_replay` calls `px_closure_trigger`,
  which calls `px_undo_record` when undo is enabled — redo would
  pollute undo history (Q1 of the problem analysis above). Disabling
  undo recording around the replay would work but would require a
  thread-local flag, break the "undo is a global toggle" contract,
  and still allocate a fresh snapshot that the redo path does not
  need. The stack-shuttle design avoids all of this by reusing the
  existing snapshot.

### Alternative 3: A single time-travel abstraction (undo + redo + replay + branch)

- **What:** Defer redo until a unified time-travel abstraction
  (branching undo, intent-stream replay, AI-agent driving) can be
  designed as one.
- **Why rejected:** This is the perfect-enemy-of-good trap the
  Path-C lineage (path-C-lineage.md) names as failure mode three
  ("theory ambition without engineering evidence"). The redo half
  is mechanically simple (a stack shuttle), immediately useful, and
  closes a documented gap. The unified time-travel abstraction
  remains open as future work without blocking this incremental
  win. ADR-0011 (essence-justified abstraction exempts rule of
  three) is the doctrinal permission for this incrementalism: redo
  is not a new abstraction, it is the closing of an existing
  abstraction's claim.

## CAVEATS

- **This ADR does NOT ship `px_replay()`.** The intent-stream replay
  (re-feeding a captured intent sequence through a closure, possibly
  cross-closure) remains open. limitations.md L4 names both `px_replay`
  and `px_redo`; this ADR closes only `px_redo`. The `px_replay` half
  is a separate decision with separate semantics (it is about
  re-running intents, not about reversing undos).
- **Redo is linear, not branching.** A new action after undos
  discards the redo branch. Callers wanting vim-style undotree must
  build it on top (capture intents, manage their own branch index);
  the framework provides the single-branch round-trip only.
- **Redo skips freed Estimates.** If an Estimate in a snapshot is
  freed between undo and redo, `px_redo` skips it (registry-checked,
  same as undo's safety fix). The redo restores the surviving
  Estimates; the count may be less than the original snapshot's.
  This is documented behavior, not a bug.
- **The redo stack is global, like the undo stack.** Planex is
  single-app single-threaded (undo.c THREAD SAFETY comment). A
  future multi-threaded Planex would need mutexes around both
  stacks; this ADR does not add threading that the rest of the
  module does not have.
- **No ABI stability claim.** Per NG-4 and versioning.md, pre-v1.0
  API can break in minor versions. `px_redo` / `px_redo_count` are
  added in the v0.9 window; their signatures are stable within v0.9
  but not promised across v0.x minor bumps.

## Consequences

### Positive
- The "intent is a value, enables undo/redo" claim is now fully
  implemented and tested, not half-shipped.
- limitations.md L4's redo half can be marked RESOLVED (the `px_replay`
  half remains open).
- The round-trip is unit-testable: 6 new tests in test_core.c pin
  basic round-trip, chain, discard-on-new-action, empty-stack no-op,
  clear-both-stacks, and no-graph-at-redo-time.
- The design is a pure stack shuttle of the existing snapshot type —
  no new allocation strategy, no new graph query, no new abstraction.
  The admission bar of ADR-0011 (essence-justified abstraction) is
  not triggered because no new abstraction is introduced.

### Negative
- Memory footprint of an undo step roughly doubles while the redo
  branch is live (see Q4). Steady-state cost is zero after a new
  action clears the branch.
- A second global stack and counter enter the module's state. The
  symmetry (same struct, clear together) mitigates the cognitive
  cost, but it is a real addition.
- Callers who relied on `px_undo` *freeing* the snapshot (none in
  tree, but hypothetically an out-of-tree caller that held a pointer
  into the snapshot) would see a use-after-free. The snapshot is an
  internal type not exposed in the header, so this is theoretical.

### Neutral
- The `px_undo_snapshot` type is reused for redo. A future branching
  undo would likely introduce a new type, but that is this ADR's
  successor's problem, not this ADR's.

## Known issues

- None at this time. Track follow-ups here once identified.

## HISTORY

- 2026-12-02: Proposed. Implementation in `src/undo.c` (redo stack +
  `px_redo` / `px_redo_count`), header in `include/planex/planex.h`
  (undo/redo section rewritten), tests in `tests/test_core.c`
  (6 new tests under `[Redo / round-trip]`). All 7 existing test
  suites pass with zero regression; 45/45 in test_core (was 39/39).

## References

- ADR-0029 (this document)
- docs/decisions/TEMPLATE.md
