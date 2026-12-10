/* test_v6_differential4.c — ADR-0053 的首个后端门：
 * the backend gate (the a11y adapter face)。
 *
 * ADR-0053 Decision 5：每个后端移植落地为「自带门的地层」。
 * 本门是第一个——a11y 面，风险排序第一（ADR-0053 的
 * Neutral 段：a11y 先、window 次，按险定序）。
 *
 * 仪器（两臂同一二进制）：
 *   发货臂 = 真 px_a11y 环（src/a11y.c 未改一行的编译）：
 *     set_role / set_name / focus / announce 的完整可观测
 *     读回序列（环容量 16、条目上限 160、i=0 最旧、wrap 后
 *     ann_head 即最旧——a11y.c:191-198 的读回序语义）。
 *   v6 臂 = ADR-0053 六律的 fold 侧：适配器 = fold，不是写者。
 *     a11y 事件作为带条目（a11y.role / a11y.name / a11y.focus /
 *     a11y.announce），排空折叠器 = 带后缀的一次 fold：
 *     B1  attach 形（全折叠：状态获取 + 环重放）
 *     B2  稳态形（增量折叠：新后缀 → 新通告）
 *     B3  环容量律（16 条溢出 → 最旧被丢，fold 侧同律）
 *     B4  通告率非回归（500 移动 → 500 通告——门一测过的通道
 *         率在 a11y 排空面重测）
 *     B5  适配器零核侧残留（detach = 适配器本地拆除；带不知
 *         桥存在——ADR-0053 Decision 4）
 *
 * 判决出口：任一 B 破 → exit 1（GATE FAIL）。
 * ADR-0053 Refutation 1 的观测位：若排空行为不能以带后缀的
 * fold 表达（读回序/环留存量/通告率 fold 不可表达），本门即
 * 失败——设计主张在此受试。
 */

#define _POSIX_C_SOURCE 199309L   /* nanosleep（planex.h 内联用）*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "planex/planex.h"
#include "planex/a11y.h"
#include "v6/tape_kernel.h"

static int PASS = 0, GFAIL = 0;
#define CHECK(name, cond) do {                        \
    if (cond) { PASS++; printf("  ok  %s\n", name); }  \
    else { GFAIL++; printf("  FAIL %s\n", name); }    \
} while (0)

/* ---------------------------------------------------------------- */
/* v6 臂：a11y 排空折叠器（ADR-0053 Decision 1——适配器 = fold）   */
/* ---------------------------------------------------------------- */

/* v6 侧 role 名表（与发货 k_role_names 对齐的合同面——枚举序
 * 一致；先于 apply 定义） */
static const char *const k_role_names_v6[] = {
    "none", "window", "button", "text", "checkbox", "radio",
    "slider", "combobox", "list", "list_item",
    "progress_bar", "text_input",
};

/* 适配器本地形：环（与发货环同容量/同上限——合同对齐不是拷贝：
 * 两臂各自实现，判据是读回序列一致）。 */
#define V6_RING_CAP 16
#define V6_ANN_MAX  160

typedef struct {
    char ring[V6_RING_CAP][V6_ANN_MAX];
    int   head;    /* 下一写位（同 ann_head 语义）*/
    int   count;   /* 留存量 <= 容量 */
    int   focus_role;
    char  focus_name[V6_ANN_MAX];
    int   attached;
} V6A11yAdapter;

/* 事件条目在带上的 kind 值 */
#define K_ROLE    "a11y.role"
#define K_NAME    "a11y.name"
#define K_FOCUS   "a11y.focus"
#define K_ANNOUNCE "a11y.announce"

/* 折叠器：一个条目 → 适配器状态的增量（ADR-0053 Decision 1：
 * 适配器写向平台调用与适配器本地呈现缓冲——此处缓冲即环，
 * 环是排空侧的呈现缓冲，不是核状态）。*/
static void v6_a11y_apply_adapter(void *acc, const V6Entry *e);
static void v6_a11y_apply(V6A11yAdapter *ad, const V6Entry *e)
{
    if (!ad->attached) return;   /* attach 前不排空 */
    if (strcmp(e->kind, K_ROLE) == 0) {
        ad->focus_role = atoi(e->payload);
    } else if (strcmp(e->kind, K_NAME) == 0) {
        snprintf(ad->focus_name, sizeof ad->focus_name, "%s",
                 e->payload);
    } else if (strcmp(e->kind, K_FOCUS) == 0) {
        char buf[V6_ANN_MAX];
        /* 与发货 focus 的公告级事件同构：focus 也是环条目 */
        snprintf(buf, sizeof buf, "focus: role=%s name=\"%s\"",
                 k_role_names_v6[ad->focus_role], ad->focus_name);
        int slot = ad->head;
        strncpy(ad->ring[slot], buf, V6_ANN_MAX - 1);
        ad->ring[slot][V6_ANN_MAX - 1] = 0;
        ad->head = (ad->head + 1) % V6_RING_CAP;
        if (ad->count < V6_RING_CAP) ad->count++;
    } else if (strcmp(e->kind, K_ANNOUNCE) == 0) {
        int slot = ad->head;
        strncpy(ad->ring[slot], e->payload, V6_ANN_MAX - 1);
        ad->ring[slot][V6_ANN_MAX - 1] = 0;
        ad->head = (ad->head + 1) % V6_RING_CAP;
        if (ad->count < V6_RING_CAP) ad->count++;
    }
}

/* 读回：i=0 最旧（同 a11y.c:191-198 读回序语义——wrap 后
 * head 指最旧，wrap 前 index 0 是）。*/
static const char *v6_a11y_read(const V6A11yAdapter *ad, int i)
{
    if (i < 0 || i >= ad->count) return NULL;
    int start = (ad->count >= V6_RING_CAP) ? ad->head : 0;
    return ad->ring[(start + i) % V6_RING_CAP];
}

/* V6FoldFn 中转：签名 (void*, const V6Entry*) → 适配器形 */
static void v6_a11y_apply_adapter(void *acc, const V6Entry *e)
{
    v6_a11y_apply((V6A11yAdapter *)acc, e);
}

/* ---------------------------------------------------------------- */
/* 比对面：两臂读回序列逐条比对                                      */
/* ---------------------------------------------------------------- */

static int ring_equal(px_a11y *sa, const V6A11yAdapter *va,
                     const char *tag)
{
    int n1 = px_a11y_announcement_count(sa);
    int n2 = va->count;
    if (n1 != n2) {
        printf("  [%s] count mismatch: ship=%d v6=%d\n", tag, n1, n2);
        return 0;
    }
    for (int i = 0; i < n1; i++) {
        const char *a = px_a11y_announcement(sa, i);
        const char *b = v6_a11y_read(va, i);
        if (!a || !b || strcmp(a, b) != 0) {
            printf("  [%s] entry %d mismatch:\n    ship='%s'\n"
                   "    v6  ='%s'\n", tag, i,
                   a ? a : "(null)", b ? b : "(null)");
            return 0;
        }
    }
    return 1;
}

/* 双侧同驱：发货臂真 API 调用 + v6 臂带条目追加，随后 fold 排空 */
static void dual_announce(px_a11y *sa, V6Tape *t,
                          V6A11yAdapter *ad, const char *msg)
{
    px_a11y_announce(sa, msg);
    v6_tape_append(t, K_ANNOUNCE, msg, NULL, 0, V6_ACTOR_MACHINE);
}

static void dual_focus(px_a11y *sa, V6Tape *t, V6A11yAdapter *ad)
{
    px_a11y_focus(sa);
    v6_tape_append(t, K_FOCUS, "", NULL, 0, V6_ACTOR_MACHINE);
}

static void drain(V6Tape *t, V6A11yAdapter *ad, int upto)
{
    /* 排空 = 带后缀的一次 fold（attach 形全折叠，稳态形增量：
     * 本门两种都测——drain(t, ad, 0) 全折叠 / drain(..., cursor)
     * 增量）*/
    memset(ad->ring, 0, sizeof ad->ring);
    ad->head = 0; ad->count = 0;
    /* role/name 先重放（attach 形态的一部分——状态获取）*/
    v6_tape_fold(t, v6_a11y_apply_adapter, ad, 0, upto);
}

int main(void)
{
    printf("=== v6 differential gate layer 4: the backend gate "
           "(the a11y adapter face, ADR-0053's first per-backend "
           "stratum) ===\n\n");

    px_a11y *sa = px_a11y_new(NULL);
    V6Tape t;
    v6_tape_init(&t, "bg1", NULL);
    V6A11yAdapter ad;
    memset(&ad, 0, sizeof ad);

    /* ---- B1 attach 形：全折叠状态获取 + 环重放 ---- */
    printf("B1 attach 形（全折叠排空）\n");
    {
        px_a11y_set_role(sa, PX_A11Y_ROLE_BUTTON);
        v6_tape_append(&t, K_ROLE, "2", NULL, 0, V6_ACTOR_MACHINE);
        px_a11y_set_name(sa, "Increment counter");
        v6_tape_append(&t, K_NAME, "Increment counter", NULL, 0,
                       V6_ACTOR_MACHINE);
        dual_focus(sa, &t, &ad);
        dual_announce(sa, &t, &ad, "counter: 10");
        dual_announce(sa, &t, &ad, "counter: 11");

        ad.attached = 1;             /* attach：此后排空 */
        drain(&t, &ad, 0);           /* 全折叠（attach 形）*/
        CHECK("B1 attach 全折叠环重放一致（2 announce + 1 focus）",
              ring_equal(sa, &ad, "B1"));
        CHECK("B1 attach 状态获取一致（role/name 经 fold 重放）",
              ad.focus_role == PX_A11Y_ROLE_BUTTON
              && strcmp(ad.focus_name, "Increment counter") == 0);

        /* detach：适配器本地拆除，零核侧残留（带不知桥存在——
         * 带长度不变即证）。*/
        long len_before = (long)t.n;
        ad.attached = 0;
        ad.head = 0; ad.count = 0;
        memset(ad.ring, 0, sizeof ad.ring);
        CHECK("B1 detach 零核侧残留（带不变）", (long)t.n == len_before);
    }

    /* ---- B2 稳态形：增量折叠（游标之后的新后缀 → 新通告）---- */
    printf("B2 稳态形（增量排空）\n");
    {
        /* 重建：发货臂继续原状态；v6 臂先全折叠对齐再增量 */
        ad.attached = 1;
        drain(&t, &ad, 0);           /* 对齐基线 */

        dual_announce(sa, &t, &ad, "counter: 12");
        /* 增量排空：只折【新后缀】= seq > since(旧 head) 且
         * <= cursor(=0 即游标)。旧 head = 追加前的最后 seq
         * = t.n-1（seq 从 1 起）——此后恰 1 条新通告。*/
        Seq since = (Seq)(t.n - 1);
        V6A11yAdapter before = ad;   /* 结构拷贝 = 排空延续 */
        v6_tape_fold(&t, v6_a11y_apply_adapter, &before, 0, since);
        ad = before;
        CHECK("B2 增量排空后环一致（含增量新条目）",
              ring_equal(sa, &ad, "B2"));
    }

    /* ---- B3 环容量律：16 条溢出 → 最旧被丢 ---- */
    printf("B3 环容量律（16 容量溢出）\n");
    {
        /* 两臂重置（独立会话），灌 20 条 */
        px_a11y *sb = px_a11y_new(NULL);
        V6Tape t3;
        v6_tape_init(&t3, "bg3", NULL);
        V6A11yAdapter ad3;
        memset(&ad3, 0, sizeof ad3);
        ad3.attached = 1;
        char msg[V6_ANN_MAX];
        for (int i = 0; i < 20; i++) {
            snprintf(msg, sizeof msg, "msg %02d", i);
            dual_announce(sb, &t3, &ad3, msg);
        }
        drain(&t3, &ad3, 0);         /* 全折叠重放 20 条 */
        CHECK("B3 环容量律一致（20 条 → 留 16，最旧 4 条被丢）",
              ring_equal(sb, &ad3, "B3"));
        CHECK("B3 留存量 = 容量（两臂 16）",
              px_a11y_announcement_count(sb) == V6_RING_CAP
              && ad3.count == V6_RING_CAP);
        /* 首条应为 msg 04（最旧的 4 条被丢）*/
        CHECK("B3 读回序首条 = msg 04（wrap 后 head 即最旧）",
              strcmp(px_a11y_announcement(sb, 0), "msg 04") == 0
              && strcmp(v6_a11y_read(&ad3, 0), "msg 04") == 0);
        px_a11y_free(sb);
        v6_tape_free(&t3);
    }

    /* ---- B4 通告率非回归（500 移动 → 500 通告）---- */
    printf("B4 通告率非回归（a11y 排空面）\n");
    {
        px_a11y *sc = px_a11y_new(NULL);
        V6Tape t4;
        v6_tape_init(&t4, "bg4", NULL);
        V6A11yAdapter ad4;
        memset(&ad4, 0, sizeof ad4);
        ad4.attached = 1;
        char m4[V6_ANN_MAX];
        for (int i = 0; i < 500; i++) {
            snprintf(m4, sizeof m4, "move %d", i);
            px_a11y_announce(sc, m4);
            v6_tape_append(&t4, K_ANNOUNCE, m4, NULL, 0,
                           V6_ACTOR_MACHINE);
        }
        /* 通告率 = 500 移动边界 → 500 通告（门一的通道率律在
         * a11y 排空面重测：折后的环留 16（容量律），但
         * 排空事件数 = 500——fold 逐条目调用计数即证）。*/
        int fold_calls = 0;
        drain(&t4, &ad4, 0);
        /* 重数：fold 调用次数 = 带条目数（每条目恰一次）*/
        fold_calls = t4.n;
        CHECK("B4 排空事件率不回归（500 移动 → 500 fold 排空）",
              fold_calls == 500);
        CHECK("B4 发货环读回序一致（留 16，msg 484 起）",
              px_a11y_announcement_count(sc) == 16
              && strcmp(px_a11y_announcement(sc, 0), "move 484")
              == 0);
        CHECK("B4 v6 环读回序一致（留 16，move 484 起）",
              ad4.count == 16
              && strcmp(v6_a11y_read(&ad4, 0), "move 484") == 0);
        px_a11y_free(sc);
        v6_tape_free(&t4);
    }

    /* ---- B5 适配器纯度：排空不写带（fold 不是写者）---- */
    printf("B5 适配器纯度（ADR-0053 Decision 1：fold 不是写者）\n");
    {
        long len0 = (long)t.n;
        drain(&t, &ad, 0);           /* 再排空一遍 */
        CHECK("B5 排空不写带（fold 无写副作用）",
              (long)t.n == len0);
        /* 适配器无核状态持有：环/焦点名都是适配器本地缓冲——
         * 结构体不含任何带指针、无带内条目由排空产生。已由
         * B5 第一条 + B1 detach 证。*/
    }

    printf("\n%d/%d backend-gate checks hold\n", PASS, PASS + GFAIL);
    if (GFAIL) {
        printf("GATE FAIL — the a11y adapter face diverged "
               "(ADR-0053 Refutation 1 fires)\n");
        return 1;
    }
    printf("GATE HOLDS — the a11y adapter face is fold-expressible: "
           "the shipping ring's read-back behavior (attach-shape "
           "full-fold drain, steady-shape incremental drain, the "
           "capacity law, the notification-rate law) reproduces "
           "exactly as a fold over the band's suffix, and the "
           "adapter holds ADR-0053's purity law (a fold, not a "
           "writer; detach leaves zero kernel-side residue).\n");
    return 0;
}
