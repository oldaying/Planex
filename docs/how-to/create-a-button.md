# How-to: Create a Button

> A clickable button with visual feedback — the compiled-intent route (v0.7+).

**Rewritten by the 2026-12 doc-alignment pass.** The first lesson used to teach the handwritten `hit_test(x, y)` route — the D-A1 class (execution-gulf outsourcing) that ADR-0017's audit found and ADR-0022 adjudicates as a declared transition surface, not a first lesson. The compiled route below is the canonical one; the old route survives at the end, explicitly labeled as the anti-pattern contrast it is.

---

## The compiled button (canonical since v0.7)

A button is three declarations — a **Region** (where), a **Closure** (what happens), and an **AFFORDS edge** connecting them. No hit-testing code is written by the app:

```c
typedef struct {
    px_estimate* count;      /* the state the button changes */
} App;

static void on_increment(px_intent intent, void* user) {
    App* a = user;
    px_estimate_set(a->count, px_estimate_value(a->count) + 1, 1.0);
}

static bool eval_always(void* user) { return true; }

/* The button: region (geometry) + closure (semantics) + edge (routing) */
px_region*   btn = px_region_new((px_rect){ 12, 40, 100, 24 }, "increment");
px_closure*  inc = px_closure_new_with_graph(
    "increment counter",        /* goal — auditable, shown on failure */
    PX_INTENT_REQUEST,          /* intent type — a value, not a lambda */
    on_increment,               /* action */
    eval_always,                /* evaluation — auto-FAILED if false */
    &app, g);                   /* user data + graph (constructor split) */

px_declare(g, btn, PX_REL_AFFORDS, inc);   /* THE routing declaration */
```

The press arrives as a compiled intent — the app never sees a raw coordinate:

```c
/* In the pointer-down handler (or let px_app_run do it via intent_graph): */
px_pointer_intent pi;
px_closure* c = px_afford_compile(g, x, y, 1, &pi);
if (c) {
    px_closure_trigger(c, &pi, sizeof(pi));  /* pi.region names the button */
}
/* c == NULL: the press hit no afforded region — no fallback branching needed
 * unless the app has legacy raw-path code (ADR-0022's declared surface). */
```

**What this buys you:**

- **Serializable intent** — `px_pointer_intent` embeds the region label; `px_closure_last_intent()` captures it; `px_closure_replay()` re-feeds it (undo/redo/replay are the same value contract).
- **Keyboard support for free** — the same AFFORDS edge gives the button a place on the derived focus ring; Tab reaches it, Enter/Space compile it (`px_afford_compile_focus`, ADR-0020). No second handler.
- **A11y for free** — the focus ring and the AT-SPI2 bridge read the same graph.
- **Visible affordance for free** (v0.9, ADR-0030) — `px_afford_draw_hints(g, fb, NULL)` outlines every region that affords something, derived from the same edge. See `examples/afford_hints_demo.c`.

---

## Rendering the button

Draw the surface; the geometry comes from the same rect the region was declared with:

```c
static void on_render(px_fb* fb, void* user) {
    px_fb_clear(fb, PX_BG);

    px_rect r = px_region_rect(btn);          /* the single source of geometry */
    px_fb_fill_rect(fb, (int)r.x, (int)r.y, (int)r.w, (int)r.h, PX_ACCENT);

    const char* label = "Click Me";
    int label_w = (int)strlen(label) * 8;
    px_fb_draw_text(fb, (int)r.x + ((int)r.w - label_w) / 2, (int)r.y + 4,
                    label, PX_TEXT);

    /* v0.9: visible affordance outline, derived from the AFFORDS edge */
    px_afford_draw_hints(g, fb, NULL);
}
```

## State feedback

Show the closure's status (IDLE/RUNNING/DONE/FAILED) as color — status is a first-class query, not a parallel state variable:

```c
switch (px_closure_get_status(inc)) {
    case PX_CLOSURE_IDLE:    bg = PX_SURFACE; break;
    case PX_CLOSURE_RUNNING: bg = PX_WARNING; break;
    case PX_CLOSURE_DONE:    bg = PX_SUCCESS; break;
    case PX_CLOSURE_FAILED:  bg = PX_DANGER;  break;
}
px_fb_fill_rect(fb, (int)r.x, (int)r.y, (int)r.w, (int)r.h, bg);
```

## Undoable by default

Bind undo recording and both directions of reversibility come with the graph (P19 + P20, ADR-0029):

```c
px_undo_set_enabled(true);   /* trigger-time snapshots, scoped by TRIGGERS edges */
/* ... user presses the button ... */
px_undo();                   /* revert */
px_redo();                   /* re-apply — state restoration, no re-execution */
```

## Layout helpers

Instead of hardcoding coordinates, derive sibling buttons:

```c
px_rect btn1 = { 12, 40, 100, 24 };
px_region* r1 = px_region_new(btn1, "primary");

px_rect btn2 = px_layout_beside(btn1, 100, 8);
px_region* r2 = px_region_new(btn2, "secondary");
```

---

## The handwritten route (legacy contrast — do not teach this first)

What the compiled route replaced, kept as the explicit anti-pattern contrast (the D-A1 "gulf outsourcing" class; see `examples/semantic_drift_probe.c`):

```c
/* ANTI-PATTERN: the app re-implements what the framework should compile. */
static bool on_click(int x, int y, void* user) {
    App* a = user;
    if (x >= a->btn_x && x < a->btn_x + a->btn_w &&      /* hit-testing by hand */
        y >= a->btn_y && y < a->btn_y + a->btn_h) {
        px_closure_trigger(a->submit, NULL, 0);
        return true;
    }
    return false;
}
```

Every cost of this shape is what intent compilation retired: the geometry lives in the app struct (drifts from the rendered rect), the keyboard cannot use it (no focus data), the screen reader cannot use it (no affordance data), and the intent is not serializable (no region label rides along). ADR-0022 keeps the raw callbacks available as a declared transition surface with per-callback retirement conditions — but new code takes the compiled route.

---

## Tips

- Declare the region ONCE with the same rect you render from (`px_region_rect` is the single source of geometry; `px_region_set_rect` re-layouts in place)
- Use `PX_ACCENT` for primary buttons, `PX_SURFACE` for secondary, `PX_DANGER` for destructive
- On Windows, `=` key = `+` key without Shift — accept both in `on_key` (the raw-key fallback surface)
- Full worked example: `examples/palette_afford.c` (zero raw-coordinate callbacks) and `examples/hover_drag_4abs.c`
