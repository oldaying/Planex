# ADR-0093: The deprecation-cycle system — compile-time windows, named boundaries, and the retirement check

## Status

Proposed (v0.10.9)

## Context

The 2026-12-20 repository audit's phase 3 ordered "deprecation
institutionalized" — from verbal convention to written system. The
audit's evidence base: wolfSSL's CyaSSL→wolfSSL compatibility layer
(announced 2015, removed at 5.6.4 in 2023 — an explicit ~8-year
horizon) and SQLite's three API classes (Stable / Experimental /
Deprecated) with the 2050 support promise. Planex had the registry
prototype (`docs/reference/deprecation-registry.md`, five rows, two
`deprecated`-status) but the audit's gap list was accurate:

1. **No compile-time face** — the two deprecated APIs were marked
   only by header comments; a consumer's build log said nothing.
2. **No API classes** — "Stable by default" was implicit, not
   normative; Experimental did not exist as a concept.
3. **No named boundaries** — `px_closure_bind_graph`'s row said
   "removal candidate v1.0" (a candidate, not a commitment);
   `px_closure_get_status`'s said the removal "lands with the v4
   ABI break, it has not happened" (a design hope, not a window).
4. **The planned hook never landed** — the registry document's
   maintenance protocol said "CI hook (planned)" since its first
   draft; nothing enforced that retirements register.

A same-session find sharpened item 4's urgency: `make check-essence`
had lost its Makefile rule in a rewrite (the target was `.PHONY`
with no recipe — docs.yml's essence-admission job ran "Nothing to
be done", rc 0, gate silently skipped). A promised check that is
not wired is worse than no check: it produces green checkmarks for
unguarded contracts. That rule was restored verbatim from 32d520f
in this same round; this ADR lands the deprecation hook while the
lesson is fresh.

## Decision

Four mechanisms, one system:

1. **`PX_DEPRECATED(msg)` on the declaration** (planex.h) — the
   compile-time face of every `deprecated`-status registry row.
   Both current rows are marked: `px_closure_bind_graph` (since
   v0.7) and `px_closure_get_status` (v4 design). Every
   out-of-tree call site now speaks in the consumer's build log;
   the window is no longer a document you must know to read.

2. **`PX_ALLOW_DEPRECATED`** — the in-tree escape valve. Files
   that deliberately exercise a window (tests of the deprecated
   path itself, the antipattern corpus, migration examples)
   declare the intent ONCE before including planex.h; the file's
   `_Pragma("GCC diagnostic ignored \"-Wdeprecated-declarations\"")`
   follows. Five files carry the declaration this round. The
   strict-warnings job stays `-Werror` — in-tree silence is a
   declared choice, not an accident.

3. **Three API classes** (registry document, the SQLite shape,
   normative now): **Stable** (default; breaking changes only at
   a major boundary, with ADR + registry row), **Experimental**
   (`@experimental` in the header comment; may change shape or
   retire without a window, but retirement still registers), and
   **Deprecated** (registry row + compile-time marking + named
   boundary).

4. **`scripts/check_deprecation_registry.sh`** (the promised hook,
   wired as `make check-deprecation` and docs.yml's 14th gate,
   `fetch-depth: 2`): three invariants —
   - *retirements are registered*: any public symbol removed from
     planex.h between HEAD~1 and HEAD must have a registry row;
   - *the two faces agree*: every `deprecated` row's API carries
     `PX_DEPRECATED` in planex.h;
   - *boundaries are named*: every `deprecated` row's when-column
     contains a version token (v1.0, v4, …). Open-ended "future
     version" is rejected — the wolfSSL discipline.
   `--selftest` proves invariant 1 fires on a synthetic
   unregistered retirement (the falsifiability shape the essence
   and freshness gates established).

### Boundaries registered (this ADR's own commitments)

- `px_closure_bind_graph` — deprecated v0.7; **removal at v1.0**
  (was "candidate"; now the boundary). The ABI-stability boundary
  is where the last ordering-dependent call shape must die.
- `px_closure_get_status` — deprecated in the v4 design;
  **removal at the v4 ABI break**, when the perlocution accessor
  ships as its replacement in the same release.

## Alternatives Considered

**Alternative 1: per-call pragma suppression instead of the
file-level `PX_ALLOW_DEPRECATED`.** The in-tree callers could wrap
each deprecated call in `PX_PRAGMA_PUSH` / `POP` pairs — maximal
precision (one call silenced, the next call still warns). Rejected:
the five in-tree files exercise the deprecated paths *as their
subject matter* (test_orthogonality's bind-graph battery, the
antipattern corpus) — per-call dance would decorate dozens of
sites with ceremony that says nothing the file header cannot say
in one line. The file-level declaration IS the review artifact:
`grep -rl PX_ALLOW_DEPRECATED` is the complete list of window
exercisers.

**Alternative 2: warn by default but leave -Werror unwired** —
i.e., ship the attribute, skip the strict-warnings reconciliation.
Rejected after one build: the repository's own posture (every gate
that exists is wired, the check-essence lesson) means the warnings
would immediately error the strict job anyway; declaring the five
files up front was cheaper than discovering the breakage in CI.

**Alternative 3: full-history retirement diff instead of
HEAD~1-only.** Invariant 1 could walk the whole branch history so
a symbol that dropped in any ancestor commit must be registered.
Rejected: the CI checkout is depth-2 by design (speed); deeper
walks need full clones in every doc-gate run. The nightly rerun
covers the split-commit corner; the last-commit check catches the
normal case (retirements land in the commit that removes the
symbol — the registry's own protocol requires the row in the SAME
PR).

## Consequences

- A consumer's compiler now tells them what the registry knows —
  no doc-reading required to discover you are inside a window.
- The strict-warnings `-Werror` posture survives: in-tree callers
  declare intent file-level (five files this round; the list is
  grep-able: `grep -rl PX_ALLOW_DEPRECATED`).
- MSVC consumers: `PX_DEPRECATED` maps to `__declspec(deprecated)`
  (the `_MSC_VER` branch); `PX_ALLOW_DEPRECATED`'s `_Pragma` is
  guarded to GCC/Clang — MSVC never had `-Wdeprecated-declarations`
  to silence in the first place (its C5033-family warnings are not
  error-gated in this repo's windows job).
- The retirement gate reads HEAD~1's header (needs
  `fetch-depth: 2`; wired). First commits of new branches:
  invariant 1 is vacuously true (no parent symbol to lose).
- The registry's five rows now ALL conform: the two `deprecated`
  rows carry markings and boundaries; the three `diagnostic seam`
  rows are exempt by their state (seams are not on the
  deprecation path — that is their registry-justified purpose).

## Validation

- Consumer probe: a fresh TU calling both deprecated APIs emits
  both warnings (gcc -Wall; verified). With `-Werror` the probe
  errors — the window is impossible to step into silently.
- Full tree under `-Werror`: `make BACKEND=headless
  CFLAGS_EXTRA="-Werror"` builds clean; all 29 manifest suites +
  tape-battery + check-examples green (the five
  PX_ALLOW_DEPRECATED files compile warning-free; their runtime
  output unchanged — check-examples 20 PASS, no .expected drift).
- `make check-deprecation`: 3 invariants hold (2 windows marked,
  2 boundaries named); `--selftest` fires on the synthetic
  unregistered retirement.
- `make check-essence`: 39 PASS / 0 FAIL / 29 out of scope +
  synthetic case fires — the restored rule verified in the same
  session it was resurrected.
- docs.yml parses (7 jobs); the new job carries `fetch-depth: 2`
  for invariant 1's parent diff.

## Refutation Criteria

This ADR is falsified if any of the following lands:

1. A public symbol disappears from planex.h without a registry
   row and `check_deprecation_registry.sh --check` stays green —
   the retirement check is blind (the invariant-1 pipeline fails
   to detect a real removal).
2. A registry `deprecated` row loses its `PX_DEPRECATED` marking
   and invariant 2 does not fire — the two faces can drift apart
   silently after all.
3. A consumer compiles a call to a marked API with a mainstream
   toolchain (gcc / clang / MSVC 2019+) and sees no warning — the
   compile-time face is theater on some platform.
4. A `deprecated` row ships an open-ended when-column and
   invariant 3 accepts it — the wolfSSL discipline is not actually
   enforced.

## Regression Clause

If this ADR is superseded or reverted: the registry document's
class/window sections are editorial (revertible independently);
the `PX_DEPRECATED` markings and the five `PX_ALLOW_DEPRECATED`
declarations must revert together (unmarked calls + marked
headers = warnings in the strict job; marked calls + unmarked
headers = an orphaned escape valve); the check-deprecation gate
and its workflow job retire as a pair (a promised-but-unwired
check is the exact failure mode this ADR exists to prevent).

## CAVEATS

- The "Experimental" class ships with zero members. It is
  normative ahead of use — a claim about the lifecycle vocabulary,
  not about any current API.
- Invariant 1's coverage is the last commit (see Alternatives,
  Alternative 3); the nightly rerun is the backstop for
  split-commit retirements.
- MSVC's deprecation warnings (C4996-family through
  __declspec(deprecated) with a string) are not -WX-gated in the
  windows job; the marking is informational there, not failing.

## Known issues

- Invariant 1 checks the last commit only. A retirement that
  splits header removal across commits still registers (any
  commit that drops the symbol must carry the row); but a revert
  chain that re-adds then re-drops a symbol between CI runs can
  slip a single-commit window. The nightly rerun of the doc gates
  is the backstop; accepted for now.
- `PX_ALLOW_DEPRECATED` silences ALL deprecated-declaration
  warnings in the file, not just one API's. A file that
  legitimately tests `bind_graph` while accidentally calling a
  DIFFERENT deprecated API stays silent. Accepted: the file-level
  declaration is a reviewed claim ("this file exercises the
  window"), and the file list is short and grep-able.
- The class "Experimental" has zero members today (no header
  comment carries `@experimental`). The class is normative ahead
  of use — the next surface that wants a no-window lifecycle
  adopts it by marking, not by another ADR.

## HISTORY

- 2026-12-21 (same-day fix round): CI's first real run (post
  billing-recovery) caught three landing defects — the
  retirement-check script's executable bit never entered git
  (100644 → Permission denied on the runner), PX_DEPRECATED's
  macro ladder redefined itself under MSVC (C4005 + C2220 under
  /WX; the ladder is now mutually exclusive: _MSC_VER →
  __declspec, GNUC/clang → __attribute__, unknown → the registry
  row alone), and ADR-0056's retirement checker fired on ADR-0092's
  family files (the nine names' sanctioned homecoming — see
  ADR-0092's Known issues for the marker-based resolution), and
  PX_ALLOW_DEPRECATED's escape valve was GCC-only (MSVC's C4996
  needs __pragma(warning(disable:4996)) — the /WX job caught the
  five files' unsilenced calls; the allow-branch now covers both
  dialects). Four defects, four same-day fixes; the run also
  verified the ADR-0091 gate, the ADR-0092 split, and the
  strict-warnings/linux-cmake/a11y/CodeQL/static-analysis jobs
  green on their first real execution.

- 2026-12-21: Proposed (compile-time markings, API classes, named
  boundaries, the retirement check, and the check-essence rule
  restoration — all landed in this round).

## References

- `docs/reference/deprecation-registry.md` — the registry (classes
  and window discipline now normative sections of it)
- `include/planex/planex.h` — `PX_DEPRECATED` / `PX_ALLOW_DEPRECATED`
- `scripts/check_deprecation_registry.sh` — the retirement check
- wolfSSL/CyaSSL compatibility-layer history (2015→2023) and
  SQLite's three API classes — the audit's phase-3 precedents
- ADR-0019 (`px_closure_bind_graph`'s deprecation), ADR-0012
  Finding 3 (`px_closure_get_status`'s v4 retirement)

## Paradigm Check

### P1. No layer moved: a header macro, a shell script, a make target, a workflow job, five in-tree files' declarations; src/ and API shape untouched.
### P2. No new platform escape: `__attribute__((deprecated))` / `__declspec(deprecated)` are the platform's own marking tools; the script is bash+git+awk.
### P3. Every rung identical: the warning is emitted by the consumer's own toolchain (gcc/clang/MSVC each in their dialect); the escape valve uses standard `_Pragma`.
### P4. The invariants each have a leg: three invariant blocks in the script, each printing its own verdict; the synthetic retirement drill proves the failure path.
### P5. The trade-off is named: file-level vs per-call suppression (Alt: per-call pragma dance — rejected as noise); last-commit vs full-history retirement diff (Alt: full history — rejected as unrunnable in a shallow CI checkout beyond depth 2).
### P6. Falsifiable: remove a registry row while its symbol stays gone → invariant 1 fires; unmark a deprecated row's header → invariant 2 fires; replace a boundary with "future version" → invariant 3 fires. The selftest exercises the first.
### P7. Claims exactly what shipped: two marked APIs, five declared in-tree users, one gate wired; the "Experimental" class ships EMPTY and says so.
