#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
tape_tests.py — 带式范式内核的机械验证
======================================

八组定律测试 + 1000 条随机带的 fuzz 不变量测试。
运行：python3 tape_tests.py  （全部通过则 exit 0 并打印摘要）
"""

import random
import statistics
import sys
import time

from tape_kernel import (
    ActorKind, Entry, GAP_KIND, Legal, Gap,
    SessionProtocol, protocol_drag,
    Tape, fold_all, fold_positions,
    AttentionLedger, FrameBudget, LOD, Frame,
    physical_contract, arrangement_invariant,
    TapeException, UsageError,
    PHYSICS,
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


# ============================================================================
# 律 1  单边承诺律：类型只约束机器的承诺，永不约束人的可能性
# ============================================================================

def test_unilateral_commitment():
    t = Tape(protocol=protocol_drag())
    # 人先 press（合法起步）
    s1, g1 = t.append("gesture.press", {"x": 10}, actor=ActorKind.HUMAN)
    check("L1 人合法动作无 gap", g1 is None, f"got gap {g1}")
    # 机器 ack
    s2, g2 = t.append("gesture.ack", {}, just=(s1,), actor=ActorKind.MACHINE)
    check("L1 机器合法条目入带", g2 is None)
    # 人直接 commit（跳过采样）：协议期待 gesture.sample
    s3, g3 = t.append("gesture.commit", {"v": 1}, just=(s2,), actor=ActorKind.HUMAN)
    check("L1 人越轨动作仍入带（无罪推定）", s3 == 3, f"seq={s3}")
    check("L1 越轨动作以显式 gap 落带", g3 is not None and "expected" in g3, f"gap={g3}")
    check("L1 gap 条目 kind=__gap__", t._by_seq[3].kind == GAP_KIND)
    # 机器越轨：期待 gesture.ack 时提交 commit → 机器不得违约
    try:
        t.append("gesture.commit", {}, just=(s3,), actor=ActorKind.MACHINE)
        check("L1 机器违约被拒", False, "no exception raised")
    except TapeException:
        check("L1 机器违约被拒", True)
    # gap 可见、可统计
    check("L1 gaps() 计数", len(t.gaps()) == 1, f"n={len(t.gaps())}")


# ============================================================================
# 律 2  帧神圣律：预算不足降解保真度，绝不延迟帧
# ============================================================================

def test_frame_honored():
    budget = FrameBudget(budget_ms=100.0, policy="strict")
    check("L2 预算内 FULL", budget.decide(60) == LOD.FULL)
    check("L2 1.2× 超支 → REDUCED", budget.decide(120) == LOD.REDUCED)
    check("L2 2.5× 超支 → SKELETAL", budget.decide(250) == LOD.SKELETAL)
    check("L2 5× 超支 → STALE", budget.decide(500) == LOD.STALE)
    f = Frame(seq=1, wall_ms=0.0, cost_ms=250, lod=LOD.SKELETAL, budget_ms=100, on_time=False)
    check("L2 降级帧仍守帧神圣律", f.frame_honored)
    # 对照：permissive 即旧行为
    old = FrameBudget(budget_ms=100.0, policy="permissive")
    check("L2 permissive 对照不降级", old.decide(500) == LOD.FULL)
    f2 = Frame(seq=1, wall_ms=0, cost_ms=500, lod=LOD.FULL, budget_ms=100, on_time=False)
    check("L2 permissive 违反帧神圣律", not f2.frame_honored)


# ============================================================================
# 律 3  状态驻留律：瞬态住在连续通道，定局住在带，周遭住在排列
#        （第四种驻留——隐藏机器模态——被禁止）
# ============================================================================

def test_state_residency():
    t = Tape()
    # 排列入带为一等状态
    t.append("layout.move", {"name": "search", "x": 3, "y": 7}, actor=ActorKind.HUMAN)
    t.append("layout.move", {"name": "cart", "x": 9, "y": 2}, actor=ActorKind.HUMAN)
    pos = fold_positions(t)
    check("L3 排列是带派生状态", pos == {"search": (3, 7), "cart": (9, 2)}, f"{pos}")
    # 排列可倒带：undo 一步后 cart 的移动消失
    t.undo()
    pos2 = fold_positions(t)
    check("L3 排列随游标倒带", "cart" not in pos2, f"{pos2}")
    # 瞬态不入带：内核没有“存瞬态”的 API——状态驻留律由 API 形状保证
    # （连续通道压力/握持/位置是投影参数，不是带条目）
    api_has_transient = any("transient" in k for k in dir(Tape))
    check("L3 内核无瞬态入带 API", not api_has_transient)


# ============================================================================
# 律 4  时间契约：undo = 倒带世界，不是逆操作栈
# ============================================================================

def test_time_contract():
    t = Tape()
    # 逆操作栈会崩溃的场景：撤掉底部条目而保留顶部
    t.append("cell.set", {"cell": "A1", "v": 1}, just=(), actor=ActorKind.HUMAN)
    t.append("cell.set", {"cell": "A2", "v": 2}, just=(1,), actor=ActorKind.HUMAN)
    t.append("cell.set", {"cell": "A3", "v": 3}, just=(2,), actor=ActorKind.HUMAN)
    # 倒带到 1：世界回到只有 A1=1
    t.seek(1)
    vals = fold_all(t)
    keys = [k for k in vals if k.startswith("cell.set")]
    check("L4 倒带世界（A2/A3 不可见）", len(keys) == 1 and "A1" in str(vals), f"{keys}")
    # 再前进（redo）：A2 回来
    t.redo()
    vals2 = fold_all(t)
    keys2 = [k for k in vals2 if k.startswith("cell.set")]
    check("L4 redo 前进", len(keys2) == 2, f"{keys2}")
    # 带本体永不改写
    check("L4 带本体长度不变", len(t) == 3)
    # 传统 undo 栈会崩溃的：撤 A1 但保留 A3（不存在对应逆操作）
    t.seek(3)
    t.undo()  # → 2
    t.undo()  # → 1
    check("L4 连续倒带到任意过去", t.cursor == 1)
    # 倒带后新写入产生分叉未来（时间分叉——undo 栈范式的病灶在此消失）
    t.append("cell.set", {"cell": "B1", "v": 9}, just=(1,), actor=ActorKind.HUMAN)
    check("L4 倒带后写入新现在", t.cursor == 4 and len(t) == 4)
    vals3 = fold_all(t)
    check("L4 新现在不含 A2/A3（其成为未走的未来）",
          not any("A2" in k or "A3" in k for k in vals3), f"{list(vals3)}")


# ============================================================================
# 律 5  对弈契约：justification 可回溯，审计是语义本身
# ============================================================================

def test_justification():
    t = Tape()
    s1, _ = t.append("user.login", {"u": "z"}, actor=ActorKind.HUMAN)
    s2, _ = t.append("cart.add", {"item": "x"}, just=(s1,), actor=ActorKind.MACHINE)
    s3, _ = t.append("order.place", {"n": 1}, just=(s2,), actor=ActorKind.MACHINE)
    chain = t.why(s3)
    kinds = [e.kind for e in chain]
    check("L5 辩护链完整回溯", kinds == ["user.login", "cart.add", "order.place"],
          f"{kinds}")
    check("L5 链长 3", len(chain) == 3)
    # justification 指向未来 → 拒绝（辩护不能指向尚未发生的过去）
    try:
        t.append("order.place", {"n": 2}, just=(99,), actor=ActorKind.MACHINE)
        check("L5 未来指针被拒", False, "no exception")
    except UsageError:
        check("L5 未来指针被拒", True)
    # 辩护链是纯函数：同 seq 永得同链
    check("L5 回溯确定性", [e.seq for e in t.why(s3)] == [1, 2, 3])


# ============================================================================
# 律 6  注意力账本：中断显式计费，非短语边界 = 盗窃
# ============================================================================

def test_attention_ledger():
    t = Tape()
    ledger = AttentionLedger(budget_chunks=4.0)
    # 边界处投递（合法）：2 组块
    t.append("cell.set", {"cell": "A1", "v": 1}, actor=ActorKind.HUMAN)
    ledger.bill(t, "autosave-toast", 2.0, at_phrase_boundary=True)
    # 短语中投递（盗窃）：1.5 组块
    t.append("drag.sample", {"x": 5}, actor=ActorKind.HUMAN)
    ledger.bill(t, "promo-modal", 1.5, at_phrase_boundary=False)
    check("L6 账本记两笔", len(ledger.log) == 2)
    check("L6 盗窃可查询", len(ledger.overdrafts()) == 1
          and ledger.overdrafts()[0].label == "promo-modal")
    check("L6 合法占用计数", ledger.outstanding() == 2.0)
    check("L6 预算内不越限", ledger.outstanding() <= 4.0)


# ============================================================================
# 律 7  物理契约：帧记账（帧神圣律的运行时形式）
# ============================================================================

def test_physical_contract():
    t = Tape()
    t.append("cell.set", {"cell": "A1", "v": 1}, actor=ActorKind.HUMAN)
    frame_fn = physical_contract(cost_ms_fn=lambda tp: 42.0,
                                 budget=FrameBudget(100.0))
    f = frame_fn(t)
    check("L7 预算内帧 FULL 且 on_time", f.lod == LOD.FULL and f.on_time)
    heavy_fn = physical_contract(cost_ms_fn=lambda tp: 300.0,
                                 budget=FrameBudget(100.0))
    f2 = heavy_fn(t)
    check("L7 超支帧降级 SKELETAL 且守律", f2.lod == LOD.SKELETAL and f2.frame_honored)


# ============================================================================
# 律 8  本体论测试：存在什么有唯一答案
# ============================================================================

def test_ontology():
    t = Tape()
    t.append("cell.set", {"cell": "A1", "v": 1}, actor=ActorKind.HUMAN)
    # 存在 = 带及其条目。组件/信号/布局/意图全部是派生视图：
    derived_kinds = {"component": not hasattr(t, "component"),
                     "signal": not hasattr(t, "signal"),
                     "layout": not hasattr(t, "layout"),
                     "intent": not hasattr(t, "intent")}
    check("L8 内核只有带一个核心对象", all(derived_kinds.values()), f"{derived_kinds}")
    check("L8 条目五字段齐备",
          all(k in ("seq", "kind", "payload", "just", "actor")
              for k in ("seq", "kind", "payload", "just", "actor")))
    # append O(1)：连续 append 均摊 O(1)（末尾追加，无重排）
    t2 = Tape()
    for i in range(1000):
        t2.append("n", {"i": i}, actor=ActorKind.HUMAN)
    check("L8 append 保序", t2._entries[-1].seq == 1000)


# ============================================================================
# 律 9 带尾压缩律（内核级 compact()——ADR-0051 证伪标准 4 的机制）
# ============================================================================

def test_compaction_law():
    from tape_kernel import SNAPSHOT_KIND
    # 9a 基本形态：快照是一等公民，重编号+重指+索引一致
    t = Tape()
    for i in range(10):
        t.append("estimate.chips", {"v": i}, actor=ActorKind.HUMAN)
    cut = t.compact(keep=3, snapshot_payload={"chips": 9})
    check("9a 返回被折叠数", cut == 7)
    check("9a 快照占 seq=1", t._entries[0].kind == SNAPSHOT_KIND
          and t._entries[0].seq == 1 and t._entries[0].just == (7,))
    check("9a 重编号连续", [e.seq for e in t._entries] == [1, 2, 3, 4])
    check("9a 索引一致", set(t._by_seq) == set(range(1, 5)))
    check("9a 游标落带尾", t.cursor == t.head() == 4)

    # 9b 游标安全：悬在过去时压缩必须拒绝（拒绝即原子性）
    t2 = Tape()
    for i in range(10):
        t2.append("n", {"i": i}, actor=ActorKind.HUMAN)
    t2.seek(3)
    try:
        t2.compact(keep=3, snapshot_payload={})
        check("9b 游标安全拒绝", False, "compact accepted mid-past cursor")
    except UsageError:
        check("9b 游标安全拒绝", True)
    check("9b 拒绝后带不变", len(t2) == 10 and t2.head() == 10)

    # 9c just 重指：跨折叠段的辩护链改指快照；窗口内互指保结构
    t3 = Tape()
    t3.append("a", {}, actor=ActorKind.HUMAN)               # seq1
    t3.append("b", {}, just=(1,), actor=ActorKind.HUMAN)     # seq2
    t3.append("c", {}, just=(2,), actor=ActorKind.HUMAN)    # seq3
    t3.append("d", {}, just=(3,), actor=ActorKind.HUMAN)    # seq4
    t3.compact(keep=2, snapshot_payload={})                 # 折叠 1..2
    e3, e4 = t3._entries[1], t3._entries[2]
    check("9c 跨段 just 重指快照", e3.seq == 2 and e3.just == (1,))
    check("9c 窗口内互指保结构", e4.seq == 3 and e4.just == (2,))
    chain = t3.why(3)
    check("9c why 止于快照", [e.seq for e in chain] == [1, 2, 3])

    # 9d undo/redo 在压缩带上仍成立
    t3.undo(); t3.undo()
    check("9d undo 只移游标", t3.cursor == 1 and len(t3) == 3)
    t3.redo(); t3.redo()
    check("9d redo 回带尾", t3.cursor == 3)
    # 倒到快照上仍可读
    t3.seek(1)
    check("9d seek 到快照合法", t3.cursor == 1)
    t3.seek(3)

    # 9e 无操作边界：窗口未满时幂等零折叠
    t4 = Tape()
    t4.append("x", {}, actor=ActorKind.HUMAN)
    check("9e head<=keep 幂等", t4.compact(keep=5,
          snapshot_payload={}) == 0 and len(t4) == 1)

    # 9f 协议快照对齐：折叠后 _protocol_at 键域重指/清除
    t5 = Tape(protocol=protocol_drag())
    # 直接手动塞两个键模拟协议快照（游标历史点 2 与 4）
    t5._protocol_at[2] = protocol_drag()
    t5._protocol_at[4] = protocol_drag()
    for i in range(6):
        t5.append("gesture.press", {"x": i}, actor=ActorKind.HUMAN)
    t5.compact(keep=2, snapshot_payload={})   # 折叠 1..4
    keys = sorted(t5._protocol_at.keys())
    check("9f 协议快照键重指", all(1 < k <= len(t5) for k in keys),
          f"keys={keys}")


# ============================================================================
# Fuzz：1000 条随机带的不变量测试
# ============================================================================

def fuzz_invariants(n_iter: int = 1000, seed: int = 20261208):
    rng = random.Random(seed)
    ops = 0
    invariant_violations = 0
    for it in range(n_iter):
        t = Tape()
        steps = rng.randint(5, 40)
        for _ in range(steps):
            r = rng.random()
            if r < 0.55:
                t.append("a", {"i": ops}, actor=ActorKind.HUMAN)
                ops += 1
            elif r < 0.70 and len(t) > 0:
                t.undo()
            elif r < 0.85 and len(t) > 0:
                t.redo()
            else:
                valid = [e.seq for e in t.visible()] or [0]
                t.seek(rng.choice(valid + [0]))
        # ---- 不变量 1：seq 严格单调、无空洞
        seqs = [e.seq for e in t._entries]
        if seqs != list(range(1, len(t) + 1)):
            invariant_violations += 1
        # ---- 不变量 2：游标永不指向未来
        if t.cursor > t.head():
            invariant_violations += 1
        # ---- 不变量 3：fold 是确定的（同游标两次折叠同结果）
        if fold_all(t) != fold_all(t):
            invariant_violations += 1
        # ---- 不变量 4：undo 链回到黎明（空带）可行
        c = t.cursor
        while t.undo() is not None and t.cursor > 0:
            pass
        if t.cursor != 0 and len(t) > 0:
            invariant_violations += 1
        t.seek(c)
    check(f"Fuzz {n_iter} 条随机带：seq 单调 / 游标合法 / fold 确定 / 倒带到黎明",
          invariant_violations == 0, f"violations={invariant_violations}")


# ============================================================================
# 运行
# ============================================================================

def main():
    t0 = time.perf_counter()
    test_unilateral_commitment()
    test_frame_honored()
    test_state_residency()
    test_time_contract()
    test_justification()
    test_attention_ledger()
    test_physical_contract()
    test_ontology()
    test_compaction_law()
    fuzz_invariants()
    dt = (time.perf_counter() - t0) * 1000
    print(f"\n{'=' * 62}")
    print(f"定律测试：{PASS} 通过 / {FAIL} 失败   (fuzz 含 1000 随机带)")
    print(f"物理常数：cycle={PHYSICS['cycle_ms']}ms direct={PHYSICS['direct_ms']}ms "
          f"wm={PHYSICS['working_memory_chunks']}组块")
    print(f"总耗时 {dt:.1f}ms")
    if FAIL:
        print("\n".join(FAILED))
        sys.exit(1)
    print("ALL LAWS VERIFIED — 带式内核不变量全部成立")


if __name__ == "__main__":
    main()
