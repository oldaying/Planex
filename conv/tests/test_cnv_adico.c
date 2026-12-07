/*
 * test_cnv_adico.c — the T-W7 falsifier battery: the uptake
 * protocol's law as institutional statements (ADR-0044, the web
 * excavation's fourth registered protocol-layer arm under
 * ADR-0040's layer mapping). The registered falsifier: "a protocol
 * rule the grammar cannot parse." The letters continue past the
 * session suite's AF:
 *
 *   AG — the grammar itself: Crawford & Ostrom's typology as the
 *        parser's verdicts (strategy / norm / rule, plus the two
 *        structural rejections: a sanction with no deontic, a
 *        sanctioned permission), the vocabulary bounds, and the
 *        renderer's determinism + totality (ADR-0049: an
 *        out-of-vocabulary component renders as a loud -1, never
 *        an out-of-bounds index)
 *
 *   AH — the page: every one of the kernel's 17 regulative
 *        statements parses (none ill-formed, none a bare strategy
 *        — the registered falsifier NOT fired, and it stays live);
 *        the census (7 norms + 10 rules, the or-else vocabulary
 *        fully partitioned); and the ONE PAGE claim (22 rendered
 *        statements, each within the 79-column line discipline)
 *
 *   AI — the refusal sanctions, runnable: each REFUSED rule's
 *        violation script rejected by the kernel with the state
 *        unchanged, and the deferral rule's or-else (deferred,
 *        counted, the slot passes)
 *
 *   AJ — the content sanctions, runnable: the teach-back MUST (the
 *        mismatch becomes a contest, surprise debited), sincerity's
 *        show-not-say, rightness's withdrawal-only regime (with the
 *        type-before-grounds precedence pinned), and the other's
 *        evidence constraint
 *
 *   AK — the constitutive declarations, runnable: each counts-as
 *        row's status conferred (the no-setter discipline as an
 *        institution), the rotation, the exits' traces — and the
 *        transition cover: a 26-step storm over three topics in
 *        which every ground-state change maps to exactly one
 *        declaration's trigger event, no residual transition
 *
 *   AL — the substrate is undisturbed (values, the log, the work
 *        counters, the turn clock — ADR-0040's Decision 5, again)
 *        with the protocol ledger coherent, and the page is static
 *        and deterministic
 *
 * Build (or: make, in conv/):
 *   cc -std=c17 -I include tests/test_cnv_adico.c src/cnv_core.c \
 *       src/cnv_session.c src/cnv_adico.c -o build/test_cnv_adico
 */
#define _POSIX_C_SOURCE 200809L
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "planex/cnv.h"
#include "planex/cnv_session.h"
#include "planex/cnv_adico.h"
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

/* A tiny local executor (the battery drives the kernel's own
 * public moves directly — the ADICO layer never reads the kernel,
 * so the page's or-elses are verified against the kernel, not
 * against the layer). */
static int64_t do_step(const cnv_sstep* s)
{
    switch (s->move) {
    case CNV_S_UTTER:
        return cnv_utter_typed(&C, s->topic, s->party, s->claim, s->claimed);
    case CNV_S_AGREE:
    case CNV_S_CONTEST:
        return cnv_uptake(&C, s->topic, s->demonstrated);
    case CNV_S_REPAIR:
        return cnv_repair_as(&C, s->topic, s->party, s->claimed);
    case CNV_S_WITHDRAW:
        return cnv_withdraw(&C, s->topic);
    }
    return -1;
}

/* The transition cover: is (move, from -> to) one of the five
 * declarations' trigger events? */
static bool cover_ok(cnv_smove m, cnv_ground from, cnv_ground to)
{
    switch (m) {
    case CNV_S_UTTER:    /* c0: an utterance counts as an open claim */
        return from != CNV_OFFERED && to == CNV_OFFERED;
    case CNV_S_AGREE:    /* c1: a matching uptake counts as committed */
        return from == CNV_OFFERED && to == CNV_GROUNDED;
    case CNV_S_CONTEST:  /* c4: a mismatch counts as contested       */
        return from == CNV_OFFERED && to == CNV_CONTESTED;
    case CNV_S_REPAIR:   /* c2: an accepted repair counts as the
                            repairer's claim (the rotation)          */
        return from == CNV_CONTESTED && to == CNV_OFFERED;
    case CNV_S_WITHDRAW: /* c3: a retraction counts as the offer's end*/
        return (from == CNV_OFFERED || from == CNV_CONTESTED)
            && to == CNV_GROUNDED;
    }
    return false;
}

/* The 26-step storm (the transition cover's input — see ak4). */
#define STORM_LEN 26
static const cnv_sstep STORM[STORM_LEN] = {
    { CNV_S_UTTER,   CNV_PARTY_A, 0, CNV_VALIDITY_TRUTH,     10,  0 },
    { CNV_S_AGREE,   CNV_PARTY_B, 0, CNV_VALIDITY_TRUTH,      0, 10 },
    { CNV_S_UTTER,   CNV_PARTY_A, 0, CNV_VALIDITY_TRUTH,      5,  0 },
    { CNV_S_CONTEST, CNV_PARTY_B, 0, CNV_VALIDITY_TRUTH,      0,  7 },
    { CNV_S_REPAIR,  CNV_PARTY_A, 0, CNV_VALIDITY_TRUTH,      7,  0 },
    { CNV_S_AGREE,   CNV_PARTY_B, 0, CNV_VALIDITY_TRUTH,      0,  7 },
    { CNV_S_UTTER,   CNV_PARTY_B, 1, CNV_VALIDITY_SINCERITY,  3,  0 },
    { CNV_S_CONTEST, CNV_PARTY_A, 1, CNV_VALIDITY_TRUTH,      0,  9 },
    { CNV_S_REPAIR,  CNV_PARTY_B, 1, CNV_VALIDITY_TRUTH,      9,  0 },
    { CNV_S_AGREE,   CNV_PARTY_B, 1, CNV_VALIDITY_TRUTH,      0,  9 },
    { CNV_S_UTTER,   CNV_PARTY_A, 2, CNV_VALIDITY_RIGHTNESS,  4,  0 },
    { CNV_S_CONTEST, CNV_PARTY_B, 2, CNV_VALIDITY_TRUTH,      0,  6 },
    { CNV_S_WITHDRAW, CNV_PARTY_A, 2, CNV_VALIDITY_TRUTH,     0,  0 },
    { CNV_S_UTTER,   CNV_PARTY_B, 0, CNV_VALIDITY_TRUTH,     10,  0 },
    { CNV_S_CONTEST, CNV_PARTY_A, 0, CNV_VALIDITY_TRUTH,      0, 12 },
    { CNV_S_REPAIR,  CNV_PARTY_B, 0, CNV_VALIDITY_TRUTH,     12,  0 },
    { CNV_S_AGREE,   CNV_PARTY_A, 0, CNV_VALIDITY_TRUTH,      0, 12 },
    { CNV_S_UTTER,   CNV_PARTY_A, 2, CNV_VALIDITY_TRUTH,      8,  0 },
    { CNV_S_CONTEST, CNV_PARTY_B, 2, CNV_VALIDITY_TRUTH,      0,  6 },
    { CNV_S_REPAIR,  CNV_PARTY_A, 2, CNV_VALIDITY_TRUTH,      6,  0 },
    { CNV_S_CONTEST, CNV_PARTY_B, 2, CNV_VALIDITY_TRUTH,      0,  9 },
    { CNV_S_REPAIR,  CNV_PARTY_B, 2, CNV_VALIDITY_TRUTH,      9,  0 },
    { CNV_S_REPAIR,  CNV_PARTY_B, 2, CNV_VALIDITY_TRUTH,      9,  0 },
    { CNV_S_AGREE,   CNV_PARTY_A, 2, CNV_VALIDITY_TRUTH,      0,  9 },
    { CNV_S_UTTER,   CNV_PARTY_B, 1, CNV_VALIDITY_TRUTH,      1,  0 },
    { CNV_S_AGREE,   CNV_PARTY_A, 1, CNV_VALIDITY_TRUTH,      0,  1 },
};

/* ============================================================
 * AG — the grammar itself
 * ============================================================ */

static void test_ag1_the_typology(void)
{
    /* A shared STRATEGY: neither a deontic nor an or-else. */
    cnv_rule strat = { CNV_A_ANY, CNV_D_NONE, CNV_I_UTTER,
                       CNV_C_ALWAYS, CNV_O_NONE };
    assert(cnv_adico_parse(&strat) == CNV_STMT_STRATEGY);

    /* NORMS: a deontic, no or-else (the permissions live here). */
    cnv_rule may_n  = { CNV_A_ANY, CNV_D_MAY, CNV_I_UTTER,
                        CNV_C_GROUNDED, CNV_O_NONE };
    cnv_rule must_n = { CNV_A_OFFERER, CNV_D_MUST, CNV_I_REPAIR_DEMONSTRATED,
                        CNV_C_ALWAYS, CNV_O_NONE };
    assert(cnv_adico_parse(&may_n)   == CNV_STMT_NORM);
    assert(cnv_adico_parse(&must_n)  == CNV_STMT_NORM);

    /* RULES: both — the sanctioned obligations and prohibitions. */
    cnv_rule rule = { CNV_A_ANY, CNV_D_MUST_NOT, CNV_I_UTTER,
                      CNV_C_OFFERED, CNV_O_REFUSED };
    assert(cnv_adico_parse(&rule) == CNV_STMT_RULE);

    /* The two structural rejections: a sanction with no deontic
     * (nobody's obligation), and a sanctioned PERMISSION (a MAY
     * cannot be violated). */
    cnv_rule orphan = { CNV_A_ANY, CNV_D_NONE, CNV_I_UTTER,
                        CNV_C_ALWAYS, CNV_O_REFUSED };
    cnv_rule may_s  = { CNV_A_ANY, CNV_D_MAY, CNV_I_UTTER,
                        CNV_C_OFFERED, CNV_O_REFUSED };
    assert(cnv_adico_parse(&orphan) == CNV_STMT_ILL_FORMED);
    assert(cnv_adico_parse(&may_s)  == CNV_STMT_ILL_FORMED);

    assert(cnv_adico_parse(NULL) == CNV_STMT_ILL_FORMED);
}

static void test_ag2_the_vocabulary(void)
{
    /* Out-of-vocabulary components are ill-formed — one per slot. */
    cnv_rule r = { CNV_A_ANY, CNV_D_MAY, CNV_I_UTTER,
                   CNV_C_GROUNDED, CNV_O_NONE };
    assert(cnv_adico_parse(&r) == CNV_STMT_NORM);
    r.attribute = (cnv_attr)7;      assert(cnv_adico_parse(&r) == CNV_STMT_ILL_FORMED);
    r.attribute = CNV_A_ANY;
    r.deontic = (cnv_deontic)9;     assert(cnv_adico_parse(&r) == CNV_STMT_ILL_FORMED);
    r.deontic = CNV_D_MAY;
    r.aim = (cnv_aim)9;             assert(cnv_adico_parse(&r) == CNV_STMT_ILL_FORMED);
    r.aim = CNV_I_UTTER;
    r.when = (cnv_when)99;           assert(cnv_adico_parse(&r) == CNV_STMT_ILL_FORMED);
    r.when = CNV_C_GROUNDED;
    r.or_else = (cnv_oelse)9;       assert(cnv_adico_parse(&r) == CNV_STMT_ILL_FORMED);
    r.or_else = CNV_O_NONE;

    /* The constitutive vocabulary. */
    cnv_counts good = { CNV_S_AGREE, CNV_Y_COMMITTED };
    assert(cnv_adico_counts_ok(&good));
    cnv_counts bad_event  = { (cnv_smove)9, CNV_Y_COMMITTED };
    cnv_counts bad_status = { CNV_S_AGREE, (cnv_status)9 };
    assert(!cnv_adico_counts_ok(&bad_event));
    assert(!cnv_adico_counts_ok(&bad_status));
    assert(!cnv_adico_counts_ok(NULL));
}

static void test_ag3_the_render_is_deterministic(void)
{
    char a[128], b[128];
    const cnv_rule* page = cnv_adico_page();
    for (int i = 0; i < cnv_adico_page_len(); i++) {
        int la = cnv_adico_render(&page[i], a, sizeof a);
        int lb = cnv_adico_render(&page[i], b, sizeof b);
        assert(la == lb);
        assert(la > 0);
        assert(la < (int)sizeof a);        /* never truncated */
        assert(strcmp(a, b) == 0);
        assert(strlen(a) == (size_t)la);
        assert(la <= 79);                  /* the line discipline */
    }
    const cnv_counts* ds = cnv_adico_counts_table();
    for (int i = 0; i < cnv_adico_counts_len(); i++) {
        int la = cnv_adico_render_counts(&ds[i], a, sizeof a);
        int lb = cnv_adico_render_counts(&ds[i], b, sizeof b);
        assert(la == lb && la > 0 && la <= 79);
        assert(strcmp(a, b) == 0);
    }
}

/* ADR-0049: the renderer is TOTAL. Every out-of-vocabulary
 * component — each of the five in turn — returns the loud -1, and
 * the buffer is not written; the same for an out-of-range
 * counts-as component. The positive control: an in-vocabulary but
 * STRUCTURALLY ill-formed statement (the sanctioned permission,
 * the grammar's own g2 rejection) still renders — the bounds check
 * is safety, not a second grammar; parse stays the only verdict
 * authority. */
static void test_ag4_the_render_is_total(void)
{
    char buf[128];
    cnv_rule r = { CNV_A_ANY, CNV_D_MUST_NOT, CNV_I_UTTER,
                   CNV_C_OFFERED, CNV_O_REFUSED };

    /* The baseline: the valid rule renders. */
    assert(cnv_adico_render(&r, buf, sizeof buf) > 0);

    /* Each component out of vocabulary, one at a time. */
    cnv_rule bad = r;
    bad.attribute = (cnv_attr)7;
    assert(cnv_adico_render(&bad, buf, sizeof buf) == -1);
    bad = r;
    bad.deontic = (cnv_deontic)9;
    assert(cnv_adico_render(&bad, buf, sizeof buf) == -1);
    bad = r;
    bad.aim = (cnv_aim)9;
    assert(cnv_adico_render(&bad, buf, sizeof buf) == -1);
    bad = r;
    bad.when = (cnv_when)99;
    assert(cnv_adico_render(&bad, buf, sizeof buf) == -1);
    bad = r;
    bad.or_else = (cnv_oelse)9;
    assert(cnv_adico_render(&bad, buf, sizeof buf) == -1);

    /* The argument guards stand (the pre-existing half of the
     * contract, unchanged). */
    assert(cnv_adico_render(NULL, buf, sizeof buf) == -1);
    assert(cnv_adico_render(&r, NULL, sizeof buf) == -1);
    assert(cnv_adico_render(&r, buf, 0) == -1);

    /* The positive control: in-vocabulary but structurally
     * ill-formed (a sanctioned permission — parse's g2 rejection)
     * STILL renders; the bounds check is not a grammar. */
    cnv_rule may_s = { CNV_A_ANY, CNV_D_MAY, CNV_I_UTTER,
                       CNV_C_OFFERED, CNV_O_REFUSED };
    assert(cnv_adico_parse(&may_s) == CNV_STMT_ILL_FORMED);
    assert(cnv_adico_render(&may_s, buf, sizeof buf) > 0);

    /* The counts-as voice, same discipline. */
    cnv_counts d = { CNV_S_UTTER, CNV_Y_OPEN_OFFER };
    assert(cnv_adico_render_counts(&d, buf, sizeof buf) > 0);
    cnv_counts de = { (cnv_smove)77, CNV_Y_OPEN_OFFER };
    assert(cnv_adico_render_counts(&de, buf, sizeof buf) == -1);
    cnv_counts dy = { CNV_S_UTTER, (cnv_status)77 };
    assert(cnv_adico_render_counts(&dy, buf, sizeof buf) == -1);
    assert(cnv_adico_render_counts(NULL, buf, sizeof buf) == -1);
}

/* ============================================================
 * AH — the page parses (the registered falsifier, not fired)
 * ============================================================ */

static void test_ah1_every_statement_parses(void)
{
    const cnv_rule* page = cnv_adico_page();
    assert(cnv_adico_page_len() == 17);
    for (int i = 0; i < cnv_adico_page_len(); i++) {
        cnv_stmt_type t = cnv_adico_parse(&page[i]);
        /* The falsifier: NO kernel rule fails the grammar. The
         * kernel's law has no bare strategies either — every
         * statement is a permission (norm) or a sanctioned
         * obligation/prohibition (rule). */
        assert(t == CNV_STMT_NORM || t == CNV_STMT_RULE);
    }
    const cnv_counts* ds = cnv_adico_counts_table();
    assert(cnv_adico_counts_len() == 5);
    for (int i = 0; i < cnv_adico_counts_len(); i++)
        assert(cnv_adico_counts_ok(&ds[i]));
}

static void test_ah2_the_census(void)
{
    const cnv_rule* page = cnv_adico_page();
    int norms = 0, rules = 0;
    int refused = 0, deferred = 0, grounds = 0, type = 0,
        contest = 0, unrep = 0;
    for (int i = 0; i < cnv_adico_page_len(); i++) {
        if (cnv_adico_parse(&page[i]) == CNV_STMT_NORM) norms++;
        else rules++;
        switch (page[i].or_else) {
        case CNV_O_NONE:              break;   /* the norms'  */
        case CNV_O_REFUSED:           refused++;  break;
        case CNV_O_DEFERRED:          deferred++; break;
        case CNV_O_GROUNDS_REJECT:    grounds++;  break;
        case CNV_O_CLAIM_TYPE_REJECT: type++;     break;
        case CNV_O_CONTEST:           contest++;  break;
        case CNV_O_UNREPRESENTABLE:   unrep++;    break;
        }
    }
    assert(norms == 7);
    assert(rules == 10);
    /* The or-else vocabulary, fully partitioned among the rules. */
    assert(refused == 4);     /* r1, r2, r8, r10 */
    assert(deferred == 1);   /* r4  */
    assert(grounds == 1);    /* r6  */
    assert(type == 2);       /* r5, r7 */
    assert(contest == 1);    /* r3  */
    assert(unrep == 1);      /* r9 — the ladder's top */
}

static void test_ah3_one_page(void)
{
    /* The registration's own phrase made checkable: the protocol's
     * complete law renders as ONE PAGE — 22 statements, each
     * within the 79-column discipline, the total within 66 lines. */
    char line[128];
    int total = cnv_adico_page_len() + cnv_adico_counts_len();
    assert(total == 22);
    for (int i = 0; i < cnv_adico_page_len(); i++) {
        int la = cnv_adico_render(&cnv_adico_page()[i], line, sizeof line);
        assert(la > 0 && la <= 79);
    }
    for (int i = 0; i < cnv_adico_counts_len(); i++) {
        int la = cnv_adico_render_counts(&cnv_adico_counts_table()[i],
                                        line, sizeof line);
        assert(la > 0 && la <= 79);
    }
    assert(total <= 66);
    /* The page is one pointer: static, immutable, deterministic. */
    assert(cnv_adico_page() == cnv_adico_page());
    assert(cnv_adico_counts_table() == cnv_adico_counts_table());
}

/* ============================================================
 * AI — the refusal sanctions, runnable
 * ============================================================ */

static void test_ai1_r1_one_offer_at_a_time(void)
{
    cnv_init(&C);
    int t = build_topic("w0", 0);
    assert(cnv_utter(&C, t, 10) == 0);
    assert(cnv_ground_of(&C, t) == CNV_OFFERED);
    /* r1's violation: a second utter while an offer is open. */
    assert(cnv_utter(&C, t, 5) == CNV_ERR);
    assert(cnv_ground_of(&C, t) == CNV_OFFERED);
    assert(cnv_claim(&C, t) == 10);          /* nothing changed */
    assert(cnv_withdraw_count(&C) == 0);
}

static void test_ai2_r2_nothing_to_take_up(void)
{
    cnv_init(&C);
    int t = build_topic("w0", 0);
    assert(cnv_uptake(&C, t, 5) == CNV_ERR);
    assert(cnv_ground_of(&C, t) == CNV_GROUNDED);
    assert(cnv_uptake_count(&C) == 0);
}

static void test_ai3_r8_r10_nothing_to_retract_no_contest(void)
{
    cnv_init(&C);
    int t = build_topic("w0", 0);
    /* r8: withdraw when grounded. */
    assert(cnv_withdraw(&C, t) == CNV_ERR);
    assert(cnv_withdraw_count(&C) == 0);
    /* r10: repair out of contested — while GROUNDED... */
    assert(cnv_repair(&C, t, 5) == CNV_ERR);
    /* ...and while OFFERED. */
    assert(cnv_utter(&C, t, 10) == 0);
    assert(cnv_repair(&C, t, 8) == CNV_ERR);
    assert(cnv_ground_of(&C, t) == CNV_OFFERED);
    assert(cnv_repair_count(&C) == 0);
}

static void test_ai4_r4_the_deferral_and_the_slot_pass(void)
{
    cnv_init(&C);
    int t = build_topic("w0", 0);
    assert(cnv_utter(&C, t, 10) == 0);
    assert(cnv_uptake(&C, t, 8) == 2);      /* contested */
    /* r4's violation: the non-slot party repairs first. */
    assert(cnv_repair_as(&C, t, CNV_PARTY_B, 9) == CNV_ERR);
    assert(cnv_repair_deferrals(&C) == 1);
    assert(cnv_ground_of(&C, t) == CNV_CONTESTED);
    /* The or-else IS the pass: the same party's next attempt is
     * accepted (ordered, never a deadlock). */
    assert(cnv_repair_as(&C, t, CNV_PARTY_B, 8) == 0);
    assert(cnv_ground_of(&C, t) == CNV_OFFERED);
    assert(cnv_offerer_of(&C, t) == CNV_PARTY_B);
}

/* ============================================================
 * AJ — the content sanctions, runnable
 * ============================================================ */

static void test_aj1_r3_the_teach_back_must(void)
{
    cnv_init(&C);
    int t = build_topic("w0", 0);
    assert(cnv_utter(&C, t, 10) == 0);
    /* r3's violation: a demonstration that misses the claim. The
     * sanction is the CONTEST: surprise debited, breakdown
     * counted, the impasse classified. */
    assert(cnv_uptake(&C, t, 8) == 2);
    assert(cnv_ground_of(&C, t) == CNV_CONTESTED);
    assert(cnv_surprise_total(&C) == 2);
    assert(cnv_breakdown_count(&C) == 1);
    assert(cnv_impasse_of(&C, t) == CNV_IMPASSE_CONFLICT);
}

static void test_aj2_r5_sincerity_show_not_say(void)
{
    cnv_init(&C);
    int t = build_topic("w0", 0);
    assert(cnv_utter_typed(&C, t, CNV_PARTY_A, CNV_VALIDITY_SINCERITY, 5) == 0);
    assert(cnv_uptake(&C, t, 3) == 2);
    /* r5's violation: the offerer re-offers a novel claim instead
     * of what they demonstrated. */
    assert(cnv_repair(&C, t, 4) == CNV_ERR);
    assert(cnv_claim_mismatch_rejects(&C) == 1);
    assert(cnv_ground_of(&C, t) == CNV_CONTESTED);
    assert(cnv_impasse_of(&C, t) == CNV_IMPASSE_CONSTRAINT);
    /* Compliance: show, not say. */
    assert(cnv_repair(&C, t, 3) == 0);
}

static void test_aj3_r7_rightness_resolves_by_withdrawal(void)
{
    cnv_init(&C);
    int t = build_topic("w0", 0);
    assert(cnv_utter_typed(&C, t, CNV_PARTY_A, CNV_VALIDITY_RIGHTNESS, 5) == 0);
    assert(cnv_uptake(&C, t, 3) == 2);
    /* r7's violation by the offerer: slot-legal, type-rejected. */
    assert(cnv_repair(&C, t, 3) == CNV_ERR);
    assert(cnv_claim_mismatch_rejects(&C) == 1);
    /* The other party's first attempt hits the SLOT first (the
     * ordering instrument runs before the resource instrument —
     * ADR-0042's deterministic precedence): deferred, not matched. */
    assert(cnv_repair_as(&C, t, CNV_PARTY_B, 3) == CNV_ERR);
    assert(cnv_repair_deferrals(&C) == 1);
    assert(cnv_claim_mismatch_rejects(&C) == 1);
    /* Slot passed: NOW the type reject fires — on LEGAL grounds
     * (the demonstrated value 3), proving claim-type BEFORE
     * grounds, and that r7 (not r6) owns the rightness reject. */
    assert(cnv_repair_as(&C, t, CNV_PARTY_B, 3) == CNV_ERR);
    assert(cnv_claim_mismatch_rejects(&C) == 2);
    assert(cnv_other_repair_rejects(&C) == 0);
    assert(cnv_ground_of(&C, t) == CNV_CONTESTED);
    assert(cnv_impasse_of(&C, t) == CNV_IMPASSE_CONSTRAINT);
    /* The matched resource: withdrawal alone. */
    assert(cnv_withdraw(&C, t) == 0);
    assert(cnv_ground_of(&C, t) == CNV_GROUNDED);
}

static void test_aj4_r6_evidence_is_the_only_grounds(void)
{
    cnv_init(&C);
    int t = build_topic("w0", 0);
    cnv_set_repair_order(&C, CNV_REPAIR_OTHER_FIRST);
    assert(cnv_utter_typed(&C, t, CNV_PARTY_A, CNV_VALIDITY_TRUTH, 10) == 0);
    assert(cnv_uptake(&C, t, 8) == 2);
    /* r6's violation: the non-offerer re-offers novel content. */
    assert(cnv_repair_as(&C, t, CNV_PARTY_B, 9) == CNV_ERR);
    assert(cnv_other_repair_rejects(&C) == 1);
    assert(cnv_impasse_of(&C, t) == CNV_IMPASSE_CONSTRAINT);
    /* Compliance: the evidence. */
    assert(cnv_repair_as(&C, t, CNV_PARTY_B, 8) == 0);
    assert(cnv_offerer_of(&C, t) == CNV_PARTY_B);
}

/* ============================================================
 * AK — the constitutive declarations, runnable
 * ============================================================ */

static void test_ak1_c0_c1_the_open_claim_and_the_commitment(void)
{
    cnv_init(&C);
    int t = build_topic("w0", 0);
    /* c0: an utterance counts as an open claim, the utterer its
     * offerer. */
    assert(cnv_utter_as(&C, t, CNV_PARTY_B, 5) == 0);
    assert(cnv_ground_of(&C, t) == CNV_OFFERED);
    assert(cnv_offerer_of(&C, t) == CNV_PARTY_B);
    assert(cnv_claim(&C, t) == 5);
    /* c1: a matching uptake counts as committed common ground. */
    assert(cnv_uptake(&C, t, 5) == 0);
    assert(cnv_ground_of(&C, t) == CNV_GROUNDED);
}

static void test_ak2_c2_the_rotation(void)
{
    cnv_init(&C);
    int t = build_topic("w0", 0);
    cnv_set_repair_order(&C, CNV_REPAIR_OTHER_FIRST);
    assert(cnv_utter(&C, t, 10) == 0);
    assert(cnv_uptake(&C, t, 8) == 2);
    /* c2: an accepted repair counts as the repairer's own claim. */
    assert(cnv_repair_as(&C, t, CNV_PARTY_B, 8) == 0);
    assert(cnv_ground_of(&C, t) == CNV_OFFERED);
    assert(cnv_offerer_of(&C, t) == CNV_PARTY_B);
    assert(cnv_claim(&C, t) == 8);
}

static void test_ak3_c3_c4_the_exits_and_the_contest(void)
{
    cnv_init(&C);
    int t = build_topic("w0", 0);
    /* c3 from OFFERED: a retraction counts as the offer's end. */
    assert(cnv_utter(&C, t, 10) == 0);
    assert(cnv_withdraw(&C, t) == 0);
    assert(cnv_ground_of(&C, t) == CNV_GROUNDED);
    assert(cnv_impasse_of(&C, t) == CNV_IMPASSE_NONE);
    /* c4: a mismatching uptake counts as the contested position,
     * the impasse derived (never declared). */
    assert(cnv_utter(&C, t, 10) == 0);
    assert(cnv_uptake(&C, t, 8) == 2);
    assert(cnv_ground_of(&C, t) == CNV_CONTESTED);
    assert(cnv_impasse_of(&C, t) == CNV_IMPASSE_CONFLICT);
    /* c3 from CONTESTED: the unrepaired exit reads CONSTRAINT. */
    assert(cnv_withdraw(&C, t) == 0);
    assert(cnv_ground_of(&C, t) == CNV_GROUNDED);
    assert(cnv_impasse_of(&C, t) == CNV_IMPASSE_CONSTRAINT);
}

static void test_ak4_the_transition_cover_no_residual(void)
{
    /* The 26-step storm: every ground-state change maps to exactly
     * one declaration's trigger event (the counts-as table is the
     * protocol's whole transition function — the no-setter
     * discipline as an institution), and no change at all happens
     * only on a REJECTED move (the deferral). */
    cnv_init(&C);
    for (int i = 0; i < 3; i++) {
        char nm[CNV_NAME_MAX + 1];
        snprintf(nm, sizeof nm, "w%d", i);
        (void)build_topic(nm, 0);
    }
    for (int i = 0; i < STORM_LEN; i++) {
        cnv_smove m = STORM[i].move;
        int t = STORM[i].topic;
        cnv_ground from = cnv_ground_of(&C, t);
        int64_t r = do_step(&STORM[i]);
        cnv_ground to = cnv_ground_of(&C, t);
        if (from != to) {
            /* The cover: the transition IS one declaration's
             * trigger event. A residual transition (a change no
             * declaration constitutes) fires the falsifier. */
            assert(cover_ok(m, from, to));
            /* And it was accepted: 0 for the completing moves,
             * the surprise value for the contesting uptake. */
            if (m == CNV_S_CONTEST) assert(r > 0);
            else                   assert(r == 0);
        } else {
            /* No move and no ground change without a reject: the
             * deferral (step 22, 0-based 21) is the storm's one
             * priced reject. */
            assert(r == CNV_ERR);
            assert(i == 21);
        }
    }
    /* The storm's ledger (the protocol keeps its own books): */
    assert(cnv_uptake_count(&C) == 12);
    assert(cnv_repair_count(&C) == 5);
    assert(cnv_breakdown_count(&C) == 6);
    assert(cnv_withdraw_count(&C) == 1);
    assert(cnv_repair_deferrals(&C) == 1);
    assert(cnv_claim_mismatch_rejects(&C) == 0);
    assert(cnv_other_repair_rejects(&C) == 0);
    assert(cnv_surprise_total(&C) == 2 + 6 + 2 + 2 + 2 + 3);
}

/* ============================================================
 * AL — the substrate, and the page's stability
 * ============================================================ */

static void test_al1_the_substrate_is_undisturbed(void)
{
    /* The r9 rule — no protocol move may write a value, the
     * or-else being UNREPRESENTABLE (no path exists) — verified
     * the storm's way: 26 steps, four kinds of moves, three
     * topics, and the substrate is untouched. */
    cnv_init(&C);
    for (int i = 0; i < 3; i++) {
        char nm[CNV_NAME_MAX + 1];
        snprintf(nm, sizeof nm, "w%d", i);
        (void)build_topic(nm, 0);
    }
    for (int i = 0; i < STORM_LEN; i++)
        (void)do_step(&STORM[i]);

    for (int t = 0; t < 3; t++) {
        assert(cnv_value(&C, t) == 0);
        assert(cnv_journal_len(&C, t) == 0);
    }
    assert(cnv_log_len(&C) == 0);
    assert(cnv_turn_count(&C) == 0);
    assert(cnv_work_journal_probes(&C) == 0);
    assert(cnv_work_scan_visits(&C) == 0);
    assert(cnv_work_derives(&C) == 0);
}

static void test_al2_the_page_is_static_and_deterministic(void)
{
    /* Two full parses of the page, identical verdicts; two full
     * renders, identical lines — the articulation is a pure
     * function of the (static) page. */
    cnv_stmt_type ta[32], tb[32];
    const cnv_rule* page = cnv_adico_page();
    assert(cnv_adico_page_len() <= 32);
    for (int i = 0; i < cnv_adico_page_len(); i++) {
        ta[i] = cnv_adico_parse(&page[i]);
        tb[i] = cnv_adico_parse(&page[i]);
    }
    for (int i = 0; i < cnv_adico_page_len(); i++)
        assert(ta[i] == tb[i]);
}

int main(void)
{
    printf("[Conversation kernel — ADICO suite]\n\n");

    TEST(ag1_the_typology);
    TEST(ag2_the_vocabulary);
    TEST(ag3_the_render_is_deterministic);
    TEST(ag4_the_render_is_total);

    TEST(ah1_every_statement_parses);
    TEST(ah2_the_census);
    TEST(ah3_one_page);

    TEST(ai1_r1_one_offer_at_a_time);
    TEST(ai2_r2_nothing_to_take_up);
    TEST(ai3_r8_r10_nothing_to_retract_no_contest);
    TEST(ai4_r4_the_deferral_and_the_slot_pass);

    TEST(aj1_r3_the_teach_back_must);
    TEST(aj2_r5_sincerity_show_not_say);
    TEST(aj3_r7_rightness_resolves_by_withdrawal);
    TEST(aj4_r6_evidence_is_the_only_grounds);

    TEST(ak1_c0_c1_the_open_claim_and_the_commitment);
    TEST(ak2_c2_the_rotation);
    TEST(ak3_c3_c4_the_exits_and_the_contest);
    TEST(ak4_the_transition_cover_no_residual);

    TEST(al1_the_substrate_is_undisturbed);
    TEST(al2_the_page_is_static_and_deterministic);

    printf("\n-------------------\n%d/%d passed\n",
           g_tests_pass, g_tests_run);
    return g_tests_pass == g_tests_run ? 0 : 1;
}
