/*
 * world_window.c — the world kernel's window tour (ADR-0102): the
 * pixel channel's first platform consumer. A real X11 window
 * presents the raster; X events compile into typed acts.
 *
 * THE LEG'S LAW (the consumer shape): the kernel stays
 * dependency-free (ADR-0097's contract — "zero external
 * dependencies"); the window is a CONSUMER of the pixel channel,
 * not a kernel backend. The whole platform surface lives in this
 * one example file: XPutImage drains the raster, ButtonPress
 * becomes world_hit -> world_command (a click is a command to a
 * typed object, never a coordinate), the fold rebuilds the frame,
 * the raster re-renders, the window re-blits. The loop is the
 * app's (the kernel is passive); the acts are the ledger's.
 *
 * The tour's script (deterministic, CI-runnable under Xvfb):
 *   1. open the window, render frame 1 (count = 0), blit;
 *   2. drive the SAME click path an X ButtonPress would take
 *      (the app's click handler: hit -> command -> inc), render,
 *      blit;
 *   3. repeat once more (count = 2), render, blit;
 *   4. print the visible ledger and exit 0.
 * A real user drives the identical path with a mouse; the 'q'
 * key quits early. Under Xvfb the run is byte-deterministic (the
 * golden pins stdout; nothing display-specific is printed).
 *
 * Build: only where X11 exists (Makefile HAVE_X11 / CMake
 * X11_FOUND); platforms without X11 skip the build — the window
 * leg's platform matrix is exactly "X11 first" (ADR-0102's
 * scope).
 */
#include "planex/world.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WIN_W 320
#define WIN_H 240
#define BUDGET_MS 16.6            /* 60 fps — the app's declared budget */

/* the tour's declared cost model (ms per frame): step 0 within
 * budget (FULL), step 1 within 2x (REDUCED — placeholder bars),
 * step 2 within 4x (SKELETAL — bare fills). A real app measures
 * its own render+blit time; the tour keeps the golden golden. */
static const double COSTS[3] = { 12.0, 30.0, 80.0 };

typedef struct {
    int      count;
    world_seq last_cmd;
} app_state;

static void fold_state(void *acc, const world_entry *e)
{
    app_state *s = (app_state *)acc;
    if (strcmp(e->kind, "count.inc") == 0) s->count++;
    if (strcmp(e->kind, "act.command") == 0) s->last_cmd = e->seq;
}

/* the frame: declared visuals only — the channel invents nothing */
static void render_frame(world *a, int count)
{
    world_node *root, *title, *inc, *dec, *status;
    char text[40];

    root = world_frame_begin(a);
    world_node_flag(root, "bg", "#F4F1EA");

    title = world_node_child(root, "label", "title");
    world_node_rect(title, 8, 8, 260, 24);
    world_node_flag(title, "bg", "#E8E4DA");
    world_node_text(title, "the world window (ADR-0102)");

    inc = world_node_child(root, "button", "inc");
    world_node_rect(inc, 24, 56, 48, 28);
    world_node_flag(inc, "bg", "#2E5E4E");
    world_node_flag(inc, "fg", "#F4F1EA");
    world_node_text(inc, "+1");

    dec = world_node_child(root, "button", "dec");
    world_node_rect(dec, 88, 56, 48, 28);
    world_node_flag(dec, "bg", "#8C3B2E");
    world_node_flag(dec, "fg", "#F4F1EA");
    world_node_text(dec, "-1");

    status = world_node_child(root, "label", "status");
    world_node_rect(status, 8, 180, 200, 20);
    snprintf(text, sizeof(text), "count = %d", count);
    world_node_text(status, text);

    (void)world_frame_end(a);
}

/* the app's ONE click path: the X ButtonPress handler and the
 * scripted tour call the same function — a click is a typed
 * command on a named object (L6), never a bare coordinate */
static void app_click(world *a, double x, double y)
{
    const world_node *hit = world_hit(a, x, y);
    if (!hit) return;
    {
        const char *path = world_node_path(hit);
        world_seq cmd = world_command(a, path, "activate", x, y);
        if (strcmp(path, "/window/inc") == 0)
            (void)world_commit(a, "count.inc", "{\"n\":1}", &cmd, 1,
                              WORLD_HUMAN, NULL);
        else if (strcmp(path, "/window/dec") == 0)
            (void)world_commit(a, "count.dec", "{\"n\":1}", &cmd, 1,
                              WORLD_HUMAN, NULL);
    }
}

int main(int argc, char **argv)
{
    world *a = world_open("window");
    world_raster *raster = world_raster_new(WIN_W, WIN_H);
    app_state s = { 0, 0 };
    Display *dpy;
    Window win;
    XImage *img;
    XEvent ev;
    Visual *vis;
    int screen, done = 0, steps = 0, max_steps = 3;
    unsigned long rmask, gmask, bmask;
    int rshift, gshift, bshift;
    uint32_t *fb;

    if (argc > 1) max_steps = atoi(argv[1]);

    dpy = XOpenDisplay(NULL);
    if (!dpy || !raster) {
        fprintf(stderr, "world_window: no display (or no raster)\n");
        return 1;
    }
    screen = DefaultScreen(dpy);
    vis = DefaultVisual(dpy, screen);
    rmask = vis->red_mask;
    gmask = vis->green_mask;
    bmask = vis->blue_mask;
    /* the raster is 0x00RRGGBB; the visual's layout is whatever
     * the server says — convert per pixel, honestly */
    rshift = rmask > 0xFF0000 ? 16 : (rmask > 0xFF00 ? 8 : 0);
    gshift = gmask > 0xFF0000 ? 16 : (gmask > 0xFF00 ? 8 : 0);
    bshift = bmask > 0xFF0000 ? 16 : (bmask > 0xFF00 ? 8 : 0);

    win = XCreateSimpleWindow(dpy, RootWindow(dpy, screen),
                              0, 0, WIN_W, WIN_H, 0,
                              BlackPixel(dpy, screen),
                              WhitePixel(dpy, screen));
    XStoreName(dpy, win, "world window");
    XSelectInput(dpy, win,
                 ExposureMask | ButtonPressMask | KeyPressMask);
    XMapWindow(dpy, win);

    fb = (uint32_t *)malloc((size_t)WIN_W * WIN_H * sizeof(uint32_t));
    img = XCreateImage(dpy, vis, 24, ZPixmap, 0, (char *)fb,
                       (unsigned)WIN_W, (unsigned)WIN_H, 32, 0);
    if (!img || !fb) {
        fprintf(stderr, "world_window: image setup failed\n");
        return 1;
    }

    puts("== the world window: the pixel channel's first platform "
         "consumer (ADR-0102) ==\n");

    while (!done) {
        /* render + blit the current state (state is a FRESH fold
         * each frame — the accumulator must not carry across
         * iterations; state ≡ fold, not state += fold) */
        const world_trace *tr;
        double cost;
        world_lod lod;
        int r;

        memset(&s, 0, sizeof(s));
        world_fold(a, fold_state, &s);
        render_frame(a, s.count);

        /* the ladder, wired (ADR-0110): the app declares its budget
         * (60 fps) and its cost model. The tour's costs are
         * DECLARED (deterministic for the golden); a real app
         * measures its own render+blit wall time — the clock is the
         * app's right, never the kernel's (L1). The rung decides
         * HOW MUCH renders; the damage regions decide WHERE. */
        cost = COSTS[steps % 3];
        lod = world_budget_decide(BUDGET_MS, cost);
        tr = world_trace_last(a);
        if (lod == WORLD_LOD_STALE) {
            printf("[ladder] step %d: cost %.1fms over 4x budget "
                   "-- frame DROPPED (the last raster stays)\n",
                   steps, cost);
        } else if (tr && tr->nregions > 0) {
            for (r = 0; r < tr->nregions; r++)
                world_raster_render_lod(a, raster,
                                       (int)tr->regions[r][0],
                                       (int)tr->regions[r][1],
                                       (int)tr->regions[r][2],
                                       (int)tr->regions[r][3], lod);
            printf("[ladder] step %d: cost %.1fms -> rung %d, "
                   "%d region(s) re-rendered, %d node(s) walked\n",
                   steps, cost, (int)lod, tr->nregions,
                   world_raster_walked(raster));
        } else {
            world_raster_render_lod(a, raster, -1, -1, -1, -1, lod);
            printf("[ladder] step %d: cost %.1fms -> rung %d, full "
                   "canvas, %d node(s) walked\n",
                   steps, cost, (int)lod,
                   world_raster_walked(raster));
        }
        {
            int x, y;
            for (y = 0; y < WIN_H; y++)
                for (x = 0; x < WIN_W; x++) {
                    uint32_t p = world_raster_pixel(raster, x, y);
                    fb[y * WIN_W + x] =
                        (uint32_t)(((p >> 16) & 0xFF) << rshift) |
                        (uint32_t)(((p >> 8) & 0xFF) << gshift) |
                        (uint32_t)((p & 0xFF) << bshift);
                }
        }
        XPutImage(dpy, win, DefaultGC(dpy, screen), img,
                  0, 0, 0, 0, (unsigned)WIN_W, (unsigned)WIN_H);
        XFlush(dpy);

        printf("[window] step %d: count = %d\n", steps, s.count);
        steps++;
        if (steps >= max_steps) break;

        /* the scripted tour drives the app's own click path; a
         * real user's ButtonPress arrives through the same
         * function (drain pending events first, then act) */
        while (XPending(dpy)) {
            XNextEvent(dpy, &ev);
            if (ev.type == ButtonPress) {
                app_click(a, (double)ev.xbutton.x,
                          (double)ev.xbutton.y);
            } else if (ev.type == KeyPress) {
                char buf[8];
                KeySym ks;
                if (XLookupString(&ev.xkey, buf, sizeof(buf), &ks,
                                  NULL) > 0 && buf[0] == 'q')
                    done = 1;
            }
        }
        /* the tour's click: the inc button's center */
        app_click(a, 48.0, 70.0);
    }

    printf("\n== the visible ledger (wall time excluded) ==\n%s",
           world_dump(a));

    XDestroyImage(img);       /* frees fb (its data owner) */
    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);
    world_raster_free(raster);
    world_close(a);
    return 0;
}
