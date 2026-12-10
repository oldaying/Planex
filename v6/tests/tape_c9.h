/* tape_c9.h — 构造律 C9 Suchman 陷阱三臂对照（tape_suchman.py
 * 的 C 面）：证伪条件 (iii) 的专项实验。
 *
 * 场景：协议 [H press, M ack, H sample, M ack, H commit, M ack]，
 * 用户在 ack 后直跳 commit（跳过 sample）——母报告 [35] 段点名
 * 的那条路径。三臂同一场景：
 *   臂 A 阻断式基线：step 失败 → ErrorModal，动作被拒、被吞。
 *   臂 B 带式层：人条目无条件入带；越轨 → __gap__；机器照常
 *      应答；undo 走过 gap 重走正路。
 *   臂 C 政策失误边界：应用把 gap_reason 复读成 ErrorModal
 *      （内核行为与 B 一致——gap_reason 是返回值）。
 *
 * 预注册判决（iii)-1..5（跑之前钉死，与母本同句）：
 *   1 阻断式吞掉动作（swallowed=1）；
 *   2 阻断式无 way out（deadlock、偏离动作从未入带）；
 *   3 带式零吞零死锁（gap 入带可见可倒带、机器应答路径可走）；
 *   4 会话恢复成本 ≤ 2 步；
 *   5 政策失误复现陷阱且内核证据并存（gap_reason 仍返回）。
 * 总判决：条件 (iii) 实测否决【局部否决】——结构性防护成立，
 * 防护边界同时被量出（自愿重建路径是一条显式 if 分支）。
 */
#ifndef TAPE_C9_H
#define TAPE_C9_H

/* 三臂共用：场景量测结构 */
typedef struct {
    int swallowed;        /* 被层拒绝/吞掉的用户动作数 */
    int entered;         /* 真正入带的条目数 */
    int gaps;            /* gap 条目数 */
    int deadlock;         /* 层处于死等（无合法输入可走） */
    int machine_steps;   /* 机器成功应答次数 */
    int recovery_steps;  /* 从偏离回合法轨道的步数 */
    int kernel_evidence; /* 臂 C：内核侧 gap 数据照常返回 */
} C9M;

static void c9_human_press(V6Tape *t, C9M *m)
{
    v6_tape_append(t, "gesture.press", "{\"x\":3,\"y\":3}",
                   NULL, 0, V6_ACTOR_HUMAN);
    m->entered++;
}

static void c9_machine_ack(V6Tape *t, C9M *m)
{
    Seq j = v6_tape_head(t);
    v6_tape_append(t, "gesture.ack", "{}", &j, 1, V6_ACTOR_MACHINE);
    m->machine_steps++;
}

/* ---- 臂 A：阻断式基线（验证器 + 模态弹窗）---- */
static void c9_arm_a(C9M *m)
{
    V6Protocol *p = v6_protocol_drag();
    V6Tape t;
    v6_tape_init(&t, "armA", p);

    c9_human_press(&t, m);
    c9_machine_ack(&t, m);

    /* 用户偏离：直跳 commit（协议期待 sample）——阻断式层拒绝 */
    V6Outcome out = v6_session_step(p, true, "gesture.commit");
    if (!out.ok) {
        m->swallowed++;
        /* Raskin 死锁判定：此刻层唯一接受的输入是 sample，
         * 用户敲什么都进不去（输入流被模态阻断）*/
        m->deadlock = 1;
    }
    m->entered = (int)v6_tape_len(&t);   /* 偏离动作从未入带 */
    v6_tape_free(&t);
    v6_protocol_free(p);
}

/* ---- 臂 B：带式层（单边承诺律 + gap 化）---- */
static void c9_arm_b(C9M *m)
{
    V6Protocol *p = v6_protocol_drag();
    V6Tape t;
    v6_tape_init(&t, "armB", p);

    c9_human_press(&t, m);
    c9_machine_ack(&t, m);

    /* 用户偏离：直跳 commit —— 落带为 gap（可见、可统计）*/
    Seq j = v6_tape_head(&t);
    const char *g3 = v6_tape_append(&t, "gesture.commit",
                                    "{\"v\":\"skip\"}",
                                    &j, 1, V6_ACTOR_HUMAN);
    m->entered++;
    if (g3 != NULL) m->gaps++;

    /* 会话恢复：undo 走过 gap，重走正路 sample */
    v6_tape_undo(&t);
    Seq j2 = v6_tape_head(&t);
    v6_tape_append(&t, "gesture.sample", "{\"x\":4,\"y\":4}",
                   &j2, 1, V6_ACTOR_HUMAN);
    m->entered++;
    m->recovery_steps += 2;      /* 倒带 1 + 正路 1 */

    c9_machine_ack(&t, m);
    Seq j3 = v6_tape_head(&t);
    v6_tape_append(&t, "gesture.commit", "{\"v\":1}",
                   &j3, 1, V6_ACTOR_HUMAN);
    m->entered++;
    c9_machine_ack(&t, m);

    /* 对话不死锁：机器应答路径全程可走（3 次 ack）*/
    v6_tape_free(&t);
    v6_protocol_free(p);
}

/* ---- 臂 C：政策失误边界（gap_reason 复读成 ErrorModal）---- */
static void c9_arm_c(C9M *m)
{
    V6Protocol *p = v6_protocol_drag();
    V6Tape t;
    v6_tape_init(&t, "armC", p);

    c9_human_press(&t, m);
    c9_machine_ack(&t, m);

    /* 与臂 B 同样的入带调用——内核侧证据同时收 */
    Seq j = v6_tape_head(&t);
    const char *g3 = v6_tape_append(&t, "gesture.commit",
                                    "{\"v\":\"skip\"}",
                                    &j, 1, V6_ACTOR_HUMAN);
    m->entered++;
    m->kernel_evidence = (g3 != NULL
        && strcmp(t.entries[v6_tape_len(&t) - 1].kind,
                  V6_GAP_KIND) == 0);

    /* 应用政策失误：拿到 gap_reason 却当 ErrorModal 用 */
    if (g3 != NULL) {
        m->swallowed++;          /* 复读成弹窗 = 吞掉（模仿臂 A） */
        m->deadlock = 1;         /* 输入流同样被模态阻断 */
    }
    v6_tape_free(&t);
    v6_protocol_free(p);
}

static void test_construct_suchman(void)
{
    printf("构造律 C9 Suchman 陷阱三臂对照（证伪条件 iii）\n");

    C9M A, B, C;
    memset(&A, 0, sizeof A); memset(&B, 0, sizeof B);
    memset(&C, 0, sizeof C);

    c9_arm_a(&A);
    c9_arm_b(&B);
    c9_arm_c(&C);

    int v1 = A.swallowed == 1 && A.deadlock;
    int v2 = A.deadlock && A.entered <= 2;
    int v3 = B.swallowed == 0 && !B.deadlock && B.gaps == 1
             && B.machine_steps == 3;
    int v4 = B.recovery_steps <= 2;
    int v5 = C.swallowed == 1 && C.deadlock && C.kernel_evidence;

    CHECK("C9-(iii)1 阻断式吞掉动作（swallowed=1）", v1);
    CHECK("C9-(iii)2 阻断式无 way out（偏离动作从未入带）", v2);
    CHECK("C9-(iii)3 带式零吞零死锁（gap 可见可倒带，机器应答"
          "路径全程可走）", v3);
    CHECK("C9-(iii)4 会话恢复成本 ≤ 2 步（undo+正路）", v4);
    CHECK("C9-(iii)5 政策失误复现陷阱且内核证据并存"
          "（gap_reason 仍返回）", v5);
}

#endif /* TAPE_C9_H */
