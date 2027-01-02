# Architecture Overview

> **Applies to**: v0.27.0 — the world kernel ([ADR-0097](../../decisions/proposed/ADR-0097-the-acta-kernel.md)). The legacy architecture this page described through v0.10 (the seven abstractions on the band kernel, the plane directories, the platform backends) is archived at tag `legacy-band-kernel-2026-12-28` (removed by [ADR-0098](../../decisions/proposed/ADR-0098-removal-leg-legacy-line-retires.md)).

## The one-paragraph version

Planex's entire architecture is one kernel: an append-only, attested ledger of acts ([world.h](../../../include/planex/world.h), `src/world/` — eight files, zero dependencies). **State ≡ fold over the visible prefix**; an entry's identity IS its logical instant (the tick); one mutation gate (`world_commit`) funnels every kernel mutation; undo/redo are cursor motions; the presentation is one typed tree serialized once per frame. Eight laws, each pinned by a battery test. Since v0.19.0 ([ADR-0114](../../decisions/proposed/ADR-0114-the-world-session.md)) the ledger also carries the **world session** — objects with kernel-minted identity, turns (atomic gestures), settlement (tracked dependencies, settled before present), and the verb vocabulary — and since v0.21.0 ([ADR-0117](../../decisions/proposed/ADR-0117-the-projection-leg.md)) the world **presents itself**: object-bound nodes resolve against the presented world at frame_end, after settle — the shown object IS the acted object, by construction. The same eight laws, five faces, still one gate, still no second store. There is nothing else — by design.

## Module map

```
include/planex/world.h     The whole public face (~106 public functions, law groups [L1]..[L8])
src/world/core.c           L1/L2: the ledger, tick, cursor, fold, why-chains, dump,
                          compaction (world_compact, the epoch, the undo floor)
src/world/behavior.c       L3: behaviors — pure functions of the tick; commit promotes
src/world/present.c        L4/L5/L6 + K5: the typed tree, canonical serialization,
                          hit, the projection (object nodes resolve
                          after settle, ADR-0117)
                          the trace readout, interactors, dispatch, typed commands
src/world/protocol.c       L7: the commitment protocol (open → complete/cancel)
src/world/raster.c         L5's pixel channel: the declared-visuals raster + BMP writer
src/world/semantics.c      L5's semantics channel (ADR-0123): the non-visual
                          half — the snapshot, the change stream, the
                          affordance query (all projections of the frame)
src/world/restore.c        L2's persistence half: replay an archive through the single
                         gate (ADR-0103) — dump . restore = identity
src/world/world.c          K1/K2/K4 (ADR-0114): the world fold, the turn, the vocabulary
src/world/settle.c         K3 (ADR-0114): the tracked reader, derives, settlement
tests/test_world.c         The 315-law battery
examples/world_counter.c   The canonical tour (+ committed golden)
examples/world_pixels.c    The pixel tour (+ committed golden)
examples/world_session.c     The world tour (ADR-0114; + committed golden)
examples/board.c            The task board — a REAL application on the whole
                           public face (objects, turn-drag, settlement,
                           projection, audit, save/load; + golden)
examples/world_window.c    The window tour (X11 consumer; conditional, + golden)
```

Every source file is self-contained C17 (libc only); the kernel links nothing, not even `-lm`.

## The eight laws (the architecture's only abstractions)

| Law | The claim | The API group | The lineage |
|---|---|---|---|
| L1 Tick | one causal order; an entry's identity IS its logical instant; wall time is display metadata | `world_now`, `world_budget_decide` | Lustre/Esterel: order suffices, a second clock corrupts |
| L2 World | state ≡ fold of the visible prefix; undo/redo are cursor motions; one mutation gate; a new act after undo truncates the tail | `world_open/commit/fold/undo/redo/why/dump` | the band-kernel ontology (entry/cursor/fold/justification), carried forward |
| L3 Behavior | time-varying state is a pure function of the tick; sampled per frame; an entry only on commit | `world_behavior_new/sample/commit` | Elliott & Hudak (ICFP 1997): behaviors vs events |
| L4 Trace | every frame's repair readout is an entry — auditable propagation | `world_trace_last`, `world_frame_end` | Acar/Blelloch/Harper (POPL 2002): change propagation |
| L5 Present | one typed, path-stable presentation tree; one canonical serialization behind every channel; the pixel channel at an explicit scale (device pixels, logical geometry — ADR-0125) | `world_frame_begin/node_*/frame_end/serialize` | Genera's presentation types (Symbolics, 1986) |
| L6 Act | input compiles to a typed command on a named object; machines are folds | `world_command`, `world_interactor_new`, `world_mount`, `world_dispatch` | GARNET's interactors (Myers, 1990) |
| L7 Protocol | machine promises run open→complete/cancel; the closure names its promise; undo re-opens | `world_protocol_open/complete/cancel/is_open` | Winograd & Flores (1986): conversation for action |
| L8 Constants | the coupling's physics in one cited config | `WORLD_CONSTANTS` | Card/Moran/Newell 1983; Cowan 2001; Zheng & Meister 2025 |

Each law has its alternatives table in [the world route](../canonical/2026-12-27-world-route.md); each is pinned by the battery.

## The world session's four faces (ADR-0114)

The eight laws are the whole kernel; the world session is four faces OVER them — no new law, no second store, everything through the one gate:

| Face | The claim | The API group | The lineage |
|---|---|---|---|
| K1 World | objects with kernel-minted identity; the world is a fold; compaction carries the epoch's snapshot; undo rolls the world | `world_create/act/erase/has/type/fields/stamp/each` | Hutchins, Hollan & Norman (1985): continuous representation, objects you can act on |
| K2 Turn | a gesture is a transaction: buffered acts touch nothing; stale reads refuse at commit; abort is byte-identical; force is an override; a staged write is a composition (re-staging replaces, one act at commit) | `world_turn_open/read/create/act/stage/erase/commit/force/conflicts/abort` | Harris, Marlow, Peyton Jones & Herlihy (PPoPP'05): validate-before-install |
| K3 Settlement | derives settle by tracked dependency, at most once per settle, value-stamp cutoff, cycles refused; `frame_end` settles FIRST | `world_derive_new`, `world_settle`, `world_read_*`, `world_derive_value/dirty/error` | Mokhov, Mitchell & Peyton Jones (JFP 2020): build systems à la carte |
| K4 Vocabulary | verbs belong to types; affordance is a function of current fields; the gate enforces at act time; no second store | `world_vocab_define`, `world_affordances`, `world_turn_affordances` | the affordance tradition (Gibson via Norman), kernelized as a gate check |
| K5 Projection | the world presents itself: object nodes resolve at frame_end against the presented world; absent objects leave the frame; the form belongs to the type; the consistency audit checks the picture against the world | `world_node_object`, the type def's `present` fn, `world_frame_audit` | Hutchins, Hollan & Norman (1985): the shown object IS the acted object — no intermediary; and since v0.23.0 ([ADR-0123](../../decisions/proposed/ADR-0123-the-semantics-channel.md)) the same tree answers the semantics channel — a snapshot of the committed frame, the change stream as the readout in paths, the affordance query: the non-visual half of one-tree-every-channel, derived, never a second tree |

## The mechanisms' home (ADR-0095's M1–M8)

The eight deterministic-conversation mechanisms shipped underneath the legacy face at v0.10 are the SAME mechanisms the world laws express: M1 tick semantics = L1; M2 undo unification = L2; M3 behavior typing = L3; M4 trace readouts = L4; M5 typed presentation = L5; M6 the act path/mounting = L6; M7 the commitment protocol = L7; M8 anchored constants = L8. ADR-0097's Decision 1 is the architectural statement of that identity; ADR-0098 removed the dual-truth tree that carried the old face over them.

## What is deliberately absent

- **No widget set, no font stack, no window of the kernel's own** — the pixel channel is a caller-owned raster, one serialization, and one 8x16 bitmap face (the composite face, [ADR-0111](../../decisions/proposed/ADR-0111-the-composite-face.md)); windows are CONSUMERS: the three window legs ([X11](../../decisions/proposed/ADR-0102-the-window-leg-x11.md), [win32](../../decisions/proposed/ADR-0112-the-win32-window-leg.md), [cocoa](../../decisions/proposed/ADR-0113-the-cocoa-window-leg.md)) live in `examples/` as conditional blitters of the committed frame — the kernel has no platform code. The depth beneath them (DPI/Retina, SHM/GPU, IME, TTF shaping) is not built; its material is the archive tag's, and the gaps are [limitations](limitations.md) A1/A2.
- **No automatic compaction** — `world_compact` folds only when the caller calls it ([ADR-0100](../../decisions/proposed/ADR-0100-the-compaction-leg.md)); the kernel never destroys audit data on its own, so a session that never compacts grows unboundedly (the archive handoff is explicit: the folded segment's dump leaves with the caller, or is explicitly declined).
- **No threads, no allocators, no platform layer** — single-threaded by contract; the kernel's only dependency is libc.

The honest ledger of gaps is [limitations.md](limitations.md); the non-goals are [non-goals.md](../canonical/non-goals.md).

## The verification architecture

The battery (315 laws, `make test_world`), the golden tours (`make check-examples` — canonical, pixel, world, and the task board, a real application on the whole public face; the window tours on their platforms in CI), the sanitizer tier (static-analysis.yml Gates 3/5), the mutation baseline (the census pairs the count), the fault battery (`make fault_world`, ADR-0122), the coverage snapshot (no threshold), the build-sync gate (both build systems vs the tree), and the doc-gate fleet (docs.yml). The layout charter is [testing.md](../../reference/testing.md).
