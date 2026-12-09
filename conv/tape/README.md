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
| `tape_anim2.py` | falsification condition (i)'s closing experiment: the coverage **boundary** — four pressure ladders (stiffness ×16, no-damping resonance, 25× excitation, combined extreme) with pre-registered verdicts (v2: two first-draft verdicts were mis-designed and re-designed before passing — the 60Hz-anchor-on-frame-grid measurement is identity sampling, measured invalid; the "<2 tier" expectation contradicted the Nyquist-style tier shift — both re-registered honestly) | all four verdicts hold → **边界刻画 (boundary characterization)**: the mild region stays covered (anchor tier shifts Nyquist-style — 3 tiers for 16× stiffness; no-damping degrades the tier 5→10Hz = ×2 anchor cost, but 60Hz anchors still pass the 240Hz oversampled gate at 0.333px, so per-frame real state saves it); the combined extreme (k=1920, no damping, 25× excitation) breaks **every** sparse tier AND the oversampling gate (63.3px for 60Hz anchors on a 240Hz truth grid) — the first positive falsification evidence for condition (i): a parameter region exists where anchor interpolation is not enough and frame-to-frame true state is necessary; the tape's correct posture there = anchors demote to the lowest LOD tier, true-state entries land in the band directly |
| `tape_anim2_tests.py` | the boundary experiment's audit battery: V-layer oracles (the oversampled gate independently re-implemented, tier-shift and excitation ratios re-derived), E-layer determinism, G-layer verdict pins (tier shift 3, degradation ×2, gate values 0.333/63.316, amplification 5.0/25.0×), M-layer mutation probe (re-injecting the identity-sampling measurement — the actual first-draft error — must flip exit 1) | 21/21 pass |
| `tape_st.py` | session types completed: the linear subset extended to the full educational Honda lineage — Choice (⊕ internal) / Offer (& external) / tail recursion (μX), **duality** (the two-role core invariant), offline whole-script checking; compiled to the kernel's linear machine with recursion and branch-exits as sentinel + loop-back tables (μ closes the loop instead of unrolling: 13 linear steps, not 771); Tape integration is a bound instance-level `step()` so the kernel's append/gap-ification path needs **zero changes** (unilateral commitment untouched) | demo: 8 script lines all green / deviant-rejected (including the dual side re-running the same script and branch-end loop-back re-offering); Tape integration: legal walk = 6 entries 0 gaps, deviant `menu.export` gap-ified not swallowed |
| `tape_st_tests.py` | the completion's audit battery: V-layer (dual∘dual structural identity, linear counts, script outcomes, Tape integration), E-layer determinism, G-layer demo pins, M-layer mutations (the three real first-draft defects re-injected — choice-not-consuming, loops-table-cleared, nested-choice-no-descent — must each be caught) | 23/23 pass — the module's own development genuinely hit three design defects in its first version (μ unrolled to 771 steps; choice_at write-back forgotten; branch head not consumed), all exposed by the first run and fixed: the sixth consecutive round where the first-draft state machine was the defect site |
| `ts/tape_bind.ts` | the TS leg: the kernel's operative surface ported to TypeScript — zero-dependency, no build step; same scope and same dead-scaffolding exclusions as the C leg; an onion audit (`main()`) runs the eight-law assertions in the web-front runtime so three legs (Python 35, C 35, TS 19) assert the same semantic face | bun 19/19, node 19/19 (same file, `--experimental-strip-types --experimental-transform-types`), `tsc --noEmit --strict` zero errors; captured in `TS_LOG.txt` |
| `tape_render.py` | the minimal render backend (report §7.2's first open item, now landed): the anchor band projected to real pixel frame streams at a simulated 60Hz vertical sync — the kernel's own `FrameBudget.decide` honored per frame, projection cost declared per frame (calibrated: 61 anchors FULL ≈ 58.6 ms, in the frame-drop pressure zone), and the LOD ladder visible **in pixels** for the first time: FULL (catmull double-pass) / REDUCED (lerp polyline) / SKELETAL (half anchors) / STALE (previous frame re-projected, not re-drawn); also the first application face of condition (i)'s boundary characterization — arm C re-supplies the band as true-state entries (one `phys.step` per frame, unilateral commitment untouched) and returns to FULL under the same 16.7 ms budget | all four pre-registered verdicts hold: R1 mild budget (100 ms) → 120/120 FULL and on-time (the law is imperceptible); R2 frame-drop budget (16.7 ms) → 87/120 frames degraded, 120/120 honored (every frame pays by degrading, none arrives late; first degradation at #33 REDUCED); R3 STALE frames byte-identical to their predecessor (18 frames, stale-reuse literally cashed in pixels); R4 true-state re-bucketing → 120/120 FULL under the same dropping budget — the boundary posture reproduces pixel-wise |
| `tape_render_tests.py` | the render backend's audit battery: V-layer pixel-diff oracles (the four LOD tiers are mutually distinguishable in bytes; STALE byte-identical to the previous frame; cost monotone in anchor count; the true-state arm's entry count = truth length, zero gaps), E-layer determinism, G-layer verdict pins (87/120, #33 REDUCED, 18 STALE, 121 entries), M-layer mutation probes (STALE re-drawn, the ledger using the post-degradation cost instead of the declared one, the cost model losing its anchor dimension — each must be catchable) | 24/24 pass; honest registration: verdict R2's "LOD stream monotone non-increasing" is a weak criterion (it holds trivially in this cost-grows-with-band model — it cannot falsify recoverable degradation), kept because it locks the actual fact (degradation is irreversible under this model); `render_montage.py` + `render_montage.png` are the deliverable pixel evidence (four tiers side by side, curves spanning full width, STALE ≡ FULL byte-count, verified numerically) |
| `c/` | the C leg: a faithful port of the kernel's operative surface (Tape body, unilateral-commitment + gap-ification, linear session-protocol subset, undo/redo/seek, fold windows, why-chains, LOD ladder, attention ledger, arrangement fold + invariant) with its own local Makefile — deliberately NOT wired into the root build; dead scaffolding from the Python side (`_protocol_at` / `_derived` / `register` / `ForeignKindError`, zero live callers) is deliberately not ported | `tape_tests` 35/35 (eight laws + 1000-tape fuzz, zero invariant violations); `tape_bench` rejects falsification condition (ii) again in C: append p99 0.0016 ms (~5× the Python 0.0068 ms), incremental fold p99 0.998 ms (vs Python 6.14 ms) — the physics contract holds in the deployment language, same machine, same day; mutation-probed: M-A (machine violation no longer rejected → L1 fires), M-B (fold-window off-by-one → L3/L4 fire, 5 checks), M-C (LOD ladder gap → L2 fires), all restored to green after; captured in `C_LOG.txt` |
| `ANIM_LOG.txt` / `DEMO_LOG.txt` / `C_LOG.txt` / `SUCHMAN_LOG.txt` / `ANIM2_LOG.txt` / `ST_LOG.txt` / `TS_LOG.txt` / `RENDER_LOG.txt` | the experiments' captured outputs | consistent with the tables above |

Run: `python3 tape_tests.py`, `python3 tape_bench.py`, `python3 tape_bench_tests.py`, `python3 tape_anim.py`, `python3 tape_anim_tests.py`, `python3 tape_anim2.py`, `python3 tape_anim2_tests.py`, `python3 tape_suchman.py`, `python3 tape_suchman_tests.py`, `python3 tape_st.py`, `python3 tape_st_tests.py`, `python3 tape_render.py`, `python3 tape_render_tests.py`, `python3 render_montage.py`, `python3 tape_demo.py`; C leg: `cd c && make run`; TS leg: `cd ts && bun tape_bind.ts` (node: `node --experimental-strip-types --experimental-transform-types tape_bind.ts`; type-check: `tsc --noEmit --strict tape_bind.ts`).
No external dependencies (stdlib only; `tape_render.py` additionally uses Pillow, in the sandbox by default; the TS leg needs only bun, or node ≥ 22 with the transform-types flag; tsc for the optional strict type-check).

## What this landing is NOT

- Not a Planex direction change. The tape paradigm is a rival derivation,
  landed inside the quarantine so its evidence can be measured against
  Planex's own (the E2 tearing leg, ADR-0046's economy numbers) without
  touching the shipping engine.
- Not wired into the root build, CI, or the doc-gate surface: `conv/tape/`
  is an instrument (Python reference + the `c/` C evidence leg with its
  own local Makefile + the `ts/` binding with no build step at all);
  the shipping C battery, the check-docs enum surface, and the 16-gate
  battery are untouched — both evidence legs live entirely inside this
  quarantine and borrow nothing from the root build, so they strengthen
  the evidence without touching shipping.
- Not registered as an ADR: the report is the research record; an ADR would
  be the *next* step if and only if the paradigm check (ADR-0036's
  replayable demonstration precedent) is run against it.

## The one-line claim

The tape defines existence, the projection defines appearance, the body
holds the instantaneous, the cursor defines now. Stronger form = deeper
substrate, not more constructs: one core object (the tape), everything else
derived.
