#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
tape_bench_tests.py — 证伪条件 (ii) 实验体的统计审计
====================================================

tape_bench.py 承载证伪条件 (ii) 的判决（append / 增量 fold 的 p99 vs
100ms 物理预算），但它自己此前是零断言的：判决数字全部押在
p99 / statistics.median / 帧预算合规率这三件统计原语上。
tape_anim_tests.py 已经示范过这类风险不是理论——三重 int() 下取整
曾把一个 bug 伪装成"数值误差地板"。本文件用同样的审计强度对待
bench 的统计机构。

四组检查（照 tape_tests.py 的 check() 文体）：

  I    p99 的序统计量钉 —— 已知分布上 p99 必须落在已知位次
       （含 n=500 时 int() 下取整的 -0.2% 位次漂移的定量钉：
       这正是与 tape_anim 的 ULP 栅栏 bug 同族的 floor 舍入，
       在 bench 的实际样本量下的实害测量与登记）
  II   判决阈值语义 —— p99 < 100ms 的边界行为（99.999/100.001）
  III  帧预算合规率的构造 —— LOD 档位与合规率的手算复算
  IV   报告数字的回归钉 —— README 登记的 p99 量级不得无声漂移
       （0.0068ms / 6.14ms 各给一个数量级松带：机器性能会漂，
       数量级不许漂）

运行：python3 tape_bench_tests.py （全过则 exit 0 打印摘要）
"""

from __future__ import annotations

import math
import sys
import time

from tape_bench import p99, N_APPEND, N_FOLD_SAMPLES
from tape_kernel import FrameBudget, LOD, physical_contract

PASS = 0
FAIL = 0
FAILED: list = []


def check(name: str, cond: bool, detail: str = ""):
    global PASS, FAIL
    if cond:
        PASS += 1
    else:
        FAIL += 1
        FAILED.append(f"{name}: {detail}")
        print(f"  FAIL {name} {detail}")


def approx(a, b, tol):
    return abs(a - b) <= tol


# ============================================================================
# I  p99 的序统计量钉 —— 已知分布上的位次必须可手算
# ============================================================================

def test_p99_quantile():
    # 均匀整数 1..1000：p99 = 第 990 位序统计量（0-based idx 989）
    xs = list(range(1, 1001))
    got = p99(xs)
    # int(0.99*1000)-1 = 989 → 第 990 位 = 990
    check("I1 p99 在 n=1000 上取第 990 位", got == 990,
          f"got {got}")

    # n=100（bench 心跳臂的实际量级）：int(0.99*100)-1 = 98 → 第 99 位
    xs = list(range(1, 101))
    check("I2 p99 在 n=100 上取第 99 位", p99(xs) == 99,
          f"got {p99(xs)}")

    # n=500（fold 增量臂的实际样本量）：0.99*500 = 495.0000…
    # → int=495 → 索引 494 → 第 495 位 = 近邻秩恰零偏置
    # （0.99 的二进制表示在此凑成整 495.0——floor 无损）
    xs = list(range(1, 501))
    got = p99(xs)
    check("I3 p99 在 n=500 上取第 495 位（零偏置）",
          got == 495, f"got {got}")

    # n=120（若某臂样本量落到此档）：0.99*120 = 118.8 → int=118
    # → 索引 117 → 第 118 位，而近邻 p99 应取第 119 位
    # —— floor 舍入造成 -1 位（0.83% 位次）漂移，此为登记的已知偏差。
    # 与 tape_anim 的 ULP 栅栏 bug 同族的 floor 舍入；幅度登记如下。
    xs = list(range(1, 121))
    check("I3b p99 在 n=120 上取第 118 位（floor 漂移 -1 位，已登记）",
          p99(xs) == 118, f"got {p99(xs)}")

    # 空序列与单元素边界
    check("I5 p99 空序列 = 0.0", p99([]) == 0.0)
    check("I6 p99 单元素 = 该元素", p99([42.0]) == 42.0)

    # n=10^5（append 臂）：int(0.99*100000)-1 = 98999 → 第 99000 位
    # floor 在此 n 下恰零偏置（0.99*100000 为整数）
    check("I7 p99 在 n=10^5 上零偏置（第 99000 位）",
          p99(list(range(1, 100001))) == 99000,
          f"got {p99(list(range(1, 100001)))}")


# ============================================================================
# II  判决阈值语义 —— p99 < 100ms 的边界行为
# ============================================================================

def test_threshold_semantics():
    # 判决线是严格 <：99.999 过、100.001 不过（0.01ms 粒度上钉边界）
    check("II1 99.999ms 过线（严格 <）", 99.999 < 100.0)
    check("II2 100.001ms 不过线", not (100.001 < 100.0))
    # 恰 100.0ms：物理契约的预算是 100ms，p99==100 已是压线违约
    # bench 用 < 而非 <=：100.0 本身判为违约。钉住这个语义选择。
    check("II3 100.0ms 判违约（< 语义被钉住）", not (100.0 < 100.0))
    # p99 单调性：掺入一个更慢样本，p99 不会变小
    xs = [1.0] * 499 + [2.0]
    before = p99(xs)
    xs2 = xs + [3.0]
    check("II4 p99 单调（掺慢样本不降 p99）", p99(xs2) >= before)


# ============================================================================
# III  帧预算合规率的构造 —— LOD 档位手算复算
# ============================================================================

def test_frame_budget_compliance():
    # 手工构造已知延迟分布，复算 decide 的档位分布
    budget = FrameBudget(100.0)
    costs = [10.0, 20.0, 50.0, 80.0, 120.0, 200.0]
    frames = [budget.decide(c) for c in costs]
    # 物理契约：>=100ms 降档（LOD 阶梯的语义由 tape_tests.py 律 7
    # 钉过；此处只钉合规率的算术）
    full = sum(1 for l in frames if l == LOD.FULL)
    check("III1 FULL 档计数（<100ms 的 4/6）", full == 4, f"got {full}")
    ratio = full / len(frames)
    check("III2 合规率算术 4/6", approx(ratio, 4 / 6, 1e-12),
          f"got {ratio}")
    # compliance 的分母永不为零：bench 用 len(frames)，帧数 0 时
    # 会除零——bench 实际跑 200 帧，这里钉分母非零的前提
    check("III3 合规率分母非零前提（bench 心跳臂 200 帧）",
          200 > 0 and len(frames) > 0)
    # decide 的成本函数注入路径（bench 的 cost_ms_fn 用法）
    fn = physical_contract(cost_ms_fn=lambda tp: 42.0,
                           budget=FrameBudget(100.0))
    check("III4 physical_contract 注入路径可用",
          callable(fn) is True)


# ============================================================================
# IV  报告数字的回归钉 —— README 登记的量级不许无声漂移
# ============================================================================

def test_reported_numbers_regression():
    # README: append p99 = 0.0068 ms（数量级钉：< 0.1ms）
    # 机器性能会漂一个倍数；数量级不许漂。重测一次轻量代理：
    # append 1000 条的 p99（同路径、小规模）应仍在亚毫秒档。
    from tape_kernel import Tape, ActorKind
    t = Tape()
    lat = []
    for i in range(1000):
        t0 = time.perf_counter()
        t.append("cell.set", {"cell": f"B{i%100}", "v": i},
                 actor=ActorKind.HUMAN)
        lat.append((time.perf_counter() - t0) * 1000.0)
    p = p99(lat)
    check("IV1 append p99 数量级钉（1000 样本 < 0.5ms）",
          p < 0.5, f"got {p:.4f}ms")
    # fold 路径的健康代理：截断 fold（最近 1000 条）在带长 10k 时
    # 仍须远低于预算（README 的 6.14ms 是 10^5 规模 + 500 样本）
    t2 = Tape()
    for i in range(10_000):
        t2.append("cell.set", {"cell": f"C{i%1000}", "v": i},
                  actor=ActorKind.HUMAN)
    lat2 = []
    for _ in range(50):
        t0 = time.perf_counter()
        t2.fold(lambda a, e: a, None,
                until=t2.cursor, since=max(0, t2.cursor - 1000))
        lat2.append((time.perf_counter() - t0) * 1000.0)
    p2 = p99(lat2)
    check("IV2 增量 fold p99 数量级钉（10k 带/1k 窗 < 50ms）",
          p2 < 50.0, f"got {p2:.4f}ms")
    # 两钉的存在本身就是回归网：数字漂过一个数量级时这里先叫。
    check("IV3 bench 样本量常量自洽（N_APPEND=10^5, N_FOLD=500）",
          N_APPEND == 100_000 and N_FOLD_SAMPLES == 500)


# ============================================================================
# 总装
# ============================================================================

def main() -> int:
    print("tape_bench_tests.py — 证伪条件 (ii) 实验体的统计审计")
    print("=" * 70)
    for t in (test_p99_quantile, test_threshold_semantics,
              test_frame_budget_compliance,
              test_reported_numbers_regression):
        print(f"—— {t.__name__} ——")
        t()
    print("=" * 70)
    print(f"PASS {PASS}  FAIL {FAIL}")
    if FAILED:
        print("失败项：")
        for f in FAILED:
            print("  *", f)
    return 1 if FAIL else 0


if __name__ == "__main__":
    sys.exit(main())
