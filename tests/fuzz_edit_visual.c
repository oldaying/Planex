/*
 * tests/fuzz_edit_visual.c — the text-visual stratum's fuzz harness
 * (ADR-0090, the nightly fuzzing campaign's first surface).
 *
 * WHY THIS SURFACE: px_draw_caret / px_draw_selection /
 * px_draw_preedit / px_text_prefix_width are the edit visual's
 * attacker-reachable entry points — every one takes raw UTF-8
 * bytes plus caller-controlled integers (byte offsets, column
 * numbers, colors). Pasted text IS attacker data: the clipboard
 * does not validate UTF-8, does not bound byte_len to strlen,
 * does not order from/to. The three draw functions clamp, but a
 * clamp that is ever wrong is an OOB write into the framebuffer —
 * exactly L8's class (C's manual bounds discipline).
 *
 * THE DUAL-DRIVER DESIGN (the falsifiability requirement): one
 * fuzz target, two mains.
 *   - LLVMFuzzerTestOneInput: libFuzzer drives this on CI (clang
 *     -fsanitize=fuzzer,address,undefined), the nightly campaign.
 *   - main() below: a standalone bounded driver — deterministic
 *     pseudo-random walks over the SAME input space, seeded and
 *     iterated, runnable anywhere gcc runs (the local battery,
 *     the sandbox, the Makefile target). A campaign whose seed
 *     corpus only runs under one compiler is one audit wide.
 *
 * INVARIANTS (each harness leg asserts one):
 *   I1 no-crash: every API combination returns; ASan/UBSan are
 *      the oracle (any OOB read/write, signed overflow in the
 *      width walks, or UB aborts).
 *   I2 clamp-consistency: caret/selection offsets beyond the
 *      string clamp to [0, len] — the return of a caret at
 *      offset K equals the return at offset len for K >= len,
 *      and 0-below never goes negative.
 *   I3 monotone prefix: px_text_prefix_width is monotone in
 *      byte_len over the same string (width(n) <= width(n+1)).
 *   I4 determinism: the same input drawn twice yields identical
 *      framebuffer bytes (no hidden state in the visual layer).
 *
 * The input format (the standalone driver parses the same layout
 * libFuzzer feeds as raw bytes): a 2-byte mode selector, then the
 * string length, then the string, then up to four i16 operands
 * for the call's integers. Truncated inputs walk the prefix —
 * a truncated input is still a valid probe (the API must not
 * assume well-formed callers).
 */

#include "planex/fb.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/* ---------------- harness core (driver-agnostic) ---------------- */

static px_font* g_font = NULL;
static int g_checks = 0;

static void harness_init(void) {
    if (!g_font) g_font = px_font_default();
}

/* One input = one round of API calls. Returns 0 when all
 * invariants hold; nonzero is the first failed invariant id. */
static int harness_one(const uint8_t* data, size_t size) {
    harness_init();
    if (!g_font) return 0;  /* no font: nothing to probe */

    /* ---- decode the input layout, walking the prefix ---- */
    size_t pos = 0;
    unsigned mode = data && size > 0 ? data[0] % 5u : 0;
    if (size > pos) pos = 1;

    size_t slen = 0;
    while (pos + 1 + slen < size && slen < 512 && data[1 + slen] != 0)
        slen++;
    /* the string is data[1..1+slen); byte 0 is the mode, the
     * bytes after the NUL are the integer operands */
    const char* str = (const char*)(data ? data + 1 : (const uint8_t*)"");
    pos = 1 + slen;
    if (pos < size) pos++;   /* skip the NUL separator */

    int i16v[4] = {0, 0, 0, 0};
    for (int i = 0; i < 4 && pos + 1 < size + 1; i++) {
        if (pos + 1 >= size + 1) break;
        if (pos < size) {
            i16v[i] = (int16_t)((uint16_t)data[pos] | ((uint16_t)(pos + 1 < size ? data[pos + 1] : 0) << 8));
            pos += 2;
        }
    }

    /* a small framebuffer: OOB writes land inside the allocation
     * zone ASan guards, but the dimensions keep draws meaningful */
    enum { FBW = 96, FBH = 48 };
    px_fb* fb = px_fb_new(FBW, FBH);
    if (!fb) return 0;

    char buf[513];
    size_t cplen = slen < sizeof(buf) - 1 ? slen : sizeof(buf) - 1;
    memcpy(buf, str, cplen);
    buf[cplen] = '\0';
    /* the API is NUL-terminated-string based; the input may
     * contain interior NULs — the copy honors the first one the
     * same way a C caller's strlen would */
    {
        size_t nul = 0;
        while (nul < cplen && buf[nul] != '\0') nul++;
        cplen = nul;
    }

    int rc = 0;
    int x = i16v[0], y = i16v[1];
    uint32_t rgba = 0x800000FFu;  /* some alpha */

    switch (mode) {
    case 0: {  /* px_text_prefix_width: monotone prefix (I3) */
        int prev = px_text_prefix_width(buf, g_font, 0);
        if (prev != 0) rc = 3;
        for (size_t n = 1; !rc && n <= cplen; n++) {
            int w = px_text_prefix_width(buf, g_font, (int)n);
            if (w < prev) rc = 3;   /* widths are non-negative sums */
            prev = w;
        }
        /* I3 monotone in byte_len: width(n) <= width(n+1) */
        for (size_t n = 0; !rc && n + 1 <= cplen; n++) {
            int a = px_text_prefix_width(buf, g_font, (int)n);
            int b = px_text_prefix_width(buf, g_font, (int)(n + 1));
            if (a > b) rc = 3;
        }
        break;
    }
    case 1: {  /* px_draw_caret: clamp consistency (I2) */
        int r_off = px_draw_caret(fb, x, y, buf, g_font, i16v[2], rgba);
        if (r_off < 0 && x >= 0) rc = 2;   /* a caret on-line never goes left of x */
        /* K >= len must equal the len result */
        int r_len = px_draw_caret(fb, x, y, buf, g_font, (int)cplen, rgba);
        int r_over = px_draw_caret(fb, x, y, buf, g_font, (int)cplen + 4096, rgba);
        if (r_len != r_over) rc = 2;
        int r_neg = px_draw_caret(fb, x, y, buf, g_font, -4096, rgba);
        int r_zero = px_draw_caret(fb, x, y, buf, g_font, 0, rgba);
        if (r_neg != r_zero) rc = 2;   /* negative clamps to 0 */
        break;
    }
    case 2: {  /* px_draw_selection: clamp + ordering (I2) */
        int r = px_draw_selection(fb, x, y, buf, g_font,
                                  i16v[2], i16v[3], rgba);
        if (r < 0) rc = 2;
        int r_swap = px_draw_selection(fb, x, y, buf, g_font,
                                       i16v[3], i16v[2], rgba);
        if (r != r_swap) rc = 2;   /* from/to ordering is symmetric */
        int r_over = px_draw_selection(fb, x, y, buf, g_font,
                                       (int)cplen + 4096, (int)cplen + 8192, rgba);
        if (r_over != 0 && cplen == 0) rc = 2;   /* empty string: no run */
        break;
    }
    case 3: {  /* px_draw_preedit: no-crash + determinism (I1/I4) */
        int w1 = px_draw_preedit(fb, x, y, buf, i16v[2], g_font,
                                 rgba, rgba ^ 0x00FF00FFu);
        uint32_t* px1 = NULL;
        size_t fb_bytes = (size_t)FBW * FBH * 4;
        px1 = (uint32_t*)malloc(fb_bytes);
        if (px1) memcpy(px1, px_fb_pixels_mutable(fb), fb_bytes);
        px_fb_free(fb);
        fb = px_fb_new(FBW, FBH);
        if (!fb) { free(px1); break; }
        int w2 = px_draw_preedit(fb, x, y, buf, i16v[2], g_font,
                                 rgba, rgba ^ 0x00FF00FFu);
        if (w1 != w2) { rc = 4; }
        else if (px1) {
            uint32_t* now = px_fb_pixels_mutable(fb);
            if (memcmp(px1, now, fb_bytes) != 0) rc = 4;
        }
        free(px1);
        break;
    }
    default: {  /* mode 4: mixed calls (I1) */
        (void)px_text_prefix_width(buf, g_font, i16v[0]);
        (void)px_draw_caret(fb, x, y, buf, g_font, i16v[2], rgba);
        (void)px_draw_selection(fb, x, y, buf, g_font, i16v[2], i16v[3], rgba);
        (void)px_draw_preedit(fb, x, y, buf, i16v[3], g_font, rgba, rgba);
        break;
    }
    }

    px_fb_free(fb);
    g_checks++;
    return rc;
}

/* ---------------- driver 1: libFuzzer ---------------- */

#ifdef FUZZ_LIBFUZZER
int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    int rc = harness_one(data, size);
    if (rc) {
        fprintf(stderr, "INVARIANT %d FAILED (input of %zu bytes)\n", rc, size);
        /* let the sanitizer report stand; the invariant id is the breadcrumb */
    }
    return rc ? -1 : 0;
}
#endif

/* ---------------- driver 2: standalone (gcc / bounded runs) ----------------
 *
 * Deterministic bounded walk: seeds from argv or a fixed default,
 * iterations bounded (the nightly campaign's budget discipline —
 * an unbounded local run is a hung CI, not a campaign). The PRNG
 * is a splitmix64: no libc rand state, reproducible anywhere.
 * */

#ifndef FUZZ_LIBFUZZER

static uint64_t sm_state;
static uint64_t splitmix64(void) {
    uint64_t z = (sm_state += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

int main(int argc, char** argv) {
    uint64_t seed = argc > 1 ? strtoull(argv[1], NULL, 0) : 0x50616E65ull;  /* "Pane" */
    long iters = argc > 2 ? strtol(argv[2], NULL, 0) : 20000;
    sm_state = seed;

    /* seed corpus: the classes a random walk finds slowly —
     * interior NULs, overlong sequences, truncated multibyte,
     * 4-byte astral, the C0 controls, the mixed-width runs */
    static const char* seeds[] = {
        "",
        "abc",
        "a\xC3\xA9z",
        "\xE4\xBD\xA0\xE5\xA5\xBD",
        "\xF0\x9F\x98\x80",
        "line\x0A\x0Dmix",
        "\xC3",             /* truncated 2-byte */
        "\xE4\xBD",         /* truncated 3-byte */
        "a\xC0" "\x80" "b",  /* overlong */
        "\xED\xA0\x80",     /* CESU surrogate half */
        "\xFF\xFE",
        "combining a\xCC\x81",
        "tab\there",
    };
    enum { NSEEDS = (int)(sizeof(seeds) / sizeof(seeds[0])) };

    long fails = 0;
    long runs = 0;
    for (long i = 0; i < iters; i++) {
        uint8_t input[600];
        /* 2/3 walks mutate a seed, 1/3 are pure random bytes */
        size_t n;
        if ((splitmix64() & 3) != 0) {
            const char* base = seeds[splitmix64() % NSEEDS];
            size_t bl = strlen(base);
            n = 1 /*mode*/ + bl + 1 /*NUL*/ + 8 /*4 x i16*/;
            if (n > sizeof(input)) n = sizeof(input);
            memset(input, 0, n);
            input[0] = (uint8_t)(splitmix64() % 5);
            memcpy(input + 1, base, bl);
            for (int k = 0; k < 4; k++) {
                uint16_t v = (uint16_t)(splitmix64() & 0xFFFF);
                /* stretch: bias toward extremes (offsets far out of
                 * range are the clamp's job; the walk must reach them) */
                switch (splitmix64() % 4) {
                case 0: v = 0; break;
                case 1: v = 0xFFFF; break;
                case 2: v = (uint16_t)(splitmix64() & 0xFF); break;
                default: break;
                }
                size_t o = 1 + bl + 1 + (size_t)k * 2;
                if (o + 1 < n) { input[o] = (uint8_t)(v & 0xFF); input[o + 1] = (uint8_t)(v >> 8); }
            }
        } else {
            n = 8 + (size_t)(splitmix64() % 256);
            for (size_t k = 0; k < n; k++) input[k] = (uint8_t)splitmix64();
        }
        int rc = harness_one(input, n);
        runs++;
        if (rc) {
            fails++;
            fprintf(stderr,
                    "fuzz_edit_visual: INVARIANT %d FAILED at iteration %ld "
                    "(seed %llu, input %zu bytes)\n",
                    rc, i, (unsigned long long)seed, n);
            /* the first failure aborts: a campaign reports its first
             * finding, it does not bury it under later noise */
            return 1;
        }
    }
    printf("fuzz_edit_visual: %ld iterations, %d API checks, all invariants hold "
           "(seed %llu)\n",
           runs, g_checks, (unsigned long long)seed);
    return 0;
}
#endif
