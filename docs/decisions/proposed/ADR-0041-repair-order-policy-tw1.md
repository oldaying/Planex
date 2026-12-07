<!--
Document freshness — every ADR carries this metadata block (research basis:
Software Engineering at Google Ch. 10 "Documentation", the freshness:{owner,
reviewed} pattern). CI (planned: see doc-organization.md Part IX, Principle 13)
flags ADRs whose reviewed: date is older than 12 months for re-review.
-->
<!--
freshness: { owner: "oldaying", reviewed: "2026-12-06" }
-->

# ADR-0041: The repair-order policy — self-repair slots before other-repair, measured (the T-W1 landing in conv/)

> Filed under `decisions/proposed/` per the lifecycle. Essence Check
> and Paradigm Check included: this decision registers an instrument
> extension inside `conv/` (ADR-0035's quarantine discipline
> unchanged — not wired into the root build or CI), and it is the
> FIRST ADR to land under the enforced paradigm-check regime
> (ADR-0036's promotion wiring, this same changelog window). The
> registration behind it is the [2026-12-06 web excavation](../../research/2026-12-06-paradigm-web-excavation.md) §7's
> **T-W1** (CA 1977), armed as the first protocol-layer item of the
> layer mapping ADR-0040's Decision 5 registered (the family
> interrogation's §8 continuation table).

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-06

## When to use this decision

This decision applies to `conv/`'s uptake protocol (the party-taking
move variants `cnv_utter_as` / `cnv_repair_as`, the repair-order
policy pair, the slot machine, the grounds), its measurement surface
(the repair-order ledger: `repair_deferrals`,
`other_repair_rejects`, per-topic `deferrals`), and the repair suite
(`conv/tests/test_cnv_repair.c`). Anyone evaluating the T-W series,
the CA preference's transfer to machine-mediated talk, the uptake
protocol's move permissions, or what the family combination's
protocol layer (ADR-0040's layer 2) is armed with applies this ADR.

## When NOT to use this decision

This decision does NOT govern the shipping API or any protocol
outside `conv/` (the quarantine stands: nothing here links, includes,
or depends on shipping sources, and nothing enters the root build or
CI), does NOT decide ADR-0035's promotion criteria (T-W1 "arms" the
protocol layer; it is not itself evidence for the paradigm claim's
promotion — that runs on criterion a's measured corpus hazard and
criterion b's re-expression economy), and does NOT govern T-W2–T-W7
(each is its own registered next step; this ADR lands T-W1 only,
per the web excavation's and the family interrogation's own terms).

## Status

Proposed

## Context

- **The registered defect.** The web excavation's W1 find
  (Schegloff, Jefferson & Sacks 1977, opened at full-text level):
  repair in conversation is a POSITIONAL structure — an ordered
  "repair-initiation opportunity space" in which the trouble-source's
  author gets the first slots, with a "strong empirical skewing in
  which self-repair predominates over other-repair." The kernel's
  uptake protocol has NO order: `cnv_repair` is party-anonymous, so
  the registered falsifiable next step **T-W1** — "the repair-order
  policy in `conv/`: self-repair slots before other-repair vs the
  reverse, as a CNV_POLICY_EAGER-style policy pair. Falsifier: no
  measurable difference in contested-state resolution — the CA
  preference does not transfer to machine-mediated talk" — had
  nothing to stand on. The excavation's own prediction: "self-repair-
  first kernels resolve contested states with fewer escalations than
  other-repair-first kernels," with the standing warning that
  "preference" is sequence-structural, not motivational.
- **The constraint.** The zero-dependency discipline (integer-only,
  deterministic, replayable — no wall-clock timing), the ADR-0035
  quarantine, and the vacuity trap: a falsifier that can never fire
  is decoration (ADR-0024's own Negative consequence). A slot machine
  whose two orders differ by construction in SOME counter is not
  measuring the preference unless the counters that carry RESOLUTION
  COST (repairs, surprise, breakdowns, uptakes) can differ — and can
  also NOT differ (the battery must include a profile where they
  measure equal, or it is rigged).
- **The lineages.** The external instrument is CA's 1977 repair
  organization (the opportunity space, the self/other skewing, the
  positional — not motivational — reading of "preference"; verified
  full-text by the web excavation's W1 and §9 reading list). The
  internal lineages: ADR-0035's uptake protocol (CONTESTED as the
  derived breakdown state, repair as the re-offer move — the
  surface this ADR orders; the protocol's own formalization
  lineage is the speech-act line the same excavation registered:
  Searle's counts-as as uptake-as-derived-state, W5), the
  CNV_POLICY_TURN/EAGER policy-pair precedent (a degenerate mode
  kept public and measured — this ADR's mirror order is the same
  pattern), ADR-0037's counters-and-ladders measurement discipline
  (claims converted to counted asserts), and ADR-0040's Decision 5
  layer mapping (T-W1 as the queue's first protocol-layer arm —
  the conversation as coordination protocol, the layer this ADR
  arms).
- **The forces.** CA's preference could be a hardcoded law (self
  repairs, period) — cheaper to hold, unfalsifiable in-instrument;
  or a policy pair with a real comparison — costlier, measurable.
  The grounds could be symmetric (any claim by anyone) — simpler,
  but then the two orders are mirror scripts and every difference
  is authored by the test, not measured by the kernel (the vacuity
  trap's second face). The 1977 warning pulls the implementation
  toward sequence structure (slots, deferrals) and away from
  politeness weights (a numeric preference score — rejected on the
  source's own terms).

## Decision

1. `conv/` (v0.3.0-conv) gains **the party notion**: the uptake
   protocol's moves become someone's moves — `cnv_utter_as(c,
   topic, party, claimed)` records the utterer as the claim's
   OFFERER (the "self" of any repair that claim will need);
   `cnv_repair_as(c, topic, party, new_claim)` attempts a repair AS
   a party. The pre-0041 forms stay untouched wrappers:
   `cnv_utter` is party A, and `cnv_repair` is the offerer's own
   move (the self-repair) whatever the offerer's party — never
   deferred under the default order, so every pre-0041 script
   passes unmodified (the compatibility proof, the ADR-0037
   pattern).
2. **The repair-order policy pair** (the registered
   CNV_POLICY_EAGER-style pair): `CNV_REPAIR_SELF_FIRST` (the
   default — the 1977 preference as the kernel's standing default,
   never a law) and `CNV_REPAIR_OTHER_FIRST` (the mirror, kept
   public and measured — the degenerate-case precedent). On a
   contested uptake, the fresh contested state's repair slot goes to
   the policy-preferred party, SNAPSHOT at mismatch (a mid-state
   policy switch does not move an open slot; the next contested
   state reads the new policy). A repair attempt by any other party
   is DEFERRED once — `CNV_ERR`, counted in `repair_deferrals` and
   the topic's `deferrals` — and the deferral PASSES the slot: the
   same contested state's next attempt by anyone is accepted. The
   preference is ordered, never a deadlock; a re-contest (a
   repaired claim failing its uptake again) is a NEW trouble with a
   fresh slot.
3. **The grounds are role-asymmetric** (the load-bearing design
   choice, CA-faithful: initiation and repair content are separate
   role dimensions): a SELF-repair (the contested claim's offerer)
   carries ANY new claim — the offerer's grounds are their intent;
   an OTHER-repair is accepted only with the other's last
   DEMONSTRATED value (`other_repair_rejects` otherwise) — the
   non-offerer's only grounds are their evidence. On acceptance the
   repairing party becomes the new claim's offerer (the roles
   rotate). This is what makes the two orders resolve the same
   trouble at genuinely different costs instead of as mirror
   scripts.
4. **The counters are the measurement surface**: the global
   `repair_deferrals` (the preference's whole measurable price) and
   `other_repair_rejects` (the grounds' bite), plus the per-topic
   `deferrals` — alongside the unchanged teach-back ledger. Integer,
   deterministic, replayable.
5. **The repair suite is the falsifier battery**
   (`conv/tests/test_cnv_repair.c`, Q–U, 10 tests): the slot machine
   (Q), the bounded preference and its reset (R), the grounds and
   the compatibility proof (S), the T battery — the same troubles
   under both orders, measured — and the ledger plus the substrate
   check (U: the party storm never touches values, the log, or the
   work counters; the epoch suite re-fires unmodified).
6. **Quarantine unchanged**, and the T-W5 substrate undisturbed:
   nothing in `conv/` links or enters the root build; the epoch
   journals, the work counters, and their suite are untouched (the
   9/9 pre-0041 tests pass unmodified on the extended kernel — the
   standing falsifier re-fired and did not fire, per the family
   interrogation's §8 track (a)).

## Essence Check

### Q1. Which essence axis does this decision affect?

The semantic interface, at the instrument level only: what a
protocol move's permission structure is (who may repair when), and
what a "measured" difference between repair orders means inside a
zero-dependency instrument (counted moves, not timings). No shipping
axis changes.

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions (cognitive bandwidth reduced):** the CA preference
arrives as a named policy pair with counted prices instead of a
1977 paper the reader must re-derive; the repair-order debate
(four passes of it in the research records) becomes a table readout
(repairs/surprise/breakdowns/uptakes/deferrals per order per
trouble profile); the deadlock question is closed structurally (one
deferral passes the slot — no protocol state can trap).

**Increases (cognitive bandwidth added):** the protocol now has
parties, slots, and two grounds regimes (intent vs evidence) — one
more layer to read before predicting a move's acceptance; the
grounds constraint is a design commitment a caller must know.

**Net assessment:** Compresses.

### Q3. Is there a gap between the claim and the implementation?

Claim = Implementation: the registered falsifier's two clauses are
the suite's asserts — the policy pair exists (Q/R), and the
contested-state resolution difference is MEASURED (T): equal
resolution cost on self-correctable troubles with the deferral's
location flipped (T1 a/b), a measured price on disagreements
(T2: +1 repair, +1 breakdown, +1 uptake, +3 surprise under
self-first, both orders paying exactly one deferral). The battery
includes the profile where the orders do NOT differ in resolution
cost — it is not rigged.

### Q4. What is the cost, and who can verify it?

- **Cost:** six more fields per topic word and two more world
  counters; one more suite (~500 lines at instrument grade); a
  caller who wants other-repair must carry the demonstrated value
  (the grounds constraint closes a move class).
- **Who can verify:** anyone with a C17 compiler — `make` in
  `conv/` reproduces all four suites (43/43 at this landing, under
  `-Wall -Wextra -Wpedantic -Werror` and again under `-Wconversion
  -Wsign-conversion -Wshadow -Werror`).
- **Verification scenario:** T2 — the same disagreement script run
  under both orders: the counters print the persistence cycle's
  price (+3 surprise, +1 repair, +1 breakdown, +1 uptake) that the
  self slot admits and the other slot's single deferral blocks.

### Q5. What are the counterexamples?

- The attentive-other profile (T1a): the orders do NOT differ in
  resolution cost — only in which move-class pays the single
  deferral. On self-correctable troubles the preference is a
  deferral-location choice, not a resolution gain.
- The roles ROTATE on other-repair acceptance (the repairing party
  becomes the new offerer): a re-contest's "self" is the other
  party — a two-contest cycle reads as role-swapped from the
  original. CA-faithful, but a reader tracking "the offerer" must
  track the rotation.
- The uptake's party is not recorded (the demonstration is recorded,
  its author is not): the policy never reads it, but a transcript
  consumer cannot tell who demonstrated. Named, not modeled.

**Scope statement:** This decision applies to `conv/`'s uptake
protocol and its measurement surface. It does NOT apply to the
shipping engine, any claim about human conversational behavior
(the kernel measures what machine-mediated talk does with the
order, not what people do), or any wall-clock latency claim.

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged — the append-only instant log remains the system of
record; the slot/grounds state is per-topic protocol state in the
world struct, never a second source of truth.

### P2. Who owns control flow?

Unchanged — the kernel's turn cycle still owns propagation; the
repair order is protocol-side move ordering, not control flow (the
two loops stay decoupled, L1's answer stands).

### P3. What is the unit of composition?

Unchanged — the word; parties are protocol roles over words, not a
new unit.

### P4. How is time modeled?

Unchanged — turns as epochs; a re-contest is a fresh protocol
trouble, not a new time quantum.

### P5. Who may change what?

REFINED — the contested CLAIM (protocol state) may be re-offered by
the slot owner first: the repair move is now permission-ordered per
contested state (the preferred party's attempt accepted, any other
party's attempt deferred once and counted, the slot then open to
anyone) — replacing the party-anonymous default the four paradigm
passes left standing. The topic word's VALUE stays untouched by
protocol moves (ADR-0035's decoupling is part of the refined
default, not a casualty of it).

### P6. How does the system perceive itself?

EXTENDED — the repair-order ledger (deferrals, grounds rejects,
per-topic deferrals) extends the work counters as the protocol
side's self-perception: the kernel counts its own move-permission
events the way it counts its own read/write work (ADR-0037's
pattern, applied to the protocol loop).

### P7. Through what channel does a human perceive change?

Unchanged — the layered family combination (ADR-0040's re-assignment
stands); this ADR arms the coordination-protocol layer rather than
touching any channel.

## Consequences

### Positive

- T-W1's registered falsifier is answered with measurements, not
  taste: the CA preference TRANSFERS to machine-mediated talk as a
  conditional cost structure — on self-correctable troubles the
  order does not change resolution cost (the deferral's location
  flips), on disagreements it measurably does (the persistence
  cycle priced only under self-first) — and the falsifier stays
  live: a future battery profile where the resolution-cost counters
  measure equal EVERYWHERE reduces the transfer to ceremony.
- The protocol layer of the family combination gains its first
  armed instrument: ADR-0040's layer 2 is no longer only re-titled
  shipping surface — it has a measured policy dimension (who may
  repair when) with the 1977 lineage behind it.
- The ADR-0036 ledger gains its first filled entry under the
  ENFORCED regime (this is the first ADR to land after the
  promotion wiring): P5's refinement is the third default-diff in
  the ledger's history (P7 re-assigned, P2 refined, P5 refined) —
  the readable history of paradigm drift has its first three rows.
- The compatibility proof is structural: the pre-0041 protocol
  suite passes byte-identical (the plain moves are self forms,
  never deferred under the default order), which is itself the
  regression evidence a future caller of `cnv_repair` needs.

### Negative

- `conv/` grows a fourth suite and six fields per topic word — more
  instrument to maintain, none of it shipping.
- The grounds constraint closes a move class (an other-repair with
  any claim except the demonstrated value): legitimate uses of a
  non-offerer proposing novel content must go through the slot pass
  AND carry the evidence — a real cost if the corpus's contested
  classes ever need "the other proposes something new" (Refutation
  Criteria 4 watches this).
- Two more counters to keep coherent with the existing ledger (U1
  pins the arithmetic; a fifth failure mode for future edits).

### Neutral

- The mirror order (OTHER_FIRST) is kept public and measured — the
  degenerate-case containment pattern (EAGER, `cnv_value_at_scan`)
  applied to the protocol: the dispreferred order is
  representable, so the preference's claims always carry their own
  vacuity guard.
- The roles rotate on other-repair acceptance (the repairer becomes
  the offerer) — CA's own role dimensions (initiation vs
  completion), made explicit.

## Refutation Criteria

This decision is wrong if any of the following is demonstrated:

1. **The falsifier fires — the transfer is ceremony.** A battery
   profile set (this suite's T battery or a successor's extension)
   where the resolution-cost counters (repairs, surprise,
   breakdowns, uptakes) measure EQUAL across both orders on EVERY
   profile — the deferral counter excluded, since it differs by
   construction (it is the preference's own instrument, not
   resolution cost). Observable: the measured tuples; the successor
   must cite the profiles. If the deferral is the only difference
   the order ever makes, the CA preference does not transfer and
   this policy pair is a two-name no-op.
2. **The slot machine deadlocks.** A contested state no legal move
   sequence can exit — observable: R's asserts fail (the one-
   deferral pass is the structural guarantee; a successor finding
   a trapped sequence must cite it).
3. **The compatibility proof breaks.** A pre-0041 protocol script
   (plain `cnv_utter` / `cnv_uptake` / `cnv_repair`, default
   order) fails — observable: S2 and the unmodified protocol suite.
4. **The grounds constraint blocks needed resolutions.** A corpus
   or instrument scenario whose resolution genuinely requires a
   non-offerer proposing a value other than their last
   demonstration — the constraint is too strong and must be
   re-cut (possibly per-trouble-type). Observable: the scenario
   itself, runnable in `conv/`; the successor must cite it.

## Regression Clause

If a successor supersedes this ADR: the MEASURED-conditional form
survives as a theorem of the successor (a successor may not return
to unmeasured claims about repair order — either direction —
without citing the battery evidence); the bounded deferral
survives (the preference may never become an exclusive slot again —
a successor reintroducing unbounded deferrals must cite the trapped
sequence that motivated it); the mirror order stays representable
and public (never silently deleted — any successor preference
claim carries its own vacuity guard, the EAGER precedent); and the
compatibility wrappers survive (the plain moves are the offerer's
moves, whatever parties are). What may not return is the
party-anonymous repair: a successor that wants it back must name
what the parties were for.

## Alternatives Considered

### Alternative 1: the CA preference as hardcoded law (self-repair only)

- What: no policy pair — CONTESTED repairs are the offerer's, full
  stop; the 1977 preference is the kernel's constitution.
- Why rejected: the registered falsifier needs the COMPARISON — a
  law cannot be falsified in-instrument (the vacuity trap), and the
  deadlock case (the offerer never repairs) has no exit. CA's own
  "preference" is a skewing over an opportunity space, not a
  prohibition — the source itself argues against the law form.

### Alternative 2: unbounded self slots (the preference as exclusivity)

- What: the preferred party's slot never passes; the non-offerer
  may never repair.
- Why rejected: an offerer who never repairs traps the topic in
  CONTESTED forever — the kernel's contested states must all be
  resolvable by some legal sequence, or the protocol's theorems
  stop being about a conversation and start being about a lock.
  One deferral is the minimal bound that keeps the preference
  real and the machine total.

### Alternative 3: symmetric grounds (any claim by any party)

- What: keep the slot machine, drop the evidence constraint — an
  other-repair may carry any value.
- Why rejected: with symmetric grounds the two orders are mirror
  scripts — every resolution difference is authored by the test
  caller, not measured by the kernel, and the battery measures
  nothing (the vacuity trap's second face). The grounds asymmetry
  (intent vs evidence) is what makes "who repairs first" carry
  cost: the offerer can propose what they meant; the other can
  only re-offer what they showed. It is a design commitment, and
  Refutation Criteria 4 owns its expiry.

### Alternative 4: no landing (defer T-W1 until the corpus needs it)

- What: register nothing in `conv/`; wait for a corpus pattern that
  needs repair ordering.
- Why rejected: the queue's continuation order is the layer
  mapping (ADR-0040's Decision 5, the family interrogation's §8
  table) — T-W1 is its first protocol-layer arm, and the arm is
  cheap: the falsifier battery is 10 tests on an instrument that
  already exists. Deferring keeps the layer un-armed while the
  combination's claims about it (C2/C6) remain untested reading.

## CAVEATS

- This decision does NOT claim the CA preference is "right" for the
  repo — the battery's own reading is CONDITIONAL (it pays on
  self-correctable troubles, costs on persistent disagreements);
  the default (SELF_FIRST) is the 1977 skewing's standing default,
  switchable per world, and the ADR would survive the corpus
  later preferring the mirror.
- The deferral budget is ONE attempt per contested state — the
  bounded instrument-scale form, not CA's full opportunity space
  (same turn, transition space, next turn, third turn). A
  multi-slot ladder is a successor instrument with its own
  falsifier; this one prices the preference's first-order effect.
- "Preference" is implemented as sequence structure (slots,
  deferrals, counters) — never as a numeric politeness weight; the
  1977 paper's own warning, honored at the design level.
- The uptake's party is not recorded: the demonstration is
  protocol-load-bearing, its author is not. A transcript consumer
  needing authorship must wrap the moves themselves.
- The measured claims are about the KERNEL's move economics, not
  about human conversational behavior — transferring the findings
  to people is the CA literature's business, not this ADR's.

## Known issues

- The mid-state policy switch is snapshot-guarded and tested (R1),
  but the switch itself has no dedicated counter — a transcript
  consumer cannot tell a policy was switched mid-conversation;
  accepted at instrument scale (the policy is per-world
  configuration, not a protocol event).
- The grounds rejection is counted globally
  (`other_repair_rejects`) but not per topic — the per-topic
  surface has deferrals only. Accepted: the reject is a caller
  error class, not a protocol cost (the deferral is the cost).
- Two contested cycles on the same topic rotate the roles (the
  other-repairer becomes the offerer) — correct by design, but a
  reader expecting stable party roles across a topic's lifetime
  will misread the second cycle's slot owner.

## HISTORY

- 2026-12-06: Proposed. The kernel (v0.3.0-conv), the repair suite
  (10/10), and the falsifier battery land together (changelog
  [Unreleased]); the epoch suite re-fires unmodified (T-W5's
  standing falsifier, track (a)) and ADR-0036's promotion wiring
  (track (c)) landed in the same window — this is the first ADR
  under the enforced paradigm-check regime.

## References

- Code: `conv/include/planex/cnv.h` (the party and repair-order
  enums, the slot and grounds state, the counters, version
  0.3.0-conv), `conv/src/cnv_core.c` (the snapshot at mismatch,
  the slot machine, the grounds check, the compatibility wrappers),
  `conv/tests/test_cnv_repair.c` (Q–U, 10 tests — the falsifier
  battery), `conv/Makefile` (the fourth suite)
- Research records: [2026-12-06 web excavation](../../research/2026-12-06-paradigm-web-excavation.md) §7 (T-W1's registration and its falsifier) and §3 W1 (the 1977 find: the
  opportunity space, the skewing, the positional warning), [2026-12-06 family interrogation](../../research/2026-12-06-paradigm-family-interrogation.md) §8 (the layer mapping that
  orders T-W1 first — the protocol-layer arm)
- Related ADRs: [ADR-0035](../accepted/ADR-0035-conversation-kernel-spike.md) (the
  instrument this extends; the derived-CONTESTED property this ADR
  orders; the quarantine that stands), [ADR-0037](ADR-0037-epoch-journal-tw5.md) (the counters-and-ladders
  measurement discipline this ADR follows; the substrate this ADR
  leaves undisturbed), [ADR-0036](../validated/ADR-0036-paradigm-check-template.md) (the enforced paradigm-check regime
  this ADR is the first to land under; P5's refinement is the
  ledger's third default-diff), [ADR-0040](ADR-0040-family-combination-paradigm-stance.md) (the family combination whose
  protocol layer this ADR arms; the layer mapping that ordered it)
- External: Schegloff, Jefferson & Sacks, "The Preference for
  Self-Correction in the Organization of Repair in Conversation,"
  Language 53(2), 1977 [full text — conversationanalysis.org, per
  the web excavation's §9 verification ledger]
