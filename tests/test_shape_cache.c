/*
 * test_shape_cache.c — v0.10.1 (ADR-0077) shape-cache surface test
 *
 * The cache's contract (falsifiable):
 *   SC1 hit-identity: drawing the same line twice yields the SAME
 *      width AND the same pixels (a cache that alters rendering is a
 *      wrong cache, however fast).
 *   SC2 cross-line independence: drawing line B does not disturb a
 *      cached line A (different hash slots — and even on collision,
 *      the evicted line only loses its entry, never its correctness).
 *   SC3 clear_all: after px_font_free (which calls clear_all), a
 *      re-created font re-shapes from scratch and still renders right.
 *   SC4 many-lines robustness: >SHAPE_CACHE_LINES distinct lines all
 *      render correctly (evictions included; the direct-mapped cost).
 *
 * Rung: full (FT+HB); the suite degrades to a no-op pass-through on
 * the lower rungs (the cache exists only where shaping does — the
 * same guard as every shaping test).
 */
#include "planex/planex.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(PLANEX_HAVE_FREETYPE) && defined(PLANEX_HAVE_HB)
static int failures = 0;  /* only the full rung reads it; the degraded
                             build's #else main never touches it */
#endif /* re-opened below alongside the test body */

#define CHECK(cond, name) do { \
    if (cond) printf("  PASS %s\n", name); \
    else { printf("  FAIL %s\n", name); failures++; } \
} while (0)

#if defined(PLANEX_HAVE_FREETYPE) && defined(PLANEX_HAVE_HB)

/* fb pixel equality over the text band (rows [y0,y1) full width):
 * two draws are "the same rendering" iff every covered pixel equal. */
static int band_equal(px_fb* a, px_fb* b, int y0, int y1) {
    if (!a || !b || px_fb_width(a) != px_fb_width(b)) return 0;
    for (int y = y0; y < y1; y++) {
        for (int x = 0; x < px_fb_width(a); x++) {
            uint32_t pa = px_fb_get_pixel(a, x, y);
            uint32_t pb = px_fb_get_pixel(b, x, y);
            if (pa != pb) return 0;
        }
    }
    return 1;
}
static int band_nonblank(px_fb* fb, int y0, int y1) {
    for (int y = y0; y < y1; y++)
        for (int x = 0; x < px_fb_width(fb); x++)
            if (px_fb_get_pixel(fb, x, y) != 0) return 1;
    return 0;
}

int main(void) {
    printf("== shape cache surface (v0.10.1, ADR-0077) ==\n");

    px_fb* fb1 = px_fb_new(360, 100);
    px_fb* fb2 = px_fb_new(360, 100);
    CHECK(fb1 && fb2, "fb_new x2");
    px_font* font = px_font_find("Noto Sans SC", 24);
    if (!font) font = px_font_find("DejaVu Sans", 24);
    CHECK(font != NULL, "font loaded");
    if (!fb1 || !fb2 || !font) goto done;

    /* --- SC1: same line twice — identical rendering --- */
    {
        px_fb_fill_rect(fb1, 0, 0, px_fb_width(fb1), px_fb_height(fb1), 0xFF000000);
        px_fb_fill_rect(fb2, 0, 0, px_fb_width(fb2), px_fb_height(fb2), 0xFF000000);
        int w1 = px_fb_draw_text_shaped(fb1, 4, 30, "cache me once", font, 0xFFFFFFFF);
        int w2 = px_fb_draw_text_shaped(fb2, 4, 30, "cache me once", font, 0xFFFFFFFF);
        CHECK(w1 > 0 && w1 == w2, "SC1 widths equal (miss then hit)");
        CHECK(band_nonblank(fb1, 10, 60), "SC1 first draw visible");
        CHECK(band_equal(fb1, fb2, 0, px_fb_height(fb1)), "SC1 pixels identical (hit replay == miss shape)");
    }

    /* --- SC2: cross-line independence --- */
    {
        px_fb_fill_rect(fb1, 0, 0, px_fb_width(fb1), px_fb_height(fb1), 0xFF000000);
        int wa = px_fb_draw_text_shaped(fb1, 4, 30, "line A stays cached", font, 0xFFFFFFFF);
        px_fb_draw_text_shaped(fb1, 4, 70, "line B is different text entirely", font, 0xFFFFFFFF);
        /* re-draw A: must hit (or re-shape to the same result) */
        px_fb_fill_rect(fb2, 0, 0, px_fb_width(fb2), px_fb_height(fb2), 0xFF000000);
        int wa2 = px_fb_draw_text_shaped(fb2, 4, 30, "line A stays cached", font, 0xFFFFFFFF);
        CHECK(wa == wa2, "SC2 A's width stable across B's draw");
    }

    /* --- SC4: >32 distinct lines — evictions stay correct --- */
    {
        char line[64];
        int ok = 1;
        for (int i = 0; i < 48; i++) {
            snprintf(line, sizeof(line), "eviction probe %02d — distinct", i);
            px_fb_fill_rect(fb1, 0, 0, px_fb_width(fb1), px_fb_height(fb1), 0xFF000000);
            px_fb_fill_rect(fb2, 0, 0, px_fb_width(fb2), px_fb_height(fb2), 0xFF000000);
            int w1 = px_fb_draw_text_shaped(fb1, 4, 30, line, font, 0xFFFFFFFF);
            int w2 = px_fb_draw_text_shaped(fb2, 4, 30, line, font, 0xFFFFFFFF);
            if (w1 != w2 || !band_equal(fb1, fb2, 0, px_fb_height(fb1))) { ok = 0; break; }
        }
        CHECK(ok, "SC4 48 lines: hit == miss under eviction");
    }

    /* --- SC3: clear_all via font_free → fresh font still correct --- */
    {
        px_font_free(font);
        font = px_font_find("Noto Sans SC", 24);
        if (!font) font = px_font_find("DejaVu Sans", 24);
        CHECK(font != NULL, "SC3 font re-created (clear_all ran in free)");
        px_fb_fill_rect(fb1, 0, 0, px_fb_width(fb1), px_fb_height(fb1), 0xFF000000);
        px_fb_fill_rect(fb2, 0, 0, px_fb_width(fb2), px_fb_height(fb2), 0xFF000000);
        int w1 = px_fb_draw_text_shaped(fb1, 4, 30, "post clear", font, 0xFFFFFFFF);
        int w2 = px_fb_draw_text_shaped(fb2, 4, 30, "post clear", font, 0xFFFFFFFF);
        CHECK(w1 > 0 && w1 == w2, "SC3 fresh cache: width stable");
        CHECK(band_equal(fb1, fb2, 0, px_fb_height(fb1)), "SC3 fresh cache: pixels identical");
    }

done:
    px_fb_free(fb1);
    px_fb_free(fb2);
    if (font) px_font_free(font);
    printf("== shape cache: %s (%d failures) ==\n",
           failures ? "FAIL" : "ALL PASS", failures);
    return failures ? 1 : 0;
}
#else
int main(void) {
    printf("== shape cache: SKIP (degraded rung — no FT/HB; informative) ==\n");
    return 0;
}
#endif
