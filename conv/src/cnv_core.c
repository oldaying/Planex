/*
 * cnv_core.c — the conversation kernel: the turn (instant), the
 * level-ordered propagation, and the uptake protocol.
 *
 * Three theorems, one implementation:
 *
 *   T1 instant coherence — cnv_commit is the ONLY place values become
 *      visible: staged writes apply, THEN propagation runs to
 *      completion, THEN observers fire, THEN the log appends. Four
 *      phases, one instant; there is no code path that exposes a
 *      half-applied turn.
 *
 *   T2 glitch-free propagation — derived words recompute in
 *      dependency-LEVEL order (levels are assigned at word creation;
 *      a source's level is always strictly lower than its dependents',
 *      so the single ascending pass guarantees every source is final
 *      before its dependents recompute). "Recompute at most once per
 *      turn" is structural: each ref is visited exactly once per
 *      commit. Memoization is change-driven: a derived word recomputes
 *      only when some source CHANGED (not when it was written to the
 *      same value, not when an unrelated sibling changed) — the
 *      FrTime leveling discipline, in plain C17.
 *
 *   T3 repair as a protocol move — CONTESTED has no setter. It is
 *      entered only by cnv_uptake's mismatch branch and left only by
 *      a repair's re-offer. breakdown_count is DERIVED state (a
 *      counter incremented at the same single branch point), which is
 *      the whole demonstration: v4's Breakdown as a derived protocol
 *      position, not an 8th abstraction.
 *
 *   T4 read-path independence, ADR-0037 — the epoch journals. Each
 *      word carries its OWN committed-change timeline (one (turn,
 *      value) entry per change, appended in the same phase that
 *      appends the log, never outrunning it), so cnv_value_at answers
 *      from the word's own journal by binary search and never scans
 *      the global log — except the declared horizon fallback, where
 *      overflow dropped the word's pre-horizon history and the scan
 *      is the only witness left. The degenerate scan path stays
 *      public (cnv_value_at_scan) and measured: O(n_log) per query,
 *      the hazard class the arrangement removes (the EAGER
 *      precedent — kept, not deleted).
 *
 *   T5 write-path delta-proportionality, ADR-0037 — the work
 *      counters. Propagation work per committed turn is proportional
 *      to the turn's changed closure (change-driven memoization,
 *      T2), not to log length or turn count; the counters
 *      (work_journal_probes / work_scan_visits / work_derives) make
 *      the claim measured rather than asserted. Latency is proxied
 *      by counted work — integer-only, deterministic, replayable;
 *      no wall-clock timing exists in the instrument.
 *
 *   T6 the repair order is a measured cost structure, ADR-0041 —
 *      the T-W1 landing. After a contested uptake the repair slots
 *      are ORDERED (the 1977 preference for self-correction as a
 *      policy pair, not a hardcoded law): the preferred party's
 *      re-offer is accepted, the other party's attempt is deferred
 *      ONCE (counted, the slot then passes — ordered, never a
 *      deadlock), and the grounds differ by role (the offerer's
 *      intent vs the other's demonstrated evidence) so the two
 *      orders resolve the same trouble types at measured, different
 *      costs. The slot owner is snapshotted at mismatch; a re-contest
 *      is a fresh trouble with a fresh slot. The counters
 *      (repair_deferrals / other_repair_rejects, per-topic
 *      deferrals) are the falsifier T-W1 registered: they carry
 *      whichever difference in contested-state resolution the
 *      battery can find — or none (the falsifier fires).
 *
 * The eager policy (the shipping engine's shape) is the degenerate
 * case: cnv_write applies the SAME four phases per single write,
 * mid-turn. It shares every line of the instant cycle with commit
 * (apply_write_instant) — the degenerate case is the same machine run
 * once per write instead of once per turn, which is exactly the claim
 * under test: eager is turn-policy with turn granularity = one write.
 *
 * Determinism: zero allocation, zero float paths, every loop an
 * array order, the log arbiter the total order on (turn, seq). The
 * clock is the turn counter.
 */
#include "planex/cnv.h"

#include <string.h>

/* ============================================================
 * Small helpers
 * ============================================================ */

static bool ref_ok(const cnv* c, int ref)
{
    return c != NULL && ref >= 0 && ref < c->n_refs;
}

/* |a - b| without the INT64_MIN trap (capped, never UB). */
static int64_t abs_diff(int64_t a, int64_t b)
{
    if (a > b) {
        return a - b;
    }
    uint64_t d = (uint64_t)b - (uint64_t)a;
    if (d > (uint64_t)INT64_MAX) {
        return INT64_MAX;
    }
    return (int64_t)d;
}

/* ADR-0042 (T-W2): the situation shifted under the current claim
 * iff the topic word's OWN epoch journal carries a committed change
 * after the claim opened (turn > offer_turn) — two live positions
 * (the claim's world and the current one), no preference between
 * them. The journal keeps the NEWEST CNV_MAX_JLOG entries (overflow
 * drops the OLDEST), so a post-offer change is always the surviving
 * evidence; only a change that never committed is invisible to the
 * derivation (the known issue the ADR registers). */
static bool situation_shifted(const cnv* c, int topic)
{
    for (int i = 0; i < c->refs[topic].j_len; i++) {
        if (c->refs[topic].j[i].turn > c->refs[topic].offer_turn)
            return true;
    }
    return false;
}

/* ============================================================
 * Lifecycle
 * ============================================================ */

void cnv_init(cnv* c)
{
    if (!c) return;
    memset(c, 0, sizeof *c);
    /* Every field's zero value IS the start state (documented in the
     * header); this function exists for self-documentation and for
     * C++ callers that dislike memset on non-trivial types. */
}

void cnv_reset(cnv* c)
{
    cnv_init(c);
}

/* ============================================================
 * Words
 * ============================================================ */

int cnv_ref_new(cnv* c, const cnv_ref_desc* d)
{
    if (!c || !d) return CNV_ERR;
    if (c->n_refs >= CNV_MAX_REFS) return CNV_ERR;
    if (c->open_turn != 0) return CNV_ERR;   /* no mid-turn restructure */

    if (d->derive) {
        if (d->n_sources < 1 || d->n_sources > CNV_MAX_SRC) return CNV_ERR;
        for (int i = 0; i < d->n_sources; i++) {
            if (!ref_ok(c, d->sources[i])) return CNV_ERR;
        }
    } else if (d->n_sources != 0) {
        return CNV_ERR;   /* a base word has no sources */
    }

    int id = c->n_refs++;

    /* The word. */
    memset(&c->refs[id], 0, sizeof c->refs[id]);
    if (d->name) {
        /* Bounded copy, always NUL-terminated. */
        size_t i = 0;
        for (; i < CNV_NAME_MAX && d->name[i] != '\0'; i++) {
            c->refs[id].name[i] = d->name[i];
        }
        c->refs[id].name[i] = '\0';
    }
    c->refs[id].value   = d->value;
    c->refs[id].initial = d->value;
    c->refs[id].derive  = d->derive;
    c->refs[id].user    = d->user;
    c->refs[id].n_sources = d->n_sources;
    for (int i = 0; i < d->n_sources; i++) {
        c->refs[id].sources[i] = d->sources[i];
    }

    /* Level: 1 + max(source levels); 0 for base words. Sources exist
     * before their dependents (enforced above), so levels are well
     * founded and the structure is a DAG BY CONSTRUCTION — no cycle
     * detection exists because no cycle can be expressed. */
    int level = 0;
    for (int i = 0; i < d->n_sources; i++) {
        int s = c->refs[d->sources[i]].level + 1;
        if (s > level) level = s;
    }
    c->refs[id].level = level;

    /* Reverse adjacency (dependents), for nothing in this kernel:
     * propagation is level-driven, not adjacency-driven. The arrays
     * are kept because the structure IS the dependency surface a
     * successor instrument will want to query (the R2 lesson:
     * dependency made structural, not subscribed). */
    for (int i = 0; i < d->n_sources; i++) {
        int s = d->sources[i];
        int n = c->n_dependents[s];
        if (n < CNV_MAX_REFS) {
            c->dependents[s][n] = id;
            c->n_dependents[s] = n + 1;
        }
    }

    return id;
}

int64_t cnv_value(const cnv* c, int ref)
{
    return ref_ok(c, ref) ? c->refs[ref].value : 0;
}

const char* cnv_ref_name(const cnv* c, int ref)
{
    return ref_ok(c, ref) ? c->refs[ref].name : NULL;
}

int cnv_level(const cnv* c, int ref)
{
    return ref_ok(c, ref) ? c->refs[ref].level : CNV_ERR;
}

bool cnv_is_derived(const cnv* c, int ref)
{
    return ref_ok(c, ref) && c->refs[ref].derive != NULL;
}

int cnv_derive_calls(const cnv* c, int ref)
{
    return ref_ok(c, ref) ? c->refs[ref].derive_calls : CNV_ERR;
}

int cnv_value_at(cnv* c, int ref, uint32_t turn, int64_t* out)
{
    if (!ref_ok(c, ref) || !out) return CNV_ERR;

    /* T4's journal path: the word's OWN timeline, binary-searched —
     * the global log is never touched here. */
    if (c->refs[ref].j_len == 0) {
        /* Never changed: the initial value at every turn. */
        *out = c->refs[ref].initial;
        return 0;
    }
    if (turn < c->refs[ref].j[0].turn) {
        /* Before the first surviving journal entry. If nothing was
         * dropped the journal is complete: the initial value. If
         * entries were dropped, the pre-horizon truth lives only in
         * the log — the declared scan fallback, measured. */
        if (c->refs[ref].j_dropped == 0) {
            *out = c->refs[ref].initial;
            return 0;
        }
        return cnv_value_at_scan(c, ref, turn, out);
    }

    /* Rightmost entry with turn <= `turn` (duplicate turns: the
     * latest append wins — the scan path's "last matching entry in
     * scan order" semantics, kept exactly). */
    int lo = 0, hi = c->refs[ref].j_len - 1, best = 0;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        c->work_journal_probes++;
        if (c->refs[ref].j[mid].turn <= turn) {
            best = mid;
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    *out = c->refs[ref].j[best].value;
    return 0;
}

int cnv_value_at_scan(cnv* c, int ref, uint32_t turn, int64_t* out)
{
    if (!ref_ok(c, ref) || !out) return CNV_ERR;
    /* THE DEGENERATE READ PATH (kept, public, measured): the pre-0037
     * backward scan over the whole log — O(n_log) per query by
     * construction. Latest log entry for this ref at or before
     * `turn`; array order is the arbiter: the last matching entry in
     * scan order wins. */
    for (int i = c->n_log - 1; i >= 0; i--) {
        c->work_scan_visits++;
        if (c->log[i].ref == ref && c->log[i].turn <= turn) {
            *out = c->log[i].value;
            return 0;
        }
    }
    *out = c->refs[ref].initial;
    return 0;
}

int cnv_journal_len(const cnv* c, int ref)
{
    return ref_ok(c, ref) ? c->refs[ref].j_len : CNV_ERR;
}

int cnv_journal_dropped(const cnv* c, int ref)
{
    return ref_ok(c, ref) ? c->refs[ref].j_dropped : CNV_ERR;
}

/* ============================================================
 * The instant cycle (T1 + T2) — shared by commit and eager write
 * ============================================================ */

/* The full instant cycle over a set of applied base writes.
 *
 *   changed[] — the seed: base words whose value this step changed.
 *
 * Phase 1 (propagate): derived words, ascending level. A derived word
 * recomputes iff some source is in changed[]. Levels strictly
 * increase along edges, so a single ascending pass suffices and each
 * derived word is visited at most once — "at most once per turn" is
 * structural, not policed.
 *
 * Phase 2 (observe): observers fire in (level, ref) order, each at
 * most once, strictly after every value is final. This is the pair
 * an observer of two words reads: both final, or neither.
 *
 * Phase 3 (log): one entry per changed word, ascending ref order. */
static void instant_cycle(cnv* c, uint32_t turn, bool* changed)
{
    int max_level = 0;
    for (int i = 0; i < c->n_refs; i++) {
        if (c->refs[i].level > max_level) max_level = c->refs[i].level;
    }

    /* Phase 1: propagate. */
    for (int level = 0; level <= max_level; level++) {
        for (int i = 0; i < c->n_refs; i++) {
            if (c->refs[i].level != level || !c->refs[i].derive) continue;

            /* Change-driven memoization gate. */
            bool any_source_changed = false;
            for (int s = 0; s < c->refs[i].n_sources; s++) {
                if (changed[c->refs[i].sources[s]]) {
                    any_source_changed = true;
                    break;
                }
            }
            if (!any_source_changed) continue;

            int64_t src[CNV_MAX_SRC];
            for (int s = 0; s < c->refs[i].n_sources; s++) {
                src[s] = c->refs[c->refs[i].sources[s]].value;
            }
            int64_t out = c->refs[i].value;
            c->refs[i].derive_calls++;
            c->work_derives++;         /* T5's counter: measured work */
            c->refs[i].derive(src, c->refs[i].n_sources, &out,
                              c->refs[i].user);
            if (out != c->refs[i].value) {
                c->refs[i].value = out;
                changed[i] = true;
            }
        }
    }

    /* Phase 2: observe (level order, then array order). */
    for (int level = 0; level <= max_level; level++) {
        for (int i = 0; i < c->n_refs; i++) {
            if (c->refs[i].level != level || !changed[i]) continue;
            for (int o = 0; o < c->n_obs; o++) {
                if (c->obs[o].ref == i && c->obs[o].fn) {
                    c->obs[o].fires++;
                    c->obs[o].fn(c, i, c->refs[i].value, c->obs[o].user);
                }
            }
        }
    }

    /* Phase 3: log (array order) + the epoch journals, in lockstep.
     * The journal never outruns the record: when the log's arena
     * closes, the journals close with it — the two read paths stay
     * in agreement in every regime (the epoch suite's
     * cross-validation depends on exactly this closure). */
    for (int i = 0; i < c->n_refs; i++) {
        if (!changed[i]) continue;
        if (c->n_log >= CNV_MAX_LOG) continue;   /* both, together */
        c->log[c->n_log].turn  = turn;
        c->log[c->n_log].seq   = ++c->seq;
        c->log[c->n_log].ref   = i;
        c->log[c->n_log].value = c->refs[i].value;
        c->n_log++;

        /* The epoch-journal append (T4's arrangement): one entry per
         * change, the word's own timeline. Overflow drops the OLDEST
         * entry (bounded memmove — no allocation, ever) and counts
         * the drop; pre-horizon queries take the scan fallback. */
        if (c->refs[i].j_len == CNV_MAX_JLOG) {
            memmove(&c->refs[i].j[0], &c->refs[i].j[1],
                    (size_t)(CNV_MAX_JLOG - 1) * sizeof c->refs[i].j[0]);
            c->refs[i].j_len--;
            c->refs[i].j_dropped++;
        }
        c->refs[i].j[c->refs[i].j_len].turn  = turn;
        c->refs[i].j[c->refs[i].j_len].value = c->refs[i].value;
        c->refs[i].j_len++;
    }
}

/* Apply ONE base write as its own full instant (the eager policy's
 * engine — and, unchanged, the degenerate-case demonstrator). */
static void apply_write_instant(cnv* c, uint32_t turn, int ref,
                                int64_t value)
{
    if (c->refs[ref].value == value) return;   /* memoized no-op */
    bool changed[CNV_MAX_REFS];
    memset(changed, 0, sizeof changed);
    c->refs[ref].value = value;
    changed[ref] = true;
    instant_cycle(c, turn, changed);
}

/* ============================================================
 * Observers
 * ============================================================ */

int cnv_observe(cnv* c, int ref, cnv_observer_fn fn, void* user)
{
    if (!c || !ref_ok(c, ref) || !fn) return CNV_ERR;
    if (c->n_obs >= CNV_MAX_OBS) return CNV_ERR;
    int id = c->n_obs++;
    c->obs[id].ref  = ref;
    c->obs[id].fn   = fn;
    c->obs[id].user = user;
    c->obs[id].fires = 0;
    return id;
}

void cnv_unobserve(cnv* c, int obs_id)
{
    if (!c || obs_id < 0 || obs_id >= c->n_obs) return;
    /* Order-stable removal (array order is an arbiter; keep it). */
    for (int i = obs_id; i + 1 < c->n_obs; i++) {
        c->obs[i] = c->obs[i + 1];
    }
    c->n_obs--;
    memset(&c->obs[c->n_obs], 0, sizeof c->obs[c->n_obs]);
}

int cnv_observer_fires(const cnv* c, int obs_id)
{
    if (!c || obs_id < 0 || obs_id >= c->n_obs) return CNV_ERR;
    return c->obs[obs_id].fires;
}

/* ============================================================
 * The turn
 * ============================================================ */

int cnv_begin(cnv* c)
{
    if (!c) return CNV_ERR;
    if (c->open_turn != 0) return CNV_ERR;
    c->open_turn = (int)(c->turns_committed + 1);
    c->n_writes = 0;
    return c->open_turn;
}

int cnv_write(cnv* c, int turn, int ref, int64_t value)
{
    if (!c || turn <= 0 || turn != c->open_turn) return CNV_ERR;
    if (!ref_ok(c, ref)) return CNV_ERR;
    if (c->refs[ref].derive) return CNV_ERR;   /* derived = read-only */

    if (c->policy == CNV_POLICY_EAGER) {
        /* The shipping engine's shape: every write is its own instant.
         * The turn stays open; mid-turn states become visible. */
        apply_write_instant(c, (uint32_t)turn, ref, value);
        return 0;
    }

    /* Stage (later writes to the same word replace earlier ones —
     * last write wins inside the turn; deterministic by array). */
    for (int i = 0; i < c->n_writes; i++) {
        if (c->writes[i].ref == ref) {
            c->writes[i].value = value;
            return 0;
        }
    }
    if (c->n_writes >= CNV_MAX_WRITES) return CNV_ERR;
    c->writes[c->n_writes].ref   = ref;
    c->writes[c->n_writes].value = value;
    c->n_writes++;
    return 0;
}

int cnv_commit(cnv* c, int turn)
{
    if (!c || turn <= 0 || turn != c->open_turn) return CNV_ERR;

    bool changed[CNV_MAX_REFS];
    memset(changed, 0, sizeof changed);

    /* Apply the staged base writes (deduplicated by write()). A
     * write whose value equals the committed value contributes
     * nothing (memoization: no propagation, no log, no fire). */
    for (int i = 0; i < c->n_writes; i++) {
        int ref = c->writes[i].ref;
        if (c->refs[ref].value != c->writes[i].value) {
            c->refs[ref].value = c->writes[i].value;
            changed[ref] = true;
        }
    }

    if (c->n_writes > 0) {
        instant_cycle(c, (uint32_t)turn, changed);
    }
    /* An empty stage commits as a no-op turn: the turn count is the
     * conversation's clock, and an empty move is still a move. */

    c->turns_committed++;
    c->open_turn = 0;
    c->n_writes = 0;
    return (int)c->turns_committed;
}

uint32_t cnv_turn_count(const cnv* c)
{
    return c ? c->turns_committed : 0;
}

void cnv_set_policy(cnv* c, cnv_policy p)
{
    if (!c) return;
    c->policy = p;
}

int cnv_log_len(const cnv* c)
{
    return c ? c->n_log : CNV_ERR;
}

/* ============================================================
 * The uptake protocol (T3 — the teach-back economy)
 * ============================================================ */

int cnv_utter(cnv* c, int topic, int64_t claimed)
{
    /* The pre-0041 form: party A (the compatibility wrapper). */
    return cnv_utter_as(c, topic, CNV_PARTY_A, claimed);
}

int cnv_utter_as(cnv* c, int topic, cnv_party party, int64_t claimed)
{
    /* The pre-0042 form: an untyped offer raises a TRUTH claim
     * (the state is wrong) — the conservative reading as the
     * compatibility default: the truth regime's repair resources
     * ARE ADR-0041's grounds, so every pre-0041/0042 script passes
     * unmodified (the compatibility proof). */
    return cnv_utter_typed(c, topic, party, CNV_VALIDITY_TRUTH, claimed);
}

int cnv_utter_typed(cnv* c, int topic, cnv_party party,
                    cnv_validity claim, int64_t claimed)
{
    if (!ref_ok(c, topic)) return CNV_ERR;
    if (party != CNV_PARTY_A && party != CNV_PARTY_B) return CNV_ERR;
    if (c->refs[topic].ground == CNV_OFFERED) return CNV_ERR;
    c->refs[topic].ground        = CNV_OFFERED;
    c->refs[topic].claimed       = claimed;
    /* ADR-0041: the utterer becomes the claim's offerer — the "self"
     * of any repair this claim will need. */
    c->refs[topic].offerer_party = party;
    /* ADR-0042 (T-W2): the claim's TYPE on the validity axis —
     * declared at the offer, an open vocabulary (the kernel never
     * dispatches on a closed count; unnamed claims behave
     * permissively as truth). The opening snapshot anchors the TIE
     * derivation: a committed change to the topic word AFTER this
     * turn is a situation shift under the claim. A fresh offer is
     * not a re-offer. */
    c->refs[topic].offer_validity      = claim;
    c->refs[topic].offer_turn       = c->turns_committed;
    c->refs[topic].last_repair_same = false;
    return 0;
}

int64_t cnv_uptake(cnv* c, int topic, int64_t demonstrated)
{
    if (!ref_ok(c, topic)) return CNV_ERR;
    if (c->refs[topic].ground != CNV_OFFERED) return CNV_ERR;

    c->uptake_count++;
    int64_t surprise = abs_diff(demonstrated, c->refs[topic].claimed);
    c->surprise_total += surprise;

    /* ADR-0041: the demonstration is recorded — the other-repair's
     * grounds (the non-offerer's only evidence for a claim). */
    c->refs[topic].demonstrated = demonstrated;

    if (surprise == 0) {
        /* Agreement: the uptake demonstrated the claim. Teach-back
         * passed; the word's common ground is restored. */
        c->refs[topic].ground = CNV_GROUNDED;
        return 0;
    }

    /* Mismatch: CONTESTED. This single branch is the ONLY place
     * breakdown_count increments — no setter exists anywhere. The
     * state is derived from the uptake comparison, which is the T3
     * demonstration: v4's Breakdown is a protocol position. */
    c->refs[topic].ground = CNV_CONTESTED;
    c->breakdown_count++;

    /* ADR-0042 (T7, the T-W2 landing): the impasse classification —
     * DERIVED at the state's arising, never declared. NO_CHANGE: the
     * failed claim was a same-value re-offer (the move happened,
     * nothing moved). TIE: the situation shifted under the claim
     * (the topic word's journal carries a committed change after the
     * claim opened — two live positions, no preference between
     * them). CONFLICT otherwise (the fresh equal-magnitude data
     * disagreement — teach-back: neither side wins by assertion).
     * Precedence: NO_CHANGE over TIE — the repair history is the
     * newer protocol event. */
    if (c->refs[topic].last_repair_same) {
        c->refs[topic].impasse = CNV_IMPASSE_NO_CHANGE;
    } else if (situation_shifted(c, topic)) {
        c->refs[topic].impasse = CNV_IMPASSE_TIE;
    } else {
        c->refs[topic].impasse = CNV_IMPASSE_CONFLICT;
    }

    /* ADR-0041 (T6, the T-W1 landing): a fresh contested state is a
     * fresh trouble — its repair slot goes to the policy-preferred
     * party, SNAPSHOT here (a mid-state policy switch does not move
     * an open slot). The deferral budget is one attempt: the
     * preference is ordered, never a deadlock. */
    c->refs[topic].slot_open  = false;
    c->refs[topic].slot_party =
        (c->repair_order == CNV_REPAIR_SELF_FIRST)
            ? c->refs[topic].offerer_party
            : (c->refs[topic].offerer_party == CNV_PARTY_A
                   ? CNV_PARTY_B : CNV_PARTY_A);
    return surprise;
}

int cnv_repair(cnv* c, int topic, int64_t new_claim)
{
    /* The pre-0041 form: the offerer's own move (the self-repair),
     * whatever the offerer's party is — never deferred under the
     * default order, so every pre-0041 script passes unmodified
     * (the compatibility proof). */
    if (!ref_ok(c, topic)) return CNV_ERR;
    return cnv_repair_as(c, topic, c->refs[topic].offerer_party, new_claim);
}

int cnv_repair_as(cnv* c, int topic, cnv_party party, int64_t new_claim)
{
    if (!ref_ok(c, topic)) return CNV_ERR;
    if (party != CNV_PARTY_A && party != CNV_PARTY_B) return CNV_ERR;
    if (c->refs[topic].ground != CNV_CONTESTED) return CNV_ERR;

    /* The slot (ADR-0041): the first repair attempt on a fresh
     * contested state belongs to the snapshotted preferred party.
     * Anyone else's attempt is DEFERRED once — counted (the
     * preference's whole measurable price) — and passes the slot;
     * the next attempt by anyone is then accepted. Ordered, never
     * a deadlock. The slot runs BEFORE the claim-type matching
     * (ADR-0042): the slot machine orders OPPORTUNITIES and never
     * reads content — the deferral is the order's instrument, the
     * claim-mismatch reject is the resource's (two instruments,
     * two counters, deterministic precedence). */
    if (!c->refs[topic].slot_open && party != c->refs[topic].slot_party) {
        c->refs[topic].slot_open = true;
        c->refs[topic].deferrals++;
        c->repair_deferrals++;
        return CNV_ERR;
    }

    /* ADR-0042 (T-W2): repair resources are MATCHED to the claim
     * type. RIGHTNESS (the act is inappropriate): an inappropriate
     * act is retracted, not re-valued — the matched resource is
     * cnv_withdraw, and a re-offer attempt is rejected (counted:
     * the matching's bite) with the classification reading
     * CONSTRAINT: a move class is blocked. */
    if (c->refs[topic].offer_validity == CNV_VALIDITY_RIGHTNESS) {
        c->claim_mismatch_rejects++;
        c->refs[topic].impasse = CNV_IMPASSE_CONSTRAINT;
        return CNV_ERR;
    }

    /* SINCERITY (the intent is doubted): the doubted intent is not
     * its own grounds — the offerer's SELF-repair must re-offer
     * what they demonstrated (show, not say). Evidence-bound both
     * ways: the other-repair keeps ADR-0041's standing demonstrated
     * constraint (the grounds check below). */
    if (c->refs[topic].offer_validity == CNV_VALIDITY_SINCERITY
        && party == c->refs[topic].offerer_party
        && new_claim != c->refs[topic].demonstrated) {
        c->claim_mismatch_rejects++;
        c->refs[topic].impasse = CNV_IMPASSE_CONSTRAINT;
        return CNV_ERR;
    }

    /* The grounds (ADR-0041), slot-independent: the offerer's
     * grounds are their intent (any new claim); the non-offerer's
     * only grounds are what they DEMONSTRATED — an other-repair may
     * re-offer the evidence, nothing else. ADR-0042: the grounds
     * reject is a blocked move class too — CONSTRAINT. */
    if (party != c->refs[topic].offerer_party
        && new_claim != c->refs[topic].demonstrated) {
        c->other_repair_rejects++;
        c->refs[topic].impasse = CNV_IMPASSE_CONSTRAINT;
        return CNV_ERR;
    }

    /* The same-value re-offer derivation (ADR-0042): computed
     * BEFORE the claim rotates — the NO_CHANGE evidence for the
     * NEXT contested state this claim may enter. */
    bool same_value = (new_claim == c->refs[topic].claimed);

    c->refs[topic].ground        = CNV_OFFERED;
    c->refs[topic].claimed       = new_claim;
    /* The repairing party authored the new claim: they are its
     * offerer, and the "self" of any repair IT will need. */
    c->refs[topic].offerer_party = party;
    /* ADR-0042: the repair re-raises the same KIND of claim (the
     * type is carried across the repair cycle) with new content;
     * the re-offer's derivations — the same-value flag and the new
     * claim's opening snapshot (the TIE horizon moves with the
     * claim). */
    c->refs[topic].last_repair_same = same_value;
    c->refs[topic].offer_turn       = c->turns_committed;
    c->refs[topic].repairs++;
    c->repair_count++;
    return 0;
}

int cnv_withdraw(cnv* c, int topic)
{
    if (!ref_ok(c, topic)) return CNV_ERR;
    if (c->refs[topic].ground != CNV_OFFERED
        && c->refs[topic].ground != CNV_CONTESTED) return CNV_ERR;

    if (c->refs[topic].ground == CNV_CONTESTED) {
        /* Exiting a contested state unrepaired (ADR-0042): the
         * repair target itself is gone — no re-offer can ever
         * address a retracted claim, a move class is blocked, and
         * the sticky classification reads CONSTRAINT (readable
         * after the exit: the classification outlives the state). */
        c->refs[topic].impasse = CNV_IMPASSE_CONSTRAINT;
    }
    /* The topic's VALUE is untouched (the protocol/value
     * decoupling stands — a retraction is not a write). */
    c->refs[topic].ground = CNV_GROUNDED;
    c->withdraw_count++;
    return 0;
}

void cnv_set_repair_order(cnv* c, cnv_repair_order ro)
{
    if (!c) return;
    /* Takes effect from the NEXT contested state — an open slot is
     * a snapshot and does not move. */
    c->repair_order = ro;
}

cnv_ground cnv_ground_of(const cnv* c, int topic)
{
    if (!ref_ok(c, topic)) return CNV_GROUNDED;
    return c->refs[topic].ground;
}

int64_t cnv_claim(const cnv* c, int topic)
{
    if (!ref_ok(c, topic)) return 0;
    return c->refs[topic].claimed;
}

int cnv_repairs_of(const cnv* c, int topic)
{
    if (!ref_ok(c, topic)) return CNV_ERR;
    return c->refs[topic].repairs;
}

cnv_party cnv_offerer_of(const cnv* c, int topic)
{
    return ref_ok(c, topic) ? c->refs[topic].offerer_party
                            : CNV_PARTY_A;
}

int cnv_deferrals_of(const cnv* c, int topic)
{
    if (!ref_ok(c, topic)) return CNV_ERR;
    return c->refs[topic].deferrals;
}

int64_t cnv_surprise_total(const cnv* c)
{
    return c ? c->surprise_total : 0;
}

int cnv_uptake_count(const cnv* c)
{
    return c ? c->uptake_count : CNV_ERR;
}

int cnv_repair_count(const cnv* c)
{
    return c ? c->repair_count : CNV_ERR;
}

int cnv_breakdown_count(const cnv* c)
{
    return c ? c->breakdown_count : CNV_ERR;
}

int cnv_repair_deferrals(const cnv* c)
{
    return c ? c->repair_deferrals : CNV_ERR;
}

int cnv_other_repair_rejects(const cnv* c)
{
    return c ? c->other_repair_rejects : CNV_ERR;
}

cnv_validity cnv_validity_of(const cnv* c, int topic)
{
    return ref_ok(c, topic) ? c->refs[topic].offer_validity
                            : CNV_VALIDITY_TRUTH;
}

cnv_impasse cnv_impasse_of(const cnv* c, int topic)
{
    return ref_ok(c, topic) ? c->refs[topic].impasse
                            : CNV_IMPASSE_NONE;
}

int cnv_claim_mismatch_rejects(const cnv* c)
{
    return c ? c->claim_mismatch_rejects : CNV_ERR;
}

int cnv_withdraw_count(const cnv* c)
{
    return c ? c->withdraw_count : CNV_ERR;
}

uint64_t cnv_work_journal_probes(const cnv* c)
{
    return c ? c->work_journal_probes : 0;
}

uint64_t cnv_work_scan_visits(const cnv* c)
{
    return c ? c->work_scan_visits : 0;
}

uint64_t cnv_work_derives(const cnv* c)
{
    return c ? c->work_derives : 0;
}
