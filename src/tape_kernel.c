/* tape_kernel.c — v6 地层的带式内核（ADR-0052 Decision 1/2）
 * =====================================================================
 * Lineage：本文件提升自 conv/tape/c/tape_kernel.c @ commit 058c77b
 * （ADR-0052 的 promotion-copy：隔离区原腿冻结为证据仪器，不删
 * 不改；此处是 v6_ 符号重打版的同一内核——py 对照注释保留
 * PY:Lxx 行号）。任何与母本的 diff 必须由本头部的 lineage 说明
 * 解释（ADR-0052 Refutation 2）。
 *
 * 与母本的登记差异（全部由 ADR-0052 Decision 1 许可）：
 *   1. 符号族 tape_ 前缀（Tape、Entry 等）改为 v6_ 前缀（V6Tape、
 *      V6Entry 等）——差动二进制同链两核的零碰撞要求；
 *   2. 文件头与隔离条款注释改写为 v6 地层条款（ADR-0052 的
 *      自持 Makefile、根构建零感知纪律——与 v5 同形）；
 *   3. 逻辑逐行未动：协议/入带/游标/why/fold/LOD/账本/排列与
 *      母本字节对应（由定律电池与差动门共同把守）。
 *
 * C17 + stdlib。母本：conv/tape/tape_kernel.py（可执行规格）。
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

jmp_buf v6_fail_jmp;
const char *v6_fail_msg = NULL;

void v6_tape_fail(const char *msg)
{
    v6_fail_msg = msg;
    longjmp(v6_fail_jmp, 1);
}

static double fabs_v6(double x) { return x < 0 ? -x : x; }

/* ---------------------------------------------------------------- */
/* §0 物理常数（与 Python PHYSICS 字典一字不改）                    */
/* ---------------------------------------------------------------- */

const V6Physics V6_PHYSICS = {
    .cycle_ms = 70,
    .direct_ms = 100.0,
    .flow_ms = 1000.0,
    .attention_ms = 10000.0,
    .human_bits_per_sec = 10,
    .working_memory_chunks = 4,
};

/* ---------------------------------------------------------------- */
/* §1 Tape 本体：append-only 数组 + 游标                            */
/* ---------------------------------------------------------------- */

void v6_tape_init(V6Tape *t, const char *name, V6Protocol *proto)
{
    memset(t, 0, sizeof *t);
    t->name = name ? name : "main";
    t->entries = NULL; t->n = 0; t->cap = 0;
    t->cursor = 0;            /* "现在"：0 = 空带（黎明前） */
    t->clock_ms = 0.0;        /* 投影钟 */
    t->proto = proto;
}

void v6_tape_free(V6Tape *t)
{
    for (size_t i = 0; i < t->n; i++) {
        if (strcmp(t->entries[i].kind, V6_GAP_KIND) != 0)
            free((void *)t->entries[i].kind);   /* gap 的 kind 是静态串 */
        free((void *)t->entries[i].payload);
        free((void *)t->entries[i].just);
    }
    free(t->entries);
    t->entries = NULL; t->n = t->cap = 0;
}

Seq v6_tape_head(const V6Tape *t)
{
    return t->n ? t->entries[t->n - 1].seq : 0;
}

size_t v6_tape_len(const V6Tape *t)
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
/* §2 合法性：对弈契约的 check —— 单边承诺律                        */
/* ---------------------------------------------------------------- */

static V6Outcome proto_step(V6Protocol *p, bool actor_is_human,
                            const char *kind)
{
    V6Outcome o = { true, NULL };
    if (p->i >= p->nsteps)
        return (V6Outcome){ false, "protocol exhausted" };
    const V6Step *st = &p->steps[p->i];
    bool mover_human = (st->guard == 'H');
    if (mover_human != actor_is_human) {
        o = (V6Outcome){ false, "turn violation" };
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

V6Outcome v6_session_step(V6Protocol *p, bool human, const char *kind)
{
    return proto_step(p, human, kind);
}

/* ================================================================ */
/* §3b 会话类型完整形：分支（⊕/&）+ 递归（μ）——tape_st.py 的 C 面 */
/* ================================================================ */

V6Proto *v6_p_nil(void)
{
    V6Proto *p = calloc(1, sizeof *p);
    if (!p) abort();
    p->tag = V6_P_NIL;
    return p;
}
V6Proto *v6_p_send(const char *kind, V6Proto *cont)
{
    V6Proto *p = calloc(1, sizeof *p);
    if (!p) abort();
    p->tag = V6_P_SEND; p->kind = kind; p->cont = cont;
    return p;
}
V6Proto *v6_p_recv(const char *kind, V6Proto *cont)
{
    V6Proto *p = calloc(1, sizeof *p);
    if (!p) abort();
    p->tag = V6_P_RECV; p->kind = kind; p->cont = cont;
    return p;
}
V6Proto *v6_p_choose(V6Proto *l, V6Proto *r)
{
    V6Proto *p = calloc(1, sizeof *p);
    if (!p) abort();
    p->tag = V6_P_CHOOSE; p->left = l; p->right = r;
    return p;
}
V6Proto *v6_p_offer(V6Proto *l, V6Proto *r)
{
    V6Proto *p = calloc(1, sizeof *p);
    if (!p) abort();
    p->tag = V6_P_OFFER; p->left = l; p->right = r;
    return p;
}
V6Proto *v6_p_rec(const char *var, V6Proto *body)
{
    V6Proto *p = calloc(1, sizeof *p);
    if (!p) abort();
    p->tag = V6_P_REC; p->var = var; p->cont = body;
    return p;
}
V6Proto *v6_p_var(const char *name)
{
    V6Proto *p = calloc(1, sizeof *p);
    if (!p) abort();
    p->tag = V6_P_VAR; p->var = name;
    return p;
}
void v6_proto_free(V6Proto *p)
{
    if (!p) return;
    v6_proto_free(p->cont); v6_proto_free(p->left); v6_proto_free(p->right);
    free(p);
}

/* 对偶：!↔?，⊕↔&——应答方视角的同一对话（Honda 1993）*/
V6Proto *v6_proto_dual(V6Proto *p)
{
    if (!p) return NULL;
    switch (p->tag) {
    case V6_P_NIL:   return v6_p_nil();
    case V6_P_SEND:  return v6_p_recv(p->kind, v6_proto_dual(p->cont));
    case V6_P_RECV:  return v6_p_send(p->kind, v6_proto_dual(p->cont));
    case V6_P_CHOOSE:
        /* ⊕ 的对偶是 &：发起方的选择变应答方的供选 */
        return v6_p_offer(v6_proto_dual(p->left), v6_proto_dual(p->right));
    case V6_P_OFFER:
        return v6_p_choose(v6_proto_dual(p->left), v6_proto_dual(p->right));
    case V6_P_REC:   return v6_p_rec(p->var, v6_proto_dual(p->cont));
    case V6_P_VAR:   return v6_p_var(p->var);
    }
    return NULL;
}

/* ---- 编译：AST → 线性步 + 哨兵 + 回跳表 ------------------------ */

#define V6_MAX_UNROLL 64

/* 编译上下文：动态数组的 steps/choice_at/loops + env（变量绑定，
 * 教育级小容量）*/
typedef struct {
    V6Step *steps; int nsteps, cap;
    int    *choice_at_sent, *choice_at_br0, *choice_at_br1; int nchoice, ccap;
    int    *loop_at, *loop_to; int nloops, lcap;
} Ctx;

static void ctx_add_step(Ctx *c, char guard, const char *kind)
{
    if (c->nsteps == c->cap) {
        c->cap = c->cap ? c->cap * 2 : 16;
        V6Step *grown = realloc(c->steps, (size_t)c->cap * sizeof(V6Step));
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

static void linearize(Ctx *c, const V6Proto *p, int depth, int entry);
static int is_sentinel(const char *k);   /* 前置：compile 尾部判哨兵 */

static void linearize(Ctx *c, const V6Proto *p, int depth, int entry)
{
    if (depth > V6_MAX_UNROLL) {
        ctx_add_step(c, 'X', dup_str("\u00abunroll-exceeded\u00bb"));
        return;
    }
    switch (p ? p->tag : V6_P_NIL) {
    case V6_P_NIL:
        if (entry >= 0) {
            ctx_add_step(c, 'X', dup_str("\u00abend\u00bb"));
            ctx_add_loop(c, c->nsteps - 1, entry);
        }
        return;
    case V6_P_VAR: {
        if (p->var[0] == '\0') return;
        /* Var 尾位：⟨loop L⟩ 回跳哨兵（有 entry 时）。
         * 哨兵串自持（栈 buf 生成后 dup——首版把栈地址存进
         * steps，编译返回后读悬垂（ASAN 抓的 stack-use-after-
         * return），如实登记）。*/
        if (entry >= 0) {
            char buf[40];
            snprintf(buf, sizeof buf, "\u00abloop %s\u00bb", p->var);
            /* 当场自持：栈 buf 生成后立即 dup（哨兵 guard='X'
             * 标记已自持——编译尾部的统一 dup 循环跳过 'X' 步）*/
            ctx_add_step(c, 'X', dup_str(buf));
            ctx_add_loop(c, c->nsteps - 1, entry);
        }
        return;
    }
    case V6_P_REC: {
        /* μX.P：body 起点为回跳锚。教育级限制同母本：X 只出现在
         * 尾位——Var 线性化时发 ⟨loop X⟩ 哨兵回跳到 entry
         * （C 面的变量解析由 loops 表承担，环境查找不需要）。*/
        int body_start = c->nsteps;
        linearize(c, p->cont, depth + 1, entry < 0 ? body_start : entry);
        return;
    }
    case V6_P_SEND:
        ctx_add_step(c, 'H', p->kind);
        linearize(c, p->cont, depth, entry);
        return;
    case V6_P_RECV:
        ctx_add_step(c, 'M', p->kind);
        linearize(c, p->cont, depth, entry);
        return;
    case V6_P_CHOOSE:
    case V6_P_OFFER: {
        int i = c->nsteps;
        ctx_add_step(c, p->tag == V6_P_CHOOSE ? 'H' : 'M',
                     dup_str("\u00abchoice\u00bb"));
        int b0 = c->nsteps;
        linearize(c, p->left, depth, i);
        int b1 = c->nsteps;
        linearize(c, p->right, depth, i);
        ctx_add_choice(c, i, b0, b1);
        return;
    default:
        /* The tag domain is closed (V6ProtoTag's enum) and the NIL
         * arm covers p == NULL; the default arm makes the coverage
         * explicit for -warnings-as-errors (a corrupt tag fails the
         * kernel rather than falling through silently). */
        v6_tape_fail("unknown protocol tag in linearize");
        return;
    }
    }
}

V6Protocol *v6_proto_compile(const V6Proto *p)
{
    Ctx c = {0};
    linearize(&c, p, 0, -1);
    V6Protocol *sp = malloc(sizeof *sp);
    if (!sp) abort();
    sp->steps = c.steps; sp->nsteps = c.nsteps; sp->i = 0;
    /* 扩展态转移（哨兵下标→支起点/回跳目标；线性协议两项为 0）*/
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
    /* kind 字符串借用 AST（owned_kinds=false——AST 必须先于
     * protocol 释放）；哨兵串（«choice» 等）是本函数栈上生成
     * 的——编译期持有转移到 sp：把哨兵也 dup。为教育级简明：
     * 全部 kind 在编译产物里 dup（自持生命周期，free 顺序解耦）。
     *
     * 例外（ASan 首跑发现——ADR-0061 P2a，2026-12-12）：«choice»
     * 哨兵在 linearize 内【已当场 dup 自持】，但其 guard 是
     * 'H'/'M'（非 'X'，与 «end»/«loop X» 不同），本循环若再
     * dup 并覆盖指针，原 11B 串悬垂——每含 choice 的协议泄一
     * 个。修：哨兵步一律跳过（is_sentinel），与 'X' 步同待遇，
     * 由 v6_protocol_free 统一释放。*/
    for (int i = 0; i < sp->nsteps; i++)
        if (sp->steps[i].guard != 'X' && !is_sentinel(sp->steps[i].kind))
            sp->steps[i].kind = dup_str(sp->steps[i].kind);
    sp->owned_kinds = true;
    return sp;
}

/* 哨兵步判定（kind 以 « 开头）*/
static int is_sentinel(const char *k) {
    return (unsigned char)k[0] == 0xC2;   /* « 的 UTF-8 首字节 */
}

/* 分支感知步进：⟨choice⟩ 选支 + 哨兵回跳 + 嵌套下钻 */
V6Outcome v6_session_step_ext(V6Protocol *p, bool human,
                              const char *kind)
{
    for (int hop = 0; hop < 64; hop++) {
        int i = p->i;
        if (i >= p->nsteps)
            return (V6Outcome){ false, "protocol exhausted" };
        const V6Step *st = &p->steps[i];
        const char *expected = st->kind;

        if (is_sentinel(expected) && strcmp(expected, "\u00abchoice\u00bb") == 0) {
            bool mover_human = (st->guard == 'H');
            if (mover_human != human)
                return (V6Outcome){ false, "turn violation at choice" };
            /* 哨兵下标 → 两支起点 */
            for (int k = 0; k < p->nchoice; k++) {
                if (p->choice_at[3*k] != i) continue;
                int cand[2] = { p->choice_at[3*k+1], p->choice_at[3*k+2] };
                for (int b = 0; b < 2; b++) {
                    int j = cand[b];
                    int hops = 0;
                    /* 嵌套 choice 下钻：支首步若又是 ⟨choice⟩，
                     * 沿表找首个 kind 匹配的真实步 */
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
                        p->i = j + 1;              /* 消费支首步 */
                        return (V6Outcome){ true, NULL };
                    }
                }
            }
            return (V6Outcome){ false, "kind not offered at choice" };
        }

        if (is_sentinel(expected) &&
            (strcmp(expected, "\u00abend\u00bb") == 0 ||
             strncmp(expected, "\u00abloop ", 7) == 0)) {
            /* 回跳：⟨loop⟩→体起点；⟨end⟩→最近 choice 点 */
            int target = -1;
            for (int k = 0; k < p->nloops; k++)
                if (p->loops[2*k] == i) { target = p->loops[2*k+1]; break; }
            if (target < 0) {                    /* 顶层 Nil：自然终止 */
                p->i = p->nsteps;
                return (V6Outcome){ false, "protocol exhausted "
                                            "(branch completed)" };
            }
            p->i = target;
            continue;
        }

        if (is_sentinel(expected))               /* ill-formed 哨兵 */
            return (V6Outcome){ false, "design sentinel (ill-formed)" };

        bool mover_human = (st->guard == 'H');
        if (mover_human != human)
            return (V6Outcome){ false, "turn violation" };
        if (strcmp(expected, kind) != 0)
            return (V6Outcome){ false, "kind mismatch" };
        p->i++;
        return (V6Outcome){ true, NULL };
    }
    return (V6Outcome){ false, "sentinel loop exceeded 64 hops" };
}

/* drag 协议：H press, M ack, H sample, M ack, H commit, M ack */
V6Protocol *v6_protocol_drag(void)
{
    V6Protocol *p = malloc(sizeof *p);
    if (!p) abort();
    p->nsteps = 6;
    p->i = 0;
    p->steps = malloc(6 * sizeof(V6Step));
    static const char *drag[][2] = {
        { "H", "gesture.press" }, { "M", "gesture.ack" },
        { "H", "gesture.sample" }, { "M", "gesture.ack" },
        { "H", "gesture.commit" }, { "M", "gesture.ack" },
    };
    for (int i = 0; i < 6; i++) {
        p->steps[i].guard = drag[i][0][0];
        p->steps[i].kind = dup_str(drag[i][1]);
    }
    p->choice_at = NULL; p->nchoice = 0;   /* 线性协议：扩展态零值 */
    p->loops = NULL; p->nloops = 0;
    p->owned_kinds = true;                 /* drag 构造器 dup 拥有 */
    return p;
}

void v6_protocol_free(V6Protocol *p)
{
    if (!p) return;
    /* 所有权规则（统一后）：guard=='X' 的哨兵步与全部真实步
     * 都【当场 dup 自持】（linearize 内生成即 dup；编译尾部的
     * 统一 dup 循环只处理非 'X' 的真实 kind）；owned_kinds
     * 在 drag 构造器与编译产物都为 true——free 路径单一。*/
    free(p->choice_at);
    free(p->loops);
    if (p->owned_kinds)
        for (int i = 0; i < p->nsteps; i++)
            free((void *)p->steps[i].kind);
    free(p->steps);
    free(p);
}

/* ---------------------------------------------------------------- */
/* §3 入带：O(1)，单边承诺律落点                                   */
/* ---------------------------------------------------------------- */

static void ensure_just(const V6Tape *t, const Seq *just, int nj)
{
    for (int i = 0; i < nj; i++)
        if (just[i] > v6_tape_head(t))
            v6_tape_fail("justification seq out of range");
}

/* 人条目：无条件入带；未获许可 → kind=__gap__，reason 显式可见。
 * 返回 gap_reason（NULL = 无缝隙）。 */
const char *v6_tape_append(V6Tape *t, const char *kind,
                           const char *payload_json,
                           const Seq *just, int njust,
                           V6Actor actor)
{
    V6Entry e;
    memset(&e, 0, sizeof e);
    e.seq = v6_tape_head(t) + 1;
    e.kind = dup_str(kind);           /* 入带即拷贝：条目自持生命周期 */
    e.payload = dup_str(payload_json ? payload_json : "{}");
    e.njust = njust;
    e.just = malloc((njust ? njust : 1) * sizeof(Seq));
    if (!e.just) abort();
    for (int i = 0; i < njust; i++) e.just[i] = just[i];
    e.actor = actor;
    e.wall_ms = now_ms();

    ensure_just(t, just, njust);

    const char *gap_reason = NULL;
    if (actor == V6_ACTOR_HUMAN) {
        if (t->proto) {
            V6Outcome out = v6_session_step_ext(t->proto, true, kind);
            if (!out.ok) {
                gap_reason = out.reason;
                /* gap 化：条目以 __gap__ 落带，reason 编进 payload
                 * JSON（{"expected":...}），保持「缝隙可见可统计」。 */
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
                e.kind = V6_GAP_KIND;
            }
        }
    } else {
        /* 机器条目：先过协议（机器承诺过守法）。统一走分支
         * 感知步进机：线性协议无哨兵步，行为与 proto_step 一致；
         * 编译产物（带 ⟨choice⟩ 哨兵）由它正确选支。*/
        if (t->proto) {
            V6Outcome out = v6_session_step_ext(t->proto, false, kind);
            if (!out.ok) {
                /* The entry never enters the band — its dup'd kind and
                 * payload are not the band's to own (the leak the
                 * clang-analyzer found when this file became a shipping
                 * source under Static's -warnings-as-errors). */
                free((void *)e.kind);
                free((void *)e.payload);
                free(e.just);
                v6_tape_fail(out.reason ? out.reason : "illegal entry");
            }
        }
    }

    /* gap 化后的 e.kind 指向字面量 V6_GAP_KIND——不能 free。对非 gap
     * 条目 e.kind 是堆拷贝。gap 条目照常入带，kind 静态、payload 堆。*/
    if (t->n == t->cap) {
        t->cap = t->cap ? t->cap * 2 : 64;
        V6Entry *grown = realloc(t->entries, (size_t)t->cap * sizeof(V6Entry));
        if (!grown) abort();
        t->entries = grown;
    }
    t->entries[t->n++] = e;
    t->cursor = e.seq;       /* 入带即"现在"推进 */
    return gap_reason;       /* reason 指向协议静态串（非池化，合法）*/
}

/* ---------------------------------------------------------------- */
/* §4 游标：undo / redo / seek（时间契约）                          */
/* ---------------------------------------------------------------- */

/* ---------------------------------------------------------------- */
/* §4b 带尾压缩 + 快照锚定查询（ADR-0051 证伪标准 4 的机制；
 * Python 母本 Tape.compact / tape_periodic.latest_snapshot_before
 * 的 C 面。契约见头文件。）                                        */
/* ---------------------------------------------------------------- */

long v6_tape_compact(V6Tape *t, long keep,
                     const char *snapshot_kind,
                     const char *snapshot_payload_json)
{
    Seq head = v6_tape_head(t);
    if ((long)head <= keep)
        return 0;                      /* 9e 幂等：窗口未满零折叠 */
    if (t->cursor != head)
        v6_tape_fail("compact requires cursor == head — "
                     "compaction may not cut 'now'");
    long cut = (long)head - keep;

    /* 新本体：快照（seq=1, just=(cut,)）+ 保留窗口重编号 2..N */
    size_t nkept = t->n - (size_t)cut;
    V6Entry *ne = malloc((nkept + 1) * sizeof(V6Entry));
    if (!ne) abort();

    V6Entry snap;
    memset(&snap, 0, sizeof snap);
    snap.seq = 1;
    snap.kind = dup_str(snapshot_kind);
    snap.payload = dup_str(snapshot_payload_json ? snapshot_payload_json : "{}");
    snap.njust = 1;
    snap.just = malloc(sizeof(Seq));
    if (!snap.just) abort();
    snap.just[0] = (Seq)cut;           /* 被折叠段末 */
    snap.actor = V6_ACTOR_HUMAN;
    snap.wall_ms = 0.0;
    ne[0] = snap;

    for (size_t i = 0; i < nkept; i++) {
        const V6Entry *old = &t->entries[(size_t)cut + i];
        V6Entry e;
        memset(&e, 0, sizeof e);
        e.seq = (Seq)(i + 2);
        e.kind = dup_str(old->kind);
        e.payload = dup_str(old->payload);
        e.njust = old->njust;
        e.just = malloc((e.njust ? e.njust : 1) * sizeof(Seq));
        if (!e.just) abort();
        for (int j = 0; j < old->njust; j++) {
            Seq orig = old->just[j];
            e.just[j] = (orig <= (Seq)cut) ? 1     /* 跨段 → 快照 */
                                          : orig - (Seq)cut + 1;
        }
        e.actor = old->actor;
        e.wall_ms = old->wall_ms;
        ne[i + 1] = e;
    }

    /* 释放旧本体（快照/重编号条目已自持拷贝） */
    for (size_t i = 0; i < t->n; i++) {
        if (strcmp(t->entries[i].kind, V6_GAP_KIND) != 0)
            free((void *)t->entries[i].kind);
        free((void *)t->entries[i].payload);
        free((void *)t->entries[i].just);
    }
    free(t->entries);

    /* 原子提交：一次换本体 */
    t->entries = ne;
    t->n = nkept + 1;
    t->cap = nkept + 1;
    t->cursor = (Seq)(nkept + 1);     /* 游标落带尾（9a） */
    return cut;
}

const V6Entry *v6_tape_snapshot_before(const V6Tape *t, Seq seq,
                                        const char *snapshot_kind)
{
    /* 二分：最后一个 seq <= 探针 的下标，再回看最近快照（真
     * 窗口内回扫——Python 母本第三版教训：快照不在中点上就漏记）*/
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

void v6_tape_seek(V6Tape *t, Seq seq)
{
    if (seq > v6_tape_head(t))
        v6_tape_fail("cannot seek future seq");
    t->cursor = seq > 0 ? seq : 0;
}

/* 倒带一步：游标回退到上一条目（seq 从 1 起，带内下标 = seq-1）。
 * 黎明前（游标 ≤1）→ 游标归 0。线性带真实语义（母本登记）：
 * 倒带后 append 不丢弃旧未来——旧未来保持在带内，成为游标右侧
 * 的可见历史，新条目叠在其上（线性带，无分叉）。 */
Seq v6_tape_undo(V6Tape *t)
{
    if (t->n == 0 || t->cursor == 0) { t->cursor = 0; return 0; }
    if (t->cursor <= 1) { t->cursor = 0; return 0; }  /* 黎明前 */
    t->cursor -= 1;
    return t->cursor;
}

Seq v6_tape_redo(V6Tape *t)
{
    if (t->cursor >= v6_tape_head(t)) return 0;   /* 无未来可走 */
    t->cursor += 1;
    return t->cursor;
}

size_t v6_tape_gaps(const V6Tape *t, Seq *out, size_t max_out)
{
    size_t g = 0;
    for (size_t i = 0; i < t->n; i++) {
        if (g == max_out) break;              /* 输出已满：仅计数 */
        const char *k = t->entries[i].kind;
        if (k[0] == '_' && k[1] == '_' && k[2] == 'g' &&
            strcmp(k, V6_GAP_KIND) == 0)
            out[g++] = t->entries[i].seq;
    }
    return g;               /* 返回值可超出 max_out（溢出截断）*/
}

/* ---------------------------------------------------------------- */
/* §5 why：辩护链回溯（对弈契约）                                   */
/* ---------------------------------------------------------------- */

size_t v6_tape_why(const V6Tape *t, Seq seq, Seq *chain, size_t max_n)
{
    size_t n = 0;
    Seq seen[64]; size_t nseen = 0;
    Seq cur = seq;
    while (cur && cur <= v6_tape_head(t)) {
        bool dup = false;
        for (size_t i = 0; i < nseen; i++) if (seen[i] == cur) dup = true;
        if (dup) break;
        if (nseen < 64) seen[nseen++] = cur;
        const V6Entry *e = &t->entries[cur - 1];
        if (n < max_n) chain[n] = e->seq;
        n++;
        if (e->njust == 0) break;
        cur = e->just[0];
    }
    /* 原地反转（母本 chain.reverse 的对应）*/
    for (size_t i = 0; i < n / 2 && i < max_n; i++) {
        Seq tmp = chain[i]; chain[i] = chain[n - 1 - i]; chain[n - 1 - i] = tmp;
    }
    return n;
}

/* ---------------------------------------------------------------- */
/* §6 fold：显现 = f(存在, 现在)——序号窗口                          */
/* ---------------------------------------------------------------- */

/* 通用条目投影器：acc 交给回调。窗口语义：until 缺省 = cursor；
 * since 缺省 = 0；条目须 seq <= end 且 > start。*/
void v6_tape_fold(const V6Tape *t, V6FoldFn fn, void *acc,
                  Seq until, Seq since)
{
    Seq end = (until == 0) ? t->cursor : until;
    if (end > t->cursor) end = t->cursor;
    Seq start = since;
    /* 窗口直取（ADR-0059 优化 1）：since 独占、end 含端；带是
     * seq 连续的（下标 i 持 seq i+1），窗口的数组区间可从 seq 值
     * 直接换算，无须从带首线性扫到窗口才起判。保守夹取维持旧
     * 实现对越界 since/end 的行为（窗口为空时一次也不回调）。*/
    size_t lo = (start < t->n) ? (size_t)start : t->n;   /* seq>start ⇒ 下标>=start */
    size_t hi = (end <= t->n) ? (size_t)end : t->n;      /* seq<=end ⇒ 下标<end   */
    for (size_t i = lo; i < hi; i++)
        fn(acc, &t->entries[i]);
}

/* ---------------------------------------------------------------- */
/* §7 LOD 阶梯 + 帧预算（帧神圣律）                                 */
/* ---------------------------------------------------------------- */

V6Lod v6_budget_decide(const V6FrameBudget *b, double cost_ms)
{
    if (cost_ms <= b->budget_ms) return V6_LOD_FULL;
    if (b->policy == V6_PERMISSIVE) return V6_LOD_FULL;
    double r = cost_ms / b->budget_ms;
    if (r <= 1.5) return V6_LOD_REDUCED;
    if (r <= 3.0) return V6_LOD_SKELETAL;
    return V6_LOD_STALE;
}

bool v6_frame_honored(const V6Frame *f)
{
    return f->cost_ms <= f->budget_ms || f->lod != V6_LOD_FULL;
}

V6Frame v6_physical_contract(const V6Tape *t, double cost_ms,
                             const V6FrameBudget *b)
{
    V6Frame f;
    f.seq = t->cursor;
    f.wall_ms = t->clock_ms;
    f.cost_ms = cost_ms;
    f.lod = v6_budget_decide(b, cost_ms);
    f.budget_ms = b->budget_ms;
    f.on_time = (cost_ms <= b->budget_ms);
    return f;
}

/* ---------------------------------------------------------------- */
/* §8 注意力账本（栖居契约）                                       */
/* ---------------------------------------------------------------- */

void v6_ledger_init(V6AttentionLedger *l, double budget_chunks)
{
    l->budget_chunks = budget_chunks;
    l->n = 0; l->cap = 16;
    l->log = malloc(l->cap * sizeof(V6AttentionEvent));
    if (!l->log) abort();
}

V6AttentionEvent *v6_ledger_bill(V6AttentionLedger *l, Seq seq,
                                 const char *label, double cost_chunks,
                                 bool at_boundary)
{
    if (l->n == l->cap) {
        l->cap *= 2;
        V6AttentionEvent *grown =
            realloc(l->log, (size_t)l->cap * sizeof(V6AttentionEvent));
        if (!grown) abort();
        l->log = grown;
    }
    V6AttentionEvent *ev = &l->log[l->n++];
    ev->seq = seq;
    ev->label = label;    /* 借用调用方静态串 */
    ev->cost_chunks = cost_chunks;
    ev->legal = at_boundary;
    return ev;
}

size_t v6_ledger_overdrafts(const V6AttentionLedger *l,
                            const V6AttentionEvent **out, size_t max_out)
{
    size_t n = 0;
    for (size_t i = 0; i < l->n && n < max_out; i++)
        if (!l->log[i].legal) out[n++] = &l->log[i];
    return n;
}

double v6_ledger_outstanding(const V6AttentionLedger *l)
{
    double s = 0.0;
    for (size_t i = 0; i < l->n; i++)
        if (l->log[i].legal) s += l->log[i].cost_chunks;
    return s;
}

void v6_ledger_free(V6AttentionLedger *l)
{
    free(l->log);
    l->log = NULL; l->n = l->cap = 0;
}

/* ---- 排列折叠 + 排列不变量（栖居契约）——类型见头文件 ---- */

static void pos_fold(void *acc, const V6Entry *e)
{
    V6PosTable *p = acc;
    if (strcmp(e->kind, "layout.move") != 0) return;
    /* payload 以紧凑 JSON 文本传入：{"name":"search","x":3,"y":7} */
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

void v6_fold_positions(const V6Tape *t, V6PosTable *out)
{
    out->n = 0;
    v6_tape_fold(t, pos_fold, out, 0, 0);
}

bool v6_arrangement_invariant(const V6Tape *t, const V6PosTable *manual,
                              V6PosPair *overlaps, size_t max_ov,
                              size_t *n_ov)
{
    V6PosTable derived;
    v6_fold_positions(t, &derived);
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

/* 隐患登记（承母本）：fold 只认「name 未变而位置变」的 update 语义，
 * 新布局对象（带新名字）会插入新行。排列对照表以 fold 顺序比对
 * （字典序稳定，seq 单调 → 顺序确定）。
 */
