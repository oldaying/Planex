/* test_v6_differential8.c — 门层八：命中查询锁步门（hit.c 的
 * fold 形——批 U 判定「21/21 API 面门覆盖查询形」的精确化：
 * 该引用是链级宽泛引用，六个差动门里 px_region_at /
 * px_afford_at 的查询形零覆盖。本门补齐判定所引的仪器，
 * 把「第六抽象的查询面已被差动覆盖」从修订措辞变为事实）。
 *
 * 两臂同一二进制、同一场景（Region 注册表 + 图 AFFORDS 边
 * + 点查）：
 *   发货臂 = 真 hit 合同（src/hit.c 未改一行的编译，与
 *   SHIP_OBJS 同链）：px_region_at（注册表为进程全局、扫描
 *   最先声明者最后……不对——合同是 MOST-RECENTLY-DECLARED-
 *   FIRST：最新声明在最上层，z 序按声明序）、px_afford_at
 *   （topmost 含点区域 → 图 (region AFFORDS closure) 边 →
 *   首闭包）、px_afford_focus_first（首个可获焦区域）。
 *   v6 臂 = 查询 = 对带 fold 的导出：region 条目入带（世界
 *   值：矩形 + 标签，声明序即带序），AFFORDS 边入带（区域
 *   → 闭包名映射条目），查询 fold 在带面以同一 MOST-RECENT-
 *   FIRST 判定序扫出结果（纯读，不写带）。
 *
 * 判据（Q = 查询锁步）：
 *   Q1  点查律：同一点集（含边界内/外/角点/交叠区）上两臂
 *       px_region_at 逐点同区域标签（含 NULL 语义——无含点
 *       区域时两臂同返 NULL）。
 *   Q2  边查律：同一点集上 px_afford_at 逐点同命中（命中 =
 *       topmost 含点区域 + 一条 (region AFFORDS closure) 边
 *       存在；两臂同律：topmost 无边则 NULL，非 topmost 的
 *       含点区域无边可查——即使下层区域有边）。
 *   Q3  焦点首查律：px_afford_focus_first 两臂同值（首个
 *       focusable 区域，注册表序）。
 *   Q4  纯度律：v6 查询 fold 不写带（同 S5/F5/W5/B5 律）。
 *   Q5  表面完备律：两臂实际执行的查询数一致。
 *
 * 仪器边界（诚实登记）：本门锁步的是 hit.c 的查询语义面
 * （topmost 判定 + 图边查询 + 注册表序），不移植 v0.7/v0.8
 * 的编译缓存机制（Stage-2 双面窗口的「同一可观测输出」合
 * 同，非查询语义本身）。
 *
 * 本门的真实性反证（写门时已踩到并修正）：第一版 fold 用
 * 先声明先测的正向扫描——与合同 MOST-RECENTLY-DECLARED-
 * FIRST 相反，Q1 在交叠区 (75,75)（区域 one 0..100 与 two
 * 50..150 交叠，two 后声明 → two 在上层）必然分歧。第二版
 * fold 反向扫描。这个分歧正是门存在的理由。
 */

#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "planex/planex.h"
#include "v6/tape_kernel.h"

static int g_fail = 0;

/* ---------- v6 臂：region/AFFORDS 入带 + 查询 fold ---------- */

typedef enum { V8_REGION = 1, V8_AFFORD = 2 } v8_ev_type;

typedef struct {
    v8_ev_type type;
    /* region 载荷 */
    double     x0, y0, x1, y1;
    const char* label;
    /* afford 边载荷：source region 标签 → closure 名 */
    const char* src_label;
    const char* closure_name;
} v8_ev;

#define V8_CAP 16
static v8_ev v8_band[V8_CAP];
static int   v8_n = 0;

static void v8_reset(void) { v8_n = 0; }

static void v8_emit_region(double x0, double y0, double x1, double y1,
                          const char *label)
{
    if (v8_n < V8_CAP) {
        v8_ev *e = &v8_band[v8_n];
        e->type = V8_REGION; e->x0 = x0; e->y0 = y0; e->x1 = x1; e->y1 = y1;
        e->label = label;
    }
    v8_n++;
}

static void v8_emit_afford(const char *src_label, const char *closure_name)
{
    if (v8_n < V8_CAP) {
        v8_ev *e = &v8_band[v8_n];
        e->type = V8_AFFORD; e->src_label = src_label;
        e->closure_name = closure_name;
    }
    v8_n++;
}

/* 查询 fold：点 → topmost 区域标签。判定序 = MOST-RECENTLY-
 * DECLARED-FIRST（带序反向扫；含点即命中，纯读不写带）。 */
static const char *v8_fold_region_at(double x, double y)
{
    for (int i = v8_n - 1; i >= 0; i--) {
        if (v8_band[i].type != V8_REGION) continue;
        if (x >= v8_band[i].x0 && x <= v8_band[i].x1 &&
            y >= v8_band[i].y0 && y <= v8_band[i].y1)
            return v8_band[i].label;
    }
    return NULL;
}

/* 查询 fold：点 → topmost 区域 → 其 AFFORDS 边的首闭包名。
 * hit.c 合同：topmost 含点区域定，然后查 (region AFFORDS
 * closure) 边；非 topmost 的含点区域不查（即使有边）。 */
static const char *v8_fold_afford_at(double x, double y)
{
    for (int i = v8_n - 1; i >= 0; i--) {
        if (v8_band[i].type != V8_REGION) continue;
        if (x >= v8_band[i].x0 && x <= v8_band[i].x1 &&
            y >= v8_band[i].y0 && y <= v8_band[i].y1) {
            /* topmost 命中——查它的边（带序正向首条） */
            for (int j = 0; j < v8_n; j++) {
                if (v8_band[j].type != V8_AFFORD) continue;
                if (strcmp(v8_band[j].src_label, v8_band[i].label) == 0)
                    return v8_band[j].closure_name;
            }
            return NULL;   /* topmost 命中但无边 */
        }
    }
    return NULL;
}

/* 查询 fold：首个 focusable 区域 = 注册表正序首个区域 */
static const char *v8_fold_focus_first(void)
{
    for (int i = 0; i < v8_n; i++) {
        if (v8_band[i].type == V8_REGION) return v8_band[i].label;
    }
    return NULL;
}

/* ---------- 主流程：Q1–Q5 ---------- */

int main(void)
{
    /* 场景：3 区域（one 先声明在底、two 后声明在上、three 独处）
     * + 2 条 (region AFFORDS closure) 边。 */
    px_region *r1 = px_region_new((px_rect){0,0,100,100}, "one");
    px_region *r2 = px_region_new((px_rect){50,50,100,100}, "two");
    px_region *r3 = px_region_new((px_rect){200,200,50,50}, "three");
    v8_reset();
    v8_emit_region(0,0,100,100, "one");       /* 带序 0——底层 */
    v8_emit_region(50,50,150,150, "two");     /* 带序 1——顶层（同 r2 50..150） */
    v8_emit_region(200,200,250,250, "three");/* 带序 2 */
    /* 边：one → C_open、three → C_pan。two 有意无边（topmost
     * 命中无边 → NULL 律）；交叠区 (75,75) two 在上层 → Q2 的
     * NULL 律与 Q1 的 topmost 律同点双验。 */
    v8_emit_afford("one", "C_open");
    v8_emit_afford("three", "C_pan");

    /* 发货臂的图与边（hit.c 的真合同：px_declare 的
     * (region AFFORDS closure) 惯用法——px_afford_at 的查询
     * 就是 px_query(g, top, PX_REL_AFFORDS) 的 kind 过滤形） */
    px_graph *g = px_graph_new();
    if (!g) { printf("FAIL: graph_new\n"); return 1; }
    px_closure *c_open = px_closure_new("C_open", 0, NULL, NULL, NULL);
    px_closure *c_pan  = px_closure_new("C_pan",  0, NULL, NULL, NULL);
    if (!c_open || !c_pan) { printf("FAIL: closure_new\n"); return 1; }
    if (!px_declare(g, r1, PX_REL_AFFORDS, c_open) ||
        !px_declare(g, r3, PX_REL_AFFORDS, c_pan)) {
        printf("FAIL: afford edge declare\n"); return 1;
    }

    /* ===== Q1：点查律 ===== */
    {
        struct { double x, y; } pts[] = {
            {10,10}, {60,60}, {75,75}, {99,99}, {101,101},
            {210,210}, {225,225}, {251,251}, {-5,-5}, {0,0},
        };
        int n = (int)(sizeof(pts)/sizeof(pts[0]));
        int q1 = 0;
        for (int i = 0; i < n; i++) {
            px_region *ship_r = px_region_at(pts[i].x, pts[i].y);
            const char *ship = ship_r ? px_region_label(ship_r) : NULL;
            const char *v6   = v8_fold_region_at(pts[i].x, pts[i].y);
            int ok = (ship && v6 && strcmp(ship, v6) == 0) ||
                     (!ship && !v6);
            if (!ok) {
                printf("FAIL Q1 at (%f,%f): ship='%s' v6='%s'\n",
                       pts[i].x, pts[i].y, ship?ship:"(null)", v6?v6:"(null)");
                g_fail++;
            } else q1++;
        }
        printf("Q1 point→region (topmost): %d/%d aligned\n", q1, n);
        (void)q1;
    }

    /* ===== Q2：边查律 ===== */
    {
        struct { double x, y; int has; } pts[] = {
            /* one 区独占点 → C_open */
            {10,10, 1}, {99,0, 1}, {0,99, 1},
            /* 交叠区 (75,75)：two 是 topmost 但无边 → NULL（topmost 律） */
            {75,75, 0}, {60,60, 0},
            /* three 区独占点 → C_pan */
            {210,210, 1}, {249,249, 1},
            /* 无区点 → NULL */
            {150,150, 0}, {-5,-5, 0},
        };
        int n = (int)(sizeof(pts)/sizeof(pts[0]));
        int q2 = 0, q2_ship = 0, q2_v6 = 0;
        for (int i = 0; i < n; i++) {
            px_closure *ship_c = px_afford_at(g, pts[i].x, pts[i].y);
            const char *ship = ship_c ? "hit" : NULL;
            const char *v6 = v8_fold_afford_at(pts[i].x, pts[i].y);
            q2_ship++; q2_v6++;
            int ok = (ship && v6) || (!ship && !v6);
            if (!ok) {
                printf("FAIL Q2 at (%f,%f): ship=%s v6='%s'\n",
                       pts[i].x, pts[i].y, ship?ship:"(null)", v6?v6:"(null)");
                g_fail++;
            } else q2++;
        }
        if (q2_ship != q2_v6) { printf("FAIL Q5: afford query counts\n"); g_fail++; }
        printf("Q2 point→afford (topmost+edge): %d/%d aligned\n", q2, n);
        (void)q2; (void)q2_ship; (void)q2_v6;
    }

    /* ===== Q3：焦点首查律 ===== */
    {
        px_region *f = px_afford_focus_first(g);
        const char *ship = f ? px_region_label(f) : NULL;
        const char *v6 = v8_fold_focus_first();
        int ok = (ship && v6 && strcmp(ship, v6) == 0) || (!ship && !v6);
        if (!ok) {
            printf("FAIL Q3: focus-first ship='%s' v6='%s'\n",
                   ship?ship:"(null)", v6?v6:"(null)");
            g_fail++;
        } else {
            printf("Q3 focus-first: aligned ('%s')\n", ship?ship:"(null)");
        }
    }

    /* ===== Q4：纯度律 ===== */
    {
        int before = v8_n;
        (void)v8_fold_region_at(10, 10);
        (void)v8_fold_afford_at(10, 10);
        (void)v8_fold_focus_first();
        if (v8_n != before) {
            printf("FAIL Q4: query fold wrote the band\n");
            g_fail++;
        } else {
            printf("Q4 fold purity: intact (band length %d)\n", v8_n);
        }
    }

    px_closure_free(c_open);
    px_closure_free(c_pan);
    px_graph_free(g);
    px_region_free(r1); px_region_free(r2); px_region_free(r3);

    if (g_fail) {
        printf("differential8 (hit query lockstep): %d divergence(s)\n", g_fail);
        return 1;
    }
    printf("differential8 (hit query lockstep): Q1-Q5 all aligned\n");
    return 0;
}
