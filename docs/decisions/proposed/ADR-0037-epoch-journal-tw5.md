<!--
Document freshness — every ADR carries this metadata block (research basis:
Software Engineering at Google Ch. 10 "Documentation", the freshness:{owner,
reviewed} pattern). CI (planned: see doc-organization.md Part IX, Principle 13)
flags ADRs whose reviewed: date is older than 12 months for re-review.
-->
<!--
freshness: { owner: "oldaying", reviewed: "2026-12-06" }
-->

# ADR-0037: The epoch journal — the turn = epoch read path, measured (the T-W5 landing in conv/)

> Filed under `decisions/proposed/` per the lifecycle. Essence Check and
> Paradigm Check included: this decision registers an instrument extension
> inside `conv/` (ADR-0035's quarantine discipline unchanged — not wired into
> the root build or CI). The research records behind it are the
> [2026-12-06 web excavation](../../research/2026-12-06-paradigm-web-excavation.md)
> (T-W5's registration) and the
> [2026-12-06 impact survey](../../research/2026-12-06-paradigm-impact-survey.md)
> (the coordinate system this ADR's Paradigm Check answers, and reallocation 3
> this landing is the first measured instance of).

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-06

## When to use this decision

This decision applies to `conv/`'s read path (`cnv_value_at`), its
measurement surface (the work counters, the epoch journals), and the epoch
suite (`conv/tests/test_cnv_epoch.c`). Anyone evaluating the T-W series,
the turn = epoch claim, the derivation track's read economics, or
ADR-0035's Known issues (the O(n_log) `cnv_value_at` entry) applies this
ADR.

## When NOT to use this decision

This decision does NOT govern the shipping API (`px_estimate_set`
notification semantics are untouched), the derivation track's own fold
discipline (`slice/`, `v5/` — per-query folds are that track's form, and
ADR-0026's extend-never-alter discipline stands), or T-W1–T-W4/T-W6–T-W7
(each is its own registered next step; this ADR lands T-W5 only). It is
not authorization to wire `conv/` into the root build — ADR-0035's
quarantine and promotion criteria govern unchanged.

## Status

Proposed

## Context

- **The registered defect.** ADR-0035's Known issues record, verbatim:
  `cnv_value_at` is a backward scan over the log (O(n_log); fine at
  instrument scale, a fold or per-word journal would be the library-grade
  form — the v5 pattern). The web excavation then registered **T-W5** as
  a falsifiable next step: *turn = epoch; per-turn recompute O(turn
  delta), latency independent of log length — the measured form of the
  known O(n_log) `cnv_value_at` issue; falsifier: measured latency
  growing with the log* — arming the derivation track.
- **The form the lineage supplies.** Differential dataflow's
  arrangement (McSherry et al., "Differential Dataflow," CIDR 2013 —
  per-key traces maintained at epoch boundaries, so point reads do
  not replay the trace) is the systems-theoretic shape of T-W5's
  claim; the functional-reactive line ADR-0035 already registers
  (Elliott & Hudak's FRP as the tradition's founding form; Cooper &
  Krishnamurthi's FrTime, PLDI 2004; Acar et al., POPL 2002; Hammer
  et al.'s Adapton, PLDI 2014; Mokhov et al.'s build systems, ICFP
  2018) supplies the change-driven maintenance half. conv/'s turn is
  already the epoch boundary — what was missing is the arrangement
  and the measurement.
- **The constraint.** The zero-dependency discipline: no allocation, no
  wall-clock timing, integer-only, deterministic replay. A latency claim
  inside this instrument must therefore be proxied by COUNTED work
  (comparisons, visited entries, derive calls) — which is stronger for
  falsification anyway: counts are exact and replayable, timings are
  flaky.

## Decision

1. `conv/` (v0.2.0-conv) gains **per-word epoch journals**: each word
   carries its own committed-change timeline — one `(turn, value)` entry
   per change, appended in the instant cycle's log phase, in lockstep with
   the global log. The journal never outruns the record: when the log's
   arena closes, the journals close with it (the two read paths stay in
   agreement in every regime). Overflow drops the OLDEST entry (bounded
   `memmove`, never allocation) and counts the drop; queries at or before
   the dropped horizon fall back to the scan path.
2. **T4 (read-path independence).** `cnv_value_at` answers from the
   word's OWN journal by binary search — never by scanning the global
   log, except the declared horizon fallback. Per-query work is bounded
   by the word's own journal depth (at most `floor(log2(CNV_MAX_JLOG)) +
   1` comparisons — 7 at instrument scale), independent of the GLOBAL
   log length. The degenerate read path — the pre-0037 backward scan —
   is kept public (`cnv_value_at_scan`) and measured: O(n_log) per query
   by construction, the hazard class demonstrated, not deleted (the
   ADR-0035 EAGER precedent: the degenerate case is kept, so the theorem
   can never claim to remove a cost that does not exist).
3. **T5 (write-path delta-proportionality).** Per committed turn,
   propagation work (derive calls, world-counted) is proportional to the
   turn's changed closure — not to log length, not to turn count. T5 was
   already structural (T2's change-driven memoization); this landing
   converts it from an implicit property into a measured theorem.
4. **The work counters are the measurement instrument:**
   `work_journal_probes` (binary-search comparisons),
   `work_scan_visits` (log entries visited by scan paths),
   `work_derives` (propagation work). Integer-only, deterministic,
   replayable; no wall-clock timing exists anywhere in the instrument.
5. **The suite is the falsifier set:** `conv/tests/test_cnv_epoch.c`
   (M–P, 9 tests) — cross-validation of the two read paths on every
   (ref, turn) sample under both policies; the read-independence ladder
   (journal probes constant while the scan's work grows with the log,
   measured rung by rung); the write-path ladders; the overflow-horizon
   honesty (the fallback engages, measured, and agrees with the record).
6. **Quarantine unchanged:** nothing in `conv/` links, includes, or
   depends on shipping sources; nothing enters the root build or CI.
   ADR-0035's promotion criteria govern the paradigm claim; this ADR
   adds an instrument, not evidence for promotion.

## Essence Check

### Q1. Which essence axis does this decision affect?

The semantic interface, at the instrument level only: what a
point-in-time read of shared state costs (the arrangement question), and
what "measured" means inside a zero-dependency instrument (counted
work). No shipping axis changes.

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions (cognitive bandwidth reduced):** the known O(n_log) issue
becomes a named theorem with a named falsifier (a reader need not
re-derive the read-path economics); the degenerate path is a public,
documented one-liner instead of the only path; the latency claim is a
counter readout instead of a timing methodology debate.

**Increases (cognitive bandwidth added):** two read paths now exist and
their agreement is load-bearing (the lockstep closure invariant); the
horizon fallback adds a second regime to reason about.

**Net assessment:** Compresses.

### Q3. Is there a gap between the claim and the implementation?

Claim = Implementation: the two claims (T4, T5) are the suites' asserts;
the cross-validation asserts the two paths agree on every sampled
(ref, turn) under both policies; the ladder asserts measure both the
theorem's flatness and the degenerate's growth.

### Q4. What is the cost, and who can verify it?

- **Cost:** ~48 KB more world struct (the arrangement's memory price —
  64 words × 64 journal entries of (turn, value)); duplicate storage of
  every committed change (log + journal); a bounded memmove per
  overflowed append; pre-horizon queries pay the scan path's O(n_log)
  (measured in p1, accepted at instrument scale).
- **Who can verify:** anyone with a C17 compiler — `make` in `conv/`
  reproduces all three suites (33/33 at this landing, under
  `-Wall -Wextra -Wpedantic -Werror -Wconversion -Wsign-conversion
  -Wshadow`).
- **Verification scenario:** the ladder test — a stable word queried
  while other words grow the log: journal probes constant, scan visits
  equal to the whole log length and growing rung by rung.

### Q5. What are the counterexamples?

- The log-overflow regime (4096 entries): both arenas close together, and
  value_at goes stale for post-overflow changes — pre-existing
  semantics, now load-bearing for the cross-validation theorem (lockstep).
- The single-word worst case: a world where ONE word changes 4096 times
  — its journal caps at 64, so recent queries are fast but the depth
  residual is at its bound and pre-horizon queries scan the whole log.
- The propagation LOOP is still world-proportional (levels × refs):
  T5 claims the DERIVES (measured), not the loop visits — a
  dirty-worklist restructure would alter T2's documented level-order
  contract and is NOT what T-W5 registered (see CAVEATS).

**Scope statement:** This decision applies to conv/'s committed-state
read path and its measurement surface. It does NOT apply to the
shipping engine, the derivation track's folds, or any claim about
wall-clock latency.

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged for the record (the append-only instant log remains the system
of record); EXTENDED for reads — each word now also carries a derived
epoch journal (an arrangement over the record, never a second source of
truth).

### P2. Who owns control flow?

Unchanged — the kernel's turn cycle owns propagation and journal
appends (journals are written only inside the instant cycle's log phase).

### P3. What is the unit of composition?

Unchanged — the word; the journal is per-word state, not a new unit.

### P4. How is time modeled?

REFINED — the turn is now the epoch in the measured sense: per-word
valid-time timelines (turn-indexed), binary-searched for point reads.
This is the T-W5 claim made structural on the read path.

### P5. Who may change what?

Unchanged — derived words stay read-only; journal entries have no
setter anywhere (appended only by the instant cycle, exactly like log
entries).

### P6. How does the system perceive itself?

EXTENDED — the work counters are the kernel counting its own work
(the measurement axis the instrument lacked: probes, visits, derives).

### P7. Through what channel does a human perceive change?

Unchanged — the conversation (the turn); no channel or denotation
surface moves.

## Consequences

### Positive

- ADR-0035's registered known issue lands as a theorem with a falsifier,
  not a footnote: the read path's independence is measured (constant
  probes across log-growth rungs) while the removed hazard is
  demonstrated alive on the kept degenerate path (linear, measured).
- The epoch suite's cross-validation pins the two read paths to
  agreement on every sample — the arrangement can never silently drift
  from the record.
- The work counters give the whole T-W series (and the E-series
  residency leg, if it ever adopts the kernel) a shared measurement
  vocabulary: integer work counts, deterministic, replayable.

### Negative

- ~48 KB more caller-owned struct per world, and duplicate storage of
  every committed change — the arrangement's memory price (the
  differential-dataflow trade, paid at instrument scale).
- Pre-horizon queries pay the scan path's O(n_log) — correct, measured,
  and accepted; a library-grade form would need per-word compaction
  (out of scope, named).
- One more suite to maintain at instrument grade (conv/ grows from ~1.3k
  to ~1.6k lines of non-shipping code).

### Neutral

- `cnv_value_at`'s public semantics are unchanged — the pre-0037 suites
  (f1/f2 time travel) pass unmodified, which is itself the
  compatibility proof.

## Refutation Criteria

This decision is wrong if any of the following is demonstrated:

1. Any `cnv_value_at` query path touches the global log other than the
   declared horizon fallback — observable: the epoch suite's n1/p1
   asserts fail, or a code read of `cnv_value_at` finds a second log
   access.
2. A measured turn with equal delta whose `work_derives` delta grows
   with the log — observable: o1 fails (the falsifier T-W5 itself
   registered: measured latency growing with the log).
3. A (ref, turn) sample where journal and scan disagree — observable:
   m1/m2/xval fail.
4. A pre-horizon query answered while `j_dropped > 0` without the scan
   fallback engaging — observable: p1's counter assert fails.

## Regression Clause

If a successor supersedes this ADR: the read-path independence survives
as a theorem of the successor (a successor may not return `cnv_value_at`
to an unconditional global-log scan without naming the measured evidence
that the independence was worthless); the degenerate scan path stays
representable and public — never silently deleted, so any successor
latency claim carries its own vacuity guard (the EAGER-precedent
pattern); the work counters survive as the standing measurement
instrument (any successor work claim carries its own counters).

## Alternatives Considered

### Alternative 1: keep the scan (the defect is instrument-scale only)

- What: change nothing; `cnv_value_at` stays O(n_log) until a
  library-grade need appears.
- Why rejected: T-W5 is registered as the MEASURED form of the claim —
  the entire point of the landing is converting the known issue into a
  falsifiable theorem; deferring it defers the derivation track's read
  economics evidence (the web excavation's "arms the derivation track").

### Alternative 2: a per-word fold over the log (the other library-grade form ADR-0035 named)

- What: answer point queries by folding the log per word (the v5
  pull-per-query pattern).
- Why rejected for the read path: a fold answers a point query by
  replay — O(n_log) or O(h_word) per query, the same class as the scan.
  The v5 pattern is right for the derivation track's engine; it is the
  wrong form for a point-read API whose economics this landing measures.

### Alternative 3: unbounded per-word journals (no overflow)

- What: size each word's journal to the log's total capacity.
- Why rejected: 4096 entries per word × 64 words ≈ 3 MB of caller-owned
  struct — the fixed-arena discipline (the caller owns the world on the
  stack or in their own storage) forbids it; the horizon fallback keeps
  correctness honestly at instrument scale.

### Alternative 4: the journal outranks the log (answer from the journal even after the log dropped entries)

- What: let the journal keep recording when the log is full.
- Why rejected: two sources of truth diverge silently — the
  cross-validation theorem (m1) would need a regime carve-out, and
  carving regimes inside a falsification instrument is how instruments
  start lying. Lockstep closure is the invariant.

## CAVEATS

- This decision does NOT claim library-grade latency: at instrument
  scale the residual is the word's OWN journal depth (≤ 7 probes),
  named and bounded — a real-time benchmark is a different instrument
  and is not registered here.
- T5 measures the DERIVES, not the propagation loop's ref visits: the
  loop is world-proportional (levels × refs) by T2's documented
  level-order contract; restructuring it to a dirty worklist would change
  that contract and is NOT what T-W5 registered — if that is ever done,
  it is its own decision with its own refutation criteria.
- The propagation loop's structure is deliberately untouched: this ADR
  adds an arrangement and a measurement instrument; it changes no
  theorem T1–T3 (all 24 pre-0037 tests pass unmodified).

## Known issues

- Pre-horizon queries pay the scan path's O(n_log) — measured in p1,
  accepted at instrument scale; a library-grade form would compact
  per-word journals with a horizon witness (deferred, not dropped).
- Journal overflow maintenance is a bounded `memmove` (≤
  CNV_MAX_JLOG entries, once per overflowed append) — constant by
  construction, not counted; acceptable at instrument scale, named here.
- The log's own overflow closure (silent drop at 4096) is pre-existing
  behavior, now load-bearing for the lockstep invariant — if the log
  ever grows a compaction story, the journals must move with it or m1
  needs a new regime.

## HISTORY

- 2026-12-06: Proposed. The kernel (v0.2.0-conv), the epoch suite
  (9/9), and both research records' T-W5 registration land together
  (changelog [Unreleased]).

## References

- Code: `conv/include/planex/cnv.h` (the journals, the counters, the
  T4/T5 claims, version 0.2.0-conv), `conv/src/cnv_core.c` (the journal
  append in the log phase, the binary-search read, the scan fallback),
  `conv/tests/test_cnv_epoch.c` (M–P, 9 tests), `conv/Makefile` (the
  third suite)
- Research records: [2026-12-06 web excavation](../../research/2026-12-06-paradigm-web-excavation.md) §7 (T-W5's registration and its
  falsifier), [2026-12-06 impact survey](../../research/2026-12-06-paradigm-impact-survey.md) §6.2 reallocation 3 (valid-time facts +
  differential maintenance — this landing's first measured instance) and
  §2 (the coordinate system the Paradigm Check answers)
- Related ADRs: [ADR-0035](../accepted/ADR-0035-conversation-kernel-spike.md) (the
  instrument this extends; the EAGER degenerate-case precedent this
  landing mirrors on the read path; the known issue this lands),
  [ADR-0025](../validated/ADR-0025-intent-flow-vertical-slice.md) (the
  register-the-instrument pattern), [ADR-0026](../validated/ADR-0026-v5-intent-flow-derivation.md)
  (the extend-never-alter discipline Alternative 2 respects)
- External: McSherry et al., "Differential Dataflow," CIDR 2013 (the
  arrangement/epoch form — per-key traces at epoch boundaries); the
  incremental line ADR-0035 already registers (Cooper & Krishnamurthi
  PLDI 2004; Acar et al. POPL 2002; Hammer et al. PLDI 2014; Mokhov et
  al. ICFP 2018) supplies the change-driven maintenance half
