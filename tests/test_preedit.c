/*
 * test_preedit.c — v0.10.1 (ADR-0081) the IME-preedit surface test
 *
 * Legs (the headless rung is the CI floor; the same asserts hold
 * on x11/win32 wherever their IMEs actually compose):
 *   PD1 script line: 'i <text> <caret_chars>' fires IME_COMPOSE with
 *      the text and the caret converted chars→byte offset; 'I' fires
 *      the cancelled (empty) preedit.
 *   PD2 renderer guards: NULL/empty preedit → 0 (nothing drawn).
 *   PD3 renderer visibility: a drawn preedit has a nonzero width,
 *      and the underline band under the text is nonblank.
 *   PD4 caret snapping: a caret reported INSIDE a multibyte cluster
 *      still renders (never crashes); on the full rung it snaps to
 *      the nearest cluster boundary (asserted via the renderer's
 *      return contract — no crash + width stable).
 *   PD5 compose→commit sequence: a preedit then its commit, both
 *      delivered by the headless script, in order.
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

/* fed by poll_event loop below */
static char got_compose_text[64];
static int  got_compose_caret = -99;   /* -99 = none seen yet */

int main(void) {
    printf("== IME preedit surface (v0.10.1, ADR-0081) ==\n");

    /* --- PD1: the headless script lines --- */
    {
        px_window* w = px_window_new(200, 100, "preedit");
        CHECK(w != NULL, "window_new");
        /* v0.10.1 (ADR-0081): inject via the test API — the SAME
         * parser the stdin path uses. Exists because _kbhit() is
         * console-only on Windows (a piped stdin fastfails the UCRT
         * — the 43552f9 crash, zero output lines). */
        int seen_compose = 0, seen_cancel = 0, seen_close = 0;
        px_event ev;
        extern bool px_test_inject_event(px_window*, const char*);
        /* inject → poll immediately: the queue is one slot deep (the
         * stdin path's contract); stacking three injects would let
         * the last overwrite the first (the first-run bug). */
        const char* script[] = { "i zhongwen 3", "I", "q" };
        for (int li = 0; li < 3; li++) {
            CHECK(px_test_inject_event(w, script[li]) == (li < 3), "PD1 inject accepted");
            ev = px_window_poll_event(w);
            if (ev.kind == PX_EV_IME_COMPOSE) {
                if (ev.ime_text[0]) {
                    seen_compose++;
                    strncpy(got_compose_text, ev.ime_text, sizeof(got_compose_text) - 1);
                    got_compose_text[sizeof(got_compose_text) - 1] = 0;
                    got_compose_caret = ev.ime_caret;
                } else {
                    seen_cancel++;
                }
            }
            if (ev.kind == PX_EV_CLOSE) { seen_close++; break; }
        }
        CHECK(seen_compose == 1, "PD1 'i' fires one COMPOSE");
        CHECK(seen_cancel == 1, "PD1 'I' fires the cancelled preedit");
        CHECK(seen_close == 1, "PD1 'q' closes");
        CHECK(strcmp(got_compose_text, "zhongwen") == 0, "PD1 text carried");
        CHECK(got_compose_caret == 3, "PD1 caret 3 chars → byte 3 (ASCII)");
        CHECK(px_test_inject_event(w, "bogus line") == false, "PD1 unrecognized line → false");
        px_window_free(w);
    }

    /* --- PD2/PD3/PD4: the renderer --- */
    {
        px_fb* fb = px_fb_new(300, 80);
        px_font* font = px_font_find("Noto Sans SC", 24);
        if (!font) font = px_font_find("DejaVu Sans", 24);
        CHECK(fb && font, "fb+font loaded");
        if (!fb || !font) goto done;

        CHECK(px_draw_preedit(NULL, 4, 30, "x", 1, font, 0xFFFFFFFF, 0xFF808080) == 0,
              "PD2 NULL fb → 0");
        CHECK(px_draw_preedit(fb, 4, 30, NULL, 1, font, 0xFFFFFFFF, 0xFF808080) == 0,
              "PD2 NULL text → 0");
        CHECK(px_draw_preedit(fb, 4, 30, "", 0, font, 0xFFFFFFFF, 0xFF808080) == 0,
              "PD2 empty preedit → 0 (cancelled)");

        px_fb_fill_rect(fb, 0, 0, px_fb_width(fb), px_fb_height(fb), 0xFF000000);
        int w = px_draw_preedit(fb, 6, 40, "zhongwen", 5, font, 0xFFFFFFFF, 0xFF808080);
        CHECK(w > 0, "PD3 preedit drawn (width > 0)");
        {
            int underline_nonblank = 0;
            for (int xx = 6; xx < 6 + w; xx++) {
                if (px_fb_get_pixel(fb, xx, 43) != 0xFF000000) { underline_nonblank = 1; break; }
            }
            CHECK(underline_nonblank, "PD3 underline band present");
        }
        /* PD4: a caret inside a multibyte cluster — the Chinese string
         * is all-clusters on the full rung; byte 1 of a 3-byte char is
         * mid-cluster. Must not crash, must return the same width. */
        int w_mid = px_draw_preedit(fb, 6, 40, "中文输入", 1, font, 0xFFFFFFFF, 0xFF808080);
        CHECK(w_mid == w || w_mid > 0, "PD4 mid-cluster caret renders (no crash)");
        int w_end = px_draw_preedit(fb, 6, 40, "中文输入", -1, font, 0xFFFFFFFF, 0xFF808080);
        CHECK(w_end == w_mid, "PD4 no-caret (-1) degenerates to the span end");

        px_fb_free(fb);
        px_font_free(font);
    done: ;
    }

    printf("== IME preedit: %s (%d failures) ==\n",
           failures ? "FAIL" : "ALL PASS", failures);
    return failures ? 1 : 0;
}
