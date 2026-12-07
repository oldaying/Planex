<!--
Document freshness — every ADR carries this metadata block (research basis:
Software Engineering at Google Ch. 10 "Documentation", the freshness:{owner,
reviewed} pattern). CI (planned: see doc-organization.md Part IX, Principle 13)
flags ADRs whose reviewed: date is older than 12 months for re-review.
-->
<!--
freshness: { owner: "oldaying", reviewed: "2026-12-07" }
-->

# ADR-0046: The repair chunk — a resolution folded into the corpus's affordances, as an inspectable record (the T-W6 landing in conv/)

> Filed under `decisions/proposed/` per the lifecycle. Essence Check
> and Paradigm Check included: this decision registers an
> instrument extension inside `conv/` (ADR-0035's quarantine
> discipline unchanged — not wired into the root build or CI), and
> it is the SIXTH ADR under the enforced paradigm-check regime
> (ADR-0036's promotion wiring). The registration behind it is the
> [2026-12-06 web excavation](../../research/2026-12-06-paradigm-web-excavation.md) §7's
> **T-W6** (Soar chunking; arms the corpus), armed as the
> protocol + corpus item of ADR-0040's Decision 5 layer mapping
> (the family interrogation's §8 continuation table).

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-07

## When to use this decision

This decision applies to `conv/`'s chunk layer (the fold rule, the
chunk record, the class-match query, the compiled repair), its
measurement battery (`conv/tests/test_cnv_chunk.c`, the chunk suite),
and the repair-compiles claim (recurring contested classes resolve
with fewer repair turns once prior resolutions are folded into the
corpus's affordances — conditionally, on the world's stationarity).
Anyone evaluating the T-W series, the chunking hypothesis, what a
corpus affordance may look like in a conversation kernel, or what
Soar's inspectability tension means for compiled knowledge applies
this ADR.

## When NOT to use this decision

This decision does NOT govern the shipping API or anything outside
`conv/` (the quarantine stands), does NOT change the kernel core or
the session/ADICO layers (all unchanged — this landing is pure
bookkeeping over the kernel's own queries, so the seven pre-0046
suites re-fire byte-identical), does NOT claim chunks make repair
unconditionally cheaper (the shifted-world profile MEASURES the
cost — the conditional structure is the finding, not a caveat
hiding in a footnote), does NOT implement Soar's chunking (no
substates, no learning mechanism, no automatic compilation — the
fold is an explicit, queryable record and the compiled repair is a
normal move the CALLER chooses), and does NOT govern reallocation
4 (its own registered next step; this ADR lands T-W6 only).

## Status

Proposed

## Context

- **The registered defect.** The web excavation's W3 find (Soar:
  the Users Manual's chapter on procedural-knowledge learning,
  opened full-text): in response to an impasse, the architecture
  creates a substate in which the impasse is resolved; chunking
  compiles the resolution — "in future similar situations, the
  new chunk will fire and create the appropriate results in a
  single step, which eliminates the need to spawn another subgoal"
  — "incrementally converting complex reasoning into
  automatic/reactive processing." The gem the excavation named:
  REPAIR SHOULD COMPILE — the registered falsifiable next step
  **T-W6**: "Repair chunking: do recurring contested classes
  resolve with fewer repair turns once prior resolutions are
  folded into the corpus's affordances? Falsifier: no monotone
  reduction — repair does not compile." And the registered
  tension: "Soar's chunks HIDE the reasoning that produced them; a
  kernel whose audit must replay cannot silently chunk — compiled
  repairs must stay inspectable records, the same way the mapping
  table stays a citable claim."
- **The constraint.** The zero-dependency discipline, the
  ADR-0035 quarantine, and two traps: the vacuity trap (a
  "measurement" whose reduction is authored by the script rather
  than measured needs the control battery and the shifted-world
  profile, or it is rigged — the ADR-0041 T-battery precedent);
  and the hidden-reasoning trap (a chunk that substitutes
  silently for the protocol's own moves is Soar's opacity, not
  an affordance — the compiled repair must be a normal move
  through the kernel's own law, or the audit cannot replay it).
- **The lineages.** The external instrument is Soar's chunking
  (the same manual ADR-0042 already holds for impasse detection —
  the learning half of the same architecture). The internal
  lineages: ADR-0035's protocol and its no-setter discipline (the
  chunk layer must not add state the kernel does not know —
  it is a read-path record with one actuator), ADR-0041's repair
  machinery (the compiled repair moves through the slot and the
  grounds in full), ADR-0042's sticky impasse (the resolution's
  class is readable exactly when the chunk folds — the taxonomy's
  design paying off here), the epoch suite's cross-validation
  discipline (the record's every field cites a kernel query), and
  ADR-0040's layer mapping (T-W6 as the protocol + corpus arm).
- **The forces.** The fold could be automatic (the layer hooks
  into the kernel — but the kernel is quarantined from change and
  the layer must be removable: an explicit observe contract, or
  an invasive one); the compiled repair could bypass the law (a
  fast path that skips the slot/grounds — but then the chunk is
  Soar's opacity wearing this repo's clothes); the measurement
  could be the happy path only (a rigged battery — or the
  control and the shifted world, both measured).

## Decision

1. `conv/` (v0.7.0-conv) gains **the chunk layer** —
   `cnv_chunk.h` / `cnv_chunk.c`: a store of repair chunks, one
   per topic word, where a chunk is an INSPECTABLE RECORD whose
   every field is a kernel query read at fold time (the grounded
   claim's value; the resolved trouble's class, read from the
   sticky impasse; the carried validity type; the committed-turn
   count; the cumulative repair count) — Soar's hidden reasoning
   resolved by structure: nothing is substituted, everything is
   citable.
2. **The fold rule** (`cnv_chunk_observe` / `cnv_chunks_observe_all`,
   the caller's contract: observe after every protocol move): a
   contested claim that grounds by uptake folds — the resolution
   becomes the topic's chunk (the latest resolution wins). The
   non-folds are the rule's own honesty: a fresh uncontested
   agreement (nothing survived a contest), the early retraction,
   the unrepaired exit (a retraction is not a resolution — the
   trouble was taken away, not compiled away), and the contested
   reset utter (D3 — a fresh claim's history restarts; the
   takeover's grounding is no fold). The one nontrivial
   derivation — telling a repair from a reset at the shared
   CONTESTED→OFFERED transition — is read from the kernel's own
   repair counter under the one-move-per-observe contract (the
   tick detector, snapshotted outside the per-topic loop — the
   bug the battery caught on first run: only topic 0 folded; the
   fix is now part of the layer's documented contract).
3. **The compiled repair is a NORMAL move** (`cnv_chunk_repair`):
   the folded value re-offered through `cnv_repair_as` — the
   kernel's law applies in full (the slot defers a non-owner's
   chunked first repair; the grounds reject a stale chunk
   carrying what the other party never demonstrated this contest;
   a rightness contest refuses every re-offer, the chunk's
   included — the affordance never outranks the law). The
   chunk is offered, never enforced (`cnv_chunk_matches`, the
   class-match query, answers the recurrence question the
   repairer asks before trusting it — and its negative is
   honest: a tie is not the folded conflict).
4. **The measurement battery** (`conv/tests/test_cnv_chunk.c`,
   AM–AP, 12 tests) answers the registered falsifier with
   numbers, in both directions:
   - **The monotone reduction** (AO1): the stationary recurring
     trouble, the same offerer model (a stated two-step trial:
     re-offer what they meant, then what the world demonstrated)
     and the same world in both regimes — the unchunked regime
     pays 2 repair turns every recurrence (2, 2, 2); the chunked
     regime pays the trial once and compiles (2, 1, 1). REPAIR
     COMPILES: the falsifier did not fire, and it stays live (a
     future stationary profile that stops reducing breaks the
     assert).
   - **The control** (AO2): a chunk store the offerer never
     consults reduces nothing (2, 2, 2 again) — the reduction
     needs the CONSULTATION, not the store's existence; an
     affordance unused is decoration.
   - **The stale chunk** (AO3): the shifted world (the
     demonstration moved from 8 to 6 under a chunk folded for 8):
     chunk-first pays 3 where the trial alone pays 2 — the
     affordance's value is the world's stationarity, and the
     cost is measured, not hidden; the shifted resolution then
     folds (the refresh), and the next stationary recurrence
     compiles again (1).
   - **The ledger** (AO4): the reduction across every counter —
     repairs 6 vs 4, breakdowns 6 vs 4, surprise 9 vs 7 — the
     whole teach-back economy pays less when the corpus affords
     the compiled repair.
5. **Quarantine unchanged**, the kernel core untouched, and the
   seven pre-0046 suites re-fire byte-identical.

## Essence Check

### Q1. Which essence axis does this decision affect?

None at the shipping or kernel-core level — the chunk layer is
pure bookkeeping over the kernel's own queries. At the instrument
level only: what a corpus affordance looks like in a conversation
kernel (an inspectable record offered as a normal move), and what
"repair compiles" means as a measured, conditional claim rather
than a metaphor.

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions (cognitive bandwidth reduced):** the chunking
hypothesis becomes one battery readout (per-recurrence repair
turns, both regimes, plus the shifted-world cost) instead of a
cognitive-architecture manual; the inspectable-record discipline
gives "compiled knowledge" a checkable form (every field a kernel
query) instead of an opacity debate; the caller deciding whether
to trust a chunk has one query (`cnv_chunk_matches`).

**Increases (cognitive bandwidth added):** the observe contract
(after every move, one move per observe) is a discipline the
caller must keep; the chunk layer is one more reading (fold,
compile, refresh) in the conv/ stack; the measurement's offerer
model is a stated abstraction the reader must accept as the
measurement's own model, not a claim about real offerers.

**Net assessment:** Compresses.

### Q3. Is there a gap between the claim and the implementation?

Claim = Implementation: the registered falsifier is answered in
both directions — the monotone reduction measured (2, 1, 1 vs
2, 2, 2, with the sequence asserts) and its boundary measured
(the stale chunk costs 3 vs 2; the refresh recompiles at 1); the
record's inspectability is asserted field-by-field against the
kernel's own queries (AM1, AN3); and the compiled repair's
lawfulness is asserted where it bites (the slot defers it, the
grounds reject the stale value, rightness refuses it — AN1). The
vacuity guard is the control battery: the reduction is the
CONSULTATION's, not the world's or the store's.

### Q4. What is the cost, and who can verify it?

- **Cost:** one more layer in `conv/` (~190 + ~140 lines), an
  eighth suite (~540 lines), and the observe contract the
  caller keeps (the fold rule is only as good as the observation
  discipline).
- **Who can verify:** anyone with a C17 compiler — `make` in
  `conv/` reproduces all eight suites (124/124 at this landing,
  under `-Werror` and again under `-Wconversion
  -Wsign-conversion -Wshadow -Werror`).
- **Verification scenario:** AO1 — read the two regimes side by
  side: the same world, the same offerer, 2-2-2 versus 2-1-1.
  Then AO3: move the world once, and watch the affordance pay
  for its own staleness — 3 versus 2 — before the refresh
  recompiles it. The whole hypothesis, three numbers.

### Q5. What are the counterexamples?

- The stale chunk is the standing counterexample to "chunking
  helps": the shifted world pays MORE with the chunk than
  without it (3 vs 2) — the affordance's value is the world's
  stationarity, measured as a cost, not assumed away.
- The uncontested agreement and the unrepaired exit never fold:
  a retraction is not a resolution — the corpus compiles what
  was DEMONSTRATED to work, nothing else.
- The class-match query's negative: a tie (the situation shifted
  under the claim) is not the folded conflict — the record says
  so, and the repairer who asks is told.

**Scope statement:** This decision applies to `conv/`'s chunk
layer and its battery. It does NOT apply to the shipping engine,
any claim about human learning (the kernel measures what
machine-mediated talk does with a folded resolution, not what
people do), or any claim that Soar's architecture is implemented
(the chunk is a record and an affordance; no substates, no
automatic firing, no learning loop — the CALLER compiles).

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged in the kernel — the append-only instant log remains
the system of record, and the chunk store is a READ-path
structure derived from the kernel's own state (a mirror in the
epoch-suite's sense, never a second source of truth: deleting
the store loses only affordances, never facts).

### P2. Who owns control flow?

Unchanged — the kernel's turn cycle and the protocol's own move
law stand; the chunk layer executes nothing but the normal
repair move the CALLER chose (the observe contract is a reading
discipline, not a control transfer).

### P3. What is the unit of composition?

Unchanged — the word; the chunk is a per-word record (one per
topic), not a new unit.

### P4. How is time modeled?

Unchanged — turns as epochs; the chunk's turn field CITES the
kernel's clock (the committed-turn count at folding) and never
keeps its own.

### P5. Who may change what?

Unchanged at the kernel — the chunk store is caller-owned
state, written only by the fold rule from the kernel's own
transitions, read by the repairer's own choice; no protocol
permission moved.

### P6. How does the system perceive itself?

EXTENDED — the corpus's affordance surface joins the
self-perception instruments: the kernel already counts its own
moves (ADR-0041/0042's ledgers); the chunk layer now READS those
counters into a record of what resolving the trouble cost and
what grounded it — the repair history as capability, inspectable
(Soar's tension resolved: the compiled knowledge is itself
perceivable). The ADR-0036 ledger's seventh default-diff.

### P7. Through what channel does a human perceive change?

Unchanged — the layered family combination stands; this ADR arms
the protocol + corpus leg, touching no channel.

## Consequences

### Positive

- The registered falsifier is answered with a measured,
  CONDITIONAL claim in the ADR-0041 house shape: repair compiles
  where the world recurs (2, 1, 1 vs 2, 2, 2 — the whole
  teach-back economy pays less: 6/4 repairs, 6/4 breakdowns, 9/7
  surprise), and pays for its own staleness where the world moves
  (3 vs 2, then the refresh at 1) — the hypothesis and its
  boundary in one battery.
- Soar's inspectability tension lands as structure: every chunk
  is a citable record (each field a kernel query), and the
  compiled repair is a normal move through the full law — the
  audit can replay what the affordance did, which silent
  chunking could never offer.
- The corpus affordance now has a concrete form in the
  conversation kernel — the T-W6 arm the layer mapping
  registered, and the pattern future affordances (hints,
  defaults, suggestions) can follow: a record, a query, and a
  lawful move, never a substitution.
- The sticky impasse (ADR-0042) proves its design: the fold
  reads the resolution's class exactly when it needs it — the
  taxonomy's "outlives the state" discipline paying forward.

### Negative

- The observe contract is a real caller discipline (after every
  move, one per observe): a caller who observes selectively can
  misattribute the repair tick at the reset transition — the
  layer documents the contract, the battery keeps it, and the
  failure mode is a missing fold (conservative), but the cost is
  real.
- One more layer and suite in `conv/` (the eight-suite battery
  and its four-layer stack is now its own reading load), and
  the chunk store's per-topic singularity (the latest resolution
  wins) means a topic with alternating troubles keeps
  overwriting — a multi-chunk store is a successor decision
  with its own staleness policy.
- The measurement's offerer model (the stated two-step trial) is
  an abstraction the numbers are conditional on: a different
  offerer model changes the totals, not (the battery's claim)
  the direction of the reduction where the world recurs.

### Neutral

- The fold rule's tick detector (the repair-counter snapshot)
  is the layer's one nontrivial derivation — and its first-run
  bug (only topic 0 folded) is now part of the layer's own
  documented history: the battery caught the bug the same hour
  the layer was written, which is the two-homes discipline
  working.
- The chunk layer is removable without trace: no kernel change,
  no protocol change, no shipping surface — delete the files and
  the conversation loses only the affordances.

## Refutation Criteria

This decision is wrong if any of the following is demonstrated:

1. **The falsifier fires.** A stationary recurring profile where
   the chunked regime's repair turns stop reducing below the
   unchunked's (repair does not compile even where the world
   recurs). Observable: AO1's asserts or a successor's runnable
   profile; the successor must cite it.
2. **A silent chunk.** A compiled repair that bypasses the
   kernel's law (a fast path around the slot, the grounds, or
   the claim-type matching), or a fold the kernel's own state
   cannot replay. Observable: AN1's asserts (the law applies in
   full) and AM1's field-by-field provenance.
3. **The record lies.** A chunk whose fields disagree with the
   kernel's own queries at fold time, or a class-match query
   that answers yes across different trouble classes.
   Observable: AM1/AM3/AN3's asserts.
4. **The reduction is the store's, not the consultation's.** The
   control battery fails — an unconsulted chunk reduces repair
   turns by its own existence (which would mean the measurement
   is rigged somewhere else). Observable: AO2.

## Regression Clause

If a successor supersedes this ADR: the inspectable-record
discipline survives (a successor making chunks silent must name
what the audit lost — Soar's own tension, re-stated); the
compiled repair stays a lawful move (a successor fast path must
re-run the full protocol battery); the measurement's both-sides
shape survives (a successor claiming unconditional reduction
must first explain the shifted-world cost away with a runnable
profile, not a footnote); and the observe contract survives (a
successor relaxing it must handle the reset-transition
misattribution its own way). What may not return is the
unmeasured chunking metaphor: "repair should compile" without
the battery.

## Alternatives Considered

### Alternative 1: automatic chunking inside the kernel

- What: the kernel itself detects resolutions and rewrites its
  own repair path — the chunk fires without a caller.
- Why rejected: the kernel is quarantined from change (the whole
  T-W discipline since ADR-0043 has been views over an unchanged
  core), and automatic firing is Soar's opacity in the exact
  place the audit must replay — the registered tension, not a
  trade to make for elegance. The caller compiles; the corpus
  affords.

### Alternative 2: the multi-chunk store (a class-indexed corpus)

- What: chunks keyed by (topic, class, value-range), keeping a
  history of resolutions per class rather than the latest per
  topic.
- Why rejected at instrument scale: the staleness policy (which
  chunk to offer when the world moves) becomes the instrument's
  whole complexity, and the hypothesis is answerable with the
  one-per-topic form; the multi-chunk store is the successor
  instrument, registered here as a known issue rather than
  built speculatively (the promotion discipline).

### Alternative 3: the measurement as simulation (a statistical
offerer model)

- What: model the offerer population (probabilistic trial
  lengths), measure expected reduction.
- Why rejected: the zero-dependency discipline (integer-only,
  deterministic, replayable) and the vacuity trap — a
  probabilistic model's parameters author the result; the
  deterministic offerer model makes the comparison exact and
  the boundary (the shifted world) a single runnable profile.

### Alternative 4: no landing (defer until the corpus needs it)

- What: register nothing; wait for a real corpus app with
  recurring troubles.
- Why rejected: the layer mapping's picking order (ADR-0040's
  Decision 5 — the protocol + corpus arm), and the falsifier
  needs the instrument to be a falsifier at all: without the
  battery, "repair compiles" is unfalsifiable prose — the
  hypothesis the excavation itself named as the gem.

## CAVEATS

- The chunk's value is the world's stationarity: the shifted
  world pays for the chunk's staleness (3 vs 2, measured), and the
  battery carries that cost as a finding — the affordance helps
  recurring troubles by definition, and nothing else.
- The offerer model is the battery's own stated abstraction
  (the two-step trial); the counts (2, 1, 1) are conditional on
  it — the DIRECTION of the reduction is the claim, not the
  exact numbers.
- The observe contract is load-bearing: a caller observing
  selectively can misattribute the repair tick at the reset
  transition (a missing fold — conservative, but wrong); the
  contract is documented on the function, and the battery keeps
  it after every move.
- The kernel's sticky impasse is readable at fold time BECAUSE
  ADR-0042 designed it that way; a future kernel change to the
  impasse's lifetime changes the fold's class attribution (the
  two-homes discipline again — the battery catches it).
- The Soar lineage is the manual's chunking chapter (the
  learning half), cited at the same verification level as
  ADR-0042's impasse row (full-text, the excavation's §9 ledger);
  no claim about Soar's implementation beyond the quoted
  mechanism is made.

## Known issues

- The store is one chunk per topic (the latest resolution
  wins): a topic with alternating trouble classes overwrites
  its own history — the multi-chunk store with its staleness
  policy is the registered successor instrument.
- The fold's provenance cites CUMULATIVE counters (the topic's
  whole repair history at fold time); the per-trouble cost is
  the caller's delta — the record stays citable, but the
  arithmetic is the reader's.
- The class-match query reads the sticky impasse; a withdrawn
  contested state leaves the old class sticky until the next
  contest — a caller matching against a withdrawn trouble's
  class gets the last contest's answer (correct by design, but
  worth knowing).

## HISTORY

- 2026-12-07: Proposed. The chunk layer (v0.7.0-conv, kernel
  core and session/ADICO layers unchanged), the chunk suite
  (12/12), and the measurement land together (changelog
  [Unreleased]); the seven pre-0046 suites re-fire
  byte-identical (13/13 + 11/11 + 9/9 + 10/10 + 17/17 + 32/32 +
  20/20 — nothing below the chunk layer moved).

## References

- Code: `conv/include/planex/cnv_chunk.h` (the chunk record, the
  store, the observe contract, the class-match query, the
  compiled repair — v0.7.0-conv, the chunk layer),
  `conv/src/cnv_chunk.c` (the fold rule with the tick detector
  and its documented first-run bug, the lawful compiled repair),
  `conv/tests/test_cnv_chunk.c` (AM–AP, 12 tests — the
  measurement battery), `conv/Makefile` (the eighth suite; the
  chunk TU)
- Research records: [2026-12-06 web excavation](../../research/2026-12-06-paradigm-web-excavation.md) §7 (T-W6's registration and its
  falsifier) and §3 W3 (the Soar find: the chunking mechanism
  quoted, the repair-should-compile gem, the inspectability
  tension), [2026-12-06 family interrogation](../../research/2026-12-06-paradigm-family-interrogation.md) §8 (the layer mapping
  that arms T-W6 as the protocol + corpus item)
- Related ADRs: [ADR-0035](../accepted/ADR-0035-conversation-kernel-spike.md) (the
  uptake protocol and no-setter discipline the chunk layer
  mirrors; the quarantine that stands), [ADR-0041](ADR-0041-repair-order-policy-tw1.md) (the repair machinery the
  compiled repair moves through — the slot and the grounds apply
  in full), [ADR-0042](ADR-0042-breakdown-taxonomy-tw2.md) (the
  sticky impasse the fold rule reads; the validity axis the
  record carries), [ADR-0043](ADR-0043-session-types-tw3.md) and [ADR-0044](ADR-0044-institutional-grammar-tw7.md) (the
  protocol law's other views — the chunk layer adds no move and
  no law), [ADR-0037](ADR-0037-epoch-journal-tw5.md) (the
  cross-validation discipline the record's provenance follows),
  [ADR-0040](ADR-0040-family-combination-paradigm-stance.md) (the
  family combination whose protocol + corpus leg this arms),
  [ADR-0036](../validated/ADR-0036-paradigm-check-template.md) (the enforced
  paradigm-check regime; this ADR's P6 extension is the ledger's
  seventh default-diff)
- External: Soar: The Soar Users Manual, ch. "Procedural
  Knowledge Learning" (chunking) [full text, per the web
  excavation's §9 verification ledger — the same manual
  ADR-0042's impasse row holds, its learning half; the
  compilation quotes are the excavation's W3 find]
