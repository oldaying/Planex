# ADR-0089: Claims-vs-reality drift round — the L8 mitigation rewrite, the CodeQL posture note, and the limitations gate's Pattern 3

## Status

Proposed (v0.10.8)

## Context

Cycle 14's scout opened the two candidates from cycle 13's closing
list (P43 z-order, L8/L11). L8's text stopped the scout: its
mitigation line said "Fuzzing and static analysis are planned but
not yet integrated into CI" — but the repo's CI has run a
five-gate static-analysis workflow (cppcheck, clang-tidy, UBSan
strict, the NDEBUG assertion-liveness probe, ASan strict) since
2026-12, plus CodeQL's semantic taint analysis. The claim was
months-stale in the direction that matters: it UNDERSTATES the
mitigation, so a safety-critical evaluator reading L8 would
wrongly conclude the analyzer tier does not exist.

The audit then found a second, opposite-direction drift: the
CodeQL workflow's header note (registered 2026-12-11) said "every
run since the workflow landed ends with exit-code-2 … treat this
workflow's conclusion=failure as the registered environment gap,
not a regression signal." The run history says otherwise: the
environment gap (a repository-settings toggle) closed at
2026-12-13T10:02 UTC (0df7b09) — 33 consecutive green runs
through 2026-12-18 (ddeb49f). This drift OVERSTATES the
mitigation: a future real CodeQL failure would be dismissed as
"the known environment gap" — the stale note trains readers to
ignore the exact signal it exists to carry.

Two drifts, both in the claims-vs-reality class the repo's core
asset claims to mechanize, both invisible to every gate. The
gate gap: `check_limitations_freshness.sh` (the
capability-status analogue of the abstraction-count gate) checks
two hardcoded patterns — undo-via-graph and anti-pattern tests —
both from the v0.5 era. The CI-capability claim class ("X is
planned but not yet integrated into CI") has no pattern at all.

## Decision

1. **L8's mitigation is rewritten to the measured truth.** Five
   blocking gates in static-analysis.yml (with the ASan gate's
   first-run finds registered 2026-12-12), CodeQL as the
   reporting tier with the upload-stabilization history, the full
   test battery as the happy-path floor — and the honest
   remainder: fuzzing is reserved (nightly's "new slow gates land
   HERE") but NOT landed, so no fuzzing claim is made. L8's gap
   narrows to "C's manual memory discipline is unchanged;
   external review still required for safety-critical use" —
   which is the true residual.
2. **The CodeQL note is rewritten as a RESOLVED environment issue
   with a posture change.** The note keeps the registration
   history (registered 2026-11-11 from run 48709996930's log,
   resolved 2026-12-13T10:02/0df7b09, 33 consecutive greens
   through ddeb49f) and flips the operating instruction: a
   conclusion=failure is NO LONGER the registered environment
   gap — it is a real regression signal, triaged in Security →
   Code scanning alerts. The reporting-only posture (alerts for
   triage, not blocking) is unchanged by design.
3. **The limitations gate grows Pattern 3 — the CI-capability
   class** (the root fix, in the gate's own single-pass awk
   design, not a bolt-on): a line claiming static analysis or
   sanitizers are "planned but not yet integrated into CI" is
   stale when static-analysis.yml carries the capability's
   keyword (cppcheck/clang-tidy for static analysis;
   UBSan/ASan for sanitizers). The reality variables are read
   from the workflow file at scan time — the same
   self-enforcing shape as the file-existence checks (if the
   workflow is deleted, the claims become fresh again; the gate
   follows the tree, not a frozen snapshot). Fuzzing pairs with
   no variable: it is absent today, so a "fuzzing not in CI"
   claim stays fresh — when a campaign lands, add has_fuzzing
   the same way (the fuzzing leg of the synthetic drill below
   is the template).
4. **Version 0.10.8** — docs, one workflow comment, and a gate
   script; no code change.

## Alternatives Considered

1. **Delete the CodeQL note entirely (it is resolved).**
   Rejected: the note is the runbook. The next SARIF-upload
   failure needs the diagnosis path (settings toggle vs code
   defect) — the history IS the instruction. A resolved-issue
   note with a posture change carries more information than no
   note.
2. **Make Pattern 3 generic ("any not-in-CI claim checked against
   all workflows").** Rejected for now: the capability-keyword
   pairings are the falsifiable middle — each pairing is testable
   (the synthetic drill), each is auditable in one place. A
   generic claim-parser over prose would false-positive on
   historical and speculative text. The two landed pairings + the
   fuzzing template cover the claim classes that actually
   occurred; grow by pairing, not by parser.
3. **Update L8 to "resolved" wholesale.** Rejected: L8's core
   (C's no bounds checking / use-after-free protection / data
   race detection / ownership tracking) is unchanged by the
   analyzer tier — analyzers narrow the gap, they do not close
   it. Marking it resolved would be the same overstatement class
   the CodeQL note just shed.

## Consequences

- L8's evaluator-facing text now matches the CI reality in both
  directions: no understatement (the analyzer tier exists), no
  overstatement (fuzzing does not).
- The CodeQL workflow's next red run will be triaged as a
  regression, not dismissed — the dangerous direction of the
  stale note is closed.
- The CI-capability claim class is gate-covered: the exact L8
  sentence that drifted, replanted anywhere in the checked docs,
  is a CI failure (verified by the synthetic drill: planted →
  exit 1 with the line cited; removed → exit 0).
- The gate's reality report now prints the CI pairings (CI
  static=yes; CI sanitizers=yes) — a reader of the gate output
  sees what was checked, the same visibility discipline as the
  other freshness gates.

## Validation

- `bash scripts/check_limitations_freshness.sh --check` — exit 0,
  with the new reality line (CI static=yes, CI sanitizers=yes).
- Synthetic drill: the L8 original sentence planted as a new
  entry → exit 1, the finding cites the line and the workflow
  keyword pair; removed → exit 0. (The planted file was restored
  from backup; the diff is clean.)
- `bash -n` syntax check on the gate.
- Full battery post-change (the standard set): make 41/41 both
  feature sets, ctest 46/46, tape/completeness/doc-sections/
  build-sync/docs/examples green.

## Refutation Criteria

This decision is wrong if: Pattern 3 fires on a legitimate
historical quotation (the fix is the fresh-allow marker, same as
Patterns 1/2 — if a marker is needed more than once, the pairing
is too broad and must be narrowed); or the capability pairings
desync from the workflows (a renamed tool in static-analysis.yml
would make has_ci_static read false — the gate follows the tree,
so the claims flip back to fresh, which is the correct direction:
the workflow is the reality source); or a future fuzzing campaign
lands WITHOUT adding has_fuzzing (then "fuzzing not in CI" claims
stay wrongly fresh — the fuzzing template in the gate comment is
the reminder; the campaign's own ADR should add the pairing).

## Regression Clause

A successor may add capability pairings (fuzzing first) but must
not remove Pattern 3 without a successor ADR naming what replaced
the enforcement. The L8 rewrite must not be reverted to the
"planned but not yet integrated" phrasing while the workflows
carry the capabilities — reverting is a Pattern-3 CI failure by
construction.

## CAVEATS

Not claimed: L8 resolution (the residual is real); CodeQL
blocking posture (still reporting-only by design — promotion to
blocking is a deliberate future decision, per the workflow's own
header); coverage of claim phrasings beyond the three regexes
("not yet integrated into CI" / "not yet in CI" / "planned but
not yet integrated") — a differently-phrased stale claim needs a
new pairing, not a silence.

## Known issues

1. Pattern 3's sanitizer branch fires on a line that mentions
   fuzzing AND claims sanitizers absent (the regex `fuzz` rides
   the sanitizer pairing). A fuzzing-only "not in CI" claim does
   not fire — that is by design today (fuzzing is absent), and
   the message text names the pairing that fired, so a false
   fire is diagnosable at read time.
2. The gate reads .github/workflows/static-analysis.yml from the
   repo root at scan time; a moved/renamed workflow file needs
   the gate's two grep paths updated in the same commit (the
   pairing's other half).

## HISTORY

- 2026-12-18: proposed (the two-direction drift round — L8's
  understatement, the CodeQL note's overstatement — closed
  together with the gate's Pattern 3).

## References

- docs/concepts/state/limitations.md — L8's mitigation rewrite
- .github/workflows/codeql.yml — the RESOLVED note + posture
  change
- scripts/check_limitations_freshness.sh — Pattern 3 (the awk
  leg, the two reality variables, the report lines)
- .github/workflows/static-analysis.yml — the five gates the
  claims are paired against
- ADR-0061 (proposed) — the verification refactor that landed the
  analyzer tier (P2a's ASan gate and its two first-run finds)
- ADR-0088 (proposed) — the preceding docs-consistency round (the
  freshness-gate growth pattern this round follows)

## Paradigm Check

### P1. No layer moved: two doc/comment rewrites and a gate-script leg; src/ and API untouched.
### P2. No new platform escape: the gate is bash+awk+grep over the tree, same as its siblings.
### P3. Every rung identical: the gate runs identically in check and report modes; no feature-set or backend dependence.
### P4. The invariants each have a leg: the two capability pairings each have a workflow keyword (the reality source) and a synthetic drill (the planted L8 sentence).
### P5. The trade-off is named: note-deletion vs rewrite (Alternative 1); generic parser vs pairings (Alternative 2); wholesale resolution vs honest narrowing (Alternative 3).
### P6. Falsifiable: the refutation criteria name the marker-frequency test, the pairing-desync direction, and the fuzzing-campaign-without-pairing failure mode.
### P7. Claims exactly what shipped: two rewrites + one pattern; CAVEATS names the regex boundary and the two known issues.
