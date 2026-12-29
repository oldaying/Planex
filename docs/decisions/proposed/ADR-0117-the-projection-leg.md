<!--
freshness: { owner: "oldaying", reviewed: "2026-12-29" }
-->

# ADR-0117: The projection leg — the world presents itself

## Status

Proposed (2026-12-29)

## Context

Through v0.20.x the world session and the presentation are two faces the APP bridges by hand. The tour shows the shape: the app reads `world_derive_value`, formats a string, calls `world_node_text`. The shown object and the acted object are the same object only because the app's bridging code says so — and the app can bridge wrong (read before the last act, format the wrong field, forget to re-bridge after undo). The third edition's first law calls this out directly: **呈现是投影，不得存在第二份状态** — the presentation is a projection of the world; a second copy of state must not exist. And the book's verification clause demands the machine check: "对任意一轮，断言呈现画面中的每个对象都能按 id 在所呈现修订号的世界里找到" — every object in the presented picture must be findable by id in the world at the presented revision. With app-bridged frames, that check is impossible: the tree carries no ids at all.

The line this leg draws: the kernel guarantees the WHEN (after settle, before every walk), the WHO (the object's id — the node's identity IS the object), and the WHICH (the object's fields at the PRESENTED revision). The form stays out — the kernel does not decide how a rect draws; the type's vocabulary does (the same table that owns its verbs owns its face).

## Decision

1. **`world_node_object(parent, id)` binds a frame node to an object.** The node's identity becomes the id (role "object", the id as the name — path-stable, so the diff, the damage, and the hit walk all track the OBJECT, not the app's naming). The binding may be declared before the object exists: a turn's buffered create shows the moment the create is buffered.

2. **The resolution is a law of `world_frame_end`, right after settle**: every object-bound node resolves against the PRESENTED world (the visible present + the open turn's buffered acts); the type def's `present` fn fills the node from the object's fields AT THE REVISION. The shown object IS the acted object, by construction — a turn's buffered move is VISIBLE in the frame before commit (the direct-manipulation thesis, kernelized), and abort returns the projection to the committed world with it.

3. **An object absent at the revision leaves the frame.** The diff table, the serializer, and the flat array (paint order) skip the node and its subtree — one frame, three walks, one rule. Erased, undone, or aborted-away objects vanish from the picture exactly as they vanished from the world; the damage machinery reads the vanishing as a removal and repaints the vacated area (ADR-0106's box composes for free).

4. **The type def gains the `present` fn** (`{"rect", verbs, present, ctx}` — a source-compat note rides in UPGRADING). `present` must be pure over its arguments (no commits, no turns — presenting reads); NULL means the type declares no kernel-driven form and the app owns the node's content (the honest escape hatch, stated not enforced — C cannot enforce purity, the law does).

5. **Version v0.21.0.** No new file — the projection lives in `present.c` (the tree's owner) reading the world faces it already includes. The battery grows 188 → **195 laws** (K5.1–K5.7: the fields-at-the-revision positive, the follows-the-world positive, the readout-sees-the-projection positive, undo rolls it, the turn in flight moves it, abort returns it, the erased object leaves the frame). The mutation baseline grows 17 → **18** (M18 on present.c: the fill dropped — killed by K5.1). The tour's rects present themselves (rect nodes with text and rect from the fields), and the fuzz campaign draws object nodes in its frame op (the serialized tree rides the frame entry's payload — I5 pins the projection's determinism).

## Essence Check

### Q1. Which essence axis does this decision affect?

The state axis's presentation boundary: the frame's object nodes are now the world at the revision (a fold, not a copy) — 律一's projection clause, landed. The audit axis follows: the projection is machine-checkable now (the book's verification clause is satisfiable — the tree carries the ids). The tradition is Hutchins, Hollan & Norman, "Direct Manipulation Interfaces", *Human-Computer Interaction* 1(2), 1985 — the paper this whole session line descends from: "the same object as both an input and output entity" (the shown object IS the acted object — this leg makes it a construction guarantee instead of an app discipline) and "no intermediary between user and world" (the app's bridging code was that intermediary, and this leg retires it).

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: the app stops bridging (read→format→set-text disappears); "is the shown object the acted object" stops being a review question and becomes a construction guarantee; the damage box and the readout track objects by identity instead of by the app's naming. Cost: one more function pointer on the type table — the same table that already owns the verbs.

### Q3. Is there a gap between the claim and the implementation?

The claims are pinned in both directions: the fill (K5.1/K5.2 positive, M18 kills the drop), the revision (K5.4 undo rolls it, K5.5/K5.6 the turn in flight and its abort), the absence rule (K5.7 the erased object leaves the frame), and the composition with L4 (K5.3: the readout counts the object's change). The residual gap is the stated-not-enforced purity of `present` (a present fn that commits would break the settle-first law's premise; nothing in-tree does — battery, tours, campaign all grep-clean for commits inside present fns).

### Q4. What is the cost, and who can verify it?

The resolution is one pass over the building tree at frame_end (nodes × a fold lookup each — the same order the serializer already walks). Anyone verifies with `make test_world` (195 laws), `scripts/mutation_baseline.sh` (18/18), `make check-examples` (the tour's rects render themselves), and `make fuzz_world` (the object nodes are drawn under the twin oracle).

### Q5. What are the counterexamples?

An app wanting arbitrary per-frame layout without objects: unaffected — plain nodes are unchanged, the projection is opt-in per node. An app wanting the kernel to invent form (auto-layout, auto-styling): refused — the kernel contains no form (the third edition's corollary; the TYPE declares the form, which is the closest to the data that a form can honestly live). A caller wanting app-bridging anyway: possible (plain nodes remain), but now visibly so — the tree marks which nodes are the world and which are the app's words.

## Verification

- `make test_world` — **195/195 laws** (K5.1–K5.7).
- `scripts/mutation_baseline.sh` — **18/18 killed** (M18: the fill dropped, killed by K5.1).
- `make check-examples` — the world tour golden-pinned with the rects presenting themselves: the mid-flight frame shows the moved rect (`text:"x=8","rect":[80,10,8,8]`) with the damage regions following (`regions:[[10,10,8,8],[80,10,8,8]]` — ADR-0106's box tracks the object's movement for free).
- `make fuzz_world` — 20,000 iterations with object nodes drawn in the frame op (the serialized tree rides the payload; I5 pins twin determinism of the projection); ASan+UBSan 3,000 iterations clean.
- All gates green: build-sync, doc-freshness, essence, deprecation, compression, links, sections, lifecycle, terms, orphans.

## Consequences

### Positive

The frame is the world at the revision for the nodes that say so — the direct-manipulation thesis (shown = acted) holds by construction, not by app discipline; undo/abort/erase are visible immediately and correctly; the damage and readout machinery track objects by identity; the consistency check the third edition demanded is now expressible (the ids are in the tree).

### Negative

`world_type_def` gained a member — every initializer with a non-NULL third slot must insert `present` (the tree's four sites updated; UPGRADING carries the note). A type with no `present` fn gets no projection (the app's old bridging remains the honest fallback).

### Neutral but real

The resolution pass runs per frame_end over the building tree; the present fn is called once per object node per frame (after settle — its inputs are the settled world's fields).

## Known issues

- **Issue**: `present`'s purity is stated, not enforced. **Why accepted**: C cannot enforce it; the law and the battery's discipline carry it (every in-tree present fn is pure; a committing present fn would break the settle-first premise the K-laws pin). **Tracking**: none. **Mitigation**: the header states the contract at the fn's declaration.
- **Issue**: the projection shows FIELDS, not derives — a present fn wanting a derived value must receive it by closure (the app's ctx), the kernel passes fields only. **Why accepted**: passing the world handle would invite commits (the purity problem above); fields-at-the-revision is the complete form data; derives feed labels via the app's ctx when wanted. **Tracking**: none. **Mitigation**: the derive's value is already settled before the resolution runs (frame_end settles first) — reading it in the app's own bridging is stale-free for the same reason it always was.

## Alternatives Considered

### The kernel generates the whole tree from the world

What: `world_present(a)` walks the objects and builds the frame. Why rejected: the kernel would own FORM (layout, hierarchy, naming) — the third edition's corollary (内核不含形式) and the repo's own L5 (the app builds the tree) both refuse it. The projection must be opt-in per node, the form declared per type.

### App-side binding helpers (a "bind(node, id, fields)" call)

What: keep the app bridging but hand it a helper that copies fields into the node. Why rejected: the helper is the second state copy in new clothes — the WHEN (after settle) and the WHICH (the revision) stay the app's responsibility, which is exactly the class of bug (stale bridges) this leg exists to retire.

### Declarative field-to-attribute mapping (fields JSON schema → node attrs)

What: a descriptor table mapping fields' keys to text/value/rect. Why rejected: rigid (one shape per type, no composition), and it hides the code path behind data — the present fn is one readable C function instead of a mini-language. The vocabulary pattern (verbs = fns) extends to form = a fn; symmetry wins.

## Refutation Criteria

This decision is wrong if: (a) any object node ever shows fields that are not the world's at the resolution's revision (evidence: any K5 law failing, or M18 surviving — then the projection is a copy, not a fold, and the whole leg is void); (b) an absent object ever paints (evidence: any pixel or serialize hit on an object absent at the revision — then the "shows the world, nothing else" claim is false); or (c) the three walks ever disagree about which object nodes are in the frame (evidence: diff table, serializer, and flat array counts diverging — then the one-rule invariant broke and the walks split).

## Regression Clause

If a successor reopens this decision, the invariants that survive: object nodes resolve at frame_end after settle against the presented world; the node's identity is the id; absent objects leave the frame in every walk; the form belongs to the type's vocabulary, never the kernel. A successor may add derived-value feeds, per-type default forms, or projection caching (with its own stamps); they may not move resolution out of frame_end's settle-then-resolve order, or let the kernel own form.

## Paradigm Check

### P1. What problem does the system solve?

Coupling through a shared record — and now the human's channel shows the record itself, not an app's narration of it.

### P2. What are the system's boundaries?

Unchanged: the kernel ends at the fold and its settle. The form boundary moved one notch closer to the data (the type owns it) — the kernel still owns none.

### P3. What are the system's primary abstractions?

The eight substrate laws and now five world faces (K1–K5); the presentation tree gains one honest kind of node: the object node, whose content is the world's.

### P4. What is persistent, what is transient?

The binding (parent + id) is transient per-frame declaration; the RESOLUTION is transient per-frame state; nothing about the projection persists — it is recomputed from the fold every frame, which is why undo and abort work for free.

### P5. Who may change what? (the permission model)

The app declares bindings (which objects it shows) and the type declares form (how they show); the kernel alone fills, at the revision, after settle. The app may still build plain nodes — its own words around the world's objects.

### P6. How does the system perceive itself?

By folding its ledger — and the frame's object nodes are now that fold, seen through the type's eyes.

### P7. Through what channel does a human perceive change?

The frame — and for object nodes the frame IS the world: the dragged rect moves on screen because the buffer moved it in the presented world, not because the app remembered to re-bridge.

## CAVEATS

- "The world presents itself" is TRUE for nodes bound via `world_node_object`; plain nodes remain the app's words (the law does not confiscate them).
- A NULL `present` fn means no kernel-driven form — the node shows the object exists, the app draws the rest (the old bridging, now visibly so).
- The projection is per-frame recomputed — there is no projection cache to invalidate, and that is the point (the ADR-0110 damage machinery computes the deltas; the projection never carries state).

## HISTORY

- 2026-12-29: Proposed and landed in one batch (the projection; v0.21.0). The leg's first drafts kept dying on their own sequencing: the battery's K5 block forgot `world_vocab_define` (the gate refusing every create — the kernel right, the law wrong), and K5.4/K5.6 misread undo's grain (ONE undo rolls the frame entry, not the act — two undos roll the world; abort returns to the last COMMITTED state, not to the pre-act state) — both caught by minimal repros that showed the kernel correct each time, and both are exactly the class of app-side mis-sequencing this leg retires from the app's shoulders. The fixture-ordering class (present fns placed before the json_num they call) was caught by the compiler in the battery, the tour, and the fuzz harness alike — three sites, one lesson: the projection's form functions live after their extractors.

## References

- Code: [src/world/present.c](../../../src/world/present.c) (`world_node_object`, the resolution pass, the three walks' one rule); [include/planex/world.h](../../../include/planex/world.h) (the `present` fn on the type def, the projection's contract); [tests/test_world.c](../../../tests/test_world.c) (K5.1–K5.7); [scripts/mutation_baseline.sh](../../../scripts/mutation_baseline.sh) (M18); [examples/world_session.c](../../../examples/world_session.c) (the rects present themselves); [tests/fuzz_world.c](../../../tests/fuzz_world.c) (object nodes under the twin oracle)
- The stance it lands: Hutchins, Hollan & Norman, "Direct Manipulation Interfaces", *Human-Computer Interaction* 1(2), 1985 — "the same object as both an input and output entity" (W1: the shown object IS the acted object) and "no intermediary between user and world" (W2: the app's bridging code was that intermediary); the third edition's 律一 (呈现是投影，不得存在第二份状态) and its verification clause (the ids in the tree make the check expressible)
- The composition it rides: ADR-0106 (the damage box tracks the object's movement — K5's tour output shows the regions following); ADR-0108 (the cursor-scoped diff counts the object's change — K5.3); ADR-0114 (the world session whose fold is projected; the presented world makes buffered moves visible)
- The discipline it keeps: the third edition's corollary (内核不含形式 — the kernel owns no form; the type's vocabulary does), carried by ADR-0097's L5 (the app builds the tree; this leg adds the one node kind it can build honestly)
