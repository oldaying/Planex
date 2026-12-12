# Planex

> **Plane + X** — what if a UI library's core were an append-only **band** (tape) of intent entries with a cursor, and every UI concept — state, undo, rendering, attention, protocols — were a fold over that band? The public API keeps the seven-abstraction surface (Relation + Estimate + Closure + Perception + px_loop + intent compilation + px_interaction); the kernel underneath is the band kernel.
>
> Since [ADR-0056](docs/decisions/proposed/ADR-0056-tape-kernel-retirement-stage4-migration-into-src.md): **the tape kernel is the shipping kernel** — `src/tape_kernel.c` + `src/planex_surface.c` (the seven-abstraction public face ported onto the band). The nine old kernel files live in git history; their semantics ship as the surface port. See [UI Essence Layers](docs/concepts/background/ui-essence-layers.md) for the layered essence model.

[![CI](https://github.com/oldaying/Planex/actions/workflows/ci.yml/badge.svg)](https://github.com/oldaying/Planex/actions/workflows/ci.yml)
[![Static Analysis](https://github.com/oldaying/Planex/actions/workflows/static-analysis.yml/badge.svg)](https://github.com/oldaying/Planex/actions/workflows/static-analysis.yml)
[![CodeQL](https://github.com/oldaying/Planex/actions/workflows/codeql.yml/badge.svg)](https://github.com/oldaying/Planex/actions/workflows/codeql.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![C Standard](https://img.shields.io/badge/C-17-blue.svg)](https://en.wikipedia.org/wiki/C17_(C_standard_revision))

---

## Quick Start

```bash
git clone https://github.com/oldaying/Planex.git
cd Planex
cmake -B build
cmake --build build --config Release
./build/counter_4abs                # Linux/macOS — minimal demo through the seven-abstraction surface
./build/multi_perception           # shows why Perception is a 4th abstraction
./build/perception_smoke            # 9 API surface tests
```

That's it. Zero external dependencies. All three demos run stdout-only — no window required.

To exercise the band kernel directly (the 108-law battery + physical-contract bench):

```bash
make BACKEND=headless tape-battery   # 108 laws, ALL LAWS VERIFIED, ~1.2s
make tape-bench                     # append/fold/compaction/anchor p99 numbers vs the 100ms tier
```

---

## What is Planex?

Planex is a UI library whose **kernel is a band** (append-only array of intent entries + a cursor — "now") and whose **public API is the seven-abstraction surface** (v0.7 set; [planex.h](include/planex/planex.h), not a line changed by the kernel swap):

1. **Estimate** — state space (state with time + uncertainty)
2. **Relation** — state-state relationships (queryable graph, not a tree)
3. **Closure** — intent space, execution side (5 stages: Goal → Intent → Action → Execution → Evaluation)
4. **Perception** — machine → user direction (pure function denoting state — pixels, a11y, log, etc.)
5. **px_loop** — feedback / closed-loop coupling (lifecycle + audit + interruption + replay; v0.4, ADR-0008)
6. **Intent compilation** — intent space, decode side (regions + AFFORDS graph query; v0.7, ADR-0017)
7. **px_interaction** — intent space, process side (trajectory + phase machine; v0.7, ADR-0018)

Every widget emerges from these seven. No pre-defined component types. No inheritance. No callbacks. Underneath, each abstraction lands on the band: entries are appended (humans unconditionally — protocol violations become visible `__gap__` entries; machines must obey the protocol or fail loudly), undo/redo is a cursor move, arrangement is a fold, and frames obey a physical contract (LOD ladder + budget).

```c
#include "planex/planex.h"

px_estimate* count = px_estimate_new(0, 1.0);

px_closure* inc = px_closure_new(
    "increment counter", PX_INTENT_REQUEST,
    on_inc, eval_nonneg, &app);

px_estimate* inputs[] = { count };
px_perception* p = px_perception_new(
    "counter_text", render_to_string, inputs, 1, NULL);

px_declare(graph, inc, PX_REL_TRIGGERS, count);
px_closure_trigger(inc, NULL, 0);
```

See [examples/counter_4abs.c](examples/counter_4abs.c) for the canonical hello world, and [examples/multi_perception.c](examples/multi_perception.c) for why Perception is a 4th abstraction. The band kernel's own face is documented in [include/planex/tape_kernel.h](include/planex/tape_kernel.h) and exercised by `make tape-battery`.

---

## Repository Map

First visit? The repo holds the shipping kernel plus **research instruments**, not one flat project — see [REPOSITORY_MAP.md](REPOSITORY_MAP.md) for the one-page map. In brief: `src/`+`include/`+`tests/` is the shipping kernel (the band kernel with the seven-abstraction surface port since ADR-0056); `instruments/intentflow/` holds the frozen and derived arms of the intent-flow differential the CI gates depend on (do not touch; ADR-0062/0063's functional names — `baseline/`, `derivation/`, `observations/`); the tape paradigm's research line was fully harvested and retired (ADR-0058 — its files live in git history at 2ccdc65); ~~`v4/`~~ was a retired clean-room stratum deleted by ADR-0057 (files in git history at e993588); ~~`conv/`~~ likewise retired whole (ADR-0058).

## Documentation

### For users (Diátaxis framework)

| Section | What it covers |
|---|---|
| [Getting Started](docs/tutorials/getting-started.md) | From zero to your first Planex window in 10 minutes |
| [API Reference](docs/reference/api.md) | Every function: parameters, return values, usage |
| [How-to Guides](docs/how-to/) | Common tasks: buttons, inputs, lists, animations |
| [FAQ](docs/faq.md) | Frequently asked questions |
| [Changelog](docs/changelog.md) | What changed in each version |

**What this docs tree is**: not an appendix to the code — it is the library's [metacommunication](docs/reference/glossary.md#metacommunication) (de Souza, 2005): the designer's one-shot message to every future user. The doc gates (claims falsifiable, implementation checkable, links machine-checked) are what keeps that message verifiable instead of merely asserted.

### For researchers and contributors

| Section | What it covers |
|---|---|
| [UI Essence Layers](docs/concepts/background/ui-essence-layers.md) | Six-layer nested structure of UI essence; Planex implements layers 1-3 |
| [Path C Lineage](docs/concepts/background/path-C-lineage.md) | Planex's place in 60-year Path C history (Sketchpad → Eve → Planex) |
| [Why Four Abstractions](docs/concepts/canonical/why-four-abstractions.md) | Manifesto — why the abstractions map to essence axes (filename is historical; content covers all 7 since v0.4) |
| [Alternative Perspectives](docs/concepts/background/alternative-perspectives.md) | Four academic schools; Planex adopts Cognitive + Mathematical/Linguistic |
| [Roadmap Matrix](docs/concepts/state/roadmap-matrix.md) | Per-abstraction maturity matrix — tracks what's done vs. what's missing |
| [Non-Goals](docs/concepts/canonical/non-goals.md) | What Planex deliberately does NOT aim to do |
| [Limitations & Known Gaps](docs/concepts/state/limitations.md) | Where the README's claims exceed current implementation |
| [Decision Records (ADR)](docs/decisions/README.md) | Architecturally significant decisions, with context and alternatives |

---

## Build

```bash
cmake -B build
cmake --build build --config Release
make test    # run unit tests
```

Backends (auto-detected):

| Backend | Platform | Status |
|---|---|---|
| `x11` | Linux/BSD | ✅ Working |
| `win32` | Windows (GDI) | ✅ Working (tested on Windows 10) |
| `cocoa` | macOS | ⚠️ Code complete, untested on hardware |
| `headless` | Any (no window) | ✅ Working (BMP output) |

Optional: FreeType + fontconfig for CJK font support. Without them, Planex uses a built-in 8x16 bitmap font (ASCII only).

---

## Roadmap

The flat stage list has been replaced by a **per-abstraction maturity matrix** — a more honest view that tracks each abstraction across five maturity dimensions (Theory / Proof-of-concept / Engineering / Docs / Anti-pattern test). All 35 cells of the v0.7 set are green; the live matrix lives in [docs/concepts/state/roadmap-matrix.md](docs/concepts/state/roadmap-matrix.md).

The v0.9-era track (ADR-0052 → 0059) landed the band kernel as the shipping kernel with measured optimizations (the fold window slice, −38.9% on the incremental fold p99) and the 108-law battery as its standing identity proof. Verification is chartered in [docs/reference/testing.md](docs/reference/testing.md) (ADR-0061: layout charter, seed protocol, coverage route, ASan gate, mutation baseline — the mutation baseline must stay 5/5).

---

## License

MIT
