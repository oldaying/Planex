<!--
freshness: { owner: "oldaying", reviewed: "2026-12-30" }
-->

# ADR-0121: The verification census — the coverage ledger, the union ratchet, and the laws the ledger named

## Status

Proposed (2026-12-30)

## Context

The second edition of the verification system (ADR-0061's twelve norms are the first) began with a survey of open, checkable sources rather than with a design: how top open-source projects verify, what the literature says testing can establish, and what the technical history says happens when it does not. The sources are registered in the charter's survey table ([docs/reference/testing.md](../../../docs/reference/testing.md#the-evidence-base)); the ones that shaped this decision:

- **Coverage as an accounting, never a quota.** Google's testing book: "Code coverage only measures that a line was invoked, not what happened as a result" — the bar a team sets "becomes a ceiling rather than a floor". SQLite, the counterweight: "100% branch test coverage in an as-deployed configuration", measured, and its branch instructions flipped one by one to prove the suite notices. PostgreSQL ships the instrument (`--enable-coverage`) and lets every suite's counts accumulate into one report.
- **The unexercised conjunction is where the history's failures lived.** The Mars Pathfinder software lead's own account: "Our before launch testing was limited to the 'best case' high data rates and science activities ... We did not expect nor test the 'better than we could have ever imagined' case." One instrument cannot see what it never executes.
- **State what the evidence assumes.** seL4 publishes "What the Proofs Assume": "Assumptions are not limitations or problems. Being able to clearly state an exhaustive list of assumptions means that the work needed to fully trust a system is massively reduced." A verification system owes the same: each layer's blind spot, written down.

Then the measurement (2026-12-30, gcc 14 / gcov, the tree at c9c8436). The battery alone executed 89.8% of the kernel's 2,393 lines; the union of every stdout asset (battery, campaign, four tours) left **246 lines no asset had ever executed**. What those lines were, the repo had no way to know:

| Class | Examples | Count |
|---|---|---|
| Public faces no asset called | `world_type`, `world_turn_erase` (its commit arm included), `world_turn_affordances`, `world_read_has`, `world_read_stamp` | ~45 lines |
| The serializer's escape table | only `\n` ever escaped; `"`, `\`, `\r`, `\t`, control characters never | 6 |
| Data tables | the composite face's 55 precomposed Latin-1 entries at 3 of 55; the UTF-8 decoder's three- and four-byte arms | ~70 |
| Allocation-failure arms | every `if (!p) return` in eight files; the restore rollback (restore.c 422–429); `world__snapshot`'s fail path | ~100 |
| Defense in depth | `world__prov`'s no-world arm, the fold guard's spent-turn arm, the mint resync's epoch arm | 6 |

Three findings were defects, not gaps in accounting alone. The composite face drew Ë as a bare E (the dieresis sat on row 1, where E's top bar owns every pixel) and left twenty letters a single dot. `world_turn_erase` — a public face of K2 — had no law, no campaign draw, no tour. The canonical dump's escape table was proven for one of its six arms while the repo's core claim is that state ≡ the dump.

## Decision

1. **The coverage union replaces the battery-only measure.** `make coverage` builds every stdout asset with `--coverage` (`make coverage-union`), runs the battery, the campaign at a FIXED seed and budget (12648430 × 20,000) and the four stdout tours, and reports the per-file never-executed lines (`scripts/coverage_union.sh --table | --counts | --list`). Fixed seed and budget make the union deterministic, so its numbers can be gated.

2. **The ratchet: an accounting rule, not a quota.** `tests/coverage_floors.txt` holds one line per kernel source — the maximum never-executed lines the union may leave. `scripts/check_coverage_floor.sh` (`make check-coverage`) is RED when a file's count EXCEEDS its floor (new unexercised lines: cover them, or raise the floor BY HAND in the same commit with a reason in the ledger), RED when it drops BELOW (the floor is stale: `--update` lowers it; the script refuses to raise), and RED for a source with no floor line. There is no percentage anywhere. The gate runs in the push CI (linux job, `gcc-14` — the floors are that compiler's line attribution) and its table is the nightly trend.

3. **The ledger.** Every never-executed line is accounted in the charter's "The coverage ledger" (docs/reference/testing.md): 54 allocation-failure arms are the fault battery's territory (registered below, its own ADR when it lands); 6 are defense-in-depth arms no public path reaches, kept for the analyzers and stated; 1 is the BMP header write's per-call failure (the channel detects it at `fclose`, L5.38); 2 became laws in this leg's successor batch. A line may not be "unaccounted".

4. **The laws the ledger named — 33 laws, 13 mutants.** The battery 203 → **236**; the baseline 20 → **33**, all killed: the five dead faces (K1.11/K1.11b/K1.11c, K2.19a–d, K4.7/K4.7b, K3.14/K3.14b/K3.14c, L6.8/L6.8b — plus K4.8 the redefinition, K2.20a/b the spent turn and the no-world readers), the escape table and its round trip (L5.32/L5.32b/L5.32c), the composite table walked whole with the battery's OWN 55-entry table as the spec (L5.33/L5.33b), the decoder's degrade (L5.34/L5.34b), the checkpoint's row sort (L2.49), a two-justification restore (L2.50), a malformed archive refused atomically (L2.51), the long closure payload's heap arm (L7.17), the bad hex digit (L5.35), the reduced rung's bars (L5.36), the write failures (L5.37/L5.38). Mutants M21–M33 name each. The campaign draws the buffered erase (the turn's sub-op 6).

5. **The composite face's marks move to row 0.** The one row every base glyph leaves empty (an uppercase letter's top bar starts at row 1; lowercase ink starts at row 4). No entry is hidden any more and every diacritic shows at least two pixels the base glyph lacks (L5.33b). Kernel lines changed: the six overlay tables in raster.c and nothing else; no API, no golden moves (no tour draws an accented letter — measured: grep of examples/).

6. **The census.** The charter's census table (laws, mutants, campaign ops and invariants, the floors' total) is machine-paired with the artifacts by check 8 of `scripts/check_doc_freshness.sh`. Counts leave the comments: nightly.yml, mutation_baseline.sh and the Makefile no longer restate numbers that drift; they point at the census.

7. **The mutation baseline moves to the push gate.** Measured: 33 mutants in 8.5–11 s. The nightly's founding premise ("minutes total ... a daily re-measurement, not a per-push block") no longer holds; a surviving mutant is a per-commit verdict, and the push CI's linux job now runs the baseline on every push.

8. **Version v0.22.0** (battery 203 → 236, mutants 20 → 33; the composite face's overlay geometry; no API change).

## Essence Check

### Q1. Which essence axis does this decision affect?

The audit axis, wholly — the verification system's own honesty. Tradition: Hoare's axiomatic-verification line (C. A. R. Hoare, "An Axiomatic Basis for Computer Programming", CACM 12(10), 1969) — a proof of correctness is more than a test, and a test suite's own coverage is the first thing it cannot prove about itself. seL4's published assumption list is the same discipline applied to proofs: write down what the evidence rests on.

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: "what has never been executed" becomes one command's answer instead of nobody's guess; the floors file makes the unexercised set a number that only shrinks; the census ends the stale self-descriptions (nightly.yml still promised a "six-mutation baseline" and a "reserved fuzzing slot" two campaigns later). Cost: one more gate to keep green, and the discipline of lowering a floor when a law lands.

### Q3. Is there a gap between the claim and the implementation?

The claim "every never-executed line is accounted" is pinned by the gate: an unaccounted line is a RED. The honest residuals are stated in the ledger — 54 arms wait for the fault battery; the floors are one compiler's attribution; the union is as deterministic as its fixed seed.

### Q4. What is the cost, and who can verify it?

`make coverage` builds nine binaries and runs a 20,000-iteration campaign: ~15 s; the gate the same. Anyone verifies with `make check-coverage`, `make test_world`, `bash scripts/mutation_baseline.sh`.

### Q5. What are the counterexamples?

A team wanting a percentage quota: refused (Google's ceiling; ADR-0061's N8). A team wanting the floors raised by script: refused — the script only lowers them. A caller wanting the old battery-only number: it was never a number anyone could act on.

## Verification

- `make test_world` — **236/236 laws** (33 new).
- `scripts/mutation_baseline.sh` — **33/33 killed** (M21–M33 new; M34 was written, survived as an unproductive mutant — the header write's failure is detectable only at fclose — and was removed rather than paid for with a change-detector test).
- `make fuzz_world` — 20,000 iterations, seeds 12648430 and 20000, all twelve invariants held with the buffered-erase draw.
- The union: 246 → **63 never-executed lines**; `make check-coverage` PASS at the lowered floors (raster 90 → 3, world 65 → 26, settle 25 → 6, protocol 6 → 2).
- ASan+UBSan: the battery, the campaign, the four stdout tours — clean (gcc 14, leak detection on).
- The composite face: before — Ë == E pixel for pixel (Ë's dieresis hidden), 20 letters at half a mark; after — all 55 entries superset of the base and ≥2 pixels of mark (L5.33/L5.33b); M21 (dieresis back to row 1) and M26 (Ë's overlay dropped) both die.
- All gates green (build-sync, docs incl. the new check 8, essence, deprecation, compression, links, sections, lifecycle, terms, orphans).

## Consequences

### Positive

The unexercised set is visible, gated and shrinking (246 → 63, 54 of the 63 assigned to the registered fault battery); five public faces have laws; the escape table is proven whole and round-trips; the composite face draws every mark it claims; the census stops the drift class that left nightly.yml describing a repo two versions gone.

### Negative

A new uncovered line is a RED until a law covers it or the floor is raised by hand with a ledger reason — the cost is the point. The floors are gcc-14's attribution: a compiler change can move a count by one, and the gate's comment says so.

### Neutral but real

The campaign's RNG stream changed once more (a sub-op widened 7 → 8); reproducibility stays per-version.

## Known issues

- **Issue**: 54 allocation-failure arms remain unexecuted (restore's rollback among them). **Why accepted**: they need an injectable allocator, which is its own leg with its own refutation criteria. **Tracking**: the fault battery's own ADR when it lands. **Mitigation**: the floors hold the count; the ledger names them.
- **Issue**: the BMP header's per-call failure arm (raster.c 856) — stdio buffers 54 bytes, so the failure surfaces at `fclose` instead. **Why accepted**: unreachable without an unbuffered stream; the honest degrade (L5.38) is covered. **Tracking**: none. **Mitigation**: the ledger row.
- **Issue**: `world_fields`' absent-object arm is still uncovered (world.c 533). **Why accepted**: noticed at the ledger's write-up, after the floors were cut. **Tracking**: the next batch. **Mitigation**: none yet.

## Alternatives Considered

### A coverage quota (80%, 100%)
What: a percentage bar per file. Why rejected: Google's testing book — the bar becomes a ceiling; ADR-0061's N8; it pays for tests that move a number and proves nothing about what the run established.

### Keep measure-first, no gate (ADR-0061's stance unchanged)
What: the nightly table, no floor. Why rejected by the measurement: the table had been printed for nineteen days while 246 lines stayed invisible and five public faces stayed uncalled — a trend nobody reads is not a gate.

### A ledger keyed by line number
What: name each unaccounted line. Why rejected: every edit above shifts the numbers; the churn would bury the reasons. The floors are counts; the reasons live in prose by function.

### The libFuzzer leg in CI now
What: run the harness's `LLVMFuzzerTestOneInput` under clang in nightly. Why deferred: the sandbox has no clang, and ADR-0101's rule stands — a campaign unverifiable locally is unfalsifiable locally. Registered in the charter's ladder as the one unwired rung; its entry condition is a local clang or a replay mode for artifacts.

## Refutation Criteria

This decision is wrong if: (a) the union's counts are not reproducible (two clean runs of `make coverage` differ — then the floors gate noise and the seed is not fixed); (b) a never-executed line has no ledger entry (the accounting rule is broken); (c) the ratchet is raised by script (then `--update` writes upward and the gate is a ratchet in name only); (d) the composite fix moves a golden (then a tour draws an accented letter and the "no golden moves" claim was false); or (e) the census pairs green while a count is wrong (the gate reads the wrong artifact).

## Regression Clause

If a successor reopens this decision, the invariants that survive: the union is deterministic (fixed seed and budget); the floors only turn down by script; every never-executed line has a reason; the ledger is prose by function, numbers live in the floors file and the census. A successor may widen the union (the window tours, an instruments arm), add regions or branches as the counted unit, or move the floors to a newer compiler; they may not turn the gate into a quota or key the ledger to line numbers.

## Paradigm Check

### P1. What problem does the system solve?
Coupling through a shared record; the census is the verification system asking its own record what it never ran — the audit's discipline (ADR-0107/0118) pointed at the instruments.

### P2. What are the system's boundaries?
Unchanged for the kernel; the instruments gain a script, a floors file and a census pairing.

### P3. What are the system's primary abstractions?
The eight laws and five faces unchanged; "never-executed" becomes a first-class, gated quantity.

### P4. What is persistent, what is transient?
The floors file and the ledger persist; every count is recomputed by each run — nothing is trusted from the last one.

### P5. Who may change what?
Floors lower by script, rise only by hand with a ledger reason; the kernel's overlay tables changed once, with the laws that found them.

### P6. How does the system perceive itself?
By folding its ledger; the verification system now perceives its own blind spot as a number with a history.

### P7. Through what channel does a human perceive change?
The composite face draws its marks; a red gate names the file that grew.

## CAVEATS

- The union is the stdout assets only: the window tours (X11/win32/cocoa) and the instruments arm are not in it — their lines count as "never executed" if no stdout asset reaches them (today none: the union's remainder is classified).
- The floors are gcc-14 line attribution; another compiler can differ by a line or two — the CI job pins the compiler for that reason.
- "Zero unaccounted lines" is TRUE of the ledger's categories, not of coverage: 54 lines are unexecuted and waiting for the fault battery.
- The composite fix is structural, not typographic: the marks sit in the cell's top row; the kerning is not refined (ADR-0111's own stance, unchanged).

## HISTORY

- 2026-12-30: Proposed and landed in one batch (the verification census; v0.22.0). The instrument was wrong before it was right, twice: the first table-walk helper packed a 16×8 cell into one 64-bit word (the shift past bit 63 is undefined; the halves aliased and reported É and ý as "no extra ink" while a hand render showed the opposite) — the law disagreed with a direct render and the helper was rebuilt as two words; and the first union script carried backticks inside an `echo`, so a documentation string ran `make check-coverage`. The first checkpoint law compared two different ledgers (worlds with different contents) and failed honestly. M34 survived as an unproductive mutant and was removed, not paid for. The five dead faces were found by the union's `--list`, not by reading the header.

## References

- Code: [scripts/coverage_union.sh](../../../scripts/coverage_union.sh) (the union and its three reports); [scripts/check_coverage_floor.sh](../../../scripts/check_coverage_floor.sh) (the ratchet); [tests/coverage_floors.txt](../../../tests/coverage_floors.txt); [tests/test_world.c](../../../tests/test_world.c) (the V section: 33 laws and their fixtures); [scripts/mutation_baseline.sh](../../../scripts/mutation_baseline.sh) (M21–M33); [src/world/raster.c](../../../src/world/raster.c) (the overlay tables); [tests/fuzz_world.c](../../../tests/fuzz_world.c) (the buffered-erase draw); [scripts/check_doc_freshness.sh](../../../scripts/check_doc_freshness.sh) (check 8, the census pairing)
- The charter: [docs/reference/testing.md](../../../docs/reference/testing.md) — the ladder, the census, the coverage ledger, the evidence base
- The prior edition: ADR-0061 (the twelve norms, measure-first, the N8 stance against quotas — kept), ADR-0061a/b (the manifest, the push/nightly layering — the mutation baseline returns to the push gate on this leg's measurement), ADR-0090/0101/0116/0120 (the campaign), ADR-0107/0118 (instruments that check, not trust)
- The composite face: ADR-0111 (the honest v1 this leg's geometry completes); [tests/test_world.c](../../../tests/test_world.c) L5.27
- The tradition: C. A. R. Hoare, "An Axiomatic Basis for Computer Programming", CACM 12(10), 1969; the survey's one-hand sources are listed with dates in the charter's evidence base — SQLite's testing page (the OOM protocol, 100% branch coverage), Google's "Software Engineering at Google" ch. 11 and Petrovic et al., "Practical Mutation Testing at Scale: A View from Google" (arXiv 2102.11378), the Mars Pathfinder account (G. Reeves, 1997), seL4 "What the Proofs Assume" and CAVEATS.md, LLVM's Testing Guide and Developer Policy, the Linux kernel's dev-tools index, PostgreSQL's regression-coverage page
