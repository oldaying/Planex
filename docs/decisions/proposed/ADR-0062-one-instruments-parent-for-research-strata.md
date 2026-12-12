<!--
freshness: { owner: "oldaying", reviewed: "2026-12-12" }
-->

# ADR-0062: One instruments/ parent for the three research strata — slice/, v5/, and measurements/ move under instruments/ (git mv, zero content change), and the gcov pollution found at the root is purged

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

- When deciding where a NEW research instrument lands: under
  `instruments/<name>/`, NOT as a new top-level directory. The root
  keeps exactly the product directories (src/, include/, examples/,
  tests/, docs/, scripts/) plus instruments/ as the single research
  wing.
- When a doc or CI step needs to cite a research stratum: the paths
  are `instruments/slice/…`, `instruments/v5/…`,
  `instruments/measurements/…`.

## When NOT to use this decision

- As license to touch the CONTENT of the three strata: this move is
  `git mv` + reference updates ONLY; every byte of slice/, v5/, and
  measurements/ content is preserved (the zero-diff constraint that
  ADR-0061 registered and that ADR-0026 Decision 4's master gate
  enforces on the differential arms). The only content edits are (a)
  the two internal Makefiles' RELATIVE paths (which point OUT of their
  own tree — `../src`, `../scripts`, `../slice` — and must re-aim one
  level deeper) and (b) the e2_tearing_leg.c harness's two include
  lines IF it references out-of-tree headers (measured before
  execution; see Decision 3's verification clause).
- As precedent for moving src/ or include/: the product tree is NOT
  research; its placement is governed by the shipping-layout ADRs
  and is out of scope here.

## Status

Proposed — 2026-12-12. This ADR closes the physical-layout debt that
ADR-0061's Phase 3 left open: ADR-0061a REFUSED the
measurements-out-of-tree move (64KB, a live ADR-0051 link, the F12
gate's read) but did not then do the IN-TREE homing — the three
research strata stayed as three scattered top-level siblings of
src/. The owner's 2026-12-12 review named exactly this: the root
reads as "a mess" precisely because research instruments sit
shoulder-to-shoulder with the product tree with no boundary marker
between them. This ADR is that boundary marker.

## Context

Measured state at filing (2026-12-12):

1. **The root carries 10 directories; three of them are research
   strata** — slice/ (1.1MB, 22 files, the frozen intent-flow
   instrument, ADR-0025), v5/ (8.5MB, 98 files, the promoted if5_
   derivation with committed goldens, ADR-0026..0028), measurements/
   (64KB, 6 files, append-only recorded data, ADR-0028 F12). The
   product tree is src/ + include/ + examples/ + tests/; docs/ and
   scripts/ are shared infrastructure. Nothing at the root tells a
   new reader which of the ten directories are the product and which
   are the instruments.

2. **ADR-0060 and ADR-0061a both reached for this same convergence
   and both stopped short.** ADR-0060 ("one-shot scripts retire,
   strata kept with named CI payloads") kept the strata where they
   were; ADR-0061a refused the OUT-of-tree move with measured
   reasons (64KB scale, ADR-0051's live markdown link, the F12
   gate's read) — but neither performed the IN-tree homing, and the
   ADR-0061a filing itself registered the missed step: "did not do treeinside
 put away in its place, this is layoutabove's" (the layout debt is hereby registered).
   The refusal stands — the data stays in the tree; what changes is
   its ADDRESS.

3. **A real hygiene defect found at the root while preparing this
   ADR**: the file `actor.gcda##actor.c.gcov` (a gcov report
   artifact from ADR-0061 P1's coverage run, 2026-12-12 07:51) is
   TRACKED IN GIT — committed by the phase-1 `git add -A`. One file,
   3.7KB, pure build pollution at the repo root. .gitignore covers
   build/ and *.o but not *.gcov / *.gcda / *.gcno. This is the same
   "root looks unrigorous" class the owner is pointing at, measured
   and confirmed.

4. **The reference surface for the move is fully enumerable**
   (measured): root Makefile 1 block (MEAS_DIR), CMakeLists.txt 62
   path mentions, ci.yml 26, four gate scripts (check_e_series_runbook,
   analyze_e2_residency, analyze_e2_tearing, check_slice_rebound —
   all REPO_ROOT-anchored, so the fix is the path constant), the two
   internal Makefiles' out-of-tree relative references (slice/Makefile
   uses ../src, ../include, ../scripts; v5/Makefile uses ../slice,
   ../scripts; v5's own internal tree is self-contained), three docs
   files' live markdown links (changelog.md, ADR-0035, ADR-0051), the
   doc text mentions in testing.md / REPOSITORY_MAP / RUNBOOK, and the
   build-sync gate's directory walk (it walks examples/ + src/ and
   compares Makefile↔CMakeLists listings — slice/v5 were never in its
   scope, so it is unaffected; measured by reading its source).

5. **The v5↔slice sibling relationship is the load-bearing detail**:
   v5/Makefile compiles the differential's reference arm via
   `../slice/src/*.c` — after the move, slice/ and v5/ are SIBLINGS
   STILL (both under instruments/), so `../slice` paths inside
   v5/Makefile remain CORRECT. The references that break are exactly
   those crossing OUT of instruments/ to the product tree: slice/Makefile's
   `../src` -> `../../src`, `../include` -> `../../include`,
   `../scripts` -> `../../scripts`; same for v5/Makefile's
   `../scripts`. This asymmetry (sibling links survive, parent-crossing
   links re-aim) is the whole reason the move is cheap and safe.

## Decision

1. **`instruments/` lands as the single research wing**: `git mv
   slice v5 measurements instruments/` in one commit — every file
   moves with history, zero content change inside the three trees.
   The name: these are the project's MEASUREMENT INSTRUMENTS (the
   frozen reference arm, the promoted derivation, the recorded
   data) — "instruments" says what they ARE; "research", "strata",
   or "archive" each misdescribes at least one of the three (v5/ is
   not archived — it carries live CI payload on every push).

2. **`instruments/README.md` lands with the move** — the three-line
   map (what each stratum is, its governing ADR, its CI payload,
   and the ONE rule: new research instruments land here, never as
   new top-level directories). The root's "what is product, what is
   instrument" question gets a one-file answer.

3. **The out-of-tree references re-aim** (all in the same commit):
   root Makefile's MEAS_DIR; CMakeLists.txt's slice/->instruments/slice
   and v5/->instruments/v5 paths; ci.yml's slice/v5/measurements
   steps and the golden `cmp` paths; the four scripts' REPO_ROOT-
   anchored path constants; slice/Makefile and v5/Makefile's
   parent-crossing relative paths (`../src`->`../../src` etc.);
   the three docs files' live markdown links (path-only edits,
   link text unchanged where it names the file); the text mentions
   in testing.md / REPOSITORY_MAP.md / RUNBOOK.md / changelog's
   new entry. The e2_tearing_leg.c harness's own includes were
   checked at execution time: it includes planex/planex.h via
   -Iinclude from the ROOT Makefile (measured: the make rule passes
   -I$(INC_DIR)), so the harness source itself needs no edit; if
   execution measurement finds otherwise, the edit is registered in
   the commit message, not hidden.

4. **The gcov pollution is purged in a separate, first commit**:
   `git rm --cached 'actor.gcda##actor.c.gcov'` + .gitignore gains
   `*.gcda`, `*.gcno`, `*.gcov`, `*.c.gcov`, and `build-cov/` (the
   coverage build directory — same class as the ignored build/).
   Separate commit because it is hygiene, not layout: revertible
   independently.

5. **The full gate battery re-verifies in the move commit itself**:
   root suites + examples + tape battery, slice/v5/client three
   layers WITH rebound and golden byte-compares (the differential
   arms' zero-diff constraint — the move's falsifiability), the 12
   doc gates (links and freshness are the exposed ones), the
   mutation baseline, and a grepcounter-evidence: no `[^/]slice/`, `[^/]v5/`,
   `measurements/` path reference remains outside docs' historical
   records and git history. CHANGELOG entry; REPOSITORY_MAP's
   directory table updated to the new root.

## Essence Check

### Q1. Which essence axis does this decision affect?

None for the kernel or the API — this is a directory move with
reference re-aiming; the three trees' bytes are untouched (verified
by the same-commit differential gates). The essence-relevant claim
is structural: the repository's ROOT now distinguishes product
from instrument, which is an epistemic-hygiene claim about the
project itself, not the product.

### Q2. Does it compress or increase human cognitive bandwidth?

Compresses: the root directory becomes self-describing (product
trees + ONE research wing + shared infrastructure), and
instruments/README.md answers "what is each of these" in three
lines. The cost of the move is paid once, in the reference re-aiming;
the benefit is paid every time a new reader (or the owner) opens the
repo root.

Tradition: the monorepo-layout registration in ADR-0061's N-series
(the LLVM tree's own organization — llvm.org/docs, fetched
2026-12-11 — keeps its test-suite instruments under named subtrees
rather than scattered at the root; and the rustc-perf precedent
ADR-0061a already registered: measurement instruments get ONE home).
The git-mv-preserves-history point is git's own documented rename
behavior (https://git-scm.com/docs/git-mv).

### Q3. Is there a gap between the claim and the implementation?

The claim "zero content change" is falsifiable in the commit itself:
`git diff --stat -M` on the move commit shows renames only for the
three trees, and the differential gates (rebound + golden byte-
compares) re-run green in the same commit. The claim "references
re-aimed" is falsifiable by the grep counter-evidence in Decision 5.

### Q4. What is the cost, and who can verify it?

Cost: one commit of path edits (CMakeLists 62 mentions, ci.yml 26,
scripts, two internal Makefiles, three doc links); the permanent
cost is that external deep links to the old paths (if any exist
outside this repo) break. Verified by: the full gate battery in the
move commit + CI green on the push.

### Q5. What are the counterexamples?

A path the migration missed would break a gate (the gates are the
trip wires — that is their job); a missed doc mention would leave
a stale path for a reader, caught by the grep counter-evidence; the differential
arms' bytes changing would break the golden byte-compare. All three
counterexamples have named detectors.

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged (the band; the three trees' contents). The ADDRESS of the
instrument state changes; its identity (git history) is preserved
by git mv.

### P2. Who owns control flow?

Unchanged (the app + CI orchestrator). The CI jobs' step bodies
re-aim paths; the control flow they drive is identical.

### P3. What is the unit of composition?

Unchanged (V6Entry). Directories compose nothing.

### P4. How is time modeled?

Unchanged. git mv makes the move itself one point in git-time; the
three strata's internal timelines (frozen at their own ADRs) are
untouched.

### P5. Who may change what?

The write surface for new research instruments becomes instruments/
(the ONE rule in its README); the product tree's boundary is now
enforced by convention + this ADR, not by nothing.

### P6. How does the system perceive itself?

Unchanged for the product; the REPOSITORY's self-perception is the
change — the root directory now encodes the product/instrument
distinction that the docs claimed all along.

### P7. Through what channel does a human perceive change?

The root `ls` itself (the owner's complaint was exactly this
channel), instruments/README.md, the changelog, this ADR, and the
REPOSITORY_MAP's updated table.

## Consequences

### Positive

- The root reads as a disciplined tree: five product/infra
  directories + ONE research wing + docs. The "a mess" reading
  dies at the structural level, not the rhetorical level.
- New instruments have a named home (the one rule); the root can
  never again accumulate stratum siblings one decision at a time.
- The gcov pollution (a real, measured defect) is purged and the
  ignore rules prevent the class.

### Negative

- One-time path churn: CMakeLists/ci.yml/scripts carry
  `instruments/` prefixes; external deep links (outside the repo)
  to old paths break. Registered as accepted.
- Two internal Makefiles are EDITED (relative paths), so the move
  commit is not 100% renames — the two files are named in the
  commit message and the differential gates cover them.

### Neutral

- The ADR-0061a refusal stands: measurements/ data stays IN the
  tree, just re-addressed. The out-of-tree question remains closed
  until a real scale problem exists (its own successor ADR).

## CAVEATS

| Claim | Status | Evidence |
| --- | --- | --- |
| Three strata sizes: 1.1MB/8.5MB/64KB | MEASURED | du -sh (2026-12-12) |
| gcov file tracked at root: `actor.gcda##actor.c.gcov`, 3.7KB, committed 07:51 | MEASURED | git ls-files + ls -la |
| .gitignore lacks *.gcov/*.gcda/*.gcno/build-cov | MEASURED | cat .gitignore |
| Reference surface: Makefile 1 block, CMakeLists 62, ci.yml 26, 4 scripts, 2 internal Makefiles, 3 docs live links | MEASURED | grep counts (2026-12-12) |
| v5↔slice sibling links survive the move unchanged (`../slice` stays valid under instruments/) | MEASURED | v5/Makefile's IFL_SRCS lines read at filing |
| e2_tearing_leg.c harness needs no source edit (root -Iinclude covers it) | MEASURED at filing, re-measured at execution | the make rule passes -I$(INC_DIR); executed check registered in the move commit |
| LLVM layout + rustc-perf one-home precedents | REGISTERED (primary sources) | https://llvm.org/docs, fetched 2026-12-11 (ADR-0061's N-series); ADR-0061a's References |
| git mv preserves history | REGISTERED (primary) | https://git-scm.com/docs/git-mv |

## Known issues

- 2026-12-12 (filing): none. The move is mechanical; its risk
  surface is the reference list, which is enumerated in Context 4
  and verified by the gates.

## Refutation Criteria

This decision is wrong if any of the following shows up:

1. Any file in slice/, v5/, or measurements/ shows a content diff
   in the move commit (the zero-diff constraint broken — `git diff
   -M` must show pure renames for the three trees, modulo the two
   named internal Makefiles and the link-path edits in three docs
   files, all enumerated).
2. The differential arms' gates (rebound, golden byte-compare) fail
   in the move commit — the instruments moved but broke.
3. A stale path reference survives (grep counter-evidence finds `slice/`,
   `v5/`, or `measurements/` used as a LIVE path where the new
   address is meant — excluding historical records in changelog/
   ADR prose that explicitly cite the old address as history).
4. The links or freshness doc gates fail on the three re-aimed
   markdown links.
5. The root, after the move, still has a non-product top-level
   directory that is not instruments/ (the boundary claim failed).

## Regression Clause

If this ADR is withdrawn: `git mv instruments/slice instruments/v5
instruments/measurements .` + revert the reference re-aiming commit
(one revert each direction); the README may go with it. No product
code is involved in either direction. The differential arms' bytes
were never touched, so the regression is path-only.

## Alternatives Considered

### Alternative 1: Leave the three at the root (do nothing)

- What: ADR-0061a's post-filing state, the status quo.
- Why rejected: the owner's review is the measurement — the root
  carries no product/instrument boundary, and the layout debt was
 registered by ADR-0061a's own filing ("did not do treeinsideput away in its place, thisis
 layoutlayoutabove's"). Doing nothing leaves a known, named debt.

### Alternative 2: Flatten into one instruments/ with renamed children (research-slice, research-v5, …)

- What: move AND rename the strata to carry "research" in their names.
- Why rejected: renaming breaks the differential contracts' citations
  (every ADR-0025..0028 reference names slice/ and v5/); the names
  slice/ and v5/ ARE their identities in the literature of this repo.
  One new parent directory carries the boundary; the children keep
  their cited names.

### Alternative 3: measurements/ out of the tree (the refused move again)

- What: re-litigate ADR-0061a's refusal.
- Why rejected: the refusal's reasons are measured and unmet (64KB,
  the live link, the F12 gate); re-addressing in-tree is the homing
  that refusal left undone, and it needs no re-litigation.

## References

- ADR-0061a (the refusal that left this debt registered; its
  Context 2 is this ADR's opening)
- ADR-0063 (the functional-naming successor: this ADR's geography
  stands, its children get lineage+role names —
  instruments/intentflow/{baseline,derivation,observations}/)
- ADR-0060 (strata kept, payloads named — the same convergence,
  stopped at tracking rather than layout)
- ADR-0025 / ADR-0026 / ADR-0028 (the three strata's own governing
  decisions)
- https://git-scm.com/docs/git-mv (history-preserving move)
- https://llvm.org/docs (fetched 2026-12-11; the instrument-subtree
  layout precedent registered in ADR-0061's N-series)

## HISTORY

- 2026-12-12 — Filed as Proposed. The physical homing ADR-0061's
  Phase 3 left open: three research strata under ONE instruments/
  parent (git mv, bytes untouched, differential gates re-verified
  in the same commit), instruments/README.md as the one-rule map,
  the full reference surface re-aimed, and the root's gcov pollution
  purged in a separate first commit. The ADR-0061a out-of-tree
  refusal stands; this is its in-tree complement.
