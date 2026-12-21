/*
 * win32.c - Windows GDI backend for Planex (Stage 7+)
 *
 * Uses GDI for software rasterization (StretchDIBits to copy fb
 * pixels to the window). No Direct2D/Direct3D.
 *
 * Stage 14: IME support via IMM32 (Imm* API).
 * - Handles WM_IME_COMPOSITION with GCS_RESULTSTR flag
 * - Gets committed UTF-16 text via ImmGetCompositionStringW
 * - Converts to UTF-8 and fires PX_EV_IME_COMMIT
 *
 * Build:
 *   x86_64-w64-mingw32-gcc -std=c17 -Wall -Wextra -Iinclude \
 *     -DPLANEX_BACKEND_WIN32 \
 *     src/relation.c src/estimate.c src/closure.c src/fb.c src/font.c \
 *     src/font_ttf.c src/app.c src/win32.c examples/counter_perception_window.c \
 *     -o counter.exe -lgdi32 -luser32 -limm32
 */
#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

/* TOUCHF_* (touch input flags): present in newer SDKs' winuser.h;
 * older SDKs (the VS image's, per CI's windows-latest error C2065)
 * ship them only in winuser.h behind WINVER — define the canonical
 * values (winuser.h, WM_POINTER era) if the SDK did not. */
#ifndef TOUCHF_DOWN
#define TOUCHF_DOWN 0x00000001
#endif
#ifndef TOUCHF_UP
#define TOUCHF_UP   0x00000002
#endif
#ifndef TOUCHF_MOVE
#define TOUCHF_MOVE 0x00000004
#endif
#include <imm.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "planex/window.h"
#include "planex/fb.h"

#define PLANEX_WIN32_CLASS_NAME "PlanexWindowClass"

struct px_window {
    HWND         hwnd;
    HDC          hdc;
    HIMC         himc;
    int          width;          /* logical width */
    int          height;         /* logical height */
    double       scale;          /* DPI scale (Stage 15) */
    px_fb*       fb;             /* allocated at physical size */
    bool         should_close;
    bool         visible;
    px_event     queued_event;
    bool         has_queued;
    px_resize_callback on_resize_cb;
    void*              on_resize_user;
    BITMAPINFO   bmi;
    /* v0.10 (ADR-0068): runtime title storage — the current title
     * (UTF-8); set_title converts to UTF-16 for SetWindowTextW. */
    char*        title;
    /* v0.10.1 (ADR-0076): PRIMARY's stored-string degrade — Win32 has
     * no PRIMARY concept; the round-trip contract is served from this
     * per-window copy (the header's ADR-0076 note documents the honest
     * scope: fidelity is X11's alone). */
    char*        prim_text;
    /* v0.10.1 (ADR-0082): fullscreen restore placement + recorded
     * struts (the win32 rung's honest degrade state). */
    struct { int x, y, w, h; } fs_restore;
    int          struts[4];
};

/* v0.10.1 (ADR-0081): one UTF-8 step forward (chars→byte-offset walk).
 * The win32 file's own copy — the repeated-helper norm. */
static uint32_t ev3_utf8_next(const unsigned char** p) {
    const unsigned char* s = *p;
    if (!s[0]) { return 0xFFFFFFFF; }
    if (s[0] < 0x80) { *p += 1; return s[0]; }
    if ((s[0] & 0xE0) == 0xC0 && (s[1] & 0xC0) == 0x80) {
        uint32_t c = ((s[0] & 0x1F) << 6) | (s[1] & 0x3F); *p += 2; return c;
    }
    if ((s[0] & 0xF0) == 0xE0 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80) {
        uint32_t c = ((s[0] & 0x0F) << 12) | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F);
        *p += 3; return c;
    }
    if ((s[0] & 0xF8) == 0xF0 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80 && (s[3] & 0xC0) == 0x80) {
        uint32_t c = ((s[0] & 0x07) << 18) | ((s[1] & 0x3F) << 12) |
                     ((s[2] & 0x3F) << 6) | (s[3] & 0x3F);
        *p += 4; return c;
    }
    *p += 1; return 0xFFFFFFFF;
}

/* Stage 14: Convert UTF-16 (wide) to UTF-8.
 * Returns bytes written (not including NUL), or 0 on failure. */
static int utf16_to_utf8(const wchar_t* wstr, int wlen, char* out, int out_size) {
    if (!wstr || wlen <= 0 || !out || out_size <= 0) return 0;
    int n = WideCharToMultiByte(CP_UTF8, 0, wstr, wlen, out, out_size - 1, NULL, NULL);
    if (n <= 0) return 0;
    out[n] = 0;
    return n;
}

/* Stage 14: Handle IME composition.
 * Called from WM_IME_COMPOSITION when GCS_RESULTSTR is set.
 * Gets the committed text (UTF-16) from IMM32, converts to UTF-8,
 * and queues a PX_EV_IME_COMMIT event. */
static void handle_ime_composition(px_window* w, LPARAM lp) {
    if (!w || !w->himc) return;

    if (lp & GCS_RESULTSTR) {
        /* Committed text available */
        LONG len = ImmGetCompositionStringW(w->himc, GCS_RESULTSTR, NULL, 0);
        if (len > 0) {
            /* len is in bytes; convert to wchar count */
            int wlen = len / sizeof(wchar_t);
            wchar_t* wbuf = (wchar_t*)malloc((size_t)(wlen + 1) * sizeof(wchar_t));
            if (wbuf) {
                ImmGetCompositionStringW(w->himc, GCS_RESULTSTR, wbuf, len);
                wbuf[wlen] = 0;

                /* Convert to UTF-8 */
                char utf8[128];
                int n = utf16_to_utf8(wbuf, wlen, utf8, sizeof(utf8));
                if (n > 0) {
                    w->queued_event.kind = PX_EV_IME_COMMIT;
                    memset(w->queued_event.ime_text, 0, sizeof(w->queued_event.ime_text));
                    strncpy(w->queued_event.ime_text, utf8,
                            sizeof(w->queued_event.ime_text) - 1);
                    w->has_queued = true;
                }
                free(wbuf);
            }
        }
    }

    if (lp & GCS_COMPSTR) {
        /* v0.10.1 (ADR-0081): the preedit's REAL rung — the event
         * class existed since Stage 9 but no backend ever fired it.
         * GCS_COMPSTR is the intermediate text; GCS_CURSORPOS is the
         * IME's caret in CHARACTERS (ImmGetCompositionStringW with
         * GCS_CURSORPOS returns it directly as an int). We queue
         * PX_EV_IME_COMPOSE carrying both; the renderer snaps the
         * caret to the nearest shaped-grapheme boundary (ADR-0079's
         * list) so a mid-cluster IME caret never splits a ligature.
         */
        LONG clen = ImmGetCompositionStringW(w->himc, GCS_COMPSTR, NULL, 0);
        if (clen > 0 && clen < (LONG)sizeof(w->queued_event.ime_text) * 2) {
            int wlen = clen / sizeof(wchar_t);
            wchar_t* wbuf = (wchar_t*)malloc((size_t)(wlen + 1) * sizeof(wchar_t));
            if (wbuf) {
                ImmGetCompositionStringW(w->himc, GCS_COMPSTR, wbuf, clen);
                wbuf[wlen] = 0;
                char utf8[128];
                int n = utf16_to_utf8(wbuf, wlen, utf8, sizeof(utf8));
                if (n > 0) {
                    int caret_chars = (int)ImmGetCompositionStringW(
                        w->himc, GCS_CURSORPOS, NULL, 0);
                    /* chars → BYTE offset: walk the first caret_chars
                     * characters of the UTF-8 string. -1 when the IME
                     * reports none (not composing / ambiguous). */
                    int caret_bytes = -1;
                    if (caret_chars >= 0 && caret_chars <= wlen) {
                        const unsigned char* q = (const unsigned char*)utf8;
                        for (int ci = 0; ci < caret_chars; ci++) {
                            if (!*q) { break; }
                            uint32_t cp = ev3_utf8_next(&q);
                            (void)cp;
                        }
                        caret_bytes = (int)((const char*)q - utf8);
                    }
                    w->queued_event.kind = PX_EV_IME_COMPOSE;
                    memset(w->queued_event.ime_text, 0,
                           sizeof(w->queued_event.ime_text));
                    strncpy(w->queued_event.ime_text, utf8,
                            sizeof(w->queued_event.ime_text) - 1);
                    w->queued_event.ime_caret = caret_bytes;
                    w->has_queued = true;
                }
                free(wbuf);
            }
        } else if (clen == 0) {
            /* Preedit emptied (the IME cancelled): an empty COMPOSE
             * clears the app's preedit line — the documented contract. */
            w->queued_event.kind = PX_EV_IME_COMPOSE;
            w->queued_event.ime_text[0] = 0;
            w->queued_event.ime_caret = 0;
            w->has_queued = true;
        }
    }

    /* Tell IMM32 we handled it */
    ImmReleaseContext(w->hwnd, w->himc);
}

static LRESULT CALLBACK planex_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    px_window* w = (px_window*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    switch (msg) {
        case WM_CLOSE:
            if (w) w->should_close = true;
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        case WM_SIZE:
            if (w) {
                int new_w = LOWORD(lp);
                int new_h = HIWORD(lp);
                if (new_w > 0 && new_h > 0 &&
                    (new_w != w->width || new_h != w->height)) {
                    px_fb_resize(w->fb, new_w, new_h);
                    w->width = new_w;
                    w->height = new_h;
                    if (w->on_resize_cb) {
                        w->on_resize_cb(w, new_w, new_h, w->on_resize_user);
                    }
                }
            }
            return 0;
        case WM_LBUTTONDOWN:
            if (w) {
                w->queued_event.kind = PX_EV_MOUSE_DOWN;
                w->queued_event.x = (int)(short)LOWORD(lp);
                w->queued_event.y = (int)(short)HIWORD(lp);
                w->queued_event.button = 1;
                w->has_queued = true;
            }
            return 0;
        case WM_LBUTTONUP:
            if (w) {
                w->queued_event.kind = PX_EV_MOUSE_UP;
                w->queued_event.x = (int)(short)LOWORD(lp);
                w->queued_event.y = (int)(short)HIWORD(lp);
                w->queued_event.button = 1;
                w->has_queued = true;
            }
            return 0;
        case WM_MOUSEMOVE:
            if (w) {
                w->queued_event.kind = PX_EV_MOUSE_MOVE;
                w->queued_event.x = (int)(short)LOWORD(lp);
                w->queued_event.y = (int)(short)HIWORD(lp);
                w->queued_event.button = 0;
                w->has_queued = true;
            }
            return 0;
        case WM_TOUCH: {
            /* v0.10 (ADR-0069): legacy Windows touch (WM_TOUCH, the
             * always-available route; WM_POINTER's per-pointer API is
             * the Vista+ dual route — WM_TOUCH keeps one code path).
             * Each message carries N contacts; each contact has an id
             * + x/y in 1/100-inch coords scaled to screen pixels via
             * TOUCH_COORD_TO_PIXEL. */
            if (!w) return DefWindowProc(hwnd, msg, wp, lp);
            UINT n = LOWORD(wp);
            TOUCHINPUT ti[8];
            if (n > 8) n = 8;
            if (GetTouchInputInfo((HTOUCHINPUT)lp, n, ti, sizeof(TOUCHINPUT))) {
                for (UINT i = 0; i < n; i++) {
                    px_event* q = &w->queued_event;
                    q->touch_id = (int)ti[i].dwID;
                    q->x = TOUCH_COORD_TO_PIXEL(ti[i].x);
                    q->y = TOUCH_COORD_TO_PIXEL(ti[i].y);
                    /* Screen coords → client coords. */
                    POINT pt = { q->x, q->y };
                    ScreenToClient(hwnd, &pt);
                    q->x = pt.x; q->y = pt.y;
                    if (ti[i].dwFlags & TOUCHF_DOWN) {
                        q->kind = PX_EV_TOUCH_BEGIN;
                    } else if (ti[i].dwFlags & TOUCHF_UP) {
                        q->kind = PX_EV_TOUCH_END;
                    } else {
                        q->kind = PX_EV_TOUCH_MOVE;
                    }
                    w->has_queued = true;
                    /* NOTE: N contacts in one message collapse to the
                     * LAST queued here (the queue is one slot — the
                     * pre-existing single-queue design; touch pairs
                     * interleaved with other events still hold order
                     * per contact). Documented ADR-0069 honest corner. */
                }
                CloseTouchInputHandle((HTOUCHINPUT)lp);
            }
            return 0;
        }
        case WM_MOUSEWHEEL:
            /* v0.6: scroll wheel. WHEEL_DELTA per detent; positive wParam
             * = wheel rotated forward (toward user) = scroll up. */
            if (w) {
                w->queued_event.kind = PX_EV_WHEEL;
                w->queued_event.x = (int)(short)LOWORD(lp);
                w->queued_event.y = (int)(short)HIWORD(lp);
                w->queued_event.wheel_dy =
                    -((int)(short)HIWORD(wp)) / WHEEL_DELTA;
                w->has_queued = true;
            }
            return 0;
        case WM_KEYDOWN:
            /* WM_KEYDOWN gives virtual key codes (VK_*), not ASCII.
             * Don't set key_char here — let WM_CHAR handle printable chars.
             * Only handle special keys that WM_CHAR won't produce. */
            if (w && !w->has_queued) {
                /* v0.9 (ADR-0034): the arrow quartet first — WM_CHAR
                 * never fires for arrows, and the framework named
                 * keys ride ev.key (key_char stays 0: arrows are
                 * not printable). The release half is WM_KEYUP
                 * below — the keyboard process's commit. */
                int named = 0;
                switch (wp) {
                    case VK_UP:    named = PX_KEY_UP;    break;
                    case VK_DOWN:  named = PX_KEY_DOWN;  break;
                    case VK_LEFT:  named = PX_KEY_LEFT;  break;
                    case VK_RIGHT: named = PX_KEY_RIGHT; break;
                    default: break;
                }
                if (named) {
                    w->queued_event.kind = PX_EV_KEY_DOWN;
                    w->queued_event.key = named;
                    w->queued_event.key_char = 0;
                    w->has_queued = true;
                    return 0;
                }
                /* Map special keys to ASCII equivalents */
                char c = 0;
                switch (wp) {
                    case VK_RETURN: c = '\n'; break;
                    case VK_BACK:   c = 127; break;  /* DEL = backspace */
                    case VK_TAB:     c = '\t'; break;
                    case VK_ESCAPE:  c = 27; break;
                    default: break;  /* Let WM_CHAR handle printable keys */
                }
                if (c) {
                    w->queued_event.kind = PX_EV_KEY_DOWN;
                    w->queued_event.key_char = c;
                    w->has_queued = true;
                }
            }
            return 0;
        case WM_KEYUP:
            /* v0.9 (ADR-0034): the release of the arrow quartet —
             * the commit half of the keyboard process form. Other
             * key-ups are not queued (the pre-v0.9 behavior: no
             * consumer existed for them). */
            if (w && !w->has_queued) {
                int named = 0;
                switch (wp) {
                    case VK_UP:    named = PX_KEY_UP;    break;
                    case VK_DOWN:  named = PX_KEY_DOWN;  break;
                    case VK_LEFT:  named = PX_KEY_LEFT;  break;
                    case VK_RIGHT: named = PX_KEY_RIGHT; break;
                    default: break;
                }
                if (named) {
                    w->queued_event.kind = PX_EV_KEY_UP;
                    w->queued_event.key = named;
                    w->queued_event.key_char = 0;
                    w->has_queued = true;
                }
            }
            return 0;
        case WM_CHAR:
            /* Stage 14: WM_CHAR gives us the actual character (ASCII or UTF-16).
             * This always overrides WM_KEYDOWN for printable keys.
             * For ASCII (0x20-0x7E), use as KEY_DOWN.
             * For non-ASCII, fire IME_COMMIT with UTF-8 conversion. */
            if (w) {
                wchar_t wc = (wchar_t)wp;
                if (wc >= 0x20 && wc < 0x80) {
                    /* ASCII printable — override any WM_KEYDOWN event */
                    w->queued_event.kind = PX_EV_KEY_DOWN;
                    w->queued_event.key_char = (char)wc;
                    w->has_queued = true;
                } else if (wc != 0) {
                    /* Non-ASCII char — convert to UTF-8 */
                    wchar_t wstr[2] = { wc, 0 };
                    char utf8[8];
                    int n = utf16_to_utf8(wstr, 1, utf8, sizeof(utf8));
                    if (n > 0) {
                        w->queued_event.kind = PX_EV_IME_COMMIT;
                        memset(w->queued_event.ime_text, 0,
                               sizeof(w->queued_event.ime_text));
                        strncpy(w->queued_event.ime_text, utf8,
                                sizeof(w->queued_event.ime_text) - 1);
                        w->queued_event.key_char = 0;
                        w->has_queued = true;
                    }
                }
            }
            return 0;
        case WM_IME_SETCONTEXT:
            /* IME is being activated/deactivated. Let DefWindowProc
             * handle the default behavior (show/hide IME UI). */
            break;
        case WM_IME_STARTCOMPOSITION:
            /* IME composition starting — could show preedit window here */
            break;
        case WM_IME_COMPOSITION:
            /* Stage 14: IME composition event.
             * GCS_RESULTSTR = committed text available
             * GCS_COMPSTR = preedit text (intermediate) */
            if (w) {
                w->himc = ImmGetContext(hwnd);
                if (w->himc) {
                    handle_ime_composition(w, lp);
                }
            }
            if (!(lp & GCS_RESULTSTR)) {
                /* If no result string, let DefWindowProc handle it */
                return DefWindowProc(hwnd, msg, wp, lp);
            }
            return 0;
        case WM_IME_ENDCOMPOSITION:
            /* IME composition ended */
            break;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

static bool s_class_registered = false;

const char* px_window_backend_name(void) {
    return "win32";
}

px_window* px_window_new(int width, int height, const char* title) {
    if (!s_class_registered) {
        WNDCLASSA wc = {0};
        wc.lpfnWndProc   = planex_wndproc;
        wc.hInstance     = GetModuleHandle(NULL);
        wc.lpszClassName = PLANEX_WIN32_CLASS_NAME;
        wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
        if (!RegisterClassA(&wc)) {
            fprintf(stderr, "Planex Win32: RegisterClass failed\n");
            return NULL;
        }
        s_class_registered = true;
    }

    px_window* w = (px_window*)calloc(1, sizeof(px_window));
    if (!w) return NULL;
    /* v0.10 (ADR-0068): title storage starts at the creation title. */
    {
        const char* t0 = title ? title : "";
        size_t n = strlen(t0) + 1;
        w->title = (char*)malloc(n);
    w->prim_text = NULL;   /* ADR-0076 */
        if (w->title) memcpy(w->title, t0, n);
        else { free(w); return NULL; }
    }
    w->width  = width;
    w->height = height;
    w->should_close = false;
    w->visible = false;
    w->has_queued = false;
    w->himc = NULL;

    /* Stage 15: enable DPI awareness + detect scale.
     * SetProcessDpiAwareness (Win 8.1+) or SetProcessDPIAware (Vista+).
     * GetDpiForWindow (Win 10 1607+) or GetDeviceCaps(LOGPIXELSX). */
    HMODULE user32 = GetModuleHandleA("user32.dll");
    typedef BOOL (WINAPI *SetProcessDpiAwarenessContext_t)(HANDLE);
    typedef UINT (WINAPI *GetDpiForWindow_t)(HWND);
    SetProcessDpiAwarenessContext_t set_ctx =
        (SetProcessDpiAwarenessContext_t)GetProcAddress(user32, "SetProcessDpiAwarenessContext");
    GetDpiForWindow_t get_dpi =
        (GetDpiForWindow_t)GetProcAddress(user32, "GetDpiForWindow");
    if (set_ctx) {
        set_ctx((HANDLE)-4);  /* DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 */
    } else {
        SetProcessDPIAware();
    }

    RECT rc = { 0, 0, width, height };
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);

    w->hwnd = CreateWindowExA(
        0,
        PLANEX_WIN32_CLASS_NAME,
        title ? title : "Planex",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rc.right - rc.left, rc.bottom - rc.top,
        NULL, NULL, GetModuleHandle(NULL), NULL);

    /* v0.10 (ADR-0069): register for legacy WM_TOUCH (the always-
     * available Windows touch route). */
    RegisterTouchWindow(w->hwnd, 0);
    if (!w->hwnd) {
        fprintf(stderr, "Planex Win32: CreateWindow failed\n");
        free(w);
        return NULL;
    }

    /* Detect DPI scale */
    if (get_dpi) {
        UINT dpi = get_dpi(w->hwnd);
        w->scale = (double)dpi / 96.0;
    } else {
        HDC screen_dc = GetDC(NULL);
        int dpi = GetDeviceCaps(screen_dc, LOGPIXELSX);
        ReleaseDC(NULL, screen_dc);
        w->scale = (double)dpi / 96.0;
    }
    if (w->scale < 1.0) w->scale = 1.0;

    /* Allocate fb at physical size */
    int pw = (int)(w->width * w->scale);
    int ph = (int)(w->height * w->scale);
    w->fb = px_fb_new(pw, ph);
    if (!w->fb) {
        free(w);
        return NULL;
    }

    SetWindowLongPtr(w->hwnd, GWLP_USERDATA, (LONG_PTR)w);
    w->hdc = GetDC(w->hwnd);

    memset(&w->bmi, 0, sizeof(w->bmi));
    w->bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    w->bmi.bmiHeader.biWidth = width;
    w->bmi.bmiHeader.biHeight = -height;
    w->bmi.bmiHeader.biPlanes = 1;
    w->bmi.bmiHeader.biBitCount = 32;
    w->bmi.bmiHeader.biCompression = BI_RGB;

    /* Stage 14: Associate IME context with the window.
     * ImmGetContext retrieves the default IMC; we don't need to
     * create a custom one for basic IME support. */
    w->himc = ImmGetContext(w->hwnd);
    if (w->himc) {
        /* Enable IME for this window */
        ImmAssociateContext(w->hwnd, w->himc);
    }

    return w;
}

void px_window_free(px_window* w) {
    if (!w) return;
    free(w->prim_text);   /* ADR-0076 */
    free(w->title);   /* v0.10: runtime-title storage */
    if (w->himc) ImmReleaseContext(w->hwnd, w->himc);
    if (w->hwnd) {
        SetWindowLongPtr(w->hwnd, GWLP_USERDATA, 0);
        ReleaseDC(w->hwnd, w->hdc);
    }
    if (w->fb) px_fb_free(w->fb);
    free(w);
}

void px_window_on_resize(px_window* w, px_resize_callback cb, void* user) {
    if (!w) return;
    w->on_resize_cb   = cb;
    w->on_resize_user = user;
}

int px_window_width(const px_window* w)  { return w ? w->width  : 0; }
int px_window_height(const px_window* w) { return w ? w->height : 0; }
double px_window_scale(const px_window* w) { return w ? w->scale : 1.0; }
int px_window_fb_width(const px_window* w) {
    return w ? (int)(w->width * w->scale) : 0;
}
int px_window_fb_height(const px_window* w) {
    return w ? (int)(w->height * w->scale) : 0;
}

px_fb* px_window_fb(px_window* w) {
    return w ? w->fb : NULL;
}

int px_window_show(px_window* w) {
    if (!w) return -1;
    ShowWindow(w->hwnd, SW_SHOW);
    UpdateWindow(w->hwnd);
    w->visible = true;
    return 0;
}

/* v0.10.1 (ADR-0081): the test-injection entry, the win32 twin of
 * headless's — the SAME contract (a script line parsed into the
 * queued slot; poll_event serves it first). Exists so tests that
 * script the event channels link on EVERY backend, not only headless
 * (the 013ea50 LNK2019: test_preedit referenced the symbol and the
 * windows job links win32.c). The parser is win32's own minimal set
 * — the headless channel's full grammar lives in headless.c; the
 * shared lines a test may use on any backend are the preedit pair
 * and the close, defined HERE as the portable core.
 * ('i <text> <caret_chars>' / 'I' / 'q'). */
/* v0.10.1 (ADR-0082): fullscreen — the win32 rung. Borderless over
 * the monitor the window is on (GetMonitorInfo + SetWindowPos); the
 * toggle remembers the old placement for restore. Fire-and-forget
 * contract: we do not wait for confirmation. */
int px_window_set_fullscreen(px_window* w, bool fullscreen) {
    if (!w || !w->hwnd) return -1;
    if (fullscreen) {
        HMONITOR hm = MonitorFromWindow(w->hwnd, MONITOR_DEFAULTTONEAREST);
        if (!hm) return -1;
        MONITORINFO mi; mi.cbSize = sizeof(mi);
        if (!GetMonitorInfo(hm, &mi)) return -1;
        RECT rc; GetWindowRect(w->hwnd, &rc);
        w->fs_restore.x = rc.left; w->fs_restore.y = rc.top;
        w->fs_restore.w = rc.right - rc.left; w->fs_restore.h = rc.bottom - rc.top;
        DWORD style = (DWORD)GetWindowLongPtr(w->hwnd, GWL_STYLE);
        SetWindowLongPtr(w->hwnd, GWL_STYLE, style & ~(WS_CAPTION | WS_THICKFRAME));
        SetWindowPos(w->hwnd, HWND_TOP,
                     mi.rcMonitor.left, mi.rcMonitor.top,
                     mi.rcMonitor.right - mi.rcMonitor.left,
                     mi.rcMonitor.bottom - mi.rcMonitor.top,
                     SWP_FRAMECHANGED);
        return 0;
    } else {
        DWORD style = (DWORD)GetWindowLongPtr(w->hwnd, GWL_STYLE);
        SetWindowLongPtr(w->hwnd, GWL_STYLE, style | WS_CAPTION | WS_THICKFRAME);
        SetWindowPos(w->hwnd, NULL, w->fs_restore.x, w->fs_restore.y,
                     w->fs_restore.w, w->fs_restore.h, SWP_FRAMECHANGED);
        return 0;
    }
}

/* ADR-0082 struts: the win32 rung records only — the honest degrade
 * (AppBar SHAppBarMessage exists but is a shell notification, not a
 * reservation; faking one is worse than recording). */
int px_window_set_struts(px_window* w, int left, int right, int top, int bottom) {
    if (!w) return -1;
    w->struts[0] = left < 0 ? 0 : left;
    w->struts[1] = right < 0 ? 0 : right;
    w->struts[2] = top < 0 ? 0 : top;
    w->struts[3] = bottom < 0 ? 0 : bottom;
    return 0;
}

bool px_test_inject_event(px_window* w, const char* script_line) {
    if (!w || !script_line || !script_line[0]) return false;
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
                const unsigned char* q = (const unsigned char*)ev.ime_text;
                for (int ci = 0; ci < caret_chars; ci++) {
                    if (!*q) break;
                    uint32_t cp = ev3_utf8_next(&q);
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

px_event px_window_poll_event(px_window* w) {
    px_event ev = { .kind = PX_EV_NONE };
    if (!w) return ev;

    if (w->has_queued) {
        ev = w->queued_event;
        w->has_queued = false;
        return ev;
    }

    MSG msg;
    while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
        if (w->has_queued) {
            ev = w->queued_event;
            w->has_queued = false;
            return ev;
        }
        if (w->should_close) {
            ev.kind = PX_EV_CLOSE;
            return ev;
        }
    }
    return ev;
}

void px_window_present(px_window* w) {
    if (!w || !w->fb) return;

    /* Stage 15: fb is at physical resolution (logical * scale).
     * BITMAPINFO must match fb dimensions, but StretchDIBits stretches
     * from physical fb size to logical window size. */
    int fb_w = px_fb_width(w->fb);
    int fb_h = px_fb_height(w->fb);

    if (w->bmi.bmiHeader.biWidth != fb_w ||
        w->bmi.bmiHeader.biHeight != -fb_h) {
        w->bmi.bmiHeader.biWidth = fb_w;
        w->bmi.bmiHeader.biHeight = -fb_h;
    }

    /* Source: physical fb pixels (fb_w x fb_h)
     * Dest: logical window client area (w->width x w->height)
     * StretchDIBits handles the scaling */
    const uint32_t* pixels = px_fb_pixels(w->fb);
    StretchDIBits(w->hdc,
                   0, 0, w->width, w->height,
                   0, 0, fb_w, fb_h,
                   pixels, &w->bmi,
                   DIB_RGB_COLORS, SRCCOPY);
}

void px_window_close(px_window* w) {
    if (!w) return;
    w->should_close = true;
    if (w->hwnd) PostMessage(w->hwnd, WM_CLOSE, 0, 0);
}

bool px_window_should_close(const px_window* w) {
    return w ? w->should_close : true;
}

/* ============================================================
 * Runtime title (v0.10, ADR-0068 — the gap ADR-0066 registered).
 * Win32: SetWindowTextW with the UTF-16 conversion of the UTF-8
 * title (the Win32 ANSI variant would lose the non-ACP glyphs).
 * ============================================================ */

int px_window_set_title(px_window* w, const char* title) {
    if (!w || !w->hwnd || !title || !title[0]) return -1;

    char* dup = (char*)malloc(strlen(title) + 1);
    if (!dup) return -1;
    strcpy(dup, title);
    free(w->title);
    w->title = dup;

    int wlen = MultiByteToWideChar(CP_UTF8, 0, title, -1, NULL, 0);
    if (wlen <= 0) return -1;
    wchar_t* ws = (wchar_t*)malloc((size_t)wlen * sizeof(wchar_t));
    if (!ws) return -1;
    MultiByteToWideChar(CP_UTF8, 0, title, -1, ws, wlen);
    BOOL ok = SetWindowTextW(w->hwnd, ws);
    free(ws);
    return ok ? 0 : -1;
}

const char* px_window_title(const px_window* w) {
    return w ? w->title : NULL;
}

/* ============================================================
 * Clipboard (v0.10, ADR-0064 — Win32 clipboard API)
 *
 * Spec: Microsoft Win32 API, winuser.h — OpenClipboard/EmptyClipboard/
 * SetClipboardData with CF_UNICODETEXT for copy; GetClipboardData for
 * paste. WM_CLIPBOARDUPDATE watching is deliberately NOT wired into
 * poll_event (clipboard-watching is outside this surface — see the
 * header's ownership note).
 * ============================================================ */

int px_window_clipboard_set_text(px_window* w, const char* text) {
    if (!w || !w->hwnd || !text) return -1;

    int wlen = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0);
    if (wlen <= 0) return -1;

    /* GlobalAlloc'd HGLOBAL with room for the full UTF-16 string; the
     * system owns the memory after SetClipboardData succeeds (the
     * documented transfer-of-ownership contract). */
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, (SIZE_T)wlen * sizeof(wchar_t));
    if (!h) return -1;
    wchar_t* ws = (wchar_t*)GlobalLock(h);
    if (!ws) { GlobalFree(h); return -1; }
    MultiByteToWideChar(CP_UTF8, 0, text, -1, ws, wlen);
    GlobalUnlock(h);

    if (!OpenClipboard(w->hwnd) ||
        !EmptyClipboard() ||
        !SetClipboardData(CF_UNICODETEXT, h)) {
        GlobalFree(h);   /* transfer failed — we keep ownership */
        CloseClipboard();
        return -1;
    }
    CloseClipboard();
    return 0;
}

char* px_window_clipboard_get_text(px_window* w) {
    if (!w || !w->hwnd) return NULL;

    if (!OpenClipboard(w->hwnd)) return NULL;
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    if (!h) { CloseClipboard(); return NULL; }

    const wchar_t* ws = (const wchar_t*)GlobalLock(h);
    if (!ws) { CloseClipboard(); return NULL; }

    size_t wlen = 0;
    while (ws[wlen]) wlen++;

    int n = WideCharToMultiByte(CP_UTF8, 0, ws, (int)wlen, NULL, 0, NULL, NULL);
    char* out = (n > 0) ? (char*)malloc((size_t)n + 1) : NULL;
    if (out) {
        WideCharToMultiByte(CP_UTF8, 0, ws, (int)wlen, out, n, NULL, NULL);
        out[n] = 0;
    }
    GlobalUnlock(h);
    CloseClipboard();
    return out;   /* caller frees */
}

bool px_window_clipboard_is_owner(const px_window* w) {
    if (!w || !w->hwnd) return false;
    return GetClipboardOwner() == w->hwnd;
}

/* ============================================================
 * PRIMARY selection (v0.10.1, ADR-0076) — Win32 degrade: Win32 has
 * no PRIMARY concept (middle-click paste is a desktop/WM feature,
 * not a selection an app can own). The honest degrade: a stored
 * string per window; set/get/is_owner round-trip it. The surface's
 * CONTRACT is the string round-trip; platform fidelity is X11's
 * alone (window.h's ADR-0076 note).
 * ============================================================ */
int px_window_primary_set_text(px_window* w, const char* text) {
    if (!w || !text) return -1;
    free(w->prim_text);
    w->prim_text = (char*)malloc(strlen(text) + 1);
    if (!w->prim_text) return -1;
    strcpy(w->prim_text, text);
    return 0;
}
char* px_window_primary_get_text(px_window* w) {
    if (!w || !w->prim_text) return NULL;
    char* out = (char*)malloc(strlen(w->prim_text) + 1);
    if (out) strcpy(out, w->prim_text);
    return out;
}
bool px_window_primary_is_owner(const px_window* w) {
    return w && w->prim_text != NULL;
}



/* Non-win32 hosts: this TU reduces to nothing by design (the whole body
 * is the win32 implementation). ISO C forbids an empty translation unit
 * under -Wpedantic; one external declaration keeps the TU non-empty
 * without introducing any symbol. */
#endif /* _WIN32 */

/* Non-win32 hosts: the whole body above is the Windows implementation,
 * so this TU reduces to nothing on other hosts. ISO C forbids an empty
 * translation unit under -Wpedantic; this external declaration keeps
 * the TU non-empty without introducing any symbol. */
extern int px_win32_tu_placeholder;
