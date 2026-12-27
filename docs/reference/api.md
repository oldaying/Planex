# API Reference

> Every public function: parameters, return values, usage.

---

## Table of Contents

1. [Basic Types](#basic-types)
2. [Estimate](#estimate)
3. [Derived Estimate](#derived-estimate)
4. [Closure](#closure)
5. [Undo / Redo](#undo--redo)
6. [Relation](#relation)
7. [Layout](#layout)
8. [Framebuffer](#framebuffer)
9. [Font](#font)
10. [Window](#window)
11. [App Loop](#app-loop)
12. [Accessibility](#accessibility)
13. [Band Kernel (px_tape_ tape face)](#band-kernel-px_tape_-tape-face)

---

## Basic Types

### px_rect

```c
typedef struct { float x, y, w, h; } px_rect;
```

A 2D rectangle. `(x, y)` is the top-left corner. `w` and `h` are width and height.

```c
px_rect r = { 10, 20, 100, 50 };  // x=10, y=20, w=100, h=50
```

### px_rect_make

```c
static inline px_rect px_rect_make(float x, float y, float w, float h);
```

Create a rect. Convenience constructor.

### px_color

```c
typedef struct { float r, g, b, a; } px_color;
```

sRGB color, each channel 0..1.

### Built-in colors

```c
PX_BG          // #0c0d12 — dark background
PX_SURFACE     // #1f2029 — surface
PX_TEXT        // #ebebf0 — primary text
PX_TEXT_DIM    // #8c9099 — dim text
PX_BORDER      // #333642 — border
PX_ACCENT      // #6690f0 — blue accent
PX_SUCCESS     // #4ec9b0 — green
PX_WARNING     // #d19a66 — orange
PX_DANGER      // #f48787 — red
```

---

## Estimate

### px_estimate_new

```c
px_estimate* px_estimate_new(double value, double confidence);
```

Create a new estimate with an initial value and confidence (0..1).

**Parameters:**
- `value` — initial value
- `confidence` — 0.0 = no confidence, 1.0 = fully confident

**Returns:** pointer to the new estimate, or NULL on failure.

```c
px_estimate* count = px_estimate_new(0, 1.0);
```

### px_estimate_free

```c
void px_estimate_free(px_estimate* e);
```

Free an estimate and all its observers.

### px_estimate_value

```c
double px_estimate_value(px_estimate* e);
```

Get the current value. **Auto-samples animation** — if the estimate is animating, returns the interpolated value at the current time. If the animation finished, finalizes it (sets value = target, fires observers).

```c
double v = px_estimate_value(count);  // always current
```

### px_estimate_set

```c
void px_estimate_set(px_estimate* e, double value, double confidence);
```

Set the value. Cancels any ongoing animation. Notifies all observers.

### px_estimate_animate

```c
void px_estimate_animate(px_estimate* e, double target, double duration_ms);
```

Begin animating from the current value to `target` over `duration_ms` milliseconds. Uses ease-out curve. The value is auto-sampled by `px_estimate_value()` each time it's called.

```c
px_estimate_animate(count, 100, 1000);  // animate to 100 over 1 second
```

### px_estimate_now

```c
double px_estimate_now(px_estimate* e);
```

Explicitly sample the animated value. Usually unnecessary — `px_estimate_value()` does this automatically.

### px_estimate_is_animating

```c
bool px_estimate_is_animating(px_estimate* e);
```

Returns true if the estimate is currently animating. Also finalizes the animation if it has completed.

### px_estimate_observe

```c
void px_estimate_observe(px_estimate* e, px_estimate_observer fn, void* user);
```

Subscribe to value changes. `fn` is called every time `px_estimate_set()` is called (or animation finalizes).

```c
void on_count_changed(px_estimate* e, void* user) {
    printf("count = %.0f\n", px_estimate_value(e));
}
px_estimate_observe(count, on_count_changed, NULL);
```

### px_estimate_unobserve

```c
bool px_estimate_unobserve(px_estimate* e, px_estimate_observer fn, void* user);
```

Unsubscribe a `(fn, user)` pair previously registered with `px_estimate_observe` — removes and frees the first matching observer node, the exact inverse of one observe call. **Returns:** true if a node was removed, false when the pair is not registered.

This is the observer-lifecycle primitive the derived machinery relies on: `px_derived_remove_source` unsubscribes when a source leaves a derived, and `px_estimate_free` unsubscribes a dying derived from its still-live sources.

```c
px_estimate_observe(count, on_count_changed, &app);
/* ... later, on teardown: */
px_estimate_unobserve(count, on_count_changed, &app);
```

### px_now_ms

```c
double px_now_ms(void);
```

Get current monotonic time in milliseconds. Used as the time source for animations.

---

## Derived Estimate

### px_derived_new

```c
px_estimate* px_derived_new(px_derive_fn fn, void* user,
                             px_estimate** sources, int n_sources);
```

Create a derived estimate from a fixed set of sources. When any source changes, the derived value auto-recomputes.

**Parameters:**
- `fn` — the derivation function: `double fn(px_estimate* const* sources, int n, void* user)`
- `user` — user data passed to fn
- `sources` — array of source estimates
- `n_sources` — number of sources

```c
double sum_fn(px_estimate* const* srcs, int n, void* user) {
    double s = 0;
    for (int i = 0; i < n; i++) s += px_estimate_value(srcs[i]);
    return s;
}

px_estimate* srcs[] = { a, b, c };
px_estimate* total = px_derived_new(sum_fn, NULL, srcs, 3);
```

### px_derived_new_dynamic

```c
px_estimate* px_derived_new_dynamic(px_derive_fn fn, void* user);
```

Create a derived estimate with no sources initially. Add/remove sources at runtime via `px_derived_add_source` / `px_derived_remove_source`. Ideal for dynamic lists (e.g., todo items).

```c
px_estimate* remaining = px_derived_new_dynamic(count_remaining, NULL);
```

### px_derived_add_source

```c
int px_derived_add_source(px_estimate* derived, px_estimate* source);
```

Add a source to a dynamic derived estimate. Automatically subscribes to the source and recomputes.

**Returns:** 0 on success, -1 on failure.

```c
// Adding a new todo
px_derived_add_source(remaining, todo->done);
// remaining auto-updates — no manual recompute
```

### px_derived_remove_source

```c
int px_derived_remove_source(px_estimate* derived, px_estimate* source);
```

Remove a source from a dynamic derived estimate. Unsubscribes the derived from the source, then recomputes.

**Note:** The subscription is reversed on removal — the source stops notifying the derived immediately. Freeing a retired source after removal remains the documented ordering (a derived's source array must not outlive its sources), but the observer list holds no dangling node in either order.

**Returns:** 0 on success, -1 if source not found.

### px_derived_recompute

```c
void px_derived_recompute(px_estimate* derived);
```

Manually trigger a recompute. Usually unnecessary — derived values auto-update when sources change.

---

## Closure

### px_closure_new

```c
px_closure* px_closure_new(
    const char*      goal,
    px_intent_kind   intent_kind,
    px_action_fn     action,
    px_eval_fn       evaluation,
    void*            user);
```

Create a closure representing a 7-stage interaction.

**Parameters:**
- `goal` — human-readable description ("increment counter")
- `intent_kind` — one of `PX_INTENT_ASSERT`, `PX_INTENT_REQUEST`, `PX_INTENT_PROMISE`, `PX_INTENT_DECLARE`, `PX_INTENT_EXPRESS`
- `action` — function called on trigger: `void fn(px_intent intent, void* user)`
- `perception` — function returning visible state: `void* fn(void* user)` (may be NULL)
- `evaluation` — function checking goal achievement: `bool fn(void* user)` (may be NULL)
- `user` — user data passed to all callbacks

```c
px_closure* inc = px_closure_new(
    "increment counter", PX_INTENT_REQUEST,
    on_inc, eval_nonneg, &app);
```

### px_closure_trigger

```c
void px_closure_trigger(px_closure* c, void* payload, size_t size);
```

Trigger the closure. Copies `payload` (if any), calls action, perception, and evaluation. If evaluation returns false, auto-sets status to `PX_CLOSURE_FAILED` with feedback text.

```c
px_closure_trigger(inc, NULL, 0);

int idx = 2;
px_closure_trigger(toggle, &idx, sizeof(idx));
```

### px_closure_last_intent

```c
px_intent px_closure_last_intent(px_closure* c);
```

Get the last triggered intent (for replay, logging, undo/redo).

### px_closure_feedback

```c
const char* px_closure_feedback(px_closure* c);
```

Get the current feedback text — what the machine tells the user.

### px_closure_get_status

```c
px_closure_status px_closure_get_status(px_closure* c);
```

Get current status: `PX_CLOSURE_IDLE`, `PX_CLOSURE_RUNNING`, `PX_CLOSURE_DONE`, `PX_CLOSURE_FAILED`.

### px_closure_promise / declare / fail

```c
void px_closure_promise(px_closure* c, const char* message);
void px_closure_declare(px_closure* c, const char* message);
void px_closure_fail(px_closure* c, const char* message);
```

Machine-initiated status changes:
- `promise` — "I will do X" (status = RUNNING)
- `declare` — "X is done" (status = DONE)
- `fail` — "X failed" (status = FAILED)

---

## Undo / Redo

Graph-derived snapshots (ADR-0002, extended by ADR-0029): only the Estimates reachable from a Closure via `PX_REL_TRIGGERS` edges are snapshotted — scoped, minimal, and queryable because Relation is a graph, not a per-effect dependency list.

### Undo API

```c
int  px_undo_record(px_graph* g, px_closure* c);   /* auto-called by trigger when enabled */
int  px_undo(void);                               /* restore the last snapshot */
int  px_undo_count(void);
void px_undo_clear(void);                          /* clears undo AND redo stacks */
void px_undo_set_enabled(bool enabled);            /* default: disabled */
bool px_undo_is_enabled(void);
```

### Redo API (v0.9, ADR-0029)

```c
int  px_redo(void);          /* re-restore the last undone step (state restoration, never re-execution) */
int  px_redo_count(void);
void px_redo_clear(void);    /* clears the redo half only */
```

Undo/redo is a toggle: `px_undo()` captures the post-state of the entries it restores onto the redo stack before restoring; `px_redo()` mirrors it back. History is linear — a new action invalidates the redo branch. Both restore paths are live-filtered: an Estimate freed mid-history drops out instead of being restored through.

```c
px_undo_set_enabled(true);
px_closure_trigger(inc, NULL, 0);   /* snapshot recorded automatically */
px_undo();                          /* revert */
px_redo();                          /* re-apply — same values, no re-execution */
```

---

## Relation

### px_graph_new / px_graph_free

```c
px_graph* px_graph_new(void);
void     px_graph_free(px_graph* g);
```

Create/free a relation graph.

### px_declare

```c
px_relation* px_declare(px_graph* g, void* a, px_rel_kind kind, void* b);
```

Declare a relation between two nodes (opaque pointers).

```c
px_declare(graph, button, PX_REL_TRIGGERS, counter);
px_declare(graph, &app, PX_REL_CONTAINS, counter);
```

### px_has_relation

```c
bool px_has_relation(px_graph* g, void* a, px_rel_kind kind, void* b);
```

Check if a specific relation exists.

### px_query

```c
px_node_list px_query(px_graph* g, void* node, px_rel_kind kind);
void         px_node_list_free(px_node_list* list);
```

Find all nodes related to `node` via `kind`.

---

## Layout

### px_layout_beside

```c
px_rect px_layout_beside(px_rect prev, int width, int gap);
```

Place a rect to the right of `prev` with `gap` pixels between them.

### px_layout_below

```c
px_rect px_layout_below(px_rect prev, int height, int gap);
```

Place a rect below `prev` with `gap` pixels between them.

### px_layout_center

```c
px_rect px_layout_center(px_rect container, int w, int h);
```

Center a rect of size `w × h` inside `container`.

### px_layout_solve (v0.10, ADR-0067)

```c
typedef struct {
    px_rect box;    /* IN: initial geometry; OUT: solved */
    int     parent; /* index of parent box, -1 = none */
} px_layout_box;

int px_layout_solve(px_layout_box* boxes, int n, int budget_steps);
```

Budgeted relaxation solver — the C6 battery leg promoted to the public
surface (audit gap B4: the solver and the layout semantics finally
meet on the public API). Two-tier model, the Cassowary-shaped hard/soft
discipline (Badros/Borning/Stuckey, TOCHI 2001) in the repo's budget
idiom — not a simplex port:

- **HARD tier (checked, never relaxed)**: non-adjacent boxes must not
  overlap (1px separation); children stay inside parents. Violations
  after solve → return 0.
- **SOFT tier (relaxed under budget)**: overlap resolution moves the
  left box of each overlapping pair one separation step per pass;
  `budget_steps` is the fidelity dial — a 1-step budget honestly
  returns 0 with the best-so-far arrangement (degrade-don't-delay,
  never deferred).

Deterministic fold: same input + same budget = same output. Guards:
NULL/`n<=0` → 0; `budget_steps < 1` clamps to 1. `make
test_layout_solver` runs the 13-check suite (S1-S5 contract on the
public surface).

---

## Framebuffer

### px_fb_new / px_fb_free

```c
px_fb* px_fb_new(int width, int height);
void   px_fb_free(px_fb* fb);
```

### px_fb_width / px_fb_height

```c
int px_fb_width(px_fb* fb);
int px_fb_height(px_fb* fb);
```

### Drawing primitives

```c
void px_fb_clear(px_fb* fb, uint32_t rgba);
void px_fb_fill_rect(px_fb* fb, int x, int y, int w, int h, uint32_t rgba);
void px_fb_draw_rect(px_fb* fb, int x, int y, int w, int h, uint32_t rgba);
void px_fb_draw_hline(px_fb* fb, int x, int y, int len, uint32_t rgba);
void px_fb_draw_vline(px_fb* fb, int x, int y, int len, uint32_t rgba);
void px_fb_set_pixel(px_fb* fb, int x, int y, uint32_t rgba);
```

### Text rendering (8x16 bitmap font, ASCII only)

```c
int px_fb_draw_char(px_fb* fb, int x, int y, char c, uint32_t fg_rgba);
int px_fb_draw_text(px_fb* fb, int x, int y, const char* s, uint32_t fg_rgba);
int px_fb_draw_text_bg(px_fb* fb, int x, int y, const char* s,
                        uint32_t fg_rgba, uint32_t bg_rgba);
```

### Text rendering (TTF, requires FreeType)

```c
px_font* px_font_load(const char* ttf_path, int pixel_size);
px_font* px_font_find(const char* family_name, int pixel_size);
px_font* px_font_default(void);
void     px_font_free(px_font* font);
int      px_font_add_fallback(px_font* font, const char* ttf_path);
int      px_font_add_fallback_named(px_font* font, const char* family_name);
int      px_fb_draw_text_utf8(px_fb* fb, int x, int y, const char* utf8_str,
                               px_font* font, uint32_t fg_rgba);
```

### BMP output

```c
int  px_fb_save_bmp(px_fb* fb, const char* path);
void px_fb_dump_ascii(px_fb* fb);
```

### Affordance visual hints (v0.9, ADR-0030; third color + batch walk, ADR-0031/0032)

```c
typedef struct {
    uint32_t closure_hint; /* outline color: regions affording closures  */
    uint32_t process_hint; /* outline color: regions affording a process */
    uint32_t wheel_hint;   /* outline color: regions affording wheel adj. */
} px_afford_hint_style;

int px_afford_draw_hints(px_graph* g, px_fb* fb, const px_afford_hint_style* style);
```

Outlines every region that affords something — DERIVED from the same `AFFORDS` edges the compile steps read (the app declares nothing extra). Precedence: process > closure > wheel (a press owns the outline; the wheel color shows only on regions no press form serves). `style == NULL` selects `PX_ACCENT` / `PX_SUCCESS` / `PX_WARNING`. Returns the number of hinted regions. Pure function of (registry, graph, fb) — deterministic, window-free. Since ADR-0032 the classification is a single edge pass (`px_afford_forms_scan`), not a per-region query loop — byte-identical output, one order of magnitude fewer edge visits at registry scale.

The wheel form (v0.9, ADR-0031) — the third compile form; an AFFORDS edge to a live `px_estimate` means "this region affords wheel adjustment of this estimate":

```c
typedef struct {
    char region[PX_REGION_LABEL_MAX]; /* receiving region's label, embedded */
    int  delta;     /* signed ticks: + = down/away, - = up/toward — context */
    int  modifiers; /* PX_MOD_* bitmask — the app reads (Ctrl = zoom)       */
} px_wheel_intent;

px_estimate* px_afford_compile_wheel(px_graph* g, double x, double y,
                                     int wheel_dy, int modifiers,
                                     px_wheel_intent* out);
bool px_region_affords_estimate(px_graph* g, const px_region* r);
```

A wheel SCANS DOWN the z-order: a press belongs to the topmost object (you press the item you see), a wheel adjustment belongs to the scrollable CONTAINER — bubbling as one registry pass. The unit conversion (ticks to pixels/items/zoom) is the app's semantics; the compile translates WHERE, the `on_wheel_intent` hook decides WHAT. Miss → NULL with `*out` zeroed → the raw `on_wheel` fallback.

The label defense (v0.9, ADR-0033) — the setup-time half:

```c
px_region* px_region_find_by_label(const char* label);
```

Resolve labels ONCE at startup (newest-wins on duplicates); a NULL at init names the typo'd label — a visible failure, not a click-time silence. Pair with the compile-time half (an `APP_L_*` constant table shared by declaration and comparison — see `examples/scroll_list.c`, the reference form; every label-comparing example follows it: `palette_afford.c`, `designer_tools.c`, `a11y_orca_demo.c`, `afford_hints_demo.c`). A closed label FAMILY (e.g. `swatch-red`/`swatch-green`/`swatch-blue`) holds its members as macros in a const array — a loop still serves the family while the family stays a table.

Supporting queries (see also [Intent compilation](#app-loop) notes in planex.h):

```c
bool       px_region_affords_closure(px_graph* g, const px_region* r);  /* the focus-ring rule, public */
bool       px_region_affords_process(px_graph* g, const px_region* r);  /* drag-ability as data */
bool       px_region_affords_estimate(px_graph* g, const px_region* r);  /* wheel-receivability as data */
px_region* px_region_first(void);          /* registry enumeration, newest-first */
px_region* px_region_next(const px_region* r);
px_region* px_region_find_by_label(const char* label);  /* the setup-time label defense */
bool       px_is_estimate(const void* node);             /* registry-backed kind predicate */
```

---

## Window

### px_window_new / px_window_free

```c
px_window* px_window_new(int width, int height, const char* title);
void       px_window_free(px_window* w);
```

### px_window_show

```c
int px_window_show(px_window* w);
```

### px_window_poll_event

```c
px_event px_window_poll_event(px_window* w);
```

Non-blocking event poll. Returns `PX_EV_NONE` if no event.

### px_window_present

```c
void px_window_present(px_window* w);
```

Copy framebuffer to the window surface.

### px_window_scale

```c
double px_window_scale(px_window* w);
```

DPI scale factor (1.0 = normal, 2.0 = Retina).

### px_window_set_title / px_window_title (v0.10, ADR-0068)

```c
int         px_window_set_title(px_window* w, const char* title);
const char* px_window_title(const px_window* w);
```

Runtime window title. `set_title` applies immediately (NULL/empty →
-1; every platform requires some title); `title` returns an internal
zero-copy pointer (stable between sets, changes per set; copy it to
keep it). The initial value is the `px_window_new` title ("" when
none was given).

X11 updates BOTH cards (legacy `WM_NAME` via XStoreName AND
`_NET_WM_NAME` UTF-8 — ADR-0066's dual-card discipline; non-EWMH and
EWMH WMs stay in agreement); Win32 `SetWindowTextW`; Cocoa
`[NSWindow setTitle:]`; headless stores the string. `make
test_window_title` runs the 16-check suite on any backend; the X11
dual-card leg is verified by the Xvfb probe (ADR-0068's executable
spec).

### px_window_clipboard_set_text / get_text / is_owner (v0.10, ADR-0064)

```c
int   px_window_clipboard_set_text(px_window* w, const char* text);
char* px_window_clipboard_get_text(px_window* w);
bool  px_window_clipboard_is_owner(const px_window* w);
```

Clipboard interop — the desktop-integration surface the 2026-12-12
audit registered as gap A1 (every top GUI project ships it; the
ICCCM/Win32/NSPasteboard norms all document it).

- `set_text` — place UTF-8 text on the clipboard (internal copy; `""`
  is a legal clear, `NULL` is an error). Returns 0 / -1.
- `get_text` — read UTF-8 text; freshly malloc'd, caller frees; NULL
  when empty / not text.
- `is_owner` — does this window still hold the clipboard content it
  placed (X11: selection-owner state; Win32: `GetClipboardOwner()`;
  Cocoa: not supported — AppKit exposes no per-window owner identity;
  headless: the in-process box's last-set window).

Platform basis: X11 ICCCM selection protocol (XSetSelectionOwner +
SelectionRequest serving inside `poll_event` — an app owning the
selection must keep polling; `get_text` is synchronous with a 200 ms
bounded wait); Win32 `CF_UNICODETEXT` via
OpenClipboard/SetClipboardData; Cocoa `NSPasteboard` general
pasteboard. X11 serve + SelectionClear handling is invisible to the
app (internal event legs of `poll_event`).

`make test_clipboard` runs the suite on any backend (headless in CI).

---

## App Loop

### px_app_run

```c
int px_app_run(const px_app_desc* desc);
```

Run the application loop. Handles window creation, event polling, 60fps rendering, animation ticking.

**Parameters (px_app_desc):**
- `width`, `height` — logical window size
- `title` — window title
- `render` — called every frame to draw to fb
- `on_click` — called on mouse click
- `on_key` — called on key press
- `on_tick` — called every ~16ms (60fps)
- `on_resize` — called when window is resized
- `on_ime_commit` — called when IME commits text
- `animated_estimates` — estimates to monitor for animation
- `user` — user data passed to all callbacks

```c
px_app_desc desc = {
    .width = 400,
    .height = 300,
    .title = "My App",
    .perception = render_pixels,  /* Phase 2: perception-driven */
    .on_click = on_click,
    .on_key = on_key,
    .user = &app,
};
px_app_run(&desc);
```

---

## Accessibility

### px_a11y_new / px_a11y_free

```c
px_a11y* px_a11y_new(px_window* w);
void     px_a11y_free(px_a11y* a);
```

### Properties

```c
void px_a11y_set_role(px_a11y* a, px_a11y_role role);
void px_a11y_set_name(px_a11y* a, const char* name);
void px_a11y_set_value(px_a11y* a, const char* value);
void px_a11y_set_state(px_a11y* a, unsigned state);
```

### Actions

```c
void px_a11y_announce(px_a11y* a, const char* message);
void px_a11y_focus(px_a11y* a);
```

### M5 channel serializer (ADR-0095)

One presentation tree, three channels — the a11y ring, the audit
band, and the caller all drink the same bytes:

```c
size_t px_a11y_serialize(const px_a11y* a, char* buf, size_t len);
void   px_a11y_serialize_to_channels(px_a11y* a);
```

`px_a11y_serialize` renders the node's typed presentation (role,
name, value, state) once, into one canonical JSON line
(`{"role":...,"name":...,"value":...,"state":"..."}` — state as the
space-separated flag tokens). It returns the needed byte count
(excluding NUL); `buf`/`len` may be NULL/0 for a measure-only pass.
`px_a11y_serialize_to_channels` drains the same payload into the
announce ring, appends it to the band as a `present.a11y` entry,
and leaves the caller's copy as the test channel. Because there is
exactly one render function, the channels cannot drift.

---

## Band Kernel (px_tape_ tape face)

The kernel underneath the `px_*` surface, exported by
[`include/planex/tape_kernel.h`](../../include/planex/tape_kernel.h)
(ADR-0056: the tape kernel is the shipping kernel). Most applications
use only the `px_*` surface; the `px_tape_` face is for kernel-level
verification, instrumentation, and research consumers.

### The Tape

```c
typedef struct {
    const char *name;
    PXTapeEntry *entries;
    size_t n, cap;
    Seq cursor;              /* "now" */
    double clock_ms;         /* projection clock */
    PXTapeProtocol *proto;       /* may be NULL */
} PXTape;

void px_tape_init(PXTape *t, const char *name, PXTapeProtocol *proto);
void px_tape_free(PXTape *t);
Seq px_tape_head(const PXTape *t);
size_t px_tape_len(const PXTape *t);
```

### Entry append (the one door in)

```c
const char *px_tape_append(PXTape *t, const char *kind,
                           const char *payload_json,
                           const Seq *just, int njust, PXTapeActor actor);
```

Human entries land unconditionally (a protocol violation becomes a
visible `__gap__` entry, and the gap reason is returned); machine
entries must satisfy the session protocol or the kernel fails loudly
(`px_tape_fail`, a longjmp). Returns the gap reason (NULL = no gap).

### Cursor (undo / redo / seek)

```c
void px_tape_seek(PXTape *t, Seq seq);
Seq px_tape_undo(PXTape *t);
Seq px_tape_redo(PXTape *t);
```

Undo/redo are cursor moves — O(1), no recomputation, no replay.

### Folds, compaction, snapshots

```c
void px_tape_fold(const PXTape *t, PXTapeFoldFn fn, void *acc,
                  Seq until, Seq since);
long px_tape_compact(PXTape *t, long keep,
                     const char *snapshot_kind,
                     const char *snapshot_payload_json);
const PXTapeEntry *px_tape_snapshot_before(const PXTape *t, Seq seq,
                                        const char *snapshot_kind);
```

`px_tape_fold` projects the window `(since, until]` into `acc` via `fn`
(since exclusive, until inclusive; defaults: until = cursor, since = 0 —
an O(window) direct slice since ADR-0059). `px_tape_compact` folds the
band tail into a first-class snapshot entry (only at cursor == head,
idempotent at head <= keep). `px_tape_snapshot_before` binary-locates the
nearest earlier snapshot of a kind.

### Session protocols (Honda-1993-lineage types)

```c
PXTapeProto *px_tape_proto_send(const char *kind, PXTapeProto *cont);   /* + recv/choose/offer/rec/var */
PXTapeProtocol *px_tape_proto_compile(const PXTapeProto *p);
PXTapeOutcome px_tape_session_step_ext(PXTapeProtocol *p, bool human,
                              const char *kind);
PXTapeProtocol *px_tape_protocol_drag(void);
```

The protocol algebra compiles to linear steps plus sentinels and a
backjump table; stepping is branch-aware.

### Frame contract (LOD ladder + budgets)

```c
PXTapeLod px_tape_budget_decide(const PXTapeFrameBudget *b, double cost_ms);
bool px_tape_frame_honored(const PXTapeFrame *f);
PXTapeFrame px_tape_physical_contract(const PXTape *t, double cost_ms,
                              const PXTapeFrameBudget *b);
```

### Attention ledger and arrangement

```c
PXTapeAttentionEvent *px_tape_ledger_bill(PXTapeAttentionLedger *l, Seq seq,
                                  const char *label, double cost_chunks,
                                  bool at_boundary);
void px_tape_fold_positions(const PXTape *t, PXTapePosTable *out);
bool px_tape_arrangement_invariant(const PXTape *t, const PXTapePosTable *manual,
                               PXTapePosPair *overlaps, size_t max_ov,
                               size_t *n_ov);
```

**Where its laws live**: the 108-law battery (`make tape-battery`,
[testing.md](testing.md)) is this face's standing identity proof.
