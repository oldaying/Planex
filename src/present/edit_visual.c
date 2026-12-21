/*
 * edit_visual.c — v0.10 (ADR-0074) the edit surface's VISUAL
 * primitives: the caret and the selection highlight.
 *
 * The geometry stack (measure → wrap → hit) is the edit surface's
 * math; these two are what the user SEES:
 *
 *   px_draw_caret     — a 1px vertical bar at a byte-offset's x
 *                       position inside one line, ascent..descent
 *                       tall (the I-beam anchor). The x comes from
 *                       the same advance walk (measure of the prefix
 *                       — single-source, the walk's fourth consumer).
 *
 *   px_draw_selection — the translucent run highlight between two
 *                       byte offsets of one line: per-pixel source-
 *                       over alpha compositing (the fb layer's
 *                       fill_rect is OPAQUE — a selection must sit
 *                       ABOVE the text and keep it readable, so the
 *                       blend is done here, row by row).
 *
 * Both compose with ADR-0072's wrap spans (draw the caret INSIDE the
 * wrapped line the offset maps to) and ADR-0073's hit (the offset
 * a click produced is the offset these draw at — the closed loop:
 * hit(x) → offset → caret(offset)).
 *
 * Spec basis: the caret/selection norms every text-editing surface
 * shares (the I-beam caret height = the line's ascent+descent, the
 * selection a translucent overlay that never erases the glyphs
 * under it). LTR spans — RTL runs need the shaping layer's cluster
 * maps (the same registered residual as ADR-0073).
 */
#include "planex/fb.h"

#include <string.h>
#include <stdlib.h>

/* ============================================================
 * The shared prefix-width walk (the measure walk, fourth consumer)
 * ============================================================ */

/* utf8 decode: the text layer's own copy (the repeated-helper norm) */
static uint32_t ev_utf8_next(const char** p) {
    const unsigned char* s = (const unsigned char*)*p;
    if (!s[0]) { return 0xFFFFFFFF; }
    if (s[0] < 0x80) { *p += 1; return s[0]; }
    if ((s[0] & 0xE0) == 0xC0 && (s[1] & 0xC0) == 0x80) {
        uint32_t c = ((s[0] & 0x1F) << 6) | (s[1] & 0x3F); *p += 2; return c;
    }
    if ((s[0] & 0xF0) == 0xE0 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80) {
        uint32_t c = ((s[0] & 0x0F) << 12) | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F);
        *p += 3; return c;
    }
    if ((s[0] & 0xF8) == 0xF0 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80 && (s[3] & 0xC0) == 0x80) {
        uint32_t c = ((s[0] & 0x07) << 18) | ((s[1] & 0x3F) << 12) |
                     ((s[2] & 0x3F) << 6) | (s[3] & 0x3F);
        *p += 4; return c;
    }
    *p += 1; return 0xFFFFFFFF;
}

int px_text_prefix_width(const char* utf8_str, px_font* font, int byte_len) {
    if (!utf8_str || !font || byte_len <= 0) return 0;
    px_fb* dummy = px_fb_new(1, 1);
    if (!dummy) return 0;
    int w = 0;
    const char* p = utf8_str;
    while (*p && (int)(p - utf8_str) < byte_len) {
        uint32_t cp = ev_utf8_next(&p);
        if (cp == 0xFFFFFFFF) continue;
        if (cp == '\n' || cp == '\r') continue;
        w += px_fb_draw_glyph_utf8(dummy, 0, 0, cp, font, 0);
    }
    px_fb_free(dummy);
    return w;
}

/* ============================================================
 * px_draw_caret — the I-beam anchor at a byte offset
 * ============================================================ */

int px_draw_caret(px_fb* fb, int x, int y, const char* line_utf8,
                  px_font* font, int caret_byte_offset, uint32_t rgba) {
    if (!fb || !line_utf8 || !font) return -1;
    if (caret_byte_offset < 0) caret_byte_offset = 0;
    int len = (int)strlen(line_utf8);
    if (caret_byte_offset > len) caret_byte_offset = len;

    int px_x = x + px_text_prefix_width(line_utf8, font, caret_byte_offset);
    int ascent = px_font_ascent(font);
    int descent = px_font_descent(font);
    if (ascent + descent <= 0) {
        int lh = px_font_line_height(font);
        if (lh <= 0) lh = 16;
        ascent = lh - 2; descent = 2;
    }
    /* 1px bar, ascent above baseline .. descent below (y = the line's
     * baseline — the SAME y px_fb_draw_text_utf8 takes). */
    px_fb_draw_vline(fb, px_x, y - ascent, ascent + descent, rgba);
    return px_x;
}

/* ============================================================
 * px_draw_selection — the translucent run highlight
 * ============================================================ */

int px_draw_selection(px_fb* fb, int x, int y, const char* line_utf8,
                      px_font* font, int from_byte, int to_byte,
                      uint32_t rgba) {
    if (!fb || !line_utf8 || !font) return -1;
    int len = (int)strlen(line_utf8);
    if (from_byte < 0) from_byte = 0;
    if (from_byte > len) from_byte = len;
    if (to_byte < 0) to_byte = 0;
    if (to_byte > len) to_byte = len;
    if (from_byte > to_byte) { int t = from_byte; from_byte = to_byte; to_byte = t; }

    int x0 = x + px_text_prefix_width(line_utf8, font, from_byte);
    int x1 = x + px_text_prefix_width(line_utf8, font, to_byte);
    if (x1 <= x0) return 0;   /* empty run: nothing to draw */

    int ascent = px_font_ascent(font);
    int descent = px_font_descent(font);
    if (ascent + descent <= 0) {
        int lh = px_font_line_height(font);
        if (lh <= 0) lh = 16;
        ascent = lh - 2; descent = 2;
    }
    int top = y - ascent;
    int rows = ascent + descent;

    /* source-over per pixel: out = src*a + dst*(1-a). The fb layer's
     * fill_rect is opaque (row[px] = rgba) — a selection overlay must
     * KEEP the glyphs under it, so the blend is local to this module. */
    uint8_t sa = (rgba >> 24) & 0xFF;
    uint8_t sr = (rgba >> 16) & 0xFF;
    uint8_t sg = (rgba >>  8) & 0xFF;
    uint8_t sb =  rgba        & 0xFF;
    if (sa == 0) return 0;    /* fully transparent: nothing */

    int fb_w = px_fb_width(fb);
    int fb_h = px_fb_height(fb);
    int cx0 = x0 < 0 ? 0 : x0;
    int cx1 = x1 > fb_w ? fb_w : x1;
    int cy0 = top < 0 ? 0 : top;
    int cy1 = top + rows > fb_h ? fb_h : top + rows;

    for (int py = cy0; py < cy1; py++) {
        uint32_t* row = px_fb_pixels_mutable(fb) + py * px_fb_width(fb);
        for (int px = cx0; px < cx1; px++) {
            uint32_t dst = row[px];
            uint8_t da = (dst >> 24) & 0xFF;
            uint8_t dr = (dst >> 16) & 0xFF;
            uint8_t dg = (dst >>  8) & 0xFF;
            uint8_t db =  dst        & 0xFF;
            uint8_t inv = 255 - sa;
            uint8_t or_ = (uint8_t)((sr * sa + dr * inv) / 255);
            uint8_t og  = (uint8_t)((sg * sa + dg * inv) / 255);
            uint8_t ob  = (uint8_t)((sb * sa + db * inv) / 255);
            uint8_t oa  = (uint8_t)(sa + (da * inv) / 255);
            row[px] = ((uint32_t)oa << 24) | ((uint32_t)or_ << 16) |
                      ((uint32_t)og << 8) | (uint32_t)ob;
        }
    }
    return x1 - x0;   /* the highlighted run's width */
}


/* ============================================================
 * v0.10.1 (ADR-0081): the preedit renderer — the text-input
 * layer's visual. ADR-0075 registered mid-cluster IME carets as
 * the text-input layer's domain; this is that surface.
 *
 * The caret snapping: the IME reports its caret in characters
 * (win32) or the script says (headless); both become a byte
 * offset in the event. A byte offset INSIDE a shaped cluster
 * (mid-ligature) is legal for an IME — the IME is composing, it
 * does not know about ligatures yet. The renderer's job: snap to
 * the nearest cluster boundary on the list ADR-0079's query
 * reports (nearest, either side — the preedit is one line, the
 * IME's intent is "between these two glyphs"). Degraded rungs /
 * no list: the grapheme rule alone (the codepoint walk).
 * ============================================================ */
int px_draw_preedit(px_fb* fb, int x, int y, const char* preedit_utf8,
                    int caret_byte_off, px_font* font, uint32_t fg_rgba,
                    uint32_t underline_rgba) {
    if (!fb || !preedit_utf8 || !font) return 0;
    if (!preedit_utf8[0]) return 0;   /* cancelled preedit: nothing */

    /* The span: drawn with the codepoint path (px_fb_draw_text_utf8)
     * — preedit text is by composition interim; shaping applies to
     * committed text (the same layering every IME UI honors). */
    int w = px_fb_draw_text_utf8(fb, x, y, preedit_utf8, font, fg_rgba);
    if (w <= 0) return 0;

    /* The underline: 2px, from the span's left edge to right edge,
     * sitting 2px under the baseline (the platform preedit norm). */
    int asc = px_font_ascent(font);
    px_fb_draw_rect(fb, x, y + 3, w, 2, underline_rgba);
    (void)asc;

    /* The caret: the IME's byte offset, snapped to the nearest
     * cluster boundary. The list comes from ADR-0079's query; the
     * "nearest" is over BOTH sides (a mid-cluster offset snaps to
     * the boundary that costs fewer bytes). Degraded: the offset is
     * its own position (the codepoint rule — never splits what the
     * platform did not shape). */
    int caret_x = x + w;   /* the degrade end (no caret reported) */
    if (caret_byte_off >= 0) {
        int snap = caret_byte_off;
        extern int px_text_cluster_starts(const char*, px_font*, int*, int);
        int starts[256];
        int n = px_text_cluster_starts(preedit_utf8, font, starts, 256);
        if (n > 0) {
            int best = starts[0], best_dist = -1;
            for (int i = 0; i < n; i++) {
                int d = starts[i] - caret_byte_off;
                if (d < 0) d = -d;
                if (best_dist < 0 || d < best_dist) { best = starts[i]; best_dist = d; }
            }
            snap = best;
        }
        if (snap > (int)strlen(preedit_utf8)) snap = (int)strlen(preedit_utf8);
        /* prefix width: the shared walk's measure, on the prefix
         * [0, snap) — the same single-source rule px_draw_caret uses
         * (its file-local measure_prefix; this file reuses the public
         * API on a bounded copy). */
        {
            char prefix[64];
            int keep = snap;
            if (keep > 63) keep = 63;
            memcpy(prefix, preedit_utf8, (size_t)keep);
            prefix[keep] = 0;
            caret_x = x + px_text_measure(prefix, font);
        }
    }

    /* The I-beam bar: caret's height = ascent+descent, 1px wide —
     * px_draw_caret's geometry contract, reused verbatim. */
    int bar_h = px_font_ascent(font) + px_font_descent(font);
    if (bar_h < 4) bar_h = 4;
    px_fb_fill_rect(fb, caret_x, y - px_font_ascent(font), 1, bar_h, fg_rgba);
    return w;
}