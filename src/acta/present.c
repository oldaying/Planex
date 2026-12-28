/*
 * present.c — the Acta kernel's laws L4 (trace), L5 (presentation),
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
#include "acta_internal.h"

#include <stdio.h>

/* ================= law 5: the node =============================== */
/* (the node layout lives in acta_internal.h since ADR-0099: the
 * pixel channel reads the committed frame's nodes directly — one
 * walk, one tree, every channel. present.c remains the only file
 * that MUTATES nodes.) */

static void node_free(acta_node *n)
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

acta_node *acta_frame_begin(acta *a)
{
    if (!a) return NULL;
    node_free(a->building);
    a->building = (acta_node *)calloc(1, sizeof(acta_node));
    if (!a->building) return NULL;
    a->building->role = acta_strdup("app");
    a->building->name = acta_strdup(a->name ? a->name : "acta");
    a->building->path = join_path("", a->building->name);
    a->samples_this_frame = 0;      /* law 4's counter resets per frame */
    return a->building;
}

acta_node *acta_node_child(acta_node *parent, const char *role,
                           const char *name)
{
    acta_node *c;
    if (!parent || !role || !name) return NULL;
    c = (acta_node *)calloc(1, sizeof(*c));
    if (!c) return NULL;
    c->parent = parent;
    c->role = acta_strdup(role);
    c->name = acta_strdup(name);
    c->path = join_path(parent->path, name);
    if (parent->nchildren == parent->capchildren) {
        int ncap = parent->capchildren ? parent->capchildren * 2 : 4;
        acta_node **nc =
            (acta_node **)realloc(parent->children,
                                  (size_t)ncap * sizeof(*nc));
        if (!nc) { node_free(c); return NULL; }
        parent->children = nc;
        parent->capchildren = ncap;
    }
    parent->children[parent->nchildren++] = c;
    return c;
}

void acta_node_text(acta_node *n, const char *text)
{
    if (!n) return;
    free(n->text);
    n->text = acta_strdup(text);
}

void acta_node_value(acta_node *n, double value)
{
    if (!n) return;
    n->value = value;
    n->has_value = true;
}

void acta_node_rect(acta_node *n, double x, double y, double w, double h)
{
    if (!n) return;
    n->rx = x; n->ry = y; n->rw = w; n->rh = h;
    n->has_rect = true;
}

void acta_node_flag(acta_node *n, const char *key, const char *value)
{
    int i;
    if (!n || !key || !value) return;
    for (i = 0; i < n->nflags; i++)
        if (strcmp(n->flag_keys[i], key) == 0) {
            free(n->flag_vals[i]);
            n->flag_vals[i] = acta_strdup(value);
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
    n->flag_keys[n->nflags] = acta_strdup(key);
    n->flag_vals[n->nflags] = acta_strdup(value);
    n->nflags++;
}

const char *acta_node_path(const acta_node *n)
{
    return n ? n->path : NULL;
}

/* ================= serialization (one render, every channel) ====== */

static void json_escape(acta_buf *b, const char *s)
{
    const unsigned char *p = (const unsigned char *)s;
    for (; *p; p++) {
        switch (*p) {
        case '"':  acta_buf_puts(b, "\\\""); break;
        case '\\': acta_buf_puts(b, "\\\\"); break;
        case '\n': acta_buf_puts(b, "\\n");  break;
        case '\r': acta_buf_puts(b, "\\r");  break;
        case '\t': acta_buf_puts(b, "\\t");  break;
        default:
            if (*p < 0x20)
                acta_buf_printf(b, "\\u%04x", (unsigned)*p);
            else
                acta_buf_putc(b, (char)*p);
        }
    }
}

static void serialize_node(acta_buf *b, const acta_node *n)
{
    int i;
    acta_buf_puts(b, "{\"role\":\"");
    json_escape(b, n->role);
    acta_buf_puts(b, "\",\"name\":\"");
    json_escape(b, n->name);
    acta_buf_puts(b, "\"");
    if (n->text) {
        acta_buf_puts(b, ",\"text\":\"");
        json_escape(b, n->text);
        acta_buf_putc(b, '"');
    }
    if (n->has_value)
        acta_buf_printf(b, ",\"value\":%.17g", n->value);
    if (n->has_rect)
        acta_buf_printf(b, ",\"rect\":[%.17g,%.17g,%.17g,%.17g]",
                        n->rx, n->ry, n->rw, n->rh);
    if (n->nflags > 0) {
        acta_buf_puts(b, ",\"flags\":{");
        for (i = 0; i < n->nflags; i++) {
            if (i) acta_buf_putc(b, ',');
            acta_buf_putc(b, '"');
            json_escape(b, n->flag_keys[i]);
            acta_buf_puts(b, "\":\"");
            json_escape(b, n->flag_vals[i]);
            acta_buf_putc(b, '"');
        }
        acta_buf_putc(b, '}');
    }
    if (n->nchildren > 0) {
        acta_buf_puts(b, ",\"children\":[");
        for (i = 0; i < n->nchildren; i++) {
            if (i) acta_buf_putc(b, ',');
            serialize_node(b, n->children[i]);
        }
        acta_buf_putc(b, ']');
    }
    acta_buf_putc(b, '}');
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

static unsigned long long node_sig(const acta_node *n)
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

static void collect(const acta_node *n, sigrow **out, size_t *n_out,
                    size_t *cap, int depth, int *max_depth)
{
    int i;
    if (!n) return;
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

/* flatten the building tree into the frame array (walk order) */
static void frame_push(acta *a, acta_node *n)
{
    int i;
    if (a->nframe == a->capframe) {
        size_t ncap = a->capframe ? a->capframe * 2 : 32;
        acta_node **nf =
            (acta_node **)realloc(a->frame_nodes,
                                  ncap * sizeof(*nf));
        if (!nf) return;
        a->frame_nodes = nf;
        a->capframe = ncap;
    }
    a->frame_nodes[a->nframe++] = n;
    for (i = 0; i < n->nchildren; i++) frame_push(a, n->children[i]);
}

/* The damage box's union step (ADR-0106): extend the bounds with a
 * rect. A rect with non-positive extent covers no pixels (the same
 * containment fill_rect and acta_hit use) — it paints nothing, so
 * it owes nothing and does not extend the box. */
static void dmg_union(bool *has, double *x0, double *y0,
                      double *x1, double *y1,
                      double rx, double ry, double rw, double rh)
{
    if (!(rw > 0.0) || !(rh > 0.0)) return;
    if (!*has) {
        *x0 = rx; *y0 = ry; *x1 = rx + rw; *y1 = ry + rh;
        *has = true;
        return;
    }
    if (rx < *x0) *x0 = rx;
    if (ry < *y0) *y0 = ry;
    if (rx + rw > *x1) *x1 = rx + rw;
    if (ry + rh > *y1) *y1 = ry + rh;
}

acta_seq acta_frame_end(acta *a)
{
    sigrow *old_rows = NULL, *new_rows = NULL;
    size_t n_old = 0, cap_old = 0, n_new = 0, cap_new = 0;
    size_t i, j;
    int max_depth = 0, prev_depth = 0;
    acta_seq base_seq, entry_seq;
    acta_trace *t;
    double dx0 = 0.0, dy0 = 0.0, dx1 = 0.0, dy1 = 0.0;  /* damage
                                            * bounds (ADR-0106) */

    if (!a || !a->building) return 0;

    /* the diff base is the last BUILT frame (the repair pipeline's
     * readout; cursor-scoped diffing is a registered caveat). Its
     * seq is the previous trace.to — 0 before the first frame. */
    base_seq = a->trace.to;

    collect(a->building, &new_rows, &n_new, &cap_new, 1, &max_depth);
    collect(a->frame_nodes ? a->frame_nodes[0] : NULL,
            &old_rows, &n_old, &cap_old, 1, &prev_depth);
    if (n_old > 1) qsort(old_rows, n_old, sizeof(*old_rows), sigrow_cmp);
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
                    dmg_union(&t->has_damage, &dx0, &dy0, &dx1, &dy1,
                              old_rows[i].rx, old_rows[i].ry,
                              old_rows[i].rw, old_rows[i].rh);
                if (new_rows[j].has_rect)
                    dmg_union(&t->has_damage, &dx0, &dy0, &dx1, &dy1,
                              new_rows[j].rx, new_rows[j].ry,
                              new_rows[j].rw, new_rows[j].rh);
            }
            i++; j++;
        } else if (c < 0) {
            t->removed++;
            if (old_rows[i].has_rect)
                dmg_union(&t->has_damage, &dx0, &dy0, &dx1, &dy1,
                          old_rows[i].rx, old_rows[i].ry,
                          old_rows[i].rw, old_rows[i].rh);
            i++;
        } else {
            t->added++;
            if (new_rows[j].has_rect)
                dmg_union(&t->has_damage, &dx0, &dy0, &dx1, &dy1,
                          new_rows[j].rx, new_rows[j].ry,
                          new_rows[j].rw, new_rows[j].rh);
            j++;
        }
    }
    for (; i < n_old; i++) {
        t->removed++;
        if (old_rows[i].has_rect)
            dmg_union(&t->has_damage, &dx0, &dy0, &dx1, &dy1,
                      old_rows[i].rx, old_rows[i].ry,
                      old_rows[i].rw, old_rows[i].rh);
    }
    for (; j < n_new; j++) {
        t->added++;
        if (new_rows[j].has_rect)
            dmg_union(&t->has_damage, &dx0, &dy0, &dx1, &dy1,
                      new_rows[j].rx, new_rows[j].ry,
                      new_rows[j].rw, new_rows[j].rh);
    }
    if (t->has_damage) {
        t->damage_x = dx0; t->damage_y = dy0;
        t->damage_w = dx1 - dx0; t->damage_h = dy1 - dy0;
    }

    /* the entry's seq is dense and predictable: truncation happens
     * inside the gate first, so the next seq is min(cursor,n)+1. */
    entry_seq = (a->cursor < a->n ? a->cursor : a->n) + 1;
    t->to = entry_seq;

    /* serialize once: the canonical bytes every channel drains */
    a->serialized.n = 0;
    if (a->serialized.p) a->serialized.p[0] = '\0';
    acta_buf_printf(&a->serialized,
             "{\"trace\":{\"from\":%lld,\"to\":%lld,\"nodes\":%d,"
             "\"added\":%d,\"removed\":%d,\"changed\":%d,\"depth\":%d,"
             "\"sampled\":%d,\"damage\":",
             (long long)t->from, (long long)t->to, t->nodes,
             t->added, t->removed, t->changed, t->depth, t->sampled);
    if (t->has_damage)
        acta_buf_printf(&a->serialized,
                        "[%.17g,%.17g,%.17g,%.17g]},\"tree\":",
                        t->damage_x, t->damage_y,
                        t->damage_w, t->damage_h);
    else
        acta_buf_puts(&a->serialized, "null},\"tree\":");
    serialize_node(&a->serialized, a->building);
    acta_buf_putc(&a->serialized, '}');

    {
        acta_seq got;
        if (base_seq) {
            acta_seq just = base_seq;
            got = acta__commit(a, "present.frame",
                               a->serialized.p ? a->serialized.p : "",
                               &just, 1, ACTA_MACHINE,
                               NULL, NULL, NULL, NULL);
        } else {
            got = acta__commit(a, "present.frame",
                               a->serialized.p ? a->serialized.p : "",
                               NULL, 0, ACTA_MACHINE,
                               NULL, NULL, NULL, NULL);
        }
        if (!got) { free(old_rows); free(new_rows); return 0; }
    }

    /* the old frame retires; the new one becomes the last committed.
     * frame_nodes[0] is the tree root — node_free recurses, so only
     * the root may be freed (the flat array holds children too). */
    if (a->nframe > 0) node_free(a->frame_nodes[0]);
    free(a->frame_nodes);
    a->frame_nodes = NULL;
    a->nframe = a->capframe = 0;
    frame_push(a, a->building);
    a->building = NULL;

    free(old_rows);
    free(new_rows);
    return entry_seq;
}

const char *acta_serialize(const acta *a)
{
    if (!a || !a->serialized.p) return NULL;
    return a->serialized.p;
}

const acta_trace *acta_trace_last(const acta *a)
{
    if (!a || a->trace.to == 0) return NULL;
    return &a->trace;
}

/* ================= law 5: hit ===================================== */

typedef struct { const acta_node *best; int best_depth; } hit_best;

static void hit_walk(const acta_node *n, double x, double y,
                     hit_best *hb)
{
    int i;
    if (!n) return;
    if (n->has_rect &&
        x >= n->rx && x < n->rx + n->rw &&
        y >= n->ry && y < n->ry + n->rh) {
        int depth = 0;
        const acta_node *p;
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

const acta_node *acta_hit(const acta *a, double x, double y)
{
    hit_best hb = { NULL, -1 };
    if (!a || a->nframe == 0 || !a->frame_nodes) return NULL;
    hit_walk(a->frame_nodes[0], x, y, &hb);
    return hb.best;
}

/* ================= law 6: interactors ============================= */

struct acta_interactor {
    char *name;
    char *initial_state;
    acta_transition *table;    /* deep copy (owned strings) */
    int n;
};

/* The registry walk the checkpoint digest reads (ADR-0107): the
 * struct stays private to this file (the same discipline the
 * compaction guard's accessors follow), the digest gets borrowed
 * name/state pairs in registration order. state_at folds through
 * acta__machine_state — the digest claims exactly what dispatch
 * would see, nothing cached. */
size_t acta__interactor_count(const acta *a)
{
    return a ? a->ninter : 0;
}

const char *acta__interactor_name(const acta *a, size_t i)
{
    if (!a || i >= a->ninter || !a->interactors[i]) return NULL;
    return a->interactors[i]->name;
}

const char *acta__interactor_state(const acta *a, size_t i)
{
    const acta_interactor *m;
    if (!a || i >= a->ninter || !a->interactors[i]) return NULL;
    m = a->interactors[i];
    return acta__machine_state(a, m->name, m->initial_state);
}

acta_interactor *acta_interactor_new(acta *a, const char *name,
                                     const char *initial_state,
                                     const acta_transition *table,
                                     int n)
{
    acta_interactor *m;
    int i;
    if (!a || !name || !initial_state || (!table && n > 0)) return NULL;

    m = (acta_interactor *)calloc(1, sizeof(*m));
    if (!m) return NULL;
    m->name = acta_strdup(name);
    m->initial_state = acta_strdup(initial_state);
    m->n = n;
    if (n > 0) {
        m->table = (acta_transition *)calloc((size_t)n,
                                             sizeof(*m->table));
        if (!m->table || !m->name || !m->initial_state) {
            free(m->table); free(m->name); free(m->initial_state);
            free(m);
            return NULL;
        }
        for (i = 0; i < n; i++) {
            m->table[i].event = acta_strdup(table[i].event);
            m->table[i].from = acta_strdup(table[i].from);
            m->table[i].entry_kind = acta_strdup(table[i].entry_kind);
            m->table[i].to = acta_strdup(table[i].to);
        }
    }

    if (a->ninter == a->capinter) {
        size_t ncap = a->capinter ? a->capinter * 2 : 8;
        acta_interactor **nm =
            (acta_interactor **)realloc(a->interactors,
                                        ncap * sizeof(*nm));
        if (!nm) return m;   /* unregistered handle still works; only
                              * its strings would leak at close — the
                              * accepted v1 edge, registered in the
                              * ADR's known issues */
        a->interactors = nm;
        a->capinter = ncap;
    }
    a->interactors[a->ninter++] = m;
    return m;
}

void acta_mount(acta *a, acta_interactor *m, const char *node_path)
{
    size_t i;
    if (!a || !m || !node_path) return;
    for (i = 0; i < a->nmount; i++)
        if (a->mounts[i].m == m && strcmp(a->mounts[i].path,
                                          node_path) == 0)
            return;                       /* idempotent */
    if (a->nmount == a->capmount) {
        size_t ncap = a->capmount ? a->capmount * 2 : 8;
        struct acta_mount *nm =
            (struct acta_mount *)realloc(a->mounts,
                                         ncap * sizeof(*nm));
        if (!nm) return;
        a->mounts = nm;
        a->capmount = ncap;
    }
    a->mounts[a->nmount].m = m;
    a->mounts[a->nmount].path = acta_strdup(node_path);
    a->nmount++;
}

void acta_unmount(acta *a, acta_interactor *m, const char *node_path)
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

acta_seq acta_dispatch(acta *a, acta_interactor *m, const char *event,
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

    state = acta__machine_state(a, m->name, m->initial_state);
    for (k = 0; k < m->n; k++)
        if (strcmp(m->table[k].from, state) == 0 &&
            strcmp(m->table[k].event, event) == 0)
            break;
    if (k == m->n) return 0;              /* no transition: no entry */

    snprintf(payload, sizeof(payload),
             "{\"machine\":\"%s\",\"on\":\"%s\",\"from\":\"%s\","
             "\"to\":\"%s\"}",
             m->name, node_path, state, m->table[k].to);
    return acta__commit(a, m->table[k].entry_kind, payload,
                        NULL, 0, ACTA_HUMAN,
                        m->name, node_path, state, m->table[k].to);
}

acta_seq acta_command(acta *a, const char *node_path,
                      const char *command, double x, double y)
{
    char payload[256];
    if (!a || !node_path || !command) return 0;
    snprintf(payload, sizeof(payload),
             "{\"on\":\"%s\",\"command\":\"%s\",\"x\":%.17g,"
             "\"y\":%.17g}", node_path, command, x, y);
    return acta__commit(a, "act.command", payload, NULL, 0,
                        ACTA_HUMAN, NULL, node_path, NULL, NULL);
}

/* ================= close faces ==================================== */

void acta__close_present(acta *a)
{
    size_t k;
    node_free(a->building);
    a->building = NULL;
    if (a->nframe > 0) node_free(a->frame_nodes[0]);  /* recursive:
        children die with the root; the flat array only points */
    free(a->frame_nodes);
    a->frame_nodes = NULL;
    a->nframe = a->capframe = 0;
    acta_buf_free(&a->serialized);
    for (k = 0; k < a->nmount; k++) free(a->mounts[k].path);
    free(a->mounts);
    a->mounts = NULL;
    a->nmount = a->capmount = 0;
    for (k = 0; k < a->ninter; k++) {
        acta_interactor *m = a->interactors[k];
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
 * their own state) and Acta's guard exists to forbid (ADR-0100).
 * Machines with no visible transitions have nothing to orphan. */
bool acta__machines_foldable(const acta *a, acta_seq floor)
{
    size_t i;
    if (!a) return false;
    for (i = 0; i < a->ninter; i++) {
        acta_interactor *m = a->interactors[i];
        acta_seq last;
        if (!m || !m->name) continue;
        last = acta__machine_last(a, m->name);
        if (last > 0 && last <= floor) return false;
    }
    return true;
}
