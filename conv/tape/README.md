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
| `tape_bench_tests.py` | the benchmark's own statistical audit: p99 quantile-rank pins on known distributions (including the registered floor-rounding bias — the same `int()` family as the anim ULP-fence bug — measured as exactly zero bias at the bench's real sample sizes n=10^5 and n=500, and −1 rank at an n=120 arm should one ever appear), the strict-`<` threshold semantics at the 100 ms line, frame-budget compliance arithmetic, and order-of-magnitude regression pins on the README's reported numbers | 18/18 pass — first run caught 2 failures, both in the test itself (a quantile rank mis-counted by one, and a wrong `physical_contract` signature): the third consecutive round where the audited artifact was clean and the audit's own hand-math was the defect, fixed in the test |
| `tape_anim.py` | falsification condition (i)'s first targeted experiment: anchor interpolation vs real state over three semantics buckets (linear tween / damped-spring analytic / coupled dual-spring RK4 — the "real state" candidate), logged in `ANIM_LOG.txt` | all three buckets covered by anchors: A at 2 Hz exact, B at 5 Hz/catmull 0.511 px, C at 5 Hz/catmull 0.963 px, the 60 Hz arm exact at 0.000 px (its earlier 0.126 px "floor" was traced by the test suite to a triple `int()` ULP-fence bug — three floor-roundings conspiring at grid points — not RK4 truncation; fixed with `round()` indexing, and the re-attribution recorded here); projection cost 0.7–6 μs per frame |
| `tape_anim_tests.py` | the experiment's own audit, in the `tape_tests.py` idiom: interpolation closed-form oracles, truth-function oracles (B's analytic ODE residual, C's RK4 halved-step convergence), the C-bucket alignment audit (`truth(0) == x0`), anchor-structure laws, RMSE closed-form re-derivation, monotone economy, and the verdict regression pins — now with RMSE-value pins (VII5) and the 60 Hz exact-restoration pin (VII6), both added after a mutation probe showed the anchor-count pin alone was blind to the re-injected `int()` bug (re-injection now caught: VII6 fires at the 0.124 px floor) | 51/51 pass — the first run caught 4 failures: 2 real bugs in `tape_anim.py` (the missing t=0 sample shifting C's truth one frame; `int()` indexing mis-reading samples on the 1-ULP fence), both fixed; 2 wrong closed forms in the test itself (V-group), fixed in the test |
| `tape_demo.py` | seven-scene walkthrough (rewind / gaps / arrangement / attention / session types / frame / audit) | full log in `DEMO_LOG.txt` |
| `tape_suchman.py` | falsification condition (iii)'s targeted experiment: a three-arm Suchman-trap reproduction (blocking-validator baseline vs tape layer vs deliberate policy-misuse arm), pre-registered verdicts run before any measurement, normalized clock (no wall-time/random dependency) | all five verdicts hold → **局部否决 (local refutation)**: the blocking baseline swallows the deviant action and dead-locks (swallowed=1, deadlock=True, deviation never enters the record) while the tape layer shows zero swallowing and zero deadlock (the deviant act lands as a rewindable, countable `__gap__`; machine ack path walkable throughout; recovery in exactly 2 steps, protocol closes cleanly) — the structural defense is now a measured fact, and its boundary is measured too: an app that re-reads `gap_reason` as an ErrorModal reproduces the trap identically (kernel_evidence=True at the failure site), so the trap is re-buildable by policy, not by structure |
| `tape_suchman_tests.py` | the experiment's audit battery in the house idiom: V-layer semantic oracles (per-arm metrics re-derived independently), E-layer environment isolation (run-to-run invariance, normalized clock advancing), G-layer verdict regression pins + its own mutation probes (a "tape layer also swallows" arm and a "baseline no longer swallows" arm must each flip the exit code) | 24/24 pass — first run caught 1 failure in the *test itself* (an E-2 assertion against dead scaffolding: `CLOCK`/`tick()` defined but never wired; fixed by routing every log event through `tick()`, the fifth consecutive round where the audited artifact was clean and the audit's own hand-assertion was the defect) |
| `c/` | the C leg: a faithful port of the kernel's operative surface (Tape body, unilateral-commitment + gap-ification, linear session-protocol subset, undo/redo/seek, fold windows, why-chains, LOD ladder, attention ledger, arrangement fold + invariant) with its own local Makefile — deliberately NOT wired into the root build; dead scaffolding from the Python side (`_protocol_at` / `_derived` / `register` / `ForeignKindError`, zero live callers) is deliberately not ported | `tape_tests` 35/35 (eight laws + 1000-tape fuzz, zero invariant violations); `tape_bench` rejects falsification condition (ii) again in C: append p99 0.0016 ms (~5× the Python 0.0068 ms), incremental fold p99 0.998 ms (vs Python 6.14 ms) — the physics contract holds in the deployment language, same machine, same day; mutation-probed: M-A (machine violation no longer rejected → L1 fires), M-B (fold-window off-by-one → L3/L4 fire, 5 checks), M-C (LOD ladder gap → L2 fires), all restored to green after; captured in `C_LOG.txt` |
| `ANIM_LOG.txt` / `DEMO_LOG.txt` / `C_LOG.txt` / `SUCHMAN_LOG.txt` | the experiments' captured outputs | consistent with the tables above |

Run: `python3 tape_tests.py`, `python3 tape_bench.py`, `python3 tape_bench_tests.py`, `python3 tape_anim.py`, `python3 tape_anim_tests.py`, `python3 tape_suchman.py`, `python3 tape_suchman_tests.py`, `python3 tape_demo.py`; C leg: `cd c && make run`.
No external dependencies (stdlib only).

## What this landing is NOT

- Not a Planex direction change. The tape paradigm is a rival derivation,
  landed inside the quarantine so its evidence can be measured against
  Planex's own (the E2 tearing leg, ADR-0046's economy numbers) without
  touching the shipping engine.
- Not wired into the root build, CI, or the doc-gate surface: `conv/tape/`
  is an instrument (Python reference + the `c/` C evidence leg with its
  own local Makefile); the shipping C battery, the check-docs enum
  surface, and the 16-gate battery are untouched — the C leg lives
  entirely inside this quarantine and borrows nothing from the root
  build, so it strengthens the evidence without touching shipping.
- Not registered as an ADR: the report is the research record; an ADR would
  be the *next* step if and only if the paradigm check (ADR-0036's
  replayable demonstration precedent) is run against it.

## The one-line claim

The tape defines existence, the projection defines appearance, the body
holds the instantaneous, the cursor defines now. Stronger form = deeper
substrate, not more constructs: one core object (the tape), everything else
derived.
