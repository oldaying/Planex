# Testing

## Quick Start

```bash
cmake -B build
cmake --build build --config Release
./build/test_world        # the 203-law battery
./build/world_counter     # the canonical tour
```

Or the make track:

```bash
make test                # the battery
make check-examples      # the tour vs its committed golden
```

## The 203-law battery (`tests/test_world.c`)

One law test per kernel claim, printing `ALL LAWS VERIFIED`. The battery covers every law group: tick identity (L1), ledger/cursor/fold/undo semantics (L2), behavior sampling and commit (L3), the trace readout (L4), the typed tree and canonical serialization (L5), commands and machine folds (L6), the commitment protocol (L7), and the constants/budget ladder (L8) — plus the world session since v0.19.0 ([ADR-0114](docs/decisions/proposed/ADR-0114-the-world-session.md)): the mint and the fold (K1), the turn's transaction discipline (K2), settlement's at-most-once/cutoff/cycle laws (K3), the vocabulary's gate enforcement (K4), and the projection's resolution laws (K5, ADR-0117: the object node presents the world's fields at the revision; a turn in flight moves the projection; an erased object leaves the frame) — plus the master law: identical scripts produce identical canonical dumps (wall time excluded by contract).

## The golden (`examples/world_counter.expected`)

The tour runs in CI and its output (timestamps and addresses normalized) is diffed against the committed golden — any drift fails the push.

## The instruments' suites (the research arm)

```bash
cmake --build build --config Release
./build/test_slice_calibration && ./build/test_slice_property    # the frozen slice (ADR-0025)
./build/e2_engineering_leg                                        # the self-judging E2 harness
./build/test_v5_calibration && ./build/test_v5_property && ./build/test_v5_cut \
  && ./build/test_v5_seats && ./build/test_v5_differential        # the derivation + master gate (ADR-0026)
./build/test_v5c_render && ./build/test_v5c_hit && ./build/test_v5c_persist  # the client (ADR-0028)
./build/if5c_calc && cmp build/if5c_calc_session.bmp \
  instruments/intentflow/derivation/client/tests/golden/if5c_calc.golden      # the calculator goldens
```

## Sanitizers and static analysis

```bash
make clean && make CFLAGS_EXTRA="-fsanitize=address,undefined -fno-sanitize-recover=all" test
make check-build-sync     # both build systems agree with the tree
```

CI runs the full analyzer tier on every push (cppcheck, clang-tidy curated set, UBSan/ASan strict, the NDEBUG probe) — see [`.github/workflows/static-analysis.yml`](.github/workflows/static-analysis.yml).

## Nightly slow gates

```bash
bash scripts/mutation_baseline.sh   # twenty one-line mutants across the kernel's files — must stay 20/20 killed
make coverage                       # the measure-first line-coverage table (no threshold)
```

## The verification layout charter

The normative reference — where every verification asset lives, the PRNG/seed protocol, and the gate census — is [docs/reference/testing.md](docs/reference/testing.md).
