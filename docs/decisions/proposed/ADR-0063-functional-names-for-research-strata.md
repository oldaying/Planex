<!--
freshness: { owner: "oldaying", reviewed: "2026-12-12" }
-->

# ADR-0063: The strata get functional names — instruments/intentflow/{baseline,derivation,observations}/ — because the differential's LINEAGE, not its generation number, is what a reader must see at the path level; the generation vocabulary (v5) retires from the directory tree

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

- When naming a directory under `instruments/`: the name states the
  instrument's FUNCTION in the research line (its role in the
  differential), never its generation ordinal or its working label.
- When a future derivation lands: it joins the SAME lineage directory
  as a new arm (or its own lineage directory with functional child
  names); a `v6/`, `v7/` top-level or `instruments/v6/` directory is
  NOT how a generation lands anymore — the generation vocabulary
  lives in ADR numbering and git history, not in paths.

## When NOT to use this decision

- As license to rename the FROZEN CONTRACTS' internal vocabulary: the
  `ifl_` / `if5_` C namespaces, the ADR texts, the frozen numbers,
  and the differential gates' byte-compare contracts stay exactly as
  their ADRs froze them. This ADR renames DIRECTORIES (addresses),
  not identities.
- As precedent for renaming `src/` or `include/`: the product tree
  follows the shipping-layout ADRs; only the research wing's internal
  geography is in scope.

## Status

Proposed — 2026-12-12. This ADR answers the owner's second review of
the ADR-0062 landing: the move homed the three strata under ONE
parent, but the CHILD names still carry the research line's WORKING
vocabulary — `slice` is a methodology shorthand ("a vertical slice"),
`v5` is a generation ordinal ("the fifth derivation"), `measurements`
is generic. A reader meeting `instruments/v5/` learns nothing about
what the directory IS; the name answers "when was this made", not
"what does this do". The owner's review named the gap precisely:
"v5 from the name you cannot tell at all what it is for".

## Context

1. **What the three strata actually ARE (measured from their
   governing ADRs)**: ADR-0025 defines `slice/` as "the intent-flow
   vertical slice — Program I's falsification instrument" — the
   FROZEN BASELINE ARM of the differential (its four `ifl_*` files
   are the reference the later derivations must match). ADR-0026
   defines `v5/` as "the v5 derivation — the full rewrite begins as
   a parallel tree, gated" — the DERIVATION ARM (fourteen `if5_*`
   core modules, the cut algebra, the semantic tree, and ADR-0028's
   R3 presentation client with committed goldens). ADR-0028 F12 and
   the RUNBOOK define `measurements/` as the recorded commissioning
   data (the E-series legs' CSVs and RESULTs — append-only
   observations). So the trio's real structure is ONE research
   lineage — the intent-flow line — with its three functional
   roles: the frozen baseline, the promoted derivation, and the
   recorded observations.

2. **The generation vocabulary is already retired at the ROOT
   level** — the repository did this to ITSELF twice: `v4/` was
   deleted from the tree by ADR-0057 (files in git history at
   e993588), `v6/` was dissolved into `src/` by ADR-0056 (the tape
   kernel IS the shipping kernel; the stratum directory no longer
   exists), and `conv/` retired by ADR-0058 (git history 2ccdc65).
   Every `vN` that ever reached the root either shipped or retired;
   NONE survives as a top-level name today. Keeping `v5` as the
   surviving child name imports a vocabulary the repository's own
   history has already judged obsolete.

3. **The industry precedent is one-directional on this question**:
   LLVM keeps its performance/regression test corpus in a SEPARATE
   repository (llvm/llvm-test-suite on GitHub; the Testing
   Infrastructure Guide states the tests live in two separate
   repositories — unit/regression tests in the monorepo, the
   performance corpus outside it) precisely so the monorepo's
   directory names stay reserved for shipping code. CPython deleted
   its `Demo/` and retired stale `Tools/` scripts by explicit
   cleanup issues (python/cpython#97681; discuss.python.org/t/19571)
   rather than let generational scratch names linger in the tree.
   git's own rename semantics (https://git-scm.com/docs/git-mv, and
   the Stack Overflow canonical on directory renames,
   stackoverflow.com/q/11183788) preserve history through the move,
   so the cost of a LATE rename is low and bounded — the cost of a
   NAMELESS directory is paid by every future reader forever.

4. **The reference surface is enumerated and small** (measured
   2026-12-12): CMakeLists.txt 47 path mentions; ci.yml 12;
   REPOSITORY_MAP.md 10; testing.md 7; the RUNBOOK 3; the rebound
   gate script 2; three docs live links (changelog, ADR-0035,
   ADR-0051) plus ADR-0062's own text; the two internal Makefiles'
   sibling links (`../slice` survives as `../baseline` — the two
   arms remain siblings under the new lineage parent). No `tests/
   MANIFEST` reference (measured: zero). Total: a one-commit
   re-aiming, the same class ADR-0062 already executed once.

5. **ADR-0062's own "do not rename" argument is now REFUTED by its
   own aftermath**: ADR-0062 Alternative 2 rejected renaming with
   "renaming breaks the differential contracts' citations (every
   ADR-0025..0028 reference names slice/ and v5/)". One day later,
   the measured count of LIVE citations is the list in Context 4 —
   every one of them is a build/CI/doc path that a rename commit
   re-aims mechanically, and the ADR CORPUS itself (0025/0026/0028,
   the 60-odd ADR texts that say "the slice/" in prose) is HISTORY,
   which is exactly what the repository's own tradition treats as
   immutable records with explicit supersession notes. The
   citations did not break when slice/ became instruments/slice/
   yesterday; they will not break under instruments/intentflow/.
   The real cost ADR-0062 was avoiding was CHANGE ITSELF, not a
   measured breakage class — and the owner's review is the
   falsification of that caution.

6. **Two latent defects found while measuring (fixed in the same
   commit)**: root README.md line 70 still cites `slice/`+`v5/`
   (pre-ADR-0062 paths — the 0062 re-aiming missed the root README
   itself), and REPOSITORY_MAP's `v4/` row presents v4 as in-tree
   ("the only true dead layer") while the root README states it was
   deleted from the tree by ADR-0057 (files at e993588) — the two
   files contradict each other on a stratum's physical status. A
   repo arguing for layout rigor must not carry a self-contradictory
   map; both are corrected in this ADR's landing commit.

## Decision

1. **The lineage directory lands**: `instruments/intentflow/` —
   named for the research line it IS (the intent-flow paradigm
   ADR-0025 founded). Its three children carry FUNCTIONAL role
   names:
   - `instruments/intentflow/baseline/` (was `slice/` — the frozen
     ifl_ reference arm, ADR-0025)
   - `instruments/intentflow/derivation/` (was `v5/` — the promoted
     if5_ derivation arm + the R3 client, ADR-0026..0028)
   - `instruments/intentflow/observations/` (was `measurements/` —
     the E-series recorded data, ADR-0028 F12)
   All moves are `git mv` — history and bytes preserved; the ONLY
   content edits inside the trees are the two internal Makefiles'
   parent-crossing relative paths (same class as ADR-0062's two
   Makefile edits) and the sibling link `../slice` -> `../baseline`.

2. **The mapping is REGISTERED, not implied** — the commit carries a
   three-line correspondence table (old -> new, with the governing
   ADR for each), landing in `instruments/README.md` (which becomes
   the research wing's map) and in this ADR's References. Anyone
   meeting an old path in git history or ADR prose resolves it via
   one table, not via archaeology.

3. **The naming LAW for instruments/ (the rule that survives
   generations)**: directories under `instruments/` are named by
   LINEAGE and ROLE (`<lineage>/<role>`), because lineage tells a
   reader WHAT the code is and role tells them what it DOES in the
   differential; generation ordinals (`v4`, `v5`, `v6`) never
   appear in paths — they are ADR-level vocabulary (an ADR NUMBER
   already records the generation). This law is what makes the
   layout survive the NEXT generation change without another
   rename ADR: when a future derivation lands, it is a new ROLE
   directory under its lineage (or a new lineage), never `v7/`.

4. **The ADR corpus is untouched, with ONE exception class**:
   historical ADR prose (0025/0026/0028 and the 60 that cite them)
   stays byte-identical — history is history; each governing ADR
   gets nothing. The LIVE surfaces re-aim: build (Makefile/
   CMakeLists), CI (ci.yml), gates (the four scripts), docs' live
   links (changelog, 0035, 0051, 0062's own path references),
   testing.md/REPOSITORY_MAP/RUNBOOK text, and the two root-level
   latent defects from Context 6 are fixed in the same commit.

5. **The zero-diff and gate discipline is ADR-0062's, plus one
   lesson**: the move commit re-runs the differential arms' gates
   (rebound PASS, golden byte-identical), the full root battery,
   the 12 doc gates, the mutation baseline — AND, new this time, a
   pre-commit repo-wide pollution grep (`instruments/intentflow`
   must appear; `instruments/slice`, `instruments/v5`,
   `instruments/measurements`, and any doubled
   `instruments/instruments` must be ZERO across every tracked
   file) — the check whose absence let ADR-0062's replay pollution
   reach the remote CI before detection. The local cmake blind
   spot is covered by the CMake source-table grep in the same
   pre-commit pass.

## Essence Check

### Q1. Which essence axis does this decision affect?

None for the kernel or API — same class as ADR-0062: a directory
rename with reference re-aiming, verified by the differential
gates' byte-compares. The essence-relevant claim is again
structural: the repository's research wing becomes SELF-DESCRIBING
at the path level (a reader decodes `baseline/derivation/
observations` without opening a single ADR).

### Q2. Does it compress or increase human cognitive bandwidth?

Compresses, permanently: `instruments/intentflow/derivation/` tells
the reader WHAT (the intent-flow line) and WHAT-FOR (the promoted
derivation arm) in one glance — the information the old name `v5`
carried only after reading ADR-0026. The cost is paid once, in the
re-aiming commit (measured: Context 4's list). The bandwidth
argument is the ADR's core: a name that must be LOOKED UP is a
per-reader tax; a name that SAYS what it is is a payment once at
naming time (the tradition cites the Software Engineering at Google
documentation chapter's own principle — names are the first
documentation).

### Q3. Is there a gap between the claim and the implementation?

The claim "functional names" is falsifiable at the path itself;
the claim "zero content change" is falsifiable by `git diff -M` on
the move commit (pure renames for the three trees, modulo the two
internal Makefiles and the enumerated live-link path edits); the
claim "no stale reference" is falsifiable by the pre-commit
pollution grep (Decision 5).

### Q4. What is the cost, and who can verify it?

One commit of path edits on the enumerated surface (Context 4);
the README/links/tables re-aimed; the two latent defects fixed.
Anyone verifies with `ls instruments/intentflow/` and the grep.

### Q5. What are the counterexamples?

A path the rename missed breaks a gate or the pollution grep; the
differential arms' bytes changing breaks the golden byte-compare;
a reader STILL unable to say what `derivation/` is would falsify
the cognitive claim — the README's one-line role definitions are
the detector's standing answer.

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged (the band). The instruments' addresses change; their
identity (bytes, history, frozen contracts) is preserved by git mv.

### P2. Who owns control flow?

Unchanged (app + CI orchestrator); the CI steps' path strings
re-aim, the flow they drive is identical.

### P3. What is the unit of composition?

Unchanged (V6Entry). Directory names compose nothing.

### P4. How is time modeled?

The repository's OWN time model is what this ADR aligns paths
with: generations are ADR-level events (numbered, superseded,
dispositioned), not directory-level facts. The path tree stops
carrying the time vocabulary the ADR corpus already carries.

### P5. Who may change what?

Unchanged write surfaces; the naming law (Decision 3) governs
where a NEW instrument lands — under `instruments/<lineage>/<role>/`.

### P6. How does the system perceive itself?

The research wing's self-perception becomes functional: the path
itself answers "which line, which role" — the two questions a
reader asks first, which the old names answered only by citation.

### P7. Through what channel does a human perceive change?

The directory tree itself (`ls instruments/intentflow/`), the
README map with the correspondence table, this ADR, the changelog
entry, and the REPOSITORY_MAP's updated table.

## Consequences

### Positive

- `instruments/intentflow/{baseline,derivation,observations}/`
  is self-describing: lineage + role decode without a lookup.
  The owner's exact complaint ("v5 cannot tell what it is for") dies at the
  path level.
- The naming law survives the next generation by construction: no
  future `v7/` debate — generations never enter paths again.
- The two latent defects (README's stale paths; the MAP/README v4
  contradiction) are fixed in the same landing.

### Negative

- One-time path churn on the enumerated surface; external deep
  links to `instruments/slice`-era paths break (accepted — the
  mapping table is the standing resolver).
- The words baseline/derivation/observations are now a COMMITTED
  vocabulary — a future stratum that is not one of these roles
  must coin a role name deliberately (which is the point).

### Neutral

- ADR-0062's geography stands; this ADR only names the children.
  The out-of-tree question for observations/ remains closed
  (ADR-0061a) — its reasons are unmet (64KB, live links, the F12
  gate's read).

## CAVEATS

| Claim | Status | Evidence |
| --- | --- | --- |
| Strata semantics: baseline arm (ADR-0025), derivation arm (ADR-0026..28), E-series observations (ADR-0028 F12) | MEASURED | the three governing ADRs' own headers, read 2026-12-12 |
| v4 deleted by ADR-0057 (e993588), v6 dissolved by ADR-0056, conv retired by ADR-0058 (2ccdc65) | MEASURED | root README line 70; REPOSITORY_MAP strata table |
| README:70 stale paths + MAP v4 contradiction | MEASURED | read 2026-12-12, both files |
| Reference surface: CMake 47, ci.yml 12, MAP 10, testing.md 7, RUNBOOK 3, rebound script 2, 4 live-link docs, 2 internal Makefiles | MEASURED | grep over git ls-files, 2026-12-12 |
| tests/MANIFEST carries zero strata references | MEASURED | grep count 0 |
| LLVM two-repository test split; llvm-test-suite repo | REGISTERED (primary sources) | github.com/llvm/llvm-test-suite; llvm.org Testing Infrastructure Guide via search 2026-12-12 |
| CPython Demo/Tools cleanup by issue | REGISTERED (primary) | github.com/python/cpython/issues/97681; discuss.python.org/t/19571 |
| git rename semantics | REGISTERED (primary) | https://git-scm.com/docs/git-mv; https://stackoverflow.com/questions/11183788 |

## Known issues

- 2026-12-12 (filing): none. The mechanical risk is the replay
  class ADR-0062 met; Decision 5's pre-commit pollution grep is the
  added detector.

## Refutation Criteria

This decision is wrong if any of the following shows up:

1. Any file in the three trees shows a content diff beyond the two
   internal Makefiles' parent-crossing paths and the enumerated
   live-link path edits (zero-diff constraint broken).
2. The differential gates (rebound, golden byte-compare) fail in
   the move commit.
3. The pre-commit pollution grep finds any residual
   `instruments/slice`, `instruments/v5`, `instruments/measurements`,
   or doubled `instruments/instruments` across tracked files (the
   aaa6a45 class recurring).
4. The links/freshness/orphan doc gates fail after the re-aiming.
5. A reader panel cannot say what `derivation/` holds from the path
   + README alone (the cognitive claim falsified).

## Regression Clause

Revert is path-only: `git mv` the three children back under
`instruments/` with their ADR-0062 names, re-aim the enumerated
surface, revert the README/links/table edits. No product code in
either direction; the differential arms' bytes were never touched.

## Alternatives Considered

### Alternative 1: Keep the ADR-0062 names (status quo)

- What: `instruments/{slice,v5,measurements}/`.
- Why rejected: the owner's review is the measurement — the names
  carry the working vocabulary, not the function; "v5" is opaque
  to any reader who has not read ADR-0026. The rename cost is one
  bounded commit on an enumerated surface; the opacity cost is
  permanent.

### Alternative 2: Flat role names under instruments/ (baseline/, derivation/, observations/ without the lineage parent)

- What: one level of renaming only.
- Why rejected: the roles alone lose the lineage — `baseline/`
  of WHAT? The intent-flow line is the trio's common subject; the
  lineage parent carries it once, and the role children stay short.
  Flat names would also collide when a second research line starts
  (its own baseline would want the same word).

### Alternative 3: ADR-0062's Alternative 2 (research- prefixed renames, re-litigated)

- What: `research-slice/` etc. — prefix by domain, keep the
  working label.
- Why rejected: prefixes say WHERE-FROM (already said by the
  instruments/ parent), not WHAT-IT-DOES; the working labels
  survive inside the name, which is the original complaint.

## References

- ADR-0062 (the parent this names: its geography stands, its
  Alternative 2's cost argument is answered in Context 5)
- ADR-0025 / ADR-0026 / ADR-0028 (the three strata's governing
  decisions — the semantic source for the role names)
- ADR-0056 / ADR-0057 / ADR-0058 (the three generation-directory
  dissolutions that retired the vN vocabulary at the root)
- ADR-0061a (the out-of-tree refusal that still governs
  observations/)
- https://github.com/llvm/llvm-test-suite (the separate-corpus
  precedent)
- https://github.com/python/cpython/issues/97681 (the named-cleanup
  precedent)
- https://git-scm.com/docs/git-mv (rename semantics)
- https://stackoverflow.com/questions/11183788 (the canonical
  directory-rename cost answer)

## HISTORY

- 2026-12-12 — Filed as Proposed. The functional-naming ADR:
  instruments/intentflow/{baseline,derivation,observations}/
  (git mv, bytes untouched, differential gates re-verified
  in-commit), the naming law (lineage+role; generation ordinals
  never enter paths — they are ADR vocabulary), the registered
  old->new mapping table, and the two latent root-level defects
  (README stale paths; MAP/README v4 contradiction) fixed in the
  same landing. Answers the owner's second review of ADR-0062's
  landing: the move homed the strata; this ADR names them.
