/*
 * cnv_blackboard.h — the blackboard agenda, ABOVE the turn but
 * only INSIDE it: volunteers schedule knowledge-source activations
 * within the open turn, never across the commit boundary (the
 * reallocation-4 landing, ADR-0047; conv/ v0.8.0 — the blackboard
 * layer. The KERNEL CORE is unchanged from v0.4.0: this is the
 * initiative-layer view over the unchanged turn cycle, so the
 * eight pre-0047 suites re-fire byte-identical.)
 *
 * Lineage: registered by the [2026-12-06 impact survey]
 * (docs/research/2026-12-06-paradigm-impact-survey.md) §6.2 item 4
 * (Coordination ← the blackboard agenda, ABOVE the turn; B4, F12),
 * armed per ADR-0040's Decision 5 layer mapping as the natural
 * next initiative-layer reallocation: "Volunteers within a
 * committed turn, never across: the agenda schedules
 * knowledge-source activations INSIDE the turn cycle, so T2's
 * ordering survives at the commit boundary while volunteer
 * extensibility arrives inside it."
 *
 * The sources (the impact survey's B4 and F12, and the web
 * excavation's W3): Hearsay-II's blackboard (Erman, Hayes-Roth,
 * Lesser & Reddy, ACM Computing Surveys 1980; Nii, AI Magazine
 * 1986) — independent knowledge sources watch a shared board of
 * partial hypotheses; each opportunistically self-activates when
 * it can improve the board; control is emergent scheduling rather
 * than a central plan. And the 2025 revival (Salemi et al.): "a
 * central agent posts requests to a shared blackboard, and
 * autonomous subordinate agents volunteer to respond based on
 * their capabilities."
 *
 * THE BOUNDARY CONDITIONS (the reallocation's own discipline, the
 * part that makes it an allocation THIS kernel can hold):
 *
 *   1. Volunteers fire INSIDE an open turn, NEVER across it: the
 *      agenda's pump refuses a closed turn (the first write
 *      fails, the pump aborts — no phantom activations), and
 *      every volunteer effect rides the commit as part of the
 *      turn's one visible instant. The board is not a second
 *      engine: it is the turn cycle's own staging, watched.
 *
 *   2. T2's ordering survives AT the commit boundary: the
 *      volunteers stage BASE writes (through the kernel's own
 *      cnv_write); the commit's propagation still computes every
 *      derived word once, in dependency-level order. The
 *      dependency-level order was never demoted from theorem to
 *      policy — the agenda schedules volunteer OPPORTUNITIES
 *      inside the turn; the instant's algebra is untouched.
 *
 *   3. The classic blackboard failure modes are structurally
 *      bounded, not hoped away (Nii's own list — starvation,
 *      thrash, non-determinism): THRASH — each knowledge source
 *      fires at most once per turn (the once-per-turn discipline),
 *      so a within-turn oscillation is bounded by the source
 *      count and its net effect cancels on the staging board
 *      (later writes replace earlier ones); STARVATION — the
 *      pump DRAINS the agenda (priorities order the schedule,
 *      never gate it: every volunteered source fires within the
 *      turn); NON-DETERMINISM — the schedule is priority, then
 *      registration order: two identical pumps produce identical
 *      traces (integer-only, deterministic, replayable).
 *
 *   4. The board view is the STAGED state layered over the
 *      committed values (Hearsay-II's evolving partial state):
 *      what a knowledge source SEES. Derived words read their
 *      committed value on the board view — the derivation happens
 *      at commit, so a source triggered by a DERIVED word is the
 *      cross-turn volunteer: it fires in the NEXT turn's pump,
 *      never across the boundary.
 */

#ifndef PLANEX_CNV_BLACKBOARD_H
#define PLANEX_CNV_BLACKBOARD_H

#include <stdbool.h>
#include <stdint.h>

#include "planex/cnv.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CNV_BB_MAX_KS 16   /* knowledge sources per board */

/* Forward. */
struct cnv_bb;

/* A knowledge source's TRIGGER: may I contribute? Reads the
 * board view (cnv_bb_value) — pure, side-effect-free; the pump
 * edge-detects it (a source volunteers when its trigger BECOMES
 * true, not while it stays true). */
typedef bool (*cnv_bb_trigger_fn)(cnv* c, struct cnv_bb* b, void* user);

/* A knowledge source's ACTIVATION: stage the contribution through
 * the volunteer's ONLY write door (cnv_bb_write — the kernel's
 * own turn staging, never a bypass). Returns 0 on success; CNV_ERR
 * aborts the whole pump (the agenda surfaces errors, never
 * swallows them — a failed write in a closed turn is the refusal,
 * not a warning). */
typedef int  (*cnv_bb_activate_fn)(cnv* c, struct cnv_bb* b,
                                   int turn, void* user);

/* One knowledge source: a named volunteer with a scheduling
 * priority. The bookkeeping fields (fires, the edge-detection
 * level, the once-per-turn mark) are the agenda's own view —
 * inspectable, never a second source of truth. */
typedef struct cnv_ks {
    const char*        name;
    int                priority;      /* higher runs first; ties by
                                         registration order — the
                                         whole schedule is
                                         deterministic          */
    cnv_bb_trigger_fn  trigger;
    cnv_bb_activate_fn activate;
    void*              user;

    bool               fired_this_turn;  /* the thrash bound      */
    bool               last_level;       /* the edge detector      */
    int                fires;            /* total activations      */
} cnv_ks;

typedef struct cnv_bb {
    cnv_ks   ks[CNV_BB_MAX_KS];
    int      n_ks;

    int      activations;      /* the agenda's ledger, all turns   */
    int      last_turn;        /* the shadow's turn (for reset)    */

    /* The board view's shadow: this turn's staged base writes,
     * layered over the committed values. Derived words are never
     * in the shadow (only base words stage) — their board view is
     * their committed value, which is the cross-turn channel. */
    int64_t  shadow[CNV_MAX_REFS];
    bool     shadowed[CNV_MAX_REFS];
} cnv_bb;

/* Initialize the board (zero value is the empty start state). */
void cnv_bb_init(cnv_bb* b);

/* Register a knowledge source. Returns its index (>= 0) or
 * CNV_ERR when the board is full or the functions are NULL. */
int  cnv_bb_register(cnv_bb* b, const char* name, int priority,
                     cnv_bb_trigger_fn trigger,
                     cnv_bb_activate_fn activate, void* user);

/* The volunteer's ONLY write door: stage a base write into the
 * open turn (the kernel's own cnv_write — the derived words are
 * read-only, the staging replaces earlier same-word writes, the
 * turn boundary validates) AND record it in the board view's
 * shadow. Volunteers never bypass the turn cycle; they ride it. */
int  cnv_bb_write(cnv* c, cnv_bb* b, int turn, int ref, int64_t value);

/* The board view: the staged writes layered over the committed
 * values — what a knowledge source SEES. A word staged this turn
 * reads its staged value; every other word (and every DERIVED
 * word) reads its committed value. */
int64_t cnv_bb_value(cnv* c, cnv_bb* b, int ref);

/* The agenda pump: inside an OPEN turn, drain the volunteers —
 * one activation per cycle, in priority-then-registration order,
 * each source at most once per turn (the thrash bound), until
 * quiescent. Returns the number of activations this pump, or
 * CNV_ERR when an activation failed (a closed turn's first write
 * fails: the refusal — the agenda NEVER fires across the commit
 * boundary). The pump is idempotent: a drained turn's re-pump
 * schedules nothing. */
int  cnv_bb_pump(cnv* c, cnv_bb* b, int turn);

/* Introspection (the agenda's own ledger — inspectable). */
int  cnv_bb_count(const cnv_bb* b);
int  cnv_bb_activations(const cnv_bb* b);
int  cnv_bb_fires_of(const cnv_bb* b, int ks);

#ifdef __cplusplus
}
#endif

#endif /* PLANEX_CNV_BLACKBOARD_H */
