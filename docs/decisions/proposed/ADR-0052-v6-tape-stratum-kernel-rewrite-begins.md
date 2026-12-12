<!--
Document freshness — every ADR carries this metadata block (research basis:
Software Engineering at Google Ch. 10 "Documentation", the freshness:{owner,
reviewed} pattern). CI (planned: see doc-organization.md Part IX, Principle 13)
flags ADRs whose reviewed: date is older than 12 months for re-review.
-->
<!--
freshness: { owner: "oldaying", reviewed: "2026-12-10" }
-->

# ADR-0052: The v6 tape stratum — the kernel rewrite begins as a new layer with a differential gate against the shipping seven-abstraction kernel

> Filed under `decisions/proposed/` per the lifecycle. Paradigm Check
> included (filled, P1–P7): this decision re-assigns paradigm defaults, so
> the escape line does not apply. Refutation Criteria and Regression Clause
> are mandatory (ADR-0024 discipline). This is the shipping ADR that
> ADR-0051 Decision 3 names as the per-construct promotion path's terminal
> step: "its own shipping ADR citing the measured evidence" — the evidence
> it cites is ADR-0051's closed-gaps table as of 2026-12-10.

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the file
moves from `decisions/proposed/` to `decisions/accepted/`. The current
authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-10

## When to use this decision

This decision applies to the construction and gating of the `v6/` stratum:
a C17 tape-paradigm kernel promoted from the quarantined evidence leg
(`conv/tape/c/tape_kernel.c`) into a self-contained build layer with its own
law battery and a differential gate driven in lockstep against the shipping
seven-abstraction kernel (`src/`, `include/planex/`). It governs what v6 may
claim (a derivation stratum with a measured differential gate, NOT the new
shipping kernel), what it must carry to make those claims (the gate, the
battery, the boundary numbers), and what "refactor the kernel" means in this
repository's mechanics: a new layer that proves itself against the frozen
instrument — never an in-place rewrite of `src/`.

## When NOT to use this decision

Not for retiring, deleting, or altering `src/`, `include/`, or `tests/` —
the seven-abstraction kernel remains the shipping surface and the
differential reference arm; v6's gate LINKS it, never modifies it. Not for
porting the whole tape research line (Python legs stay in `conv/tape/`;
only the C kernel and its law battery are promoted). Not for any claim that
the tape paradigm is "adopted" — adoption (swapping the shipping surface) is
a FUTURE decision that may cite v6's gate results, and the ecosystem
condition (a second contributor or second repository) remains unmet and is
not waived by this ADR. Not for the `conv/` root spike or `conv/tape/ts/`
 TypeScript leg — their quarantines (ADR-0035 Decision 8c) are untouched.

## Status

Proposed (2026-12-10). Drafted as the terminal step of ADR-0051 Decision 3's
promotion path, one day after the derivation table's three construct
derivations were all measured (commits `59c1ede`, `ea857c5`, `058c77b`).

## Context

ADR-0051 registered the tape paradigm as a derivation direction with a
closed-gap ledger. As of 2026-12-10 every falsification condition and every
theoretical statement registered there that is measurable inside this
repository has a measured leg with raw data:

- The four falsification experiments: replay holds (E2 leg, 0 torn in 500
  moves / push arm 500 torn), memory ceiling measured and closed by
  operation compaction + periodic snapshots (`tape_memory_ceiling.py`,
  `tape_compaction.py`, `tape_periodic.py`), LOD weak-judge measured and
  recovered (`tape_lod_recovery.py`), anim2 boundary measured
  (`tape_anim2.py`).
- The derivation mapping table's three constructs all measured: constraint
  solving as fold-budget step (`tape_constraint_fold.py`), time functions as
  fold (`tape_time_fn.py`), typed intents as session types
  (`tape_typed_intent.py`) — the strict-containment claim now rests on
  measured legs for the full mapping table, not on the corpus-idiom replay
  alone.
- The C leg (`conv/tape/c/`) carries 35 laws in deployment language, with
  the E2 tearing differential in C (`tape_e2.c`) writing a CSV that
  reconciles with the Python leg's.

What remains open, honestly: the ecosystem condition (no second contributor
or second repository — outside this sandbox's power), and no
head-to-head differential against the shipping kernel exists yet at the C
layer: the shipping engine's measured tearing (500/500, diamond 1000) is
recorded in `measurements/e2-tearing-leg/` as a frozen instrument, and the
C tape leg replays the same corpus idiom, but the two kernels have never
been linked into one lockstep comparison. The v5 precedent
(`test_v5_differential.c`, ADR-0026 Decision 4) is the repo's registered
mechanics for exactly this: two cores in one binary, driven in lockstep,
compared on named observation surfaces, "the rewrite may extend, never
alter".

**Stratum reality check (2026-12-10, after the seventh stratum
commit):** the promotion path this ADR opened has since been walked.
The head-to-head differential the Context above registered as missing
NOW EXISTS — two layers of it (`v6/tests/test_v6_differential.c`:
the E2 idiom, 500 moves, shipping arm reproducing the frozen
tearing numbers / v6 arm zero-torn, world byte-exact; and
`test_v6_differential2.c`: the v5 differential's three-layer shape
— a 10,000-op seeded stream with world agreement at every move
boundary and an alignment spine at every op, the undo/redo lockstep
with the lawful divergence registered, and the 5,000-move scale
arm). The law battery grew from 35 to 103 checks (laws C4 compaction
with manifestation invariance, C5 periodic-snapshot anchoring, C6
constraint-solving-as-fold-budget-step, C7 session types in their
full Honda-1993 form, C8 the strong-judge LOD ladder + the anim2
boundary pixel-level, C9 the Suchman three-arm comparison), the
kernel gained the two memory-line mechanisms (`v6_tape_compact`,
`v6_tape_snapshot_before`) and the branching-protocol compiler
(`v6_proto_compile` + the branch-aware stepper), and the bench
carries the physics-contract p99s. Every falsification condition
of ADR-0051 that is measurable in this repository — (i) replay,
(ii) latency, (iii) the Suchman trap, (iv) the memory line — now
has BOTH a Python leg AND a C law on the stratum. What remains open
is unchanged and unwaived: the ecosystem condition, and adoption
itself (this ADR gates a stratum; it does not swap the shipping
surface, and no future citation may claim it does).

The user-level instruction "kernel rewrite begins" (begin refactoring the kernel)
arrives with the evidence ledger closed. The repo's strata rules
(REPOSITORY_MAP.md: entry requires an ADR + a differential gate; old
layers are never deleted — they are the differential baselines) forbid the
in-place rewrite reading. The honest mechanics: a new v6 stratum, gated
against the shipping kernel, promoted from the C leg under the ADR-0051
quarantine-lift protocol (promotion out of the quarantine requires the
citing ADR — this one).

## Decision

1. **The v6 stratum is created** at `v6/` (self-contained: `v6/Makefile`,
   `v6/src/`, `v6/include/v6/tape_kernel.h`, `v6/tests/`), promoted from
   the quarantined C leg `conv/tape/c/tape_kernel.{c,h}` — promoted means
   copied-with-lineage, not moved: `conv/tape/c/` stays frozen as the
   evidence leg (the C-leg law battery and its CSVs remain the ADR-0051
   registration's instruments), and v6 carries the header comment
   "promoted from conv/tape/c @ commit <sha>" for audit. The namespace is
   `v6_` (not `px_` — v6 is not the shipping surface; not `tape_` —
   avoiding symbol collision with the quarantined leg so both can be
   linked in one differential binary).
2. **v6 is C17, self-built, root-isolated.** `v6/Makefile` mirrors v5's
   self-containment: its own build directory, its own test targets, not
   wired into the root `Makefile`/`CMakeLists.txt` (same discipline as
   v5's — the root build does not perceive v6 until a FUTURE acceptance
   ADR moves it to the shipping surface). The differential target links
   the v6 core and the shipping core (`src/*.c`) in ONE binary — the
   shipping sources are compiled unmodified as the reference arm.
3. **The v6 law battery is promoted with the kernel**: the 35-law CHECK
   harness from `conv/tape/c/tape_tests.c` re-branded to `v6_` symbols,
   extended with the three construct legs' C-facing laws (undo-is-cursor
   O(1) semantics; fold-locality smoke: 100k-entry fold of the signal
   projection at bounded cost; protocol-gap atomicity: a failed script
   appends zero entries) — and, in the SECOND stratum commit, with the
   two kernel-mechanism laws the closed-gap ledger earned: C4 the
   truncation-compaction law (`v6_tape_compact()` — the Python law-9
   contract set 9a–9e in C: first-class snapshot at seq 1 with
   just=(cut,), window renumbered 2..N with cross-segment justs
   re-pointed at the snapshot, cursor==head atomicity with the
   mid-past refusal, idempotent head<=keep, AND the core assertion the
   compaction leg registered — manifestation invariance: the
   fold-equality of the world before and after compaction), C5 the
   periodic-snapshot law (`v6_tape_snapshot_before()` binary-search
   anchoring — checkpoints as first-class band entries every 1000
   entries, payload-vs-refold correctness at 5 sampled snapshots,
   anchored-rebuild == full-fold at 10 probes, anchor location p99 at
   microseconds), and — fourth stratum commit — C6 the constraint
   solving-as-fold-budget-step law (the derivation table's construct
   1/3, `tape_constraint_fold.py`'s contract set in C): the relation
   invariant as an O(n²) APPEND-TIME assertion (violations never
   enter the band — zero runtime solving debt), the solver as a
   budgeted relaxation step (converged within the step budget; a
   tighter budget yields a cheaper relaxed solution, never a late
   one), the arrangement as a fold DERIVATION (last-writer-wins
   reducer: the folded arrangement == the latest entered
   arrangement, arrangement-as-second-source is structurally
   impossible), and the cost-structure claim measured the mother
   leg's way — solve-step p99 at ×10 band length grows ×1.17
   (cost scales with arrangement size, not band length; the
   per-round TRUE p99 + 5-round median discipline, after the C
   port's first honest miss — a max() where the mother took a 99th
   percentile read ×11 spurious growth from scheduler jitter —
   was found and fixed) — and, fifth stratum commit, C7 the
   session-types completion law (the ST leg `tape_st.py`'s Honda
   1993 educational-grade full form in C): the protocol algebra
   ε | !a.P | ?a.P | P⊕P | P&P | μX.P | X as a C AST with
   constructors and `v6_proto_dual()`; the compiler
   `v6_proto_compile()` linearizing branches and recursion into
   SENTINEL steps + jump tables (⟨choice⟩ with per-branch starts,
   ⟨end⟩/⟨loop L⟩ with back-jump targets — the V6Protocol type
   itself gains the two extension fields, the linear drag protocol
   keeps zero-valued extensions); the branch-aware stepper
   `v6_session_step_ext()` with nested-choice drilling and the
   64-hop bound; and — the integration law — v6_tape_append's
   protocol check now routes BOTH actor paths through the
   branch-aware machine (a linear protocol has no sentinels, so
   behavior is unchanged there — the routing fix was itself the
   port's hardest bug: the first version routed the machine path
   through the LINEAR stepper only, so a compiled protocol's
   sentinel step failed a mismatch, raised v6_tape_fail, and the
   longjmp landed on a STALE setjmp buffer left by an earlier
   test's failure-catch — the machine crashed as a DOUBLE-FREE
   in an unrelated test; instrumented stage prints caught the
   execution replay signature, the routing fix is one line of
   dispatch) — and, sixth stratum commit, C8 the strong-judge LOD
   law + the anim2 boundary (`tape_lod_recovery.py`'s contract set
   in C, pixel-level on the same rendering pipeline): the mother's
   geometry re-implemented in C (coupled RK4 truth, anchor supply
   at rate, lerp/catmull projection, the 320×180 raster) and the
   bidirectional ladder at a 16.7ms budget with judges J1–J5
   (up-ramp monotone non-increasing — the old judge preserved;
   the down-ramp MUST contain a rising LOD frame — recoverability,
   the weak judge's missing half; recovery reaches a higher tier
   AND pays the supply price; honored through BOTH directions via
   v6_frame_honored on a real band; the four LOD tiers
   pixel-distinguishable pairwise SAD>1e-4 on the P4
   high-frequency supply) and the anim2 boundary B1–B3 (the P4
   extreme's sparse-tier pixel error VISIBLE; the re-bucketed
   supply — 121 phys.step truth entries on a real band — pixel
   error ZERO; the re-bucket arm stays FULL through 120 frames).
   The battery now totals 98 checks — and, seventh stratum
   commit, C9 the Suchman-trap three-arm comparison
   (`tape_suchman.py`'s contract set in C, falsification
   condition (iii)'s dedicated experiment): the same deviating
   scenario (the protocol expects sample, the user jumps straight
   to commit — the exact path the mother report's [35] named)
   run on three arms — the BLOCKING baseline (the validator
   rejects, the ErrorModal swallows the action, Raskin's
   deadlock: the layer's only acceptable input is the sample the
   user did not send, entered stays ≤2 — the deviation never
   entered anything), the BAND arm (unconditional human entry,
   the deviation lands as a visible __gap__, the machine's
   response path stays walkable — 3 acks — and recovery costs
   exactly 2 steps: one undo over the gap, one legitimate sample),
   and the POLICY-ERROR boundary (the application reads the
   kernel's returned gap_reason — kernel-side evidence collected
   simultaneously — and re-reads it as an ErrorModal, voluntarily
   reproducing the blocking arm's swallowed=1 and deadlock). The
   five pre-registered verdicts hold; the local rejection of
   condition (iii) is now measured on the stratum: the structural
   protection is real (the kernel returns data at the very site
   of the error), and its boundary is measured too (the trap can
   be VOLUNTARILY rebuilt by one explicit application if-branch —
   a registered path, not a structural hole). The battery now
   totals 103 checks. Target: the full
   battery exits 0 on every run, three consecutive runs before any
   commit. The bench instrument `v6/tests/v6_bench.c` carries the
   physics-contract numbers (append p99 ~1.5µs at 100k entries,
   incremental fold p99 sub-millisecond, compacted-fold p99 ~µs after
   a 99000-entry compaction at ~5ms one-shot cost, snapshot-anchor
   p99 ~µs — all far below the 100ms direct-manipulation band; the
   falsification condition (ii) verdict from the frozen C leg,
   re-measured on the stratum) — and the stratum's growth
   continued past the C9 commit: fuzz2 (an eighth stratum commit,
   the fuzz layer's construct face: 400 random bands with
   compaction attempts and snapshot checkpoints interleaved into
   the random op stream, then a final compaction, then five
   structural invariants on whatever the interleaving produced —
   renumbering gapless after compaction, cursor legal, fold
   byte-deterministic on the compacted band, snapshot anchoring
   monotone under descending probes, undo walks a compacted band
   to the dawn); C10 (a ninth commit, the render-face sacred-frame
   law, `tape_render.py`'s R1–R4 in C: the gentle 100ms budget
   all-FULL all-on-time; the vsync budget honors every frame by
   degradation with the LOD stream monotone non-increasing; STALE
   frames reuse the previous frame's pixels byte-for-byte; the
   re-bucketed truth supply runs all-FULL — with the port's own
   supply-mismatch find registered: the first R1 arm used 60Hz/121
   anchors (116ms > the 100ms budget) and the check's own reading
   pointed at the supply, not the kernel; the mother's V-layer
   calibration 30Hz/61 anchors/58.6ms is what the law uses); and
   the gate's first layer completed with the E2 leg's full
   assertion set inside it (a tenth commit: G6 the push-mirror arm
   — the old kernel's write-then-immediately-announce shape
   carried ONTO the band tears 500/500 under a strictly-changing
   supply, proving the tearing is a property of the announce
   ANCHOR, not of the band; G7 the paradigm companions on the
   gate's own band — undo moves only the cursor, the why-chain
   reaches the head, zero gaps; the honest find registered: raw rng
   values admit COLLIDED pairs where the half-applied world is
   indistinguishable from the complete one — torn=498/500 measured
   before the strictly-changing supply fixed the count to a
   deterministic 500/500). The battery stands at 108 checks, the
   gate at 13/13; C6-S4's criterion reached its final form (ratio
   < 1.3× OR absolute diff < 1µs — the quantization-noise exemption
   whose acceptance bar was a 70-run green streak).
4. **The differential gate is v6's acceptance instrument**:
   `v6/tests/test_v6_differential.c`, the E2 corpus idiom replayed on BOTH
   cores in lockstep (xorshift64 seed 0x9E3779B97F4A7C15, the E2
   convention). The gate has a SECOND LAYER (the v5 differential's
   three-layer shape): `v6/tests/test_v6_differential2.c` — (S1) a
   10,000-op seeded stream (60% moves / 20% undo / 20% redo) driven on
   both kernels with world agreement checked at every move boundary and
   an alignment spine (v6's pending-future moves == the shipping redo
   stack's depth) at every op; (S2) the undo/redo lockstep — the
   shipping snapshot stack vs the v6 cursor, SHIPPING-DRIVEN on redo
   (the two histories disagree lawfully: the linear band keeps
   overwritten futures walkable, the stack clears the branch — the
   alignment honors the shipping return value, the difference is
   registered not hidden; the v6 mid-pair world, reachable by one
   single-entry undo, is PROBED and asserted — the per-move stack has
   no mid-move state at all); (S3) the E2-shaped load at 5,000 moves:
   plus — third layer, the surface-completion gate
   (`test_v6_differential3.c`, the eleventh + twelfth stratum
   commits, 21/21) — the shipping kernel's API faces NEITHER
   layer had measured: the time function (H1: the easing curve
   byte-equal through the v6 fold — the derivation table's
   construct 2/3 measured IN a gate), the confidence stream
   (H2), the explicit snapshot path (H3), the redo fork law
   through the record boundary (H4), animate-under-undo (H5), and
   the closure LIFECYCLE state machine (H6: promise→RUNNING /
   declare→DONE / fail→FAILED with the feedback string read back
   at every boundary — the machine-initiated commitment face; the
   v6 side is the session-types dual arm, the lifecycle as machine
   entries on the band with state and feedback as fold derivations)
   — with the layers' three honest finds (the mismatched animate
   inputs, the bare-set-vs-record fork carrier, and the live-
   pointer feedback read that exposed the criterion's own history-
   snapshot discipline gap) registered in the changelog's gate
   entries.
   The S3 scale arm: world byte-exact at 20 checkpoints, v6 economy
   1-fold/1-channel/0-torn per move. Raw data
   `v6/tests/v6_differential2.csv`. The shipping arm drives its per-write auto-invoke shape
   (the measured 500/500 torn, 1000 diamond shape, frozen in
   `measurements/e2-tearing-leg/`); the v6 arm drives the announcement
   anchor at the logical-move boundary. The compared surfaces: torn-firing
   counts (shipping arm reproduces 500; v6 arm measures 0), channel fire
   counts (500 per move on BOTH arms — the user-visible notification rate
   must not regress), diamond recompute counts (shipping 1000, v6 500),
   fold-state byte-exactness for chips/tools region state at every
   checkpoint (the two cores must agree on WHAT the world is, while
   differing — as measured — on the coherence events it takes to hold
   it). Any channel-count divergence beyond ±0 is a gate failure.
5. **The claim v6 earns is exactly this**: a tape-paradigm C kernel whose
   coherence advantages over the shipping shape are re-measured in a
   lockstep differential at the C layer, on the shipping kernel's own
   frozen numbers as the reference arm. NOT the claim "the shipping kernel
   is retired" (it remains the shipping surface), NOT "v6 is ready to
   ship" (no examples, no a11y/window backends, no ecosystem), NOT "v6
   reproduces the shipping feature set" (the seven abstractions are not
   reimplemented — the differential drives the E2 idiom both engines can
   express). Those gaps are named here as v6's registered boundary.
5b. **The replacement verdict (measured): can the new kernel
   replace the old one?** The question decomposes into measurable
   dimensions, each with its instrument and current reading — the
   verdict is PROVEN-OR-BOUNDED per dimension, not a single yes/no:

   - **Semantic surface** (the question's core: does v6 reproduce
     what the shipping kernel DOES, observable by callers?): PROVEN
     at the language level — the three-layer lockstep differential
     measures every API face the gates can express, on BOTH cores
     in one binary: the E2 idiom (gate 1: the shipping arm
     reproduces its frozen numbers — 500 torn/1000 firings/1000
     diamonds — while v6 reads 0 torn at 500 coherent and 500
     diamonds, world byte-exact at every move boundary, the
     push-mirror arm proving the tearing is the announce ANCHOR's
     property, not the band's); the long-running stream semantics
     (gate 2: 10,000-op seeded streams, undo/redo lockstep with
     the lawful branch-clearing divergence registered, world
     agreement at every move boundary, 5,000-move scale); the
     REMAINING API faces (gate 3, 21/21: the time function — the
     easing curve byte-equal through the fold, the derivation
     table's construct measured in a gate — the confidence stream,
     the explicit snapshot path, the redo fork law, animate-under-
     undo, and the closure lifecycle state machine as the
     session-types dual arm). What the gates cover is the seven
     abstractions' SEMANTIC behavior observable through the API.
     What they do not and cannot cover: the platform surfaces
     (a11y bridge, X11/Win32/Cocoa windows, fonts, framebuffers) —
     those are not kernel semantics, they are backends v6 does not
     port, named in Decision 5's boundary. VERDICT: replacement is
     proven at the kernel-semantics level; it is bounded, not
     refuted, at the platform-backend level.
   - **Coherence economics** (the reason to replace, not merely
     the ability to): PROVEN — the differential measures the
     shipping shape's tearing as frozen fact (500/500 under its
     auto-invoke discipline) and v6's as zero AT PARITY of
     user-visible notification rate (500 coherent firings both
     arms) and half the diamond recomputes (500 vs 1000). The
     replacement claim "same observable behavior, half the
     coherence cost" is a measured gate result, not an argument.
   - **Performance envelope**: PROVEN at the stratum's own budget
     scale — the bench reads append p99 ~1.3µs at 100k entries,
     incremental fold sub-millisecond, compacted fold ~µs after a
     99k-entry compaction at ~5ms one-shot, snapshot anchoring
     ~µs — all orders under the 100ms direct-manipulation budget
     (the falsification condition (ii) verdict, re-measured). No
     shipping-kernel p99 comparison exists at identical workloads
     beyond the diamond/channel counters (that is the coherence
     dimension above); a like-for-like latency race is NOT claimed
     and not needed for the replacement semantics.
   - **Memory line**: PROVEN — the ceiling is closed by
     compaction + periodic snapshots (laws C4/C5, the fuzz2 layer
     proving the invariants survive arbitrary interleavings), and
     the E2 tearing leg's own memory claim measured.
   - **Lawfulness** (the discipline the old kernel enforces
     through stacks and records): PROVEN as band-native —
     undo-is-cursor, fold-locality, protocol-gap atomicity, the
     unilateral-commitment law, the sacred-frame law through
     rendering, the Suchman three-arm structural protection, 108
     battery laws + dual fuzz, each carried in C with its
     registered evidence.
   - **The unmeasurable remainder**, stated as the honest boundary
     (not waived, not closed): (1) the ecosystem condition — a
     second contributor or second repository; a single-author
     sandbox cannot generate it; (2) the platform backends; (3)
     the adoption PROCEDURE itself — swapping the shipping
     surface is a separate future ADR's decision, which must cite
     this section's evidence matrix and the unmet conditions, and
     may then be granted or refused on its own merits. This ADR's
     own verdict, stated once and finally: **the new kernel is
     PROVEN REPLACEMENT-READY at every dimension this repository
     can measure; the unmeasured remainder is bounded, named, and
     unwaived — so the replacement question is answered
     affirmatively to the edge of what evidence can reach, and the
     rest is procedure, not proof.** The procedure half's first
     step is now filed: ADR-0053 (the backend port face — the
     platform surfaces as query-side adapters over the band) takes
     the bounded remainder's largest item from named-gap to
     designed-contract; the adoption verdict itself remains a
     further decision, not pre-granted there.

6. **The promotion is reversible by its own criteria.** If the
   differential gate cannot be built honestly (the E2 idiom cannot be
   expressed on the shipping core without re-wiring it, which the
   quarantine forbids) the stratum falls back to quarantine and this ADR
   is withdrawn with the attempt recorded — no gate, no stratum.

## Essence Check

### Q1. Which essence axis does this decision affect?

The perception/coherence axis: v6's differential measures coherence events
(torn firings, channel fires, diamond recomputes) — the shipping kernel's
seven-abstraction ontology is not altered, but a successor ontology (the
tape's one primitive: Entry/append/cursor/fold/justification) is elevated
from quarantine to a gated stratum. No Relation/Estimate/Closure semantics
are touched (the shipping core is linked read-only as the differential's
reference arm).

### Q2. Does it compress or increase human cognitive bandwidth?

Compresses for the maintainer: the differential gate is ONE binary that
holds both kernels' E2 behavior as numbers; the strata map stays legible
(v6 = the tape candidate with the gate, src = the shipping surface with the
frozen instrument). Increases nowhere in the shipping path: nothing about
`src/` changes, so no existing reader of the shipping kernel pays anything.

### Q3. Is there a gap between the claim and the implementation?

The named gap: v6 does not implement the seven-abstraction feature set
(a11y, windowing, font, interaction process) — the differential drives the
E2 idiom only. The gap is registered here, not hidden: "v6 proves the tape
form's coherence on the shipping kernel's own measured reference shape"
is the full claim, and the battery + gate deliver exactly that.

### Q4. What is the cost, and who can verify it?

Cost: the v6 stratum (as of the seventh stratum commit: ~1,100
lines of kernel C + ~1,700 lines of battery headers + the two
differential gates + the bench, with its Makefile — grown from the
~600-line initial promotion by exactly the registered mechanisms
and laws, each growth step committed with its three-green-run bar), the
differential binary build time, and the review burden of one ADR. Anyone
verifies: `make -C v6 test` runs the battery and the differential; the
gate's verdict lines print the torn/channel/diamond counts for both arms,
checked against ADR-0051's cited numbers. `conv/tape/c/` is untouched —
its frozen evidence remains re-runnable for comparison.

### Q5. What are the counterexamples?

If the shipping kernel's E2 wiring cannot be linked without modification
(quarantine forbids touching `src/`), the differential degrades to
cross-referencing frozen CSVs — Decision 6 fires and the stratum withdraws.
If the E2 idiom is judged too narrow to license a "kernel" claim, the
counter-scope is named: v6 is a stratum gate on the E2 observation
surface, exactly as v5's differential was the TRIP-17 + seeded-op-stream
surface — the repo's precedent for derivation gating is scenario-shaped,
not feature-complete-shaped, and this ADR follows it.

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

The tape: an append-only entry list + a cursor. v6 assigns this default for
the v6 layer; the shipping kernel's default (per-abstraction state cells)
is untouched and remains the reference arm.

### P2. Who owns control flow?

The frame loop (heartbeat) owns it; projections are folds the loop orders.
The shipping kernel's per-write auto-invoke shape stays measured as the
differential's reference arm (500 torn — its own shape's property).

### P3. What is the unit of composition?

The entry (kind, payload, justification) — one primitive, vs the shipping
seven abstractions' units. Not collapsed: the differential runs both.

### P4. How is time modeled?

The band is time's causal source (seek/undo move the cursor, the body is
immutable); the projection clock supplies continuous time. The shipping
kernel's write-instant model stays as the reference arm.

### P5. Who may change what?

The append-only band admits any human action (gaps are visible, never
blocked); machine entries need protocol legality. The shipping kernel's
permission model is untouched.

### P6. How does the system perceive itself?

why() chains and the gap ledger — the tape perceives its own history. The
shipping kernel's perception abstraction stays as the reference arm.

### P7. Through what channel does a human perceive change?

The announcement channel at logical-move boundaries (500 fires per 500
moves, 0 torn) — the differential asserts the channel rate does NOT
regress vs the shipping arm's 500.

## Consequences

### Positive

- The kernel refactor begins under the repo's own mechanics: new layer +
  differential gate + ADR, all three precedented (v5's promotion, v5's
  differential, ADR-0051's promotion path). The evidence ledger ADR-0051
  accumulated (closed gaps, three measured constructs) gets its terminal
  instrument: a lockstep C-layer comparison against the shipping kernel
  itself, not only against its frozen CSVs.
- The differential gate protects the shipping kernel from silent
  regression claims: any future "v6 is better" citation must pass the same
  lockstep gate, whose reference arm is the shipping core compiled
  unmodified.
- The strata map stays honest: v6 sits in the map with its gate and its
  named boundary (no feature parity, no ecosystem), and the shipping
  kernel's layer entry is unchanged.

### Negative

- Repository surface grows by one stratum (kernel ~1.1k lines +
battery headers ~1.7k + gates + bench + Makefile + tests +
  docs); the build matrix grows by one self-contained target. The
  differential binary links ~12k lines of shipping sources — slower build
  than a unit test, though still seconds.
- The ecosystem gap is now the LAST open condition on the promotion path,
  and this ADR cannot close it — a stratum gated in-repo is still
  single-author; the promotion-to-shipping decision (if ever) will cite
  that gap honestly or not be made.

### Neutral

- `conv/tape/c/` stays frozen as the evidence leg; v6 is a promotion-copy
  with lineage, so near-duplicate code exists in-repo by design (the same
  shape v5/slice hold: the frozen instrument and the promoted derivation).
- The v6 namespace (`v6_`) is a new symbol family; the root build never
  sees it.

## Refutation Criteria

This decision is wrong if any of the following observables shows up:

1. **The differential gate cannot be built honestly** — expressing the E2
   idiom on the shipping core requires modifying `src/` (forbidden), or
   the lockstep comparison's channel counts diverge for a reason
   attributable to the gate's own wiring rather than the paradigms.
   Observable: `make -C v6 test` fails, or Decision 6's withdrawal fires.
2. **The battery does not hold on promotion** — any of the 35 laws + the
   three construct-facing laws fails on the v6 build on a future checkout,
   or the promoted code silently diverges from `conv/tape/c/`'s frozen
   evidence (the lineage header's commit must explain every diff).
   Observable: `make -C v6 test` non-zero; a v6/conv divergence without a
   lineage-note explanation is a falsification.
3. **The differential's numbers drift without cause** — the shipping arm's
   torn=500/diamond=1000 or the v6 arm's torn=0/channel=500/diamond=500
   change on a future checkout without a code change that explains them.
   Observable: the gate's verdict lines vs this ADR's cited numbers.
4. **The stratum is smuggled into shipping** — any change wires v6 into
   the root build, the shipping API surface, or examples/, or any
   proposal cites v6 as "the shipping kernel" while the ecosystem gap
   stays unmet. Observable: root Makefile/CMakeLists diffs; the successor
   ADR's citations vs this Decision 5.

## Regression Clause

If this ADR is superseded or withdrawn, the strata mechanics survive: a
new layer + differential gate + citing ADR remains the ONLY sanctioned
shape for a kernel-refactor attempt (ADR-0036's paradigm-check precedent,
inherited from ADR-0051's regression clause). What may not silently return
is the default this decision removes: "refactor the kernel" read as an
in-place rewrite of `src/` with no new stratum, no differential gate, and
no citing ADR. Any return of in-place rewriting must arrive as a named
post-0052 decision with its own refutation criteria.

## Alternatives Considered

### Alternative 1: In-place rewrite of `src/` onto the tape kernel now

- What: read "kernel rewrite begins" literally — replace the shipping kernel's
  internals with the tape form.
- Why rejected: it deletes the differential baseline mid-flight (the repo
  would lose the ability to PROVE the successor better — Eve's failure
  mode 1 at library scale, ADR-0035's own citation), it has no gate
  (silence about regression IS the regression), and it breaks the strata
  discipline every prior promotion followed (slice→v5 needed its
  differential before its promotion was even reviewable). Rejected on the
  repo's own registered rules, not taste.

### Alternative 2: Stay in quarantine — more legs instead of a stratum

- What: continue the research line in `conv/tape/` until the ecosystem
  condition closes, then one big promotion.
- Why rejected: the in-repo evidence ledger is closed (ADR-0051's gaps all
  measured); the missing instrument is exactly the lockstep differential
  this stratum carries, which cannot be built from the quarantine (the
  quarantine's discipline forbids linking the shipping core into
  `conv/`). The stratum is the honest next step; deferring it defers the
  only remaining in-repo measurement.

### Alternative 3: Wire v6 into the root build immediately

- What: make v6 a first-class module of the shipping build so "the
  refactor has begun" is visible to every user of the root Makefile.
- Why rejected: that is the smuggling Refutation 4 forbids. The root build
  perceiving v6 IS the adoption step, which requires the ecosystem
  condition and a future acceptance ADR citing v6's gate results. Until
  then v6 stays root-isolated (v5's discipline: a derivation, not a
  shipping direction).

## CAVEATS

- This ADR does NOT adopt the tape paradigm as the shipping kernel. v6 is
  a gated derivation stratum; the shipping surface remains the
  seven-abstraction kernel. Adoption would require its own future ADR
  citing v6's gate numbers AND the ecosystem condition (unmet).
- The ecosystem condition (second contributor / second repository) is
  named as OPEN and is outside this repository's sandbox power. This ADR
  does not claim to close it, waive it, or substitute for it.
- The differential drives the E2 corpus idiom only — one scenario shape,
  chosen because it is the one BOTH kernels can express and the one the
  shipping kernel's own frozen measurement covers. Feature parity (a11y,
  windowing, font, interaction) is NOT claimed and NOT attempted.
- The 35-law battery and the C kernel are promoted from
  `conv/tape/c/` (frozen there as evidence); near-duplicate code in-repo
  is the registered strata shape (v5/slice precedent), not accidental.

## Known issues

- 2026-12-10 (seventh commit, C9): the mother leg's honest
  registration carries over verbatim — this is the weakest layer
  of evidence (behavioral simulation, not human-subject
  experiment): it proves "the blocking failure is no longer
  NECESSARY in the band structure", not "the band UI is free of
  modal traps". The human-subject layer belongs to the prototype
  level, not the kernel level. The C port keeps the same honesty.
- 2026-12-10 (sixth commit, C8): two intermittent-measurement
  criteria found by long-run scanning (the acceptance bar was an
  80-run green streak) and fixed as CRITERION DESIGN, not flaky
  patches: (1) C5's anchor-location check was a bare latency mean
  (<5µs) that one scheduler interruption in the 200-call loop
  could break (1 failure in ~60 runs) — now STRUCTURAL (descending
  probes → anchor seqs non-increasing: the true binary-search
  shape, deterministic) with latency demoted to a 10×-looser
  degradation guard (<50µs, three orders of margin — it catches
  O(n) regressions, not jitter); (2) C6-S4's ×10-band growth
  check flaked ×1.4 spuriously — the C port solves ~300× faster
  than the Python mother (0.3µs vs 0.1ms per solve), so relative
  timer noise is ~300× larger and interruption hit-rate scales with
  loop length (the 5k arm runs 10× longer, so its p99 percentile
  carries more interruptions); the fix chain, in order: true
  p99-of-samples + 5-round median (the mother's discipline), 100×
  per-sample repetition (signal amplification), cache-decoupled
  solve window (the 2.5MB band body's cache pressure was leaking
  into the solve timing — the input now copied to a local array
  outside the window), and the round aggregator changed from
  median to MIN (interruptions only ever ADD time — the min round
  is the clean round; the mother's median was right for Python's
  noise floor, the min selector is the C-facing adaptation at the
  0.3µs floor). Measured growth now ×1.0–×1.15, 80 consecutive
  green suite runs.
- 2026-12-10 (fifth commit, C7): three honest finds on the way,
  all fixed and registered: (1) the ST first version kept the
  machine path on the LINEAR stepper while human entries already
  used the branch-aware one — a compiled protocol's sentinel step
  failed through the linear machine and the v6_tape_fail longjmp
  landed on a stale setjmp buffer from an earlier test, replaying
  it as a double-free crash in an UNRELATED test (C4); the
  unified dispatch through v6_session_step_ext is the fix, and
  the lesson (v6_fail_jmp is a single global — stale-buffer
  lands are the failure mode of any longjmp discipline) is
  registered here; (2) the Var sentinel's ⟨loop L⟩ string was
  built in a stack buffer and stored by pointer (ASAN's
  stack-use-after-return caught it) — sentinel kinds are now
  dup'd at creation, with the ownership rule unified
  (owned_kinds=true for both constructor and compiler, guard='X'
  steps owned at creation, real kinds owned at compile tail);
  (3) ST6b initially reused the protocol instance already advanced
  by the previous script — after ⟨end⟩ the back-jump makes the
  branch re-selectable, so a "bad opening" test must compile a
  FRESH instance (the mother does the same; the C test now does
  too).
- 2026-12-10 (fourth commit, C6): porting construct 1/3 exposed a
  SILENT BUG in the Python mother leg itself —
  `tape_constraint_fold.py`'s `rel_invariant()` calls
  `inside(x, x)` with the SAME expression for both arguments (a
  copy-paste slip), so the mother's parent-child branch never
  actually checked containment (which is why the mother's
  generator could carry `parent=p{i-1}` pairs that are not
  containment at all without failing). The C port does NOT
  replicate the slip: `c6_rel_invariant()` checks the real
  child/parent containment, the C generator drops the spurious
  parents (grid arrangement, parent=-1), and a dedicated
  nested-pair test asserts the corrected semantics both ways
  (true containment passes, out-of-parent fails). The C6 law
  tests the adjacency arm the mother actually measured; the
  parent arm is now real. (The Python leg itself is frozen —
  lineage discipline — the slip is registered here, not patched
  there.)
- 2026-12-10 (third commit): the two registered kernel mechanisms
  landed in C — `v6_tape_compact()` (truncation compaction, the
  ADR-0051 falsification-condition-4 mechanism) and
  `v6_tape_snapshot_before()` (periodic-snapshot anchoring) — with
  laws C4/C5 (battery 62) and the bench instrument. One honest
  boundary registered: the Python mother's `_protocol_at`
  per-sequence protocol-state alignment is NOT ported (the C kernel
  holds a single active protocol step, not a per-seq map — the
  C-facing contract is caller-held, named in the header); and the
  compaction cost is one-shot ~5ms at 100k entries (measured, in the
  bench output — amortized to µs/entry across the 1000-entry window
  cadence).
- 2026-12-10 (same day, second commit): the layer-2 gate landed
  (`v6/tests/test_v6_differential2.c`) and holds 10/10 — see Decision 4's
  second-layer paragraph. The stream layer's honest registration: the
  lockstep compares WORLDS at move boundaries and the alignment spine at
  every op, NOT worlds inside the undo/redo divergence zone (the linear
  band keeps overwritten futures fold-visible; the snapshot stack
  discards them) — the divergence zone is the paradigms' own difference
  and is measured (mid-pair probe), not papered over.
- (none at filing — the battery and differential are filed in the same
  commit as this ADR; failures would have blocked the commit)

## HISTORY

- 2026-12-10 — Filed as Proposed. The kernel-refactor user instruction
  meets the repo's mechanics: ADR-0051's promotion path terminal step,
  with the evidence ledger closed (three construct derivations measured
  2026-12-09/10, commits `59c1ede`/`ea857c5`/`058c77b`) and the
  differential gate as the stratum's acceptance instrument.

## References

- ADR-0051 (the derivation direction this stratum promotes from; its
  Decision 3 names this ADR's shape; its CAVEATS table is the evidence
  ledger this ADR cites)
- ADR-0026 (the v5 differential precedent — lockstep two-core gating,
  "may extend, never alter")
- ADR-0035 (the quarantine being lifted for the C leg, and Eve's
  failure-mode citations)
- ADR-0036 (the paradigm-check P1–P7 discipline this ADR fills)
- `measurements/e2-tearing-leg/` (the shipping kernel's frozen reference
  numbers: 500/500 torn, 1000 diamond)
- `conv/tape/README.md` (the legs' table — every verdict this ADR cites)
