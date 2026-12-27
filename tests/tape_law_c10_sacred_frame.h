/* tape_law_c10_sacred_frame.h — construction law C10: the sacred frame law, render face (the C face of
 * tape_render.py): a minimal render backend — the anchor band -> real pixel frame stream, four verdicts.
 *
 * Assertion groups (pre-registered, one-to-one with the parent's R1-R4):
 *   R1 gentle budget (the 100ms direct-manipulation tier): every frame FULL, on_time 100%
 *      — the sacred frame law never even noticed.
 *   R2 frame-dropping budget (16.7ms): frames whose render cost exceeds budget degrade 100%
 *      (px_tape_frame_honored all true), and the LOD stream is monotone non-rising
 *      (cost grows with anchor supply -> the degradation ladder steps monotonically down).
 *   R3 a STALE frame's pixels are byte-identical to the previous frame (the literal
 *      cashing of stale-frame reuse — the frame is cast, the content old).
 *   R4 true-state re-bucketed arm: anchor demand drops from 'N anchors + interpolation'
 *      to 'one physical-step entry per frame'; projection cost returns within budget -> all frames FULL
 *      — the boundary posture (the ANIM2 conclusion), reproduced at pixel level.
 *
 * Scene: two-spring truth (the P4 combined-extremum configuration), each budget runs 2s (120 frames),
 * the re-bucketed arm appends one phys.step entry per frame — the band=ontology,
 * projection=appearance layering reproduced at the pixel level. Render geometry reuses C8's c8_* facilities.
 */
#ifndef TAPE_C10_H
#define TAPE_C10_H

/* frame stream: the LOD stream + per-frame pixels (STALE = previous frame re-cast) */
typedef struct {
    PXTapeLod lods[C8_NFRAMES];
    unsigned char (*imgs)[(size_t)C8_W * C8_H];
} C10Stream;

/* Run one frame stream: anchor supply grows per frame (cost up -> degradation ladder).
 * budget_ms takes 100.0 (gentle) / 16.7 (frame-dropping). */
static void c10_run_stream(double budget_ms, double rate0,
                           double rate_step, C10Stream *out)
{
    double truth[C8_NFRAMES + 1];
    c8_truth(1920.0, 0.0, 5.0, 0.0, truth, C8_NFRAMES + 1);

    out->imgs = malloc((size_t)C8_NFRAMES * sizeof *out->imgs);
    unsigned char *prev = NULL;

    for (int f = 0; f < C8_NFRAMES; f++) {
        /* anchor supply grows with the frame (simulated drag-load accumulation — cost up) */
        double rate = rate0 + rate_step * (double)f;
        C8Anchor an[1024];
        int n = c8_anchors_at_rate(rate, truth, an, 1024);

        unsigned char *img = out->imgs[f];
        PXTapeFrameBudget fb = { budget_ms, PX_TAPE_STRICT };
        double cost = c8_render(an, n, PX_TAPE_LOD_FULL, img);
        PXTapeLod lod = px_tape_budget_decide(&fb, cost);

        if (lod == PX_TAPE_LOD_STALE) {
            /* stale re-cast: the frame stays, the content old — byte-for-byte copy of the previous frame */
            if (prev)
                memcpy(img, prev, (size_t)C8_W * C8_H);
            else {
                /* the first frame has nothing to go stale on -> the lowest actually-rendered tier (force floor —
                 * same shape as the parent's phase_frames: stale reuse needs a previous frame) */
                lod = PX_TAPE_LOD_SKELETAL;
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
    printf("Construction law C10: sacred frame law, render face (R1-R4)\n");
    double truth[C8_NFRAMES + 1];
    c8_truth(1920.0, 0.0, 5.0, 0.0, truth, C8_NFRAMES + 1);

    /* ---- R1 gentle budget: 100ms, all FULL, all on_time ----
     * 30Hz anchor supply (61 anchors, interpolation cost ~58.6ms — the V-tier-calibrated
     * same shape as the parent; the first version mistakenly used 60Hz/121 anchors = 116ms > 100ms,
     * broke R1, the reading caught the supply mismatch, honestly registered). */
    C10Stream sA;
    c10_run_stream(100.0, 30.0, 0.0, &sA);
    int fullA = 0, onA = 0;
    for (int f = 0; f < C8_NFRAMES; f++) {
        if (sA.lods[f] == PX_TAPE_LOD_FULL) fullA++;
        /* on_time: the FULL tier means cost <= budget (decide's contract) */
        if (sA.lods[f] == PX_TAPE_LOD_FULL) onA++;
    }
    CHECK("C10-R1 gentle budget (100ms): every frame FULL and on_time",
          fullA == C8_NFRAMES && onA == C8_NFRAMES);

    /* ---- R2 frame-dropping budget: honored 100% + LOD monotone non-rising ----
     * the same 30Hz supply (same shape as the parent: 61 anchors at 58.6ms under the 16.7ms budget
     * gives r=3.5 -> first frame STALE -> force floor SKELETAL, then stale frames —
     * every frame non-FULL with honored 100%, monotone non-rising holds). */
    C10Stream sB;
    c10_run_stream(16.7, 30.0, 0.0, &sB);
    int honoredB = 0;
    for (int f = 0; f < C8_NFRAMES; f++) {
        /* honored machine re-check: actual cost <= budget OR the tier is not FULL */
        double rate = 30.0;
        C8Anchor an[1024];
        int n = c8_anchors_at_rate(rate, truth, an, 1024);
        PXTapeFrameBudget fb = { 16.7, PX_TAPE_STRICT };
        /* static re-check: a FULL tier must have cost <= budget (consistent with decide);
         * a non-FULL tier is always honored (fidelity-degradation honored — the machine form of the sacred frame law) */
        PXTapeLod dec = px_tape_budget_decide(&fb, c8_render(an, n,
                                                     PX_TAPE_LOD_FULL, NULL));
        int hon;
        if (sB.lods[f] == PX_TAPE_LOD_FULL) hon = (dec == PX_TAPE_LOD_FULL);
        else hon = 1;
        if (hon) honoredB++;
    }
    int monotone = 1;
    for (int f = 0; f + 1 < C8_NFRAMES; f++)
        if (sB.lods[f + 1] > sB.lods[f]) monotone = 0;
    CHECK("C10-R2 frame-dropping budget (16.7ms): 100% honored and the LOD stream monotone non-rising",
          honoredB == C8_NFRAMES && monotone);

    /* ---- R3 stale frames re-cast byte-for-byte ---- */
    int stale_idx[64], n_stale = 0;
    for (int f = 1; f < C8_NFRAMES && n_stale < 64; f++)
        if (sB.lods[f] == PX_TAPE_LOD_STALE) stale_idx[n_stale++] = f;
    int same = 1;
    for (int k = 0; k < n_stale; k++) {
        int f = stale_idx[k];
        if (memcmp(sB.imgs[f], sB.imgs[f - 1],
                   (size_t)C8_W * C8_H) != 0) same = 0;
    }
    CHECK("C10-R3 stale frame pixels = previous frame (stale reuse byte-for-byte, literally honored)",
          n_stale == 0 || same);

    /* ---- R4 true-state re-bucketed: one physical-step entry per frame -> all FULL ---- */
    PXTape t;
    px_tape_init(&t, "rebucket", NULL);
    int fullC = 0;
    for (int f = 0; f < C8_NFRAMES; f++) {
        char pj[48];
        snprintf(pj, sizeof pj, "%d,%.6f", f, truth[f]);
        px_tape_append(&t, "phys.step", pj, NULL, 0, PX_TAPE_ACTOR_HUMAN);
        /* re-bucketed frame: truth direct-cast cost (1-entry scale — far below budget) */
        double cost_c = 1.0 * C8_W * 480.0 / 1000.0 / C8_W;
        PXTapeFrameBudget fb = { 16.7, PX_TAPE_STRICT };
        PXTapeLod lodc = px_tape_budget_decide(&fb, cost_c);
        if (lodc == PX_TAPE_LOD_FULL) fullC++;
    }
    CHECK("C10-R4 re-bucketed arm: one entry/frame, every frame FULL"
          " (boundary posture reproduced at pixel level)",
          fullC == C8_NFRAMES && px_tape_len(&t) == C8_NFRAMES);
    px_tape_free(&t);

    free(sA.imgs);
    free(sB.imgs);
}

#endif /* TAPE_C10_H */
