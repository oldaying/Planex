# How-To — Goal-Oriented Recipes

> **Status**: How-to guides assume you know the basics and want to do a specific thing. See [`doc-organization.md`](../doc-organization.md) Principle 4 (Diátaxis how-to quadrant).

A "how-to" doc:

- Is **goal-oriented** (Diátaxis: "I want to do X, show me the recipe").
- Assumes **basic familiarity** with Planex (if not, start with [`../tutorials/getting-started.md`](../tutorials/getting-started.md)).
- Is **modular** — each how-to is self-contained; you don't read them in order.
- Is **practical** — concrete code, concrete steps, minimal theory.

## Contents

| Doc | What it shows |
|-----|----------------|
| [`create-a-button.md`](create-a-button.md) | How a clickable button is expressed on the world kernel: a typed command, a behavior machine, and the commitment protocol — the canonical "hello world" of UI, end to end. |
| [`derived-estimates.md`](derived-estimates.md) | *Legacy-era recipe (v0.4–v0.10).* How the archived surface's `DEPENDS_ON` relation declared derived Estimates. Kept as a frozen record of the retired API; the world successor mechanism is the behavior (L3) + the trace readout (L4). |

## When to add a how-to

Add a how-to when:

- A user asks "how do I do X in Planex?" and the answer is non-obvious.
- The recipe is reusable — multiple users will want to do it.
- The recipe fits in one sitting (under 30 minutes of reading + coding).

If the recipe is too small (one-line API call), it goes in [`../reference/api.md`](../reference/api.md), not here. If the recipe is too large (multi-step architectural pattern), it goes in [`../concepts/state/architecture.md`](../concepts/state/architecture.md) or warrants its own concept doc.

## Relationship to tutorials

Tutorials are learning-oriented (a path through the basics); how-tos are goal-oriented (a recipe for one task). The [getting-started tutorial](../tutorials/getting-started.md) teaches the world/fold/undo core; each how-to then assumes it.
