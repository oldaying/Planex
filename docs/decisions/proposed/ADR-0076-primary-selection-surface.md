# ADR-0076: the PRIMARY-selection surface — X11's second selection, one honest contract

## Status

Proposed (v0.10.1)

## Context

ADR-0064 (the clipboard surface) closed the 2026-12-12 audit's gap A1
and registered, in its Known issues #1: *"Multi-clipboard (CLIPBOARD
vs PRIMARY) is not modeled — the surface owns CLIPBOARD only; PRIMARY
is registered as a successor surface."* This ADR is that successor.

The X11 world has two selections. CLIPBOARD is the explicit
copy/paste channel (Ctrl-C/Ctrl-V); PRIMARY is the *selection itself*
— the last highlighted text, pasted by middle-click. A GUI toolkit
that models only CLIPBOARD is deaf to half of X11's text-transfer
convention: every primary-paste into its windows yields nothing, and
every highlight inside its windows steals nothing (the desktop's
PRIMARY keeps whatever it had).

The 2026-12-13 CI-restoration cycle left all four workflows green at
67b19fc; this ADR is the first post-restoration feature surface,
chosen from the successor inventory because it is the only
completely-specified registration (semantics, owning layer, and
independence constraint all written by ADR-0064) and it shares
ADR-0064's entire infrastructure (the ICCCM dance, the poll_event
serving rule, the strdup-local discipline).

## Decision

Add a PRIMARY surface alongside the clipboard, in the same layer
(the window backend), with three functions mirroring ADR-0064's trio:

```c
int   px_window_primary_set_text(px_window* w, const char* text);
char* px_window_primary_get_text(px_window* w);
bool  px_window_primary_is_owner(const px_window* w);
```

The **contract is the string round-trip plus independence**: set →
get returns the exact bytes; PRIMARY and CLIPBOARD are separate state
(setting, overwriting, or losing one never touches the other); the
guards (NULL text → -1, NULL window → refusal, "" is a legal clear)
mirror ADR-0064 verbatim. Platform fidelity — real selection
ownership, real SelectionRequest serving, real SelectionClear
liveness — is the X11 backend's alone, exactly as ADR-0064 scoped
fidelity to X11's ICCCM and left Win32/Cocoa at their native
clipboard APIs.

## Rungs (the degradation ladder, one surface)

- **x11**: the full rung. `PRIMARY` is interned once at window_new;
  `prim_text` is per-window storage beside `clip_text`.
  `primary_set_text` runs the same ownership dance
  (XSetSelectionOwner + the get-owner post-check); poll_event's
  SelectionRequest handler now routes by the *selection* atom —
  PRIMARY requests are served from `prim_text`, CLIPBOARD requests
  from `clip_text`, same UTF8_STRING/XA_STRING/TEXT targets.
  SelectionClear routing is symmetric: losing PRIMARY drops
  `prim_text` only; losing CLIPBOARD drops `clip_text` only.
  Teardown releases both selections and frees both strings.
- **win32 / cocoa**: no PRIMARY concept exists (middle-click paste
  is a desktop/WM feature, not a selection an application can own).
  The honest degrade is a per-window stored string: set/get/is_owner
  round-trip it. This is a *degrade*, not a simulation of X11
  semantics — the header comment says so; nobody should read
  `primary_is_owner() == true` on Win32 as "I own an X selection".
- **headless**: a single global box beside the clipboard box (the
  test-only surface ADR-0064 defined); the two boxes are independent.

## Alternatives Considered

1. **Fold into the clipboard API (a `which` argument).** Rejected:
   a boolean-parameterized function is two APIs wearing one signature;
   the guards differ (PRIMARY's "" is *more* legal than clipboard's,
   whose clear has UI meaning), and the independence contract would
   be implicit in a shared function's discipline rather than
   enforced by separate storage.
2. **Win32/Cocoa: synthesize PRIMARY from the clipboard.** Rejected:
   it would *fabricate* independence violations — copying would then
   overwrite the highlight, which is precisely the coupling this ADR
   forbids on the platform where both exist.
3. **Skip non-X11 backends (link error).** Rejected: the suite matrix
   runs everywhere (headless CI); a surface whose tests can only run
   on X11 would starve CI exactly the way the text-family targets
   did before the f48f00c rekey.

## Consequences

The four backends each carry ~40 lines. The public header grows by
three declarations and one honesty note. The X11 backend's
poll_event grows by the selection-atom routing (three comparisons).
Nothing else in the repo changes; the clipboard surface's behavior
is byte-identical (its requests were `selection == clip_atom` before
and remain so).

The v0.10 audit's residue class (ADR-0071) gains no new entry: this
surface *closes* a registered deferral rather than opening one.

## Validation

`tests/test_primary.c` (PR1-PR7, the CI-verifiable legs): round-trip
byte-exact; NULL guards; ownership before/after; **independence in
both directions** (the PR4 pair — PRIMARY set does not disturb a
CLIPBOARD copy and vice versa); overwrite; empty-as-clear; UTF-8
multibyte. Verified on three rungs: headless (the CI floor), X11
under Xvfb (real selection ownership and real atom routing — the
full rung), and the shim build (no FT/HB, unrelated to this surface,
still green). make test 41/41; ctest 41/41.

## Refutation Criteria

This decision is wrong if: the PR4 independence pair fails on X11
(routing bug — the most likely shape is both selections served from
one storage); or a real WM reports our PRIMARY ownership lost while
`is_owner` still says true (SelectionClear routing bug); or the
Win32/Cocoa degrade's round-trip drops bytes (multibyte handling).

## Regression Clause

A successor may extend PRIMARY to formats beyond UTF-8 text and may
add watching (SelectionClear/CLIPBOARDUPDATE events surfaced to the
app). The independence invariant (PR4) survives unconditionally; the
degrade rungs' string round-trip survives; nothing may couple the
two selections' storage on any rung.

## CAVEATS

The X11 rung's `get_text` shares the clipboard path's bounded
synchronous wait (200ms of XPending rounds; a dead owner must not
hang the caller). Ownership races are resolved by the get-owner
post-check, exactly as ADR-0064; CurrentTime is accepted by every
real WM here. On win32/cocoa, `primary_is_owner() == true` means "the
stored string exists" — the header's honesty note is the contract;
reading it as platform fidelity is the documented misreading.

## Known issues

1. PRIMARY watching (surfacing "someone took the selection" as an
   event) is not modeled — same no-watching rule as ADR-0064; a
   successor surface if an app ever needs reactive UI on loss.
2. The X11 rung serves targets UTF8_STRING, XA_STRING and TEXT; it
   does not downgrade to ISO8859-1 for a strict XA_STRING requester
   (UTF-8 is the practical superset on every modern requestor — the
   ADR-0064 ruling, inherited verbatim).

## HISTORY

- 2026-12-13: proposed (post-67b19fc restoration cycle; the first
  surface from the successor inventory, closing ADR-0064's
  Known issue #1 registration).

## References

- ICCCM §2, "Selections" — the ownership/transfer protocol both
  selections share.
- ADR-0064 (accepted clipboard surface) — the infrastructure this
  ADR mirrors and the registration this ADR closes.
- X11 `PRIMARY` convention documentation (X(7) manual, "Selections")
  — the middle-click convention the surface models.

## Paradigm Check

### P1. The default assignment stays: the window layer owns both selections' transport; this ADR adds a sibling surface in the same layer, it re-assigns nothing.
### P2. Escape into X11 selection atoms is inherent (as ADR-0064); win32/cocoa/headless stay in-repo with stored strings — the honest degrade, not a fake X11.
### P3. One surface, four rungs; the polymorphic test is the PR4 independence pair on every rung (the headless and X11 legs both assert it).
### P4. The invariant: set→get returns the exact bytes AND the two selections never disturb each other — pinned by PR1/PR4 across all rungs.
### P5. Trade-off: boolean-`which` single API (compact) vs a mirrored trio (explicit, independent storage). The trio won; the shared discipline of one function would make independence implicit instead of enforced.
### P6. Falsifiable: PR4 on X11 is the sharpest leg (routing bug shows as cross-talk); the Refutation Criteria name the three shapes.
### P7. Claims exactly the string round-trip and independence; explicitly no claim of platform fidelity on win32/cocoa (the header says so at the API).
