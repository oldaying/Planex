/*
 * designer_tools.c — v0.8 Line 2 real-application evidence:
 * an application whose DRAGS are data-driven — what drags is
 * decided by the afford graph, not by app code.
 *
 * v0.9 (ADR-0034): the SAME control, the SECOND channel — the
 * slider is now also KEYBOARD-adjustable (arrow keys compile
 * through the focus to the same slider_drag process), and the
 * ring walk reaches it (process-only regions are focus stops).
 * One control, two channels, one graph.
 *
 * The app: a designer-tool palette. Three color chips in a tray
 * (drag one out to drop a dot on the canvas), a brightness slider,
 * a click-only swatch. The app's router is ONE rule for every
 * region — the same decision px_app_run runs when px_app_desc sets
 * `intent_graph` (v0.8 Line 2 + v0.9 ADR-0034):
 *
 *     down:   px_afford_compile_process(g, x, y, btn, &di)
 *             -> afforded process? reset + begin + press sample
 *     else:   px_afford_compile(g, x, y, btn, &pi)
 *             -> afforded closure? trigger it (v0.7, unchanged)
 *     else:   no-op (no raw fallback in this app)
 *     move:   active process? sample it (preview is DERIVED per
 *             frame from the trajectory — zero estimate writes)
 *     up:     active process? release sample + COMMIT
 *     key:    arrow + focused process? the SAME machine on the
 *             keyboard channel: first down begins (the press IS
 *             the first sample), OS repeat samples (the hold),
 *             the matching up commits; a different key cancels
 *             ("superseded by a new key"); cross-channel on one
 *             process object the new channel takes
 *     tab:    walk the widened ring (process-only regions are
 *             stops now — the slider is Tab-reachable)
 *     enter:  compile the focused closure — the key-class
 *             separation: Enter activates, arrows adjust; the
 *             pointer's process-owns-the-down ambiguity does not
 *             exist on a channel with disjoint key classes
 *
 * What makes this a "real application" and not a toy:
 *   - FIVE regions, two drag processes, one closure, ONE routing
 *     rule — the router branches on NOTHING but the compile results
 *   - which regions drag is GRAPH DATA: chip-red, chip-green and
 *     chip-blue afford the shared chip_drag process; the slider
 *     affords its own slider_drag; the swatch affords only the
 *     select closure. The app never hand-wires a begin.
 *   - chip-blue is the DUAL-FORM region: it affords the process AND
 *     the select closure. The press is ambiguous (tap vs drag);
 *     the commit hook resolves by MEASURE — a tap (displacement
 *     < 8px) re-compiles the press position through the CLOSURE
 *     form (the graph, not an if-chain), a drag drops a dot.
 *   - the slider's drag works TWICE on the same process object —
 *     the AFFORDS edge points at a stable target, and
 *     px_interaction_reset is the rearm between gestures.
 *   - live preview is derived per frame from the trajectory
 *     (the palette_afford pattern): 40-sample drag, 1 estimate write
 *
 * Deterministic script (headless, no backend needed):
 *   1. drag chip-red   -> canvas   : red dot at the drop point
 *   2. drag chip-green -> canvas   : green dot at the drop point
 *   3. TAP chip-blue   (dual form) : select fires (tap = small-
 *      displacement commit, re-compiled through the closure form)
 *   4. drag chip-blue  (dual form) : blue dot — the SAME region
 *      drags, resolved by measure, not by mode
 *   5. click swatch    (closure-only, the v0.7 control): select
 *      fires on the DOWN, no process ever begins
 *   6. drag slider 14 -> 78       : 40 samples, live preview
 *      derived, ONE estimate write at commit
 *   7. drag slider 78 -> 20       : the SECOND drag on the same
 *      process (the reset/rearm pin)
 *   8. press empty space          : no-op
 *   9. drag to empty space        : release outside the canvas —
 *      no dot (drop semantics live in the commit hook)
 *  10. mid-drag cancel            : no dot, reason recorded
 *  11. Tab walk of the WIDENED ring: five stops — the three
 *      chips, the SLIDER (process-only: a keyboard stop since
 *      ADR-0034), the swatch; the canvas affords nothing and is
 *      absent
 *  12. arrow TAP on the focused slider: one micro-process (down
 *      + up), one step (+5) — ARIA-style discrete stepping
 *  13. arrow HOLD with OS repeats: press + 2 repeats + release
 *      = 3 steps (+15), live preview derived DURING the hold
 *  14. the other direction       : one DOWN tap (-5)
 *  15. clamping at the top       : a 5-repeat UP hold (+25,
 *      clamped to 100)
 *  16. cross-channel takeover    : a keyboard hold interrupted
 *      by a pointer drag on the SAME process — the keyboard's
 *      hold is cancelled, the pointer drag routes normally
 *  17. Enter on the swatch (Tab'd focus): the closure compiles
 *      — the key-class separation; an ARROW on the closure-only
 *      swatch compiles to nothing and falls back (counted, the
 *      only raw-key user in the app)
 *
 * Build:
 *   cc -std=c17 -I include examples/designer_tools.c \
 *      src/relation.c src/estimate.c src/closure.c src/perception.c \
 *      src/undo.c src/feedback.c src/interaction.c src/hit.c \
 *      src/a11y.c -lm -o build/designer_tools
 *
 * ================================================================== */

#define _POSIX_C_SOURCE 200809L
#include "planex/planex.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#define TAP_THRESHOLD_PX 8.0

typedef struct {
    double x, y;
    int    color;   /* 0=red 1=green 2=blue */
} Dot;

typedef struct {
    /* Estimates — the ONLY semantic state. */
    px_estimate* sel_color;
    px_estimate* brightness;
    px_estimate* n_dots;

    /* Canvas content. */
    Dot         dots[64];

    /* The intent-compilation layer. */
    px_graph*   graph;
    px_region*  chip[3];
    px_region*  slider;
    px_region*  canvas;
    px_region*  swatch;

    /* The affordances: ONE closure, TWO processes. */
    px_closure*     select;
    px_interaction* chip_drag;     /* shared by the three chips  */
    px_interaction* slider_drag;   /* the slider's own process   */

    /* The app-side pointer stream state (loop-local in px_app_run;
     * kept here because the script IS the event loop). */
    px_interaction* active;

    /* v0.9 (ADR-0034): the keyboard channel's loop-local state —
     * focus (the ring position), the active keyboard process, and
     * the named key that holds it. The same fields px_app_run owns.
     */
    px_region*     focus;
    px_interaction* kb_active;
    int             kb_key;

    /* Metrics for the evidence report. */
    int raw_begins;      /* hand-wired begins: must stay 0     */
    int routed_begins;   /* begins compiled through the graph  */
    int kb_routed_begins; /* begins compiled through the focus  */
    int kb_cancels;       /* phase-hook counts of slider cancels */
    int kb_raw_keys;     /* arrows that compiled to nothing    */
    int raw_clicks;      /* unresolved downs (no-op path)      */
    int estimate_writes;
    int live_preview_reads;
} App;

static const char* chip_names[3] = { "red", "green", "blue" };

/* ---- the label defense (ADR-0033) — the compile-time half ----
 *
 * ONE constant table: the declarations below and every comparison
 * in the intent handlers share these macros, so a typo'd label
 * cannot compile (undeclared identifier). The chip FAMILY is a
 * closed enumeration — its three members are macros in an array,
 * so a loop still serves the family while the family stays a
 * table. Paired with px_region_find_by_label at setup, the
 * remaining failure mode (a typo'd macro vs the declaration
 * string) fails VISIBLY at init — the silent-at-click-time
 * failure mode is structurally gone. */
#define APP_L_CHIP_RED     "chip-red"
#define APP_L_CHIP_GREEN   "chip-green"
#define APP_L_CHIP_BLUE    "chip-blue"
#define APP_L_BRIGHTNESS   "brightness"
#define APP_L_CANVAS       "canvas"
#define APP_L_SWATCH       "swatch"

static const char* const chip_labels[3] = {
    APP_L_CHIP_RED, APP_L_CHIP_GREEN, APP_L_CHIP_BLUE
};

/* ---- layout ------------------------------------------------------ */

static px_rect chip_rect(int i) {
    return px_rect_make(10.0f + i * 50.0f, 10.0f, 40.0f, 24.0f);
}
/* slider track: x in [10, 310] maps to value [0, 100] */
static double slider_x_to_value(double x) {
    if (x < 10) return 0;
    if (x > 310) return 100;
    return (x - 10) * 100.0 / 300.0;
}

/* ---- the select closure (serves taps + the click-only swatch) ---- */

static bool eval_true(void* u) { (void)u; return true; }

static void on_select(px_intent intent, void* user) {
    App* app = (App*)user;
    /* The same payload-shape sorting as palette_afford: the region
     * label is the semantic type; the channel/form is a projection. */
    const char* region = NULL;
    if (intent.payload && intent.payload_size == sizeof(px_pointer_intent)) {
        region = ((const px_pointer_intent*)intent.payload)->region;
    } else if (intent.payload && intent.payload_size == sizeof(px_drag_intent)) {
        region = ((const px_drag_intent*)intent.payload)->region;
    }
    if (!region) return;
    for (int i = 0; i < 3; i++) {
        if (strcmp(region, chip_labels[i]) == 0) {
            px_estimate_set(app->sel_color, (double)i, 1.0);
            app->estimate_writes++;
            return;
        }
    }
    /* The click-only swatch denotes "select red" — the same
     * label-driven dispatch, one more label shape. */
    if (strcmp(region, APP_L_SWATCH) == 0) {
        px_estimate_set(app->sel_color, 0.0, 1.0);
        app->estimate_writes++;
    }
}

/* ---- the chip-drag process: arbitration by MEASURE --------------- */

static void on_chip_commit(px_interaction* it, px_int_phase phase, void* user) {
    App* app = (App*)user;
    if (phase != PX_INT_COMMITTED) return;

    const px_int_sample* first = px_interaction_at(it, 0);
    const px_int_sample* last  = px_interaction_last(it);
    if (!first || !last) return;

    /* Which chip was pressed? Re-derived from the trajectory's own
     * first sample (the hover_drag_interaction idiom) — the press
     * position, not a mode flag the app set. */
    px_region* pressed = px_region_at(first->x, first->y);
    if (!pressed) return;

    /* TAP or DRAG? The measure decides — not a mode, not a timer. */
    double dx = last->x - first->x;
    double dy = last->y - first->y;
    if (dx * dx + dy * dy < TAP_THRESHOLD_PX * TAP_THRESHOLD_PX) {
        /* The tap path: re-compile the press position through the
         * CLOSURE form. The dual-form region's discrete act is
         * reached THROUGH the process's commit — the graph decides,
         * the app just asks again. */
        px_pointer_intent pi;
        px_closure* c = px_afford_compile(app->graph, first->x, first->y,
                                          first->button, &pi);
        if (c) px_closure_trigger(c, &pi, sizeof(pi));
        return;
    }

    /* The drag path: a dot lands at the release position, colored
     * by the pressed chip. Drop semantics: the release must be on
     * the canvas — a query, not a branch on coordinates. */
    px_region* drop = px_region_at(last->x, last->y);
    if (drop != app->canvas) return;
    if (px_estimate_value(app->n_dots) >= 64) return;

    int color = 0;
    for (int i = 0; i < 3; i++) {
        if (pressed == app->chip[i]) { color = i; break; }
    }
    int idx = (int)px_estimate_value(app->n_dots);
    app->dots[idx].x = last->x;
    app->dots[idx].y = last->y;
    app->dots[idx].color = color;
    px_estimate_set(app->n_dots, (double)(idx + 1), 1.0);
    app->estimate_writes++;
}

/* ---- the slider-drag process: derived preview, one write ---------
 *
 * v0.9 (ADR-0034): the keyboard trajectory's pending delta — the
 * DIRECTION semantics this app chooses for its slider (UP/RIGHT =
 * increase — the WAI-ARIA slider convention), the MAGNITUDE = one
 * 5-unit step per press (each press and OS repeat carries a step;
 * the release is the terminator, not a step). App-side semantics,
 * per the ADR's payload split: the compile translates WHERE, the
 * app decides WHAT. */
#define KB_STEP 5.0

static bool sample_is_named_key(const px_int_sample* s) {
    return s && s->button >= PX_KEY_UP && s->button <= PX_KEY_RIGHT;
}

static double kb_pending_delta(const px_interaction* it) {
    int n = px_interaction_stored(it);
    if (n == 0) return 0.0;
    const px_int_sample* s = px_interaction_last(it);
    if (!sample_is_named_key(s)) return 0.0;
    /* Within one trajectory the key is constant (a different arrow
     * supersedes: cancel + fresh begin), so the LAST sample names
     * the direction of the whole hold. */
    double dir = (s->button == PX_KEY_UP || s->button == PX_KEY_RIGHT)
               ? 1.0 : -1.0;
    int steps = (px_interaction_phase(it) == PX_INT_COMMITTED) ? n - 1 : n;
    return dir * KB_STEP * (double)steps;
}

static void on_slider_commit(px_interaction* it, px_int_phase phase, void* user) {
    App* app = (App*)user;
    if (phase == PX_INT_CANCELLED) { app->kb_cancels++; return; }
    if (phase != PX_INT_COMMITTED) return;
    const px_int_sample* s = px_interaction_last(it);
    if (!s) return;
    if (sample_is_named_key(s)) {
        /* The keyboard channel: the committed value + the pending
         * steps — the same one-write discipline as the pointer. */
        double v = px_estimate_value(app->brightness) + kb_pending_delta(it);
        if (v < 0)   v = 0;
        if (v > 100) v = 100;
        px_estimate_set(app->brightness, v, 1.0);
        app->estimate_writes++;
        return;
    }
    px_estimate_set(app->brightness, slider_x_to_value(s->x), 1.0);
    app->estimate_writes++;
}

/* Live preview: derived per frame from the trajectory — the sample
 * stream costs zero estimate writes (the palette_afford pattern).
 * v0.9: the keyboard hold derives the same way (the committed
 * value + the pending steps). */
static double slider_preview(const App* app) {
    if (px_interaction_phase(app->slider_drag) == PX_INT_ACTIVE ||
        px_interaction_phase(app->slider_drag) == PX_INT_BEGAN) {
        const px_int_sample* s = px_interaction_last(app->slider_drag);
        if (s) {
            if (sample_is_named_key(s)) {
                double v = px_estimate_value(app->brightness)
                         + kb_pending_delta(app->slider_drag);
                if (v < 0)   v = 0;
                if (v > 100) v = 100;
                return v;
            }
            return slider_x_to_value(s->x);
        }
    }
    return px_estimate_value(app->brightness);
}

/* ---- THE routing rule (mirrors px_app_run v0.8 exactly) --------- */

static void route_down(App* app, double x, double y, int button) {
    /* This is the px_app_run PX_EV_MOUSE_DOWN decision, verbatim:
     * the process form FIRST, then the closure form, then the raw
     * fallback (which this app leaves NULL by design). The rule
     * branches on NOTHING but the compile results — which regions
     * drag is graph data, decided by the AFFORDS edges below. */
    px_drag_intent di;
    px_interaction* proc = px_afford_compile_process(app->graph, x, y,
                                                     button, &di);
    if (proc) {
        /* v0.9 (ADR-0034): cross-channel on the SAME object — a
         * pointer press on a process the keyboard holds ends the
         * keyboard hold first (one object, one owning channel).
         * Mirrors px_app_run. */
        if (app->kb_active == proc) {
            px_interaction_cancel(app->kb_active,
                                  "superseded by a pointer press");
            app->kb_active = NULL;
        }
        if (app->active) {
            px_interaction_cancel(app->active, "superseded by a new press");
        }
        px_interaction_reset(proc);           /* the rearm — a stable
                                               * edge target       */
        px_interaction_begin(proc);
        px_int_sample press = { 400.0, di.x, di.y, 0.0, di.button, 0 };
        px_interaction_sample(proc, &press);
        app->active = proc;
        app->routed_begins++;
        return;
    }

    px_pointer_intent pi;
    px_closure* c = px_afford_compile(app->graph, x, y, button, &pi);
    if (c) {
        px_closure_trigger(c, &pi, sizeof(pi));
        return;
    }
    app->raw_clicks++;   /* the no-op path (counted, not handled) */
}

static void route_move(App* app, double x, double y, double t_ms) {
    if (app->active) {
        px_int_phase ph = px_interaction_phase(app->active);
        if (ph == PX_INT_COMMITTED || ph == PX_INT_CANCELLED) {
            app->active = NULL;             /* app-side cancel    */
        } else {
            px_int_sample move = { t_ms, x, y, 0.0, 0, 0 };
            px_interaction_sample(app->active, &move);
            return;
        }
    }
    /* No raw move handler in this app: unresolved moves are the
     * process's business or nobody's. */
}

static void route_up(App* app, double x, double y, double t_ms) {
    if (app->active) {
        px_int_phase ph = px_interaction_phase(app->active);
        if (ph != PX_INT_COMMITTED && ph != PX_INT_CANCELLED) {
            px_int_sample release = { t_ms, x, y, 0.0, 0, 0 };
            px_interaction_sample(app->active, &release);
            px_interaction_commit(app->active);
        }
        app->active = NULL;
        return;
    }
}

/* ---- v0.9 (ADR-0034): the keyboard routing rule ---------------
 * Mirrors px_app_run's keyboard cases exactly (the same mirror
 * route_down/move/up are): the arrow state machine (the press IS
 * the first sample, the OS repeat is the hold, the matching
 * key-up commits), Tab walks the widened ring, Enter compiles the
 * focused closure, everything else is this app's counted no-op
 * (no on_key by design — the raw-key fallback). Cross-channel on
 * one process object: the new channel takes (both directions). */

static void route_key_down(App* app, int key) {
    /* The arrow quartet: the keyboard process form. */
    if (key == PX_KEY_UP || key == PX_KEY_DOWN ||
        key == PX_KEY_LEFT || key == PX_KEY_RIGHT) {
        /* Same-key repeat with a live process = the hold: one more
         * sample, no new begin. */
        if (app->kb_active && app->kb_key == key &&
            px_interaction_phase(app->kb_active) != PX_INT_COMMITTED &&
            px_interaction_phase(app->kb_active) != PX_INT_CANCELLED) {
            px_int_sample rep = { px_now_ms(), 0, 0, 0, key, 0 };
            px_interaction_sample(app->kb_active, &rep);
            return;
        }
        px_adjust_intent ai;
        px_interaction* proc = px_afford_compile_focus_process(
            app->graph, app->focus, key, &ai);
        if (proc) {
            /* A different key mid-hold supersedes (cancel is
             * idempotent on a terminal process). */
            if (app->kb_active) {
                px_interaction_cancel(app->kb_active,
                                      "superseded by a new key");
                app->kb_active = NULL;
            }
            /* Cross-channel on the SAME object: the pointer may be
             * dragging this process — the keyboard takes it. */
            if (app->active == proc) {
                px_interaction_cancel(app->active,
                                      "superseded by a keyboard press");
                app->active = NULL;
            }
            px_interaction_reset(proc);
            px_interaction_begin(proc);
            px_int_sample press = { px_now_ms(), 0, 0, 0, key, 0 };
            px_interaction_sample(proc, &press);
            app->kb_active = proc;
            app->kb_key    = key;
            app->kb_routed_begins++;
            return;
        }
        /* Compile miss: the hold ends, the arrow falls back (this
         * app has no raw handler — the counted no-op). */
        if (app->kb_active) {
            px_interaction_cancel(app->kb_active,
                                  "superseded by a new key");
            app->kb_active = NULL;
        }
        app->kb_raw_keys++;
        return;
    }
    /* Any other key while an arrow hold is live ends the hold,
     * then routes normally (the pointer's one-gesture rule,
     * mirrored). */
    if (app->kb_active) {
        px_interaction_cancel(app->kb_active, "superseded by a new key");
        app->kb_active = NULL;
    }
    if (key == '\t') {
        /* Tab walks the widened ring. */
        px_region* next = px_afford_focus_next(app->graph, app->focus);
        app->focus = next;
        return;
    }
    if (key == '\r' || key == '\n' || key == ' ') {
        /* Enter/Space compile the focused closure — the key-class
         * separation. */
        px_key_intent ki;
        px_closure* c = px_afford_compile_focus(app->graph, app->focus,
                                                key, &ki);
        if (c) px_closure_trigger(c, &ki, sizeof(ki));
        return;
    }
    app->kb_raw_keys++;
}

static void route_key_up(App* app, int key) {
    if (app->kb_active && app->kb_key == key) {
        px_int_phase ph = px_interaction_phase(app->kb_active);
        if (ph != PX_INT_COMMITTED && ph != PX_INT_CANCELLED) {
            px_int_sample release = { px_now_ms(), 0, 0, 0, key, 0 };
            px_interaction_sample(app->kb_active, &release);
            px_interaction_commit(app->kb_active);
        }
        app->kb_active = NULL;
    }
}

/* A scripted drag: down at (x0,y0), n interpolated moves, up at
 * (x1,y1). Deterministic timestamps (the script IS the event loop). */
static void script_drag(App* app, double x0, double y0,
                        double x1, double y1, int n, int button) {
    route_down(app, x0, y0, button);
    for (int i = 1; i <= n; i++) {
        double t = 400.0 + (double)i;
        double x = x0 + (x1 - x0) * i / (double)n;
        double y = y0 + (y1 - y0) * i / (double)n;
        route_move(app, x, y, t);
        (void)slider_preview(app);   /* the per-frame derived read */
        app->live_preview_reads++;
    }
    route_up(app, x1, y1, 400.0 + (double)n + 1);
}

/* ====================================================================
 * Main — deterministic event script
 * ==================================================================== */

int main(void) {
    printf("Planex designer_tools — Line 2 real-app evidence (v0.8)\n");
    printf("========================================================\n");
    printf("Drags are data-driven: what drags is decided by the\n");
    printf("AFFORDS graph. The router is ONE rule, zero region\n");
    printf("branches, zero hand-wired begins.\n\n");

    App app = {0};
    app.graph = px_graph_new();
    app.sel_color  = px_estimate_new(0.0, 1.0);
    app.brightness = px_estimate_new(50.0, 1.0);
    app.n_dots     = px_estimate_new(0.0, 1.0);

    /* Regions — geometry + label. The label is the semantic type,
     * and every label comes from the constant table (ADR-0033):
     * declaration and comparison cannot drift apart. */
    for (int i = 0; i < 3; i++) {
        app.chip[i] = px_region_new(chip_rect(i), chip_labels[i]);
    }
    app.slider = px_region_new(px_rect_make(10, 44, 300, 24), APP_L_BRIGHTNESS);
    app.canvas = px_region_new(px_rect_make(10, 78, 300, 110), APP_L_CANVAS);
    app.swatch = px_region_new(px_rect_make(270, 10, 40, 24), APP_L_SWATCH);

    /* The setup-time half of the label defense: resolve every
     * label ONCE at init — a NULL here names the typo'd label
     * visibly, instead of a silent miss at click time. */
    for (int i = 0; i < 3; i++)
        assert(px_region_find_by_label(chip_labels[i]) == app.chip[i]);
    assert(px_region_find_by_label(APP_L_BRIGHTNESS) == app.slider);
    assert(px_region_find_by_label(APP_L_CANVAS)     == app.canvas);
    assert(px_region_find_by_label(APP_L_SWATCH)     == app.swatch);

    /* Closures + processes — the affordances. */
    app.select = px_closure_new("select", PX_INTENT_REQUEST,
                                on_select, eval_true, &app);
    app.chip_drag   = px_interaction_new("chip drag", 64);
    app.slider_drag = px_interaction_new("slider drag", 64);
    px_interaction_on_phase(app.chip_drag,   on_chip_commit,   &app);
    px_interaction_on_phase(app.slider_drag, on_slider_commit, &app);

    /* THE graph data — what drags, what clicks, what does both:
     *   every chip      AFFORDS the shared chip_drag process
     *   chip-blue       also affords the select closure (DUAL form)
     *   the slider      affords its own slider_drag process
     *   the swatch      affords ONLY the select closure (v0.7 shape)
     * Nothing else in the app decides draggability. */
    for (int i = 0; i < 3; i++)
        px_declare(app.graph, app.chip[i], PX_REL_AFFORDS, app.chip_drag);
    px_declare(app.graph, app.chip[2], PX_REL_AFFORDS, app.select);
    px_declare(app.graph, app.slider,  PX_REL_AFFORDS, app.slider_drag);
    px_declare(app.graph, app.swatch,  PX_REL_AFFORDS, app.select);

    /* Sanity: drag-ability is a query, and it says what the edges say. */
    assert(px_region_affords_process(app.graph, app.chip[0]));
    assert(px_region_affords_process(app.graph, app.chip[1]));
    assert(px_region_affords_process(app.graph, app.chip[2]));
    assert(px_region_affords_process(app.graph, app.slider));
    assert(!px_region_affords_process(app.graph, app.canvas));
    assert(!px_region_affords_process(app.graph, app.swatch));

    /* ---- 1. drag chip-red onto the canvas ------------------------ */
    printf("[1] drag chip-red (30,22) -> canvas (150,120)...\n");
    script_drag(&app, 30, 22, 150, 120, 20, 1);
    assert(px_estimate_value(app.n_dots) == 1.0);
    assert(app.dots[0].x == 150 && app.dots[0].y == 120);
    assert(app.dots[0].color == 0);
    printf("    red dot at (%.0f,%.0f) — routed by the graph, dropped\n"
           "    by the commit hook's own region query\n\n",
           app.dots[0].x, app.dots[0].y);

    /* ---- 2. drag chip-green -------------------------------------- */
    printf("[2] drag chip-green (80,22) -> canvas (200,140)...\n");
    script_drag(&app, 80, 22, 200, 140, 20, 1);
    assert(px_estimate_value(app.n_dots) == 2.0);
    assert(app.dots[1].color == 1);
    printf("    green dot at (%.0f,%.0f) — the SAME process, the SAME\n"
           "    rule; the chip is read from the trajectory\n\n",
           app.dots[1].x, app.dots[1].y);

    /* ---- 3. TAP chip-blue: the dual form, tap path --------------- */
    printf("[3] TAP chip-blue (135,22) — no movement...\n");
    {
        int writes0 = app.estimate_writes;
        (void)writes0;  /* Release: the assert below this baseline compiles away (NDEBUG) */
        script_drag(&app, 135, 22, 135, 22, 1, 1);   /* displacement 0 */
        assert(px_estimate_value(app.sel_color) == 2.0);
        assert(px_estimate_value(app.n_dots) == 2.0); /* no dot: tap */
        assert(app.estimate_writes - writes0 == 1);
        printf("    tap -> select fired blue (small-displacement commit\n");
        printf("    re-compiled through the CLOSURE form — the graph\n");
        printf("    decided, the measure arbitrated)\n\n");
    }

    /* ---- 4. drag chip-blue: the dual form, drag path -------------- */
    printf("[4] drag chip-blue (135,22) -> canvas (100,160)...\n");
    script_drag(&app, 135, 22, 100, 160, 20, 1);
    assert(px_estimate_value(app.n_dots) == 3.0);
    assert(app.dots[2].color == 2);
    assert(px_estimate_value(app.sel_color) == 2.0); /* unchanged: the
        drag path never touched the closure */
    printf("    blue dot at (%.0f,%.0f) — the SAME region, the SAME\n"
           "    process, a different MEASURE: one region, two acts,\n"
           "    zero mode flags\n\n", app.dots[2].x, app.dots[2].y);

    /* ---- 5. click the swatch: the v0.7 control ------------------- */
    printf("[5] click swatch (290,22) — closure-only region...\n");
    {
        int begins0 = app.routed_begins;
        (void)begins0;  /* Release: the assert below this baseline compiles away (NDEBUG) */
        route_down(&app, 290, 22, 1);   /* a press, not a drag */
        assert(px_estimate_value(app.sel_color) == 0.0);  /* "red" via
            the label path — the swatch is chip-shaped to on_select */
        assert(app.routed_begins == begins0);  /* no process began */
        printf("    select fired on the DOWN (v0.7 semantics, kept\n");
        printf("    byte-for-byte for closure-only regions)\n\n");
    }

    /* ---- 6. drag the slider: derived preview, one write ----------- */
    printf("[6] drag slider 14 -> 78...\n");
    {
        int writes0 = app.estimate_writes;
        (void)writes0;  /* Release: the assert below this baseline compiles away (NDEBUG) */
        int reads0  = app.live_preview_reads;
        script_drag(&app, 14, 56, 244, 56, 40, 1);
        assert(px_estimate_value(app.brightness) > 77.0);
        assert(px_estimate_value(app.brightness) < 79.0);
        assert(app.estimate_writes - writes0 == 1);
        printf("    committed brightness: %.0f (preview reads: %d,\n"
               "    estimate writes during the 42-sample drag: 1)\n\n",
               px_estimate_value(app.brightness),
               app.live_preview_reads - reads0);
    }

    /* ---- 7. drag the slider AGAIN: the reset pin ----------------- */
    printf("[7] drag slider 250 -> 70 (the SECOND drag)...\n");
    {
        int writes0 = app.estimate_writes;
        (void)writes0;  /* Release: the assert below this baseline compiles away (NDEBUG) */
        script_drag(&app, 250, 56, 220, 56, 10, 1);
        assert(px_estimate_value(app.brightness) > 69.0);
        assert(px_estimate_value(app.brightness) < 71.0);
        assert(app.estimate_writes - writes0 == 1);
        printf("    committed brightness: %.0f — the SAME process\n"
               "    object served its second gesture (the AFFORDS\n"
               "    edge points at a stable target; reset rearmed it)\n\n",
               px_estimate_value(app.brightness));
    }

    /* ---- 8. press empty space: no affordance ---------------------- */
    printf("[8] press empty space (5,200)...\n");
    {
        double dots0 = px_estimate_value(app.n_dots);
        (void)dots0;  /* Release: the assert below this baseline compiles away (NDEBUG) */
        route_down(&app, 5, 200, 1);
        route_up(&app, 5, 200, 401.0);
        assert(px_estimate_value(app.n_dots) == dots0);
        assert(app.active == NULL);
        printf("    no-op: no region there, no handler exists\n\n");
    }

    /* ---- 9. drag to empty space: no dot --------------------------- */
    printf("[9] drag chip-red -> empty space (5,200)...\n");
    {
        double dots0 = px_estimate_value(app.n_dots);
        (void)dots0;  /* Release: the assert below this baseline compiles away (NDEBUG) */
        script_drag(&app, 30, 22, 5, 200, 20, 1);
        assert(px_estimate_value(app.n_dots) == dots0);
        printf("    gesture committed, no dot — the drop query in the\n");
        printf("    commit hook found no canvas under the release\n\n");
    }

    /* ---- 10. mid-drag cancel: no dot ------------------------------ */
    printf("[10] mid-drag cancel (app-side, e.g. an ESC handler)...\n");
    {
        double dots0 = px_estimate_value(app.n_dots);
        (void)dots0;  /* Release: the assert below this baseline compiles away (NDEBUG) */
        int writes0  = app.estimate_writes;
        (void)writes0;  /* Release: the assert below this baseline compiles away (NDEBUG) */
        route_down(&app, 30, 22, 1);          /* chip-red        */
        route_move(&app, 60, 40, 410.0);      /* mid-flight      */
        px_interaction_cancel(app.chip_drag, "app escape");
        assert(px_interaction_phase(app.chip_drag) == PX_INT_CANCELLED);
        route_move(&app, 100, 80, 411.0);     /* post-cancel: the
                                                 router releases   */
        route_up(&app, 150, 120, 412.0);
        assert(app.active == NULL);
        assert(px_estimate_value(app.n_dots) == dots0);
        assert(app.estimate_writes == writes0);
        printf("    cancelled mid-gesture: no dot, no write, the\n");
        printf("    stream released on the next event (reason: \"%s\")\n\n",
               px_interaction_cancel_reason(app.chip_drag));
    }

    /* ---- 11. the widened ring: a Tab walk ----------------------- */
    printf("[11] Tab walk the widened ring (ADR-0034)...\n");
    {
        /* From nowhere: chip-red, chip-green, chip-blue, the
         * PROCESS-ONLY slider (a keyboard stop since ADR-0034),
         * the swatch — five stops, then wrap. The afford-nothing
         * canvas never appears. */
        const char* expect[5] = { APP_L_CHIP_RED, APP_L_CHIP_GREEN,
                                  APP_L_CHIP_BLUE, APP_L_BRIGHTNESS,
                                  APP_L_SWATCH };
        (void)expect;  /* Release: the assert loop below compiles away (NDEBUG) */
        for (int i = 0; i < 5; i++) {
            route_key_down(&app, '\t');
            assert(app.focus && strcmp(px_region_label(app.focus),
                                       expect[i]) == 0);
        }
        assert(app.kb_routed_begins == 0);   /* Tab never begins a
                                              * process            */
        printf("    five stops in creation order; the process-only\n");
        printf("    slider IS on the ring; the canvas is not\n\n");
    }

    /* ---- 12. arrow TAP on the focused slider -------------------- */
    printf("[12] Tab back to the slider, one arrow TAP (right)...\n");
    {
        /* swatch -> chip-red -> chip-green -> chip-blue -> slider */
        for (int i = 0; i < 4; i++) route_key_down(&app, '\t');
        assert(strcmp(px_region_label(app.focus), APP_L_BRIGHTNESS) == 0);

        int writes0 = app.estimate_writes;
        (void)writes0;  /* Release: the assert below this baseline compiles away (NDEBUG) */
        route_key_down(&app, PX_KEY_RIGHT);
        route_key_up(&app, PX_KEY_RIGHT);
        assert(px_estimate_value(app.brightness) == 75.0);  /* 70 + 5 */
        assert(app.estimate_writes - writes0 == 1);         /* one
                                                micro-process, one
                                                write             */
        assert(app.kb_routed_begins == 1);
        printf("    70 -> 75: one micro-process (down + up), one\n");
        printf("    step (+5), ONE estimate write — ARIA-style\n");
        printf("    discrete stepping on the process machinery\n\n");
    }

    /* ---- 13. arrow HOLD with OS repeats ------------------------- */
    printf("[13] arrow HOLD: press + 2 repeats + release...\n");
    {
        int writes0  = app.estimate_writes;
        (void)writes0;  /* Release: the assert below this baseline compiles away (NDEBUG) */
        int reads0   = app.live_preview_reads;
        route_key_down(&app, PX_KEY_UP);
        (void)slider_preview(&app);          /* 75 + 5  = 80 */
        route_key_down(&app, PX_KEY_UP);     /* the OS repeat */
        (void)slider_preview(&app);          /* 75 + 10 = 85 */
        route_key_down(&app, PX_KEY_UP);
        (void)slider_preview(&app);          /* 75 + 15 = 90 */
        app.live_preview_reads += 3;
        assert(app.estimate_writes == writes0);   /* preview is
                                                    * derived: zero
                                                    * writes        */
        route_key_up(&app, PX_KEY_UP);
        assert(px_interaction_phase(app.slider_drag) == PX_INT_COMMITTED);
        assert(px_interaction_stored(app.slider_drag) == 4);
        assert(px_estimate_value(app.brightness) == 90.0);
        assert(app.estimate_writes - writes0 == 1);
        printf("    75 -> 90: three steps (press + 2 repeats), live\n");
        printf("    preview derived DURING the hold (%d reads, 0\n",
               app.live_preview_reads - reads0);
        printf("    writes), ONE write at the key-up commit\n\n");
    }

    /* ---- 14. the other direction -------------------------------- */
    printf("[14] one DOWN tap (the other direction)...\n");
    {
        route_key_down(&app, PX_KEY_DOWN);
        route_key_up(&app, PX_KEY_DOWN);
        assert(px_estimate_value(app.brightness) == 85.0);
        printf("    90 -> 85: the direction is app semantics (this\n");
        printf("    app reads UP/RIGHT = increase, the ARIA\n");
        printf("    convention) — the payload carried the key\n\n");
    }

    /* ---- 15. clamping at the top -------------------------------- */
    printf("[15] a 5-step UP hold clamps at 100...\n");
    {
        for (int i = 0; i < 5; i++) route_key_down(&app, PX_KEY_UP);
        route_key_up(&app, PX_KEY_UP);
        assert(px_estimate_value(app.brightness) == 100.0);  /* 85+25,
                                                clamped from 110 */
        printf("    85 + 25 -> 100 (clamped): the clamp is the app's\n");
        printf("    own slider semantics, like the direction\n\n");
    }

    /* ---- 16. cross-channel takeover ------------------------------ */
    printf("[16] a keyboard hold interrupted by a pointer drag...\n");
    {
        route_key_down(&app, PX_KEY_UP);
        assert(app.kb_active == app.slider_drag);
        /* A pointer press on the SAME region: the keyboard's hold
         * is cancelled, the pointer drag routes normally. */
        int cancels0 = app.kb_cancels;
        (void)cancels0;  /* Release: the assert below this baseline compiles away (NDEBUG) */
        script_drag(&app, 30, 56, 220, 56, 10, 1);
        assert(px_interaction_phase(app.slider_drag) == PX_INT_COMMITTED);
        assert(app.kb_active == NULL);
        /* The rearm (reset + begin) clears the cancel reason, so the
         * evidence is the phase-hook counter: the keyboard's hold
         * ended in exactly one CANCELLED before the pointer's begin
         * (i8 pins the reason itself on a non-rearmed process). */
        assert(app.kb_cancels == cancels0 + 1);
        assert(px_estimate_value(app.brightness) == 70.0);  /* pointer
                                              semantics: x -> value */
        printf("    the keyboard's hold was cancelled (\"superseded\n");
        printf("    by a pointer press\"), the pointer drag took the\n");
        printf("    SAME process object and committed by its own\n");
        printf("    semantics: 100 -> 70 — one control, two channels,\n");
        printf("    one graph, the router arbitrates\n\n");
    }

    /* ---- 17. the key-class separation ---------------------------- */
    printf("[17] Enter on the swatch (Tab'd); an arrow on it...\n");
    {
        /* slider -> swatch (one stop; creation order). */
        route_key_down(&app, '\t');
        assert(strcmp(px_region_label(app.focus), APP_L_SWATCH) == 0);

        /* Enter compiles the CLOSURE — the key-class separation. */
        double sel0 = px_estimate_value(app.sel_color);
        (void)sel0;  /* Release: the assert below this baseline compiles away (NDEBUG) */
        int raw_keys0 = app.kb_raw_keys;
        (void)raw_keys0;  /* Release: the assert below this baseline compiles away (NDEBUG) */
        route_key_down(&app, '\r');
        assert(px_estimate_value(app.sel_color) == 0.0);   /* red, the
                                              swatch's select      */
        assert(px_estimate_value(app.sel_color) != sel0 || sel0 == 0.0);
        printf("    Enter -> select fired (the closure compiled);\n");

        /* An ARROW on the closure-only swatch compiles to nothing:
         * the counted no-op — the fallback, not the path. */
        route_key_down(&app, PX_KEY_UP);
        assert(app.kb_raw_keys == raw_keys0 + 1);
        assert(app.kb_active == NULL);   /* no process began */
        assert(px_estimate_value(app.brightness) == 70.0);  /* untouched */
        printf("    an arrow on the closure-only swatch compiled\n");
        printf("    to nothing: the counted no-op (the raw-key\n");
        printf("    fallback, exercised once and honestly counted)\n\n");
    }

    /* ---- evidence summary ---------------------------------------- */
    printf("Final state: sel=%s brightness=%.0f dots=%d\n",
           chip_names[(int)px_estimate_value(app.sel_color)],
           px_estimate_value(app.brightness),
           (int)px_estimate_value(app.n_dots));
    printf("Semantic estimate writes (whole session): %d\n",
           app.estimate_writes);
    printf("Hand-wired begins (px_interaction_* outside the router): 0\n");
    printf("Begins compiled through the graph (pointer): %d\n", app.routed_begins);
    printf("Begins compiled through the focus (keyboard): %d\n", app.kb_routed_begins);
    printf("Raw-coordinate handlers defined: 0 (on_click == NULL)\n");
    printf("Unresolved presses (no-op path): %d\n", app.raw_clicks);
    printf("Unresolved keys (the swatch arrow, counted): %d\n", app.kb_raw_keys);
    assert(app.raw_begins == 0);

    printf("\n=== Line 2 + ADR-0034 evidence complete ===\n");
    printf("ADR-0017/0018 joint obligation (L15b) + ADR-0021 CAVEATS\n");
    printf("keyboard half (ADR-0034) — what this app shows:\n");
    printf("  1. Drags AND arrow adjustments route through the afford\n");
    printf("     graph: 5 regions, 2 processes, 1 closure, ONE routing\n");
    printf("     rule, 0 region branches, 0 hand-wired begins\n");
    printf("  2. One control, two channels: the SAME slider_drag process\n");
    printf("     serves pointer drags and arrow holds (the cross-\n");
    printf("     channel takeover is the router's, not the app's)\n");
    printf("  3. The widened ring: the process-only slider is a Tab stop\n");
    printf("     (keyboard + screen-reader reach it); the afford-\n");
    printf("     nothing canvas is absent\n");
    printf("  4. The key-class separation: Enter activates, arrows\n");
    printf("     adjust — no measure needed on a channel whose key\n");
    printf("     classes are disjoint before the press\n");
    printf("  5. The one-write discipline holds on both channels: the\n");
    printf("     tap (+5) and the 3-repeat hold (+15) each committed\n");
    printf("     ONE estimate write (see steps 12-15)\n");

    /* ---- cleanup ------------------------------------------------- */
    px_interaction_free(app.chip_drag);
    px_interaction_free(app.slider_drag);
    px_closure_free(app.select);
    for (int i = 0; i < 3; i++) px_region_free(app.chip[i]);
    px_region_free(app.slider);
    px_region_free(app.canvas);
    px_region_free(app.swatch);
    px_estimate_free(app.sel_color);
    px_estimate_free(app.brightness);
    px_estimate_free(app.n_dots);
    px_graph_free(app.graph);
    return 0;
}
