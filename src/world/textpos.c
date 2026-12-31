/* textpos.c — law 5's text positions (ADR-0126): the extended
 * grapheme cluster boundaries of UAX #29, in the kernel.
 *
 * The canonical unit is the UTF-8 byte offset; a position that
 * splits an extended grapheme cluster is INVALID BY LAW — the
 * caret, the selection, the input method's composing region all
 * move by cluster, and the three channels (pixels, semantics,
 * IME) must agree on where the boundaries are. The kernel is the
 * one place that can hold that answer for all three.
 *
 * The property table is GENERATED from the Unicode data
 * (src/world/textpos_table.h; the sources committed at
 * tests/fixtures/ for provenance) and stamped with its version.
 * The boundary rules are UAX #29's GB1–GB999: the emoji-ZWJ rule
 * (GB11) and the flag-pair parity (GB12/13) look BACKWARD through
 * the buffer — the only two rules that do. Invalid bytes degrade
 * honestly: one byte, one cluster, never a stall (the same law the
 * face's decoder obeys).
 *
 * The decode (world__utf8_next) moved here from the face, and the
 * face now calls it here: ONE decoder behind every text surface —
 * the raster's grid and the positions read the same bytes the same
 * way. The positions' half is BOUNDED (a 4-byte NUL-terminated
 * window per decode — the buffer is a length, not a promise of a
 * terminator); the raster's half walks the NUL-terminated text
 * field, as it always has. */

#include "world_internal.h"

#include <string.h>

/* the GCB properties, in the generator's fixed order */
enum {
    GCB_CR = 0, GCB_LF, GCB_CONTROL, GCB_EXTEND, GCB_ZWJ,
    GCB_RI, GCB_PREPEND, GCB_SPACINGMARK,
    GCB_L, GCB_V, GCB_T, GCB_LV, GCB_LVT, GCB_EXTPICT,
    GCB_OTHER = 255
};

/* the InCB values for GB9c (Indic conjuncts), in the generator's
 * fixed order — the ids are the generator's INCB ids */
enum { INCB_CONSONANT = 1, INCB_LINKER = 2, INCB_EXTEND = 3 };

#include "textpos_table.h"

/* the property of one codepoint (binary search; OTHER for
 * anything the table does not carry) */
static unsigned gcb_of(uint32_t cp)
{
    size_t lo = 0, hi = sizeof(k_gcb) / sizeof(k_gcb[0]);
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (cp < k_gcb[mid].lo) hi = mid;
        else if (cp > k_gcb[mid].hi) lo = mid + 1;
        else return k_gcb[mid].p;
    }
    return GCB_OTHER;
}

/* the InCB value of one codepoint (0 when the table carries none) */
static unsigned incb_of(uint32_t cp)
{
    size_t lo = 0, hi = sizeof(k_incb) / sizeof(k_incb[0]);
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (cp < k_incb[mid].lo) hi = mid;
        else if (cp > k_incb[mid].hi) lo = mid + 1;
        else return k_incb[mid].p;
    }
    return 0;
}

/* decode one UTF-8 sequence: the codepoint and its byte width.
 * Invalid or truncated: *width is 1 (the honest degrade) and the
 * return is (uint32_t)-1 — one byte, one cluster, no stall. */
uint32_t world__utf8_next(const unsigned char **pp, size_t *width)
{
    const unsigned char *p = *pp;
    unsigned c = *p;

    if (c < 0x80) {
        *width = 1;
        *pp = p + 1;
        return c;
    }
    if (c >= 0xC2 && c <= 0xDF && (p[1] & 0xC0) == 0x80) {
        *width = 2;
        *pp = p + 2;
        return ((uint32_t)(c & 0x1F) << 6) | (p[1] & 0x3F);
    }
    if (c >= 0xE0 && c <= 0xEF && (p[1] & 0xC0) == 0x80 &&
        (p[2] & 0xC0) == 0x80) {
        uint32_t cp = ((uint32_t)(c & 0x0F) << 12) |
                      ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
        if (cp >= 0x800 && !(cp >= 0xD800 && cp <= 0xDFFF)) {
            *width = 3;
            *pp = p + 3;
            return cp;
        }
    }
    if (c >= 0xF0 && c <= 0xF4 && (p[1] & 0xC0) == 0x80 &&
        (p[2] & 0xC0) == 0x80 && (p[3] & 0xC0) == 0x80) {
        uint32_t cp = ((uint32_t)(c & 0x07) << 18) |
                      ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) |
                      (p[3] & 0x3F);
        if (cp >= 0x10000 && cp <= 0x10FFFF) {
            *width = 4;
            *pp = p + 4;
            return cp;
        }
    }
    *width = 1;
    *pp = p + 1;
    return (uint32_t)-1;
}

/* the bounded decode: the sequence is copied into a NUL-terminated
 * 4-byte window, so the decoder never reads past len — a truncated
 * lead degrades exactly like an invalid one (one byte, width 1).
 * Every decode in this file goes through the window; the raster's
 * NUL-terminated face goes direct. ONE decoder, two entry styles. */
static uint32_t decode_at(const char *s, size_t len, size_t pos,
                          size_t *width)
{
    unsigned char buf[5];
    size_t avail = len - pos;
    const unsigned char *p = buf;
    uint32_t cp;
    size_t w;
    if (avail > 4) avail = 4;
    memcpy(buf, s + pos, avail);
    buf[avail] = 0;
    cp = world__utf8_next(&p, &w);
    if (w > avail) w = 1;
    *width = w;
    return cp;
}

/* the byte offset of the codepoint ENDING at pos (pos a codepoint
 * boundary); walks continuation bytes back; an invalid byte is its
 * own "codepoint" */
static size_t prev_cp_start(const char *s, size_t pos)
{
    size_t i = pos - 1;
    int n = 0;
    while (((unsigned char)s[i] & 0xC0) == 0x80 && i > 0 && n < 3) {
        i--;
        n++;
    }
    return i;
}

/* UAX #29's boundary decision at pos (a codepoint boundary):
 * GB1/GB2 (the ends) then the pair rules with the two lookback
 * rules (GB11 emoji, GB12/13 flags) */
static int gcb_boundary(const char *s, size_t len, size_t pos)
{
    size_t pprev;
    uint32_t before, after;
    unsigned p1, p2;
    size_t w;

    if (pos == 0 || pos >= len) return 1;   /* GB1, GB2 */
    if (((unsigned char)s[pos] & 0xC0) == 0x80) return 0;
    /* a position that splits a codepoint splits every cluster */

    pprev = prev_cp_start(s, pos);
    before = decode_at(s, len, pprev, &w);
    p1 = gcb_of(before);
    after = decode_at(s, len, pos, &w);
    p2 = gcb_of(after);

    if (p1 == GCB_CR && p2 == GCB_LF) return 0;          /* GB3 */
    if (p1 == GCB_CONTROL || p1 == GCB_CR || p1 == GCB_LF)
        return 1;                                          /* GB4 */
    if (p2 == GCB_CONTROL || p2 == GCB_CR || p2 == GCB_LF)
        return 1;                                          /* GB5 */
    if (p1 == GCB_L &&
        (p2 == GCB_L || p2 == GCB_V || p2 == GCB_LV || p2 == GCB_LVT))
        return 0;                                          /* GB6 */
    if ((p1 == GCB_LV || p1 == GCB_V) &&
        (p2 == GCB_V || p2 == GCB_T))
        return 0;                                          /* GB7 */
    if ((p1 == GCB_LVT || p1 == GCB_T) && p2 == GCB_T)
        return 0;                                          /* GB8 */
    if (p2 == GCB_EXTEND || p2 == GCB_ZWJ) return 0;       /* GB9 */
    if (p2 == GCB_SPACINGMARK) return 0;                   /* GB9a */
    if (p1 == GCB_PREPEND) return 0;                       /* GB9b */
    if (incb_of(after) == INCB_CONSONANT) {                /* GB9c */
        /* the aksara conjunct: InCB=Consonant (Extend|Linker)*
         * Linker (Extend|Linker)* × InCB=Consonant — one
         * contiguous Extend/Linker run containing a Linker,
         * preceded by a Consonant (UAX #29's own regex, walked
         * backward the way GB11 and GB12/13 are) */
        size_t q = pprev;
        int saw_linker = 0, stopped_at = 0;
        size_t w2;
        for (;;) {
            uint32_t cp = decode_at(s, len, q, &w2);
            unsigned ic = incb_of(cp);
            if (ic != INCB_EXTEND && ic != INCB_LINKER) {
                stopped_at = 1;
                break;
            }
            if (ic == INCB_LINKER) saw_linker = 1;
            if (q == 0) break;
            q = prev_cp_start(s, q);
        }
        if (saw_linker && stopped_at) {
            uint32_t cp = decode_at(s, len, q, &w2);
            if (incb_of(cp) == INCB_CONSONANT) return 0;
        }
    }
    if (p1 == GCB_ZWJ && p2 == GCB_EXTPICT) {              /* GB11 */
        /* the lookback: ExtPict Extend* immediately before the
         * ZWJ joins the pair (an emoji ZWJ sequence) */
        size_t q = pprev;
        while (q > 0) {
            size_t q0 = prev_cp_start(s, q);
            uint32_t cp;
            size_t w;
            if (q0 == q) break;   /* a one-byte loop guard */
            cp = decode_at(s, len, q0, &w);
            if (gcb_of(cp) == GCB_EXTEND) { q = q0; continue; }
            if (gcb_of(cp) == GCB_EXTPICT) return 0;
            break;
        }
    }
    if (p1 == GCB_RI && p2 == GCB_RI) {                    /* GB12/13 */
        /* the lookback: an odd run of flags ending at p1 keeps
         * the pair whole (a flag is TWO indicators) */
        size_t q = pprev;
        int nri = 1;
        while (q > 0) {
            size_t q0 = prev_cp_start(s, q);
            uint32_t cp;
            size_t w;
            if (q0 == q) break;
            cp = decode_at(s, len, q0, &w);
            if (gcb_of(cp) != GCB_RI) break;
            nri++;
            q = q0;
        }
        if (nri % 2 == 1) return 0;
    }
    return 1;                                               /* GB999 */
}

bool world_text_is_boundary(const char *utf8, size_t len, size_t pos)
{
    if (!utf8 || pos > len) return false;
    return gcb_boundary(utf8, len, pos) != 0;
}

size_t world_text_cluster_next(const char *utf8, size_t len, size_t pos)
{
    size_t w;
    if (!utf8 || pos >= len) return len ? len : 0;
    while (pos < len) {
        size_t q;
        decode_at(utf8, len, pos, &w);
        q = pos + w;
        if (q >= len) return len;
        if (gcb_boundary(utf8, len, q)) return q;
        pos = q;
    }
    return len;
}

size_t world_text_cluster_prev(const char *utf8, size_t len, size_t pos)
{
    if (!utf8 || pos == 0) return 0;
    if (pos > len) pos = len;
    {
        size_t q = pos;
        while (q > 0) {
            size_t p = prev_cp_start(utf8, q);
            if (p == 0) return 0;
            if (gcb_boundary(utf8, len, p)) return p;
            q = p;
        }
    }
    return 0;
}

const char *world_text_unicode_version(void)
{
    return WORLD_GCB_VERSION;
}
