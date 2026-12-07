/*
 * cnv_session.c — the session-typed uptake protocol: the checker
 * (an independent implementation of the kernel's protocol law,
 * derived from the TYPE side) and the runner (the value layer's
 * driver). ADR-0043, the T-W3 landing — the web excavation's third
 * registered protocol-layer arm under ADR-0040's layer mapping.
 *
 * The two implementations never meet: the checker (below, and in
 * the header's session struct) reads only the script and its own
 * state; the runner reads only the kernel. The battery
 * (tests/test_cnv_session.c) asserts their agreement index-for-
 * index — the four-gate claim: what the canonical type accepts, the
 * kernel executes; what it rejects, the kernel refuses; at the same
 * step, for the same reason, on every script in the corpus.
 */

#include "planex/cnv_session.h"

#include <string.h>

/* ============================================================
 * Lifecycle
 * ============================================================ */

void cnv_session_init(cnv_session* s, int n_topics,
                      cnv_sconfig config, cnv_repair_order order)
{
    if (!s) return;
    memset(s, 0, sizeof *s);
    /* The arena is bounded by the kernel's own word capacity (the
     * checker never holds more topics than a world can). */
    s->n_topics = (n_topics > CNV_MAX_REFS) ? CNV_MAX_REFS : n_topics;
    if (s->n_topics < 0) s->n_topics = 0;
    s->config = config;
    s->order  = order;
    /* The zero value is the start state per topic: GROUNDED, party
     * A as the last offerer, a TRUTH claim, slot closed — the
     * kernel's own start (cnv_init's equivalence). */
}

/* ============================================================
 * The checker — the canonical law (the kernel's, mirrored) with
 * the strict-dual reading's four role checks on top
 * ============================================================ */

cnv_serr cnv_session_step(cnv_session* s, const cnv_sstep* step)
{
    if (!s || !step) return CNV_SES_ERR_BAD_TOPIC;
    if (step->topic < 0 || step->topic >= s->n_topics)
        return CNV_SES_ERR_BAD_TOPIC;

    cnv_ses_topic* t = &s->t[step->topic];
    bool strict = (s->config == CNV_SES_STRICT_DUAL);
    bool party_ok = (step->party == CNV_PARTY_A
                     || step->party == CNV_PARTY_B);

    switch (step->move) {
    case CNV_S_UTTER:
        /* The kernel's own party check (cnv_utter_typed rejects a
         * malformed party before any state read) — mapped to the
         * closest code; the battery never scripts it. */
        if (!party_ok) return CNV_SES_ERR_BAD_TOPIC;
        /* D3 (strict): the contested cycle exits through repair or
         * withdraw only — the fresh-utter reset is the canonical
         * reading's shared branch, not a dual move. */
        if (strict && t->ground == CNV_CONTESTED)
            return CNV_SES_ERR_DUALITY;
        if (t->ground == CNV_OFFERED) return CNV_SES_ERR_OFFER_OPEN;
        t->ground  = CNV_OFFERED;
        t->offerer = step->party;
        t->claim   = step->claim;   /* an OPEN vocabulary: any value
                                       types; only RIGHTNESS ever
                                       removes a branch */
        return CNV_SES_OK;

    case CNV_S_AGREE:
    case CNV_S_CONTEST:
        /* D1 (strict): the selection belongs to the taker — the
         * offerer may not answer their own offer. */
        if (strict && step->party == t->offerer)
            return CNV_SES_ERR_DUALITY;
        if (t->ground != CNV_OFFERED) return CNV_SES_ERR_NO_OFFER;
        if (step->move == CNV_S_AGREE) {
            t->ground = CNV_GROUNDED;
        } else {
            /* The fresh contested state: the slot snapshot (the
             * same policy arithmetic the kernel runs at mismatch —
             * ADR-0041). */
            t->ground     = CNV_CONTESTED;
            t->slot_open  = false;
            t->slot_party = (s->order == CNV_REPAIR_SELF_FIRST)
                ? t->offerer
                : (t->offerer == CNV_PARTY_A ? CNV_PARTY_B
                                             : CNV_PARTY_A);
        }
        return CNV_SES_OK;

    case CNV_S_REPAIR:
        if (!party_ok) return CNV_SES_ERR_BAD_TOPIC;
        /* D4 (strict): repair is the offerer's re-offer; the
         * role-rotating other-repair is the multiparty extension
         * the canonical reading types. */
        if (strict && step->party != t->offerer)
            return CNV_SES_ERR_DUALITY;
        if (t->ground != CNV_CONTESTED)
            return CNV_SES_ERR_NOT_CONTESTED;
        /* The slot runs BEFORE the claim-type matching — the
         * kernel's own precedence (ADR-0041/0042: the ordering
         * instrument never reads content; two instruments, two
         * counters, deterministic precedence). A deferral is a
         * PRICED reject: the kernel advances slot_open and counts
         * it — the mirror must too, or the slot-pass continuation
         * would type as still-closed. */
        if (!t->slot_open && step->party != t->slot_party) {
            t->slot_open = true;
            return CNV_SES_ERR_SLOT;
        }
        /* The type-level bite of the typed offer: a RIGHTNESS
         * contest's repair branch is not offered to ANYONE — an
         * inappropriate act is retracted, not re-valued. */
        if (t->claim == CNV_VALIDITY_RIGHTNESS)
            return CNV_SES_ERR_CLAIM_TYPE;
        t->ground  = CNV_OFFERED;
        t->offerer = step->party;    /* the roles rotate (ADR-0041);
                                        the claim TYPE carries across
                                        the repair cycle (ADR-0042) */
        return CNV_SES_OK;

    case CNV_S_WITHDRAW:
        /* D2 (strict): the retraction belongs to the offerer. */
        if (strict && step->party != t->offerer)
            return CNV_SES_ERR_DUALITY;
        if (t->ground == CNV_GROUNDED) return CNV_SES_ERR_NO_OFFER;
        t->ground = CNV_GROUNDED;   /* the value untouched; the
                                       unrepaired contested exit
                                       reads CONSTRAINT at the
                                       kernel (ADR-0042) — the impasse
                                       classification stays the
                                       kernel's derived layer */
        return CNV_SES_OK;
    }
    return CNV_SES_ERR_BAD_TOPIC;
}

int cnv_session_check(cnv_session* s, const cnv_sstep* script,
                      int n, cnv_serr* err)
{
    if (err) *err = CNV_SES_OK;
    if (!s || !script || n < 0) {
        if (err) *err = CNV_SES_ERR_BAD_TOPIC;
        return 0;
    }
    for (int i = 0; i < n; i++) {
        cnv_serr r = cnv_session_step(s, &script[i]);
        if (r != CNV_SES_OK) {
            if (err) *err = r;
            return i;
        }
    }
    return n;
}

/* ============================================================
 * The state-level branch table (the duality battery's surface)
 * ============================================================ */

bool cnv_session_offered(cnv_sconfig config, cnv_ground g,
                         cnv_validity v, cnv_party offerer,
                         cnv_smove move, cnv_party party)
{
    bool strict = (config == CNV_SES_STRICT_DUAL);

    switch (g) {
    case CNV_GROUNDED:
        /* The opening external choice: either party may open the
         * cycle (whoever utters becomes the offerer). Not a
         * divergence — both readings offer it to both; duality
         * governs the OPEN cycle, not who opens it. */
        return move == CNV_S_UTTER;

    case CNV_OFFERED:
        if (move == CNV_S_AGREE || move == CNV_S_CONTEST)
            return strict ? (party != offerer) : true;   /* D1 */
        if (move == CNV_S_WITHDRAW)
            return strict ? (party == offerer) : true;   /* D2 */
        return false;   /* utter (one offer at a time), repair */

    case CNV_CONTESTED:
        if (move == CNV_S_UTTER)
            return !strict;                               /* D3 */
        if (move == CNV_S_REPAIR) {
            /* The type-level bite: the claim type removes the
             * branch for EVERYONE (an open vocabulary — only the
             * named RIGHTNESS does; every other value, including
             * unnamed claims, offers it, the permissive reading). */
            if (v == CNV_VALIDITY_RIGHTNESS) return false;
            return strict ? (party == offerer) : true;   /* D4 */
        }
        if (move == CNV_S_WITHDRAW)
            return strict ? (party == offerer) : true;   /* D2 */
        return false;   /* no uptake on a contested topic */
    }
    return false;
}

/* ============================================================
 * Introspection
 * ============================================================ */

cnv_ground cnv_session_ground(cnv_session* s, int topic)
{
    if (!s || topic < 0 || topic >= s->n_topics) return CNV_GROUNDED;
    return s->t[topic].ground;
}

cnv_party cnv_session_offerer(cnv_session* s, int topic)
{
    if (!s || topic < 0 || topic >= s->n_topics) return CNV_PARTY_A;
    return s->t[topic].offerer;
}

cnv_validity cnv_session_claim(cnv_session* s, int topic)
{
    if (!s || topic < 0 || topic >= s->n_topics)
        return CNV_VALIDITY_TRUTH;
    return s->t[topic].claim;
}

bool cnv_session_slot_open(cnv_session* s, int topic)
{
    if (!s || topic < 0 || topic >= s->n_topics) return false;
    return s->t[topic].slot_open;
}

cnv_party cnv_session_slot_party(cnv_session* s, int topic)
{
    if (!s || topic < 0 || topic >= s->n_topics) return CNV_PARTY_A;
    return s->t[topic].slot_party;
}

/* ============================================================
 * The runner — the value layer's driver (never reads the checker)
 * ============================================================ */

int cnv_session_run(cnv* c, const cnv_sstep* script,
                    int n, cnv_serr* err)
{
    if (err) *err = CNV_SES_OK;
    if (!c || !script || n < 0) {
        if (err) *err = CNV_SES_ERR_BAD_TOPIC;
        return 0;
    }

    for (int i = 0; i < n; i++) {
        const cnv_sstep* s = &script[i];
        bool party_ok = (s->party == CNV_PARTY_A
                         || s->party == CNV_PARTY_B);

        /* The topic probe: cnv_ref_name is the public NULL-on-bad-
         * ref surface (the kernel's own ref_ok, in public form). */
        if (!cnv_ref_name(c, s->topic)) {
            if (err) *err = CNV_SES_ERR_BAD_TOPIC;
            return i;
        }

        switch (s->move) {
        case CNV_S_UTTER:
            if (!party_ok) {
                if (err) *err = CNV_SES_ERR_BAD_TOPIC;
                return i;
            }
            if (cnv_utter_typed(c, s->topic, s->party,
                                s->claim, s->claimed) != 0) {
                /* Topic probed, party checked: the only remaining
                 * reject is the open offer. */
                if (err) *err = CNV_SES_ERR_OFFER_OPEN;
                return i;
            }
            break;

        case CNV_S_AGREE:
        case CNV_S_CONTEST: {
            int64_t r = cnv_uptake(c, s->topic, s->demonstrated);
            if (r < 0) {
                if (err) *err = CNV_SES_ERR_NO_OFFER;
                return i;
            }
            /* The value layer decides the label — never an
             * assertion. A mislabeled outcome halts the run: the
             * kernel advanced, the script's flow claim was wrong. */
            if ((s->move == CNV_S_AGREE && r > 0)
                || (s->move == CNV_S_CONTEST && r == 0)) {
                if (err) *err = CNV_SES_ERR_LABEL;
                return i;
            }
            break;
        }

        case CNV_S_REPAIR: {
            /* Snapshot the three counters a repair reject can move
             * (the kernel's own reject vocabulary: deferral, claim
             * mismatch, grounds) — the reject classification is
             * read back from the kernel's arithmetic, never guessed. */
            int defl = cnv_repair_deferrals(c);
            int mis  = cnv_claim_mismatch_rejects(c);
            int oth  = cnv_other_repair_rejects(c);

            if (!party_ok) {
                if (err) *err = CNV_SES_ERR_BAD_TOPIC;
                return i;
            }
            if (cnv_repair_as(c, s->topic, s->party,
                              s->claimed) == 0)
                break;

            /* Classify by the kernel's own counters, in the
             * kernel's own precedence (slot before matching): */
            if (cnv_repair_deferrals(c) > defl) {
                if (err) *err = CNV_SES_ERR_SLOT;
                return i;
            }
            if (cnv_claim_mismatch_rejects(c) > mis) {
                /* RIGHTNESS: the branch was not offered (the type-
                 * level bite). SINCERITY: the evidence binding (the
                 * value layer — the boundary class). */
                if (err) *err =
                    (cnv_validity_of(c, s->topic)
                         == CNV_VALIDITY_RIGHTNESS)
                        ? CNV_SES_ERR_CLAIM_TYPE
                        : CNV_SES_ERR_GROUNDS;
                return i;
            }
            if (cnv_other_repair_rejects(c) > oth) {
                if (err) *err = CNV_SES_ERR_GROUNDS;
                return i;
            }
            /* No counter moved: the state itself refused (not
             * contested) — the kernel advanced nothing. */
            if (err) *err = CNV_SES_ERR_NOT_CONTESTED;
            return i;
        }

        case CNV_S_WITHDRAW:
            if (cnv_withdraw(c, s->topic) != 0) {
                if (err) *err = CNV_SES_ERR_NO_OFFER;
                return i;
            }
            break;
        }
    }
    return n;
}
