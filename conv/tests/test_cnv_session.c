/*
 * test_cnv_session.c — the T-W3 falsifier battery: the session-typed
 * uptake protocol (ADR-0043, the web excavation's third registered
 * protocol-layer arm under ADR-0040's layer mapping). The registered
 * falsifier: "a legal protocol the types reject, or an illegal one
 * they accept." The letters continue past the taxonomy suite's Z:
 *
 *   AA — the canonical lifecycle: every legal script type-checks,
 *        runs green on the kernel, and cross-validates state-by-
 *        state (the checker's session state == the kernel's own
 *        protocol state after every step — two independent
 *        implementations of one law, agreeing)
 *
 *   AB — the negative battery: every sequencing-illegal script is
 *        rejected by the type AND by the kernel at the SAME index
 *        with the SAME reason (including the deferral — a priced
 *        reject whose state advance the mirror must carry, or the
 *        slot-pass continuation would type as still-closed)
 *
 *   AC — the strict-dual divergence battery: exactly FOUR classes
 *        are kernel-legal, canonical-typed, and classic-duality-
 *        rejected (D1 the self-answer, D2 the non-offerer
 *        retraction, D3 the contested reset, D4 the role-swapping
 *        repair) — the registered tension made countable, plus the
 *        census of the two readings' branch tables
 *
 *   AD — the duality invariant: the strict reading's branch states
 *        are role-exclusive (no move offered to both parties), the
 *        opening external choice is named, and no state is dead
 *        (the deadlock-freedom echo of ADR-0041's refutation 2)
 *
 *   AE — the value-layer boundary: the checker is structurally
 *        silent exactly where the kernel's own run-time checks bite
 *        (grounds, sincerity's evidence binding) and the two value-
 *        layer-only reason codes fire there — never from the checker
 *
 *   AF — the substrate is undisturbed (a 25-step protocol storm
 *        never touches values, the log, the work counters, or the
 *        turn clock — ADR-0040's Decision 5), and the checker is
 *        deterministic (the same script, twice, the same state)
 *
 * Build (or: make, in conv/):
 *   cc -std=c17 -I include tests/test_cnv_session.c src/cnv_core.c \
 *       src/cnv_session.c -o build/test_cnv_session
 */
#define _POSIX_C_SOURCE 200809L
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "planex/cnv.h"
#include "planex/cnv_session.h"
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

/* The step constructors (designated literals — the script IS data). */
static cnv_sstep s_utter(int topic, cnv_party p, cnv_validity v,
                        int64_t claim)
{
    cnv_sstep s = { CNV_S_UTTER, p, topic, v, claim, 0 };
    return s;
}
static cnv_sstep s_take(cnv_smove m, int topic, cnv_party p,
                        int64_t demonstrated)
{
    cnv_sstep s = { m, p, topic, CNV_VALIDITY_TRUTH, 0, demonstrated };
    return s;
}
static cnv_sstep s_repair(int topic, cnv_party p, int64_t claim)
{
    cnv_sstep s = { CNV_S_REPAIR, p, topic, CNV_VALIDITY_TRUTH, claim, 0 };
    return s;
}
static cnv_sstep s_withdraw(int topic, cnv_party p)
{
    cnv_sstep s = { CNV_S_WITHDRAW, p, topic, CNV_VALIDITY_TRUTH, 0, 0 };
    return s;
}

/* Play a canonical-legal script step-by-step: the checker accepts,
 * the kernel executes, and the two implementations' states agree
 * after every step (the cross-validation the four-gate claim is
 * built from). */
static void play(cnv_session* s, const cnv_sstep* script, int n)
{
    for (int i = 0; i < n; i++) {
        cnv_serr e = cnv_session_step(s, &script[i]);
        if (e != CNV_SES_OK) {
            fprintf(stderr, "\n    play: step %d rejected: %d\n", i, (int)e);
        }
        assert(e == CNV_SES_OK);
        cnv_serr r = CNV_SES_OK;
        int ran = cnv_session_run(&C, &script[i], 1, &r);
        if (ran != 1 || r != CNV_SES_OK) {
            fprintf(stderr, "\n    play: kernel failed at %d: %d\n", i, (int)r);
        }
        assert(ran == 1);
        assert(r == CNV_SES_OK);
        int t = script[i].topic;
        assert(cnv_ground_of(&C, t) == cnv_session_ground(s, t));
        assert(cnv_offerer_of(&C, t) == cnv_session_offerer(s, t));
        assert(cnv_validity_of(&C, t) == cnv_session_claim(s, t));
    }
}

/* The AA pattern: fresh world + fresh canonical session, whole-script
 * check, stepwise run with state cross-validation. */
static void aa_world(cnv_session* s, int n_topics, cnv_repair_order order)
{
    cnv_init(&C);
    for (int i = 0; i < n_topics; i++) {
        char nm[CNV_NAME_MAX + 1];
        snprintf(nm, sizeof nm, "w%d", i);
        (void)build_topic(nm, 0);
    }
    cnv_set_repair_order(&C, order);
    cnv_session_init(s, n_topics, CNV_SES_CANONICAL, order);
}

static void play_script(cnv_session* s, const cnv_sstep* script, int n)
{
    cnv_serr e = CNV_SES_OK;
    int got = cnv_session_check(s, script, n, &e);
    if (got != n) {
        fprintf(stderr, "\n    check stopped at %d: %d\n", got, (int)e);
    }
    assert(got == n);
    assert(e == CNV_SES_OK);
    play(s, script, n);
}

/* ============================================================
 * AA — the canonical lifecycle
 * ============================================================ */

static void test_aa1_the_grounding_cycle(void)
{
    cnv_session s;
    aa_world(&s, 1, CNV_REPAIR_SELF_FIRST);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_take(CNV_S_AGREE, 0, CNV_PARTY_B, 10)
    };
    play_script(&s, sc, 2);
    assert(cnv_session_ground(&s, 0) == CNV_GROUNDED);
}

static void test_aa2_the_self_repair_cycle(void)
{
    cnv_session s;
    aa_world(&s, 1, CNV_REPAIR_SELF_FIRST);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 8),
        s_repair(0, CNV_PARTY_A, 8),
        s_take(CNV_S_AGREE, 0, CNV_PARTY_B, 8)
    };
    play_script(&s, sc, 4);
    assert(cnv_session_ground(&s, 0) == CNV_GROUNDED);
}

static void test_aa3_the_rotating_other_repair(void)
{
    /* The other-repair is slot-legal first ONLY under OTHER_FIRST
     * (under the default the non-offerer's first attempt is the
     * deferral — ab6 measures it). The roles rotate on acceptance:
     * the repairing party becomes the new claim's offerer. */
    cnv_session s;
    aa_world(&s, 1, CNV_REPAIR_OTHER_FIRST);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 8),
        s_repair(0, CNV_PARTY_B, 8),      /* the demonstrated value */
        s_take(CNV_S_AGREE, 0, CNV_PARTY_A, 8)
    };
    play_script(&s, sc, 4);
    assert(cnv_session_ground(&s, 0) == CNV_GROUNDED);
    assert(cnv_session_offerer(&s, 0) == CNV_PARTY_B);   /* rotated */
}

static void test_aa4_the_unrepaired_exit(void)
{
    cnv_session s;
    aa_world(&s, 1, CNV_REPAIR_SELF_FIRST);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 8),
        s_withdraw(0, CNV_PARTY_A)
    };
    play_script(&s, sc, 3);
    assert(cnv_session_ground(&s, 0) == CNV_GROUNDED);
    assert(cnv_withdraw_count(&C) == 1);
    /* The sticky impasse classification is the KERNEL's derived
     * layer (ADR-0042) — readable after the exit, outliving the
     * state; the session type governs who may move, not the
     * classification. */
    assert(cnv_impasse_of(&C, 0) == CNV_IMPASSE_CONSTRAINT);
}

static void test_aa5_the_early_retraction(void)
{
    cnv_session s;
    aa_world(&s, 1, CNV_REPAIR_SELF_FIRST);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_B, CNV_VALIDITY_TRUTH, 7),
        s_withdraw(0, CNV_PARTY_B)
    };
    play_script(&s, sc, 2);
    assert(cnv_session_ground(&s, 0) == CNV_GROUNDED);
}

static void test_aa6_the_recursion_deep_repair_cycles(void)
{
    /* µ-recursion: three nested repair cycles on one topic, the
     * claim type carried across each (the type recurses, the
     * content changes). */
    cnv_session s;
    aa_world(&s, 1, CNV_REPAIR_SELF_FIRST);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 8),
        s_repair(0, CNV_PARTY_A, 8),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 6),
        s_repair(0, CNV_PARTY_A, 6),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 5),
        s_repair(0, CNV_PARTY_A, 5),
        s_take(CNV_S_AGREE, 0, CNV_PARTY_B, 5)
    };
    play_script(&s, sc, 8);
    assert(cnv_session_ground(&s, 0) == CNV_GROUNDED);
    assert(cnv_session_claim(&s, 0) == CNV_VALIDITY_TRUTH);
    assert(cnv_repair_count(&C) == 3);
}

static void test_aa7_two_topics_interleaved(void)
{
    /* Sessions are per-topic: the script interleaves two topics and
     * each topic's session state moves independently. */
    cnv_session s;
    aa_world(&s, 2, CNV_REPAIR_SELF_FIRST);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_utter(1, CNV_PARTY_B, CNV_VALIDITY_TRUTH, 3),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 4),
        s_take(CNV_S_AGREE, 1, CNV_PARTY_A, 3),
        s_repair(0, CNV_PARTY_A, 4),
        s_take(CNV_S_AGREE, 0, CNV_PARTY_B, 4)
    };
    play_script(&s, sc, 6);
    assert(cnv_session_ground(&s, 0) == CNV_GROUNDED);
    assert(cnv_session_ground(&s, 1) == CNV_GROUNDED);
    assert(cnv_session_offerer(&s, 0) == CNV_PARTY_A);
    assert(cnv_session_offerer(&s, 1) == CNV_PARTY_B);
}

static void test_aa8_the_contested_reset(void)
{
    /* The canonical reading's shared branch the classic dual rejects
     * (D3): a fresh utter on a CONTESTED topic, by EITHER party —
     * here the non-offerer's takeover — resets the cycle. */
    cnv_session s;
    aa_world(&s, 1, CNV_REPAIR_SELF_FIRST);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 8),
        s_utter(0, CNV_PARTY_B, CNV_VALIDITY_TRUTH, 8),  /* the takeover */
        s_take(CNV_S_AGREE, 0, CNV_PARTY_A, 8)
    };
    play_script(&s, sc, 4);
    assert(cnv_session_ground(&s, 0) == CNV_GROUNDED);
    assert(cnv_session_offerer(&s, 0) == CNV_PARTY_B);
}

static void test_aa9_the_typed_offers_carried(void)
{
    cnv_session s;
    aa_world(&s, 1, CNV_REPAIR_SELF_FIRST);
    /* Sincerity, carried across an evidence-bound self-repair. */
    cnv_sstep sc1[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_SINCERITY, 5),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 3),
        s_repair(0, CNV_PARTY_A, 3),      /* show, not say */
        s_take(CNV_S_AGREE, 0, CNV_PARTY_B, 3)
    };
    play_script(&s, sc1, 4);
    assert(cnv_session_claim(&s, 0) == CNV_VALIDITY_SINCERITY);
    assert(cnv_session_ground(&s, 0) == CNV_GROUNDED);
    /* Rightness resolves by withdrawal — the repair branch is not
     * offered (the type-level bite, x2's regime). */
    cnv_sstep sc2[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_RIGHTNESS, 5),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 3),
        s_withdraw(0, CNV_PARTY_A)
    };
    play_script(&s, sc2, 3);
    assert(cnv_session_ground(&s, 0) == CNV_GROUNDED);
}

static void test_aa10_the_open_vocabulary_permissive(void)
{
    /* An unnamed fourth claim (the universal-pragmatics
     * Verstaendlichkeit form, claim value 99) types and runs
     * permissively — the truth regime — the open vocabulary carried
     * into the type layer: only the named RIGHTNESS removes a
     * branch. */
    cnv_session s;
    aa_world(&s, 1, CNV_REPAIR_SELF_FIRST);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, (cnv_validity)99, 10),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 8),
        s_repair(0, CNV_PARTY_A, 8),
        s_take(CNV_S_AGREE, 0, CNV_PARTY_B, 8)
    };
    play_script(&s, sc, 4);
    assert(cnv_session_claim(&s, 0) == (cnv_validity)99);
    assert(cnv_validity_of(&C, 0) == (cnv_validity)99);
}

/* ============================================================
 * AB — the negative battery (index-for-index, reason-for-reason)
 * ============================================================ */

static void test_ab1_uptake_with_no_open_offer(void)
{
    cnv_init(&C);
    (void)build_topic("w0", 0);
    cnv_session s;
    cnv_session_init(&s, 1, CNV_SES_CANONICAL, CNV_REPAIR_SELF_FIRST);
    cnv_sstep sc[] = { s_take(CNV_S_AGREE, 0, CNV_PARTY_B, 10) };

    cnv_serr e = CNV_SES_OK;
    assert(cnv_session_check(&s, sc, 1, &e) == 0);
    assert(e == CNV_SES_ERR_NO_OFFER);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, sc, 1, &e) == 0);
    assert(e == CNV_SES_ERR_NO_OFFER);
}

static void test_ab2_the_double_offer(void)
{
    cnv_init(&C);
    (void)build_topic("w0", 0);
    cnv_session s;
    cnv_session_init(&s, 1, CNV_SES_CANONICAL, CNV_REPAIR_SELF_FIRST);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_utter(0, CNV_PARTY_B, CNV_VALIDITY_TRUTH, 5)
    };
    cnv_serr e = CNV_SES_OK;
    assert(cnv_session_check(&s, sc, 2, &e) == 1);
    assert(e == CNV_SES_ERR_OFFER_OPEN);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, sc, 2, &e) == 1);
    assert(e == CNV_SES_ERR_OFFER_OPEN);
}

static void test_ab3_repair_out_of_contested(void)
{
    cnv_init(&C);
    (void)build_topic("w0", 0);
    cnv_session s;
    cnv_session_init(&s, 1, CNV_SES_CANONICAL, CNV_REPAIR_SELF_FIRST);

    /* While GROUNDED: */
    cnv_sstep g[] = { s_repair(0, CNV_PARTY_A, 5) };
    cnv_serr e = CNV_SES_OK;
    assert(cnv_session_check(&s, g, 1, &e) == 0);
    assert(e == CNV_SES_ERR_NOT_CONTESTED);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, g, 1, &e) == 0);
    assert(e == CNV_SES_ERR_NOT_CONTESTED);

    /* While OFFERED (the same class — the uptake has not run): */
    cnv_sstep o[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_repair(0, CNV_PARTY_A, 8)
    };
    e = CNV_SES_OK;
    assert(cnv_session_check(&s, o, 2, &e) == 1);
    assert(e == CNV_SES_ERR_NOT_CONTESTED);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, o, 2, &e) == 1);
    assert(e == CNV_SES_ERR_NOT_CONTESTED);
}

static void test_ab4_withdraw_while_grounded(void)
{
    cnv_init(&C);
    (void)build_topic("w0", 0);
    cnv_session s;
    cnv_session_init(&s, 1, CNV_SES_CANONICAL, CNV_REPAIR_SELF_FIRST);
    cnv_sstep sc[] = { s_withdraw(0, CNV_PARTY_A) };
    cnv_serr e = CNV_SES_OK;
    assert(cnv_session_check(&s, sc, 1, &e) == 0);
    assert(e == CNV_SES_ERR_NO_OFFER);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, sc, 1, &e) == 0);
    assert(e == CNV_SES_ERR_NO_OFFER);
}

static void test_ab5_bad_topic(void)
{
    cnv_init(&C);
    (void)build_topic("w0", 0);
    cnv_session s;
    cnv_session_init(&s, 1, CNV_SES_CANONICAL, CNV_REPAIR_SELF_FIRST);

    /* Beyond the world: */
    cnv_sstep far_sc[] = { s_utter(3, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 1) };
    cnv_serr e = CNV_SES_OK;
    assert(cnv_session_check(&s, far_sc, 1, &e) == 0);
    assert(e == CNV_SES_ERR_BAD_TOPIC);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, far_sc, 1, &e) == 0);
    assert(e == CNV_SES_ERR_BAD_TOPIC);

    /* Below it: */
    cnv_sstep neg_sc[] = { s_take(CNV_S_AGREE, -1, CNV_PARTY_B, 1) };
    e = CNV_SES_OK;
    assert(cnv_session_check(&s, neg_sc, 1, &e) == 0);
    assert(e == CNV_SES_ERR_BAD_TOPIC);
}

static void test_ab6_the_deferral_index_and_the_slot_pass(void)
{
    /* The priced reject: the wrong party's first repair attempt is
     * deferred at BOTH instruments at the SAME index — and the
     * deferral PASSES the slot, so the mirror must carry the state
     * advance (the continuation types and runs green). */
    cnv_init(&C);
    (void)build_topic("w0", 0);
    cnv_session s;
    cnv_session_init(&s, 1, CNV_SES_CANONICAL, CNV_REPAIR_SELF_FIRST);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 8),
        s_repair(0, CNV_PARTY_B, 9)       /* B is not the slot owner */
    };
    cnv_serr e = CNV_SES_OK;
    assert(cnv_session_check(&s, sc, 3, &e) == 2);
    assert(e == CNV_SES_ERR_SLOT);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, sc, 3, &e) == 2);
    assert(e == CNV_SES_ERR_SLOT);
    assert(cnv_repair_deferrals(&C) == 1);

    /* The slot has passed — the mirror carries it: */
    assert(cnv_session_slot_open(&s, 0));
    assert(cnv_session_slot_party(&s, 0) == CNV_PARTY_A);
    cnv_sstep cont[] = {
        s_repair(0, CNV_PARTY_B, 8),      /* the demonstrated value */
        s_take(CNV_S_AGREE, 0, CNV_PARTY_A, 8)
    };
    e = CNV_SES_OK;
    assert(cnv_session_check(&s, cont, 2, &e) == 2);
    assert(e == CNV_SES_OK);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, cont, 2, &e) == 2);
    assert(e == CNV_SES_OK);
    assert(cnv_session_ground(&s, 0) == CNV_GROUNDED);
    assert(cnv_ground_of(&C, 0) == CNV_GROUNDED);
    assert(cnv_session_offerer(&s, 0) == CNV_PARTY_B);
    assert(cnv_offerer_of(&C, 0) == CNV_PARTY_B);
}

static void test_ab7_the_rightness_repair_not_offered(void)
{
    cnv_init(&C);
    (void)build_topic("w0", 0);
    cnv_session s;
    cnv_session_init(&s, 1, CNV_SES_CANONICAL, CNV_REPAIR_SELF_FIRST);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_RIGHTNESS, 10),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 8),
        s_repair(0, CNV_PARTY_A, 8)       /* slot-legal, still not offered */
    };
    cnv_serr e = CNV_SES_OK;
    assert(cnv_session_check(&s, sc, 3, &e) == 2);
    assert(e == CNV_SES_ERR_CLAIM_TYPE);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, sc, 3, &e) == 2);
    assert(e == CNV_SES_ERR_CLAIM_TYPE);
    assert(cnv_claim_mismatch_rejects(&C) == 1);
    assert(cnv_impasse_of(&C, 0) == CNV_IMPASSE_CONSTRAINT);
}

static void test_ab8_the_malformed_party(void)
{
    cnv_init(&C);
    (void)build_topic("w0", 0);
    cnv_session s;
    cnv_session_init(&s, 1, CNV_SES_CANONICAL, CNV_REPAIR_SELF_FIRST);
    cnv_sstep sc[] = { s_utter(0, (cnv_party)7, CNV_VALIDITY_TRUTH, 1) };
    cnv_serr e = CNV_SES_OK;
    assert(cnv_session_check(&s, sc, 1, &e) == 0);
    assert(e == CNV_SES_ERR_BAD_TOPIC);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, sc, 1, &e) == 0);
    assert(e == CNV_SES_ERR_BAD_TOPIC);
}

/* ============================================================
 * AC — the strict-dual divergence battery (D1–D4, measured)
 * ============================================================ */

static void test_ac1_d1_the_offerer_self_answer(void)
{
    /* D1: the offerer answers their own offer — kernel-legal (the
     * uptake is party-blind), canonical-typed, classic-duality-
     * rejected (the selection belongs to the taker). */
    cnv_init(&C);
    (void)build_topic("w0", 0);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_take(CNV_S_AGREE, 0, CNV_PARTY_A, 10)
    };
    /* Canonical accepts, the kernel executes: */
    cnv_session can;
    cnv_session_init(&can, 1, CNV_SES_CANONICAL, CNV_REPAIR_SELF_FIRST);
    cnv_serr e = CNV_SES_OK;
    assert(cnv_session_check(&can, sc, 2, &e) == 2);
    assert(e == CNV_SES_OK);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, sc, 2, &e) == 2);
    assert(e == CNV_SES_OK);
    assert(cnv_ground_of(&C, 0) == CNV_GROUNDED);
    /* The strict dual rejects at the self-answer, on the role: */
    cnv_session strict;
    cnv_session_init(&strict, 1, CNV_SES_STRICT_DUAL, CNV_REPAIR_SELF_FIRST);
    e = CNV_SES_OK;
    assert(cnv_session_check(&strict, sc, 2, &e) == 1);
    assert(e == CNV_SES_ERR_DUALITY);
}

static void test_ac2_d2_the_non_offerer_retraction(void)
{
    /* D2: the taker retracts the offerer's claim — kernel-legal
     * (withdraw is party-blind), canonical-typed, duality-rejected
     * (the retraction belongs to the offerer). */
    cnv_init(&C);
    (void)build_topic("w0", 0);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_withdraw(0, CNV_PARTY_B)
    };
    cnv_session can;
    cnv_session_init(&can, 1, CNV_SES_CANONICAL, CNV_REPAIR_SELF_FIRST);
    cnv_serr e = CNV_SES_OK;
    assert(cnv_session_check(&can, sc, 2, &e) == 2);
    assert(e == CNV_SES_OK);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, sc, 2, &e) == 2);
    assert(e == CNV_SES_OK);
    cnv_session strict;
    cnv_session_init(&strict, 1, CNV_SES_STRICT_DUAL, CNV_REPAIR_SELF_FIRST);
    e = CNV_SES_OK;
    assert(cnv_session_check(&strict, sc, 2, &e) == 1);
    assert(e == CNV_SES_ERR_DUALITY);
}

static void test_ac3_d3_the_contested_reset(void)
{
    /* D3: a fresh utter on a CONTESTED topic (the takeover). */
    cnv_init(&C);
    (void)build_topic("w0", 0);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 8),
        s_utter(0, CNV_PARTY_B, CNV_VALIDITY_TRUTH, 8),
        s_take(CNV_S_AGREE, 0, CNV_PARTY_A, 8)
    };
    cnv_session can;
    cnv_session_init(&can, 1, CNV_SES_CANONICAL, CNV_REPAIR_SELF_FIRST);
    cnv_serr e = CNV_SES_OK;
    assert(cnv_session_check(&can, sc, 4, &e) == 4);
    assert(e == CNV_SES_OK);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, sc, 4, &e) == 4);
    assert(e == CNV_SES_OK);
    cnv_session strict;
    cnv_session_init(&strict, 1, CNV_SES_STRICT_DUAL, CNV_REPAIR_SELF_FIRST);
    e = CNV_SES_OK;
    assert(cnv_session_check(&strict, sc, 4, &e) == 2);
    assert(e == CNV_SES_ERR_DUALITY);
}

static void test_ac4_d4_the_role_swapping_repair(void)
{
    /* D4: the non-offerer repairs (and thereby takes the offerer
     * role — the multiparty extension). Slot-legal first only under
     * OTHER_FIRST, so the kernel side runs there; the strict side is
     * pinned to SELF_FIRST and rejects on the ROLE, independent of
     * the slot (the crossed strict x OTHER_FIRST class is named in
     * ADR-0043's CAVEATS, not scripted). */
    cnv_init(&C);
    (void)build_topic("w0", 0);
    cnv_set_repair_order(&C, CNV_REPAIR_OTHER_FIRST);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 8),
        s_repair(0, CNV_PARTY_B, 8),
        s_take(CNV_S_AGREE, 0, CNV_PARTY_A, 8)
    };
    cnv_session can;
    cnv_session_init(&can, 1, CNV_SES_CANONICAL, CNV_REPAIR_OTHER_FIRST);
    cnv_serr e = CNV_SES_OK;
    assert(cnv_session_check(&can, sc, 4, &e) == 4);
    assert(e == CNV_SES_OK);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, sc, 4, &e) == 4);
    assert(e == CNV_SES_OK);
    assert(cnv_offerer_of(&C, 0) == CNV_PARTY_B);   /* the rotation */
    cnv_session strict;
    cnv_session_init(&strict, 1, CNV_SES_STRICT_DUAL, CNV_REPAIR_SELF_FIRST);
    e = CNV_SES_OK;
    assert(cnv_session_check(&strict, sc, 4, &e) == 2);
    assert(e == CNV_SES_ERR_DUALITY);
}

static void test_ac5_the_divergence_census(void)
{
    /* The two readings' branch tables, enumerated over the finite
     * space (3 states x 3 named claims x 2 offerers x 2 parties x 5
     * moves): the canonical \ strict difference is EXACTLY the four
     * classes — D1 (the self-answer, 12 cells), D2 (the non-offerer
     * retraction, 12), D3 (the contested reset, 12), D4 (the
     * role-swapping repair, 4) — 40 cells, no fifth class. */
    static const cnv_ground gs[3] =
        { CNV_GROUNDED, CNV_OFFERED, CNV_CONTESTED };
    static const cnv_validity vs[3] =
        { CNV_VALIDITY_TRUTH, CNV_VALIDITY_RIGHTNESS, CNV_VALIDITY_SINCERITY };
    static const cnv_party ps[2] = { CNV_PARTY_A, CNV_PARTY_B };
    static const cnv_smove ms[5] =
        { CNV_S_UTTER, CNV_S_AGREE, CNV_S_CONTEST,
          CNV_S_REPAIR, CNV_S_WITHDRAW };

    int d1 = 0, d2 = 0, d3 = 0, d4 = 0, total = 0;
    for (int g = 0; g < 3; g++)
    for (int v = 0; v < 3; v++)
    for (int o = 0; o < 2; o++)
    for (int m = 0; m < 5; m++)
    for (int p = 0; p < 2; p++) {
        bool can = cnv_session_offered(CNV_SES_CANONICAL, gs[g], vs[v],
                                       ps[o], ms[m], ps[p]);
        bool str = cnv_session_offered(CNV_SES_STRICT_DUAL, gs[g], vs[v],
                                       ps[o], ms[m], ps[p]);
        assert(!str || can);            /* strict -> canonical */
        if (can && !str) {
            total++;
            if (gs[g] == CNV_OFFERED
                && (ms[m] == CNV_S_AGREE || ms[m] == CNV_S_CONTEST)
                && ps[p] == ps[o]) d1++;
            else if (ms[m] == CNV_S_WITHDRAW && gs[g] != CNV_GROUNDED
                     && ps[p] != ps[o]) d2++;
            else if (ms[m] == CNV_S_UTTER
                     && gs[g] == CNV_CONTESTED) d3++;
            else if (ms[m] == CNV_S_REPAIR
                     && gs[g] == CNV_CONTESTED
                     && vs[v] != CNV_VALIDITY_RIGHTNESS
                     && ps[p] != ps[o]) d4++;
            else assert(!"a fifth divergence class exists");
        }
    }
    assert(d1 == 12);
    assert(d2 == 12);
    assert(d3 == 12);
    assert(d4 == 4);
    assert(total == 40);
}

/* ============================================================
 * AD — the duality invariant (structural)
 * ============================================================ */

static void test_ad1_the_strict_branches_are_role_exclusive(void)
{
    /* In the strict reading, no move of a branch state (OFFERED,
     * CONTESTED) is offered to BOTH parties — every offered branch
     * is one role's move, the dual projection's complement. */
    static const cnv_ground gs[2] = { CNV_OFFERED, CNV_CONTESTED };
    static const cnv_validity vs[3] =
        { CNV_VALIDITY_TRUTH, CNV_VALIDITY_RIGHTNESS, CNV_VALIDITY_SINCERITY };
    static const cnv_smove ms[5] =
        { CNV_S_UTTER, CNV_S_AGREE, CNV_S_CONTEST,
          CNV_S_REPAIR, CNV_S_WITHDRAW };
    for (int g = 0; g < 2; g++)
    for (int v = 0; v < 3; v++)
    for (int o = 0; o < 2; o++)
    for (int m = 0; m < 5; m++)
        assert(!(cnv_session_offered(CNV_SES_STRICT_DUAL, gs[g], vs[v],
                                     (cnv_party)o, ms[m], CNV_PARTY_A)
              && cnv_session_offered(CNV_SES_STRICT_DUAL, gs[g], vs[v],
                                     (cnv_party)o, ms[m], CNV_PARTY_B)));
}

static void test_ad2_the_opening_external_choice(void)
{
    /* GROUNDED is the opening external choice: either party may
     * open (whoever utters becomes the offerer) — in BOTH readings,
     * so it is not a divergence; duality governs the open cycle,
     * not who opens it. */
    for (int cfg = 0; cfg <= 1; cfg++)
    for (int p = 0; p < 2; p++) {
        assert(cnv_session_offered((cnv_sconfig)cfg, CNV_GROUNDED,
                CNV_VALIDITY_TRUTH, CNV_PARTY_A, CNV_S_UTTER,
                (cnv_party)p));
        for (int m = 1; m < 5; m++)
            assert(!cnv_session_offered((cnv_sconfig)cfg, CNV_GROUNDED,
                    CNV_VALIDITY_TRUTH, CNV_PARTY_A,
                    (cnv_smove)m, (cnv_party)p));
    }
}

static void test_ad3_no_dead_state_in_either_reading(void)
{
    /* Every protocol state offers at least one move to someone, in
     * BOTH readings (the strict one included — the deadlock-freedom
     * echo: a contested rightness state still offers the offerer's
     * withdrawal). */
    static const cnv_ground gs[3] =
        { CNV_GROUNDED, CNV_OFFERED, CNV_CONTESTED };
    static const cnv_validity vs[3] =
        { CNV_VALIDITY_TRUTH, CNV_VALIDITY_RIGHTNESS, CNV_VALIDITY_SINCERITY };
    for (int cfg = 0; cfg <= 1; cfg++)
    for (int g = 0; g < 3; g++)
    for (int v = 0; v < 3; v++) {
        bool any = false;
        for (int m = 0; m < 5 && !any; m++)
            for (int p = 0; p < 2 && !any; p++)
                any = cnv_session_offered((cnv_sconfig)cfg, gs[g], vs[v],
                                          CNV_PARTY_A, (cnv_smove)m,
                                          (cnv_party)p);
        assert(any);
    }
}

/* ============================================================
 * AE — the value-layer boundary
 * ============================================================ */

static void test_ae1_grounds_are_the_value_layer(void)
{
    /* An other-repair carrying anything but the demonstrated value:
     * structurally typed (the checker is silent — repair IS offered
     * to the slot owner), kernel-rejected on grounds. The boundary
     * class, named: the runner's GROUNDS code is produced by the
     * kernel's arithmetic, never by the checker's structure. */
    cnv_init(&C);
    (void)build_topic("w0", 0);
    cnv_set_repair_order(&C, CNV_REPAIR_OTHER_FIRST);
    cnv_session s;
    cnv_session_init(&s, 1, CNV_SES_CANONICAL, CNV_REPAIR_OTHER_FIRST);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 8),
        s_repair(0, CNV_PARTY_B, 9)       /* not the demonstrated value */
    };
    cnv_serr e = CNV_SES_OK;
    assert(cnv_session_check(&s, sc, 3, &e) == 3);   /* typed: offered */
    assert(e == CNV_SES_OK);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, sc, 3, &e) == 2);     /* rejected anyway */
    assert(e == CNV_SES_ERR_GROUNDS);
    assert(cnv_other_repair_rejects(&C) == 1);
}

static void test_ae2_sincerity_binds_the_self_repair(void)
{
    /* The sincerity evidence binding, same boundary: the state
     * level offers the offerer's repair; the kernel rejects any
     * self-repair that is not the demonstrated value. */
    cnv_init(&C);
    (void)build_topic("w0", 0);
    cnv_session s;
    cnv_session_init(&s, 1, CNV_SES_CANONICAL, CNV_REPAIR_SELF_FIRST);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_SINCERITY, 10),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 8),
        s_repair(0, CNV_PARTY_A, 9)       /* say, not show */
    };
    cnv_serr e = CNV_SES_OK;
    assert(cnv_session_check(&s, sc, 3, &e) == 3);
    assert(e == CNV_SES_OK);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, sc, 3, &e) == 2);
    assert(e == CNV_SES_ERR_GROUNDS);
    assert(cnv_claim_mismatch_rejects(&C) == 1);
}

static void test_ae3_the_label_is_the_value_layer(void)
{
    /* The uptake labels: the type offers both; the ARITHMETIC
     * decides which fired — a script that mislabels its outcome
     * halts with LABEL, and the kernel HAS advanced (the script's
     * flow claim was wrong, not its sequencing). */
    cnv_init(&C);
    (void)build_topic("w0", 0);
    cnv_session s;
    cnv_session_init(&s, 1, CNV_SES_CANONICAL, CNV_REPAIR_SELF_FIRST);

    cnv_sstep mis_sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_take(CNV_S_AGREE, 0, CNV_PARTY_B, 8)   /* the arithmetic contests */
    };
    cnv_serr e = CNV_SES_OK;
    assert(cnv_session_check(&s, mis_sc, 2, &e) == 2);
    assert(e == CNV_SES_OK);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, mis_sc, 2, &e) == 1);
    assert(e == CNV_SES_ERR_LABEL);
    assert(cnv_ground_of(&C, 0) == CNV_CONTESTED);   /* advanced */

    cnv_sstep rev_sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 10)   /* the arithmetic agrees */
    };
    e = CNV_SES_OK;
    assert(cnv_session_check(&s, rev_sc, 2, &e) == 2);
    assert(e == CNV_SES_OK);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, rev_sc, 2, &e) == 1);
    assert(e == CNV_SES_ERR_LABEL);
    assert(cnv_ground_of(&C, 0) == CNV_GROUNDED);   /* advanced */
}

static void test_ae4_the_two_instruments_differ_exactly_there(void)
{
    /* The summary: where sequencing fails, both instruments stop at
     * the same index; where only the value layer fails, the checker
     * is silent and the runner is not. Two scripts, one boundary. */
    cnv_init(&C);
    (void)build_topic("w0", 0);

    /* Sequencing first: */
    cnv_sstep seq_sc[] = {
        s_repair(0, CNV_PARTY_A, 5),              /* not contested */
        s_take(CNV_S_AGREE, 0, CNV_PARTY_B, 5)
    };
    cnv_session s;
    cnv_session_init(&s, 1, CNV_SES_CANONICAL, CNV_REPAIR_SELF_FIRST);
    cnv_serr e = CNV_SES_OK;
    assert(cnv_session_check(&s, seq_sc, 2, &e) == 0);
    assert(e == CNV_SES_ERR_NOT_CONTESTED);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, seq_sc, 2, &e) == 0);
    assert(e == CNV_SES_ERR_NOT_CONTESTED);

    /* Value only: */
    cnv_set_repair_order(&C, CNV_REPAIR_OTHER_FIRST);
    cnv_session s2;
    cnv_session_init(&s2, 1, CNV_SES_CANONICAL, CNV_REPAIR_OTHER_FIRST);
    cnv_sstep val_sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 8),
        s_repair(0, CNV_PARTY_B, 9),               /* grounds, not structure */
        s_take(CNV_S_AGREE, 0, CNV_PARTY_A, 9)
    };
    e = CNV_SES_OK;
    assert(cnv_session_check(&s2, val_sc, 4, &e) == 4);   /* fully typed */
    assert(e == CNV_SES_OK);
    e = CNV_SES_OK;
    assert(cnv_session_run(&C, val_sc, 4, &e) == 2);      /* not run */
    assert(e == CNV_SES_ERR_GROUNDS);
}

/* ============================================================
 * AF — the substrate, and determinism
 * ============================================================ */

static void test_af1_the_protocol_storm(void)
{
    /* 25 steps over three topics — grounding, self-repairs, a
     * sincerity cycle, a rightness withdrawal, an other-repair
     * rotation, a re-contest — all typed and all run, and the
     * substrate is UNTOUCHED (ADR-0040's Decision 5): no value
     * moved, no log entry, no work counter, no turn ever opened. */
    cnv_session s;
    aa_world(&s, 3, CNV_REPAIR_SELF_FIRST);
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_take(CNV_S_AGREE, 0, CNV_PARTY_B, 10),
        s_utter(0, CNV_PARTY_B, CNV_VALIDITY_TRUTH, 5),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_A, 7),
        s_repair(0, CNV_PARTY_B, 7),
        s_take(CNV_S_AGREE, 0, CNV_PARTY_A, 7),
        s_utter(1, CNV_PARTY_A, CNV_VALIDITY_SINCERITY, 3),
        s_take(CNV_S_CONTEST, 1, CNV_PARTY_B, 9),
        s_repair(1, CNV_PARTY_A, 9),
        s_take(CNV_S_AGREE, 1, CNV_PARTY_B, 9),
        s_utter(2, CNV_PARTY_A, CNV_VALIDITY_RIGHTNESS, 4),
        s_take(CNV_S_CONTEST, 2, CNV_PARTY_B, 6),
        s_withdraw(2, CNV_PARTY_A),
        s_utter(0, CNV_PARTY_B, CNV_VALIDITY_TRUTH, 10),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_A, 12),
        s_repair(0, CNV_PARTY_B, 12),
        s_take(CNV_S_AGREE, 0, CNV_PARTY_A, 12),
        s_utter(2, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 8),
        s_take(CNV_S_CONTEST, 2, CNV_PARTY_B, 6),
        s_repair(2, CNV_PARTY_A, 6),
        s_take(CNV_S_CONTEST, 2, CNV_PARTY_B, 9),
        s_repair(2, CNV_PARTY_A, 9),
        s_take(CNV_S_AGREE, 2, CNV_PARTY_B, 9),
        s_utter(1, CNV_PARTY_B, CNV_VALIDITY_TRUTH, 1),
        s_take(CNV_S_AGREE, 1, CNV_PARTY_A, 1)
    };
    int n = (int)(sizeof sc / sizeof sc[0]);
    assert(n == 25);
    play_script(&s, sc, n);

    /* The substrate: */
    for (int t = 0; t < 3; t++) {
        assert(cnv_value(&C, t) == 0);      /* no write ever ran */
        assert(cnv_journal_len(&C, t) == 0);
    }
    assert(cnv_log_len(&C) == 0);
    assert(cnv_turn_count(&C) == 0);
    assert(cnv_work_journal_probes(&C) == 0);
    assert(cnv_work_scan_visits(&C) == 0);
    assert(cnv_work_derives(&C) == 0);

    /* The protocol ledger is NOT untouched — it is the protocol's
     * own accounting (the two loops stay decoupled, each keeps its
     * books): */
    assert(cnv_uptake_count(&C) == 12);
    assert(cnv_repair_count(&C) == 5);
    assert(cnv_breakdown_count(&C) == 6);
    assert(cnv_withdraw_count(&C) == 1);
    assert(cnv_surprise_total(&C) == 2 + 6 + 2 + 2 + 2 + 3);
}

static void test_af2_the_checker_is_deterministic(void)
{
    /* The same script, twice, from identically initialized
    * sessions: the same state after every step (the checker is a
    * pure function of the event stream — integer-only,
    * replayable, no wall clock). */
    cnv_sstep sc[] = {
        s_utter(0, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 8),
        s_repair(0, CNV_PARTY_A, 8),
        s_take(CNV_S_CONTEST, 0, CNV_PARTY_B, 9),
        s_withdraw(0, CNV_PARTY_A)
    };
    cnv_session a, b;
    cnv_session_init(&a, 1, CNV_SES_CANONICAL, CNV_REPAIR_SELF_FIRST);
    cnv_session_init(&b, 1, CNV_SES_CANONICAL, CNV_REPAIR_SELF_FIRST);
    for (int i = 0; i < 5; i++) {
        assert(cnv_session_step(&a, &sc[i]) == CNV_SES_OK);
        assert(cnv_session_step(&b, &sc[i]) == CNV_SES_OK);
        assert(cnv_session_ground(&a, 0) == cnv_session_ground(&b, 0));
        assert(cnv_session_offerer(&a, 0) == cnv_session_offerer(&b, 0));
        assert(cnv_session_claim(&a, 0) == cnv_session_claim(&b, 0));
        assert(cnv_session_slot_open(&a, 0) == cnv_session_slot_open(&b, 0));
        assert(cnv_session_slot_party(&a, 0) == cnv_session_slot_party(&b, 0));
    }
}

int main(void)
{
    printf("[Conversation kernel — session suite]\n\n");

    TEST(aa1_the_grounding_cycle);
    TEST(aa2_the_self_repair_cycle);
    TEST(aa3_the_rotating_other_repair);
    TEST(aa4_the_unrepaired_exit);
    TEST(aa5_the_early_retraction);
    TEST(aa6_the_recursion_deep_repair_cycles);
    TEST(aa7_two_topics_interleaved);
    TEST(aa8_the_contested_reset);
    TEST(aa9_the_typed_offers_carried);
    TEST(aa10_the_open_vocabulary_permissive);

    TEST(ab1_uptake_with_no_open_offer);
    TEST(ab2_the_double_offer);
    TEST(ab3_repair_out_of_contested);
    TEST(ab4_withdraw_while_grounded);
    TEST(ab5_bad_topic);
    TEST(ab6_the_deferral_index_and_the_slot_pass);
    TEST(ab7_the_rightness_repair_not_offered);
    TEST(ab8_the_malformed_party);

    TEST(ac1_d1_the_offerer_self_answer);
    TEST(ac2_d2_the_non_offerer_retraction);
    TEST(ac3_d3_the_contested_reset);
    TEST(ac4_d4_the_role_swapping_repair);
    TEST(ac5_the_divergence_census);

    TEST(ad1_the_strict_branches_are_role_exclusive);
    TEST(ad2_the_opening_external_choice);
    TEST(ad3_no_dead_state_in_either_reading);

    TEST(ae1_grounds_are_the_value_layer);
    TEST(ae2_sincerity_binds_the_self_repair);
    TEST(ae3_the_label_is_the_value_layer);
    TEST(ae4_the_two_instruments_differ_exactly_there);

    TEST(af1_the_protocol_storm);
    TEST(af2_the_checker_is_deterministic);

    printf("\n-------------------\n%d/%d passed\n",
           g_tests_pass, g_tests_run);
    return g_tests_pass == g_tests_run ? 0 : 1;
}
