/*
 * test_cnv_chunk.c — the T-W6 falsifier battery: the repair chunk
 * (ADR-0046, the web excavation's protocol + corpus arm under
 * ADR-0040's layer mapping). The registered falsifier: "do
 * recurring contested classes resolve with fewer repair turns once
 * prior resolutions are folded into the corpus's affordances?
 * Falsifier: no monotone reduction — repair does not compile." The
 * letters continue past the ADICO suite's AL:
 *
 *   AM — the fold: a contested claim that grounds by uptake
 *        becomes an inspectable record (every field a kernel
 *        query at fold time); the non-folds (the fresh agreement,
 *        the early retraction, the unrepaired exit — a retraction
 *        is not a resolution); and the latest resolution wins
 *
 *   AN — the compiled repair is a NORMAL move: counted in the
 *        kernel's own repair ledger, subject to the slot, refused
 *        by a rightness contest like any re-offer (the affordance
 *        never outranks the law); the stationary recurrence
 *        grounds in one repair; and the record stays inspectable
 *        (the class-match query, the provenance vs the kernel's
 *        own counters)
 *
 *   AO — the measurement (the registered falsifier, answered):
 *        the stationary recurring trouble — the unchunked regime
 *        pays the trial every recurrence (2, 2, 2), the chunked
 *        regime pays it once (2, 1, 1) — the monotone reduction:
 *        REPAIR COMPILES; the control (a chunk store the offerer
 *        never consults reduces nothing — the affordance must be
 *        used); the stale chunk (the shifted world: chunk-first
 *        pays 3 where the trial alone pays 2 — the conditional
 *        cost structure, then the refresh re-compiles at 1); and
 *        the ledger (the reduction across every counter: repairs,
 *        breakdowns, surprise)
 *
 *   AP — the substrate is undisturbed (the chunk layer is pure
 *        bookkeeping: values, the log, the work counters, the
 *        turn clock all untouched through a chunked storm), and
 *        the layer is deterministic
 *
 * Build (or: make, in conv/):
 *   cc -std=c17 -I include tests/test_cnv_chunk.c src/cnv_core.c \
 *       src/cnv_chunk.c -o build/test_cnv_chunk
 */
#define _POSIX_C_SOURCE 200809L
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "planex/cnv.h"
#include "planex/cnv_chunk.h"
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
static cnv_chunks K;

static int build_topic(const char* name, int64_t value)
{
    cnv_ref_desc d = { name, value, NULL, NULL, 0, NULL };
    return cnv_ref_new(&C, &d);
}

/* The observe discipline: after every protocol move. */
static void observe(void) { cnv_chunks_observe_all(&C, &K); }

/* One recurrence of the recurring trouble, the NAIVE offerer (the
 * trial model, stated: the offerer re-offers what they meant (9),
 * then what the world demonstrated (8) — the deterministic
 * two-step trial this battery measures against). Returns the
 * recurrence's repair-turn cost. */
static int recur_naive(int t, int64_t demo)
{
    assert(cnv_utter(&C, t, 10) == 0);                     observe();
    assert(cnv_uptake(&C, t, demo) > 0);                    observe();
    assert(cnv_repair(&C, t, demo + 1) == 0);               observe();
    assert(cnv_uptake(&C, t, demo) > 0);                    observe();
    assert(cnv_repair(&C, t, demo) == 0);                   observe();
    assert(cnv_uptake(&C, t, demo) == 0);                    observe();
    assert(cnv_ground_of(&C, t) == CNV_GROUNDED);
    return 2;
}

/* One recurrence, the CHUNKING offerer: the compiled repair first
 * (the corpus's affordance), then the trial only if the chunk
 * missed. Returns the recurrence's repair-turn cost. */
static int recur_chunky(int t, int64_t demo, bool have_chunk)
{
    int before = cnv_repair_count(&C);
    assert(cnv_utter(&C, t, 10) == 0);                      observe();
    assert(cnv_uptake(&C, t, demo) > 0);                    observe();

    if (have_chunk && cnv_chunk_of(&K, t)) {
        /* The affordance used: the folded resolution re-offered
         * as a normal repair move. */
        assert(cnv_chunk_repair(&C, &K, t,
                cnv_offerer_of(&C, t)) == 0);               observe();
        if (demo == cnv_claim(&C, t)) {
            assert(cnv_uptake(&C, t, demo) == 0);           observe();
            assert(cnv_ground_of(&C, t) == CNV_GROUNDED);
            return cnv_repair_count(&C) - before;
        }
        /* The stale chunk: the world moved; the trial runs. */
        assert(cnv_uptake(&C, t, demo) > 0);                observe();
    }

    assert(cnv_repair(&C, t, demo + 1) == 0);               observe();
    assert(cnv_uptake(&C, t, demo) > 0);                    observe();
    assert(cnv_repair(&C, t, demo) == 0);                    observe();
    assert(cnv_uptake(&C, t, demo) == 0);                    observe();
    assert(cnv_ground_of(&C, t) == CNV_GROUNDED);
    return cnv_repair_count(&C) - before;
}

/* ============================================================
 * AM — the fold
 * ============================================================ */

static void test_am1_the_fold_is_an_inspectable_record(void)
{
    cnv_init(&C);
    cnv_chunks_init(&K);
    int t = build_topic("w0", 0);
    assert(cnv_chunk_of(&K, t) == NULL);
    assert(cnv_chunk_count(&K) == 0);

    (void)recur_naive(t, 8);

    /* The record: every field a kernel query at fold time. */
    const cnv_chunk* ck = cnv_chunk_of(&K, t);
    assert(ck);
    assert(cnv_chunk_count(&K) == 1);
    assert(ck->value == 8);                            /* the grounded claim */
    assert(ck->value == cnv_claim(&C, t));
    assert(ck->impasse == CNV_IMPASSE_CONFLICT);      /* the sticky class   */
    assert(ck->impasse == cnv_impasse_of(&C, t));
    assert(ck->validity == CNV_VALIDITY_TRUTH);
    assert(ck->validity == cnv_validity_of(&C, t));
    assert(ck->turn == cnv_turn_count(&C));
    assert(ck->repairs == cnv_repairs_of(&C, t));
    /* The Soar tension, resolved by structure: nothing is hidden —
     * the record replays against the kernel's own queries. */
    assert(cnv_chunk_matches(&C, &K, t));
}

static void test_am2_the_non_folds(void)
{
    cnv_init(&C);
    cnv_chunks_init(&K);
    int t = build_topic("w0", 0);

    /* A fresh uncontested agreement: nothing survived a contest. */
    assert(cnv_utter(&C, t, 5) == 0);                    observe();
    assert(cnv_uptake(&C, t, 5) == 0);                  observe();
    assert(cnv_chunk_of(&K, t) == NULL);

    /* The early retraction: no trouble, no resolution. */
    assert(cnv_utter(&C, t, 7) == 0);                    observe();
    assert(cnv_withdraw(&C, t) == 0);                   observe();
    assert(cnv_chunk_of(&K, t) == NULL);

    /* The unrepaired exit: a retraction is not a resolution —
     * the trouble was taken away, not compiled away. */
    assert(cnv_utter(&C, t, 10) == 0);                  observe();
    assert(cnv_uptake(&C, t, 8) == 2);                  observe();
    assert(cnv_withdraw(&C, t) == 0);                   observe();
    assert(cnv_chunk_of(&K, t) == NULL);
    assert(cnv_chunk_count(&K) == 0);

    /* The reset utter (D3) restarts the claim's trouble history:
     * the takeover's claim grounding is no fold either. */
    assert(cnv_utter(&C, t, 10) == 0);                  observe();
    assert(cnv_uptake(&C, t, 8) == 2);                  observe();
    assert(cnv_utter(&C, t, 8) == 0);                   observe();  /* the reset */
    assert(cnv_uptake(&C, t, 8) == 0);                 observe();
    assert(cnv_chunk_of(&K, t) == NULL);
}

static void test_am3_the_latest_resolution_wins(void)
{
    cnv_init(&C);
    cnv_chunks_init(&K);
    int t = build_topic("w0", 0);

    (void)recur_naive(t, 8);
    uint32_t turn1 = cnv_chunk_of(&K, t)->turn;

    /* The app's own loop moves on (an empty committed turn — the
     * turn clock advances without touching the substrate). */
    int turn = cnv_begin(&C);
    assert(turn > 0);
    assert(cnv_commit(&C, turn) > 0);

    (void)recur_naive(t, 8);
    const cnv_chunk* ck = cnv_chunk_of(&K, t);
    assert(ck);
    assert(cnv_chunk_count(&K) == 2);
    assert(ck->value == 8);
    assert(ck->turn > turn1);            /* the latest cites the later clock */
    assert(ck->turn == cnv_turn_count(&C));
    assert(ck->repairs == cnv_repairs_of(&C, t));   /* and the later ledger   */
}

/* ============================================================
 * AN — the compiled repair is a normal move
 * ============================================================ */

static void test_an1_the_law_applies_in_full(void)
{
    cnv_init(&C);
    cnv_chunks_init(&K);
    int t = build_topic("w0", 0);

    /* Fold one resolution to have a chunk. */
    (void)recur_naive(t, 8);
    assert(cnv_chunk_of(&K, t));

    /* The slot: the non-offerer's chunked first repair on a fresh
     * contested state is DEFERRED like any other attempt. */
    assert(cnv_utter(&C, t, 10) == 0);                  observe();
    assert(cnv_uptake(&C, t, 8) == 2);                  observe();
    assert(cnv_chunk_repair(&C, &K, t, CNV_PARTY_B) == CNV_ERR);
    assert(cnv_repair_deferrals(&C) == 1);
    assert(cnv_repair_count(&C) == 2 + 0);   /* deferred: not counted
                                                as a repair */
    assert(cnv_withdraw(&C, t) == 0);                   observe();

    /* The claim-type matching: a rightness contest refuses the
     * chunked re-offer like any re-offer. */
    assert(cnv_utter_typed(&C, t, CNV_PARTY_A,
                           CNV_VALIDITY_RIGHTNESS, 10) == 0);   observe();
    assert(cnv_uptake(&C, t, 8) == 2);                  observe();
    assert(cnv_chunk_repair(&C, &K, t, CNV_PARTY_A) == CNV_ERR);
    assert(cnv_claim_mismatch_rejects(&C) == 1);
    assert(cnv_withdraw(&C, t) == 0);                   observe();
}

static void test_an2_the_stationary_recurrence_grounds_in_one(void)
{
    cnv_init(&C);
    cnv_chunks_init(&K);
    int t = build_topic("w0", 0);

    (void)recur_naive(t, 8);                 /* the trial, and the fold */

    int cost = recur_chunky(t, 8, true);
    assert(cost == 1);          /* the compiled repair: one turn */
    assert(cnv_chunk_matches(&C, &K, t));
    assert(cnv_ground_of(&C, t) == CNV_GROUNDED);
}

static void test_an3_the_record_stays_inspectable(void)
{
    cnv_init(&C);
    cnv_chunks_init(&K);
    int t = build_topic("w0", 0);

    (void)recur_naive(t, 8);

    /* Before the recurrence: the class matches (the recurring
     * trouble IS the folded trouble's class). */
    assert(cnv_chunk_matches(&C, &K, t));
    const cnv_chunk* ck = cnv_chunk_of(&K, t);
    assert(ck->impasse == CNV_IMPASSE_CONFLICT);
    assert(ck->validity == CNV_VALIDITY_TRUTH);
    /* The provenance replays: the kernel's own counters agree
     * with the record's citation, before and after the
     * recurrence. */
    assert(ck->repairs == 2);
    assert(ck->value == 8);
    assert(cnv_claim(&C, t) == 8);   /* the grounded claim IS the record */

    /* The class-match query's NEGATIVE: a DIFFERENT trouble class
     * arising is honestly reported — a tie (the situation shifted
     * under the claim: the topic word's journal carries a
     * committed change after the claim opened) is NOT the folded
     * conflict, and the affordance says so. */
    assert(cnv_utter(&C, t, 10) == 0);                     observe();
    int turn = cnv_begin(&C);
    assert(cnv_write(&C, turn, t, 5) == 0);
    assert(cnv_commit(&C, turn) > 0);                       observe();
    assert(cnv_uptake(&C, t, 8) == 2);                     observe();
    assert(cnv_impasse_of(&C, t) == CNV_IMPASSE_TIE);
    assert(!cnv_chunk_matches(&C, &K, t));   /* a tie is not the folded conflict */
    assert(cnv_withdraw(&C, t) == 0);                      observe();
}

/* ============================================================
 * AO — the measurement (the registered falsifier, answered)
 * ============================================================ */

static void test_ao1_the_monotone_reduction(void)
{
    /* The stationary recurring trouble, both regimes, the same
     * offerer model and the same world (always demonstrating 8): */
    int unchunked[3], chunked[3];

    /* The unchunked regime: the trial, every recurrence. */
    cnv_init(&C);
    cnv_chunks_init(&K);
    int t = build_topic("w0", 0);
    for (int i = 0; i < 3; i++)
        unchunked[i] = recur_naive(t, 8);
    assert(unchunked[0] == 2 && unchunked[1] == 2 && unchunked[2] == 2);

    /* The chunked regime: the trial once, then the compiled
     * repair. */
    cnv_init(&C);
    cnv_chunks_init(&K);
    t = build_topic("w0", 0);
    chunked[0] = recur_chunky(t, 8, false);        /* no chunk yet */
    for (int i = 1; i < 3; i++)
        chunked[i] = recur_chunky(t, 8, true);
    assert(chunked[0] == 2 && chunked[1] == 1 && chunked[2] == 1);

    /* The monotone reduction: the chunked sequence is
     * non-increasing, and strictly below the unchunked one from
     * the second recurrence on. REPAIR COMPILES — the registered
     * falsifier did NOT fire here, and it stays live (a future
     * stationary profile that stops reducing breaks this assert). */
    for (int i = 0; i < 3; i++)
        assert(chunked[i] <= unchunked[i]);
    assert(chunked[1] < unchunked[1]);
    assert(chunked[2] < unchunked[2]);
    for (int i = 1; i < 3; i++)
        assert(chunked[i] <= chunked[i - 1]);
}

static void test_ao2_the_control_the_store_is_not_enough(void)
{
    /* The control: the chunk store exists and holds a record, but
     * the offerer never consults it — the naive trial every
     * recurrence. The reduction needs the CONSULTATION, not the
     * store's existence (an affordance unused is decoration). */
    cnv_init(&C);
    cnv_chunks_init(&K);
    int t = build_topic("w0", 0);
    (void)recur_naive(t, 8);
    assert(cnv_chunk_of(&K, t));               /* the chunk exists */

    int c1 = recur_naive(t, 8);
    int c2 = recur_naive(t, 8);
    assert(c1 == 2 && c2 == 2);       /* no reduction unconsulted */
}

static void test_ao3_the_stale_chunk_costs_then_recompiles(void)
{
    /* The shifted world: the demonstration moved (8 -> 6) under a
     * chunk folded for 8. The chunk-first offerer pays the wasted
     * compiled attempt PLUS the trial (3) where the trial alone
     * pays 2 — the conditional cost structure, measured rather
     * than hidden. The shifted resolution then folds (the chunk
     * refreshes), and the next stationary recurrence compiles
     * again (1). */
    cnv_init(&C);
    cnv_chunks_init(&K);
    int t = build_topic("w0", 0);

    (void)recur_naive(t, 8);                 /* stationary, folds 8 */

    /* The shifted recurrence, chunk-first: */
    int shifted_chunked = recur_chunky(t, 6, true);
    assert(shifted_chunked == 3);            /* the chunk + the trial */

    /* The same shifted world, the trial alone (the counterfactual,
     * a fresh world so the recurrence matches): */
    cnv_init(&C);
    cnv_chunks_init(&K);
    t = build_topic("w0", 0);
    (void)recur_naive(t, 8);
    int shifted_trial = 0;
    assert(cnv_utter(&C, t, 10) == 0);                  observe();
    assert(cnv_uptake(&C, t, 6) > 0);                   observe();
    assert(cnv_repair(&C, t, 7) == 0);                  observe();
    assert(cnv_uptake(&C, t, 6) > 0);                   observe();
    assert(cnv_repair(&C, t, 6) == 0);                  observe();
    assert(cnv_uptake(&C, t, 6) == 0);                  observe();
    shifted_trial = 2;
    assert(shifted_chunked > shifted_trial);   /* the stale chunk COSTS */

    /* The refresh: the shifted resolution folded; the world stays
     * at 6 — the next recurrence compiles again. */
    cnv_init(&C);
    cnv_chunks_init(&K);
    t = build_topic("w0", 0);
    (void)recur_naive(t, 8);                 /* stationary, folds 8 */
    int sc = recur_chunky(t, 6, true);        /* shifted: recompiles 6 */
    assert(sc == 3);
    assert(cnv_chunk_of(&K, t)->value == 6); /* the refresh */
    int cc = recur_chunky(t, 6, true);       /* stationary at 6 now */
    assert(cc == 1);                          /* compiled again */
}

static void test_ao4_the_ledger(void)
{
    /* The reduction across every counter (the stationary profile,
     * three recurrences): repairs 6 vs 4, breakdowns 6 vs 3,
     * surprise 9 vs 7 — the whole teach-back economy pays less
     * when the corpus affords the compiled repair. */
    cnv_init(&C);
    cnv_chunks_init(&K);
    int t = build_topic("w0", 0);
    for (int i = 0; i < 3; i++)
        (void)recur_naive(t, 8);
    int u_repairs = cnv_repair_count(&C);
    int u_breaks  = cnv_breakdown_count(&C);
    int64_t u_surprise = cnv_surprise_total(&C);
    assert(u_repairs == 6 && u_breaks == 6 && u_surprise == 9);

    cnv_init(&C);
    cnv_chunks_init(&K);
    t = build_topic("w0", 0);
    (void)recur_chunky(t, 8, false);
    (void)recur_chunky(t, 8, true);
    (void)recur_chunky(t, 8, true);
    int c_repairs = cnv_repair_count(&C);
    int c_breaks  = cnv_breakdown_count(&C);
    int64_t c_surprise = cnv_surprise_total(&C);
    assert(c_repairs == 4 && c_breaks == 4 && c_surprise == 7);

    assert(c_repairs < u_repairs);
    assert(c_breaks < u_breaks);
    assert(c_surprise < u_surprise);
    assert(cnv_chunk_count(&K) == 3);        /* three folds, one record */
}

/* ============================================================
 * AP — the substrate, and determinism
 * ============================================================ */

static void test_ap1_the_substrate_is_undisturbed(void)
{
    /* The chunked storm: three topics, folds, chunked repairs,
     * observations after every move — and the substrate is
     * untouched (the chunk layer is pure bookkeeping over the
     * kernel's queries; ADR-0040's Decision 5, again). */
    cnv_init(&C);
    cnv_chunks_init(&K);
    for (int i = 0; i < 3; i++) {
        char nm[CNV_NAME_MAX + 1];
        snprintf(nm, sizeof nm, "w%d", i);
        (void)build_topic(nm, 0);
    }
    for (int r = 0; r < 3; r++)
        for (int t = 0; t < 3; t++)
            (void)recur_chunky(t, 8, r > 0);

    for (int t = 0; t < 3; t++) {
        assert(cnv_value(&C, t) == 0);
        assert(cnv_journal_len(&C, t) == 0);
    }
    assert(cnv_log_len(&C) == 0);
    assert(cnv_turn_count(&C) == 0);
    assert(cnv_work_journal_probes(&C) == 0);
    assert(cnv_work_scan_visits(&C) == 0);
    assert(cnv_work_derives(&C) == 0);
    assert(cnv_chunk_count(&K) == 9);   /* every grounded recurrence folds:
                                            3 rounds x 3 topics (the latest
                                            resolution wins per topic) */
}

static void test_ap2_deterministic(void)
{
    /* The same scenario, twice, from identically initialized
     * states: identical records, identical folds — the layer is a
     * pure function of the event stream. */
    cnv_chunk records[2][1];
    int folds[2];
    for (int run = 0; run < 2; run++) {
        cnv_init(&C);
        cnv_chunks_init(&K);
        int t = build_topic("w0", 0);
        (void)recur_naive(t, 8);
        (void)recur_chunky(t, 8, true);
        (void)recur_chunky(t, 8, true);
        const cnv_chunk* ck = cnv_chunk_of(&K, t);
        assert(ck);
        records[run][0] = *ck;
        folds[run] = cnv_chunk_count(&K);
    }
    assert(folds[0] == folds[1] && folds[0] == 3);
    assert(records[0][0].value == records[1][0].value);
    assert(records[0][0].impasse == records[1][0].impasse);
    assert(records[0][0].validity == records[1][0].validity);
    assert(records[0][0].turn == records[1][0].turn);
    assert(records[0][0].repairs == records[1][0].repairs);
}

int main(void)
{
    printf("[Conversation kernel — chunk suite]\n\n");

    TEST(am1_the_fold_is_an_inspectable_record);
    TEST(am2_the_non_folds);
    TEST(am3_the_latest_resolution_wins);

    TEST(an1_the_law_applies_in_full);
    TEST(an2_the_stationary_recurrence_grounds_in_one);
    TEST(an3_the_record_stays_inspectable);

    TEST(ao1_the_monotone_reduction);
    TEST(ao2_the_control_the_store_is_not_enough);
    TEST(ao3_the_stale_chunk_costs_then_recompiles);
    TEST(ao4_the_ledger);

    TEST(ap1_the_substrate_is_undisturbed);
    TEST(ap2_deterministic);

    printf("\n-------------------\n%d/%d passed\n",
           g_tests_pass, g_tests_run);
    return g_tests_pass == g_tests_run ? 0 : 1;
}
