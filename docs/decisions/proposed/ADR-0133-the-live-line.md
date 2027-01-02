<!--
freshness: { owner: "oldaying", reviewed: "2027-01-02" }
-->

# ADR-0133: The live docs describe the shipping line — the retired line's papers go to history, and a gate keeps it so

## Status

Proposed (2027-01-02)

## Context

[ADR-0131](ADR-0131-the-research-charter.md) rewrote the read-first page and found it had described the retired band-kernel line for thirteen minor versions while every doc gate stayed green. The same pass measured the rest of the tree:

- **Retired papers in live directories.** `canonical/` held the retired line's position papers (`abstraction-form.md`, `why-four-abstractions.md`, `leak-budgets.md` — 108 retired API calls in the last) as *current normative claims*; `state/` held a v0.4 coverage snapshot, the v0.8 roadmap and the v0.9 matrix; `reference/` held the 68-pattern corpus whose falsifier is not in the tree; `speculation/` held two proposals for a line that no longer exists; `how-to/derived-estimates.md` carried a "Legacy-era recipe" label and 18 retired calls; the FAQ answered in the retired vocabulary.
- **A ledger half about a retired tree.** `state/limitations.md` — the page the charter links as the honest record of what is not earned — devoted 385 of its 415 lines to the retired tree's L1–L15 ledger, with 20 retired API calls.
- **Stamps that lie.** Ten living documents were stamped `v0.4`, `v0.5`, `v0.8`, `v0.9` or `v0.23.2`; the tree was at v0.26.0. One gate checks one stamp (the glossary's).
- **The gates check form, not truth.** Links resolve, terms are linked, sections exist, counts match — and a document can still describe an architecture that was archived at `legacy-band-kernel-2026-12-28` ([ADR-0098](ADR-0098-removal-leg-legacy-line-retires.md)). Nothing could see the drift.

The owner's direction on 2027-01-02: make the documentation system more rigorous and more standardized ("更加科学严谨、专业规范"). The honest half of rigor is not more gates on form; it is a gate on *which line a live document describes*.

## Decision

1. **The retired line's documents leave the live directories for [`history/`](../../concepts/history/README.md)** — nine moved (`abstraction-form`, `why-four-abstractions`, `leak-budgets`, `ui-pattern-coverage`, `v0.8-roadmap`, `roadmap-matrix`, `ui-pattern-corpus`, `continuous-intent-speculation`, `presentation-constraint-layer-speculation`), three usage guides kept as frozen copies (`tutorials-getting-started`, `how-to-derived-estimates`, `faq-legacy-line`), and the legacy half of `limitations.md` split into `limitations-legacy-line.md`. 167 links across 66 files were re-based by a link rewriter, not by hand; `check_links` decides. History docs are frozen; their retired identifiers are records, not claims.
2. **The live pages speak the world kernel.** The FAQ (fourteen questions, each linked to the document that carries the claim), the tutorial (the instrument in fifteen minutes — build, read a ledger, write a world, undo an act) and the undo/redo recipe are written for the shipping line and name only functions declared in `world.h`. The retired line's usage guides stay in `history/` as the records they are; the "legacy-era label in a live directory" pattern is retired with them.
3. **The live-line gate — `scripts/check_live_line.sh` (Gate 16 in the charter's contract).** Three rules over the live scope (`README.md`, `CONTRIBUTING.md`, the docs index, the FAQ, `how-to/`, `tutorials/`, `canonical/`, `state/`, `speculation/`, `staging/`, the API, testing and reference READMEs; `history/`, `research/`, `decisions/` are records and out of scope; the glossary and the deprecation registry name retired symbols by design):
   - **Rule 1** — no retired identifier (`px_*` call, `PX_*` constant) unless the line carries an auditable `<!-- retired-allow: reason -->` marker (the `stale-allow` precedent);
   - **Rule 2** — every `world_*(` call a live document names is declared in `include/planex/world.h`;
   - **Rule 3** — every living document's `Applies to` stamp (read from its first 12 lines) is the release the tree is on, unless the line carries `<!-- historical-stamp: reason -->`. A document describing another release is history and lives there.
   `--synthetic` proves each rule fires on a planted violation (ADR-0014's demonstration discipline); the gate runs in `docs.yml` and as `make check-live-line`.
4. **Indices and scripts follow the move.** `gen_adr_index.sh`'s companion links point at `history/`; `check_limitations_freshness.sh` no longer scans the three moved papers (history is frozen); the canonical, state, history, speculation, how-to, reference and docs READMEs describe the tree as it is. The version moves to v0.27.0 — a new gate is a change to the instrument.

## Essence Check

### Q1. Which essence axis does this decision affect?

The essence question this leg serves (an instrument leg — the falsifier it serves is named): **can a reader trust that a live document describes the kernel the derivation built?** The charter's first deliverable is falsifiable claims; a claim carried by a document that describes an archived line is not a claim about anything. Knuth's literate-programming tradition (the program and its description are one web; a description of a program that no longer exists is fiction) and Fowler's event-sourcing reading (a projection must be read from its source's current state, or it is a stale read) are the traditions this gate enforces mechanically. The axes themselves (intent space, state space, semantic interface) are untouched; their *record* is what moves.

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions:** a reader of `canonical/` now holds only claims about the shipping line (three position papers fewer); `limitations.md` is 30 lines of live ledger instead of 415 lines two-thirds about a retired tree; the FAQ, the tutorial and the recipes name functions that exist. **Increases:** every version bump must now move the stamps of up to nineteen living documents — the gate fails otherwise. Real, mechanical, and the point.

### Q3. Is there a gap between the claim and the implementation?

Yes, three: Rule 1 sees identifiers only — a live document could describe the retired line in plain words without a `px_` token and pass; Rule 3 measures stamps, not reading — a stamp can be moved without the document being re-read; and `doc-organization.md` (the tree's 11,000-word design rationale, still a "proposal" of 2026-08-28) and `UPGRADING.md` are outside the scope and still speak the retired line. The first two are CAVEATS; the third is the next leg.

### Q4. What is the cost, and who can verify it?

The move is one commit; the gate is one script (150 lines of bash) and one workflow step. Anyone verifies in seconds: `make check-live-line` prints the live and stamped counts and the synthetic result; `--report` lists every violation with its rule.

### Q5. What are the counterexamples?

- **A euphemism driven by the gate.** A legitimate mention of the retired surface reworded into vagueness because the marker costs a review. The marker exists for exactly that case; if it is never used, the gate is driving wording, not truth — Refutation Criterion 3.
- **Stamp maintenance without re-reading.** Nineteen stamps moved by a script at each bump, the documents unchanged in meaning. The stamp is a necessary claim ("this text is current"), not a sufficient one.
- **A record misfiled as live.** `history/` keeps the retired papers; if one of them is cited as a current claim, the citing document is wrong — the link resolves, the gate is green, the argument is not.

## Verification

- `scripts/check_live_line.sh --check`: PASS — 24 live documents, 19 stamped, zero violations; `--synthetic`: PASS (Rule 1 ×1, Rule 2 ×1, Rule 3 ×1 fired on the planted tree).
- The gate's first run against the tree, before the fixes: 10 violations — 2 retired identifiers (the mechanism note's retired physics constant, the non-goals' retired animation call) and 8 stamps that were not the tree's release — plus the nine files the move took out of scope. Rule 2 dry-run: 106 of 106 `world_*(` call mentions in live docs declared in `world.h`.
- `scripts/check_links.sh --check`: 204 markdown files, zero broken links after the rewriter's 167 re-based links in 66 files and four hand fixes.
- The thirteen doc gates green after the sweep (`check_doc_sections --four-column --paradigm-check`, `check_doc_freshness --check/--synthetic`, `check_adr_lifecycle`, `gen_adr_index --check`, `check_links`, `find_orphans`, `check_terms`, `check_stale_abstraction_count`, `check_limitations_freshness`, `check_adoption_quarantine`, `make check-deprecation`, `make check-essence`); `make test_world` 315/315; `make check-examples`, `make check-build-sync`, `make check-compression` unchanged; the tutorial's compile line and fifteen-line program were compiled and run against the real kernel before being written down.
- `history/limitations-legacy-line.md`: 385 lines carried verbatim, 6 links re-based, 22 retired calls preserved as record; `state/limitations.md`: 30 lines, 0.

## Consequences

### Positive

- A live document cannot quietly describe the retired line again: the exact drift that motivated the charter now fails CI.
- `canonical/` states only what the shipping line claims; `limitations.md` is the live ledger it was supposed to be; the FAQ and the tutorial are true of the kernel a reader can build.
- Every living stamp is now a checked claim; "Applies to" means what it says.
- The links of a 200-file tree survived a twelve-document move intact, by rewriter and gate rather than by hand.

### Negative

- Version bumps get a mechanical cost: up to nineteen stamps per bump, enforced.
- The retired papers are no longer in `canonical/` where the ADRs that built on them linked them; the links resolve to `history/`, but a reader following an old ADR lands on a superseded page (the history README's table says so).
- Rule 1 sees identifiers only; prose descriptions of the retired line pass.

### Neutral but real

- History docs keep their retired identifiers by design; the glossary and the deprecation registry keep theirs.
- The "legacy-era label in a live directory" pattern (a frozen record filed where readers look for current recipes) is retired with this leg — records go to `history/`.

## Known issues

- `doc-organization.md` — the tree's design rationale — is still a 2026-08-28 "proposal" describing a tree of 19 files and 13 ADRs, with the retired papers as canonical; `UPGRADING.md` speaks the retired API. Next leg.
- No bump script yet: the stamps are moved by hand (a `sed`) at each version change; a `make bump` that rewrites the triplet and the stamps together would remove the mechanical cost and the chance of a half-moved set.
- `research/` (twelve dated notes, 61,000 words) is the lab notebook and is deliberately out of scope; it has no index of the claims each note carries.

## Alternatives Considered

### Label in place ("Legacy-era recipe")

Keep the retired documents where they are with a warning header, as `how-to/derived-estimates.md` had been kept. Rejected: a reader looking for a current recipe finds a frozen record; a warning is a cost the reader pays on every visit, and the label can be forgotten on the next such doc — the drift is not prevented, only annotated.

### Delete the retired documents

They describe an archived line; git history keeps them. Rejected: the [history README](../../concepts/history/README.md)'s three reasons stand (intellectual history, reversibility, the audit trail of the leak-budget mechanism), and the ADRs that decided the retirement cite them.

### Leave the papers in `canonical/` and add a canonical-index disclaimer

Rejected: `canonical/` is defined as *what the project claims is true*; a disclaimer over three false-by-date claims makes the directory's definition false.

### Only a gate, no move

Add `check_live_line.sh` and let it drive the move later. Rejected: the gate would land red; a red gate on main is not a gate.

## Refutation Criteria

1. **A live document describes the retired line and passes.** Rule 1 is identifier-only; a prose description of the archived architecture, unmarked, under a current stamp, passes every rule — the gate's scope was drawn too narrow.
2. **The stamp rule is satisfied by motion.** A version bump moves nineteen stamps and no document is re-read; a claim that changed meaning between releases ships under a true stamp. Rule 3 measures a date, not a reading.
3. **The marker is never used.** After three legs, no `retired-allow` has been written: either every legitimate mention was reworded (the gate is driving wording) or none was needed (the rule is too narrow). Either answer widens or retires Rule 1.
4. **History is cited as current.** A canonical page links a `history/` paper as the carrier of a present claim; the link resolves and no gate objects.

## Regression Clause

If this ADR is reverted, the twelve documents return to their former directories by `git mv`, the rewriter is run in reverse (the mapping is this ADR's Context), the stamps revert to their former values, and `check_live_line.sh` leaves the workflow and the Makefile. The gate's synthetic test goes with it; nothing in the kernel, the battery or the examples depends on this decision.

## Paradigm Check

### P1. What problem does the system solve?

The documentation said things about a kernel that no longer exists, and no gate could see it. The move makes the tree true; the gate keeps it true.

### P2. What are the system's boundaries?

The live scope named in Decision 3. `history/`, `research/`, `decisions/`, the glossary, the deprecation registry and `doc-organization.md` are outside; the kernel and the examples are untouched.

### P3. What are the system's primary abstractions?

A *live document* (one a reader may take as current), a *record* (frozen at its date), and a *stamp* (the document's claim about which release it describes).

### P4. What is persistent, what is transient?

The three rules and the live/record boundary are persistent; the stamp values and the history table are transient.

### P5. Who may change what?

A live document is edited under the gate; a history document is frozen (link re-basing aside); the scope list changes by ADR.

### P6. How does the system perceive itself?

`check_live_line.sh --check` on every docs run, `--synthetic` proving the rules fire, `--report` for the full list.

### P7. Through what channel does a human perceive change?

A red CI step with the file, the rule and the stamp named; a green one with the live and stamped counts.

## CAVEATS

- This decision does not claim the live documents are *correct* — only that they describe the shipping line and are stamped for the release they ship with. Correctness is the claim/reality pairs' business (the freshness gate, the battery, the read-back oracles).
- The gate is a tripwire, not a proof: identifier-only, stamp-only.
- The retired papers keep their retired identifiers in `history/` by design; nothing here rewrites history.
- "Gate 16" is the charter contract's list position, not a docs.yml job number.

## HISTORY

- 2027-01-02: Proposed and landed in one batch (v0.27.0). The leg's scars, four: the link rewriter's first pass silently rewrote nothing outside the moved files — a `not p.is_absolute()` filter on an absolute-rooted `rglob` emptied the list, and the move went ahead with 167 stale links that the gate caught on its first run; the synthetic test's globs expanded under the invoking directory instead of the scratch root, so its first run failed to fire Rules 2 and 3 — the synthetic test caught its own gate; the legacy ledger's hand-written header links were re-based twice; and the gate's first real run found eight stamps lagging the tree — including this leg's own, written for the version it was about to bump to.

## References

- [ADR-0131](ADR-0131-the-research-charter.md) — the charter whose Known issues this closes.
- [ADR-0098](ADR-0098-removal-leg-legacy-line-retires.md) — the retirement of the previous line.
- [ADR-0014](../validated/ADR-0014-validated-stage-and-essence-justified-enforcement.md) — the synthetic-violation demonstration this gate's `--synthetic` follows.
- Knuth, D. E. — "Literate Programming", *The Computer Journal* 27(2), 1984 (the description and the program as one web).
- Fowler, M. — "Event Sourcing", 2005 (a projection is read from its source's current state).
- [the history README](../../concepts/history/README.md) — the records' index and the reasons they are kept.
