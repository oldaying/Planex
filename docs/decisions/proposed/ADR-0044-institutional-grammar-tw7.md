<!--
Document freshness — every ADR carries this metadata block (research basis:
Software Engineering at Google Ch. 10 "Documentation", the freshness:{owner,
reviewed} pattern). CI (planned: see doc-organization.md Part IX, Principle 13)
flags ADRs whose reviewed: date is older than 12 months for re-review.
-->
<!--
freshness: { owner: "oldaying", reviewed: "2026-12-07" }
-->

# ADR-0044: The institutional grammar — the uptake protocol's law as ADICO statements and counts-as declarations (the T-W7 landing in conv/)

> Filed under `decisions/proposed/` per the lifecycle. Essence Check
> and Paradigm Check included: this decision registers an
> instrument extension inside `conv/` (ADR-0035's quarantine
> discipline unchanged — not wired into the root build or CI), and
> it is the FOURTH ADR under the enforced paradigm-check regime
> (ADR-0036's promotion wiring). The registration behind it is the
> [2026-12-06 web excavation](../../research/2026-12-06-paradigm-web-excavation.md) §7's
> **T-W7** (ADICO/Searle; arms the articulation), armed as the
> fourth protocol-layer item of the layer mapping ADR-0040's
> Decision 5 registered (the family interrogation's §8 continuation
> table).

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-07

## When to use this decision

This decision applies to `conv/`'s ADICO layer (the grammar's five
components and the parser, the page — 17 regulative statements and 5
constitutive declarations — and the renderer), its falsifier battery
(`conv/tests/test_cnv_adico.c`, the ADICO suite), and the articulation
reading of the uptake protocol's law (which rules are norms, which are
sanctioned rules, which state changes are declarations, not moves).
Anyone evaluating the T-W series, the claim that the uptake protocol is
an institution, Ostrom's strictness ladder as the malleability-vs-gates
resolution, or the Searle/Guala boundary (does AGREE need status-function
machinery, or just rules?) applies this ADR.

## When NOT to use this decision

This decision does NOT govern the shipping API or anything outside
`conv/` (the quarantine stands), does NOT change the kernel core or the
session layer (both unchanged — this landing re-expresses the SAME law
one level up, so the six pre-0044 suites re-fire byte-identical), does
NOT claim the ADICO theory is implemented generally (the typed thing is
THIS protocol's law — a general institution-editing engine is not built
and is not wanted at instrument scale), does NOT decide the
malleability-vs-gates contradiction by itself (the ladder READING is
registered here; the contradiction itself stays held open, per the
excavation's own discipline), and does NOT govern T-W4–T-W6 (each is its
own registered next step; this ADR lands T-W7 only).

## Status

Proposed

## Context

- **The registered defect.** The web excavation's W5 find (Crawford
  & Ostrom, "A Grammar of Institutions," APSR 89(3), 1995 [the
  ADICO syntax verified via open secondary sources, per the
  excavation's honesty ledger; the primary text is paywalled]):
  institutions share a core (A-I-C: Attributes, aIm, Conditions) and
  differ by what they add — shared strategies carry neither a Deontic
  nor an Or-else; norms add the Deontic (may / must / must not); rules
  add both, the Or-else being the sanction. The landing: "the uptake
  protocol is an institution, and its rules are machine-checkable
  institutional statements — the OFFER's modality is the Deontic, the
  repair is the Or-else." And Searle, *Making the Social World* (OUP,
  2010 [the X-counts-as-Y-in-C formula and the Declaration passage
  verified via SEP's page-cited quotes]): constitutive rules "have the
  form 'X counts as Y in circumstances, C'" — "The Declaration makes
  something the case by counting it as that." The registered
  falsifiable next step **T-W7**: "One page of the uptake protocol's
  rules parsed as institutional statements (Deontic + Or-else on
  OFFERs). Falsifier: a protocol rule the grammar cannot parse." And
  the registered DECISION TO MAKE, not assume (the excavation's §6.7,
  Searle's constitutive counts-as vs Guala's regulative-rules
  critique): does AGREE need status-function machinery, or just
  rules?
- **The constraint.** The zero-dependency discipline, the ADR-0035
  quarantine, and the vacuity trap's local form: a page of statements
  nobody checks against the kernel is decoration — every or-else must
  be the kernel's OWN observable behavior, verified by a runnable
  violation script, or the articulation is a metaphor wearing a
  grammar's clothes. And the scope trap: the ABI preconditions (a
  valid topic ref, a well-formed party) must be kept OUT of the page
  (they are T-W3's BAD_TOPIC layer — type errors, not institutions),
  or the page dilutes into an argument validator.
- **The lineages.** The external instruments are the institutional
  line (Crawford & Ostrom's ADICO and its typology-as-ladder; Searle's
  Declaration; Guala's regulative critique as the boundary, all per
  the excavation's W5 and its honesty ledger). The internal lineages:
  ADR-0035's uptake protocol and its no-setter discipline (uptake as
  DERIVED state — the property that turns out to be the counts-as
  form), ADR-0041's slot machine and role-asymmetric grounds (the
  deferral as an or-else; the positions — offerer, non-offerer,
  non-slot party — as institutional attributes), ADR-0042's typed
  offers and derived impasse (the claim-type conditions; the
  impasse as a conferred status, never a set one), ADR-0043's session
  alphabet and its five-move script surface (the ADICO layer's event
  vocabulary — shared, not duplicated), and the render-discipline
  precedents (the label-defense constant table: one readable table
  compiled once — the page follows the same shape).
- **The forces.** The page could be prose (readable, unchecked —
  another essay); or a table with no parser (checked for structure,
  but the typology — strategies/norms/rules — would be a caption, not
  a machine verdict); or a parser that invents sanctions (checked but
  fictional — sanctions must be the kernel's own reject surface, or
  the or-else column is decoration). The constitutive half could be
  skipped (Guala's critique deferred rather than decided); or made
  total (every field a counts-as — ceremony). The registered decision
  (Searle vs Guala) must be MADE here, not defaulted.

## Decision

1. `conv/` (v0.6.0-conv) gains **the ADICO layer** —
   `cnv_adico.h` / `cnv_adico.c`: the grammar's five components as
   fixed vocabularies (attributes = institutional POSITIONS, not
   parties: any / the offerer / the non-offerer / the non-slot
   party — ADR-0041's rotation makes them positions; deontics: may /
   must / must not, plus the NONE that marks a bare strategy; aims:
   the five protocol moves in two content-bearing repair forms plus
   the content-blind repair and the decoupling's write-value; or-elses
   = the kernel's OWN seven sanctions, from REFUSED to
   UNREPRESENTABLE), the parser (`cnv_adico_parse`), the page (17
   regulative statements + 5 constitutive declarations, static
   data), and the renderer (each statement one line in the
   institutional voice, within the 79-column discipline). The kernel
   core (v0.4.0) and the session layer (v0.5.0) are UNCHANGED.
2. **The parser operationalizes the typology**: a statement with
   neither a deontic nor an or-else parses as a STRATEGY (the
   ladder's bottom rung); with a deontic alone, a NORM (the
   permissions — compliance is free, nothing to sanction); with
   both, a RULE (the sanctioned obligations and prohibitions). Two
   structural rejections, both the grammar's own: a sanction
   attached to no deontic (nobody's obligation — a category error)
   and a sanctioned PERMISSION (a MAY cannot be violated, so an
   or-else on one is ungrammatical). Ostrom's strictness ladder —
   strategies → norms → rules, the reading the excavation handed
   the malleability-vs-gates contradiction — is now a return value.
3. **The page is the kernel's law, and every or-else is the kernel's
   own behavior** (nothing invented): 7 NORMS (the permissions:
   open a cycle, the contested reset, the right to demonstrate, the
   offerer's intent-grounded re-offer under truth, the other's
   evidence-grounded re-offer, the early retraction, the unrepaired
   exit) and 10 RULES (one offer at a time → REFUSED; nothing to
   take up → REFUSED; the teach-back MUST → the offer is CONTESTED,
   surprise debited; the first slot → DEFERRED, the slot passes;
   sincerity's show-not-say → TYPE-REJECT; the other's evidence
   constraint → GROUNDS-REJECT; rightness resolves by withdrawal
   alone → TYPE-REJECT; nothing to retract → REFUSED; repair needs
   a contested state → REFUSED; and the decoupling — no protocol
   move may write a value → UNREPRESENTABLE, the ladder's TOP rung:
   no path exists, the violation cannot even be attempted). The
   battery verifies every sanctioned rule against the kernel with a
   runnable violation script (AI + AJ).
4. **The Searle/Guala decision, made** (the excavation's §6.7, no
   longer defaulted): the constitutive half is needed EXACTLY where
   the kernel DERIVES state, and it is exactly FIVE declarations,
   one per protocol move — an utterance counts as an open claim
   (the utterer its offerer); a matching uptake counts as committed
   common ground; an accepted repair counts as the repairer's own
   claim (the rotation); a retraction counts as the offer's end; a
   mismatching uptake counts as the contested position (impasse
   derived). Guala's regulative sufficiency holds for the ENTIRE
   permission layer (no move permission needs counts-as machinery);
   Searle's Declaration is required exactly for the derived states
   (the no-setter discipline IS the counts-as form stated as an
   institution: a rule can forbid and oblige, but no rule can MAKE
   an uptake count as committed ground without a setter to set it —
   and the kernel has none). The AK battery pins the boundary's
   operational face: a 26-step storm in which EVERY ground-state
   change maps to exactly one declaration's trigger event — no
   residual transition (the transition cover), and every no-change
   is a priced reject.
5. **The scope decision, named**: the ABI preconditions (a valid
   topic ref, a well-formed party) are TYPE errors, not
   institutional statements — the grammar deliberately parses
   nothing there (T-W3's BAD_TOPIC layer already owns them). An
   institution governs positions and moves, not pointer validity.
6. **The ADICO suite is the falsifier battery**
   (`conv/tests/test_cnv_adico.c`, AG–AL, 20 tests): AG the grammar
   itself (the typology verdicts, the vocabulary bounds, the
   renderer's determinism); AH the page (every statement parses —
   none ill-formed, none a bare strategy: the registered falsifier
   NOT fired, and it stays live; the census: 7 norms + 10 rules,
   the or-else vocabulary fully partitioned, REFUSED×4, DEFERRED×1,
   GROUNDS×1, TYPE×2, CONTEST×1, UNREPRESENTABLE×1; the ONE PAGE
   claim: 22 rendered statements, each within the 79-column line
   discipline, the total within 66 lines); AI the refusal sanctions
   runnable; AJ the content sanctions runnable (including the full
   precedence chain: the slot machine before the claim-type
   matching, and claim-type before grounds — proven by an other-
   party repair attempt on LEGAL grounds still rejected on type);
   AK the constitutive declarations runnable plus the transition
   cover; AL the substrate storm and the page's stability.
7. **Quarantine unchanged**, and the six pre-0044 suites re-fire
   byte-identical (nothing below the ADICO layer moved).

## Essence Check

### Q1. Which essence axis does this decision affect?

None at the shipping level and none at the kernel-core or
session-layer level — this landing changes no behavior anywhere; it
adds an articulation layer. At the instrument level only: what the
uptake protocol's law can be READ as (an institution with a grammar),
and what "the same law, one level up" means (the page's or-elses are
exactly the kernel's reject surface — the articulation adds zero new
law, which is itself the claim).

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions (cognitive bandwidth reduced):** the protocol's
complete law — previously four ADRs plus a source file — is now ONE
PAGE of readable statements (22 lines, each a sentence in the
institutional voice), with the census (7 permissions, 10 sanctioned
rules, 5 declarations) readable from the page itself; the
strictness-ladder reading (strategies → norms → rules) becomes a
parser verdict; the Searle/Guala question gets a decided boundary
instead of a literature.

**Increases (cognitive bandwidth added):** one more layer of
vocabulary to learn (ADICO, counts-as); the typology's surprise that
the kernel's permissions are NORMS (not rules) — the sanctions live
on the complementary prohibitions, a reading a casual reader must be
told; the ladder's top rung (UNREPRESENTABLE) is an or-else that is
not a sanction at all but the absence of any path — a category the
grammar must teach.

**Net assessment:** Compresses.

### Q3. Is there a gap between the claim and the implementation?

Claim = Implementation: the registered falsifier ("a protocol rule
the grammar cannot parse") is AH's assert — all 17 statements parse,
none ill-formed, none a bare strategy — AND the deeper claim it
stands on: every or-else is the kernel's own behavior, verified by a
runnable violation script per sanctioned rule (AI + AJ), and every
ground-state change in a 26-step storm maps to exactly one of the
five declarations' trigger events (AK's transition cover — a
residual transition fires the falsifier). Both stay live: a kernel
protocol change that outgrows the page breaks AH; one that
introduces a new state transition breaks AK.

### Q4. What is the cost, and who can verify it?

- **Cost:** one more layer in `conv/` (the ADICO layer, ~230 +
  ~340 lines), a seventh suite (~660 lines at instrument grade), and
  the THREE-homes coupling: a future protocol change must now update
  the kernel, the session mirror, AND the page, or their batteries
  fail (each failure is loud, which is the design, but it is real
  cost).
- **Who can verify:** anyone with a C17 compiler — `make` in
  `conv/` reproduces all seven suites (112/112 at this landing,
  under `-Werror` and again under `-Wconversion -Wsign-conversion
  -Wshadow -Werror`).
- **Verification scenario:** AH3 — the renderer walks the page: 22
  statements, each a readable sentence within the 79-column line
  discipline. Print them: that page IS the uptake protocol's law,
  readable in one screen; the battery just proved every sentence's
  or-else against the kernel.

### Q5. What are the counterexamples?

- The kernel's permissions are NORMS, not rules — the typology
  initially reads as a demotion ("merely a norm?") until the
  complementary prohibitions are seen carrying the sanctions; the
  census keeps the surprise visible instead of hiding it.
- The UNREPRESENTABLE or-else is not a sanction: no rejection ever
  fires, because no path exists. The grammar parses it; the ladder
  reads it as the TOP rung (the machine-checked gates' own form —
  the excavation's ladder reading, now with a row on the page).
- The rightness re-offer prohibition outranks the evidence
  constraint: an other-party repair on LEGAL grounds (the
  demonstrated value) is still rejected on type — pinned in AJ by
  the counters (type-reject 2, grounds-reject 0), a precedence a
  reader of the page alone would miss.

**Scope statement:** This decision applies to `conv/`'s ADICO layer
and its battery. It does NOT apply to the shipping engine, any claim
that ADICO theory is generally implemented (a general
institution-editing engine is Alternative 3's rejected thing), or
any claim about real-world institutions (the page types THIS
protocol's law; the world's institutions keep their own journals).

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged — the append-only instant log remains the system of
record. The page is DATA (static, immutable), holds no state, and
confers nothing: the declarations are statements ABOUT what the
kernel's events count as, not mechanisms that constitute anything.

### P2. Who owns control flow?

Unchanged — the kernel's turn cycle still owns propagation, and the
protocol moves still own their own law. The ADICO layer executes
nothing: parsing and rendering are pure functions; the battery
drives the kernel, the layer never does.

### P3. What is the unit of composition?

Unchanged — the word. The institutional statement is a READING of
the protocol over words, not a new unit: no code path composes
ADICO objects; the page is one static articulation.

### P4. How is the time modeled?

Unchanged — turns as epochs. The page's conditions are protocol
states (ground, claim type, slot window), never time; the ladder's
rungs are enforcement levels, not eras.

### P5. Who may change what?

Unchanged at the kernel — the page ARTICULATES the permission
structure (who may do what, with which sanction) without amending
it. What the landing adds is the articulation's own discipline: the
page may only track the kernel's law (a page row with no kernel
behavior behind its or-else is fiction, and the battery refuses to
let it pass unverified).

### P6. How does the system perceive itself?

EXTENDED — the protocol's law, already machine-checkable as a type
(ADR-0043's branch table), is now also machine-readable as
STATEMENTS: the page (what the rules say), the census (which rung
each sits on), and the transition cover (which declarations
constitute every state change) join the self-perception surface.
The ADR-0036 ledger's sixth default-diff.

### P7. Through what channel does a human perceive change?

Unchanged — the layered family combination stands; this ADR arms
the coordination-protocol layer's articulation leg (W5's own
landing word), touching no channel.

## Consequences

### Positive

- The registered falsifier is answered with a page that PARSES, and
  the parse is not vacuous: 17 statements, each or-else verified
  against the kernel by a runnable violation script — the
  articulation is load-bearing in the repo's own sense (a claim a
  battery can break).
- The excavation's two registered readings land as instruments:
  Ostrom's strictness ladder (the malleability-vs-gates
  contradiction's resolution direction — strategies → norms →
  rules, as examples → docs-with-gates → machine-checked) is now a
  parser verdict with a census behind it; and the ladder's top rung
  (UNREPRESENTABLE — no path exists) is exactly the repo's gates'
  own form, named on the page.
- The Searle/Guala decision is MADE, with its boundary measured:
  regulative sufficiency for every permission, the Declaration
  required exactly for the five derived states — and the answer is
  itself evidence for the kernel's shape (a no-setter architecture
  is precisely one whose institutions need the constitutive form
  for state and the regulative form for everything else).
- The protocol's law is now readable by a newcomer in one page —
  the strongest compression in the T-W series so far, and the
  articulation the excavation registered (W5's landing: "protocol
  moves as parseable statements").

### Negative

- The three-homes coupling (kernel, session mirror, page): every
  future protocol change must update all three in one landing. The
  batteries make forgetting loud, but the cost is structural now.
- The typology's reading load: "norms" carrying no sanctions is
  correct institutionally and surprising casually — the census
  shows it, but a reader must be taught why the permissions are
  norms by design.
- The constitutive table is a snapshot of a decision: if the kernel
  ever grows a sixth derived state, the page and the AK cover must
  grow with it or fail — the falsifier's own future, held openly.

### Neutral

- The page's permissions (norms) and prohibitions (rules) are
  complementary rather than duplicative — one MAY per state, one
  MUST-NOT per refusal; the census counts 7 + 10 + 5 = 22, a
  number the battery pins.
- The renderer emits ASCII-only statement lines (the line
  discipline's byte budget stays integer-exact), with the em-dash
  voices of the comments left to the prose layers.

## Refutation Criteria

This decision is wrong if any of the following is demonstrated:

1. **The registered falsifier fires.** A kernel protocol rule the
   grammar cannot parse — a new reject/sanction, a new state, a new
   claim-type regime — that cannot be expressed as an ADICO
   statement or counts-as declaration. Observable: AH's parse
   asserts or the AK transition cover; the successor must cite the
   rule.
2. **A fictional or-else.** A page row whose or-else does not
   match the kernel's actual behavior on the row's violation
   script. Observable: AI/AJ's runnable scripts; a successor
   finding a mismatch must cite the row and the kernel trace.
3. **A residual transition.** A protocol-driven ground-state
   change that no declaration constitutes (the counts-as table is
   not total). Observable: AK's 26-step cover; a successor's storm
   script.
4. **The census drifts.** The page stops being 7 norms + 10 rules
   + 5 declarations with the or-else vocabulary fully partitioned —
   a protocol change landed without the page revision. Observable:
   AH2's exact counts.

## Regression Clause

If a successor supersedes this ADR: the page must track the
kernel's law (a successor changing the protocol MUST revise the
page in the same landing — the battery enforces it, and a successor
that lets the page drift has already failed this clause); the
or-else vocabulary stays the kernel's own rejects (a successor
inventing a sanction with no kernel behavior behind it must name
what fires); the Searle/Guala boundary survives (a successor moving
a permission into the constitutive half, or a derived state into
the regulative half, must name which no-setter property changed);
the typology stays a parser verdict, not a caption (a successor
that hardcodes the census without the parse has replaced the
grammar with a table); and the ONE PAGE bound survives (the page
may not silently grow past a page — a second page needs its own
decision, like any other unit boundary).

## Alternatives Considered

### Alternative 1: the page as prose

- What: write the protocol's law as a documentation page
  (readable, human-checked).
- Why rejected: unchecked prose is the vacuity trap's oldest form
  — every or-else a caption, nothing verifiable against the
  kernel; the registered falsifier ("a rule the grammar cannot
  parse") becomes unfalsiable — prose accepts everything. The
  kernel's own history (label defense, ADR-0033) already showed
  this repo what unchecked tables drift into.

### Alternative 2: skip the constitutive half (Guala, deferred)

- What: only the ADICO statements; the derived states stay the
  kernel's untheorized mechanism.
- Why rejected: the excavation REGISTERED the Searle/Guala question
  as a decision to make, not a default to keep; and the decision is
  now decidable with evidence — the no-setter property (uptake,
  impasse: derived, never set) is exactly the property regulative
  rules cannot express, so the constitutive half is not optional
  for THIS kernel; five declarations is its measured extent. The
  transition cover is what makes "exactly five" a claim rather
  than a hope.

### Alternative 3: a general institution engine

- What: the full ADICO syntax as a user-facing language —
  user-authored institutions, parsed and enforced.
- Why rejected at instrument scale: the typed thing is this
  protocol's fixed law; a general engine would be untestable
  decoration here (the falsifier would accept everything — the
  vacuity trap again, at scale), and the four-landings-old ABI
  lesson applies in reverse: the grammar is data-driven but the
  PAGE is one static articulation, because the law it types is one
  static law. A future second protocol wanting the grammar is the
  honest generalization trigger, named like all the others.

### Alternative 4: no landing (defer T-W7 as prose-adjacent)

- What: register nothing; treat the excavation's W5 as reading
  material.
- Why rejected: the layer mapping's picking order (ADR-0040's
  Decision 5, the family interrogation's §8 table) — T-W7 is the
  fourth protocol-layer arm — and the arm prices at one more view
  over an unchanged kernel. The articulation leg of the protocol
  layer would stay unarmed while the excavation's two registered
  readings (the ladder, the declaration) stay literature.

## CAVEATS

- The page's honesty is borrowed: every or-else is the kernel's
  own behavior, which means the page can NEVER be smarter than the
  kernel — if the kernel's law is wrong, the page faithfully
  articulates the wrong law (the same direction of dependency as
  the session mirror, stated once more).
- The typology's rungs are about SANCTIONS, not importance: the
  permissions being "merely norms" is the grammar's reading, not a
  status judgment — the kernel's permissions are its constitution
  as much as its prohibitions.
- "One page" is checked as 22 statements within 79 columns and 66
  lines — a terminal page, not a printed page; the bound is a
  discipline, not a law of nature, and the regression clause
  prices its growth.
- The verification levels of the external sources are uneven and
  inherited from the excavation's honesty ledger (Crawford &
  Ostrom via open secondary sources — the primary is paywalled;
  Searle via SEP's page-cited quotes): the ADICO syntax and the
  counts-as formula are verified to landing level; the theories'
  wider claims are not. This ADR leans on exactly the verified
  fragments and says so.
- The registered malleability-vs-gates contradiction is NOT
  resolved here — the ladder READING is registered (strategies →
  norms → rules as the gates' own shape); the contradiction itself
  stays held open per the excavation's own discipline (§6.4), and
  this ADR adds no new machinery to either side of it.

## Known issues

- The non-offerer's evidence permission (n5) reads on any
  contested state, but under rightness the type prohibition (r7)
  outranks it — an institutional override (lex specialis) the page
  expresses as rule-over-norm precedence, documented in AJ3
  rather than duplicated in n5's condition (condition
  expressiveness was deliberately kept single-valued; a compound
  condition vocabulary is the successor instrument if the page
  ever needs it).
- The page does not render the claim-type conditions of the
  uptake's MUST (r3) — the teach-back norm's content ("the claimed
  value") lives in the aim's rendering "DEMONSTRATE," and a reader
  wanting the value semantics must read ADR-0035. Accepted at
  instrument scale: the page governs WHO and WHEN; the VALUE
  layer's vocabulary is T-W3's and ADR-0042's own.
- The transition cover is verified on ONE 26-step storm script,
  not exhaustively over all scripts — the cover claim is
  inductive like every battery claim before it (the epoch suite's
  own posture); a future corpus of protocol scripts would harden
  it.

## HISTORY

- 2026-12-07: Proposed. The ADICO layer (v0.6.0-conv, kernel core
  and session layer unchanged), the ADICO suite (20/20), and the
  page land together (changelog [Unreleased]); the six pre-0044
  suites re-fire byte-identical (13/13 + 11/11 + 9/9 + 10/10 +
  17/17 + 32/32 — nothing below the ADICO layer moved).

## References

- Code: `conv/include/planex/cnv_adico.h` (the five components,
  the parser, the page, the declarations, the renderer —
  v0.6.0-conv, the ADICO layer), `conv/src/cnv_adico.c` (the
  grammar's operational typology, the 17-statement page, the
  5-declaration table, the render vocabularies),
  `conv/tests/test_cnv_adico.c` (AG–AL, 20 tests — the falsifier
  battery), `conv/Makefile` (the seventh suite; the ADICO TU)
- Research records: [2026-12-06 web excavation](../../research/2026-12-06-paradigm-web-excavation.md) §7 (T-W7's registration and its
  falsifier), §3 W5 (the institutional-grammar find: the ADICO
  syntax, the ladder reading, the Searle/Guala decision to make),
  and §6.7 (the registered contradiction the decision belongs to),
  [2026-12-06 family interrogation](../../research/2026-12-06-paradigm-family-interrogation.md) §8 (the layer mapping
  that orders T-W7 fourth)
- Related ADRs: [ADR-0035](../accepted/ADR-0035-conversation-kernel-spike.md) (the
  uptake protocol and the no-setter discipline the constitutive
  half states as an institution; the quarantine that stands),
  [ADR-0041](ADR-0041-repair-order-policy-tw1.md) (the slot
  machine whose deferral is the page's DEFERRED or-else; the
  rotation that makes the attributes positions),
  [ADR-0042](ADR-0042-breakdown-taxonomy-tw2.md) (the typed offers
  whose claim types are the page's conditions; the derived impasse
  as a conferred status), [ADR-0043](ADR-0043-session-types-tw3.md) (the session alphabet the
  declarations' events share; the two-layer boundary the ADICO
  layer builds its scope decision on), [ADR-0033](ADR-0033-label-defense.md) (the
  constant-table precedent for the page's shape), [ADR-0040](ADR-0040-family-combination-paradigm-stance.md) (the family
  combination whose protocol layer's articulation leg this arms;
  the layer mapping that ordered it), [ADR-0036](../validated/ADR-0036-paradigm-check-template.md) (the enforced
  paradigm-check regime; this ADR's P6 extension is the ledger's
  sixth default-diff)
- External: Crawford & Ostrom, "A Grammar of Institutions,"
  *APSR* 89(3), 1995 [the ADICO syntax and typology verified via
  open secondary sources, per the web excavation's honesty ledger;
  the primary text is paywalled]; Searle, *Making the Social
  World*, OUP, 2010 [the X-counts-as-Y-in-C formula and the
  Declaration passage verified via SEP's page-cited quotes, per
  the same ledger]; Guala's regulative-rules critique as reported
  in the same SEP entry
