/*
 * cnv.h — the conversation kernel spike: the falsification instrument
 * for the conversational paradigm (v0.4.1-conv, ADR-0035 + ADR-0037
 * + ADR-0041 + ADR-0042 + ADR-0049).
 *
 * Lineage: this kernel is registered by ADR-0035 BEFORE it existed
 * (the ADR-0025 precedent — the instrument is registered, then built).
 * The research record behind it is
 * docs/research/2026-12-05-paradigm-archaeology-review.md.
 * The epoch journal and the work counters (v0.2.0) are registered by
 * ADR-0037 as the T-W5 landing — the measured form of the turn=epoch
 * claim the 2026-12-06 web excavation registered as a falsifiable
 * next step. The repair-order policy (v0.3.0) is registered by
 * ADR-0041 as the T-W1 landing — the measured form of the CA
 * preference for self-correction (Schegloff, Jefferson & Sacks
 * 1977), the web excavation's first registered protocol-layer arm
 * under ADR-0040's layer mapping. The breakdown taxonomy (v0.4.0)
 * is registered by ADR-0042 as the T-W2 landing — the typed
 * contest, impasse (Soar) x validity claims (Habermas), the same
 * excavation's second registered protocol-layer arm, and the
 * instrument the ADR-0009 disposition is armed with. The const-
 * correct query surface (v0.4.1) is ADR-0049 — the code review's
 * disposition: the "pure queries" claim moved from the comment
 * into the type system, with the two instrumented queries (the
 * measured read paths) carved out and documented.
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
 *   T6 (the repair order is a measured cost structure — ADR-0041,
 *      the T-W1 landing). After a contested uptake the repair
 *      slots are ORDERED: the preferred party's re-offer is
 *      accepted, the other party's attempt is DEFERRED once
 *      (returned as CNV_ERR, counted), and after that one deferral
 *      the slot passes (the preference is ordered, never a
 *      deadlock). Self-repair (the contested claim's offerer)
 *      carries any new claim — the offerer's grounds are their
 *      intent; other-repair (anyone else) is evidence-bound: the
 *      new claim must equal the OTHER's last demonstrated value —
 *      the non-offerer's only grounds are what they demonstrated.
 *      The order is a policy pair (CNV_REPAIR_SELF_FIRST, the 1977
 *      preference, the default / CNV_REPAIR_OTHER_FIRST) and the
 *      resolution difference is MEASURED: which trouble type the
 *      conversation is in decides which order resolves it cheaper
 *      (the repair suite's T battery). The falsifier T-W1
 *      registered — no measurable difference in contested-state
 *      resolution, i.e. the CA preference does not transfer — is
 *      live: it fires if the two orders ever measure equal across
 *      the whole battery.
 *
 *   T7 (the contest is typed — ADR-0042, the T-W2 landing). A
 *      contested state is not one undifferentiated position: it
 *      carries a two-axis classification.
 *
 *      The VALIDITY axis (Habermas) is DECLARED at the offer —
 *      what kind of claim the utterance raises: TRUTH (the state
 *      is wrong — the default; every untyped offer raises it, the
 *      conservative reading as the compatibility default),
 *      RIGHTNESS (the act is inappropriate), SINCERITY (the
 *      intent is doubted). The vocabulary is OPEN: the three
 *      named claims carry MATCHED repair resources and unnamed
 *      claims behave permissively (the truth regime) — the kernel
 *      never dispatches on a closed count. This is load-bearing
 *      honesty, not vagueness: the source tradition itself
 *      disagrees (SEP §2.1 reports the "three and only three"
 *      claim as contested — Heath: only truth is meaning-critical;
 *      early universal pragmatics carried a FOURTH,
 *      Verständlichkeit), so typed-contest is a design space, not an
 *      enum — the v4-clean ABI lesson applied to the protocol.
 *
 *      The IMPASSE axis (Soar) is DERIVED — no setter exists:
 *      CONFLICT (a fresh equal-magnitude data disagreement —
 *      teach-back: neither side wins by assertion), TIE (the
 *      situation shifted under the offer: the topic word's
 *      committed value changed since the current claim opened —
 *      two live positions, no preference between them),
 *      NO_CHANGE (the failed claim was a same-value re-offer —
 *      the move happened, nothing moved), CONSTRAINT (a move
 *      class is blocked: a repair attempt rejected on claim-type
 *      or grounds, or the contested state exited by withdrawal —
 *      the repair target itself is gone).
 *
 *      Repair resources are MATCHED to claim type: a truth
 *      contest repairs by re-offer under ADR-0041's grounds
 *      (self: any claim / other: the demonstrated value); a
 *      sincerity contest is evidence-bound for BOTH parties (the
 *      doubted intent is not its own grounds — the offerer must
 *      re-offer what they demonstrated: show, not say); a
 *      rightness contest resolves by WITHDRAWAL, not re-offer
 *      (an inappropriate act is retracted, not re-valued —
 *      re-offer attempts are rejected and counted).
 *
 *      The corpus classification (the falsifier's battery): the
 *      four canonical breakdown classes each land in one cell —
 *      INTERPRETANT_MISMATCH -> (conflict, truth),
 *      SITUATION_SHIFT -> (tie, rightness), LOOP_STALL ->
 *      (no-change, sincerity), AFFORDANCE_LOST -> (constraint,
 *      truth). No residual class this pass; the registered
 *      falsifier — a class fitting neither axis — stays live for
 *      every future corpus class.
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
#define CNV_VERSION_MINOR 4
#define CNV_VERSION_PATCH 1
#define CNV_VERSION "0.4.1-conv"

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
 * Parties and the repair order (ADR-0041, the T-W1 landing)
 * ============================================================ */

/* The protocol's two sides — v4's Actor mapping made protocol-real:
 * every uptake-protocol move is SOMEONE's move. The roles are
 * relative per topic: whoever utters the current claim is its
 * OFFERER (the "self" of any repair it needs); the other party is
 * the "other". The plain pre-0041 moves (cnv_utter / cnv_repair)
 * are party-A forms; cnv_repair is the offerer's move (self-repair)
 * whatever the offerer's party is, so every pre-0041 script passes
 * unmodified — the compatibility proof. */
typedef enum cnv_party {
    CNV_PARTY_A = 0,
    CNV_PARTY_B = 1
} cnv_party;

/* The repair-order policy (the CNV_POLICY_EAGER-style pair the web
 * excavation's T-W1 registered): which party owns the FIRST repair
 * slot on a contested state.
 *
 *   CNV_REPAIR_SELF_FIRST  (default) — the CA preference for
 *                          self-correction (Schegloff, Jefferson &
 *                          Sacks 1977): the contested claim's
 *                          offerer gets the first slot; the other
 *                          party's repair attempt is deferred once
 *                          (CNV_ERR, counted) and the slot passes —
 *                          ordered, never a deadlock.
 *   CNV_REPAIR_OTHER_FIRST — the mirror: the non-offerer first.
 *
 * Grounds are slot-independent: a self-repair carries any claim
 * (the offerer's intent); an other-repair is accepted only with
 * the other's last DEMONSTRATED value (evidence is the
 * non-offerer's only grounds — the constraint that makes the two
 * orders measurably different resolutions, not just mirrored
 * scripts: the repair suite's T battery). */
typedef enum cnv_repair_order {
    CNV_REPAIR_SELF_FIRST  = 0,
    CNV_REPAIR_OTHER_FIRST = 1
} cnv_repair_order;

/* ============================================================
 * The breakdown taxonomy (ADR-0042, the T-W2 landing): the
 * contest's two classification axes
 * ============================================================ */

/* The VALIDITY axis (Habermas) — DECLARED at the offer: what kind
 * of claim the utterance raises. An OPEN vocabulary, not a closed
 * enum: the three named claims carry matched repair resources
 * (below), and any other caller-declared claim value behaves
 * permissively (the truth regime) — the kernel never dispatches
 * on a closed count. The design-space honesty is load-bearing:
 * the source tradition itself disagrees about the count (SEP
 * §2.1 reports the triple as contested; Heath reads only truth
 * as meaning-critical; early universal pragmatics carried a
 * fourth, Verständlichkeit — a claim a caller may express as an
 * unnamed value today, and which would have to EARN a named
 * constant by naming its repair resources, the two-doors
 * rule). The named three:
 *
 *   CNV_VALIDITY_TRUTH     — the state is wrong (what is said about
 *                         the world). The DEFAULT: every
 *                         untyped offer (cnv_utter /
 *                         cnv_utter_as) raises a truth claim —
 *                         the compatibility form.
 *   CNV_VALIDITY_RIGHTNESS — the act is inappropriate (what is
 *                         done in saying it).
 *   CNV_VALIDITY_SINCERITY — the intent is doubted (what is
 *                         expressed by the speaker).
 */
typedef enum cnv_validity {
    CNV_VALIDITY_TRUTH     = 0,
    CNV_VALIDITY_RIGHTNESS = 1,
    CNV_VALIDITY_SINCERITY = 2
} cnv_validity;

/* The IMPASSE axis (Soar) — DERIVED, never declared: how the
 * conversation is stuck. No setter exists anywhere; the
 * classification is protocol arithmetic, read after the fact
 * (cnv_impasse_of). The sticky record holds the classification
 * of the topic's most recent CONTESTED state — it outlives the
 * state (readable after a repair cycle moved on, and after a
 * withdrawal exited the state unrepaired).
 *
 *   CNV_IMPASSE_NONE       — never contested on this topic.
 *   CNV_IMPASSE_CONFLICT   — a fresh equal-magnitude data
 *                            disagreement (teach-back: neither
 *                            side wins by assertion — the
 *                            plain misreading).
 *   CNV_IMPASSE_TIE        — the situation shifted under the
 *                            offer: the topic word's committed
 *                            value changed since the current
 *                            claim opened — two live positions,
 *                            no preference between them.
 *   CNV_IMPASSE_NO_CHANGE  — the failed claim was a same-value
 *                            re-offer: the move happened,
 *                            nothing moved (the spinning loop).
 *   CNV_IMPASSE_CONSTRAINT — a move class is blocked: a repair
 *                            attempt rejected on claim-type or
 *                            grounds, or the state exited by
 *                            withdrawal — the repair target is
 *                            gone.
 *
 * Precedence at a fresh mismatch: NO_CHANGE over TIE (the
 * repair history is the newer protocol event; a same-value
 * re-offer that also sits on a shifted situation reads as the
 * loop's own pathology — ADR-0042's CAVEATS owns the edge). */
typedef enum cnv_impasse {
    CNV_IMPASSE_NONE       = 0,
    CNV_IMPASSE_CONFLICT   = 1,
    CNV_IMPASSE_TIE        = 2,
    CNV_IMPASSE_NO_CHANGE  = 3,
    CNV_IMPASSE_CONSTRAINT = 4
} cnv_impasse;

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
        cnv_party      offerer_party; /* who uttered the current/
                                         last claim (ADR-0041)     */
        int64_t        demonstrated;  /* the last uptake's shown
                                         value (the other-repair's
                                         grounds, ADR-0041)       */
        bool           slot_open;     /* true once the contested
                                         state's repair slot has
                                         passed to anyone (one
                                         deferral, ADR-0041)      */
        cnv_party      slot_party;    /* the snapshot at mismatch:
                                         this contested state's
                                         slot owner — a policy
                                         switch mid-state does
                                         not move it (ADR-0041) */
        int            deferrals;     /* repair attempts deferred
                                         on this topic (ADR-0041) */

        /* The breakdown taxonomy (ADR-0042, T-W2): the contest's
         * two axes. offer_validity is the current/last claim's type
         * — DECLARED at the offer, carried across the repair
         * cycle (a repair re-raises the same KIND of claim with
         * new content). offer_turn is the committed-turn snapshot
         * at which the current claim opened — the TIE derivation
         * reads the topic word's journal for committed changes
         * after it (the situation shifted under the offer).
         * last_repair_same records whether the current claim was
         * a same-value re-offer — the NO_CHANGE derivation.
         * impasse is the sticky classification of the most
         * recent contested state (set at its arising, updated to
         * CONSTRAINT on rejects while contested and on the
         * withdrawal exit — never writable by any other path). */
        cnv_validity      offer_validity;   /* the claim's type (T-W2)  */
        uint32_t       offer_turn;    /* when this claim opened    */
        bool           last_repair_same; /* a same-value re-offer
                                         produced this claim     */
        cnv_impasse    impasse;       /* sticky, derived (T-W2)    */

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

    /* The repair-order policy (ADR-0041): which party owns the
     * first repair slot on a contested state. Zero value is
     * CNV_REPAIR_SELF_FIRST — the CA default. */
    cnv_repair_order repair_order;

    /* The teach-back ledger. */
    int64_t surprise_total;
    int     uptake_count;
    int     repair_count;
    int     breakdown_count;   /* derived: number of mismatches  */

    /* The repair-order ledger (ADR-0041, T-W1's measurement
     * surface): the CA preference's price in counted moves. */
    int     repair_deferrals;      /* repair attempts deferred:
                                      the wrong party in the
                                      first slot (the preference's
                                      whole measurable cost)      */
    int     other_repair_rejects; /* evidence-bound other-repairs
                                      rejected on grounds (not
                                      slot): the new claim != the
                                      other's last demonstrated
                                      value                        */

    /* The taxonomy ledger (ADR-0042, T-W2's measurement surface):
     * the claim-type matching's bite and the withdrawal trace. */
    int     claim_mismatch_rejects; /* repair attempts rejected
                                      because the claim type's
                                      MATCHED resources exclude
                                      them (a rightness contest's
                                      re-offer attempts; a
                                      sincerity contest's
                                      evidence-bound self-repair
                                      carrying anything but the
                                      demonstrated value)          */
    int     withdraw_count;        /* offers retracted by their
                                      offerer: OFFERED/CONTESTED
                                      -> GROUNDED without repair
                                      (the affordance-lost
                                      trace)                        */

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

/* Pure queries (ADR-0049: const-correct — the read-only view is
 * the type system's own proof that a query never mutates; the
 * chunk layer's class-match query holds a const cnv* and compiles
 * cast-free). The instrumented queries below are the documented
 * exception. */
int64_t      cnv_value(const cnv* c, int ref);
const char*  cnv_ref_name(const cnv* c, int ref);
int          cnv_level(const cnv* c, int ref);
bool         cnv_is_derived(const cnv* c, int ref);
int          cnv_derive_calls(const cnv* c, int ref);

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
 * epoch suite cross-validates the two paths on every sample.
 * NOT const, BY DESIGN (ADR-0049's carve-out): reading history
 * through this path ADVANCES the work counter — the query IS the
 * measurement (the T4/T5 instrument), and a const signature would
 * be a lie about the only mutation it performs. */
int  cnv_value_at(cnv* c, int ref, uint32_t turn, int64_t* out);

/* The degenerate read path, kept public and measured (the
 * ADR-0035 EAGER precedent: the degenerate case is kept, not
 * deleted): the pre-0037 backward scan over the global log —
 * O(n_log) per query by construction, the measured hazard class
 * T4's arrangement exists to remove. Also the correctness
 * fallback for journal-horizon queries. NOT const for the same
 * measured reason as cnv_value_at (ADR-0049): every visited log
 * entry advances work_scan_visits. */
int  cnv_value_at_scan(cnv* c, int ref, uint32_t turn, int64_t* out);

/* Epoch-journal introspection (instrumentation). */
int  cnv_journal_len(const cnv* c, int ref);
int  cnv_journal_dropped(const cnv* c, int ref);

/* The work counters (the measured-latency proxies). Reading the
 * counters is pure — advancing them happens inside the two
 * instrumented queries above, never here. */
uint64_t cnv_work_journal_probes(const cnv* c);
uint64_t cnv_work_scan_visits(const cnv* c);
uint64_t cnv_work_derives(const cnv* c);

/* ============================================================
 * Observers (the perception channels)
 * ============================================================ */

/* Observe a word. Returns observer id or CNV_ERR. */
int  cnv_observe(cnv* c, int ref, cnv_observer_fn fn, void* user);
void cnv_unobserve(cnv* c, int obs_id);
int  cnv_observer_fires(const cnv* c, int obs_id);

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
uint32_t cnv_turn_count(const cnv* c);

/* Switch policy (takes effect from the next write). */
void cnv_set_policy(cnv* c, cnv_policy p);

/* Log length (instrumentation). */
int  cnv_log_len(const cnv* c);

/* ============================================================
 * The uptake protocol (the teach-back economy)
 * ============================================================ */

/* Offer: open a claim on a topic word. GROUNDED/CONTESTED ->
 * OFFERED. Only one offer may be open per topic (uttering again
 * while OFFERED is CNV_ERR — one move at a time). The party form
 * (ADR-0041): the utterer becomes the claim's OFFERER — the "self"
 * of any repair this claim will need. cnv_utter is cnv_utter_as
 * with CNV_PARTY_A (the pre-0041 form). */
int  cnv_utter(cnv* c, int topic, int64_t claimed);
int  cnv_utter_as(cnv* c, int topic, cnv_party party, int64_t claimed);

/* The typed offer (ADR-0042, the T-W2 landing): cnv_utter_as + the
 * claim's TYPE on the validity axis (Habermas — every utterance
 * raises a validity claim; the type names WHICH one). The type is
 * carried across the repair cycle (a repair re-raises the same
 * kind of claim with new content) and decides the contest's
 * MATCHED repair resources (cnv_repair_as below). cnv_utter /
 * cnv_utter_as remain the untyped forms — a truth claim, the
 * default — so every pre-0042 script passes unmodified (the
 * compatibility proof: the truth regime IS ADR-0041's grounds). */
int  cnv_utter_typed(cnv* c, int topic, cnv_party party,
                     cnv_validity claim, int64_t claimed);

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
 * CNV_ERR if the topic is not CONTESTED.
 *
 * The repair-order policy (ADR-0041, T-W1): the first repair slot
 * on a fresh contested state belongs to the policy-preferred
 * party (the offerer under CNV_REPAIR_SELF_FIRST — the CA 1977
 * preference, the default; the other under OTHER_FIRST), snapshotted
 * AT MISMATCH: switching the policy mid-state does not move an open
 * slot. A repair attempt by any other party is DEFERRED (CNV_ERR,
 * counted in repair_deferrals) and passes the slot; the SAME
 * contested state's next attempt by anyone is then accepted
 * (ordered, never a deadlock). A re-contest (a repaired claim
 * failing its uptake again) is a NEW trouble: the slot resets to
 * the policy-preferred party of the NEW offerer.
 *
 * Grounds (slot-independent): a SELF-repair (the attempt's party ==
 * the contested claim's offerer) carries any new claim — the
 * offerer's intent is their grounds; an OTHER-repair is accepted
 * only with the other's LAST DEMONSTRATED value (CNV_ERR +
 * other_repair_rejects otherwise) — evidence is the non-offerer's
 * only grounds. On acceptance the repairing party becomes the new
 * claim's offerer.
 *
 * cnv_repair is cnv_repair_as with the topic's CURRENT offerer as
 * the party — the self-repair, whatever the offerer's party is, so
 * every pre-0041 script passes unmodified under the default order
 * (the compatibility proof: the offerer is always slot-legal under
 * CNV_REPAIR_SELF_FIRST). */
int  cnv_repair(cnv* c, int topic, int64_t new_claim);
int  cnv_repair_as(cnv* c, int topic, cnv_party party, int64_t new_claim);

/* Withdraw: the offerer retracts the open claim (ADR-0042).
 * OFFERED/CONTESTED -> GROUNDED; the topic's VALUE is untouched
 * (the protocol/value decoupling stands — a retraction is not a
 * write). The matched repair resource of a RIGHTNESS contest (an
 * inappropriate act is retracted, not re-valued) and the
 * affordance-lost move class in general. Withdrawing from a
 * CONTESTED state exits it unrepaired: the sticky classification
 * reads CONSTRAINT (the repair target itself is gone) and the
 * withdrawal is counted. CNV_ERR if no offer is open. */
int  cnv_withdraw(cnv* c, int topic);

/* Switch the repair order (takes effect from the next contested
 * state — the current one keeps its slot). */
void cnv_set_repair_order(cnv* c, cnv_repair_order ro);

/* Pure queries (ADR-0049: const-correct — the same read-only-view
 * contract as the word-layer queries above). */
cnv_ground cnv_ground_of(const cnv* c, int topic);
int64_t    cnv_claim(const cnv* c, int topic);
int        cnv_repairs_of(const cnv* c, int topic);
cnv_party  cnv_offerer_of(const cnv* c, int topic);   /* the current/last claim's offerer */
int        cnv_deferrals_of(const cnv* c, int topic); /* deferred repair attempts on this topic */

/* The taxonomy queries (ADR-0042, T-W2): the contest's two axes.
 * cnv_validity_of is the current/last offer's validity type
 * (declared; CNV_VALIDITY_TRUTH before any typed offer — the
 * untyped form IS the truth form). cnv_impasse_of is the STICKY
 * impasse classification of the most recent contested state
 * (derived — there is no setter; CNV_IMPASSE_NONE before any
 * contest, readable after the state exited by repair or
 * withdrawal). */
cnv_validity   cnv_validity_of(const cnv* c, int topic);
cnv_impasse cnv_impasse_of(const cnv* c, int topic);

/* The ledger (the v5 attention economy at conversation scale). */
int64_t cnv_surprise_total(const cnv* c);
int     cnv_uptake_count(const cnv* c);
int     cnv_repair_count(const cnv* c);
int     cnv_breakdown_count(const cnv* c);

/* The repair-order ledger (ADR-0041): the CA preference's price in
 * counted moves — deferred attempts and grounds-rejected
 * other-repairs. */
int     cnv_repair_deferrals(const cnv* c);
int     cnv_other_repair_rejects(const cnv* c);

/* The taxonomy ledger (ADR-0042): the claim-type matching's bite
 * (re-offer attempts a rightness contest's resources exclude; a
 * sincerity contest's evidence-bound self-repair carrying
 * anything but the demonstrated value) and the withdrawal trace
 * (offers retracted by their offerer — the affordance-lost exit). */
int     cnv_claim_mismatch_rejects(const cnv* c);
int     cnv_withdraw_count(const cnv* c);

#ifdef __cplusplus
}
#endif

#endif /* PLANEX_CNV_H */
