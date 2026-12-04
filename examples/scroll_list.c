/*
 * scroll_list.c — the wheel form: adjustment intent compilation
 * (ADR-0031) + the label defense (ADR-0033) + position-as-state
 * (P38/P34's root cause, demonstrated)
 *
 * L16/ADR-0022's census named the wheel "the standing raw-only
 * debt": the one desktop event class with no compile form —
 * wheel intents were unserializable, unreplayable, unaudited,
 * and scroll position stayed a transient (P34/P38 forced).
 *
 * This demo closes the debt on all three sides:
 *
 *   - the ROUTE side: the wheel COMPILES against the graph
 *     (px_afford_compile_wheel) — (region, ticks, modifiers) is a
 *     VALUE, routed by the same decision px_app_run runs
 *   - the STATE side: the scroll offset is an ESTIMATE — the
 *     rows render DERIVED from it (position-as-state, not a
 *     per-frame transient)
 *   - the DEFENSE side: the app's labels are a constant table
 *     (APP_L_*), resolved once at setup through
 *     px_region_find_by_label — a typo cannot compile, and a
 *     typo'd macro against the declaration fails VISIBLY at
 *     init instead of silently at click time
 *
 * The bubbling asymmetry, demonstrated live: a press on the
 * clickable row compiles THE ROW (you press the item you see);
 * a wheel over the SAME row bubbles DOWN to the list container
 * (an adjustment belongs to the scrollable container).
 *
 * Build (or: make build/scroll_list):
 *   cc -std=c17 -I include examples/scroll_list.c \
 *      src/relation.c src/estimate.c src/closure.c src/hit.c \
 *      src/interaction.c src/undo.c src/perception.c src/feedback.c \
 *      src/fb.c src/font.c src/a11y.c src/layout.c src/actor.c \
 *      src/breakdown.c src/app.c src/headless.c -lm -o build/scroll_list
 * ================================================================== */

#define _POSIX_C_SOURCE 200809L
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "planex/planex.h"
#include "planex/fb.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>

/* ============================================================
 * The label defense (ADR-0033) — the compile-time half
 *
 * ONE constant table: the declarations below and every
 * comparison in the intent handlers share these macros, so a
 * typo'd label cannot compile (undeclared identifier). Paired
 * with px_region_find_by_label at setup, the remaining
 * failure mode (a typo'd macro vs the declaration string)
 * fails VISIBLY at init — the silent-at-click-time failure mode
 * is structurally gone.
 * ============================================================ */
#define APP_L_LIST  "palette-list"   /* the scrollable container  */
#define APP_L_ROW   "palette-row"    /* a clickable row (on top)   */
#define APP_L_FEED  "endless-feed"   /* the infinite scroll region */
#define APP_L_CLEAR "clear"          /* the button                 */

#define LIST_ROWS   8     /* visible rows in the list window */
#define FEED_ROWS   5     /* visible rows in the feed window */

/* ============================================================
 * The app state — scroll position IS state (the P38 retire)
 *
 * The offset is an Estimate, not a per-frame transient: the
 * rows render DERIVED from it (px_estimate_value drives what is
 * visible), perception auto-fires when it changes, and the
 * wheel hook is the ONLY writer.
 * ============================================================ */
typedef struct {
    px_estimate* offset;   /* list scroll offset (items)     */
    px_estimate* feed_pos; /* feed scroll position (items)    */
    int  intent_hits;
    int  raw_hits;
} App;

/* The semantic hook: the compile step translated WHERE (the
 * region, the ticks); the hook decides WHAT the ticks mean
 * (unit conversion — items per tick — is app semantics).
 *
 * Dispatch on the TARGET IDENTITY (the compile already
 * resolved WHICH estimate); the embedded label stays in the
 * value for audit and replay — both halves of the value
 * contract in one handler. */
static bool on_wheel_intent(const px_wheel_intent* wi, px_estimate* target,
                            void* user) {
    App* app = (App*)user;
    app->intent_hits++;

    if (target == app->offset) {
        /* the finite palette: clamped to its 12 items */
        double v = px_estimate_value(app->offset) - (double)wi->delta;
        if (v < 0.0) v = 0.0;
        if (v > 32.0) v = 32.0; /* 40 items - 8 visible rows */
        px_estimate_set(app->offset, v, 1.0);
        return true;
    }
    if (target == app->feed_pos) {
        /* the endless feed: UNBOUNDED upward — infinite scroll
         * is position-as-state with no upper clamp (P34). */
        double v = px_estimate_value(app->feed_pos) - (double)wi->delta;
        if (v < 0.0) v = 0.0;
        px_estimate_set(app->feed_pos, v, 1.0);
        return true;
    }
    /* Unnamed target: not ours — raw fallback keeps the graph
     * honest (the app stays sovereign over the undeclared). */
    return false;
}

/* The raw fallback — ADR-0022's doctrine in action: the graph
 * answers what it knows about DECLARED regions; everything
 * else stays the app's. */
static bool on_raw_wheel(int x, int y, int dy, void* user) {
    App* app = (App*)user;
    (void)x; (void)y; (void)dy;
    app->raw_hits++;
    return true;
}

/* A closure act for the row (a press on the row selects it —
 * the press form, for the bubbling contrast). The action's
 * label comparison uses the constant table: the same macro
 * the declaration used, so a typo cannot compile (ADR-0033). */
static bool g_row_selected = false;
static void on_row_select(px_intent i, void* u) {
    const px_pointer_intent* pi = (const px_pointer_intent*)i.payload;
    (void)u;
    if (strcmp(pi->region, APP_L_ROW) == 0) {
        g_row_selected = true;
    }
}
static bool eval_true(void* u) { (void)u; return true; }

/* Render a list window's rows — DERIVED from the offset
 * estimate. The visible row k shows item #(offset + k):
 * position-as-state means the render READS the state, never
 * tracks it per event. (Printed to stdout: the derived content
 * is the demo; the pixel canvas below is the hints' stage.) */
static void print_window(px_estimate* pos, int rows,
                         const char* prefix, bool endless) {
    double off = px_estimate_value(pos);
    printf("      |");
    for (int k = 0; k < rows; k++) {
        int idx = (int)off + k;
        if (!endless && idx >= 40) {   /* finite: 40 items */
            printf(" ..  |");
            continue;
        }
        printf(" %-4d|", idx);
    }
    printf("  (%s, offset %.0f)\n", prefix, off);
}

int main(void) {
    printf("Planex scroll_list — the wheel form (ADR-0031) + label defense (ADR-0033)\n");
    printf("==============================================================================\n");
    printf("Validates: the wheel COMPILES against the graph; scroll position IS\n");
    printf("           state; the label table makes typos impossible.\n\n");

    px_graph* g = px_graph_new();
    App app;
    app.offset     = px_estimate_new(0.0, 1.0);
    app.feed_pos   = px_estimate_new(0.0, 1.0);
    app.intent_hits = 0;
    app.raw_hits    = 0;

    /* ---- the geometry: a list (with a clickable row on top),
     * an endless feed, and a button on a status strip -------- */
    px_region* list = px_region_new((px_rect){ 1, 1, 24, 17 }, APP_L_LIST);
    px_region* row  = px_region_new((px_rect){ 2, 2, 22, 2 },  APP_L_ROW);
    px_region* feed = px_region_new((px_rect){ 27, 1, 22, 11 }, APP_L_FEED);
    px_region* clear = px_region_new((px_rect){ 27, 13, 8, 3 }, APP_L_CLEAR);

    px_closure* select_row = px_closure_new_with_graph(
        "select-row", PX_INTENT_REQUEST, on_row_select, eval_true,
        NULL, g);

    /* ONE relation, THREE forms (the target's kind selects it):
     * closures compile presses, the offset estimate compiles
     * wheels. The row is pressable; the LIST around it is
     * scrollable — both from the same vocabulary. */
    px_declare(g, row,   PX_REL_AFFORDS, select_row);   /* press form  */
    px_declare(g, list,  PX_REL_AFFORDS, app.offset);   /* wheel form  */
    px_declare(g, feed,  PX_REL_AFFORDS, app.feed_pos); /* wheel form  */
    /* clear: no edge — a label, not a control (hint-free) */

    /* ============ 1. Setup: the label defense, live ============ */
    printf("[1] setup — the label table resolves at init:\n");
    assert(px_region_find_by_label(APP_L_LIST)  == list);
    assert(px_region_find_by_label(APP_L_ROW)   == row);
    assert(px_region_find_by_label(APP_L_FEED)  == feed);
    assert(px_region_find_by_label(APP_L_CLEAR) == clear);
    printf("    APP_L_LIST/ROW/FEED/CLEAR all resolve (visible now,\n");
    printf("    not silently at click time). The typo case answers\n");
    printf("    NULL at setup: '%s' -> %s\n", "palette-lst",
           px_region_find_by_label("palette-lst") ? "found" : "NULL (visible failure)");
    assert(px_region_find_by_label("palette-lst") == NULL);

    /* ============ 2. The wheel compiles (the route) ============ */
    printf("\n[2] the wheel route — px_afford_compile_wheel, the exact\n");
    printf("    decision px_app_run runs on PX_EV_WHEEL:\n\n");

    /* The decision, verbatim from src/app.c's PX_EV_WHEEL case. */
#define APP_WHEEL_ROUTE(g_, x_, y_, dy_, mods_)                        \
    do {                                                                \
        px_wheel_intent _wi;                                            \
        px_estimate* _t = px_afford_compile_wheel(                      \
            (g_), (x_), (y_), (dy_), (mods_), &_wi);                   \
        if (_t) {                                                       \
            if (on_wheel_intent(&_wi, _t, &app)) { /* changed */ }      \
            break;                                                      \
        }                                                               \
        on_raw_wheel((int)(x_), (int)(y_), (dy_), &app);               \
    } while (0)

    /* 2a: a wheel over the LIST body -> the compiled path. */
    APP_WHEEL_ROUTE(g, 12.0, 10.0, -3, 0);
    printf("    wheel -3 over the list body -> compiled (region '%s')\n",
           APP_L_LIST);
    printf("    offset: 0 -> %.0f (3 items up)\n",
           px_estimate_value(app.offset));
    assert(app.intent_hits == 1 && app.raw_hits == 0);
    assert(px_estimate_value(app.offset) == 3.0);

    /* 2b: the bubbling asymmetry — a wheel over the CLICKABLE
     * ROW bubbles DOWN to the list container; a press on the
     * same row compiles the row. */
    APP_WHEEL_ROUTE(g, 12.0, 3.0, -2, 0);
    printf("    wheel -2 over the clickable row -> bubbles to '%s'\n"
           "    (an adjustment belongs to the container)\n", APP_L_LIST);
    printf("    offset: 3 -> %.0f; raw fallback hits: %d\n",
           px_estimate_value(app.offset), app.raw_hits);
    assert(app.intent_hits == 2 && app.raw_hits == 0);
    assert(px_estimate_value(app.offset) == 5.0);

    px_pointer_intent pi;
    px_closure* pressed = px_afford_compile(g, 12.0, 3.0, 1, &pi);
    printf("    press at the SAME spot -> compiles the row ('%s'):\n"
           "    you press the item you see; you scroll what contains it\n",
           pi.region);
    assert(pressed == select_row && strcmp(pi.region, APP_L_ROW) == 0);

    /* 2c: a wheel over the EMPTY strip -> the raw fallback
     * (the app stays sovereign over the undeclared). */
    APP_WHEEL_ROUTE(g, 50.0, 14.0, 4, 0);
    printf("    wheel +4 over the empty strip -> RAW fallback (hits: %d)\n",
           app.raw_hits);
    assert(app.intent_hits == 2 && app.raw_hits == 1);

    /* 2d: modifiers ride the value — the app reads them, the
     * compile never interprets them. */
    px_wheel_intent wi;
    px_estimate* t = px_afford_compile_wheel(g, 30.0, 5.0, -1,
                                             PX_MOD_CTRL, &wi);
    assert(t == app.feed_pos);
    printf("    Ctrl+wheel over the feed -> intent carries mods (0x%x),\n"
           "    the compile passes them through untranslated\n",
           wi.modifiers);
    assert(wi.modifiers == PX_MOD_CTRL && wi.delta == -1);
    assert(strcmp(wi.region, APP_L_FEED) == 0);

    /* === 3. Position-as-state: the render reads the offset == */
    printf("\n[3] position-as-state — rows DERIVED from the estimate:\n\n");
    APP_WHEEL_ROUTE(g, 12.0, 10.0, -40, 0);   /* clamps to the last page */
    double off = px_estimate_value(app.offset);
    printf("    wheel -40 (clamped) -> offset %.0f; the render READS it:\n\n", off);
    assert(off == 32.0);

    print_window(app.offset, LIST_ROWS, "item", false);
    print_window(app.feed_pos, FEED_ROWS, "feed", true);

    /* ============ 4. The endless feed (P34) ============ */
    printf("\n[4] the endless feed — infinite scroll is the same\n");
    printf("    mechanism, unclamped:\n");
    for (int i = 0; i < 4; i++) {
        APP_WHEEL_ROUTE(g, 30.0, 5.0, -25, 0);
    }
    printf("    4 x wheel -25 -> feed position %.0f (no upper clamp —\n"
           "    the rows are derived, the window is unbounded)\n",
           px_estimate_value(app.feed_pos));
    assert(px_estimate_value(app.feed_pos) == 100.0);

    /* ====== 5. The third projection: hints show the wheel ====== */
    printf("\n[5] the third projection — where can I act:\n");
    px_fb* fb = px_fb_new(52, 20);
    px_fb_clear(fb, PX_BG);
    int hinted = px_afford_draw_hints(g, fb, NULL);
    printf("    hinted regions: %d (row=closure color, list+feed=wheel\n"
           "    color — the wheel's channel is visible too now)\n", hinted);
    assert(hinted == 3);   /* row, list, feed */
    px_fb_dump_ascii(fb);

    /* ---- cleanup ---- */
    px_fb_free(fb);
    px_region_free(list);
    px_region_free(row);
    px_region_free(feed);
    px_region_free(clear);
    px_closure_free(select_row);
    px_estimate_free(app.offset);
    px_estimate_free(app.feed_pos);
    px_graph_free(g);

    printf("\nWhat this proves (ADR-0031/0033, P34/P38):\n");
    printf("  1. The wheel COMPILES: (region, ticks, mods) is a value —\n");
    printf("     serializable, replayable, auditable; the raw callback is\n");
    printf("     the FALLBACK now, per ADR-0022's retirement conditions\n");
    printf("  2. Scroll position IS state: an Estimate the render reads,\n");
    printf("     not a per-frame transient (P38); the endless feed shows\n");
    printf("     the same mechanism unclamped (P34)\n");
    printf("  3. The label table + find_by_label make silent label typos\n");
    printf("     structurally impossible: compile-time macros, setup-time\n");
    printf("     resolution, visible failure at init\n");
    return 0;
}
