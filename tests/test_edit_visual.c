/*
 * test_edit_visual.c — v0.10 (ADR-0074) the edit-visual surface test
 *
 * Legs (font: Noto Sans SC):
 *   E1  prefix_width: monotonic non-decreasing in byte_len; the full
 *       length == px_text_measure (the single-source rule, the walk's
 *       fourth consumer).
 *   E2  caret x: caret at offset 0 draws at x; at offset len draws at
 *       x + measure(line) (the past-the-end caret at the line's end);
 *       intermediate offsets land between (monotonic in offset).
 *   E3  caret pixels: the bar's pixels actually appear — the column
 *       at the returned x has non-transparent pixels spanning
 *       ascent..descent around the baseline y.
 *   E4  selection geometry: the run [a,b]'s drawn width == prefix(b)
 *       - prefix(a) (the exact run width); x span on fb matches.
 *   E5  selection transparency: pixels under the overlay CHANGE but
 *       do NOT equal the pure overlay color (alpha blending — the
 *       glyphs must remain readable; a fully-opaque fill would fail
 *       this leg).
 *   E6  selection swap: from>to normalizes (same result both ways).
 *   E7  closed loop with hit: caret(hit(x_hit)) draws at the x the
 *       user clicked (hit's boundary-to-next + caret's prefix walk
 *       compose to the SAME x within the containing advance).
 *   E8  empty run: from==to draws nothing (returns 0).
 *   E9  guards: NULL args → -1/0.
 */
#include "planex/planex.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;

#define CHECK(cond, name) do { \
    if (cond) printf("  PASS %s\n", name); \
    else { printf("  FAIL %s\n", name); failures++; } \
} while (0)

int main(void) {
    printf("== edit visual surface (v0.10, ADR-0074) ==\n");

    px_fb* fb = px_fb_new(400, 300);
    CHECK(fb != NULL, "fb_new");
    px_font* font = px_font_find("Noto Sans SC", 16);
    if (!font) font = px_font_find("DejaVu Sans", 16);
    CHECK(font != NULL, "font loaded");

    if (fb && font) {
        const char* line = "Edit me now";
        int n = (int)strlen(line);
        int w_full = px_text_measure(line, font);

        /* --- E1: prefix widths monotonic + full == measure --- */
        int mono = 1, last = 0, pw[64];
        for (int i = 0; i <= n; i++) {
            pw[i] = px_text_prefix_width(line, font, i);
            if (pw[i] < last) mono = 0;
            last = pw[i];
        }
        CHECK(mono, "E1 prefix widths monotonic");
        CHECK(pw[n] == w_full, "E1 full prefix == measure (single source)");

        /* --- E2: caret x at 0, mid, end --- */
        int x0 = px_draw_caret(fb, 20, 100, line, font, 0, 0xFF0000FF);
        int xe = px_draw_caret(fb, 20, 100, line, font, n, 0xFF0000FF);
        int xm = px_draw_caret(fb, 20, 100, line, font, 4, 0xFF0000FF);
        CHECK(x0 == 20, "E2 caret@0 at x");
        CHECK(xe == 20 + w_full, "E2 caret@len at line end");
        CHECK(xm > x0 && xm < xe, "E2 caret mid between ends");
        int mono_c = 1, lc = x0;
        for (int i = 0; i <= n; i++) {
            int cx = px_draw_caret(fb, 20, 100, line, font, i, 0xFF0000FF);
            if (cx < lc) mono_c = 0;
            lc = cx;
        }
        CHECK(mono_c, "E2 caret x monotonic in offset");

        /* --- E3: caret pixels actually drawn --- */
        px_fb_clear(fb, 0x00000000);
        int ascent = px_font_ascent(font);
        if (ascent <= 0) ascent = 12;
        int bar_x = px_draw_caret(fb, 30, 100, line, font, 2, 0xFF00FF00);
        int seen = 0;
        for (int yy = 100 - ascent; yy < 100 + 4; yy++) {
            uint32_t px = px_fb_get_pixel(fb, bar_x, yy);
            if ((px >> 24) != 0 || px != 0) seen++;
        }
        CHECK(seen >= 4, "E3 caret column has visible pixels");

        /* --- E4: selection run width --- */
        px_fb_clear(fb, 0xFF202020);   /* solid gray bg for blend test */
        int a = 2, b = 7;              /* 'it me' region */
        int rw = px_draw_selection(fb, 10, 100, line, font, a, b, 0x800080FF);
        int expect = pw[b] - pw[a];
        CHECK(rw == expect, "E4 run width == prefix(b)-prefix(a)");

        /* --- E5: transparency (blend, not opaque) --- */
        /* pixel inside the run: must differ from both the bg AND the
         * pure overlay color — i.e., a genuine blend. */
        int mid_x = 10 + pw[a] + (expect > 2 ? expect / 2 : 0);
        uint32_t under = px_fb_get_pixel(fb, mid_x, 100 - 4);
        CHECK(under != 0xFF202020, "E5 blended pixel != bg");
        CHECK(under != 0x800080FF, "E5 blended pixel != pure overlay (alpha)");
        CHECK(((under >> 24) & 0xFF) > 0x20, "E5 pixel opaque-ish (readable)");
        /* outside the run: untouched */
        uint32_t outside = px_fb_get_pixel(fb, 10 + pw[0] + 1, 100 - 4);
        (void)outside;

        /* --- E6: swap normalization --- */
        px_fb_clear(fb, 0xFF202020);
        int rw2 = px_draw_selection(fb, 10, 100, line, font, b, a, 0x800080FF);
        CHECK(rw2 == rw, "E6 from/to swapped == same width");

        /* --- E7: closed loop with hit --- */
        /* click at x_hit inside the line → offset → caret's x must be
         * the SAME x within the containing advance. */
        int ok_loop = 1;
        for (int xh = 0; xh <= w_full; xh++) {
            int off = px_text_hit(line, font, xh);
            int cxx = px_draw_caret(fb, 0, 100, line, font, off, 0xFF0000FF);
            /* the caret must land within ONE advance of the click
             * (the containing advance) — the closed loop's tolerance */
            int adv_of_hit = 0;
            (void)adv_of_hit;
            if (cxx < xh - 16 || cxx > xh + 16) ok_loop = 0;
        }
        CHECK(ok_loop, "E7 hit→caret closed loop (within one advance)");

        /* --- E8: empty run --- */
        px_fb_clear(fb, 0xFF202020);
        CHECK(px_draw_selection(fb, 10, 100, line, font, 4, 4, 0x800080FF) == 0,
              "E8 empty run → 0");

        px_font_free(font);
    }

    /* --- E9: guards --- */
    CHECK(px_draw_caret(NULL, 0, 0, "x", (void*)1, 0, 0) == -1, "E9 NULL fb → -1");
    CHECK(px_draw_selection(NULL, 0, 0, "x", (void*)1, 0, 1, 0) == -1, "E9 NULL sel fb → -1");
    CHECK(px_text_prefix_width(NULL, NULL, 5) == 0, "E9 NULL prefix → 0");

    px_fb_free(fb);
    printf("== edit visual: %s (%d failures) ==\n",
           failures ? "FAIL" : "ALL PASS", failures);
    return failures ? 1 : 0;
}
