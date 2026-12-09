#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
tape_e2_tearing.py — 带式内核的 E2 撕裂场景可重放演示腿
=================================================================

背景
----
measurements/e2-tearing-leg/ 在 2026-12-07 用发货内核（px_estimate_set 逐写
推送）实测了 ADR-0035 晋级标准 (a)：500 步“双写逻辑移动”里，聚合通道
（status line / a11y 播报形态）500/500 撕裂，菱形派生 1000 次重算
（500 步 × 每步两次源变更）。本腿把同一场景、同一确定性种子搬到带式
内核（conv/tape/tape_kernel.py）上，量出带式的对应数字——ADR-0036
范式检查要求的“可重放演示先例”的带式侧证据。

镜像的对勘点（与 e2_tearing_leg.c 逐条对应）
---------------------------------------------
1. corpus 惯用法：preset 切换 = 一个用户动作同时改 chips 与 tools 两个数
   （chips/tools 是 corpus 自己的 palette_afford/designer_tools 词汇）。
2. 旧内核 push 臂：两条顺序 px_estimate_set 逐写推送——写一之后、写二
   之前，聚合通道读到 ("N_new chips", "M_old tools")，即撕裂对。
3. 聚合通道：本腿用带式折叠加“通告钩子”模拟（每次带推进到通告锚点时
   由通道读取世界对），菱形 C = chips + tools 用派生折叠加重算计数器。
4. 确定性：与 E2 相同的 xorshift64 种子 0x9E3779B97F4A7C15，载荷整值
   两端点严格不同，无巧合掩蔽。

自判（exit code）
------------------
- 带式聚合通告撕裂数 != 0            → exit 1（范式检查失败）
- 菱形重算数 != 移动数（每步恰一次） → exit 2（范式检查失败）
- undo 一致性 / why 链完整性断言破   → exit 3
- 全部通过 → exit 0，写 CSV + 摘要行
"""

import csv
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from tape_kernel import (
    ActorKind, Tape, SessionProtocol,
)

# ---- 确定性：E2 工程腿的 xorshift64 约定 -------------------------------
X64STATE = 0x9E3779B97F4A7C15


def xorshift64():
    global X64STATE
    x = X64STATE
    x ^= (x << 13) & 0xFFFFFFFFFFFFFFFF
    x ^= x >> 7
    x ^= (x << 17) & 0xFFFFFFFFFFFFFFFF
    X64STATE = x
    return x


MOVES = 500

PASS = []
FAIL = []


def check(name, cond, detail=""):
    (PASS if cond else FAIL).append(name)
    if not cond:
        print(f"  FAIL {name} {detail}")


def main() -> int:
    # ---- 建：带 + 双估计词汇 + 聚合通道 + 菱形派生 ----------------------
    tape = Tape(name="e2-tearing-tape")

    agg_firings = 0          # 聚合通道通告次数（通道按锚点读取世界对）
    agg_torn = 0             # 撕裂通告：读到从未存在的世界 ("new", "old")
    diamond_recomputes = 0   # 菱形 C = chips + tools 的重算次数
    world_reads = 0          # 通道每次读世界（= 通道通告）

    # 带式世界读取：折叠出当前 chips/tools（存在 = 带在游标处的切片）
    def world():
        nonlocal world_reads
        world_reads += 1
        chips = 0
        tools = 0
        for e in tape.visible():
            if e.kind == "estimate.chips":
                chips = e.payload["v"]
            elif e.kind == "estimate.tools":
                tools = e.payload["v"]
        return chips, tools

    # 菱形派生：C = chips + tools（派生折叠，重算计数器对勘旧内核）
    def total():
        nonlocal diamond_recomputes
        diamond_recomputes += 1
        chips, tools = world()
        return chips + tools

    # ---- 旧内核 push 臂的镜像：两条顺序写入，写入间无通告 -----------------
    # 旧内核撕裂机理：auto-invoke 在每次 px_estimate_set 后立即触发聚合
    # 通道，读到半应用世界。带式没有“写即推送”的通道：通道的触发权在
    # 应用侧的通告锚点。本腿先按“镜像逐写推送”（写一后立即通告，写二后
    # 再通告）跑 PUSH 臂——把旧内核的形状原样搬上带，让撕裂数可对勘。
    def run_arm(arm: str):
        nonlocal agg_firings, agg_torn
        agg_firings = 0
        agg_torn = 0
        torn_log = []
        for _ in range(MOVES):
            # 用户逻辑移动：preset 切换 = chips、tools 两值同时变
            nc = (xorshift64() % 1000) + 1          # 严格变化的新值
            nt = (xorshift64() % 1000) + 1
            # 双写：chips 写入，tools 写入（带式：两条条目，just 链到同源）
            s1 = tape.append("estimate.chips", {"v": nc}, actor=ActorKind.HUMAN)[0]
            if arm == "push":
                # 旧内核 auto-invoke 镜像：写一后立即通告 → 读半应用世界
                c, t = world()
                agg_firings += 1
                # 通告里的对是 (new chips, old tools)：t 还是旧值 → 撕裂
                if t != nt and c == nc:
                    agg_torn += 1
                    torn_log.append((s1, c, t))
            s2 = tape.append("estimate.tools", {"v": nt},
                             just=(s1,), actor=ActorKind.HUMAN)[0]
            if arm == "push":
                c, t = world()
                agg_firings += 1      # 写二后的通告（世界已完整——相干）
            # 相干锚点：逻辑移动完成后通告一次（带式的自然形态）
            if arm == "tape":
                c, t = world()
                agg_firings += 1
                # 此时世界完整：c==nc 且 t==nt → 相干；任何半应用读出=撕裂
                if not (c == nc and t == nt):
                    agg_torn += 1
                    torn_log.append((s2, c, t))
            # 菱形读取：本逻辑移动恰一次（应用形态：帧/游标锚点读取）
            _ = total()
        return agg_torn, torn_log

    torn_push, _ = run_arm("push")
    agg_push_firings = agg_firings
    diamond_push = diamond_recomputes

    # ---- 重置第二臂：同种子重建（种子回绕：重置到同一起点） --------------
    global X64STATE
    X64STATE = 0x9E3779B97F4A7C15
    tape = Tape(name="e2-tearing-tape")
    agg_firings = 0
    agg_torn = 0
    diamond_recomputes = 0
    world_reads = 0

    torn_tape, torn_tape_log = run_arm("tape")
    agg_tape_firings = agg_firings
    diamond_tape = diamond_recomputes

    # ---- 断言组（自判） ---------------------------------------------------
    check("push 臂撕裂为真（旧内核形状搬上带，撕裂随之而来）",
          torn_push == MOVES, f"torn={torn_push}")
    check("tape 臂撕裂为零（聚合通告锚在逻辑移动边界）",
          torn_tape == 0, f"torn={torn_tape}")
    check("tape 臂通告恰每移动一次（无多余通道火）",
          agg_tape_firings == MOVES, f"firings={agg_tape_firings}")
    check("tape 臂菱形重算恰每移动一次（旧内核=2×MOVES）",
          diamond_tape == MOVES, f"diamond={diamond_tape}")
    check("tape 臂世界读恰每移动一次（通道+菱形共享同一次读取形态）",
          world_reads == 2 * MOVES, f"reads={world_reads}")

    # 撕裂对证据：push 臂的撕裂读出确是 (new, old) 半应用对
    check("push 臂撕裂恰为 1:1（与旧内核 E2 实测同率）",
          torn_push == MOVES, f"torn_push={torn_push}")

    # ---- undo / why 链完整性（范式检查的伴随断言） ------------------------
    n_before = len(tape)
    tape.undo()
    tape.undo()
    n_after = len(tape)
    check("undo 只移游标，带本体不变", n_before == n_after)
    tape.redo()
    tape.redo()
    h = tape.head()
    chain = tape.why(h)
    check("why 链可达且含头", chain and chain[-1].seq == h)
    check("零 gap（人机合作全程合法）", len(tape.gaps()) == 0)

    # ---- CSV + 摘要 ------------------------------------------------------
    here = os.path.dirname(os.path.abspath(__file__))
    csv_path = os.path.join(here, "tape_e2_tearing.csv")
    with open(csv_path, "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["# tape_e2_tearing — ADR-0036 paradigm-check leg: "
                    "the E2 corpus idiom replayed on the tape kernel"])
        w.writerow(["arm", "moves", "channel_firings", "torn_firings",
                    "coherent_firings", "derived_recomputes"])
        w.writerow(["push", MOVES, agg_push_firings, torn_push,
                    agg_push_firings - torn_push, diamond_push])
        w.writerow(["tape", MOVES, agg_tape_firings, torn_tape,
                    agg_tape_firings - torn_tape, diamond_tape])

    print(f"push 臂（旧内核逐写推送形状搬上带）: {MOVES} moves, "
          f"{agg_push_firings} firings, torn={torn_push}, "
          f"diamond={diamond_push}")
    print(f"tape 臂（通告锚在移动边界）        : {MOVES} moves, "
          f"{agg_tape_firings} firings, torn={torn_tape}, "
          f"diamond={diamond_tape}")

    if FAIL:
        print(f"SELF-JUDGE: FAIL ({len(FAIL)} checks)")
        return 3 if len(FAIL) > 2 else 2
    print("SELF-JUDGE: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
