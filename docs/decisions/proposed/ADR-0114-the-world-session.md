<!--
freshness: { owner: "oldaying", reviewed: "2026-12-29" }
-->

# ADR-0114: The world session — objects, turns, settlement, affordances on the single gate

## Status

Proposed (2026-12-29)

## Context

Through v0.18.3 the kernel is a ledger of *events* — commands, dispatches, promises, frames — folded by L1–L8 with one gate. But the interface stance the third-edition line argues for is a **world**: the human acts on objects they can see and name (Hutchins, Hollan & Norman, "Direct Manipulation Interfaces", *Human-Computer Interaction* 1(2), 1985 — continuous representation, physical actions, immediate visibility of effects), and the kernel has no first-class noun for an object. Apps simulate one by convention: a fields blob mutated by command entries, identity a payload key nobody certifies, "what affords" a private table the kernel cannot check, "the sum" recomputed ad hoc by whoever remembers to. Every one of those is a place the ledger could be lied to by omission.

The question this leg answers: **can the world join the ledger without a second store?** The refusable answer is no — a world of objects is exactly one more *fold over entries*, if and only if identity, membership, and change all become ledger facts:

- **K1** — identity must be minted by the kernel (a caller-supplied id is identity forged in a payload, uncheckable), and every mutation must pass `acta__commit` like everything else.
- **K2** — direct manipulation's atomic gesture ("pick up, move, drop") needs a *turn*: the acts of one gesture buffered, invisible to the ledger until committed, abortable as if nothing happened. This is an optimistic transaction — Harris, Marlow, Peyton Jones & Herlihy, "Composable Memory Transactions", PPoPP'05: base version + read-set + write-buffer, validated at commit.
- **K3** — the derived values the frame shows (the sum, the count, the max) must settle *before* present, by tracked dependencies, each recomputed at most once per settle, unchanged values not propagated. That is the build-systems shape one stratum down (Mokhov, Mitchell & Peyton Jones, "Build Systems à la Carte", JFP 30, 2020: scheduler and rebuilder separate; minimality is "at most once, only on changed inputs").
- **K4** — affordance ("can this verb fire on this object now?") is a function of the object's current fields, not a second registry the app keeps in step by hand.

## Decision

1. **K1 — the world of objects.** `acta_world_create/act/erase` commit `world.create` / `world.act` / `world.erase` entries through the single gate; the id in every payload is **minted by the kernel** (`next_obj_id`, 1.., never rewound — a restored session resyncs the mint past every restored id, so identity never collides across a save/load). The world is a fold: `acta__world_at(id, upto)` = the epoch's in-memory snapshot + a scan of the live window's world entries. Undo rolls the world for free — it is the cursor, one lever back. **Compaction hands the epoch the world in memory** (`acta__world_snapshot` at the floor): the fold's cost stays O(live window) after folding, exactly like the ledger's.

2. **K2 — the turn.** `acta_turn_open` records the visible present's seq (the base) and buffers the gesture's acts (move, create — the id minted at buffer time, never reclaimed: a created-then-aborted id is spent, honestly, not reused). Buffered acts touch NOTHING in the ledger. `acta_turn_commit` validates the read-set: every object read at open still resolves to the same stamp as at base — a stale read refuses loudly (the same PPoPP'05 rule: validate before install). The conflicts are queryable (`acta_turn_conflicts`), and `acta_turn_force` is the actor's explicit override, its own entry in the ledger. `acta_turn_abort` leaves the ledger byte-identical.

3. **K3 — settlement.** Derives (`acta_derive_new`) register a function; `acta_settle` recomputes exactly the dirty ones, **dependencies before dependents, each at most once per settle generation**. The tracked reader `acta_read` records dependencies as stamps (an object's stamp, the world's membership stamp for enumeration, another derive's *value* stamp). The early cutoff: a derive's value stamp moves ONLY when its value moves — an input changing without the output changing costs the downstream nothing. A dependency cycle is **refused, loudly**: the members read NaN until their inputs change and a later settle retries them (the spreadsheet's "utterly breaks" stance, made law — not the incremental-graph tradition of tolerating cycles). `acta_frame_end` settles FIRST, presents after: the frame the human sees carries settled values by construction, not by the caller's remembering. Settlement reads **the presented world** — the visible present PLUS the open turn's buffered acts — so a gesture in flight moves what the frame shows.

4. **K4 — the vocabulary.** `acta_vocab_define` binds a type to its verb table; each verb's affordance predicate is a function of the object's CURRENT fields. Both mutation faces (`acta_world_act`, `acta_turn_act`) check it at ACT time — a locked object refuses `move` at the gate, not later in the app. `acta_affordances` reads the same fold the world reads: no second store exists to drift.

5. **Version v0.19.0.** Two files join the kernel (`world.c` owns K1/K2/K4, `settle.c` owns K3 — eight files total, still zero dependencies, still no `-lm`). The battery grows 144 → **188 laws** (K1.1–K4.6: the mint never reuses, undo rolls the world and its affordances, the turn is invisible until commit, abort is byte-identical, the stale refusal, the queryable conflicts, force as an override, at-most-once, the early cutoff, the membership dependency, the cycle refusal, affordances shrinking on lock). The mutation baseline grows 15 → **17** (M16 on settle.c: the value stamp frozen — the cutoff clock stopped; M17 on world.c: the base-validation comparison weakened — killed by the stale laws). The world tour `examples/acta_world.c` is golden-pinned (create → settle → a turn in flight → abort → commit → the stale case → the vocabulary → undo).

## Essence Check

### Q1. Which essence axis does this decision affect?

The state axis gains its noun: objects, membership, and identity are now ledger facts, folded and compactable like everything else. The audit axis follows for free — every world mutation is an entry with a payload, a justification seat, and a place in the dump.

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: identity is "the kernel minted it" instead of "the app promised uniqueness"; affordance is "ask the world" instead of "keep a table in step"; the frame's numbers are "settled before present" instead of "recomputed by whoever remembered"; a failed gesture is "abort" instead of "compensating entries". Cost: one new noun family (world/turn/derive/vocabulary) — the K1–K4 names exist so the API's four groups need no prose to navigate.

### Q3. Is there a gap between the claim and the implementation?

Each claim is pinned in both directions: the mint (K1.1 minted, K1.x never-reused), invisibility (K2.x the dump unchanged while buffered; abort byte-identical), the stale refusal (the refusal law AND the conflicts law), at-most-once (an evals counter, asserted), the cutoff (a value-stamp law), the cycle (the refusal + NaN reads). The honest residuals are the ADR's Known Issues: the turn is single and session-scoped (no nesting, no concurrent turns), the derive is a double (not an arbitrary presentation), and abort's minted ids are spent forever.

### Q4. What is the cost, and who can verify it?

`acta__world_at` is O(live window) per resolution — the epoch snapshot keeps it bounded after compaction; settlement is O(dirty derives + their deps) per settle, not O(derives). Anyone verifies with `make test_acta` (188 laws), `scripts/mutation_baseline.sh` (17/17), and `make check-examples` (the world tour vs its golden).

### Q5. What are the counterexamples?

An app wanting two gestures in flight at once: refused — one open turn per session (open while open is an error). An app wanting a derive to present text instead of a double: not offered — the derive feeds numbers; presentation stays law 5's tree. An app wanting caller-chosen ids: refused at the mint — identity is kernel property, not payload convention.

## Verification

- `make test_acta` — **188/188 laws** (K1.1–K4.6, the 44 new laws spanning all four mechanisms).
- `scripts/mutation_baseline.sh` — **17/17 killed** (M16 the frozen value stamp, M17 the weakened base comparison — the two new mutants die on the new laws).
- `make check-examples` — the world tour golden-pinned, deterministic stdout (the tour's own two first-draft defects, below, were tour bugs the golden would have caught on the second run).
- Zero-warning build under `-Wall -Wextra -Wpedantic` (C17, no dependencies, no `-lm`); ASan+UBSan on the battery: clean.
- All gates green post-change: build-sync (8 src files, 4 examples, both tracks), doc-freshness, essence, deprecation, compression, links, sections, terms, lifecycle.

## Consequences

### Positive

The kernel has its noun: objects with certified identity, mutated through the one gate, rolled by the same undo, folded by the same compaction. Direct-manipulation gestures become atomic (turn), their failure mode becomes "nothing happened" instead of "happened twice". Frames carry settled values by construction. Affordances stop being an app-side mirror that drifts. The third-edition thesis — the interface is a world, the world is a ledger — is now literally true in the code.

### Negative

Two new concepts the app must hold (the turn's open/commit/abort discipline; the derive's settle-before-read discipline if it reads a value outside `frame_end`) — both mitigated by the API shape (commit is the only closer; `frame_end` settles). The turn is single; concurrent gesture composition is not offered.

### Neutral but real

`acta__world_at` scans the live window per resolution; a turn's validation re-resolves each read once. Derives hold their dependency lists in memory (bounded by what the function actually read).

## Known issues

- **Issue**: one open turn per session; opening a second while the first is open is an error. **Why accepted**: PPoPP'05's own composable nesting is a whole paper of its own; the single turn covers the gesture grain direct manipulation actually needs. **Tracking**: a nesting leg if a real workload demands it. **Mitigation**: abort or commit before the next gesture.
- **Issue**: the derive's value is a `double`. **Why accepted**: settlement's discipline (tracked deps, at most once, cutoff, cycle refusal) is the mechanism; the value type is its narrowest honest carrier in C17. **Tracking**: none. **Mitigation**: presentation trees remain the channel for non-numeric output (a derive can feed a frame's label, as the tour does).
- **Issue**: ids minted by a turn that aborts are spent forever. **Why accepted**: reclaiming them means the mint rewinds, and a rewound mint can collide with a restored session's ids — identity is worth more than id density. **Tracking**: none. **Mitigation**: none needed; the count is a `long long`.
- **Issue**: `acta_read`'s borrows end at the reader's NEXT call (scratch storage, single-slot). **Why accepted**: one slot keeps the reader allocation-free in steady state. **Tracking**: none. **Mitigation**: extract at the call site (the tour's own `d_edge` first draft forgot this — it held the first borrow across the second read and read freed memory; the fix is in place, the discipline is now a header comment).

## Alternatives Considered

### A world store beside the ledger (the object database)

What: keep objects in their own indexed structure (a hash map), journaled by entries. Why rejected: two stores means two truths — undo would have to replay the map, compaction would have to rebuild it, restore would have to re-derive it, and each of those is a place the map and the ledger disagree. The world as a fold needs no replay because it IS the replay.

### Caller-supplied object ids

What: let the app choose ids in the payload (UUID-shaped). Why rejected: identity becomes a convention the kernel cannot check — two creates can claim one id and the fold resolves it silently. The mint is one comparison per create and makes collision structurally impossible.

### Invalidate-by-dirty-flag (no tracked reader)

What: mark all derives dirty on every world entry, recompute everything per settle. Why rejected: it is the maximality the build-systems literature already rejected — correct but O(derives) per settle regardless of what changed, and it cannot express "unchanged output, no propagation". The tracked reader costs a stamp note per read and buys exactly-once on changed inputs.

### Eager recompute at mutation time

What: recompute derives inside `acta_world_act` itself. Why rejected: present-after-settle is the law precisely because eager recompute cannot see a turn in flight (buffered acts touch nothing until commit — the mid-flight settle would read a stale world), and it recomputes during loops that may never present.

## Refutation Criteria

This decision is wrong if: (a) any battery law or campaign iteration shows a buffered act visible in the ledger before commit, or an abort that changed a byte (the turn is then not a transaction — the whole K2 shape falls); (b) a settle ever recomputes a derive whose inputs did not move AND whose value did not move (the at-most-once/cutoff claim is then false — the K3 shape falls); (c) two objects ever share an id across a restore (the mint is then not kernel property — K1 falls); (d) an affordance list ever disagrees with the gate's own answer for the same object and verb (the two faces of K4 have drifted — the "no second store" claim is false).

## Regression Clause

If a successor reopens this decision, the invariants that survive every path they still govern: world mutations enter through the single gate with kernel-minted identity; the turn validates before install and aborts to byte-identity; settlement happens before present, at most once per generation, with the value stamp as the cutoff clock; the cycle stays a refusal. A successor may add turn nesting, richer derive values, derived-on-derived topologies, or vocabulary inheritance; they may not add a second store the fold does not reach, rewind the mint, or let present outrun settle.

## Paradigm Check

### P1. What problem does the system solve?

Coupling through a shared record — and now the record has nouns. The human and the machine act on the same objects, and every mutation of them is one auditable line.

### P2. What are the system's boundaries?

The kernel ends at the world's fold and its settle. The app owns which types and verbs exist (the vocabulary is data), which derives are registered, and when turns open and close.

### P3. What are the system's primary abstractions?

The eight laws, unchanged — this leg adds four *faces* over them: the world (a fold), the turn (a transaction over the fold), settlement (a dependency build over the fold), the vocabulary (a gate check over the fold).

### P4. What is persistent, what is transient?

Persistent: every world entry, the epoch's world snapshot, the mint's position (resynced on restore). Transient: the open turn's buffers, the derive caches, the settle generation. Nothing persistent is a cache.

### P5. Who may change what? (the permission model)

Unchanged at the gate: everything mutates through `acta__commit`. New: only the kernel mints ids; only the open turn's faces touch nothing; only the affordance predicates decide what fires.

### P6. How does the system perceive itself?

By folding its ledger — and the ledger now answers "what exists, where, and what can happen to it" from the same fold it answers everything else from.

### P7. Through what channel does a human perceive change?

The frame, as ever — but a frame whose numbers settled before it presented, and whose objects a gesture can move mid-flight and drop without a trace.

## CAVEATS

- "The kernel has objects" is TRUE for world-session objects (created through `acta_world_*`) and says nothing about the app's own blobs in command payloads — those are still the app's conventions.
- The turn is a transaction over the VISIBLE PRESENT, not over the whole history: validation is base-stamp equality on the read-set, the PPoPP'05 rule specialized to a fold whose past never changes.
- The derive's `double` is the honest carrier, not a promise of arbitrary typed derivation.
- Abort does not rewind the mint — this is stated three times in the code because it looks like a bug to every reader once, and it is the design.

## HISTORY

- 2026-12-29: Proposed and landed in one batch (the world session; v0.19.0). Five first-draft defects were caught by this leg's own verification before landing, each recorded because the scar is the point: **the mint started at 0** (id 0 is the kernel's "absent" everywhere, so the first object created read as nonexistent through the whole battery — one line, `next_obj_id = 1`); **the post-eval state reset clobbered the cycle flag** set by the re-entrant reader, so cyclic derives un-errored themselves the same settle that flagged them (`state = (state == 2) ? 2 : 0`); **the tour captured its abort-comparison dump before a legal machine frame**, so "abort changed the ledger" was the frame's entry, not the abort's; **the tour's `d_edge` held one reader borrow across the next call** (freed scratch, a dangling read that returned stale numbers — the kernel was proven correct first by a sequenced minimal repro, the tour's discipline was then fixed and the borrow rule written into the header); and **`acta_turn_abort` dropped the buffered acts' count without freeing their strings** — the comment claimed "the strings free at the next reset" but reset loops to the zeroed count, so nothing ever freed them; ASan caught it (75 bytes in 8 allocations), the fix is the `turn_drop_acts` helper both reset and abort route through, and the code's comment is the scar. A sixth lesson is in the batch's delivery, not its design: the leg was built against v0.14.1, and the first push found the remote eleven legs ahead (ADR-0105's number taken by the adopt leg, the tree at v0.18.3) — the port renumbered this ADR to 0114, re-based the hooks onto the evolved core (the checkpoint-bearing compaction, the cursor-scoped frame_end), and re-verified everything from a clean build; the number collisions (version, ADR, law and mutant counts) were resolved by re-running the whole fleet, not by editing claims.

## References

- Code: [src/acta/world.c](https://github.com/oldaying/Planex/blob/76db42f/src/acta/world.c) (K1/K2/K4 — the fold, the turn, the vocabulary); [src/acta/settle.c](https://github.com/oldaying/Planex/blob/76db42f/src/acta/settle.c) (K3 — the tracked reader, the derives, the cycle refusal); [src/acta/core.c](https://github.com/oldaying/Planex/blob/76db42f/src/acta/core.c) (the mint's seed, compaction's epoch snapshot, close order); [src/acta/restore.c](https://github.com/oldaying/Planex/blob/76db42f/src/acta/restore.c) (the mint resync); [include/planex/acta.h](https://github.com/oldaying/Planex/blob/76db42f/include/planex/acta.h) (the world-session API group, the borrow discipline); [tests/test_acta.c](https://github.com/oldaying/Planex/blob/76db42f/tests/test_acta.c) (K1.1–K4.6); [scripts/mutation_baseline.sh](../../../scripts/mutation_baseline.sh) (M16, M17); [examples/acta_world.c](https://github.com/oldaying/Planex/blob/76db42f/examples/acta_world.c) (the golden-pinned tour)
- The direct-manipulation stance: Hutchins, Hollan & Norman, "Direct Manipulation Interfaces", *Human-Computer Interaction* 1(2), pp. 311–338, 1985 (continuous representation of objects, physical actions on them, immediate visibility of effects — the turn and the presented world are that paper's demands, kernelized)
- The transaction: Harris, Marlow, Peyton Jones & Herlihy, "Composable Memory Transactions", PPoPP'05 (base version, read-set, write-buffer, validate-before-install — the turn is this rule over a fold whose past never changes)
- The settlement: Mokhov, Mitchell & Peyton Jones, "Build Systems à la Carte", JFP 30 (e3), 2020 (scheduler/rebuilder separation; minimality as at-most-once on changed inputs — the tracked reader and the cutoff clock)
- The kernel it extends: ADR-0097 (the single gate, the fold, the eight laws); ADR-0100 (the epoch the world snapshot rides); ADR-0103 (the restore the mint resync serves)
