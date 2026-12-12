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
