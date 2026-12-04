/*
 * test_redo.c — redo as the undo graph's reverse stack (ADR-0029)
 *
 * The corpus P20 verdict ("Planex has undo but NOT redo — needs
 * reverse stack") named the missing half of reversibility. This
 * suite verifies the retire:
 *
 *   R1 — undo→redo round trip: state restored twice is the state
 *        in between (the toggle, not a one-way door)
 *
 *   R2 — ping-pong idempotence: undo∘redo = id and redo∘undo = id
 *        across repeated alternations (no drift, no compounding)
 *
 *   R3 — deep chain: 3 undos then 3 redos return to the exact
 *        top state, and counts track both stacks
 *
 *   R4 — linear history: a new action taken after an undo
 *        invalidates the redo branch (the redo stack would
 *        otherwise restore a state the causal record no longer
 *        reaches)
 *
 *   R5 — multi-estimate snapshots: a closure triggering two
 *        Estimates undoes and redoes BOTH entries atomically
 *
 *   R6 — scoped snapshots: an unrelated Estimate is never touched
 *        by either direction (the ADR-0002 discipline held)
 *
 *   R7 — stack hygiene: px_undo_clear clears both stacks;
 *        px_redo_clear clears only the redo half
 *
 *   R8 — lifetime safety: an Estimate freed between the undo and
 *        the redo is dropped (live-filtered), never dereferenced —
 *        the redo path inherits the record path's 2026-10 audit fix
 *
 * Build (or: make test_redo):
 *   cc -std=c17 -I include tests/test_redo.c \
 *      src/relation.c src/estimate.c src/closure.c src/undo.c \
 *      src/perception.c src/feedback.c -lm -o build/test_redo
 */
#define _POSIX_C_SOURCE 200809L
/* Keep assert() alive in Release builds: MSVC Release defines NDEBUG
 * (CMake default flags), which compiles this suite's assertions to
 * no-ops — a vacuous pass. Found on the first real Windows run
 * (C4700 on the out-param copy was the tell). */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "planex/planex.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

static int g_tests_run  = 0;
static int g_tests_pass = 0;

#define TEST(name) do {                                  \
    g_tests_run++;                                       \
    printf("  [TEST] %-44s ", #name);                    \
    test_##name();                                       \
    printf("OK\n");                                      \
    g_tests_pass++;                                      \
} while (0)

/* ============================================================
 * Shared helpers
 * ============================================================ */

static bool eval_true(void* u) { (void)u; return true; }

typedef struct {
    px_estimate* count;
} App1;

static void on_inc(px_intent i, void* u) {
    (void)i;
    App1* a = (App1*)u;
    px_estimate_set(a->count, px_estimate_value(a->count) + 1.0, 1.0);
}

static void on_dec(px_intent i, void* u) {
    (void)i;
    App1* a = (App1*)u;
    px_estimate_set(a->count, px_estimate_value(a->count) - 1.0, 1.0);
}

/* A closure that touches TWO estimates — the multi-entry snapshot
 * shape (R5). */
typedef struct {
    px_estimate* a;
    px_estimate* b;
} App2;

static void on_inc_both(px_intent i, void* u) {
    (void)i;
    App2* t = (App2*)u;
    px_estimate_set(t->a, px_estimate_value(t->a) + 1.0, 1.0);
    px_estimate_set(t->b, px_estimate_value(t->b) + 1.0, 1.0);
}

static void fixture_reset(void) {
    px_undo_clear();               /* both stacks, both counts */
    px_undo_set_enabled(true);
}

/* ============================================================
 * R1 — undo→redo round trip
 * ============================================================ */

static void test_r1_undo_redo_round_trip(void) {
    fixture_reset();

    App1 app;
    app.count = px_estimate_new(0, 1.0);
    px_graph* g = px_graph_new();
    px_closure* inc = px_closure_new_with_graph(
        "inc", PX_INTENT_REQUEST, on_inc, eval_true, &app, g);
    px_declare(g, inc, PX_REL_TRIGGERS, app.count);

    px_closure_trigger(inc, NULL, 0);
    px_closure_trigger(inc, NULL, 0);
    px_closure_trigger(inc, NULL, 0);
    assert(px_estimate_value(app.count) == 3.0);

    px_undo();                                   /* 3 -> 2 */
    assert(px_estimate_value(app.count) == 2.0);
    assert(px_redo_count() == 1);

    int restored = px_redo();                    /* 2 -> 3 */
    assert(restored == 1);
    assert(px_estimate_value(app.count) == 3.0); /* the round trip */
    assert(px_redo_count() == 0);

    int empty = px_redo();                       /* nothing left */
    assert(empty == 0);
    assert(px_estimate_value(app.count) == 3.0);

    px_closure_free(inc);
    px_graph_free(g);
    px_estimate_free(app.count);
}

/* ============================================================
 * R2 — ping-pong idempotence (undo∘redo = id, redo∘undo = id)
 * ============================================================ */

static void test_r2_ping_pong_idempotence(void) {
    fixture_reset();

    App1 app;
    app.count = px_estimate_new(5, 1.0);
    px_graph* g = px_graph_new();
    px_closure* dec = px_closure_new_with_graph(
        "dec", PX_INTENT_REQUEST, on_dec, eval_true, &app, g);
    px_declare(g, dec, PX_REL_TRIGGERS, app.count);

    px_closure_trigger(dec, NULL, 0);            /* 5 -> 4 */
    assert(px_estimate_value(app.count) == 4.0);

    /* Alternating undo/redo must land on the same two states
     * forever — no drift, no compounding. */
    for (int i = 0; i < 5; i++) {
        px_undo();
        assert(px_estimate_value(app.count) == 5.0);
        px_redo();
        assert(px_estimate_value(app.count) == 4.0);
    }
    /* And the mirrored alternation. */
    for (int i = 0; i < 5; i++) {
        px_redo();                               /* empty: stays 4 */
        px_undo();                               /* 4 -> 5 */
        assert(px_estimate_value(app.count) == 5.0);
        px_redo();                               /* 5 -> 4 */
        assert(px_estimate_value(app.count) == 4.0);
    }

    px_closure_free(dec);
    px_graph_free(g);
    px_estimate_free(app.count);
}

/* ============================================================
 * R3 — deep chain: 3 undos then 3 redos, counts track
 * ============================================================ */

static void test_r3_deep_chain_both_directions(void) {
    fixture_reset();

    App1 app;
    app.count = px_estimate_new(0, 1.0);
    px_graph* g = px_graph_new();
    px_closure* inc = px_closure_new_with_graph(
        "inc", PX_INTENT_REQUEST, on_inc, eval_true, &app, g);
    px_declare(g, inc, PX_REL_TRIGGERS, app.count);

    for (int i = 0; i < 3; i++) px_closure_trigger(inc, NULL, 0);
    assert(px_estimate_value(app.count) == 3.0);
    assert(px_undo_count() == 3);

    for (int i = 2; i >= 0; i--) {
        px_undo();
        assert(px_estimate_value(app.count) == (double)i);
    }
    assert(px_undo_count() == 0);
    assert(px_redo_count() == 3);

    for (int i = 1; i <= 3; i++) {
        px_redo();
        assert(px_estimate_value(app.count) == (double)i);
    }
    assert(px_redo_count() == 0);
    assert(px_estimate_value(app.count) == 3.0); /* exact top */

    px_closure_free(inc);
    px_graph_free(g);
    px_estimate_free(app.count);
}

/* ============================================================
 * R4 — linear history: a new action invalidates the redo branch
 * ============================================================ */

static void test_r4_new_action_invalidates_redo(void) {
    fixture_reset();

    App1 app;
    app.count = px_estimate_new(0, 1.0);
    px_graph* g = px_graph_new();
    px_closure* inc = px_closure_new_with_graph(
        "inc", PX_INTENT_REQUEST, on_inc, eval_true, &app, g);
    px_closure* dec = px_closure_new_with_graph(
        "dec", PX_INTENT_REQUEST, on_dec, eval_true, &app, g);
    px_declare(g, inc, PX_REL_TRIGGERS, app.count);
    px_declare(g, dec, PX_REL_TRIGGERS, app.count);

    px_closure_trigger(inc, NULL, 0);            /* 0 -> 1 */
    px_undo();                                   /* 1 -> 0 */
    assert(px_redo_count() == 1);

    /* A new action taken on the undone state kills the branch:
     * restoring the dead redo would teleport `count` to a state
     * no causal record reaches. */
    px_closure_trigger(dec, NULL, 0);            /* 0 -> -1 */
    assert(px_estimate_value(app.count) == -1.0);
    assert(px_redo_count() == 0);

    int none = px_redo();
    assert(none == 0);
    assert(px_estimate_value(app.count) == -1.0); /* no teleport */

    /* The undo half still works — only the redo half died. */
    px_undo();                                    /* -1 -> 0 */
    assert(px_estimate_value(app.count) == 0.0);

    px_closure_free(inc);
    px_closure_free(dec);
    px_graph_free(g);
    px_estimate_free(app.count);
}

/* ============================================================
 * R5 — multi-estimate snapshots undo AND redo atomically
 * ============================================================ */

static void test_r5_multi_estimate_snapshot(void) {
    fixture_reset();

    App2 t;
    t.a = px_estimate_new(10, 1.0);
    t.b = px_estimate_new(100, 1.0);
    px_graph* g = px_graph_new();
    px_closure* both = px_closure_new_with_graph(
        "inc both", PX_INTENT_REQUEST, on_inc_both, eval_true, &t, g);
    px_declare(g, both, PX_REL_TRIGGERS, t.a);
    px_declare(g, both, PX_REL_TRIGGERS, t.b);

    px_closure_trigger(both, NULL, 0);
    assert(px_estimate_value(t.a) == 11.0);
    assert(px_estimate_value(t.b) == 101.0);

    int undone = px_undo();
    assert(undone == 2);                          /* BOTH entries */
    assert(px_estimate_value(t.a) == 10.0);
    assert(px_estimate_value(t.b) == 100.0);

    int redone = px_redo();
    assert(redone == 2);                          /* BOTH back */
    assert(px_estimate_value(t.a) == 11.0);
    assert(px_estimate_value(t.b) == 101.0);

    px_closure_free(both);
    px_graph_free(g);
    px_estimate_free(t.a);
    px_estimate_free(t.b);
}

/* ============================================================
 * R6 — scoped snapshots: the unrelated Estimate never moves
 * ============================================================ */

static void test_r6_unrelated_estimate_untouched(void) {
    fixture_reset();

    App1 app;
    app.count = px_estimate_new(0, 1.0);
    px_estimate* unrelated = px_estimate_new(999, 1.0);
    px_graph* g = px_graph_new();
    px_closure* inc = px_closure_new_with_graph(
        "inc", PX_INTENT_REQUEST, on_inc, eval_true, &app, g);
    px_declare(g, inc, PX_REL_TRIGGERS, app.count);

    px_closure_trigger(inc, NULL, 0);
    px_undo();
    px_redo();
    px_undo();
    px_redo();

    assert(px_estimate_value(unrelated) == 999.0); /* never touched */
    assert(px_estimate_value(app.count) == 1.0);   /* redone state */

    px_closure_free(inc);
    px_graph_free(g);
    px_estimate_free(app.count);
    px_estimate_free(unrelated);
}

/* ============================================================
 * R7 — stack hygiene: clear both vs. clear the redo half only
 * ============================================================ */

static void test_r7_clear_semantics(void) {
    fixture_reset();

    App1 app;
    app.count = px_estimate_new(0, 1.0);
    px_graph* g = px_graph_new();
    px_closure* inc = px_closure_new_with_graph(
        "inc", PX_INTENT_REQUEST, on_inc, eval_true, &app, g);
    px_declare(g, inc, PX_REL_TRIGGERS, app.count);

    px_closure_trigger(inc, NULL, 0);            /* 0 -> 1 */
    px_closure_trigger(inc, NULL, 0);            /* 1 -> 2 */
    px_undo();                                   /* -> 1, redo = 1 */
    assert(px_undo_count() == 1);
    assert(px_redo_count() == 1);

    /* Redo-only clear: the undo half survives. */
    px_redo_clear();
    assert(px_redo_count() == 0);
    assert(px_undo_count() == 1);
    assert(px_redo() == 0);                      /* half gone */

    px_undo();                                   /* -> 0, redo = 1 */
    px_closure_trigger(inc, NULL, 0);            /* -> 1 (kills redo) */

    /* Full clear: both stacks. */
    px_undo();                                   /* -> 0, redo = 1 */
    assert(px_redo_count() == 1);
    px_undo_clear();
    assert(px_undo_count() == 0);
    assert(px_redo_count() == 0);

    px_closure_free(inc);
    px_graph_free(g);
    px_estimate_free(app.count);
}

/* ============================================================
 * R8 — lifetime safety: freed Estimates drop out, no UB
 * ============================================================ */

static void test_r8_freed_estimate_dropped_not_dereferenced(void) {
    fixture_reset();

    App2 t;
    t.a = px_estimate_new(0, 1.0);
    t.b = px_estimate_new(7, 1.0);
    px_graph* g = px_graph_new();
    px_closure* both = px_closure_new_with_graph(
        "inc both", PX_INTENT_REQUEST, on_inc_both, eval_true, &t, g);
    px_declare(g, both, PX_REL_TRIGGERS, t.a);
    px_declare(g, both, PX_REL_TRIGGERS, t.b);

    px_closure_trigger(both, NULL, 0);
    px_undo();                    /* -> (0, 7); redo holds (1, 8) */

    /* The estimate dies between the undo and the redo. The redo's
     * live-filter (px__estimate_is_live — pointer comparison, no
     * dereference) must drop it, not restore through it. */
    px_estimate_free(t.a);
    t.a = NULL;

    int restored = px_redo();
    assert(restored == 1);        /* only the survivor re-restores */
    assert(px_estimate_value(t.b) == 8.0);

    px_closure_free(both);
    px_graph_free(g);
    px_estimate_free(t.b);
}

/* ============================================================
 * main
 * ============================================================ */

int main(void) {
    printf("test_redo — redo as the undo graph's reverse stack (ADR-0029)\n");
    printf("================================================================\n");
    printf("Validates: P20 retire — undo/redo toggle, linear history,\n");
    printf("           multi-entry snapshots, scoped + lifetime safety.\n\n");

    TEST(r1_undo_redo_round_trip);
    TEST(r2_ping_pong_idempotence);
    TEST(r3_deep_chain_both_directions);
    TEST(r4_new_action_invalidates_redo);
    TEST(r5_multi_estimate_snapshot);
    TEST(r6_unrelated_estimate_untouched);
    TEST(r7_clear_semantics);
    TEST(r8_freed_estimate_dropped_not_dereferenced);

    printf("\n--------------------------------\n");
    printf("%d/%d passed\n", g_tests_pass, g_tests_run);
    return g_tests_pass == g_tests_run ? 0 : 1;
}
