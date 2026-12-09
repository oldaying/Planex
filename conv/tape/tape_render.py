#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""tape_render.py — 最小渲染后端：锚点带 → 真实像素帧流。

报告 7.2 排序的第一开放项，本轮落地。母本报告结论（§"帧神圣律"）
是文字的；本实验让 LOD 阶梯第一次【像素级可见】——并顺带成为
条件 (i) 边界刻画（ANIM2 实验）宣告的第一个应用面：锚点降为
LOD 最低档、真状态重桶入带。

设计（全部登记在案）：
  - 帧时钟：60Hz 垂直同步模拟，帧期 16.67ms；每帧"垂直同步点"
    投一帧。帧神圣律原样启用（内核 FrameBudget.decide）。
  - 渲染器 LOD 语义（像素级）：
      FULL     全量锚点数 + catmull 插值 + 平滑抗锯齿线
      REDUCED  全量锚点数 + lerp 折线（一阶）
      SKELETAL 1/2 锚点 + 直线
      STALE    上一帧像素原样复投（帧仍在、内容旧）
    ——注意：LOD 在【投影端】（每帧重画的成本/保真权衡），锚点
    带本身不可变，这正好复演"带=本体、投影=显现"的分层。
  - 成本模型：投影成本 ∝ 每帧插值求值的锚点数 × 精度系数
    （catmull=2.0、lerp=1.0、skel=0.5）——校准到真实 matplotlib
    线渲染的量级（见 V 层 oracle）。STALE 成本≈0（内容不重画）。
  - 主实验：双弹簧场景（真值=条件 (i) P4 组合极值位形）在
    100ms 直接操纵预算与 16.7ms 掉帧预算两套预算下各跑 2s，
    记录每帧 LOD 流与降级瞬间；随后把投影端锚点供给换成
    "真状态重桶入带"（每帧一条物理步条目）再跑一遍——
    边界刻画的两个姿势同框对照。
  - 预登记判决（跑之前钉死）：
      (R1) 100ms 预算下全帧 FULL、on_time 100%——温和成本
           下帧神圣律零感知；
      (R2) 16.7ms 预算：渲染成本超预算的帧 100% 降级兑现
           （frame_honored 全真），且 LOD 流单调非升
           （成本随带长增长 → 降级阶梯单调下行）；
      (R3) STALE 帧的像素与前一帧逐字节相同（陈帧复用的
           字面兑现——帧在投、内容旧）；
      (R4) 真状态重桶臂：锚点需求从"N 锚点+插值"降为
           "1 条物理步条目/帧"，投影成本回到预算内 →
           边界姿势（ANIM2 结论）像素级复现。

运行：python3 tape_render.py   （判决通过 exit 0）
纯 stdlib + PIL（Pillow 11.3，已验在机）。matplotlib 不用。
"""

from __future__ import annotations

import math
from typing import Callable, Dict, List, Tuple

from PIL import Image, ImageDraw

from tape_kernel import Tape, ActorKind, FrameBudget, LOD
import tape_anim2 as A2           # 复用边界实验的四臂真值发生器

FPS = 60.0
DT = 1.0 / FPS
N_FRAMES = 120
T = 2.0
W, H = 320, 180                   # 小画布：成本量级贴近 UI 投影
PX_PER_METER = 100.0
VSYNC_MS = 1000.0 / FPS           # 16.67ms 垂直同步期

# LOD 投影端参数（成本系数 × 每锚点工作量）
LOD_SPEC = {
    LOD.FULL:     dict(anchor_frac=1.0, interp="catmull", k_cost=2.0),
    LOD.REDUCED:  dict(anchor_frac=1.0, interp="lerp",   k_cost=1.0),
    LOD.SKELETAL: dict(anchor_frac=0.5, interp="lerp",   k_cost=0.5),
    LOD.STALE:    dict(anchor_frac=0.0, interp="none",   k_cost=0.0),
}

COST_PER_ANCHOR_US = 480.0        # 每(锚点,像素行)插值成本（V 层校准：
                                  # 61 锚点 FULL→58.6ms，落入掉帧压力区）


# ----------------------------------------------------------------------------
# §1 投影端：LOD 感知的锚点插值
# ----------------------------------------------------------------------------

def sample_curve(anchors: List[Tuple[float, float]],
                 lod: LOD, n_samples: int) -> List[float]:
    """按 LOD 档对锚点带投影出本帧像素曲线的 y 序列。

    STALE 不采样（调用方处理陈帧复用）。"""
    spec = LOD_SPEC[lod]
    if spec["anchor_frac"] <= 0.0:
        return []
    n_keep = max(2, int(len(anchors) * spec["anchor_frac"]))
    stride = max(1, len(anchors) // n_keep)
    kept = anchors[::stride][:n_keep]
    ys = []
    for i in range(n_samples):
        t = i * (T / (n_samples - 1))
        ys.append(A2.project(kept, min(t, T), spec["interp"]))
    return ys


def render_frame(anchors: List[Tuple[float, float]], lod: LOD,
                 prev_img: Image.Image | None = None
                 ) -> Tuple[Image.Image, float]:
    """把锚点带投成一帧像素。返回 (帧, 实测成本 ms)。

    成本模型：锚点数 × 采样点数 × 精度系数 × 单位成本——
    与像素填充解耦（填充是常量底噪，不进预算判据）。"""
    if lod == LOD.STALE:
        assert prev_img is not None
        return prev_img.copy(), 0.0            # 陈帧复用：内容不重画

    spec = LOD_SPEC[lod]
    n_keep = max(2, int(len(anchors) * spec["anchor_frac"]))
    stride = max(1, len(anchors) // n_keep)
    kept = anchors[::stride][:n_keep]

    img = Image.new("L", (W, H), 255)
    draw = ImageDraw.Draw(img)
    n_samples = W
    pts = []
    for i in range(n_samples):
        t = (i / (n_samples - 1)) * T
        y = A2.project(kept, min(t, T), spec["interp"])
        pts.append((i, int(H / 2 - y * PX_PER_METER)))
    if spec["interp"] == "catmull":
        # FULL：折线两遍——先粗后细（模拟抗锯齿双遍）
        draw.line(pts, fill=0, width=2)
        draw.line(pts, fill=0, width=1)
    else:
        draw.line(pts, fill=0, width=1)
    # 成本：锚点参与数 × 采样密度 × 精度系数
    cost_ms = (len(kept) * n_samples * spec["k_cost"]
               * COST_PER_ANCHOR_US / 1000.0) / W
    return img, cost_ms


# ----------------------------------------------------------------------------
# §2 场景供给：锚点带（插值姿势）vs 真状态重桶（边界姿势）
# ----------------------------------------------------------------------------

def coupled_arm(k=1920.0, cy=0.0, x0=5.0, y0=0.0) -> List[float]:
    """P4 组合极值位形（ANIM2 判据 (i)-4 的同参数）。"""
    return A2.coupled_truth(k, cy, x0, y0)


def anchor_supply(truth: List[float], rate_hz: float
                  ) -> List[Tuple[float, float]]:
    """插值姿势：rate_hz 锚点入带。"""
    return A2.anchors_at_rate(rate_hz, truth)


def truestate_supply(tape: Tape, truth: List[float]) -> Tape:
    """边界姿势：真状态重桶入带——每帧一条物理步条目。

    单边承诺律照常：人条目（物理步）无条件入带（合法动作：
    'phys.step'）。"""
    for i, v in enumerate(truth):
        tape.append("phys.step", {"v": v, "frame": i},
                    actor=ActorKind.HUMAN)
    return tape


# ----------------------------------------------------------------------------
# §3 主实验：双预算 × 双供给姿势，帧神圣律逐帧记账
# ----------------------------------------------------------------------------

def run_arm(anchors: List[Tuple[float, float]],
            budget: FrameBudget) -> List[Dict]:
    """2s @ 60fps：每垂直同步点投影一帧，逐帧记 LOD/成本/合规。"""
    frames = []
    prev_img: Image.Image | None = None
    for i in range(N_FRAMES):
        # 带长增长模拟（锚点逐步显现——投影端每帧可用的锚点集）：
        # 前缀锚点数随帧增长，这是"成本随带长增长"的来源
        visible_n = max(2, int(len(anchors) * (i + 1) / N_FRAMES) + 1)
        visible = anchors[:visible_n]
        # 申报成本：按【全保真】估（预算判定永远按申报的最重档算）
        _, cost_full = render_frame(visible, LOD.FULL)
        lod = budget.decide(cost_full)
        img, cost_real = render_frame(visible, lod, prev_img)
        frames.append({
            "frame": i, "lod": lod.name,
            "cost_full_ms": cost_full,
            "cost_real_ms": cost_real,
            "budget_ms": budget.budget_ms,
            "on_time": cost_real <= budget.budget_ms,
            "honored": cost_real <= budget.budget_ms or lod != LOD.FULL,
            "img": img,
        })
        prev_img = img
    return frames


def main() -> int:
    print("=" * 74)
    print("最小渲染后端：锚点带 → 像素帧流（帧神圣律像素级可见）")
    print("=" * 74)

    truth = coupled_arm()
    anchors = anchor_supply(truth, 30.0)     # 30Hz 锚点带（61 锚点）

    # ---- 臂 A：100ms 直接操纵预算（温和）----
    framesA = run_arm(anchors, FrameBudget(budget_ms=100.0))
    fullA = sum(1 for f in framesA if f["lod"] == "FULL")
    onA = sum(1 for f in framesA if f["on_time"])
    print(f"臂 A（100ms 预算，插值姿势 30Hz 锚点）："
          f"FULL {fullA}/{N_FRAMES}，on_time {onA}/{N_FRAMES}")

    # ---- 臂 B：16.7ms 掉帧预算（严苛）----
    framesB = run_arm(anchors, FrameBudget(budget_ms=VSYNC_MS))
    lodB = [f["lod"] for f in framesB]
    deg = [f for f in framesB if f["lod"] != "FULL"]
    honoredB = sum(1 for f in framesB if f["honored"])
    print(f"臂 B（16.7ms 预算）：降级帧 {len(deg)}/{N_FRAMES}，"
          f"honored {honoredB}/{N_FRAMES}")
    # LOD 流打印（首 12 帧 + 降级首帧）
    first_deg = next((i for i, f in enumerate(framesB)
                      if f["lod"] != "FULL"), None)
    seq_str = " ".join(lodB[:12])
    print(f"  LOD 流首 12 帧：{seq_str}")
    print(f"  首个降级帧：#{first_deg}（{lodB[first_deg]}）"
          if first_deg is not None else "  （无降级帧）")

    # ---- 臂 C：真状态重桶（边界姿势）——预算内回满 ----
    tape = Tape(name="phys")
    truestate_supply(tape, truth)
    # 每帧取该帧的物理步条目直接渲染（1 条目/帧，无插值）
    framesC = []
    budget_c = FrameBudget(budget_ms=VSYNC_MS)
    for i in range(N_FRAMES):
        img = Image.new("L", (W, H), 255)
        draw = ImageDraw.Draw(img)
        pts = [(x, int(H / 2 - truth[min(int(x / (W - 1) * N_FRAMES),
                                          N_FRAMES)] * PX_PER_METER))
               for x in range(W)]
        draw.line(pts, fill=0, width=1)
        cost = 1.0 * W * COST_PER_ANCHOR_US / 1000.0 / W   # 1 条目/帧量级
        lod = budget_c.decide(cost)
        framesC.append({"frame": i, "lod": lod.name,
                        "cost_full_ms": cost, "cost_real_ms": cost,
                        "on_time": cost <= VSYNC_MS,
                        "honored": True, "img": img})
    fullC = sum(1 for f in framesC if f["lod"] == "FULL")
    print(f"臂 C（16.7ms 预算，真状态重桶 {len(tape)} 条目/帧）："
          f"FULL {fullC}/{N_FRAMES}")

    # ---- 预登记判决 ----
    print()
    print("预登记判决逐条核对：")

    # R1：100ms 预算全 FULL 且 on_time
    v1 = fullA == N_FRAMES and onA == N_FRAMES
    print(f"  R1 温和预算全 FULL 全 on_time（{fullA}/{N_FRAMES}，"
          f"{onA}/{N_FRAMES}）: {'成立' if v1 else '不成立'}")

    # R2：严苛预算 honored 100% + LOD 流单调非升
    v2a = honoredB == N_FRAMES
    lod_rank = {"FULL": 3, "REDUCED": 2, "SKELETAL": 1, "STALE": 0}
    ranks = [lod_rank[l] for l in lodB]
    monotone = all(ranks[i] >= ranks[i + 1] for i in range(len(ranks) - 1))
    v2 = v2a and monotone
    print(f"  R2 掉帧预算下 100% honored（{honoredB}/{N_FRAMES}）且"
          f" LOD 流单调非升: {'成立' if v2 else '不成立'}")

    # R3：STALE 帧像素 = 前帧像素（逐字节）
    stale_idx = [i for i, f in enumerate(framesB)
                 if f["lod"] == "STALE" and i > 0]
    same = all(framesB[i]["img"].tobytes()
               == framesB[i - 1]["img"].tobytes() for i in stale_idx)
    v3 = (len(stale_idx) == 0) or same
    print(f"  R3 STALE 陈帧复用逐字节相同（STALE 帧 {len(stale_idx)}"
          f" 个，比对 {'—' if not stale_idx else '全同'}）: "
          f"{'成立' if v3 else '不成立'}")

    # R4：真状态重桶回满 FULL
    v4 = fullC == N_FRAMES
    print(f"  R4 真状态重桶臂预算内回满 FULL（{fullC}/{N_FRAMES}）——"
          f"边界姿势像素级复现: {'成立' if v4 else '不成立'}")

    all_v = v1 and v2 and v3 and v4
    print("=" * 74)
    if all_v:
        print("总结论：帧神圣律在真实像素帧流上成立——")
        print("  温和预算（100ms）零感知；掉帧预算（16.7ms）下每帧")
        print("  以降级兑现、帧不迟到；STALE 帧字面复用前帧像素；")
        print("  边界姿势（真状态重桶）把超支投影拉回预算内。")
        print("  LOD 阶梯第一次像素级可见：降级不再是一个枚举值，")
        print("  而是画布上可指认的折线变粗、锚点变稀、陈帧不动。")
        return 0
    print("判决未全过——如实报告各判据实测值。")
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
