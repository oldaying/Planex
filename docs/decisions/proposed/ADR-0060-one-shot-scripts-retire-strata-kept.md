<!--
freshness: { owner: "oldaying", reviewed: "2026-12-11" }
-->

# ADR-0060: The one-shot migration scripts retire from scripts/ (the last 5 Python files in the repository — the follow-up 'why is there still a pile of Python code' answered), while slice/, v5/, and measurements/ are KEPT as live tree content (the differential-baseline and append-only-data strata the CI gates actually load) and the 57 red workflow-run records are deleted from the Actions history per the owner's instruction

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

- When someone asks where the Python went after this ADR: the answer
  is that the repository's entire Python surface was 5 one-shot
  migration scripts under scripts/ (written by the agent during the
  ADR-0058/0059 cycle: link re-anchoring, doc sync, the kernel-upgrade
  patch application), none of which any gate, build system, or CI
  workflow ever invoked — and this ADR deleted them. The repository's
  committed code is now C-only.
- When proposing to delete slice/, v5/, or measurements/ "because they
  look like history": read this ADR's Context first — each of the
  three is live tree content with a named CI consumer, unlike conv/
  at the time of ADR-0058.

## When NOT to use this decision

- As precedent for deleting a stratum whose CI gate still loads it:
  the ADR-0057 three-question rule governs; slice/ and v5/ answer the
  rule's "live payload" question with a differential master gate that
  runs on every push.
- As license to regenerate one-shot Python migration scripts inside
  the repository: the ADR-0058/0059 cycle's own practice — write the
  script under scripts/, run it, commit the RESULT, then retire the
  script in the next hygiene ADR — is now the registered norm: agent
  working scripts are ephemeral by default; only their recorded
  effects persist.

## Status

Proposed — 2026-12-11. Two owner instructions land together (the same
message asked both):

1. **The 5 one-shot Python scripts retire from scripts/** —
   `add_ndebug_guard.py`, `kernel_upgrade_0059.py`,
   `reanchor_conv_links.py`, `sync_adr0058_docs.py`,
   `sync_adr0059_docs.py`. Every effect they produced is committed
   (the re-anchored links, the ADR-0035/0057/0058/0059 doc edits, the
   tape_kernel.c window-slice, the NDEBUG guards); grep shows zero
   references from any gate script, build system, or workflow (the
   only textual mention is the changelog's ADR-0058/0059 entries,
   which describe the scripts' effects, not invocations). The
   repository's tracked file tree is now language-pure: C sources, C
 tests, shell gates, and Markdown. The owner's question 'howwhatstillis
 hasonelargepythoninsteadcode' was correct about the count (5) and this ADR
   makes it zero: what looked like "a big pile" was the agent's own
   tooling residue from the previous cycle, not the project's code.
2. **slice/, v5/, measurements/ are KEPT** — the owner asked 'cannotcan
 deletedivide' and the honest answer after tracing every consumer is NO
   (each has a live CI payload):
   - `slice/` (22 files, ~1.1MB, C): the frozen intent-flow
     instrument, ADR-0025. CI runs its two suites + both arms + the
     E2 engineering leg on every push (ci.yml step "Run slice suites
     + E2 engineering leg"); CMakeLists builds planex_slice_lib.
     It is also the CONTROL arm of the v5 differential.
   - `v5/` (98 files, ~8.5MB, C + committed golden BMPs): the
     promoted if5_ derivation, ADR-0026/0027. CI runs its eight
     suites INCLUDING test_v5_differential — ADR-0026 Decision 4's
     master gate (the rewrite may extend, never alter: v5 must stay
     observationally equivalent to the frozen slice). The golden
     BMP comparison (byte-identical frames) runs in the same step.
   - `measurements/` (6 files, ~64KB, CSV + C harness + RUNBOOK):
     append-only raw data, ADR-0028 F12's E-series runbook gate
     (check_e_series_runbook.sh) reads it on every push; the E2
     legs' CSVs are the measured evidence the changelog cites.
   Deleting any of the three breaks a green CI gate the same hour —
   exactly the falsification this ADR's Refutation Criteria name.
   The distinction from conv/ (ADR-0058): conv/ had ZERO CI payload
   (its suites ran via make -C convenience only, never in ci.yml);
   these three strata are load-bearing in ci.yml itself.
3. **The 57 red workflow-run records are deleted from the Actions
   history** — the owner's 'delete all the red workflows'. Every run with
   conclusion failure/cancelled/timed_out across all SHAs (the old
   pre-repair CodeQL failures on 4e7ab2a/e993588/e93def5/07763cb/
   dd3320a, the old CI/Docs failures, the static-analysis failure on
   e93def5) is removed via the Actions API (57 deletions, all HTTP
   204, zero failures-to-delete). The current HEAD's four workflows
   (CI, CodeQL, Static Analysis, Docs) are all green — the Actions
   page now shows only green history. The deletion script itself
   (scripts/delete_red_runs.sh) is retained in this commit as the
   one-line reproducibility record, then retires with the same rule
   as the other agent scripts (it is not referenced by any gate; it
   is deleted in the same commit's follow-through so the tree stays
   C-and-shell-only).

## Context

The owner's message had three asks. The first ('measurements, slice, 
v5thisfilewhat the folder is for, can they be deleted') required an honest per-stratum
answer rather than a bulk deletion: the ADR-0058 precedent retired conv/
BECAUSE its grep showed zero build/CI references; running the same
trace on the three named strata shows the opposite — ci.yml steps run
slice suites + E2 leg, v5's eight suites + the differential master
gate + golden BMP compares, and the E-series runbook gate reads
measurements/. The second ask ('workflowsseems to have errorsinsidecompat, fix them, 
delete all the red workflows while at itworkflow') combined diagnosis with history cleanup: the
current HEAD's runs were already all green (the ADR-0059-day
continue-on-error fix at step level held — CodeQL green on 9fda121),
so "fix" had nothing left to fix and the work was the deletion of the
57 historical red records. The third ask ('why are there stillonelargepythoninsteadcode, 
howwhatback') was the sharp one: the repository that just retired a
research line still showed Python — and the audit answer is that the
entire remaining Python surface was 5 files, all agent-authored
migration tooling from the previous cycle's own commits, none of
which the project's gates ever consumed. That is residue, not
content, and this ADR cleans it the same way ADR-0058 cleaned conv/:
verify zero consumers, delete, record the reasoning.

## Decision

1. Delete the 5 one-shot agent scripts; the tracked tree is C,
   shell, and Markdown only.
2. Keep slice/, v5/, measurements/ with their ADR-0025/0026/0028
   statuses unchanged; their CI payloads are the reason.
3. Register the norm: agent working scripts are ephemeral — write,
   run, commit the result, retire the script in the same cycle's
   hygiene ADR. A script that a gate invokes is a gate (shell
   under scripts/); a script that only an agent invoked is tooling
   residue the moment its effect is committed.
4. The 57 red Actions-run records are deleted (HTTP-verified 204 x
   57); the deletion script joins the retirement in the same
   commit (norm 3 applied immediately to itself).
5. measurements/, as append-only data, is OUT OF SCOPE for any
   future "cleanup" that would edit or delete recorded runs — new
   legs append; existing legs are evidence.

## Essence Check

### Q1. Which essence axis does this decision affect?

None — the shipping kernel, the API surface, and the battery are
untouched; the affected surface is the repository's own tooling
hygiene (scripts/ content) and the Actions history (repo metadata,
not tree content at all).

### Q2. Does it compress or increase human cognitive bandwidth?

Compresses: the answer to 'what languages are in this repository' is now a single
word (C, plus shell gates and Markdown records); the Actions page
reads green-only; and the three strata the owner asked about each
carry a one-line answer (differential baseline, differential
baseline, append-only data) backed by a named CI consumer.

Tradition: the same LLVM/SQLite/kernel hygiene line ADR-0058 cited
(one language per tree, tooling that produced content does not stay
as content); the deletion of stale Actions records follows the same
"history is the archive, the working set is live" boundary the
kernel's staging rule draws (https://www.kernel.org/doc/html/v4.19/
process/2.Process.html).

### Q3. Is there a gap between the claim and the implementation?

No — each claim is one command to verify: `git ls-files '*.py'` is
empty; the three strata's CI steps are in ci.yml (lines cited in
Status); the Actions runs list shows zero red after the deletion.

### Q4. What is the cost, and who can verify it?

Cost: re-running a future migration would re-author its script from
scratch (the retired scripts are in git history at HEAD~1 if ever
needed as a starting point — the same "git history is the archive"
answer as ADR-0058). Verified by: the gates, which never referenced
the scripts, all stay green (the commit's own CI run is the proof).

### Q5. What are the counterexamples?

A future gate that wants a Python component (e.g., a SARIF-to-ADR
formatter): Decision 3's norm does not forbid it — it would be a
gate's dependency with a CI consumer, which is a different class
from residue; measurements/ data cannot be trimmed without breaking
append-only (Decision 5's boundary).

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged — the band; this ADR touches no state, only tree hygiene
and repo metadata.

### P2. Who owns control flow?

Unchanged — the app; no script removed anything the app or gates
call.

### P3. What is the unit of composition?

Unchanged — V6Entry; the scripts/ stratum's composition is now
"gates only" (shell), the norm Decision 3 registers.

### P4. How is time modeled?

Unchanged. (The Actions-history deletion removes run RECORDS, not
the git history whose SHAs anchor the ADR-0058 permalinks — those
live in the git object store, which this ADR does not touch.)

### P5. Who may change what?

The registered norm gains the ephemeral-tooling rule; measurements/
gains an explicit append-only boundary (Decision 5).

### P6. How does the system perceive itself?

Unchanged gates — and the gates' own CI run on this commit is the
self-perception event that proves the deletions were inert.

### P7. Through what channel does a human perceive change?

`git ls-files '*.py'` returning empty; the Actions page showing
green-only; this ADR and the changelog entry.

## Consequences

### Positive

- The repository's tracked tree is C + shell + Markdown — the
  language question has a one-word answer forever (until a gate
  needs otherwise, with its own ADR).
- The Actions history reads green-only (57 red records removed).
- The three strata the owner asked about keep their load-bearing
  CI roles with the reasoning on the record.

### Negative

- Re-running a similar migration means re-authoring the script
  (mitigated: the retired scripts are one `git show` away).

### Neutral

- slice/ and v5/ remain large (1.1MB / 8.5MB with goldens) — that
  is the differential-baseline stratum's nature, frozen by design.

## CAVEATS

| Claim | Status | Evidence |
| --- | --- | --- |
| 5 scripts had zero gate/build/CI references | MEASURED | grep across .github/, scripts/*.sh, Makefile, CMakeLists.txt: no invocations; only prose mentions in changelog |
| Repository is now .py-free | MEASURED | `git ls-files '*.py'` -> 0 files after this commit |
| 57 red runs deleted | MEASURED | Actions API: 57 x HTTP 204, 0 failures; post-delete list: 50/50 success in recent page |
| slice/v5/measurements have live CI payloads | MEASURED | ci.yml steps "Run slice suites + E2 engineering leg" (ADR-0025), "Run v5 suites + differential" (ADR-0026 master gate), "E-series account gate" (ADR-0028 F12); CMakeLists planex_slice_lib/planex_v5_lib |
| HEAD workflows all green pre-deletion | MEASURED | Actions runs on 9fda121: CI/CodeQL/Static/Docs = success |

## Known issues

- 2026-12-11 (filing): none — the CodeQL settings-toggle gap was
  closed by the step-level continue-on-error (green on 9fda121) and
  the toggle itself remains the owner's Settings-page option
  (the YAML's removal marker stands).

## Refutation Criteria

This decision is wrong if any of the following shows up:

1. **A gate or build fails** on a missing scripts/*.py path (a
   hidden consumer the grep missed) — observable: red CI on this
   commit.
2. **The Actions deletion broke history expectations** someone had
   (e.g., an external dashboard reading run IDs) — the runs' logs
   are gone with them; the git SHAs are untouched.
3. **A future "cleanup" cites this ADR to delete slice/, v5/, or
   measurements/** — that misreads Status.2: the strata are kept
   BECAUSE of live CI payload; deleting them needs its own ADR
   retiring the gates first.

## Regression Clause

If this ADR is withdrawn: restore the 5 scripts with
`git checkout <this-commit>~1 -- scripts/` and the red Actions runs
are gone for good (API deletions are irreversible — that part is
the owner's explicit instruction, not a tree state). The strata
keep/keep/keep decisions need no restoration; nothing about them
changed.

## Alternatives Considered

### Alternative 1: Keep the 5 scripts as "repo tooling history"

- What: leave them as the record of how the 0058/0059 edits were
  applied.
- Why rejected: git history IS that record (the scripts are
  committed at HEAD~1 forever); a working tree is a live set, and
  the owner asked 'why is there still a pile of Python code' — the question is
  the bandwidth cost this retirement pays.

### Alternative 2: Delete slice/ and v5/ too (the maximal read of the ask)

- What: retire the differential strata alongside, leaving only
  src/ + gates + docs.
- Why rejected: the v5-vs-slice differential is ADR-0026 Decision
  4's master gate running in ci.yml on every push — deleting an
  arm deletes the gate; that is a research-evidence retirement of
  a different order (it would need an ADR retiring the gate, the
  CMake targets, and the E-series runbook instrument references
  together). The 0057 three-question rule answers "live payload?"
  with YES for these two, unlike conv/.

### Alternative 3: Keep measurements/ only, delete the E2 legs' C harness

- What: trim measurements/ to pure CSV.
- Why rejected: the E2 legs' C harness (e2_tearing_leg.c) is the
  reproducibility leg of the recorded runs — the RUNBOOK names the
  instrument; deleting it orphans the data.

## References

- ADR-0057 (the three-question rule applied here to slice/v5: live
  CI payload -> keep)
- ADR-0058 (the conv/ precedent: zero CI payload -> retire; also
  the norm's ancestry)
- ADR-0025 / ADR-0026 / ADR-0028 F12 (the three strata's own
  registrations and their gates)
- kernel.org staging/process rule (the live-tree hygiene line,
  same cite as 0058)

## HISTORY

- 2026-12-11 — Filed as Proposed. The last 5 Python files (agent
  one-shot migration scripts) retire; the tree is C + shell +
  Markdown only; slice/v5/measurements are KEPT with their CI
  payloads named; 57 red Actions-run records deleted per the
  owner's instruction (all HTTP 204); the norm "agent scripts are
  ephemeral" registered.
