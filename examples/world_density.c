/*
 * world_density.c — the density tour (ADR-0129): the pixel
 * channel's delivery half at an explicit scale — ADR-0125's
 * consumer contract, driven end to end against a REAL X server.
 *
 * What this tour proves, on real infrastructure (Xvfb's real X
 * server, real shared memory):
 *   - the RASTER at an explicit scale: a 640x480 DEVICE raster at
 *     2/1 over a 320x240 LOGICAL world — world_raster_new_scaled;
 *   - the DELIVERY through MIT-SHM: XShmPutImage over a shared
 *     memory segment (the A13 residual's "MIT-SHM is not wired" —
 *     now it is, in this consumer);
 *   - the DAMAGE-REGION update path: after a click, only the trace's
 *     damage regions re-render and re-blit — the logical regions
 *     mapped by *s with one device pixel of slack (ADR-0125's
 *     consumer mapping contract, the covering law L5.60);
 *   - and the STRONGEST check this platform can make: after every
 *     blit — full or regional — the window is read BACK
 *     (XGetImage) and EVERY pixel is compared against the kernel's
 *     raster. The X server's own framebuffer must BE the raster,
 *     byte for byte. A delivery bug (a dropped region, a wrong
 *     stride, a stale line) fails this visibly, deterministically.
 *
 * The kernel is untouched (the consumer-leg paradigm, ADR-0102's
 * shape): no API, no battery, no census movement — the tour's
 * verification is its golden plus CI, and the readback oracle the
 * X server itself provides.
 *
 * The tour's script (deterministic, CI-runnable under Xvfb with a
 * 640x480 screen): full first paint; two clicks on the app's own
 * inc-button path; each click's damage regions re-rendered and
 * re-blitted; the readback verified after every step; the visible
 * ledger printed at the end. A real user drives the identical
 * path with a mouse; 'q' quits early.
 *
 * Build: only where X11 AND xext exist (Makefile HAVE_X11/HAVE_XEXT
 * / CMake X11_FOUND + XEXT_LIBRARY); the golden runs wherever Xvfb
 * provides MIT-SHM (it does).
 */
#include "planex/world.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XShm.h>

#include <sys/ipc.h>
#include <sys/shm.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LOG_W 320                    /* the LOGICAL world */
#define LOG_H 240
#define SCALE_NUM 2                  /* the explicit scale: 2/1 */
#define SCALE_DEN 1
#define DEV_W (LOG_W * SCALE_NUM / SCALE_DEN)
#define DEV_H (LOG_H * SCALE_NUM / SCALE_DEN)

typedef struct {
    int       count;
    world_seq last_cmd;
} app_state;

static void fold_state(void *acc, const world_entry *e)
{
    app_state *s = (app_state *)acc;
    if (strcmp(e->kind, "count.inc") == 0) s->count++;
    if (strcmp(e->kind, "act.command") == 0) s->last_cmd = e->seq;
}

/* the frame: declared visuals only — the channel invents nothing
 * (the same app the window tour runs, in the LOGICAL space) */
static void render_frame(world *a, int count)
{
    world_node *root, *title, *inc, *dec, *status;
    char text[40];

    root = world_frame_begin(a);
    world_node_flag(root, "bg", "#F4F1EA");

    title = world_node_child(root, "label", "title");
    world_node_rect(title, 8, 8, 260, 24);
    world_node_flag(title, "bg", "#E8E4DA");
    world_node_text(title, "the world at 2x (ADR-0129)");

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

/* the app's ONE click path (the X handler and the tour share it):
 * X ButtonPress arrives in DEVICE pixels — the hit is LOGICAL, so
 * the consumer divides by the scale. A click is a typed command on
 * a named object (L6), never a bare coordinate. */
static void app_click(world *a, double lx, double ly)
{
    const world_node *hit = world_hit(a, lx, ly);
    if (!hit) return;
    {
        const char *path = world_node_path(hit);
        world_seq cmd = world_command(a, path, "activate", lx, ly);
        if (strcmp(path, "/density/inc") == 0)
            (void)world_commit(a, "count.inc", "{\"n\":1}", &cmd, 1,
                              WORLD_HUMAN, NULL);
        else if (strcmp(path, "/density/dec") == 0)
            (void)world_commit(a, "count.dec", "{\"n\":1}", &cmd, 1,
                              WORLD_HUMAN, NULL);
    }
}

/* ---- the delivery machinery (the consumer's half) ---------------- */

typedef struct {
    Display         *dpy;
    Window           win;
    GC               gc;
    XImage          *img;        /* the SHM image: the raster's own
                                  * bytes, shared with the server */
    XShmSegmentInfo  si;
    int              have_shm;   /* XShmQueryExtension's answer */
    unsigned long    rmask, gmask, bmask;
    int              rshift, gshift, bshift;
} delivery;

/* the visual's byte positions (a TrueColor server's masks tell the
 * truth; the golden pins them at Xvfb's 24-bit layout) */
static int mask_shift(unsigned long m)
{
    int s = 0;
    while (m && !(m & 1)) { m >>= 1; s++; }
    return s;
}

static void delivery_init(delivery *d, Display *dpy, Window win, GC gc)
{
    int screen = DefaultScreen(dpy);
    Visual *vis = DefaultVisual(dpy, screen);
    d->dpy = dpy;
    d->win = win;
    d->gc = gc;
    d->rmask = vis->red_mask;
    d->gmask = vis->green_mask;
    d->bmask = vis->blue_mask;
    d->rshift = mask_shift(d->rmask);
    d->gshift = mask_shift(d->gmask);
    d->bshift = mask_shift(d->bmask);
    d->have_shm = XShmQueryExtension(dpy);
    if (!d->have_shm) {
        /* the honest fallback arm: the server has no MIT-SHM, the
         * tour degrades to XPutImage and says so (the golden pins
         * the SHM path; the fallback is the consumer's total
         * discipline, not a secret) */
        d->img = XCreateImage(dpy, vis, 24, ZPixmap, 0, NULL,
                              (unsigned)DEV_W, (unsigned)DEV_H, 32, 0);
        d->img->data = (char *)malloc((size_t)DEV_W * DEV_H * 4);
        return;
    }
    d->img = XShmCreateImage(dpy, vis, 24, ZPixmap, NULL,
                             &d->si, (unsigned)DEV_W, (unsigned)DEV_H);
    d->si.shmid = shmget(IPC_PRIVATE,
                         (size_t)d->img->bytes_per_line *
                         (size_t)d->img->height,
                         IPC_CREAT | 0777);
    d->si.shmaddr = (char *)shmat(d->si.shmid, 0, 0);
    d->si.readOnly = False;
    d->img->data = d->si.shmaddr;
    XShmAttach(dpy, &d->si);
    XSync(dpy, False);
}

static void delivery_free(delivery *d)
{
    if (d->have_shm) {
        XShmDetach(d->dpy, &d->si);
        XSync(d->dpy, False);
        d->img->data = NULL;        /* the shm is ours to release —
                                     * XDestroyImage must not free it */
        XDestroyImage(d->img);
        shmdt(d->si.shmaddr);
        shmctl(d->si.shmid, IPC_RMID, 0);
    } else {
        XDestroyImage(d->img);
    }
}

/* pack the raster's pixels for a device region into the image */
static void pack_region(delivery *d, const world_raster *r,
                        int x0, int y0, int w, int h)
{
    int x, y;
    for (y = y0; y < y0 + h; y++) {
        for (x = x0; x < x0 + w; x++) {
            uint32_t p = world_raster_pixel(r, x, y);
            uint32_t v = (uint32_t)
                ((((p >> 16) & 0xFFu) << d->rshift) |
                 (((p >> 8) & 0xFFu) << d->gshift) |
                 ((p & 0xFFu) << d->bshift));
            XPutPixel(d->img, x, y, v);
        }
    }
}

static void blit_region(delivery *d, int x0, int y0, int w, int h)
{
    if (d->have_shm)
        XShmPutImage(d->dpy, d->win, d->gc, d->img,
                     x0, y0, x0, y0, (unsigned)w, (unsigned)h, False);
    else
        XPutImage(d->dpy, d->win, d->gc, d->img,
                  x0, y0, x0, y0, (unsigned)w, (unsigned)h);
}

/* THE ORACLE: read the window back and compare EVERY pixel against
 * the kernel's raster — the X server's framebuffer must BE the
 * raster, byte for byte. Returns the count of mismatched pixels
 * (0 is the law; anything else is a delivery bug with a location). */
static long verify_framebuffer(delivery *d, const world_raster *r)
{
    XImage *back = XGetImage(d->dpy, d->win, 0, 0,
                             (unsigned)DEV_W, (unsigned)DEV_H,
                             AllPlanes, ZPixmap);
    long bad = 0;
    int x, y;
    if (!back) return -1;           /* the readback itself refused */
    for (y = 0; y < DEV_H; y++) {
        for (x = 0; x < DEV_W; x++) {
            uint32_t v = (uint32_t)XGetPixel(back, x, y);
            uint32_t r8 = (uint32_t)((v & d->rmask) >> d->rshift);
            uint32_t g8 = (uint32_t)((v & d->gmask) >> d->gshift);
            uint32_t b8 = (uint32_t)((v & d->bmask) >> d->bshift);
            uint32_t p = world_raster_pixel(r, x, y);
            if (r8 != ((p >> 16) & 0xFFu) ||
                g8 != ((p >> 8) & 0xFFu) ||
                b8 != (p & 0xFFu))
                bad++;
        }
    }
    XDestroyImage(back);
    return bad;
}

/* the consumer's damage mapping (ADR-0125's contract, the covering
 * law's consumer half): a LOGICAL damage rect [lx, ly, lx+w, ly+h)
 * maps to the DEVICE rect [floor(lo*s)-1, ceil(hi*s)+1) — ×s with
 * one device pixel of slack on each side (L5.60's slack, generous
 * by construction), clamped to the raster */
static void map_damage(int lx, int ly, int lw, int lh,
                       int *dx0, int *dy0, int *dw, int *dh)
{
    /* integer floor/ceil (all values non-negative; no -lm for an
     * example — the kernel stays the only floating surface) */
    int x0 = (lx * SCALE_NUM) / SCALE_DEN - 1;
    int y0 = (ly * SCALE_NUM) / SCALE_DEN - 1;
    int x1 = ((lx + lw) * SCALE_NUM + SCALE_DEN - 1) / SCALE_DEN + 1;
    int y1 = ((ly + lh) * SCALE_NUM + SCALE_DEN - 1) / SCALE_DEN + 1;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > DEV_W) x1 = DEV_W;
    if (y1 > DEV_H) y1 = DEV_H;
    *dx0 = x0;
    *dy0 = y0;
    *dw = x1 - x0;
    *dh = y1 - y0;
}

/* ---- the tour ------------------------------------------------------ */

int main(int argc, char **argv)
{
    world *a = world_open("density");
    world_raster *raster =
        world_raster_new_scaled(DEV_W, DEV_H, SCALE_NUM, SCALE_DEN);
    app_state s = { 0, 0 };
    delivery d;
    Display *dpy;
    Window win;
    GC gc;
    XEvent ev;
    int screen, done = 0, steps = 0, max_steps = 3;

    if (argc > 1) max_steps = atoi(argv[1]);

    dpy = XOpenDisplay(NULL);
    if (!dpy || !raster) {
        fprintf(stderr, "world_density: no display (or no raster)\n");
        return 1;
    }
    screen = DefaultScreen(dpy);
    win = XCreateSimpleWindow(dpy, RootWindow(dpy, screen),
                              0, 0, DEV_W, DEV_H, 0,
                              BlackPixel(dpy, screen),
                              WhitePixel(dpy, screen));
    XStoreName(dpy, win, "world at 2x");
    XSelectInput(dpy, win,
                 ExposureMask | ButtonPressMask | KeyPressMask);
    XMapWindow(dpy, win);
    {
        XGCValues gcv;
        memset(&gcv, 0, sizeof gcv);
        gc = XCreateGC(dpy, win, 0, &gcv);
    }
    delivery_init(&d, dpy, win, gc);

    puts("== the world density tour: the delivery half at an explicit "
         "scale (ADR-0129) ==\n");
    printf("raster: %dx%d DEVICE at %d/%d over a %dx%d LOGICAL "
           "world\n", DEV_W, DEV_H, SCALE_NUM, SCALE_DEN, LOG_W, LOG_H);
    printf("delivery: %s\n", d.have_shm ?
           "MIT-SHM (XShmPutImage over a shared segment)" :
           "NO MIT-SHM on this server — XPutImage fallback");
    printf("visual masks: r=%06lx g=%06lx b=%06lx\n",
           d.rmask, d.gmask, d.bmask);
    printf("the oracle: XGetImage reads the window back and compares "
           "EVERY pixel\n\n");

    while (!done) {
        const world_trace *tr;
        int r;

        memset(&s, 0, sizeof(s));
        world_fold(a, fold_state, &s);
        render_frame(a, s.count);
        tr = world_trace_last(a);

        if (steps == 0) {
            /* the first paint: full render, full blit (the window's
             * whole content is new — the natural X11 pattern) */
            world_raster_render(a, raster);
            pack_region(&d, raster, 0, 0, DEV_W, DEV_H);
            blit_region(&d, 0, 0, DEV_W, DEV_H);
            XSync(dpy, False);
            printf("[step 0] count = %d: the full first paint "
                   "(%dx%d blitted)\n", s.count, DEV_W, DEV_H);
        } else {
            /* the damage path: only the trace's regions re-render
             * and re-blit, each mapped logical -> device with the
             * slack the covering law pins */
            printf("[step %d] count = %d: %d damage region(s)\n",
                   steps, s.count, tr ? tr->nregions : 0);
            if (tr && tr->nregions > 0) {
                for (r = 0; r < tr->nregions; r++) {
                    int dx0, dy0, dw, dh;
                    map_damage((int)tr->regions[r][0],
                               (int)tr->regions[r][1],
                               (int)tr->regions[r][2],
                               (int)tr->regions[r][3],
                               &dx0, &dy0, &dw, &dh);
                    world_raster_render_region(a, raster,
                                               dx0, dy0, dw, dh);
                    pack_region(&d, raster, dx0, dy0, dw, dh);
                    blit_region(&d, dx0, dy0, dw, dh);
                    printf("  region %d: logical [%d %d %d %d] -> "
                           "device [%d %d %d %d]: re-rendered, "
                           "re-blitted\n",
                           r, (int)tr->regions[r][0],
                           (int)tr->regions[r][1],
                           (int)tr->regions[r][2],
                           (int)tr->regions[r][3],
                           dx0, dy0, dw, dh);
                }
                XSync(dpy, False);
            } else {
                printf("  (no damage owed — nothing blitted)\n");
            }
        }

        /* THE ORACLE, after every step: the server's framebuffer vs
         * the kernel's raster, every pixel */
        {
            long bad = verify_framebuffer(&d, raster);
            printf("  readback: %s (%d pixels compared)\n",
                   bad == 0 ? "the X server's framebuffer IS the "
                             "raster, byte for byte" :
                   bad < 0 ? "the readback itself refused" :
                   "MISMATCH",
                   DEV_W * DEV_H);
            if (bad != 0) {
                fprintf(stderr, "world_density: readback mismatch "
                        "(%ld pixels)\n", bad);
                return 1;
            }
        }

        steps++;
        if (steps >= max_steps) break;

        /* a real user's events drive the SAME click path (device
         * pixels -> logical via the scale); the scripted tour
         * drives it directly below */
        while (XPending(dpy)) {
            XNextEvent(dpy, &ev);
            if (ev.type == ButtonPress) {
                app_click(a,
                          (double)ev.xbutton.x / (double)SCALE_NUM,
                          (double)ev.xbutton.y / (double)SCALE_NUM);
            } else if (ev.type == KeyPress) {
                char buf[8];
                KeySym ks;
                if (XLookupString(&ev.xkey, buf, sizeof(buf), &ks,
                                  NULL) > 0 && buf[0] == 'q')
                    done = 1;
            }
        }
        app_click(a, 48.0, 70.0);   /* the inc button's center */
    }

    printf("\n== the visible ledger (wall time excluded) ==\n%s",
           world_dump(a));

    delivery_free(&d);
    XFreeGC(dpy, gc);
    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);
    world_raster_free(raster);
    world_close(a);
    return 0;
}
