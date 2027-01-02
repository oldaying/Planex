# Presentation-Constraint-Layer Speculation — the presentation half's long step from geometry to work-domain constraint

> **Status**: Speculation. Nothing here is accepted, committed, or scheduled — this doc records a design space for when (and only when) a real application demands it. Any commitment requires an ADR; this doc supplies the reasoning an ADR would cite.
>
> **Source**: the R3 landing of the 2026-12-04 systems-level research pass (theory-layer survey); the theory-load registry entry is in [`../background/theory-load-registry.md`](../background/theory-load-registry.md) (suggested level).

## What this doc proposes

That the presentation half (Layer 4 territory — the Perception-side machinery beyond pixels) has a next step with a literature behind it: upgrading from **geometry-level presentation** to **constraint-level presentation**, per ecological interface design (Kim Vicente & Jens Rasmussen, "Ecological Interface Design: Theoretical Foundations", *IEEE Transactions on Systems, Man, and Cybernetics* 22(4), 1992, 589–606).

## The two layers, and why they do not conflict

- **What ADR-0030 already shipped is the convention layer**: the three affordance-hint colors are conventions in Norman's exact sense ("Affordance, Conventions, and Design", *interactions* 6(3), 1999, 38–43) — culturally agreed signals that communicate where action is possible, distinct from real affordances (which the AFFORDS edges carry) and from perceived affordances (which the hint renderer induces).
- **What EID adds is the constraint layer**: in monitoring-and-control work domains, Vicente & Rasmussen argue the interface should make the domain's **deep constraints directly visible** — the means-end hierarchy (why this part exists, what function it serves, by what physical means it works), so that the operator reasons with the work domain's structure rather than against a flattened signal list.

The layers stack; the step from one to the other is additive, not a replacement. ADR-0030's colors say "you can act here"; an EID-style layer would say "here is what the system's constraints make possible and what they forbid."

## Why this is filed as speculation, not a plan

1. **No demanding application exists in the corpus.** EID's home turf is monitoring/adjustment domains (process control, aviation, power grids). The 68-pattern corpus's nearest neighbors (sliders, forms, lists) are served by the convention layer already. Per ADR-0011's own discipline, a mechanism without a tradition-grounded *and* application-grounded case is not admitted; here the tradition half exists, the application half does not.
2. **The channel inventory is pixel-shaped.** EID's constraint displays lean on spatial-analog form (visual proximity = functional relevance). Planex's four Perception channels (pixel / a11y tree / JSON snapshot / log) could carry constraints, but nobody has designed what a constraint layer *denotes* into the a11y tree — that design does not exist yet, and pretending otherwise would be plan-dressed-as-speculation.
3. **The step's falsifiable shape is known in advance.** The trigger condition: a corpus pattern or a real application arrives whose users must make judgments the convention layer cannot express (e.g. "this feed's rate is bounded by that dependency's budget — show me the bound, not the current value"). If and when that happens, the EID citation above is the design conversation's starting point, and the constraint layer must pass the same admission bar as everything else: what it denotes, through which channels, with what value type.

## What would refute this speculation's usefulness

- If the convention layer (ADR-0030 line) keeps absorbing every presentation demand the corpus produces, this doc stays speculation until it is removed as stale (the two-minor-versions rule in [`README.md`](../speculation/README.md)).
- If constraint-level needs arrive but a non-EID design serves them better, the EID citation retires to the theory registry's background level.

## See also

- [ADR-0030](../../decisions/proposed/ADR-0030-affordance-visual-differentiation.md) — the convention layer this would stack on
- [`../canonical/intent.md`](../canonical/intent.md) — the pillars any new mechanism must not break
- [theory-load-registry.md](../background/theory-load-registry.md) — where this speculation's theory entry is registered
