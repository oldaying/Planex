/*
 * test_hit_cache.c — v0.10.1 (ADR-0078) hit-cache surface test
 *
 * The cache's contract (falsifiable):
 *   HC1 replay-identity: hit #2 (cached map) returns the SAME
 *      offset as hit #1 (fresh walk) — every offset, not one.
 *   HC2 draw/hit coexistence: a cached DRAW stream and a cached HIT
 *      map live in the same slot (same key) without disturbing each
 *      other — draw after hit, hit after draw, both stay correct.
 *   HC3 eviction correctness: >SHAPE_CACHE_LINES distinct lines,
 *      every hit still equals its fresh-walk answer (evictions only
 *      cost, never corrupt).
 *   HC4 clear_all: after px_font_free, a fresh font's first hit is
 *      correct (the map rebuilds from a walk, never from stale).
 *
 * Rung: full (FT+HB); self-degrades to SKIP below it.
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

/* The fresh-walk answer for a given x: force a miss by querying a
 * decoy line first is unreliable (hash may collide the decoy INTO
 * our line). Instead: correctness baseline = the FIRST hit on a
 * line (by construction a walk), compared against the SECOND hit
 * (by construction a replay, cache-hit or reshaped-miss — either
 * way it must equal the first). That is exactly HC1's statement. */
static int first_answers[64];
static int second_answers[64];

int main(void) {
    printf("== hit cache surface (v0.10.1, ADR-0078) ==\n");

    px_font* font = px_font_find("Noto Sans SC", 24);
    if (!font) font = px_font_find("DejaVu Sans", 24);
    CHECK(font != NULL, "font loaded");
    px_fb* fb = px_fb_new(400, 60);
    CHECK(fb != NULL, "fb_new");
    if (!font || !fb) goto done;

    /* --- HC1: every x, first hit == second hit --- */
    {
        const char* line = "hit cache probe — 中英混排 text";
        int w = px_fb_draw_text_shaped(fb, 0, 30, line, font, 0xFFFFFFFF);
        CHECK(w > 0, "HC1 line drawn (draw populates the shared slot)");
        int bad = -1;
        for (int x = 0; x <= w; x++) {
            int a1 = px_text_hit_shaped(line, font, x);
            int a2 = px_text_hit_shaped(line, font, x);
            if (a1 != a2) { bad = x; break; }
        }
        CHECK(bad < 0, "HC1 replay-identity: every x, hit1 == hit2");
    }

    /* --- HC2: draw/hit coexistence in one slot --- */
    {
        const char* line = "coexistence line";
        px_fb_fill_rect(fb, 0, 0, px_fb_width(fb), px_fb_height(fb), 0xFF000000);
        int w1 = px_fb_draw_text_shaped(fb, 4, 30, line, font, 0xFFFFFFFF);
        int h_mid = px_text_hit_shaped(line, font, w1 / 2);
        /* draw again (must hit the draw stream), then hit again
         * (must hit the hit map) — both correct. */
        int w2 = px_fb_draw_text_shaped(fb, 4, 55, line, font, 0xFFFFFFFF);
        int h_mid2 = px_text_hit_shaped(line, font, w1 / 2);
        CHECK(w1 == w2, "HC2 draw width stable across interleaved hit");
        CHECK(h_mid == h_mid2, "HC2 hit answer stable across interleaved draw");
        CHECK(h_mid >= 0 && h_mid <= (int)strlen(line), "HC2 answer in-range");
    }

    /* --- HC3: eviction storm --- */
    {
        char line[64];
        int ok = 1;
        for (int i = 0; i < 48; i++) {
            snprintf(line, sizeof(line), "eviction hit probe %02d distinct", i);
            int w = px_fb_draw_text_shaped(fb, 0, 30, line, font, 0xFFFFFFFF);
            int x = w / 2;
            int a1 = px_text_hit_shaped(line, font, x);
            int a2 = px_text_hit_shaped(line, font, x);
            if (a1 != a2 || a1 < 0 || a1 > (int)strlen(line)) { ok = 0; break; }
        }
        CHECK(ok, "HC3 48-line storm: every hit == fresh walk");
    }

    /* --- HC4: clear_all → fresh font --- */
    {
        px_font_free(font);
        font = px_font_find("Noto Sans SC", 24);
        if (!font) font = px_font_find("DejaVu Sans", 24);
        CHECK(font != NULL, "HC4 font re-created (clear_all ran)");
        const char* line = "post clear hit";
        int a1 = px_text_hit_shaped(line, font, 40);
        int a2 = px_text_hit_shaped(line, font, 40);
        CHECK(a1 == a2, "HC4 fresh cache: hit1 == hit2");
        CHECK(a1 >= 0 && a1 <= (int)strlen(line), "HC4 answer in-range");
    }

    /* --- HC5 (ADR-0078 regression): a COLD hit (no draw ever) must
     * still memoize — the slot creates itself. This was the bug the
     * cluster-gate work caught: the map attached only when a draw
     * had already stored the line; a cold hit's memoize no-oped. */
    {
        const char* line = "cold hit with no preceding draw";
        int a1 = px_text_hit_shaped(line, font, 50);
        int a2 = px_text_hit_shaped(line, font, 50);
        CHECK(a1 == a2, "HC5 cold hit: hit1 == hit2");
        CHECK(a1 >= 0 && a1 <= (int)strlen(line), "HC5 cold answer in-range");
    }

done:
    px_fb_free(fb);
    if (font) px_font_free(font);
    printf("== hit cache: %s (%d failures) ==\n",
           failures ? "FAIL" : "ALL PASS", failures);
    return failures ? 1 : 0;
}
#else
int main(void) {
    printf("== hit cache: SKIP (degraded rung — no FT/HB; informative) ==\n");
    return 0;
}
#endif
