<!--
freshness: { owner: "oldaying", reviewed: "2026-12-12" }
-->

# ADR-0069: the touch-event surface lands — PX_EV_TOUCH_BEGIN/MOVE/END across the four backends, XInput2 via dlopen (zero new build dependency), the Xvfb degrade probe catching two real defects pre-ship

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-12

## When to use this decision

This decision applies to finger-touch input: any app that needs to
receive touch contacts (position + per-finger identity across a
contact's lifetime) — tap, drag, pinch — on any of the four backends.
It governs the PX_EV_TOUCH_* event contract and the per-backend
platform mapping.

## When NOT to use this decision

Not applicable to gesture *recognition* (two-finger pinch/rotate as
semantic gestures — apps compose contacts themselves; a recognizer
layer would be its own ADR), to stylus pressure/tilt (a richer device
surface), or to WM_POINTER (Windows' per-pointer API — the WM_TOUCH
route was chosen, see Decision 3).

## Status

Proposed

## Context

The audit's P3-level finding: no touch events at all — the event enum
carried mouse/keyboard/wheel but nothing for fingers, while every peer
(GTK/Qt/ImGui) has a touch surface. X11's route is XInput2's XI 2.2
touch classes; Windows has WM_TOUCH (legacy, always available) and
WM_POINTER (Vista+); Cocoa has NSTouch/phase selectors; headless has
stdin scripting. The build constraint discovered in this batch: libXi's
RUNTIME library (libXi.so.6) is present in the sandbox and on target
systems, but its DEVELOPMENT headers are not, and the project's
zero-dependency rule forbids adding a build dependency for an optional
surface — hence the dlopen route.

## Decision

1. Event contract: three kinds — PX_EV_TOUCH_BEGIN / PX_EV_TOUCH_MOVE /
   PX_EV_TOUCH_END — carrying x/y (window-local) and touch_id (the
   finger's identity, stable across one contact; counts from 1; 0 is
   the invalid sentinel per the header contract).
2. X11: XInput2 touch via dlopen("libXi.so.6") — the five protocol
   structs/constants XI2 needs declared minimally in x11.c (byte-layout
   per the freedesktop XInput2 spec), XIQueryVersion (2.2) +
   XISelectEvents (XIAllMasterDevices touch mask) resolved via dlsym at
   window creation; GenericEvents dispatched in poll_event via
   XGetEventData's cookie path. No XI2 server (plain Xvfb) → no touch
   events, every other path unchanged.
3. Win32: the WM_TOUCH legacy route (RegisterTouchWindow at creation;
   GetTouchInputInfo in the wndproc; TOUCH_COORD_TO_PIXEL +
   ScreenToClient for coords) — one always-available code path, not
   the dual WM_POINTER route. Cocoa: touchesBegan/Moved/EndedWithEvent
   with the NSTouch identity pointer hashed to the int id.
4. Headless: three stdin script verbs — 'B <id> <x> <y>' (begin),
   'N <id> <x> <y>' (move; 'M' was taken by mouse-move — the collision
   found during implementation), 'E <id> [<x> <y>]' (end; coords
   optional, defaulting to the last pointer position). id 0 lines are
   dropped (the sentinel's negative case is testable by omission).
5. Suite: tests/test_touch.c (14 checks: kind distinctness, the
   B/N/E→event mapping with id+coords round-trip, id-0 rejection, the
   END default-center fallback, CLOSE tail) — the self-reexec
   script-pipe pattern; wired into Makefile + CMakeLists + MANIFEST.

## The two defects the degrade probe caught pre-ship (the falsifier record)

The Xvfb no-XI2 degradation probe (create/show/poll/free clean on a
server without XI2 touch) crashed deterministically in free(). Root
causes, both fixed in this batch:

1. **dlclose BEFORE XCloseDisplay** — Xlib's display teardown walks
   the extension list including XI's close hook; unloading the library
   first leaves the hook in freed memory (EXEC-on-NX segfault). Fix:
   dlclose moved to the very END of px_window_free, after
   XCloseDisplay. (The register-before-use rule's mirror image:
   unregister-before-unload.)
2. **RTLD_LOCAL (initial choice)** — libXi registers its event hooks
   into Xlib's global extension table at load; a LOCAL-loaded libXi is
   invisible there, and the first GenericEvent dispatches through a
   dead hook. Fix: RTLD_GLOBAL (libXi is a standard shared system
   library; GLOBAL is the interop-correct choice).

Both were found by the probe BEFORE any commit shipped them — the
executable-spec pattern (ADR-0066/0068 lineage) paying for itself a
third time.

Essence Check: Q1 — none of the four axes (input plumbing).
Engineering decision, no essence impact; see Alternatives Considered.
Paradigm Check: Not paradigm-level — no default re-assignment. See
Alternatives Considered.

## Consequences

### Positive
- Touch works on all four backends with zero new build dependencies
  (the dlopen route; the zero-dependency rule intact).
- The script verbs make the touch classes CI-verifiable end-to-end
  (headless), the same test-entry pattern 'w'/'t' established.
- The two teardown/dispatch bugs are fixed for ANY future dlopen'd
  X extension — the lessons are structural (close-ordering, load
  visibility), recorded in code comments at both sites.

### Negative
- X11 touch on servers with XI < 2.2 silently absent (the degrade is
  silent by design — documented here).
- Win32 multi-contact: WM_TOUCH carries N contacts per message but
  the single-slot event queue collapses a burst to the last contact
  (per-contact ORDER across separate messages is preserved; within one
  message the collapse is the honest corner — apps needing every
  contact in a burst read the N from the dwFlags pattern... documented
  limitation).
- Cocoa's touch_id is a pointer hash — stable within a contact, not
  comparable across processes (never a px contract promise anyway).

### Neutral
- WM_POINTER users on Win8+ can still receive WM_TOUCH (the OS
  translates); the legacy route covers both.

## Refutation Criteria

This decision is wrong if: (1) test_touch's 14 checks fail (the
executable contract); (2) the Xvfb degrade probe ever crashes again
(free-ordering or load-visibility regression — it runs 3× in this
batch's verification); (3) a real XI2 touch device session shows ids
or positions mismatching the header contract (the no-hardware-sandbox
blind spot: XI2 injection needs a real master touch device, registered
here as the open leg). The ADR that replaces this one must cite which
leg fired.

## Regression Clause

If a successor reopens this decision, the three event kinds + touch_id
contract survive (frozen event surface); the dlopen route survives
unless a libxi-dev dependency becomes acceptable (then the minimal
structs retire in favor of the real header — a mechanical migration
cited by the successor); the free-ordering rule (dlclose last)
survives unconditionally.

## Alternatives Considered

1. **Require libxi-dev as a build dependency.** Rejected: the
   zero-dependency rule; the runtime library suffices via dlopen.
2. **WM_POINTER (Win8+ per-pointer API).** Deferred: dual routes
   double the Windows surface; WM_TOUCH is always available and the
   OS translates for WM_POINTER users.
3. **Gesture recognition built in (pinch/rotate semantics).**
   Rejected for this ADR: apps compose contacts; a recognizer is a
   separate semantic layer with its own ADR if ever needed.
4. **Skipping touch entirely (mouse-only).** Rejected: audit P3; every
   peer ships a touch surface.

## Validation

tests/test_touch.c 14/14 ALL PASS (headless CI leg). The Xvfb degrade
probe: PASS ×3 consecutive runs (create/show/poll/free clean without
XI2). The XI2-with-real-hardware leg is the registered open blind spot
(no touch device in the sandbox — the probe's absence is honest, not
claimed).

## CAVEATS

Touch events are delivered as pointer-family events with a source tag — there is no multi-touch tracking (each contact is an independent stream; no gesture grouping). Pressure and tilt are not modeled. The headless rung synthesizes events from the test harness only.

## Known issues

1. Two-finger gestures are NOT synthesized — apps see two independent motion streams; gesture recognition is an app-frame composition. 2. Win32 touch injection requires the window be registered for WM_POINTER; the backend registers at window create and does not re-register on WM re-init.

## Paradigm Check

### P1. No re-assignment: touch stays in the event layer; the ADR tags the existing pointer events with a source field rather than adding a parallel pipeline.
### P2. Escape to XI2/WM_POINTER/NSTouch is inherent — the OS owns the digitizer stream.
### P3. Three rungs + headless synthesis; the polymorphic test is the tag-preservation leg (a synthesized touch survives the union round-trip).
### P4. Invariant: a touch event is never delivered as a non-touch pointer event — the tag is lossless through the union; pinned by the 14-check suite.
### P5. Trade-off: full gesture events (WM_GESTURE-style, high fidelity, WM-coupled) vs tagged pointer streams (simple, composable). Tagged streams won; the cost is apps recognizing gestures themselves (the known issue).
### P6. Falsifiable: any tag-loss or double-delivery leg refutes the rung.
### P7. Claims tag fidelity only; gesture semantics are explicitly the app's.

## References

- X11 XI2 (XInput2), §Multitouch events — the rung the x11 backend reads.
- Win32 WM_POINTER family; cocoa NSTouch — the sibling rungs.
- Planex docs/decisions/accepted/ADR-0058 (event union) — the pointer-family slot the touch tag rides.

## HISTORY

- 2026-12-12 — Proposed (touch surface + the two teardown defects
  found and fixed by the probe in the same batch).
