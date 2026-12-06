/*
 * test_cnv_repair.c — theorem T6 falsified or held: the repair order
 * as a measured cost structure (ADR-0041, the T-W1 landing — the web
 * excavation's first registered protocol-layer arm under ADR-0040's
 * layer mapping)
 *
 *   Q — the slot order: under SELF_FIRST (the default, the 1977
 *       preference for self-correction) the offerer's re-offer is
 *       accepted and the other party's first attempt is deferred;
 *       under OTHER_FIRST the mirror
 *
 *   R — the bounded preference: one deferral passes the slot (never
 *       a deadlock); a re-contest is a fresh trouble with a fresh
 *       slot, snapshotted at mismatch
 *
 *   S — the grounds: a self-repair carries any claim (the offerer's
 *       intent); an other-repair only the demonstrated value (the
 *       non-offerer's evidence) — and the pre-0041 moves (the
 *       compatibility proof) are self forms that never defer under
 *       the default order
 *
 *   T — the falsifier battery (T-W1's own): the same troubles run
 *       under both orders. A misunderstanding with an ATTENTIVE
 *       other measures EQUAL cost under both orders (the battery
 *       can measure no difference — it is not rigged to differ);
 *       the same misunderstanding with a SELF who knows the fix
 *       measures self-first CHEAPER by the one deferral that
 *       blocks it (the registered "fewer escalations" prediction
 *       in counted moves); a DISAGREEMENT (the offerer persists)
 *       measures self-first COSTLIER — it prices the persistence
 *       cycle (+1 repair, +1 breakdown, +1 uptake, +3 surprise;
 *       the single deferral paid by both). The CA preference
 *       transfers to machine-mediated talk as a conditional cost
 *       structure, not a law. The registered falsifier (no
 *       measurable difference in contested-state resolution)
 *       fires only if the battery ever measures equal everywhere.
 *
 *   U — the ledger accumulates coherently (both new counters with
 *       the pre-existing arithmetic); and the substrate is
 *       undisturbed (the party storm never touches values, the log,
 *       or the work counters — ADR-0040's Decision 5: the
 *       combination does not touch the substrate the epoch journals
 *       measure)
 *
 * Build (or: make, in conv/):
 *   cc -std=c17 -I include tests/test_cnv_repair.c src/cnv_core.c \
 *       -o build/test_cnv_repair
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

static int build_topic(const char* name, int64_t value)
{
    cnv_ref_desc d = { name, value, NULL, NULL, 0, NULL };
    return cnv_ref_new(&C, &d);
}

/* The measured resolution of one scenario: what the T battery
 * compares across the two orders. */
typedef struct {
    int     repairs;
    int     deferrals;
    int     rejects;
    int64_t surprise;
    int     breakdowns;
    int     uptakes;
} t_meas;

static void measure(t_meas* m)
{
    m->repairs    = cnv_repair_count(&C);
    m->deferrals  = cnv_repair_deferrals(&C);
    m->rejects    = cnv_other_repair_rejects(&C);
    m->surprise   = cnv_surprise_total(&C);
    m->breakdowns = cnv_breakdown_count(&C);
    m->uptakes    = cnv_uptake_count(&C);
}

/* ============================================================
 * Q — the slot order
 * ============================================================ */

static void test_q1_self_first_defers_other(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    assert(cnv_utter_as(&C, a, CNV_PARTY_A, 10) == 0);
    assert(cnv_offerer_of(&C, a) == CNV_PARTY_A);
    assert(cnv_uptake(&C, a, 7) == 3);           /* contested, slot: A (self) */
    assert(cnv_ground_of(&C, a) == CNV_CONTESTED);

    /* B's first repair attempt: NOT B's slot — deferred once,
     * counted, the state unchanged. */
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == CNV_ERR);
    assert(cnv_ground_of(&C, a) == CNV_CONTESTED);
    assert(cnv_deferrals_of(&C, a) == 1);
    assert(cnv_repair_deferrals(&C) == 1);
    assert(cnv_other_repair_rejects(&C) == 0);

    /* A's repair: the slot owner's move (self-repair) — accepted. */
    assert(cnv_repair_as(&C, a, CNV_PARTY_A, 7) == 0);
    assert(cnv_ground_of(&C, a) == CNV_OFFERED);
    assert(cnv_claim(&C, a) == 7);

    assert(cnv_uptake(&C, a, 7) == 0);
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);
}

static void test_q2_other_first_defers_self(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);
    cnv_set_repair_order(&C, CNV_REPAIR_OTHER_FIRST);

    assert(cnv_utter_as(&C, a, CNV_PARTY_A, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);           /* contested, slot: B (other) */

    /* A's first repair attempt (the persistence): deferred. */
    assert(cnv_repair_as(&C, a, CNV_PARTY_A, 10) == CNV_ERR);
    assert(cnv_ground_of(&C, a) == CNV_CONTESTED);
    assert(cnv_deferrals_of(&C, a) == 1);

    /* B's repair: the slot owner's move — accepted with the
     * demonstrated value (B's evidence). */
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == 0);
    assert(cnv_ground_of(&C, a) == CNV_OFFERED);
    assert(cnv_claim(&C, a) == 7);
    /* The repairer authored the new claim: B is its offerer. */
    assert(cnv_offerer_of(&C, a) == CNV_PARTY_B);

    assert(cnv_uptake(&C, a, 7) == 0);
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);
    assert(cnv_repair_deferrals(&C) == 1);
}

/* ============================================================
 * R — the bounded preference
 * ============================================================ */

static void test_r1_one_deferral_passes_the_slot(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    assert(cnv_utter_as(&C, a, CNV_PARTY_A, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);           /* contested, slot: A */

    /* A mid-state policy switch does not move the open slot: the
     * slot owner is a SNAPSHOT taken at mismatch. */
    cnv_set_repair_order(&C, CNV_REPAIR_OTHER_FIRST);
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == CNV_ERR);   /* still deferred */
    assert(cnv_deferrals_of(&C, a) == 1);

    /* B attempt 2, same contested state: the slot has passed —
     * accepted. The preference is ordered, never a deadlock: A
     * never repaired at all. */
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == 0);
    assert(cnv_ground_of(&C, a) == CNV_OFFERED);
    assert(cnv_claim(&C, a) == 7);
    assert(cnv_deferrals_of(&C, a) == 1);        /* still exactly one */

    assert(cnv_uptake(&C, a, 7) == 0);
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);
}

static void test_r2_recontest_resets_the_slot(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    assert(cnv_utter_as(&C, a, CNV_PARTY_A, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);           /* contested #1, slot: A */

    /* A persists (self-repair, unconstrained claim): accepted. */
    assert(cnv_repair_as(&C, a, CNV_PARTY_A, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);          /* contested #2 */

    /* The re-contest is a FRESH trouble: its slot is fresh (A's
     * again), the earlier deferral budget reset. */
    assert(cnv_deferrals_of(&C, a) == 0);
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == CNV_ERR);   /* deferred again */
    assert(cnv_deferrals_of(&C, a) == 1);

    /* A concedes toward the evidence (self-repair). */
    assert(cnv_repair_as(&C, a, CNV_PARTY_A, 7) == 0);
    assert(cnv_uptake(&C, a, 7) == 0);
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);

    assert(cnv_repair_deferrals(&C) == 1);
    assert(cnv_repairs_of(&C, a) == 2);
    assert(cnv_breakdown_count(&C) == 2);
}

/* ============================================================
 * S — the grounds
 * ============================================================ */

static void test_s1_other_evidence_self_intent(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    assert(cnv_utter_as(&C, a, CNV_PARTY_A, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);           /* contested, slot: A */

    /* An other-repair with the WRONG grounds is not a deferral:
     * first make B slot-legal (one deferral passes the slot). */
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == CNV_ERR);   /* deferred (slot) */
    assert(cnv_other_repair_rejects(&C) == 0);

    /* 8 is not the demonstrated 7: grounds rejected — a different
     * failure class, counted separately, the state unchanged. */
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 8) == CNV_ERR);   /* rejected (grounds) */
    assert(cnv_other_repair_rejects(&C) == 1);
    assert(cnv_deferrals_of(&C, a) == 1);        /* a reject is not a deferral */
    assert(cnv_ground_of(&C, a) == CNV_CONTESTED);

    /* The evidence is the non-offerer's only grounds: 7 is accepted. */
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == 0);
    assert(cnv_claim(&C, a) == 7);
    assert(cnv_other_repair_rejects(&C) == 1);

    /* A self-repair carries ANY claim — the offerer's grounds are
     * their intent, not the evidence (a fresh cycle on a new topic). */
    cnv_init(&C);
    int b = build_topic("b", 0);
    assert(cnv_utter_as(&C, b, CNV_PARTY_A, 10) == 0);
    assert(cnv_uptake(&C, b, 7) == 3);           /* contested, slot: A */
    assert(cnv_repair_as(&C, b, CNV_PARTY_A, 42) == 0);        /* intent: any claim */
    assert(cnv_claim(&C, b) == 42);
    assert(cnv_repair_deferrals(&C) == 0);
    assert(cnv_other_repair_rejects(&C) == 0);
}

static void test_s2_pre0041_moves_never_defer(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    /* The pre-0041 protocol suite's exact repair sequence (i2),
     * plain moves only, default order — unchanged. */
    assert(cnv_utter(&C, a, 5) == 0);
    assert(cnv_uptake(&C, a, 3) == 2);
    assert(cnv_ground_of(&C, a) == CNV_CONTESTED);
    assert(cnv_repair(&C, a, 4) == 0);
    assert(cnv_ground_of(&C, a) == CNV_OFFERED);
    assert(cnv_claim(&C, a) == 4);
    assert(cnv_repair_count(&C) == 1);
    assert(cnv_repairs_of(&C, a) == 1);
    assert(cnv_uptake(&C, a, 4) == 0);
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);

    /* The repair-order price is zero on the legacy path: cnv_repair
     * is the offerer's own move (the self-repair), and the offerer
     * is always slot-legal under the default order. */
    assert(cnv_repair_deferrals(&C) == 0);
    assert(cnv_other_repair_rejects(&C) == 0);
    assert(cnv_deferrals_of(&C, a) == 0);

    /* Whatever the offerer's party: B utters, the legacy repair is
     * B's own move — still never deferred. */
    assert(cnv_utter_as(&C, a, CNV_PARTY_B, 9) == 0);
    assert(cnv_offerer_of(&C, a) == CNV_PARTY_B);
    assert(cnv_uptake(&C, a, 5) == 4);           /* contested, slot: B (self) */
    assert(cnv_repair(&C, a, 5) == 0);
    assert(cnv_ground_of(&C, a) == CNV_OFFERED);
    assert(cnv_offerer_of(&C, a) == CNV_PARTY_B);
    assert(cnv_uptake(&C, a, 5) == 0);
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);
    assert(cnv_repair_deferrals(&C) == 0);
}

/* ============================================================
 * T — the falsifier battery (T-W1's own)
 * ============================================================ */

/* The misunderstanding: A misspoke (meant 7, uttered 10); B
 * demonstrates 7. Two resolutions, both measured under both
 * orders:
 *   (a) the attentive other — B repairs directly with the
 *       evidence: cost is equal (the order does not matter);
 *   (b) the self who knows the fix — A repairs immediately
 *       (the CA-preferred behavior): self-first ACCEPTS it;
 *       other-first DEFERS it once (+1 deferral, then accepts) —
 *       the registered "fewer escalations" prediction in counted
 *       moves: blocking the fix the offerer already has is the
 *       dispreference priced. */
static void t1_misunderstanding(cnv_repair_order ro, bool self_fixes,
                                t_meas* m)
{
    cnv_init(&C);
    int a = build_topic("a", 0);
    cnv_set_repair_order(&C, ro);

    assert(cnv_utter_as(&C, a, CNV_PARTY_A, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);           /* contested */

    if (self_fixes) {
        /* A repairs immediately with their intent (7). */
        int fix = cnv_repair_as(&C, a, CNV_PARTY_A, 7);
        if (ro == CNV_REPAIR_SELF_FIRST) {
            assert(fix == 0);                    /* accepted: the slot owner */
        } else {
            assert(fix == CNV_ERR);              /* deferred: not A's slot */
            assert(cnv_repair_as(&C, a, CNV_PARTY_A, 7) == 0);  /* slot passed */
        }
        assert(cnv_uptake(&C, a, 7) == 0);
    } else {
        /* B repairs directly with the evidence (7). */
        if (ro == CNV_REPAIR_SELF_FIRST) {
            assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == CNV_ERR);  /* deferred */
            assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == 0);
        } else {
            assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == 0);        /* slot owner */
        }
        assert(cnv_uptake(&C, a, 7) == 0);
    }
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);
    measure(m);
}

/* The disagreement: A means 10 and attempts to persist once; B's
 * evidence is 7; A concedes once the claim is 7. The SAME moves
 * under both orders — only the slot order differs. */
static void t2_disagreement(cnv_repair_order ro, t_meas* m)
{
    cnv_init(&C);
    int a = build_topic("a", 0);
    cnv_set_repair_order(&C, ro);

    assert(cnv_utter_as(&C, a, CNV_PARTY_A, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);           /* contested */

    /* The SAME first move under both orders: A attempts to persist. */
    int persist = cnv_repair_as(&C, a, CNV_PARTY_A, 10);

    if (ro == CNV_REPAIR_SELF_FIRST) {
        /* The slot is A's: persistence is ACCEPTED — and priced:
         * the re-contest cycle runs before the evidence grounds. */
        assert(persist == 0);
        assert(cnv_uptake(&C, a, 7) == 3);                   /* contested #2 */
        assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == CNV_ERR);   /* deferred (fresh slot) */
        assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == 0);   /* slot passed */
        assert(cnv_uptake(&C, a, 7) == 0);                   /* A concedes */
    } else {
        /* The slot is B's: persistence is DEFERRED — the evidence
         * grounds the repair directly, no re-contest cycle. */
        assert(persist == CNV_ERR);
        assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == 0);
        assert(cnv_uptake(&C, a, 7) == 0);                   /* A concedes */
    }
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);
    measure(m);
}

static void test_t1_misunderstanding_measures_both_ways(void)
{
    t_meas s, o;

    /* (a) The attentive other carries the fix: the RESOLUTION COST is
     * equal under both orders (one repair, one breakdown, two
     * uptakes, surprise 3 — the falsifier's zero-difference case for
     * every counter that carries resolution cost); the order only
     * moves the deferral — self-first prices the other-repair's
     * arrival once (the escalation is no longer free), other-first
     * does not. */
    t1_misunderstanding(CNV_REPAIR_SELF_FIRST, false, &s);
    t1_misunderstanding(CNV_REPAIR_OTHER_FIRST, false, &o);
    assert(s.repairs == 1 && o.repairs == 1);
    assert(s.rejects == 0 && o.rejects == 0);
    assert(s.surprise == 3 && o.surprise == 3);
    assert(s.breakdowns == 1 && o.breakdowns == 1);
    assert(s.uptakes == 2 && o.uptakes == 2);
    assert(s.deferrals == 1);        /* the other-repair priced */
    assert(o.deferrals == 0);        /* the slot owner's move: free */

    /* (b) The self who knows the fix: same resolution cost, the
     * deferral on the OTHER side of the table — self-first accepts
     * the offerer's own repair at zero deferrals; other-first BLOCKS
     * it once (the registered "fewer escalations" prediction, in
     * counted moves: blocking the fix the offerer already has). */
    t1_misunderstanding(CNV_REPAIR_SELF_FIRST, true, &s);
    t1_misunderstanding(CNV_REPAIR_OTHER_FIRST, true, &o);
    assert(s.repairs == 1 && o.repairs == 1);
    assert(s.surprise == 3 && o.surprise == 3);
    assert(s.deferrals == 0);
    assert(o.deferrals == 1);
}

static void test_t2_disagreement_measures_the_price(void)
{
    t_meas s, o;
    t2_disagreement(CNV_REPAIR_SELF_FIRST, &s);
    t2_disagreement(CNV_REPAIR_OTHER_FIRST, &o);

    /* The MEASURED difference — the CA preference's price on a
     * disagreement: the self slot admits the persistence cycle
     * (+1 repair, +1 breakdown, +1 uptake, +3 surprise) while the
     * other slot's single deferral blocks it. Both orders resolve;
     * both pay exactly one deferral; the resolutions differ. */
    assert(s.repairs == o.repairs + 1);          /* 2 vs 1 */
    assert(s.breakdowns == o.breakdowns + 1);    /* 2 vs 1 */
    assert(s.uptakes == o.uptakes + 1);          /* 3 vs 2 */
    assert(s.surprise == o.surprise + 3);        /* 6 vs 3 */
    assert(s.deferrals == o.deferrals);           /* 1 vs 1 */
    assert(s.rejects == 0 && o.rejects == 0);

    assert(s.repairs == 2 && s.breakdowns == 2 && s.uptakes == 3 && s.surprise == 6);
    assert(o.repairs == 1 && o.breakdowns == 1 && o.uptakes == 2 && o.surprise == 3);

    /* The preference TRANSFERS as a conditional: measurable on
     * disagreements, invisible on misunderstandings. */
}

/* ============================================================
 * U — the ledger and the substrate
 * ============================================================ */

static void test_u1_ledger_accumulates(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);
    int b = build_topic("b", 0);

    /* a: a deferred other-repair, then the evidence-grounded repair. */
    assert(cnv_utter_as(&C, a, CNV_PARTY_A, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);                     /* contested */
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == CNV_ERR);   /* deferred */
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == 0);      /* accepted */
    assert(cnv_uptake(&C, a, 7) == 0);                      /* grounded */

    /* b: a deferral, then a grounds-rejected other-repair, then
     * the offerer's self-repair. */
    assert(cnv_utter_as(&C, b, CNV_PARTY_A, 5) == 0);
    assert(cnv_uptake(&C, b, 3) == 2);                      /* contested */
    assert(cnv_repair_as(&C, b, CNV_PARTY_B, 3) == CNV_ERR);    /* deferred */
    assert(cnv_repair_as(&C, b, CNV_PARTY_B, 4) == CNV_ERR);    /* grounds (4 != 3) */
    assert(cnv_repair_as(&C, b, CNV_PARTY_A, 3) == 0);      /* self */
    assert(cnv_uptake(&C, b, 3) == 0);                      /* grounded */

    /* The whole ledger, old arithmetic and new counters together. */
    assert(cnv_surprise_total(&C) == 5);        /* 3 + 2 */
    assert(cnv_uptake_count(&C) == 4);
    assert(cnv_repair_count(&C) == 2);
    assert(cnv_breakdown_count(&C) == 2);
    assert(cnv_repair_deferrals(&C) == 2);      /* one per topic */
    assert(cnv_other_repair_rejects(&C) == 1);
    assert(cnv_deferrals_of(&C, a) == 1);
    assert(cnv_deferrals_of(&C, b) == 1);
    assert(cnv_repairs_of(&C, a) == 1);
    assert(cnv_repairs_of(&C, b) == 1);
}

static void test_u2_substrate_undisturbed(void)
{
    cnv_init(&C);
    int a = build_topic("a", 100);

    /* The party storm: a full negotiated cycle with both counters
     * exercised (deferred other-repair, evidence-grounded
     * acceptance). */
    assert(cnv_utter_as(&C, a, CNV_PARTY_A, 105) == 0);
    assert(cnv_uptake(&C, a, 103) == 2);                    /* contested */
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 103) == CNV_ERR);  /* deferred */
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 103) == 0);     /* accepted */
    assert(cnv_uptake(&C, a, 103) == 0);                    /* grounded */
    assert(cnv_repair_deferrals(&C) == 1);

    /* None of it touched the substrate the epoch journals measure:
     * no value, no log entry, no turn, no counted work. */
    assert(cnv_value(&C, a) == 100);
    assert(cnv_log_len(&C) == 0);
    assert(cnv_turn_count(&C) == 0);
    assert(cnv_work_journal_probes(&C) == 0);
    assert(cnv_work_scan_visits(&C) == 0);
    assert(cnv_work_derives(&C) == 0);
    assert(cnv_value_at(&C, a, 0, &(int64_t){0}) == 0);

    /* And the two loops still tie the way they always did: the
     * agreement becomes shared state through the instant. */
    int t = cnv_begin(&C);
    assert(cnv_write(&C, t, a, 103) == 0);
    assert(cnv_commit(&C, t) == 1);
    assert(cnv_value(&C, a) == 103);
    assert(cnv_turn_count(&C) == 1);
    int64_t v = 0;
    assert(cnv_value_at(&C, a, 1, &v) == 0 && v == 103);
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);   /* the turn did not move the protocol either */
}

/* ============================================================
 * main
 * ============================================================ */

int main(void)
{
    printf("[Conversation kernel — repair suite]\n\n");

    TEST(q1_self_first_defers_other);
    TEST(q2_other_first_defers_self);
    TEST(r1_one_deferral_passes_the_slot);
    TEST(r2_recontest_resets_the_slot);
    TEST(s1_other_evidence_self_intent);
    TEST(s2_pre0041_moves_never_defer);
    TEST(t1_misunderstanding_measures_both_ways);
    TEST(t2_disagreement_measures_the_price);
    TEST(u1_ledger_accumulates);
    TEST(u2_substrate_undisturbed);

    printf("\n-------------------\n%d/%d passed\n",
           g_tests_pass, g_tests_run);
    return g_tests_pass == g_tests_run ? 0 : 1;
}
