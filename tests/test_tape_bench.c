/* px_tape_bench.c — the tape stratum's physical-contract p99 numbers (ADR-0052 Decision 3's
 * instrument face; the v6 shape of the quarantine leg conv/tape/c/tape_bench.c, plus
 * the compaction/snapshot mechanism arms).
 * Run: ./px_tape_bench  (the verdict passes with exit 0)
 * Pre-registered verdict: append p99, incremental fold p99, post-compaction fold p99
 * must all sit far below the 100ms direct-manipulation tier, or falsification condition (ii) holds here.
 */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

#include "planex/tape_kernel.h"
#include "planex/px_test_seed.h"  /* the PX_TEST_SEED protocol (ADR-0061 P1) */

#define N_APPEND 100000
#define N_FOLD_SAMPLES 500

static int cmp_double(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

static double p99(double *xs, size_t n)
{
    qsort(xs, n, sizeof xs[0], cmp_double);
    return xs[(size_t)(0.99 * n) - 1];
}

static unsigned long long e2_probe(void);   /* fwd decl: the anchor probe's seeded rng */

static double now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

static void bench_fold(void *acc, const PXTapeEntry *e) { (void)acc; (void)e; }

#define SNAP_KIND "__snapshot__"

/* the anchor-probe seed (E2 convention; wired to the PX_TEST_SEED protocol — ADR-0061 P1) */
static unsigned long long anchor_rng_state = 0x9E3779B97F4A7C15ULL;
static unsigned long long e2_probe(void)
{
    unsigned long long x = anchor_rng_state;
    x ^= x << 13; x ^= x >> 7; x ^= x << 17;
    anchor_rng_state = x;
    return x;
}

int main(void)
{
    int fail = 0;

    /* PX_TEST_SEED protocol (ADR-0061 P1): override the anchor-probe seed for exploratory
     * runs; unset keeps the historical bitstream (the E2 convention seed) unchanged. */
    anchor_rng_state = px_test_seed("test_tape_bench", anchor_rng_state);

    /* ---- 1. append p99 (100k entries, roughly a full day of heavy interaction) ---- */
    PXTape t;
    px_tape_init(&t, "bench", NULL);
    double *ap = malloc(N_APPEND * sizeof(double));
    char pj[32];
    for (int i = 0; i < N_APPEND; i++) {
        snprintf(pj, sizeof pj, "{\"i\":%d}", i);
        double t0 = now_ms();
        px_tape_append(&t, "n", pj, NULL, 0, PX_TAPE_ACTOR_HUMAN);
        ap[i] = now_ms() - t0;
    }
    double append_p99 = p99(ap, N_APPEND) * 1000.0;   /* µs */
    free(ap);

    /* ---- 2. incremental fold p99 (near window, 500 samples) ---- */
    double *fs = malloc(N_FOLD_SAMPLES * sizeof(double));
    for (int s = 0; s < N_FOLD_SAMPLES; s++) {
        px_tape_seek(&t, N_APPEND);
        px_tape_undo(&t); px_tape_undo(&t); px_tape_undo(&t);
        double t0 = now_ms();
        px_tape_fold(&t, bench_fold, NULL, 0, 0);
        fs[s] = now_ms() - t0;
    }
    double fold_p99 = p99(fs, N_FOLD_SAMPLES);
    free(fs);

    /* ---- 3. compaction mechanism ---- */
    /* after sampling the cursor hangs near the tail: the contract requires cursor==head to compact */
    px_tape_seek(&t, px_tape_head(&t));
    char snap_payload[48];
    snprintf(snap_payload, sizeof snap_payload,
             "{\"folded\":%d}", N_APPEND - 1000);
    double tc0 = now_ms();
    long cut = px_tape_compact(&t, 1000, SNAP_KIND, snap_payload);
    double compact_ms = now_ms() - tc0;

    double *fs2 = malloc(N_FOLD_SAMPLES * sizeof(double));
    for (int s = 0; s < N_FOLD_SAMPLES; s++) {
        double t0 = now_ms();
        px_tape_fold(&t, bench_fold, NULL, 0, 0);
        fs2[s] = now_ms() - t0;
    }
    double fold2_p99 = p99(fs2, N_FOLD_SAMPLES);
    free(fs2);

    /* ---- 4. periodic snapshots ---- */
    PXTape p;
    px_tape_init(&p, "periodic", NULL);
    for (int i = 0; i < 10000; i++) {
        snprintf(pj, sizeof pj, "%d", i);
        px_tape_append(&p, "estimate.chips", pj, NULL, 0, PX_TAPE_ACTOR_HUMAN);
        if ((i + 1) % 1000 == 0) {
            snprintf(pj, sizeof pj, "{\"v\":%d,\"at\":%ld}", i,
                     (long)px_tape_head(&p));
            px_tape_append(&p, SNAP_KIND, pj, NULL, 0, PX_TAPE_ACTOR_HUMAN);
        }
    }
    double *as_ = malloc(N_FOLD_SAMPLES * sizeof(double));
    for (int s = 0; s < N_FOLD_SAMPLES; s++) {
        Seq probe = 1 + (Seq)(e2_probe() % (Seq)px_tape_head(&p));
        double t0 = now_ms();
        px_tape_snapshot_before(&p, probe, SNAP_KIND);
        as_[s] = now_ms() - t0;
    }
    double anchor_p99 = p99(as_, N_FOLD_SAMPLES);
    free(as_);

    printf("Scale: 100k entries (append) + compaction keep=1000 + periodic-snapshot band\n");
    printf("append          n=%d  p99=%.4fµs\n", N_APPEND, append_p99);
    printf("fold incremental (near window) n=%d  p99=%.4fms\n", N_FOLD_SAMPLES, fold_p99);
    printf("compaction      cut=%ld  took=%.3fms  post-fold p99=%.4fms\n",
           cut, compact_ms, fold2_p99);
    printf("snapshot anchoring  n=%d  p99=%.6fms\n", N_FOLD_SAMPLES, anchor_p99);

    if (append_p99 > 100.0) { printf("FAIL append p99\n"); fail = 1; }
    if (fold_p99 > 100.0) { printf("FAIL fold p99\n"); fail = 1; }
    if (fold2_p99 > 100.0) { printf("FAIL compacted fold p99\n"); fail = 1; }
    if (anchor_p99 > 100.0) { printf("FAIL anchor p99\n"); fail = 1; }
    if (cut != N_APPEND - 1000) { printf("FAIL cut=%ld\n", cut); fail = 1; }

    px_tape_free(&t);
    px_tape_free(&p);

    if (fail) {
        px_test_seed_print("test_tape_bench", anchor_rng_state);
        return 1;
    }
    printf("Falsification condition (ii) does NOT hold (tape stratum): append p99=%.4fus, "
           "incremental fold p99=%.4fms, post-compaction fold p99=%.4fms, "
           "anchor p99=%.6fms — all far below the 100ms direct-manipulation tier.\n",
           append_p99, fold_p99, fold2_p99, anchor_p99);
    printf("The tape stratum holds the physical contract at 100k-entry scale.\n");
    return 0;
}

