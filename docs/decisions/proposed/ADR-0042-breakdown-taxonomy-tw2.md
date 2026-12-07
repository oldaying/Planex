<!--
Document freshness — every ADR carries this metadata block (research basis:
Software Engineering at Google Ch. 10 "Documentation", the freshness:{owner,
reviewed} pattern). CI (planned: see doc-organization.md Part IX, Principle 13)
flags ADRs whose reviewed: date is older than 12 months for re-review.
-->
<!--
freshness: { owner: "oldaying", reviewed: "2026-12-07" }
-->

# ADR-0042: The breakdown taxonomy — typed contests, impasse (Soar) × validity claims (Habermas), repair resources matched to claim type (the T-W2 landing in conv/)

> Filed under `decisions/proposed/` per the lifecycle. Essence Check
> and Paradigm Check included: this decision registers an instrument
> extension inside `conv/` (ADR-0035's quarantine discipline
> unchanged — not wired into the root build or CI), and it is the
> SECOND ADR to land under the enforced paradigm-check regime
> (ADR-0036's promotion wiring; ADR-0041 was the first). The
> registration behind it is the [2026-12-06 web excavation](../../research/2026-12-06-paradigm-web-excavation.md) §7's
> **T-W2** (Habermas × Soar), armed as the second protocol-layer item
> of the layer mapping ADR-0040's Decision 5 registered (the family
> interrogation's §8 continuation table) — and it is the instrument
> the ADR-0009 disposition is armed with: the classification battery
> below is what that disposition will read.

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-07

## When to use this decision

This decision applies to `conv/`'s uptake protocol (the typed offer
`cnv_utter_typed`, the claim vocabulary `cnv_validity`, the derived
impasse classification `cnv_impasse` / `cnv_impasse_of`, the
repair-resource matching inside `cnv_repair_as`, the withdrawal move
`cnv_withdraw`), its measurement surface (the taxonomy ledger:
`claim_mismatch_rejects`, `withdraw_count`, the sticky per-topic
classification), and the taxonomy suite
(`conv/tests/test_cnv_taxonomy.c`). Anyone evaluating the T-W series,
what the family combination's protocol layer (ADR-0040's layer 2) is
armed with, how the corpus's breakdown classes classify as protocol
positions, or what the ADR-0009 disposition may read applies this ADR.

## When NOT to use this decision

This decision does NOT govern the shipping API or any protocol outside
`conv/` (the quarantine stands: nothing here links, includes, or depends
on shipping sources, and nothing enters the root build or CI), does NOT
dispose ADR-0009 (this ADR ARMS the disposition — the four v4 breakdown
classes now classify as (impasse × validity) protocol positions, which
is the instrument that disposition reads; whether the v3/v4 enumerated
categories survive against the derivation is ADR-0009's own process,
orthogonal per the family interrogation's §9), does NOT govern
T-W3–T-W7 (each is its own registered next step; this ADR lands T-W2
only, per the web excavation's and the family interrogation's own
terms), and does NOT register the un-fired companion lineages (Clark's
graded grounding, Luhmann's communication-as-selection, Pangaro's
bio-cost — the web excavation's five-companion recommendation names a
trigger for each, and only T-W1/T-W2 have fired; see the registry
rows landing in this same window).

## Status

Proposed

## Context

- **The registered defect.** The web excavation's W1 find (Habermas'
  validity claims, opened at full-text level via SEP and IEP): agents,
  through their utterances, make validity claims — truth (what is said
  about the world), rightness (what is done in saying it), sincerity
  (what is expressed by the speaker) — "on which the meaning of their
  utterances depends, which are then taken up by their interlocutors."
  The kernel's contested state is UNTYPED: `cnv_uptake`'s mismatch
  produces one undifferentiated CONTESTED, so the registered falsifiable
  next step **T-W2** — "the breakdown taxonomy: classify the corpus's
  breakdown classes into impasse types (tie / conflict /
  constraint-failure / no-change) × validity claims (truth / rightness /
  sincerity). Falsifier: a residual class fitting neither axis" — had
  nothing to stand on. The excavation's W3 find supplies the second
  axis: Soar's four impasse types, detected by the architecture, never
  declared.
- **The honesty constraint the registration carries.** The source
  tradition itself disagrees about the claim count: SEP §2.1 reports
  the "three and only three" reading as contested (Heath: only truth
  is meaning-critical), and the earlier universal pragmatics carried a
  FOURTH claim (Verständlichkeit — intelligibility). The excavation's
  own landing note: "typed-contest is a design space, not an enum —
  the v4-clean ABI lesson applies: do not hard-code the taxonomy where
  the source tradition itself disagrees." Whatever lands must keep the
  disagreement representable, not adjudicate it by enum.
- **The constraint.** The zero-dependency discipline (integer-only,
  deterministic, replayable — no wall-clock timing), the ADR-0035
  quarantine, the ADR-0041 slot discipline (the order instrument and
  the resource instrument must stay separable — two instruments, two
  counters), and the vacuity trap (ADR-0024's own Negative
  consequence): a taxonomy that cannot misclassify anything is
  decoration. The classification must be DERIVED where derivation is
  possible (Soar's impasses are architecture-detected state, not
  caller opinion) and the battery must be able to fire (a corpus class
  fitting neither axis) — or T-W2's own falsifier is unfalsifiable.
- **The lineages.** External: Habermas' triple (SEP/IEP, full-text per
  the web excavation's §9 verification ledger) and Soar's four impasse
  types (the Soar Users Manual) — plus the uptake protocol's own
  formalization lineage the same excavation registered (the
  speech-act line: Searle's counts-as as uptake-as-derived-state,
  W5; Searle, "A Taxonomy of Illocutionary Acts", Minnesota
  Studies VII, 1975) — the typed contest refines a protocol that
  descends from it. Internal: ADR-0035's derived-CONTESTED
  property (breakdown is a protocol position with no setter — the
  surface this ADR types), ADR-0041's grounds and slot machine (the
  truth regime's repair resources ARE the standing grounds; the slot
  machine stays claim-type-blind by design), v4's `px_breakdown_kind`
  (the four canonical breakdown classes — the classification target),
  ADR-0040's Decision 5 layer mapping (T-W2 as the queue's second
  protocol-layer arm), and the registry's two-doors rule (this ADR is
  the adopting door for the fired lineages — see the registry rows
  landing in this window).
- **The forces.** The typing could be a closed enum (cheaper to hold,
  unfalsifiable against the tradition's own disagreement); or an open
  vocabulary with a permissive default (costlier to explain, honest
  about the disagreement). The impasse axis could be caller-declared
  (simpler; but then it is the caller's opinion, and the no-setter
  discipline that makes Breakdown a derived position dies at the
  moment of its refinement); or derived from protocol arithmetic
  (constrained; but then the classification is the kernel's, not the
  script's — and the battery measures the kernel, not its author).

## Decision

1. `conv/` (v0.4.0-conv) gains **the typed offer**: `cnv_utter_typed(c,
   topic, party, validity, claimed)` declares the claim's TYPE on the
   validity axis (Habermas — every utterance raises a validity claim;
   the type names WHICH one). The type is carried across the repair
   cycle (a repair re-raises the same KIND of claim with new content).
   The pre-0042 forms stay untouched wrappers: `cnv_utter` /
   `cnv_utter_as` raise a TRUTH claim — the conservative reading as
   the compatibility default, so every pre-0042 script passes
   unmodified (the compatibility proof, the ADR-0037 pattern: the
   truth regime's repair resources ARE ADR-0041's grounds).
2. **The validity vocabulary is OPEN, not a closed enum** — the
   design-space honesty made mechanical. The named three
   (`CNV_VALIDITY_TRUTH` / `CNV_VALIDITY_RIGHTNESS` /
   `CNV_VALIDITY_SINCERITY`) carry matched repair resources (below);
   any caller-declared value beyond the named three behaves
   permissively (the truth regime); the kernel never dispatches on a
   closed count. The tradition's disagreement is representable, not
   adjudicated: Heath's reduction is the DEFAULT (the untyped form),
   Habermas' triple is the named vocabulary, and a fourth
   Verständlichkeit-style claim is expressible as an unnamed value
   today — earning a named constant requires naming its repair
   resources (the two-doors rule, applied to vocabulary).
3. **The impasse axis is DERIVED — no setter exists anywhere**
   (Soar's own reading: impasses are architecture-detected state).
   The sticky per-topic classification `cnv_impasse_of` records the
   most recent contested state's type: CONFLICT (a fresh
   equal-magnitude data disagreement — teach-back: neither side wins
   by assertion), TIE (the situation shifted under the claim: the topic
   word's own epoch journal carries a committed change after the
   claim opened — two live positions, no preference between them),
   NO_CHANGE (the failed claim was a same-value re-offer: the move
   happened, nothing moved; precedence over TIE — the repair history
   is the newer protocol event), CONSTRAINT (a move class is blocked:
   a repair attempt rejected on claim-type or grounds, or the
   contested state exited by withdrawal — the repair target itself is
   gone). The classification outlives the state (readable after repair
   cycles moved on and after withdrawal exits).
4. **Repair resources are MATCHED to claim type** (the W1 find's
   landing: "with repair resources matched to claim type"): a TRUTH
   contest repairs by re-offer under ADR-0041's grounds (self: any
   claim — intent; other: the demonstrated value — evidence); a
   SINCERITY contest is evidence-bound for BOTH parties (the doubted
   intent is not its own grounds — the offerer's self-repair must
   re-offer what they demonstrated: show, not say; the other-repair
   keeps the standing demonstrated constraint); a RIGHTNESS contest
   resolves by WITHDRAWAL alone (an inappropriate act is retracted,
   not re-valued — re-offer attempts are rejected and counted in
   `claim_mismatch_rejects`, the matching's bite). The slot machine
   (ADR-0041) runs BEFORE the matching: the order instrument orders
   OPPORTUNITIES and never reads content; the resource instrument
   prices CONTENT — two instruments, two counters, deterministic
   precedence.
5. **`cnv_withdraw(c, topic)`** — the offerer retracts the open claim:
   OFFERED/CONTESTED → GROUNDED, the topic's VALUE untouched (the
   protocol/value decoupling stands — a retraction is not a write),
   counted in `withdraw_count` (the affordance-lost trace). Exiting a
   contested state by withdrawal classifies CONSTRAINT — the exit
   unrepaired is itself a trace the ledger keeps.
6. **The counters are the measurement surface**: the global
   `claim_mismatch_rejects` (the matching's bite) and `withdraw_count`
   (the retraction trace) alongside the unchanged teach-back and
   repair-order ledgers. Integer, deterministic, replayable.
7. **The taxonomy suite is the falsifier battery**
   (`conv/tests/test_cnv_taxonomy.c`, V–Z, 17 tests): V the typed offer
   and the open vocabulary (the unnamed fourth claim, representable
   and permissive); W the four derived impasses (each derivation's
   positive, its negative, the precedence, and W5's no-setter pin —
   only protocol events move the classification); X the
   repair-resource matching (the rightness withdrawal regime, the
   sincerity evidence-binding, the slot-before-matching precedence,
   the truth regime's untouched grounds); **Y the corpus
   classification battery — T-W2's own falsifier**: the four
   canonical v4 breakdown classes each land in one cell —
   INTERPRETANT_MISMATCH → (conflict, truth), SITUATION_SHIFT →
   (tie, rightness), LOOP_STALL → (no-change, truth), AFFORDANCE_LOST
   → (constraint, truth) — Y5 pins the cells pairwise distinct and
   names the OPEN cell (sincerity: reachable, governed by X2's
   regime, populated by no v4 class — the enumeration vocabulary's
   own blindness, a finding named rather than hidden); Z the ledger
   and the substrate (the typed storm never touches values, the log,
   or the work counters — ADR-0040's Decision 5 honored).
8. **Quarantine unchanged**, and the substrate undisturbed: nothing in
   `conv/` links or enters the root build; the epoch journals, the
   work counters, and their suites are untouched (the instant,
   protocol, and epoch suites — 33/33 — re-fire unmodified on the
   v0.4.0 kernel, as does the repair suite, 10/10: the standing
   falsifiers re-fired and did not fire, per the family
   interrogation's §8 track (a)).

## Essence Check

### Q1. Which essence axis does this decision affect?

The semantic interface, at the instrument level only: what a contested
state knows about itself (its impasse, derived) and what an offer
declares about its claim (its validity type). No shipping axis changes.

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions (cognitive bandwidth reduced):** the four canonical
breakdown classes become a two-axis table readout with matched repair
resources, instead of a reader re-deriving per case what kind of
trouble a contested state is; "what repairs this" becomes a table
lookup (truth → re-offer / sincerity → evidence / rightness →
withdraw) instead of a per-ADR archaeology; the tradition's own
disagreement (one claim, three, four) becomes a documented default +
named vocabulary + open tail instead of a philosophy the reader must
settle before using the type.

**Increases (cognitive bandwidth added):** the protocol now has a
declared axis at the offer — a caller must know the claim's type
exists and what the default is; the repair-resource matching closes
move classes per type (a rightness contest cannot be repaired by
re-offer — a commitment a caller must know or hit the counter).

**Net assessment:** Compresses.

### Q3. Is there a gap between the claim and the implementation?

Claim = Implementation: the registered falsifier's two clauses are the
battery's asserts — the taxonomy exists and classifies the corpus's
four classes into cells (Y1–Y4 pin each cell; Y5 pins the cells
pairwise distinct), and the residual-class falsifier is LIVE (a fifth
corpus class that fits neither axis breaks Y — the battery is the
falsifier's own trigger, not a decoration). The honesty caveat is
implemented, not just promised: V2 pins the unnamed fourth claim as
representable and permissive — the disagreement is in the surface,
not the prose.

### Q4. What is the cost, and who can verify it?

- **Cost:** six more fields per topic word (four per-topic, the
  snapshot and derivations) and two more world counters; one new move
  (`cnv_withdraw`); one more suite (17 tests at instrument grade); a
  caller who wants a non-truth contest must use the typed form and
  know the matched resources.
- **Who can verify:** anyone with a C17 compiler — `make` in `conv/`
  reproduces all five suites (60/60 at this landing, under
  `-Wall -Wextra -Wpedantic -Werror` and again under `-Wconversion
  -Wsign-conversion -Wshadow -Werror`).
- **Verification scenario:** Y5 — the four classes re-derived in one
  world, four topics, four cells, pairwise distinct, with the open
  sincerity cell named in the same assert block that pins the closed
  four.

### Q5. What are the counterexamples?

- The open cell: NO v4 breakdown class lands on sincerity. The
  battery names it rather than hiding it — the v4 vocabulary is
  truth-dominant (three of four cells), which is itself evidence for
  ADR-0035's mapping claim (the conversation has protocol classes
  the category enumeration does not).
- Two classes share the truth claim (INTERPRETANT_MISMATCH,
  AFFORDANCE_LOST): the validity axis does not discriminate them —
  the impasse axis does. The table discriminates jointly, not per
  axis.
- The classification of the four cells is a READING pinned by tests,
  not a law: SITUATION_SHIFT reads (tie, rightness) because the old
  claim was true of the world it was made in (a shift contests the
  act's appropriateness, not the claim's truth) — a successor with a
  cited corpus case may re-cell it, and Y's battery is where the
  re-celling shows.

**Scope statement:** This decision applies to `conv/`'s uptake
protocol and its measurement surface. It does NOT apply to the
shipping engine, any claim about human conversational behavior
(Habermas' triple is a theory of human communication; the kernel
borrows the taxonomy's structure, not its philosophical commitments),
or any wall-clock latency claim.

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged — the append-only instant log remains the system of
record; the taxonomy state (the declared type, the derived sticky
classification) is per-topic protocol state in the world struct,
never a second source of truth.

### P2. Who owns control flow?

Unchanged — the kernel's turn cycle still owns propagation; the
claim-type matching is protocol-side move permission, not control
flow (ADR-0041's answer stands; the matching extends the same
protocol loop).

### P3. What is the unit of composition?

Unchanged — the word; claim types are per-topic protocol metadata,
not a new unit.

### P4. How is time modeled?

Unchanged — turns as epochs. The TIE horizon is a snapshot that moves
with the claim (each re-offer re-anchors it), and a re-contest
re-classifies — fresh trouble, fresh derivation, the ADR-0041 rhythm.

### P5. Who may change what?

REFINED (the second P5 refinement — the ledger's fourth default-diff):
the contested CLAIM's matched repair resources are now per claim
TYPE — a truth contest repairs by re-offer under ADR-0041's grounds,
a sincerity contest is evidence-bound for both parties, a rightness
contest resolves by withdrawal alone — replacing the
type-undifferentiated grounds ADR-0041 registered. The topic word's
VALUE stays untouched by protocol moves (the decoupling is part of
the refined default, not a casualty of it).

### P6. How does the system perceive itself?

EXTENDED — the taxonomy ledger (claim-mismatch rejects, withdrawal
counts, the sticky derived classification) extends the protocol
loop's self-perception (ADR-0041's pattern, applied one axis
further): the kernel counts its own resource-mismatch events and
keeps its own classification of what kind of trouble each contested
state was.

### P7. Through what channel does a human perceive change?

Unchanged — the layered family combination (ADR-0040's re-assignment
stands); this ADR arms the coordination-protocol layer rather than
touching any channel.

## Consequences

### Positive

- T-W2's registered falsifier is answered with a classification, not
  a vocabulary list: the four canonical breakdown classes each land
  in one (impasse × validity) cell, the cells are pairwise distinct,
  and the falsifier stays live — a future corpus class that fits
  neither axis breaks the battery and fires it.
- The ADR-0009 disposition is ARMED: the instrument it reads now
  exists. If the four v4 classes classify as derived protocol
  positions — they do, this pass — then Breakdown-as-category has a
  derived rival with strictly more structure (two typed axes against
  one enumerated list); the disposition's remaining question is
  whether the v3/v4 candidates' CATEGORIES survive against the
  derivation, which is ADR-0009's own process, now with evidence on
  the table.
- The protocol layer of the family combination gains its second armed
  instrument: ADR-0040's layer 2 now has a measured policy dimension
  (who repairs when — ADR-0041) AND a typed trouble dimension (what
  kind of contest it is, with matched repair resources), each with
  its own counter and its own falsifier battery.
- The tradition's own disagreement is represented in the surface, not
  adjudicated by it: the open vocabulary keeps the design-space
  honesty (V2's unnamed fourth claim) that the v4-clean ABI lesson
  demands — a lesson now applied at the protocol layer, where the
  repo had not yet applied it.
- The compatibility proof is structural: the untyped forms are the
  truth forms, the truth regime is ADR-0041's grounds, and all four
  pre-existing suites re-fire unmodified (60/60) — the regression
  evidence a future caller of the untyped forms needs.

### Negative

- `conv/` grows a fifth suite and six fields per topic word — more
  instrument to maintain, none of it shipping.
- The repair-resource matching closes move classes per claim type: a
  rightness-contested topic has NO re-offer resolution, and a
  sincerity-contested offerer cannot re-offer anything but the
  demonstrated value. Legitimate uses of exactly those moves on
  exactly those claim types must either re-declare the claim type or
  withdraw first — a real cost if a corpus class ever needs them
  (Refutation Criteria 4 owns the expiry).
- Two more counters to keep coherent with the existing ledger (Z1
  pins the arithmetic; a sixth failure mode for future edits).

### Neutral

- The classification is sticky by design (it outlives the contested
  state) — a transcript consumer reading `cnv_impasse_of` on a
  GROUNDED topic reads the LAST trouble, not the current state; the
  ground query remains the state's own.
- The slot machine and the resource matching are deliberately
  separable instruments with deterministic precedence (slot first):
  a future regime that orders repair opportunities BY claim type
  would be a third instrument, not an amendment of either.

## Refutation Criteria

This decision is wrong if any of the following is demonstrated:

1. **The registered falsifier fires — a residual class.** A corpus
   breakdown class (a future v4/v5 kind, a corpus pattern's failure
   mode, or a shipping example's) that cannot be expressed as one
   (impasse × validity) cell in the kernel. Observable: the class's
   reproduction script plus Y's battery — the successor must cite the
   class and show the cell it cannot reach.
2. **The matching is ceremony.** A profile where the claim-type
   regimes never differ in any measured counter — a rightness
   contest resolved by a re-offer, or a sincerity self-repair
   carrying a novel claim accepted. Observable: the suite's asserts
   failing, or a successor instrument's battery measuring the regimes
   equal on every profile (the vacuity trap; the successor must cite
   the profiles).
3. **The compatibility proof breaks.** A pre-0042 protocol script
   (untyped forms, default order) fails — observable: V1/X3 and the
   unmodified instant/protocol/epoch/repair suites.
4. **The matching blocks needed resolutions.** A corpus or instrument
   scenario whose resolution genuinely requires a rightness-contested
   re-offer or a sincerity-contested novel self-repair — the resource
   table is too strong and must be re-cut (possibly per corpus class).
   Observable: the scenario itself, runnable in `conv/`; the
   successor must cite it.

## Regression Clause

If a successor supersedes this ADR: the derived-impasse property
survives as a theorem of the successor (the impasse classification
stays protocol arithmetic — a successor introducing an impasse setter
must cite what the no-setter discipline was protecting); the OPEN
claim vocabulary survives (a successor may not close the count —
closing requires naming what the tradition's disagreement was wrong
about, per the v4-clean ABI lesson); the matched-resource table
survives as the default (a successor re-cutting it must cite the
blocked-resolution scenario); the compatibility wrappers survive
(the untyped forms are the truth forms, whatever vocabularies are
added); and the withdrawal move stays public (the affordance-lost
exit is a trace, not an error). What may not return is the
undifferentiated contest: a successor wanting one untyped CONTESTED
must name what the four impasses and the claim types were measuring.

## Alternatives Considered

### Alternative 1: hard-code the triple as a closed enum

- What: `cnv_validity` with exactly TRUTH/RIGHTNESS/SINCERITY, the
  kernel dispatching on the closed count.
- Why rejected: the source tradition itself disagrees about the count
  (SEP §2.1 reports the triple as contested; Heath reads only truth
  as meaning-critical; early universal pragmatics carried a fourth —
  Verständlichkeit), and the v4-clean ABI lesson is explicit: do not
  hard-code the taxonomy where the source tradition itself disagrees.
  The open tail costs one sentence of documentation and keeps the
  disagreement representable (V2); the closed enum would adjudicate a
  philosophical dispute by compiler error.

### Alternative 2: the impasse axis as caller-declared

- What: the caller states what kind of trouble the contested state
  is, the kernel records it.
- Why rejected: the no-setter discipline (ADR-0035's derived-CONTESTED
  property — breakdown is a protocol position WITH NO SETTER; a
  declared impasse is the caller's opinion wearing the kernel's
  name) and Soar's own reading: impasses are architecture-DETECTED
  state, the decision cycle's own arithmetic. The derivation is what
  makes the battery measure the kernel rather than its author (the
  vacuity trap's second face, the ADR-0041 lesson).

### Alternative 3: register the fourth claim (Verständlichkeit) now

- What: a named `CNV_VALIDITY_INTELLIGIBILITY` constant alongside the
  triple.
- Why rejected for this landing: a named claim must carry matched
  repair resources (this design's own rule — the naming IS the
  resource table), and no repair resources for
  intelligibility-contests can be named yet that would not be
  invented from nothing. The unnamed value keeps it representable
  and permissive; promotion runs the two-doors rule — a corpus class
  needing intelligibility-contests would name both the constant and
  its resources in one landing (the registry's promotion-condition
  pattern).

### Alternative 4: no landing (defer T-W2 until a corpus pattern needs typing)

- What: register nothing in `conv/`; wait for a corpus pattern that
  needs typed contests.
- Why rejected: the queue's continuation order is the layer mapping
  (ADR-0040's Decision 5, the family interrogation's §8 table) —
  T-W2 is its second protocol-layer arm, and the arm is cheap: the
  falsifier battery is 17 tests on an instrument that already
  exists. Deferring keeps the layer armed with one instrument
  (ADR-0041's order) while the combination's claims about it remain
  half-tested reading; and the ADR-0009 disposition stays unarmed.

## CAVEATS

- The corpus classification is a READING: the four cells are this
  pass's derived reading of v4's breakdown vocabulary, pinned by
  tests, not a law. A successor with a cited corpus case may re-cell
  a class (Q5's SITUATION_SHIFT note is the likeliest candidate); the
  falsifier stays live for classes that fit NO cell.
- The sincerity cell is OPEN — no v4 breakdown class lands there.
  That is a finding about the v4 vocabulary (truth-dominant: three
  of four cells), not a gap in the taxonomy; the battery names it
  (Y5) rather than hiding it.
- The NO_CHANGE-over-TIE precedence is an editorial call: a
  same-value re-offer on a shifted situation reads NO_CHANGE (the
  repair history is the newer protocol event — W3 pins the choice).
  A successor may re-cut the precedence with a cited scenario.
- The TIE derivation reads the topic word's OWN journal and counts
  only COMMITTED changes: a staged write that never commits shifts
  nothing, and a shift on a DIFFERENT word never classifies this one
  (W2 pins both) — the two loops stay decoupled.
- The typing is per-CLAIM, not per-move: a repair re-raises the same
  KIND of claim. A conversation that needs to CHANGE a topic's claim
  type mid-cycle must withdraw and re-utter — the type is part of
  the claim's identity, not a property of moves.
- "Typed-contest is a design space, not an enum" is implemented as
  the permissive open tail: the named three carry matched resources;
  unnamed claims behave as truth. The openness is permissive, not
  complete — an unnamed claim with SPECIAL resources would need
  naming to become real (the two-doors rule).
- The measured claims are about the KERNEL's move economics, not
  about human conversation: Habermas' triple is a theory of human
  communication; the kernel borrows the taxonomy's structure, not
  its philosophical commitments.

## Known issues

- The uptake's party is still not recorded (ADR-0041's standing
  issue, unchanged): the sincerity regime constrains the OFFERER's
  move, and the demonstration's author never enters the arithmetic.
- The withdrawal has no party form: only the offerer may retract
  (the claim is theirs). A "rejection" move — the other party
  refusing an offer — is unmodeled; CA's rejection trajectory is a
  successor instrument with its own falsifier.
- Two of the four corpus cells share the truth claim
  (INTERPRETANT_MISMATCH, AFFORDANCE_LOST): the validity axis does
  not discriminate them; the impasse axis does. The table
  discriminates jointly, not per axis.
- The TIE derivation scans the topic word's whole journal
  (≤ CNV_MAX_JLOG entries, instrument scale). The newest entry alone
  would answer it (turns are monotone in the journal); the scan is
  kept for uniformity with the epoch suite's own journal discipline.
- The sticky classification is readable but has no per-impasse
  counters: the ledger counts rejects and withdrawals, not
  conflicts/ties/no-changes. A transcript consumer wanting the
  distribution re-derives it from the script — accepted at instrument
  scale (the classification is the state's own record, not yet a
  statistic).

## HISTORY

- 2026-12-07: Proposed. The kernel (v0.4.0-conv), the taxonomy suite
  (17/17), the three registry rows (Habermas, Soar via this ADR's
  two-doors adoption; Schegloff/Jefferson/Sacks 1977 as the T-W1
  landing's registration debt paid in the same window, disclosed in
  the changelog), and the corpus classification land together
  (changelog [Unreleased]); the instant, protocol, epoch, and repair
  suites re-fire unmodified on the v0.4.0 kernel (60/60 — the
  compatibility proof and the standing falsifiers, tracks (a) and
  S2, not fired).

## References

- Code: `conv/include/planex/cnv.h` (the `cnv_validity` and
  `cnv_impasse` enums, the taxonomy state and ledger, version
  0.4.0-conv), `conv/src/cnv_core.c` (the typed offer, the impasse
  derivation, the claim-type matching, the withdrawal),
  `conv/tests/test_cnv_taxonomy.c` (V–Z, 17 tests — the falsifier
  battery), `conv/Makefile` (the fifth suite)
- Research records: [2026-12-06 web excavation](../../research/2026-12-06-paradigm-web-excavation.md) §7 (T-W2's registration and its falsifier), §3 W1 (Habermas' validity claims; the honesty caveat about the contested triple), and §3 W3 (Soar's four impasse types), [2026-12-06 family interrogation](../../research/2026-12-06-paradigm-family-interrogation.md) §8 (the layer mapping that ordered T-W2 — the protocol layer's second arm)
- Related ADRs: [ADR-0035](../accepted/ADR-0035-conversation-kernel-spike.md) (the
  instrument this extends; the derived-CONTESTED property this ADR
  types; the quarantine that stands), [ADR-0041](ADR-0041-repair-order-policy-tw1.md) (the grounds the truth regime IS; the slot machine this
  ADR leaves claim-type-blind; the vacuity-trap lessons), [ADR-0040](ADR-0040-family-combination-paradigm-stance.md) (the family
  combination whose protocol layer this arms; Decision 5's picking
  order), [ADR-0009](../accepted/ADR-0009-essence-rederivation-v3.md) (the
  disposition this ADR arms — its instrument lands here; the
  disposition itself remains its own process), [ADR-0036](../validated/ADR-0036-paradigm-check-template.md) (the enforced
  regime; P5's second refinement is the ledger's fourth default-diff)
- External: Finlayson, "Jürgen Habermas," Stanford Encyclopedia of
  Philosophy (2023) and the Internet Encyclopedia of Philosophy's
  Habermas entry [both opened full-text per the web excavation's §9
  verification ledger — the triple, its contested status, and the
  fourth claim]; The Soar Users Manual, ch. "The Soar Architecture"
  [the four impasse types; full-text per the same ledger];
  Schegloff, Jefferson & Sacks, "The Preference for Self-Correction
  in the Organization of Repair in Conversation," Language 53(2),
  1977 [the CA row registered in this same window]
