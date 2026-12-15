/*
 * knob.c — v0.10.6 (ADR-0087) the rotary knob: P37's closure
 * proof — the drag process + the app-side angle math the verdict
 * named, both demonstrated.
 *
 * Corpus P37 was "⚠️ forced — Rotary = drag process + app-side
 * angle math — derivable but undemonstrated (ADR-0018)". Every
 * leg already existed at the v0.7 promotion; what was missing was
 * the demo. This is it, in the resize_panel.c shape:
 *
 *   - ROUTE  : the knob disc AFFORDS the turn process; the press
 *              compiles through px_afford_compile_process — what
 *              turns is graph data, not a coordinate branch
 *   - PROCESS: the turn is a px_interaction (begin → sample* →
 *              commit|cancel) — the trajectory carries pointer
 *              positions on the disc
 *   - MATH   : app-side atan2 — the exact math the verdict named,
 *              demonstrated not hidden: angle = atan2(-(y-cy),
 *              x-cx) normalized to [0,360)
 *   - BOUND  : the dial range [0°, 270°] is DECLARED to the
 *              solver as REQUIRED pins; the gesture's desired
 *              angle and the app's default are soft weights
 *              (10 vs 2); commit = one px_solver_solve — the turn
 *              can never leave the dial, by construction
 *   - STATE  : the solved angle is an Estimate (undo-friendly,
 *              replayable state, not a transient)
 *   - VIEW   : a Perception projects the angle to text
 *
 * The knob-specific honest point (part of the named math): the
 * tap test is on the ANGLE delta, not the displacement — near the
 * disc center 1px of travel is a huge angle, and on the rim a
 * long chord can be a small angle. Displacement-based tap tests
 * (resize_panel's dx*dx < 4) are wrong for rotary controls; the
 * demo shows the correct measure.
 *
 * Deterministic script (headless, no backend):
 *   [1] turn 135° → 45°     → lands exactly 45
 *   [2] turn past 270°      → desired 300 clamps to 270
 *   [3] turn down to 10°    → lands exactly 10
 *   [4] cancel mid-turn     → old angle stands
 *   [5] tap (sub-3° jitter) → resolves, nothing commits
 * Build: make build/knob
 * ================================================================== */

#define _POSIX_C_SOURCE 200809L
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "planex/planex.h"
#include "planex/solver.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <assert.h>

/* The label defense (ADR-0033). */
#define APP_L_KNOB  "gain-knob"      /* the rotary disc         */
#define PX_PI 3.14159265358979323846  /* -std=c17 has no M_PI    */

#define CX 100.0                     /* disc center             */
#define CY 100.0
#define R   40.0                     /* disc radius             */
#define ANGLE_MIN   0.0              /* declared dial range     */
#define ANGLE_MAX 270.0
#define ANGLE_DEFAULT 135.0
#define W_DEFAULT 2.0                /* soft: the app default   */
#define W_DESIRED 10.0               /* soft: the gesture       */

/* The app-side angle math the verdict named — the whole of it. */
static double angle_of(double x, double y) {
    double a = atan2(-(y - CY), x - CX) * 180.0 / PX_PI;
    if (a < 0.0) a += 360.0;
    return a;                        /* [0, 360) CCW from east  */
}

/* A point on the dial at angle a, at 95% of R — ON the dial face,
 * inside the region rect with margin: region_contains is
 * half-open (x < x+w, y < y+h), and points AT the exact rim land
 * on the rect boundary, where hit-testing is ambiguous. The 95%
 * radius is the honest knob geometry: the user grips the dial
 * face, not its mathematical edge. */
static void rim_point(double a_deg, double* x, double* y) {
    double r  = a_deg * PX_PI / 180.0;
    double rr = R * 0.95;
    *x = CX + rr * cos(r);
    *y = CY - rr * sin(r);
}

typedef struct {
    px_graph*      graph;
    px_region*     knob;
    px_interaction* turn;
    px_estimate*   angle;
    px_perception* view;
    int n_solves, n_cancels;
} App;

/* VIEW: project the angle to text. */
static void* project_angle(px_estimate* const* in, int n, void* u) {
    (void)u;
    if (n < 1 || !in[0]) return NULL;
    static char buf[64];
    snprintf(buf, sizeof buf, "gain knob: %.0f deg",
             px_estimate_value(in[0]));
    return buf;
}

/* ============================================================
 * The solve — the declared dial, one call. Same shape as
 * resize_panel: REQUIRED bounds, SOFT default, SOFT desired.
 * ============================================================ */
static px_solver* build_solver(double desired, int has_desired) {
    px_solver* s = px_solver_new();
    int a = px_solver_add_var(s, "a");
    /* REQUIRED: the declared dial range — a turn cannot leave it */
    px_solver_pin(s, a, PX_SOL_GE, ANGLE_MIN, PX_STR_REQUIRED);
    px_solver_pin(s, a, PX_SOL_LE, ANGLE_MAX, PX_STR_REQUIRED);
    /* SOFT(2): the app's declared default angle                   */
    px_solver_pin(s, a, PX_SOL_EQ, ANGLE_DEFAULT, W_DEFAULT);
    /* SOFT(10): the gesture's desired angle (commit path only)   */
    if (has_desired)
        px_solver_pin(s, a, PX_SOL_EQ, desired, W_DESIRED);
    return s;
}

static void apply_solve(App* app, double desired, int has_desired,
                        const char* tag) {
    px_solver* s = build_solver(desired, has_desired);
    int rc = px_solver_solve(s, 64);
    double a = px_solver_value(s, px_solver_var(s, "a"));
    px_solver_free(s);
    app->n_solves++;
    printf("    solve(%s): rc=%d  angle=%.0f\n", tag, rc, a);
    assert(rc == 1);              /* the declared dial always solves */
    px_estimate_set(app->angle, a, 1.0);   /* state, not a transient */
}

/* ============================================================
 * The commit hook — the PROCESS resolves to state. The tap test
 * is the angle delta (the knob-specific measure), NOT the
 * displacement: near the center 1px is a huge angle.
 * ============================================================ */
static void on_turn_commit(px_interaction* it, px_int_phase phase,
                           void* user) {
    App* app = (App*)user;
    if (phase == PX_INT_CANCELLED) {
        app->n_cancels++;
        printf("    process cancelled — angle stands at %.0f\n",
               px_estimate_value(app->angle));
        return;
    }
    if (phase != PX_INT_COMMITTED) return;

    const px_int_sample* first = px_interaction_at(it, 0);
    const px_int_sample* last  = px_interaction_last(it);
    if (!first || !last) return;

    /* Tap vs turn: the ANGLE delta decides — the rotary measure. */
    double a0 = angle_of(first->x, first->y);
    double a1 = angle_of(last->x,  last->y);
    double da = fabs(a1 - a0);
    if (da > 180.0) da = 360.0 - da;      /* the short way round */
    if (da < 3.0) {
        printf("    tap on the disc (%.1f deg jitter) — resolves, "
               "nothing commits\n", da);
        return;
    }

    apply_solve(app, a1, 1, "desired");
}

/* ============================================================
 * The turn driver — press compiles through the graph (the ONLY
 * routing step), then trajectory samples and the terminal op.
 * ============================================================ */
static void turn_to(App* app, double from_deg, double to_deg,
                    int cancel) {
    double fx, fy, tx, ty, mx, my;
    rim_point(from_deg, &fx, &fy);
    rim_point(to_deg,   &tx, &ty);
    rim_point((from_deg + to_deg) / 2.0, &mx, &my);

    px_drag_intent di;
    px_interaction* it = px_afford_compile_process(
        app->graph, fx, fy, 1, &di);
    assert(it == app->turn);
    assert(strcmp(di.region, APP_L_KNOB) == 0);

    px_int_sample s = {0};
    s.t_ms = 100.0; s.x = fx; s.y = fy; s.button = 1;
    px_interaction_sample(app->turn, &s);
    s.t_ms = 200.0; s.x = mx; s.y = my;
    px_interaction_sample(app->turn, &s);
    s.t_ms = 300.0; s.x = tx; s.y = ty;
    px_interaction_sample(app->turn, &s);

    if (cancel) px_interaction_cancel(app->turn, "escape");
    else        px_interaction_commit(app->turn);

    px_interaction_reset(app->turn);   /* rearm: the disc survives */
}

/* Jitter inside commit's terminal sample: same start, ±0.5 px. */
static void tap_disc(App* app, double at_deg) {
    double fx, fy, tx, ty;
    rim_point(at_deg, &fx, &fy);
    rim_point(at_deg, &tx, &ty);
    tx += 0.5;   /* sub-3° jitter at r=40 (~0.7°) — a tap        */

    px_drag_intent di;
    px_interaction* it = px_afford_compile_process(
        app->graph, fx, fy, 1, &di);
    assert(it == app->turn);

    px_int_sample s = {0};
    s.t_ms = 100.0; s.x = fx; s.y = fy; s.button = 1;
    px_interaction_sample(app->turn, &s);
    s.t_ms = 150.0; s.x = tx; s.y = ty;
    px_interaction_sample(app->turn, &s);
    px_interaction_commit(app->turn);
    px_interaction_reset(app->turn);
}

int main(void) {
    printf("Planex knob — P37 closes: drag process + the named angle math\n");
    printf("====================================================================\n");
    printf("Route: the disc AFFORDS the turn. Math: app-side atan2 (the\n");
    printf("verdict's own words, demonstrated). Bound: the dial [0,270] is\n");
    printf("solver REQUIREDs; the turn can never leave it. Tap test: the\n");
    printf("ANGLE delta, not displacement — the rotary-correct measure.\n\n");

    App app = {0};
    app.graph  = px_graph_new();
    app.angle  = px_estimate_new(ANGLE_DEFAULT, 1.0);
    app.view   = px_perception_new("angle-view", project_angle,
                                    &app.angle, 1, NULL);

    /* The knob disc: an 80x80 rect centered at (CX,CY). */
    app.knob = px_region_new(
        px_rect_make((float)(CX - R), (float)(CY - R),
                     (float)(2 * R), (float)(2 * R)),
        APP_L_KNOB);
    assert(px_region_find_by_label(APP_L_KNOB) == app.knob);

    /* THE graph data: the disc affords the turn process. */
    app.turn = px_interaction_new("gain turn", 32);
    px_interaction_on_phase(app.turn, on_turn_commit, &app);
    px_declare(app.graph, app.knob, PX_REL_AFFORDS, app.turn);

    /* Solve once at startup: the declared default lands as state
     * (the same call the commit path runs — no special init). */
    apply_solve(&app, 0.0, 0, "default");
    printf("\n");

    /* [1] a normal turn: 135° down to 45° — lands exactly. */
    printf("[1] turn 135 -> 45...\n");
    turn_to(&app, 135.0, 45.0, 0);
    printf("    %s\n", (const char*)px_perception_invoke_single(app.view));

    /* [2] past the top stop: desired 300 clamps to 270. */
    printf("\n[2] turn past 270 (desired 300)...\n");
    turn_to(&app, 45.0, 300.0, 0);
    printf("    %s\n", (const char*)px_perception_invoke_single(app.view));

    /* [3] back down to 10° — the low end, still exact. */
    printf("\n[3] turn 270 -> 10...\n");
    turn_to(&app, 270.0, 10.0, 0);
    printf("    %s\n", (const char*)px_perception_invoke_single(app.view));

    /* [4] cancel mid-turn — the outcome discipline: old angle stands. */
    printf("\n[4] cancel mid-turn (escape)...\n");
    turn_to(&app, 10.0, 200.0, 1);
    printf("    %s\n", (const char*)px_perception_invoke_single(app.view));

    /* [5] tap — sub-3° jitter resolves, never commits, never solves. */
    printf("\n[5] tap the disc (0.5 px jitter)...\n");
    tap_disc(&app, 10.0);
    printf("    %s\n", (const char*)px_perception_invoke_single(app.view));

    printf("\ncounts: solves=%d cancels=%d (tap resolves, never solves)\n",
           app.n_solves, app.n_cancels);
    printf("(the tap asserted internally: solves==4, cancels==1)\n");
    assert(app.n_solves == 4);    /* default + 3 committed turns  */
    assert(app.n_cancels == 1);

    px_region_free(app.knob);
    px_interaction_free(app.turn);
    px_perception_free(app.view);
    px_estimate_free(app.angle);
    px_graph_free(app.graph);
    return 0;
}
