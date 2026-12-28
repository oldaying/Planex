<!--
freshness: { owner: "oldaying", reviewed: "2026-12-28" }
-->

# ADR-0112: The win32 window leg — the consumer pattern, proven twice

## Status

Proposed (2026-12-28)

## Context

ADR-0102 landed the window leg's first platform (X11) and registered the rest honestly: "win32/cocoa remain the registered legs; the consumer shape makes it small: blit + message switch + the same handlers." The limitations ledger's A1 row carried the counterexample: "'Planex can open a window' is TRUE on X11 and still FALSE on win32."

The archived tree's `win32.c` (880 lines at the tag) is the material the leg was told to absorb — but NOT verbatim: the archived backend OWNED its render walk (the second-truth defect ADR-0099 was built to avoid; ADR-0102's Context says the same about the archived x11.c). The Acta-legitimate shape is the consumer pattern, and this leg's job is to prove it PORTS: the same fold, the same frame, the same typed clicks, the same ladder wiring — with only the platform surface (blit + event switch) translated.

The verification question ADR-0102 faced ("a win32 consumer unverifiable in this repo's sandbox is unfalsifiable here") has a different answer today: the repo's CI already has a windows runner (the battery's MSVC job), and that runner HAS a desktop — the tour can run, print its ledger, and diff a golden there. The sandbox's role shrinks to a pre-flight: a minimal API stub (`scripts/win32_stub/win32_stub.h`) lets the example compile OFF Windows (strict flags), so typos and arity errors die locally; the CI round-trip proves the rest.

The lineage is the same as the X11 leg's: the consumer pattern (Scheifler & Gettys' X taught the discipline; the Win32 GDI model — a message pump, a client rect, a DIB blit — is the other classic instance of "the platform presents, the app decides").

## Decision

1. **`examples/acta_window_win32.c`** — the pixel channel's second platform consumer, mirroring the X11 tour's app logic EXACTLY: the same `fold_state`, the same `render_frame` (the same node texts — the ledger bytes match), the same `app_click` (WM_LBUTTONDOWN compiles to the same `acta_hit -> acta_command` path), the same ladder wiring (ADR-0110's declared costs against the 16.6 ms budget). The platform surface is one blit (`SetDIBitsToDevice` through a 32bpp top-down DIB — the raster's `0x00RRGGBB` converted to the DIB's BGRA byte order per pixel, honestly) and one message pump (`PeekMessage` — the XPending analogue).

2. **The golden discipline, one platform over**: the tour's stdout — banner, ladder lines, window steps, the canonical dump — diffs a committed golden on the CI windows runner, and a second run proves determinism (the same contract as the X11 tour's Xvfb smoke). Because the app logic mirrors exactly, the two goldens differ ONLY in the banner line: the same session, the same ledger bytes, two platforms presenting it — the platform-independence proof the consumer pattern promised.

3. **The build wiring grows a platform-gated list pair** (the sync gate's contract): `EXAMPLES_WIN32` (Makefile; built only under native Windows make, inert elsewhere) and `WIN32_DEMOS` (CMake, behind `if(WIN32)`, linked gdi32/user32). `check_build_sync` learns both — an example built by only one track is exactly the drift the gate exists to catch, and the platform-gated lists count like any other.

4. **The local pre-flight** (`scripts/compile_win32_stub.sh` + the API stub): a `-fsyntax-only` pass with strict flags against a minimal `windows.h` — every API a declaration, no bodies. NOT a verifier (the stub proves nothing about behavior); a filter (typos, wrong arities, type mismatches die in seconds, not in a CI round-trip). The ADR is honest about which is which: CI is the proof, the stub is the pre-flight.

5. **Version v0.18.2** (a patch — an example, build wiring, and a CI step; no kernel API; ADR-0102's X11 landing was the same shape at v0.13.2). The battery (144 laws) and the mutation baseline (15) are unchanged — the window is a consumer, not kernel surface.

## Essence Check

### Q1. Which essence axis does this decision affect?

The presentation axis's platform reach: "Planex can open a window" becomes TRUE on a second platform — but the deeper claim is the PATTERN's, not the platform's: the consumer shape (blit + event switch + the app's own handlers) survived a port with zero kernel changes and an identical session. The platform matrix is the A1 row's question; the pattern's portability is the answer's structure.

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: the A1 counterexample ("still FALSE on win32") retires for the platform that owns the desktop majority; the two goldens' banner-only diff is the "same session, two platforms" claim made byte-checkable; a win32 app author reads ONE example file and holds the whole platform surface in their head (the compression ADR-0102 promised, now twice-true).

### Q3. Is there a gap between the claim and the implementation?

The claim "the consumer pattern ports" is pinned by the golden itself: identical ledger bytes across platforms (diff the two `.expected` files — the banner line is the only difference). The claim "the tour is deterministic" is pinned by CI's two-run hash compare. The claim "it builds on win32" is pinned by the MSVC /WX build in the same job. What is NOT claimed: SHM/GPU presentation, DPI awareness, IME (the archived win32.c's IMM32 work is the future leg's material, named in the tag).

### Q4. What is the cost, and who can verify it?

One example file (~330 lines, mostly mirrored from the X11 tour), a stub header, a 3-line build-list pair, a CI step. Anyone verifies: `scripts/compile_win32_stub.sh` locally (the pre-flight), the CI windows job (the proof — build, golden, determinism).

### Q5. What are the counterexamples?

A win32 user who wants DPI-scaled presentation: refused at v1 — the window is created at logical size and the DIB blits 1:1 (the honest degrade; the archived win32.c's Stage-15 DPI scale is the registered material). A caller who wants the kernel to know the platform: refused — the kernel stays dependency-free (ADR-0097's contract); the consumer is where platform knowledge lives, exactly once.

## Verification

- `scripts/compile_win32_stub.sh` — the pre-flight: strict-flag syntax/arity check against the stub, clean.
- CI windows runner: the MSVC /WX build (in the job's build step), the golden diff, the two-run determinism hash — all in the new smoke step.
- `make check-build-sync` — 4 examples on disk, 4 in the Makefile (with EXAMPLES_WIN32), 4 in CMakeLists (with WIN32_DEMOS).
- The goldens' banner-only diff: `diff examples/acta_window.expected examples/acta_window_win32.expected` — one line.
- All local gates green; the battery, the tours, the fuzz, the mutation baseline unchanged.

## Consequences

### Positive

- The A1 row narrows to cocoa alone.
- The consumer pattern's portability is proven, not argued — the platform matrix's remaining entries are now port work, not design questions.
- The sync gate learns platform-gated lists (future legs — cocoa, headless — have their slot).

### Negative

- One more CI round-trip dependency for win32 changes (the sandbox cannot run the tour; every behavioral change to the example pays a CI cycle).
- The stub must track the example's API usage (a stub/example drift is caught by the stub compile failing, not silently).

### Neutral but real

- The win32 golden is DERIVED (the X11 golden plus the banner swap) — a deliberate coupling: if the tour's app logic changes, both goldens regenerate together, and the banner-only diff re-proves the mirroring.

## Known issues

- **Issue**: no DPI awareness, no SHM/GPU path, no IME — the blit is per-pixel GDI, the honest v1. **Why accepted**: the X11 leg shipped the same honesty (per-pixel XPutImage, no SHM); the archived win32.c carries the registered material for all three. **Tracking**: the A1 row's residual names cocoa; the presentation-depth questions (SHM/DPI/IME) belong to the platform legs' own future ADRs.
- **Issue**: the golden was derived, not captured (no local Windows). **Why accepted**: the derivation IS the mirroring proof (the banner-only diff); CI's golden diff catches any wrong assumption on the first run. **Tracking**: if CI's first run shows drift, the captured output becomes the golden and the ADR's HISTORY records what differed.

## Alternatives Considered

### Port the archived win32.c verbatim (the 880-line backend)

What: resurrect the tag's file. Why rejected: it owns its render walk — the second-truth defect the whole Acta line exists to avoid; its features (IME, struts, PRIMARY degrade) are future legs' material, not this leg's scope. The consumer pattern is ~330 lines because the kernel does the rendering.

### Wait for cocoa; land both platforms in one ADR

What: one ADR, both remaining platforms. Why rejected: each platform owes its own verification environment (ADR-0102's discipline); win32's verifier (the existing windows runner) is available now, cocoa's (a new macos job) is its own wiring. Sequencing by verifiability, again.

### A cross-platform shim layer (one example, #ifdefs)

What: fold both platforms into acta_window.c with ifdef pairs. Why rejected: the consumer pattern's readability IS the claim (one file a reader holds in their head); an ifdef forest halves it. Two files that mirror each other are diffable — the banner-only golden diff is the proof the mirroring held.

## Refutation Criteria

This decision is wrong if: (1) CI's win32 golden run drifts (the mirrored logic diverged, or the derived golden was wrong — capture and record); (2) the two tours' ledger bytes ever differ (the banner-only diff breaks — the pattern did not port); (3) the sync gate passes with an example in only one build list (the gate's new lists are decorative); (4) the MSVC /WX build fails (the pre-flight's strictness was a lie).

## Regression Clause

If this leg is reverted, the win32 example, its golden, the platform list pair, and the CI step go together; the sync gate's win32 arms retire with them; the A1 row re-widens to "X11 only". The stub and the compile script may stay (they are inert without the example) or go with the leg.

## Paradigm Check

### P1. What problem does the system solve?

The coupling through confirmed history — which now presents on a second platform's desktop, through the same session, the same acts, the same golden discipline.

### P2. What are the system's boundaries?

The kernel's boundary is unchanged (dependency-free, platform-blind); the consumer's boundary grew a verified instance. Platform depth (DPI, SHM, IME) is outside, registered against the archive.

### P3. What are the system's primary abstractions?

The same as ADR-0102's: the CONSUMER — blit + event switch + the app's handlers — now with a second proof that it is a pattern and not an X11 accident.

### P4. What is persistent, what is transient?

The session is persistent (the ledger); the DIB buffer is transient per frame; the golden is persistent-by-contract (the same bytes, every run, both platforms).

### P5. Who may change what? (the permission model)

The example owns its platform calls; the kernel owns nothing new; the goldens change only when the tour's app logic changes (both together — the mirroring discipline).

### P6. How does the system perceive itself?

The same session, presenting through GDI instead of Xlib — the platform is a presenter, not a truth source, and the second platform makes the claim structural.

### P7. Through what channel does a human perceive change?

A window on a Windows desktop: the same counter, the same buttons, the same clicks compiling to the same typed commands — one banner line different in the transcript.

## CAVEATS

- The sandbox cannot run the tour; win32 behavioral changes pay a CI cycle (the stub pre-flight catches only compile-class errors).
- The golden is derived from the X11 tour's; if CI's first run disagrees, the captured output wins and the HISTORY records why.
- No DPI/SHM/IME at v1 — the honest per-pixel GDI path, same as the X11 leg's per-pixel XPutImage.

## HISTORY

- 2026-12-28: the stub's first draft lost its `#define CALLBACK`/`#define WINAPI` lines in a rewrite — the example's `LRESULT CALLBACK wndproc` failed to parse, caught by the stub compile itself (the pre-flight proving its worth on its author, the campaign's tradition). The lesson is the stub's own header comment: the pre-flight is a filter, and a filter must fail loudly.

## References

- ADR-0102 (the X11 window leg — the consumer pattern this leg ports; the discipline this leg follows)
- ADR-0099 (the pixel channel — the raster both tours present)
- ADR-0110 (the ladder's wiring — mirrored in this tour's loop)
- The archive tag's src/present/win32.c (the registered material for DPI/SHM/IME)
- The limitations ledger's A1 row (the gap this leg narrows)
