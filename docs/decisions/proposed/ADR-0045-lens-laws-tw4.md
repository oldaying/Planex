<!--
Document freshness — every ADR carries this metadata block (research basis:
Software Engineering at Google Ch. 10 "Documentation", the freshness:{owner,
reviewed} pattern). CI (planned: see doc-organization.md Part IX, Principle 13)
flags ADRs whose reviewed: date is older than 12 months for re-review.
-->
<!--
freshness: { owner: "oldaying", reviewed: "2026-12-07" }
-->

# ADR-0045: The lens laws — GetPut/PutGet as property tests over the bidirectional boundary (the T-W4 landing in the root battery)

> Filed under `decisions/proposed/` per the lifecycle. Essence Check
> and Paradigm Check included: this decision registers a TEST
> suite in the ROOT battery (the first T-W arm to land outside
> `conv/` — the quarantine is untouched: this suite links the
> SHIPPING sources and joins the shipping CI, changing no public
> API and no behavior), and it is the FIFTH ADR under the enforced
> paradigm-check regime (ADR-0036's promotion wiring). The
> registration behind it is the [2026-12-06 web excavation](../../research/2026-12-06-paradigm-web-excavation.md) §7's
> **T-W4** (lenses; arms C2 + the denotation pipeline), armed per
> ADR-0040's Decision 5 layer mapping as the BASE/PROTOCOL
> BOUNDARY arm (the family interrogation's §8 continuation table).

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-07

## When to use this decision

This decision applies to the lens-laws suite
(`tests/test_lens.c`, `make test_lens`), the property-test reading of
the shipping engine's bidirectional boundary (Perception as the get,
affordance-driven input as the putback), and the lenses-with-exceptions
separation between the denotation layer's lawful core and the protocol
layer's repair moves. Anyone writing a denotation that must survive a
round trip, evaluating the T-W series, or asking what "UI is the
semantically bidirectionally-readable boundary" (v4-clean's founding
premise) means as a checkable law applies this ADR.

## When NOT to use this decision

This decision does NOT change any shipping API or behavior (the suite
is a test-only landing: `planex.h` is untouched, no new public
identifier — the laws are properties OF the existing surfaces), does
NOT claim the whole UI is a total lens (the information-reweighting
moves are the licensed exceptions, owned by the protocol layer — the
separation below), does NOT govern `conv/` (the protocol side: ADRs
0035/0041/0042/0043/0044 stand; this suite pins the BOUNDARY from
the shipping side), and does NOT govern T-W6 (its own registered next
step; this ADR lands T-W4 only).

## Status

Proposed

## Context

- **The registered defect.** The web excavation's W2 find (Foster,
  Greenwald, Moore, Pierce & Schmitt, "Combinators for Bi-Directional
  Tree Transformations," ICFP 2005, extended as TOPLAS 29(3), 2007
  [full text — the ICFP'05 edition, per the excavation's §9
  verification ledger; the lens laws quoted there verbatim]): a lens
  is a lawful bidirectional pair — a get that projects the concrete
  to an abstract view, a putback that reinstalls an edited view —
  under two round-trip laws: GetPut, "if we get some abstract view a
  from a concrete view c and immediately putback a (with no
  modifications) into c, we must get back exactly c"; and PutGet,
  "the putback function must capture all of the information
  contained in the abstract view." The landing: v4-clean's founding
  premise — "UI is the semantically bidirectionally-readable
  boundary" — has a PL theory the repo never held: "Perception is a
  get; affordance-driven direct manipulation is a putback; the lens
  laws are the property tests (T-W4)." The registered falsifiable
  next step **T-W4**: "GetPut/PutGet as property tests over
  Perception (get) and affordance-driven input (putback). Falsifier:
  a lawful-looking denotation that fails a round-trip law." And the
  registered tension, which is also a finding: "PutGet FORBIDS
  putback from discarding abstract information — but repair after a
  contested uptake is precisely sanctioned information reweighting.
  The lawful core and the repair moves must be explicitly separated
  (lenses-with-exceptions), exactly as T3 separates the protocol's
  derived contested state from a settable flag."
- **The constraint.** The zero-dependency discipline; the root
  battery's shape (per-suite make targets, wired into Makefile +
  CMakeLists + CI's two jobs — the check-build-sync gate enforces
  the build systems' sync); and the vacuity trap's property-test
  form: a property suite whose laws can never fail is decoration —
  the battery must plant a lawful-LOOKING denotation that breaks a
  round-trip law, or the falsifier is unfalsifiable (the synthetic
  precedent, applied to the laws themselves).
- **The lineages.** The external instrument is the lens line
  (Foster et al. 2005/2007 — the laws, quoted verbatim by the
  excavation; the combinators' well-behavedness-by-construction is
  the theory this suite's grid-of-values discipline echoes at
  instrument scale). The internal lineages: v4-clean's founding
  premise (the bidirectional boundary the lens theory formalizes
  — the premise now has both a name and a battery), the denotation
  pipeline itself (px_perception + the representamen ownership
  contract, ADR-0035's own v0.5/v0.6 wiring; counter_denotative /
  calculator_denotative as the (c)-route examples), the interaction
  path (ADR-0016/0018's process→intent compilation — begin →
  sample* → commit, the commit bridge to the closure: the
  affordance-driven putback's real shape), the estimate's
  memoization discipline (a set of the current value is the value
  no-op — the identity lens's GetPut, already kernel behavior), and
  ADR-0040's layer mapping (T-W4 as the base/protocol boundary arm:
  the laws pin the BASE side, the exceptions name the PROTOCOL
  side).
- **The forces.** The laws could be stated as documentation (a
  paragraph in a concepts doc — readable, unchecked, and the premise
  keeps drifting); or tested against synthetic lens objects (a
  self-contained mini-lens library — checked, but proving nothing
  about the SHIPPING boundary, the vacuity trap wearing a unit
  test's clothes); or tested against the real surfaces (the
  perception machinery, the real parse/write path, the real
  interaction transaction). The exceptions could be ignored (the
  tension papered over — PutGet "mostly holds"); or landed as the
  separation the registration demands (the lawful core here, the
  repair moves explicitly elsewhere, the boundary stated as
  structure).

## Decision

1. The ROOT battery gains **the lens-laws suite** —
   `tests/test_lens.c` (`make test_lens`, wired into the Makefile,
   CMakeLists, and CI's linux-make and strict-warnings jobs): the
   property-test battery over the SHIPPING engine's bidirectional
   boundary. No public API changes, no behavior changes — the laws
   are properties of the existing surfaces (the quarantine
   untouched: this suite links the shipping sources, as every root
   suite does).
2. **The reading is the instrument**: Perception is the GET (the
   registered perception formats the estimate's value to a text
   label — the denotation, the abstract view); affordance-driven
   input is the PUTBACK (the input handler parses the edited label
   back and writes the estimate; and, at full depth, the drag
   trajectory — px_interaction begin → sample* → commit — resolving
   through the commit bridge to a closure action that writes from
   the last sample: the real direct-manipulation path, ADR-0018's
   process→intent compilation end to end).
3. **The two laws, as property tests** (A–D):
   - **GetPut** — putting the unmodified view back restores the
     concrete exactly: the identity lens (setting (value,
     confidence) to itself), the label lens on its grid
     (parse(format(v)) == v), and the whole drag path (perceive the
     current label, drag to exactly it, commit — nothing changes).
   - **PutGet** — the putback captures all the view's information:
     the value, the pair, and the label round-trips
     (format(parse(l)) == l), through the whole interaction path.
   - **The honest scope**: a %.2f denotation is a lens on the grid
     its precision defines (values exactly representable in two
     decimals), and on nothing wider — the denotation designer's
     precision choice is itself law-bearing, a finding the battery
     carries as its grid discipline rather than hiding.
4. **The falsifier is demonstrated, not just answered** (B4): two
   planted lawful-LOOKING denotations that FAIL round-trip laws —
   the truncating get (the int-cast view: putback(get(3.7)) is 3.0,
   GetPut fires) and the off-grid value through the %.2f get
   (3.14159 → "3.14" → 3.14, GetPut fires on the information the
   format discards). The battery can fail; the falsifier stays
   live (any future denotation that wants to be a putback-able view
   must pass the same two laws).
5. **Lenses-with-exceptions — the separation, landed as structure**
   (D + E): PutGet's bite is demonstrated on the pair view (the
   confidence-discarding putback FAILS the pair lens — the
   value-only write is not a lens putback, by law), and that
   failure class is exactly the PROTOCOL layer's licensed
   territory: the repair moves after a contested uptake (ADR-0041/
   0042's sanctioned information reweighting — the surprise
   debits, the impasse classifications) are the exceptions the
   lens core forbids and the protocol owns. The separation is the
   instrument's own shape: the lawful battery never runs a repair
   move; the protocol layer never runs a lens law. Exactly as T3
   separated the derived contested state from a settable flag, the
   boundary is named on both sides.
6. **Quarantine unchanged**; the other eleven root suites re-fire
   unmodified (the landing adds a suite; it moves nothing).

## Essence Check

### Q1. Which essence axis does this decision affect?

None at the API level — no public surface changes (a test-only
landing; `planex.h` untouched). At the verification level only:
what "semantically bidirectionally-readable" (the Perception
boundary's founding claim) means as a checkable property — two
round-trip laws with a runnable falsifier, instead of a premise
restated in prose since v4-clean.

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions (cognitive bandwidth reduced):** the founding
premise's meaning ("bidirectionally-readable boundary") is now two
named laws with a battery — one page of Foster et al. replaces the
reader's own reconstruction; the denotation designer gets a
checklist (does the get lose information the putback needs? does
the putback discard a view field?); the exceptions question ("when
may a write lose information?") has a named answer (in the protocol
layer, under its own battery — never here).

**Increases (cognitive bandwidth added):** the lens vocabulary
(get/putback, the two laws, the grid discipline) is new reading;
the grid-scoped honesty (a %.2f denotation is a lens only on its
grid) must be understood before the B battery makes sense; the
exceptions' location (the protocol layer, `conv/`) is a boundary a
newcomer must be told.

**Net assessment:** Compresses.

### Q3. Is there a gap between the claim and the implementation?

Claim = Implementation: the registered falsifier ("a lawful-looking
denotation that fails a round-trip law") is B4's two planted
violations — the battery demonstrably CAN fail (the synthetic
precedent applied to the laws themselves), and the lawful
instances (the identity lens, the label lens on its grid, the pair
lens, the whole drag path) hold on the deterministic grid. The
deeper claim — the LAWFUL CORE EXISTS in the shipping engine — is
A through C: the engine's own memoization discipline (the
same-value set is the no-op) already was GetPut; the battery makes
it a law instead of a habit.

### Q4. What is the cost, and who can verify it?

- **Cost:** one more suite in the root battery (12 tests, ~460
  lines at instrument grade), its Makefile/CMakeLists/CI wiring,
  and one more reading (the lens vocabulary) for denotation
  authors; the grid discipline means future denotations that want
  round-trip claims must pick their grids deliberately.
- **Who can verify:** anyone with a C17 compiler — `make
  test_lens` reproduces the battery (12/12 at this landing, under
  `-Werror`); the planted violations print their law failures when
  flipped to asserts.
- **Verification scenario:** B4 — read it twice. First as written:
  the truncating get and the off-grid format each fail GetPut, and
  the suite asserts the failure (the laws bite). Then flip any
  plant into the lawful battery's shape: the same asserts now fail
  — the battery's teeth are the two plants' own.

### Q5. What are the counterexamples?

- The off-grid value is a counterexample to the naive claim "the
  label denotation is a lens": it is a lens only on its grid —
  the precision choice is law-bearing, and the battery carries the
  boundary as its grid discipline.
- The confidence-discarding putback is a counterexample to "all
  writes are putbacks": PutGet forbids it, by design — the write
  class that discards view information is the protocol layer's
  (the repair moves), never the denotation layer's.
- The drag path's GetPut holds because the interaction's samples
  are inert (ADR-0018's invariant): the unmodified drag changes
  nothing because samples notify nothing and only the commit
  resolves to a write. The lawful core is lawful partly BECAUSE of
  the seven-abstraction orthogonality — a dependency worth naming
  (the laws compose with the architecture, not despite it).

**Scope statement:** This decision applies to the lens-laws suite
and the property-test reading of the shipping boundary. It does NOT
apply to the protocol layer's own moves (conv/'s batteries own
those), to any claim about general bidirectional programming
(foster et al.'s combinators are lineage, not implementation), or
any claim that every shipping example's denotation is a lens (each
denotation must pass the laws on its own grid before claiming the
reading — this suite provides the pattern and the plants).

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged — the estimates and relations remain the state; the lens
laws are PROPERTIES over their read and write paths, and the
suite's own structures hold no state between tests.

### P2. Who owns control flow?

Unchanged — the interaction transaction still owns the input
process; the suite drives it exactly as applications do (begin →
sample* → commit → the closure bridge), owning no control of its
own.

### P3. What is the unit of composition?

Unchanged — the seven typed abstractions; the lens is a READING (a
get/putback pair over Estimate and Interaction), not an eighth
unit.

### P4. How is time modeled?

Unchanged — the interaction's samples carry the app clock, the
estimate keeps its time + uncertainty; the lens laws are timeless
properties (round trips have no clock).

### P5. Who may change what?

Unchanged — the suite changes nothing; the write paths it tests
are the existing sanctioned ones (px_estimate_set, the commit
bridge). The separation this landing NAMES (the protocol layer's
information-reweighting exceptions) is a boundary statement, not a
permission change.

### P6. How does the system perceive itself?

Unchanged — the suite is a test battery, not self-perception
machinery; the perceptions under test remain the engine's own
(the representamen cache and its ownership contract, exactly as
v0.6 left them).

### P7. Through what channel does a human perceive change?

Unchanged — the layered family combination stands. This landing
arms the BASE channel's own law (the denotation pipeline's
round-trip properties — the channel×form cells' readable half),
touching no channel assignment; the base/protocol boundary it pins
is ADR-0040's own layer line.

## Consequences

### Positive

- v4-clean's founding premise — "UI is the semantically
  bidirectionally-readable boundary" — stops being prose: it is
  two named laws with a runnable falsifier, a planted-violation
  demonstration, and a grid discipline that makes the denotation
  designer's precision choice explicit and law-bearing.
- The registered tension lands as structure, not commentary: the
  lawful core (A–D1) and the exception class (D2/E1's shape — the
  information-reweighting write) are separated exactly as T3
  separated derived contested state from a settable flag, and the
  exception's OWNER is named (the protocol layer's repair moves,
  ADR-0041/0042 — the reweighting that PutGet forbids here is the
  sanctioned move there).
- The root battery gains its first PROPERTY-law suite: the 12
  existing suites test behaviors; this one tests LAWS — a pattern
  future denotations inherit for free (a new view claims the
  lens reading by passing the same two laws on its own grid).
- The full drag path (region → affordance → trajectory → commit →
  intent → write → re-perceive) is now exercised end-to-end as
  ONE round trip — the deepest integration the battery has of the
  seven abstractions' own pipeline.

### Negative

- One more suite in every CI run (two jobs), and one more
  Makefile/CMakeLists/CI triple to keep in sync (the build-sync
  gate owns the sync, as always).
- The grid discipline is a real constraint on future denotations:
  a view that cannot name its grid (or whose format loses
  information ON its own grid) cannot claim the lens reading —
  the battery's plants show exactly how such a claim dies.
- The laws compose with the architecture (the inertness
  invariant, the memoized no-op): a future change to either
  foundation (sample notification, set semantics) breaks GetPut
  far from the cause — the suite is now a tripwire for the
  interaction and estimate seams, which is a feature until it is
  your debug session.

### Neutral

- The suite tests specific lens instances (the identity, the
  label, the pair, the drag path), not arbitrary denotations —
  the pattern is the deliverable, the instances are the proof; a
  future denotation claims the reading by extending the battery,
  not by being right in private.
- The two planted violations are asserts that EXPECT failure —
  the suite's most-read tests are the ones proving it can fail.

## Refutation Criteria

This decision is wrong if any of the following is demonstrated:

1. **A lawful-looking shipping denotation fails a round-trip law.**
   Any production get/putback pair that LOOKS like a lens (no
   obvious information loss) but breaks GetPut or PutGet on its
   own claimed grid. Observable: the suite's pattern applied to
   the denotation; the successor must cite the pair.
2. **The laws do not compose with the architecture.** A shipping
   change to the interaction's inertness or the estimate's set
   semantics that breaks the drag-path GetPut — the tripwire
   fires, and the successor must either restore the property or
   re-cut the lawful core. Observable: A–C's asserts.
3. **The separation leaks.** A repair-shaped write (information
   reweighting) passing the lawful battery as if it were a
   putback, or a denotation-layer putback needing the exception to
   pass. Observable: D/E's boundary asserts or a successor's
   runnable case.
4. **The plants stop biting.** B4's planted violations pass the
   laws they are planted to break (a change to the label format
   or the parse semantics that accidentally legalizes a
   truncating get). Observable: B4's asserts.

## Regression Clause

If a successor supersedes this ADR: the two laws survive as the
boundary's definition (a successor relaxing either must name what
the relaxation buys and where the new exception lives); the grid
discipline survives (a denotation's precision choice stays
law-bearing, never implicit); the plants survive (the battery keeps
its teeth — removing the planted violations requires naming what
else proves the suite can fail); and the separation survives (the
protocol layer stays the exception class's owner; a successor
moving reweighting writes into the denotation layer must re-run
this suite with them IN, and explain the PutGet failures it
signed up for). What may not return is the unechecked premise:
"bidirectionally-readable" as prose.

## Alternatives Considered

### Alternative 1: the laws as documentation

- What: a concepts doc stating the round-trip properties; each
  denotation author checks by hand.
- Why rejected: unchecked prose is the premise's current state —
  the founding claim has been restated in prose since v4-clean and
  drifted with no alarm. The vacuity trap's oldest form: a law
  that cannot fire is decoration.

### Alternative 2: a synthetic lens library (self-contained unit
tests)

- What: implement lens combinators in a test support library and
  property-test THOSE.
- Why rejected: it would verify the theory's math, not the
  SHIPPING boundary — the registration's target is "Perception
  (get) and affordance-driven input (putback)", the engine's own
  surfaces. A green synthetic library with a red shipping pipeline
  is the vacuity trap wearing a unit test's clothes.

### Alternative 3: fold the laws into an existing suite (v06's
battery)

- What: add the round-trip tests to test_v06_interaction.c.
- Why rejected: the laws are not a version's features — they are
  the boundary's standing properties; burying them in a
  version-numbered suite makes their regression clause a version
  concern. The suite-per-concern shape (wheel, forms_scan, redo)
  is the battery's own precedent for exactly this.

### Alternative 4: no landing (defer until a denotation breaks)

- What: wait for the first real round-trip bug.
- Why rejected: the layer mapping's picking order (ADR-0040's
  Decision 5 — the base/protocol boundary arm), and the falsifier
  has no standing meaning without the battery (a "lawful-looking
  denotation" needs the laws runnable before anything can fail
  them). The arm prices at one suite over unchanged sources.

## CAVEATS

- The suite proves the LAWFUL CORE exists on its grid; it does
  not prove every shipping denotation is a lens — each view
  claims the reading by extending the battery with its own grid
  and its own plants. The pattern is the deliverable.
- The exceptions are named, not enforced by this suite: the
  separation relies on the two layers' own batteries (the lens
  suite pins the lawful side; the protocol layer's suites own the
  exception side). A write that crosses the line is caught by
  whichever battery it runs in — never by a boundary guard, which
  does not exist.
- The %.2f grid is a DESIGN choice of the test lens, not a
  shipping commitment: the shipping examples' own denotations
  (counter, calculator) have their own formats and would need
  their own grid entries to claim the lens reading; this landing
  provides the pattern, not their claims.
- The lens-lineage citations are the excavation's verified
  fragments (the two laws, verbatim; the combinators' existence);
  Foster et al.'s wider theory (the algebra, the semantics) is
  lineage, not implemented, per the honesty ledger's own levels.

## Known issues

- The drag-path GetPut composes with ADR-0018's inertness
  invariant: if a future change makes samples notify (the
  invariant the v06 suite D section enforces), this suite's C2
  breaks first (the tripwire property — a feature with a
  debugging cost).
- The pair lens's PutGet pins confidence as view information —
  the reading is defensible (the pair IS the estimate's state)
  but a future design that treats confidence as
  non-round-trippable (a derived, machine-owned field) would
  re-cut the pair lens; the decision would be named here.
- The suite's parse putback (strtod) is the test's own app-side
  handler; shipping examples' real input handlers (the forms
  scan's, the calculator's) are their own lenses and would extend
  the battery rather than reuse this one's internals.

## HISTORY

- 2026-12-07: Proposed. The lens-laws suite (12/12, `make
  test_lens`), its Makefile/CMakeLists/CI wiring, and the
  separation statement land together (changelog [Unreleased]);
  the eleven pre-0045 root suites re-fire unmodified (39/39,
  ortho 19/20 + 1 skip, feedback 14/14, v05 12/12, v06 32/32,
  v07 21/21, v08 44/44, redo 8/8, afford_hints 10/10, wheel
  11/11, forms_scan 9/9 — the root battery now 12 suites, 221
  tests + 1 skip, all green under `-Werror`).

## References

- Code: `tests/test_lens.c` (the lens-laws suite — A the identity
  lens, B the denotation lens with its grid and two planted
  violations, C the whole interaction-path putback, D the pair
  view's bite, E the separation), `Makefile` (the `test_lens`
  target), `CMakeLists.txt` (the suite's build), `.github/
  workflows/ci.yml` (both jobs' test_lens step)
- Research records: [2026-12-06 web excavation](../../research/2026-12-06-paradigm-web-excavation.md) §7 (T-W4's registration and its
  falsifier) and §3 W2 (the lens find: the two laws quoted
  verbatim, the landing reading, the registered tension), [2026-12-06 family interrogation](../../research/2026-12-06-paradigm-family-interrogation.md) §8 (the layer mapping that arms T-W4 as
  the base/protocol boundary)
- Related ADRs: [ADR-0035](../accepted/ADR-0035-conversation-kernel-spike.md) (the
  uptake protocol whose repair moves the exceptions class names —
  the separation's other side), [ADR-0041](ADR-0041-repair-order-policy-tw1.md) and [ADR-0042](ADR-0042-breakdown-taxonomy-tw2.md) (the
  sanctioned information reweighting: surprise debits, impasse
  classifications — the licensed exceptions PutGet forbids here),
  [ADR-0043](ADR-0043-session-types-tw3.md) and [ADR-0044](ADR-0044-institutional-grammar-tw7.md) (the
  protocol layer's own laws — the other side of the boundary this
  ADR pins), [ADR-0016](ADR-0016-interaction-prototype-option-b.md) and
  [ADR-0018](../accepted/ADR-0018-interaction-process-promotion.md) (the
  interaction transaction whose commit bridge is the putback's
  real path; the inertness invariant the drag-path GetPut
  composes with), [ADR-0040](ADR-0040-family-combination-paradigm-stance.md) (the
  family combination whose base/protocol boundary this arms), [ADR-0036](../validated/ADR-0036-paradigm-check-template.md) (the enforced
  paradigm-check regime; a test-only landing — all seven answers
  unchanged, honestly)
- External: Foster, Greenwald, Moore, Pierce & Schmitt,
  "Combinators for Bi-Directional Tree Transformations," ICFP
  2005, extended as TOPLAS 29(3), 2007 [full text — the ICFP'05
  edition, per the web excavation's §9 verification ledger; the
  GetPut and PutGet laws quoted verbatim in its W2 find]
