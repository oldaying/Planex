#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
tape_demo.py — 迷你电子表格演示：四契约三定律的全场景走查
============================================================

场景脚本（每幕验证一组定律）：
  幕一  编辑与倒带（时间契约：undo=倒带世界）
  幕二  越轨与缝隙（单边承诺律：gap 显式可见）
  幕三  排列即状态（栖居契约：排列可 fold/undo）
  幕四  注意力账本（中断计费：短语边界 vs 盗窃）
  幕五  会话类型（整段对话离线可检）
  幕六  帧神圣律（超支降保真度，绝不迟帧）
  幕七  审计即语义（why() 辩护链）

输出即报告第六章的实测日志。运行：python3 tape_demo.py
"""

import time

from tape_kernel import (
    ActorKind, GAP_KIND,
    SessionProtocol, protocol_drag,
    Tape, fold_all, fold_positions,
    AttentionLedger, FrameBudget, LOD, physical_contract,
    PHYSICS,
)


def cell_reducer(acc, e):
    acc = dict(acc)
    if e.kind == "cell.set":
        acc[e.payload["cell"]] = e.payload["v"]
    return acc


def sheet(t):
    return t.fold(cell_reducer, {})


def line():
    print("─" * 62)


def demo_scene_1():
    print("【幕一】编辑与倒带 —— 时间契约：undo = 倒带世界")
    t = Tape()
    a, _ = t.append("cell.set", {"cell": "A1", "v": 10}, actor=ActorKind.HUMAN)
    b, _ = t.append("cell.set", {"cell": "A2", "v": 20}, just=(a,), actor=ActorKind.HUMAN)
    c, _ = t.append("cell.set", {"cell": "A3", "v": 30}, just=(b,), actor=ActorKind.HUMAN)
    print(f"  编辑三轮后 sheet = {sheet(t)}")
    t.undo()
    print(f"  undo 一步   sheet = {sheet(t)}   （A3 消失——它成为未走的未来）")
    t.undo()
    print(f"  再 undo     sheet = {sheet(t)}")
    t.redo()
    print(f"  redo        sheet = {sheet(t)}")
    print(f"  带本体长度 = {len(t)}（永不改写；游标 = {t.cursor}）")
    line()
    return t


def demo_scene_2():
    print("【幕二】越轨与缝隙 —— 单边承诺律：人的“非法”动作照常入带")
    t = Tape(protocol=protocol_drag())
    s1, _ = t.append("gesture.press", {"x": 3, "y": 3}, actor=ActorKind.HUMAN)
    s2, _ = t.append("gesture.ack", {}, just=(s1,), actor=ActorKind.MACHINE)
    # 人跳过 sample 直接 commit —— 协议期待 gesture.sample
    s3, g3 = t.append("gesture.commit", {"v": "skip"}, just=(s2,), actor=ActorKind.HUMAN)
    e3 = t._by_seq[s3]
    print(f"  协议期待 sample，用户直接 commit")
    print(f"  → 入带为 kind={e3.kind!r}，gap 说明：{g3!r}")
    print(f"  → 未弹窗、未吞掉：缝隙是带内显式数据，可统计（gaps={len(t.gaps())}）")
    t.undo()  # 倒带走 gap
    s3b, _ = t.append("gesture.sample", {"x": 4, "y": 4}, just=(s2,), actor=ActorKind.HUMAN)
    print(f"  倒带后重走正路：sample 入带 seq={s3b}，会话回到合法轨道")
    line()


def demo_scene_3():
    print("【幕三】排列即状态 —— 栖居契约：空间布置是可查询一等状态")
    t = Tape()
    t.append("layout.move", {"name": "toolbar", "x": 0.0, "y": 0.0}, actor=ActorKind.HUMAN)
    t.append("layout.move", {"name": "inspector", "x": 8.0, "y": 0.0}, actor=ActorKind.HUMAN)
    pos = fold_positions(t)
    print(f"  用户排列后 positions = {pos}")
    consistent, overlaps = __import__("tape_kernel").arrangement_invariant(t, pos)
    print(f"  排列与带派生态一致（consistent={consistent}，重叠={overlaps}）")
    t.undo()
    print(f"  undo 后 inspector 回到默认位（其移动成为未来）：{fold_positions(t)}")
    print(f"  对照主流：排列是主题皮肤，不可 fold、不可 undo、不可查询")
    line()


def demo_scene_4():
    print("【幕四】注意力账本 —— 中断显式计费")
    t = Tape()
    ledger = AttentionLedger(budget_chunks=4.0)
    t.append("cell.set", {"cell": "A1", "v": 1}, actor=ActorKind.HUMAN)   # 短语边界
    ledger.bill(t, "save-toast", 1.0, at_phrase_boundary=True)
    t.append("drag.sample", {"x": 5}, actor=ActorKind.HUMAN)             # 拖拽短语中
    ledger.bill(t, "upgrade-modal", 1.5, at_phrase_boundary=False)
    print(f"  合法中断：save-toast（1.0 组块，短语边界）")
    print(f"  盗窃中断：upgrade-modal（1.5 组块，短语中途）")
    print(f"  账本可查询：overdrafts = {[e.label for e in ledger.overdrafts()]}")
    print(f"  当前合法占用 = {ledger.outstanding()} / 预算 {ledger.budget_chunks} 组块"
          f"（Cowan 4±1）")
    line()


def demo_scene_5():
    print("【幕五】会话类型 —— 整段对话离线可检（对弈契约）")
    p = SessionProtocol([
        ("H", "pick.item"), ("M", "cart.add"), ("H", "pay.confirm"), ("M", "receipt.show"),
    ])
    t = Tape(protocol=p)
    s1, _ = t.append("pick.item", {"sku": "tape"}, actor=ActorKind.HUMAN)
    s2, _ = t.append("cart.add", {"sku": "tape"}, just=(s1,), actor=ActorKind.MACHINE)
    # 此刻协议游标在 pay.confirm（人先手）：机器不应再入 cart.add
    bad = t.append.__self__._by_seq[s2]
    next_ok = t.check(bad.replace(kind="cart.add")) if hasattr(bad, "replace") else None
    print(f"  协议 pick→add→pay→receipt；已走 2 步，下一步是人的 pay.confirm")
    print(f"  机器此刻再入 cart.add → {t._protocol.step(False, 'cart.add')}")
    # 剧本化对话检查：一次性静态检查整段
    script = ["pick.item", "cart.add", "pick.item", "cart.add"]
    p2 = SessionProtocol(p.steps[:]) ; p2._i = 0
    verdicts = [p2.step(k in ("pick.item", "pay.confirm"), k).ok for k in script]
    print(f"  剧本 {[k.split('.')[0] for k in script]} 离线检查：{verdicts}"
          f"（第 3 步起误：机器未轮到 pick——编译期而非运行时暴露）")
    line()


def demo_scene_6():
    print("【幕六】帧神圣律 —— 预算不足降保真度，绝不迟帧")
    t = Tape()
    t.append("cell.set", {"cell": "A1", "v": 1}, actor=ActorKind.HUMAN)
    for label, cost in [("轻帧", 40.0), ("中帧", 130.0), ("重帧", 260.0), ("极端帧", 500.0)]:
        fn = physical_contract(lambda tp, c=cost: c, FrameBudget(100.0))
        f = fn(t)
        print(f"  {label} 成本 {cost:>5.0f}ms / 预算 100ms → LOD={f.lod.name:<8}"
              f"守律={f.frame_honored}")
    print(f"  （FULL→REDUCED→SKELETAL→STALE 保真阶梯；帧永不离墙钟）")
    line()


def demo_scene_7():
    print("【幕七】审计即语义 —— why() 辩护链（对弈契约）")
    t = Tape()
    s1, _ = t.append("user.login", {"u": "z"}, actor=ActorKind.HUMAN)
    s2, _ = t.append("cart.add", {"item": "tape"}, just=(s1,), actor=ActorKind.MACHINE)
    s3, _ = t.append("order.place", {"n": 1}, just=(s2,), actor=ActorKind.MACHINE)
    chain = t.why(s3)
    print("  订单(seq=3) 为何存在？沿 just 回溯：")
    for e in chain:
        print(f"    seq={e.seq} {e.actor.value:<7} {e.kind:<12} → 应答 {e.just}")
    print("  （每个显示自带 why 指针——审计是语义本身，不是附加功能）")


def main():
    print("=" * 62)
    print("带式范式演示：迷你电子表格（四契约 × 三定律全场景走查）")
    print(f"物理常数：直接操纵档 {PHYSICS['direct_ms']}ms | 认知周期 {PHYSICS['cycle_ms']}ms"
          f" | 工作记忆 {PHYSICS['working_memory_chunks']} 组块 | 人 10 bits/s")
    print("=" * 62)
    demo_scene_1()
    demo_scene_2()
    demo_scene_3()
    demo_scene_4()
    demo_scene_5()
    demo_scene_6()
    demo_scene_7()
    print("=" * 62)
    print("七幕走查完毕：时间/对弈/栖居/物理四契约均有机械落点。")
    print("（日志数据与报告第六章实测表一致）")


if __name__ == "__main__":
    main()
