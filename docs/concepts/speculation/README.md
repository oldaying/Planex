# Speculation — Proposals Not Yet Accepted

> **Status**: These docs propose ideas that have not yet been ruled on by an ADR. See [`doc-organization.md`](../../doc-organization.md) Principle 4.

A "speculation" doc:

- Proposes something **not yet accepted** (it might be accepted, rejected, or deferred).
- Is **forward-looking** (contrasts with `state/` which is current and `history/` which is past).
- Has **no commitment** behind it — commitment requires an ADR.

## Contents

| Doc | What it proposes |
|-----|-------------------|
| [`2027-01-02-documentation-system-proposal.md`](2027-01-02-documentation-system-proposal.md) | The Planex documentation system (written in Chinese, 2027-01-02): records / claims / views with the kernel's own formula applied to the docs; a machine-readable document header (`applies-to` mechanical, `reviewed` human, `direction` forward or reconstructed); a claims ledger wiring every canonical claim to its falsifier ID; executable doc examples (the rustdoc/Go practice for a C kernel); ADR v2 with stage-admission evidence; a minimal view set with explicit omissions. Six legs, each a proposal awaiting the owner's ruling. |

## Lifecycle

A speculation doc has one of three futures:

1. **Acceptance** — the proposal is accepted via an ADR; the doc moves to `canonical/` (if it becomes a normative claim) or `state/` (if it becomes a planned-work description), and the ADR is filed in `decisions/accepted/`.
2. **Rejection** — the proposal is rejected via an ADR; the doc moves to `history/` with a "Rejected by ADR-NNNN" header.
3. **Deferral** — the proposal is deferred; the doc stays in `speculation/` and the ADR is filed in `decisions/accepted/` if the *decision to defer* is accepted (see ADR-0006 for this pattern).

A speculation doc that stays in `speculation/` indefinitely is a signal that the proposal has no champion. After 2 minor versions without an ADR, the doc should be moved to `history/` with a "Stale; no champion" header, or removed.

## Relationship to ADRs

A speculation doc is **not** an ADR — it's the design exploration that *precedes* an ADR. The ADR records the decision; the speculation doc records the reasoning. Both can coexist: ADR-0006 (decide to defer Continuous Interaction) and `continuous-intent-speculation.md` (the design space exploration) live in different directories and serve different readers.

## When to add a doc here

If you're proposing a new mechanism, a new API, or a new policy — and want to explore the design space before committing — put the exploration here, opening with the essence question it would settle (ADR-0131). Then open an ADR that references this doc and decides whether to accept, reject, or defer.

If the proposal is too small to warrant an ADR (e.g. a one-line API change), don't put a speculation doc — put it in an issue or in [`../staging/`](../../staging) until it's ready.

## Planned content

> Research basis: F* tutorial book (`fstar-lang.org/tutorial/book/structure.html`)
> publishes an explicit "Planned content" bullet list under a "This book is a
> work in progress" banner — the only formal-methods project surveyed that
> publicly declares unwritten chapters by name. Planex adopts the same
> pattern: visible incompleteness is itself a falsifiable claim. A speculation
> directory that hides its gaps cannot be audited for coverage.

Nothing else is planned at v0.28.0. The retired line's planned items (a Breakdown
abstraction, an Interpretant abstraction, a "complecting" detector, a closed
UI-pattern corpus) left with that line's position papers for
[`../history/`](../history/README.md); a speculation doc for the world line
is admitted by the same rule as any leg — it names the essence question.

A reader who finds a gap in Planex's speculative coverage that is not
listed here should open an issue — the gap should either be added to this
list (visible incompleteness) or resolved with a doc (visible
completeness). Hidden incompleteness is the failure mode this section
prevents.
