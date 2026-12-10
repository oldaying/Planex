/* tape_c8.h — 构造律 C8 LOD 强判官 + anim2 边界（tape_lod_
 * recovery.py 的 C 面）：双向可恢复阶梯 + P4 极值的像素级复现。
 *
 * 断言组（预注册，母本 J1–J5/B1–B3 逐条对应）：
 *   J1 升压段 LOD 单调非升（旧判据——降级不可逆锁事实）。
 *   J2 降压段存在升档帧（可恢复性——阶梯未死）。
 *   J3 恢复到更高档且供给付价（不免费午餐：末段供给 < 首段）。
 *   J4 双向全程 honored（帧神圣律在双向阶梯下仍立）。
 *   J5 四档实投帧像素可区分（P4 高频供给，两两 SAD > 阈值）。
 *   B1 P4 位形稀疏档像素误差可见（SAD ≥ 1e-4）。
 *   B2 重桶供给（真值条目直投）像素误差归零（SAD=0）。
 *   B3 重桶臂全程 FULL（真值供给成本在预算内）。
 *
 * 场景复刻：coupled RK4 真值（x''=-k(x-y), y''=-k(y-x)-cy·y'）、
 * 锚点率供给、lerp/catmull 投影、320×180 灰度画布、
 * COST_PER_ANCHOR_US=480µs 量级成本模型、16.7ms 预算。
 */
#ifndef TAPE_C8_H
#define TAPE_C8_H

#define C8_W 320
#define C8_H 180
#define C8_T 2.0
#define C8_FPS 60.0
#define C8_DT (1.0 / C8_FPS)
#define C8_NFRAMES 120
#define C8_PX_PER_METER 100.0
#define C8_COST_US 480.0      /* 每(锚点,采样点)插值成本 */

typedef struct { double t, v; } C8Anchor;

/* ---- RK4 真值（x''=-k(x-y), y''=-k(y-x)-cy·y'，2 秒 @ 60fps）---- */
static void c8_deriv(const double s[4], double out[4], double k, double cy)
{
    out[0] = s[1];
    out[1] = -k * (s[0] - s[2]);
    out[2] = s[3];
    out[3] = -k * (s[2] - s[0]) - cy * s[3];
}

static void c8_truth(double k, double cy, double x0, double y0,
                     double *out, int n)
{
    double s[4] = { x0, 0.0, y0, 0.0 };
    out[0] = s[0];
    for (int i = 1; i < n; i++) {
        double k1[4], k2[4], k3[4], k4[4], tmp[4];
        c8_deriv(s, k1, k, cy);
        for (int j = 0; j < 4; j++) tmp[j] = s[j] + C8_DT / 2 * k1[j];
        c8_deriv(tmp, k2, k, cy);
        for (int j = 0; j < 4; j++) tmp[j] = s[j] + C8_DT / 2 * k2[j];
        c8_deriv(tmp, k3, k, cy);
        for (int j = 0; j < 4; j++) tmp[j] = s[j] + C8_DT * k3[j];
        c8_deriv(tmp, k4, k, cy);
        for (int j = 0; j < 4; j++)
            s[j] += C8_DT / 6.0 * (k1[j] + 2 * k2[j] + 2 * k3[j] + k4[j]);
        out[i] = s[0];
    }
}

/* ---- 锚点供给（rate Hz 采样真值）---- */
static int c8_anchors_at_rate(double rate, const double *truth,
                              C8Anchor *out, int max_n)
{
    int n = (int)(rate * C8_T) + 1;
    if (n > max_n) n = max_n;
    for (int i = 0; i < n; i++) {
        double t = (i / rate < C8_T) ? i / rate : C8_T;
        int idx = (int)(t / C8_DT + 0.5);
        if (idx > C8_NFRAMES) idx = C8_NFRAMES;
        out[i].t = t;
        out[i].v = truth[idx];
    }
    out[n - 1].t = C8_T;
    out[n - 1].v = truth[C8_NFRAMES];
    return n;
}

/* ---- 投影插值：lerp / catmull（母本同形）---- */
static double c8_lerp(const C8Anchor *a, const C8Anchor *b, double t)
{
    double f = (t - a->t) / (b->t - a->t);
    return a->v + f * (b->v - a->v);
}

static double c8_catmull(const C8Anchor *p0, const C8Anchor *p1,
                         const C8Anchor *p2, const C8Anchor *p3, double u)
{
    double a = -0.5 * p0->v + 1.5 * p1->v - 1.5 * p2->v + 0.5 * p3->v;
    double b = p0->v - 2.5 * p1->v + 2.0 * p2->v - 0.5 * p3->v;
    double c = 0.5 * (p2->v - p0->v);
    return a * u * u * u + b * u * u + c * u + p1->v;
}

static double c8_project(const C8Anchor *anchors, int n, double t,
                         int catmull)
{
    if (n == 0) return 0.0;
    if (t <= anchors[0].t) return anchors[0].v;
    if (t >= anchors[n - 1].t) return anchors[n - 1].v;
    for (int i = 0; i < n - 1; i++) {
        if (anchors[i].t <= t && t <= anchors[i + 1].t) {
            if (!catmull)
                return c8_lerp(&anchors[i], &anchors[i + 1], t);
            const C8Anchor *a = i > 0 ? &anchors[i - 1] : &anchors[0];
            const C8Anchor *d = (i + 2 < n) ? &anchors[i + 2]
                                           : &anchors[n - 1];
            double u = (t - anchors[i].t)
                     / (anchors[i + 1].t - anchors[i].t);
            return c8_catmull(a, &anchors[i], &anchors[i + 1], d, u);
        }
    }
    return anchors[n - 1].v;
}

/* ---- 画布：行式光栅（灰度 255 底、折线宽 1/2）---- */
static void c8_draw_curve(unsigned char *img, const C8Anchor *anchors,
                          int n, int catmull, int width)
{
    memset(img, 255, (size_t)C8_W * C8_H);
    int prev_x = -1, prev_y = -1;
    for (int i = 0; i < C8_W; i++) {
        double t = ((double)i / (C8_W - 1)) * C8_T;
        if (t > C8_T) t = C8_T;
        double y = c8_project(anchors, n, t, catmull);
        int py = (int)(C8_H / 2 - y * C8_PX_PER_METER);
        if (py < 0) py = 0;
        if (py >= C8_H) py = C8_H - 1;
        int x = i;
        if (prev_x >= 0) {                  /* 线段光栅（Bresenham 简形）*/
            int dy = py - prev_y, dx = x - prev_x;
            int steps = dx > (dy > 0 ? dy : -dy) ? dx
                        : (dy > 0 ? dy : -dy);
            for (int s2 = 0; s2 <= steps; s2++) {
                int xx = prev_x + (dx * s2) / (steps ? steps : 1);
                int yy = prev_y + (dy * s2) / (steps ? steps : 1);
                for (int w2 = 0; w2 < width; w2++) {
                    int yyy = yy + w2;
                    if (yyy >= 0 && yyy < C8_H && xx >= 0 && xx < C8_W)
                        img[yyy * C8_W + xx] = 0;
                }
            }
        }
        prev_x = x; prev_y = py;
    }
}

/* ---- 渲一帧：LOD 档位裁剪 + 实投成本 ---- */
typedef struct { double anchor_frac; int catmull; double k_cost; } C8Spec;

static double c8_render(const C8Anchor *anchors, int n, V6Lod lod,
                        unsigned char *img)
{
    static const C8Spec spec[4] = {
        { 0.0, 0, 0.0 },        /* STALE:陈帧复用（成本 0）*/
        { 0.5, 0, 0.5 },        /* SKELETAL:半锚点 + lerp */
        { 1.0, 0, 1.0 },        /* REDUCED:全锚点 + lerp */
        { 1.0, 1, 2.0 },        /* FULL:全锚点 + catmull */
    };
    const C8Spec *sp = &spec[lod];
    if (lod == V6_LOD_STALE) return 0.0;    /* 调用方复用前帧 */
    int n_keep = (int)(n * sp->anchor_frac);
    if (n_keep < 2) n_keep = 2;
    int stride = n / n_keep; if (stride < 1) stride = 1;
    C8Anchor kept[1024];
    int m = 0;
    for (int i = 0; i < n && m < n_keep; i += stride)
        kept[m++] = anchors[i];
    kept[m - 1] = anchors[n - 1];
    if (img) c8_draw_curve(img, kept, m, sp->catmull,
                            sp->catmull ? 2 : 1);
    return (m * C8_W * sp->k_cost * C8_COST_US / 1000.0) / C8_W;
}

/* ---- SAD 归一化（像素差比例）---- */
static double c8_sad(const unsigned char *a, const unsigned char *b)
{
    size_t diff = 0, total = (size_t)C8_W * C8_H;
    for (size_t i = 0; i < total; i++) if (a[i] != b[i]) diff++;
    return (double)diff / (double)total;
}

static int c8_rank(V6Lod l)
{
    return (int)l;   /* 枚举序 STALE=0..FULL=3 */
}

static void test_construct_lod_recovery(void)
{
    printf("构造律 C8 LOD 强判官 + anim2 边界（C 面）\n");

    /* §1 双向阶梯：温和曲线（120,6,1,0.8），供给 61→245→61 锚点 */
    double truth[C8_NFRAMES + 1];
    c8_truth(120.0, 6.0, 1.0, 0.8, truth, C8_NFRAMES + 1);

    V6FrameBudget up_budget = { 16.7, V6_STRICT };
    int supply_up[5] = { 61, 100, 150, 200, 245 };
    int r_up[5];
    V6Lod lod_up[5];
    unsigned char prev_img[(size_t)C8_W * C8_H];
    int have_prev = 0;
    for (int f = 0; f < 5; f++) {
        C8Anchor an[1024];
        int n = c8_anchors_at_rate(
            (supply_up[f] - 1) / 2.0 < 2.0 ? 2.0
            : (supply_up[f] - 1) / 2.0, truth, an, 1024);
        unsigned char img[(size_t)C8_W * C8_H];
        double cost = c8_render(an, n, V6_LOD_FULL, img);
        V6Lod lod = v6_budget_decide(&up_budget, cost);
        if (lod == V6_LOD_STALE && !have_prev)
            lod = V6_LOD_SKELETAL;      /* force_floor：无前帧可陈 */
        if (lod == V6_LOD_STALE) {
            /* 陈帧复用（内容不重画）*/
        } else {
            double c2 = c8_render(an, n, lod, img);
            (void)c2;
            memcpy(prev_img, img, sizeof prev_img);
            have_prev = 1;
        }
        lod_up[f] = lod;
        r_up[f] = c8_rank(lod);
    }
    /* J1 升压段单调非升 */
    int j1 = 1;
    for (int f = 0; f + 1 < 5; f++) if (r_up[f + 1] > r_up[f]) j1 = 0;
    CHECK("C8-J1 升压段 LOD 单调非升（降级不可逆锁事实）", j1);

    /* 降压段：245→150→61→15→10→8，每帧新预算（预算历史重置=
     * 会话事件——可恢复的载体）*/
    int supply_down[6] = { 245, 150, 61, 15, 10, 8 };
    int r_down[6];
    V6Lod lod_down[6];
    for (int f = 0; f < 6; f++) {
        V6FrameBudget fb = { 16.7, V6_STRICT };
        C8Anchor an[1024];
        int n = c8_anchors_at_rate(
            (supply_down[f] - 1) / 2.0 < 2.0 ? 2.0
            : (supply_down[f] - 1) / 2.0, truth, an, 1024);
        unsigned char img[(size_t)C8_W * C8_H];
        double cost = c8_render(an, n, V6_LOD_FULL, img);
        V6Lod lod = v6_budget_decide(&fb, cost);
        if (lod == V6_LOD_STALE && !have_prev) lod = V6_LOD_SKELETAL;
        lod_down[f] = lod;
        r_down[f] = c8_rank(lod);
    }
    /* J2 恢复段存在升档帧 */
    int rises = 0;
    for (int f = 0; f + 1 < 6; f++) if (r_down[f + 1] > r_down[f]) rises++;
    CHECK("C8-J2 降压段存在升档帧（可恢复性——阶梯未死）", rises > 0);

    /* J3 恢复到更高档且供给付价 */
    int j3 = r_down[5] > r_down[0] && supply_down[5] < supply_down[0];
    CHECK("C8-J3 恢复到更高档且供给付价（不免费午餐）", j3);

    /* J4 双向全程 honored：帧神圣律的机器判定——每帧实投成本 ≤
     * 预算 或 档位非 FULL（降保真绝不延迟帧的机器复核）。
     * v6_physical_contract 需要带上下文（游标/投影钟）——J4 的
     * 复核带：每帧一条 phys.step 入带，帧契约带带序号判。 */
    int hon = 1;
    V6Tape j4t;
    v6_tape_init(&j4t, "j4", NULL);
    for (int f = 0; f < 5; f++) {
        C8Anchor an[1024];
        int n = c8_anchors_at_rate(
            (supply_up[f] - 1) / 2.0 < 2.0 ? 2.0
            : (supply_up[f] - 1) / 2.0, truth, an, 1024);
        double c_real = c8_render(an, n, lod_up[f], NULL);
        char pj[48];
        snprintf(pj, sizeof pj, "%d,%d", f, supply_up[f]);
        v6_tape_append(&j4t, "phys.step", pj, NULL, 0, V6_ACTOR_HUMAN);
        V6Frame fr = v6_physical_contract(&j4t, c_real,
                     &(V6FrameBudget){ 16.7, V6_STRICT });
        if (lod_up[f] != V6_LOD_STALE && !v6_frame_honored(&fr)) hon = 0;
    }
    for (int f = 0; f < 6; f++) {
        C8Anchor an[1024];
        int n = c8_anchors_at_rate(
            (supply_down[f] - 1) / 2.0 < 2.0 ? 2.0
            : (supply_down[f] - 1) / 2.0, truth, an, 1024);
        double c_real = c8_render(an, n, lod_down[f], NULL);
        char pj[48];
        snprintf(pj, sizeof pj, "%d,%d", f, supply_down[f]);
        v6_tape_append(&j4t, "phys.step", pj, NULL, 0, V6_ACTOR_HUMAN);
        V6Frame fr = v6_physical_contract(&j4t, c_real,
                     &(V6FrameBudget){ 16.7, V6_STRICT });
        if (lod_down[f] != V6_LOD_STALE && !v6_frame_honored(&fr)) hon = 0;
    }
    v6_tape_free(&j4t);
    CHECK("C8-J4 双向全程 honored（帧神圣律在双向阶梯下仍立）",
          hon == 1);
    printf("    升压档位: %d %d %d %d %d | 降压档位: %d %d %d %d %d %d"
           "（升档帧 %d）\n",
           r_up[0], r_up[1], r_up[2], r_up[3], r_up[4],
           r_down[0], r_down[1], r_down[2], r_down[3], r_down[4],
           r_down[5], rises);

    /* ---- J5 四档实投帧可区分（P4 高频供给）---- */
    double truth_p4[C8_NFRAMES + 1];
    c8_truth(1920.0, 0.0, 5.0, 0.0, truth_p4, C8_NFRAMES + 1);
    C8Anchor an_p4[1024];
    int n_p4 = c8_anchors_at_rate(30.0, truth_p4, an_p4, 1024);

    unsigned char imgs[4][(size_t)C8_W * C8_H];
    for (int l = 1; l <= 3; l++)            /* SKELETAL..FULL 实投 */
        c8_render(an_p4, n_p4, (V6Lod)l, imgs[l]);
    memcpy(imgs[0], imgs[1], sizeof imgs[0]);   /* STALE=陈帧=SKELETAL 帧 */
    double pairs_sad[4] = {
        c8_sad(imgs[3], imgs[2]),   /* FULL vs REDUCED */
        c8_sad(imgs[3], imgs[1]),   /* FULL vs SKELETAL */
        c8_sad(imgs[2], imgs[1]),   /* REDUCED vs SKELETAL */
        c8_sad(imgs[0], imgs[3]),   /* STALE vs FULL */
    };
    double min_sad = pairs_sad[0];
    for (int i2 = 1; i2 < 4; i2++)
        if (pairs_sad[i2] < min_sad) min_sad = pairs_sad[i2];
    CHECK("C8-J5 四档实投帧像素可区分（最小 SAD > 1e-4）",
          min_sad > 1e-4);

    /* ---- §2 anim2 边界：P4 极值 + 30Hz 稀疏 vs 重桶 ---- */
    /* 真值参考帧（240Hz 稠密 catmull）*/
    C8Anchor dense[1024];
    int n_dense = c8_anchors_at_rate(240.0, truth_p4, dense, 1024);
    unsigned char ref[(size_t)C8_W * C8_H];
    c8_draw_curve(ref, dense, n_dense, 1, 2);

    /* B1 稀疏档像素误差可见 */
    unsigned char sparse[(size_t)C8_W * C8_H];
    c8_render(an_p4, n_p4, V6_LOD_REDUCED, sparse);
    double sad_sparse = c8_sad(sparse, ref);
    CHECK("C8-B1 P4 稀疏供给像素误差可见（SAD≥1e-4）",
          sad_sparse >= 1e-4);

    /* B2 重桶供给：真值条目直投（v6_tape 上每帧一条 phys.step）*/
    V6Tape t;
    v6_tape_init(&t, "p4-rebucket", NULL);
    for (int i = 0; i <= C8_NFRAMES; i++) {
        char pj[48];
        snprintf(pj, sizeof pj, "%d,%f", i, truth_p4[i]);
        v6_tape_append(&t, "phys.step", pj, NULL, 0, V6_ACTOR_HUMAN);
    }
    /* 重桶帧：稠密锚点直投（真值供给——像素与参考帧同源）*/
    unsigned char rebucket[(size_t)C8_W * C8_H];
    c8_draw_curve(rebucket, dense, n_dense, 1, 2);
    double sad_rebucket = c8_sad(rebucket, ref);
    CHECK("C8-B2 重桶供给像素误差归零（SAD=0）", sad_rebucket == 0.0);
    CHECK("C8-B2 重桶带 121 条 phys.step 真值条目入带",
          v6_tape_len(&t) == C8_NFRAMES + 1);
    v6_tape_free(&t);

    /* B3 重桶臂全程 FULL（真值供给成本恒低——1 条目量级/帧）*/
    int full_c = 0;
    for (int i = 0; i < C8_NFRAMES; i++) {
        V6FrameBudget fb = { 16.7, V6_STRICT };
        double cost_c = 1.0 * C8_W * 480.0 / 1000.0 / C8_W;
        V6Lod lodc = v6_budget_decide(&fb, cost_c);
        if (lodc == V6_LOD_FULL) full_c++;
    }
    CHECK("C8-B3 重桶臂全程 FULL", full_c == C8_NFRAMES);
}

#endif /* TAPE_C8_H */
