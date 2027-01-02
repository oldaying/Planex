# Planex

> **Plane + X** — a **research project** that takes **UI essence derivation** as its first principle ([ADR-0131, the research charter](docs/decisions/proposed/ADR-0131-the-research-charter.md)) and keeps a GUI library as its **proof instrument** — not a product. The library's kernel is **world**: an append-only, attested record of acts where **state ≡ fold over the record** and eight essence-derived laws ([ADR-0097](docs/decisions/proposed/ADR-0097-the-acta-kernel.md), [the world route](docs/concepts/canonical/2026-12-27-world-route.md)) are the whole public face. One clock (an entry's identity is its logical instant), one mutation gate, one serializer per frame; undo is a cursor motion that behavior machines and machine promises fold back with for free.
>
> Since v0.11.0 ([ADR-0098](docs/decisions/proposed/ADR-0098-removal-leg-legacy-line-retires.md)) the legacy band-kernel line (the seven-abstraction face, the platform backends, their suites and examples) is **removed from the tree** and archived at tag `legacy-band-kernel-2026-12-28` — the greenfield adoption the route commissioned. Since v0.12.0 ([ADR-0099](docs/decisions/proposed/ADR-0099-the-raster-leg.md)) the pixel channel is back: the raster renders the committed frame's declared visuals to a deterministic software canvas and a byte-exact BMP. Since v0.13.0 ([ADR-0100](docs/decisions/proposed/ADR-0100-the-compaction-leg.md)) the ledger compacts: the confirmed prefix folds into one epoch marker, seqs never renumbered, the audit text handed to the caller. Since v0.14.0 ([ADR-0103](docs/decisions/proposed/ADR-0103-the-restore-leg.md)) the archive comes back: `world_restore` replays stitched dump lines through the single gate — `dump . restore = identity`, so a session survives its process. Since v0.14.1 ([ADR-0104](docs/decisions/proposed/ADR-0104-the-closure-aware-guard.md)) promises fold whole: the compaction guard is closure-aware, and a promise's lifecycle is the fold's atom. Since v0.14.2 ([ADR-0105](docs/decisions/proposed/ADR-0105-the-adopt-leg.md)) restored promises continue: `world_protocol_adopt` re-attaches a conversation to its history — the handle is a lens, not a store. Since v0.15.0 ([ADR-0106](docs/decisions/proposed/ADR-0106-the-damage-leg.md)) the readout answers WHERE: the damage box (ledger-first-class) plus `world_raster_render_region` — the writes and the blit shrink to what changed. Since v0.16.0 ([ADR-0107](docs/decisions/proposed/ADR-0107-the-certified-checkpoint.md)) the kernel vouches for a fold: `world_checkpoint` digests the kernel-visible state, `world_compact_k` records it, `world_checkpoint_certified` re-checks it — the compaction law, checked not trusted. Since v0.17.0 ([ADR-0108](docs/decisions/proposed/ADR-0108-the-cursor-scoped-readout.md)) the readout honors the cursor: the diff base is the visible prefix's last frame — after an undo, `added/removed/changed` describe the transition the ledger claims, not the build pipeline's accident. Since v0.17.1 ([ADR-0109](docs/decisions/proposed/ADR-0109-the-handle-vocabulary.md)) the fuzz campaign keeps promises (the handle vocabulary, invariant I9). Since v0.18.0 ([ADR-0110](docs/decisions/proposed/ADR-0110-the-frugal-channel.md)) the channel is frugal: the damage answer is a REGION list, the walk culls whole subtrees, and the LOD ladder commands the channel — degradation drops detail, never the ledger. Since v0.18.1 ([ADR-0111](docs/decisions/proposed/ADR-0111-the-composite-face.md)) the face reads UTF-8 and synthesizes the Latin-1 accented block from the glyphs it already owns. Since v0.18.2 ([ADR-0112](docs/decisions/proposed/ADR-0112-the-win32-window-leg.md)) the window opens on win32 too, and since v0.18.3 ([ADR-0113](docs/decisions/proposed/ADR-0113-the-cocoa-window-leg.md)) on cocoa — the consumer pattern proven three times (X11, GDI, AppKit), the three tours' goldens differing pairwise only in the banner, the battery green on three compilers (gcc/linux, MSVC/windows, clang/macos). The platform-depth legs (DPI/Retina, SHM/GPU, IME) remain registered against the archive tag. Since v0.19.0 ([ADR-0114](docs/decisions/proposed/ADR-0114-the-world-session.md)) the ledger grows its noun — the **world session**: objects with kernel-minted identity mutated through the one gate (K1), gestures as atomic turns with stale-read refusal (K2), tracked-dependency settlement before every present (K3), and a verb vocabulary the gate itself enforces (K4). Since v0.20.0 ([ADR-0115](docs/decisions/proposed/ADR-0115-the-kernel-name-leg.md)) the kernel carries its thesis's name — Acta became World. Since v0.20.1 ([ADR-0116](docs/decisions/proposed/ADR-0116-the-campaign-world-vocabulary.md)) the fuzz campaign draws the whole session. Since v0.21.0 ([ADR-0117](docs/decisions/proposed/ADR-0117-the-projection-leg.md)) the world presents itself — the projection resolves object nodes against the presented world at the revision. Since v0.21.1 ([ADR-0118](docs/decisions/proposed/ADR-0118-the-consistency-audit.md)) every frame ends with an executable consistency audit. Since v0.21.2 ([ADR-0119](docs/decisions/proposed/ADR-0119-the-compaction-guards-turn-arm.md)) a gesture in flight holds its compaction base. Since v0.21.3 ([ADR-0120](docs/decisions/proposed/ADR-0120-the-campaigns-derive-chain.md)) the campaign reads derived-on-derived chains. Since v0.22.0 ([ADR-0121](docs/decisions/proposed/ADR-0121-the-verification-census.md)) the verification system grew its census — the coverage union of every asset, the floors that only turn down, and the ledger of every never-executed line. Since v0.22.1 ([ADR-0122](docs/decisions/proposed/ADR-0122-the-fault-battery.md)) the fault battery makes the allocator's refusal a scenario: a refused operation leaves the world byte-identical, a commit that fails mid-flush lands nothing, nothing leaks. Since v0.22.2 the audit's own fixes landed — the legacy archive tag exists for real, the version triplet is resynced, and the fault battery compiles on compilers without `__has_feature`. Since v0.23.0 ([ADR-0123](docs/decisions/proposed/ADR-0123-the-semantics-channel.md)) the semantics channel exists: the non-visual half of "one tree, every channel" — a snapshot of the committed frame, the change stream as the readout in paths, and the affordance query — consumed by the task board's golden. Since v0.23.1 ([ADR-0124](docs/decisions/proposed/ADR-0124-the-staged-write.md)) composition is a turn: `world_turn_stage` stages an input method's preedit as one provisional state (re-staging replaces; commit lands exactly one act — the preedit never touches the undo stack). Since v0.23.2 ([ADR-0125](docs/decisions/proposed/ADR-0125-the-scaled-raster.md)) the raster carries an explicit scale (`num/den`): device pixels, logical geometry, the containment law scaled — a 1/1 raster is the classic one byte for byte, and at 2x the render is the block replication of the 1:1 art.

[![CI](https://github.com/oldaying/Planex/actions/workflows/ci.yml/badge.svg)](https://github.com/oldaying/Planex/actions/workflows/ci.yml)
[![Static Analysis](https://github.com/oldaying/Planex/actions/workflows/static-analysis.yml/badge.svg)](https://github.com/oldaying/Planex/actions/workflows/static-analysis.yml)
[![CodeQL](https://github.com/oldaying/Planex/actions/workflows/codeql.yml/badge.svg)](https://github.com/oldaying/Planex/actions/workflows/codeql.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![C Standard](https://img.shields.io/badge/C-17-blue.svg)](https://en.wikipedia.org/wiki/C17_(C_standard_revision))

---

## Positioning — a research project

**Planex is a research project.** Its core is "UI essence derivation" taken as the first principle; it exists to answer two questions, and it explores a possibility:

| | |
|---|---|
| **What is a UI?** | A communicative dialogue between the user and the computer — both have access to the stream of symbols, each can interrupt, query and correct; the interface is all the mechanisms of that dialogue (Card, Moran & Newell, 1983). The kernel's form of the answer: a coupling between a ~10 bits/s intentional system and a GHz computational one whose only medium is a history of acts both sides have confirmed. One formula: **display = settle(fold(committed prefix ++ provisional suffix)), within budget.** |
| **How to do UI?** | Make a dialogue that can be interrupted, queried and corrected possible — and equip it with *only* the mechanisms that make it possible: a foldable command ledger (state = fold of history); every in-progress turn a session (a provisional suffix, never on the undo stack); everything visible a projection, settled before present, one frame per turn; "what can be done" a computable vocabulary; no optimization by default. The eight laws below are these steps' code. |
| **The possibility explored** | A GUI library that holds to that essence — every mechanism admitted only through four gates (default refusal, essence necessity, exclusivity argument, evidence-chain discipline), every claim carrying an executable falsifier. The library is the instrument that makes the claims testable; product fitness is not its success criterion. |

A leg of work is admitted when it names the essence question it settles or refutes — the first line of its ADR's Essence Check — and refused otherwise, however complete it makes a platform. The one-page orientation is [`docs/concepts/canonical/intent.md`](docs/concepts/canonical/intent.md); the derivation is [the world route](docs/concepts/canonical/2026-12-27-world-route.md).

## Quick Start

```bash
git clone https://github.com/oldaying/Planex.git
cd Planex
cmake -B build
cmake --build build --config Release
./build/world_counter                # the world kernel's canonical tour — eight laws, one counter
./build/world_type                  # the type tour — a real engine (FreeType+HarfBuzz) behind the text contract
./build/world_density              # the density tour — 2x delivery over MIT-SHM, verified by reading the server back
./build/world_access              # the access tour — the AT-SPI2 bridge, verified by reading the a11y bus back
./build/world_pixels /tmp/out.bmp    # the pixel tour — one frame, one BMP, byte-deterministic
./build/world_window                 # the window tour — a real X11 window (X11 platforms; ADR-0102; the win32 twin builds on Windows, ADR-0112)
./build/test_world                  # the 315-law battery
```

Zero external dependencies. The canonical tour is stdout-only; the pixel tour renders the same committed frames to a software raster and (optionally) a 24-bit BMP file — the frame entry's payload is the complete recipe for the pixels (the declared-visuals law, ADR-0099). The canonical tour prints the whole visible ledger at the end: every frame, command, machine transition, and promise, wall time excluded (the determinism contract).

```bash
make test_world                      # the 315-law battery, make track
make check-examples                 # the tour vs its committed golden
make check-build-sync               # both build systems agree with the tree
```

---

## What is Planex?

Planex is a research project whose proof instrument is a GUI library; the library's **architecture is the world kernel** (v9, [ADR-0097](docs/decisions/proposed/ADR-0097-the-acta-kernel.md)): a coupling medium between a ~10-bits/s intentional system and a GHz computational system, where the only thing the two sides share is a growing record of acts both sides have confirmed. Eight laws, each essence-derived, each with its alternatives table, each pinned by the battery:

1. **Tick** — one causal order: an entry's identity is its logical instant; wall time is display metadata
2. **world** — the ledger: state ≡ fold of the visible prefix; undo/redo are cursor motions; one mutation gate
3. **Behavior** — time-varying state is a pure function of the tick; sampled per frame, an entry only on commit
4. **Trace** — every frame's repair readout is an entry: what changed, how far, at what sampled cost
5. **Present** — one typed, path-stable presentation tree; one canonical serialization behind every channel
6. **Act** — a click is a typed command on a named object; behavior machines mount on paths, their state a fold
7. **Protocol** — machine promises run open→complete/cancel; the closure names its promise; undo re-opens
8. **Constants** — the coupling's physics in one cited config (70/100/70 ms, 4±1 chunks, 10 bits/s)

```c
#include "planex/world.h"

world *a = world_open("counter");
world_seq cmd = world_command(a, "/counter/inc", "activate", 10, 5);
world_commit(a, "count.inc", "{}", &cmd, 1, WORLD_HUMAN, NULL);
/* undo rolls the increment, the machine phases, and the promises back — one cursor */
```

The full API is [world.h](include/planex/world.h) — one header, ~106 public functions, every law's group marked `[L1]..[L8]`. The [API reference](docs/reference/api.md) documents it function by function; [the multi-dimensional comparison](docs/research/2026-12-29-world-session-comparison.md) records how the world kernel, its Acta predecessor, and the mainstream GUI libraries differ (the [first edition](docs/research/2026-12-27-acta-comparison.md) covers the legacy surface too).

---

## Repository Map

First visit? The repo holds the shipping kernel plus **research instruments**, not one flat project — see [REPOSITORY_MAP.md](REPOSITORY_MAP.md) for the one-page map. In brief: `src/world/` + `include/planex/world.h` + `tests/test_world.c` is the shipping kernel; `instruments/intentflow/` holds the frozen and derived arms of the intent-flow differential the CI gates depend on (do not touch; ADR-0062/0063's functional names — `baseline/`, `derivation/`, `observations/`); the legacy line's history is preserved at tag `legacy-band-kernel-2026-12-28` (the retired `v4/` stratum at `e993588`, the `conv/` line at `2ccdc65`).

## Documentation

### For users (Diátaxis framework)

| Section | What it covers |
|---|---|
| [Getting Started](docs/tutorials/getting-started.md) | From zero to your first world program in 10 minutes |
| [API Reference](docs/reference/api.md) | Every function: parameters, return values, usage |
| [How-to Guides](docs/how-to) | Common tasks on the world kernel |
| [FAQ](docs/faq.md) | Frequently asked questions |
| [Changelog](docs/changelog.md) | What changed in each version |

**What this docs tree is**: not an appendix to the code — it is the library's metacommunication (de Souza, 2005): the designer's one-shot message to every future user. The doc gates (claims falsifiable, implementation checkable, links machine-checked) are what keeps that message verifiable instead of merely asserted.

### For researchers and contributors

| Section | What it covers |
|---|---|
| [UI Essence Layers](docs/concepts/background/ui-essence-layers.md) | Six-layer nested structure of UI essence; Planex implements layers 1-3 |
| [Path C Lineage](docs/concepts/background/path-C-lineage.md) | Planex's place in 60-year Path C history (Sketchpad → Eve → Planex) |
| [The world Route](docs/concepts/canonical/2026-12-27-world-route.md) | The named route's derivation: eight laws, per-law alternatives tables |
| [Alternative Perspectives](docs/concepts/background/alternative-perspectives.md) | Four academic schools; Planex adopts Cognitive + Mathematical/Linguistic |
| [Roadmap Matrix](docs/concepts/history/roadmap-matrix.md) | Per-abstraction maturity matrix — what's done vs. what's missing |
| [Non-Goals](docs/concepts/canonical/non-goals.md) | What Planex deliberately does NOT aim to |
| [Limitations & Known Gaps](docs/concepts/state/limitations.md) | Where the README's claims exceed current implementation |
| [Decision Records (ADR)](docs/decisions/README.md) | Architecturally significant decisions, with context and alternatives |

## Build

```bash
cmake -B build
cmake --build build --config Release
make test    # the 315-law battery (make track)
```

No backend matrix, no optional dependencies: the world kernel is portable C17 (libc only — not even `-lm`), verified on Linux, Windows (MSVC `/WX`), and the sanitizers. The raster channel (v0.12.0, ADR-0099) covers pixels on every platform the battery runs on; the window tour (v0.13.2, ADR-0102) presents the raster on a real X11 window where X11 exists (built conditionally — the consumer pattern); win32/cocoa are the registered next legs.

---

## Roadmap

The flat stage list has been replaced by a **per-abstraction maturity matrix** — the live matrix lives in [docs/concepts/state/roadmap-matrix.md](docs/concepts/history/roadmap-matrix.md). The registered next legs: the window leg's remaining platforms (win32/cocoa — the X11 consumer landed at v0.13.2, ADR-0102), the shaping/IME/a11y stack (absorbed from the archive tag), and the session-restore format (ADR-0100's Known Issues). The pixel channel (ADR-0099), compaction (ADR-0100), and the fuzz campaign (ADR-0101) have landed. Verification is chartered in [docs/reference/testing.md](docs/reference/testing.md) — the ladder from the law battery through the mutation baseline, the coverage ratchet, the fault battery and the fuzz campaign (the charter's census machine-pairs every count).

---

## License

MIT
