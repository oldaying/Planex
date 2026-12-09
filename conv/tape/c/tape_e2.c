/* tape_e2.c — ADR-0051 范式检查腿的 C 移植（三语言同面纪律的第三面）
 *
 * 场景与断言逐条对应 Python 母本 conv/tape/tape_e2_tearing.py：
 *   E2 corpus 惯用法（preset 切换：一个逻辑移动 = chips、tools 两条顺序写入）
 *   在带式内核上重放，xorshift64 种子 0x9E3779B97F4A7C15（E2 工程腿的约定），
 *   载荷整值两端点严格变化，无巧合掩蔽。
 *
 * 两臂：
 *   push — 发货引擎的逐写通告形状搬上带：写一后立即通告 → 500/500 撕裂
 *          （撕裂是逐写推送形状的属性，不是任何引擎的缺陷）
 *   tape — 通告锚在逻辑移动边界（带的自然形态）→ 0 撕裂、
 *          500 次通告恰每移动一次、500 次菱形重算恰每移动一次
 *          （发货内核实测：撕裂 500/500，菱形 1000 — measurements/e2-tearing-leg/）
 *
 * 运行：./tape_e2   （全过 exit 0；任何断言破 → exit 3）
 * 数据：写 tape_e2_tearing_c.csv（与 Python 侧 CSV 同列，可对勘）
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tape_kernel.h"

/* ---- E2 工程腿的 xorshift64 约定（种子可重置，两臂同起点）---- */
static unsigned long long XS = 0x9E3779B97F4A7C15ULL;
static unsigned long long xs64(void)
{
    XS ^= (XS << 13) & 0xFFFFFFFFFFFFFFFFULL;
    XS ^= XS >> 7;
    XS ^= (XS << 17) & 0xFFFFFFFFFFFFFFFFULL;
    return XS;
}

#define MOVES 500

static int PASS = 0, FAIL = 0;
#define CHECK(name, cond) do {                  \
    if (cond) { PASS++; }                       \
    else { FAIL++; printf("  FAIL %s\n", name); } \
} while (0)

/* ---- 世界读取：折叠可见切片，取 chips/tools 当前值 ---- */
typedef struct { long chips, tools; } World;
static void world_fold(void *acc, const Entry *e)
{
    World *w = acc;
    if (strcmp(e->kind, "estimate.chips") == 0)
        w->chips = strtol(e->payload, NULL, 10);
    else if (strcmp(e->kind, "estimate.tools") == 0)
        w->tools = strtol(e->payload, NULL, 10);
}

/* 可见切片 = 带在游标处的条目（含 since/until 窗口的 fold 语义：
 * tape_fold 的 until 游标上限内、seq>since 的折叠）*/
static World world(const Tape *t, int *reads)
{
    World w = {0, 0};
    tape_fold(t, world_fold, &w, t->cursor, 0);
    if (reads) (*reads)++;
    return w;
}

/* 菱形派生：C = chips + tools（重算计数器对勘发货内核）*/
static long diamond(const Tape *t, int *recomputes)
{
    World w = world(t, NULL);
    if (recomputes) (*recomputes)++;
    return w.chips + w.tools;
}

typedef struct {
    int firings, torn, recomputes;
} ArmResult;

/* arm: 0 = push（逐写通告，发货形状搬上带）；1 = tape（通告锚在移动边界）*/
static ArmResult run_arm(int tape_mode)
{
    Tape t;
    tape_init(&t, "e2", NULL);
    ArmResult r = {0, 0, 0};

    for (int m = 0; m < MOVES; m++) {
        long nc = (long)(xs64() % 1000) + 1;   /* 严格变化的新值 */
        long nt = (long)(xs64() % 1000) + 1;
        char pch[32], pto[32];
        snprintf(pch, sizeof pch, "%ld", nc);
        snprintf(pto, sizeof pto, "%ld", nt);

        Seq s1 = tape_head(&t) + 1;
        tape_append(&t, "estimate.chips", pch, NULL, 0, ACTOR_HUMAN);
        if (!tape_mode) {                       /* push：写一后立即通告 */
            World w = world(&t, NULL);
            r.firings++;
            if (w.chips == nc && w.tools != nt) r.torn++;   /* 半应用世界 */
        }
        tape_append(&t, "estimate.tools", pto, &s1, 1, ACTOR_HUMAN);
        if (!tape_mode) {                       /* push：写二后再通告（相干）*/
            World w = world(&t, NULL);
            r.firings++;
            if (!(w.chips == nc && w.tools == nt)) r.torn++;
        }
        if (tape_mode) {                        /* tape：移动边界通告 */
            World w = world(&t, NULL);
            r.firings++;
            if (!(w.chips == nc && w.tools == nt)) r.torn++;
        }
        diamond(&t, &r.recomputes);             /* 每逻辑移动恰一次 */
    }

    /* 伴随断言：undo 只移游标、带本体不变；why 链可达头；零 gap */
    size_t n_before = tape_len(&t);
    tape_undo(&t); tape_undo(&t);
    CHECK("undo 只移游标，带本体不变", tape_len(&t) == n_before);
    tape_redo(&t); tape_redo(&t);
    Seq chain[64];
    size_t nchain = tape_why(&t, tape_head(&t), chain, 64);
    CHECK("why 链可达且含头", nchain > 0 && chain[nchain - 1] == tape_head(&t));
    CHECK("零 gap（人机合作全程合法）", tape_gaps(&t, NULL, 0) == 0);

    tape_free(&t);
    return r;
}

int main(void)
{
    ArmResult push = run_arm(0);
    XS = 0x9E3779B97F4A7C15ULL;                /* 种子回绕：第二臂同起点 */
    ArmResult tp = run_arm(1);

    CHECK("push 臂撕裂为真（旧内核形状搬上带，撕裂随之而来）",
          push.torn == MOVES);
    CHECK("tape 臂撕裂为零（通告锚在移动边界）", tp.torn == 0);
    CHECK("tape 臂通告恰每移动一次", tp.firings == MOVES);
    CHECK("tape 臂菱形重算恰每移动一次（旧内核实测=1000）",
          tp.recomputes == MOVES);

    FILE *csv = fopen("tape_e2_tearing_c.csv", "w");
    if (csv) {
        fprintf(csv, "# tape_e2_tearing_c — ADR-0051 paradigm-check leg, C port: "
                      "the E2 corpus idiom replayed on the tape kernel\n");
        fprintf(csv, "arm,moves,channel_firings,torn_firings,"
                     "coherent_firings,derived_recomputes\n");
        fprintf(csv, "push,%d,%d,%d,%d,%d\n",
                MOVES, push.firings, push.torn, push.firings - push.torn,
                push.recomputes);
        fprintf(csv, "tape,%d,%d,%d,%d,%d\n",
                MOVES, tp.firings, tp.torn, tp.firings - tp.torn,
                tp.recomputes);
        fclose(csv);
    }

    printf("push 臂（逐写通告形状搬上带）: %d moves, %d firings, torn=%d, "
           "diamond=%d\n", MOVES, push.firings, push.torn, push.recomputes);
    printf("tape 臂（通告锚在移动边界）  : %d moves, %d firings, torn=%d, "
           "diamond=%d\n", MOVES, tp.firings, tp.torn, tp.recomputes);

    if (FAIL) {
        printf("SELF-JUDGE: FAIL (%d)\n", FAIL);
        return 3;
    }
    printf("SELF-JUDGE: PASS\n");
    return 0;
}
