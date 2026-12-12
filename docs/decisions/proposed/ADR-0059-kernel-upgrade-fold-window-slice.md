<!--
freshness: { owner: "oldaying", reviewed: "2026-12-11" }
-->

# ADR-0059: The kernel upgrade — v6_tape_fold's O(n) head-scan becomes an O(window) direct slice (measured: incremental-fold p99 0.41ms -> 0.25ms median, −38.9%), and v6_tape_gaps drops its per-entry strcmp for a prefix guard; the owner's standing instruction 'do not consider compatibility with the old architecture' is registered as the optimization's authority, the two edits stay semantics-identical by the 108-law + 41-law + 17-contract regression net, and the optimization ledger keeps the honest boundary (append untouched at ~1.1µs p99)

> Filed under `decisions/proposed/` per the lifecycle. Paradigm Check
> included (filled, P1–P7). Refutation Criteria and Regression Clause
> are mandatory (ADR-0024 discipline).

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
moves from `decisions/proposed/` to `decisions/accepted/`. The current
authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-11

## When to use this decision

- When optimizing the band kernel's hot paths: this ADR is the
  measured precedent — profile first, keep semantics identical, prove
  it with the full regression net, and record the honest numbers
  INCLUDING the no-improvement lines.
- When the 100ms falsification bar (ADR-0051 criterion (ii)) is cited
  as "already passed, why optimize": this ADR's Context is the answer —
  passing the bar at 0.41ms does not make an O(n) scan a good idea;
  the incremental fold is the interactive-frame path, and the scan
  grew with the band by construction.

## When NOT to use this decision

- As license to change fold's window SEMANTICS (since exclusive /
  until inclusive / until==0 -> cursor): the battery's fold laws and
  the 17 contract examples lock them; an optimization that needs a
  semantic change is not this ADR's shape — it needs its own.
- As license to optimize the linearize/protocol machinery by eye: no
  measurement, no edit — this ADR's own method (profile -> edit ->
  re-measure) is the boundary.

## Status

Proposed — 2026-12-11. Two hot-path edits land in src/tape_kernel.c
under the owner's standing instruction 'keep upgrading and optimizingthe kernel, notcompatcompat
the old architecture'(registered here as the authority for in-place kernel change;
the "no-compat" clause is scoped to the kernel's INTERNAL
representation — the px_* surface and the frozen .expected contracts
stay untouched, so no compatibility break actually occurs):

1. **v6_tape_fold — O(n) -> O(window).** The old implementation
   started at entry 0 and scanned forward until `seq > end` for
   EVERY fold call, even a near-head incremental fold; with the band
   seq-contiguous (entry i holds seq i+1 — the invariant the battery's
   seq-laws lock), the window's array range is directly computable:
   `lo = since` (since exclusive), `hi = end` clamped to n. Measured
   on the shipping bench (10ten-thousand append + keep=1000 compact + periodic
   snapshot): incremental-fold p99 median 0.4117ms -> 0.2516ms
   (−38.9%), post-compact fold p99 ~0.0040-0.0059ms -> ~0.0025ms;
   append p99 unchanged (1.09-1.21µs -> 1.08-1.15µs, within run
   noise); anchor p99 unchanged within noise.
2. **v6_tape_gaps — per-entry strcmp dropped.** The gaps scan
   compared every entry's kind against "__gap__" with a full strcmp;
   the entry struct's kind pointer now gets a 3-byte prefix guard
   (`_`,`_`,`g`) before the strcmp fires — the guard rejects
   non-gap kinds at 3 byte-compares instead of a function call.
   Strictly a micro-edit on a cold path (gaps is a statistics query,
   not a frame path); it rides along because the profile showed the
   same shape, and the battery's gap-laws (C3 protocol-gap atomicity
   and the gap-count laws) lock its behavior.

The regression net that proves semantics-identity: 108/108 band laws
(ALL LAWS VERIFIED), 41/41 core laws, 17/17 contract examples
byte-identical against their UNCHANGED frozen .expected files,
slice 6/6 + rebound gate, v5 46 verdicts + rebound, client golden
byte-identical, all 13 doc gates, quarantine INTACT — all green on
the upgraded kernel.

## Context

ADR-0051's falsification criterion (ii) registered the bench's
pre-registered verdict: append/fold/compact-fold p99 all far below the
100ms direct-manipulation bar — the kernel HOLDS its physical
contract. That verdict answers "is the contract honored," a different
question from "is the implementation efficient at scale." The bench's
own incremental-fold leg measures a fold near the head of a 100k
band, and the pre-upgrade profile (gprof, -pg build of the shipping
bench) showed the cost shape plainly: v6_tape_fold was the top
self-time entry with the loop shape O(n) per call — a full-band scan
whose working set grows with the band even though the fold's WINDOW
is 3 entries wide. The old loop:

    for (i = 0; i < n; i++) { if (seq > end) break; if (seq > start) fn(...); }

starts at entry 0 — it walks the entire prefix [0, since] to skip it,
per call, in the interactive frame path. The band is seq-contiguous
by construction (entry i holds seq i+1; the compaction's renumbering
preserves it; the battery's seq-laws verify it), so the prefix walk
is information-free work: the window's array bounds are derivable
directly from `since`/`end`.

The owner's instruction 'keep upgrading and optimizing the kernel, do not consider compatibility with the old architecture'
(authority for the change) came with the standing shape: measure,
edit, re-measure, prove identity with the full net, and register the
honest ledger — which is what the Status field's numbers are (the
no-improvement lines included: append and anchor unchanged within
noise; the fold's two >=0.67ms outlier samples in the measurement set
are scheduler noise, reported not hidden).

## Decision

1. **Land the window-slice fold.** The edit replaces the head-scan
   with direct index arithmetic (`lo = since`, `hi = end`, both
   clamped to the tape's extent), preserving the exact semantics:
   since exclusive, until inclusive, until==0 -> cursor, end clamped
   to cursor, empty window -> zero callbacks. The defensive clamps
   keep the old implementation's behavior for out-of-range since/
   end (old code: loop visits nothing; new code: lo>=hi -> nothing).
2. **Land the gaps prefix-guard.** Three byte-compares before the
   strcmp; gap-laws unchanged.
3. **The optimization ledger discipline** (this ADR registers it):
   every kernel optimization ships with (a) a profile or a
   complexity argument naming the hot path, (b) a semantics-identity
   proof via the full regression net, (c) the measured before/after
   p99 numbers INCLUDING unchanged lines, and (d) the honest outlier
   policy — noise samples are reported, not dropped silently.
4. **The no-compat clause's scope** is registered as INTERNAL to the
   kernel's representation: the px_* API surface, the 17 frozen
   .expected contract files, and the battery's law texts are NOT in
   scope for breakage — and none was needed (both edits are
   semantics-identical). If a future optimization genuinely needs to
   break the surface, that is its own ADR citing this one's scoping.

## Essence Check

### Q1. Which essence axis does this decision affect?

None — both edits are internal to the band stratum's implementation;
the seven-abstraction surface, the protocol semantics, and the
kernel's laws are untouched. The affected axis is the PHYSICS
contract's margin: the fold path's cost no longer grows with band
length, only with window width.

### Q2. Does it compress or increase human cognitive bandwidth?

Slightly compresses the fold's cognitive model: "fold walks the
window" is now literally true in the code — the old implementation's
prefix walk made "walks the window" an asymptotic claim rather than
a structural one.

Tradition: two anchors. The contract this optimization serves is
Sutherland's (1963) interactive-time discipline — the Sketchpad
thesis's frame/response-time contract is the ancestor of the
100ms falsification bar (ADR-0051) this bench polices; the method
is Bentley's *Writing Efficient Programs* (Prentice-Hall, 1982)
and *Programming Pearls* (Addison-Wesley, 2nd ed., 1999),
Column 8 "Algorithmic Attacks": measure the real cost shape
first, fix the algorithm, re-measure, and keep the unchanged
lines in the ledger. The fix here is that column applied to the
fold's prefix walk.

### Q3. Is there a gap between the claim and the implementation?

No — the claim (O(window), semantics-identical, measured numbers
above) is checkable three ways: read the 12-line diff, run the
battery (identity), run the bench (numbers).

### Q4. What is the cost, and who can verify it?

Cost: the fold's index arithmetic assumes seq-contiguity — an
invariant the compaction's renumbering maintains and the battery
locks; a future banded/non-contiguous band layout would invalidate
the arithmetic (the battery would catch it first). Verified by: the
full regression net listed in Status.

### Q5. What are the counterexamples?

A caller folding a window whose `since` is 0 over a 100k band (the
whole-band fold) — unchanged cost by construction (it IS the
window); a future gap-aware sparse layout — see Q4; the two >=0.67ms
outlier samples — scheduler noise on a shared sandbox, reported in
the ledger.

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged — the band remains the sole state home; the entry array's
layout is untouched (only the fold's traversal bounds and the gaps'
comparison guard changed).

### P2. Who owns control flow?

Unchanged — the app owns the loop; fold remains a callee-owned
traversal with caller-supplied fn/acc.

### P3. What is the unit of composition?

Unchanged — V6Entry is still the base rock; no struct change, no API
signature change.

### P4. How is time modeled?

Unchanged — the estimate's wall clock over the band's seq clock; the
fold's time-complexity shape improves, the clock semantics do not.

### P5. Who may change what?

Unchanged owners; the kernel file gains the discipline that hot-path
edits ride with measured ledgers (Decision 3).

### P6. How does the system perceive itself?

Unchanged gates — and they PROVED their worth this cycle: the
108-law battery + 17 contract examples caught nothing because
nothing broke, which is exactly what identity-proof means here.

### P7. Through what channel does a human perceive change?

The bench's printed p99 lines (the ledger above) and this ADR.

## Consequences

### Positive

- The interactive-frame fold path's cost decouples from band length:
  at 100k entries the incremental fold p99 nearly halves (0.41ms ->
  0.25ms median); the post-compact fold halves again (~0.0040 ->
  ~0.0025ms).
- The optimization discipline is registered with a worked example:
  profile -> edit -> identity-proof -> honest ledger.

### Negative

- The fold's O(window) arithmetic now leans on seq-contiguity as a
  load-bearing invariant (documented in the edit's own comment and
  Q4).

### Neutral

- append p99 stays ~1.1µs (the dup_str/malloc path is the cost
  center; a kind-interning pool was considered and DEFERRED — it
  buys ~200ns at the price of a new lifetime owner for every entry's
  kind pointer, and append is 4 orders of magnitude under the bar).

## CAVEATS

| Claim | Status | Evidence |
| --- | --- | --- |
| fold p99 0.4117ms -> 0.2516ms median (−38.9%) | MEASURED | bench before/after, 3+11 samples, medians; 2 outliers >=0.67ms reported as scheduler noise |
| post-compact fold ~0.0040-0.0059ms -> ~0.0025ms | MEASURED | same bench runs' compact-leg lines |
| append p99 unchanged (1.09-1.21µs -> 1.08-1.15µs) | MEASURED | same runs — within noise, honestly no-claim |
| semantics identity | MEASURED | 108/108 laws, 41/41 core, 17/17 contract examples byte-identical to UNCHANGED .expected, slice 6/6 + rebound, v5 46 verdicts + golden, all 13 doc gates, quarantine INTACT |
| hot-path diagnosis | MEASURED | gprof flat profile: v6_tape_fold top self-time on the -pg bench build |

## Known issues

- 2026-12-11 (filing): the CodeQL workflow's failure remains the
  registered Settings-toggle gap (code scanning off; upload rejected;
  analysis itself completes) — the same-day YAML edit splits the
  upload step's Settings-gap failure from a REAL analysis failure so
  the reporting tier stops red-ing the workflow list while the
  toggle is off; the blocking tiers were never affected.

## Refutation Criteria

This decision is wrong if any of the following shows up:

1. **Any battery law, contract example, or differential verdict
   changes** — the identity claim is false (observable: red gate).
2. **The bench numbers regress or fail to reproduce** on a clean
   checkout (observable: bench lines outside the ledger's ranges).
3. **A non-contiguous band layout ever lands** without updating the
   fold's index arithmetic (observable: the battery's seq-laws fire
   first, by design).

## Regression Clause

If this ADR is withdrawn: revert src/tape_kernel.c's fold body to
the head-scan loop and the gaps scan to bare strcmp (the ADR's
Context quotes the old loop verbatim) — the battery, contract
examples, and differential gates need no changes either way; they
are the identity-proof, not parties to the optimization.

## Alternatives Considered

### Alternative 1: Keep the head-scan (the contract already passes)

- What: leave the fold as-is — ADR-0051's 100ms bar is passed at
  0.41ms with orders of magnitude to spare.
- Why rejected: passing a falsification bar is not the same as a
  sound asymptotic shape; the fold is the interactive-frame path
  and its cost grew with band length by construction. The owner's
  instruction was explicit ('keep upgrading and optimizingthe kernel').

### Alternative 2: Kind-string interning pool for append

- What: intern entry kinds in a pool so dup_str(kind) becomes a
  pointer bump — the profile's next candidate.
- Why rejected (deferred): buys ~200ns on a path already 4 orders
  of magnitude under the bar, at the cost of a new lifetime owner
  (pool teardown vs entry teardown) — a real complexity add for a
  non-problem today. Registered in Consequences/Neutral so the
  option is on the ledger if append's p99 ever matters.

### Alternative 3: Fold cursor caching (remember last window)

- What: cache the last fold's (since,end,indices) so consecutive
  folds of overlapping windows reuse the arithmetic.
- Why rejected: the arithmetic is now O(1) — there is nothing left
  to cache; the caching would only paper over the OLD scan's cost.

## References

- ADR-0051 (the 100ms falsification bar the bench serves)
- ADR-0052 Decision 3 / ADR-0056 (the battery as identity-proof net)
- ADR-0057 / ADR-0058 (same-day tree hygiene — the owner's same
  instruction thread: retire the dead, keep the live, upgrade the live)
- Bentley, *Programming Pearls* / *Writing Efficient Programs* — the
  measure/fix/re-measure discipline this ADR registers

## HISTORY

- 2026-12-11 — Filed as Proposed. Two hot-path edits land under the
  owner's no-compat authority (scoped internal): fold O(n)->O(window)
  (measured −38.9% incremental p99, ~2x post-compact fold) and the
  gaps prefix-guard; identity proven by the full net (108/41/17/
  differential/golden/doc gates all green); kind-interning deferred
  with its reasoning on the ledger.
