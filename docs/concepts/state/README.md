# State — Descriptive Current-State Docs

> **Status**: These docs describe what Planex currently has, not what it claims. See [`doc-organization.md`](../../doc-organization.md) Principle 4.

A "state" doc:

- Describes the **current** state (architecture, limitations, roadmap, versioning).
- Is **descriptive** (contrasts with `canonical/` which is normative).
- Is **current** (not superseded — `history/` is for that).
- May include planned future work, but the work is described as "planned", not as "committed" — commitment requires an ADR. The v0.7-era roadmaps and matrices (`v0.8-roadmap.md`, `roadmap-matrix.md`) live in [`../history/`](../history/README.md); the world line's registered gaps are the `limitations.md` ledger.

## Contents

| Doc | What it describes |
|-----|---------------------|
| [`architecture.md`](architecture.md) | The shipping code layout: `src/world/` (ten files, zero dependencies), `include/planex/world.h`, `examples/`, `tests/`; the kernel/consumer split rule; the channels (pixels, semantics, positions) and what each is. |
| [`limitations.md`](limitations.md) | The world kernel's ledger of what is not yet earned — A1 through A14, each registered in its owning ADR. The retired tree's ledger (L1–L15) is in [`../history/limitations-legacy-line.md`](../history/limitations-legacy-line.md). |
| [`compression-metric.md`](compression-metric.md) | The Planex Compression Metric (AEL + LLE): lines of example code per distinct kernel call — the API's compression watched by a gate; the consumer-leg class. |
| [`versioning.md`](versioning.md) | The three-system versioning rule book (software release, document version, section numbers) and the `Applies to:` stamp contract. |

## Relationship to other directories

- `state/` is paired with `canonical/`: canonical docs describe what Planex *claims*; state docs describe what Planex *has*. The gap between them is the falsifiability surface (see `canonical/abstraction-form.md` Prerequisite 3).
- `state/` is paired with `decisions/accepted/`: when a state doc's planned work ships, an ADR records the commitment; when a state doc's limitation closes, an ADR records the closure (see ADR-0013 for the leak-budget retire example).
- `state/` is current; `history/` is superseded. When a state doc is no longer current (e.g. `v0.4-roadmap.md` after v0.4 ships), it moves to `history/` and a new doc takes its place.

## Editing state docs

State docs are edited freely as the project state changes. The expectation is:

- When a limitation closes, the line in `limitations.md` is updated in the same PR that closes the leak.
- When a roadmap item ships, the row in `roadmap-matrix.md` flips from 🔴 to 🟢 in the same PR that ships it.
- When the architecture changes materially (new backend, new abstraction shipped), `architecture.md` is updated in the same PR.
