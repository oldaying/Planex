# Architecture Overview

> **Applies to**: v0.19.0 — the Acta kernel ([ADR-0097](../../decisions/proposed/ADR-0097-the-acta-kernel.md)). The legacy architecture this page described through v0.10 (the seven abstractions on the band kernel, the plane directories, the platform backends) is archived at tag `legacy-band-kernel-2026-12-28` (removed by [ADR-0098](../../decisions/proposed/ADR-0098-removal-leg-legacy-line-retires.md)).

## The one-paragraph version

Planex's entire architecture is one kernel: an append-only, attested ledger of acts ([acta.h](../../../include/planex/acta.h), `src/acta/` — eight files, zero dependencies). **State ≡ fold over the visible prefix**; an entry's identity IS its logical instant (the tick); one mutation gate (`acta_commit`) funnels every kernel mutation; undo/redo are cursor motions; the presentation is one typed tree serialized once per frame. Eight laws, each pinned by a battery test. Since v0.19.0 ([ADR-0114](../../decisions/proposed/ADR-0114-the-world-session.md)) the ledger also carries the **world session** — objects with kernel-minted identity, turns (atomic gestures), settlement (tracked dependencies, settled before present), and the verb vocabulary — the same eight laws, four more faces, still one gate, still no second store. There is nothing else — by design.

## Module map

```
include/planex/acta.h     The whole public face (~50 functions, law groups [L1]..[L8])
src/acta/core.c           L1/L2: the ledger, tick, cursor, fold, why-chains, dump,
                          compaction (acta_compact, the epoch, the undo floor)
src/acta/behavior.c       L3: behaviors — pure functions of the tick; commit promotes
src/acta/present.c        L4/L5/L6: the typed tree, canonical serialization, hit,
                          the trace readout, interactors, dispatch, typed commands
src/acta/protocol.c       L7: the commitment protocol (open → complete/cancel)
src/acta/raster.c         L5's pixel channel: the declared-visuals raster + BMP writer
src/acta/restore.c        L2's persistence half: replay an archive through the single
                         gate (ADR-0103) — dump . restore = identity
src/acta/world.c          K1/K2/K4 (ADR-0114): the world fold, the turn, the vocabulary
src/acta/settle.c         K3 (ADR-0114): the tracked reader, derives, settlement
tests/test_acta.c         The 188-law battery
examples/acta_counter.c   The canonical tour (+ committed golden)
examples/acta_pixels.c    The pixel tour (+ committed golden)
examples/acta_world.c     The world tour (ADR-0114; + committed golden)
examples/acta_window.c    The window tour (X11 consumer; conditional, + golden)
```

Every source file is self-contained C17 (libc only); the kernel links nothing, not even `-lm`.

## The eight laws (the architecture's only abstractions)

| Law | The claim | The API group | The lineage |
|---|---|---|---|
| L1 Tick | one causal order; an entry's identity IS its logical instant; wall time is display metadata | `acta_now`, `acta_budget_decide` | Lustre/Esterel: order suffices, a second clock corrupts |
| L2 Acta | state ≡ fold of the visible prefix; undo/redo are cursor motions; one mutation gate; a new act after undo truncates the tail | `acta_open/commit/fold/undo/redo/why/dump` | the band-kernel ontology (entry/cursor/fold/justification), carried forward |
| L3 Behavior | time-varying state is a pure function of the tick; sampled per frame; an entry only on commit | `acta_behavior_new/sample/commit` | Elliott & Hudak (ICFP 1997): behaviors vs events |
| L4 Trace | every frame's repair readout is an entry — auditable propagation | `acta_trace_last`, `acta_frame_end` | Acar/Blelloch/Harper (POPL 2002): change propagation |
| L5 Present | one typed, path-stable presentation tree; one canonical serialization behind every channel | `acta_frame_begin/node_*/frame_end/serialize` | Genera's presentation types (Symbolics, 1986) |
| L6 Act | input compiles to a typed command on a named object; machines are folds | `acta_command`, `acta_interactor_new`, `acta_mount`, `acta_dispatch` | GARNET's interactors (Myers, 1990) |
| L7 Protocol | machine promises run open→complete/cancel; the closure names its promise; undo re-opens | `acta_protocol_open/complete/cancel/is_open` | Winograd & Flores (1986): conversation for action |
| L8 Constants | the coupling's physics in one cited config | `ACTA_CONSTANTS` | Card/Moran/Newell 1983; Cowan 2001; Zheng & Meister 2025 |

Each law has its alternatives table in [the Acta route](../canonical/2026-12-27-acta-route.md); each is pinned by the battery.

## The world session's four faces (ADR-0114)

The eight laws are the whole kernel; the world session is four faces OVER them — no new law, no second store, everything through the one gate:

| Face | The claim | The API group | The lineage |
|---|---|---|---|
| K1 World | objects with kernel-minted identity; the world is a fold; compaction carries the epoch's snapshot; undo rolls the world | `acta_world_create/act/erase/has/type/fields/stamp/each` | Hutchins, Hollan & Norman (1985): continuous representation, objects you can act on |
| K2 Turn | a gesture is a transaction: buffered acts touch nothing; stale reads refuse at commit; abort is byte-identical; force is an override | `acta_turn_open/read/create/act/erase/commit/force/conflicts/abort` | Harris, Marlow, Peyton Jones & Herlihy (PPoPP'05): validate-before-install |
| K3 Settlement | derives settle by tracked dependency, at most once per settle, value-stamp cutoff, cycles refused; `frame_end` settles FIRST | `acta_derive_new`, `acta_settle`, `acta_read_*`, `acta_derive_value/dirty/error` | Mokhov, Mitchell & Peyton Jones (JFP 2020): build systems à la carte |
| K4 Vocabulary | verbs belong to types; affordance is a function of current fields; the gate enforces at act time; no second store | `acta_vocab_define`, `acta_affordances`, `acta_turn_affordances` | the affordance tradition (Gibson via Norman), kernelized as a gate check |

## The mechanisms' home (ADR-0095's M1–M8)

The eight deterministic-conversation mechanisms shipped underneath the legacy face at v0.10 are the SAME mechanisms the Acta laws express: M1 tick semantics = L1; M2 undo unification = L2; M3 behavior typing = L3; M4 trace readouts = L4; M5 typed presentation = L5; M6 the act path/mounting = L6; M7 the commitment protocol = L7; M8 anchored constants = L8. ADR-0097's Decision 1 is the architectural statement of that identity; ADR-0098 removed the dual-truth tree that carried the old face over them.

## What is deliberately absent

- **No widget set, no window, no font stack** — the pixel path is the registered backend-absorption leg (absorbed from the archive tag into L5's channel model).
- **No compaction** — long sessions grow unboundedly; the compaction leg is registered future work under L2.
- **No threads, no allocators, no platform layer** — single-threaded by contract; the kernel's only dependency is libc.

The honest ledger of gaps is [limitations.md](limitations.md); the non-goals are [non-goals.md](../canonical/non-goals.md).

## The verification architecture

The battery (188 laws, `make test_acta`), the golden tours (`make check-examples` — canonical, pixel, world; the window tours on their platforms in CI), the sanitizer tier (static-analysis.yml Gates 3/5), the mutation baseline (17/17), the coverage snapshot (no threshold), the build-sync gate (both build systems vs the tree), and the doc-gate fleet (docs.yml). The layout charter is [testing.md](../../reference/testing.md).
