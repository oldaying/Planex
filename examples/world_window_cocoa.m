/*
 * world_window_cocoa.m — the world kernel's cocoa window tour
 * (ADR-0113): the pixel channel's third platform consumer, and
 * the window leg's last. The SAME consumer pattern as the X11 leg
 * (ADR-0102) and the win32 leg (ADR-0112): the kernel stays
 * dependency-free; the window is a CONSUMER of the pixel channel,
 * not a kernel backend.
 *
 * THE LEG'S LAW (the consumer shape, proven three times): the app
 * logic — the fold, the frame, the typed clicks, the ladder wiring
 * — mirrors the X11 and win32 tours EXACTLY, so all three tours'
 * goldens differ only in the banner line: the same session, the
 * same ledger bytes, three platforms presenting it. The platform
 * surface is one blit (the raster's 0x00RRGGBB converted to an
 * RGBA bitmap, wrapped in a CGContext, drawn as a CGImage in
 * drawRect:) and one event pump (nextEventMatchingMask with a
 * distant past date — the XPending/PeekMessage analogue).
 *
 * THE LANGUAGE: the C parts are plain C17 (the same helpers the
 * other tours use); the ObjC parts are the thin platform wrapper
 * (one NSView subclass that blits and forwards mouseDown, one
 * NSWindow, one pump). The file is .m because NSWindow needs
 * Objective-C; the kernel knows nothing about it.
 *
 * Build: only on macOS (CMake COCOA_DEMOS behind if(APPLE) with
 * OBJC enabled; the Makefile declares EXAMPLES_COCOA and builds it
 * under Darwin). CI's macos runner builds it with clang -Werror,
 * runs the scripted session, and diffs the golden.
 */
#include "planex/world.h"

#import <Cocoa/Cocoa.h>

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

/* the frame: declared visuals only — the channel invents nothing
 * (the SAME app content as the X11 and win32 tours: the ledger
 * bytes match) */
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

/* the app's ONE click path: the view's mouseDown handler and the
 * scripted tour call the same function — a click is a typed
 * command on a named object (L6), never a bare coordinate. Cocoa's
 * view coordinate system is flipped (origin bottom-left); the
 * raster's is top-left — the flip happens exactly here, once. */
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

/* ---- the thin ObjC wrapper -------------------------------------- */

static world         *g_world;
static world_raster  *g_raster;
static int           g_done;
static unsigned char *g_rgba;      /* WIN_W*WIN_H*4, RGBA */

/* the view: blits the raster, forwards clicks (flipping the
 * coordinate system — the raster is top-left origin, the view is
 * bottom-left). */
@interface WorldView : NSView
@end

@implementation WorldView

- (void)drawRect:(NSRect)dirty
{
    (void)dirty;
    CGContextRef ctx =
        [[NSGraphicsContext currentContext] CGContext];
    if (!ctx) return;

    /* the raster's 0x00RRGGBB -> the buffer's RGBA bytes */
    {
        int x, y;
        for (y = 0; y < WIN_H; y++)
            for (x = 0; x < WIN_W; x++) {
                uint32_t p = world_raster_pixel(g_raster, x, y);
                unsigned char *d =
                    g_rgba + ((size_t)y * WIN_W + (size_t)x) * 4;
                d[0] = (unsigned char)((p >> 16) & 0xFF);  /* R */
                d[1] = (unsigned char)((p >> 8) & 0xFF);   /* G */
                d[2] = (unsigned char)(p & 0xFF);          /* B */
                d[3] = 0xFF;                              /* A */
            }
    }
    {
        /* wrap the buffer as a CGImage (32bpp RGBA, big-endian
         * byte order — memory bytes are R,G,B,A) and draw it
         * flipped into the view's bottom-left coordinates */
        CGContextRef bmp = CGBitmapContextCreate(
            g_rgba, (size_t)WIN_W, (size_t)WIN_H, 8,
            (size_t)WIN_W * 4,
            CGColorSpaceCreateDeviceRGB(),
            kCGBitmapByteOrder32Big | kCGImageAlphaNoneSkipLast);
        if (bmp) {
            CGImageRef img = CGBitmapContextCreateImage(bmp);
            if (img) {
                CGRect r = CGRectMake(0.0, 0.0,
                                      (CGFloat)WIN_W, (CGFloat)WIN_H);
                CGContextSaveGState(ctx);
                CGContextTranslateCTM(ctx, 0.0, r.size.height);
                CGContextScaleCTM(ctx, 1.0, -1.0);
                CGContextDrawImage(ctx, r, img);
                CGContextRestoreGState(ctx);
                CGImageRelease(img);
            }
            CGContextRelease(bmp);
        }
    }
}

- (void)mouseDown:(NSEvent *)ev
{
    NSPoint pt = [self convertPoint:[ev locationInWindow]
                           fromView:nil];
    /* flip: the raster's top-left origin, the view's bottom-left */
    app_click(g_world, (double)pt.x,
              (double)(WIN_H - (int)pt.y));
}

- (void)keyDown:(NSEvent *)ev
{
    if ([[ev charactersIgnoringModifiers] isEqualToString:@"q"])
        g_done = 1;
}

@end

int main(int argc, char **argv)
{
    world *a = world_open("window");
    world_raster *raster = world_raster_new(WIN_W, WIN_H);
    app_state s = { 0, 0 };
    NSApplication *app;
    NSWindow *win;
    WorldView *view;
    int steps = 0, max_steps = 3;

    if (argc > 1) max_steps = atoi(argv[1]);
    (void)argc; (void)argv;        /* the tour is scripted */

    if (!raster) {
        fprintf(stderr, "world_window_cocoa: no raster\n");
        return 1;
    }
    g_world = a;
    g_raster = raster;
    g_rgba = (unsigned char *)malloc((size_t)WIN_W * WIN_H * 4);
    if (!g_rgba) {
        fprintf(stderr, "world_window_cocoa: rgba alloc failed\n");
        return 1;
    }

    app = [NSApplication sharedApplication];
    [app setActivationPolicy:NSApplicationActivationPolicyRegular];

    view = [[WorldView alloc]
        initWithFrame:NSMakeRect(0.0, 0.0,
                                 (CGFloat)WIN_W, (CGFloat)WIN_H)];
    win = [[NSWindow alloc]
        initWithContentRect:NSMakeRect(0.0, 0.0,
                                       (CGFloat)WIN_W, (CGFloat)WIN_H)
                  styleMask:NSWindowStyleMaskTitled
                    backing:NSBackingStoreBuffered
                      defer:NO];
    [win setTitle:@"world window (cocoa)"];
    [win setContentView:view];
    [win makeKeyAndOrderFront:nil];
    [app activateIgnoringOtherApps:YES];

    puts("== the world window: the pixel channel's cocoa consumer "
         "(ADR-0113) ==\n");

    while (!g_done) {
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

        /* the ladder, wired (ADR-0110): the app declares its
         * budget and cost model; the tour's costs are DECLARED
         * (deterministic for the golden). The rung decides HOW
         * MUCH renders; the damage regions decide WHERE. */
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
        [view setNeedsDisplay:YES];
        [view displayIfNeeded];

        printf("[window] step %d: count = %d\n", steps, s.count);
        steps++;
        if (steps >= max_steps) break;

        /* the scripted tour drives the app's own click path; a
         * real user's click arrives through the same function
         * (drain pending events first, then act) */
        for (;;) {
            NSEvent *ev = [app nextEventMatchingMask:NSEventMaskAny
                                            untilDate:[NSDate distantPast]
                                               inMode:NSDefaultRunLoopMode
                                              dequeue:YES];
            if (!ev) break;
            [app sendEvent:ev];
        }
        if (g_done) break;
        app_click(a, 48.0, 70.0);       /* the inc button's center */
    }

    printf("\n== the visible ledger (wall time excluded) ==\n%s",
           world_dump(a));

    [win close];
    free(g_rgba);
    world_raster_free(raster);
    world_close(a);
    return 0;
}
