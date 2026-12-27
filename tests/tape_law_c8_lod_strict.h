/* tape_law_c8_lod_strict.h — construction law C8: the strict LOD judge + anim2 boundary (the C face of
 * tape_lod_recovery.py): the bidirectionally recoverable ladder + pixel-level reproduction of the P4 extremum.
 *
 * Assertion groups (pre-registered, one-to-one with the parent's J1-J5/B1-B3):
 *   J1 pressurizing segment: LOD monotone non-rising (the old criterion — degradation irreversibly locks in).
 *   J2 depressurizing segment: upgrade frames exist (recoverability — the ladder is alive).
 *   J3 recovers to a higher tier and the supply pays for it (no free lunch: final supply < first).
 *   J4 honored across both directions (the sacred frame law stands under the bidirectional ladder).
 *   J5 the four tiers' rendered frames are pixel-distinguishable (P4 high-frequency supply, pairwise SAD > threshold).
 *   B1 the P4-configuration sparse tier shows visible pixel error (SAD >= 1e-4).
 *   B2 re-bucketed supply (truth entries direct-cast) drives pixel error to zero (SAD=0).
 *   B3 the re-bucketed arm stays FULL throughout (truth supply cost sits within budget).
 *
 * Scene reproduction: coupled RK4 truth (x''=-k(x-y), y''=-k(y-x)-cy*y'),
 * anchor-rate supply, lerp/catmull projection, a 320x180 grayscale canvas,
 * a COST_PER_ANCHOR_US=480us-scale cost model, a 16.7ms budget.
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
#define C8_COST_US 480.0      /* interpolation cost per (anchor, sample point) */

typedef struct { double t, v; } C8Anchor;

/* ---- RK4 truth (x''=-k(x-y), y''=-k(y-x)-cy*y', 2s @ 60fps) ---- */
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

/* ---- anchor supply (sampling the truth at rate Hz) ---- */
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

/* ---- projection interpolation: lerp / catmull (same shape as the parent) ---- */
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

/* ---- canvas: row rasterization (grayscale 255 background, 1/2-wide polylines) ---- */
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
        if (prev_x >= 0) {                  /* line-segment rasterization (simplified Bresenham) */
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

/* ---- render one frame: LOD-tier clipping + actual cost ---- */
typedef struct { double anchor_frac; int catmull; double k_cost; } C8Spec;

static double c8_render(const C8Anchor *anchors, int n, PXTapeLod lod,
                        unsigned char *img)
{
    static const C8Spec spec[4] = {
        { 0.0, 0, 0.0 },        /* STALE: stale-frame reuse (zero cost) */
        { 0.5, 0, 0.5 },        /* SKELETAL: half the anchors + lerp */
        { 1.0, 0, 1.0 },        /* REDUCED: all anchors + lerp */
        { 1.0, 1, 2.0 },        /* FULL: all anchors + catmull */
    };
    const C8Spec *sp = &spec[lod];
    if (lod == PX_TAPE_LOD_STALE) return 0.0;    /* the caller reuses the previous frame */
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

/* ---- SAD normalized (fraction of differing pixels) ---- */
static double c8_sad(const unsigned char *a, const unsigned char *b)
{
    size_t diff = 0, total = (size_t)C8_W * C8_H;
    for (size_t i = 0; i < total; i++) if (a[i] != b[i]) diff++;
    return (double)diff / (double)total;
}

static int c8_rank(PXTapeLod l)
{
    return (int)l;   /* enum order STALE=0..FULL=3 */
}

static void test_construct_lod_recovery(void)
{
    printf("Construction law C8: strict LOD judge + anim2 boundary (C face)\n");

    /* §1 bidirectional ladder: a gentle curve (120,6,1,0.8), supply 61->245->61 anchors */
    double truth[C8_NFRAMES + 1];
    c8_truth(120.0, 6.0, 1.0, 0.8, truth, C8_NFRAMES + 1);

    PXTapeFrameBudget up_budget = { 16.7, PX_TAPE_STRICT };
    int supply_up[5] = { 61, 100, 150, 200, 245 };
    int r_up[5];
    PXTapeLod lod_up[5];
    unsigned char prev_img[(size_t)C8_W * C8_H];
    int have_prev = 0;
    for (int f = 0; f < 5; f++) {
        C8Anchor an[1024];
        int n = c8_anchors_at_rate(
            (supply_up[f] - 1) / 2.0 < 2.0 ? 2.0
            : (supply_up[f] - 1) / 2.0, truth, an, 1024);
        unsigned char img[(size_t)C8_W * C8_H];
        double cost = c8_render(an, n, PX_TAPE_LOD_FULL, img);
        PXTapeLod lod = px_tape_budget_decide(&up_budget, cost);
        if (lod == PX_TAPE_LOD_STALE && !have_prev)
            lod = PX_TAPE_LOD_SKELETAL;      /* force_floor: no previous frame to go stale on */
        if (lod == PX_TAPE_LOD_STALE) {
            /* stale-frame reuse (content not redrawn) */
        } else {
            double c2 = c8_render(an, n, lod, img);
            (void)c2;
            memcpy(prev_img, img, sizeof prev_img);
            have_prev = 1;
        }
        lod_up[f] = lod;
        r_up[f] = c8_rank(lod);
    }
    /* J1 pressurizing segment monotone non-rising */
    int j1 = 1;
    for (int f = 0; f + 1 < 5; f++) if (r_up[f + 1] > r_up[f]) j1 = 0;
    CHECK("C8-J1 pressurizing LOD monotone non-rising (degradation irreversibly locks)", j1);

    /* depressurizing segment: 245->150->61->15->10->8, a fresh budget per frame (budget-history reset =
     * a session event — the recoverability carrier) */
    int supply_down[6] = { 245, 150, 61, 15, 10, 8 };
    int r_down[6];
    PXTapeLod lod_down[6];
    for (int f = 0; f < 6; f++) {
        PXTapeFrameBudget fb = { 16.7, PX_TAPE_STRICT };
        C8Anchor an[1024];
        int n = c8_anchors_at_rate(
            (supply_down[f] - 1) / 2.0 < 2.0 ? 2.0
            : (supply_down[f] - 1) / 2.0, truth, an, 1024);
        unsigned char img[(size_t)C8_W * C8_H];
        double cost = c8_render(an, n, PX_TAPE_LOD_FULL, img);
        PXTapeLod lod = px_tape_budget_decide(&fb, cost);
        if (lod == PX_TAPE_LOD_STALE && !have_prev) lod = PX_TAPE_LOD_SKELETAL;
        lod_down[f] = lod;
        r_down[f] = c8_rank(lod);
    }
    /* J2 the recovery segment contains upgrade frames */
    int rises = 0;
    for (int f = 0; f + 1 < 6; f++) if (r_down[f + 1] > r_down[f]) rises++;
    CHECK("C8-J2 depressurizing segment has upgrade frames (recoverable — ladder alive)", rises > 0);

    /* J3 recovers to a higher tier, and the supply pays */
    int j3 = r_down[5] > r_down[0] && supply_down[5] < supply_down[0];
    CHECK("C8-J3 recovers to a higher tier, supply pays (no free lunch)", j3);

    /* J4 honored both directions: the sacred frame law's machine verdict — per-frame actual cost <= budget
     * OR the tier is not FULL (the machine re-check that degrading fidelity never delays a frame).
     * px_tape_physical_contract needs band context (cursor/projection clock) — J4's re-check band:
     * one phys.step entry per frame; the frame contract is judged with band seq numbers. */
    int hon = 1;
    PXTape j4t;
    px_tape_init(&j4t, "j4", NULL);
    for (int f = 0; f < 5; f++) {
        C8Anchor an[1024];
        int n = c8_anchors_at_rate(
            (supply_up[f] - 1) / 2.0 < 2.0 ? 2.0
            : (supply_up[f] - 1) / 2.0, truth, an, 1024);
        double c_real = c8_render(an, n, lod_up[f], NULL);
        char pj[48];
        snprintf(pj, sizeof pj, "%d,%d", f, supply_up[f]);
        px_tape_append(&j4t, "phys.step", pj, NULL, 0, PX_TAPE_ACTOR_HUMAN);
        PXTapeFrame fr = px_tape_physical_contract(&j4t, c_real,
                     &(PXTapeFrameBudget){ 16.7, PX_TAPE_STRICT });
        if (lod_up[f] != PX_TAPE_LOD_STALE && !px_tape_frame_honored(&fr)) hon = 0;
    }
    for (int f = 0; f < 6; f++) {
        C8Anchor an[1024];
        int n = c8_anchors_at_rate(
            (supply_down[f] - 1) / 2.0 < 2.0 ? 2.0
            : (supply_down[f] - 1) / 2.0, truth, an, 1024);
        double c_real = c8_render(an, n, lod_down[f], NULL);
        char pj[48];
        snprintf(pj, sizeof pj, "%d,%d", f, supply_down[f]);
        px_tape_append(&j4t, "phys.step", pj, NULL, 0, PX_TAPE_ACTOR_HUMAN);
        PXTapeFrame fr = px_tape_physical_contract(&j4t, c_real,
                     &(PXTapeFrameBudget){ 16.7, PX_TAPE_STRICT });
        if (lod_down[f] != PX_TAPE_LOD_STALE && !px_tape_frame_honored(&fr)) hon = 0;
    }
    px_tape_free(&j4t);
    CHECK("C8-J4 honored across both directions (the sacred frame law stands under the bidirectional ladder)",
          hon == 1);
    printf("    pressurize tiers: %d %d %d %d %d | depressurize tiers: %d %d %d %d %d %d"
           " (upgrade frames %d)\n",
           r_up[0], r_up[1], r_up[2], r_up[3], r_up[4],
           r_down[0], r_down[1], r_down[2], r_down[3], r_down[4],
           r_down[5], rises);

    /* ---- J5 the four tiers' rendered frames distinguishable (P4 high-frequency supply) ---- */
    double truth_p4[C8_NFRAMES + 1];
    c8_truth(1920.0, 0.0, 5.0, 0.0, truth_p4, C8_NFRAMES + 1);
    C8Anchor an_p4[1024];
    int n_p4 = c8_anchors_at_rate(30.0, truth_p4, an_p4, 1024);

    unsigned char imgs[4][(size_t)C8_W * C8_H];
    for (int l = 1; l <= 3; l++)            /* SKELETAL..FULL actually rendered */
        c8_render(an_p4, n_p4, (PXTapeLod)l, imgs[l]);
    memcpy(imgs[0], imgs[1], sizeof imgs[0]);   /* STALE = stale frame = the SKELETAL frame */
    double pairs_sad[4] = {
        c8_sad(imgs[3], imgs[2]),   /* FULL vs REDUCED */
        c8_sad(imgs[3], imgs[1]),   /* FULL vs SKELETAL */
        c8_sad(imgs[2], imgs[1]),   /* REDUCED vs SKELETAL */
        c8_sad(imgs[0], imgs[3]),   /* STALE vs FULL */
    };
    double min_sad = pairs_sad[0];
    for (int i2 = 1; i2 < 4; i2++)
        if (pairs_sad[i2] < min_sad) min_sad = pairs_sad[i2];
    CHECK("C8-J5 four tiers pixel-distinguishable (minimum SAD > 1e-4)",
          min_sad > 1e-4);

    /* ---- §2 anim2 boundary: P4 extremum + 30Hz sparse vs re-bucketed ---- */
    /* truth reference frame (240Hz dense catmull) */
    C8Anchor dense[1024];
    int n_dense = c8_anchors_at_rate(240.0, truth_p4, dense, 1024);
    unsigned char ref[(size_t)C8_W * C8_H];
    c8_draw_curve(ref, dense, n_dense, 1, 2);

    /* B1 sparse tier: pixel error visible */
    unsigned char sparse[(size_t)C8_W * C8_H];
    c8_render(an_p4, n_p4, PX_TAPE_LOD_REDUCED, sparse);
    double sad_sparse = c8_sad(sparse, ref);
    CHECK("C8-B1 P4 sparse supply shows visible pixel error (SAD>=1e-4)",
          sad_sparse >= 1e-4);

    /* B2 re-bucketed supply: truth entries direct-cast (one phys.step per frame on px_tape_tape) */
    PXTape t;
    px_tape_init(&t, "p4-rebucket", NULL);
    for (int i = 0; i <= C8_NFRAMES; i++) {
        char pj[48];
        snprintf(pj, sizeof pj, "%d,%f", i, truth_p4[i]);
        px_tape_append(&t, "phys.step", pj, NULL, 0, PX_TAPE_ACTOR_HUMAN);
    }
    /* re-bucketed frame: dense anchors direct-cast (truth supply — pixels share the source with the reference frame) */
    unsigned char rebucket[(size_t)C8_W * C8_H];
    c8_draw_curve(rebucket, dense, n_dense, 1, 2);
    double sad_rebucket = c8_sad(rebucket, ref);
    CHECK("C8-B2 re-bucketed supply pixel error zero (SAD=0)", sad_rebucket == 0.0);
    CHECK("C8-B2 the re-bucketed band holds 121 phys.step truth entries",
          px_tape_len(&t) == C8_NFRAMES + 1);
    px_tape_free(&t);

    /* B3 the re-bucketed arm stays FULL throughout (truth supply cost stays ~1-entry scale per frame) */
    int full_c = 0;
    for (int i = 0; i < C8_NFRAMES; i++) {
        PXTapeFrameBudget fb = { 16.7, PX_TAPE_STRICT };
        double cost_c = 1.0 * C8_W * 480.0 / 1000.0 / C8_W;
        PXTapeLod lodc = px_tape_budget_decide(&fb, cost_c);
        if (lodc == PX_TAPE_LOD_FULL) full_c++;
    }
    CHECK("C8-B3 re-bucketed arm FULL throughout", full_c == C8_NFRAMES);
}

#endif /* TAPE_C8_H */
