/* tape_c7.h — 构造律 C7 会话类型完整形（tape_st.py 的 C 面）：
 * 分支（⊕/&）+ 递归（μ）+ 对偶——编译为哨兵 + 回跳表，分支
 * 感知步进，tape 的 gap 化路径零改动。
 *
 * 断言组（预注册，母本 tape_st.py 自检逐条对应）：
 *   ST1 展开形态：drag_choice 协议编译为线性步 + choice×n + end×m
 *      （哨兵在带内可数）。
 *   ST2 合法走线：sample×2→commit 全绿；直走 cancel 全绿
 *      （分支的另一支）。
 *   ST3 越轨拒收：menu.export 不在 drag 协议任何支上 → Gap。
 *   ST4 递归回环：sample×5→cancel（尾递归多次回跳）全绿。
 *   ST5 对偶侧：应答方执对偶协议走同一剧本也全绿。
 *   ST6 菜单协议（纯分支无递归）：menu.print 支全绿；
 *      开局前 export 被拒。
 *   ST7 支终回跳：print 支走完再选 export 支（⟨end⟩→choice）。
 *   ST8 Tape 集成：分支协议接进 v6_tape——合法走线入带 0 gap，
 *      越轨 kind gap 化（单边承诺律不动）。
 *   ST9 对偶对合：dual(dual(p)) 与 p 同形展开（教育级：
 *      编译后步序列逐项相等）。
 */
#ifndef TAPE_C7_H
#define TAPE_C7_H

static int st_all_ok(const V6Outcome *o, int n)
{
    for (int i = 0; i < n; i++) if (!o[i].ok) return 0;
    return n > 0;
}

/* 剧本步 (guard, kind) */
typedef struct { const char *g, *k; } Stk;

static int st_run(V6Protocol *sp, const Stk *script, int n,
                  V6Outcome *outs)
{
    for (int i = 0; i < n; i++)
        outs[i] = v6_session_step_ext(sp, strcmp(script[i].g, "H") == 0,
                                      script[i].k);
    return 0;
}

static void test_construct_session_types(void)
{
    printf("构造律 C7 会话类型完整形（分支+递归+对偶）\n");

    /* ---- drag_choice：press, ack, [sample*, ack*]*, (commit|cancel),
     *      ack——μ 递归 + 嵌套 ⊕ 分支（母本同形）---- */
    V6Proto *pdrag = v6_p_send("gesture.press",
        v6_p_recv("gesture.ack",
            v6_p_rec("L",
                v6_p_choose(
                    v6_p_send("gesture.sample",
                        v6_p_recv("gesture.ack", v6_p_var("L"))),
                    v6_p_choose(
                        v6_p_send("gesture.commit",
                            v6_p_recv("gesture.ack", v6_p_nil())),
                        v6_p_send("gesture.cancel",
                            v6_p_recv("gesture.ack", v6_p_nil())))))));

    V6Protocol *sp = v6_proto_compile(pdrag);
    int nchoice = 0, nend = 0;
    for (int i = 0; i < sp->nsteps; i++) {
        const char *k = sp->steps[i].kind;
        if ((unsigned char)k[0] == 0xC2) {
            if (strcmp(k, "\u00abchoice\u00bb") == 0) nchoice++;
            if (strcmp(k, "\u00abend\u00bb") == 0) nend++;
        }
    }
    CHECK("ST1 drag_choice 编译出线性步+分支哨兵+支终哨兵",
          sp->nsteps > 8 && nchoice == 2 && nend >= 1);

    /* ---- ST2 合法走线：sample×2→commit ---- */
    Stk s1[] = {
        {"H", "gesture.press"}, {"M", "gesture.ack"},
        {"H", "gesture.sample"}, {"M", "gesture.ack"},
        {"H", "gesture.sample"}, {"M", "gesture.ack"},
        {"H", "gesture.commit"}, {"M", "gesture.ack"},
    };
    V6Protocol *sp1 = v6_proto_compile(pdrag);
    V6Outcome o1[8];
    st_run(sp1, s1, 8, o1);
    CHECK("ST2 合法走线 sample×2→commit 全绿", st_all_ok(o1, 8));
    v6_protocol_free(sp1);

    /* ---- ST2b 直走 cancel（分支另一支）---- */
    Stk s2[] = {
        {"H", "gesture.press"}, {"M", "gesture.ack"},
        {"H", "gesture.cancel"}, {"M", "gesture.ack"},
    };
    V6Protocol *sp2 = v6_proto_compile(pdrag);
    V6Outcome o2[4];
    st_run(sp2, s2, 4, o2);
    CHECK("ST2b 直走 cancel 全绿（分支另一支）", st_all_ok(o2, 4));
    v6_protocol_free(sp2);

    /* ---- ST3 越轨拒收 ---- */
    Stk s3[] = {
        {"H", "gesture.press"}, {"M", "gesture.ack"},
        {"H", "menu.export"},
    };
    V6Protocol *sp3 = v6_proto_compile(pdrag);
    V6Outcome o3[3];
    st_run(sp3, s3, 3, o3);
    CHECK("ST3 越轨 menu.export 被拒（Gap 显式）",
          o3[0].ok && o3[1].ok && !o3[2].ok);
    v6_protocol_free(sp3);

    /* ---- ST4 递归回环：sample×5→cancel ---- */
    Stk s4[14];
    s4[0] = (Stk){"H", "gesture.press"}; s4[1] = (Stk){"M", "gesture.ack"};
    for (int r = 0; r < 5; r++) {
        s4[2 + 2*r]     = (Stk){"H", "gesture.sample"};
        s4[2 + 2*r + 1]  = (Stk){"M", "gesture.ack"};
    }
    s4[12] = (Stk){"H", "gesture.cancel"}; s4[13] = (Stk){"M", "gesture.ack"};
    V6Protocol *sp4 = v6_proto_compile(pdrag);
    V6Outcome o4[14];
    st_run(sp4, s4, 14, o4);
    CHECK("ST4 递归回环 sample×5→cancel 全绿（尾递归多跳）",
          st_all_ok(o4, 14));
    v6_protocol_free(sp4);

    /* ---- ST5 对偶侧：应答方执对偶协议走同一剧本 ---- */
    V6Proto *pdual = v6_proto_dual(pdrag);
    V6Protocol *sp5 = v6_proto_compile(pdual);
    /* 对偶协议 guard 对换：responder 侧把 actor 翻转解释 */
    V6Outcome o5[8];
    for (int i = 0; i < 8; i++)
        o5[i] = v6_session_step_ext(sp5, strcmp(s1[i].g, "H") != 0,
                                    s1[i].k);
    CHECK("ST5 对偶侧（应答方执对偶协议走剧本1）全绿",
          st_all_ok(o5, 8));
    v6_protocol_free(sp5);

    /* ---- ST9 对偶对合：dual(dual(p)) 编译后步序列同形 ---- */
    V6Proto *pdd = v6_proto_dual(pdual);
    V6Protocol *spdd = v6_proto_compile(pdd);
    int same = spdd->nsteps == sp->nsteps;
    if (same)
        for (int i = 0; i < sp->nsteps; i++)
            if (sp->steps[i].guard != spdd->steps[i].guard
                || strcmp(sp->steps[i].kind, spdd->steps[i].kind) != 0)
                { same = 0; break; }
    CHECK("ST9 对偶对合 dual∘dual = id（编译步序列逐项相等）", same);
    v6_proto_free(pdd);
    v6_protocol_free(spdd);

    /* ---- ST6 菜单协议（纯分支无递归）---- */
    V6Proto *pmenu = v6_p_send("menu.open",
        v6_p_recv("menu.ack",
            v6_p_choose(
                v6_p_send("menu.export",
                    v6_p_recv("menu.done", v6_p_nil())),
                v6_p_send("menu.print",
                    v6_p_recv("menu.done", v6_p_nil())))));
    Stk sm[] = {
        {"H", "menu.open"}, {"M", "menu.ack"},
        {"H", "menu.print"}, {"M", "menu.done"},
    };
    V6Protocol *spm = v6_proto_compile(pmenu);
    V6Outcome om[4];
    st_run(spm, sm, 4, om);
    CHECK("ST6 菜单协议 menu.print 支全绿", st_all_ok(om, 4));

    /* 坏剧本：开局前 export（新编译实例——走完 print 支后 spm
     * 游标已在支终，⟨end⟩ 回跳语义下 export 是合法再选；「开局」
     * 语义须从 i=0 起判——母本同形：新协议实例走剧本）*/
    Stk sbad[] = { {"H", "menu.export"} };
    V6Protocol *spm2 = v6_proto_compile(pmenu);
    V6Outcome obad[1];
    st_run(spm2, sbad, 1, obad);
    CHECK("ST6b 坏剧本开局前 menu.export 被拒", !obad[0].ok);
    v6_protocol_free(spm2);

    /* ---- ST7 支终回跳：print 支走完再选 export 支 ---- */
    Stk sre[] = {
        {"H", "menu.open"}, {"M", "menu.ack"},
        {"H", "menu.print"}, {"M", "menu.done"},
        {"H", "menu.export"}, {"M", "menu.done"},
    };
    V6Protocol *spre = v6_proto_compile(pmenu);
    V6Outcome ore[6];
    st_run(spre, sre, 6, ore);
    CHECK("ST7 支终回跳（⟨end⟩→choice 再选另一支）",
          st_all_ok(ore, 6));
    v6_protocol_free(spre);
    v6_protocol_free(spm);
    v6_proto_free(pmenu);

    /* ---- ST8 Tape 集成：分支协议接进 v6_tape ---- */
    V6Protocol *spt = v6_proto_compile(pdrag);
    V6Tape t;
    v6_tape_init(&t, "st", spt);
    const char *kinds[] = { "gesture.press", "gesture.ack",
                            "gesture.sample", "gesture.ack",
                            "gesture.cancel", "gesture.ack" };
    const bool humans[] = { true, false, true, false, true, false };
    size_t gaps = 0, appended = 0;
    for (int i = 0; i < 6; i++) {
        const char *gr = v6_tape_append(&t, kinds[i], "{}", NULL, 0,
            humans[i] ? V6_ACTOR_HUMAN : V6_ACTOR_MACHINE);
        if (gr) gaps++;
        else appended++;
    }
    CHECK("ST8 合法走线入带 6 条 0 gap（gap 化路径零改动）",
          appended == 6 && gaps == 0);
    const char *gr = v6_tape_append(&t, "menu.export", "{}", NULL, 0,
                                    V6_ACTOR_HUMAN);
    CHECK("ST8b 越轨 menu.export gap 化（未弹窗未吞——单边承诺律）",
          gr != NULL);
    v6_tape_free(&t);
    v6_protocol_free(spt);   /* ASan 首跑发现（ADR-0061 P2a）：
                              * ST8 编译产物 spt 从未释放——
                              * 717B/36 对泄漏的唯一来源。 */

    v6_protocol_free(sp);
    v6_proto_free(pdual);
    v6_proto_free(pdrag);
}

#endif /* TAPE_C7_H */
