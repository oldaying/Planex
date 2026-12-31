<!--
freshness: { owner: "oldaying", reviewed: "2027-01-01" }
-->

# ADR-0129: The density tour — the delivery half at an explicit scale, end to end

## Status

Proposed (2027-01-01)

## Context

ADR-0125 landed the scaled raster — the kernel's density half: device pixels, logical geometry, `ceil(edge·s)`, block replication — and registered the consumer's half as limitations A13: "the window consumers still blit 1:1 (… the acquisition wiring is the consumer leg), the X11 blit is whole-window `XPutImage` (MIT-SHM, the flip model and GPU are not wired)". ADR-0128 then closed A14's first piece with the type tour, establishing the consumer-leg paradigm (ADR-0102's shape): one example file, real libraries, golden-pinned, kernel untouched.

This leg closes A13's delivery piece the same way — and this platform can verify it END TO END, which is rarer than it sounds: the sandbox and CI's linux-cmake job both have **Xvfb** (a real X server) and **libxext** (MIT-SHM). A probe confirmed the whole path works: `XShmQueryExtension` answers true under Xvfb, a shared segment attaches, `XShmPutImage` lands, and `XGetImage` reads back the exact pixel put in. That last fact is the leg's opportunity: **the X server itself can be the delivery oracle** — after every blit, full or regional, the window can be read back and compared against the kernel's raster, pixel for pixel. A delivery bug (a dropped region, a wrong stride, a stale line, a bad mask) fails visibly and deterministically.

The consumer contract to exercise is ADR-0125's own clause 6: the damage box stays LOGICAL; the CONSUMER maps it by ×s with one device pixel of slack, and L5.60 pinned that the mapped box covers every changed pixel. No consumer had ever executed that mapping. This one does, on a real server.

## Decision

1. **`examples/world_density.c` lands** ([source](../../../examples/world_density.c), golden `world_density.expected`): the density tour. A 320x240 LOGICAL world (the same app the window tour runs) is presented by a **640x480 DEVICE raster at 2/1** (`world_raster_new_scaled` — ADR-0125's constructor, its first consumer). The X window is 640x480; the delivery is **MIT-SHM** (`XShmCreateImage` + `shmget`/`shmat`/`XShmAttach`, `XShmPutImage`) — the shared-memory path A13 named as not wired, now wired in this consumer. Where a server has no MIT-SHM the tour degrades to `XPutImage` and says so (the fallback arm, honestly printed — the golden pins the SHM path Xvfb provides).

2. **The damage-region update path is the tour's subject**: after the first full paint, each click's frame diff arrives as the trace's LOGICAL damage regions; the consumer maps each by ×s with one device pixel of slack on each side (`[floor(lo·s)−1, ceil(hi·s)+1)`, clamped — integer math, no `-lm` in an example), calls `world_raster_render_region` on the DEVICE rect (the ADR-0106 primitive, device coordinates), packs exactly that region into the shared image, and `XShmPutImage`s exactly that region. The printed mapping — logical `[8 180 200 20]` → device `[15 359 402 42]` — is ADR-0125's consumer contract executed on a real server.

3. **The read-back oracle, after every step**: `XGetImage` reads the WHOLE window back and EVERY pixel is compared against `world_raster_pixel` — after the full first paint and after every regional update. The printed law: **the X server's framebuffer IS the raster, byte for byte** (307200/307200 pixels at 2x). This is the strongest delivery verification this platform can make: it closes the loop from the kernel's raster bytes to the server's framebuffer bytes through real shared memory, and it would fail on any dropped region, stride error, or mask slip.

4. **The kernel is untouched** (the consumer-leg paradigm): no API change, no kernel source change, the whole verification ladder exactly as ADR-0128 left it. The golden pins the tour's account — the scale, the delivery path, the masks, the regions with their device mappings, the oracle's verdict at every step, the visible ledger. **Version v0.25.2** (an example leg, ADR-0102/0128's versioning precedent).

5. **Build integration, both tracks, conditionally**: Makefile `HAVE_XEXT` (pkg-config xext) — the tour builds where X11 AND xext exist (`ifeq ($(HAVE_X11)$(HAVE_XEXT),11)`, the third conditional pattern), joins `EXAMPLES_WINDOWED`, `run-world_density`, `ALL_EXTRA`; CMake mirrors via `find_library(XEXT_LIBRARY Xext)` inside the X11 block, `WINDOWED_DEMOS` gains the name; `check_build_sync` pairs the two lists (9 examples now). CI: both apt lines gain `libxext-dev`, and a new smoke step runs the tour under its own `Xvfb :98 -screen 0 640x480x24` (the 2x window does not fit the window tour's 320x240 screen), diffs the golden, and `cmp`s a second run for determinism — the same discipline as the window smoke, one density leg up.

## Essence Check

### Q1. Which essence axis does this decision affect?

The physical axis, the consumer half: ADR-0125's kernel geometry now has a real delivery path — a 2x device raster arrives at a real X server through real shared memory, updated by real damage regions. No kernel axis moves (the oracle's comparison is the ledger-vs-pixels discipline extended to the server's own framebuffer).

### Q2. Does it compress or increase human cognitive bandwidth?

Compression: the consumer who wants density-correct delivery reads one file (about 300 lines) that shows the whole discipline — scale acquisition from the window's own knowledge, the damage mapping with slack, the SHM lifecycle, and the verification loop. The "how do I put a scaled raster on an X window correctly" question has a worked, golden-pinned answer.

### Q3. Is there a gap between the claim and the implementation?

The tour is one scale (2/1), one server (Xvfb), integer-division mapping matched to that scale class; a Wayland fractional n/120 consumer would need the general mapping (the kernel's raster takes any num/den — the CONSUMER's mapping here is the 2x-specialized integer form, honestly so). The flip model and GPU paths of A13 are still not built — SHM is the X11-correct software delivery. Scale ACQUISITION is still the consumer's policy decision (the tour declares 2/1; a real app reads its output's scale — the X11 world has no fractional scale to acquire, which is why the tour's 2/1 is a declaration, not a query).

### Q4. What is the cost, and who can verify it?

One example file and its golden; `libxext-dev` in CI's apt. Anyone verifies with `make run-world_density` under any X server (or `Xvfb`) — and the tour verifies ITSELF (the oracle's 307200 comparisons run on every execution; the golden pins the verdict).

### Q5. What are the counterexamples?

A Wayland-only or GPU-only environment finds the X11/SHM path irrelevant (the next consumer's leg — the kernel's raster is platform-free, the delivery is not). A fractional scale would exercise the kernel's `ceil` edges through the general mapping, not this integer form (the battery's L5.52–L5.60 already pin those edges kernel-side; the consumer mapping for fractional scales would want its own tour).

The figurehead: Scheifler & Gettys ride from ADR-0125 (the damage concept's own home — X's own design makes this tour possible: the client shares memory, the server owns the pixels, and the event loop compiles to acts). The read-back oracle is their "the server owns the pixels" turned into a test: the server's own framebuffer, asked directly, answers.

## Verification

- `make run-world_density` under `Xvfb :92 -screen 0 640x480x24` — the tour runs green; the make-built binary's stdout is golden-identical.
- The oracle's verdict at every step: **307200/307200 pixels equal** — after the full first paint AND after each damage-region update.
- Determinism: two runs byte-identical (`cmp` clean); the golden is stable.
- ASan+UBSan: the tour runs clean (rc=0, no sanitizer report) with stdout byte-identical to the golden — the SHM lifecycle (attach/detach/shmdt/shmctl) leak-clean.
- `make check-build-sync` — PASS at 9 examples.
- The kernel's ladder is UNTOUCHED and re-confirmed green at this leg's landing: battery 315/315, fault battery 810/810, mutation 58/58, campaign 20,000 × 16 invariants, coverage floors 18 — exactly as ADR-0128 left them.
- CI: the density smoke runs under its own 640x480 Xvfb, diffs the golden, and cmps a second run (the linux-cmake job).
- All 13 doc gates green.

## Consequences

### Positive

- A13's delivery piece closes with the strongest verification available without a physical screen: the server's own framebuffer, read back, IS the kernel's raster.
- ADR-0125's consumer mapping contract (×s + slack) has its first executed implementation — printed, golden-pinned, and verified by the covering it produces.
- The consumer-leg pattern gains its third instance (window → type → density): the remaining consumer legs (A11 a11y, A12 IME) have a proven recipe.

### Negative

- One more platform-gated example in the tree (X11+xext; skipped with notices elsewhere) and one more Xvfb smoke in CI.

### Neutral but real

- The tour's 2/1 declaration is the X11 world's honest shape (no fractional scale exists to acquire there); the fractional-scale consumer mapping remains unpinned by example.
- The oracle compares bytes, not timing — SHM's speedup is real but unmeasured here (the delivery leg's performance claim is not this tour's subject).

## Known issues

- **Issue**: scale acquisition is a declaration (2/1), not a query. **Why accepted**: on X11 there is no per-output fractional scale to acquire (the Wayland world's problem); the acquisition policy is registered in A13 and is the next consumer's.
- **Issue**: the mapping is the integer 2x form. **Why accepted**: matched to this tour's declared scale and its integer math; the kernel's fractional edges are pinned by the battery, and a fractional consumer would bring its own mapping tour.
- **Issue**: no flip model, no GPU. **Why accepted**: A13 registers them; SHM is X11's correct software path and the one this platform can verify end to end.

## Alternatives Considered

### Extend `world_window.c` instead of a new tour
What: fold the density demonstration into the existing window tour. Why rejected: the window tour's subject is the event-compile discipline; the density tour's subject is delivery — separate subjects, separate goldens (the house's one-leg-one-tour discipline since ADR-0099).

### A kernel-side "blit" API
What: move delivery into the kernel. Why rejected: the charter — the kernel stops at device pixels in memory; the X server, SHM, and the window are the consumer's (the same refusal as every consumer leg).

### The XDamage extension for region tracking
What: use XDamage so the SERVER reports damaged regions. Why rejected: the kernel's trace already computes the damage (law 4's readout — the ledger-firstclass principle); asking the server to re-derive it would be a second truth. The tour's regions come from the kernel, and the oracle then proves the server agrees.

### Read back only probe points, not every pixel
What: N probe pixels instead of the full window. Why rejected: the full compare costs one roundtrip and one pass — and it is the strongest claim available ("the framebuffer IS the raster"), which is worth more than the probes' speedup.

## Refutation Criteria

This decision is wrong if: (a) the read-back ever mismatches under a correct blit (the oracle is wrong — the visual masks or the comparison itself); (b) a damage region dropped by the mapping leaves the server stale somewhere (the covering law's consumer half is insufficient — the slack must grow, or ADR-0125's mapping contract is falsified); (c) the golden flakes across Xvfb/X11 versions (the SHM path or the mask printing is not as deterministic as claimed); (d) a real display shows artifacts the oracle cannot see (XGetImage reads the same bytes the server holds — a scanout difference would be invisible to it; that residual is A13's own, honestly inherited).

## Regression Clause

If a successor reopens this decision, the invariants that survive: the read-back oracle (any future delivery path — flip model, GPU — must keep the framebuffer-equals-raster property or say why not); the damage mapping with slack (however generalized to fractional scales); the SHM lifecycle discipline (attach/detach with the data-pointer dodge); the golden's determinism. What may be reopened: the delivery mechanism itself (XDamage, flip, GPU), the scale declaration vs. acquisition, and the CI platform set.

## Paradigm Check

### P1. What problem does the system solve?
The ledger that shows itself — now shown at 2x, through shared memory, updated by damage regions, on a real X server, and verified by reading the server's own framebuffer back.

### P2. What are the system's boundaries?
The kernel stops at the raster's bytes; the window, the SHM segment, and the X server are the consumer's — and the boundary is verified, not just declared.

### P3. What are the system's primary abstractions?
Unchanged. The delivery is another consumer of the same raster the engine leg and the window leg consumed.

### P4. What is persistent, what is transient?
The ledger and the golden persist; the SHM segment, the window, the server's framebuffer are transient — and the tour detaches and destroys them all (the sanitizer confirms).

### P5. Who may change what?
The consumer owns the delivery mechanism and the scale declaration; the kernel owns the raster bytes both sides compare. The oracle is the contract between them.

### P6. How does the system perceive itself?
By asking the X server what it holds — and requiring the answer to be the kernel's own raster, every pixel, every step.

### P7. Through what channel does a human perceive change?
The window's content, at twice the density, updated only where it changed — the damage discipline the X tradition invented, now measured against the kernel's own account.

## CAVEATS

- The oracle reads the server's framebuffer, not the physical scanout — a difference the server itself cannot report (the A13 residual inherited honestly).
- The masks printed in the golden pin Xvfb's 24-bit TrueColor layout; a different visual class would print different masks and fail the golden for the right reason (the tour prints what it found).
- `XShmPutImage` is asynchronous — the tour syncs after every blit burst before overwriting the shared buffer (the read-back also requires it; the ordering is load-bearing).
- The mapping's integer form is exact for 2/1 and would be exact for any integer scale; fractional scales need the general form (out of this tour's declared scope).
- The second run for determinism runs the whole SHM lifecycle again (new segment ids) — the stdout prints none of them, which is exactly why the golden is stable.

## HISTORY

- 2027-01-01: Proposed and landed in one batch (the density tour; v0.25.2). The instrument's scars, two — and the oracle caught the first one ITSELF: the tour's first run showed count stuck at 0, no damage regions, no `count.inc` in the ledger — `app_click`'s path checks were copied from the window tour (`/window/inc`) while this world is named `density`, so the commit branch never fired; the read-back stayed green the whole time because a WRONG-but-consistent delivery is not what the oracle catches — the LEDGER caught the app bug, the oracle catches delivery bugs, and the tour's stdout prints both (the division of the two oracles, learned the honest way). The second: the first `map_damage` draft mixed a `+1.0` inside the ceil with a `+1` outside — sloppy double slack — cleaned to the stated integer form before the golden was pinned. Plus the probe discipline: the SHM path was probed with a 20-line program under Xvfb before the tour was written — the same probes-first shape the type tour used for FreeType.

## References

- Code: [examples/world_density.c](../../../examples/world_density.c) (the delivery, the mapping, the oracle); [examples/world_density.expected](../../../examples/world_density.expected) (the golden — the account the CI smoke re-reads every push).
- The constructor it consumes: ADR-0125 (the scaled raster, the containment law, the consumer mapping contract); the consumer-leg paradigm: ADR-0102 (the window leg), ADR-0128 (the type tour).
- The tradition: R. W. Scheifler & J. Gettys, "The X Window System", ACM TOIS 5(2) — the damage concept's home and the server-owns-the-pixels design the oracle exploits; the MIT-SHM extension (X Consortium Standard).
