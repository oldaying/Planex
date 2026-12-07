<!--
Document freshness — every ADR carries this metadata block (research basis:
Software Engineering at Google Ch. 10 "Documentation", the freshness:{owner,
reviewed} pattern). CI (planned: see doc-organization.md Part IX, Principle 13)
flags ADRs whose reviewed: date is older than 12 months for re-review.
-->
<!--
freshness: { owner: "oldaying", reviewed: "2026-12-07" }
-->

# ADR-0043: The session-typed uptake protocol — the kernel's law re-expressed as a type, classic duality measured against it (the T-W3 landing in conv/)

> Filed under `decisions/proposed/` per the lifecycle. Essence Check
> and Paradigm Check included: this decision registers an
> instrument extension inside `conv/` (ADR-0035's quarantine
> discipline unchanged — not wired into the root build or CI), and
> it is the THIRD ADR under the enforced paradigm-check regime
> (ADR-0036's promotion wiring). The registration behind it is the
> [2026-12-06 web excavation](../../research/2026-12-06-paradigm-web-excavation.md) §7's
> **T-W3** (session types; arms C3), armed as the third
> protocol-layer item of the layer mapping ADR-0040's Decision 5
> registered (the family interrogation's §8 continuation table).

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-07

## When to use this decision

This decision applies to `conv/`'s session layer (the script alphabet
and the typed step, the two type configurations and the branch table,
the checker, the runner, the rejection vocabulary), its falsifier
battery (`conv/tests/test_cnv_session.c`, the session suite), and
the canonical-type reading of the uptake protocol. Anyone evaluating
the T-W series, the claim that the uptake protocol is (or is not) a
session-typed automaton, what classic Honda duality can and cannot
type of this kernel, or what the family combination's protocol layer
(ADR-0040's layer 2) is armed with applies this ADR.

## When NOT to use this decision

This decision does NOT govern the shipping API or any protocol
outside `conv/` (the quarantine stands: nothing here links, includes,
or depends on shipping sources, and nothing enters the root build or
CI), does NOT change the kernel core — `cnv.h` / `cnv_core.c` are
untouched by this landing (v0.4.0's surface is what v0.5.0 runs; the
compatibility proof at its strongest form: zero kernel changes, the
five pre-0043 suites re-fire byte-identical), does NOT claim classic
session duality types this protocol (it does not — four named
kernel-legal classes break it, measured in the AC battery; the
canonical type is the beyond-duality reading), and does NOT govern
T-W4–T-W7 (each is its own registered next step; this ADR lands
T-W3 only, per the web excavation's and the family interrogation's
own terms).

## Status

Proposed

## Context

- **The registered defect.** The web excavation's W2 find (Honda
  1993, CONCUR; Honda, Kubo & Vasconcelos, ESOP 1998; verified via
  the current survey literature — the excavation's §9 reading list):
  "Session types are used to ensure desirable properties in
  concurrent and distributed systems, i.e. absence of communication
  errors or deadlocks, and protocol conformance," with primitives
  "send operations (!), receive operations (?), branches (&),
  selections (⊕), recursion (rec) and termination (end)," the two
  endpoints typed as duals of each other. The landing prediction:
  "the uptake protocol is an untyped session today — OFFER is a
  branch (&), UPTAKE is the dual selection (⊕), and the kernel's
  state machine is the type signature of the two parties'
  obligations." The registered falsifiable next step **T-W3**:
  "Type the uptake protocol — OFFER as branch (&), UPTAKE as the
  dual selection (⊕) — with a negative-case type-check suite.
  Falsifier: a legal protocol the types reject, or an illegal one
  they accept." The registered tension, which this landing had to
  face rather than paper over: "repair is sanctioned protocol
  deviation, and classic duality has no slot for it; the
  multiparty/beyond-duality extensions (and the session-actors
  bridge, Yoshida & Neykova 2017) are the live research line."
- **The constraint.** The zero-dependency discipline (integer-only,
  deterministic, replayable), the ADR-0035 quarantine, and the
  circularity trap: a checker that validates scripts by CALLING the
  kernel proves nothing (the mirror reading the original — a tautology
  wearing a type's clothes). For the falsifier to mean anything, the
  type layer must be an INDEPENDENT implementation of the law,
  meeting the kernel only in the battery's asserts — the epoch
  suite's cross-validation pattern (journal vs scan, two read paths,
  agreeing) applied to the protocol law itself. And the vacuity
  trap's local form: a checker with no negative cases accepts
  everything and checks nothing.
- **The lineages.** The external instrument is the session-types
  line (Honda 1993; Honda, Kubo & Vasconcelos 1998; the
  beyond-duality/multiparty line the excavation registered as the
  live research direction) — the process-calculi tradition's
  typed-protocol instrument: the CSP and π-calculus line's answer
  to protocol conformance, whose founding paper appeared at
  CONCUR, that tradition's own conference (the lineage the
  registry holds through the CSP row, Hoare 1985). The internal
  lineages: ADR-0035's uptake
  protocol (the automaton being typed), ADR-0041's parties, slot
  machine, and role-asymmetric grounds (the permission structure the
  type must mirror — including the deferral, a PRICED reject whose
  state advance the mirror must carry), ADR-0042's typed offers (the
  validity axis — a RIGHTNESS contest removes the repair branch at
  the type level; the open vocabulary — only the named RIGHTNESS
  removes anything), ADR-0037's two-implementation cross-validation
  discipline, the CNV_POLICY_EAGER degenerate-case precedent (the
  STRICT_DUAL configuration is kept public and measured — the
  disfavored reading is representable, so its rejection claims
  always carry their own guard), and ADR-0040's Decision 5 layer
  mapping (T-W3 as the queue's third protocol-layer arm).
- **The forces.** The law could be typed as a hardcoded state
  machine (cheap, unreviewable — a switch statement is not a type);
  or as a mirror that calls the kernel (honest about the law, but
  circular as evidence); or as an independent derivation from the
  TYPE side (the kernel's law re-expressed, then cross-validated).
  The duality question could be ducked (type only the canonical
  law, never say what strict duality would reject); or measured
  (keep both readings, count the divergence). The value layer
  (grounds, sincerity binding, uptake arithmetic) could be pulled
  into the types (more checking, wrong discipline — session types
  type-check communication structure, not data); or bounded
  (two layers, named reasons, each instrument owning its own
  legality).

## Decision

1. `conv/` (v0.5.0-conv) gains **the session layer** —
   `cnv_session.h` / `cnv_session.c`, a translation unit that NEVER
   reads the kernel's state: the checker (an independent
   implementation of the protocol law, derived from the type side)
   and the runner (the value layer's driver, calling the kernel's
   public moves and classifying rejects from the kernel's own
   counters). The kernel core is UNCHANGED from v0.4.0 — this is the
   compatibility proof at its strongest form: not "old scripts still
   pass," but "no kernel change at all."
2. **The script alphabet and the typed step**: five moves (UTTER /
   AGREE / CONTEST / REPAIR / WITHDRAW — the kernel's own protocol
   surface, closed by it: a sixth kernel move forces a type
   revision), carried as data (`cnv_sstep`). The TYPE layer reads
   move, party, topic, and claim; the VALUE layer (claimed /
   demonstrated payloads) is read only by the runner — the two-layer
   discipline made visible in the rejection vocabulary itself: two
   reason codes (`GROUNDS`, `LABEL`) exist that only the runner can
   produce.
3. **Two readings of one protocol, both public** (the EAGER
   precedent, applied to the type level):
   `CNV_SES_CANONICAL` — the kernel's law AS IT STANDS, typed (the
   beyond-duality reading: the party-blind uptake and withdraw as
   shared branches, the contested reset, the role-rotating repair);
   and `CNV_SES_STRICT_DUAL` — classic Honda duality (uptake is the
   taker's selection, withdraw the offerer's move, no reset, no
   role-swap repair), a RESEARCH LINE kept public and measured. The
   AC battery measures the divergence: EXACTLY FOUR classes are
   kernel-legal, canonical-typed, and strict-rejected — D1 the
   offerer's self-answer, D2 the non-offerer's retraction, D3 the
   contested reset, D4 the role-swapping repair — 40 cells in the
   branch-table census (12 + 12 + 12 + 4), no fifth class (an
   assert enforces the "no fifth class" claim itself). Classic
   duality alone cannot type this kernel: that is a FINDING of this
   landing, the registered tension made countable, not a defect of
   the sources.
4. **The typed offer's type-level bite**: a RIGHTNESS contest's
   repair branch is not offered to ANYONE (an inappropriate act is
   retracted, not re-valued — ADR-0042's matched resources, now
   checkable BEFORE the run); the open vocabulary carries into the
   type layer unchanged (only the named RIGHTNESS removes a branch;
   every unnamed claim behaves permissively as the truth regime —
   the kernel's own dispatch rule, mirrored).
5. **The two-layer boundary, held by construction**: the type layer
   checks SEQUENCING (who may move when — including the ADR-0041
   slot mirror and the deferral's priced state advance: the
   session, like the kernel, passes the slot on a counted reject);
   the value layer stays the kernel's run-time arithmetic (the
   uptake's demonstrated-vs-claimed, the grounds, the sincerity
   binding, the AGREE/CONTEST labels). The checker is structurally
   silent exactly where the kernel's value checks bite — AE names
   the boundary with runnable cases on both sides.
6. **The session suite is the falsifier battery**
   (`conv/tests/test_cnv_session.c`, AA–AF, 32 tests): AA the
   canonical lifecycle (check, run, and STATE-BY-STATE
   cross-validation — the checker's session state equals the
   kernel's own protocol state after every legal step); AB the
   negative battery (every sequencing-illegal script rejected by
   the type AND the kernel at the SAME index with the SAME
   reason); AC the strict-dual divergence battery (the four
   classes, each kernel-green and strict-rejected, plus the
   census); AD the duality invariant (the strict branches are
   role-exclusive; no dead state in either reading — the
   deadlock-freedom echo of ADR-0041's refutation 2); AE the
   value-layer boundary; AF the substrate storm (25 steps over
   three topics: values, log, work counters, turn clock all
   untouched — ADR-0040's Decision 5) and the checker's
   determinism.
7. **Quarantine unchanged**, and the five pre-0043 suites re-fire
   byte-identical (the kernel is untouched — the standing falsifier,
   track (a), at its strongest).

## Essence Check

### Q1. Which essence axis does this decision affect?

None at the shipping level and none at the kernel-core level — the
seven abstractions, the public API, and `cnv.h` itself are untouched.
At the instrument level only: what a protocol script's permission
structure means (which move classes are offered to whom in which
state), and what "statically rejected" means for a conversation
flow (a reject names an index and a reason, before any move runs).

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions (cognitive bandwidth reduced):** the protocol's
sequencing law — previously re-derivable only by reading
`cnv_core.c`'s protocol section plus three ADRs — is now one type
expression (the header's canonical form), one branch table
(`cnv_session_offered`), and one rejection vocabulary (ten codes,
each nameable in an assert); the classic-duality question ("is this
protocol session-typed?") gets a measured answer instead of a
literature opinion (four named classes, counted cells); incoherent
flows fail BEFORE running, with the offending step's index.

**Increases (cognitive bandwidth added):** two configurations where
one might have sufficed (the reader must know CANONICAL is the law
and STRICT_DUAL is the research line); the two-layer boundary must
be understood before reading the battery (a GROUNDS reject is not
a type reject); the protocol law now lives in TWO homes (kernel and
mirror), and every future protocol change must update both.

**Net assessment:** Compresses.

### Q3. Is there a gap between the claim and the implementation?

Claim = Implementation: the registered falsifier's two clauses are
the battery's asserts — no legal protocol the canonical type
rejects (AA + AC's "no fifth class"), no illegal one it accepts
(AB, index-for-index, reason-for-reason), with the cross-validation
(AA: two independent implementations agreeing state-by-state) and
the census (AC: exactly 40 divergence cells, partitioned into the
four named classes) as the standing pins. The negative battery is
real: eight distinct reject classes, each scripted.

### Q4. What is the cost, and who can verify it?

- **Cost:** one new translation unit and header (the session layer,
  ~330 + ~250 lines), a sixth suite (~1,000 lines at instrument
  grade), and the two-homes maintenance coupling (every future
  protocol change in the kernel must revise the mirror in the same
  landing, or the cross-validation breaks — which is the point, but
  it is a real cost).
- **Who can verify:** anyone with a C17 compiler — `make` in
  `conv/` reproduces all six suites (92/92 at this landing, under
  `-Werror` and again under `-Wconversion -Wsign-conversion
  -Wshadow -Werror`).
- **Verification scenario:** AC1 — a script in which the offerer
  answers their own offer: the canonical type accepts it, the
  kernel runs it green, and the strict-dual type rejects it at the
  self-answer step with `DUALITY` — one script, three observations,
  the whole story of this ADR in a single assert block.

### Q5. What are the counterexamples?

- The four divergence classes themselves: kernel-legal flows the
  classic reading rejects (D1–D4) — each is a counterexample to
  "this protocol is classically session-typed," and each is kept
  runnable rather than hidden.
- The crossed configuration: STRICT_DUAL under the OTHER_FIRST
  repair order has NO jointly-acceptable first repair (the classic
  reading demands the offerer, the slot demands the other) — named
  in CAVEATS, never scripted; the strict battery pins SELF_FIRST.
- The value-layer boundary: a grounds-violating other-repair is
  accepted by the checker and rejected by the kernel — not a bug
  but the declared scope of a sequencing type (AE's runnable
  boundary cases).

**Scope statement:** This decision applies to `conv/`'s session
layer and its battery. It does NOT apply to the shipping engine,
any claim that general session-type theory is implemented here
(a full type language is not built — the protocol's own fixed form
is typed; see Alternative 3), or any claim about human
conversational behavior.

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged — the append-only instant log remains the system of
record. The session checker holds a VIEW (its own per-topic mirror
state), which is never a second source of truth: it is
cross-validated against the kernel's own protocol state after every
battery step and owns no persistence, no log, and no clock.

### P2. Who owns control flow?

Unchanged — the kernel's turn cycle still owns propagation, and the
protocol moves still own their own law. The session layer never
runs anything: checking is not control flow (the runner drives the
kernel's existing public moves; no new execution path exists).

### P3. What is the unit of composition?

Unchanged — the word. Scripts are DATA over words (an array of
typed steps), not a new unit of composition; the session layer
adds a view, not a component.

### P4. How is time modeled?

Unchanged — turns as epochs. The session layer never reads the
clock: a script's steps are ordered by array position, and the
protocol's own time (which offer opened when, which slot is live)
is tracked as protocol state, never as a time quantum.

### P5. Who may change what?

Unchanged — gates + registration; uptake stays derived state with
no setter, and the kernel's own move permissions are untouched.
What this landing adds is a static VIEW of the permission
structure (which move classes are offered to whom in which state,
as a pure function), not a new permission structure — the
canonical type mirrors the law; it does not amend it.

### P6. How does the system perceive itself?

EXTENDED — the protocol's own law becomes machine-checkable DATA:
the branch table (`cnv_session_offered` — the mover-set question
over states, claim types, and parties, answerable without running
anything) joins the mapping table, the ledgers, and the work
counters as the protocol loop's self-perception. The ADR-0036
ledger's fifth default-diff.

### P7. Through what channel does a human perceive change?

Unchanged — the layered family combination (ADR-0040's re-assignment
stands); this ADR arms the coordination-protocol layer rather than
touching any channel.

## Consequences

### Positive

- The registered falsifier is answered with instruments, not
  opinion: the canonical type IS the kernel's law (the
  cross-validation proves the mirroring, state by state), and the
  classic-duality question is answered by MEASUREMENT — exactly
  four kernel-legal classes break the strict reading (40 census
  cells, no fifth class, an assert that enforces the no-fifth
  claim), the registered tension ("repair is sanctioned protocol
  deviation; classic duality has no slot for it") now counting
  what it costs to type this protocol classically.
- The protocol layer of the family combination gains its third
  armed instrument, and the first one that is STATIC: incoherent
  flows are rejected before any move runs, with the offending
  index and a named reason — the excavation's own prediction
  ("incoherent conversation flows become compile-time errors")
  in instrument form.
- ADR-0042's typed offers gain a static face: a rightness
  contest's missing repair branch is now a TYPE fact, checkable
  without running the kernel; the open-vocabulary discipline
  (only the named RIGHTNESS removes a branch) is mirrored, not
  re-decided.
- The protocol law has its first INDEPENDENT implementation —
  two homes agreeing is also two homes constraining each other:
  any future protocol change that forgets the mirror breaks the
  cross-validation loudly (a regression instrument for free).

### Negative

- The two-homes cost, made structural: every future change to the
  protocol's sequencing (a new move, a new slot rule) must revise
  the checker in the same landing or the battery fails — the
  coupling is the design, and it is still a cost.
- The strict-dual configuration is a research line that rejects
  four kernel-legal classes; a reader who mistakes it for the law
  will think the kernel broken. The names (CANONICAL vs
  STRICT_DUAL) carry the distinction; the reading burden is real.
- The value-layer boundary must be taught: a GROUNDS or LABEL
  reject is NOT a type reject, and someone reading only the
  checker will wonder why kernel-rejected scripts type-check
  (AE exists precisely to make that wonder a runnable case).

### Neutral

- The five-move alphabet is closed by the kernel's own surface,
  not by taste — five moves exist today; a sixth forces the type
  revision, which is the falsifier's own future, held as a
  boundary rather than an accident.
- The D3 contested reset (utter on a CONTESTED topic, by either
  party) is now typed as a legal shared branch of the canonical
  reading — the beyond-duality line has one more load-bearing use,
  and the census is where its count lives.

## Refutation Criteria

This decision is wrong if any of the following is demonstrated:

1. **The falsifier's first clause fires.** A kernel-legal script
   (every move accepted by the kernel, payloads valid) that the
   CANONICAL type rejects — beyond the four named classes: a fifth
   divergence class, or any AA/AC battery script mis-typed.
   Observable: the battery's asserts, or a successor's runnable
   counterexample script; the successor must cite it.
2. **The falsifier's second clause fires.** A kernel-rejected
   script the canonical type accepts (a sequencing-illegal flow
   that type-checks). Observable: AB's index-for-index asserts, or
   a successor's runnable script.
3. **The cross-validation breaks.** A legal script prefix after
   which the checker's session state differs from the kernel's own
   protocol state (ground, offerer, validity type). Observable:
   AA's per-step asserts.
4. **The census drifts.** The strict reading's divergence from the
   kernel stops being exactly the four named classes — a protocol
   change that duality-izes a move (or removes one) without the
   type revision. Observable: AC5's exact counts (12 + 12 + 12 +
   4 = 40) and the no-fifth-class assert.

## Regression Clause

If a successor supersedes this ADR: the CANONICAL type must track
the kernel's law (a successor changing the protocol's sequencing
MUST revise the session layer in the same landing — the
cross-validation is the enforcement, and a successor that lets
the mirror drift has already failed this clause); the STRICT_DUAL
configuration stays public and measured (never silently deleted —
any successor duality claim carries its own measured census, the
EAGER precedent); the two-layer boundary survives (a successor
moving value checks into the type layer must name what the types
gained and what the kernel lost); and the four divergence classes
may not silently shrink or grow (the census is re-run, not
re-interpreted). What may not return is the untyped protocol
claim: a successor that wants "the uptake protocol is an untyped
session" back must name what the AA/AB agreement failed to hold.

## Alternatives Considered

### Alternative 1: the kernel as its own checker

- What: validate scripts by driving the kernel move-by-move and
  reading its rejects (a thin wrapper, no second implementation).
- Why rejected: circular — a mirror that reads the original proves
  nothing (the cross-validation's evidentiary value IS the
  independence); the vacuity trap's protocol face. The wrapper
  also cannot answer the duality question at all (there is only
  one law, and it is the kernel's).

### Alternative 2: the strict-dual reading as THE canonical type

- What: type the protocol classically; repair the kernel (bind
  uptake's party, withdraw's party, forbid the reset) until it
  conforms.
- Why rejected: it inverts the evidence relation — the kernel's
  law is the thing being typed (ADR-0035/0041/0042's own decisions,
  each landed with its battery); a type theory that rejects four
  measured-legal move classes is the WRONG type for this protocol,
  and the fix would be a regression of three landed ADRs. The
  canonical type takes the beyond-duality reading exactly where
  the sources' own live research line points.

### Alternative 3: a general type-language parser

- What: the full session-type grammar — a µ-recursion engine, a
  dual() operator over arbitrary type graphs, a parser for type
  expressions.
- Why rejected at instrument scale: the protocol's type IS its
  fixed form (five moves, three states, two roles); a general
  engine is untestable decoration here, and the honest coupling
  is the reverse — the alphabet is closed BY the kernel, and a
  sixth move forces the type revision (which the falsifier
  wants visible, not absorbed). The data-driven surface (the
  step struct, the branch table) keeps the checker reviewable;
  the grammar lives in the header's documentation, where it
  names what is checked rather than executing anything.

### Alternative 4: no landing (defer T-W3 until static checking is needed)

- What: register nothing; wait for a caller that needs
  pre-validated conversation scripts.
- Why rejected: the queue's continuation order is the layer
  mapping (ADR-0040's Decision 5, the family interrogation's §8
  table) — T-W3 is its third protocol-layer arm, and the arm is
  the cheapest in the series: a VIEW over an unchanged kernel
  (zero core changes), with the falsifier battery priced at one
  suite. Deferring leaves the layer's static leg unarmed while
  the combination's C3 claim ("gains TYPES") stays untested
  reading.

## CAVEATS

- This decision does NOT claim general session types are
  implemented — the typed thing is THIS protocol's fixed form (see
  Alternative 3); the theory's general results (type preservation,
  progress theorems for arbitrary types) are cited as lineage, not
  re-proven.
- The checker is a mirror by design: its per-topic state
  duplicates the kernel's protocol state (ground, offerer, claim,
  slot) — the two-homes cost, accepted for the cross-validation's
  evidentiary value; the duplication is asserted against, not
  hidden.
- The value layer owns its own legality: a script can be
  type-legal and runner-rejected (grounds, sincerity binding,
  label mismatch). "Legal" in the four-gate claim means
  sequencing-legal at the kernel; payload legality is
  ADR-0041/0042's own instrumented territory.
- The crossed configuration (STRICT_DUAL under
  CNV_REPAIR_OTHER_FIRST) has no jointly-acceptable first repair:
  the classic reading demands the offerer's re-offer, the slot
  machine hands the first attempt to the other — every fresh
  contested state diverges regardless of mover. Named here, never
  scripted; the strict battery pins SELF_FIRST. A successor
  wanting the crossed class measured must first say what it
  would even mean for the two laws to agree there.
- The uptake's mover is typed but not kernel-recorded
  (ADR-0041's known issue stands): the D1 class exists at the
  type layer precisely because the kernel never recorded the
  mover — the type layer knows MORE than the kernel here, from
  the script's own declaration.
- The census enumerates the three named validity claims; unnamed
  claims (the open vocabulary) are exercised behaviorally in AA,
  not enumerated — the census counts the named space, the
  battery covers the open periphery by the permissive-mirroring
  rule.

## Known issues

- The checker does not model the impasse classification
  (ADR-0042's derived layer): a consumer wanting type + impasse
  must read both instruments. Accepted: the impasse is DERIVED
  from repair history and journals — typing it would duplicate a
  derivation, not a permission.
- The slot state is not kernel-introspectable (`slot_party` /
  `slot_open` have no public getters): the cross-validation at
  the slot level is behavioral (the battery drives deferral
  continuations and asserts acceptance) rather than
  state-equality. A future kernel surface exposing them would let
  AA assert the slot directly; until then the mirror's slot
  state is checked where it bites.
- A multi-slot deferral ladder (ADR-0041's own registered
  future) would need a richer slot mirror — the checker
  implements the ONE-deferral law, and the same successor that
  extends ADR-0041's ladder extends this mirror (the two-homes
  coupling again, working as designed).

## HISTORY

- 2026-12-07: Proposed. The session layer (v0.5.0-conv, kernel
  core unchanged from v0.4.0), the session suite (32/32), and the
  measured divergence census land together (changelog
  [Unreleased]); the five pre-0043 suites re-fire byte-identical
  (13/13 + 11/11 + 9/9 + 10/10 + 17/17 — the standing falsifier,
  track (a), at its strongest: zero kernel changes).

## References

- Code: `conv/include/planex/cnv_session.h` (the script alphabet,
  the typed step, the rejection vocabulary, the two
  configurations, the session state, the canonical type's
  documentation — v0.5.0-conv, the session layer),
  `conv/src/cnv_session.c` (the checker — an independent
  implementation of the law; the runner — the value layer's
  driver, classifying kernel rejects from the kernel's own
  counters; the branch table), `conv/tests/test_cnv_session.c`
  (AA–AF, 32 tests — the falsifier battery),
  `conv/Makefile` (the sixth suite; the session TU)
- Research records: [2026-12-06 web excavation](../../research/2026-12-06-paradigm-web-excavation.md) §7 (T-W3's registration and its
  falsifier) and §3 W2 (the session-types find: the primitives,
  the duality rule, the landing prediction, the registered
  tension), [2026-12-06 family interrogation](../../research/2026-12-06-paradigm-family-interrogation.md) §8 (the layer
  mapping that orders T-W3 third)
- Related ADRs: [ADR-0035](../accepted/ADR-0035-conversation-kernel-spike.md) (the
  uptake protocol this types; the quarantine that stands),
  [ADR-0041](ADR-0041-repair-order-policy-tw1.md) (the parties, the
  slot machine, the grounds the type mirrors — including the
  deferral's priced state advance), [ADR-0042](ADR-0042-breakdown-taxonomy-tw2.md) (the typed offers whose
  rightness branch-removal the type layer inherits; the open
  vocabulary mirrored), [ADR-0037](ADR-0037-epoch-journal-tw5.md) (the
  two-implementation cross-validation discipline this battery
  applies to the protocol law), [ADR-0040](ADR-0040-family-combination-paradigm-stance.md) (the family
  combination whose protocol layer this arms; the layer mapping
  that ordered it), [ADR-0036](../validated/ADR-0036-paradigm-check-template.md) (the enforced paradigm-check regime;
  this ADR's P6 extension is the ledger's fifth default-diff)
- External: Honda, "Types for Dyadic Interaction" (CONCUR 1993);
  Honda, Kubo & Vasconcelos, "A Two-Process Calculus of
  Multiparty Session Types" (ESOP 1998) [per the web excavation's
  §9 verification ledger — the primitives and the duality rule
  verified via Vasconcelos, "Fundamentals of Session Types,"
  *I&C* 217, 2012, and its cited survey literature; the
  Yoshida & Neykova "Multiparty Session Actors" bridge (LMCS 13(1),
  2017) located as the beyond-duality line the excavation
  registered]
