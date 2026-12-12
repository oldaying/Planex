/* v6_bench.c — v6 地层的物理契约 p99 数字（ADR-0052 Decision 3 的
 * 仪器面；对应隔离腿 conv/tape/c/tape_bench.c 的 v6 形状，另加
 * 压缩/快照机制臂）。
 * 运行：./v6_bench  （判决通过 exit 0）
 * 预注册判决：append p99、增量 fold p99、压缩后 fold p99 均须远低于
 * 100ms 直接操纵档，否则证伪条件 (ii) 在 v6 地层成立。
 */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

#include "planex/tape_kernel.h"
#include "planex/px_test_seed.h"  /* PX_TEST_SEED 协议（ADR-0061 P1） */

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

static unsigned long long e2_probe(void);   /* 前置：锚探针的种子 rng */

static double now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

static void bench_fold(void *acc, const V6Entry *e) { (void)acc; (void)e; }

#define SNAP_KIND "__snapshot__"

/* 锚定位探针的种子（E2 惯例；PX_TEST_SEED 协议接入——ADR-0061 P1） */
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

    /* PX_TEST_SEED 协议（ADR-0061 P1）：覆盖锚探针种子做探索性
     * 运行；未设置时保持历史比特流（E2 惯例种子）不变。 */
    anchor_rng_state = px_test_seed("test_tape_bench", anchor_rng_state);

    /* ---- 1. append p99（10 万条目，约一整天重度交互量）---- */
    V6Tape t;
    v6_tape_init(&t, "bench", NULL);
    double *ap = malloc(N_APPEND * sizeof(double));
    char pj[32];
    for (int i = 0; i < N_APPEND; i++) {
        snprintf(pj, sizeof pj, "{\"i\":%d}", i);
        double t0 = now_ms();
        v6_tape_append(&t, "n", pj, NULL, 0, V6_ACTOR_HUMAN);
        ap[i] = now_ms() - t0;
    }
    double append_p99 = p99(ap, N_APPEND) * 1000.0;   /* µs */
    free(ap);

    /* ---- 2. 增量 fold p99（近端窗口，500 采样）---- */
    double *fs = malloc(N_FOLD_SAMPLES * sizeof(double));
    for (int s = 0; s < N_FOLD_SAMPLES; s++) {
        v6_tape_seek(&t, N_APPEND);
        v6_tape_undo(&t); v6_tape_undo(&t); v6_tape_undo(&t);
        double t0 = now_ms();
        v6_tape_fold(&t, bench_fold, NULL, 0, 0);
        fs[s] = now_ms() - t0;
    }
    double fold_p99 = p99(fs, N_FOLD_SAMPLES);
    free(fs);

    /* ---- 3. 压缩机制 ---- */
    /* 采样后游标悬在近端：契约要求 cursor==head 才可压缩 */
    v6_tape_seek(&t, v6_tape_head(&t));
    char snap_payload[48];
    snprintf(snap_payload, sizeof snap_payload,
             "{\"folded\":%d}", N_APPEND - 1000);
    double tc0 = now_ms();
    long cut = v6_tape_compact(&t, 1000, SNAP_KIND, snap_payload);
    double compact_ms = now_ms() - tc0;

    double *fs2 = malloc(N_FOLD_SAMPLES * sizeof(double));
    for (int s = 0; s < N_FOLD_SAMPLES; s++) {
        double t0 = now_ms();
        v6_tape_fold(&t, bench_fold, NULL, 0, 0);
        fs2[s] = now_ms() - t0;
    }
    double fold2_p99 = p99(fs2, N_FOLD_SAMPLES);
    free(fs2);

    /* ---- 4. 周期快照 ---- */
    V6Tape p;
    v6_tape_init(&p, "periodic", NULL);
    for (int i = 0; i < 10000; i++) {
        snprintf(pj, sizeof pj, "%d", i);
        v6_tape_append(&p, "estimate.chips", pj, NULL, 0, V6_ACTOR_HUMAN);
        if ((i + 1) % 1000 == 0) {
            snprintf(pj, sizeof pj, "{\"v\":%d,\"at\":%ld}", i,
                     (long)v6_tape_head(&p));
            v6_tape_append(&p, SNAP_KIND, pj, NULL, 0, V6_ACTOR_HUMAN);
        }
    }
    double *as_ = malloc(N_FOLD_SAMPLES * sizeof(double));
    for (int s = 0; s < N_FOLD_SAMPLES; s++) {
        Seq probe = 1 + (Seq)(e2_probe() % (Seq)v6_tape_head(&p));
        double t0 = now_ms();
        v6_tape_snapshot_before(&p, probe, SNAP_KIND);
        as_[s] = now_ms() - t0;
    }
    double anchor_p99 = p99(as_, N_FOLD_SAMPLES);
    free(as_);

    printf("规模：10 万条目（append）+ 压缩 keep=1000 + 周期快照带\n");
    printf("append          n=%d  p99=%.4fµs\n", N_APPEND, append_p99);
    printf("fold 增量(近端) n=%d  p99=%.4fms\n", N_FOLD_SAMPLES, fold_p99);
    printf("压缩            cut=%ld  费时=%.3fms  折后 fold p99=%.4fms\n",
           cut, compact_ms, fold2_p99);
    printf("快照锚定位      n=%d  p99=%.6fms\n", N_FOLD_SAMPLES, anchor_p99);

    if (append_p99 > 100.0) { printf("FAIL append p99\n"); fail = 1; }
    if (fold_p99 > 100.0) { printf("FAIL fold p99\n"); fail = 1; }
    if (fold2_p99 > 100.0) { printf("FAIL compacted fold p99\n"); fail = 1; }
    if (anchor_p99 > 100.0) { printf("FAIL anchor p99\n"); fail = 1; }
    if (cut != N_APPEND - 1000) { printf("FAIL cut=%ld\n", cut); fail = 1; }

    v6_tape_free(&t);
    v6_tape_free(&p);

    if (fail) {
        px_test_seed_print("test_tape_bench", anchor_rng_state);
        return 1;
    }
    printf("证伪条件 (ii) 不成立（v6 地层）：append p99=%.4fµs、"
           "增量 fold p99=%.4fms、折后 fold p99=%.4fms、"
           "锚定位 p99=%.6fms 均远低于 100ms 直接操纵档。\n",
           append_p99, fold_p99, fold2_p99, anchor_p99);
    printf("v6 地层在 10 万条目规模上守住物理契约。\n");
    return 0;
}

