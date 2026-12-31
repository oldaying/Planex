/*
 * world.c — the world kernel's world session (ADR-0114): K1 the
 * world of objects, K2 the turn, K4 the verb vocabulary.
 *
 * THE THIRD EDITION'S FACE, MOUNTED ON THE LEDGER. The design line
 * this file implements says a UI is a WORLD, not a conversation
 * about one (Hutchins, Hollan & Norman, "Direct Manipulation
 * Interfaces", Human-Computer Interaction 1(4), 1985 — the
 * model-world metaphor: "the interface is itself a world where
 * the user can act"), and it derives four mechanisms from that
 * stance. Here they land on world's single gate, which is what
 * makes them world's instead of a parallel universe: every
 * world.create, world.act, world.erase and every turn-committed
 * act is a REAL ENTRY — auditable, undoable, re-dumpable. The
 * world is a fold of its entries; the turn is the one place the
 * kernel deliberately does NOT enter yet (an optimistic
 * transaction — Harris, Marlow, Peyton Jones & Herlihy,
 * "Composable Memory Transactions", PPoPP'05: validate the
 * read-set against the base, then commit, or discard whole).
 *
 * K1 IDENTITY. The kernel mints ids (a->next_obj_id) and never
 * rewinds past an id it HANDED OUT — committed ids, and the ids a
 * turn's buffered creates returned to the caller (an aborted
 * turn's ids are consumed forever; identity is never reused). A
 * create the gate refused handed its id to no one, so the mint
 * reclaims it: refused creates stay dense.
 *
 * K2 THE TURN. An act is not an event: it has a beginning (open
 * at the base), a middle (buffered acts the ledger does not yet
 * contain — the dump does not move), and an end (commit through
 * the gate, or abort with nothing having happened). At commit the
 * read-set is proven against the base world: every read object
 * present and unchanged since the base. The stale case refuses
 * loudly — the conflict list is the actor's information, and
 * world_turn_force is the actor's visible decision to override.
 *
 * K4 THE VOCABULARY. Verbs belong to types, availability is a
 * function of the object's CURRENT fields, and both the gate and
 * the turn check it at act time. The affordance queries read the
 * same fold everything else reads — there is no second store
 * anywhere in this file.
 *
 * COMPACTION'S ANSWER FOR THE WORLD: the epoch carries a world
 * snapshot IN MEMORY (built at fold time, freed at close) — the
 * archive still holds the world entries as canonical text, so the
 * medium stays complete; the snapshot is a cache of the fold, the
 * same stance the machine folds and the closure guards take. World
 * entries fold freely (no guard refuses them); the world survives
 * its own compaction with state byte-identical (law K1.9).
 *
 * Plane tag: WORLD-CORE for the fold reader (world_at is a fold),
 * WORLD-DERIVED for the turn and the vocabulary (pure machinery
 * whose only mutation is the single gate).
 */
#include "world_internal.h"

#include <stdio.h>

/* ================= the turn's buffered act ======================== */

/* ================= payload discipline ============================== */

/* world.create: {"id":N,"type":"rect","fields":<text>}
 * world.act:   {"id":N,"verb":"move","fields":<text>}
 * world.erase: {"id":N}
 *
 * fields is the payload's LAST member and runs to the closing
 * brace (the writers-do-not-escape discipline the kernel's other
 * payloads keep). Types and verbs are identifiers: a double quote
 * or the dump separator in one is refused at the gate below,
 * because the scanner that reads them back would tear the line. */

static int bad_token(const char *s)
{
    return !s || !*s || strchr(s, '"') || strchr(s, '\n') ||
           strchr(s, '|');
}

/* strdup bounded by n bytes (fields live inside a payload, not
 * NUL-terminated where they end) */
static char *dup_n(const char *s, size_t n)
{
    char *out;
    if (!s || n == 0) return NULL;
    out = (char *)malloc(n + 1);
    if (!out) return NULL;
    memcpy(out, s, n);
    out[n] = '\0';
    return out;
}

/* extract a quoted value ("key":"value") — the writers' inverse,
 * the same shape restore.c's find_value takes */
static char *payload_value(const char *payload, const char *key)
{
    char pat[24];
    const char *hit, *end;
    int sn = snprintf(pat, sizeof(pat), "\"%s\":\"", key);
    if (sn <= 0 || (size_t)sn >= sizeof(pat)) return NULL;
    hit = strstr(payload, pat);
    if (!hit) return NULL;
    hit += (size_t)sn;
    end = strchr(hit, '"');
    if (!end) return NULL;
    return dup_n(hit, (size_t)(end - hit));
}

/* extract the id (the leading "id":N) */
static world_obj_id payload_id(const char *payload)
{
    const char *p = strstr(payload, "\"id\":");
    world_obj_id v = 0;
    if (!p) return 0;
    p += 5;
    while (*p >= '0' && *p <= '9') {
        v = v * 10 + (*p - '0');
        p++;
    }
    return v;
}

/* fields: everything after ,"fields": minus the payload's
 * closing brace — a borrowed view into the entry's own text */
static const char *payload_fields(const char *payload, size_t *n)
{
    const char *hit = strstr(payload, ",\"fields\":");
    size_t len;
    if (!hit) return NULL;
    hit += 10;
    len = strlen(hit);
    if (len == 0 || hit[len - 1] != '}') return NULL;
    *n = len - 1;
    return hit;
}

/* apply one world entry's effect to a resolved object */
static int apply_entry(const char *kind, const char *payload,
                        world__wobj *w, world_seq stamp)
{
    char *type, *copy;
    const char *f;
    size_t n;

    if (strcmp(kind, "world.erase") == 0) {
        world__wobj_clear(w);
        w->stamp = stamp;
        return 0;
    }
    if (strcmp(kind, "world.create") == 0) {
        type = payload_value(payload, "type");
        f = payload_fields(payload, &n);
        copy = f ? dup_n(f, n) : NULL;
        if (type && copy) {
            free(w->type);
            free(w->fields);
            w->type = type;
            w->fields = copy;
            w->stamp = stamp;
            return 0;
        } else {
            free(type);
            free(copy);
            return -1;              /* a refused copy is a REFUSED
                                      * entry, never a dropped object (the
                                      * fault battery: the snapshot read a
                                      * failed create as an erase) */
        }
    }
    if (strcmp(kind, "world.act") == 0) {
        f = payload_fields(payload, &n);
        copy = f ? dup_n(f, n) : NULL;
        if (copy) {
            free(w->fields);
            w->fields = copy;
            w->stamp = stamp;
            return 0;
        }
        return -1;                  /* stale fields are a lie too */
    }
    return 0;
}

/* does this entry speak about object id? */
static int entry_touches(const world_entry *e, world_obj_id id)
{
    return strncmp(e->kind, "world.", 6) == 0 &&
           payload_id(e->payload) == id;
}

/* ================= the world fold (K1) ============================= */

void world__wobj_clear(world__wobj *w)
{
    free(w->type);
    free(w->fields);
    w->type = NULL;
    w->fields = NULL;
}

void world__wobj_free(world__wobj *w)
{
    world__wobj_clear(w);
}

/* resolve one object as of the visible prefix [1..upto]:
 * the epoch snapshot (the world at the fold) + the live window. */
int world__at(const world *a, world_obj_id id, world_seq upto,
                   world__wobj *out)
{
    size_t i;
    int present = 0;

    memset(out, 0, sizeof(*out));
    out->id = id;
    if (!a || id <= 0) return 0;
    if (upto < (world_seq)a->base) return -1;    /* folded away */

    for (i = 0; i < a->n_world_epoch; i++) {
        if (a->world_epoch[i].id == id) {
            if (a->world_epoch[i].fields) {
                char *t = world_strdup(a->world_epoch[i].type);
                char *f = world_strdup(a->world_epoch[i].fields);
                if (t && f) {
                    free(out->type);
                    free(out->fields);
                    out->type = t;
                    out->fields = f;
                    out->stamp = a->world_epoch[i].stamp;
                    present = 1;
                } else {
                    free(t);
                    free(f);
                }
            }
            break;
        }
    }
    for (i = a->base + 1; i <= (size_t)upto && i <= a->n; i++) {
        const world_entry *e = &a->entries[i - 1 - a->base].pub;
        if (!entry_touches(e, id)) continue;
        if (apply_entry(e->kind, e->payload, out, e->seq) != 0) {
            world__wobj_clear(out);       /* a refused copy: this read
                                           * cannot answer — -2, told
                                           * apart from -1 (folded
                                           * away), so a validation
                                           * can refuse without calling
                                           * it a conflict (ADR-0122) */
            return -2;
        }
        present = (out->fields != NULL);
    }
    return present;
}

/* the provisional resolution: the visible present + the open
 * turn's buffered acts — the PRESENTED world (settle and frame
 * build against it; the turn's acts carry stamps base+j) */
int world__prov(const world *a, world_obj_id id, world__wobj *out)
{
    const struct world_turn *t;
    size_t j;
    int present;

    if (!a) {                       /* world__at's absent answer, made
                                      * local: the argument below reads
                                      * a->cursor BEFORE the callee's
                                      * own guard runs, so the NULL
                                      * check belongs ahead of it (the
                                      * order cppcheck flagged), with
                                      * out's zeroing kept — world__at's
                                      * entry contract for every caller
                                      * that cleans up on the failure */
        memset(out, 0, sizeof(*out));
        out->id = id;
        return 0;
    }
    present = world__at(a, id, (world_seq)a->cursor, out);
    if (present < 0) return present;
    t = a->open_turn;
    if (!t || t->status != WORLD_TURN_OPEN) return present;

    for (j = 0; j < t->nacts; j++) {
        const tact *ac = &t->acts[j];
        if (ac->id != id) continue;
        if (ac->kind == TACT_CREATE) {
            char *ty = world_strdup(ac->type);
            char *fl = world_strdup(ac->fields);
            if (ty && fl) {
                free(out->type);
                free(out->fields);
                out->type = ty;
                out->fields = fl;
            } else {
                free(ty);
                free(fl);
            }
        } else if (ac->kind == TACT_ACT) {
            char *fl = world_strdup(ac->fields);
            if (fl) {
                free(out->fields);
                out->fields = fl;
            }
        } else {                    /* TACT_ERASE */
            world__wobj_clear(out);
        }
        out->stamp = t->base + (world_seq)(j + 1);
        present = (out->fields != NULL);
    }
    return present;
}

/* the membership stamp: the last visible create/erase; the turn's
 * buffered create/erase acts ride on top (provisional) */
world_seq world__member_stamp(const world *a, int provisional)
{
    const struct world_turn *t;
    world_seq m = 0;
    size_t i;

    if (!a) return 0;
    if (a->n_world_epoch > 0) m = (world_seq)a->base;
    for (i = a->base + 1; i <= a->cursor && i <= a->n; i++) {
        const world_entry *e = &a->entries[i - 1 - a->base].pub;
        if (strcmp(e->kind, "world.create") == 0 ||
            strcmp(e->kind, "world.erase") == 0)
            m = e->seq;
    }
    if (provisional) {
        t = a->open_turn;
        if (t && t->status == WORLD_TURN_OPEN) {
            size_t j;
            for (j = 0; j < t->nacts; j++) {
                if (t->acts[j].kind == TACT_CREATE ||
                    t->acts[j].kind == TACT_ERASE)
                    m = t->base + (world_seq)(j + 1);
            }
        }
    }
    return m;
}

/* the world at upto as a full map (compaction's snapshot) */
int world__snapshot(const world *a, world_seq upto,
                         world__wobj **out, size_t *nout)
{
    world__wobj *arr = NULL;
    size_t n = 0, cap = 0, i;

    *out = NULL;
    *nout = 0;
    if (!a || upto < (world_seq)a->base) return -1;

    for (i = 0; i < a->n_world_epoch; i++) {
        if (!a->world_epoch[i].fields) continue;   /* tombstone */
        if (n == cap) {
            world__wobj *na;        /* the temp-pointer form: on failure
                                     * arr still points at the original
                                     * and the fail path frees it whole
                                     * (the direct-assign form NULLs arr
                                     * and leaks it — cppcheck's
                                     * memleakOnRealloc) */
            cap = cap ? cap * 2 : 8;
            na = (world__wobj *)realloc(arr, cap * sizeof(*na));
            if (!na) goto fail;
            arr = na;
        }
        arr[n].id = a->world_epoch[i].id;
        arr[n].type = world_strdup(a->world_epoch[i].type);
        arr[n].fields = world_strdup(a->world_epoch[i].fields);
        arr[n].stamp = a->world_epoch[i].stamp;
        if (!arr[n].type || !arr[n].fields) {
            /* the half-filled slot is not in [0..n): free it here
             * (the fault battery's leak report found it) */
            world__wobj_free(&arr[n]);
            goto fail;
        }
        n++;
    }
    for (i = a->base + 1; i <= (size_t)upto && i <= a->n; i++) {
        const world_entry *e = &a->entries[i - 1 - a->base].pub;
        world_obj_id id;
        size_t k;
        if (strncmp(e->kind, "world.", 6) != 0) continue;
        id = payload_id(e->payload);
        for (k = 0; k < n; k++) if (arr[k].id == id) break;
        if (k == n) {                /* not present: a create begins */
            if (strcmp(e->kind, "world.create") != 0) continue;
            if (n == cap) {
                world__wobj *na;    /* the temp-pointer form, the same
                                     * discipline as above */
                cap = cap ? cap * 2 : 8;
                na = (world__wobj *)realloc(arr, cap * sizeof(*na));
                if (!na) goto fail;
                arr = na;
            }
            memset(&arr[n], 0, sizeof(arr[n]));
            arr[n].id = id;
            n++;
        }
        if (apply_entry(e->kind, e->payload, &arr[k], e->seq) != 0)
            goto fail;              /* the snapshot is whole or nothing: a
                                      * dropped object here would ride the
                                      * epoch and vanish at the fold */

        if (!arr[k].fields) {        /* erased: drop the slot */
            size_t m;
            for (m = k; m + 1 < n; m++) arr[m] = arr[m + 1];
            n--;
        }
    }
    *out = arr;
    *nout = n;
    return 0;
fail:
    for (i = 0; i < n; i++) world__wobj_free(&arr[i]);
    free(arr);
    return -1;
}

/* ================= K1: the public world face ====================== */

world_obj_id world_create(world *a, const char *type,
                              const char *fields_json, world_actor who)
{
    world_obj_id id;
    world_buf pb;
    world_seq got;

    if (!a || bad_token(type) || !fields_json) return 0;
    if (!world__type_find(a, type)) return 0;
    id = a->next_obj_id++;
    memset(&pb, 0, sizeof(pb));
    world_buf_printf(&pb, "{\"id\":%lld,\"type\":\"%s\",\"fields\":",
                    (long long)id, type);
    world_buf_puts(&pb, fields_json);
    world_buf_putc(&pb, '}');
    got = pb.oom ? 0 : world__commit(a, "world.create", pb.p, NULL, 0, who,
                                     NULL, NULL, NULL, NULL);
    world_buf_free(&pb);
    if (got == 0) {
        /* the payload or the gate was refused (allocation only): the
         * id was handed to no one — the mint reclaims it, refused
         * creates stay dense */
        a->next_obj_id--;
        return 0;
    }
    return id;
}

world_seq world_act(world *a, world_obj_id id, const char *verb,
                        const char *fields_json, world_actor who)
{
    world__wobj w;
    world_buf pb;
    const world_type_def *def;
    const world_verb *v;
    world_seq got;

    if (!a || !verb || !fields_json) return 0;
    if (world__at(a, id, (world_seq)a->cursor, &w) != 1) {
        return 0;                    /* absent in the visible present */
    }
    def = world__type_find(a, w.type);
    if (!def) goto out;
    for (v = def->verbs; v && v->verb; v++) {
        if (strcmp(v->verb, verb) == 0) break;
    }
    if (!v || !v->verb) goto out;   /* undeclared: refused */
    if (v->afforded && !v->afforded(def->ctx, id, w.fields)) goto out;

    memset(&pb, 0, sizeof(pb));
    world_buf_printf(&pb, "{\"id\":%lld,\"verb\":\"%s\",\"fields\":",
                    (long long)id, verb);
    world_buf_puts(&pb, fields_json);
    world_buf_putc(&pb, '}');
    got = pb.oom ? 0 : world__commit(a, "world.act", pb.p, NULL, 0, who,
                                     NULL, NULL, NULL, NULL);
    world_buf_free(&pb);
    world__wobj_free(&w);
    return got;
out:
    world__wobj_free(&w);
    return 0;
}

world_seq world_erase(world *a, world_obj_id id, world_actor who)
{
    world__wobj w;
    world_buf pb;
    world_seq got;

    if (!a) return 0;
    if (world__at(a, id, (world_seq)a->cursor, &w) != 1) return 0;
    world__wobj_free(&w);
    memset(&pb, 0, sizeof(pb));
    world_buf_printf(&pb, "{\"id\":%lld}", (long long)id);
    got = pb.oom ? 0 : world__commit(a, "world.erase", pb.p, NULL, 0, who,
                                     NULL, NULL, NULL, NULL);
    world_buf_free(&pb);
    return got;
}

bool world_has(const world *a, world_obj_id id)
{
    world__wobj w;
    int present;

    if (!a) return false;
    present = world__at(a, id, (world_seq)a->cursor, &w);
    world__wobj_free(&w);
    return present == 1;
}

world_seq world_stamp(const world *a, world_obj_id id)
{
    world__wobj w;
    world_seq s;

    if (!a) return 0;
    world__at(a, id, (world_seq)a->cursor, &w);
    s = w.fields ? w.stamp : 0;
    world__wobj_free(&w);
    return s;
}

size_t world_each(const world *a, world_obj_id *out, size_t max)
{
    world__wobj *map = NULL;
    size_t n = 0, i, written = 0;

    if (!a) return 0;
    if (world__snapshot(a, (world_seq)a->cursor, &map, &n) != 0)
        return 0;
    for (i = 0; i < n; i++) {
        if (out && written < max) out[written] = map[i].id;
        written++;
    }
    for (i = 0; i < n; i++) world__wobj_free(&map[i]);
    free(map);
    return written;
}

const char *world_type(world *a, world_obj_id id)
{
    if (!a) return NULL;
    world__wobj_free(&a->wscratch);
    if (world__at(a, id, (world_seq)a->cursor, &a->wscratch) != 1)
        return NULL;
    return a->wscratch.type;
}

const char *world_fields(world *a, world_obj_id id)
{
    if (!a) return NULL;
    world__wobj_free(&a->wscratch);
    if (world__at(a, id, (world_seq)a->cursor, &a->wscratch) != 1)
        return NULL;
    return a->wscratch.fields;
}

/* ================= K2: the turn =================================== */

/* the turn is session-scoped: ONE object, reused (the kernel owns
 * it; the pointer is valid while the turn is in flight — world_close
 * is the owner of last resort) */
/* free the buffered acts' owned strings and forget them (the ONE
 * place the buffers die: reset and abort both route here — the
 * discipline ASan checked, after the first draft's abort dropped
 * the count without freeing the strings) */
static void turn_drop_acts(world_turn *t)
{
    size_t i;

    for (i = 0; i < t->nacts; i++) {
        free(t->acts[i].verb);
        free(t->acts[i].type);
        free(t->acts[i].fields);
    }
    t->nacts = 0;
}

static void turn_reset(world_turn *t, world *a, world_actor who)
{
    turn_drop_acts(t);
    t->nreads = 0;
    t->ncreated = 0;
    t->nconflicts = 0;
    t->a = a;
    t->who = who;
    t->base = world_now(a);
    t->status = WORLD_TURN_OPEN;
    world__wobj_free(&t->scratch);
}

world_turn *world_turn_open(world *a, world_actor who)
{
    if (!a) return NULL;
    if (a->open_turn) return NULL;  /* one turn in flight, ever */
    if (!a->turn_free) {
        a->turn_free = (world_turn *)calloc(1, sizeof(*a->turn_free));
        if (!a->turn_free) return NULL;
    }
    turn_reset(a->turn_free, a, who);
    a->open_turn = a->turn_free;
    return a->turn_free;
}

world_turn_status_val world_turn_status(const world_turn *t)
{
    return t ? (world_turn_status_val)t->status : WORLD_TURN_ABORTED;
}

/* note a read into the read-set; 1 noted (or already there), 0
 * REFUSED. A refused note must reach the caller: a lost read is a
 * lost conflict check (the first draft dropped the obligation and
 * kept the act — the fault battery walked the path "the battery
 * never walks", ADR-0122). */
static int turn_note_read(world_turn *t, world_obj_id id)
{
    size_t i;

    for (i = 0; i < t->nreads; i++)
        if (t->reads[i] == id) return 1;
    if (t->nreads == t->capreads) {
        size_t ncap = t->capreads ? t->capreads * 2 : 8;
        world_obj_id *nr = (world_obj_id *)realloc(t->reads,
                                                 ncap * sizeof(*nr));
        if (!nr) return 0;
        t->reads = nr;
        t->capreads = ncap;
    }
    t->reads[t->nreads++] = id;
    return 1;
}

const char *world_turn_read(world_turn *t, world_obj_id id)
{
    if (!t || t->status != WORLD_TURN_OPEN) return NULL;
    if (!turn_note_read(t, id)) return NULL;   /* a read whose
                                                * obligation cannot be
                                                * kept is not a read */
    world__wobj_free(&t->scratch);
    if (world__prov(t->a, id, &t->scratch) != 1) return NULL;
    return t->scratch.fields;
}

const char *world_turn_get(world_turn *t, world_obj_id id)
{
    if (!t || t->status != WORLD_TURN_OPEN) return NULL;
    world__wobj_free(&t->scratch);
    if (world__prov(t->a, id, &t->scratch) != 1) return NULL;
    return t->scratch.fields;
}

/* the provisional affordance gate: what may act on the object NOW */
static int turn_afforded(const world_turn *t, world_obj_id id,
                         const char *verb)
{
    world__wobj w;
    const world_type_def *def;
    const world_verb *v;
    int ok = 0;

    if (world__prov(t->a, id, &w) != 1) return 0;
    def = world__type_find(t->a, w.type);
    if (!def) goto out;
    for (v = def->verbs; v && v->verb; v++)
        if (strcmp(v->verb, verb) == 0) break;
    if (!v || !v->verb) goto out;
    if (v->afforded && !v->afforded(def->ctx, id, w.fields)) goto out;
    ok = 1;
out:
    world__wobj_free(&w);
    return ok;
}

static tact *turn_push(world_turn *t)
{
    if (t->nacts == t->capacts) {
        size_t ncap = t->capacts ? t->capacts * 2 : 8;
        tact *na = (tact *)realloc(t->acts, ncap * sizeof(*na));
        if (!na) return NULL;
        t->acts = na;
        t->capacts = ncap;
    }
    memset(&t->acts[t->nacts], 0, sizeof(tact));
    return &t->acts[t->nacts++];
}

world_obj_id world_turn_create(world_turn *t, const char *type,
                             const char *fields_json)
{
    tact *ac;
    world_obj_id id;

    if (!t || t->status != WORLD_TURN_OPEN) return 0;
    if (bad_token(type) || !fields_json) return 0;
    if (!world__type_find(t->a, type)) return 0;
    ac = turn_push(t);
    if (!ac) return 0;
    id = t->a->next_obj_id++;
    ac->kind = TACT_CREATE;
    ac->id = id;
    ac->type = world_strdup(type);
    ac->fields = world_strdup(fields_json);
    if (!ac->type || !ac->fields) {
        free(ac->type);
        free(ac->fields);
        t->nacts--;
        return 0;
    }
    if (t->ncreated == t->capcreated) {
        size_t ncap = t->capcreated ? t->capcreated * 2 : 8;
        world_obj_id *nc = (world_obj_id *)realloc(t->created,
                                                 ncap * sizeof(*nc));
        if (!nc) return id;          /* the act is buffered; the
                                      * exemption bookkeeping lost —
                                      * validation turns strict */
        t->created = nc;
        t->capcreated = ncap;
    }
    t->created[t->ncreated++] = id;
    return id;
}

/* ---- K2, the staged write (ADR-0124): composition as a turn ---- */

/* the turn's staged entry for one object, or NULL */
static tact *turn_find_staged(world_turn *t, world_obj_id id)
{
    size_t i;
    for (i = 0; i < t->nacts; i++)
        if (t->acts[i].staged && t->acts[i].id == id)
            return &t->acts[i];
    return NULL;
}

int world_turn_stage(world_turn *t, world_obj_id id, const char *verb,
                     const char *fields_json)
{
    tact *ac;

    if (!t || t->status != WORLD_TURN_OPEN) return 0;
    if (!verb || !fields_json) return 0;
    /* a buffered (appending) act on the same object already refuses
     * the mix from its side; refuse it from this side too */
    {
        size_t i;
        for (i = 0; i < t->nacts; i++)
            if (!t->acts[i].staged && t->acts[i].id == id &&
                t->acts[i].kind != TACT_CREATE)
                return 0;
    }
    /* K4 at stage time, against the PROVISIONAL world — the same
     * rule world_turn_act applies at buffer time */
    if (!turn_afforded(t, id, verb)) return 0;

    ac = turn_find_staged(t, id);
    if (ac) {
        /* the re-stage REPLACES: one object, one provisional state,
         * updated wholesale (a composition is ONE state, never a
         * history of keystrokes). The entry keeps its position */
        char *nv = world_strdup(verb);
        char *nf = world_strdup(fields_json);
        if (!nv || !nf) { free(nv); free(nf); return 0; }
        free(ac->verb);
        free(ac->fields);
        ac->verb = nv;
        ac->fields = nf;
        return 1;
    }

    ac = turn_push(t);
    if (!ac) return 0;
    ac->kind = TACT_ACT;
    ac->id = id;
    ac->staged = true;
    ac->verb = world_strdup(verb);
    ac->fields = world_strdup(fields_json);
    if (!ac->verb || !ac->fields) {
        free(ac->verb);
        free(ac->fields);
        t->nacts--;
        ac->staged = false;
        return 0;
    }
    if (!turn_note_read(t, id)) {    /* staging reads the object too:
                                       * the read-set must prove it
                                       * unchanged since the base */
        free(ac->verb);
        free(ac->fields);
        t->nacts--;
        return 0;
    }
    return 1;
}

int world_turn_act(world_turn *t, world_obj_id id, const char *verb,
                  const char *fields_json)
{
    tact *ac;

    if (!t || t->status != WORLD_TURN_OPEN) return 0;
    if (!verb || !fields_json) return 0;
    /* K2 (ADR-0124): a buffered act and a staged write on one object
     * would land in an order the turn never chose — refuse the mix */
    if (turn_find_staged(t, id)) return 0;
    if (!turn_afforded(t, id, verb)) return 0;
    ac = turn_push(t);
    if (!ac) return 0;
    ac->kind = TACT_ACT;
    ac->id = id;
    ac->verb = world_strdup(verb);
    ac->fields = world_strdup(fields_json);
    if (!ac->verb || !ac->fields) {
        free(ac->verb);
        free(ac->fields);
        t->nacts--;
        return 0;
    }
    if (!turn_note_read(t, id)) {    /* acting reads the object: a
                                      * refused read obligation
                                      * un-buffers the act */
        free(ac->verb);
        free(ac->fields);
        t->nacts--;
        return 0;
    }
    return 1;
}

int world_turn_erase(world_turn *t, world_obj_id id)
{
    tact *ac;

    if (!t || t->status != WORLD_TURN_OPEN) return 0;
    if (turn_find_staged(t, id)) return 0;   /* the same mix refusal */
    /* erase is afforded iff the object is provisionally present */
    {
        world__wobj w;
        int p = world__prov(t->a, id, &w);
        world__wobj_free(&w);
        if (p != 1) return 0;
    }
    ac = turn_push(t);
    if (!ac) return 0;
    ac->kind = TACT_ERASE;
    ac->id = id;
    if (!turn_note_read(t, id)) {    /* erasing reads the object too */
        t->nacts--;
        return 0;
    }
    return 1;
}

static int turn_created(const world_turn *t, world_obj_id id)
{
    size_t k;
    for (k = 0; k < t->ncreated; k++)
        if (t->created[k] == id) return 1;
    return 0;
}

/* the base validation: every read object present and unchanged
 * since the base world (the stamp comparison catches every shape
 * of staleness: an appended act, an undo crossing the base, and a
 * re-committed entry after truncation — the stamp differs in all
 * three) */
/* validate the read-set against the base; 0 answered (conflicts are
 * listed), -1 the validation itself could not be run — a read whose
 * copy was refused (-2: allocation), or a conflict that could not be
 * listed (the first draft SKIPPED an unlistable conflict and let the
 * commit through — "the validation stays strict" was the opposite of
 * what the code did; the fault battery named it, ADR-0122). A refused
 * validation is never a conflict and never a pass. */
static int turn_validate(world_turn *t)
{
    world *a = t->a;
    size_t i;

    t->nconflicts = 0;
    for (i = 0; i < t->nreads; i++) {
        world_obj_id id = t->reads[i];
        world__wobj v, b;
        int pv, pb;

        if (turn_created(t, id)) continue;
        memset(&v, 0, sizeof(v));
        memset(&b, 0, sizeof(b));
        pv = world__at(a, id, (world_seq)a->cursor, &v);
        pb = world__at(a, id, t->base, &b);
        if (pv == -2 || pb == -2) {
            world__wobj_free(&v);
            world__wobj_free(&b);
            t->nconflicts = 0;
            return -1;
        }
        if (pv != pb || (pv == 1 && v.stamp != b.stamp)) {
            if (t->nconflicts == t->capconflicts) {
                size_t ncap = t->capconflicts ? t->capconflicts * 2 : 8;
                world_obj_id *nc = (world_obj_id *)realloc(
                    t->conflicts, ncap * sizeof(*nc));
                if (!nc) {
                    world__wobj_free(&v);
                    world__wobj_free(&b);
                    t->nconflicts = 0;
                    return -1;   /* a conflict that cannot be listed
                                   * stops the commit; it never lets it
                                   * through */
                }
                t->conflicts = nc;
                t->capconflicts = ncap;
            }
            t->conflicts[t->nconflicts++] = id;
        }
        world__wobj_free(&v);
        world__wobj_free(&b);
    }
    return 0;
}

/* commit one buffered act through the single gate */
static world_seq commit_tact(world_turn *t, const tact *ac)
{
    world_buf pb;
    world_seq got = 0;

    memset(&pb, 0, sizeof(pb));
    if (ac->kind == TACT_CREATE) {
        world_buf_printf(&pb,
                        "{\"id\":%lld,\"type\":\"%s\",\"fields\":",
                        (long long)ac->id, ac->type);
        world_buf_puts(&pb, ac->fields);
        world_buf_putc(&pb, '}');
        got = pb.oom ? 0 : world__commit(t->a, "world.create", pb.p, NULL, 0,
                                     t->who, NULL, NULL, NULL, NULL);
    } else if (ac->kind == TACT_ACT) {
        world_buf_printf(&pb,
                        "{\"id\":%lld,\"verb\":\"%s\",\"fields\":",
                        (long long)ac->id, ac->verb);
        world_buf_puts(&pb, ac->fields);
        world_buf_putc(&pb, '}');
        got = pb.oom ? 0 : world__commit(t->a, "world.act", pb.p, NULL, 0,
                                     t->who, NULL, NULL, NULL, NULL);
    } else {
        world_buf_printf(&pb, "{\"id\":%lld}", (long long)ac->id);
        got = pb.oom ? 0 : world__commit(t->a, "world.erase", pb.p, NULL, 0,
                                     t->who, NULL, NULL, NULL, NULL);
    }
    
    world_buf_free(&pb);
    return got;
}

static int turn_commit(world_turn *t, int force)
{
    size_t i;

    if (!t || !t->a) return -1;
    if (t->status != WORLD_TURN_OPEN && t->status != WORLD_TURN_CONFIRM)
        return -1;
    if (t->nacts == 0) return -1;   /* an empty turn is not an act */

    if (turn_validate(t) != 0) return -1;   /* stays OPEN, nothing applied */
    if (t->nconflicts > 0 && !force) {
        t->status = WORLD_TURN_CONFIRM;
        return 0;                    /* nothing applied, loudly */
    }
    for (i = 0; i < t->nacts; i++) {
        world_seq got = commit_tact(t, &t->acts[i]);
        if (got != 0) continue;
        /* a failure mid-flush ROLLS BACK the acts that landed: a
         * gesture lands whole or not at all, and the turn stays
         * open for the actor's retry or abort (ADR-0122 — the
         * first draft returned here with the first acts committed
         * and the retry doubled them). The failed record's slot was
         * left clean by the gate. */
        while (i > 0) {
            world_rec *r = &t->a->entries[t->a->n - 1 - t->a->base];
            world_free_rec(r);
            memset(r, 0, sizeof(*r));
            t->a->n--;
            t->a->cursor--;
            i--;
        }
        return -1;
    }
    t->status = WORLD_TURN_COMMITTED;
    if (t->a->open_turn == t) t->a->open_turn = NULL;
    return 1;
}

int world_turn_commit(world_turn *t)
{
    return turn_commit(t, 0);
}

int world_turn_force(world_turn *t)
{
    return turn_commit(t, 1);
}

size_t world_turn_conflicts(const world_turn *t, world_obj_id *out,
                           size_t max)
{
    size_t i, written = 0;

    if (!t) return 0;
    for (i = 0; i < t->nconflicts; i++) {
        if (out && written < max) out[written] = t->conflicts[i];
        written++;
    }
    return written;
}

void world_turn_abort(world_turn *t)
{
    if (!t || !t->a) return;
    if (t->status == WORLD_TURN_COMMITTED ||
        t->status == WORLD_TURN_ABORTED)
        return;
    turn_drop_acts(t);              /* the buffers die here, freed
                                     * (the first draft dropped the
                                     * count and kept the strings —
                                     * the leak ASan caught) */
    t->status = WORLD_TURN_ABORTED;
    t->nconflicts = 0;
    /* the minted ids are NOT reclaimed: the caller held them;
     * identity is never reused (K1's law) */
    if (t->a->open_turn == t) t->a->open_turn = NULL;
}

/* The compaction guard's TURN arm (ADR-0119): an open (or
 * confirm-awaiting) turn's read-set was validated against the
 * world AT ITS BASE; a fold that would pass the base (base <
 * floor) makes the base unanswerable (world__at answers -1
 * below the floor), and the validation would list every read as
 * a conflict — conflating "another actor changed it" with
 * "cannot prove". The refusal is the ADR-0100 stance applied to
 * the turn: the fold waits one gesture. A floor at or below the
 * base is fine: the epoch's world snapshot answers [1..floor],
 * and the live window covers the rest. */
bool world__turns_foldable(const world *a, world_seq floor)
{
    const struct world_turn *t;

    if (!a) return true;
    t = a->open_turn;
    if (!t) return true;               /* no gesture in flight */
    if (t->status != WORLD_TURN_OPEN &&
        t->status != WORLD_TURN_CONFIRM)
        return true;                   /* spent turns hold no reads */
    return (world_seq)t->base >= floor;
}

/* ================= K4: the vocabulary ============================= */

void world_vocab_define(world *a, const world_type_def *def)
{
    /* redefinition replaces (a session may re-define after restore) */
    size_t i;

    if (!a || !def || bad_token(def->type) || !def->verbs) return;
    for (i = 0; i < a->ntypes; i++) {
        if (strcmp(a->types[i].type, def->type) == 0) {
            free((char *)a->types[i].type);
            a->types[i] = *def;
            a->types[i].type = world_strdup(def->type);
            return;
        }
    }
    if (a->ntypes == a->captypes) {
        size_t ncap = a->captypes ? a->captypes * 2 : 8;
        world_type_def *nt = (world_type_def *)realloc(a->types,
                                                ncap * sizeof(*nt));
        if (!nt) return;
        a->types = nt;
        a->captypes = ncap;
    }
    a->types[a->ntypes] = *def;
    a->types[a->ntypes].type = world_strdup(def->type);
    if (a->types[a->ntypes].type) a->ntypes++;
}

const world_type_def *world__type_find(const world *a, const char *type)
{
    size_t i;
    if (!a || !type) return NULL;
    for (i = 0; i < a->ntypes; i++)
        if (strcmp(a->types[i].type, type) == 0) return &a->types[i];
    return NULL;
}

static size_t afford_list(const world *a, world_obj_id id,
                           const world__wobj *w,
                           const char **out, size_t max)
{
    const world_type_def *def;
    const world_verb *v;
    size_t written = 0;

    def = world__type_find(a, w->type);
    if (!def) return 0;
    for (v = def->verbs; v && v->verb; v++) {
        if (!v->afforded || v->afforded(def->ctx, id, w->fields)) {
            if (out && written < max) out[written] = v->verb;
            written++;
        }
    }
    return written;
}

size_t world_affordances(const world *a, world_obj_id id,
                        const char **out, size_t max)
{
    world__wobj w;
    size_t n;

    if (!a) return 0;
    if (world__at(a, id, (world_seq)a->cursor, &w) != 1) return 0;
    n = afford_list(a, id, &w, out, max);
    world__wobj_free(&w);
    return n;
}

size_t world_turn_affordances(const world_turn *t, world_obj_id id,
                             const char **out, size_t max)
{
    world__wobj w;
    size_t n;

    if (!t || !t->a) return 0;
    if (world__prov(t->a, id, &w) != 1) return 0;
    n = afford_list(t->a, id, &w, out, max);
    world__wobj_free(&w);
    return n;
}

/* ================= the epoch's and close's faces =================== */

void world__resync_mint(world *a)
{
    size_t i;

    if (!a) return;
    for (i = a->base + 1; i <= a->cursor && i <= a->n; i++) {
        const world_entry *e = &a->entries[i - 1 - a->base].pub;
        world_obj_id id;
        if (strcmp(e->kind, "world.create") != 0) continue;
        id = payload_id(e->payload);
        if (id >= a->next_obj_id) a->next_obj_id = id + 1;
    }
    for (i = 0; i < a->n_world_epoch; i++) {
        if (a->world_epoch[i].id >= a->next_obj_id)
            a->next_obj_id = a->world_epoch[i].id + 1;
    }
}

void world__close_session(world *a)
{
    size_t i;

    if (!a) return;
    if (a->open_turn) {
        world_turn_abort(a->open_turn);   /* the turn never happened */
        a->open_turn = NULL;
    }
    if (a->turn_free) {
        for (i = 0; i < a->turn_free->nacts; i++) {
            free(a->turn_free->acts[i].verb);
            free(a->turn_free->acts[i].type);
            free(a->turn_free->acts[i].fields);
        }
        free(a->turn_free->reads);
        free(a->turn_free->acts);
        free(a->turn_free->created);
        free(a->turn_free->conflicts);
        world__wobj_free(&a->turn_free->scratch);
        free(a->turn_free);
        a->turn_free = NULL;
    }
    for (i = 0; i < a->n_world_epoch; i++)
        world__wobj_free(&a->world_epoch[i]);
    free(a->world_epoch);
    a->world_epoch = NULL;
    a->n_world_epoch = 0;
    for (i = 0; i < a->ntypes; i++) free((char *)a->types[i].type);
    free(a->types);
    a->types = NULL;
    a->ntypes = a->captypes = 0;
    world__wobj_free(&a->wscratch);
}
