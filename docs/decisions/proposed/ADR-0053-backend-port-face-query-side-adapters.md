<!--
Document freshness — every ADR carries this metadata block (research basis:
Software Engineering at Google Ch. 10 "Documentation", the freshness:{owner,
reviewed} pattern). CI (planned: see doc-organization.md Part IX, Principle 13)
flags ADRs whose reviewed: date is older than 12 months for re-review.
-->
<!--
freshness: { owner: "oldaying", reviewed: "2026-12-10" }
-->

# ADR-0053: The backend port face — the platform surfaces as query-side adapters over the tape stratum's band

> Filed under `decisions/proposed/` per the lifecycle. Paradigm Check
> included (filled, P1–P7): this decision re-assigns paradigm defaults
> for the backend layer, so the escape line does not apply. Refutation
> Criteria and Regression Clause are mandatory (ADR-0024 discipline).
> This is the design-decision ADR that ADR-0052's Decision 5b names as
> the bounded remainder's path: "the adoption PROCEDURE itself — a
> separate future ADR's decision, which must cite this section's
> evidence matrix." This ADR is that citation's first half: it designs
> the backend face; the adoption verdict (swap the shipping surface)
> remains a FURTHER decision and is NOT pre-judged here.

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the file
moves from `decisions/proposed/` to `decisions/accepted/`. The current
authoritative status is in the `## Cross-reference

- ADR-0054 (the adoption procedure this ADR's closing statement
  obligates: the staged checklist that cites the 5b matrix and
  these three gates at its Stage 1; its Gate 15 machine-enforces
  the quarantine that keeps this port face honest)

## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-10

## When to use this decision

- When porting any platform surface (a11y announce/focus, window
  backends, framebuffer presentation, font rasterization output) onto
  the v6 tape stratum's kernel — i.e., any work whose subject is the
  Decision 5b bounded remainder's largest item.
- When a reviewer asks "what happens to a11y/windows if the v6 kernel
  replaces the shipping one" — this ADR is the answer's design half.
- When evaluating any future backend-adapter implementation against
  its stated contract (the adapter must be a fold, not a hidden
  writer).

## When NOT to use this decision

- For the adoption verdict itself — swapping the shipping API surface
  over to v6 is a separate decision that must cite ADR-0052 Decision
  5b's evidence matrix AND this ADR's design; this ADR does not
  pre-grant it.
- For backend FEATURE work on the shipping kernel (AT-SPI bridge
  extension, new window backends) — that stays the shipping kernel's
  own track, untouched, per ADR-0052's quarantine.
- For interaction-trajectory semantics (hit.c, interaction.c) — those
  are kernel semantics (already covered by the gates' language level),
  not platform backends; conflating them reopens the P5 boundary.

## Status

Proposed — 2026-12-10. A design decision with no implementation yet:
the deliverable is the CONTRACT (the adapter's law), not code. Evidence
cited: ADR-0052's closed stratum (battery 108 + gate 13/13 + 10/10 +
21/21 + bench, 40-run green streak) and the shipping kernel's own
backend contracts read at `src/a11y.c`, `src/a11y_bridge_atspi.c`,
`src/fb.c`, `src/headless.c`, `include/planex/window.h`.

## Context

ADR-0052's Decision 5b delivered the replacement verdict: the new
kernel is PROVEN replacement-ready at every dimension the repository
can measure, with the remainder bounded and named — the platform
surfaces (a11y bridge, X11/Win32/Cocoa windows, fonts, framebuffers)
being the largest bounded item. The verdict's exact words: replacement
is "proven at the kernel-semantics level; it is bounded, not refuted,
at the platform-backend level."

The shipping kernel's backend contracts, read at source level (this
ADR's research half), turn out to be shaped ALREADY like the tape
paradigm's query side:

1. **The a11y contract is a pull-side announcement ring** —
   `px_a11y_announce()` (`src/a11y.c:203`) appends into a bounded ring
   (`ann_push`, capacity-retained) with platform bridges DRAINED
   separately: the AT-SPI2 bridge's own header comment describes
   "the v0.6 query-side" — getters, announcement ring, set_verbose —
   as "the stable" interface, with attach/detach as the lifecycle
   (`px_a11y_bridge_atspi_attach`/`_detach`, 719 lines). The
   platform-specific code (`src/a11y.c:214-231`) is commented-out
   future `#if 0` blocks — the kernel NEVER calls the platform
   synchronously from its semantics.
2. **The window contract is a framebuffer wrapper behind one present
   call** — `include/planex/window.h`: "px_window is a
   backend-specific wrapper around px_fb"; `headless.c` shows the
   always-available shape: `px_window_present()` saves BMP,
   `px_window_poll_event()` reads stdin commands. Presentation and
   event polling are the ONLY two window-backend entry points the
   kernel semantics need.
3. **The fb contract is a pixel buffer with pure queries** —
   `px_fb_new/resize/clear/set_pixel/get_pixel` (`src/fb.c`): no
   platform calls inside; the backends read pixels out.
4. **Closure feedback's a11y coupling is documentation, not wiring**
   — `planex.h:560` says feedback is "automatically sent to a11y if
   available," but `px_closure_set_feedback` (`src/closure.c:346`)
   only writes the buffer: the send is the bridge's drain, already
   pull-shaped.

In other words: the shipping kernel ALREADY treats backends as
query-side drains over retained state. The v6 stratum's band makes
that shape first-class instead of incidental: the band IS the retained
state, and a backend adapter IS a fold over the band's suffix. Nothing
in the platform surface needs to be "translated into" the paradigm —
it was never outside it.

## Decision

The backend port face, as law:

1. **A backend adapter is a fold, not a writer.** The adapter holds no
   kernel state of its own; it reads the band (full-fold for attach,
   incremental-fold for steady-state — the exact economy the gate's
   v6 arm already runs) and writes ONLY to platform calls (D-Bus,
   X11, NSAccessibility) or adapter-local presentation buffers
   (pixels-in, never kernel-bound). The adapter must not append
   entries to the band (that is the human/protocol actors' privilege,
   P5's boundary), except where the platform INJECTS input — a key
   event, a window resize — which must arrive as a new entry through
   the same actor discipline any other input follows, never as an
   in-place mutation of a fold's output.
2. **Announce maps to the boundary channel, unchanged.** The v6 arm
   already proves the announcement discipline: 500 coherent channel
   fires per 500 moves at the LOGICAL-move boundary (gate layer 1's
   measured numbers, 0 torn). An a11y adapter is a consumer of that
   channel's fold output — it may NEVER re-anchor announcements to
   write-instants (that is the shipping shape's 500-torn property the
   differential froze; re-introducing it through a backend would be a
   silent paradigm regression, Refutation 2).
3. **Presentation is a render of the world-fold, at frame time.**
   `px_fb`-shaped output = a fold over the world projection at the
   frame loop's tick (the heartbeat owns control flow, P2); window
   backends (X11/Win32/Cocoa/headless) wrap that buffer exactly as
   the shipping contract wraps `px_fb` — the wrapper's shape survives
   the port because it was never paradigm-entangled.
4. **The bridge lifecycle maps to attach/detach = fold-scope
   acquisition.** `attach` = full-fold (state acquisition over the
   band's history — the v6 economy already measures this at ~ms for
   100k-entry bands, compaction-guarded); `detach` = adapter-local
   teardown, zero kernel-side residue (the band does not know the
   bridge exists — the AT-SPI bridge's own detach shape lifted
   verbatim).
5. **The port face is measured, not asserted.** Porting work lands
   as strata with their own gates, the same shape the kernel stratum
   used: each backend adapter ships with (a) a lockstep test against
   the SHIPPING backend's observable drain behavior (the a11y ring
   read-back: role/name/focus/announce sequence), (b) the channel-rate
   non-regression check (500/500 at move boundaries), and (c) the
   law battery's a11y-adjacent laws re-run. No adapter is cited as
   "ported" without its gate.
6. **The actor boundary holds on both directions.** Human input
   (keyboard, pointer, AT-SPI-side events) enters as entries with
   justification and gap-visible semantics (never blocked, gaps
   visible); machine/platform responses (announcements, renders)
   leave as fold outputs. A backend may not write to the band as
   though it were a kernel cell — that would recreate the
   per-abstraction state cells the band replaced, behind the
   adapter's back.

## Essence Check

### Q1. Which essence axis does this decision affect?

Feedback and perception's CHANNEL (v0.4's closed-loop coupling): the
backends are where the loop touches the human's devices — the
situated-action channel in Suchman's sense (Suchman 1987, "Plans and
Situated Actions": the plan is a resource, the device-coupled
trajectory is the situated part; the adapter fold keeps exactly that
split — the band the resource, the drain the situated response). The
decision keeps the loop's shape — coherence at move boundaries — and
moves only the plumbing.

### Q2. Does it compress or increase human cognitive bandwidth?

Compresses: one law ("adapters are folds") replaces four per-backend
mental models; a contributor porting a new backend answers one
question (what does my fold emit?) instead of learning where each
platform may synchronously call into kernel state.

### Q3. Is there a gap between the claim and the implementation?

YES — and named: this ADR is a design decision with NO implementation;
the gap is the entire port face's code. It is bridged per-backend by
Decision 5's gates; until then this ADR claims nothing but the contract.

### Q4. What is the cost, and who can verify it?

Cost: each backend's adapter + gate (the AT-SPI bridge alone is 719
reference lines; the fold-side equivalent is smaller — it drains,
never builds an object tree — but D-Bus lifecycle testing remains
platform-dependent). Verifiable by anyone running the per-backend
gate; refutable by the same.

### Q5. What are the counterexamples?

A backend that appends "sync-complete" entries unprompted (breaks
Decision 6's actor law); an a11y adapter re-anchoring announcements to
write-instants (breaks Decision 2 — and silently rebuilds the 500-torn
shape); a window backend mutating the world-fold's output buffer and
reading it back as input (breaks Decision 1's purity).

## Paradigm Check (mandatory for ADR-0036 and later)

### P1. Where does state live?

The band (v6's default) — and ONLY the band: adapters hold platform
handles and presentation scratch, never kernel state. The shipping
kernel's per-abstraction cells stay the reference arm, untouched.

### P2. Who owns control flow?

The frame loop (heartbeat) orders folds; the adapter's platform event
pump is polled BY the loop (headless.c's stdin shape), never the
reverse: no platform callback ever calls into the band's mutation.

### P3. What is the unit of composition?

The entry for input; the fold for output. The adapter is a composition
of folds over the band's suffixes — the same primitive the whole v6
stratum composes with; no backend-specific composite is introduced.

### P4. How is the time modeled?

The band is causal time (input entries, move boundaries); the frame
clock is presentation time (render ticks). The shipping kernel's
write-instant stays the reference arm's model; adapters may not blur
the two (Decision 2's anchor law).

### P5. Who may change what?

Humans and protocol-legal machine entries may append (the v6
discipline); adapters may append ONLY platform-injected input events
(as entries, justified) and NOTHING else. Presentation buffers are
adapter-local and disposable.

### P6. How does the system perceive itself?

why() chains and the gap ledger (v6's); the adapters add no
introspection of their own — their health IS a fold over the band
(the channel-rate check IS the adapter's observable self-report).

### P7. Through what channel does a human perceive change?

The announcement channel at logical-move boundaries — the SAME
channel the gates measured (500 fires, 0 torn) — now drained by the
a11y adapter instead of accumulated into a ring the bridge drains
later. The channel's rate law is the port's acceptance number.

## Consequences

### Positive

- The bounded remainder's largest item gets a CONTRACT before any
  code exists: the port face is reviewable now, and the adoption
  ADR (if ever filed) cites a design, not a wish.
- The port inherits the stratum's whole instrument chain (gates,
  battery, bench) as its acceptance machinery — no new acceptance
  paradigm is invented for backends.
- The shipping kernel's backend contracts were ALREADY query-side
  drains (the research half's four readings): the port is an
  alignment, not a translation — the riskiest kind of platform work
  (paradigm entanglement) is structurally absent.

### Negative

- A design-only ADR can be cited as though the port exists: the
  "NOT pre-judged" line in the header and Decision 5's gate clause
  exist to make that misuse hard, but the temptation is real (this
  repo's own history with premature claims is registered).
- Platform-dependent testing (D-Bus sessions, X servers) cannot be
  hermetic in this sandbox: the per-backend gates will need
  drain-shaped mocks (the a11y ring's own read-back shape) rather
  than real platform sessions — an honesty cost registered up front.
- The AT-SPI bridge's 719 lines encode distro-specific knowledge
  (atk-bridge include paths, orca behaviors); a fold-side port
  re-earns that knowledge — the design does not transfer it.

### Neutral

- The window wrapper shape (a px_fb wrapper with present/poll)
  survives the port verbatim because it was never paradigm-entangled:
  the port face is SMALLER than the a11y face — registered here so
  the work is ordered a11y-first, windows-second, by risk.

## CAVEATS

This ADR's claims are bounded by exactly what it is — a CONTRACT with
no implementation. The table of what this decision does and does not
establish:

| Claim | Status | Evidence |
| --- | --- | --- |
| Shipping backend contracts are already query-side drains | READ at source level | `src/a11y.c:203` (ring push), `src/a11y_bridge_atspi.c` (attach/detach, "query-side" named in its own header), `include/planex/window.h` (present/poll wrapper), `src/fb.c` (pure queries) |
| An adapter can be expressed as a fold over the band's suffix | ALL THREE MEASURED: a11y 11/11 (gate 4), window/fb 8/8 (gate 5), font 10/10 (gate 6) | The three gates' verdict lines (B1-B5, W1-W5, F1-F5); Refutation 1 does not fire for any backend face |
| The announce channel's rate law survives the port (500/500 at move boundaries, 0 torn) | MEASURED on the kernel stratum | Gate layer 1's verdict lines; the port inherits the number, it does not re-measure it here |
| Window/font/fb port shapes are SMALLER than a11y | STRUCTURAL reading | The wrapper contract survives verbatim (window.h's own design comment); risk-order a11y-first is a reading, not a measurement |
| The layout face (relation→geometry derivation) is covered by the pre-gate-9 chain | NO — it WAS the last uncovered canonical face; gate 9 (differential9 L1–L4) closed it, including the newest-first order semantics (px_declare prepends; the first draft's declaration-order fold diverged — order is contract) | 
| The interaction/hit pair (trajectory + geometry queries) is a backend face needing a fourth gate | NO — adjudicated kernel semantics | interaction.c's own header (inert hot path, relations only at phase transitions — the v0.4 essence shape, covered by battery C9); hit.c's own header (the 6th abstraction, pure lookups over the relation graph); neither file holds a platform syscall or a backend entry-point contract |
| The bounded remainder's platform item is CLOSED by this ADR | NO — explicitly not | Decision 5's gate clause + Refutation 3; the port face is designed, not done |

The honesty rule this table exists under: a design ADR may cite the
kernel stratum's MEASURED numbers (the gates' verdicts) as inherited
instruments, but its OWN claims (fold-expressibility per backend)
stay DESIGN claims until each per-backend gate exists and reads its
verdict line.

## Refutation Criteria


This decision is wrong if any of the following observables shows up:

1. **An adapter cannot be expressed as a fold** — some backend's
   observable drain behavior cannot be reproduced by a fold over the
   band's suffix (the drain order, the ring's retention shape, or the
   announce channel's rate is fold-inexpressible). Observable: the
   per-backend gate's lockstep leg fails with a fold-side-only cause.
2. **A silent paradigm regression through the port** — an adapter
   re-anchors announcements to write-instants, appends non-input
   entries, or holds kernel state, and its gate does NOT catch it
   (the channel-rate check or the actor-boundary law misses the
   shape). Observable: torn>0 on the v6 arm, or non-input entries
   on the band with no justification — either is a falsification.
3. **The contract is cited as completion** — any document claims the
   platform surfaces are "ported" or the bounded remainder "closed"
   while per-backend gates are absent. Observable: a citation without
   a gate's verdict line, same as ADR-0052's refutation 4 shape.
4. **The design blocks an honest port** — following the letter of the
   six laws makes some platform behavior impossible to express (e.g.
   a platform REQUIRES synchronous kernel state reads mid-callback),
   and the workaround requires breaking a law. Observable: a port
   implementation forced to hold kernel state to function at all.

## Regression Clause

If this ADR is superseded or withdrawn, the adapter-as-fold contract
survives as the default for ANY backend work on the v6 stratum; what
may not silently return is the pre-0053 shape — backends treated as
hidden synchronous writers into kernel state (the per-abstraction
cell's backend entanglement). Any return of writer-shaped adapters
must arrive as a named post-0053 decision with its own refutation
criteria.

## Known issues

- 2026-12-10 (first backend gate landed, thirteenth stratum
  commit): the a11y face — the risk-order-first backend — now has
  its per-backend gate (Decision 5's instrument): gate layer 4
  (`v6/tests/test_v6_differential4.c`, 11/11): B1 the attach
  shape (full-fold state acquisition + ring replay, read-back
  sequences byte-equal against the shipping `px_a11y` ring),
  B2 the steady shape (incremental-fold drain of the new suffix —
  the fold-expressibility of the ring's incremental behavior),
  B3 the capacity law (20 announces → 16 retained, oldest 4
  dropped, wrap-order preserved), B4 the notification-rate
  non-regression (500 moves → 500 fold-drain events, both rings
  reading move 484 first), B5 the adapter purity law (the drain
  writes nothing to the band; detach leaves the band untouched).
  The gate's own honest find, registered: the first B2 passed
  `until`/`since` INVERTED (folding the OLD suffix a second time
  — the v6 ring read 6 vs the shipping 4); the count mismatch
  caught it at the first run, and the correct incremental-drain
  expression is `fold(until=cursor, since=old_head)` — the exact
  parameter discipline the fold API's suffix semantics imply. The
  a11y adapter face is now MEASURED fold-expressible (Refutation
  1 does not fire for a11y); the window/font faces remain
  design-claimed.
- 2026-12-10 (second backend gate landed, fourteenth stratum
  commit): the window/fb face — risk-ordered second — now has its
  gate (`v6/tests/test_v6_differential5.c`, 8/8): W1/W3 the
  present law (the frame count and the max-frames auto-close law
  reproduced fold-side — present as a frame-time render fold, the
  close law through the same PLANEX_HEADLESS_FRAMES limit on both
  arms); W2 the poll law (the event stream arrives FROM THE BAND —
  input as entries, exactly the human-actor closure the design
  predicted; the shipping arm driven through headless's own stdin
  command grammar, both arms reading the same 2-key sequence); W4
  the fb rendering law (the pixel plane as a world-fold derivation,
  byte-equal on the diagonal-color + cleared-floor case); W5 the
  adapter purity law (render folds write nothing to the band).
  THE GATE'S HONEST FINDS, all registered: (1) the first W3
  assumed the window's default max-frames was 10 — it is 60
  (headless.c:87, env-overridable), so the criteria were
  misaligned, not the arms; (2) the first W2 key assertions read
  ev.key — the headless grammar writes key_CHAR (the X11 keycode
  field stays zero); the criterion was reading the wrong half of
  the event struct; (3) the port needed two link stubs
  (px_region_rect, px_afford_forms_scan — fb.c's edges into
  layout/afford work the gate never drives), registered as the
  gate's own shape, not a kernel change. With a11y (11/11) and
  window/fb (8/8) both measured, the two risk-ordered backend
  faces are fold-expressible; font remains design-claimed (the
  smallest — a rasterization cache behind the same fold shape).
- 2026-12-10 (third and final backend gate landed, fifteenth
  stratum commit): the font face — risk-ordered last, the
  smallest — now has its gate (`v6/tests/test_v6_differential6.c`,
  10/10): F1 the metrics contract (line_height/ascent/descent
  read back equal on both arms), F2 the glyph table's determinism
  (same character, two lookups, byte-equal bitmaps; the 95
  printable glyph pointers all non-null), F3 the out-of-range
  fallback law (c<32 and c>126 both fall back to the SPACE
  glyph — font.c:213's law reproduced), F4 the render-plane
  derivation (the shipping arm's draw_char ink counted on a
  16x16 plane; the v6 render fold's ink confined to the 8x16
  glyph window, one frame per render), F5 the adapter purity
  law (render folds write nothing to the band). One honest find,
  registered: px_font8x16_glyph is font.c-INTERNAL (declared for
  fb.c, "to keep file boundaries clean" — never in a public
  header), so the gate declares the extern itself — the glyph
  face is a private contract the gate lawfully pierces with the
  same declaration fb.c uses. WITH THIS GATE, all three backend
  faces are MEASURED fold-expressible (a11y 11/11, window/fb 8/8,
  font 10/10): the bounded remainder's backend item closes at
  the EVIDENCE level. What remains unmeasured, now stated with
  full precision: only the ecosystem condition (second
  contributor/repository — outside a single-author sandbox's
  reach) and the adoption PROCEDURE itself (the future ADR that
  swaps the shipping surface, which must cite ADR-0052's 5b
  matrix AND this ADR's three measured gates).
- 2026-12-11 (citation correction, found by the closure sweep
  of the same arc): the boundary adjudication above cited 'the
  21/21 API-face gate for the query shape' — an instrument-level
  citation of a chain-level fact. Gate 3's 21/21 covers the
  estimate/undo/animate surfaces; NO gate before gate 8 measured
  px_region_at / px_afford_at / px_afford_focus_first. The
  correction is not a wording patch but a new instrument:
  differential8 (gate layer 8) measures the hit query face
  Q1-Q5 against src/hit.c itself — topmost-wins point queries
  (10/10), afford-edge resolution with the topmost law (9/9),
  focus-first (aligned), fold purity (intact), and surface
  completeness. Falsified before landing by reverting the fold's
  scan order to first-declared-first: three overlap points fired
  ('ship=two v6=one') — the exact pre-registered divergence,
  restored to green. The link shape registered honestly: hit.c's
  shipping arm needs interaction.c (the v0.8 kind filter edge)
  and REPLACES ship_stubs.c (hit.c provides the two symbols the
  stubs were standing in for) — the gate's own SHIP_OBJS_HIT
  set, the same per-gate arm-shape precedent as gate 5's two
  link stubs.
- 2026-12-10 (boundary adjudication, the port face's own last
  unexamined corner — read at source level, DECIDED, no code): the
  interaction-trajectory sources (`src/interaction.c`, 401 lines;
  `src/hit.c`, 707 lines) were the one named pair this ADR's When-
  NOT-to-use clause placed as "kernel semantics, not platform
  backends; conflating them reopens the P5 boundary" WITHOUT a
  recorded adjudication of how that classification is known. The
  reading, now registered: (1) `interaction.c` IS kernel semantics
  by its own header — a continuous interaction PROCESS with
  identity, trajectory, and terminal outcome, whose sample ring
  (`px_interaction_sample`) is deliberately INERT on the hot path
  ("no observer notification, no perception auto-invoke, no
  relation update — the hot path is inert; this is what a
  'process' is, versus 'state'"), with relations touched ONLY at
  phase transitions — the v0.4-essence closed-loop shape, already
  covered on the v6 arm by battery C9 (the Suchman three-arm:
  the press/ack/sample/commit trajectory, gap-visible, zero
  swallow — tape-level, no shipping API pulled in; since gate
  7 (differential7, the lockstep) ALSO measured against
  src/interaction.c itself: S1–S6 event-boundary quadruple
  alignment, falsified before landing); (2) `hit.c`
  is the 6th canonical abstraction (pure geometry queries:
  `px_region_at`/`px_afford_at` are LOOKUPS over the relation
  graph — a query over kernel state, which is the fold side's
  native shape, not a platform call in sight; neither file
  contains a platform syscall, a backend entry point, or an
  announcement/present/poll-shaped contract). VERDICT, registered
  against the CAVEATS discipline: the interaction/hit pair joins
  the kernel-semantics column of the port face's boundary table
  — NOT a fourth backend gate's subject. The v6 stratum's
  differential gates cover its semantics face as they cover every
  other kernel face (C9 + gate 7 differential7 for the
  trajectory — S1-S6 measured against src/interaction.c itself;
  gate 8 differential8 for the query shape — Q1-Q5 against
  src/hit.c, after the citation was CORRECTED: the first
  adjudication cited 'the 21/21 API-face gate for the query
  shape,' but gate 3's 21/21 covers the estimate/undo/animate
  face and NO gate then measured px_region_at/px_afford_at —
  the citation was chain-level prose, not instrument-level
  fact, the exact drift the citation discipline exists to
  catch, and the audit that found it is the same session's
  closure sweep); porting it is the adoption Stage-2
  window's work (identical observable output), NOT this ADR's
  adapter-fold work. No fourth face is opened; the three-face
  port is COMPLETE as measured, and the boundary adjudication is
  now recorded instead of implied.
- 2026-12-10 (filing): the design's platform-dependent testing face
  (D-Bus sessions, X servers, atk-bridge include paths) CANNOT be
  hermetic in this sandbox — the per-backend gates will drain against
  read-back mocks (the a11y ring's own shape) rather than live
  platform sessions. Registered up front (the Consequences-Negative
  entry), restated here so the first port's gate design does not
  discover it as a surprise.
- 2026-12-10 (filing): the AT-SPI bridge's 719 lines encode
  distro-specific and orca-specific behaviors (its own header names
  them); a fold-side port re-earns that knowledge — the transfer is
  NOT done by this design, and the first a11y port's gate may
  surface fold-inexpressible shapes (Refutation 1's live risk).

## Alternatives Considered

### Alternative 1: Port backends as kernel extensions (adapter writes into kernel state)

- What: give backend adapters direct mutation rights over the band's
  world (synchronous updates, mid-callback state fixes).
- Why rejected: it re-creates the per-abstraction state cells behind
  the adapter layer — the exact default the band replaced — while
  LOOKING like platform pragmatism. The shipping kernel itself never
  did this (its own contracts are pull-shaped); it would be a NEW
  entanglement invented during the port. Rejected structurally.

### Alternative 2: Defer the design until the adoption ADR

- What: leave the backend face unspecified until the swap decision
  is filed, design then.
- Why rejected: the adoption ADR must cite a design, not a gap —
  deferral just moves the hole to the least-reviewable moment. The
  port face's research half (four source-level contract readings)
  is available NOW and cheap; the design is filed while the
  readings are fresh. Rejected on timing, not substance.

### Alternative 3: Backends stay shipping-kernel-only forever

- What: even on adoption, keep a11y/window/font backends in the
  shipping layer, v6 handles only the semantic core.
- Why rejected: it halves the replacement (a kernel that needs the
  old kernel's backends to reach a human is not a replacement), and
  it creates a permanent two-kernel shipping shape the strata
  discipline exists to avoid. Rejected for coherence, but registered
  as the fallback the adoption ADR MAY choose if the per-backend
  gates prove fold-inexpressible (Refutation 1's outcome).

## References

- ADR-0052 (the stratum this face ports onto; its Decision 5b names
  this ADR's subject as the bounded remainder's largest item, and its
  gate chain — 13/13 + 10/10 + 21/21 — is the instrument chain this
  face inherits)
- `src/a11y.c` + `src/a11y_bridge_atspi.c` (the shipping a11y
  contract: pull-side announcement ring + query-side bridge lifecycle
  — the port's reference readings)
- `include/planex/window.h` + `src/headless.c` (the window contract:
  px_fb wrapper, present/poll as the only two entry points)
- `src/fb.c` (the pure pixel-buffer contract)
- ADR-0036 (the paradigm-check discipline this ADR fills)
- `measurements/e2-tearing-leg/` (the frozen write-instant announce
  shape — Decision 2's regression reference)

## HISTORY

- 2026-12-10 — Filed as Proposed. The backend port face gets its
  contract before its code: four source-level readings establish the
  shipping backends were ALREADY query-side drains (a11y ring +
  bridge attach/detach; window present/poll; fb pure queries; closure
  feedback's send-less buffer), so the port face is an alignment of
  the paradigm to what the platform contracts already are — adapters
  as folds, channel law unchanged, actor boundary held both
  directions. No implementation accompanies this ADR by design; each
  backend's port lands as its own stratum with its own gate.
- 2026-12-10 — The first per-backend gate lands (thirteenth stratum
  commit): the a11y adapter face is measured fold-expressible —
  gate layer 4, 11/11, with the attach/steady/capacity/rate/purity
  laws all holding and one honest find (the inverted until/since
  parameter pair) registered. The CAVEATS row for fold-
  expressibility moved from DESIGN to MEASURED for a11y.
- 2026-12-10 — The second per-backend gate lands (fourteenth stratum
  commit): the window/fb adapter face is measured fold-expressible —
  gate layer 5, 8/8 (present as a frame-time render fold, the event
  stream arriving from the band, the pixel plane as a world-fold
  derivation, the purity law), with three honest finds registered
  (the 60-default max-frames assumption, the key/key_char event
  half, and the two link stubs for fb.c's never-driven edges). Both
  risk-ordered backend faces now measured; font remains the last
  design-claimed face.
- 2026-12-10 — The third and final per-backend gate lands (fifteenth
  stratum commit): the font adapter face is measured fold-expressible
  — gate layer 6, 10/10 (the metrics contract, glyph determinism,
  the out-of-range fallback, the render-plane derivation, purity),
  with one honest find registered (the glyph face is a font.c-internal
  contract the gate pierces with fb.c's own declaration shape). All
  three backend faces now measured; the bounded remainder's backend
  item closes at the evidence level — what remains unmeasured is
  only the ecosystem condition and the adoption procedure itself.
