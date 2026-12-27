/* estimate.c — split out of planex_surface.c (ADR-0092); PLANE 2 · MEANING: this file owns acts → structure — pure folds, no clock, no I/O
 * (ADR-0094). The section banner below is the monolith's
 * port-of-origin citation, carried over verbatim. */
#include "meaning_internal.h"  /* plane 2 (ADR-0094) */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

/* ============================================================
 * §2 Estimate — ports src/estimate.c (gates 1–3 locked the time
 * function, the easing curve, the derivation table, the confidence
 * stream, the snapshot path, the redo fork; battery C-laws lock the
 * rest). The estimate object keeps its shipping fields (observers,
 * animation, prediction, derived state) — the OBSERVABLE semantics
 * are the contract — and every value-setting move (set / animate
 * finalize) appends to the band: the estimate's history is the
 * band's history for that estimate.
 * ============================================================ */

typedef struct px_observer {
    px_estimate_observer fn;
    void*                user;
    struct px_observer*  next;
} px_observer;

static void notify(px_estimate* e);
static void derived_on_source_changed(px_estimate* src, void* user);

typedef struct {
    px_derive_fn    fn;
    void*           user;
    px_estimate**   sources;
    int             n_sources;
    int             capacity;
    px_estimate*    self;
} px_derived_state;

struct px_estimate {
    double      value;
    double      confidence;
    bool        has_prediction;
    double      predicted_value;
    double      prediction_tolerance;
    double      last_surprise;
    bool        animating;
    double      duration_ms;
    double      from_value;
    double      to_value;
    double      start_time_ms;
    px_observer* observers;
    px_derived_state* derived;
    bool        recomputing;
    const px_estimate_schema* schema;
};

/* Live-estimate registry (undo safety; the shipping discipline). */
typedef struct px_estimate_reg_node {
    px_estimate*                 e;
    struct px_estimate_reg_node* next;
} px_estimate_reg_node;

static px_estimate_reg_node* g_estimate_reg = NULL;
static int                   g_estimate_reg_count = 0;

/* v7 (ADR-0094): plane 2's changed-listener slot. Armed by plane 3
 * (perception.c arms it on registry join) so px_estimate_set never
 * calls upward. NULL = nobody is listening (the old invoke was a
 * no-op in exactly those cases). */
static void (*g_changed_listener)(px_estimate*) = NULL;

bool px__estimate_is_live(const void* p) {
    if (!p) return false;
    for (px_estimate_reg_node* n = g_estimate_reg; n; n = n->next) {
        if ((const void*)n->e == p) return true;
    }
    return false;
}

bool px_is_estimate(const void* node) {
    return px__estimate_is_live(node);
}

px_estimate* px_estimate_new(double value, double confidence) {
    px_estimate* e = (px_estimate*)calloc(1, sizeof(px_estimate));
    if (!e) return NULL;
    e->value         = value;
    e->confidence     = confidence;

    px_estimate_reg_node* node =
        (px_estimate_reg_node*)calloc(1, sizeof(px_estimate_reg_node));
    if (!node) {
        free(e);
        return NULL;
    }
    node->e     = e;
    node->next  = g_estimate_reg;
    g_estimate_reg = node;
    g_estimate_reg_count++;

    /* THE BAND RECORD: an estimate entering the world is a move. */
    char payload[64];
    snprintf(payload, sizeof payload, "{\"new\":%g,\"conf\":%g}",
                     value, confidence);
    px_tape_append(px__band(), "estimate.new",
                    payload, NULL, 0, PX_TAPE_ACTOR_HUMAN);
    return e;
}

void px_estimate_free(px_estimate* e) {
    if (!e) return;

    px_estimate_reg_node** pp = &g_estimate_reg;
    while (*pp) {
        if ((*pp)->e == e) {
            px_estimate_reg_node* to_free = *pp;
            *pp = to_free->next;
            free(to_free);
            g_estimate_reg_count--;
            break;
        }
        pp = &((*pp)->next);
    }

    px_observer* o = e->observers;
    while (o) {
        px_observer* next = o->next;
        free(o);
        o = next;
    }
    if (e->derived) {
        px_derived_state* st = e->derived;
        for (int i = 0; i < st->n_sources; i++) {
            if (px__estimate_is_live(st->sources[i])) {
                px_estimate_unobserve(st->sources[i],
                                      derived_on_source_changed, e);
            }
        }
        free(st->sources);
        free(st);
    }
    /* THE BAND RECORD: leaving the world is a move too. */
    px_tape_append(px__band(), "estimate.free", NULL, NULL, 0, PX_TAPE_ACTOR_HUMAN);
    free(e);
}

double px_estimate_value(const px_estimate* e) {
    if (!e) return 0.0;
    return e->value;
}

double px_estimate_confidence(const px_estimate* e) {
    return e ? e->confidence : 0.0;
}

static void notify(px_estimate* e) {
    for (px_observer* o = e->observers; o; o = o->next) {
        o->fn(e, o->user);
    }
}

void px_estimate_advance(px_estimate* e, double t_ms) {
    if (!e || !e->animating) return;
    double elapsed = t_ms - e->start_time_ms;
    if (elapsed >= e->duration_ms) {
        e->animating = false;
        e->value = e->to_value;
        notify(e);
        /* THE BAND RECORD: the animation's final landing is a move
         * (the gate-1 easing-curve contract: finalize fires the
         * observers; the band records the landing). */
        char payload[64];
        snprintf(payload, sizeof payload, "{\"landed\":%g}",
                         e->to_value);
        px_tape_append(px__band(), "estimate.finalize", payload, NULL,
                       0, PX_TAPE_ACTOR_HUMAN);
    } else if (elapsed >= 0) {
        e->value = px_estimate_sample(e, elapsed);
    }
}

void px_estimate_set(px_estimate* e, double value, double confidence) {
    if (!e) return;
    e->animating  = false;
    e->value      = value;
    e->confidence = confidence;

    if (e->has_prediction) {
        double tol = e->prediction_tolerance > 0 ? e->prediction_tolerance : 1.0;
        e->last_surprise = fabs(value - e->predicted_value);
        e->confidence = confidence * exp(-e->last_surprise / tol);
        e->has_prediction = false;
    } else {
        e->last_surprise = 0.0;
    }

    /* THE BAND RECORD: every observable value change is a move. This
     * is the estimate's full history on the band — the query "what
     * did this estimate hold at seq S" is a fold away. */
    {
        char payload[80];
        snprintf(payload, sizeof payload,
                         "{\"v\":%.17g,\"conf\":%.17g}", value, confidence);
        px_tape_append(px__band(), "estimate.set", payload, NULL,
                       0, PX_TAPE_ACTOR_HUMAN);
    }

    notify(e);

    /* v7 (ADR-0094): the perception trigger is now INVERTED. Plane 2
     * no longer calls plane 3 (px_perception_invoke_for_estimate was
     * an upward call — the one-way rule's largest standing violation).
     * Plane 2 exposes a listener slot; plane 3 arms it in
     * px_perception_new. Semantics are strictly equivalent: when the
     * registry holds no perception for this estimate, the old call
     * was a no-op and the new notification is too. */
    if (g_changed_listener) {
        g_changed_listener(e);
    }
}

/* The plane-2 listener slot (armed by plane 3's perception registry;
 * see meaning_internal.h — the one-way rule's seam). */
void (*px__estimate_changed_listener(void))(px_estimate*) {
    return g_changed_listener;
}

void px__estimate_set_changed_listener(void (*fn)(px_estimate*)) {
    g_changed_listener = fn;
}

void px_estimate_predict(px_estimate* e, double expected, double tolerance) {
    if (!e) return;
    e->has_prediction      = true;
    e->predicted_value     = expected;
    e->prediction_tolerance = tolerance;
}

double px_estimate_surprise(const px_estimate* e) {
    return e ? e->last_surprise : 0.0;
}

void px_estimate_set_schema(px_estimate* e, const px_estimate_schema* s) {
    if (!e) return;
    e->schema = s;
}

const px_estimate_schema* px_estimate_schema_of(const px_estimate* e) {
    return e ? e->schema : NULL;
}

const char* px_value_kind_name(px_value_kind k) {
    switch (k) {
        case PX_VAL_INT:     return "INT";
        case PX_VAL_DOUBLE:  return "DOUBLE";
        case PX_VAL_PERCENT: return "PERCENT";
        case PX_VAL_BOOL:    return "BOOL";
        case PX_VAL_TEXT:    return "TEXT";
        case PX_VAL_NONE:
        default:             return "NONE";
    }
}

static void kind_default_print(px_value_kind kind, double v,
                               char* out, size_t out_size) {
    if (!out || out_size == 0) return;
    switch (kind) {
        case PX_VAL_INT:
            snprintf(out, out_size, "%ld", (long)v);
            break;
        case PX_VAL_DOUBLE:
            snprintf(out, out_size, "%.2f", v);
            break;
        case PX_VAL_PERCENT:
            snprintf(out, out_size, "%.0f%%", v);
            break;
        case PX_VAL_BOOL:
            snprintf(out, out_size, "%s", (v != 0.0) ? "on" : "off");
            break;
        case PX_VAL_TEXT:
            snprintf(out, out_size, "<text:%.0f>", v);
            break;
        case PX_VAL_NONE:
        default:
            snprintf(out, out_size, "%s", "<untyped value>");
            break;
    }
}

void px_estimate_describe(const px_estimate* e, char* out, size_t out_size) {
    if (!out || out_size == 0) return;
    if (!e) {
        snprintf(out, out_size, "<null estimate>");
        return;
    }
    if (e->schema && e->schema->print) {
        e->schema->print(e->value, out, out_size);
        return;
    }
    kind_default_print(e->schema ? e->schema->kind : PX_VAL_NONE,
                       e->value, out, out_size);
}

static bool kind_default_equal(px_value_kind kind, double a, double b) {
    switch (kind) {
        case PX_VAL_DOUBLE:
            return fabs(a - b) < 1e-9;
        case PX_VAL_INT:
        case PX_VAL_PERCENT:
        case PX_VAL_BOOL:
        case PX_VAL_TEXT:
            return a == b;
        case PX_VAL_NONE:
        default:
            return false;
    }
}

bool px_estimate_value_equal(const px_estimate* a, const px_estimate* b) {
    if (!a || !b || !a->schema || !b->schema) return false;
    if (a->schema->kind != b->schema->kind)   return false;
    if (a->schema->equal)  return a->schema->equal(a->value, b->value);
    if (b->schema->equal)  return b->schema->equal(a->value, b->value);
    return kind_default_equal(a->schema->kind, a->value, b->value);
}

void px_estimate_animate(px_estimate* e, double target, double duration_ms) {
    if (!e || duration_ms <= 0) {
        if (e) px_estimate_set(e, target, e->confidence);
        return;
    }
    if (e->animating) {
        e->from_value = px_estimate_sample(e, px_now_ms() - e->start_time_ms);
    } else {
        e->from_value = e->value;
    }
    e->animating     = true;
    e->duration_ms   = duration_ms;
    e->to_value      = target;
    e->start_time_ms = px_now_ms();

    /* THE BAND RECORD: the trajectory's declaration is a move. */
    char payload[96];
    snprintf(payload, sizeof payload,
                     "{\"from\":%.17g,\"to\":%.17g,\"dur\":%.17g}",
                     e->from_value, target, duration_ms);
    px_tape_append(px__band(), "estimate.animate", payload, NULL,
                   0, PX_TAPE_ACTOR_HUMAN);
}

double px_estimate_sample(const px_estimate* e, double t_ms) {
    if (!e) return 0.0;
    if (!e->animating) return e->value;

    double progress = (e->duration_ms > 0) ? (t_ms / e->duration_ms) : 1.0;
    if (progress < 0.0) progress = 0.0;
    if (progress > 1.0) progress = 1.0;

    /* ease-out quadratic: 1 - (1-p)^2 — the gate-1 byte-equal curve. */
    double eased = 1.0 - (1.0 - progress) * (1.0 - progress);
    return e->from_value + (e->to_value - e->from_value) * eased;
}

bool px_estimate_is_animating(const px_estimate* e) {
    if (!e) return false;
    return e->animating;
}

double px_estimate_now(const px_estimate* e) {
    if (!e) return 0.0;
    return e->value;
}

void px_estimate_observe(px_estimate* e, px_estimate_observer fn, void* user) {
    if (!e || !fn) return;
    px_observer* o = (px_observer*)malloc(sizeof(px_observer));
    if (!o) return;
    o->fn   = fn;
    o->user = user;
    o->next = e->observers;
    e->observers = o;
}

bool px_estimate_unobserve(px_estimate* e, px_estimate_observer fn, void* user) {
    if (!e || !fn) return false;
    px_observer** pp = &e->observers;
    while (*pp) {
        if ((*pp)->fn == fn && (*pp)->user == user) {
            px_observer* dead = *pp;
            *pp = dead->next;
            free(dead);
            return true;
        }
        pp = &(*pp)->next;
    }
    return false;
}

/* Derived machinery — the shipping cycle detection + depth
 * accounting, band-native only in that recompute appends a move. */
static int g_px_derive_depth      = 0;
static int g_px_derive_depth_peak = 0;

int px_derive_depth_peak(void) {
    return g_px_derive_depth_peak;
}

void px_derive_depth_reset(void) {
    g_px_derive_depth_peak = 0;
}

void px_derived_recompute(px_estimate* derived) {
    if (!derived || !derived->derived) return;
    if (derived->recomputing) return;
    derived->recomputing = true;

    g_px_derive_depth++;
    if (g_px_derive_depth > g_px_derive_depth_peak) {
        g_px_derive_depth_peak = g_px_derive_depth;
    }

    px_derived_state* st = derived->derived;
    double new_value = st->fn(st->sources, st->n_sources, st->user);
    px_estimate_set(derived, new_value, derived->confidence);

    g_px_derive_depth--;
    derived->recomputing = false;
}

static void derived_on_source_changed(px_estimate* src, void* user) {
    (void)src;
    px_estimate* derived = (px_estimate*)user;
    px_derived_recompute(derived);
}

px_estimate* px_derived_new(px_derive_fn fn, void* user,
                             px_estimate** sources, int n_sources) {
    if (!fn || !sources || n_sources <= 0) return NULL;

    px_estimate* e = px_estimate_new(0, 1.0);
    if (!e) return NULL;

    px_derived_state* st = (px_derived_state*)calloc(1, sizeof(px_derived_state));
    if (!st) {
        px_estimate_free(e);
        return NULL;
    }
    st->fn = fn;
    st->user = user;
    st->n_sources = n_sources;
    st->capacity = n_sources;
    st->self = e;

    st->sources = (px_estimate**)malloc((size_t)n_sources * sizeof(px_estimate*));
    if (!st->sources) {
        free(st);
        px_estimate_free(e);
        return NULL;
    }
    memcpy(st->sources, sources, (size_t)n_sources * sizeof(px_estimate*));

    e->derived = st;

    for (int i = 0; i < n_sources; i++) {
        px_estimate_observe(sources[i], derived_on_source_changed, e);
    }

    px_derived_recompute(e);
    return e;
}

px_estimate* px_derived_new_dynamic(px_derive_fn fn, void* user) {
    if (!fn) return NULL;

    px_estimate* e = px_estimate_new(0, 1.0);
    if (!e) return NULL;

    px_derived_state* st = (px_derived_state*)calloc(1, sizeof(px_derived_state));
    if (!st) {
        px_estimate_free(e);
        return NULL;
    }
    st->fn = fn;
    st->user = user;
    st->n_sources = 0;
    st->capacity = 0;
    st->sources = NULL;
    st->self = e;

    e->derived = st;
    px_derived_recompute(e);
    return e;
}

int px_derived_add_source(px_estimate* derived, px_estimate* source) {
    if (!derived || !derived->derived || !source) return -1;
    px_derived_state* st = derived->derived;

    if (st->n_sources >= st->capacity) {
        int new_cap = st->capacity == 0 ? 4 : st->capacity * 2;
        px_estimate** new_arr = (px_estimate**)realloc(st->sources,
            (size_t)new_cap * sizeof(px_estimate*));
        if (!new_arr) return -1;
        st->sources = new_arr;
        st->capacity = new_cap;
    }

    st->sources[st->n_sources++] = source;
    px_estimate_observe(source, derived_on_source_changed, derived);

    px_derived_recompute(derived);
    return 0;
}

int px_derived_remove_source(px_estimate* derived, px_estimate* source) {
    if (!derived || !derived->derived || !source) return -1;
    px_derived_state* st = derived->derived;

    int found = -1;
    for (int i = 0; i < st->n_sources; i++) {
        if (st->sources[i] == source) {
            found = i;
            break;
        }
    }
    if (found < 0) return -1;

    for (int i = found; i < st->n_sources - 1; i++) {
        st->sources[i] = st->sources[i + 1];
    }
    st->n_sources--;

    px_estimate_unobserve(source, derived_on_source_changed, derived);
    px_derived_recompute(derived);
    return 0;
}

int px_derived_source_count(const px_estimate* derived) {
    if (!derived || !derived->derived) return 0;
    return derived->derived->n_sources;
}

/* ============================================================
 * M3 (ADR-0095): behavior/event typing — the Estimate family is
 * the behavior container. The sample face is ledger-free (no band
 * entry, tick-only causality); the event face is the value-setting
 * move typed as a record (px_estimate_set appends exactly one
 * entry; the record carries that entry's seq as its tick).
 * ============================================================ */

int px_estimate_sample_behavior(const px_estimate* e, long long tick,
                                px_state_record* out) {
    if (!e || !out) return -1;
    out->kind = PX_STATE_BEHAVIOR_SAMPLE;
    out->tick = tick;
    out->value = e->value;
    out->confidence = e->confidence;
    return 0;
}

int px_estimate_commit_event(px_estimate* e, double value, double confidence,
                             px_state_record* out) {
    if (!e || !out) return -1;
    px_estimate_set(e, value, confidence);   /* appends estimate.set */
    out->kind = PX_STATE_EVENT;
    out->tick = (long long)px_tape_head(px__band());   /* seq of the entry just appended */
    out->value = e->value;
    out->confidence = e->confidence;
    return 0;
}
