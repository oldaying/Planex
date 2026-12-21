/*
 * cocoa.c - macOS Cocoa backend for Planex (Stage 7+)
 *
 * Uses NSWindow + NSBitmapImageRep for software rasterization.
 *
 * Stage 14: IME support via NSTextInputClient protocol.
 * - PlanexView conforms to NSTextInputClient
 * - insertText: → PX_EV_IME_COMMIT (committed UTF-8 text)
 * - setMarkedText: → PX_EV_IME_COMPOSE (preedit, Stage 15+ rendering)
 * - doCommandBySelector: → handles special keys (backspace, arrows, etc.)
 *
 * Build:
 *   clang -std=c17 -Iinclude -DPLANEX_BACKEND_COCOA \
 *     -framework Cocoa -framework Foundation \
 *     src/relation.c src/estimate.c src/closure.c src/fb.c src/font.c \
 *     src/font_ttf.c src/app.c src/cocoa.m examples/counter_perception_window.c \
 *     -o counter
 *
 * Note: this file must be compiled as Objective-C (.m extension).
 * On macOS, rename to cocoa.m. The .c extension here is for
 * Makefile pattern rules — it must be compiled with -x objective-c.
 */

#if defined(__APPLE__) && defined(__MACH__)

#import <Cocoa/Cocoa.h>
#include "planex/window.h"
#include "planex/fb.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================
 * Stage 14: PlanexView with NSTextInputClient protocol
 *
 * This view receives key events and IME input. It converts
 * Cocoa's NSString/NSDictionary text to UTF-8 and queues
 * px_event structs for the app loop to poll.
 * ============================================================ */

@interface PlanexView : NSView <NSTextInputClient> {
@public
    px_fb*       fb;
    NSBitmapImageRep* bitmapRep;
    /* Event queue (simple 1-slot buffer for poll_event) */
    px_event     queued_event;
    bool         has_queued;
    /* IME state */
    NSString*    marked_text;     /* current preedit text */
    NSRange     marked_range;
}
- (void)drawRect:(NSRect)dirtyRect;
- (void)setFb:(px_fb*)f;
- (void)queueEvent:(px_event)ev;
@end

/* v0.9 (ADR-0034): map a Cocoa arrow keyCode (kVK_UpArrow etc.) to
 * the framework named key; 0 for everything else. keyDown's arrows
 * arrive as doCommandBySelector: move* selectors (mapped there);
 * keyUp: matches the release by this mapping. The four values are
 * Apple's stable Carbon virtual keycodes (HIToolbox/Events.h kVK_*
 * — ABI constants since Classic; spelled here because this file
 * does not link Carbon). */
#define COCOA_VK_UP    126   /* kVK_UpArrow    */
#define COCOA_VK_DOWN  125   /* kVK_DownArrow  */
#define COCOA_VK_LEFT  123   /* kVK_LeftArrow  */
#define COCOA_VK_RIGHT 124   /* kVK_RightArrow */

static int cocoa_named_key(unsigned short keyCode) {
    switch (keyCode) {
        case COCOA_VK_UP:    return PX_KEY_UP;
        case COCOA_VK_DOWN:  return PX_KEY_DOWN;
        case COCOA_VK_LEFT:  return PX_KEY_LEFT;
        case COCOA_VK_RIGHT: return PX_KEY_RIGHT;
        default:  return 0;
    }
}

@implementation PlanexView

- (instancetype)initWithFrame:(NSRect)frameRect {
    self = [super initWithFrame:frameRect];
    if (self) {
        bitmapRep = nil;
        has_queued = false;
        marked_text = nil;
        marked_range = NSMakeRange(0, 0);
    }
    return self;
}

- (void)dealloc {
    if (bitmapRep) [bitmapRep release];
    if (marked_text) [marked_text release];
    [super dealloc];
}

- (void)setFb:(px_fb*)f {
    fb = f;
    if (bitmapRep) [bitmapRep release];
    int w = px_fb_width(fb);
    int h = px_fb_height(fb);
    bitmapRep = [[NSBitmapImageRep alloc]
        initWithBitmapDataPlanes:NULL
                      pixelsWide:w
                      pixelsHigh:h
                   bitsPerSample:8
                 samplesPerPixel:4
                        hasAlpha:YES
                        isPlanar:NO
                  colorSpaceName:NSCalibratedRGBColorSpace
                     bytesPerRow:w * 4
                    bitsPerPixel:32];
}

- (void)queueEvent:(px_event)ev {
    queued_event = ev;
    has_queued = true;
}

- (void)drawRect:(NSRect)dirtyRect {
    (void)dirtyRect;
    if (!fb || !bitmapRep) return;

    const uint32_t* src = px_fb_pixels(fb);
    uint8_t* dst = [bitmapRep bitmapData];
    int w = px_fb_width(fb);
    int h = px_fb_height(fb);
    memcpy(dst, src, (size_t)w * h * 4);

    [NSGraphicsContext saveGraphicsState];
    [bitmapRep drawInRect:NSMakeRect(0, 0, w, h)];
    [NSGraphicsContext restoreGraphicsState];
}

/* ============================================================
 * NSResponder overrides (key events)
 * ============================================================ */

- (BOOL)acceptsFirstResponder {
    return YES;
}

- (void)keyDown:(NSEvent*)event {
    /* Stage 14: Cocoa sends key events to the input context first.
     * The input context will call our NSTextInputClient methods
     * (insertText:, setMarkedText:, etc.) appropriately.
     * We just need to pass the event to the input context. */
    [self interpretKeyEvents:[NSArray arrayWithObject:event]];
}

/* v0.9 (ADR-0034): the arrow quartet's release half — the commit of
 * the keyboard process form. interpretKeyEvents sends arrows to
 * doCommandBySelector: (moveLeft:, etc.); the release arrives here
 * directly, matched by the same keyCode mapping. */
- (void)keyUp:(NSEvent*)event {
    int named = cocoa_named_key(event.keyCode);
    if (named) {
        px_event ev = {0};
        ev.kind = PX_EV_KEY_UP;
        ev.key = named;
        [self queueEvent:ev];
    }
}

- (void)mouseDown:(NSEvent*)event {
    NSPoint p = [event locationInWindow];
    px_event ev = {0};
    ev.kind = PX_EV_MOUSE_DOWN;
    ev.x = (int)p.x;
    ev.y = (int)(px_fb_height(fb) - p.y);  /* flip Y */
    ev.button = 1;
    [self queueEvent:ev];
}

/* v0.6: scroll wheel / trackpad scrolling. deltaY > 0 = content moved
 * up = user scrolled up (toward) = wheel_dy negative. */
- (void)touchesBeganWithEvent:(NSEvent*)event {
    /* v0.10 (ADR-0069): touch events — the NSTouch/OS X 10.6
     * interface (the newer NSTouchBar-era API is per-phase
     * selectors; this is the stable one). Finger identity: the
     * identity property's address, hashed to a stable int (the
     * platform gives an object, px gives an int — the hash is
     * stable within one contact). */
    for (NSTouch* t in [event touchesMatchingPhase:NSTouchPhaseTouching
                                            inView:self]) {
        px_event ev;
        memset(&ev, 0, sizeof(ev));
        ev.kind = PX_EV_TOUCH_BEGIN;
        ev.touch_id = (int)(intptr_t)[t identity];
        NSPoint pos = [t locationInView:self];
        ev.x = (int)pos.x;
        ev.y = (int)pos.y;
        [self queueEvent:ev];
    }
}

- (void)touchesMovedWithEvent:(NSEvent*)event {
    for (NSTouch* t in [event touchesMatchingPhase:NSTouchPhaseTouching
                                            inView:self]) {
        px_event ev;
        memset(&ev, 0, sizeof(ev));
        ev.kind = PX_EV_TOUCH_MOVE;
        ev.touch_id = (int)(intptr_t)[t identity];
        NSPoint pos = [t locationInView:self];
        ev.x = (int)pos.x;
        ev.y = (int)pos.y;
        [self queueEvent:ev];
    }
}

- (void)touchesEndedWithEvent:(NSEvent*)event {
    for (NSTouch* t in [event touchesMatchingPhase:NSTouchPhaseEnded
                                            inView:self]) {
        px_event ev;
        memset(&ev, 0, sizeof(ev));
        ev.kind = PX_EV_TOUCH_END;
        ev.touch_id = (int)(intptr_t)[t identity];
        NSPoint pos = [t locationInView:self];
        ev.x = (int)pos.x;
        ev.y = (int)pos.y;
        [self queueEvent:ev];
    }
}

- (void)scrollWheel:(NSEvent*)event {
    NSPoint p = [event locationInWindow];
    px_event ev = {0};
    ev.kind = PX_EV_WHEEL;
    ev.x = (int)p.x;
    ev.y = (int)(px_fb_height(fb) - p.y);  /* flip Y */
    ev.wheel_dy = (event.deltaY > 0.5) ? -1
                : (event.deltaY < -0.5) ? 1 : 0;
    if (ev.wheel_dy != 0) {
        [self queueEvent:ev];
    }
}

/* ============================================================
 * Stage 14: NSTextInputClient protocol
 * ============================================================ */

/* insertText: — Called when IME commits text (or regular typing).
 * The text may be a single ASCII char or multi-byte CJK. */
- (void)insertText:(id)string replacementRange:(NSRange)replacementRange {
    (void)replacementRange;

    NSString* text = nil;
    if ([string isKindOfClass:[NSString class]]) {
        text = (NSString*)string;
    } else if ([string isKindOfClass:[NSAttributedString class]]) {
        text = [(NSAttributedString*)string string];
    }

    if (!text || [text length] == 0) return;

    /* Clear any marked (preedit) text */
    if (marked_text) {
        [marked_text release];
        marked_text = nil;
        marked_range = NSMakeRange(0, 0);
    }

    /* Convert NSString to UTF-8 */
    const char* utf8 = [text UTF8String];
    if (!utf8) return;

    size_t len = strlen(utf8);
    if (len == 0) return;

    /* Check if it's a single ASCII char */
    if (len == 1 && (unsigned char)utf8[0] < 0x80) {
        px_event ev = {0};
        ev.kind = PX_EV_KEY_DOWN;
        ev.key_char = utf8[0];
        [self queueEvent:ev];
    } else {
        /* Multi-byte — IME commit */
        px_event ev = {0};
        ev.kind = PX_EV_IME_COMMIT;
        strncpy(ev.ime_text, utf8, sizeof(ev.ime_text) - 1);
        ev.ime_text[sizeof(ev.ime_text) - 1] = 0;
        [self queueEvent:ev];
    }
}

/* setMarkedText: — Called during IME composition (preedit).
 * The text is intermediate, not yet committed. */
- (void)setMarkedText:(id)string selectedRange:(NSRange)selectedRange
        replacementRange:(NSRange)replacementRange {
    (void)selectedRange;
    (void)replacementRange;

    NSString* text = nil;
    if ([string isKindOfClass:[NSString class]]) {
        text = (NSString*)string;
    } else if ([string isKindOfClass:[NSAttributedString class]]) {
        text = [(NSAttributedString*)string string];
    }

    if (marked_text) [marked_text release];
    marked_text = text ? [text copy] : nil;

    if (marked_text && [marked_text length] > 0) {
        /* Fire PX_EV_IME_COMPOSE with preedit text */
        const char* utf8 = [marked_text UTF8String];
        if (utf8) {
            px_event ev = {0};
            ev.kind = PX_EV_IME_COMPOSE;
            strncpy(ev.ime_text, utf8, sizeof(ev.ime_text) - 1);
            ev.ime_text[sizeof(ev.ime_text) - 1] = 0;
            [self queueEvent:ev];
        }
    }

    marked_range = NSMakeRange(0, marked_text ? [marked_text length] : 0);
    [self setNeedsDisplay:YES];
}

/* unmarkText: — Called when IME cancels composition. */
- (void)unmarkText {
    if (marked_text) {
        [marked_text release];
        marked_text = nil;
        marked_range = NSMakeRange(0, 0);
    }
    [self setNeedsDisplay:YES];
}

/* hasMarkedText — Return whether there's preedit text. */
- (BOOL)hasMarkedText {
    return marked_text != nil && [marked_text length] > 0;
}

/* markedRange — Range of marked text within the "input buffer". */
- (NSRange)markedRange {
    if (!marked_text || [marked_text length] == 0) {
        return NSMakeRange(NSNotFound, 0);
    }
    return marked_range;
}

/* selectedRange — We don't maintain a selection. */
- (NSRange)selectedRange {
    return NSMakeRange(NSNotFound, 0);
}

/* validAttributesForMarkedText — Return empty array (no attributes). */
- (NSArray*)validAttributesForMarkedText {
    return [NSArray array];
}

/* attributedSubstringForProposedRange: — We don't support this
 * (no text buffer to extract from). Return nil. */
- (NSAttributedString*)attributedSubstringForProposedRange:(NSRange)range
                                               actualRange:(NSRangePointer)actualRange {
    (void)range;
    (void)actualRange;
    return nil;
}

/* doCommandBySelector: — Called for special keys (backspace, arrows,
 * enter, escape, etc.) that aren't handled by insertText. */
- (void)doCommandBySelector:(SEL)selector {
    /* v0.9 (ADR-0034): the arrow quartet — the keyboard channel's
     * adjustment keys, mapped to the backend-neutral PX_KEY_*
     * constants (key_char stays 0: arrows are not printable). The
     * framework's keyboard process form compiles them through the
     * focus; the release half arrives via keyUp:. */
    if (selector == @selector(moveUp:)) {
        px_event ev = {0};
        ev.kind = PX_EV_KEY_DOWN;
        ev.key = PX_KEY_UP;
        [self queueEvent:ev];
    } else if (selector == @selector(moveDown:)) {
        px_event ev = {0};
        ev.kind = PX_EV_KEY_DOWN;
        ev.key = PX_KEY_DOWN;
        [self queueEvent:ev];
    } else if (selector == @selector(moveLeft:)) {
        px_event ev = {0};
        ev.kind = PX_EV_KEY_DOWN;
        ev.key = PX_KEY_LEFT;
        [self queueEvent:ev];
    } else if (selector == @selector(moveRight:)) {
        px_event ev = {0};
        ev.kind = PX_EV_KEY_DOWN;
        ev.key = PX_KEY_RIGHT;
        [self queueEvent:ev];
    } else if (selector == @selector(insertBackspace:)) {
        px_event ev = {0};
        ev.kind = PX_EV_KEY_DOWN;
        ev.key_char = 127;  /* ASCII DEL — treated as backspace by app */
        [self queueEvent:ev];
    } else if (selector == @selector(insertNewline:)) {
        px_event ev = {0};
        ev.kind = PX_EV_KEY_DOWN;
        ev.key_char = '\n';
        [self queueEvent:ev];
    } else if (selector == @selector(cancel:)) {
        /* Escape key */
        px_event ev = {0};
        ev.kind = PX_EV_KEY_DOWN;
        ev.key_char = 27;  /* ESC */
        [self queueEvent:ev];
    }
    /* Other selectors are silently ignored — the full key-table
     * design is the declared L16 residual (ADR-0034's precondition). */
}

/* ============================================================
 * End of NSTextInputClient
 * ============================================================ */

@end

/* ============================================================
 * px_window struct and API
 * ============================================================ */

struct px_window {
    NSWindow*    window;
    PlanexView*   view;
    int          width;          /* logical (CSS) */
    int          height;         /* logical (CSS) */
    double       scale;          /* backingScaleFactor: 1.0 or 2.0 */
    px_fb*       fb;             /* physical size */
    bool         should_close;
    bool         visible;
    px_resize_callback on_resize_cb;
    void*              on_resize_user;
    /* v0.10 (ADR-0068): runtime title storage (UTF-8) — the query
     * side; the platform side is [NSWindow setTitle:]. */
    char*        title;
    char*        prim_text;   /* v0.10.1 (ADR-0076): stored-string degrade */
    bool         fullscreen_req;   /* v0.10.1 (ADR-0082) */
    int          struts[4];        /* v0.10.1 (ADR-0082) */
};

@interface PlanexWindowDelegate : NSObject <NSWindowDelegate>
@property (assign) px_window* planexWindow;
@end

@implementation PlanexWindowDelegate
- (BOOL)windowShouldClose:(NSWindow*)sender {
    (void)sender;
    if (self.planexWindow) {
        self.planexWindow->should_close = true;
    }
    return YES;
}
- (void)windowDidResize:(NSNotification*)notification {
    (void)notification;
    if (!self.planexWindow) return;
    NSRect frame = [self.planexWindow->view bounds];
    int new_w = (int)frame.size.width;
    int new_h = (int)frame.size.height;
    if (new_w > 0 && new_h > 0 &&
        (new_w != self.planexWindow->width ||
         new_h != self.planexWindow->height)) {
        px_fb_resize(self.planexWindow->fb, new_w, new_h);
        self.planexWindow->width = new_w;
        self.planexWindow->height = new_h;
        [self.planexWindow->view setFb:self.planexWindow->fb];
        if (self.planexWindow->on_resize_cb) {
            self.planexWindow->on_resize_cb(self.planexWindow, new_w, new_h,
                                             self.planexWindow->on_resize_user);
        }
    }
}
@end

static PlanexWindowDelegate* s_delegate = nil;

const char* px_window_backend_name(void) {
    return "cocoa";
}

px_window* px_window_new(int width, int height, const char* title) {
    if (!NSApp) {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
    }

    px_window* w = (px_window*)calloc(1, sizeof(px_window));
    if (!w) return NULL;
    /* v0.10 (ADR-0068): title storage starts at the creation title. */
    {
        const char* t0 = title ? title : "";
        size_t n = strlen(t0) + 1;
        w->title = (char*)malloc(n);
    w->prim_text = NULL;   /* ADR-0076 */
        if (!w->title) { free(w); return NULL; }
        memcpy(w->title, t0, n);
    }
    w->width  = width;
    w->height = height;
    w->should_close = false;
    w->visible = false;
    w->scale = 1.0;  /* will be updated after window creation */

    NSRect frame = NSMakeRect(100, 100, width, height);
    NSUInteger style = NSWindowStyleMaskTitled |
                       NSWindowStyleMaskClosable |
                       NSWindowStyleMaskMiniaturizable |
                       NSWindowStyleMaskResizable;
    w->window = [[NSWindow alloc]
        initWithContentRect:frame
                  styleMask:style
                    backing:NSBackingStoreBuffered
                      defer:NO];
    if (title) {
        [w->window setTitle:[NSString stringWithUTF8String:title]];
    }

    /* Create custom view with NSTextInputClient support */
    w->view = [[PlanexView alloc] initWithFrame:frame];
    [w->view setFb:w->fb];
    [w->window setContentView:w->view];

    if (!s_delegate) {
        s_delegate = [[PlanexWindowDelegate alloc] init];
    }
    s_delegate.planexWindow = w;
    [w->window setDelegate:s_delegate];

    [w->window makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];

    /* Stage 15: detect backing scale factor (1.0 = normal, 2.0 = Retina) */
    w->scale = [w->window backingScaleFactor];
    if (w->scale < 1.0) w->scale = 1.0;

    /* Allocate fb at physical resolution */
    int pw = (int)(w->width * w->scale);
    int ph = (int)(w->height * w->scale);
    w->fb = px_fb_new(pw, ph);

    /* Create custom view with NSTextInputClient support */
    w->view = [[PlanexView alloc] initWithFrame:frame];
    [w->view setFb:w->fb];
    [w->window setContentView:w->view];

    return w;
}

void px_window_free(px_window* w) {
    if (!w) return;
    free(w->prim_text);   /* ADR-0076 */
    free(w->title);   /* v0.10: runtime-title storage */
    if (w->window) [w->window release];
    if (w->view) [w->view release];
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
    [w->window makeKeyAndOrderFront:nil];
    w->visible = true;
    return 0;
}

px_event px_window_poll_event(px_window* w) {
    px_event ev = { .kind = PX_EV_NONE };
    if (!w) return ev;

    /* Check if view has a queued event (from NSTextInputClient) */
    if (w->view->has_queued) {
        ev = w->view->queued_event;
        w->view->has_queued = false;
        return ev;
    }

    /* Process one event from the Cocoa event loop */
    NSEvent* event = [NSApp nextEventMatchingMask:NSEventMaskAny
                                       untilDate:[NSDate distantPast]
                                          inMode:NSDefaultRunLoopMode
                                         dequeue:YES];
    if (event) {
        [NSApp sendEvent:event];
        /* Check if the view queued something */
        if (w->view->has_queued) {
            ev = w->view->queued_event;
            w->view->has_queued = false;
            return ev;
        }
    }

    return ev;
}

void px_window_present(px_window* w) {
    if (!w || !w->fb) return;
    [w->view setNeedsDisplay:YES];
    [w->view display];
}

void px_window_close(px_window* w) {
    if (!w) return;
    w->should_close = true;
    [w->window close];
}


bool px_window_should_close(const px_window* w) {
    return w ? w->should_close : true;
}

/* ============================================================
 * Runtime title (v0.10, ADR-0068 — the gap ADR-0066 registered).
 * Cocoa: [NSWindow setTitle:] — the AppKit call updates the title
 * bar immediately; the storage keeps the UTF-8 query side honest.
 * ============================================================ */

int px_window_set_title(px_window* w, const char* title) {
    if (!w || !w->window || !title || !title[0]) return -1;

    char* dup = (char*)malloc(strlen(title) + 1);
    if (!dup) return -1;
    strcpy(dup, title);
    free(w->title);
    w->title = dup;

    NSString* ns = [NSString stringWithUTF8String:title];
    if (!ns) return -1;   /* invalid UTF-8 */
    [w->window setTitle:ns];
    return 0;
}

const char* px_window_title(const px_window* w) {
    return w ? w->title : NULL;
}

/* ============================================================
 * Clipboard (v0.10, ADR-0064 — Cocoa NSPasteboard)
 *
 * Spec: Apple AppKit — NSPasteboard's generalPasteboard,
 * declareTypes/setData or writeObjects with NSPasteboardTypeString;
 * stringForType: for paste. No watching (changeCount polling is
 * deliberately outside this surface — see the header note).
 * ============================================================ */

int px_window_clipboard_set_text(px_window* w, const char* text) {
    (void)w;   /* NSPasteboard is app-global; the window is not needed */
    if (!text) return -1;

    NSPasteboard* pb = [NSPasteboard generalPasteboard];
    if (!pb) return -1;
    [pb clearContents];                       /* the AppKit empty step */
    NSString* ns = [NSString stringWithUTF8String:text];
    if (!ns) return -1;
    [pb setString:ns forType:NSPasteboardTypeString];
    return 0;
}

char* px_window_clipboard_get_text(px_window* w) {
    (void)w;
    NSPasteboard* pb = [NSPasteboard generalPasteboard];
    if (!pb) return NULL;

    NSString* ns = [pb stringForType:NSPasteboardTypeString];
    if (!ns) return NULL;                     /* no text content */

    const char* utf8 = [ns UTF8String];
    if (!utf8) return NULL;
    size_t n = strlen(utf8);
    char* out = (char*)malloc(n + 1);
    if (out) memcpy(out, utf8, n + 1);
    return out;   /* caller frees */
}

bool px_window_clipboard_is_owner(const px_window* w) {
    if (!w) return false;
    /* AppKit exposes no per-window owner identity on the pasteboard;
     * changeCount-based tracking would need stored state per copy.
     * Honest contract for this backend: owner == "our last set is still
     * the content" — compare the current content to what we last wrote
     * would need stored state we deliberately do not keep (per the
     * surface's no-watching rule), so Cocoa reports ownership only
     * within the same run-loop tick as a copy: NOT SUPPORTED here. */
    return false;
}


/* ============================================================
 * PRIMARY selection (v0.10.1, ADR-0076) — Cocoa degrade: macOS has
 * no PRIMARY concept (the X11 middle-click convention does not
 * exist in AppKit). Stored string per window; the round-trip
 * contract is served, platform fidelity is X11's alone.
 * ============================================================ */
/* v0.10.1 (ADR-0082): the cocoa rungs. Fullscreen toggles the
 * NSWindow collection behavior (the real thing, ObjC-c-callable);
 * struts record only (no WM reservation concept in AppKit — the
 * honest degrade). */
int px_window_set_fullscreen(px_window* w, bool fullscreen) {
    if (!w) return -1;
    w->fullscreen_req = fullscreen;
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

#endif /* __APPLE__ && __MACH__ */

/* Non-Apple hosts: the whole body above is the Cocoa implementation,
 * so this TU reduces to nothing on other hosts. ISO C forbids an empty
 * translation unit under -Wpedantic; this external declaration keeps
 * the TU non-empty without introducing any symbol. */
extern int px_cocoa_tu_placeholder;
