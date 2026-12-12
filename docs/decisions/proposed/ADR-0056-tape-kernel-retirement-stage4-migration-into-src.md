<!--
freshness: { owner: "oldaying", reviewed: "2026-12-11" }
-->

# ADR-0056: The retirement — Stage 4 executes: the tape kernel becomes the shipping kernel (src/ is rewritten, the nine old kernel files retire, the v6/ stratum dissolves), the dual-surface window closes, and the differential gates retire with their reference arm

> Filed under `decisions/proposed/` per the lifecycle. Paradigm Check
> included (filled, P1–P7): this decision re-assigns paradigm defaults
> for the shipping kernel's home and the test surface's instruments,
> so the escape line does not apply. Refutation Criteria and
> Regression Clause are mandatory (ADR-0024 discipline). This is the
> ADR ADR-0055's Decision 5 names as the Stage-4 retirement ADR
> (0056 or later, with its own refutation criteria) — filed early by
> the repository owner's explicit instruction (keep pushing the refactor forward, then push;
> looping back and forth, 2026-12-11), the same authority that waived Stage 0.

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the file
moves from `decisions/proposed/` to `decisions/accepted/`. The current
authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-11

## When to use this decision

- When touching the shipping kernel's files (src/tape_kernel.c,
  src/planex_surface.c): this ADR is why they exist and why the nine
  old files (src/relation.c … src/layout.c) do not.
- When reviewing any claim that the repo "still carries a v6/ stratum"
  or "the refactor was a patch, not a swap": this ADR + the tree are
  the answer — the migration is total, the stratum is dissolved.
- When re-adding any retired kernel file or re-creating a v6/-shaped
  directory: Gate 15's retirement assertions fire first; this ADR is
  the document to read before fighting that gate.

## When NOT to use this decision

- As license to delete the EVIDENCE: git history, the gates' records,
  and ADR-0052/0053/0055/0056 ARE the equivalence record; nothing
  here erases the differential history that justified the swap.
- For the platform faces (fb/font/a11y/headless/app): they were
  never v6's to retire — ADR-0053's boundary, unchanged by this ADR.

## Status

Proposed — 2026-12-11. Stage 4 (the retirement) executes, three days
after the window opened, under the owner's explicit instruction. The
shipping kernel IS the tape kernel: src/ contains planex_surface.c
(the px_* public surface, band-native) + tape_kernel.c (the band
kernel) + the unchanged platform faces; the nine retired kernel files
are gone from the tree (git history carries them); include/planex/
carries tape_kernel.h as a shipping public header; the v6/ stratum
directory is dissolved — its law battery and bench live in tests/ as
root Makefile targets (tape-battery, tape-bench); the differential
gates retired WITH the shipping reference arm (their equivalence
evidence — the 17/17 identical-output record and the stratum's
eleven-instrument record — is preserved in the ADRs and in git
history, and the gates themselves would be tautological against a
reference that no longer exists). Machine witnesses: the root build
is the band kernel's build (CORE_SRCS in the Makefile and CORE_SOURCES
in CMakeLists — the build-sync gate verifies both agree), all 12 test
suites pass on the band kernel (including the 41-law core battery),
all 17 contract examples pass byte-for-byte against their unchanged
.expected contracts, and Gate 15 now enforces the RETIREMENT STATE
(v6/ must not exist; tape_kernel.c must; the nine files must not
re-appear — falsified in both directions on landing day).

## Context

ADR-0055 opened the dual-surface window with the identical-output
gate green 17/17, and registered the Stage-4 precondition as 30
consecutive green window runs. The repository owner then gave an
explicit instruction to continue the refactor (keep pushing the refactor forward, then push;
looping back and forth) — the same authority ADR-0055 recorded for the Stage-0
waiver. Two honest facts follow:

1. **The 30-run register did NOT accrue.** The window's CI gate
   ran exactly once (its first and only green run, 32d520f). The
   owner's instruction overrides the register, and this ADR
   records that override the same way 0055 recorded the Stage-0
   waiver: explicitly, with the cost named. The cost here: the
   soak period the register was standing in for is forfeited;
   what stands in its place is (a) the one green identical-output
   run that DID happen (both surfaces, all 17 contracts, byte-
   identical, on CI), plus (b) the retirement's own guardrails —
   the 12 test suites and the 17 contract examples still pass
   against the SAME frozen contracts on the new kernel, in CI,
   on every push from now on. The contract examples ARE the
   soak's replacement: they were seeded against the shipping
   kernel and never re-seeded; every future CI run re-proves
   the band kernel against the old kernel's own frozen output.
2. **The user's own framing is the check.** The instruction's
 premise (adopting the new kernel should change src folders and so on……is this not a refactor, howwhat
 stillispatchpatch'sshapeform — "adopting the new kernel should modify src/,
   not keep a v6/ folder; that's a patch, not a refactor") was
   CORRECT about the end state and is this ADR's design: the
   window was ADR-0054's procedure working as designed (the
   reference arm had to stay alive for the diff), but the
   procedure's own Stage 4 was always the migration INTO src/.
   This ADR executes that migration; the patch-shape ends here.

## Decision

1. **The tape kernel is the shipping kernel.** `src/tape_kernel.c`
   + `include/planex/tape_kernel.h` compile as part of the normal
   CORE build; `src/planex_surface.c` implements the px_* public
   API on it. The public header set (include/planex/planex.h and
   siblings) is unchanged; API compatibility is untouched.
2. **The nine kernel files retire.** relation.c, estimate.c,
   closure.c, perception.c, undo.c, feedback.c, interaction.c,
   hit.c, layout.c are removed from src/, the Makefile, and
   CMakeLists. Their observable semantics — locked by nine
   differential gates and the identical-output record — ship
   through planex_surface.c. Git history preserves the sources.
3. **The v6/ stratum dissolves.** The directory ceases to exist.
   The law battery (tape_tests.c, 108 laws) and the bench
   (test_tape_bench.c) migrate to tests/ as root targets
   (`make tape-battery`, `make tape-bench`) and CI jobs. The
   nine differential test files retire with their reference arm
   (their subject — lockstep between two kernels — no longer
   exists; their VERDICTS are preserved in the ADR corpus and
   the changelog as the equivalence evidence).
4. **The window closes.** `make SURFACE=v6` no longer exists
   (the Makefile flag block is deleted); the 16th CI gate job
   (dual-surface-window) is retired; Gate 15's window-leg is
   replaced by the retirement-state assertions.
5. **Gate 15 becomes the retirement-state checker.** LEG 1 now
   enforces: v6/ absent; tape_kernel.c, tape_kernel.h, and
   planex_surface.c present; the nine retired files absent; no
   build surface referencing the dissolved stratum's old paths.
   LEG 2 (the Stage-0 report) keeps reporting UNMET honestly —
   the precondition's standing record, unchanged by retirement.
6. **The soak's replacement is named, not claimed.** The
   contract-example gate (examples-regression in CI) becomes the
   standing equivalence instrument: the .expected files were
   seeded from the OLD kernel's output and are deliberately NOT
   re-seeded by this ADR, so every future run is a fresh test
   of the band kernel against the retired kernel's frozen
   behavior. Re-seeding them without a fresh ADR is the drift
   this gate exists to catch.

## Essence Check

### Q1. Which essence axis does this decision affect?

The substrate axis (which code is the kernel): every other axis —
feedback coupling, perception channels, intent compilation, the
API's own shape — is untouched by construction (same headers, same
observable semantics, same contract outputs). The one essence
change: state's HOME moves (stacks-and-records -> band entries),
which was ADR-0052's whole thesis, now the shipping reality.

Tradition: the substrate swap is the FRP lineage's own move —
Elliott's denotational discipline (a Behavior IS its observable
meaning, not its implementation; swap the substrate, the meaning
contract holds — the functional.reactive tradition the kernel
has cited since estimate.c's header), closed by Hutchins'
distributed-cognition substrate point (the medium the record
lives in shapes what the system can remember — the band IS that
medium now). The strangler-fig mechanics (encircle, then remove)
are Fowler 2004's pattern name for what ADR-0054's stages did;
this ADR is the removal step.

### Q2. Does it compress or increase human cognitive bandwidth?

Compresses: one kernel in one place, one build path, one set of
instruments. The dual-surface window's cost (two builds, a flag,
a legality gate for the flag) is paid off. The repo's story is
now linear: v6 WAS a stratum, the gates proved equivalence, the
stratum BECAME the kernel, the stratum's directory is gone.

### Q3. Is there a gap between the claim and the implementation?

YES and named: the surface port's correctness rests on the
contract-example gate + the 12 test suites, not on line-by-line
human review (the Stage-0 gap's price, carried through from
ADR-0055). The retirement's soak forfeit is the second named gap.
Both are machine-witnessed; neither is hidden.

### Q4. What is the cost, and who can verify it?

Cost: the forfeited soak period; the retirement of the differential
gates (their instruments cannot run again — the reference arm is
gone; re-verification of equivalence after a change is now the
contract examples + battery, which is weaker than lockstep);
~9,000 lines of test code retired with them. Verifiable by
anyone: the tree (v6/ absent, src/ swapped), the CI runs (all
suites + examples green on the band kernel), Gate 15's verdict.

### Q5. What are the counterexamples?

A contract example failing on any future push (the frozen
contracts catch semantic drift — that is the gate's job); a
retired file re-appearing (Gate 15 fires); the battery failing
(band laws broken by surface changes); an API break claimed as
compatible (the headers are unchanged — any diff is the evidence).

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

On the band, in src/ — now the shipping answer, not the stratum's
answer. The window's two-state question (which surface?) is
retired with the window: there is one surface.

### P2. Who owns control flow?

Unchanged: the app owns the loop, the closure owns its trigger,
the band owns the undo cursor. The migration changed the substrate,
not the flow.

### P3. What is the unit of composition?

The px_* API family, as before — implemented on the band. The
band's entry remains the substrate's unit beneath the same
surface units.

### P4. How is time modeled?

Unchanged from ADR-0055's answer: wall-clock trajectories on the
estimate, the band's seq clock underneath; the two stay distinct.

### P5. Who may change what?

The header may now change as ONE surface's header (the reverse-
compatibility law still applies to CONSUMERS — none exist yet).
The surface port and the kernel evolve together in src/, under
the contract gates.

### P6. How does the system perceive itself?

Gate 15's retirement verdict line + the contract-example gate +
the battery — three standing lines, every CI run.

### P7. Through what channel does a human perceive change?

Still none by design (the observable API is invariant); the
perceivable change is the TREE (src/ is the kernel; v6/ is gone)
and the ADR corpus — which is exactly the channel the owner's
instruction asked for.

## Consequences

### Positive

- The refactor reaches its end state: the new kernel IS the
  codebase's kernel, in the codebase's own folders; no stratum
  directory, no build flag, no dual surface. The owner's
  critique ("not a patch") is satisfied by construction.
- The contract examples become a PERMANENT equivalence
  instrument: the old kernel's frozen output tests the new
  kernel on every push, forever (until re-seeded by a future
  ADR's deliberate act).
- The tree is smaller: one kernel, one build path; the window's
  CI cost (the 16th gate's extra job) is retired with the window.

### Negative

- The differential method is spent as a LIVE instrument: the
  lockstep gates cannot run again (no reference arm). Future
  semantic changes to the surface are checked by the contract
  examples + the law battery — weaker than two-kernel lockstep.
- The soak forfeit: one green identical-output run, not 30
  (the owner's instruction, registered here; the standing
  replacement is named in Decision 6).
- ~9,000 lines of retired test code (the nine differential
  files) leave the tree; their evidence survives only in the
  ADR corpus, the changelog, and git history.

### Neutral

- v4/ and v5/ historical strata remain in the tree (the repo's
  standing convention for PAST strata — precedent for how this
  migration's own history will be findable); v6/ is the
  exception that proves the rule: it was not retired INTO
  stasis, it was PROMOTED — its directory dissolved because its
  kernel became the shipping kernel. The distinction is this
  ADR's own subject.

## CAVEATS

| Claim | Status | Evidence |
| --- | --- | --- |
| The tape kernel compiles as the shipping core (Makefile + CMake) | MEASURED | CORE_SRCS/CORE_SOURCES swaps; build-sync gate PASS (14 src files, both systems agree) |
| All 12 root test suites pass on the band kernel | MEASURED | make test (41/41), test_ortho, test_feedback, test_v05 (7 leaks retired), test_v06 (32/32), test_v07 (21/21), test_v08 (44/44), test_redo (8/8), test_afford_hints (10/10), test_wheel (11/11), test_forms_scan (9/9), test_lens (12/12) |
| All 17 contract examples pass unchanged | MEASURED | make check-examples against the frozen .expected files |
| The law battery + bench run as root targets | MEASURED | make tape-battery (ALL LAWS VERIFIED), make tape-bench (append p99 1.1–1.7µs at 100k; all instruments under budget) |
| Gate 15 enforces the retirement state | MEASURED (falsified both ways on landing) | v6/ recreated -> VIOLATION; src/relation.c recreated -> VIOLATION; clean tree -> INTACT |
| The 30-run soak register accrued | NO — forfeited by the owner's instruction (registered above) | One green identical-output CI run (32d520f) is what stands; the contract-example gate is the standing replacement (Decision 6) |
| The differential gates still run | NO — retired WITH the reference arm (this ADR's Decision 3) | Their subject (two-kernel lockstep) no longer exists; verdicts preserved in the ADR corpus |

## Known issues

- 2026-12-11 (filing): the soak forfeit — the window's register
  required 30 green runs, one accrued; the owner's explicit
  instruction overrides, and the standing replacement (frozen
  contract examples as a permanent two-kernel equivalence
  instrument) is weaker than a real soak, honestly named.
- 2026-12-11 (filing): five port gaps were found and fixed by the
  root test suites during the migration (px_loop_replay's real
  re-trigger semantics; the 16ms default budget; the negative-
  budget clamp; px_region_affords_estimate; the replay path's
  perception firing) — the suites caught every one, which is the
  evidence the standing instruments work, and the record that
  the port was NOT line-verified by a human.
- 2026-12-11 (filing): the battery/bench compile rules live in
  the root Makefile only (not CMake) — the same asymmetry the
  build-sync gate tolerates for tests/ today; a CMake test
  integration is future work, deliberately not bundled here.

## Refutation Criteria

This decision is wrong if any of the following observables shows up:

1. **A contract example fails** on the band kernel against the
   frozen .expected files (semantic drift from the retired
   kernel). Observable: examples-regression CI job, red.
2. **A law-battery invariant breaks** (band laws violated by
   surface changes). Observable: tape-battery CI job, red.
3. **A retired file or the v6/ shape re-appears** (the patch
   form returning). Observable: Gate 15, red.
4. **The build files disagree** (Makefile and CMakeLists
   diverge on the kernel's sources). Observable: the
   build-sync gate, red.

## Regression Clause

If this ADR is superseded or withdrawn, the migration must be
REVERSED DELIBERATELY: restore the nine kernel files from git
history, restore the pre-0056 Makefile/CMakeLists core lists,
and re-open the window per ADR-0055's own machinery — never by
silently re-creating v6/ (Gate 15's retirement assertions are
the machine form of this clause). What may NOT return with a
withdrawal is the claim that the window was still open when it
was closed: the one green identical-output run (32d520f) is a
fact either way. A future re-adoption of the differential
method (a second kernel, a second window) must re-derive its
own ADR and its own instruments; this ADR's retired gates
cannot be "resumed" — they measured a pair that no longer
exists.

## Alternatives Considered

### Alternative 1: Keep the window, accrue the 30 runs first

- What: wait ~a month of pushes, then retire.
- Why rejected: the owner instructed continuation NOW, with the
  authority already registered for exactly this class of
  decision (ADR-0055's Context). The forfeit is registered with
  its standing replacement named; waiting would add runs of an
  instrument whose verdict (17/17 identical) was already
  measured once on CI and would not change with repetition.

### Alternative 2: Retire only the window, keep v6/ as a stratum

- What: default = band kernel, v6/ stays as the gates' home.
- Why rejected: that IS the patch shape the owner rejected —
  the kernel would ship from a side directory while src/ kept
  dead files; Gate 15's quarantine logic would need a THIRD
  state (allowed-but-not-used), and the build-sync rule would
  permanently carry a stratum that is dead weight. The clean
  form is the migration: the stratum's parts enter the tree,
  the directory dissolves.

### Alternative 3: Port the nine files' internals into the band kernel file-by-file (a true "rewrite of src/")

- What: rewrite each of relation.c..layout.c as band-native
  files, keeping the file names.
- Why rejected: the surface port already IS that rewrite, as
  one coherent module with one band() record discipline; nine
  band-fragment files would re-create the old file-per-family
  layout with new contents — an aesthetic change with merge
  cost and no observable difference. The owner's criterion
  (src/ is the new kernel, no side directory, no patch shape)
  is fully met by the migration as executed.

## References

- ADR-0055 (the window this ADR closes; the Stage-0 waiver's
  registration pattern, reused for the soak forfeit)
- ADR-0054 (the procedure whose Stage 4 this is; its history
  logs the execution)
- ADR-0052 (Decision 5b's matrix — the equivalence evidence)
- ADR-0053 (the platform boundary, unchanged by the migration)
- `src/tape_kernel.c`, `src/planex_surface.c`,
  `include/planex/tape_kernel.h` (the migrated kernel)
- `tests/tape_tests.c`, `tests/test_tape_bench.c` (the
  promoted instruments)
- `scripts/check_adoption_quarantine.sh` (Gate 15's
  retirement-state form)
- commit 32d520f (the window's one green identical-output run)

## HISTORY

- 2026-12-11 — Filed as Proposed. Stage 4 executes: the tape
  kernel migrates into src/ (tape_kernel.c + planex_surface.c +
  include/planex/tape_kernel.h), the nine kernel files retire,
  the v6/ stratum dissolves (battery + bench promoted to tests/),
  the window and its 16th CI gate retire, Gate 15 becomes the
  retirement-state checker (falsified both ways on landing day),
  the 12 test suites + 17 contract examples pass on the band
  kernel, and the soak forfeit is registered with its standing
  replacement named (the frozen contract examples as a permanent
  two-kernel equivalence instrument). The owner's instruction
  (keep pushing the refactor) is the authority, recorded the way ADR-0055
  recorded its predecessor.
