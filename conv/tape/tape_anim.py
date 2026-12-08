#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
tape_anim.py — 证伪条件 (i) 的第一个专项实验
=============================================

报告《带式范式》§6 登记的证伪条件 (i)：
  "存在无法以带加锚点插值表达的 GUI 语义"——最可能藏身处是
  高频连续动画与物理仿真：它们是投影钟的插值问题还是需要真状态？

本实验把这个问题钉在可测的地上：

  A. 线性可插值语义（位置补间）
  B. 非线性可插值语义（弹簧-阻尼二阶系统，解析解可算）
  C. 状态耦合语义（耦合双弹簧：x 的恢复力依赖 y 的位置，
     无单轴解析解——数值积分的典型场景）

三个测量轴，每个语义一桶：
  1) 保真轴：锚点插值 vs 解析真值的 RMSE（误差按帧采样）
  2) 条目经济轴：为达到目标 RMSE，需要入带多少锚点条目
     （带式的主张：高频动画不该刷爆带；对照是每帧入带）
  3) 成本轴：投影端插值的每帧计算成本 vs 每帧入带+全折的成本

判决规则（预先登记，防事后合理化）：
  - 若 B 桶（非线性单轴）在 ≥10Hz 锚点下 RMSE ≤ 1px 且条目数
    ≤ 每 100ms 一个锚点：非线性不构成证伪——锚点插值可覆盖。
  - 若 C 桶需要每帧入带才能维持 RMSE ≤ 1px：状态耦合语义
    构成"需要真状态"的证据，条件 (i) 的第一块真实领土。
  - A 桶是对照下界（必然可插值）。

纯 stdlib，无依赖。运行：python3 tape_anim.py
"""

from __future__ import annotations

import math
import statistics
import time
from typing import Callable, Dict, List, Tuple

# ----------------------------------------------------------------------------
# §1 三个被测语义（都在 60fps × 2s = 120 帧上展开）
# ----------------------------------------------------------------------------

FPS = 60.0
DT = 1.0 / FPS
N_FRAMES = 120          # 2 秒
PX_PER_METER = 100.0    # "米"到像素的演示换算


def semantics() -> Dict[str, Dict]:
    """返回三个被测语义。每个含：真值函数 truth(t)（模拟解析/数值真状态）。

    A. 位置补间：x(t) = x0 + (x1-x0) * t/T        ——线性，插值的教科书场景
    B. 弹簧-阻尼（单轴解析解）：临界阻尼附近的二阶系统
       x'' = -k x - c x'  的解析解（过阻尼情形，无振荡）
    C. 耦合双弹簧：x'' = -k(x - y) , y'' = -k(y - x) - c y'
       两轴互为恢复力来源——真值用 RK4 数值积分出（这就是"真状态"的
       立场：无单轴闭合解，物理仿真处在这个桶里）
    """
    T = 2.0
    k, c = 120.0, 22.0  # 过阻尼（c² > 4k），无振荡、有非线性曲率

    # B 的解析解（初值 x0=1m, v0=0；标准过阻尼公式）
    def spring_damped(t: float) -> float:
        r1 = (-c + math.sqrt(c * c - 4 * k)) / 2
        r2 = (-c - math.sqrt(c * c - 4 * k)) / 2
        x0, v0 = 1.0, 0.0
        A = (v0 - r2 * x0) / (r1 - r2)
        B = (r1 * x0 - v0) / (r1 - r2)
        return A * math.exp(r1 * t) + B * math.exp(r2 * t)

    # C 的 RK4 数值积分（耦合双弹簧）
    def coupled(t_end: float) -> List[float]:
        def f(s):
            x, vx, y, vy = s
            return [vx, -k * (x - y), vy, -k * (y - x) - 6.0 * vy]
        s = [1.0, 0.0, 0.8, 0.0]
        out, tt = [], 0.0
        out.append(s[0])   # t=0 首样本：真值网格须含初值（tape_anim_tests III 组钉住）
        n = int(t_end / DT)
        for _ in range(n):
            k1 = f(s)
            k2 = f([s[i] + DT / 2 * k1[i] for i in range(4)])
            k3 = f([s[i] + DT / 2 * k2[i] for i in range(4)])
            k4 = f([s[i] + DT * k3[i] for i in range(4)])
            s = [s[i] + DT / 6 * (k1[i] + 2 * k2[i] + 2 * k3[i] + k4[i]) for i in range(4)]
            tt += DT
            out.append(s[0])   # 只跟踪 x
        return out

    coupled_truth = coupled(T)

    return {
        "A 线性补间": {
            "truth": lambda t: 0.2 + 1.6 * t / T,               # 0.2m→1.8m
        },
        "B 弹簧阻尼（解析）": {
            "truth": spring_damped,
        },
        "C 耦合双弹簧（RK4）": {
            # round() 而非 int()：i/rate 与 i*DT 两种网格算术在浮点下
            # 会差 1 ULP（31/60 vs 31*DT），下取整在网格点上会取到错一格
            # 的样本——三处 int() 的合谋正是 60Hz "地板"的来源（ULP 栅栏 bug）
            "truth": lambda t: coupled_truth[
                min(round(t / DT), len(coupled_truth) - 1)],
        },
    }


# ----------------------------------------------------------------------------
# §2 带式投影：锚点条目 + 插值显现
# ----------------------------------------------------------------------------

Anchor = Tuple[float, float]   # (t, value)：锚点条目（t=入带时刻，秒）


def lerp(a: Anchor, b: Anchor, t: float) -> float:
    """线性插值：带式投影的最简形式。"""
    (t0, v0), (t1, v1) = a, b
    if t1 == t0:
        return v0
    return v0 + (v1 - v0) * (t - t0) / (t1 - t0)


def cuberp(a: Anchor, b: Anchor, c: Anchor, d: Anchor, t: float) -> float:
    """Catmull-Rom 样条：带式投影的"够用"形式（平滑非线性）。"""
    # 归一到 [0,1] between b..c
    u = (t - b[0]) / (c[0] - b[0]) if c[0] != b[0] else 0.0
    p0, p1, p2, p3 = a[1], b[1], c[1], d[1]
    return (
        p1 + 0.5 * u * (p2 - p0)
        + u * u * (0.5 * (2 * p0 - 5 * p1 + 4 * p2 - p3))
        + u * u * u * (0.5 * (-p0 + 3 * p1 - 3 * p2 + p3))
    )


def project(anchors: List[Anchor], t: float, mode: str) -> float:
    """投影：带（锚点序列）+ 投影钟 t → 显现值。端点外钳位。"""
    if not anchors:
        return 0.0
    if t <= anchors[0][0]:
        return anchors[0][1]
    if t >= anchors[-1][0]:
        return anchors[-1][1]
    for i in range(len(anchors) - 1):
        if anchors[i][0] <= t <= anchors[i + 1][0]:
            if mode == "lerp":
                return lerp(anchors[i], anchors[i + 1], t)
            # Catmull-Rom：取邻域四点
            a = anchors[i - 1] if i > 0 else anchors[0]
            d = anchors[i + 2] if i + 2 < len(anchors) else anchors[-1]
            return cuberp(a, anchors[i], anchors[i + 1], d, t)
    return anchors[-1][1]


# ----------------------------------------------------------------------------
# §3 三个测量轴
# ----------------------------------------------------------------------------

def rmse(fn: Callable[[float], float], anchors: List[Anchor], mode: str) -> float:
    """轴1 保真：按帧采样（120 帧）插值 vs 真值的 RMSE（米）。"""
    errs = []
    for i in range(N_FRAMES):
        t = i * DT
        errs.append((project(anchors, t, mode) - fn(t)) ** 2)
    return math.sqrt(statistics.fmean(errs))


def bench_project(anchors: List[Anchor], mode: str) -> float:
    """轴3 成本：一次投影调用的平均耗时（μs，120帧×多轮）。"""
    best = math.inf
    for _ in range(5):
        t0 = time.perf_counter()
        for i in range(N_FRAMES):
            project(anchors, i * DT, mode)
        best = min(best, (time.perf_counter() - t0) / N_FRAMES)
    return best * 1e6


def sweep(name: str, fn: Callable[[float], float],
          rates: List[float], modes: List[str]) -> List[dict]:
    """对一个语义扫锚点率 × 插值模式，返回全部行。"""
    rows = []
    for rate in rates:
        n = int(rate * 2.0) + 1           # 2 秒窗口内锚点数
        anchors: List[Anchor] = [(i / rate, fn(i / rate)) for i in range(n)]
        anchors = [(min(t, 2.0), v) for t, v in anchors]
        anchors[-1] = (2.0, fn(2.0))
        for mode in modes:
            e = rmse(fn, anchors, mode)
            cost = bench_project(anchors, mode)
            rows.append({
                "语义": name, "锚点Hz": rate, "插值": mode,
                "锚点数": len(anchors), "RMSE_px": e * PX_PER_METER,
                "投影μs": cost,
            })
    return rows


# ----------------------------------------------------------------------------
# §4 对照：每帧入带（"真状态每帧都进带"的朴素带式立场）
# ----------------------------------------------------------------------------

def frame_entry_baseline(fn: Callable[[float], float]) -> dict:
    """对照臂：120 帧每帧入带（锚点率 = 帧率），插值退化为取值。"""
    anchors = [(i * DT, fn(i * DT)) for i in range(N_FRAMES)]
    return {
        "语义": "对照：每帧入带", "锚点Hz": FPS, "插值": "identity",
        "锚点数": N_FRAMES, "RMSE_px": 0.0,
        "投影μs": bench_project(anchors, "lerp"),
    }


# ----------------------------------------------------------------------------
# §5 主实验
# ----------------------------------------------------------------------------

def main() -> None:
    rates = [2, 5, 10, 20, 30, 60]        # 锚点率扫频
    modes = ["lerp", "catmull"]
    rows: List[dict] = []
    for name, spec in semantics().items():
        rows += sweep(name, spec["truth"], rates, modes)
    # 对照臂（C 桶的"真状态"朴素立场）
    rows.append(frame_entry_baseline(semantics()["C 耦合双弹簧（RK4）"]["truth"]))

    # ---- 打表 ----
    hdr = f"{'语义':<22}{'锚点Hz':>7}{'插值':>9}{'锚点数':>7}{'RMSE_px':>10}{'投影μs':>9}"
    print("=" * 76)
    print("证伪条件 (i) 专项实验：锚点插值 vs 真状态（60fps × 2s，帧采样）")
    print("=" * 76)
    print(hdr)
    print("-" * 76)
    for r in rows:
        print(f"{r['语义']:<22}{r['锚点Hz']:>7}{r['插值']:>9}"
              f"{r['锚点数']:>7}{r['RMSE_px']:>10.3f}{r['投影μs']:>9.2f}")
    print()

    # ---- 预登记判决 ----
    print("预登记判决（对照规则）：")
    for name in ["A 线性补间", "B 弹簧阻尼（解析）", "C 耦合双弹簧（RK4）"]:
        sub = [r for r in rows if r["语义"] == name]
        # 最低锚点率下 RMSE≤1px 的最省方案
        ok = [r for r in sub if r["RMSE_px"] <= 1.0]
        if ok:
            best = min(ok, key=lambda r: r["锚点数"])
            print(f"  {name}: RMSE≤1px 最低方案 = {best['锚点Hz']}Hz/"
                  f"{best['插值']}（{best['锚点数']} 锚点，"
                  f"RMSE {best['RMSE_px']:.3f}px）——插值可覆盖")
        else:
            need60 = [r for r in sub if r["锚点Hz"] == 60]
            m = min(r["RMSE_px"] for r in need60) if need60 else math.inf
            print(f"  {name}: 全档 RMSE>1px（60Hz 最优 {m:.3f}px）"
                  f"——需要每帧真状态，证伪证据")

    print()
    print("读法：A 是下界对照；B 检验非线性单轴；C 检验状态耦合。")
    print("（C 的每帧入带对照行=朴素真状态立场的条目成本。）")


if __name__ == "__main__":
    main()
