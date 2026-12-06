/*
 * test_cnv_taxonomy.c — theorem T7 falsified or held: the breakdown
 * taxonomy (ADR-0042, the T-W2 landing — the web excavation's
 * second registered protocol-layer arm under ADR-0040's layer
 * mapping), the instrument the ADR-0009 disposition is armed with
 *
 *   V — the typed offer: the untyped forms raise TRUTH claims (the
 *       compatibility default — the truth regime IS ADR-0041's
 *       grounds, so every pre-0042 script passes unmodified); the
 *       claim's TYPE is carried across the repair cycle; and the
 *       vocabulary is OPEN — an unnamed fourth claim (the
 *       universal-pragmatics Verstaendlichkeit form) is
 *       representable and behaves permissively
 *
 *   W — the impasse axis, DERIVED (no setter exists anywhere):
 *       CONFLICT (a fresh equal-magnitude data disagreement), TIE
 *       (the situation shifted under the claim — the topic word's
 *       own epoch journal carries a committed change after the
 *       claim opened), NO_CHANGE (the failed claim was a same-value
 *       re-offer; precedence over TIE), CONSTRAINT (a move class
 *       blocked: grounds reject, claim-type reject, or the
 *       withdrawal exit — the classification outlives the state)
 *
 *   X — the repair-resource matching: a RIGHTNESS contest resolves
 *       by withdrawal, not re-offer (the re-offer class is
 *       rejected, counted — and the slot machine runs FIRST: an
 *       ordering instrument before a resource instrument); a
 *       SINCERITY contest is evidence-bound both ways (the doubted
 *       intent is not its own grounds — show, not say); a TRUTH
 *       contest keeps ADR-0041's grounds untouched
 *
 *   Y — the corpus classification battery (T-W2's own falsifier):
 *       the four canonical breakdown classes each land in one cell —
 *       INTERPRETANT_MISMATCH -> (conflict, truth), SITUATION_SHIFT
 *       -> (tie, rightness), LOOP_STALL -> (no-change, truth),
 *       AFFORDANCE_LOST -> (constraint, truth). The sincerity cell
 *       stands OPEN: reachable, exercised, and populated by no v4
 *       class — the category vocabulary's own blindness, a finding
 *       the battery names rather than hides. The registered
 *       falsifier (a residual class fitting neither axis) fires the
 *       day a corpus class breaks this battery.
 *
 *   Z — the ledger accumulates coherently; and the substrate is
 *       undisturbed (the typed storm never touches values, the
 *       log, or the work counters — ADR-0040's Decision 5).
 *
 * Build (or: make, in conv/):
 *   cc -std=c17 -I include tests/test_cnv_taxonomy.c src/cnv_core.c \
 *       -o build/test_cnv_taxonomy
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
 * V — the typed offer and the open vocabulary
 * ============================================================ */

static void test_v1_the_default_claim_and_the_carried_type(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    /* The untyped form raises a TRUTH claim — the compatibility
     * default (the conservative reading: the truth regime IS
     * ADR-0041's grounds). */
    assert(cnv_utter(&C, a, 10) == 0);
    assert(cnv_validity_of(&C, a) == CNV_VALIDITY_TRUTH);
    assert(cnv_uptake(&C, a, 8) == 2);
    assert(cnv_ground_of(&C, a) == CNV_CONTESTED);
    assert(cnv_repair(&C, a, 8) == 0);
    /* The claim's TYPE is carried across the repair cycle. */
    assert(cnv_validity_of(&C, a) == CNV_VALIDITY_TRUTH);
    assert(cnv_uptake(&C, a, 8) == 0);
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);

    /* The typed form reads back what it declared. */
    assert(cnv_utter_typed(&C, a, CNV_PARTY_B, CNV_VALIDITY_SINCERITY, 5) == 0);
    assert(cnv_validity_of(&C, a) == CNV_VALIDITY_SINCERITY);
    assert(cnv_uptake(&C, a, 3) == 2);
    /* Sincerity's evidence-bound self-repair: the demonstrated value. */
    assert(cnv_repair(&C, a, 3) == 0);
    assert(cnv_validity_of(&C, a) == CNV_VALIDITY_SINCERITY);   /* carried */
    assert(cnv_uptake(&C, a, 3) == 0);
    assert(cnv_claim_mismatch_rejects(&C) == 0);
}

static void test_v2_the_open_vocabulary(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    /* An unnamed FOURTH claim (the universal-pragmatics
     * Verstaendlichkeit form) is representable — the kernel never
     * dispatches on a closed count — and behaves permissively:
     * the truth regime. */
    cnv_validity verstaendlichkeit = (cnv_validity)3;
    assert(cnv_utter_typed(&C, a, CNV_PARTY_A, verstaendlichkeit, 10) == 0);
    assert(cnv_validity_of(&C, a) == verstaendlichkeit);
    assert(cnv_uptake(&C, a, 7) == 3);
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_CONFLICT);

    /* Permissive: the self-repair carries ANY claim — no
     * sincerity-style evidence binding for the unnamed. */
    assert(cnv_repair(&C, a, 9) == 0);
    assert(cnv_claim_mismatch_rejects(&C) == 0);
    assert(cnv_uptake(&C, a, 7) == 2);       /* contested again */

    /* The standing demonstrated constraint still binds the
     * other-repair (the truth regime's grounds). */
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 8) == CNV_ERR);  /* slot */
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 8) == CNV_ERR);  /* grounds */
    assert(cnv_other_repair_rejects(&C) == 1);
    assert(cnv_claim_mismatch_rejects(&C) == 0);
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == 0);        /* evidence */
    assert(cnv_validity_of(&C, a) == verstaendlichkeit);          /* carried */
    assert(cnv_uptake(&C, a, 7) == 0);
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);
}

/* ============================================================
 * W — the impasse axis, derived
 * ============================================================ */

static void test_w1_conflict_the_fresh_mismatch(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_NONE);   /* never contested */
    assert(cnv_utter(&C, a, 10) == 0);
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_NONE);   /* an offer is not a contest */
    assert(cnv_uptake(&C, a, 7) == 3);
    assert(cnv_ground_of(&C, a) == CNV_CONTESTED);
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_CONFLICT);
}

static void test_w2_tie_the_situation_shifted(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    assert(cnv_utter(&C, a, 10) == 0);
    /* The situation shifts: the topic word's value commits while
     * the claim stands. */
    int t = cnv_begin(&C);
    assert(t >= 1);
    assert(cnv_write(&C, t, a, 42) == 0);
    assert(cnv_commit(&C, t) == 1);
    assert(cnv_value(&C, a) == 42);
    assert(cnv_ground_of(&C, a) == CNV_OFFERED);  /* a write is not a protocol move */
    assert(cnv_uptake(&C, a, 7) == 3);
    assert(cnv_ground_of(&C, a) == CNV_CONTESTED);
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_TIE);

    /* A DIFFERENT word's shift does not classify this topic: the
     * derivation reads the TOPIC word's own journal. */
    int b = build_topic("b", 0);
    assert(cnv_utter(&C, b, 5) == 0);
    t = cnv_begin(&C);
    assert(cnv_write(&C, t, a, 43) == 0);          /* a shifts, not b */
    assert(cnv_commit(&C, t) == 2);
    assert(cnv_uptake(&C, b, 3) == 2);
    assert(cnv_impasse_of(&C, b) == CNV_IMPASSE_CONFLICT);
}

static void test_w3_no_change_the_same_value_reoffer(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    assert(cnv_utter(&C, a, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_CONFLICT);

    /* The same-value re-offer: the move happened, nothing moved. */
    assert(cnv_repair(&C, a, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_NO_CHANGE);

    /* A different-value re-offer is a fresh classification. */
    assert(cnv_repair(&C, a, 9) == 0);
    assert(cnv_uptake(&C, a, 7) == 2);
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_CONFLICT);

    /* Precedence: a same-value re-offer on a shifted situation
     * still reads NO_CHANGE — the repair history is the newer
     * protocol event. */
    assert(cnv_repair(&C, a, 9) == 0);               /* == the failed claim */
    int t = cnv_begin(&C);
    assert(cnv_write(&C, t, a, 42) == 0);             /* the situation shifts too */
    assert(cnv_commit(&C, t) == 1);
    assert(cnv_uptake(&C, a, 7) == 2);
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_NO_CHANGE);
}

static void test_w4_constraint_the_blocked_move_classes(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    /* The grounds reject blocks the other's move class. */
    assert(cnv_utter(&C, a, 10) == 0);                        /* offerer A */
    assert(cnv_uptake(&C, a, 7) == 3);
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_CONFLICT);
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 8) == CNV_ERR);  /* the slot defers B */
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_CONFLICT);    /* a deferral is an ordering, not a block */
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 8) == CNV_ERR);   /* the grounds reject */
    assert(cnv_other_repair_rejects(&C) == 1);
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_CONSTRAINT);

    /* The claim-type reject blocks the re-offer class. */
    int b = build_topic("b", 0);
    assert(cnv_utter_typed(&C, b, CNV_PARTY_A, CNV_VALIDITY_RIGHTNESS, 5) == 0);
    assert(cnv_uptake(&C, b, 3) == 2);
    assert(cnv_repair(&C, b, 4) == CNV_ERR);
    assert(cnv_claim_mismatch_rejects(&C) == 1);
    assert(cnv_impasse_of(&C, b) == CNV_IMPASSE_CONSTRAINT);

    /* The withdrawal exit: the repair target itself is gone. */
    assert(cnv_withdraw(&C, b) == 0);
    assert(cnv_ground_of(&C, b) == CNV_GROUNDED);
    assert(cnv_impasse_of(&C, b) == CNV_IMPASSE_CONSTRAINT);  /* sticky, post-exit */
    assert(cnv_withdraw_count(&C) == 1);
}

static void test_w5_no_setter_only_events_move_it(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);
    int b = build_topic("b", 0);

    assert(cnv_utter(&C, a, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_CONFLICT);

    /* Non-events never move the classification: queries, a turn
     * committed on ANOTHER word, a memoized no-op write (value
     * equality: no journal entry, no shift evidence). */
    assert(cnv_value(&C, a) == 0);
    int t = cnv_begin(&C);
    assert(cnv_write(&C, t, b, 99) == 0);            /* b commits, not a */
    assert(cnv_commit(&C, t) == 1);
    t = cnv_begin(&C);
    assert(cnv_write(&C, t, a, 0) == 0);             /* the same value: a no-op */
    assert(cnv_commit(&C, t) == 2);
    assert(cnv_journal_len(&C, a) == 0);            /* no journal entry */
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_CONFLICT);

    /* A repair ACCEPTANCE is not a contested-state event either:
     * the sticky record waits for the next mismatch. */
    assert(cnv_repair(&C, a, 9) == 0);
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_CONFLICT);   /* unchanged */
    assert(cnv_uptake(&C, a, 7) == 2);                       /* re-classified */
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_CONFLICT);   /* 9 was a different-value re-offer */
}

/* ============================================================
 * X — the repair-resource matching
 * ============================================================ */

static void test_x1_rightness_resolves_by_withdrawal(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    assert(cnv_utter_typed(&C, a, CNV_PARTY_A, CNV_VALIDITY_RIGHTNESS, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);
    assert(cnv_ground_of(&C, a) == CNV_CONTESTED);

    /* An inappropriate act is retracted, not re-valued: the
     * re-offer class is not this contest's resource. */
    assert(cnv_repair(&C, a, 10) == CNV_ERR);          /* the offerer's attempt */
    assert(cnv_repair(&C, a, 7) == CNV_ERR);           /* even the demonstrated value */
    assert(cnv_claim_mismatch_rejects(&C) == 2);
    assert(cnv_repair_deferrals(&C) == 0);             /* the slot never ran: A owns it */
    assert(cnv_ground_of(&C, a) == CNV_CONTESTED);     /* nothing moved */
    assert(cnv_repair_count(&C) == 0);

    /* The other party: the slot runs FIRST (opportunities before
     * resources), then the matching rejects. */
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == CNV_ERR);  /* the slot defers B */
    assert(cnv_repair_deferrals(&C) == 1);
    assert(cnv_claim_mismatch_rejects(&C) == 2);              /* the order's instrument, not the resource's */
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == CNV_ERR);  /* the matching rejects */
    assert(cnv_claim_mismatch_rejects(&C) == 3);
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_CONSTRAINT);

    /* The matched resource: withdrawal resolves the contest
     * without a repair. */
    assert(cnv_withdraw(&C, a) == 0);
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);
    assert(cnv_repair_count(&C) == 0);
    assert(cnv_withdraw_count(&C) == 1);
    assert(cnv_value(&C, a) == 0);                     /* the value untouched */
}

static void test_x2_sincerity_is_evidence_bound_both_ways(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    assert(cnv_utter_typed(&C, a, CNV_PARTY_A, CNV_VALIDITY_SINCERITY, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);

    /* The doubted intent is not its own grounds: the offerer's
     * self-repair must re-offer what they DEMONSTRATED. */
    assert(cnv_repair(&C, a, 9) == CNV_ERR);           /* a novel claim: rejected */
    assert(cnv_claim_mismatch_rejects(&C) == 1);
    assert(cnv_ground_of(&C, a) == CNV_CONTESTED);
    assert(cnv_repair(&C, a, 7) == 0);                 /* show, not say */
    assert(cnv_ground_of(&C, a) == CNV_OFFERED);
    assert(cnv_uptake(&C, a, 7) == 0);
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);

    /* The other-repair keeps ADR-0041's standing demonstrated
     * constraint — the sincerity mirror binds the SELF, not the
     * other (the standing counter, not the new one). */
    assert(cnv_utter_typed(&C, a, CNV_PARTY_A, CNV_VALIDITY_SINCERITY, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 8) == CNV_ERR);  /* slot */
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 8) == CNV_ERR);  /* grounds */
    assert(cnv_other_repair_rejects(&C) == 1);
    assert(cnv_claim_mismatch_rejects(&C) == 1);              /* from the first half only */
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 7) == 0);
    assert(cnv_uptake(&C, a, 7) == 0);
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);
}

static void test_x3_truth_keeps_the_0041_grounds(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    assert(cnv_utter(&C, a, 10) == 0);                 /* untyped = truth */
    assert(cnv_uptake(&C, a, 7) == 3);
    /* The offerer's intent carries any re-offer. */
    assert(cnv_repair(&C, a, 123) == 0);
    assert(cnv_claim_mismatch_rejects(&C) == 0);
    /* The non-offerer's only grounds are the evidence. */
    assert(cnv_uptake(&C, a, 120) == 3);
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 121) == CNV_ERR);  /* slot */
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 121) == CNV_ERR);  /* grounds */
    assert(cnv_other_repair_rejects(&C) == 1);
    assert(cnv_repair_as(&C, a, CNV_PARTY_B, 120) == 0);
    assert(cnv_uptake(&C, a, 120) == 0);
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);
    /* The truth regime never pays the new counter. */
    assert(cnv_claim_mismatch_rejects(&C) == 0);
}

/* ============================================================
 * Y — the corpus classification battery (the registered falsifier)
 * ============================================================ */

static void test_y1_interpretant_mismatch(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    /* v4: the actor misread the representamen — the uptake
     * demonstrates a value the claim does not carry. A truth
     * claim, freshly contested: the plain misreading. */
    assert(cnv_utter_typed(&C, a, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);
    assert(cnv_ground_of(&C, a) == CNV_CONTESTED);
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_CONFLICT);
    assert(cnv_validity_of(&C, a) == CNV_VALIDITY_TRUTH);
}

static void test_y2_situation_shift(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    /* v4: the situation changed; the old relations no longer hold.
     * The claim was true of the world it was made in — what the
     * shift contests is the ACT's appropriateness (rightness), and
     * two live positions stand with no preference between them. */
    assert(cnv_utter_typed(&C, a, CNV_PARTY_A, CNV_VALIDITY_RIGHTNESS, 10) == 0);
    int t = cnv_begin(&C);
    assert(cnv_write(&C, t, a, 42) == 0);
    assert(cnv_commit(&C, t) == 1);
    assert(cnv_uptake(&C, a, 7) == 3);
    assert(cnv_ground_of(&C, a) == CNV_CONTESTED);
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_TIE);
    assert(cnv_validity_of(&C, a) == CNV_VALIDITY_RIGHTNESS);

    /* The matched resolution: a stale act is retracted, not
     * re-valued. */
    assert(cnv_withdraw(&C, a) == 0);
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);
}

static void test_y3_loop_stall(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    /* v4: the semantic loop broke — the same state claim re-offered
     * against the same contrary demonstration, forever. The
     * contested claim stays a TRUTH claim (the state); the impasse
     * is the re-offer's own history: the move happened, nothing
     * moved. */
    assert(cnv_utter_typed(&C, a, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);                /* contested: conflict */
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_CONFLICT);
    assert(cnv_repair(&C, a, 10) == 0);               /* the same value: the loop spins */
    assert(cnv_uptake(&C, a, 7) == 3);                /* the same refusal */
    assert(cnv_ground_of(&C, a) == CNV_CONTESTED);
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_NO_CHANGE);
    assert(cnv_validity_of(&C, a) == CNV_VALIDITY_TRUTH);
}

static void test_y4_affordance_lost(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);

    /* v4: the tool stopped withdrawing — the offer's own backing
     * is gone. The contested claim was about the state (which
     * moves exist); the exit is the retraction itself, and the
     * classification outlives it. */
    assert(cnv_utter_typed(&C, a, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_CONFLICT);   /* how it arose */
    assert(cnv_withdraw(&C, a) == 0);                         /* the offer dies */
    assert(cnv_ground_of(&C, a) == CNV_GROUNDED);
    assert(cnv_impasse_of(&C, a) == CNV_IMPASSE_CONSTRAINT); /* the exit's trace */
    assert(cnv_validity_of(&C, a) == CNV_VALIDITY_TRUTH);
    assert(cnv_withdraw_count(&C) == 1);
}

static void test_y5_the_cells_discriminate_the_falsifier_stays_live(void)
{
    /* The four corpus cells, re-derived in ONE world (four
     * topics): the battery's own summary. The taxonomy
     * discriminates the corpus iff the four cells are pairwise
     * distinct — a fifth class MERGING onto an existing cell is a
     * finding; a class landing on NO cell is the registered
     * falsifier firing. The sincerity cell stands open: reachable
     * and exercised (X2), populated by no v4 class — the
     * enumeration vocabulary's own blindness, named here rather
     * than hidden. */
    cnv_init(&C);
    int c1 = build_topic("c1", 0);
    int c2 = build_topic("c2", 0);
    int c3 = build_topic("c3", 0);
    int c4 = build_topic("c4", 0);

    /* c1: interpretant mismatch -> (conflict, truth) */
    assert(cnv_utter_typed(&C, c1, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10) == 0);
    assert(cnv_uptake(&C, c1, 7) == 3);

    /* c2: situation shift -> (tie, rightness) */
    assert(cnv_utter_typed(&C, c2, CNV_PARTY_A, CNV_VALIDITY_RIGHTNESS, 10) == 0);
    int t = cnv_begin(&C);
    assert(cnv_write(&C, t, c2, 42) == 0);
    assert(cnv_commit(&C, t) == 1);
    assert(cnv_uptake(&C, c2, 7) == 3);

    /* c3: loop stall -> (no-change, truth) */
    assert(cnv_utter_typed(&C, c3, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10) == 0);
    assert(cnv_uptake(&C, c3, 7) == 3);
    assert(cnv_repair(&C, c3, 10) == 0);
    assert(cnv_uptake(&C, c3, 7) == 3);

    /* c4: affordance lost -> (constraint, truth) */
    assert(cnv_utter_typed(&C, c4, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10) == 0);
    assert(cnv_uptake(&C, c4, 7) == 3);
    assert(cnv_withdraw(&C, c4) == 0);

    cnv_impasse im[4] = { cnv_impasse_of(&C, c1), cnv_impasse_of(&C, c2),
                         cnv_impasse_of(&C, c3), cnv_impasse_of(&C, c4) };
    cnv_validity   cl[4] = { cnv_validity_of(&C, c1), cnv_validity_of(&C, c2),
                         cnv_validity_of(&C, c3), cnv_validity_of(&C, c4) };

    /* The pinned cells. */
    assert(im[0] == CNV_IMPASSE_CONFLICT   && cl[0] == CNV_VALIDITY_TRUTH);
    assert(im[1] == CNV_IMPASSE_TIE        && cl[1] == CNV_VALIDITY_RIGHTNESS);
    assert(im[2] == CNV_IMPASSE_NO_CHANGE  && cl[2] == CNV_VALIDITY_TRUTH);
    assert(im[3] == CNV_IMPASSE_CONSTRAINT && cl[3] == CNV_VALIDITY_TRUTH);

    /* Pairwise distinct: the taxonomy discriminates all four
     * classes. */
    for (int i = 0; i < 4; i++) {
        for (int j = i + 1; j < 4; j++) {
            assert(im[i] != im[j] || cl[i] != cl[j]);
        }
    }

    /* The open cell, named: sincerity is reachable and governed
     * (X2's regime) — no v4 breakdown class lands on it. */
    int c5 = build_topic("c5", 0);
    assert(cnv_utter_typed(&C, c5, CNV_PARTY_A, CNV_VALIDITY_SINCERITY, 10) == 0);
    assert(cnv_uptake(&C, c5, 7) == 3);
    assert(cnv_repair(&C, c5, 9) == CNV_ERR);        /* evidence-bound: the regime lives */
    assert(cnv_claim_mismatch_rejects(&C) == 1);
    assert(im[0] == CNV_IMPASSE_CONFLICT);           /* c5 is not a corpus class */
}

/* ============================================================
 * Z — the ledger and the substrate
 * ============================================================ */

static void test_z1_the_ledger_accumulates(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);
    int b = build_topic("b", 0);

    /* A rightness contest resolved by retraction. */
    assert(cnv_utter_typed(&C, a, CNV_PARTY_A, CNV_VALIDITY_RIGHTNESS, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);
    assert(cnv_repair(&C, a, 8) == CNV_ERR);
    assert(cnv_withdraw(&C, a) == 0);

    /* A sincerity contest resolved by the evidence-bound
     * concession. */
    assert(cnv_utter_typed(&C, b, CNV_PARTY_A, CNV_VALIDITY_SINCERITY, 10) == 0);
    assert(cnv_uptake(&C, b, 7) == 3);
    assert(cnv_repair(&C, b, 9) == CNV_ERR);          /* show, not say */
    assert(cnv_repair(&C, b, 7) == 0);
    assert(cnv_uptake(&C, b, 7) == 0);

    /* The new counters, coherent with the pre-existing ledger. */
    assert(cnv_claim_mismatch_rejects(&C) == 2);      /* 1 rightness + 1 sincerity */
    assert(cnv_withdraw_count(&C) == 1);
    assert(cnv_repair_count(&C) == 1);
    assert(cnv_breakdown_count(&C) == 2);
    assert(cnv_uptake_count(&C) == 3);
    assert(cnv_surprise_total(&C) == 6);              /* 3 + 3 + 0 */
    assert(cnv_repair_deferrals(&C) == 0);            /* the slot never ran */
    assert(cnv_other_repair_rejects(&C) == 0);
}

static void test_z2_the_substrate_is_undisturbed(void)
{
    cnv_init(&C);
    int a = build_topic("a", 0);
    int b = build_topic("b", 0);

    /* The typed storm: typed offers, a claim-type rejection, and a
     * withdrawal — the substrate never moves. */
    assert(cnv_utter_typed(&C, a, CNV_PARTY_A, CNV_VALIDITY_RIGHTNESS, 10) == 0);
    assert(cnv_uptake(&C, a, 7) == 3);
    assert(cnv_repair(&C, a, 8) == CNV_ERR);
    assert(cnv_withdraw(&C, a) == 0);
    int t = cnv_begin(&C);
    assert(cnv_write(&C, t, a, 42) == 0);
    assert(cnv_commit(&C, t) == 1);

    assert(cnv_value(&C, a) == 42);                    /* the ONLY value move is the write */
    assert(cnv_log_len(&C) == 1);                      /* the write alone: no protocol move ever logs */
    assert(cnv_journal_len(&C, a) == 1);
    assert(cnv_work_journal_probes(&C) == 0);          /* the storm never probed a journal */
    assert(cnv_work_scan_visits(&C) == 0);
    assert(cnv_work_derives(&C) == 0);

    /* A pre-0042 script passes unmodified on the v0.4.0 kernel:
     * the untyped forms are the truth forms (the compatibility
     * proof, the ADR-0037 pattern). */
    assert(cnv_utter(&C, b, 10) == 0);
    assert(cnv_uptake(&C, b, 7) == 3);
    assert(cnv_repair(&C, b, 7) == 0);
    assert(cnv_uptake(&C, b, 7) == 0);
    assert(cnv_ground_of(&C, b) == CNV_GROUNDED);
    assert(cnv_validity_of(&C, b) == CNV_VALIDITY_TRUTH);
    assert(cnv_impasse_of(&C, b) == CNV_IMPASSE_CONFLICT);   /* sticky, post-resolution */
    int64_t v = 0;
    assert(cnv_value_at(&C, b, 1, &v) == 0 && v == 0);      /* b never changed: the initial value */
    /* The storm logged nothing new; the ledger is the storm's alone. */
    assert(cnv_log_len(&C) == 1);
    assert(cnv_surprise_total(&C) == 6);
    assert(cnv_uptake_count(&C) == 3);
}

/* ============================================================
 * main
 * ============================================================ */

int main(void)
{
    printf("[Conversation kernel — taxonomy suite]\n\n");

    TEST(v1_the_default_claim_and_the_carried_type);
    TEST(v2_the_open_vocabulary);

    TEST(w1_conflict_the_fresh_mismatch);
    TEST(w2_tie_the_situation_shifted);
    TEST(w3_no_change_the_same_value_reoffer);
    TEST(w4_constraint_the_blocked_move_classes);
    TEST(w5_no_setter_only_events_move_it);

    TEST(x1_rightness_resolves_by_withdrawal);
    TEST(x2_sincerity_is_evidence_bound_both_ways);
    TEST(x3_truth_keeps_the_0041_grounds);

    TEST(y1_interpretant_mismatch);
    TEST(y2_situation_shift);
    TEST(y3_loop_stall);
    TEST(y4_affordance_lost);
    TEST(y5_the_cells_discriminate_the_falsifier_stays_live);

    TEST(z1_the_ledger_accumulates);
    TEST(z2_the_substrate_is_undisturbed);

    printf("\n-------------------\n%d/%d passed\n",
           g_tests_pass, g_tests_run);
    return g_tests_pass == g_tests_run ? 0 : 1;
}
