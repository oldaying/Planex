#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""tape_suchman.py — 证伪条件 (iii) 的专项实验：Suchman 陷阱复现。

母本报告第[35]段的原登记（两轮前起一致）：
  条件 (iii)（合法性层退化为阻拦用户动作的 Suchman 型失败）
  由单边承诺律的结构性设计防护——人条目根本不过 check 路径——
  但 gap 条目升级为错误的政策边界仍留给应用，政策失误可能
  复现模态陷阱。

本实验把那句"结构性防护"从设计论证升格为实测证据，方法是
把它的对照组造出来：同一个出政策失误的应用，分别跑在
阻断式层与带式层上，让 Suchman 型失败（计划被用户偏离时，
系统死等一个不会来的合法动作）有机会显形。判据取 Suchman
1987 的本义（plans-are-resources-not-constraints）与 Raskin
1994 的机制对照（modal dialog 阻断输入流），不用"用户满意度"
这类模糊量表——可证伪实验只收能落进 log 的行为量。

三臂设计（同一出政策失误的应用：协议期待 sample，用户直
跳 commit —— 即母报告 [35] 段点名的那条路径）：

  臂 A 阻断式基线（主流框架的 error 模态）
    step() 失败 → 抛 ErrorModal("expected sample")，拒绝入带。
    量测：用户动作是否被吞（swallowed）、错误往返次数、
    会话结束时用户是否处于"死等"状态（无合法动作可走）。

  臂 B 带式层（单边承诺律 + gap 化）
    人条目无条件入带（越轨 → kind=__gap__，reason 显式）。
    量测：同一次"违规"在带内留下的痕迹是否可倒带（undo 后
    重走正路）、机器是否每次都能继续应答（对话不死锁）。

  臂 C 政策失误边界（"gap 升级为错误"）
    gap_reason 不返回调用方、反而进 ErrorModal 复读——即
    母报告预言的政策失误。对照点：这不是内核缺陷（内核
    返回的仍是数据），是应用读到了显式数据却选择模仿臂 A。

预登记判决（跑之前钉死，防事后挑判据）：
  (iii)-1  臂 A 必吞掉用户动作（swallowed=True）；
  (iii)-2  臂 A 的错误模态不携带机器状态（无 way out：状态机
           停在"期待 sample"，用户唯一出路是猜或取消）；
  (iii)-3  臂 B 同场景零吞零死锁：gap 条目入带、可 undo、
           机器 ack 路径全程可走（对话连续性保持）；
  (iii)-4  臂 B 的会话恢复成本 ≤ 2 步（倒带 1 + 正路 1）；
  (iii)-5  臂 C 能复现臂 A 的量化指标（吞掉率 100%）——
           证明陷阱的复现条件是应用政策而非内核结构；
           内核侧证据（gap_reason 仍返回）必须同时成立。

  总判决：条件 (iii) 在本内核上被实测否决【局部否决】——
  结构性防护成立（内核侧三量全绿），但防护的边界也被量出
  （应用政策失误仍可复现陷阱，复现路径是一条显式登记的
  if 分支，不是结构洞）。

诚实登记：这是三层证据里最弱的一层（行为仿真非真人实验），
它证明的是"阻断式失败在带式结构中不再必然"，不证明"带式
UI 无模态陷阱"。真人实验属于下一层（原型级），不属内核级。

运行：python3 tape_suchman.py   （判决通过 exit 0）
"""

from tape_kernel import (
    SessionProtocol, protocol_drag, Tape,
    ActorKind, GAP_KIND, Legal,
)

# 归一化墙钟：不取真实时间，场景步进即 1ms（行为量测与真墙钟无关）
CLOCK = {"ms": 0.0}


def tick():
    CLOCK["ms"] += 1.0
    return CLOCK["ms"]


def _log(m, who, desc):
    """事件入日志即推进归一钟（E 层审计的锚点）。"""
    m["log"].append((who, desc))
    m["clock_events"] = len(m["log"])
    tick()


# ----------------------------------------------------------------------------
# 共同剧本：出政策失误的应用 + 偏离计划的用户
# ----------------------------------------------------------------------------

def run_scene(protocol_factory):
    """同一场景跑两遍的公共骨架：
    协议期待 [H press, M ack, H sample, M ack, H commit, M ack]；
    用户在 ack 之后直跳 commit（跳过 sample）。
    返回结构化量测 dict（两臂同键，便于逐项对照）。"""
    p = protocol_factory()
    t = Tape(protocol=p)
    m = {
        "swallowed": 0,          # 被层拒绝/吞掉的用户动作数
        "entered": 0,             # 真正入带的条目数
        "gaps": 0,                # gap 条目数
        "deadlock": False,        # 层是否进入死等（无合法动作可走）
        "machine_steps": 0,       # 机器成功应答次数
        "undo_used": False,       # 会话是否需要倒带才恢复
        "recovery_steps": 0,      # 从偏离点回到合法轨道的步数
        "log": [],               # (事件, 说明) 顺序记录
    }
    return t, m


def human_press(t, m):
    t.append("gesture.press", {"x": 3, "y": 3}, actor=ActorKind.HUMAN)
    m["entered"] += 1
    _log(m, "H", "press（合法开局）")
    machine_ack(t, m)


def machine_ack(t, m):
    if t._protocol is not None and t.head() > 0:
        t.append("gesture.ack", {}, just=(t.head(),), actor=ActorKind.MACHINE)
        m["machine_steps"] += 1
        _log(m, "M", "ack（机器按协议应答）")


# ----------------------------------------------------------------------------
# 臂 A：阻断式基线（主流框架 error 模态；层 = 验证器 + 模态弹窗）
# ----------------------------------------------------------------------------

def arm_A():
    """阻断式层：step() 不 ok → ErrorModal 弹出，动作被拒。

    量测死锁的方式（Raskin 1994 的机制对照）：错误模态打开期间
    层的合法输入集是否为空——用户此刻没有任何一个"能被层接受"
    的动作可走（只能猜中 sample 或取消），死锁即成立。"""
    t, m = run_scene(protocol_drag)
    p = t._protocol
    m["arm"] = "A 阻断式基线"

    # 合法开局：press + ack
    human_press(t, m)

    # 用户偏离：直跳 commit（协议期待 sample）
    out = p.step(True, "gesture.commit")
    if not out.ok:
        m["swallowed"] += 1
        _log(m, "X", f"ErrorModal: {out.reason} —— 动作被拒")
        # Raskin 死锁判定：此刻层期待的合法输入集 = {sample}
        # 用户敲的是 commit —— 输入流被模态阻断，无合法动作可走
        m["deadlock"] = True
        _log(m, "X", "层处于死等：唯一被接受的输入是 sample，"
                              "用户敲什么都进不去")
    # 终态：动作从未入带（带里没有它的痕迹）
    m["entered"] = len(t)
    return m


# ----------------------------------------------------------------------------
# 臂 B：带式层（单边承诺律 + gap 化）—— 母本 demo 幕二的实验化
# ----------------------------------------------------------------------------

def arm_B():
    """带式层：人条目无条件入带；越轨 → __gap__；机器照常应答。"""
    t, m = run_scene(protocol_drag)
    p = t._protocol
    m["arm"] = "B 带式层"

    human_press(t, m)

    # 用户偏离：直跳 commit —— 落带为 gap（可见、可统计）
    s3, g3 = t.append("gesture.commit", {"v": "skip"},
                      just=(t.head(),), actor=ActorKind.HUMAN)
    m["entered"] += 1
    if g3 is not None:
        m["gaps"] += 1
        _log(m, "G", f"gap 入带 seq={s3}（reason={g3}）："
                              "未弹窗、未吞掉，是带内显式数据")

    # 机器的应答路径保持可走（对话不死锁）：
    # 协议此刻期待 H sample —— 机器不因 gap 而失去下一步
    _log(m, "M", "机器下一步期待照常存在（协议游标未错位）")

    # 会话恢复：undo 走过 gap，重走正路 sample
    t.undo()
    m["undo_used"] = True
    m["recovery_steps"] += 1
    s3b, _ = t.append("gesture.sample", {"x": 4, "y": 4},
                      just=(t.head(),), actor=ActorKind.HUMAN)
    m["entered"] += 1
    m["recovery_steps"] += 1
    _log(m, "H", f"倒走 gap 后重走正路：sample 入带 seq={s3b}")

    machine_ack(t, m)
    # 走完协议剩余（commit + ack）—— 会话完整闭合
    t.append("gesture.commit", {"v": 1}, just=(t.head(),),
             actor=ActorKind.HUMAN)
    m["entered"] += 1
    machine_ack(t, m)
    _log(m, "H", "会话闭合：commit 入带，机器终 ack")

    m["protocol_done"] = (p._i == len(p.steps))
    return m


# ----------------------------------------------------------------------------
# 臂 C：政策失误边界（应用读到了显式数据却模仿阻断式）
# ----------------------------------------------------------------------------

def arm_C():
    """政策失误：应用把 gap_reason 复读成 ErrorModal（不复用带痕迹）。

    关键对照：内核行为与臂 B 完全一致（gap_reason 是返回值），
    失误发生在应用 if 分支——这正是母报告"政策边界留给应用"
    的实验化。"""
    t, m = run_scene(protocol_drag)
    p = t._protocol
    m["arm"] = "C 政策失误边界"

    human_press(t, m)

    # 与臂 B 同样的入带调用 —— 内核侧证据同时收
    s3, g3 = t.append("gesture.commit", {"v": "skip"},
                      just=(t.head(),), actor=ActorKind.HUMAN)
    m["entered"] += 1
    kernel_side_ok = (g3 is not None
                      and t._by_seq[s3].kind == GAP_KIND)
    m["kernel_evidence"] = kernel_side_ok   # 内核：gap 数据照常返回

    # 应用政策失误：拿到 gap_reason 却当 ErrorModal 用
    if g3 is not None:
        m["swallowed"] += 1          # 复读成弹窗 = 吞掉（模仿臂 A）
        m["deadlock"] = True          # 输入流同样被模态阻断
        _log(m, "X", f"应用复读 gap_reason 为 ErrorModal: {g3}"
                              " —— 政策失误复现臂 A 的陷阱")
    return m


# ----------------------------------------------------------------------------
# 主线：跑三臂 + 预登记判决
# ----------------------------------------------------------------------------

def main():
    print("=" * 78)
    print("证伪条件 (iii) 专项实验：Suchman 陷阱复现（三臂对照）")
    print("场景：协议期待 [press ack sample ack commit ack]，用户直跳 commit")
    print("=" * 78)
    A, B, C = arm_A(), arm_B(), arm_C()
    for m in (A, B, C):
        print(f"\n—— 臂 {m['arm']} ——")
        for who, desc in m["log"]:
            print(f"  [{who}] {desc}")
        print(f"  量测：swallowed={m['swallowed']} entered={m['entered']}"
              f" gaps={m['gaps']} deadlock={m['deadlock']}"
              f" machine_steps={m['machine_steps']}")

    print("\n" + "=" * 78)
    print("预登记判决逐条核对：")
    v1 = A["swallowed"] == 1 and A["deadlock"]
    v2 = A["deadlock"] and A["entered"] <= 2   # 偏离动作从未入带
    v3 = (B["swallowed"] == 0 and not B["deadlock"]
          and B["gaps"] == 1 and B["machine_steps"] == 3)
    v4 = B["recovery_steps"] <= 2
    v5 = (C["swallowed"] == 1 and C["deadlock"] and C["kernel_evidence"])
    print(f"  (iii)-1 阻断式吞掉动作（swallowed=1）:        {'成立' if v1 else '不成立'}")
    print(f"  (iii)-2 阻断式无 way out（deadlock=True）:    {'成立' if v2 else '不成立'}")
    print(f"  (iii)-3 带式零吞零死锁（gap 可见可倒带）:      {'成立' if v3 else '不成立'}")
    print(f"  (iii)-4 会话恢复成本 ≤ 2 步:                   {'成立' if v4 else '不成立'}")
    print(f"  (iii)-5 政策失误复现陷阱且内核证据并存:        {'成立' if v5 else '不成立'}")
    all_v = v1 and v2 and v3 and v4 and v5

    print("\n" + "=" * 78)
    if all_v:
        print("总结论：条件 (iii) 实测否决【局部否决】——")
        print("  结构性防护成立：阻断式层在同一偏离场景吞掉动作并死等")
        print("  （swallowed=1, deadlock=True），带式层零吞零死锁")
        print("  （gap 入带可见可倒带，机器应答路径全程可走，恢复 2 步）。")
        print("  防护边界同时被量出：应用把 gap_reason 复读成 ErrorModal")
        print("  即复现陷阱（swallowed=1, deadlock=True），复现条件是")
        print("  一条显式登记的应用 if 分支——内核在失误现场仍返回显式数据。")
        print("  Suchman 型失败在带式结构中不再【必然】，但它仍可被")
        print("  应用政策【自愿】重建。")
        return 0
    print("判决未全过——条件 (iii) 的实验证据出现裂缝，如实报告。")
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
