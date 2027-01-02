# Canonical — Normative Position Papers

> **Status**: These docs state what Planex canonically claims. They are the source of truth for the project's posture. See [`doc-organization.md`](../../doc-organization.md) Principle 4.

A "canonical" doc:

- States a **claim** the project makes (not just describes current state — that's `state/`).
- Is **current** (not superseded — that's `history/`).
- Is **accepted** (not a proposal — that's `speculation/`).
- Is **normative** (prescribes what should be true; contrasts with `background/` which is descriptive of external literature).

## Contents

| Doc | Claim it makes |
|-----|----------------|
| [`intent.md`](intent.md) | The one-page orientation sheet, rewritten 2027-01-02 for the research charter ([ADR-0131](../../decisions/proposed/ADR-0131-the-research-charter.md)): Planex is a research project; the first principle is UI essence derivation (what a UI is; how to do UI); the GUI library is the proof instrument. Vision, the two questions, 3 pillars, non-goals, 3 prerequisites, the gate contract, reading order. Read this first; everything else in `canonical/` defends it at length. |
| [`2026-12-28-the-derivation.md`](2026-12-28-the-derivation.md) | **The first principle stated in full** ([ADR-0135](../../decisions/proposed/ADR-0135-the-derivation-is-canonical.md)): the primary definition (Card, Moran & Newell 1983), the human constants, the five necessary conditions N1–N5, three mechanisms and four laws each through the four gates with their alternatives tables, the formula, the five-step answer to *how to do UI*, the refused candidates with their triggers, and the evidence ledger — 32 sources read in full, 40-odd not obtained and supporting nothing. The record (Chinese, verbatim) is in `research/`. |
| [`2026-12-27-world-route.md`](2026-12-27-world-route.md) | The derivation: the essence sentence (a coupling whose only medium is a history of confirmed acts) → four requirements → eight laws, each with its alternatives table. The kernel is the record and the laws that keep it honest. |
| [`2026-12-25-mechanism-redesign.md`](2026-12-25-mechanism-redesign.md) | The four gates every mechanism passes — default refusal, essence necessity, the exclusivity argument, evidence-chain discipline — and the mechanisms they admit (the ledger, the gesture session, the [projection](../../reference/glossary.md#projection) [settlement](../../reference/glossary.md#settlement)). "Adding a mechanism" produces no value by itself. |
| [`non-goals.md`](non-goals.md) | Planex explicitly rejects: general-purpose UI library (NG-2), web/DOM, GPU, component library, AI integration, mobile, styling, i18n, animation engine, multi-window, IPC, networking. |
| [ADR-0131](../../decisions/proposed/ADR-0131-the-research-charter.md) | **The positioning claim**: a research project, not a product — legs admitted by the essence question they settle. |

The retired line's position papers (`abstraction-form.md`, `why-four-abstractions.md`, `leak-budgets.md`) left this directory for [`../history/`](../history/README.md) at v0.27.0 ([ADR-0133](../../decisions/proposed/ADR-0133-the-live-line.md)): `canonical/` states what the shipping line claims. The three prerequisites those papers defended are restated on [the intent page](intent.md) and inherited by this line; their abstraction set is history.

## Relationship to other directories

- `canonical/` answers "what Planex claims"; `state/` answers "what Planex has". They are different axes — a canonical claim can be unimplemented (the gap is in `state/limitations.md`).
- `canonical/` is current; `history/` is superseded. When a canonical doc is replaced, it moves to `history/` and a new doc takes its place in `canonical/`.
- `canonical/` is accepted; `speculation/` is proposals. A speculation doc graduates to `canonical/` (or `history/`) when its ADR is accepted (or rejected).

## Editing canonical docs

Changes to canonical docs are ADR-worthy. If the change is a clarification (no claim changes), no ADR is needed. If the change is a position shift (e.g. "we no longer claim X"), an ADR must precede the edit. See [`../decisions/TEMPLATE.md`](../../decisions/TEMPLATE.md) for the ADR template.
