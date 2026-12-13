/*
 * font_shaping.c — v0.10 (ADR-0070) the shaped-text surface:
 * px_fb_draw_text_shaped = FriBidi (UAX #9 reorder) + HarfBuzz
 * (complex-script shaping) + FreeType (rasterize by glyph id).
 *
 * The optional-dependency contract (the FreeType precedent):
 *   - PLANEX_HAVE_HB absent  → no HarfBuzz  → shaping degrades to
 *     the codepoint walk (nominal advances, logical order).
 *   - PLANEX_HAVE_FRIBIDI absent → no bidi reorder (LTR assumption).
 * Rendering is never deferred, only simplified (the degrade rule).
 *
 * Spec bases: HarfBuzz API (harfbuzz.github.io, the hb-shape
 * buffer/font pipeline); GNU FriBidi (fribidi.h — fribidi_log2vis,
 * the fribidi_semver); Unicode UAX #9 (the bidi algorithm FriBidi
 * implements) + UAX #14 (cluster boundaries HarfBuzz consumes).
 */
#include "planex/fb.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

#ifdef PLANEX_HAVE_FREETYPE
#include <ft2build.h>
#include FT_FREETYPE_H
#endif

#ifdef PLANEX_HAVE_HB
#include <hb.h>
#include <hb-ft.h>
#endif

#ifdef PLANEX_HAVE_FRIBIDI
#include <fribidi/fribidi.h>
#endif

/* The rasterize-by-id path: font_ttf.c owns the glyph cache keyed by
 * codepoint; shaped output is glyph IDS, so this file rasterizes
 * directly through FreeType (its own tiny cache: id → bitmap). The
 * draw path reuses fb.c's blend via the same alpha-blit loop the
 * codepoint path uses — kept local to avoid reaching into font_ttf's
 * private cache. */
#if defined(PLANEX_HAVE_FREETYPE) && defined(PLANEX_HAVE_HB)

/* Small direct-mapped glyph bitmap cache (id & 0xFF) — the
 * rasterize cost dominates shaping; 256 slots covers working sets. */
#define SHAPED_CACHE_SIZE 256
typedef struct {
    uint32_t key;          /* glyph id; 0 = empty (id 0 = .notdef is
                              rasterized on demand each time — rare) */
    int      w, h;
    int      left, top;    /* bearing */
    int      advance;      /* 26.6 fixed → int px */
    unsigned char* bits;   /* 8-bit alpha, w*h */
} shaped_glyph;

/* Per (font,face) cache table: font's unused-for-now slot — simplest
 * correct: one static table per call? No — caches must persist. The
 * font struct is opaque to us; px_font carries no shaped cache, so
 * the cache lives in a file-static registry keyed by face pointer. */
#define SHAPED_TABLES 16
typedef struct {
    FT_Face          face;
    shaped_glyph     slots[SHAPED_CACHE_SIZE];
} shaped_table;

static shaped_table  g_shaped_tables[SHAPED_TABLES];
static int           g_shaped_tables_used = 0;

/* ============================================================
 * v0.10.1 (ADR-0077): the SHAPE cache — the successor surface
 * ADR-0070 registered (Known issue #1: a full HB shape per draw).
 * A line is shaped once; the glyph-stream RESULT is cached keyed by
 * (face, string, size). Direct-mapped like the glyph cache: 32
 * lines per face, LRU-of-one (a collision evicts — the honest
 * degrade, cost not failure; a real editor loop's working set is
 * far smaller than 32 live lines).
 * ============================================================ */
#define SHAPE_CACHE_LINES 32
typedef struct {
    uint32_t gid;
    int      x_off, y_off;    /* 26.6 → px */
    int      adv;
} shape_glyph_rec;   /* the minimum the draw walk needs, one per glyph */

typedef struct {
    const char*  text;      /* owned copy, NUL-terminated; NULL = empty slot */
    int          n_glyphs;  /* glyph count in the stream */
    int          total_adv; /* summed x-advance (px) — draw's return width */
    /* v0.10.1 (ADR-0078): the hit back-map, co-cached with the stream
     * — per-glyph: the LOGICAL byte offset the hit should return when
     * x lands inside this glyph's advance, plus the advance itself.
     * Draw stores {gid,x_off,y_off,adv}; hit stores {adv, off}. The
     * two views share the slot because they share the shape that
     * produced them. -1 off = the entry carries no back-map yet. */
    int* hit_off;   /* [n_glyphs] logical byte offsets, or NULL */
    int* hit_adv;   /* [n_glyphs] visual advances, or NULL */
} shape_line;

typedef struct {
    FT_Face      face;
    shape_line   lines[SHAPE_CACHE_LINES];
    shape_glyph_rec* shadow[SHAPE_CACHE_LINES];  /* the rec stream per slot */
} shape_table;

static shape_table  g_shape_tables[SHAPED_TABLES];
static int          g_shape_tables_used = 0;

static shape_table* shape_table_for(FT_Face face) {
    for (int i = 0; i < g_shape_tables_used; i++)
        if (g_shape_tables[i].face == face) return &g_shape_tables[i];
    if (g_shape_tables_used < SHAPED_TABLES) {
        shape_table* t = &g_shape_tables[g_shape_tables_used++];
        t->face = face;
        memset(t->lines, 0, sizeof(t->lines));
        return t;
    }
    return NULL;   /* >16 faces: uncached shaping, the honest degrade */
}

/* One cached line: lookup by (face, text). Hits return the rec
 * stream from the table's shadow array; the (slot + 1) pointer
 * arithmetic in an earlier draft was wrong (the stream is a separate
 * allocation — see shape_store). */
static shape_glyph_rec* shape_lookup(FT_Face face, const char* text,
                                     int* out_n, int* out_w) {
    shape_table* t = shape_table_for(face);
    if (!t) return NULL;
    unsigned h = 0;
    for (const char* q = text; *q; q++) h = h * 31u + (unsigned char)*q;
    shape_line* slot = &t->lines[h % SHAPE_CACHE_LINES];
    if (slot->text && strcmp(slot->text, text) == 0) {
        *out_n = slot->n_glyphs;
        *out_w = slot->total_adv;
        return t->shadow[h % SHAPE_CACHE_LINES];
    }
    return NULL;
}

static void shape_store(FT_Face face, const char* text,
                        const shape_glyph_rec* recs, int n, int w) {
    shape_table* t = shape_table_for(face);
    if (!t || n <= 0) return;
    unsigned h = 0;
    for (const char* q = text; *q; q++) h = h * 31u + (unsigned char)*q;
    shape_line* slot = &t->lines[h % SHAPE_CACHE_LINES];
    /* evict the previous occupant (collision included) — text, rec
     * stream, and the hit back-map arrays are all owned by the slot. */
    free((void*)slot->text);
    free(t->shadow[h % SHAPE_CACHE_LINES]);
    t->shadow[h % SHAPE_CACHE_LINES] = NULL;
    free(slot->hit_off); slot->hit_off = NULL;
    free(slot->hit_adv); slot->hit_adv = NULL;
    char* text_copy = (char*)malloc(strlen(text) + 1);
    shape_glyph_rec* recs_copy = (shape_glyph_rec*)malloc(sizeof(shape_glyph_rec) * (size_t)n);
    if (!text_copy || !recs_copy) { free(text_copy); free(recs_copy); return; }
    strcpy(text_copy, text);
    memcpy(recs_copy, recs, sizeof(shape_glyph_rec) * (size_t)n);
    slot->text = text_copy;
    slot->n_glyphs = n;
    slot->total_adv = w;
    t->shadow[h % SHAPE_CACHE_LINES] = recs_copy;
}

/* v0.10.1 (ADR-0078): attach a hit back-map to an already-stored line.
 * Called by the hit path right after its first shape; later hits on
 * the same line replay the map. Silently no-ops when the line is not
 * in the cache (store raced/evicted) — the hit path's answer is
 * correct either way; only the memoization is lost. */
static void shape_store_hitmap(FT_Face face, const char* text,
                               const int* offs, const int* advs, int n) {
    shape_table* t = shape_table_for(face);
    if (!t || !offs || !advs || n <= 0) return;
    unsigned h = 0;
    for (const char* q = text; *q; q++) h = h * 31u + (unsigned char)*q;
    shape_line* slot = &t->lines[h % SHAPE_CACHE_LINES];
    if (!slot->text || strcmp(slot->text, text) != 0) {
        /* not ours: a cold hit (no draw ever stored this line). The
         * map is still valid — it was built by THIS walk. Create the
         * slot's text so lookup (hit or cluster query) finds it; the
         * draw stream stays absent until a draw stores it. */
        free((void*)slot->text);
        free(t->shadow[h % SHAPE_CACHE_LINES]);
        t->shadow[h % SHAPE_CACHE_LINES] = NULL;
        free(slot->hit_off); slot->hit_off = NULL;
        free(slot->hit_adv); slot->hit_adv = NULL;
        char* copy = (char*)malloc(strlen(text) + 1);
        if (!copy) return;
        strcpy(copy, text);
        slot->text = copy;
        slot->n_glyphs = n;
        slot->total_adv = 0;   /* unknown until a draw stores the stream */
    }
    free(slot->hit_off); free(slot->hit_adv);
    int* o = (int*)malloc(sizeof(int) * (size_t)n);
    int* a = (int*)malloc(sizeof(int) * (size_t)n);
    if (!o || !a) { free(o); free(a); return; }
    memcpy(o, offs, sizeof(int) * (size_t)n);
    memcpy(a, advs, sizeof(int) * (size_t)n);
    slot->hit_off = o;
    slot->hit_adv = a;
}

static shaped_table* table_for(FT_Face face) {
    for (int i = 0; i < g_shaped_tables_used; i++)
        if (g_shaped_tables[i].face == face) return &g_shaped_tables[i];
    if (g_shaped_tables_used < SHAPED_TABLES) {
        shaped_table* t = &g_shaped_tables[g_shaped_tables_used++];
        t->face = face;
        memset(t->slots, 0, sizeof(t->slots));
        return t;
    }
    /* overflow (fonts > 16 faces): fall back to no-cache slot-less
     * rasterize — the honest degrade, cost not failure. */
    return NULL;
}

/* Face selection: the primary face, or the first fallback that
 * contains the glyph id. Shaping happened against ONE face's font —
 * HarfBuzz shaped with the primary; fallbacks are the codepoint
 * path's mechanism and do not participate here (documented). */
static FT_Face shaped_face_of(px_font* font) {
    /* px_font's fields are internal to font_ttf.c; but the struct is
     * defined in that file — we need access. The clean way within
     * this codebase's conventions: font_ttf.c exposes the accessor
     * (see px_font_primary_face below, extern'd here). */
    extern FT_Face px_font_primary_face(px_font* font);
    return px_font_primary_face(font);
}

/* Rasterize (or fetch cached) one glyph id into a bitmap. */
static shaped_glyph* get_shaped_glyph(FT_Face face, uint32_t gid) {
    shaped_table* t = table_for(face);
    if (t) {
        shaped_glyph* slot = &t->slots[gid & (SHAPED_CACHE_SIZE - 1)];
        if (slot->key == gid) return slot;
        if (slot->bits) { free(slot->bits); slot->bits = NULL; }
    } else {
        return NULL;   /* table overflow — caller rasterizes uncached */
    }
    shaped_glyph* slot = &t->slots[gid & (SHAPED_CACHE_SIZE - 1)];
    if (FT_Load_Glyph(face, (FT_UInt)gid, FT_LOAD_RENDER) != 0) {
        slot->key = 0; slot->bits = NULL; slot->w = slot->h = 0;
        return NULL;
    }
    FT_GlyphSlot g = face->glyph;
    FT_Bitmap*   b = &g->bitmap;
    slot->key = gid;
    slot->w = (int)b->width;
    slot->h = (int)b->rows;
    slot->left = g->bitmap_left;
    slot->top  = g->bitmap_top;
    slot->advance = (g->advance.x + 32) >> 6;   /* 26.6 → px, round */
    if (b->pixel_mode == FT_PIXEL_MODE_MONO) {
        /* expand 1bpp → 8bpp (the blit loop expects 8-bit alpha) */
        size_t n = (size_t)slot->w * slot->h;
        slot->bits = (unsigned char*)calloc(n ? n : 1, 1);
        if (slot->bits) {
            for (int row = 0; row < slot->h; row++) {
                const unsigned char* src = b->buffer + (size_t)row * b->pitch;
                for (int col = 0; col < slot->w; col++) {
                    slot->bits[(size_t)row * slot->w + col] =
                        ((src[col >> 3] >> (7 - (col & 7))) & 1) ? 255 : 0;
                }
            }
        }
    } else if (b->pixel_mode == FT_PIXEL_MODE_GRAY || b->buffer) {
        size_t n = (size_t)slot->w * slot->h;
        slot->bits = (unsigned char*)malloc(n ? n : 1);
        if (slot->bits) memcpy(slot->bits, b->buffer, n);
    } else {
        slot->bits = NULL;
    }
    if (!slot->bits) { slot->key = 0; slot->w = slot->h = 0; return NULL; }
    return slot;
}

/* Blit one shaped glyph's alpha bitmap at pen (x, y=baseline). */
static int blit_shaped(px_fb* fb, const shaped_glyph* g, int x, int y,
                       uint32_t fg_rgba) {
    if (!g || !g->bits) return 0;
    int fw = px_fb_width(fb), fh = px_fb_height(fb);
    uint8_t fr = (fg_rgba >> 16) & 0xFF, fgc = (fg_rgba >> 8) & 0xFF,
            fb_ = fg_rgba & 0xFF, fba = (fg_rgba >> 24) & 0xFF;
    for (int row = 0; row < g->h; row++) {
        int dy = y - g->top + row;    /* bitmap_top is above baseline */
        if (dy < 0 || dy >= fh) continue;
        for (int col = 0; col < g->w; col++) {
            int dx = x + g->left + col;
            if (dx < 0 || dx >= fw) continue;
            const uint32_t* rows = px_fb_pixels(fb);   /* read-only base */
            uint32_t dst = rows[(size_t)dy * fw + dx];
            uint8_t a = (uint8_t)((g->bits[(size_t)row * g->w + col] * fba) / 255);
            if (a == 0) continue;
            uint8_t dr = (dst >> 16) & 0xFF, dgn = (dst >> 8) & 0xFF, db = dst & 0xFF;
            uint8_t out_r = (uint8_t)(dr + (int)(fr - dr) * a / 255);
            uint8_t out_g = (uint8_t)(dgn + (int)(fgc - dgn) * a / 255);
            uint8_t out_b = (uint8_t)(db + (int)(fb_ - db) * a / 255);
            uint32_t out_px = 0xFF000000u | (out_r << 16) | (out_g << 8) | out_b;
            px_fb_set_pixel(fb, dx, dy, out_px);          /* see accessor */
        }
    }
    return g->advance;
}

#endif /* FT && HB — the raster helpers exist only on the full rung
 * (FT alone cannot shape: hb is the shaper; the codepoint path is
 * the honest degrade there, so the helpers would be unused — the
 * original guard over-included the FT-without-HB case). */

/* ============================================================
 * The public surface. Degradation ladder (each rung compiles alone):
 *   full: FriBidi reorder → HarfBuzz shape → rasterize by id
 *   no-HB: FriBidi reorder → codepoint walk
 *   no-FriBidi: HB shape on the LTR assumption
 *   neither: px_fb_draw_text_utf8 verbatim
 * ============================================================ */

int px_fb_draw_text_shaped(px_fb* fb, int x, int y, const char* utf8_str,
                            px_font* font, uint32_t fg_rgba) {
    if (!fb || !utf8_str || !font) return 0;
#ifdef PLANEX_HAVE_FREETYPE
    {
        /* The 8x16 bitmap default font: no shaping semantics exist —
         * the codepoint path IS the shaped path for ASCII. px_font is
         * opaque here (its struct lives in font_ttf.c); accessors.
         * FT-guarded: without FT every font IS the default (font_ttf.c
         * absent) — the probe would dangle. */
        extern bool px_font_is_default(const px_font* font);
        if (px_font_is_default(font)) {
            return px_fb_draw_text_utf8(fb, x, y, utf8_str, font, fg_rgba);
        }
    }
#endif

#if defined(PLANEX_HAVE_HB) && defined(PLANEX_HAVE_FREETYPE)
    /* ---- full path ---- */
    FT_Face face = shaped_face_of(font);
    if (!face) return px_fb_draw_text_utf8(fb, x, y, utf8_str, font, fg_rgba);

    hb_font_t* hb_font = hb_ft_font_create(face, NULL);
    if (!hb_font) return px_fb_draw_text_utf8(fb, x, y, utf8_str, font, fg_rgba);

    size_t len = strlen(utf8_str);
#ifdef PLANEX_HAVE_FRIBIDI
    /* FriBidi: logical → visual reorder (UAX #9). */
    FriBidiChar*  logical = (FriBidiChar*)malloc(sizeof(FriBidiChar) * (len + 1));
    FriBidiChar*  visual  = (FriBidiChar*)malloc(sizeof(FriBidiChar) * (len + 1));
    FriBidiParType base_dir = FRIBIDI_PAR_ON;    /* auto-detect */
    FriBidiLevel* levels = (FriBidiLevel*)malloc(len + 1);
    if (!logical || !visual || !levels) {
        free(logical); free(visual); free(levels);
        hb_font_destroy(hb_font);
        return px_fb_draw_text_utf8(fb, x, y, utf8_str, font, fg_rgba);
    }
    /* UTF-8 → FriBidiChar (UCS-4). Walk with font_ttf's decoder —
     * re-declared locally (the file-local precedent). */
    const unsigned char* p = (const unsigned char*)utf8_str;
    int n_chars = 0;
    while (*p && n_chars < (int)len) {
        uint32_t cp = 0xFFFFFFFF;
        if      ((*p & 0x80) == 0)    { cp = *p; p += 1; }
        else if ((*p & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) { cp = ((*p & 0x1F) << 6) | (p[1] & 0x3F); p += 2; }
        else if ((*p & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) { cp = ((*p & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); p += 3; }
        else if ((*p & 0xF8) == 0xF0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80 && (p[3] & 0xC0) == 0x80) { cp = ((*p & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F); p += 4; }
        else { p += 1; }
        if (cp != 0xFFFFFFFF) logical[n_chars++] = (FriBidiChar)cp;
    }
    fribidi_log2vis(logical, n_chars, &base_dir, visual, NULL, NULL, levels);

    /* ---- v0.10.1 (ADR-0077): the shape cache. The line's glyph
     * stream is keyed by the ORIGINAL string (face, text): a hit
     * replays the cached (gid, offsets, advance) stream directly —
     * no hb_buffer, no hb_shape. A miss shapes as before and stores
     * the stream. Invalidation is by-eviction (bounded cache) and
     * by-face (clear_all frees everything); text is immutable per
     * call, so there is no stale-entry class. */
    {
        int cn = 0, cw = 0;
        shape_glyph_rec* cached = shape_lookup(face, utf8_str, &cn, &cw);
        if (cached) {
            /* replay from the cached stream: no hb_buffer, no shape */
            int cx = x;
            for (int i = 0; i < cn; i++) {
                shaped_glyph* g = get_shaped_glyph(face, cached[i].gid);
                if (g && g->bits) {
                    blit_shaped(fb, g, cx + cached[i].x_off, y - cached[i].y_off, fg_rgba);
                }
                cx += cached[i].adv;
            }
            hb_font_destroy(hb_font);
            free(logical); free(visual); free(levels);
            return cw;
        }
    }

    /* Shape the VISUAL order (bidi resolved, one shaping pass —
     * runs inside the visual string are what hb handles natively). */
    hb_buffer_t* buf = hb_buffer_create();
    hb_buffer_add_utf32(buf, (uint32_t*)visual, (unsigned)n_chars, 0, (unsigned)n_chars);
    hb_buffer_guess_segment_properties(buf);
    hb_buffer_set_cluster_level(buf, HB_BUFFER_CLUSTER_LEVEL_MONOTONE_GRAPHEMES);
    hb_shape(hb_font, buf, NULL, 0);

    unsigned count = hb_buffer_get_length(buf);
    const hb_glyph_info_t*     info = hb_buffer_get_glyph_infos(buf, NULL);
    const hb_glyph_position_t* pos  = hb_buffer_get_glyph_positions(buf, NULL);

    /* collect the stream once; store happens after the walk so the
     * stored width is the drawn width (blit failures included). */
    shape_glyph_rec* stream = NULL;
    if (count > 0) {
        stream = (shape_glyph_rec*)malloc(sizeof(shape_glyph_rec) * count);
    }

    int cx = x;
    for (unsigned i = 0; i < count; i++) {
        uint32_t gid = info[i].codepoint;
        int x_off = (pos[i].x_offset + 32) >> 6;
        int y_off = (pos[i].y_offset + 32) >> 6;
        int adv   = (pos[i].x_advance + 32) >> 6;
        shaped_glyph* g = get_shaped_glyph(face, gid);
        if (g && g->bits) {
            blit_shaped(fb, g, cx + x_off, y - y_off, fg_rgba);
        }
        cx += adv;
        if (stream) {
            stream[i].gid = gid; stream[i].x_off = x_off;
            stream[i].y_off = y_off; stream[i].adv = adv;
        }
    }

    /* v0.10.1 (ADR-0077): store the shaped stream; the next draw of
     * the same string on the same face replays it (the hit path above). */
    shape_store(face, utf8_str, stream, (int)count, cx - x);
    free(stream);

    hb_buffer_destroy(buf);
    hb_font_destroy(hb_font);
    free(logical); free(visual); free(levels);
    return cx - x;

#else /* no FriBidi: HB shape on the LTR assumption — no reorder. */
    /* v0.10.1 (ADR-0077): the same line-cache contract on this rung —
     * hit replays, miss shapes + stores. LTR-only here, so the key
     * is the raw string itself. */
    {
        int cn = 0, cw = 0;
        shape_glyph_rec* cached = shape_lookup(face, utf8_str, &cn, &cw);
        if (cached) {
            int cx = x;
            for (int i = 0; i < cn; i++) {
                shaped_glyph* g = get_shaped_glyph(face, cached[i].gid);
                if (g && g->bits) {
                    blit_shaped(fb, g, cx + cached[i].x_off, y - cached[i].y_off, fg_rgba);
                }
                cx += cached[i].adv;
            }
            hb_font_destroy(hb_font);
            return cw;
        }
    }
    hb_buffer_t* buf = hb_buffer_create();
    hb_buffer_add_utf8(buf, utf8_str, (int)len, 0, (int)len);
    hb_buffer_guess_segment_properties(buf);
    hb_buffer_set_cluster_level(buf, HB_BUFFER_CLUSTER_LEVEL_MONOTONE_GRAPHEMES);
    hb_shape(hb_font, buf, NULL, 0);
    unsigned count = hb_buffer_get_length(buf);
    const hb_glyph_info_t*     info = hb_buffer_get_glyph_infos(buf, NULL);
    const hb_glyph_position_t* pos  = hb_buffer_get_glyph_positions(buf, NULL);
    shape_glyph_rec* stream = NULL;
    if (count > 0) {
        stream = (shape_glyph_rec*)malloc(sizeof(shape_glyph_rec) * count);
    }
    int cx = x;
    for (unsigned i = 0; i < count; i++) {
        uint32_t gid = info[i].codepoint;
        int x_off = (pos[i].x_offset + 32) >> 6;
        int y_off = (pos[i].y_offset + 32) >> 6;
        int adv   = (pos[i].x_advance + 32) >> 6;
        shaped_glyph* g = get_shaped_glyph(face, gid);
        if (g && g->bits) {
            blit_shaped(fb, g, cx + x_off, y - y_off, fg_rgba);
        }
        cx += adv;
        if (stream) {
            stream[i].gid = gid; stream[i].x_off = x_off;
            stream[i].y_off = y_off; stream[i].adv = adv;
        }
    }
    int w = cx - x;
    shape_store(face, utf8_str, stream, (int)count, w);
    free(stream);
    hb_buffer_destroy(buf);
    hb_font_destroy(hb_font);
    return w;
#endif   /* FRIBIDI inner */
#else /* no HarfBuzz and/or no FreeType: the codepoint walk — the
      * honest degrade. */
    return px_fb_draw_text_utf8(fb, x, y, utf8_str, font, fg_rgba);
#endif
}

/* ============================================================
 * v0.10.1 (ADR-0079): cluster boundaries for the wrap surface —
 * ADR-0072's registered successor. The wrap's break opportunities
 * were codepoint-class only; a break inside a shaped cluster (an
 * Arabic ligature, a combining sequence) was prevented only by the
 * grapheme rule's accident. This query reports the TRUE cluster
 * starts; the wrap (full rung) additionally requires every soft
 * break to land on one.
 *
 * Source: the hit cache's back-map (ADR-0078) — its off array IS
 * the per-glyph cluster-start list. A cold line shapes once and
 * memoizes; the same (face, string) slot serves draw, hit, and now
 * wrap. Degraded rungs: -1 (the caller falls back to the grapheme
 * rule, the documented degrade).
 * ============================================================ */
int px_text_cluster_starts(const char* utf8_str, px_font* font,
                           int* out_starts, int max_starts) {
#if defined(PLANEX_HAVE_HB) && defined(PLANEX_HAVE_FREETYPE)
    if (!utf8_str || !font || !out_starts || max_starts <= 0) return -1;
#ifdef PLANEX_HAVE_FREETYPE
    {
        extern bool px_font_is_default(const px_font* font);
        if (px_font_is_default(font)) return -1;   /* bitmap: grapheme rule is exact there */
    }
#endif
    FT_Face face = shaped_face_of(font);
    if (!face) return -1;

    /* The hit map (built by a hit, or by a memoizing walk below). */
    {
        shape_table* t = shape_table_for(face);
        if (t) {
            unsigned h = 0;
            for (const char* q = utf8_str; *q; q++) h = h * 31u + (unsigned char)*q;
            shape_line* slot = &t->lines[h % SHAPE_CACHE_LINES];
            if (slot->hit_off && slot->hit_adv &&
                slot->text && strcmp(slot->text, utf8_str) == 0) {
                int n = slot->n_glyphs;
                if (n > max_starts) n = max_starts;
                for (int i = 0; i < n; i++) out_starts[i] = slot->hit_off[i];
                return n;
            }
        }
    }

    /* Cold: run one hit (x huge → past-the-end answer, but the walk
     * builds and memoizes the full map), then read it back. */
    (void)px_text_hit_shaped(utf8_str, font, 1 << 20);
    {
        shape_table* t = shape_table_for(face);
        if (t) {
            unsigned h = 0;
            for (const char* q = utf8_str; *q; q++) h = h * 31u + (unsigned char)*q;
            shape_line* slot = &t->lines[h % SHAPE_CACHE_LINES];
            if (slot->hit_off && slot->hit_adv &&
                slot->text && strcmp(slot->text, utf8_str) == 0) {
                int n = slot->n_glyphs;
                if (n > max_starts) n = max_starts;
                for (int i = 0; i < n; i++) out_starts[i] = slot->hit_off[i];
                return n;
            }
        }
    }
    return -1;   /* memoize lost to eviction — the caller degrades */
#else
    (void)utf8_str; (void)font; (void)out_starts; (void)max_starts;
    return -1;   /* degraded rung: the grapheme rule, documented */
#endif
}

/* Clear the shaped-glyph caches (called from px_font_free via
 * font_ttf.c — keeps raster memory bounded). Defined even on the
 * degraded rungs: a genuine no-op there (the cache never existed). */
void px_shaped_cache_clear_all(void) {
#if defined(PLANEX_HAVE_FREETYPE) && defined(PLANEX_HAVE_HB)
    /* v0.10.1 (ADR-0077): the shape cache's lines are owned by their
     * slots — free text copies, rec streams, and reset the tables. */
    for (int t = 0; t < g_shape_tables_used; t++) {
        for (int i = 0; i < SHAPE_CACHE_LINES; i++) {
            free((void*)g_shape_tables[t].lines[i].text);
            g_shape_tables[t].lines[i].text = NULL;
            free(g_shape_tables[t].shadow[i]);
            g_shape_tables[t].shadow[i] = NULL;
            free(g_shape_tables[t].lines[i].hit_off);
            g_shape_tables[t].lines[i].hit_off = NULL;
            free(g_shape_tables[t].lines[i].hit_adv);
            g_shape_tables[t].lines[i].hit_adv = NULL;
        }
    }
    g_shape_tables_used = 0;   /* tables themselves are recycled by face */
    for (int i = 0; i < g_shaped_tables_used; i++) {
        for (int k = 0; k < SHAPED_CACHE_SIZE; k++) {
            if (g_shaped_tables[i].slots[k].bits) {
                free(g_shaped_tables[i].slots[k].bits);
                g_shaped_tables[i].slots[k].bits = NULL;
                g_shaped_tables[i].slots[k].key = 0;
            }
        }
    }
    g_shaped_tables_used = 0;
#endif
}

/* ============================================================
 * px_text_hit_shaped (v0.10, ADR-0075) — shaped hit-test: visual
 * x → LOGICAL byte offset. The edit surface's RTL companion.
 *
 * The codepoint hit (ADR-0073) walks LOGICAL order left-to-right —
 * on an RTL run its offsets do not match the VISUAL order the user
 * sees. The shaped path knows the visual layout (FriBidi reorder +
 * HarfBuzz glyph advances); the back-map is this function's job:
 *
 *   1. shape the line (same pipeline as px_fb_draw_text_shaped);
 *   2. walk the VISUAL glyph stream accumulating advances;
 *   3. the glyph whose [cx, cx+adv) contains x reports its cluster
 *      (a VISUAL-string codepoint index — HB cluster values after
 *      MONOTONE_GRAPHEMES carry the visual index);
 *   4. visual index → LOGICAL index via the FriBidi map (built
 *      here with fribidi_log2vis's map output — the same call,
 *      the map this time KEPT instead of discarded);
 *   5. logical codepoint index → byte offset into the ORIGINAL
 *      utf8 (the pre-image of the decoder walk — offsets computed
 *      during the logical decode, indexed by logical position).
 *
 * Degradation ladder (the family contract): no HB/FT → the
 * codepoint px_text_hit verbatim (the LTR assumption, honestly
 * documented); no FriBidi → HB clusters map visual≈logical for
 * LTR-only text (identical indices), documented.
 * ============================================================ */

int px_text_hit_shaped(const char* utf8_str, px_font* font, int x) {
    if (!utf8_str || !font || x < 0) return 0;
    if (x == 0) return 0;

#ifdef PLANEX_HAVE_FREETYPE
    {
        extern bool px_font_is_default(const px_font* font);
        extern int  px_text_hit(const char*, px_font*, int);
        if (px_font_is_default(font)) {
            return px_text_hit(utf8_str, font, x);   /* ASCII: same walk */
        }
    }
#endif

#if defined(PLANEX_HAVE_HB) && defined(PLANEX_HAVE_FREETYPE)
    FT_Face face = shaped_face_of(font);
    if (!face) {
        extern int px_text_hit(const char*, px_font*, int);
        return px_text_hit(utf8_str, font, x);
    }
    hb_font_t* hb_font = hb_ft_font_create(face, NULL);
    if (!hb_font) {
        extern int px_text_hit(const char*, px_font*, int);
        return px_text_hit(utf8_str, font, x);
    }

    size_t len = strlen(utf8_str);

#ifdef PLANEX_HAVE_FRIBIDI
    /* ---- the logical decode, KEEPING the byte-offset table ---- */
    FriBidiChar*  logical = (FriBidiChar*)malloc(sizeof(FriBidiChar) * (len + 1));
    FriBidiChar*  visual  = (FriBidiChar*)malloc(sizeof(FriBidiChar) * (len + 1));
    FriBidiLevel* levels  = (FriBidiLevel*)malloc(len + 1);
    /* map_v2l: for VISUAL index v → LOGICAL index (FriBidi's map is
     * log2vis's 'map' output: for each visual slot, which logical
     * position landed there). */
    FriBidiStrIndex* map_v2l = (FriBidiStrIndex*)malloc(sizeof(FriBidiStrIndex) * (len + 1));
    int* byte_off = (int*)malloc(sizeof(int) * (len + 1));   /* logical idx → byte off */
    if (!logical || !visual || !levels || !map_v2l || !byte_off) {
        free(logical); free(visual); free(levels); free(map_v2l); free(byte_off);
        hb_font_destroy(hb_font);
        extern int px_text_hit(const char*, px_font*, int);
        return px_text_hit(utf8_str, font, x);
    }

    const unsigned char* p = (const unsigned char*)utf8_str;
    int n_chars = 0;
    while (*p && n_chars < (int)len) {
        uint32_t cp = 0xFFFFFFFF;
        byte_off[n_chars] = (int)((const char*)p - utf8_str);   /* pre-image */
        if      ((*p & 0x80) == 0)    { cp = *p; p += 1; }
        else if ((*p & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) { cp = ((*p & 0x1F) << 6) | (p[1] & 0x3F); p += 2; }
        else if ((*p & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) { cp = ((*p & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); p += 3; }
        else if ((*p & 0xF8) == 0xF0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80 && (p[3] & 0xC0) == 0x80) { cp = ((*p & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F); p += 4; }
        else { p += 1; }
        if (cp != 0xFFFFFFFF) logical[n_chars++] = (FriBidiChar)cp;
    }
    byte_off[n_chars] = (int)strlen(utf8_str);   /* past-the-end */

    FriBidiParType base_dir = FRIBIDI_PAR_ON;
    fribidi_log2vis(logical, n_chars, &base_dir, visual, NULL, map_v2l, levels);

    /* ---- v0.10.1 (ADR-0078): the hit cache. A cached back-map
     * answers directly — no hb_buffer, no shape. The map was built
     * by an earlier hit (or draw) on this same (face, string). */
    {
        shape_table* ht = shape_table_for(face);
        if (ht) {
            unsigned hh = 0;
            for (const char* q = utf8_str; *q; q++) hh = hh * 31u + (unsigned char)*q;
            shape_line* hslot = &ht->lines[hh % SHAPE_CACHE_LINES];
            if (hslot->hit_off && hslot->hit_adv &&
                hslot->text && strcmp(hslot->text, utf8_str) == 0) {
                int n = hslot->n_glyphs;
                if (n < 1) n = 1;
                int hret = -1, hcx = 0;
                for (int i = 0; i < hslot->n_glyphs && hret < 0; i++) {
                    if (hcx + hslot->hit_adv[i] > x) {
                        hret = hslot->hit_off[i];
                    }
                    hcx += hslot->hit_adv[i];
                }
                if (hret < 0) hret = (int)strlen(utf8_str);
                hb_font_destroy(hb_font);
                free(logical); free(visual); free(levels);
                free(map_v2l); free(byte_off);
                return hret;
            }
        }
    }

    /* ---- shape the visual string (the draw path's own pipeline) ---- */
    hb_buffer_t* buf = hb_buffer_create();
    hb_buffer_add_utf32(buf, (uint32_t*)visual, (unsigned)n_chars, 0, (unsigned)n_chars);
    hb_buffer_guess_segment_properties(buf);
    hb_buffer_set_cluster_level(buf, HB_BUFFER_CLUSTER_LEVEL_MONOTONE_GRAPHEMES);
    hb_shape(hb_font, buf, NULL, 0);

    unsigned count = hb_buffer_get_length(buf);
    const hb_glyph_info_t*     info = hb_buffer_get_glyph_infos(buf, NULL);
    const hb_glyph_position_t* pos  = hb_buffer_get_glyph_positions(buf, NULL);

    /* ---- the back-map walk: visual x → containing glyph → cluster
     * (visual index) → map_v2l → logical index → byte offset. ---- */
    int ret = -1;
    int cx = 0;
    for (unsigned i = 0; i < count && ret < 0; i++) {
        int adv = (pos[i].x_advance + 32) >> 6;
        if (cx + adv > x) {
            /* x inside this glyph's advance — the caret anchors at
             * the glyph's cluster start (the grapheme boundary). */
            unsigned cluster_v = info[i].cluster;
            if (cluster_v < (unsigned)n_chars) {
                int logical_idx = (int)map_v2l[cluster_v];
                if (logical_idx >= 0 && logical_idx <= n_chars) {
                    ret = byte_off[logical_idx];
                }
            }
        }
        cx += adv;
    }
    if (ret < 0) ret = (int)strlen(utf8_str);   /* past-the-end */

    /* v0.10.1 (ADR-0078): memoize this walk's per-glyph view. The
     * offs are exactly what a replay would return per glyph; advs
     * are the same visual advances the walk consumed. */
    if (count > 0 && ret >= 0) {
        int* m_off = (int*)malloc(sizeof(int) * count);
        int* m_adv = (int*)malloc(sizeof(int) * count);
        if (m_off && m_adv) {
            int mx = 0;
            for (unsigned i = 0; i < count; i++) {
                int adv = (pos[i].x_advance + 32) >> 6;
                unsigned cluster_v = info[i].cluster;
                int off_here = (int)strlen(utf8_str);
                if (cluster_v < (unsigned)n_chars) {
                    int li = (int)map_v2l[cluster_v];
                    if (li >= 0 && li <= n_chars) off_here = byte_off[li];
                }
                m_off[i] = off_here;
                m_adv[i] = adv;
                mx += adv;
            }
            shape_store_hitmap(face, utf8_str, m_off, m_adv, (int)count);
            free(m_off); free(m_adv);
        }
    }

    hb_buffer_destroy(buf);
    hb_font_destroy(hb_font);
    free(logical); free(visual); free(levels); free(map_v2l); free(byte_off);
    return ret;

#else /* HB but no FriBidi: LTR assumption — clusters ≈ logical */
    /* v0.10.1 (ADR-0078): the same hit-cache contract on this rung —
     * a cached map answers directly; the first walk memoizes. */
    {
        shape_table* ht = shape_table_for(face);
        if (ht) {
            unsigned hh = 0;
            for (const char* q = utf8_str; *q; q++) hh = hh * 31u + (unsigned char)*q;
            shape_line* hslot = &ht->lines[hh % SHAPE_CACHE_LINES];
            if (hslot->hit_off && hslot->hit_adv &&
                hslot->text && strcmp(hslot->text, utf8_str) == 0) {
                int hret = -1, hcx = 0;
                for (int i = 0; i < hslot->n_glyphs && hret < 0; i++) {
                    if (hcx + hslot->hit_adv[i] > x) hret = hslot->hit_off[i];
                    hcx += hslot->hit_adv[i];
                }
                if (hret < 0) hret = (int)len;
                hb_font_destroy(hb_font);
                return hret;
            }
        }
    }
    hb_buffer_t* buf = hb_buffer_create();
    hb_buffer_add_utf8(buf, utf8_str, (int)len, 0, (int)len);
    hb_buffer_guess_segment_properties(buf);
    hb_buffer_set_cluster_level(buf, HB_BUFFER_CLUSTER_LEVEL_MONOTONE_GRAPHEMES);
    hb_shape(hb_font, buf, NULL, 0);
    unsigned count = hb_buffer_get_length(buf);
    const hb_glyph_info_t*     info = hb_buffer_get_glyph_infos(buf, NULL);
    const hb_glyph_position_t* pos  = hb_buffer_get_glyph_positions(buf, NULL);
    int cx = 0, ret = -1;
    for (unsigned i = 0; i < count && ret < 0; i++) {
        int adv = (pos[i].x_advance + 32) >> 6;
        if (cx + adv > x) ret = (int)info[i].cluster;   /* byte off in utf8 */
        cx += adv;
    }
    if (ret < 0) ret = (int)len;
    /* memoize (ADR-0078): off = cluster, adv = the walk's advances */
    if (count > 0) {
        int* m_off = (int*)malloc(sizeof(int) * count);
        int* m_adv = (int*)malloc(sizeof(int) * count);
        if (m_off && m_adv) {
            for (unsigned i = 0; i < count; i++) {
                m_off[i] = (int)info[i].cluster;
                m_adv[i] = (pos[i].x_advance + 32) >> 6;
            }
            shape_store_hitmap(face, utf8_str, m_off, m_adv, (int)count);
            free(m_off); free(m_adv);
        }
    }
    hb_buffer_destroy(buf);
    hb_font_destroy(hb_font);
    return ret;
#endif
#else
    /* Degraded: no HarfBuzz/FreeType — the codepoint hit, the LTR
     * assumption (the family's honest degrade, documented). */
    extern int px_text_hit(const char*, px_font*, int);
    return px_text_hit(utf8_str, font, x);
#endif
}
