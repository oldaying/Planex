<!--
freshness: { owner: "oldaying", reviewed: "2026-12-28" }
-->

# ADR-0098: The removal leg — the legacy band-kernel line leaves the tree

## Status

Proposed (2026-12-28, owner-ordered)

## Context

ADR-0097 made the Acta kernel the architecture and deliberately kept the legacy line as a differential baseline: "the seven-abstraction face is superseded as architecture, not deleted in this batch… its removal is a scheduled leg." That hedge was the assistant's, not the owner's. The owner's direction (2026-12-28) closes the question: the adoption was commissioned as **greenfield** — new kernel, new mechanisms, no compatibility constraint — and a shipping tree that still carries `include/planex/tape_kernel.h` answers a question the project has already settled. The standing question was never whether the old kernel is harmless; it is that a repo whose core asset is "claims == reality" cannot carry an architecture claim (README line one: "a UI library whose kernel is Acta") next to a second, larger kernel that the claim's own ADR scheduled for deletion.

What leaves with this ADR — the entire legacy line, one archive tag away (the discipline's research basis is the same the deprecation registry carries: Linux's `Documentation/process/deprecated.rst`, <https://github.com/torvalds/linux/blob/master/Documentation/process/deprecated.rst>, and wolfSSL's CyaSSL→wolfSSL compatibility layer — announced 2015, removed at 5.6.4 in 2023, <https://www.wolfssl.com> — the precedent that a removal horizon must be explicit, and that a closed horizon is a completed promise, not a broken one):

- **The band kernel** (`include/planex/tape_kernel.h`, `src/act/tape_kernel.c`) and its public face `include/planex/planex.h` (194 symbols, the Path C seven-abstraction vocabulary: Estimate / Relation / Closure / Perception / px_loop / intent compilation / px_interaction).
- **The three plane directories** that existed to serve that face (`src/act/`, `src/meaning/`, `src/present/` — 31 files), including the platform backends (x11 / win32 / cocoa / headless), shaping, IME preedit, clipboard, and the a11y bridges.
- **The legacy test surface**: the 41-suite battery, the 108/113-law tape battery and bench, the fuzz harness, the completeness corpus test (68 patterns × 4 invariants), and every suite in `tests/MANIFEST` except `test_acta`.
- **The 33 legacy examples** and their goldens; `examples/acta_counter.c` stays.
- **The classic arm of the intentflow baseline** (`instruments/intentflow/baseline/app/classic_arm.c`): its whole purpose was to call the `px_*` face as the differential's control. The ifl core, the slice arm, the calibration/property suites, the E2 harness, the derivation tree, and the v5c client are self-contained (`ifl_`/`if5_`/`if5c_` namespaces) and stay, green in CI.
- **The gates whose object was the legacy architecture**: the plane-direction gate (ADR-0094's one-way rule had only legacy files to check) and the completeness-corpus gate (its test was a legacy program). The adoption-quarantine gate is *inverted*, not removed: from this ADR on it enforces THIS retirement's post-state (see Decision 3).

Everything removed is preserved at tag **`legacy-band-kernel-2026-12-28`** (the last green tree carrying the line) — the same whole-stratum archive discipline as ADR-0057 (`v4/`, files in git history at e993588) and ADR-0058 (`conv/`, at 2ccdc65).

## Decision

1. **The removal is immediate and whole-line.** The compressed deprecation cycle is honest because the owner ordered it: ADR-0093's window system exists to protect *consumers* of a shipping API; this repository has no out-of-tree consumers (the adoption Stage-0 precondition has been UNMET and machine-reported on every CI run since ADR-0054 — the standing record in `check_adoption_quarantine.sh`'s LEG 2), and the one in-tree consumer (the classic arm) retires in the same commit.
2. **The deprecation registry records the retirement at face granularity**, not as 194 symbol rows: one row for the band-kernel face (`planex.h` + `tape_kernel.h` + the plane tree), removed at v0.11.0 citing this ADR and the archive tag. `check_deprecation_registry.sh` gains the corresponding whole-face branch: when the header itself is absent between commits, the face-level row satisfies the retire discipline. The two rows already marked `deprecated` (`px_closure_bind_graph`, `px_closure_get_status`) flip to `removed` — their window closed with the face that carried them.
3. **The quarantine gate inverts.** `check_adoption_quarantine.sh` LEG 1 previously *required* `tape_kernel.c`/`tape_kernel.h` to exist (ADR-0056's post-state). From this ADR on it requires the opposite: the retired files must NOT reappear (`include/planex/tape_kernel.h`, `include/planex/planex.h`, `src/act/`, `src/meaning/`, `src/present/`, the classic arm) — the machine form of this ADR's Regression Clause, same pattern as every prior retirement gate.
4. **Version v0.11.0** (architecture line: v9). The version constant moves to the surviving public header (`include/planex/acta.h`, `PLANEX_VERSION`), and `check_doc_freshness.sh` pairs the glossary against it. The kernel-vocabulary pairing repoints from tape symbols to Acta symbols (`acta`/`acta_entry`/cursor/`acta_fold`/justification) — the glossary anchors (ADR-0088's) keep their ids; the machine symbols change because the machine changed.
5. **The instruments stay a research record, exempt from the enum-claim universe**: `check_doc_freshness.sh`'s checked-doc set now excludes `instruments/` (frozen records, the `docs/research` class). The baseline's Makefile drops the classic arm; the E-series runbook gate, the rebound gate, and the derivation/client suites keep running unchanged.
6. **The mutation baseline repoints at the Acta kernel**: five one-line mutants in `src/acta/core.c`, killed by the 53-law battery (`make test_acta`) — the same five-operator shape (boundary flip, constant offset, operator replace, early return, dropped clamp), the same nightly cadence.

## Essence Check

### Q1. Which essence axis does this decision affect?

None of the six essence axes — the Acta kernel's essence derivation is untouched. This decision is about the *tree's honesty*: the state axis (one kernel, not two) and the communication axis (the README's first line and the shipping tree agree).

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions:** a new reader meets exactly one kernel, one vocabulary, one set of laws; the repository map loses three plane directories, 41 suites, 33 examples, and the whole "two public faces" apology paragraph from ADR-0097's Consequences; the deprecation registry becomes a history document instead of an active window tracker.

**Increases:** the capability drop is real and registered — until the backend leg lands, this repository cannot open a window, shape text, or drive a screen reader; anyone who needs those today must check out the archive tag. The differential that produced the intentflow findings loses its classic arm going forward (the recorded data stays).

**Net assessment:** compresses the *architecture's* bandwidth at a known, registered cost in *capability*. That trade is exactly what "greenfield adoption, compatibility not a constraint" ordered.

### Q3. Is there a gap between the claim and the implementation?

Claim: the legacy line is gone and the gates enforce its absence. Implementation: the deletions in this commit; the inverted quarantine gate fails on any resurrected path; build-sync sees one example and four Acta sources in both build systems; the enum-claim gate's universe is `acta.h` alone; the doc-freshness gate pairs the glossary against acta.h's version. Residual: the *documentation corpus* still describes the legacy surface in reference/canonical pages — updated in this same commit to point at the archive tag (the pages that were pure legacy capability docs are marked historical rather than rewritten, because rewriting a capability the tree no longer has would be the opposite of honesty).

### Q4. What is the cost, and who can verify it?

- **Cost:** every number the repo quotes about itself shrinks (41 suites → 1 battery + instruments; 34 examples → 1; 194+40 symbols → ~40); the backend-absorption leg must resurrect from the tag rather than refactor in place.
- **Who can verify:** anyone running `make check-build-sync` (1 example, 4 sources, both systems), `scripts/check_adoption_quarantine.sh --check` (LEG 1 inverted), `make check-deprecation` (the whole-face branch), or simply `ls include/planex/` — one header.

### Q5. What are the counterexamples?

- A consumer of the legacy `px_*` API: for them this is a hard break with no window. The counterexample stands and is discharged by the Stage-0 record: there are none (LEG 2's standing UNMET is precisely this claim's evidence, machine-witnessed since 2026-12-10).
- The backend leg loses in-place refactoring: absorbing x11/shaping/IME now means copying from the tag. Real cost, accepted: a greenfield kernel deserves a deliberate port, not an inheritance.

**Scope statement:** this decision covers the shipping tree only. Research records (ADR corpus, `docs/research/`, `instruments/` observations and derivations) keep their historical mentions of every retired identifier — they are snapshots, not claims about the present.

## Verification

- [x] `make test_acta` → 53/53, ALL LAWS VERIFIED (both build tracks; ASan/UBSan clean locally).
- [x] `make check-examples` → acta_counter PASS against its golden.
- [x] `make check-build-sync` → 1 example, 4 src/acta files, referenced by both build systems; all literals resolve.
- [x] `scripts/check_adoption_quarantine.sh --check` → LEG 1 INTACT under the inverted assertions (the retired paths are absent); LEG 2 still reports UNMET honestly.
- [x] `make check-deprecation` → the whole-face branch accepts the face-level registry row; the selftest still fires.
- [x] `make check-docs` → glossary pairs with acta.h's PLANEX_VERSION; kernel vocabulary pairs with Acta symbols; every cited ADR resolves; no phantom enum claims outside the exempt classes.
- [x] `make -C instruments/intentflow/baseline test` (minus the classic arm) and the derivation + client suites green.
- [x] `scripts/mutation_baseline.sh` → 4/5 mutants in `src/acta/core.c` killed by the 53-law battery — **a claim corrected in the record**: M2 (the redo guard's boundary flip) SURVIVED, found by the baseline rerun at ADR-0099; the original "5/5 verified" here was wrong (the rerun on this ADR's own tree is the witness). Killed since ADR-0099's L2.12 law (the redo-at-head boundary); the baseline is 5/5 from that commit on.
- [x] The archive tag `legacy-band-kernel-2026-12-28` exists and carries the full legacy line at its last green state.

## Consequences

### Positive

One kernel, one claim, one vocabulary; the README's first line and the tree agree; CI's per-push surface drops to what the architecture actually is; the repo's gate count shrinks by the two gates whose object was the legacy architecture.

### Negative

The window/backend gap becomes absolute until the backend leg (no headless pixel demos, no X11 smoke, no AT-SPI probe, no shaped-text suites); the intentflow differential is a closed record now (its control arm is archived with the kernel it called).

### Neutral but real

The changelog's per-version history remains the only place where the legacy API's shape is described in present tense for its era; the deprecation registry becomes a retirement ledger (windows all closed).

## Known issues

- The Acta kernel is stdout-only; every pixel-path capability (windows, fonts, shaping, IME, a11y) is a future leg against the archive tag. Registered in ADR-0097's known issues; unchanged by this ADR — only more visible now that the alternative path is gone from main.
- `tests/MANIFEST` now names one suite; its "single list" discipline survives trivially, but the file's comment history still describes the retired battery (kept: the manifest's comments are the archive of its own rule).

## Alternatives Considered

### Keep the line as a differential baseline (ADR-0097's original hedge)

Rejected by the owner: greenfield was the commission; the hedge produced a tree whose architecture claim needed a two-paragraph apology, and the standing question "why is the old kernel still here" is itself evidence the hedge failed its audience. A differential baseline whose reference arm is scheduled for deletion is a deferred cost with interest: every new gate must decide which kernel it guards, every new reader must learn two vocabularies, and every claim carries an asterisk.

### Stage the removal through ADR-0093's window system (deprecate v0.11, remove v1.0)

Rejected: the window system protects consumers; there are none (Stage-0 UNMET, machine-reported since 2026-12-10). A window without a protected party is ceremony, and ceremony in a claims-equal-reality repo is a lie with a schedule. The compressed cycle keeps the registry honest: one face-level row citing this ADR and the archive tag, not 194 rows of per-symbol theater.

### Retire only the kernel files, keep the backends as a "capability pool" directory

Rejected: the backends exist to implement the retired face (`present_internal.h` includes `tape_kernel.h`; the backend `px_*` entry points are the face). Keeping them means keeping the face under another name — the exact smuggling shape the quarantine gate exists to catch. The pool stays available at the archive tag, which is the same bytes with an honest label.

### Also purge the instruments and every doc mention

Rejected: research records and ADRs are snapshots, not claims; rewriting them would falsify the record. The line between present-tense claims (updated) and historical records (preserved) is drawn by the existing gate exemption sets — instruments/ joined the exempt classes for the enum-claim gate in this same ADR.

## Refutation Criteria

This decision is wrong if: (a) any out-of-tree consumer of the `px_*` face surfaces (the Stage-0 record gains a citation and the removal becomes a breaking promise rather than a closed question); (b) the backend-absorption leg proves materially harder than a port (evidence: the leg's first N commits are dominated by resurrecting rather than porting); or (c) the Acta battery's kill power regresses without the legacy suites cross-checking the kernel (evidence: a future mutation-baseline survivor that a retired legacy suite would have caught). Any of these reopens the ADR with the evidence attached.

## Regression Clause

If the retired files reappear without a new ADR superseding this one — `include/planex/tape_kernel.h`, `include/planex/planex.h`, any file under `src/act/`, `src/meaning/`, `src/present/`, or the classic arm — the inverted quarantine gate fails CI at the moment of the attempt, and the burden of proof (a new ADR with an essence check) sits on whoever re-adds them. The archive tag is the only sanctioned resurrection path.

## Paradigm Check

### P1. What problem does the system solve?

Coupling a ~10-bits/s intentional system to a GHz computational system through a shared, attested record of acts. The legacy line solved the same problem with a different answer; this ADR removes the second answer so the first can be judged on its own.

### P2. What are the system's boundaries?

The Acta kernel's boundary is the ledger: state ≡ fold of the visible prefix. The tree's boundary after this ADR: `include/planex/acta.h` + `src/acta/` + the battery + the tour; everything else is research record or gate.

### P3. What are the system's primary abstractions?

Eight laws (L1–L8) — unchanged by this ADR; the removal makes them the *only* abstractions the shipping tree offers.

### P4. What is persistent, what is transient?

The ledger persists (append-only, cursor-bounded visibility); the presentation tree, behaviors, and machine phases are per-frame transient. The legacy line was transient at architecture scale all along — this ADR is the commit where that became true in the filesystem.

### P5. Who may change what? (the permission model)

Unchanged from ADR-0097: everything mutates through `acta_commit`; this ADR changes no kernel permission, only which kernel exists.

### P6. How does the system perceive itself?

By folding its ledger. The repo perceives itself through its gates — and after this ADR, the gates assert one kernel, not two.

### P7. Through what channel does a human perceive change?

One typed presentation tree, one canonical serialization. For a human reading the repository: one README claim that the tree now satisfies without an apology paragraph.

## CAVEATS

- This ADR removes capability, not just code. Until the backend leg lands, "Planex can render a window" is FALSE for main and TRUE for the archive tag — any doc or talk claiming otherwise after this commit is drift.
- The instruments' exemption from the enum-claim gate is a classification decision (frozen research records), not a weakening of the gate: new present-tense claims in checked docs still require machine-surface identifiers.
- The whole-face deprecation-registry branch is a new code path in a gate; its selftest covers the per-symbol shape, the face branch is covered by this commit itself being the first whole-face removal the gate has ever seen.

## HISTORY

- 2026-12-28 (post-landing correction): the Verification box's "5/5 mutants killed" claim was false — the baseline rerun during ADR-0099's landing found M2 (redo guard `>=` → `>`) surviving on this ADR's own tree: the 53-law battery tested `acta_can_redo` (the query) at the head but never `acta_redo` (the action). The box above is corrected in place, the killing law (L2.12) is ADR-0099's, and the correction is recorded here rather than papered over — the same discipline as ADR-0097's core.c recovery note.
- 2026-12-28: Proposed and landed in one batch (the owner-ordered greenfield adoption; the archive tag `legacy-band-kernel-2026-12-28` marks the pre-removal state).

## References

- Code: [include/planex/acta.h](https://github.com/oldaying/Planex/blob/76db42f/include/planex/acta.h); [src/acta/](https://github.com/oldaying/Planex/blob/76db42f/src/acta); [tests/test_acta.c](https://github.com/oldaying/Planex/blob/76db42f/tests/test_acta.c)
- The face being removed: ADR-0097 (its own Decision 3 scheduled this leg); ADR-0093 (the window system this removal short-circuits, and why that is honest here); ADR-0056 (the band-kernel retirement whose gate pattern this ADR inverts); ADR-0057 / ADR-0058 (the whole-stratum archive precedents)
- Evidence: the adoption Stage-0 standing record (`scripts/check_adoption_quarantine.sh` LEG 2, UNMET since 2026-12-10 — the no-consumers claim, machine-witnessed)
- Owner direction: 2026-12-28 — greenfield adoption of the new kernel and mechanisms; the legacy kernel file's presence questioned directly
