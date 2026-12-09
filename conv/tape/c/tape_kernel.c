/* tape_kernel.c — 带式范式参考内核的 C 端口（忠实端口，非重构）
 * =====================================================================
 * 母本：conv/tape/tape_kernel.py（可执行规格）。本端口只覆盖其
 * 活性面：Tape 本体 / 单边承诺律 + gap 化 / SessionProtocol 线性
 * 子集 / undo-redo-seek / fold 窗口 / why 辩护链 / LOD 帧预算阶梯 /
 * 注意力账本 / 排列折叠与排列不变量。
 * 刻意不移植（Python 侧零调用的死脚手架）：_protocol_at、_derived、
 * register/ForeignKindError、merge 接口预留。
 *
 * 隔离条款：本文件属于 conv/tape/ 隔离区（ADR-0035 Decision 8c 一级
 * 上移），有自带 Makefile，不接根构建、不接 CI。语言纪律：内核
 * 是推导仪器；C 腿只回答“同一套定律在部署语言里是否同样成立、
 * 物理契约的 p99 数字在 C 量级下是否守住”——证据效力问题，
 * 不是范式方向变更。
 *
 * C99 + stdlib。与 Python 母本逐条对应，注释里标 PY:Lxx。
 */

#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

/* c99 严格模式需特性宏暴露 clock_gettime/CLOCK_MONOTONIC */

#include "tape_kernel.h"

#include <setjmp.h>

jmp_buf tape_fail_jmp;
const char *tape_fail_msg = NULL;

void tape_fail(const char *msg)
{
    tape_fail_msg = msg;
    longjmp(tape_fail_jmp, 1);
}

/* fabs_p 在头文件声明（arrangement_invariant 用），此处定义 */

double fabs_p(double x) { return x < 0 ? -x : x; }

/* ---------------------------------------------------------------- */
/* §0 物理常数（与 Python PHYSICS 字典一字不改）PY:L47             */
/* ---------------------------------------------------------------- */

const TapePhysics TAPE_PHYSICS = {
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

void tape_init(Tape *t, const char *name, SessionProtocol *proto)
{
    memset(t, 0, sizeof *t);
    t->name = name ? name : "main";
    t->entries = NULL; t->n = 0; t->cap = 0;
    t->cursor = 0;            /* "现在"：0 = 空带（黎明前）PY:L215 */
    t->clock_ms = 0.0;        /* 投影钟 */
    t->proto = proto;
}

void tape_free(Tape *t)
{
    for (size_t i = 0; i < t->n; i++) {
        if (strcmp(t->entries[i].kind, GAP_KIND) != 0)
            free((void *)t->entries[i].kind);   /* gap 的 kind 是静态串 */
        free((void *)t->entries[i].payload);
        free((void *)t->entries[i].just);
    }
    free(t->entries);
    t->entries = NULL; t->n = t->cap = 0;
}

Seq tape_head(const Tape *t)                       /* PY:L226 */
{
    return t->n ? t->entries[t->n - 1].seq : 0;
}

size_t tape_len(const Tape *t)
{
    return t->n;
}

static double now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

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

Outcome proto_step(SessionProtocol *p, bool actor_is_human,
                   const char *kind)                 /* PY:L148 */
{
    Outcome o = { true, NULL };
    if (p->i >= p->nsteps)
        return (Outcome){ false, "protocol exhausted" };
    const Step *st = &p->steps[p->i];
    bool mover_human = (st->guard == 'H');
    if (mover_human != actor_is_human) {
        o = (Outcome){ false, "turn violation" };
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

Outcome session_step(SessionProtocol *p, bool human, const char *kind)
{
    return proto_step(p, human, kind);
}

/* drag 协议：H press, M ack, H sample, M ack, H commit, M ack PY:L177 */
SessionProtocol *protocol_drag(void)
{
    SessionProtocol *p = malloc(sizeof *p);
    if (!p) abort();
    p->nsteps = 6;
    p->i = 0;
    p->steps = malloc(6 * sizeof(Step));
    static const char *drag[][2] = {
        { "H", "gesture.press" }, { "M", "gesture.ack" },
        { "H", "gesture.sample" }, { "M", "gesture.ack" },
        { "H", "gesture.commit" }, { "M", "gesture.ack" },
    };
    for (int i = 0; i < 6; i++) {
        p->steps[i].guard = drag[i][0][0];
        p->steps[i].kind = dup_str(drag[i][1]);
    }
    return p;
}

void protocol_free(SessionProtocol *p)
{
    if (!p) return;
    for (int i = 0; i < p->nsteps; i++) free((void *)p->steps[i].kind);
    free(p->steps);
    free(p);
}

/* ---------------------------------------------------------------- */
/* §3 入带：O(1)，单边承诺律落点                                     */
/* ---------------------------------------------------------------- */

static void ensure_just(const Tape *t, const Seq *just, int nj)  /* PY:L255 */
{
    for (int i = 0; i < nj; i++)
        if (just[i] > tape_head(t))
            tape_fail("justification seq out of range");
}

/* 人条目：无条件入带；未获许可 → kind=__gap__，reason 显式可见。
 * PY:L283-290 的逐行对应。返回 gap_reason（NULL = 无缝隙）。 */
const char *tape_append(Tape *t, const char *kind,
                        const char *payload_json,
                        const Seq *just, int njust,
                        ActorKind actor)               /* PY:L261 */
{
    Entry e;
    memset(&e, 0, sizeof e);
    e.seq = tape_head(t) + 1;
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
    if (actor == ACTOR_HUMAN) {
        if (t->proto) {
            Outcome out = proto_step(t->proto, true, kind);
            if (!out.ok) {
                gap_reason = out.reason;
                /* gap 化：条目以 __gap__ 落带。母本 PY:L288 同时把
                 * 期望值塞进 payload；C 端口把 reason 编进 payload
                 * JSON（{"expected":...}），保持「缝隙可见可统计」。 */
                char *gp = malloc(strlen(payload_json ? payload_json : "{}")
                                  + strlen(out.reason ? out.reason : "?") + 24);
                if (!gp) abort();
                sprintf(gp, "{\"expected\":\"%s\"}",
                        out.reason ? out.reason : "?");
                free((void *)e.payload);
                e.payload = gp;
                e.kind = GAP_KIND;
            }
        }
    } else {
        /* 机器条目：先过协议（机器承诺过守法）*/
        if (t->proto) {
            Outcome out = proto_step(t->proto, false, kind);
            if (!out.ok)
                tape_fail(out.reason ? out.reason : "illegal entry");
        }
    }

    /* gap 化后的 e.kind 指向字面量 GAP_KIND——不能 free。对非 gap
     * 条目 e.kind 是堆拷贝。gap 条目照常入带，kind 静态、payload 堆。*/
    if (t->n == t->cap) {
        t->cap = t->cap ? t->cap * 2 : 64;
        t->entries = realloc(t->entries, t->cap * sizeof(Entry));
        if (!t->entries) abort();
    }
    t->entries[t->n++] = e;
    t->cursor = e.seq;       /* 入带即"现在"推进 PY:L302 */
    return gap_reason;       /* reason 指向协议静态串（非池化，合法）*/
}

/* gap 条目的 kind 是静态 GAP_KIND（不可 free），普通条目是堆拷贝。
 * tape_free 里逐条判别。*/

/* ---------------------------------------------------------------- */
/* §4 游标：undo / redo / seek（时间契约）                          */
/* ---------------------------------------------------------------- */

void tape_seek(Tape *t, Seq seq)                    /* PY:L307 */
{
    if (seq > tape_head(t))
        tape_fail("cannot seek future seq");
    t->cursor = seq > 0 ? seq : 0;
}

/* 倒带一步：线性带语义（与 Python 母本一致——注意母本 undo 语义
 * 是"回到上一条目"，且倒带后 append 不丢弃旧未来：旧未来成为
 * 游标右侧的可见历史，新条目叠在其上。PY:L313 */
/* 倒带一步：游标回退到上一条目（seq 从 1 起，带内下标 = seq-1）。
 * 与 Python 母本 PY:L313 语义一致：单条带/黎明 → 游标归 0。
 * 注意（诚实登记）：母本倒带后 append 不丢弃旧未来——旧未来保持
 * 在带内，成为游标左侧的可见历史，新条目叠在其上（线性带，
 * 无分叉）。PY:L137 的“分叉未来”注释措辞超出其断言实际所
 * 验证的内容（断言只测 fold 键集），已在 C 端口按真实语义实现。 */
Seq tape_undo(Tape *t)
{
    if (t->n == 0 || t->cursor == 0) { t->cursor = 0; return 0; }
    if (t->cursor <= 1) { t->cursor = 0; return 0; }  /* 黎明前 */
    t->cursor -= 1;
    return t->cursor;
}

Seq tape_redo(Tape *t)                              /* PY:L322 */
{
    if (t->cursor >= tape_head(t)) return 0;   /* 无未来可走 */
    t->cursor += 1;
    return t->cursor;
}

size_t tape_gaps(const Tape *t, Seq *out, size_t max_out)   /* PY:L330 */
{
    size_t g = 0;
    for (size_t i = 0; i < t->n && g < max_out; i++)
        if (strcmp(t->entries[i].kind, GAP_KIND) == 0)
            out[g++] = t->entries[i].seq;
    return g;               /* 返回值可超出 max_out（溢出截断）*/
}

/* ---------------------------------------------------------------- */
/* §5 why：辩护链回溯（对弈契约）                                   */
/* ---------------------------------------------------------------- */

size_t tape_why(const Tape *t, Seq seq, Seq *chain, size_t max_n)  /* PY:L336 */
{
    size_t n = 0;
    Seq seen[64]; size_t nseen = 0;
    Seq cur = seq;
    while (cur && cur <= tape_head(t)) {
        bool dup = false;
        for (size_t i = 0; i < nseen; i++) if (seen[i] == cur) dup = true;
        if (dup) break;
        if (nseen < 64) seen[nseen++] = cur;
        const Entry *e = &t->entries[cur - 1];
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

/* 通用条目投影器：acc 交给回调。窗口语义与 Python fold 一致：
 * until 缺省 = cursor；since 缺省 = 0；条目须 seq <= end 且 > start。*/
void tape_fold(const Tape *t, FoldFn fn, void *acc,
              Seq until, Seq since)                  /* PY:L353 */
{
    Seq end = (until == 0) ? t->cursor : until;
    if (end > t->cursor) end = t->cursor;
    Seq start = since;
    for (size_t i = 0; i < t->n; i++) {
        if (t->entries[i].seq > end) break;
        if (t->entries[i].seq > start)
            fn(acc, &t->entries[i]);
    }
}

/* ---------------------------------------------------------------- */
/* §7 LOD 阶梯 + 帧预算（帧神圣律）                                 */
/* ---------------------------------------------------------------- */

Lod budget_decide(const FrameBudget *b, double cost_ms)   /* PY:L402 */
{
    if (cost_ms <= b->budget_ms) return LOD_FULL;
    if (b->policy == PERMISSIVE) return LOD_FULL;
    double r = cost_ms / b->budget_ms;
    if (r <= 1.5) return LOD_REDUCED;
    if (r <= 3.0) return LOD_SKELETAL;
    return LOD_STALE;
}

bool frame_honored(const Frame *f)                   /* PY:L428 */
{
    return f->cost_ms <= f->budget_ms || f->lod != LOD_FULL;
}

Frame physical_contract(const Tape *t, double cost_ms,
                        const FrameBudget *b)         /* PY:L433 */
{
    Frame f;
    f.seq = t->cursor;
    f.wall_ms = t->clock_ms;
    f.cost_ms = cost_ms;
    f.lod = budget_decide(b, cost_ms);
    f.budget_ms = b->budget_ms;
    f.on_time = (cost_ms <= b->budget_ms);
    return f;
}

/* ---------------------------------------------------------------- */
/* §8 注意力账本（栖居契约）                                       */
/* ---------------------------------------------------------------- */

void ledger_init(AttentionLedger *l, double budget_chunks)   /* PY:L476 */
{
    l->budget_chunks = budget_chunks;
    l->n = 0; l->cap = 16;
    l->log = malloc(l->cap * sizeof(AttentionEvent));
    if (!l->log) abort();
}

AttentionEvent *ledger_bill(AttentionLedger *l, Seq seq,
                            const char *label, double cost_chunks,
                            bool at_boundary)        /* PY:L480 */
{
    if (l->n == l->cap) {
        l->cap *= 2;
        l->log = realloc(l->log, l->cap * sizeof(AttentionEvent));
        if (!l->log) abort();
    }
    AttentionEvent *ev = &l->log[l->n++];
    ev->seq = seq;
    ev->label = label;    /* 借用调用方静态串 */
    ev->cost_chunks = cost_chunks;
    ev->legal = at_boundary;
    return ev;
}

size_t ledger_overdrafts(const AttentionLedger *l,
                         const AttentionEvent **out, size_t max_out)
{
    size_t n = 0;
    for (size_t i = 0; i < l->n && n < max_out; i++)
        if (!l->log[i].legal) out[n++] = &l->log[i];
    return n;
}

double ledger_outstanding(const AttentionLedger *l)
{
    double s = 0.0;
    for (size_t i = 0; i < l->n; i++)
        if (l->log[i].legal) s += l->log[i].cost_chunks;
    return s;
}

void ledger_free(AttentionLedger *l)
{
    free(l->log);
    l->log = NULL; l->n = l->cap = 0;
}

/* ---- 排列折叠 + 排列不变量（栖居契约）——类型见头文件 ---- */

static void pos_fold(void *acc, const Entry *e)      /* PY:L518 */
{
    PosTable *p = acc;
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

void fold_positions(const Tape *t, PosTable *out)    /* PY:L518 */
{
    out->n = 0;
    tape_fold(t, pos_fold, out, 0, 0);
}

bool arrangement_invariant(const Tape *t, const PosTable *manual,
                           PosPair *overlaps, size_t max_ov,
                           size_t *n_ov)             /* PY:L497 */
{
    PosTable derived;
    fold_positions(t, &derived);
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
            if (fabs_p(manual->rows[i].x - manual->rows[j].x) < 1.0
                && fabs_p(manual->rows[i].y - manual->rows[j].y) < 1.0
                && *n_ov < max_ov) {
                overlaps[*n_ov].a = manual->rows[i].name;
                overlaps[*n_ov].b = manual->rows[j].name;
                (*n_ov)++;
            }
    return consistent;
}

/* 隐患登记：fold_positions 只认「name 未变而位置变」的 update 语义，
 * 新布局对象（带新名字）会插入新行——与 Python 字典累积一致。
 * 排列对照表以 fold 顺序比对（字典序稳定，seq 单调 → 顺序确定）。
 */
