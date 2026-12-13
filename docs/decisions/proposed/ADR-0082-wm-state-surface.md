# ADR-0082: fullscreen + struts — the WM-state surface, delivered with the dock example that justified it

## Status

Proposed (v0.10.1)

## Context

ADR-0066 (the EWMH metadata surface) registered two halves as Known
issues: *"_NET_WM_STATE toggles (fullscreen requests) are
fire-and-forget"* and *"Struts (_NET_WM_STRUT) are not modeled —
dock-like reserved space is a successor surface **if a dock example
ever needs it**."* The condition is the point: struts without a
consumer is protocol plumbing. This ADR ships both together — the
fullscreen toggle and the struts reservation — plus the dock example
that is the registered justification. It is the last registered
surface with a concrete delivery condition; what remains after this
(Cassowary general constraints, per ADR-0067) is explicitly low-
priority there.

## Decision

Two functions, four rungs, one example:

```c
int  px_window_set_fullscreen(px_window* w, bool fullscreen);
int  px_window_set_struts(px_window* w, int l, int r, int t, int b);
```

- **x11**: fullscreen = the EWMH client-message dance (`_NET_WM_STATE`
  ADD/REMOVE `_NET_WM_STATE_FULLSCREEN`, sent to the active window
  per `_NET_ACTIVE_WINDOW`, falling back to ourselves for minimal
  WMs); struts = `_NET_WM_STRUT_PARTIAL` (12 cardinals; the four
  edges plus full-edge ranges) AND the legacy `_NET_WM_STRUT` form
  for older WMs.
- **win32**: fullscreen = borderless over the monitor the window is
  on (`MonitorFromWindow` + `SetWindowPos`, remembering the restore
  placement); struts = recorded only (SHAppBarMessage is a shell
  notification, not a reservation — recording is the honest degrade,
  not faking an AppBar).
- **cocoa / headless**: recorded only (the documented degrade; the
  collection-behavior toggle is cocoa's own successor question).
- **examples/dock_struts.c**: a 48px bottom-edge dock bar reserving
  its band, with the fullscreen toggle wired — the condition ADR-0066
  named, now an example on disk and in both build systems (the
  sync gate counts 30/30/30).

Fire-and-forget is inherited verbatim from ADR-0066: the request
contract is asserted (rc 0 = sent), never the WM's confirmation —
a WM MAY refuse, and the surface does not listen.

## Alternatives Considered

1. **Struts only (skip fullscreen).** Rejected: they are one EWMH
   state family, one ADR's halves; splitting them doubles the ADR
   overhead for the same surface.
2. **win32 struts via SHAppBarMessage.** Rejected: it registers an
   AppBar with the shell (auto-hide behaviors, edge negotiation) —
   a different contract than a WM reservation; the record-only
   degrade is honest, the AppBar would be a fake strut.
3. **Assert WM confirmation (readback loops).** Rejected: ADR-0066's
   own ruling — fire-and-forget; a refusal is the WM's right.

## Consequences

window.h grows two declarations; each backend ~40 lines; the dock
example ~60. The request contract (0 = sent, -1 = error) is uniform
across rungs; degraded rungs return 0 for a successful recording —
the honest degrade reports its own success, not the platform's.

## Validation

`tests/test_wm_state.c` (FS1-FS5): guards (-1 on NULL); the request
contract on/off/again (idempotent requests); struts full, partial,
and unset (-1s clamp to 0 = the EWMH no-unset-but-zero rule); the
delivery condition enforced by the build-sync gate (30/30/30) —
NOT by a cwd-relative fopen (ctest runs from the build dir; the
first draft's FS4 leg false-failed exactly there, reworked). The
dock example verified on TWO rungs: headless (recorded) and X11
under Xvfb (real atoms, `struts rc=0`, clean exit).

## Refutation Criteria

This decision is wrong if: the request contract lies on any rung
(rc 0 without even recording — the degraded rungs' failure mode);
or the X11 strut cardinals are malformed (a WM would then ignore
them silently — the 12-field form with full-edge ranges is the
minimum-honor form, asserted by the atom write succeeding).

## Regression Clause

A successor may add confirmation listening (state-change events)
and the real cocoa collection-behavior toggle. The fire-and-forget
request contract survives for every caller that wants it; no
successor may make the request synchronous.

## CAVEATS

_NET_WM_STRUT_PARTIAL's fields 4..11 are zero here (full-edge
ranges); a partial-band dock (a strut that starts 200px from the
left) is a successor's field-filling, one property write away.
Some WMs want the window type set to DOCK to honor struts at all —
the example's window is typed NORMAL; a DOCK-typed variant is a
one-line successor (documented, not shipped: struts are the surface,
window typing is ADR-0066's).

## Known issues

1. Fullscreen on win32 mutates the window style (WS_CAPTION/
   WS_THICKFRAME off/on); an app that later changes its own style
   may race the toggle — the restore placement is remembered, the
   style is the app's to own after this call.
2. The x11 fullscreen message goes to the ACTIVE window (EWMH's
   rule for state changes on behalf of the user); under a WM that
   never sets _NET_ACTIVE_WINDOW the fallback is ourselves —
   documented, and the common case is the fallback anyway.

## HISTORY

- 2026-12-13: proposed (seventh post-restoration surface; closes
  ADR-0066's two registered halves with the condition it named).

## References

- ADR-0066 — the registration this closes (both halves), and the
  fire-and-forget rule this inherits.
- EWMH 1.5 spec, §_NET_WM_STATE and §_NET_WM_STRUT_PARTIAL — the
  wire forms the x11 rung writes.
- Microsoft Win32, SetWindowPos / MonitorFromWindow — the win32
  fullscreen basis.

## Paradigm Check

### P1. No re-assignment: WM state is the window layer's; the ADR adds two calls in that layer, nothing moves.
### P2. The escape is inherent: EWMH atoms and Win32 styles ARE the platform's state protocol — there is no framebuffer-side equivalent, same as ADR-0066.
### P3. Four rungs, one request contract; the polymorphic leg is FS2/FS3 across all of them (headless CI runs it; X11 verified under Xvfb locally).
### P4. The invariants: rc is the REQUEST truth (never WM confirmation); degraded rungs record honestly. Asserted by FS1-FS5.
### P5. Trade-off: real AppBar (win32) vs recorded degrade. Recorded won — SHAppBarMessage is a different contract; faking a reservation is worse than an honest no-op.
### P6. Falsifiable: the FS legs assert the request contract; the Refutation Criteria name the record-less degraded rung and the malformed-cardinal shapes.
### P7. Claims the request surface and the example delivery; explicitly no claim about WM confirmation (fire-and-forget) or partial-band struts (the zero-range note above).
