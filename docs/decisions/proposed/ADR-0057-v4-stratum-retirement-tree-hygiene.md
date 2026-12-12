<!--
freshness: { owner: "oldaying", reviewed: "2026-12-11" }
-->

# ADR-0057: The v4 stratum retires from the tree — the clean-room verification artifact leaves the working set (its 19/19 verdicts and ADR-0012's four findings are the corpus's evidence, not its files), while the live differential baselines (slice/, v5/) and the active research front (conv/) stay untouched

> Filed under `decisions/proposed/` per the lifecycle. Paradigm Check
> included (filled, P1–P7). Refutation Criteria and Regression Clause
> are mandatory (ADR-0024 discipline).

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the file
moves from `decisions/proposed/` to `decisions/accepted/`. The current
authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-11

## When to use this decision

- When touching the tree's strata layout: this ADR is why `v4/` is gone
  and why `slice/` + `v5/` + `conv/` + `measurements/` are NOT.
- When someone asks "should v5 (or slice, or conv) be deleted too,
  since it's retired": this ADR's Context is the answer — the
  three-question rule (ADR, CI payload, differential baseline) sorts
  every stratum, and only v4 fails all three.
- Before re-adding any v4-shaped clean-room layer: read the
  Regression Clause first.

## When NOT to use this decision

- As license to delete the ACTIVE research front (`conv/`): it is the
  live paradigm line (ADR-0035's spike, the tape lineage's own parent).
- As license to delete the differential baselines (`slice/`, `v5/`):
  CI runs their suites and the v5-vs-slice differential on every push;
  ADR-0026 Decision 4's master gate depends on both arms existing.
- As precedent for deleting `measurements/`: it is append-only raw
  data ("append-only"), a different class entirely.

## Status

Proposed — 2026-12-11. The v4/ stratum (21 files, one commit, last
touched 2026-08-31, zero activity since) is deleted from the working
tree along with its one dependent, tests/test_v4_orthogonality.c, and
the CMake block that built them both (planex_v4_lib + the test
executable). Git history carries the sources (last SHA e993588);
the ADR corpus carries the verdicts (19/19 at the pressure test,
ADR-0012's four findings — two L2 signature leaks, one migration
gap, one protocol coupling — and ADR-0048's disposition that
retired the enumerated-essence READING while keeping the role
mapping). The remaining strata are untouched BY DECISION, not by
oversight: slice/ and v5/ are frozen DIFFERENTIAL BASELINES under
live CI payload (the make-family and cmake-family jobs run their
suites every push); conv/ is the active research front; the
map's three-question rule (ADR? CI payload? differential baseline?)
fails for v4 alone — it was the repo's own declared "oneonetrue
correctabovedead layer" (REPOSITORY_MAP.md §4, "the only true dead
layer") before this ADR executed the deletion.

## Context

The repository owner asked the direct question after ADR-0056
dissolved v6/: should the v4/ and v5/ folders — and other retired
code — be deleted too? The honest answer requires the map's own
three-question rule, applied to each candidate:

| Stratum | ADR? | CI payload (live)? | Differential baseline? | Verdict |
| --- | --- | --- | --- | --- |
| `v4/` | ADR-0012 (verifications done) | **NO** — no make target, no CI job runs test_v4_orthogonality (the linux-cmake job builds it only because CMakeLists lists it; no workflow step ever executes it; the make build never had it) | NO — never a lockstep arm | **dead layer — delete** |
| `slice/` | ADR-0025 | YES — `make -C slice test` + rebound-check in two CI jobs; the cmake job runs its three binaries; classic_arm links the SHIPPING kernel (rewired ADR-0056) | YES — v5's differential's reference arm | **frozen baseline — keep** |
| `v5/` | ADR-0026..28 | YES — eight suites + rebound + golden in the same jobs; the windows cmake job runs seven of its binaries | YES — the differential's probe arm against slice | **frozen baseline — keep** |
| `conv/` | ADR-0035 + the tape line | three-leg self-audit (its own suites run green today; the root build does not depend on it) | its role is the TAPE LINEAGE's parent (conv/tape/c is the frozen evidence leg ADR-0052 cites) | **active front — keep** |
| `measurements/` | — | append-only raw data, consumed by scripts/check_e_series_runbook.sh and the analyze scripts | — | **data, not code — keep** |

The deletion criteria that ADR-0056 used for the nine kernel files
applies here with one difference: v6/ was PROMOTED (its kernel
became src/), while v4/ is genuinely retired — nothing in the
shipping tree derives from it. The v4 abstractions'
(Interpretant/Perlocution/Breakdown) semantics ship through
src/actor.c + src/breakdown.c (the v3 Path B forms, per ADR-0048's
disposition: the role mapping lives in the conversation kernel,
the enumerated-essence reading was retired) — NOT through v4's
own files, which nothing links.

One honest caveat, registered rather than hidden: the CMake build
DID compile v4 (planex_v4_lib) on every linux-cmake and windows
job — as a BUILD artifact, never as a TEST. The deletion therefore
removes compile surface, not verification surface: no CI verdict
changes. The local falsification before deletion: building and
running the suite by hand one final time — 19/19 OK, exit 0 — the
verdict is recorded HERE, and the ability to reproduce it lives
in git history (`git checkout e993588 -- v4/ tests/test_v4_orthogonality.c`).

## Decision

1. **Delete the v4/ stratum from the working tree.** 21 files, one
   commit (fe79822, 2026-08-31), zero activity in the three months
   since; the repo's own map called it the only dead layer.
2. **Delete its one dependent:** tests/test_v4_orthogonality.c, and
   the CMake block (planex_v4_lib, the executable, the add_test
   registration). The Makefile never referenced v4; no workflow
   step ever ran the suite.
3. **Keep the remaining strata, each with its reason recorded in
   the table above** — this ADR is the standing answer to "delete
   the other retired code too": the three-question rule is the
   criterion, not folder age or retirement status.
4. **The evidence preservation rule:** ADR-0012's findings and
   ADR-0048's disposition remain the canonical record; the deleted
   files are one `git checkout e993588 -- v4/` away. The
   deprecation-registry's v4-design entries (px_closure_get_status's
   removal-at-ABI-break design note) are DESIGN records about the
   SHIPPING API's future, not v4-code dependencies — they stay as
   written.
5. **The falsification record:** the suite ran 19/19 green
   immediately before deletion (this ADR's Status field), so the
   retirement deletes a PASSING instrument, not a broken one —
   the same discipline ADR-0056 applied to the differential gates.

## Essence Check

### Q1. Which essence axis does this decision affect?

None of the seven — the shipping kernel is untouched (v4 never
linked into planex_lib); the deletion is tree hygiene. The one
affected surface is the REPO's own cognitive shape: one fewer
"what is this folder for?" answer a new reader must resolve.

### Q2. Does it compress or increase human cognitive bandwidth?

Compresses: the map's strata table loses its one dead row; the
README's strata paragraph loses a clause; `ls` at the root shows
only layers that either ship, gate, or research. The cost is
bounded: git history and this ADR are the map to what was removed.

Tradition: Alexander's pattern-language discipline is the standing
cite for this class of move — every pattern (here: every stratum)
 earns its place in the language by being live; a pattern nobody
can instantiate (v4: no make target, no CI step, no differential
role) is retired from the language, not archived in it. The
band's own lineage echoes it: the conversation kernel's
session-types leg (ADR-0043) is the same rule in protocol form —
a session nobody can open is a session that has ended.

### Q3. Is there a gap between the claim and the implementation?

No — the claim is exactly "a dead layer is gone, the live ones
remain," and the tree is checkable against it in one `ls`. The
one nuance (CMake compiled-but-never-ran) is registered in Context.

### Q4. What is the cost, and who can verify it?

Cost: ~2,600 lines of clean-room C leave the working set; anyone
needing the v4 pressure test re-runs it from git history. Verified
by: the sync gate (14 src files, both build systems), the links
gate (117 files resolve), CI green on the tree without it.

### Q5. What are the counterexamples?

A future essence question that genuinely needs a fourth
clean-room re-derivation (the ADR-0009->0048 arc restarting);
a CI job discovered to have secretly depended on v4 (none exists
today — checked make, cmake, workflows, scripts); the deprecation
registry drifting from the shipped ABI (its own gates watch that).

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged — the band (src/tape_kernel.c) is the shipping state
home since ADR-0056; v4 held no state anyone reads.

### P2. Who owns control flow?

Unchanged — the app owns the loop; v4 had no flow of its own to
own.

### P3. What is the unit of composition?

Unchanged — the px_* API family. The v3 Path B files (actor.c,
breakdown.c) were never v4's and are not touched.

### P4. How is time modeled?

Unchanged — wall-clock on the estimate, the band's seq clock
beneath; v4 modeled nothing the shipping kernel uses.

### P5. Who may change what?

The strata table's own rule gains a retirement column: a layer
may leave the tree only through an ADR that names what keeps the
evidence (git history + corpus) and what keeps the verification
(the verdict lines recorded in the ADR itself).

### P6. How does the system perceive itself?

Unchanged — Gate 15's retirement-state checker plus the build-sync
gate; this deletion adds no new gate (v4 has no successor to
guard against re-smuggling — nothing would ever link it again;
the build-sync gate's "every src/*.c referenced by both build
files" rule already forbids silent re-addition to src/, and v4/
as a directory holds nothing the shipping surface wants).

### P7. Through what channel does a human perceive change?

The tree (v4/ absent), the map's strata table (the dead row
struck), this ADR — the same channel the owner's question
arrived through.

## Consequences

### Positive

- The root directory is layers-with-purposes only: shipping
  (src/include/tests/examples), gates (scripts/CI), baselines
  (slice/v5), research (conv), data (measurements), docs.
- The README's strata paragraph and the map's table lose their
  one "awaiting an explicit deprecation ADR" IOU — this ADR IS
  that IOU paid.
- Compile surface shrinks: linux-cmake and windows jobs stop
  building 21 files they never executed.

### Negative

- A reader wanting v4's pressure test must know git history
  exists (the ADR's Context names the exact command).
- The deprecation registry's "v4 design" entries now point at a
  stratum that is not in the tree — they are design-history
  records (deliberately kept verbatim: they describe the SHIPPING
  API's own future, and their ADR links resolve).

### Neutral

- slice/ and v5/ remain frozen baselines until a future ADR
  retires THEM (the map's rule: their CI payload and differential
  role keep them alive; this ADR does not touch either).

## CAVEATS

| Claim | Status | Evidence |
| --- | --- | --- |
| v4 suite green at deletion time | MEASURED | 19/19 OK, exit 0 (run by hand immediately before git rm, this ADR's filing day) |
| No CI step executed the v4 suite | MEASURED | grep of all workflows: no `test_v4_orthogonality` run step in ci.yml/docs.yml/static (linux-cmake built it via CMakeLists only; the windows job's test list names 29 binaries, none is v4's) |
| The make build never referenced v4 | MEASURED | grep Makefile: zero v4 paths |
| Build-sync gate green post-deletion | MEASURED | check_build_sync.sh PASS — 29 examples, 14 src files, both systems agree |
| Links resolve post-deletion | MEASURED | check_links 117/117 (the one abstraction-form.md link re-anchored to git history at e993588) |
| v5/slice/conv untouched by this ADR | MEASURED | git status shows only v4/ + its three dependents (test, CMake block, the one doc link) |

## Known issues

- 2026-12-11 (filing): conv/tape/c (the frozen C evidence leg of
  the tape lineage, ADR-0052's cited parent) is a similar-shaped
  question this ADR deliberately does NOT answer — it is part of
  the active research line's own history and stays until a
  tape-line ADR retires the whole line on its own terms.
  RESOLVED same day: ADR-0058 retires the whole conv/ line; the
  leg's verdicts (35 laws, 0-torn) were already harvested into
  the shipping tape kernel's own record (ADR-0052/0056) and the
  spike's final green (9/9 + C leg) is recorded there.
- 2026-12-11 (filing): the UPGRADING.md "v4 (released 2026-08)"
  section and deprecation-registry entries describe the v4 DESIGN
  arc (the planned ABI break's registry); they are kept — they
  document the shipping API's recorded design decisions, and
  the plan-record is not the deleted tree.

## Refutation Criteria

This decision is wrong if any of the following shows up:

1. **A workflow or gate fails** for a missing v4 path (something
   DID depend on it that the greps missed). Observable: CI red
   with a v4/ path in the error.
2. **An essence claim is found unverifiable** because it cited
   v4's files as its only evidence and the ADR corpus's record
   is insufficient (observable: a doc-gate or review finding).
3. **The three-question rule misclassifies a future stratum**
   because this deletion set a "delete retired code" precedent
   broader than v4 (observable: someone deletes slice/ or v5/
   citing THIS ADR — the table above is the explicit anti-
   precedent).

## Regression Clause

If this ADR is withdrawn: restore with
`git checkout e993588 -- v4/ tests/test_v4_orthogonality.c`
plus the CMake block (in this ADR's Decision 2) — and re-run the
suite (19/19 expected at that history). What may NOT return is
the map's "awaiting an explicit deprecation ADR" IOU: it is
paid. Deleting slice/, v5/, conv/, or measurements/ by citing
this ADR is a misreading — the three-question rule and the table
in Context are the boundary.

## Alternatives Considered

### Alternative 1: Delete v4/, v5/, AND slice/ in one sweep

- What: retire all retired strata at once (the owner's question
 literally lists "v4, v5filefolder…otheritalreadyretirement'sinsteadcode").
- Why rejected: v5/ and slice/ are NOT retired code — they are
  the live differential pair whose eight suites + rebound +
  golden CI runs every push, and v5's differential IS the master
  gate ADR-0026 Decision 4 registered. Deleting them would
  silently destroy the repo's standing falsification
 instruments. The honest reading of "retirement'sinsteadcode" is v4 alone
  (the map's own dead-layer verdict), plus v6/ which ADR-0056
  already dissolved.

### Alternative 2: Keep v4/ but add a CI job running its suite

- What: make the stratum "live" by paying its CI cost.
- Why rejected: the question it answered (are the v4 seams
  orthogonal?) is CLOSED — ADR-0012 answered it, ADR-0048
  disposed of the reading, and the shipping semantics live in
  the v3 Path B files the band kernel now carries. Paying CI
  forever to re-verify a closed question is the PLATFORMS.md
  demo-table rot class in miniature.

### Alternative 3: Archive v4/ to a branch instead of relying on history

- What: cut a `archive/v4` branch, then delete from main.
- Why rejected: git history IS the archive (the stratum has
  exactly one commit; e993588 is its fullest form) — a duplicate
  branch adds a maintenance surface without adding information.

## References

- ADR-0012 (the pressure test whose findings the corpus keeps)
- ADR-0048 (the disposition that retired the reading, kept the
  role mapping — v4's semantic descendants)
- ADR-0056 (the deletion criteria's precedent — PROMOTION vs
  RETIREMENT distinguished)
- REPOSITORY_MAP.md §4 (the map's own dead-layer verdict and
  three-question rule)
- ADR-0026 Decision 4 (why v5/slice must live: the differential)
- ADR-0025 (slice's own registration)
- ADR-0035 (conv's registration — the active front)

## HISTORY

- 2026-12-11 — Filed as Proposed. The v4/ stratum (21 files, one
  commit, 2026-08-31, zero CI test payload, zero differential
  role — the map's only dead layer) is deleted with its test and
  CMake block; the suite ran 19/19 green immediately before the
  deletion (recorded here); slice/, v5/, conv/, measurements/
  stay with their reasons tabled; the map's "awaiting an explicit
  deprecation ADR" IOU is paid by this memo.
