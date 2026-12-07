/*
 * fb.c — Framebuffer + BMP output for Planex Stage 1
 *
 * Software rasterizer: 32bpp RGBA in memory, output as BMP.
 * No platform dependency, no window system.
 *
 * Render is *not* a new abstraction — it's a Closure that consumes
 * Relation graph + Estimates and produces pixels. This keeps Stage
 * 0.5's 3-abstraction completeness intact.
 */
#define _POSIX_C_SOURCE 200809L
#include "planex/fb.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#ifndef _WIN32
#include <fcntl.h>   /* open + O_* flags: explicit 0644 creation */
#include <unistd.h>  /* close (fdopen's companion) */
#endif

/* ============================================================
 * Font (defined in font.c, but we need to declare it here)
 * ============================================================ */

extern const unsigned char* px_font8x16_glyph(char c);

/* ============================================================
 * Framebuffer lifecycle
 * ============================================================ */

struct px_fb {
    int      width;
    int      height;
    uint32_t* pixels;   /* width * height, RGBA8888 */
};

px_fb* px_fb_new(int width, int height) {
    if (width <= 0 || height <= 0) return NULL;
    px_fb* fb = (px_fb*)calloc(1, sizeof(px_fb));
    if (!fb) return NULL;
    fb->width  = width;
    fb->height = height;
    fb->pixels = (uint32_t*)calloc((size_t)width * (size_t)height, sizeof(uint32_t));
    if (!fb->pixels) {
        free(fb);
        return NULL;
    }
    return fb;
}

void px_fb_free(px_fb* fb) {
    if (!fb) return;
    free(fb->pixels);
    free(fb);
}

int px_fb_width(const px_fb* fb)  { return fb ? fb->width  : 0; }
int px_fb_height(const px_fb* fb) { return fb ? fb->height : 0; }

int px_fb_resize(px_fb* fb, int width, int height) {
    if (!fb || width <= 0 || height <= 0) return -1;
    /* Skip if no change */
    if (width == fb->width && height == fb->height) return 0;
    /* Realloc pixel buffer */
    uint32_t* new_pixels = (uint32_t*)calloc((size_t)width * (size_t)height, sizeof(uint32_t));
    if (!new_pixels) return -1;  /* fb stays at old size */
    free(fb->pixels);
    fb->pixels = new_pixels;
    fb->width  = width;
    fb->height = height;
    return 0;
}

/* ============================================================
 * Drawing primitives
 * ============================================================ */

void px_fb_clear(px_fb* fb, uint32_t rgba) {
    if (!fb) return;
    size_t n = (size_t)fb->width * (size_t)fb->height;
    for (size_t i = 0; i < n; i++) fb->pixels[i] = rgba;
}

void px_fb_set_pixel(px_fb* fb, int x, int y, uint32_t rgba) {
    if (!fb) return;
    if (x < 0 || x >= fb->width)  return;
    if (y < 0 || y >= fb->height) return;
    fb->pixels[y * fb->width + x] = rgba;
}

uint32_t px_fb_get_pixel(const px_fb* fb, int x, int y) {
    if (!fb) return 0;
    if (x < 0 || x >= fb->width)  return 0;
    if (y < 0 || y >= fb->height) return 0;
    return fb->pixels[y * fb->width + x];
}

const uint32_t* px_fb_pixels(const px_fb* fb) {
    return fb ? fb->pixels : NULL;
}

/* v0.6: mutable mirror of px_fb_pixels — for bulk writes (row memcpy). */
uint32_t* px_fb_pixels_mutable(px_fb* fb) {
    return fb ? fb->pixels : NULL;
}

void px_fb_fill_rect(px_fb* fb, int x, int y, int w, int h, uint32_t rgba) {
    if (!fb || w <= 0 || h <= 0) return;
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w; if (x1 > fb->width)  x1 = fb->width;
    int y1 = y + h; if (y1 > fb->height) y1 = fb->height;

    for (int py = y0; py < y1; py++) {
        uint32_t* row = fb->pixels + py * fb->width;
        for (int px = x0; px < x1; px++) {
            row[px] = rgba;
        }
    }
}

void px_fb_draw_rect(px_fb* fb, int x, int y, int w, int h, uint32_t rgba) {
    if (!fb || w <= 0 || h <= 0) return;
    /* top + bottom */
    px_fb_fill_rect(fb, x, y, w, 1, rgba);
    px_fb_fill_rect(fb, x, y + h - 1, w, 1, rgba);
    /* left + right */
    px_fb_fill_rect(fb, x,             y, 1, h, rgba);
    px_fb_fill_rect(fb, x + w - 1,     y, 1, h, rgba);
}

void px_fb_draw_hline(px_fb* fb, int x, int y, int len, uint32_t rgba) {
    if (!fb || len <= 0) return;
    px_fb_fill_rect(fb, x, y, len, 1, rgba);
}

void px_fb_draw_vline(px_fb* fb, int x, int y, int len, uint32_t rgba) {
    if (!fb || len <= 0) return;
    px_fb_fill_rect(fb, x, y, 1, len, rgba);
}

/* ============================================================
 * Text rendering
 * ============================================================ */

int px_fb_draw_char(px_fb* fb, int x, int y, char c, uint32_t fg_rgba) {
    if (!fb) return 8;
    const unsigned char* glyph = px_font8x16_glyph(c);
    for (int row = 0; row < 16; row++) {
        unsigned char bits = glyph[row];
        for (int col = 0; col < 8; col++) {
            if (bits & (0x80 >> col)) {
                px_fb_set_pixel(fb, x + col, y + row, fg_rgba);
            }
        }
    }
    return 8;
}

int px_fb_draw_text(px_fb* fb, int x, int y, const char* s, uint32_t fg_rgba) {
    if (!fb || !s) return 0;
    int cx = x;
    for (const char* p = s; *p; p++) {
        /* Translate newline to next line (16 px down) */
        if (*p == '\n') {
            cx = x;
            y += 16;
            continue;
        }
        /* Translate tab to 4 spaces (32 px) */
        if (*p == '\t') {
            cx += 32;
            continue;
        }
        px_fb_draw_char(fb, cx, y, *p, fg_rgba);
        cx += 8;
    }
    return cx - x;
}

int px_fb_draw_text_bg(px_fb* fb, int x, int y, const char* s,
                        uint32_t fg_rgba, uint32_t bg_rgba) {
    if (!fb || !s) return 0;
    /* Fill background for the string bounds */
    size_t len = strlen(s);
    int w = (int)len * 8;
    px_fb_fill_rect(fb, x, y, w, 16, bg_rgba);
    return px_fb_draw_text(fb, x, y, s, fg_rgba);
}

/* ============================================================
 * ASCII art dump (for debugging)
 * ============================================================ */

void px_fb_dump_ascii(const px_fb* fb) {
    if (!fb) return;
    /* Sample every 4x8 pixels for terminal aspect ratio */
    int sx = 4, sy = 8;
    const char* ramp = " .:-=+*#%@";
    int n_levels = 10;
    for (int y = 0; y < fb->height; y += sy) {
        for (int x = 0; x < fb->width; x += sx) {
            int sum = 0, count = 0;
            for (int dy = 0; dy < sy && y + dy < fb->height; dy++) {
                for (int dx = 0; dx < sx && x + dx < fb->width; dx++) {
                    uint32_t c = fb->pixels[(y+dy)*fb->width + (x+dx)];
                    int r = (c >> 16) & 0xFF;
                    int g = (c >> 8)  & 0xFF;
                    int b =  c        & 0xFF;
                    sum += (r + g + b) / 3;
                    count++;
                }
            }
            int avg = sum / count;
            int level = avg * n_levels / 256;
            if (level >= n_levels) level = n_levels - 1;
            putchar(ramp[level]);
        }
        putchar('\n');
    }
}

/* ============================================================
 * BMP output (32bpp BI_BITFIELDS, no compression)
 * ============================================================ */

static void put_u16(FILE* f, uint16_t v) {
    fputc(v & 0xFF, f);
    fputc((v >> 8) & 0xFF, f);
}
static void put_u32(FILE* f, uint32_t v) {
    fputc(v & 0xFF, f);
    fputc((v >> 8)  & 0xFF, f);
    fputc((v >> 16) & 0xFF, f);
    fputc((int)((v >> 24) & 0xFF), f);
}

int px_fb_save_bmp(const px_fb* fb, const char* path) {
    if (!fb || !path) return -1;

#ifdef _WIN32
    /* Windows CRT: file access is ACL-governed; the fopen creation
     * mode has no umask dependency worth modeling. */
    FILE* f = fopen(path, "wb");
    if (!f) return -1;
#else
    /* Create with an explicit 0644, independent of the process
     * umask. fopen("wb") creates 0666 & ~umask, so a permissive
     * umask (0) made the output world-writable — CodeQL
     * cpp/world-writable-file-creation, the CodeQL tier's first
     * real finding; reproduced locally (umask 0 +
     * counter_denotative wrote mode-666 BMPs) before this fix. */
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return -1;
    FILE* f = fdopen(fd, "wb");
    if (!f) {
        close(fd);
        return -1;
    }
#endif

    /* BMP file header (14 bytes) */
    fwrite("BM", 1, 2, f);
    /* file size = 14 + 40 + 12 + width * height * 4 (BGRA) */
    uint32_t pixel_data_size = (uint32_t)fb->width * (uint32_t)fb->height * 4u;
    uint32_t file_size = 14 + 40 + 12 + pixel_data_size;
    put_u32(f, file_size);
    put_u16(f, 0); /* reserved */
    put_u16(f, 0); /* reserved */
    put_u32(f, 14 + 40 + 12);  /* offset to pixel data */

    /* DIB header BITMAPV3INFOHEADER (52 bytes total: 40 + 12) */
    put_u32(f, 40 + 12);                /* header size */
    put_u32(f, (uint32_t)fb->width);    /* width */
    put_u32(f, (uint32_t)fb->height);   /* height (positive = bottom-up) */
    put_u16(f, 1);                       /* planes */
    put_u16(f, 32);                      /* bpp */
    put_u32(f, 3);   /* BI_BITFIELDS */
    put_u32(f, pixel_data_size);         /* image size */
    put_u32(f, 2835);                    /* x ppm (72 dpi) */
    put_u32(f, 2835);                    /* y ppm */
    put_u32(f, 0);                        /* colors used */
    put_u32(f, 0);                        /* important colors */

    /* Bit masks (RGB, 8 bits each, alpha ignored by BMP) */
    put_u32(f, 0x00FF0000);   /* R */
    put_u32(f, 0x0000FF00);   /* G */
    put_u32(f, 0x000000FF);   /* B */
    put_u32(f, 0xFF000000);   /* A */

    /* Pixel data (bottom-up) */
    for (int y = fb->height - 1; y >= 0; y--) {
        for (int x = 0; x < fb->width; x++) {
            uint32_t c = fb->pixels[y * fb->width + x];
            /* BMP stores BGRA */
            fputc((c >> 0)  & 0xFF, f);  /* B */
            fputc((c >> 8)  & 0xFF, f);  /* G */
            fputc((c >> 16) & 0xFF, f);  /* R */
            fputc((int)((c >> 24) & 0xFF), f);  /* A */
        }
    }

    fclose(f);
    return 0;
}

/* ============================================================
 * Affordance visual hints (ADR-0030) — the presentation half
 * of the affordance query
 *
 * ui-essence-layers.md's own audit line said the query half is
 * canonical while "rendering does not yet visually differentiate
 * available affordances to the user" — the a11y focus ring
 * derived affordance data (ADR-0020) while the pixel channel
 * consumed none of it. This closes that half: the SAME AFFORDS
 * edges the compile steps read, projected as visible outlines.
 *
 * Derived, not declared — the app adds NO data: a region shows
 * a hint iff it affords something in `g`. The dual-form rule
 * reads exactly as the compile does: a region affording BOTH
 * forms shows the PROCESS hint, because that is what a press on
 * it will begin (ADR-0021). Pure function of (registry, graph,
 * fb): window-free, backend-free, testable headless.
 * ============================================================ */

static const px_afford_hint_style px_afford_hints_default = {
    PX_ACCENT,   /* closure hint  — "this activates something"   */
    PX_SUCCESS,  /* process hint  — "this begins a drag process" */
    PX_WARNING   /* wheel hint    — "the wheel adjusts this"      */
};

/* The px_afford_forms_scan report sink: draw one outline per
 * reported region. The scan already ordered the reports in
 * registry order (newest first) — the same order the per-region
 * loop drew — and OR-ed the forms per region, so the precedence
 * is a single select here: process > closure > wheel (a press
 * owns the outline; the wheel color shows only on regions no
 * press form serves). */
typedef struct {
    px_fb*                fb;
    const px_afford_hint_style* s;
    int                   hinted;
} px_hints_sink;

static void px_hints_report(px_region* r, unsigned forms, void* user) {
    px_hints_sink* sink = (px_hints_sink*)user;
    uint32_t color;
    if (forms & PX_AFFORD_FORM_PROCESS) {
        /* Dual-form precedence: the process owns the down —
         * the hint must show what a press will actually
         * begin, so it wins over the closure outline. */
        color = sink->s->process_hint;
    } else if (forms & PX_AFFORD_FORM_CLOSURE) {
        color = sink->s->closure_hint;
    } else if (forms & PX_AFFORD_FORM_ESTIMATE) {
        /* v0.9 (ADR-0031): the wheel form's projection — the
         * region affords no press form; its action channel is
         * the wheel. "Where can I act?" now answers on the
         * wheel's channel too. */
        color = sink->s->wheel_hint;
    } else {
        return;  /* affords nothing classified: no hint */
    }
    px_rect rc = px_region_rect(r);
    px_fb_draw_rect(sink->fb, (int)rc.x, (int)rc.y,
                    (int)rc.w, (int)rc.h, color);
    sink->hinted++;
}

int px_afford_draw_hints(px_graph* g, px_fb* fb, const px_afford_hint_style* style) {
    if (!g || !fb) return 0;

    px_hints_sink sink;
    sink.fb = fb;
    sink.s = style ? style : &px_afford_hints_default;
    sink.hinted = 0;

    /* v0.9 (ADR-0032): one edge pass (px_afford_forms_scan)
     * replaces the per-region px_query loop — O(regions +
     * edges) instead of O(regions x edges). Report order is
     * registry order (newest first), identical to the loop it
     * replaces, so the rendered pixels are byte-identical
     * (V4's determinism holds; pinned by test_forms_scan.c).
     * Scan failure (allocation) returns -1 — the caller reads
     * "no hints this frame" — a degraded frame, never UB. */
    px_afford_forms_scan(g, px_hints_report, &sink);
    return sink.hinted;
}
