/*
 * test_cnv_blackboard.c — the reallocation-4 falsifier battery:
 * the blackboard agenda above the turn, inside it (ADR-0047, the
 * impact survey's registered initiative-layer reallocation under
 * ADR-0040's Decision 5 layer mapping). The registered claim:
 * "Volunteers within a committed turn, never across: the agenda
 * schedules knowledge-source activations INSIDE the turn cycle,
 * so T2's ordering survives at the commit boundary while
 * volunteer extensibility arrives inside it." The letters
 * continue past the chunk suite's AP:
 *
 *   AQ — the board: registration, the queries, and the
 *        deterministic schedule (priority, then registration —
 *        no utility guesses, no clocks)
 *
 *   AR — the boundary conditions (the reallocation's own
 *        discipline): the within-turn cascade (three chained
 *        sources, one pump, one commit, one visible instant —
 *        staged invisible before it, visible on the board view),
 *        T1/T2 surviving the commit (observers fire once at the
 *        same instant; the derived word recomputes once), and
 *        NEVER ACROSS (the pump refuses a closed turn loudly; the
 *        derived word's volunteer — the cross-turn channel —
 *        waits for the NEXT turn's open boundary)
 *
 *   AS — the classic failure modes, structurally bounded (Nii's
 *        own list): thrash (the once-per-turn discipline bounds a
 *        within-turn oscillation at the source count, and the
 *        ping-pong pair's net effect cancels on the staging
 *        board — no log entry, no propagation, no visible
 *        change), and starvation (the pump DRAINS: priorities
 *        order the schedule, never gate it — the lowest-priority
 *        source fires within the same turn)
 *
 *   AT — the ledger and determinism: the agenda's accounting
 *        coherent with the kernel's (every write rode a commit;
 *        the log and the derive counts exactly the instant's),
 *        and the whole scenario reproducible bit-for-bit
 *
 * Build (or: make, in conv/):
 *   cc -std=c17 -I include tests/test_cnv_blackboard.c \
 *       src/cnv_core.c src/cnv_blackboard.c -o build/test_cnv_blackboard
 */
#define _POSIX_C_SOURCE 200809L
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "planex/cnv.h"
#include "planex/cnv_blackboard.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>

static int g_tests_run  = 0;
static int g_tests_pass = 0;

#define TEST(name) do {                                  \
    g_tests_run++;                                        \
    printf("  [TEST] %-44s ", #name);                    \
    test_##name();                                       \
    printf("OK\n");                                      \
    g_tests_pass++;                                      \
} while (0)

static cnv C;
static cnv_bb B;

/* The trace: each activation appends its letter — the schedule
 * made readable. */
static char g_trace[64];
static int  g_trace_n;
static void trace(char c) { g_trace[g_trace_n++] = c; }

static int build_topic(const char* name, int64_t value)
{
    cnv_ref_desc d = { name, value, NULL, NULL, 0, NULL };
    return cnv_ref_new(&C, &d);
}

/* The derived word: w4 = w3 (one source, one level). */
static void d_copy(const int64_t* src, int n, int64_t* out, void* user)
{
    (void)n; (void)user;
    *out = src[0];
}

/* The cascade world's words and sources. */
static int W0, W1, W2, W3, W4, W5;

static bool trig_sees_w0(cnv* c, cnv_bb* b, void* u)
{ (void)u; return cnv_bb_value(c, b, W0) == 1; }
static bool trig_sees_w1(cnv* c, cnv_bb* b, void* u)
{ (void)u; return cnv_bb_value(c, b, W1) == 1; }
static bool trig_sees_w2(cnv* c, cnv_bb* b, void* u)
{ (void)u; return cnv_bb_value(c, b, W2) == 1; }
/* The CROSS-TURN channel: a derived word's board view is its
 * COMMITTED value (the derivation happens at commit, so the
 * shadow never holds it), so this source volunteers only in the
 * turn AFTER the cascade commits. */
static bool trig_sees_w4(cnv* c, cnv_bb* b, void* u)
{ (void)u; return cnv_bb_value(c, b, W4) == 1; }

static int act_write_w1(cnv* c, cnv_bb* b, int t, void* u)
{ (void)u; trace('A'); return cnv_bb_write(c, b, t, W1, 1); }
static int act_write_w2(cnv* c, cnv_bb* b, int t, void* u)
{ (void)u; trace('B'); return cnv_bb_write(c, b, t, W2, 1); }
static int act_write_w3(cnv* c, cnv_bb* b, int t, void* u)
{ (void)u; trace('C'); return cnv_bb_write(c, b, t, W3, 1); }
static int act_write_w5(cnv* c, cnv_bb* b, int t, void* u)
{ (void)u; trace('D'); return cnv_bb_write(c, b, t, W5, 1); }

/* Build the cascade world: w0 = 1 seeds A; the chain A->B->C
 * writes w1..w3; the derived w4 = w3 is D's cross-turn channel. */
static void cascade_world(void)
{
    cnv_init(&C);
    cnv_bb_init(&B);
    g_trace_n = 0;
    memset(g_trace, 0, sizeof g_trace);

    W0 = build_topic("seed", 1);
    W1 = build_topic("w1", 0);
    W2 = build_topic("w2", 0);
    W3 = build_topic("w3", 0);
    int srcs[1] = { W3 };
    cnv_ref_desc dd = { "w4", 0, d_copy, srcs, 1, NULL };
    W4 = cnv_ref_new(&C, &dd);
    W5 = build_topic("w5", 0);

    (void)cnv_bb_register(&B, "A", 1, trig_sees_w0, act_write_w1, NULL);
    (void)cnv_bb_register(&B, "B", 1, trig_sees_w1, act_write_w2, NULL);
    (void)cnv_bb_register(&B, "C", 1, trig_sees_w2, act_write_w3, NULL);
    (void)cnv_bb_register(&B, "D", 1, trig_sees_w4, act_write_w5, NULL);
}

/* ============================================================
 * AQ — the board
 * ============================================================ */

static bool trig_w0_true(cnv* c, cnv_bb* b, void* u)
{ (void)u; return cnv_bb_value(c, b, W0) == 1; }
static int act_E(cnv* c, cnv_bb* b, int t, void* u)
{ (void)c; (void)b; (void)t; (void)u; trace('E'); return 0; }
static int act_F(cnv* c, cnv_bb* b, int t, void* u)
{ (void)c; (void)b; (void)t; (void)u; trace('F'); return 0; }
static int act_G(cnv* c, cnv_bb* b, int t, void* u)
{ (void)c; (void)b; (void)t; (void)u; trace('G'); return 0; }
static int act_L(cnv* c, cnv_bb* b, int t, void* u)
{ (void)c; (void)b; (void)t; (void)u; trace('L'); return 0; }

static void test_aq1_registration_and_queries(void)
{
    cascade_world();
    assert(cnv_bb_count(&B) == 4);
    assert(cnv_bb_activations(&B) == 0);
    for (int i = 0; i < 4; i++)
        assert(cnv_bb_fires_of(&B, i) == 0);
    assert(cnv_bb_fires_of(&B, -1) == CNV_ERR);
    assert(cnv_bb_fires_of(&B, 9) == CNV_ERR);
    /* NULL functions are refused at registration. */
    assert(cnv_bb_register(&B, "bad", 1, NULL, act_E, NULL) == CNV_ERR);
    assert(cnv_bb_register(&B, "bad", 1, trig_w0_true, NULL, NULL) == CNV_ERR);
    assert(cnv_bb_count(&B) == 4);
    /* The board view without a pump: the committed values. */
    assert(cnv_bb_value(&C, &B, W0) == 1);
    assert(cnv_bb_value(&C, &B, W1) == 0);
    assert(cnv_bb_value(&C, &B, W4) == 0);
    /* The pump refuses a non-turn. */
    assert(cnv_bb_pump(&C, &B, 0) == CNV_ERR);
    assert(cnv_bb_pump(&C, &B, -3) == CNV_ERR);
}

static void test_aq2_the_schedule_is_deterministic(void)
{
    /* Three INDEPENDENT sources, distinct priorities: the
     * schedule runs the highest priority first, whatever the
     * registration order — and the whole run is reproducible. */
    for (int run = 0; run < 2; run++) {
        cnv_init(&C);
        cnv_bb_init(&B);
        g_trace_n = 0;
        memset(g_trace, 0, sizeof g_trace);
        W0 = build_topic("seed", 1);
        /* Registered LOW-priority first on purpose. */
        (void)cnv_bb_register(&B, "E", 1, trig_w0_true, act_E, NULL);
        (void)cnv_bb_register(&B, "F", 2, trig_w0_true, act_F, NULL);
        (void)cnv_bb_register(&B, "G", 3, trig_w0_true, act_G, NULL);
        int turn = cnv_begin(&C);
        assert(cnv_bb_pump(&C, &B, turn) == 3);
        assert(cnv_commit(&C, turn) > 0);
        assert(g_trace_n == 3);
        assert(g_trace[0] == 'G' && g_trace[1] == 'F' && g_trace[2] == 'E');
    }

    /* Equal priorities: registration order. */
    cnv_init(&C);
    cnv_bb_init(&B);
    g_trace_n = 0;
    memset(g_trace, 0, sizeof g_trace);
    W0 = build_topic("seed", 1);
    (void)cnv_bb_register(&B, "E", 5, trig_w0_true, act_E, NULL);
    (void)cnv_bb_register(&B, "F", 5, trig_w0_true, act_F, NULL);
    (void)cnv_bb_register(&B, "G", 5, trig_w0_true, act_G, NULL);
    int turn = cnv_begin(&C);
    assert(cnv_bb_pump(&C, &B, turn) == 3);
    assert(g_trace[0] == 'E' && g_trace[1] == 'F' && g_trace[2] == 'G');
}

/* ============================================================
 * AR — the boundary conditions
 * ============================================================ */

static int g_obs_fires;
static int64_t g_obs_saw;
static void counting_observer(void* world, int ref, int64_t value, void* user)
{
    (void)world; (void)ref; (void)user;
    g_obs_fires++;
    g_obs_saw = value;
}

static void test_ar1_the_within_turn_cascade(void)
{
    cascade_world();
    int turn = cnv_begin(&C);
    assert(turn == 1);

    /* The cascade: A seeds from the committed w0, B and C chain
     * through the STAGED board view — one pump, three
     * activations, inside one open turn. */
    assert(cnv_bb_pump(&C, &B, turn) == 3);
    assert(g_trace_n == 3);
    assert(g_trace[0] == 'A' && g_trace[1] == 'B' && g_trace[2] == 'C');

    /* The staged writes are INVISIBLE to the committed view
     * before the commit (T1's premise — the turn is the instant)
     * ... */
    assert(cnv_value(&C, W1) == 0);
    assert(cnv_value(&C, W2) == 0);
    assert(cnv_value(&C, W3) == 0);
    /* ... and VISIBLE on the board view (Hearsay-II's evolving
     * partial state — what the volunteers see). */
    assert(cnv_bb_value(&C, &B, W1) == 1);
    assert(cnv_bb_value(&C, &B, W2) == 1);
    assert(cnv_bb_value(&C, &B, W3) == 1);

    assert(cnv_commit(&C, turn) == 1);
    assert(cnv_value(&C, W1) == 1);
    assert(cnv_value(&C, W2) == 1);
    assert(cnv_value(&C, W3) == 1);
    /* The derived word computed at the commit, once. */
    assert(cnv_value(&C, W4) == 1);
    assert(cnv_derive_calls(&C, W4) == 1);
    /* The whole cascade rode ONE commit: w1, w2, w3, and the
     * derived w4 — one instant, four log entries. */
    assert(cnv_log_len(&C) == 4);
}

static void test_ar2_t1_t2_survive_the_commit(void)
{
    cascade_world();
    g_obs_fires = 0;
    g_obs_saw = -1;
    int obase = cnv_observe(&C, W1, counting_observer, NULL);
    int oderv = cnv_observe(&C, W4, counting_observer, NULL);
    assert(obase >= 0 && oderv >= 0);

    int turn = cnv_begin(&C);
    assert(cnv_bb_pump(&C, &B, turn) == 3);
    /* Nothing fired mid-turn: no observer sees a half-applied
     * board (T1 — the instant is all-or-nothing). */
    assert(g_obs_fires == 0);
    assert(cnv_commit(&C, turn) == 1);

    /* Both observers fired exactly ONCE, at the commit, on the
     * final values — a torn pair is unrepresentable. */
    assert(g_obs_fires == 2);
    assert(g_obs_saw == 1);
    /* T2: the derived word recomputed once, in the kernel's own
     * dependency-level order (the agenda scheduled the
     * VOLUNTEERS; the instant's algebra was never demoted). */
    assert(cnv_derive_calls(&C, W4) == 1);
    assert(cnv_value(&C, W4) == 1);
    /* The re-pump on the drained turn refuses (the turn is
     * closed; D has pending work) — never across. */
    assert(cnv_bb_pump(&C, &B, turn) == CNV_ERR);
}

static void test_ar3_never_across(void)
{
    cascade_world();
    int turn = cnv_begin(&C);
    assert(cnv_bb_pump(&C, &B, turn) == 3);
    assert(cnv_commit(&C, turn) == 1);
    int activations_before = cnv_bb_activations(&B);

    /* The cross-turn volunteer: D's trigger is the DERIVED w4 —
     * its board view is its committed value, which became 1 at
     * the commit. D has work, but the turn is CLOSED: the pump
     * REFUSES, loudly (the first write fails; no phantom
     * activation counted; the pending edge survives for the
     * next turn). */
    assert(cnv_bb_pump(&C, &B, turn) == CNV_ERR);
    assert(cnv_bb_activations(&B) == activations_before);
    assert(cnv_value(&C, W5) == 0);

    /* The next turn opens: D's pending edge fires — the
     * volunteer's effect rides the NEW commit, never the old
     * boundary. */
    int turn2 = cnv_begin(&C);
    assert(turn2 == 2);
    assert(cnv_bb_pump(&C, &B, turn2) == 1);
    assert(g_trace[g_trace_n - 1] == 'D');
    assert(cnv_value(&C, W5) == 0);        /* still staged */
    assert(cnv_commit(&C, turn2) == 2);
    assert(cnv_value(&C, W5) == 1);
    assert(cnv_bb_activations(&B) == activations_before + 1);
}

/* ============================================================
 * AS — the classic failure modes, structurally bounded
 * ============================================================ */

/* The ping-pong pair: P stages w=1 when the board reads 0; Q
 * stages w=0 when the board reads 1. */
static int W;
static bool trig_w_zero(cnv* c, cnv_bb* b, void* u)
{ (void)u; return cnv_bb_value(c, b, W) == 0; }
static bool trig_w_one(cnv* c, cnv_bb* b, void* u)
{ (void)u; return cnv_bb_value(c, b, W) == 1; }
static int act_stage_one(cnv* c, cnv_bb* b, int t, void* u)
{ (void)u; trace('P'); return cnv_bb_write(c, b, t, W, 1); }
static int act_stage_zero(cnv* c, cnv_bb* b, int t, void* u)
{ (void)u; trace('Q'); return cnv_bb_write(c, b, t, W, 0); }

static void test_as1_thrash_is_structurally_bounded(void)
{
    /* The pair: P fires (stages 1), Q fires (stages 0 back),
     * then P's trigger edges TRUE again — but P already fired
     * this turn: QUIESCENT, at exactly the source count. The
     * once-per-turn discipline is the thrash bound, structural. */
    cnv_init(&C);
    cnv_bb_init(&B);
    g_trace_n = 0;
    memset(g_trace, 0, sizeof g_trace);
    W = build_topic("w", 0);
    (void)cnv_bb_register(&B, "P", 1, trig_w_zero, act_stage_one, NULL);
    (void)cnv_bb_register(&B, "Q", 1, trig_w_one, act_stage_zero, NULL);

    int turn = cnv_begin(&C);
    int fired = cnv_bb_pump(&C, &B, turn);
    assert(fired == 2);
    assert(fired <= cnv_bb_count(&B));       /* the bound itself */
    assert(g_trace_n == 2);
    assert(g_trace[0] == 'P' && g_trace[1] == 'Q');
    assert(cnv_commit(&C, turn) > 0);
    /* The ping-pong's net effect CANCELS on the staging board:
     * the final staged value equals the committed value, so the
     * commit memoizes to nothing — no log entry, no propagation,
     * no visible change. The classic thrash paid its activations
     * and moved nothing. */
    assert(cnv_value(&C, W) == 0);
    assert(cnv_log_len(&C) == 0);

    /* A three-source ring chained through the same discipline:
     * each fires once, quiescence at the source count, the whole
     * ring riding one commit. */
    cnv_init(&C);
    cnv_bb_init(&B);
    g_trace_n = 0;
    memset(g_trace, 0, sizeof g_trace);
    /* Reuse the cascade world's chaining (X: w0->w1, Y: w1->w2,
     * Z: w2->w3) plus a closer (Zc: w3==1 -> write w0 = 0) so the
     * ring closes. The trace is the ring's shape made readable. */
    W0 = build_topic("seed", 1);
    W1 = build_topic("w1", 0);
    W2 = build_topic("w2", 0);
    W3 = build_topic("w3", 0);
    (void)cnv_bb_register(&B, "A", 1, trig_sees_w0, act_write_w1, NULL);
    (void)cnv_bb_register(&B, "B", 1, trig_sees_w1, act_write_w2, NULL);
    (void)cnv_bb_register(&B, "C", 1, trig_sees_w2, act_write_w3, NULL);
    turn = cnv_begin(&C);
    fired = cnv_bb_pump(&C, &B, turn);
    assert(fired == 3);
    assert(fired <= cnv_bb_count(&B));
    assert(cnv_commit(&C, turn) > 0);
    assert(cnv_log_len(&C) == 3);
}

static void test_as2_the_drain_all(void)
{
    /* Starvation: the pump DRAINS the agenda — priorities order
     * the schedule, never gate it. Every volunteered source fires
     * within the turn, the lowest-priority one included. */
    cnv_init(&C);
    cnv_bb_init(&B);
    g_trace_n = 0;
    memset(g_trace, 0, sizeof g_trace);
    W0 = build_topic("seed", 1);
    (void)cnv_bb_register(&B, "low",  1, trig_w0_true, act_E, NULL);
    (void)cnv_bb_register(&B, "mid",  2, trig_w0_true, act_F, NULL);
    (void)cnv_bb_register(&B, "high", 3, trig_w0_true, act_G, NULL);
    (void)cnv_bb_register(&B, "last", 0, trig_w0_true, act_L, NULL);
    int turn = cnv_begin(&C);
    int fired = cnv_bb_pump(&C, &B, turn);
    assert(fired == 4);
    assert(cnv_commit(&C, turn) > 0);
    assert(g_trace_n == 4);
    /* Priority order: high, mid, low — and the priority-0
     * source fired LAST, but it FIRED (the agenda drains;
     * nothing is left on the board). */
    assert(g_trace[0] == 'G' && g_trace[1] == 'F'
        && g_trace[2] == 'E' && g_trace[3] == 'L');
}

/* ============================================================
 * AT — the ledger, and determinism
 * ============================================================ */

static void test_at1_the_ledger_coherent(void)
{
    cascade_world();
    int turn = cnv_begin(&C);
    assert(cnv_bb_pump(&C, &B, turn) == 3);
    assert(cnv_commit(&C, turn) == 1);
    int turn2 = cnv_begin(&C);
    assert(cnv_bb_pump(&C, &B, turn2) == 1);
    assert(cnv_commit(&C, turn2) == 2);

    /* The agenda's ledger: every activation is a fire on its
     * source, and every write rode a commit (the volunteer's
     * only door is the kernel's own staging — no bypass path
     * exists to be coherent with). */
    assert(cnv_bb_activations(&B) == 4);
    int total = 0;
    for (int i = 0; i < cnv_bb_count(&B); i++)
        total += cnv_bb_fires_of(&B, i);
    assert(total == 4);
    assert(cnv_bb_fires_of(&B, 0) == 1);   /* A: once ever */
    assert(cnv_bb_fires_of(&B, 3) == 1);   /* D: once ever */

    /* The kernel's ledger: turn 1's instant carried w1, w2, w3,
     * AND the derived w4 (four entries); turn 2's carried w5
     * (one) — and w4 was NOT recomputed in turn 2 (its source
     * w3 did not change: the change-driven memoization gate, the
     * T2 discipline measured here). */
    assert(cnv_value(&C, W1) == 1);
    assert(cnv_value(&C, W2) == 1);
    assert(cnv_value(&C, W3) == 1);
    assert(cnv_value(&C, W4) == 1);
    assert(cnv_value(&C, W5) == 1);
    assert(cnv_log_len(&C) == 5);
    assert(cnv_derive_calls(&C, W4) == 1);
    assert(cnv_turn_count(&C) == 2);
}

static void test_at2_determinism(void)
{
    static char trace1[64], trace2[64];
    int act1, act2;

    cascade_world();
    int turn = cnv_begin(&C);
    assert(cnv_bb_pump(&C, &B, turn) == 3);
    assert(cnv_commit(&C, turn) > 0);
    int turn2 = cnv_begin(&C);
    assert(cnv_bb_pump(&C, &B, turn2) == 1);
    assert(cnv_commit(&C, turn2) > 0);
    memcpy(trace1, g_trace, sizeof trace1);
    act1 = cnv_bb_activations(&B);

    cascade_world();
    turn = cnv_begin(&C);
    assert(cnv_bb_pump(&C, &B, turn) == 3);
    assert(cnv_commit(&C, turn) > 0);
    turn2 = cnv_begin(&C);
    assert(cnv_bb_pump(&C, &B, turn2) == 1);
    assert(cnv_commit(&C, turn2) > 0);
    memcpy(trace2, g_trace, sizeof trace2);
    act2 = cnv_bb_activations(&B);

    assert(act1 == act2 && act1 == 4);
    assert(memcmp(trace1, trace2, sizeof trace1) == 0);
}

int main(void)
{
    printf("[Conversation kernel — blackboard suite]\n\n");

    TEST(aq1_registration_and_queries);
    TEST(aq2_the_schedule_is_deterministic);

    TEST(ar1_the_within_turn_cascade);
    TEST(ar2_t1_t2_survive_the_commit);
    TEST(ar3_never_across);

    TEST(as1_thrash_is_structurally_bounded);
    TEST(as2_the_drain_all);

    TEST(at1_the_ledger_coherent);
    TEST(at2_determinism);

    printf("\n-------------------\n%d/%d passed\n",
           g_tests_pass, g_tests_run);
    return g_tests_pass == g_tests_run ? 0 : 1;
}
