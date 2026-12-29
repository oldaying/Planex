# Planex Testing Reference — the verification layout charter

> **Status**: normative reference (ADR-0061 Phase 1; contracted to the world tree by ADR-0098). This file is the
> single page that answers "where do tests live, how do gates run,
> and what the PRNG/seed conventions are." Every claim here
> is machine-checkable by the commands given alongside it.

## Layout charter (where verification assets live)

| Asset class | Location | Governed by | CI consumer |
|---|---|---|---|
| The law battery | `tests/test_world.c` (200 laws, one per claim) | `Makefile` + `CMakeLists.txt` (sync gate: `make check-build-sync`) | ci.yml both jobs — **the CI suite list is the single file `tests/MANIFEST`** (ADR-0061a): the cmake job's run step and the windows job's `$tests` array are generated from it |
| The golden byte-compare (tour) | `examples/world_counter.expected` | ADR-0097's tour contract | ci.yml cmake job + `make check-examples` |
| Differential master gate | `instruments/intentflow/baseline/` (frozen intent-flow) vs `instruments/intentflow/derivation/` (promoted if5_) | ADR-0026 Decision 4 — *extend, never alter* | ci.yml cmake job |
| Golden byte-compare (client) | `instruments/intentflow/derivation/client/tests/golden/*.golden` | ADR-0028 R3 | ci.yml cmake job (`cmp`) |
| Measurement data (E-series) | `instruments/intentflow/observations/e-series/` | ADR-0028 F12 runbook gate | ci.yml (the e-series account gate) |
| Mutation baseline | `scripts/mutation_baseline.sh` — seventeen one-line mutants across the kernel's files (M1–M7 on `src/world/core.c`; M8+ joined leg by leg, M16/M17 at ADR-0114 on settle.c/world.c) | ADR-0061 P2c | nightly (must stay 20/20 killed) |
| Coverage snapshot | `make coverage` (gcov route over `src/world/`) | ADR-0061 P1b — measure-first, no threshold | nightly |
| Gate scripts (shell) | `scripts/check_*.sh`, `scripts/find_orphans.sh` | doc-organization.md Part IX | ci.yml + Docs workflow |

**The one rule**: a new verification asset lands in the row that
matches its class, and this table is updated in the same commit. A
new gate script must be wired into a workflow in the same commit it
lands in (no orphan gates).

**The contraction record (ADR-0098)**: the 41 legacy suites, the
113-law tape battery and bench, the fuzz harness, the completeness
corpus test, and the Xvfb window smokes retired with the legacy line
they verified — archived at tag `legacy-band-kernel-2026-12-28`. The
fuzzing SLOT stays reserved (ADR-0090); the world campaign is a
registered future leg.

## The measured baseline (2026-12-28, measured, not asserted)

| Quantity | Value | Reproduce |
|---|---|---|
| The 203-law battery | ~0.1 s | `make test_world` |
| The fuzz campaign (ADR-0101; vocabulary ADR-0109, ADR-0116, ADR-0120) | seconds (20k iters) | `make fuzz_world` — nightly with the sanitizer oracle; bounded, seeded, reproducible; 22 ops incl. the world session (K1–K4: create/act/erase, the turn across ops, settle, affordances — I10/I11) and the derive chain (I12, ADR-0120), the protocol-handle machinery (I9), the round-trip oracle (I8), and the twin determinism oracle (I5) |
| The tour | ~0.05 s | `./build/world_counter` |
| The tour golden check | ~0.1 s | `make check-examples` |
| Full local gate route | < 1 s | `make clean && make test check-examples check-build-sync` |
| Instruments suites (both tracks) | ~2 s | `ctest --test-dir build` (18 tests) |

These numbers are the argument against any "tests are slow" gate-cut
proposal: the entire shipping battery costs well under a second.

## PRNG and seed protocol

**Registered fact**: the shipping tree contains **zero libc `rand()`/`srand()`**
calls. The randomized sites (measured 2026-12-28):

| Site | Seed | Governs |
|---|---|---|
| `instruments/intentflow/baseline/app/e2_engineering_leg.c` | `0x9E3779B97F4A7C15` | E2 leg — **frozen**: published numbers are recomputable on this seed (ADR-0025) |
| `instruments/intentflow/baseline/tests/test_slice_property.c` | `0x243F6A8885A308D3` | **frozen** with the slice differential contract |

The world battery and tour are deterministic by contract (the master
law) — no PRNG at all: identical scripts produce identical canonical
dumps, wall time excluded.

## The seed helper

`include/planex/px_test_seed.h` retired with the legacy test surface
(ADR-0098). The instruments carry their own frozen seeds (table
above); the world tree needs none.

## Coverage route (ADR-0061 P1b)

```bash
make coverage
```

Compiles the battery with `--coverage`, runs it, prints the per-file
line-coverage table for `src/world/`. **No threshold exists by
registered design** — the Inozemtseva & Holmes (ICSE 2014) stance:
line coverage is a necessary signal, not a sufficiency quota. The
gate-relevant use is the nightly trend, printed into the run log.

## The mutation baseline (ADR-0061 P2c)

```bash
bash scripts/mutation_baseline.sh
```

Twenty one-line mutants across the kernel's files (M1–M7 on
`src/world/core.c`: operator replace, boundary flip, constant offset,
guard neuters, dropped clamp, the ledger's text-invariant guard;
M8/M9 on `src/world/protocol.c`: the split-refusal and the adopt
kind-check; M10/M12/M14 on `src/world/present.c`: the zero-extent
damage guard, the readout's cursor bound, the region cap; M11 on
`src/world/core.c`: the checkpoint certification's compare; M13/M15
on `src/world/raster.c`: the subtree cull and the synthesis lookup; M16/M17 on
`src/world/settle.c` + `src/world/world.c` (ADR-0114): the value-stamp clock
and the turn's base validation);
the 188-law battery must kill each (nonzero exit or a failed law).
The script restores the pristine source after every mutant
(cmp-verified) and reports `20 killed / 20 mutants`. A survivor is
a registered KNOWN GAP, printed in the summary — never hidden.
