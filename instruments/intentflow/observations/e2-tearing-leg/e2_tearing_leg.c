/*
 * e2_tearing_leg.c — the E2 tearing leg: ADR-0035 promotion
 * criterion (a) measured — "the shipping coherence hazard is
 * MEASURED real in a corpus app (an aggregate channel tearing —
 * the E-series residency leg is the natural carrier)."
 *
 * The instrument is a corpus-idiom app on the SHIPPING engine
 * (src/, not conv/): a preset switcher whose one user action —
 * "apply preset k" — updates TWO source estimates as ONE logical
 * move (the chips count and the tools count change together; the
 * corpus's own palette_afford/designer_tools vocabulary).
 *
 * The channels (the hazard's named carriers — "a total's a11y
 * announcement, a status line"):
 *
 *   Channel 1 — the estimate-wired aggregate announcement: a
 *   perception registered over BOTH sources (the v0.5 Phase 2
 *   closed-seam idiom: px_estimate_set auto-invokes the
 *   perceptions that depend on the estimate). On every firing it
 *   reads the pair and "announces" it (records the announced
 *   pair — what an AT user would hear, what a status line would
 *   show).
 *
 *   Channel 2 — the loop-bound render view: a 0-input perception
 *   bound to the px_loop (never auto-invoked — no inputs to
 *   match), fired only by px_loop_step_view_only: the pull-based
 *   render discipline.
 *
 *   The diamond sink — a derived estimate C = chips + tools over
 *   both sources: the classic multi-source recompute counter.
 *
 * The arms (each drives the SAME 500 seeded moves):
 *
 *   ARM push  — the shipping shape: the corpus's natural writing
 *   style, two sequential px_estimate_set per move.
 *
 *   ARM pause — the documented manual discipline (architecture
 *   docs: "px_loop_pause/resume is the MANUAL mitigation — the
 *   discipline exists, the theorem does not"): the same writes
 *   wrapped in px_loop_pause/px_loop_resume, then one view-only
 *   step so the loop-bound channel renders the batch once.
 *
 * The pre-registered structural expectations (self-judging — the
 * binary exits non-zero if the INSTRUMENT is broken):
 *   - channel 1 fires exactly twice per move in BOTH arms
 *   - every firing is classified torn or coherent (partition)
 *   - the derived sink recomputes exactly twice per move in BOTH
 *     arms (the diamond)
 *   - channel 2 fires exactly once per move in the pause arm
 *     (the discipline's own reach, working where it is wired)
 *
 * The MEASURED numbers (not judged, reported — the analyzer
 * adjudicates them from the CSV): torn firings per arm. The
 * registered reading: under the current shipping engine every
 * first-of-pair write exposes a half-applied world to channel 1
 * (torn == moves), and the pause discipline does not change it
 * (the auto-invoke seam is outside the loop's gate). If a future
 * shipping change makes torn < moves, the analyzer fails loudly
 * — either the engine gained a coherence mechanism (update this
 * leg's adjudication) or the instrument drifted.
 *
 * Determinism: seeded xorshift64 (0x9E3779B97F4A7C15 — the E2
 * engineering leg's convention). Load values are integral and
 * strictly changing per move at BOTH endpoints, so every
 * intermediate pair is distinguishable from both coherent
 * endpoints — no coincidence masking, by construction.
 *
 * Output: CSV to stdout, one row per arm (the recomputation
 * rule: the published numbers must be recomputable by anyone,
 * from the raw data alone, without re-running the instrument —
 * scripts/analyze_e2_tearing.sh).
 */
/* nanosleep: px_sleep_ms needs the POSIX feature macro (the
 * tests/test_wheel.c convention) */
#define _POSIX_C_SOURCE 200809L

#include "planex/planex.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- the registered load ------------------------------------- */

#define E2_TEARING_MOVES 500

static unsigned long long e2_rng_state = 0x9E3779B97F4A7C15ULL;
static unsigned long long e2_rng(void) {
    /* xorshift64 — the E2 engineering leg's seeded generator */
    unsigned long long x = e2_rng_state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    e2_rng_state = x;
    return x;
}

/* ---- the app (corpus idiom) ---------------------------------- */

typedef struct {
    px_estimate* chips;
    px_estimate* tools;

    /* channel 1: the estimate-wired aggregate announcement */
    long firings;        /* total channel-1 firings this arm      */
    long torn;           /* firings that read a half-applied pair */
    long coherent;       /* firings that read a coherent pair     */

    /* the current move's endpoints, for classification */
    double a_before, b_before;   /* the pair before the move      */
    double a_after,  b_after;    /* the pair after the move       */

    /* the diamond sink's counter */
    long recomputes;
} E2App;

/* Channel 1: reads BOTH sources on every firing. The announced
 * pair is exactly what a status line would show and an a11y
 * announcement would carry: "N chips, M tools". A firing is TORN
 * iff the pair it read is neither endpoint of the current move —
 * the half-applied world. */
static void* e2_announce(px_estimate* const* inputs, int n, void* user) {
    E2App* app = (E2App*)user;
    (void)n;
    double a = px_estimate_value(inputs[0]);
    double b = px_estimate_value(inputs[1]);

    app->firings++;
    int is_before = (a == app->a_before && b == app->b_before);
    int is_after  = (a == app->a_after  && b == app->b_after);
    if (is_before || is_after) app->coherent++;
    else                       app->torn++;
    return NULL;
}

/* The diamond sink: C = chips + tools. The derive fn runs once
 * per recompute — the counter IS the recompute count. */
static double e2_sum(px_estimate* const* sources, int n, void* user) {
    E2App* app = (E2App*)user;
    app->recomputes++;
    double total = 0;
    for (int i = 0; i < n; i++) total += px_estimate_value(sources[i]);
    return total;
}

/* Channel 2: the loop-bound render view. Zero registered inputs
 * — the auto-invoke can never match it; only px_loop_step fires
 * it. Reads the pair directly (the render pattern). */
static long g_renders = 0;
static void* e2_render(px_estimate* const* inputs, int n, void* user) {
    E2App* app = (E2App*)user;
    (void)inputs; (void)n;
    double a = px_estimate_value(app->chips);
    double b = px_estimate_value(app->tools);
    (void)a; (void)b; /* the render read itself; counted, not stored */
    g_renders++;
    return NULL;
}

static void e2_closure_action(px_intent intent, void* user) {
    (void)intent; (void)user;
    /* The intent side of the loop binding: a no-op action — the
     * moves are driven by the driver below (the measurement's
     * load), and the closure exists so the loop binding is the
     * corpus's own shape (px_loop_new(closure, perception)). */
}

static bool e2_closure_eval(void* user) {
    (void)user;
    return true;
}

/* ---- the arms ------------------------------------------------ */

static void e2_arm(const char* name, int use_pause) {
    E2App app;
    memset(&app, 0, sizeof(app));

    app.chips = px_estimate_new(10, 1.0);
    app.tools = px_estimate_new(4, 1.0);
    if (!app.chips || !app.tools) { fprintf(stderr, "alloc fail\n"); exit(2); }

    /* the diamond sink */
    px_estimate* c_srcs[2] = { app.chips, app.tools };
    px_estimate* total = px_derived_new(e2_sum, &app, c_srcs, 2);
    if (!total) { fprintf(stderr, "derived fail\n"); exit(2); }

    /* channel 1: registered over both sources — auto-invoked */
    px_estimate* a_srcs[2] = { app.chips, app.tools };
    px_perception* announce =
        px_perception_new("status_line", e2_announce, a_srcs, 2, &app);
    if (!announce) { fprintf(stderr, "perception fail\n"); exit(2); }

    /* channel 2: zero inputs, loop-bound only */
    px_perception* render =
        px_perception_new("render_view", e2_render, NULL, 0, &app);
    if (!render) { fprintf(stderr, "perception fail\n"); exit(2); }

    /* the loop binding (the corpus shape) */
    px_closure* closure = px_closure_new(
        "apply_preset", PX_INTENT_REQUEST,
        e2_closure_action, e2_closure_eval, NULL);
    px_loop* loop = px_loop_new(closure, render);
    if (!closure || !loop) { fprintf(stderr, "loop fail\n"); exit(2); }

    /* the initial coherent pair (pre-move endpoints) */
    double a = 10, b = 4;
    app.a_before = a; app.b_before = b;
    app.a_after  = a; app.b_after  = b;

    /* the construction-time recompute (px_derived_new's initial
     * value computation) is setup, not measurement — the counter
     * counts move-driven recomputes from zero */
    app.recomputes = 0;
    app.firings = 0;
    app.torn = 0;
    app.coherent = 0;

    long renders_before = g_renders;

    for (int k = 0; k < E2_TEARING_MOVES; k++) {
        /* the move's new preset: both values strictly change */
        double na, nb;
        do { na = (double)(e2_rng() % 97) + 1; } while (na == a);
        do { nb = (double)(e2_rng() % 89) + 1; } while (nb == b);

        /* register the move's endpoints for classification */
        app.a_before = a;  app.b_before = b;
        app.a_after  = na; app.b_after  = nb;

        if (use_pause) px_loop_pause(loop);

        /* the two writes of ONE logical move, the corpus's
         * natural sequential style */
        px_estimate_set(app.chips, na, 1.0);
        px_estimate_set(app.tools, nb, 1.0);

        if (use_pause) {
            px_loop_resume(loop);
            /* the disciplined channel renders the batch once */
            px_loop_step_view_only(loop);
        }

        a = na; b = nb;
    }

    /* ---- the pre-registered structural checks (instrument
     * integrity — the binary exits non-zero if broken) ---- */
    int fail = 0;
    long expected_firings = 2L * E2_TEARING_MOVES;
    if (app.firings != expected_firings) {
        fprintf(stderr, "INTEGRITY FAIL (%s): channel 1 fired %ld times, expected %ld\n",
                name, app.firings, expected_firings);
        fail = 1;
    }
    if (app.torn + app.coherent != app.firings) {
        fprintf(stderr, "INTEGRITY FAIL (%s): torn %ld + coherent %ld != firings %ld\n",
                name, app.torn, app.coherent, app.firings);
        fail = 1;
    }
    if (app.recomputes != expected_firings) {
        fprintf(stderr, "INTEGRITY FAIL (%s): the diamond recomputed %ld times, expected %ld\n",
                name, app.recomputes, expected_firings);
        fail = 1;
    }
    long renders_this_arm = g_renders - renders_before;
    if (use_pause && renders_this_arm != E2_TEARING_MOVES) {
        fprintf(stderr, "INTEGRITY FAIL (%s): the loop-bound channel rendered %ld times, expected %d\n",
                name, renders_this_arm, E2_TEARING_MOVES);
        fail = 1;
    }
    if (!use_pause && renders_this_arm != 0) {
        fprintf(stderr, "INTEGRITY FAIL (%s): the loop-bound channel rendered %ld times with no stepping, expected 0\n",
                name, renders_this_arm);
        fail = 1;
    }

    /* the CSV row (the analyzer adjudicates from this) */
    printf("%s,%d,%ld,%ld,%ld,%ld,%ld\n",
           name, E2_TEARING_MOVES, app.firings, app.torn,
           app.coherent, app.recomputes, renders_this_arm);

    px_loop_free(loop);
    px_closure_free(closure);
    px_perception_free(render);
    px_perception_free(announce);
    px_estimate_free(total);
    px_estimate_free(app.tools);
    px_estimate_free(app.chips);

    if (fail) exit(1);
}

int main(void) {
    printf("# e2_tearing_leg — ADR-0035 criterion (a): the shipping coherence hazard, measured\n");
    printf("# arm,moves,channel_firings,torn_firings,coherent_firings,derived_recomputes,loop_renders\n");
    e2_arm("push", 0);   /* the shipping shape: sequential writes    */
    e2_arm("pause", 1);  /* the documented manual discipline         */
    printf("# self-judging: structural integrity held for both arms\n");
    return 0;
}
