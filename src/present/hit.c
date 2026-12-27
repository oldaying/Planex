/* hit.c — split out of planex_surface.c (ADR-0092); PLANE 3 · PRESENT: this file owns structure → pixels/input — derived, rebuildable, the only plane that talks to the OS
 * (ADR-0094). The section banner below is the monolith's
 * port-of-origin citation, carried over verbatim. */
#include "present_internal.h"    /* plane 3 (ADR-0094) */
#include "meaning_internal.h"  /* hit walks relation's afford edges */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* ============================================================
 * §8 Hit / region / afford — ports src/hit.c (gate 8's Q1–Q5
 * lockstep; gate 9's layout contract text). The registries and
 * z-order / focus-ring walks are the observable; AFFORDS queries
 * fold the band's edge entries through the same graph object.
 * ============================================================ */

#define PX_REGION_LABEL_MAX 64

struct px_region {
    px_rect rect;
    char    label[PX_REGION_LABEL_MAX];
};

typedef struct px_region_node {
    px_region*               r;
    struct px_region_node*   next;
} px_region_node;

static px_region_node* g_regions = NULL;
static int             g_region_count = 0;

px_region* px_region_new(px_rect r, const char* label) {
    px_region* reg = (px_region*)calloc(1, sizeof(px_region));
    if (!reg) return NULL;
    reg->rect = r;
    if (label) {
        strncpy(reg->label, label, PX_REGION_LABEL_MAX - 1);
        reg->label[PX_REGION_LABEL_MAX - 1] = 0;
    }

    px_region_node* node = (px_region_node*)calloc(1, sizeof(px_region_node));
    if (!node) {
        free(reg);
        return NULL;
    }
    node->r = reg;
    node->next = g_regions;
    g_regions = node;
    g_region_count++;
    return reg;
}

void px_region_free(px_region* r) {
    if (!r) return;
    px_region_node** pp = &g_regions;
    while (*pp) {
        if ((*pp)->r == r) {
            px_region_node* to_free = *pp;
            *pp = to_free->next;
            free(to_free);
            g_region_count--;
            break;
        }
        pp = &((*pp)->next);
    }
    free(r);
}

px_rect px_region_rect(const px_region* r) {
    px_rect empty = { 0, 0, 0, 0 };
    return r ? r->rect : empty;
}

const char* px_region_label(const px_region* r) {
    return r ? r->label : NULL;
}

void px_region_set_rect(px_region* r, px_rect rect) {
    if (r) r->rect = rect;
}

static bool region_contains(const px_region* r, double x, double y) {
    return x >= r->rect.x && x < r->rect.x + r->rect.w &&
           y >= r->rect.y && y < r->rect.y + r->rect.h;
}

px_region* px_region_at(double x, double y) {
    for (px_region_node* node = g_regions; node; node = node->next) {
        if (region_contains(node->r, x, y)) return node->r;
    }
    return NULL;
}

px_closure* px_afford_at(px_graph* g, double x, double y) {
    if (!g) return NULL;

    px_region* top = px_region_at(x, y);
    if (!top) return NULL;

    px_node_list list = px_query(g, top, PX_REL_AFFORDS);
    px_closure* result = NULL;
    for (int i = 0; i < list.count; i++) {
        if (list.items[i] && px_is_closure(list.items[i])) {
            result = (px_closure*)list.items[i];
            break;
        }
    }
    px_node_list_free(&list);
    return result;
}

px_closure* px_afford_compile(px_graph* g, double x, double y,
                              int button, px_pointer_intent* out) {
    if (out) memset(out, 0, sizeof(*out));
    if (!g || !out) return NULL;

    px_closure* c = px_afford_at(g, x, y);
    if (!c) return NULL;

    px_region* top = px_region_at(x, y);
    if (!top) return NULL;

    out->x = x;
    out->y = y;
    out->button = button;
    strncpy(out->region, px_region_label(top), PX_REGION_LABEL_MAX - 1);
    out->region[PX_REGION_LABEL_MAX - 1] = 0;

    /* M5 pilot (ADR-0095 Leg C): the click is a typed command request —
     * the Genera presentation discipline, kernel-graded. The hit lands
     * on the band as an entry carrying WHAT was hit (the region label,
     * the afforded closure's goal) alongside the coordinates: a click
     * on a typed object, not a bare coordinate. The entry is the
     * auditability half of typed presentations — the afford compiler
     * already routes the interaction; now the record says what it hit. */
    {
        char payload[160];
        snprintf(payload, sizeof payload,
                 "{\"region\":\"%.48s\",\"goal\":\"%.48s\",\"x\":%.1f,\"y\":%.1f,\"btn\":%d}",
                 px_region_label(top),
                 px_closure_goal(c) ? px_closure_goal(c) : "",
                 x, y, button);
        px_tape_append(px__band(), "hit.afford", payload, NULL, 0,
                       PX_TAPE_ACTOR_HUMAN);
    }
    return c;
}

static bool region_is_focusable(px_graph* g, px_region* r) {
    return px_region_affords_closure(g, r) ||
           px_region_affords_process(g, r);
}

bool px_region_affords_closure(px_graph* g, const px_region* r) {
    if (!g || !r) return false;
    px_node_list list = px_query(g, (void*)r, PX_REL_AFFORDS);
    bool focusable = false;
    for (int i = 0; i < list.count; i++) {
        if (list.items[i] && px_is_closure(list.items[i])) {
            focusable = true;
            break;
        }
    }
    px_node_list_free(&list);
    return focusable;
}

static px_region* focus_ring_walk(px_graph* g, px_region* from, int offset) {
    if (!g) return NULL;

    int n = g_region_count;
    if (n <= 0) return NULL;
    px_region** ring = (px_region**)calloc((size_t)n, sizeof(px_region*));
    if (!ring) return NULL;

    int count = 0;
    for (px_region_node* node = g_regions; node; node = node->next) {
        if (region_is_focusable(g, node->r)) ring[count++] = node->r;
    }
    if (count == 0) { free(ring); return NULL; }
    for (int i = 0; i < count / 2; i++) {
        px_region* tmp   = ring[i];
        ring[i]          = ring[count - 1 - i];
        ring[count - 1 - i] = tmp;
    }

    int at = -1;
    if (from) {
        for (int i = 0; i < count; i++) {
            if (ring[i] == from) { at = i; break; }
        }
    }
    if (at < 0) {
        px_region* head = ring[0];
        free(ring);
        return head;
    }

    int idx = at + offset;
    idx %= count;
    if (idx < 0) idx += count;

    px_region* result = ring[idx];
    free(ring);
    return result;
}

px_region* px_afford_focus_first(px_graph* g) {
    return focus_ring_walk(g, NULL, 0);
}

px_region* px_afford_focus_next(px_graph* g, px_region* from) {
    return focus_ring_walk(g, from, +1);
}

px_region* px_afford_focus_prev(px_graph* g, px_region* from) {
    return focus_ring_walk(g, from, -1);
}

px_closure* px_afford_compile_focus(px_graph* g, px_region* focused,
                                    int key, px_key_intent* out) {
    if (out) memset(out, 0, sizeof(*out));
    if (!g || !out) return NULL;
    if (!focused || !region_is_focusable(g, focused)) return NULL;

    px_node_list list = px_query(g, focused, PX_REL_AFFORDS);
    px_closure* result = NULL;
    for (int i = 0; i < list.count; i++) {
        if (list.items[i] && px_is_closure(list.items[i])) {
            result = (px_closure*)list.items[i];
            break;
        }
    }
    px_node_list_free(&list);
    if (!result) return NULL;

    out->key = key;
    strncpy(out->region, px_region_label(focused), PX_REGION_LABEL_MAX - 1);
    out->region[PX_REGION_LABEL_MAX - 1] = 0;
    return result;
}

px_interaction* px_afford_compile_focus_process(px_graph* g,
                                                 px_region* focused,
                                                 int key,
                                                 px_adjust_intent* out) {
    if (out) memset(out, 0, sizeof(*out));
    if (!g || !out) return NULL;
    if (!focused || !region_is_focusable(g, focused)) return NULL;

    px_node_list list = px_query(g, focused, PX_REL_AFFORDS);
    px_interaction* result = NULL;
    for (int i = 0; i < list.count; i++) {
        if (list.items[i] && px_is_interaction(list.items[i])) {
            result = (px_interaction*)list.items[i];
            break;
        }
    }
    px_node_list_free(&list);
    if (!result) return NULL;

    out->key = key;
    strncpy(out->region, px_region_label(focused), PX_REGION_LABEL_MAX - 1);
    out->region[PX_REGION_LABEL_MAX - 1] = 0;
    return result;
}

bool px_region_affords_process(px_graph* g, const px_region* r) {
    if (!g || !r) return false;
    px_node_list list = px_query(g, (void*)r, PX_REL_AFFORDS);
    bool affords = false;
    for (int i = 0; i < list.count; i++) {
        if (list.items[i] && px_is_interaction(list.items[i])) {
            affords = true;
            break;
        }
    }
    px_node_list_free(&list);
    return affords;
}

px_region* px_region_first(void) {
    return g_regions ? g_regions->r : NULL;
}

px_region* px_region_next(const px_region* r) {
    if (!r) return g_regions ? g_regions->r : NULL;

    for (px_region_node* node = g_regions; node; node = node->next) {
        if (node->r == r) {
            return node->next ? node->next->r : NULL;
        }
    }
    return g_regions ? g_regions->r : NULL;
}

px_interaction* px_afford_compile_process(px_graph* g, double x, double y,
                                          int button, px_drag_intent* out) {
    if (out) memset(out, 0, sizeof(*out));
    if (!g || !out) return NULL;

    px_region* top = px_region_at(x, y);
    if (!top) return NULL;

    px_node_list list = px_query(g, top, PX_REL_AFFORDS);
    px_interaction* result = NULL;
    for (int i = 0; i < list.count; i++) {
        if (list.items[i] && px_is_interaction(list.items[i])) {
            result = (px_interaction*)list.items[i];
            break;
        }
    }
    px_node_list_free(&list);
    if (!result) return NULL;

    out->x = x;
    out->y = y;
    out->button = button;
    strncpy(out->region, px_region_label(top), PX_REGION_LABEL_MAX - 1);
    out->region[PX_REGION_LABEL_MAX - 1] = 0;
    return result;
}

bool px_region_affords_estimate(px_graph* g, const px_region* r) {
    if (!g || !r) return false;
    px_node_list list = px_query(g, (void*)r, PX_REL_AFFORDS);
    bool affords = false;
    for (int i = 0; i < list.count; i++) {
        if (list.items[i] && px_is_estimate(list.items[i])) {
            affords = true;
            break;
        }
    }
    px_node_list_free(&list);
    return affords;
}

px_estimate* px_afford_compile_wheel(px_graph* g, double x, double y,
                                     int wheel_dy, int modifiers,
                                     px_wheel_intent* out) {
    if (out) memset(out, 0, sizeof(*out));
    if (!g || !out) return NULL;

    for (px_region_node* node = g_regions; node; node = node->next) {
        px_region* r = node->r;
        if (!r || !region_contains(r, x, y)) continue;

        px_node_list list = px_query(g, (void*)r, PX_REL_AFFORDS);
        px_estimate* hit = NULL;
        for (int i = 0; i < list.count; i++) {
            if (list.items[i] && px_is_estimate(list.items[i])) {
                hit = (px_estimate*)list.items[i];
                break;
            }
        }
        px_node_list_free(&list);
        if (hit) {
            out->delta = wheel_dy;
            out->modifiers = modifiers;
            strncpy(out->region, r->label, PX_REGION_LABEL_MAX - 1);
            out->region[PX_REGION_LABEL_MAX - 1] = 0;
            return hit;
        }
    }
    return NULL;
}

px_region* px_region_find_by_label(const char* label) {
    if (!label || !label[0]) return NULL;
    for (px_region_node* node = g_regions; node; node = node->next) {
        if (node->r && strcmp(node->r->label, label) == 0) {
            return node->r;
        }
    }
    return NULL;
}

/* The batch afford-forms scan — the shipping single-pass walker
 * (ADR-0032's performance leg), reproduced for afford_hints_demo
 * and scroll_list's per-frame hint paths. */
typedef struct {
    const void* key;
    unsigned    forms;
} px_forms_slot;

typedef struct {
    px_forms_slot* slots;
    int            cap;
    int            used;
} px_forms_table;

static unsigned forms_hash(const void* p) {
    uintptr_t v = (uintptr_t)p;
    return (unsigned)(((size_t)v * 2654435761u) >> 12u);
}

static void forms_add(px_forms_table* t, const void* node,
                      unsigned form) {
    if (!node || !form) return;
    if (t->used >= t->cap - 1) return;
    unsigned mask = (unsigned)t->cap - 1;
    unsigned i = forms_hash(node) & mask;
    while (t->slots[i].key && t->slots[i].key != node) {
        i = (i + 1) & mask;
    }
    if (!t->slots[i].key) {
        t->slots[i].key = node;
        t->used++;
    }
    t->slots[i].forms |= form;
}

static unsigned forms_classify(const void* node) {
    if (px_is_closure(node))     return PX_AFFORD_FORM_CLOSURE;
    if (px_is_interaction(node)) return PX_AFFORD_FORM_PROCESS;
    if (px_is_estimate(node))    return PX_AFFORD_FORM_ESTIMATE;
    return PX_AFFORD_FORM_NONE;
}

static void forms_edge(void* a, void* b, void* actor, void* user) {
    (void)actor;
    px_forms_table* t = (px_forms_table*)user;
    unsigned fa = forms_classify(a);
    unsigned fb = forms_classify(b);
    if (fb) forms_add(t, a, fb);
    if (fa) forms_add(t, b, fa);
}

int px_afford_forms_scan(px_graph* g, px_afford_report_fn report,
                         void* user) {
    if (!g || !report || g_region_count <= 0) return 0;

    int bound = g_region_count + px_graph_count(g);
    unsigned cap = 16u;
    while ((int)cap < bound * 2) cap *= 2u;

    px_forms_table t;
    t.slots = (px_forms_slot*)calloc((size_t)cap, sizeof(px_forms_slot));
    if (!t.slots) return -1;
    t.cap = cap;
    t.used = 0;

    px__edges_each(g, PX_REL_AFFORDS, forms_edge, &t);

    int reported = 0;
    for (px_region_node* node = g_regions; node; node = node->next) {
        px_region* r = node->r;
        if (!r) continue;
        unsigned mask = (unsigned)t.cap - 1;
        unsigned i = forms_hash(r) & mask;
        while (t.slots[i].key) {
            if (t.slots[i].key == (const void*)r) {
                report(r, t.slots[i].forms, user);
                reported++;
                break;
            }
            i = (i + 1) & mask;
        }
    }
    free(t.slots);
    return reported;
}
