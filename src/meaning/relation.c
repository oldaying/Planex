/* relation.c — split out of planex_surface.c (ADR-0092); PLANE 2 · MEANING: this file owns acts → structure — pure folds, no clock, no I/O
 * (ADR-0094). The section banner below is the monolith's
 * port-of-origin citation, carried over verbatim. */
#include "meaning_internal.h"  /* plane 2 (ADR-0094) */
#include <stdio.h>
#include <stdlib.h>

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
        px_tape_append(px__band(), "graph.new", payload, NULL,
                       0, PX_TAPE_ACTOR_HUMAN);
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
    px_tape_append(px__band(), "relation.declare", payload, NULL, 0,
                   PX_TAPE_ACTOR_HUMAN);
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
            px_tape_append(px__band(), "relation.retire", payload, NULL, 0,
                           PX_TAPE_ACTOR_HUMAN);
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
