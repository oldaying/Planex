/*
 * core.c — the world kernel's core (ADR-0097): laws L1 (tick), L2
 * (the ledger, cursor, fold), and the shared machinery (buffer,
 * single gate, machine-state fold, protocol closure walk, L8's
 * constants and budget ladder).
 *
 * Self-contained: no px_*, no v6_tape_*, no plane headers. The whole
 * kernel mutates through world_commit below — one gate, everything
 * auditable (the discipline the band kernel's 108 laws froze).
 */
#include "world_internal.h"

#include <stdarg.h>
#include <stdio.h>
#include <time.h>

/* ================= Law 8: constants + budget ladder ================= */

/* Every value anchored to a source (the 2026-12-25 excavation's
 * opened set, re-verified for the world route doc):
 *   70 / 100 / 70 ms   Card, Moran & Newell, "The Model Human
 *                      Processor", in *The Psychology of
 *                      Human-Computer Interaction*, Lawrence Erlbaum
 *                      Associates / CRC Press, 1983 (Ch. 2) — the
 *                      cognitive / perceptual / motor cycle times.
 *   7000 ms            same source: WM decay half-life ~7 s.
 *   4 chunks           Cowan, "The magical number 4 in short-term
 *                      memory", Behavioral & Brain Sciences 24(1):
 *                      97-185, 2001 — the modern correction of
 *                      Miller's 7±2 (1956).
 *   10 bits/s          Zheng & Meister, "The unbearable slowness of
 *                      being", Neuron 113(2):192-204, 2025. */
const world_constants WORLD_CONSTANTS = {
    70, 100, 70, 7000, 4, 10
};

world_lod world_budget_decide(double budget_ms, double cost_ms)
{
    if (budget_ms <= 0.0) return WORLD_LOD_STALE;
    if (cost_ms <= budget_ms)        return WORLD_LOD_FULL;
    if (cost_ms <= 2.0 * budget_ms)  return WORLD_LOD_REDUCED;
    if (cost_ms <= 4.0 * budget_ms)  return WORLD_LOD_SKELETAL;
    return WORLD_LOD_STALE;
}

/* ================= the display-only wall clock ====================== */

double world_wall_ms(void)
{
    struct timespec ts;
    if (timespec_get(&ts, TIME_UTC) != TIME_UTC) return 0.0;
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

/* ================= buffer + string helpers ========================== */

char *world_strdup(const char *s)
{
    size_t n;
    char *p;
    if (!s) return NULL;
    n = strlen(s) + 1;
    p = (char *)malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

void world_buf_reserve(world_buf *b, size_t extra)
{
    size_t ncap;
    char *np;
    if (b->n + extra + 1 <= b->cap) return;
    ncap = b->cap ? b->cap : 64;
    while (ncap < b->n + extra + 1) ncap *= 2;
    /* the temp-pointer realloc idiom (bugprone-suspicious-realloc-
     * usage): assigning realloc(b->p) straight back to b->p loses
     * the only live pointer when the growth fails. On OOM the
     * buffer REFUSES: the flag makes every later put a no-op and
     * the buffer's owner turns it into its own refusal — the dump
     * answers NULL, a frame is not committed, a compaction folds
     * nothing (L5's canonical serializer never truncates
     * silently; ADR-0122 replaced the process abort this arm used
     * to take: a read path's allocation failure killed the app). */
    np = (char *)realloc(b->p, ncap);
    if (!np) {
        b->oom = 1;
        return;
    }
    b->p = np;
    b->cap = ncap;
}

void world_buf_putc(world_buf *b, char c)
{
    if (b->oom) return;
    world_buf_reserve(b, 1);
    if (b->oom) return;            /* the growth was refused */
    b->p[b->n++] = c;
    b->p[b->n] = '\0';
}

void world_buf_puts(world_buf *b, const char *s)
{
    size_t len = s ? strlen(s) : 0;
    if (b->oom || !len) return;
    world_buf_reserve(b, len);
    if (b->oom) return;            /* the growth was refused */
    memcpy(b->p + b->n, s, len);
    b->n += len;
    b->p[b->n] = '\0';
}

void world_buf_printf(world_buf *b, const char *fmt, ...)
{
    va_list ap, ap2;
    int need;
    if (b->oom) return;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    need = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (need <= 0) { va_end(ap2); return; }
    world_buf_reserve(b, (size_t)need);
    if (b->oom) { va_end(ap2); return; }   /* the growth was refused */
    vsnprintf(b->p + b->n, (size_t)need + 1, fmt, ap2);
    b->n += (size_t)need;
    va_end(ap2);
}

void world_buf_free(world_buf *b)
{
    free(b->p);
    b->p = NULL;
    b->n = b->cap = 0;
    b->oom = 0;
}

/* ================= Law 2: the world proper =========================== */

/* NULL-safe: frees one record's owned strings (shared with
 * restore.c's rollback; the slot is the caller's to zero) */
void world_free_rec(world_rec *r)
{
    free((char *)r->pub.kind);
    free((char *)r->pub.payload);
    free((world_seq *)r->pub.just);
    free((char *)r->pub.meta.machine);
    free((char *)r->pub.meta.on);
    free((char *)r->pub.meta.from);
    free((char *)r->pub.meta.to);
}

world *world_open(const char *name)
{
    world *a = (world *)calloc(1, sizeof(*a));
    if (!a) return NULL;
    a->name = world_strdup(name ? name : "world");
    a->next_obj_id = 1;   /* K1 (ADR-0114): ids are 1.., never 0 —
                           * the first draft's mint started at 0 and
                           * the first object read as "absent"
                           * everywhere (id 0 IS the kernel's
                           * not-found) */
    return a;
}

void world_close(world *a)
{
    size_t i;
    if (!a) return;
    /* the derived layers' registries first (their structs are opaque
     * here; each file owns its own teardown) */
    world__close_present(a);
    world__close_semantics(a);     /* L5's semantics channel: the
                                     * change stream's scratch */

    world__close_behavior(a);
    world__close_protocol(a);
    world__close_settle(a);           /* K3: the derives (ADR-0114) */
    world__close_session(a);            /* K1/K2/K4: the turn, the epoch
                                      * snapshot, the vocabulary */
    for (i = 0; i < a->n - a->base; i++)
        world_free_rec(&a->entries[i]);
    free(a->entries);
    world_free_rec(&a->epoch);          /* the fold's marker (ADR-0100) */
    world_buf_free(&a->dump);
    free(a->cp_scratch);              /* the recorded-checkpoint text's
                                       * borrowed copy (ADR-0107) */
    free(a->name);
    free(a);
}

/* The single gate. Every kernel mutation funnels here. */
world_seq world_commit(world *a, const char *kind, const char *payload_json,
                     const world_seq *just, int njust, world_actor who,
                     const world_meta *meta)
{
    const char *machine = NULL, *on = NULL, *from = NULL, *to = NULL;
    if (meta) {
        machine = meta->machine; on = meta->on;
        from = meta->from; to = meta->to;
    }
    return world__commit(a, kind, payload_json, just, njust, who,
                        machine, on, from, to);
}

world_seq world__commit(world *a, const char *kind, const char *payload_json,
                      const world_seq *just, int njust, world_actor who,
                      const char *machine, const char *on,
                      const char *from, const char *to)
{
    world_rec *r;
    int i;

    if (!a || !kind) return 0;
    if (njust < 0) njust = 0;
    /* the ledger's text invariants (ADR-0103): a kind is one line
     * without the field separator, a payload is one line, and the
     * epoch's kind is reserved to the epoch. The canonical dump IS
     * the persistence format — an entry whose dump line could not
     * be re-parsed (or would masquerade as the fold marker) is a
     * silent hole in the medium, refused at the gate, loudly. The
     * kernel's own writers never emit these (the serializer escapes
     * '\n'; no committer uses '|' or the reserved kind). */
    if (strchr(kind, '|') || strchr(kind, '\n')) return 0;
    if (strcmp(kind, "world.epoch") == 0) return 0;
    if (payload_json && strchr(payload_json, '\n')) return 0;
    /* justifications are backward-only: an act may cite only what is
     * already visible history (the causality law; also keeps every
     * why-chain inside the visible prefix by construction). */
    for (i = 0; i < njust; i++)
        if (just[i] < 1 || just[i] > (world_seq)a->cursor) return 0;

    /* a new act after undo truncates the unconfirmed tail: one
     * history, never two (the fork-preservation alternative is
     * rejected in the route doc's L2 table). Physical indices are
     * seq-space minus the fold's base (ADR-0100). */
    if (a->cursor < a->n) {
        world_seq s;
        for (s = (world_seq)a->cursor + 1; s <= (world_seq)a->n; s++)
            world_free_rec(&a->entries[s - 1 - a->base]);
        a->n = a->cursor;
    }

    if (a->n - a->base == a->cap) {
        size_t ncap = a->cap ? a->cap * 2 : 32;
        world_rec *ne = (world_rec *)realloc(a->entries,
                                           ncap * sizeof(*ne));
        if (!ne) return 0;
        a->entries = ne;
        a->cap = ncap;
    }

    r = &a->entries[a->n - a->base];
    memset(r, 0, sizeof(*r));
    r->pub.seq = (world_seq)a->n + 1;           /* == its tick (L1); the
                                                * widening happens before
                                                * the arithmetic, not after */
    r->pub.kind = world_strdup(kind);
    r->pub.payload = world_strdup(payload_json ? payload_json : "");
    r->pub.actor = who;
    r->pub.wall_ms = world_wall_ms();            /* display-only */
    if (njust > 0) {
        r->pub.just = (world_seq *)malloc((size_t)njust * sizeof(world_seq));
        if (r->pub.just)
            for (i = 0; i < njust; i++)
                ((world_seq *)r->pub.just)[i] = just[i];
    }
    r->pub.meta.machine = world_strdup(machine);
    r->pub.meta.on      = world_strdup(on);
    r->pub.meta.from    = world_strdup(from);
    r->pub.meta.to      = world_strdup(to);
    /* the record lands WHOLE or not at all (ADR-0122): a refused
     * copy — the kind, the payload, the justification array, or a
     * header field that was given and could not be kept — frees the
     * partial record and leaves the slot as the gate found it. The
     * first draft committed NULL kinds and silently dropped typed
     * headers under OOM; the fault battery named both. */
    if (!r->pub.kind || !r->pub.payload ||
        (njust > 0 && !r->pub.just) ||
        (machine && !r->pub.meta.machine) || (on && !r->pub.meta.on) ||
        (from && !r->pub.meta.from) || (to && !r->pub.meta.to)) {
        world_free_rec(r);
        memset(r, 0, sizeof(*r));
        return 0;
    }
    r->pub.njust = njust > 0 && r->pub.just ? njust : 0;

    a->n++;
    a->cursor++;
    return r->pub.seq;
}

world_tick world_now(const world *a)  { return a ? (world_tick)a->cursor : 0; }
world_seq  world_head(const world *a) { return a ? (world_seq)a->cursor : 0; }
size_t    world_len(const world *a)  { return a ? a->cursor : 0; }

const world_entry *world_at(const world *a, world_seq s)
{
    if (!a || s < 1 || s > (world_seq)a->cursor) return NULL;
    /* the folded prefix answers as one record: every act inside the
     * epoch IS the epoch's view (ADR-0100 — seqs stay stable, the
     * folded past is one atomic marker, never renumbered lies) */
    if (a->base > 0 && s <= (world_seq)a->base)
        return &a->epoch.pub;
    return &a->entries[s - 1 - a->base].pub;
}

void world_fold(const world *a, world_fold_fn fn, void *acc)
{
    size_t i;
    if (!a || !fn) return;
    if (a->base > 0) fn(acc, &a->epoch.pub);   /* the folded prefix
        * participates as ONE entry: state ≡ fold still holds, the
        * epoch is the checkpoint the caller archived (ADR-0100) */
    for (i = 0; i < a->cursor - a->base; i++)
        fn(acc, &a->entries[i].pub);
}

size_t world_why(const world *a, world_seq s, world_seq *chain, size_t max)
{
    size_t written = 0;
    if (!a || !chain || max == 0) return 0;
    while (s >= 1 && s <= (world_seq)a->cursor && written < max) {
        const world_entry *e = world_at(a, s);
        if (!e) break;
        chain[written++] = s;
        if (e->njust < 1) break;
        s = e->just[0];               /* follow the primary thread;
                                         * the epoch carries no just:
                                         * why-chains end at the fold,
                                         * honestly (ADR-0100) */
    }
    return written;
}

world_seq world_undo(world *a)
{
    /* the fold is the undo floor (ADR-0100's registered cost: the
     * folded past is one atomic record; compaction trades undo
     * depth for memory, and the trade is visible right here) */
    if (!a || a->cursor <= a->base) return 0;
    a->cursor--;
    return (world_seq)a->cursor;
}

world_seq world_redo(world *a)
{
    if (!a || a->cursor >= a->n) return 0;
    a->cursor++;
    return (world_seq)a->cursor;
}

bool world_can_undo(const world *a) { return a && a->cursor > a->base; }
bool world_can_redo(const world *a) { return a && a->cursor < a->n; }

const char *world_dump(world *a)
{
    size_t i;
    if (!a) return NULL;
    a->dump.n = 0;
    a->dump.oom = 0;
    if (a->dump.p) a->dump.p[0] = '\0';
    /* the epoch line (ADR-0100): one record for the whole folded
     * prefix, claiming the range's last seq — the dump stays one
     * line per visible RECORD, and the folded past is not lied
     * about: it is one marker, not N phantom lines */
    if (a->base > 0) {
        const world_entry *e = &a->epoch.pub;
        world_buf_printf(&a->dump, "%lld|%lld|%s|%s|just=[]|%s\n",
                        (long long)a->base, (long long)a->base,
                        e->actor == WORLD_HUMAN ? "human" : "machine",
                        e->kind, e->payload);
    }
    for (i = 0; i < a->cursor - a->base; i++) {
        const world_entry *e = &a->entries[i].pub;
        int j;
        world_buf_printf(&a->dump, "%lld|%lld|%s|%s|just=[",
                        (long long)e->seq, (long long)e->seq,
                        e->actor == WORLD_HUMAN ? "human" : "machine",
                        e->kind);
        for (j = 0; j < e->njust; j++)
            world_buf_printf(&a->dump, "%s%lld", j ? "," : "",
                            (long long)e->just[j]);
        world_buf_printf(&a->dump, "]|%s\n", e->payload);
    }
    /* a refused growth answers NULL: never a partial canonical text
     * (the dump IS the persistence format — a truncated archive
     * would be a silent hole in the medium) */
    if (a->dump.oom) return NULL;
    if (!a->dump.p) world_buf_puts(&a->dump, "");
    return a->dump.p ? a->dump.p : "";
}

/* ================= the derived laws' shared folds =================== */

world_seq world__machine_last(const world *a, const char *name)
{
    world_seq s;
    if (!a || !name) return 0;
    for (s = (world_seq)a->cursor; s > (world_seq)a->base; s--) {
        const world_entry *e = &a->entries[s - 1 - a->base].pub;
        if (e->meta.machine && strcmp(e->meta.machine, name) == 0)
            return s;
    }
    return 0;
}

const char *world__machine_state(const world *a, const char *name,
                                const char *initial_state)
{
    size_t i;
    if (!a || !name) return initial_state;
    for (i = a->cursor; i > a->base; i--) {
        const world_entry *e = &a->entries[i - 1 - a->base].pub;
        if (e->meta.machine && strcmp(e->meta.machine, name) == 0)
            return e->meta.to ? e->meta.to : initial_state;
    }
    return initial_state;
}

bool world__protocol_closed(const world *a, world_seq open_seq)
{
    world_seq s, start;
    if (!a) return false;
    /* closures are live records: a fold never hides a closure that
     * happened (the epoch cannot close a promise), so the scan starts
     * at the first live seq — also the defensive bound: an open_seq
     * inside the epoch must not index before the live array */
    start = open_seq + 1;
    if (start < (world_seq)a->base + 1) start = (world_seq)a->base + 1;
    for (s = start; s <= (world_seq)a->cursor; s++) {
        const world_entry *e = &a->entries[s - 1 - a->base].pub;
        if (e->njust >= 1 && e->just[0] == open_seq &&
            (strcmp(e->kind, "protocol.complete") == 0 ||
             strcmp(e->kind, "protocol.cancel") == 0))
            return true;
    }
    return false;
}

/* ================= law 2, memory: compaction (ADR-0100) ========== */

/* The FNV-1a the kernel already uses for signatures, over the
 * archive text — the caller can verify the handoff against it. */
static unsigned long long fnv_text(const char *s)
{
    unsigned long long h = 1469598103934665603ULL;
    for (; s && *s; s++) {
        h ^= (unsigned char)*s;
        h *= 1099511628211ULL;
    }
    return h;
}

world_seq world_compact(world *a, size_t keep,
                      const char *checkpoint_json, char **archive_out)
{
    world_seq floor;
    size_t old_base, i, nfolded_phys;
    world_buf seg, pb;
    world__wobj *snap = NULL;
    size_t nsnap = 0;
    char *kind = NULL;
    unsigned long long fnv;

    if (archive_out) *archive_out = NULL;
    if (!a) return -1;
    /* compaction touches only the CONFIRMED present: an undone tail
     * is the caller's live decision, not the kernel's to fold (the
     * band's precondition, kept: "compaction may not cut 'now'") */
    if (a->cursor != a->n) return -1;
    if (a->n <= keep) return 0;  /* window not full: zero folded,
        * idempotent (the band's 9e shape) */
    floor = (world_seq)a->n - (world_seq)keep;
    old_base = a->base;
    /* a window that folds nothing new (floor at or below the old
     * base) is a no-op, not an empty-segment epoch rewrite */
    if (floor <= (world_seq)old_base) return 0;

    /* the live-machinery guards — world's own safety the band did not
     * need (its machines did not fold state from the band; world's
     * machine state and protocol openness ARE folds, so folding the
     * wrong prefix would silently reset them) */
    if (!world__machines_foldable(a, floor)) return -1;
    if (!world__protocols_foldable(a, floor)) return -1;
    if (!world__turns_foldable(a, floor)) return -1;   /* ADR-0119: a
                                    * gesture in flight holds its base */

    /* 1. the audit handoff FIRST: the newly folded segment's
     * canonical dump, built before anything is freed. The kernel
     * never silently destroys audit data — the caller receives the
     * text (or explicitly declines it; the fnv still records what
     * left the ledger either way). */
    memset(&seg, 0, sizeof(seg));
    for (i = old_base + 1; i <= (size_t)floor; i++) {
        const world_entry *e = &a->entries[i - 1 - old_base].pub;
        int j;
        world_buf_printf(&seg, "%lld|%lld|%s|%s|just=[",
                        (long long)e->seq, (long long)e->seq,
                        e->actor == WORLD_HUMAN ? "human" : "machine",
                        e->kind);
        for (j = 0; j < e->njust; j++)
            world_buf_printf(&seg, "%s%lld", j ? "," : "",
                            (long long)e->just[j]);
        world_buf_printf(&seg, "]|%s\n", e->payload);
    }
    /* a refused segment is a refused compaction: the fnv would vouch
     * for a text the caller never receives whole, and nothing below
     * may free a record until the audit handoff is intact
     * (ADR-0122: a refusal is total) */
    if (seg.oom) { world_buf_free(&seg); return -1; }
    fnv = fnv_text(seg.p ? seg.p : "");

    /* 2a. the epoch's IN-MEMORY world snapshot (ADR-0114, K1): the
     * fold's cost stays O(live window) — the world snapshot rides the
     * marker the way the checkpoint does. Computed while every input
     * is alive and BEFORE anything is touched; a refused snapshot is
     * a refused compaction (an epoch without its snapshot would make
     * the folded prefix unanswerable — the first draft went on
     * without it). */
    if (world__snapshot(a, floor, &snap, &nsnap) != 0) {
        world_buf_free(&seg);
        return -1;
    }

    /* 2b. the marker: ONE record for the whole folded prefix, its
     * pieces built before the old marker is freed. No renumbering
     * anywhere (L1: an entry's identity IS its instant — compaction
     * must not forge identities), no dangling cut-pointer (the
     * band's just=(cut,) pointed into the folded past; world's
     * why-chains end at the epoch, honestly). Re-compaction merges
     * into the same single marker; the payload counts the segments
     * (the caller stitches the per-call archives in order to
     * assemble the whole folded history). The caller's checkpoint
     * rides the marker — the band's snapshot lesson (ADR-0051's
     * §4b): without it, folding would silently change what a
     * state-fold computes. */
    kind = world_strdup("world.epoch");
    memset(&pb, 0, sizeof(pb));
    world_buf_printf(&pb,
                    "{\"folded\":%lld,\"segments\":%zu,"
                    "\"fnv\":\"%016llx\",\"checkpoint\":",
                    (long long)floor, a->nsegments + 1, fnv);
    world_buf_puts(&pb, (checkpoint_json && *checkpoint_json)
                         ? checkpoint_json : "null");
    world_buf_putc(&pb, '}');
    if (!kind || pb.oom) {
        free(kind);
        world_buf_free(&pb);
        for (i = 0; i < nsnap; i++) world__wobj_free(&snap[i]);
        free(snap);
        world_buf_free(&seg);
        return -1;
    }

    /* 2c. install — from here on every step succeeds */
    world_free_rec(&a->epoch);
    memset(&a->epoch, 0, sizeof(a->epoch));
    a->nsegments++;
    a->epoch.pub.seq = floor;
    a->epoch.pub.kind = kind;
    a->epoch.pub.payload = pb.p;    /* ownership transfers */
    a->epoch.pub.actor = WORLD_MACHINE;
    for (i = 0; i < a->n_world_epoch; i++)
        world__wobj_free(&a->world_epoch[i]);
    free(a->world_epoch);
    a->world_epoch = snap;
    a->n_world_epoch = nsnap;

    /* 3. free the folded records' strings, move the live window to
     * the front, re-base. memmove, not memcpy: the regions are
     * adjacent inside one allocation. */
    nfolded_phys = (size_t)floor - old_base;
    for (i = 0; i < nfolded_phys; i++)
        world_free_rec(&a->entries[i]);
    memmove(a->entries, &a->entries[nfolded_phys],
            (size_t)keep * sizeof(world_rec));
    a->base = (size_t)floor;
    /* best-effort shrink: the saving is the freed strings; the
     * slots are gravy (a failed shrink keeps the larger array —
     * harmless, capacity is physical) */
    if (keep > 0 && keep < a->cap) {
        world_rec *ne = (world_rec *)realloc(a->entries,
                                           keep * sizeof(*ne));
        if (ne) { a->entries = ne; a->cap = keep; }
    }

    /* 4. hand off (or free) the archive */
    if (archive_out && seg.p) {
        *archive_out = seg.p;      /* caller owns, plain free() */
    } else {
        world_buf_free(&seg);
    }
    return floor;
}

world_seq world_floor(const world *a)
{
    return a ? (world_seq)a->base : 0;
}

/* ============ law 2, memory: the certified checkpoint (ADR-0107) ==
 *
 * A4's honest gap (the limitations ledger): the kernel certified
 * the archive's FNV, never the checkpoint's correctness — an app
 * that wrote a wrong checkpoint had a wrong state with a perfect
 * audit trail of its wrongness. The kernel cannot know an app's
 * state domain, but it knows ITS OWN folds exactly: every
 * registered interactor's current state (world__machine_state), every
 * registered protocol's open/closed answer with its promise's
 * identity (open_seq). THAT digest the kernel can certify, because
 * it is a pure function of the visible ledger and the registry —
 * and the compaction guards (ADR-0100/0104) keep every input
 * fold-invariant: the digest computed before the fold equals the
 * digest recomputed after it. The certification is therefore the
 * compaction law CHECKED, not trusted. */

typedef struct { const char *name; const char *state; } cprow;
typedef struct { const char *name; world_seq open; bool is_open; } cpprow;

static int cprow_cmp(const void *pa, const void *pb)
{
    return strcmp(((const cprow *)pa)->name, ((const cprow *)pb)->name);
}

static int cpprow_cmp(const void *pa, const void *pb)
{
    const cpprow *a = (const cpprow *)pa, *b = (const cpprow *)pb;
    int c = strcmp(a->name, b->name);
    if (c) return c;
    return a->open < b->open ? -1 : (a->open > b->open ? 1 : 0);
}

char *world_checkpoint(const world *a)
{
    cprow *mach = NULL;
    cpprow *prot = NULL;
    size_t nmach = 0, nprot = 0, i, ninter, nproto;
    world_buf out;

    if (!a) return NULL;
    memset(&out, 0, sizeof(out));

    /* the digest is registry-scoped BY DESIGN: the registry is the
     * machinery the guards protect, so its folds are the folds the
     * fold preserves. Unregistered meta folds into the epoch and is
     * gone honestly (ADR-0100's stance) — the digest does not claim
     * what no guard keeps true. */
    ninter = world__interactor_count(a);
    if (ninter > 0) {
        mach = (cprow *)calloc(ninter, sizeof(*mach));
        if (!mach) return NULL;
        for (i = 0; i < ninter; i++) {
            mach[nmach].name = world__interactor_name(a, i);
            mach[nmach].state = world__interactor_state(a, i);
            if (mach[nmach].name && mach[nmach].state) nmach++;
        }
        if (nmach > 1) qsort(mach, nmach, sizeof(*mach), cprow_cmp);
    }
    nproto = world__protocol_count(a);
    if (nproto > 0) {
        prot = (cpprow *)calloc(nproto, sizeof(*prot));
        if (!prot) { free(mach); return NULL; }
        for (i = 0; i < nproto; i++) {
            const world_protocol *p = a->protocols[i];
            if (!p) continue;
            /* name through the registry walk; identity and openness
             * through the handle's own accessors — the struct stays
             * private to protocol.c, the digest claims exactly the
             * PUBLIC answers */
            prot[nprot].name = world__protocol_name(a, i);
            if (!prot[nprot].name) continue;
            prot[nprot].open = world__protocol_open_seq(p);
            prot[nprot].is_open = world_protocol_is_open(p);
            nprot++;
        }
        if (nprot > 1) qsort(prot, nprot, sizeof(*prot), cpprow_cmp);
    }

    /* canonical form: sorted keys (the digest is a function of the
     * STATE, not of registration order), no base field (restore
     * rebuilds the pure form — the digest must not see the fold). */
    world_buf_printf(&out, "{\"cursor\":%lld,\"machines\":{",
                    (long long)a->cursor);
    for (i = 0; i < nmach; i++)
        world_buf_printf(&out, "%s\"%s\":\"%s\"",
                        i ? "," : "", mach[i].name, mach[i].state);
    world_buf_puts(&out, "},\"protocols\":[");
    for (i = 0; i < nprot; i++)
        world_buf_printf(&out, "%s[\"%s\",%lld,\"%s\"]",
                        i ? "," : "", prot[i].name,
                        (long long)prot[i].open,
                        prot[i].is_open ? "open" : "closed");
    world_buf_puts(&out, "]}");
    free(mach);
    free(prot);
    return out.p;    /* caller owns, plain free() */
}

const char *world_checkpoint_recorded(const world *a)
{
    const char *cp;
    size_t len;
    if (!a || a->base == 0 || !a->epoch.pub.payload) return NULL;
    /* the marker's payload is prefix + checkpoint + '}' — the LAST
     * "checkpoint": is the marker's own (a caller's text may embed
     * the same key; the kernel's terminator wins). */
    cp = NULL;
    {
        const char *scan = a->epoch.pub.payload, *hit = NULL;
        const char *needle = "\"checkpoint\":";
        while ((scan = strstr(scan, needle)) != NULL) {
            hit = scan;
            scan += strlen(needle);
        }
        if (!hit) return NULL;
        cp = hit + strlen(needle);
    }
    len = strlen(cp);
    if (len == 0 || cp[len - 1] != '}') return NULL;
    /* strip the marker's own closing brace; "null" (the declined
     * checkpoint) answers NULL — no kernel claim was recorded. */
    if (len == 5 && strncmp(cp, "null}", 5) == 0) return NULL;
    /* copy without the trailing '}' into a kernel-owned scratch:
     * the borrowed contract wants a stable pointer, and stripping
     * in place would corrupt the marker. The digest text is short
     * (bounded by the registries); a fresh strdup per call is the
     * honest price of never mutating the ledger's record. */
    {
        char *txt = (char *)malloc(len);   /* len-1 chars + NUL */
        if (!txt) return NULL;
        memcpy(txt, cp, len - 1);
        txt[len - 1] = '\0';
        /* stash on the session so the pointer stays valid until the
         * next call (the borrowed-pointer discipline of world_dump).
         * The const face with an explicitly-cached interior is the
         * kernel's established pattern (behavior.c's purity cache
         * mutates the same way); the cast is the whole surface of
         * the exception, visible right here. */
        free(((world *)a)->cp_scratch);
        ((world *)a)->cp_scratch = txt;
        return txt;
    }
}

bool world_checkpoint_certified(const world *a)
{
    const char *recorded = world_checkpoint_recorded(a);
    char *got;
    bool eq;
    if (!recorded) return false;
    got = world_checkpoint(a);
    if (!got) return false;
    eq = strcmp(recorded, got) == 0;
    free(got);
    return eq;
}

world_seq world_compact_k(world *a, size_t keep, char **archive_out)
{
    char *cp;
    world_seq r;
    if (archive_out) *archive_out = NULL;
    if (!a) return -1;
    /* the digest is computed on the PRE-fold state and recorded by
     * the marker; the certification law (recompute == record) then
     * holds because the guards keep every digest input invariant
     * across the fold — the compaction law, checked not trusted. */
    cp = world_checkpoint(a);
    if (!cp) return -1;
    r = world_compact(a, keep, cp, archive_out);
    free(cp);
    return r;
}
