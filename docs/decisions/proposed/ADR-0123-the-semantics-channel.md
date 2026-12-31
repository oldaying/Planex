<!--
freshness: { owner: "oldaying", reviewed: "2026-12-31" }
-->

# ADR-0123: The semantics channel — law 5's non-visual half, a projection the screen reader reads

## Status

Proposed (2026-12-31)

## Context

The header has claimed "every channel (display, a11y, test snapshot)" since the kernel's first line, and no a11y channel ever existed: the claim was true of the display and the test snapshot alone. The audit of 2026-12-31 named it as an unregistered, unkept promise — an instrument that could not measure the thesis on the non-visual axis at all. The same audit's from-zero redesign (its evidence: WCAG 2.2 SC 4.1.2, WAI-ARIA, Core-AAM, Chromium's accessibility overview, AccessKit, Flutter's semantics tree, AT-SPI2, UIA, Android's AccessibilityNodeInfo — every quote grepped from a saved primary) set the design: one semantics channel, derived, never a second tree.

What every leading system does instead is maintain a second tree and diff it against the UI tree (Chromium's AXTree, Flutter's SemanticsTree, AccessKit's tree). The world kernel already owns both halves of that work: the frame IS a tree (recommitted every frame, identity is the path), and the frame-to-frame diff is law 4's readout — both already in the ledger. If "the UI is a ledger" is true, the semantics channel should be a pure projection and cost nothing when nobody asks for it. That is the claim this leg pins.

## Decision

1. **The semantics channel lands as law 5's second channel** ([src/world/semantics.c](../../../src/world/semantics.c), the kernel's ninth source file). `world_semantics(a)` returns a **snapshot** of the last committed frame: one row per node the frame shows — path, role, name, text, value, rect, the object binding, the parent index — walking the same flat node array `world_serialize` walks (ghost nodes left the frame already; the snapshot inherits the frame's own ghost rule). `world_sem_serialize` canonicalizes it as one JSON line per row. Nothing mutates: the channel writes no entry, owns no store, costs nothing until called.

2. **The name is the "label" flag when present, else the text** (an icon button names itself); **the state vocabulary is CLOSED** — `WORLD_STATE_*` in the header, ten states (checked, selected, expanded, disabled, busy, focused, readonly, invalid, required, pressed), a flag whose KEY is in the list sets its bit, the value is not interpreted, every other flag stays a flag. The platform mapping (role → platform role, state → platform state) is consumer data — the adapter's tables, never a second truth in the kernel.

3. **The change stream IS law 4's readout expressed in paths** (`world_sem_changes`): present.c exposes its per-frame signature tables to the channel (`world__fsig_diff`), which diffs the same pair of tables the readout was computed against — the same visibility rule the readout's own base lookup applies (`base < seq <= cursor`). A base table that is gone (compaction folded it, undo truncated it) reads as an **empty stream** — the residual A8 already records for the readout itself — never as a freshly invented all-added stream.

4. **The action query is K4's fold** (`world_sem_actions`): a row bound to an object answers exactly `world_affordances(id)`; a plain row answers none. What a screen reader offers to activate and what the world affords are the same question — the channel invents no verbs.

5. **The battery pins it** with nineteen laws (L5.39–L5.50): the snapshot-is-the-frame law, the declared-semantics law (the row's fields ARE the frame's bytes), the label-name rule, the closed vocabulary, ghost departure, the stream-equals-readout counts, the folded-base empty stream, actions-are-affordances, identity-across-rebuilds, snapshot ownership, and the degenerate cases. Three fault scenarios (the snapshot's refusal, the serialization's refusal, the stream's refusal) with seven fault laws: a refused snapshot answers NULL and leaves the ledger byte-identical. The campaign draws the channel under the twin oracle (op 22, invariant I13: twin snapshots byte-identical; the stream's counts equal the readout's when the pair is live, empty when it is gone). Three mutants (M44 the open vocabulary, M45 the ignored label, M46 the dropped changed) — all killed.

6. **The task board consumes the channel** ([examples/board.c](../../../examples/board.c)): its golden now carries the semantics snapshot, the change stream, and the affordances of every object row — a real application telling a screen reader the truth, pinned byte for byte.

7. **The census rows move, machine-paired as before** (check 8): Laws 239 → **258**, Mutants 41 → **44** (M44–M46), Campaign ops 22 → **23**, invariants 12 → **13** (I13), Coverage floors 13 → **14** (semantics.c 1 — the parent lookup's not-found arm, unreachable by construction, registered not covered away), Fault laws 34 → **41**, Fault scenarios 27 → **30**, Public functions 90 → **97**. Version **v0.23.0**.

## Essence Check

### Q1. Which essence axis does this decision affect?

The presentation axis (L5), on the channel half: "one tree, every channel" gains its second channel — the non-visual one. The claim was already written; this leg makes it true or lies. The audit axis also moves one step: the instrument can now measure the thesis on the accessibility axis (the board's golden says what a screen reader would be told).

### Q2. Does it compress or increase human cognitive bandwidth?

Compression, for the consumer who builds the adapter: one query answers "what would the assistive technology be told" — role, name, states, bounds, the changes, the available verbs — instead of per-app annotation discipline (the WebAIM Million measures what hand-annotation does: 133 ARIA attributes per page on average and 95.9% of home pages with detected failures). For the kernel's author: no new law, no second store — the channel is L5's, the way the raster is.

### Q3. Is there a gap between the claim and the implementation?

The claim "every channel" is now pinned at the kernel's face; the residual is the adapter half — the mapping tables and the platform buses (AT-SPI2 over D-Bus, UIA, NSAccessibility) are consumers, registered as the next instrument leg (limitations A11). The change stream's residual is A8's own: when the base table is gone the stream reads empty, a law pins it, and the campaign checks it under random compaction and undo.

### Q4. What is the cost, and who can verify it?

The channel costs nothing until asked (no entry, no per-frame work); a snapshot is O(nodes) copies. Anyone verifies with `make test_world fault_world` and `make check-examples` — the board's golden now IS the accessibility answer for one real application. The end-to-end with a live screen reader is not verifiable in this repository; the adapter leg is where that verification would land (CI, an AT-SPI2 bus).

### Q5. What are the counterexamples?

The channel observes only what the committed frame carries: a platform property the frame does not declare (say, "the pointer is over this row" — a transient that is no act) is not answerable, and forcing it into the kernel would be a second store — R-A1 in the redesign's refutation list. A real workload needing two simultaneous compositions, or caret events on unchanged text, would show the readout's accounts are not the whole change story (R-A2/R-B1) — the laws would fail loudly, not silently.

The figurehead: Hutchins, Hollan & Norman (1985) — continuous representation, objects you can act on. The semantics channel is their claim made machine-checkable: the shown object IS the acted object, including for the reader that cannot see.

## Verification

- `make test_world` — **258/258 laws** (nineteen new: L5.39–L5.50b/49b/c as numbered in the battery).
- `make fault_world` — **725/725 law evaluations over 552 runs** (492 met a failure, 60 ran clean), both modes; three new scenarios held.
- `scripts/mutation_baseline.sh` — **44/44 killed** (M44–M46 new).
- `make fuzz_world` — 20,000 iterations, all thirteen invariants held (I13 new; the live-pair conditional is checked under random compaction and undo).
- `make check-coverage` — PASS; nine kernel sources; the channel's never-executed line is registered as a floor with its reason.
- `make check-examples` — the board's golden now includes the semantics section; all four stdout tours PASS.
- ASan+UBSan: battery, fault battery, campaign, tours — clean (the sanitizer caught one leaked setup snapshot in the new scenario before it landed).
- All gates green (build-sync at nine sources, docs incl. the census's moved rows, essence, deprecation, compression, links, sections, lifecycle, adoption, freshness — the API reference names all seven new declarations).

## Consequences

### Positive

- The header's oldest unkept claim is kept; the thesis gains a measurable non-visual axis.
- The adapter (the consumer half) now has one function family to read instead of a protocol family to re-derive.
- The channel found and fixed three real kernel defects on its way in (HISTORY) — an instrument that pays for itself before it ships.

### Negative

- One more public face to keep paired with the API reference (97 declarations, machine-checked).
- The snapshot allocates; a hostile frame costs O(nodes) copies per call (the fault battery pins the refusal as total).

### Neutral but real

- The change stream's emptiness after compaction is now a documented, law-pinned behavior, not an accident.
- present.c owns the fsig diff and the escaping rule; semantics.c owns the snapshot and the scratch — one internal seam, one truth per side.

## Known issues

- **Issue**: the adapter half does not exist — no AT-SPI2/UIA/NSAccessibility mapping tables, no bus. **Why accepted**: the kernel half is the claim the thesis owns; the adapter is the instrument's consumer leg, registered as the next redesign leg (limitations A11). Until it exists, "a screen reader reads this" is true at the kernel's face and unverified end to end.
- **Issue**: the parent lookup's not-found arm (semantics.c) is unreachable by construction. **Why accepted**: a node's parent precedes it in the flat frame; ghosts leave with their subtrees. Registered as a floor, not covered away.
- **Issue**: the readout is a record; after undo or compaction the stream recomputes against the visible pair while the trace still reports the frame's own numbers. **Why accepted**: the residual is A8's, already registered; the campaign checks the conditional honestly.

## Alternatives Considered

### A resident semantics tree (Chromium/Flutter/AccessKit)
What: maintain a second tree, update it at frame_end, diff it. Why rejected: a second store is a second truth — the frame already is the tree, the readout already is the diff, and both are already in the ledger. The cost the others pay is the cost this design refuses.

### Hand-written annotations (the ARIA discipline)
What: the app declares semantics per node in its present fn. Why rejected: the WebAIM Million measures where that road ends; semantics should grow from what the type and the frame already declare (K4's affordances, K5's projection), not from a second annotation vocabulary.

### Consumers parse world_serialize
What: the adapter walks the canonical JSON itself. Why rejected: it works — but every consumer re-derives the channel's laws (states, names, changes) and drifts alone; the kernel is the one place all channels must agree.

### Do nothing (keep the claim unkept)
What: the status quo. Why rejected by the audit: an instrument that cannot measure the non-visual axis leaves the thesis untested there, and the header's own words were standing false.

## Refutation Criteria

This decision is wrong if: (a) a snapshot's field disagrees with the frame's own bytes (the declared-semantics law fails) — the channel would be a second truth; (b) the change stream's counts diverge from the readout while the pair is live — L4 and the channel would be two stories; (c) an adapter needs a platform property that is neither a fold nor a frame field without it becoming an act — the projection model is too weak; (d) the board's semantics golden changes without the board changing — the channel is not deterministic.

## Regression Clause

If a successor reopens this decision, the invariants that survive: the channel invents nothing the frame does not carry (the declared-semantics law), the change stream is the readout (or honestly empty), the action query is K4's fold, and a refusal is total. What may be reopened: the closed state vocabulary (a wider list is a header decision), the snapshot's shape (fields the platform adapters prove they need), and the adapter half itself.

## Paradigm Check

### P1. What problem does the system solve?
One tree answering every channel — now with two channels answering from it: pixels and semantics.

### P2. What are the system's boundaries?
The kernel stops at the frame's own fields; the platform bus, the mapping tables, the screen reader are consumers.

### P3. What are the system's primary abstractions?
Unchanged: the ledger, the fold, the frame. The snapshot is a projection of the frame, as the raster is.

### P4. What is persistent, what is transient?
The frame is persistent (an entry); the snapshot is transient (caller-owned copies). The change stream is the readout — a record of what changed, derived again from the visible pair on demand.

### P5. Who may change what?
The kernel owns the closed vocabulary and the derivation; the app owns its types' forms; the adapter consumer owns the platform mapping.

### P6. How does the system perceive itself?
`world_frame_audit` checks the picture against the world; the semantics channel is the same audit seen from the non-visual side — the rows are the world's own claims about what it is showing.

### P7. Through what channel does a human perceive change?
L4's readout, now expressed in paths for the reader who hears the interface instead of seeing it.

## CAVEATS

- The snapshot reflects the last BUILT frame, like `world_serialize` and the raster: after a restore or before the first frame_end it answers from that frame or NULL — the projection rule, unchanged.
- The state flags' values are not interpreted; presence declares the state. A "checked":"false" flag reads as checked — the vocabulary is the frame's own discipline.
- The change stream's paths are borrowed until the next call on the same world (the scratch discipline); the laws pin the counts, the borrow rule is the header's.
- The channel's coverage floor registers one unreachable arm; the union's attribution is one compiler's.
- What a screen reader is actually told remains unverified end to end until the adapter leg lands.

## HISTORY

- 2026-12-31: Proposed and landed in one batch (the semantics channel; v0.23.0). The instrument was wrong before it was right, four times: the folded base table read as "no base" and invented an all-added stream (L5.45 caught it); the parent index answered the sorted position, not the row's — correct by heap-layout luck (L5.42b caught it); a refused label copy fell back to the text and returned a snapshot that silently dropped the name (the fault battery's F26a caught it); the campaign's first live-predicate probed with `world_at`, which answers a folded entry as the epoch — `floor < seq <= len` is the honest probe (I13 caught it). One setup snapshot leaked until the sanitizer caught it. Every scar is a law now.

## References

- Code: [src/world/semantics.c](../../../src/world/semantics.c) (the channel); [src/world/present.c](../../../src/world/present.c) (`world__fsig_diff`, the shared escaping rule); [include/planex/world.h](../../../include/planex/world.h) (the seven declarations, the closed vocabulary); [examples/board.c](../../../examples/board.c) (the consumer); [tests/test_world.c](../../../tests/test_world.c) (L5.39–L5.50); [tests/fault_world.c](../../../tests/fault_world.c) (the three scenarios); [tests/fuzz_world.c](../../../tests/fuzz_world.c) (op 22, I13).
- The charter: [docs/reference/testing.md](../../../docs/reference/testing.md) — the census's moved rows, the coverage ledger's semantics floor.
- The redesign: the 2026-12-31 from-zero instrument survey (WCAG 2.2 SC 4.1.2; WAI-ARIA 1.2; Core-AAM; Chromium's accessibility overview; AccessKit's README; Flutter's semantics docs; AT-SPI2's D-Bus interfaces; UIA's tree overview; Android's AccessibilityNodeInfo — every quote grepped from a saved primary in the workspace's instrument research).
- The tradition: J. Hutchins, J. Hollan & P. Norman, "Direct Manipulation Interfaces", Human-Computer Interaction 1(4), 1985 — continuous representation, objects you can act on; the channel is that claim, machine-checked.
