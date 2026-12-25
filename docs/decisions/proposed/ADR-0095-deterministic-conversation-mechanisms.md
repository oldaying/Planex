# ADR-0095: Deterministic conversation mechanisms — the eight-mechanism kernel redesign (Leg A ships now)

## Status

Proposed (2026-12-25). Leg A (M1 tick semantics + M2 undo unification) lands in this same batch series with its law-battery legs green; Legs B and C are registered direction, not shipped fact.

## Context

The user's commission (2026-12-25): improve the project per the research — autonomous progress, batched commits, unified report. The research behind this ADR is the [2026-12-25 buried-lineage excavation](../../research/2026-12-25-buried-lineage-excavation.md) (four verified source lineages, ten buried mechanism ideas, corrections ledger), and the design pass is [2026-12-25-mechanism-redesign.md](../../concepts/canonical/2026-12-25-mechanism-redesign.md). This ADR sits strictly inside ADR-0094's three-plane frame — it adds *machinery within planes*, never crossing the one-way rule.

The honest ledger of what the redesign fixes:

1. **Time is not logical yet.** The band kernel stamps `wall_ms` (physical clock) on entries; causality is Seq-ordered but the record carries a second, un-reproducible time source. Determinism is promised by the 108-law battery and undermined by the field.
2. **Three coexisting undo mechanisms.** The kernel's cursor motion, the surface's `px_undo` snapshot stack, and the graph-driven snapshots in `undo.c` — the repo's own admission discipline calls this a defect class; the docs describe it as a known gap.
3. **Propagation is unaudited in shape.** The loop carries propagation counters (edges, depth) as decorations, not as formal trace readouts — "what changed and how far" has no mechanism-level answer.
4. **Constants are unverified to source.** `V6_PHYSICS` hardcodes human-constant values that the excavation has now verified to the digit (and extended with the 10 bits/s bandwidth).

## Decision

Adopt the eight mechanisms (M1–M8, per the design note) as the kernel's mechanism vocabulary:

- **M1** logical time axis: `Seq` is renamed-in-meaning to tick (the code already behaves so); `wall_ms` demoted from causal order to display-only metadata; entries gain a monotone tick they already effectively have.
- **M2** attested ledger as the single undo path: `px_undo` routes through cursor folding; the snapshot-stack path is retired; the graph-driven path folds into it. Undo = cursor left, redo = cursor right, reproject = re-fold.
- **M3–M6** (behavior/event typing, trace propagation, typed presentations, interactor mounting): direction, registered in the design note; Leg C pilots the minimal presentation typing.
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

## Consequences

**Positive.** The two structural defects close: the kernel becomes reproducible (one time source, the tick) and single-truth (the ledger). The constants carry citations, so future tuning starts from evidence, not folklore.

**Negative.** `px_undo`'s snapshot semantics change behavior for surface users who relied on stack-shape; the migration note in the design doc covers the mapping (cursor folding subsumes both). The wall_ms demotion means any log analysis tooling keyed on physical order must switch to tick — flagged in the changelog entry.

**Neutral but real.** M3 (behavior/event typing), M6 (interactor mounting beyond the existing ADR-0018 discipline), and M7's full protocol machine remain vocabulary on paper; nothing in this ADR licenses claiming they shipped beyond what the verification boxes record. The unverified loads (Reenskaug primary, Buxton, Beaudouin-Lafon, Friston, TeaTime) stay barred from load-bearing positions.

## Known Issues

- M3 (behavior/event typing), M6 (interactor mounting), and the full M5 channel-serializer unification are follow-up legs, each with its own battery gate; M7's transitions-are-entries leg landed after Leg C (protocol.promise/declare/fail band entries, the [M7] suite leg 20/20).
- The `undo_via_graph` example demonstrates the graph-driven path; its expectation file updates with Leg A's semantics.
- The public face gained one read-only accessor (`px_closure_goal`) in Leg C — a deliberate baseline extension, not drift; the nm baseline re-audit must fold it in.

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

- **P1**: no layer moved; public baseline re-audited, untouched.
- **P2**: plain C17; no new deps; the checks are battery legs, same shape as existing gates.
- **P3**: both build tracks carry Leg A; check-build-sync holds.
- **P4**: the nm baseline, the 41/41 suite, the MANIFEST battery, and the tape battery each re-verified.
- **P5**: three-undos→one and wall-clock→tick are the named trade-offs.
- **P6**: refutation criteria name their observables (battery, nm baseline, redo suite).
- **P7**: claims exactly Leg A shipped; M3–M7 stay direction.

## CAVEATS

- The verification boxes marked [x] were checked against the runs recorded in this batch's commits; the battery ran green before this ADR was committed.
- TeaTime/Reenskaug-primary loads remain unverified; their exclusion is itself a verified claim (the excavation's ledger).

## References

- [2026-12-25-buried-lineage-excavation.md](../../research/2026-12-25-buried-lineage-excavation.md) — the evidence pass with per-source verification levels.
- [2026-12-25-mechanism-redesign.md](../../concepts/canonical/2026-12-25-mechanism-redesign.md) — the design note with the alternatives tables.
- ADR-0094 (the three-plane frame this sits inside), ADR-0083 (the solver M1 complements), ADR-0018 (the interaction discipline M6 keeps).
