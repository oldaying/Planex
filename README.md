# Planex

> **Plane + X** — what if a UI library's core abstractions were Relation + Estimate + Closure + Perception + px_loop + intent compilation (px_region/px_afford) + px_interaction, directly mapping UI essence's axes?
>
> Per [ADR-0005](docs/decisions/accepted/ADR-0005-promote-perception-to-fourth-abstraction.md): Perception was promoted to a 4th first-class abstraction. Closure restructured from 7 stages to 5 stages (execution side). Per [ADR-0008](docs/decisions/accepted/ADR-0008-feedback-as-fifth-essence-category.md): `px_loop` was added as the 5th abstraction for the Feedback essence category (v0.4). See [UI Essence Layers](docs/concepts/background/ui-essence-layers.md) for the layered essence model.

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
./build/counter_4abs                # Linux/macOS — minimal 4-abstraction demo
./build/multi_perception             # shows why Perception is a 4th abstraction
./build/perception_smoke             # 9 API surface tests
```

That's it. Zero external dependencies. All three demos run stdout-only — no window required.

---

## What is Planex?

Planex is a UI library built on **seven abstractions** (v0.7; the 5th, `px_loop`, was added by [ADR-0008](docs/decisions/accepted/ADR-0008-feedback-as-fifth-essence-category.md) for the Feedback essence category; the 6th and 7th — intent compilation and `px_interaction` — were promoted by [ADR-0017](docs/decisions/accepted/ADR-0017-intent-compilation-promotion.md) and [ADR-0018](docs/decisions/accepted/ADR-0018-interaction-process-promotion.md)). Each maps directly to an axis of UI essence (see [ui-essence-layers.md](docs/concepts/background/ui-essence-layers.md)):

1. **Estimate** — state space (state with time + uncertainty)
2. **Relation** — state-state relationships (queryable graph, not a tree)
3. **Closure** — intent space, execution side (5 stages: Goal → Intent → Action → Execution → Evaluation)
4. **Perception** — machine → user direction (pure function denoting state — pixels, a11y, log, etc.)
5. **px_loop** — feedback / closed-loop coupling (lifecycle + audit + interruption + replay; added in v0.4 by ADR-0008)
6. **Intent compilation** — intent space, decode side (regions + AFFORDS graph query: what does this input denote?; promoted in v0.7 by ADR-0017)
7. **px_interaction** — intent space, process side (trajectory + phase machine with inert hot path: what is the user doing over time?; promoted in v0.7 by ADR-0018)

Every widget emerges from these seven. No pre-defined component types. No inheritance. No callbacks.

```c
#include "planex/planex.h"

px_estimate* count = px_estimate_new(0, 1.0);

/* Closure (5-stage, no perception parameter — new API per ADR-0005) */
px_closure* inc = px_closure_new(
    "increment counter", PX_INTENT_REQUEST,
    on_inc, eval_nonneg, &app);

/* Perception — pure function denoting state */
px_estimate* inputs[] = { count };
px_perception* p = px_perception_new(
    "counter_text", render_to_string, inputs, 1, NULL);

px_declare(graph, inc, PX_REL_TRIGGERS, count);
px_closure_trigger(inc, NULL, 0);
```

See [examples/counter_4abs.c](examples/counter_4abs.c) for the canonical hello world, and [examples/multi_perception.c](examples/multi_perception.c) for why Perception is a 4th abstraction.

---

## Repository Map

First visit? The repo holds multiple **strata** (research layers), not one project — see [REPOSITORY_MAP.md](REPOSITORY_MAP.md) for the one-page map. In brief: `src/`+`include/`+`tests/` is the shipping seven-abstraction kernel; the tape paradigm's research line was fully harvested and retired (ADR-0058 — the tape kernel ships from `src/` since ADR-0056; the line's files live in git history at 2ccdc65); `instruments/intentflow/baseline/`+`instruments/intentflow/derivation/` are the frozen and derived arms of the intent-flow differential the CI gates depend on (do not touch; ADR-0063's map); the v6 tape stratum was PROMOTED into `src/` by ADR-0056 (the tape kernel IS the shipping kernel — the stratum directory is dissolved); ~~`v4/`~~ was a retired clean-room stratum deleted from the tree by ADR-0057 (verdicts in the ADR corpus, files in git history at e993588).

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
| [Why Four Abstractions](docs/concepts/canonical/why-four-abstractions.md) | Manifesto — why the abstractions map to essence axes (filename is historical; content covers all 5 since v0.4) |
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

The flat stage list has been replaced by a **per-abstraction maturity matrix** — a more honest view that tracks each abstraction (Relation / Estimate / Closure / Perception) across five maturity dimensions (Theory / Proof-of-concept / Engineering / Docs / Anti-pattern test).

| Abstraction | Theory | Proof | Eng | Docs | Anti-pattern |
|---|---|---|---|---|---|
| **Relation** | ✅ | 🔴 | ✅ | ✅ | 🔴 |
| **Estimate** | ✅ | ✅ | ✅ | ✅ | 🔴 |
| **Closure** | ✅ | ✅ | ✅ | ✅ | 🔴 |
| **Perception** | ✅ | ⚠️ | 🔴 Phase 2 | ✅ | 🔴 |

**Per ADR-0005 Phase 1:** Perception is now a 4th abstraction (API + registry implemented). Phase 2 will add runtime perception-driven rendering (replacing `on_render` callback).

➡️ **Full matrix with explanations, demo mapping, and next-priority decisions:** [docs/concepts/roadmap-matrix.md](docs/concepts/state/roadmap-matrix.md)

---

## License

MIT
