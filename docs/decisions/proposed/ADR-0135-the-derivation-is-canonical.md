<!--
freshness: { owner: "oldaying", reviewed: "2027-01-02" }
-->

# ADR-0135: The derivation is a canonical document — the first principle stated in full, its record kept verbatim

## Status

Proposed (2027-01-02)

## Context

[ADR-0131](ADR-0131-the-research-charter.md) made UI essence derivation the project's first principle and registered, as Known issue 1, that the derivation itself was not in the tree: "the long-form derivation — the 2026-12 design memo — is not a canonical document in this tree; the two questions have answers scattered across the world route and the mechanism redesign. Registering the derivation itself as a canonical doc is the next essence leg and the one this charter most owes."

The derivation exists. It was written on 2026-12-28 as a from-zero commission — "放下「从项目出发」的旧推导，从零开始" — in Chinese, 683 lines, with a discipline the tree has not seen since: four hard gates fixed by the owner (default refusal, essence necessity, the exclusivity argument, evidence-chain discipline); a primary definition as the first principle (Card, Moran & Newell 1983, §1.1); five necessary conditions deduced from it; three mechanisms and four laws each through the four gates with their alternatives tables; one formula; the five-step answer to *how to do UI*; every candidate refused by default listed with its re-admission trigger; and an evidence ledger that separates the thirty-two sources read in full from the forty-odd not obtained and "supporting no conclusion" — including several classics the tree's own notes had cited by repute (Hutchins/Hollan/Norman 1985's "two gulfs", Miller 1968's thresholds, Winograd & Flores 1986). It lives in a chat's deliverables, not in the repository.

## Decision

1. **The record is kept verbatim.** `docs/research/2026-12-28-ui-essence-derivation-memo.md`: the memo as written, in Chinese, with a status header and nothing else added — a dated, frozen research note under [`research/`](../../research/README.md)'s own rule. Its ledger (§7) is the record's; nothing here re-opens it.
2. **The derivation is a canonical document.** [`canonical/2026-12-28-the-derivation.md`](../../concepts/canonical/2026-12-28-the-derivation.md) (14,400 words) renders the record in the tree's language, complete in structure and argument: the method and the four gates (§1); the primary definitions and the human constants (§2); the necessary conditions N1–N5; the buried ideas; what is not of the essence; M1 the command ledger, M2 the gesture session, M3 projection settlement, the typed vocabulary, and the four laws, each through the four gates with its alternatives table (§3); the formula, the meshing, the convergence test and the word-by-word mapping onto definition A (§4); the five-step answer, the minimal specification, the six scenarios and the implementer's checklist (§5); the refused candidates with their triggers (§6); the evidence ledger's summary — the cited sources, the not-obtained list, the correction ledger (§7); and the after-the-fact comparison with the kernel that existed when it was written (§8). Every English-language quotation is carried verbatim from the record (97 in the record; 95 in the rendering; the two not carried are a tool note and a transcription the record itself marks as corrected).
3. **Where it sits among the canonical notes.** [The intent page](../../concepts/canonical/intent.md) remains the door (the two answers in one screen); the derivation is the room (the argument). [The mechanism redesign](../../concepts/canonical/2026-12-25-mechanism-redesign.md) is the four gates as the redesign states them — the derivation's §1.1 is their source; [the world route](../../concepts/canonical/2026-12-27-world-route.md) is the kernel's own derivation note (essence sentence → four requirements → eight laws), written for the kernel that was then built. They stand; the derivation is upstream of both.
4. **What this decision does not settle.** The record's §8 named four differences between the from-zero design and the kernel of its day (unify the behavior machines, the protocol and the interactors into one session stack; promote "display = the settled projection" to a law with at-most-once and one-frame-per-turn; demote the per-frame history entry to a cache if frame readings are not state inputs; make the constants ranged). The kernel has moved since (the world session, ADR-0114; the settlement, ADR-0117; the semantics channel, ADR-0123); which of the four it has absorbed is an audit this ADR registers and does not perform.

## Essence Check

### Q1. Which essence axis does this decision affect?

The essence question this decision settles: **where does the first principle live?** — all three axes at once, because the derivation is the source of each: the intent space (a command is a typed value, M1 and the vocabulary), the state space (state = fold of the ledger, the session's provisional suffix), the semantic interface (the display is the projection, settled). The tradition the page is grounded in is the HCI founding textbook's (Card, Moran & Newell 1983 — the definition the page starts from) read with conversation analysis (Sacks, Schegloff, Jefferson; Clark & Brennan) and the synchronous languages (Halbwachs et al.), each cited at the sentence that uses it.

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions:** the first principle is one document instead of a scatter; a reader can audit any claim to its quotation and its grade; the refused candidates carry their triggers, so re-litigating a refused mechanism costs a trigger, not an argument. **Increases:** the canonical set grows by 14,400 words; a reader must be told (the intent page does) that the door is one screen and this is the room.

### Q3. Is there a gap between the claim and the implementation?

Two. The rendering's prose is a translation — the quotations are mechanical, the connective argument is the analyst's English and marked as such nowhere but here; and the comparison in §8 is dated (the kernel of v0.14.1), so a reader must not take its "to be checked" rows for the present tree. Both are CAVEATS.

### Q4. What is the cost, and who can verify it?

Two files and a row in three indices. Anyone verifies the quotations in a minute: every quoted English sentence in the canonical page is in the record (a normalized match), and every quotation in the record names where it was read. The translation's fidelity is verified by reading the two side by side; it is not mechanically checkable and is not claimed to be.

### Q5. What are the counterexamples?

- **A quotation that is not in the source.** The record's ledger says it re-hit every quotation against the text; a reader who opens a source and finds the sentence absent refutes the record's discipline at that point.
- **A translation that sharpens.** The Chinese marks inference (推断) at every analyst synthesis; an English rendering that drops a marker turns an inference into a source's claim — the v4 failure in miniature.
- **A classic, once opened, that contradicts.** The not-obtained list is honest; if Hutchins, Hollan & Norman's original "gulfs" or Winograd & Flores, when read, say something the derivation's N-conditions cannot hold, the conditions were derived without them and must be re-derived.

## Verification

- The record: 683 lines committed verbatim below its header (`diff` of the body against the deliverable: empty); no credential, path or token in it (scanned).
- The rendering: 14,373 words; the record's 97 English-language quotations matched against it after normalizing quotation marks and whitespace — 95 present verbatim, 2 deliberately not carried (a rate-limit tool note; the first transcription of Clark & Brennan that the record's correction ledger marks as corrected).
- `check_terms`: every glossary term used in the page linked (nine terms, two of them inside verbatim quotations — *perception*, *restore* — resolved by disambiguating links, not by editing a quotation); `check_links` green; the fourteen doc gates green; `make test_world` 315/315; the goldens, build-sync and compression unchanged. The version reads `0 / 28 / 0`.

## Consequences

### Positive

- The charter's first principle has its statement in the tree — the two questions answered in one place, with the evidence and the holes shown.
- The record is preserved in its own language and its own ledger; nothing is lost in translation because nothing is replaced.
- The refused-candidates table gives every future leg its re-admission triggers: a mechanism enters when its trigger fires, carrying its equivalence test.

### Negative

- The canonical set's largest page is now an argument, not a claim; readers who want claims must use the intent page.
- A bilingual record and a translation: two artifacts to keep in step if the record is ever re-opened (it is frozen; the rendering would then be superseded, not edited).
- The dated comparison (§8) will be read as current by some; it says it is not.

### Neutral but real

- The derivation's "M1–M3 + four laws" vocabulary and the world route's "L1–L8" vocabulary are two names for overlapping things; neither is renamed here.

## Known issues

- No audit has matched the derivation's §8 differences against the kernel as it stands; registered (Decision 4).
- The derivation's three-plus-four count and the kernel's eight laws are not reconciled in a table anywhere; the world route's §2 is the nearest.
- The not-obtained classics stay not obtained; opening them is a research leg with the derivation's own discipline.

## Alternatives Considered

### Commit the record only, no canonical rendering

Rejected: the tree's readers read English; a first principle that is a link away in another language is not first.

### Rewrite the derivation as a new English document from the sources

Rejected: the record's value is its ledger — what was read, how, and what was not read; a fresh rewrite would re-open that ledger at the cost of a new one and the risk of sharpening. The rendering keeps the record's structure and quotations and marks the prose as translation.

### Fold the derivation into the world route

Rejected: the world route is the kernel's derivation note, written for the kernel; the derivation is upstream of it and names four differences from it. Merging would make the kernel's note argue against itself.

### Wait until the not-obtained classics are opened

Rejected: the derivation already carries that gap as a stated limit; delaying its publication delays the first principle for a leg that may take long.

## Refutation Criteria

1. **A quotation shown absent from its source** after a reader's check — the record's discipline fails at that point; the rendering and the record are corrected in the same commit, with the correction entered in the ledger.
2. **A translation shown to sharpen** — an inference marked 推断 in the record rendered as a source's claim in English — found by a bilingual reader: the rendering is corrected and the marker restored; if more than a handful are found, the rendering is re-done from the record with a bilingual reviewer.
3. **A not-obtained classic, once opened, contradicting a necessary condition** — N1–N5 are re-derived in a new record; this document is superseded by its own successor with a dated header.

## Regression Clause

If this ADR is reverted, the record and the rendering leave the tree (git history keeps both), the three index rows are removed, and the charter's Known issue 1 reopens as it was. Nothing in the kernel, the battery or the examples depends on this decision.

## Paradigm Check

### P1. What problem does the system solve?

The first principle was stated in a chat, not in the tree; a reader of the repository could not reach the derivation behind the laws.

### P2. What are the system's boundaries?

Two documents and three index rows. The kernel, the battery, the examples, the gates' logic and the other canonical notes are untouched.

### P3. What are the system's primary abstractions?

The *record* (frozen, verbatim, in its language, with its ledger) and the *rendering* (canonical, in the tree's language, quotations mechanical, prose translated).

### P4. What is persistent, what is transient?

The record is persistent and frozen; the rendering is persistent until superseded by a re-derivation; the comparison in §8 is transient by its own date.

### P5. Who may change what?

The record: nobody (frozen). The rendering: a correction commit under the refutation criteria. The derivation itself: a new record, never an edit.

### P6. How does the system perceive itself?

Through its ledger: grades, not-obtained list, correction ledger — and through the gates that keep the rendering linked and stamped.

### P7. Through what channel does a human perceive change?

The intent page's first-principle section points to the derivation; a reader following it lands on the argument, not a summary.

## CAVEATS

- The rendering's prose is a translation; its quotations are not. Fidelity of the former is a reading claim, not a mechanical one.
- The comparison in §8 describes the kernel of 2026-12-28 (v0.14.1) and says so; it is not a statement about the tree today.
- Nothing here re-derives; nothing here audits the kernel against the derivation.
- The record's process notes (rate limits, retrieval tools) are the record's own and are kept as written; they are not the project's practice.

## HISTORY

- 2027-01-02: Proposed and landed in one batch (v0.28.0). The leg's scar, one: the terms gate flagged nine terms in the rendering, two of them inside verbatim quotations (*perception* in Card et al.'s "action to perception" loop, *restore* in Myers's interactor rule) — fixed with disambiguating links beside the quotations, because a quotation is not edited to satisfy a gate.

## References

- [the derivation](../../concepts/canonical/2026-12-28-the-derivation.md) — the canonical rendering.
- [the record](../../research/2026-12-28-ui-essence-derivation-memo.md) — the memo, verbatim, with its ledger.
- Card, S. K., Moran, T. P. & Newell, A. — *The Psychology of Human-Computer Interaction*, Lawrence Erlbaum Associates, 1983, §1.1 (definition A).
- Sacks, H., Schegloff, E. A. & Jefferson, G. — "A Simplest Systematics for the Organization of Turn-Taking for Conversation", *Language* 50(4):696–735, 1974; Schegloff, E. A., Jefferson, G. & Sacks, H. — "The Preference for Self-Correction in the Organization of Repair in Conversation", *Language* 53(2):361–382, 1977; Clark, H. H. & Brennan, S. E. — "Grounding in Communication", APA, 1991, pp. 127–149.
- Halbwachs, N., Caspi, P., Raymond, P. & Pilaud, D. — "Lustre", *Proceedings of the IEEE* 79(9):1305–1320, 1991.
- [ADR-0131](ADR-0131-the-research-charter.md) — the charter whose Known issue this closes.
