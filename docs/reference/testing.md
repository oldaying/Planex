# Planex Testing Reference — the verification layout charter (second edition)

> **Applies to**: v0.27.0 — the world kernel's verification layout; the census is checked against the battery and the header by `scripts/check_doc_freshness.sh`.

> **Status**: normative reference (ADR-0061 Phase 1 laid it out; the second edition
> is ADR-0121's census and ADR-0122's fault battery). This file answers "how is a claim verified, where does each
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
| 1 | The mutation baseline | Can the batteries SAY NO? Each hand-picked one-line fault must be killed, by the law battery or by the fault battery | Nothing about lines no mutant names | `scripts/mutation_baseline.sh` | push (linux) — measured in seconds for the whole baseline (the census pairs the count), so it is a per-push verdict, not a nightly trend |
| 2 | The fuzz campaign | Under arbitrary interleavings of its vocabulary, do the twins agree and the twelve invariants hold? | Correctness: twin agreement is determinism, not truth; the vocabulary bounds the states | `tests/fuzz_world.c` (`make fuzz_world`) | nightly under ASan+UBSan; local seeded |
| 3 | The coverage union + the floors | Which kernel lines did NO asset execute, and is that set only shrinking? | What an executed line established (coverage is an accounting) | `scripts/coverage_union.sh`, `scripts/check_coverage_floor.sh`, `tests/coverage_floors.txt` | push (linux, gcc-14) + nightly table |
| 4 | Sanitizers, UBSan strict, ASan strict | Any UB, any leak, any overflow on the exercised paths? | The unexercised paths (rung 3 counts them) | static-analysis.yml gates 3–5 | push |
| 5 | Static analysis (cppcheck, clang-tidy curated, `-Werror`) | Do the analyzers find a defect shape? | Semantics; anything outside the analyzers' rules | static-analysis.yml gates 1–2, strict-warnings job | push |
| 6 | The golden tours | Does a real application's byte output stay pinned, per platform? | Why it changed; platform goldens a runner never confirmed | `examples/*.expected` (`make check-examples`) | push (X11 under Xvfb; win32 and cocoa on their own runners) |
| 7 | The doc gates + the census | Do the documents' claims equal the artifacts' facts? | Anything no document claims | `scripts/check_*.sh` (docs.yml), `check_doc_freshness.sh` | push |
| 8 | Fault injection (the fault battery) | When the allocator refuses mid-operation, is the refusal total — state unchanged, nothing leaked, no read half-answered? | Only the three seamed calls (`malloc`/`calloc`/`realloc`): a failure of stdio, of the OS, of the stack, or inside an un-seamed library call is not this rung's; an injected failure is one failure shape | `tests/fault_world.c` (`make fault_world`) | push (linux, under ASan+UBSan) + the union |
| 9 | Coverage-guided fuzzing | What conjunctions lie beyond uniform draws? | Needs a corpus and a compiler the reference toolchain lacks | the harness's `LLVMFuzzerTestOneInput` entry ships; no runner is wired | unwired — see below |
| 10 | Model checking (CBMC/Kani class) | Are the properties proven for bounded inputs? | Unbounded inputs; the model's assumptions | registered, default-refused | none |

**The unwired rung (9)**: the campaign harness keeps ADR-0090's dual driver — a
libFuzzer entry beside the standalone one — and no workflow runs the former. The
rule that keeps it unwired is ADR-0101's: a campaign unverifiable locally is
unfalsifiable locally (the reference toolchain has no clang). Its entry condition is either a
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
   tests and false alarms"). M34 and M43 are the registered examples.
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
11. **Every refusal path is a scenario, not a comment.** An allocation arm the
    instruments never walk is a design claim nobody has checked (SQLite's OOM
    protocol: a rigged allocator and a loop that moves the time-to-failure
    forward until the operation runs clean). The fault battery found comments
    promising what the code did not keep — a "next settle re-derives" that
    nothing made true; a registry-after-commit that answered NULL with an open
    promise left in history.
12. **A law asserts its own title.** The mutant survives when the assertion is
    weaker than the claim (K2.19b said "the ledger gains the erase entry" and
    checked a length; once a refused read also answered "absent", an erase
    buffered as a malformed act passed it). Read the title back into the check.

## The census (machine-paired by check 8 — edit the artifact, then this table)

| Quantity | Count | Artifact |
|---|---|---|
| Laws (`LAW(` in the battery) | 315 | `tests/test_world.c` |
| Mutants (`M` lines in the baseline) | 58 | `scripts/mutation_baseline.sh` |
| Campaign ops (`case` arms of the op switch) | 24 | `tests/fuzz_world.c` |
| Campaign invariants (`I` entries of the header) | 16 | `tests/fuzz_world.c` |
| Coverage floors (never-executed lines, the sum) | 18 | `tests/coverage_floors.txt` |
| Fault laws (`LAW(` in the fault battery) | 48 | `tests/fault_world.c` |
| Fault scenarios (`{"` rows of the SCENARIOS table) | 32 | `tests/fault_world.c` |
| Public functions (declaration lines in the public header) | 106 | `include/planex/world.h` |

`scripts/check_doc_freshness.sh` check 8 pairs each row with its artifact; the
law row and the function row are also paired by check 7 everywhere the live
docs say "N-law" / "N laws" / "~N functions", and check 7 refuses a public
declaration the API reference does not name.

## The coverage ledger — every never-executed line, accounted

Measured 2026-12-30 (gcc 14, the union of battery + campaign seed 12648430 ×
20,000 + world_counter/world_pixels/world_session/board + the fault battery,
against one seamed object set). The union was 246 lines before ADR-0121's 33
laws, 63 after them, 13 after ADR-0122's fault battery, 14 after ADR-0123's
semantics channel, 16 after ADR-0126's text positions, and 18 after
ADR-0127's text engine (raster.c's two engine-path totality guards, one
formerly under the size-overflow floor); it is the census number now. Every allocation-failure arm in the kernel executes. The remainder:

| Category | Lines | Where | Verdict |
|---|---|---|---|
| Defense in depth (no path reaches them) | 9 | core.c 628 (the checkpoint comparator's equality arm — two rows with one name AND one open seq cannot exist; a total order is qsort's contract); world.c 180 (`apply_entry`'s fallthrough — a `world.*` kind that is neither create, act nor erase; no such kind is written), 273–275 (`world__prov`'s no-world arm), 976 (the fold guard's spent-turn arm), 1078–1079 (the mint resync's epoch arm — the resync runs before any fold) | kept for the analyzers and the contracts; stated; not owed a law |
| Grammar-bound guard | 3 | restore.c 198–200 (`i >= njust`: the count is commas + 1 and the fill is one item per comma — they cannot disagree; the guard makes the bound explicit where the analyzer cannot prove it from the grammar) | kept for the analyzer's bound proof |
| Platform guard | 1 | raster.c 315 (the size overflow: `(size_t)width > SIZE_MAX / 4 / height` cannot hold for int dimensions on a 64-bit `size_t`; it can on a 32-bit one) | reachable on a 32-bit build; unreachable here |
| Defense in depth (no path reaches them) | 1 | semantics.c 105 (the parent lookup's not-found arm — a node's parent precedes it in the flat frame and ghosts leave with their subtrees, so bsearch cannot miss; ADR-0123) | registered, floor'd |
| Defense in depth (no path reaches them) | 2 | textpos.c 267, 283 (the two walks' post-loop returns: every path inside `cluster_next`/`cluster_prev`'s loop returns — the guards are the functions' total shape, kept deliberately; ADR-0126) | registered, floor'd |
| I/O per-call arm | 1 | raster.c 856 (the BMP header's `fwrite` — stdio buffers 54 bytes, the failure surfaces at `fclose`, L5.38; the ROW arm is reached by L5.38b with a past-buffer bitmap) | the honest degrade is covered; the arm is unreachable without an unbuffered stream |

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
| Mutation baseline | `scripts/mutation_baseline.sh` — one-line mutants across the kernel's files, M1–M42 (M34 and M43 removed as unproductive; the census pairs the count) | ADR-0061 P2c; the push tier since ADR-0121; killed by either battery since ADR-0122 | push (ci.yml linux job) + local |
| Coverage union + floors | `scripts/coverage_union.sh`, `scripts/check_coverage_floor.sh`, `tests/coverage_floors.txt` | ADR-0121 | push (ci.yml linux job, gcc-14) + nightly table |
| The fault battery | `tests/fault_world.c` (the seam: `-Dmalloc=fault_malloc …` on the kernel objects); `tests/alloc_passthrough.c` is the union's pass-through | ADR-0122 | push (ci.yml linux job, ASan+UBSan) + the union + local |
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
make coverage            # the union: battery + campaign (fixed seed) + the stdout tours + the fault battery
make check-coverage      # the ratchet against tests/coverage_floors.txt
scripts/coverage_union.sh --list   # every never-executed line with its text
```

Compiles every stdout asset with `--coverage` — the kernel objects carry the
allocation seam so the fault battery's counts and every other asset's share ONE
object set (two builds of one source have different control-flow graphs and
gcov refuses to merge them) — runs the union, prints the per-file never-executed
table. **No threshold exists; a floor does**:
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

## The fault battery (ADR-0122 — rung 8, wired)

```bash
make fault_world        # the whole battery, plain
make fault_world CFLAGS_EXTRA="-fsanitize=address,undefined -fno-sanitize-recover=all"   # as the push gate runs it
FAULT_TRACE=1 ./build/fault_world   # the instrument's own diagnostic: LeakSanitizer after every run
```

SQLite's OOM protocol is the design: an allocator "rigged to fail after a
certain number of allocations", a loop that moves the time-to-failure forward
until the operation runs clean, run twice — fail-once and fail-always. The
seam is the preprocessor's: the kernel objects are compiled a second time with
`-Dmalloc=fault_malloc -Dcalloc=fault_calloc -Drealloc=fault_realloc` (portable;
no linker `--wrap`); the battery defines those three names and counts. A
scenario is `{setup, op, post}`: setup runs with the allocator OFF, a dry run
of `op` sizes the loop (every allocation it makes is a time-to-failure the loop
must visit, from the FIRST allocation — SQLite's first iteration), and `post`
is one law evaluated over every run. What it established on the kernel:

- **The refusal is total.** A refused create spends no id; a refused act, erase
  or buffered act leaves the world byte-identical; a commit that meets a failure
  mid-flush lands NOTHING (the acts that had landed roll back) and the turn stays
  OPEN; a refused compaction folds nothing; a refused restore rolls back to
  exactly its start; a frame the ledger received under failure is whole.
- **No read is half an answer.** A reader answers the exact value or the refused
  shape (NULL / false / 0 — a refused read and an absent object look alike:
  the registered ambiguity, `world_each`'s twin); a commit whose conflict cannot
  be listed refuses like a conflict and the retry lists it.
- **The dependency table survives honestly.** A dependency the allocator refused
  to record leaves the derive dirty (F18, F18b) — the comment had promised it
  and nothing made it true.
- **Nothing leaks on any failure path.** ASan+LSan decides, per run.

What it does NOT prove: only the three seamed calls fail (a `strdup` of the
platform's own, stdio, the OS and the stack are not reached); one failure
shape (NULL from the allocator); and a refusal observed only through the
public face. The defects it found are the ADR's record.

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
| The law battery (the census pairs the count) | ~0.1 s | `make test_world` |
| The fault battery (the census pairs the scenario count) | < 1 s to run, plain and under ASan+UBSan | `make fault_world` |
| The mutation baseline (the census pairs the mutant count; both batteries per mutant) | ~15 s | `bash scripts/mutation_baseline.sh` |
| The fuzz campaign (20k iterations) | ~2 s | `make fuzz_world` |
| The coverage union (cold build + run) | ~30 s | `make coverage` |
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
on every route tried), Knight's "Classic Mistakes in Test-Bed Use", McKeeman's
differential testing paper. The history row rests on the Pathfinder account and
seL4's pages, which were read.

## Platform confirmation (ADR-0115's registered debt, tracked)

- windows: the battery and the win32 tour run green on the windows runner (CI).
- X11: the golden is byte-identical under Xvfb, locally and in CI.
- cocoa: the macOS job moved to `macos-latest` after `macos-13` was retired
  (c9c8436); its golden waits on that runner's first completed run.
