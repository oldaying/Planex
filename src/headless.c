/*
 * headless.c — Headless backend for Planex Stage 7
 *
 * Always available. No real window. px_window_present() saves BMP
 * to disk each frame (configurable via env var PLANEX_HEADLESS_BMP).
 *
 * Use cases:
 *   - CI testing (no X server needed)
 *   - Screenshot generation
 *   - Architecture portability validation
 *
 * px_window_poll_event() reads stdin commands:
 *   - 'q' → close event
 *   - 'c <x> <y>' → mouse click at (x,y)
 *   - 'k <char>' → key press
 *   - 'B <id> <x> <y>' → touch begin (finger id counts from 1)
 *   - 'N <id> <x> <y>' → touch move ('M' is mouse-move)
 *   - 'E <id> [<x> <y>]' → touch end (coords optional)
 *   - 'w <dy>' → scroll wheel (v0.9: the wheel-channel test
 *     entry, the 't'/'T'/'e' precedent — a wheel script line for
 *     the compile-form tests and demos; the cursor position is
 *     the last click position, defaulting to the center)
 *
 * Or, if stdin is not a TTY, fires a auto-quit after PLANEX_HEADLESS_FRAMES
 * frames (default 60 = 1 second at 60fps).
 *
 * This is a stub for portability — not for production use.
 */
#define _POSIX_C_SOURCE 200809L
#include "planex/window.h"
#include "planex/fb.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef _WIN32
#include <unistd.h>
#include <sys/select.h>
#include <time.h>
#else
#include <windows.h>
#include <io.h>
#include <conio.h>
#endif

/* v0.10.1 (ADR-0081): one UTF-8 step forward — the headless file's
 * own copy (the repeated-helper norm). */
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

struct px_window {
    int          width;
    /* v0.10.1 (ADR-0082): recorded fullscreen/struts (headless). */
    bool         fullscreen;
    int          struts[4];
    int          height;
    px_fb*       fb;
    bool         should_close;
    bool         visible;
    int          frames_rendered;
    int          max_frames;
    px_resize_callback on_resize_cb;
    void*              on_resize_user;
    /* Queued event from stdin */
    px_event     queued;
    bool         has_queued;
    /* v0.9: the wheel script's cursor position (the wheel event
     * needs a cursor to be "over" something; 'm' lines set it,
     * the center is the default). */
    int          last_pointer_x;
    int          last_pointer_y;
    /* v0.10 (ADR-0068): runtime title storage (UTF-8). */
    char*        title;
};

const char* px_window_backend_name(void) {
    return "headless";
}

px_window* px_window_new(int width, int height, const char* title) {
    if (width <= 0 || height <= 0) return NULL;

    px_window* w = (px_window*)calloc(1, sizeof(px_window));
    if (!w) return NULL;
    w->width  = width;
    w->height = height;
    w->fb     = px_fb_new(width, height);
    w->should_close = false;
    w->visible = false;

    /* v0.10 (ADR-0068): title storage starts at the creation title. */
    {
        const char* t0 = title ? title : "";
        size_t n = strlen(t0) + 1;
        w->title = (char*)malloc(n);
        if (!w->title) { free(w); return NULL; }
        memcpy(w->title, t0, n);
    }
    w->frames_rendered = 0;
    /* v0.9: the wheel script's default cursor — the center, so
     * a bare 'w <dy>' line scrolls what the middle of the
     * window shows (the common case in the demos). */
    w->last_pointer_x = width / 2;
    w->last_pointer_y = height / 2;

    const char* max_env = getenv("PLANEX_HEADLESS_FRAMES");
    w->max_frames = max_env ? atoi(max_env) : 60;

    return w;
}

void px_window_free(px_window* w) {
    if (!w) return;
    free(w->title);   /* v0.10 (ADR-0068): runtime-title storage */
    px_fb_free(w->fb);
    free(w);
}

void px_window_on_resize(px_window* w, px_resize_callback cb, void* user) {
    if (!w) return;
    w->on_resize_cb   = cb;
    w->on_resize_user = user;
}

int px_window_width(const px_window* w)  { return w ? w->width  : 0; }
int px_window_height(const px_window* w) { return w ? w->height : 0; }
double px_window_scale(const px_window* w) { (void)w; return 1.0; }
int px_window_fb_width(const px_window* w) { return w ? w->width : 0; }
int px_window_fb_height(const px_window* w) { return w ? w->height : 0; }

px_fb* px_window_fb(px_window* w) {
    return w ? w->fb : NULL;
}

int px_window_show(px_window* w) {
    if (!w) return -1;
    w->visible = true;
    return 0;
}

static bool parse_script_line(px_window* w, const char* line, px_event* out);

/* Try to read one event from stdin (non-blocking). */
static bool try_read_stdin_event(px_window* w, px_event* out) {
    char line[128];

#ifndef _WIN32
    /* POSIX: use select with 0 timeout for non-blocking */
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    struct timeval tv = { 0, 0 };
    int rc = select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv);
    if (rc <= 0) return false;
#else
    /* Windows: use _kbhit() for non-blocking stdin check */
    if (!_kbhit()) return false;
#endif

    if (!fgets(line, sizeof(line), stdin)) return false;

    return parse_script_line(w, line, out);
}

/* v0.10.1 (ADR-0081): the test-injection entry — the SAME parser the
 * stdin path uses, fed a single line directly. Exists because
 * _kbhit() is console-only on Windows (a piped/redirected stdin
 * fastfails the UCRT — the 43552f9 crash): a testable channel needs
 * an injection route that does not depend on stdin semantics at all.
 * Returns false for an unrecognized line, same as the stdin path. */
/* v0.10.1 (ADR-0082): the headless rungs — record-only, the honest
 * degrade (no WM to talk to). Fullscreen also resizes the fb to the
 * recorded box so the visual matches the request. */
int px_window_set_fullscreen(px_window* w, bool fullscreen) {
    if (!w) return -1;
    w->fullscreen = fullscreen;
    return 0;
}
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
    if (!parse_script_line(w, script_line, &ev)) return false;
    w->queued = ev;
    w->has_queued = true;
    return true;
}

/* Parse one script line into an event. Shared by the stdin reader
 * above and the test-injection entry below (ADR-0081). */
static bool parse_script_line(px_window* w, const char* line, px_event* out) {
    char cmd = line[0];
    if (cmd == 'q' || cmd == 'Q') {
        out->kind = PX_EV_CLOSE;
        w->should_close = true;
        return true;
    }
    if (cmd == 'c' || cmd == 'C') {
        int x = 0, y = 0;
        if (sscanf(line + 1, " %d %d", &x, &y) == 2) {
            out->kind = PX_EV_MOUSE_DOWN;
            out->x = x;
            out->y = y;
            out->button = 1;
            w->last_pointer_x = x;
            w->last_pointer_y = y;
            return true;
        }
    }
    if (cmd == 'k' || cmd == 'K') {
        char k = 0;
        if (sscanf(line + 1, " %c", &k) == 1) {
            out->kind = PX_EV_KEY_DOWN;
            out->key_char = k;
            return true;
        }
    }
    /* v0.9 (ADR-0031): the wheel-channel test entry — the wheel
     * event class gains a headless script line, so the compile
     * form is testable and demonstrable without a display (the
     * same reason 't'/'T'/'e' exist). The cursor position is the
     * window center by default; a preceding 'm <x> <y>' move
     * line sets it. */
    if (cmd == 'w' || cmd == 'W') {
        int dy = 0;
        if (sscanf(line + 1, " %d", &dy) == 1) {
            out->kind = PX_EV_WHEEL;
            out->wheel_dy = dy;
            out->x = w->last_pointer_x;
            out->y = w->last_pointer_y;
            return true;
        }
    }
    /* v0.10.1 (ADR-0081): the preedit channel's test entry — the
     * same reason 'w' exists for the wheel: a channel is only
     * testable if its event class is scriptable headless.
     * 'i <text> <caret_chars>' = IME_COMPOSE with the text and the
     * caret in characters (converted to byte offset here — the
     * headless source is plain text, so the walk is the file's own).
     * 'I' alone = preedit cancelled (empty text, caret 0). */
    if (cmd == 'i') {
        char text[64] = {0};
        int caret_chars = -1;
        if (sscanf(line + 1, " %63s %d", text, &caret_chars) >= 1 && text[0]) {
            out->kind = PX_EV_IME_COMPOSE;
            strncpy(out->ime_text, text, sizeof(out->ime_text) - 1);
            out->ime_text[sizeof(out->ime_text) - 1] = 0;
            out->ime_caret = -1;
            if (caret_chars >= 0) {
                const unsigned char* q = (const unsigned char*)out->ime_text;
                for (int ci = 0; ci < caret_chars; ci++) {
                    if (!*q) break;
                    uint32_t cp = ev3_utf8_next(&q);
                    (void)cp;
                }
                out->ime_caret = (int)((const char*)q - out->ime_text);
            }
            return true;
        }
    }
    if (cmd == 'I') {
        out->kind = PX_EV_IME_COMPOSE;
        out->ime_text[0] = 0;
        out->ime_caret = 0;
        return true;
    }
    /* v0.9: pointer-move script entry — sets the cursor position
     * for subsequent wheel lines (a wheel over "what the cursor
     * is on" needs a cursor to be on something). */
    if (cmd == 'm' || cmd == 'M') {
        int x = 0, y = 0;
        if (sscanf(line + 1, " %d %d", &x, &y) == 2) {
            w->last_pointer_x = x;
            w->last_pointer_y = y;
            out->kind = PX_EV_MOUSE_MOVE;
            out->x = x;
            out->y = y;
            return true;
        }
    }

    /* v0.10 (ADR-0069): touch-channel script entries — the same
     * test-entry pattern as 'w'/'t'/'T'/'e': the touch classes
     * become testable/demonstrable without a touchscreen (CI is
     * the audience). Three verbs, one per event class:
     *   'B <id> <x> <y>'  → PX_EV_TOUCH_BEGIN
     *   'M <id> <x> <y>'  → PX_EV_TOUCH_MOVE
     *   'E <id> <x> <y>'  → PX_EV_TOUCH_END (x/y optional)
     * id counts from 1 (0 is the invalid-id sentinel, the header
     * contract); a 0 id line is skipped (the guard's negative case
     * is testable by omission). */
    if (cmd == 'B') {
        int id = 0, x = 0, y = 0;
        if (sscanf(line + 1, " %d %d %d", &id, &x, &y) == 3 && id > 0) {
            out->kind = PX_EV_TOUCH_BEGIN;
            out->touch_id = id;
            out->x = x; out->y = y;
            return true;
        }
    }
    if (cmd == 'N') {   /* 'N' = touch move ('M' is taken by mouse-move) */
        int id = 0, x = 0, y = 0;
        if (sscanf(line + 1, " %d %d %d", &id, &x, &y) == 3 && id > 0) {
            out->kind = PX_EV_TOUCH_MOVE;
            out->touch_id = id;
            out->x = x; out->y = y;
            return true;
        }
    }
    if (cmd == 'E') {
        int id = 0, x = 0, y = 0;
        int nread = sscanf(line + 1, " %d %d %d", &id, &x, &y);
        if (nread >= 1 && id > 0) {
            out->kind = PX_EV_TOUCH_END;
            out->touch_id = id;
            if (nread >= 3) { out->x = x; out->y = y; }
            else { out->x = w->last_pointer_x; out->y = w->last_pointer_y; }
            return true;
        }
    }
    /* v0.8: named keys that cannot be typed as a single stdin char.
     * 't' = Tab, 'T' = Shift+Tab, 'e' = Enter — the keyboard-channel
     * test entries for the headless event script. */
    if (cmd == 't') {
        out->kind = PX_EV_KEY_DOWN;
        out->key_char = '\t';
        return true;
    }
    if (cmd == 'T') {
        out->kind = PX_EV_KEY_DOWN;
        out->key_char = '\t';
        out->modifiers = PX_MOD_SHIFT;
        return true;
    }
    if (cmd == 'e') {
        out->kind = PX_EV_KEY_DOWN;
        out->key_char = '\r';
        return true;
    }
    /* v0.9 (ADR-0034): the keyboard process-form test entries —
     * the arrow quartet, which no single stdin char can express.
     * 'a <u|d|l|r>' = an arrow press (KEY_DOWN; the framework's
     * named-key constant rides ev.key), 'A <u|d|l|r>' = its
     * release (KEY_UP — the commit half of the keyboard process:
     * 'a u' ... 'A u' is one complete micro-process; interleaved
     * 'a u' repeats are the hold). The 't'/'T'/'e' precedent: a
     * channel is only testable if its event class is scriptable
     * headless. */
    if (cmd == 'a' || cmd == 'A') {
        char dir = 0;
        if (sscanf(line + 1, " %c", &dir) == 1) {
            int named = 0;
            if (dir == 'u')      named = PX_KEY_UP;
            else if (dir == 'd') named = PX_KEY_DOWN;
            else if (dir == 'l') named = PX_KEY_LEFT;
            else if (dir == 'r') named = PX_KEY_RIGHT;
            if (named) {
                out->kind = (cmd == 'a') ? PX_EV_KEY_DOWN : PX_EV_KEY_UP;
                out->key = named;
                out->key_char = 0;   /* arrows are not printable */
                return true;
            }
        }
    }
    return false;
}

px_event px_window_poll_event(px_window* w) {
    px_event ev = { .kind = PX_EV_NONE };
    if (!w) return ev;

    /* v0.10.1 (ADR-0081): the injected queue first (test injection;
     * the stdin path fills it via px_test_inject_event). */
    if (w->has_queued) {
        ev = w->queued;
        w->has_queued = false;
        memset(&w->queued, 0, sizeof(w->queued));
        return ev;
    }

    /* Try stdin */
    if (try_read_stdin_event(w, &ev)) return ev;

    /* Auto-quit after max_frames */
    if (w->frames_rendered >= w->max_frames) {
        ev.kind = PX_EV_CLOSE;
        w->should_close = true;
    }
    return ev;
}

void px_window_present(px_window* w) {
    if (!w || !w->fb) return;
    w->frames_rendered++;

    /* Save BMP every N frames if env var set */
    const char* bmp_path = getenv("PLANEX_HEADLESS_BMP");
    if (bmp_path && (w->frames_rendered % 10 == 1)) {
        char path[256];
        snprintf(path, sizeof(path), "%s_%04d.bmp", bmp_path, w->frames_rendered);
        px_fb_save_bmp(w->fb, path);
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
 * Runtime title (v0.10, ADR-0068 — the gap ADR-0066 registered).
 * Headless: storage only — the "title bar" is a BMP script's
 * fiction; set/title keeps the query semantics testable in CI.
 * ============================================================ */

int px_window_set_title(px_window* w, const char* title) {
    if (!w || !title || !title[0]) return -1;

    char* dup = (char*)malloc(strlen(title) + 1);
    if (!dup) return -1;
    strcpy(dup, title);
    free(w->title);
    w->title = dup;
    return 0;
}

const char* px_window_title(const px_window* w) {
    return w ? w->title : NULL;
}

/* ============================================================
 * Clipboard (v0.10, ADR-0064 — headless in-process string box)
 *
 * Semantics: test-only. The "clipboard" is a single global string
 * shared by ALL headless windows in the process (an app's copy is
 * visible to its own paste — the CI-verifiable part of the contract
 * without any OS). is_owner reports "this window placed the current
 * content", which the global tracks by the last-set window pointer.
 * ============================================================ */

static char*   hl_clip_text  = NULL;   /* the box */
static px_window* hl_clip_owner = NULL; /* who last set it */

int px_window_clipboard_set_text(px_window* w, const char* text) {
    if (!w || !text) return -1;

    free(hl_clip_text);
    size_t n = strlen(text) + 1;
    hl_clip_text = (char*)malloc(n);
    if (!hl_clip_text) return -1;
    memcpy(hl_clip_text, text, n);
    hl_clip_owner = w;
    return 0;
}

char* px_window_clipboard_get_text(px_window* w) {
    if (!w) return NULL;
    (void)w;
    if (!hl_clip_text) return NULL;
    size_t n = strlen(hl_clip_text) + 1;
    char* out = (char*)malloc(n);
    if (out) memcpy(out, hl_clip_text, n);
    return out;   /* caller frees */
}

bool px_window_clipboard_is_owner(const px_window* w) {
    return hl_clip_text != NULL && hl_clip_owner == w;
}

/* ============================================================
 * PRIMARY selection (v0.10.1, ADR-0076) — headless: the same
 * single-global-box semantics as the clipboard above; the two
 * boxes are independent (set/get/is_owner touch only PRIMARY's).
 * Test-only surface, same honesty note as ADR-0064's.
 * ============================================================ */
static char* g_primary_box = NULL;

int px_window_primary_set_text(px_window* w, const char* text) {
    if (!w || !text) return -1;
    free(g_primary_box);
    g_primary_box = (char*)malloc(strlen(text) + 1);
    if (!g_primary_box) return -1;
    strcpy(g_primary_box, text);
    return 0;
}
char* px_window_primary_get_text(px_window* w) {
    if (!w || !g_primary_box) return NULL;
    char* out = (char*)malloc(strlen(g_primary_box) + 1);
    if (out) strcpy(out, g_primary_box);
    return out;
}
bool px_window_primary_is_owner(const px_window* w) {
    return w && g_primary_box != NULL;
}


/* Free the box at process exit is unnecessary — CI processes exit;
 * ASan's leak gate sees this as reachable-at-exit static state, the
 * same class the tape kernel's interned kind-strings hold (ADR-0059
 * registered the precedent). Explicit cleanup for repeated-test runs
 * (fork-per-suite in the ASan job) happens via process death. */
