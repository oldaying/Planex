<!--
freshness: { owner: "oldaying", reviewed: "2026-12-28" }
-->

# ADR-0102: The window leg, leg 1 — X11 as the pixel channel's first platform consumer

## Status

Proposed (2026-12-28)

## Context

The limitations ledger's A1 row is the tree's largest registered capability gap: "Planex can open a window" is FALSE for main and TRUE for the archive tag `legacy-band-kernel-2026-12-28`. ADR-0098 removed the platform backends with the legacy line; ADR-0099 brought pixels back as a software raster; but a raster no one can put on a screen is a file format, not a window.

The registered route (ADR-0097): "the window-backend leg (Acta presentations on the existing plane-3 backends) — future work inside the L5 contract." The archived backends (x11/win32/cocoa at the tag) are platform layers that OWNED their render walk — the second-truth defect ADR-0099 was built to avoid. Porting them verbatim would import that defect. The Acta-legitimate shape is different and much smaller: **the platform layer is a CONSUMER of the pixel channel, not a renderer of its own.** The raster already produces the pixels (declared visuals, one walk, deterministic); the window's job is to put those pixels on a screen and compile platform events into typed acts. That is a blit and a switch statement — not a backend.

This ADR lands leg 1 of that shape on X11 (the archive tag's first backend, the platform the repo's CI already knows how to drive with Xvfb, and the one this leg's verification runs on). The kernel stays dependency-free (ADR-0097's contract, unchanged: `src/acta` links nothing, not even `-lm`); the whole platform surface is one example file.

The lineage has two threads, both load-bearing. The first is Sutherland's Sketchpad (AFIPS Spring Joint Computer Conference, 1963): the display is a PROJECTION of a declared structure — the picture was the object graph's view, never a second copy of it. The consumer law is that discipline at the window boundary: the window blits the raster, the raster projects the frame, the frame is attested history — no copy anywhere in the chain. The second is X's own design (Scheifler & Gettys, "The X Window System", ACM TOGS 5(2), 1986): the server owns the pixels and the client speaks events — a separation this leg honors by making the client (the window file) stateless about its own pixels: everything it shows, it just rendered from the ledger; everything it hears, it compiles to acts.

## Decision

1. **`examples/acta_window.c` lands** — the window tour: a real X11 window (XOpenWindow/XPutImage/XFlush) presenting the raster, an event loop whose ButtonPress compiles into the app's click path (`acta_hit` → `acta_command` → the justified increment — a click is a command to a typed object, never a coordinate), Expose/step-driven re-render through the fold, and 'q' to quit. The scripted tour (three frames, two clicks through the app's own handler) is byte-deterministic: its stdout — ending in the full visible ledger — is golden-pinned.
2. **The consumer law**: the window file calls only the public face (`acta.h`) plus Xlib. No kernel file knows X11 exists; no kernel API changed; the battery is untouched (still 75 laws — this leg's verification is the golden + the CI smoke, the tour pattern).
3. **The event-compile shape**: every X event becomes acts through the same functions a headless test would call — `acta_hit`/`acta_command`/`acta_dispatch`. There is no window-side state: the fold is the state, the frame is rebuilt per blit, and the raster is re-rendered from the committed frame. A user's click and the tour's scripted click call the SAME handler function — that convergence is the leg's claim that the platform layer adds no second semantics.
4. **Build integration, both tracks, conditionally**: Makefile `EXAMPLES_WINDOWED = acta_window` with a `pkg-config x11` probe (`HAVE_X11`; a notice, not an error, where absent); CMakeLists `WINDOWED_DEMOS` with `find_package(X11)` (built when found, skipped with a status message when not — Windows/MSVC keeps building green). `check_build_sync` pairs the lists across tracks exactly as it did for the pre-removal windowed demos (the gate's `EXAMPLES_WINDOWED`/`WINDOWED_DEMOS` contract, returned to service).
5. **The CI smoke** (ci.yml, linux-cmake job): `libx11-dev` + `xvfb` installed; the tour runs under a raw `Xvfb :99` (no xauth dependency), its stdout diffed against the committed golden, and a second run `cmp`'d against the first (the determinism probe's windowed sibling). The strict-warnings job installs `libx11-dev` so the tour compiles under `-Werror` too.
6. **Version v0.13.2** (a capability demonstration at the example layer; no API change — the raster leg's channel is what the window consumes).

## Essence Check

### Q1. Which essence axis does this decision affect?

The physical axis — the one axis still open after ADR-0099 (software pixels) — now reaches a real screen on one platform. No other axis moves: state is still the fold, the acts are still typed, the serialization is still one.

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions:** "cannot open a window" retires on X11; the platform layer is one file a reader can hold in their head (blit + event switch + the app's own handlers); the second-backend question is answered by shape, not by promise — win32/cocoa will be the same consumer pattern.

**Increases:** the example is the tree's first non-portable file (X11-only, conditionally built); a reader on Windows sees a skip message where Linux sees a demo.

**Net assessment:** compresses — the platform question shrinks from "a backend architecture" (the archived tree's 500-line x11.c owning a render walk) to "a consumer" (one file, no render walk of its own).

### Q3. Is there a gap between the claim and the implementation?

Claim: an X11 window presents the raster and compiles events into typed acts, deterministically, CI-verified. Implementation: `examples/acta_window.c` (~230 lines, Xlib only); verified locally under Xvfb (two runs byte-identical; the cmake-built binary produces the same golden bytes); the CI smoke diffs the golden and `cmp`s a second run. Residual: one platform (X11); win32/cocoa remain the registered legs; the visual conversion is per-pixel (no SHM, no GPU — the honest v1).

### Q4. What is the cost, and who can verify it?

- **Cost:** one non-portable example file; the CI job gains an apt package and a smoke step; `EXAMPLES_WINDOWED` returns to the build-sync contract (two more places to keep honest).
- **Who can verify:** anyone with X11: `make window-examples && ./build/acta_window` (or under `xvfb-run`); the CI smoke runs it on every push to main.

### Q5. What are the counterexamples?

- A win32 user: the window leg is still closed for them — the counterexample stands, registered as the next leg (the consumer shape makes it small: blit + message switch + the same handlers).
- A high-framerate app: XPutImage of a full frame per blit is the slowest possible presentation path; SHM/GPU are performance legs, correctly out of scope for a correctness-first consumer.
- A window-manager-integrated app (resize, close buttons, EWMH): the tour maps nothing — the archived EWMH work (ADR-0066) is future material for the same consumer pattern.

**Scope statement:** this decision covers the X11 consumer, its build integration, and its CI smoke. It does not cover win32/cocoa consumers, SHM/GPU presentation, window-manager integration, or any kernel API change.

## Verification

- [x] Local, under Xvfb: two consecutive runs byte-identical (`cmp`); the make-built and cmake-built binaries produce the same golden bytes.
- [x] `make window-examples` builds the tour with the strict flag family (`-Wall -Wextra -Wpedantic -Werror` locally clean, X11 headers included).
- [x] `make check-build-sync` → 3 examples on disk, 3 in the Makefile (2 stdout + 1 windowed), 3 in CMakeLists (2 STDOUT + 1 WINDOWED), all run-* targets resolve.
- [x] The scripted clicks and a user's clicks share one handler (the app_click function) — the convergence the consumer law claims is structural, in the file.
- [x] The battery untouched at 75/75; both stdout goldens PASS; all doc gates green after the docs pass below.

## Consequences

### Positive

Main can put pixels on a real screen (X11); the platform-layer question is answered by a shape that scales to the next platforms without an architecture per platform; the window golden extends the determinism discipline one platform up; the build-sync gate's windowed-demo contract is exercised again (it was built for exactly this).

### Negative

The tree's first non-portable file (conditional builds are two more moving parts than portable ones); the CI smoke needs Xvfb (one more service in the loop, one more flake surface — mitigated by the raw-Xvfb form, no xauth, no display-manager dependency).

### Neutral but real

The tour's determinism depends on the scripted session, not on X (a real user's clicks are their own history — the golden pins the script, the window pins nothing about the server); the per-pixel visual conversion is O(pixels) per blit, measured and accepted for v1.

## Known issues

- **Issue**: X11 only; win32/cocoa absent. **Why accepted**: leg 1 proves the consumer shape on the platform CI can drive; porting the pattern is per-platform work that owes its own verification (a win32 consumer unverifiable in this repo's sandbox is unfalsifiable here — the same discipline that shaped ADR-0090's dual driver). **Tracking**: the window leg's next legs. **Mitigation**: the raster + BMP path works everywhere the battery runs.
- **Issue**: no SHM/GPU; full-frame XPutImage per blit. **Why accepted**: correctness-first; the LOD ladder (L8) exists for cost decisions and is not yet wired to the blit. **Tracking**: the performance leg. **Mitigation**: the repair readout (L4) tells the app what changed; blit cadence is the app's.
- **Issue**: the visual-mask conversion assumes the common direct-color layouts (mask-shift heuristics for 8-bit channels). **Why accepted**: every real server the CI and desktops run provides these; exotic visuals fail loudly (wrong colors), not dangerously. **Tracking**: none for v1. **Mitigation**: the conversion is one function, replaceable when a real visual disagrees.

## Alternatives Considered

### Port the archived x11 backend (src/present/x11.c at the tag)

What: resurrect the legacy backend, adapt its API to Acta. Why rejected: it owns a render walk (the second-truth defect), it links the kernel to a platform (breaking ADR-0097's dependency-free contract), and it carries window-management surface (EWMH, struts, registries) this leg does not need. The archived file remains the reference for THOSE features when their legs come; the consumer pattern is the Acta-legitimate core of it.

### A window abstraction layer in the kernel (acta_window_* API)

What: kernel-level window handles with per-platform backends compiled conditionally. Why rejected: it moves the platform matrix INTO the kernel (every platform check becomes a kernel concern, the MSVC job grows conditional surface, and the dependency-free claim dies); and no law needs it — L5's channel already defines what a window consumes. The window is an app concern; the kernel gives it pixels and typed acts.

### Wait for all three platforms, land one big leg

What: write win32/cocoa consumers first, land the window leg complete. Why rejected: the shape needs one proven instance, not three unverifiable ones; each platform owes its own verification environment, and the repo's CI drives X11 today. Sequencing by verifiability is the same discipline that ordered ADR-0090's legs.

### headless-only forever (the raster is enough)

What: never open windows; the BMP file is the human channel. Why rejected: the ledger's own A1 row names the gap honestly; a UI kernel whose pixels cannot reach a screen is arguing with its thesis. The consumer shape closes the gap at the smallest honest cost.

## Refutation Criteria

This decision is wrong if: (a) the consumer pattern cannot express a real interactive app (evidence: a pattern-required second render walk, hidden window state, or a platform event that cannot be a typed act — then the window leg needs a kernel-side abstraction after all, and this ADR is its failed first draft); (b) the golden flakes in CI (evidence: Xvfb nondeterminism crossing the golden — then the smoke owes a stricter normalization or a different drive); or (c) the conditional builds drift (evidence: build-sync green while one track cannot build the tour — then the gate's windowed contract needs its own selftest).

## Regression Clause

If a successor reopens this decision, the consumer law survives for every platform layer they still govern: the platform file calls only the public face; it owns no render walk (it blits the raster); it holds no app state (the fold is the state); and its events compile to typed acts through the same functions a headless test calls. A successor may add platforms, presentation paths, and window-manager surface — each with its own verification; it may not give the platform layer a second truth.

## Paradigm Check

### P1. What problem does the system solve?

Coupling a slow intentional system to a fast computational one through a shared record. The window is the coupling's far end made physical: the record's pixels on glass, the human's clicks as acts in the record.

### P2. What are the system's boundaries?

The kernel ends at the raster and the typed acts; the window file ends at Xlib; between them is the public face — the narrowest boundary the repo has ever drawn around a platform.

### P3. What are the system's primary abstractions?

The eight laws, unchanged. The window file is not an abstraction — it is a consumer, and its smallness is the proof.

### P4. What is persistent, what is transient?

The ledger persists; the frame and raster are transient per blit; the X server's state is the platform's own (resize hints, stacking) — deliberately outside the record until a law needs it.

### P5. Who may change what? (the permission model)

Unchanged: everything mutates through `acta_commit`. The window file's only mutations are acts — its clicks arrive as commands, its state as folds. The X side mutates only glass.

### P6. How does the system perceive itself?

By folding its ledger, as ever; the window perceives the ledger through the raster (the same bytes every channel drains, now on a screen).

### P7. Through what channel does a human perceive change?

One typed presentation tree — serialized for machines, rastered for files, and now blitted to glass. The channel list ends where the laws said it would: everything the human sees is the one tree.

## CAVEATS

- "Planex can open a window" is now TRUE on X11 and still FALSE on win32/cocoa — the A1 row narrows, it does not close. Any doc claiming platform-window parity overreads this leg.
- The golden pins the SCRIPTED session (three frames, two clicks). It is not a claim about X servers, display sizes, or real users — those vary by design, and the ledger records whatever actually happened.
- The conditional builds mean `make` and `cmake` output differs by platform (a skip message vs a build line). That is the honest shape of a one-platform leg; the build-sync gate keeps the LISTS identical, not the build output.

## HISTORY

- 2026-12-28: Proposed and landed in one batch (the window leg, leg 1: X11; v0.13.2). The first draft's accumulator bug (a fold carried across frames — state += fold, the exact defect the architecture exists to prevent) was found by the tour's own stdout before any verification box was checked; the fix and the lesson are in the file's comment.

## References

- Code: [examples/acta_window.c](https://github.com/oldaying/Planex/blob/76db42f/examples/acta_window.c) + [examples/acta_window.expected](https://github.com/oldaying/Planex/blob/76db42f/examples/acta_window.expected); [Makefile](../../../Makefile) (`EXAMPLES_WINDOWED`, `HAVE_X11`); [CMakeLists.txt](../../../CMakeLists.txt) (`WINDOWED_DEMOS`, `find_package(X11)`); [.github/workflows/ci.yml](../../../.github/workflows/ci.yml) (the window smoke)
- The channel it consumes: ADR-0099 (the raster — the declared-visuals law this window blits)
- The gap it narrows: the limitations ledger's A1 row; ADR-0098's Known Issues (the removal that opened it)
- The archived material for the NEXT legs: `src/present/x11.c` / `win32.c` / `cocoa.c` at tag `legacy-band-kernel-2026-12-28` (EWMH, struts, per-platform presentation — the surface this consumer pattern will absorb when their legs come)
