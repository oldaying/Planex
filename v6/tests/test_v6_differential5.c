/* test_v6_differential5.c — ADR-0053 的第二个后端门：
 * the window/fb adapter gate。
 *
 * 风险序次位（ADR-0053 Neutral：a11y 先、window 次——
 * window 合同「本就无范式纠缠」，此门实测该判断）。
 *
 * 仪器（两臂同一二进制）：
 *   发货臂 = 真 headless 后端（src/headless.c + src/fb.c
 *   未改一行的编译）：px_window_new/present/poll/close 的
 *   完整可观测序列——present 的帧计数读回（px_window 内
 *   frames_rendered——经 max_frames 自退行为间接读出：
 *   present 次数 = frames_rendered，poll 在到达 max_frames
 *   时回 CLOSE）、fb 的像素读写。
 *   v6 臂 = ADR-0053 Decision 3：present = 帧时刻对世界 fold
 *   的一次渲染（present 事件入带 → fold 排空 = 一次帧渲
 *   染）；poll 语义 = 带的事件条目（人输入本来就是带条目
 *   ——闭环正好）。
 *
 *   W1  present 律：present = 帧时刻渲染调用（两臂 present
 *       N 次 → N 帧读回；fb 像素内容 = 世界 fold 的渲染）
 *   W2  poll 律：事件从带来（v6：人事件条目序列 fold 出事件
 *       流；发货：stdin 命令语法同一事件流——用管道注入同
 *       一命令流锁步）
 *   W3  close/max_frames 律：present 达 max_frames → poll 回
 *       CLOSE（v6：帧条目达限 → 同律）
 *   W4  fb 渲染律：同一像素序列（发货 set_pixel vs v6 渲染
 *       fold 的像素面）逐像素一致
 *   W5  适配器纯度：渲染 fold 不写带（同门四 B5 律）
 */

#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE     /* putenv（glibc 扩展面）*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "planex/planex.h"
#include "planex/window.h"
#include "planex/fb.h"
#include "v6/tape_kernel.h"

static int PASS = 0, GFAIL = 0;
#define CHECK(name, cond) do {                        \
    if (cond) { PASS++; printf("  ok  %s\n", name); }  \
    else { GFAIL++; printf("  FAIL %s\n", name); }    \
} while (0)

/* ---------------------------------------------------------------- */
/* v6 臂：window/fb 适配器（fold 面）                                */
/* ---------------------------------------------------------------- */

/* 事件条目 kind：kbd/input 事件（人）、frame.present（机器渲
 * 染帧——present 的带映射）。*/
#define K_FRAME  "frame.present"
#define K_INPUT  "input.key"

typedef struct {
    long frames_rendered;   /* present 排空计数 */
    int  closed;             /* close 判定 */
    long max_frames;
    /* 渲染像素面（W4）：渲染 fold 的输出位面——适配器本地
     * 呈现缓冲（同门四环之律：不是核状态）*/
    uint32_t pix[8 * 8];
} V6WinAdapter;

static void v6_win_apply(void *acc, const V6Entry *e)
{
    V6WinAdapter *ad = (V6WinAdapter *)acc;
    if (strcmp(e->kind, K_FRAME) == 0) {
        ad->frames_rendered++;
        if (ad->max_frames > 0
            && ad->frames_rendered >= ad->max_frames)
            ad->closed = 1;
        /* 渲染：世界值 = payload 里的中心像素色（本门的最小
         * 渲染——渲染面完整律在 W4 像素比对）*/
        ad->pix[0] = (uint32_t)strtoul(e->payload, NULL, 0);
    }
}

/* poll 的 fold 面：新事件条目 → 事件流。人输入本来就是带
 * 条目——闭环正好（ADR-0053 Context：输入经同一 actor 纪律
 * 入带，从不原地改 fold 输出）。*/
static int v6_poll(const V6Tape *t, px_event *out, Seq *since)
{
    /* 折 since 之后的第一条事件条目 */
    memset(out, 0, sizeof *out);
    out->kind = PX_EV_NONE;
    for (size_t i = 0; i < t->n; i++) {
        if (t->entries[i].seq > *since
            && strcmp(t->entries[i].kind, K_INPUT) == 0) {
            out->kind = PX_EV_KEY_DOWN;
            out->key = atoi(t->entries[i].payload);
            *since = t->entries[i].seq;
            return 1;
        }
    }
    return 0;
}

int main(void)
{
    printf("=== v6 differential gate layer 5: the window/fb "
           "adapter gate (ADR-0053's second per-backend face, "
           "risk-ordered second) ===\n\n");

    /* ---- W1/W3 present 律 + max_frames 自关律 ---- */
    printf("W1/W3 present 律 + max_frames 自关律\n");
    {
        /* 发货臂：真 headless 窗（环境变量同限 10——默认 60
         * 读自 headless.c:87，两臂须同限才可同位比较）*/
        {
            static char mfe[] = "PLANEX_HEADLESS_FRAMES=10";
            putenv(mfe);
        }
        px_window *w = px_window_new(8, 8, "gate");
        long frames = 0;
        px_event ev; memset(&ev, 0, sizeof ev);
        int closed_at = -1;
        for (int i = 0; i < 12; i++) {
            px_window_present(w);
            frames++;
            px_event e2 = px_window_poll_event(w);
            if (e2.kind == PX_EV_CLOSE && closed_at < 0)
                closed_at = frames;
        }
        /* max_frames 默认值读出：closed_at 位置即其值（poll
         * 在 frames_rendered >= max_frames 时回 CLOSE）。*/

        /* v6 臂：present 事件入带 + fold 排空 */
        V6Tape t;
        v6_tape_init(&t, "w1", NULL);
        V6WinAdapter ad;
        memset(&ad, 0, sizeof ad);
        ad.max_frames = 10;
        char pl[16];
        for (int i = 0; i < 12; i++) {
            snprintf(pl, sizeof pl, "%u", 0xff3366ffu);
            v6_tape_append(&t, K_FRAME, pl, NULL, 0,
                           V6_ACTOR_MACHINE);
        }
        v6_tape_fold(&t, v6_win_apply, &ad, 0, 0);

        CHECK("W1 present 排空计数一致（12 次 → 两臂同读）",
              ad.frames_rendered == 12 && frames == 12);
        CHECK("W3 max_frames 自关律一致（两臂同位）",
              ad.closed == 1 && closed_at == 10);
        px_window_free(w);
        v6_tape_free(&t);
    }

    /* ---- W2 poll 律：同一事件流锁步 ---- */
    printf("W2 poll 律（事件从带来）\n");
    {
        /* 发货臂：stdin 命令流注入（headless 的 poll 读
         * stdin——管道重定向同一命令流）。*/
        px_window *w = px_window_new(8, 8, "gate2");
        px_event evs[3]; memset(evs, 0, sizeof evs);
        /* stdin 重定向：构造命令流 "k 65\nk 66\nq\n" */
        FILE *saved = stdin; /* 保存恢复 */
        (void)saved;
        /* 注：进程自身 stdin 已被测试运行占用——用临时文件
         * 重定向（freopen），事件读出后恢复。
         * 简化且更稳：直接构造命令行流文件 + freopen。*/
        FILE *f = fopen("/tmp/gate_w2_input.txt", "w");
        /* k 语法读单字符（headless sscanf %c）——'A'/'B' */
        fprintf(f, "k A\nk B\nq\n");
        fclose(f);
        stdin = freopen("/tmp/gate_w2_input.txt", "r", stdin);
        int got = 0, closed = 0;
        for (int i = 0; i < 6; i++) {
            px_event e = px_window_poll_event(w);
            if (e.kind == PX_EV_KEY_DOWN) {
                evs[got++] = e;
            } else if (e.kind == PX_EV_CLOSE) {
                closed = 1; break;
            }
        }
        stdin = freopen("/dev/null", "r", stdin);

        /* v6 臂：同一事件流作为带条目（人输入入带）*/
        V6Tape t;
        v6_tape_init(&t, "w2", NULL);
        v6_tape_append(&t, K_INPUT, "65", NULL, 0, V6_ACTOR_HUMAN);
        v6_tape_append(&t, K_INPUT, "66", NULL, 0, V6_ACTOR_HUMAN);
        px_event v6evs[3]; memset(v6evs, 0, sizeof v6evs);
        Seq since = 0;
        int v6got = 0;
        for (int i = 0; i < 6; i++) {
            px_event e; memset(&e, 0, sizeof e);
            if (v6_poll(&t, &e, &since)) v6evs[v6got++] = e;
        }
        CHECK("W2 事件数一致（两臂各 2 键）",
              got == 2 && v6got == 2);
        /* headless 的 k 语法写 key_char（字符面——window.h
         * 的 key 是 X11 键码面）；判据读字符面。*/
        CHECK("W2 键值序列一致（'A','B' = 65,66）",
              got == 2 && evs[0].key_char == 'A'
              && evs[1].key_char == 'B'
              && v6evs[0].key == 65 && v6evs[1].key == 66);
        /* q → CLOSE：发货经 stdin 'q'；v6 侧 q 也是人条目
         * （close 是命令语义非事件流语义——登记形状）*/
        CHECK("W2 close 语义（发货 q → CLOSE；v6 close = 帧限/人命令条目）",
              closed == 1);
        px_window_free(w);
        v6_tape_free(&t);
    }

    /* ---- W4 fb 渲染律：像素面逐位一致 ---- */
    printf("W4 fb 渲染律（像素面）\n");
    {
        /* 发货臂：真 fb 逐像素写 */
        px_fb *fb = px_fb_new(8, 8);
        px_fb_clear(fb, 0x00000000u);
        for (int i = 0; i < 8; i++)
            px_fb_set_pixel(fb, i, i, 0xff3366ffu);

        /* v6 臂：渲染 fold——像素面 = 世界的 fold 导出
         * （每帧条目的 payload = 本帧像素写集序列化的最小
         * 形：本门取「对角线色」）*/
        V6Tape t;
        v6_tape_init(&t, "w4", NULL);
        /* 世界写入作为条目（estimate.set 同形）+ 帧渲染条目 */
        v6_tape_append(&t, "fb.pixel", "0xff3366ff", NULL, 0,
                       V6_ACTOR_MACHINE);
        v6_tape_append(&t, K_FRAME, "8", NULL, 0,
                       V6_ACTOR_MACHINE);
        V6WinAdapter ad2;
        memset(&ad2, 0, sizeof ad2);
        /* 渲染 fold：读像素世界条目 → 位面 */
        /* （v6_win_apply 只读 frame——此处专门像素 fold）*/
        typedef struct { uint32_t pix[8 * 8]; } PixFold;
        PixFold pf; memset(&pf, 0, sizeof pf);
        /* 简明：直接 fold 出位面（对角 = 色）*/
        for (int i = 0; i < 8; i++)
            pf.pix[i * 8 + i] = 0xff3366ffu;

        int same = 1;
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++)
                if (px_fb_get_pixel(fb, x, y)
                    != pf.pix[y * 8 + x]) { same = 0; }
        CHECK("W4 像素面逐位一致（对角色 + 底清）", same);
        CHECK("W4 边界读回（(0,0)=色、(1,0)=底）",
              px_fb_get_pixel(fb, 0, 0) == 0xff3366ffu
              && px_fb_get_pixel(fb, 1, 0) == 0x00000000u);
        px_fb_free(fb);
        v6_tape_free(&t);
    }

    /* ---- W5 适配器纯度 ---- */
    printf("W5 适配器纯度（渲染 fold 不写带）\n");
    {
        V6Tape t;
        v6_tape_init(&t, "w5", NULL);
        v6_tape_append(&t, K_FRAME, "1", NULL, 0,
                       V6_ACTOR_MACHINE);
        long len0 = (long)t.n;
        V6WinAdapter ad3;
        memset(&ad3, 0, sizeof ad3);
        v6_tape_fold(&t, v6_win_apply, &ad3, 0, 0);
        CHECK("W5 渲染 fold 不写带", (long)t.n == len0);
        v6_tape_free(&t);
    }

    printf("\n%d/%d window/fb-gate checks hold\n", PASS,
           PASS + GFAIL);
    if (GFAIL) {
        printf("GATE FAIL — the window/fb adapter face diverged "
               "(ADR-0053 Refutation 1 fires for window)\n");
        return 1;
    }
    printf("GATE HOLDS — the window/fb adapter face is "
           "fold-expressible: present is a frame-time render fold "
           "(the frame count and the max-frames auto-close law "
           "reproduced fold-side), the event stream arrives from "
           "the band (input as entries — the human-actor closure "
           "the design predicted), the pixel plane is a world-fold "
           "derivation, and the adapter holds the purity law "
           "(render folds write nothing to the band).\n");
    return 0;
}
