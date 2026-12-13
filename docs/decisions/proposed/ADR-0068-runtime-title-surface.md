<!--
freshness: { owner: "oldaying", reviewed: "2026-12-12" }
-->

# ADR-0068: the runtime title surface lands — px_window_set_title + px_window_title on all four backends (the pre-existing gap ADR-0066 registered, closed with the same dual-card discipline)

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-12

## When to use this decision

This decision applies to runtime window-title changes: any app that
needs to update the title bar after creation (document-style apps
showing the current filename, counters, "unsaved changes" markers).
It governs the `px_window_set_title` / `px_window_title` contract and
the per-backend platform mapping.

## When NOT to use this decision

Not applicable to per-tab or per-pane titles (those are app-drawn
content, not the window-manager title bar), nor to window icons, roles,
or other WM metadata — each is its own future surface.

## Status

Proposed

## Context

ADR-0066 (the EWMH metadata tranche) registered as an honest
pre-existing gap: "a runtime set-title API is still absent — it would
need both X11 name atoms updated and a four-backend surface." The
2026-12-12 autonomous-cycle plan picked that registered gap as its
first batch: closing gaps the repo itself has already named is the
highest-confidence work there is. The discipline to carry over from
ADR-0066: X11 title state lives on TWO cards (legacy WM_NAME via
XStoreName for non-EWMH WMs; _NET_WM_NAME UTF-8 for EWMH WMs) — a
runtime title API that updates only one leaves the audiences
disagreeing; the creation path set both, the runtime path must too.

## Decision

1. `int px_window_set_title(px_window*, const char* title)` — UTF-8,
   applied immediately; NULL or empty title is -1 (every platform
   requires SOME title); 0 on success, -1 on platform refusal.
2. `const char* px_window_title(const px_window*)` — zero-copy read
   (internal pointer, stable between sets, changes per set; NULL
   only for NULL window; initial value = the px_window_new title, ""
   when none was given).
3. X11: BOTH cards in one call — XStoreName (legacy) + XChangeProperty
   on _NET_WM_NAME as UTF8_STRING (EWMH) — then XFlush. Win32:
   SetWindowTextW (the W variant — the A variant would lose
   non-ACP glyphs). Cocoa: [NSWindow setTitle:] with the UTF-8
   conversion failing honestly on invalid UTF-8. Headless: storage
   only (the title bar is a BMP script's fiction; the query semantics
   stay CI-testable).
4. Every backend keeps its own copy of the title string (the read
   contract's storage), freed in px_window_free.
5. Suite: tests/test_window_title.c (16 checks — round-trip, UTF-8,
   zero-copy pointer identity semantics, guards, long-title
   allocation path, creation-title default), wired into Makefile +
   CMakeLists + tests/MANIFEST. The X11 dual-card leg gets the Xvfb
   probe (the ADR-0066 pattern): an independent Xlib client reading
   BOTH WM_NAME (XFetchName) and _NET_WM_NAME
   (XGetWindowProperty) after a set_title.

Essence Check: Q1 — none of the four axes (window-adjacent
infrastructure). Engineering decision, no essence impact; see
Alternatives Considered. Paradigm Check: Not paradigm-level — no
default re-assignment. See Alternatives Considered.

## Consequences

### Positive
- The registered gap closes with the creation path's discipline
  intact (both cards agree at every moment; no WM ever sees a stale
  or blank title after a rename).
- The zero-copy read contract makes polling the title free (no
  allocation on the read path — the counter-style apps that would
  poll it in a render loop pay nothing).
- Headless semantics make the contract CI-verifiable; the Xvfb probe
  makes the platform side falsifiable.

### Negative
- One string copy per set_title (allocations on title-change paths
  only — the read path stays zero-copy by design).
- Cocoa's read side comes from OUR storage, not the live NSWindow
  (a title set by external AppKit code would not be seen — the honest
  limitation of the zero-copy contract, documented here).

### Neutral
- Title changes before show() apply whenever the platform window
  exists (the header says "on the platform's own schedule").

## Refutation Criteria

This decision is wrong if: (1) test_window_title's 16 checks fail
(the suite is the executable contract); (2) the Xvfb probe FAILs on
either card (a WM would see a disagreeing pair — exactly the bug the
dual-card discipline exists to prevent); (3) a title observed by a
real WM does not match px_window_title's return (the storage and the
platform disagreeing). The ADR that replaces this one must cite which
leg fired.

## Regression Clause

If a successor reopens this decision, the two-function shape and the
zero-copy read contract survive (frozen API); the dual-card X11
discipline survives unconditionally — a successor may only change
internals with the probe's green re-run cited.

## Alternatives Considered

1. **One card only (EWMH _NET_WM_NAME).** Rejected: non-EWMH WMs
   would see stale titles — the exact disagreement the creation path
   never had.
2. **Title-events (WM noticing external title changes).** Rejected:
   the read contract is pull-based zero-copy; watching external
   renames is a different surface (and Cocoa has no per-window
   identity for it anyway).
3. **Empty title allowed (platform default).** Rejected: -1 is the
   honest error — Win32 shows a blank bar, X11 WMs improvise;
   "some title" is the sanest contract.

## Validation

16/16 checks ALL PASS (headless CI path); the Xvfb probe PASS on BOTH
cards (WM_NAME legacy + _NET_WM_NAME UTF-8, title with CJK — "改名"
proves the W-variant/UTF-8 path carries what the A-variant/STRING
cards cannot). The probe is the executable spec of the dual-card leg.

## CAVEATS

The title is a UTF-8 string set at runtime; the surface does not shape it — an RTL title renders through the same shaped-draw path the app chooses (the title bar is the WM's, on X11 the WM may render it differently). The headless rung stores the string (queryable) and draws nothing.

## Known issues

1. Long titles are not elided by the surface — the WM or the app's draw path owns ellipsization; the surface passes the full string through. 2. Concurrent set-title from two threads is last-write-wins with no lock; the fb window surface is documented single-threaded (v0.6 contract).

## Paradigm Check

### P1. No re-assignment: the title is window-layer state; the ADR adds a typed getter/setter pair, not a new layer.
### P2. Escape to the window-system property calls is inherent (same family as ADR-0066).
### P3. Four rungs, one surface: set/get behave identically modulo rendering; the headless legs pin the store-and-query contract.
### P4. Invariant: set-then-get returns the exact bytes set (no normalization, no truncation) — pinned by the 16-check suite.
### P5. Trade-off: WM protocols (full fidelity) vs simple property stores; simple won — elision and concurrent title animation are explicitly out.
### P6. Falsifiable: any get≠set leg, or a backend that mangles multibyte titles, refutes the rung.
### P7. Claims byte-preservation of the title string, nothing about how any WM displays it.

## References

- X11 XStoreName(3) / XSetWMName — the rung the x11 backend wraps.
- Win32 SetWindowTextW; cocoa NSWindow.title — the sibling rungs.
- EWMH §Unmanaged windows — why the WM's title bar rendering is out of this surface's claim.

## HISTORY

- 2026-12-12 — Proposed (the registered gap from ADR-0066, closed
  with the same discipline).
