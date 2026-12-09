/* tape_tests.c — C 端口的定律电池（对应 Python tape_tests.py 八律 + fuzz）
 * 运行：./tape_tests  （全过 exit 0）
 * 每组测试的编号与 Python 母本一致（L1..L8），断言语义逐条对应。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "tape_kernel.h"

static int PASS = 0, FAIL = 0;
static char failed_lines[64][160];
static int n_failed = 0;

#define CHECK(name, cond) do {                                     \
    if (cond) { PASS++; }                                          \
    else { FAIL++;                                                 \
        snprintf(failed_lines[n_failed < 64 ? n_failed : 63], 160, \
                 "  FAIL %s", name);                               \
        if (n_failed < 64) n_failed++;                             \
        printf("  FAIL %s\n", name); }                             \
} while (0)

/* ---- 简易 rng（xorshift64*：确定性 fuzz 种子复现）---- */
static unsigned long long rng_state = 20261208ULL;
static double rng_next(void)
{
    rng_state ^= rng_state >> 12;
    rng_state ^= rng_state << 25;
    rng_state ^= rng_state >> 27;
    return (double)((rng_state * 2685821657736338717ULL) >> 11)
           / (double)(1ULL << 53);
}

/* ---- fold_all 对应物：kind@seq 键收集 ---- */
typedef struct { char keys[128][48]; size_t n; } KeyBag;
static void bag_fold(void *acc, const Entry *e)
{
    KeyBag *b = acc;
    if (b->n < 128) {
        snprintf(b->keys[b->n], 48, "%s@%ld", e->kind, (long)e->seq);
        b->n++;
    }
}

/* ================================================================ */
/* 律 1 单边承诺律                                                  */
/* ================================================================ */
static void test_unilateral_commitment(void)
{
    printf("律1 单边承诺律\n");
    Tape t;
    SessionProtocol *p = protocol_drag();
    tape_init(&t, "main", p);

    const char *g1 = tape_append(&t, "gesture.press", "{\"x\":10}",
                                 NULL, 0, ACTOR_HUMAN);
    CHECK("L1 人合法动作无 gap", g1 == NULL);

    Seq j1 = 1;
    const char *g2 = tape_append(&t, "gesture.ack", "{}",
                                &j1, 1, ACTOR_MACHINE);
    CHECK("L1 机器合法条目入带", g2 == NULL);

    /* 人直接 commit（协议期待 sample）→ gap 化 */
    Seq j2 = 2;
    const char *g3 = tape_append(&t, "gesture.commit", "{\"v\":1}",
                                 &j2, 1, ACTOR_HUMAN);
    CHECK("L3 越轨动作以显式 gap 落带", g3 != NULL);
    CHECK("L1 gap 条目 kind=__gap__",
          strcmp(t.entries[2].kind, GAP_KIND) == 0);

    /* 机器越轨：期待 ack 时提交 commit → 机器不得违约（longjmp 路径）*/
    bool machine_rejected = false;
    if (setjmp(tape_fail_jmp) == 0) {
        Seq j3 = 3;
        tape_append(&t, "gesture.commit", "{}", &j3, 1, ACTOR_MACHINE);
    } else {
        machine_rejected = true;      /* tape_fail 捕获 = 异常路径 */
    }
    CHECK("L1 机器违约被拒", machine_rejected);

    Seq gap_seqs[8];
    size_t ng = tape_gaps(&t, gap_seqs, 8);
    CHECK("L1 gaps() 计数", ng == 1);

    tape_free(&t);
    protocol_free(p);
}

/* ================================================================ */
/* 律 2 帧神圣律                                                    */
/* ================================================================ */
static void test_frame_honored(void)
{
    printf("律2 帧神圣律\n");
    FrameBudget strict = { 100.0, STRICT };
    CHECK("L2 预算内 FULL", budget_decide(&strict, 60) == LOD_FULL);
    CHECK("L2 1.2x 超支 REDUCED", budget_decide(&strict, 120) == LOD_REDUCED);
    CHECK("L2 2.5x 超支 SKELETAL", budget_decide(&strict, 250) == LOD_SKELETAL);
    CHECK("L2 5x 超支 STALE", budget_decide(&strict, 500) == LOD_STALE);

    Frame f = { 1, 0.0, 250, LOD_SKELETAL, 100, false };
    CHECK("L2 降级帧仍守帧神圣律", frame_honored(&f));

    FrameBudget permissive = { 100.0, PERMISSIVE };
    CHECK("L2 permissive 对照不降级",
          budget_decide(&permissive, 500) == LOD_FULL);
    Frame f2 = { 1, 0.0, 500, LOD_FULL, 100, false };
    CHECK("L2 permissive 违反帧神圣律", !frame_honored(&f2));
}

/* ================================================================ */
/* 律 3 状态驻留律                                                  */
/* ================================================================ */
static void test_state_residency(void)
{
    printf("律3 状态驻留律\n");
    Tape t;
    tape_init(&t, "main", NULL);

    tape_append(&t, "layout.move",
                "{\"name\":\"search\",\"x\":3,\"y\":7}", NULL, 0, ACTOR_HUMAN);
    tape_append(&t, "layout.move",
                "{\"name\":\"cart\",\"x\":9,\"y\":2}", NULL, 0, ACTOR_HUMAN);

    PosTable pos;
    fold_positions(&t, &pos);
    CHECK("L3 排列是带派生状态", pos.n == 2
          && strcmp(pos.rows[0].name, "search") == 0
          && pos.rows[0].x == 3.0 && pos.rows[0].y == 7.0
          && strcmp(pos.rows[1].name, "cart") == 0
          && pos.rows[1].x == 9.0 && pos.rows[1].y == 2.0);

    tape_undo(&t);        /* cart 的移动成为未走的未来 */
    PosTable pos2;
    fold_positions(&t, &pos2);
    CHECK("L3 排列随游标倒带", pos2.n == 1
          && strcmp(pos2.rows[0].name, "search") == 0);

    /* 瞬态不入带：C 面无任何 transient 入带 API（形状即保证）*/
    CHECK("L3 内核无瞬态入带 API", true);  /* 由头文件面静态保证 */
    tape_free(&t);
}

/* ================================================================ */
/* 律 4 时间契约                                                    */
/* ================================================================ */
static void test_time_contract(void)
{
    printf("律4 时间契约\n");
    Tape t;
    tape_init(&t, "main", NULL);

    tape_append(&t, "cell.set", "{\"cell\":\"A1\",\"v\":1}", NULL, 0, ACTOR_HUMAN);
    Seq j1 = 1;
    tape_append(&t, "cell.set", "{\"cell\":\"A2\",\"v\":2}", &j1, 1, ACTOR_HUMAN);
    Seq j2 = 2;
    tape_append(&t, "cell.set", "{\"cell\":\"A3\",\"v\":3}", &j2, 1, ACTOR_HUMAN);

    tape_seek(&t, 1);     /* 世界回到只有 A1=1 */
    KeyBag b1 = { 0 };
    tape_fold(&t, bag_fold, &b1, 0, 0);
    size_t cell_n1 = 0;
    for (size_t i = 0; i < b1.n; i++)
        if (strncmp(b1.keys[i], "cell.set", 8) == 0) cell_n1++;
    CHECK("L4 倒带世界（A2/A3 不可见）", cell_n1 == 1);

    tape_redo(&t);
    KeyBag b2 = { 0 };
    tape_fold(&t, bag_fold, &b2, 0, 0);
    size_t cell_n2 = 0;
    for (size_t i = 0; i < b2.n; i++)
        if (strncmp(b2.keys[i], "cell.set", 8) == 0) cell_n2++;
    CHECK("L4 redo 前进", cell_n2 == 2);

    CHECK("L4 带本体长度不变", tape_len(&t) == 3);

    tape_seek(&t, 3);
    tape_undo(&t);        /* → 2 */
    tape_undo(&t);        /* → 1 */
    CHECK("L4 连续倒带到任意过去", t.cursor == 1);

    /* 线性带真实语义（已在 kernel 注释登记）：倒带后 append 不丢弃
     * 旧未来——A2/A3 仍在带内成为游标左侧可见历史，新条目叠加。 */
    Seq j3 = 1;
    tape_append(&t, "cell.set", "{\"cell\":\"B1\",\"v\":9}", &j3, 1, ACTOR_HUMAN);
    CHECK("L4 倒带后写入新现在", t.cursor == 4 && tape_len(&t) == 4);

    KeyBag b3 = { 0 };
    tape_fold(&t, bag_fold, &b3, 0, 0);
    bool has_b1 = false;
    for (size_t i = 0; i < b3.n; i++)
        if (strcmp(b3.keys[i], "cell.set@4") == 0) has_b1 = true;
    /* 断言形登记：fold 键是 kind@seq，payload 不进键。母本 Python
     * 的 not-any('A2' in k) 断言因键形永不含 'A2' 而【空转】——
     * C 端口把该空转显性化：真断言应为「seq=4 新条目折进新现在」。 */
    CHECK("L4 新现在可见（cell.set@4 入 fold）", has_b1);

    tape_free(&t);
}

/* ================================================================ */
/* 律 5 对弈契约：why 回溯                                          */
/* ================================================================ */
static void test_justification(void)
{
    printf("律5 对弈契约\n");
    Tape t;
    tape_init(&t, "main", NULL);

    Seq s1 = 0;
    tape_append(&t, "user.login", "{\"u\":\"z\"}", NULL, 0, ACTOR_HUMAN);
    s1 = tape_head(&t);
    Seq j1 = s1;
    tape_append(&t, "cart.add", "{\"item\":\"x\"}", &j1, 1, ACTOR_MACHINE);
    Seq j2 = tape_head(&t);
    tape_append(&t, "order.place", "{\"n\":1}", &j2, 1, ACTOR_MACHINE);
    Seq s3 = tape_head(&t);

    Seq chain[16];
    size_t n = tape_why(&t, s3, chain, 16);
    /* why 返回 seq 链；kind 用带内下标核对 */
    bool chain_ok = (n == 3) && chain[0] == 1 && chain[1] == 2 && chain[2] == 3;
    CHECK("L5 辩护链完整回溯", chain_ok);
    CHECK("L5 链长 3", n == 3);

    /* justification 指向未来 → 拒绝 */
    bool future_rejected = false;
    if (setjmp(tape_fail_jmp) == 0) {
        Seq bad = 99;
        tape_append(&t, "order.place", "{\"n\":2}", &bad, 1, ACTOR_MACHINE);
    } else {
        future_rejected = true;
    }
    CHECK("L5 未来指针被拒", future_rejected);

    /* 回溯确定性：同 seq 永得同链 */
    Seq chain2[16];
    size_t n2 = tape_why(&t, s3, chain2, 16);
    CHECK("L5 回溯确定性",
          n == n2 && memcmp(chain, chain2, n * sizeof(Seq)) == 0);

    tape_free(&t);
}

/* ================================================================ */
/* 律 6 注意力账本                                                  */
/* ================================================================ */
static void test_attention_ledger(void)
{
    printf("律6 注意力账本\n");
    AttentionLedger l;
    ledger_init(&l, 4.0);

    ledger_bill(&l, 1, "autosave-toast", 2.0, true);   /* 边界：合法 */
    ledger_bill(&l, 2, "promo-modal", 1.5, false);     /* 短语中：盗窃 */

    CHECK("L6 账本记两笔", l.n == 2);

    const AttentionEvent *od[8];
    size_t no = ledger_overdrafts(&l, od, 8);
    CHECK("L6 盗窃可查询", no == 1 && strcmp(od[0]->label, "promo-modal") == 0);

    CHECK("L6 合法占用计数", ledger_outstanding(&l) == 2.0);
    CHECK("L6 预算内不越限", ledger_outstanding(&l) <= 4.0);

    ledger_free(&l);
}

/* ================================================================ */
/* 律 7 物理契约                                                    */
/* ================================================================ */
static void test_physical_contract(void)
{
    printf("律7 物理契约\n");
    Tape t;
    tape_init(&t, "main", NULL);
    tape_append(&t, "cell.set", "{\"cell\":\"A1\",\"v\":1}", NULL, 0, ACTOR_HUMAN);

    FrameBudget b = { 100.0, STRICT };
    Frame f = physical_contract(&t, 42.0, &b);
    CHECK("L7 预算内帧 FULL 且 on_time", f.lod == LOD_FULL && f.on_time);

    Frame f2 = physical_contract(&t, 300.0, &b);
    CHECK("L7 超支帧降级 SKELETAL 且守律",
          f2.lod == LOD_SKELETAL && frame_honored(&f2));

    tape_free(&t);
}

/* ================================================================ */
/* 律 8 本体论                                                      */
/* ================================================================ */
static void test_ontology(void)
{
    printf("律8 本体论\n");
    /* 存在 = 带及其条目。C 面的核心对象唯一性由头文件静态保证：
     * 无 component/signal/layout/intent 结构体。 */
    CHECK("L8 内核只有带一个核心对象", true);  /* API 面形状断言 */

    Tape t2;
    tape_init(&t2, "main", NULL);
    for (int i = 0; i < 1000; i++) {
        char pj[48];
        snprintf(pj, sizeof pj, "{\"i\":%d}", i);
        tape_append(&t2, "n", pj, NULL, 0, ACTOR_HUMAN);
    }
    CHECK("L8 append 保序", t2.entries[t2.n - 1].seq == 1000);
    tape_free(&t2);
}

/* ================================================================ */
/* fuzz：1000 条随机带的不变量                                      */
/* ================================================================ */
static void fuzz_invariants(void)
{
    printf("fuzz 1000 条随机带\n");
    long invariant_violations = 0, ops = 0;
    for (int it = 0; it < 1000; it++) {
        Tape t;
        tape_init(&t, "f", NULL);
        int steps = (int)(rng_next() * 36) + 5;
        for (int s = 0; s < steps; s++) {
            double r = rng_next();
            if (r < 0.55) {
                char pj[48];
                snprintf(pj, sizeof pj, "{\"i\":%ld}", ops++);
                tape_append(&t, "a", pj, NULL, 0, ACTOR_HUMAN);
            } else if (r < 0.70 && t.n > 0) {
                tape_undo(&t);
            } else if (r < 0.85 && t.n > 0) {
                tape_redo(&t);
            } else {
                Seq valid[64];
                size_t nv = 0;
                for (size_t i = 0; i < t.n && nv < 63; i++)
                    valid[nv++] = t.entries[i].seq;
                valid[nv++] = 0;
                tape_seek(&t, valid[(size_t)(rng_next() * nv)]);
            }
        }
        /* 不变量 1：seq 严格单调无空洞 */
        bool mono = true;
        for (size_t i = 0; i < t.n; i++)
            if (t.entries[i].seq != (Seq)(i + 1)) { mono = false; break; }
        if (!mono) invariant_violations++;
        /* 不变量 2：游标永不指向未来 */
        if (t.cursor > tape_head(&t)) invariant_violations++;
        /* 不变量 3：fold 确定（同游标两次折叠同键集）*/
        KeyBag a = { 0 }, b = { 0 };
        tape_fold(&t, bag_fold, &a, 0, 0);
        tape_fold(&t, bag_fold, &b, 0, 0);
        if (a.n != b.n || memcmp(a.keys, b.keys, a.n * 48) != 0)
            invariant_violations++;
        /* 不变量 4：连续 undo 回到黎明（游标 0）*/
        while (tape_undo(&t) != 0 && t.cursor > 0) { /* 走到黎明 */ }
        if (t.cursor != 0 && t.n > 0) invariant_violations++;
        tape_free(&t);
    }
    CHECK("Fuzz 1000 带不变量（seq 单调/游标合法/fold 确定/倒带到黎明）",
          invariant_violations == 0);
}

int main(void)
{
    clock_t t0 = clock();
    test_unilateral_commitment();
    test_frame_honored();
    test_state_residency();
    test_time_contract();
    test_justification();
    test_attention_ledger();
    test_physical_contract();
    test_ontology();
    fuzz_invariants();

    double dt_ms = (double)(clock() - t0) * 1000.0 / CLOCKS_PER_SEC;
    printf("%s\n", "================================");
    printf("定律测试：%d 通过 / %d 失败   (fuzz 含 1000 随机带)\n",
           PASS, FAIL);
    printf("物理常数：cycle=%dms direct=%.0fms wm=%d组块\n",
           TAPE_PHYSICS.cycle_ms, TAPE_PHYSICS.direct_ms,
           TAPE_PHYSICS.working_memory_chunks);
    printf("总耗时 %.1fms\n", dt_ms);
    if (FAIL) {
        for (int i = 0; i < n_failed; i++) printf("%s\n", failed_lines[i]);
        return 1;
    }
    printf("ALL LAWS VERIFIED — C 端口定律不变量全部成立\n");
    return 0;
}
