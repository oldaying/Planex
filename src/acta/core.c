/*
 * core.c — the Acta kernel's core (ADR-0097): laws L1 (tick), L2
 * (the ledger, cursor, fold), and the shared machinery (buffer,
 * single gate, machine-state fold, protocol closure walk, L8's
 * constants and budget ladder).
 *
 * Self-contained: no px_*, no v6_tape_*, no plane headers. The whole
 * kernel mutates through acta_commit below — one gate, everything
 * auditable (the discipline the band kernel's 108 laws froze).
 */
#include "acta_internal.h"

#include <stdarg.h>
#include <stdio.h>
#include <time.h>

/* ================= Law 8: constants + budget ladder ================= */

/* Every value anchored to a source (the 2026-12-25 excavation's
 * opened set, re-verified for the Acta route doc):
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
const acta_constants ACTA_CONSTANTS = {
    70, 100, 70, 7000, 4, 10
};

acta_lod acta_budget_decide(double budget_ms, double cost_ms)
{
    if (budget_ms <= 0.0) return ACTA_LOD_STALE;
    if (cost_ms <= budget_ms)        return ACTA_LOD_FULL;
    if (cost_ms <= 2.0 * budget_ms)  return ACTA_LOD_REDUCED;
    if (cost_ms <= 4.0 * budget_ms)  return ACTA_LOD_SKELETAL;
    return ACTA_LOD_STALE;
}

/* ================= the display-only wall clock ====================== */

double acta_wall_ms(void)
{
    struct timespec ts;
    if (timespec_get(&ts, TIME_UTC) != TIME_UTC) return 0.0;
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

/* ================= buffer + string helpers ========================== */

char *acta_strdup(const char *s)
{
    size_t n;
    char *p;
    if (!s) return NULL;
    n = strlen(s) + 1;
    p = (char *)malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

void acta_buf_reserve(acta_buf *b, size_t extra)
{
    size_t ncap;
    char *np;
    if (b->n + extra + 1 <= b->cap) return;
    ncap = b->cap ? b->cap : 64;
    while (ncap < b->n + extra + 1) ncap *= 2;
    /* the temp-pointer realloc idiom (bugprone-suspicious-realloc-
     * usage): assigning realloc(b->p) straight back to b->p loses
     * the only live pointer when the growth fails. On OOM the
     * serializer's scratch cannot grow and the next putc would
     * write past the old cap — a loud, documented abort is the
     * honest price (L5's canonical serializer never truncates
     * silently). */
    np = (char *)realloc(b->p, ncap);
    if (!np) {
        fprintf(stderr, "acta: out of memory (buffer growth to %zu bytes)\n",
                ncap);
        abort();
    }
    b->p = np;
    b->cap = ncap;
}

void acta_buf_putc(acta_buf *b, char c)
{
    acta_buf_reserve(b, 1);
    b->p[b->n++] = c;
    b->p[b->n] = '\0';
}

void acta_buf_puts(acta_buf *b, const char *s)
{
    size_t len = s ? strlen(s) : 0;
    if (!len) return;
    acta_buf_reserve(b, len);
    memcpy(b->p + b->n, s, len);
    b->n += len;
    b->p[b->n] = '\0';
}

void acta_buf_printf(acta_buf *b, const char *fmt, ...)
{
    va_list ap, ap2;
    int need;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    need = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (need <= 0) { va_end(ap2); return; }
    acta_buf_reserve(b, (size_t)need);
    vsnprintf(b->p + b->n, (size_t)need + 1, fmt, ap2);
    b->n += (size_t)need;
    va_end(ap2);
}

void acta_buf_free(acta_buf *b)
{
    free(b->p);
    b->p = NULL;
    b->n = b->cap = 0;
}

/* ================= Law 2: the acta proper =========================== */

/* NULL-safe: frees one record's owned strings (shared with
 * restore.c's rollback; the slot is the caller's to zero) */
void acta_free_rec(acta_rec *r)
{
    free((char *)r->pub.kind);
    free((char *)r->pub.payload);
    free((acta_seq *)r->pub.just);
    free((char *)r->pub.meta.machine);
    free((char *)r->pub.meta.on);
    free((char *)r->pub.meta.from);
    free((char *)r->pub.meta.to);
}

acta *acta_open(const char *name)
{
    acta *a = (acta *)calloc(1, sizeof(*a));
    if (!a) return NULL;
    a->name = acta_strdup(name ? name : "acta");
    a->next_obj_id = 1;   /* K1 (ADR-0114): ids are 1.., never 0 —
                           * the first draft's mint started at 0 and
                           * the first object read as "absent"
                           * everywhere (id 0 IS the kernel's
                           * not-found) */
    return a;
}

void acta_close(acta *a)
{
    size_t i;
    if (!a) return;
    /* the derived layers' registries first (their structs are opaque
     * here; each file owns its own teardown) */
    acta__close_present(a);
    acta__close_behavior(a);
    acta__close_protocol(a);
    acta__close_settle(a);           /* K3: the derives (ADR-0114) */
    acta__close_world(a);            /* K1/K2/K4: the turn, the epoch
                                      * snapshot, the vocabulary */
    for (i = 0; i < a->n - a->base; i++)
        acta_free_rec(&a->entries[i]);
    free(a->entries);
    acta_free_rec(&a->epoch);          /* the fold's marker (ADR-0100) */
    acta_buf_free(&a->dump);
    free(a->cp_scratch);              /* the recorded-checkpoint text's
                                       * borrowed copy (ADR-0107) */
    free(a->name);
    free(a);
}

/* The single gate. Every kernel mutation funnels here. */
acta_seq acta_commit(acta *a, const char *kind, const char *payload_json,
                     const acta_seq *just, int njust, acta_actor who,
                     const acta_meta *meta)
{
    const char *machine = NULL, *on = NULL, *from = NULL, *to = NULL;
    if (meta) {
        machine = meta->machine; on = meta->on;
        from = meta->from; to = meta->to;
    }
    return acta__commit(a, kind, payload_json, just, njust, who,
                        machine, on, from, to);
}

acta_seq acta__commit(acta *a, const char *kind, const char *payload_json,
                      const acta_seq *just, int njust, acta_actor who,
                      const char *machine, const char *on,
                      const char *from, const char *to)
{
    acta_rec *r;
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
    if (strcmp(kind, "acta.compact") == 0) return 0;
    if (payload_json && strchr(payload_json, '\n')) return 0;
    /* justifications are backward-only: an act may cite only what is
     * already visible history (the causality law; also keeps every
     * why-chain inside the visible prefix by construction). */
    for (i = 0; i < njust; i++)
        if (just[i] < 1 || just[i] > (acta_seq)a->cursor) return 0;

    /* a new act after undo truncates the unconfirmed tail: one
     * history, never two (the fork-preservation alternative is
     * rejected in the route doc's L2 table). Physical indices are
     * seq-space minus the fold's base (ADR-0100). */
    if (a->cursor < a->n) {
        acta_seq s;
        for (s = (acta_seq)a->cursor + 1; s <= (acta_seq)a->n; s++)
            acta_free_rec(&a->entries[s - 1 - a->base]);
        a->n = a->cursor;
    }

    if (a->n - a->base == a->cap) {
        size_t ncap = a->cap ? a->cap * 2 : 32;
        acta_rec *ne = (acta_rec *)realloc(a->entries,
                                           ncap * sizeof(*ne));
        if (!ne) return 0;
        a->entries = ne;
        a->cap = ncap;
    }

    r = &a->entries[a->n - a->base];
    memset(r, 0, sizeof(*r));
    r->pub.seq = (acta_seq)a->n + 1;           /* == its tick (L1); the
                                                * widening happens before
                                                * the arithmetic, not after */
    r->pub.kind = acta_strdup(kind);
    r->pub.payload = acta_strdup(payload_json ? payload_json : "");
    r->pub.actor = who;
    r->pub.wall_ms = acta_wall_ms();            /* display-only */
    if (njust > 0) {
        r->pub.just = (acta_seq *)malloc((size_t)njust * sizeof(acta_seq));
        if (!r->pub.just) return 0;
        for (i = 0; i < njust; i++)
            ((acta_seq *)r->pub.just)[i] = just[i];
        r->pub.njust = njust;
    }
    r->pub.meta.machine = acta_strdup(machine);
    r->pub.meta.on      = acta_strdup(on);
    r->pub.meta.from    = acta_strdup(from);
    r->pub.meta.to      = acta_strdup(to);

    a->n++;
    a->cursor++;
    return r->pub.seq;
}

acta_tick acta_now(const acta *a)  { return a ? (acta_tick)a->cursor : 0; }
acta_seq  acta_head(const acta *a) { return a ? (acta_seq)a->cursor : 0; }
size_t    acta_len(const acta *a)  { return a ? a->cursor : 0; }

const acta_entry *acta_at(const acta *a, acta_seq s)
{
    if (!a || s < 1 || s > (acta_seq)a->cursor) return NULL;
    /* the folded prefix answers as one record: every act inside the
     * epoch IS the epoch's view (ADR-0100 — seqs stay stable, the
     * folded past is one atomic marker, never renumbered lies) */
    if (a->base > 0 && s <= (acta_seq)a->base)
        return &a->epoch.pub;
    return &a->entries[s - 1 - a->base].pub;
}

void acta_fold(const acta *a, acta_fold_fn fn, void *acc)
{
    size_t i;
    if (!a || !fn) return;
    if (a->base > 0) fn(acc, &a->epoch.pub);   /* the folded prefix
        * participates as ONE entry: state ≡ fold still holds, the
        * epoch is the checkpoint the caller archived (ADR-0100) */
    for (i = 0; i < a->cursor - a->base; i++)
        fn(acc, &a->entries[i].pub);
}

size_t acta_why(const acta *a, acta_seq s, acta_seq *chain, size_t max)
{
    size_t written = 0;
    if (!a || !chain || max == 0) return 0;
    while (s >= 1 && s <= (acta_seq)a->cursor && written < max) {
        const acta_entry *e = acta_at(a, s);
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

acta_seq acta_undo(acta *a)
{
    /* the fold is the undo floor (ADR-0100's registered cost: the
     * folded past is one atomic record; compaction trades undo
     * depth for memory, and the trade is visible right here) */
    if (!a || a->cursor <= a->base) return 0;
    a->cursor--;
    return (acta_seq)a->cursor;
}

acta_seq acta_redo(acta *a)
{
    if (!a || a->cursor >= a->n) return 0;
    a->cursor++;
    return (acta_seq)a->cursor;
}

bool acta_can_undo(const acta *a) { return a && a->cursor > a->base; }
bool acta_can_redo(const acta *a) { return a && a->cursor < a->n; }

const char *acta_dump(acta *a)
{
    size_t i;
    if (!a) return NULL;
    a->dump.n = 0;
    if (a->dump.p) a->dump.p[0] = '\0';
    /* the epoch line (ADR-0100): one record for the whole folded
     * prefix, claiming the range's last seq — the dump stays one
     * line per visible RECORD, and the folded past is not lied
     * about: it is one marker, not N phantom lines */
    if (a->base > 0) {
        const acta_entry *e = &a->epoch.pub;
        acta_buf_printf(&a->dump, "%lld|%lld|%s|%s|just=[]|%s\n",
                        (long long)a->base, (long long)a->base,
                        e->actor == ACTA_HUMAN ? "human" : "machine",
                        e->kind, e->payload);
    }
    for (i = 0; i < a->cursor - a->base; i++) {
        const acta_entry *e = &a->entries[i].pub;
        int j;
        acta_buf_printf(&a->dump, "%lld|%lld|%s|%s|just=[",
                        (long long)e->seq, (long long)e->seq,
                        e->actor == ACTA_HUMAN ? "human" : "machine",
                        e->kind);
        for (j = 0; j < e->njust; j++)
            acta_buf_printf(&a->dump, "%s%lld", j ? "," : "",
                            (long long)e->just[j]);
        acta_buf_printf(&a->dump, "]|%s\n", e->payload);
    }
    if (!a->dump.p) acta_buf_puts(&a->dump, "");
    return a->dump.p ? a->dump.p : "";
}

/* ================= the derived laws' shared folds =================== */

acta_seq acta__machine_last(const acta *a, const char *name)
{
    acta_seq s;
    if (!a || !name) return 0;
    for (s = (acta_seq)a->cursor; s > (acta_seq)a->base; s--) {
        const acta_entry *e = &a->entries[s - 1 - a->base].pub;
        if (e->meta.machine && strcmp(e->meta.machine, name) == 0)
            return s;
    }
    return 0;
}

const char *acta__machine_state(const acta *a, const char *name,
                                const char *initial_state)
{
    size_t i;
    if (!a || !name) return initial_state;
    for (i = a->cursor; i > a->base; i--) {
        const acta_entry *e = &a->entries[i - 1 - a->base].pub;
        if (e->meta.machine && strcmp(e->meta.machine, name) == 0)
            return e->meta.to ? e->meta.to : initial_state;
    }
    return initial_state;
}

bool acta__protocol_closed(const acta *a, acta_seq open_seq)
{
    acta_seq s, start;
    if (!a) return false;
    /* closures are live records: a fold never hides a closure that
     * happened (the epoch cannot close a promise), so the scan starts
     * at the first live seq — also the defensive bound: an open_seq
     * inside the epoch must not index before the live array */
    start = open_seq + 1;
    if (start < (acta_seq)a->base + 1) start = (acta_seq)a->base + 1;
    for (s = start; s <= (acta_seq)a->cursor; s++) {
        const acta_entry *e = &a->entries[s - 1 - a->base].pub;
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

acta_seq acta_compact(acta *a, size_t keep,
                      const char *checkpoint_json, char **archive_out)
{
    acta_seq floor;
    size_t old_base, i, nfolded_phys;
    acta_buf seg, pb;
    unsigned long long fnv;

    if (archive_out) *archive_out = NULL;
    if (!a) return -1;
    /* compaction touches only the CONFIRMED present: an undone tail
     * is the caller's live decision, not the kernel's to fold (the
     * band's precondition, kept: "compaction may not cut 'now'") */
    if (a->cursor != a->n) return -1;
    if (a->n <= keep) return 0;  /* window not full: zero folded,
        * idempotent (the band's 9e shape) */
    floor = (acta_seq)a->n - (acta_seq)keep;
    old_base = a->base;
    /* a window that folds nothing new (floor at or below the old
     * base) is a no-op, not an empty-segment epoch rewrite */
    if (floor <= (acta_seq)old_base) return 0;

    /* the live-machinery guards — Acta's own safety the band did not
     * need (its machines did not fold state from the band; Acta's
     * machine state and protocol openness ARE folds, so folding the
     * wrong prefix would silently reset them) */
    if (!acta__machines_foldable(a, floor)) return -1;
    if (!acta__protocols_foldable(a, floor)) return -1;

    /* 1. the audit handoff FIRST: the newly folded segment's
     * canonical dump, built before anything is freed. The kernel
     * never silently destroys audit data — the caller receives the
     * text (or explicitly declines it; the fnv still records what
     * left the ledger either way). */
    memset(&seg, 0, sizeof(seg));
    for (i = old_base + 1; i <= (size_t)floor; i++) {
        const acta_entry *e = &a->entries[i - 1 - old_base].pub;
        int j;
        acta_buf_printf(&seg, "%lld|%lld|%s|%s|just=[",
                        (long long)e->seq, (long long)e->seq,
                        e->actor == ACTA_HUMAN ? "human" : "machine",
                        e->kind);
        for (j = 0; j < e->njust; j++)
            acta_buf_printf(&seg, "%s%lld", j ? "," : "",
                            (long long)e->just[j]);
        acta_buf_printf(&seg, "]|%s\n", e->payload);
    }
    fnv = fnv_text(seg.p ? seg.p : "");

    /* 2. the epoch marker: ONE record for the whole folded prefix.
     * No renumbering anywhere (L1: an entry's identity IS its
     * instant — compaction must not forge identities), no dangling
     * cut-pointer (the band's just=(cut,) pointed into the folded
     * past; Acta's why-chains end at the epoch, honestly). */
    acta_free_rec(&a->epoch);
    memset(&a->epoch, 0, sizeof(a->epoch));
    /* re-compaction merges into the same single marker; the payload
     * counts the segments (the caller stitches the per-call
     * archives in order to assemble the whole folded history).
     * The caller's checkpoint rides the marker — the band's
     * snapshot lesson (ADR-0051's §4b): without it, folding would
     * silently change what a state-fold computes. */
    a->nsegments++;
    a->epoch.pub.seq = floor;
    a->epoch.pub.kind = acta_strdup("acta.compact");
    memset(&pb, 0, sizeof(pb));
    acta_buf_printf(&pb,
                    "{\"folded\":%lld,\"segments\":%zu,"
                    "\"fnv\":\"%016llx\",\"checkpoint\":",
                    (long long)floor, a->nsegments, fnv);
    acta_buf_puts(&pb, (checkpoint_json && *checkpoint_json)
                         ? checkpoint_json : "null");
    acta_buf_putc(&pb, '}');
    a->epoch.pub.payload = pb.p;    /* ownership transfers */
    a->epoch.pub.actor = ACTA_MACHINE;

    /* 2b. hand the epoch the world IN MEMORY (ADR-0114, K1): the
     * fold's cost stays O(live window) — the world snapshot rides
     * the marker the way the checkpoint does; the archive still
     * holds every entry as text. Computed while the folded records
     * are still alive (step 3 frees them). */
    {
        acta__wobj *snap = NULL;
        size_t nsnap = 0;
        if (acta__world_snapshot(a, floor, &snap, &nsnap) == 0) {
            for (i = 0; i < a->n_world_epoch; i++)
                acta__wobj_free(&a->world_epoch[i]);
            free(a->world_epoch);
            a->world_epoch = snap;
            a->n_world_epoch = nsnap;
        }
    }

    /* 3. free the folded records' strings, move the live window to
     * the front, re-base. memmove, not memcpy: the regions are
     * adjacent inside one allocation. */
    nfolded_phys = (size_t)floor - old_base;
    for (i = 0; i < nfolded_phys; i++)
        acta_free_rec(&a->entries[i]);
    memmove(a->entries, &a->entries[nfolded_phys],
            (size_t)keep * sizeof(acta_rec));
    a->base = (size_t)floor;
    /* best-effort shrink: the saving is the freed strings; the
     * slots are gravy (a failed shrink keeps the larger array —
     * harmless, capacity is physical) */
    if (keep > 0 && keep < a->cap) {
        acta_rec *ne = (acta_rec *)realloc(a->entries,
                                           keep * sizeof(*ne));
        if (ne) { a->entries = ne; a->cap = keep; }
    }

    /* 4. hand off (or free) the archive */
    if (archive_out && seg.p) {
        *archive_out = seg.p;      /* caller owns, plain free() */
    } else {
        acta_buf_free(&seg);
    }
    return floor;
}

acta_seq acta_floor(const acta *a)
{
    return a ? (acta_seq)a->base : 0;
}

/* ============ law 2, memory: the certified checkpoint (ADR-0107) ==
 *
 * A4's honest gap (the limitations ledger): the kernel certified
 * the archive's FNV, never the checkpoint's correctness — an app
 * that wrote a wrong checkpoint had a wrong state with a perfect
 * audit trail of its wrongness. The kernel cannot know an app's
 * state domain, but it knows ITS OWN folds exactly: every
 * registered interactor's current state (acta__machine_state), every
 * registered protocol's open/closed answer with its promise's
 * identity (open_seq). THAT digest the kernel can certify, because
 * it is a pure function of the visible ledger and the registry —
 * and the compaction guards (ADR-0100/0104) keep every input
 * fold-invariant: the digest computed before the fold equals the
 * digest recomputed after it. The certification is therefore the
 * compaction law CHECKED, not trusted. */

typedef struct { const char *name; const char *state; } cprow;
typedef struct { const char *name; acta_seq open; bool is_open; } cpprow;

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

char *acta_checkpoint(const acta *a)
{
    cprow *mach = NULL;
    cpprow *prot = NULL;
    size_t nmach = 0, nprot = 0, i, ninter, nproto;
    acta_buf out;

    if (!a) return NULL;
    memset(&out, 0, sizeof(out));

    /* the digest is registry-scoped BY DESIGN: the registry is the
     * machinery the guards protect, so its folds are the folds the
     * fold preserves. Unregistered meta folds into the epoch and is
     * gone honestly (ADR-0100's stance) — the digest does not claim
     * what no guard keeps true. */
    ninter = acta__interactor_count(a);
    if (ninter > 0) {
        mach = (cprow *)calloc(ninter, sizeof(*mach));
        if (!mach) return NULL;
        for (i = 0; i < ninter; i++) {
            mach[nmach].name = acta__interactor_name(a, i);
            mach[nmach].state = acta__interactor_state(a, i);
            if (mach[nmach].name && mach[nmach].state) nmach++;
        }
        if (nmach > 1) qsort(mach, nmach, sizeof(*mach), cprow_cmp);
    }
    nproto = acta__protocol_count(a);
    if (nproto > 0) {
        prot = (cpprow *)calloc(nproto, sizeof(*prot));
        if (!prot) { free(mach); return NULL; }
        for (i = 0; i < nproto; i++) {
            const acta_protocol *p = a->protocols[i];
            if (!p) continue;
            /* name through the registry walk; identity and openness
             * through the handle's own accessors — the struct stays
             * private to protocol.c, the digest claims exactly the
             * PUBLIC answers */
            prot[nprot].name = acta__protocol_name(a, i);
            if (!prot[nprot].name) continue;
            prot[nprot].open = acta__protocol_open_seq(p);
            prot[nprot].is_open = acta_protocol_is_open(p);
            nprot++;
        }
        if (nprot > 1) qsort(prot, nprot, sizeof(*prot), cpprow_cmp);
    }

    /* canonical form: sorted keys (the digest is a function of the
     * STATE, not of registration order), no base field (restore
     * rebuilds the pure form — the digest must not see the fold). */
    acta_buf_printf(&out, "{\"cursor\":%lld,\"machines\":{",
                    (long long)a->cursor);
    for (i = 0; i < nmach; i++)
        acta_buf_printf(&out, "%s\"%s\":\"%s\"",
                        i ? "," : "", mach[i].name, mach[i].state);
    acta_buf_puts(&out, "},\"protocols\":[");
    for (i = 0; i < nprot; i++)
        acta_buf_printf(&out, "%s[\"%s\",%lld,\"%s\"]",
                        i ? "," : "", prot[i].name,
                        (long long)prot[i].open,
                        prot[i].is_open ? "open" : "closed");
    acta_buf_puts(&out, "]}");
    free(mach);
    free(prot);
    return out.p;    /* caller owns, plain free() */
}

const char *acta_checkpoint_recorded(const acta *a)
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
         * next call (the borrowed-pointer discipline of acta_dump).
         * The const face with an explicitly-cached interior is the
         * kernel's established pattern (behavior.c's purity cache
         * mutates the same way); the cast is the whole surface of
         * the exception, visible right here. */
        free(((acta *)a)->cp_scratch);
        ((acta *)a)->cp_scratch = txt;
        return txt;
    }
}

bool acta_checkpoint_certified(const acta *a)
{
    const char *recorded = acta_checkpoint_recorded(a);
    char *got;
    bool eq;
    if (!recorded) return false;
    got = acta_checkpoint(a);
    if (!got) return false;
    eq = strcmp(recorded, got) == 0;
    free(got);
    return eq;
}

acta_seq acta_compact_k(acta *a, size_t keep, char **archive_out)
{
    char *cp;
    acta_seq r;
    if (archive_out) *archive_out = NULL;
    if (!a) return -1;
    /* the digest is computed on the PRE-fold state and recorded by
     * the marker; the certification law (recompute == record) then
     * holds because the guards keep every digest input invariant
     * across the fold — the compaction law, checked not trusted. */
    cp = acta_checkpoint(a);
    if (!cp) return -1;
    r = acta_compact(a, keep, cp, archive_out);
    free(cp);
    return r;
}
