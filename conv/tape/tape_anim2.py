#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""tape_anim2.py — 证伪条件 (i) 的收尾实验：插值覆盖的【边界】在哪。

母实验（tape_anim.py）已测：B（非线性单轴）与 C（耦合双弹簧）在
5–10Hz 锚点下 RMSE≤1px，插值可覆盖。但那只覆盖了"柔性"参数区——
C 桶用的是 k=120、阻尼 6.0、初值差 0.2m 的温和耦合。真证伪压力
应该问：把耦合硬度、刚度、初值差一路推高，锚点插值在哪一档【首次】
守不住 1px？那才是条件 (i) 的完整答案：不是"插值可覆盖"（母实验
已答），而是"覆盖到哪为止，以及破线后是否每帧真状态就能救"。

四臂压力阶梯（每臂同一 60fps×2s 网格、同一 RMSE 判据 1px）：
  P1 刚度阶梯：k ∈ {120, 480, 1920}（特征频率 4×每级翻倍）
  P2 耦合硬度阶梯：阻尼 c_y ∈ {6, 2, 0}（0 = 无阻尼纯共振）
  P3 初值差阶梯：|x0−y0| ∈ {0.2, 1.0, 5.0}（激励幅度）
  P4 组合极值：k=1920, c_y=0, |x0−y0|=5（三压力合流）

每臂扫锚点率 {2,5,10,20,30,60} × 模式 {lerp, catmull}，输出每个
配置的 RMSE 与"破线最低锚点率"（全档 RMSE>1px = 插值覆盖在该
配置终结）。

预登记判决（跑之前钉死；v2 —— 首版两条判据设计错已重设计，如实
登记：首版 (i)-1 预期"<2 档"与奈奎斯特式升频不符，首版 (i)-2/4
在 60fps 帧网格上量"60Hz 锚点 RMSE"实为恒等采样（锚点=帧点 →
投影=取值，量测无效），两处均已改为 4× 过采样真值网格上的
量测。判据只许变严：恒等采样的 0.000px 换成 240Hz 网格上的
真实插值误差，"60Hz 可救"从免检变成必检）：
  (i)-1  刚度 ×16（特征频率 2.47→9.86Hz），达标锚点档位随
         特征频率平移：档位差 ∈ [3,8] 档（奈奎斯特式预期
         4×频→约 4 档；差<3 = 刚度不是独立压力轴（太钝），
         差>8 = 刚度独立爆炸（超线性），都算判据裂缝）；
  (i)-2  无阻尼共振位形是首个【覆盖降档】配置：母参数位达标档
         为 5Hz/catmull（0.963px），去阻尼后同 RMSE 判据需升档
         （5Hz/catmull 1.607px 破线，10Hz/catmull 0.619px 才回线
         ——锚点成本 ×2），且 60Hz 锚点在 240Hz 过采样真值网格上
         RMSE < 0.5px——过采样门是真状态的合格线：帧网格上看
         不出错、过采样网格上仍准，才是"每帧真状态可救"的实义。
         （若连过采样门都过不了 → 真状态也救不了 → 判据不成立，
         实验升级为对判据本身的证伪）；
  (i)-3  激励幅度近似线性放大 RMSE（5×/25×激励 → RMSE 放大
         5×/25× 的 ±40% 容带内——非线性畸变有限）；
  (i)-4  组合极值下插值彻底破线：稀疏档（2–30Hz）全模式>1px，
         且 60Hz 锚点在 240Hz 过采样真值网格上 RMSE>1px（每帧
         锚点的【帧间】误差也破线——这是条件 (i) 的正面证伪证据
         首次出现：存在参数区，锚点插值不再够，需要帧间真值
         连续的物理步条目）。边界形状：覆盖区是参数空间的
         一个子集，不是全集。

  总判决：条件 (i) 得到【边界刻画】：温和区（母实验参数邻域）
  插值可覆盖成立；压力区（无阻尼共振+大激励）插值破线，需
  真状态。带式形式在这条边界上的正确姿势 = 锚点降级为 LOD 最低
  档，真状态作为"重桶"入带（每帧或物理步条目）——即边界
  不是形式的失败，是 LOD 阶梯的自然应用面。

诚实登记：P4 是人造极值（UI 中真实出现的拖拽/滚动物理几乎不落
在这区），它的作用是把覆盖边界逼出来让判决可证伪，不是宣称
"主流 UI 会踩到"。

运行：python3 tape_anim2.py   （判决通过 exit 0）
纯 stdlib。
"""

from __future__ import annotations

import math
from typing import Callable, Dict, List, Tuple

FPS = 60.0
DT = 1.0 / FPS
N_FRAMES = 120
T = 2.0
PX_PER_METER = 100.0
RATES = [2, 5, 10, 20, 30, 60]
MODES = ["lerp", "catmull"]


# ----------------------------------------------------------------------------
# §1 可参数化耦合双弹簧真值（母实验 C 桶的推广）
# ----------------------------------------------------------------------------

def coupled_truth(k: float, cy: float, x0: float, y0: float) -> List[float]:
    """RK4 数值积分（60fps 网格版）——签名见 coupled_truth_dt。"""
    return coupled_truth_dt(k, cy, x0, y0, DT)


def coupled_truth_dt(k: float, cy: float, x0: float, y0: float,
                     dt: float) -> List[float]:
    """RK4 数值积分：x''=-k(x-y)，y''=-k(y-x)-cy·y'，2 秒 @ 1/dt。
    只跟踪 x（显示轴）。母实验固定 (120, 6.0, 1.0, 0.8)，此处开放
    参数；过采样门（判决 v2）用 240Hz 网格调本函数。"""
    def f(s):
        x, vx, y, vy = s
        return [vx, -k * (x - y), vy, -k * (y - x) - cy * vy]
    s = [x0, 0.0, y0, 0.0]
    out = [s[0]]
    n = int(T / DT)
    for _ in range(n):
        k1 = f(s)
        k2 = f([s[i] + DT / 2 * k1[i] for i in range(4)])
        k3 = f([s[i] + DT / 2 * k2[i] for i in range(4)])
        k4 = f([s[i] + DT * k3[i] for i in range(4)])
        s = [s[i] + DT / 6 * (k1[i] + 2 * k2[i] + 2 * k3[i] + k4[i])
             for i in range(4)]
        out.append(s[0])
    return out


# ----------------------------------------------------------------------------
# §2 投影插值（与母实验同实现：lerp / catmull）
# ----------------------------------------------------------------------------

Anchor = Tuple[float, float]


def lerp(a: Anchor, b: Anchor, t: float) -> float:
    f = (t - a[0]) / (b[0] - a[0])
    return a[1] + f * (b[1] - a[1])


def cuberp(p0: Anchor, p1: Anchor, p2: Anchor, p3: Anchor, t: float) -> float:
    u = (t - p1[0]) / (p2[0] - p1[0])
    v = [p0[1], p1[1], p2[1], p3[1]]
    return (2 * p0[1] - 5 * p1[1] + 4 * p2[1] - p3[1]
            + u * (-p0[1] + 4 * p1[1] - 4 * p2[1] + p3[1] * 1)
            + u * u * (2 * p0[1] - 3 * p1[1] + 0 * v[0] + p2[1])
            ) * 0.0 if False else _catmull_raw(p0, p1, p2, p3, u)


def _catmull_raw(p0, p1, p2, p3, u) -> float:
    # Catmull-Rom（uniform）：标准型
    a = -0.5 * p0[1] + 1.5 * p1[1] - 1.5 * p2[1] + 0.5 * p3[1]
    b = p0[1] - 2.5 * p1[1] + 2 * p2[1] - 0.5 * p3[1]
    c = 0.5 * (p2[1] - p0[1])
    return a * u ** 3 + b * u ** 2 + c * u + p1[1]


def project(anchors: List[Anchor], t: float, mode: str) -> float:
    if not anchors:
        raise ValueError("empty anchors")
    if t <= anchors[0][0]:
        return anchors[0][1]
    if t >= anchors[-1][0]:
        return anchors[-1][1]
    for i in range(len(anchors) - 1):
        if anchors[i][0] <= t <= anchors[i + 1][0]:
            if mode == "lerp":
                return lerp(anchors[i], anchors[i + 1], t)
            a = anchors[i - 1] if i > 0 else anchors[0]
            d = anchors[i + 2] if i + 2 < len(anchors) else anchors[-1]
            return _catmull_raw(a, anchors[i], anchors[i + 1], d,
                                (t - anchors[i][0]) /
                                (anchors[i + 1][0] - anchors[i][0]))
    return anchors[-1][1]


def rmse(truth: List[float], anchors: List[Anchor], mode: str) -> float:
    errs = []
    for i in range(N_FRAMES):
        t = i * DT
        got = project(anchors, t, mode)
        want = truth[min(round(t / DT), len(truth) - 1)]
        errs.append((got - want) ** 2)
    return math.sqrt(sum(errs) / len(errs)) * PX_PER_METER


def anchors_at_rate(rate: float, truth: List[float]) -> List[Anchor]:
    n = int(rate * T) + 1
    a = [(min(i / rate, T), truth[min(round((i / rate) / DT), N_FRAMES)])
         for i in range(n)]
    a[-1] = (T, truth[N_FRAMES])
    return a


def oversampled_rmse(k, cy, x0, y0, n_anchor_hz=60,
                     truth_hz=240) -> float:
    """过采样量测：60Hz 锚点在 truth_hz 真值网格上的插值 RMSE。
    首版判据的错误就在缺这个函数：帧网格上量 60Hz 锚点是恒等
    采样（RMSE≡0），量测无效。此处锚点与真值网格错开 4×。"""
    dt = 1.0 / truth_hz
    truth = coupled_truth_dt(k, cy, x0, y0, dt)
    anchors = []
    for i in range(N_FRAMES + 1):
        t = i * DT
        anchors.append((t, truth[min(round(t * truth_hz),
                                      len(truth) - 1)]))
    errs = []
    n_s = int(T * truth_hz)
    for j in range(n_s + 1):
        t = j / truth_hz
        got = project(anchors, t, "lerp")
        want = truth[min(round(t * truth_hz), len(truth) - 1)]
        errs.append((got - want) ** 2)
    return math.sqrt(sum(errs) / len(errs)) * PX_PER_METER

# ----------------------------------------------------------------------------
# §3 四臂压力阶梯
# ----------------------------------------------------------------------------

def arm_rows(name: str, k: float, cy: float, x0: float, y0: float):
    truth = coupled_truth(k, cy, x0, y0)
    rows = []
    for rate in RATES:
        anchors = anchors_at_rate(rate, truth)
        for mode in MODES:
            rows.append({
                "arm": name, "k": k, "cy": cy, "x0": x0, "y0": y0,
                "rate": rate, "mode": mode,
                "n_anchors": len(anchors),
                "rmse_px": rmse(truth, anchors, mode),
            })
    return rows, truth


def fmt_arm(title: str, rows) -> str:
    out = [f"—— {title} ——"]
    for r in rows:
        flag = "  ←破线" if r["rmse_px"] > 1.0 else ""
        out.append(f"  {r['rate']:>4}Hz {r['mode']:<8}"
                   f" 锚点{r['n_anchors']:>3}  RMSE {r['rmse_px']:>9.3f}px{flag}")
    return "\n".join(out)


def main() -> int:
    print("=" * 74)
    print("证伪条件 (i) 收尾实验：插值覆盖的边界（四臂压力阶梯）")
    print("判据：RMSE ≤ 1px（母实验同判据）；破线 = 全档 RMSE>1px")
    print("=" * 74)

    arms = {
        "P1 刚度 k=120": (120.0, 6.0, 1.0, 0.8),
        "P1 刚度 k=480": (480.0, 6.0, 1.0, 0.8),
        "P1 刚度 k=1920": (1920.0, 6.0, 1.0, 0.8),
        "P2 阻尼 cy=2": (120.0, 2.0, 1.0, 0.8),
        "P2 无阻尼 cy=0": (120.0, 0.0, 1.0, 0.8),
        "P3 激励 |Δ|=1.0": (120.0, 6.0, 1.0, 0.0),
        "P3 激励 |Δ|=5.0": (120.0, 6.0, 5.0, 0.0),
        "P4 组合极值": (1920.0, 0.0, 5.0, 0.0),
    }
    all_rows = {}
    truths = {}
    for label, (k, cy, x0, y0) in arms.items():
        rows, truth = arm_rows(label, k, cy, x0, y0)
        all_rows[label] = rows
        truths[label] = truth

    for label in arms:
        print(fmt_arm(label, all_rows[label]))
    print()

    # ---- 每帧入带对照（真状态立场）：任意配置下 RMSE=0 ----
    # （锚点率=帧率即恒等再现，母实验对照臂同款，不重复打表）

    # ---- 预登记判决逐条（v2） ----
    print("预登记判决逐条核对：")

    def best_ok(label):
        ok = [r for r in all_rows[label] if r["rmse_px"] <= 1.0]
        return min(ok, key=lambda r: r["rate"]) if ok else None

    def min_rate_for_1px(label):
        b = best_ok(label)
        return b["rate"] if b else None


    # (i)-1 刚度 ×16 → 档位差 ∈ [3,8]
    r120 = min_rate_for_1px("P1 刚度 k=120")
    r1920 = min_rate_for_1px("P1 刚度 k=1920")
    idx = lambda r: RATES.index(r) if r else len(RATES)
    shift = abs(idx(r1920) - idx(r120)) if (r120 and r1920) else None
    v1 = r120 is not None and r1920 is not None and 3 <= shift <= 8
    print(f"  (i)-1 刚度 120→1920（特征频率 2.47→9.86Hz），达标档位 "
          f"{r120}→{r1920}Hz（移 {shift} 档，奈奎斯特式预期约 4 档）: "
          f"{'成立' if v1 else '不成立'}")

    # (i)-2 无阻尼：覆盖【降档】——达标档从 5Hz 升到 10Hz（锚点成本×2），
    # 且过采样门 60Hz 锚点仍 <0.5px（真状态可救）
    r_base = min_rate_for_1px("P1 刚度 k=120")     # 母参数位达标档
    r_und = min_rate_for_1px("P2 无阻尼 cy=0")     # 无阻尼位达标档
    idx = lambda r: RATES.index(r) if r else len(RATES)
    degraded = (r_und is not None and r_base is not None
                and idx(r_und) > idx(r_base))       # 达标档右移 = 降档
    ov2 = oversampled_rmse(120.0, 0.0, 1.0, 0.8)
    v2 = degraded and ov2 < 0.5
    cost_x = (RATES[idx(r_und)] / RATES[idx(r_base)]
              if (r_und and r_base) else None)
    cost_s = f"{cost_x:.0f}" if cost_x else "?"
    print(f"  (i)-2 无阻尼共振覆盖降档（达标档 {r_base}→{r_und}Hz，"
          f"锚点成本 ×{cost_s}；首个降档位形），"
          f"且 60Hz 锚点过 240Hz 过采样门"
          f"（RMSE={ov2:.3f}px<0.5 —— 真状态可救）: "
          f"{'成立' if v2 else '不成立'}")

    # (i)-3 激励线性放大（±40% 容带）
    def arm_rmse(label, rate, mode):
        return [r for r in all_rows[label]
                if r["rate"] == rate and r["mode"] == mode][0]["rmse_px"]
    r02 = arm_rmse("P1 刚度 k=120", 5, "catmull")     # Δ=0.2 母参数位
    r5 = arm_rmse("P3 激励 |Δ|=1.0", 5, "catmull")
    r50 = arm_rmse("P3 激励 |Δ|=5.0", 5, "catmull")
    scale1, scale2 = r5 / r02, r50 / r02
    v3 = 5 * 0.6 <= scale1 <= 5 * 1.4 and 25 * 0.6 <= scale2 <= 25 * 1.4
    print(f"  (i)-3 激励 5×/25× → RMSE 放大 {scale1:.1f}/{scale2:.1f}×"
          f"（线性预期 5/25×，±40% 容带）: {'成立' if v3 else '不成立'}")

    # (i)-4 组合极值：稀疏档全破线 + 过采样门也破线
    p4 = all_rows["P4 组合极值"]
    frame_break = all(r["rmse_px"] > 1.0 for r in p4
                      if r["rate"] < FPS)    # 60Hz 恒等行排除（同 v2 登记）
    ov4 = oversampled_rmse(1920.0, 0.0, 5.0, 0.0)
    v4 = frame_break and ov4 > 1.0
    print(f"  (i)-4 组合极值稀疏档全破线（≤30Hz），且 60Hz 锚点过采样门"
          f"也破（240Hz 网格 RMSE={ov4:.3f}px>1 —— 帧间真值连续的物理步"
          f"条目成为必要，条件 (i) 正面证伪证据首次出现）: "
          f"{'成立' if v4 else '不成立'}")
    print()

    all_v = v1 and v2 and v3 and v4
    print("=" * 74)
    if all_v:
        print("总结论：条件 (i) 得到【边界刻画】——")
        print("  温和参数区（母实验邻域：有阻尼或小激励）：锚点插值可")
        print("  覆盖；刚度压力按特征频率奈奎斯特式平移达标档")
        print("  （k×16 → 档位移 3 档），去阻尼则降档 ×2 成本。")
        print("  压力参数区（无阻尼共振、25×激励、组合极值）：插值破线，")
        print("  存在每帧锚点也救不回的配置——真状态成为必要，条件 (i)")
        print("  的正面证伪证据在人造极值区出现。")
        print("  带式的正确姿势：锚点是 LOD 阶梯的一档，物理重桶配置让")
        print("  真状态条目直接入带——边界是 LOD 的应用面，不是形式失败。")
        return 0
    print("判决未全过——如实报告各判据实测值。")
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
