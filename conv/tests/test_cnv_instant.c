/*
 * test_cnv_instant.c — the theorems T1 + T2, falsified or held
 * (ADR-0035, the conversation kernel's instant half)
 *
 *   A — the turn contract: one write, one fire; and the theorem's
 *       core: TWO writes in ONE turn become visible TOGETHER — an
 *       observer of two words can never see a half-applied pair
 *
 *   B — glitch-free diamonds: A,B -> C recomputes C exactly once
 *       per turn (the multi-source double-fire class, killed)
 *
 *   C — level order: chain A -> B -> C fires in dependency order,
 *       each observer once, strictly after all values are final
 *
 *   D — change-driven memoization: untouched words do not
 *       recompute, do not fire, do not log
 *
 *   E — the degenerate case: CNV_POLICY_EAGER (the shipping
 *       engine's per-write push shape) runs the SAME instant cycle
 *       once per write — and reproduces exactly the hazard class
 *       T1/T2 make unrepresentable: torn pairs and double derives.
 *       If E ever stops tearing, the theorem is vacuous.
 *
 *   F — time travel: value_at reads the committed state of any
 *       turn (the instant log as the conversation's record)
 *
 *   G — the turn lifecycle contract: bad ids, derived-write
 *       rejection, double-write dedup, unobserve
 *
 *   H — the read-only view (ADR-0049, the code review's
 *       disposition): every PURE query is callable through a
 *       const cnv* — the "pure queries" claim made a compile-time
 *       fact — while the two instrumented queries (value_at and
 *       its scan fallback) stay mutable-side by design: reading
 *       history through them IS the measurement, and the const
 *       view reads the counters they advance.
 *
 * Build (or: make, in conv/):
 *   cc -std=c17 -I include tests/test_cnv_instant.c src/cnv_core.c \
 *       -o build/test_cnv_instant
 */
#define _POSIX_C_SOURCE 200809L
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "planex/cnv.h"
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

/* --- fixtures ------------------------------------------------ */

static void derive_sum(const int64_t* src, int n, int64_t* out, void* user)
{
    (void)user;
    int64_t s = 0;
    for (int i = 0; i < n; i++) s += src[i];
    *out = s;
}

static void derive_double(const int64_t* src, int n, int64_t* out, void* user)
{
    (void)user; (void)n;
    *out = src[0] * 2;
}

/* The pair-recording observer: on fire, reads BOTH words' committed
 * values from the world. T1 says the pair is always (final, final);
 * EAGER says the first fire reads (final, stale). */
typedef struct { int self; int other; } pair_view_t;

typedef struct { int64_t self_v; int64_t other_v; } pair_t;
static pair_t g_pairs[8];
static int    g_pairs_n;

static void pair_observer(void* world, int ref, int64_t value, void* user)
{
    (void)ref; (void)value;
    cnv* c = (cnv*)world;
    const pair_view_t* pv = (const pair_view_t*)user;
    if (g_pairs_n < 8) {
        g_pairs[g_pairs_n].self_v  = cnv_value(c, pv->self);
        g_pairs[g_pairs_n].other_v = cnv_value(c, pv->other);
        g_pairs_n++;
    }
}

/* The sequence observer: appends the ref it fired for (level order). */
static int g_seq[8];
static int g_seq_n;

static void seq_observer(void* world, int ref, int64_t value, void* user)
{
    (void)world; (void)value; (void)user;
    if (g_seq_n < 8) g_seq[g_seq_n++] = ref;
}

static void fire_counter(void* world, int ref, int64_t value, void* user)
{
    (void)world; (void)ref; (void)value; (void)user;
}

/* Build the a/b/c chain: a base, b = 2a, c = 2b. Returns nothing;
 * indices are 0,1,2 by construction. */
static void build_chain(void)
{
    cnv_ref_desc a = { "a", 0, NULL, NULL, 0, NULL };
    int src_a[1] = { 0 };
    cnv_ref_desc b = { "b", 0, derive_double, src_a, 1, NULL };
    int src_b[1] = { 1 };
    cnv_ref_desc c = { "c", 0, derive_double, src_b, 1, NULL };
    assert(cnv_ref_new(&C, &a) == 0);
    assert(cnv_ref_new(&C, &b) == 1);
    assert(cnv_ref_new(&C, &c) == 2);
}

/* ============================================================
 * A — the turn contract
 * ============================================================ */

static void test_a1_single_write_single_fire(void)
{
    cnv_init(&C);
    cnv_ref_desc x = { "x", 0, NULL, NULL, 0, NULL };
    int rx = cnv_ref_new(&C, &x);
    int ob = cnv_observe(&C, rx, fire_counter, NULL);

    int t = cnv_begin(&C);
    assert(t == 1);
    assert(cnv_write(&C, t, rx, 5) == 0);
    assert(cnv_commit(&C, t) == 1);

    assert(cnv_value(&C, rx) == 5);
    assert(cnv_observer_fires(&C, ob) == 1);
    assert(cnv_turn_count(&C) == 1);
}

/* Build the torn-pair demonstration: x, y bases and total = x+y.
 * The observer watches the TOTAL and reads (x, y) at fire time —
 * the aggregate channel is exactly what tears in a per-write push
 * engine (an a11y announcement of a total, a status line). */
static int build_pair_world(int* px, int* py, int* ptotal)
{
    cnv_ref_desc x = { "x", 0, NULL, NULL, 0, NULL };
    cnv_ref_desc y = { "y", 0, NULL, NULL, 0, NULL };
    *px = cnv_ref_new(&C, &x);
    *py = cnv_ref_new(&C, &y);
    int src[2] = { *px, *py };
    cnv_ref_desc tot = { "total", 0, derive_sum, src, 2, NULL };
    *ptotal = cnv_ref_new(&C, &tot);
    assert(*ptotal > *py && *py > *px);
    return 0;
}

static void test_a2_two_writes_one_instant(void)
{
    cnv_init(&C);
    g_pairs_n = 0;
    int rx, ry, rt;
    assert(build_pair_world(&rx, &ry, &rt) == 0);

    pair_view_t pv = { rx, ry };
    int ob = cnv_observe(&C, rt, pair_observer, &pv);
    assert(ob >= 0);

    int t = cnv_begin(&C);
    assert(cnv_write(&C, t, rx, 5) == 0);
    assert(cnv_write(&C, t, ry, 7) == 0);
    assert(cnv_commit(&C, t) == 1);

    /* T1: the total's channel fired exactly ONCE, and the pair it
     * read is (5, 7) — never (5, 0), never (0, 7). The half-applied
     * pair is not mitigated; it is unrepresentable. */
    assert(cnv_value(&C, rt) == 12);
    assert(cnv_observer_fires(&C, ob) == 1);
    assert(g_pairs_n == 1);
    assert(g_pairs[0].self_v == 5 && g_pairs[0].other_v == 7);
}

/* ============================================================
 * B — glitch-free diamonds
 * ============================================================ */

static void test_b1_diamond_derives_once(void)
{
    cnv_init(&C);
    cnv_ref_desc a = { "a", 0, NULL, NULL, 0, NULL };
    cnv_ref_desc b = { "b", 0, NULL, NULL, 0, NULL };
    assert(cnv_ref_new(&C, &a) == 0);
    assert(cnv_ref_new(&C, &b) == 1);
    int src[2] = { 0, 1 };
    cnv_ref_desc c = { "c", 0, derive_sum, src, 2, NULL };
    assert(cnv_ref_new(&C, &c) == 2);

    int t = cnv_begin(&C);
    assert(cnv_write(&C, t, 0, 3) == 0);
    assert(cnv_write(&C, t, 1, 4) == 0);
    assert(cnv_commit(&C, t) == 1);

    /* T2: C recomputed EXACTLY once for the two-source turn. */
    assert(cnv_derive_calls(&C, 2) == 1);
    assert(cnv_value(&C, 2) == 7);
}

static void test_b2_diamond_observer_once(void)
{
    cnv_init(&C);
    cnv_ref_desc a = { "a", 0, NULL, NULL, 0, NULL };
    cnv_ref_desc b = { "b", 0, NULL, NULL, 0, NULL };
    assert(cnv_ref_new(&C, &a) == 0);
    assert(cnv_ref_new(&C, &b) == 1);
    int src[2] = { 0, 1 };
    cnv_ref_desc c = { "c", 0, derive_sum, src, 2, NULL };
    assert(cnv_ref_new(&C, &c) == 2);

    int ob = cnv_observe(&C, 2, fire_counter, NULL);

    int t = cnv_begin(&C);
    assert(cnv_write(&C, t, 0, 10) == 0);
    assert(cnv_write(&C, t, 1, 20) == 0);
    assert(cnv_commit(&C, t) == 1);

    assert(cnv_value(&C, 2) == 30);
    assert(cnv_observer_fires(&C, ob) == 1);
}

/* ============================================================
 * C — level order
 * ============================================================ */

static void test_c1_chain_level_order(void)
{
    cnv_init(&C);
    g_seq_n = 0;
    build_chain();

    assert(cnv_observe(&C, 0, seq_observer, NULL) >= 0);
    assert(cnv_observe(&C, 1, seq_observer, NULL) >= 1);
    assert(cnv_observe(&C, 2, seq_observer, NULL) >= 2);

    int t = cnv_begin(&C);
    assert(cnv_write(&C, t, 0, 2) == 0);
    assert(cnv_commit(&C, t) == 1);

    assert(cnv_value(&C, 1) == 4);
    assert(cnv_value(&C, 2) == 8);

    /* The three observers fired in dependency-level order: a
     * (level 0), then b (level 1), then c (level 2) — each once,
     * all after every value in the turn was final. */
    assert(g_seq_n == 3);
    assert(g_seq[0] == 0 && g_seq[1] == 1 && g_seq[2] == 2);
}

/* ============================================================
 * D — change-driven memoization
 * ============================================================ */

static void test_d1_memoization(void)
{
    cnv_init(&C);
    build_chain();                    /* a, b=2a, c=2b */
    cnv_ref_desc z = { "z", 0, NULL, NULL, 0, NULL };
    int rz = cnv_ref_new(&C, &z);     /* unrelated word */
    assert(rz == 3);

    int ob_b = cnv_observe(&C, 1, fire_counter, NULL);
    int log_len_after_t1;

    int t1 = cnv_begin(&C);
    assert(cnv_write(&C, t1, 0, 3) == 0);
    assert(cnv_commit(&C, t1) == 1);
    assert(cnv_value(&C, 1) == 6);
    assert(cnv_derive_calls(&C, 1) == 1);
    assert(cnv_observer_fires(&C, ob_b) == 1);
    log_len_after_t1 = cnv_log_len(&C);

    /* Turn 2: an unrelated word changes — b must NOT recompute,
     * fire, or log. */
    int t2 = cnv_begin(&C);
    assert(cnv_write(&C, t2, rz, 9) == 0);
    assert(cnv_commit(&C, t2) == 2);
    assert(cnv_derive_calls(&C, 1) == 1);
    assert(cnv_observer_fires(&C, ob_b) == 1);
    assert(cnv_log_len(&C) == log_len_after_t1 + 1);  /* only z */

    /* Turn 3: writing a's CURRENT value again is a no-op —
     * memoization down to the base write. */
    int t3 = cnv_begin(&C);
    assert(cnv_write(&C, t3, 0, 3) == 0);
    assert(cnv_commit(&C, t3) == 3);
    assert(cnv_derive_calls(&C, 1) == 1);
    assert(cnv_observer_fires(&C, ob_b) == 1);
    assert(cnv_log_len(&C) == log_len_after_t1 + 1);
}

/* ============================================================
 * E — the degenerate case: EAGER reproduces the hazard class
 * ============================================================ */

static void test_e1_eager_tears(void)
{
    cnv_init(&C);
    g_pairs_n = 0;
    cnv_set_policy(&C, CNV_POLICY_EAGER);
    int rx, ry, rt;
    assert(build_pair_world(&rx, &ry, &rt) == 0);

    pair_view_t pv = { rx, ry };
    int ob = cnv_observe(&C, rt, pair_observer, &pv);
    assert(ob >= 0);

    int t = cnv_begin(&C);
    assert(cnv_write(&C, t, rx, 5) == 0);   /* fires NOW: (5, 0) */
    assert(cnv_write(&C, t, ry, 7) == 0);   /* fires NOW: (5, 7) */
    assert(cnv_commit(&C, t) == 1);

    /* The shipping engine's shape: the aggregate channel fired twice
     * and the FIRST fire read the half-applied pair (5, 0). Under
     * the turn policy this pair is unrepresentable (test a2). If
     * this assertion ever fails, T1 is claiming to remove a hazard
     * that does not exist. */
    assert(cnv_observer_fires(&C, ob) == 2);
    assert(g_pairs_n == 2);
    assert(g_pairs[0].self_v == 5 && g_pairs[0].other_v == 0);
    assert(g_pairs[1].self_v == 5 && g_pairs[1].other_v == 7);
}

static void test_e2_eager_double_derives(void)
{
    cnv_init(&C);
    cnv_set_policy(&C, CNV_POLICY_EAGER);
    cnv_ref_desc a = { "a", 0, NULL, NULL, 0, NULL };
    cnv_ref_desc b = { "b", 0, NULL, NULL, 0, NULL };
    assert(cnv_ref_new(&C, &a) == 0);
    assert(cnv_ref_new(&C, &b) == 1);
    int src[2] = { 0, 1 };
    cnv_ref_desc c = { "c", 0, derive_sum, src, 2, NULL };
    assert(cnv_ref_new(&C, &c) == 2);

    int t = cnv_begin(&C);
    assert(cnv_write(&C, t, 0, 3) == 0);   /* c derives: 3 */
    assert(cnv_write(&C, t, 1, 4) == 0);   /* c derives again: 7 */
    assert(cnv_commit(&C, t) == 1);

    assert(cnv_value(&C, 2) == 7);
    /* The multi-source double-fire: per-write propagation derives
     * C once per source change (the class test b1 kills). */
    assert(cnv_derive_calls(&C, 2) == 2);
}

/* ============================================================
 * F — time travel (the instant log)
 * ============================================================ */

static void test_f1_value_at_turns(void)
{
    cnv_init(&C);
    cnv_ref_desc x = { "x", 0, NULL, NULL, 0, NULL };
    int rx = cnv_ref_new(&C, &x);
    int src[1] = { rx };
    cnv_ref_desc y = { "y", 0, derive_double, src, 1, NULL };
    assert(cnv_ref_new(&C, &y) == 1);

    for (int64_t v = 1; v <= 3; v++) {
        int t = cnv_begin(&C);
        assert(cnv_write(&C, t, rx, v) == 0);
        assert(cnv_commit(&C, t) >= 1);
    }

    int64_t out = 0;
    assert(cnv_value_at(&C, rx, 0, &out) == 0 && out == 0);
    assert(cnv_value_at(&C, rx, 1, &out) == 0 && out == 1);
    assert(cnv_value_at(&C, rx, 2, &out) == 0 && out == 2);
    assert(cnv_value_at(&C, rx, 3, &out) == 0 && out == 3);

    /* The derived word's committed state at each turn. */
    assert(cnv_value_at(&C, 1, 2, &out) == 0 && out == 4);
    assert(cnv_value_at(&C, 1, 3, &out) == 0 && out == 6);
}

static void test_f2_value_at_untouched(void)
{
    cnv_init(&C);
    cnv_ref_desc x = { "x", 5, NULL, NULL, 0, NULL };
    cnv_ref_desc z = { "z", 42, NULL, NULL, 0, NULL };
    int rx = cnv_ref_new(&C, &x);
    int rz = cnv_ref_new(&C, &z);

    int t = cnv_begin(&C);
    assert(cnv_write(&C, t, rx, 6) == 0);
    assert(cnv_commit(&C, t) == 1);

    int64_t out = 0;
    assert(cnv_value_at(&C, rz, 1, &out) == 0 && out == 42);
    assert(cnv_value_at(&C, rz, 0, &out) == 0 && out == 42);
}

/* ============================================================
 * G — the turn lifecycle contract
 * ============================================================ */

static void test_g1_turn_contract(void)
{
    cnv_init(&C);
    cnv_ref_desc a = { "a", 0, NULL, NULL, 0, NULL };
    int ra = cnv_ref_new(&C, &a);
    int src[1] = { ra };
    cnv_ref_desc b = { "b", 0, derive_double, src, 1, NULL };
    int rb = cnv_ref_new(&C, &b);

    /* No open turn: writes rejected. */
    assert(cnv_write(&C, 1, ra, 5) == CNV_ERR);

    /* Wrong turn id: rejected. */
    int t = cnv_begin(&C);
    assert(cnv_write(&C, t + 1, ra, 5) == CNV_ERR);

    /* A derived word is read-only: writing it is a category
     * error, not a silent overwrite of the fold. */
    assert(cnv_write(&C, t, rb, 5) == CNV_ERR);

    /* Bad ids on commit. */
    assert(cnv_commit(&C, t + 1) == CNV_ERR);
    assert(cnv_commit(&C, t) == 1);
    assert(cnv_commit(&C, t) == CNV_ERR);   /* already closed */
}

static void test_g2_double_write_dedup(void)
{
    cnv_init(&C);
    cnv_ref_desc x = { "x", 0, NULL, NULL, 0, NULL };
    int rx = cnv_ref_new(&C, &x);
    int ob = cnv_observe(&C, rx, fire_counter, NULL);

    int t = cnv_begin(&C);
    assert(cnv_write(&C, t, rx, 5) == 0);
    assert(cnv_write(&C, t, rx, 9) == 0);   /* last write wins */
    assert(cnv_commit(&C, t) == 1);

    assert(cnv_value(&C, rx) == 9);
    assert(cnv_observer_fires(&C, ob) == 1);
    assert(cnv_log_len(&C) == 1);           /* one entry, final value */
}

static void test_g3_unobserve(void)
{
    cnv_init(&C);
    cnv_ref_desc x = { "x", 0, NULL, NULL, 0, NULL };
    int rx = cnv_ref_new(&C, &x);
    int ob = cnv_observe(&C, rx, fire_counter, NULL);

    int t1 = cnv_begin(&C);
    assert(cnv_write(&C, t1, rx, 1) == 0);
    assert(cnv_commit(&C, t1) == 1);
    assert(cnv_observer_fires(&C, ob) == 1);

    cnv_unobserve(&C, ob);
    assert(cnv_observer_fires(&C, ob) == CNV_ERR);

    int t2 = cnv_begin(&C);
    assert(cnv_write(&C, t2, rx, 2) == 0);
    assert(cnv_commit(&C, t2) == 2);
    /* The unobserved turn fired nothing. */
}

/* ============================================================
 * H — the read-only view (ADR-0049)
 * ============================================================ */

/* One scene, then EVERY pure query read through a const cnv*: the
 * word layer, the protocol layer, and the ledgers. The compile is
 * the claim — a query that mutates cannot take a const view — and
 * the asserts keep the view honest (each returns the scene's own
 * value, not a lucky initial state). The two instrumented queries
 * are exercised through the MUTABLE pointer on purpose: the
 * carve-out's own demonstration (the query advances the work
 * counter; the const view reads what it advanced). */
static void test_h1_the_read_only_view(void)
{
    cnv_init(&C);
    cnv_ref_desc x = { "x", 0, NULL, NULL, 0, NULL };
    int rx = cnv_ref_new(&C, &x);
    int src_x[1] = { rx };
    cnv_ref_desc d = { "d", 0, derive_sum, src_x, 1, NULL };
    int rd = cnv_ref_new(&C, &d);
    int ob = cnv_observe(&C, rx, fire_counter, NULL);

    /* One committed turn: x -> 5, d recomputes to 5. */
    int t = cnv_begin(&C);
    assert(cnv_write(&C, t, rx, 5) == 0);
    assert(cnv_commit(&C, t) == 1);

    /* One protocol cycle on x: offer 10, contest 7, self-repair 7,
     * agreement. */
    assert(cnv_utter(&C, rx, 10) == 0);
    assert(cnv_uptake(&C, rx, 7) == 3);   /* the mismatch debits 3 */
    assert(cnv_ground_of(&C, rx) == CNV_CONTESTED);
    assert(cnv_repair(&C, rx, 7) == 0);   /* self-repair, any claim */
    assert(cnv_uptake(&C, rx, 7) == 0);   /* demonstrated == claimed */

    /* The read-only view. */
    const cnv* ro = &C;

    /* Word layer. */
    assert(cnv_value(ro, rx) == 5);
    assert(strcmp(cnv_ref_name(ro, rx), "x") == 0);
    assert(cnv_level(ro, rx) == 0);
    assert(!cnv_is_derived(ro, rx));
    assert(cnv_is_derived(ro, rd));
    assert(cnv_derive_calls(ro, rd) == 1);
    assert(cnv_journal_len(ro, rx) == 1);
    assert(cnv_journal_dropped(ro, rx) == 0);
    assert(cnv_observer_fires(ro, ob) == 1);
    assert(cnv_turn_count(ro) == 1);
    assert(cnv_log_len(ro) == 2);         /* x and d both changed */

    /* Protocol layer. */
    assert(cnv_ground_of(ro, rx) == CNV_GROUNDED);
    assert(cnv_claim(ro, rx) == 7);
    assert(cnv_repairs_of(ro, rx) == 1);
    assert(cnv_offerer_of(ro, rx) == CNV_PARTY_A);
    assert(cnv_deferrals_of(ro, rx) == 0);
    assert(cnv_validity_of(ro, rx) == CNV_VALIDITY_TRUTH);
    assert(cnv_impasse_of(ro, rx) == CNV_IMPASSE_CONFLICT);

    /* The ledgers. */
    assert(cnv_surprise_total(ro) == 3);
    assert(cnv_uptake_count(ro) == 2);
    assert(cnv_repair_count(ro) == 1);
    assert(cnv_breakdown_count(ro) == 1);
    assert(cnv_repair_deferrals(ro) == 0);
    assert(cnv_other_repair_rejects(ro) == 0);
    assert(cnv_claim_mismatch_rejects(ro) == 0);
    assert(cnv_withdraw_count(ro) == 0);

    /* The instrumented half of the contract: value_at cannot take
     * the view (this line is the carve-out, lived), and its work
     * is visible through the view that may only read. */
    uint64_t probes_before = cnv_work_journal_probes(ro);
    int64_t at1 = 0;
    assert(cnv_value_at(&C, rx, 1, &at1) == 0 && at1 == 5);
    assert(cnv_work_journal_probes(ro) == probes_before + 1);
    assert(cnv_work_scan_visits(ro) == 0);   /* journal path, no scan */
    assert(cnv_work_derives(ro) == 1);
}

/* ============================================================
 * main
 * ============================================================ */

int main(void)
{
    printf("[Conversation kernel — instant suite]\n\n");

    TEST(a1_single_write_single_fire);
    TEST(a2_two_writes_one_instant);
    TEST(b1_diamond_derives_once);
    TEST(b2_diamond_observer_once);
    TEST(c1_chain_level_order);
    TEST(d1_memoization);
    TEST(e1_eager_tears);
    TEST(e2_eager_double_derives);
    TEST(f1_value_at_turns);
    TEST(f2_value_at_untouched);
    TEST(g1_turn_contract);
    TEST(g2_double_write_dedup);
    TEST(g3_unobserve);
    TEST(h1_the_read_only_view);

    printf("\n-------------------\n%d/%d passed\n",
           g_tests_pass, g_tests_run);
    return g_tests_pass == g_tests_run ? 0 : 1;
}
