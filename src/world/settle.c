/*
 * settle.c — the world kernel's law of settlement (ADR-0114): K3,
 * the derived values and their discipline.
 *
 * THE LAW. What the frame presents must be settled FIRST: derived
 * values recompute by tracked dependency, each AT MOST ONCE per
 * settle, dependencies before dependents, an unchanged value does
 * not propagate (the early cutoff), and present happens AFTER
 * settle — world_frame_end settles at its top, so the frame the
 * human sees carries settled values by construction, not by the
 * caller's remembering.
 *
 * THE INSTRUMENT. world_read is the tracked reader: every read a
 * derive performs is recorded as a dependency — the object's
 * stamp, the world's membership stamp (enumerating), or another
 * derive's value stamp. The next settle compares the recorded
 * stamps against the current ones and recomputes exactly the
 * dirty. This is the build systems' lesson (Mokhov, Mitchell &
 * Peyton Jones, "Build Systems à la Carte", JFP 30, 2020): the
 * scheduler and the rebuilder separate, and minimality is "at
 * most once, and only on changed inputs" — the same shape, one
 * stratum down, in the kernel's C.
 *
 * THE PRESENTED WORLD. Settlement reads the same world the frame
 * presents: the visible present PLUS the open turn's buffered
 * acts. A turn in flight moves derived values (the human sees the
 * dragged object move); committing or aborting moves them back or
 * forward — stamps carry the change, nothing is invalidated by
 * hand anywhere.
 *
 * THE CYCLE. A dependency cycle is refused, not survived: the
 * derives that cycle are flagged in error and read NaN until
 * their inputs change and a later settle re-tries them (the
 * battery pins the refusal — the spreadsheet's "utterly breaks"
 * stance, made law here).
 *
 * Plane tag: WORLD-DERIVED (pure machinery; its only mutation is
 * the caches the settle itself maintains).
 */
#include "world_internal.h"

#include <math.h>

/* ================= the derive, internal form ======================== */

struct world_derive {
    char          *name;
    world_derive_fn fn;
    void          *ctx;
    /* the last evaluation's recorded dependencies */
    world_obj_id   *dep_ids;        /* objects read -> their stamps */
    world_seq      *dep_stamps;
    size_t         ndep, capdep;
    int            tracks_member;  /* it enumerated the world */
    world_seq       dep_member;
    struct world_derive **dep_ds;  /* derived-on-derived deps ->
                                     * their value stamps */
    long long     *dep_dvs;
    size_t         ndepd, capdepd;
    /* a dependency the allocator refused to record: the recorded
     * table is incomplete, so the value may go stale unseen — the
     * derive stays dirty until an evaluation records every dep it
     * reads (the fault battery: the notes' own comment promised
     * "next settle re-derives" and nothing made it true) */
    int            dep_lost;
    /* the value */
    double         value;
    bool           has_value;
    long long      vstamp;         /* moves ONLY when the value moves
                                      * (the early cutoff's clock) */
    int            state;          /* 0 clean, 1 evaluating, 2 error */
    size_t         evals;          /* the at-most-once proof */
    size_t         settle_gen;     /* the generation it was last
                                      * ensured in */
};

/* ================= the tracked reader ============================== */

struct world_read {
    world         *a;
    world_derive  *into;            /* the derive being evaluated */
    world__wobj    scratch;         /* the borrow discipline's storage */
};

static world_derive *derive_find(const world *a, const char *name)
{
    size_t i;
    if (!a || !name) return NULL;
    for (i = 0; i < a->nder; i++)
        if (strcmp(a->derives[i]->name, name) == 0)
            return a->derives[i];
    return NULL;
}

/* note an object dependency into the derive being evaluated */
static void note_obj(world_read *r, world_obj_id id, world_seq stamp)
{
    world_derive *d = r->into;
    world_obj_id *ni;
    world_seq *ns;
    size_t ncap;

    if (!d) return;
    if (d->ndep == d->capdep) {
        ncap = d->capdep ? d->capdep * 2 : 8;
        ni = (world_obj_id *)realloc(d->dep_ids, ncap * sizeof(*ni));
        if (!ni) {                  /* allocation-only loss: the read
                                     * happened, the dep is unrecorded,
                                     * the derive stays dirty (dep_lost)
                                     * so the next settle re-derives */
            d->dep_lost = 1;
            return;
        }
        ns = (world_seq *)realloc(d->dep_stamps, ncap * sizeof(*ns));
        if (!ns) {
            d->dep_ids = ni;
            d->dep_lost = 1;
            return;
        }
        d->dep_ids = ni;
        d->dep_stamps = ns;
        d->capdep = ncap;
    }
    d->dep_ids[d->ndep] = id;
    d->dep_stamps[d->ndep] = stamp;
    d->ndep++;
}

static void note_derive(world_read *r, world_derive *target)
{
    world_derive *d = r->into;
    world_derive **nt;
    long long *nv;
    size_t ncap;

    if (!d) return;
    if (d->ndepd == d->capdepd) {
        ncap = d->capdepd ? d->capdepd * 2 : 8;
        nt = (world_derive **)realloc(d->dep_ds, ncap * sizeof(*nt));
        if (!nt) { d->dep_lost = 1; return; }
        nv = (long long *)realloc(d->dep_dvs, ncap * sizeof(*nv));
        if (!nv) {
            d->dep_ds = nt;
            d->dep_lost = 1;
            return;
        }
        d->dep_ds = nt;
        d->dep_dvs = nv;
        d->capdepd = ncap;
    }
    d->dep_ds[d->ndepd] = target;
    d->dep_dvs[d->ndepd] = target->vstamp;
    d->ndepd++;
}

const char *world_read_fields(world_read *r, world_obj_id id)
{
    world__wobj w;
    int p;

    if (!r || !r->a) return NULL;
    p = world__prov(r->a, id, &w);
    note_obj(r, id, p == 1 ? w.stamp : 0);
    if (p != 1) {
        world__wobj_free(&w);
        return NULL;
    }
    world__wobj_free(&r->scratch);
    r->scratch = w;                 /* ownership: the borrow lives
                                      * until the next read call */
    return r->scratch.fields;
}

bool world_read_has(world_read *r, world_obj_id id)
{
    world__wobj w;
    int p;

    if (!r || !r->a) return false;
    p = world__prov(r->a, id, &w);
    note_obj(r, id, p == 1 ? w.stamp : 0);
    p = (p == 1);
    world__wobj_free(&w);
    return p;
}

world_seq world_read_stamp(world_read *r, world_obj_id id)
{
    world__wobj w;
    world_seq s;
    int p;

    if (!r || !r->a) return 0;
    p = world__prov(r->a, id, &w);
    note_obj(r, id, p == 1 ? w.stamp : 0);
    s = p == 1 ? w.stamp : 0;
    world__wobj_free(&w);
    return s;
}

/* enumerate the presented world's objects (the membership
 * dependency): the visible present's ids + the turn's buffered
 * creates - its buffered erases */
size_t world_read_each(world_read *r, world_obj_id *out, size_t max)
{
    world__wobj *map = NULL;
    size_t n = 0, i, written = 0;
    const struct world_turn *t;
    size_t j;

    if (!r || !r->a) return 0;
    (void)world__snapshot(r->a, (world_seq)r->a->cursor,
                                &map, &n);
    if (r->into) {
        r->into->tracks_member = 1;
        r->into->dep_member = world__member_stamp(r->a, 1);
    }
    for (i = 0; i < n; i++) {
        world_obj_id id = map[i].id;
        int gone = 0;
        t = r->a->open_turn;
        if (t && t->status == WORLD_TURN_OPEN) {
            for (j = 0; j < t->nacts; j++) {
                if (t->acts[j].id != id) continue;
                if (t->acts[j].kind == TACT_ERASE) gone = 1;
            }
        }
        if (!gone) {
            if (out && written < max) out[written] = id;
            written++;
        }
    }
    t = r->a ? r->a->open_turn : NULL;
    if (t && t->status == WORLD_TURN_OPEN) {
        for (j = 0; j < t->nacts; j++) {
            if (t->acts[j].kind == TACT_CREATE) {
                if (out && written < max)
                    out[written] = t->acts[j].id;
                written++;
            }
        }
    }
    for (i = 0; i < n; i++) world__wobj_free(&map[i]);
    free(map);
    return written;
}

/* ================= settle ========================================== */

/* is the derive dirty against the presented world? */
static int derive_dirty(const world *a, world_derive *d)
{
    size_t i;

    if (!d->has_value) return 1;
    if (d->dep_lost) return 1;      /* an unrecorded dep is an unseen
                                     * change waiting to happen */
    for (i = 0; i < d->ndep; i++) {
        world__wobj w;
        world_seq cur;
        int p = world__prov(a, d->dep_ids[i], &w);
        cur = p == 1 ? w.stamp : 0;
        world__wobj_free(&w);
        if (cur != d->dep_stamps[i]) return 1;
    }
    if (d->tracks_member &&
        d->dep_member != world__member_stamp(a, 1))
        return 1;
    for (i = 0; i < d->ndepd; i++)
        if (d->dep_ds[i]->vstamp != d->dep_dvs[i]) return 1;
    return 0;
}

/* ensure one derive is settled for this generation (dependencies
 * first, by recursion through the reader). */
static void derive_ensure(world *a, world_derive *d)
{
    world_read r;
    double v;

    if (d->settle_gen == a->settle_gen) return;   /* ensured already
                                                    * — the at-most-once
                                                    * clock for this
                                                    * generation */
    if (!derive_dirty(a, d)) {
        d->settle_gen = a->settle_gen;
        return;                     /* clean: no evaluation owed */
    }
    if (d->state == 1) {            /* the cycle: refused, loudly */
        d->state = 2;
        d->settle_gen = a->settle_gen;
        return;
    }
    d->state = 1;
    d->ndep = 0;
    d->ndepd = 0;
    d->tracks_member = 0;
    d->dep_lost = 0;                /* this evaluation records what it
                                      * reads, or sets it again */
    memset(&r, 0, sizeof(r));
    r.a = a;
    r.into = d;
    v = d->fn(d->ctx, &r);
    world__wobj_free(&r.scratch);
    /* a cycle detected DURING this evaluation (our own state was
     * flipped to 2 by a re-entrant reader) stays set: the error is
     * the answer until the inputs change */
    d->state = (d->state == 2) ? 2 : 0;
    d->settle_gen = a->settle_gen;
    if (!d->has_value || v != d->value)
        d->vstamp++;                /* the value moved: downstream
                                      * owes a recompute; unchanged,
                                      * it does not (the cutoff) */
    d->value = v;
    d->has_value = 1;
    d->evals++;
}

size_t world_settle(world *a)
{
    size_t i, before = 0, after = 0;

    if (!a) return 0;
    for (i = 0; i < a->nder; i++) before += a->derives[i]->evals;
    a->settle_gen++;
    for (i = 0; i < a->nder; i++)
        derive_ensure(a, a->derives[i]);
    for (i = 0; i < a->nder; i++) after += a->derives[i]->evals;
    return after - before;          /* evaluated THIS settle (each
                                      * derive at most once) */
}

/* frame_end's hook: settle BEFORE the frame — present after
 * settle is the law. */
size_t world__settle_frame(world *a)
{
    return world_settle(a);
}

/* ================= the public derive face ========================== */

world_derive *world_derive_new(world *a, const char *name,
                             world_derive_fn fn, void *ctx)
{
    world_derive *d;

    if (!a || !name || !*name || !fn) return NULL;
    if (derive_find(a, name)) return NULL;   /* one name, one value */
    if (a->nder == a->capder) {
        size_t ncap = a->capder ? a->capder * 2 : 8;
        world_derive **nd = (world_derive **)realloc(a->derives,
                                            ncap * sizeof(*nd));
        if (!nd) return NULL;
        a->derives = nd;
        a->capder = ncap;
    }
    d = (world_derive *)calloc(1, sizeof(*d));
    if (!d) return NULL;
    d->name = world_strdup(name);
    if (!d->name) {
        free(d);
        return NULL;
    }
    d->fn = fn;
    d->ctx = ctx;
    a->derives[a->nder++] = d;
    return d;
}

double world_derive_value(const world *a, const char *name)
{
    world_derive *d = derive_find(a, name);
    if (!d || d->state == 2) return (double)NAN;
    return d->has_value ? d->value : (double)NAN;
}

bool world_derive_dirty(const world *a, const char *name)
{
    world_derive *d = derive_find(a, name);
    if (!d) return false;
    if (d->settle_gen == 0) return true;    /* never settled */
    return derive_dirty(a, d) != 0;
}

bool world_derive_error(const world *a, const char *name)
{
    world_derive *d = derive_find(a, name);
    return d ? d->state == 2 : false;
}

/* the reader's derived-on-derived read: ensure the target FIRST
 * (dependencies before dependents), then read its value */
double world_read_derive(world_read *r, const char *name)
{
    world_derive *d;

    if (!r || !r->a) return (double)NAN;
    d = derive_find(r->a, name);
    if (!d) return (double)NAN;
    derive_ensure(r->a, d);
    note_derive(r, d);
    if (d->state == 2) return (double)NAN;
    return d->has_value ? d->value : (double)NAN;
}

/* ================= close =========================================== */

void world__close_settle(world *a)
{
    size_t i;

    if (!a) return;
    for (i = 0; i < a->nder; i++) {
        world_derive *d = a->derives[i];
        free(d->name);
        free(d->dep_ids);
        free(d->dep_stamps);
        free(d->dep_ds);
        free(d->dep_dvs);
        free(d);
    }
    free(a->derives);
    a->derives = NULL;
    a->nder = a->capder = 0;
    a->settle_gen = 0;
}
