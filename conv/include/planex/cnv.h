/*
 * cnv.h — the conversation kernel spike: the falsification instrument
 * for the conversational paradigm (v0.2.0-conv, ADR-0035 + ADR-0037).
 *
 * Lineage: this kernel is registered by ADR-0035 BEFORE it existed
 * (the ADR-0025 precedent — the instrument is registered, then built).
 * The research record behind it is
 * docs/research/2026-12-05-paradigm-archaeology-review.md.
 * The epoch journal and the work counters (v0.2.0) are registered by
 * ADR-0037 as the T-W5 landing — the measured form of the turn=epoch
 * claim the 2026-12-06 web excavation registered as a falsifiable
 * next step.
 *
 * The paradigm question it exists to answer
 * ------------------------------------------
 *
 * The repo runs two engines today, and both are missing the same
 * joint:
 *
 *   - The SHIPPING engine (src/estimate.c) pushes per write:
 *     px_estimate_set fires observers and auto-invokes perceptions
 *     immediately, so two sets in sequence expose the intermediate
 *     state to every channel (the px_loop_pause/resume "batch
 *     updates" discipline is the manual mitigation), and a diamond
 *     A,B -> C recomputes C once per source change — the classic
 *     multi-source glitch FrTime was built to prevent.
 *   - The DERIVATION engine (slice/ifl + v5/if5) pulls per query:
 *     every state is a fold over the append-only log, so reads can
 *     never tear — but the clock is one tick PER RECORD. There is no
 *     instant: no way to say "these N writes are ONE move, ONE
 *     visible state."
 *
 * The conversation kernel supplies the missing joint — the TURN —
 * and states the two theorems both engines currently hold only as
 * manual disciplines:
 *
 *   T1 (instant coherence). All writes staged inside one turn become
 *      visible together, exactly once, at commit. An observer of two
 *      words can never see a half-applied pair. The hazard class is
 *      not mitigated (px_loop_pause) — it is unrepresentable.
 *
 *   T2 (glitch-free propagation). Every derived word recomputes at
 *      most once per turn, in dependency-level order (FrTime's
 *      topological levels, in C17), and every observer fires at most
 *      once per turn, strictly after all values are final.
 *
 *   T3 (repair as a protocol move). Breakdown is not a flag and not
 *      an 8th abstraction: it is the CONTESTED state of the uptake
 *      protocol — the position a conversation is in when the uptake
 *      failed to demonstrate the claim. Repair is a move
 *      (re-offer), not a mechanism.
 *
 *   T4 (read-path independence — ADR-0037, the T-W5 landing). The
 *      committed value of any word at the end of any turn is
 *      answered from the word's OWN epoch journal (its
 *      committed-change timeline, appended in lockstep with the
 *      instant log) by binary search — never by scanning the global
 *      log. Per-query work is bounded by the word's own journal
 *      depth (at most floor(log2(CNV_MAX_JLOG)) + 1 comparisons —
 *      7 at instrument scale), independent of the GLOBAL log
 *      length. The degenerate read
 *      path — the pre-0037 backward scan over the whole log — is
 *      kept public (cnv_value_at_scan) and measured: its per-query
 *      work grows linearly with the log, the hazard class,
 *      demonstrated (the ADR-0035 EAGER precedent: the degenerate
 *      case is kept, not deleted).
 *
 *   T5 (write-path delta-proportionality — ADR-0037). Per committed
 *      turn, propagation work (derive calls, world-counted) is
 *      proportional to the turn's changed closure — not to the log
 *      length, not to the turn count. Latency is proxied by counted
 *      work (work_journal_probes / work_scan_visits /
 *      work_derives): integer-only, deterministic, replayable —
 *      the zero-dependency discipline forbids wall-clock timing
 *      inside the instrument.
 *
 * The mapping this kernel demonstrates (the derivation claim)
 * ------------------------------------------------------------------
 *
 * The spike's position is NOT "replace the seven abstractions." It
 * is: the seven + v4's three enumerated additions are all ROLES of
 * ONE structure — a conversation — and deriving them from that
 * structure explains what the enumeration method (survey N
 * traditions, converge on categories) cannot: why this set, and what
 * the four deferred essence candidates (D1-D4) are. The mapping:
 *
 *   Estimate            -> the shared reference (a word of the
 *                          common ground: value + epoch)
 *   Relation            -> the dependency structure, declared once
 *                          at word creation (structural, not a
 *                          runtime graph — the R2 lesson)
 *   Closure             -> the utterance -> uptake pair (one move)
 *   Perception          -> the observer channels (fired once per
 *                          turn, on change)
 *   px_loop             -> the turn cycle (begin -> write* -> commit)
 *   intent compilation  -> uptake decoding (demonstrated value vs
 *                          claimed value: the deixis to resolve)
 *   px_interaction      -> the OFFERED state held across turns (a
 *                          multi-turn negotiation IS a process)
 *   Interpretant (v4)   -> the demonstrated uptake — the user's
 *                          meaning externalized by teach-back
 *   Perlocution (v4)    -> the surprise debit (the uptake's measured
 *                          effect on the shared ledger)
 *   Breakdown (v4)      -> the CONTESTED state (failed uptake: a
 *                          protocol position, not an event flag)
 *   Actor (v4 struct)   -> the two protocol parties (offerer /
 *                          uptaker)
 *
 * The deferred essence candidates under this frame: affordance-as-
 * relation is the OFFERED word ("an affordance is an offer under
 * negotiation"); situatedness is that an uptake's surprise is read
 * against the CURRENT claim, never in the abstract; breakdown is
 * CONTESTED (absorbed); embodiment remains honestly unrepresented —
 * the control hierarchy's plant side is out of this instrument's
 * scope (Layers 1-3 only, the ui-essence-layers scope line).
 *
 * The outer protocol (the teach-back economy)
 * -------------------------------------------
 *
 * Per topic (a word), the kernel tracks common ground:
 *
 *   GROUNDED --utter(claimed)--> OFFERED --uptake(demonstrated)-->
 *     |                                        |
 *     |  (agree: demonstrated == claimed)     | (mismatch: surprise)
 *     |<--------------- GROUNDED           CONTESTED
 *                                             |
 *                                         repair(new claim)
 *                                             |
 *                                          OFFERED ...
 *
 * An offer does NOT resolve by assertion — it resolves only by the
 * uptake DEMONSTRATING the claimed value (Pask's teach-back:
 * understanding is agreement over entailments, demonstrated). A
 * mismatch enters CONTESTED (the breakdown move, derived — there is
 * no API that sets it directly), debits the surprise ledger by the
 * absolute difference, and demands a repair offer. cnv_surprise_
 * total() / cnv_repair_count() / cnv_breakdown_count() are the
 * ledger the v5 attention economy (INITIATIVE/SURPRISE debits)
 * anticipated at conversation scale.
 *
 * Determinism contract (the slice discipline, carried over): zero
 * dependencies, C17, integer-only, no allocation anywhere (the
 * world is a fixed-capacity struct the caller owns), the clock is a
 * turn counter, every iteration is array order, every arbiter is the
 * total order on (turn, ref, observer). Two runs of the same script
 * produce byte-identical transcripts.
 *
 * This spike does NOT touch the shipping API, does not link the
 * shipping sources, and is not wired into the root build or CI (the
 * v4/v5/slice status: a derivation instrument, not a shipping
 * direction). Its promotion conditions are ADR-0035's own.
 */
#ifndef PLANEX_CNV_H
#define PLANEX_CNV_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* ============================================================
 * Version — derivation artifact, does NOT bump Planex
 * ============================================================ */

#define CNV_VERSION_MAJOR 0
#define CNV_VERSION_MINOR 2
#define CNV_VERSION_PATCH 0
#define CNV_VERSION "0.2.0-conv"

/* ============================================================
 * Registered capacities (fixed arenas, zero allocation)
 * ============================================================ */

#define CNV_MAX_REFS    64     /* words in the common ground      */
#define CNV_MAX_SRC     8      /* sources per derived word        */
#define CNV_MAX_OBS      64    /* observer registrations          */
#define CNV_MAX_LOG    4096    /* instant-log entries             */
#define CNV_MAX_WRITES  64     /* staged writes per turn          */
#define CNV_NAME_MAX     15    /* word names (metadata only)      */
#define CNV_MAX_JLOG     64    /* per-word epoch-journal entries
                                 (ADR-0037): 64 words x 64 entries
                                 equals the log's total capacity —
                                 the arrangement's memory price   */

/* Error sentinel for int-returning calls. */
#define CNV_ERR (-1)

/* ============================================================
 * Policy: how writes become visible (declared before the world —
 * the world embeds it)
 * ============================================================ */

/*   CNV_POLICY_TURN  (default) — writes stage inside the open
 *                     turn; commit applies, propagates, logs, and
 *                     fires observers ONCE, as one visible instant
 *                     (theorems T1 + T2).
 *   CNV_POLICY_EAGER — every write applies, propagates, logs and
 *                     fires IMMEDIATELY, inside the turn — the
 *                     shipping engine's shape (src/estimate.c's
 *                     per-set push). Kept as the degenerate case:
 *                     the tests use it to demonstrate the hazard
 *                     class (torn pairs, double derive) that T1/T2
 *                     make unrepresentable. */
typedef enum cnv_policy {
    CNV_POLICY_TURN  = 0,
    CNV_POLICY_EAGER = 1
} cnv_policy;

/* ============================================================
 * Common ground: the uptake protocol's per-topic states
 * ============================================================ */

typedef enum cnv_ground {
    CNV_GROUNDED   = 0,   /* agreed: demonstrated == claimed       */
    CNV_OFFERED    = 1,   /* an offer is open, awaiting uptake     */
    CNV_CONTESTED  = 2    /* failed uptake — the breakdown state   */
} cnv_ground;

/* ============================================================
 * Words: the shared references (Estimate + Relation, structural)
 * ============================================================ */

/* A derived word's recompute function. `src` holds the committed
 * values of the declared sources (in declaration order); write the
 * recomputed value through `out`. Pure: no world access, no side
 * effects the kernel can see (the tests count derive calls). */
typedef void (*cnv_derive_fn)(const int64_t* src, int n,
                             int64_t* out, void* user);

typedef struct cnv_ref_desc {
    const char*   name;      /* metadata only, never dispatches  */
    int64_t       value;     /* initial committed value           */
    cnv_derive_fn derive;    /* NULL = base word (writable);
                                non-NULL = derived (read-only)    */
    const int*    sources;   /* CNV_MAX_SRC cap; must exist first */
    int           n_sources;
    void*         user;      /* passed to derive                 */
} cnv_ref_desc;

/* An observer (one perception channel). Fires at most once per
 * committed turn, strictly after all values in that turn are final,
 * only when the observed word's value changed. */
typedef void (*cnv_observer_fn)(void* world, int ref,
                                int64_t value, void* user);

/* ============================================================
 * The world: fixed capacities, caller-owned, zero allocation
 * ============================================================ */

typedef struct cnv {
    /* The words. */
    struct {
        char           name[CNV_NAME_MAX + 1];
        int64_t        value;
        int64_t        initial;
        cnv_derive_fn  derive;
        int            sources[CNV_MAX_SRC];
        int            n_sources;
        void*          user;
        int            level;         /* 0 = base; 1+max(sources) */
        int            derive_calls;  /* instrumentation          */
        cnv_ground     ground;        /* the uptake protocol       */
        int64_t        claimed;       /* the open offer            */
        int            repairs;       /* repair moves taken        */

        /* The epoch journal (ADR-0037, T4's arrangement): this
         * word's OWN committed-change timeline — one (turn, value)
         * entry per change, appended in the instant cycle's log
         * phase, in lockstep with the global log (the journal never
         * outruns the record: when the log's arena closes, the
         * journals close with it — the two read paths stay in
         * agreement in every regime). Overflow drops the OLDEST
         * entry (bounded memmove, never allocation) and counts the
         * drop in j_dropped; queries at or before the dropped
         * horizon fall back to the scan path — correct, slow,
         * measured. */
        struct { uint32_t turn; int64_t value; } j[CNV_MAX_JLOG];
        int            j_len;         /* entries in use            */
        int            j_dropped;     /* overflow drops, counted   */
    } refs[CNV_MAX_REFS];
    int n_refs;

    /* Reverse adjacency (dependents), rebuilt on word creation. */
    int dependents[CNV_MAX_REFS][CNV_MAX_REFS];
    int n_dependents[CNV_MAX_REFS];

    /* Observer registrations (the perception channels). */
    struct {
        int             ref;
        cnv_observer_fn fn;
        void*           user;
        int             fires;      /* instrumentation */
    } obs[CNV_MAX_OBS];
    int n_obs;

    /* The turn (the instant). */
    int      open_turn;             /* 0 = none; else 1-based id  */
    uint32_t turns_committed;
    struct { int ref; int64_t value; } writes[CNV_MAX_WRITES];
    int n_writes;

    /* The instant log: (turn, seq, ref, value) per CHANGED word. */
    struct {
        uint32_t turn;
        uint32_t seq;
        int      ref;
        int64_t  value;
    } log[CNV_MAX_LOG];
    int      n_log;
    uint32_t seq;

    /* Policy: instant batching (default) or eager per-write push. */
    cnv_policy policy;

    /* The teach-back ledger. */
    int64_t surprise_total;
    int     uptake_count;
    int     repair_count;
    int     breakdown_count;   /* derived: number of mismatches  */

    /* The work counters (ADR-0037, T5's measurement instrument):
     * latency proxied by counted work — integer-only, deterministic,
     * replayable; no wall-clock timing exists anywhere in the
     * instrument (the zero-dependency discipline). */
    uint64_t work_journal_probes;  /* binary-search comparisons    */
    uint64_t work_scan_visits;     /* log entries visited (scans)  */
    uint64_t work_derives;         /* derive calls (propagation)    */
} cnv;

/* ============================================================
 * Lifecycle
 * ============================================================ */

/* Initialize a world to the deterministic start state (cnv c = {0}
 * is equivalent — every field's zero value IS the start state; this
 * function exists for self-documentation and C++ callers). */
void cnv_init(cnv* c);

/* Reset to the state right after cnv_init (words and observers are
 * dropped too — a full teardown, not a turn-level undo). */
void cnv_reset(cnv* c);

/* ============================================================
 * Words
 * ============================================================ */

/* Register a word; returns its index (>= 0) or CNV_ERR.
 * Sources must already exist (so the dependency structure is a DAG
 * by construction — no cycle detection is needed, the structure
 * cannot form a cycle). Level = derive ? 1 + max(level(sources))
 * : 0. */
int  cnv_ref_new(cnv* c, const cnv_ref_desc* d);

/* Pure queries. */
int64_t      cnv_value(cnv* c, int ref);
const char*  cnv_ref_name(cnv* c, int ref);
int          cnv_level(cnv* c, int ref);
bool         cnv_is_derived(cnv* c, int ref);
int          cnv_derive_calls(cnv* c, int ref);

/* The committed value of `ref` as of the END of turn `turn`
 * (0 = before the first commit). CNV_ERR return = bad ref; the
 * value falls back to the initial value when no log entry exists.
 * Under CNV_POLICY_EAGER mid-turn intermediate states ARE logged —
 * that visibility is the demonstrated hazard, not a bug.
 * ADR-0037 (T4): answered from the word's OWN epoch journal by
 * binary search — per-query work bounded by the word's journal
 * depth, independent of the global log length. Queries at or
 * before a dropped-journal horizon fall back to the scan path
 * (below). The semantics are the pre-0037 ones, unchanged — the
 * epoch suite cross-validates the two paths on every sample. */
int  cnv_value_at(cnv* c, int ref, uint32_t turn, int64_t* out);

/* The degenerate read path, kept public and measured (the
 * ADR-0035 EAGER precedent: the degenerate case is kept, not
 * deleted): the pre-0037 backward scan over the global log —
 * O(n_log) per query by construction, the measured hazard class
 * T4's arrangement exists to remove. Also the correctness
 * fallback for journal-horizon queries. */
int  cnv_value_at_scan(cnv* c, int ref, uint32_t turn, int64_t* out);

/* Epoch-journal introspection (instrumentation). */
int  cnv_journal_len(cnv* c, int ref);
int  cnv_journal_dropped(cnv* c, int ref);

/* The work counters (the measured-latency proxies). */
uint64_t cnv_work_journal_probes(cnv* c);
uint64_t cnv_work_scan_visits(cnv* c);
uint64_t cnv_work_derives(cnv* c);

/* ============================================================
 * Observers (the perception channels)
 * ============================================================ */

/* Observe a word. Returns observer id or CNV_ERR. */
int  cnv_observe(cnv* c, int ref, cnv_observer_fn fn, void* user);
void cnv_unobserve(cnv* c, int obs_id);
int  cnv_observer_fires(cnv* c, int obs_id);

/* ============================================================
 * The turn (the instant)
 * ============================================================ */

/* Open a turn. Returns the turn id (>= 1) or CNV_ERR if one is
 * already open. */
int  cnv_begin(cnv* c);

/* Stage a write. Base words only (a derived word's value is the
 * fold of its sources — writing it is a category error, returns
 * CNV_ERR). Staging a value equal to the current committed value is
 * a no-op at commit (memoization: no propagation, no log entry, no
 * observer fire). Under CNV_POLICY_EAGER the write applies
 * immediately instead of staging. */
int  cnv_write(cnv* c, int turn, int ref, int64_t value);

/* Commit the turn: apply every staged write, propagate the dirty
 * closure in dependency-level order (each derived word recomputes
 * at most once), then fire observers (each at most once), then log
 * every changed word — one visible instant. Returns the committed
 * turn count, or CNV_ERR on a bad id. An empty stage commits as a
 * no-op turn: the turn count is the conversation's clock, and an
 * empty move is still a move. */
int  cnv_commit(cnv* c, int turn);

/* How many turns have committed. */
uint32_t cnv_turn_count(cnv* c);

/* Switch policy (takes effect from the next write). */
void cnv_set_policy(cnv* c, cnv_policy p);

/* Log length (instrumentation). */
int  cnv_log_len(cnv* c);

/* ============================================================
 * The uptake protocol (the teach-back economy)
 * ============================================================ */

/* Offer: open a claim on a topic word. GROUNDED/CONTESTED ->
 * OFFERED. Only one offer may be open per topic (uttering again
 * while OFFERED is CNV_ERR — one move at a time). */
int  cnv_utter(cnv* c, int topic, int64_t claimed);

/* Uptake: demonstrate a value for the open claim. The offer does
 * NOT resolve by assertion — only by demonstrating the claimed
 * value (teach-back).
 *   demonstrated == claimed  -> GROUNDED (agreed); returns 0.
 *   otherwise               -> CONTESTED (the breakdown move,
 *                              DERIVED — no API sets it directly);
 *                              returns the surprise
 *                              |demonstrated - claimed|, which is
 *                              also debited to the ledger.
 * CNV_ERR-return-shaped sentinel: -1 if no offer is open. The topic
 * word's VALUE is untouched by protocol moves (the two loops are
 * decoupled: binding an agreement to a write is the app's turn). */
int64_t cnv_uptake(cnv* c, int topic, int64_t demonstrated);

/* Repair: re-offer a contested topic (the repair move).
 * CONTESTED -> OFFERED with the new claim; repair_count++.
 * CNV_ERR if the topic is not CONTESTED. */
int  cnv_repair(cnv* c, int topic, int64_t new_claim);

/* Pure queries. */
cnv_ground cnv_ground_of(cnv* c, int topic);
int64_t    cnv_claim(cnv* c, int topic);
int        cnv_repairs_of(cnv* c, int topic);

/* The ledger (the v5 attention economy at conversation scale). */
int64_t cnv_surprise_total(cnv* c);
int     cnv_uptake_count(cnv* c);
int     cnv_repair_count(cnv* c);
int     cnv_breakdown_count(cnv* c);

#ifdef __cplusplus
}
#endif

#endif /* PLANEX_CNV_H */
