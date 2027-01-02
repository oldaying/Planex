<!--
freshness: { owner: "oldaying", reviewed: "2027-01-02" }
-->

# ADR-0131: The research charter — UI essence derivation as the first principle, the library as the proof instrument

## Status

Proposed (2027-01-02)

## Context

The owner set the project's positioning on 2027-01-02, in one sentence:

> 本项目是一个研究型项目，核心是把“UI 本质推导”作为第一性原理，理解“UI是什么”，回答“UI怎么做”。探索坚守 UI 本质的 GUI 库的可能性。

Rendered: *this is a research project; its core is "UI essence derivation" taken as the first principle — understanding what a UI is, answering how to do UI — and it explores the possibility of a GUI library that holds to the UI essence.* That sentence is the commission this ADR writes into the tree. Three things in the repo contradict it today:

1. **The front doors say "product".** [README.md](../../../README.md) opens with "a UI library whose kernel is world" and a version wall; the first thing a reader is shown is a Quick Start. Nothing in the first screen says research, first principle, or the two questions.
2. **The designated read-first page describes the retired line.** [canonical/intent.md](../../concepts/canonical/intent.md) — the one-page orientation sheet every reader is sent to before anything else in `canonical/` — still states the v0.7 vision ("typed values flowing through a denotation pipeline"), the retired abstraction set, the retired loop, and a gate table with a retired corpus gate. It predates the [world kernel](../../concepts/canonical/2026-12-27-world-route.md) ([ADR-0097](ADR-0097-the-acta-kernel.md)) by thirteen minor versions and the [removal leg](ADR-0098-removal-leg-legacy-line-retires.md) that archived that line.
3. **The first principle is practiced but never stated as the principle.** The 2026-12 redesign derived the kernel from a primary definition through four gates — default refusal, essence necessity, the exclusivity argument, evidence-chain discipline ([the mechanism redesign](../../concepts/canonical/2026-12-25-mechanism-redesign.md)); the world route writes the derivation as essence sentence → four requirements → eight laws ([§2](../../concepts/canonical/2026-12-27-world-route.md)); every ADR carries the five essence questions ([ADR-0011](../accepted/ADR-0011-essence-justified-abstraction-exempts-rule-of-three.md), [ADR-0014](../validated/ADR-0014-validated-stage-and-essence-justified-enforcement.md)); and the owner's own word for the library is instrument — "GUI库是证明仪器，需要实现它" (2026-12-31). But "what a UI is" and "how to do UI" are answered in research notes and ADR preambles, not as the project's stated questions; and the last three landed legs (the type, density and access tours) were selected by *which platform half is next* — a product-completeness criterion, legitimate only because each one closed a registered residual with a read-back oracle.

One history lesson governs the word "derivation" here. The v4 line called itself essence-derived; the [v4 audit](../../concepts/history/essence-derivation-v4-clean.md) (Parts VII–VIII) found the code had preceded the derivation — 0 of 10 constitutive demands of first-principles derivation — and [ADR-0010](../accepted/ADR-0010-v4-design-rationale-not-essence-discovery.md) downgraded the claim to design rationale. The charter must use the word only in the sense that audit left standing.

## Decision

1. **Planex is a research project.** Its deliverables are answers and falsifiable claims about UI, not platform coverage or features. The GUI library is kept as the **proof instrument** — the thing that makes the claims testable — and is not a product.
2. **The first principle is UI essence derivation: two questions.**
   - **What a UI is.** The project's answer starts from the HCI founding textbook's own definition — "the user and the computer engage in a communicative dialogue whose purpose is the accomplishment of some task … both … have access to the stream of symbols … each can interrupt, query, and correct … All the mechanisms used in this dialogue constitute the interface" (Card, Moran & Newell, *The Psychology of Human-Computer Interaction*, 1983, §1.1) — and converges on the world route's essence sentence: a coupling between two radically asymmetric systems whose only medium is a history of acts both sides have confirmed. The kernel's one-line form of it: **display = settle(fold(committed prefix ++ provisional suffix)), within budget.**
   - **How to do UI.** Make a dialogue that can be interrupted, queried and corrected possible — and equip it with *only* the mechanisms that make that dialogue possible: (1) build the domain as a foldable command ledger (state = fold of the history, non-deterministic inputs entered as typed values); (2) let every in-progress turn be a session — a provisional suffix that never touches the undo stack; (3) let everything visible be a projection, settled in dependency order before present, one frame per turn; (4) let "what can be done" be a computable vocabulary (commands typed by object type); (5) no optimization by default — admitted only when a measured budget is broken, and only if proven equivalent to the reference path. These five steps are the eight laws' prose; the laws are their code.
3. **The proof instrument is held to the essence.** The library's success criterion is not adoption, coverage or features but whether it lets the claims be tested: every law pinned by the battery, every channel read back, every refusal a scenario, every mutant dead. The verification ladder ([reference/testing.md](../../reference/testing.md)) is the instrument's own calibration.
4. **The admission rule for work.** A leg is admitted when it names the essence question it settles or refutes — written as the first line of its ADR's Essence Check Q1 — and is refused otherwise, however complete it makes a platform. The four gates stay. A consumer leg is admitted only as the minimal instrument a falsifier needs (the read-back pattern: the X server's framebuffer against the raster, the a11y bus tree against the snapshot), never for coverage.
5. **The honesty clause.** "Derivation" means what the v4 audit left standing: forward derivation from a primary definition, every mechanism through the four gates, every claim carrying its refutation criteria. The word is never a label; a leg whose Q1 names no question is the v4 failure mode returning, and the refutation criteria below name it as this charter's own expiry.
6. **The front doors are corrected in this leg.** README's lead and the Quick Start's framing carry the positioning; [canonical/intent.md](../../concepts/canonical/intent.md) is rewritten as the one-page research orientation (same Librande sheet, same prerequisites, the retired line's description replaced); the [canonical README](../../concepts/canonical/README.md) and the [docs README](../../README.md) carry the claim. No code changes; the version moves to v0.26.0 because the project's self-description changed.

## Essence Check

### Q1. Which essence axis does this decision affect?

The project's own claim structure — the axis every other Essence Check presupposes. The essence question this decision settles: **"what is this project, and what is a UI such that it deserves a derivation?"** — answered by the dialogue definition of Card, Moran & Newell (the HCI founding textbook's lineage; Norman's two gulfs name the coupling's two directions in the world route's sentence) and by the owner's commission. The intent space, the state space and the semantic interface are downstream of this axis: each law's Essence Check cites it.

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions:** the door. A reader holds one sentence and two questions instead of a version wall; every future leg's reason is one named question instead of an implied product roadmap; the admission rule turns "should we do X?" into "which question does X settle?", a one-line test. **Increases:** a reader who came for a toolkit is turned away at the first screen — honestly, and by design.

### Q3. Is there a gap between the claim and the implementation?

The claim is a posture; the posture is real only while legs obey the admission rule. The gap is closed by Refutation Criterion 1 (a leg whose Q1 names no question) and by the doc gates that keep the front doors honest: `check_links`, `find_orphans`, `check_terms`, `check_doc_freshness`, `check_stale_abstraction_count` — all green after the rewrite. The residual gap this leg does not close: the FAQ, the tutorials and the how-to pages still speak the retired line's vocabulary (Known issues).

### Q4. What is the cost, and who can verify it?

No code, no API, no gates' logic — one list of tradition figureheads gains the definition's authors so this ADR is in the admission gate's scope (`Card|Moran|Newell`). The recurring cost is the discipline: every ADR's Q1 opens with its question. Anyone verifies in one minute: README's first paragraph, the intent page, any ADR's Q1.

### Q5. What are the counterexamples?

- **A research label on an engineering project** — questions named but never settled, legs landing anyway. Caught by Refutation Criterion 1.
- **Reverse-engineered derivation** — the code first, the essence written to match. The v4 audit's finding; caught by the four gates' evidence chain and by the audit's own ten demands, which stay the project's bar for the word.
- **A definition that does not survive scrutiny** — if the dialogue model of definition A is shown wrong (the anti-essentialist objection: "UI" as family resemblance), the first principle needs a replacement definition or the project reports the failure; Refutation Criterion 2.
- **The instrument becomes the product** — consumers depending on Planex as a toolkit against the non-goals; Refutation Criterion 4.

## Verification

- The thirteen doc gates green after the rewrite (`check_doc_sections --four-column --paradigm-check`, `check_doc_freshness --check/--synthetic`, `check_adr_lifecycle`, `gen_adr_index --check` after `--update`, `check_links`, `find_orphans`, `check_terms`, `check_stale_abstraction_count`, `check_limitations_freshness`, `check_adoption_quarantine`, `make check-deprecation`, `make check-essence` — the last one with this ADR in scope through the extended figurehead list).
- The read-first page leaves the retired line: its retired vocabulary (the `px_` surface, the retired abstraction names, the denotation pipeline) went from 29 of 227 lines to 0 of the rewritten page (measured before and after); the stale-abstraction gate was already green and stays green.
- The positioning sentence is grep-able at every door: `grep -c "research project" README.md docs/concepts/canonical/intent.md docs/concepts/canonical/README.md docs/README.md` — each ≥ 1.
- The battery is untouched and stays green: `make test_world` 315/315; the version triplet and `PLANEX_VERSION` read `0 / 26 / 0` and `"0.26.0"`; the glossary's "Applies to" matches it (`check_doc_freshness`).

## Consequences

### Positive

- The compass is in the repo, not in a chat: a reader, a contributor and every future leg can read the first principle and the two questions at the door.
- The loop's selection criterion changes from platform completeness to named questions — the consumer legs stop being self-justifying.
- The read-first page stops contradicting the shipping line: thirteen minor versions of drift at the front door close in one rewrite.
- The library's non-product status is explicit, so "is it production-ready?" stops being an implicit acceptance test.

### Negative

- A reader who wants a GUI toolkit is told, at the first screen, that this is not one. Adoption cost, accepted.
- The research label obliges every future ADR to name a question in Q1; instrument legs must name the falsifier they serve. Friction, by design.
- The rewrite makes the stale siblings visible: the FAQ, tutorials and how-to pages still describe the retired line (Known issues) — the door is now honest and they are not.

### Neutral but real

- No code moves; the version moves to v0.26.0 anyway (the project's self-description changed; the house bumps per landing).
- The three retired-line position papers stay in `canonical/` (Known issues) — moving them is a position shift of its own and gets its own ADR.

## Known issues

- The FAQ, the tutorials and the how-to pages still speak the retired line (Estimate, Closure, Relation). Separate legs, same drift class.
- The long-form derivation — the 2026-12 design memo (five chapters: UI 是什么 → mechanisms through four gates → UI 怎么做) — is not a canonical document in this tree; the two questions have answers scattered across the world route and the mechanism redesign. Registering the derivation itself as a canonical doc is the next essence leg and the one this charter most owes.
- The canonical set still carries the retired line's position papers (`abstraction-form.md`, `why-four-abstractions.md`, `leak-budgets.md`) as if current; their three prerequisites are inherited (the intent page keeps them), their abstraction set is not.
- README's version wall (the blockquote after the lead) stays long; it is the changelog in disguise and should become a link.

## Alternatives Considered

### A badge sentence, no structural change

Add "research project" to README's badges and leave intent.md alone. Rejected: a label without a question is the v4 failure mode — the audit's exact finding. Positioning that is not structural (a door, an admission rule, a refutation criterion) is rhetoric.

### A new canonical "charter" page beside the old intent page

Write the charter as `canonical/charter.md`, keep intent.md untouched. Rejected: two front doors, one of them wrong. intent.md is the page every reader is sent to first; leaving it describing the retired line while a correct page sits beside it is the worst of both.

### Commit the full derivation now as the canonical document

Translate the five-chapter design memo and land it as `canonical/the-derivation.md`. Deferred, not rejected: it is the right next leg, but it needs its own ADR, its own citation audit (the memo's sources must be re-opened per the honesty ledger), and a translation pass; this leg states the two answers by citation to documents already in the tree and registers the long form as the debt it most owes.

### An ADR only, no README change

Rejected: README is the door most read; a charter that does not reach the first screen has not changed the positioning.

## Refutation Criteria

1. **The label became rhetoric.** A leg lands whose Essence Check Q1 names no essence question (and, for an instrument leg, no falsifier served) and survives review. The admission rule failed.
2. **The premise failed.** Definition A's dialogue model is shown not to survive scrutiny and no replacement definition is adopted — the first principle has no first principle; this ADR is superseded by one that says so.
3. **The exploration answered negatively.** A necessary condition is shown to contradict another (a UI that can be interrupted, queried and corrected is impossible under the stated constraints). This is a research result, not a failure: the project reports it and the charter's third clause is discharged.
4. **The instrument became a product.** Consumers depend on Planex as a toolkit against [non-goals](../../concepts/canonical/non-goals.md) NG-2 / NG-5 — the instrument's calibration (verification-first, ABI-free per the non-goals) is being traded for adoption.

## Regression Clause

If this ADR is reverted, README's lead returns to "a UI library whose kernel is world", the intent page is restored from git history, the figurehead extension may stay (harmless), and the version stays at whatever the tree carries. Nothing in the derivation documents, the kernel or the battery depends on this decision; its object is the repo's self-description only.

## Paradigm Check

### P1. What problem does the system solve?

The project could not say what it is in one sentence; readers and legs drifted toward building a toolkit. The charter makes the first principle and the two questions the door.

### P2. What are the system's boundaries?

It governs the front doors (README, `canonical/intent.md`, the canonical and docs READMEs) and the ADR admission habit; it does not touch code, the gates' logic (one figurehead list extended), or the retired docs beyond the intent page.

### P3. What are the system's primary abstractions?

The two questions; the proof instrument; the admission rule. Nothing else — the charter adds no mechanism.

### P4. What is persistent, what is transient?

The charter, the questions and the admission rule are persistent. The version wall, the list of landed legs and the known issues are transient.

### P5. Who may change what?

The owner, through an ADR (the canonical README's rule: a position shift is ADR-worthy). A clarification needs no ADR; this is a position shift and has one.

### P6. How does the system perceive itself?

Through the doc gates (links, orphans, terms, freshness, stale counts) and this ADR's refutation criteria — all runnable by any reader.

### P7. Through what channel does a human perceive change?

README's first screen and the intent page — the two doors a reader meets first.

## CAVEATS

- This charter does not claim the derivation is complete or infallible; the v4 audit's ten demands remain the bar for the word, and the derivation's own Part-VII-style audit has not been redone for the world line.
- It does not claim the library is unusable — it builds, its tours run on three CI platforms — only that product fitness is not the project's success criterion.
- "Research" is not a claim of academic venue or publication; it names the deliverable: falsifiable answers.
- The owner's sentence is quoted in the original in this ADR only; the front doors carry the English rendering.
- No code changes. The version bump records a change in the project's self-description, not in the kernel.

## HISTORY

- 2027-01-02 (latest): [ADR-0135](ADR-0135-the-derivation-is-canonical.md) (v0.28.0) closed Known issue 1 — the derivation is a canonical document, its record kept verbatim in `research/`.
- 2027-01-02 (later the same day): [ADR-0133](ADR-0133-the-live-line.md) (v0.27.0) closed Known issues 2, 3 and 4 — the FAQ, the tutorial and the how-tos speak the world kernel, the retired-line position papers live in `history/`, the live-line gate keeps them there. Known issue 1 — the derivation as a canonical document — is still owed.
- 2027-01-02: Proposed and landed in one batch (v0.26.0). The leg's scars, three: the first draft of the intent page tripped the terms gate three times — every glossary term used in a canonical page must be linked in that page, and plain words count (`projection`, `affords`, and `acta` — the last inside an ADR file name); the old page's gate table still listed a retired corpus gate (`make check-completeness` is no longer in `docs.yml`), which is why the new table lists gates by name from the workflow files rather than by remembered number; and this ADR's first Verification bullet claimed a stale-count drop the gate never measured — the gate was already green, so the bullet now measures what actually moved.

## References

- Card, S. K., Moran, T. P. & Newell, A. — *The Psychology of Human-Computer Interaction*, Lawrence Erlbaum Associates, 1983, §1.1 (definition A: the dialogue and its mechanisms; the cycle times behind the constants law).
- Norman, D. A. — *The Psychology of Everyday Things*, Basic Books, 1988, Ch. 3 (the two gulfs — the coupling's two directions).
- Winograd, T. & Flores, F. — *Understanding Computers and Cognition*, Addison-Wesley, 1986, Ch. 5 (the record of confirmed acts as the medium).
- [The world route](../../concepts/canonical/2026-12-27-world-route.md) — the derivation as essence sentence → four requirements → eight laws.
- [The mechanism redesign](../../concepts/canonical/2026-12-25-mechanism-redesign.md) — the four gates every mechanism passes.
- [ADR-0097](ADR-0097-the-acta-kernel.md) — the world kernel; [ADR-0098](ADR-0098-removal-leg-legacy-line-retires.md) — the retirement of the previous line.
- [ADR-0010](../accepted/ADR-0010-v4-design-rationale-not-essence-discovery.md) — the honesty downgrade; [the v4 audit](../../concepts/history/essence-derivation-v4-clean.md) — Parts VII–VIII.
- [ADR-0011](../accepted/ADR-0011-essence-justified-abstraction-exempts-rule-of-three.md), [ADR-0014](../validated/ADR-0014-validated-stage-and-essence-justified-enforcement.md) — the admission gate this charter's rule extends.
- [non-goals.md](../../concepts/canonical/non-goals.md) — NG-2 (no general-purpose UI library) and NG-5 (no component library): the charter's non-goals, already on the books.
