/*
 * behavior.c — the world kernel's law L3: behaviors (sampled state).
 *
 * A behavior is a pure function of the tick (Elliott & Hudak,
 * "Functional Reactive Animation", ICFP 1997: behaviors are
 * time-varying values, events are discrete instants). Sampling
 * writes no entry — sampled state is not history. Committing a value
 * turns it into history through the single gate, exactly one entry.
 */
#include "world_internal.h"

#include <stdio.h>

struct world_behavior {
    world          *a;
    char          *name;
    world_sample_fn fn;
    void          *ctx;
    world_tick      last_tick;    /* one-deep sample cache (purity is */
    double         last_value;   /* observable: same tick, same value) */
    bool           cached;
};

world_behavior *world_behavior_new(world *a, const char *name,
                                 world_sample_fn fn, void *ctx)
{
    world_behavior *b;
    if (!a || !name || !fn) return NULL;
    b = (world_behavior *)calloc(1, sizeof(*b));
    if (!b) return NULL;
    b->a = a;
    b->name = world_strdup(name);
    b->fn = fn;
    b->ctx = ctx;
    if (a->nbeh == a->capbeh) {
        size_t ncap = a->capbeh ? a->capbeh * 2 : 8;
        world_behavior **nb =
            (world_behavior **)realloc(a->behaviors,
                                      ncap * sizeof(*nb));
        if (!nb) { free(b->name); free(b); return NULL; }
        a->behaviors = nb;
        a->capbeh = ncap;
    }
    a->behaviors[a->nbeh++] = b;
    return b;
}

double world_behavior_sample(const world_behavior *b)
{
    double v;
    if (!b) return 0.0;
    /* law L3's sampling contract: no entry is written — the caller
     * can assert world_len is unchanged around this call. The counter
     * counts sample REQUESTS (the presenter's demand); the purity
     * cache below makes repeat requests free without hiding them. */
    b->a->samples_this_frame++;
    if (b->cached && b->last_tick == world_now(b->a))
        return b->last_value;
    v = b->fn(b->ctx, world_now(b->a));
    ((world_behavior *)b)->last_tick = world_now(b->a);
    ((world_behavior *)b)->last_value = v;
    ((world_behavior *)b)->cached = true;
    return v;
}

world_seq world_behavior_commit(world_behavior *b, double value)
{
    char payload[128];
    if (!b) return 0;
    snprintf(payload, sizeof(payload),
             "{\"name\":\"%s\",\"value\":%.17g}", b->name, value);
    return world__commit(b->a, "behavior.commit", payload,
                        NULL, 0, WORLD_MACHINE, NULL, NULL, NULL, NULL);
}

void world__close_behavior(world *a)
{
    size_t i;
    for (i = 0; i < a->nbeh; i++) {
        free(a->behaviors[i]->name);
        free(a->behaviors[i]);
    }
    free(a->behaviors);
    a->behaviors = NULL;
    a->nbeh = a->capbeh = 0;
}
