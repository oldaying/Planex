<!--
Document freshness — every ADR carries this metadata block (research basis:
Software Engineering at Google Ch. 10 "Documentation", the freshness:{owner,
reviewed} pattern). CI (planned: see doc-organization.md Part IX, Principle 13)
flags ADRs whose reviewed: date is older than 12 months for re-review.
-->
<!--
freshness: { owner: "oldaying", reviewed: "2026-12-06" }
-->

# ADR-0040: The family combination — direct manipulation as the base channel, the conversation as the coordination protocol, delegation uncertainty-gated (the chapter-15 interrogation)

> Filed under `decisions/proposed/` per the lifecycle. Paradigm Check included
> and FILLED — this is the first ADR under the ADR-0036 regime that
> re-assigns a standing default (P7) rather than extending an instrument, so
> the section carries seven answers with two visible default-diffs. The
> research record behind it is the
> [2026-12-06 paradigm family interrogation](../../research/2026-12-06-paradigm-family-interrogation.md)
> — the fifth paradigm pass, the first to import an external selection
> instrument (the HCI canon's criteria, as systematized by the companion
> report *A systematic survey of UI paradigms*, ch. 15) and point it at the task domain's
> intrinsic attributes rather than at the paradigm space.

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-06

## When to use this decision

This decision applies to the paradigm level of the repo's thesis: anyone
interpreting what "the conversation" means as the repo's channel (P7),
anyone designing or judging a goal-level or system-initiated surface (the
delegation layer), anyone deciding whether a system-initiated move is
licensed and under what condition, and anyone continuing the T-W queue or
the impact survey's reallocation queue (the layer mapping is the picking
order). It is the stance a reader is sent to when they ask "is Planex a
conversational UI?" — the answer begins "it is a layered family
combination whose coordination protocol is conversational."

## When NOT to use this decision

This decision does NOT govern code, API surface, suites, or the build —
it moves no source file and adds no symbol. It does not close
[ADR-0009](../accepted/ADR-0009-essence-rederivation-v3.md)'s disposition or the
conditional thesis of
[`abstraction-form.md`](../../concepts/canonical/abstraction-form.md) (both
remain open; the family combination is orthogonal to the
enumerated-categories question). It is not authorization to ship the
delegation layer — layer 3 is a license with a standing release
condition, not a surface. And it does not govern the out-of-domain
families: VR/AR, tangible, ambient are named as task-domain boundaries
(single-user, 2D, zero-dependency), not as verdicts on those families.

## Status

Proposed

## Context

- **The problem.** Four paradigm passes left P7 standing as *the
  conversation* — the single channel through which a human perceives
  change (ADR-0035's thesis sentence; the impact survey's Q7 cell). The
  fifth pass — the [family interrogation](../../research/2026-12-06-paradigm-family-interrogation.md)
  — pointed the HCI canon's own selection criteria (the companion report's
  ch. 15: C1–C8, hard constraints, no weighted averaging) at the task
  domain's five intrinsic attributes, and the single-channel reading died
  at C4: the conversation's feedback is turn-paced and cannot carry the
  frame-budgeted continuous spatial load that IS the domain's dominant
  task. What survived was a layered combination — and nothing in the
  repo wrote down which layer is which.
- **The constraint.** The criteria are hard constraints, so the stance is
  a combination, not a compromise: each layer survives on its own
  criterion (C4 mandates the direct-manipulation base; C2/C5 mandate the
  conversational protocol; C1/C6 license the delegation layer; C3/C8 name
  the metaprogramming substrate), and C7 converts from a criterion into a
  standing release condition on the highest-abstraction layer. The
  repo's own hard constraints bound the combination: NG-1 (no AI) bounds
  the delegation layer to deterministic, typed, replayable forms;
  ADR-0004 and the zero-dependency discipline bound the substrate.
- **The lineages.** The external instrument is the HCI canon's selection
  literature: intent granularity (Maes 1994; Nardi 1993), reversibility
  (Shneiderman 1983), feedback bandwidth (Shneiderman 1983), state
  visibility and common ground (Hutchins/Hollan/Norman 1985; Clark 1996),
  initiative allocation (Horvitz 1999; Lueg et al. 2019), verifiability
  and trust (Shneiderman 2020; Amershi et al. 2019), combination over
  single choice (van Dam 1997; Grudin 1994), and the two-risk check
  (Norman 2010; Amershi et al. 2019; Shneiderman 2020) — citation levels
  per the interrogation's §10 reading list. The internal lineages are the
  repo's own: the channel×form matrix (the base layer's cells), the
  INITIATIVE/SURPRISE ledger (the initiative price), `conv/`'s turn and
  uptake protocol (the coordination layer), the append-only record (the
  medium), and the typed vocabulary (the developer substrate).
- **The forces.** A monolithic thesis sentence ("UI is a conversation") is
  cheaper to hold and teach than a four-layer combination — but the
  interrogation showed it fails the domain's own dominant task at C4,
  and an implicit stance is exactly the frame the next pass re-derives
  (the four-pass loop ADR-0036 was built to make un-derivable silently).
  Authoring cost pulls toward the one-liner; the ADR-0036 ledger exists
  precisely so the pull is visible instead of silent.

## Decision

1. **The repo's paradigm stance is a family combination, not a family.**
   Four layers plus one substrate, each surviving on its own criterion:
   (a) **direct manipulation — the denotation base** (pixels, the
   channel×form cells, incremental reversibility, the frame budget);
   (b) **the conversation — the coordination protocol** above the base
   (the turn with instant coherence; offer → uptake → agree/contest;
   repair as a protocol move); (c) **delegation, uncertainty-gated and
   audit-conditioned — the initiative layer** (goal-expressible moves
   where the system compiles or predicts, priced by the ledger — a
   license, not a surface: see 3); (d) **metaprogramming — the developer
   substrate** (the typed intent vocabulary, graph queries, replay, the
   mapping table); and the substrate under all four: **the append-only
   record** (the log, the epochs, the audit channel — the externalized
   common ground).
2. **P7 is re-assigned** (the default-diff): from *the conversation* as
   the single channel to the layered combination — continuous
   direct-manipulation denotation as the base channel, the conversation
   as the coordination protocol above it, the record as the medium. The
   web excavation's finding ("the conversation survives as protocol, not
   runtime") becomes a default instead of a preference; nothing is
   replaced — the impact survey's no-swap finding is confirmed, the
   layers are re-titled.
3. **The delegation layer carries a standing release condition (C7):** a
   goal-level or system-initiated surface ships only where all three
   hold — the move is visible (an intent value in the audit channel),
   correctable (undo, or uptake/contest), and priced (a ledger debit,
   with the human veto structural). Bounded by NG-1: deterministic,
   typed, replayable delegation — no model-based agency in the dependency
   tree (ADR-0003's own rationale already draws this boundary: the
   non-AI benefits are the justification).
4. **P2 is refined** (the second default-diff): the kernel's turn cycle
   still owns propagation within a turn (unchanged); the initiative to
   OPEN a turn is an explicitly priced design variable — mixed by
   default, gated by inferred uncertainty (the Estimate's confidence),
   debited in the INITIATIVE/SURPRISE ledger — replacing the implicit
   user-always-initiates default the four passes left standing.
5. **The continuation order is the layer mapping.** The T-W queue and the
   impact survey's reallocation queue pick up per the interrogation's
   §8 table: T-W1/T-W2/T-W3/T-W7 arm the protocol layer, T-W4 arms the
   base/protocol boundary, T-W6 arms protocol + corpus, reallocation 4
   (the blackboard agenda above the turn) is the natural next initiative-
   layer reallocation, and T-W5's follow-up validation (ADR-0037's
   standing falsifier + named residuals + the promotion wiring)
   continues undisturbed — the combination does not touch the substrate
   the epoch journals measure.

## Essence Check

### Q1. Which essence axis does this decision affect?

None at the shipping or instrument level — no abstraction, API surface,
or runtime semantics changes; no source file moves. The decision is
thesis-level: it re-titles the channel layer of the stance and sets two
paradigm defaults, which are carried where they belong — the Paradigm
Check below (the two checks' division of labor per ADR-0036's
Alternative 1: the essence questions ask what the decision does to the
abstraction axes; the paradigm questions ask which structural defaults
it sets). See Alternatives Considered.

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged — the append-only instant log remains the system of record;
the epoch journals remain its arrangement (ADR-0037's answer stands),
and the audit channel remains its denotation.

### P2. Who owns control flow?

REFINED — the kernel's turn cycle still owns propagation within a turn
(unchanged); the initiative to OPEN a turn becomes an explicitly priced
design variable: mixed by default, gated by inferred uncertainty,
debited in the INITIATIVE/SURPRISE ledger — replacing the implicit
user-always-initiates default.

### P3. What is the unit of composition?

Unchanged — the word (`conv/`) / the seven typed abstractions (shipping);
the combination adds no unit and removes none.

### P4. How is time modeled?

Unchanged — turns as epochs, per-turn valid-time journals (ADR-0037's
answer stands).

### P5. Who may change what?

Unchanged — gates + registration; uptake stays derived state with no
setter (the human veto is protocol, not preference — Decision 3's
correctable leg).

### P6. How does the system perceive itself?

Unchanged — the mapping table, the suites, and the work counters
(ADR-0037's answer stands).

### P7. Through what channel does a human perceive change?

RE-ASSIGNED — from *the conversation* (the single-channel default the
four paradigm passes left standing) to the layered family combination:
continuous direct-manipulation denotation as the BASE channel (pixels,
the channel×form cells, the frame budget), the conversation as the
COORDINATION PROTOCOL above it (turn + offer → uptake → agree/contest),
the append-only record as the medium, and delegation
uncertainty-gated/audit-conditioned as the licensed layer (not yet a
channel — it ships only under Decision 3's release condition). The
conversation survives as the protocol layer; the single-channel
primitive it replaces is retired.

## Consequences

### Positive

- The thesis gains the layered reading the repo already satisfies:
  nothing is replaced, nothing new must be built to comply — the stance
  matches the as-built tree (channel×form base, `conv/` protocol, log
  substrate, typed vocabulary), so the cost of this ADR is the reading,
  not the rework.
- C4 gives the "protocol, not runtime" refinement its first structural
  reason in four passes: the turn-paced channel cannot carry the
  frame-budgeted spatial load — so the conversation is the coordination
  protocol BY CONSTRAINT, not by taste.
- The delegation debate becomes a gate: C7's three legs (visible,
  correctable, priced) are checkable at review time on any proposed
  surface, converting the 1997 debate's trust argument into a release
  condition with named observables.
- The ADR-0036 ledger gains its first real default-diff (P7) and its
  first refinement (P2): the paradigm-check queue now has history, and
  the next paradigm-level ADR answers against a written stance instead
  of re-deriving one.

### Negative

- One sentence becomes four layers plus a substrate: the stance costs
  newcomers a mapping pass ("is this conversational?" needs the layer
  answer before the one-liner). The When-to-use paragraph is the
  mitigation; the cost is real and stays.
- The initiative layer is a licensed emptiness: Decision 3 authorizes a
  layer with no surface, and a license that never ships is decoration —
  the Known issues carry this as the standing follow-up, and Refutation
  Criteria 3 makes it falsifiable.
- Two more conditions on every goal-level review (C7's legs): review
  load on the rarest class of change, paid so that the rarest class is
  the safest.

### Neutral

- ADR-0035's thesis sentence survives intact as layer 2's description;
  the sentence was never wrong — it was being read as the whole stack.
- The out-of-domain families (VR/AR, tangible, ambient) are now written
  down as domain boundaries; the interrogation's matrix preserves them
  as futures a different task domain would license.

## Refutation Criteria

This decision is wrong if any of the following is demonstrated:

1. **The base layer fails its own task**: a corpus pattern or E-series
   app whose continuous spatial task cannot be carried by the
   channel×form cells within the frame budget (the E2 contract) — the
   direct-manipulation base would be a mis-title. Observable: the
   pattern corpus runs and the E-series; the successor must cite the
   failing pattern.
2. **The protocol layer fails its own task**: repair offers resolving
   contested states no better than silent recompute, measured — the
   conversational protocol would be ceremony. Observable: `conv/`'s
   counters and the T-W1/T-W6 instruments when they land; the successor
   must cite the measurements.
3. **The license is decoration**: either no delegation surface ever
   ships under Decision 3 (the initiative layer is an empty title), or
   one ships without the three legs (unaudited, uncorrectable, or
   unpriced). Observable: the public API surface and the audit
   channel's coverage of every system-initiated move; the successor
   must cite which side fired.
4. **The re-title obscures rather than compresses**: readers of the
   stance routinely mis-locate layers (e.g. reading the base channel as
   a WIMP widget set, or the license as a shipped surface). Observable:
   the recurring misreadings in issues/reviews; the successor must cite
   them and may then re-cut the layer names — but not by restoring the
   single-channel P7 default without also citing a measured C4 counterexample.

## Regression Clause

If a successor supersedes this ADR: the conversation-as-coordination-
protocol survives as a theorem of the successor — a successor may not
silently return to "the conversation" as the single-channel P7 default
without citing the measured C4 evidence that the turn-paced channel can
carry the spatial load (a corpus app carrying its frame-budgeted task
conversationally); the record-as-medium substrate survives (the log
stays the system of record); and the C7 release condition survives
(every goal-level or system-initiated surface ships only with the
visible/correctable/priced legs, whatever the layer titles become). The
delegation license may be revoked outright by a successor that names the
C7 violations it observed; what may not return is an unpriced,
unaudited system-initiated default.

## Alternatives Considered

### Alternative 1: the pure conversation (the current implicit stance, kept)

- What: leave P7 as *the conversation*, the single channel; treat the
  shipping track as the conversation's medium and stop.
- Why rejected: it fails C4 on the domain's own dominant task — the
  turn-paced channel cannot carry the frame-budgeted continuous spatial
  load, and the shipping track's existence (channel×form, pixels, the
  frame budget) is the proof by construction. The interrogation (§5,
  Combination D) is the full reasoning; this ADR is that rejection
  written as a default-diff.

### Alternative 2: the conservative stack (no delegation layer)

- What: adopt layers 1, 2, 4 and the substrate; leave the initiative
  layer unlicensed.
- Why rejected: it fails C6 on the domain's own attributes — the ledger
  already debits INITIATIVE/SURPRISE, the Estimate already carries
  confidence, and Breakdown already exists as a derived state: the
  domain is mixed-initiative by construction, and an unlicensed layer
  means the price mechanism prices nothing. Better to license with a
  release condition (Decision 3) than to pretend the A5 attribute away.

### Alternative 3: the silent agent (no conversation layer)

- What: adopt the base and the delegation layer, skip the coordination
  protocol — system moves resolve contested states directly.
- Why rejected: it fails C2's confirmation and C5's grounding on exactly
  the high-cost class, and the repo's own design makes it
  unrepresentable: Breakdown has no setter and uptake is a protocol
  move — silent resolution of contested states is the failure the kernel
  exists to prevent. The 1997 debate's trust verdict (Shneiderman/Maes)
  is the external form of the same reading.

### Alternative 4: no stance ADR (the one-liner stays the only statement)

- What: register nothing; let ADR-0035's sentence carry the paradigm
  level alone.
- Why rejected: the interrogation produced a layered stance with two
  default-diffs; leaving it unwritten is the exact frame-re-derivation
  loop ADR-0036 was built to expose — the next pass would re-derive the
  layers before it could disagree with them. The ADR-0036 ledger's
  first real diff is this ADR's reason to exist.

## CAVEATS

- This decision moves no code, no API surface, and no suite: layers 1,
  2, and 4 describe existing things re-titled; layer 3 is a license with
  a release condition, not a surface; the substrate is ADR-0037's
  instrument ground, untouched.
- The layer names are HCI family names, not component names: "direct
  manipulation" here is the channel×form + pixels denotation base, not a
  WIMP widget set (no pre-defined components, no inheritance — the
  [intent sheet](../../concepts/canonical/intent.md)'s world); "delegation"
  is deterministic typed compilation/prediction, not an agent runtime.
- The instrument is imported, not re-derived: the eight criteria are the
  companion report's synthesis over the primary sources, audited at
  citation level by the interrogation (its §10 ledger states the level
  per source); an error in the synthesis is inherited, and the two-risk
  check's conditions are this ADR's refutation criteria precisely so the
  inheritance is falsifiable here.
- The companion report (*A systematic survey of UI paradigms*, 2026-12-06) is this
  research program's own external deliverable, not external literature;
  the primary sources carry the citation load, at the status levels the
  interrogation recorded.

## Known issues

- The initiative layer is licensed and unexercised: no delegation
  surface ships under Decision 3 yet (the wheel's compile form is the
  closest existing shape — an estimate-target compilation the user
  delegates per gesture). The license ships empty by design; Refutation
  Criteria 3 watches it.
- The C7 condition is review-side, not gate-side: no script checks the
  three legs on a proposed surface. A gate-shaped follow-up (an
  audit-coverage check on system-initiated moves) is registered here,
  not landed.
- The layer mapping for the continuation queue (Decision 5) is a picking
  order, not a schedule: T-W1–T-W7 and the reallocations remain
  registered-not-landed, each with its own falsifier, per the web
  excavation's and impact survey's own terms.

## HISTORY

- 2026-12-06: Proposed. The family interrogation research record, this
  ADR, the regenerated ADR index, and the changelog entry land together
  (changelog [Unreleased]).

## References

- Research record: [the 2026-12-06 paradigm family interrogation](../../research/2026-12-06-paradigm-family-interrogation.md)
  (the fifth paradigm pass: the external criteria applied to the task
  domain; §5 the four combinations, §7 the default-diffs, §8 the
  continuation queue mapping)
- Related ADRs: [ADR-0036](../validated/ADR-0036-paradigm-check-template.md) (the
  paradigm-check regime this ADR exercises — the first re-assigning
  entry), [ADR-0037](ADR-0037-epoch-journal-tw5.md) (the unchanged
  P1/P4/P6 answers stand; the substrate this ADR does not disturb),
  [ADR-0035](../accepted/ADR-0035-conversation-kernel-spike.md) (the thesis sentence
  that survives as layer 2's description; the protocol instrument),
  [ADR-0009](../accepted/ADR-0009-essence-rederivation-v3.md) (the open disposition
  this ADR does not close),
  [ADR-0003](../accepted/ADR-0003-no-ai-integration.md) (the NG-1 bound
  Decision 3 restates at the paradigm level),
  [ADR-0017](../accepted/ADR-0017-intent-compilation-promotion.md),
  [ADR-0021](../accepted/ADR-0021-v08-drag-begin-afford.md),
  [ADR-0029](ADR-0029-redo-reverse-stack.md),
  [ADR-0031](ADR-0031-wheel-compile-form.md),
  [ADR-0032](ADR-0032-afford-forms-scan.md),
  [ADR-0033](ADR-0033-label-defense.md),
  [ADR-0034](ADR-0034-keyboard-process-form.md) (the base layer's own
  cells: compilation, afford, reversibility, forms, labels, channels)
- Docs: [non-goals](../../concepts/canonical/non-goals.md) (the domain
  boundaries the elimination matrix cites),
  [abstraction-form](../../concepts/canonical/abstraction-form.md) (the
  conditional thesis, untouched),
  [the glossary's paradigm entry](../../reference/glossary.md#paradigm)
  (the HCI-twist lineage the family combination continues: paradigms
  stack, they do not succeed one another)
- External (per the interrogation's §10 verification ledger): Maes,
  "Agents that Reduce Work and Information Overload," CACM 37(7), 1994;
  Nardi, *A Small Matter of Programming*, MIT Press, 1993; Shneiderman,
  "Direct Manipulation," Computer 16(8), 1983; Hutchins, Hollan &
  Norman, "Direct Manipulation Interfaces," HCI 1(4), 1985; Clark,
  *Using Language*, CUP, 1996; Horvitz, "Principles of Mixed-Initiative
  User Interfaces," CHI 1999; Lueg, Banks, Michalek, Dimsey & Oswin,
  "Close Encounters of the Fifth Kind," JASIST 70(6), 2019; Amershi et
  al., "Guidelines for Human-AI Interaction," CHI 2019; Shneiderman,
  "Human-Centered Artificial Intelligence," IJHCI 36(6), 2020; van Dam,
  "Post-WIMP User Interfaces," CACM 40(2), 1997; Norman, "Natural
  Interfaces Are Not Natural," interactions 17(3), 2010; Shneiderman &
  Maes, "Direct Manipulation vs. Interface Agents," interactions 4(6),
  1997; Grudin, "Computer-Supported Cooperative Work," Computer 27(5),
  1994; Myers, "A Brief History of Human-Computer Interaction
  Technology," interactions 5(2), 1998
