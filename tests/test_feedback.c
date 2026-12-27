/*
 * test_feedback.c — Feedback (closed-loop coupling) test suite
 *
 * Validates the v0.4 essence category "Feedback" (px_loop).
 * Per essence-derivation-v2.md and ADR-0008, Feedback is the closed
 * loop of:
 *   intent → action → state → perception → next intent
 *
 * Test categories:
 *   A. Lifecycle — loop create/free
 *   B. Step — one iteration fires both trigger and perception
 *   C. Pause/resume — interrupt the loop
 *   D. Audit — loop records iteration history
 *   E. Replay — re-run recorded iterations
 *   F. Essence — Feedback solves what 4 abstractions alone can't
 *
 * Build: cc -std=c17 -I include tests/test_feedback.c \
 *          src/relation.c src/estimate.c src/closure.c src/perception.c \
 *          src/undo.c src/feedback.c -lm -o build/test_feedback
 */
#define _POSIX_C_SOURCE 200809L
/* Keep assert() alive in Release builds: MSVC Release defines NDEBUG
 * (CMake default flags), which compiles this suite's assertions to
 * no-ops — a vacuous pass. Found on the first real Windows run
 * (C4700 on the out-param copy was the tell). */
#ifdef NDEBUG
#undef NDEBUG
#endif
/* Deliberate deprecated-API exercise (ADR-0093, the 83e0190
 * lesson): this file asserts the commitment protocol's status
 * readback through the deprecated px_closure_get_status window
 * (the perlocution accessor replaces it at the ABI break).
 * Declared file-level BEFORE the include, per planex.h's contract
 * — the /WX windows job errors on any unsilenced C4996. */
#define PX_ALLOW_DEPRECATED 1
#include "planex/planex.h"
#include "planex/tape_kernel.h"  /* M4 leg: px_tape_tape faces (kernel assertion) */
#include "planex/a11y.h"        /* M5 leg: the channel serializer */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/* M4 leg: the band accessor is an internal face (src/act/act_internal.h,
 * not on the public include path); this suite declares the one extern it
 * needs — the same shape the internal headers carry. */
extern PXTape* px__band(void);

static int g_tests_run  = 0;
static int g_tests_pass = 0;

#define TEST(name) do {                                  \
    g_tests_run++;                                       \
    printf("  [TEST] %-44s ", #name);                   \
    test_##name();                                       \
    printf("OK\n");                                      \
    g_tests_pass++;                                      \
} while (0)

/* ============================================================
 * Helpers
 * ============================================================ */

static void on_inc(px_intent i, void* u) {
    (void)i;
    px_estimate* e = (px_estimate*)u;
    px_estimate_set(e, px_estimate_value(e) + 1.0, 1.0);
}

/* v0.10.3 (ADR-0084): payload-aware action for the recorded-stream
 * replay legs. Adds the intent's int payload (default 1 when the
 * trigger carried no payload). */
static void on_add(px_intent i, void* u) {
    px_estimate* e = (px_estimate*)u;
    int v = 1;
    if (i.payload && i.payload_size >= sizeof(int))
        v = *(const int*)i.payload;
    px_estimate_set(e, px_estimate_value(e) + (double)v, 1.0);
}

static bool eval_true(void* u) { (void)u; return true; }

static int g_perception_count = 0;
static void* perceive_count(px_estimate* const* in, int n, void* u) {
    (void)in; (void)n; (void)u;
    g_perception_count++;
    return NULL;
}

/* ============================================================
 * M4 (ADR-0095 Leg B): trace readouts are ledger-first-class
 * ============================================================ */

typedef struct { Seq floor; int found; } m4_acc;

static void m4_fold_fn(void* acc, const PXTapeEntry* e) {
    m4_acc* a = (m4_acc*)acc;
    if (strcmp(e->kind, "loop.step") == 0 && e->seq > a->floor) {
        assert(strstr(e->payload, "\"edges\"") != NULL);
        assert(strstr(e->payload, "\"depth\"") != NULL);
        a->found++;
    }
}

static void test_m4_trace_in_band(void) {
    px_estimate* e = px_estimate_new(0, 1.0);
    px_closure* c = px_closure_new("inc", PX_INTENT_REQUEST,
        on_inc, eval_true, e);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);
    px_loop* loop = px_loop_new(c, p);

    size_t before = px_tape_len(px__band());
    px_loop_step(loop, NULL, 0);
    px_loop_step(loop, NULL, 0);
    size_t after = px_tape_len(px__band());

    /* a step lands its own loop.step entry (the band also collects the
     * closure's own trigger/set entries — the step's trace rides only
     * the loop.step move) */
    assert(after > before);

    /* the trace payload folds: every post-floor loop.step entry carries
     * the edges/depth readouts (the M4 contract: propagation shape is
     * ledger data, not a ring-buffer decoration). The floor isolates
     * THIS test's steps from any earlier suite traffic on the band. */
    m4_acc a = { (Seq)before, 0 };
    px_tape_fold(px__band(), m4_fold_fn, &a, 0, 0);
    assert(a.found == 2);

    px_loop_free(loop);
    px_perception_free(p);
    px_closure_free(c);
    px_estimate_free(e);
}

/* ============================================================
 * M7 (ADR-0095): the commitment protocol — transitions are entries
 * ============================================================ */

static void m7_nop(px_intent i, void* u) { (void)i; (void)u; }

typedef struct { Seq floor; int found; } m7_acc;

static void m7_fold_fn(void* acc, const PXTapeEntry* e) {
    m7_acc* a = (m7_acc*)acc;
    if (e->seq <= a->floor) return;
    if (strcmp(e->kind, "protocol.promise") == 0 ||
        strcmp(e->kind, "protocol.declare") == 0 ||
        strcmp(e->kind, "protocol.fail") == 0) {
        assert(e->actor == PX_TAPE_ACTOR_MACHINE);
        assert(strstr(e->payload, "\"goal\":\"async-job\"") != NULL);
        a->found++;
    }
}

static void test_m7_protocol_transitions_in_band(void) {
    px_closure* c = px_closure_new("async-job", PX_INTENT_REQUEST,
        m7_nop, eval_true, NULL);

    size_t before = px_tape_len(px__band());

    /* the machine's commitment cycle: open → complete, then open →
     * cancel — each transition is an attested entry (the protocol
     * position lives ON the ledger, not in scattered booleans) */
    px_closure_promise(c, "starting");
    assert(px_closure_get_status(c) == PX_CLOSURE_RUNNING);
    px_closure_declare(c, "done");
    assert(px_closure_get_status(c) == PX_CLOSURE_DONE);
    px_closure_promise(c, "retrying");
    px_closure_fail(c, "gave up");
    assert(px_closure_get_status(c) == PX_CLOSURE_FAILED);

    /* the transitions fold out of the band */
    m7_acc a = { (Seq)before, 0 };
    px_tape_fold(px__band(), m7_fold_fn, &a, 0, 0);
    assert(a.found == 4);

    px_closure_free(c);
}

/* ============================================================
 * A. Lifecycle
 * ============================================================ */

static void test_a1_loop_new_free(void) {
    px_estimate* e = px_estimate_new(0, 1.0);
    px_closure* c = px_closure_new("inc", PX_INTENT_REQUEST,
        on_inc, eval_true, e);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);

    px_loop* loop = px_loop_new(c, p);
    assert(loop != NULL);
    assert(!px_loop_is_paused(loop));
    assert(px_loop_audit_count(loop) == 0);

    px_loop_free(loop);
    px_perception_free(p);
    px_closure_free(c);
    px_estimate_free(e);
}

static void test_a2_loop_new_null_args(void) {
    /* NULL closure or perception should fail. */
    px_estimate* e = px_estimate_new(0, 1.0);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);

    assert(px_loop_new(NULL, p) == NULL);

    px_closure* c = px_closure_new("inc", PX_INTENT_REQUEST,
        on_inc, eval_true, e);
    assert(px_loop_new(c, NULL) == NULL);

    px_closure_free(c);
    px_perception_free(p);
    px_estimate_free(e);
}

/* ============================================================
 * B. Step
 * ============================================================ */

static void test_b1_step_triggers_and_perceives(void) {
    px_estimate* e = px_estimate_new(0, 1.0);
    px_closure* c = px_closure_new("inc", PX_INTENT_REQUEST,
        on_inc, eval_true, e);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);

    px_loop* loop = px_loop_new(c, p);

    g_perception_count = 0;
    int r = px_loop_step(loop, NULL, 0);  /* trigger with no payload */
    assert(r == 1);  /* perception ran */
    assert(px_estimate_value(e) == 1.0);  /* closure triggered */
    assert(g_perception_count == 1);  /* perception fired once */
    assert(px_loop_audit_count(loop) == 1);

    px_loop_free(loop);
    px_perception_free(p);
    px_closure_free(c);
    px_estimate_free(e);
}

static void test_b2_step_view_only(void) {
    px_estimate* e = px_estimate_new(42, 1.0);
    px_closure* c = px_closure_new("noop", PX_INTENT_REQUEST,
        on_inc, eval_true, e);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);

    px_loop* loop = px_loop_new(c, p);

    g_perception_count = 0;
    int r = px_loop_step_view_only(loop);
    assert(r == 1);
    assert(px_estimate_value(e) == 42);  /* unchanged — closure NOT triggered */
    assert(g_perception_count == 1);  /* perception fired */
    assert(px_loop_audit_count(loop) == 1);

    px_loop_audit_entry entry;
    px_loop_audit_get(loop, &entry, 1);
    assert(entry.closure_triggered == false);
    assert(entry.perception_invoked == true);

    px_loop_free(loop);
    px_perception_free(p);
    px_closure_free(c);
    px_estimate_free(e);
}

static void test_b3_step_multiple_iterations(void) {
    px_estimate* e = px_estimate_new(0, 1.0);
    px_closure* c = px_closure_new("inc", PX_INTENT_REQUEST,
        on_inc, eval_true, e);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);

    px_loop* loop = px_loop_new(c, p);

    g_perception_count = 0;
    for (int i = 0; i < 5; i++) {
        px_loop_step(loop, NULL, 0);
    }
    assert(px_estimate_value(e) == 5.0);
    assert(g_perception_count == 5);
    assert(px_loop_audit_count(loop) == 5);

    px_loop_free(loop);
    px_perception_free(p);
    px_closure_free(c);
    px_estimate_free(e);
}

/* ============================================================
 * C. Pause / resume
 * ============================================================ */

static void test_c1_pause_blocks_step(void) {
    px_estimate* e = px_estimate_new(0, 1.0);
    px_closure* c = px_closure_new("inc", PX_INTENT_REQUEST,
        on_inc, eval_true, e);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);

    px_loop* loop = px_loop_new(c, p);
    assert(!px_loop_is_paused(loop));

    px_loop_pause(loop);
    assert(px_loop_is_paused(loop));

    g_perception_count = 0;
    int r = px_loop_step(loop, NULL, 0);
    assert(r == 0);  /* paused — no-op */
    assert(px_estimate_value(e) == 0);  /* unchanged */
    assert(g_perception_count == 0);  /* perception NOT fired */
    assert(px_loop_audit_count(loop) == 0);  /* no audit entry */

    px_loop_resume(loop);
    assert(!px_loop_is_paused(loop));
    r = px_loop_step(loop, NULL, 0);
    assert(r == 1);
    assert(px_estimate_value(e) == 1.0);
    assert(px_loop_audit_count(loop) == 1);

    px_loop_free(loop);
    px_perception_free(p);
    px_closure_free(c);
    px_estimate_free(e);
}

/* ============================================================
 * D. Audit
 * ============================================================ */

static void test_d1_audit_records_correctly(void) {
    px_estimate* e = px_estimate_new(0, 1.0);
    px_closure* c = px_closure_new("inc", PX_INTENT_REQUEST,
        on_inc, eval_true, e);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);

    px_loop* loop = px_loop_new(c, p);

    /* 3 trigger+perceive iterations, then 2 view-only. */
    px_loop_step(loop, NULL, 0);
    px_loop_step(loop, NULL, 0);
    px_loop_step(loop, NULL, 0);
    px_loop_step_view_only(loop);
    px_loop_step_view_only(loop);

    assert(px_loop_audit_count(loop) == 5);

    px_loop_audit_entry entries[5];
    int n = px_loop_audit_get(loop, entries, 5);
    assert(n == 5);

    /* Chronological order: first 3 have trigger+perceive, last 2 perceive only. */
    assert(entries[0].closure_triggered == true);
    assert(entries[0].perception_invoked == true);
    assert(entries[1].closure_triggered == true);
    assert(entries[2].closure_triggered == true);
    assert(entries[3].closure_triggered == false);  /* view-only */
    assert(entries[3].perception_invoked == true);
    assert(entries[4].closure_triggered == false);

    /* Timestamps should be monotonic non-decreasing. */
    assert(entries[1].timestamp_ms >= entries[0].timestamp_ms);

    px_loop_free(loop);
    px_perception_free(p);
    px_closure_free(c);
    px_estimate_free(e);
}

static void test_d2_audit_clear(void) {
    px_estimate* e = px_estimate_new(0, 1.0);
    px_closure* c = px_closure_new("inc", PX_INTENT_REQUEST,
        on_inc, eval_true, e);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);

    px_loop* loop = px_loop_new(c, p);
    px_loop_step(loop, NULL, 0);
    px_loop_step(loop, NULL, 0);
    assert(px_loop_audit_count(loop) == 2);

    px_loop_audit_clear(loop);
    assert(px_loop_audit_count(loop) == 0);

    px_loop_free(loop);
    px_perception_free(p);
    px_closure_free(c);
    px_estimate_free(e);
}

/* ============================================================
 * E. Replay
 * ============================================================ */

static void test_e1_replay_last_n(void) {
    px_estimate* e = px_estimate_new(0, 1.0);
    px_closure* c = px_closure_new("inc", PX_INTENT_REQUEST,
        on_inc, eval_true, e);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);

    px_loop* loop = px_loop_new(c, p);

    /* 3 trigger iterations: count goes 0→1→2→3 */
    px_loop_step(loop, NULL, 0);
    px_loop_step(loop, NULL, 0);
    px_loop_step(loop, NULL, 0);
    assert(px_estimate_value(e) == 3.0);

    /* Replay last 2: re-triggers 2 times, count goes 3→4→5 */
    g_perception_count = 0;
    int replayed = px_loop_replay(loop, 2);
    assert(replayed == 2);
    assert(px_estimate_value(e) == 5.0);
    assert(g_perception_count == 2);

    px_loop_free(loop);
    px_perception_free(p);
    px_closure_free(c);
    px_estimate_free(e);
}

static void test_e2_replay_more_than_stored(void) {
    px_estimate* e = px_estimate_new(0, 1.0);
    px_closure* c = px_closure_new("inc", PX_INTENT_REQUEST,
        on_inc, eval_true, e);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);

    px_loop* loop = px_loop_new(c, p);
    px_loop_step(loop, NULL, 0);
    px_loop_step(loop, NULL, 0);
    /* Only 2 stored, ask for 5 — should clamp to 2. */

    int replayed = px_loop_replay(loop, 5);
    assert(replayed == 2);

    px_loop_free(loop);
    px_perception_free(p);
    px_closure_free(c);
    px_estimate_free(e);
}

/* e4 (v0.10.3, ADR-0084): the recorded-stream falsifier. Three
 * steps with DISTINCT payloads 1, 10, 100 — replay must add
 * 1+10+100 again (each entry with its OWN payload). The
 * pre-ADR-0084 form replays the LAST payload for every entry and
 * would add 300 here, failing the leg by construction. */
static void test_e4_replay_recorded_stream(void) {
    px_estimate* e = px_estimate_new(0, 1.0);
    px_closure* c = px_closure_new("add", PX_INTENT_REQUEST,
        on_add, eval_true, e);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);
    px_loop* loop = px_loop_new(c, p);

    int pay[3] = { 1, 10, 100 };
    for (int k = 0; k < 3; k++)
        px_loop_step(loop, &pay[k], sizeof(int));
    assert(px_estimate_value(e) == 111.0);

    g_perception_count = 0;
    int replayed = px_loop_replay(loop, 3);
    assert(replayed == 3);
    assert(px_estimate_value(e) == 222.0);   /* +1+10+100, NOT +300 */
    assert(g_perception_count == 3);

    px_loop_free(loop);
    px_perception_free(p);
    px_closure_free(c);
    px_estimate_free(e);
}

/* e5: a NULL-payload step keeps its NULL on replay — it must NOT
 * borrow a later step's payload (the last_intent form did). */
static void test_e5_replay_null_then_value(void) {
    px_estimate* e = px_estimate_new(0, 1.0);
    px_closure* c = px_closure_new("add", PX_INTENT_REQUEST,
        on_add, eval_true, e);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);
    px_loop* loop = px_loop_new(c, p);

    px_loop_step(loop, NULL, 0);                 /* +1 (default) */
    int seven = 7;
    px_loop_step(loop, &seven, sizeof(int));     /* +7 */
    assert(px_estimate_value(e) == 8.0);

    g_perception_count = 0;
    int replayed = px_loop_replay(loop, 2);
    assert(replayed == 2);
    assert(px_estimate_value(e) == 16.0);        /* +1 (NULL) then +7 */
    assert(g_perception_count == 2);

    px_loop_free(loop);
    px_perception_free(p);
    px_closure_free(c);
    px_estimate_free(e);
}

/* e6: mixed entries — view-only slots route to the view-only path
 * on replay (perception fires, no trigger); triggers use their own
 * payloads. */
static void test_e6_replay_mixed_view_only(void) {
    px_estimate* e = px_estimate_new(0, 1.0);
    px_closure* c = px_closure_new("add", PX_INTENT_REQUEST,
        on_add, eval_true, e);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);
    px_loop* loop = px_loop_new(c, p);

    int five = 5, six = 6;
    px_loop_step(loop, &five, sizeof(int));      /* e=5 */
    px_loop_step_view_only(loop);                /* view only */
    px_loop_step(loop, &six, sizeof(int));       /* e=11 */
    assert(px_estimate_value(e) == 11.0);

    g_perception_count = 0;
    int replayed = px_loop_replay(loop, 3);
    assert(replayed == 3);
    assert(px_estimate_value(e) == 22.0);        /* +5, view, +6 */
    assert(g_perception_count == 3);             /* 2 auto + 1 manual */

    px_loop_free(loop);
    px_perception_free(p);
    px_closure_free(c);
    px_estimate_free(e);
}

/* e7: the ring-overwrite path — 1100 steps into a 1024 ring; the
 * displaced captures are released, the retained 1024 replay with
 * their own payloads. The exact-sum assertion pins the math. */
static void test_e7_replay_ring_overwrite(void) {
    px_estimate* e = px_estimate_new(0, 1.0);
    px_closure* c = px_closure_new("add", PX_INTENT_REQUEST,
        on_add, eval_true, e);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);
    px_loop* loop = px_loop_new(c, p);

    double total = 0.0;
    for (int i = 0; i < 1100; i++) {
        int v = (i % 7) + 1;
        total += (double)v;
        px_loop_step(loop, &v, sizeof(int));
    }
    assert(px_estimate_value(e) == total);
    assert(px_loop_audit_count(loop) == 1024);

    double retained = 0.0;   /* steps 76..1099 stay in the ring */
    for (int i = 76; i < 1100; i++) retained += (double)((i % 7) + 1);

    int replayed = px_loop_replay(loop, 5000);
    assert(replayed == 1024);
    assert(px_estimate_value(e) == total + retained);

    px_loop_audit_clear(loop);   /* must release the capture ring */
    assert(px_loop_audit_count(loop) == 0);

    px_loop_free(loop);
    px_perception_free(p);
    px_closure_free(c);
    px_estimate_free(e);
}

static void test_e3_replay_full_ring(void) {
    /* 2026-10 audit (C3): the snapshot buffer is heap-allocated for
     * exactly n entries instead of a 64 KB stack array. This test
     * locks the maximum-n path — fill the 1024-entry ring past full,
     * then replay more than the ring holds. The observable contract
     * is unchanged: clamp to capacity, replay in chronological order,
     * every entry re-triggering once. */
    px_estimate* e = px_estimate_new(0, 1.0);
    px_closure* c = px_closure_new("inc", PX_INTENT_REQUEST,
        on_inc, eval_true, e);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);

    px_loop* loop = px_loop_new(c, p);

    /* 1100 steps into a 1024-entry ring: the first 76 are gone. */
    for (int i = 0; i < 1100; i++) {
        px_loop_step(loop, NULL, 0);
    }
    assert(px_loop_audit_count(loop) == 1024);

    /* Ask for 5000 — clamps to the 1024 the ring still holds. */
    int replayed = px_loop_replay(loop, 5000);
    assert(replayed == 1024);

    px_loop_free(loop);
    px_perception_free(p);
    px_closure_free(c);
    px_estimate_free(e);
}

/* ============================================================
 * F. Essence — what Feedback enables that 4 abstractions alone can't
 * ============================================================ */

static void test_f1_audit_visibility(void) {
    /* Without Feedback, you can't ask "which perception fired after which trigger?"
     * With Feedback, the audit log answers exactly that. */
    px_estimate* e = px_estimate_new(0, 1.0);
    px_closure* c = px_closure_new("inc", PX_INTENT_REQUEST,
        on_inc, eval_true, e);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);

    px_loop* loop = px_loop_new(c, p);

    /* Mix of trigger and view-only iterations. */
    px_loop_step(loop, NULL, 0);          /* trigger + perceive */
    px_loop_step_view_only(loop);         /* perceive only */
    px_loop_step(loop, NULL, 0);          /* trigger + perceive */

    /* Audit can answer: "was the 2nd iteration a trigger?"
     * Without Feedback, this is impossible to query. */
    px_loop_audit_entry entries[3];
    int n = px_loop_audit_get(loop, entries, 3);
    assert(n == 3);
    assert(entries[1].closure_triggered == false);  /* 2nd was view-only */

    px_loop_free(loop);
    px_perception_free(p);
    px_closure_free(c);
    px_estimate_free(e);
}

static void test_f2_interruption(void) {
    /* Without Feedback, you can't pause the trigger→perceive loop.
     * With Feedback, px_loop_pause lets you batch updates without
     * re-rendering between each. */
    px_estimate* e = px_estimate_new(0, 1.0);
    px_closure* c = px_closure_new("inc", PX_INTENT_REQUEST,
        on_inc, eval_true, e);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);

    px_loop* loop = px_loop_new(c, p);

    /* Pause, do 3 closures directly (state changes), then resume and
     * do 1 step. Perception should only fire once (after resume),
     * not 3 times during pause. */
    px_loop_pause(loop);
    px_closure_trigger(c, NULL, 0);
    px_closure_trigger(c, NULL, 0);
    px_closure_trigger(c, NULL, 0);
    /* While paused, loop step is no-op. */
    px_loop_step(loop, NULL, 0);
    assert(px_estimate_value(e) == 3.0);

    /* Resume — one step now triggers perception. */
    g_perception_count = 0;
    px_loop_resume(loop);
    px_loop_step(loop, NULL, 0);
    assert(g_perception_count == 1);  /* only 1 perception, not 4 */

    px_loop_free(loop);
    px_perception_free(p);
    px_closure_free(c);
    px_estimate_free(e);
}

static void test_f3_replay_for_testing(void) {
    /* Without Feedback, you can't replay a trigger→perceive sequence.
     * With Feedback, px_loop_replay lets you re-run recorded iterations
     * for testing/debugging. */
    px_estimate* e = px_estimate_new(0, 1.0);
    px_closure* c = px_closure_new("inc", PX_INTENT_REQUEST,
        on_inc, eval_true, e);
    px_estimate* srcs[] = { e };
    px_perception* p = px_perception_new("p", perceive_count, srcs, 1, NULL);

    px_loop* loop = px_loop_new(c, p);

    /* Record 3 iterations. */
    px_loop_step(loop, NULL, 0);
    px_loop_step(loop, NULL, 0);
    px_loop_step(loop, NULL, 0);
    double v1 = px_estimate_value(e);  /* should be 3 */

    /* Reset state, replay. */
    px_estimate_set(e, 0, 1.0);
    g_perception_count = 0;
    int replayed = px_loop_replay(loop, 3);
    assert(replayed == 3);
    assert(px_estimate_value(e) == v1);  /* same final state */
    assert(g_perception_count == 3);

    px_loop_free(loop);
    px_perception_free(p);
    px_closure_free(c);
    px_estimate_free(e);
}

/* ============================================================
 * Main
 * ============================================================ */

/* ============================================================
 * M3 (ADR-0095): behavior/event typing — samples are ledger-free,
 * events append exactly one entry
 * ============================================================ */

typedef struct { Seq floor; int found; } m3_acc;

static void m3_fold_fn(void* acc, const PXTapeEntry* e) {
    m3_acc* a = (m3_acc*)acc;
    if (e->seq <= a->floor) return;
    if (strcmp(e->kind, "estimate.set") == 0) a->found++;
}

static void test_m3_sample_ledger_free(void) {
    px_estimate* e = px_estimate_new(0, 1.0);
    size_t floor = px_tape_len(px__band());
    px_state_record r;
    for (long long t = 1; t <= 1000; t++) {
        assert(px_estimate_sample_behavior(e, t, &r) == 0);
        assert(r.kind == PX_STATE_BEHAVIOR_SAMPLE);
        assert(r.tick == t);
        assert(r.value == 0.0);
        assert(r.confidence == 1.0);
    }
    assert(px_tape_len(px__band()) == floor);   /* no entries written */
    px_estimate_free(e);
}

static void test_m3_event_appends_one(void) {
    px_estimate* e = px_estimate_new(0, 1.0);
    size_t before = px_tape_len(px__band());
    px_state_record r;
    assert(px_estimate_commit_event(e, 42.0, 0.9, &r) == 0);
    assert(px_tape_len(px__band()) == before + 1);   /* exactly one */
    assert(r.kind == PX_STATE_EVENT);
    assert(r.value == 42.0);
    assert(r.confidence == 0.9);
    /* the entry is the typed set move, above the floor */
    m3_acc a = { (Seq)before, 0 };
    px_tape_fold(px__band(), m3_fold_fn, &a, 0, 0);
    assert(a.found == 1);
    px_estimate_free(e);
}

static void test_m3_sample_deterministic(void) {
    px_estimate* e = px_estimate_new(3.5, 0.8);
    px_state_record a, b;
    assert(px_estimate_sample_behavior(e, 7, &a) == 0);
    assert(px_estimate_sample_behavior(e, 7, &b) == 0);
    assert(a.value == b.value);
    assert(a.confidence == b.confidence);
    assert(a.tick == b.tick);
    px_estimate_free(e);
}

static void test_m3_ticks_monotone(void) {
    px_estimate* e = px_estimate_new(0, 1.0);
    px_state_record r;
    /* two scales, each monotone in itself: the sample's tick is the
     * caller's logical instant; the event's tick is the band Seq of
     * the entry just appended (the M1 causal order). */
    assert(px_estimate_sample_behavior(e, 10, &r) == 0);
    assert(px_estimate_sample_behavior(e, 20, &r) == 0);
    assert(r.tick == 20);
    assert(px_estimate_commit_event(e, 1.0, 1.0, &r) == 0);
    Seq first_event = (Seq)r.tick;
    assert(px_estimate_commit_event(e, 2.0, 1.0, &r) == 0);
    assert((Seq)r.tick > first_event);
    px_estimate_free(e);
}

/* ============================================================
 * M5 (ADR-0095): the channel serializer — one presentation tree,
 * three channels. The test is the third channel: it must see the
 * exact bytes the a11y ring and the audit band drank.
 * ============================================================ */

static void m5_fold_fn(void* acc, const PXTapeEntry* e) {
    if (strcmp(e->kind, "present.a11y") == 0) {
        ((m4_acc*)acc)->found++;
    }
}

/* The M5 capture fold: grabs the payload of the LAST present.a11y
 * entry (the one this test just serialized). */
static void m5_cap_fn(void* acc, const PXTapeEntry* e) {
    if (strcmp(e->kind, "present.a11y") == 0) {
        struct { const char* payload; int found; }* g = acc;
        g->payload = e->payload;
        g->found++;
    }
}

static void test_m5_one_payload_three_channels(void) {
    px_a11y* a = px_a11y_new(NULL);
    px_a11y_set_verbose(a, false);   /* silence stderr in the suite */
    assert(a);
    px_a11y_set_role(a, PX_A11Y_ROLE_BUTTON);
    px_a11y_set_name(a, "Increment");
    px_a11y_set_value(a, "42");
    px_a11y_set_state(a, PX_A11Y_STATE_ENABLED | PX_A11Y_STATE_FOCUSED);

    /* The canonical bytes, straight from the serializer (this is the
     * test channel's copy). */
    char view[PX_A11Y_ANNOUNCE_MAX];
    size_t need = px_a11y_serialize(a, view, sizeof view);
    assert(need < sizeof view);
    assert(strcmp(view,
        "{\"role\":\"button\",\"name\":\"Increment\",\"value\":\"42\","
        "\"state\":\"enabled focused\"}") == 0);

    /* Measure-only call agrees with the bounded copy. */
    assert(px_a11y_serialize(a, NULL, 0) == need);

    size_t before = px_tape_len(px__band());
    size_t ann_before = (size_t)px_a11y_announcement_count(a);

    px_a11y_serialize_to_channels(a);

    /* Channel 1 — the a11y ring: the ring's newest entry is the
     * same bytes (the ring stores its own copy). */
    assert((size_t)px_a11y_announcement_count(a) == ann_before + 1);
    const char* ring =
        px_a11y_announcement(a, px_a11y_announcement_count(a) - 1);
    assert(ring && strcmp(ring, view) == 0);

    /* Channel 2 — the audit band: exactly one present.a11y entry,
     * payload == the same bytes. */
    m4_acc acc = { (Seq)before, 0 };
    px_tape_fold(px__band(), m5_fold_fn, &acc, 0, 0);
    assert(acc.found == 1);
    /* The band entry's payload is compared via a second fold that
     * captures the entry itself. */
    struct { const char* payload; int found; } got = { NULL, 0 };
    px_tape_fold(px__band(), m5_cap_fn, &got, 0, 0);
    assert(got.found == 1 && got.payload);
    assert(strcmp(got.payload, view) == 0);

    /* The serializer does NOT announce — no double-drain; the ring
     * and the band each got exactly one copy. */
    assert((size_t)px_a11y_announcement_count(a) == ann_before + 1);

    px_a11y_free(a);
}

static void test_m5_channels_cannot_drift(void) {
    /* The whole M5 point: one render function means zero drift. But
     * the vocabulary test: after a value change the serializer's
     * output changes everywhere at once — assert the ring, band,
     * and direct view agree on the NEW bytes with no staleness. */
    px_a11y* a = px_a11y_new(NULL);
    px_a11y_set_verbose(a, false);
    px_a11y_set_role(a, PX_A11Y_ROLE_SLIDER);
    px_a11y_set_name(a, "Volume");
    px_a11y_set_value(a, "11");

    char v1[PX_A11Y_ANNOUNCE_MAX];
    px_a11y_serialize(a, v1, sizeof v1);

    px_estimate* vol = px_estimate_new(11.0, 1.0);
    px_a11y_set_value_estimate(a, vol);   /* "11" via the schema seam */

    px_a11y_set_value(a, "12");           /* the change */
    char v2[PX_A11Y_ANNOUNCE_MAX];
    px_a11y_serialize(a, v2, sizeof v2);
    assert(strcmp(v1, v2) != 0);          /* really a new presentation */

    px_a11y_serialize_to_channels(a);
    const char* ring =
        px_a11y_announcement(a, px_a11y_announcement_count(a) - 1);
    assert(ring && strcmp(ring, v2) == 0);   /* ring has the NEW bytes */

    px_estimate_free(vol);
    px_a11y_free(a);
}

static void test_m5_state_vocabulary(void) {
    /* The state tokens are the serializer's own vocabulary — the
     * same tokens the verbose log prints, one spelling everywhere. */
    px_a11y* a = px_a11y_new(NULL);
    px_a11y_set_verbose(a, false);
    px_a11y_set_role(a, PX_A11Y_ROLE_CHECKBOX);
    px_a11y_set_state(a, PX_A11Y_STATE_CHECKED | PX_A11Y_STATE_SELECTED);

    char view[PX_A11Y_ANNOUNCE_MAX];
    px_a11y_serialize(a, view, sizeof view);
    assert(strstr(view, "\"state\":\"checked selected\""));
    assert(!strstr(view, "focused"));     /* not set → not rendered */

    /* No state at all renders "none", never an empty field. */
    px_a11y_set_state(a, 0);
    px_a11y_serialize(a, view, sizeof view);
    assert(strstr(view, "\"state\":\"none\""));

    /* NULL a11y is a no-op, not a crash (the serializer's contract
     * covers the empty tree). */
    assert(px_a11y_serialize(NULL, view, sizeof view) == 0);
    px_a11y_serialize_to_channels(NULL);

    px_a11y_free(a);
}

/* ============================================================
 * M6 (ADR-0095): the mounting model — transition-only dispatch,
 * many-to-many, zero work for unmounted objects
 * ============================================================ */

static void test_m6_mount_unmount(void) {
    px_interaction* it = px_interaction_new("m6a", 8);
    assert(px_interaction_mount(it, "button.ok") == 0);
    assert(px_interaction_mount(it, "button.ok") == 0);   /* idempotent */
    assert(px_interaction_mount_count(it) == 1);
    assert(px_interaction_mounted(it, "button.ok") == 1);
    assert(px_interaction_unmount(it, "button.ok") == 0);
    assert(px_interaction_mount_count(it) == 0);
    assert(px_interaction_unmount(it, "button.ok") == 1); /* wasn't mounted */
    px_interaction_free(it);
}

static void test_m6_many_to_many(void) {
    px_interaction* drag = px_interaction_new("m6drag", 8);
    px_interaction* hover = px_interaction_new("m6hover", 8);
    /* one machine serves many objects */
    assert(px_interaction_mount(drag, "o1") == 0);
    assert(px_interaction_mount(drag, "o2") == 0);
    assert(px_interaction_mount(drag, "o3") == 0);
    /* one object accepts many machines */
    assert(px_interaction_mount(hover, "o3") == 0);
    assert(px_interaction_mount_count(drag) == 3);
    assert(px_interaction_mount_count(hover) == 1);
    px_interaction_free(drag);
    px_interaction_free(hover);
}

static void test_m6_dispatch_transition_only(void) {
    px_interaction* it = px_interaction_new("m6d", 8);
    size_t before = px_tape_len(px__band());
    /* unmounted object drives nothing: no phase move, no entry */
    assert(px_interaction_dispatch_begin(it, "ghost") == 0);
    assert(px_interaction_phase(it) == PX_INT_IDLE);
    assert(px_interaction_dispatch_commit(it, "ghost") == 0);
    assert(px_tape_len(px__band()) == before);
    /* mounted object drives the ADR-0018 cycle; transitions land */
    assert(px_interaction_mount(it, "pad") == 0);
    assert(px_interaction_dispatch_begin(it, "pad") == 1);
    assert(px_interaction_phase(it) == PX_INT_BEGAN);
    assert(px_tape_len(px__band()) > before);
    px_int_sample s;
    memset(&s, 0, sizeof s);
    s.t_ms = 1.0; s.x = 2.0; s.y = 3.0;
    px_interaction_sample(it, &s);
    assert(px_interaction_phase(it) == PX_INT_ACTIVE);
    assert(px_interaction_dispatch_commit(it, "pad") == 1);
    assert(px_interaction_phase(it) == PX_INT_COMMITTED);
    px_interaction_free(it);
}

static void test_m6_sample_hot_path(void) {
    px_interaction* it = px_interaction_new("m6s", 8);
    assert(px_interaction_mount(it, "o1") == 0);
    assert(px_interaction_mount(it, "o2") == 0);
    px_interaction_begin(it);
    /* the sample hot path consults no registry: sampling works and
     * appends its own interaction.sample entry regardless of mounts */
    size_t before = px_tape_len(px__band());
    px_int_sample s;
    memset(&s, 0, sizeof s);
    s.t_ms = 1.0; s.x = 5.0; s.y = 5.0;
    px_interaction_sample(it, &s);
    assert(px_interaction_phase(it) == PX_INT_ACTIVE);
    assert(px_interaction_stored(it) == 1);
    assert(px_tape_len(px__band()) == before + 1);
    px_interaction_free(it);
}

int main(void) {
    printf("Planex Feedback (px_loop) test suite — v0.4\n");
    printf("=============================================\n");
    printf("Tests the 5th essence category: closed-loop coupling.\n");
    printf("Per essence-derivation-v2.md and ADR-0008.\n\n");

    printf("[M4] Trace readouts are ledger-first-class (ADR-0095 Leg B)\n");
    TEST(m4_trace_in_band);

    printf("\n[M7] Commitment protocol — transitions are entries (ADR-0095)\n");
    TEST(m7_protocol_transitions_in_band);

    printf("\n[M3] Behavior/event typing (ADR-0095)\n");
    TEST(m3_sample_ledger_free);
    TEST(m3_event_appends_one);
    TEST(m3_sample_deterministic);
    TEST(m3_ticks_monotone);

    printf("\n[M5] The channel serializer — one tree, three channels (ADR-0095)\n");
    TEST(m5_one_payload_three_channels);
    TEST(m5_channels_cannot_drift);
    TEST(m5_state_vocabulary);

    printf("\n[M6] The mounting model — interactors on objects (ADR-0095)\n");
    TEST(m6_mount_unmount);
    TEST(m6_many_to_many);
    TEST(m6_dispatch_transition_only);
    TEST(m6_sample_hot_path);

    printf("\n[A] Lifecycle\n");
    TEST(a1_loop_new_free);
    TEST(a2_loop_new_null_args);

    printf("\n[B] Step\n");
    TEST(b1_step_triggers_and_perceives);
    TEST(b2_step_view_only);
    TEST(b3_step_multiple_iterations);

    printf("\n[C] Pause / resume\n");
    TEST(c1_pause_blocks_step);

    printf("\n[D] Audit\n");
    TEST(d1_audit_records_correctly);
    TEST(d2_audit_clear);

    printf("\n[E] Replay\n");
    TEST(e1_replay_last_n);
    TEST(e2_replay_more_than_stored);
    TEST(e3_replay_full_ring);
    TEST(e4_replay_recorded_stream);
    TEST(e5_replay_null_then_value);
    TEST(e6_replay_mixed_view_only);
    TEST(e7_replay_ring_overwrite);

    printf("\n[F] Essence — what Feedback enables\n");
    TEST(f1_audit_visibility);
    TEST(f2_interruption);
    TEST(f3_replay_for_testing);

    printf("\n----------------\n");
    printf("%d/%d passed\n", g_tests_pass, g_tests_run);
    printf("\nFeedback is the 5th essence category. With v0.4, Planex\n");
    printf("implements 5 of 5 essence categories (was 4 of 5 in v0.3).\n");
    return (g_tests_pass == g_tests_run) ? 0 : 1;
}
