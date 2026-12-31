<!--
freshness: { owner: "oldaying", reviewed: "2027-01-01" }
-->

# ADR-0128: The type tour — the engine contract's first real consumer

## Status

Proposed (2027-01-01)

## Context

ADR-0127 landed the text engine contract pinned by deterministic fakes, and the residual it registered (limitations A14) was the honest one: **no engine exists** — every render runs the built-in 8x16 face. The kernel's half of leg C was done; the consumer's half was a registered promise. The four-leg instrument redesign was otherwise whole (A11 a11y adapters, A12 IME adapters, A13 density delivery, A14 engines — all consumer halves, all registered).

This sandbox and CI's linux jobs can close the first real piece of A14: FreeType 26.2 and HarfBuzz 10.2 are installable, and the contract they fit already exists. The consumer-leg paradigm is ADR-0102's window leg (X11): one example file, conditionally built where the platform provides the library, golden-pinned where it builds — the kernel links nothing (the zero-dependency charter is the kernel's, not the consumer's), the battery is untouched, and the tour is the leg's whole verification.

One design decision dominates the leg: **the font is committed, and it is a BITMAP font.** The golden must be deterministic across FreeType versions — a vector TTF re-derives every glyph under the interpreter (version drift would red CI for the wrong reason), while a BDF strike IS the alpha: FreeType copies the bits (probe: `FT_Load_Glyph(FT_LOAD_DEFAULT)` answers mode=MONO, w=8, rows=16, pitch=1 — verbatim). The committed font is Spleen 8x16, by Frederic Cambus, BSD-2-Clause ([examples/fonts/spleen-8x16.bdf](../../../examples/fonts/spleen-8x16.bdf) with its license beside it) — a real font (1022 glyphs, Latin-1 including é, 1023 glyph ids), one 8x16 strike, exactly the kernel's own cell.

A second finding shaped the tour: FreeType REFUSES sizes the font does not have. `FT_Set_Pixel_Sizes(0, 32)` on the one-strike BDF returns error 23 (probe-confirmed) — which means the 2/1 raster (whose 26.6 contract size is 2048) hands the engine a size the font cannot answer, the engine refuses, and **the contract's fallback arm fires with a real font library's real refusal**. The tour pins that end to end.

## Decision

1. **`examples/world_type.c` lands** ([source](../../../examples/world_type.c), golden `world_type.expected`): the type tour. The engine implements ADR-0127's five callbacks over FreeType+HarfBuzz — `font_for` (one font for all text, the engine's own policy), `shape` (HarfBuzz maps the line run to glyph ids/positions; FreeType supplies each glyph's ink box; all geometry in the contract's 26.6 device pixels, the ink origin measured from the line top via the metrics' ascent), `metrics` (the face's own height/ascender — real numbers: 16px line, 12px ascent), `rasterize` (a BDF strike IS the alpha: a set bit is 255, the phase honestly ignored — a bitmap font has no subpixel placement).

2. **The tour proves leg C's two halves meet**: "Planex" is 6 clusters (the positions half) and 6 glyphs (the engine half); "café" is 4 clusters — **é is one cluster and one glyph** — the boundary the kernel pins and the engine shapes are the same bytes. The ink accounting is whole-pixel facts of the canvas (288 px, box [6,8..52,41] at 1/1), the two-render determinism check, the ledger law live (the dump with an engine attached and rendering is byte-identical to before it existed), the detach (the built-in face's own 310 px — two faces are two fonts, honestly), and the 2/1 refusal (refusals=2, the fallback byte-identical to no engine at all).

3. **Build integration, both tracks, conditionally** (ADR-0102's pattern exactly): Makefile `HAVE_FT` (`pkg-config --exists freetype2 harfbuzz`), `EXAMPLES_TYPE = world_type`, the build rule with `FT_CFLAGS`/`FT_LIBS`, `run-world_type`, `all` and `examples` include it where the libraries exist; CMakeLists `TYPE_DEMOS` with `find_package(Freetype)` + `find_library(HARFBUZZ_LIBRARY)` (skipped with a STATUS notice elsewhere — Windows/MSVC keeps building green). `check_build_sync` now pairs `EXAMPLES_TYPE` with `TYPE_DEMOS` (the gate's fourth platform-gated list — the lesson the 2026-10 audit bought). `check-examples` diffs the type tour's golden when `HAVE_FT=1`, skips with a notice otherwise. CI's linux jobs install `libfreetype-dev libharfbuzz-dev` (both apt lines that carried `libx11-dev`), so the type tour's golden runs in `make check-examples` and compiles under the strict-warnings job.

4. **The kernel is untouched** — no API change, no kernel source change, the battery/fault/campaign/mutation/coverage all exactly as ADR-0127 left them (the consumer-leg paradigm: this leg's verification is the golden + the CI build + the ASan run below). **Version v0.25.1** (a capability demonstration at the example layer, ADR-0102's own versioning precedent).

5. **One latent defect fixed on the way in**: the Makefile's install target had `0.23.2` hard-coded into the `planex.pc` version substitution — three releases of silent drift (the header said 0.25.0) that no gate could see. The version now reads the header's own `PLANEX_VERSION` define, so it cannot drift again.

## Essence Check

### Q1. Which essence axis does this decision affect?

The physical axis, the consumer half: text on the raster can now come from a real font library through the contract — the survey's "unaware application of typography" (Latin-1-only, one size, per-codepoint cells) is no longer the ONLY state, just the guaranteed fallback. No kernel axis moves (the ledger law is printed live in the tour).

### Q2. Does it compress or increase human cognitive bandwidth?

Compression: the consumer who wants real text now reads ONE example (168 lines) instead of re-deriving FreeType's rasterization + HarfBuzz's shaping + the placement math — the contract's division of labor, demonstrated working. The font's license and bytes are in the tree (BSD-2-Clause, 157KB) — no font discovery policy to invent for the demo.

### Q3. Is there a gap between the claim and the implementation?

The tour is a DEMO of one font at one size — not a typography stack. A14 narrows but does not close: font discovery, hinting/subpixel strategies for vector fonts (the a8 blend's monochrome surface), DirectWrite/Core Text bridges, and complex-script shaping beyond what a bitmap font exercises are all still the consumer's future. The é demo is cluster-level agreement, not a GSUB stress test.

### Q4. What is the cost, and who can verify it?

A 157KB committed font and one example file; CI installs two dev packages. Anyone verifies with `make run-world_type` (where the libraries exist) — and the golden does it for everyone else, every push.

### Q5. What are the counterexamples?

A vector font would need hinting policy decisions this tour deliberately refuses (the bitmap font is the deterministic choice, stated in Context — not a claim that typography is solved). A complex script (Indic shaping through USE) is not exercised by any committed glyph — the R-C1 refutation path (contract parameters for script runs/direction) remains where it was.

The figurehead: Turner and Esfahbod ride from ADR-0127 (the rasterization and shaping disciplines this tour drives against their own libraries); Cambus joins by the house's evidence rule — Spleen's own README and license file, fetched from the primary source, committed with the font it licenses.

## Verification

- `make run-world_type` — the tour runs green locally (FreeType 26.2.20, HarfBuzz 10.2.0).
- `make check-examples` — **[PASS] world_type (a real engine, golden-pinned)**; all five stdout tours PASS (the other four did not move).
- Determinism: two runs of the tour are byte-identical (`diff` clean); the golden is stable across runs and across FreeType versions (the glyphs are copied bits, not re-derived).
- ASan+UBSan: the tour runs clean (rc=0, no sanitizer report, output byte-identical to the golden).
- `make check-build-sync` — PASS at 8 examples (the gate now pairs `EXAMPLES_TYPE`/`TYPE_DEMOS`).
- The kernel's verification ladder is UNTOUCHED (the consumer-leg paradigm): battery 315/315, fault battery 810/810, mutation 58/58, campaign 20k×16 invariants — exactly as ADR-0127 left them, re-confirmed green at this leg's landing.
- All doc gates green (the census rows do not move — no laws, no mutants, no public functions added; the API reference is unchanged).

## Consequences

### Positive

- A14's first real piece closes: the contract has a working consumer on the platform this sandbox and CI-linux share, and the fallback arm is proven against a REAL library's real refusal (not only a fake's).
- The example-leg pattern (ADR-0102) gains its fourth list class — the next consumer legs (a11y adapter over AT-SPI2, IME adapter over XIM) have the wiring shape to copy.
- The install target's version can never silently drift again (a latent defect three releases deep).

### Negative

- A 157KB font in the tree (license-permitted, provenance-recorded — the cost of a deterministic golden).
- CI gains two apt packages on two jobs (measured cost, paid for a golden that runs on every push).

### Neutral but real

- The tour's engine ignores the subpixel phase (a bitmap font has none) — honest for this font class; a vector consumer must decide hinting itself.
- The font has one strike: the 2/1 raster genuinely cannot use it. That refusal is now a pinned FEATURE of the golden, not a limitation of the demo — a real engine's honest "no".

## Known issues

- **Issue**: no vector font, no hinting policy, no subpixel rendering. **Why accepted**: the bitmap choice is what makes the golden deterministic across FreeType versions; the vector road is the next consumer's decision, not this leg's.
- **Issue**: DirectWrite/Core Text bridges do not exist. **Why accepted**: A14 keeps registering them; the FreeType+HarfBuzz consumer is the one this platform can verify end to end.
- **Issue**: the demo's font discovery is "one committed font". **Why accepted**: the demo's job is the contract, not the platform's font system.

## Alternatives Considered

### Commit a vector TTF instead
What: a scalable font at any size. Why rejected: TTF rasterization is re-derived under the interpreter — FreeType version drift would break the golden for a reason that is not the contract's; the BDF's copied bits are the only bytes that pin stable.

### Link FreeType+HarfBuzz into the kernel
What: the kernel grows the engine. Why rejected: ADR-0127's own refusal — the zero-dependency charter is the kernel's; the contract exists precisely so this tour can be the whole cost.

### A test-suite consumer instead of an example
What: drive the real libraries from the battery. Why rejected: the battery is the kernel's identity proof — it must run everywhere the kernel compiles; the libraries are conditional. The golden-pinned example is the house's own pattern for exactly this (ADR-0102).

### Do nothing until a "real" adapter leg
What: wait for the full platform engine. Why rejected: the residual's first falsifiable piece is available now; the tour also caught a real latent defect (the pc version drift) on its way in — instruments that pay immediately.

## Refutation Criteria

This decision is wrong if: (a) the golden flakes across FreeType or HarfBuzz versions (the bitmap-copy premise is false — the font would have to change class); (b) the contract cannot express what a real font library needs to answer (the R-C1 path — the demo would be papering over a contract gap); (c) the fallback arm fails to fire on a real refusal (the pinned 2/1 section would drift); (d) a second consumer cannot copy this example's shape and work (the wiring, not the code, is the leg's reusable half).

## Regression Clause

If a successor reopens this decision, the invariants that survive: the font stays committed and licensed beside its bytes; the golden stays byte-deterministic (whatever font class replaces the BDF must re-establish that or the golden is a lie); the kernel stays untouched by the consumer's libraries; the build stays conditional with the gate pairing both tracks. What may be reopened: the font itself (a vector font with a policy is the next consumer's), the demo's scope (multiple fonts, sizes, scripts), and the CI platform set.

## Paradigm Check

### P1. What problem does the system solve?
The ledger that shows itself — now demonstrably in a real font's own glyphs, through a seam the kernel owns and nothing it links.

### P2. What are the system's boundaries?
The kernel stops at the contract; FreeType, HarfBuzz, the font bytes are all the example's — and the boundary is now demonstrated, not only designed.

### P3. What are the system's primary abstractions?
Unchanged. The engine rides the raster; the world never knows (the tour prints the proof).

### P4. What is persistent, what is transient?
The font file and the golden persist; the engine, its library handles, every glyph answer are transient — detach leaves no residue, and the tour prints that too.

### P5. Who may change what?
The consumer owns the engine and the font; the kernel owns the pen, the lines, the blend, the fallback. The tour is both sides working in one file.

### P6. How does the system perceive itself?
The golden: the tour's bytes state what the contract did (shaped, refused, fell back, left no residue), and CI re-reads them every push.

### P7. Through what channel does a human perceive change?
The text on the screen — for the first time in this repo's world-kernel line, glyphs that a real font library drew.

## CAVEATS

- The tour's engine ignores the subpixel phase (bitmap fonts have none); a vector consumer must decide hinting — the phase arguments are present and honestly unused here.
- The committed font is ONE strike: sizes other than 16px are refused and the built-in face draws them (the golden pins this as the fallback working, not as the engine's limit being hidden).
- é is the only composed coverage in the golden; complex-script shaping (GSUB/GPOS through HarfBuzz) is exercised trivially by a bitmap font's absence of features — the contract carries it, the demo does not prove it.
- The golden is pinned at FreeType 26.2/HarfBuzz 10.2 locally and CI's current images; a BDF's copied bits are expected stable, and the golden is the tripwire that will say otherwise.

## HISTORY

- 2027-01-01: Proposed and landed in one batch (the type tour; v0.25.1). The instrument's scars, three: (1) the tour's first draft printed the detach law's expression with a mislabeled format ("attached=1" where the value was is-NULL — the label would have read as an engine still attached); (2) the 2/1 section's first canvas (128x52 device) cull-shaped the second text node entirely off the logical canvas, so only ONE shape call refused — the canvas now mirrors the 1/1's logical space and BOTH lines refuse; (3) the latent one: the Makefile's install target had 0.23.2 hard-coded in the `planex.pc` substitution — three releases of silent drift no gate could see (the version now reads the header). Plus the discipline find: the golden was generated and only then double-run for stability — the run-then-pin-then-rerun order is what makes a golden a contract instead of a transcript.

## References

- Code: [examples/world_type.c](../../../examples/world_type.c) (the engine, the tour); [examples/world_type.expected](../../../examples/world_type.expected) (the golden); [examples/fonts/](../../../examples/fonts/) (the committed Spleen 8x16 BDF, BSD-2-Clause, license beside it).
- The contract it fulfils: [ADR-0127](ADR-0127-the-text-engine.md); the consumer-leg paradigm: [ADR-0102](ADR-0102-the-window-leg-x11.md).
- The tradition: D. Turner et al. (FreeType, 26.2 in this verification); B. Esfahbod et al. (HarfBuzz, 10.2 in this verification); F. Cambus, Spleen 8x16 2.3.0 (BSD-2-Clause, fetched from the primary source with its LICENSE).
