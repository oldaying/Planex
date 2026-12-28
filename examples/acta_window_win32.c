/*
 * acta_window_win32.c — the Acta kernel's win32 window tour
 * (ADR-0112): the pixel channel's second platform consumer. The
 * SAME consumer pattern as the X11 leg (ADR-0102), one platform
 * over: the kernel stays dependency-free; the window is a
 * CONSUMER of the pixel channel, not a kernel backend.
 *
 * THE LEG'S LAW (the consumer shape, proven twice now): the whole
 * platform surface lives in this one example file — SetDIBitsToDevice
 * drains the raster (through a 32bpp top-down DIB, the raster's
 * 0x00RRGGBB converted to the DIB's BGRA byte order per pixel,
 * honestly), WM_LBUTTONDOWN becomes acta_hit -> acta_command (a
 * click is a command to a typed object, never a coordinate), the
 * fold rebuilds the frame, the raster re-renders (the ladder's
 * regions + rung — ADR-0110's wiring, same as the X11 tour), the
 * window re-blits. The loop is the app's; the acts are the
 * ledger's.
 *
 * THE GOLDEN DISCIPLINE (the platform-independence proof): the app
 * logic — the fold, the frame, the clicks, the ladder costs, the
 * printed lines — mirrors the X11 tour EXACTLY, so the two tours'
 * goldens differ only in the banner line: same session, same
 * ledger bytes, two platforms presenting it. A real user drives
 * the identical path with a mouse; the 'q' key quits early.
 *
 * Build: only on Windows (CMake WIN32_DEMOS behind if(WIN32); the
 * Makefile declares EXAMPLES_WIN32 for the sync gate and builds it
 * under native Windows make). CI (the windows runner) builds it
 * with MSVC /WX, runs the scripted session, and diffs the golden.
 */
#include "planex/acta.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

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
    acta_seq last_cmd;
} app_state;

static void fold_state(void *acc, const acta_entry *e)
{
    app_state *s = (app_state *)acc;
    if (strcmp(e->kind, "count.inc") == 0) s->count++;
    if (strcmp(e->kind, "act.command") == 0) s->last_cmd = e->seq;
}

/* the frame: declared visuals only — the channel invents nothing
 * (the SAME app content as the X11 tour: the ledger bytes match) */
static void render_frame(acta *a, int count)
{
    acta_node *root, *title, *inc, *dec, *status;
    char text[40];

    root = acta_frame_begin(a);
    acta_node_flag(root, "bg", "#F4F1EA");

    title = acta_node_child(root, "label", "title");
    acta_node_rect(title, 8, 8, 260, 24);
    acta_node_flag(title, "bg", "#E8E4DA");
    acta_node_text(title, "the acta window (ADR-0102)");

    inc = acta_node_child(root, "button", "inc");
    acta_node_rect(inc, 24, 56, 48, 28);
    acta_node_flag(inc, "bg", "#2E5E4E");
    acta_node_flag(inc, "fg", "#F4F1EA");
    acta_node_text(inc, "+1");

    dec = acta_node_child(root, "button", "dec");
    acta_node_rect(dec, 88, 56, 48, 28);
    acta_node_flag(dec, "bg", "#8C3B2E");
    acta_node_flag(dec, "fg", "#F4F1EA");
    acta_node_text(dec, "-1");

    status = acta_node_child(root, "label", "status");
    acta_node_rect(status, 8, 180, 200, 20);
    snprintf(text, sizeof(text), "count = %d", count);
    acta_node_text(status, text);

    (void)acta_frame_end(a);
}

/* the app's ONE click path: the wndproc's WM_LBUTTONDOWN handler
 * and the scripted tour call the same function — a click is a
 * typed command on a named object (L6), never a bare coordinate */
static void app_click(acta *a, double x, double y)
{
    const acta_node *hit = acta_hit(a, x, y);
    if (!hit) return;
    {
        const char *path = acta_node_path(hit);
        acta_seq cmd = acta_command(a, path, "activate", x, y);
        if (strcmp(path, "/window/inc") == 0)
            (void)acta_commit(a, "count.inc", "{\"n\":1}", &cmd, 1,
                              ACTA_HUMAN, NULL);
        else if (strcmp(path, "/window/dec") == 0)
            (void)acta_commit(a, "count.dec", "{\"n\":1}", &cmd, 1,
                              ACTA_HUMAN, NULL);
    }
}

/* the wndproc's dispatch targets (the loop owns the session; the
 * proc only compiles events into the same app calls) */
static acta         *g_acta;
static acta_raster  *g_raster;
static unsigned char *g_dib;       /* WIN_W*WIN_H*4, BGRA top-down */
static BITMAPINFO    g_bmi;
static int           g_done;

/* drain the raster into the DIB and present it (the one blit —
 * SetDIBitsToDevice, no Stretch, no GPU: the honest v1, same as
 * the X11 leg's per-pixel XPutImage) */
static void blit(HDC hdc)
{
    int x, y;
    for (y = 0; y < WIN_H; y++)
        for (x = 0; x < WIN_W; x++) {
            uint32_t p = acta_raster_pixel(g_raster, x, y);
            unsigned char *d =
                g_dib + ((size_t)y * WIN_W + (size_t)x) * 4;
            d[0] = (unsigned char)(p & 0xFF);          /* B */
            d[1] = (unsigned char)((p >> 8) & 0xFF);   /* G */
            d[2] = (unsigned char)((p >> 16) & 0xFF);  /* R */
            d[3] = 0;
        }
    SetDIBitsToDevice(hdc, 0, 0, (DWORD)WIN_W, (DWORD)WIN_H,
                      0, 0, 0, (UINT)WIN_H, g_dib, &g_bmi,
                      DIB_RGB_COLORS);
}

static LRESULT CALLBACK wndproc(HWND hwnd, UINT msg, WPARAM wp,
                                LPARAM lp)
{
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        if (hdc) blit(hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN:
        /* the client point arrives packed in lp — unpack to the
         * same doubles the scripted tour hands app_click */
        app_click(g_acta, (double)(short)LOWORD(lp),
                  (double)(short)HIWORD(lp));
        return 0;
    case WM_KEYDOWN:
        if (wp == 'Q') g_done = 1;
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
}

int main(int argc, char **argv)
{
    acta *a = acta_open("window");
    acta_raster *raster = acta_raster_new(WIN_W, WIN_H);
    app_state s = { 0, 0 };
    WNDCLASSA wc;
    HWND hwnd;
    HDC hdc;
    MSG msg;
    int steps = 0, max_steps = 3;

    if (argc > 1) max_steps = atoi(argv[1]);

    if (!raster) {
        fprintf(stderr, "acta_window_win32: no raster\n");
        return 1;
    }
    g_acta = a;
    g_raster = raster;

    /* the DIB: 32bpp BI_RGB, top-down (negative height — the
     * raster's row order, no flip at blit time) */
    g_dib = (unsigned char *)malloc((size_t)WIN_W * WIN_H * 4);
    if (!g_dib) {
        fprintf(stderr, "acta_window_win32: dib alloc failed\n");
        return 1;
    }
    memset(&g_bmi, 0, sizeof(g_bmi));
    g_bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    g_bmi.bmiHeader.biWidth = WIN_W;
    g_bmi.bmiHeader.biHeight = -WIN_H;      /* top-down */
    g_bmi.bmiHeader.biPlanes = 1;
    g_bmi.bmiHeader.biBitCount = 32;
    g_bmi.bmiHeader.biCompression = BI_RGB;
    g_bmi.bmiHeader.biSizeImage = (DWORD)(WIN_W * WIN_H * 4);

    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = wndproc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.lpszClassName = "acta_window_win32";
    wc.hCursor = LoadCursorA(NULL, (LPCSTR)IDC_ARROW);
    if (!RegisterClassA(&wc)) {
        fprintf(stderr, "acta_window_win32: register class failed\n");
        return 1;
    }
    hwnd = CreateWindowExA(0, "acta_window_win32",
                           "acta window (win32)",
                           WS_OVERLAPPEDWINDOW,
                           CW_USEDEFAULT, CW_USEDEFAULT,
                           WIN_W, WIN_H,
                           NULL, NULL, wc.hInstance, NULL);
    if (!hwnd) {
        fprintf(stderr, "acta_window_win32: create window failed\n");
        return 1;
    }
    ShowWindow(hwnd, SW_SHOWNORMAL);
    hdc = GetDC(hwnd);
    if (!hdc) {
        fprintf(stderr, "acta_window_win32: no dc\n");
        return 1;
    }

    puts("== the Acta window: the pixel channel's win32 consumer "
         "(ADR-0112) ==\n");

    while (!g_done) {
        /* render + blit the current state (state is a FRESH fold
         * each frame — the accumulator must not carry across
         * iterations; state ≡ fold, not state += fold) */
        const acta_trace *tr;
        double cost;
        acta_lod lod;
        int r;

        memset(&s, 0, sizeof(s));
        acta_fold(a, fold_state, &s);
        render_frame(a, s.count);

        /* the ladder, wired (ADR-0110): the app declares its
         * budget and cost model; the tour's costs are DECLARED
         * (deterministic for the golden). The rung decides HOW
         * MUCH renders; the damage regions decide WHERE. */
        cost = COSTS[steps % 3];
        lod = acta_budget_decide(BUDGET_MS, cost);
        tr = acta_trace_last(a);
        if (lod == ACTA_LOD_STALE) {
            printf("[ladder] step %d: cost %.1fms over 4x budget "
                   "-- frame DROPPED (the last raster stays)\n",
                   steps, cost);
        } else if (tr && tr->nregions > 0) {
            for (r = 0; r < tr->nregions; r++)
                acta_raster_render_lod(a, raster,
                                       (int)tr->regions[r][0],
                                       (int)tr->regions[r][1],
                                       (int)tr->regions[r][2],
                                       (int)tr->regions[r][3], lod);
            printf("[ladder] step %d: cost %.1fms -> rung %d, "
                   "%d region(s) re-rendered, %d node(s) walked\n",
                   steps, cost, (int)lod, tr->nregions,
                   acta_raster_walked(raster));
        } else {
            acta_raster_render_lod(a, raster, -1, -1, -1, -1, lod);
            printf("[ladder] step %d: cost %.1fms -> rung %d, full "
                   "canvas, %d node(s) walked\n",
                   steps, cost, (int)lod,
                   acta_raster_walked(raster));
        }
        blit(hdc);

        printf("[window] step %d: count = %d\n", steps, s.count);
        steps++;
        if (steps >= max_steps) break;

        /* the scripted tour drives the app's own click path; a
         * real user's click arrives through the same function
         * (drain pending messages first, then act) */
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) g_done = 1;
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        if (g_done) break;
        app_click(a, 48.0, 70.0);       /* the inc button's center */
    }

    printf("\n== the visible ledger (wall time excluded) ==\n%s",
           acta_dump(a));

    ReleaseDC(hwnd, hdc);
    DestroyWindow(hwnd);
    free(g_dib);
    acta_raster_free(raster);
    acta_close(a);
    return 0;
}
