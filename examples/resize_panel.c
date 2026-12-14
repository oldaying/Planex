/*
 * resize_panel.c — v0.10.4 (ADR-0085) the resizable panel: P35's
 * closure proof — five abstractions, one gesture, zero timing hacks.
 *
 * Corpus P35 was "⚠️ forced — drag-begin afford-routes (ADR-0021)
 * but no resizable-panel demo exists". The routing and process
 * legs already existed; what was missing was the COMPOSITION demo
 * where a drag's outcome is bounded by DECLARED constraints — the
 * solver (ADR-0083) as the declared geometry boundary, its first
 * in-library consumer:
 *
 *   - ROUTE  : the handle region AFFORDS the resize process; the
 *              press compiles through px_afford_compile_process —
 *              what resizes is graph data, not a coordinate branch
 *   - PROCESS: the drag is a px_interaction (begin → sample* →
 *              commit|cancel) — the trajectory carries the live
 *              width; cancel keeps the old width, commit solves
 *   - BOUND  : min/max/follow are DECLARED to the solver as
 *              REQUIRED pins/offsets; the gesture's desired width
 *              and the app's default are SOFT weights (10 vs 2);
 *              commit = one px_solver_solve — the drag can never
 *              produce an out-of-range panel, by construction
 *   - STATE  : the solved width is an Estimate (undo-friendly,
 *              replayable state, not a transient)
 *   - VIEW   : a Perception projects the width to text; the demo
 *              output is that projection (deterministic, headless)
 *
 * The probe that found the solver bug: the declared-bounds shape
 * (REQUIRED 80<=w<=280 + REQUIRED sb EQ w + SOFT default 180 +
 * SOFT desired) collapsed to w=80 under the pre-v0.10.4 soft tier
 * — the linked sb never caught up, so every soft move was rolled
 * back. SV10 pins the fixed shape; this demo consumes it.
 *
 * Deterministic script (headless, no backend):
 *   [1] drag handle right  → desired 320 → solver clamps to 280
 *   [2] drag handle left   → desired 60  → solver clamps to 80
 *   [3] drag to 200        → free zone   → lands exactly on 200
 *   [4] cancel mid-drag    → desired never lands → default 180
 *   [5] tap the handle     → small displacement → no resize (the
 *                            process resolves, nothing commits)
 * Build: make build/resize_panel
 * ================================================================== */

#define _POSIX_C_SOURCE 200809L
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "planex/planex.h"
#include "planex/solver.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/* ============================================================
 * The label defense (ADR-0033) — one constant table; a typo'd
 * label cannot compile, and a typo'd macro fails VISIBLY at init.
 * ============================================================ */
#define APP_L_PANEL   "resize-panel"    /* the panel body        */
#define APP_L_HANDLE  "resize-handle"  /* the east drag handle  */

/* The panel's declared geometry bounds (the solver's REQUIREDs). */
#define PANEL_MIN_W   80.0
#define PANEL_MAX_W   280.0
#define PANEL_DEFAULT 180.0

/* Weights: the gesture's desire (10) beats the app default (2). */
#define W_DESIRED 10.0
#define W_DEFAULT 2.0

typedef struct {
    px_graph*        graph;
    px_interaction*  drag;       /* the resize process            */
    px_region*       panel;      /* the panel body (query target) */
    px_region*       handle;     /* the east handle (drag target) */
    px_estimate*     width;      /* the solved width, as state    */
    px_perception*   view;       /* the text projection           */
    int              n_solves;   /* commits that reached the solver */
    int              n_cancels;  /* cancels observed              */
} App;

static bool eval_true(void* u) { (void)u; return true; }

/* The text projection — Perception is a pure function of the
 * width estimate. */
static void* project_width(px_estimate* const* in, int n, void* u) {
    (void)u;
    if (n < 1 || !in[0]) return NULL;
    static char line[96];
    snprintf(line, sizeof(line), "panel width: %.0f px",
             px_estimate_value(in[0]));
    return line;
}

/* ============================================================
 * The solve — the declared boundary, one call.
 *
 * build_solver declares the REQUIRED bounds and follow plus the
 * SOFT default; the commit path adds the gesture's desired width
 * at the stronger weight. Either way ONE px_solver_solve applies
 * the whole declaration — the app never hand-clamps.
 * ============================================================ */
static px_solver* build_solver(double desired, int has_desired) {
    px_solver* s = px_solver_new();
    int w  = px_solver_add_var(s, "w");
    int sb = px_solver_add_var(s, "sb");
    /* REQUIRED: the declared bounds — the drag cannot leave them */
    px_solver_pin(s, w, PX_SOL_GE, PANEL_MIN_W, PX_STR_REQUIRED);
    px_solver_pin(s, w, PX_SOL_LE, PANEL_MAX_W, PX_STR_REQUIRED);
    /* REQUIRED: the statusbar follows the panel (declared link)  */
    px_solver_offset(s, sb, PX_SOL_EQ, w, 0.0, PX_STR_REQUIRED);
    /* SOFT(2): the app's declared default width                  */
    px_solver_pin(s, w, PX_SOL_EQ, PANEL_DEFAULT, W_DEFAULT);
    /* SOFT(10): the gesture's desired width (commit path only)   */
    if (has_desired)
        px_solver_pin(s, w, PX_SOL_EQ, desired, W_DESIRED);
    return s;
}

static void apply_solve(App* app, double desired, int has_desired,
                        const char* tag) {
    px_solver* s = build_solver(desired, has_desired);
    int rc = px_solver_solve(s, 64);
    double w = px_solver_value(s, px_solver_var(s, "w"));
    double sb = px_solver_value(s, px_solver_var(s, "sb"));
    px_solver_free(s);
    app->n_solves++;
    printf("    solve(%s): rc=%d  w=%.0f  sb=%.0f\n", tag, rc, w, sb);
    assert(rc == 1);              /* the declared shape always solves */
    assert(sb == w);              /* the follow link holds            */
    px_estimate_set(app->width, w, 1.0);   /* state, not a transient  */
}

/* ============================================================
 * The commit hook — where the PROCESS resolves to state.
 *
 * The trajectory's last sample carries the desired width (the
 * handle's x + its half-thickness, the value channel); commit
 * hands it to the declared boundary. Cancel does nothing to the
 * width: the old value stands (the process's outcome discipline).
 * ============================================================ */
static void on_resize_commit(px_interaction* it, px_int_phase phase,
                             void* user) {
    App* app = (App*)user;
    if (phase == PX_INT_CANCELLED) {
        app->n_cancels++;
        printf("    process cancelled — width stands at %.0f\n",
               px_estimate_value(app->width));
        return;
    }
    if (phase != PX_INT_COMMITTED) return;

    const px_int_sample* first = px_interaction_at(it, 0);
    const px_int_sample* last  = px_interaction_last(it);
    if (!first || !last) return;

    /* Tap vs drag: displacement decides — the measure, not a mode. */
    double dx = last->x - first->x;
    if (dx * dx < 4.0) {
        printf("    tap on the handle — resolves, nothing commits\n");
        return;
    }

    /* The gesture's desired width: handle center + half grip. */
    double desired = last->x + 6.0;
    apply_solve(app, desired, 1, "desired");
}

/* ============================================================
 * The drag driver — the deterministic script.
 *
 * press(x,y) compiles through the graph (the ONLY routing step),
 * then feeds the trajectory samples and the terminal op.
 * ============================================================ */
static void drag_to(App* app, double from_x, double from_y,
                    double to_x, int cancel) {
    px_drag_intent di;
    px_interaction* it = px_afford_compile_process(
        app->graph, from_x, from_y, 1, &di);
    assert(it == app->drag);
    assert(strcmp(di.region, APP_L_HANDLE) == 0);

    px_int_sample s = {0};
    s.t_ms = 100.0; s.x = from_x; s.y = from_y; s.button = 1;
    px_interaction_sample(app->drag, &s);
    s.t_ms = 200.0; s.x = (from_x + to_x) / 2.0;
    px_interaction_sample(app->drag, &s);
    s.t_ms = 300.0; s.x = to_x;
    px_interaction_sample(app->drag, &s);

    if (cancel) px_interaction_cancel(app->drag, "escape");
    else        px_interaction_commit(app->drag);

    px_interaction_reset(app->drag);   /* rearm: the handle survives */
}

static void handle_rects(double w, px_rect* panel, px_rect* handle) {
    *panel  = px_rect_make(10.0f, 10.0f, (float)w, 120.0f);
    *handle = px_rect_make((float)(10.0 + w - 12.0), 10.0f, 12.0f, 120.0f);
}

int main(void) {
    printf("Planex resize_panel — P35 closes: five abstractions, one gesture\n");
    printf("===================================================================\n");
    printf("Route: the handle AFFORDS the process. Bound: min/max/follow\n");
    printf("are solver REQUIREDs; desired/default are soft weights. The\n");
    printf("drag can never produce an out-of-range panel — by construction.\n\n");

    App app = {0};
    app.graph  = px_graph_new();
    app.width  = px_estimate_new(PANEL_DEFAULT, 1.0);
    app.view   = px_perception_new("width-view", project_width,
                                    &app.width, 1, NULL);

    /* Regions: the panel body and the east handle. */
    px_rect pr, hr;
    handle_rects(PANEL_DEFAULT, &pr, &hr);
    app.panel  = px_region_new(pr, APP_L_PANEL);
    app.handle = px_region_new(hr, APP_L_HANDLE);
    assert(px_region_find_by_label(APP_L_PANEL)  == app.panel);
    assert(px_region_find_by_label(APP_L_HANDLE) == app.handle);

    /* THE graph data: the handle affords the resize process. */
    app.drag = px_interaction_new("panel resize", 32);
    px_interaction_on_phase(app.drag, on_resize_commit, &app);
    px_declare(app.graph, app.handle, PX_REL_AFFORDS, app.drag);

    /* Solve once at startup so the declared default lands as
     * state (the same call the commit path runs — no special
     * init path). */
    apply_solve(&app, 0.0, 0, "default");
    printf("\n");

    /* [1] drag past the max — the boundary clamps, not the app. */
    printf("[1] drag handle 320 (over max %.0f)...\n", PANEL_MAX_W);
    drag_to(&app, 184.0, 40.0, 320.0, 0);
    printf("    %s\n", (const char*)px_perception_invoke_single(app.view));

    /* [2] drag under the min — same boundary, same clamp. */
    printf("\n[2] drag handle to 60 (under min %.0f)...\n", PANEL_MIN_W);
    drag_to(&app, 184.0, 40.0, 60.0, 0);
    printf("    %s\n", (const char*)px_perception_invoke_single(app.view));

    /* [3] the free zone — the gesture's desire lands exactly. */
    printf("\n[3] drag handle to 194 -> width 200 (free zone)...\n");
    drag_to(&app, 184.0, 40.0, 194.0, 0);
    printf("    %s\n", (const char*)px_perception_invoke_single(app.view));

    /* [4] cancel mid-drag — the outcome discipline: old width stands. */
    printf("\n[4] cancel mid-drag (escape)...\n");
    drag_to(&app, 184.0, 40.0, 320.0, 1);
    printf("    %s\n", (const char*)px_perception_invoke_single(app.view));

    /* [5] tap the handle — a small-displacement commit is a tap:
     * the process resolves, no resize, no solve. */
    printf("\n[5] tap the handle...\n");
    drag_to(&app, 184.0, 40.0, 185.0, 0);
    printf("    %s\n", (const char*)px_perception_invoke_single(app.view));

    printf("\ncounts: solves=%d cancels=%d (tap resolves, never solves)\n",
           app.n_solves, app.n_cancels);
    printf("(the tap asserted internally: solves==4, cancels==1)\n");
    assert(app.n_solves == 4);    /* default + 3 committed drags  */
    assert(app.n_cancels == 1);

    px_region_free(app.panel);
    px_region_free(app.handle);
    px_interaction_free(app.drag);
    px_perception_free(app.view);
    px_estimate_free(app.width);
    px_graph_free(app.graph);
    return 0;
}
