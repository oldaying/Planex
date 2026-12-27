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

static void acta_free_rec(acta_rec *r)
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
    for (i = 0; i < a->n; i++) acta_free_rec(&a->entries[i]);
    free(a->entries);
    acta_buf_free(&a->dump);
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
    /* justifications are backward-only: an act may cite only what is
     * already visible history (the causality law; also keeps every
     * why-chain inside the visible prefix by construction). */
    for (i = 0; i < njust; i++)
        if (just[i] < 1 || just[i] > (acta_seq)a->cursor) return 0;

    /* a new act after undo truncates the unconfirmed tail: one
     * history, never two (the fork-preservation alternative is
     * rejected in the route doc's L2 table). */
    if (a->cursor < a->n) {
        size_t s;
        for (s = a->cursor; s < a->n; s++) acta_free_rec(&a->entries[s]);
        a->n = a->cursor;
    }

    if (a->n == a->cap) {
        size_t ncap = a->cap ? a->cap * 2 : 32;
        acta_rec *ne = (acta_rec *)realloc(a->entries,
                                           ncap * sizeof(*ne));
        if (!ne) return 0;
        a->entries = ne;
        a->cap = ncap;
    }

    r = &a->entries[a->n];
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
    return &a->entries[s - 1].pub;
}

void acta_fold(const acta *a, acta_fold_fn fn, void *acc)
{
    size_t i;
    if (!a || !fn) return;
    for (i = 0; i < a->cursor; i++) fn(acc, &a->entries[i].pub);
}

size_t acta_why(const acta *a, acta_seq s, acta_seq *chain, size_t max)
{
    size_t written = 0;
    if (!a || !chain || max == 0) return 0;
    while (s >= 1 && s <= (acta_seq)a->cursor && written < max) {
        const acta_entry *e = &a->entries[s - 1].pub;
        chain[written++] = s;
        if (e->njust < 1) break;
        s = e->just[0];               /* follow the primary thread */
    }
    return written;
}

acta_seq acta_undo(acta *a)
{
    if (!a || a->cursor == 0) return 0;
    a->cursor--;
    return (acta_seq)a->cursor;
}

acta_seq acta_redo(acta *a)
{
    if (!a || a->cursor >= a->n) return 0;
    a->cursor++;
    return (acta_seq)a->cursor;
}

bool acta_can_undo(const acta *a) { return a && a->cursor > 0; }
bool acta_can_redo(const acta *a) { return a && a->cursor < a->n; }

const char *acta_dump(acta *a)
{
    size_t i;
    if (!a) return NULL;
    a->dump.n = 0;
    if (a->dump.p) a->dump.p[0] = '\0';
    for (i = 0; i < a->cursor; i++) {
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

const char *acta__machine_state(const acta *a, const char *name,
                                const char *initial_state)
{
    size_t i;
    if (!a || !name) return initial_state;
    for (i = a->cursor; i > 0; i--) {
        const acta_entry *e = &a->entries[i - 1].pub;
        if (e->meta.machine && strcmp(e->meta.machine, name) == 0)
            return e->meta.to ? e->meta.to : initial_state;
    }
    return initial_state;
}

bool acta__protocol_closed(const acta *a, acta_seq open_seq)
{
    acta_seq s;
    if (!a) return false;
    for (s = open_seq + 1; s <= (acta_seq)a->cursor; s++) {
        const acta_entry *e = &a->entries[s - 1].pub;
        if (e->njust >= 1 && e->just[0] == open_seq &&
            (strcmp(e->kind, "protocol.complete") == 0 ||
             strcmp(e->kind, "protocol.cancel") == 0))
            return true;
    }
    return false;
}
