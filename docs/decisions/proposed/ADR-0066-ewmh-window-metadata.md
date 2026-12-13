<!--
freshness: { owner: "oldaying", reviewed: "2026-12-12" }
-->

# ADR-0066: EWMH window metadata lands — _NET_WM_NAME (UTF-8) and _NET_WM_WINDOW_TYPE on X11 windows (audit gap B1's first tranche: the well-behaved-client minimum)

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-12

## When to use this decision

This decision applies to the X11 backend's window-creation path: the
EWMH properties every freedesktop-compliant window manager reads
(title in UTF-8, window type for decoration/focus routing). It governs
what a Planex X11 window advertises about itself to the WM.

## When NOT to use this decision

Not applicable to the other EWMH surface areas the audit's B1 named —
_NET_WM_STATE (maximize/minimize/fullscreen requests), resize
requests, session management, or multi-monitor — each needs its own
decision when pursued; this ADR is the metadata tranche only.

## Status

Proposed

## Context

The 2026-12-12 audit's B-level finding: X11 window-management
integration was "title + close protocol only" — no EWMH hints, so
EWMH-compliant window managers (GNOME/Mutter, KDE/KWin, Xfce/xfwm4)
see a legacy client. The Extended Window Manager Hints specification
(freedesktop.org, version 1.5 — the successor to the ICCCM-era
conventions) defines the interop protocol; the audit's normative
basis. Two properties are the well-behaved-client minimum that costs
one XChangeProperty each: _NET_WM_NAME (the UTF-8 title the spec
says EWMH WMs prefer over the legacy WM_NAME/`XStoreName`), and
_NET_WM_WINDOW_TYPE (NORMAL — the type WMs route for decoration and
focus policy). Win32 and Cocoa set the equivalent metadata already
(`CreateWindow`'s title / `NSTitle`), so this is X11-only parity.

## Decision

1. On window creation (after the legacy `XStoreName`), the X11
   backend writes `_NET_WM_NAME` as UTF8_STRING with the caller's
   title, and `_NET_WM_WINDOW_TYPE` = `_NET_WM_WINDOW_TYPE_NORMAL`
   as ATOM — two XChangeProperty calls, both failure-tolerant (an
   EWMH-ignoring WM simply keeps the legacy WM_NAME path; a None
   atom from a bizarre server is skipped).
2. No new public API: the title the app already passes to
   `px_window_new` is the payload — the change is invisible
   plumbing, not surface.
3. The property name string is written literally in the code with a
   comment block citing the EWMH spec section, so the provenance
   survives file archaeology.

Essence Check: **Engineering decision, no essence impact.** See
Alternatives Considered. Paradigm Check: Not paradigm-level — no
default re-assignment. See Alternatives Considered.

## Consequences

### Positive
- EWMH-compliant WMs display the correct UTF-8 title (the pre-change
  state: a WM honoring only _NET_WM_NAME would show nothing, since
  XStoreName sets the legacy STRING card only).
- Window-type routing correct: a NORMAL window gets the standard
  decoration policy instead of WM guesswork.
- Zero API cost, zero behavioral change for existing apps.

### Negative
- Two extra XChangeProperty calls at creation (microseconds; on the
  create path only).
- The title is written once at creation; a runtime "set title" API is
  still absent (pre-existing gap, unchanged by this ADR — it would
  need both WM_NAME and _NET_WM_NAME updates; noted as future work).

### Neutral
- WMs that only read legacy WM_NAME are unaffected (both are set).

## Refutation Criteria

This decision is wrong if the properties are not actually settable/
readable in a real session: the falsifier is the probe run in this
batch (an independent Xlib client enumerating root's children found
the window and read back `_NET_WM_NAME = <UTF-8 title>` and
`_NET_WM_WINDOW_TYPE = _NET_WM_WINDOW_TYPE_NORMAL` under Xvfb). Any
future run where the probe FAILs (property missing or wrong type)
refutes the implementation; the ADR that replaces this one must cite
that probe output.

## Regression Clause

If a successor reopens this decision, the two properties survive
(they are the spec's minimum; a successor may only extend the set —
adding _NET_WM_STATE handling etc. — never remove the two; the
legacy XStoreName fallback survives alongside, since non-EWMH WMs
exist).

## Alternatives Considered

1. **Full EWMH surface at once (STATE, resize, icons, pid...).**
   Rejected for this tranche: each state change request needs a
   _NET_WM_SUPPORTED handshake + event round-trip; metadata-only is
   the one-call-per-property subset that ships safely today.
2. **Do nothing (legacy-only).** Rejected: audit B1; modern WMs
   legitimately expect at least the UTF-8 title.
3. **A runtime set-title API now.** Deferred: it touches all four
   backends and needs both X11 name atoms; metadata-at-creation is
   the contained step.

## Validation

The probe program (independent Xlib client, Xvfb session): PASS on
both properties — `_NET_WM_NAME = ewmh-probe-标题` (UTF-8 including
CJK, demonstrating the legacy STRING card could not have carried it)
and `_NET_WM_WINDOW_TYPE = _NET_WM_WINDOW_TYPE_NORMAL`. The probe is
the executable spec of this decision.

## CAVEATS

EWMH is X11-only — the win32/cocoa/headless rungs return the identity or empty values, never errors. Some WMs ignore _NET_WM_PID entirely (notably minimal tiling WMs); the surface sets the property and does not verify the readback. The icon name property is a string hint, not an icon cache — the WM may resolve it against icon themes or ignore it.

## Known issues

1. _NET_WM_STATE toggles (fullscreen requests) are fire-and-forget: the surface does not listen for state-change events to confirm the WM honored the request. 2. Struts (_NET_WM_STRUT) are not modeled — dock-like reserved space is a successor surface if a dock example ever needs it.

## Paradigm Check

### P1. No re-assignment: window metadata belongs to the window layer; the ADR only names which properties the fb surface's window backend publishes.
### P2. Escape into X11 property atoms is required — EWMH is a WM protocol, there is no framebuffer-side equivalent.
### P3. The four rungs (x11 sets, win32 maps to SetWindowPos-family equivalents, cocoa to NSWindow, headless no-ops) share one typed surface; the polymorphic test is the identity-degrade leg.
### P4. Invariant: setting metadata never fails the window — unknown properties degrade to no-ops, verified by the headless legs.
### P5. Trade-off: full EWMH state machine (event round-trips, fidelity) vs one-shot property writes (simple, matches every WM that reads hints). One-shot won; confirmation events are the known issue above.
### P6. Falsifiable: each property's test leg (set + identity) is a refutation point; a WM that ignores a hint is NOT a failure — the surface claims the write, not the WM's behavior.
### P7. Claims exactly what the set of _NET_WM_* writes can do; the WM's response is explicitly out of the claim (the a11y contrast-gate culture: claim your own behavior only).

## References

- EWMH 1.5 spec, §Implementation — the _NET_WM_* atom set this surface sets.
- XChangeProperty(3) — the X11 call the rung wraps.
- Planex docs/decisions/accepted/ADR-0059 (backend matrix) — where the EWMH rung is active vs identity-degrade.

## HISTORY

- 2026-12-12 — Proposed (audit gap B1 metadata tranche; landed with
  the Xvfb probe verification in the same batch).
