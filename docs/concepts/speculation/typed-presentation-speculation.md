# Typed Presentation — Speculation

> **Status: Speculation, not commitment.**
> This document records a design direction that would strengthen
> Planex's L6 (relational structure) layer of the first-principles
> derivation. It revives a 1984 idea (Ciccarelli / Symbolics CLIM
> presentation types) that the widget-tree abstraction eclipsed, and
> argues that Planex's Relation graph is the natural substrate to
> host it. It does not commit Planex to implementing anything
> described here. It exists to make the question explicit so the
> design is not silently foreclosed.

---

## The observation

Planex's intent compilation (ADR-0017, the 6th abstraction) made
hit-testing a graph query: `px_afford_at(g, x, y)` returns the
closure a point affords, and `px_afford_compile` compiles a pointer-
down into a `(closure, payload)` pair. This retired the per-app
`on_click(x, y)` hand-rolled hit-test.

But the **target** of an AFFORDS edge is still identified by geometry
alone — a `px_region` is a rectangle (`px_rect`), and the affordance
query is a point-in-rect test. The region carries a `label` (a
string), but the label is decoration: the framework does not know
that the label "user-row-42" denotes a `User` object, and so it
cannot route a command like "delete this user" by type, only by
coordinate.

This is the gap Ciccarelli named in 1984 and Symbolics Genera/CLIM
implemented as **presentation types**: every displayed object retains
a live connection to its underlying typed value, and the command
dispatcher asks the type system "what commands apply to a `User`?"
rather than the geometry "what rect contains this point?".

The widget-tree abstraction (Path A: React/SwiftUI/Flutter) replaced
this with "the component knows its own onClick" — type identity is
lost at the pixel layer, and hit-test is a coordinate-to-callback
lookup. Planex's Relation graph is already the right shape to do
better.

---

## Why this might matter (essence-level argument)

The first-principles derivation (ADR-0029's lineage, the six-layer
essence) names **L6: Relational Structure** as a necessary extension
of the four core layers. L6's job is to unify affordance (L1) and
intent (L4) routing — so that hit-test and command dispatch are
decided by a relation graph, not by coordinate rectangles.

Planex's current AFFORDS edge is half of L6: it routes by geometry
(region → closure). The missing half is routing by **type**: a
displayed `User` should afford "delete", "edit", "message" because
it is a `User`, not because it sits in a rect that someone bound
those closures to. The type carries the affordance; the rect is just
where the type is currently displayed.

This matters for three concrete reasons:

1. **Generative UI.** When an LLM assembles a UI at runtime (Google
   Research 2025, arXiv 2503.04084), it does not know the app's
   coordinate layout in advance. It knows the *types* of the objects
   it is displaying. If affordance is type-driven, the LLM can
   generate a correctly-interactable UI by emitting typed objects +
   their presentation, without hand-wiring AFFORDS edges to rects.
   If affordance is geometry-driven, the LLM must also play layout
   engineer — a role it is bad at and that couples generation to
   pixel coordinates.

2. **Multi-denotation consistency.** Planex's Perception abstraction
   (the 4th) already lets the same Estimate denotate to pixels, a11y
   text, JSON, and a log line. But the *affordance* is still bound
   to the pixel representation (the region). If the same `User` is
   rendered as a row, a card, and a list item, each representation
   must separately re-declare its AFFORDS edges. Typed presentation
   binds affordance to the type once; every presentation of the type
   inherits it.

3. **a11y by construction.** The AT-SPI2 bridge (L9, v0.8) projects
   the AFFORDS-derived focus ring to orca. Today the ring is
   geometry-derived (a region is focusable iff it affords a closure).
   Typed presentation would let the bridge expose the *type* of the
   focused object ("User row, focusable, affords delete/edit/message")
   rather than just "a focusable region" — richer semantics for AT
   clients at no extra app cost.

---

## The model

A **presentation type** is a small struct that ties a displayed
object to its semantic type and its command set:

```c
/* Speculation — not a committed API. */
typedef const char* px_present_type;   /* e.g. "User", "Document" */

typedef struct {
    px_present_type  type;            /* semantic type name */
    void*            value;           /* the typed value itself */
    px_graph*        graph;           /* graph holding the type's AFFORDS */
} px_presentation;
```

The AFFORDS edge is extended so its `a` endpoint can be a
presentation type (not just a region):

```c
/* Today: px_declare(g, region, PX_REL_AFFORDS, closure); */
/* Extended: */
px_declare(g, px_type("User"), PX_REL_AFFORDS, delete_closure);
px_declare(g, px_type("User"), PX_REL_AFFORDS, edit_closure);
px_declare(g, px_type("Document"), PX_REL_AFFORDS, save_closure);
```

A region (or any presentation surface) is then *bound* to a
presentation:

```c
px_region* r = px_region_new(rect, "user-row-42");
px_region_present(r, "User", user_value);   /* the rect now shows a User */
```

And the affordance query becomes two-step:

```c
/* Old: px_afford_at(g, x, y) → closure (geometry only) */
/* New: */
px_region* r = px_region_at(x, y);                  /* geometry → region */
px_present_type t = px_region_type(r);              /* region → type */
px_node_list cmds = px_query(g, t, PX_REL_AFFORDS); /* type → commands */
```

The geometry step (region lookup) and the type step (command lookup)
are separable: a screen reader skips geometry entirely and queries
the focused region's type directly; an LLM-generated UI emits types
and lets the framework wire geometry.

---

## What this does NOT change

- **The 6th abstraction (intent compilation) is not replaced.** Its
  `px_afford_compile` still produces a `(closure, payload)` pair; the
  payload now carries the typed value (not just the region label),
  so the closure's action receives a `User*` rather than a label
  string. The compile form is preserved; its input is enriched.
- **The 4th abstraction (Perception) is not replaced.** Perception
  remains a pure function from Estimates to representamens. Typed
  presentation is orthogonal: it binds affordance to type, Perception
  binds display to state. A `User` presentation can still denotate
  to pixels, a11y, JSON, log — the type just makes all four
  affordance-routed identically.
- **The 7th abstraction (px_interaction) is not replaced.** A drag
  process still compiles from an AFFORDS edge targeting an
  interaction; the edge's `a` can now be a type ("a `Document` is
  draggable") rather than a per-region binding.

---

## Three options

### Option A — Speculate only (current position)

Document the direction. No API. Future maintainers see the question
and can pick it up when generative UI pressure demands it.

- **Cost:** zero implementation, zero risk.
- **Limit:** the L6 layer stays half-implemented (geometry routing
  only); generative UI in Planex stays coupled to layout.

### Option B — Prototype behind a flag

Add `px_present_type` + `px_region_present` + type-keyed AFFORDS
behind `-DPX_TYPED_PRESENTATION`. The flag is off by default; the
existing geometry path is untouched. A prototype demo
(`examples/typed_presentation.c`) shows a `User` list where deleting
one row's region re-binds to the next `User` without re-declaring
AFFORDS edges.

- **Cost:** one new struct, one new relation endpoint type, one
  example. The orthogonality test (`test_orthogonality.c`) gains a
  case proving typed and geometric affordance compose.
- **Limit:** the prototype must not leak into the unflagged API; the
  flag's retirement conditions (like ADR-0022's dual-path) must be
  declared up front.

### Option C — Promote to canonical (8th abstraction)

Argue that typed presentation is essence-justified (ADR-0011 bar):
it occupies the "type → command" routing question that no other
abstraction answers, has a 1984 tradition (Ciccarelli / CLIM), and
has a denotational semantics (a presentation denotes a typed value +
its affordance set). Promote it as the 8th abstraction.

- **Cost:** a full ADR with essence check, refutation criteria,
  regression clause. The orthogonality pressure test (ADR-0012
  style) must pass. The leak budget must not grow.
- **Limit:** this is the heaviest path and should not be taken
  without real-application evidence (a generative UI prototype that
  fails without it).

---

## Relationship to the first-principles derivation

The first-principles report (`UI_第一性原理推导报告.docx`,
2026-12-02) names **L6: Relational Structure** as the layer that
unifies affordance (L1) and intent (L4). Its derivation:

> By Axiom C (affordance) and Axiom E (speech acts) jointly,
> affordance and intent require a relational structure between them
> (hit-test and command dispatch decided by a relation graph, not
> coordinate rectangles) — this is L6.

Planex's current AFFORDS edge satisfies the geometry half of L6.
Typed presentation satisfies the type half. Without it, L6 is
half-implemented, and the first-principles derivation's claim that
"without L6, affordance and intent cannot be unified, UI degenerates
to pixels + callbacks" is only half-addressed.

This is why the speculation is worth recording: the first-principles
derivation predicts that a UI without typed affordance routing will,
under generative pressure, degenerate to "LLM emits pixels + hand-
wired callbacks" — exactly the failure mode Path A libraries face.
Planex has the graph substrate to avoid this; the question is
whether to use it.

---

## Decision criteria for future action

- **Move from A to B** if a generative-UI prototype (LLM emits
  Planex UI from a typed spec) demonstrates that geometry-bound
  AFFORDS forces the LLM to also be a layout engineer — i.e. the
  coupling is a measured pain, not a theoretical one.
- **Move from B to C** only if the prototype passes the
  orthogonality pressure test (typed affordance answers a question
  no other abstraction answers) AND the leak budget does not grow
  (typed presentation must not introduce L1/L2 leaks).
- **Stay at A** if generative UI in Planex remains speculative —
  the geometry path is honest and works for hand-authored UIs.

---

## Sources

- Ciccarelli, E. C. *Presentation Based User Interfaces*. PhD thesis,
  MIT, 1984-08. DSpace hdl:1721.1/6946.
- Symbolics Genera 7 (1986) / CLIM specification — presentation types
  as the hit-test and command-dispatch unit.
- Planex ADR-0017 (intent compilation promotion) — the geometry half
  of L6.
- Planex `docs/concepts/background/ui-essence-layers.md` Layer 4
  (Behavioral) — the affordance layer this extends.
- First-principles derivation report (this workspace,
  `download/UI_第一性原理推导报告.docx`, 2026-12-02) — L6 naming.
