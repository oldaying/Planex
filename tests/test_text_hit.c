/*
 * test_text_hit.c — v0.10 (ADR-0073) the hit-test surface test
 *
 * The edit surface's companion legs (font: Noto Sans SC):
 *   H1  boundary walk: for a latin string, hitting each cumulative
 *       boundary x_i returns the offset of the NEXT char (the >=
 *       rule); hitting just before a boundary returns the offset of
 *       the char itself.
 *   H2  monotonicity: offsets non-decreasing in x (a hit map can
 *       never jump backwards as x grows).
 *   H3  past-the-end: x beyond the full width → strlen (the caret
 *       past all text).
 *   H4  zero/negative x → 0 (the start caret; the guard contract).
 *   H5  CJK: multibyte offsets land on UTF-8 SEQUENCE starts (a
 *       caret never points mid-sequence — the byte-safety rule).
 *   H6  consistency with measure: the x of the boundary between
 *       char i and i+1 (== width of prefix) hits exactly i+1's
 *       offset — the same single-source walk.
 *   H7  round-trip with wrap: hit a wrapped span's mid-point, the
 *       returned offset + the span's offset lands inside the span.
 *   H8  guards: NULL → 0.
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

/* is byte offset at a UTF-8 sequence start? (not a continuation 10xxxxxx) */
static int seq_start(const char* s, int off) {
    if (off == 0 || off >= (int)strlen(s)) return 1;
    return (unsigned char)s[off] < 0x80 || (unsigned char)s[off] >= 0xC0;
}

int main(void) {
    printf("== text hit surface (v0.10, ADR-0073) ==\n");

    px_font* font = px_font_find("Noto Sans SC", 16);
    if (!font) font = px_font_find("DejaVu Sans", 16);
    CHECK(font != NULL, "font loaded");

    if (font) {
        const char* lat = "Hello hit";
        int w_total = px_text_measure(lat, font);

        /* --- H6 + H1: boundary walk --- */
        /* prefix widths: cumulative measure of each prefix */
        int n = (int)strlen(lat);
        int prefix_w[64];
        prefix_w[0] = 0;
        for (int i = 1; i <= n; i++) {
            char buf[64];
            memcpy(buf, lat, (size_t)i);
            buf[i] = 0;
            prefix_w[i] = px_text_measure(buf, font);
        }
        int h6_ok = 1;
        for (int i = 0; i + 1 <= n; i++) {
            /* boundary x between char i (0-based) and i+1 */
            int bx = prefix_w[i + 1];
            int got = px_text_hit(lat, font, bx);
            if (got != i + 1) {
                h6_ok = 0;
                printf("    boundary i=%d x=%d got=%d want=%d\n", i, bx, got, i + 1);
            }
        }
        CHECK(h6_ok, "H6 boundary hits == i+1 (single-source)");

        /* just-before-boundary hits char i's own offset */
        int ok_pre = 1;
        for (int i = 1; i + 1 <= n; i++) {
            int bx = prefix_w[i + 1];
            if (bx > 0) {
                int got = px_text_hit(lat, font, bx - 1);
                if (got != i) ok_pre = 0;
            }
        }
        CHECK(ok_pre, "H1 just-before-boundary hits i (the >= rule)");

        /* --- H2: monotonic offsets over a sweep --- */
        int mono = 1, last = 0;
        for (int x = 0; x <= w_total + 8; x++) {
            int o = px_text_hit(lat, font, x);
            if (o < last) mono = 0;
            last = o;
        }
        CHECK(mono, "H2 offsets monotonic in x");

        /* --- H3: past-the-end --- */
        CHECK(px_text_hit(lat, font, w_total + 50) == (int)strlen(lat),
              "H3 far right → strlen");

        /* --- H4: zero / negative --- */
        CHECK(px_text_hit(lat, font, 0) == 0, "H4 x=0 → offset 0");
        CHECK(px_text_hit(lat, font, -5) == 0, "H4 x<0 → 0 (guard)");

        /* --- H5: CJK sequence starts --- */
        const char* cjk = "中文命中测试";
        int cjk_ok = 1;
        for (int x = 0; x <= px_text_measure(cjk, font); x++) {
            int o = px_text_hit(cjk, font, x);
            if (!seq_start(cjk, o)) { cjk_ok = 0; break; }
        }
        CHECK(cjk_ok, "H5 CJK hits land on sequence starts");

        /* --- H7: round-trip with wrap --- */
        const char* para = "文本断行后光标命中需要跨层组合验证其一致性";
        int offs[16], lens[16];
        int nlines = px_text_wrap(para, font, 100, offs, lens, NULL, 16);
        CHECK(nlines >= 2, "H7 paragraph wrapped to lines");
        int rt_ok = 1;
        for (int i = 0; i < nlines; i++) {
            char buf[128];
            memcpy(buf, para + offs[i], (size_t)lens[i]);
            buf[lens[i]] = 0;
            int wline = px_text_measure(buf, font);
            int mid = wline / 2;
            int local = px_text_hit(buf, font, mid);
            int global = offs[i] + local;
            if (global < offs[i] || global > offs[i] + lens[i]) rt_ok = 0;
            if (!seq_start(para, global)) rt_ok = 0;
        }
        CHECK(rt_ok, "H7 wrap+hit round-trip inside spans");

        px_font_free(font);
    }

    /* --- H8: guards --- */
    CHECK(px_text_hit(NULL, NULL, 10) == 0, "H8 NULL string → 0");

    printf("== text hit: %s (%d failures) ==\n",
           failures ? "FAIL" : "ALL PASS", failures);
    return failures ? 1 : 0;
}
