<!--
freshness: { owner: "oldaying", reviewed: "2026-12-12" }
-->

# ADR-0061a: The archaeology suites leave the CI gate (the layout-convergence half of ADR-0061's Phase 3) — v0.x prototype suites archived to a tag, the dual test manifests unified to one file, and the measurements data-out-of-tree move REGISTERED AS NOT EXECUTED with its reason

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

- When deciding whether a v0.x prototype suite should run in the CI
  gate (the answer this ADR registers: no — local `make` target only,
  git tag archives the last green state).
- When a new test executable is added: the single manifest
  `tests/MANIFEST` (landed by this ADR) is the ONE list both CI jobs
  and the precheck scripts read; adding a suite means editing one
  file, not three hand-synced lists.

## When NOT to use this decision

- As license to delete the archaeology suites or their make targets:
  Yoo-Harman selection discipline (the N10 registration in ADR-0061)
  means they leave the CI GATE, not existence — local `make test_v05`
  keeps working, and the tag `archaeology-suites-2026-12` keeps the
  last CI-green state of their sources reachable.
- As precedent for retiring the differential arms (slice/, v5/) from
  CI: those are the MASTER GATE (ADR-0026 Decision 4), a different
  order of asset entirely; this ADR's scope is the v0.x prototype
  stratum only.

## Status

Proposed — 2026-12-12. This ADR executes Phase 3's layout half as
scoped by ADR-0061, with TWO honest scope corrections registered at
filing time (both are the plan meeting the measured reality):

1. **The archaeology set is FIVE suites, not eight** (the proposal's
   R1 said eight). Measured: `test_v05_retire`, `test_v06_interaction`,
   `test_v07`, `test_v08`, and `test_v3_prototype` are the v0.x
   prototype stratum. `test_redo`, `test_afford_hints`, `test_wheel`,
   `test_forms_scan` are the CONTEMPORARY v0.9 surface (ADR-0029
   through ADR-0033, ADR-0045) and stay in CI. The proposal's "8
   version-archaeology suites" count was wrong at the granularity
   that matters.
2. **Measurements data-out-of-tree is NOT EXECUTED, and this ADR
   registers why** (the proposal's O2 move). Measured: the ENTIRE
   measurements/ tree is 64KB (17KB of CSV+RESULT+.c across two E2
   legs). The rustc-perf/Blender rationale for data-out-of-tree is
   clone-weight and append-only discipline at MB/GB scale — both
   inapplicable at 64KB. Against that: `ADR-0051` carries a live
   markdown link to `measurements/e2-tearing-leg/RESULT.md`, and
   the E-series RUNBOOK gate (ADR-0028 F12) reads the tree on every
   push — moving the data would break a validated ADR's link and a
   standing gate for a benefit measured in zero kilobytes. The
   honest registration: the proposal's own acceptance criteria for
   P3 ("repo tree contains no measurements/ CSV data") is REFUSED
   with the reason recorded here; a future move requires its own ADR
   AND a real scale problem to solve.

## Context

ADR-0061 Phase 3a scoped: archaeology suites out of CI, the R3 dual
manifest merge, measurements data out of the tree. Executing the
scope honestly required re-measuring three things:

**Which suites are actually archaeology?** The v0.x prototype stratum
is five suites (v0.5 leak-budget retire, v0.6 interaction prototype,
v0.7/v0.8 line verification, v3 prototype). Each verifies a retired
version semantics whose live successor assertions exist in the
contemporary battery — with the honest granularity that this
equivalence is PARTIAL per suite (the v06 interaction invariant's
home is the interaction suite itself; the L2 leak-retire counts are
in test_core's 44 assertions) and the archiving rationale does NOT
rest on equivalence — it rests on the Yoo-Harman N10 criterion: these
suites have no failure history in the semantic sense (their recent
touch history is toolchain-warning fixes: the VS18 C4244
source-level conversion cleanup, one ASAN counting-destructor leak
fix — never a semantic red), they never gate a change decision, and
the git tag preserves exactly what they verified.

**Does the dual-manifest drift exist as claimed?** Yes, measured:
ci.yml carries the suite list THREE times in hand-synced form (the
cmake job's `./build/test_*` block, the make job's `make test_*`
steps, and the windows job's PowerShell `$tests` array — plus the
CMakeLists add_test list as a fourth). The 8-CMake-only-demos
incident recorded in check_build_sync's rationale is the same drift
class. The unification lands as `tests/MANIFEST` — one ordered list
of executable names — read by all consumers.

**Is the measurements move justified?** No (the scope correction
above): 64KB total, a validated ADR's live link, and a standing gate
versus a clone-weight rationale that does not apply at this scale.

## Decision

1. **The five v0.x prototype suites leave the CI gate** (both jobs'
   step lists and the windows PowerShell array), in the same commit
   that lands the git tag `archaeology-suites-2026-12-12` pointing
   at the last CI-green state of their sources. Local `make
   test_v05`/`test_v06`/`test_v07`/`test_v08` targets and the
   CMakeLists targets stay (they are the local-archaeology escape
   hatch); the `check_build_sync` gate keeps them honest.
2. **`tests/MANIFEST` becomes the single test-executable list**: the
   cmake job's run step and the windows job's `$tests` array are both
   GENERATED from it (a three-line shell read in each job), and the
   manual lists are deleted. The manifest lists the CONTEMPORARY
   suites only (post-archiving); its header comment carries the
   one rule: "a suite enters CI by entering this file; a suite
   leaves CI by leaving it — in the same commit as the change that
   makes it stale."
3. **Measurements data stays in-tree**, registered with the
   measured reason (64KB; ADR-0051's live link; the F12 gate's
   read). The proposal's P3 acceptance criterion "no CSV data in
   tree" is REFUSED and this ADR is the record.
4. **The docs/reference/testing.md layout table** gains the
   manifest row and the archaeology-archive row, keeping the
   charter current with the actual state.

## Essence Check

### Q1. Which essence axis does this decision affect?

None for the kernel (CI gate composition and a manifest file; the
band, the API surface, and the differential arms are untouched —
the zero-diff constraint verified by the same-commit gate runs).

### Q2. Does it compress or increase human cognitive bandwidth?

Compresses: three hand-synced lists become one file; "which suites
gate CI" becomes a grep away; the archaeology stratum becomes one
tag instead of five forever-green CI steps.

Tradition: the selection-not-deletion stance is Yoo & Harman's
regression-testing selection survey (STVR 22(2), 2012 — the N10
registration: re-running everything on every push is one point in
a design space, selection is an engineering decision that must be
explicit); the manifest-as-single-source is the LLVM testing
guide's own layout discipline (https://llvm.org/docs/TestingGuide.html
— the placement and running of tests is itself documented, fetched
2026-12-11, cited in ADR-0061's proposal chapter 5).

### Q3. Is there a gap between the claim and the implementation?

The claim "archived" is made real by the tag landing in the same
commit; the claim "one manifest" is made real by the two jobs
reading it; the refused criterion is recorded here, not silently
dropped.

### Q4. What is the cost, and who can verify it?

Cost: the archaeology suites lose continuous re-verification on
push (bounded by: no semantic failure history; tag preserves the
last green state; local targets remain). Verified by: CI green on
the landing commit, the tag existing (`git tag -l`), and the
manifest being the only suite list (`grep -c "test_" ci.yml` drops).

### Q5. What are the counterexamples?

A v0.x semantics change would now surface only when the local
target runs — the counterexample is a hypothetical v0.5 leak
reintroduction that CI would no longer catch. Registered: the
retire semantics' live guards are test_core's assertions and the
four-column ADR discipline; if a future change reintroduces a
retired leak, test_core's L2 counts and the doc gates are the trip
wires, and the local archaeology target remains runnable.

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged (the append-only band). The tag is git metadata, not
product state.

### P2. Who owns control flow?

Unchanged (the app + CI orchestrator). Which suites CI RUNS is gate
composition, not product control flow.

### P3. What is the unit of composition?

Unchanged (V6Entry). The manifest names executables; it composes
nothing.

### P4. How is time modeled?

Unchanged. The tag is a git-time point-in-freeze, aligned with the
ADR lifecycle's directory-as-state convention.

### P5. Who may change what?

The manifest is now the write-once-per-change surface for CI suite
membership (the "same commit" rule); the archaeology sources become
read-mostly (their last CI-green state frozen at the tag).

### P6. How does the system perceive itself?

Unchanged for the product; CI's self-perception sharpens (one
manifest instead of three drifted lists — the drift class itself
dies).

### P7. Through what channel does a human perceive change?

The manifest file (a plain list a human reads in five seconds), the
testing.md layout table, this ADR, and the changelog.

## Consequences

### Positive

- CI steps drop by 5 (cmake job) + 5 (make job) while the
  contemporary surface is unchanged; the drift class that produced
  the 8-CMake-only-demos incident dies with the single manifest.
- The proposal's R1 finally lands at the CORRECT granularity (5
  suites, not 8) — the correction itself is registered evidence
  that the plan's acceptance criteria were measured against
  reality, not assumed.

### Negative

- The archaeology stratum is no longer continuously re-verified;
  a hypothetical reintroduction of retired v0.x semantics would be
  caught by test_core/doc gates, not by the v0.x suites themselves.

### Neutral

- measurements/ stays 64KB in-tree (registered with the reason; a
  future out-of-tree move needs its own ADR AND a scale problem).

## CAVEATS

| Claim | Status | Evidence |
| --- | --- | --- |
| Archaeology set = 5 suites (proposal said 8) | MEASURED CORRECTION | suite-by-suite ADR mapping: redo/hints/wheel/forms_scan are ADR-0029..0033/0045 contemporary v0.9 surface |
| No semantic failure history for the 5 suites | MEASURED | git log over the suite files: only toolchain-warning fixes (C4244) and one ASAN leak fix; no semantic red |
| measurements/ is 64KB total | MEASURED | du -sh (2026-12-12) |
| ADR-0051 live-links measurements/e2-tearing-leg/RESULT.md | MEASURED | grep of the validated ADR (a markdown link; links gate would red on move) |
| The dual→triple manifest drift exists | MEASURED | ci.yml carries the suite list in the cmake block, the make steps, and the windows PowerShell array |
| Yoo-Harman N10 as the archiving rationale | REGISTERED (primary source) | STVR 22(2) 2012 survey, cited in ADR-0061's N-table |
| LLVM manifest discipline | REGISTERED (primary source) | llvm.org/docs/TestingGuide.html fetched 2026-12-11 |

## Known issues

- 2026-12-12 (filing): the proposal's P3 measurements criterion is
  refused with the measured reason — a successor ADR may revisit
  with a real scale problem as the trigger.

## Refutation Criteria

This decision is wrong if any of the following shows up:

1. A change lands that reintroduces a retired v0.x semantics and
   NEITHER test_core NOR the doc gates catch it while the local
   archaeology target WOULD have (the counterexample materialized).
2. The manifest itself drifts (a suite appears in CI that is not in
   tests/MANIFEST, or vice versa) — the unification failed.
3. The tag does not exist or does not point at the last green state
   of the five suites' sources.
4. The windows job hand-maintains its `$tests` array instead of
   reading the manifest (the drift class survived the fix).
5. The differential arms (slice/v5/client) show any diff in the
   landing commit (the zero-diff constraint broken).

## Regression Clause

If this ADR is withdrawn: the five suites return to the CI step
lists (one commit each direction), the manifest may stay (it is a
strict improvement independent of the archiving decision), the tag
remains as history. No product code is involved in either
direction.

## Alternatives Considered

### Alternative 1: Keep all five suites in CI (do nothing)

- What: leave the v0.x stratum riding every push.
- Why rejected: the N10 stance — never-failing suites in every-push
  gates are pure overhead; the tag preserves what they verified; the
  counterexample risk is bounded by test_core's live assertions.

### Alternative 2: Delete the five suites outright

- What: rm tests/test_v0*.c and their targets.
- Why rejected: the repo's own retirement discipline (retire with
  ADR + git-history-as-archive; the ADR-0058 conv/ retirement
  precedent); Yoo-Harman selection is about which tests RUN, not
  which tests EXIST.

### Alternative 3: Execute the measurements out-of-tree move as scoped

- What: tag measurements/, move CSV+RESULT out, keep harness.
- Why rejected: MEASURED — 64KB total, one validated ADR's live link
  breaks, one standing gate (F12) reads the tree, and the
  clone-weight rationale does not exist at this scale. Registered as
  refused in this ADR's Status section.

## References

- ADR-0061 (the parent plan; its Phase 3a scope, corrected by this
  ADR's two registrations)
- Yoo & Harman, "Regression Testing Minimisation, Selection and
  Prioritisation: A Survey", STVR 22(2), 2012 (the N10 registration)
- llvm.org/docs/TestingGuide.html (fetched 2026-12-11; the
  manifest/layout discipline)
- docs/reference/testing.md (the layout charter updated by this
  ADR's Decision 4)

## HISTORY

- 2026-12-12 — Filed as Proposed. The layout-convergence half of
  ADR-0061 Phase 3: five v0.x prototype suites archived to the tag
  `archaeology-suites-2026-12-12` and out of the CI gate; the dual
  (actually triple) test lists unified into tests/MANIFEST read by
  both CI jobs; the measurements data-out-of-tree move REFUSED with
  the measured reason (64KB scale, ADR-0051's live link, the F12
  gate) — the proposal's own acceptance criterion corrected at
  filing time. Zero product-code involvement; the differential
  arms' zero-diff constraint re-verified in the landing commit.
