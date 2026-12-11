/* test_v6_differential9.c — 门层九：布局锁步门（layout.c 的
 * fold 形——src 全清单差动审计的最后缺口）。
 *
 * 审计读数（src/*.c 21 文件全分类）：12 个已锁步（门1–8 覆盖
 * relation/estimate/closure/perception/feedback/undo/a11y/
 * headless/fb/font/interaction/hit）；5 个平台面已判定为查询侧
 * 适配器后面的平台层（x11/cocoa/win32/a11y_bridge_atspi/
 * font_ttf，ADR-0053 的 P5 边界）；2 个 v3 原型自述非正典
 * （breakdown/actor）。真缺口 = layout.c：内核语义面（关系
 * →几何推导——「内核是活的」的最小证明），零锁步覆盖。
 * 本门补齐，取代问题的可测面自此对发货核全量闭合。
 *
 * 两臂同一二进制、同一场景（关系图 → 几何矩形）：
 *   发货臂 = 真 layout 合同（src/layout.c 未改一行的编译）：
 *   px_layout_compute（容器递归减 padding；子代 BESIDE →
 *   横向均分，否则纵向栈叠；Stage 18 语义——子矩形不落
 * 盘，父矩形即返回值）、px_layout_beside / below / center
 *   （三个纯几何函数）。
 *   v6 臂 = 布局 = 对带 fold 的导出：关系条目入带（CONTAINS
 *   / BESIDE 的世界值——边的两端点），容器矩形入带，布局
 *   fold 以同一算法在带面导出矩形（纯读，不写带）。
 *
 * 判据（L = 布局锁步）：
 *   L1  容器律：同容器矩形，两臂 compute 输出同父矩形
 *       （padding 8 四面扣减）。
 *   L2  纯函数律：beside/below/center 三个纯几何函数在
 *       同参数上两臂逐值一致（浮点逐位）。
 *   L3  关系读出律：同一关系图（CONTAINS 垂直栈 / BESIDE
 *   横向均分）两臂对「子代布局方向」的判定一致（横/竖
 *   二值——BESIDE 存在则横，否则竖）。
 *   L4  纯度律：v6 布局 fold 不写带（同 S5/F5/W5/B5/Q4 律）。
 *
 * 仪器边界（诚实登记）：Stage 18 的 compute 不存子矩形
 * （头文件自述「Stage 19+ 将有 px_layout_result」）——本门
 * 锁步的是父矩形合同 + 三纯函数 + 方向判定，子矩形合同
 * 不存在，故不可锁步。
 */

#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "planex/planex.h"
#include "v6/tape_kernel.h"

/* 私有合同穿透（门六先例：px_font8x16_glyph 同类——声明在
 * 源文件内、公共头未导出）：px_layout_compute 只在
 * layout.c 定义，头未声明。本门用 layout.c 自己的原型
 * 自声明，逐字一致。 */
extern void px_layout_compute(px_graph* graph, void* node,
                        int container_x, int container_y,
                        int container_w, int container_h,
                        px_rect* out_rect);

static int g_fail = 0;

/* ---------- v6 臂：关系 + 容器入带 + 布局 fold ---------- */

typedef enum { V9_CONTAINS = 1, V9_BESIDE = 2 } v9_rel_kind;

typedef struct {
    v9_rel_kind rel;
    int         parent_idx;   /* CONTAINS: 父序 */
    int         child_idx;    /* CONTAINS: 子序 */
    /* BESIDE: 源/目标序（无父子义） */
    int         a_idx, b_idx;
} v9_ev;

#define V9_CAP 12
static v9_ev v9_band[V9_CAP];
static int   v9_n = 0;
static int   v9_node_count = 0;   /* 场景节点数（矩形推导用） */

static void v9_reset(int nodes) { v9_n = 0; v9_node_count = nodes; }

static void v9_emit_contains(int parent, int child)
{
    if (v9_n < V9_CAP) {
        v9_band[v9_n].rel = V9_CONTAINS;
        v9_band[v9_n].parent_idx = parent;
        v9_band[v9_n].child_idx = child;
    }
    v9_n++;
}

static void v9_emit_beside(int a, int b)
{
    if (v9_n < V9_CAP) {
        v9_band[v9_n].rel = V9_BESIDE;
        v9_band[v9_n].a_idx = a;
        v9_band[v9_n].b_idx = b;
    }
    v9_n++;
}

/* 布局 fold 1：父矩形 = 容器 − padding（px_layout_compute
 * 的第一段，纯读）。 */
static px_rect v9_fold_parent_rect(int cx, int cy, int cw, int ch)
{
    px_rect r;
    r.x = (float)(cx + 8);
    r.y = (float)(cy + 8);
    r.w = (float)(cw - 16);
    r.h = (float)(ch - 16);
    return r;
}

/* 布局 fold 2：方向判定（horizontal iff 「首两子」间存在
 * BESIDE 边）。首两子的序 = px_query 的返回序 = newest-
 * first（px_declare prepend——hit.c:161 的注释是合同文本；
 * relation.c 的边表头插实现是合同源）。本 fold 的带序即
 * 声明序，故「首两子」= 带序的【最后两条】CONTAINS（倒
 * 数第 1、第 2 个声明的子）。第一版 fold 误用声明序正数
 * 前两子——L3 case B 立刻红（发货判竖、v6 判横），正是
 * 本门要抓的分歧类：序语义是合同的一部分。 */
static int v9_fold_direction_horizontal(int node)
{
    /* 收集该节点的 CONTAINS 子（带序=声明序） */
    int kids[V9_CAP]; int kc = 0;
    for (int i = 0; i < v9_n && i < V9_CAP; i++) {
        if (v9_band[i].rel == V9_CONTAINS && v9_band[i].parent_idx == node)
            kids[kc++] = v9_band[i].child_idx;
    }
    if (kc < 2) return 0;
    /* newest-first：首两子 = 声明的最后两个（倒过来） */
    int first  = kids[kc - 1];
    int second = kids[kc - 2];
    for (int i = 0; i < v9_n && i < V9_CAP; i++) {
        if (v9_band[i].rel == V9_BESIDE) {
            if (v9_band[i].a_idx == first && v9_band[i].b_idx == second)
                return 1;
        }
    }
    return 0;
}

/* ---------- 两臂锁步检查 ---------- */

static int rect_eq(px_rect a, px_rect b)
{
    return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}

static void check_rect(const char *tag, px_rect ship, px_rect v6)
{
    if (!rect_eq(ship, v6)) {
        printf("FAIL %s: ship=(%g,%g,%g,%g) v6=(%g,%g,%g,%g)\n",
               tag, ship.x, ship.y, ship.w, ship.h, v6.x, v6.y, v6.w, v6.h);
        g_fail++;
    }
}

/* ---------- 主流程：L1–L4 ---------- */

int main(void)
{
    /* ===== L1：容器律（compute 的父矩形合同） ===== */
    {
        struct { int cx, cy, cw, ch; } cases[] = {
            {0,0,640,480}, {100,50,300,200}, {10,10,26,26},
            {-5,-5,640,480}, {0,0,8,8},
        };
        int n = (int)(sizeof(cases)/sizeof(cases[0]));
        int ok = 0;
        px_graph *g = px_graph_new();
        for (int i = 0; i < n; i++) {
            int sentinel = 0;  /* 无子节点——compute 只走第一段 */
            px_rect ship, v6;
            px_layout_compute(g, &sentinel,
                              cases[i].cx, cases[i].cy,
                              cases[i].cw, cases[i].ch, &ship);
            v6 = v9_fold_parent_rect(cases[i].cx, cases[i].cy,
                                      cases[i].cw, cases[i].ch);
            char tag[64];
            snprintf(tag, sizeof tag, "L1 case %d", i);
            check_rect(tag, ship, v6);
            ok++;
        }
        px_graph_free(g);
        printf("L1 container law: %d cases\n", ok);
        (void)ok;
    }

    /* ===== L2：纯函数律（beside/below/center 三函数） ===== */
    {
        px_rect base = {10.0f, 20.0f, 100.0f, 40.0f};
        px_rect ship_b = px_layout_beside(base, 50, 4);
        px_rect v6_b   = { base.x + base.w + 4.0f, base.y, 50.0f, base.h };
        check_rect("L2 beside", ship_b, v6_b);

        px_rect ship_bl = px_layout_below(base, 24, 4);
        px_rect v6_bl   = { base.x, base.y + base.h + 4.0f, base.w, 24.0f };
        check_rect("L2 below", ship_bl, v6_bl);

        px_rect cont = {0.0f, 0.0f, 200.0f, 100.0f};
        px_rect ship_c = px_layout_center(cont, 50, 25);
        px_rect v6_c   = { (cont.w - 50.0f)/2.0f, (cont.h - 25.0f)/2.0f,
                          50.0f, 25.0f };
        check_rect("L2 center", ship_c, v6_c);
        printf("L2 pure-function law: beside/below/center\n");
    }

    /* ===== L3：关系读出律（方向判定） ===== */
    {
        /* 场景 A：root 含 3 子，无 BESIDE → 竖 */
        px_graph *g = px_graph_new();
        int nodes[5] = {0};
        for (int i = 0; i < 5; i++) nodes[i] = i + 1;
        px_declare(g, &nodes[0], PX_REL_CONTAINS, &nodes[1]);
        px_declare(g, &nodes[0], PX_REL_CONTAINS, &nodes[2]);
        px_declare(g, &nodes[0], PX_REL_CONTAINS, &nodes[3]);
        v9_reset(5);
        v9_emit_contains(0, 1); v9_emit_contains(0, 2); v9_emit_contains(0, 3);
        int v6_h = v9_fold_direction_horizontal(0);
        /* 发货臂方向判定：compute 内嵌（首两子 BESIDE）——同图
         * 直接调 px_has_relation 读发货核的关系面 */
        px_node_list kids = px_query(g, &nodes[0], PX_REL_CONTAINS);
        int ship_h = 0;
        if (kids.count >= 2) {
            ship_h = px_has_relation(g, kids.items[0], PX_REL_BESIDE, kids.items[1]);
        }
        px_node_list_free(&kids);
        if (ship_h != v6_h) {
            printf("FAIL L3 case A: ship_h=%d v6_h=%d\n", ship_h, v6_h);
            g_fail++;
        }
        /* 场景 B：加 BESIDE(1,2) → 横 */
        px_declare(g, &nodes[1], PX_REL_BESIDE, &nodes[2]);
        v9_emit_beside(1, 2);
        v6_h = v9_fold_direction_horizontal(0);
        kids = px_query(g, &nodes[0], PX_REL_CONTAINS);
        ship_h = 0;
        if (kids.count >= 2) {
            ship_h = px_has_relation(g, kids.items[0], PX_REL_BESIDE, kids.items[1]);
        }
        px_node_list_free(&kids);
        if (ship_h != v6_h) {
            printf("FAIL L3 case B: ship_h=%d v6_h=%d\n", ship_h, v6_h);
            g_fail++;
        }
        /* 端到端：compute 在两场景下均返回同父矩形（方向只影响
         * 不落盘的子矩形——L1 已锁步的合同） */
        px_rect rB;
        px_layout_compute(g, &nodes[0], 0, 0, 640, 480, &rB);
        check_rect("L3 compute-under-BESIDE",
                   rB, v9_fold_parent_rect(0, 0, 640, 480));
        px_graph_free(g);
        printf("L3 direction law: vertical/vertical+BESIDE cases\n");
    }

    /* ===== L4：纯度律 ===== */
    {
        int before = v9_n;
        (void)v9_fold_parent_rect(0, 0, 640, 480);
        (void)v9_fold_direction_horizontal(0);
        if (v9_n != before) {
            printf("FAIL L4: layout fold wrote the band\n");
            g_fail++;
        } else {
            printf("L4 fold purity: intact (band length %d)\n", v9_n);
        }
    }

    if (g_fail) {
        printf("differential9 (layout lockstep): %d divergence(s)\n", g_fail);
        return 1;
    }
    printf("differential9 (layout lockstep): L1-L4 all aligned\n");
    return 0;
}
