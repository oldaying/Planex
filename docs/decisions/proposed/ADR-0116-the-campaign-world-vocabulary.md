<!--
freshness: { owner: "oldaying", reviewed: "2026-12-29" }
-->

# ADR-0116: The campaign's world vocabulary — the fuzz harness learns the session

## Status

Proposed (2026-12-29)

## Context

ADR-0114 landed the world session with the campaign green — but green on the OLD vocabulary: the harness drew sixteen ops, none of them K1–K4's. The world session's battery (44 new laws) pins each mechanism in isolation; the conjunction discipline — undo mid-turn, compaction under an open turn, machine acts crossing a turn's base, settlement reading a turn in flight, the fold parsing whatever the raw gate feeds it — was owed to the campaign, exactly as ADR-0101's Known Issues once owed the protocol-handle machinery and ADR-0109 paid it. The pattern is ADR-0090's template: the vocabulary grows leg by leg, each drawn like any other op under the twin oracle.

The specific conjunctions this leg owes:

- **A turn open ACROSS ops** — the harness's turn lives in harness state (not one op's scope), so undo/redo, frames, compaction, and machine acts can all interleave with a gesture in flight. The stale-read refusal (K2's loudest law) fires only when another actor crosses the turn's base — a state a one-op turn can never reach.
- **Settlement reading the presented world** — a registered derive ("total": the membership plus the x fields) recomputes against the visible present PLUS the open turn's buffered acts; mid-gesture movement of a derived value is the direct-manipulation stance's own claim.
- **The fold meets the raw gate** — `world_commit` accepts any one-line payload; a raw `world.*` kind with a hand-forged payload (absurd ids, truncations, non-JSON) is app misuse the fold must still survive, because the ledger is the truth and the fold does not get to refuse what the ledger holds.

## Decision

1. **Six new ops join the draw (16 ops → 22)**, every parameter drawn once and applied to both twins (the harness's own law): `world_create` (the mint; "blob" draws the unregistered-type refusal; a locked variant seeds the affordance state), `world_act` (verb/id draws include absent, unafforded, and bogus), `world_erase`, **the turn** (open in one op, stepped in later ops: buffer acts, buffered creates — the mint-at-buffer-time, reads into the read-set, commit, the actor's force override, abort, the conflicts query), `world_settle` + the derive probe, and `world_affordances` (the list compared verb-for-verb across twins).

2. **The turn is harness state, not op scope**: a turn opened in one op stays open across arbitrary interleavings, so the campaign's own library (undo, redo, frames, compaction, dispatch, raw commits, protocol steps) crosses its base at will. The stale-read refusal, the CONFIRM state, force-after-refusal, and abort-after-machine-acts are all reachable — and all twin-checked.

3. **The raw world kinds feed the fold's parser adversarially**: the commit op's kind pool gains `world.create`/`world.act`/`world.erase`; when drawn, the payload comes from an adversarial pool (valid shapes with absurd or negative ids, `{"id":` truncated, `not json`, `{}`) or a parameterized id/fields pair. The mint is never consulted on this path — a hand-forged identity is exactly the app misuse the fold must fold anyway.

4. **Invariants I10 and I11**: while a turn is open, its state and status twin-agree after every op; a buffered create's minted id twin-agrees (deterministic even when an abort will spend it); **abort leaves the ledger byte-identical** (dump before == dump after); settle twin-agrees on the evaluated count and the derive's value, and the derive is clean on both twins right after. Battery count unchanged (188 — ADR-0114 pinned the semantics; this leg pins the conjunction), mutant baseline unchanged (17/17), version **v0.20.1**.

## Essence Check

### Q1. Which essence axis does this decision affect?

The audit axis's verification half: the campaign's conjunction coverage now spans the whole public face. No mechanism axis moves — zero kernel lines changed (the diff is one file: the harness). The lineage is the campaign's own, made specific: the twin oracle is observation equivalence made mechanical — C.A.R. Hoare, *Communicating Sequential Processes*, Prentice Hall, 1985 (two processes equivalent iff no observation can distinguish them; every campaign step is one more observation applied to two kernel copies), the citation ADR-0101 founded the campaign on; and the vocabulary this leg draws descends from Harris, Marlow, Peyton Jones & Herlihy, "Composable Memory Transactions", PPoPP'05 — the validate-before-install rule whose failure mode (another actor crossing the transaction's base between read and install) is precisely the interleaving the campaign now generates instead of assuming.

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: one harness, one oracle (the twin), the vocabulary now whole — "the campaign covers the kernel" is true again after two legs of being half-true. The adversarial pool documents the fold's robustness contract in eleven lines of literals anyone can read. Cost: none beyond the harness's own complexity (six ops, two invariants — the pattern's marginal cost).

### Q3. Is there a gap between the claim and the implementation?

The claim "the vocabulary now covers the session" is pinned by a probe run (an instrumented copy counting path executions: ~8.7k creates, ~8.7k turn steps, ~8.6k settles per 3k iterations, with 322 turn commits, 14 stale-read refusals, and 1,232 aborts observed) — the ops fire and the interesting states are reached, not just compiled. The honest residual is A7's standing one: random-walk coverage, not guidance — the campaign cannot TARGET states; and the derive topology is one flat "total" (derived-on-derived chains are the battery's, not yet the campaign's).

### Q4. What is the cost, and who can verify it?

Seconds per 20k iterations (the nightly budget unchanged); the sanitizer tier doubles it. Anyone verifies with `make fuzz_world` and the probe copy's counts (the recipe is in the ADR's Verification).

### Q5. What are the counterexamples?

A caller wanting the campaign to find semantic bugs (wrong values that are still deterministic): refused — the twin oracle pins determinism and conjunction, not semantics; semantics are the battery's office (the division ADR-0090 drew). A caller wanting a JSON grammar fuzzer for the raw payloads: a different campaign architecture (coverage-guided), registered as future work, not smuggled into the twin.

## Verification

- `make fuzz_world` — 20,000 iterations, all invariants held (two seeds: 12648430, 20260101).
- ASan+UBSan builds of the harness: 2,000 + 5,000 iterations, clean, no leaks.
- The path-coverage probe (an instrumented copy, not committed): per 3k iterations — creates 8,723; world acts 8,856; erases 8,652; turn steps 8,701 (commits ok 322, stale-read refusals 14, aborts 1,232, forces 2,530); settles 8,631; affordance probes 8,815. The stale-read refusal firing at all is the conjunction proof: machine acts crossed an open turn's base.
- `make test` — 188/188 laws unchanged (zero kernel lines touched; the battery is the no-semantic-change proof).
- `scripts/mutation_baseline.sh` — 17/17 (the mutants' sed patterns bind kernel lines this leg did not touch).
- Gates: build-sync, docs, essence, deprecation, compression, links, sections, lifecycle, terms, orphans — all green.

## Consequences

### Positive

The campaign's claim is whole again: every public face — ledger, protocols, windows of state machinery, and now the world session — is drawn under the twin oracle. The stale-read refusal, the CONFIRM/force state machine, abort's byte-identity, mid-gesture settlement, and the fold's tolerance of forged payloads are all conjunction-covered, nightly.

### Negative

The RNG stream changed (the op draw widened to 22): every seed now walks a different path than it did at v0.20.0 — reproducibility is per-version, not cross-version (it always was; the seeds' printed values still pin the run).

### Neutral but real

The adversarial raw payloads make the fold parse garbage by design — if a future kernel change makes the fold crash on malformed payloads, the campaign will say so loudly (that is the pool's purpose, not a defect).

## Known issues

- **Issue**: the twin oracle cannot catch semantic errors that are deterministic (both twins wrong together). **Why accepted**: ADR-0090's division of labor — semantics are the battery's office, conjunction and determinism the campaign's. **Tracking**: none (this IS the design). **Mitigation**: the battery's K-laws pin every mechanism's semantics.
- **Issue**: one flat derive ("total"); derived-on-derived topologies are not drawn. **Why accepted**: the settlement machinery's conjunction (settle against the presented world, the turn's buffered acts moving it) is covered with the flat form; the chain topology adds ops for marginal conjunction. **Tracking**: a later vocabulary leg if the derive face grows. **Mitigation**: the battery's K3 chain laws pin the topology's semantics.

## Alternatives Considered

### Battery laws for the conjunction corners instead

What: pin "compaction while a turn is open, then commit" etc. as battery laws. Why rejected: the battery pins isolation (one law, one claim, deterministic script); arbitrary interleavings are the campaign's office — a battery of hand-written conjunctions is a list of the interleavings the author imagined, which is exactly the coverage the twin oracle exists to replace.

### A dedicated world-session fuzzer

What: a second harness dedicated to K1–K4. Why rejected: one harness, one oracle, one vocabulary that grows by ops (ADR-0090's template held through ADR-0109's handle leg). Two harnesses double the nightly budget to re-cover the shared interleavings.

### A JSON-grammar fuzzer for the raw payloads

What: generate structured malformed payloads by grammar. Why rejected: the adversarial pool's eleven literals reach the parser's failure modes (truncation, non-JSON, absurd ids) at bounded cost; a grammar fuzzer is coverage-guided machinery — a different campaign architecture, registered as the A7 residual it already is.

## Refutation Criteria

This decision is wrong if: (a) the campaign's new ops ever make twins disagree (evidence: any FUZZ FAIL line — then the kernel is non-deterministic in the session, and K1–K4's own laws are false); (b) the fold crashes or leaks on the adversarial pool (evidence: any sanitizer finding — then the fold's robustness claim is false and this leg found its bug); or (c) the probe shows a path family at zero across long runs (evidence: counters pinned at 0 — then the "vocabulary covers the session" claim is overread and the draw needs re-weighting).

## Regression Clause

If a successor reopens this decision, the invariants that survive: the twin oracle stays the campaign's only semantic-free oracle; world ops are drawn like any other op (never scripted around); the adversarial raw-payload pool grows with the parser it feeds. A successor may add guidance, a grammar fuzzer, or derived-on-derived draws; they may not move semantic assertions into the harness (that is the battery's office) or split the harness per feature.

## Paradigm Check

### P1. What problem does the system solve?

Coupling through a shared record; the campaign now proves the record's newest tenants (objects, turns, settlement) survive every interleaving the older tenants can produce.

### P2. What are the system's boundaries?

Unchanged; the harness is a consumer, and the kernel changed zero lines for it — the boundary held without flexing.

### P3. What are the system's primary abstractions?

Unchanged (eight laws, four faces); this leg only aimed the existing verification instrument at them.

### P4. What is persistent, what is transient?

The campaign's vocabulary is persistent repo state; the seeds' walks are transient (re-drawn per version). Nothing in the kernel.

### P5. Who may change what? (the permission model)

Unchanged — the harness holds no kernel state; the turn pointers are its own harness state, mirroring the session's own single-turn contract.

### P6. How does the system perceive itself?

By folding its ledger — and now the fold's tolerance of garbage is an asserted property (the adversarial pool is the assertion, the twins its oracle).

### P7. Through what channel does a human perceive change?

None — this leg is invisible by design; its whole effect is what does NOT happen (no crash, no divergence, no invariant break) on the nightly runs that follow.

## CAVEATS

- "The campaign covers the world session" is TRUE for the drawn vocabulary and the twins' determinism; it is NOT a semantic proof (the battery owns semantics — ADR-0090's division).
- The stale-read refusal fired 14 times per 3k iterations by probe — real but rare; the rate is the conjunction's honest measure, not a promise of density.
- The probe copy is not committed (an instrumented one-off; the recipe and counts are recorded here because reproduction is two commands).

## HISTORY

- 2026-12-29: Proposed and landed in one batch (the campaign's world vocabulary; v0.20.1). The probe discipline was the leg's own scar: the first probe-instrumentation placed its counters between case labels — dead code after every case's `break` — and reported all six op families at zero while the in-body counters (aborts, commits) counted happily; the instrumented copy was rebuilt with in-body counters before any coverage claim was written down. The first sanitizer runs (2k + 5k iterations, two seeds) and two 20k plain runs were green with zero kernel changes — the fold survived every adversarial payload the pool could forge.

## References

- Code: [tests/fuzz_world.c](../../../tests/fuzz_world.c) (the six ops, the fixtures, I10/I11, the adversarial pool); nothing else — zero kernel lines changed
- The template: ADR-0090 (the dual-driver campaign and the twin oracle); ADR-0101 (the Acta repointing and the vocabulary-deferral habit); ADR-0109 (the handle vocabulary — this leg's direct predecessor in pattern)
- The vocabulary being drawn: ADR-0114 (K1–K4; the battery pinned the semantics this leg's campaign now conjunction-covers)
- The fold's robustness stake: ADR-0103 (the gate's text invariants — one line, no pipe — that bound what the adversarial pool can still forge)
