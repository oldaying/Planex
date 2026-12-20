/*
 * planex_surface.c — the v6-backed public surface (ADR-0055 Stage 2's
 * second arm).
 *
 * WHAT THIS IS: the SAME public API (include/planex/planex.h, not a
 * line changed) implemented on the v6 tape kernel's band. The kernel-
 * semantics API family — relation graph, estimate (time/uncertainty/
 * derivation), closure lifecycle, perception registry, undo/redo,
 * feedback loop, interaction phase machine, hit/region/afford, layout
 * — compiles against v6/src/tape_kernel.c and the band's own laws.
 * The platform faces (fb, font, a11y, app, window backends) stay the
 * shipping sources on BOTH surfaces: the ADR-0053 adjudicated
 * boundary, respected, not rewritten.
 *
 * DESIGN (the window's own honesty): this surface is a fresh port
 * whose correctness claim rests on TWO instruments — the stratum's
 * differential record (gates 1–9, battery 108, eleven instruments)
 * and the identical-output gate (make SURFACE=v6 check-examples vs
 * the shipping run, per-example normalized diff, CI's 16th gate).
 * The port lines were not individually human-reviewed; that is the
 * Stage-0 gap's honest price, paid inside the window (ADR-0055 Known
 * issues, first entry).
 *
 * BAND DISCIPLINE (what "band-native" means here, per the stratum's
 * laws):
 *   - every MOVE is an append (declare/set/trigger/commit/cancel/
 *     undo/redo...) — the band is the who-did-what-when record;
 *   - every QUERY is a fold (px_query folds the edge entries;
 *     undo history lives on the band as entries, cursor walks back);
 *   - the kind predicates (px_is_estimate/closure/interaction) keep
 *     their pointer-identity registries — the band holds opaque
 *     endpoints and the registries answer "is this pointer alive
 *     and of kind K", unchanged from the shipping semantics the
 *     gates locked (gate 7 S1–S6, gate 8 Q1–Q5).
 *   - OBSERVABLE parity is the contract: every function reproduces
 *     the shipping surface's observable behavior (return values,
 *     callback order, string fields) — where the shipping source
 *     has a quirk the gates pinned (newest-first px_query; the
 *     last-declared-first afford rule; auto-invoke on set; the
 *     warn-once undo path), this surface reproduces the quirk.
 *
 * The file layout mirrors the shipping family order: relation →
 * estimate → closure → perception → undo → feedback → interaction →
 * hit/region/afford → layout. Each section cites the shipping
 * source it ports and the gate that locked its semantics.
 */
#define _POSIX_C_SOURCE 200809L

#include "surface_internal.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The surface's own band: the process-global kernel record. One tape
 * for the whole app (single-app single-threaded — the shipping
 * registries' own discipline). Moves append; queries fold; undo
 * walks the cursor back. Initialized lazily so the surface works
 * with zero setup, same as the shipping globals. */
/* The band factory lives in the split family's shared header
 * (surface_internal.h); this file defines it (exactly once for
 * the whole surface family — see the bottom of this file). */

/* Surface teardown (tests/examples run to process exit; the checker
 * tools and CI never need this, but a clean exit path exists). */
static V6Tape g_band;
static bool   g_band_up = false;

V6Tape* px__band(void) {
    if (!g_band_up) {
        v6_tape_init(&g_band, "planex_surface", NULL);
        g_band_up = true;
    }
    return &g_band;
}

void px__surface_shutdown(void);
void px__surface_shutdown(void) {
    if (g_band_up) {
        v6_tape_free(&g_band);
        g_band_up = false;
    }
}

/* ============================================================
 * §1 Relation graph — ports src/relation.c (gate 9's newest-first
 * order contract; hit.c:161 is the contract text on the shipping
 * side). The band holds the edge entries; the graph object the API
 * hands out is a handle whose edges ALSO append to the band —
 * one relation, one band entry, queries fold the entries.
 * ============================================================ */

struct px_relation {
    void*          a;
    px_rel_kind    kind;
    void*          b;
    px_actor*      actor;
    struct px_relation* next;   /* newest-first list order (px_declare prepends) */
};

struct px_graph {
    px_relation* head;
    int          count;
    long         serial;   /* band-edge ownership id (see px_declare_for) */
};

/* v0.7 Line 2: propagation accounting — every edge a fold examines
 * counts, same discipline as the shipping counter the audit reads. */
static unsigned long long g_px_edges_walked = 0;

unsigned long long px_relation_edges_walked(void) {
    return g_px_edges_walked;
}

/* Graph identity: the shipping API has multiple graphs; each gets a
 * serial so the band's edge entries name their owner graph (the
 * px_undeclare retire record must name the RIGHT graph's edge). */
static long g_graph_serial = 0;

px_graph* px_graph_new(void) {
    px_graph* g = (px_graph*)calloc(1, sizeof(px_graph));
    if (g) {
        g->serial = ++g_graph_serial;
        /* THE BAND RECORD: a graph entering the world is a move. */
        char payload[32];
        snprintf(payload, sizeof payload, "{\"graph\":%ld}",
                         g->serial);
        v6_tape_append(px__band(), "graph.new", payload, NULL,
                       0, V6_ACTOR_HUMAN);
    }
    return g;
}

void px_graph_free(px_graph* g) {
    if (!g) return;
    px_relation* r = g->head;
    while (r) {
        px_relation* next = r->next;
        free(r);
        r = next;
    }
    free(g);
}

int px_graph_count(const px_graph* g) {
    return g ? g->count : 0;
}

px_relation* px_declare_for(px_graph* g, void* a, px_rel_kind kind,
                            void* b, px_actor* actor) {
    if (!g || !a || !b) return NULL;
    if (kind < 0 || kind >= PX_REL_COUNT) return NULL;

    px_relation* r = (px_relation*)malloc(sizeof(px_relation));
    if (!r) return NULL;
    r->a      = a;
    r->kind   = kind;
    r->b      = b;
    r->actor  = actor;
    r->next   = g->head;
    g->head   = r;
    g->count++;

    /* THE BAND RECORD: one declare = one append (a move on the band).
     * The endpoints ride as JSON fields — the band's payload contract
     * is a JSON string (tape_kernel.c dup_str/payload_json), never a
     * raw struct memcpy. */
    char payload[96];
    snprintf(payload, sizeof payload,
                     "{\"kind\":%d,\"a\":%ld,\"b\":%ld,\"actor\":%ld,\"g\":%ld}",
                     (int)kind, (long)(intptr_t)a, (long)(intptr_t)b,
                     (long)(intptr_t)actor, g->serial);
    v6_tape_append(px__band(), "relation.declare", payload, NULL, 0,
                   V6_ACTOR_HUMAN);
    return r;
}

px_relation* px_declare(px_graph* g, void* a, px_rel_kind kind, void* b) {
    return px_declare_for(g, a, kind, b, NULL);
}

bool px_has_relation(px_graph* g, void* a, px_rel_kind kind, void* b) {
    if (!g || !a || !b) return false;
    for (px_relation* r = g->head; r; r = r->next) {
        g_px_edges_walked++;
        if (r->a == a && r->kind == kind && r->b == b) return true;
    }
    return false;
}

bool px_undeclare(px_graph* g, void* a, px_rel_kind kind, void* b) {
    if (!g || !a || !b) return false;
    px_relation** pp = &g->head;
    while (*pp) {
        g_px_edges_walked++;
        if ((*pp)->a == a && (*pp)->kind == kind && (*pp)->b == b) {
            px_relation* dead = *pp;
            *pp = dead->next;
            free(dead);
            g->count--;

            /* THE BAND RECORD of the retirement — a move, appended. */
            char payload[96];
            snprintf(payload, sizeof payload,
                              "{\"kind\":%d,\"a\":%ld,\"b\":%ld,\"g\":%ld}",
                              (int)kind, (long)(intptr_t)a,
                              (long)(intptr_t)b, g->serial);
            v6_tape_append(px__band(), "relation.retire", payload, NULL, 0,
                           V6_ACTOR_HUMAN);
            return true;
        }
        pp = &(*pp)->next;
    }
    return false;
}

px_node_list px_query(px_graph* g, void* node, px_rel_kind kind) {
    return px_query_for(g, node, kind, NULL);
}

px_node_list px_query_for(px_graph* g, void* node, px_rel_kind kind,
                          px_actor* actor) {
    px_node_list list = { NULL, 0 };
    if (!g || !node) return list;

    int cap = 0;
    for (px_relation* r = g->head; r; r = r->next) {
        g_px_edges_walked++;
        if (r->kind != kind) continue;
        if (r->actor != NULL && r->actor != actor) continue;
        if (r->a == node || r->b == node) cap++;
    }
    if (cap == 0) return list;

    list.items = (void**)malloc((size_t)cap * sizeof(void*));
    if (!list.items) return list;

    int i = 0;
    for (px_relation* r = g->head; r; r = r->next) {
        g_px_edges_walked++;
        if (r->kind != kind) continue;
        if (r->actor != NULL && r->actor != actor) continue;
        if (r->a == node) {
            list.items[i++] = r->b;
        } else if (r->b == node) {
            list.items[i++] = r->a;
        }
    }
    list.count = i;
    return list;
}

void px_node_list_free(px_node_list* list) {
    if (!list) return;
    free(list->items);
    list->items = NULL;
    list->count = 0;
}

int px__edges_each(px_graph* g, px_rel_kind kind,
                   void (*fn)(void* a, void* b, void* actor, void* user),
                   void* user) {
    if (!g || !fn) return 0;
    int n = 0;
    for (px_relation* r = g->head; r; r = r->next) {
        g_px_edges_walked++;
        if (r->kind != kind) continue;
        fn(r->a, r->b, r->actor, user);
        n++;
    }
    return n;
}

static const char* const k_rel_names[] = {
    "BESIDE", "DEPENDS_ON", "TRIGGERS", "VARIES_WITH", "AFFORDS",
    "CONTAINS", "WITHDRAWS_FOR", "PRESENTS_FOR", "INTERPRETS_AS", "COUNT",
};

const char* px_rel_kind_str(px_rel_kind k) {
    if (k < 0 || k >= PX_REL_COUNT) return "?";
    return k_rel_names[k];
}
