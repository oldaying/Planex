/* perception.c — split out of planex_surface.c (ADR-0092); PLANE 3 · PRESENT: this file owns structure → pixels/input — derived, rebuildable, the only plane that talks to the OS
 * (ADR-0094). The section banner below is the monolith's
 * port-of-origin citation, carried over verbatim. */
#include "present_internal.h"   /* plane 3 (ADR-0094) */
#include "act_internal.h"    /* px_strdup shim (ADR-0092) */
#include "meaning_internal.h"  /* the changed-listener seam (v7) */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* ============================================================
 * §4 Perception — ports src/perception.c (gates 4/5 locked the
 * registry + a11y face). The registry is pointer-identity; the
 * invoke paths reproduce the cache discipline exactly (the
 * auto-invoke / invoke_single interplay the shipping v0.5 fix
 * pinned — double-fire is the observable the examples print).
 * ============================================================ */

struct px_perception {
    char*              name;
    px_perceive_fn     fn;
    px_estimate**      inputs;
    int                n_inputs;
    void*              user;
    char*              intended_interpretant;
    px_interpret_fn    interpret_fn;
    void*             interpret_user;
    void*             last_representamen;
    bool               has_last;
    void            (*free_fn)(void* representamen);
    void            (*interpret_free_fn)(void* interpretant);
};

typedef struct px_perception_node {
    px_perception*                p;
    struct px_perception_node*    next;
} px_perception_node;

static px_perception_node* g_perceptions = NULL;
static int                 g_perception_count = 0;

/* v7 (ADR-0094): the seam's plane-3 callback — defined near the
 * registry it walks; forward-declared for px_perception_new's arming. */
static void px__on_estimate_changed(px_estimate* est);

px_perception* px_perception_new(
    const char*     name,
    px_perceive_fn   fn,
    px_estimate**    inputs,
    int              n_inputs,
    void*            user) {

    if (!name || !fn) return NULL;
    if (n_inputs < 0) return NULL;
    if (n_inputs > 0 && !inputs) return NULL;

    px_perception* p = (px_perception*)calloc(1, sizeof(px_perception));
    if (!p) return NULL;

    p->name = px_strdup(name);
    if (!p->name) {
        free(p);
        return NULL;
    }

    p->fn = fn;
    p->n_inputs = n_inputs;
    p->user = user;

    if (n_inputs > 0) {
        p->inputs = (px_estimate**)calloc((size_t)n_inputs, sizeof(px_estimate*));
        if (!p->inputs) {
            free(p->name);
            free(p);
            return NULL;
        }
        memcpy(p->inputs, inputs, (size_t)n_inputs * sizeof(px_estimate*));
    }

    px_perception_node* node = (px_perception_node*)calloc(1, sizeof(px_perception_node));
    if (!node) {
        free(p->inputs);
        free(p->name);
        free(p);
        return NULL;
    }
    node->p = p;
    node->next = g_perceptions;
    g_perceptions = node;
    g_perception_count++;

    /* v7 (ADR-0094): arm the plane-2 changed-listener. Plane 3 owns
     * the trigger now: px_estimate_set notifies through the seam, and
     * the seam fires exactly what the old upward call fired — the
     * registry walk below. Arming on join (not on first estimate_set)
     * keeps the ordering identical: before any perception exists the
     * listener is NULL, which is the old no-op case. */
    px__estimate_set_changed_listener(px__on_estimate_changed);

    return p;
}

/* The seam's plane-3 side: same walk the old upward call made. */
static void px__on_estimate_changed(px_estimate* est) {
    (void)px_perception_invoke_for_estimate(est);
}

/* Disarm when the registry empties — free() of the last perception
 * restores the no-op state px_estimate_set had before any existed. */
static void sync_listener(void) {
    if (g_perception_count == 0) {
        px__estimate_set_changed_listener(NULL);
    }
}

void px_perception_free(px_perception* p) {
    if (!p) return;

    if (p->has_last && p->last_representamen && p->free_fn) {
        p->free_fn(p->last_representamen);
    }

    px_perception_node** pp = &g_perceptions;
    while (*pp) {
        if ((*pp)->p == p) {
            px_perception_node* to_free = *pp;
            *pp = to_free->next;
            free(to_free);
            g_perception_count--;
            break;
        }
        pp = &((*pp)->next);
    }
    sync_listener();

    free(p->inputs);
    free(p->intended_interpretant);
    free(p->name);
    free(p);
}

const char* px_perception_name(const px_perception* p) {
    return p ? p->name : NULL;
}

px_perception** px_perceptions_for_estimate(const px_estimate* est, int* out_count) {
    if (out_count) *out_count = 0;
    if (!est) return NULL;

    int match_count = 0;
    px_perception_node* node = g_perceptions;
    while (node) {
        for (int i = 0; i < node->p->n_inputs; i++) {
            if (node->p->inputs[i] == est) {
                match_count++;
                break;
            }
        }
        node = node->next;
    }

    if (match_count == 0) return NULL;

    px_perception** result = (px_perception**)calloc((size_t)match_count, sizeof(px_perception*));
    if (!result) {
        if (out_count) *out_count = 0;
        return NULL;
    }

    /* Registry order is newest-first (prepend); the shipping code
     * walks in registry order — the observable order the examples'
     * perception counts and multi_perception's output rely on. */
    int n = 0;
    node = g_perceptions;
    while (node) {
        for (int i = 0; i < node->p->n_inputs; i++) {
            if (node->p->inputs[i] == est) {
                result[n++] = node->p;
                break;
            }
        }
        node = node->next;
    }
    if (out_count) *out_count = n;
    return result;
}

static void fire_and_cache(px_perception* p) {
    if (p->has_last && p->last_representamen && p->free_fn) {
        p->free_fn(p->last_representamen);
    }
    p->last_representamen = p->fn(p->inputs, p->n_inputs, p->user);
    p->has_last = true;
}

void px__perception_clear_cache(px_perception* p) {
    if (!p) return;
    if (p->has_last && p->last_representamen && p->free_fn) {
        p->free_fn(p->last_representamen);
    }
    p->last_representamen = NULL;
    p->has_last = false;
}

int px_perception_invoke_all(void) {
    int invoked = 0;
    px_perception_node* node = g_perceptions;
    while (node) {
        if (node->p->fn) {
            fire_and_cache(node->p);
            invoked++;
        }
        node = node->next;
    }
    return invoked;
}

int px_perception_invoke_for_estimate(px_estimate* est) {
    if (!est) return 0;

    int count = 0;
    px_perception** matching = px_perceptions_for_estimate(est, &count);
    if (!matching || count == 0) {
        free(matching);
        return 0;
    }

    int invoked = 0;
    for (int i = 0; i < count; i++) {
        px_perception* p = matching[i];
        if (p->fn) {
            fire_and_cache(p);
            invoked++;
        }
    }

    free(matching);
    return invoked;
}

int px_perception_count(void) {
    return g_perception_count;
}

void* px_perception_invoke_single(px_perception* p) {
    if (!p) return NULL;
    if (p->has_last) {
        return p->last_representamen;
    }
    if (!p->fn) return NULL;
    fire_and_cache(p);
    return p->last_representamen;
}

void px_perception_set_intended_interpretant(px_perception* p,
                                              const char* interpretant) {
    if (!p) return;
    free(p->intended_interpretant);
    p->intended_interpretant = interpretant ? px_strdup(interpretant) : NULL;
}

void px_perception_set_interpret_fn(px_perception* p,
                                     px_interpret_fn fn, void* user) {
    if (!p) return;
    p->interpret_fn = fn;
    p->interpret_user = user;
}

const char* px_perception_intended_interpretant(const px_perception* p) {
    return p ? p->intended_interpretant : NULL;
}

void* px_perception_interpret(px_perception* p,
                               void* representamen,
                               px_actor* actor) {
    if (!p || !p->interpret_fn) return NULL;
    return p->interpret_fn(representamen, actor, p->interpret_user);
}

void px_perception_set_interpret_free_fn(px_perception* p,
                                          void (*free_fn)(void*)) {
    if (!p) return;
    p->interpret_free_fn = free_fn;
}

bool px__perception_interpret_and_discard(px_perception* p,
                                          void* representamen,
                                          px_actor* actor) {
    if (!p || !p->interpret_fn) return false;
    void* interpretant = px_perception_interpret(p, representamen, actor);
    if (!interpretant) return false;
    if (p->interpret_free_fn) {
        p->interpret_free_fn(interpretant);
    }
    return true;
}

void px_perception_set_free_fn(px_perception* p,
                               void (*free_fn)(void* representamen)) {
    if (!p) return;
    p->free_fn = free_fn;
}
