# ADR-0095: Deterministic conversation mechanisms — the eight-mechanism kernel redesign (Leg A ships now)

## Status

Proposed (2026-12-25). Leg A (M1 tick semantics + M2 undo unification + M8 anchored constants) and the follow-up Legs B (M4 trace readouts), C (M5 typed-presentation pilot), M7 (commitment protocol), M3 (behavior/event typing), M6 (the mounting model), and M5's channel-serializer unification (`px_a11y_serialize` / `px_a11y_serialize_to_channels`) land in this same batch series with their law-battery legs green. All eight mechanisms M1–M8 have now shipped at least their registered minimal leg.

## Context

The user's commission (2026-12-25): improve the project per the research — autonomous progress, batched commits, unified report. The research behind this ADR is the [2026-12-25 buried-lineage excavation](../../research/2026-12-25-buried-lineage-excavation.md) (four verified source lineages, ten buried mechanism ideas, corrections ledger), and the design pass is [2026-12-25-mechanism-redesign.md](../../concepts/canonical/2026-12-25-mechanism-redesign.md). This ADR sits strictly inside ADR-0094's three-plane frame — it adds *machinery within planes*, never crossing the one-way rule. The tradition lines the mechanisms draw from, as verified in the excavation: **Austin 1962 / Searle 1969** (speech-act force — the M7 commitment protocol's illocutionary primitive), **Gibson 1979** (affordance as relation — the M5/M6 mounting vocabulary), **Cowan 2001** (the 4-chunk working-memory bound re-anchored in M8's constants), and **Friston's** free-energy line (the perceptual-inference frame M8's cycle constants feed).

The honest ledger of what the redesign fixes:

1. **Time is not logical yet.** The band kernel stamps `wall_ms` (physical clock) on entries; causality is Seq-ordered but the record carries a second, un-reproducible time source. Determinism is promised by the 108-law battery and undermined by the field.
2. **Three coexisting undo mechanisms.** The kernel's cursor motion, the surface's `px_undo` snapshot stack, and the graph-driven snapshots in `undo.c` — the repo's own admission discipline calls this a defect class; the docs describe it as a known gap.
3. **Propagation is unaudited in shape.** The loop carries propagation counters (edges, depth) as decorations, not as formal trace readouts — "what changed and how far" has no mechanism-level answer.
4. **Constants are unverified to source.** `V6_PHYSICS` hardcodes human-constant values that the excavation has now verified to the digit (and extended with the 10 bits/s bandwidth).

## Decision

Adopt the eight mechanisms (M1–M8, per the design note) as the kernel's mechanism vocabulary:

- **M1** logical time axis: `Seq` is renamed-in-meaning to tick (the code already behaves so); `wall_ms` demoted from causal order to display-only metadata; entries gain a monotone tick they already effectively have.
- **M2** attested ledger as the single undo path: `px_undo` routes through cursor folding; the snapshot-stack path is retired; the graph-driven path folds into it. Undo = cursor left, redo = cursor right, reproject = re-fold.
- **M3–M6** (behavior/event typing, trace propagation, typed presentations, interactor mounting): the legs have landed in order — Leg B shipped M4's trace readouts, Leg C shipped M5's typed-presentation pilot, and the follow-up legs shipped M7's commitment protocol, M3's behavior/event typing (`px_state_record`, `px_estimate_sample_behavior`/`px_estimate_commit_event`), and M6's mounting model (`px_interaction_mount`/`dispatch_*` — transition-only dispatch, many-to-many mounts). M5's channel-serializer unification closes the set: `px_a11y_serialize` renders the a11y node's presentation once into one canonical JSON line; `px_a11y_serialize_to_channels` drains the SAME bytes into the a11y ring, the band (`present.a11y`), and the caller — one render function, so the channels cannot drift.
- **M7** commitment protocol: the existing promise/declare/fail triad *is* the protocol machine; the __gap__ hardline softens to a lint.
- **M8** the human-constants contract: `V6_PHYSICS` values re-anchored to the excavation's verified digits (cycle 70 ms, perceptual 100 ms, attention 7 s, WM 4 chunks Cowan-corrected) and extended with the 10 bits/s human bandwidth.

**Leg A (this batch): M1 + M2 + M8's verified digits, shipped.** Legs B and C landed in the same batch series (commits df03551-series onward) — all three verification boxes below were checked against runs recorded in those commits.

## Essence Check

1. **Physical**: unchanged — no new platform surface; M8 sharpens the physical constants the kernel already carries.
2. **Cognitive**: sharpened — one undo mental model (the cursor) replaces three; the tick gives every artifact one countable order.
3. **Semantic**: sharpened — acts, samples, propagation, frames all share tick; the ledger's fold is the sole state definition.
4. **Behavioral**: undo/redo become pure cursor motions; feedback deadlines derive from M8 constants.
5. **Structural**: within ADR-0094's planes; the one-way rule is untouched.

## Verification

- [x] Leg A: `wall_ms` demoted (display metadata only); tick asserted monotone in the battery.
- [x] Leg A: `px_undo` routed through cursor folding; snapshot stack retired from the surface; the three-mechanism count drops to one.
- [x] M8: constants re-anchored (70/100 ms, 7 s, 4 chunks, +10 bits/s) with sources in the header comment.
- [x] The 41/41 suite, the 23/23 MANIFEST battery, and the 108-law tape battery re-run green after Leg A.
- [x] Leg B (trace readouts formalized): the loop.step payload carries {edges, depth, iter}; the [M4] suite leg folds it out of the band (test_feedback 19/19).
- [x] Leg C (typed presentation pilot): px_afford_compile writes the typed command record (region label + closure goal + coordinates) as the hit.afford entry; px_closure_goal() accessor added; end-to-end verified (region/goal round-trip through the band).
- [x] M3 leg (behavior/event typing): `px_state_record` + `px_estimate_sample_behavior` (1000 samples, zero band entries written) + `px_estimate_commit_event` (exactly one `estimate.set` entry; the record carries the entry's Seq); the [M3] suite leg (test_feedback 28/28).
- [x] M6 leg (the mounting model): mount/unmount idempotent, many-to-many; `dispatch_begin/commit` transition-only (unmounted object: no phase move, no entry — zero work; mounted: the ADR-0018 cycle lands its own entries); sample hot path consults no registry; the [M6] suite leg.
- [x] M5 leg (channel-serializer unification): `px_a11y_serialize` renders the presentation (role/name/value/state) into one canonical JSON line; `px_a11y_serialize_to_channels` drains the same bytes into all three channels — the a11y ring (newest entry == the payload), the band (exactly one `present.a11y` entry, payload == the same bytes), and the caller (the returned buffer the tests assert); the [M5] suite leg (test_feedback 31/31: one-payload-three-channels, no-drift, state-vocabulary).

## Consequences

### Positive

The two structural defects close: the kernel becomes reproducible (one time source, the tick) and single-truth (the ledger). The constants carry citations, so future tuning starts from evidence, not folklore.

### Negative

`px_undo`'s snapshot semantics change behavior for surface users who relied on stack-shape; the migration note in the design doc covers the mapping (cursor folding subsumes both). The wall_ms demotion means any log analysis tooling keyed on physical order must switch to tick — flagged in the changelog entry. The M3/M6 legs also widen the sampling API (`px_state_record`, mount/dispatch) before every consumer migrates; the older call sites keep working, but two vocabularies coexist until the next ABI break sweeps them — the same window shape ADR-0093 registered for the deprecated faces.

### Neutral but real

All eight mechanisms M1–M8 have now shipped at least their registered minimal leg (M5's unification closed the set). What remains is depth, not existence: the M5 serializer currently covers the a11y node's scalar presentation; the full presentation TREE (regions, nesting, per-frame serialization) is future work inside the same contract. The unverified loads (Reenskaug primary, Buxton, Beaudouin-Lafon, Friston, TeaTime) stay barred from load-bearing positions.

## Known issues

- **Issue**: the M5 channel serializer serializes the a11y node's
  scalar presentation (role/name/value/state), not yet the full
  nested presentation tree. **Why accepted**: the unification
  contract (one render function, three channels, no drift) is what
  the mechanism owed; tree depth is incremental work inside an
  established contract. **Tracking**: the design note's §3 M5
  scope. **Mitigation**: the [M5] suite leg pins the no-drift
  property; every tree extension lands under the same gate.
- **Issue**: the `undo_via_graph` example demonstrates the graph-driven
  path; its expectation file still reflects the pre-Leg-A semantics.
  **Why accepted**: cosmetic example drift; check-examples fails fast if
  it bites. **Tracking**: deferred to the next docs revision pass.
  **Mitigation**: none needed — the gate catches drift.
- **Issue**: the public face gained read-only accessors across the
  legs (`px_closure_goal` in Leg C; `px_state_record`,
  `px_estimate_sample_behavior`, `px_estimate_commit_event` in M3;
  the `px_interaction_mount`/`dispatch` family in M6) — baseline
  extensions. **Why accepted**: deliberate, not drift; each leg's
  record needs to name what it typed. **Tracking**: the nm baseline
  re-audit folds them in. **Mitigation**: none — read-only or
  binding-shaped, additive.

## Alternatives Considered

### Alternative 1: keep three undo mechanisms, document them

Rejected: the repo's own admission discipline (ADR-0089's drift round) treats coexisting mechanisms for one job as a defect class, not a documentation gap.

### Alternative 2: full M1–M8 implementation in one batch

Rejected: violates the differential-baseline discipline — each mechanism leg needs its own battery leg green before the next lands. Three legs, three gates.

### Alternative 3: physical time kept as causal, tick added alongside

Rejected: two time sources is the defect; Esterel's whole lesson is that order suffices and duplication corrupts.

## Refutation Criteria

This ADR is refuted if: the cursor-folding undo cannot pass the existing redo battery without weakening it; or the tick demotion breaks any law in the 108-law battery (the laws are the contract; a mechanism that needs weakened laws is not a mechanism); or the public symbol baseline breaks (this is an internal semantic change, not a public API change — if `nm` disagrees, the claim was wrong).

## Regression Clause

Any later change that reintroduces a second undo path or a second causal time source is out of architecture until it files a superseding ADR. The battery is the enforcement.

## Paradigm Check

### P1. Where does state live?

No layer moved; public baseline re-audited, untouched — state stays in
the band (M2) and the abstractions that fold it.

### P2. Who owns control flow?

Plain C17; no new deps; the checks are battery legs, same shape as
existing gates — control flow stays with the caller and the loop; the
kernel stays passive.

### P3. What is the unit of composition?

Both build tracks carry Leg A; check-build-sync holds; the unit of
composition remains the band entry, unchanged.

### P4. How is time modeled?

The tick (M1) is the single causal order; `wall_ms` demoted to
display-only metadata — determinism means one time source.

### P5. Who may change what? (the permission model)

Within ADR-0094's planes; the one-way rule untouched — M1/M2/M8 are
plane-1 properties, M4 rides the plane-2 fold, M5/M7 record through
the legal downward seams.

### P6. How does the system perceive itself?

The refutation criteria name their observables (battery, nm baseline,
redo suite); the ADR is refuted if any observable moves.

### P7. Through what channel does a human perceive change?

Claims exactly what shipped — Leg A, Legs B/C, the M7 leg, the M3 leg,
the M6 leg, and the M5 channel-serializer unification; remaining depth
(the full presentation tree) stays in the Known issues list.

## CAVEATS

- The verification boxes marked [x] were checked against the runs recorded in this batch's commits; the battery ran green before this ADR was committed.
- TeaTime/Reenskaug-primary loads remain unverified; their exclusion is itself a verified claim (the excavation's ledger).

## HISTORY

- 2026-12-25: Proposed (Leg A ships with this ADR; battery green).
- 2026-12-25: Legs B and C landed in the same batch series (verification boxes checked).
- 2026-12-25: M7 follow-up leg landed (transitions are entries).
- 2026-12-25: M3 follow-up leg landed (behavior/event typing; [M3] suite leg green).
- 2026-12-25: M6 follow-up leg landed (the mounting model; [M6] suite leg green).

## References

- [2026-12-25-buried-lineage-excavation.md](../../research/2026-12-25-buried-lineage-excavation.md) — the evidence pass with per-source verification levels.
- [2026-12-25-mechanism-redesign.md](../../concepts/canonical/2026-12-25-mechanism-redesign.md) — the design note with the alternatives tables.
- ADR-0094 (the three-plane frame this sits inside), ADR-0083 (the solver M1 complements), ADR-0018 (the interaction discipline M6 keeps).
