<!--
freshness: { owner: "oldaying", reviewed: "2026-12-28" }
-->

# ADR-0113: The cocoa window leg — the pattern holds, the window closes

## Status

Proposed (2026-12-28)

## Context

ADR-0112 narrowed the limitations ledger's A1 row to cocoa alone. The window leg's registered route is now one platform from done, and the two landed legs changed the risk picture: the consumer pattern is proven portable (X11, win32), the golden discipline survives a platform hop (the banner-only diff), and the CI matrix already has the two jobs a macos leg needs to lean on — this ADR adds the third.

The archived tree's `cocoa.c` is the material, with the same caveat as every archived backend: it owns its render walk. The Acta-legitimate shape stays the consumer: one blit, one event pump, the app's own handlers. What cocoa adds over the previous two legs is a LANGUAGE boundary: NSWindow needs Objective-C, so the consumer is a `.m` file — the C parts (the fold, the frame, the clicks — 90% of the file) mirror the other tours byte-for-byte (the mirroring is diff-checked, see Verification), and the ObjC parts are a thin wrapper (one NSView subclass, one window, one pump). The kernel stays pure C17; the build sync gate learns that examples may be `.m` (the contract is about build-system agreement, not language).

The verification environment is new: a `macos` job in CI (this ADR adds it), which also runs the battery — the kernel's first clang/macOS compile, the third compiler in the matrix (gcc/linux, MSVC/windows, clang/macos). The sandbox has no ObjC compiler, so this leg's local verification is the mirroring diff plus the shared-C compile (the C helpers build with the win32 example); CI is the proof — stated plainly, the same honesty ADR-0112 gave its stub.

The lineage is unchanged: the consumer pattern (Scheifler & Gettys' X discipline), with Cocoa's document-loop the third classic instance ("the platform presents, the app decides").

## Decision

1. **`examples/acta_window_cocoa.m`** — the pixel channel's third platform consumer, the window leg's last. The C helpers (`fold_state`, `render_frame`, `app_click`) are byte-identical to the win32 tour's (comments aside — the mirroring diff is the check); the ObjC wrapper is ~100 lines: an `ActaView` that blits the raster (the pixel buffer wrapped in a `CGBitmapContext`, drawn as a `CGImage`, flipped into Cocoa's bottom-left coordinates) and forwards `mouseDown` (the coordinate flip happens exactly there, once), an `NSWindow`, and a `nextEventMatchingMask:` pump with a distant-past date (the XPending/PeekMessage analogue).

2. **The golden, derived like the win32 leg's**: the X11 golden plus the banner swap. CI's macos runner runs the scripted session, diffs the golden, and hash-compares a second run. The three tours' goldens differ pairwise only in the banner — the platform-independence proof, now three-way.

3. **The build wiring grows the third platform-gated list pair**: `EXAMPLES_COCOA` (Makefile, Darwin-only rule with `-x objective-c -framework Cocoa`) / `COCOA_DEMOS` (CMake, behind `if(APPLE)` with `enable_language(OBJC)`). `check_build_sync` learns `examples/*.m` (the on-disk glob) and both lists.

4. **The CI matrix gains its third compiler**: a `macos` job that builds with `clang -Werror`, runs the battery (the manifest — three compilers, three OSes, one battery), diffs the two stdout tours' goldens, and smokes the cocoa window tour (golden + determinism). The instruments arm stays on linux/windows (the research tree's own CI surface; this job's scope is the kernel + the window — stated in the job's comment).

5. **Version v0.18.3** (a patch — an example, build wiring, a CI job; no kernel API; the same shape as v0.13.2/v0.18.2). The battery (144 laws) and the mutation baseline (15) are unchanged.

## Essence Check

### Q1. Which essence axis does this decision affect?

The presentation axis's platform reach, completed: "Planex can open a window" becomes TRUE on all three desktop platforms the repo's CI can drive — but the deeper claim is still the pattern's: the consumer shape survived a LANGUAGE boundary with the C helpers unchanged and the golden discipline intact. The platform matrix closes; the pattern is structural.

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: the A1 row's capability question resolves (three platforms, one pattern, three banner-only goldens); a macOS app author reads one `.m` file and holds the whole platform surface (the ObjC wrapper is ~100 lines because the kernel does the rendering); the CI matrix now answers "does the kernel compile everywhere C17 runs?" with three compilers' worth of evidence.

### Q3. Is there a gap between the claim and the implementation?

The claim "the pattern holds" is pinned by the mirroring diff (the C helpers byte-identical to the win32 tour's) and the golden diff (three banners, one session). The claim "it builds on macOS" is pinned by the macos job's `clang -Werror` build. What is NOT claimed: Retina/DPI presentation (the window is logical-size, the blit 1:1 — the archived cocoa.c's scale work is the registered material), IME, and the deeper AppKit integration (menus, activation polish).

### Q4. What is the cost, and who can verify it?

One `.m` example, a build-list pair, a CI job (macos runners are slower than linux — the job's scope is deliberately the kernel + the window, not the instruments). Anyone verifies: the mirroring diff locally, the CI job for the rest.

### Q5. What are the counterexamples?

A macOS user who wants Retina-sharp presentation: refused at v1 — the honest 1:1 blit (the archived material names the scale path). A caller who wants the kernel in ObjC: refused — the kernel is C17 everywhere; the language boundary belongs to the consumer, exactly once. A maintainer who wants the instruments on macOS too: refused by scope — the research arm's CI surface is its own; widening this job dilutes the window leg's signal.

## Verification

- The mirroring diff: the C helpers (`app_state`/`fold_state`/`render_frame`/`app_click`) are byte-identical to the win32 tour's, comments aside — checked locally (the diff script's output is the artifact).
- `scripts/compile_win32_stub.sh` — the shared C helpers compile strict-clean (the win32 pre-flight covers the mirrored code).
- CI macos job: `clang -Werror` build; the battery (manifest) green; both stdout tours' goldens diff clean; the cocoa tour's golden + two-run determinism hash.
- `make check-build-sync` — 5 examples on disk (the `.m` counts), 5 in the Makefile, 5 in CMakeLists.
- All local gates green; the kernel, battery, baseline unchanged.

## Consequences

### Positive

- The A1 capability row resolves: X11, win32, cocoa — the window opens everywhere the CI matrix reaches.
- The consumer pattern's portability is proven across two languages and three platforms; the remaining platform questions (mobile, wayland-only, headless kiosk) are port work with a template.
- The CI matrix gains its third compiler — the pure-C17 claim now has three vendors' evidence.

### Negative

- One more CI round-trip dependency (the sandbox cannot compile ObjC; cocoa changes pay a macos cycle).
- The macos job adds CI wall time (macos runners are the slowest of the three).

### Neutral but real

- The cocoa golden is derived, like the win32 one; if the first CI run disagrees, the captured output wins and HISTORY records the difference.

## Known issues

- **Issue**: no Retina/DPI scale, no IME, no menus — the honest 1:1 blit. **Why accepted**: the same honesty the other two legs shipped (per-pixel XPutImage, per-pixel SetDIBitsToDevice); the archived cocoa.c is the registered material. **Tracking**: the platform legs' future ADRs (the A1 row's residual names the presentation-depth questions).
- **Issue**: the ObjC wrapper is unverifiable in the sandbox. **Why accepted**: the mirroring diff + the shared-C compile cover everything the other tours cover locally; the CI job is the verifier, stated in the ADR and the job's own comments.

## Alternatives Considered

### A C-only CoreGraphics window (no NSWindow)

What: CGWindow via pure C APIs. Why rejected: creating a real, event-receiving macOS window without NSApplication/NSWindow is not a supported path; the language boundary is the platform's own shape, and hiding it behind C-only hacks would be less honest than ~100 lines of thin ObjC.

### One cross-platform example with three ifdef arms

What: fold all three consumers into one file. Why rejected (again, ADR-0112's answer): the consumer pattern's readability is the claim; three files that mirror are diffable (the banner-only goldens prove it), an ifdef forest is not.

### Skip the battery on the macos job (the window alone)

What: build only the cocoa tour on macOS. Why rejected: the battery on a third compiler is nearly free (0.1 s) and is the strongest portability evidence the kernel has gained since the battery existed — three vendors, one verdict.

## Refutation Criteria

This decision is wrong if: (1) the macos battery run fails (the kernel is not as portable as its C17 claim — a compiler finding, valuable); (2) the cocoa golden drifts on the first run (the mirroring assumption broke — capture, record, and re-derive); (3) the three goldens ever differ beyond the banner (the session is not platform-independent — the pattern's refutation); (4) the sync gate passes with a `.m` example outside both lists (the gate's language extension is decorative).

## Regression Clause

If this leg is reverted, the cocoa example, its golden, the list pair, the sync gate's `.m` arms, and the macos CI job go together; the A1 row re-widens to two platforms. The macos job may survive independently if the third-compiler battery is valued on its own (it is — but the job's reason is this leg; it goes with it).

## Paradigm Check

### P1. What problem does the system solve?

The coupling through confirmed history — presented now on every desktop platform the repo can verify, through one pattern, three banner-only goldens apart.

### P2. What are the system's boundaries?

The kernel's boundary is unchanged and language-pure (C17); the consumer owns the platform language. Platform depth (Retina, IME, AppKit polish) is outside, registered against the archive.

### P3. What are the system's primary abstractions?

The CONSUMER, third proof: blit + event pump + the app's handlers, now across a language boundary — the pattern is structural, not an X11 idiom or a C idiom.

### P4. What is persistent, what is transient?

The session is persistent (the ledger — identical bytes on all three platforms); the pixel buffer and the CGImage are transient per frame; the golden is persistent-by-contract.

### P5. Who may change what? (the permission model)

The example owns its platform calls (in ObjC, where the platform speaks it); the kernel owns nothing new; the goldens change together (the mirroring discipline, now three-way).

### P6. How does the system perceive itself?

The same session, presented through AppKit — the platform is a presenter, not a truth source, and the third platform makes the claim as structural as the C that carries it.

### P7. Through what channel does a human perceive change?

A window on a Mac: the same counter, the same buttons, the same clicks compiling to the same typed commands — one banner line different in the transcript.

## CAVEATS

- The sandbox cannot compile ObjC: cocoa behavioral changes pay a macos CI cycle (the mirroring diff + the shared-C pre-flight are the local covers).
- The golden is derived; CI's first run arbitrates.
- No Retina/DPI/IME at v1 — the honest 1:1 blit, same as the other legs' honesty.

## HISTORY

- 2026-12-28: the mirroring check (a difflib pass over the C helpers vs the win32 tour) initially reported differences — all four were COMMENTS (the click-path doc naming the platform's handler, the mirroring note gaining "and win32"). The check's value was exactly this precision: it distinguishes code drift (the refutation) from comment drift (the documentation doing its job). The committed form asserts code-identical, comments-aside — stated in the ADR's Verification.

## References

- ADR-0102 (the X11 window leg — the pattern's first proof and the discipline all three follow)
- ADR-0112 (the win32 window leg — the port proof and the golden-derivation discipline this leg reuses)
- ADR-0099 (the pixel channel), ADR-0110 (the ladder's wiring, mirrored in the loop)
- The archive tag's src/present/cocoa.c (the registered material for Retina/scale/AppKit depth)
- The limitations ledger's A1 row (the gap this leg closes)
