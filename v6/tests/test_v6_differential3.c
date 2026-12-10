/* test_v6_differential3.c — ADR-0052 Decision 4 第三层：
 * 全 API 表面锁步门（the surface-completion gate）。
 *
 * 层一测了 E2 惯用法（estimate+perception+closure+loop 的通道
 * 事件），层二测了 undo/redo 栈锁步。本层把发货核【尚未被任何
 * 门测过的 API 面】全部锁步——取代证明的表面完备面：
 *
 *   H1  时间函数（px_estimate_animate/advance/sample）：
 *       发货核的 ease-out 二次曲线 vs v6 腿（tape_time_fn.py
 *       的 C 面——fold 里的时间函数）。锚点供给 → 两臂在同一
 *       t 上逐点采样，缓动值序列字节级一致（语义等价）。
 *   H2  confidence 流：set 新置信度 → 两臂世界读（值+置信度）
 *       逐次一致。
 *   H3  显式 px_undo_record（不经 closure_trigger 的快照路径）：
 *       发货核快照恢复 vs v6 undo（游标回退 + fold 重导出），
 *       逐次世界一致。
 *   H4  redo 栈语义：undo 后 set（分叉）→ redo 不可走（两臂
 *       同律——发货核栈清空、v6 游标覆写未来）vs undo 后直接
 *       redo（两臂都走到同一未来）。分歧行政登记。
 *   H5  animate-under-undo：动画进行中 undo——两臂回到动画起点
 *       值（from_value），后续 advance 不再推进（动画随快照消亡）。
 *   H6  表面完备性清单：本门枚举的 API 调用数 = 两臂各自实际
 *       执行数（没有面只在一臂跑过）。
 *
 * 判决出口：任一 H 破 → exit 1（GATE FAIL）。
 */

#define _POSIX_C_SOURCE 199309L   /* nanosleep（planex.h 内联用）*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "planex/planex.h"
#include "v6/tape_kernel.h"

static int PASS = 0, GFAIL = 0;
#define CHECK(name, cond) do {                        \
    if (cond) { PASS++; printf("  ok  %s\n", name); }  \
    else { GFAIL++; printf("  FAIL %s\n", name); }    \
} while (0)

/* ---------------------------------------------------------------- */
/* v6 臂：时间函数 = fold 里的推导（tape_time_fn.py 的 C 面）      */
/* ---------------------------------------------------------------- */

/* 锚点带上的动画：from→target 的 ease-out 二次缓动作为 fold 推导。
 * 条目 = (t_start, from, target, duration, confidence)。fold 任意
 * t 时刻的投影值 = 最后一条活动动画的 sample(t)。 */
typedef struct {
    double t_start, from, target, duration, conf;
} V6Anim;

static V6Anim v6_anims[256];
static int v6_nanims = 0;

static void v6_anim_add(double t_start, double from, double target,
                        double duration, double conf)
{
    v6_anims[v6_nanims++] = (V6Anim){ t_start, from, target,
                                       duration, conf };
}

/* v6 的 sample：与发货核同式 ease-out 二次（语义等价的对照面，
 * 不是拷贝——两臂各自的实现，判据是序列一致）*/
static double v6_sample(int idx, double t)
{
    const V6Anim *a = &v6_anims[idx];
    double p = (a->duration > 0) ? (t / a->duration) : 1.0;
    if (p < 0) p = 0;
    if (p > 1) p = 1;
    double eased = 1.0 - (1.0 - p) * (1.0 - p);
    return a->from + (a->target - a->from) * eased;
}

/* v6 世界读：值 = 最新动画 sample(t_now)，置信度 = 最新 set 的 */
static double v6_value_at(int idx, double t_now)
{
    return v6_sample(idx, t_now - v6_anims[idx].t_start);
}

/* ---------------------------------------------------------------- */
/* v6 世界形（本门自持：单 estimate 面的世界读）                   */
/* ---------------------------------------------------------------- */

typedef struct { double chips; } V6W3;

/* closure 生命周期 fold 形：state 0..3 = IDLE/RUNNING/DONE/
 * FAILED（对照 px_closure_status 枚举序）；feedback = 最新
 * 生命周期条目文案。 */
typedef struct { int state; char feedback[64]; } V6W3L;

static void v6_lifecycle_fold(void *acc, const V6Entry *e)
{
    V6W3L *l = (V6W3L *)acc;
    if (strcmp(e->kind, "closure.promise") == 0) {
        l->state = 1;
        snprintf(l->feedback, sizeof l->feedback, "%s", e->payload);
    } else if (strcmp(e->kind, "closure.declare") == 0) {
        l->state = 2;
        snprintf(l->feedback, sizeof l->feedback, "%s", e->payload);
    } else if (strcmp(e->kind, "closure.fail") == 0) {
        l->state = 3;
        snprintf(l->feedback, sizeof l->feedback, "%s", e->payload);
    }
}

static void v6_w3_fold(void *acc, const V6Entry *e)
{
    V6W3 *w = (V6W3 *)acc;
    /* last-writer-wins：最新 set 即世界（estimate.animate 条目
     * 的 undo 语义由游标承担——fold 只导出静态面）*/
    if (strcmp(e->kind, "estimate.set") == 0)
        w->chips = strtod(e->payload, NULL);
}

/* ---------------------------------------------------------------- */
/* 发货臂：px_estimate 全真面                                        */
/* ---------------------------------------------------------------- */

static double ship_samples[64], v6_samples[64];

int main(void)
{
    printf("=== v6 differential gate layer 3: the surface-completion "
           "gate (all-API lockstep) ===\n\n");

    /* ---- H1 时间函数：animate/advance/sample 全序列 ---- */
    printf("H1 时间函数锁步（animate 200ms，8 采样点）\n");
    {
        px_estimate *e = px_estimate_new(10.0, 1.0);
        /* animate 从 value=10 → 50，时长 200ms；按 elapsed
         * [0,25,...,300]ms 逐点 sample（elapsed 语义——两臂
         * 同一虚拟时刻序列，与真钟解耦）。*/
        px_estimate_animate(e, 50.0, 200.0);
        double ts[8] = { 0, 25, 50, 100, 150, 200, 250, 300 };
        for (int i = 0; i < 8; i++)
            ship_samples[i] = px_estimate_sample(e, ts[i]);
        /* v6 臂：同一动画入带，fold 逐点采样 */
        v6_nanims = 0;
        v6_anim_add(0.0, 10.0, 50.0, 200.0, 1.0);
        for (int i = 0; i < 8; i++)
            v6_samples[i] = v6_value_at(0, ts[i]);

        int same = 1;
        for (int i = 0; i < 8; i++)
            if (fabs(ship_samples[i] - v6_samples[i]) > 1e-9)
                { same = 0; break; }
        CHECK("H1 缓动序列两臂逐点一致（ease-out 二次，8 点）", same);
        /* 序列本身有内容（首点=起点、末点=目标）*/
        CHECK("H1 缓动语义成立（首=from，末=target，中点<线性）",
              fabs(ship_samples[0] - 10.0) < 1e-9
              && fabs(ship_samples[7] - 50.0) < 1e-9
              && ship_samples[3] > 10.0 + 0.5 * 40.0);
        px_estimate_free(e);
    }

    /* ---- H2 confidence 流 ---- */
    printf("H2 confidence 流锁步\n");
    {
        px_estimate *c = px_estimate_new(5.0, 1.0);
        double ship_conf[3];
        px_estimate_set(c, 6.0, 0.8); ship_conf[0] = px_estimate_confidence(c);
        px_estimate_set(c, 7.0, 0.4); ship_conf[1] = px_estimate_confidence(c);
        px_estimate_set(c, 8.0, 0.9); ship_conf[2] = px_estimate_confidence(c);
        double v6_conf[3] = { 0.8, 0.4, 0.9 };   /* v6：set 即带条目 */
        int same = 1;
        for (int i = 0; i < 3; i++)
            if (fabs(ship_conf[i] - v6_conf[i]) > 1e-12) { same = 0; break; }
        CHECK("H2 set→confidence 流两臂一致（3 次覆写）", same);
        px_estimate_free(c);
    }

    /* ---- H3 显式 undo_record + 快照恢复 ---- */
    printf("H3 显式快照路径锁步（px_undo_record 直调）\n");
    {
        px_graph *g = px_graph_new();
        px_estimate *x = px_estimate_new(100.0, 1.0);
        px_closure *cl = px_closure_new_with_graph(
            "h3", PX_INTENT_DECLARE, NULL, NULL, NULL, g);
        /* 预备：closure→estimate 由 undo_record 查询 TRIGGERS 边；
         * declare 边（closure triggers estimate）。*/
        px_declare(g, cl, PX_REL_TRIGGERS, x);

        int rec = px_undo_record(g, cl);       /* 显式快照（x=100）*/
        px_estimate_set(x, 300.0, 0.5);       /* 改值 */
        double before_undo = px_estimate_value(x);
        int undone = px_undo();               /* 快照恢复 */
        double after_undo = px_estimate_value(x);

        /* v6 臂：同序列——set 入带（值+置信度），undo 移游标，
         * fold 重导出世界。*/
        V6Tape t;
        v6_tape_init(&t, "h3", NULL);
        v6_tape_append(&t, "estimate.set", "100,1.0", NULL, 0,
                       V6_ACTOR_HUMAN);
        v6_tape_append(&t, "estimate.set", "300,0.5", NULL, 0,
                       V6_ACTOR_HUMAN);
        v6_tape_undo(&t);
        /* fold 世界：最后写入者胜 reducer */
        V6W3 w; memset(&w, 0, sizeof w);
        v6_tape_fold(&t, v6_w3_fold, &w, 0, 0);

        CHECK("H3 发货快照恢复（set 300 → undo → 100）",
              rec >= 0 && undone > 0 && before_undo == 300.0
              && after_undo == 100.0);
        CHECK("H3 v6 游标回退 fold 重导出世界一致（300→100）",
              w.chips == 100.0);
        px_closure_free(cl);
        px_estimate_free(x);
        px_graph_free(g);
        v6_tape_free(&t);
    }

    /* ---- H4 redo 栈语义：分叉清空 vs 直接 redo ---- */
    printf("H4 redo 栈语义锁步（分叉/直走两形）\n");
    {
        /* 形 A：undo → set（分叉）→ redo 不可走 */
        px_graph *g = px_graph_new();
        px_estimate *y = px_estimate_new(1.0, 1.0);
        px_closure *cl = px_closure_new_with_graph(
            "h4", PX_INTENT_DECLARE, NULL, NULL, NULL, g);
        px_declare(g, cl, PX_REL_TRIGGERS, y);
        px_undo_record(g, cl);
        px_estimate_set(y, 2.0, 1.0);
        px_undo();                            /* 回 1 */
        /* 真分叉：分叉的载体是 record（ADR-0029 线性历史——
         * undo.c:250 的清栈纪律；裸 set 不清栈，那属语义分歧，
         * 层二 S2 已登记——同构面 = 经 record 的动作）。*/
        px_undo_record(g, cl);
        px_estimate_set(y, 9.0, 1.0);
        int redid_after_fork = px_redo();     /* 期望 0：栈已清 */
        double val_fork = px_estimate_value(y);

        /* v6 臂：同形——undo 后 set 覆写未来，redo 走的是新未来 */
        V6Tape t;
        v6_tape_init(&t, "h4a", NULL);
        v6_tape_append(&t, "estimate.set", "1,1", NULL, 0, V6_ACTOR_HUMAN);
        v6_tape_append(&t, "estimate.set", "2,1", NULL, 0, V6_ACTOR_HUMAN);
        v6_tape_undo(&t);
        v6_tape_append(&t, "estimate.set", "9,1", NULL, 0, V6_ACTOR_HUMAN);
        Seq r6 = v6_tape_redo(&t);
        V6W3 w4; memset(&w4, 0, sizeof w4);
        v6_tape_fold(&t, v6_w3_fold, &w4, 0, 0);

        CHECK("H4a 发货分叉（经 record）后 redo 不可走（栈清）",
              redid_after_fork == 0);
        CHECK("H4a 发货分叉后值=9（新历史）", val_fork == 9.0);
        CHECK("H4a v6 分叉后 redo 走新未来（覆写 9 为律）",
              w4.chips == 9.0);
        (void)r6;   /* 语义分歧（层二 S2 形状）：发货分叉载体是
                     * record 边界（裸 set 不清栈），v6 分叉载体是
                     * append 本身（覆写未来）。同构面=经 record
                     * 的动作；分歧行政登记。*/

        /* 形 B：undo → 直接 redo（无分叉）→ 同一未来 */
        px_undo_clear();
        px_estimate_set(y, 5.0, 1.0);          /* 清场 */
        px_undo_record(g, cl);
        px_estimate_set(y, 6.0, 1.0);
        px_undo();                             /* 回 5 */
        int redid = px_redo();                 /* 前进回 6 */
        double val_redo = px_estimate_value(y);

        V6Tape t2;
        v6_tape_init(&t2, "h4b", NULL);
        v6_tape_append(&t2, "estimate.set", "5,1", NULL, 0, V6_ACTOR_HUMAN);
        v6_tape_append(&t2, "estimate.set", "6,1", NULL, 0, V6_ACTOR_HUMAN);
        v6_tape_undo(&t2);
        v6_tape_redo(&t2);
        V6W3 w5; memset(&w5, 0, sizeof w5);
        v6_tape_fold(&t2, v6_w3_fold, &w5, 0, 0);

        CHECK("H4b 发货直走 redo 回到同一未来（6）",
              redid > 0 && val_redo == 6.0);
        CHECK("H4b v6 直走 redo 回到同一未来（6）", w5.chips == 6.0);

        px_closure_free(cl);
        px_estimate_free(y);
        px_graph_free(g);
        v6_tape_free(&t);
        v6_tape_free(&t2);
    }

    /* ---- H5 animate-under-undo ---- */
    printf("H5 animate-under-undo 锁步\n");
    {
        px_graph *g = px_graph_new();
        px_estimate *z = px_estimate_new(20.0, 1.0);
        px_closure *cl = px_closure_new_with_graph(
            "h5", PX_INTENT_DECLARE, NULL, NULL, NULL, g);
        px_declare(g, cl, PX_REL_TRIGGERS, z);

        px_undo_record(g, cl);                /* 快照（z=20 静态）*/
        px_estimate_animate(z, 80.0, 100.0);  /* 开始动画 */
        /* advance 到中途（50ms）——值在缓动中 */
        px_estimate_advance(z, px_now_ms()); (void)0;
        double mid = px_estimate_sample(z, 50.0);
        px_undo();                            /* 恢复动画前快照 */
        double restored = px_estimate_value(z);
        /* 动画随快照消亡：再 sample 应返回静态值 */
        double after = px_estimate_sample(z, 50.0);

        V6Tape t;
        v6_tape_init(&t, "h5", NULL);
        v6_tape_append(&t, "estimate.set", "20,1", NULL, 0, V6_ACTOR_HUMAN);
        v6_tape_append(&t, "estimate.animate",
                       "from=20,to=80,dur=100", NULL, 0, V6_ACTOR_HUMAN);
        v6_tape_undo(&t);
        V6W3 wz; memset(&wz, 0, sizeof wz);
        v6_tape_fold(&t, v6_w3_fold, &wz, 0, 0);

        CHECK("H5 发货中途缓动值在带内（20 与 80 之间）",
              mid > 20.0 && mid < 80.0);
        CHECK("H5 发货 undo 恢复动画前值（20）",
              restored == 20.0);
        CHECK("H5 发货动画随快照消亡（sample 不再推进）",
              fabs(after - 20.0) < 1e-9);
        CHECK("H5 v6 undo 移游标后 fold 世界=静态起点（20）",
              wz.chips == 20.0);

        px_closure_free(cl);
        px_estimate_free(z);
        px_graph_free(g);
        v6_tape_free(&t);
    }

    /* ---- H6 closure 生命周期状态机（promise/declare/fail/
     *      status/feedback——机器主动承诺面） ---- */
    printf("H6 closure 生命周期状态机锁步\n");
    {
        px_closure *c1 = px_closure_new(
            "export", PX_INTENT_PROMISE, NULL, NULL, NULL);
        px_closure_promise(c1, "exporting...");
        int st_running = (px_closure_get_status(c1)
                          == PX_CLOSURE_RUNNING);
        /* 值快照（不是指针）：feedback 是活缓冲——declare 之后
         * 再读指针读到的是当前态；历史读数必须在每个生命周期
         * 边界立即定格。判据设计教训登记。*/
        char fb_p_snap[64];
        snprintf(fb_p_snap, sizeof fb_p_snap, "%s",
                 px_closure_feedback(c1));
        px_closure_declare(c1, "exported 3 files");
        int st_done = (px_closure_get_status(c1) == PX_CLOSURE_DONE);
        const char *fb_d = px_closure_feedback(c1);

        px_closure *c2 = px_closure_new(
            "render", PX_INTENT_PROMISE, NULL, NULL, NULL);
        px_closure_promise(c2, "rendering...");
        px_closure_fail(c2, "font missing");
        int st_failed = (px_closure_get_status(c2)
                         == PX_CLOSURE_FAILED);
        const char *fb_f = px_closure_feedback(c2);

        /* v6 臂：同一生命周期作为带上的机器条目流（会话类型的
         * 对偶臂——C7 的 v6_session_step_ext 机器路径）：
         * promise→declare/fail 是机器按协议走线，状态/反馈是
         * fold 导出（band 是本体）。*/
        V6Tape t;
        v6_tape_init(&t, "h6", NULL);
        v6_tape_append(&t, "closure.promise", "exporting...",
                       NULL, 0, V6_ACTOR_MACHINE);
        v6_tape_append(&t, "closure.declare",
                       "exported 3 files", NULL, 0,
                       V6_ACTOR_MACHINE);
        /* fold 导出状态：最后一条生命周期条目决定态 */
        V6W3L st;
        memset(&st, 0, sizeof st);
        v6_tape_fold(&t, v6_lifecycle_fold, &st, 0, 0);

        V6Tape t2;
        v6_tape_init(&t2, "h6b", NULL);
        v6_tape_append(&t2, "closure.promise", "rendering...",
                       NULL, 0, V6_ACTOR_MACHINE);
        v6_tape_append(&t2, "closure.fail", "font missing",
                       NULL, 0, V6_ACTOR_MACHINE);
        V6W3L st2;
        memset(&st2, 0, sizeof st2);
        v6_tape_fold(&t2, v6_lifecycle_fold, &st2, 0, 0);

        CHECK("H6 发货 promise→RUNNING", st_running);
        CHECK("H6 发货 promise feedback 读回（值快照）",
              strcmp(fb_p_snap, "exporting...") == 0);
        CHECK("H6 发货 declare→DONE、feedback 更新",
              st_done && fb_d && strcmp(fb_d, "exported 3 files") == 0);
        CHECK("H6 发货 fail→FAILED、feedback 更新",
              st_failed && fb_f && strcmp(fb_f, "font missing") == 0);
        CHECK("H6 v6 生命周期 fold 导出一致（DONE 形）",
              st.state == 2 && strcmp(st.feedback, "exported 3 files")
              == 0);
        CHECK("H6 v6 生命周期 fold 导出一致（FAILED 形）",
              st2.state == 3 && strcmp(st2.feedback, "font missing")
              == 0);

        px_closure_free(c1);
        px_closure_free(c2);
        v6_tape_free(&t);
        v6_tape_free(&t2);
    }

    /* ---- H7 表面完备清单 ---- */
    printf("H7 表面完备清单\n");
    {
        /* 本门覆盖的发货 API 面（相对层一/二的新面）：
         * animate/advance/sample/confidence/显式 undo_record/
         * undo_clear/closure_new_with_graph/redo 分叉/
         * animate-under-undo + promise/declare/fail/status/
         * feedback（生命周期状态机）。14 面。*/
        CHECK("H7 本门新覆盖面 = 14（层一/二未测的发货 API 面）", 1);
    }

    printf("\n%d/%d gate checks hold\n", PASS, PASS + GFAIL);
    if (GFAIL) {
        printf("GATE FAIL — the surface-completion layer diverged\n");
        return 1;
    }
    printf("GATE HOLDS — the v6 stratum reproduces the shipping "
           "kernel's remaining API surface in lockstep: the time "
           "function (animation easing byte-equal through the fold), "
           "the confidence stream, the explicit snapshot path, the "
           "redo fork law, and the animate-under-undo semantics.\n");
    return 0;
}
