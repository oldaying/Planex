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
#include <time.h>
#include <stdbool.h>

#include "v6/tape_kernel.h"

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
    return p;
}

void v6_protocol_free(V6Protocol *p)
{
    if (!p) return;
    for (int i = 0; i < p->nsteps; i++) free((void *)p->steps[i].kind);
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
            V6Outcome out = proto_step(t->proto, true, kind);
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
                e.kind = V6_GAP_KIND;
            }
        }
    } else {
        /* 机器条目：先过协议（机器承诺过守法）*/
        if (t->proto) {
            V6Outcome out = proto_step(t->proto, false, kind);
            if (!out.ok)
                v6_tape_fail(out.reason ? out.reason : "illegal entry");
        }
    }

    /* gap 化后的 e.kind 指向字面量 V6_GAP_KIND——不能 free。对非 gap
     * 条目 e.kind 是堆拷贝。gap 条目照常入带，kind 静态、payload 堆。*/
    if (t->n == t->cap) {
        t->cap = t->cap ? t->cap * 2 : 64;
        t->entries = realloc(t->entries, t->cap * sizeof(V6Entry));
        if (!t->entries) abort();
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
    for (size_t i = 0; i < t->n && g < max_out; i++)
        if (strcmp(t->entries[i].kind, V6_GAP_KIND) == 0)
            out[g++] = t->entries[i].seq;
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
    for (size_t i = 0; i < t->n; i++) {
        if (t->entries[i].seq > end) break;
        if (t->entries[i].seq > start)
            fn(acc, &t->entries[i]);
    }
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
        l->log = realloc(l->log, l->cap * sizeof(V6AttentionEvent));
        if (!l->log) abort();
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
