/* tape_bench.c — 证伪条件 (ii) 的 C 语言腿（对应 Python tape_bench.py）
 * 预登记判决：append p99 与增量 fold p99 均须远低于 100ms 直接操纵档，
 * 否则证伪条件 (ii) 在 C 语言下成立，带式核心形式降级为实现技术。
 * 运行：./tape_bench  （判决通过 exit 0）
 */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

#include "tape_kernel.h"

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
    return xs[(size_t)(0.99 * n) - 1];     /* 与 Python 同族 floor 舍入 */
}

static double now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

static double median(double *xs, size_t n)
{
    qsort(xs, n, sizeof xs[0], cmp_double);
    return (n % 2) ? xs[n / 2] : (xs[n / 2 - 1] + xs[n / 2]) / 2.0;
}

static void id_fold(void *acc, const Entry *e) { (void)acc; (void)e; }

int main(void)
{
    /* ---- 臂 1：append 10^5 ---- */
    Tape t;
    tape_init(&t, "bench", NULL);
    double *lat_a = malloc(N_APPEND * sizeof(double));
    char pj[64];
    for (int i = 0; i < N_APPEND; i++) {
        int n = snprintf(pj, sizeof pj,
                         "{\"cell\":\"A%d\",\"v\":%d}", i % 1000, i);
        (void)n;
        double t0 = now_ms();
        tape_append(&t, "cell.set", pj, NULL, 0, ACTOR_HUMAN);
        lat_a[i] = now_ms() - t0;
    }
    printf("规模：%d 条目（约一整天重度交互的量）\n", N_APPEND);
    /* max 在排序破坏前先扫出（p99 会原地 qsort）*/
    double max_a = 0;
    for (int i = 0; i < N_APPEND; i++)
        if (lat_a[i] > max_a) max_a = lat_a[i];
    printf("append           n=%d  p50=%.4fms  p99=%.4fms  max=%.3fms\n",
           N_APPEND, median(lat_a, N_APPEND), p99(lat_a, N_APPEND), max_a);

    /* ---- 臂 2：增量 fold（最近 1000 条窗口）---- */
    double *lat_i = malloc(N_FOLD_SAMPLES * sizeof(double));
    for (int i = 0; i < N_FOLD_SAMPLES; i++) {
        Seq until = t.cursor;
        Seq since = (t.cursor > 1000) ? t.cursor - 1000 : 0;
        double t0 = now_ms();
        tape_fold(&t, id_fold, NULL, until, since);
        lat_i[i] = now_ms() - t0;
    }
    printf("fold 增量(1k)    n=%d  p50=%.4fms  p99=%.4fms\n",
           N_FOLD_SAMPLES, median(lat_i, N_FOLD_SAMPLES),
           p99(lat_i, N_FOLD_SAMPLES));

    /* ---- 判决（预登记规则）---- */
    double pa = p99(lat_a, N_APPEND);
    double pi = p99(lat_i, N_FOLD_SAMPLES);
    printf("================================\n");
    if (pa < 100.0 && pi < 100.0) {
        printf("证伪条件 (ii) 不成立（C 腿）：append p99=%.4fms、"
               "增量 fold p99=%.4fms 均远低于 100ms 直接操纵档。\n",
               pa, pi);
        printf("带式核心形式在 C 语言、10 万条目规模上守住物理契约。\n");
        tape_free(&t);
        return 0;
    }
    printf("证伪条件 (ii) 成立（C 腿）：带式从核心形式降级为实现技术。\n");
    tape_free(&t);
    return 1;
}
