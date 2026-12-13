/*
 * window.h — Window backend abstraction for Planex Stage 7
 *
 * Goal: separate "where pixels go" from "what pixels to draw".
 * The same Relation + Estimate + Closure + px_fb pipeline works
 * on X11, Win32, Cocoa, headless, etc.
 *
 * Design: px_window is a backend-specific wrapper around px_fb.
 * It exposes:
 *   - show()          create native window
 *   - poll_event()    non-blocking event poll (mouse/keyboard/close)
 *   - present()       copy fb pixels to window
 *   - close()         destroy window
 *
 * Stage 7: backends selected at compile time via PLANEX_BACKEND_* macro
 *   - X11 (default on Linux/BSD)
 *   - WIN32 (default on Windows; uses GDI for now, Direct2D later)
 *   - COCOA (default on macOS; uses Core Graphics + NSWindow)
 *   - HEADLESS (always available; just BMP output, no real window)
 *
 * If no backend macro is set, Makefile auto-detects by platform.
 */
#ifndef PLANEX_WINDOW_H
#define PLANEX_WINDOW_H

/* Forward declare px_fb to avoid circular include (planex.h includes
 * both fb.h and window.h). */
typedef struct px_fb px_fb;
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================
 * Window
 * ============================================================ */

typedef struct px_window px_window;

/* Event types returned by px_window_poll_event() */
typedef enum {
    PX_EV_NONE = 0,
    PX_EV_MOUSE_MOVE,
    PX_EV_MOUSE_DOWN,
    PX_EV_MOUSE_UP,
    PX_EV_KEY_DOWN,
    PX_EV_KEY_UP,
    PX_EV_CLOSE,
    PX_EV_IME_COMPOSE,   /* IME preedit intermediate text (Stage 9) */
    PX_EV_IME_COMMIT,   /* IME final committed text (Stage 9) */
    PX_EV_WHEEL,        /* Scroll wheel / trackpad scroll (v0.6) */
    PX_EV_TOUCH_BEGIN,  /* Finger down (v0.10, ADR-0069) */
    PX_EV_TOUCH_MOVE,   /* Finger move while down */
    PX_EV_TOUCH_END,    /* Finger up (or cancelled) */
} px_event_kind;

typedef struct {
    px_event_kind kind;
    int           x;        /* mouse x for mouse events */
    int           y;        /* mouse y for mouse events */
    int           button;   /* 1=left, 2=middle, 3=right for mouse */
    int           key;      /* X11 keycode for key events */
    char          key_char; /* ASCII char if printable, else 0 */

    /* v0.8: modifier-key bitmask for key events (PX_MOD_*).
     * Backends that do not report modifiers leave it 0 — the
     * unmodified semantics. */
    int           modifiers;

    /* v0.6: wheel delta in ticks, used when kind == PX_EV_WHEEL.
     * Positive = scroll down/away from user; negative = up/toward.
     * x/y carry the cursor position at scroll time. */
    int           wheel_dy;

    /* v0.10 (ADR-0069): the touch finger's identity — the X11 XInput2
     * touch ID (or the headless script's finger number), stable from
     * BEGIN through END of one finger contact. 0 is never a valid id
     * (both sources count from 1). Used when kind is PX_EV_TOUCH_*.
     * x/y carry the finger position in window coordinates. */
    int           touch_id;

    /* IME composition (Stage 9) — used when kind == PX_EV_IME_COMMIT
     * or PX_EV_IME_COMPOSE. UTF-8 encoded, may be multibyte. */
    char          ime_text[64];  /* null-terminated UTF-8 */

    /* v0.10.1 (ADR-0081): the preedit's caret, in BYTE OFFSET into
     * ime_text, when kind == PX_EV_IME_COMPOSE. The IME reports it
     * mid-composition (win32: GCS_CURSORPOS in characters, converted
     * to the byte offset here). Backends without a caret report -1 —
     * the renderer falls back to the line end (the documented degrade).
     * An offset past the text's end clamps to strlen (the boundary
     * rule). Valid ONLY for a shaped-grapheme boundary per ADR-0079's
     * list where that list exists; the renderer snaps it. */
    int           ime_caret;
} px_event;

/* v0.8: modifier flags for px_event.modifiers. A backend that
 * cannot report a modifier simply never sets its bit. */
#define PX_MOD_SHIFT 0x1
#define PX_MOD_CTRL  0x2
#define PX_MOD_ALT   0x4

/* v0.9 (ADR-0034): framework named keys — the arrow quartet, the
 * keyboard channel's adjustment keys. Delivered via px_event.key by
 * every backend (X11 arrow keysyms, Win32 VK_* quartet, Cocoa
 * move*: selectors, headless 'a'/'A' script entries); key_char
 * stays 0 — arrows are not printable. The constants sit above every
 * backend's keycode range (X11: 8-255; Win32 VK: 0-0xFF; Cocoa: the
 * mapped selectors), so a raw keycode can never alias a named key.
 * Only the adjustment quartet is named; the full key-table design
 * (shortcuts, app-declared bindings — non-spatial routing keys) is
 * the declared L16 residual, not a framework surface. */
#define PX_KEY_UP    0x1001
#define PX_KEY_DOWN  0x1002
#define PX_KEY_LEFT  0x1003
#define PX_KEY_RIGHT 0x1004

/* New event kinds for IME (Stage 9) */
/* PX_EV_IME_COMPOSE:  IME is composing (intermediate state, preedit text)
 * PX_EV_IME_COMMIT:   IME committed final text (user pressed space/enter) */

/* Create a window with given dimensions and title.
 * Backend is selected at compile time (X11 in Stage 2). */
px_window* px_window_new(int width, int height, const char* title);
void       px_window_free(px_window* w);

/* Change the window title at runtime (v0.10, ADR-0068 — the pre-
 * existing runtime-title gap ADR-0066 registered, now closed).
 * UTF-8, NUL-terminated, applied immediately. A NULL or empty title
 * is an error (-1): every platform requires SOME title. X11 updates
 * BOTH cards the ADR-0066 discipline set (legacy WM_NAME via
 * XStoreName AND _NET_WM_NAME UTF-8 — non-EWMH and EWMH window
 * managers stay in agreement); Win32 SetWindowTextW; Cocoa
 * [NSWindow setTitle:]; headless stores the string for query.
 * Returns 0 on success, -1 on failure (bad window / bad title /
 * platform refusal). Callable before show(); applies on the
 * platform's own schedule. */
int        px_window_set_title(px_window* w, const char* title);

/* Read back the current title. Returns an internal pointer owned by
 * the window (valid until the next set_title or free) — NOT a fresh
 * allocation (the read path is zero-copy by design; copy it if you
 * need to keep it). NULL only when w is NULL. The initial value is
 * the title passed to px_window_new ("" when none was given). */
const char* px_window_title(const px_window* w);

/* Get the framebuffer associated with this window.
 * Render closures draw to this fb, then px_window_present() shows it.
 * NOTE: width/height may change at any time (ConfigureNotify), so
 *       always re-read px_fb_width/height in render callbacks. */
px_fb*     px_window_fb(px_window* w);

/* Current window size in logical pixels (CSS-like units).
 * On a 2x HiDPI display, fb physical size = logical * scale. */
int        px_window_width(const px_window* w);
int        px_window_height(const px_window* w);

/* DPI scale factor (Stage 15).
 * 1.0 = standard DPI (96 on Windows, 72 on macOS)
 * 2.0 = Retina / HiDPI
 * 1.5 = 144 DPI Windows display
 * Call this after px_window_show() to get the correct value. */
double     px_window_scale(const px_window* w);

/* Physical (fb) dimensions = logical * scale.
 * fb is always allocated at physical resolution. */
int        px_window_fb_width(const px_window* w);
int        px_window_fb_height(const px_window* w);

/* Set a resize callback. Called when the window is resized by the
 * user or programmatically. The callback receives the new width/height.
 * Inside the callback, px_window_fb(w) already reflects the new size.
 * May be NULL — backend will just resize the fb without notifying. */
typedef void (*px_resize_callback)(px_window* w, int width, int height, void* user);
void       px_window_on_resize(px_window* w, px_resize_callback cb, void* user);

/* Show the window. Returns 0 on success. */
int        px_window_show(px_window* w);

/* Poll for next event (non-blocking). Returns PX_EV_NONE if no event. */
px_event   px_window_poll_event(px_window* w);

/* Copy framebuffer pixels to the window surface. Call after render. */
void       px_window_present(px_window* w);

/* Request close. The window will be destroyed on next free(). */
void       px_window_close(px_window* w);

/* Check if the user requested close (clicked X, alt-f4, etc.). */
bool       px_window_should_close(const px_window* w);

/* ============================================================
 * Backend info
 * ============================================================ */

const char* px_window_backend_name(void);

/* ============================================================
 * Clipboard (v0.10, ADR-0064 — desktop interoperability, audit gap A1)
 *
 * Spec basis (one line each, the normative sources):
 *   - X11:    ICCCM selection protocol (X Consortium Standard, 1988;
 *             PRIMARY vs CLIPBOARD selections, XSetSelectionOwner +
 *             SelectionRequest/SelectionNotify event pair)
 *   - Win32:  WM_CLIPBOARDUPDATE / OpenClipboard-EmptyClipboard-SetClipboardData
 *             with CF_UNICODETEXT (Microsoft Win32 API, winuser.h)
 *   - Cocoa:  NSPasteboard (Apple, AppKit) with
 *             setString:forType: / stringForType:
 *   - headless: in-process string box (test-only semantics, no OS)
 *
 * Ownership model: a copy takes ownership of the platform clipboard
 * immediately; X11 additionally answers SelectionRequest events during
 * px_window_poll_event() — a X11-specific liveness requirement the app
 * pays for while it owns the selection (the ICCCM contract; the moment
 * ownership is lost, PX_EV_NONE is returned — clipboard watching is
 * deliberately NOT in this surface).
 *
 * Text only, UTF-8, no formats/mime negotiation beyond
 * UTF8_STRING/COMPOUND_TEXT (X11) — the audit gap closed is "copy/paste
 * text works at all"; rich formats belong to a later ADR if ever.
 * ============================================================ */

/* Place UTF-8 text on the clipboard. `text` must be NUL-terminated;
 * internally copied, caller keeps ownership of its buffer.
 * Returns 0 on success, -1 on failure (NULL/empty text or platform
 * refusal). On X11 this makes the window the selection owner and
 * poll_event() starts serving requests to any pasting client.
 * An empty string ("") is a legal clear-clipboard request. */
int  px_window_clipboard_set_text(px_window* w, const char* text);

/* Read UTF-8 text from the clipboard. Returns a freshly malloc'd
 * NUL-terminated string (caller frees), or NULL when the clipboard is
 * empty / not text / unreachable. X11: a synchronous convert+fetch via
 * a temporary selection request (the standard ICCCM pattern — the
 * requestor here is the window itself, so no extra helper window is
 * needed). Win32/Cocoa: direct API call. headless: the box's content. */
char* px_window_clipboard_get_text(px_window* w);

/* Query whether this window still owns the clipboard (i.e. the text
 * placed by the last set_text is still the current content on
 * platforms that track ownership; X11 reports SelectionClear-derived
 * ownership, Win32/Cocoa report "last set came from this window"). */
bool px_window_clipboard_is_owner(const px_window* w);

/* ============================================================
 * PRIMARY selection (v0.10.1, ADR-0076) — the successor surface
 * ADR-0064 registered as Known issue #1. CLIPBOARD models explicit
 * copy/paste; PRIMARY models the X11 middle-click convention: the
 * selection IS the last highlighted text, no copy gesture. The two
 * selections are independent: owning/losing one never affects the
 * other's content or ownership.
 *
 * Win32/Cocoa have no PRIMARY concept (the convention is X11-only;
 * middle-click paste there is a WM/desktop feature, not a selection
 * the app can own) — on them the functions degrade honestly:
 * set returns 0 (content stored, is_owner true — the stored string
 * is queryable), get returns the stored string. This mirrors the
 * headless box: the surface's CONTRACT is the string round-trip;
 * platform fidelity is X11's alone, honestly documented.
 * ============================================================ */

/* Place UTF-8 text as the PRIMARY selection (the "highlight" copy).
 * Same ownership/copy semantics as clipboard_set_text. */
/* ============================================================
 * Fullscreen + struts (v0.10.1, ADR-0082) — the two halves ADR-0066
 * registered (fire-and-forget STATE toggles; struts "if a dock
 * example ever needs it" — the dock example ships with this ADR).
 * Fire-and-forget by EWMH contract: the WM MAY refuse; the surface
 * does not listen for confirmation (ADR-0066's rule, inherited).
 * ============================================================ */

/* Toggle fullscreen. Returns 0 if the request was sent (X11: a
 * _NET_WM_STATE client message; win32: borderless + monitor-size
 * SetWindowPos; cocoa: NSWindow toggle; headless: recorded only).
 * The WM MAY refuse (EWMH: fire-and-forget); on error -1. */
int  px_window_set_fullscreen(px_window* w, bool fullscreen);

/* Reserve dock-like edge space (EWMH _NET_WM_STRUT_PARTIAL on X11;
 * left/right/top/bottom in px, -1 edges are not reserved). The WM
 * keeps other windows out of the reserved bands. Returns 0 if the
 * request was sent, -1 on error. Degraded rungs record only (the
 * honest degrade — no WM to talk to). */
int  px_window_set_struts(px_window* w,
                          int left, int right, int top, int bottom);

/* v0.10.1 (ADR-0081): the test-injection entry — one script line
 * parsed into the window's queued slot; px_window_poll_event serves
 * it first. The portable core grammar ('i <text> <caret_chars>' /
 * 'I' / 'q') exists on EVERY backend; headless adds the full channel
 * set ('c'/'k'/'w'/'m'/'B'/'N'/'E'/'a'/'A'...). Returns false for an
 * unrecognized line. A testability primitive, not an app API. */
bool px_test_inject_event(px_window* w, const char* script_line);

int  px_window_primary_set_text(px_window* w, const char* text);

/* Read the PRIMARY selection. Same contract as clipboard_get_text. */
char* px_window_primary_get_text(px_window* w);

/* Does this window still own PRIMARY? Same contract as
 * clipboard_is_owner (X11 SelectionClear-derived; others: the last
 * set came from this window). */
bool px_window_primary_is_owner(const px_window* w);

#ifdef __cplusplus
}
#endif

#endif /* PLANEX_WINDOW_H */
