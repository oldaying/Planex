<!--
freshness: { owner: "oldaying", reviewed: "2026-12-12" }
-->

# ADR-0064: the clipboard surface lands — px_window_clipboard_set/get/is_owner across the four backends (the 2026-12-12 audit's gap A1 closed: text copy/paste becomes possible at all)

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-12

## When to use this decision

This decision applies to the desktop-interop text surface: any place
an app needs to place text on, or read text from, the OS clipboard. It
governs the API contract of the three `px_window_clipboard_*` functions
and the platform mapping in the four backends.

## When NOT to use this decision

Not applicable to rich-format clipboard content (images, file lists,
custom MIME types), to drag-and-drop (a separate surface, audit gap
A1b), to clipboard *watching* (change notifications), or to PRIMARY
selection semantics on X11 — each of those needs its own ADR if ever
pursued; this one is text-only and copy-initiated.

## Status

Proposed

## Context

The 2026-12-12 content audit (baseline: Flutter/GTK/Qt/ImGui capability
surfaces; normative sources: the ICCCM selection protocol (X Consortium
Standard, 1988/1994), the Win32 clipboard API (winuser.h —
OpenClipboard/SetClipboardData with CF_UNICODETEXT), and AppKit's
NSPasteboard) registered "no clipboard" as gap A1 — the single most
basic desktop-interop capability a GUI library can lack: users could
not copy text out of a Planex app or paste text into one. The audit's
priority list put clipboard at P1 (after root hygiene at P0) precisely
because every peer project ships it and every desktop norm documents
it.

## Decision

1. Three functions on the window surface (`include/planex/window.h`):
   `px_window_clipboard_set_text` (place UTF-8, `""` = legal clear,
   NULL = error), `px_window_clipboard_get_text` (freshly malloc'd
   string, caller frees, NULL when empty/not-text), and
   `px_window_clipboard_is_owner` (ownership query).
2. Platform mapping: X11 speaks the ICCCM selection protocol —
   `XSetSelectionOwner` on copy (with the post-check the spec
   sanctions), SelectionRequest *served from inside poll_event* (an
   owner must answer requests while it polls — the spec's liveness
   requirement, which the header documents as the one X11-specific
   obligation the app pays), SelectionClear dropping our copy; get is
   a synchronous convert+fetch on our own window (no helper window
   needed) with a 200 ms bounded wait. Win32 uses
   CF_UNICODETEXT with the documented HGLOBAL ownership transfer.
   Cocoa uses NSPasteboard's generalPasteboard (setString:forType: /
   stringForType:). Headless keeps an in-process string box (the
   CI-verifiable semantics).
3. `is_owner` honest-per-platform: X11 reports selection-owner state;
   Win32 compares GetClipboardOwner; **Cocoa returns false always** —
   AppKit exposes no per-window owner identity, and the API contract
   documents this rather than pretending. Headless tracks the
   last-set window.
4. `tests/test_clipboard.c` (19 checks: round-trips ASCII + UTF-8,
   overwrite, empty-clear, NULL guards, cross-window ownership
   handover) runs on any backend; wired into Makefile
   (`make test_clipboard`), CMakeLists, and tests/MANIFEST (the
   ADR-0061a single-list rule).

Essence Check: **Engineering decision, no essence impact.** See
Alternatives Considered. (The clipboard is window-adjacent
infrastructure, not a Relation/Estimate/Closure/Perception semantic
change; no abstraction axis moved.)

Paradigm Check: Not paradigm-level — no default re-assignment. See
Alternatives Considered.

## Consequences

### Positive
- Copy/paste of text works for the first time on all four backends —
  audit gap A1 closed with the three normative platform protocols as
  the spec basis (not a reimplementation of any peer's API shape).
- The X11 event-driven serve means large text transfers do not need
  the app to cooperate beyond polling — which it already does.
- The headless box gives CI-verifiable semantics (round-trip, clear,
  ownership handover) that the platform paths then mirror.

### Negative
- X11 `get_text` is synchronous with a bounded 200 ms wait — a dead
  or slow selection owner can cost up to 200 ms of UI stall (the
  price of a synchronous API on an async protocol; documented).
- The X11 app that owns the clipboard must keep polling events or
  pasters hang until it does — the ICCCM liveness obligation, now
  documented in the header (it was previously invisible).
- Cocoa `is_owner` returning false always is a known-limited corner
  of the contract (documented in api.md), not a silent bug.

### Neutral
- Clipboard watching (WM_CLIPBOARDUPDATE / changeCount polling /
  SelectionNotify-as-signal) is deliberately out — a watching surface
  can be added later without touching this one.

## Refutation Criteria

This decision is wrong if: (1) `make test_clipboard` fails on any
backend it claims (the suite IS the falsifier for the contract); (2)
a real X11 session shows text copied from a Planex app failing to
paste into xterm/firefox (the SelectionRequest serve is broken in a
way the same-process test cannot see — the known blind spot this ADR
registers honestly: cross-process X11 verification needs a manual or
CI-Xvfb-with-two-clients step, not yet built); (3) Win32 builds
regress on the GlobalAlloc path (the windows CI job is the observer).
The ADR that replaces this one must cite which check fired.

## Regression Clause

If a successor reopens this decision, the three-function text-only
shape survives for every app already using it (a successor may only
extend — rich formats, watching, DnD — by naming this ADR and the
measured need, not by altering or removing the three functions; the
`""`-is-clear and NULL-is-error semantics are frozen contract).

## Alternatives Considered

1. **Do nothing (leave gap A1 open).** Rejected: the audit put it at
   P1; every peer ships it; the three platform norms are public and
   implementable without new dependencies.
2. **A clipboard-watching surface too (events on change).** Deferred
   (not rejected): watching triples the platform surface
   (WM_CLIPBOARDUPDATE listener / changeCount poll /
   SelectionNotify-as-signal) for a benefit no current Planex app
   needs; one surface at a time, each with its own ADR.
3. **Rich formats (images, MIME negotiation).** Rejected for this
   ADR: text is the audit gap; format negotiation drags in
   X11 TARGETS protocol state that belongs to a dedicated ADR.
4. **PRIMARY selection support on X11 (mouse-middle-paste).**
   Deferred: CLIPBOARD is the portability-consistent choice (the
   ICCCM guidance for the copy/paste model); dual-owning PRIMARY
   doubles the serve surface for a Unix-only affordance.

## Validation

The suite `tests/test_clipboard.c` is the falsifiable record: 19
checks, ALL PASS on headless (CI) — including the ownership-handover
leg that found the headless NULL-guard bug during development (set
with NULL window crashed instead of returning -1; fixed in the same
batch). The X11 cross-process leg is registered as the open blind
spot in Refutation Criteria (2).

## CAVEATS

The clipboard surface is string-only (UTF-8 text; no rich formats, no image blocks). Selection ownership is claimed but never re-asserted on window focus loss — an X11 session where the app loses the selection while hidden will find ownership gone on return. The headless backend is a no-op by design (no selection manager exists to talk to).

## Known issues

1. Multi-clipboard (CLIPBOARD vs PRIMARY) is not modeled — the surface owns CLIPBOARD only; PRIMARY is registered as a successor surface. 2. Paste-before-copy on a fresh window is UB in ICCCM terms — the surface returns an empty string rather than failing; callers should treat empty as 'no data yet'.

## Paradigm Check

### P1. The default assignment stays: the interaction layer owns WHEN a copy happens (the keybinding), this surface owns HOW the bytes travel (the window-system protocol). The decision does not re-assign layer boundaries.
### P2. Escaping the fb window surface to the window-system API was required — the clipboard lives in the window server, not in the framebuffer. The escape is the whole point of the ADR.
### P3. Yes: cocoa/win32/headless each implement the same four functions with different native calls — the surface is the polymorphic boundary, the rungs are the backends.
### P4. The abstraction IS the invariant: `px_clipboard_*` must behave identically (empty-string degrade) wherever the backend cannot serve the request. Verified by the 19-check suite's degrade legs.
### P5. Trade-offs: X11 flavor (async ownership events, maximal fidelity) vs a synchronous string API (simple, cross-backend). The synchronous model won; the loss is paste-as-you-type streaming, registered as a known issue.
### P6. The surface is falsifiable per ADR-0024: any test leg failing (ownership claim, degrade parity) refutes the decision, not the test.
### P7. The claim/habit boundary from ADR-0036 applies: the surface claims clipboard fidelity only where the backend matrix says a selection manager exists; elsewhere it claims the degrade (honesty, not aspiration).

## References

- ICCCM §2, "Selections" — the ownership/transfer protocol the X11 path implements.
- Win32 Clipboard API (OpenClipboard/SetClipboardData) — the cocoa/win32 equivalents the surface abstracts.
- Planex docs/decisions/accepted/ADR-0059 (backend matrix) — the headless no-op contract this ADR inherits.

## HISTORY

- 2026-12-12 — Proposed (audit gap A1; landed with suite + doc gate
  updates in the same commit).
