# Planex Documentation

> **Applies to**: v0.28.3. Planex is a **research project** — UI essence derivation
> as its first principle, the GUI library as its proof instrument
> ([ADR-0131](decisions/proposed/ADR-0131-the-research-charter.md)). The doc
> tree is the project's record: what it claims, what it has, what it decided,
> what it used to claim. The tree's own design rationale is
> [`doc-organization.md`](doc-organization.md).

## Reader intent map (Diátaxis-aligned)

| You want to… | Start here |
|---------------|------------|
| **Know what this project IS** (positioning, the first principle, the two questions) | [`concepts/canonical/intent.md`](concepts/canonical/intent.md) — the one-page orientation; the claim is decided in [ADR-0131](decisions/proposed/ADR-0131-the-research-charter.md) |
| **Learn** to drive the instrument from zero (oriented, walks you through) | [`tutorials/`](tutorials/) — start with [`getting-started.md`](tutorials/getting-started.md) |
| **Do** a specific task (a button, undo/redo) — recipe-style, assumes you know the basics | [`how-to/`](how-to/) — [`create-a-button.md`](how-to/create-a-button.md), [`undo-and-redo.md`](how-to/undo-and-redo.md) |
| **Look up** an API, a glossary term, or a deprecated symbol | [`reference/`](reference/) — [`api.md`](reference/api.md), [`glossary.md`](reference/glossary.md), [`deprecation-registry.md`](reference/deprecation-registry.md) |
| **Run or extend** the test batteries and gates | [`reference/testing.md`](reference/testing.md) — the verification layout charter |
| **Read the first principle in full** (the derivation and its evidence) | [`concepts/canonical/2026-12-28-the-derivation.md`](concepts/canonical/2026-12-28-the-derivation.md) — and the record it renders, [`research/2026-12-28-ui-essence-derivation-memo.md`](research/2026-12-28-ui-essence-derivation-memo.md) |
| **Understand** why Planex is shaped the way it is | [`concepts/canonical/`](concepts/canonical/) — [the intent page](concepts/canonical/intent.md), [the world route](concepts/canonical/2026-12-27-world-route.md) (the kernel's derivation note), [the mechanism redesign](concepts/canonical/2026-12-25-mechanism-redesign.md) (the four gates), [`non-goals.md`](concepts/canonical/non-goals.md) |
| **See what is not yet earned** | [`concepts/state/limitations.md`](concepts/state/limitations.md) — the live ledger of gaps |
| **Read the reasoning behind a decision** | [`decisions/`](decisions/) — every ADR opens its Essence Check with the essence question it settles |
| **Read the investigations** that preceded decisions | [`research/`](research/) — dated, frozen research notes |

## Doc tree at a glance

```
docs/
├── concepts/              # Theory & position papers — split by reader intent
│   ├── canonical/         #   What Planex claims is true (normative; current)
│   ├── state/             #   What Planex currently has (descriptive; stamped `Applies to`)
│   ├── speculation/       #   What Planex might do (proposals, each naming its question)
│   ├── history/           #   What Planex used to claim (superseded; frozen)
│   └── background/        #   Literature surveys (descriptive of external literature)
├── decisions/             # ADRs — lifecycle is the directory
│   ├── accepted/          #   Active decisions (govern the codebase today)
│   ├── validated/         #   Enforcement proven on a synthetic violation; not yet accepted
│   ├── proposed/          #   Draft ADRs (not yet ruled on)
│   ├── deprecated/        #   Decisions no longer active, no successor
│   └── superseded/        #   Replaced by a named later ADR
├── how-to/                # Recipe-style task guides (the world kernel)
├── reference/             # Lookup: API, glossary, deprecation registry, testing
├── research/              # Dated research notes — the lab notebook (frozen)
├── tutorials/             # Learning-oriented walk-throughs
├── staging/               # Holding pen for docs that don't have a home yet
├── changelog.md           # Per-version deltas
├── doc-organization.md    # This tree's own design rationale
└── faq.md                 # Quick answers to common questions
```

## The three rules the gates enforce

1. **Live docs describe the shipping line.** A retired identifier (`px_*`,
   `PX_*`) in a live document fails `scripts/check_live_line.sh` unless the line
   carries an auditable `<!-- retired-allow: reason -->` marker; the retired
   line's documents live in [`concepts/history/`](concepts/history/README.md).
   Every `world_*(` call a live doc names must be declared in
   [`world.h`](../include/planex/world.h).
2. **"Applies to" means what it says.** A stamped living document
   (`canonical/`, `state/`, the API and testing references, the how-tos and
   tutorials) must carry the release the tree is on; the glossary's stamp is
   checked against `PLANEX_VERSION` by `check_doc_freshness.sh`. A document
   that describes another release is history and lives there.
   `scripts/bump_version.sh` (`make bump LEVEL=patch|minor|major`) moves the release triplet and every stamp together.
3. **A canonical page links its terms.** Every glossary term used under
   `concepts/canonical/` is linked to its anchor (`check_terms.sh`).

## Decision recording

ADRs use Nygard format with mandatory `## CAVEATS` and `## HISTORY` sections
(Principle 2 of [`doc-organization.md`](doc-organization.md)), the five
essence questions ([`TEMPLATE.md`](decisions/TEMPLATE.md)), a Refutation
Criteria and a Regression Clause (ADR-0024), and the seven-question Paradigm
Check (ADR-0036). The ADR index in [`decisions/README.md`](decisions/README.md)
is **auto-generated** by [`scripts/gen_adr_index.sh`](../scripts/gen_adr_index.sh).

### ADR author kit

| File | Role |
|------|------|
| [`decisions/TEMPLATE.md`](decisions/TEMPLATE.md) | Skeleton — what sections to write; Q1 opens with the essence question (ADR-0131) |
| [`decisions/TEMPLATE-GUIDE.md`](decisions/TEMPLATE-GUIDE.md) | Companion — how to fill each section well; failure-mode checklist |
| [`decisions/REVIEW-RUBRIC.md`](decisions/REVIEW-RUBRIC.md) | Reviewer rubric — what graders look for |

### CI tooling — the gate contract

Each gate is one command under `scripts/` or one `make` target; each fails the
build on drift. The list is the current set (`docs.yml`, plus `check_build_sync`
and `check-essence` in `ci.yml`); the one-page orientation carries the
contract in prose ([`concepts/canonical/intent.md`](concepts/canonical/intent.md)).

| Command | What it enforces | Failure mode caught |
|---------|------------------|---------------------|
| [`scripts/check_doc_sections.sh`](../scripts/check_doc_sections.sh) | Every ADR has all mandatory sections; ADR-0024+ carry Refutation Criteria + Regression Clause; ADR-0036+ the Paradigm Check | An ADR landing without its refutation criteria |
| [`scripts/check_doc_freshness.sh`](../scripts/check_doc_freshness.sh) | The markdown side of the claim/reality pairs: the glossary's "Applies to" vs `PLANEX_VERSION`, law- and function-count claims vs the battery and the header, cited ADRs exist, claimed uppercase identifiers exist | Four authoritative docs drifting while every other gate stayed green (2026-12) |
| [`scripts/gen_adr_index.sh`](../scripts/gen_adr_index.sh) | `docs/decisions/README.md` matches the generated index | A hand-maintained index drifting from the ADR set |
| [`scripts/check_adr_lifecycle.sh`](../scripts/check_adr_lifecycle.sh) | Each ADR lives in the lifecycle directory its Status declares | A `git mv` without the Status update |
| [`scripts/check_links.sh`](../scripts/check_links.sh) | Every internal markdown link resolves | Wrong path depth after a doc moved |
| [`scripts/find_orphans.sh`](../scripts/find_orphans.sh) | Every doc is linked from at least one other doc (entry-point READMEs aside) | A doc that lands and is never graduated |
| [`scripts/check_terms.sh`](../scripts/check_terms.sh) | Every glossary term used in `canonical/` is linked to its anchor | A canonical page using a term without its definition |
| [`scripts/check_stale_abstraction_count.sh`](../scripts/check_stale_abstraction_count.sh) | No stale abstraction-count references in current docs | A doc still counting a retired abstraction set |
| [`scripts/check_limitations_freshness.sh`](../scripts/check_limitations_freshness.sh) | No capability claim in `limitations.md` / `canonical/` that the tree contradicts | A listed gap that is actually closed |
| [`scripts/check_live_line.sh`](../scripts/check_live_line.sh) | Rule 1 and Rule 2 above: no retired identifier without an auditable marker, every `world_*(` call declared, every living stamp at the release | The 2027-01-02 finding: a read-first page describing a line retired thirteen versions earlier, under fifteen green gates |
| [`scripts/check_adoption_quarantine.sh`](../scripts/check_adoption_quarantine.sh) | No reference to a quarantined stratum on the shipping surface; the Stage-0 precondition reported honestly every run | Smuggling a quarantined surface onto the shipping tree |
| [`make check-compression`](../scripts/compression_metric.sh) | No example's AEL in the catastrophic band; the aggregate LLE above the floor | An API that makes its own examples long-winded |
| [`make check-examples`](../Makefile) | Every `examples/*.expected` golden matches its example's output | A silent behavior change in a tour |
| [`make check-deprecation`](../Makefile) | The deprecation registry's three invariants | A retired symbol with no registry record |
| [`make check-essence`](../Makefile) | Every ADR with an Essence Check cites a tradition, offers a real alternative, names a negative consequence | An abstraction admitted by duplication alone |
| [`make check-build-sync`](../scripts/check_build_sync.sh) | Every example and source in both build systems; no phantom demos; no dead `run-*` targets | Two build systems disagreeing with the tree |

Run them all locally before pushing doc edits — the doc set is
`scripts/check_*.sh --check`, `scripts/gen_adr_index.sh --check`, and the
`make check-*` targets above. After a reorganization wave, fix link depths
with a re-basing pass, then let `check_links.sh` decide; a link that resolves
only by luck is caught the next time a neighbor moves.

### Breaking-change migration

The live changelog is cut per version; each section names the day its version landed (dates from git for v0.20.0 onward, from the landing ADR's Status before that).

| File | Role |
|------|------|
| [`changelog.md`](changelog.md) | Per-version delta log (every change, breaking or not) |
| [`reference/deprecation-registry.md`](reference/deprecation-registry.md) | Per-symbol retirements (deprecated / removed / diagnostic-seam) |
| [`concepts/history/UPGRADING-legacy-line.md`](concepts/history/UPGRADING-legacy-line.md) | The retired line's breaking-migration guide (v0.4 → v4 era), kept as a record; the world line has recorded no breaking migration within the line — the line's start (v0.11.0, ADR-0098) is the break, and the deprecation registry carries the retired symbols |

## Lifecycle as directory

An ADR's lifecycle state is its filesystem location, not a YAML field:
`proposed/` → `validated/` (the enforcement mechanism is implemented and proven
to fire on a synthetic violation) → `accepted/` (active, governing).
`git mv docs/decisions/proposed/ADR-NNNN-*.md docs/decisions/accepted/` and
update the Status field in the same commit — the lifecycle gate checks the
two agree. ADR numbering is permanent; only the directory changes.

## Where to start

- **New to Planex**: [`concepts/canonical/intent.md`](concepts/canonical/intent.md), then [`tutorials/getting-started.md`](tutorials/getting-started.md)
- **Evaluating the claims**: [`concepts/canonical/non-goals.md`](concepts/canonical/non-goals.md), then [`concepts/state/limitations.md`](concepts/state/limitations.md)
- **Contributing**: [`../CONTRIBUTING.md`](../CONTRIBUTING.md), then [`decisions/TEMPLATE.md`](decisions/TEMPLATE.md)
- **Investigating an old symbol**: search [`reference/deprecation-registry.md`](reference/deprecation-registry.md); the retired line's documents are in [`concepts/history/`](concepts/history/README.md)
