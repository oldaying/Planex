/*
 * test_cnv_protocol.c — theorem T3 falsified or held: repair as a
 * protocol move (ADR-0035, the conversation kernel's outer half)
 *
 *   H — the happy teach-back: offer -> uptake demonstrating the
 *       claim -> GROUNDED, zero surprise, zero breakdowns
 *
 *   I — the breakdown move: a mismatched uptake enters CONTESTED
 *       (derived: no setter exists), a repair re-offers, agreement
 *       restores common ground
 *
 *   J — the teach-back gate: an offer NEVER resolves by assertion —
 *       only by demonstrating the claimed value; a mismatch is
 *       never silently accepted, and the surprise is debited
 *
 *   K — the protocol's own contract: one offer at a time, repairs
 *       only from CONTESTED, topics independent
 *
 *   L — the two loops are decoupled: protocol moves never touch
 *       values; binding an agreement to a write is the app's turn;
 *       and the ledger after a full teach-back cycle
 *
 * Build (or: make, in conv/):
 *   cc -std=c17 -I include tests/test_cnv_protocol.c src/cnv_core.c \
 *       -o build/test_cnv_protocol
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

/* ============================================================
 * H — the happy teach-back
 * ============================================================ */

static void test_h1_offer_agree(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);
    assert(cnv_utter(&C, a, 5) == 0);
    assert(cnv_ground_of(&C, a) == CNV_OFFERED);
    assert(cnv_claim(&C, a) == 5);

    /* The uptake demonstrates the claim: agreement. */
    assert(cnv_uptake(&C, a, 5) == 0);
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);

    assert(cnv_surprise_total(&C) == 0);
    assert(cnv_breakdown_count(&C) == 0);
    assert(cnv_uptake_count(&C) == 1);
    assert(cnv_repair_count(&C) == 0);
}

static void test_h2_uptake_requires_offer(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    /* No offer is open: nothing to demonstrate against. */
    assert(cnv_uptake(&C, a, 5) == (int64_t)CNV_ERR);
}

/* ============================================================
 * I — the breakdown move
 * ============================================================ */

static void test_i1_mismatch_contested(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    assert(cnv_utter(&C, a, 5) == 0);
    /* The uptake demonstrates 3 against a claim of 5: surprise 2,
     * the topic enters CONTESTED — the breakdown state. */
    assert(cnv_uptake(&C, a, 3) == 2);
    assert(cnv_ground_of(&C, a) == CNV_CONTESTED);
    assert(cnv_breakdown_count(&C) == 1);
}

static void test_i2_repair_then_agree(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    assert(cnv_utter(&C, a, 5) == 0);
    assert(cnv_uptake(&C, a, 3) == 2);           /* CONTESTED */
    assert(cnv_ground_of(&C, a) == CNV_CONTESTED);

    /* The repair move: a re-offer with the corrected claim. */
    assert(cnv_repair(&C, a, 4) == 0);
    assert(cnv_ground_of(&C, a) == CNV_OFFERED);
    assert(cnv_claim(&C, a) == 4);
    assert(cnv_repair_count(&C) == 1);
    assert(cnv_repairs_of(&C, a) == 1);

    /* The re-offer closes by demonstration, like any offer. */
    assert(cnv_uptake(&C, a, 4) == 0);
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);
}

static void test_i3_breakdowns_derived(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);
    int b = build_topic("b", 0);

    /* Two mismatches, two topics — the count is DERIVED state:
     * it was incremented at the same single branch point that
     * enters CONTESTED. There is no setter anywhere to forge it. */
    assert(cnv_utter(&C, a, 10) == 0);
    assert(cnv_uptake(&C, a, 8) == 2);          /* contested #1 */
    assert(cnv_repair(&C, a, 8) == 0);
    assert(cnv_uptake(&C, a, 8) == 0);          /* grounded */

    assert(cnv_utter(&C, b, 6) == 0);
    assert(cnv_uptake(&C, b, 3) == 3);          /* contested #2 */

    assert(cnv_breakdown_count(&C) == 2);
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);
    assert(cnv_ground_of(&C, b) == CNV_CONTESTED);
}

/* ============================================================
 * J — the teach-back gate
 * ============================================================ */

static void test_j1_no_silent_acceptance(void)
{
    cnv_init(&C);
    int b = build_topic("b", 0);

    assert(cnv_utter(&C, b, 10) == 0);
    /* A near-miss uptake is NOT agreement and NOT acceptance:
     * it is surprise 1 + CONTESTED. */
    assert(cnv_uptake(&C, b, 9) == 1);
    assert(cnv_ground_of(&C, b) == CNV_CONTESTED);

    /* One move at a time: uptake on a CONTESTED topic has no open
     * offer to demonstrate against — the only exit is repair. */
    assert(cnv_uptake(&C, b, 9) == (int64_t)CNV_ERR);
    assert(cnv_ground_of(&C, b) == CNV_CONTESTED);
}

static void test_j2_surprise_ledger(void)
{
    cnv_init(&C);
    int b = build_topic("b", 0);

    assert(cnv_utter(&C, b, 10) == 0);
    assert(cnv_uptake(&C, b, 9) == 1);           /* surprise 1   */
    assert(cnv_repair(&C, b, 9) == 0);
    assert(cnv_uptake(&C, b, 9) == 0);           /* agreed       */

    /* The ledger after one full teach-back cycle: the first miss
     * is what the conversation paid for it. */
    assert(cnv_surprise_total(&C) == 1);
    assert(cnv_uptake_count(&C) == 2);
    assert(cnv_repair_count(&C) == 1);
    assert(cnv_breakdown_count(&C) == 1);
}

/* ============================================================
 * K — the protocol's own contract
 * ============================================================ */

static void test_k1_protocol_errors(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    /* Repair from GROUNDED: nothing to repair. */
    assert(cnv_repair(&C, a, 5) == CNV_ERR);

    /* Repair from OFFERED: the offer is still open. */
    assert(cnv_utter(&C, a, 5) == 0);
    assert(cnv_repair(&C, a, 4) == CNV_ERR);

    /* One offer at a time. */
    assert(cnv_utter(&C, a, 4) == CNV_ERR);

    /* Bad topic. */
    assert(cnv_utter(&C, 99, 1) == CNV_ERR);
    assert(cnv_uptake(&C, 99, 1) == (int64_t)CNV_ERR);
    assert(cnv_repair(&C, 99, 1) == CNV_ERR);
}

static void test_k2_topics_independent(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);
    int b = build_topic("b", 0);

    assert(cnv_utter(&C, a, 7) == 0);
    /* b's common ground is untouched by a's negotiation. */
    assert(cnv_ground_of(&C, b) == CNV_GROUNDED);
    assert(cnv_uptake(&C, b, 1) == (int64_t)CNV_ERR);

    assert(cnv_uptake(&C, a, 7) == 0);
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);
    assert(cnv_ground_of(&C, b) == CNV_GROUNDED);
    assert(cnv_claim(&C, b) == 0);
}

/* ============================================================
 * L — the two loops, decoupled and tieable
 * ============================================================ */

static void test_l1_protocol_never_touches_values(void)
{
    cnv_init(&C);
    int a = build_topic("a", 100);
    int log_len = cnv_log_len(&C);

    assert(cnv_utter(&C, a, 105) == 0);
    assert(cnv_uptake(&C, a, 103) == 2);         /* contested */
    assert(cnv_repair(&C, a, 103) == 0);
    assert(cnv_uptake(&C, a, 103) == 0);          /* grounded */

    /* All of that moved the protocol, not a single value. */
    assert(cnv_value(&C, a) == 100);
    assert(cnv_log_len(&C) == log_len);
}

static void test_l2_agreement_binds_via_a_turn(void)
{
    cnv_init(&C);
    int a = build_topic("a", 100);

    /* The conversation agrees on 105... */
    assert(cnv_utter(&C, a, 105) == 0);
    assert(cnv_uptake(&C, a, 105) == 0);

    /* ...and the AGREEMENT becomes shared state through the
     * instant, not around it: one turn, one write, one fire.
     * This is the two-loop tie the app owns. */
    int t = cnv_begin(&C);
    assert(cnv_write(&C, t, a, 105) == 0);
    assert(cnv_commit(&C, t) == 1);
    assert(cnv_value(&C, a) == 105);
    assert(cnv_turn_count(&C) == 1);

    /* The word the protocol negotiated and the word the turn
     * changed are the same word — that is the whole point. */
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);
}

/* ============================================================
 * main
 * ============================================================ */

int main(void)
{
    printf("[Conversation kernel — protocol suite]\n\n");

    TEST(h1_offer_agree);
    TEST(h2_uptake_requires_offer);
    TEST(i1_mismatch_contested);
    TEST(i2_repair_then_agree);
    TEST(i3_breakdowns_derived);
    TEST(j1_no_silent_acceptance);
    TEST(j2_surprise_ledger);
    TEST(k1_protocol_errors);
    TEST(k2_topics_independent);
    TEST(l1_protocol_never_touches_values);
    TEST(l2_agreement_binds_via_a_turn);

    printf("\n-------------------\n%d/%d passed\n",
           g_tests_pass, g_tests_run);
    return g_tests_pass == g_tests_run ? 0 : 1;
}
