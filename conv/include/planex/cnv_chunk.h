/*
 * cnv_chunk.h — the repair chunk: a resolution folded into the
 * corpus's affordances, as an inspectable record (the T-W6
 * landing, ADR-0046; conv/ v0.7.0 — the chunk layer. The KERNEL
 * CORE is unchanged from v0.4.0 and the session/ADICO layers from
 * v0.5.0/v0.6.0: this layer is pure bookkeeping over the kernel's
 * own queries, so the seven pre-0046 suites re-fire
 * byte-identical.)
 *
 * Lineage: registered by the [2026-12-06 web excavation]
 * (docs/research/2026-12-06-paradigm-web-excavation.md) §7 as
 * T-W6 (Soar chunking; arms the corpus) BEFORE it existed — the
 * ADR-0025 pattern: "Repair chunking: do recurring contested
 * classes resolve with fewer repair turns once prior resolutions
 * are folded into the corpus's affordances? Falsifier: no
 * monotone reduction — repair does not compile." Armed as the
 * protocol + corpus item of ADR-0040's Decision 5 layer mapping
 * (the family interrogation's §8 continuation table).
 *
 * The sources (the excavation's W3 find, the Soar Users Manual's
 * chapter on procedural-knowledge learning): in response to an
 * impasse, the architecture creates a substate in which the
 * impasse is resolved; CHUNKING compiles the resolution — "in
 * future similar situations, the new chunk will fire and create
 * the appropriate results in a single step, which eliminates the
 * need to spawn another subgoal" — "incrementally converting
 * complex reasoning into automatic/reactive processing." The gem
 * the excavation named: REPAIR SHOULD COMPILE.
 *
 * The tension, landed as structure (the excavation's own words):
 * "Soar's chunks HIDE the reasoning that produced them; a kernel
 * whose audit must replay cannot silently chunk — compiled
 * repairs must stay inspectable records, the same way the mapping
 * table stays a citable claim." This layer's chunks are exactly
 * that: every chunk is a QUERYABLE RECORD whose every field cites
 * a kernel query at fold time (the grounded claim, the resolved
 * trouble's class read from the sticky impasse, the turn, the
 * cumulative repair count) — nothing is hidden, nothing is
 * substituted. The chunked repair is a NORMAL protocol move (the
 * kernel's law applies in full: the slot, the grounds, the
 * claim-type matching) — the chunk is an AFFORDANCE offered to
 * the repairer, never a bypass around the uptake.
 *
 * THE MEASUREMENT (the registered falsifier, answered by the
 * battery — tests/test_cnv_chunk.c's AO batteries):
 *
 *   The stationary recurring trouble (the same class, the same
 *   demonstrated value): the unchunked regime pays the full trial
 *   every recurrence (2 repair turns, 2, 2, 2...); the chunked
 *   regime pays the trial ONCE, then the compiled repair grounds
 *   in a single move (2, 1, 1...) — the monotone reduction: repair
 *   compiles. The falsifier did NOT fire there and stays live.
 *
 *   The shifted world (the stale chunk): the demonstration moved;
 *   the chunked first repair misses, and the trial must run anyway
 *   (3 repair turns vs the unchunked 2) — the conditional cost
 *   structure, the honest boundary the battery measures rather
 *   than hides: the chunk's value is the world's stationarity,
 *   and the refresh (the shifted resolution folds) re-compiles it.
 */

#ifndef PLANEX_CNV_CHUNK_H
#define PLANEX_CNV_CHUNK_H

#include <stdbool.h>
#include <stdint.h>

#include "planex/cnv.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================
 * The chunk — one folded resolution, as an inspectable record
 * ============================================================ */

/* Every field is a kernel query read at FOLD time (nothing private,
 * nothing hidden — the Soar tension resolved by structure):
 *
 *   value     — the grounded claim (== the uptake's demonstrated
 *               value: the resolution's content)
 *   impasse   — the resolved trouble's class, read from the STICKY
 *               impasse classification (ADR-0042: it outlives the
 *               state, so it is readable exactly when the chunk
 *               folds)
 *   validity  — the resolved claim's type (carried across the
 *               repair cycle per ADR-0042)
 *   turn      — the conversation's committed-turn count at folding
 *   repairs   — the topic's CUMULATIVE repair count at folding
 *               (the per-trouble cost is the caller's delta; the
 *               record cites the kernel's own counter)
 *
 * The tracking fields (seen_contested, last_ground) are the
 * layer's own derivation view — the two-word state the fold rule
 * is computed from, readable for audit, never a second source of
 * truth (the kernel's state remains the law; this is a mirror in
 * the epoch-suite's cross-validation sense). */
typedef struct cnv_chunk {
    bool          have;            /* a resolution is folded       */
    int64_t       value;           /* the grounded claim            */
    cnv_impasse   impasse;         /* the resolved trouble's class  */
    cnv_validity  validity;        /* the resolved claim's type      */
    uint32_t      turn;            /* committed turns at folding     */
    int           repairs;         /* cumulative repairs at folding  */

    /* The layer's derivation view (the fold rule's own state). */
    bool          seen_contested;  /* the CURRENT open claim survived
                                      a contested state              */
    cnv_ground    last_ground;     /* the layer's previous reading   */
} cnv_chunk;

typedef struct cnv_chunks {
    cnv_chunk c[CNV_MAX_REFS];     /* one chunk per topic word: the
                                       latest resolution wins        */
    int       folds;               /* total resolutions folded       */
    int       last_repairs;        /* the kernel's global repair count
                                       as last seen — the layer's own
                                       snapshot for distinguishing a
                                       repair from the reset utter at
                                       the CONTESTED->OFFERED transition
                                       (under the after-every-move observe
                                       contract: one move per observe, the
                                       global tick is unambiguous)     */
} cnv_chunks;

/* Initialize the store (zero value is the empty start state). */
void cnv_chunks_init(cnv_chunks* k);

/* Observe one topic AFTER a protocol move (the caller's contract:
 * call after every move — this layer or cnv_chunks_observe_all,
 * any topic's move: the fold rule reads the transition, and the
 * global repair-count snapshot stays unambiguous only when every
 * move is observed). Folds the resolution when a contested claim
 * grounds by uptake: the trouble's class, the grounded value, and
 * the kernel's own counters snap into an inspectable record.
 * A withdrawal (either exit) never folds; a fresh uncontested
 * agreement never folds; the reset utter (D3) restarts the
 * current claim's trouble history rather than resolving it. */
void cnv_chunk_observe(cnv* c, cnv_chunks* k, int topic);

/* Observe every topic (the after-every-move caller may prefer one
 * call; the per-topic rule is the same). */
void cnv_chunks_observe_all(cnv* c, cnv_chunks* k);

/* The chunk for a topic (NULL if none folded). A const view — the
 * record is the audit's to read, not the caller's to mutate. */
const cnv_chunk* cnv_chunk_of(const cnv_chunks* k, int topic);

/* Does the topic's CURRENT sticky trouble class match the folded
 * chunk's class? The recurrence question the repairer asks before
 * trusting the compiled repair (an affordance is offered, never
 * enforced — the malleability-vs-gates tension stays held open). */
bool cnv_chunk_matches(const cnv* c, const cnv_chunks* k, int topic);

/* The compiled repair: re-offer the folded resolution for the
 * topic's contested state, as a NORMAL protocol move — the slot,
 * the grounds, and the claim-type matching apply in full (a
 * stale chunk carrying a value the other party never demonstrated
 * is grounds-rejected like any other; a rightness contest refuses
 * it like any re-offer). Returns the kernel's result (0 accepted,
 * CNV_ERR the kernel's own reject — never bypassed, never
 * counted anywhere the kernel does not count). */
int cnv_chunk_repair(cnv* c, const cnv_chunks* k, int topic,
                     cnv_party party);

/* Total chunks folded (the store's own ledger). */
int cnv_chunk_count(const cnv_chunks* k);

#ifdef __cplusplus
}
#endif

#endif /* PLANEX_CNV_CHUNK_H */
