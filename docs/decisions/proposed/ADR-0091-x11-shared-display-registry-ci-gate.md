<!--
freshness: { owner: "z-user", reviewed: "2026-12-20" }
-->

# ADR-0091: The x11 backend's shared Display connection, the process-wide window registry, and the CI make-track×x11 gate that forces the combination to exist

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-20

## When to use this decision

This decision applies to every change to the X11 backend's connection
lifecycle (the shared `Display*`), its event routing (the window
registry, the deferred-event slot), and the CI surface that exercises
the make track against the X11 backend. Any new per-window resource
that must be found from an event (the clipboard pump's owner lookup is
the first) goes through the registry.

## When NOT to use this decision

This does not apply to the headless backend (its windows have no
server-side counterpart), to Win32/Cocoa (each has its own
connection-per-message-loop model the platform prescribes), or to the
question of tearing the registry out into a public API — it stays an
internal mechanism.

## Status

Proposed

## Context

The 2026-12-20 repository audit (its report sits outside the repo)
found that **no CI job had ever built the make track against the X11
backend**: the cmake job auto-degrades to headless when `$DISPLAY` is
unset (CMakeLists.txt's X11-probe logic), the retired linux-make job
ran headless suites only, and the window-render smoke drove four demos
but no test suites. "make × x11" was a double blind spot, and four
defects were hiding in exactly that combination:

1. **D1 — the missing test injection.** `px_test_inject_event` existed
   on headless and win32 only; `make test_preedit` (default x11
   backend) died at link with undefined reference. The commit that
   added it claimed "EVERY backend" — the claim was untestable in CI
   because no job linked a test against x11.
2. **D3 — three latent XI2 bugs** that no Xvfb run could ever catch
   because they sat on the untested path: the event-mask bytes
   selected HierarchyChanged/button events instead of Touch*
   (`mask[0]=0x1C` puts the TouchEnd bit in the wrong byte), the wire
   struct modelled pointer-width fields as `int` (on 64-bit every
   field past `evtype` read 4 bytes early — `detail` at +52 where the
   wire has +16), and the generic-event filter accepted every foreign
   cookie when XI2 was absent (`|| xi_opcode==0`).
3. **D4 — the clipboard's same-process cross-window legs.** Two
   independent root causes: per-window `XOpenDisplay` connections made
   the requestor's wait-loop and the owner's reply physically unable
   to meet (the reply arrives on the owner's connection; the requestor
   polls its own), and — once connections were shared — the
   `SelectionRequest` handler read its fields through the wrong
   **XEvent union arm** (`xev.xselection.*` instead of
   `xev.xselectionrequest.*`), so every reply carried a garbage
   requestor XID and a nonexistent property atom. The raw-Xlib probe
   that isolated the union-arm bug is reproduced in this ADR's
   References; the same misread existed in `poll_event` since
   ADR-0064.

The audit's D2 ("test_window_title has no make rule") was re-checked
during the fix round and **was an audit false positive** — the rule
exists (Makefile, `test_window_title:`) and passes under Xvfb; the
audit's local run had simply lacked `$DISPLAY`. Recording that
correction here so the record does not carry a phantom defect.

The forcing constraint: fixing D4 *correctly* requires the process to
hold **one** Display connection (the shape every real X11 client —
GTK, SDL — uses), and one connection means every window's events fan
out to whoever reads the wire — which in turn requires a registry to
route by window id. That is a structural change to the backend's
lifecycle, exactly the class of decision this directory exists for.

## Decision

The X11 backend adopts the process-shared Display connection with a
refcount, a process-wide window registry for event routing, and a
synchronous clipboard get that pumps clipboard-side events inline; the
CI gains a make-track×x11 manifest gate under Xvfb so the combination
can never again be untested. Concretely:

1. **One Display per process** (`x11_shared_display` + refcount in
   `x11_display_release`; the last `px_window_free` closes it).
2. **A window registry** (doubly-linked list, O(1) removal) so a
   clipboard event arriving on the shared wire finds its owner window
   (`registry_find(Window)`); `SelectionClear`/`SelectionRequest` in
   both the pump and `poll_event` route by the event's own window
   fields, not by whoever is reading.
3. **The union-arm fix**: `SelectionRequest` is read through
   `xev.xselectionrequest.*` (the ICCCM struct Xlib defines for it);
   the old `xselection.*` reads were misaligned garbage on every
   field.
4. **libXi is loaded once and never dlclosed.** With a process-lifetime
   connection, Xlib keeps extension hooks into libXi
   (`XOpenIM`'s filters among them); the probe segfaulted on either
   side of `XCloseDisplay`. GTK's course: input libs live as long as
   the process.
5. **`px_test_inject_event` on x11** — the same script grammar and
   one-slot queue contract headless/win32 implement (D1's fix).
6. **A deferred-event slot** so the clipboard wait's pump can pull
   foreign events off the wire without eating them (poll_event
   replays the slot before the wire).
7. **The CI step** (`.github/workflows/ci.yml`, "X11 make-track
   manifest"): every MANIFEST suite built by make with the X11
   backend and run under Xvfb — the audit's blind-spot closure made
   permanent. `tests/test_touch.c`'s stdin-script leg is gated to
   `PLANEX_BACKEND_HEADLESS` (it tests the headless rung's own event
   source; on x11 it printed zero EV lines — a structural false-FAIL
   the x11 CI gate forced into the open).

## Essence Check (mandatory for abstraction-affecting decisions)

### Q1. Which essence axis does this decision affect?

- [x] None — this is a purely engineering decision

Engineering decision, no essence impact. See Alternatives Considered.

## Paradigm Check (mandatory for ADR-0036 and later)

Not paradigm-level — no default re-assignment. See Alternatives Considered.

## Consequences

### Positive
- The make×x11 combination is CI-gated; the four defect classes above
  can no longer ship silently (D1's "EVERY backend" claim is now a
  build fact, not prose).
- One connection per process halves the socket count for multi-window
  apps and is the shape real X11 toolkits use — future XI2/XKB work
  lands on the standard base.
- The clipboard now answers same-process cross-window requests
  correctly AND serves a same-process owner from inside a synchronous
  `get_text` (the pump) — the behavior the test asserted since
  ADR-0064 but never actually exercised on X11.
- `is_owner` and the fast path now ask the server (one round trip),
  so stale local copies cannot masquerade as ownership.

### Negative
- Every window's events sit on one queue: a window that never polls
  still has its events read (and possibly deferred) by whichever
  window is inside a synchronous call. The deferred slot preserves
  order for ONE event; a burst of foreign events during a paste wait
  is drained to the slot only one deep (the rest stay on the wire —
  correct, but the wait loop's rounds spend their budget on them).
- libXi stays mapped for the process lifetime (~1 page RSS) — the
  price of never segfaulting at teardown.
- The synchronous `get_text` is inherently a busy-wait-bounded design
  on X11 (200ms ceiling); a future async clipboard API may want to
  replace it.

### Neutral
- `dlclose` removal changes the teardown order comment's meaning; the
  old ADR-0069 ordering note is superseded by this ADR's rule 4.

## Refutation Criteria (mandatory for ADR-0024 and later)

This decision is wrong if: (a) the CI make-track×x11 step goes green
while any MANIFEST suite still fails under a local `make` + Xvfb run —
observable as a divergence between the step's log and a developer's
terminal within one push; (b) a same-process multi-window app
(x11 backend) reports events delivered to the wrong window — the place
that shows up is `registry_find` returning NULL and the pump falling
back to the pumper (the fallback logs nothing today, which is itself
refutable: add an assert leg to test_clipboard that fails if the
fallback ever fires); or (c) teardown of a many-window process
deadlocks or crashes at `x11_display_release` — reproducible with a
loop of 100 create/free pairs under Xvfb.

## Regression Clause (mandatory for ADR-0024 and later)

If a successor reopens the shared-connection decision, the union-arm
correction and the server-truth ownership check survive regardless —
they are protocol correctness, not lifecycle choices. Per-window
connections may return only as a documented, registry-aware variant
that keeps cross-window selection transfers working (the successor
must cite the failing leg in test_clipboard it intends to accept).
The CI make-track×x11 step may only be removed together with the make
track itself.

## Alternatives Considered

### Alternative 1: Keep per-window connections; route cross-window pastes through a helper "selection window"
- What: The classic X11 idiom — one hidden window dedicated to
  selection ownership, so the reply always lands on a known
  connection's queue.
- Why rejected: it fixes D4's connection split but still leaves the
  union-arm bug, the registry need (the helper must be findable), and
  it adds a hidden window to every app. The shared connection is the
  smaller, standard-shaped change; the helper window is the right
  design only when a toolkit ALREADY has one.

### Alternative 2: Make `get_text` asynchronous (a request + a notify event) and drop the synchronous pump
- What: The ICCCM-honest API: issue the ConvertSelection, return
  immediately, deliver the text as a `PX_EV_CLIPBOARD` event.
- Why rejected: it changes the public API shape and every caller
  (the test suite included). The synchronous contract is defensible
  with a bounded wait; the async API is a feature decision that
  deserves its own ADR, not a bug-fix rider.

### Alternative 3: Fix the four defects, skip the CI gate (keep the blind spot closed by convention)
- What: Land D1/D3/D4, add a note to the README that make×x11 should
  be run locally.
- Why rejected: the blind spot is exactly why all four shipped. The
  audit's whole point is that untested combinations rot; a convention
  is not a gate.

## CAVEATS

- The registry is an internal mechanism. It is NOT a public
  enumeration API; apps that need window lists keep their own.
- The deferred-event slot is one deep by design. A same-process app
  that fires a burst of input events into another window during a
  paste wait will find the wire (not the slot) holds the excess —
  order is preserved, but the wait loop's round budget pays for them.
- This ADR does NOT claim XI2 touch now works end-to-end on real
  hardware: the mask/wire fixes make the path protocol-correct, but
  no CI finger exists; Xvfb delivers no touch events. The legs that
  CAN run (window create/serve/close with XI2 absent) are the ones
  the gate covers.

## Known issues

- **Issue**: the clipboard pump's foreign-event fallback
  (`registry_find` miss → pumper) is silent.
- **Why accepted**: a miss requires an X window that is in the
  registry's list but freed, or a selection event for a window we
  never owned — both are bugs elsewhere; the fallback keeps the
  pump total.
- **Tracking**: deferred; the refutation criterion (b) names the
  assert leg that would promote this to a hard failure.
- **Mitigation**: none needed by callers today.

## HISTORY

- 2026-12-20: Proposed

## References

- Code: `src/x11.c` (shared display + registry + pump), `tests/test_touch.c` (script-leg gating), `.github/workflows/ci.yml` (X11 make-track manifest step)
- Related ADRs: ADR-0064 (the clipboard surface this fixes), ADR-0069 (XI2 via dlopen — its dlclose ordering note is superseded here), ADR-0081 (the injection API x11 was missing)
- External: ICCCM §2 (selections), Xlib's `XSelectionRequestEvent` union-arm contract

## Addendum (2026-12-20, same day): the gate's own three defects

The X11 make-track step never ran on a real runner (account-level
Actions quota outage since 2026-12-19 09:28Z — every job died
pre-runner, steps:0, log blob 404). A full local mirror of all
three ubuntu jobs (linux-cmake, strict-warnings, a11y probe)
against the step's exact commands surfaced three defects IN the
gate and its landing commit, all fixed in this round:

1. **`tests/test_touch.c` brace loss** — the script-leg's
   `#else` insertion landed INSIDE the `if (fd >= 0) {` block,
   dropping its closing brace. The headless path (the branch
   carrying the block) failed to compile: "expected declaration
   or statement at end of input" — linux-cmake and
   strict-warnings would die at build. Restored the brace; both
   macro paths now compile (`-fsyntax-only` both ways) and the
   suite passes on headless AND x11 tracks.

2. **DISPLAY never reached the suites** — the step used
   `DISPLAY=:99 out=$(make "$t" ...)`. In bash, an env-prefix on
   an assignment+command-substitution scopes the prefix to the
   assignment command, NOT into the substituted command's
   environment: every suite would die "cannot open display"
   (verified with a probe makefile: recipe prints `DISPLAY=[]`
   with the prefix outside the substitution, `:99` with it
   inside). Fixed by moving DISPLAY to the step-level `env:`
   mapping — the recipes inherit it, no prefix needed.

3. **Eight MANIFEST names had no make rule** — `test_core` is
   `make test`, `test_orthogonality` is `make test_ortho`, and
   the six stdout-demo suites (perception_smoke … antipattern_*)
   built through the generic `build/%` rule with no run target.
   The gate loop would stop on "No rule to make target" for 8 of
   29 suites. Added the alias block in the Makefile: every line
   of tests/MANIFEST is now a valid `make <name>` target that
   builds AND runs, exiting on the suite's own rc.

Verified locally, all through the make track, x11 backend, under
Xvfb: 29/29 manifest suites green; headless track re-verified
(test/test_ortho/perception_smoke); check-build-sync still holds;
strict-warnings battery (root -Werror build + 8 root suites +
baseline/derivation/client + 4-file -Wconversion battery) green;
a11y bridge syntax-checked (no local atk headers — the probe's
own "condition unmet" leg covers that environment).
