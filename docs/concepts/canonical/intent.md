# Planex Intent — the one-page orientation sheet

> **Status:** Canonical orientation page. Date: 2027-01-02. The claim it
> states is decided in [ADR-0131, the research charter](../../decisions/proposed/ADR-0131-the-research-charter.md).
>
> **Rewritten at that date.** The 2026-08-28 sheet described the
> [band](../../reference/glossary.md#band)-kernel line that
> [ADR-0098](../../decisions/proposed/ADR-0098-removal-leg-legacy-line-retires.md)
> retired to the archive tag; its derivation is kept in
> [`history/essence-derivation-v4-clean.md`](../history/essence-derivation-v4-clean.md),
> its sheet in git history. This page is the same sheet, drawn for the
> project as it is.
>
> **Source format**: Stone Librande's "one-page design" (GDC 2010; the
> GDD tradition): vision statement in one sentence, the pillars, the
> non-goals, the conditional contract, the gate contract, the reading
> order — the page that gets hung on the wall. If a reader cannot
> reconstruct what Planex is from this page alone, the page has failed.
>
> **What this page is NOT**: not the derivation (that is [the world
> route](2026-12-27-world-route.md) and [the mechanism redesign](2026-12-25-mechanism-redesign.md)),
> not the scope statement (that is [`non-goals.md`](non-goals.md)), not
> the audit of what is built (that is [`state/limitations.md`](../state/limitations.md)).

---

## Vision statement (one sentence)

**Planex is a research project that takes UI essence derivation as its first principle: it asks what a UI is and how to do UI, and explores — through a GUI library held to that essence and built as its proof instrument — whether such a library is possible.**

That sentence is the contract. The deliverables are answers and
falsifiable claims about UI; the library exists to make the claims
testable, not to be shipped. A contribution that cannot be made
consistent with this sentence is a contribution to a different project
wearing Planex's name.

---

## The first principle: two questions

The full argument — the primary definitions, the human constants, the five
necessary conditions, the three mechanisms and four laws each through the
four gates, the refused candidates and the evidence ledger — is
[`2026-12-28-the-derivation.md`](2026-12-28-the-derivation.md) ([ADR-0135](../../decisions/proposed/ADR-0135-the-derivation-is-canonical.md));
this page carries its two answers in one screen.

### What a UI is

The answer starts from the HCI founding textbook's own definition —
not from an analyst's synthesis:

> "The key notion, perhaps, is that the user and the computer engage in
> a communicative dialogue whose purpose is the accomplishment of some
> task. … It can be termed a dialogue because both the computer and the
> user have access to the stream of symbols flowing back and forth …
> each can interrupt, query, and correct the communication … All the
> mechanisms used in this dialogue constitute the interface."
> — Card, Moran & Newell, *The Psychology of Human-Computer
> Interaction*, 1983, §1.1

Four elements: a stream of symbols both sides can access, a purpose,
three abilities (interrupt, query, correct), and "the interface = all
the mechanisms of that dialogue". The [world route](2026-12-27-world-route.md)
turns that into the essence sentence the kernel is built from: **a
coupling between two radically asymmetric processors — a ~10 bits/s
intentional system and a GHz computational one — whose only medium is
a history of acts both sides have confirmed** (Norman's two gulfs are
the coupling's two directions). The whole kernel is one formula:

> **display = settle( fold( committed prefix ++ provisional suffix ) ), within budget**

Every mechanism in the kernel is a component of that formula, and
nothing in the kernel is not.

### How to do UI

**Make a dialogue that can be interrupted, queried and corrected
possible — and equip it with only the mechanisms that make that
dialogue possible.** Five steps, which are the eight laws in prose:

1. **Build the domain as a foldable command ledger** — state = fold of
   the history; whatever changes state, including time readings and
   external returns, is a typed value in the ledger.
2. **Let every in-progress turn be a session** — a human gesture and a
   machine's long task alike: the intermediate results are a provisional
   suffix that never touches the undo stack; commit appends, abort
   discards.
3. **Let everything visible be a [projection](../../reference/glossary.md#projection)** — a function of the
   state, evaluated in dependency order at most once per turn, settled
   before present; one frame per turn.
4. **Let "what can be done" be a computable vocabulary** — commands
   are typed values; what an object [affords](../../reference/glossary.md#affords) is computed from its
   type and can be shown.
5. **No optimization by default** — admitted only when a measured
   budget is broken, and only if proven equivalent to the reference
   path.

The laws behind the steps are [L1–L8 in the world route](2026-12-27-world-route.md);
their faces are one header, [world.h](../../../include/planex/world.h).

---

## Three design pillars

| # | Pillar | One-line elaboration | Falsifiable test |
|---|---|---|---|
| 1 | **Derivation before mechanism** | Every mechanism passes four gates — default refusal, essence necessity, the exclusivity argument, evidence-chain discipline. "Adding a mechanism" produces no value by itself. | Every ADR's Essence Check names the question it settles; every law carries its alternatives table; a mechanism whose absence breaks nothing is refused. |
| 2 | **The library as the proof instrument** | Every claim has an executable falsifier: the law battery, the mutants, the fault scenarios, the campaign, the read-back oracles on real platform infrastructure. | A claim with no falsifier is a non-claim and is registered in [`state/limitations.md`](../state/limitations.md) until it has one. The census is [`reference/testing.md`](../../reference/testing.md). |
| 3 | **Legs are chosen by question** | A leg is admitted when it names the essence question it settles or refutes — the first line of its ADR's Q1 — and refused otherwise, however complete it makes a platform. Consumer legs are the minimal instrument a falsifier needs, never coverage. | ADR-0131's Refutation Criterion 1: a leg whose Q1 names no question survives review. |

A leg that breaks a pillar is not a Planex leg. The posture is
conditional — see the contract below.

---

## The non-goals

The full list is [`non-goals.md`](non-goals.md). Two matter here: Planex
does not aim to **replace React / SwiftUI / Flutter as a general-purpose
UI library** (NG-2) and does not ship a **component library or widget
set** (NG-5). The charter adds the research form of the same boundary:
**product fitness is not a success criterion.** The instrument is kept
usable enough to be tested on three CI platforms and no further.

---

## The three prerequisites (the conditional contract)

The charter's exploration — *a GUI library that holds to the UI
essence is possible* — is conditional on three prerequisites. If any
one breaks, the fallback is named in advance; the project does not get
to bluff its way out of a broken prerequisite.

| Prerequisite | Current standing | Failure fallback |
|---|---|---|
| 1. **Ontological stability** — the definition of UI survives scrutiny | Partial, and acknowledged as partial: definition A is the founding textbook's, not an analyst's; [ADR-0010](../../decisions/accepted/ADR-0010-v4-design-rationale-not-essence-discovery.md)'s honesty downgrade stands; the previous line's derivation audit ([Parts VII–VIII](../history/essence-derivation-v4-clean.md)) set the bar the word "derivation" must still meet. | Pattern language — the laws become documented patterns with no claim to exclusivity |
| 2. **Orthogonal separability** — the kernel and its consumers stay separable | The kernel is one header, zero dependencies, [one mutation gate](../../reference/glossary.md#fold); the consumer legs touch no kernel source and move no census (the kernel/consumer split rule, [`state/architecture.md`](../state/architecture.md)); the compression metric watches the API's compression ([`state/compression-metric.md`](../state/compression-metric.md)). | DSL — the laws become a language's semantics instead of a library's |
| 3. **Falsifiability** — mechanisms that detect a wrong mechanism | Satisfied: the verification ladder — the 315-law battery, 58 mutants, the fault battery under sanitizers, the campaign's 16 invariants, coverage floors, the goldens, build-sync and the doc gates ([`reference/testing.md`](../../reference/testing.md)) — plus the four admission gates on every new mechanism. | Component library |

---

## The gate contract

The doc gates run in `docs.yml`; the build gate runs in `ci.yml`
(because a `docs.yml` paths filter would not reliably trigger on build
files). Numbers are stable references — a gate that arrives late keeps
its number so ADRs citing "Gate 13" never go stale.

| Gate | What it falsifies |
|---|---|
| `check_doc_sections.sh` | An ADR missing a mandatory section (or the four-column discipline, or the [paradigm](../../reference/glossary.md#paradigm) check's seven questions) |
| `check_doc_freshness.sh` | The markdown side of a claim: the glossary's "Applies to" version vs `PLANEX_VERSION`; a cited ADR that does not exist on disk; a claimed uppercase identifier that does not exist on the machine surface |
| `check_adr_lifecycle.sh` | An ADR's lifecycle directory that disagrees with its Status field |
| `gen_adr_index.sh` | A hand-edited ADR index (the index is generated; drift fails) |
| `check_links.sh` | A dead internal link |
| `find_orphans.sh` | An unreferenced doc (orphan drift) |
| `check_terms.sh` | A glossary term used in `canonical/` but never linked to its definition |
| `check_stale_abstraction_count.sh` | A stale abstraction-count reference in current docs |
| `check_limitations_freshness.sh` | A capability claim in `limitations.md` / `canonical/` that the tree contradicts |
| `make check-compression` | An example whose AEL is in the catastrophic band (the consumer-leg class is exempt from that band only — and still measured) |
| `make check-examples` | An `examples/*.expected` golden that the example's output contradicts |
| `make check-deprecation` | The deprecation registry's three invariants |
| `make check-essence` | An ADR with an Essence Check that cites no tradition, offers no real alternative, or names no negative consequence |
| `check_build_sync.sh` (ci.yml) | An example or source present in one build system and absent from the other; a phantom demo; a dead `run-*` target |
| `check_adoption_quarantine.sh` | A reference to a quarantined stratum on the shipping surface (and the Stage-0 precondition, reported honestly every run) |

The code jobs build and run the battery on three compilers, the fault
battery under sanitizers, the mutation baseline, the coverage ratchet
and the platform tours' goldens — the layout is
[`reference/testing.md`](../../reference/testing.md). The gate set is
the instrument's calibration; a green gate set is not a claim about
UI, it is permission to make one.

---

## How to read Planex (in order)

1. **This page.** (Orientation, ~1,200 words.)
2. [`2026-12-28-the-derivation.md`](2026-12-28-the-derivation.md) — the
   first principle stated in full: definition → necessary conditions →
   mechanisms and laws through the four gates → *how to do UI*.
3. [`2026-12-27-world-route.md`](2026-12-27-world-route.md) — the
   kernel's derivation note: essence sentence → four requirements → eight laws, each
   with its alternatives table.
4. [`2026-12-25-mechanism-redesign.md`](2026-12-25-mechanism-redesign.md)
   — the four gates every mechanism passes, and the mechanisms they
   admit.
5. [`non-goals.md`](non-goals.md) — the scope boundary, with reasons.
6. [`../state/architecture.md`](../state/architecture.md) and
   [`../state/limitations.md`](../state/limitations.md) — what is
   built, and what is not yet claimed.
7. [`../../decisions/`](../../decisions) — start at
   [ADR-0097](../../decisions/proposed/ADR-0097-the-acta-kernel.md)
   (the kernel — [acta](../../reference/glossary.md#acta) is its name
   through v0.19.0), then [ADR-0131](../../decisions/proposed/ADR-0131-the-research-charter.md)
   (the charter), then numeric order. Every ADR's Essence Check is
   where its question is written down.
8. [`../../reference/testing.md`](../../reference/testing.md) and
   [`../../reference/api.md`](../../reference/api.md) — the
   instrument's calibration and its face.

A reader who finishes this sequence can constructively dissent with
any Planex decision — which is the whole point of the posture. The
position papers of the retired line ([`abstraction-form.md`](../history/abstraction-form.md),
[`why-four-abstractions.md`](../history/why-four-abstractions.md),
[`leak-budgets.md`](../history/leak-budgets.md)) are kept, superseded, in
[`history/`](../history/README.md) for the prerequisites and the method this
line inherits; their abstraction set is history, and since v0.27.0
(`check_live_line.sh`) a live document cannot quietly describe it again.

---

## See also

- [`non-goals.md`](non-goals.md) — what Planex is NOT, with reasons.
- [`../../reference/glossary.md`](../../reference/glossary.md) — defined terms.
- [`../state/limitations.md`](../state/limitations.md) — the claims not yet earned.
- [`../../doc-organization.md`](../../doc-organization.md) — the doc tree's own design.
