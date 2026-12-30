# Planex Testing Reference — the verification layout charter (second edition)

> **Status**: normative reference (ADR-0061 Phase 1 laid it out; the second edition
> is ADR-0121's census). This file answers "how is a claim verified, where does each
> instrument live, and what does each instrument NOT prove." Every count in the
> census table is machine-paired with its artifact (check 8 of
> `scripts/check_doc_freshness.sh`); every command here runs as written.

## The ladder — what verifies what, and what it cannot

A verification **system** is a set of instruments, each answering one question and
each blind to something. The ladder names both halves. "Consumer" is where the
instrument runs: **push** = every push to main (ci.yml, static-analysis.yml,
docs.yml); **nightly** = the trend tier (nightly.yml); **local** = `make` on any
machine with gcc.

| # | Rung | The question it answers | What it does NOT prove | Lives in | Consumer |
|---|---|---|---|---|---|
| 0 | The law battery | For the states the author imagined, does each claim hold? | The unimagined states; whether the assertion is strong (rungs 1 and 3 ask that) | `tests/test_world.c` (`make test_world`) | push (3 platforms) |
| 1 | The mutation baseline | Can the battery SAY NO? Each hand-picked one-line fault must be killed | Nothing about lines no mutant names | `scripts/mutation_baseline.sh` | push (linux) — measured ~10 s for the whole baseline, so it is a per-push verdict, not a nightly trend |
| 2 | The fuzz campaign | Under arbitrary interleavings of its vocabulary, do the twins agree and the twelve invariants hold? | Correctness: twin agreement is determinism, not truth; the vocabulary bounds the states | `tests/fuzz_world.c` (`make fuzz_world`) | nightly under ASan+UBSan; local seeded |
| 3 | The coverage union + the floors | Which kernel lines did NO asset execute, and is that set only shrinking? | What an executed line established (coverage is an accounting) | `scripts/coverage_union.sh`, `scripts/check_coverage_floor.sh`, `tests/coverage_floors.txt` | push (linux, gcc-14) + nightly table |
| 4 | Sanitizers, UBSan strict, ASan strict | Any UB, any leak, any overflow on the exercised paths? | The unexercised paths (rung 3 counts them) | static-analysis.yml gates 3–5 | push |
| 5 | Static analysis (cppcheck, clang-tidy curated, `-Werror`) | Do the analyzers find a defect shape? | Semantics; anything outside the analyzers' rules | static-analysis.yml gates 1–2, strict-warnings job | push |
| 6 | The golden tours | Does a real application's byte output stay pinned, per platform? | Why it changed; platform goldens a runner never confirmed | `examples/*.expected` (`make check-examples`) | push (X11 under Xvfb; win32 and cocoa on their own runners) |
| 7 | The doc gates + the census | Do the documents' claims equal the artifacts' facts? | Anything no document claims | `scripts/check_*.sh` (docs.yml), `check_doc_freshness.sh` | push |
| 8 | Fault injection (the fault battery) | When an allocation fails mid-operation, is the refusal total — state unchanged, nothing leaked? | Slow to add per scenario; an injected failure is one failure shape | registered — ADR-0121's Known issues | (registered) nightly under ASan |
| 9 | Coverage-guided fuzzing | What conjunctions lie beyond uniform draws? | Needs a corpus and a compiler the local sandbox lacks | the harness's `LLVMFuzzerTestOneInput` entry ships; no runner is wired | unwired — see below |
| 10 | Model checking (CBMC/Kani class) | Are the properties proven for bounded inputs? | Unbounded inputs; the model's assumptions | registered, default-refused | none |

**The unwired rung (9)**: the campaign harness keeps ADR-0090's dual driver — a
libFuzzer entry beside the standalone one — and no workflow runs the former. The
rule that keeps it unwired is ADR-0101's: a campaign unverifiable locally is
unfalsifiable locally (the sandbox has no clang). Its entry condition is either a
local clang or a replay mode that turns a CI artifact into a standalone input;
until then the entry is a promise, registered, not a claim.

**The refused rung (10)**: the kernel's laws are already pinned by rungs 0–2 and
bounded proofs of a heap-heavy ledger cost more per function than the campaign's
twin oracle found in all of ADR-0101–0120. Default refused; reopened by a
campaign failure the battery cannot reproduce, or by a security-sensitive consumer.

## The norms (what a verification asset must be)

1. **One witness per claim.** A kernel claim is verified by a named law, a named
   mutant, a named invariant, a golden or a gate. A claim with no witness is prose.
2. **The instrument must be able to say no.** Every new law is shown failing
   against a mutant that names it (rung 1). A test that cannot fail is a comment.
3. **Unproductive mutants are not paid for.** A mutant that survives as trivially
   equivalent is removed and registered — never papered over with a
   change-detector test (Google's mutation program: such tests "cause brittle
   tests and false alarms"). M34 is the registered example.
4. **A fix carries its reproducer.** A defect fix lands with the law or golden
   that failed without it (LLVM: "Developers are required to create test cases
   for any bugs fixed"; SQLite: a bug "is not considered fixed until new test
   cases that would exhibit the bug have been added").
5. **Negative tests are first-class.** Refusals are laws (the malformed archive,
   the bad color, the absent object), not comments in the refused path.
6. **Hermetic, deterministic, seeded.** No wall clock, no network, no unseeded
   randomness; every random draw prints its seed on failure. The campaign, the
   union and the tours are byte-reproducible — the master law's discipline.
7. **Coverage is an accounting.** The union is measured, the floors only turn
   down, every never-executed line has a ledger row. No percentages anywhere.
8. **The self-description is machine-paired.** A count is written once, in the
   census; comments and workflow names point at the census instead of restating
   numbers (nightly.yml described a "six-mutation baseline" two campaigns late).
9. **A gate's tier follows its measured cost, not its founding premise.** The
   mutation baseline was filed as "minutes" in nightly.yml and measured at ten
   seconds; it moved to the push gate the day it was measured.
10. **Every rung states what it does not prove.** Twin agreement is not
    correctness; an executed line is not an established claim; a proof's
    assumptions are the part that still touches reality (seL4 publishes its own).

## The census (machine-paired by check 8 — edit the artifact, then this table)

| Quantity | Count | Artifact |
|---|---|---|
| Laws (`LAW(` in the battery) | 236 | `tests/test_world.c` |
| Mutants (`M` lines in the baseline) | 33 | `scripts/mutation_baseline.sh` |
| Campaign ops (`case` arms of the op switch) | 22 | `tests/fuzz_world.c` |
| Campaign invariants (`I` entries of the header) | 12 | `tests/fuzz_world.c` |
| Coverage floors (never-executed lines, the sum) | 63 | `tests/coverage_floors.txt` |

`scripts/check_doc_freshness.sh` check 8 pairs each row with its artifact; the
law row is also paired by check 7 everywhere the live docs say "N-law battery".

## The coverage ledger — every never-executed line, accounted

Measured 2026-12-30 (gcc 14, the union of battery + campaign seed 12648430 ×
20,000 + world_counter/world_pixels/world_session/board). The union was 246 lines
before this leg's 33 laws; it is the census number now. The remainder by category:

| Category | Lines | Where | Verdict |
|---|---|---|---|
| Allocation-failure arms | 54 | world.c 225–226, 280–281, 391–394, 420–421, 509, 677–680, 711–714; restore.c 198–205, 422–429 (the rollback); present.c 133–139, 486–487, 977–979; settle.c 106–107, 132–133, 345–346; protocol.c 85, 128; raster.c 315, 872; core.c 84, 86 (the buffer's `abort()`) | **the fault battery's territory (registered in ADR-0121)** |
| Defense in depth (no public path reaches them) | 6 | world.c 259–261 (`world__prov`'s no-world arm), 900 (the fold guard's spent-turn arm), 1002–1003 (the mint resync's epoch arm) | kept for the analyzers; stated; not owed a law |
| I/O per-call failure arms | 1 | raster.c 856 (the BMP header's `fwrite` — stdio buffers 54 bytes, the failure surfaces at `fclose`, L5.38) | the honest degrade is covered; the arm is unreachable without an unbuffered stream |
| Same-name protocol tie | 1 | core.c 582 (`cpprow_cmp`'s open-seq arm: two protocols sharing a name) | a law when the protocol face allows it; today no test opens twins by name |
| Absent-object `world_fields` | 1 | world.c 533 | the next law batch |

The ratchet: a new never-executed line is a RED `make check-coverage` until a law
covers it or the floor is raised BY HAND with a row here.

## Layout charter (where verification assets live)

| Asset class | Location | Governed by | CI consumer |
|---|---|---|---|
| The law battery | `tests/test_world.c` | `Makefile` + `CMakeLists.txt` (sync gate: `make check-build-sync`) | ci.yml all three jobs — the CI suite list is the single file `tests/MANIFEST` (ADR-0061a) |
| The golden byte-compare (tour) | `examples/*.expected` | ADR-0097's tour contract | ci.yml cmake job + `make check-examples` |
| Differential master gate | `instruments/intentflow/baseline/` vs `instruments/intentflow/derivation/` | ADR-0026 Decision 4 — extend, never alter | ci.yml cmake job |
| Golden byte-compare (client) | `instruments/intentflow/derivation/client/tests/golden/*.golden` | ADR-0028 R3 | ci.yml cmake job (`cmp`) |
| Measurement data (E-series) | `instruments/intentflow/observations/e-series/` | ADR-0028 F12 runbook gate | ci.yml (the e-series account gate) |
| Mutation baseline | `scripts/mutation_baseline.sh` — one-line mutants across the kernel's files, M1–M33 (the census pairs the count) | ADR-0061 P2c; the push tier since ADR-0121 | push (ci.yml linux job) + local |
| Coverage union + floors | `scripts/coverage_union.sh`, `scripts/check_coverage_floor.sh`, `tests/coverage_floors.txt` | ADR-0121 | push (ci.yml linux job, gcc-14) + nightly table |
| The campaign | `tests/fuzz_world.c` | ADR-0090/0101/0116/0120 | nightly under ASan+UBSan (`ITERS=20000`), local seeded |
| Gate scripts (shell) | `scripts/check_*.sh`, `scripts/find_orphans.sh` | doc-organization.md Part IX | ci.yml + Docs workflow |

**The one rule**: a new verification asset lands in the row that matches its
class, and this table is updated in the same commit. A new gate script must be
wired into a workflow in the same commit it lands in (no orphan gates).

**The contraction record (ADR-0098)**: the 41 legacy suites, the 113-law tape
battery and bench, the legacy fuzz harness, the completeness corpus test, and the
Xvfb window smokes retired with the legacy line they verified — archived at tag
`legacy-band-kernel-2026-12-28`.

## The mutation baseline (ADR-0061 P2c; push tier)

```bash
bash scripts/mutation_baseline.sh
```

One-line mutants across the kernel's files — operator replace, boundary flip,
constant offset, guard neutered, dropped clamp, dropped clock, compare dropped —
each naming the line it mutates and the ADR that registered it. The battery must
kill each (nonzero exit or a failed law). The script restores the pristine source
after every mutant (cmp-verified) and reports the killed/survived split; the
counts live in the census. A survivor is a registered KNOWN GAP, printed in the
summary — never hidden; an unproductive survivor is removed (norm 3).

## Coverage route (ADR-0061 P1b; the union and the ratchet since ADR-0121)

```bash
make coverage            # the union: battery + campaign (fixed seed) + the stdout tours
make check-coverage      # the ratchet against tests/coverage_floors.txt
scripts/coverage_union.sh --list   # every never-executed line with its text
```

Compiles every stdout asset with `--coverage`, runs the union, prints the
per-file never-executed table. **No threshold exists; a floor does**:
`tests/coverage_floors.txt` holds the maximum never-executed lines per kernel
source, and the gate is RED above it (new unexercised lines) and below it (a stale
floor: `scripts/check_coverage_floor.sh --update` lowers it; the script never
raises one). The Inozemtseva & Holmes (ICSE 2014) stance stands — line coverage
is a necessary signal, not a sufficiency quota — and the floors add the half
ADR-0061 left open: the unexercised set becomes a number with a history.

## The campaign (ADR-0101; vocabulary ADR-0109, ADR-0116, ADR-0120, ADR-0121)

```bash
make fuzz_world                 # 20,000 iterations, the default seed
make fuzz_world SEED=n ITERS=n  # any seed; a failure prints it
```

The standalone splitmix64 walk — bounded, seeded, reproducible. The twin-session
oracle (I5) and the invariants run under sanitizers nightly; any failure is a
RED nightly with the failing seed in the log. The vocabulary spans the ledger's
kinds, the world session (K1–K4: create/act/erase, the turn across ops including
its buffered erase, settle, affordances — I10/I11), the derive chain (I12), the
protocol-handle machinery (I9), the round-trip oracle (I8) and the twin render
(I7). NOT in tests/MANIFEST by design: the manifest is the per-push assertion
battery; the campaign is a nightly trend gate. The libFuzzer entry is the
ladder's unwired rung.

## The fault battery (registered — ADR-0121)

SQLite's OOM protocol is the design: an instrumented allocator "rigged to fail
after a certain number of allocations", a loop that moves the time-to-failure
forward until the operation runs clean, run twice — fail-once and fail-always.
The laws it owes: a refused operation leaves the world byte-identical; the mint
is not spent by a failed create; a restore that fails mid-replay rolls back to
exactly its start; nothing leaks on any failure path (ASan decides). It is not in
the tree yet; the ledger's 54 lines are its opening inventory.

## PRNG and seed protocol

**Registered fact**: the shipping tree contains **zero libc `rand()`/`srand()`
calls**. The randomized sites (measured 2026-12-28):

| Site | Seed | Governs |
|---|---|---|
| `instruments/intentflow/baseline/app/e2_engineering_leg.c` | `0x9E3779B97F4A7C15` | E2 leg — **frozen**: published numbers are recomputable on this seed (ADR-0025) |
| `instruments/intentflow/baseline/tests/test_slice_property.c` | `0x243F6A8885A308D3` | **frozen** with the slice differential contract |
| `tests/fuzz_world.c` (the standalone driver) | 12648430 | the campaign's default walk; the union uses the same seed and budget |

The world battery and tours are deterministic by contract (the master law) —
identical scripts produce identical canonical dumps, wall time excluded.

## The measured baseline (2026-12-30, measured, not asserted)

| Quantity | Value | Reproduce |
|---|---|---|
| The 236-law battery | ~0.1 s | `make test_world` |
| The mutation baseline | ~10 s (the census pairs the mutant count) | `bash scripts/mutation_baseline.sh` |
| The fuzz campaign (20k iterations) | ~2 s | `make fuzz_world` |
| The coverage union (cold build + run) | ~22 s | `make coverage` |
| The tour | ~0.05 s | `./build/world_counter` |
| The tour golden check | ~0.1 s | `make check-examples` |
| Full local gate route | < 2 s | `make clean && make test check-examples check-build-sync` |
| Instruments suites (both tracks) | ~2 s | `ctest --test-dir build` |

The push gate stays seconds-fast; the union (rung 3) is the one slow member and
runs on one platform.

## The evidence base (the survey, 2026-12-30 — open sources, fetched)

Each row is a source the second edition read; "what it established" is the claim
this charter takes from it. Sources that could not be fetched are listed apart.

| Source | What it established here |
|---|---|
| SQLite, "How SQLite Is Tested" (sqlite.org/testing.html) | test code at 590× the core; "100% branch test coverage" (gcov -b) and 100% MC/DC; every branch instruction flipped; a bug "is not considered fixed until new test cases that would exhibit the bug have been added"; the OOM protocol (the fault battery's design) and I/O error injection by a rigged VFS |
| LLVM Testing Guide + Developer Policy | regression tests "containing just enough code to reproduce the problem"; "Developers are required to create test cases for any bugs fixed and any new features added"; "Include negative tests"; reduce with llvm-reduce; "Don't produce output the test doesn't check" |
| Linux kernel dev-tools index, KUnit FAQ, KCOV, fault-injection, syzkaller | unit vs integration frameworks; "KCOV collects and exposes kernel code coverage information in a form suitable for coverage-guided fuzzing"; failslab "injects slab allocation failures"; syzkaller is "an unsupervised coverage-guided kernel fuzzer" |
| PostgreSQL regression tests + coverage | `--enable-coverage`; "You can run several different tests before making the coverage report; the execution counts will accumulate" — the union's precedent |
| Software Engineering at Google, ch. 11 | test sizes and hermeticity; the Beyoncé rule; "Code coverage only measures that a line was invoked, not what happened as a result"; a bar "becomes a ceiling rather than a floor"; flaky tests: "rerunning a test is only delaying the need to address the root cause" |
| Petrovic et al., "Practical Mutation Testing at Scale: A View from Google" (arXiv 2102.11378) | "Mutants are only generated for lines that are changed"; the unproductive mutant (85% → 89% productive after heuristics); tests for them "cause brittle tests and false alarms"; survivors surfaced at review |
| libFuzzer docs; OSS-Fuzz | "an in-process, coverage-guided, evolutionary fuzzing engine"; a target "must be as deterministic as possible"; `-merge=1` corpus minimization; OSS-Fuzz "helped identify and fix over 10,000 vulnerabilities and 36,000 bugs across 1,000 projects" (Aug 2023) |
| Rust Fuzz Book; Kani | fuzzing in CI as "a smoke test"; "Kani will either prove the property, disprove the property (with a counterexample), or may run out of resources" |
| OpenSSL test/README.md | subset runs (`make TESTS='test_rsa test_dsa' test`), verbosity on failure |
| AWS CBMC starter kit | CBMC "will explore all possible paths through your code on all possible inputs" but "is a bounded model checker" |
| Barr, Harman, McMinn, Shahbaz & Yoo, "The Oracle Problem in Software Testing: A Survey", IEEE TSE 41(5), 2015 | a test oracle is "a predicate that determines whether a given test activity sequence is an acceptable behaviour of the SUT or not"; oracles "cannot, in general, be both sound and complete"; the human oracle cost problem |
| Chen, Cheung & Yiu, "Metamorphic Testing: A New Approach for Generating Next Test Cases", 1998 (arXiv 2002.12543) | relations that "need not depend on complicated theories" to generate the next test cases; the twin oracles' ancestry |
| G. Reeves, "What really happened on Mars?" (1997) | "Our before launch testing was limited to the 'best case' ... We did not expect nor test the 'better than we could have ever imagined' case." |
| seL4, "What the Proofs Assume" + CAVEATS.md | "Assumptions are not limitations or problems ... an exhaustive list of assumptions ... massively reduced [the work] ... to a number of small, specific, and easy to understand pieces"; "Mathematical proof is proof as long as it talks about formal concepts. It is when assumptions connect to reality where things may still fail." |
| CompCert (compcert.org); TLA+ (Lamport) | a "machine-checked proof that the generated executable code behaves exactly as prescribed by the semantics of the source program"; TLA+ "useful for eliminating fundamental design errors, which are hard to find and expensive to correct in code" |
| Registered by ADR-0061 (fetched 2026-12-11/12, not re-fetched) | EWD249 (Dijkstra: testing shows the presence of bugs, never their absence); Claessen & Hughes ICFP 2000 (QuickCheck); Segura et al. TSE 2016; Inozemtseva & Holmes ICSE 2014; Just et al. FSE 2014; Kintis et al. 2018; Yoo & Harman STVR 2012 |

**Not fetched today — registered, not used as evidence**: the Therac-25 paper
(Leveson & Turner 1993) and the Ariane 5 inquiry report (paywalled or scan-only
from this sandbox), Knight's "Classic Mistakes in Test-Bed Use", McKeeman's
differential testing paper. The history row rests on the Pathfinder account and
seL4's pages, which were read.

## Platform confirmation (ADR-0115's registered debt, tracked)

- windows: the battery and the win32 tour run green on the windows runner (CI).
- X11: the golden is byte-identical under Xvfb, locally and in CI.
- cocoa: the macOS job moved to `macos-latest` after `macos-13` was retired
  (c9c8436); its golden waits on that runner's first completed run.
