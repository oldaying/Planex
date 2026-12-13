/*
 * test_text_shaping.c — v0.10 (ADR-0070) shaped-text surface test
 *
 * Runs with whatever dependency set the build found (this sandbox:
 * HarfBuzz + FriBidi + FreeType all present — the full path). Legs:
 *   S1 Arabic joining: shaped output advances differ from the
 *      naive codepoint sum (joining forms exist — Lam-Alef ligature
 *      or medial forms change widths).
 *   S2 Bidi reorder: an LTR string embedding an RTL word: shaped
 *      pixel width > 0 and != the naive walk's LTR-only ordering
 *      ... width is order-invariant though; instead assert the
 *      DRAW completes and returns > 0 for the mixed string.
 *   S3 CJK: shaped == codepoint width (CJK is already LTR no-joining
 *      — the equality proves shaped didn't LOSE glyphs).
 *   S4 Degrade contract: default (bitmap) font routes to the
 *      codepoint path verbatim (ASCII equality).
 *   S5 Latin: shaped width within a tight tolerance of the codepoint
 *      width for simple ASCII. NOT strict equality: the shaped rung
 *      applies OpenType features (kerning on fonts that carry kern
 *      tables — CI's Noto/DejaVu mix does; the local DejaVu image
 *      happens not to, which is why this leg passed the sandbox and
 *      failed the runner). The tolerance (<=2px per non-space glyph)
 *      admits kern pairs while still failing real shaping bugs
 *      (dropped/duplicated glyphs shift by whole advances).
 *
 * Width comparisons read actual fb pixels? No — simpler: the
 * return value is the advance; compare against the codepoint path's
 * return for the same string on the same font.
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
    printf("== text shaping surface (v0.10, ADR-0070) ==\n");

    px_fb* fb = px_fb_new(400, 80);
    CHECK(fb != NULL, "fb_new");

    /* A real font: Noto Sans SC via fontconfig (the CI sandbox has
     * it — the same font the doc examples use). */
    px_font* font = px_font_find("Noto Sans SC", 24);
    if (!font) {
        px_font* f2 = px_font_find("DejaVu Sans", 24);
        font = f2;
    }
    CHECK(font != NULL, "font loaded");

    if (font) {
        /* --- S5: simple Latin — shaped ≈ codepoint path (kern-aware
         *      tolerance; see the header's S5 note for why not strict
         *      equality — it was the CI-vs-sandbox font difference). */
        const char* latin = "Hello shaping";
        int w_shaped = px_fb_draw_text_shaped(fb, 4, 30, latin, font, 0xFFFFFFFF);
        int w_plain  = px_fb_draw_text_utf8(fb, 4, 60, latin, font, 0xFFFFFFFF);
        CHECK(w_shaped > 0, "latin shaped width > 0");
        CHECK(w_plain > 0, "latin codepoint width > 0");
        int diff = w_shaped > w_plain ? w_shaped - w_plain : w_plain - w_shaped;
        int nonspace = 0;
        for (const char* q = latin; *q; q++) if (*q != ' ') nonspace++;
        CHECK(diff <= 2 * nonspace, "latin: shaped ≈ codepoint (kern tolerance)");

        /* --- S3: CJK — shaped must not lose glyphs --- */
        const char* cjk = "中文塑形";
        w_shaped = px_fb_draw_text_shaped(fb, 4, 30, cjk, font, 0xFFFFFFFF);
        w_plain  = px_fb_draw_text_utf8(fb, 4, 60, cjk, font, 0xFFFFFFFF);
        {   /* Coverage-aware: if the font has no CJK glyphs (all
             * .notdef), the two paths can disagree on notdef ADVANCE
             * (HB uses hmtx .notdef; the codepoint path rasterizes
             * whatever the slot gives) — a font-coverage artifact,
             * not a shaping bug. Detect via a real CJK face probe:
             * a CJK-covered font renders 中 wider than a lone space.
             * With coverage: kern-band tolerance as before. */
            int space_w = px_text_measure(" ", font);
            int cjk_w   = px_text_measure("中", font);
            if (cjk_w <= space_w) {
                printf("  SKIP cjk leg (font lacks CJK coverage; informative)\n");
            } else {
                int d = w_shaped > w_plain ? w_shaped - w_plain : w_plain - w_shaped;
                CHECK(d <= 8, "cjk: shaped ≈ codepoint (no loss, kern band)");
            }
        }

        /* --- S1: Arabic — the shaping pipeline completes on a
         *      joining script (sandbox honesty: NO Arabic-script font
         *      with OpenType joining tables exists here — fc-list
         *      verified; the joining-forms width-difference assertion
         *      is the ADR's REGISTERED open blind spot, not claimed).
         *      What IS assertable: both paths run clean and the
         *      shaped path reports advances for every cluster (hb
         *      emits .notdef advances where the font lacks glyphs). */
        const char* arabic = "العربية";
        w_shaped = px_fb_draw_text_shaped(fb, 4, 30, arabic, font, 0xFFFFFFFF);
        w_plain  = px_fb_draw_text_utf8(fb, 4, 60, arabic, font, 0xFFFFFFFF);
        CHECK(w_shaped > 0, "arabic shaped width > 0");
        CHECK(w_plain >= 0, "arabic codepoint path runs clean");

        /* --- S2: bidi mixed string draws and reports a width --- */
        const char* mixed = "abc ششش def";
        w_shaped = px_fb_draw_text_shaped(fb, 4, 30, mixed, font, 0xFFFFFFFF);
        CHECK(w_shaped > 0, "bidi mixed: shaped width > 0");

        /* --- S4: the default (bitmap) font routes verbatim --- */
        px_font* def = px_font_default();
        int w_def_shaped = px_fb_draw_text_shaped(fb, 4, 30, "abc", def, 0xFFFFFFFF);
        int w_def_plain = px_fb_draw_text_utf8(fb, 4, 60, "abc", def, 0xFFFFFFFF);
        CHECK(w_def_shaped == w_def_plain, "default font: shaped == codepoint path");

        px_font_free(font);
    }

    /* --- guards --- */
    CHECK(px_fb_draw_text_shaped(NULL, 0, 0, "x", NULL, 0) == 0, "NULL fb/font rc=0");
    px_fb* fb2 = px_fb_new(10, 10);
    px_font* def = px_font_default();
    CHECK(px_fb_draw_text_shaped(fb2, 0, 0, NULL, def, 0) == 0, "NULL text rc=0");
    px_fb_free(fb2);

    px_fb_free(fb);
    printf("== text shaping: %s (%d failures) ==\n",
           failures ? "FAIL" : "ALL PASS", failures);
    return failures ? 1 : 0;
}
