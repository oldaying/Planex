/*
 * world_type.c — the type tour (ADR-0128): the text engine
 * contract's first REAL consumer. FreeType rasterizes, HarfBuzz
 * shapes, the kernel composites — the division the contract drew:
 *   - the ENGINE answers glyphs (a real font, a real library);
 *   - the KERNEL owns the pen, the lines, the clip, the blend;
 *   - the WORLD never knows an engine is attached (the ledger is
 *     byte-identical — the dump printed below is the proof).
 *
 * The font is the committed Spleen 8x16 BDF (BSD-2-Clause,
 * examples/fonts/ — one 8x16 strike, exactly the kernel's own
 * cell): a BITMAP font, so every byte of this tour is
 * deterministic across FreeType versions (the glyphs are copied,
 * not re-derived; nothing here hints, scales or subpixel-places).
 *
 * The tour demonstrates leg C whole — the two halves meeting:
 *   - the POSITIONS half: "café" is 4 clusters (é is one);
 *   - the ENGINE half: "café" shapes to 4 glyphs (é is one);
 *   - and the contract's fallback arm with a REAL refusal: the
 *     2/1 raster asks for a 32px size, the BDF has one strike,
 *     FreeType refuses — and the line draws through the built-in
 *     8x16 face, byte-identical to no engine at all.
 *
 * stdout only (the golden pins it). Build: the freetype2+harfbuzz
 * probe in the Makefile (HAVE_FT) / the find_package pair in the
 * CMake track; the demo is skipped with a notice where the
 * libraries are absent.
 */
#include "planex/world.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include <ft2build.h>
#include FT_FREETYPE_H

#include <hb.h>
#include <hb-ft.h>

/* the engine's context: the font libraries' handles plus the
 * counters the tour prints (the engine's own accounting — what
 * the contract was actually asked, and what it refused). */
typedef struct {
    FT_Library   lib;
    FT_Face      face;
    hb_font_t   *hb;
    long         runs;       /* shape calls that shaped */
    long         glyphs;     /* glyphs answered */
    long         refused;    /* shape calls that refused (the real
                              * fallback arm: a size the font does
                              * not have) */
} ft_engine;

static world_font ft_font_for(void *ctx, const char *utf8, size_t len)
{
    ft_engine *c = (ft_engine *)ctx;
    (void)utf8;
    (void)len;
    return (world_font)c->face;   /* one font for all text — the
                                   * engine's own fallback policy
                                   * (a fontless answer would be
                                   * the built-in face's pixels) */
}

/* shape ONE line run: HarfBuzz maps the bytes to glyph ids and
 * positions, FreeType supplies each glyph's ink box. All geometry
 * lands in the contract's 26.6 DEVICE pixels; the ink origin is
 * measured from the LINE TOP (the ascent the metrics report), so
 * the engine and the kernel's line stepping agree on where the
 * baseline sits. */
static int ft_shape(void *ctx, world_font f, int size_26_6,
                    const char *utf8, size_t len,
                    world_glyph *out, size_t max, size_t *n,
                    size_t *consumed)
{
    ft_engine *c = (ft_engine *)ctx;
    FT_Face face = (FT_Face)f;
    hb_buffer_t *buf;
    hb_glyph_info_t *gi;
    hb_glyph_position_t *gp;
    unsigned count = 0, i;
    long ascent;
    if (FT_Set_Pixel_Sizes(face, 0, size_26_6 >> 6)) {
        c->refused++;              /* a size the font does not have:
                                    * the honest refusal, the kernel
                                    * draws the built-in line */
        return -1;
    }
    ascent = (long)(face->size->metrics.ascender >> 6);
    buf = hb_buffer_create();
    if (!buf) return -1;
    hb_buffer_add_utf8(buf, utf8, (int)len, 0, (int)len);
    hb_buffer_guess_segment_properties(buf);
    hb_shape(c->hb, buf, NULL, 0);
    gi = hb_buffer_get_glyph_infos(buf, &count);
    gp = hb_buffer_get_glyph_positions(buf, &count);
    if (count > max) count = (unsigned)max;
    for (i = 0; i < count; i++) {
        FT_UInt gid = (FT_UInt)gi[i].codepoint;
        int left = 0, top = 0, w = 0, h = 0;
        if (FT_Load_Glyph(face, gid, FT_LOAD_DEFAULT)) {
            hb_buffer_destroy(buf);
            return -1;
        }
        left = face->glyph->bitmap_left;
        top = face->glyph->bitmap_top;
        w = (int)face->glyph->bitmap.width;
        h = (int)face->glyph->bitmap.rows;
        out[i].glyph = (void *)(uintptr_t)gid;
        out[i].x_26_6 = (int)(gp[i].x_offset + ((long)left << 6));
        out[i].y_26_6 = (int)(gp[i].y_offset * 0 +
                        ((long)(ascent - top) << 6) - gp[i].y_offset);
        out[i].w = w;
        out[i].h = h;
        out[i].adv_26_6 = (int)gp[i].x_advance;
    }
    *n = count;
    *consumed = len;               /* the whole run (the tour's runs
                                     * are far under the glyph cap) */
    hb_buffer_destroy(buf);
    c->runs++;
    c->glyphs += (long)count;
    return 0;
}

static int ft_metrics(void *ctx, world_font f, int size_26_6,
                      world_font_metrics *m)
{
    FT_Face face = (FT_Face)f;
    (void)ctx;
    if (FT_Set_Pixel_Sizes(face, 0, size_26_6 >> 6))
        return -1;                 /* the default applies (the size
                                    * itself) — the same refusal */
    m->line_height_26_6 = (int)face->size->metrics.height;
    m->ascent_26_6 = (int)face->size->metrics.ascender;
    return 0;
}

/* rasterize one glyph's ink: the BDF strike IS the alpha — a set
 * bit is full coverage (255), a clear bit is none. A bitmap font
 * has no subpixel placement: the phase arguments are accepted and
 * ignored, honestly (the golden pins the unshifted ink). */
static int ft_rasterize(void *ctx, world_font f, void *glyph,
                         int size_26_6, int x26_6, int y26_6,
                         unsigned char *a8, int w, int h, int stride)
{
    FT_Face face = (FT_Face)f;
    FT_Bitmap *bm;
    FT_UInt gid = (FT_UInt)(uintptr_t)glyph;
    int j, i, cw, ch;
    (void)ctx;
    (void)size_26_6;
    (void)x26_6;
    (void)y26_6;
    if (FT_Load_Glyph(face, gid, FT_LOAD_DEFAULT))
        return -1;
    bm = &face->glyph->bitmap;
    if (bm->pixel_mode != FT_PIXEL_MODE_MONO || bm->pitch < 1)
        return -1;                 /* not the font we committed —
                                    * refuse rather than guess */
    cw = (int)bm->width < w ? (int)bm->width : w;
    ch = (int)bm->rows < h ? (int)bm->rows : h;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            a8[(size_t)j * (size_t)stride + (size_t)i] = 0;
    for (j = 0; j < ch; j++) {
        const unsigned char *row =
            bm->buffer + (size_t)j * (size_t)bm->pitch;
        for (i = 0; i < cw; i++)
            if ((row[i >> 3] >> (7 - (i & 7))) & 1)
                a8[(size_t)j * (size_t)stride + (size_t)i] = 255;
    }
    return 0;
}

/* ---- the tour ----------------------------------------------------- */

/* count the pixels of one color and their bounding box (the ink
 * accounting the golden pins — whole-pixel facts of the canvas) */
static void ink_of(const world_raster *r, uint32_t fg,
                   long *count, int *x0, int *y0, int *x1, int *y1)
{
    int x, y, w, h;
    *count = 0;
    *x0 = *y0 = 1 << 30;
    *x1 = *y1 = -(1 << 30);
    w = world_raster_width(r);
    h = world_raster_height(r);
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++)
            if (world_raster_pixel(r, x, y) == fg) {
                (*count)++;
                if (x < *x0) *x0 = x;
                if (y < *y0) *y0 = y;
                if (x > *x1) *x1 = x;
                if (y > *y1) *y1 = y;
            }
}

static int rasters_equal(const world_raster *a, const world_raster *b)
{
    int x, y;
    for (y = 0; y < world_raster_height(a); y++)
        for (x = 0; x < world_raster_width(a); x++)
            if (world_raster_pixel(a, x, y) !=
                world_raster_pixel(b, x, y))
                return 0;
    return 1;
}

/* count the CLUSTERS of a text with the positions half (the tour
 * prints it beside the engine's glyph count: the two halves of
 * leg C agreeing on the same bytes) */
static long clusters_of(const char *s)
{
    size_t len = strlen(s), p = 0;
    long n = 0;
    while (p < len) {
        p = world_text_cluster_next(s, len, p);
        n++;
    }
    return n;
}

int main(int argc, char **argv)
{
    const char *font_path =
        argc > 1 ? argv[1] : "examples/fonts/spleen-8x16.bdf";
    ft_engine eng;
    world_text_engine engine;
    world *a;
    world_node *root, *title, *word;
    world_raster *r, *r2;
    char *d0, *d1;
    long ink, ink2;
    int bx0, by0, bx1, by1;

    if (FT_Init_FreeType(&eng.lib)) {
        printf("freetype init failed\n");
        return 1;
    }
    if (FT_New_Face(eng.lib, font_path, 0, &eng.face)) {
        printf("the font could not be opened: %s\n", font_path);
        return 1;
    }
    if (FT_Set_Pixel_Sizes(eng.face, 0, 16)) {   /* the strike, once */
        printf("the 16px strike could not be selected\n");
        return 1;
    }
    eng.hb = hb_ft_font_create(eng.face, NULL);
    eng.runs = eng.glyphs = eng.refused = 0;

    memset(&engine, 0, sizeof(engine));
    engine.ctx = &eng;
    engine.font_for = ft_font_for;
    engine.shape = ft_shape;
    engine.metrics = ft_metrics;
    engine.rasterize = ft_rasterize;

    a = world_open("type");
    root = world_frame_begin(a);
    world_node_flag(root, "bg", "#F4F1EA");

    title = world_node_child(root, "label", "title");
    world_node_rect(title, 4, 4, 120, 20);
    world_node_text(title, "Planex");
    world_node_flag(title, "fg", "#336699");

    word = world_node_child(root, "label", "word");
    world_node_rect(word, 4, 28, 120, 20);
    world_node_text(word, "café");
    world_node_flag(word, "fg", "#336699");
    (void)world_frame_end(a);

    printf("the type tour: a real engine behind the contract\n");
    printf("font: spleen-8x16.bdf (committed, BSD-2-Clause, one "
           "8x16 strike)\n");
    printf("libraries: FreeType rasterizing, HarfBuzz shaping\n");

    /* the dump BEFORE the engine exists (the ledger law's
     * comparison point) */
    {
        const char *dump = world_dump(a);
        size_t dl = strlen(dump) + 1;
        d0 = (char *)malloc(dl);
        if (!d0) return 1;
        memcpy(d0, dump, dl);
    }

    /* 1. the engine attaches; the query names it */
    r = world_raster_new(128, 52);
    if (world_raster_set_engine(r, &engine) != 0) {
        printf("the engine could not attach\n");
        return 1;
    }
    printf("engine attached: the query names it (attached=%d)\n",
           world_raster_engine(r) == &engine);

    /* 2. render: the real glyphs land */
    world_raster_render(a, r);
    ink_of(r, 0x336699u, &ink, &bx0, &by0, &bx1, &by1);
    printf("runs shaped=%ld glyphs=%ld (Planex 6, café 4)\n",
           eng.runs, eng.glyphs);
    printf("clusters: Planex=%ld café=%ld (é is one cluster — "
           "the positions half)\n",
           clusters_of("Planex"), clusters_of("café"));
    printf("ink: %ld px, box [%d,%d..%d,%d]\n", ink, bx0, by0, bx1, by1);

    /* 4. determinism: a second raster, the same engine — identical */
    r2 = world_raster_new(128, 52);
    (void)world_raster_set_engine(r2, &engine);
    world_raster_render(a, r2);
    printf("render twice: %s\n", rasters_equal(r, r2) ?
           "identical (the glyph bytes are a function)" : "DIFFER");

    /* 5. the ledger law: the engine never enters the world — the
     * dump with an engine attached and rendering is
     * byte-identical to the dump before it existed */
    d1 = (char *)world_dump(a);   /* borrowed until the next dump; read now */
    printf("the ledger did not move: dump identical with the engine "
           "attached (%s)\n", strcmp(d0, d1) == 0 ? "yes" : "NO");
    free(d0);

    /* 6. detach: the built-in face's pixels again (its own ink —
     * two faces are two fonts, honestly) */
    world_raster_set_engine(r, NULL);
    printf("detach: the query answers NULL (is-null=%d)\n",
           world_raster_engine(r) == NULL ? 1 : 0);
    world_raster_render(a, r);
    ink_of(r, 0x336699u, &ink2, &bx0, &by0, &bx1, &by1);
    printf("built-in face ink: %ld px (the 8x16 zero-dependency "
           "face, no residue)\n", ink2);

    /* 7. the REAL refusal: the 2/1 raster asks a 32px size, the
     * BDF has one strike — the engine refuses, the line draws
     * through the built-in face, byte-identical to no engine */
    {
        world_raster *rs = world_raster_new_scaled(256, 104, 2, 1);
        world_raster *rp = world_raster_new_scaled(256, 104, 2, 1);
        eng.runs = eng.glyphs = eng.refused = 0;
        (void)world_raster_set_engine(rs, &engine);
        world_raster_render(a, rs);
        world_raster_render(a, rp);     /* no engine at all */
        printf("2/1 raster (a 32px size): refusals=%ld — the font "
               "has one strike, the engine refused, the built-in "
               "line drew\n", eng.refused);
        printf("the fallback is byte-identical to no engine: %s\n",
               rasters_equal(rs, rp) ? "yes" : "NO");
        world_raster_free(rs);
        world_raster_free(rp);
    }

    printf("the type tour ends\n");
    world_raster_free(r);
    world_raster_free(r2);
    world_close(a);
    hb_font_destroy(eng.hb);
    FT_Done_Face(eng.face);
    FT_Done_FreeType(eng.lib);
    return 0;
}
