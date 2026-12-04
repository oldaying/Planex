/*
 * hit.c — Region + affordance query (the 6th canonical abstraction,
 * ADR-0017; landed in v0.6 as the prototype of ADR-0016; v0.7 Line 1
 * added the routing-side compile step, px_afford_compile)
 *
 * The missing compile step between PHYSICAL events and SEMANTIC intents.
 *
 * Before v0.6, px_app_run dispatched raw coordinates to on_click(x, y)
 * and every application hand-rolled its own hit testing
 * (counter_interactive.c's px_hit_region struct is user code, not
 * library code). The audit's D-A1 finding: "from 'where the user
 * clicked' to 'which Closure fires with what payload' is outsourced
 * to every app" — the translation segment of Norman's execution gulf
 * was outside the framework.
 *
 * The fix is not a new abstraction. Planex ALREADY has the right
 * vocabulary: PX_REL_AFFORDS ("a affords action b", Gibson via the
 * 6-tradition survey). A px_region is pure geometry data that lives
 * as the `a` node of an AFFORDS edge:
 *
 *     px_region* r = px_region_new(px_rect_make(20, 40, 280, 32), "inc");
 *     px_declare(g, r, PX_REL_AFFORDS, inc_closure);
 *     ...
 *     px_closure* c = px_afford_at(g, ev.x, ev.y);
 *     if (c) px_closure_trigger(c, &payload, sizeof(payload));
 *
 * Hit-testing IS an affordance query. The spatial model is data in
 * the Relation graph (queryable, constrainable — like everything
 * else); px_afford_at is just the reader.
 *
 * Registry semantics: like perceptions, regions are process-global.
 * Containment scans run most-recently-declared-first, so later
 * declarations stack "on top" (z-order by declaration order). Use
 * px_region_set_rect for re-layout — the object identity is stable
 * while the geometry moves.
 *
 * THREAD SAFETY: single-threaded, like the rest of Planex.
 */
#define _POSIX_C_SOURCE 200809L
#include "planex/planex.h"
#include <stdlib.h>
#include <string.h>

#ifdef _MSC_VER
#define px_strdup _strdup
#else
#define px_strdup strdup
#endif

/* Label capacity is public since v0.7 (px_pointer_intent embeds it);
 * defined in planex.h as PX_REGION_LABEL_MAX. */

struct px_region {
    px_rect rect;
    char    label[PX_REGION_LABEL_MAX];
};

/* Process-global registry (head = most recently declared = topmost). */
typedef struct px_region_node {
    px_region*               r;
    struct px_region_node*   next;
} px_region_node;

static px_region_node* g_regions = NULL;
static int             g_region_count = 0;

/* ============================================================
 * Lifecycle
 * ============================================================ */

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

/* ============================================================
 * Containment queries
 * ============================================================ */

static bool region_contains(const px_region* r, double x, double y) {
    return x >= r->rect.x && x < r->rect.x + r->rect.w &&
           y >= r->rect.y && y < r->rect.y + r->rect.h;
}

px_region* px_region_at(double x, double y) {
    /* Most-recently-declared first = topmost wins. */
    for (px_region_node* node = g_regions; node; node = node->next) {
        if (region_contains(node->r, x, y)) return node->r;
    }
    return NULL;
}

px_closure* px_afford_at(px_graph* g, double x, double y) {
    if (!g) return NULL;

    px_region* top = px_region_at(x, y);
    if (!top) return NULL;

    /* The affordance query: which closures does this region afford?
     * px_query matches both edge directions, so a (region AFFORDS
     * closure) declaration is found from either endpoint.
     *
     * v0.8 (Line 2): targets are FILTERED BY KIND. AFFORDS edges
     * may target closures (discrete acts) or interactions (drag
     * processes) — the closure form resolves only closure targets,
     * by px_is_closure identity. This also makes the code match
     * what its comment always claimed ("first closure wins"): the
     * pre-v0.8 code cast the first non-NULL target blindly, a
     * latent type confusion the process form would have tripped
     * over. Non-closure, non-interaction targets (an estimate on
     * an odd declaration) resolve nothing — safer than v0.8 too. */
    px_node_list list = px_query(g, top, PX_REL_AFFORDS);
    px_closure* result = NULL;
    for (int i = 0; i < list.count; i++) {
        if (list.items[i] && px_is_closure(list.items[i])) {
            /* px_query returns edges newest-first (px_declare
             * prepends), so the first closure target found is the
             * LAST declared — the pinned last-declared-first rule. */
            result = (px_closure*)list.items[i];
            break;
        }
    }
    px_node_list_free(&list);
    return result;
}

/* v0.7 Line 1: the routing-side compile step. Same resolution as
 * px_afford_at, but produces the full semantic payload the app
 * loop triggers the closure with. The label is EMBEDDED (not
 * pointed to) so the resulting intent is a value: it survives
 * px_closure_last_intent capture and px_closure_replay even if
 * the region is freed in between. Out is zeroed on miss so a
 * stale payload can never leak through the fallback path. */
px_closure* px_afford_compile(px_graph* g, double x, double y,
                              int button, px_pointer_intent* out) {
    if (out) memset(out, 0, sizeof(*out));
    if (!g || !out) return NULL;

    px_closure* c = px_afford_at(g, x, y);
    if (!c) return NULL;

    px_region* top = px_region_at(x, y);
    if (!top) return NULL; /* unreachable given afford_at's contract;
                            * kept defensive: registry could change
                            * between the two scans in a hostile caller */

    out->x = x;
    out->y = y;
    out->button = button;
    strncpy(out->region, px_region_label(top), PX_REGION_LABEL_MAX - 1);
    out->region[PX_REGION_LABEL_MAX - 1] = 0;
    return c;
}

/* ============================================================
 * v0.8 (Line 1) — the keyboard channel: focus ring + key compile
 *
 * The ring is DERIVED from what the app already declared: a
 * region is focusable iff it affords at least one closure. The
 * registry is a stack (head = newest), so creation order is the
 * stack read backward — the same list the z-order scan reads
 * forward. One registry, two honest projections: z-order (newest
 * first, for pointer containment) and focus order (oldest first,
 * for traversal). No layout-derived focus order: layout is
 * Perception's business, not Relation's.
 * ============================================================ */

/* Does this region afford at least one compiled form in `g`?
 * v0.8 (Line 2): kind-filtered to closures — Enter/Space compile
 * closures, and keyboard process-activation did not exist yet
 * (recorded in ADR-0021 CAVEATS).
 * v0.9 (ADR-0034): WIDENED — a closure OR a process puts the
 * region on the ring. The arrow channel compiles processes
 * through the focus (px_afford_compile_focus_process), so a
 * process-only region (the slider) is a keyboard stop; the
 * recorded exclusion is discharged. The Line 1 ring semantics
 * (creation order, wraparound) are unchanged — only membership
 * widens. A region affording NOTHING of either kind stays off
 * the ring (a4's pin, unchanged).
 *
 * Public since ADR-0030 as the closure-form sibling of
 * px_region_affords_process: the focus ring and the affordance
 * hint renderer read the SAME query — one rule, two honest
 * projections (a11y + pixels). */
static bool region_is_focusable(px_graph* g, px_region* r) {
    return px_region_affords_closure(g, r) ||
           px_region_affords_process(g, r);
}

/* The public closure-form affordance query. Mirrors
 * px_region_affords_process with the kind filter flipped — the
 * registry-backed px_is_closure predicate, never a type pun on
 * the void* node. */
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

/* Walk the ring in creation order. `from` NULL = start at head.
 * Returns the focusable region at ring offset `offset` counting
 * from `from` (may wrap); NULL if the ring is empty. offset is
 * signed: +1 = next, -1 = prev, 0 = `from`'s normalized position
 * (head when `from` is nowhere). */
static px_region* focus_ring_walk(px_graph* g, px_region* from, int offset) {
    if (!g) return NULL;

    /* Collect focusable regions; the registry walk yields
     * newest-first, so reverse in place to get CREATION order
     * (oldest first) — the ring's order. */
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

    /* Locate `from`. Nowhere — NULL, freed, or unfocusable —
     * resolves to the HEAD for either direction: the first Tab
     * (or Shift-Tab) from nowhere focuses the ring's first
     * region, matching px_afford_focus_first. */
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

    /* Signed walk with wraparound; the % count keeps it a ring. */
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

/* The keyboard compile: same resolution as a pointer compile —
 * the region's last-declared AFFORDS closure wins — but the
 * routing key is the FOCUS, not a position. The payload is a
 * value by the same construction as px_pointer_intent: the label
 * is embedded, so the intent survives capture and replay after
 * the region is freed. Miss zeroes the payload so a stale value
 * can never leak through the raw-key fallback. */
px_closure* px_afford_compile_focus(px_graph* g, px_region* focused,
                                    int key, px_key_intent* out) {
    if (out) memset(out, 0, sizeof(*out));
    if (!g || !out) return NULL;
    if (!focused || !region_is_focusable(g, focused)) return NULL;

    px_node_list list = px_query(g, focused, PX_REL_AFFORDS);
    px_closure* result = NULL;
    /* px_query returns edges newest-first (px_declare prepends),
     * so the FIRST closure target is the LAST declared — the same
     * last-declared-first rule px_afford_at applies (v0.8 Line 2:
     * kind-filtered; process targets never resolve as closures). */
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

/* ============================================================
 * v0.9 (ADR-0034) — the keyboard process form: the arrow
 * adjustment compile. The pointer process form's sibling with
 * the routing key flipped from position to focus — the
 * px_afford_compile_focus precedent (the keyboard channel's
 * spatial key IS the focus). One relation, two routing keys per
 * channel, one form per target kind: no second vocabulary.
 * ============================================================ */

px_interaction* px_afford_compile_focus_process(px_graph* g,
                                                 px_region* focused,
                                                 int key,
                                                 px_adjust_intent* out) {
    if (out) memset(out, 0, sizeof(*out));
    if (!g || !out) return NULL;
    if (!focused || !region_is_focusable(g, focused)) return NULL;

    /* The last-declared AFFORDS edge whose target is a live
     * px_interaction wins — the same rule and the same registry
     * predicates as px_afford_compile_process (px_query returns
     * newest-first, so the FIRST interaction target is the LAST
     * declared). The target's kind selects the form; the routing
     * key was the focus. */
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

    /* The value contract, same construction as every compile
     * product since px_pointer_intent: the label is EMBEDDED, so
     * the intent survives capture and replay after the region is
     * freed. The named key is payload — which arrow means what is
     * app semantics (the ADR-0031 unit-conversion split) — never
     * a routing key. Miss (above) zeroes the payload so a stale
     * value can never leak through the raw-key fallback. */
    out->key = key;
    strncpy(out->region, px_region_label(focused), PX_REGION_LABEL_MAX - 1);
    out->region[PX_REGION_LABEL_MAX - 1] = 0;
    return result;
}

/* ============================================================
 * v0.8 (Line 2) — the process form: drag-begin afford
 *
 * The SAME relation, the SECOND resolution form: an AFFORDS edge
 * whose target is a px_interaction resolves a pointer-down to a
 * PROCESS (the inert-trajectory machine), not to a one-shot
 * closure. Drag-ability becomes graph data — the L15b retire.
 *
 * The dual-form rule: when a region affords BOTH closures and a
 * process, the PROCESS owns the down. The press is genuinely
 * ambiguous (tap vs drag); only the trajectory resolves it — the
 * tap is a small-displacement COMMIT, and the process's own
 * bridges reach the discrete act. Regions affording only closures
 * keep the v0.7 immediate-trigger semantics, byte-for-byte.
 * ============================================================ */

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

/* ============================================================
 * Registry enumeration (ADR-0030) — the z-order scan order,
 * read forward as an iterator for presentation-side readers.
 *
 * One registry, three honest projections: z-order (newest-first
 * positional scan, px_region_at), focus order (oldest-first ring,
 * the focus walk), and enumeration (newest-first iteration, the
 * hint renderer). No layout-derived order anywhere: layout is
 * Perception's business, not Relation's.
 * ============================================================ */

px_region* px_region_first(void) {
    return g_regions ? g_regions->r : NULL;
}

px_region* px_region_next(const px_region* r) {
    /* Nowhere — NULL, freed, or unknown — resolves to the HEAD,
     * the focus walk's nowhere rule (start at the newest). */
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

    /* Same registry + graph + rule as the closure form, with the
     * kind filter flipped: the last-declared AFFORDS edge whose
     * target is a px_interaction wins. */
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

    /* The value contract, same construction as the pointer and key
     * intents: the label is EMBEDDED, so the compile product is a
     * value — it survives capture and replay after the region is
     * freed. The press position and button are CONTEXT (they seed
     * the first trajectory sample in px_app_run), never routing
     * keys — the routing key was the region. */
    out->x = x;
    out->y = y;
    out->button = button;
    strncpy(out->region, px_region_label(top), PX_REGION_LABEL_MAX - 1);
    out->region[PX_REGION_LABEL_MAX - 1] = 0;
    return result;
}

/* ============================================================
 * v0.9 (Line 1) — the wheel form: adjustment intent compilation
 * (ADR-0031). The estimate-target sibling of the closure form
 * (px_afford_compile) and the process form
 * (px_afford_compile_process): one relation, three forms, the
 * target's kind selects the form.
 * ============================================================ */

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

    /* The z-scan-down: a press belongs to the topmost object, a
     * wheel adjustment belongs to the scrollable CONTAINER —
     * bubbling expressed as one registry pass. The first
     * containing region (topmost first) affording an estimate
     * receives the wheel; containing regions affording none keep
     * bubbling DOWN the z-order. */
    for (px_region_node* node = g_regions; node; node = node->next) {
        px_region* r = node->r;
        if (!r || !region_contains(r, x, y)) continue;

        px_node_list list = px_query(g, (void*)r, PX_REL_AFFORDS);
        px_estimate* hit = NULL;
        for (int i = 0; i < list.count; i++) {
            /* px_query returns edges newest-first, so the first
             * live estimate target is the LAST declared — the
             * pinned last-declared-first rule, same as the
             * closure and process forms. A freed estimate target
             * is filtered by the live-registry predicate and
             * falls through (no dereference ever happens). */
            if (list.items[i] && px_is_estimate(list.items[i])) {
                hit = (px_estimate*)list.items[i];
                break;
            }
        }
        px_node_list_free(&list);
        if (hit) {
            /* The value contract, same construction as the
             * pointer / key / drag intents: the label is EMBEDDED
             * — the compile product survives capture and replay
             * after the region is freed. Ticks and modifiers are
             * CONTEXT for the adjusting code, never routing keys
             * (the routing key was the region). */
            out->delta = wheel_dy;
            out->modifiers = modifiers;
            strncpy(out->region, r->label, PX_REGION_LABEL_MAX - 1);
            out->region[PX_REGION_LABEL_MAX - 1] = 0;
            return hit;
        }
        /* This containing region affords no estimate: keep
         * bubbling down the z-order to the next containing
         * region (the scrollable container beneath). */
    }
    return NULL;
}

/* Find a live region by exact label (ADR-0033's setup-time half
 * of the label defense). Newest-declared wins on duplicates —
 * the z-order rule, the same read px_region_at pins. */
px_region* px_region_find_by_label(const char* label) {
    if (!label || !label[0]) return NULL;
    for (px_region_node* node = g_regions; node; node = node->next) {
        if (node->r && strcmp(node->r->label, label) == 0) {
            return node->r;
        }
    }
    return NULL;
}

/* ============================================================
 * v0.9 (Line 2, ADR-0032) — the batch afford-forms scan
 *
 * One pass over the graph's AFFORDS edges replaces a px_query
 * per region (each a full double edge-list walk). Aggregation:
 * a small open-addressing table keyed by node pointer; the
 * report then walks the REGISTRY (newest first), so the caller
 * sees the same order the per-region loop produced — hint
 * pixels stay byte-identical.
 *
 * Bidirectional fidelity: px_query matches an edge from either
 * endpoint, so a reversed declaration (target AFFORDS region)
 * counts in the per-region path. The scan mirrors that exactly:
 * for each edge, EACH endpoint receives the OTHER endpoint's
 * classified form. Non-region pointers that land in the table
 * are ballast — the report only ever names registry regions —
 * and dangling endpoints are never dereferenced (pointer
 * identity only), so the scan is as safe as the queries it
 * replaces.
 * ============================================================ */

/* Internal single-pass edge walker (relation.c, the
 * px__estimate_is_live cross-TU precedent). */
extern int px__edges_each(px_graph* g, px_rel_kind kind,
                          void (*fn)(void* a, void* b, void* actor,
                                     void* user),
                          void* user);

typedef struct {
    const void* key;   /* node pointer; NULL = empty slot          */
    unsigned    forms; /* OR of px_afford_form — nonzero when used */
} px_forms_slot;

typedef struct {
    px_forms_slot* slots;
    int            cap;   /* power of two */
    int            used;
} px_forms_table;

/* Knuth multiplicative hash on the pointer bits; the table size
 * is a power of two and the shift keeps the high, well-mixed
 * bits. */
static unsigned forms_hash(const void* p) {
    uintptr_t v = (uintptr_t)p;
    return (unsigned)((v * 2654435761u) >> 12);
}

static void forms_add(px_forms_table* t, const void* node,
                      unsigned form) {
    if (!node || !form) return;
    /* Near-full guard: a pathological graph (many dangling
     * endpoints) must never spin. Dropping an aggregation only
     * omits a hint outline — degrades visually, never UB. */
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

/* The px__edges_each callback: classify both endpoints, credit
 * each with the OTHER endpoint's form — px_query's
 * bidirectional matching, expressed once per edge. */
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

    /* Size on regions + edges: every distinct endpoint of an
     * AFFORDS edge is bounded by (live regions + declared
     * targets), and targets are bounded by the edge count. The
     * table is a per-call allocation — no state survives the
     * scan (the purity discipline the per-region queries
     * already follow). */
    int bound = g_region_count + px_graph_count(g);
    int cap = 16;
    while (cap < bound * 2) cap <<= 1;

    px_forms_table t;
    t.slots = (px_forms_slot*)calloc((size_t)cap, sizeof(px_forms_slot));
    if (!t.slots) return -1;
    t.cap = cap;
    t.used = 0;

    px__edges_each(g, PX_REL_AFFORDS, forms_edge, &t);

    /* The report: registry order (newest first) — the same
     * order the per-region hint loop drew, so downstream pixels
     * are byte-identical. Only registry regions are named; table
     * entries for non-region nodes are never reported. */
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
