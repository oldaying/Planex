# ADR-0088: Docs-vs-kernel consistency — the kernel vocabulary glossary'd, the header's two-layer statement, and the freshness gate's checks 5 & 6

## Status

Proposed (v0.10.7)

## Context

The 2026-12-15 reader-audit question was blunt: "the kernel was
rewritten to the band paradigm — why does it still look like the
abstraction paradigm? why are the seven abstractions still there?"
The two-layer answer is real (ADR-0056: the band kernel is the
shipping kernel; the seven-abstraction surface is the public API
ported onto it) — but the audit found the answer was not evenly
distributed:

1. **The glossary** (`docs/reference/glossary.md`, the term
   registry every canonical doc links into) carried NONE of the
   kernel's vocabulary — no band, no entry, no cursor, no fold,
   no justification — ten versions after the kernel shipped
   (v0.6, ADR-0056). A reader entering through the glossary sees
   the abstraction paradigm only. (CPython's in-tree glossary
   mixes language and interpreter vocabulary — GIL, bytecode,
   borrowed reference — in one table; that is the standard this
   repo missed.)
2. **planex.h** (the first file an API reader opens) still opened
   with the pre-kernel framing and its `Status:` comment said
   v0.8.0 while its own `#define PLANEX_VERSION` said 0.10.6 —
   a self-contradiction inside one file.
3. **canonical/intent.md**'s seven-abstractions section had no
   pointer to the substrate layer.

Root cause (the same class as the gate's founding finding): the
ADR-0056 sync list covered README/architecture/changelog but
omitted the glossary and the header comment — and no gate watched
those files, so the drift was invisible to CI. PostgreSQL's
equivalent discipline is procedural (a patch without docs is
"automatically considered a WIP"); this repo mechanizes it —
`check_doc_freshness.sh` — but its checklist stopped at four
pairings.

## Decision

1. **The kernel vocabulary is glossary'd** — five entries, each
   with the machine symbol it names and the anchor canonical docs
   can link: **Band** (the substrate, ADR-0056, 20+ append sites
   in planex_surface.c), **Entry** (V6Entry, the single
   primitive), **Cursor** (V6Tape's `Seq cursor`, undo-is-cursor),
   **Fold** (v6_tape_fold, the read side), **Justification** (the
   auditability mechanism), plus **Tape** as a synonym entry (the
   research lineage's name; it survives in tape_kernel.h and the
   make targets, so it needs a resolvable definition).
2. **planex.h states the two layers** in its header comment
   ("this header is the public seven-abstraction surface; the
   kernel underneath is the band kernel — every px_* operation
   below appends to it. The surface is the language; the band is
   the mechanism") and its Status comment is version-paired with
   the define (v0.10.7).
3. **intent.md's seven-abstractions section carries the substrate
   pointer** — a blockquote naming the band kernel, ADR-0056, the
   architecture doc, and the glossary band anchor.
4. **The freshness gate grows checks 5 and 6** (the root fix —
   the drift class becomes a CI failure, not an audit finding):
   - **Check 5, kernel-vocabulary pairing**: the five core terms
     must each have their machine symbol present in
     `include/planex/tape_kernel.h` AND a glossary anchor — a
     renamed kernel symbol or a deleted glossary entry fails CI.
   - **Check 6, header-status pairing**: planex.h's `Status: vX`
     comment must equal its own `PLANEX_VERSION` — the
     self-contradiction class, machine-checked.
   The synthetic mode plants one violation per check (the fold
     anchor deleted; the Status comment rewound), and the gate
     must fire ≥6 findings — the falsifiability leg.
5. **Version 0.10.7** — the glossary, the header comment, and the
   gate are shipped artifacts; the freshness pairings ride.

## Alternatives Considered

1. **A dedicated "kernel vocabulary" document.** Rejected: the
   glossary IS the term registry — canonical docs link glossary
   anchors by contract (a glossary term used unlinked in
   canonical/ fails CI). A second registry would fork that
   contract. CPython's precedent: one glossary, both layers.
2. **Renaming the seven abstractions' docs to lead with the
   band.** Rejected: the seven ARE the public API's language;
   planex.h is unchanged in its declarations. The fix is to
   document the layering, not to re-skin the surface — the
   abstraction paradigm is the interface, not a leftover.
3. **Procedural discipline only (a README checklist item).**
   Rejected: the repo's own history is the counter-example — the
   ADR-0056 sync list was exactly such a checklist and it missed
   two files. The PostgreSQL WIP-downgrade convention works for a
   human review queue; this repo's equivalent is the gate.

## Consequences

- A reader entering through ANY of the three doors (README,
  glossary, planex.h) now meets the same two-layer statement —
  the presentation gap the audit found is closed at the term,
  API, and concept levels.
- The glossary's C/B/E/F/J/T sections gain entries; anchors
  (`#band`, `#entry`, `#cursor`, `#fold`, `#justification`,
  `#tape`) are now link targets for canonical docs.
- The gate's PASS line reports the new pairings (status==version,
  5 kernel-vocab terms); its synthetic mode requires ≥6 findings.
- Future kernel-vocabulary additions have a registration path:
   add the term to the glossary AND to
   KERNEL_VOCAB_REQUIREMENTS, or the gate stays silent about the
   new term (the requirement list is the vocab's manifest —
   same shape as test_completeness's EXPECTED_* constants).
- No code change: src/ and the public API declarations are
  untouched; this is docs + gate + header comment.

## Validation

- `bash scripts/check_doc_freshness.sh --check` — PASS with the
  new pairings reported.
- `bash scripts/check_doc_freshness.sh --synthetic` — 6/6
  planted violations caught (the two new ones: fold-anchor
  deletion, Status rewind).
- The gate caught its own author mid-cycle: the first run fired
  on `cursor` (missing entry + a guessed symbol name
  `v6_tape_cursor` that does not exist — the real form is
  V6Tape's `Seq cursor` field). The committed requirement list
  carries the field form.
- Full battery post-change: make 41/41 both feature sets, ctest
  46/46, tape/completeness/docs/build-sync/examples green.

## Refutation Criteria

This decision is wrong if: the two-layer statement in planex.h
ever reads as "the seven abstractions are deprecated" (they are
the API — the statement must keep saying so); or the
KERNEL_VOCAB_REQUIREMENTS manifest diverges from the glossary's
actual kernel entries (a term in the glossary but not the
manifest is unwatched drift — the manifest must grow with the
vocabulary); or check 5's symbol coupling proves too brittle
(a kernel refactor renaming V6Tape should update the manifest in
the same commit, which is exactly the pairing's point — if it
instead blocks legitimate refactors, narrow the coupling).

## Regression Clause

A successor may extend the kernel vocabulary (add terms to the
glossary AND the manifest in one commit) but must not remove the
check-5/6 pairing without a successor ADR naming what replaced
the enforcement. Removing glossary entries that canonical docs
link to already fails the existing unlinked-term contract.

## CAVEATS

Not claimed: full kernel documentation (tape_kernel.h's own
header remains the kernel's reference — the glossary entries are
orientation, not API docs); no audit of the OTHER 130+ glossary
entries for staleness (out of scope; the pre-existing
Confidence/Cognitive letter-order quirk in the C section was
noticed and deliberately left — it predates this cycle and no
gate checks section ordering).

## Known issues

1. Check 5 watches five terms; the kernel's full public face
   (compaction, LOD, ledger, arrangement, protocols) is not in
   the manifest. That is a floor, not a ceiling — the manifest
   is designed to grow.
2. Check 6 pairs the Status comment with the define but cannot
   verify the Status comment's PROSE (the "stdout + windowed
   demos" sentence could still drift semantically); prose
   freshness remains a human review duty.

## HISTORY

- 2026-12-15: proposed (the reader-audit's three findings closed;
  the gate extended with checks 5 & 6; the gate's first catch was
  its own author's cursor omission).

## References

- docs/reference/glossary.md — the six new entries (Band, Cursor,
  Entry, Fold, Justification, Tape)
- include/planex/planex.h — the two-layer header statement; the
  Status==VERSION pairing
- docs/concepts/canonical/intent.md — the substrate pointer
- scripts/check_doc_freshness.sh — checks 5 & 6 and their
  synthetic violations
- ADR-0056 (proposed) — the kernel swap this ADR documents the
  presentation of
- ADR-0051/ADR-0052 (proposed) — the band paradigm's registration
  and stratum rewrite
- The audit's external anchors: sqlite.org/arch.html (stable API
  + official internals doc as one posture), PostgreSQL's
  Submitting-a-Patch checklist (docs-or-WIP), CPython's in-tree
  Doc/glossary.rst (mixed-layer vocabulary)

## Paradigm Check

### P1. No layer moved: docs, one header comment, and a gate script; src/ and API declarations untouched.
### P2. No new platform escape: the gate is bash+grep over the tree, no network, no backend.
### P3. Every rung identical: the gate runs the same in --check and --synthetic modes on any copy; no feature-set dependence.
### P4. The invariants each have a leg: version pairing (check 1), status pairing (check 6), vocab pairing (check 5) — each with a synthetic violation that must fire.
### P5. The trade-off is named: registry fork vs glossary (Alternative 1), procedural vs mechanized (Alternative 3).
### P6. Falsifiable: the manifest-is-a-floor refutation and the symbol-coupling brittleness criterion are concrete.
### P7. Claims exactly what shipped: five terms + synonym, not "full kernel docs" (CAVEATS names the boundary).
