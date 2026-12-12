<!--
freshness: { owner: "oldaying", reviewed: "2026-12-11" }
-->

# ADR-0058: The conv/ research line retires from the tree WHOLE — the harvest is complete (tape kernel IS the shipping kernel since ADR-0056), the industry norm (LLVM Incubator / SQLite tree-outside / TF experimental namespaces / kernel staging progress rule) says research-line history does not live in the main tree, and the owner's own instinct asked for it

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

- When someone asks why the repo once held "a big pile of Python"
  after the kernel was already refactored: this ADR is the answer —
  it was the tape paradigm's research line, and this ADR retired it.
- When proposing to add a new research line (Python prototypes, run
  logs, derivation documents) into the MAIN tree: read this ADR's
  Context first — the repo's standing shape after this decision is
  "harvest the result through an ADR, keep the lineage in git
  history, keep the main tree to live purposes".
- Before deleting anything else: the three-question rule (ADR-0057)
  still governs; slice/ and v5/ remain frozen differential baselines
  under live CI payload and are NOT touched by this ADR.

## When NOT to use this decision

- As license to touch `slice/` or `v5/`: their eight suites,
  rebound gate, and golden check run in CI on every push; the
  v5-vs-slice differential is ADR-0026 Decision 4's master gate.
  Nothing here weakens that.
- As precedent for deleting `measurements/`: append-only raw data,
  consumed by the E-series runbook gate — a different class.

## Status

Proposed — 2026-12-11. The whole `conv/` research line (117 files:
the ADR-0035 conversation-kernel spike plus the tape line it grew
into — Python prototype legs, run logs, derivation documents, the
frozen C evidence leg) is deleted from the working tree. The line
is RETIRED COMPLETE, not partially: its harvest was already total —
the tape kernel IS the shipping kernel (`src/tape_kernel.c`,
promoted from this line's own `conv/tape/c` leg by ADR-0052 and
migrated by ADR-0056), the seven-abstraction role mapping and the
protocol states are recorded in ADR-0048's disposition, the 35 laws
and 0-torn verdicts were harvested into the shipping battery's own
record, and the derivation documents' conclusions already shipped.
What remained in the tree was lineage: prototypes already re-derived
in C, logs of runs already recorded, documents whose conclusions
already shipped. The deletion-before-green discipline (the 0057
rule) was applied: the spike's two suites ran 9/9 green and the C
evidence leg's laws ran green on the deletion day, recorded here;
reproduction is `git checkout 2ccdc65 -- conv/`.

## Context

The repository owner asked the direct question after seeing the
tree post-refactor: 'onelargepythonwhat is going on, notisalreadywas it not already refactored.
web-search whether top-tier projects would put a research line's family history into this repositoryinsidecontents, I find it
strangestrange.' Two questions in one, and both deserve the honest answer:

**Question 1 — was the Python still load-bearing?** No. The Python
files under `conv/tape/` were the paradigm's derivation legs
(`tape_kernel.py` as the executable specification, plus battery /
bench / render / anim / ST legs) — every one of them already had a
C re-derivation: `conv/tape/c/` (35 laws) -> v6 stratum (108 laws,
ADR-0052) -> `src/tape_kernel.c` (the shipping kernel, ADR-0056).
The spike proper (`conv/src/cnv_*.c`) had answered its paradigm
question and its answer was harvested (ADR-0048). Zero shipping
source includes, links, or depends on anything under `conv/` — the
root build never referenced it; only CI's make-family jobs ran its
suites by `make -C` (the last green: this filing day).

**Question 2 — do top-tier projects keep research-line history in
the main tree?** Verified against the sources (opened, not
assumed), the norm is NO, and it is explicit at every one of the
four:

- **LLVM**: the Developer Policy puts in-progress projects in the
  LLVM Incubator — a separate repository ("A new repository in the
  LLVM Github Organization — but not the LLVM monorepo"), whose
  READMEs must state they are not part of any official release
  (https://llvm.org/docs/DeveloperPolicy.html). Chris Lattner states
  the principle in his own words: "LLVM does not take early 'in
  progress' projects into the monorepo for a wide variety of
  reasons" (https://discourse.llvm.org/t/rfc-proposal-for-a-high-
  level-ml-dialect-in-mlir/64249/113). torch-mlir and CIRCT live in
  the llvm organization's separate repositories precisely under
  this policy; clangir graduated from incubator into the monorepo
  only in 2024.
- **SQLite**: the famous test mass is deliberately split — the
  strongest assets (TH3, 100% MC/DC) are proprietary and
  tree-outside; the public tree carries the library plus a fraction
  of the tests, "additional tests and most documentation are
  managed separately" (https://www.sqlite.org/testing.html,
  https://github.com/sqlite/sqlite).
- **TensorFlow**: even experiments KEPT in the tree are
  quarantined in `experimental` namespaces with explicit no-
  stability language ("outside of experimental we have to live with
  it" — https://discuss.ai.google.dev/t/whats-the-deal-with-tf-
  experimental/30877).
- **Linux kernel**: the tree's own "not ready" area has a
  forced-graduation rule — "code in staging which is not seeing
  regular progress will eventually be removed"
  (https://www.kernel.org/doc/html/v4.19/process/2.Process.html);
  the tools/ tree carries runtime/build tooling, not research
  history.

Four independent top-tier projects, one direction. The repo owner's
instinct ('I find it strange') was correct, and this ADR is the repo
aligning with the norm the owner named.

## Decision

1. **Delete the conv/ research line from the working tree, whole.**
   117 files. The line's question set is closed and harvested; its
   evidence lives in the ADR corpus (0035, 0043-0047, 0048, 0051,
   0052, 0056) and in git history.
2. **Keep the lineage record in the artifacts that earned it.** The
   promotion citations inside `src/tape_kernel.c`, `tests/tape_tests.c`,
   `tests/test_tape_bench.c`, `include/planex/tape_kernel.h` (all
   citing `conv/tape/c @ 058c77b` as their parent) stay verbatim —
   they cite git history, which is exactly what those files now are.
3. **The standing shape rule for future research lines** (this ADR
   registers it as convention): a research line may enter the MAIN
   tree only as instrument-grade code with an ADR and a harvest
   path; when its harvest completes, the line retires from the tree
   in a single ADR (this memo's own shape), with links re-anchored
   to git history and the verdicts recorded in the corpus. Python
   prototype legs, run logs, and derivation documents are lineage,
   not live tree content, once their conclusions ship.
4. **The falsification record:** the line's final state was green
   (spike 9/9, C evidence leg green, this filing day) — a passing
   instrument was deleted, not a broken one, per the 0057
   discipline.
5. **19 live relative links across 5 documents** (changelog 19,
   theory-load-registry 3, ADR-0048 3, ADR-0049 6, ADR-0051 2) are
   re-anchored to git history at SHA 2ccdc65 with explicit
   "retired at" markers — the 0056 convention. ADR-0035's prose
   stands as the record; ADR-0057's Known-issues IOU about
   `conv/tape/c` is RESOLVED by this memo.

## Essence Check

### Q1. Which essence axis does this decision affect?

None of the seven — the shipping kernel (band, surface, battery)
is untouched; nothing under conv/ was ever linked into it. The
affected surface is the repo's own shape: the main tree now holds
live purposes only.

### Q2. Does it compress or increase human cognitive bandwidth?

Compresses, and this is the decisive point: a reader of the tree
post-refactor asked "why is there a pile of Python in a C kernel
repo that already shipped its refactor?" — that question COST
bandwidth and this deletion is its answer. The tree after this ADR
answers "what is this repo?" with five live words (ship, gate,
baseline, data, docs) instead of six-with-a-footnote.

Tradition: the four-cite set in Context (LLVM Incubator policy,
Lattner's own statement, SQLite's tree-outside split, the kernel's
staging progress rule) is this decision's tradition citation — the
industry's own bandwidth answer to the same question.

### Q3. Is there a gap between the claim and the implementation?

No — the claim is "the research line is gone whole, the harvest
already shipped, the lineage is in git history," and the tree is
verifiable against it in one `ls` plus one `git log --follow`.

### Q4. What is the cost, and who can verify it?

Cost: the Python legs and their logs leave the working set —
anyone wanting to re-run the Python derivation checks out 2ccdc65.
Verified by: the links gate (118/118), the build-sync gate PASS,
the battery/bench still green (the kernel never depended on conv/).

### Q5. What are the counterexamples?

A future paradigm question that needs a NEW conversation-kernel
instrument (the 0035 shape) — the convention in Decision 3 covers
its entry and exit; a hidden dependency on conv/ (none exists —
grep of root build, workflows, src, tests shows zero includes);
the Python legs being cited as the ONLY record of some number not
harvested (the corpus's CAVEATS rows are the counter-record).

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged — the band is the shipping state home since ADR-0056;
conv/ held research state nobody read at runtime.

### P2. Who owns control flow?

Unchanged — the app owns the loop; the conversation kernel's turn
cycle was research instrumentation, never wired to any app.

### P3. What is the unit of composition?

Unchanged — the px_* API family; the cnv_ namespace leaves the
tree with its owner, its findings recorded in ADR-0048.

### P4. How is time modeled?

Unchanged — the estimate's wall clock over the band's seq clock.

### P5. Who may change what?

The standing rule gains this ADR's convention: research lines
enter with an ADR and a harvest path, leave whole with a
retirement ADR; lineage lives in git history, not the main tree.

### P6. How does the system perceive itself?

Unchanged — the same gates (links, build-sync, essence admission,
quarantine); the tree-shape question this ADR answers was asked by
the repo's own owner, through the P7 channel, and answered in the
same channel.

### P7. Through what channel does a human perceive change?

The tree (conv/ absent), the map's struck rows, this ADR, and the
industry-cited Context — the owner's question arrived through the
tree's shape and is answered through the tree's shape.

## Consequences

### Positive

- The main tree is live-purposes only: shipping, gates, frozen
  baselines, append-only data, docs. The "pile of Python" question
  is structurally answered — it cannot recur for this line.
- The repo aligns with the verified industry norm (four cites),
  which the owner explicitly invoked.
- The tree shrinks by 117 files and ~6MB of lineage that the
  corpus already recorded.

### Negative

- The Python derivation legs' executability leaves the working
  set: re-running the Python specification requires a checkout of
  2ccdc65 (the ADR's Regression Clause names the command).
- The tape line's run logs (TAPE_*.txt) are no longer browsable in
  the tree — their verdicts are recorded in the ADR corpus (the
  battery and bench carry the same numbers forward).

### Neutral

- slice/ and v5/ keep their exact status: frozen differential
  baselines under live CI payload, untouched by this ADR.
- `measurements/` keeps its append-only status; e-series data and
  the E2 legs' CSVs are shipping evidence, not research-line
  lineage.

## CAVEATS

| Claim | Status | Evidence |
| --- | --- | --- |
| conv/ final state green at deletion | MEASURED | spike suites 9/9 pass, C evidence leg laws green, run by hand on the deletion day before `git rm` |
| Zero shipping dependency on conv/ | MEASURED | grep of Makefile, CMakeLists, workflows, src/, include/, tests/ — no include or link path; CI's make-family ran its suites by `make -C` only |
| 19 links re-anchored across 5 docs | MEASURED | reanchor script output (changelog 19, theory-load-registry 3, ADR-0048 3, ADR-0049 6, ADR-0051 2); links gate 118/118 |
| Industry norm cites are real and opened | MEASURED | the four URLs in Context (llvm.org DeveloperPolicy, discourse.llvm.org Lattner, sqlite.org/testing.html, kernel.org process docs) |
| Post-deletion gates | MEASURED | links 118/118 resolve; build-sync PASS; essence admission PASS with this ADR included |

## Known issues

- 2026-12-11 (filing): the CodeQL workflow's conclusion=failure is
  a repository-settings gap (code scanning toggle off; the SARIF
  upload is rejected with "Code scanning is not enabled"), NOT a
  code defect — the analysis itself completes every run. Registered
  in the workflow header; the fix is one Settings-page action by
  the repo owner (ADR-0057's filing day already registered it).
  The blocking tiers (ci.yml, static-analysis.yml) are green and
  carry the gate load.

## Refutation Criteria

This decision is wrong if any of the following shows up:

1. **A gate or build fails** on a missing conv/ path (a hidden
   dependency the greps missed). Observable: CI red with conv/ in
   the error.
2. **An unharvested number is needed** whose only record was the
   Python legs (observable: an ADR or battery claim that cannot be
   re-derived from the corpus + git history).
3. **A future research line cannot enter the tree** because this
   ADR is read as "no research here" — Decision 3's convention is
   the boundary: enter WITH an ADR and harvest path, exit whole.

## Regression Clause

If this ADR is withdrawn: restore with
`git checkout 2ccdc65 -- conv/` and re-anchor the 19 links back to
tree-relative form. What may NOT return is the ambiguity it
answered: the main tree's five live purposes. Deleting slice/,
v5/, or measurements/ by citing this ADR is a misreading — the
three-question rule (ADR-0057) and this ADR's "When NOT to use"
are the boundary.

## Alternatives Considered

### Alternative 1: Keep conv/ as the "family museum"

- What: keep the line as curated history — the repo's own record
  of its paradigm's derivation.
- Why rejected: the corpus IS the museum (50 ADRs, the research
  notes under docs/research/, the CAVEATS rows); the files under
  conv/ duplicated what the corpus already records, in executable
  form nothing executes anymore. Four industry cites say main
 trees do not carry this weight; the owner called it 'strangestrange'
  unprompted.

### Alternative 2: Split conv/ into a separate research repository

- What: move the line to e.g. `oldaying/Planex-research`, delete
  from main — the LLVM Incubator shape exactly.
- Why rejected: this repo has no organization umbrella and the
  line is CLOSED (its harvest shipped); a new repository to host
  an already-finished line is a permanent archive pretending to
  be an incubator. Git history in THIS repo is the archive, and
  2ccdc65 is its address.

### Alternative 3: Delete only the Python legs, keep the C leg

- What: retire `conv/tape/*.py` but keep `conv/tape/c/` as the
  frozen evidence leg ADR-0052 cites.
- Why rejected: the C leg's verdicts were already harvested into
  the shipping battery's own record (35 -> 108 laws at promotion,
  and the kernel now ships with its own battery); keeping the leg
  keeps a second copy of a shipped answer. ADR-0057's Known issues
  deferred this; this ADR resolves it whole.

## References

- ADR-0035 (the line's registration; gains the retirement note)
- ADR-0048 (the role mapping — the spike's harvested answer)
- ADR-0052 / ADR-0056 (the tape lineage's promotion path; the
  harvest is complete and shipping)
- ADR-0057 (the retirement discipline this ADR applies, and the
  Known-issues IOU this ADR resolves)
- LLVM Developer Policy — Incubator (https://llvm.org/docs/DeveloperPolicy.html)
- Lattner on in-progress projects and the monorepo (https://discourse.llvm.org/t/rfc-proposal-for-a-high-level-ml-dialect-in-mlir/64249/113)
- SQLite testing split (https://www.sqlite.org/testing.html)
- TensorFlow experimental namespaces (https://discuss.ai.google.dev/t/whats-the-deal-with-tf-experimental/30877)
- Linux kernel staging progress rule (https://www.kernel.org/doc/html/v4.19/process/2.Process.html)

## HISTORY

- 2026-12-11 — Filed as Proposed. The whole conv/ research line
  (117 files) retires from the tree: harvest complete (tape kernel
  = shipping kernel, ADR-0056; role mapping, ADR-0048), industry
  norm verified with four opened sources answering the owner's own
  question, final state green at deletion (9/9 + C leg), 19 links
  re-anchored to git history at 2ccdc65, ADR-0057's conv/tape IOU
  resolved. The main tree now holds live purposes only.
