/* interaction.c — split out of planex_surface.c (ADR-0092); PLANE 1 · ACT: this file owns intent → commitment
 * (ADR-0094). The section banner below is the monolith's
 * port-of-origin citation, carried over verbatim. */
#include "act_internal.h"   /* plane 1 (ADR-0094) */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

/* ============================================================
 * §7 Interaction — ports src/interaction.c (gate 7's S1–S6
 * lockstep: the phase machine, sample ring, terminal idempotence,
 * rearm). The trajectory itself is band entries (samples are the
 * process's own record); phases append moves.
 * ============================================================ */

#define PX_INT_DEFAULT_CAPACITY 32
#define PX_INT_REASON_MAX 96

/* M6 (ADR-0095): the mount graph — bindings from objects to this
 * machine. One machine serves many objects; one object may accept
 * many machines (each machine keeps its own list). Transitions are
 * dispatched THROUGH mounted objects; sampling never consults the
 * graph (zero work on the hot path). */
typedef struct px_mount_node {
    char*                object;
    struct px_mount_node* next;
} px_mount_node;

struct px_interaction {
    char*           name;
    px_int_sample*  samples;
    int             cap;
    int             head;
    int             stored;
    int             total;
    px_int_phase    phase;
    char            cancel_reason[PX_INT_REASON_MAX];
    px_int_hook     hook;
    void*           hook_user;
    px_closure*      commit_closure;
    void*           commit_payload;
    size_t          commit_payload_size;
    px_closure*      cancel_closure;
    px_estimate*     phase_estimate;
    px_mount_node*   mounts;
};

typedef struct px_int_node {
    px_interaction*     it;
    struct px_int_node* next;
} px_int_node;

static px_int_node* g_interactions = NULL;
static int           g_interaction_count = 0;

bool px_is_interaction(const void* node) {
    if (!node) return false;
    for (px_int_node* n = g_interactions; n; n = n->next) {
        if ((const void*)n->it == node) return true;
    }
    return false;
}

static const char* const k_int_phase_names[] = {
    "IDLE", "BEGAN", "ACTIVE", "COMMITTED", "CANCELLED",
};

const char* px_int_phase_str(px_int_phase p) {
    if ((int)p < 0 || (int)p > 4) return "?";
    return k_int_phase_names[p];
}

px_interaction* px_interaction_new(const char* name, int capacity) {
    if (!name) return NULL;
    if (capacity <= 0) capacity = PX_INT_DEFAULT_CAPACITY;

    px_interaction* it = (px_interaction*)calloc(1, sizeof(px_interaction));
    if (!it) return NULL;

    it->name = px_strdup(name);
    if (!it->name) {
        free(it);
        return NULL;
    }

    it->samples = (px_int_sample*)calloc((size_t)capacity, sizeof(px_int_sample));
    if (!it->samples) {
        free(it->name);
        free(it);
        return NULL;
    }

    it->cap        = capacity;
    it->phase      = PX_INT_IDLE;

    px_int_node* node = (px_int_node*)calloc(1, sizeof(px_int_node));
    if (!node) {
        free(it->samples);
        free(it->name);
        free(it);
        return NULL;
    }
    node->it = it;
    node->next = g_interactions;
    g_interactions = node;
    g_interaction_count++;
    return it;
}

void px_interaction_free(px_interaction* it) {
    if (!it) return;
    px_int_node** pp = &g_interactions;
    while (*pp) {
        if ((*pp)->it == it) {
            px_int_node* dead = *pp;
            *pp = dead->next;
            free(dead);
            g_interaction_count--;
            break;
        }
        pp = &((*pp)->next);
    }
    free(it->samples);
    while (it->mounts) {
        px_mount_node* dead = it->mounts;
        it->mounts = dead->next;
        free(dead->object);
        free(dead);
    }
    free(it->commit_payload);
    free(it->name);
    free(it);
}

const char* px_interaction_name(const px_interaction* it) {
    return it ? it->name : NULL;
}

static void transition(px_interaction* it, px_int_phase to) {
    it->phase = to;

    /* THE BAND RECORD: a phase transition is a move — the process's
     * outcome boundary (the announcement the E2 idiom anchors at). */
    {
        char payload[48];
        snprintf(payload, sizeof payload, "{\"phase\":%d}", (int)to);
        px_tape_append(px__band(), "interaction.phase", payload, NULL,
                       0, PX_TAPE_ACTOR_MACHINE);
    }

    if (it->phase_estimate) {
        px_estimate_set(it->phase_estimate, (double)to, 1.0);
    }
    if (it->hook) {
        it->hook(it, to, it->hook_user);
    }
    if (to == PX_INT_COMMITTED && it->commit_closure) {
        px_closure_trigger(it->commit_closure,
                           it->commit_payload, it->commit_payload_size);
    }
    if (to == PX_INT_CANCELLED && it->cancel_closure) {
        px_closure_trigger(it->cancel_closure, NULL, 0);
    }
}

void px_interaction_begin(px_interaction* it) {
    if (!it) return;
    if (it->phase != PX_INT_IDLE) return;
    it->total = 0;
    transition(it, PX_INT_BEGAN);
}

void px_interaction_sample(px_interaction* it, const px_int_sample* s) {
    if (!it || !s) return;

    if (it->phase == PX_INT_COMMITTED || it->phase == PX_INT_CANCELLED) return;

    bool was_idle = (it->phase == PX_INT_IDLE);
    it->samples[it->head] = *s;
    it->head = (it->head + 1) % it->cap;
    if (it->stored < it->cap) it->stored++;
    it->total++;

    /* THE BAND RECORD: each sample is an entry (the trajectory IS
     * the band's own idiom — the process record). */
    {
        char payload[96];
        snprintf(payload, sizeof payload,
                         "{\"x\":%.17g,\"y\":%.17g,\"v\":%.17g,\"b\":%d}",
                         s->x, s->y, s->value, s->button);
        px_tape_append(px__band(), "interaction.sample", payload, NULL,
                       0, PX_TAPE_ACTOR_HUMAN);
    }

    if (was_idle) {
        transition(it, PX_INT_BEGAN);
        it->phase = PX_INT_ACTIVE;
    } else if (it->phase == PX_INT_BEGAN) {
        it->phase = PX_INT_ACTIVE;
    }
}

void px_interaction_commit(px_interaction* it) {
    if (!it) return;
    if (it->phase == PX_INT_COMMITTED || it->phase == PX_INT_CANCELLED) return;
    transition(it, PX_INT_COMMITTED);
}

void px_interaction_cancel(px_interaction* it, const char* reason) {
    if (!it) return;
    if (it->phase == PX_INT_COMMITTED || it->phase == PX_INT_CANCELLED) return;
    if (reason) {
        strncpy(it->cancel_reason, reason, PX_INT_REASON_MAX - 1);
        it->cancel_reason[PX_INT_REASON_MAX - 1] = 0;
    } else {
        strncpy(it->cancel_reason, "(none)", PX_INT_REASON_MAX - 1);
        it->cancel_reason[PX_INT_REASON_MAX - 1] = 0;
    }
    transition(it, PX_INT_CANCELLED);
}

void px_interaction_reset(px_interaction* it) {
    if (!it) return;
    it->phase            = PX_INT_IDLE;
    it->head             = 0;
    it->stored           = 0;
    it->total            = 0;
    it->cancel_reason[0] = 0;
}

px_int_phase px_interaction_phase(const px_interaction* it) {
    return it ? it->phase : PX_INT_IDLE;
}

const char* px_interaction_cancel_reason(const px_interaction* it) {
    return it ? it->cancel_reason : NULL;
}

const px_int_sample* px_interaction_last(const px_interaction* it) {
    if (!it || it->stored == 0) return NULL;
    int idx = (it->head - 1 + it->cap) % it->cap;
    return &it->samples[idx];
}

int px_interaction_stored(const px_interaction* it) {
    return it ? it->stored : 0;
}

int px_interaction_total(const px_interaction* it) {
    return it ? it->total : 0;
}

const px_int_sample* px_interaction_at(const px_interaction* it, int i) {
    if (!it || i < 0 || i >= it->stored) return NULL;
    int start = (it->stored >= it->cap) ? it->head : 0;
    return &it->samples[(start + i) % it->cap];
}

double px_interaction_duration_ms(const px_interaction* it) {
    if (!it || it->stored < 2) return 0.0;
    const px_int_sample* first = px_interaction_at(it, 0);
    const px_int_sample* last  = px_interaction_last(it);
    return last->t_ms - first->t_ms;
}

double px_interaction_displacement(const px_interaction* it) {
    if (!it || it->stored < 2) return 0.0;
    const px_int_sample* first = px_interaction_at(it, 0);
    const px_int_sample* last  = px_interaction_last(it);
    double dx = last->x - first->x;
    double dy = last->y - first->y;
    return sqrt(dx * dx + dy * dy);
}

double px_interaction_path_length(const px_interaction* it) {
    if (!it || it->stored < 2) return 0.0;
    double len = 0.0;
    for (int i = 0; i + 1 < it->stored; i++) {
        const px_int_sample* a = px_interaction_at(it, i);
        const px_int_sample* b = px_interaction_at(it, i + 1);
        double dx = b->x - a->x;
        double dy = b->y - a->y;
        len += sqrt(dx * dx + dy * dy);
    }
    return len;
}

double px_interaction_velocity(const px_interaction* it) {
    if (!it || it->stored < 2) return 0.0;
    const px_int_sample* prev = px_interaction_at(it, it->stored - 2);
    const px_int_sample* last = px_interaction_last(it);
    double dt = last->t_ms - prev->t_ms;
    if (dt <= 0.0) return 0.0;
    double dx = last->x - prev->x;
    double dy = last->y - prev->y;
    return sqrt(dx * dx + dy * dy) / dt;
}

void px_interaction_on_phase(px_interaction* it, px_int_hook fn, void* user) {
    if (!it) return;
    it->hook      = fn;
    it->hook_user = user;
}

void px_interaction_on_commit(px_interaction* it, px_closure* c,
                              void* payload, size_t payload_size) {
    if (!it) return;
    it->commit_closure = c;
    free(it->commit_payload);
    it->commit_payload = NULL;
    it->commit_payload_size = 0;
    if (payload && payload_size > 0) {
        it->commit_payload = malloc(payload_size);
        if (it->commit_payload) {
            memcpy(it->commit_payload, payload, payload_size);
            it->commit_payload_size = payload_size;
        }
    }
}

void px_interaction_on_cancel(px_interaction* it, px_closure* c) {
    if (!it) return;
    it->cancel_closure = c;
}

void px_interaction_publish_phase(px_interaction* it, px_estimate* est) {
    if (!it) return;
    it->phase_estimate = est;
}

/* ============================================================
 * M6 (ADR-0095): the mounting model — machines route transitions
 * through mounted objects. Mount/unmount are pure binding edits;
 * dispatch is a guard + delegate (the transition's own entry is
 * the machine's existing phase move, nothing extra); an unmounted
 * object costs nothing (no phase move, no entry).
 * ============================================================ */

int px_interaction_mount(px_interaction* it, const char* object) {
    if (!it || !object || !object[0]) return -1;
    if (px_interaction_mounted(it, object)) return 0;   /* idempotent */
    px_mount_node* n = (px_mount_node*)malloc(sizeof *n);
    if (!n) return -1;
    n->object = px_strdup(object);
    if (!n->object) {
        free(n);
        return -1;
    }
    n->next = it->mounts;
    it->mounts = n;
    return 0;
}

int px_interaction_unmount(px_interaction* it, const char* object) {
    if (!it || !object) return -1;
    for (px_mount_node** pp = &it->mounts; *pp; pp = &(*pp)->next) {
        if (strcmp((*pp)->object, object) == 0) {
            px_mount_node* dead = *pp;
            *pp = dead->next;
            free(dead->object);
            free(dead);
            return 0;
        }
    }
    return 1;   /* was not mounted */
}

int px_interaction_mount_count(const px_interaction* it) {
    if (!it) return 0;
    int n = 0;
    for (px_mount_node* p = it->mounts; p; p = p->next) n++;
    return n;
}

int px_interaction_mounted(const px_interaction* it, const char* object) {
    if (!it || !object) return 0;
    for (px_mount_node* p = it->mounts; p; p = p->next)
        if (strcmp(p->object, object) == 0) return 1;
    return 0;
}

static int px_int_dispatch_guard(const px_interaction* it, const char* object) {
    if (!it || !object) return -1;
    return px_interaction_mounted(it, object);
}

int px_interaction_dispatch_begin(px_interaction* it, const char* object) {
    int g = px_int_dispatch_guard(it, object);
    if (g != 1) return g;
    px_interaction_begin(it);   /* the transition — its own entry */
    return 1;
}

int px_interaction_dispatch_commit(px_interaction* it, const char* object) {
    int g = px_int_dispatch_guard(it, object);
    if (g != 1) return g;
    px_interaction_commit(it);
    return 1;
}
