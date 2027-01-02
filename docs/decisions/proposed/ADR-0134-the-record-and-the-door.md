<!--
freshness: { owner: "oldaying", reviewed: "2027-01-02" }
-->

# ADR-0134: The record and the door — the changelog cut per version, the README wall retired, the stamps moved by a script

## Status

Proposed (2027-01-02)

## Context

[ADR-0133](ADR-0133-the-live-line.md) made the live documents describe the shipping line. The sweep left four records that lied in a different way — about *when*:

- **The changelog said nothing had shipped since v0.8.0.** A 72,500-word `docs/changelog.md` carried every world-line version — v0.11.0 through v0.27.0, forty-four landed legs — under one `## [Unreleased]` heading, followed by the retired line's released sections v0.1.0–v0.8.0. A record whose "unreleased" section holds sixteen minor versions of landed work is a false claim about what shipped, and a reader cannot tell which day anything landed.
- **The README's first screen was the changelog in disguise.** 676 words of "Since vX.Y.0 (ADR-NNNN) …" in the lead blockquote — the same record, unstructured, paid for at every door visit; and a "Roadmap" section pointing at a matrix that [ADR-0133](ADR-0133-the-live-line.md) moved to `history/` and naming "absorptions from the archive tag" the project forbids.
- **`UPGRADING.md` at the root** — 3,700 words of the retired line's breaking-migration guide (v0.4 → v4 era) on the door of a line that has recorded no breaking migration within itself.
- **`doc-organization.md` still said "Proposed"** — an 11,000-word proposal of 2026-08-28 describing a tree of 19 files and 13 ADRs, every part of which has been implemented for months.
- **The stamps moved by hand.** [ADR-0133](ADR-0133-the-live-line.md)'s Rule 3 made every living document's stamp a checked claim — nineteen files to edit at each version change, by `sed`, with a half-moved set a forgotten command away.

## Decision

1. **The changelog is cut per version, each section dated.** `## [0.27.0] — 2027-01-02` down to `## [0.11.0] — 2026-12-28`, newest first; `## [Unreleased]` stays empty and says so. Dates: from git for v0.20.0 onward (the first commit carrying the version), from the landing ADR's Status date before that (the repository's history begins at v0.20.0). **A leg's entry lands under its own `[X.Y.Z] — date` section the day it lands.**
2. **The retired line's record is history.** The unversioned last days of the legacy line (66 entries, ADR-0096 and earlier) and its released sections v0.1.0–v0.8.0 are `history/changelog-legacy-line.md` (58,700 words, carried verbatim, 81 links re-based). The one unversioned entry that was the shipping line's — the task board — is dated by git (2026-12-30, at v0.21.3) and returned to `[0.21.3]`.
3. **The door is light.** README's lead keeps the positioning sentence and the architecture sentence and loses the wall (676 words → two pointers: the changelog and the limitations ledger). The "Roadmap" section becomes "Research agenda": the open questions are the limitations ledger, and a leg is chosen by the question it settles ([ADR-0131](ADR-0131-the-research-charter.md)).
4. **`UPGRADING.md` is `history/UPGRADING-legacy-line.md`** — a frozen record of the retired line. The world line's break is its start (v0.11.0, [ADR-0098](ADR-0098-removal-leg-legacy-line-retires.md)); its retired symbols are the deprecation registry's.
5. **`doc-organization.md` is marked what it is**: Accepted and implemented — the tree, the lifecycle-as-directory, the generated index and the doc gates exist — and a record of the proposal at its date (counts, paths and the retired papers it named canonical are of 2026-08-28). Its content is not rewritten here.
6. **`scripts/bump_version.sh` (`make bump LEVEL=patch|minor|major`)** moves the release triplet in `world.h`, the `Status:` comment line, the glossary's stamp and every living document's stamp together, and prints the parts only the leg's author can write (the header's history paragraph, the changelog section). A document stamped with neither the old nor the new release is reported and left alone. [`versioning.md`](../../concepts/state/versioning.md) states the rule the script serves.

## Essence Check

### Q1. Which essence axis does this decision affect?

An instrument leg; the falsifier it serves is the **record's truth about time**. The project's deliverable is falsifiable claims; a claim that cannot be dated cannot be audited against the tree that made it. The ledger's own law — L1, an entry's identity is its logical instant — is the tradition this applies to the repository's record of itself (Fowler's event sourcing: the log *is* the truth, and a log that does not delimit its events is not a log). The axes are untouched; their history is what becomes addressable.

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions:** the door drops 676 words of chronology for two pointers; "what shipped when" is one heading away instead of a 900-line search; a version bump is one command instead of nineteen edits. **Increases:** every leg now owes a dated `[X.Y.Z]` heading — a small, mechanical discipline; and a reader who liked the README's narrative history must read the changelog for it.

### Q3. Is there a gap between the claim and the implementation?

Two: the dates before v0.20.0 are the landing ADRs' Status dates, not commit dates (the repository's history starts at v0.20.0) — an approximation, stated where the reader meets it; and the per-version headings are enforced by convention, not by a gate. The second is the Refutation Criteria's first clause.

### Q4. What is the cost, and who can verify it?

One script (80 lines), one make target, one restructured file, two moved records. Anyone verifies: the changelog's headings against `git log` for v0.20.0 onward; `make bump LEVEL=patch && git diff --stat` shows the stamps moving together (revert afterwards).

### Q5. What are the counterexamples?

- **A dated heading over an undated truth.** A section's date is the commit's date; a leg that sat in review for days lands under the landing day, not the writing day. The record dates *landing*, honestly, and says so.
- **A stamp moved by script over a document that was not re-read.** The bump script does to nineteen stamps in one second what [ADR-0133](ADR-0133-the-live-line.md)'s Q5 warned about — its Rule 3 measures a date, not a reading. The script makes the motion cheap; the reading is still the leg's.
- **Keep a Changelog as ritual.** Headings for their own sake. The heading is the claim "this landed on this day"; nothing else is claimed.

## Verification

- `docs/changelog.md`: 37 version sections, each dated, newest first, `[Unreleased]` empty; 39 `###` entries (the task board restored to `[0.21.3]`); 14,450 words. The dates of v0.20.0 onward equal the first commit carrying each `PLANEX_VERSION` (twenty checks, `git log -- include/planex/world.h`); the dates before are the landing ADRs' Status dates.
- `history/changelog-legacy-line.md`: 138 `###` entries carried verbatim, 58,700 words, 81 links re-based by the rewriter; `check_links` green.
- README's lead: 97 words + one pointer sentence; no "Since v" sentence remains (`grep -c "Since v" README.md` → 0).
- The bump script, tested: a patch bump moved the triplet, the `Status:` line and 11 stamps, reported 0 stray, and `check_live_line.sh --check` (24 live / 19 stamped) and `check_doc_freshness.sh` stayed green on the bumped tree; the test bump was reverted before this leg's own.
- The fourteen doc gates green; `make test_world` 315/315; `check-examples`, `check-build-sync`, `check-compression` unchanged. The version reads `0 / 27 / 1`.

## Consequences

### Positive

- "What shipped, and when" has one true answer per version, at the heading.
- The first screen says what the project is, not what it did; the chronology lives where chronology belongs.
- A version change can no longer leave a half-moved stamp set — the gate's Rule 3 and the script close the loop from both ends.
- Two retired-line records leave the door (`UPGRADING.md`) and the record file (the legacy changelog) for `history/`.

### Negative

- Dates before v0.20.0 are approximations by ADR Status (the git history begins there); the docs index says so.
- The bump script can move a stamp on a document nobody re-read; the gate cannot tell.
- `doc-organization.md` is now flagged as a dated record but still 11,000 words of a superseded tree description at the top of `docs/`.

### Neutral but real

- The changelog's format is Keep a Changelog's; no compare-link footers are generated.
- `world.h`'s header history grows by a paragraph per version; it is the kernel's own changelog and stays.

## Known issues

- No gate checks that a new entry lands under its dated section; `[Unreleased]` can fill again by omission. A `check_changelog.sh` (every `###` entry under a dated heading; `[Unreleased]` empty at a release) is the natural next gate.
- Pre-v0.20.0 dates are ADR Status dates; if a better source appears (the archive tag's history), the headings should be corrected in one commit.
- `doc-organization.md`'s content remains the 2026-08-28 record; a rewrite for the live tree is not commissioned here.

## Alternatives Considered

### Keep `[Unreleased]`, add headings without dates

Rejected: a heading without a date is a label; the point is that "what shipped when" be answerable.

### Keep the wall, collapsed behind a `<details>`

Rejected: the door should say what the project is; the chronology is a link away in every format.

### Delete the legacy record and `UPGRADING.md`

Rejected for the same reason as [ADR-0133](ADR-0133-the-live-line.md): records are kept (intellectual history, reversibility, the audit trail); they move to `history/`.

### A bump script that also writes the changelog stub and the history paragraph

Rejected: it would author text. The script moves what is mechanical (numbers) and prints what is not.

## Refutation Criteria

1. **The record drifts again.** `[Unreleased]` holds a landed leg's entry for more than one leg, or an entry lands with no dated section — the convention failed and needs its gate.
2. **A date is shown wrong.** A pre-v0.20.0 heading differs from the version's true landing day by more than a day and the approximation is not corrected.
3. **A stamp is moved over a stale truth.** The bump script updates nineteen stamps and one of the documents no longer describes the new release; nobody re-read it. Rule 3 stays green and the claim is false.

## Regression Clause

If this ADR is reverted, `git checkout` of the previous changelog restores the monolithic record, the two records return to the door and the root, the README wall is restored from history, and the script and target leave the tree; stamps move by hand again. Nothing in the kernel, the battery or the examples depends on this decision.

## Paradigm Check

### P1. What problem does the system solve?

The record said nothing had shipped for sixteen minor versions, the door repeated the record, and the stamps were a by-hand ritual. The record is now dated per version, the door is light, and the motion is a command.

### P2. What are the system's boundaries?

`docs/changelog.md`, the README's lead and roadmap section, two records moved to `history/`, `doc-organization.md`'s status line, one script and one make target. The kernel, the battery, the examples and the gates' logic are untouched.

### P3. What are the system's primary abstractions?

A *version section* (a dated claim that work landed), a *record* (frozen, in `history/`), and a *bump* (the release and its stamps moving as one).

### P4. What is persistent, what is transient?

The per-version cut and the bump command are persistent; every date, heading and stamp is transient by design.

### P5. Who may change what?

The owner, through a leg: its entry lands under its dated heading; the script moves numbers; `history/` is frozen.

### P6. How does the system perceive itself?

`check_live_line.sh` (the stamps), `check_doc_freshness.sh` (the glossary and the counts), `check_links.sh` (the re-based records); the per-version headings are convention-checked until their gate exists.

### P7. Through what channel does a human perceive change?

The changelog's top: a dated section per landed leg, and an `[Unreleased]` that is empty.

## CAVEATS

- The dates before v0.20.0 are approximations by ADR Status, stated, not commit dates.
- The bump script moves numbers, not truth: a stamp it rewrites says "this document is current" only if someone read it.
- The per-version headings are a convention, not a gate, until Known issue 1 is closed.
- The legacy record is large (58,700 words) and frozen; its size is the retired line's, not a claim about the shipping one.

## HISTORY

- 2027-01-02: Proposed and landed in one batch (v0.27.1). The leg's scars, four: the cut duplicated the `[Unreleased]` heading; the task-board entry, unversioned in the old file, was misfiled into the legacy record by its missing tag — git dated it and it returned to `[0.21.3]`; the bump script died silently under `set -e` because `read` returns non-zero at EOF without a newline (a here-string fixed it); and the test bump's revert by `git checkout` wiped two uncommitted index edits of this same leg, which were redone.

## References

- Fowler, M. — "Event Sourcing", 2005 (the log as the truth; events delimited).
- Keep a Changelog — https://keepachangelog.com/ (the format the sections follow).
- [ADR-0133](ADR-0133-the-live-line.md) — the live-line gate whose Rule 3 the bump script serves.
- [ADR-0131](ADR-0131-the-research-charter.md) — the research agenda the README's section now states.
- [the history README](../../concepts/history/README.md) — the records' index.
