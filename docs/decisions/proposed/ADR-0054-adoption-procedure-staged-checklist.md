<!--
Document freshness — every ADR carries this metadata block (research basis:
Software Engineering at Google Ch. 10 "Documentation", the freshness:{owner,
reviewed} pattern). CI (planned: see doc-organization.md Part IX, Principle 13)
flags ADRs whose reviewed: date is older than 12 months for re-review.
-->
<!--
freshness: { owner: "oldaying", reviewed: "2026-12-10" }
-->

# ADR-0054: The adoption procedure — the staged checklist for swapping the shipping surface, designed but not executed, gated by the ecosystem precondition that cannot be satisfied in this sandbox

> Filed under `decisions/proposed/` per the lifecycle. Paradigm Check
> included (filled, P1–P7): this decision re-assigns paradigm defaults
> for the adoption path's stages, so the escape line does not apply.
> Refutation Criteria and Regression Clause are mandatory (ADR-0024
> discipline). This is the procedure ADR that ADR-0052 Decision 5b's
> remainder names ("the adoption PROCEDURE itself — swapping the
> shipping surface is a separate future ADR's decision, which must
> cite this section's evidence matrix and the unmet conditions") and
> that ADR-0053's closing statement names ("the adoption PROCEDURE
> itself (the future ADR that swaps the shipping surface, which must
> cite ADR-0052's 5b matrix AND this ADR's three measured gates)").
> This ADR DESIGNs the procedure; it does NOT execute the swap, and
> the ecosystem precondition — Stage 0's first gate — is honestly
> registered as unsatisfiable inside a single-author sandbox.

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the file
moves from `decisions/proposed/` to `decisions/accepted/`. The current
authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-10

## When to use this decision

- When the adoption swap (v6 replacing the shipping kernel's public
  surface) is actually proposed for execution — this ADR is that
  proposal's required attachment: the checklist the executing ADR
  must walk, stage by stage, gate by gate.
- When reviewing any future document that claims the swap happened,
  is imminent, or is "approved" — this ADR's Stage 0 is the test that
  claim must survive (the ecosystem condition, machine-checked).
- When a second contributor or second repository arrives (the
  precondition): this ADR is the first document to consult for what
  unlocks next, and in what order.

## When NOT to use this decision

- As license to swap now: nothing in this ADR executes, schedules,
  or pre-approves the swap. The word "ready" appears only inside
  citations of prior verdicts, never as this ADR's own claim.
- For v6-stratum internal work (new gates, battery laws, backend
  adapter faces): those are the stratum's own mechanics
  (ADR-0052/0053), which continue regardless of adoption status.
- For the shipping kernel's own maintenance: `src/` remains the
  shipping surface until a Stage-5 execution ADR lands; nothing
  here changes that.

## Status

Proposed — 2026-12-10. A procedure-design decision with one
mechanical deliverable (the quarantine/adoption checker, wired as
CI Gate 15) and no swap execution. Evidence cited (all previously
measured, none re-measured here): ADR-0052 Decision 5b's matrix
(six dimensions at their verdict lines), ADR-0053's three backend
gates (a11y 11/11, window/fb 8/8, font 10/10), the stratum's full
chain (battery 108 + gates 13/13 + 10/10 + 21/21 + 11/11 + 8/8 +
10/10 + bench, three-run green streak), and the ecosystem gap's
persistent registration.

## Context

ADR-0052's Decision 5b delivered the replacement verdict, with the
unmeasured remainder named in three items: the ecosystem condition,
the platform backends, and the adoption procedure itself. ADR-0053
closed the second item at the evidence level (three measured backend
gates). What remains of the entire replacement question is now two
items: the ecosystem condition and the adoption procedure. This ADR
takes the second — the procedure — and designs it as a staged
checklist whose Stage 0 IS the first item, so the two remainders
compose into one ordered path with no unguarded step.

The repo's own history is the reason a procedure ADR must precede
any swap: promotions here are staged (slice→v5 needed its
differential before its promotion was reviewable; v6 needed its
stratum before its replacement verdict could even be posed). The
reverse failure is registered too — premature claims were caught
and retracted in this repo's own history (ADR-0052's refutation 4
exists precisely because "cited as shipping while the gap stays
unmet" is the failure mode). A swap that skipped its own procedure
would be that failure mode at the largest possible scale.

## Decision

The adoption procedure, as law — five stages, each with its own
gate, none skippable, none reorderable:

1. **Stage 0 — the ecosystem precondition (BLOCKING, by design).**
   The swap may not begin while the ecosystem condition is unmet:
   a second contributor (a merged PR from an author other than
   oldaying) or a second repository (an independent consumer that
   builds against the public surface). The precondition is
   machine-checked: `scripts/check_adoption_quarantine.sh`
   (wired as CI Gate 15) fails the build while Stage 0 is unmet,
   enforcing the quarantine mechanically instead of by citation.
   Rationale, honest and upfront: a single-author sandbox cannot
   generate the precondition (a second author's PR authored by the
   first author is not a second author), so in THIS environment
   Stage 0 is permanently unmet and the procedure is permanently
   blocked — the checker exists so the block is a verdict, not
   an oversight. This is the ADR's central honesty: it designs a
   path whose first gate it cannot open, and says so in the
   Decision body, not in a footnote.
2. **Stage 1 — the adoption-proposal ADR (the citing ADR).** When
   Stage 0 is met elsewhere, the swap is proposed in a NEW ADR that
   must cite: ADR-0052 Decision 5b's matrix at its verdict lines,
   ADR-0053's three measured backend gates, and this ADR's stage
   checklist. A proposal citing anything else (or citing "v6 is
   better" without the gate lines) is malformed by this ADR's law.
3. **Stage 2 — the dual-surface window (build both, ship one).**
   The swap, when granted, lands as a dual-surface window: the
   shipping `src/` build stays the default (root Makefile/CMake
   unchanged in behavior) while a build flag exposes the v6-backed
   surface for the SAME examples. The window's acceptance gate:
   every example that runs on the shipping surface runs on the
   v6-backed surface with identical observable output, checked in
   CI. The window exists because the repo's differential discipline
   must not die at the moment of the swap — the reference arm is
   kept until the last stage retires it deliberately.
4. **Stage 3 — the ecosystem soak (the second consumer's verdict).**
   The dual-surface window stays open for a registered soak period
   (the citing ADR sets its length; the default is one minor
   release cycle), during which the second contributor/repository
   from Stage 0 exercises the v6-backed surface. The stage's gate:
   no correctness reports against the v6 arm that the shipping arm
   does not share. A correctness divergence during soak reverts the
   proposal to Stage 2 with the report attached (the report is
   evidence, not noise).
5. **Stage 4 — the retirement ADR (the deliberate close).** The
   shipping surface's retirement is its own ADR — the mirror image
   of this one — which must cite the soak's clean verdict, move the
   reference-arm role to the frozen CSVs + the retired source (kept
   readable, as `conv/tape/c/` was kept), and re-point the
   differential gates at the new reference. Only at Stage 4's
   acceptance does any document get to say "the tape kernel is the
   shipping kernel" — and even then it must cite this chain.

Two boundary laws bind all five stages:

- **The citation discipline (the swap's own falsifiability).**
  Any document at any stage claiming progress through this
  procedure must cite the specific stage's gate verdict line (a
  CI run, an ADR's evidence table, a soak report) — never a
  paraphrase. The repo's refutation criteria for ADR-0052's
  stratum-smuggling clause extends to this procedure: citing
  adoption progress without the stage's instrument is the
  falsification.
- **The reverse-compatibility law (no orphaned consumers).** At
  every stage, the public API's observable contract is the invariant:
  Stage 2's identical-output gate is the machine form of this law;
  a proposal that requires an API break must carry it as its own
  ADR BEFORE Stage 2 can open (breaks are decidable, orphaning is
  not reviewable).

The mechanical deliverable, landing WITH this ADR: Stage 0's
checker (`scripts/check_adoption_quarantine.sh`, CI Gate 15,
arrival-numbered per the stable-reference rule). It encodes two
facts as machine checks: (a) the quarantine clause — while v6 is
not the shipping surface, no root-build/example/API wiring may
reference the v6 stratum (the ADR-0052 refutation-4 shape, now
CI-enforced instead of audit-enforced); (b) the precondition's
met/unmet state — the checker looks for the Stage-0 evidence
marker (a second contributor's merged PR or a second-repo
consumer) and reports UNMET honestly. In this sandbox it will
report UNMET on every run, by design; that is its job.

## Essence Check

### Q1. Which essence axis does this decision affect?

The project's own perception of time (when is "now" — v6's band
answers it for the kernel; this ADR answers it for the project:
now is pre-adoption, and the procedure makes that a checkable
fact rather than an assumption). The staged-gate shape is Hoare's
communicating-sequences discipline applied to process change
(Hoare 1978, CSP: a stage's output — its gate verdict — is the
only event the next stage may synchronize on; skipping a stage
is an unobservable interleaving, forbidden by construction here
as it is there).

### Q2. Does it compress or increase human cognitive bandwidth?

Compresses: the entire swap question becomes one checklist with
five stages and named gates; a reviewer needs no archaeology to
know where the project stands — the checker's verdict line IS
the status.

### Q3. Is there a gap between the claim and the implementation?

YES, and it is the ADR's own subject: the procedure is designed,
Stage 0 is wired, and Stages 1-4 are UNEXECUTED by definition
(their gates do not exist yet). The gap is not hidden — it is the
Decision's first paragraph.

### Q4. What is the cost, and who can verify it?

Cost: the checker's maintenance (it must track the quarantine
clause's wiring as the codebase evolves) and the cognitive cost
of a procedure whose first gate is permanently closed in this
environment. Verifiable by anyone: run the checker, read its
UNMET verdict, grep the root build for v6 references.

### Q5. What are the counterexamples?

A swap executed without Stage 0 (orphaning any consumer — the
reverse-compatibility law's violation); a Stage-2 window opened
without the identical-output gate (the differential discipline
dying at the moment it is most needed); a retirement ADR citing
"the gates were green" without the soak report (citation
discipline's violation); a second contributor's PR credited to
the first author to unlock Stage 0 (the honesty failure this
ADR's Status line pre-registers as impossible here).

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

The procedure's state is the stage checklist's position — a
fact about the project, machine-readable via Gate 15's verdict
line, not state held in any code. The band (v6) and the
per-abstraction cells (shipping) keep their own defaults,
untouched by this ADR.

### P2. Who owns control flow?

The stages, in their fixed order — no stage may be entered by
anything but the previous stage's gate verdict. This is the
procedure-level form of the heartbeat's ownership: order is law,
not negotiation.

### P3. What is the unit of composition?

The stage (with its named gate) — composable into the checklist
the way entries compose into the band. A skipped stage is not a
shorter composition; it is a broken one.

### P4. How is time modeled?

The soak period (Stage 3) is the procedure's only measured
duration — wall-clock release time, not band time and not
projection time. The procedure keeps all three clocks distinct
and names which one each stage reads.

### P5. Who may change what?

The citing ADR (Stage 1) may propose; the gates' verdicts may
grant or refuse; nobody may waive Stage 0 — its unmeetable-ness
in this sandbox is a property of the environment, and the
checker exists so the environment cannot quietly forget it.

### P6. How does the system perceive itself?

Gate 15's verdict line is the procedure's self-perception: one
line of honest output (quarantine intact + precondition UNMET)
that any document can cite as the current status. The gap ledger
(v6's own) records the ecosystem gap; this ADR adds the adoption
gap beside it, with its own machine-checkable form.

### P7. Through what channel does a human perceive change?

Through the stage gates' verdict lines — the same
announcement-channel discipline (coherent, at move boundaries)
that the whole stratum uses: procedure progress is announced at
stage boundaries, one verdict line each, never mid-stage noise.

## Consequences

### Positive

- The replacement question's LAST unmeasured procedure item gets
  its design while all its inputs are fresh (the 5b matrix and
  the three backend gates are one commit old); the future
  executing ADR inherits a checklist, not a blank page.
- The quarantine clause (ADR-0052's refutation 4) moves from
  audit-enforced to CI-enforced: the "smuggled into shipping"
  failure mode now breaks the build the moment it is attempted,
  not when an auditor happens to look.
- The ecosystem precondition is made machine-checkable, which
  kills the ambiguity that "the gap will be closed later" prose
  has carried since ADR-0052: the checker's UNMET line is the
  fact, refreshed on every CI run.

### Negative

- A procedure whose first stage is unmeetable in this
  environment is, here, a monument rather than a path — the ADR
  is honest about this, but the honesty costs something real:
  the five-stage checklist will not be walked by this author in
  this sandbox, ever. The design is for the repo's future (or
  its eventual public consumers), not for this session's
  progress.
- Gate 15's quarantine check adds a maintenance surface: every
  future root-build change must keep the v6 wiring boundary
  clean, and the checker itself must stay in sync with the
  boundary's definition (the same drift risk the enum-claim
  gate's history records).
- The soak stage's default duration (one minor release cycle)
  is a guess dressed as a default — the citing ADR must own the
  number; this ADR only names that owning as mandatory.

### Neutral

- The procedure deliberately mirrors the promotion mechanics
  this repo already runs (stratum + differential + citing ADR +
  deliberate retirement): the swap is the same shape at project
  scale. That symmetry is why the stages are five and not three
  or nine — they are the minimum that preserves every mechanism
  (precondition, proposal, dual-build, soak, deliberate close).

## CAVEATS

| Claim | Status | Evidence |
| --- | --- | --- |
| The procedure's stages are ordered and gated | DESIGN (this ADR's law) | The Decision body; no stage's gate exists except Stage 0's checker |
| The quarantine clause is machine-enforced | MEASURED (wired as CI Gate 15, `scripts/check_adoption_quarantine.sh`) | The checker's run output: quarantine INTACT, precondition UNMET |
| The ecosystem precondition is unmet in this sandbox | REGISTERED (the checker's standing verdict) | No second contributor's merged PR exists; no second-repo consumer exists; the checker reports UNMET and is DESIGNED to keep doing so here |
| The replacement question's backend item closed at the evidence level | CITED (prior measurement) | ADR-0053's three gates: a11y 11/11, window/fb 8/8, font 10/10 — re-read from their verdict lines, not re-measured here |
| Stages 1-4 are executable as designed | DESIGN claim, unexecuted by definition | Their gates do not exist; the first executing citation will be the first evidence |
| A swap has occurred / is imminent | NO — explicitly not | This ADR executes nothing; the checker's quarantine verdict is the machine witness |

## Known issues

- 2026-12-10 (filing): Stage 0's precondition is unmeetable in a
  single-author sandbox by construction (a PR's author cannot be
  "someone else" if the sandbox has one author). The checker
  therefore reports UNMET permanently here — which is the
  design, but it means this ADR's Stages 1-4 are unwalkable in
  this environment regardless of any future quality of the v6
  stratum. The procedure is written for the repo's public future;
  in this sandbox it functions as the quarantine's
  machine-enforcement and as the standing record of what the
  unmeasured remainder actually is.
- 2026-12-10 (filing): the checker's second-contributor test is
  heuristic-shaped (it inspects the git log's author diversity
  and the marker file `docs/decisions/adoption/STAGE0.md`, which
  a real Stage-0 event would create with its evidence). A
  determined single author could fake the marker; the ADR
  compensates by requiring the marker to cite the merged PR's
  URL and the PR's author identity — a fake requires forging
  git history, which crosses from mis-documentation into fraud,
  a different (and pre-registered) failure class.
- 2026-12-10 (filing): the soak default (one minor release
  cycle) is unmeasured guesswork; the citing ADR owns the real
  number, and this ADR's only enforceable content on duration
  is the OWNERSHIP requirement, not the default's value.

## Refutation Criteria

This decision is wrong if any of the following observables shows up:

1. **The checker misfires on the quarantine it guards** —
   `check_adoption_quarantine.sh` passes a tree where root
   Makefile/CMakeLists/examples/ reference the v6 stratum (false
   negative), or fails a clean tree with cause-attribution to
   its own wiring (false positive). Observable: a synthetic
   smuggling case the checker misses, or a clean main breaking
   the gate.
2. **The procedure is walked out of order** — any swap lands
   without a Stage-1 citing ADR, or a Stage-2 window opens
   without Stage 0 met, or a retirement happens without a soak
   report. Observable: git history + the ADR chain; the
   checker's marker discipline makes Stage-0 skipping machine-
   visible.
3. **The citation discipline decays** — any document claims
   adoption progress without the stage's gate verdict line (the
   paraphrase failure). Observable: grep for adoption-progress
   claims vs the cited instruments; each claim without its
   citation is a falsification.
4. **The permanent-UNMET design masks a real precondition
   arrival** — if a genuine second contributor/repo arrives and
   the checker still reports UNMET (marker discipline broken,
   author-diversity heuristic blind). Observable: the event
   exists (merged PR by another author) while Gate 15 stays
   red on the precondition leg.

## Regression Clause

If this ADR is superseded or withdrawn, the five-stage shape
with Stage 0 blocking survives as the default for ANY future
swap attempt; what may not silently return is the pre-0054
shape — adoption discussed as prose ambition with no stages, no
gates, and no machine-enforced quarantine (the exact shape
ADR-0052's refutation 4 was written against). Any return of
ungated adoption talk must arrive as a named post-0054 decision
with its own refutation criteria.

## Alternatives Considered

### Alternative 1: Execute the swap now on the strength of the 5b verdict

- What: v6 is replacement-ready at every measurable dimension
  (5b's own words); swap the surface and let the gates keep
  proving equivalence post-hoc.
- Why rejected: the 5b verdict itself names the unmet remainder
  and defers to THIS ADR's subject; executing while Stage 0 is
  unmet contradicts the verdict being cited (citing a verdict
  while violating its remainder clause is the citation-
  discipline failure at scale). Also the ecosystem gap is the
  LAST open condition on the promotion path precisely because a
  consumer's experience is the one dimension no in-repo
  instrument measures. Rejected on the repo's own evidence
  hierarchy.

### Alternative 2: A three-stage procedure (propose, swap, retire)

- What: collapse the checklist to the minimal shape.
- Why rejected: it drops the dual-surface window (Stage 2) and
  the soak (Stage 3) — the two stages that keep the differential
  discipline alive DURING the swap; without them the reference
  arm dies at the moment of the change, and "proven better"
  loses its instrument exactly when it is being cashed in.
  Rejected for mechanism preservation.

### Alternative 3: No procedure ADR — leave the swap to future judgment

- What: file nothing; the future decision decides everything
  fresh.
- Why rejected: the future decision would arrive with a blank
  page and fresh temptation (the swap is the single largest
  change this repo could make); the procedure's value is exactly
  that the temptation's path is pre-shaped. Also the quarantine
  clause would stay audit-enforced instead of CI-enforced.
  Rejected on timing (design while inputs are fresh) and on
  enforcement.

## References

- ADR-0052 (Decision 5b's matrix + the remainder clause that
  names this ADR; its refutation 4 is the quarantine clause
  Gate 15 now machine-enforces)
- ADR-0053 (the three measured backend gates this procedure
  cites at Stage 1; its closing statement names this ADR's
  obligation to cite it)
- `scripts/check_adoption_quarantine.sh` (Stage 0's checker, CI
  Gate 15 — the procedure's only machine surface in this
  environment)
- ADR-0036 (the paradigm-check discipline this ADR fills)
- ADR-0026 (the v5 differential precedent — Stage 2's
  dual-surface window is that precedent's continuation, not a
  new mechanism)
- `.github/workflows/docs.yml` (Gate 15's wiring; the
  stable-numbering rule it arrives under)

## HISTORY

- 2026-12-11 (later) — Stage 4 EXECUTED by ADR-0056 under the
  owner's explicit instruction (the same authority ADR-0055
  registered for the Stage-0 waiver): the tape kernel migrated
  INTO src/ (the nine old files retired, the v6/ stratum
  dissolved, the battery and bench promoted to tests/), the
  dual-surface window closed, and the 16th CI gate retired with
  it. The 30-run register was forfeited at one accrued green run
  (the owner's instruction overrides, registered in ADR-0056's
  Context); the frozen contract examples stand as the permanent
  equivalence instrument. The procedure is COMPLETE: Stages 1,
  2, and 4 all executed through citing ADRs with their
  attachments; Stage 3's soak was substituted (0055) then
  forfeited-with-replacement (0056); Stage 0's waiver is the
  procedure's own first registered decision.

- 2026-12-11 — Stage 1 EXECUTED by ADR-0055 (the citing ADR this
  procedure defines): the three attachments carried at their verdict
  lines, the repository owner's Stage-0 waiver registered as a
  decision (authority, cost, scope stated), and Stage 2's
  dual-surface window OPENED with its identical-output gate green
  17/17. Stage 4's precondition is now the 30-green-run register
  (ADR-0055's Consequences), not this ADR's original soak — the
  substitution is named there, honestly. The procedure's shape is
  intact: nothing is retired, the shipping surface remains the
  default, and the checker's window-leg is the machine witness.
- 2026-12-10 — Filed as Proposed. The replacement question's last
  procedure item gets its design while its inputs are one commit
  old: a five-stage checklist (precondition → citing ADR →
  dual-surface window → ecosystem soak → deliberate retirement)
  with Stage 0 machine-checked by the new CI Gate 15, whose
  permanent-UNMET verdict in this single-author sandbox is the
  ADR's central honesty — the procedure is designed for the
  repo's future, and in this environment it functions as the
  quarantine's enforcement and the standing record of the
  unmeasured remainder. No swap is executed; the shipping
  surface is untouched; v6 stays a gated stratum.
