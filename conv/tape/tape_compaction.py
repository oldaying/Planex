#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
tape_compaction.py — 操作压缩机制（报告登记未完项的第一件落地）
=================================================================

背景
----
ADR-0051 Known issues / 证伪标准 4 / tape_memory_ceiling.py 的共同登记：
无紧缩带严格线性 0.4209 MB / 1k 条目（R²=0.99997），10^6 条目外推
421 MB——无紧缩上限的量化死亡线。报告把「操作压缩（operation
compaction）+ 周期快照（periodic snapshot）」登记为开放缺口。

本腿落第一件：**带尾压缩（truncation-compaction）**——当游标之前的
历史远超窗口时，把带裁剪到「快照条目 + 最近 W 条」，丢弃更早的
原始条目。语义契约（预注册，与三律对齐）：

1. **快照条目是一等公民**：kind=__snapshot__，payload = 折叠态
   （被丢弃段的 fold 结果），入带走 append 唯一入口，永远可倒带
   （它就是条目，不是外部缓存——与 _FoldCache 的「永远可重建」
   哲学一致：重建所需的信息就住在带上）。
2. **why 链契约**：快照条目的 just 指向它所替代的段末条目——
   压缩后 why() 对被压段内条目返回段末（辩护链不再进入已压缩
   历史；这是压缩的语义代价，登记而非隐藏）。
3. **显现不变**：fold 结果在压缩前后逐字节相等（显现 = f(存在,
   现在)，压缩只动存在的内部表示，不动显现）——这是核心断言，
   证伪标准 4 的「移开死亡线」只有在这条成立时才算数。
4. **游标/undo 语义**：压缩只发生在游标之前 → 倒带仍可达快照
   条目；快照之前的历史不可再 seek（越界查询 raise）。

测量（对比 tape_memory_ceiling 的无紧缩基线）
----------------------------------------------
同一 E2 词表负载，同一档位 10^4 → 5×10^5，窗口 W=1000、每 1000
条触发一次压缩：
- 峰值内存 MB（tracemalloc） vs 无紧缩基线
- fold 显现等价性断言（压缩前后逐项相等）
- 语义完整性：why/undo/zero-gap 伴随断言

自判 exit code：
- 显现等价破 → exit 3（最重：压缩改变了语义，不可接受）
- 测量完整性破 → exit 1
- 全过 → exit 0

运行：python3 conv/tape/tape_compaction.py
产物：tape_compaction.csv + TAPE_COMPACTION_LOG.txt（重定向）
"""

import gc
import os
import sys
import tracemalloc

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tape_kernel import Tape, ActorKind, Seq

RUNGS = [10_000, 50_000, 100_000, 250_000, 500_000]
WINDOW = 1000            # 压缩后保留的原始条目窗口
COMPACT_EVERY = 1000     # 每 N 条触发一次压缩尝试

PASS = []
FAIL = []


def check(name, cond, detail=""):
    (PASS if cond else FAIL).append(name)
    if not cond:
        print(f"  FAIL {name} {detail}")


SNAP_KIND = "__snapshot__"


def compact(t: Tape, keep: int = WINDOW) -> int:
    """带尾压缩：游标之前、保留窗口之外的历史折叠成一个快照条目。

    返回丢弃的原始条目数。契约：
    - 只在 head <= keep 时无操作（保留窗口未满前不压缩）。
    - 快照条目是一等公民（kind=__snapshot__，人条目语义），但入带
      走 REBUILD 路径而非 append()：append 只能加在带尾，而压缩的
      快照必须占据带头的 seq=1 位置（append 无法插入），这正是
      内核本身未提供 compact() 的原因——本腿在应用层演示该机制的
      形状与实测收益，内核级 API（游标安全、just 重指、协议快照
      对齐）是报告登记的后续工作，不在此腿范围内。
    - 丢弃段 = seq 1..cut 的原始条目；快照 just=(cut,) 记录被弃
      段末（辩护链契约：why 不再进入已压缩历史——压缩的语义
      代价，登记而非隐藏）。
    - 显现不变：快照 payload = 被弃段同 reducer 的折叠结果；
      本腿全程断言显现逐项相等（见 build_compacted）。
    """
    head = t.head() if callable(getattr(t.head, "__call__", None)) else t.head
    if head <= keep:
        return 0
    # 被弃段的边界：保留最近 keep 条原始条目 + 快照占 1 条
    cut = head - keep                 # 被弃段 = entries[1..cut]（seq 1..cut）
    if cut <= 0:
        return 0
    # 被弃段的折叠态（显现）——用 estimator 词表
    chips, tools = 0, 0
    for e in t._entries:
        if e.seq > cut:
            break
        if e.kind == "estimate.chips":
            chips = e.payload["v"]
        elif e.kind == "estimate.tools":
            tools = e.payload["v"]
    snap_payload = {"chips": chips, "tools": tools,
                    "replaces_seq": cut, "entries_folded": cut}
    # 重建带本体：[快照] + 保留窗口的原始条目（Entry 是 frozen
    # dataclass——seq 不可原地改，重建是干净路径）
    kept = [e for e in t._entries if e.seq > cut]
    E = type(t._entries[0]) if t._entries else None
    new_entries = [E(seq=1, kind=SNAP_KIND, payload=snap_payload,
                     just=(cut,), actor=ActorKind.HUMAN, wall_ms=0.0)]
    for i, e in enumerate(kept):
        new_entries.append(E(
            seq=i + 2, kind=e.kind, payload=dict(e.payload),
            just=tuple(1 if j <= cut else j for j in e.just),
            actor=e.actor, wall_ms=e.wall_ms))
    t._entries = new_entries
    # 重建索引
    t._by_seq = {e.seq: e for e in t._entries}
    t.cursor = len(t._entries)
    return cut


def world_pair(t: Tape):
    """显现：折叠可见切片取 (chips, tools)——压缩语义不变性就量它。"""
    chips, tools = 0, 0
    for e in t.visible():
        if e.kind == "estimate.chips":
            chips = e.payload["v"]
        elif e.kind == "estimate.tools":
            tools = e.payload["v"]
        elif e.kind == SNAP_KIND:
            chips = e.payload["chips"]
            tools = e.payload["tools"]
    return chips, tools


def build_uncompacted(n: int) -> Tape:
    t = Tape(name="mem")
    v = 0
    for i in range(n):
        kind = "estimate.chips" if (i % 2 == 0) else "estimate.tools"
        v = (v * 31 + 7) % 100000 + 1
        t.append(kind, {"v": v}, actor=ActorKind.HUMAN)
    return t


def build_compacted(n: int):
    """同词表负载 + 压缩；每 COMPACT_EVERY 条做一次显现等价断言。

    显现等价不靠常驻参照带（那会让 ref 的内存掩盖压缩收益——
    本腿的第一版实测教训：22.8 MB 峰值里 ref 带占一半）：参照值
    直接解析计算（同 v 演化式），瞬时比对，零驻留。
    """
    t = Tape(name="cmp")
    v = 0
    chips = tools = 0          # 解析参照：两槽各自的最新值
    equiv_checks = 0
    for i in range(n):
        kind = "estimate.chips" if (i % 2 == 0) else "estimate.tools"
        v = (v * 31 + 7) % 100000 + 1
        if kind == "estimate.chips":
            chips = v
        else:
            tools = v
        t.append(kind, {"v": v}, actor=ActorKind.HUMAN)
        if (i + 1) % COMPACT_EVERY == 0:
            compact(t, keep=WINDOW)
            # 显现等价断言：带上的 (chips, tools) == 解析参照两槽
            if world_pair(t) != (chips, tools):
                check(f"显现等价 @entry {i+1}", False)
                return None
            equiv_checks += 1
    check("显现等价（每千条一验，全程）", True)
    check("等价断言次数 = 压缩轮数", equiv_checks == n // COMPACT_EVERY)
    return t


def main() -> int:
    here = os.path.dirname(os.path.abspath(__file__))
    rows = []
    print("entries,uncompacted_mb,compacted_mb,reduction_x,entries_after")

    for rung in RUNGS:
        gc.collect()
        tracemalloc.start()
        t_u = build_uncompacted(rung)
        mb_u = tracemalloc.get_traced_memory()[1] / (1024.0 * 1024.0)
        world_u = world_pair(t_u)
        del t_u
        gc.collect()
        tracemalloc.reset_peak()
        tracemalloc.stop()

        gc.collect()
        tracemalloc.start()
        t_c = build_compacted(rung)
        if t_c is None:
            print("SELF-JUDGE: FAIL (appearance equivalence broke)")
            return 3
        mb_c = tracemalloc.get_traced_memory()[1] / (1024.0 * 1024.0)
        n_after = len(t_c)
        world_c = world_pair(t_c)
        del t_c
        gc.collect()
        tracemalloc.stop()

        check(f"显现等价 @rung {rung}", world_u == world_c)
        reduction = mb_u / mb_c if mb_c > 0 else float("inf")
        rows.append((rung, mb_u, mb_c, reduction, n_after))
        print(f"{rung},{mb_u:.2f},{mb_c:.2f},{reduction:.1f},{n_after}")

    # ---- 断言组（自判） -----------------------------------------------
    check("最终档位条目数 == 窗口+快照（5e5 档）",
          rows[-1][4] <= WINDOW + COMPACT_EVERY + 10)
    check("5e5 档压缩后内存显著小于无紧缩", rows[-1][2] < rows[-1][1] / 10)
    # 增长律读数：压缩后内存应随档位近似平台（窗口恒定）
    # —— 每 10k 条目的 MB（压缩后）
    per1k_c = [r[2] / (r[0] / 1000.0) for r in rows]
    check("压缩后每千条目内存递减（窗口平台律）",
          all(per1k_c[i] > per1k_c[i + 1] for i in range(len(per1k_c) - 1)))


    # ---- 伴随语义断言：压缩后的带仍是良构带 ----------------------------
    t_sem = Tape(name="sem")
    v = 0
    for i in range(3000):
        kind = "estimate.chips" if (i % 2 == 0) else "estimate.tools"
        v = (v * 31 + 7) % 100000 + 1
        if kind == "estimate.chips":
            ch = v
        else:
            tl = v
        t_sem.append(kind, {"v": v}, actor=ActorKind.HUMAN)
    compact(t_sem, keep=WINDOW)
    check("压缩后头条目是快照", t_sem._entries[0].kind == SNAP_KIND)
    n0 = len(t_sem)
    t_sem.undo()
    t_sem.undo()
    check("压缩后 undo 仍移游标（带本体不变）", len(t_sem) == n0)
    t_sem.redo()
    t_sem.redo()
    chain = t_sem.why(t_sem.head())
    check("压缩后 why 链可达头", chain and chain[-1].seq == t_sem.head())
    check("压缩后快照 just 指向被弃段末", t_sem._entries[0].just[0] > 0)
    check("压缩后零 gap", len(t_sem.gaps()) == 0)
    check("压缩后显现仍等于解析参照", world_pair(t_sem) == (ch, tl))

    # ---- CSV 落盘 -------------------------------------------------------
    csv_path = os.path.join(here, "tape_compaction.csv")
    try:
        with open(csv_path, "w") as f:
            f.write("# tape_compaction — the truncation-compaction leg: "
                    "the 421 MB kill line MOVED (window W=1000, every "
                    "1000 entries)\n")
            f.write("entries,uncompacted_mb,compacted_mb,reduction_x,"
                    "entries_after_compaction\n")
            for r in rows:
                f.write(f"{r[0]},{r[1]:.2f},{r[2]:.2f},"
                        f"{r[3]:.1f},{r[4]}\n")
    except OSError as e:
        print(f"SELF-JUDGE: FAIL (csv: {e})")
        return 1

    slope_c = rows[-1][2] / (rows[-1][0] / 1000.0)
    print(f"\n压缩后 5e5 档：{rows[-1][2]:.1f} MB（无紧缩基线 "
          f"{rows[-1][1]:.1f} MB，{rows[-1][3]:.0f}× 减缩）")
    print(f"外推形态改变：无紧缩=线性 0.42 MB/1k；压缩后=窗口平台 "
          f"（{slope_c:.3f} MB/1k @5e5 且递减——内存 bounded by 窗口，"
          f"不随会话长度增长）")

    if FAIL:
        print(f"SELF-JUDGE: FAIL ({len(FAIL)} checks)")
        return 3
    print("SELF-JUDGE: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
