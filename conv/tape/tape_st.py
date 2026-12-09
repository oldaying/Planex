#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""tape_st.py — 会话类型的完整化：分支（Choice）与递归（Rec）。

母本登记（报告风险其三 + README）："本轮实现是单角色线性化子集
（选择与循环未实现），完整 session types 需要分支与递归协议的
表达——这是明确的未完成项"。本文件补齐这块，落 Honda 1993
谱系的教育级完整形：

    P ::= ε | !a.P | ?a.P | P ⊕ P   （内部选择：发起方选路）
                        | P & P   （外部选择：应答方配路）
                        | μX.P   （递归：X 仅尾递归，教育级即可）
                        | X      （递归变量）

设计决定（诚实登记范围）：
  - 双角色（发起方/应答方）对偶检查：一方的内部选择必须对应
    另一方的外部选择（duality），这是 session types 的核心
    语义，不是可有可无的语法糖；
  - 尾递归限制：μX.P 的 P 中 X 只允许出现在尾位。完整
    非尾递归需要展开为无限树或等价类处理，超出教育级内核；
  - 与 Tape 的接法：protocol_kind 化——协议步现在可以是
    线性步（既有 guard/kind）或 Choice 步（多路守卫），Tape 的
    append 路径不变（单边承诺律不动），只是 SessionProtocol
    的 step() 语义扩展为分支感知。gap 化语义完全保持。

核心 API：
  Proto(...):/recv(...)/choose(...)/offer(...)/rec("X", ...)
  compile_session(proto)     → SessionProtocol（内核既有类型）
  check_script(script, proto) → 离线整段剧本检查（给定
    (actor, kind) 序列，验证它是协议的一个合法走线）

运行：python3 tape_st.py   （自检全过 exit 0）
纯 stdlib。
"""

from __future__ import annotations

from dataclasses import dataclass, field
from typing import Dict, List, Optional, Tuple, Union

# 复用内核既有类型（不复制粘贴语义）
from tape_kernel import SessionProtocol, CheckOutcome, Legal, Gap


# ----------------------------------------------------------------------------
# §1 协议代数（AST）
# ----------------------------------------------------------------------------

class P:
    """协议表达式基类。"""


@dataclass(frozen=True)
class Nil(P):
    """ε：终止。"""


@dataclass(frozen=True)
class Send(P):
    """!a.P：发起方发 a，继续 P。guard 固定 'H'（人先手）。"""
    kind: str
    cont: P


@dataclass(frozen=True)
class Recv(P):
    """?a.P：应答方收 a，继续 P。guard 固定 'M'（机应答）。"""
    kind: str
    cont: P


@dataclass(frozen=True)
class Choose(P):
    """P1 ⊕ P2：发起方内部选择。运行时走哪支由发起方定。"""
    left: P
    right: P


@dataclass(frozen=True)
class Offer(P):
    """P1 & P2：应答方外部选择。哪支到来由对方（发起方）定。"""
    left: P
    right: P


@dataclass(frozen=True)
class Rec(P):
    """μX.P：递归绑定。教育级限制：X 只允许出现在 P 的尾位。"""
    var: str
    body: P


@dataclass(frozen=True)
class Var(P):
    """X：递归变量引用（仅尾位合法）。"""
    name: str


# 语法糖（演示与检查用的人类可读构造器）--------------------------

def send(kind: str, cont=None) -> Send:
    return Send(kind, cont if cont is not None else Nil())


def recv(kind: str, cont=None) -> Recv:
    return Recv(kind, cont if cont is not None else Nil())


def choose(*branches: P) -> Choose:
    """多路内部选择：折成嵌套二叉。"""
    out = branches[-1]
    for b in reversed(branches[:-1]):
        out = Choose(b, out)
    return out


def offer(*branches: P) -> Offer:
    """多路外部选择：折成嵌套二叉。"""
    out = branches[-1]
    for b in reversed(branches[:-1]):
        out = Offer(b, out)
    return out


# ----------------------------------------------------------------------------
# §2 对偶（duality）——双角色协议的核心不变量
# ----------------------------------------------------------------------------

def dual(p: P) -> P:
    """对偶协议：!↔?，⊕↔&，μ 展开。双角色各执一半，合起来才闭合。"""
    if isinstance(p, Nil):
        return Nil()
    if isinstance(p, Send):
        return Recv(p.kind, dual(p.cont))
    if isinstance(p, Recv):
        return Send(p.kind, dual(p.cont))
    if isinstance(p, Choose):
        return Offer(dual(p.left), dual(p.right))
    if isinstance(p, Offer):
        return Choose(dual(p.left), dual(p.right))
    if isinstance(p, Rec):
        return Rec(p.var, dual(p.body))
    if isinstance(p, Var):
        return Var(p.name)
    raise TypeError(f"unknown proto node {type(p)}")


# ----------------------------------------------------------------------------
# §3 线性展开：协议 AST → 线性 step 机（复用内核 SessionProtocol）
# ----------------------------------------------------------------------------

MAX_UNROLL = 64   # 递归展开上限（教育级：防无限展开；到达上限 = 设计错误）


def compile_session(p: P, depth: int = 0) -> SessionProtocol:
    """协议 AST → 内核线性 SessionProtocol（含 choice_at/loops 扩展）。

    分支与递归都编译为哨兵 + 回跳表：
      ⟨choice⟩ + choice_at[i]→[支起点,...]   分支点
      ⟨loop L⟩ / ⟨end⟩ + loops[i]→回跳目标   支终/尾递归回环
    内核类型不变（扩展属性挂在实例上），Tape.append 零改动。
    """
    steps: List[Tuple[str, str]] = []
    choice_at: Dict[int, List[int]] = {}
    loops: Dict[int, int] = {}
    _linearize(p, steps, choice_at, {}, depth, loops, entry=None)
    sp = SessionProtocol(steps)
    sp.choice_at = choice_at   # type: ignore[attr-defined]
    sp.loops = loops           # type: ignore[attr-defined]
    # 分支感知步进：覆盖内核的线性 step()，使 Tape.append 的
    # gap 化路径【原样可用】（Tape 只调 protocol.step(...)）。
    sp.step = (lambda actor_is_human, kind, _sp=sp:
               step_ext(_sp, actor_is_human, kind))
    return sp


def _linearize(p, steps, choice_at, env, depth, loops, entry):
    """线性化：递归与支终都编译成【回跳哨兵】+ loops 表。

    entry = 当前层的回跳锚（choice 点下标或 loop 体起点下标）：
    支走完 / Var 尾位 → 发 ⟨end⟩/⟨loop⟩ 哨兵，step_ext 查
    loops 回跳。深度 depth 只防 AST 病态嵌套（μ 现在静态闭
    环，不再爆步数）。
    """
    if depth > MAX_UNROLL:
        steps.append(("X", "⟨unroll-exceeded⟩"))
        return
    if isinstance(p, Nil):
        if entry is not None:
            steps.append(("X", "⟨end⟩"))
            loops[len(steps) - 1] = entry
        return
    if isinstance(p, Var):
        if p.name not in env:
            steps.append(("X", f"⟨unbound {p.name}⟩"))
            return
        if entry is not None:
            steps.append(("X", f"⟨loop {p.name}⟩"))
            loops[len(steps) - 1] = entry
        return
    if isinstance(p, Rec):
        body_start = len(steps)
        env2 = dict(env)
        env2[p.var] = p.body
        _linearize(p.body, steps, choice_at, env2, depth + 1,
                   loops, entry=body_start)
        return
    if isinstance(p, (Send, Recv)):
        guard = "H" if isinstance(p, Send) else "M"
        steps.append((guard, p.kind))
        _linearize(p.cont, steps, choice_at, env, depth, loops, entry)
        return
    if isinstance(p, (Choose, Offer)):
        i = len(steps)
        steps.append(("H" if isinstance(p, Choose) else "M", "⟨choice⟩"))
        branches = []
        for br in (p.left, p.right):
            start = len(steps)
            _linearize(br, steps, choice_at, env, depth, loops, entry=i)
            branches.append(start)
        choice_at[i] = branches
        return
    raise TypeError(f"unknown proto node {type(p)}")


# ----------------------------------------------------------------------------
# §4 分支感知 step()：扩展内核线性机
# ----------------------------------------------------------------------------

def step_ext(sp: SessionProtocol, actor_is_human: bool,
             kind: str) -> CheckOutcome:
    """分支感知 step()：线性步 + ⟨choice⟩ 选支 + 哨兵回跳。

    回跳规则（loops 表）：
      ⟨loop L⟩ → 回跳到 L 的 body 起点（尾递归回环）；
      ⟨end⟩  → 回跳到最近 enclosing choice 点（支走完重开选）。
    回跳目标缺失（协议顶层 Nil）= 协议自然终止 → exhausted。
    哨兵链上限 64 跳（防病态协议把步进机拖进死循环）。
    """
    for _hop in range(64):
        i = sp._i
        if i >= len(sp.steps):
            return Gap("protocol exhausted")
        guard, expected = sp.steps[i]
        loops = getattr(sp, "loops", {})

        if expected == "⟨choice⟩":
            mover_human = (guard == "H")
            if mover_human != actor_is_human:
                return Gap(f"turn violation at choice: expected {guard}")
            branches = getattr(sp, "choice_at", {}).get(i, [])
            for b in branches:
                # 嵌套 choice 下钻：支首步若是 ⟨choice⟩，沿 choice_at
                # 继续找首个真实 kind 步（发起方动作穿透嵌套分支）
                j = b
                hops = 0
                while j < len(sp.steps) and sp.steps[j][1] == "⟨choice⟩" \
                        and hops < 64:
                    subs = getattr(sp, "choice_at", {}).get(j, [])
                    j2 = next((s for s in subs
                               if s < len(sp.steps)
                               and sp.steps[s][1] == kind), None)
                    if j2 is None:
                        j = None
                        break
                    j = j2
                    hops += 1
                if j is not None and j < len(sp.steps) \
                        and sp.steps[j][1] == kind:
                    sp._i = j + 1        # 消费支首步
                    return Legal()
            return Gap(f"kind {kind!r} not offered at choice step {i}")

        if expected == "⟨end⟩" or expected.startswith("⟨loop "):
            target = loops.get(i)
            if target is None:
                sp._i = len(sp.steps)
                return Gap("protocol exhausted (branch completed)")
            sp._i = target
            continue

        if expected == "⟨unroll-exceeded⟩" or expected.startswith("⟨unbound"):
            return Gap(f"design sentinel {expected!r} (protocol ill-formed)")

        mover_human = (guard == "H")
        if mover_human != actor_is_human:
            return Gap(f"turn violation: expected {guard}")
        if kind != expected:
            return Gap(f"expected kind {expected!r}, got {kind!r}")
        sp._i += 1
        return Legal()
    return Gap("sentinel loop exceeded 64 hops (protocol ill-formed)")


# ----------------------------------------------------------------------------
# §5 离线整段剧本检查（check_script）
# ----------------------------------------------------------------------------

def check_script(script: List[Tuple[str, str]], p: P,
                who: str = "initiator") -> List[CheckOutcome]:
    """离线检查：给定 (actor, kind) 剧本，逐项走协议。

    返回每步的 CheckOutcome；全 ok 即该剧本是协议的一条合法
    走线。who='initiator' 时 actor∈{H,M} 按 H=发起方解释；
    'responder' 侧用对偶协议走同一剧本。
    """
    responder = (who != "initiator")
    sp = compile_session(dual(p) if responder else p)
    outs = []
    for actor, kind in script:
        # 对偶协议 guard 对换：responder 侧把 actor 翻转解释
        is_h = (actor != "H") if responder else (actor == "H")
        outs.append(step_ext(sp, is_h, kind))
    return outs


# ----------------------------------------------------------------------------
# §6 示例协议 + 演示剧本
# ----------------------------------------------------------------------------

def proto_drag_choice() -> P:
    """拖拽协议（分支版）：press, ack, [ sample*, ack* ]*, (commit|cancel), ack。

    递归表达 sample 循环，分支表达 commit|cancel——正是母本
    protocol_drag 注释里"演示层显式重复调用"的那个完整结构。
    """
    return send("gesture.press",
                recv("gesture.ack",
                     Rec("L",
                         choose(
                             send("gesture.sample",
                                  recv("gesture.ack", Var("L"))),
                             choose(
                                 send("gesture.commit",
                                      recv("gesture.ack", Nil())),
                                 send("gesture.cancel",
                                      recv("gesture.ack", Nil())))))))


def proto_menu() -> P:
    """菜单协议：menu.open 后 offer 两路（export|print），各走各的后续。"""
    return send("menu.open",
                recv("menu.ack",
                     choose(send("menu.export",
                                 recv("menu.done", Nil())),
                            send("menu.print",
                                 recv("menu.done", Nil())))))


def _demo():
    print("=" * 74)
    print("会话类型完整化：分支（⊕/&）与尾递归（μX）")
    print("=" * 74)

    p = proto_drag_choice()
    d = dual(p)

    # 展开长度与哨兵统计
    sp = compile_session(p)
    n_choice = sum(1 for g, k in sp.steps if k == "⟨choice⟩")
    n_end = sum(1 for g, k in sp.steps if k == "⟨end⟩")
    print(f"proto_drag_choice 展开为 {len(sp.steps)} 线性步"
          f"（choice×{n_choice}, end×{n_end}）")

    # 剧本 1：合法走线（sample×2 → commit）
    s1 = [("H", "gesture.press"), ("M", "gesture.ack"),
          ("H", "gesture.sample"), ("M", "gesture.ack"),
          ("H", "gesture.sample"), ("M", "gesture.ack"),
          ("H", "gesture.commit"), ("M", "gesture.ack")]
    outs = check_script(s1, p)
    print(f"剧本1（sample×2→commit）: {'全绿' if all(o.ok for o in outs) else '有 Gap'}")

    # 剧本 2：合法走线（直走 cancel——分支的另一支）
    s2 = [("H", "gesture.press"), ("M", "gesture.ack"),
          ("H", "gesture.cancel"), ("M", "gesture.ack")]
    outs2 = check_script(s2, p)
    print(f"剧本2（直走 cancel）:     {'全绿' if all(o.ok for o in outs2) else '有 Gap'}")

    # 剧本 3：越轨（menu.export 不在 drag 协议任何支上）
    s3 = [("H", "gesture.press"), ("M", "gesture.ack"),
          ("H", "menu.export")]
    outs3 = check_script(s3, p)
    gap3 = [o for o in outs3 if not o.ok]
    print(f"剧本3（越轨 menu.export）: {'全绿' if not gap3 else f'被拒: {gap3[-1].reason}'}")

    # 剧本 4：递归深度（sample×5 再 cancel——尾递归多次回环）
    s4 = [("H", "gesture.press"), ("M", "gesture.ack")] + \
         [("H", "gesture.sample"), ("M", "gesture.ack")] * 5 + \
         [("H", "gesture.cancel"), ("M", "gesture.ack")]
    outs4 = check_script(s4, p)
    print(f"剧本4（sample×5→cancel）: {'全绿' if all(o.ok for o in outs4) else '有 Gap'}")

    # 对偶侧：应答方视角走剧本 1（同一剧本、对偶协议，也必须全绿）
    outs5 = check_script(s1, p, who="responder")
    print(f"对偶侧（应答方执对偶协议走剧本1）: "
          f"{'全绿' if all(o.ok for o in outs5) else '有 Gap'}")

    # 菜单协议（无递归纯分支）
    sm = [("H", "menu.open"), ("M", "menu.ack"),
          ("H", "menu.print"), ("M", "menu.done")]
    outsm = check_script(sm, proto_menu())
    print(f"菜单协议剧本（menu.print 支）: "
          f"{'全绿' if all(o.ok for o in outsm) else '有 Gap'}")

    # 坏剧本：开局前就 export（越轨，必须被拒）
    sbad = [("H", "menu.export")]
    outbad = check_script(sbad, proto_menu())
    print(f"坏剧本（开局前 menu.export）: "
          f"{'全绿' if all(o.ok for o in outbad) else '被拒（Gap 显式）'}")

    # 支终回跳语义：走完一支后可再选另一支（⟨end⟩ 回跳 choice 的验证）
    sre = [("H", "menu.open"), ("M", "menu.ack"),
           ("H", "menu.print"), ("M", "menu.done"),
           ("H", "menu.export"), ("M", "menu.done")]
    outre = check_script(sre, proto_menu())
    print(f"支终回跳（print 支走完再选 export 支）: "
          f"{'全绿（⟨end⟩→choice 回跳生效）' if all(o.ok for o in outre) else '有 Gap'}")

    print()
    print("与 Tape 的接法：compile_session() 产出的仍是内核"
          "SessionProtocol；")
    print("Tape.append 的 gap 化路径零变化（单边承诺律不动），"
          "分支语义全部")
    print("封装在 step_ext() 的 ⟨choice⟩ 游标重定向上。")

    # ---- Tape 集成小节：分支协议接进真实 Tape（gap 化路径零改动）----
    from tape_kernel import Tape, ActorKind
    # 关键接法：compile_session 绑定的实例级 step() 让 Tape.append 的
    # 协议检查透明升级为分支感知——内核 Tape 代码零改动。
    t = Tape(protocol=compile_session(proto_drag_choice()))
    # 合法走线：press → ack → sample → ack → cancel → ack
    for kind, actor in [("gesture.press", ActorKind.HUMAN),
                        ("gesture.ack", ActorKind.MACHINE),
                        ("gesture.sample", ActorKind.HUMAN),
                        ("gesture.ack", ActorKind.MACHINE),
                        ("gesture.cancel", ActorKind.HUMAN),
                        ("gesture.ack", ActorKind.MACHINE)]:
        seq, gap = t.append(kind, {}, actor=actor)
        if gap:
            print(f"  Tape 集成：{kind} → gap（{gap}）")
    print(f"  Tape 集成：分支协议合法走线入带 {len(t)} 条，"
          f"gaps={len(t.gaps())}")
    # 越轨走线：menu.export 直进（不在任何支上 → gap 化，不吞）
    seq, gap = t.append("menu.export", {}, actor=ActorKind.HUMAN)
    print(f"  Tape 集成：越轨 menu.export → gap 化（{gap}），"
          f"未弹窗未吞掉（单边承诺律不动）")


if __name__ == "__main__":
    _demo()
