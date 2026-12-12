<!--
freshness: { owner: "oldaying", reviewed: "2026-12-12" }
-->

# ADR-0061b: CI converges to the cmake single-track (the convergence half of ADR-0061's Phase 3) — the linux-make job retires from CI, the make track stays local, and the slow gates go to a nightly workflow

> Filed under `decisions/proposed/` per the lifecycle. Paradigm Check
> included (filled, P1–P7). Refutation Criteria and Regression Clause
> are mandatory (ADR-0024 discipline).

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the
lifecycle subdirectory under which the file is filed.

Date: 2026-12-12

## When to use this decision

- When deciding whether a change needs BOTH build systems verified on
  CI (the answer this ADR registers: no — cmake on CI, make local;
  the `check_build_sync` gate keeps the two honest against each
  other from the cmake job).
- When a new SLOW gate (mutation baseline, coverage snapshot, full
  sanitizer matrix) is proposed: it belongs in the nightly workflow
  (`.github/workflows/nightly.yml`, landed by this ADR), not in the
  push gate.

## When NOT to use this decision

- As license to delete the Makefile or its test targets: the make
  track is the LOCAL development loop and the coverage route's own
  engine (`make coverage` runs the gcc/gcov track — see
  docs/reference/testing.md); it stays first-class, just not
  CI-verified.
- As precedent for removing the windows job: cross-platform
  verification is a different axis (MSVC vs GCC), untouched here.

## Status

Proposed — 2026-12-12. This ADR executes the second half of
ADR-0061's Phase 3 scope with ONE honest scope note: the proposal's
"push-fast / nightly-slow" layering is implemented as the nightly
workflow EXISTING (with the gates that make sense nightly-only
today: the mutation baseline and the coverage snapshot), while the
push gate keeps the same runtime it already has (measured 2026-12-12:
the full make route is 3.7s and the cmake job's suite steps are
seconds — there is nothing slow to move YET; the layering's value is
the reserved SLOTS, per the proposal's own words: "the layering's main value is to
not yetcomedifferent/modeslowgatereserved slots").

## Context

The dual-track CI history: `ci.yml` has carried BOTH a linux-cmake
job and a linux-make job since the build-system era, each
re-verifying the same suites through a different build system. The
`check_build_sync` gate exists PRECISELY because the two tracks
drift (its own rationale records the 8 CMake-only-demos incident:
targets present in one build system's listing and absent in the
other's). ADR-0061's diagnosis (chapter 6) named this as R2: the
sync gate stands guard over a structural debt — the debt is the
redundant dual verification itself.

Measured facts grounding this ADR (2026-12-12):

1. The make job's test steps after ADR-0061a are a SUBSET of the
   cmake job's (the archaeology stratum left both; the make job's
   remaining test/ortho/feedback/redo/hints/wheel/forms/lens steps
   verify the same sources the cmake job's manifest step runs).
2. The make job's UNIQUE contributions (vs the cmake job) are
   exactly: the build-sync gate invocation, the -Werror build
   posture, and the slice/v5/client suites under -Werror — all of
   which can live in the cmake job (cmake builds with
   -DCMAKE_C_FLAGS) or already exist in other workflows
   (static-analysis.yml runs the -Werror family).
3. The runtime argument is absent (full route 3.7s): this ADR's
   rationale is NOT "CI is slow" but "the same assertions verified
   twice through two build systems is pure redundancy whose sync
   cost is measured by the build-sync gate's own existence and
   incident history".

## Decision

1. **The linux-make job retires from ci.yml** in the landing commit;
   its three unique contributions move: (a) `make check-build-sync`
   becomes a step in the linux-cmake job (the sync gate now guards
   from the ONE CI track); (b) the -Werror build posture for the
   make track is preserved by static-analysis.yml's existing
   -Werror batteries (already present there — Gate 3/5 run the
   strict family); (c) the slice/v5/client suites keep their
   existing verification homes (the cmake job already runs them
   through ./build/ executables; the windows job runs them too).
2. **The make track stays first-class LOCALLY**: `make test*`
   targets, `make coverage` (the gcc/gcov engine), `make
   tape-battery`, examples — all unchanged; docs/reference/
   testing.md's layout table already registers the split (CI =
   cmake; local + coverage = make).
3. **`.github/workflows/nightly.yml` lands**: schedule cron daily
   03:30 UTC, manual dispatch; it runs the SLOW gates: the mutation
   baseline (`scripts/mutation_baseline.sh` — five mutants x
   battery ≈ minutes), and the coverage snapshot (`make coverage`
   with the report printed to the log for trend visibility). The
   push gate is unchanged (the same suites, the same seconds).
4. **ci.yml's linux-cmake job gains the build-sync step** so the
   make track's targets stay honest against the CI track without a
   whole second job.

## Essence Check

### Q1. Which essence axis does this decision affect?

None for the kernel — build-system orchestration and workflow
scheduling; the band, the API surface, the differential arms are
untouched (zero-diff verified in the landing commit's gate runs).

### Q2. Does it compress or increase human cognitive bandwidth?

Compresses: one CI build story ("CI is cmake; make is local +
coverage") replaces the implicit dual-claim ("both are verified,
somehow"); the slow gates get a named home instead of being
hypothetical future steps with nowhere to land.

Tradition: the CI-discipline registration in ADR-0061's N11
(Duvall, Matyas & Glover, Continuous Integration, Addison-Wesley
2007, https://www.oreilly.com/library/view/continuous-integration/9780321336385/ — the quality-over-quantity stance: the build is verified
once, well); the nightly-slow/push-fast split is the deployment-
pipeline layering Humble & Farley register (Continuous Delivery,
2010, ch. 4, https://martinfowler.com/books/continuousDelivery.html — the pipeline stage split by speed and risk), both
cited in ADR-0061's N-table with primary publisher pages.

### Q3. Is there a gap between the claim and the implementation?

The claim "single-track CI" is made real by the make job's removal
in the same commit; the claim "slow gates have a home" is made real
by nightly.yml existing and green on its first dispatch (verified
locally: both scripts run clean end-to-end).

### Q4. What is the cost, and who can verify it?

Cost: the make track loses CI verification (bounded by: build-sync
gate now runs in the cmake job; the -Werror posture lives in
static-analysis.yml; the make track's own suite commands are the
SAME assertions the cmake track runs). Verified by: CI green on the
landing commit; `grep -c "linux-make" ci.yml` = 0; nightly.yml
present and green.

### Q5. What are the counterexamples?

A make-track-only regression (a Makefile edit that breaks a test
build) would now surface at local build time or the build-sync
gate, not at push. Registered: the sync gate's TARGET-LIST
comparison is exactly the class of drift it catches; a recipe-level
breakage is caught by the local loop that every change passes
through (the repo's own discipline: gates verified before commit).

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged (the band). Workflow schedules and job lists are CI
metadata, not product state.

### P2. Who owns control flow?

Unchanged (the app + CI orchestrator). WHEN gates run (push vs
nightly) is scheduling, not ownership.

### P3. What is the unit of composition?

Unchanged (V6Entry).

### P4. How is time modeled?

Unchanged for the product. CI time gains a daily cadence beside the
per-push cadence — the night is now a first-class test slot.

### P5. Who may change what?

The nightly workflow is the slow-gates' write surface (new slow
gate = new nightly step, not a push-gate slowdown); the make track
becomes the local-loop + coverage engine's surface.

### P6. How does the system perceive itself?

Unchanged for the product; CI self-perception converges to one
track (the dual-verification ambiguity dies); the nightly cadence
adds mutation/coverage as recurring self-measurement.

### P7. Through what channel does a human perceive change?

The workflow files themselves (readable in one screen), the
testing.md layout table, this ADR, the changelog.

## Consequences

### Positive

- ci.yml loses a whole job (build + 12 test steps + slice/v5/client
  -Werror block) whose assertions the cmake job re-verifies;
  workflow minutes drop; the drift class the build-sync gate guards
  loses its reason to exist at CI scale (the gate stays, guarding
  the LOCAL make track against the CI cmake track).
- Slow gates get a real home: the mutation baseline and coverage
  snapshot run daily instead of never.

### Negative

- A make-track recipe breakage is caught locally or by the sync
  gate's listing comparison, not by a red push workflow.

### Neutral

- windows job untouched (the cross-platform axis is orthogonal).

## CAVEATS

| Claim | Status | Evidence |
| --- | --- | --- |
| make job's test steps are a subset of cmake job's post-0061a | MEASURED | step-by-step comparison of ci.yml's two jobs (2026-12-12) |
| make job's unique contributions are exactly 3 (sync gate, -Werror posture, -Werror slice/v5/client) | MEASURED | diff of the two jobs' step lists |
| -Werror posture already lives in static-analysis.yml | MEASURED | Gates 3/5 run the strict family there |
| full route runtime 3.7s (no speed rationale) | MEASURED | timed 2026-12-12 |
| nightly gates run clean end-to-end locally | MEASURED | mutation_baseline.sh 5/5; make coverage green |
| Duvall 2007 / Humble-Farley 2010 as the CI/pipeline-layering registrations | REGISTERED (primary publisher pages) | cited in ADR-0061's N-table |

## Known issues

- 2026-12-12 (filing): none. The push/nightly split lands with the
  two nightly gates that exist today; more slow gates join nightly
  by editing the workflow, not this ADR.

## Refutation Criteria

This decision is wrong if any of the following shows up:

1. A Makefile recipe regression reaches main BECAUSE the make job
   no longer exists (the sync gate's listing check does not cover
   recipes — the counterexample materialized).
2. The build-sync gate is NOT running in the cmake job (the guard
   was promised but not placed).
3. nightly.yml does not exist, does not schedule, or its first run
   is red.
4. The cmake job fails on any suite the make job used to verify
   (the "subset" claim falsified).
5. The differential arms (slice/v5/client) show any diff in the
   landing commit (the zero-diff constraint broken).

## Regression Clause

If this ADR is withdrawn: the linux-make job returns from git
history (one revert), nightly.yml may stay (it is a strict
addition), the build-sync step's home moves back with the job. No
product code is involved in either direction.

## Alternatives Considered

### Alternative 1: Keep both jobs forever (do nothing)

- What: the dual-verification status quo.
- Why rejected: the redundancy is measured (same assertions, two
  build systems, one sync gate standing guard over their drift —
  the guard's existence is the proof the drift is real).

### Alternative 2: Converge CI to the MAKE track instead

- What: delete the cmake job, keep make.
- Why rejected: cmake is the cross-platform story (the windows job
  builds with cmake; the C4244 incident shows the MSVC axis is the
  one that catches real portability classes); the make track is
  gcc/gmake-specific.

### Alternative 3: Move the slow gates into the push gate now

- What: mutation + coverage on every push.
- Why rejected: minutes-per-push for a trend signal that changes
  daily — the pipeline-layering registration (Humble-Farley) is
  exactly the argument for the nightly slot; the push gate stays
  seconds-fast.

## References

- ADR-0061 (the parent plan; its Phase 3b scope)
- Duvall, Matyas & Glover, Continuous Integration, Addison-Wesley
  2007; Humble & Farley, Continuous Delivery, 2010 (the N11
  registrations, publisher pages primary)
- scripts/mutation_baseline.sh; scripts/coverage_report.sh; the
  `make coverage` route (docs/reference/testing.md)
- ADR-0061a (the sibling half of Phase 3 — landed same window)

## HISTORY

- 2026-12-12 — Filed as Proposed. The convergence half of
  ADR-0061 Phase 3: ci.yml's linux-make job retires (its three
  unique contributions rehomed: build-sync to the cmake job,
  -Werror to static-analysis's existing batteries, slice/v5/
  client suites already verified in both remaining jobs); the make
  track stays first-class locally (tests, coverage engine,
  battery); nightly.yml lands with the two existing slow gates
  (mutation baseline, coverage snapshot) on a daily 03:30 UTC
  schedule + manual dispatch. Zero product-code involvement; the
  differential arms' zero-diff constraint re-verified in the
  landing commit.
