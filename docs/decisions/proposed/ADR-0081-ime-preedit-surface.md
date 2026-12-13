# ADR-0081: the IME-preedit surface — mid-cluster carets, the text-input layer's entry

## Status

Proposed (v0.10.1)

## Context

ADR-0075 (the shaped hit) registered in its scope note: *"Cluster-
INTERNAL anchoring is out of scope: IME preedit's mid-cluster carets
are the text-input layer's domain, honestly registered rather than
half-implemented."* The event class `PX_EV_IME_COMPOSE` existed since
Stage 9 — but no backend ever fired it: win32's GCS_COMPSTR branch
was an empty shell with a "Stage 15+" comment, X11 composes with
PreeditNothing (the IME's own window shows the preedit), and app.c's
COMPOSE case was a dead branch. The channel existed; the surface did
not. This ADR is the fourth of the 2026-12-13 cycle's feature
surfaces and the first in the text-INPUT direction (0076-0079 were
text-DIRECTION: selection, caches, wrapping).

## Decision

Four pieces, one surface:

1. **The event carries the caret**: `px_event.ime_caret` (byte
   offset into `ime_text`, -1 = none reported, past-end clamps).
   win32 converts GCS_CURSORPOS (characters) to a byte offset with a
   local UTF-8 walk. An EMPTY COMPOSE (text "") is the preedit-
   cancelled contract — win32 fires it when the composition empties.

2. **win32 fires the real rung**: GCS_COMPSTR → UTF-8 → queue
   PX_EV_IME_COMPOSE with text + caret. The empty case (clen == 0)
   fires the cancel. X11 keeps PreeditNothing as its documented
   degrade (on-the-spot preedit via XIM callbacks is registered as
   that backend's own successor — the honest split, same class as
   ADR-0076's Win32-PRIMARY degrade).

3. **headless scripts the channel**: `'i <text> <caret_chars>'` and
   `'I'` (cancel) — the same reason 'w' exists for the wheel: a
   channel is only testable if its event class is scriptable
   headless. The chars→bytes walk is the file's own helper.

4. **The renderer** `px_draw_preedit(fb, x, y, text, caret, font,
   fg, underline)`: the span drawn on the codepoint path (preedit is
   interim by definition — shaping applies to committed text, the
   layering every IME UI honors), a 2px underline 3px under the
   baseline (the platform preedit norm), and the I-beam bar at the
   caret's x — SNAPPED to the nearest boundary on ADR-0079's cluster
   list (nearest on either side: the IME does not know about
   ligatures; the renderer must never split one). Degraded rungs:
   the offset stands where the platform put it (the codepoint rule
   never splits what was not shaped).

## Alternatives Considered

1. **Fire COMPOSE from X11's XIM preedit callbacks.** Rejected for
   this ADR: on-the-spot XIM preedit is a callback-registration
   change with its own event-loop consequences; registering it as
   X11's successor keeps this ADR the LAYER decision (same class as
   the degraded rungs everywhere else in the family).
2. **Snap the caret in the backend (win32), not the renderer.**
   Rejected: the cluster list is the shaping layer's knowledge
   (ADR-0079's query); the backend would have to import shaping —
   a layering violation. The renderer is where the visual snaps.
3. **Draw the preedit on the shaped path.** Rejected: the text is
   by composition interim — a partially-composed ligature is not a
   ligature yet; the codepoint path is the honest one (and the
   same one every platform IME window uses for its inline span).

## Consequences

window.h: one field. app.h: `on_ime_compose(text, caret, user)`.
fb.h: one function. edit_visual.c: the renderer (~60 lines).
headless: two script lines + one helper. win32: the GCS_COMPSTR
rung (~45 lines). Nothing else changes; PX_EV_IME_COMMIT is
untouched (its path was already live).

## Validation

`tests/test_preedit.c` (PD1-PD5), 13 legs, first-run green: PD1 the
script lines (COMPOSE with text+caret, the cancel, the close); PD2
renderer guards (NULL/empty → 0); PD3 visibility (width > 0, the
underline band present); PD4 mid-cluster safety (a caret INSIDE a
3-byte CJK cluster renders without crash; -1 degenerates to the
span end); PD5 the compose→commit ordering. The full battery:
make 41/41 + preedit 13/13.

## Refutation Criteria

This decision is wrong if: a mid-cluster caret crashes or splits a
ligature on the rendered span (PD4); the empty COMPOSE is not
delivered on cancellation (the win32 contract — CI's windows rung
cannot compose headless, so the contract is asserted by the win32
code path + the headless 'I' line, documented here as the limit);
or the caret's x disagrees with the prefix-measure walk (the same
single-source rule px_draw_caret follows).

## Regression Clause

A successor may move preedit rendering onto the shaped path for
COMMITTED-looking spans (a composition-complete preedit), add
candidate-window rendering, or register X11's on-the-spot preedit.
The invariants: an empty COMPOSE always means cancelled; a caret
never splits a shaped cluster; the preedit span never touches the
committed text's layout.

## CAVEATS

win32's `ime_caret` is only as good as GCS_CURSORPOS: some IMEs
report it late or never in a composition; -1 (the degrade) is the
honest value then, and the renderer's span-end bar is the documented
fallback. The headless 'i' line cannot carry embedded spaces (the
%63s scanf) — the channel's test entry, not a text API.

## Known issues

1. X11's inline preedit remains PreeditNothing (the IME's own
   window); the registered successor is that backend's to claim.
2. The underline is 2px flat; the platform dotted style is a
   cosmetic successor at most.

## HISTORY

- 2026-12-13: proposed (sixth post-restoration surface; the first
  text-INPUT surface, closing ADR-0075's text-input-layer
  registration).

## References

- ADR-0075 — the registration this closes (mid-cluster carets are
  the text-input layer's domain).
- ADR-0079 — the cluster-boundary list the caret snaps to.
- Microsoft IMM32 documentation, WM_IME_COMPOSITION /
  GCS_COMPSTR / GCS_CURSORPOS — the win32 rung's basis.
- The in-repo precedent: px_draw_caret (ADR-0074) — the I-beam
  geometry this renderer reuses.

## Paradigm Check

### P1. No re-assignment: the event is the backend's, the callback the app's, the renderer the edit-visual layer's — each piece lands in its owning layer.
### P2. The escape is IMM32 (win32's own IME API) — inherent to a backend's native input path, same class as X11/GDI before it.
### P3. Four rungs: win32 real, x11 degrade, headless script, and the renderer's cluster-snap on the shaping rungs — the polymorphic leg is PD4 across all of them.
### P4. The invariants: empty COMPOSE = cancelled; no caret ever splits a cluster; the span is codepoint-path. All asserted (PD1/PD4).
### P5. Trade-off: snap in the backend vs the renderer. The renderer won — the cluster list is shaping-layer knowledge; backends must not import it.
### P6. Falsifiable: PD4 is the refutation leg (mid-cluster crash/split); the Refutation Criteria name the empty-COMPOSE and prefix-measure shapes.
### P7. Claims the channel, the renderer, and the degrade contract; explicitly no claim about X11 inline preedit (its own registered successor) or IME candidate windows.
