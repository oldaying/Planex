<!--
Document freshness — every ADR carries this metadata block (research basis:
Software Engineering at Google Ch. 10 "Documentation", the freshness:{owner,
reviewed} pattern). CI (planned: see doc-organization.md Part IX, Principle 13)
flags ADRs whose reviewed: date is older than 12 months for re-review.
-->
<!--
freshness: { owner: "oldaying", reviewed: "2026-12-09" }
-->

# ADR-0051: The tape paradigm as a registered derivation direction — the E2 corpus idiom replayed on the tape kernel (ADR-0036's paradigm check, run against the tape paradigm)

> Filed under `decisions/proposed/` per the lifecycle. Paradigm Check
> included (filled, P1–P7): this decision re-assigns paradigm defaults, so
> the escape line is not available. Essence Check Q1 answers "the tape's
> one-primitive ontology" because the decision registers a paradigm
> candidate, not an abstraction bump. This is the ELEVENTH ADR under the
> enforced paradigm-check regime (ADR-0036's promotion wiring; numbered
> after the NINTH and TENTH — the const-query disposition ADR-0049 and
> root-mirror ADR-0050, which landed in the same window ahead of it). The
> quarantine (ADR-0035 Decision 8c) is unchanged and unchallenged: nothing
> in this ADR leaks tape semantics into the shipping API; every artifact
> cited lives inside `conv/tape/`, a derivation instrument.

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-09

## When to use this decision

This decision applies to the tape-paradigm research line
(`conv/tape/`): its kernel (tape_kernel.py), its law battery
(tape_tests.py), its experimental legs (bench, anim, anim2, suchman,
st, render), and the paradigm-check leg registered by THIS ADR
(`conv/tape/tape_e2_tearing.py`). It does NOT apply to the shipping
seven-abstraction kernel (`src/`, `include/`, `tests/`), which answers
to its own ADRs and the differential CI gates on `slice/`+`v5/`. Any
future shipping change licensed from the tape line requires its own
shipping ADR citing measured evidence — this ADR registers a derivation
direction, not a replacement order.

## When NOT to use this decision

Not for retiring the seven-abstraction kernel, not for wiring
`conv/tape/` into the root build or CI, not for any claim that the
tape's containment of the Path C constructs (the report's derivation
mapping) has been adjudicated beyond the corpus-idiom replay registered
here. The strict-containment claim remains a theoretical statement of
the tape report until each construct's derivation is separately
demonstrated; this ADR cites the FIRST construct-grade evidence
(coherence), not the whole mapping.

## Status

**Proposed.** Date: 2026-12-09.

## Context

- **The lineage.** `conv/tape/` is the tape-paradigm reference kernel:
  five empirical axioms (E1–E5) → four contracts → three laws → ~631
  lines of executable specification, verified by three same-face
  legs (Python 37/37, C 35/35, TS 19/19 law assertions; 1000-tape
  fuzz zero invariant violations), four falsification experiments
  (bench: append p99 0.0068 ms Python / 0.0016 ms C; anim: three
  semantic buckets covered to 0.000/0.511/0.963 px; suchman: the
  blocking-baseline trap swallowed=1/deadlock vs tape 0/2-step
  recovery; render: 87/120 degraded, 120/120 on-time, 18 STALE
  frames byte-identical to their predecessors). The quarantine note
  (ADR-0035 Decision 8c, applied one level up) is its header.
- **The gate that was missing.** `conv/tape/README.md` names the
  registered incompleteness precisely: an ADR would be "the *next*
  step if and only if the paradigm check (ADR-0036's replayable
  demonstration precedent) is run against it." No ADR existed for the
  tape line; the report is the research record, and the paradigm check
  had never been run. This ADR is that next step.
- **The precedent for the shape.** ADR-0035's promotion criterion (a)
  was fired by a measured corpus-idiom leg (the E2 tearing leg: 500
  torn aggregate announcements in 500 logical moves under the shipping
  engine's per-write push, diamond double-recompute counted). The
  paradigm check ADR-0036 defines asks for a replayable demonstration;
  the natural demonstration for the tape paradigm is the SAME corpus
  idiom replayed on the tape kernel — a head-to-head on a named,
  already-measured hazard, not a synthetic toy.
- **The forces.** The repo's governance exists so that "this new
  paradigm is better" is decidable by measurement, not assertion
  (the Path C lineage document's own record: every dead Path C
  project died arguing essence while shipping nothing measurable).
  The user-level pressure is "adopt the new kernel now, rewrite not
  patch"; the honest answer this ADR operationalizes is: measure
  first on the one hazard already measured on both sides.

## Decision

1. **The paradigm-check leg is registered:**
   `conv/tape/tape_e2_tearing.py` (self-judging, exits 0 only when
   every check passes), with raw data `tape_e2_tearing.csv` and run
   log `TAPE_E2_LOG.txt` in the same directory. It replays the E2
   corpus idiom (the preset-switcher: one user action updating chips
   AND tools as one logical move, written the corpus's natural way)
   on the tape kernel, with the E2 leg's own determinism convention
   (seeded xorshift64, 0x9E3779B97F4A7C15; strictly-changing integral
   loads, no coincidence masking).
2. **The three-arm result it records.** (a) The push arm — the
   shipping engine's shape (per-write auto-invoke) transplanted onto
   the tape, channel firing after each single write — reproduces the
   hazard at the same rate: 500 torn firings in 500 moves, 1:1, the
   torn pair being the half-applied world ("N_new chips",
   "M_old tools"). This arm exists to prove the tearing is a property
   of the write-push SHAPE, not of any engine's incompetence. (b) The
   tape arm — the announcement anchor placed at the logical-move
   boundary, the tape's natural form — measures 0 torn firings in 500
   moves, 500 channel firings (exactly one per logical move, no
   surplus channel fire), and 500 diamond recomputes (exactly one per
   logical move; the shipping engine's measured count is 1000 — the
   diamond double-recompute does not exist at the anchor because the
   derived read happens once per move). (c) The accompanying
   assertions: undo moves the cursor only (the body is untouched),
   why-chains reach the head, zero gaps in a fully-legal human/machine
   exchange.
3. **The tape paradigm is registered as a derivation direction**
   (ADR-0035's own graduation vocabulary, applied one level up): the
   one-primitive ontology (Entry / append-only tape / cursor / fold /
  justification) is now a registered candidate substrate, whose
   promotion path to ANY shipping influence is: per-construct
   demonstrations like this one, each with its own measured leg and —
   if it licenses a shipping change — its own shipping ADR citing the
   measured evidence. Nothing in this ADR schedules a rewrite.
4. **The honest boundary, registered.** What this leg does NOT
   measure: window-growth memory (the report's registered
   operation-compaction and periodic-snapshot gaps stand — 10^5
   entries ≈ 20 MB, no ceiling yet), any corpus beyond the E2 idiom,
   any performance claim against the shipping engine (the leg counts
   coherence events, not latency), and the remaining five construct
   derivations of the containment claim. The push arm's 500 torn
   firings prove the tape CAN wear the tearing shape — the tape's
   claim is that its natural form does not have the hazard, not that
   the hazard is impossible to write on it.

## Essence Check

### Q1. Which essence axis does this decision affect?

The tape's one-primitive ontology (Entry as the sole base object;
everything else derived). The decision registers a paradigm candidate
at the lowest abstraction count the repo has ever carried (one
primitive vs the shipping seven) — the direction of travel the
essence axis exists to measure.

### Q2. Does it compress or increase human cognitive bandwidth?

Compresses for the auditor's question ("why did this happen?"):
justification chains are the semantic answer (why(seq) is one call).
Increases for the implementer: a paradigm with no retained-component
vocabulary has no place to park habits from any mainstream lineage —
the repo's own three-language same-face discipline exists because
nothing else checks the semantics stay put.

### Q3. Is there a gap between the claim and the implementation?

Yes, registered: operation compaction and periodic snapshots are
open (10^5 entries ≈ 20 MB, unbounded in long sessions); the
render backend is polyline/catmull only; the LOD ladder's monotone
irreversible degradation is a weak judge under the current cost
model; the anim2 boundary case (joint-extreme region breaking every
sparse tier at 63.3 px) names where the anchor economy fails. This
ADR's leg closes a measured gap on coherence, not the memory one.

### Q4. What is the cost, and who can verify it?

Cost: the paradigm-check leg itself (9 KB script, one scenario
family); the review burden of one more research-line ADR. Verifiable
by: anyone, any checkout — `python3 conv/tape/tape_e2_tearing.py`
exits 0 and rewrites the CSV deterministically (seeded); the numbers
in this ADR are the CSV's rows.

### Q5. What are the counterexamples?

The push arm itself: the tape wearing the shipping shape tears at
the same 1:1 rate — the paradigm does not make the hazard
unwritable, and an app that wires per-write announcements onto the
tape gets 500 torn firings. And the suchman policy-misuse arm: the
trap re-appears when gap_reason is re-interpreted as an error popup.
Structure is not a substitute for policy.

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

REASSIGNED for the research line: the append-only tape with cursor
(replaces the shipping default: per-abstraction estimate cells as
the sources of record). In the tape form, estimates are derived
views (fold over tape entries), never a second source of truth.

### P2. Who owns control flow?

REASSIGNED for the research line: the session protocol + the
announcement anchor at the logical-move boundary (replaces: the
kernel's turn cycle auto-invoking perceptions per write). The leg's
measured face: channel fires once per logical move at the anchor,
not per write.

### P3. What is the unit of composition?

REASSIGNED for the research line: the Entry (replaces: the word /
the abstraction). Composition is the justification chain (just
pointers); nothing else composes.

### P4. How is time modeled?

REASSIGNED for the research line: seq as time — strictly monotonic,
never reused; cursor defines now; redo re-walks the future
(replaces: the turn as epoch, journal-per-word timelines). Undo is
cursor motion, not inverse-operation stacks.

### P5. Who may change what?

REASSIGNED for the research line: humans append unconditionally
(presumption of innocence; deviations land as explicit __gap__
entries); machines append only Legal entries (replaces: derived
words read-only, journal appended by the instant cycle). The
unilateral-commitment law IS the permission model.

### P6. How does the system perceive itself?

EXTENDED: the attention ledger (interruptions billed against
Cowan 4±1 chunks, overdrafts queryable) joins the work-counter
tradition (ADR-0037's probes/visits/derives vocabulary) — the tape
kernel counts both its mechanical work AND its attention debts.

### P7. Through what channel does a human perceive change?

REASSIGNED for the research line: the fold at the cursor under the
frame budget (LOD ladder; never late) (replaces: the conversation
turn as the human's change channel). The announcement anchor of
this ADR's leg is one instance: the aggregate channel reads the
fold, at the move boundary, coherent by construction of the anchor.

## Consequences

### Positive

- The tape line's registered "next step if and only if" condition
  (README: the paradigm check run against it) is now satisfied by
  an artifact that exists, runs deterministically, and self-judges —
  the paradigm debate over the tape moves from framing contests to
  diffable default-assignments (P1–P7 above), exactly what
  ADR-0036 was built to force.
- The head-to-head is on a named, already-adjudicated hazard: the
  E2 idiom is the same corpus vocabulary, the same seed, the same
  500-move shape — the delta (500 torn → 0 torn; 1000 diamond
  recomputes → 500) is attributable to the paradigm form, because
  the push arm proves the tape reproduces the hazard when wearing
  the shipping shape.
- The honest-boundary registration (Decision 4) keeps the known
  gaps inside the record: a future proposal that cites this ADR
  while quietly dropping the memory ceiling question is a
  detectable lie against this section.

### Negative

- One more research-line ADR to review, and one more leg to keep
  green (the conv/ research surface grows by three files).
- The P-answers above describe the RESEARCH line's defaults — a
  reader can mistake them for shipping defaults; the quarantine
  note in the header is the only guard against that misreading, and
  it is a sentence, not a mechanism.
- The paradigm-check gate checks presence of the section, not the
  honesty of its answers (ADR-0036's own Negative consequence,
  inherited): this ADR's P-answers could be as vague as any
  other's; review must actually read them.

### Neutral

- The tape report remains the research record; this ADR does not
  restate its derivation chain, only cites its registered gaps —
  the two documents now have different jobs (report: why the form
  follows from axioms; ADR: what the repo registers, measured, and
  with what boundary).
- The archive's three-era style breaks (pre-0024 / 0024–0035 /
  0036+) are untouched; this is the eleventh filled P1–P7.

## Refutation Criteria

This decision is wrong if, over the next several research-line
lifecycles, any of the following observables shows up:

1. **The replay does not hold.** `conv/tape/tape_e2_tearing.py`
   exits non-zero on any future checkout, or its CSV rows drift
   from this ADR's cited numbers without a code change that
   explains them. Observable: the leg's self-judge output; a
   drift without a cause is a falsification of the registration.
2. **The coherence win does not transfer.** A corpus-idiom replay
   on the tape in which announcement anchors at move boundaries
   still measure torn firings > 0 for a reason attributable to the
   tape form itself (not to app wiring). Observable: any such leg's
   CSV.
3. **The boundary claims are smuggled.** A successor proposal
   cites this ADR as licensing a shipping rewrite while the
   registered gaps (memory ceiling, render backend, LOD weak
   judge, anim2 boundary) remain unmeasured or unaddressed.
   Observable: the successor ADR's citations vs. this Decision 4.
4. **The memory gap kills the direction.** Long-session operation
   on the tape hits the unbounded window growth (the ~20 MB / 10^5
   entries line with no compaction) at a scale a corpus app
   actually visits. Observable: any measured long-session leg.

The successor must cite which fired, with the leg's CSV or the
checkout's run as evidence, and must not overturn this registration
on taste.

## Regression Clause

If this ADR is superseded or deprecated, the paradigm-check
precedent it registers survives: any future paradigm proposal
(including a tape successor) must still run its replayable
demonstration leg and fill P1–P7 with nameable defaults — the
seven-question contract is ADR-0036's, inherited here, not this
ADR's to remove. What may not silently return is the default this
decision removes: registering paradigm candidates by report-only
(no measured leg, no filled defaults). Any return of that default
must arrive as a named post-0049 decision with its own refutation
criteria — not by deleting the leg and letting the next paradigm
grow up unmeasured again.

## Alternatives Considered

### Alternative 1: Register the tape paradigm by the report alone (no leg, no ADR)

- What: the tape report (tape-paradigm theoretical derivation and code-implementation verification) already
  carries the derivation chain and its own comparison tables; file
  nothing, let the report speak.
- Why rejected: this is the exact default this repo removed in
  ADR-0036 — a paradigm registered by narrative with no measured,
  replayable demonstration and no diffable default-assignments.
  The tape README itself names the condition ("if and only if the
  paradigm check is run against it"); rejecting the alternative is
  following the line's own registered rule.

### Alternative 2: A shipping ADR — replace the seven-abstraction kernel with the tape now

- What: the user-level proposal as an ADR: adopt the deeper
  substrate, rewrite not patch.
- Why rejected: the measured record does not support it yet. The
  tape's wins are measured (this leg; the law battery; the four
  experiments), but its open gaps are equally registered (memory
  ceiling unbounded, render backend curves-only, operation
  compaction and periodic snapshots open) and zero ecosystem
  exists. Rewriting now would discard the differential baselines
  (`slice/`, `v5/`) that make any future head-to-head decidable —
  the repo would lose the ability to PROVE the successor better,
  which is Eve's failure mode 1 at library scale (ADR-0035's own
  rejected-alternative citation). The honest order: more legs, per
  construct, until the gaps close or the direction dies by its own
  criteria.

### Alternative 3: Defer any ADR until every registered gap closes

- What: wait for operation compaction, periodic snapshots, a real
  render backend, and the full containment demonstration, then
  register the paradigm in one complete ADR.
- Why rejected: the paradigm check's value is early visibility of
  default re-assignments; deferring the registration until the
  paradigm is complete re-creates the framing-contest problem
  (nothing diffable exists while the debate runs). The
  registered-with-boundary form (this ADR) keeps the debate
  honest without committing the repo to the outcome.

## CAVEATS

- This ADR does NOT promise the tape paradigm will be adopted, at
  any horizon. It registers a derivation direction with measured
  evidence on one construct (coherence) and named open gaps on
  others. Adoption would require its own ADR per shipping change.
- This ADR does NOT adjudicate the strict-containment claim (the
  report's derivation mapping of the Path C constructs). Only the
  coherence construct has a measured demonstration registered here;
  of the other construct derivations, constraint solving as
  fold-budget step is NOW MEASURED (the construct leg
  `conv/tape/tape_constraint_fold.py`: the derivation table's
  mechanical path landed — pre-append structural assertions, a
  budgeted solve step inside the fold, arrangement as fold
  derivation; solve cost rides the arrangement scale, not the
  band length — flat at ×10 entries, ~1.2M-fold budget margin);
  time functions as fold is NOW MEASURED too (the construct leg
  `conv/tape/tape_time_fn.py`: signal(t)=fold(band[:cursor],
  clock) with binary interval location — future anchors never
  change the old cursor's signal, undo as cursor move is 214×
  faster than the Path C inverse-stack at 10k anchors, snapshot
  caches reconcile-and-catch pollution, evaluation cost flat
  1k→100k anchors while the no-fold replay arm is ×4002
  slower); typed intents as session types are NOW MEASURED as
  well (the construct leg `conv/tape/tape_typed_intent.py`: the
  single-message validator's blind spot is the containment's
  empirical face — 3/3 violation classes missed by per-message
  checking, all gapped by the session type with readable
  reasons; offline whole-script checking with atomic banding —
  a bad script puts zero entries on the band; why() chains
  1..n under threaded just pointers) — all three construct
  derivations of the report are now measured.
- The 0-torn result is a property of the tape's natural form under
  correct policy (anchor at move boundary). The push arm proves
  the hazard is writable on the tape too; this ADR does not promise
  apps cannot misuse the tape into tearing.

## Validation

This decision registers an enforcement-adjacent mechanism (the
self-judging leg), and the repo convention (ADR-0014/ADR-0036
pattern) asks for the synthetic violation case and expected
behavior:

### Synthetic violation case

Edit the tape arm's anchor from the move boundary to per-write
(flip the `if arm == "tape"` block to fire after each append, as
the push arm does):

```
# in run_arm(), tape branch — moved to immediately after the
# chips append, before the tools append:
if arm == "tape":
    c, t = world()
    agg_firings += 1
    if not (c == nc and t == nt):   # reads half-applied world
        agg_torn += 1
```

### Expected enforcement behavior

`python3 conv/tape/tape_e2_tearing.py` exits with code 3
(SELF-JUDGE: FAIL) with the failing checks
`tape arm tears drop to zero` (torn>0) and `tape the arm announces exactly once per move`
(firings=1000≠500) printed to stdout — the leg self-judges the
transplant of the shipping shape onto the tape form as a failure,
which is the demonstration that the 0-torn number is earned by the
anchor, not by luck of the scenario.

## Known issues

- The leg's world() helper folds the full visible tape per read
  (O(tape) per channel fire) — the corpus idiom at 500 moves makes
  this irrelevant, but a long-session form would need the kernel's
  incremental fold windows (tape_bench's measured shape: incremental
  p99 6.14 ms Python / 0.998 ms C at 10^5 entries, window 1000).
  The leg counts coherence events, not latency; the fold-per-read
  cost is a known simplification, registered here.
- The tape arm's announcement anchor is app-side policy (the demo's
  discipline), not a kernel-enforced invariant: the kernel provides
  the cursor boundary as the natural anchor, and the push arm
  demonstrates what wiring against it costs. A kernel-grade anchor
  API (e.g. a session-protocol move boundary consumed by the
  channel) is future work, not registered here.
- The same-face discipline is now THREE faces deep on this scenario
  (the discipline complete): the C port landed in the same window as
  this ADR (`conv/tape/c/tape_e2.c`, column-for-column parity — push
  1000 firings / 500 torn, tape 0 torn / 500 / 500), and the TS
  face landed in the follow-up window (`conv/tape/ts/tape_e2.ts`,
  importing the kernel's TS face from `tape_bind.ts` — bun and node
  both PASS, `tsc --noEmit --strict` zero errors; run log
  `TAPE_E2_TS_LOG.txt`). The 0-torn result now holds in three
  runtimes (the Python reference, the deployment language, the
  web-front).
- Refutation criterion 4 now has its baseline measured
  (`conv/tape/tape_memory_ceiling.py`): the uncompacted tape's
  growth is strictly linear at **0.4209 MB / 1k entries
  (R² = 0.99997)**, so the no-compaction ceiling extrapolates to
  421 MB at 10^6 entries, and the fold postures at 5×10^5 entries
  are full-fold p99 67.4 ms vs window-fold p99 30.5 ms.
- The shipping ADR the promotion path names has been filed:
  ADR-0052 (the v6 tape stratum — a self-contained C17 layer
  promoted from this line's frozen C leg, gated by a lockstep
  two-kernel differential against the shipping seven-abstraction
  kernel; the gate re-measures the shipping arm's own frozen
  numbers as its reference arm and the tape arm's 0-torn/500-
  channel/500-diamond shape, world byte-exact). The promotion
  path Decision 3 names is now walked end-to-end; the ecosystem
  condition (second contributor/repository) remains open and is
  not waived by ADR-0052.
- The construct-derivation leg 3/3 landed
  (`conv/tape/tape_typed_intent.py`, raw data
  `tape_typed_intent.csv`, run log
  `TAPE_TYPED_INTENT_LOG.txt`): typed intents as session
  types measured as the construct MAPPING (st's own leg tested
  expressiveness; this one tests containment) — the Path C
  single-message validator misses 3/3 violation classes (skip,
  turn-rob, wrong-branch) that the session type gaps with
  readable reasons; offline whole-script checking is atomic
  (bad script → zero entries on the band); why() chains run
  1..n under threaded just pointers. THE DERIVATION TABLE'S
  THREE CONSTRUCTS ARE ALL NOW MEASURED: constraint solving,
  time functions, typed intents.
- The construct-derivation leg 2/3 landed
  (`conv/tape/tape_time_fn.py`, raw data
  `tape_time_fn.csv`, run log `TAPE_TIME_FN_LOG.txt`): time
  functions as fold is no longer a theoretical statement —
  the band is time's causal source (5 future anchors appended
  after probing leave the old cursor's signal byte-identical;
  cursor moves slice it — 3 distinct values at the
  boundary-sensitive probe), the clock supplies continuity
  (Lipschitz within the truth's bound), undo as cursor move
  beats the Path C inverse stack by 214× at 10k anchors, the
  snapshot cache reconciles and catches pollution, and the
  fold's evaluation locality holds 1k→100k anchors (×1.58)
  against the no-fold replay's ×4002.
- The construct-derivation leg 1/3 landed
  (`conv/tape/tape_constraint_fold.py`, raw data
  `tape_constraint_fold.csv`, run log
  `TAPE_CONSTRAINT_FOLD_LOG.txt`): constraint solving as a
  fold-budget step is no longer a theoretical statement — the
  solve step costs ride the arrangement scale (0.10→0.65 ms for
  12→48 panels), NOT the band length (flat across ×10 entries,
  median-of-5), with 0.8 µs pre-append assertions blocking
  invariant violations at the band, and tightened budgets buying
  cheaper relaxed solves (40 steps → 1 step: 1.20 ms → 0.07 ms)
  instead of late frames.
- The strong-judge leg closed TWO more registered gaps
  (`conv/tape/tape_lod_recovery.py`, raw data
  `tape_lod_recovery.csv`, run log `TAPE_LOD_RECOVERY_LOG.txt`):
  the LOD weak judge is retired by a BIDIRECTIONAL ladder —
  press-up degrades (monotone, the old criterion kept because it
  locks the fact), press-down RECOVERS (2 rise frames; recovery
  rides a fresh FrameBudget per frame — decide()'s never-rise
  shape is registered kernel behavior, so recoverability's
  carrier is budget-history reset, a session event), recovery is
  NOT FREE (245 anchors @ STALE → 8 anchors @ FULL, supply paid
  1/30), honored 100% both directions, four tiers
  pixel-distinguishable (min pairwise SAD 8.3e-4); and the anim2
  boundary is reproduced as a PIXEL-LEVEL runtime mechanism: the
  P4 joint-extreme sparse supply's pixel error is VISIBLE
  (SAD 0.019 — the render backend sees 63.3 px of RMSE, it does
  not mask the boundary), the re-bucketed supply (one phys.step
  true-state entry per frame) zeroes it byte-exact and runs
  120/120 FULL under the dropping budget — the boundary is the
  LOD ladder's natural application face, cashed in pixels.
- The pair's SECOND half landed too (the periodic-snapshot leg,
  `conv/tape/tape_periodic.py`, raw data `tape_periodic.csv`, run
  log `TAPE_PERIODIC_LOG.txt`): a checkpoint entry (SNAPSHOT_KIND)
  every D=1000 entries carrying that seq's full-fold appearance —
  ANY past moment's appearance rebuilds from [latest snapshot +
  the window after it] in true O(W). Measured: anchored rebuild
  p99 = **0.161 ms at 5×10^5 entries vs the full fold's 86.9 ms
  (~540×, constant across rungs — decoupled from session length)**;
  checkpoint overhead 0.0048 ms/entry. ADR-0051 Q3's registered
  pair (operation compaction + periodic snapshots) is now BOTH
  landed, the compaction half kernel-grade (laws 9).
- The kill line itself is now MOVED by the truncation-compaction
  leg (`conv/tape/tape_compaction.py`, raw data
  `tape_compaction.csv`, run log `TAPE_COMPACTION_LOG.txt`): the
  pre-window history folded into a `__snapshot__` entry, the tape
  rebuilt as [snapshot + kept window], appearance equivalence
  asserted every compaction round against an analytic reference —
  measured **1.21 MB flat at 5×10^5 entries vs the 210.85 MB
  uncompacted baseline (174× reduction), memory bounded by the
  window rather than session length**. The mechanism is now
  KERNEL-GRADE (the follow-up landing): `Tape.compact()` in
  `tape_kernel.py` with cursor safety (compaction refuses while
  the cursor sits in the past — it may not cut "now"), just
  re-pointing (cross-segment pointers re-aimed at the snapshot,
  in-window pointers keep their structure), protocol-snapshot
  alignment, and atomicity (a rejected compaction leaves the tape
  unchanged); the law battery's laws 9 group (15 assertions,
  tape_tests 52/52) pins the contracts, and the compaction leg's
  own rebuild path retired in favor of the thin reducer wrapper —
  its measurements now test the kernel mechanism itself. The
  remaining honest boundary: why-chains into the compacted history
  terminate at the snapshot by design. The fold postures WERE
  re-measured by the companion leg
  (`conv/tape/tape_compaction_fold.py`): the compacted tape's
  full-fold p99 = 0.10 ms, constant across all rungs (vs the
  same-length uncompacted reference's 56.6 ms at 5×10^5) — the
  appearance path went O(n) → O(W+1), equivalence asserted per
  rung.

## References

- The tape line's research record:
  [`conv/tape/tape-paradigm theoretical derivation and code-implementation verification.docx` / `.pdf` ↔ retired at 2ccdc65](https://github.com/oldaying/Planex/blob/2ccdc65/conv/tape/)
  (the axiom-to-contract-to-law derivation, the construct-mapping
  table, the performance tables) and
  [`conv/tape/README.md` ↔ retired at 2ccdc65](https://github.com/oldaying/Planex/blob/2ccdc65/conv/tape/README.md) (the
  verification-state tables and the "next step if and only if"
  condition this ADR satisfies).
- The head-to-head's other side:
  [`measurements/e2-tearing-leg/RESULT.md`](../../../instruments/intentflow/observations/e2-tearing-leg/RESULT.md)
  (the shipping engine's measured 500/500 torn, 1000 diamond
  recomputes — the numbers this ADR's leg replays against).
- The governance chain: [ADR-0036](../validated/ADR-0036-paradigm-check-template.md)
  (the paradigm check this ADR runs against the tape paradigm),
  [ADR-0035](../accepted/ADR-0035-conversation-kernel-spike.md)
  (the quarantine discipline Decision 8c, unchanged here; the
  promotion-criteria precedent this leg's shape follows),
  [ADR-0037](../proposed/ADR-0037-epoch-journal-tw5.md) (the first
  filled P1–P7, whose answer format this ADR's section follows),
  [ADR-0048](../accepted/ADR-0048-adr-0009-disposition.md)
  (the disposition citing turn/uptake semantics — the derivation-
  principle precedent).
- External: Kuhn, *The Structure of Scientific Revolutions* (2nd
  ed., 1970), ch. V "The Priority of Paradigms" — the
  defaults-bundle account ADR-0036 operationalizes and this ADR's
  P-answers instantiate for one candidate paradigm.

## HISTORY

- 2026-12-09 — Proposed (this document). The paradigm-check leg
  (`conv/tape/tape_e2_tearing.py` + `tape_e2_tearing.csv` +
  `TAPE_E2_LOG.txt`) filed in the same window; the leg's numbers
  are quoted in Decision 2 and Refutation Criteria 1.
- 2026-12-09 (same window, later commits) — Two follow-up legs
  filed under this ADR's umbrella: the C port of the paradigm-check
  leg (`conv/tape/c/tape_e2.c` + `tape_e2_tearing_c.csv` +
  `TAPE_E2_C_LOG.txt`, column-for-column parity with the Python
  leg — the same-face discipline applied to this ADR's own
  evidence) and the criterion-4 baseline leg
  (`conv/tape/tape_memory_ceiling.py` + `tape_memory_ceiling.csv` +
  `TAPE_MEM_LOG.txt` — the uncompacted growth law measured:
  0.4209 MB / 1k entries, R² = 0.99997, 421 MB extrapolated at
  10^6 entries). Known issues updated in the same window.
- 2026-12-09 (the third face, later the same day) — The TS face
  landed (`conv/tape/ts/tape_e2.ts` + `TAPE_E2_TS_LOG.txt`): bun
  PASS, node PASS, `tsc --noEmit --strict` zero errors, column-for-
  column parity (push 1000/500 torn, tape 0/500/500). The
  same-face discipline is now complete on this ADR's own evidence
  (Known issues updated accordingly: the third face was the
  registered debt, now paid).
- 2026-12-09 (the kill line moved, later the same day) — The
  truncation-compaction leg landed
  (`conv/tape/tape_compaction.py` + `tape_compaction.csv` +
  `TAPE_COMPACTION_LOG.txt`): 5×10^5 entries at 1.21 MB vs the
  210.85 MB uncompacted baseline (174× reduction, memory bounded by
  the window), appearance equivalence asserted every compaction
  round. Criterion 4's gap is now mechanism-addressed at the
  application layer; the kernel-grade API remains registered future
  work (Known issues updated in the same window).
- 2026-12-10 (the kernel-grade landing, next morning) —
  `Tape.compact()` landed in `tape_kernel.py` itself: cursor
  safety (refuses while the cursor sits in the past), just
  re-pointing (cross-segment pointers re-aimed at the snapshot,
  in-window structure preserved), protocol-snapshot alignment,
  atomicity (a rejected compaction leaves the tape unchanged).
  The law battery gained the laws 9 group — 15 assertions,
  tape_tests 52/52 — and the compaction leg's own rebuild path
  retired to a thin reducer wrapper over the kernel mechanism:
  its 174×/window-plateau measurements now test the kernel, not
  the leg's replacement code.
- 2026-12-10 (the pair completes, same morning) — The
  periodic-snapshot leg landed (`conv/tape/tape_periodic.py` +
  `tape_periodic.csv` + `TAPE_PERIODIC_LOG.txt`): anchored
  rebuild p99 0.161 ms at 5×10^5 vs the full fold's 86.9 ms,
  constant across rungs; checkpoint overhead 0.0048 ms/entry.
  Q3's registered pair — operation compaction + periodic
  snapshots — is now both landed. Two of the leg's own
  implementation defects were caught by its own readouts (the
  O(n) snapshot lookup; the midpoint-blind binary search).
- 2026-12-10 (two more gaps closed, same day) — The strong-judge
  leg (`conv/tape/tape_lod_recovery.py`): the LOD weak-judge gap
  and the anim2 boundary gap both closed — bidirectional
  recoverable ladder (J1–J5) + the P4 boundary reproduced at
  pixel level with the re-bucket supply zeroing it byte-exact
  (B1–B3). Of the four gaps Q3 registered alongside the pair,
  what remains open now: the render-backend claim is already
  pixel-real (`tape_render.py`'s PIL canvas was never
  curves-only in substance — the ADR's 'polyline/catmull only'
  clause referred to the projection vocabulary's interpolation
  modes, which the strong-judge leg now exercises across four
  pixel-distinguishable tiers), and the construct derivations
  (constraint solving, time functions, typed intents) remain
  theoretical statements — the next honest legs.
- 2026-12-10 (construct 1/3 measured) — The constraint-solving
  construct leg (`conv/tape/tape_constraint_fold.py`): the
  derivation-table path (assertions at append + budgeted solve in
  fold + arrangement as derivation) landed with all five
  verdicts, three consecutive runs; solve cost flat across ×10
  band length under the correct incremental posture. CAVEATS
  updated: of the three theoretical construct derivations, one
  is now measured; time functions and typed intents remain.
- 2026-12-10 (construct 2/3 measured) — The time-function
  construct leg (`conv/tape/tape_time_fn.py`): signal(t) =
  fold(band[:cursor], clock) landed with all five verdicts
  across three consecutive runs; four first-draft judge
  errors (zero-point probe, non-boundary probe, too-small
  contrast arm, off-interval pollution) caught by the leg's
  own readouts and re-designed. CAVEATS updated: typed intents
  as session types is the one remaining theoretical construct.
- 2026-12-10 (construct 3/3 measured — the derivation table
  closes) — The typed-intent construct leg
  (`conv/tape/tape_typed_intent.py`): single-message type →
  whole-protocol session type measured as a containment (3/3
  violation classes in the per-message validator's blind spot,
  all gapped with readable reasons; atomic offline checking;
  why() chains 1..n). All three construct derivations of the
  report's mapping table — constraint solving, time functions,
  typed intents — are now measured. CAVEATS updated: the
  strict-containment claim now rests on measured legs for the
  full mapping table, not on the corpus-idiom replay alone.





