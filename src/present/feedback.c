/* feedback.c — split out of planex_surface.c (ADR-0092); PLANE 3 · PRESENT: this file owns structure → pixels/input — derived, rebuildable, the only plane that talks to the OS
 * (ADR-0094). The section banner below is the monolith's
 * port-of-origin citation, carried over verbatim. */
#include "present_internal.h"   /* plane 3 (ADR-0094) */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* ============================================================
 * §6 Feedback loop — ports src/feedback.c (battery F-laws). The
 * audit ring + budget discipline are the observable; each loop
 * step appends a move (the loop's own move boundary — the
 * coherence cadence the E2 gates measured).
 * ============================================================ */

#define PX_LOOP_AUDIT_CAPACITY 1024

struct px_loop {
    px_closure*    closure;
    px_perception* perception;
    bool           paused;
    double         budget_ms;
    int            budget_overruns;
    bool           budget_warned;
    int            pending_breakdown_transition;
    px_loop_audit_entry* audit;
    int                  audit_count;
    int                  audit_head;
    /* v0.10.3 (ADR-0084): the recorded intent stream — per-entry
     * payload captures taken at trigger time, a private ring
     * parallel to the audit ring (same slot indices). Replay reads
     * THESE, not the closure's last payload: replaying A,B,C runs
     * A,B,C, each entry with its own payload. Public ABI unchanged
     * (the capture ring is module-private). */
    unsigned char* cap_data[PX_LOOP_AUDIT_CAPACITY];
    size_t         cap_size[PX_LOOP_AUDIT_CAPACITY];
};

px_loop* px_loop_new(px_closure* c, px_perception* p) {
    if (!c || !p) return NULL;

    px_loop* loop = (px_loop*)calloc(1, sizeof(px_loop));
    if (!loop) return NULL;

    loop->closure = c;
    loop->perception = p;
    loop->budget_ms = PX_LOOP_DEFAULT_BUDGET_MS;  /* v0.6: 16ms default */
    loop->audit = (px_loop_audit_entry*)calloc(PX_LOOP_AUDIT_CAPACITY,
                                                sizeof(px_loop_audit_entry));
    if (!loop->audit) {
        free(loop);
        return NULL;
    }
    return loop;
}

void px_loop_free(px_loop* loop) {
    if (!loop) return;
    for (int i = 0; i < PX_LOOP_AUDIT_CAPACITY; i++)
        free(loop->cap_data[i]);   /* v0.10.3: the capture ring */
    free(loop->audit);
    free(loop);
}

/* v0.10.3 (ADR-0084): the payload-capture ring. cap_store copies
 * the trigger payload into slot `idx` (freeing any older capture
 * there first — the ring-overwrite case); cap_read_recent hands an
 * entry's capture back for replay. Slots are indexed identically to
 * audit entries: the entry audit_push is about to write lives at
 * loop->audit_head, so steps capture at that index. */
static void cap_store(px_loop* loop, int idx,
                      const void* payload, size_t size) {
    if (!loop || idx < 0 || idx >= PX_LOOP_AUDIT_CAPACITY) return;
    free(loop->cap_data[idx]);
    loop->cap_data[idx] = NULL;
    loop->cap_size[idx] = 0;
    if (size > 0 && payload) {
        loop->cap_data[idx] = (unsigned char*)malloc(size);
        if (loop->cap_data[idx]) {
            memcpy(loop->cap_data[idx], payload, size);
            loop->cap_size[idx] = size;
        }
    }
}

static void cap_read_recent(const px_loop* loop, int i,
                             unsigned char** out, size_t* out_size) {
    *out = NULL;
    *out_size = 0;
    if (!loop || i < 0) return;
    int stored = loop->audit_count < PX_LOOP_AUDIT_CAPACITY
                  ? loop->audit_count
                  : PX_LOOP_AUDIT_CAPACITY;
    if (i >= stored) return;
    int idx = (loop->audit_head - 1 - i + PX_LOOP_AUDIT_CAPACITY)
              % PX_LOOP_AUDIT_CAPACITY;
    *out = loop->cap_data[idx];
    *out_size = loop->cap_size[idx];
}

static void audit_push(px_loop* loop,
                       bool closure_triggered,
                       bool perception_invoked,
                       bool interpretant_constructed,
                       int  perlocution_kind,
                       int  breakdown_transition,
                       double iteration_start_ms,
                       unsigned long long edges_start) {
    px_loop_audit_entry* e = &loop->audit[loop->audit_head];
    e->closure_triggered       = closure_triggered;
    e->perception_invoked      = perception_invoked;
    e->interpretant_constructed = interpretant_constructed;
    e->perlocution_kind        = perlocution_kind;
    e->breakdown_transition    = breakdown_transition;
    e->timestamp_ms            = px_now_ms();
    e->iteration_ms    = e->timestamp_ms - iteration_start_ms;
    e->budget_ms       = loop->budget_ms;
    e->budget_exceeded = (loop->budget_ms > 0.0)
                          && (e->iteration_ms > loop->budget_ms);
    e->propagation_edges = px_relation_edges_walked() - edges_start;
    e->propagation_depth = px_derive_depth_peak();
    px_derive_depth_reset();

    if (e->budget_exceeded) {
        loop->budget_overruns++;
        if (!loop->budget_warned) {
            fprintf(stderr,
                    "Planex: px_loop iteration overran its budget "
                    "(%.3fms > %.3fms) — the feedback contract was "
                    "violated. Subsequent overruns are counted, not "
                    "printed (px_loop_budget_overruns()).\n",
                    e->iteration_ms, loop->budget_ms);
            loop->budget_warned = true;
        }
#if defined(PX_DEBUG_BUDGET) && !defined(NDEBUG)
        if (e->budget_exceeded) abort();
#endif
    }

    loop->audit_head = (loop->audit_head + 1) % PX_LOOP_AUDIT_CAPACITY;
    if (loop->audit_count < PX_LOOP_AUDIT_CAPACITY) loop->audit_count++;
    else loop->audit_count = PX_LOOP_AUDIT_CAPACITY;
}

int px_loop_step(px_loop* loop, void* trigger_payload, size_t trigger_size) {
    if (!loop) return 0;
    if (loop->paused) return 0;

    double t0 = px_now_ms();
    unsigned long long edges0 = px_relation_edges_walked();

    px__perception_clear_cache(loop->perception);

    bool closure_triggered      = false;
    bool perception_invoked    = false;
    bool interpretant_constructed = false;
    int  perlocution_kind      = (int)PX_PERLOC_UNSPECIFIED;
    int  breakdown_transition  = loop->pending_breakdown_transition;

    loop->pending_breakdown_transition = 0;

    px_closure_trigger(loop->closure, trigger_payload, trigger_size);
    closure_triggered = true;
    /* v0.10.3 (ADR-0084): capture THIS step's payload into the slot
     * audit_push is about to write — the recorded intent stream. */
    cap_store(loop, loop->audit_head, trigger_payload, trigger_size);

    perlocution_kind = (int)px_closure_perlocution_kind(loop->closure);

    if (loop->perception) {
        void* representamen = px_perception_invoke_single(loop->perception);
        perception_invoked = true;
        interpretant_constructed = px__perception_interpret_and_discard(
            loop->perception, representamen, NULL);
    }

    /* THE BAND RECORD: one loop iteration = one move (the loop's own
     * boundary — the coherence cadence). M4 (ADR-0095 Leg B): the
     * propagation readouts travel IN the entry — the trace's shape
     * (edges walked, deepest derive chain) is ledger-referable data,
     * not a ring-buffer decoration. A propagation audit is now a fold
     * over "loop.step" payloads, not a side-channel read. */
    {
        char trace_payload[96];
        snprintf(trace_payload, sizeof trace_payload,
                 "{\"edges\":%llu,\"depth\":%d,\"iter\":%.3f}",
                 px_relation_edges_walked() - edges0,
                 px_derive_depth_peak(),
                 px_now_ms() - t0);
        px_tape_append(px__band(), "loop.step", trace_payload, NULL, 0,
                       PX_TAPE_ACTOR_MACHINE);
    }

    audit_push(loop, closure_triggered, perception_invoked,
               interpretant_constructed, perlocution_kind,
               breakdown_transition, t0, edges0);

    /* The depth-peak reset moves to the LAST consumer: audit_push
     * (second reader) previously ran AFTER this reset cleared the
     * peak, so audit entries always recorded propagation_depth == 0
     * — masked in the main suite by earlier tests' un-reset peaks
     * (pollution), exposed by an isolated run (the b4 repro and the
     * coverage build's fresh-process suites). One peak, two
     * readers: band entry first, audit second, reset after both. */
    px_derive_depth_reset();

    return perception_invoked ? 1 : 0;
}

int px_loop_step_view_only(px_loop* loop) {
    if (!loop) return 0;
    if (loop->paused) return 0;

    double t0 = px_now_ms();
    unsigned long long edges0 = px_relation_edges_walked();

    px__perception_clear_cache(loop->perception);
    bool perception_invoked = false;
    if (loop->perception) {
        px_perception_invoke_single(loop->perception);
        perception_invoked = true;
    }

    int perlocution_kind = (int)px_closure_perlocution_kind(loop->closure);
    int breakdown_transition = loop->pending_breakdown_transition;
    loop->pending_breakdown_transition = 0;

    px_tape_append(px__band(), "loop.step_view_only", NULL, NULL, 0,
                   PX_TAPE_ACTOR_MACHINE);

    /* v0.10.3: view-only entries capture nothing — and release any
     * stale capture the ring-overwrite would orphan at this slot. */
    cap_store(loop, loop->audit_head, NULL, 0);

    audit_push(loop, false, perception_invoked, false, perlocution_kind,
               breakdown_transition, t0, edges0);
    return perception_invoked ? 1 : 0;
}

void px_loop_pause(px_loop* loop) {
    if (loop) loop->paused = true;
}

void px_loop_resume(px_loop* loop) {
    if (loop) loop->paused = false;
}

bool px_loop_is_paused(const px_loop* loop) {
    return loop ? loop->paused : false;
}

int px_loop_budget_overruns(const px_loop* loop) {
    return loop ? loop->budget_overruns : 0;
}

void px_loop_set_budget(px_loop* loop, double budget_ms) {
    if (!loop) return;
    /* Negative budgets clamp to 0 (the opt-out), never a deadline. */
    if (budget_ms < 0) budget_ms = 0;
    loop->budget_ms = budget_ms;
}

double px_loop_budget(const px_loop* loop) {
    return loop ? loop->budget_ms : 0.0;
}

int px_loop_audit_count(const px_loop* loop) {
    if (!loop) return 0;
    return loop->audit_count < PX_LOOP_AUDIT_CAPACITY
            ? loop->audit_count
            : PX_LOOP_AUDIT_CAPACITY;
}

static int audit_read_recent(const px_loop* loop, int i,
                              px_loop_audit_entry* out) {
    if (i < 0) return 0;
    int stored = loop->audit_count < PX_LOOP_AUDIT_CAPACITY
                  ? loop->audit_count
                  : PX_LOOP_AUDIT_CAPACITY;
    if (i >= stored) return 0;
    int idx = (loop->audit_head - 1 - i + PX_LOOP_AUDIT_CAPACITY)
              % PX_LOOP_AUDIT_CAPACITY;
    *out = loop->audit[idx];
    return 1;
}

static int audit_read_chrono(const px_loop* loop, int i,
                              px_loop_audit_entry* out) {
    if (i < 0) return 0;
    int stored = loop->audit_count < PX_LOOP_AUDIT_CAPACITY
                  ? loop->audit_count
                  : PX_LOOP_AUDIT_CAPACITY;
    if (i >= stored) return 0;
    int start = (loop->audit_count >= PX_LOOP_AUDIT_CAPACITY)
                  ? loop->audit_head
                  : 0;
    int idx = (start + i) % PX_LOOP_AUDIT_CAPACITY;
    *out = loop->audit[idx];
    return 1;
}

int px_loop_audit_get(const px_loop* loop,
                       px_loop_audit_entry* out,
                       int max_entries) {
    if (!loop || !out || max_entries <= 0) return 0;

    int stored = px_loop_audit_count(loop);
    int n = (max_entries < stored) ? max_entries : stored;

    for (int i = 0; i < n; i++) {
        if (!audit_read_chrono(loop, i, &out[i])) break;
    }
    return n;
}

int px_loop_replay(px_loop* loop, int n) {
    if (!loop || n <= 0) return 0;

    int stored = px_loop_audit_count(loop);
    if (n > stored) n = stored;
    if (n > PX_LOOP_AUDIT_CAPACITY) n = PX_LOOP_AUDIT_CAPACITY;
    if (n == 0) return 0;

    px_loop_audit_entry* entries =
        (px_loop_audit_entry*)malloc((size_t)n * sizeof(px_loop_audit_entry));
    if (!entries) return 0;

    for (int i = 0; i < n; i++) {
        if (!audit_read_recent(loop, n - 1 - i, &entries[i])) {
            n = i;
            break;
        }
    }

    int replayed = 0;
    for (int i = 0; i < n; i++) {
        /* v0.6: clear the bound perception's cache at the start of
         * each replay iteration (scoped, matching step semantics). */
        px__perception_clear_cache(loop->perception);

        if (entries[i].closure_triggered) {
            /* v0.10.3 (ADR-0084): re-trigger with THIS entry's
             * payload — the capture taken at its trigger time. The
             * pre-ADR-0084 form used px_closure_last_intent, which
             * replayed A,B,C as C,C,C (the last payload for every
             * entry); the recorded intent stream replays each entry
             * with its own payload, in chronological order. */
            /* THE BAND RECORD: a replayed step is a move (replay is
             * history walked again — the band's own idiom). */
            px_tape_append(px__band(), "loop.replay_step", NULL, NULL, 0,
                           PX_TAPE_ACTOR_MACHINE);
            unsigned char* cap = NULL;
            size_t cap_sz = 0;
            cap_read_recent(loop, n - 1 - i, &cap, &cap_sz);
            if (cap && cap_sz > 0) {
                px_closure_trigger(loop->closure, cap, cap_sz);
            } else {
                px_closure_trigger(loop->closure, NULL, 0);
            }
            /* closure_trigger → action → estimate_set → auto-invoke
             * fires dependent perceptions. We do NOT call invoke_all
             * for closure_triggered entries to avoid double-firing
             * the perception in the same turn. */
        } else {
            /* View-only iteration — no closure trigger, no auto-
             * invoke; fire ONLY the bound perception (the v0.6
             * scope retirement's replay leg). */
            if (loop->perception) {
                px_perception_invoke_single(loop->perception);
            }
        }
        replayed++;
    }

    free(entries);
    return replayed;
}

void px_loop_audit_clear(px_loop* loop) {
    if (!loop) return;
    for (int i = 0; i < PX_LOOP_AUDIT_CAPACITY; i++) {
        free(loop->cap_data[i]);   /* v0.10.3: the capture ring */
        loop->cap_data[i] = NULL;
        loop->cap_size[i] = 0;
    }
    loop->audit_count = 0;
    loop->audit_head = 0;
    memset(loop->audit, 0,
           (size_t)PX_LOOP_AUDIT_CAPACITY * sizeof(px_loop_audit_entry));
}

void px_loop_mark_breakdown(px_loop* loop, int transition, const char* reason) {
    if (!loop) return;
    loop->pending_breakdown_transition = (transition > 0) - (transition < 0);
    (void)reason;
}
