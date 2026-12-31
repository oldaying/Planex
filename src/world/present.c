/*
 * present.c — the world kernel's laws L4 (trace), L5 (presentation),
 * L6 (the act path): the typed presentation tree, its canonical
 * serialization, hit-testing, the frame repair readout, interactor
 * mounting, dispatch, and typed commands.
 *
 * Presentation lineage: Genera's presentation types and output
 * recording (Symbolics, 1986) — every output a typed, identified,
 * hittable object; a click a typed command, never a coordinate.
 * Interactor lineage: GARNET's interactors (Myers, CMU, 1990) —
 * behavior as external state machines mounted on objects, orthogonal
 * to graphics. Repair lineage: Acar/Blelloch/Harper's change
 * propagation (POPL 2002) — v1 ships the priced bottom rung (typed
 * rebuild + diff readout, ledger-first-class); incremental repair is
 * the registered next depth under the same contract.
 */
#include "world_internal.h"

#include <stdio.h>

/* ================= law 5: the node =============================== */
/* (the node layout lives in world_internal.h since ADR-0099: the
 * pixel channel reads the committed frame's nodes directly — one
 * walk, one tree, every channel. present.c remains the only file
 * that MUTATES nodes.) */

static void node_free(world_node *n)
{
    int i;
    if (!n) return;
    for (i = 0; i < n->nchildren; i++) node_free(n->children[i]);
    free(n->children);
    for (i = 0; i < n->nflags; i++) {
        free(n->flag_keys[i]);
        free(n->flag_vals[i]);
    }
    free(n->flag_keys);
    free(n->flag_vals);
    free(n->role);
    free(n->name);
    free(n->path);
    free(n->text);
    free(n);
}

static char *join_path(const char *parent, const char *child)
{
    size_t n = strlen(parent) + 1 + strlen(child) + 1;
    char *p = (char *)malloc(n);
    if (!p) return NULL;
    snprintf(p, n, "%s/%s", parent, child);
    return p;
}

world_node *world_frame_begin(world *a)
{
    if (!a) return NULL;
    node_free(a->building);
    a->building = (world_node *)calloc(1, sizeof(world_node));
    if (!a->building) return NULL;
    a->building->role = world_strdup("app");
    a->building->name = world_strdup(a->name ? a->name : "world");
    a->building->path = join_path("", a->building->name);
    a->samples_this_frame = 0;      /* law 4's counter resets per frame */
    return a->building;
}

world_node *world_node_child(world_node *parent, const char *role,
                           const char *name)
{
    world_node *c;
    if (!parent || !role || !name) return NULL;
    c = (world_node *)calloc(1, sizeof(*c));
    if (!c) return NULL;
    c->parent = parent;
    c->role = world_strdup(role);
    c->name = world_strdup(name);
    c->path = join_path(parent->path, name);
    if (parent->nchildren == parent->capchildren) {
        int ncap = parent->capchildren ? parent->capchildren * 2 : 4;
        world_node **nc =
            (world_node **)realloc(parent->children,
                                  (size_t)ncap * sizeof(*nc));
        if (!nc) { node_free(c); return NULL; }
        parent->children = nc;
        parent->capchildren = ncap;
    }
    parent->children[parent->nchildren++] = c;
    return c;
}

void world_node_text(world_node *n, const char *text)
{
    if (!n) return;
    free(n->text);
    n->text = world_strdup(text);
}

void world_node_value(world_node *n, double value)
{
    if (!n) return;
    n->value = value;
    n->has_value = true;
}

void world_node_rect(world_node *n, double x, double y, double w, double h)
{
    if (!n) return;
    n->rx = x; n->ry = y; n->rw = w; n->rh = h;
    n->has_rect = true;
}

void world_node_flag(world_node *n, const char *key, const char *value)
{
    int i;
    if (!n || !key || !value) return;
    for (i = 0; i < n->nflags; i++)
        if (strcmp(n->flag_keys[i], key) == 0) {
            free(n->flag_vals[i]);
            n->flag_vals[i] = world_strdup(value);
            return;
        }
    if (n->nflags == n->capflags) {
        /* grow BOTH parallel arrays or neither: realloc-ing them one
         * at a time leaks the grown one when the other fails, and a
         * half-committed capacity would strand the surviving array's
         * new elements. The copy-then-swap form leaves the node
         * fully intact on allocation failure. */
        int ncap = n->capflags ? n->capflags * 2 : 4;
        char **nk = (char **)malloc((size_t)ncap * sizeof(char *));
        char **nv = (char **)malloc((size_t)ncap * sizeof(char *));
        if (!nk || !nv) {
            free(nk);
            free(nv);
            return;
        }
        if (n->nflags > 0) {
            memcpy(nk, n->flag_keys, (size_t)n->nflags * sizeof(char *));
            memcpy(nv, n->flag_vals, (size_t)n->nflags * sizeof(char *));
        }
        free(n->flag_keys);
        free(n->flag_vals);
        n->flag_keys = nk;
        n->flag_vals = nv;
        n->capflags = ncap;
    }
    /* the guard pins nflags to [0, capflags): the field is an int
     * read from a heap struct, and a negative value would write
     * BEFORE the parallel arrays (the ArrayBound shape some
     * clang-tidy versions flag on the bare index; the guard makes
     * the path infeasible for every version). On every reachable
     * path it is a no-op: the growth block above exits with
     * nflags < capflags. */
    if (n->nflags < 0 || n->nflags >= n->capflags) return;
    n->flag_keys[n->nflags] = world_strdup(key);
    n->flag_vals[n->nflags] = world_strdup(value);
    /* a flag lands whole or not at all: a half-copied pair would
     * reach the serializer as a NULL string (the fault battery's
     * crash, ADR-0122) */
    if (!n->flag_keys[n->nflags] || !n->flag_vals[n->nflags]) {
        free(n->flag_keys[n->nflags]);
        free(n->flag_vals[n->nflags]);
        n->flag_keys[n->nflags] = NULL;
        n->flag_vals[n->nflags] = NULL;
        return;
    }
    n->nflags++;
}

const char *world_node_path(const world_node *n)
{
    return n ? n->path : NULL;
}

/* ================= serialization (one render, every channel) ====== */

/* the ONE escaping rule (ADR-0123: semantics.c serializes with
 * it too — one rule behind every channel's bytes) */
void world__json_escape(world_buf *b, const char *s)
{
    const unsigned char *p = (const unsigned char *)s;
    for (; *p; p++) {
        switch (*p) {
        case '"':  world_buf_puts(b, "\\\""); break;
        case '\\': world_buf_puts(b, "\\\\"); break;
        case '\n': world_buf_puts(b, "\\n");  break;
        case '\r': world_buf_puts(b, "\\r");  break;
        case '\t': world_buf_puts(b, "\\t");  break;
        default:
            if (*p < 0x20)
                world_buf_printf(b, "\\u%04x", (unsigned)*p);
            else
                world_buf_putc(b, (char)*p);
        }
    }
}

/* ============ K5 (ADR-0117): the projection ==================== */

/* Resolve one object-bound node against the presented world: the
 * type def's present fn fills the node from the object's fields
 * AT THE REVISION. An object absent at the revision marks the
 * node out of the frame (obj_ok false — every walk skips it). */
static void resolve_object_node(world *a, world_node *n)
{
    world__wobj w;
    int p;

    if (n->obj_id == 0) return;
    n->obj_ok = false;
    p = world__prov(a, n->obj_id, &w);
    if (p != 1) {
        world__wobj_free(&w);
        return;
    }
    n->obj_ok = true;
    {
        const world_type_def *def = world__type_find(a, w.type);
        if (def && def->present)
            def->present(def->ctx, n->obj_id, w.type, w.fields, n);
    }
    world__wobj_free(&w);
}

static void resolve_objects(world *a, world_node *n)
{
    int i;
    if (!n) return;
    resolve_object_node(a, n);
    for (i = 0; i < n->nchildren; i++)
        resolve_objects(a, n->children[i]);
}

/* The declaration face: bind a node to an object. The node's
 * identity becomes the object's id — path-stable across frames
 * (law 5), so the diff, the damage, and the hit walk all track
 * the OBJECT, not the app's naming. The binding may be declared
 * before the object exists (a turn's buffered create shows the
 * moment the create is buffered). */
world_node *world_node_object(world_node *parent, world_obj_id id)
{
    char name[24];
    world_node *c;
    int sn;

    if (!parent || id <= 0) return NULL;
    sn = snprintf(name, sizeof(name), "%lld", (long long)id);
    if (sn <= 0 || (size_t)sn >= sizeof(name)) return NULL;
    c = world_node_child(parent, "object", name);
    if (c) c->obj_id = id;
    return c;
}

/* ============ K5 (ADR-0118): the consistency audit ============
 *
 * The design book's verification clause, executable: for any
 * round, every object in the presented picture must be findable
 * by id in the world at the presented revision. Two violation
 * classes, both honest:
 *   - provenance: the frame's own entry left the visible prefix
 *     (undo moved past it) — the ledger withdrew the picture's
 *     claim; report once for the whole picture;
 *   - ghosts: object nodes whose id left the presented world
 *     (erased, undone, or an aborted buffered create) — the
 *     picture shows what the world no longer has.
 * One-directional BY DESIGN: the world moving on past the frame
 * is not a violation — it is the reason the next frame exists. */
size_t world_frame_audit(const world *a)
{
    world_seq r;
    size_t i, bad = 0;

    if (!a || a->nframe == 0 || !a->frame_nodes) return 0;
    r = a->trace.to;              /* the picture's claimed revision */
    if (r == 0 || r > (world_seq)a->cursor)
        return 1;                 /* provenance withdrawn: the whole
                                   * picture is unclaimed by the
                                   * visible ledger */
    for (i = 0; i < a->nframe; i++) {
        world_node *n = a->frame_nodes[i];
        world__wobj w;
        int p;
        if (n->obj_id == 0) continue;   /* the app's words are not
                                          * the world's to audit */
        memset(&w, 0, sizeof(w));
        p = world__prov(a, n->obj_id, &w);
        world__wobj_free(&w);
        if (p != 1) bad++;        /* the ghost: shown but absent */
    }
    return bad;
}

static void serialize_node(world_buf *b, const world_node *n)
{
    int i;
    world_buf_puts(b, "{\"role\":\"");
    world__json_escape(b, n->role);
    world_buf_puts(b, "\",\"name\":\"");
    world__json_escape(b, n->name);
    world_buf_puts(b, "\"");
    if (n->text) {
        world_buf_puts(b, ",\"text\":\"");
        world__json_escape(b, n->text);
        world_buf_putc(b, '"');
    }
    if (n->has_value)
        world_buf_printf(b, ",\"value\":%.17g", n->value);
    if (n->has_rect)
        world_buf_printf(b, ",\"rect\":[%.17g,%.17g,%.17g,%.17g]",
                        n->rx, n->ry, n->rw, n->rh);
    if (n->nflags > 0) {
        world_buf_puts(b, ",\"flags\":{");
        for (i = 0; i < n->nflags; i++) {
            if (i) world_buf_putc(b, ',');
            world_buf_putc(b, '"');
            world__json_escape(b, n->flag_keys[i]);
            world_buf_puts(b, "\":\"");
            world__json_escape(b, n->flag_vals[i]);
            world_buf_putc(b, '"');
        }
        world_buf_putc(b, '}');
    }
    if (n->nchildren > 0) {
        int first = 1, k;
        /* K5 (ADR-0117): an object absent at the revision leaves
         * the frame — its subtree with it; a parent whose every
         * child was an absent object emits no children key at all
         * (the frame shows the world, nothing else) */
        for (k = 0; k < n->nchildren; k++)
            if (n->children[k]->obj_id == 0 || n->children[k]->obj_ok) {
                world_buf_puts(b, ",\"children\":[");
                for (i = 0; i < n->nchildren; i++) {
                    if (n->children[i]->obj_id != 0 &&
                        !n->children[i]->obj_ok) continue;
                    if (!first) world_buf_putc(b, ',');
                    first = 0;
                    serialize_node(b, n->children[i]);
                }
                world_buf_putc(b, ']');
                break;
            }
    }
    world_buf_putc(b, '}');
}

/* ================= law 4: the repair readout ====================== */

/* FNV-1a over every content field — the change signature. */
static void sig_str(unsigned long long *h, const char *s)
{
    for (; *s; s++) {
        *h ^= (unsigned char)*s;
        *h *= 1099511628211ULL;
    }
    *h ^= 0x1f;
    *h *= 1099511628211ULL;
}

/* FNV-1a over one double's bytes — same order the old array-based
 * walk read them in, so signatures are value-stable. Hashing the
 * FIELD directly (not a local copy): the analyzer cannot prove a
 * copied-out array's elements initialized when the source region
 * has escaped into the tree, and sizeof(expr) as a loop bound is
 * the bugprone-sizeof-expression shape (element-vs-byte count). */
static void sig_double(unsigned long long *h, double d)
{
    const unsigned char *v = (const unsigned char *)&d;
    int i;
    for (i = 0; i < (int)sizeof(double); i++) {
        *h ^= v[i];
        *h *= 1099511628211ULL;
    }
}

static unsigned long long node_sig(const world_node *n)
{
    unsigned long long h = 1469598103934665603ULL;
    int i;
    sig_str(&h, n->role);
    sig_str(&h, n->name);
    sig_str(&h, n->text ? n->text : "");
    if (n->has_value) {
        sig_double(&h, n->value);
    } else { h ^= 0x2f; h *= 1099511628211ULL; }
    if (n->has_rect) {
        sig_double(&h, n->rx);
        sig_double(&h, n->ry);
        sig_double(&h, n->rw);
        sig_double(&h, n->rh);
    } else { h ^= 0x3f; h *= 1099511628211ULL; }
    for (i = 0; i < n->nflags; i++) {
        sig_str(&h, n->flag_keys[i]);
        sig_str(&h, n->flag_vals[i]);
    }
    return h;
}

typedef struct {
    const char *path;
    unsigned long long sig;
    double rx, ry, rw, rh;   /* the node's declared rect (ADR-0106:
                              * the damage box's material; has_rect
                              * false -> the row paints nothing) */
    bool has_rect;
} sigrow;

/* The per-frame signature table (ADR-0108): one sorted row set per
 * present.frame entry the kernel built. The rows OWN their path
 * copies (the tree they were collected from retires at the next
 * frame; the table must outlive it). The cursor-scoped diff serves
 * the last table inside the visible prefix — after an undo the
 * readout describes the transition the LEDGER claims (the visible
 * state's last frame -> the new frame), not the build pipeline's
 * accidental last output. */
struct world_fsig {
    world_seq seq;      /* the frame entry's seq (the table's key) */
    sigrow  *rows;     /* sorted by path, n of them */
    size_t   n;
};

/* ---- the semantics channel's change stream (ADR-0123) -----------
 * The readout's own pair of tables, diffed by path: the added/
 * removed/changed counts the trace carries are these rows' counts —
 * the stream IS the readout. The paths and kinds are copied into
 * the world's scratch (semantics.c owns its lifetime); the tables
 * stay present.c's. */

/* the same visibility the readout's own base lookup applies: a
 * table is a frame the VISIBLE prefix still claims ((base, cursor]);
 * a table folded into the epoch or truncated by undo answers gone —
 * the change stream is empty there, the residual A8 records for the
 * readout itself */
static struct world_fsig *fsig_find(const world *a, world_seq seq)
{
    size_t i;
    if (seq == 0) return NULL;
    for (i = 0; i < a->nfsig; i++)
        if (a->fsigs[i].seq == seq &&
            (world_seq)a->base < seq && seq <= (world_seq)a->cursor)
            return &a->fsigs[i];
    return NULL;
}

/* append one change to the scratch; 0 on a refused copy (the caller
 * empties the scratch and answers 0 — the stream reads empty, the
 * world untouched) */
static int sem_scratch_add(world *a, const char *path,
                          world_sem_change_kind kind)
{
    if (a->nsem_paths == a->capsem_paths) {
        size_t ncap = a->capsem_paths ? a->capsem_paths * 2 : 16;
        char **np = (char **)realloc(a->sem_paths, ncap * sizeof(*np));
        world_sem_change_kind *nk;
        if (!np) return 0;
        a->sem_paths = np;
        nk = (world_sem_change_kind *)realloc(a->sem_kinds,
                                               ncap * sizeof(*nk));
        if (!nk) return 0;
        a->sem_kinds = nk;
        a->capsem_paths = ncap;
    }
    a->sem_paths[a->nsem_paths] = world_strdup(path);
    if (!a->sem_paths[a->nsem_paths]) return 0;
    a->sem_kinds[a->nsem_paths] = kind;
    a->nsem_paths++;
    return 1;
}

static void sem_scratch_clear(world *a)
{
    size_t i;
    for (i = 0; i < a->nsem_paths; i++) free(a->sem_paths[i]);
    a->nsem_paths = 0;    /* the arrays stay: the next call reuses them */
}

size_t world__fsig_diff(const world *a_const, world_seq to, world_seq from)
{
    world *a = (world *)a_const;   /* the scratch is the one mutable
                                    * thing this touches (the scratch
                                    * discipline: borrowed until the
                                    * next call) */
    const struct world_fsig *t_to, *t_from;
    size_t total = 0;
    size_t i, j;

    t_to = fsig_find(a, to);
    if (!t_to) { sem_scratch_clear(a); return 0; }
    /* a base that is REQUESTED but gone (folded into the epoch, or
     * truncated by an undo past it) is NOT "no base": the readout
     * computed against it is history the visible prefix no longer
     * claims — the stream reads EMPTY (the A8 residual), never a
     * freshly invented all-added stream */
    if (from != 0 && !fsig_find(a, from)) {
        sem_scratch_clear(a);
        return 0;
    }
    t_from = fsig_find(a, from);   /* NULL now only when from == 0 */

    sem_scratch_clear(a);
    i = j = 0;
    for (;;) {
        int c;
        if (t_from) {
            if (i >= t_from->n && j >= t_to->n) break;
            if (i >= t_from->n) c = 1;       /* only new rows remain */
            else if (j >= t_to->n) c = -1;   /* only old rows remain */
            else c = strcmp(t_from->rows[i].path, t_to->rows[j].path);
        } else {
            if (j >= t_to->n) break;
            c = 1;                            /* no base: all added,
                                                * exactly as the readout
                                                * counted the first
                                                * frame */
        }
        if (c == 0) {
            if (t_from->rows[i].sig != t_to->rows[j].sig) {
                total++;
                if (!sem_scratch_add(a, t_to->rows[j].path,
                                    WORLD_SEM_CHANGED)) goto fail;
            }
            i++; j++;
        } else if (c < 0) {
            total++;
            if (!sem_scratch_add(a, t_from->rows[i].path,
                                WORLD_SEM_REMOVED)) goto fail;
            i++;
        } else {
            total++;
            if (!sem_scratch_add(a, t_to->rows[j].path,
                                 WORLD_SEM_ADDED)) goto fail;
            j++;
        }
    }
    return total;

fail:
    sem_scratch_clear(a);
    return 0;
}

/* free one table's storage (paths + the row array) */
static void fsig_free_one(struct world_fsig *t)
{
    size_t i;
    for (i = 0; i < t->n; i++) free((char *)t->rows[i].path);
    free(t->rows);
}

/* the lazy GC (ADR-0108): drop tables whose entries no longer
 * exist as visible-frame candidates —
 *   seq <= base: folded (world_at answers the epoch; the frame is
 *     not a visible frame ever again),
 *   seq > n: truncated away (a new act after undo killed the
 *     entry; the table is a dangling key).
 * The array is seq-ordered (append-only), so the survivors are one
 * contiguous middle slice. Runs at every frame_end, before the
 * base lookup — cheaper than hooking every truncation site. */
static void fsig_gc(world *a)
{
    size_t lo = 0, hi = a->nfsig, i;
    while (lo < a->nfsig && a->fsigs[lo].seq <= (world_seq)a->base)
        lo++;
    while (hi > lo && a->fsigs[hi - 1].seq > (world_seq)a->n)
        hi--;
    if (lo == 0 && hi == a->nfsig) return;      /* nothing to drop */
    for (i = 0; i < lo; i++) fsig_free_one(&a->fsigs[i]);
    for (i = hi; i < a->nfsig; i++) fsig_free_one(&a->fsigs[i]);
    if (hi > lo)
        memmove(&a->fsigs[0], &a->fsigs[lo],
                (hi - lo) * sizeof(*a->fsigs));
    a->nfsig = hi - lo;
}

/* store the just-built frame's rows as a table under its seq (the
 * rows are already sorted; the path copies are made here — the
 * building tree retires but the table stays). Tables with seq >=
 * the new seq describe entries the commit's truncation just killed
 * (an undone tail, rebuilt at a lower seq): drop them here, where
 * the replacement is known — the seq-keyed gc cannot tell an old
 * frame@k from the new frame@k by seq alone. */
static void fsig_store(world *a, world_seq seq, sigrow *rows, size_t n)
{
    struct world_fsig *t;
    size_t i, keep;
    keep = 0;
    for (i = 0; i < a->nfsig; i++) {
        if (a->fsigs[i].seq < seq) {
            if (keep != i) a->fsigs[keep] = a->fsigs[i];
            keep++;
        } else {
            fsig_free_one(&a->fsigs[i]);
        }
    }
    a->nfsig = keep;
    if (a->nfsig == a->capfsig) {
        size_t ncap = a->capfsig ? a->capfsig * 2 : 8;
        struct world_fsig *nf =
            (struct world_fsig *)realloc(a->fsigs,
                                        ncap * sizeof(*nf));
        if (!nf) return;                 /* OOM: the next diff falls
                                          * back to an earlier base
                                          * (conservative, honest) */
        a->fsigs = nf;
        a->capfsig = ncap;
    }
    t = &a->fsigs[a->nfsig];
    t->seq = seq;
    t->n = n;
    t->rows = n ? (sigrow *)malloc(n * sizeof(*t->rows)) : NULL;
    if (n && !t->rows) return;           /* same OOM stance */
    for (i = 0; i < n; i++) {
        t->rows[i] = rows[i];
        t->rows[i].path = world_strdup(rows[i].path);
        if (!t->rows[i].path) {          /* partial failure: truncate
                                          * the table here; a shorter
                                          * base over-reports change
                                          * (safe), never under */
            t->n = i;
            break;
        }
    }
    a->nfsig++;
}

static void collect(const world_node *n, sigrow **out, size_t *n_out,
                    size_t *cap, int depth, int *max_depth)
{
    int i;
    if (!n) return;
    /* K5 (ADR-0117): an object absent at the revision leaves the
     * frame — the diff table skips it (and its subtree) exactly as
     * the serializer and the flatten do: one frame, three walks,
     * one rule */
    if (n->obj_id != 0 && !n->obj_ok) return;
    if (*n_out == *cap) {
        size_t ncap = *cap ? *cap * 2 : 32;
        sigrow *nr = (sigrow *)realloc(*out, ncap * sizeof(*nr));
        if (!nr) return;
        *out = nr;
        *cap = ncap;
    }
    (*out)[*n_out].path = n->path;
    (*out)[*n_out].sig = node_sig(n);
    (*out)[*n_out].rx = n->rx; (*out)[*n_out].ry = n->ry;
    (*out)[*n_out].rw = n->rw; (*out)[*n_out].rh = n->rh;
    (*out)[*n_out].has_rect = n->has_rect;
    (*n_out)++;
    if (depth > *max_depth) *max_depth = depth;
    for (i = 0; i < n->nchildren; i++)
        collect(n->children[i], out, n_out, cap, depth + 1, max_depth);
}

static int sigrow_cmp(const void *pa, const void *pb)
{
    const sigrow *a = (const sigrow *)pa, *b = (const sigrow *)pb;
    return strcmp(a->path, b->path);
}

/* flatten the building tree into the frame array (walk order);
 * the subtree summaries are computed FIRST (post-order — ADR-0110:
 * the raster's cull reads them off the committed nodes) */
static void frame_push(world *a, world_node *n)
{
    int i;
    /* K5 (ADR-0117): an object absent at the revision leaves the
     * frame — the flat array (paint order; the raster's and the
     * hit walk's source) skips it with its subtree */
    if (n->obj_id != 0 && !n->obj_ok) return;
    if (a->nframe == a->capframe) {
        size_t ncap = a->capframe ? a->capframe * 2 : 32;
        world_node **nf =
            (world_node **)realloc(a->frame_nodes,
                                  ncap * sizeof(*nf));
        if (!nf) return;
        a->frame_nodes = nf;
        a->capframe = ncap;
    }
    a->frame_nodes[a->nframe++] = n;
    for (i = 0; i < n->nchildren; i++) frame_push(a, n->children[i]);
}

static void subtree_summarize(world_node *n)
{
    int i;
    if (!n) return;
    n->nsub = 1;
    n->has_sb = false;
    for (i = 0; i < n->nchildren; i++)
        subtree_summarize(n->children[i]);
    if (n->has_rect && n->rw > 0.0 && n->rh > 0.0) {
        n->sb_x0 = n->rx; n->sb_y0 = n->ry;
        n->sb_x1 = n->rx + n->rw; n->sb_y1 = n->ry + n->rh;
        n->has_sb = true;
    }
    for (i = 0; i < n->nchildren; i++) {
        world_node *c = n->children[i];
        n->nsub += c->nsub;
        if (c->has_sb) {
            if (!n->has_sb) {
                n->sb_x0 = c->sb_x0; n->sb_y0 = c->sb_y0;
                n->sb_x1 = c->sb_x1; n->sb_y1 = c->sb_y1;
                n->has_sb = true;
            } else {
                if (c->sb_x0 < n->sb_x0) n->sb_x0 = c->sb_x0;
                if (c->sb_y0 < n->sb_y0) n->sb_y0 = c->sb_y0;
                if (c->sb_x1 > n->sb_x1) n->sb_x1 = c->sb_x1;
                if (c->sb_y1 > n->sb_y1) n->sb_y1 = c->sb_y1;
            }
        }
    }
}

/* ================= the damage region list (ADR-0110) ==============
 *
 * ADR-0106 answered WHERE with one bounding box — honest, but two
 * disjoint changes (a status bar and a clock, say) forced a
 * full-width repaint through no fault of either. The region list
 * keeps them two boxes; the union box (damage_x/y/w/h) is kept as
 * the list's fold for one-box consumers. Deterministic by
 * construction: the merge order is array order, the cap merges the
 * CLOSEST pair (smallest union-area increase, ties to the first
 * pair in order). */

typedef struct { double x0, y0, x1, y1; } drect;

/* does r extend past the box [x0,y0,x1,y1]? (the union step) */
static void dmg_grow(double *x0, double *y0, double *x1, double *y1,
                     const drect *r)
{
    if (r->x0 < *x0) *x0 = r->x0;
    if (r->y0 < *y0) *y0 = r->y0;
    if (r->x1 > *x1) *x1 = r->x1;
    if (r->y1 > *y1) *y1 = r->y1;
}

/* overlap OR touch: the union of the two is a rectangle (adjacent
 * regions paint cheaper merged than as two clips) */
static int dmg_touch(const drect *a, const drect *b)
{
    return a->x0 <= b->x1 && b->x0 <= a->x1 &&
           a->y0 <= b->y1 && b->y0 <= a->y1;
}

static void dmg_merge_pair(drect *rs, int *nr, int i, int j)
{
    if (rs[i].x0 > rs[j].x0) rs[i].x0 = rs[j].x0;
    if (rs[i].y0 > rs[j].y0) rs[i].y0 = rs[j].y0;
    if (rs[i].x1 < rs[j].x1) rs[i].x1 = rs[j].x1;
    if (rs[i].y1 < rs[j].y1) rs[i].y1 = rs[j].y1;
    rs[j] = rs[*nr - 1];
    (*nr)--;
}

/* add one owed rect (non-positive extent owes nothing — the same
 * containment law as ADR-0106, kept); then merge what touches */
static void dmg_add(drect *rs, int *nr,
                    double rx, double ry, double rw, double rh)
{
    int i, j, again;
    if (!(rw > 0.0) || !(rh > 0.0)) return;
    rs[*nr].x0 = rx; rs[*nr].y0 = ry;
    rs[*nr].x1 = rx + rw; rs[*nr].y1 = ry + rh;
    (*nr)++;
    do {
        again = 0;
        for (i = 0; i < *nr && !again; i++)
            for (j = i + 1; j < *nr; j++)
                if (dmg_touch(&rs[i], &rs[j])) {
                    dmg_merge_pair(rs, nr, i, j);
                    again = 1;
                    break;
                }
    } while (again);
}

/* over the cap: merge the closest pair (smallest union-area
 * increase; ties to the first pair in scan order). The union box
 * is unaffected — only the region granularity pays. */
static void dmg_cap(drect *rs, int *nr)
{
    while (*nr > WORLD_DAMAGE_MAX) {
        int bi = 0, bj = 1, i, j;
        double best = -1.0;
        for (i = 0; i < *nr; i++)
            for (j = i + 1; j < *nr; j++) {
                double ux0 = rs[i].x0 < rs[j].x0 ? rs[i].x0 : rs[j].x0;
                double uy0 = rs[i].y0 < rs[j].y0 ? rs[i].y0 : rs[j].y0;
                double ux1 = rs[i].x1 > rs[j].x1 ? rs[i].x1 : rs[j].x1;
                double uy1 = rs[i].y1 > rs[j].y1 ? rs[i].y1 : rs[j].y1;
                double inc = (ux1 - ux0) * (uy1 - uy0) -
                             (rs[i].x1 - rs[i].x0) * (rs[i].y1 - rs[i].y0) -
                             (rs[j].x1 - rs[j].x0) * (rs[j].y1 - rs[j].y0);
                if (best < 0.0 || inc < best) {
                    best = inc;
                    bi = i; bj = j;
                }
            }
        dmg_merge_pair(rs, nr, bi, bj);
    }
}

/* the diff loop's owed-rect step: grow the scratch, then add
 * (which merges what touches). A macro because it closes over the
 * frame's locals — the only such macro in the file. */
#define DMG_ADD(RX, RY, RW, RH) do {                              \
    if (ndmg == capdmg) {                                          \
        int ncap = capdmg ? capdmg * 2 : 16;                       \
        drect *nd = (drect *)realloc(dmg,                          \
                                     (size_t)ncap * sizeof(*nd));  \
        if (nd) { dmg = nd; capdmg = ncap; }                       \
    }                                                              \
    if (ndmg < capdmg)                                             \
        dmg_add(dmg, &ndmg, (RX), (RY), (RW), (RH));               \
} while (0)

world_seq world_frame_end(world *a)
{
    world_node **slots = NULL;
    sigrow *new_rows = NULL;
    size_t n_new = 0, cap_new = 0;
    size_t i, j;
    int max_depth = 0;
    world_seq base_seq, entry_seq;
    world_trace *t;
    drect *dmg = NULL;         /* the owed regions (ADR-0110): a
                                * growable scratch, merged as they
                                * arrive, capped at the end */
    int ndmg = 0, capdmg = 0;
    const sigrow *old_rows = NULL;
    size_t n_old = 0;

    if (!a || !a->building) return 0;

    /* settle FIRST, present after (ADR-0114's K3): the frame the
     * human sees carries settled values by construction, not by
     * the caller's remembering */
    (void)world__settle_frame(a);
    /* K5 (ADR-0117): the projection — object nodes resolve against
     * the PRESENTED world (the visible present + the open turn's
     * buffered acts), after settle, before any walk: the shown
     * object IS the acted object, at the revision, by construction */
    resolve_objects(a, a->building);

    /* ADR-0108: the diff base is CURSOR-SCOPED — the last frame
     * table inside the VISIBLE prefix (base < seq <= cursor). The
     * pre-ADR-0108 base (the last BUILT frame, even one in the
     * undone tail) answered "what did the build pipeline output
     * last", not "what is the present state's baseline"; after an
     * undo the two disagree, and the ledger's readout must take
     * the visible side. Tables for entries that died (folded or
     * truncated) are GC'd first — a dangling key is never a base. */
    fsig_gc(a);
    base_seq = 0;
    for (i = 0; i < a->nfsig; i++) {
        struct world_fsig *tab = &a->fsigs[i];
        if ((world_seq)a->base < tab->seq &&
            tab->seq <= (world_seq)a->cursor) {
            base_seq = tab->seq;          /* seq-ordered: the last
                                            * hit wins */
            old_rows = tab->rows;
            n_old = tab->n;
        }
    }

    collect(a->building, &new_rows, &n_new, &cap_new, 1, &max_depth);
    /* the flat frame's parking is reserved BEFORE the ledger hears of
     * the frame: a frame whose nodes cannot be parked is a frame not
     * committed (frame_push's own growth is the defense, never the
     * plan — the fault battery found a refused growth dropping the
     * whole tree on the floor while the entry stood, ADR-0122) */
    slots = (world_node **)malloc((n_new + 1) * sizeof(*slots));
    if (!slots) { free(new_rows); free(dmg); return 0; }
    if (n_new > 1) qsort(new_rows, n_new, sizeof(*new_rows), sigrow_cmp);

    t = &a->trace;
    t->from = base_seq;
    t->nodes = (int)n_new;
    t->depth = max_depth;
    t->sampled = a->samples_this_frame;
    t->added = t->removed = t->changed = 0;
    t->has_damage = false;
    i = j = 0;
    while (i < n_old && j < n_new) {
        int c = strcmp(old_rows[i].path, new_rows[j].path);
        if (c == 0) {
            if (old_rows[i].sig != new_rows[j].sig) {
                t->changed++;
                /* a changed node owes BOTH areas: it stopped
                 * painting where it was and paints where it is
                 * (ADR-0106 — the vacated area repaints too) */
                if (old_rows[i].has_rect)
                    DMG_ADD(old_rows[i].rx, old_rows[i].ry,
                            old_rows[i].rw, old_rows[i].rh);
                if (new_rows[j].has_rect)
                    DMG_ADD(new_rows[j].rx, new_rows[j].ry,
                            new_rows[j].rw, new_rows[j].rh);
            }
            i++; j++;
        } else if (c < 0) {
            t->removed++;
            if (old_rows[i].has_rect)
                DMG_ADD(old_rows[i].rx, old_rows[i].ry,
                        old_rows[i].rw, old_rows[i].rh);
            i++;
        } else {
            t->added++;
            if (new_rows[j].has_rect)
                DMG_ADD(new_rows[j].rx, new_rows[j].ry,
                        new_rows[j].rw, new_rows[j].rh);
            j++;
        }
    }
    for (; i < n_old; i++) {
        t->removed++;
        if (old_rows[i].has_rect)
            DMG_ADD(old_rows[i].rx, old_rows[i].ry,
                    old_rows[i].rw, old_rows[i].rh);
    }
    for (; j < n_new; j++) {
        t->added++;
        if (new_rows[j].has_rect)
            DMG_ADD(new_rows[j].rx, new_rows[j].ry,
                    new_rows[j].rw, new_rows[j].rh);
    }
    dmg_cap(dmg, &ndmg);
    t->nregions = ndmg;
    t->has_damage = ndmg > 0;
    if (t->has_damage) {
        double bx0 = dmg[0].x0, by0 = dmg[0].y0;
        double bx1 = dmg[0].x1, by1 = dmg[0].y1;
        int r;
        for (r = 1; r < ndmg; r++) dmg_grow(&bx0, &by0, &bx1, &by1,
                                            &dmg[r]);
        t->damage_x = bx0; t->damage_y = by0;
        t->damage_w = bx1 - bx0; t->damage_h = by1 - by0;
        for (r = 0; r < ndmg; r++) {
            t->regions[r][0] = dmg[r].x0;
            t->regions[r][1] = dmg[r].y0;
            t->regions[r][2] = dmg[r].x1 - dmg[r].x0;
            t->regions[r][3] = dmg[r].y1 - dmg[r].y0;
        }
    }

    /* the entry's seq is dense and predictable: truncation happens
     * inside the gate first, so the next seq is min(cursor,n)+1. */
    entry_seq = (a->cursor < a->n ? a->cursor : a->n) + 1;
    t->to = entry_seq;

    /* serialize once: the canonical bytes every channel drains */
    a->serialized.n = 0;
    a->serialized.oom = 0;
    if (a->serialized.p) a->serialized.p[0] = '\0';
    world_buf_printf(&a->serialized,
             "{\"trace\":{\"from\":%lld,\"to\":%lld,\"nodes\":%d,"
             "\"added\":%d,\"removed\":%d,\"changed\":%d,\"depth\":%d,"
             "\"sampled\":%d,\"damage\":",
             (long long)t->from, (long long)t->to, t->nodes,
             t->added, t->removed, t->changed, t->depth, t->sampled);
    if (t->has_damage) {
        int r;
        world_buf_printf(&a->serialized,
                        "[%.17g,%.17g,%.17g,%.17g],\"regions\":[",
                        t->damage_x, t->damage_y,
                        t->damage_w, t->damage_h);
        for (r = 0; r < t->nregions; r++)
            world_buf_printf(&a->serialized,
                            "%s[%.17g,%.17g,%.17g,%.17g]",
                            r ? "," : "",
                            t->regions[r][0], t->regions[r][1],
                            t->regions[r][2], t->regions[r][3]);
        world_buf_puts(&a->serialized, "]},\"tree\":");
    } else {
        world_buf_puts(&a->serialized, "null},\"tree\":");
    }
    serialize_node(&a->serialized, a->building);
    world_buf_putc(&a->serialized, '}');

    /* a refused serializer is a refused frame: the ledger never
     * receives a partial canonical text (ADR-0122) */
    if (a->serialized.oom) { free(slots); free(new_rows); free(dmg); return 0; }

    {
        world_seq got;
        if (base_seq) {
            world_seq just = base_seq;
            got = world__commit(a, "present.frame",
                               a->serialized.p ? a->serialized.p : "",
                               &just, 1, WORLD_MACHINE,
                               NULL, NULL, NULL, NULL);
        } else {
            got = world__commit(a, "present.frame",
                               a->serialized.p ? a->serialized.p : "",
                               NULL, 0, WORLD_MACHINE,
                               NULL, NULL, NULL, NULL);
        }
        if (!got) { free(slots); free(new_rows); free(dmg); return 0; }  /* old_rows
                                          * is BORROWED from the base
                                          * table (ADR-0108) */
    }

    /* the old frame retires; the new one becomes the last committed.
     * frame_nodes[0] is the tree root — node_free recurses, so only
     * the root may be freed (the flat array holds children too). */
    if (a->nframe > 0) node_free(a->frame_nodes[0]);
    free(a->frame_nodes);
    a->frame_nodes = slots;           /* the reservation made above */
    a->nframe = 0;
    a->capframe = n_new + 1;
    subtree_summarize(a->building);   /* the raster's cull reads
                                       * the summaries off the
                                       * committed nodes (ADR-0110) */
    frame_push(a, a->building);
    a->building = NULL;

    /* the new frame's table joins the bases (ADR-0108): the rows
     * own their paths; the tree they were collected from retires
     * at the NEXT frame, the table stays */
    fsig_store(a, entry_seq, new_rows, n_new);

    free(new_rows);
    free(dmg);
    return entry_seq;
}

const char *world_serialize(const world *a)
{
    if (!a || !a->serialized.p || a->serialized.oom) return NULL;
    return a->serialized.p;
}

const world_trace *world_trace_last(const world *a)
{
    if (!a || a->trace.to == 0) return NULL;
    return &a->trace;
}

/* ================= law 5: hit ===================================== */

typedef struct { const world_node *best; int best_depth; } hit_best;

static void hit_walk(const world_node *n, double x, double y,
                     hit_best *hb)
{
    int i;
    if (!n) return;
    if (n->has_rect &&
        x >= n->rx && x < n->rx + n->rw &&
        y >= n->ry && y < n->ry + n->rh) {
        int depth = 0;
        const world_node *p;
        for (p = n; p->parent; p = p->parent) depth++;
        /* deepest wins; later sibling wins the same-depth tie
         * (paint order) — the >= does both. */
        if (!hb->best || depth >= hb->best_depth) {
            hb->best = n;
            hb->best_depth = depth;
        }
    }
    for (i = 0; i < n->nchildren; i++)
        hit_walk(n->children[i], x, y, hb);
}

const world_node *world_hit(const world *a, double x, double y)
{
    hit_best hb = { NULL, -1 };
    if (!a || a->nframe == 0 || !a->frame_nodes) return NULL;
    hit_walk(a->frame_nodes[0], x, y, &hb);
    return hb.best;
}

/* ================= law 6: interactors ============================= */

struct world_interactor {
    char *name;
    char *initial_state;
    world_transition *table;    /* deep copy (owned strings) */
    int n;
};

/* The registry walk the checkpoint digest reads (ADR-0107): the
 * struct stays private to this file (the same discipline the
 * compaction guard's accessors follow), the digest gets borrowed
 * name/state pairs in registration order. state_at folds through
 * world__machine_state — the digest claims exactly what dispatch
 * would see, nothing cached. */
size_t world__interactor_count(const world *a)
{
    return a ? a->ninter : 0;
}

const char *world__interactor_name(const world *a, size_t i)
{
    if (!a || i >= a->ninter || !a->interactors[i]) return NULL;
    return a->interactors[i]->name;
}

const char *world__interactor_state(const world *a, size_t i)
{
    const world_interactor *m;
    if (!a || i >= a->ninter || !a->interactors[i]) return NULL;
    m = a->interactors[i];
    return world__machine_state(a, m->name, m->initial_state);
}

world_interactor *world_interactor_new(world *a, const char *name,
                                     const char *initial_state,
                                     const world_transition *table,
                                     int n)
{
    world_interactor *m;
    int i;
    if (!a || !name || !initial_state || (!table && n > 0)) return NULL;

    m = (world_interactor *)calloc(1, sizeof(*m));
    if (!m) return NULL;
    m->name = world_strdup(name);
    m->initial_state = world_strdup(initial_state);
    m->n = n;
    if (n > 0) {
        m->table = (world_transition *)calloc((size_t)n,
                                             sizeof(*m->table));
        if (!m->table || !m->name || !m->initial_state) {
            free(m->table); free(m->name); free(m->initial_state);
            free(m);
            return NULL;
        }
        for (i = 0; i < n; i++) {
            m->table[i].event = world_strdup(table[i].event);
            m->table[i].from = world_strdup(table[i].from);
            m->table[i].entry_kind = world_strdup(table[i].entry_kind);
            m->table[i].to = world_strdup(table[i].to);
        }
        /* the table lands whole or not at all: a half-copied row
         * would reach a dispatch as a NULL string (ADR-0122) */
        for (i = 0; i < n; i++) {
            if (m->table[i].event && m->table[i].from &&
                m->table[i].entry_kind && m->table[i].to) continue;
            {
                /* every row was copied before the check: the rows
                 * after the broken one were copied too (the fault
                 * battery's own leak report caught a cleanup that
                 * freed only the prefix) */
                int k;
                for (k = 0; k < n; k++) {
                    free((char *)m->table[k].event);
                    free((char *)m->table[k].from);
                    free((char *)m->table[k].entry_kind);
                    free((char *)m->table[k].to);
                }
            }
            free(m->table); free(m->name); free(m->initial_state);
            free(m);
            return NULL;
        }
    }

    if (a->ninter == a->capinter) {
        size_t ncap = a->capinter ? a->capinter * 2 : 8;
        world_interactor **nm =
            (world_interactor **)realloc(a->interactors,
                                        ncap * sizeof(*nm));
        if (!nm) {           /* an interactor that cannot register is
                              * REFUSED, whole: an unregistered handle
                              * was the v1 edge whose strings leaked at
                              * close (ADR-0122 closes it) */
            int k;
            for (k = 0; k < n; k++) {
                free((char *)m->table[k].event);
                free((char *)m->table[k].from);
                free((char *)m->table[k].entry_kind);
                free((char *)m->table[k].to);
            }
            free(m->table); free(m->name); free(m->initial_state);
            free(m);
            return NULL;
        }
        a->interactors = nm;
        a->capinter = ncap;
    }
    a->interactors[a->ninter++] = m;
    return m;
}

void world_mount(world *a, world_interactor *m, const char *node_path)
{
    size_t i;
    if (!a || !m || !node_path) return;
    for (i = 0; i < a->nmount; i++)
        if (a->mounts[i].m == m && strcmp(a->mounts[i].path,
                                          node_path) == 0)
            return;                       /* idempotent */
    if (a->nmount == a->capmount) {
        size_t ncap = a->capmount ? a->capmount * 2 : 8;
        struct world_mount *nm =
            (struct world_mount *)realloc(a->mounts,
                                         ncap * sizeof(*nm));
        if (!nm) return;
        a->mounts = nm;
        a->capmount = ncap;
    }
    a->mounts[a->nmount].m = m;
    a->mounts[a->nmount].path = world_strdup(node_path);
    a->nmount++;
}

void world_unmount(world *a, world_interactor *m, const char *node_path)
{
    size_t i;
    if (!a || !m || !node_path) return;
    for (i = 0; i < a->nmount; i++) {
        if (a->mounts[i].m == m && strcmp(a->mounts[i].path,
                                          node_path) == 0) {
            free(a->mounts[i].path);
            a->mounts[i] = a->mounts[a->nmount - 1];
            a->nmount--;
            return;
        }
    }
}

world_seq world_dispatch(world *a, world_interactor *m, const char *event,
                       const char *node_path)
{
    size_t i;
    const char *state;
    char payload[256];
    int k;
    if (!a || !m || !event || !node_path) return 0;

    /* transition-only: no mount, no work, no entry */
    for (i = 0; i < a->nmount; i++)
        if (a->mounts[i].m == m && strcmp(a->mounts[i].path,
                                          node_path) == 0)
            break;
    if (i == a->nmount) return 0;

    state = world__machine_state(a, m->name, m->initial_state);
    for (k = 0; k < m->n; k++)
        if (strcmp(m->table[k].from, state) == 0 &&
            strcmp(m->table[k].event, event) == 0)
            break;
    if (k == m->n) return 0;              /* no transition: no entry */

    snprintf(payload, sizeof(payload),
             "{\"machine\":\"%s\",\"on\":\"%s\",\"from\":\"%s\","
             "\"to\":\"%s\"}",
             m->name, node_path, state, m->table[k].to);
    return world__commit(a, m->table[k].entry_kind, payload,
                        NULL, 0, WORLD_HUMAN,
                        m->name, node_path, state, m->table[k].to);
}

world_seq world_command(world *a, const char *node_path,
                      const char *command, double x, double y)
{
    char payload[256];
    if (!a || !node_path || !command) return 0;
    snprintf(payload, sizeof(payload),
             "{\"on\":\"%s\",\"command\":\"%s\",\"x\":%.17g,"
             "\"y\":%.17g}", node_path, command, x, y);
    return world__commit(a, "act.command", payload, NULL, 0,
                        WORLD_HUMAN, NULL, node_path, NULL, NULL);
}

/* ================= close faces ==================================== */

void world__close_present(world *a)
{
    size_t k;
    node_free(a->building);
    a->building = NULL;
    if (a->nframe > 0) node_free(a->frame_nodes[0]);  /* recursive:
        children die with the root; the flat array only points */
    free(a->frame_nodes);
    a->frame_nodes = NULL;
    a->nframe = a->capframe = 0;
    for (k = 0; k < a->nfsig; k++) fsig_free_one(&a->fsigs[k]);
    free(a->fsigs);                       /* the diff-base tables
                                           * (ADR-0108) */
    a->fsigs = NULL;
    a->nfsig = a->capfsig = 0;
    world_buf_free(&a->serialized);
    for (k = 0; k < a->nmount; k++) free(a->mounts[k].path);
    free(a->mounts);
    a->mounts = NULL;
    a->nmount = a->capmount = 0;
    for (k = 0; k < a->ninter; k++) {
        world_interactor *m = a->interactors[k];
        int i;
        if (!m) continue;
        for (i = 0; i < m->n; i++) {
            free((char *)m->table[i].event);
            free((char *)m->table[i].from);
            free((char *)m->table[i].entry_kind);
            free((char *)m->table[i].to);
        }
        free(m->table);
        free(m->name);
        free(m->initial_state);
        free(m);
    }
    free(a->interactors);
    a->interactors = NULL;
    a->ninter = a->capinter = 0;
}

/* ================= law 2, memory: the compaction guard ============ */

/* May the prefix [1..floor] be folded without orphaning a registered
 * machine? A machine's visible state is the fold of its transition
 * entries (L6); if its LAST transition lies inside the fold window,
 * compaction would silently reset it to the initial state — the one
 * behavioral drift the band kernel never risked (its machines held
 * their own state) and world's guard exists to forbid (ADR-0100).
 * Machines with no visible transitions have nothing to orphan. */
bool world__machines_foldable(const world *a, world_seq floor)
{
    size_t i;
    if (!a) return false;
    for (i = 0; i < a->ninter; i++) {
        world_interactor *m = a->interactors[i];
        world_seq last;
        if (!m || !m->name) continue;
        last = world__machine_last(a, m->name);
        if (last > 0 && last <= floor) return false;
    }
    return true;
}
