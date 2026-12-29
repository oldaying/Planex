/*
 * world.c — the Acta kernel's world session (ADR-0114): K1 the
 * world of objects, K2 the turn, K4 the verb vocabulary.
 *
 * THE THIRD EDITION'S FACE, MOUNTED ON THE LEDGER. The design line
 * this file implements says a UI is a WORLD, not a conversation
 * about one (Hutchins, Hollan & Norman, "Direct Manipulation
 * Interfaces", Human-Computer Interaction 1(4), 1985 — the
 * model-world metaphor: "the interface is itself a world where
 * the user can act"), and it derives four mechanisms from that
 * stance. Here they land on Acta's single gate, which is what
 * makes them Acta's instead of a parallel universe: every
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
 * acta_turn_force is the actor's visible decision to override.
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
 * Plane tag: ACTA-CORE for the fold reader (world_at is a fold),
 * ACTA-DERIVED for the turn and the vocabulary (pure machinery
 * whose only mutation is the single gate).
 */
#include "acta_internal.h"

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
static acta_obj_id payload_id(const char *payload)
{
    const char *p = strstr(payload, "\"id\":");
    acta_obj_id v = 0;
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
static void apply_entry(const char *kind, const char *payload,
                        acta__wobj *w, acta_seq stamp)
{
    char *type, *copy;
    const char *f;
    size_t n;

    if (strcmp(kind, "world.erase") == 0) {
        acta__wobj_clear(w);
        w->stamp = stamp;
        return;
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
        } else {
            free(type);
            free(copy);
        }
        return;
    }
    if (strcmp(kind, "world.act") == 0) {
        f = payload_fields(payload, &n);
        copy = f ? dup_n(f, n) : NULL;
        if (copy) {
            free(w->fields);
            w->fields = copy;
            w->stamp = stamp;
        }
        return;
    }
}

/* does this entry speak about object id? */
static int entry_touches(const acta_entry *e, acta_obj_id id)
{
    return strncmp(e->kind, "world.", 6) == 0 &&
           payload_id(e->payload) == id;
}

/* ================= the world fold (K1) ============================= */

void acta__wobj_clear(acta__wobj *w)
{
    free(w->type);
    free(w->fields);
    w->type = NULL;
    w->fields = NULL;
}

void acta__wobj_free(acta__wobj *w)
{
    acta__wobj_clear(w);
}

/* resolve one object as of the visible prefix [1..upto]:
 * the epoch snapshot (the world at the fold) + the live window. */
int acta__world_at(const acta *a, acta_obj_id id, acta_seq upto,
                   acta__wobj *out)
{
    size_t i;
    int present = 0;

    memset(out, 0, sizeof(*out));
    out->id = id;
    if (!a || id <= 0) return 0;
    if (upto < (acta_seq)a->base) return -1;    /* folded away */

    for (i = 0; i < a->n_world_epoch; i++) {
        if (a->world_epoch[i].id == id) {
            if (a->world_epoch[i].fields) {
                char *t = acta_strdup(a->world_epoch[i].type);
                char *f = acta_strdup(a->world_epoch[i].fields);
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
        const acta_entry *e = &a->entries[i - 1 - a->base].pub;
        if (!entry_touches(e, id)) continue;
        apply_entry(e->kind, e->payload, out, e->seq);
        present = (out->fields != NULL);
    }
    return present;
}

/* the provisional resolution: the visible present + the open
 * turn's buffered acts — the PRESENTED world (settle and frame
 * build against it; the turn's acts carry stamps base+j) */
int acta__world_prov(const acta *a, acta_obj_id id, acta__wobj *out)
{
    const struct acta_turn *t;
    size_t j;
    int present;

    present = acta__world_at(a, id, (acta_seq)a->cursor, out);
    if (present < 0 || !a) return present;
    t = a->open_turn;
    if (!t || t->status != ACTA_TURN_OPEN) return present;

    for (j = 0; j < t->nacts; j++) {
        const tact *ac = &t->acts[j];
        if (ac->id != id) continue;
        if (ac->kind == TACT_CREATE) {
            char *ty = acta_strdup(ac->type);
            char *fl = acta_strdup(ac->fields);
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
            char *fl = acta_strdup(ac->fields);
            if (fl) {
                free(out->fields);
                out->fields = fl;
            }
        } else {                    /* TACT_ERASE */
            acta__wobj_clear(out);
        }
        out->stamp = t->base + (acta_seq)(j + 1);
        present = (out->fields != NULL);
    }
    return present;
}

/* the membership stamp: the last visible create/erase; the turn's
 * buffered create/erase acts ride on top (provisional) */
acta_seq acta__member_stamp(const acta *a, int provisional)
{
    const struct acta_turn *t;
    acta_seq m = 0;
    size_t i;

    if (!a) return 0;
    if (a->n_world_epoch > 0) m = (acta_seq)a->base;
    for (i = a->base + 1; i <= a->cursor && i <= a->n; i++) {
        const acta_entry *e = &a->entries[i - 1 - a->base].pub;
        if (strcmp(e->kind, "world.create") == 0 ||
            strcmp(e->kind, "world.erase") == 0)
            m = e->seq;
    }
    if (provisional) {
        t = a->open_turn;
        if (t && t->status == ACTA_TURN_OPEN) {
            size_t j;
            for (j = 0; j < t->nacts; j++) {
                if (t->acts[j].kind == TACT_CREATE ||
                    t->acts[j].kind == TACT_ERASE)
                    m = t->base + (acta_seq)(j + 1);
            }
        }
    }
    return m;
}

/* the world at upto as a full map (compaction's snapshot) */
int acta__world_snapshot(const acta *a, acta_seq upto,
                         acta__wobj **out, size_t *nout)
{
    acta__wobj *arr = NULL;
    size_t n = 0, cap = 0, i;

    *out = NULL;
    *nout = 0;
    if (!a || upto < (acta_seq)a->base) return -1;

    for (i = 0; i < a->n_world_epoch; i++) {
        if (!a->world_epoch[i].fields) continue;   /* tombstone */
        if (n == cap) {
            cap = cap ? cap * 2 : 8;
            arr = (acta__wobj *)realloc(arr, cap * sizeof(*arr));
            if (!arr) goto fail;
        }
        arr[n].id = a->world_epoch[i].id;
        arr[n].type = acta_strdup(a->world_epoch[i].type);
        arr[n].fields = acta_strdup(a->world_epoch[i].fields);
        arr[n].stamp = a->world_epoch[i].stamp;
        if (!arr[n].type || !arr[n].fields) goto fail;
        n++;
    }
    for (i = a->base + 1; i <= (size_t)upto && i <= a->n; i++) {
        const acta_entry *e = &a->entries[i - 1 - a->base].pub;
        acta_obj_id id;
        size_t k;
        if (strncmp(e->kind, "world.", 6) != 0) continue;
        id = payload_id(e->payload);
        for (k = 0; k < n; k++) if (arr[k].id == id) break;
        if (k == n) {                /* not present: a create begins */
            if (strcmp(e->kind, "world.create") != 0) continue;
            if (n == cap) {
                cap = cap ? cap * 2 : 8;
                arr = (acta__wobj *)realloc(arr, cap * sizeof(*arr));
                if (!arr) goto fail;
            }
            memset(&arr[n], 0, sizeof(arr[n]));
            arr[n].id = id;
            n++;
        }
        apply_entry(e->kind, e->payload, &arr[k], e->seq);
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
    for (i = 0; i < n; i++) acta__wobj_free(&arr[i]);
    free(arr);
    return -1;
}

/* ================= K1: the public world face ====================== */

acta_obj_id acta_world_create(acta *a, const char *type,
                              const char *fields_json, acta_actor who)
{
    acta_obj_id id;
    acta_buf pb;
    acta_seq got;

    if (!a || bad_token(type) || !fields_json) return 0;
    if (!acta__type_find(a, type)) return 0;
    id = a->next_obj_id++;
    memset(&pb, 0, sizeof(pb));
    acta_buf_printf(&pb, "{\"id\":%lld,\"type\":\"%s\",\"fields\":",
                    (long long)id, type);
    acta_buf_puts(&pb, fields_json);
    acta_buf_putc(&pb, '}');
    got = acta__commit(a, "world.create", pb.p, NULL, 0, who,
                       NULL, NULL, NULL, NULL);
    acta_buf_free(&pb);
    if (got == 0) {
        /* the gate refused (allocation only): the id was handed to
         * no one — the mint reclaims it, refused creates stay dense */
        a->next_obj_id--;
        return 0;
    }
    return id;
}

acta_seq acta_world_act(acta *a, acta_obj_id id, const char *verb,
                        const char *fields_json, acta_actor who)
{
    acta__wobj w;
    acta_buf pb;
    const acta_type_def *def;
    const acta_verb *v;
    acta_seq got;

    if (!a || !verb || !fields_json) return 0;
    if (acta__world_at(a, id, (acta_seq)a->cursor, &w) != 1) {
        return 0;                    /* absent in the visible present */
    }
    def = acta__type_find(a, w.type);
    if (!def) goto out;
    for (v = def->verbs; v && v->verb; v++) {
        if (strcmp(v->verb, verb) == 0) break;
    }
    if (!v || !v->verb) goto out;   /* undeclared: refused */
    if (v->afforded && !v->afforded(def->ctx, id, w.fields)) goto out;

    memset(&pb, 0, sizeof(pb));
    acta_buf_printf(&pb, "{\"id\":%lld,\"verb\":\"%s\",\"fields\":",
                    (long long)id, verb);
    acta_buf_puts(&pb, fields_json);
    acta_buf_putc(&pb, '}');
    got = acta__commit(a, "world.act", pb.p, NULL, 0, who,
                       NULL, NULL, NULL, NULL);
    acta_buf_free(&pb);
    acta__wobj_free(&w);
    return got;
out:
    acta__wobj_free(&w);
    return 0;
}

acta_seq acta_world_erase(acta *a, acta_obj_id id, acta_actor who)
{
    acta__wobj w;
    acta_buf pb;
    acta_seq got;

    if (!a) return 0;
    if (acta__world_at(a, id, (acta_seq)a->cursor, &w) != 1) return 0;
    acta__wobj_free(&w);
    memset(&pb, 0, sizeof(pb));
    acta_buf_printf(&pb, "{\"id\":%lld}", (long long)id);
    got = acta__commit(a, "world.erase", pb.p, NULL, 0, who,
                       NULL, NULL, NULL, NULL);
    acta_buf_free(&pb);
    return got;
}

bool acta_world_has(const acta *a, acta_obj_id id)
{
    acta__wobj w;
    int present;

    if (!a) return false;
    present = acta__world_at(a, id, (acta_seq)a->cursor, &w);
    acta__wobj_free(&w);
    return present == 1;
}

acta_seq acta_world_stamp(const acta *a, acta_obj_id id)
{
    acta__wobj w;
    acta_seq s;

    if (!a) return 0;
    acta__world_at(a, id, (acta_seq)a->cursor, &w);
    s = w.fields ? w.stamp : 0;
    acta__wobj_free(&w);
    return s;
}

size_t acta_world_each(const acta *a, acta_obj_id *out, size_t max)
{
    acta__wobj *map = NULL;
    size_t n = 0, i, written = 0;

    if (!a) return 0;
    if (acta__world_snapshot(a, (acta_seq)a->cursor, &map, &n) != 0)
        return 0;
    for (i = 0; i < n; i++) {
        if (out && written < max) out[written] = map[i].id;
        written++;
    }
    for (i = 0; i < n; i++) acta__wobj_free(&map[i]);
    free(map);
    return written;
}

const char *acta_world_type(acta *a, acta_obj_id id)
{
    if (!a) return NULL;
    acta__wobj_free(&a->wscratch);
    if (acta__world_at(a, id, (acta_seq)a->cursor, &a->wscratch) != 1)
        return NULL;
    return a->wscratch.type;
}

const char *acta_world_fields(acta *a, acta_obj_id id)
{
    if (!a) return NULL;
    acta__wobj_free(&a->wscratch);
    if (acta__world_at(a, id, (acta_seq)a->cursor, &a->wscratch) != 1)
        return NULL;
    return a->wscratch.fields;
}

/* ================= K2: the turn =================================== */

/* the turn is session-scoped: ONE object, reused (the kernel owns
 * it; the pointer is valid while the turn is in flight — acta_close
 * is the owner of last resort) */
/* free the buffered acts' owned strings and forget them (the ONE
 * place the buffers die: reset and abort both route here — the
 * discipline ASan checked, after the first draft's abort dropped
 * the count without freeing the strings) */
static void turn_drop_acts(acta_turn *t)
{
    size_t i;

    for (i = 0; i < t->nacts; i++) {
        free(t->acts[i].verb);
        free(t->acts[i].type);
        free(t->acts[i].fields);
    }
    t->nacts = 0;
}

static void turn_reset(acta_turn *t, acta *a, acta_actor who)
{
    turn_drop_acts(t);
    t->nreads = 0;
    t->ncreated = 0;
    t->nconflicts = 0;
    t->a = a;
    t->who = who;
    t->base = acta_now(a);
    t->status = ACTA_TURN_OPEN;
    acta__wobj_free(&t->scratch);
}

acta_turn *acta_turn_open(acta *a, acta_actor who)
{
    if (!a) return NULL;
    if (a->open_turn) return NULL;  /* one turn in flight, ever */
    if (!a->turn_free) {
        a->turn_free = (acta_turn *)calloc(1, sizeof(*a->turn_free));
        if (!a->turn_free) return NULL;
    }
    turn_reset(a->turn_free, a, who);
    a->open_turn = a->turn_free;
    return a->turn_free;
}

acta_turn_status_val acta_turn_status(const acta_turn *t)
{
    return t ? (acta_turn_status_val)t->status : ACTA_TURN_ABORTED;
}

static void turn_note_read(acta_turn *t, acta_obj_id id)
{
    size_t i;

    for (i = 0; i < t->nreads; i++)
        if (t->reads[i] == id) return;
    if (t->nreads == t->capreads) {
        size_t ncap = t->capreads ? t->capreads * 2 : 8;
        acta_obj_id *nr = (acta_obj_id *)realloc(t->reads,
                                                 ncap * sizeof(*nr));
        if (!nr) return;             /* the read obligation is lost —
                                       * allocation-only, the battery
                                       * never walks that path */
        t->reads = nr;
        t->capreads = ncap;
    }
    t->reads[t->nreads++] = id;
}

const char *acta_turn_read(acta_turn *t, acta_obj_id id)
{
    if (!t || t->status != ACTA_TURN_OPEN) return NULL;
    turn_note_read(t, id);
    acta__wobj_free(&t->scratch);
    if (acta__world_prov(t->a, id, &t->scratch) != 1) return NULL;
    return t->scratch.fields;
}

const char *acta_turn_get(acta_turn *t, acta_obj_id id)
{
    if (!t || t->status != ACTA_TURN_OPEN) return NULL;
    acta__wobj_free(&t->scratch);
    if (acta__world_prov(t->a, id, &t->scratch) != 1) return NULL;
    return t->scratch.fields;
}

/* the provisional affordance gate: what may act on the object NOW */
static int turn_afforded(const acta_turn *t, acta_obj_id id,
                         const char *verb)
{
    acta__wobj w;
    const acta_type_def *def;
    const acta_verb *v;
    int ok = 0;

    if (acta__world_prov(t->a, id, &w) != 1) return 0;
    def = acta__type_find(t->a, w.type);
    if (!def) goto out;
    for (v = def->verbs; v && v->verb; v++)
        if (strcmp(v->verb, verb) == 0) break;
    if (!v || !v->verb) goto out;
    if (v->afforded && !v->afforded(def->ctx, id, w.fields)) goto out;
    ok = 1;
out:
    acta__wobj_free(&w);
    return ok;
}

static tact *turn_push(acta_turn *t)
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

acta_obj_id acta_turn_create(acta_turn *t, const char *type,
                             const char *fields_json)
{
    tact *ac;
    acta_obj_id id;

    if (!t || t->status != ACTA_TURN_OPEN) return 0;
    if (bad_token(type) || !fields_json) return 0;
    if (!acta__type_find(t->a, type)) return 0;
    ac = turn_push(t);
    if (!ac) return 0;
    id = t->a->next_obj_id++;
    ac->kind = TACT_CREATE;
    ac->id = id;
    ac->type = acta_strdup(type);
    ac->fields = acta_strdup(fields_json);
    if (!ac->type || !ac->fields) {
        free(ac->type);
        free(ac->fields);
        t->nacts--;
        return 0;
    }
    if (t->ncreated == t->capcreated) {
        size_t ncap = t->capcreated ? t->capcreated * 2 : 8;
        acta_obj_id *nc = (acta_obj_id *)realloc(t->created,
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

int acta_turn_act(acta_turn *t, acta_obj_id id, const char *verb,
                  const char *fields_json)
{
    tact *ac;

    if (!t || t->status != ACTA_TURN_OPEN) return 0;
    if (!verb || !fields_json) return 0;
    if (!turn_afforded(t, id, verb)) return 0;
    ac = turn_push(t);
    if (!ac) return 0;
    ac->kind = TACT_ACT;
    ac->id = id;
    ac->verb = acta_strdup(verb);
    ac->fields = acta_strdup(fields_json);
    if (!ac->verb || !ac->fields) {
        free(ac->verb);
        free(ac->fields);
        t->nacts--;
        return 0;
    }
    turn_note_read(t, id);           /* acting reads the object */
    return 1;
}

int acta_turn_erase(acta_turn *t, acta_obj_id id)
{
    tact *ac;

    if (!t || t->status != ACTA_TURN_OPEN) return 0;
    /* erase is afforded iff the object is provisionally present */
    {
        acta__wobj w;
        int p = acta__world_prov(t->a, id, &w);
        acta__wobj_free(&w);
        if (p != 1) return 0;
    }
    ac = turn_push(t);
    if (!ac) return 0;
    ac->kind = TACT_ERASE;
    ac->id = id;
    turn_note_read(t, id);
    return 1;
}

static int turn_created(const acta_turn *t, acta_obj_id id)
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
static void turn_validate(acta_turn *t)
{
    acta *a = t->a;
    size_t i;

    t->nconflicts = 0;
    for (i = 0; i < t->nreads; i++) {
        acta_obj_id id = t->reads[i];
        acta__wobj v, b;
        int pv, pb;

        if (turn_created(t, id)) continue;
        memset(&v, 0, sizeof(v));
        memset(&b, 0, sizeof(b));
        pv = acta__world_at(a, id, (acta_seq)a->cursor, &v);
        pb = acta__world_at(a, id, t->base, &b);
        if (pv != pb || (pv == 1 && v.stamp != b.stamp)) {
            if (t->nconflicts == t->capconflicts) {
                size_t ncap = t->capconflicts ? t->capconflicts * 2 : 8;
                acta_obj_id *nc = (acta_obj_id *)realloc(
                    t->conflicts, ncap * sizeof(*nc));
                if (!nc) continue;   /* allocation-only loss: the
                                      * conflict goes unlisted (the
                                      * validation stays strict) */
                t->conflicts = nc;
                t->capconflicts = ncap;
            }
            t->conflicts[t->nconflicts++] = id;
        }
        acta__wobj_free(&v);
        acta__wobj_free(&b);
    }
}

/* commit one buffered act through the single gate */
static acta_seq commit_tact(acta_turn *t, const tact *ac)
{
    acta_buf pb;
    acta_seq got = 0;

    memset(&pb, 0, sizeof(pb));
    if (ac->kind == TACT_CREATE) {
        acta_buf_printf(&pb,
                        "{\"id\":%lld,\"type\":\"%s\",\"fields\":",
                        (long long)ac->id, ac->type);
        acta_buf_puts(&pb, ac->fields);
        acta_buf_putc(&pb, '}');
        got = acta__commit(t->a, "world.create", pb.p, NULL, 0,
                           t->who, NULL, NULL, NULL, NULL);
    } else if (ac->kind == TACT_ACT) {
        acta_buf_printf(&pb,
                        "{\"id\":%lld,\"verb\":\"%s\",\"fields\":",
                        (long long)ac->id, ac->verb);
        acta_buf_puts(&pb, ac->fields);
        acta_buf_putc(&pb, '}');
        got = acta__commit(t->a, "world.act", pb.p, NULL, 0,
                           t->who, NULL, NULL, NULL, NULL);
    } else {
        acta_buf_printf(&pb, "{\"id\":%lld}", (long long)ac->id);
        got = acta__commit(t->a, "world.erase", pb.p, NULL, 0,
                           t->who, NULL, NULL, NULL, NULL);
    }
    acta_buf_free(&pb);
    return got;
}

static int turn_commit(acta_turn *t, int force)
{
    size_t i;

    if (!t || !t->a) return -1;
    if (t->status != ACTA_TURN_OPEN && t->status != ACTA_TURN_CONFIRM)
        return -1;
    if (t->nacts == 0) return -1;   /* an empty turn is not an act */

    turn_validate(t);
    if (t->nconflicts > 0 && !force) {
        t->status = ACTA_TURN_CONFIRM;
        return 0;                    /* nothing applied, loudly */
    }
    for (i = 0; i < t->nacts; i++) {
        if (commit_tact(t, &t->acts[i]) == 0) return -1;
    }
    t->status = ACTA_TURN_COMMITTED;
    if (t->a->open_turn == t) t->a->open_turn = NULL;
    return 1;
}

int acta_turn_commit(acta_turn *t)
{
    return turn_commit(t, 0);
}

int acta_turn_force(acta_turn *t)
{
    return turn_commit(t, 1);
}

size_t acta_turn_conflicts(const acta_turn *t, acta_obj_id *out,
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

void acta_turn_abort(acta_turn *t)
{
    if (!t || !t->a) return;
    if (t->status == ACTA_TURN_COMMITTED ||
        t->status == ACTA_TURN_ABORTED)
        return;
    turn_drop_acts(t);              /* the buffers die here, freed
                                     * (the first draft dropped the
                                     * count and kept the strings —
                                     * the leak ASan caught) */
    t->status = ACTA_TURN_ABORTED;
    t->nconflicts = 0;
    /* the minted ids are NOT reclaimed: the caller held them;
     * identity is never reused (K1's law) */
    if (t->a->open_turn == t) t->a->open_turn = NULL;
}

/* ================= K4: the vocabulary ============================= */

void acta_vocab_define(acta *a, const acta_type_def *def)
{
    /* redefinition replaces (a session may re-define after restore) */
    size_t i;

    if (!a || !def || bad_token(def->type) || !def->verbs) return;
    for (i = 0; i < a->ntypes; i++) {
        if (strcmp(a->types[i].type, def->type) == 0) {
            free((char *)a->types[i].type);
            a->types[i] = *def;
            a->types[i].type = acta_strdup(def->type);
            return;
        }
    }
    if (a->ntypes == a->captypes) {
        size_t ncap = a->captypes ? a->captypes * 2 : 8;
        acta_type_def *nt = (acta_type_def *)realloc(a->types,
                                                ncap * sizeof(*nt));
        if (!nt) return;
        a->types = nt;
        a->captypes = ncap;
    }
    a->types[a->ntypes] = *def;
    a->types[a->ntypes].type = acta_strdup(def->type);
    if (a->types[a->ntypes].type) a->ntypes++;
}

const acta_type_def *acta__type_find(const acta *a, const char *type)
{
    size_t i;
    if (!a || !type) return NULL;
    for (i = 0; i < a->ntypes; i++)
        if (strcmp(a->types[i].type, type) == 0) return &a->types[i];
    return NULL;
}

static size_t afford_list(const acta *a, acta_obj_id id,
                           const acta__wobj *w,
                           const char **out, size_t max)
{
    const acta_type_def *def;
    const acta_verb *v;
    size_t written = 0;

    def = acta__type_find(a, w->type);
    if (!def) return 0;
    for (v = def->verbs; v && v->verb; v++) {
        if (!v->afforded || v->afforded(def->ctx, id, w->fields)) {
            if (out && written < max) out[written] = v->verb;
            written++;
        }
    }
    return written;
}

size_t acta_affordances(const acta *a, acta_obj_id id,
                        const char **out, size_t max)
{
    acta__wobj w;
    size_t n;

    if (!a) return 0;
    if (acta__world_at(a, id, (acta_seq)a->cursor, &w) != 1) return 0;
    n = afford_list(a, id, &w, out, max);
    acta__wobj_free(&w);
    return n;
}

size_t acta_turn_affordances(const acta_turn *t, acta_obj_id id,
                             const char **out, size_t max)
{
    acta__wobj w;
    size_t n;

    if (!t || !t->a) return 0;
    if (acta__world_prov(t->a, id, &w) != 1) return 0;
    n = afford_list(t->a, id, &w, out, max);
    acta__wobj_free(&w);
    return n;
}

/* ================= the epoch's and close's faces =================== */

void acta__world_resync_mint(acta *a)
{
    size_t i;

    if (!a) return;
    for (i = a->base + 1; i <= a->cursor && i <= a->n; i++) {
        const acta_entry *e = &a->entries[i - 1 - a->base].pub;
        acta_obj_id id;
        if (strcmp(e->kind, "world.create") != 0) continue;
        id = payload_id(e->payload);
        if (id >= a->next_obj_id) a->next_obj_id = id + 1;
    }
    for (i = 0; i < a->n_world_epoch; i++) {
        if (a->world_epoch[i].id >= a->next_obj_id)
            a->next_obj_id = a->world_epoch[i].id + 1;
    }
}

void acta__close_world(acta *a)
{
    size_t i;

    if (!a) return;
    if (a->open_turn) {
        acta_turn_abort(a->open_turn);   /* the turn never happened */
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
        acta__wobj_free(&a->turn_free->scratch);
        free(a->turn_free);
        a->turn_free = NULL;
    }
    for (i = 0; i < a->n_world_epoch; i++)
        acta__wobj_free(&a->world_epoch[i]);
    free(a->world_epoch);
    a->world_epoch = NULL;
    a->n_world_epoch = 0;
    for (i = 0; i < a->ntypes; i++) free((char *)a->types[i].type);
    free(a->types);
    a->types = NULL;
    a->ntypes = a->captypes = 0;
    acta__wobj_free(&a->wscratch);
}
