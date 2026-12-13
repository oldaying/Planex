/*
 * test_text_wrap.c — v0.10 (ADR-0072) the line-breaking surface test
 *
 * Legs (font: Noto Sans SC via fontconfig; the CJK + latin classes
 * both covered):
 *   W1  measure: latin width == the draw path's return (single-source
 *       rule — measure rides the same advance walk).
 *   W2  wrap basic: a latin sentence wraps into N lines at a width;
 *       every line's measured width <= wrap width (or the line is the
 *       unbreakable residue).
 *   W3  hard break: '\n' forces exact line count (1 + n newlines).
 *   W4  CJK: dense Han text breaks after ANY glyph (ID class) — lines
 *       pack tight, count matches ceil(total/pack).
 *   W5  trailing-space strip: spans exclude trailing spaces (byte lens
 *       end on non-space).
 *   W6  count mode == full mode's line count (the allocation-planning
 *       contract: same walk, no writes).
 *   W7  overlong word: an unbreakable 599-char token hard-splits —
 *       progress guaranteed, no infinite loop, count >= ceil.
 *   W8  empty string: 1 line, zero width (the caller's contract).
 *   W9  guards: NULL args → 0.
 *   W10 wrap_draw composite: n lines drawn == wrap count.
 */
#include "planex/planex.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;
static int sent_ok(int len, const char* s);   /* W5's helper */

#define CHECK(cond, name) do { \
    if (cond) printf("  PASS %s\n", name); \
    else { printf("  FAIL %s\n", name); failures++; } \
} while (0)

int main(void) {
    printf("== text wrap surface (v0.10, ADR-0072) ==\n");

    px_fb* fb = px_fb_new(400, 300);
    CHECK(fb != NULL, "fb_new");
    px_font* font = px_font_find("Noto Sans SC", 16);
    if (!font) font = px_font_find("DejaVu Sans", 16);
    CHECK(font != NULL, "font loaded");

    if (fb && font) {
        /* --- W1: measure == draw width (latin) --- */
        const char* lat = "Hello measure";
        int w_meas = px_text_measure(lat, font);
        int w_draw = px_fb_draw_text_utf8(fb, 0, 20, lat, font, 0xFFFFFFFF);
        CHECK(w_meas > 0, "measure width > 0");
        CHECK(w_meas == w_draw, "W1 measure == draw width (single source)");

        /* --- W2: basic latin wrap, widths bounded --- */
        const char* sent = "The quick brown fox jumps over the lazy dog again and again";
        int n = px_text_wrap(sent, font, 120, NULL, NULL, NULL, 0);
        CHECK(n >= 3 && n <= 8, "W2 sentence wraps to a sane line count");
        int* offs = malloc(sizeof(int) * (size_t)(n > 0 ? n : 1));
        int* lens = malloc(sizeof(int) * (size_t)(n > 0 ? n : 1));
        int* wids = malloc(sizeof(int) * (size_t)(n > 0 ? n : 1));
        int n2 = px_text_wrap(sent, font, 120, offs, lens, wids, n);
        CHECK(n2 == n, "W6 count mode == full mode count");
        int all_fit = 1;
        for (int i = 0; i < n2; i++) {
            if (wids[i] > 120) all_fit = 0;   /* bounded: allow <= width */
        }
        CHECK(all_fit, "W2 every line width <= wrap width");
        /* each span's text round-trips measure */
        int consistent = 1;
        for (int i = 0; i < n2; i++) {
            char* buf = malloc((size_t)lens[i] + 1);
            memcpy(buf, sent + offs[i], (size_t)lens[i]);
            buf[lens[i]] = 0;
            if (px_text_measure(buf, font) != wids[i]) consistent = 0;
            free(buf);
        }
        CHECK(consistent, "W2 span widths re-measure identical");
        free(offs); free(lens); free(wids);

        /* --- W3: hard breaks --- */
        int nh = px_text_wrap("one\ntwo\nthree", font, 500, NULL, NULL, NULL, 0);
        CHECK(nh == 3, "W3 two \\n → exactly 3 lines");
        nh = px_text_wrap("no breaks at all", font, 500, NULL, NULL, NULL, 0);
        CHECK(nh == 1, "W3 no newline, wide width → 1 line");

        /* --- W4: CJK packs after any glyph --- */
        const char* cjk = "文本断行测试汉字密集排列需要正确换行规则处理";
        int nc = px_text_wrap(cjk, font, 100, NULL, NULL, NULL, 0);
        CHECK(nc >= 2, "W4 dense Han wraps to >1 line at 100px");
        int w_one = px_text_measure("文", font);
        int per_line = 100 / (w_one > 0 ? w_one : 16);
        int total_glyphs = 22;   /* the string's Han glyph count */
        int min_expected = (total_glyphs + per_line - 1) / per_line;
        CHECK(nc >= min_expected, "W4 line count >= ceil(total/per-line) (ID packing)");
        CHECK(nc <= min_expected + 2, "W4 not over-split (packing is tight)");

        /* --- W5: trailing space strip --- */
        int offs2[4], lens2[4];
        int n5 = px_text_wrap("abc def ghi  ", font, 999, offs2, lens2, NULL, 4);
        /* single line; span must not end on space */
        CHECK(n5 == 1 && sent_ok(lens2[0], "abc def ghi  "), "W5 span exists");
        CHECK(lens2[0] < (int)strlen("abc def ghi  "), "W5 trailing spaces stripped from span");

        /* --- W7: overlong unbreakable word hard-splits --- */
        char big[600];
        for (int i = 0; i < 599; i++) big[i] = 'x';
        big[599] = 0;
        int n7 = px_text_wrap(big, font, 80, NULL, NULL, NULL, 0);
        int w_x = px_text_measure("x", font);
        int min7 = (599 * (w_x > 0 ? w_x : 8) + 79) / 80;
        /* Band: >= min7 is the progress guarantee. Upper bound: per-line
         * char capacity floor(80/w_x) — the REAL count for an unbreakable
         * word; +3 for break-opportunity rounding. The old min7+3 was
         * over-tight (DejaVu x=9px: min7=68, real=75 — CI's fingerprint);
         * Noto x=8px passed it by font luck, the W2 lesson again. */
        int cap_line = 80 / (w_x > 0 ? w_x : 8);
        int max7 = (599 + cap_line - 1) / cap_line + 3;
        CHECK(n7 >= min7 && n7 <= max7, "W7 overlong word splits (progress guaranteed)");

        /* --- W8: empty string → 1 line --- */
        int n8 = px_text_wrap("", font, 100, NULL, NULL, NULL, 0);
        CHECK(n8 == 1, "W8 empty string → 1 line");

        /* --- W10: composite draw --- */
        px_fb* fb2 = px_fb_new(200, 200);
        int nd = px_text_wrap_draw(fb2, 4, 20, sent, font, 0xFFFFFFFF, 120);
        CHECK(nd == n, "W10 wrap_draw lines == wrap count");
        px_fb_free(fb2);

    /* --- CL1 (ADR-0079): every soft break lands on a cluster start --- */
    {
        extern int px_text_cluster_starts(const char*, px_font*, int*, int);
        const char* sent = "the quick brown fox jumps over the lazy dog again and again";
        int starts[256];
        int n_cs = px_text_cluster_starts(sent, font, starts, 256);
        if (n_cs < 0) {
            printf("  SKIP CL1 (degraded rung — the grapheme rule; informative)\n");
        } else {
            int offs[64], lens[64], wids[64];
            int nw = px_text_wrap(sent, font, 120, offs, lens, wids, 64);
            int ok = 1;
            for (int i = 1; i < nw; i++) {   /* line 0 starts at 0 (always a start) */
                int b = offs[i];
                int found = 0;
                for (int k = 0; k < n_cs; k++) if (starts[k] == b) { found = 1; break; }
                if (!found) { ok = 0; break; }
            }
            CHECK(ok, "CL1 every line start is a true cluster start");
        }
    }

    /* --- CL2 (ADR-0079): the query is stable across calls --- */
    {
        extern int px_text_cluster_starts(const char*, px_font*, int*, int);
        const char* line = "cluster consistency probe";
        int a1[256], a2[256];
        int n1 = px_text_cluster_starts(line, font, a1, 256);
        int n2 = px_text_cluster_starts(line, font, a2, 256);
        CHECK(n1 == n2, "CL2 query is stable across calls");
        if (n1 >= 0 && n1 == n2) {
            int same = 1;
            for (int i = 0; i < n1; i++) if (a1[i] != a2[i]) { same = 0; break; }
            CHECK(same, "CL2 the boundary lists are identical");
        }
    }

        px_font_free(font);
    }

    /* --- W9: guards --- */
    CHECK(px_text_wrap(NULL, NULL, 100, NULL, NULL, NULL, 0) == 0, "W9 NULL string → 0");
    CHECK(px_text_measure(NULL, NULL) == 0, "W9 NULL measure → 0");
    CHECK(px_text_wrap("x", NULL, 100, NULL, NULL, NULL, 0) == 0, "W9 NULL font → 0");
    CHECK(px_text_wrap("x", (void*)1, 0, NULL, NULL, NULL, 0) == 0, "W9 zero width → 0");

    px_fb_free(fb);
    printf("== text wrap: %s (%d failures) ==\n",
           failures ? "FAIL" : "ALL PASS", failures);
    return failures ? 1 : 0;
}

static int sent_ok(int len, const char* s) {
    return len > 0 && len <= (int)strlen(s);
}
