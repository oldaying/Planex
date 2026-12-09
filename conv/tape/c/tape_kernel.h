/* tape_kernel.h — C 端口的公共面（与 tape_kernel.py 的活性导出对应） */
#ifndef TAPE_KERNEL_H
#define TAPE_KERNEL_H

#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef long Seq;                 /* seq 严格单调，永不复用 */
typedef enum { ACTOR_HUMAN, ACTOR_MACHINE, ACTOR_MERGE } ActorKind;

#define GAP_KIND "__gap__"

/* 物理常数（E1–E3；MHP 1983 / Nielsen 1993 / Zheng & Meister 2025）*/
typedef struct {
    int cycle_ms; double direct_ms, flow_ms, attention_ms;
    int human_bits_per_sec, working_memory_chunks;
} TapePhysics;
extern const TapePhysics TAPE_PHYSICS;

/* ---- 条目：整个框架的唯一基岩对象 PY:L74 ---- */
typedef struct {
    Seq seq;
    const char *kind;        /* 借用字符串 */
    const char *payload;     /* 紧凑 JSON 文本 */
    Seq *just;               /* 辩护指针数组（条目自持拷贝）*/
    int njust;
    ActorKind actor;
    double wall_ms;
} Entry;

/* ---- check() 的两值结果 PY:L109 ---- */
typedef struct { bool ok; const char *reason; } Outcome;

/* ---- 会话类型（单角色线性化子集）PY:L131 ---- */
typedef struct { char guard; const char *kind; } Step;
typedef struct { Step *steps; int nsteps; int i; } SessionProtocol;

SessionProtocol *protocol_drag(void);
Outcome session_step(SessionProtocol *p, bool human, const char *kind);
void protocol_free(SessionProtocol *p);

/* ---- Tape 本体 ---- */
typedef struct {
    const char *name;
    Entry *entries;
    size_t n, cap;
    Seq cursor;              /* "现在" */
    double clock_ms;         /* 投影钟 */
    SessionProtocol *proto;  /* 可 NULL */
} Tape;

void tape_init(Tape *t, const char *name, SessionProtocol *proto);
void tape_free(Tape *t);
Seq tape_head(const Tape *t);
size_t tape_len(const Tape *t);

/* 机器违约 = 内部错误：longjmp 出（C 里最贴近 Python 异常的形）*/
#include <setjmp.h>
extern jmp_buf tape_fail_jmp;
extern const char *tape_fail_msg;
void tape_fail(const char *msg);

/* 入带唯一入口。人条目未获协议许可 → kind=__gap__，
 * 返回 gap_reason（NULL = 无缝隙）。机器条目非法 → tape_fail。*/
const char *tape_append(Tape *t, const char *kind, const char *payload_json,
                        const Seq *just, int njust, ActorKind actor);

void tape_seek(Tape *t, Seq seq);
Seq tape_undo(Tape *t);
Seq tape_redo(Tape *t);
size_t tape_gaps(const Tape *t, Seq *out, size_t max_out);
size_t tape_why(const Tape *t, Seq seq, Seq *chain, size_t max_n);

typedef void (*FoldFn)(void *acc, const Entry *e);
void tape_fold(const Tape *t, FoldFn fn, void *acc, Seq until, Seq since);

/* ---- LOD 阶梯 + 帧预算 PY:L384-L449 ---- */
typedef enum { LOD_STALE = 0, LOD_SKELETAL = 1, LOD_REDUCED = 2,
               LOD_FULL = 3 } Lod;
typedef enum { STRICT, PERMISSIVE } Policy;
typedef struct { double budget_ms; Policy policy; } FrameBudget;
typedef struct {
    Seq seq; double wall_ms, cost_ms; Lod lod;
    double budget_ms; bool on_time;
} Frame;

Lod budget_decide(const FrameBudget *b, double cost_ms);
bool frame_honored(const Frame *f);
Frame physical_contract(const Tape *t, double cost_ms,
                        const FrameBudget *b);

/* ---- 注意力账本 PY:L456 ---- */
typedef struct { Seq seq; const char *label; double cost_chunks; bool legal; }
    AttentionEvent;
typedef struct { AttentionEvent *log; size_t n, cap; double budget_chunks; }
    AttentionLedger;

void ledger_init(AttentionLedger *l, double budget_chunks);
AttentionEvent *ledger_bill(AttentionLedger *l, Seq seq,
                            const char *label, double cost_chunks,
                            bool at_boundary);
size_t ledger_overdrafts(const AttentionLedger *l,
                         const AttentionEvent **out, size_t max_out);
double ledger_outstanding(const AttentionLedger *l);
void ledger_free(AttentionLedger *l);

/* ---- 排列（栖居契约）PY:L497-L530 ---- */
typedef struct { char name[32]; double x, y; bool set; } PosRow;
typedef struct { PosRow rows[16]; size_t n; } PosTable;
typedef struct { const char *a, *b; } PosPair;

void fold_positions(const Tape *t, PosTable *out);
bool arrangement_invariant(const Tape *t, const PosTable *manual,
                           PosPair *overlaps, size_t max_ov, size_t *n_ov);

/* 供 .c 内部使用的小工具 */
double fabs_p(double x);

#ifdef __cplusplus
}
#endif
#endif /* TAPE_KERNEL_H */
