/*
 * dock_struts.c — v0.10.1 (ADR-0082) the dock example: the condition
 * ADR-0066 registered ("struts ... if a dock example ever needs it").
 *
 * A 48px dock bar pinned to the bottom edge. It reserves the band
 * via px_window_set_struts(0, 0, 0, 48) so the WM keeps other
 * windows out; F11 toggles fullscreen (the surface's other half).
 * Headless: prints what it requested and exits 0 (the run-* harness
 * pattern — a windowed demo that is also scriptable everywhere).
 */
#include "planex/planex.h"
#include <stdio.h>
#include <string.h>

int main(void) {
    px_window* w = px_window_new(720, 48, "Planex dock");
    if (!w) { fprintf(stderr, "dock: window_new failed\n"); return 1; }

    /* The dock's geometry: bottom-edge bar, full width of its box. */
    const int DOCK_H = 48;

    /* Reserve the band (the surface under test). */
    int rc_strut = px_window_set_struts(w, 0, 0, 0, DOCK_H);
    int rc_fs    = px_window_set_fullscreen(w, false);
    printf("dock: struts rc=%d (bottom=%d) fullscreen rc=%d\n",
           rc_strut, DOCK_H, rc_fs);

    px_font* font = px_font_find("Noto Sans SC", 16);
    if (!font) font = px_font_find("DejaVu Sans", 16);

    int frames = 0;
    while (!px_window_should_close(w)) {
        px_event ev = px_window_poll_event(w);
        if (ev.kind == PX_EV_KEY_DOWN && ev.key_char == 'f') {
            /* 'f' toggles fullscreen interactively (the run form is
             * headless-scripted; see the test's injection legs). */
            px_window_set_fullscreen(w, true);
            printf("dock: fullscreen requested\n");
        }
        /* render: the bar + the label */
        px_fb_fill_rect(px_window_fb(w), 0, 0,
                        px_window_fb_width(w), px_window_fb_height(w),
                        0xFF202430);
        if (font) {
            px_fb_draw_text_utf8(px_window_fb(w), 8, DOCK_H - 12,
                                  "Planex dock — struts reserved",
                                  font, 0xFFE0E0E0);
        }
        px_window_present(w);
        if (++frames > 3) break;   /* the headless auto-quit form */
    }

    px_font_free(font);
    px_window_free(w);
    printf("dock: exit clean\n");
    return 0;
}
