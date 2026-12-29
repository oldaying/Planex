<!--
freshness: { owner: "oldaying", reviewed: "2026-12-28" }
-->

# ADR-0101: The fuzz campaign, Acta leg — the twin-session oracle over random interleavings

## Status

Proposed (2026-12-28)

## Context

The limitations ledger's A7 row (v0.13.0) says it plainly: the nightly workflow's fuzzing slot — reserved since 2026-12-12, first tenanted by ADR-0090's `fuzz_edit_visual` — is EMPTY again, because ADR-0098 retired the legacy line the campaign fuzzed ("the fuzz harness retired with the legacy line"). The slot's promise and the tree's reality drifted apart in the removal's own changelog entry.

ADR-0090's Alternatives Considered already named this leg and deferred it with a reason worth re-reading: "Fuzz the tape kernel next (leg 2 candidate). Deferred, not rejected: the kernel's input surface is the API (append/fold/compact sequences), which the 108-law battery already walks deterministically; the text-visual stratum eats raw bytes from outside the process boundary, which nothing walked. Attacker reachability orders the legs." Two things changed since that deferral:

1. The bytes-from-outside stratum left the tree (archived at `legacy-band-kernel-2026-12-28`); the only kernel left IS the API-sequence surface the note called leg 2.
2. The battery is now 75 laws — but every one of them pins a law IN ISOLATION: a fixed script, one property under test. What no law pins is the CONJUNCTION under arbitrary interleavings: undo in the middle of a protocol, compaction between frames, dispatch after a truncation, render after a fold, an invalid justification at every cursor position. The 2026-12-28 compaction landing proved the class is real: the law block's own first draft found a sizet-underflow heap corruption that every individual law survived (ADR-0100's HISTORY records it). Random interleavings are exactly the shape of script a human does not think to write.

So the honest question this ADR answers: **what can a fuzz campaign assert about a kernel whose every output is deterministic by contract?** Not "no crash on weird bytes" (ADR-0090's stratum — gone). The answer is stronger and stranger: the campaign's oracle is DETERMINISM ITSELF. Two actas driven by the same random script must agree at every step — on every commit's returned seq (including rejections), on every dump byte, on every raster pixel, on every compaction floor. A twin session is the cheapest possible model checker: the model is the kernel racing itself, and any divergence — any hidden state, any uninitialized read, any order-dependence the sanitizers miss — is a finding.

The lineage is Hoare's, and it is exact: in *Communicating Sequential Processes* (Prentice Hall, 1985) two processes are equivalent iff no observation — no test, in Hoare's testing semantics — can distinguish them. The twin session is that equivalence, made mechanical and bounded: every step of the campaign is one more observation applied to two copies of the kernel, and the invariant "the twins agree" is the claim "no test distinguishes them" carried from theory into a nightly budget. (The random-walk shape itself descends from property-based testing — the campaign generates scripts the way QuickCheck generates cases, but the PROPERTY here is Hoare's equivalence, not a per-function postcondition.)

## Decision

1. **`tests/fuzz_acta.c` lands** — the dual-driver harness (ADR-0090's shape, kept verbatim in spirit): a `LLVMFuzzerTestOneInput` entry (clang `-fsanitize=fuzzer,address,undefined` — the compiler-campaign leg) and a standalone `main` (gcc; splitmix64, seed + iteration budget — the local and nightly leg), both driving the same `harness_one` core. Every leg runs everywhere gcc runs; a campaign unverifiable locally is unfalsifiable locally (ADR-0090's own rejection of the libFuzzer-only alternative, kept).
2. **The twin-session oracle.** Every operation is drawn ONCE from the PRNG and applied to TWO actas opened with the same name. After every step the twins must agree: commit seqs (accept AND reject), undo/redo results, frame seqs, dispatch results, compaction results and floors, the full dump text, and (at campaign end) the full raster sample grid. The op vocabulary deliberately includes invalid operations — justifications that cite the invisible, unparseable colors, empty frames, compaction windows that trip the machinery guards — because a rejection must be as identical as an acceptance.
3. **Seven invariants per step** (I1 no-crash via the sanitizers; I2 cursor discipline, including the contract that `acta_head` is cursor-bounded; I3 at-bounds with the epoch answering for folded seqs; I4 fold-count; I5 dump determinism twice-and-twin; I6 why-chain visibility and strict decrease; I7 raster equality). The harness's own first run found a real subtlety in its OWN invariant list — it asserted a physical-head bound the public face deliberately does not expose (`acta_head` is cursor-bounded by the header's contract) — and the fix was to the harness, not the kernel: the campaign teaches the contract back to its author.
4. **The nightly leg** (nightly.yml, the slot's new tenant): `make fuzz_acta CFLAGS_EXTRA="-fsanitize=address,undefined ..." ITERS=20000` — bounded budget, fixed default seed, reproducible and reportable; a failure prints the failing seed. A crash or invariant failure is a RED nightly; a hung runner is impossible by construction (the budget discipline ADR-0090 established and the workflow header mandates).
5. **NOT in tests/MANIFEST** (ADR-0090's rule, restated): the manifest is the per-push assertion battery; the campaign is a nightly trend gate. The push gate stays seconds-fast.
6. **Version 0.13.1** (a verification-surface change — ADR-0090's v0.10.9 precedent for the same shape).

## Essence Check

### Q1. Which essence axis does this decision affect?

The audit axis and the determinism axis — not by changing the kernel (zero kernel source changes; this ADR adds a test file, a build target, a workflow step, and docs) but by making the determinism contract MACHINE-CONTINUOUS: between nightly runs, between battery runs, and across 20,000 random interleavings a night, the contract is exercised rather than asserted.

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions:** "the fuzzing slot is reserved" (an empty promise since the removal) becomes "the campaign runs nightly with a seed in every failure line"; the twin-session idea compresses "no hidden state, no order dependence, no platform drift" into one checkable sentence.

**Increases:** one more test file to understand (~350 lines); the twin discipline means every new op added to the vocabulary owes BOTH twins the identical call — a discipline the file's comment teaches but a hurried edit can break (and the break is loud: I5 fails immediately).

**Net assessment:** compresses — the campaign is one idea (the kernel races itself) with seven assertions attached.

### Q3. Is there a gap between the claim and the implementation?

Claim: the campaign exercises arbitrary interleavings against the determinism contract, nightly, reproducibly. Implementation: `tests/fuzz_acta.c` (12 op classes × random parameters, twin sessions, 7 invariants per step, 64 steps per seed); locally verified at 50,000 iterations plain and 3,000 under ASan+UBSan+LeakSanitizer (clean); the nightly step carries the sanitizer oracle at 20,000 iterations. Residual: the op vocabulary is the whole public face EXCEPT `acta_protocol_open/complete/cancel` handles (protocol entries are committed as opaque kinds — the handle-carrying calls need per-handle bookkeeping the vocabulary does not track yet) and `acta_behavior_sample` (pure; nothing to race). The residual is registered below.

### Q4. What is the cost, and who can verify it?

- **Cost:** the nightly job grows by a sanitizer-built campaign (minutes, bounded); the harness itself is one more file in tests/.
- **Who can verify:** anyone running `make fuzz_acta` (20k iterations, seconds), or with a custom budget: `make fuzz_acta SEED=1234 ITERS=100000`. A failure names its seed; the seed reproduces it exactly.

### Q5. What are the counterexamples?

- A memory bug whose expression is byte-identical across twins (e.g., both twins read the same uninitialized garbage in the same order): the twin oracle is blind to it; the sanitizers are the other eye (the nightly builds the campaign with ASan+UBSan for exactly this reason — the oracle pair covers each other's blind spots).
- A bug needing more than 64 steps or larger trees than the vocabulary draws: bounded campaigns miss deep states; the budget is the honest trade (ADR-0090's unbounded-fuzzing rejection, kept).
- Coverage-guided discovery (libFuzzer's actual strength) is not what the nightly leg does — the splitmix64 walk is blind coverage. The libFuzzer entry exists for the compiler campaign; wiring IT into CI is a future leg if the campaign's trend ever demands it.

**Scope statement:** this decision covers the harness, its oracles, and the nightly tenancy. It does not cover coverage-guided CI fuzzing, structured op generation (grammar-based), or the protocol-handle vocabulary.

## Verification

- [x] `make fuzz_acta` → 20,000 iterations, all invariants held (default seed; seconds).
- [x] 50,000 additional iterations at seed 111 and 7,000 at two other seeds — clean (the local verification pass).
- [x] 3,000 iterations under ASan+UBSan with LeakSanitizer — clean (the oracle pair: twins + sanitizers).
- [x] The harness's first run caught its own invariant's error (asserting a physical-head bound the public face does not expose) — the find-fix-pin discipline working on the harness author, the same discipline the battery forces on the kernel.
- [x] The push gates unchanged: 75/75 laws, both goldens, all 15 gates green (the campaign is additive to the nightly tier only).

## Consequences

### Positive

The fuzzing slot's promise is real again (the drift the limitations ledger's A7 row recorded is closed); the determinism contract has a continuous machine witness; every failure reproduces from its seed; the campaign exercises the compaction guards, the truncation paths, and the raster channel under interleavings no law script writes.

### Negative

The nightly job is minutes longer (sanitizer build + 20k iterations); the twin discipline taxes every future op-vocabulary edit (both twins, identical calls, or I5 fails loudly — a tax that is also the point).

### Neutral but real

The default seed is fixed (reproducibility over coverage per run); the campaign finds what random walks find — the structured scripts the battery cannot think of, not the deep states only guidance reaches.

## Known issues

- **Issue**: the op vocabulary commits protocol entries as opaque kinds; the handle-carrying protocol API (`acta_protocol_open/complete/cancel`, `acta_protocol_is_open`) is not driven. **Why accepted**: handle bookkeeping across random interleavings (which handle survives which undo) is a stateful harness feature; the entries' presence already exercises the compaction guard's refusal path. **Tracking**: the vocabulary extension. **Mitigation**: the battery's L7 laws pin the protocol semantics deterministically.
- **Issue**: `acta_behavior_sample` is not in the vocabulary (pure, no ledger effect — nothing for the twin oracle to race). **Why accepted**: sampling writes no entry by law; the battery's L3 laws pin it. **Tracking**: none needed.

## Alternatives Considered

### libFuzzer-only on CI (the compiler campaign as the only leg)

What: build the harness with clang `-fsanitize=fuzzer` in the push CI. Why rejected: ADR-0090's reasoning, unchanged — the sandbox and the local battery have no clang; a campaign unverifiable locally is unfalsifiable locally. The dual driver keeps every leg runnable everywhere gcc runs; the libFuzzer entry ships for whoever has the compiler.

### Model-check the kernel (exhaustive interleavings to a depth)

What: enumerate op sequences exhaustively to depth k (a bounded model checker over the API). Why rejected: at 12 op classes the tree is 12^k; depth 5 already exceeds the nightly budget by orders of magnitude. The random walk samples the same space at a budget the workflow header mandates. (A targeted model check of ONE mechanism — e.g., undo×protocol — would be a law battery extension, not a campaign.)

### Assert against a reference implementation (a second kernel to race)

What: write a slow, obviously-correct ledger implementation and assert the kernel matches it. Why rejected: the twin session IS the reference implementation — the kernel racing itself pins exactly the properties that matter (no hidden state, no order dependence, deterministic rejections) without maintaining a second kernel forever. A second kernel doubles the surface that can be wrong.

### Defer until the window leg (fuzz the real backend)

What: wait for platform windows and fuzz the pixel paths a real backend exercises. Why rejected: the slot's promise is already stale once (the removal emptied it); the interleaving class the campaign targets (compaction × undo × protocol guards) exists TODAY and already produced one real find during the compaction landing. Attacker reachability orders the legs — and the reachable surface today is the API.

## Refutation Criteria

This decision is wrong if: (a) the campaign runs green for weeks while a real bug exists in the interleaving space it claims to cover (evidence: a bug found later by inspection or a deeper campaign that a 20k-iteration walk should plausibly have hit — then the budget or the vocabulary is miscalibrated and owes recalibration); (b) the twin oracle proves too weak to be worth the nightly minutes (evidence: every finding comes from the sanitizers and none from the twins over a long window — then the twins are ceremony); or (c) the harness itself becomes a maintenance tax that gates kernel work (evidence: ADR-bearing changes blocked on harness vocabulary updates — then the vocabulary needs an owner and a budget of its own, or the campaign narrows).

## Regression Clause

If a successor reopens this decision, three invariants survive for every campaign mechanism they still govern: the campaign is DETERMINISTIC (a failure reproduces from its seed — no unseeded randomness, ever); the campaign is BOUNDED (a hung runner is an outage, not a campaign); and the oracle pair stays paired (the twins assert agreement, the sanitizers assert memory safety — neither alone is the campaign). A successor may change the vocabulary, the budget, and the driver; it may not remove the pair, the seed, or the bound.

## Paradigm Check

### P1. What problem does the system solve?

Coupling through a shared, attested record. The campaign protects the RECORD's integrity: every property the coupling depends on (identity, order, determinism, the fold) is exercised under stress the battery's fixed scripts do not write.

### P2. What are the system's boundaries?

The harness drives the public face only (acta.h); it reads no internals, links no test-only seams — the same boundary every consumer has.

### P3. What are the system's primary abstractions?

The eight laws, unchanged — each one appears in the invariant list (I2 is L2's cursor discipline; I3 is the epoch contract; I5 is the master law made continuous; I7 is the pixel channel's determinism clause).

### P4. What is persistent, what is transient?

The campaign's seeds are reproducible forever (determinism); a nightly run is transient (a trend point). The harness is persistent as a test asset, evolving with the vocabulary.

### P5. Who may change what? (the permission model)

The campaign mutates nothing it inspects: the twins are private actas, opened and closed per seed; the kernel's state is never touched. The harness may be extended by anyone who follows the twin discipline.

### P6. How does the system perceive itself?

Through its own twin: the kernel watching itself perform the same script twice and failing loudly if the two performances ever disagree. Introspection as an oracle, not as a feature.

### P7. Through what channel does a human perceive change?

The nightly log: one line per green campaign (iterations, seed), a named seed on red. The campaign's whole human surface is designed to fit in a commit message.

## CAVEATS

- "20,000 iterations nightly" is a budget, not a guarantee: random walks find what random walks find. The claim is continuous exercise of the determinism contract, not exhaustive coverage of the interleaving space.
- The twin oracle is only as strong as the twin discipline: an op applied differently to the two actas is a harness bug that I5 will catch on the next step — but a PAIRED mistake (both twins receiving the same wrong call) is invisible to the oracle by construction. The battery remains the semantics oracle; the campaign is the conjunction oracle.
- The default seed is fixed for reproducibility; a campaign that never varies its seed never varies its walk. Varying it is a deliberate act (`SEED=` on the command line), and the nightly default is part of this ADR's contract.

## HISTORY

- 2026-12-28: Proposed and landed in one batch (the fuzzing slot's second tenant, the first on the Acta tree; v0.13.1). The harness's first run failed on its own author's invariant (the physical-head bound) — recorded in Decision 3 as the campaign teaching the contract back; the fix was to the harness, and the lesson is why the campaign runs before it ships.

## References

- Code: [tests/fuzz_acta.c](https://github.com/oldaying/Planex/blob/76db42f/tests/fuzz_acta.c); [Makefile](../../../Makefile) (`fuzz_acta`); [.github/workflows/nightly.yml](../../../.github/workflows/nightly.yml) (the campaign step)
- The template: ADR-0090 (the dual-driver shape, the budget discipline, the manifest rule — all kept); ADR-0098 (the removal that emptied the slot this leg re-tenants)
- The find that proved the interleaving class real: ADR-0100's HISTORY (the size_t underflow every individual law survived)
- The gap this closes: the limitations ledger's A7 row (v0.13.0)
