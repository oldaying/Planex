/* semantics.c — law 5's semantics channel (ADR-0123): the non-visual
 * half of "one tree, every channel".
 *
 * The channel DERIVES: the snapshot is a projection of the last
 * committed frame (the same node array world_serialize walks), the
 * change stream is law 4's readout expressed in paths, the action
 * query is K4's affordance fold. Nothing here mutates the world;
 * nothing here is a store — a snapshot taken twice from one frame
 * is byte-identical, and every string the snapshot hands out is
 * owned by it (the world may build the next frame, or close,
 * without moving them).
 *
 * The closed state vocabulary (WORLD_STATE_*) is a lookup table,
 * not kernel state: a flag whose KEY is in the table sets its bit,
 * every other flag stays a flag. The platform mapping (role ->
 * platform role, WORLD_STATE_* -> platform state) is consumer
 * data — the adapter's tables, never a second truth here. */

#include "world_internal.h"

#include <stdlib.h>
#include <string.h>

struct world_sem {
    world_sem_node *nodes;      /* owned rows, tree order */
    size_t          n;
    world_buf       text;       /* world_sem_serialize's bytes */
};

/* the closed vocabulary: flag key -> state bit */
static const struct { const char *key; unsigned bit; } k_states[] = {
    { "checked",  WORLD_STATE_CHECKED  },
    { "selected", WORLD_STATE_SELECTED },
    { "expanded", WORLD_STATE_EXPANDED },
    { "disabled", WORLD_STATE_DISABLED },
    { "busy",     WORLD_STATE_BUSY     },
    { "focused",  WORLD_STATE_FOCUSED  },
    { "readonly", WORLD_STATE_READONLY },
    { "invalid",  WORLD_STATE_INVALID   },
    { "required", WORLD_STATE_REQUIRED },
    { "pressed",  WORLD_STATE_PRESSED  },
};

static unsigned states_of(const world_node *n)
{
    unsigned bits = 0;
    int i, k;
    for (i = 0; i < n->nflags; i++)
        for (k = 0; k < (int)(sizeof(k_states) / sizeof(k_states[0])); k++)
            if (strcmp(n->flag_keys[i], k_states[k].key) == 0) {
                bits |= k_states[k].bit;
                break;
            }
    return bits;
}

static const char *label_of(const world_node *n)
{
    int i;
    for (i = 0; i < n->nflags; i++)
        if (strcmp(n->flag_keys[i], "label") == 0)
            return n->flag_vals[i];
    return NULL;
}

static char *xstrdup(const char *s)
{
    char *d;
    size_t len;
    if (!s) return NULL;
    len = strlen(s) + 1;
    d = (char *)malloc(len);
    if (d) memcpy(d, s, len);
    return d;
}

/* the parent lookup's index: pointers sorted, each carrying its
 * ORIGINAL frame_nodes index (the sorted position is NOT the row's
 * index — conflating them was a real bug the battery caught: the
 * answer depended on heap layout). */
typedef struct {
    const world_node *n;
    size_t            i;        /* the row's index in frame_nodes */
} nidx;

static int cmp_nidx(const void *a, const void *b)
{
    const nidx *pa = (const nidx *)a, *pb = (const nidx *)b;
    return (pa->n > pb->n) - (pa->n < pb->n);
}

/* binary search over the sorted nidx array; -1 when absent (un-
 * reachable: a node's parent is in the frame — ghosts left with
 * their subtrees) or when there is no parent (the root) */
static int parent_index(const nidx *sorted, size_t n,
                        const world_node *parent)
{
    size_t lo = 0, hi = n;
    if (!parent) return -1;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (sorted[mid].n == parent) return (int)sorted[mid].i;
        if (sorted[mid].n < parent) lo = mid + 1; else hi = mid;
    }
    return -1;
}

world_sem *world_semantics(const world *a)
{
    world_sem *s;
    nidx *sorted = NULL;
    size_t i;

    if (!a || a->nframe == 0 || !a->frame_nodes) return NULL;

    s = (world_sem *)malloc(sizeof(*s));
    if (!s) return NULL;
    memset(s, 0, sizeof(*s));
    s->nodes = (world_sem_node *)malloc(a->nframe * sizeof(*s->nodes));
    if (!s->nodes) { free(s); return NULL; }
    memset(s->nodes, 0, a->nframe * sizeof(*s->nodes));
    s->n = a->nframe;

    if (a->nframe > 1) {              /* the root needs no lookup */
        sorted = (nidx *)malloc(a->nframe * sizeof(*sorted));
        if (!sorted) goto oom;
        for (i = 0; i < a->nframe; i++) {
            sorted[i].n = a->frame_nodes[i];
            sorted[i].i = i;
        }
        qsort(sorted, a->nframe, sizeof(nidx), cmp_nidx);
    }

    for (i = 0; i < s->n; i++) {
        const world_node *n = a->frame_nodes[i];
        const char *want_name;   /* the label flag when present, else
                                  * the text — decided BEFORE any
                                  * copy, so a refused allocation
                                  * cannot silently fall back and
                                  * return a snapshot that dropped
                                  * the label (the fault battery's
                                  * find: a refusal is total) */
        world_sem_node *row = &s->nodes[i];
        want_name = label_of(n);
        if (!want_name) want_name = n->text;
        row->path   = xstrdup(n->path);
        row->role   = xstrdup(n->role);
        row->name   = xstrdup(want_name);
        row->text   = xstrdup(n->text);
        row->value  = n->value;      row->has_value = n->has_value;
        row->x = n->rx; row->y = n->ry; row->w = n->rw; row->h = n->rh;
        row->has_rect = n->has_rect;
        row->object = n->obj_id;
        row->states = states_of(n);
        row->parent = parent_index((const nidx *)sorted, a->nframe,
                                    n->parent);
        if ((n->path && !row->path) || (n->role && !row->role) ||
            (want_name && !row->name) || (n->text && !row->text))
            goto oom;
    }
    free(sorted);
    return s;

oom:
    free(sorted);
    world_sem_free(s);
    return NULL;
}

void world_sem_free(world_sem *s)
{
    size_t i;
    if (!s) return;
    for (i = 0; i < s->n; i++) {
        free((char *)s->nodes[i].path);
        free((char *)s->nodes[i].role);
        free((char *)s->nodes[i].name);
        free((char *)s->nodes[i].text);
    }
    free(s->nodes);
    world_buf_free(&s->text);
    free(s);
}

size_t world_sem_count(const world_sem *s)
{
    return (s && s->nodes) ? s->n : 0;
}

const world_sem_node *world_sem_at(const world_sem *s, size_t i)
{
    if (!s || !s->nodes || i >= s->n) return NULL;
    return &s->nodes[i];
}

static void sem_row(world_buf *b, const world_sem_node *r, size_t idx)
{
    world_buf_printf(b, "{\"i\":%zu,\"path\":\"", idx);
    world__json_escape(b, r->path);
    world_buf_puts(b, "\",\"role\":\"");
    world__json_escape(b, r->role);
    world_buf_puts(b, "\",\"name\":\"");
    world__json_escape(b, r->name ? r->name : "");
    if (r->text) {
        world_buf_puts(b, "\",\"text\":\"");
        world__json_escape(b, r->text);
    }
    world_buf_printf(b, "\",\"states\":%u", r->states);
    if (r->has_value)
        world_buf_printf(b, ",\"value\":%.17g", r->value);
    if (r->has_rect)
        world_buf_printf(b, ",\"rect\":[%.17g,%.17g,%.17g,%.17g]",
                         r->x, r->y, r->w, r->h);
    if (r->object)
        world_buf_printf(b, ",\"object\":%lld", (long long)r->object);
    if (r->parent >= 0)
        world_buf_printf(b, ",\"parent\":%d", r->parent);
    world_buf_puts(b, "}\n");
}

const char *world_sem_serialize(world_sem *s)
{
    size_t i;
    if (!s || !s->nodes) return NULL;
    world_buf_free(&s->text);
    for (i = 0; i < s->n; i++)
        sem_row(&s->text, &s->nodes[i], i);
    if (s->text.oom) {          /* a refused growth reads as empty; the
                                 * snapshot's rows are intact (the fault
                                 * battery's law) */
        world_buf_free(&s->text);
        return NULL;
    }
    return s->text.p ? s->text.p : "";
}

/* ---- the change stream: law 4's readout in paths ---------------- */

size_t world_sem_changes(const world *a, world_sem_change *out, size_t max)
{
    size_t total, i, kept = 0;
    if (!a || a->trace.to == 0) return 0;

    /* the same pair of frame tables the readout was computed
     * against, diffed by path; the paths+kinds are copied into the
     * world's scratch (present.c owns the tables, semantics.c owns
     * the scratch) */
    total = world__fsig_diff(a, a->trace.to, a->trace.from);
    if (total == 0) return 0;

    if (out)
        for (i = 0; i < a->nsem_paths && kept < max; i++, kept++) {
            out[kept].path = a->sem_paths[i];
            out[kept].kind = a->sem_kinds[i];
        }
    return total;
}

size_t world_sem_actions(const world *a, const world_sem_node *n,
                         const char **out, size_t max)
{
    if (!a || !n || n->object == 0) return 0;
    return world_affordances(a, n->object, out, max);
}

void world__close_semantics(world *a)
{
    size_t i;
    if (!a) return;
    for (i = 0; i < a->nsem_paths; i++) free(a->sem_paths[i]);
    free(a->sem_paths);
    free(a->sem_kinds);
    a->sem_paths = NULL;
    a->sem_kinds = NULL;
    a->nsem_paths = a->capsem_paths = 0;
}
