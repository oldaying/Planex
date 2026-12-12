<!--
freshness: { owner: "oldaying", reviewed: "2026-12-11" }
-->

# ADR-0061: The verification-system refactor plan (ADR-0061a layout unification + ADR-0061b CI convergence proposed as two follow-up ADRs) — the twelve-norm literature table (EWD249 1969 through IEEE 1012-2024), the measured baseline (test:src 2.9:1, suites 0.19s, laws 1.15s, gates 3.7s), the diagnosis matrix (prophetic-automation and doc-discipline EXCEED norms; layout/coverage/seed-protocol/sanitizer BELOW), and the R/G/O lists with a three-phase rollback-safe route

> Filed under `decisions/proposed/` per the lifecycle. Paradigm Check
> included (filled, P1–P7). Refutation Criteria and Regression Clause
> are mandatory (ADR-0024 discipline).

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the
lifecycle subdirectory under which the file is filed.

Date: 2026-12-11

## When to use this decision

- When implementing the three phases: layout unification (docs/
  testing.md + coverage target + PX_TEST_SEED protocol), gap-filling
  (ASan job + render smoke + the five-mutation tape_kernel baseline),
  and structural convergence (ADR-0061a archaeology-suite archiving +
  R3 manifest merge + measurements/ data-out-of-tree; ADR-0061b
  cmake-single-track CI + push/nightly layering).
- When citing why a verification-asset placement decision was made:
  the twelve-norm table (N1-N12) in this ADR's Context is the
  registered justification basis, each norm carrying its source and
  evidence tier.

## When NOT to use this decision

- As license to touch the differential gate (slice/ v5/ arms) or the
  doc gates: both are the protected assets the plan explicitly
  preserves; phase-three work must record zero-diff on their paths.
- As a coverage-percentage incentive: N8 (Inozemtseva & Holmes, ICSE
  2014) is cited AGAINST quota-driven coverage; the registered policy
  is measure-first, threshold "non-decreasing" only.

## Status

Proposed — 2026-12-11. This ADR registers the refactor PLAN (the
analysis and the route), not the changes themselves; the structural
changes land as two follow-up ADRs (0061a layout retirement tree
hygiene, 0061b CI convergence) when their phases execute. The plan's
deliverable is the proposal document `Planexverificationthe verification-system refactor plan.docx`
(delivered to the owner alongside this ADR; its chapter three holds
the N1-N12 norm table with per-norm source and tier).

## Context

The owner asked for a systematic, literature-grounded normalization
of the project's verification system: 'please, based on theopencheckable sources, system
surveying the project'sverificationbodysystemnorm.all conclusions must be labeledclosekey evidence sources……giveIone
a rigorous refactor plan, also fix possibly existingmultiredundant, missing, and needing-optimization tests, 
withotheritIwithouthasthought of.' The work therefore had two legs:

1. **Literature leg (twelve norms, tiered)**: EWD249 (Dijkstra 1969,
   UT Austin archive, full text fetched — the presence/absence quote
   verified verbatim); IEEE Std 1012 (entry page primary, text
   paywalled -> tier noted); ISO/IEC 25010:2011 (ISO entry primary,
   iso25000.com portal DEMOTED to secondary — its terminology
   mismatched the 2011 edition, a discrepancy recorded, not hidden);
   ISO/IEC/IEEE 29119 (JTC1/SC7 project page primary); DO-178C
   (secondary, clauses unverifiable); QuickCheck (Claessen & Hughes,
   ICFP 2000 — primary via paper PDF); metamorphic testing (Segura
   et al. TSE 2016 survey primary; Chen 1998 origin demoted as
   survey-relayed); coverage (Inozemtseva & Holmes ICSE 2014 primary);
   mutation (Just et al. FSE 2014 primary; Kintis et al. 2018 survey
   primary); regression management (Yoo & Harman STVR 2012 primary);
   CI discipline (Duvall/Matyas/Glover 2007 + Humble & Farley 2010
   publisher pages primary); Myers 1979 / Beizer 1990 (publisher
   entries primary, chapter content demoted unverifiable).
2. **Measured leg (repo, 2026-12-11)**: test:src LOC 2.9:1; root
   suites 0.19s; 108-law battery 1.15s; full make gates 3.7s; 26
   srand/rand call sites with NO seed protocol; gcov/lcov references
   ZERO; ASan/MSan references ZERO (UBSan strict present); 8
   version-archaeology suites in CI; 115 markdown files with no
   testing.md; measurements/ CSV data in-tree; make+cmake dual-track
   in CI (the root cause build_sync exists to guard).

The diagnosis: prophetic automation (laws battery, differential,
golden, metamorphic rebound) and doc discipline EXCEED industry
norms and are the protected assets; layout unification, coverage
measurement, seed protocol, and memory sanitization are BELOW the
minimum the norms describe. The plan: three phases, each independently
committable and revertible, CI green at every step.

## Decision

1. Register the N1-N12 norm table as the justification basis for
   verification-asset placement decisions (sources and tiers in the
   proposal document's chapter 12 source register).
2. Phase 1 (low risk): docs/testing.md layout charter under the
   doc-freshness gate; `make coverage` target (measure-first, no
   threshold yet); PX_TEST_SEED protocol (single PRNG entry, failure
   prints seed; bare srand outside the entry is grep-refuted).
3. Phase 2 (medium risk): ASan job in static-analysis (parallel to
   the UBSan job); Xvfb render smoke for windowed demos; a five-
   handwritten-mutation baseline on tape_kernel.c to empirically
   check the 108-law battery kills them (survivors -> registered
   known-gaps or new assertions, N9 spirit).
4. Phase 3 (higher risk, two follow-up ADRs): 0061a — archaeology
   suites archived (tag + out of CI steps, local make targets kept),
   R3's dual test manifests merged to one, measurements/ data to a
   tag/archive (RUNBOOK + harness stay, rustc-perf pattern); 0061b —
   CI builds converge to cmake single-track (make stays local), gates
   layered push-fast/nightly-slow.
5. Hard constraints for all phases: the differential gate and the doc
   gates are untouched (zero-diff on their paths); every action is a
   standalone revertible commit; no coverage-percentage quota (N8's
   necessary-not-sufficient stance); unverifiable citations never
   enter acceptance criteria.

## Essence Check

### Q1. Which essence axis does this decision affect?

None for the kernel (this ADR registers a plan; the phases touch
gates, scripts, and CI, not the band or the API surface).

### Q2. Does it compress or increase human cognitive bandwidth?

Compresses: the twelve-norm table turns "is our testing professional?"
from vibes into a checkable matrix; docs/testing.md turns "where do
tests live?" from archaeology into one page.

Tradition: Hoare's axiomatic-verification line — "a proof of
correctness is more than a test" (C.A.R. Hoare, An Axiomatic Basis
for Computer Programming, CACM 12(10), 1969) — is the ancestry of the
necessary-not-sufficient stance the plan registers for coverage and
for testing itself (EWD249's presence/absence dictum being the same
year's complementary half); the industry mirror is the CSP school's
discipline that verification structure must be engineered and
documented, not improvised (llvm.org/docs/TestingGuide.html and
sqlite.org/testing.html both fetched and cited in the proposal's
chapter 5).

### Q3. Is there a gap between the claim and the implementation?

The plan's claims are its acceptance criteria (each phase's are
listed); refutation criteria below name the observable failure modes.

### Q4. What is the cost, and who can verify it?

Cost: phase labor (~5 working days total per the plan) and the risk
that ASan/coverage first runs expose real defects (treated as wins,
fixed per the ADR discipline). Verified by: the gates themselves and
the acceptance criteria, all command-checkable.

### Q5. What are the counterexamples?

A team wanting coverage quotas: N8's evidence is registered against
it. A team wanting the differential strata deleted for slimness:
this ADR's hard constraint forbids it without its own retirement ADR.

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged (the band); phase 1's seed protocol adds a test-only
environment-variable entry point, not product state.

### P2. Who owns control flow?

Unchanged (the app); CI layering changes when gates run, not who runs
them.

### P3. What is the unit of composition?

Unchanged (V6Entry); the layout charter concerns where verification
assets live, not what composes.

### P4. How is time modeled?

Unchanged; nightly layering is gate scheduling, not product time.

### P5. Who may change what?

Norms registered: verification-asset placement decisions now cite
the N-table; measurements/ data becomes append-only-at-tag-boundary.

### P6. How does the system perceive itself?

Strengthened: coverage + ASan + mutation survivors are new
self-perception channels; the seed protocol makes random failures
replayable (self-perception with memory).

### P7. Through what channel does a human perceive change?

docs/testing.md; the proposal document itself; each phase's ADR and
changelog entry.

## Consequences

### Positive

- The verification system gains the four missing minimums (layout
  charter, coverage measurement, seed protocol, ASan) without
  sacrificing any protected asset.
- The R3 dual-manifest drift class dies with a single manifest.
- The archaeology suites leave CI but stay in git (Yoo-Harman
  selection discipline, N10).

### Negative

- Phase 2's first ASan/coverage runs may surface real defects needing
  triage time (bounded by the known-failures-list transition rule).
- CI job count temporarily increases before 0061b converges it.

### Neutral

- make remains as a local-only convenience track post-0061b.

## CAVEATS

| Claim | Status | Evidence |
| --- | --- | --- |
| Root suites 0.19s / laws 1.15s / gates 3.7s | MEASURED | timed on clean checkout 2026-12-11 |
| 26 srand sites, 0 gcov refs, 0 ASan refs, 8 archaeology suites | MEASURED | grep -rn over Makefile/CMakeLists/workflows/tests |
| N1 quote verbatim | MEASURED | EWD249 full text fetched; quote matches character-for-character |
| iso25000.com terminology mismatch vs 25010:2011 | MEASURED | portal page shows Interaction Capability/Inclusivity (post-2011 revision wording) — demoted, recorded |
| DO-178C clause numbers, Myers chapter content, Chen 1998 details, Cohn 2004 origin | UNVERIFIABLE | paywalled/relay-only; listed in the proposal's 12.2 register; excluded from acceptance criteria |

## Known issues

- 2026-12-11 (filing): none for the plan itself; the seven
  unverifiable citation items are registered, not hidden.

## Refutation Criteria

This plan is wrong if any of the following shows up:

1. A phase lands with the differential gate or doc gates altered
   (zero-diff violated) — the hard constraint is broken, revert.
2. The seed protocol grep still finds bare srand outside the PRNG
   entry after phase 1.
3. The five-mutation baseline shows law-battery survivors that are
   neither fixed nor registered as known-gaps (N9 falsified and
   ignored).
4. Coverage becomes a quota (percentage-targeted commits appear).
5. CI goes red at any intermediate commit of any phase (violating the
   N11 always-green discipline the plan itself registers).

## Regression Clause

If this ADR is withdrawn: the plan halts (no phase-three ADRs are
filed); phases already landed revert per their own standalone commits
(git revert per action); the N1-N12 table remains valid as analysis
and may be re-cited by a successor plan.

## Alternatives Considered

### Alternative 1: Adopt a coverage percentage quota immediately

- What: `make coverage` with a hard threshold gate from day one.
- Why rejected: N8's empirical stance (coverage necessary-not-
  sufficient) plus the risk of quota-driven low-value tests; the plan
  registers measure-first, "non-decreasing" later.

### Alternative 2: Delete the archaeology suites outright (no tag)

- What: rm the 8 v0.x suites in phase 3a.
- Why rejected: repo discipline (retire-with-ADR, git-history-as-
  archive) — Yoo-Harman N10 selection means they leave the CI gate,
  not existence.

### Alternative 3: Rewrite the test tree around one framework first

- What: unify all suites onto a single runner/framework before any
  of the three phases.
- Why rejected: the 16 root suites + 108-law battery are green,
  fast (0.19s), and prophecy-automated; a framework rewrite buys
  nothing measurable today and risks the protected assets — the
  actual gaps (coverage/ASan/seed/render-smoke) are orthogonal to
  the framework question.

## References

- The two phase-three follow-up ADRs as filed: [`ADR-0061a`](ADR-0061a-archaeology-suites-leave-ci-gate.md) (the layout-convergence half — archived at tag `archaeology-suites-2026-12-12`, the manifest unification, and the REFUSED measurements move with its measured reason)
- [`ADR-0061b`](ADR-0061b-ci-converges-cmake-single-track.md) (the convergence half — the linux-make job retired from CI with its three unique contributions rehomed; nightly.yml landed as the slow-gate home)
- [`ADR-0062`](ADR-0062-one-instruments-parent-for-research-strata.md) (the physical homing this plan's Phase 3 left open: the three research strata under ONE instruments/ parent, git-mv with bytes untouched; the gcov pollution at the root purged)

- The proposal document `Planexverificationthe verification-system refactor plan.docx` (chapters 3,
  7, 8, 12: the N-table, R/G/O lists, phase route with acceptance
  criteria, and the full source register with tiers)
- EWD249 (N1); IEEE 1012 (N2); ISO/IEC 25010 (N3); ISO/IEC/IEEE
  29119 (N4); DO-178C (N5); Claessen & Hughes ICFP 2000 (N6);
  Segura et al. TSE 2016 (N7); Inozemtseva & Holmes ICSE 2014 (N8);
  Just et al. FSE 2014 + Kintis et al. 2018 (N9); Yoo & Harman STVR
  2012 (N10); Duvall et al. 2007 / Humble & Farley 2010 (N11);
  Myers 1979 / Beizer 1990 (N12)

## HISTORY

- 2026-12-11 — Filed as Proposed. The verification-system refactor
  plan registered: twelve tiered norms, measured baseline, diagnosis
  (two protected assets exceed norms; four minimums below), R/G/O
  lists, three rollback-safe phases, hard constraints (differential
  gate and doc gates untouched, always-green, no coverage quotas);
  structural changes deferred to ADR-0061a/0061b at phase execution.
