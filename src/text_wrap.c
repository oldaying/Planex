/*
 * text_wrap.c — v0.10 (ADR-0072) the line-breaking surface:
 * px_text_measure + px_text_wrap — UAX #14's LINE BREAK property
 * classes collapsed to the practical subset (the "lite" ladder):
 *
 *   break-after (soft):  SPACE (class BA family — ASCII space + the
 *                        CJK spaces U+3000/U+30FB), Hyphen-minus,
 *                        and every Han/Hangul/Kana ideograph (the ID
 *                        class — CJK breaks after ANY glyph).
 *   break-before (soft): only the closing pair family: ) ] } 」』〕
 *                        。、，！？） — never split BEFORE a closer.
 *   never-break (both):  opening brackets 「『（ and the combining
 *                        marks — the glue rule.
 *   hard break:          '\n' forces a line end (the CR/LF class).
 *   glue:                 '\r' is stripped (the classic pair).
 *
 * The measure side: walk the UTF-8 string, ask px_fb_draw_text_utf8's
 * advance per codepoint (font-ttf's cached glyph advances — the same
 * measurement the draw path uses, so WRAP and DRAW never disagree).
 * count mode: the same walk WITHOUT drawing (the caller measuring
 * for allocation passes NULL fb — the measure-only contract).
 *
 * Spec basis: Unicode UAX #14 (the line-breaking algorithm) — the
 * property classes referenced per rule above; the deliberate subset
 * (no UAX#14 tailoring, no CSS hyphenation, no justified breaking —
 * the registered residuals, see ADR-0072).
 */
#include "planex/fb.h"

#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>

/* ============================================================
 * UAX #14-lite classification (per codepoint)
 * ============================================================ */

typedef enum {
    PX_LB_BREAK_AFTER = 0,   /* soft break opportunity AFTER (space, ID) */
    PX_LB_BREAK_BEFORE,      /* soft break opportunity BEFORE (closer) */
    PX_LB_GLUE,              /* never break on either side of these
                                * pairs (openers stick to the next,
                                * combining marks to the previous) */
    PX_LB_HARD,              /* '\n': the hard break */
    PX_LB_NEVER,             /* no opportunity here (ordinary text) */
} px_lb_class;

static px_lb_class lb_classify(uint32_t cp) {
    if (cp == '\n') return PX_LB_HARD;
    if (cp == '\r') return PX_LB_GLUE;        /* stripped with the CR pair */
    if (cp == ' '  || cp == 0x3000 || cp == 0x30FB)   /* space + CJK spaces */
        return PX_LB_BREAK_AFTER;
    if (cp == '-')  return PX_LB_BREAK_AFTER;   /* Hyphen-minus: the classic */
    if (cp == 0x2010 || cp == 0x2011) return PX_LB_BREAK_AFTER; /* hyphen/bhs */
    if (cp >= 0x0300 && cp <= 0x036F) return PX_LB_GLUE; /* combining marks */
    /* Han (4E00-9FFF, 3400-4DBF, F900-FAFF) + compat: break after any. */
    if ((cp >= 0x4E00 && cp <= 0x9FFF) || (cp >= 0x3400 && cp <= 0x4DBF) ||
        (cp >= 0xF900 && cp <= 0xFAFF) || (cp >= 0x20000 && cp <= 0x2FA1F))
        return PX_LB_BREAK_AFTER;
    /* Hiragana/Katakana: break after (the CJ tailoring says CJ too, but
     * the safer default for dense text is ID). */
    if ((cp >= 0x3040 && cp <= 0x309F) || (cp >= 0x30A0 && cp <= 0x30FF))
        return PX_LB_BREAK_AFTER;
    /* Hangul syllables + Jamo: break after. */
    if (cp >= 0xAC00 && cp <= 0xD7AF) return PX_LB_BREAK_AFTER;
    /* Closers: break BEFORE these, never after content onto them. */
    if (cp == ')' || cp == ']' || cp == '}' || cp == 0x3009 /* 」 */ ||
        cp == 0x300D /* 』 */ || cp == 0x300F /* 〕 */ ||
        cp == 0x3002 /* 。 */ || cp == 0x3001 /* 、 */ ||
        cp == 0xFF0C /* ， */ || cp == 0xFF01 /* ！ */ || cp == 0xFF1F /* ？ */)
        return PX_LB_BREAK_BEFORE;
    /* Openers: glue to what follows. */
    if (cp == '(' || cp == '[' || cp == '{' || cp == 0x300C /* 「 */ ||
        cp == 0x300E /* 『 */ || cp == 0x3008 /* 〈 */)
        return PX_LB_GLUE;
    return PX_LB_NEVER;
}

/* ============================================================
 * The measure walk (shared by measure + wrap + draw-wrapped)
 * ============================================================ */

/* A line-break opportunity record: byte offset AFTER the char that
 * ends the run, width up to and including that char. */
typedef struct {
    int byte_off;
    int width;
} px_break_opp;

/* utf8_next duplicated locally (font_ttf.c's is file-local — the
 * same decoder, the repo's repeated-helper norm). */
static uint32_t tw_utf8_next(const char** p) {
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
    *p += 1; return 0xFFFFFFFF;   /* invalid byte: skip */
}

/* One advance query: draw onto a 1-tall dummy? No — font_ttf exposes
 * the draw-with-return; the CLEAN measure is draw into a 1x1 fb is
 * wasteful; instead we call the glyph advance directly through the
 * public draw path on a hidden 1x1 fb? Simpler and honest: use
 * px_fb_draw_glyph_utf8 on a 1x1 fb (clipped = zero raster work,
 * advance still returned — the measure contract rides the draw's
 * return value, so the two can never disagree). */
typedef struct {
    px_fb*     dummy;          /* the 1x1 clip target (never drawn to) */
    px_font*   font;
} tw_measure_ctx;

static int tw_advance(tw_measure_ctx* ctx, uint32_t cp) {
    return px_fb_draw_glyph_utf8(ctx->dummy, 0, 0, cp, ctx->font, 0);
}

/* ============================================================
 * px_text_measure — width of one line (no wrap): plain UTF-8 walk.
 * ============================================================ */

int px_text_measure(const char* utf8_str, px_font* font) {
    if (!utf8_str || !font) return 0;
    px_fb* dummy = px_fb_new(1, 1);
    if (!dummy) return 0;
    tw_measure_ctx ctx = { dummy, font };
    int w = 0;
    const char* p = utf8_str;
    while (*p) {
        const char* before = p;
        uint32_t cp = tw_utf8_next(&p);
        if (cp == 0xFFFFFFFF) continue;
        if (cp == '\n' || cp == '\r') continue;   /* line controls: no width */
        w += tw_advance(&ctx, cp);
        (void)before;
    }
    px_fb_free(dummy);
    return w;
}

/* ============================================================
 * px_text_wrap — the core: produce line records into caller arrays.
 * Returns the line count (always >= 1 for non-NULL input; 0 only on
 * NULL args). The two output modes:
 *   lines/line_counts given   → full mode (byte spans + widths)
 *   both NULL                 → COUNT mode: return just how many lines
 *                               wrap_max_width implies (allocation
 *                               planning without arrays — the same
 *                               walk, no writes).
 * ============================================================ */


/* ============================================================
 * v0.10.1 (ADR-0079): cluster-start gating for soft breaks.
 * On the full rung, px_text_cluster_starts (font_shaping.c) reports
 * the TRUE shaping-cluster boundaries; a soft break must land on
 * one. The gate is per-call (the string is the walk's own), a
 * sorted list + binary search; degradation (bitmap font, no HB,
 * memoize lost) keeps the codepoint rule — the documented degrade,
 * identical behavior to the pre-ADR wrap on those rungs.
 * ============================================================ */
static int  g_cs_list[256];   /* sorted cluster starts */
static int  g_cs_n = -1;      /* -1 = gate not built; 0 = built empty */

static void build_cluster_gate(const char* utf8_str, px_font* font) {
    extern int px_text_cluster_starts(const char*, px_font*, int*, int);
    g_cs_n = -1;
    if (!utf8_str || !font) return;
    int n = px_text_cluster_starts(utf8_str, font, g_cs_list, 256);
    if (n < 0) return;              /* degraded: gate off (g_cs_n stays -1) */
    g_cs_n = n;
    /* the map is monotone by construction (walk order); sort defensively */
    for (int i = 1; i < g_cs_n; i++) {
        int v = g_cs_list[i], j = i - 1;
        while (j >= 0 && g_cs_list[j] > v) { g_cs_list[j+1] = g_cs_list[j]; j--;        }
        g_cs_list[j+1] = v;
    }
}

static bool is_cluster_start(int byte_off) {
    if (g_cs_n < 0) return true;    /* gate off: the codepoint rule alone */
    int lo = 0, hi = g_cs_n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (g_cs_list[mid] == byte_off) return true;
        if (g_cs_list[mid] < byte_off) lo = mid + 1; else hi = mid - 1;
    }
    return false;
}

int px_text_wrap(const char* utf8_str, px_font* font, int wrap_max_width,
                 int* line_offsets, int* line_byte_lens, int* line_widths,
                 int max_lines) {
    if (!utf8_str || !font || wrap_max_width <= 0) return 0;
    const bool full = (line_offsets != NULL && line_byte_lens != NULL);
    if (full && max_lines < 1) return 0;

    px_fb* dummy = px_fb_new(1, 1);
    if (!dummy) return 0;
    tw_measure_ctx ctx = { dummy, font };
    build_cluster_gate(utf8_str, font);   /* v0.10.1 (ADR-0079): full-rung cluster gate */

    /* Pass structure: single pass, break-opportunity bookkeeping.
     *   line_start   : byte offset of current line's first char
     *   last_opp     : the last soft opportunity seen (byte after the
     *                  breakable char, width at that point)
     *   w            : current line width
     * Lines end at: '\n' (hard, width committed as-is), or the first
     * moment w > wrap_max where we fall back to last_opp (or split
     * hard at the current char if NO opportunity yet — the
     * overlong-word rule: one char per line minimum, never infinite
     * loop). Trailing space at a break is EXCLUDED from the line's
     * span (the strip rule) but its width counted in the walk. */
    const char* p = utf8_str;
    int line_start = 0;
    int w = 0;
    int n_lines = 0;
    int last_opp_off = -1;

    int prev_class_is_opener = 0;   /* glue: opener sticks to next char */

    /* walk_w[i]: cumulative width of the first i bytes (strlen+1 slots;
     * walk_w[0]=0). TW_NEWLINE reads span widths from here — the same
     * single-source walk, recorded per byte as we pass it. */
    const int slen = (int)strlen(utf8_str);
    int* walk_w = (int*)calloc((size_t)slen + 1, sizeof(int));
    if (!walk_w) { px_fb_free(dummy); return 0; }

#define TW_NEWLINE(end_off, width, hard) do {                                   \
    if (full && n_lines < max_lines) {                                          \
        int span_start = line_start;                                            \
        int span_end = (end_off);                                               \
        /* strip trailing spaces/CR from the span; the width is then \
         * RE-MEASURED from the walk table, not decremented by a magic \
         * per-space 4px (DejaVu's space is 5px — the W2 leg's 1px/line \
         * drift, caught by the CI font difference; Noto's 4px passed it \
         * by luck). walk_w[i] = walk width up to byte i (cumulative); the \
         * table is maintained by the main walk below. */ \
        while (span_end > span_start) {                                         \
            unsigned char b = (unsigned char)utf8_str[span_end - 1];            \
            if (b == ' ' || b == '\r') span_end--;                              \
            else break;                                                         \
        }                                                                       \
        int span_w = (span_end > span_start) ? walk_w[span_end]                 \
                        - walk_w[span_start] : 0;                               \
        line_offsets[n_lines] = span_start;                                     \
        line_byte_lens[n_lines] = span_end - span_start;                        \
        if (line_widths) line_widths[n_lines] = span_w;                         \
    }                                                                           \
    n_lines++;                                                                 \
    line_start = (end_off);                                                     \
    w = 0;                                                                      \
    last_opp_off = -1;                                                            \
    (void)(hard); (void)(width);   /* width superseded by the walk table */     \
} while (0)

    while (*p) {
        const char* char_start = p;
        uint32_t cp = tw_utf8_next(&p);
        if (cp == 0xFFFFFFFF) continue;   /* invalid byte: no width, no class */
        if (cp == '\r') continue;         /* CR stripped; \n handled below */

        if (cp == '\n') {
            /* hard break: commit the line BEFORE the \n byte. */
            TW_NEWLINE((int)(char_start - utf8_str), w, true);
            continue;
        }

        int adv = tw_advance(&ctx, cp);
        px_lb_class cls = lb_classify(cp);

        /* The width test happens BEFORE adding this char: if the line
         * already fits and this char would overflow, break first. */
        if (w > 0 && w + adv > wrap_max_width) {
            if (last_opp_off >= 0 && last_opp_off > line_start) {
                /* break AT the last opportunity */
                TW_NEWLINE(last_opp_off, 0, false);
                /* re-walk from the NEW line start (the opportunity
                 * point) — NOT from the trigger char: the chars
                 * between the opp and the trigger belong to the
                 * NEXT line, and re-walking from the trigger would
                 * skip them (the exact bug the span-rewidth check
                 * caught: lines 2+ measured 4 chars short). */
                p = utf8_str + line_start;
                continue;
            } else {
                /* no opportunity: hard split before this char (the
                 * overlong-word rule — progress guaranteed) */
                TW_NEWLINE((int)(char_start - utf8_str), w, false);
                p = char_start;
                continue;
            }
        }

        w += adv;
        /* String-absolute cumulative, SELF-CONTAINED per char: width up
         * to THIS char's end = width up to the previous char's end
         * (== this char's start slot) + this advance. Idempotent under
         * the re-walk after a break (same inputs -> same output); a
         * running accumulator would double-count re-walked chars. */
        walk_w[(int)(p - utf8_str)] = walk_w[(int)(char_start - utf8_str)] + adv;

        /* record the opportunity for THIS char (break after it).
         * v0.10.1 (ADR-0079): a soft opportunity is valid only on a
         * TRUE cluster start (the hit-cache map's boundary list) —
         * a ligature-internal or combining-internal position is not
         * a legal break on the full rung. The gate degrades to the
         * grapheme rule when the map is unavailable. */
        if (cls == PX_LB_BREAK_AFTER) {
            if (is_cluster_start((int)(p - utf8_str))) {
                last_opp_off = (int)(p - utf8_str);
            }
        } else if (cls == PX_LB_BREAK_BEFORE && (int)(char_start - utf8_str) > line_start) {
            /* break opportunity BEFORE this char: equivalent to an
             * opportunity after the PREVIOUS char. */
            if (is_cluster_start((int)(char_start - utf8_str))) {
                last_opp_off = (int)(char_start - utf8_str);
            }
        }
        /* GLUE (openers, combining): no new opportunity (sticks). */
        prev_class_is_opener = 0; (void)prev_class_is_opener;
    }

    /* final line (no trailing \n case) */
    if (line_start < (int)strlen(utf8_str) || n_lines == 0) {
        TW_NEWLINE((int)strlen(utf8_str), w, false);
    }
    if (line_start == (int)strlen(utf8_str) && n_lines == 0) {
        /* empty string: one empty line, the caller's contract */
        if (full && n_lines < max_lines) {
            line_offsets[0] = 0; line_byte_lens[0] = 0;
            if (line_widths) line_widths[0] = 0;
        }
        n_lines = 1;
    }

    free(walk_w);
    px_fb_free(dummy);
    return n_lines;
}

/* ============================================================
 * px_text_wrap_draw — the composite: wrap + draw each line.
 * Returns the number of lines drawn (0 on bad args).
 * ============================================================ */

int px_text_wrap_draw(px_fb* fb, int x, int y, const char* utf8_str,
                      px_font* font, uint32_t fg_rgba, int wrap_max_width) {
    if (!fb || !utf8_str || !font || wrap_max_width <= 0) return 0;

    int n = px_text_wrap(utf8_str, font, wrap_max_width, NULL, NULL, NULL, 0);
    if (n <= 0) return 0;

    /* calloc (not malloc): the analyzer cannot bound px_text_wrap's
     * write extent into a caller-allocated buffer, so malloc'd slots
     * read as uninitialized and the clamp chain below is abandoned
     * (clang-analyzer-security.ArrayBound at the memcpy). Zeroed
     * slots give the clamps a provable starting domain: 0 -> [0,total]. */
    int* offs = (int*)calloc((size_t)n, sizeof(int));
    int* lens = (int*)calloc((size_t)n, sizeof(int));
    if (!offs || !lens) { free(offs); free(lens); return 0; }

    n = px_text_wrap(utf8_str, font, wrap_max_width, offs, lens, NULL, n);
    int lh = px_font_line_height(font);
    if (lh <= 0) lh = 16;
    int drawn = 0;
    /* The span invariant (px_text_wrap's TW_NEWLINE contract):
     * 0 <= offs[i] and offs[i]+lens[i] <= strlen — the analyzer cannot
     * see it across the call, so clamp explicitly (defensive; the
     * clamp legs in the suite prove it never fires on real wraps). */
    const int total = (int)strlen(utf8_str);
    for (int i = 0; i < n; i++) {
        /* Local scalars, clamped once: the analyzer tracks scalar
         * domains reliably; array-element domains it abandons across
         * the px_text_wrap call boundary (three CI rounds of
         * ArrayBound taught this). o/l are SSA-clean by the memcpy. */
        int o = offs[i];
        int l = lens[i];
        if (o < 0) o = 0;
        if (l < 0) l = 0;
        if (o > total) o = total;
        if (o + l > total) l = total - o;
        if (l <= 0) { drawn++; continue; }   /* empty line: advance only */
        char* buf = (char*)malloc((size_t)l + 1);
        if (!buf) continue;
        memcpy(buf, utf8_str + o, (size_t)l);
        buf[l] = 0;
        px_fb_draw_text_utf8(fb, x, y + i * lh, buf, font, fg_rgba);
        free(buf);
        drawn++;
    }
    free(offs); free(lens);
    return drawn;
}

/* ============================================================
 * px_text_hit (v0.10, ADR-0073) — the edit surface's companion:
 * pixel x → byte offset into the line's UTF-8.
 *
 * The walk: accumulate advances left-to-right; the FIRST char whose
 * cumulative end >= x is the hit (the caret goes before it — offset
 * of its first byte). The half-way tie: when x falls exactly on a
 * char boundary the NEXT char wins (>=). x right of everything →
 * strlen (past-the-end). LTR contract (bidi runs need the shaping
 * layer's cluster map — the registered residual).
 * ============================================================ */

int px_text_hit(const char* utf8_str, px_font* font, int x) {
    if (!utf8_str || !font || x < 0) return 0;
    if (x == 0) return 0;

    px_fb* dummy = px_fb_new(1, 1);
    if (!dummy) return 0;
    tw_measure_ctx ctx = { dummy, font };

    int w = 0;
    const char* p = utf8_str;
    while (*p) {
        const char* char_start = p;
        uint32_t cp = tw_utf8_next(&p);
        if (cp == 0xFFFFFFFF) continue;
        if (cp == '\n' || cp == '\r') continue;   /* controls: no width */
        int adv = tw_advance(&ctx, cp);
        w += adv;
        if (w > x) {
            /* strictly-greater: a boundary x (== cumulative width of
             * chars 0..i) belongs to the NEXT char — the caret goes
             * before it (the boundary-to-next rule; >= would return
             * the PREVIOUS char on exact boundaries — the off-by-one
             * the H6 leg caught). */
            px_fb_free(dummy);
            return (int)(char_start - utf8_str);
        }
    }
    px_fb_free(dummy);
    return (int)strlen(utf8_str);   /* past-the-end caret */
}
