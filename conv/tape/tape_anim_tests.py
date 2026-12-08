#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
tape_anim_tests.py — tape_anim.py 的机械验证
================================================

tape_kernel.py 有 37 项断言 + 1000 带模糊测试；本文件给
tape_anim.py（证伪条件 (i) 的实验体）同等强度的审计：
它的判决（"三桶全部被锚点插值覆盖"）押在五类数值机构上，
任何一环错一个帧，判决翻案。

七组检查（照 tape_tests.py 的 check() 文体）：

  I    插值原语闭式 oracle —— lerp / catmull 在手算值上的精确性
  II   真值函数的独立 oracle —— B 桶代入 ODE 残差须机器精度；
       C 桶 RK4 对收敛外推须小；A 桶端点
  III  C 桶真值对齐审计 —— truth(0) 必须等于系统初值 x0=1.0
       （对齐偏移会让所有 RMSE 虚高一个常量，把"地板"伪装成
       数值误差：这是本实验最可能的系统性骗局）
  IV   锚点结构律 —— 帧网格对齐、端点覆盖、锚点数公式
  V    RMSE 统计正确性 —— 已知误差序列的闭式 RMSE 复算
  VI   单调经济律 —— 锚点率翻倍，RMSE 非增；插值进正性域
  VII  判决回归 —— 预登记规则的机械执行与三桶结论的回归钉

运行：python3 tape_anim_tests.py （全过则 exit 0 打印摘要）
"""

from __future__ import annotations

import math
import sys

from tape_anim import (
    DT, FPS, N_FRAMES, PX_PER_METER,
    lerp, cuberp, project,
    semantics, rmse, bench_project, sweep,
    frame_entry_baseline, main as anim_main,
)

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


def approx(a: float, b: float, tol: float) -> bool:
    return abs(a - b) <= tol


# ============================================================================
# I  插值原语闭式 oracle —— 手算值就是标准
# ============================================================================

def test_interp_primitives():
    # lerp：中点、四分点、退化区间
    check("I1 lerp 中点",
          approx(lerp((0.0, 0.0), (1.0, 10.0), 0.5), 5.0, 1e-12))
    check("I2 lerp 四分点",
          approx(lerp((0.0, 0.0), (1.0, 10.0), 0.25), 2.5, 1e-12))
    check("I3 lerp 端点",
          approx(lerp((0.0, 0.0), (1.0, 10.0), 1.0), 10.0, 1e-12))
    check("I4 lerp 退化区间取首值",
          lerp((2.0, 7.0), (2.0, 9.0), 2.0) == 7.0)

    # Catmull-Rom 在等距节点上有标准手算形：节点处精确返回节点值
    p = [(0.0, 0.0), (1.0, 1.0), (2.0, 8.0), (3.0, 27.0)]
    for node_t, node_v in p[1:3]:          # b 与 c 两个内节点
        got = cuberp(*p[:4] if False else (p[0], p[1], p[2], p[3]), node_t) \
            if False else cuberp(p[0], p[1], p[2], p[3], node_t)
        # Catmull-Rom 是插值样条：节点处复原节点值
        check(f"I5 catmull 节点复原 t={node_t}",
              approx(got, node_v, 1e-9),
              f"got {got:.6f} want {node_v}")

    # catmull 中点（等距、自然延拓下）—— 手算：t=1.5 处
    # p0=0,p1=1,p2=8,p3=27 的 C-R 公式给 (p1+p2)/2 + (p2-p0)/4 - (p3-p1)/4
    # = 4.5 + 2 - 6.5 = 0.0？不对，直接算多项式：
    u = 0.5
    p0, p1, p2, p3 = 0.0, 1.0, 8.0, 27.0
    want = (p1 + 0.5 * u * (p2 - p0)
            + u * u * (0.5 * (2 * p0 - 5 * p1 + 4 * p2 - p3))
            + u * u * u * (0.5 * (-p0 + 3 * p1 - 3 * p2 + p3)))
    got = cuberp((0.0, p0), (1.0, p1), (2.0, p2), (3.0, p3), 1.5)
    check("I6 catmull 中点手算",
          approx(got, want, 1e-12), f"got {got} want {want}")

    # project 的钳位与取段
    anchors = [(0.0, 1.0), (1.0, 2.0), (2.0, 4.0)]
    check("I7 project 前钳位", project(anchors, -0.5, "lerp") == 1.0)
    check("I8 project 后钳位", project(anchors, 9.0, "lerp") == 4.0)
    check("I9 project 跨段取值",
          approx(project(anchors, 1.5, "lerp"), 3.0, 1e-12))
    check("I10 project 空带", project([], 1.0, "lerp") == 0.0)

    # catmull 模式下的边界（段不足时首尾复用）不崩且复原端点
    check("I11 project catmull 端点",
          approx(project(anchors, 0.0, "catmull"), 1.0, 1e-9))
    check("I12 project catmull 另一端",
          approx(project(anchors, 2.0, "catmull"), 4.0, 1e-9))


# ============================================================================
# II  真值函数的独立 oracle —— 不信实现，只信物理
# ============================================================================

def test_truth_oracles():
    S = semantics()
    k, c = 120.0, 22.0

    # A：线性真值的两端与斜率
    A = S["A 线性补间"]["truth"]
    check("II1 A 端点 t=0", approx(A(0.0), 0.2, 1e-12))
    check("II2 A 端点 t=2", approx(A(2.0), 1.8, 1e-12))
    slope = (A(1.1) - A(1.0)) / 0.1
    check("II3 A 斜率恒定 0.8 m/s", approx(slope, 0.8, 1e-9),
          f"slope={slope}")

    # B：解析解代入 ODE：x'' + k x + c x' == 0，残差须机器精度量级
    B = S["B 弹簧阻尼（解析）"]["truth"]
    def num_d2(f, t, h=1e-5):
        return (f(t + h) - 2 * f(t) + f(t - h)) / (h * h)
    def num_d1(f, t, h=1e-5):
        return (f(t + h) - f(t - h)) / (2 * h)
    worst = 0.0
    for i in range(21):
        t = i * 0.1
        res = abs(num_d2(B, t) + k * B(t) + c * num_d1(B, t))
        worst = max(worst, res)
    check("II4 B 解析解满足 ODE（残差<1e-5，含数值微分噪声）",
          worst < 1e-5, f"worst residual={worst:.2e}")
    check("II5 B 初值 x0=1", approx(B(0.0), 1.0, 1e-12))
    check("II6 B 初速 v0=0", approx(num_d1(B, 0.0), 0.0, 1e-6))
    check("II7 B 单调衰减（过阻尼无过冲）",
          all(B((i + 1) * 0.02) <= B(i * 0.02) + 1e-12 for i in range(99)))

    # C：RK4 收敛外推 —— 同一终点、三种步长，误差须四阶缩
    # 外推 oracle：x(0.5) 用 DT/2 与 DT/4 两档 RK4 算出，其差须小
    def rk4_c(dt, n):
        def f(s):
            x, vx, y, vy = s
            return [vx, -k * (x - y), vy, -k * (y - x) - 6.0 * vy]
        s = [1.0, 0.0, 0.8, 0.0]
        for _ in range(n):
            k1 = f(s)
            k2 = f([s[i] + dt / 2 * k1[i] for i in range(4)])
            k3 = f([s[i] + dt / 2 * k2[i] for i in range(4)])
            k4 = f([s[i] + dt * k3[i] for i in range(4)])
            s = [s[i] + dt / 6 * (k1[i] + 2 * k2[i] + 2 * k3[i] + k4[i])
                 for i in range(4)]
        return s[0]
    n_half = int(0.5 / (DT / 2))
    n_quart = int(0.5 / (DT / 4))
    diff = abs(rk4_c(DT / 2, n_half) - rk4_c(DT / 4, n_quart))
    check("II8 C RK4 步长减半收敛（档差<1e-6）",
          diff < 1e-6, f"diff={diff:.2e}")
    # 能量/耦合守恒律：耦合双弹簧总能量须衰减（阻尼只在 y 轴）
    # E = ½k(x−y)² + ½vx² + ½vy² + （y 无回家弹簧）
    C = S["C 耦合双弹簧（RK4）"]["truth"]
    check("II9 C 范围有界且正", all(0.0 < C(i * DT) < 1.001 for i in range(120)))


# ============================================================================
# III C 桶真值对齐审计 —— 本实验最可能的系统性骗局
# ============================================================================

def test_C_alignment():
    S = semantics()
    C = S["C 耦合双弹簧（RK4）"]["truth"]
    # 系统初值 x0 = 1.0。真值函数在 t=0 处必须返回它。
    # （tape_anim.coupled() 从 t=DT 起采样、不含 t=0 样本时，
    #  truth(0) 取的是 coupled_truth[0] —— 即 t=DT 处的值，
    #  全部 RMSE 会被抬高一个近似常量的偏移，且这个偏移会
    #  伪装成"数值误差地板"。）
    check("III1 C truth(0) == 初值 x0=1.0",
          approx(C(0.0), 1.0, 1e-9), f"truth(0)={C(0.0):.6f}")
    # 与 RK4 独立实现直接对一格：truth(DT) vs 手工 RK4 一步
    k = 120.0
    def f(s):
        x, vx, y, vy = s
        return [vx, -k * (x - y), vy, -k * (y - x) - 6.0 * vy]
    s = [1.0, 0.0, 0.8, 0.0]
    k1 = f(s)
    k2 = f([s[i] + DT / 2 * k1[i] for i in range(4)])
    k3 = f([s[i] + DT / 2 * k2[i] for i in range(4)])
    k4 = f([s[i] + DT * k3[i] for i in range(4)])
    one_step = [s[i] + DT / 6 * (k1[i] + 2 * k2[i] + 2 * k3[i] + k4[i])
                for i in range(4)][0]
    check("III2 C truth(DT) == 手工 RK4 一步",
          approx(C(DT), one_step, 1e-12), f"truth(DT)={C(DT):.9f} 手算={one_step:.9f}")


# ============================================================================
# IV  锚点结构律 —— sweep 造出的锚点必须真的长成"锚点"
# ============================================================================

def test_anchor_structure():
    S = semantics()
    fn = S["A 线性补间"]["truth"]
    rows = sweep("A 线性补间", fn, [10], ["lerp"])
    r = rows[0]
    # n = int(rate*2)+1 = 21；重钉端点后仍 21
    check("IV1 锚点数公式 int(rate*T)+1", r["锚点数"] == 21,
          f"got {r['锚点数']}")
    # 端点覆盖：t=0 与 t=2 都在锚点集里（重建复算）
    n = int(10 * 2.0) + 1
    anchors = [(min(i / 10, 2.0), fn(min(i / 10, 2.0))) for i in range(n)]
    anchors[-1] = (2.0, fn(2.0))
    check("IV2 锚点网格首端 t=0", approx(anchors[0][0], 0.0, 1e-12))
    check("IV3 锚点网格末端 t=2", approx(anchors[-1][0], 2.0, 1e-12))
    check("IV4 锚点单调递增",
          all(anchors[i][0] < anchors[i + 1][0] for i in range(len(anchors) - 1)))
    check("IV5 锚点值取自真值函数",
          all(approx(v, fn(t), 1e-12) for t, v in anchors))


# ============================================================================
# V  RMSE 统计正确性 —— 用已知误差序列闭式复算
# ============================================================================

def test_rmse_statistics():
    # V1 闭式（含 project 的后钳位语义：t>末锚点后钳在末锚点值）：
    # 区间 [0,1] 内 lerp 恒等 0 误差；t∈[1, 1.983] 钳位返回 1，误差 |1−t|
    fn = lambda t: t
    anchors = [(0.0, 0.0), (1.0, 1.0)]
    errs = []
    for i in range(N_FRAMES):
        t = i * DT
        interp = t if t <= 1.0 else 1.0     # 钳位行为
        errs.append((interp - t) ** 2)
    want1 = math.sqrt(sum(errs) / len(errs))
    got = rmse(fn, anchors, "lerp")
    check("V1 rmse 闭式复算（含钳位段）", approx(got, want1, 1e-12),
          f"got {got:.9f} want {want1:.9f}")

    # V2 非退化闭式：真值 t²，锚点 [(0,0),(1,1),(2,4)]，帧只到 119/60
    # [0,1]: 插值=t；[1,1.983]: 段 (1,1)→(2,4) 斜率 3，插值=3t−2
    fn2 = lambda t: t * t
    anchors2 = [(0.0, 0.0), (1.0, 1.0), (2.0, 4.0)]
    errs2 = []
    for i in range(N_FRAMES):
        t = i * DT
        if t <= 1.0:
            approx_v = t
        else:
            approx_v = 3.0 * t - 2.0
        errs2.append((approx_v - t * t) ** 2)
    want2 = math.sqrt(sum(errs2) / len(errs2))
    got2 = rmse(fn2, anchors2, "lerp")
    check("V2 rmse 闭式复算（t² 例子，含钳位段）", approx(got2, want2, 1e-12),
          f"got {got2:.9f} want {want2:.9f}")

    # 采样数恰为 N_FRAMES、步长恰为 DT（防帧网格漂移）
    check("V3 帧网格常量自洽", approx(DT * N_FRAMES, 2.0, 1e-9))


# ============================================================================
# VI 单调经济律 —— 锚点率翻倍，RMSE 不得上升（同插值模式）
# ============================================================================

def test_monotone_economy():
    S = semantics()
    for name in S:
        rows = sweep(name, S[name]["truth"], [2, 5, 10, 20, 30, 60], ["lerp"])
        vals = [r["RMSE_px"] for r in rows]
        viol = [(vals[i], vals[i + 1]) for i in range(len(vals) - 1)
                if vals[i + 1] > vals[i] + 1e-6]
        check(f"VI {name} lerp RMSE 随锚点率非增", not viol,
              f"violations {viol}")
    # 投影成本为正且有限（防 NaN/inf 进表）
    rows = sweep("A 线性补间", S["A 线性补间"]["truth"], [10], ["lerp", "catmull"])
    for r in rows:
        v = r["投影μs"]
        ok = isinstance(v, float) and math.isfinite(v) and v > 0
        check(f"VI 投影成本有限为正 ({r['插值']}@10Hz)", ok, f"got {v}")


# ============================================================================
# VII 判决回归 —— 预登记规则的机械执行钉在这里
# ============================================================================

def test_verdict_regression():
    S = semantics()
    rows = []
    for name, spec in S.items():
        rows += sweep(name, spec["truth"], [2, 5, 10, 20, 30, 60], ["lerp", "catmull"])
    rows.append(frame_entry_baseline(S["C 耦合双弹簧（RK4）"]["truth"]))
    base = frame_entry_baseline(S["C 耦合双弹簧（RK4）"]["truth"])
    check("VII1 对照臂 120 条目每帧入带", base["锚点数"] == N_FRAMES)
    check("VII2 对照臂 RMSE=0（真值即锚点）", approx(base["RMSE_px"], 0.0, 1e-9))

    # 三桶判决的回归钉（预登记规则：RMSE≤1px 的最低锚点方案存在）
    for name in S:
        sub = [r for r in rows if r["语义"] == name]
        ok = [r for r in sub if r["RMSE_px"] <= 1.0]
        best = min(ok, key=lambda r: r["锚点数"]) if ok else None
        check(f"VII3 {name} 存在 RMSE≤1px 方案（判决回归）",
              best is not None,
              "no scheme under 1px — 判决翻案，需重写结论" if not ok else "")
        if best:
            # 判决的具体形状也钉住（±10% 松动带，防无声漂移）
            expected = {"A 线性补间": (2, 5), "B 弹簧阻尼（解析）": (5, 11),
                        "C 耦合双弹簧（RK4）": (5, 11)}[name]
            check(f"VII4 {name} 最低方案锚点数稳定（±10%）",
                  abs(best["锚点数"] - expected[1]) <= expected[1] * 0.1 + 1,
                  f"got {best['锚点数']} want ~{expected[1]}")
            # RMSE 数值钉：突变探针证明锚点数钉对"值错量没翻案"的
            # 变异是盲的（int() 索引 bug 注回后锚点数不动、原 45 项
            # 全过）。锚点数管"判决的形状"，RMSE 钉管"判决的血肉"。
            rmse_pins = {"A 线性补间": (0.0, 1e-9),
                         "B 弹簧阻尼（解析）": (0.511, 0.05),
                         "C 耦合双弹簧（RK4）": (0.963, 0.05)}[name]
            check(f"VII5 {name} 判决方案 RMSE 数值钉",
                  abs(best["RMSE_px"] - rmse_pins[0]) <= rmse_pins[1],
                  f"got {best['RMSE_px']:.4f} want {rmse_pins[0]}±{rmse_pins[1]}")
            # 60Hz 全模式精确复原钉：锚点即帧网格时插值必须精确——
            # 这就是曾被 0.126px 假地板掩盖、又被归因为 RK4 截断误差
            # 的性质。修复后它应当永久成立，此处永久站岗。
            exact = [r for r in sub if r["锚点Hz"] == 60]
            check(f"VII6 {name} 60Hz 臂精确复原（<1e-6px）",
                  all(r["RMSE_px"] < 1e-6 for r in exact),
                  f"got {[r['RMSE_px'] for r in exact]}")


# ============================================================================
# 总装
# ============================================================================

def main() -> int:
    print("tape_anim_tests.py — 证伪条件 (i) 实验体的机械验证")
    print("=" * 70)
    for t in (test_interp_primitives, test_truth_oracles,
              test_C_alignment, test_anchor_structure,
              test_rmse_statistics, test_monotone_economy,
              test_verdict_regression):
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
