# Planex Repository Map

> One page to read this repository's stratigraphy. Each top-level directory
> is a layer with its own era, responsibility, and exit condition. This
> repository is not one project — it is the complete stratigraphic record of a
> **falsification-driven research line**: paradigms evolve, old layers are not
> silently deleted — they are differential baselines, archive tags, and audit
> evidence, and every new layer proves itself against the old ones.

## One-line version

| What you want | Where |
| --- | --- |
| The shipping kernel (the world kernel, ADR-0097/0098/0099) | `src/world/` `include/planex/world.h` `tests/test_world.c` |
| The canonical tour / the pixel tour / the window tour | `examples/world_counter.c` `examples/world_pixels.c` `examples/world_window.c` |
| Theory docs, ADRs, concepts | `docs/` |
| Research measurement data (append-only) | `instruments/intentflow/observations/` |
| Quality scripts (auditors/checkers) | `scripts/` |
| ~~Legacy band-kernel line~~ (removed whole, ADR-0098) | ~~`src/act\|meaning\|present/` `planex.h` `tape_kernel.h`~~ (git tag `legacy-band-kernel-2026-12-28`) |
| ~~Tape-paradigm research line~~ (retired whole, ADR-0058) | ~~`conv/`~~ (git history at 2ccdc65) |
| Paradigm strata of eras past (frozen differential baselines, CI payload) | `instruments/intentflow/baseline/` `instruments/intentflow/derivation/` |

## Stratum table

| Directory | Paradigm | Era | Size | CI | Status |
| --- | --- | --- | --- | --- | --- |
| `src/world/` `include/planex/world.h` `tests/test_world.c` | **The world kernel (ADR-0097, named Acta through v0.19.0; renamed at ADR-0115): eight laws as the whole face; state ≡ fold over an attested ledger; the raster pixel channel since ADR-0099; compaction since ADR-0100; restore since ADR-0103; the closure-aware guard since ADR-0104; adoption since ADR-0105; the damage box + region render since ADR-0106; the world session (objects/turns/settlement/vocabulary) since ADR-0114; the kernel name = the thesis since ADR-0115** | 2026-12-27 → now | 8 src + 1 header + 1 battery (239 laws) + the fault battery (`tests/fault_world.c`, ADR-0122) + the world tour | ✓ battery + fault battery + goldens + sanitizers + mutation baseline | Active (the shipping kernel) |
| `examples/` | The canonical tour + the pixel tour + the world-session tour + the task board (a real application: objects, turn-drag, settlement, projection, audit, save/load) + the three window tours (X11/win32/cocoa) | ADR-0097/0099/0102/0112/0113/0114 | 15 files (7 tours/apps + 7 goldens + README) | ✓ golden regression (+ the Xvfb window smoke) | Active |
| `docs/` | — | 58+ commits | 100+ files | ✓ docs.yml | Active |
| `instruments/intentflow/observations/` | — | 3 commits | 6 files | — | Append-only |
| `scripts/` | — | 15+ commits | ~18 files | ✓ callers + the inverted quarantine gate (ADR-0098) | Active |
| ~~`src/act/` `src/meaning/` `src/present/` `planex.h` `tape_kernel.h`~~ | **Removed whole (ADR-0098, the owner-ordered greenfield adoption): the band kernel, the seven-abstraction face, the backends, the 41 suites, the 33 legacy examples; archive tag `legacy-band-kernel-2026-12-28`** | v0.6 → v0.10 | 0 files | — the quarantine gate now fails on any resurrection | Retired out of the tree |
| ~~`conv/`~~ | **Retired whole (ADR-0058): harvest total — the tape kernel shipped from `src/` since ADR-0056, role mapping in ADR-0048; 9/9 + 35 laws green before deletion; files in git history at 2ccdc65** | 2026-12-08 → 2026-12-11 | 0 files | — | Retired out of the tree |
| ~~`v6/`~~ | **Dissolved (ADR-0056): the band kernel migrated into the shipping tree of its era (tape_kernel.c + planex_surface.c + tape_kernel.h), the law battery and bench promoted to `tests/` — both the migrated files and the promoted battery retired again at ADR-0098** | ADR-0052→0056 | 0 files | — | Dissolved, then removed with the legacy line |
| `instruments/intentflow/baseline/` | Intent-flow (ifl_) | frozen by ADR-0025 | 11 files (the classic arm retired, ADR-0098) | ✓ suites + the E2 harness + rebound gate | Frozen baseline |
| `instruments/intentflow/derivation/` | Fifth derivation (if5_) | ADR-0026..28 | 39 files | ✓ 8 suites + differential + client goldens | Frozen baseline |
| ~~`v4/`~~ | Four-abstraction clean-room re-derivation (**deleted from the tree by ADR-0057**, git history at e993588) | 1 commit | 0 files | ✗ | Retired out of the tree |
| `build/` | — | — | — | — | Artifacts, gitignored |

## Per-layer responsibilities

### 1. The shipping layer (the world kernel, `src/world/` + `include/planex/world.h` + `tests/`)

The implementation of the paradigm the root `README.md` describes: the
world kernel — an append-only, attested ledger of acts where state ≡ fold
over the visible prefix, eight essence-derived laws as the whole public
face (tick / world / behavior / trace / present / act / protocol /
constants), C17, zero dependencies; verified by the law battery
(`tests/test_world.c`), the fault battery (`tests/fault_world.c`, the
allocation seam) and the tours; the pixel channel (raster + BMP,
ADR-0099) renders the committed frame's declared visuals. `Makefile` and
`CMakeLists.txt` govern this layer (+ the tours). Namespace `world_*`.
**This is the current user surface.**

### 2. The examples layer (`examples/`)

The canonical tour (`world_counter.c`), the pixel tour (`world_pixels.c`),
and the window tour (`world_window.c`, X11-only, conditionally built —
the pixel channel's first platform consumer, ADR-0102), each with its
committed golden — the eight laws exercised end to end, byte-identical
across runs (wall time excluded by contract), plus one deterministic
BMP and one real-window session. The 33 legacy demos are in the
archive tag.

### 3. The docs layer (`docs/`)

Diátaxis-organized (tutorials / how-to / reference / concepts), ADR
corpus under `docs/decisions/` with lifecycle directories, research
snapshots append-only under `docs/research/`. The docs.yml gates
machine-check the claims: sections, links, orphans, term saturation,
freshness pairings, the deprecation registry, essence admission.

### 4. The instruments layer (`instruments/intentflow/`)

The research arm, self-contained namespaces (`ifl_`, `if5_`, `if5c_`),
its own Makefiles, verified by CI. `baseline/` is the frozen
intent-flow slice (ADR-0025) — the classic arm that linked the retired
legacy face is gone (ADR-0098); `derivation/` is the v5 rewrite with its
client (ADR-0026..28); `observations/` is append-only measurement data.
Do not touch (ADR-0062/0063).

### 5. The scripts layer (`scripts/`)

The gate fleet: doc-organization contracts, build sync, the compression
metric, the (inverted) adoption quarantine, the deprecation-registry
check, essence admission, the mutation baseline, coverage reporting, the
E-series runbook audit, the rebound check. Each is wired into a workflow
and each is self-enforcing (exit 1 on drift).

## The archive discipline

Nothing is silently deleted: `v4/` lives at e993588, `conv/` at 2ccdc65,
and the whole legacy band-kernel line at tag
**`legacy-band-kernel-2026-12-28`** — the resurrection point for the
backend-absorption leg (x11/win32/cocoa/headless, shaping, IME, a11y
bridges). A retirement without an archive point and an ADR is a
discipline violation, and the quarantine gate is the machine form of
that rule.
