/* tape_kernel.h — v6 地层的公共面（ADR-0052 Decision 1）
 * v6_ 前缀：与隔离区腿（conv/tape/c，tape_ 前缀）可在同一差动
 * 二进制里共存，符号零冲突。发货核（px_）是差动参照臂，只链接，
 * 永不修改。
 */
#ifndef PLANEX_TAPE_KERNEL_H
#define PLANEX_TAPE_KERNEL_H

#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef long Seq;                 /* seq 严格单调，永不复用 */
typedef enum { V6_ACTOR_HUMAN, V6_ACTOR_MACHINE, V6_ACTOR_MERGE } V6Actor;

#define V6_GAP_KIND "__gap__"

/* 物理常数（E1–E3；MHP 1983 / Nielsen 1993 / Zheng & Meister 2025）*/
typedef struct {
    int cycle_ms; double direct_ms, flow_ms, attention_ms;
    int human_bits_per_sec, working_memory_chunks;
} V6Physics;
extern const V6Physics V6_PHYSICS;

/* ---- 条目：整个框架的唯一基岩对象 ---- */
typedef struct {
    Seq seq;
    const char *kind;        /* 借用字符串（gap 条目指向静态字面量）*/
    const char *payload;     /* 紧凑 JSON 文本 */
    Seq *just;               /* 辩护指针数组（条目自持拷贝）*/
    int njust;
    V6Actor actor;
    double wall_ms;
} V6Entry;

/* ---- check() 的两值结果 ---- */
typedef struct { bool ok; const char *reason; } V6Outcome;

/* ---- 会话类型（Honda 1993 谱系教育级完整形：分支 + 递归）----
 * 协议代数  P ::= ε | !a.P | ?a.P | P⊕P | P&P | μX.P | X
 * 编译为线性步进机 + 两张表：
 *   ⟨choice⟩ 哨兵步 + choice_at[i]→支起点下标数组（分支点）
 *   ⟨end⟩/⟨loop L⟩ 哨兵步 + loops[i]→回跳目标（支终重选/尾递归回环）
 * 内核类型不变（线性 steps 数组），步进机升级为分支感知——
 * tape 的 gap 化路径零改动（单边承诺律不动）。 */
typedef struct { char guard; const char *kind; } V6Step;
typedef struct {
    V6Step *steps; int nsteps; int i;
    /* 分支/递归编译的扩展态（线性协议两项为 0/NULL）*/
    int  *choice_at;        /* [哨兵步下标] → 支起点（嵌套展开）*/
    int  nchoice;           /* 哨兵 ⟨choice⟩ 步数（扩展态长度）*/
    int  *loops;            /* [哨兵步下标] → 回跳目标 */
    int  nloops;
    bool owned_kinds;        /* drag 构造器 dup 拥有 kind（true）；
                             * 编译产物借用 AST 的串（false——AST
                             * 必须先于 protocol 释放，借用合法）*/
} V6Protocol;

/* 协议代数 AST（C 面：节点 tag + 子域） */
typedef enum {
    V6_P_NIL, V6_P_SEND, V6_P_RECV,
    V6_P_CHOOSE, V6_P_OFFER, V6_P_REC, V6_P_VAR
} V6ProtoTag;
typedef struct V6Proto V6Proto;
struct V6Proto {
    V6ProtoTag tag;
    const char *kind;        /* SEND/RECV 的动作 kind */
    const char *var;         /* REC 绑定名 / VAR 引用名 */
    V6Proto *cont;           /* SEND/RECV/REC 的续体 */
    V6Proto *left, *right;   /* CHOOSE/OFFER 两支 */
};

/* AST 构造器（零依赖工厂；freed by v6_proto_free）*/
V6Proto *v6_p_nil(void);
V6Proto *v6_p_send(const char *kind, V6Proto *cont);
V6Proto *v6_p_recv(const char *kind, V6Proto *cont);
V6Proto *v6_p_choose(V6Proto *l, V6Proto *r);
V6Proto *v6_p_offer(V6Proto *l, V6Proto *r);
V6Proto *v6_p_rec(const char *var, V6Proto *body);
V6Proto *v6_p_var(const char *name);
void      v6_proto_free(V6Proto *p);

/* 对偶（duality）：!↔?, ⊕↔&——应答方视角的同一对话 */
V6Proto *v6_proto_dual(V6Proto *p);

/* 编译：AST → 分支感知线性 V6Protocol（哨兵 + 回跳表）*/
V6Protocol *v6_proto_compile(const V6Proto *p);
void v6_protocol_free(V6Protocol *p);          /* 原 API 保留 */

V6Protocol *v6_protocol_drag(void);            /* 线性 drag（旧例保留）*/
V6Outcome v6_session_step(V6Protocol *p, bool human, const char *kind);
void v6_protocol_free(V6Protocol *p);

/* 分支感知协议的步进（tape_st.step_ext 的 C 面）：⟨choice⟩ 选支
 * + 哨兵回跳（⟨loop⟩→体起点 / ⟨end⟩→choice 点）+ 嵌套 choice
 * 下钻；64 跳上限（防病态协议拖死步进机）。 */
V6Outcome v6_session_step_ext(V6Protocol *p, bool human,
                              const char *kind);


/* ---- Tape 本体 ---- */
typedef struct {
    const char *name;
    V6Entry *entries;
    size_t n, cap;
    Seq cursor;              /* "现在" */
    double clock_ms;         /* 投影钟 */
    V6Protocol *proto;       /* 可 NULL */
} V6Tape;

void v6_tape_init(V6Tape *t, const char *name, V6Protocol *proto);
void v6_tape_free(V6Tape *t);
Seq v6_tape_head(const V6Tape *t);
size_t v6_tape_len(const V6Tape *t);

/* 机器违约 = 内部错误：longjmp 出（最贴近 Python 异常的 C 形）*/
#include <setjmp.h>
extern jmp_buf v6_fail_jmp;
extern const char *v6_fail_msg;
void v6_tape_fail(const char *msg);

/* 入带唯一入口。人条目未获协议许可 → kind=__gap__，
 * 返回 gap_reason（NULL = 无缝隙）。机器条目非法 → v6_tape_fail。*/
const char *v6_tape_append(V6Tape *t, const char *kind,
                            const char *payload_json,
                            const Seq *just, int njust, V6Actor actor);

void v6_tape_seek(V6Tape *t, Seq seq);
Seq v6_tape_undo(V6Tape *t);
Seq v6_tape_redo(V6Tape *t);
size_t v6_tape_gaps(const V6Tape *t, Seq *out, size_t max_out);
size_t v6_tape_why(const V6Tape *t, Seq seq, Seq *chain, size_t max_n);

typedef void (*V6FoldFn)(void *acc, const V6Entry *e);
void v6_tape_fold(const V6Tape *t, V6FoldFn fn, void *acc,
                  Seq until, Seq since);

/* ---- 带尾压缩（ADR-0051 证伪标准 4 的机制，Python 律 9 的 C 面）----
 * 契约：只在 cursor == head 时执行（悬过去的游标上压缩=时空撕裂，
 * v6_tape_fail）；快照条目 seq=1 一等公民（payload 由调用方给出，
 * 内核不猜 reducer），just=(cut,) 记被折叠段末；保留窗口重编号
 * seq 2..N、just 重指（指向被折叠段的改指快照=1，窗口内互指保
 * 相对结构）；head<=keep 幂等返回 0；原子性：任何约束不满足即
 * fail，带不变。返回被折叠的原始条目数。
 * 协议对齐：V6Tape 的协议是单活动步（proto->i），不带
 * per-seq 快照态——Python 母本的 _protocol_at 对齐在 C 面由
 * 调用方持有（C 内核无该字典），契约登记于此。 */
long v6_tape_compact(V6Tape *t, long keep,
                     const char *snapshot_kind,
                     const char *snapshot_payload_json);

/* ---- 周期快照锚定查询（tape_periodic.py 的 C 面）----
 * 带上 <= seq 的最近 snapshot_kind 条目（二分定位 + 回看，
 * 真窗口内回扫）。返回 NULL = 无锚。 */
const V6Entry *v6_tape_snapshot_before(const V6Tape *t, Seq seq,
                                        const char *snapshot_kind);

/* ---- LOD 阶梯 + 帧预算 ---- */
typedef enum { V6_LOD_STALE = 0, V6_LOD_SKELETAL = 1, V6_LOD_REDUCED = 2,
               V6_LOD_FULL = 3 } V6Lod;
typedef enum { V6_STRICT, V6_PERMISSIVE } V6Policy;
typedef struct { double budget_ms; V6Policy policy; } V6FrameBudget;
typedef struct {
    Seq seq; double wall_ms, cost_ms; V6Lod lod;
    double budget_ms; bool on_time;
} V6Frame;

V6Lod v6_budget_decide(const V6FrameBudget *b, double cost_ms);
bool v6_frame_honored(const V6Frame *f);
V6Frame v6_physical_contract(const V6Tape *t, double cost_ms,
                              const V6FrameBudget *b);

/* ---- 注意力账本 ---- */
typedef struct { Seq seq; const char *label; double cost_chunks; bool legal; }
    V6AttentionEvent;
typedef struct { V6AttentionEvent *log; size_t n, cap; double budget_chunks; }
    V6AttentionLedger;

void v6_ledger_init(V6AttentionLedger *l, double budget_chunks);
V6AttentionEvent *v6_ledger_bill(V6AttentionLedger *l, Seq seq,
                                 const char *label, double cost_chunks,
                                 bool at_boundary);
size_t v6_ledger_overdrafts(const V6AttentionLedger *l,
                            const V6AttentionEvent **out, size_t max_out);
double v6_ledger_outstanding(const V6AttentionLedger *l);
void v6_ledger_free(V6AttentionLedger *l);

/* ---- 排列（栖居契约）---- */
typedef struct { char name[32]; double x, y; bool set; } V6PosRow;
typedef struct { V6PosRow rows[16]; size_t n; } V6PosTable;
typedef struct { const char *a, *b; } V6PosPair;

void v6_fold_positions(const V6Tape *t, V6PosTable *out);
bool v6_arrangement_invariant(const V6Tape *t, const V6PosTable *manual,
                               V6PosPair *overlaps, size_t max_ov,
                               size_t *n_ov);

#ifdef __cplusplus
}
#endif
#endif /* V6_TAPE_KERNEL_H */
