# Planex Testing Reference — the verification layout charter

> **Status**: normative reference (ADR-0061 Phase 1). This file is the
> single page that answers "where do tests live, how do gates run,
> and what the PRNG/coverage/seed conventions are." Every claim here
> is machine-checkable by the commands given alongside it.

## Layout charter (where verification assets live)

| Asset class | Location | Governed by | CI consumer |
|---|---|---|---|
| Core + integration suites | `tests/*.c` (16 executables, each with its own `main`) | `Makefile` + `CMakeLists.txt` (sync gate: `make check-build-sync`) | ci.yml both jobs |
| Band-law battery (108 laws) | `tests/tape_tests.c` → `make tape-battery` | ADR-0056 retirement discipline | ci.yml make job |
| Differential master gate | `slice/` (frozen intent-flow) vs `v5/` (promoted if5_) | ADR-0026 Decision 4 — *extend, never alter* | ci.yml cmake job |
| Golden byte-compare | `v5/client/tests/golden/*.golden` | ADR-0028 R3 | ci.yml cmake job (`cmp`) |
| Measurement data (E-series) | `measurements/e-series/` | ADR-0028 F12 runbook gate | ci.yml make job |
| Gate scripts (shell) | `scripts/check_*.sh`, `scripts/find_orphans.sh` | doc-organization.md Part IX | ci.yml + Docs workflow |

**The one rule**: a new verification asset lands in the row that
matches its class, and this table is updated in the same commit. A
new gate script must be wired into a workflow in the same commit it
lands in (no orphan gates).

## The measured baseline (2026-12-12, measured, not asserted)

| Quantity | Value | Reproduce |
|---|---|---|
| Root suites full run | 0.19 s | `make BACKEND=headless test test_ortho …` (all 13) |
| 108-law battery (compiled) | 1.15 s | `make BACKEND=headless tape-battery` |
| Full local gate route | 3.7 s | `make BACKEND=headless clean && make BACKEND=headless examples test check-examples tape-battery` |
| Test:src LOC ratio | 2.9 : 1 | `wc -l src/*.c` vs `wc -l tests/*.c` |

These numbers are the argument against any "tests are slow" gate-cut
proposal: the entire root battery costs under four seconds.

## PRNG and seed protocol (PX_TEST_SEED)

**Registered fact**: the tree contains **zero libc `rand()`/`srand()`
calls**. Every randomized suite uses its own `xorshift64` state with
a hardcoded seed. The sites (measured 2026-12-12):

| Site | Seed | Governs |
|---|---|---|
| `tests/test_forms_scan.c` | `0x9E3779B97F4A7C15` | S6 randomized equivalence (200 graphs) |
| `tests/test_tape_bench.c` | `0x9E3779B97F4A7C15` | anchor probes |
| `tests/tape_tests.c` | `20261208` | law-battery fuzz cases |
| `slice/app/e2_engineering_leg.c` | `0x9E3779B97F4A7C15` | E2 leg — **frozen**: published numbers are recomputable on this seed (ADR-0025) |
| `slice/tests/test_slice_property.c` | `0x243F6A8885A308D3` | **frozen** with the slice differential contract |
| `v5/tests/test_v5_structure.c` | local `prng()` | **frozen** with the v5 promotion contract |

**Protocol** (ADR-0061 Phase 1):

1. **Frozen sites stay frozen.** The slice/v5/e2 seeds are part of
   published, recomputable measurement contracts (the differential
   master gate). They are exempt from override — changing them is a
   measurement-protocol change requiring its own ADR.
2. **Root suites honor `PX_TEST_SEED`.** The three root-suite sites
   read the environment variable at startup: default = the historical
   hardcoded seed (bit-identical behavior when unset), override = the
   given value for exploratory runs. A failing run prints the seed it
   used, so the failure replays with `PX_TEST_SEED=<printed>`.

The exemption split is deliberate and honest: uniform seeding across
the differential arms would *change* frozen published numbers, which
the zero-diff constraint (ADR-0061) forbids.

## Statement coverage (measure-first, no quota)

`make coverage` compiles the root suite battery with
`--coverage`, runs it, and prints per-file line coverage of the
shipping core (`src/`). **There is no threshold and there will not be
one** (the Inozemtseva-Holmes ICSE 2014 stance registered in
ADR-0061: coverage is a necessary signal, not a sufficiency quota).
The gate-relevant use is trend: a change that *drops* core coverage
owes an explanation in its commit message.

First baseline (2026-12-12, measured on this checkout with
`make BACKEND=headless coverage` — gcc 14.2 gcov, root suites only,
release differential arms not in this measurement):

| File | Line coverage | Executable lines | Note |
|---|---|---|---|
| src/tape_kernel.c | 92.67% | 546 | the shipping kernel |
| src/planex_surface.c | 86.60% | 1492 | the v0.9 API surface port |
| src/a11y.c | 87.00% | 100 | |
| src/a11y_bridge_atspi.c | 100.00% | 7 | query-side contract |
| src/actor.c | 66.67% | 18 | |
| src/breakdown.c | 38.98% | 59 | research-leg API, suite-light |
| src/fb.c | 80.65% | 186 | |
| src/font.c | 75.00% | 4 | bitmap font (tiny) |
| src/font_ttf.c | 8.58% | 268 | **known gap**: FreeType path — root suites exercise the bitmap face; TTF loading has no suite (registered, not hidden) |
| src/headless.c | 20.31% | 128 | backend init path, partially exercised |
| src/app.c | 0.00% | 255 | **known gap**: the backend-abstracted event loop — root suites drive frames directly; the `app.c` pump has no root-suite coverage (registered) |

The two "known gap" rows are the honest headline of this first
measurement: the *kernel* and *API surface* are well covered
(92.7%/86.6%), while the *backend pump* (`app.c`) and the *TTF font
path* (`font_ttf.c`) are effectively unexercised by the root battery
— they are exercised by windowed demos (which the CI runs as
check-examples on the make track). This is exactly the
necessary-not-sufficient story: coverage names the untested
territory instead of asserting quality.

## Sanitizer matrix (registered posture)

| Sanitizer | Status | Where |
|---|---|---|
| UBSan (strict, `-fno-sanitize-recover`) | ACTIVE | `.github/workflows/static-analysis.yml` Gate 3 |
| ASan | Phase 2 (ADR-0061) | planned: static-analysis.yml sibling job |
| MSan | not adopted (C codebase, gcov/gcc toolchain; ASan+UBSan cover the address/UB class) | — |

## Mutation baseline (Phase 2, ADR-0061)

Five hand-written mutants of `src/tape_kernel.c` (boundary flip,
constant offset, operator replacement, early return, dropped clamp),
each run against the 108-law battery. Registration: killed mutants /
total, with any survivor registered as a known gap in this file.
Results land here when Phase 2 executes.
