/*
 * cnv_blackboard.c — the blackboard agenda: the pump (the
 * deterministic scheduler), the write door, and the board view.
 * ADR-0047, the reallocation-4 landing — the impact survey's
 * registered initiative-layer reallocation under ADR-0040's
 * Decision 5 layer mapping.
 *
 * The layer never bypasses the kernel: volunteers stage base
 * writes through cnv_write (the turn's own staging), the board
 * view is a shadow over it, and the commit's propagation algebra
 * (T1's instant, T2's dependency-level order) is untouched — the
 * whole point of the boundary conditions.
 */

#include "planex/cnv_blackboard.h"

#include <string.h>

/* ============================================================
 * Lifecycle
 * ============================================================ */

void cnv_bb_init(cnv_bb* b)
{
    if (!b) return;
    memset(b, 0, sizeof *b);
}

int cnv_bb_register(cnv_bb* b, const char* name, int priority,
                    cnv_bb_trigger_fn trigger,
                    cnv_bb_activate_fn activate, void* user)
{
    if (!b || !name || !trigger || !activate) return CNV_ERR;
    if (b->n_ks >= CNV_BB_MAX_KS) return CNV_ERR;
    cnv_ks* k = &b->ks[b->n_ks];
    memset(k, 0, sizeof *k);
    k->name     = name;
    k->priority = priority;
    k->trigger  = trigger;
    k->activate = activate;
    k->user     = user;
    return b->n_ks++;
}

/* ============================================================
 * The write door and the board view
 * ============================================================ */

int cnv_bb_write(cnv* c, cnv_bb* b, int turn, int ref, int64_t value)
{
    if (!c || !b) return CNV_ERR;
    /* The kernel's own front door: base words only, the open
     * turn only, staged (never visible before the commit). */
    if (cnv_write(c, turn, ref, value) != 0) return CNV_ERR;
    /* The shadow: the board view this turn's contributors see. */
    b->shadow[ref]   = value;
    b->shadowed[ref] = true;
    return 0;
}

int64_t cnv_bb_value(cnv* c, cnv_bb* b, int ref)
{
    if (!c || !b) return 0;
    if (ref >= 0 && ref < CNV_MAX_REFS && b->shadowed[ref])
        return b->shadow[ref];
    return cnv_value(c, ref);
}

/* ============================================================
 * The pump — the deterministic agenda
 * ============================================================ */

/* Reset the per-turn state when the turn changes (the new turn's
 * first pump — or the caller re-pumping a later turn — starts a
 * clean agenda: the once-per-turn marks clear, the shadow clears,
 * the edge detector keeps its levels so a still-true trigger on a
 * new source of work still edges). */
static void turn_change(cnv_bb* b, int turn)
{
    for (int i = 0; i < b->n_ks; i++)
        b->ks[i].fired_this_turn = false;
    for (int i = 0; i < CNV_MAX_REFS; i++)
        b->shadowed[i] = false;
    b->last_turn = turn;
}

int cnv_bb_pump(cnv* c, cnv_bb* b, int turn)
{
    if (!c || !b || turn <= 0) return CNV_ERR;

    if (turn != b->last_turn)
        turn_change(b, turn);

    int fired_here = 0;
    int limit = b->n_ks;      /* each source at most once per turn:
                                 the thrash bound, structural */

    while (fired_here < limit) {
        /* One scan, one choice. The edge semantics keep the
         * schedule deterministic AND the agenda drainable:
         *
         *   - a FALLING level (trigger false) is always recorded:
         *     a later rise is a new edge for everyone;
         *   - an UNFIRED source whose level edges stays PENDING
         *     until it is CHOSEN — only the chosen source's edge
         *     is consumed (by firing), so a cycle that picks the
         *     highest-priority edge never eats the lower ones
         *     (the bug the battery caught on first run: all
         *     pending edges were consumed by the scan, and only
         *     one source fired per turn);
         *   - a fired source's level keeps updating (freshness),
         *     but it cannot be chosen again this turn (the
         *     thrash bound).
         *
         * The choice: the highest-priority edge; ties by
         * registration order — no clocks, no races, no utility
         * guesses (Hearsay-II's expected-utility scheduler is
         * deliberately NOT rebuilt; the zero-nondeterminism
         * discipline outranks it). */
        int chosen = -1;
        for (int i = 0; i < b->n_ks; i++) {
            cnv_ks* k = &b->ks[i];
            bool level = k->trigger(c, b, k->user);
            if (!level) { k->last_level = false; continue; }
            if (k->fired_this_turn) { k->last_level = true; continue; }
            if (k->last_level) continue;      /* stays true, no edge */
            if (chosen < 0 || k->priority > b->ks[chosen].priority)
                chosen = i;                    /* the edge stays pending */
        }
        if (chosen < 0) break;               /* quiescent */

        cnv_ks* k = &b->ks[chosen];
        k->fired_this_turn = true;
        if (k->activate(c, b, turn, k->user) != 0) {
            /* The agenda surfaces errors: a failed write (a
             * closed turn's first and only symptom) aborts the
             * pump — never across the commit boundary, and
             * never a phantom activation counted as done. The
             * chosen source's pending edge is RESTORED (the
             * failed cycle did not consume it), or the next
             * turn's pump would find no volunteer where there
             * is one. */
            k->fired_this_turn = false;
            return CNV_ERR;
        }
        k->last_level = true;                /* the edge is consumed by firing */
        k->fires++;
        b->activations++;
        fired_here++;
    }
    return fired_here;
}

/* ============================================================
 * Introspection
 * ============================================================ */

int cnv_bb_count(const cnv_bb* b)
{
    return b ? b->n_ks : 0;
}

int cnv_bb_activations(const cnv_bb* b)
{
    return b ? b->activations : 0;
}

int cnv_bb_fires_of(const cnv_bb* b, int ks)
{
    if (!b || ks < 0 || ks >= b->n_ks) return CNV_ERR;
    return b->ks[ks].fires;
}
