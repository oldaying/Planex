/*
 * fb.h — Framebuffer renderer for Planex Stage 1
 *
 * Design: Render is a *Closure*, not a new abstraction. It is the
 * "project to pixels" closure, fed by Relation graph + Estimates.
 *
 * This keeps Stage 0.5's abstraction completeness intact:
 *   Relation + Estimate + Closure (no 4th abstraction).
 *
 * Stage 1 framebuffer:
 *   - 32bpp RGBA, software rasterized
 *   - Fill rect / draw text (8x16 bitmap font, ASCII printable)
 *   - Output as BMP file (no platform dependency, no window system)
 *
 * Stage 2+ will add: X11 / Win32 / Cocoa / Wayland backends
 * as alternative Render closures (same Relation/Estimate input).
 */
#ifndef PLANEX_FB_H
#define PLANEX_FB_H

#include "planex/planex.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================
 * Framebuffer
 * ============================================================ */

typedef struct px_fb px_fb;

px_fb* px_fb_new(int width, int height);
void   px_fb_free(px_fb* fb);

int    px_fb_width(const px_fb* fb);
int    px_fb_height(const px_fb* fb);

/* Resize the framebuffer. Existing pixel contents are lost
 * (cleared to 0). Returns 0 on success, -1 on failure (fb stays
 * at old size on failure).
 *
 * Stage 6: called by window backend on ConfigureNotify.
 * Application should re-read width/height on every render. */
int    px_fb_resize(px_fb* fb, int width, int height);

/* Clear to color (alpha ignored, treated as opaque bg). */
void   px_fb_clear(px_fb* fb, uint32_t rgba);

/* Fill axis-aligned rect. (x,y) is top-left, origin top-left. */
void   px_fb_fill_rect(px_fb* fb, int x, int y, int w, int h, uint32_t rgba);

/* Draw rect outline (1px). */
void   px_fb_draw_rect(px_fb* fb, int x, int y, int w, int h, uint32_t rgba);

/* Draw horizontal/vertical line. */
void   px_fb_draw_hline(px_fb* fb, int x, int y, int len, uint32_t rgba);
void   px_fb_draw_vline(px_fb* fb, int x, int y, int len, uint32_t rgba);

/* Set a single pixel. */
void   px_fb_set_pixel(px_fb* fb, int x, int y, uint32_t rgba);

/* Get raw pixel buffer (read-only access for backends).
 * Returns pointer to width*height uint32_t values, format 0xAARRGGBB.
 * Pointer is owned by fb; do not free. */
const uint32_t* px_fb_pixels(const px_fb* fb);

/* v0.6: Get raw pixel buffer (mutable access for backends / blitters).
 * Same lifetime and format rules as px_fb_pixels(); use when a bulk
 * copy needs to write pixels (e.g. row-wise memcpy of a perception's
 * framebuffer into a window's framebuffer). */
uint32_t* px_fb_pixels_mutable(px_fb* fb);

/* Read a single pixel. */
uint32_t px_fb_get_pixel(const px_fb* fb, int x, int y);

/* ============================================================
 * Text rendering (8x16 bitmap font)
 * ============================================================ */

/* Draw a single character at (x, y). Returns advance (8).
 * Color is foreground; background is transparent. */
int    px_fb_draw_char(px_fb* fb, int x, int y, char c, uint32_t fg_rgba);

/* Draw a string. Returns advance (length * 8). */
int    px_fb_draw_text(px_fb* fb, int x, int y, const char* s, uint32_t fg_rgba);

/* Draw a string with background fill. */
int    px_fb_draw_text_bg(px_fb* fb, int x, int y, const char* s,
                          uint32_t fg_rgba, uint32_t bg_rgba);

/* ============================================================
 * TTF font rendering (Stage 10)
 *
 * FreeType-based scalable font support. Allows loading arbitrary
 * TTF/OTF fonts at arbitrary sizes — including CJK fonts.
 *
 * Usage:
 *   px_font* font = px_font_load("/usr/share/fonts/.../NotoSerifSC-Regular.ttf", 16);
 *   if (font) {
 *       px_fb_draw_text_utf8(fb, 10, 10, "Hello world", font, PX_TEXT);
 *       px_font_free(font);
 *   } else {
 *       // fallback to default 8x16 bitmap (ASCII only)
 *       px_fb_draw_text(fb, 10, 10, "Hello", PX_TEXT);
 *   }
 *
 * Glyph cache: rendered glyphs are cached internally; subsequent
 * draws of the same char are fast (no re-rasterization).
 * ============================================================ */

typedef struct px_font px_font;

/* Load a TTF/OTF font at given pixel size. Returns NULL on failure.
 * Stage 10: requires FreeType2 at link time (-lfreetype).
 * Note: caller must provide the full filesystem path to the TTF.
 * For automatic font discovery by name, use px_font_find() instead. */
px_font* px_font_load(const char* ttf_path, int pixel_size);

/* Find and load a font by family name (e.g. "Noto Serif SC",
 * "DejaVu Sans", "Noto Color Emoji").
 *
 * Uses fontconfig to resolve the name to a file path, then loads
 * via FreeType. If fontconfig is not available at build time,
 * falls back to a hardcoded list of common paths.
 *
 * Returns NULL if the font cannot be found or loaded.
 * Stage 13: requires libfontconfig at link time (-lfontconfig). */
px_font* px_font_find(const char* family_name, int pixel_size);

/* Get the built-in 8x16 bitmap font as a px_font (no FreeType needed).
 * ASCII only (32..126). Always succeeds. */
px_font* px_font_default(void);

/* Free a font. Safe to call on default font (no-op). */
void     px_font_free(px_font* font);

/* Stage 11: Fallback font chain.
 *
 * When the primary font lacks a glyph for a codepoint, the renderer
 * tries each fallback in order. Useful for:
 *   - Primary: Noto Serif SC (CJK)        — covers Chinese
 *   - Fallback 1: Noto Color Emoji         — covers emoji
 *   - Fallback 2: DejaVu Sans Mono          — covers Latin fallback
 *
 * Fallback fonts inherit the primary's pixel size. Adding a fallback
 * to the default font is a no-op (default font uses bitmap rendering).
 *
 * px_font_add_fallback: takes a file path (Stage 11)
 * px_font_add_fallback_named: takes a family name, uses fontconfig (Stage 13)
 *
 * Returns 0 on success, -1 on failure (font load failed). */
int      px_font_add_fallback(px_font* font, const char* ttf_path);
int      px_font_add_fallback_named(px_font* font, const char* family_name);

/* Get font metrics: line height, ascent, descent. */
int      px_font_line_height(const px_font* font);
int      px_font_ascent(const px_font* font);
int      px_font_descent(const px_font* font);

/* ============================================================
 * Text measurement + line breaking (v0.10, ADR-0072 — UAX #14-lite).
 *
 * px_text_measure: width in pixels of one line of UTF-8 text (no
 * wrap; \n/\r contribute no width). The measurement rides the same
 * glyph-advance path the draw uses, so MEASURE and DRAW can never
 * disagree (the single-source rule).
 *
 * px_text_wrap: wrap text to wrap_max_width pixels. UAX #14-lite:
 * soft break after spaces / hyphen / ANY Han·Kana·Hangul glyph (the
 * ID class); soft break before closers ) ] } 」』〕。、，！？; openers
 * (「『（ and combining marks GLUE to their neighbor; '\n' is a hard
 * break; '\r' stripped; trailing spaces excluded from line spans.
 * Overlong unbreakable words split hard at width (one char minimum
 * per line — progress always guaranteed).
 *
 *   full mode   : line_offsets/line_byte_lens (optional line_widths)
 *                — the n records (n = return value).
 *   count mode  : NULL arrays — returns just the line count (the
 *                allocation-planning walk without writes).
 * Returns the line count (>=1 for any non-NULL string; 0 on NULL
 * args / bad width).
 * ============================================================ */
int      px_text_measure(const char* utf8_str, px_font* font);

int      px_text_wrap(const char* utf8_str, px_font* font,
                      int wrap_max_width,
                      int* line_offsets, int* line_byte_lens,
                      int* line_widths, int max_lines);

/* v0.10 (ADR-0073): hit-test ONE line of text — which byte offset
 * does pixel x fall on? The edit surface's companion: a click at x
 * maps to the insertion point (the byte offset INTO utf8_str where
 * the caret belongs). Returns the byte offset of the character whose
 * advance contains x (0 <= ret <= strlen; strlen = past-the-end —
 * the click right of all text). LTR only (the shaping layer's bidi
 * runs need cluster back-maps — registered as this API's residual).
 * Combines with wrap: hit the WRAPPED span, not the paragraph. */
int      px_text_hit(const char* utf8_str, px_font* font, int x);

/* v0.10 (ADR-0075): the SHAPED hit-test — visual x → LOGICAL byte
 * offset through the shaping pipeline (FriBidi reorder + HarfBuzz
 * cluster back-map). The RTL companion the codepoint hit's LTR
 * residual registered: an RTL run drawn via px_fb_draw_text_shaped
 * reads right-to-left, so the codepoint hit's logical-order walk
 * does not match what the user SEES. This hit walks the VISUAL
 * glyph stream (the draw path's own pipeline: same shape, same
 * advances), finds the glyph whose advance contains x, and maps
 * its cluster back: visual index → logical index (FriBidi map) →
 * byte offset into the original UTF-8 (the decoder's pre-image).
 * Degradation ladder (the family contract): no HB/FT → the
 * codepoint hit verbatim; no FriBidi → LTR assumption (clusters
 * ≈ logical). Byte-safety by construction (offsets are pre-image
 * table entries — always sequence starts). */
int      px_text_hit_shaped(const char* utf8_str, px_font* font, int x);

/* v0.10.1 (ADR-0081) — the preedit renderer: the IME's intermediate
 * text drawn as an inline span at the caret's line position, with the
 * IME's own caret snapped to the nearest shaped-grapheme boundary
 * (ADR-0079's cluster list — a mid-cluster IME caret never splits a
 * ligature). The span is underlined (the platform preedit norm: the
 * dotted/solid underline distinguishes composing text from committed).
 * Empty text or caret<0 degenerates honestly (empty: clears nothing,
 * returns 0; no caret: bar at the span end). Returns the span width. */
int      px_draw_preedit(px_fb* fb, int x, int y, const char* preedit_utf8,
                        int caret_byte_off, px_font* font, uint32_t fg_rgba,
                        uint32_t underline_rgba);

/* ============================================================
 * Edit-surface visual primitives (v0.10, ADR-0074).
 *
 * The geometry stack (measure/wrap/hit) is the edit surface's math;
 * these are what the user SEES. All take ONE LINE's text (the
 * wrapped span, not the paragraph) and the SAME y baseline the
 * draw path takes.
 *
 * px_text_prefix_width: width in pixels of the first byte_len bytes
 * of a line (the advance walk — single-source, the walk's fourth
 * consumer; caret and selection both ride it).
 *
 * px_draw_caret: the I-beam anchor — a 1px vertical bar at the byte
 * offset's x, ascent..descent tall. Returns the bar's x. Composes
 * with hit: hit(x) → offset → caret(offset) — the closed loop.
 *
 * px_draw_selection: the translucent run highlight between two byte
 * offsets — per-pixel source-over alpha compositing (the run overlay
 * must KEEP the glyphs under it readable; the fb layer's fill_rect
 * is opaque, so the blend lives here). Returns the highlighted run's
 * width in px (0 for an empty run). LTR spans (RTL: the shaping
 * cluster-map residual, same as hit).
 * ============================================================ */
int      px_text_prefix_width(const char* utf8_str, px_font* font,
                              int byte_len);

int      px_draw_caret(px_fb* fb, int x, int y, const char* line_utf8,
                       px_font* font, int caret_byte_offset,
                       uint32_t rgba);

int      px_draw_selection(px_fb* fb, int x, int y, const char* line_utf8,
                           px_font* font, int from_byte, int to_byte,
                           uint32_t rgba);

/* The composite: wrap + draw each line (line height spacing).
 * Returns the number of lines drawn. The shaped variant
 * (px_fb_draw_text_shaped per line) composes naturally; this
 * convenience uses the codepoint path (the shaped caller composes
 * the two APIs themselves — the header contract keeps them
 * orthogonal). */
int      px_text_wrap_draw(px_fb* fb, int x, int y, const char* utf8_str,
                           px_font* font, uint32_t fg_rgba,
                           int wrap_max_width);

/* Draw a UTF-8 string at (x, y). Returns advance width in pixels.
 * Handles multi-byte sequences (CJK, emoji). Falls back to the
 * default font's '?' glyph for chars not in any font of the chain. */
int      px_fb_draw_text_utf8(px_fb* fb, int x, int y, const char* utf8_str,
                               px_font* font, uint32_t fg_rgba);

/* Draw a single Unicode codepoint. Returns advance. */
int      px_fb_draw_glyph_utf8(px_fb* fb, int x, int y, uint32_t codepoint,
                                 px_font* font, uint32_t fg_rgba);

/* ============================================================
 * Shaped text (v0.10, ADR-0070 — the P2 audit gap closed:
 * shaping + bidi on the text surface).
 *
 * The difference from px_fb_draw_text_utf8: that path walks the
 * string codepoint-by-codepoint in logical order with each glyph's
 * nominal advance — fine for LTR simple scripts; wrong for anything
 * HarfBuzz exists for (combining marks, ligatures, Arabic joining,
 * Indic reordering) and wrong for mixed-direction runs (Hebrew/
 * Arabic inside LTR text). This path:
 *   1. FriBidi resolves the paragraph's base direction + reorders
 *      the visual sequence (UAX #9).
 *   2. HarfBuzz shapes each directional run: codepoints → glyph
 *      ids + positions + CLUSTER MAP (the cluster back-map is how
 *      a caret tracks text offsets through shaping).
 *   3. Each output glyph is rasterized (FT_Load_Glyph by ID — the
 *      font's own glyph, not FT_Load_Char's cmap lookup) and placed
 *      at the shaped advance.
 * When compiled WITHOUT HarfBuzz/FriBidi (PLANEX_HAVE_HB /
 * PLANEX_HAVE_FRIBIDI absent), this function degrades to the
 * codepoint path — the FreeType-optional precedent (ADR-0070's
 * degrade contract: rendering is never deferred, only simplified).
 *
 * Returns the total advance width in pixels (0 on error).
 * ============================================================ */
int      px_fb_draw_text_shaped(px_fb* fb, int x, int y,
                                 const char* utf8_str, px_font* font,
                                 uint32_t fg_rgba);

/* ============================================================
 * Color helpers
 * ============================================================ */

#define PX_RGBA(r,g,b,a) (((uint32_t)(a)<<24)|((uint32_t)(r)<<16)| \
                          ((uint32_t)(g)<<8)|((uint32_t)(b)))

#define PX_RGB(r,g,b)    PX_RGBA(r,g,b,255)

/* Built-in palette */
#define PX_BLACK         PX_RGB(0x0c, 0x0d, 0x12)
#define PX_BG            PX_RGB(0x0c, 0x0d, 0x12)
#define PX_SURFACE       PX_RGB(0x1f, 0x20, 0x29)
#define PX_HOVER         PX_RGB(0x18, 0x19, 0x24)
#define PX_PRESSED       PX_RGB(0x14, 0x15, 0x19)
#define PX_TEXT          PX_RGB(0xeb, 0xeb, 0xf0)
#define PX_TEXT_DIM      PX_RGB(0x8c, 0x90, 0x99)
#define PX_BORDER        PX_RGB(0x33, 0x36, 0x42)
#define PX_ACCENT        PX_RGB(0x66, 0x90, 0xf0)
#define PX_ACCENT_HOVER  PX_RGB(0x80, 0xa4, 0xf5)
#define PX_SUCCESS       PX_RGB(0x4e, 0xc9, 0xb0)
#define PX_WARNING       PX_RGB(0xd1, 0x9a, 0x66)
#define PX_DANGER        PX_RGB(0xf4, 0x87, 0x87)

/* ============================================================
 * Affordance visual hints (ADR-0030) — the presentation half of
 * the affordance query
 *
 * Outlines the regions that afford something, DERIVED from the
 * same AFFORDS edges the compile steps read — the app declares
 * nothing extra. The a11y focus ring (ADR-0020) already derived
 * affordance data; this gives the pixel channel its sibling, so
 * "where can I act?" is visible without a screen reader.
 *
 * Pure function of (registry, graph, fb): window-free,
 * backend-free, testable headless (tests/test_afford_hints.c).
 * ============================================================ */

typedef struct {
    uint32_t closure_hint; /* outline color: regions affording closures  */
    uint32_t process_hint; /* outline color: regions affording a process */
    uint32_t wheel_hint;   /* outline color: regions affording wheel
                              * adjustment of an estimate (v0.9, ADR-0031) */
} px_afford_hint_style;

/* Draw the affordance hints onto `fb`. A region affording BOTH
 * press forms shows the PROCESS hint — the dual-form rule as the
 * compile reads it (a press will begin the process); precedence
 * is process > closure > wheel: the outline shows what a PRESS
 * will do, and only a region affording neither press form shows
 * its wheel color (its action channel). Regions affording
 * nothing get no hint, by construction. `style == NULL` selects
 * the library default (PX_ACCENT / PX_SUCCESS / PX_WARNING).
 * Returns the number of hinted regions.
 *
 * v0.9 (ADR-0032): the per-region graph queries are gone — the
 * walk is a single edge pass (px_afford_forms_scan), O(regions +
 * edges) instead of O(regions x edges); the report order stays
 * registry order (newest first), so the pixels are byte-identical
 * to the per-region version (V4's determinism holds). */
int px_afford_draw_hints(px_graph* g, px_fb* fb,
                         const px_afford_hint_style* style);

/* ============================================================
 * Output (BMP file, no platform dependency)
 * ============================================================ */

/* Save framebuffer as 32bpp BMP file. Returns 0 on success. */
int    px_fb_save_bmp(const px_fb* fb, const char* path);

/* Dump to stdout as ASCII art (16 levels). */
void   px_fb_dump_ascii(const px_fb* fb);

#ifdef __cplusplus
}
#endif

#endif /* PLANEX_FB_H */
