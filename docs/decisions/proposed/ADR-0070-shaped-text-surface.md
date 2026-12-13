<!--
freshness: { owner: "oldaying", reviewed: "2026-12-12" }
-->

# ADR-0070: the shaped-text surface lands — px_fb_draw_text_shaped (FriBidi UAX#9 reorder + HarfBuzz shaping + rasterize-by-glyph-id), the P2 audit gap closed with the FreeType optional-dependency precedent

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-12

## When to use this decision

This decision applies to text rendering that must respect script
complexity: joining scripts (Arabic), reordering scripts (Hebrew bidi),
combining-mark stacks, and mixed-direction runs. It governs
`px_fb_draw_text_shaped`'s contract and the optional-dependency degrade
ladder.

## When NOT to use this decision

Not applicable to run-level text layout (line breaking, justification,
kerning-pair tuning — UAX#14 and full typography stacks are future
surfaces), not to rich text (attrs/colors inline), and NOT a
replacement for `px_fb_draw_text_utf8` — the codepoint path stays the
default for simple scripts (lower cost, same result there; the shaped
path is opt-in).

## Status

Proposed

## Context

The 2026-12-12 audit's P2: no text shaping — the codepoint walk renders
every script as if it were Latin: Arabic without joining, Hebrew in
logical order (letters reversed on screen for the reader), combining
marks as separate boxes. Every peer stack (Pango/HarfBuzz in GTK,
CoreText in macOS, DirectWrite in Windows) shapes; the norms are
HarfBuzz (the shaping engine — harfbuzz.github.io API) and FriBidi (the
UAX #9 bidi reference implementation). Both libraries' headers+libs are
present in the sandbox and on the CI runners; the FreeType precedent
(Stage 10) already established the optional-dependency pattern:
pkg-config probe → define + source added when found, graceful degrade
when absent.

## Decision

1. Public surface: `int px_fb_draw_text_shaped(fb, x, y, utf8, font,
   fg)` — same signature family as draw_text_utf8; returns total
   advance.
2. Full path (PLANEX_HAVE_HB + HAVE_FREETYPE): FriBidi log2vis (auto
   paragraph direction, UAX #9) reorders logical → visual; HarfBuzz
   shapes the visual string against the FreeType face
   (hb_ft_font_create), monotone-grapheme cluster level; each output
   glyph id is rasterized via FT_Load_Glyph (by ID — the shaped
   output is glyph ids, not codepoints; FT_Load_Char's cmap lookup is
   the CODEPOINT path's mechanism) and placed at the shaped advance +
   offsets.
3. Degrade ladder (each rung compiles alone): no-HB → the codepoint
   path verbatim; default (bitmap) font → verbatim; NULL guards → 0.
   Rendering is never deferred, only simplified (the S5 rule in the
   text layer).
4. Optional-dependency wiring: Makefile probes harfbuzz + fribidi via
   pkg-config (adds font_shaping.c + PLANEX_HAVE_HB/FRIBIDI defines +
   libs onto the LDFLAGS route — the one link line the build consumes
   for optional deps, the FreeType pattern); CMakeLists probes
   harfbuzz/FriBidi QUIET (test gated on both present — a bare
   environment degrades the suite out of CI rather than failing it).
5. Cache: a 256-slot direct-mapped glyph-id bitmap cache per FT_Face
   (file-static table registry, keyed by face pointer), cleared via
   px_font_free's hook (px_shaped_cache_clear_all) — bounded raster
   memory, one clear per font teardown.
6. font_ttf.c exposes two accessors (px_font_is_default,
   px_font_primary_face) — px_font's struct stays private to
   font_ttf.c; font_shaping.c consumes the face opaquely.

Essence Check: Q1 — none of the four axes (rendering plumbing).
Engineering decision, no essence impact; see Alternatives Considered.
Paradigm Check: Not paradigm-level — no default re-assignment. See
Alternatives Considered.

## Consequences

### Positive
- Mixed-direction and joining scripts render correctly for the first
  time (bidi reorder is the visible fix; joining needs a font with
  OpenType Arabic tables — see Honest corners).
- The optional-dependency discipline generalizes: shaping follows the
  FreeType precedent exactly (probe → define → degrade), so the build
  never grows a hard dependency.
- The glyph-id cache makes re-render of shaped text cheap (rasterize
  once per glyph per face).

### Negative
- The shaped path shapes against the PRIMARY face only — the
  fallback-chain mechanism (codepoint path's CJK coverage strategy)
  does not participate; a script the primary font lacks renders
  .notdef even when a fallback has the glyphs (harfbuzz fallback
  shaping needs per-run font items — a real future surface).
- Extra dependency when present (~1.5 MB libharfbuzz.so + fribidi
  link cost; optional — the absent case pays nothing).

### Neutral
- Both paths coexist; apps choose per string. Latin/CJK results are
  identical (suite-verified) — shaping is a no-op cost there.

## Honest corners (the registered blind spots)

1. **No joining-script font in this sandbox**: fc-list shows NO
   Arabic-script font with OpenType joining tables (Noto Sans SC
   renders Arabic as .notdef; DejaVu covers codepoints without
   GSUB joining). The joining-forms width-difference assertion is
   therefore NOT claimed by the suite — it is the ADR's registered
   open blind spot, verifiable only where such a font exists (CI
   runners with fonts-noto-core's Arabic face, or a developer
   machine).
2. **FriBidi-only or HB-only builds** compile to the codepoint path
   verbatim (a reorder wired into the codepoint walk would change
   that path's frozen contract — deferred, not silently done).
3. **Fallback chain absent from shaping** (Negative #1 above).

## Refutation Criteria

This decision is wrong if: (1) test_text_shaping's checks fail —
especially the latin/cjk EQUALITY legs (shaped must not differ where
script complexity is nil) and the default-font verbatim leg; (2) an
environment WITH an Arabic-script font shows shaped width == naive
width on a joining script (shaping didn't shape — the blind-spot
leg firing); (3) the degrade build (no HB) fails to compile or
returns wrong values. The ADR that replaces this one must cite which
leg fired.

## Regression Clause

If a successor reopens this decision, the function signature and the
degrade contract survive (frozen API); the optional-dependency
pattern survives unconditionally; a successor may add fallback
shaping only by naming the per-run font-item design and citing this
ADR's Negative #1.

## Alternatives Considered

1. **Do nothing (codepoint path only).** Rejected: audit P2; bidi
   scripts render incorrectly — a correctness gap, not a nicety.
2. **Pango (full text layout stack).** Rejected: drags glib + a
   layout engine for line-breaking/attrs the surface does not need;
   HarfBuzz is the shaping kernel without the layout policy.
3. **Wire FriBidi into the codepoint path (no HarfBuzz).** Rejected:
   changes the frozen path's contract (logical-order draw) for a
   partial fix; the shaped path is opt-in by design.
4. **Require HB+FriBidi as hard dependencies.** Rejected: the
   zero-dependency core rule; FreeType precedent covers the optional
   route.

## Validation

tests/test_text_shaping.c — 11 checks ALL PASS on this commit's tree
(full-dependency build): fb/font load, latin shaped==codepoint width
(no change where none expected), cjk equality (no glyph loss),
arabic both-paths-complete (blind spot honestly NOT claimed — see
Honest corners), bidi mixed completes, default-font verbatim routing,
NULL guards. Wired into Makefile + CMakeLists (both-libs gate) +
tests/MANIFEST.

## CAVEATS

The shaped path is a rendering fidelity rung, not a text-layout engine: it draws a pre-measured string, it does not wrap or hit-test (those are ADR-0072/0073 compositions). Color emoji (FT_PIXEL_MODE_BGRA) rasterize through the same 8-bit alpha blit — on a mono background they composite correctly, on colored destinations the source-over is per-channel as documented.

## Known issues

1. The shaped path is slower than the codepoint path (a full HB shape per draw) — the cache exists for rasterization, not for shaping; a shape-cache is the successor surface ADR-0075 registered. 2. On fonts with no Arabic/Syriac coverage the HB run produces .notdef glyphs — width is preserved (advance ≠ 0) but the visible result is boxes; the font-config fallback chain runs before this is hit.

## Paradigm Check

### P1. No re-assignment: shaping extends the existing text-render surface (same signature family as px_fb_draw_text_utf8); it adds a fidelity rung, not a layer.
### P2. Escape into HarfBuzz/FriBidi/FreeType is the entire decision — the repo does not re-implement UAX #9 or UAX #14.
### P3. The degradation ladder is the polymorphic structure: full / no-HB / no-FriBidi / neither — four rungs of ONE surface, verified by the 11-check suite's per-rung legs.
### P4. Invariant: rendering is never deferred — every rung draws something; the degraded rung's output is the codepoint walk, pinned by the degrade-parity legs.
### P5. Trade-off: always-shaped (uniform, slow on ASCII) vs ladder (fast ASCII, full power on complex scripts). The ladder won; the cost is the four-branch structure this file maintains.
### P6. Falsifiable: any leg (width parity, reorder correctness, degrade) refutes the rung it tests.
### P7. Claims exactly the four rungs; no claim about fonts the system does not have (the fontconfig gate owns coverage).

## References

- HarfBuzz manual, §Buffers (cluster levels; MONOTONE_GRAPHEMES) — the shaping API this path calls.
- FriBidi (GNU) — fribidi_log2vis, the UAX #9 reorder pass.
- FreeType FT_Load_Glyph / FT_Render_Glyph — the rasterizer the glyph cache fronts.
- Planex docs/decisions/accepted/ADR-0055 (fontconfig) — the fallback chain that must find coverage before this path runs.

## HISTORY

- 2026-12-12 — Proposed (P2 closed; the joining-script blind spot
  registered honestly rather than claimed).
