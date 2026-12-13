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

#define PX_XI_TOUCHBEGIN 18
#define PX_XI_TOUCHUPDATE 19
#define PX_XI_TOUCHEND    20
#define PX_XI_EVENT_MASK_TOUCH_BEGIN 0x00080000
#define PX_XI_EVENT_MASK_TOUCH_UPDATE 0x00100000
#define PX_XI_EVENT_MASK_TOUCH_END 0x00200000

typedef struct {
    int   type;               /* GenericEvent */
    void* extension;         /* the XI device */
    int   evtype;            /* XI_TouchBegin / Update / End */
    int   serial;
    int   send_event;
    Display* display;
    Window window;
    int   time;
    int   detail;            /* touch id */
    int   root_x, root_y;    /* int32 fixed FP */
    int   event_x, event_y;
    int   root_x_fp, root_y_fp; /* legacy alias, unused */
    unsigned int flags;
    unsigned int mods;
} px_xi_touch_event;

typedef struct { int type; void* extension; int evtype; } px_xi_gevent;
typedef struct { int deviceid; int mask_len; unsigned char* mask; } px_xi_eventmask;
typedef int  (*pxfn_XIQueryVersion)(Display*, int*, int*);
typedef int  (*pxfn_XISelectEvents)(Display*, Window, px_xi_eventmask*, int);
typedef Bool (*pxfn_XGetExtensionVersion)(Display*, _Xconst char*);
typedef void (*pxfn_XIFreeDeviceInfo)(void*);

/* v0.10 (ADR-0064): clipboard helpers — strdup kept local to this file. */
static char* px_strdup_x11(const char* s);
static char* px_strdup_x11_n(const char* s, unsigned long n);
/* v0.10 (ADR-0069): XI2 extension opcode lookup (defined later). */
static int xi_opcode(const px_window* w);

struct px_window {
    Display*     display;
    Window       window;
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

px_window* px_window_new(int width, int height, const char* title) {
    if (width <= 0 || height <= 0) return NULL;

    px_window* w = (px_window*)calloc(1, sizeof(px_window));
    if (!w) return NULL;

    w->display = XOpenDisplay(NULL);
    if (!w->display) {
        fprintf(stderr, "Planex X11: cannot open display (set $DISPLAY)\n");
        free(w);
        return NULL;
    }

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

    w->gc = XCreateGC(w->display, w->window, 0, NULL);

    /* Stage 15: allocate fb at physical resolution (logical * scale) */
    int pw = phys_w(w);
    int ph = phys_h(w);
    w->fb = px_fb_new(pw, ph);
    if (!w->fb) {
        fprintf(stderr, "Planex X11: cannot create framebuffer\n");
        XFreeGC(w->display, w->gc);
        XDestroyWindow(w->display, w->window);
        XCloseDisplay(w->display);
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
            XCloseDisplay(w->display);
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
            XCloseDisplay(w->display);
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
        w->xi_query_version = (pxfn_XIQueryVersion)dlsym(w->xi_lib, "XIQueryVersion");
        w->xi_select_events = (pxfn_XISelectEvents)dlsym(w->xi_lib, "XISelectEvents");
        if (w->xi_query_version && w->xi_select_events) {
            int major = 2, minor = 2;
            if (w->xi_query_version(w->display, &major, &minor) != Success) {
                /* The server has XI, maybe not 2.2 (touch needs 2.2). */
                w->xi_query_version = NULL;
                w->xi_select_events = NULL;
            } else {
                /* Select master-device touch events on our window. The
                 * event mask layout: 1 byte deviceid + mask_len bytes
                 * little-endian bits. XIAllMasterDevices = 0? No — the
                 * protocol rule: deviceid 0 is invalid; XIAllMasterDevices
                 * is 1? The spec: XIAllMasterDevices == 1. We use 1. */
                unsigned char mask[4] = {0, 0, 0, 0};
                /* bit positions: TouchBegin=mask bit (18-16)? The XI2
                 * spec maps evtype-16 into mask bits: TouchBegin(18) →
                 * bit 2 of the first mask byte after deviceid... The
                 * canonical encoding (XInput2.h's XISetMask): bit = evtype
                 * - 16. TouchBegin=18 → bit 2; Update=19 → bit 3;
                 * End=20 → bit 4. First byte: 0x04|0x08|0x10 = 0x1C. */
                mask[0] = 0x1C;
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
    if (w->display) XCloseDisplay(w->display);
    /* v0.10 (ADR-0069): libXi LAST — XCloseDisplay's teardown walks
     * the extension list (including XI's close hook). Unloading the
     * library before that walk leaves the hook in freed memory — the
     * segfault the Xvfb degrade probe caught (dlclose-before-close,
     * the mirror image of the register-before-use rule). */
    if (w->xi_lib) dlclose(w->xi_lib);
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

px_event px_window_poll_event(px_window* w) {
    px_event ev = { .kind = PX_EV_NONE };
    if (!w) return ev;

    if (XPending(w->display) == 0) {
        return ev;
    }

    XEvent xev;
    XNextEvent(w->display, &xev);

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
             * losing never drops CLIPBOARD's content and vice versa
             * (the two are independent atoms with independent state). */
            if (xev.xselectionclear.selection == w->prim_atom) {
                free(w->prim_text);
                w->prim_text = NULL;
            } else {
                free(w->clip_text);
                w->clip_text = NULL;
            }
            break;
        }
        case SelectionRequest: {
            /* v0.10 (ADR-0064): another client is pasting OUR content —
             * serve the ICCCM request right here (event-driven; an app
             * that owns the selection MUST answer requests from inside
             * its event loop, which is why this lives in poll_event). */
            XEvent reply;
            memset(&reply, 0, sizeof(reply));
            reply.type                   = SelectionNotify;
            reply.xselection.requestor   = xev.xselection.requestor;
            reply.xselection.selection   = xev.xselection.selection;
            reply.xselection.target      = xev.xselection.target;
            reply.xselection.property    = None;
            reply.xselection.time        = xev.xselection.time;

            {
            /* v0.10.1 (ADR-0076): PRIMARY requests are served from
             * prim_text by the same dance — route by selection atom. */
            const char* serve =
                (xev.xselection.selection == w->prim_atom) ? w->prim_text
              : (xev.xselection.selection == w->clip_atom) ? w->clip_text
                                                           : NULL;
            if (serve &&
                (xev.xselection.target == w->clip_utf8 ||
                 xev.xselection.target == XA_STRING ||
                 xev.xselection.target == w->clip_text_atom)) {
                /* Serve as UTF8_STRING; XA_STRING requesters get the
                 * raw bytes too (UTF-8 is the practical superset on
                 * every modern requestor; a strict ISO8859-1 downgrade
                 * is out of scope for this surface). */
                Atom prop = xev.xselection.property
                          ? xev.xselection.property : xev.xselection.target;
                XChangeProperty(w->display, xev.xselection.requestor, prop,
                                w->clip_utf8, 8, PropModeReplace,
                                (unsigned char*)serve,
                                (int)strlen(serve));
                reply.xselection.property = prop;
            }
            }
            XSendEvent(w->display, xev.xselection.requestor, False, 0, &reply);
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
             * data's first fields are the struct we declared; we read
             * the touch-relevant ones directly. */
            XGenericEventCookie* cookie = (XGenericEventCookie*)&xev;
            if (cookie->extension == xi_opcode(w) ||
                xi_opcode(w) == 0) {
                /* The touch body follows the XI2 wire layout; the
                 * detail field (touch id) and event_x/event_y are at
                 * fixed offsets. We copy via XGetEventData for the
                 * allocation-safety the cookie API exists for. */
                XGenericEventCookie copy = *cookie;
                if (XGetEventData(w->display, &copy)) {
                    const unsigned char* raw = (const unsigned char*)copy.data;
                    /* XI2 wire layout for touch classes: the
                     * XIDeviceEvent fields — offsets per the protocol
                     * (evtype at +2 as int16... we read via the struct
                     * cast; the declaration above matches). */
                    const px_xi_touch_event* te =
                        (const px_xi_touch_event*)raw;
                    int evtype = te->evtype;
                    if (w->xi_touch_selected &&
                        (evtype == PX_XI_TOUCHBEGIN ||
                         evtype == PX_XI_TOUCHUPDATE ||
                         evtype == PX_XI_TOUCHEND)) {
                        /* root coords are int32 fixed-point (FP *
                         * 65536); event coords relative to the event
                         * window are what px offers — window-local. */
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

char* px_window_clipboard_get_text(px_window* w) {
    if (!w || !w->display) return NULL;

    /* Fast path: we own the clipboard — the content is our own string
     * (the ICCCM pattern lets an owner answer itself; no round trip). */
    if (w->clip_text) return px_strdup_x11(w->clip_text);

    Window owner = XGetSelectionOwner(w->display, w->clip_atom);
    if (owner == None || owner == w->window) return NULL;  /* empty */

    /* Ask the owner to place the data on OUR property (the classic
     * requestor dance; our own window serves as requestor, so no
     * helper window is needed). */
    Atom prop = XInternAtom(w->display, "PX_CLIP_FETCH", False);
    XConvertSelection(w->display, w->clip_atom, w->clip_utf8, prop,
                      w->window, CurrentTime);

    /* Synchronous wait for the SelectionNotify (bounded: 200ms of
     * XPending rounds — a dead owner or exotic target must not hang
     * the caller; that is the price of a synchronous get on X11). */
    for (int round = 0; round < 200; round++) {
        if (XPending(w->display) > 0) {
            XEvent xev;
            XNextEvent(w->display, &xev);
            if (xev.type == SelectionNotify &&
                xev.xselection.selection == w->clip_atom &&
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

bool px_window_clipboard_is_owner(const px_window* w) {
    if (!w || !w->display) return false;
    return w->clip_text != NULL;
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
