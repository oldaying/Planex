# The Planex Public API Through Green & Petre's Cognitive Dimensions — A One-Page Audit

> **Author**: Planex docs engineering
> **Date**: 2026-12-04
> **Status**: Reference (research output, not a decision; a dated, frozen snapshot)
> **Applies to**: v0.8.0 shipping + the Unreleased v0.9 kernel line (HEAD at authoring), `include/planex/planex.h` public surface
> **Scope**: One read of the public API as a **notation**, audited with Thomas Green & Marian Petre's cognitive dimensions framework ("Cognitive Dimensions of Notations", in *People and Computers V*, Cambridge University Press, 1989; the framework paper: Green & Petre, *Journal of Visual Languages & Computing* 7(2), 1996, 131–174). The dimensions are discussion tools for auditing, not measurements — this audit names which dimension each existing mechanism already governs, and which dimensions stay open. Per the framework's own rule, a dimension is not a defect; it is a question the notation answers somewhere.
> **Companion document**: This is the R4 landing of the 2026-12-04 systems-level research pass (paradigm / ontology / theory layers); the glossary entry is [`cognitive dimensions`](../reference/glossary.md#cognitive-dimensions). The theory-load registry is [`theory-load-registry.md`](../concepts/background/theory-load-registry.md).

---

## Executive summary

The public API audited as a notation scores **strongly on five dimensions and carries deliberate costs on the rest** — and, unusually, three of the strong dimensions are governed by purpose-built repo mechanisms rather than by convention: diffuseness is governed by the compression metric (`make check-compression`: AEL ≤ 25.0 CI-blocked, aggregate LLE > 0.3), error-proneness by the label defense (ADR-0033), and progressive evaluation by the expected-output gate (`make check-examples`, byte-identical). The deliberate costs: the abstraction gradient is steep by design (seven abstractions before the first button — `non-goals.md` rejects the component-library form), and premature commitment is real where intent must be typed at creation (`px_closure_new`'s `PX_INTENT_*` kind) — priced in by the intent-as-value pillar. Two open records stand: the z-order last-declared-first rule concentrates hidden dependency, and undo/redo reasoning (ADR-0029's reverse stack) remains the hardest mental operation the API asks for. One bycatch: the audit's evidence check caught two docs claiming a `PX_REL_BELOW` enum member that does not exist in `px_rel_kind` — both fixed in the same landing (`architecture.md`, `ui-pattern-corpus.md`).

---

## 1. Why audit the API as a notation

Green & Petre's framework applies to **information artefacts** — notations, languages, APIs — on the premise that the artefact itself has usability properties, distinct from the usability of tools built on it. A UI library's public API is the notation every app author reads and writes; its dimensions shape every downstream artefact. The audit questions are Green's: how much does one small change cost (viscosity)? what is invisible (hidden dependencies)? what must be decided early (premature commitment)? can partial work be checked (progressive evaluation)? do the names say what things do (role expressiveness)? The framework was chosen for this audit because the repo already runs one dimension implicitly (diffuseness, via the compression metric) — the audit makes the other dimensions explicit.

## 2. The ten dimensions, one page each

### 2.1 Viscosity (resistance to local change)

**Finding: low, by construction.** Adding interaction routing for one control is one `px_declare(g, region, PX_REL_AFFORDS, target)` edge — and since ADR-0021/0031/0034, the same edge serves pointer, keyboard, and wheel channels (one control, two channels, one graph). The hint renderer, the focus ring, and the a11y projections all read the same edge, so a routing change touches no other call site. **Open record:** changing an *intent kind* after creation means rebuilding the Closure (no mutation API) — deliberate (values are immutable; replay depends on it), but a viscous corner worth knowing.

### 2.2 Hidden dependencies (links not visible at the point of use)

**Finding: the graph makes most dependency first-class queryable** — `PX_REL_DEPENDS_ON` derivation is `px_query`-able (against React's dependency arrays, which are promises, not data). **The concentrated cost:** the **last-declared-first z-order rule** — on a region with multiple AFFORDS edges, the newest declaration wins (`px_region` registry scan, newest first). The winning edge is not marked at the call site; the reader must know the registry order. This rule is pinned by tests (`test_v08` h4, `test_wheel` w5-w6) and stated wherever the registry is documented — hidden from the eye, visible from the discipline. Green's vocabulary names it precisely; the mitigation is documentation + pins, which is the repo's standing posture for hidden state.

### 2.3 Premature commitment (decisions required early)

**Finding: real, and priced in.** `px_closure_new` requires the goal string and the `PX_INTENT_*` kind up front; the interaction's semantic class is committed at creation. React's `onClick` defers all commitment (a bare callback) — low commitment, but the price is that intent is unauditable. Planex's five-kind vocabulary (ASSERT / REQUEST / PROMISE / DECLARE / EXPRESS — Winograd/Flores speech acts) keeps the early commitment small and closed, and the intent-as-value pillar (`canonical/intent.md`) is the argument that the commitment is worth making early. **Verdict:** a deliberate, pillar-backed cost, not an accident.

### 2.4 Progressive evaluation (checking partial work)

**Finding: the strongest dimension.** Every example carries a byte-compared `.expected` output (`make check-examples`, 17 binaries); the headless backend scripts interaction (`'t'`, `'a'`, `'w'`, `'m'` entries — the "a channel is only testable if its event class is scriptable headless" rule); `px_loop_step` is single-step inspectable. An author can render, compare, and replay partial work at any moment without a display. The expected-output gate is the enforcement of this dimension, not just its support.

### 2.5 Role expressiveness (names say what things do)

**Finding: strong.** The `px_rel_kind` vocabulary (BESIDE / DEPENDS_ON / TRIGGERS / VARIES_WITH / AFFORDS / CONTAINS — six shipping kinds, plus three v3 prototype kinds) names each relation's role; the intent kinds name speech acts; `px_wheel_intent` / `px_adjust_intent` / `px_pointer_intent` name their channels. The audit checked this dimension's claims against `px_rel_kind` in `include/planex/planex.h` — which is how it caught the `PX_REL_BELOW` drift (below).

### 2.6 Abstraction gradient (the slope from concrete to abstract)

**Finding: steep, deliberately.** The first button requires all seven abstractions (there is no widget layer — `non-goals.md`); the compression metric's AEL bands (≤ 10 compressed / 10–25 decompressing / > 25 catastrophic) police the *steepness's payoff*, not the entry cost. Compensations in place: the how-to ladder (`docs/how-to/create-a-button.md`), 17 examples with expected outputs, the tutorials. The gradient is the library's thesis, stated as a cost curve.

### 2.7 Diffuseness / compression (how many tokens per goal)

**Finding: governed by a purpose-built mechanism** — the Planex Compression Metric v0.1 (`make check-compression`; AEL = example LOC / distinct px_* calls, CI-blocked above 25.0; aggregate LLE > 0.3). This dimension was the repo's first implicit cognitive-dimension governance; the audit's contribution is only naming it as such.

### 2.8 Error-proneness (syntax invites slips)

**Finding: the largest historical slip source has a two-layer defense.** Region labels are C strings (`PX_REGION_LABEL_MAX` 64, NUL included) — a typo'd label used to fail silently at click time (ADR-0017's known issue). ADR-0033's label defense: the `APP_L_*` constant-table convention (a typo'd macro cannot compile) + `px_region_find_by_label` at setup (a NULL names the typo'd label visibly). The enum-typed surfaces (rel kinds, intent kinds, named keys `PX_KEY_UP`… at 0x1001–0x1004, above every backend keycode range so raw codes cannot alias them) are compile-time protected. Remaining: plain-`strcmp` comparisons outside the convention — documented as convention-bounded, not machine-enforced.

### 2.9 Hard mental operations (what must be reasoned, not read)

**Finding: two candidates, both externalized.** (a) The z-order rule (also §2.2) — the reader recomputes "which edge wins" mentally; externalized by tests and headless scenario replays. (b) Undo/redo through the reverse stack (ADR-0029: redo is the same mechanism read backward) — the invariant reasoning is genuinely harder than an audit log replay; externalized by the randomized property run (V3, 200 sequences × 60 steps against an independent reference model). Where the API asks for hard reasoning, it ships a machine that does the reasoning instead.

### 2.10 Secondary notation (free-layout meaning: comments, alignment, structure)

**Finding: channel-side yes, API-side no.** The C source surface has no free-layout semantics beyond C's own; but the expected-output files ARE a secondary notation — the ASCII frame, the a11y tree text, and the log lines render state spatially, which is how `.expected` reviews work (a reviewer sees a misaligned button before naming the offending Estimate). The audit records this as an under-theorized strength of the headless channel design.

## 3. Summary table

| Dimension | Standing | Governing mechanism (repo hook) |
|---|---|---|
| Viscosity | low | one-edge routing (ADR-0021/0031/0034); open: Closure immutability |
| Hidden dependencies | moderate | queryable graph; last-declared-first pinned (`test_v08` h4, `test_wheel` w5) |
| Premature commitment | priced in | `PX_INTENT_*` vocabulary; intent-as-value pillar (`canonical/intent.md`) |
| Progressive evaluation | strong | `make check-examples`; headless script; `px_loop_step` |
| Role expressiveness | strong | `px_rel_kind` (9 kinds); intent kinds; channel-named value types |
| Abstraction gradient | steep, deliberate | AEL bands; how-to ladder; 17 examples |
| Diffuseness | governed | compression metric (`make check-compression`) |
| Error-proneness | governed | label defense (ADR-0033); enum-typed surfaces |
| Hard mental operations | externalized | z-order tests; V3 undo/redo property run vs reference model |
| Secondary notation | channel-side only | `.expected` ASCII frames as spatial rendering |

## 4. Bycatch: the audit's evidence check found two doc drifts

Cross-checking dimension 2.5 (role expressiveness) against `px_rel_kind` in `include/planex/planex.h` found two documents claiming a `PX_REL_BELOW` relation kind that does not exist in the enum (`docs/concepts/state/architecture.md`: "helpers that build spatial Relations (`PX_REL_BESIDE`, `PX_REL_BELOW`)"; `docs/reference/ui-pattern-corpus.md`: "`PX_REL_BELOW` cover fixed layout"). The `px_layout_below` helper is a pure geometric function and builds no Relation. Both fixed in the same landing, with audit notes in place; the glossary's `PX_REL_*` entry was rewritten to mirror the enum exactly (six shipping + three v3 prototype kinds, in enum order). No gate currently machine-checks enum-claim pairs like this — a candidate for a future freshness extension, registered as an open record here.

## 5. What this audit does NOT claim

This audit does not rank Planex against other libraries (that is the comparative study's job), does not propose API changes (any change proposed by future readers of this page goes through the ADR process), and does not treat dimension standings as verdicts — Green & Petre's dimensions are trade-off axes; a notation optimizes some at the price of others. The audit's own stance is the repo's: name the cost, say who pays it, and machine-check the claim.
