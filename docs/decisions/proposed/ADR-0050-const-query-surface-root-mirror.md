<!--
Document freshness — every ADR carries this metadata block (research basis:
Software Engineering at Google Ch. 10 "Documentation", the freshness:{owner,
reviewed} pattern). CI (planned: see doc-organization.md Part IX, Principle 13)
flags ADRs whose reviewed: date is older than 12 months for re-review.
-->
<!--
freshness: { owner: "oldaying", reviewed: "2026-12-07" }
-->

# ADR-0050: The root engine's query surface — the ADR-0049 mirror: fourteen pure queries const-correct on the shipping API, the instrumented graph family carved out and measured, the borrowed-handle line drawn

> Filed under `decisions/proposed/` per the lifecycle. This decision
> lands on the SHIPPING API (the first const-motion there since v0.5's
> estimate-query wave), and it is the TENTH ADR under the enforced
> paradigm-check regime (ADR-0036's promotion wiring). No Paradigm
> Check default moves: all seven answers stand unchanged, each
> honestly re-stated. Its provenance is ADR-0049's own D5 genre rule —
> contract-shaped review fixes get ADRs — applied to the mirror
> observation that ADR-0049 recorded but explicitly left out of scope:
> "the root engine's own query surface is untouched by this landing."
> This ADR is that landing's complement: the same audit, run on the
> other tree, by the same rules.

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-07

## When to use this decision

This decision applies to the shipping API's query surface: the pure
read-only queries declared in
`include/planex/planex.h` (`../../../include/planex/planex.h`, in the archive tag),
`include/planex/fb.h` (`../../../include/planex/fb.h`, in the archive tag), and
`include/planex/window.h` (`../../../include/planex/window.h`, in the archive tag); the
graph-walk query family in
[`src/relation.c` ↔ retired at 32d520f](https://github.com/oldaying/Planex/blob/32d520f/src/relation.c) /
[`src/hit.c` ↔ retired at 32d520f](https://github.com/oldaying/Planex/blob/32d520f/src/hit.c) (the instrumented carve-out); and the
borrowed-handle getters (`px_window_fb`, `px_breakdown_get`,
`px_afford_at`, the focus walkers). Anyone adding a public query to the
shipping engine, embedding Planex behind a read-only view, judging
whether a query belongs in the const set, or reviewing a future
observation about the query surface applies this ADR.

## When NOT to use this decision

This decision does NOT govern `conv/` (ADR-0049 owns that surface;
the quarantine stands), does NOT change any query's semantics, return
values, or observable behavior (the CV battery asserts the OLD values
through the NEW signatures — zero tests were modified to compensate),
does NOT const the instrumented graph family (the carve-out is the
decision, not an omission — see D2), does NOT const the
borrowed-handle getters (see D3), does NOT change the root battery's
flag set (the conversion-family posture is a separate standing item,
already landed at the source level in this same window), and does NOT
set a precedent that every future const-qualification needs an ADR —
D5 states the bar: new queries land const by default (a one-line
addition to an existing landing); what needs an ADR is a CHANGE to an
existing public contract, which is what this landing is.

## Status

Proposed — 2026-12-07.

## Context

ADR-0049 moved `conv/`'s 28 pure queries to `const cnv*` and carved
out its two instrumented queries with the rule that "the query IS the
measurement." Its When-NOT section drew the boundary explicitly: "the
root engine's own query surface is untouched by this landing." The
standing quality ledger's out-of-quarantine list named the mirror as
the next item, and the post-sprint kernel unfreeze is the moment it
comes due.

The audit (this landing's own work, not an import): 126 public
functions across the shipping headers take at least one non-const
`px_*` pointer. Body-by-body verification sorts them into three
classes:

1. **Mutators and lifecycle** (the large majority — setters, triggers,
   observers, frees, draws, backend operations). Not in scope: const
   would be false.
2. **The instrumented graph family.** `px_has_relation`,
   `px_query`, and `px_query_for` walk the edge list, and every walk
   advances `g_px_edges_walked` — the v0.7 Line 2 propagation
   accounting (the same regime `px_relation_edges_walked()` publicly
   reads, the leak-budget era's measurement instrument). The afford
   family (`px_region_affords_closure/process/estimate`,
   `px_afford_at`, the compile walkers, `px_afford_forms_scan`) rides
   `px_query` and inherits the instrumentation. This is the root
   tree's own D2 class, discovered by the audit rather than imported:
   the query IS the measurement, and a const signature would hide the
   one write it performs.
3. **Pure queries.** Fourteen functions whose bodies are pure reads of
   the object, returning values: the estimate sampler (v0.5's purity
   wave consted `px_estimate_value`/`_now`/`_is_animating` but left
   the sampler non-const), the breakdown counter, the three font
   metrics, the fb dump and BMP writer (I/O side effects, zero object
   writes), the perception-registry matcher (the estimate is only
   compared), and the six per-backend window state queries.

## Decision

### D1. The fourteen pure queries are const-correct, in one motion

Every public query whose body is a pure read of its primary object now
takes a const-qualified pointer to it:

- **Estimate (1)**: `px_estimate_sample(const px_estimate*, double)` —
  v0.5's purity contract completes; the sampler computes the eased
  value without caching, exactly like its already-const siblings.
- **Breakdown (1)**: `px_breakdown_count(const px_actor*)` — the
  actor is only compared against the registry list.
- **Font (3)**: `px_font_line_height/ascent/descent(const px_font*)` —
  both implementations (the builtin and the FreeType chain) read
  cached metrics.
- **Framebuffer (2)**: `px_fb_dump_ascii(const px_fb*)` and
  `px_fb_save_bmp(const px_fb*, const char*)` — pixel reads; the BMP
  writer's side effect is the file, not the framebuffer.
- **Perception registry (1)**: `px_perceptions_for_estimate(const
  px_estimate*, int*)` — the estimate is only an identity compared
  against registered inputs; the returned array is fresh memory.
- **Window (6, × four backends)**: `px_window_width`, `_height`,
  `_scale`, `_fb_width`, `_fb_height`, `_should_close` — all
  `const px_window*`, in `headless.c`, `x11.c`, `win32.c`, and
  `cocoa.c` alike (24 implementation sites plus `x11.c`'s two `phys_w`
  / `phys_h` helpers, const-cascaded with them).

Source-compatible for every caller in the tree (non-const arguments
bind to const parameters implicitly; no function-pointer alias of any
of the fourteen exists — verified repo-wide), and ABI-identical (a
parameter's top-level const is not part of C's linkage).

### D2. The instrumented carve-out — the graph-walk family stays mutable BY DESIGN, and the set is closed

`px_has_relation`, `px_query`, `px_query_for`, and the afford family
that rides them keep their non-const signatures because every one of
them advances `g_px_edges_walked` — the propagation accounting that
`px_relation_edges_walked()` exposes as a public measurement. A const
signature would compile (the counter is file-scope, not a graph
member) and would therefore be worse than a compile error: it would
HIDE the instrumentation while appearing to guarantee purity. The
carve-out is closed the ADR-0049 way: a future graph query lands with
its accounting question answered in the adding ADR (either it walks
without counting — const, with the reason — or it joins the
instrumented class by name).

### D3. The borrowed-handle line — getters that hand out mutable innards stay non-const

`px_window_fb` (the window's own framebuffer), `px_breakdown_get`
(a registry record), `px_afford_at` (a registered closure), and the
focus walkers (registry regions) return MUTABLE borrowed handles.
Consting their object parameter would be the `strstr` pattern — a
const view handing out write access to the same object's innards —
and the honest line is to keep them non-const until a
const-returning variant is ever needed (none is, today).

### D4. The battery — the view is a test, not a comment (the ADR-0049 H-battery pattern, mirrored)

The core suite's new **[Const view]** section
(`tests/test_core.c` (`../../../tests/test_core.c`, in the archive tag), the suite's 40th
and 41st tests):

- **CV1 — `constview_pure_queries`**: one scene (an animating
  estimate sampled mid-flight, an actor with two recorded breakdowns,
  the default font, a filled framebuffer dumped and saved, a
  registered perception matched, a headless window) and every one of
  the fourteen queries called through a `const` pointer, each asserted
  against the scene's own values.
- **CV2 — `constview_instrumented_carveout`**: the D2 class LIVED —
  `px_has_relation` on a miss walks all three edges (counter delta
  exactly 3), `px_query` walks twice (delta exactly 6, the count pass
  plus the fill pass), `px_region_affords_closure` advances it (the
  afford family's inheritance pinned), and the fourteen pure queries
  advance it by EXACTLY ZERO (the carve-out boundary measured from
  both sides).

The core suite now links the backend objects (the window arm needs
them): a two-line Makefile change, `$(BACKEND_OBJS)` added to the
`test` target's link line — the CMake side already links
`planex_lib`, which carries the backend sources, so the two build
systems agree (`check-build-sync` green).

### D5. The genre rule, inherited and extended

ADR-0049 D5's rule — contract-shaped fixes get ADRs, local defects
get reasoned fix commits — governs here, and adds its corollary for
successors: **new public queries land const by default** (the
declaration IS the default; no separate ADR is needed to add a const
query to a new landing), while re-qualifying an EXISTING public
signature — const or otherwise — is the ADR-worthy event. This
landing is the root tree's one such event for the pure class; the
instrumented class and the borrowed-handle class are now NAMED, so
successors inherit the taxonomy instead of re-deriving it.

## Consequences

### Positive

- An embedder holding a read-only view of a window, font,
  framebuffer, estimate, actor, or perception input can now USE the
  fourteen queries without a cast — the read-only embedding pattern
  the a11y query side already anticipated.
- The instrumented class is now a measured, closed set rather than an
  accident: CV2's counter deltas are the first tests in the tree that
  pin the propagation accounting's arithmetic (a miss walks the list;
  a query walks it twice).
- The const/default rule for future queries (D5) makes the NEXT
  audit — if one is ever run — a diff against a written stance
  instead of a fresh derivation.

### Negative

- Four backend files change signature-in-lockstep (`window.h` + four
  implementations): a maintenance coupling the per-backend query
  family already had, now one line longer per backend.
- The core suite links the backend objects, so a backend regression
  can now fail the core suite — the coupling is the point (the window
  queries ARE the shipping API), but it widens the core suite's blast
  radius by two objects.

### Neutral

- No behavior, output, or ABI changes; the battery asserts old values
  through new signatures. `conv/` is untouched; the ADR-0049 surface
  and this one now read as one policy across two trees, with the
  instrumentation carve-outs named per tree.

## Refutation Criteria

1. **A const lie**: any of the fourteen functions is shown to write
   through its const-qualified object (directly or via a callee) —
   the landing's classification is wrong, the signature reverts, and
   the classification method (body-by-body audit) is re-run with the
   finding fed back into the genre rule.
2. **An instrumentation leak the other way**: any FUTURE query joins
   the const set while advancing `g_px_edges_walked` (or any successor
   accounting counter) — CV2's zero-delta assert is the template for
   the check that catches it, and D2's closure rule is the clause it
   violates.
3. **A caller break**: any embedding that compiled against the old
   signatures fails against the new ones — the source-compatibility
   claim (D1) is refuted; the fix is an ADR-0049-style carve-out or a
   reversion, argued per call site.

## Regression Clause

A successor may tighten this surface (more const, an added
const-returning borrowed-handle variant) only by exhibiting the same
evidence class: body-by-body purity for the const set, named
instrumentation for the carve-out, and a battery that reads every
const-qualified query through a const view. A successor may NOT
loosen the fourteen (un-const a pure query) without either deleting
the purity (a write the body performs, shown) or supersedence by an
ADR that re-argues the class boundaries. The CV battery is the
standing enforcement: it fails if any of the fourteen stops
compiling through a const view (the declaration is tested, not just
declared) or if the carve-out's counter arithmetic changes shape.

## Alternatives Considered

1. **Do nothing — the root surface is fine, the mirror is pedantry.**
   Rejected: the quality ledger named the item; ADR-0049's D5 rule
   makes the contract change ADR-shaped precisely because it deserves
   one; and the audit's D2 discovery (the root tree's own
   instrumented class) proves the mirror was not mechanical — the
   same audit on the other tree found a different taxonomy, which is
   exactly what an audit is for.
2. **Const everything read-shaped, including the graph family (the
   counter is "just a global").** Rejected: this is the
   compile-clean lie D2 exists to prevent — the instrumentation would
   survive, hidden behind a purity guarantee the type does not
   deliver. ADR-0049 faced the same temptation in `conv/` and carved
   instead; the root tree's counter being file-scope rather than a
   member changes the compile outcome, not the honesty question.
3. **Const-returning variants for the borrowed-handle getters
   (`px_window_fb_const`, …).** Rejected for this landing: no caller
   needs a const framebuffer view today (the render path is
   write-shaped by design); adding unused surface is the API's
   version of speculative generality. The D3 line names the trigger:
   a read-only embedding that needs the fb pointer is the day the
   variant gets argued.
4. **A separate new test suite for the const view.** Rejected: the CV
   battery is two tests in the core suite, not nine files of
   scaffolding — the 0049 precedent (extend the touched suite, name
   the battery) fits the finding's size.

## CAVEATS

- The const set is the AUDIT's output, not a completeness claim over
  the future: functions added after this landing follow D5's default
  (const on arrival), and the audit itself does not re-run
  automatically.
- `px_perceptions_for_estimate` returns mutable `px_perception*`
  handles while taking a const estimate — the handles are registry
  objects, not the estimate's innards, so D3's line is not crossed;
  noted here because the boundary is one a reviewer will reasonably
  probe.
- The window-signature lockstep across four backends is a standing
  hazard for platform maintainers: `win32.c` and `cocoa.c` are not
  compiled by this tree's battery (MSVC CI covers win32; cocoa is
  compile-by-inspection here), so the two non-Linux backends' const
  motion is verified by the header's single declaration and the
  mechanical sameness of the edit, not by local compilation.

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

Unchanged — the seven abstractions, the graph, the registries, and
the loop audit stand exactly as they were. Const is a read contract
over the same state, not a state move.

### P2. Who owns control flow?

Unchanged — no engine, loop, or event semantics move. A const
parameter changes what a caller may promise about the argument, never
what the engine does with control.

### P3. What is the unit of composition?

Unchanged — the seven-abstraction set. The const qualification is
per-function over the same public surface; no unit is added, merged,
or re-grained.

### P4. How is time modeled?

Unchanged — per-write notification, loop ticks, and animation
advance stand as they are. The sampler's const signature makes its
non-caching explicit (v0.5's "queries are pure" contract), which is a
documentation of the existing time model, not a change to it.

### P5. Who may change what?

Unchanged, and now type-expressed on the second tree — this
question is exactly what D1 enforces (the fourteen may change
nothing, checkable), what D2 carves out (the graph family's read IS
a counter write, the propagation accounting's own honesty), and what
D3 bounds (the borrowed handles are where mutable access is the
product). No permission moved; three permission classes became
named and checkable.

### P6. How does the system perceive itself?

Unchanged — the propagation accounting stands as v0.7 Line 2 built
it. CV2 makes its arithmetic visible in a test for the first time
(the miss walks all edges; the query walks the list twice), but the
instrument itself is untouched and the carve-out guarantees the type
system will not hide it.

### P7. Through what channel does a human perceive change?

Unchanged — no channel, form, or output moves. The framebuffer dump
and BMP writer keep their signatures' shape and every byte of their
output; only the object they read from is now promised unmutated.

## Known issues

- The `cocoa.c` const motion is compile-by-inspection (no macOS
  toolchain in this tree or CI); the edit is the same two-token
  change as the three compiled backends, and the header is the
  single source of truth for the signature.
- The audit tooling (the 126-function enumeration and the
  body-by-body classification) is recorded in this ADR's Context
  rather than mechanized as a gate; D5's default-on-arrival rule is
  the standing defense, and a future enum-claim-style mechanization
  would be its own ADR if the drift class ever fires.

## HISTORY

- 2026-12-07: Proposed. The fourteen-query const motion, the CV
  battery, the Makefile backend link, and this ADR land together
  (changelog [Unreleased]).

## References

- The mirror: [ADR-0049](ADR-0049-const-query-surface-review-disposition.md) — the conv/ landing whose D2 carve-out, D4 battery pattern, and D5 genre rule this ADR inherits and extends.
- The v0.5 purity wave: the estimate-query const block in `include/planex/planex.h` (`../../../include/planex/planex.h`, in the archive tag) ("v0.5: queries are now pure") — the wave this landing completes for the sampler.
- The instrumentation: `px_relation_edges_walked()` and the `g_px_edges_walked` accounting in [`src/relation.c` ↔ retired at 32d520f](https://github.com/oldaying/Planex/blob/32d520f/src/relation.c) (v0.7 Line 2, the propagation accounting; see the leak-budgets era's ADR-0013/0019 measurement posture).
- The genre precedent for source-level, no-flag-retreat fixes: commits f702d0a / 0bdea25 (cited by ADR-0049 D5).
