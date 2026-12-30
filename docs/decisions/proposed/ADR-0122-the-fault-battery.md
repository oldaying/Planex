<!--
freshness: { owner: "oldaying", reviewed: "2026-12-30" }
-->

# ADR-0122: The fault battery — the allocator's refusal as a scenario, and the claims it corrected

## Status

Proposed (2026-12-30)

## Context

ADR-0121's coverage ledger ended with 54 allocation-failure arms "the fault battery's territory (registered below, its own ADR when it lands)". The survey's design was already there: SQLite's testing page describes its OOM tests — the allocator instrumented, "rigged to fail after a certain number of allocations", and the test run in a loop that moves the time-to-failure forward; also its I/O error injection through a rigged VFS. The kernel's comments described those arms' intent; nothing had ever executed them. An arm no instrument walks is a design claim nobody has checked.

The measurement when the battery's first scenarios ran: the claims and the code disagreed in more places than the arms themselves. The dump buffer called `abort()` on a refused growth (a refusal that kills the process is not a refusal). The commit gate accepted a record whose `kind` copy had failed. A turn's commit landed its first acts and returned when a later one failed, so the actor's retry doubled them. A buffered act dropped its read obligation and kept the act. Validation called a refused read a conflict, or a pass, and skipped a conflict it could not list — "the validation stays strict" was the opposite of what the code did. The snapshot dropped an object whose copy was refused, and a refused create read as an erase.

Then the second sweep, once the first 38 never-executed lines were listed line by line: `world_protocol_open` committed its open record BEFORE registering the handle, so a refused registry growth answered NULL with an open promise left in history that no handle could close. And `note_obj`'s own comment — "allocation-only loss: the read happened, the dep is unrecorded (next settle re-derives)" — was false: the settle marks the derive clean for the generation, and a later change to the unrecorded object goes unseen. The comment promised exactly the stale value the kernel's K3 laws forbid.

## Decision

1. **The fault battery lands as rung 8** ([tests/fault_world.c](../../../tests/fault_world.c), `make fault_world`). The seam is the preprocessor's: the kernel objects are compiled a second time with `-Dmalloc=fault_malloc -Dcalloc=fault_calloc -Drealloc=fault_realloc` — portable, no linker `--wrap` — and the battery defines those three names: each counts, and fails once the budget is spent. A scenario is `{setup, op, post}`: setup runs with the allocator OFF, a dry run of `op` sizes the loop, and `post` is one law evaluated over every run from the FIRST allocation to the last, twice — fail-once (the allocator recovers) and fail-always (SQLite's two modes). **27 scenarios, 34 laws** (the census pairs them).

2. **The refusal is total; no read is half an answer.** The laws the battery pins: a refused create spends no id and leaves the ledger byte-identical; a refused act, erase or buffered act leaves the world exactly as before; a commit that meets a failure mid-flush lands NOTHING — the acts that had landed roll back, the turn stays OPEN and the retry lands exactly once (F6a/F6b); a refused compaction folds nothing and the archive it hands out is whole; a refused restore rolls back to exactly its start; a dependency the allocator refused to record leaves the derive dirty (F18/F18b); a reader answers the exact value or the refused shape (F24); a commit whose conflict cannot be listed refuses like a conflict and the retry lists it (F23); nothing leaks on any failure path — ASan+LSan decides per run.

3. **The kernel changes the battery forced** (every one landed with the scenario that failed without it): the buffer's `oom` flag replaces the `abort()` and every writer checks it before and after a refused growth; the commit gate refuses a record whose copies failed and leaves its slot clean; `turn_commit` rolls back landed acts; a buffered act or erase whose read obligation cannot be noted un-buffers; `world__at` answers −2 for a refused copy and validation treats it as neither conflict nor pass; the snapshot is whole or nothing; the flag table copies both arrays or neither; a protocol handle without its name is no handle and the open record is committed only AFTER the registry accepted the handle (a refused commit un-registers it); the interactor's table copies whole; the frame's node slots are reserved before the commit; compaction refuses on a refused segment and snapshots before it mutates; the derive keeps a `dep_lost` flag that reads as dirty until an evaluation records every dependency it reads.

4. **The mutation baseline's kill check runs both batteries.** An OOM-discipline mutant dies only under injected failures: M35–M42 (the flush's refusal check, validation's refused read, the snapshot's refusal, the partial frame, the compaction's refused segment, the record's whole-check, the lost dependency, the ghost handle) are killed by the fault battery or the law battery, whichever says no first. **41 mutants**. Two were written and removed as unproductive: M34 (ADR-0121) and M43 — the justification parser's overflow arm, whose wrapped value the range check refuses anyway (UBSan polices the overflow itself).

5. **The coverage union runs against ONE seamed object set.** The union's kernel objects carry the seam and every asset that injects nothing links a pass-through allocator ([tests/alloc_passthrough.c](../../../tests/alloc_passthrough.c)); the fault battery links its own wrappers. Two builds of one source have different control-flow graphs and gcov refuses to merge them (`cfg_checksum`), so the union could not have summed a second build. The union: **63 → 13 never-executed lines; every allocation-failure arm in the kernel executes.** The 13 that remain are defense in depth (8), a grammar-bound guard (3), a platform guard (1) and the BMP header's per-call arm (1) — each named in the ledger.

6. **The laws the second sweep owed the battery** (no fault needed): a justification number past the type's range is malformed (L2.52), a row the disk refuses mid-image reports failure (L5.38b, a past-buffer bitmap on /dev/full). K2.19b was sharpened to assert its own title — once a refused read also answered "absent", an erase buffered as a malformed act passed a check that read only a length; the record's kind is the claim.

7. **The census** gains two rows (fault laws, fault scenarios), machine-paired by check 8. The push gate's linux job runs the battery under ASan+UBSan (measured under a second, plain and sanitized); the nightly is unchanged.

8. **Version v0.22.1** (battery 236 → 239; mutants 33 → 41; the fault battery; kernel refusal paths corrected; no API change).

## Essence Check

### Q1. Which essence axis does this decision affect?

The audit axis again, one stratum down: ADR-0121 asked what the instruments had never executed; this asks what those lines DO when they run. Tradition: Knuth's "The Errors of TeX" (Software: Practice and Experience 19(7), 1989) — every error of a mature system accounted, classified by cause, and turned into a change in the way the work was done; the fault battery is that accounting made continuous.

### Q2. Does it compress or increase human cognitive bandwidth?

Compression: one command answers "does a refusal leave the world whole" across the kernel instead of one comment per arm; the two modes (recover, persist) replace a judgement call with a loop. Cost: a second compile of the kernel objects (one Makefile variable), one more battery to keep green, and the discipline that every new `if (!p) return` owes a scenario.

### Q3. Is there a gap between the claim and the implementation?

The claim "the refusal is total" is pinned per scenario by a law that compares the ledger byte for byte; the residual is stated: the seam fails only `malloc`/`calloc`/`realloc` in the kernel's own objects — a platform `strdup`, stdio, the OS and the stack are not reached.

### Q4. What is the cost, and who can verify it?

The battery runs 504 law evaluations in under a second, plain or sanitized; the union's cold build ~30 s. Anyone verifies with `make fault_world`, `make coverage`, `bash scripts/mutation_baseline.sh`.

### Q5. What are the counterexamples?

A refusal observed only through the public face — a leak is ASan's to find, not the law's. An injected failure is one shape (NULL): a corrupted heap, a stack exhaustion, a failed syscall is another rung's. A team wanting the battery in the nightly: refused — it measures in under a second and the mutants need it per push.

## Verification

- `make test_world` — **239/239 laws** (L2.52a, L2.52, L5.38b new; K2.19b sharpened).
- `make fault_world` — **668/668 law evaluations over 504 runs** (450 met a failure, 54 ran clean), both modes; ASan+UBSan+LSan clean; under `FAULT_TRACE=1` LeakSanitizer is asked after every run.
- `scripts/mutation_baseline.sh` — **41/41 killed** (M35–M42 new; M23 dies again, by the sharpened K2.19b; M43 removed as unproductive).
- The union: 63 → **13 never-executed lines**; `make check-coverage` PASS at the lowered floors (core 3 → 1, present 10 → 0, protocol 2 → 0, raster 3 → 2, restore 13 → 3, settle 6 → 0, world 26 → 7).
- `make fuzz_world` — 20,000 iterations, seeds 12648430 and 20000, all twelve invariants held.
- ASan+UBSan: the battery, the fault battery, the campaign, the four stdout tours — clean (gcc 14, leak detection on).
- All gates green (build-sync, docs incl. check 8's two new rows, essence, deprecation, compression, links, sections, lifecycle, terms, orphans).

## Consequences

### Positive

Every allocation-failure arm in the kernel executes and has a law; fourteen places where a refusal corrupted state, leaked, crashed or lied now refuse; the mutant baseline gained the half of the kernel only failure can reach; the union is one object set and the ledger's 54-line debt is paid.

### Negative

A new `if (!p) return` is a RED `make check-coverage` until a scenario walks it — the cost is the point. The seam recompiles the kernel for one target and for the union; a kernel source that calls a libc allocator through another name escapes the seam silently.

### Neutral but real

The readers' refused shape (NULL / false / 0) is now the registered ambiguity for every reader, `world_each`'s twin: a caller under allocation failure cannot tell a refused read from an absent object through the return value alone.

## Known issues

- **Issue**: the BMP header's per-call `fwrite` arm (raster.c 856) stays unexecuted — stdio buffers 54 bytes, the failure surfaces at `fclose` (L5.38) or at a row (L5.38b). **Why accepted**: unreachable without an unbuffered stream the library never opens. **Tracking**: none. **Mitigation**: the ledger row.
- **Issue**: the platform guard at raster.c 315 executes only on a 32-bit `size_t`. **Why accepted**: the sandbox is 64-bit; the guard is correct where it can hold. **Tracking**: a 32-bit build, if ever wired. **Mitigation**: the ledger row.
- **Issue**: the restore grammar's count/fill guard (restore.c 198–200) cannot be reached — the count is commas + 1 and the fill one item per comma. **Why accepted**: it exists for the analyzer's bound proof, not for a path. **Tracking**: none. **Mitigation**: the ledger row.

## Alternatives Considered

### A linker `--wrap` seam
What: `-Wl,--wrap=malloc` at link time. Why rejected: not portable to every toolchain the kernel builds with (macOS's linker, MSVC), and the kernel objects would be indistinguishable across targets — the preprocessor seam is one `CC` flag and names the wrappers at compile time, where the compiler can warn (the pass-through's first draft recursed infinitely under the seam, and the compiler said so).

### The battery in the nightly
What: a slow-tier trend. Why rejected by the measurement: 504 law evaluations in under a second; and M35–M42 die only when the batteries run, so the push gate needs it.

### Two object sets in the union
What: build the fault battery's kernel objects without the seam and merge with `gcov-tool`. Why rejected: measured — `cfg_checksum mismatch`; the renamed calls change the graph.

### Keep the registered arms (do nothing)
What: ADR-0121's stance unchanged. Why rejected by the first scenarios: eleven kernel defects in the first sweep, two more in the second; a comment that promises a behavior is a claim owed a witness.

## Refutation Criteria

This decision is wrong if: (a) a scenario passes while the ledger differs from its pre-operation dump (the refusal is not total); (b) a mutant M35–M42 survives against both batteries (the law or the fix is weaker than claimed); (c) the union's counts differ between two clean runs of `make coverage` (the seamed build is not deterministic); or (d) a kernel allocation is not counted by the seam (the seam misses a call site).

## Regression Clause

If a successor reopens this decision, the invariants that survive: the refusal is total (byte-identical ledger, nothing half-landed); the two modes stay (fail-once, fail-always); the loop starts at the FIRST allocation; every new refusal arm owes a scenario before its floor may rise; the seam is a compile-time rename of three names. A successor may add failure shapes (a rigged VFS for the BMP writer, a stack guard), widen the seam (`strdup` where the platform allows), or add scenarios; they may not make a refusal crash, leak or half-answer.

## Paradigm Check

### P1. What problem does the system solve?
Coupling through a shared record; the fault battery asks the same record what it remembers of a refused act — the audit's discipline pointed at the allocator's "no".

### P2. What are the system's boundaries?
Unchanged for the kernel's face; the battery and the pass-through are instruments of the verification system.

### P3. What are the system's primary abstractions?
The eight laws and five faces unchanged; "refusal" becomes a first-class scenario with two modes.

### P4. What is persistent, what is transient?
Nothing of the battery persists; every run recomputes from a fresh world. The `oom` and `dep_lost` flags are transient state that only ever means "this operation refused".

### P5. Who may change what?
The kernel's refusal arms changed once, each with the scenario that failed without it; a new refusal arm without a scenario is a RED.

### P6. How does the system perceive itself?
By asking its allocator to say no, one allocation at a time, and by comparing its ledger to its memory of the moment before.

### P7. Through what channel does a human perceive change?
A failing scenario names its operation and its law; a RED floor names the file that grew.

## CAVEATS

- The seam renames three names in the kernel's objects only. A call to an allocator through another function (a platform `strdup`, a library's own `malloc` inside an un-seamed object) is not counted and cannot fail by injection.
- The fault battery observes refusals through the public face; leaks are LeakSanitizer's finding, not a law's.
- The readers' refused shape is an ambiguity, registered: NULL, false and 0 mean both "refused" and "absent".
- The union's counts are gcc-14's attribution of one seamed object set; a different compiler may differ by a line.
- The fault laws' count is static (`LAW(` sites); the battery's own line reports evaluations, which are 668 over 504 runs today.

## HISTORY

- 2026-12-30: Proposed and landed in one batch (the fault battery; v0.22.1). The instrument was wrong before it was right, four times: the first union pass compiled the pass-through allocator WITH the seam, so `fault_malloc` called itself and the union died in a stack overflow; the second pass compiled the battery itself with it, for the same reason; the first `just` overflow law built an archive without its closing bracket and the law passed for the wrong refusal; and the first fixture gave the count-carrying object x = 9 where the law expected 7. The first draft of F18b expected a count that moves from 8 to 9 to change a sum that clamps at 8. The conflict law's first fixture captured its baseline before the base moved. M43 survived and was removed, not paid for. The two kernel defects of the second sweep were found by reading the 38 remaining lines one by one after the first sweep — not by the scenarios, which had no reason to open nine promises or to read nine objects until the lines said so.

## References

- Code: [tests/fault_world.c](../../../tests/fault_world.c) (the allocator, the scenario shape, the 27 scenarios); [tests/alloc_passthrough.c](../../../tests/alloc_passthrough.c) (the union's pass-through); [Makefile](../../../Makefile) (the `fault_world` target and the coverage block's seam); [scripts/mutation_baseline.sh](../../../scripts/mutation_baseline.sh) (M35–M42, the two-battery kill check); [scripts/coverage_union.sh](../../../scripts/coverage_union.sh); [tests/test_world.c](../../../tests/test_world.c) (K2.19b, L2.52, L5.38b); [scripts/check_doc_freshness.sh](../../../scripts/check_doc_freshness.sh) (check 8's fault rows)
- The charter: [docs/reference/testing.md](../../../docs/reference/testing.md) — rung 8 wired, norms 11 and 12, the census, the ledger
- The prior legs: ADR-0121 (the census, the union, the floors, the ledger that named the 54 arms), ADR-0061 (the twelve norms; measure-first), ADR-0107/0118 (instruments that check, not trust), ADR-0114 (K3, the settlement laws the `dep_lost` flag keeps honest)
- The kernel files the battery changed: [src/world/core.c](../../../src/world/core.c) (the buffer's refusal, the gate, the compaction), [src/world/world.c](../../../src/world/world.c) (the turn, the readers, the snapshot), [src/world/present.c](../../../src/world/present.c), [src/world/protocol.c](../../../src/world/protocol.c), [src/world/settle.c](../../../src/world/settle.c), [src/world/restore.c](../../../src/world/restore.c)
- The tradition: D. E. Knuth, "The Errors of TeX", Software: Practice and Experience 19(7), 1989; SQLite's testing page (the OOM protocol: a rigged allocator, the loop that moves the time-to-failure forward, the two modes) — listed with its date in the charter's evidence base
