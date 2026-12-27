/* tape_kernel.c — the band kernel of the tape stratum (ADR-0052 Decision 1/2)
 * =====================================================================
 * Lineage: promoted from conv/tape/c/tape_kernel.c @ commit 058c77b
 * (ADR-0052's promotion-copy: the quarantine original leg stays frozen as
 * an evidence instrument, untouched; this is the same kernel re-badged
 * with px_tape_ symbols — py cross-refs keep their PY:Lxx line numbers).
 * Any diff against the parent must be explained by the lineage statement
 *
 * Registered differences from the parent (all licensed by
 *   1. the symbol family's tape_ prefix (Tape, Entry, ...) became px_tape_
 *      (PXTape, PXTapeEntry, ...) — zero-collision requirement for the
 *   2. the file header and quarantine clauses were rewritten as
 *      stratum clauses (ADR-0052's self-contained Makefile, the
 *   3. the logic is untouched line-for-line: protocol/append/cursor/
 *      parent (jointly guarded by the law battery and differential
 *
 * C17 + stdlib. Parent: conv/tape/tape_kernel.py (the executable spec).
 */

#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#ifdef _WIN32
#include <windows.h>   /* QueryPerformanceCounter (now_ms's MSVC arm) */
#else
#include <time.h>
#endif

#include "planex/tape_kernel.h"

#include <setjmp.h>

jmp_buf px_tape_fail_jmp;
const char *px_tape_fail_msg = NULL;

void px_tape_fail(const char *msg)
{
    px_tape_fail_msg = msg;
    longjmp(px_tape_fail_jmp, 1);
}

static double fabs_v6(double x) { return x < 0 ? -x : x; }

/* ---------------------------------------------------------------- */
/* §0 physical constants (byte-identical to the Python PHYSICS dict) */
/* ---------------------------------------------------------------- */

const PXTapePhysics PX_TAPE_PHYSICS = {
    /* M8 (ADR-0095): sources opened by the 2026-12-25 excavation —
     * cycle 70ms / perceptual 100ms / WM decay ~7s (Card, Moran &
     * Newell 1983, MHP); 4 chunks is Cowan's correction (BBS 2001,
     * 24(1):97-185) over Miller's 7±2; 10 bits/s is Zheng & Meister,
     * Neuron 113(2):192-204, 2025. Do not tune without a source. */
    .cycle_ms = 70,
    .direct_ms = 100.0,
    .flow_ms = 1000.0,
    .attention_ms = 10000.0,
    .human_bits_per_sec = 10,
    .working_memory_chunks = 4,
};

/* ---------------------------------------------------------------- */
/* §1 the Tape proper: append-only array + cursor                   */
/* ---------------------------------------------------------------- */

void px_tape_init(PXTape *t, const char *name, PXTapeProtocol *proto)
{
    memset(t, 0, sizeof *t);
    t->name = name ? name : "main";
    t->entries = NULL; t->n = 0; t->cap = 0;
    t->cursor = 0;            /* "now": 0 = empty band (pre-dawn)  */
    t->clock_ms = 0.0;        /* projection clock                  */
    t->proto = proto;
}

void px_tape_free(PXTape *t)
{
    for (size_t i = 0; i < t->n; i++) {
        if (strcmp(t->entries[i].kind, PX_TAPE_GAP_KIND) != 0)
            free((void *)t->entries[i].kind);   /* gap kinds are static */
        free((void *)t->entries[i].payload);
        free((void *)t->entries[i].just);
    }
    free(t->entries);
    t->entries = NULL; t->n = t->cap = 0;
}

Seq px_tape_head(const PXTape *t)
{
    return t->n ? t->entries[t->n - 1].seq : 0;
}

size_t px_tape_len(const PXTape *t)
{
    return t->n;
}

/* Cross-platform monotonic clock — the same shape src/estimate.c and
 * src/planex_surface.c use (QueryPerformanceCounter on MSVC,
 * CLOCK_MONOTONIC elsewhere). ADR-0056's migration made this file
 * a shipping source, so it inherits the shipping portability rule. */
#ifdef _WIN32
static double now_ms(void)
{
    static LARGE_INTEGER freq = {0};
    if (freq.QuadPart == 0) {
        QueryPerformanceFrequency(&freq);
    }
    LARGE_INTEGER count;
    QueryPerformanceCounter(&count);
    return (double)count.QuadPart / (double)freq.QuadPart * 1000.0;
}
#else
static double now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}
#endif

static char *dup_str(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (!p) abort();
    memcpy(p, s, n);
    return p;
}

/* ---------------------------------------------------------------- */
/* §2 legality: the game contract's check — the one-sided promise   */
/* ---------------------------------------------------------------- */

static PXTapeOutcome proto_step(PXTapeProtocol *p, bool actor_is_human,
                            const char *kind)
{
    PXTapeOutcome o = { true, NULL };
    if (p->i >= p->nsteps)
        return (PXTapeOutcome){ false, "protocol exhausted" };
    const PXTapeStep *st = &p->steps[p->i];
    bool mover_human = (st->guard == 'H');
    if (mover_human != actor_is_human) {
        o = (PXTapeOutcome){ false, "turn violation" };
        return o;
    }
    if (strcmp(st->kind, kind) != 0) {
        o.ok = false;
        o.reason = "kind mismatch";
        return o;
    }
    p->i++;
    return o;
}

PXTapeOutcome px_tape_session_step(PXTapeProtocol *p, bool human, const char *kind)
{
    return proto_step(p, human, kind);
}

/* ================================================================ */
/* §3b session types full form: branch + recursion — tape_st.py's C face */
/* ================================================================ */

PXTapeProto *px_tape_proto_nil(void)
{
    PXTapeProto *p = calloc(1, sizeof *p);
    if (!p) abort();
    p->tag = PX_TAPE_P_NIL;
    return p;
}
PXTapeProto *px_tape_proto_send(const char *kind, PXTapeProto *cont)
{
    PXTapeProto *p = calloc(1, sizeof *p);
    if (!p) abort();
    p->tag = PX_TAPE_P_SEND; p->kind = kind; p->cont = cont;
    return p;
}
PXTapeProto *px_tape_proto_recv(const char *kind, PXTapeProto *cont)
{
    PXTapeProto *p = calloc(1, sizeof *p);
    if (!p) abort();
    p->tag = PX_TAPE_P_RECV; p->kind = kind; p->cont = cont;
    return p;
}
PXTapeProto *px_tape_proto_choose(PXTapeProto *l, PXTapeProto *r)
{
    PXTapeProto *p = calloc(1, sizeof *p);
    if (!p) abort();
    p->tag = PX_TAPE_P_CHOOSE; p->left = l; p->right = r;
    return p;
}
PXTapeProto *px_tape_proto_offer(PXTapeProto *l, PXTapeProto *r)
{
    PXTapeProto *p = calloc(1, sizeof *p);
    if (!p) abort();
    p->tag = PX_TAPE_P_OFFER; p->left = l; p->right = r;
    return p;
}
PXTapeProto *px_tape_proto_rec(const char *var, PXTapeProto *body)
{
    PXTapeProto *p = calloc(1, sizeof *p);
    if (!p) abort();
    p->tag = PX_TAPE_P_REC; p->var = var; p->cont = body;
    return p;
}
PXTapeProto *px_tape_proto_var(const char *name)
{
    PXTapeProto *p = calloc(1, sizeof *p);
    if (!p) abort();
    p->tag = PX_TAPE_P_VAR; p->var = name;
    return p;
}
void px_tape_proto_free(PXTapeProto *p)
{
    if (!p) return;
    px_tape_proto_free(p->cont); px_tape_proto_free(p->left); px_tape_proto_free(p->right);
    free(p);
}

/* Duality: send<->recv, choose<->offer — the same dialogue from the responder's view (Honda 1993) */
PXTapeProto *px_tape_proto_dual(PXTapeProto *p)
{
    if (!p) return NULL;
    switch (p->tag) {
    case PX_TAPE_P_NIL:   return px_tape_proto_nil();
    case PX_TAPE_P_SEND:  return px_tape_proto_recv(p->kind, px_tape_proto_dual(p->cont));
    case PX_TAPE_P_RECV:  return px_tape_proto_send(p->kind, px_tape_proto_dual(p->cont));
    case PX_TAPE_P_CHOOSE:
        /* the dual of internal choice is external offer */
        return px_tape_proto_offer(px_tape_proto_dual(p->left), px_tape_proto_dual(p->right));
    case PX_TAPE_P_OFFER:
        return px_tape_proto_choose(px_tape_proto_dual(p->left), px_tape_proto_dual(p->right));
    case PX_TAPE_P_REC:   return px_tape_proto_rec(p->var, px_tape_proto_dual(p->cont));
    case PX_TAPE_P_VAR:   return px_tape_proto_var(p->var);
    }
    return NULL;
}

/* ---- compile: AST -> linear steps + sentinels + backjump table -- */

#define PX_TAPE_MAX_UNROLL 64

/* Compile context: growable steps/choice_at/loops arrays; the env
 * (variable bindings) stays educationally small. */
typedef struct {
    PXTapeStep *steps; int nsteps, cap;
    int    *choice_at_sent, *choice_at_br0, *choice_at_br1; int nchoice, ccap;
    int    *loop_at, *loop_to; int nloops, lcap;
} Ctx;

static void ctx_add_step(Ctx *c, char guard, const char *kind)
{
    if (c->nsteps == c->cap) {
        c->cap = c->cap ? c->cap * 2 : 16;
        PXTapeStep *grown = realloc(c->steps, (size_t)c->cap * sizeof(PXTapeStep));
        if (!grown) abort();
        c->steps = grown;
    }
    c->steps[c->nsteps].guard = guard;
    c->steps[c->nsteps].kind = kind;
    c->nsteps++;
}
static void ctx_add_choice(Ctx *c, int sent, int b0, int b1)
{
    if (c->nchoice == c->ccap) {
        c->ccap = c->ccap ? c->ccap * 2 : 8;
        int *sent = realloc(c->choice_at_sent, (size_t)c->ccap * sizeof(int));
        int *br0  = realloc(c->choice_at_br0,  (size_t)c->ccap * sizeof(int));
        int *br1  = realloc(c->choice_at_br1,  (size_t)c->ccap * sizeof(int));
        if (!sent || !br0 || !br1) abort();
        c->choice_at_sent = sent;
        c->choice_at_br0  = br0;
        c->choice_at_br1  = br1;
    }
    c->choice_at_sent[c->nchoice] = sent;
    c->choice_at_br0[c->nchoice] = b0;
    c->choice_at_br1[c->nchoice] = b1;
    c->nchoice++;
}
static void ctx_add_loop(Ctx *c, int at, int to)
{
    if (c->nloops == c->lcap) {
        c->lcap = c->lcap ? c->lcap * 2 : 8;
        int *at = realloc(c->loop_at, (size_t)c->lcap * sizeof(int));
        int *to = realloc(c->loop_to, (size_t)c->lcap * sizeof(int));
        if (!at || !to) abort();
        c->loop_at = at;
        c->loop_to = to;
    }
    c->loop_at[c->nloops] = at;
    c->loop_to[c->nloops] = to;
    c->nloops++;
}

static void linearize(Ctx *c, const PXTapeProto *p, int depth, int entry);
static int is_sentinel(const char *k);   /* fwd decl for the compile tail */

static void linearize(Ctx *c, const PXTapeProto *p, int depth, int entry)
{
    if (depth > PX_TAPE_MAX_UNROLL) {
        ctx_add_step(c, 'X', dup_str("\u00abunroll-exceeded\u00bb"));
        return;
    }
    switch (p ? p->tag : PX_TAPE_P_NIL) {
    case PX_TAPE_P_NIL:
        if (entry >= 0) {
            ctx_add_step(c, 'X', dup_str("\u00abend\u00bb"));
            ctx_add_loop(c, c->nsteps - 1, entry);
        }
        return;
    case PX_TAPE_P_VAR: {
        if (p->var[0] == '\0') return;
        /* Var in tail position: the <loop L> backjump sentinel (when
         * an entry exists). Sentinel strings self-own (dup'd right
         * after the stack buf is built — the first version stored
         * the stack address into steps and read it dangling after
         * compile returned (the stack-use-after-return ASan caught,
         * registered as found).
         */
        if (entry >= 0) {
            char buf[40];
            snprintf(buf, sizeof buf, "\u00abloop %s\u00bb", p->var);
            /* Self-owned on the spot: dup immediately after the stack
             * buf (sentinel guard='X' marks self-owned — the compile
             * tail's unified dup loop skips 'X' steps). */
            ctx_add_step(c, 'X', dup_str(buf));
            ctx_add_loop(c, c->nsteps - 1, entry);
        }
        return;
    }
    case PX_TAPE_P_REC: {
        /* mu X.P: the body start is the backjump anchor. Educational
         * restriction as the parent: X only in tail position — the
         * Var linearization emits a <loop X> sentinel backjumping
         * to entry (C-side variable resolution is the loops table's
         * job; no environment lookup needed).
         */
        int body_start = c->nsteps;
        linearize(c, p->cont, depth + 1, entry < 0 ? body_start : entry);
        return;
    }
    case PX_TAPE_P_SEND:
        ctx_add_step(c, 'H', p->kind);
        linearize(c, p->cont, depth, entry);
        return;
    case PX_TAPE_P_RECV:
        ctx_add_step(c, 'M', p->kind);
        linearize(c, p->cont, depth, entry);
        return;
    case PX_TAPE_P_CHOOSE:
    case PX_TAPE_P_OFFER: {
        int i = c->nsteps;
        ctx_add_step(c, p->tag == PX_TAPE_P_CHOOSE ? 'H' : 'M',
                     dup_str("\u00abchoice\u00bb"));
        int b0 = c->nsteps;
        linearize(c, p->left, depth, i);
        int b1 = c->nsteps;
        linearize(c, p->right, depth, i);
        ctx_add_choice(c, i, b0, b1);
        return;
    default:
        /* The tag domain is closed (PXTapeProtoTag's enum) and the NIL
         * arm covers p == NULL; the default arm makes the coverage
         * explicit for -warnings-as-errors (a corrupt tag fails the
         * kernel rather than falling through silently). */
        px_tape_fail("unknown protocol tag in linearize");
        return;
    }
    }
}

PXTapeProtocol *px_tape_proto_compile(const PXTapeProto *p)
{
    Ctx c = {0};
    linearize(&c, p, 0, -1);
    PXTapeProtocol *sp = malloc(sizeof *sp);
    if (!sp) abort();
    sp->steps = c.steps; sp->nsteps = c.nsteps; sp->i = 0;
    /* extended state xfer (sentinel idx -> branch starts / backjump targets; linear protocols: both 0) */
    sp->nchoice = c.nchoice;
    sp->nloops = c.nloops;
    sp->choice_at = NULL; sp->loops = NULL;
    if (c.nchoice) {
        sp->choice_at = malloc((size_t)c.nchoice * 3 * sizeof(int));
        if (!sp->choice_at) abort();
        for (int k = 0; k < c.nchoice; k++) {
            sp->choice_at[3*k]   = c.choice_at_sent[k];
            sp->choice_at[3*k+1] = c.choice_at_br0[k];
            sp->choice_at[3*k+2] = c.choice_at_br1[k];
        }
        free(c.choice_at_sent); free(c.choice_at_br0); free(c.choice_at_br1);
    }
    if (c.nloops) {
        sp->loops = malloc((size_t)c.nloops * 2 * sizeof(int));
        if (!sp->loops) abort();
        for (int k = 0; k < c.nloops; k++) {
            sp->loops[2*k] = c.loop_at[k];
            sp->loops[2*k+1] = c.loop_to[k];
        }
        free(c.loop_at); free(c.loop_to);
    }
    /* kind strings borrow the AST (owned_kinds=false — the AST must
     * outlive the protocol); sentinel strings («choice» etc.) are
     * generated on this function's stack — ownership transfers to sp
     * at compile time: dup the sentinels too. For educational
     * simplicity every kind in the product is dup'd (self-owned
     * lifetime, free order decoupled).
     *
     * Exception (found by ASan's first run — ADR-0061 P2a,
     * 2026-12-12): the «choice» sentinel is already self-owned (dup'd
     * on the spot inside linearize) but its guard is 'H'/'M' (not
     * 'X', unlike «end»/«loop X»); re-dupping here would overwrite
     * the pointer and dangle the original 11B string — one leak per
     * choice-bearing protocol. Fix: sentinel steps are always
     * skipped (is_sentinel), the same treatment as 'X' steps,
     * freed by px_tape_protocol_free.
     */
    for (int i = 0; i < sp->nsteps; i++)
        if (sp->steps[i].guard != 'X' && !is_sentinel(sp->steps[i].kind))
            sp->steps[i].kind = dup_str(sp->steps[i].kind);
    sp->owned_kinds = true;
    return sp;
}

/* sentinel-step test (kind begins with «) */
static int is_sentinel(const char *k) {
    return (unsigned char)k[0] == 0xC2;   /* first UTF-8 byte of « */
}

/* branch-aware stepping: <choice> branch pick + sentinel backjump + nested descent */
PXTapeOutcome px_tape_session_step_ext(PXTapeProtocol *p, bool human,
                              const char *kind)
{
    for (int hop = 0; hop < 64; hop++) {
        int i = p->i;
        if (i >= p->nsteps)
            return (PXTapeOutcome){ false, "protocol exhausted" };
        const PXTapeStep *st = &p->steps[i];
        const char *expected = st->kind;

        if (is_sentinel(expected) && strcmp(expected, "\u00abchoice\u00bb") == 0) {
            bool mover_human = (st->guard == 'H');
            if (mover_human != human)
                return (PXTapeOutcome){ false, "turn violation at choice" };
            /* sentinel index -> the two branch starts */
            for (int k = 0; k < p->nchoice; k++) {
                if (p->choice_at[3*k] != i) continue;
                int cand[2] = { p->choice_at[3*k+1], p->choice_at[3*k+2] };
                for (int b = 0; b < 2; b++) {
                    int j = cand[b];
                    int hops = 0;
                    /* nested-choice descent: if a branch's first
                     * step is again <choice>, follow the table to
                     * the first real step matching the kind */
                    while (j < p->nsteps
                           && is_sentinel(p->steps[j].kind)
                           && strcmp(p->steps[j].kind, "\u00abchoice\u00bb") == 0
                           && hops < 64) {
                        int next = -1;
                        for (int k2 = 0; k2 < p->nchoice; k2++)
                            if (p->choice_at[3*k2] == j) {
                                int c2[2] = { p->choice_at[3*k2+1],
                                              p->choice_at[3*k2+2] };
                                for (int b2 = 0; b2 < 2; b2++)
                                    if (c2[b2] < p->nsteps
                                        && strcmp(p->steps[c2[b2]].kind,
                                                  kind) == 0)
                                        { next = c2[b2]; break; }
                                if (next >= 0) break;
                            }
                        if (next < 0) { j = -1; break; }
                        j = next;
                        hops++;
                    }
                    if (j >= 0 && j < p->nsteps
                        && strcmp(p->steps[j].kind, kind) == 0) {
                        p->i = j + 1;              /* consume the branch head step */
                        return (PXTapeOutcome){ true, NULL };
                    }
                }
            }
            return (PXTapeOutcome){ false, "kind not offered at choice" };
        }

        if (is_sentinel(expected) &&
            (strcmp(expected, "\u00abend\u00bb") == 0 ||
             strncmp(expected, "\u00abloop ", 7) == 0)) {
            /* backjump: <loop> -> body start; <end> -> nearest choice */
            int target = -1;
            for (int k = 0; k < p->nloops; k++)
                if (p->loops[2*k] == i) { target = p->loops[2*k+1]; break; }
            if (target < 0) {                    /* top-level Nil: natural end */
                p->i = p->nsteps;
                return (PXTapeOutcome){ false, "protocol exhausted "
                                            "(branch completed)" };
            }
            p->i = target;
            continue;
        }

        if (is_sentinel(expected))               /* ill-formed sentinel */
            return (PXTapeOutcome){ false, "design sentinel (ill-formed)" };

        bool mover_human = (st->guard == 'H');
        if (mover_human != human)
            return (PXTapeOutcome){ false, "turn violation" };
        if (strcmp(expected, kind) != 0)
            return (PXTapeOutcome){ false, "kind mismatch" };
        p->i++;
        return (PXTapeOutcome){ true, NULL };
    }
    return (PXTapeOutcome){ false, "sentinel loop exceeded 64 hops" };
}

/* drag protocol: H press, M ack, H sample, M ack, H commit, M ack */
PXTapeProtocol *px_tape_protocol_drag(void)
{
    PXTapeProtocol *p = malloc(sizeof *p);
    if (!p) abort();
    p->nsteps = 6;
    p->i = 0;
    p->steps = malloc(6 * sizeof(PXTapeStep));
    static const char *drag[][2] = {
        { "H", "gesture.press" }, { "M", "gesture.ack" },
        { "H", "gesture.sample" }, { "M", "gesture.ack" },
        { "H", "gesture.commit" }, { "M", "gesture.ack" },
    };
    for (int i = 0; i < 6; i++) {
        p->steps[i].guard = drag[i][0][0];
        p->steps[i].kind = dup_str(drag[i][1]);
    }
    p->choice_at = NULL; p->nchoice = 0;   /* linear protocol: zero extended state */
    p->loops = NULL; p->nloops = 0;
    p->owned_kinds = true;                 /* the drag ctor owns its dups */
    return p;
}

void px_tape_protocol_free(PXTapeProtocol *p)
{
    if (!p) return;
    /* Ownership rule (unified): 'X'-guard sentinel steps and all real
     * steps are dup'd on the spot (generated-and-dup'd in linearize;
     * the compile-tail unified dup loop handles only non-'X' real
     * kinds); owned_kinds is true for both the drag ctor and the
     * compile product — one free path. */
    free(p->choice_at);
    free(p->loops);
    if (p->owned_kinds)
        for (int i = 0; i < p->nsteps; i++)
            free((void *)p->steps[i].kind);
    free(p->steps);
    free(p);
}

/* ---------------------------------------------------------------- */
/* §3 append: O(1), where the one-sided promise law lands          */
/* ---------------------------------------------------------------- */

static void ensure_just(const PXTape *t, const Seq *just, int nj)
{
    for (int i = 0; i < nj; i++)
        if (just[i] > px_tape_head(t))
            px_tape_fail("justification seq out of range");
}

/* Human entries: appended unconditionally; without protocol leave    
 * the kind becomes __gap__ with the reason explicitly visible.     */
const char *px_tape_append(PXTape *t, const char *kind,
                           const char *payload_json,
                           const Seq *just, int njust,
                           PXTapeActor actor)
{
    PXTapeEntry e;
    memset(&e, 0, sizeof e);
    e.seq = px_tape_head(t) + 1;
    e.kind = dup_str(kind);           /* copy on entry: self-owned lifetime */
    e.payload = dup_str(payload_json ? payload_json : "{}");
    e.njust = njust;
    e.just = malloc((njust ? njust : 1) * sizeof(Seq));
    if (!e.just) abort();
    for (int i = 0; i < njust; i++) e.just[i] = just[i];
    e.actor = actor;
    e.wall_ms = now_ms();   /* M1 (ADR-0095): display metadata only — the
                             * tick (e.seq) is the causal order. wall_ms
                             * never feeds a fold, a law, or a seek. */

    ensure_just(t, just, njust);

    const char *gap_reason = NULL;
    if (actor == PX_TAPE_ACTOR_HUMAN) {
        if (t->proto) {
            PXTapeOutcome out = px_tape_session_step_ext(t->proto, true, kind);
            if (!out.ok) {
                gap_reason = out.reason;
                /* gap-ification: the entry lands as __gap__, the reason
                 * encoded into the payload JSON ({"expected":...}),
                 * keeping gaps visible and countable. */
                char *gp = malloc(strlen(payload_json ? payload_json : "{}")
                                  + strlen(out.reason ? out.reason : "?") + 24);
                if (!gp) abort();
                sprintf(gp, "{\"expected\":\"%s\"}",
                        out.reason ? out.reason : "?");
                free((void *)e.payload);
                e.payload = gp;
                /* The dup'd kind never entered the band under the gap
                 * label — free it (the leak clang-analyzer found when
                 * this file became a shipping source). */
                free((void *)e.kind);
                e.kind = PX_TAPE_GAP_KIND;
            }
        }
    } else {
        /* Machine entries: the protocol runs first (machines promised
         * to stay lawful). Both go through the branch-aware stepper:
         * linear protocols have no sentinel steps and behave exactly
         * like proto_step; compiled products (with <choice> sentinels)
         * get their branches picked correctly. */
        if (t->proto) {
            PXTapeOutcome out = px_tape_session_step_ext(t->proto, false, kind);
            if (!out.ok) {
                /* The entry never enters the band — its dup'd kind and
                 * payload are not the band's to own (the leak the
                 * clang-analyzer found when this file became a shipping
                 * source under Static's -warnings-as-errors). */
                free((void *)e.kind);
                free((void *)e.payload);
                free(e.just);
                px_tape_fail(out.reason ? out.reason : "illegal entry");
            }
        }
    }

    /* After gap-ification e.kind points at the PX_TAPE_GAP_KIND literal —
     * not freeable. Non-gap entries hold heap copies. Gap entries
     * still enter the band: kind static, payload on the heap. */
    if (t->n == t->cap) {
        t->cap = t->cap ? t->cap * 2 : 64;
        PXTapeEntry *grown = realloc(t->entries, (size_t)t->cap * sizeof(PXTapeEntry));
        if (!grown) abort();
        t->entries = grown;
    }
    t->entries[t->n++] = e;
    t->cursor = e.seq;       /* "now" advances on entry */
    return gap_reason;       /* reason points at a protocol static string (legal, not pooled) */
}

/* ---------------------------------------------------------------- */
/* §4 cursor: undo / redo / seek (the time contract)               */
/* ---------------------------------------------------------------- */

/* ---------------------------------------------------------------- */
/* §4b band-tail compaction + snapshot-anchored queries (ADR-0051     
 * falsification criterion 4's mechanism; the C face of the Python
 * parent's Tape.compact / tape_periodic.latest_snapshot_before.      */
/* ---------------------------------------------------------------- */

long px_tape_compact(PXTape *t, long keep,
                     const char *snapshot_kind,
                     const char *snapshot_payload_json)
{
    Seq head = px_tape_head(t);
    if ((long)head <= keep)
        return 0;                      /* 9e idempotent: window not full, zero folded */
    if (t->cursor != head)
        px_tape_fail("compact requires cursor == head — "
                     "compaction may not cut 'now'");
    long cut = (long)head - keep;

    /* New body: snapshot (seq=1, just=(cut,)) + retained window renumbered 2..N */
    size_t nkept = t->n - (size_t)cut;
    PXTapeEntry *ne = malloc((nkept + 1) * sizeof(PXTapeEntry));
    if (!ne) abort();

    PXTapeEntry snap;
    memset(&snap, 0, sizeof snap);
    snap.seq = 1;
    snap.kind = dup_str(snapshot_kind);
    snap.payload = dup_str(snapshot_payload_json ? snapshot_payload_json : "{}");
    snap.njust = 1;
    snap.just = malloc(sizeof(Seq));
    if (!snap.just) abort();
    snap.just[0] = (Seq)cut;           /* end of the folded segment */
    snap.actor = PX_TAPE_ACTOR_HUMAN;
    snap.wall_ms = 0.0;
    ne[0] = snap;

    for (size_t i = 0; i < nkept; i++) {
        const PXTapeEntry *old = &t->entries[(size_t)cut + i];
        PXTapeEntry e;
        memset(&e, 0, sizeof e);
        e.seq = (Seq)(i + 2);
        e.kind = dup_str(old->kind);
        e.payload = dup_str(old->payload);
        e.njust = old->njust;
        e.just = malloc((e.njust ? e.njust : 1) * sizeof(Seq));
        if (!e.just) abort();
        for (int j = 0; j < old->njust; j++) {
            Seq orig = old->just[j];
            e.just[j] = (orig <= (Seq)cut) ? 1     /* cross-segment -> snapshot */
                                          : orig - (Seq)cut + 1;
        }
        e.actor = old->actor;
        e.wall_ms = old->wall_ms;
        ne[i + 1] = e;
    }

    /* free the old body (snapshot/renumbered entries hold their own copies) */
    for (size_t i = 0; i < t->n; i++) {
        if (strcmp(t->entries[i].kind, PX_TAPE_GAP_KIND) != 0)
            free((void *)t->entries[i].kind);
        free((void *)t->entries[i].payload);
        free((void *)t->entries[i].just);
    }
    free(t->entries);

    /* atomic commit: swap the body in one move */
    t->entries = ne;
    t->n = nkept + 1;
    t->cap = nkept + 1;
    t->cursor = (Seq)(nkept + 1);     /* cursor lands at the tail (9a) */
    return cut;
}

const PXTapeEntry *px_tape_snapshot_before(const PXTape *t, Seq seq,
                                        const char *snapshot_kind)
{
    /* Binary search: the last index with seq <= probe, then scan back
     * for the nearest snapshot inside the true window — the Python
     * parent's third-version lesson: a snapshot off the midpoint
     * gets missed). */
    long lo = 0, hi = (long)t->n - 1, idx = -1;
    while (lo <= hi) {
        long mid = (lo + hi) / 2;
        if (t->entries[mid].seq <= seq) { idx = mid; lo = mid + 1; }
        else hi = mid - 1;
    }
    for (long i = idx; i >= 0; i--)
        if (strcmp(t->entries[i].kind, snapshot_kind) == 0)
            return &t->entries[i];
    return NULL;
}

void px_tape_seek(PXTape *t, Seq seq)
{
    if (seq > px_tape_head(t))
        px_tape_fail("cannot seek future seq");
    t->cursor = seq > 0 ? seq : 0;
}

/* Rewind one step: the cursor moves back one entry (seq starts at 1; 
 * band index = seq-1). Pre-dawn (cursor <= 1) -> cursor 0. The linear
 * band's true semantics (parent-registered): append after rewind does
 * NOT discard the old future — it stays in the band as visible       */
Seq px_tape_undo(PXTape *t)
{
    if (t->n == 0 || t->cursor == 0) { t->cursor = 0; return 0; }
    if (t->cursor <= 1) { t->cursor = 0; return 0; }  /* pre-dawn */
    t->cursor -= 1;
    return t->cursor;
}

Seq px_tape_redo(PXTape *t)
{
    if (t->cursor >= px_tape_head(t)) return 0;   /* no future to walk */
    t->cursor += 1;
    return t->cursor;
}

size_t px_tape_gaps(const PXTape *t, Seq *out, size_t max_out)
{
    size_t g = 0;
    for (size_t i = 0; i < t->n; i++) {
        if (g == max_out) break;              /* output full: count only */
        const char *k = t->entries[i].kind;
        if (k[0] == '_' && k[1] == '_' && k[2] == 'g' &&
            strcmp(k, PX_TAPE_GAP_KIND) == 0)
            out[g++] = t->entries[i].seq;
    }
    return g;               /* may exceed max_out (truncated overflow) */
}

/* ---------------------------------------------------------------- */
/* §5 why: justification-chain traceback (the game contract)        */
/* ---------------------------------------------------------------- */

size_t px_tape_why(const PXTape *t, Seq seq, Seq *chain, size_t max_n)
{
    size_t n = 0;
    Seq seen[64]; size_t nseen = 0;
    Seq cur = seq;
    while (cur && cur <= px_tape_head(t)) {
        bool dup = false;
        for (size_t i = 0; i < nseen; i++) if (seen[i] == cur) dup = true;
        if (dup) break;
        if (nseen < 64) seen[nseen++] = cur;
        const PXTapeEntry *e = &t->entries[cur - 1];
        if (n < max_n) chain[n] = e->seq;
        n++;
        if (e->njust == 0) break;
        cur = e->just[0];
    }
    /* in-place reverse (the parent's chain.reverse) */
    for (size_t i = 0; i < n / 2 && i < max_n; i++) {
        Seq tmp = chain[i]; chain[i] = chain[n - 1 - i]; chain[n - 1 - i] = tmp;
    }
    return n;
}

/* ---------------------------------------------------------------- */
/* §6 fold: appearance = f(existence, now) — the seq window         */
/* ---------------------------------------------------------------- */

/* Generic entry projector: acc goes to the callback. Window         
 * semantics: until defaults to cursor; since defaults to 0; entries */
void px_tape_fold(const PXTape *t, PXTapeFoldFn fn, void *acc,
                  Seq until, Seq since)
{
    Seq end = (until == 0) ? t->cursor : until;
    if (end > t->cursor) end = t->cursor;
    Seq start = since;
    /* Direct window slice (ADR-0059 optimization 1): since exclusive,
     * end inclusive; the band is seq-contiguous (index i holds seq
     * i+1), so the window's array range converts straight from the
     * seq values — no linear scan from the band head. Defensive
     * clamps keep the old out-of-range behavior (empty window fires
     * zero callbacks). */
    /* explicit casts: Seq is signed long, t->n is size_t; both are
     * non-negative by construction (seq starts at 1, cursor >= 0) —
     * the cast silences -Wsign-compare without changing the clamp. */
    size_t lo = ((size_t)start < t->n) ? (size_t)start : t->n;  /* seq>start => idx>=start */
    size_t hi = ((size_t)end <= t->n) ? (size_t)end : t->n;     /* seq<=end => idx<end    */
    for (size_t i = lo; i < hi; i++)
        fn(acc, &t->entries[i]);
}

/* ---------------------------------------------------------------- */
/* §7 LOD ladder + frame budget (the sacred frame law)              */
/* ---------------------------------------------------------------- */

PXTapeLod px_tape_budget_decide(const PXTapeFrameBudget *b, double cost_ms)
{
    if (cost_ms <= b->budget_ms) return PX_TAPE_LOD_FULL;
    if (b->policy == PX_TAPE_PERMISSIVE) return PX_TAPE_LOD_FULL;
    double r = cost_ms / b->budget_ms;
    if (r <= 1.5) return PX_TAPE_LOD_REDUCED;
    if (r <= 3.0) return PX_TAPE_LOD_SKELETAL;
    return PX_TAPE_LOD_STALE;
}

bool px_tape_frame_honored(const PXTapeFrame *f)
{
    return f->cost_ms <= f->budget_ms || f->lod != PX_TAPE_LOD_FULL;
}

PXTapeFrame px_tape_physical_contract(const PXTape *t, double cost_ms,
                             const PXTapeFrameBudget *b)
{
    PXTapeFrame f;
    f.seq = t->cursor;
    f.wall_ms = t->clock_ms;
    f.cost_ms = cost_ms;
    f.lod = px_tape_budget_decide(b, cost_ms);
    f.budget_ms = b->budget_ms;
    f.on_time = (cost_ms <= b->budget_ms);
    return f;
}

/* ---------------------------------------------------------------- */
/* §8 the attention ledger (the dwelling contract)                 */
/* ---------------------------------------------------------------- */

void px_tape_ledger_init(PXTapeAttentionLedger *l, double budget_chunks)
{
    l->budget_chunks = budget_chunks;
    l->n = 0; l->cap = 16;
    l->log = malloc(l->cap * sizeof(PXTapeAttentionEvent));
    if (!l->log) abort();
}

PXTapeAttentionEvent *px_tape_ledger_bill(PXTapeAttentionLedger *l, Seq seq,
                                 const char *label, double cost_chunks,
                                 bool at_boundary)
{
    if (l->n == l->cap) {
        l->cap *= 2;
        PXTapeAttentionEvent *grown =
            realloc(l->log, (size_t)l->cap * sizeof(PXTapeAttentionEvent));
        if (!grown) abort();
        l->log = grown;
    }
    PXTapeAttentionEvent *ev = &l->log[l->n++];
    ev->seq = seq;
    ev->label = label;    /* borrows the caller's static string */
    ev->cost_chunks = cost_chunks;
    ev->legal = at_boundary;
    return ev;
}

size_t px_tape_ledger_overdrafts(const PXTapeAttentionLedger *l,
                            const PXTapeAttentionEvent **out, size_t max_out)
{
    size_t n = 0;
    for (size_t i = 0; i < l->n && n < max_out; i++)
        if (!l->log[i].legal) out[n++] = &l->log[i];
    return n;
}

double px_tape_ledger_outstanding(const PXTapeAttentionLedger *l)
{
    double s = 0.0;
    for (size_t i = 0; i < l->n; i++)
        if (l->log[i].legal) s += l->log[i].cost_chunks;
    return s;
}

void px_tape_ledger_free(PXTapeAttentionLedger *l)
{
    free(l->log);
    l->log = NULL; l->n = l->cap = 0;
}

/* ---- arrangement fold + invariant (dwelling) — types in header - */

static void pos_fold(void *acc, const PXTapeEntry *e)
{
    PXTapePosTable *p = acc;
    if (strcmp(e->kind, "layout.move") != 0) return;
    /* payload arrives as compact JSON: {"name":"search","x":3,"y":7} */
    const char *s = e->payload;
    char name[32] = { 0 };
    double x = 0, y = 0;
    const char *q = strstr(s, "\"name\"");
    if (q) {
        q = strchr(q + 6, ':') + 1;
        while (*q == ' ' || *q == '"') q++;
        size_t i = 0;
        while (*q && *q != '"' && i < sizeof name - 1) name[i++] = *q++;
    }
    const char *qx = strstr(s, "\"x\"");
    if (qx) x = strtod(strchr(qx + 3, ':') + 1, NULL);
    const char *qy = strstr(s, "\"y\"");
    if (qy) y = strtod(strchr(qy + 3, ':') + 1, NULL);

    for (size_t i = 0; i < p->n; i++)
        if (strcmp(p->rows[i].name, name) == 0) {
            p->rows[i].x = x; p->rows[i].y = y; p->rows[i].set = true;
            return;
        }
    if (p->n < 16) {
        strcpy(p->rows[p->n].name, name);
        p->rows[p->n].x = x; p->rows[p->n].y = y;
        p->rows[p->n].set = true;
        p->n++;
    }
}

void px_tape_fold_positions(const PXTape *t, PXTapePosTable *out)
{
    out->n = 0;
    px_tape_fold(t, pos_fold, out, 0, 0);
}

bool px_tape_arrangement_invariant(const PXTape *t, const PXTapePosTable *manual,
                              PXTapePosPair *overlaps, size_t max_ov,
                              size_t *n_ov)
{
    PXTapePosTable derived;
    px_tape_fold_positions(t, &derived);
    bool consistent = (derived.n == manual->n);
    if (consistent)
        for (size_t i = 0; i < manual->n; i++)
            if (strcmp(derived.rows[i].name, manual->rows[i].name) != 0
                || derived.rows[i].x != manual->rows[i].x
                || derived.rows[i].y != manual->rows[i].y) {
                consistent = false; break;
            }
    *n_ov = 0;
    for (size_t i = 0; i < manual->n; i++)
        for (size_t j = i + 1; j < manual->n; j++)
            if (fabs_v6(manual->rows[i].x - manual->rows[j].x) < 1.0
                && fabs_v6(manual->rows[i].y - manual->rows[j].y) < 1.0
                && *n_ov < max_ov) {
                overlaps[*n_ov].a = manual->rows[i].name;
                overlaps[*n_ov].b = manual->rows[j].name;
                (*n_ov)++;
            }
    return consistent;
}

/* Registered latent defect (from the parent): fold honors only the
 * update semantics (name unchanged, position changed); a new layout
 * object (new name) inserts a new row. The arrangement table compares
 * in fold order (dictionary-stable, seq monotone => order fixed).
 */
