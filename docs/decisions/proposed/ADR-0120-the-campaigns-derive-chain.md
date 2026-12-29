<!--
freshness: { owner: "oldaying", reviewed: "2026-12-29" }
-->

# ADR-0120: The campaign's derive chain — the derived-on-derived topology, drawn

## Status

Proposed (2026-12-29)

## Context

ADR-0116 registered the honest residual itself: "one flat derive (`total`); derived-on-derived topologies are not drawn. The settlement machinery's conjunction is covered with the flat form; the chain topology adds ops for marginal conjunction." The battery pins the chain's semantics in isolation (K3's derived-on-derived laws: dependencies ensured first, the value stamp as the dependency, the cutoff riding the chain); the campaign — the repo's only instrument for *arbitrary interleavings* — never reached the topology.

The residual matters because the chain is where K3's discipline is least obvious: a settle must ensure the base derive before the reading derive evaluates (the re-entrant `world_read_derive` calls `derive_ensure` mid-evaluation), the cutoff must not propagate an unchanged base, and a cycle introduced through the chain must refuse. None of these interacts with the flat form's states; all of them interact with the same conjunctions the campaign already draws (undo, turns in flight, compaction refusals, restore). The marginal cost is one derive function and one invariant — the pattern's own shape: the vocabulary grows leg by leg.

## Decision

1. **A second derive joins the campaign's registration: `"total-plus"`, reading `"total"` through the tracked reader** (`world_read_derive` inside the derive's own evaluation — the re-entrant ensure path, the chain's actual code shape). Plus-one over the base: the composition is checkable as an arithmetic relation, not just twin-equality.

2. **Invariant I12 extends the settle op**: the chain's value twin-agrees, composes (`total-plus == total + 1`), and is clean on both twins right after settle — the derived-on-derived topology now under the twin oracle at every interleaving the campaign generates.

3. **Version v0.21.3** (campaign-only: no kernel lines changed, battery and mutants unchanged at 203/20). ADR-0116's registered residual closes: the campaign's vocabulary now spans the settle face's public topology.

## Essence Check

### Q1. Which essence axis does this decision affect?

The audit axis's verification half — the settle face's topology coverage becomes complete (flat and chain). The tradition is the one K3 descends from: Mokhov, Mitchell & Peyton Jones, "Build Systems à la Carte", JFP 30 (e3), 2020 — the chain is the build graph's edges, and minimality ("at most once, only on changed inputs") is exactly what the value-stamp cutoff buys on it; the campaign now asks the question over arbitrary interleavings, which is what the paper's scheduler/rebuilder separation is *for*.

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: "the campaign covers settlement" is now true of the whole public topology, not the flat slice; the chain's composition check (plus-one) documents the re-entrant ensure path in eleven lines anyone can read. Cost: one more derive name in the harness — the pattern's marginal cost, paid once.

### Q3. Is there a gap between the claim and the implementation?

The claim "the chain is drawn" is pinned by the checks themselves firing (the settle op runs on every iteration; the chain's values are checked every time it draws). The residual honesty: the chain is *one* link (depth two), not an arbitrary DAG — depth-two covers the re-entrancy, the stamp-as-dependency, and the cutoff-through-the-chain; deeper chains add no new mechanism, only length.

### Q4. What is the cost, and who can verify it?

One ensure per settle for the second derive. Anyone verifies with `make fuzz_world` (I12 checks print on failure; the composition check is arithmetic, not just equality).

### Q5. What are the counterexamples?

A caller wanting the campaign to construct adversarial chains (cycles through the chain): refused — cycle *construction* is the battery's office (isolation, deterministic script); the campaign draws what its vocabulary reaches, and a random chain cycle is a state the twins would still have to agree on — nothing more is owed. A caller wanting depth-N chains: depth two is the mechanism; length is not a mechanism.

## Verification

- `make fuzz_world` — 20,000 iterations (seeds 12648430, 20260101), all invariants held including I12.
- ASan+UBSan build: 5,000 iterations clean, no leaks.
- `make test_world` — 203/203 unchanged (zero kernel lines touched; the battery is the no-semantic-change proof).
- `scripts/mutation_baseline.sh` — 20/20 unchanged.
- All gates green (build-sync, docs, essence, deprecation, compression, links, sections, lifecycle, terms, orphans).

## Consequences

### Positive

The settle face's public topology is conjunction-covered; ADR-0116's registered residual closes; the re-entrant ensure path (the chain's least-obvious code) runs under the twin oracle at every interleaving.

### Negative

The RNG stream changed again (the harness's registration is per-version state); reproducibility remains per-version, as it always was.

### Neutral but real

One more derive in the harness's fixed registration — the campaign's draws are unchanged (the settle op covers both derives).

## Known issues

- **Issue**: depth-two chain only. **Why accepted**: depth two exercises every mechanism (re-entrant ensure, value-stamp dependency, cutoff propagation); deeper chains repeat the same edges. **Tracking**: none. **Mitigation**: the battery's K3 chain laws pin the semantics at whatever depth.

## Alternatives Considered

### A battery law for the chain under interleavings

What: hand-scripted undo/turn/compaction sequences around a two-link chain. Why rejected: the battery pins isolation; interleavings are the campaign's office (ADR-0090's division, restated at every vocabulary leg — a list of the interleavings the author imagined is what the twin oracle exists to replace).

### A random chain topology (a third derive, sometimes reading the second)

What: draw the graph itself. Why rejected: the registration is fixed per campaign (a stable vocabulary is what makes nightly trends comparable); a random graph would make the coverage claim unstatable. Depth two is a stable, checkable topology.

## Refutation Criteria

This decision is wrong if: (a) the chain ever twin-disagrees (evidence: any I12 failure — then the chain is non-deterministic and the battery's chain laws are false); (b) the composition check ever fails (evidence: `total-plus != total + 1` — then the re-entrant ensure path returned a stale base, the worst class); or (c) the chain is dirty after a settle that evaluated it (evidence: the clean-check failing — the generation bookkeeping broke).

## Regression Clause

If a successor reopens this decision, the invariants that survive: the chain is drawn through the public reader (never by direct internal calls); the composition check is arithmetic, not just equality; the registration stays fixed per campaign version. A successor may add depth, adversarial payload chains, or cycle construction; they may not move semantic assertions into the harness.

## Paradigm Check

### P1. What problem does the system solve?

Coupling through a shared record; the chain is the record's derived-on-derived coupling, now proven deterministic under arbitrary interleavings.

### P2. What are the system's boundaries?

Unchanged; zero kernel lines.

### P3. What are the system's primary abstractions?

Unchanged (eight laws, five faces); this leg only aimed the instrument at the settle face's full topology.

### P4. What is persistent, what is transient?

The registration is persistent harness state; the walks are transient. Nothing in the kernel.

### P5. Who may change what? (the permission model)

Unchanged — the harness holds no kernel state.

### P6. How does the system perceive itself?

By folding its ledger; the chain is two folds over one fold, and the campaign now proves the composition agrees.

### P7. Through what channel does a human perceive change?

None — invisible by design; its effect is what does not happen on the nightly runs.

## CAVEATS

- "The campaign covers the chain" is TRUE for depth two; deeper DAGs are the same edges repeated, not new mechanism.
- The chain is registered, not drawn: the settle op always evaluates both — coverage is per-iteration, not probabilistic.
- I12's composition check assumes plus-one; a future harness change to the fn must carry the check with it.

## HISTORY

- 2026-12-29: Proposed and landed in one batch (the campaign's derive chain; v0.21.3). The leg closed its own registered residual — ADR-0116's Known Issues said the flat form covered the machinery and named the chain as what was missing; the first draft's patch script aborted on a stale header anchor before writing anything (its three earlier replaces died with it — the harness ran green because nothing had changed), caught by re-reading the block and re-anchoring before any run was claimed as evidence.

## References

- Code: [tests/fuzz_world.c](../../../tests/fuzz_world.c) (`d_total_plus`, the registration, I12's checks); nothing else — zero kernel lines changed
- The topology's semantics: ADR-0114 (K3: `world_read_derive` ensures the dependency first; the value stamp as the dependency; the cutoff) — the battery pins it; this leg's campaign draws it
- The tradition: Mokhov, Mitchell & Peyton Jones, "Build Systems à la Carte", JFP 30 (e3), 2020 — the build graph's edges and minimality on them; the scheduler/rebuilder separation is what the twin oracle operationalizes
- The deferral being paid: ADR-0116's Known Issues (the flat-derive residual, closed here); ADR-0090/0101/0109/0116 — the vocabulary-grows-leg-by-leg pattern this completes
