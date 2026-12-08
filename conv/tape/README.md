# conv/tape — the tape-paradigm reference kernel (Python, education-grade)

> Quarantine note: this directory is a derivation instrument, not shipping
> code (ADR-0035's Decision 8c discipline, applied to a new instrument one
> level up — the same move `conv/` itself made). It does NOT link the shipping
> sources and is NOT wired into the root build or CI. Any shipping change
> licensed from what is learned here requires its own shipping ADR citing the
> measured evidence.

<!--
freshness: { owner: "oldaying", reviewed: "2026-12-08" }
-->

## What this is

A reference kernel for the tape paradigm ("带式范式") — the alternative UI
form derived from first principles in the accompanying report
(`带式范式理论推导与代码实现验证.pdf` / `.docx`, Chinese). The derivation
chain: five empirical axioms (E1–E5) → four contracts (对弈/时间/物理/栖居)
→ three laws (unilateral commitment / frame-sacred / state-residency) →
this code. Every axiom has a cited empirical source; the whole is framed as
a falsifiable derivation, not a design preference.

For the project's own honest placement, see
`../../docs/concepts/background/path-C-lineage.md`: Planex is the latest attempt
at Path C (constraint graph + time function + typed intents). The tape form
is a *rival candidate for the same target*: it claims strict containment of
the three Path C constructs (each becomes a derived view over the tape —
see the report's derivation-mapping table) while adding three things Path C
has no place for: the physical contract (0.1 s direct-manipulation budget
with a mechanical LOD ladder), the attention ledger (billed interruptions,
Cowan 4±1 chunks), and inhabitation (arrangement as first-class tape state).

## The files

| file | role | verified state |
| --- | --- | --- |
| `tape_kernel.py` | the kernel (~600 lines): Entry / Tape / cursor / Gap / session protocols / attention ledger / FrameBudget LOD ladder | the mechanical landing of the laws |
| `tape_tests.py` | eight law suites + 1000-random-tape fuzz invariants | 37/37 pass, zero fuzz violations |
| `tape_bench.py` | the 10^5-entry benchmark (falsification condition (ii), attacked head-on) | append p99 = 0.0068 ms; incremental fold p99 = 6.14 ms — both far under the 100 ms direct-manipulation budget |
| `tape_anim.py` | falsification condition (i)'s first targeted experiment: anchor interpolation vs real state over three semantics buckets (linear tween / damped-spring analytic / coupled dual-spring RK4 — the "real state" candidate), logged in `ANIM_LOG.txt` | all three buckets covered by anchors: A at 2 Hz exact, B at 5 Hz/catmull 0.511 px, C at 5 Hz 0.851 px (its 30 Hz floor of 0.126 px is the RK4 truth's own numerical error, not an interpolation defect); projection cost 0.7–6 μs per frame |
| `tape_demo.py` | seven-scene walkthrough (rewind / gaps / arrangement / attention / session types / frame / audit) | full log in `DEMO_LOG.txt` |
| `ANIM_LOG.txt` / `DEMO_LOG.txt` | the experiments' captured outputs | consistent with the tables above |

Run: `python3 tape_tests.py`, `python3 tape_bench.py`, `python3 tape_anim.py`, `python3 tape_demo.py`.
No external dependencies (stdlib only).

## What this landing is NOT

- Not a Planex direction change. The tape paradigm is a rival derivation,
  landed inside the quarantine so its evidence can be measured against
  Planex's own (the E2 tearing leg, ADR-0046's economy numbers) without
  touching the shipping engine.
- Not wired into the root build, CI, or the doc-gate surface: `conv/tape/`
  is a Python instrument; the C battery, the check-docs enum surface, and
  the 16-gate battery are untouched.
- Not registered as an ADR: the report is the research record; an ADR would
  be the *next* step if and only if the paradigm check (ADR-0036's
  replayable demonstration precedent) is run against it.

## The one-line claim

The tape defines existence, the projection defines appearance, the body
holds the instantaneous, the cursor defines now. Stronger form = deeper
substrate, not more constructs: one core object (the tape), everything else
derived.
