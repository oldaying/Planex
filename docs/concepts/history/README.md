# History — Superseded Docs

> **Status**: These docs are superseded. They record how Planex's thinking evolved. See [`doc-organization.md`](../../doc-organization.md) Principle 4 and Problem 5.

A "history" doc:

- Is **superseded** by a later version or by an ADR.
- Is **retained** for intellectual-history value — readers can trace how the current position was reached.
- Is **not actionable** — the current canonical position is in `canonical/`, not here.

## Contents

| Doc | Status | Superseded by |
|-----|--------|----------------|
| [`essence-derivation-v1.md`](essence-derivation-v1.md) | Superseded | `essence-derivation-v2.md` (single-author derivation → multi-tradition grounding) |
| [`essence-derivation-v2.md`](essence-derivation-v2.md) | Superseded | `essence-derivation-v3.md` (first-principles audit added) |
| [`essence-derivation-v3.md`](essence-derivation-v3.md) | Framing downgraded | `essence-derivation-v4-clean.md` + ADR-0010 (v3 implementation proposed but framing of "essence discovery" downgraded to "design rationale") |
| [`essence-derivation-v4-clean.md`](essence-derivation-v4-clean.md) | Current derivation | — (current; ADR-0010 downgraded the framing but retained the doc as design rationale) |
| [`v0.4-roadmap.md`](v0.4-roadmap.md) | Superseded (moved from `state/` 2026-08-30, v0.6.0 release) | shipped reality (v0.4–v0.6) + later roadmaps |
| [`v0.7-roadmap.md`](v0.7-roadmap.md) | Superseded (moved from `state/` 2026-08-30, v0.7.0 release) | shipped reality (v0.7, all lines) + [`v0.8-roadmap.md`](v0.8-roadmap.md) (itself superseded) |
| [`v0.8-roadmap.md`](v0.8-roadmap.md) | Superseded (moved from `state/` 2027-01-02, v0.27.0, ADR-0133) | shipped reality through v0.10; the line retired at v0.11.0 (ADR-0098) |
| [`roadmap-matrix.md`](roadmap-matrix.md) | Superseded (moved from `state/` 2027-01-02, v0.27.0) | the v0.9-era matrix of the retired seven-abstraction surface; the world line keeps no matrix — its gaps are the `state/limitations.md` ledger |
| [`ui-pattern-coverage.md`](ui-pattern-coverage.md) | Superseded (moved from `state/` 2027-01-02, v0.27.0) | the v0.4 coverage snapshot of a corpus whose test left with the retired line |
| [`ui-pattern-corpus.md`](ui-pattern-corpus.md) | Superseded (moved from `reference/` 2027-01-02, v0.27.0) | the 68-pattern corpus — the retired line's completeness oracle; its falsifier is not in the tree |
| [`abstraction-form.md`](abstraction-form.md) | Superseded (moved from `canonical/` 2027-01-02, v0.27.0, ADR-0133) | the three prerequisites are restated on [`../canonical/intent.md`](../canonical/intent.md); the conditional thesis of *abstraction-as-typed-value* is the retired line's |
| [`why-four-abstractions.md`](why-four-abstractions.md) | Superseded (moved from `canonical/` 2027-01-02, v0.27.0, ADR-0133) | the seven-abstraction set left the tree at v0.11.0 (ADR-0098); the shipping derivation is [`../canonical/2026-12-27-world-route.md`](../canonical/2026-12-27-world-route.md) |
| [`leak-budgets.md`](leak-budgets.md) | Superseded (moved from `canonical/` 2027-01-02, v0.27.0, ADR-0133) | the L1/L2 leak audit measured the retired API; the shipping line's compression is watched by [`../state/compression-metric.md`](../state/compression-metric.md) |
| [`limitations-legacy-line.md`](limitations-legacy-line.md) | Frozen record (split from `state/limitations.md` 2027-01-02, v0.27.0) | the retired tree's L1–L15 ledger; the live ledger is [`../state/limitations.md`](../state/limitations.md) |
| [`continuous-intent-speculation.md`](continuous-intent-speculation.md) | Stale; moved from `speculation/` 2027-01-02, v0.27.0 | the line it would have extended retired at v0.11.0 |
| [`presentation-constraint-layer-speculation.md`](presentation-constraint-layer-speculation.md) | Stale; moved from `speculation/` 2027-01-02, v0.27.0 | same |
| [`tutorials-getting-started.md`](tutorials-getting-started.md) | Frozen record (the retired line's tutorial, replaced in place 2027-01-02, v0.27.0) | [`../../tutorials/getting-started.md`](../../tutorials/getting-started.md) |
| [`how-to-derived-estimates.md`](how-to-derived-estimates.md) | Frozen record (moved from `how-to/` 2027-01-02, v0.27.0) | the Estimate it derived left the tree at v0.11.0; the world-line recipes are in [`../../how-to/`](../../how-to/README.md) |
| [`faq-legacy-line.md`](faq-legacy-line.md) | Frozen record (the retired line's FAQ, replaced in place 2027-01-02, v0.27.0) | [`../../faq.md`](../../faq.md) |
| [`changelog-legacy-line.md`](changelog-legacy-line.md) | Frozen record (split from `docs/changelog.md` 2027-01-02, v0.27.1, ADR-0134) | the retired line's per-version record, v0.1.0 through v0.8.0 and its unversioned last days; the shipping line's record is [`../../changelog.md`](../../changelog.md) |
| [`UPGRADING-legacy-line.md`](UPGRADING-legacy-line.md) | Frozen record (moved from the repository root 2027-01-02, v0.27.1, ADR-0134) | the retired line's breaking-migration guide, v0.4 → v4 era |

## Why retain superseded docs

Superseded docs are not deleted. They serve three purposes:

1. **Intellectual history** — readers can trace how Planex's thinking evolved, which is valuable for understanding why current canonical claims are shaped the way they are.
2. **Reversibility** — if a later version is itself superseded, the earlier version is still available for reference. Deleting would make this impossible.
3. **Falsifiability audit trail** — the retired line's leak-budget audit ([`leak-budgets.md`](leak-budgets.md)) tracked retire curves against these docs; the shipping line's gates under `scripts/` keep the same relation to the records here.

This pattern is borrowed from Idris 2's `docs/source/updates/updates.rst` — frozen migration descriptions kept separate from the active tutorial/reference trees.

## Editing history docs

History docs are **frozen**. They are not edited for content; they are edited only for:

- Adding a "Superseded by" header at the top (when a later version supersedes them).
- Fixing broken links when the doc tree is reorganized (this happens via the link-rewriter scripts, not by hand).
- Adding a "Re-evaluation" footer if a later ADR re-examines the supersession (rare).

If you find a typo or factual error in a history doc, **do not fix it in place**. File an issue and let the maintainer decide whether the correction warrants a new doc (a re-evaluation) or is too minor to record.

## Relationship to ADRs

ADRs that supersede a history doc are filed in `../../decisions/superseded/` if the ADR itself is later superseded, or `../../decisions/accepted/` if the ADR is still active (as with ADR-0010, which downgraded v4's framing but is itself an Accepted ADR). The ADR-numbering is permanent; only the directory changes.
