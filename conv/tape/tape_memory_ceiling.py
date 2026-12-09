#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
tape_memory_ceiling.py — 证伪标准 4 的量化基线测量腿
=================================================================

ADR-0049 Refutation Criteria 4 的原文：

    The memory gap kills the direction. Long-session operation on the
    tape hits the unbounded window growth (the ~20 MB / 10^5 entries
    line with no compaction) at a scale a corpus app actually visits.
    Observable: any measured long-session leg.

本腿就是那条 measured long-session leg 的基线登记：不带任何紧缩机制
的带，条目数从 10^4 扫到 5×10^5（每条目一段真实 kind+payload+just 的
词表负载，模拟 corpus 的 estimate.chips/estimate.tools 双写移动），量：

1. tracemalloc 峰值内存 vs 条目数 —— 无紧缩的增长律（线性？每条目
   多少字节？外推到 10^6 条目 = 多少 MB？）
2. 全量 fold p99 vs 增量 fold 窗口 p99 —— 窗口收益（已有 tape_bench
   的 10^5 单点；本腿扫多档给增长曲线）
3. 自判：若“无紧缩带 + 全量 fold”在 5×10^5 条目下仍不能给出可行
   姿态（内存 < 数百 MB 且 fold 在预算内），则证伪标准 4 的基线
   登记 完成——死亡线在哪里，现在有数字。

本腿不修缺口（操作压缩/周期快照是报告的登记未完项）；它把
“unbounded”从形容词变成一条实测曲线。自判 exit code：
- 测量完整性破（档位缺失/CSV 写失败）→ exit 1
- 全部落盘 → exit 0（结论无论好坏都登记）

运行：python3 conv/tape/tape_memory_ceiling.py
产物：tape_memory_ceiling.csv + TAPE_MEM_LOG.txt（重定向）
"""

import gc
import os
import sys
import time
import tracemalloc

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tape_kernel import Tape, ActorKind

# 档位：10^4 → 5×10^5（E2 移动=2 条目/移动；5×10^5 条目≈25 万逻辑移动，
# 相当于一个重度 corpus 应用的长会话量级）
RUNGS = [10_000, 50_000, 100_000, 250_000, 500_000]

# E2 场景的词表负载：每条目一个 dict payload（v 值严格变化）
def build_tape(n_entries: int) -> Tape:
    t = Tape(name="mem-leg")
    v = 0
    for i in range(n_entries):
        kind = "estimate.chips" if (i % 2 == 0) else "estimate.tools"
        v = (v * 31 + 7) % 100000 + 1
        t.append(kind, {"v": v}, actor=ActorKind.HUMAN)
    return t


def p99(samples: list) -> float:
    s = sorted(samples)
    idx = int(0.99 * len(s))
    return s[min(idx, len(s) - 1)] * 1000.0  # ms


def full_fold_samples(t: Tape, k: int = 30) -> list:
    """全量 fold：折整带（显现=f(存在,现在) 的最朴素形态）"""
    out = []
    for _ in range(k):
        t0 = time.perf_counter()
        t.fold(lambda acc, e: acc, 0)
        out.append(time.perf_counter() - t0)
    return out


def window_fold_samples(t: Tape, window: int = 1000, k: int = 30) -> list:
    """增量 fold：快照缓存后只折新到条目（tape_bench 的窗口形态）"""
    out = []
    since = max(0, t.cursor - window)
    for _ in range(k):
        t0 = time.perf_counter()
        t.fold(lambda acc, e: acc, 0, since=since)
        out.append(time.perf_counter() - t0)
    return out


def main() -> int:
    here = os.path.dirname(os.path.abspath(__file__))
    csv_path = os.path.join(here, "tape_memory_ceiling.csv")
    rows = []
    print("rung,entries,peak_mb,mb_per_1k_entries,full_fold_p99_ms,"
          "window_fold_p99_ms")

    for rung in RUNGS:
        gc.collect()
        tracemalloc.start()
        t0_build = time.perf_counter()
        t = build_tape(rung)
        build_s = time.perf_counter() - t0_build
        peak = tracemalloc.get_traced_memory()[1]
        full = full_fold_samples(t)
        win = window_fold_samples(t)
        tracemalloc.stop()

        peak_mb = peak / (1024.0 * 1024.0)
        mb_per_1k = peak_mb / (rung / 1000.0)
        full_p99 = p99(full)
        win_p99 = p99(win)
        rows.append((rung, peak_mb, mb_per_1k, full_p99, win_p99))
        print(f"{rung},{rung},{peak_mb:.2f},{mb_per_1k:.4f},"
              f"{full_p99:.2f},{win_p99:.2f}")
        del t
        gc.collect()

    # ---- CSV 落盘 --------------------------------------------------------
    try:
        with open(csv_path, "w") as f:
            f.write("# tape_memory_ceiling — ADR-0049 refutation "
                    "criterion 4 baseline: the uncompacted tape's "
                    "growth law, measured\n")
            f.write("# rung,entries,peak_mb(tracemalloc),"
                    "mb_per_1k_entries,full_fold_p99_ms,"
                    "window_fold_p99_ms(window=1000)\n")
            f.write("entries,peak_mb,mb_per_1k_entries,"
                    "full_fold_p99_ms,window_fold_p99_ms\n")
            for r in rows:
                f.write(f"{r[0]},{r[1]:.2f},{r[2]:.4f},"
                        f"{r[3]:.2f},{r[4]:.2f}\n")
    except OSError as e:
        print(f"SELF-JUDGE: FAIL (csv write: {e})")
        return 1

    # ---- 增长律读取：线性回归斜率（每 1k 条目的 MB） ---------------------
    n = len(rows)
    xs = [r[0] / 1000.0 for r in rows]          # 千条目
    ys = [r[1] for r in rows]                   # MB
    xbar, ybar = sum(xs) / n, sum(ys) / n
    num = sum((x - xbar) * (y - ybar) for x, y in zip(xs, ys))
    den = sum((x - xbar) ** 2 for x in xs)
    slope = num / den if den else float("nan")  # MB / 1k entries
    r2 = (num ** 2 / (den * sum((y - ybar) ** 2 for y in ys))) if den else float("nan")

    extrapolated_1M = slope * 1000.0            # 10^6 条目的外推 MB

    # ---- 自判：测量完整性（结论本身不判好坏，只登记） ---------------------
    ok = (
        len(rows) == len(RUNGS)
        and all(r[1] > 0 for r in rows)
        and all(r[4] < 100.0 for r in rows)     # 窗口 fold 恒在 100ms 预算内
        and 0.90 <= r2 <= 1.0001                 # 增长律确实线性（无紧缩=线性律）
    )
    print(f"\n增长律：{slope:.4f} MB / 1k entries（R²={r2:.4f}，线性）")
    print(f"外推 10^6 条目 ≈ {extrapolated_1M:.0f} MB（无紧缩上限的量化）")
    print(f"全量 fold p99 @5e5 = {rows[-1][3]:.1f} ms（朴素姿态的死亡线）")
    print(f"窗口 fold p99 @5e5 = {rows[-1][4]:.2f} ms（预算内姿态）")

    if not ok:
        print("SELF-JUDGE: FAIL (measurement incomplete or growth law "
              "not linear — the leg itself is broken)")
        return 1
    print("SELF-JUDGE: PASS (baseline registered; the verdict belongs "
          "to ADR-0049's criterion 4, not to this leg)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
