/*
 * test_cnv_epoch.c — theorems T4 + T5, falsified or held (ADR-0037,
 * the conversation kernel's epoch half — the T-W5 landing)
 *
 *   M — cross-validation: the arrangement agrees with the record on
 *       every (ref, turn) sample, under both policies, including the
 *       eager duplicate-turn case (two writes to one word inside one
 *       turn: the journal's rightmost == the scan's last-in-scan-order)
 *
 *   N — read-path independence, measured: a stable word's per-query
 *       journal work stays CONSTANT while the global log grows rung
 *       by rung (the theorem), while the degenerate scan path's
 *       per-query work grows with the log (the hazard class,
 *       demonstrated — the e1/e2 discipline: if the scan ever stops
 *       growing, T4 is claiming to remove a cost that does not exist)
 *
 *   O — write-path delta-proportionality, measured: per committed
 *       turn, propagation work (work_derives) is proportional to the
 *       turn's changed closure and independent of the log length
 *
 *   P — overflow honesty: a word that outgrows its journal drops its
 *       OLDEST entries (counted), and pre-horizon queries take the
 *       measured scan fallback; recent queries stay on the bounded
 *       journal path
 *
 * Build (or: make, in conv/):
 *   cc -std=c17 -I include tests/test_cnv_epoch.c src/cnv_core.c \
 *       -o build/test_cnv_epoch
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
    printf("OK\n");                                       \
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

/* Cross-validate the two read paths on one (ref, turn) sample — the
 * arrangement must agree with the record, always, or T4's correctness
 * story dies. */
static void xval(int ref, uint32_t turn)
{
    int64_t a = 0, b = 0;
    assert(cnv_value_at(&C, ref, turn, &a) == 0);
    assert(cnv_value_at_scan(&C, ref, turn, &b) == 0);
    if (a != b) {
        fprintf(stderr,
                "  xval MISMATCH ref=%d turn=%u journal=%lld scan=%lld\n",
                ref, turn, (long long)a, (long long)b);
    }
    assert(a == b);
}

/* One committed turn over one write; returns the turn. */
static int commit_write(int ref, int64_t value)
{
    int t = cnv_begin(&C);
    assert(t > 0);
    assert(cnv_write(&C, t, ref, value) == 0);
    assert(cnv_commit(&C, t) > 0);
    return t;
}

/* One committed turn over n writes; returns the turn's measured
 * propagation work (work_derives delta — T5's counter). */
static uint64_t turn_writes(const int* refs, const int64_t* vals, int n)
{
    uint64_t w0 = cnv_work_derives(&C);
    int t = cnv_begin(&C);
    assert(t > 0);
    for (int i = 0; i < n; i++) {
        assert(cnv_write(&C, t, refs[i], vals[i]) == 0);
    }
    assert(cnv_commit(&C, t) > 0);
    return cnv_work_derives(&C) - w0;
}

/* ============================================================
 * M — cross-validation (the arrangement vs the record)
 * ============================================================ */

static void test_m1_turn_policy_cross_validation(void)
{
    cnv_init(&C);
    /* a -> b (2a) -> c (2b); d + e -> f; z unrelated. */
    cnv_ref_desc a = { "a", 1, NULL, NULL, 0, NULL };
    cnv_ref_desc d = { "d", 0, NULL, NULL, 0, NULL };
    cnv_ref_desc e = { "e", 0, NULL, NULL, 0, NULL };
    cnv_ref_desc z = { "z", 9, NULL, NULL, 0, NULL };
    int ra = cnv_ref_new(&C, &a);
    int rd = cnv_ref_new(&C, &d);
    int re = cnv_ref_new(&C, &e);
    int rz = cnv_ref_new(&C, &z);
    int src_a[1] = { ra };
    cnv_ref_desc b = { "b", 0, derive_double, src_a, 1, NULL };
    int rb = cnv_ref_new(&C, &b);
    int src_b[1] = { rb };
    cnv_ref_desc c2 = { "c", 0, derive_double, src_b, 1, NULL };
    int rc = cnv_ref_new(&C, &c2);
    int src_de[2] = { rd, re };
    cnv_ref_desc f = { "f", 0, derive_sum, src_de, 2, NULL };
    int rf = cnv_ref_new(&C, &f);

    commit_write(ra, 3);
    commit_write(rd, 4);
    commit_write(re, 5);
    commit_write(ra, 10);
    commit_write(rz, 11);
    /* An empty turn is still a turn. */
    int t = cnv_begin(&C);
    assert(cnv_commit(&C, t) > 0);
    commit_write(ra, 1);
    commit_write(rz, 1);

    assert(cnv_turn_count(&C) == 8);

    /* Every word, every turn — the two paths must agree on all of it. */
    for (uint32_t turn = 0; turn <= 8; turn++) {
        xval(ra, turn); xval(rb, turn); xval(rc, turn);
        xval(rd, turn); xval(re, turn); xval(rf, turn);
        xval(rz, turn);
    }

    /* Spot pins. */
    int64_t out = 0;
    assert(cnv_value_at(&C, ra, 0, &out) == 0 && out == 1);  /* initial */
    assert(cnv_value_at(&C, ra, 1, &out) == 0 && out == 3);
    assert(cnv_value_at(&C, rb, 1, &out) == 0 && out == 6);
    assert(cnv_value_at(&C, rc, 4, &out) == 0 && out == 40);
    assert(cnv_value_at(&C, rf, 3, &out) == 0 && out == 9);
}

static void test_m2_eager_policy_cross_validation(void)
{
    cnv_init(&C);
    cnv_set_policy(&C, CNV_POLICY_EAGER);
    cnv_ref_desc a = { "a", 0, NULL, NULL, 0, NULL };
    cnv_ref_desc d = { "d", 0, NULL, NULL, 0, NULL };
    int ra = cnv_ref_new(&C, &a);
    int rd = cnv_ref_new(&C, &d);
    int src_ad[2] = { ra, rd };
    cnv_ref_desc f = { "f", 0, derive_sum, src_ad, 2, NULL };
    int rf = cnv_ref_new(&C, &f);

    /* One turn, three instants: mid-turn states ARE journaled (the
     * EAGER visibility, the demonstrated hazard class of the instant
     * suite — here pinned for the READ path). */
    int t = cnv_begin(&C);
    assert(cnv_write(&C, t, ra, 3) == 0);   /* instant: f = 3 */
    assert(cnv_write(&C, t, rd, 4) == 0);   /* instant: f = 7 */
    assert(cnv_write(&C, t, ra, 5) == 0);   /* instant: f = 9 */
    assert(cnv_commit(&C, t) == 1);

    for (uint32_t turn = 0; turn <= 1; turn++) {
        xval(ra, turn); xval(rd, turn); xval(rf, turn);
    }
    /* The duplicate-turn case: a's journal holds (1,3) then (1,5);
     * the rightmost wins — on both paths. */
    int64_t out = 0;
    assert(cnv_value_at(&C, ra, 1, &out) == 0 && out == 5);
    assert(cnv_value_at_scan(&C, ra, 1, &out) == 0 && out == 5);
    assert(cnv_value_at(&C, rf, 1, &out) == 0 && out == 9);
    assert(cnv_value_at(&C, ra, 0, &out) == 0 && out == 0);
}

static void test_m3_duplicate_turns_and_noops(void)
{
    cnv_init(&C);
    cnv_set_policy(&C, CNV_POLICY_EAGER);
    cnv_ref_desc a = { "a", 0, NULL, NULL, 0, NULL };
    int ra = cnv_ref_new(&C, &a);

    int t = cnv_begin(&C);
    assert(cnv_write(&C, t, ra, 1) == 0);   /* journal (1, 1) */
    assert(cnv_write(&C, t, ra, 2) == 0);   /* journal (1, 2) */
    assert(cnv_write(&C, t, ra, 2) == 0);   /* memoized no-op: NO entry */
    assert(cnv_write(&C, t, ra, 3) == 0);   /* journal (1, 3) */
    assert(cnv_commit(&C, t) == 1);

    assert(cnv_journal_len(&C, ra) == 3);
    assert(cnv_journal_dropped(&C, ra) == 0);
    assert(cnv_log_len(&C) == 3);           /* the record agrees */

    int64_t out = 0;
    assert(cnv_value_at(&C, ra, 1, &out) == 0 && out == 3);
    assert(cnv_value_at(&C, ra, 0, &out) == 0 && out == 0);
    xval(ra, 0);
    xval(ra, 1);
}

/* ============================================================
 * N — read-path independence, measured
 * ============================================================ */

static void test_n1_read_independent_of_log_length(void)
{
    cnv_init(&C);
    cnv_ref_desc w = { "w", 7, NULL, NULL, 0, NULL };
    cnv_ref_desc fil = { "filler", 0, NULL, NULL, 0, NULL };
    int rw = cnv_ref_new(&C, &w);
    int rf = cnv_ref_new(&C, &fil);

    commit_write(rw, 8);                     /* the one and only change */
    assert(cnv_journal_len(&C, rw) == 1);

    /* The ladder: grow the GLOBAL log via OTHER words, rung by rung.
     * The stable word's per-query journal work must stay constant;
     * the degenerate scan's must grow with the log. */
    uint64_t probes_at[4], scan_at[4];
    int n_log_at[4];

    for (int rung = 0; rung < 4; rung++) {
        for (int k = 0; k < 6; k++) {
            commit_write(rf, rung * 100 + k + 1);
        }
        n_log_at[rung] = cnv_log_len(&C);

        /* The journal path, measured. */
        uint64_t p0 = cnv_work_journal_probes(&C);
        int64_t out = 0;
        assert(cnv_value_at(&C, rw, cnv_turn_count(&C), &out) == 0);
        assert(out == 8);
        probes_at[rung] = cnv_work_journal_probes(&C) - p0;

        /* The degenerate scan path on the SAME query, measured. */
        uint64_t s0 = cnv_work_scan_visits(&C);
        assert(cnv_value_at_scan(&C, rw, cnv_turn_count(&C), &out) == 0);
        assert(out == 8);
        scan_at[rung] = cnv_work_scan_visits(&C) - s0;
    }

    /* The theorem: journal work constant across rungs... */
    for (int rung = 1; rung < 4; rung++) {
        assert(probes_at[rung] == probes_at[0]);
    }
    /* ...and at a depth-1 journal, exactly one probe. */
    assert(probes_at[0] == 1);

    /* The demonstrated hazard: the scan's per-query work equals the
     * whole log length (the stable word's entry is the FIRST, so the
     * backward scan walks everything) and grows rung by rung. If this
     * ever stops growing, T4 is claiming to remove a cost that does
     * not exist. */
    for (int rung = 0; rung < 4; rung++) {
        assert(scan_at[rung] == (uint64_t)n_log_at[rung]);
    }
    for (int rung = 1; rung < 4; rung++) {
        assert(scan_at[rung] > scan_at[rung - 1]);
    }
}

static void test_n2_read_constant_at_fixed_depth(void)
{
    cnv_init(&C);
    cnv_ref_desc w = { "w", 0, NULL, NULL, 0, NULL };
    cnv_ref_desc fil = { "filler", 0, NULL, NULL, 0, NULL };
    int rw = cnv_ref_new(&C, &w);
    int rf = cnv_ref_new(&C, &fil);

    /* A five-entry journal, then a frozen word. */
    for (int64_t v = 1; v <= 5; v++) {
        commit_write(rw, v * 10);
    }
    assert(cnv_journal_len(&C, rw) == 5);

    uint64_t first = 0;
    for (int rung = 0; rung < 4; rung++) {
        for (int k = 0; k < 5; k++) {
            commit_write(rf, rung * 10 + k + 1);
        }
        uint64_t p0 = cnv_work_journal_probes(&C);
        int64_t out = 0;
        assert(cnv_value_at(&C, rw, cnv_turn_count(&C), &out) == 0);
        assert(out == 50);
        uint64_t dp = cnv_work_journal_probes(&C) - p0;
        if (rung == 0) {
            first = dp;
            assert(first >= 1);
        } else {
            /* Constant across rungs while the log keeps growing. */
            assert(dp == first);
        }
        /* The residual, named and bounded: the word's OWN depth. */
        assert(dp <= 7);   /* floor(log2(CNV_MAX_JLOG)) + 1 */
    }
}

/* ============================================================
 * O — write-path delta-proportionality, measured
 * ============================================================ */

static void test_o1_recompute_independent_of_log_length(void)
{
    cnv_init(&C);
    cnv_ref_desc a = { "a", 0, NULL, NULL, 0, NULL };
    cnv_ref_desc fil = { "filler", 0, NULL, NULL, 0, NULL };
    int ra = cnv_ref_new(&C, &a);
    int rf = cnv_ref_new(&C, &fil);
    int src_a[1] = { ra };
    cnv_ref_desc b = { "b", 0, derive_double, src_a, 1, NULL };
    int rb = cnv_ref_new(&C, &b);
    int src_b[1] = { rb };
    cnv_ref_desc c2 = { "c", 0, derive_double, src_b, 1, NULL };
    int rc = cnv_ref_new(&C, &c2);
    (void)rb; (void)rc;

    /* Regime A: three measured turns on a short log. */
    uint64_t regime_a[3];
    for (int i = 0; i < 3; i++) {
        uint64_t w0 = cnv_work_derives(&C);
        commit_write(ra, (i + 1) * 2);
        regime_a[i] = cnv_work_derives(&C) - w0;
        assert(regime_a[i] == 2);   /* b and c — the changed closure */
    }

    /* Fill the log with unrelated turns (40 more entries). */
    for (int i = 0; i < 40; i++) {
        commit_write(rf, i + 1);
    }
    int log_mid = cnv_log_len(&C);
    assert(log_mid == 49);

    /* Regime B: the SAME three turns on a much longer log — the
     * per-turn propagation work must not move. */
    uint64_t regime_b[3];
    for (int i = 0; i < 3; i++) {
        uint64_t w0 = cnv_work_derives(&C);
        commit_write(ra, 100 + i);
        regime_b[i] = cnv_work_derives(&C) - w0;
        assert(regime_b[i] == regime_a[i]);
    }
    assert(cnv_log_len(&C) == 58);
}

static void test_o2_recompute_delta_proportional(void)
{
    cnv_init(&C);
    cnv_ref_desc a = { "a", 0, NULL, NULL, 0, NULL };
    cnv_ref_desc d = { "d", 0, NULL, NULL, 0, NULL };
    cnv_ref_desc e = { "e", 0, NULL, NULL, 0, NULL };
    cnv_ref_desc zz = { "z", 0, NULL, NULL, 0, NULL };
    int ra = cnv_ref_new(&C, &a);
    int rd = cnv_ref_new(&C, &d);
    int re = cnv_ref_new(&C, &e);
    int rz = cnv_ref_new(&C, &zz);
    int src_a[1] = { ra };
    cnv_ref_desc b = { "b", 0, derive_double, src_a, 1, NULL };
    int rb = cnv_ref_new(&C, &b);
    int src_b[1] = { rb };
    cnv_ref_desc c2 = { "c", 0, derive_double, src_b, 1, NULL };
    int rc = cnv_ref_new(&C, &c2);
    int src_de[2] = { rd, re };
    cnv_ref_desc f = { "f", 0, derive_sum, src_de, 2, NULL };
    int rf = cnv_ref_new(&C, &f);
    (void)rb; (void)rc; (void)rf;

    /* Per-turn propagation work == the derived words inside the
     * turn's changed closure — the delta, not the world, not the log. */
    { int r[1] = { ra };    int64_t v[1] = { 1 };
      assert(turn_writes(r, v, 1) == 2); }   /* b, c            */
    { int r[2] = { rd, re }; int64_t v[2] = { 1, 2 };
      assert(turn_writes(r, v, 2) == 1); }   /* f               */
    { int r[3] = { ra, rd, re }; int64_t v[3] = { 5, 3, 4 };
      assert(turn_writes(r, v, 3) == 3); }   /* b, c, f         */
    { int r[1] = { rz };    int64_t v[1] = { 9 };
      assert(turn_writes(r, v, 1) == 0); }   /* z has no closure */
    { int r[1] = { rz };    int64_t v[1] = { 9 };
      /* same value again: the memoized no-op turn */
      assert(turn_writes(r, v, 1) == 0); }
    assert(turn_writes(NULL, NULL, 0) == 0); /* the empty move   */
}

/* ============================================================
 * P — overflow honesty (the horizon)
 * ============================================================ */

static void test_p1_overflow_horizon_fallback(void)
{
    cnv_init(&C);
    cnv_ref_desc w = { "w", 0, NULL, NULL, 0, NULL };
    int rw = cnv_ref_new(&C, &w);

    /* CNV_MAX_JLOG + 6 changes: the journal caps at 64, drops 6. */
    for (int64_t v = 1; v <= CNV_MAX_JLOG + 6; v++) {
        commit_write(rw, v);
    }
    assert(cnv_turn_count(&C) == (uint32_t)(CNV_MAX_JLOG + 6));
    assert(cnv_journal_len(&C, rw) == CNV_MAX_JLOG);
    assert(cnv_journal_dropped(&C, rw) == 6);

    int64_t out = 0;
    uint64_t p0, s0;

    /* A RECENT query: the journal path, bounded, NO scan fallback. */
    p0 = cnv_work_journal_probes(&C);
    s0 = cnv_work_scan_visits(&C);
    assert(cnv_value_at(&C, rw, CNV_MAX_JLOG + 6, &out) == 0);
    assert(out == CNV_MAX_JLOG + 6);
    assert(cnv_work_journal_probes(&C) - p0 <= 7);   /* floor(log2 64)+1 */
    assert(cnv_work_scan_visits(&C) - s0 == 0);      /* no fallback      */

    /* The boundary: t == the first SURVIVING entry's turn — the
     * journal path (t >= j[0].turn), no fallback. */
    s0 = cnv_work_scan_visits(&C);
    assert(cnv_value_at(&C, rw, 7, &out) == 0 && out == 7);
    assert(cnv_work_scan_visits(&C) - s0 == 0);

    /* A PRE-HORIZON query: only the record can witness it — the
     * scan fallback engaged, measured, and agreeing. */
    s0 = cnv_work_scan_visits(&C);
    assert(cnv_value_at(&C, rw, 3, &out) == 0 && out == 3);
    assert(cnv_work_scan_visits(&C) > s0);
    xval(rw, 3);    /* the fallback's answer is the record's answer */
    xval(rw, 6);    /* the last dropped turn */
    xval(rw, 8);    /* the first post-horizon span */
}

static void test_p2_no_drop_pre_change_initial(void)
{
    cnv_init(&C);
    cnv_ref_desc w = { "w", 42, NULL, NULL, 0, NULL };
    cnv_ref_desc fil = { "filler", 0, NULL, NULL, 0, NULL };
    int rw = cnv_ref_new(&C, &w);
    int rf = cnv_ref_new(&C, &fil);

    for (int i = 0; i < 3; i++) {
        commit_write(rf, i + 1);        /* turns 1..3: filler only */
    }
    commit_write(rw, 50);                /* turn 4: the first change */

    int64_t out = 0;
    /* The complete-journal initial path: no probes, no scan. */
    uint64_t p0 = cnv_work_journal_probes(&C);
    uint64_t s0 = cnv_work_scan_visits(&C);
    assert(cnv_value_at(&C, rw, 0, &out) == 0 && out == 42);
    assert(cnv_value_at(&C, rw, 3, &out) == 0 && out == 42);
    assert(cnv_work_journal_probes(&C) - p0 == 0);
    assert(cnv_work_scan_visits(&C) - s0 == 0);
    assert(cnv_journal_dropped(&C, rw) == 0);

    /* After the change: the journal path, one probe. */
    assert(cnv_value_at(&C, rw, 4, &out) == 0 && out == 50);
    assert(cnv_work_journal_probes(&C) - p0 == 1);
}

/* ============================================================
 * main
 * ============================================================ */

int main(void)
{
    printf("[Conversation kernel — epoch suite]\n\n");

    TEST(m1_turn_policy_cross_validation);
    TEST(m2_eager_policy_cross_validation);
    TEST(m3_duplicate_turns_and_noops);
    TEST(n1_read_independent_of_log_length);
    TEST(n2_read_constant_at_fixed_depth);
    TEST(o1_recompute_independent_of_log_length);
    TEST(o2_recompute_delta_proportional);
    TEST(p1_overflow_horizon_fallback);
    TEST(p2_no_drop_pre_change_initial);

    printf("\n-------------------\n%d/%d passed\n",
           g_tests_pass, g_tests_run);
    return g_tests_pass == g_tests_run ? 0 : 1;
}
