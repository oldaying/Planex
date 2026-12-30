<!--
freshness: { owner: "oldaying", reviewed: "2026-12-29" }
-->

# ADR-0115: The kernel takes its thesis's name — Acta becomes World (v0.20.0)

## Status

Proposed (2026-12-29)

## Context

Through v0.19.0 the kernel's name was **Acta** — "the recorded acts," Latin, the *Acta Diurna* — chosen at ADR-0097 for the thesis then in force: the kernel IS a ledger of acts, and its every law (tick, cursor, fold, justification) speaks ledger grammar. The name was the architecture's first sentence.

ADR-0114 changed the architecture's first sentence. The world session landed four faces over the eight laws — objects with kernel-minted identity (K1), gestures as transactions (K2), settlement before present (K3), a gate-enforced vocabulary (K4) — and its thesis is Hutchins, Hollan & Norman's (1985) direct manipulation stance: **the interface is a world**; the shown object IS the acted-on object. After v0.19.0 the kernel answers "what exists, where, what can happen to it, and what does the frame show of it" — and a kernel named after its record, rather than its world, says the previous thesis in every include, every symbol, every sentence of its docs. The name and the architecture now disagree at the top level.

The rename question is not cosmetic. This repo's own discipline (ADR-0096, functional names; the enum-allow markers for retired identifiers) treats names as claims. A `world_open` that opens a *ledger* is a claim the code contradicts; a kernel whose type is `world` and whose entries are `world.create`/`world.act`/`world.erase` is a claim the code confirms. The rename closes the gap between what the kernel is called and what ADR-0114 made it.

## Decision

1. **The kernel type, prefix, and files take the name `world`.** The full mechanical map, applied uniformly across code, build, scripts, CI, tours, and live docs:

   | Before (v0.11.0–v0.19.0) | After (v0.20.0) |
   |---|---|
   | `acta` (the session type) | `world` |
   | `acta_*` API prefix (open/commit/undo/…) | `world_*` |
   | `acta_world_create/act/erase/has/type/fields/stamp/each` (K1) | `world_create/act/erase/has/type/fields/stamp/each` — the object ops mirror their own entry kinds |
   | `acta_turn_*`, `acta_settle`, `acta_derive_*`, `acta_read_*`, `acta_vocab_*`, `acta_affordances` (K2–K4) | `world_turn_*`, `world_settle`, `world_derive_*`, `world_read_*`, `world_vocab_*`, `world_affordances` |
   | `ACTA_*` constants and guards (`ACTA_HUMAN`, `ACTA_CONSTANTS`, …) | `WORLD_*` |
   | `include/planex/acta.h`, `src/acta/*` | `include/planex/world.h`, `src/world/*` |
   | `tests/test_acta.c`, `tests/fuzz_acta.c` | `tests/test_world.c`, `tests/fuzz_world.c` |
   | `examples/acta_counter / acta_pixels / acta_world / acta_window*` | `examples/world_counter / world_pixels / world_session / world_window*` |
   | the law label `L2 ACTA` | `L2 WORLD` (the law's claim — state ≡ fold — is unchanged) |

2. **The epoch marker's kind changes: `acta.compact` → `world.epoch`.** The one wire-format string the old name owned. Impact analysis: restore never parsed epoch lines (a compacted DUMP is refused; the ARCHIVE is the recovery asset — ADR-0103), so nothing that round-trips is affected; the folded entries keep their original kinds (archives are unaffected); the dump text of compacted sessions changes in that one field, and the battery's epoch-counting laws and the tours' goldens move with it. The new name is the vocabulary the fold already owns — the [Epoch](../../reference/glossary.md#epoch) term, under the kernel's prefix.

3. **History stays history.** ADR-0097 through ADR-0114 keep the name Acta and their original file names; their links to renamed files convert to the repo's established archived-at-sha URL form (the pattern the 2026-12 identity rewrite already used). The changelog's old entries are untouched; the glossary's **Acta** entry becomes historical vocabulary (the Band/Tape precedent) and **World** carries the kernel identity from here.

4. **Version v0.20.0** (a breaking, mechanical rename: every call site moves; no semantic change anywhere — the battery's 188 laws and the 17-mutant baseline are the proof of "nothing but names"). `UPGRADING.md` gains the caller-side migration section; the battery/fuzz/tour file names follow their targets; CI's file lists follow.

## Essence Check

### Q1. Which essence axis does this decision affect?

None of the mechanism axes — every law, entry, fold, gate, and byte of behavior is unchanged (the battery and the baseline run identical). The axis is the name-as-claim axis this repo's own ADR-0096 established: the kernel's name now asserts the thesis the code implements.

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: one name for the thing every doc points at (before: "the Acta kernel's world session" — a ledger named one thing hosting a world named another); the object ops mirror their entry kinds exactly (`world_create` commits `world.create`); include/symbol names now teach the architecture instead of contradicting it. Cost: one migration for every caller — mitigated by UPGRADING's map (a sed script's worth of mechanical change) and by the fact that the API surface is the repo's own examples and nothing else (zero external consumers today).

### Q3. Is there a gap between the claim and the implementation?

The claim "only names changed" is verified three ways: the battery's law texts were sed-transformed and still pass 188/188 (their CONDITIONS are untouched assertions over behavior); the mutation baseline's 17 sed-pattern mutants die unchanged; the goldens regenerated byte-identical except the one tour whose drawn text said "the Acta raster" (now "the world raster" — a string the tour itself draws, updated with it). The residual gap is historical texture: old ADRs say Acta, new code says world — that is the honest shape of a repo whose records don't lie about when they were written.

### Q4. What is the cost, and who can verify it?

The one-time churn (~63 files, one sed pass, reviewed by the gates). Anyone verifies with `make test_world` (188 laws), `scripts/mutation_baseline.sh` (17/17), `make check-examples` (three regenerated goldens), and the full doc-gate fleet (links, terms, freshness, sections, lifecycle all green).

### Q5. What are the counterexamples?

A caller who wants the old API: refused by absence — the map in UPGRADING is a rename, not a compat shim (the repo has zero external consumers; a shim would be dead code carrying the retired claim). A reader who wants "Acta" to survive as the law label: the LAWS' claims survive; only the label moves to the thesis's word. A future contributor who wants to rename again at the next paradigm shift: the precedent is here — names are claims, and when the claim changes, the name follows.

## Verification

- `make test_world` — **188/188 laws** (labels retexted by the same map; conditions untouched).
- `scripts/mutation_baseline.sh` — **17/17 killed** (mutant file paths retargeted; the sed patterns bind to code the rename never touched).
- `make check-examples` — the three stdout tours vs regenerated goldens, byte-exact (the pixel tour's `fnv1a` moved with its own drawn text; the window tours' goldens follow the same map — their CI runners verify).
- Zero-warning build under `-Wall -Wextra -Wpedantic`; ASan+UBSan on the battery: clean.
- Gates: build-sync (8 src files, 5 example pairs, both tracks), doc-freshness (glossary `v0.20.0` == header), links (0 broken — historical ADR links converted to the archived-at-`76db42f` form), sections, lifecycle, terms, deprecation, compression: all green.
- `make fuzz_world` — 20,000 iterations, all invariants held.

## Consequences

### Positive

Every layer of the stack now says what the architecture is: `world.h`, `world_open`, `world_create` committing `world.create`, `world_epoch`'s marker `world.epoch`; docs read "the world kernel" without the double-naming seam; new contributors learn the thesis from the include line.

### Negative

A repo-wide rename touches every file (reviewable as one mechanical diff, but it is 63 files); old blog posts/notes/ADR texts referencing `acta_*` symbols now need the map — the same cost every rename pays, paid once.

### Neutral but real

Historical ADRs keep the old name by design (their links pin to the pre-rename tree); the glossary carries one historical entry more; the epoch-kind string changed, so dumps made before v0.20.0 differ from after in that one field (restore never consumed it).

## Known issues

- **Issue**: the epoch marker's kind string changed (`acta.compact` → `world.epoch`). **Why accepted**: the marker never round-tripped through restore (epoch lines are refused; the archive is the recovery asset); the folded entries keep their own kinds; the battery and goldens moved with the rename in the same commit. **Tracking**: none. **Mitigation**: ADR-0103's refusal rules are the compatibility contract, and they are untouched.
- **Issue**: the window tours (win32/cocoa) could not be re-run locally (platform); their goldens were transformed by the same sed map as their sources. **Why accepted**: their stdout is a deterministic script whose only name-bearing strings are the ones the sed mapped; the CI runners that generate and diff them will confirm. **Tracking**: closed for two of the three arms — the windows CI job went green on the renamed tree (commit 0ecbfb0), and the X11 tour was re-run under Xvfb with its sed-transformed golden byte-identical (2026-12-30); the cocoa arm waits on the macOS runner queue. **Mitigation**: none needed beyond CI itself (the linux/X11 tours verified the same map byte-exactly).

## Alternatives Considered

### Keep the name Acta

What: the ledger's name is historically earned; the world session is "on" it, not "of" it. Why rejected: after ADR-0114 the kernel's own first principle is the world, and the repo's discipline is that names are claims (ADR-0096); "Acta, a kernel whose face is world" is a claim the include line contradicts daily. The substrate stays a ledger — the LAWS say so — but the thing a user opens is a world.

### Coin a fresh name (Kosmos, Welt, …)

What: invent a novel proper noun carrying no baggage. Why rejected: the repo's own regularity — new forms are recombinations of old mechanisms, and novelty for its own sake is not an argument (the third edition's law). `world` is the thesis's own word, already load-bearing in the API (`world_*` since v0.19.0), the entry kinds (`world.create`), and the glossary term; the rename makes the name and the thesis one claim instead of two.

### Rename only the public API, keep internals

What: `world_*` symbols out, `acta_` internals in. Why rejected: half-renames age worst (two vocabularies forever, grep-ability halved, the internal/external distinction is not a claim about the architecture). The kernel has no external consumers; the one-pass full rename is cheaper than the two-vocabulary equilibrium.

## Refutation Criteria

This decision is wrong if: (a) any byte of BEHAVIOR changed (evidence: any battery law failing under the map, any mutant surviving, any golden differing beyond the tours' own drawn strings — then the rename smuggled semantics and must be bisected to zero); (b) the historical ADRs were rewritten to the new name (evidence: any ADR-0097..0114 whose text now says "world kernel" — then history was falsified, which this repo never does); or (c) a real consumer materializes needing the old symbols (evidence: an issue with a call site that cannot mechanically migrate — then a deprecation-registry entry and a compat seam are the registered path, and this ADR's "zero consumers" premise died).

## Regression Clause

If a successor reopens this decision, the invariant that survives: the kernel's name asserts the thesis its code implements, and a name change is a mechanical, gate-verified map (never a partial rename, never a compat shim carrying a retired claim). A successor may rename again when the thesis changes again; they may not leave two vocabularies alive in one tree, or rewrite the ADRs of earlier eras to the newer name.

## Paradigm Check

### P1. What problem does the system solve?

Coupling through a shared record — and the record's name now says what the record is FOR: a world two parties act in.

### P2. What are the system's boundaries?

Unchanged: the kernel ends at the world's fold and its settle. Only the word on the boundary stone changed.

### P3. What are the system's primary abstractions?

The eight substrate laws and the four world faces — same count, same claims; the label `L2 ACTA` became `L2 WORLD` because the law's subject is now named.

### P4. What is persistent, what is transient?

Unchanged; the name change touched no state, no format the kernel round-trips, no archive.

### P5. Who may change what? (the permission model)

Unchanged — one gate, one mint, one fold. The rename changed what the gate's callers are called.

### P6. How does the system perceive itself?

By folding its ledger; the fold's name for itself is now the same word its users say.

### P7. Through what channel does a human perceive change?

The frame — unchanged; only the include line and the symbol names the frame's author types.

## CAVEATS

- "The kernel is named world" is TRUE of v0.20.0+; every ADR through ADR-0114 saying "Acta" was true when written and stays as written.
- The epoch marker's kind string moved (`acta.compact` → `world.epoch`): dumps taken across the v0.20.0 boundary differ in that one field; restore was never a consumer of it.
- The rename is total, not layered: there is no compat shim, no deprecation grace period — the repo had zero external call sites, and UPGRADING.md carries the mechanical map.

## HISTORY

- 2026-12-29: Proposed and landed in one batch (the kernel takes its thesis's name; v0.20.0). The mechanical pass was one ordered substitution set (`acta.compact` → `world.epoch` first, then the word-boundary and prefix rules), and its own review caught the overreach class: the map briefly renamed two HISTORICAL ADR *file names* inside live docs' links and a research note's filename in README — both reverted in-flight (history's file names are not the kernel's to rename), which is also why the link gate runs last. The identity rewrite of this leg's commit lineage (the repo's line-900 protocol: container-default authors rewritten to the repo's owner identity, dates preserved, trees byte-identical) was executed before the rename push, re-pointing nothing in-tree — no in-repo references to the rewritten hashes existed.

## References

- Code: [include/planex/world.h](../../../include/planex/world.h) (the face, the name map's ground); [src/world/](../../../src/world/) (the eight files under their new roof); [tests/test_world.c](../../../tests/test_world.c) (the 188-law battery under its new name); [examples/world_session.c](../../../examples/world_session.c) (the world tour)
- The thesis the name now asserts: Hutchins, Hollan & Norman, "Direct Manipulation Interfaces", *Human-Computer Interaction* 1(2), 1985 — the interface is a world of objects you act on continuously (cited as K1's lineage at ADR-0114); this ADR gives that thesis the last word it was missing: the kernel's own name
- The naming discipline this follows: ADR-0096 (functional names; names are claims); ADR-0098 (the enum-allow pattern for retired identifiers — the glossary's Acta entry is its newest instance)
- The era being renamed: ADR-0097 (the kernel's original naming argument — "Acta, the recorded acts"); ADR-0114 (the world session that outgrew it)
- The link discipline for moved files: the changelog's 2026-12 identity-rewrite note (the archived-at-sha URL pattern, reused here for every historical link the rename broke)
