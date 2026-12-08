#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
tape_bench.py — 证伪条件 (ii) 的正面攻击
==========================================

命题：主流硬件上 append+fold 撑不住端到端 ≤0.1s。
若 p99(append) 或 p99(增量 fold) 显著低于 100ms 直接操纵档，
则证伪条件 (ii) 在该规模不成立——带式核心形式存续。

对照实验：模拟组件树范式心跳（每帧约束求解，输入依赖成本）
         vs 带式心跳（append O(1) + 预算化投影）。
"""

import gc
import statistics
import sys
import time

from tape_kernel import Tape, ActorKind, FrameBudget, LOD, physical_contract

N_APPEND = 100_000        # 十万条目 ≈ 一整天重度交互
N_FOLD_SAMPLES = 500
MS = 1000.0


def p99(xs):
    xs = sorted(xs)
    return xs[int(0.99 * len(xs)) - 1] if xs else 0.0


def bench_append():
    t = Tape()
    lat = []
    for i in range(N_APPEND):
        t0 = time.perf_counter()
        t.append("cell.set", {"cell": f"A{i%1000}", "v": i}, actor=ActorKind.HUMAN)
        lat.append((time.perf_counter() - t0) * MS)
    return t, lat


def bench_fold_full(t):
    # 全量 fold（最坏情形：无缓存，黎明重放）
    lat = []
    for _ in range(50):
        t0 = time.perf_counter()
        t.fold(lambda a, e: a, None)
        lat.append((time.perf_counter() - t0) * MS)
    return lat


def bench_fold_incremental(t):
    # 增量 fold：只折最近 1000 条（快照缓存后新到条目）
    lat = []
    for i in range(N_FOLD_SAMPLES):
        t0 = time.perf_counter()
        t.fold(lambda a, e: a, None, until=t.cursor, since=max(0, t.cursor - 1000))
        lat.append((time.perf_counter() - t0) * MS)
    return lat


def bench_solving_heartbeat(t):
    """对照：组件树心跳 = 每帧约束求解（成本随规模增长）。

    以 1000 个“待解约束”模拟增量求解器的输入依赖成本模型。
    这是 Path C 心跳的诚实代理：每帧一次 O(约束数) 扫描。
    """
    lat = []
    constraints = [(i, i * 3 % 1000, (i % 7) * 0.1) for i in range(1000)]
    for frame in range(200):
        t0 = time.perf_counter()
        s = 0.0
        for a, b, w in constraints:
            s += (a - b) * w
        lat.append((time.perf_counter() - t0) * MS)
    return lat


def bench_tape_heartbeat(t):
    """带式心跳：append O(1) + 预算化投影（fold 截断到最近 K 条）。"""
    lat = []
    for frame in range(200):
        t0 = time.perf_counter()
        t.append("frame.tick", {"f": frame}, actor=ActorKind.MACHINE)
        t.fold(lambda a, e: a, None, until=max(0, t.cursor - 200))
        lat.append((time.perf_counter() - t0) * MS)
    return lat


def main():
    gc.disable()
    print(f"规模：{N_APPEND:,} 条目（约一整天重度交互的量）")
    print("=" * 64)

    t, lat_a = bench_append()
    print(f"append           n={len(lat_a):,}  p50={statistics.median(lat_a):.4f}ms  "
          f"p99={p99(lat_a):.4f}ms  max={max(lat_a):.3f}ms")

    lat_f = bench_fold_full(t)
    print(f"fold 全量        n={len(lat_f):,}  p50={statistics.median(lat_f):.3f}ms  "
          f"p99={p99(lat_f):.3f}ms  （黎明重放，无缓存最坏情形）")

    lat_i = bench_fold_incremental(t)
    print(f"fold 增量(1k)    n={len(lat_i):,}  p50={statistics.median(lat_i):.4f}ms  "
          f"p99={p99(lat_i):.4f}ms  （快照缓存后每帧新到条目）")

    lat_s = bench_solving_heartbeat(t)
    lat_t = bench_tape_heartbeat(t)
    print("-" * 64)
    print(f"对照·求解器心跳  n={len(lat_s):,}  p50={statistics.median(lat_s):.4f}ms  "
          f"p99={p99(lat_s):.4f}ms  （组件树：每帧 1000 约束扫描）")
    print(f"带式·心跳        n={len(lat_t):,}  p50={statistics.median(lat_t):.4f}ms  "
          f"p99={p99(lat_t):.4f}ms  （append+截断投影）")

    print("-" * 64)
    budget = FrameBudget(100.0)
    frames = [budget.decide(c) for c in lat_t]
    full_ratio = sum(1 for l in frames if l == LOD.FULL) / len(frames)
    print(f"带式心跳帧预算合规率（FULL 档）：{full_ratio*100:.1f}%")
    solve_ok = p99(lat_s) <= 100.0
    print(f"求解器心跳 p99 {'≤' if solve_ok else '>'} 100ms 直接操纵档："
          f"{'合规' if solve_ok else '违约（成本输入依赖，按构造无法承诺）'}")

    # 判定
    ok_append = p99(lat_a) < 100.0
    ok_incr = p99(lat_i) < 100.0
    print("=" * 64)
    if ok_append and ok_incr:
        print(f"证伪条件 (ii) 不成立：append p99={p99(lat_a):.4f}ms、"
              f"增量 fold p99={p99(lat_i):.4f}ms 均远低于 100ms 直接操纵档。")
        print("带式核心形式在 10 万条目规模上守住物理契约。")
        rc = 0
    else:
        print("证伪条件 (ii) 成立：带式从核心形式降级为实现技术。")
        rc = 1
    gc.enable()
    sys.exit(rc)


if __name__ == "__main__":
    main()
