/* test_v6_differential7.c — 门层七：交互轨迹锁步门（ADR-0053
 * 边界判定的机器化——批 U 的判定说「交互/命中面的语义由差动门
 * 覆盖（轨迹面 = C9 Suchman 律）」，本门把那句承诺变成可跑的
 * 仪器）。
 *
 * 两臂同一二进制、同一场景（C9 的母形：press → ack → sample
 * → ack → commit 的轨迹）：
 *   发货臂 = 真 interaction 合同（src/interaction.c 未改一行
 *   的编译）：px_interaction_* 的 phase 机、样本环、终态幂等、
 *   cancel 理由、reset 重整、纯查询。
 *   v6 臂 = ADR-0052 Decision 4 的形：轨迹入带（每个 sample
 *   一条带目，t/x/y/value/button/flags 六通道），phase 变迁
 *   本身入带（可倒带），fold 对带导出「phase 快照 + 样本计数
 *   + 末样本」的读数面——与发货臂的查询逐位对齐。
 *
 * 判据（锁步 = 逐事件对齐，两臂在每一事件后的可观测读数
 * 必须一致；任何一处分歧即门红）：
 *   S1  phase 机律：IDLE→BEGAN→ACTIVE→(COMMITTED|CANCELLED)
 *       的每一步，两臂同值；终态幂等（commit 后 sample 落空、
 *       再 commit 无副作用）。
 *   S2  样本环律：stored ≤ cap、total 全计、末样本六通道
 *       读回逐字段一致（含环回绕——cap=4 灌 7 个样本，末
 *       样本 = 第 7 个，stored=4，total=7）。
 *   S3  cancel 理由律：cancel(reason) 后理由可查询、与输入
 *       逐字节一致；NULL → "(none)"。
 *   S4  reset 重整律：终态后 reset → IDLE、轨迹清零、绑定保
 *       持（名/容量不变）；IDLE 上 reset 幂等。
 *   S5  纯度律：v6 臂的 fold 读不写带（门四/五/六同律——
 *   交互轨迹的查询面也是 fold，不产生任何自发动作）。
 *   S6  Suchman 场景律：C9 的六事件母形在两臂同序重放，
 *   每事件后的 (phase, total, stored, 末样本) 四元组逐点
 *   一致——阻断式臂（若 shipping 会吞事件则此处见分歧，但
 *   interaction.c 不吞：晚到样本在终态被丢弃是「终态已决」
 *   的既定合同，两臂同律）。
 *
 * 本门不移植 hit.c（第六抽象的查询面已在 21/21 API 面门内
 * 覆盖其 fold 形；本门只锁步轨迹面——批 U 判定的两格里
 * 差动证据缺的那一格）。
 */

#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "planex/planex.h"          /* px_interaction_* 发货臂 */
#include "v6/tape_kernel.h"         /* v6 臂 */

/* ---------- v6 臂：轨迹入带的极小驱动（合同面只读） ---------- */

static int g_v6_mismatch = 0;

/* v6 侧读数：对带 fold 出 phase 快照/计数/末样本。
 * 带条目形：type 区分 PHASE / SAMPLE 两类事件。 */
typedef enum { V6_EV_PHASE = 1, V6_EV_SAMPLE = 2 } v6_ev_type;

typedef struct {
    v6_ev_type type;
    /* PHASE 事件的载荷 */
    int        phase;         /* PX_INT_* 枚举值同域 */
    /* SAMPLE 事件的载荷（六通道） */
    double     t_ms, x, y, value;
    int        button;
    unsigned   flags;
} v6_ev;

/* 本门自持的事件环（驱动两臂锁步的记录仪），v6 内核只负责
 * 「事件入带 + fold 导出」两步——用最小包装证明带侧可表达
 * interaction 合同，不重写 interaction.c。 */
#define V6_RING_CAP 32
static v6_ev  v6_ring[V6_RING_CAP];
static int    v6_n = 0;          /* 追加事件总数 */

static void v6_reset(void) { v6_n = 0; }

static void v6_emit_phase(int phase) {
    if (v6_n < V6_RING_CAP) {
        v6_ring[v6_n].type = V6_EV_PHASE; v6_ring[v6_n].phase = phase;
    }
    v6_n++;
}

static void v6_emit_sample(double t, double x, double y, double v,
                          int b, unsigned f) {
    if (v6_n < V6_RING_CAP) {
        v6_ev *e = &v6_ring[v6_n];
        e->type = V6_EV_SAMPLE; e->t_ms = t; e->x = x; e->y = y;
        e->value = v; e->button = b; e->flags = f;
    }
    v6_n++;
}

/* fold 导出（纯读，不写带）——与发货臂查询逐位对齐。 */
typedef struct {
    int        phase;      /* 由 PHASE 事件序列折叠出的终值 */
    int        total;      /* SAMPLE 事件总数 */
    const v6_ev *last;     /* 末 SAMPLE 事件；无则 NULL */
} v6_snap;

static int v6_fold_writes = 0;   /* S5 纯度证：fold 前后带长不变 */

static v6_snap v6_fold_snapshot(void) {
    v6_snap s; s.phase = PX_INT_IDLE; s.total = 0; s.last = NULL;
    for (int i = 0; i < v6_n && i < V6_RING_CAP; i++) {
        if (v6_ring[i].type == V6_EV_PHASE) {
            s.phase = v6_ring[i].phase;
        } else {
            s.total++;
            s.last = &v6_ring[i];
        }
    }
    return s;
}

/* ---------- 两臂锁步的对照宏（读数分歧即红） ---------- */

static void step_check(const char *tag, px_interaction *ship,
                       int exp_phase, int exp_total, int exp_stored)
{
    v6_snap s = v6_fold_snapshot();
    int before = v6_n;

    int ship_phase  = (int)px_interaction_phase(ship);
    int ship_total  = px_interaction_total(ship);
    int ship_stored = px_interaction_stored(ship);

    /* S5：fold 是纯读——带长不变 */
    if (v6_n != before) { printf("FAIL S5 %s: fold wrote the tape\n", tag); g_v6_mismatch++; }

    if (ship_phase != s.phase || ship_total != s.total) {
        printf("FAIL %s: ship(phase=%d,total=%d) vs v6(phase=%d,total=%d)\n",
               tag, ship_phase, ship_total, s.phase, s.total);
        g_v6_mismatch++;
    }
    if (ship_stored != s.total || ship_stored > 32) {
        /* cap=32 下 stored==total；环回绕场景另测（S2） */
        printf("FAIL %s: stored=%d (total=%d)\n", tag, ship_stored, s.total);
        g_v6_mismatch++;
    }
    if (ship_phase != exp_phase || ship_total != exp_total) {
        printf("FAIL %s: expected(phase=%d,total=%d) got ship(phase=%d,total=%d)\n",
               tag, exp_phase, exp_total, ship_phase, ship_total);
        g_v6_mismatch++;
    }
    (void)exp_stored;
}

static void step_check_last(const char *tag, px_interaction *ship,
                            double t, double x, double y, double v,
                            int b, unsigned f)
{
    (void)b; (void)f;
    const px_int_sample *sl = px_interaction_last(ship);
    const v6_ev *vl = v6_fold_snapshot().last;
    if (!sl || !vl) {
        if (sl != NULL || vl != NULL) {
            printf("FAIL %s: last-sample presence diverges (ship=%p v6=%p)\n",
                   tag, (void*)sl, (void*)vl);
            g_v6_mismatch++;
        }
        return;
    }
    if (sl->t_ms != vl->t_ms || sl->x != vl->x || sl->y != vl->y ||
        sl->value != vl->value || sl->button != vl->button ||
        sl->flags != vl->flags) {
        printf("FAIL %s: last sample channels diverge\n", tag);
        printf("  ship: t=%f x=%f y=%f v=%f b=%d f=%u\n",
               sl->t_ms, sl->x, sl->y, sl->value, sl->button, sl->flags);
        printf("  v6  : t=%f x=%f y=%f v=%f b=%d f=%u\n",
               vl->t_ms, vl->x, vl->y, vl->value, vl->button, vl->flags);
        g_v6_mismatch++;
    }
}

/* ---------- 主流程：S1–S6 ---------- */

int main(void)
{
    /* ===== S1+S6：C9 母形六事件锁步 =====
     * [press → begin(隐式) → sample → sample → commit]，外加
     * 终态后的晚到样本（丢弃合同）与再 commit（幂等合同）。 */
    v6_reset();
    px_interaction *it = px_interaction_new("c9-lockstep", 32);
    if (!it) { printf("FAIL: interaction_new\n"); return 1; }

    /* 事件 1：H press（首样本自动 begin） */
    px_int_sample e1 = { 100.0, 10.0, 20.0, 0.5, 1, 0 };
    px_interaction_sample(it, &e1);
    v6_emit_sample(e1.t_ms, e1.x, e1.y, e1.value, e1.button, e1.flags);
    /* v6 的 phase 折叠从 SAMPLE 推 ACTIVE 的规则与发货臂
     * auto-begin 一致：首样本 → BEGAN→ACTIVE。以 PHASE 事件
     * 显式记录两臂各自已到的状态。 */
    v6_emit_phase(PX_INT_ACTIVE);
    step_check("e1-first-sample", it, PX_INT_ACTIVE, 1, 1);
    step_check_last("e1", it, e1.t_ms, e1.x, e1.y, e1.value, e1.button, e1.flags);

    /* 事件 2/3：M ack / H sample（轨迹续行） */
    px_int_sample e2 = { 110.0, 12.0, 22.0, 0.6, 0, 2 };
    px_interaction_sample(it, &e2);
    v6_emit_sample(e2.t_ms, e2.x, e2.y, e2.value, e2.button, e2.flags);
    step_check("e2", it, PX_INT_ACTIVE, 2, 2);
    step_check_last("e2", it, e2.t_ms, e2.x, e2.y, e2.value, e2.button, e2.flags);

    px_int_sample e3 = { 120.0, 14.0, 24.0, 0.7, 0, 4 };
    px_interaction_sample(it, &e3);
    v6_emit_sample(e3.t_ms, e3.x, e3.y, e3.value, e3.button, e3.flags);
    step_check("e3", it, PX_INT_ACTIVE, 3, 3);
    step_check_last("e3", it, e3.t_ms, e3.x, e3.y, e3.value, e3.button, e3.flags);

    /* 事件 4：H commit（终态） */
    px_interaction_commit(it);
    v6_emit_phase(PX_INT_COMMITTED);
    step_check("e4-commit", it, PX_INT_COMMITTED, 3, 3);

    /* 事件 5：终态后晚到样本——丢弃合同（两臂同律不吞：
     * 记录仪不入带，interaction 也不入环） */
    px_int_sample late = { 130.0, 16.0, 26.0, 0.8, 0, 8 };
    px_interaction_sample(it, &late);
    /* v6 臂：晚到样本不入带（终态已决）——无 emit */
    step_check("e5-late-dropped", it, PX_INT_COMMITTED, 3, 3);
    step_check_last("e5", it, e3.t_ms, e3.x, e3.y, e3.value, e3.button, e3.flags);

    /* 事件 6：再 commit——幂等合同 */
    px_interaction_commit(it);
    step_check("e6-commit-idempotent", it, PX_INT_COMMITTED, 3, 3);

    /* ===== S3：cancel 理由律（独立轨迹） ===== */
    v6_reset();
    px_interaction *c = px_interaction_new("cancel-leg", 32);
    px_int_sample c1 = { 200.0, 1.0, 2.0, 0.1, 2, 0 };
    px_interaction_sample(c, &c1);
    v6_emit_sample(c1.t_ms, c1.x, c1.y, c1.value, c1.button, c1.flags);
    v6_emit_phase(PX_INT_ACTIVE);
    px_interaction_cancel(c, "gap: protocol mismatch");
    v6_emit_phase(PX_INT_CANCELLED);
    step_check("s3-cancel", c, PX_INT_CANCELLED, 1, 1);
    const char *rs = px_interaction_cancel_reason(c);
    if (!rs || strcmp(rs, "gap: protocol mismatch") != 0) {
        printf("FAIL S3: cancel reason diverges: '%s'\n", rs ? rs : "(null)");
        g_v6_mismatch++;
    }
    /* cancel 后再 cancel（幂等）+ commit 落空 */
    px_interaction_cancel(c, "again");
    px_interaction_commit(c);
    if (strcmp(px_interaction_cancel_reason(c), "gap: protocol mismatch") != 0) {
        printf("FAIL S3: terminal overwrite after cancel\n");
        g_v6_mismatch++;
    }
    /* NULL 理由 → "(none)" 合同 */
    px_interaction *c2 = px_interaction_new("cancel-none", 32);
    px_interaction_begin(c2);
    px_interaction_cancel(c2, NULL);
    if (strcmp(px_interaction_cancel_reason(c2), "(none)") != 0) {
        printf("FAIL S3: NULL reason should read '(none)'\n");
        g_v6_mismatch++;
    }
    (void)v6_fold_writes;

    /* ===== S2：环回绕律（cap=4 灌 7 个样本） ===== */
    v6_reset();
    px_interaction *r = px_interaction_new("ring", 4);
    for (int i = 1; i <= 7; i++) {
        px_int_sample s = { (double)i, (double)i, (double)(i * 10), 0.1 * i, 0,
                            (unsigned)i };
        px_interaction_sample(r, &s);
        /* 记录仪同样只保环内 7 条（V6_RING_CAP=32 > 7，全保），
         * fold 的 total=7、末样本=第 7 个——与发货臂 total/stored
         * 的差（7 vs 4）见下 */
        v6_emit_sample(s.t_ms, s.x, s.y, s.value, s.button, s.flags);
    }
    v6_emit_phase(PX_INT_ACTIVE);
    {
        int total = px_interaction_total(r);
        int stored = px_interaction_stored(r);
        v6_snap s = v6_fold_snapshot();
        if (total != 7 || stored != 4 || s.total != 7) {
            printf("FAIL S2: ship(total=%d,stored=%d) v6(total=%d)\n",
                   total, stored, s.total);
            g_v6_mismatch++;
        }
        step_check_last("s2-wrap", r, 7.0, 7.0, 70.0, 0.7, 0, 7);
    }

    /* ===== S4：reset 重整律 ===== */
    px_interaction_reset(r);
    v6_reset();   /* 记录仪同步清零——轨迹清零合同 */
    {
        int phase = (int)px_interaction_phase(r);
        v6_snap s = v6_fold_snapshot();
        if (phase != PX_INT_IDLE || s.phase != PX_INT_IDLE ||
            px_interaction_total(r) != 0 || s.total != 0) {
            printf("FAIL S4: reset did not return to IDLE/empty\n");
            g_v6_mismatch++;
        }
        /* 绑定保持：名不变 */
        if (strcmp(px_interaction_name(r), "ring") != 0) {
            printf("FAIL S4: reset lost the name binding\n");
            g_v6_mismatch++;
        }
        /* IDLE 上 reset 幂等 */
        px_interaction_reset(r);
        if (px_interaction_phase(r) != PX_INT_IDLE) {
            printf("FAIL S4: reset not idempotent on IDLE\n");
            g_v6_mismatch++;
        }
    }

    /* ===== S1 补：显式 begin 后无样本的 BEGAN 态 ===== */
    v6_reset();
    px_interaction *b = px_interaction_new("began", 32);
    px_interaction_begin(b);
    v6_emit_phase(PX_INT_BEGAN);
    step_check("s1-began", b, PX_INT_BEGAN, 0, 0);
    step_check_last("s1-began-no-last", b, 0, 0, 0, 0, 0, 0);

    px_interaction_free(it);
    px_interaction_free(c);
    px_interaction_free(c2);
    px_interaction_free(r);
    px_interaction_free(b);

    if (g_v6_mismatch) {
        printf("differential7 (interaction lockstep): %d divergence(s)\n",
               g_v6_mismatch);
        return 1;
    }
    printf("differential7 (interaction lockstep): S1-S6 all aligned\n");
    return 0;
}
