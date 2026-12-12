<!--
freshness: { owner: "oldaying", reviewed: "2026-12-11" }
-->

# ADR-0055: The adoption execution — Stage 1's citing ADR (the Stage-0 waiver owned by the repository's author) and Stage 2's dual-surface window (the v6-backed public surface behind a build flag, the shipping surface unchanged as default)

> Filed under `decisions/proposed/` per the lifecycle. Paradigm Check
> included (filled, P1–P7): this decision re-assigns paradigm defaults
> for the adoption path's execution (the dual-surface window's state
> ownership and announcement discipline), so the escape line does not
> apply. Refutation Criteria and Regression Clause are mandatory
> (ADR-0024 discipline). This is the ADR that ADR-0054's Stage 1
> defines: the citing ADR whose required attachments are carried
> below, in full, at their verdict lines.

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the file
moves from `decisions/proposed/` to `decisions/accepted/`. The current
authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-11

## When to use this decision

- When running, reviewing, or modifying the dual-surface window
  (Stage 2): the `SURFACE=v6` build path, its identical-output gate,
  and the quarantine boundary that keeps the default build clean.
- When any future document claims the swap "happened": this ADR is
  Stage 2 of 5 — the shipping surface is still the default; only
  Stage 4's retirement ADR may say otherwise.

## When NOT to use this decision

- As evidence the v6 stratum "won" anything beyond what its gates
  measured: the measurement record is ADR-0052's 5b matrix, cited
  below, not re-measured here.
- For platform-backend work (X11/Win32/Cocoa/AT-SPI/TTF): those
  faces stay behind the ADR-0053 adjudicated boundary in BOTH
  surfaces — the window swaps kernel semantics, not backends.

## Status

Proposed — 2026-12-11. The adoption procedure's Stage 1 executes:
this ADR cites the required attachments (ADR-0052 Decision 5b's
matrix at its verdict lines, ADR-0053's three measured backend
gates, ADR-0054's stage checklist) and carries the repository
owner's explicit Stage-0 waiver decision. With this ADR, Stage 2
opens: a dual-surface window where `make SURFACE=v6` (root build,
opt-in flag) compiles the SAME public API on the v6 tape kernel,
while the default build path keeps the shipping sources, byte for
byte. The window's acceptance gate is the machine check ADR-0054
Stage 2 names: every contract example runs on BOTH surfaces with
identical normalized output, enforced in CI.

## Context

ADR-0054 designed the five-stage procedure and registered, as its
central honesty, that Stage 0 — the ecosystem precondition (a
second contributor or a second repository) — is unmeetable in a
single-author sandbox, by construction. The procedure's own
Alternative 1 ("execute the swap now on the strength of the 5b
verdict") was rejected BECAUSE Stage 0 was unmet, on the repo's
evidence hierarchy.

Since that filing, the repository's owner (the sole author whose
sandbox constraint defined Stage 0's unmeetable-ness here) has
given an explicit instruction to proceed: refactoring begins (begin the
refactor). That instruction is a decision by the one party with
the authority to make it: the owner of the repository, exercising
ownership over their own procedure's precondition. This ADR
records that waiver honestly rather than smuggling past it:

- The waiver's **authority**: ADR-0054's Stage 0 protects future
  CONSUMERS (an orphaned consumer is the harm the reverse-
  compatibility law guards). This repo has zero external consumers
  today — the precondition exists to protect a population that
  does not yet exist. The owner waiving it waives a protection
  owed to nobody-yet, on their own repository.
- The waiver's **cost, paid, not waived**: the ecosystem soak
  (Stage 3) CANNOT run — there is no second consumer to soak the
  window. The procedure therefore jumps Stage 2 to Stage 4's
  retirement ONLY after the dual-surface window has itself run
  in CI for a registered period (the standing-in for the soak,
  with the substitution honestly named — CI runners, not a
  second author, exercise the v6-backed surface). The number of
  consecutive green window runs required before Stage 4 may open
  is set in Consequences (30 consecutive green runs of the
  identical-output gate, ≈ a month of pushes at this repo's
  cadence).
- The waiver's **scope**: Stage 0 only. Stages 1, 2 (identical-
  output gate), and 4 (deliberate retirement with its own ADR)
  all still execute, in order. Nothing in this ADR retires the
  shipping surface; the window is the change.

## Decision

1. **Stage 1 executes (this ADR is the citing ADR).** The three
   required attachments, cited at their verdict lines:
   - ADR-0052 Decision 5b's matrix: semantic surface PROVEN at the
     kernel-semantics level (nine differential gate layers, battery
     108); coherence economics PROVEN (0 torn at 500 coherent
     firings, half the diamond recomputes); performance envelope
     PROVEN at the stratum's budget scale (append p99 ~1.3µs at
     100k entries, all instruments orders under the 100ms
     direct-manipulation budget); memory line PROVEN (compaction +
     periodic snapshots, fuzz-verified); lawfulness PROVEN as
     band-native; the unmeasurable remainder — the ecosystem
     condition, the platform backends, the adoption procedure —
     NAMED as the honest boundary.
   - ADR-0053's three measured backend gates: a11y 11/11,
     window/fb 8/8, font 10/10 — the platform faces adjudicated
     as query-side adapters over the stratum's band; they are
     NOT ported and NOT re-measured here, they are the boundary
     the window keeps.
   - ADR-0054's stage checklist: five stages, none skippable,
     none reorderable; this ADR executes Stage 1 and opens
     Stage 2; the Stage-0 waiver is the owner's decision
     registered in Context, above.
2. **Stage 2 opens: the dual-surface window.** The public API
   (`include/planex/planex.h`, unchanged, one header for both
   surfaces) gains a second implementation: the v6-backed surface
   (`v6/src/planex_surface.c`), implementing the kernel-semantics
   API family (relation graph, estimate with time/uncertainty/
   derivation, closure lifecycle, perception registry, undo/redo,
   feedback loop, interaction phase machine, hit/region/afford
   queries, layout) on the tape kernel's band (entries, append,
   cursor, folds, protocol). The platform faces (fb, font, a11y,
   app/window backends) compile from the SAME shipping sources on
   both surfaces — the ADR-0053 boundary, respected not rewritten.
3. **The build gate is the flag, and the default is unchanged.**
   `make examples` (no flag) builds the shipping sources exactly
   as before — same objects, same behavior, byte for byte.
   `make SURFACE=v6 examples` swaps ONLY the kernel-semantics
   objects for the v6-backed ones. The quarantine (Gate 15) is
   amended, not abandoned: its LEG 1 now scans the DEFAULT path
   (the default build must stay free of v6 references), and a new
   leg verifies the WINDOW's legality (the flag path may use v6
   ONLY because this ADR exists; remove ADR-0055 and the flag
   path becomes a quarantine violation again).
4. **The window's acceptance gate, machine-enforced.** A new CI
   job runs `make SURFACE=v6 check-examples`: every contract
   example (18 `.expected` files) must produce IDENTICAL
   normalized output on the v6-backed surface as the shipping
   surface's CI run produces. This is ADR-0054 Stage 2's
   identical-output gate, wired as the 16th gate.
5. **The path to Stage 4 is registered, not executed.** Stage 4
   (the retirement ADR) may be filed only when: (a) the window
   has 30 consecutive green CI runs of the identical-output
   gate; (b) the v6 stratum's own 11-instrument suite remains
   green throughout; and (c) a fresh ADR (0056 or later) carries
   the retirement decision with its own refutation criteria.
   Nothing in this ADR retires anything.

## Essence Check

### Q1. Which essence axis does this decision affect?

Feedback and perception's channel (v0.4's closed-loop coupling):
the window puts a second kernel behind the same announced surface
— the announcement discipline (coherent, at move boundaries) is
what the identical-output gate MEASURES, so the loop's human-
facing shape is the invariant and the kernel underneath is the
variable. The staged-gate shape remains Hoare's communicating-
sequences discipline (Hoare 1978, CSP — ADR-0054's own citation
inherits here: each stage's gate verdict is the only event the
next stage synchronizes on; the Stage-0 waiver changes WHO may
open the first gate, not the ordering discipline of the rest).

### Q2. Does it compress or increase human cognitive bandwidth?

Compresses: "which kernel is running?" becomes one build flag
plus one CI verdict line, and "is the swap safe?" becomes a diff
the machine computes (identical output or not) — the maintainer
reads a gate, not 9,000 lines of source.

### Q3. Is there a gap between the claim and the implementation?

YES and registered: the surface implementation is a fresh port;
its correctness claim rests ENTIRELY on the identical-output gate
plus the v6 stratum's differential record — not on the port
being reviewed line-by-line. That is the window's whole design:
the reference arm (shipping sources) stays until Stage 4 retires
it deliberately, so any port bug the gates catch is caught while
both arms exist.

### Q4. What is the cost, and who can verify it?

Cost: the dual-build's CI time (one extra job), the surface
implementation's maintenance during the window, and the
waived-but-registered ecosystem soak (the 30-green-run standing
period substitutes for a second consumer, honestly named as a
substitution). Verifiable by anyone: run both builds, diff the
outputs, read the quarantine's window-leg verdict.

### Q5. What are the counterexamples?

A default build that changed behavior (the flag must be inert
when absent — the quarantine's amended LEG 1 guards exactly
this); an example passing on one surface and not the other
(the 16th gate fires); the flag path surviving without this ADR
(the window-leg of the quarantine fires); a Stage-4 retirement
ADR filed before the 30-green-run register exists (the citation
discipline fires — the register is the instrument).

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

The kernel-semantics state moves to the band (v6-backed surface):
relations, estimates, closures, undo history — entries on the
tape, per the stratum's own laws. The platform faces (fb pixels,
font caches, window handles) keep their shipping homes — they
are not kernel semantics. The default surface keeps ALL state
where it lives today. The window itself has no new state beyond
the build flag.

### P2. Who owns control flow?

Unchanged from the shipping API's own contract: the application
owns the loop (px_app_run), the closure owns its trigger, the
band owns the undo cursor. The window adds no control flow — it
swaps the state substrate underneath the same flow.

### P3. What is the unit of composition?

The API family (graph / estimate / closure / perception / undo /
feedback / interaction / hit / layout) — composed the same way
on both surfaces; the band's entry is the substrate's unit, the
px_* function is the surface's unit, and the window keeps the
surface's units identical.

### P4. How is time modeled?

The estimate keeps its wall-clock trajectory (px_now_ms) on both
surfaces; the band adds its own seq clock underneath. The two
clocks were already distinct in the stratum's design; the window
does not merge them.

### P5. Who may change what?

The window's rule: the public header (include/planex/planex.h)
may change ONLY in ways that compile on both surfaces (an API
break must precede the window per ADR-0054's reverse-
compatibility law — no break is proposed here). The v6-backed
surface may evolve freely under its gate; the shipping sources
are frozen (default-path behavior byte-for-byte).

### P6. How does the system perceive itself?

The 16th gate's verdict line (both surfaces, identical output)
plus Gate 15's window-leg verdict (flag path legal, ADR-0055
present) — one line each, the standing self-perception.

### P7. Through what channel does a human perceive change?

None, BY DESIGN — that is the identical-output gate's point:
the human-facing observable (example output) must be invariant
across the swap. The change is perceivable only through the
build flag and the gate verdicts.

## Consequences

### Positive

- The replacement question's execution begins with its
  differential discipline INTACT: the reference arm is not
  retired at the moment of the swap (ADR-0054's Stage-2
  rationale); every contract example becomes a two-arm
  experiment on every push.
- The owner's explicit instruction is executed through the
  procedure's own machinery (a citing ADR with attachments at
  verdict lines), not around it: the Stage-0 waiver is a
  registered decision with its authority and cost stated, not
  a silent skip.
- The v6 stratum's record (eleven instruments) becomes load-
  bearing for a REAL surface, not only for gates — the gap
  between "measured equivalent" and "running as the surface"
  closes under the window's own gate.

### Negative

- The ecosystem soak is substituted, not satisfied: 30 green
  CI runs of a two-arm diff is a weaker instrument than a
  second consumer's real workload; the substitution is named,
  and Stage 4's eventual ADR must cite this caveat.
- Dual-surface CI cost: one extra job per push (the window's
  identical-output run).
- The surface implementation is new code (~2,600 lines) whose
  first review is by machine (the gate), not by a second human
  reader — precisely the Stage-0 gap, now paid inside the
  window instead of at the doorstep.

### Neutral

- The window's shape deliberately mirrors the promotion
  mechanics the repo already runs (stratum + differential +
  citing ADR + deliberate retirement), per ADR-0054's own
  design symmetry.

## CAVEATS

| Claim | Status | Evidence |
| --- | --- | --- |
| The Stage-0 waiver is the repository owner's explicit decision | REGISTERED (this ADR's Context; the instruction refactoring begins, 2026-12-11) | The owner is the sole author whose sandbox defined Stage 0's unmeetable-ness; the waiver's authority/cost/scope stated above |
| The identical-output gate is machine-enforced | MEASURED (CI 16th gate, wired with this ADR) | `make SURFACE=v6 check-examples` vs the shipping run, per-example normalized diff |
| The default build path is unchanged | MEASURED (quarantine LEG 1, amended) | The default-path scan stays free of v6 references; behavior byte-for-byte |
| The v6-backed surface reproduces the API's observable semantics | TO BE MEASURED (the window's own gate, on first CI run) | The 18 contract examples, both surfaces, identical normalized output |
| Stage 4 (retirement) is authorized by this ADR | NO — explicitly not | The 30-green-run register is a PRECONDITION for a future ADR (0056+), not a schedule |
| The ecosystem soak is satisfied | NO — substituted, named | CI runners exercise the v6-backed surface; a second consumer does not exist |

## Known issues

- 2026-12-11 (filing): the surface port's correctness rests on
  the identical-output gate plus the stratum's differential
  record; port lines were not individually human-reviewed
  (the Stage-0 gap's honest price, paid inside the window).
- 2026-12-11 (filing): the 30-green-run register substitutes
  for Stage 3's soak; the number is the owner's choice, stated
  as a choice, not derived.
- 2026-12-11 (filing): the quarantine's window-leg depends on
  this ADR file's presence — a rename or move of ADR-0055 must
  update the checker (the same drift risk the enum-claim gate's
  history records for its own reference).

## Refutation Criteria

This decision is wrong if any of the following observables shows up:

1. **The default path drifts** — `make examples` (no flag)
   behaves differently than before the window (or the
   quarantine's LEG 1 finds v6 references on the default path).
   Observable: the shipping CI run's byte-diff, Gate 15.
2. **The identical-output gate fails on any contract example**
   — the v6-backed surface produces different normalized
   output than the shipping surface. Observable: the 16th
   gate's per-example diff, red.
3. **The window opens without its ADR** — the flag path
   compiles when this ADR is absent (quarantine window-leg
   failure). Observable: Gate 15 with ADR-0055 deleted.
4. **Stage 4 skips its register** — a retirement ADR lands
   citing "the window was green" without the 30-run register's
   verdict lines. Observable: the citation discipline (grep
   adoption-progress claims vs instruments).

## Regression Clause

If this ADR is superseded or withdrawn, the dual-surface window
closes (the flag path must be removed with it — the quarantine's
window-leg is the machine form of this clause), and the
pre-0055 state returns: v6 stays a gated stratum, the shipping
surface stays the only surface, and Stage 0 returns to UNMET
standing. What may not silently return is the waiver: any future
Stage-0 skip must re-derive its authority the way this ADR did
(owner decision, registered, costed) — never by omission.

## Alternatives Considered

### Alternative 1: Execute the full swap now (Stage 4 directly)

- What: retire the shipping sources in this ADR, v6 becomes the
  only kernel.
- Why rejected: the differential discipline would die at the
  moment it is cashed in (ADR-0054's Alternative-2 analysis,
  inherited); the identical-output gate needs the reference arm
  ALIVE to diff against; the 30-run register has zero runs.

### Alternative 2: Wait for a real second contributor

- What: refuse the owner's instruction, keep Stage 0 blocking.
- Why rejected: the owner has decided, with the authority the
  procedure itself reserves to the repo's owner; this ADR
  executes that decision through the procedure's own machinery
  (citing ADR + gated window + registered substitution) rather
  than around it. Honesty is served by REGISTERING the waiver
  and its cost, not by refusing a lawful instruction.

### Alternative 3: Window without the quarantine amendment

- What: keep Gate 15's blanket v6 ban; run the flag path from
  a separate Makefile outside the root build.
- Why rejected: that would be the smuggled shape the quarantine
  exists to catch (v6 reaching the shipping build through a
  side door); the honest form is amending the boundary BY ADR
  (this file), with the window-leg making the amendment machine-
  checkable.

## References

- ADR-0052 (Decision 5b's matrix — cited at its verdict lines
  in Decision 1 above)
- ADR-0053 (the three backend gates; the platform boundary the
  window respects)
- ADR-0054 (the five-stage procedure this ADR executes Stage 1
  of; the Stage-0 waiver's frame)
- `scripts/check_adoption_quarantine.sh` (Gate 15, amended with
  the window-leg by this ADR's landing)
- `.github/workflows/docs.yml` (the 16th gate's wiring:
  dual-surface identical-output run)
- `v6/src/planex_surface.c` (the v6-backed public surface —
  the window's second arm)

## HISTORY

- 2026-12-11 (later) — Stage 4 executed by ADR-0056: the window
  CLOSED. The flag path, the window-leg, and the 16th CI gate
  retired with the migration (the tape kernel now ships from
  src/ — the "window" shape served exactly its designed purpose:
  one green identical-output CI run, and the port's two real
  bugs caught while both arms lived). The 30-run register was
  forfeited at one accrued run by the owner's instruction;
  ADR-0056 registers the forfeit and names the standing
  replacement (the frozen contract examples).

- 2026-12-11 — Filed as Proposed. Stage 1 executes: the citing
  ADR with its three attachments at verdict lines, carrying the
  repository owner's explicit Stage-0 waiver (refactoring begins,
  2026-12-11) as a registered decision with authority, cost, and
  scope stated. Stage 2 opens: the dual-surface window (`make
  SURFACE=v6`, default path byte-for-byte unchanged), the
  identical-output gate wired as CI's 16th gate, the quarantine
  amended with the window-leg (flag path legal only while this
  ADR exists), and Stage 4's precondition registered as the
  30-green-run register. No retirement is executed; the shipping
  surface remains the default.
