<!--
freshness: { owner: "oldaying", reviewed: "2026-12-28" }
-->

# ADR-0097: The Acta kernel — the essence-first face becomes the architecture

## Status

Proposed (2026-12-27)

## Context

The user's direction (2026-12-27) is explicit on three points: the new route gets a real name, not a path letter; the code is written and pushed; and **compatibility with the existing architecture is explicitly not a constraint** — the new kernel and new mechanisms are adopted directly.

The repo this decision lands in: ADR-0094's three planes are shipped and CI-checked; ADR-0095's eight mechanisms (M1–M8) have all shipped at least their registered minimal leg *underneath* the public seven-abstraction face (Estimate / Relation / Closure / Perception / px_loop / intent compilation / px_interaction — planex.h (`../../../include/planex/planex.h`, in the archive tag), 194 public symbols). That face is the last Path C structure standing: it is the constraint graph + time function + speech-act trinity plus four more, inherited from the project's origin, and every mechanism redesign so far preserved it ("No public API shape changes", ADR-0095 Leg A).

So the open question this ADR answers is not mechanism-level (that is settled) but architectural: **what is the face of a kernel whose entire claim is derivation from UI's essence — the Path C abstractions, or the essence-derived laws themselves?** The commissioned route ([the Acta route](https://github.com/oldaying/Planex/blob/76db42f/docs/concepts/canonical/2026-12-27-acta-route.md)) answers: the laws. This ADR records that decision and its honest ledger.

## Decision

Planex v9 adopts the **Acta kernel** ([include/planex/acta.h](https://github.com/oldaying/Planex/blob/76db42f/include/planex/acta.h), `src/acta/`) as the architecture's public face:

1. **Self-contained by design.** The Acta sources call no `px_*` and no `v6_tape_*` face and include no plane header; they own their own ledger, clock, and serializer. Zero coupling to the legacy tree, in either direction.
2. **The eight laws are the API.** Tick (L1), the acta/fold/cursor (L2), behaviors (L3), the trace readout (L4), the presentation tree (L5), the act path (L6), the commitment protocol (L7), the constants contract (L8) — each law's API group is marked in the header, each law has its alternatives table in the route note, and each is pinned by the law battery.
3. **The seven-abstraction face is superseded as architecture, not deleted in this batch.** It keeps compiling, its suites keep running (the 41/41, the 113-law tape battery), and its removal is a scheduled leg — the same differential-baseline discipline every retirement in this repo has followed (ADR-0056's tape retirement, ADR-0057/0058's stratum retirements). Nothing in Acta calls it; nothing in it knows Acta exists.
4. **The route is named Acta** — the record of acts (the Acta Diurna, Rome 59 BC, the first public daily record). Not "Path D": the route exits the letter taxonomy because it answers a different question ("what is a UI", not "how to build widgets"). The naming argument is §1 of the route note.

## Essence Check

### Q1. Which essence axis does this decision affect?

State space (L2/L3 redefine where state lives: state ≡ fold, no dual truth), semantic interface (L5/L6: one typed tree, typed commands), and the intent space's machine side (L7). Not the physical axis — Acta v1 is stdout/headless only.

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions:** one undo mental model (the cursor) with machines and promises folding back for free; one clock (the tick is the identity); one serializer (channels cannot drift); a ~40-function face versus the legacy 194 symbols; every "why did this happen" has one walkable answer (`acta_why`).

**Increases:** a new vocabulary to learn for existing users (acta/before/commit vs estimate/relation/closure); the frame-per-entry cost makes the ledger's growth visible, forcing an eventual compaction story.

**Net assessment:** Compresses — the mechanism count stayed at eight while the face shrank by an order of magnitude.

### Q3. Is there a gap between the claim and the implementation?

Claim: the eight laws are the architecture, pinned by 53 laws. Implementation: `tests/test_acta.c` verifies 53/53 (make and cmake tracks, ASan/UBSan clean locally); `examples/acta_counter.c`'s golden pins the full tour. Known gaps are registered below (compaction absent; trace diff is build-scoped; no window backend yet — Acta v1 is stdout-only). Claim = implementation for everything this ADR asserts; the window-backend leg is future work inside the same contract.

### Q4. What is the cost, and who can verify it?

- **Cost:** the repo now carries two public faces until the removal leg; the frame entry makes every frame an O(tree) ledger append.
- **Who can verify:** any contributor running `make test_acta` (53 laws), `make check-examples` (the golden), or `make test` (legacy unaffected — 41/41).
- **Verification scenario:** `nm` on the acta objects shows zero `px_`/`v6_` references (self-containment); run `./build/acta_counter` twice and diff — identical (determinism, wall_ms excluded by contract).

### Q5. What are the counterexamples?

- Real-time direct-pixel games: Acta's per-frame ledger entry is the wrong price at 240 fps; the LOD ladder (L8) mitigates display cost, not ledger growth. Counterexample stands until the compaction leg.
- Widget-rich desktop apps needing shaping, IME, window management today: that machinery lives in the legacy plane-3 tree; Acta v1 does not expose it. The removal leg cannot proceed until Acta absorbs or wraps those surfaces.

**Scope statement:** this decision applies to the kernel's public architecture and the mechanism vocabulary. It does not apply to the legacy backends (x11/win32/cocoa/headless), the instruments, or the research strata.

## Verification

- [x] The law battery: `make test_acta` → 53/53, ALL LAWS VERIFIED (both build tracks; ASan/UBSan clean in the local run).
- [x] The canonical tour: `make check-examples` → acta_counter PASS (golden pinned; cmake-built binary produces identical bytes).
- [x] Self-containment: the acta objects reference no `px_`/`v6_` symbols (the plane-registry rows note it; `nm` verifies).
- [x] The legacy tree is untouched by the Acta addition: `make test` 41/41, the 113-law tape battery green, check-build-sync 34/34/34 examples + 31 src files across both systems.
- [x] The removal leg — DONE, ahead of schedule, by [ADR-0098](ADR-0098-removal-leg-legacy-line-retires.md) (the owner-ordered greenfield adoption; the whole legacy line — not just the face — left the tree at v0.11.0, archived at tag `legacy-band-kernel-2026-12-28`).
- [ ] The window-backend leg (platform windows, shaping/IME/a11y) — future work inside the L5 contract. The pixel channel itself landed at v0.12.0 ([ADR-0099](ADR-0099-the-raster-leg.md): the raster + BMP writer — software pixels on every platform the battery runs on); platform windows remain the leg.
- [x] The compaction leg — DONE by [ADR-0100](ADR-0100-the-compaction-leg.md) (seqs never renumbered, the checkpoint rides the epoch, the audit handed to the caller; 75 laws, baseline 6/6).

## Consequences

### Positive

The architecture claim and the essence derivation are now the same object: the eight laws ARE the API. Determinism is pinned by a master law (identical dumps across sessions). Machine state, promise state, and undo are one mechanism (the fold) instead of three bookkeepings. The kernel is embeddable standalone (two files of API, ~1300 lines of implementation, zero dependencies).

### Negative

Two public faces coexist until the removal leg — a real comprehension cost for new readers, mitigated by the README's explicit "Acta first" and the legacy section's demotion note. The per-frame ledger entry trades disk/replay size for auditability; until compaction ships, long sessions grow unboundedly (the registered known issue).

### Neutral but real

The law battery (53) is smaller than the 113-law tape battery because the kernel is smaller; the count is not the claim — the coverage is (every law of the route note maps to at least one test). The route note, not this ADR, carries the per-mechanism alternatives tables.

## Known issues

- **Issue**: no compaction; the ledger grows one entry per frame. **RESOLVED at v0.13.0**: [ADR-0100](ADR-0100-the-compaction-leg.md) — `acta_compact` folds the confirmed prefix into one epoch marker (checkpoint on the marker, audit handed to the caller, the fold is the undo floor). The historical text is kept as the record of the registered gap.
- **Issue**: the trace diff is build-scoped (last built frame), not cursor-scoped; after undo, the next frame's readout compares against the pre-undo build. **Why accepted**: the readout reports the repair pipeline's cost, which is what R3 asks; cursor-scoped diffing needs historical trees (a compaction-adjacent design). **Tracking**: registered in the route note §L4. **Mitigation**: treat `added/removed/changed` as build-pipeline metrics, not present-state metrics.
- **Issue**: `acta_interactor_new` on registry-realloc failure returns a working but unregistered handle (its strings leak at close). **Why accepted**: the OOM edge; the failure path cannot allocate to report. **Tracking**: none. **Mitigation**: none needed at demo scale.
- **Issue**: no session-type enforcement on raw `acta_commit` calls (the band's `__gap__` machinery has no Acta equivalent). **Why accepted**: the commitment protocol (L7) covers the machine-promise case; a general protocol guard is a candidate future law and must pass the four gates before admission. **Tracking**: the route note's convergence discipline. **Mitigation**: apps commit through their own discipline; the kernel records actor on every entry.
- **Issue**: the API reference doc ([api.md](../../reference/api.md)) still documents only the legacy surface. **RESOLVED**: ADR-0098's doc pass rewrote api.md as the Acta reference (law-group tables); v0.13.0 extends it with the raster and compaction groups. The historical text is kept as the record of the registered gap.

## Alternatives Considered

### Alternative 1: Acta as a port underneath the seven-abstraction face

What: implement the laws as kernel internals, keep planex.h as the only public face (the ADR-0095 pattern). Why rejected: the face IS the remaining Path C claim; the user's direction explicitly waives compatibility, and every prior leg that preserved the face also preserved its vocabulary — the derivation cannot become the architecture while the Path C names are the only door in.

### Alternative 2: delete the legacy tree in the same batch

What: remove planex.h, its suites, and its examples now; Acta alone in one push. Why rejected: it discards verified behavior (41/41, the 113-law tape battery, 21 golden demos) with no derivational gain, and orphans the window backends Acta does not yet expose — a rewrite for rewrites' sake. The removal leg does the same work with the battery green at every step.

### Alternative 3: keep the seven abstractions as architecture, document the laws

What: the ADR-0094 compromise extended — planes underneath, laws as documentation. Why rejected: a headline that cannot fail cannot be corrected (ADR-0094's own argument against the seven-as-architecture); the laws without a face are a claim, not a mechanism.

## Refutation Criteria

This ADR is refuted if: the law battery needs a weakened law to survive a kernel change (a law that must be weakened is not a law); Acta cannot express the UI-pattern corpus's demos on the window backends when that leg lands (then the face is not sufficient and the seven abstractions' retirement was premature — the revert point is this ADR's parent commit); or the removal leg requires Acta to adopt a second mutation gate, a second causal clock, or a parallel serializer (then the unifications were wrong, not just incomplete).

## Regression Clause

If a successor reopens this decision, the three unifications survive for every kernel they still govern: one mutation gate, one causal clock (identity ≡ instant), one serializer per frame — a successor may only split them by naming the measured cost and citing the failed law, never by silently adding a second anything.

## Paradigm Check

### P1. Where does state live?

The acta: state ≡ fold(visible prefix); machines and promises own no state fields.

### P2. Who owns control flow?

The caller, unchanged — the kernel is passive; the frame cadence is the app's loop.

### P3. What is the unit of composition?

The entry (and its typed meta); every higher structure — trees, machines, protocols — is folds over entries.

### P4. How is time modeled?

One counter: an entry's identity is its logical instant; `wall_ms` is display metadata only.

### P5. Who may change what? (the permission model)

Everything mutates through `acta_commit`; justifications are backward-only; the unconfirmed tail dies on new acts.

### P6. How does the system perceive itself?

By folding its own ledger — `acta_why`, the trace readout, the dump; the propagation audit is itself ledger-first-class.

### P7. Through what channel does a human perceive change?

One typed presentation tree, serialized once to canonical bytes; every channel drains the same render.

## CAVEATS

- This ADR claims the face and its laws; it does NOT claim widget parity, window support, or compaction — those are registered legs, and until they land the legacy tree remains the only path to pixels.
- "Self-contained" is a claim about the Acta objects' symbol references, not about philosophical independence: the route's evidence base is the repo's own excavation records, cited per source in the route note.
- The 53-law count is a snapshot; laws grow with the kernel. The battery's shape (one test per law claim, ALL LAWS VERIFIED footer) is the contract, not the number.

## HISTORY

- 2026-12-28: Landed on main as ADR-0097 (the number was reassigned at landing: ADR-0096 — the functional-names retirement — reached main first); re-verified on the renamed tree; `src/acta/core.c` recovered into the tree (the `.gitignore` `core.*` rule had silently excluded it from the original batch).
- 2026-12-27: Proposed (the Acta kernel, the law battery, and the canonical tour ship in the same batch; all local verification boxes checked against those runs).

## References

- Code: [include/planex/acta.h](https://github.com/oldaying/Planex/blob/76db42f/include/planex/acta.h); [src/acta/](https://github.com/oldaying/Planex/blob/76db42f/src/acta); [tests/test_acta.c](https://github.com/oldaying/Planex/blob/76db42f/tests/test_acta.c); [examples/acta_counter.c](https://github.com/oldaying/Planex/blob/76db42f/examples/acta_counter.c)
- Design: [the Acta route](https://github.com/oldaying/Planex/blob/76db42f/docs/concepts/canonical/2026-12-27-acta-route.md) (naming, derivation, per-law alternatives tables)
- Evidence: [2026-12-25-buried-lineage-excavation.md](../../research/2026-12-25-buried-lineage-excavation.md); [2026-12-27-acta-comparison.md](../../research/2026-12-27-acta-comparison.md) (the multi-dimensional comparison)
- Related ADRs: ADR-0094 (the planes the legacy tree keeps), ADR-0095 (the mechanisms this face expresses), ADR-0093 (the deprecation system the removal leg will use), ADR-0056 (the band-kernel retirement this ADR's discipline mirrors)
