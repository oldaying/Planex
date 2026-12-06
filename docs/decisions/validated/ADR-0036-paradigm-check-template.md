<!--
Document freshness — every ADR carries this metadata block (research basis:
Software Engineering at Google Ch. 10 "Documentation", the freshness:{owner,
reviewed} pattern). CI (planned: see doc-organization.md Part IX, Principle 13)
flags ADRs whose reviewed: date is older than 12 months for re-review.
-->
<!--
freshness: { owner: "oldaying", reviewed: "2026-12-06" }
-->

# ADR-0036: The paradigm check — every ADR states its seven-question default-assignment

> Filed under `decisions/validated/` per the lifecycle — promoted from
> `proposed/` on 2026-12-06 (see HISTORY). This ADR follows
> ADR-0024's pattern exactly (a template discipline lands as its own ADR,
> with the enforcement mechanism implemented and demonstrated on a synthetic
> case at proposal time, wired at promotion). The research record behind it
> is the [2026-12-06 paradigm impact survey](../../research/2026-12-06-paradigm-impact-survey.md)
> §2 (the coordinate system) and §6.1 (this landing as the survey's own
> "cheapest actionable output").

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-06

## When to use this decision

This decision applies to every ADR numbered ADR-0036 and later, across
all lifecycle states: a new ADR is not complete until its `## Paradigm
Check` section exists, carrying either the seven default-assignment
answers (P1–P7) or the section's verbatim escape line. It also applies
to `TEMPLATE.md` and `TEMPLATE-GUIDE.md`, which now carry the section and
its guidance, and to `scripts/check_doc_sections.sh`, which gains the
`--paradigm-check` mode.

## When NOT to use this decision

This decision does not apply retroactively to ADR-0001..ADR-0035: their
default-assignments are knowable in hindsight, and backfilling them now
would be post-hoc — the same theater ADR-0024 rejected for
pre-0024 refutation criteria. It does not govern non-ADR documents
(`docs/concepts/`, `docs/research/`, which answer to their own gates),
does not constrain code or API surface, and does not decide any of the
seven questions — it only makes each decision's answers to them visible.

## Status

**Validated.** Date: 2026-12-06.

## Context

- **The problem.** The repo has now run four passes over the paradigm
  question (2026-12-05 archaeology and form excavation; 2026-12-06 web
  excavation and impact survey), and each pass re-derived its own frame
  for comparing paradigms — R1–R3, then F1–F3, then the impact
  matrix's six columns. The structural questions a paradigm answers
  were never written down as a standing instrument; every paradigm
  debate re-invents its coordinate system before it can disagree.
- **The constraint.** The impact survey's §6.1 names this exact landing
  as the pass's cheapest actionable output: paradigm choice is a
  default-assignment over seven structural questions (where state
  lives / who owns control / what composes / how time is modeled / who
  may change what / how the system perceives itself / how a human
  perceives change), so future paradigm proposals should answer the
  seven explicitly, and "replacement" arguments become visible as
  default-reassignments. ADR-0024 already established how a template
  discipline lands: ADR + template + guide + an opt-in gate mode,
  demonstrated on a synthetic case, wired at promotion.
- **The lineages.** Two traditions underwrite the section's form. The
  template-instrument convention is the Good Docs Project's paired
  template + template-guide pattern (<https://www.thegooddocsproject.dev/template>)
  — the lineage every existing TEMPLATE.md guidance block already
  carries; this section continues it (a section, its guide entry, its
  failure modes). And the "a paradigm is a bundle of defaults" frame
  is Kuhn's own account of the disciplinary matrix — *The Structure
  of Scientific Revolutions* (2nd ed., 1970, ch. V "The Priority of
  Paradigms"): a paradigm is a constellation of component commitments
  (symbolic generalizations, models, values), not a monolith — the
  claim the seven questions operationalize for engineering (the
  glossary's paradigm entry registers this lineage for the repo, with
  Harrison/Tatar/Sengers 2007 and Bødker 2006/2015 for its HCI
  layering).
- **The forces.** Essence Check cannot carry this: its Q1 = "None"
  explicitly exempts purely-engineering decisions, but paradigm
  defaults get re-assigned by exactly such decisions (the survey's
  cross-cutting finding 4: a permission model is P5 and ships as an
  engineering ADR). Authoring cost pulls toward nothing; the repo's
  own retire history (ADR-0024's Context: evidence assembled post-hoc)
  pulls toward writing defaults down before, not after.

## Decision

1. `TEMPLATE.md` gains a mandatory section for ADR-0036 and later:
   `## Paradigm Check` — either the seven default-assignment answers
   (P1–P7, one line each, naming the default the decision assigns and,
   when it differs, the default it replaces) or the section's verbatim
   escape line: `Not paradigm-level — no default re-assignment. See
   Alternatives Considered.`
2. `TEMPLATE-GUIDE.md` carries the how-to-fill guidance, the
   self-check, and two new failure modes (Escape-line-as-default,
   Vague-defaults).
3. `scripts/check_doc_sections.sh` gains an opt-in `--paradigm-check`
   mode: ADRs numbered ≥ 0036 must carry `## Paradigm Check`, and when
   the escape line is absent, all seven `### P1.`–`### P7.` sub-question
   headings must be present. Default mode (what CI runs today) is
   behavior-identical — the flag exists so the mechanism can be
   demonstrated and exercised before it is wired (the ADR-0024
   pattern).
4. Wiring is the promotion step: when this ADR is promoted toward
   Validated, the `docs.yml` step becomes
   `scripts/check_doc_sections.sh --check --four-column --paradigm-check`
   and the step name gains the paradigm check; the synthetic replay
   belongs in the promoting PR's description, mirroring ADR-0024.
5. ADR-0001..0035 are exempt (number-threshold grandfathering, not
   content sniffing — ADR-0024's own known-issue verdict). This ADR
   itself carries the section via the escape line (a documentation-process
   decision assigns no paradigm default); ADR-0037, landing in the same
   changelog entry window, carries the first filled P1–P7 — both forms
   in the tree on day one.

## Essence Check

### Q1. Which essence axis does this decision affect?

None — this is a purely engineering (documentation-process) decision.
No abstraction, API surface, or runtime semantics change. See
Alternatives Considered.

## Paradigm Check (mandatory for ADR-0036 and later)

Not paradigm-level — no default re-assignment. See Alternatives Considered.

## Consequences

### Positive

- Every future paradigm proposal answers the seven questions
  structurally, so "replacement" debates become diffable
  default-assignments instead of framing contests — the four-pass
  re-derivation loop this repo just exited cannot recur unnoticed.
- The coordinate system becomes a standing ledger: an ADR that says
  "unchanged" on a default it actually moved is a detectable lie, and
  the seven answers accumulate into a readable history of the repo's
  paradigm drift.
- Review gains an attack surface sharper than "does this ADR feel
  right?": is each P-answer a nameable default?

### Negative

- One more mandatory section on every ADR — authoring cost on the
  template's already-densest artifact, paid even by trivial ADRs (the
  escape line, one line, is the mitigation, not the elimination).
- A real risk of boilerplate: "unchanged" × 7 filled to satisfy the gate
  with no thought (the gate checks presence, not meaning — ADR-0024's
  own Negative consequence, inherited here).
- The escape line is self-declared: the gate cannot tell an honest
  escape from a lazy one.

### Neutral

- The archive becomes three-era (pre-0024 unfalsifiable, 0024–0035
  four-column, 0036+ four-column + paradigm check) — external readers
  will see the style breaks at exactly these numbers.

## Refutation Criteria

This decision is wrong if, over the next several ADR lifecycles, any of
the following observables shows up:

1. **Vacuity rate.** Reviews systematically reject P-answers as
   unobservable or contentless — the sections exist but authors cannot
   write meaningful one-liners at this granularity. Observable: the
   REVIEW-RUBRIC review comments and rework cycles on ADR PRs numbered
   ≥ 0036.
2. **Escape abuse.** An ADR numbered ≥ 0036 demonstrably re-assigns one
   of the seven defaults while carrying the escape line. Observable:
   any reader comparing the decision text against the template's seven
   questions — the lie is falsifiable in hindsight, and the successor
   ADR must cite it.
3. **Throughput cost.** ADR authoring latency grows materially and the
   delta is attributable to the section (not to general repo
   activity). Observable: PR timelines for ADR-numbered PRs before
   vs. after 0036.

The successor to this ADR must cite which of the three fired, with the
PR/review evidence, and must not overturn it on taste.

## Regression Clause

If this ADR is superseded or deprecated, the seven-question contract
survives for every ADR it governs at that moment; a successor may only
exempt ADRs from the discipline by naming them individually and citing
the fired criterion (vacuity, escape abuse, or throughput cost, per the
Refutation Criteria above). What may not return is the default this
decision removes: an ADR that re-assigns a paradigm default with no
visible default-diff. Any return of that default must arrive as a
named post-0036 decision with its own refutation criteria — not by
deleting the section from TEMPLATE.md and letting new ADRs grow up
invisible to the coordinate system again.

## Alternatives Considered

### Alternative 1: Status quo — Essence Check already gates the abstraction level

- What: rely on Essence Check's five questions; no new section.
- Why rejected: Essence Check Q1 = "None — purely engineering decision"
  is the built-in exemption for exactly the decisions that re-assign
  paradigm defaults (permission models, persistence, notification
  semantics — the impact survey's cross-cutting finding 4 is the
  concrete instance). The two checks answer different questions: the
  five essence questions ask what the decision does to the abstraction
  axes; the seven paradigm questions ask which structural defaults it
  sets.

### Alternative 2: Fold the seven questions into Essence Check as Q6

- What: one new essence question whose answer is the seven defaults.
- Why rejected: overloading the strongest existing instrument weakens
  both (ADR-0024 Alternative 3's reasoning, applied again), and the
  conditional scopes differ in exactly the wrong way — Essence Check
  may be OMITTED entirely by engineering decisions, the class of
  decisions most likely to re-assign a default; the Paradigm Check's
  escape is in-band (one declared line, never silence).

### Alternative 3: Unconditional seven answers on every ADR (no escape line)

- What: require all of P1–P7 on every ADR ≥ 0036, "unchanged" where
  nothing moves.
- Why rejected: seven boilerplate lines on every trivial ADR is the
  authoring-cost failure mode ADR-0024's own Negative consequence warns
  about, and it trains readers to skip the section — the escape line
  keeps the declaration visible at one line instead of burying it in
  boilerplate.

### Alternative 4: A content-sniffing trigger (require the section only when the ADR "looks paradigm-level")

- What: the gate parses the ADR's prose and decides whether the check
  applies.
- Why rejected: not implementable in shell (ADR-0024's Known issues
  verdict on the same idea); the number threshold + in-band escape is
  the implementable form, with the dishonest escape caught by review
  (Refutation Criteria 2 makes that failure mode this decision's own
  named observable).

## CAVEATS

- This decision does NOT make the answers meaningful — the gate checks
  presence. A vacuous "unchanged" passes `--paradigm-check`. Vacuity
  detection stays with review, armed with the guide's self-check
  ("could a reader who knows only the repo's current default tell
  whether this decision changes it?").
- This decision does NOT decide any of the seven questions — it
  installs the coordinate readout. The repo's current default-assignment
  (log / kernel turn cycle / typed word / turn ticks + cuts / gates /
  mapping table + suites / conversation) is P-answered where relevant
  by ADR-0035 and ADR-0037, not by this ADR.
- The seven-question set is itself derived (the 2026-12-06 survey's
  frame, built from ~50 external sources): a later pass may derive a
  different question set — replacing it is its own decision with its
  own refutation criteria, not a silent template edit.
- The escape line is greppable prose: an ADR quoting the escape line in
  prose (e.g. discussing the check itself) satisfies the grep without
  escaping in the section. Accepted as the fixed-literal gate's known
  limit — the same class as ADR-0024's number-threshold grandfathering.

## Validation

> Per ADR-0014: this ADR proposes an enforcement mechanism (the
> `--paradigm-check` mode of `check_doc_sections.sh`), so it cannot be
> Accepted until the mechanism is implemented and proven to fire on a
> synthetic violation case, with the actual output preserved here.

### Synthetic violation case

Two fictional ADRs in `docs/decisions/proposed/`, each satisfying all
nine universal mandatory sections and both ADR-0024 four-column
sections (so the paradigm violation is isolated), violating the
paradigm check in the two ways the gate distinguishes. Recreated from
this section verbatim:

```markdown
# ADR-0038: Synthetic — the paradigm check section missing entirely

## Status

Proposed

Date: 2026-12-06

## Context

Synthetic violation case A for ADR-0036's Validation section: an ADR
numbered >= 0036 with every mandatory and four-column section present
and NO `## Paradigm Check` at all.

## Decision

Ship without stating any paradigm default-assignment.

## Consequences

### Positive

- None (synthetic).

### Negative

- The decision's paradigm defaults are invisible (synthetic).

### Neutral

- None (synthetic).

## Refutation Criteria

Synthetic file; exists to be rejected by --paradigm-check.

## Regression Clause

Synthetic file; exists to be rejected by --paradigm-check.

## Alternatives Considered

### Alternative 1: none

- What: synthetic placeholder.
- Why rejected: synthetic placeholder.

## CAVEATS

Synthetic file; exists to be rejected by --paradigm-check.

## Known issues

None identified at acceptance time.

## HISTORY

- 2026-12-06: Proposed

## References

- Synthetic case for ADR-0036.
```

Case B (the section present, neither the escape line nor the P-questions)
is Case A with the title line changed to
`# ADR-0039: Synthetic — the paradigm check section present but empty`
and this block inserted immediately before `## Consequences`:

```markdown
## Paradigm Check

This section exists but answers nothing: no escape line, no P1-P7.
```

### Expected enforcement behavior

`scripts/check_doc_sections.sh --check --four-column --paradigm-check`
exits 1, reporting the missing `## Paradigm Check` section for
ADR-0038-synthetic and the seven missing `### P1.`–`### P7.` headings
for ADR-0039-synthetic, and reporting nothing for any ADR numbered
≤ 0035. The wired mode today — plain `--check --four-column` — exits 0
on the same dirty tree, proving the default path is behavior-identical.
The restored tree passes all three flags together.

### Actual enforcement output (preserved on 2026-12-06)

```
$ cp <synthetic case A above> docs/decisions/proposed/ADR-0038-synthetic-paradigm-missing.md
$ <recreate case B from the block above> > docs/decisions/proposed/ADR-0039-synthetic-paradigm-empty.md

$ scripts/check_doc_sections.sh --check --four-column --paradigm-check; echo "exit=$?"
check_doc_sections: 8 missing mandatory section(s) across 38 ADR file(s):
  ADR-0038-synthetic-paradigm-missing.md :: MISSING :: ## Paradigm Check
  ADR-0039-synthetic-paradigm-empty.md :: MISSING :: ### P1.
  ADR-0039-synthetic-paradigm-empty.md :: MISSING :: ### P2.
  ADR-0039-synthetic-paradigm-empty.md :: MISSING :: ### P3.
  ADR-0039-synthetic-paradigm-empty.md :: MISSING :: ### P4.
  ADR-0039-synthetic-paradigm-empty.md :: MISSING :: ### P5.
  ADR-0039-synthetic-paradigm-empty.md :: MISSING :: ### P6.
  ADR-0039-synthetic-paradigm-empty.md :: MISSING :: ### P7.

Mandatory sections (per docs/decisions/TEMPLATE.md):
  - ## Status
  - ## Context
  - ## Decision
  - ## Consequences
  - ## Alternatives Considered
  - ## CAVEATS
  - ## Known issues
  - ## HISTORY
  - ## References
  (+ ## Refutation Criteria and ## Regression Clause for ADR-0024 and later — ADR-0024 four-column mode)
  (+ ## Paradigm Check for ADR-0036 and later — ADR-0036 paradigm-check mode: the section, with either the verbatim escape line or P1-P7)

See: docs/doc-organization.md Part IX (Principle 11) for the rationale.
exit=1

$ scripts/check_doc_sections.sh --check --four-column; echo "exit=$?"    # the modes CI runs today
check_doc_sections: all 38 ADR file(s) have all mandatory sections (four-column mode: ADR-0024 and later also checked for ## Refutation Criteria and ## Regression Clause).
exit=0

$ rm docs/decisions/proposed/ADR-0038-synthetic-paradigm-missing.md docs/decisions/proposed/ADR-0039-synthetic-paradigm-empty.md
$ scripts/check_doc_sections.sh --check --four-column --paradigm-check; echo "exit=$?"
check_doc_sections: all 36 ADR file(s) have all mandatory sections (four-column mode: ADR-0024 and later also checked for ## Refutation Criteria and ## Regression Clause; paradigm-check mode: ADR-0036 and later also checked for ## Paradigm Check).
exit=0
```

Semantics preserved above: the two synthetic violations are reported by
filename and section with exit 1 (ADR-0038: the missing section;
ADR-0039: all seven missing sub-questions); nothing else is reported —
ADR-0036's own escape line and ADR-0037's filled P1–P7 both pass in the
same run (both forms in the tree on day one, per Decision 5); the plain
`--check --four-column` run on the same dirty tree exits 0, so the
default CI path is behavior-identical; the restored tree passes all
three flags.

### CI encoding

The synthetic cases live inline above (recreatable verbatim); they are
not committed — but unlike ADR-0024's slot-available choice, the two
numbers are **retired, not available**: this ADR's Validation record
cites them permanently, and `check_doc_freshness.sh`'s ADR-existence
check (which postdates ADR-0024) fails on any permanently cited
not-yet-real number — under ADR-0024's approach this record would
fail CI until real ADRs happened to claim the slots. The retirement
follows ADR-0015's precedent: the gate exempts `ADR-0038`/`ADR-0039`
by name, and the ADR index header records that no real ADR will ever
carry them. Upon promotion toward Validated: change the
`docs.yml` step
`check_doc_sections (ADR section completeness + ADR-0024 four-column)`
to invoke `scripts/check_doc_sections.sh --check --four-column
--paradigm-check` and update the step name; the synthetic replay then
belongs in the promoting PR's description, mirroring how ADR-0024's
demonstration was preserved.

Executed 2026-12-06: the promoting commit flipped the `docs.yml` step
to `--check --four-column --paradigm-check` under the name
`check_doc_sections (ADR section completeness + ADR-0024 four-column
+ ADR-0036 paradigm check)` and replayed both synthetic cases on the
promoted tree (ADR-0038: the missing `## Paradigm Check` section;
ADR-0039: all seven missing `### P1.`–`### P7.` headings — each exit 1
with exactly the expected findings, nothing else reported; plain
`--check --four-column` on the same dirty tree exit 0; the restored
tree clean in the full mode) — the transcript is preserved in the
promoting commit's description and summarized in `## HISTORY`. The
promotion fires with the regime already exercised twice in the tree:
ADR-0037's filled P1–P7 (the first instrument answers) and ADR-0040's
seven answers with two default-diffs (the first re-assigning entry);
the next paradigm-level ADR to land does so under the enforced
regime.

## Known issues

- **Two number slots retired** (ADR-0038, ADR-0039): the permanent
  citation of the synthetic files in this ADR's Validation record,
  under `check_doc_freshness.sh`'s ADR-existence check, forces the
  retirement — the ADR-0015 pattern, deviating from ADR-0024's
  slot-available choice for the gate-stated reason above. Cost: two
  numbers of a 4-digit space, forever.
- **Escape-literal anywhere-in-file match**: `grep -qF` matches the
  escape line wherever it appears, so an ADR quoting it in prose
  satisfies the gate without an in-section escape. Accepted: the gate
  checks presence, not honesty; review catches the lie (Refutation
  Criteria 2).
- **Number-threshold grandfathering**: the gate keys on ADR number
  ≥ 0036; a backported lower-numbered ADR would escape. Accepted
  (ADR-0024's identical known issue): numbering is sequential and
  repo-controlled.
- **P-answer vacuity**: "unchanged" boilerplate passes the gate;
  mitigation is review-side (the guide's self-check), as with ADR-0024's
  vacuity risk.

## HISTORY

- 2026-12-06: Proposed
- 2026-12-06: Validated — the registered promotion procedure
  executed: `docs.yml` wired to `--check --four-column
  --paradigm-check` (step renamed), both synthetic cases replayed on
  the promoted tree (each exit 1 with exactly the expected findings —
  the missing section for ADR-0038-synthetic, the seven missing
  sub-question headings for ADR-0039-synthetic; plain `--check
  --four-column` on the same dirty tree exit 0; the restored tree
  clean in the full mode), the transcript preserved in the promoting
  commit's description. The promotion fires with the regime already
  exercised twice (ADR-0037's filled answers; ADR-0040's two
  default-diffs) — the first ADR to land under the enforced regime
  is the queue's next protocol-layer arm (the T-W1 landing, per the
  family interrogation's §8 continuation table).

## References

- Code: `docs/decisions/TEMPLATE.md` (the section),
  `docs/decisions/TEMPLATE-GUIDE.md` (the guidance + failure modes),
  `scripts/check_doc_sections.sh` (`--paradigm-check` mode),
  `.github/workflows/docs.yml` (wiring at promotion)
- Related ADRs: [ADR-0024](../validated/ADR-0024-adr-four-column-discipline.md)
  (the template-discipline precedent this ADR follows step for step),
  [ADR-0014](../validated/ADR-0014-validated-stage-and-essence-justified-enforcement.md)
  (the Validated track the promotion follows), [ADR-0035](../proposed/ADR-0035-conversation-kernel-spike.md)
  (the paradigm-level ADR whose Essence Check anticipated the frame),
  [ADR-0037](../proposed/ADR-0037-epoch-journal-tw5.md) (the first filled
  P1–P7, and the epoch suite whose standing enforcement this ADR's
  wiring carries)
- Docs: [the 2026-12-06 paradigm impact survey](../../research/2026-12-06-paradigm-impact-survey.md)
  §2 (the coordinate system) and §6.1 (this landing as the pass's own
  cheapest actionable output)
- External: the survey's §8 verified reading list carries the ~50
  sources the seven-question frame was derived from — this ADR imports
  the repo-derived synthesis, not a single external text
