<!--
Document freshness — every ADR carries this metadata block (research basis:
Software Engineering at Google Ch. 10 "Documentation", the freshness:{owner,
reviewed} pattern). CI (planned: see doc-organization.md Part IX, Principle 13)
flags ADRs whose reviewed: date is older than 12 months for re-review.
-->
<!--
freshness: { owner: "oldaying", reviewed: "2026-12-07" }
-->

# ADR-0047: The blackboard agenda, above the turn but only inside it — knowledge-source volunteers within the open turn, never across the commit boundary (the reallocation-4 landing in conv/)

> Filed under `decisions/proposed/` per the lifecycle. Essence Check
> and Paradigm Check included: this decision registers an
> instrument extension inside `conv/` (ADR-0035's quarantine
> discipline unchanged — not wired into the root build or CI), and
> it is the SEVENTH ADR under the enforced paradigm-check regime
> (ADR-0036's promotion wiring). The registration behind it is the
> [2026-12-06 impact survey](../../research/2026-12-06-paradigm-impact-survey.md) §6.2 item 4
> (Coordination ← the blackboard agenda, ABOVE the turn; B4, F12),
> armed per ADR-0040's Decision 5 layer mapping as the natural next
> initiative-layer reallocation — the LAST item of the layer
> mapping's queue.

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-07

## When to use this decision

This decision applies to `conv/`'s blackboard layer (the knowledge
source, the board view, the write door, the agenda pump), its falsifier
battery (`conv/tests/test_cnv_blackboard.c`, the blackboard suite), and
the boundary discipline that makes volunteer extensibility and T2's
ordering compatible (volunteers within a committed turn, never across).
Anyone evaluating the reallocation queue, the blackboard reading of the
conversation kernel, what a corpus affordance's scheduling looks like,
or how the classic blackboard failure modes are bounded in a
turn-based kernel applies this ADR.

## When NOT to use this decision

This decision does NOT govern the shipping API or anything outside
`conv/` (the quarantine stands), does NOT change the kernel core or any
earlier conv/ layer (all unchanged — this is the fourth consecutive
view layer over the same v0.4.0 core, and the eight pre-0047 suites
re-fire byte-identical), does NOT claim the blackboard paradigm replaces
the turn (the survey's own B4 projection — the log as a coordinator for
heterogeneous minds, T2 demoted to heuristic — is TESTED here at
instrument scale and REFUSED at the boundary: the agenda schedules
volunteer opportunities inside the turn; the instant's algebra was never
demoted), does NOT implement Hearsay-II's expected-utility scheduling
(the deterministic priority schedule is a deliberate downgrade — the
zero-nondeterminism discipline outranks adaptivity), and does NOT
decide the remaining five reallocations of the survey's §6.2 (each is
its own registered next step; this ADR lands reallocation 4 only).

## Status

Proposed

## Context

- **The registered reallocation.** The impact survey's §6.2 item 4:
  "Coordination ← the blackboard agenda, ABOVE the turn (B4, F12).
  Volunteers within a committed turn, never across: the agenda
  schedules knowledge-source activations INSIDE the turn cycle, so
  T2's ordering survives at the commit boundary while volunteer
  extensibility arrives inside it." The find it rests on (§3 B4):
  Hearsay-II — independent knowledge sources watch a shared board of
  partial hypotheses; each opportunistically self-activates when it
  can improve the board; control is emergent scheduling — with the
  honest cost list the same paragraph carries: "starvation, thrash,
  non-determinism — the classic blackboard failure modes, all fatal
  to a UI frame budget." And the F12 revival (Salemi et al., arXiv
  2510.01285): "a central agent posts requests to a shared
  blackboard, and autonomous subordinate agents volunteer to respond
  based on their capabilities."
- **The registered boundary, which is the real content.** The survey's
  reallocation is not "adopt the blackboard"; it is the narrow form
  that a turn-based kernel can hold: volunteer extensibility INSIDE
  the turn, T2's ordering intact AT the commit boundary. The tension
  the survey itself named (B4: "T2's 'dependency-level order' becomes
  a heuristic scheduling preference — demoted from theorem to policy")
  is the thing this landing had to face, not paper over: the demotion
  is REFUSED at the boundary (the commit's propagation algebra is
  untouched; the agenda schedules only WHO STAGES WHAT inside the
  open turn), and the cost list (starvation, thrash, non-determinism)
  is answered structurally, not hoped away.
- **The constraint.** The zero-dependency discipline (integer-only,
  deterministic, replayable — no utility guesses, no clocks), the
  ADR-0035 quarantine, and the two traps: the bypass trap (a
  volunteer writing around the turn cycle would break T1 at the
  seams — the write door must be the kernel's own staging), and the
  vacuity trap (a "boundary" the battery never probes is decoration —
  the never-across refusal, the torn-pair invisibility, and the
  failure-mode bounds must all be runnable asserts).
- **The lineages.** The external instrument is the blackboard line
  (Erman, Hayes-Roth, Lesser & Reddy 1980 — Hearsay-II's opportunistic
  scheduling, at the search-hit landing level per the impact survey's
  B4 honesty ledger; Nii 1986 — the blackboard model and its
  evolution, full-text at
  https://stacks.stanford.edu/file/druid:wq294xf2945/wq294xf2945.pdf
  per the web excavation's W3 verification ledger; Salemi et al.
  2025 — the LLM-era revival, fetched by the survey's research
  agent). The internal lineages: ADR-0035's turn cycle (the boundary
  the agenda lives inside; T1/T2 the theorems that must survive), ADR-0037's epoch
  journals (the commit's read path, undisturbed), the impact survey's
  own coordinate system (§2's Q2: the scheduler as a control-flow
  answer — the agenda as the WITHIN-TURN scheduling answer the
  survey's matrix named), ADR-0040's Decision 5 (this is the queue's
  last item), and the deterministic-trace precedent (the label
  defense's constant tables; the trace buffer is the schedule made
  readable).
- **The forces.** The agenda could schedule by expected utility
  (Hearsay-II's own — adaptive, untestable, nondeterministic); or by
  deterministic priority (coarse, replayable). The volunteers could
  write directly (fast, bypassing the staging — T1's death); or
  through the kernel's own write path (the staging IS the discipline).
  The board could be a second data structure (the intent log BECOMES
  the blackboard — the survey's projection); or the turn's own
  staging, watched (no second store of truth, only a shadow).

## Decision

1. `conv/` (v0.8.0-conv) gains **the blackboard layer** —
   `cnv_blackboard.h` / `cnv_blackboard.c`: knowledge sources, the
   board view, the write door, and the agenda pump.
2. **The knowledge source**: a named volunteer — a TRIGGER (a pure
   predicate over the board view; the pump EDGE-DETECTS it: a source
   volunteers when its trigger BECOMES true, not while it stays true),
   an ACTIVATION (its contribution, staged through the write door),
   and a scheduling PRIORITY. The edge semantics are the load-bearing
   detail the battery debugged into existence: an unfired source whose
   level edges stays PENDING until it is CHOSEN — only the chosen
   source's edge is consumed (by firing) — so a cycle that picks the
   highest-priority edge never eats the lower ones; a falling level
   is always recorded (a later rise is a new edge for everyone); a
   failed activation RESTORES the pending edge (a refused pump does
   not erase the volunteer).
3. **The write door and the board view** (`cnv_bb_write`,
   `cnv_bb_value`): the volunteer's ONLY write path is the kernel's
   own `cnv_write` (the open turn's staging — derived words are
   read-only, staging replaces, the turn boundary validates), and the
   board view is a SHADOW over it: this turn's staged base writes
   layered over the committed values — Hearsay-II's evolving partial
   state, minus the second store of truth (the shadow is a view; the
   kernel remains the record). Derived words read their COMMITTED
   value on the board view — the derivation happens at commit, so a
   source triggered by a derived word is the CROSS-TURN volunteer:
   its work becomes visible only in the next turn's pump.
4. **The agenda pump** (`cnv_bb_pump`): inside an OPEN turn, drain
   the volunteers — one activation per cycle, the highest-priority
   pending edge, ties by registration order (deterministic: no
   clocks, no races, no utility guesses — Hearsay-II's
   expected-utility scheduler is deliberately NOT rebuilt), each
   source at most once per turn (the thrash bound, structural). The
   pump REFUSES a closed turn loudly: a volunteer's first write fails
   (the turn is not open), the pump aborts with CNV_ERR, no phantom
   activation is counted, and the pending edge survives for the next
   turn — **never across the commit boundary** is enforced by the
   kernel's own staging discipline and surfaced by the pump's
   refusal.
5. **The classic failure modes are structurally bounded** (Nii's own
   list, answered by construction and pinned by the battery): THRASH
   — the once-per-turn discipline bounds a within-turn oscillation
   at the source count, and the ping-pong pair's net effect CANCELS
   on the staging board (the final staged value equals the committed
   value: the commit memoizes to nothing — no log entry, no
   propagation, no visible change; the thrash paid its activations
   and moved nothing); STARVATION — the pump DRAINS (priorities
   order the schedule, never gate it: the priority-zero source fires
   within the same turn, last); NON-DETERMINISM — the schedule is
   priority-then-registration, and the whole scenario reproduces
   bit-for-bit.
6. **The blackboard suite is the falsifier battery**
   (`conv/tests/test_cnv_blackboard.c`, AQ–AT, 9 tests): AQ the board
   (registration, the queries, the deterministic schedule in both
   priority shapes); AR the boundary conditions (the within-turn
   cascade — three chained sources, one pump, one commit, one
   visible instant, staged invisible before it and visible on the
   board view; T1/T2 surviving the commit — observers fire once at
   the same instant, the derived word recomputes once, and the
   turn-2 commit does NOT recompute it when its source stood still
   (the change-driven memoization gate, measured); and NEVER ACROSS —
   the refused pump on the closed turn, the pending edge surviving,
   the cross-turn volunteer riding the NEXT commit); AS the failure
   modes bounded (the ping-pong pair cancelling; the three-source
   ring quiescing at the source count; the drain-all with the
   priority-zero source firing last but firing); AT the ledger
   (every activation a fire on its source, every write a commit
   rider, the log exactly the instants') and determinism.
7. **Quarantine unchanged**, the kernel core untouched (the fourth
   consecutive view layer over the v0.4.0 core), and the eight
   pre-0047 suites re-fire byte-identical.
8. **The layer mapping's queue is now EMPTY** — this is the closure
   note, not a claim about the research program: ADR-0040's Decision
   5 ordering has been executed end-to-end (T-W1 → ADR-0041, T-W2 →
   ADR-0042, T-W3 → ADR-0043, T-W7 → ADR-0044, T-W4 → ADR-0045,
   T-W6 → ADR-0046, reallocation 4 → this ADR, T-W5's follow-up
   validation → ADR-0036/0037 standing). What remains live is not a
   queue but the standing falsifiers: every landed battery.

## Essence Check

### Q1. Which essence axis does this decision affect?

None at the shipping or kernel-core level — the blackboard layer is
a scheduling view over the unchanged turn cycle. At the instrument
level only: what "coordination" means inside an open turn (a
deterministic agenda of volunteered sources, not a central plan),
and what the blackboard paradigm costs and buys when the commit
boundary is held (extensibility inside; the instant's algebra
untouched).

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions (cognitive bandwidth reduced):** the survey's B4
projection (five bullet points of what changes under the blackboard
paradigm) becomes one instrument with a boundary statement — the
reader sees exactly where the paradigm was adopted (inside the
turn) and where it was refused (the commit's algebra, the utility
scheduler); the classic failure-mode list (starvation, thrash,
non-determinism) becomes three battery sections with structural
answers; "volunteers within a committed turn, never across" stops
being a slogan and becomes a runnable refusal.

**Increases (cognitive bandwidth added):** the edge-pending
semantics (a volunteer's edge survives until chosen) is subtle
reading even with the comments; the board view vs the committed
view (two views of the same words) must be understood before AR1
makes sense; the knowledge-source vocabulary (trigger, activation,
priority, pump) is one more frame in the conv/ stack.

**Net assessment:** Compresses.

### Q3. Is there a gap between the claim and the implementation?

Claim = Implementation: the registered claim ("volunteers within a
committed turn, never across: ... T2's ordering survives at the
commit boundary while volunteer extensibility arrives inside it")
is the battery in order: the within-turn cascade (AR1 — three
volunteers, one instant), T1/T2 surviving (AR2 — observers once,
the derived word once, memoization measured), never across (AR3 —
the refused pump, the pending edge, the next turn's rider), the
failure modes bounded (AS), the determinism (AQ/AT). The subtle
part was earned, not assumed: the battery caught two real pump bugs
during its own writing (the edge-eating scan and the
failed-pump-eats-the-edge restore) — the instrument was falsified
by its own battery twice before it landed, which is the discipline
working, recorded in the code's comments.

### Q4. What is the cost, and who can verify it?

- **Cost:** one more layer in `conv/` (~170 + ~190 lines), a ninth
  suite (~470 lines), the conv/ battery now 133 tests across nine
  suites, and the edge-pending semantics as permanent reading load
  for the layer's maintainers.
- **Who can verify:** anyone with a C17 compiler — `make` in
  `conv/` reproduces all nine suites (133/133 at this landing,
  under `-Werror` and again under `-Wconversion -Wsign-conversion
  -Wshadow -Werror`).
- **Verification scenario:** AR3 — run the cascade, commit, watch
  the pump REFUSE the closed turn with a pending volunteer (D) in
  the wings, then open turn 2 and watch D's effect ride the new
  commit. That one test is the whole reallocation: volunteers in,
  never across, T2 intact.

### Q5. What are the counterexamples?

- The ping-pong pair is the standing counterexample to "volunteers
  are cheap": two sources paid two activations and moved NOTHING
  (the staging board cancelled their net effect) — the thrash
  hazard is real, bounded, and its cost is visible in the ledger.
- The priority-zero source in AS2 fires last — deliberately: the
  agenda drains, but ordering is real (a source that must go first
  needs its priority, not the agenda's mercy).
- The survey's own B4 projection (the log AS the blackboard, T2 a
  heuristic) is the counterexample this ADR refuses: tested at
  instrument scale, the demotion is unnecessary — the agenda inside
  the boundary buys the extensibility without touching the algebra.

**Scope statement:** This decision applies to `conv/`'s blackboard
layer and its battery. It does NOT apply to the shipping engine, any
claim about multi-agent systems at scale (Hearsay-II solved speech
understanding; this layer schedules integer writes inside a turn),
or the survey's remaining five reallocations (their own triggers,
their own ADRs).

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged — the append-only instant log remains the system of
record; the board view's shadow is a per-turn VIEW of the staging
(the kernel's own writes array, watched), never a second store:
deleting the layer loses the agenda, never a fact.

### P2. Who owns control flow?

REFINED — the kernel's turn cycle still owns propagation and the
app's loop still owns the pump (the caller opens, pumps, commits —
nothing preempts anything), but WITHIN an open turn the agenda now
orders the volunteers: deterministic priority-then-registration
scheduling replaces the caller's hand-written if-chains when the
app chooses to register sources. The agenda schedules
opportunities inside the turn; it never touches the instant's
algebra — the boundary is the refinement's own limit. The
ADR-0036 ledger's eighth default-diff.

### P3. What is the unit of composition?

Unchanged — the word; knowledge sources are named volunteers over
words, not a new unit (the source is a function pair and a
priority; the board is the words).

### P4. How is time modeled?

Unchanged — turns as epochs; the agenda's cycles are inside-turn
scheduling steps, never time quanta, and no clock is read anywhere
(the zero-nondeterminism discipline).

### P5. Who may change what?

Unchanged at the kernel — the volunteer's only write door is the
kernel's own staging (base words, open turn, replaced-on-restage,
memoized at commit); no permission moved, no law relaxed.

### P6. How does the system perceive itself?

EXTENDED — the agenda's ledger (activations, per-source fires, the
trace) joins the self-perception surface: the schedule itself is
now inspectable state (who fired, in what order, inside which
turn) — the blackboard's own accounting, deterministic and
replayable where Hearsay-II's was the whole mystery. The ADR-0036
ledger's ninth default-diff.

### P7. Through what channel does a human perceive change?

Unchanged — the layered family combination stands; this ADR arms
the initiative layer's coordination leg (the survey's own
allocation: the agenda ABOVE the turn), touching no channel.

## Consequences

### Positive

- The survey's initiative-layer reallocation lands in the only
  form a turn-based kernel can hold, and the form is CHECKED:
  volunteer extensibility inside (the cascade, the drain), the
  commit's algebra untouched (T1/T2 asserted, the memoization
  gate measured), the boundary enforced by the kernel's own
  staging and surfaced by the pump's loud refusal.
- The classic blackboard failure modes get structural answers with
  battery pins, which is the difference between adopting a
  paradigm and domesticating one: thrash bounded at the source
  count with its net effect cancelling on the staging board,
  starvation answered by the drain, non-determinism refused by
  construction (the utility scheduler deliberately not rebuilt).
- ADR-0040's layer-mapping queue is executed end-to-end: seven
  arms, seven ADRs, one ordering — the picking order is now a
  completed run, and the standing falsifiers (the nine conv/
  suites plus the root battery) are what remains live of it.
- The cross-turn volunteer (a source watching a DERIVED word) is a
  genuinely new instrument shape: the derived layer becomes a
  scheduling channel between turns, with the commit as its only
  crossing — useful far beyond the battery (any "react to what the
  commit computed" pattern is this source).

### Negative

- The edge-pending semantics are subtle (a volunteer's edge
  survives until chosen): the layer's maintainers carry the
  semantics, and the battery's own two first-run bugs are the
  proof the subtlety is real.
- One more layer, one more suite: the conv/ battery is nine suites
  and 133 tests — the reading load of the whole stack is now
  itself a documented cost (the ADR series' own negative
  consequence, compounding).
- The agenda schedules only staging; a volunteer that wants to
  affect the PROTOCOL (offers, uptakes) has no door — the uptake
  protocol remains outside the agenda by design (the boundary
  discipline cuts both ways), and a future protocol-source is its
  own decision.

### Neutral

- The board view is a shadow (a per-turn cache of staged writes):
  a third mirror in the conv/ stack (the session state, the page,
  the shadow), each with its own discipline — the mirrors are
  cheap; the disciplines are the price.
- The pump is caller-driven: no background activation anywhere —
  the app that never pumps has a board of volunteers who never
  fire, which is correct (the agenda is an affordance, not an
  engine).

## Refutation Criteria

This decision is wrong if any of the following is demonstrated:

1. **A volunteer crosses the boundary.** A knowledge source's
   effect visible outside its turn's single commit instant (a
   torn pair, a mid-turn visible write), or a pump that stages
   into a closed turn. Observable: AR's asserts.
2. **T2 does not survive.** A committed turn that recomputes a
   derived word whose sources stood still (the memoization gate
   broken by the agenda), or a derived word computed twice, or an
   observer firing mid-turn. Observable: AR2/AT1.
3. **A failure mode goes unbounded.** A within-turn oscillation
   that exceeds the source count, or a volunteered source that
   can never fire within its turn (starvation through scheduling).
   Observable: AS1/AS2.
4. **The schedule goes nondeterministic.** Two identical runs of
   the same board producing different traces or different
   activation counts. Observable: AQ2/AT2.

## Regression Clause

If a successor supersedes this ADR: the never-across boundary
survives (a successor letting a volunteer write outside an open
turn must name which T1 seam it chose to break); the write door
survives (a second write path around the staging must re-run the
whole instant battery); the drain survives (a successor agenda that
gates on priority must name the starved source it sentenced); the
deterministic schedule survives (a utility/adaptive scheduler must
carry its own reproducibility story, and the zero-nondeterminism
discipline is the bar); and the edge-pending semantics survive
(a successor that eats pending edges re-imports the bug the
battery caught). What may not return is the unexamined blackboard:
the paradigm adopted without its boundary statement and its
failure-mode bill.

## Alternatives Considered

### Alternative 1: the survey's B4 projection, whole

- What: the log becomes the blackboard; T2 becomes a heuristic
  scheduling preference; volunteers coordinate across turns freely.
- Why rejected: tested at instrument scale, the demotion buys
  nothing the boundary form lacks — the agenda inside the turn
  delivers the extensibility, and the algebra stays a theorem.
  The survey itself priced the whole-paradigm form: "starvation,
  thrash, non-determinism — all fatal to a UI frame budget." The
  boundary is not a compromise; it is the finding.

### Alternative 2: the expected-utility scheduler

- What: Hearsay-II's own agenda — sources priced by expected
  contribution, scheduled adaptively.
- Why rejected: nondeterministic and untestable in the
  zero-dependency discipline; the utility estimate is a parameter
  that authors the schedule (the vacuity trap, scheduler edition).
  Deterministic priority is coarse and honest about being coarse.

### Alternative 3: sources as protocol moves (the agenda under the
uptake protocol)

- What: knowledge sources whose activations are offers/uptakes —
  the blackboard coordinating the PROTOCOL, not the staging.
- Why rejected at this landing: the uptake protocol is
  quarantined in its own layers with its own law (ADR-0041/0042/
  0043/0044); a protocol-source crosses the two loops the kernel
  deliberately decouples (ADR-0035's protocol/value decoupling).
  The natural composition is a future decision with its own
  falsifier — named here, not smuggled in.

### Alternative 4: no landing (the queue's last item deferred)

- What: leave reallocation 4 registered, unlanded.
- Why rejected: the layer mapping is the picking order, and the
  last item is the cheapest of the series (a view layer over the
  unchanged kernel, priced at one suite); deferring it leaves the
  initiative layer armed everywhere EXCEPT where the survey's own
  allocation pointed (the agenda above the turn) — the one place
  the blackboard's boundary conditions were actually known.

## CAVEATS

- The agenda schedules STAGING only: volunteers cannot make
  protocol moves, cannot touch derived words, cannot fire
  observers — the layer's whole power is "write base words
  inside the open turn," and everything else is deliberately
  outside its door.
- The board view is per-turn (the shadow clears at the turn
  change): a source reading a word staged in a PREVIOUS open turn
  reads the committed value — there is no cross-turn staged view
  by design (the commit is the only crossing).
- The priority schedule is global per board (not per word, not
  per phase): Hearsay-II scheduled by problem-solving phase; a
  phased agenda is a successor instrument, named in the known
  issues.
- The verification levels of the external sources are uneven and
  inherited (Nii 1986 full-text per the web excavation's W3
  ledger; Erman et al. 1980 at search-hit landing level per the
  impact survey's B4 honesty ledger; Salemi et al. 2025 fetched
  by the survey's research agent): the architecture's quoted
  mechanisms are the verified fragments this ADR leans on — no
  claim about Hearsay-II beyond them.
- "Reallocation 4" is the survey's own numbering; the other five
  reallocations of §6.2 remain registrations, each with its own
  trigger and falsifier.

## Known issues

- The agenda has no phases (Hearsay-II's problem-solving phases;
  Nii's later work's BB1): a word-level phase structure (sources
  gated by the turn's progress) is the natural successor
  instrument, at the cost of the phase vocabulary.
- The edge detector is level-based per pump cycle: a source whose
  trigger fell and rose BETWEEN pumps (across a commit, with no
  pump observing the fall) does not re-fire — correct by the
  "since I last looked" semantics, but a reader expecting
  per-commit edge detection must be told.
- The shadow is bounded by CNV_MAX_REFS as a flat array (the
  kernel's own capacity discipline); a future kernel with more
  words than CNV_MAX_REFS per... (the kernel itself is capped —
  inherited, not new).

## HISTORY

- 2026-12-07: Proposed. The blackboard layer (v0.8.0-conv, kernel
  core and every earlier conv/ layer unchanged), the blackboard
  suite (9/9), and the boundary statement land together (changelog
  [Unreleased]); the eight pre-0047 suites re-fire byte-identical
  (13/13 + 11/11 + 9/9 + 10/10 + 17/17 + 32/32 + 20/20 + 12/12 —
  nothing below the blackboard layer moved). This closes the
  layer-mapping queue: ADR-0040's Decision 5 picking order is
  executed end-to-end (ADR-0041/0042/0043/0044/0045/0046/0047 +
  ADR-0036/0037's standing validation).

## References

- Code: `conv/include/planex/cnv_blackboard.h` (the knowledge
  source, the board view, the write door, the pump — v0.8.0-conv,
  the blackboard layer), `conv/src/cnv_blackboard.c` (the
  edge-pending scheduler with its documented first-run bugs, the
  shadow, the loud refusal), `conv/tests/test_cnv_blackboard.c`
  (AQ–AT, 9 tests — the falsifier battery), `conv/Makefile` (the
  ninth suite; the blackboard TU)
- Research records: [2026-12-06 impact survey](../../research/2026-12-06-paradigm-impact-survey.md) §6.2 item 4 (the reallocation registration and its boundary),
  §3 B4 (the Hearsay-II find with the failure-mode cost list), §3
  F12 (the 2025 revival), [2026-12-06 web excavation](../../research/2026-12-06-paradigm-web-excavation.md) W3 (Nii
  1986, full-text), [2026-12-06 family interrogation](../../research/2026-12-06-paradigm-family-interrogation.md) §8 (the
  layer mapping whose queue this closes)
- Related ADRs: [ADR-0035](../accepted/ADR-0035-conversation-kernel-spike.md) (the
  turn cycle the agenda lives inside; T1/T2, the theorems that
  must survive; the quarantine that stands), [ADR-0037](ADR-0037-epoch-journal-tw5.md) (the
  commit's read path, undisturbed here), [ADR-0041](ADR-0041-repair-order-policy-tw1.md) / [ADR-0042](ADR-0042-breakdown-taxonomy-tw2.md) / [ADR-0043](ADR-0043-session-types-tw3.md) / [ADR-0044](ADR-0044-institutional-grammar-tw7.md) (the
  protocol law the agenda never touches — the two loops stay
  decoupled), [ADR-0046](ADR-0046-repair-chunk-tw6.md) (the corpus-affordance
  precedent: a record, a query, a lawful move — the agenda is the
  scheduling sibling of the same discipline), [ADR-0040](ADR-0040-family-combination-paradigm-stance.md) (the
  family combination; the layer-mapping queue this closes), [ADR-0036](../validated/ADR-0036-paradigm-check-template.md) (the enforced
  paradigm-check regime; this ADR's P2 refinement and P6 extension
  are the ledger's eighth and ninth default-diffs)
- External: Erman, Hayes-Roth, Lesser & Reddy, "The Hearsay-II
  speech-understanding system," *ACM Computing Surveys* 12(2),
  1980 [search-hit landing level, per the impact survey's B4
  honesty ledger]; Nii, "The Blackboard Model of Problem Solving
  and the Evolution of Blackboard Architectures," *AI Magazine*
  7(2), 1986 [full text, per the web excavation's W3 verification
  ledger]; Salemi et al., "LLM-Based Multi-Agent Blackboard
  System," arXiv 2510.01285, 2025 [fetched by the impact survey's
  research agent]
