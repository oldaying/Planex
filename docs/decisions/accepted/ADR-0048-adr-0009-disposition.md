<!--
Document freshness — every ADR carries this metadata block (research basis:
Software Engineering at Google Ch. 10 "Documentation", the freshness:{owner,
reviewed} pattern). CI (planned: see doc-organization.md Part IX, Principle 13)
flags ADRs whose reviewed: date is older than 12 months for re-review.
-->
<!--
freshness: { owner: "oldaying", reviewed: "2026-12-07" }
-->

# ADR-0048: The ADR-0009 disposition — the v3 categories re-derived as conversation roles, the enumerated-essence reading retired

## Status

Accepted — 2026-12-07.

Supersedes: the **essence-elevation claim** in
[ADR-0009](ADR-0009-essence-rederivation-v3.md) (the framing ADR-0010 already
downgraded). ADR-0009's D1–D3 implementation decisions stand — ADR-0009
advances to Accepted in this same landing, its framing question resolved by
this ADR. The parallel is ADR-0009's own: it superseded ADR-0008's coverage
claim while ADR-0008's `px_loop` decision stood.

Fires: [ADR-0035](ADR-0035-conversation-kernel-spike.md)'s
promotion criterion **(c)** — "the ADR-0009 disposition citing the turn/uptake
semantics as its derivation principle". This ADR is that citation. Criterion
(c) is MET; ADR-0035's own promotion remains governed by its own criteria
((a), the shipping coherence hazard, is still unfired — nothing here ships
`conv/`).

## Context

The v3 essence re-derivation
([essence-derivation-v3.md](../../concepts/history/essence-derivation-v3.md))
claimed four missing essence categories — Interpretant, Perlocution,
Breakdown, 3-place Relational — and
[ADR-0009](ADR-0009-essence-rederivation-v3.md) (Proposed, 2026-08-27)
implemented the prototype surface. ADR-0010 downgraded the framing the same
day: v4 is design rationale, not essence discovery — "the implementation
decisions stand; the framing language is stale until this ADR is Accepted or
Rejected." The [family interrogation](../../research/2026-12-06-paradigm-family-interrogation.md)
§9 then held the enumerated-categories question orthogonal to the family
combination, and ADR-0035 registered the disposition's shape as its promotion
criterion (c): the disposition must CITE the turn/uptake semantics as its
derivation principle, not adjudicate by assertion.

ADR-0042 armed it: "the instrument it reads now exists." The evidence now on
the table, all measured, all standing:

1. **The role mapping** ([`conv/include/planex/cnv.h` ↔ retired at 2ccdc65](https://github.com/oldaying/Planex/blob/2ccdc65/conv/include/planex/cnv.h),
   the mapping table; demonstrated by the `conv/` battery, 133/133): the v4
   categories as roles of ONE conversation — Interpretant → the demonstrated
   uptake (the user's meaning externalized by teach-back); Perlocution → the
   surprise debit (the uptake's measured effect on the shared ledger);
   Breakdown → the CONTESTED state (failed uptake: a protocol position, not
   an event flag); Actor → the two protocol parties (offerer / uptaker).
2. **The classification battery** (ADR-0042, the taxonomy suite's Y battery):
   the four canonical breakdown classes — v4's `px_breakdown_kind`:
   `INTERPRETANT_MISMATCH`, `SITUATION_SHIFT`, `LOOP_STALL`,
   `AFFORDANCE_LOST` — each land in exactly one (impasse × validity) cell —
   (conflict, truth), (tie, rightness), (no-change, truth), (constraint,
   truth) — pairwise distinct, so the taxonomy discriminates the corpus; no
   residual class, so the registered falsifier did not fire.
3. **The open cell** (the same battery): the sincerity cell stands OPEN —
   reachable, governed by the evidence-bound regime, populated by NO v4
   class. The enumerated vocabulary's truth-dominance is a measured blindness,
   not an argued one.
4. **The economy measurement** (ADR-0046, the chunk suite's AO battery): the
   corpus's recurring trouble re-expressed as protocol moves with measured
   economy — repairs 6 vs 4, breakdowns 6 vs 4, surprise 9 vs 7 across the
   two regimes. ADR-0035's criterion (b) fired with numbers.

## Decision

### D1. The derivation principle is cited, not asserted (criterion (c))

The turn/uptake semantics ARE this disposition's derivation principle. The
conversation kernel demonstrates every v3 category as a role of one
conversation (the mapping table, evidence item 1): nothing in the v3 set
requires abstraction status to exist — each is a position, a move, or a
party of the uptake protocol. The derivation runs THROUGH the conversation,
not beside it.

### D2. The categories question is adjudicated on the instrument's evidence

Breakdown-as-category has a derived rival, and the rival wins on structure
and coverage both: two typed axes (impasse × validity) against one
enumerated list (evidence item 2), and a reachable cell the enumeration
cannot name (evidence item 3). A category vocabulary that is derivable from
a tighter primitive AND blind to a governed cell it does not contain is not
an essence category; it is a projection — useful, shippable, and derived.

### D3. The enumerated-essence reading is retired

The v3 categories are not essence abstractions. The canonical count stands
at seven (v0.4's five + intent compilation + `px_interaction`, per
ADR-0017/ADR-0018); the v3 surfaces carry their design-rationale label
permanently. The six-abstraction premise dies with the claim:
`why-four-abstractions.md` does NOT rename — the rename deferred "until
ADR-0009 is Accepted" is REFUSED with cause (acceptance arrived, and the
premise did not survive it).

### D4. The implementation stands — ADR-0010's reframe, completed

ADR-0009's D1–D3 decisions are the shipping tree's load-bearing design
rationale: `px_actor`, `px_breakdown`, `px_declare_for`, the perlocution and
interpretant surfaces (the orthogonality suite's breakdown asserts, the
LSan-audited examples). Validated as DESIGN — never again to be cited as
essence discovery. ADR-0009 advances Proposed → Accepted in this landing:
the implementation decisions are done and standing; the framing question is
resolved here.

### D5. The deferred doc cascade fires in the adjudicated form

ADR-0009's Scope deferred five doc updates "until Accepted". Their fates,
recorded in [Consequences](#consequences): the rename REFUSED (D3);
`ui-essence-layers.md` and `why-four-abstractions.md` updated with the
adjudication; `path-C-lineage.md` gains the evidence-host note;
`limitations.md`'s L14 entry for the deferred Breakdown candidate completes
with the adjudication (implemented as design rationale; the essence claim
retired — a derived protocol position).

### D6. The registry adoptions (the two-doors rule, ADR door)

**Pask's conversation theory is promoted suggested → load-bearing**:
criterion (b) fired with measured evidence (items 2 and 4 — the corpus's
breakdown classes re-expressed as protocol moves, the economy measured),
and this ADR is the adoption. The falsifiable commitment is pinned to the
taxonomy suite's Y battery and the chunk suite's AO battery: a corpus class
that breaks the classification, or an economy measurement that reverses,
breaks the row. **The Laurel row's trigger resolves**: "the ADR-0009
disposition (if the interpretant line survives its own promotion)" — the
interpretant line SURVIVES (as the demonstrated uptake, a role), the
promotion does NOT (refused, D3); the row stays suggested with the
resolution recorded, awaiting a real enactment-mechanism hook.

## Consequences

### Positive

- The essence ledger closes honestly: a five-month-old open framing question
  (ADR-0010's "stale until Accepted or Rejected") is resolved by evidence
  that did not exist when it was asked — the arming pattern worked exactly
  as registered (register the instrument, arm the disposition, cite the
  semantics, retire the claim).
- The abstraction count stops growing by assertion: seven abstractions plus
  one conversation that derives the v3 categories as roles. The repo's
  answer to "which abstractions" is now stable, and the answer to "where do
  the v3 categories live" is a single mapping table with batteries.
- ADR-0035's criterion (c) is met by citation, not interpretation — the
  disposition's derivation principle is the turn/uptake semantics, quoted
  from the kernel's own header.
- The theory-load registry gains its lineage row for the conversation
  itself: Pask 1976 — the un-cited common ancestor of three load-bearing
  rows (Ashby, de Souza, Winograd/Flores) — now load-bearing on the
  teach-back and surprise ledger it predicted.

### Negative

- The six-abstraction reading's proponents lose the claim permanently; any
  future sixth-abstraction candidate now faces BOTH ADR-0011's admission
  bar AND this ADR's derived-rival precedent (show the category is not a
  protocol position first).
- The `conv/` evidence host carries theory weight while remaining
  quarantined (ADR-0035's status unchanged): the disposition is strong
  exactly as strong as the instrument's standing batteries.

### The deferred cascade, item by item

- `why-four-abstractions.md` — the pending-revision line resolves: no
  rename fires; the disposition note lands in the status block.
- `ui-essence-layers.md` — the "Breakdown-as-6th claim was never admitted"
  line completes: adjudicated by this ADR, rejected, re-derived as
  conversation roles.
- `path-C-lineage.md` — the host-death note lands: this disposition's
  evidence host is `conv/`, a quarantined derivation instrument; if `conv/`
  dies, the evidence base needs re-hosting before the retirement can be
  cited.
- `non-goals.md` — the status block gains the disposition line (the
  abstraction-count expansion question is closed; ADR-0009's Q5 citation of
  "NG-3 (no kitchen-sink API)" was already stale — NG-3 is the web-backend
  non-goal — and is corrected by this record, not by editing the historical
  ADR text).
- `limitations.md` — the L14 "deferred essence candidates" entry for
  Breakdown (D4) completes: implemented as design rationale (the v3 API
  ships), the essence claim retired by this ADR (a derived protocol
  position); the other three candidates (embodiment, situatedness,
  affordance-as-relation's actor half) remain deferred, untouched.

## Alternatives Considered

1. **Accept the six-abstraction claim as written** — rejected: the derived
   rival has strictly more structure (two typed axes) and strictly more
   coverage (the open sincerity cell); accepting the enumeration against
   the measured evidence would be the over-claim pattern v2 criticized in
   v1, repeated at the theory level.
2. **Reject ADR-0009 wholesale** — rejected: D1–D3 are shipping and
   load-bearing; rejecting the implementation because the framing failed
   conflates the two things ADR-0010 explicitly separated.
3. **Hold the disposition pending more evidence** — rejected: the instrument
   exists, the criterion registered the citation's shape, and the evidence
   is measured; an indefinite hold with the evidence on the table is the
   decoration pattern this repo refuses (a claim that can always be
   adjudicated but never is).
4. **Adjudicate by assertion, without the instrument** — rejected: that is
   precisely what "armed" was for; ADR-0042's arming language and
   ADR-0035's criterion (c) both demand the citation of turn/uptake
   semantics as the derivation principle, and the citation is possible
   because the kernel exists.

## CAVEATS

- This ADR does NOT ship `conv/`, promote it, or change its quarantine
  (ADR-0035's status stands). The disposition is a theory-level
  adjudication resting on the instrument's evidence.
- The taxonomy's registered falsifier stays live: a future corpus class
  fitting neither axis fires the battery and reopens the question this ADR
  closes (see Refutation Criteria).
- The disposition adjudicates the CATEGORIES question (Breakdown's classes)
  and the ROLE mapping (Interpretant / Perlocution / Actor via the mapping
  table). It does NOT adjudicate: embodiment (honestly unrepresented, the
  plant side — unchanged), the 3-place Relational surface (its `actor`
  parameter ships as design rationale alongside the rest of D1), Layer 5
  (still stubbed), or `px_breakdown_free()` (still deferred to a production
  version — ADR-0009's Known issues stand except where annotated).
- The API surfaces' shipping status is unchanged by this ADR: nothing in
  the public headers, the build, or the batteries moves.

## Refutation Criteria

This decision expires if any of the following is observed:

1. **A corpus breakdown class that fits neither axis** — fires the taxonomy
   suite's Y battery (the residual class). The enumeration's independence
   is restored; the essence claim reopens with the enumeration as the only
   vocabulary that can name the class.
2. **A v4 category the conversation cannot hold** — a demonstrated
   Interpretant/Perlocution/Breakdown behavior that provably cannot be
   expressed as a protocol role (the mapping table's falsifier: a position
   or move with no protocol reading).
3. **The evidence host dies** — `conv/` is retired without re-hosting its
   batteries; the disposition's evidence base dies with it (the
   path-C-lineage host-death discipline).

## Regression Clause

On any refutation above: the retirement lifts; ADR-0009's framing question
reopens at its ADR-0010 state (downgraded, unresolved); the Pask row demotes
to suggested under the two-doors rule run in reverse; the rename question
returns to its deferred state. ADR-0009's D1–D3 implementation decisions
SURVIVE any such revert — they were never conditioned on the essence claim
(ADR-0010's separation, upheld here).

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged — the append-only instant log remains the system of record; this
ADR moves no state anywhere (a docs-only landing: no code, no test, no
build surface).

### P2. Who owns control flow?

Unchanged — the kernel's turn cycle, the app's loop; the disposition
re-assigns no defaults, it retires a theory claim.

### P3. What is the unit of composition?

Unchanged — the word. The disposition's finding is precisely that the v3
categories are not units: they are roles over the words' conversation.

### P4. How is time modeled?

Unchanged — turns as epochs; no time model touched.

### P5. Who may change what?

Unchanged — no permission, write door, or law moves.

### P6. How does the system perceive itself?

Unchanged in mechanism — and extended in record: this ADR is the
theory-side self-perception entry (the repo perceiving its own claim ledger),
the docs-level analogue of the batteries the paradigm ledger already counts.

### P7. Through what channel does a human perceive change?

Unchanged — the layered family combination stands; this ADR touches no
channel.

## Known issues

- **Issue**: the disposition's evidence base is entirely `conv/`, a quarantined
  instrument with no shipping consumer. The retirement of the essence claim
  rests on batteries the shipping tree does not run.
- **Why accepted**: the quarantine is ADR-0035's own discipline (a derivation
  instrument, not a shipping direction), and the batteries are standing gates
  on every `conv/` change — the evidence is reproducible on any tree, and the
  Refutation Criteria name the host's death as this decision's own expiry
  condition.
- **Tracking**: the host-death note in `path-C-lineage.md` (this landing).
- **Mitigation**: if `conv/` is ever retired, re-host the taxonomy and chunk
  batteries before citing this disposition, or reopen the question.

- **Issue**: ADR-0009's remaining Known issues (the `px_breakdown` global
  list without `px_breakdown_free()`; Layer 5 stubs) survive this ADR
  unchanged — acceptance does not retire engineering debt, only the framing
  question.
- **Why accepted**: the disposition's scope is the categories question;
  the engineering deferrals have their own tracking and their own future
  ADRs if they ever fire.
- **Tracking**: ADR-0009's Known issues section (annotated where resolved).
- **Mitigation**: none needed — the deferrals are documented at the source.

## HISTORY

- 2026-12-11 — The v4/ stratum that carried ADR-0009's D1–D3
  implementation is itself retired from the tree by ADR-0057 (a
  tree-hygiene retirement; THIS disposition is untouched — the
  role mapping stays the recorded re-derivation, and the
  shipping semantics live in src/actor.c + src/breakdown.c +
  the conversation kernel, not in v4's files).


- 2026-12-07: Accepted. The ADR-0009 disposition: criterion (c) cited, the
  categories re-derived as conversation roles, the enumerated-essence
  reading retired, ADR-0009 advanced to Accepted (implementation standing,
  framing resolved), the registry adoption (Pask) and resolution (Laurel)
  landed in the same window.

## References

- [ADR-0009](ADR-0009-essence-rederivation-v3.md) — the adjudicated ADR
  (Accepted in this landing; D1–D3 stand)
- [ADR-0010](ADR-0010-v4-design-rationale-not-essence-discovery.md) — the
  framing downgrade this disposition completes
- [ADR-0011](ADR-0011-essence-justified-abstraction-exempts-rule-of-three.md) —
  the admission bar a future sixth-abstraction candidate must clear
- [ADR-0035](ADR-0035-conversation-kernel-spike.md) — the
  conversation kernel; promotion criterion (c) fired by this ADR
- [ADR-0042](../proposed/ADR-0042-breakdown-taxonomy-tw2.md) — the arming
  (the taxonomy instrument and its classification battery)
- [ADR-0046](../proposed/ADR-0046-repair-chunk-tw6.md) — the economy
  measurement (criterion (b)'s numbers)
- [`conv/include/planex/cnv.h` ↔ retired at 2ccdc65](https://github.com/oldaying/Planex/blob/2ccdc65/conv/include/planex/cnv.h) — the
  mapping table (the v4 categories as conversation roles)
- [`conv/tests/test_cnv_taxonomy.c` ↔ retired at 2ccdc65](https://github.com/oldaying/Planex/blob/2ccdc65/conv/tests/test_cnv_taxonomy.c) —
  the classification battery (Y) and the open sincerity cell
- [essence-derivation-v3.md](../../concepts/history/essence-derivation-v3.md) —
  the theory-level record of the retired claim
- [why-four-abstractions.md](../../concepts/canonical/why-four-abstractions.md) —
  the canonical manifesto (the rename refused with cause, recorded there)
