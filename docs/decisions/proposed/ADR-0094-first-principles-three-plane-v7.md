# ADR-0094: The first-principles re-derivation — a three-plane architecture (v7)

## Status

Proposed (2026-12-21)

## Context

The user's direction (2026-12-21) is explicit: Planex is a GUI library that
takes "deriving the essence of UI" as its first principle; it is walking a
road no one has walked, failure is acceptable, and the fallback is to start
over. This ADR therefore does NOT start from the current seven-abstraction
surface and ask "what should change". It starts from the essence layers
([ui-essence-layers.md](../../concepts/background/ui-essence-layers.md)),
derives the architecture the layers imply, and only then asks what the
current codebase has that the derivation needs.

The derivation's premises, each with its primary source:

1. **UI bridges two gulfs.** Norman, *The Psychology of Everyday Things*
   (Basic Books, 1988), Chapter 3, "Seven Stages of Action" — the gulfs of
   execution and evaluation. Every UI mechanism exists to narrow one of
   these two gulfs. Nothing else in the UI is load-bearing.
2. **The medium is a conversation.** Winograd & Flores, *Understanding
   Computers and Cognition* (Addison-Wesley, 1986), Chapter 5 — language
   acts as the unit of interaction; a conversation is a sequence of
   committed acts, not a stream of states.
3. **Presentation is a fold over the acts.** The event-sourcing canon
   (Fowler, "Event Sourcing", December 2005) and the monoid fold laws
   (Bird & de Moor, *Algebra of Programming*, 1997, Ch. 6) — the state
   you can *see* is a fold over the committed act log, which is exactly
   what the current band kernel already implements.
4. **Essence survives; accident is discarded.** Brooks, "No Silver Bullet",
   IEEE Computer 20(4), April 1987 — the essence/accident split is the
   license to discard current code where the essence says otherwise.

From these premises, three planes fall out — and the current architecture
maps onto them unevenly, which is the finding this ADR records.

## Decision

Planex v7 is organized as three planes with strict one-way dependencies.
Each plane is named after the gulf it narrows, not after a data structure:

```
PLANE 1 · ACT     (gulf of execution)      intent → commitment
    px_act_commit() — the ONLY mutation entry in the library.
    The band. Undo cursor. Intent compilation.
    Dependents: everything. Dependencies: nothing.
                  │  acts are immutable once committed
                  ▼
PLANE 2 · MEANING (both gulfs)             acts → structure
    Relation · Estimate · Closure — the graph/semantics fold.
    Pure functions of the committed prefix. No clock, no I/O.
    Dependents: plane 3. Dependencies: plane 1 (read-only).
                  │  queries return immutable answers
                  ▼
PLANE 3 · PRESENT (gulf of evaluation)     structure → pixels/input
    Perception · px_loop · backends · layout · shaping · hit.
    The only plane allowed to talk to the OS. Derived, rebuildable.
    Dependents: none. Dependencies: planes 1+2 (read-only).
```

**The four rules that make this a derivation, not a relabeling:**

1. **One-way only.** Plane N may call plane <N; never upward. A plane-3
   file that needs a plane-2 answer asks plane 2; it may not mutate plane 1
   to make the answer convenient. (Parnas 1972, CACM 15(12): design around
   the decision likely to change — plane boundaries are chosen so the
   likely change, a backend swap, disturbs only plane 3.)
2. **Plane 1 is closed.** `px_act_commit` is the single mutation gate. The
   v6 band already satisfies this; v7 makes it *the contract* rather than
   an implementation detail. Everything else in the library is a pure
   function of committed acts. (Fowler 2005; the closure discipline the
   108-law battery already freezes.)
3. **Plane 2 owns no state.** Relation/Estimate/Closure become pure folds
   with explicit cache *policies* (cache is an accident of performance —
   Brooks 1987 — and is declared, not hidden). The current `px__band()`
   lazy-init singleton stays as plane 1's glue, per ADR-0092's
   single-responsibility glue rule.
4. **Plane 3 is rebuildable.** Any plane-3 artifact (a shaped run, a solved
   layout, a rendered frame) can be discarded and reconstructed from
   planes 1+2 without observable difference. (The lambda-architecture
   ground-truth rule: Marz, *Big Data*, Manning 2015, Ch. 9 — serving
   layers are rebuildable from the log; here the log is the band.)

**What this does to the current codebase — the honest ledger:**

| Current thing | v7 disposition |
| --- | --- |
| Band kernel, undo cursor, intent compilation (§ the monolith's ports) | **Kept verbatim** — already plane 1 |
| Relation, Estimate, Closure families | **Kept, re-labeled** plane 2; caches get declared policies |
| Perception, px_loop, hit, layout, feedback, interaction families | **Kept, re-labeled** plane 3 |
| The nine `px__` internal faces (ADR-0092's audit) | **Rationalized** — each face is re-registered with its plane pair (`px__` names gain plane tags in the internal headers) |
| `px__perception_clear_all_caches` (inherited dead symbol) | **Retired** via ADR-0093's deprecation cycle — first exercise of that system |
| Seven-abstraction *count* | **Demoted from architecture to documentation.** The seven abstractions remain an excellent mental model (and stay in the docs); they stop being the structural claim. The structural claim is now "three planes, one-way" |

The last row is the real decision. The seven-abstraction surface was the
architecture; v7 demotes it to a *view*. This is not because the seven are
wrong — it is because a count of abstractions cannot be a dependency rule,
and every failure mode this repo has audited (the 2891-line monolith, the
internal-face escapes, the undeclared-symbol drift) is a dependency-rule
failure, not an abstraction-count failure.

## Essence Check

1. **Physical**: unchanged — plane 3 still owns every OS surface; nothing
   new is required of the platform.
2. **Cognitive**: sharpened — each plane now *is* one gulf-narrower;
   mapping UI concepts to planes is mapping them to the gulf they serve.
3. **Semantic**: unchanged — acts and their relations remain the medium;
   plane 2 is the conversation's grammar, made explicit.
4. **Behavioral**: sharpened — affordance queries are plane-2 answers fed
   to plane-3 presentation; the planes force the question "which gulf does
   this affordance narrow?" for every widget.
5. **Structural**: the change itself — three planes, one-way, rebuildable
   top. This is the layer list that the essence layers have been pointing
   at all along.

## Verification

- [ ] A `scripts/check_plane_deps.sh` that greps each family file for
      cross-plane calls and fails on any plane N→M with M<N violation.
      Wire it into CI as a job (the same shape as ADR-0091's gate).
- [ ] The internal headers split by plane: `act_internal.h` (plane 1),
      `meaning_internal.h` (plane 2), `present_internal.h` (plane 3) —
      each `px__` face declared in exactly the header of its plane pair.
- [ ] The 157-symbol public baseline re-audited after relabeling: `nm`
      diff must be empty (relabeling is internal; the public face of
      ADR-0055's surface is untouched).
- [ ] The 41/41 suite and the 108-law battery re-run green.
- [ ] `px__perception_clear_all_caches` retired through the ADR-0093
      window (its own commit; the retirement check job verifies).

## Consequences

**Positive.** The architecture becomes falsifiable in the direction that
mattered: dependency direction is checkable by script, so "god file"
recurrence and internal-face escape become CI failures, not audit
findings. The essence layers gain a structural corollary — every layer-1
essence claim now has a plane to live in. Backend work (plane 3) and
kernel work (plane 1) can proceed in parallel without negotiating a
contract, because the contract is the one-way rule.

### Negative

The seven-abstraction branding loses architectural status; docs that
present the seven as *the* structure will need revision passes
(registered below as a known cost, not hidden). The plane relabeling
touches every family file's banner comment — a wide, shallow diff of
exactly the kind ADR-0092's leg discipline was built for, and until
the verification milestones land, every reader must be told the
relabeling is direction, not shipped fact — a second claim to keep
honest in a repo already dense with claim/reality pairs.

**Neutral but real.** This is v7 on paper before it is v7 in code. The
ADR is deliberately a *direction* commit: the checks above are the
milestones that promote it from direction to architecture, and until
they land the current structure remains the shipping truth. Nothing in
this ADR licenses pretending the relabeling has happened.

## Known issues

- **Issue**: the perception cache *policy* declarations (rule 3) are
  specified but not yet written. **Why accepted**: they block the
  plane-2 header split, not the CI gate — the dependency rule itself is
  already checkable. **Tracking**: scheduled follow-up work.
  **Mitigation**: none needed for callers; the gate does not depend on
  the policy layer.
- **Issue**: the docs' seven-abstraction framing appears in `README.md`,
  the tutorials, and three concept files. **Why accepted**: the revision
  pass is scheduled as follow-up work with its own checklist, not
  smuggled into this ADR. **Tracking**: the docs revision checklist.
  **Mitigation**: docs that need the current frame cite this ADR.

## Alternatives Considered

### Alternative 1: keep the seven abstractions as the architecture

Rejected. An abstraction count is not a dependency rule; it cannot be
checked by script, and the audit trail (ADR-0089's drift round,
ADR-0092's split) shows the failure class is dependency-direction,
which the seven never constrained. The strongest form of this
alternative — "wait for the docs revision, keep the seven as the
headline" — was also considered and rejected for the same reason: a
headline that cannot fail cannot be corrected.

### Alternative 2: radical rewrite from zero

Rejected *for now* (the user's "failure is acceptable" license is
noted and kept in reserve): the ledger above shows ~85% of current
code already satisfies its plane's rules; discarding it would discard
verified behavior (the 41/41 and the 108-law battery) for no
derivational gain. The license to start over is exercised *if* the
verification milestones above fail — that is precisely what the
refutation criteria encode.

### Alternative 3: hexagonal / ports-and-adapters (GoF-independent variant)

Rejected as *primary* naming: it has one seam (domain vs adapters);
the essence derivation yields two seams (act/meaning, meaning/present)
because the gulfs of execution and evaluation are different gulfs.
Adopted as a *sub-pattern* inside plane 3 (the existing backend
adapter discipline, canon C3).

## Refutation Criteria

This ADR is refuted, and v7 abandoned, if any of the following hold after
the verification milestones land:

- `check_plane_deps.sh` cannot be written to pass without special-casing
  more than three call sites (i.e., the one-way rule is not actually
  true of the code we have, and propping it up costs more than the rule
  buys);
- the plane-2 header split forces a public-symbol change (the 157
  baseline breaks) — then the planes are not internal relabeling and the
  claim "no public break" was wrong;
- the suite or battery fails after relabeling and the fix requires
  weakening a test (a dependency rule that needs weakened tests to
  survive is not a rule).

In any of these cases: revert to ADR-0092's structure (the revert point
is this ADR's parent commit), record the failure in a successor ADR with
the evidence, and take the user's standing license — start over — as the
next ADR's premise instead.

## Regression Clause

If any later change claims "three planes" but violates one-way (a
plane-3 file mutates the band), that change is out of architecture until
it either fixes the direction or files an ADR that supersedes this one.
The CI gate is the enforcement, per the Verification section. This clause
binds exactly like ADR-0092's regression clause bound the split.

## Paradigm Check

### P1. Where does state live?

Headers relabeled inside src/ — state lives in the same seven
abstractions it always did; public API (planex.h) untouched; the
157-symbol baseline is re-audited, not redefined. If it breaks, the
ADR is refuted (see criteria).

### P2. Who owns control flow?

Plain C17, no new dependencies, no new build dialects; the plane check
is a shell script + CI job, same shape as existing gates.

### P3. What is the unit of composition?

Both build tracks (make, cmake) carry the relabeled files;
check-build-sync holds at every step.

### P4. How is time modeled?

Unchanged by this ADR — the planes relabel ownership, not time. The
nm baseline, the 41/41 suite, the 108-law battery, and the new
plane-dep check each get their own verification milestone above.

### P5. Who may change what? (the permission model)

The one-way rule IS the permission model, now checkable: plane N may
call plane <N, never upward. The trade-off (seven-as-architecture vs
three-planes) is argued in Decision and Alternatives — not buried.

### P6. How does the system perceive itself?

The three refutation criteria each name their observable
(special-case count, baseline break, weakened tests) and their revert
point.

### P7. Through what channel does a human perceive change?

This ADR claims a *direction* with milestones; it explicitly does not
claim the relabeling has happened. The Known issues section carries
the honest gaps.

## CAVEATS

- The ~85% satisfaction figure in the Alternatives section is an
  estimate from the ADR-0092 audit's call-edge map (9 families, 3
  cross-family edges, all downward); it is a reasoned estimate, not a
  measurement, and is labeled as such here.
- "Failure is acceptable" is recorded as the user's standing direction;
  this ADR exercises it only through the refutation path, not
  preemptively. Starting over remains available but is not the default.

## References

- Norman, D. *The Psychology of Everyday Things*. Basic Books, 1988. Ch. 3.
- Winograd, T. & Flores, F. *Understanding Computers and Cognition*.
  Addison-Wesley, 1986. Ch. 5.
- Fowler, M. "Event Sourcing". martinfowler.com, December 2005.
- Bird, R. & de Moor, O. *Algebra of Programming*. Prentice Hall, 1997. Ch. 6.
- Brooks, F. "No Silver Bullet: Essence and Accidents of Software
  Engineering". *IEEE Computer* 20(4):10–19, April 1987.
- Parnas, D. "On the Criteria To Be Used in Decomposing Systems into
  Modules". *CACM* 15(12), December 1972.
- Marz, N. *Big Data*. Manning, 2015. Ch. 9.
- Evans, E. *Domain-Driven Design*. Addison-Wesley, 2003. Ch. 14.
- Internal: [ui-essence-layers.md](../../concepts/background/ui-essence-layers.md);
  [architecture-canon.md](../../concepts/background/architecture-canon.md)
  (companion, same date); the machine-checkable plane registry backing
  the plane-deps check: plane-registry.md (`../../reference/plane-registry.md`, in the archive tag);
  ADR-0055, ADR-0092, ADR-0093.

## HISTORY

- 2026-12-21 — Proposed.
