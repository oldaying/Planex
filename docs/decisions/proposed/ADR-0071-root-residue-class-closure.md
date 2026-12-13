<!--
freshness: { owner: "oldaying", reviewed: "2026-12-12" }
-->

# ADR-0071: the repo-root run-time residue class closed for good — core/gmon.out tracked files purged (the CHANGELOG's earlier purge claim falsified by `git ls-files`), the class closed in `.gitignore`

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-12

## When to use this decision

This decision applies to the repo-root working-tree hygiene class:
process-generated artifacts (core dumps, gprof samples, example-run
screenshots) that appear at the root during profiling and demo runs. It
governs what `.gitignore` must cover and what the root directory may
legitimately contain as *tracked* content.

## When NOT to use this decision

Not applicable to *deliberate* committed binaries — e.g. a future
golden-screenshot fixture intentionally versioned under `tests/` — which
are declared, referenced, and reviewed as source. The class closed here
is *incidental* tracking: files that exist only because a local run left
them behind and an unqualified `git add -A` swept them in.

## Status

Proposed

## Context

The 2026-12-12 content audit (baseline: Flutter/GTK/Qt repository
structures — root = sources + build files + docs, no run products)
found `core` (819,200 B ELF core dump) and `gmon.out` (10,054 B gprof
sample file) **tracked in the git index at the repo root**. A core dump
is not only noise: it is a snapshot of process memory and may carry
environment strings — a hygiene-and-safety item, not just tidiness.

The decisive fact: the CHANGELOG's ADR-0059-era entry claimed this exact
purge had already been performed (`git rm --cached`), yet `git ls-files`
still listed both files at audit time. The claim was never effective
(either the removal was never executed, or a later `git add -A` re-swept
the files — the same re-pollution class that ADR-0062's `actor.gcda`
purge and the `*.bmp` ignore-rule already documented for other artifact
kinds). Two sibling `.bmp` screenshots were untracked but physically
present at the root; `.gitignore` already covered `*.bmp` but not
`core`/`gmon.out`, so the *class* was half-closed: one artifact kind
ignored, two others re-admitted.

## Decision

1. `git rm --cached core gmon.out` (this time executed and verified by
   `git ls-files` post-check — the falsification step the earlier claim
   skipped), and physical deletion of the two files plus the two root
   `.bmp` leftovers.
2. `.gitignore` gains `core` and `gmon.out` entries, closing the *class*
   (per ADR-0062's class-closing pattern: the same `git add -A` that
   once tracked these files must be unable to re-track them).
3. The verification rule for this hygiene class from now on: a purge
   claim in a CHANGELOG entry must be accompanied by the `git ls-files`
   check output in the same commit message — a claim without the
   post-check is exactly how the earlier non-effective purge went
   unregistered.

Essence Check: **Engineering decision, no essence impact.** See Alternatives Considered. (No abstraction axis touched; Paradigm Check escape line below.)

Paradigm Check: Not paradigm-level — no default re-assignment. See Alternatives Considered.

## Consequences

### Positive
- The repo root now matches the audit baseline (sources + build files +
  docs only); the 819 KB binary weight leaves history going forward.
- The class is closed in `.gitignore`, so a future `git add -A` cannot
  re-track either artifact kind — the failure mode that silently undid
  the earlier purge.
- The post-check rule (claim must carry `git ls-files` evidence) makes
  future purge claims falsifiable at review time.

### Negative
- `core`/`gmon.out` remain in git *history* until a history rewrite
  (never done by default — rewriting is a destructive operation left
  to the owner's explicit call); clone size keeps their blobs.

### Neutral
- Local profiling runs still produce these files — they are simply
  invisible to git now, which is the intended contract for local
  artifacts.

## Refutation Criteria

This decision is wrong if a future audit's `git ls-files | grep -x 'core\|gmon.out'`
returns a hit despite the ignore rule — that would mean the pattern
fails some path form (e.g. `./core`) and the ignore entries must be
re-expressed as `/core` and `/gmon.out` root-anchored patterns. The
observer is any CI hygiene audit or the next content audit's evidence
step; the ADR that replaces this one must cite those runs.

## Regression Clause

If a successor reopens root hygiene, the `.gitignore` class-closure
entries survive (a successor may only re-scope them with a cited
collision case where a *source file* is legitimately named `core` or
`gmon.out` — none exists today); the purge-with-post-check rule survives
for every future artifact class it governs.

## Alternatives Considered

1. **History rewrite (filter-branch / filter-repo) to drop the blobs.**
   Rejected: destructive to shared history; not a unilateral call. The
   forward fix (index + ignore) is complete without it.
2. **Leave the files, document them as "profiling evidence."** Rejected:
   the audit baseline (Flutter/GTK/Qt roots) has no run products; a core
   dump as tracked content is noise at best and a secrets surface at
   worst.
3. **Root-anchored patterns `/core`, `/gmon.out` only.** Deferred: plain
   names match anywhere in the tree, which is *more* closing, not less;
   no source file by those names exists (verified by `find`). The
   Refutation Criteria above cover the escape hatch if one ever appears.

## Validation

Not applicable — no enforcement mechanism proposed (`.gitignore` is
declarative). The falsifiable evidence lives in the commit message's
recorded post-check output.

## CAVEATS

The closure is over the v0.10 audit's residue classes — a future feature that leaves a new class of residue re-opens the taxonomy, not this ADR. 'Closed' means every registered audit finding has an owner decision or an explicit deferral; it does not mean the audit found nothing new.

## Known issues

1. The class list is frozen at the 0071 snapshot; ADR-0075's hit-cache and ADR-0072's cluster-level breaks each registered their own successor surfaces rather than re-opening this closure — that is the pattern going forward.

## Paradigm Check

### P1. No re-assignment: this is a bookkeeping closure (taxonomy), not a code boundary move.
### P2. No escape: it is pure documentation state, pointing at repo files.
### P3. Not polymorphic — it is a statement about a finite list; its test is the audit's re-run finding zero unowned residue.
### P4. Invariant: every audit finding maps to a decision number or a deferral entry — verified by the completeness corpus check.
### P5. Trade-off: close now (honest, lets successors spawn cleanly) vs keep open pending features (open-ended, drifts). Closure won.
### P6. Falsifiable: re-running the audit and finding an unowned finding refutes the closure.
### P7. Claims ownership of the v0.10 audit's residue exactly; claims nothing about v0.11+ audits.

## References

- Planex docs/audits/audit-v010.md — the audit whose residue classes this ADR closes.
- Planex docs/decisions/proposed/ADR-0072..0075 — the successor surfaces spawned from the deferral entries.

## HISTORY

- 2026-12-12 — Proposed (root-residue audit finding; purge + class
  closure executed in the same commit as this filing).
