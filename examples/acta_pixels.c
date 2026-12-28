/*
 * acta_pixels.c — the Acta kernel's pixel tour (ADR-0099): the
 * raster channel end to end. One frame, declared visuals, a
 * deterministic canvas — and the BMP writer behind it.
 *
 * The tour demonstrates the channel's laws in one run:
 *   - the canvas is the root's declared bg (the app's own paper)
 *   - a rect fills with its declared color; text draws in the
 *     declared ink — the channel invents nothing
 *   - what you can hit is what you can see (the hit and the pixel
 *     answer to the same node)
 *   - two renders of one frame are pixel-identical (no wall time,
 *     no addresses in the pixel path)
 *
 * stdout only (the golden pins it); pass a path as argv[1] to also
 * write the frame as a 24-bit BMP file.
 */
#include "planex/acta.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    int       count;
    acta_seq  last_cmd;
} app_state;

static void fold_state(void *acc, const acta_entry *e)
{
    app_state *s = (app_state *)acc;
    if (strcmp(e->kind, "count.inc") == 0) s->count++;
    if (strcmp(e->kind, "act.command") == 0) s->last_cmd = e->seq;
}

static void render_frame(acta *a, int count)
{
    acta_node *root, *title, *inc, *dec, *status;
    char text[40];

    root = acta_frame_begin(a);
    acta_node_flag(root, "bg", "#F4F1EA");       /* the parchment */

    title = acta_node_child(root, "label", "title");
    acta_node_rect(title, 4, 4, 120, 20);
    acta_node_flag(title, "bg", "#E8E4DA");
    acta_node_text(title, "the acta raster");

    inc = acta_node_child(root, "button", "inc");
    acta_node_rect(inc, 8, 32, 36, 24);
    acta_node_flag(inc, "bg", "#2E5E4E");
    acta_node_flag(inc, "fg", "#F4F1EA");
    acta_node_text(inc, "+1");

    dec = acta_node_child(root, "button", "dec");
    acta_node_rect(dec, 52, 32, 36, 24);
    acta_node_flag(dec, "bg", "#8C3B2E");
    acta_node_flag(dec, "fg", "#F4F1EA");
    acta_node_text(dec, "-1");

    status = acta_node_child(root, "label", "status");
    acta_node_rect(status, 8, 64, 100, 16);
    snprintf(text, sizeof(text), "count = %d", count);
    acta_node_text(status, text);

    (void)acta_frame_end(a);
}

/* FNV-1a over the pixel values, byte by byte in value order —
 * endianness-proof, wall-time-proof: the golden's anchor. */
static unsigned long long fnv_pixels(const acta_raster *r)
{
    unsigned long long h = 1469598103934665603ULL;
    int x, y;
    for (y = 0; y < acta_raster_height(r); y++)
        for (x = 0; x < acta_raster_width(r); x++) {
            uint32_t p = acta_raster_pixel(r, x, y);
            int i;
            for (i = 0; i < 4; i++) {
                h ^= (p & 0xFFu);
                h *= 1099511628211ULL;
                p >>= 8;
            }
        }
    return h;
}

int main(int argc, char **argv)
{
    acta *a = acta_open("pixels");
    acta_raster *r = acta_raster_new(128, 88);
    acta_raster *r2 = acta_raster_new(128, 88);
    app_state s = { 0, 0 };
    const acta_node *hit;
    acta_seq cmd;
    int w = acta_raster_width(r), h = acta_raster_height(r);
    int rowsize = (w * 3 + 3) & ~3;
    int same = 1, x, y;

    puts("== the Acta raster: the pixel channel (ADR-0099) ==\n");

    /* frame 1: count = 0 */
    render_frame(a, 0);
    acta_raster_render(a, r);
    printf("[L5] canvas %dx%d; the root's declared paper at (64,2): "
           "#%06lX\n", w, h,
           (unsigned long)(acta_raster_pixel(r, 64, 2) & 0xFFFFFFu));
    printf("[L5] the inc button's declared fill at (40,52): #%06lX\n",
           (unsigned long)(acta_raster_pixel(r, 40, 52) & 0xFFFFFFu));
    printf("[L5] the dec button's declared fill at (84,52): #%06lX\n",
           (unsigned long)(acta_raster_pixel(r, 84, 52) & 0xFFFFFFu));
    printf("[L5] the title's ink (a lit 't' stroke at (7,10)): "
           "#%06lX\n",
           (unsigned long)(acta_raster_pixel(r, 7, 10) & 0xFFFFFFu));

    /* the click: the hit and the pixel answer to the same node */
    hit = acta_hit(a, 20, 44);
    printf("[L5] hit(20,44) -> %s; the pixel there is the button's "
           "own fill #%06lX\n",
           acta_node_path(hit),
           (unsigned long)(acta_raster_pixel(r, 20, 44) & 0xFFFFFFu));
    cmd = acta_command(a, acta_node_path(hit), "activate", 20, 44);
    (void)acta_commit(a, "count.inc", "{\"n\":1}", &cmd, 1,
                      ACTA_HUMAN, NULL);
    acta_fold(a, fold_state, &s);

    /* frame 2: the status line changes with the state */
    render_frame(a, s.count);
    acta_raster_render(a, r);
    printf("[L6] after the typed command, the status reads: "
           "count = %d (the fold, not a flag)\n", s.count);

    /* determinism: a second raster, the same frame, identical */
    acta_raster_render(a, r2);
    for (y = 0; y < h && same; y++)
        for (x = 0; x < w; x++)
            if (acta_raster_pixel(r, x, y) !=
                acta_raster_pixel(r2, x, y)) { same = 0; break; }
    printf("[L5] two renders of one frame are pixel-identical: %s\n",
           same ? "yes" : "NO");

    printf("[L5] fnv1a(pixels) = %016llx\n",
           (unsigned long long)fnv_pixels(r));
    printf("[L5] the BMP is %d bytes (54 + %d x %d), "
           "byte-deterministic by shape\n",
           54 + rowsize * h, rowsize, h);

    if (argc > 1) {
        if (acta_raster_write_bmp(r, argv[1]) == 0)
            printf("[L5] wrote %s\n", argv[1]);
        else
            printf("[L5] BMP write FAILED: %s\n", argv[1]);
    }

    acta_raster_free(r);
    acta_raster_free(r2);
    acta_close(a);
    return 0;
}
