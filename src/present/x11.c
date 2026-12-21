/*
 * x11.c — X11 window backend for Planex Stage 5
 *
 * Stage 5: XShm (MIT-SHM) shared memory optimization.
 * - If XShmQueryExtension returns true: use XShmCreateImage +
 *   XShmPutImage (zero-copy: X server reads from shared memory)
 * - Else: fall back to XPutImage (Stage 2 behavior)
 *
 * The framebuffer (px_fb) still stores RGBA. We convert RGBA → BGRX
 * into the shared memory segment before XShmPutImage. This is the
 * same conversion as Stage 2, but the resulting pixels are read by
 * the X server directly from shared memory (no IPC copy).
 *
 * Net speedup: 1 less memcpy per frame for the XPutImage path.
 * For a 1024x768 window at 60fps, this saves ~150MB/s of memory
 * bandwidth — significant for large windows.
 *
 * Stage 2 limitations still apply (no resize, no IME, no DPI, etc.).
 */
#define _POSIX_C_SOURCE 200809L
#include <X11/Xlocale.h>
#include "planex/window.h"
#include "planex/fb.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/extensions/XShm.h>
#include <sys/ipc.h>
#include <sys/shm.h>

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <locale.h>
#include <time.h>

/* v0.10 (ADR-0069): XInput2 touch — the runtime library (libXi.so.6)
 * is present on target systems but NOT its development headers, and
 * the build must not gain a new dependency. So: the FIVE structs/
 * constants XI2's protocol needs are declared here minimally (the
 * XInput2 protocol spec — freedesktop.org xi2 — byte-compatible
 * layout), and the FOUR entry points are resolved via dlopen at
 * window creation. No XI2 server -> touch legs never fire, every
 * other path unchanged (the zero-dependency rule holds). */
#include <dlfcn.h>

/* v0.10 (ADR-0069): the five XI2 wire constants — evtype numbers and
 * the two mask bytes TouchBegin/Update/End actually live in. The
 * canonical encoding (XInput2.h's XISetMask): bit index = evtype-16,
 * laid out little-endian across the mask bytes AFTER the deviceid
 * byte. TouchBegin=18 → bit 2 → byte 0 bit 2; TouchUpdate=19 → bit 3
 * → byte 0 bit 3; TouchEnd=20 → bit 4 → byte 1 bit 0. (The first
 * audit round had all three in mask[0]=0x1C — that is the
 * HierarchyChanged/ButtonPress band, which is why no touch ever
 * arrived even against a real XI2 server.) */
#define PX_XI_TOUCHBEGIN 18
#define PX_XI_TOUCHUPDATE 19
#define PX_XI_TOUCHEND    20

/* v0.10.2: the wire layout, byte-exact per XI2proto.h's xXIDeviceEvent
 * (the audit's layout probe). The old declaration modelled the
 * xlib-side XIDeviceEvent with pointer-width fields as ints — on
 * 64-bit every read past evtype landed 4 bytes early (detail read
 * +52 where the wire has +16, event_x +64 vs +40), so a real touch
 * event decoded garbage. The WIRE struct is fixed-width; XGetEventData
 * hands us exactly these bytes. */
#include <stdint.h>
typedef struct {
    uint8_t  type;            /* GenericEvent (35) */
    uint8_t  extension;       /* the XI opcode */
    uint16_t sequenceNumber;
    uint32_t length;          /* 4-byte units after the 32-byte header */
    uint16_t evtype;          /* XI_TouchBegin=18 / Update=19 / End=20 */
    uint16_t deviceid;
    uint32_t time;
    uint32_t detail;          /* touch id */
    uint32_t root;            /* Window (card32 on the wire) */
    uint32_t event;
    uint32_t child;
    int32_t  root_x;          /* FP1616 fixed point (x * 65536) */
    int32_t  root_y;
    int32_t  event_x;         /* window-local, FP1616 */
    int32_t  event_y;
    uint16_t buttons_len;
    uint16_t valuators_len;
    uint16_t sourceid;
    uint16_t pad0;
    uint32_t flags;
} px_xi_touch_event;

typedef struct { int type; void* extension; int evtype; } px_xi_gevent;
typedef struct { int deviceid; int mask_len; unsigned char* mask; } px_xi_eventmask;
typedef int  (*pxfn_XIQueryVersion)(Display*, int*, int*);
typedef int  (*pxfn_XISelectEvents)(Display*, Window, px_xi_eventmask*, int);
typedef Bool (*pxfn_XGetExtensionVersion)(Display*, _Xconst char*);
typedef void (*pxfn_XIFreeDeviceInfo)(void*);

/* v0.10 (ADR-0064): clipboard helpers — strdup kept local to this file. */
static char* px_strdup_x11(const char* s);

/* v0.10.2 (ADR-0091): the process-shared Display connection (see
 * px_window_new) and its refcount. Statics at file scope so the
 * release helper and the constructor agree on the same storage. */
static Display* x11_shared_display = NULL;
static int      x11_shared_count  = 0;
static void x11_display_release(px_window* w);
/* v0.10.2 (ADR-0091): the process-wide window list (see the struct's
 * registry fields). Doubly-linked for O(1) removal. */
static px_window* x11_window_head = NULL;
static px_window* registry_find(Window xwin);
static char* px_strdup_x11_n(const char* s, unsigned long n);
/* v0.10 (ADR-0069): XI2 extension opcode lookup (defined later). */
static int xi_opcode(const px_window* w);

struct px_window {
    Display*     display;
    bool         display_owned;  /* v0.10.2: shared connection — only the
                                  * LAST window out closes it (refcount) */
    Window       window;
    /* v0.10.2 (ADR-0091): process-wide window registry — the shared
     * connection delivers EVERY window's events to whoever reads it;
     * the clipboard pump needs owner-window lookup by X window id. */
    px_window*   registry_next;
    px_window**  registry_pprev;
    GC           gc;
    int          screen;
    int          width;           /* logical width (CSS pixels) */
    int          height;          /* logical height (CSS pixels) */
    double       scale;          /* DPI scale: 1.0 = normal, 2.0 = Retina */
    px_fb*       fb;              /* allocated at physical size (logical * scale) */
    bool         should_close;
    bool         visible;

    /* XImage (wraps either shared memory or local buffer) */
    XImage*      image;
    char*        image_data;

    /* XShm state */
    bool         shm_available;
    XShmSegmentInfo shm_info;

    /* Resize callback */
    px_resize_callback on_resize_cb;
    void*              on_resize_user;

    /* XIM / XIC for IME input (Stage 9) */
    XIM          xim;
    XIC          xic;
    bool         ime_active;

    /* v0.10 (ADR-0068): runtime title storage — the current title,
     * NUL-terminated UTF-8; set_title updates it AND both X cards. */
    char*        title;

    /* v0.10 (ADR-0069): XInput2 via dlopen — the libXi handle and the
     * two resolved entry points. NULL/NULL when no XI2 (or dlopen
     * refused): touch events never arrive; everything else unchanged. */
    void*        xi_lib;
    pxfn_XIQueryVersion  xi_query_version;
    pxfn_XISelectEvents  xi_select_events;
    bool         xi_touch_selected;

    /* v0.10.2 (ADR-0091): the one-slot injection queue px_test_inject_event
     * fills (the SAME contract headless/win32 implement — one inject,
     * one poll; a second inject before the first poll is refused).
     * Needed because test_preedit links against EVERY backend, and x11
     * was the one that shipped without it (undefined reference — the
     * make-track x11 blind spot the repository audit caught). */
    px_event     queued_event;
    bool         has_queued;

    /* v0.10.2 (ADR-0091): the deferred X event slot — events the
     * synchronous clipboard wait pulled off the wire that belong to
     * the app's pump (mouse/key of another window etc.); poll_event
     * drains this BEFORE reading the X wire, preserving order. */
    XEvent       deferred;
    bool         has_deferred;

    /* Clipboard ownership (v0.10, ADR-0064 — ICCCM selection) */
    char*        clip_text;        /* our offered content, NUL-terminated UTF-8 */
    char*        prim_text;        /* v0.10.1 (ADR-0076): PRIMARY's own content —
                                      * independent of clip_text (owning one never
                                      * affects the other; the two selections are
                                      * separate atoms and separate state). */
    Atom         clip_atom;        /* CLIPBOARD */
    Atom         prim_atom;        /* PRIMARY (v0.10.1, ADR-0076) */
    Atom         clip_utf8;        /* UTF8_STRING target atom (cached) */
    Atom         clip_text_atom;   /* TEXT/COMPOUND_TEXT fallback target */
};

/* ============================================================
 * Backend info
 * ============================================================ */

const char* px_window_backend_name(void) {
    return "X11";
}

/* ============================================================
 * DPI scale detection (Stage 15)
 *
 * X11 doesn't have a universal DPI API. We use the screen's
 * millimeter dimensions + pixel count to compute DPI:
 *   dpi = pixels / (mm / 25.4)
 *   scale = dpi / 96.0
 *
 * If XRandR is available we could use it for per-monitor DPI,
 * but for Stage 15 the screen-level DPI is sufficient.
 * ============================================================ */

static double detect_dpi_scale(Display* display, int screen) {
    int width_px = DisplayWidth(display, screen);
    int width_mm = DisplayWidthMM(display, screen);
    if (width_mm <= 0) return 1.0;
    double dpi = (double)width_px / ((double)width_mm / 25.4);
    double scale = dpi / 96.0;
    /* Clamp to reasonable range */
    if (scale < 0.5) scale = 0.5;
    if (scale > 4.0) scale = 4.0;
    /* Round to nearest 0.25 to avoid fractional pixel issues */
    scale = ((int)(scale * 4.0 + 0.5)) / 4.0;
    if (scale < 1.0) scale = 1.0;  /* don't upscale below 1x */
    return scale;
}

/* Compute physical size from logical + scale */
static int phys_w(const px_window* w) { return (int)(w->width * w->scale); }
static int phys_h(const px_window* w) { return (int)(w->height * w->scale); }

/* ============================================================
 * Window lifecycle
 * ============================================================ */

/* v0.10.2 (ADR-0091): refcounted release of the shared connection —
 * the LAST window out runs the teardown (XCloseDisplay after the
 * libXi dlclose ordering documented at the call site). */
static void x11_display_release(px_window* w) {
    if (!w || !w->display) return;
    if (x11_shared_count > 0) x11_shared_count--;
    if (x11_shared_count == 0 && w->display) {
        XCloseDisplay(w->display);
        x11_shared_display = NULL;
        w->display = NULL;
    }
}

px_window* px_window_new(int width, int height, const char* title) {
    if (width <= 0 || height <= 0) return NULL;

    px_window* w = (px_window*)calloc(1, sizeof(px_window));
    if (!w) return NULL;

    /* v0.10.2 (ADR-0091): ONE Display connection per PROCESS, shared
     * by every window — the standard X11 client shape (GTK/SDL both).
     * Per-window connections broke same-process selection transfers:
     * the requestor's get_text waits on ITS connection while the
     * owner's SelectionRequest arrives on the owner's — the reply
     * dance deadlocks (the audit's D4). A shared connection also
     * halves the socket count for multi-window apps. Refcounted:
     * the LAST px_window_free closes it. */
    if (!x11_shared_display) {
        x11_shared_display = XOpenDisplay(NULL);
        if (!x11_shared_display) {
            fprintf(stderr, "Planex X11: cannot open display (set $DISPLAY)\n");
            free(w);
            return NULL;
        }
    }
    w->display = x11_shared_display;
    w->display_owned = false;   /* freed by the LAST window out */
    x11_shared_count++;

    w->screen = DefaultScreen(w->display);
    w->width  = width;             /* logical size */
    w->height = height;
    w->should_close = false;
    w->visible = false;

    /* Stage 15: detect DPI scale */
    w->scale = detect_dpi_scale(w->display, w->screen);
    fprintf(stderr, "Planex X11: DPI scale = %.2f\n", w->scale);

    /* Check XShm availability */
    int major, minor, ignore;
    Bool pixmaps_ok;
    w->shm_available = false;
    if (XShmQueryExtension(w->display) &&
        XShmQueryVersion(w->display, &major, &minor, &pixmaps_ok)) {
        /* Test if we can actually create a shared memory segment */
        /* (some X servers report extension but reject shm) */
        w->shm_available = true;
        fprintf(stderr, "Planex X11: XShm available (v%d.%d, pixmaps=%d)\n",
                major, minor, pixmaps_ok);
    } else {
        fprintf(stderr, "Planex X11: XShm not available, using XPutImage\n");
    }
    (void)ignore;

    Window root = RootWindow(w->display, w->screen);
    unsigned long black = BlackPixel(w->display, w->screen);

    w->window = XCreateSimpleWindow(
        w->display, root,
        0, 0, (unsigned)width, (unsigned)height,
        0, black, black);

    if (title) XStoreName(w->display, w->window, title);

    /* v0.10 (ADR-0066): EWMH window metadata — the freedesktop
     * Extended Window Manager Hints spec's minimum set a well-behaved
     * client sets: _NET_WM_NAME (UTF-8 title; the spec's replacement
     * for the legacy WM_NAME above, which EWMH-compliant WMs prefer)
     * and _NET_WM_WINDOW_TYPE (NORMAL — the spec's type that WMs route
     * for decoration/focus policy). Both are change-props on the
     * root's client-list bookkeeping; a WM that ignores EWMH simply
     * keeps the legacy WM_NAME. */
    {
        Atom utf8_type = XInternAtom(w->display, "UTF8_STRING", False);
        Atom net_wm_name = XInternAtom(w->display, "_NET_WM_NAME", False);
        if (net_wm_name != None && title) {
            XChangeProperty(w->display, w->window, net_wm_name, utf8_type,
                            8, PropModeReplace, (const unsigned char*)title,
                            (int)strlen(title));
        }
        Atom net_wm_type = XInternAtom(w->display, "_NET_WM_WINDOW_TYPE", False);
        Atom type_normal = XInternAtom(w->display, "_NET_WM_WINDOW_TYPE_NORMAL", False);
        if (net_wm_type != None && type_normal != None) {
            XChangeProperty(w->display, w->window, net_wm_type, XA_ATOM,
                            32, PropModeReplace,
                            (const unsigned char*)&type_normal, 1);
        }
    }

    XSelectInput(w->display, w->window,
        ExposureMask | KeyPressMask | KeyReleaseMask |
        ButtonPressMask | ButtonReleaseMask | PointerMotionMask |
        StructureNotifyMask);  /* ConfigureNotify comes via this */

    /* v0.10.2 (ADR-0091): register in the process-wide list — the
     * shared connection's clipboard pump needs owner lookup. */
    w->registry_next = x11_window_head;
    w->registry_pprev = &x11_window_head;
    if (x11_window_head) x11_window_head->registry_pprev = &w->registry_next;
    x11_window_head = w;

    w->gc = XCreateGC(w->display, w->window, 0, NULL);

    /* Stage 15: allocate fb at physical resolution (logical * scale) */
    int pw = phys_w(w);
    int ph = phys_h(w);
    w->fb = px_fb_new(pw, ph);
    if (!w->fb) {
        fprintf(stderr, "Planex X11: cannot create framebuffer\n");
        XFreeGC(w->display, w->gc);
        XDestroyWindow(w->display, w->window);
        x11_display_release(w);   /* shared: closes only at count 0 */
        free(w);
        return NULL;
    }

    /* Allocate BGRX image buffer at physical resolution (Stage 15) */
    int img_w = phys_w(w);
    int img_h = phys_h(w);
    size_t buf_size = (size_t)img_w * (size_t)img_h * 4;
    Visual* vis = DefaultVisual(w->display, w->screen);
    int depth = DefaultDepth(w->display, w->screen);

    if (w->shm_available) {
        /* Try XShmCreateImage + shared memory segment */
        w->image = XShmCreateImage(
            w->display,
            vis,
            (unsigned)depth,
            ZPixmap,
            NULL,
            &w->shm_info,
            (unsigned)img_w, (unsigned)img_h);
        if (w->image) {
            /* Allocate shared memory segment of the right size */
            w->shm_info.shmid = shmget(IPC_PRIVATE, (size_t)w->image->bytes_per_line * (size_t)w->image->height,
                                        IPC_CREAT | 0777);
            if (w->shm_info.shmid >= 0) {
                w->shm_info.shmaddr = (char*)shmat(w->shm_info.shmid, NULL, 0);
                if (w->shm_info.shmaddr != (char*)-1) {
                    w->shm_info.readOnly = False;
                    w->image->data = w->shm_info.shmaddr;
                    w->image_data = w->shm_info.shmaddr;  /* alias for present() */

                    if (XShmAttach(w->display, &w->shm_info) == 0) {
                        /* Attach failed — fall back to non-shared path */
                        shmdt(w->shm_info.shmaddr);
                        shmctl(w->shm_info.shmid, IPC_RMID, NULL);
                        XDestroyImage(w->image);
                        w->image = NULL;
                        w->shm_available = false;
                    } else {
                        /* Fully synced so X server has attached before we use */
                        XSync(w->display, False);
                        /* Mark segment for deletion now — it stays alive until
                         * we detach, but is auto-cleaned after. */
                        shmctl(w->shm_info.shmid, IPC_RMID, NULL);
                    }
                } else {
                    /* shmat failed — fall back */
                    shmctl(w->shm_info.shmid, IPC_RMID, NULL);
                    XDestroyImage(w->image);
                    w->image = NULL;
                    w->shm_available = false;
                }
            } else {
                /* shmget failed — fall back */
                XDestroyImage(w->image);
                w->image = NULL;
                w->shm_available = false;
            }
        } else {
            w->shm_available = false;
        }

        if (!w->shm_available) {
            fprintf(stderr, "Planex X11: XShm init failed, falling back to XPutImage\n");
        }
    }

    if (!w->image) {
        /* Stage 2 fallback: local BGRX buffer */
        w->image_data = (char*)malloc(buf_size);
        if (!w->image_data) {
            px_fb_free(w->fb);
            XFreeGC(w->display, w->gc);
            XDestroyWindow(w->display, w->window);
            x11_display_release(w);   /* shared: closes only at count 0 */
            free(w);
            return NULL;
        }
        memset(w->image_data, 0, buf_size);

        w->image = XCreateImage(
            w->display, vis, (unsigned)depth,
            ZPixmap, 0,
            w->image_data,
            (unsigned)img_w, (unsigned)img_h,
            32, img_w * 4);
        if (!w->image) {
            fprintf(stderr, "Planex X11: XCreateImage failed\n");
            free(w->image_data);
            px_fb_free(w->fb);
            XFreeGC(w->display, w->gc);
            XDestroyWindow(w->display, w->window);
            x11_display_release(w);   /* shared: closes only at count 0 */
            free(w);
            return NULL;
        }
    }

    /* Subscribe to WM_DELETE_WINDOW */
    Atom wm_delete_window = XInternAtom(w->display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(w->display, w->window, &wm_delete_window, 1);

    /* Stage 9: Initialize XIM (X Input Method) for IME support.
     * This is best-effort — if XIM fails (no IME server, no locale),
     * we just fall back to plain XLookupString for ASCII. */
    w->xim = NULL;
    w->xic = NULL;
    w->ime_active = false;

    /* v0.10 (ADR-0064): clipboard atoms cached once; ownership starts
     * at "not owning" (clip_text == NULL). */
    w->clip_text = NULL;
    w->prim_text = NULL;
    w->clip_atom      = XInternAtom(w->display, "CLIPBOARD", False);
    w->prim_atom      = XInternAtom(w->display, "PRIMARY", False);
    w->clip_utf8      = XInternAtom(w->display, "UTF8_STRING", False);
    w->clip_text_atom = XInternAtom(w->display, "TEXT", False);

    /* v0.10 (ADR-0068): title storage starts at the creation title;
     * empty string when none given (the title() read contract). */
    w->title = px_strdup_x11(title ? title : "");

    /* v0.10 (ADR-0069): XInput2 touch via dlopen — best-effort, the
     * zero-dependency rule intact. No XI2 (headless Xvfb, X servers
     * without the extension) → no touch events, everything else runs. */
    /* RTLD_GLOBAL, NOT RTLD_LOCAL: Xlib's GenericEvent cookie path
     * dispatches through the extension's registered event hooks —
     * libXi registers those into Xlib at load. A LOCAL-loaded libXi
     * is invisible to Xlib's extension table; the first generic
     * event then jumps through a dead hook (segfault EXEC-on-NX at a
     * libXi data address — the crash the Xvfb degrade probe found).
     * GLOBAL leaks libXi's symbols app-wide: acceptable — libXi is
     * a standard system library every X app already shares. */
    w->xi_lib = dlopen("libXi.so.6", RTLD_LAZY | RTLD_GLOBAL);
    if (w->xi_lib) {
        /* dlsym returns void*; converting object->function pointer is
         * the one conversion ISO C forbids but POSIX requires. Bridge it
         * through a union (the standard-C type-pun for this exact case)
         * so -Wpedantic stays silent without hiding the conversion. */
        union { void* o; pxfn_XIQueryVersion f; } qv;
        union { void* o; pxfn_XISelectEvents f; } se;
        qv.o = dlsym(w->xi_lib, "XIQueryVersion");
        se.o = dlsym(w->xi_lib, "XISelectEvents");
        w->xi_query_version = qv.f;
        w->xi_select_events = se.f;
        if (w->xi_query_version && w->xi_select_events) {
            int major = 2, minor = 2;
            if (w->xi_query_version(w->display, &major, &minor) != Success) {
                /* The server has XI, maybe not 2.2 (touch needs 2.2). */
                w->xi_query_version = NULL;
                w->xi_select_events = NULL;
            } else {
                /* Select master-device touch events on our window. The
                 * event mask layout: 1 byte deviceid + mask_len bytes
                 * little-endian bits. XIAllMasterDevices is 1 (the
                 * spec's constant). Bit index = evtype - 16 per
                 * XISetMask: TouchBegin=18 → byte 0 bit 2 (0x04);
                 * TouchUpdate=19 → byte 0 bit 3 (0x08); TouchEnd=20
                 * → byte 1 bit 0 (0x01). (v0.10.2 fix: the old
                 * mask[0]=0x1C selected HierarchyChanged and the
                 * button band — never touch — a silent no-op against
                 * every XI2 server.) */
                unsigned char mask[4] = {0, 0, 0, 0};
                mask[0] = 0x04 | 0x08;   /* TouchBegin + TouchUpdate */
                mask[1] = 0x01;          /* TouchEnd */
                px_xi_eventmask em;
                em.deviceid = 1;          /* XIAllMasterDevices */
                em.mask_len = 1;
                em.mask = mask;
                if (w->xi_select_events(w->display, w->window, &em, 1) == Success) {
                    w->xi_touch_selected = true;
                }
            }
        }
    } else {
        w->xi_query_version = NULL;
        w->xi_select_events = NULL;
    }
    w->xi_touch_selected = w->xi_touch_selected;

    /* Set locale (required for XIM to work with CJK) */
    if (!setlocale(LC_CTYPE, "")) {
        /* try common CJK locales */
        setlocale(LC_CTYPE, "en_US.UTF-8");
    }

    w->xim = XOpenIM(w->display, NULL, NULL, NULL);
    if (w->xim) {
        XIMStyle style = 0;
        XIMStyles* styles = NULL;
        if (XGetIMValues(w->xim, XNQueryInputStyle, &styles, NULL) == NULL && styles) {
            /* Prefer Root preedit — simplest, works everywhere */
            for (int i = 0; i < styles->count_styles; i++) {
                if (styles->supported_styles[i] == (XIMPreeditNothing | XIMStatusNothing)) {
                    style = styles->supported_styles[i];
                    break;
                }
            }
            XFree(styles);
        }
        if (style == 0) {
            /* No root style — close IM, fall back to non-IME */
            XCloseIM(w->xim);
            w->xim = NULL;
        } else {
            w->xic = XCreateIC(w->xim,
                                XNInputStyle,    style,
                                XNClientWindow, w->window,
                                XNFocusWindow,   w->window,
                                NULL);
            if (!w->xic) {
                XCloseIM(w->xim);
                w->xim = NULL;
            }
        }
    }
    /* If XIM init failed, w->xic is NULL — KeyPress handler falls
     * back to XLookupString for ASCII. */

    /* Stage 6: window is resizable. Set a reasonable minimum size. */
    XSizeHints hints = {0};
    hints.flags = PMinSize;
    hints.min_width  = 64;
    hints.min_height = 48;
    XSetNormalHints(w->display, w->window, &hints);

    return w;
}

void px_window_on_resize(px_window* w, px_resize_callback cb, void* user) {
    if (!w) return;
    w->on_resize_cb   = cb;
    w->on_resize_user = user;
}

int px_window_width(const px_window* w)  { return w ? w->width  : 0; }
int px_window_height(const px_window* w) { return w ? w->height : 0; }
double px_window_scale(const px_window* w) { return w ? w->scale : 1.0; }
int px_window_fb_width(const px_window* w) { return w ? phys_w(w) : 0; }
int px_window_fb_height(const px_window* w) { return w ? phys_h(w) : 0; }

void px_window_free(px_window* w) {
    if (!w) return;
    /* v0.10.2 (ADR-0091): deregister FIRST — after teardown the node
     * must not be reachable by the clipboard pump. */
    if (w->registry_pprev) {
        *w->registry_pprev = w->registry_next;
        if (w->registry_next) w->registry_next->registry_pprev = w->registry_pprev;
        w->registry_next = NULL;
        w->registry_pprev = NULL;
    }
    if (w->image) {
        if (w->shm_available) {
            XShmDetach(w->display, &w->shm_info);
            shmdt(w->shm_info.shmaddr);
            w->image->data = NULL;
            XDestroyImage(w->image);
        } else {
            w->image->data = NULL;
            XDestroyImage(w->image);
            free(w->image_data);
        }
    }
    free(w->title);   /* v0.10: the runtime-title storage */

    /* v0.10: drop clipboard ownership (if any) before teardown — an
     * owner window that vanishes without disowning leaves the X server
     * with a dead selection owner (ICCCM's broken-owner case); the
     * X server recovers, but politely handing it back is free. */
    if (w->clip_text) {
        XSetSelectionOwner(w->display, w->clip_atom, None, CurrentTime);
        free(w->clip_text);
        w->clip_text = NULL;
    }
    if (w->prim_text) {   /* v0.10.1 (ADR-0076) */
        XSetSelectionOwner(w->display, w->prim_atom, None, CurrentTime);
        free(w->prim_text);
        w->prim_text = NULL;
    }
    /* Stage 9: destroy XIC + XIM */
    if (w->xic) XDestroyIC(w->xic);
    if (w->xim) XCloseIM(w->xim);
    if (w->fb) px_fb_free(w->fb);
    if (w->gc) XFreeGC(w->display, w->gc);
    if (w->window) XDestroyWindow(w->display, w->window);
    /* v0.10.2 (ADR-0091): libXi is NEVER dlclosed anymore. The shared
     * Display made the old ordering unsound: XOpenIM (and the Xlib
     * internal extension hooks XI2 installs) keep per-CONNECTION
     * callbacks into libXi; with one process-lifetime connection,
     * the last window's teardown cannot find a safe dlclose point —
     * the Xvfb probe segfaulted either side of XCloseDisplay. GTK's
     * course: runtime-resolved input libs live as long as the process
     * (one page of RSS for a guarantee; the OS reclaims at exit). */
    x11_display_release(w);   /* shared: LAST window closes the display */
    free(w);
}

/* ============================================================
 * Resize handling (Stage 6)
 *
 * Called from ConfigureNotify event. Rebuilds XImage + shared memory
 * segment + fb at the new size. Then fires on_resize_cb if set.
 * ============================================================ */

static void rebuild_image(px_window* w, int new_log_w, int new_log_h) {
    if (!w || new_log_w <= 0 || new_log_h <= 0) return;
    if (new_log_w == w->width && new_log_h == w->height) return;

    /* Save new logical size */
    w->width  = new_log_w;
    w->height = new_log_h;

    /* Compute physical size */
    int new_w = phys_w(w);
    int new_h = phys_h(w);

    /* Tear down old image */
    if (w->shm_available) {
        XShmDetach(w->display, &w->shm_info);
        shmdt(w->shm_info.shmaddr);
        w->image->data = NULL;
        XDestroyImage(w->image);
        w->image = NULL;
    } else {
        w->image->data = NULL;
        XDestroyImage(w->image);
        free(w->image_data);
        w->image_data = NULL;
        w->image = NULL;
    }

    /* Allocate new image at physical size */
    Visual* vis = DefaultVisual(w->display, w->screen);
    int depth = DefaultDepth(w->display, w->screen);

    if (w->shm_available) {
        w->image = XShmCreateImage(w->display, vis, (unsigned)depth, ZPixmap,
                                    NULL, &w->shm_info, (unsigned)new_w, (unsigned)new_h);
        if (w->image) {
            w->shm_info.shmid = shmget(IPC_PRIVATE,
                                        (size_t)w->image->bytes_per_line * (size_t)w->image->height,
                                        IPC_CREAT | 0777);
            if (w->shm_info.shmid >= 0) {
                w->shm_info.shmaddr = (char*)shmat(w->shm_info.shmid, NULL, 0);
                if (w->shm_info.shmaddr != (char*)-1) {
                    w->shm_info.readOnly = False;
                    w->image->data = w->shm_info.shmaddr;
                    w->image_data = w->shm_info.shmaddr;
                    if (XShmAttach(w->display, &w->shm_info) == 0) {
                        shmdt(w->shm_info.shmaddr);
                        shmctl(w->shm_info.shmid, IPC_RMID, NULL);
                        XDestroyImage(w->image);
                        w->image = NULL;
                        w->shm_available = false;
                    } else {
                        XSync(w->display, False);
                        shmctl(w->shm_info.shmid, IPC_RMID, NULL);
                    }
                } else {
                    shmctl(w->shm_info.shmid, IPC_RMID, NULL);
                    XDestroyImage(w->image);
                    w->image = NULL;
                    w->shm_available = false;
                }
            } else {
                XDestroyImage(w->image);
                w->image = NULL;
                w->shm_available = false;
            }
        } else {
            w->shm_available = false;
        }

        if (!w->shm_available) {
            fprintf(stderr, "Planex X11: XShm rebuild failed, falling back\n");
        }
    }

    if (!w->image) {
        size_t buf_size = (size_t)new_w * (size_t)new_h * 4;
        w->image_data = (char*)malloc(buf_size);
        if (!w->image_data) return;
        memset(w->image_data, 0, buf_size);

        w->image = XCreateImage(w->display, vis, (unsigned)depth, ZPixmap, 0,
                                 w->image_data, (unsigned)new_w, (unsigned)new_h, 32, new_w * 4);
        if (!w->image) {
            free(w->image_data);
            w->image_data = NULL;
            return;
        }
    }

    /* Resize the framebuffer to physical size */
    px_fb_resize(w->fb, new_w, new_h);

    /* Fire the application's resize callback with logical size */
    if (w->on_resize_cb) {
        w->on_resize_cb(w, new_log_w, new_log_h, w->on_resize_user);
    }
}

px_fb* px_window_fb(px_window* w) {
    return w ? w->fb : NULL;
}

int px_window_show(px_window* w) {
    if (!w) return -1;
    XMapWindow(w->display, w->window);
    XFlush(w->display);
    w->visible = true;

    XEvent ev;
    while (w->visible) {
        XNextEvent(w->display, &ev);
        if (ev.type == Expose) break;
    }
    return 0;
}

/* ============================================================
 * Events
 * ============================================================ */

static char keycode_to_char(Display* dpy, KeyCode keycode) {
    char buf[16];
    KeySym keysym = NoSymbol;
    XComposeStatus compose;
    int n = XLookupString(&(XKeyEvent){
        .type = KeyPress,
        .display = dpy,
        .keycode = keycode,
        .state = 0,
    }, buf, sizeof(buf), &keysym, &compose);
    if (n > 0) return buf[0];
    /* v0.8: keys that produce no text but still carry a canonical
     * char for routing. Tab under Shift maps to ISO_Left_Tab and
     * XLookupString yields nothing — report '\t' anyway so the
     * KEY_DOWN event carries the key identity; modifiers tell the
     * shift apart. */
    if (keysym == XK_Tab || keysym == XK_ISO_Left_Tab) return '\t';
    if (keysym == XK_Return) return '\r';
    return 0;
}

/* v0.9 (ADR-0034): framework named keys — the arrow quartet.
 * XLookupString fills the keysym on its way to the char; the four
 * arrow keysyms map to the backend-neutral PX_KEY_* constants so
 * the routing layer (app.c) never sees a raw, keymap-dependent
 * keycode for arrows. key_char stays 0 — arrows are not
 * printable. Raw keycodes (8-255) can never alias the constants
 * (0x1001+). */
static int keycode_named_key(Display* dpy, KeyCode keycode) {
    char buf[16];
    KeySym keysym = NoSymbol;
    XComposeStatus compose;
    XLookupString(&(XKeyEvent){
        .type = KeyPress,
        .display = dpy,
        .keycode = keycode,
        .state = 0,
    }, buf, sizeof(buf), &keysym, &compose);
    switch (keysym) {
        case XK_Up:    return PX_KEY_UP;
        case XK_Down:  return PX_KEY_DOWN;
        case XK_Left:  return PX_KEY_LEFT;
        case XK_Right: return PX_KEY_RIGHT;
        default:       return 0;
    }
}

/* Stage 9: Try to get UTF-8 text via XIC (X Input Context).
 * Returns:
 *   -1 = buffer too small or no text
 *   0  = no text (key was a modifier / arrow / etc.)
 *   >0 = number of bytes written to out_buf (not including NUL)
 *
 * Sets *status to:
 *   XLookupNone     — no input generated
 *   XLookupChars    — text available (regular or IME commit)
 *   XLookupKeySym   — only keysym, no text
 *   XLookupBoth     — both text and keysym */
static int xic_lookup_string(XIC xic, XKeyEvent* ev, char* out_buf, int buf_size,
                              int* out_status) {
    if (!xic) {
        *out_status = XLookupNone;
        return 0;
    }
    KeySym keysym = 0;
    Status status = 0;
    int n = XmbLookupString(xic, ev, out_buf, buf_size - 1, &keysym, &status);
    out_buf[n] = 0;
    *out_status = (int)status;
    return n;
}

/* v0.10.2 (ADR-0091): the test-injection entry point — the SAME
 * script grammar headless.c and win32.c implement (ADR-0081):
 *   'i <text> <caret_chars>'  → PX_EV_IME_COMPOSE (caret chars→bytes)
 *   'I'                       → the cancelled (empty) preedit
 *   'q'                       → PX_EV_CLOSE
 * One-slot queue: an inject while a previous one is still pending is
 * refused (returns false), matching the headless contract the
 * test_preedit PD1 leg asserts against. */
bool px_test_inject_event(px_window* w, const char* script_line) {
    if (!w || !script_line || !script_line[0]) return false;
    if (w->has_queued) return false;
    px_event ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = PX_EV_NONE;
    char cmd = script_line[0];
    if (cmd == 'i') {
        char text[64] = {0};
        int caret_chars = -1;
        if (sscanf(script_line + 1, " %63s %d", text, &caret_chars) >= 1 && text[0]) {
            ev.kind = PX_EV_IME_COMPOSE;
            strncpy(ev.ime_text, text, sizeof(ev.ime_text) - 1);
            ev.ime_text[sizeof(ev.ime_text) - 1] = 0;
            ev.ime_caret = -1;
            if (caret_chars >= 0) {
                /* chars → byte offset, walking UTF-8 the SAME way the
                 * headless parser does (ev3_utf8_next's logic, local
                 * copy — x11.c has no access to headless.c's static). */
                const unsigned char* q = (const unsigned char*)ev.ime_text;
                for (int ci = 0; ci < caret_chars; ci++) {
                    if (!*q) break;
                    uint32_t cp;
                    unsigned char b = *q;
                    int len = (b < 0x80) ? 1 : (b & 0xE0) == 0xC0 ? 2
                            : (b & 0xF0) == 0xE0 ? 3 : (b & 0xF8) == 0xF0 ? 4 : 1;
                    for (int k = 0; k < len && *q; k++) q++;
                    (void)cp;
                }
                ev.ime_caret = (int)((const char*)q - ev.ime_text);
            }
            w->queued_event = ev;
            w->has_queued = true;
            return true;
        }
        return false;
    }
    if (cmd == 'I') {
        ev.kind = PX_EV_IME_COMPOSE;
        ev.ime_text[0] = 0;
        ev.ime_caret = 0;
        w->queued_event = ev;
        w->has_queued = true;
        return true;
    }
    if (cmd == 'q' || cmd == 'Q') {
        ev.kind = PX_EV_CLOSE;
        w->should_close = true;
        w->queued_event = ev;
        w->has_queued = true;
        return true;
    }
    return false;
}

/* v0.10.2 (ADR-0091): one XEvent → one px_event (the shared dispatch
 * for both the live wire and the deferred replay slot). */
static px_event dispatch_xevent(px_window* w, XEvent* xevp) {
    px_event ev = { .kind = PX_EV_NONE };
    XEvent xev = *xevp;
    switch (xev.type) {
        case Expose:
            break;
        case ConfigureNotify: {
            /* Window resized (or moved). Rebuild fb + XImage if size changed. */
            int new_w = xev.xconfigure.width;
            int new_h = xev.xconfigure.height;
            if (new_w > 0 && new_h > 0 &&
                (new_w != w->width || new_h != w->height)) {
                rebuild_image(w, new_w, new_h);
                ev.kind = PX_EV_NONE;  /* internal event; app re-renders via on_resize_cb */
            }
            break;
        }
        case MotionNotify:
            ev.kind = PX_EV_MOUSE_MOVE;
            ev.x = xev.xmotion.x;
            ev.y = xev.xmotion.y;
            break;
        case ButtonPress:
            /* v0.6: X11 wheel events arrive as Button4/Button5 presses.
             * Map them to PX_EV_WHEEL instead of PX_EV_MOUSE_DOWN so the
             * semantic layer (scroll = continuous channel) stays distinct
             * from button clicks. */
            if (xev.xbutton.button == 4 || xev.xbutton.button == 5) {
                ev.kind = PX_EV_WHEEL;
                ev.x = xev.xbutton.x;
                ev.y = xev.xbutton.y;
                ev.wheel_dy = (xev.xbutton.button == 5) ? 1 : -1;
                break;
            }
            ev.kind = PX_EV_MOUSE_DOWN;
            ev.x = xev.xbutton.x;
            ev.y = xev.xbutton.y;
            ev.button = (int)xev.xbutton.button;
            break;
        case ButtonRelease:
            /* Wheel releases are swallowed — the press already delivered
             * the full PX_EV_WHEEL event. */
            if (xev.xbutton.button == 4 || xev.xbutton.button == 5) {
                ev.kind = PX_EV_NONE;
                break;
            }
            ev.kind = PX_EV_MOUSE_UP;
            ev.x = xev.xbutton.x;
            ev.y = xev.xbutton.y;
            ev.button = (int)xev.xbutton.button;
            break;
        case KeyPress: {
            /* v0.8: modifiers first — every key event carries them. */
            if (xev.xkey.state & ShiftMask)   ev.modifiers |= PX_MOD_SHIFT;
            if (xev.xkey.state & ControlMask) ev.modifiers |= PX_MOD_CTRL;
            if (xev.xkey.state & Mod1Mask)    ev.modifiers |= PX_MOD_ALT;

            /* Stage 9: use XIC (X Input Context) for IME + UTF-8 support.
             * If XIC available, XmbLookupString returns UTF-8 / locale-encoded text.
             * If commit happens (IME finalized), fire PX_EV_IME_COMMIT.
             * Otherwise (regular ASCII keypress), fall back to PX_EV_KEY_DOWN. */
            char buf[64];
            int status = 0;
            int n = xic_lookup_string(w->xic, &xev.xkey, buf, sizeof(buf), &status);
            if (n > 0 && (status == XLookupChars || status == XLookupBoth)) {
                /* Text was produced — could be ASCII or IME commit */
                if (n == 1 && (unsigned char)buf[0] < 0x80) {
                    /* ASCII single char — emit as KEY_DOWN for backward compat */
                    ev.kind = PX_EV_KEY_DOWN;
                    ev.key = (int)xev.xkey.keycode;
                    ev.key_char = buf[0];
                } else {
                    /* Multi-byte (UTF-8) — IME commit or non-ASCII text */
                    ev.kind = PX_EV_IME_COMMIT;
                    ev.key = (int)xev.xkey.keycode;
                    strncpy(ev.ime_text, buf, sizeof(ev.ime_text) - 1);
                    ev.ime_text[sizeof(ev.ime_text) - 1] = 0;
                }
            } else {
                /* No text — modifier / arrow / function key */
                ev.kind = PX_EV_KEY_DOWN;
                ev.key = (int)xev.xkey.keycode;
                int named = keycode_named_key(w->display, (KeyCode)xev.xkey.keycode);
                if (named) ev.key = named;  /* ADR-0034: arrows */
                ev.key_char = keycode_to_char(w->display, (KeyCode)xev.xkey.keycode);
            }
            break;
        }
        case KeyRelease:
            ev.kind = PX_EV_KEY_UP;
            ev.key = (int)xev.xkey.keycode;
            {
                /* v0.9 (ADR-0034): the release of the HELD arrow is
                 * the commit half of the keyboard process — the
                 * named-key mapping applies to KeyRelease too. */
                int named = keycode_named_key(w->display, (KeyCode)xev.xkey.keycode);
                if (named) ev.key = named;
            }
            if (xev.xkey.state & ShiftMask)   ev.modifiers |= PX_MOD_SHIFT;
            if (xev.xkey.state & ControlMask) ev.modifiers |= PX_MOD_CTRL;
            if (xev.xkey.state & Mod1Mask)    ev.modifiers |= PX_MOD_ALT;
            ev.key_char = keycode_to_char(w->display, (KeyCode)xev.xkey.keycode);
            break;
        case ClientMessage: {
            Atom wm_delete_window = XInternAtom(w->display, "WM_DELETE_WINDOW", False);
            if ((Atom)xev.xclient.data.l[0] == wm_delete_window) {
                ev.kind = PX_EV_CLOSE;
                w->should_close = true;
            }
            break;
        }
        case SelectionClear: {
            /* v0.10 (ADR-0064): someone else took the selection — the
             * ICCCM contract's "you lost ownership" signal. v0.10.1
             * (ADR-0076): route by WHICH selection was lost — PRIMARY
             * losing never drops CLIPBOARD's content and vice versa.
             * v0.10.2 (ADR-0091): route by the VICTIM window (the
             * shared connection delivers other windows' clears here
             * too — registry lookup, pumper as fallback). */
            px_window* victim = registry_find(xev.xselectionclear.window);
            if (!victim) victim = w;
            if (xev.xselectionclear.selection == victim->prim_atom) {
                free(victim->prim_text);
                victim->prim_text = NULL;
            } else {
                free(victim->clip_text);
                victim->clip_text = NULL;
            }
            break;
        }
        case SelectionRequest: {
            /* v0.10 (ADR-0064): another client is pasting OUR content —
             * serve the ICCCM request right here (event-driven; an app
             * that owns the selection MUST answer requests from inside
             * its event loop, which is why this lives in poll_event).
             * v0.10.2 (ADR-0091): read through the CORRECT union arm —
             * SelectionRequest's fields live in xselectionrequest; the
             * old xselection reads were misaligned garbage (requestor
             * came back as the OWNER's own XID and the property atom
             * as a nonexistent id — every same-process paste missed,
             * which is how this hid: cross-PROCESS pastes never ran
             * in the sandbox). */
            XEvent reply;
            memset(&reply, 0, sizeof(reply));
            reply.type                   = SelectionNotify;
            reply.xselection.requestor   = xev.xselectionrequest.requestor;
            reply.xselection.selection   = xev.xselectionrequest.selection;
            reply.xselection.target      = xev.xselectionrequest.target;
            reply.xselection.property    = None;
            reply.xselection.time        = xev.xselectionrequest.time;

            {
            /* v0.10.1 (ADR-0076): PRIMARY requests are served from
             * prim_text by the same dance — route by selection atom. */
            const char* serve =
                (xev.xselectionrequest.selection == w->prim_atom) ? w->prim_text
              : (xev.xselectionrequest.selection == w->clip_atom) ? w->clip_text
                                                                  : NULL;
            if (serve &&
                (xev.xselectionrequest.target == w->clip_utf8 ||
                 xev.xselectionrequest.target == XA_STRING ||
                 xev.xselectionrequest.target == w->clip_text_atom)) {
                /* Serve as UTF8_STRING; XA_STRING requesters get the
                 * raw bytes too (UTF-8 is the practical superset on
                 * every modern requestor; a strict ISO8859-1 downgrade
                 * is out of scope for this surface). */
                Atom prop = xev.xselectionrequest.property
                          ? xev.xselectionrequest.property : xev.xselectionrequest.target;
                XChangeProperty(w->display, xev.xselectionrequest.requestor, prop,
                                w->clip_utf8, 8, PropModeReplace,
                                (unsigned char*)serve,
                                (int)strlen(serve));
                reply.xselection.property = prop;
            }
            }
            XSendEvent(w->display, xev.xselectionrequest.requestor, False, 0, &reply);
            break;
        }
        case SelectionNotify: {
            /* v0.10: answer to OUR OWN paste request (the get_text path
             * consumes this via the pending-fetch field below, or it
             * arrives for a request we already timed out on — either
             * way it is not app-visible). Swallow. */
            break;
        }
        case GenericEvent: {
            /* v0.10 (ADR-0069): XInput2 touch events arrive as
             * generic events (extension + evtype pair). The cookie
             * data is the WIRE-format xXIDeviceEvent (fixed-width
             * fields — the v0.10.2 layout fix); we copy via
             * XGetEventData for the allocation-safety the cookie API
             * exists for. */
            XGenericEventCookie* cookie = (XGenericEventCookie*)&xev;
            /* The opcode filter: XI2's own opcode when present; 0
             * means no XI2 (nothing generic is ours then — the old
             * `|| xi_opcode(w)==0` accepted EVERY generic event when
             * XI2 was absent, feeding foreign cookies through the
             * touch cast; the evtype guard caught most but not the
             * misroute itself). */
            if (cookie->extension == xi_opcode(w) && xi_opcode(w) != 0) {
                XGenericEventCookie copy = *cookie;
                if (XGetEventData(w->display, &copy)) {
                    const px_xi_touch_event* te =
                        (const px_xi_touch_event*)copy.data;
                    int evtype = te->evtype;
                    if (w->xi_touch_selected &&
                        (evtype == PX_XI_TOUCHBEGIN ||
                         evtype == PX_XI_TOUCHUPDATE ||
                         evtype == PX_XI_TOUCHEND)) {
                        /* coords are FP1616 fixed point (value *
                         * 65536); event_x/event_y are window-local —
                         * what px offers. */
                        double fx = te->event_x / 65536.0;
                        double fy = te->event_y / 65536.0;
                        ev.kind = (evtype == PX_XI_TOUCHBEGIN) ? PX_EV_TOUCH_BEGIN
                                : (evtype == PX_XI_TOUCHUPDATE) ? PX_EV_TOUCH_MOVE
                                : PX_EV_TOUCH_END;
                        ev.x = (int)fx;
                        ev.y = (int)fy;
                        ev.touch_id = te->detail;
                    }
                    XFreeEventData(w->display, &copy);
                }
            }
            break;
        }
        default:
            break;
    }

    return ev;
}

px_event px_window_poll_event(px_window* w) {
    px_event ev = { .kind = PX_EV_NONE };
    if (!w) return ev;

    /* v0.10.2 (ADR-0091): the injected queue first — the SAME priority
     * the headless rung's poll established (test injection beats both
     * stdin and the X wire). One slot, drained here. */
    if (w->has_queued) {
        ev = w->queued_event;
        w->has_queued = false;
        memset(&w->queued_event, 0, sizeof(w->queued_event));
        return ev;
    }

    /* v0.10.2 (ADR-0091): the deferred X slot next — an event the
     * clipboard wait pulled off the wire on the app's behalf; replay
     * it before touching the wire so ordering is preserved. */
    if (w->has_deferred) {
        XEvent xev = w->deferred;
        w->has_deferred = false;
        return dispatch_xevent(w, &xev);
    }

    if (XPending(w->display) == 0) {
        return ev;
    }

    XEvent xev;
    XNextEvent(w->display, &xev);
    return dispatch_xevent(w, &xev);
}

/* ============================================================
 * Present (copy framebuffer to window)
 *
 * Stage 5: uses XShmPutImage when shm_available, else XPutImage.
 * Both paths convert RGBA → BGRX into image_data first.
 *
 * Performance comparison (1024x768 @ 60fps):
 *   Stage 2 (XPutImage): RGBA→BGRX (3MB) + XPutImage IPC copy (3MB) = 6MB/frame
 *   Stage 5 (XShm):      RGBA→BGRX (3MB) + XShm read from shm =     3MB/frame
 *
 * For smaller windows (< 320x200) the difference is negligible.
 * ============================================================ */

void px_window_present(px_window* w) {
    if (!w || !w->fb || !w->image) return;

    const uint32_t* src = px_fb_pixels(w->fb);
    uint32_t*       dst = (uint32_t*)w->image_data;
    size_t n = (size_t)w->width * (size_t)w->height;

    /* RGBA → BGRX: drop alpha, swap R and B */
    for (size_t i = 0; i < n; i++) {
        uint32_t rgba = src[i];
        uint32_t r = (rgba >> 16) & 0xFF;
        uint32_t g = (rgba >> 8)  & 0xFF;
        uint32_t b =  rgba        & 0xFF;
        dst[i] = 0xFF000000u | (b << 16) | (g << 8) | r;
    }

    if (w->shm_available) {
        /* XShmPutImage with send_event=False: X server reads from
         * shared memory when it processes the request. We XSync to
         * ensure the X server has finished reading before we overwrite
         * the shared buffer on the next frame (prevents tearing).
         *
         * This is slower than async (no XSync), but async risks
         * tearing. Stage 5.5+ could use double-buffering for async.
         *
         * Note: on Xvfb (virtual X server), XShm vs XPutImage
         * performance is similar because both write to in-memory
         * buffers. On real X servers (Xorg on hardware), XShm is
         * typically 2-5x faster because it avoids the IPC copy. */
        XShmPutImage(w->display, w->window, w->gc, w->image,
                     0, 0, 0, 0, (unsigned)w->width, (unsigned)w->height, False);
        XSync(w->display, False);
    } else {
        XPutImage(w->display, w->window, w->gc, w->image,
                  0, 0, 0, 0, (unsigned)w->width, (unsigned)w->height);
        XFlush(w->display);
    }
}

void px_window_close(px_window* w) {
    if (!w) return;
    w->should_close = true;
}

bool px_window_should_close(const px_window* w) {
    return w ? w->should_close : true;
}

/* ============================================================
 * Runtime title (v0.10, ADR-0068 — the gap ADR-0066 registered)
 *
 * The X11 discipline: update BOTH cards — legacy WM_NAME via
 * XStoreName (non-EWMH WMs) AND _NET_WM_NAME as UTF8_STRING (EWMH
 * WMs, per ADR-0066's creation-time discipline). One call, both
 * audiences agree; no WM sees a stale or blank title.
 * ============================================================ */

int px_window_set_title(px_window* w, const char* title) {
    if (!w || !w->display || !w->window || !title || !title[0]) return -1;

    char* dup = px_strdup_x11(title);
    if (!dup) return -1;
    free(w->title);
    w->title = dup;

    /* Legacy card first (XStoreName takes plain char*). */
    XStoreName(w->display, w->window, title);

    /* EWMH card (UTF8_STRING, ADR-0066's property). */
    Atom utf8_type   = XInternAtom(w->display, "UTF8_STRING", False);
    Atom net_wm_name = XInternAtom(w->display, "_NET_WM_NAME", False);
    if (net_wm_name != None) {
        XChangeProperty(w->display, w->window, net_wm_name, utf8_type,
                        8, PropModeReplace, (const unsigned char*)title,
                        (int)strlen(title));
    }
    XFlush(w->display);
    return 0;
}

const char* px_window_title(const px_window* w) {
    return w ? w->title : NULL;
}

/* v0.10 (ADR-0069): the XInput2 extension opcode for this display
 * (cached by the first call; 0 = extension absent). GenericEvent
 * carries the extension's opcode — comparing it filters non-XI2
 * generic events (XKB etc.) out of the touch path. */
static int xi_opcode(const px_window* w)
{
    static int opcode = -1;            /* cached per-process */
    if (!w || !w->display) return 0;
    if (opcode >= 0) return opcode;
    int major = 2, minor = 0;
    /* XQueryExtension(name, major_opcode, first_event, first_error). */
    int first_event = 0, first_error = 0;
    Bool present = XQueryExtension(w->display, "XInputExtension",
                                   &opcode, &first_event, &first_error);
    if (!present) opcode = 0;
    (void)major; (void)minor;
    return opcode;
}

/* ============================================================
 * Clipboard (v0.10, ADR-0064 — ICCCM selection protocol)
 *
 * Spec: Inter-Client Communication Conventions Manual (X Consortium
 * Standard, version 2.0, 1988/1994) — "Peers and selections": a copy
 * takes ownership via XSetSelectionOwner; a paste is a
 * ConvertSelection request answered by a SelectionNotify with the
 * data placed in a property on the requestor window.
 * ============================================================ */

int px_window_clipboard_set_text(px_window* w, const char* text) {
    if (!w || !w->display) return -1;

    /* "" is a legal clear request; NULL is an error. */
    if (!text) return -1;

    free(w->clip_text);
    w->clip_text = px_strdup_x11(text);       /* internal copy */
    if (!w->clip_text) return -1;

    XSetSelectionOwner(w->display, w->clip_atom, w->window, CurrentTime);
    /* Verify the transfer took (the ICCCM-sanctioned post-check — the
     * server may refuse, e.g. another client raced us in the same
     * instant; CurrentTime is accepted by every real WM here). */
    Window owner = XGetSelectionOwner(w->display, w->clip_atom);
    if (owner != w->window) {
        /* We lost the race — do not hold a dead local copy. */
        free(w->clip_text);
        w->clip_text = NULL;
        return -1;
    }
    XFlush(w->display);
    return 0;
}

/* v0.10.2 (ADR-0091): serve ONE queued X event from inside a
 * synchronous wait, so a same-process cross-window paste can
 * complete without the app's event pump running. The get_text wait
 * loop below calls this each round: a SelectionRequest arriving for
 * a window of THIS process is answered inline (the app-side answer
 * lives in poll_event's case; here we repeat the ICCCM reply dance
 * locally), a SelectionClear drops the stale local copy (the
 * "both windows claim ownership" drift the audit caught), and
 * anything else is left queued for the app's pump. Returns true if
 * the event was consumed here. */
/* v0.10.2 (ADR-0091): find the px_window owning the X window the
 * event was delivered to (the shared connection fans every event to
 * every reader; the SelectionRequest for w1's content arrives while
 * w2's get_text is pumping). Registry lookup by X window id. */
static px_window* registry_find(Window xwin) {
    for (px_window* it = x11_window_head; it; it = it->registry_next) {
        if (it->window == xwin) return it;
    }
    return NULL;
}

/* v0.10.2 (ADR-0091): consume ONE clipboard-side event the caller has
 * already PEEKED (SelectionClear or SelectionRequest — the two the
 * wait loop cares about). Returns false without consuming anything
 * when the head is neither (the caller handles that case itself). */
static bool clipboard_pump_one(px_window* w) {
    if (XPending(w->display) == 0) return false;
    XEvent peek;
    XPeekEvent(w->display, &peek);
    if (peek.type != SelectionClear && peek.type != SelectionRequest)
        return false;
    XEvent xev;
    XNextEvent(w->display, &xev);
    switch (xev.type) {
        case SelectionClear: {
            /* Route by the window the clear was delivered TO (the
             * owner that lost it) — not by whoever is pumping. */
            px_window* victim = registry_find(xev.xselectionclear.window);
            if (!victim) victim = w;
            if (xev.xselectionclear.selection == victim->prim_atom) {
                free(victim->prim_text);
                victim->prim_text = NULL;
            } else {
                free(victim->clip_text);
                victim->clip_text = NULL;
            }
            return true;
        }
        case SelectionRequest: {
            /* The request arrives at the OWNER's window — serve from
             * the owner's storage (registry lookup), not the pumper's.
             * (v0.10.2: fields via the xselectionrequest union arm.) */
            px_window* owner = registry_find(xev.xselectionrequest.owner);
            if (!owner) owner = w;
            const char* serve =
                (xev.xselectionrequest.selection == owner->prim_atom) ? owner->prim_text
              : (xev.xselectionrequest.selection == owner->clip_atom) ? owner->clip_text
                                                                      : NULL;
            XEvent reply;
            memset(&reply, 0, sizeof(reply));
            reply.type                   = SelectionNotify;
            reply.xselection.requestor   = xev.xselectionrequest.requestor;
            reply.xselection.selection   = xev.xselectionrequest.selection;
            reply.xselection.target      = xev.xselectionrequest.target;
            reply.xselection.property    = None;
            reply.xselection.time        = xev.xselectionrequest.time;
            if (serve &&
                (xev.xselectionrequest.target == owner->clip_utf8 ||
                 xev.xselectionrequest.target == XA_STRING ||
                 xev.xselectionrequest.target == owner->clip_text_atom)) {
                Atom prop = xev.xselectionrequest.property
                          ? xev.xselectionrequest.property : xev.xselectionrequest.target;
                XChangeProperty(owner->display, xev.xselectionrequest.requestor, prop,
                                owner->clip_utf8, 8, PropModeReplace,
                                (unsigned char*)serve,
                                (int)strlen(serve));
                reply.xselection.property = prop;
            }
            XSendEvent(w->display, xev.xselectionrequest.requestor, False, 0, &reply);
            return true;
        }
        default:
            /* Unreachable (peek filter above); kept as a guard. */
            XPutBackEvent(w->display, &xev);
            return false;
    }
}

char* px_window_clipboard_get_text(px_window* w) {
    if (!w || !w->display) return NULL;

    /* v0.10.2 (ADR-0091): drain any pending SelectionClear FIRST.
     * The clear is asynchronous — another window's set_text may have
     * taken ownership server-side while our local clip_text still
     * holds the stale copy (the "both windows claim ownership" drift:
     * is_owner(w1) stayed true after w2's copy). One pump per get
     * keeps the fast path honest without a round trip. */
    if (w->clip_text) {
        /* The honest ownership check: ask the SERVER (one round trip).
         * If another window took ownership, our local clip_text is
         * stale — force-apply the loss right here (the SelectionClear
         * may sit unread on the wire; XGetSelectionOwner's reply read
         * pulls it into the queue, and the pump right after consumes
         * it. The audit's D4: the old local-only fast path served
         * stale content after a same-process handover). */
        Window real_owner = XGetSelectionOwner(w->display, w->clip_atom);
        if (real_owner != w->window) {
            /* Not ours anymore — mirror the SelectionClear routing. */
            free(w->clip_text);
            w->clip_text = NULL;
        } else {
            while (clipboard_pump_one(w)) { /* drain pending requests */ }
            if (w->clip_text) return px_strdup_x11(w->clip_text);
        }
    }

    Window owner = XGetSelectionOwner(w->display, w->clip_atom);
    if (owner == None || owner == w->window) return NULL;  /* empty */

    /* Ask the owner to place the data on OUR property (the classic
     * requestor dance; our own window serves as requestor, so no
     * helper window is needed). */
    Atom prop = XInternAtom(w->display, "PX_CLIP_FETCH", False);
    XConvertSelection(w->display, w->clip_atom, w->clip_utf8, prop,
                      w->window, CurrentTime);
    XFlush(w->display);   /* the request must reach the server NOW */

    /* Synchronous wait for the SelectionNotify (bounded: 200ms of
     * XPending rounds — a dead owner or exotic target must not hang
     * the caller; that is the price of a synchronous get on X11).
     * v0.10.2: each round also pumps ONE clipboard-side event, so a
     * same-process owner (the cross-window legs of test_clipboard)
     * can serve our request from inside this wait — the audit's D4:
     * the old loop waited for the SelectionNotify that could never
     * arrive because the owner's answer needed a pump nobody ran. */
    for (int round = 0; round < 200; round++) {
        if (XPending(w->display) > 0) {
            /* First: is it our SelectionNotify? Peek, don't consume. */
            XEvent xev;
            XPeekEvent(w->display, &xev);
            if (xev.type == SelectionNotify &&
                xev.xselection.selection == w->clip_atom &&
                xev.xselection.property == prop) {
                XNextEvent(w->display, &xev);  /* consume it */
                /* Fetch the property bytes. */
                Atom actual_type = None;
                int  actual_fmt  = 0;
                unsigned long nitems = 0, bytes_after = 0;
                unsigned char* data = NULL;
                if (XGetWindowProperty(w->display, w->window, prop, 0, 0,
                                       False, w->clip_utf8, &actual_type,
                                       &actual_fmt, &nitems, &bytes_after,
                                       &data) == Success) {
                    if (actual_type != None && bytes_after > 0) {
                        XFree(data);
                        /* bytes_after says the full length — refetch. */
                        if (XGetWindowProperty(w->display, w->window, prop, 0,
                                               bytes_after / 4 + 1, False,
                                               w->clip_utf8, &actual_type,
                                               &actual_fmt, &nitems, &bytes_after,
                                               &data) == Success && data) {
                            char* out = px_strdup_x11_n((const char*)data, nitems);
                            XFree(data);
                            XDeleteProperty(w->display, w->window, prop);
                            return out;
                        }
                    } else {
                        if (data) XFree(data);
                    }
                }
                XDeleteProperty(w->display, w->window, prop);
                return NULL;
            }
            /* Not the notify yet. Two possibilities for the head:
             * a clipboard-side event (SelectionClear/SelectionRequest
             * — pump ONE: answering the request IS what produces the
             * notify we are waiting for), or a foreign event (mouse/
             * key of another window — pull it into the deferred slot
             * so poll_event replays it later; peeking it forever
             * would livelock). */
            if (!clipboard_pump_one(w)) {
                XEvent foreign;
                XNextEvent(w->display, &foreign);
                w->deferred = foreign;
                w->has_deferred = true;
            }
        } else {
            struct timespec ts = { 0, 1000 * 1000 };  /* 1ms */
            nanosleep(&ts, NULL);
        }
    }
    /* Timeout — the owner never answered; report "no text". */
    return NULL;
}

bool px_window_clipboard_is_owner(const px_window* w) {
    if (!w || !w->display) return false;
    /* v0.10.2 (ADR-0091): the honest answer is the SERVER's, not the
     * local copy's — after another window takes ownership our
     * clip_text is stale until the SelectionClear is pumped. Query
     * the actual owner (one round trip; the local-copy shortcut
     * reported BOTH windows as owners in the audit's cross-window
     * legs). Drop the const for the query only — nothing mutates. */
    px_window* mw = (px_window*)w;
    return XGetSelectionOwner(mw->display, mw->clip_atom) == mw->window;
}


/* ============================================================
 * PRIMARY selection (v0.10.1, ADR-0076) — the X11 rung: real
 * selections via the PRIMARY atom, same ICCCM dance. The clipboard
 * trio above is mirrored one-to-one; the storage and ownership
 * are independent (see the SelectionClear/Request routing).
 * ============================================================ */
int px_window_primary_set_text(px_window* w, const char* text) {
    if (!w || !w->display) return -1;

    /* "" is a legal clear request; NULL is an error. */
    if (!text) return -1;

    free(w->prim_text);
    w->prim_text = px_strdup_x11(text);       /* internal copy */
    if (!w->prim_text) return -1;

    XSetSelectionOwner(w->display, w->prim_atom, w->window, CurrentTime);
    /* Verify the transfer took (the ICCCM-sanctioned post-check — the
     * server may refuse, e.g. another client raced us in the same
     * instant; CurrentTime is accepted by every real WM here). */
    Window owner = XGetSelectionOwner(w->display, w->prim_atom);
    if (owner != w->window) {
        /* We lost the race — do not hold a dead local copy. */
        free(w->prim_text);
        w->prim_text = NULL;
        return -1;
    }
    XFlush(w->display);
    return 0;
}

char* px_window_primary_get_text(px_window* w) {
    if (!w || !w->display) return NULL;

    /* Fast path: we own the clipboard — the content is our own string
     * (the ICCCM pattern lets an owner answer itself; no round trip). */
    if (w->prim_text) return px_strdup_x11(w->prim_text);

    Window owner = XGetSelectionOwner(w->display, w->prim_atom);
    if (owner == None || owner == w->window) return NULL;  /* empty */

    /* Ask the owner to place the data on OUR property (the classic
     * requestor dance; our own window serves as requestor, so no
     * helper window is needed). */
    Atom prop = XInternAtom(w->display, "PX_CLIP_FETCH", False);
    XConvertSelection(w->display, w->prim_atom, w->clip_utf8, prop,
                      w->window, CurrentTime);

    /* Synchronous wait for the SelectionNotify (bounded: 200ms of
     * XPending rounds — a dead owner or exotic target must not hang
     * the caller; that is the price of a synchronous get on X11). */
    for (int round = 0; round < 200; round++) {
        if (XPending(w->display) > 0) {
            XEvent xev;
            XNextEvent(w->display, &xev);
            if (xev.type == SelectionNotify &&
                xev.xselection.selection == w->prim_atom &&
                xev.xselection.property == prop) {
                /* Fetch the property bytes. */
                Atom actual_type = None;
                int  actual_fmt  = 0;
                unsigned long nitems = 0, bytes_after = 0;
                unsigned char* data = NULL;
                if (XGetWindowProperty(w->display, w->window, prop, 0, 0,
                                       False, w->clip_utf8, &actual_type,
                                       &actual_fmt, &nitems, &bytes_after,
                                       &data) == Success) {
                    if (actual_type != None && bytes_after > 0) {
                        XFree(data);
                        /* bytes_after says the full length — refetch. */
                        if (XGetWindowProperty(w->display, w->window, prop, 0,
                                               bytes_after / 4 + 1, False,
                                               w->clip_utf8, &actual_type,
                                               &actual_fmt, &nitems, &bytes_after,
                                               &data) == Success && data) {
                            char* out = px_strdup_x11_n((const char*)data, nitems);
                            XFree(data);
                            XDeleteProperty(w->display, w->window, prop);
                            return out;
                        }
                    } else {
                        if (data) XFree(data);
                    }
                }
                XDeleteProperty(w->display, w->window, prop);
                return NULL;
            }
            /* Not our SelectionNotify — re-dispatch others through the
             * normal path (mouse/key of THIS window during the wait). */
            /* fallthrough intentionally simple: ignore other events. */
        } else {
            struct timespec ts = { 0, 1000 * 1000 };  /* 1ms */
            nanosleep(&ts, NULL);
        }
    }
    /* Timeout — the owner never answered; report "no text". */
    return NULL;
}

bool px_window_primary_is_owner(const px_window* w) {
    if (!w || !w->display) return false;
    return w->prim_text != NULL;
}

/* ============================================================
 * v0.10.1 (ADR-0082): fullscreen + struts — the X11 rung.
 * Fullscreen: the EWMH client-message dance (STATE ADD/REMOVE
 * _NET_WM_STATE_FULLSCREEN via the root's _NET_ACTIVE_WINDOW owner,
 * or the fallback: set it on ourselves — a WM without a running
 * window manager honors the property form).
 * Struts: _NET_WM_STRUT_PARTIAL (cardinal, 12 fields; we fill the
 * four simple ones + zeros, the minimum a WM must honor).
 * ============================================================ */
int px_window_set_fullscreen(px_window* w, bool fullscreen) {
    if (!w || !w->display) return -1;
    Atom net_wm_state = XInternAtom(w->display, "_NET_WM_STATE", False);
    Atom fs_atom = XInternAtom(w->display, "_NET_WM_STATE_FULLSCREEN", False);
    if (!net_wm_state || !fs_atom) return -1;

    /* Find the state-message target: the active window per EWMH, or
     * ourselves (the property-form fallback — tiling/minimal WMs). */
    Window target = w->window;
    Atom net_active = XInternAtom(w->display, "_NET_ACTIVE_WINDOW", False);
    if (net_active) {
        Atom actual; int fmt; unsigned long n, after;
        unsigned char* data = NULL;
        if (XGetWindowProperty(w->display, DefaultRootWindow(w->display),
                               net_active, 0, 1, False, XA_WINDOW,
                               &actual, &fmt, &n, &after, &data) == Success
            && data && n >= 1) {
            Window active = *(Window*)data;
            if (active && active != None) target = active;
            XFree(data);
        }
    }

    XEvent e; memset(&e, 0, sizeof(e));
    e.xclient.type         = ClientMessage;
    e.xclient.window       = target;
    e.xclient.message_type = net_wm_state;
    e.xclient.format       = 32;
    e.xclient.data.l[0]    = fullscreen ? 1 : 0;   /* 1=ADD, 0=REMOVE */
    e.xclient.data.l[1]    = (long)fs_atom;
    e.xclient.data.l[2]    = 0;
    e.xclient.data.l[3]    = 1;   /* source indication: app */
    XSendEvent(w->display, DefaultRootWindow(w->display), False,
               SubstructureRedirectMask | SubstructureNotifyMask, &e);
    XFlush(w->display);
    return 0;
}

int px_window_set_struts(px_window* w, int left, int right, int top, int bottom) {
    if (!w || !w->display) return -1;
    /* Clamp negatives to 0 (an edge not reserved = 0; -1 is OUR
     * caller convention for "leave as-is" = we pass 0 to the WM —
     * EWMH has no "unset" other than 0). */
    if (left   < 0) left   = 0;
    if (right  < 0) right  = 0;
    if (top    < 0) top    = 0;
    if (bottom < 0) bottom = 0;
    long strut[12] = { 0 };
    strut[0] = left;   strut[1] = right;  strut[2] = top;  strut[3] = bottom;
    /* 4..11 are the partial-form per-edge ranges: 0..0x7fffffff =
     * "full edge" — the simplest form a WM must honor. */
    Atom strut_partial = XInternAtom(w->display, "_NET_WM_STRUT_PARTIAL", False);
    if (!strut_partial) return -1;
    XChangeProperty(w->display, w->window, strut_partial, XA_CARDINAL,
                    32, PropModeReplace, (unsigned char*)strut, 12);
    /* Also the legacy simple form for older WMs. */
    Atom strut_simple = XInternAtom(w->display, "_NET_WM_STRUT", False);
    if (strut_simple) {
        XChangeProperty(w->display, w->window, strut_simple, XA_CARDINAL,
                        32, PropModeReplace, (unsigned char*)strut, 4);
    }
    XFlush(w->display);
    return 0;
}

/* Internal: strdup used by the clipboard paths (kept local so the X11
 * file stays self-contained for its allocation style). */
static char* px_strdup_x11(const char* s) {
    size_t n = strlen(s) + 1;
    char* out = (char*)malloc(n);
    if (out) memcpy(out, s, n);
    return out;
}
static char* px_strdup_x11_n(const char* s, unsigned long n) {
    char* out = (char*)malloc(n + 1);
    if (out) { memcpy(out, s, n); out[n] = 0; }
    return out;
}
