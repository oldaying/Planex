/*
 * cnv_chunk.c — the repair chunk: the fold rule (a resolution
 * becomes an inspectable record) and the compiled repair (an
 * affordance offered as a normal move). ADR-0046, the T-W6
 * landing — the web excavation's protocol + corpus arm under
 * ADR-0040's layer mapping.
 *
 * Pure bookkeeping over the kernel's own queries: this layer
 * never touches a value, never writes protocol state, never
 * bypasses a law. The kernel is unchanged; the chunks are a
 * READ-path structure with exactly one actuator — the normal
 * repair move, re-offering a folded value through the kernel's
 * own front door.
 */

#include "planex/cnv_chunk.h"

#include <string.h>

/* ============================================================
 * Lifecycle
 * ============================================================ */

void cnv_chunks_init(cnv_chunks* k)
{
    if (!k) return;
    memset(k, 0, sizeof *k);
}

/* The fold rule for one topic, read from the transition the
 * caller's observe contract provides. `ticked` — did the global
 * repair counter move since the LAST observe — is computed once
 * per observe and belongs to the moved topic (the contract: one
 * move per observe); the snapshot is refreshed only after the
 * whole observe, never inside it, or an unmoved topic's call
 * would erase the moved topic's tick (the bug the battery
 * caught on first run: only topic 0 folded). */
static void observe_topic(cnv* c, cnv_chunks* k, int topic,
                          bool ticked)
{
    if (!c || !k || topic < 0 || topic >= CNV_MAX_REFS) return;
    cnv_chunk* ck = &k->c[topic];
    cnv_ground cur = cnv_ground_of(c, topic);
    cnv_ground prev = ck->last_ground;

    if (cur != prev) {
        /* A contested state arises: the current claim survived a
         * contest — the trouble whose resolution may fold. */
        if (cur == CNV_CONTESTED) {
            ck->seen_contested = true;
        }

        /* CONTESTED -> OFFERED: a repair (the trouble moves toward
         * its resolution — the global counter ticked under the
         * one-move-per-observe contract) or the reset utter (D3 —
         * a FRESH claim replaces the trouble; its history
         * restarts). */
        if (prev == CNV_CONTESTED && cur == CNV_OFFERED && !ticked) {
            ck->seen_contested = false;
        }

        /* OFFERED -> GROUNDED with a surviving contest: the
         * resolution grounds by uptake — FOLD. The record cites
         * the kernel's own state: the grounded claim, the sticky
         * impasse (readable exactly now — it outlives the state),
         * the carried validity, the turn clock, the cumulative
         * repairs. */
        if (prev == CNV_OFFERED && cur == CNV_GROUNDED
            && ck->seen_contested) {
            ck->have     = true;
            ck->value    = cnv_claim(c, topic);
            ck->impasse  = cnv_impasse_of(c, topic);
            ck->validity = cnv_validity_of(c, topic);
            ck->turn     = cnv_turn_count(c);
            ck->repairs  = cnv_repairs_of(c, topic);
            k->folds++;
        }

        /* The exits that do NOT fold: the withdrawal (CONTESTED ->
         * GROUNDED directly — the trouble was retracted, not
         * resolved) and the fresh uncontested agreement (the claim
         * never survived a contest). seen_contested resets on any
         * grounding: the trouble is gone either way. */
        if (cur == CNV_GROUNDED)
            ck->seen_contested = false;

        ck->last_ground = cur;
    }
}

void cnv_chunk_observe(cnv* c, cnv_chunks* k, int topic)
{
    int now = cnv_repair_count(c);
    observe_topic(c, k, topic, now > k->last_repairs);
    k->last_repairs = now;
}

void cnv_chunks_observe_all(cnv* c, cnv_chunks* k)
{
    int now = cnv_repair_count(c);
    bool ticked = (now > k->last_repairs);
    for (int t = 0; t < CNV_MAX_REFS; t++)
        observe_topic(c, k, t, ticked);
    k->last_repairs = now;
}

/* ============================================================
 * The queries
 * ============================================================ */

const cnv_chunk* cnv_chunk_of(const cnv_chunks* k, int topic)
{
    if (!k || topic < 0 || topic >= CNV_MAX_REFS) return NULL;
    return k->c[topic].have ? &k->c[topic] : NULL;
}

bool cnv_chunk_matches(const cnv* c, const cnv_chunks* k, int topic)
{
    const cnv_chunk* ck = cnv_chunk_of(k, topic);
    if (!ck) return false;
    /* The recurrence question: the topic's CURRENT sticky class is
     * the folded trouble's class. ADR-0049: the cast this call once
     * carried is gone — the kernel's pure queries are const-correct
     * now, and the type system proves what the comment always
     * claimed (this layer reads; it never mutates). */
    return cnv_impasse_of(c, topic) == ck->impasse;
}

/* ============================================================
 * The compiled repair — a normal move, never a bypass
 * ============================================================ */

int cnv_chunk_repair(cnv* c, const cnv_chunks* k, int topic,
                     cnv_party party)
{
    const cnv_chunk* ck = cnv_chunk_of(k, topic);
    if (!ck) return CNV_ERR;
    /* The kernel's own front door: the slot, the grounds, and the
     * claim-type matching apply in full. A stale chunk carrying a
     * value the other party never demonstrated this contest is
     * grounds-rejected; a rightness contest refuses every
     * re-offer, the chunk's included — the affordance never
     * outranks the law. */
    return cnv_repair_as(c, topic, party, ck->value);
}

int cnv_chunk_count(const cnv_chunks* k)
{
    return k ? k->folds : 0;
}
