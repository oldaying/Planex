# Planex

> **Plane + X** — a UI library whose kernel is **Acta**: an append-only, attested record of acts where **state ≡ fold over the record** and eight essence-derived laws ([ADR-0097](docs/decisions/proposed/ADR-0097-the-acta-kernel.md), [the Acta route](docs/concepts/canonical/2026-12-27-acta-route.md)) are the whole public face. One clock (an entry's identity is its logical instant), one mutation gate, one serializer per frame; undo is a cursor motion that behavior machines and machine promises fold back with for free.
>
> The legacy seven-abstraction surface (the [band](docs/reference/glossary.md#band) kernel + the Path C vocabulary, v0.4–v0.10) still compiles and its suites still gate CI; it is superseded as architecture and scheduled for a removal leg. See [ADR-0097](docs/decisions/proposed/ADR-0097-the-acta-kernel.md) for the honest ledger of both faces.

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
./build/acta_counter                # the Acta kernel's canonical tour — eight laws, one counter
./build/test_acta                  # the 53-law battery
```

Zero external dependencies. stdout only — no window required. The tour prints the whole visible ledger at the end: every frame, command, machine transition, and promise, wall time excluded (the determinism contract).

The legacy demos still build alongside (`./build/counter_4abs`, `./build/multi_perception`, `./build/perception_smoke`), and the band kernel's own identity proof still runs:

```bash
make BACKEND=headless tape-battery   # 113 laws, ALL LAWS VERIFIED, ~1.2s
make tape-bench                     # append/fold/compaction/anchor p99 numbers vs the 100ms tier
```

---

## What is Planex?

Planex is a UI library whose **architecture is the Acta kernel** (v9, [ADR-0097](docs/decisions/proposed/ADR-0097-the-acta-kernel.md)): a coupling medium between a ~10-bits/s intentional system and a GHz computational system, where the only thing the two sides share is a growing record of acts both sides have confirmed. Eight laws, each essence-derived, each with its alternatives table, each pinned by the battery:

1. **Tick** — one causal order: an entry's identity is its logical instant; wall time is display metadata
2. **Acta** — the ledger: state ≡ fold of the visible prefix; undo/redo are cursor motions; one mutation gate
3. **Behavior** — time-varying state is a pure function of the tick; sampled per frame, an entry only on commit
4. **Trace** — every frame's repair readout is an entry: what changed, how far, at what sampled cost
5. **Present** — one typed, path-stable presentation tree; one canonical serialization behind every channel
6. **Act** — a click is a typed command on a named object; behavior machines mount on paths, their state a fold
7. **Protocol** — machine promises run open→complete/cancel; the closure names its promise; undo re-opens
8. **Constants** — the coupling's physics in one cited config (70/100/70 ms, 4±1 chunks, 10 bits/s)

```c
#include "planex/acta.h"

acta *a = acta_open("counter");
acta_seq cmd = acta_command(a, "/counter/inc", "activate", 10, 5);
acta_commit(a, "count.inc", "{}", &cmd, 1, ACTA_HUMAN, NULL);
/* undo rolls the increment, the machine phases, and the promises back — one cursor */
```

The **legacy seven-abstraction surface** (Relation, Estimate, Closure, Perception, px_loop, intent compilation, px_interaction — v0.4–v0.10, the Path C vocabulary on the band kernel) remains in the tree, green, until its removal leg; its backends (x11/win32/cocoa/headless), shaping, IME, and a11y bridges are the capability pool the Acta backend leg will absorb. New code should start from [acta.h](include/planex/acta.h); see [the multi-dimensional comparison](docs/research/2026-12-27-acta-comparison.md) for how the three generations differ.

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
