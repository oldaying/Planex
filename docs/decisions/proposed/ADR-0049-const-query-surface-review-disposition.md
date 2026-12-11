<!--
Document freshness — every ADR carries this metadata block (research basis:
Software Engineering at Google Ch. 10 "Documentation", the freshness:{owner,
reviewed} pattern). CI (planned: see doc-organization.md Part IX, Principle 13)
flags ADRs whose reviewed: date is older than 12 months for re-review.
-->
<!--
freshness: { owner: "oldaying", reviewed: "2026-12-07" }
-->

# ADR-0049: The code-review disposition — the query surface's purity moved into the type system, the articulation made total (the kernel core's first patch)

> Filed under `decisions/proposed/` per the lifecycle. This decision
> registers a hardening inside `conv/` (ADR-0035's quarantine
> discipline unchanged — not wired into the root build or CI), and
> it is the NINTH ADR under the enforced paradigm-check regime
> (ADR-0036's promotion wiring). No Paradigm Check default moves:
> all seven answers stand unchanged, each honestly re-stated. The
> review that produced the two observations is the post-landing
> line-by-line audit of the ADR-0041..ADR-0047 window (~925 lines of
> new source, plus the kernel segment and the lens suite), recorded
> in those landings' changelog entries; its standing rule was that
> neither observation may be changed without an ADR-level reason —
> this ADR is that reason, or rather the argument that the changes
> deserve to be made and the contract they set for successors.

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-07

## When to use this decision

This decision applies to `conv/`'s kernel query surface (the 30
query-shaped public functions of
[`conv/include/planex/cnv.h` ↔ retired at 2ccdc65](https://github.com/oldaying/Planex/blob/2ccdc65/conv/include/planex/cnv.h)), the
ADICO articulation surface (`cnv_adico_render` /
`cnv_adico_render_counts`), the read-only-view battery (the instant
suite's H battery) and the render-totality battery (the ADICO suite's
AG4 test). Anyone adding a public query to the conversation kernel,
extending the articulation renderer, embedding `conv/` behind a
read-only handle, or adjudicating a future code-review observation that
would change a public contract applies this ADR.

## When NOT to use this decision

This decision does NOT govern the shipping API or anything outside
`conv/` (the quarantine stands; the root engine's own query surface is
untouched by this landing), does NOT change any query's semantics,
return values, or observable behavior (every pre-0049 suite re-fires —
the batteries are the proof, and the two NEW tests assert values the
old surface already produced), does NOT make the instrumented queries
const (the carve-out is the decision, not an omission — see D2), does
NOT introduce a validation grammar into the renderer (parse stays the
grammar's only verdict authority — see D3), and does NOT set a
precedent that review observations always get ADRs (the bar is stated
in D5: an observation that moves a public CONTRACT gets an ADR; a
local defect gets a fix commit).

## Status

Proposed — 2026-12-07.

## Context

The post-landing review of the ADR-0041..0047 window examined every
line of the seven landings' new source plus the kernel segment. It
found no functional defect. It recorded exactly two observations,
both about the gap between what the code CLAIMS and what the type
system ENFORCES, and deferred both with the note that changing either
requires an ADR-level reason:

1. **The const gap.** The kernel header has always said "Pure
   queries." — over a non-const `cnv*`. The claim lived entirely in
   the comment: nothing stopped a query from mutating, and a caller
   holding a read-only view could not use the queries at all without
   a cast. The cast existed in exactly one place, and it was
   load-bearing for the observation:
   [`conv/src/cnv_chunk.c` ↔ retired at 2ccdc65](https://github.com/oldaying/Planex/blob/2ccdc65/conv/src/cnv_chunk.c)'s
   `cnv_chunk_matches` — a function whose own contract is read-only
   (the recurrence question) — carried `(cnv*)c` to call
   `cnv_impasse_of`. The chunk layer's whole design claim is "pure
   bookkeeping over the kernel's own queries: this layer never
   touches a value" (ADR-0046); the cast quietly undid that claim at
   the type level. The kernel's own internals were already honest —
   its bounds helper `ref_ok` takes `const cnv*` — so the gap was
   purely at the public seam.

2. **The render precondition.** `cnv_adico_render` and
   `cnv_adico_render_counts` index static string tables directly by
   the statement's enum components. The safety of that indexing
   rested on a documented precondition — the rule has passed parse
   validation — enforced nowhere at run time. The functions DID
   validate their pointer arguments (`!r || !buf || n == 0` → -1),
   which made the asymmetry sharp: a NULL buffer is refused loudly,
   an out-of-range enum reaches the table index silently. The page
   itself is static data validated by the battery, so no LIVE input
   could trigger it; but the ADICO layer's own scope note (ADR-0044)
   says the ABI preconditions are a layer's own business, and the
   renderer is a public function standing on its own.

The disposition question is not whether to fix these — the review
already knew the fixes — but what the fixes MEAN, because both touch
the kernel's public contract, and the seven-landing window's
discipline (every kernel-surface decision an ADR) is the project's
own rule, not a formality.

## Decision

### D1. The pure queries are const-correct — 28 of them, in one motion

Every public query function whose body is a pure read now takes
`const cnv*`. The set, by layer:

- **The word layer (13)**: `cnv_value`, `cnv_ref_name`, `cnv_level`,
  `cnv_is_derived`, `cnv_derive_calls`, `cnv_journal_len`,
  `cnv_journal_dropped`, `cnv_observer_fires`, `cnv_turn_count`,
  `cnv_log_len`, `cnv_work_journal_probes`, `cnv_work_scan_visits`,
  `cnv_work_derives`.
- **The protocol, taxonomy, and ledger queries (15)**:
  `cnv_ground_of`, `cnv_claim`, `cnv_repairs_of`, `cnv_offerer_of`,
  `cnv_deferrals_of`, `cnv_validity_of`, `cnv_impasse_of`,
  `cnv_surprise_total`, `cnv_uptake_count`, `cnv_repair_count`,
  `cnv_breakdown_count`, `cnv_repair_deferrals`,
  `cnv_other_repair_rejects`, `cnv_claim_mismatch_rejects`,
  `cnv_withdraw_count`.

The "Pure queries." comment is now the type's own documentation, not
a promise the compiler cannot check. The chunk layer's cast is
DELETED — `cnv_chunk_matches` passes its `const cnv*` straight
through, and the compile is the proof that the kernel honors the
view. The change is source-compatible for every caller in the tree
(passing `cnv*` where `const cnv*` is expected is implicit); the one
conceivable break — a function-pointer alias of a query's signature
— exists nowhere (verified by compiling every suite under both
standing disciplines).

### D2. The instrumented carve-out — two queries stay mutable BY DESIGN, and the set is closed

`cnv_value_at` and `cnv_value_at_scan` keep `cnv*`, and this is the
decision's sharpest edge. Reading history through them ADVANCES the
work counters (`work_journal_probes` on the journal's binary search,
`work_scan_visits` on the degenerate scan): the query IS the
measurement — ADR-0037's T4/T5 instrument, the regime the epoch
suite's N battery exists to measure. A const signature would be a
lie about the one mutation they perform; moving the counters out
(an instrument handle, a side channel) would unmeasured-read the
read paths the whole epoch landing exists to measure. The carve-out
is therefore not a concession but the honest boundary of D1 — and
it is CLOSED: a future query lands const by default, and landing
one in the instrumented class requires the ADR that adds it to
argue the exception the way this one argues for the existing two.

### D3. The articulation is total — bounds-only, never a second grammar

`cnv_adico_render` validates the five components against the
vocabulary bounds (the parser's own g1 checks, reused) before
indexing the string tables, returning the loud -1 — the same
negative the pointer guards already used. `cnv_adico_render_counts`
does the same through the existing public `cnv_adico_counts_ok`.
The line is drawn precisely: the check is the MINIMUM the table
indexing needs to be safe on every bit pattern; it is not a
grammatical judgment. A structurally ill-formed but in-vocabulary
statement — the sanctioned permission, the grammar's own g2
rejection — still renders, because render is an articulation, not a
verdict; `cnv_adico_parse` stays the grammar's only authority. The
AG4 battery pins both halves: every out-of-vocabulary component
returns -1, and the g2-ill-formed statement still renders.

### D4. The battery — the view is a test, not a comment

Two tests land with the surface:

- **The read-only view** (the instant suite's new H battery,
  `test_h1_the_read_only_view`): one scene — a committed turn with
  a derived word, then a full protocol cycle (offer, contest,
  self-repair, agreement) — and every one of the 28 pure queries
  read through a single `const cnv*`, each asserted against the
  scene's own value, not a lucky initial state. Then the carve-out,
  lived: `cnv_value_at` is called through the MUTABLE pointer, and
  the const view reads the counter it advanced. The compile of the
  first half is the claim; the assert of the second half is the
  honesty.
- **The render totality** (the ADICO suite's new AG4,
  `test_ag4_the_render_is_total`): each of the five components out
  of vocabulary in turn → -1; the pre-existing pointer guards
  re-pinned; the g2 positive control; the counts-as voice both
  ways.

`conv/` re-fires at 135/135 (instant 14, protocol 11, epoch 9,
repair 10, taxonomy 17, session 32, ADICO 21, chunk 12, blackboard
9) under `-Werror` and again under
`-Wconversion -Wsign-conversion -Wshadow -Werror`. The kernel core
version moves 0.4.0 → **0.4.1-conv** — the first core change since
the taxonomy landing, a PATCH: types hardened, semantics untouched.

### D5. The genre rule — when a review observation gets an ADR

The disposition sets the bar for successors, stated in the When-NOT
section and inherited by the Regression Clause: a review observation
whose fix moves a public CONTRACT (a signature, a precondition, a
totality boundary) gets an ADR, because the contract outlives the
fix; a local defect with no contract surface gets a fix commit with
its reasoning in the changelog (the f702d0a / 0bdea25 precedent).
Both observations here were contract-shaped — hence this memo.

## Consequences

- The "pure queries" claim is now checkable by the compiler on
  every future landing: a query that wants to mutate will not
  compile against a read-only view, and the h1 battery holds the
  view as a standing fixture.
- `cnv_chunk_matches` compiles cast-free; the tree's only
  kernel-API cast is gone (the one remaining `(cnv*)` in the tree
  is a test fixture's world pointer, a different thing).
- The renderer's -1 return now covers every invalid input, pointer
  or enum; the header doc states the totality and its precise
  boundary (bounds-only, parse stays the authority).
- The kernel core's version thread (0.4.x) and the layer stack's
  thread (0.8.x, the blackboard landing) now diverge visibly — the
  changelog narrates both so a future reader is not surprised that
  the macro says 0.4.1 while the stack stands at eight layers.
- A future embedding that wants function-pointer tables of queries
  must re-adjudicate (see Refutation Criteria); nothing in the tree
  needs it today.
- Zero semantic change: every pre-0049 test re-fires unmodified;
  the two new tests assert values the old surface already produced
  (verified by the batteries, and by ASan+UBSan runs of the two
  touched suites on this tree).

## Refutation Criteria

- **The const surface regresses** if any future landing needs a
  cast to call a kernel query through a read-only view — that cast
  is this decision's refutation, caught at compile time, and the
  landing that introduces it owes a successor ADR (or a revert).
- **The carve-out expires** if a future measurement regime moves
  the work counters off the read paths (an explicit instrument
  handle, say) — then `cnv_value_at` may join the const surface by
  a successor ADR that RETIRES the carve-out; a patch may not.
- **The totality breaks** if any input bit pattern can be shown to
  reach a string table unvalidated — the AG4 battery is the
  standing guard, and a new component added to `cnv_rule` without a
  matching bound check refutes this decision at the moment of
  addition.
- **The contract blocks a legitimate use** if a real embedding
  needs the query signatures as function-pointer types — the
  decision must be re-adjudicated then, not quietly cast away; the
  re-adjudication may take the form of typedefs the kernel itself
  owns (`typedef int64_t (*cnv_query_fn)(const cnv*, int)`), which
  would EXTEND this decision rather than break it.

## Regression Clause

A successor ADR that touches the query or articulation surface
inherits, unless it explicitly re-argues:

1. **New queries land const** — the read-only view is the default
   contract; the instrumented class is closed at two members and
   grows only by an ADR arguing the exception (D2's own form).
2. **Public table-indexing is validated** — no public function may
   index a static table on an unvalidated enum; the renderer's
   bounds-only pattern (check, loud -1, never a grammar) is the
   template.
3. **The review-disposition bar** — contract-shaped fixes get ADRs,
   local defects get reasoned fix commits (D5).
4. **The battery grows with the surface** — a new pure query joins
   the h1 view; a new articulation form joins AG4's negatives.

## Alternatives Considered

- **Land both as an audit-fix commit, no ADR** (the f702d0a /
  0bdea25 precedent). Rejected: both observations move public
  contracts — a signature change on 28 functions and a totality
  boundary on the renderer — and the seven-landing window's own
  discipline (every kernel-surface decision an ADR) is the rule
  this repo chose when it wired the paradigm-check gate. The
  precedent applies to fixes with no contract surface.
- **Make all 30 queries const, including the instrumented two** by
  moving the counters into a side channel or thread-local. Rejected
  in D2's own terms: the counters' advance inside the read path is
  the measurement; ADR-0037's N battery (read-independence
  measured per query) would be measuring a channel the kernel no
  longer controls. The honest form of "const everywhere" here is
  the carve-out, documented.
- **Validate the renderer by calling parse** (render refuses what
  parse rejects). Rejected: it would make the renderer a second
  grammar authority — a g2-ill-formed statement could then not be
  SHOWN to a reader, which is exactly the articulation layer's job
  (rendering the protocol's law for reading, including its rejected
  forms, is how the battery's violation scripts communicate). The
  bounds-only line keeps one authority.
- **Leave both as documented observations.** Rejected: the const
  gap already forced a cast in shipping-adjacent code (the chunk
  layer), and the render gap was one careless caller away from UB.
  Documented preconditions are the fallback when enforcement is
  costlier than the risk; here enforcement is free (a qualifier and
  five comparisons).

## CAVEATS

- This ADR's enforcement surface is `conv/`'s own compilation and
  batteries. No shipping consumer exists to feel the contract (the
  quarantine); the type-system proof is as strong as the tree that
  compiles it.
- The two-class query surface (const pure / instrumented) is a
  tax on future readers: `cnv_value_at` LOOKS like `cnv_value` and
  behaves like a counter. The header comments and the h1
  demonstration exist to pay that tax where it is incurred.
- The 0.4.1 version bump follows the macro's own convention (the
  core's version, bumped on core changes), which now visibly
  diverges from the layer-stack numbering in the changelog. This is
  documented in the Consequences, not fixed — renumbering the
  layers onto the core's track would be a cosmetic ADR nobody
  needs.

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged — the append-only instant log remains the system of
record. Const is a read CONTRACT, not a state move: no value, no
log entry, no counter changes location or ownership.

### P2. Who owns control flow?

Unchanged — no move law, no turn cycle, no scheduling rule is
touched. A const-qualified parameter changes what a caller may
promise, never what the kernel does.

### P3. What is the unit of composition?

Unchanged — the word. The const qualification is per-function over
the same word surface; no new unit, no new granularity.

### P4. How is time modeled?

Unchanged — turns as epochs. The carve-out DOCUMENTS the epoch
landing's own instrument (the read paths' work counters) rather
than changing it: history is still read from the word's journal,
and reading it is still what advances the probe count.

### P5. Who may change what?

Unchanged, and now type-expressed — this question is exactly what
D1 enforces: the 28 pure queries may change nothing (the view
compiles), and the two instrumented queries are the documented
exception where reading IS a change (a counter), the measurement's
own honesty. No permission moved; one permission became checkable.

### P6. How does the system perceive itself?

Unchanged — the work counters, ledgers, and traces stand as they
were. The h1 battery makes the self-perception loop VISIBLE in one
test (the const view reads the counter the instrumented query
advanced), but the instruments themselves are untouched.

### P7. Through what channel does a human perceive change?

Unchanged — no channel, observer, or articulation OUTPUT form
moves. The renderer's totality hardens its input contract; its
output — the same one-page 22 lines — is byte-identical.

## Known issues

- **Issue**: the const contract is enforced only within `conv/`'s
  compilation; the quarantine means no external embedding exercises
  it.
- **Why accepted**: the quarantine is ADR-0035's own discipline,
  and the batteries plus the two-discipline compile gates are
  standing checks on every `conv/` change — the contract is as
  enforced as the instrument that carries it.
- **Tracking**: the h1 view battery (a new query that fails to
  compile against it is caught on the next landing).
- **Mitigation**: none needed beyond the battery; the issue expires
  with the quarantine itself.

## HISTORY

- 2026-12-07: Proposed. The code-review disposition: 28 pure
  queries made const-correct (the chunk layer's cast deleted), the
  two instrumented queries carved out and documented with the set
  closed, the ADICO renderer made total (bounds-only, parse stays
  the authority), the read-only-view and render-totality batteries
  landed (conv/ 135/135 both disciplines), the kernel core at
  v0.4.1-conv.

## References

- [ADR-0035](../accepted/ADR-0035-conversation-kernel-spike.md) — the
  conversation kernel; the quarantine this landing stays inside
- [ADR-0037](ADR-0037-epoch-journal-tw5.md) — the epoch journal and
  the work counters (the instrument the carve-out protects)
- [ADR-0041](ADR-0041-repair-order-policy-tw1.md) and
  [ADR-0042](ADR-0042-breakdown-taxonomy-tw2.md) — the protocol and
  taxonomy query surfaces this landing hardens
- [ADR-0044](ADR-0044-institutional-grammar-tw7.md) — the ADICO
  layer whose renderer is made total; the ABI-precondition scope
  note this decision follows
- [ADR-0046](ADR-0046-repair-chunk-tw6.md) — the chunk layer whose
  cast was the first observation
- [ADR-0048](../accepted/ADR-0048-adr-0009-disposition.md) — the
  disposition genre precedent (an ADR may be a ruling)
- [`conv/include/planex/cnv.h` ↔ retired at 2ccdc65](https://github.com/oldaying/Planex/blob/2ccdc65/conv/include/planex/cnv.h)
  — the hardened surface (28 const queries, 2 instrumented, the
  carve-out comments)
- [`conv/src/cnv_adico.c` ↔ retired at 2ccdc65](https://github.com/oldaying/Planex/blob/2ccdc65/conv/src/cnv_adico.c) — the
  total renderer
- [`conv/tests/test_cnv_instant.c` ↔ retired at 2ccdc65](https://github.com/oldaying/Planex/blob/2ccdc65/conv/tests/test_cnv_instant.c)
  — the H battery (the read-only view)
- [`conv/tests/test_cnv_adico.c` ↔ retired at 2ccdc65](https://github.com/oldaying/Planex/blob/2ccdc65/conv/tests/test_cnv_adico.c)
  — the AG4 test (the render totality)
