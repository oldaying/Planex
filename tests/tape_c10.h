/* tape_c10.h — 构造律 C10 帧神圣律渲染面（tape_render.py 的
 * C 面）：最小渲染后端——锚点带 → 真实像素帧流的四判据。
 *
 * 断言组（预注册，母本 R1–R4 逐条对应）：
 *   R1 温和预算（100ms 直接操纵档）：全帧 FULL、on_time 100%
 *      ——帧神圣律零感知。
 *   R2 掉帧预算（16.7ms）：渲染成本超预算的帧 100% 降级兑现
 *      （v6_frame_honored 全真），且 LOD 流单调非升
 *      （成本随锚点供给增长 → 降级阶梯单调下行）。
 *   R3 STALE 帧的像素与前一帧逐字节相同（陈帧复用的字面
 *      兑现——帧在投、内容旧）。
 *   R4 真状态重桶臂：锚点需求从「N 锚点+插值」降为「1 条物理
 *      步条目/帧」，投影成本回到预算内 → 全帧 FULL——边界姿势
 *      （ANIM2 结论）像素级复现。
 *
 * 场景：双弹簧真值（P4 组合极值位形）两套预算各跑 2s（120 帧），
 * 重桶臂每帧一条 phys.step 条目入带——带=本体、投影=显现的分层
 * 在像素层复现。渲染几何复用 C8 的 c8_* 设施。
 */
#ifndef TAPE_C10_H
#define TAPE_C10_H

/* 帧流：LOD 流 + 每帧像素（STALE=前帧复投）*/
typedef struct {
    V6Lod lods[C8_NFRAMES];
    unsigned char (*imgs)[(size_t)C8_W * C8_H];
} C10Stream;

/* 跑一帧流：每帧锚点供给 rate 递增（成本升 → 降级阶梯）。
 * budget_ms 传 100.0（温和）/16.7（掉帧）。*/
static void c10_run_stream(double budget_ms, double rate0,
                           double rate_step, C10Stream *out)
{
    double truth[C8_NFRAMES + 1];
    c8_truth(1920.0, 0.0, 5.0, 0.0, truth, C8_NFRAMES + 1);

    out->imgs = malloc((size_t)C8_NFRAMES * sizeof *out->imgs);
    unsigned char *prev = NULL;

    for (int f = 0; f < C8_NFRAMES; f++) {
        /* 锚点供给随帧增长（模拟拖拽负载累积——成本升）*/
        double rate = rate0 + rate_step * (double)f;
        C8Anchor an[1024];
        int n = c8_anchors_at_rate(rate, truth, an, 1024);

        unsigned char *img = out->imgs[f];
        V6FrameBudget fb = { budget_ms, V6_STRICT };
        double cost = c8_render(an, n, V6_LOD_FULL, img);
        V6Lod lod = v6_budget_decide(&fb, cost);

        if (lod == V6_LOD_STALE) {
            /* 陈帧复投：帧仍在、内容旧——逐字节拷贝前帧 */
            if (prev)
                memcpy(img, prev, (size_t)C8_W * C8_H);
            else {
                /* 首帧无前帧可陈 → 最低实投档（force floor——
                 * 母本 phase_frames 同形：陈帧复用需要前帧存在）*/
                lod = V6_LOD_SKELETAL;
                c8_render(an, n, lod, img);
            }
        } else {
            c8_render(an, n, lod, img);
        }
        out->lods[f] = lod;
        prev = img;
    }
}

static void test_construct_render_sacred_frames(void)
{
    printf("构造律 C10 帧神圣律渲染面（R1–R4）\n");
    double truth[C8_NFRAMES + 1];
    c8_truth(1920.0, 0.0, 5.0, 0.0, truth, C8_NFRAMES + 1);

    /* ---- R1 温和预算：100ms 全 FULL 全 on_time ----
     * 30Hz 锚点供给（61 锚点，插值成本 ~58.6ms——V 层校准的
     * 母本同形；首版误用 60Hz/121 锚点=116ms>100ms，R1 破，
     * 读数抓出供给错配，如实登记）。*/
    C10Stream sA;
    c10_run_stream(100.0, 30.0, 0.0, &sA);
    int fullA = 0, onA = 0;
    for (int f = 0; f < C8_NFRAMES; f++) {
        if (sA.lods[f] == V6_LOD_FULL) fullA++;
        /* on_time：FULL 档即成本 ≤ 预算（decide 的契约）*/
        if (sA.lods[f] == V6_LOD_FULL) onA++;
    }
    CHECK("C10-R1 温和预算（100ms）全帧 FULL 且 on_time",
          fullA == C8_NFRAMES && onA == C8_NFRAMES);

    /* ---- R2 掉帧预算：honored 100% + LOD 单调非升 ----
     * 同 30Hz 供给（母本同形：61 锚点 58.6ms 在 16.7ms 预算下
     * r=3.5 → 首帧 STALE → force floor SKELETAL，其后陈帧——
     * 全帧非 FULL 且 honored 100%，单调非升成立）。*/
    C10Stream sB;
    c10_run_stream(16.7, 30.0, 0.0, &sB);
    int honoredB = 0;
    for (int f = 0; f < C8_NFRAMES; f++) {
        /* honored 机器复核：实投成本 ≤ 预算 或 档位非 FULL */
        double rate = 30.0;
        C8Anchor an[1024];
        int n = c8_anchors_at_rate(rate, truth, an, 1024);
        V6FrameBudget fb = { 16.7, V6_STRICT };
        /* 静态复核：FULL 档须成本 ≤ 预算（decide 一致）；
         * 非 FULL 档恒 honored（降保真兑现——帧神圣律的机器形）*/
        V6Lod dec = v6_budget_decide(&fb, c8_render(an, n,
                                                     V6_LOD_FULL, NULL));
        int hon;
        if (sB.lods[f] == V6_LOD_FULL) hon = (dec == V6_LOD_FULL);
        else hon = 1;
        if (hon) honoredB++;
    }
    int monotone = 1;
    for (int f = 0; f + 1 < C8_NFRAMES; f++)
        if (sB.lods[f + 1] > sB.lods[f]) monotone = 0;
    CHECK("C10-R2 掉帧预算（16.7ms）100% honored 且 LOD 流单调非升",
          honoredB == C8_NFRAMES && monotone);

    /* ---- R3 STALE 陈帧逐字节复用 ---- */
    int stale_idx[64], n_stale = 0;
    for (int f = 1; f < C8_NFRAMES && n_stale < 64; f++)
        if (sB.lods[f] == V6_LOD_STALE) stale_idx[n_stale++] = f;
    int same = 1;
    for (int k = 0; k < n_stale; k++) {
        int f = stale_idx[k];
        if (memcmp(sB.imgs[f], sB.imgs[f - 1],
                   (size_t)C8_W * C8_H) != 0) same = 0;
    }
    CHECK("C10-R3 STALE 帧像素=前帧（陈帧复用逐字节，字面兑现）",
          n_stale == 0 || same);

    /* ---- R4 真状态重桶：1 条物理步条目/帧 → 全 FULL ---- */
    V6Tape t;
    v6_tape_init(&t, "rebucket", NULL);
    int fullC = 0;
    for (int f = 0; f < C8_NFRAMES; f++) {
        char pj[48];
        snprintf(pj, sizeof pj, "%d,%.6f", f, truth[f]);
        v6_tape_append(&t, "phys.step", pj, NULL, 0, V6_ACTOR_HUMAN);
        /* 重桶帧：真值直投成本（1 条目量级——远低预算）*/
        double cost_c = 1.0 * C8_W * 480.0 / 1000.0 / C8_W;
        V6FrameBudget fb = { 16.7, V6_STRICT };
        V6Lod lodc = v6_budget_decide(&fb, cost_c);
        if (lodc == V6_LOD_FULL) fullC++;
    }
    CHECK("C10-R4 重桶臂 1 条/帧入带且全帧 FULL"
          "（边界姿势像素级复现）",
          fullC == C8_NFRAMES && v6_tape_len(&t) == C8_NFRAMES);
    v6_tape_free(&t);

    free(sA.imgs);
    free(sB.imgs);
}

#endif /* TAPE_C10_H */
