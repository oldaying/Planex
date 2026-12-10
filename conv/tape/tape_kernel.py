#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
tape_kernel.py — 带式范式（Tape Paradigm）参考内核
=====================================================

第一性原理推导见报告《带式范式：理论推导与代码实现验证》。
本模块是该推导的可执行规格（executable specification）：

  唯一原语     Entry = {seq, kind, payload, just:[Seq], actor}
  本体         Tape  = append-only 交互历史 + 游标（现在）+ 投影钟
  显现         一切值 = fold(带[:游标], 投影钟)  —— 带定义存在，投影定义显现
  合法性       check(entry, history) = Legal | Gap   —— 单边承诺律
  物理契约     端到端反馈 ≤ 0.1s；帧锚定墙钟；预算不足降保真度，绝不迟帧
  栖居契约     排列是一等带状态；瞬态住在连续通道；定局仅由 commit 入带

四契约：对弈契约 / 时间契约 / 物理契约 / 栖居契约
三定律：单边承诺律 / 帧神圣律 / 状态驻留律

本文件同时是可运行的内核与测试对象：所有定律的不变量
在 tape_tests.py 中被机械验证。
"""

from __future__ import annotations

import math
import time
from collections import defaultdict
from dataclasses import dataclass, field
from enum import Enum
from typing import Any, Callable, Dict, List, Optional, Sequence, Tuple

__all__ = [
    "ActorKind", "Entry", "Seq", "GAP_KIND", "TAPE_PARENT_KIND",
    "CheckOutcome", "Legal", "Gap",
    "SessionProtocol", "ProtocolError", "protocol_drag",
    "Tape", "Derived", "fold_all",
    "AttentionLedger", "AttentionEvent", "FrameBudget", "LOD",
    "Frame", "physical_contract", "arrangement_invariant",
    "TapeException", "UsageError", "ForeignKindError",
]

# ----------------------------------------------------------------------------
# §0  物理常数（E1–E3 的定量化；MHP 1983 + Nielsen 1993 + Zheng & Meister 2025）
# ----------------------------------------------------------------------------

PHYSICS = {
    "cycle_ms": 70,            # MHP 认知周期 70ms[25–170]
    "direct_ms": 100.0,        # Nielsen 0.1s：直操作感 / "结果由用户造成"
    "flow_ms": 1000.0,         # Nielsen 1.0s：思路不间断
    "attention_ms": 10000.0,   # Nielsen 10s：注意力保持
    "human_bits_per_sec": 10,  # Zheng & Meister 2025：人的行为信息吞吐
    "working_memory_chunks": 4,  # Cowan 2001：中枢工作记忆 4±1 组块
}


# ----------------------------------------------------------------------------
# §1  数据模型：唯一原语 Entry
# ----------------------------------------------------------------------------

Seq = int          # 序号即时间：seq 严格单调递增，永不复用
GAP_KIND = "__gap__"           # 机器未获许可的人类动作 → 显式 gap 条目
SNAPSHOT_KIND = "__snapshot__"  # 紧缩快照条目（compact() 的一等公民）
TAPE_PARENT_KIND = "__tape_parent__"  # merge 出现点的带内父指针（多带协作预留）


class ActorKind(Enum):
    """入带者三类（对弈契约：P=机器机器侧，O=人类/环境侧）。"""
    HUMAN = "human"     # 人：无罪推定，任何动作无条件入带（单边承诺律）
    MACHINE = "machine" # 机器：须 Legal 方可入带，失败=内部错误
    MERGE = "merge"     # 协作合并：CRDT 化的条目合并（本内核预留接口）


@dataclass(frozen=True)
class Entry:
    """带条目——整个框架的唯一基岩对象。

    just: 辩护指针。指向本条目所应答的前序 seq（justification）。
    空列表 = 开端条目（无前因）。审计 = 沿 just 回溯，这是语义本身
    而非附加功能（游戏语义：每步必须声明 justification）。
    """
    seq: Seq
    kind: str                      # 动作类型（例如 "cell.set", "gesture.press"）
    payload: Dict[str, Any]
    just: Tuple[Seq, ...] = ()
    actor: ActorKind = ActorKind.MACHINE
    wall_ms: float = 0.0           # 入带墙钟（帧神圣律的计时锚）

    def as_tuple(self) -> tuple:
        return (self.seq, self.kind, self.actor.value, tuple(sorted(self.payload.keys())))


class TapeException(Exception):
    """带式内核统一异常基类。"""


class UsageError(TapeException):
    """API 使用错误（如 justification 指向未来）。"""


class ForeignKindError(TapeException):
    """应用试图以未知 kind 调用 machine()，而未注册检查器。"""


# ----------------------------------------------------------------------------
# §2  合法性：对弈契约的 check() —— 单边承诺律的落点
# ----------------------------------------------------------------------------

@dataclass(frozen=True)
class CheckOutcome:
    """check() 的两值结果。类型只约束机器的承诺，永不约束人的可能性。"""
    ok: bool
    reason: Optional[str] = None


def Legal() -> CheckOutcome:
    """合法：机器承诺可兑现。"""
    return CheckOutcome(True, None)


def Gap(reason: str) -> CheckOutcome:
    """未获协议许可的动作。人类动作照常入带（kind=__gap__），
    显式可见、可倒带、可统计——不弹窗、不吞掉、不静默修复。"""
    return CheckOutcome(False, reason)


# ----------------------------------------------------------------------------
# §3  会话类型（Session Types）：整段对话协议，离线可检
#     —— 对弈契约的协议描述子（Honda 1993 谱系的教育级子集）
# ----------------------------------------------------------------------------

@dataclass
class SessionProtocol:
    """极简会话类型：选择（choice）与序列（seq）。

    协议 = [(guard, kind)]：guard 为 "H"（人先手）或 "M"（机器先手），
    kind 为该步的动作类型。step() 返回下一步应出现的 kind，或
    ProtocolError（对方落子不在协议内）。

    这是工业 session types 的单角色线性化；它检查的是
    "整段对话"而非"单条消息"——这正是它区别于 Redux action
    校验、Zod schema 之处。
    """
    steps: List[Tuple[str, str]] = field(default_factory=list)

    def __post_init__(self):
        self._i = 0  # 协议游标

    def step(self, actor_is_human: bool, kind: str) -> CheckOutcome:
        if self._i >= len(self.steps):
            return Gap("protocol exhausted")
        guard, expected = self.steps[self._i]
        mover_human = (guard == "H")
        if mover_human != actor_is_human:
            return Gap(f"turn violation: expected {guard}")
        if kind != expected:
            return Gap(f"expected kind {expected!r}, got {kind!r}")
        self._i += 1
        return Legal()

    def clone(self) -> "SessionProtocol":
        """克隆协议状态（快照时用：协议状态必须随游标可倒带）。"""
        p = SessionProtocol(list(self.steps))
        p._i = self._i
        return p


class ProtocolError(TapeException):
    """机器侧协议违约：机器承诺过 Legal，却在运行时违约。"""


def protocol_drag() -> SessionProtocol:
    """拖拽协议：提议→采样*→提交|放弃（时间契约 §"多档"推导的最小例）。

    H press, M ack, H sample* (0..n), M ack*, H commit|cancel, M ack
    会话级检查：一次手势是一个整段，不是离散事件列。
    """
    return SessionProtocol([
        ("H", "gesture.press"),
        ("M", "gesture.ack"),
        ("H", "gesture.sample"),
        ("M", "gesture.ack"),
        ("H", "gesture.commit"),
        ("M", "gesture.ack"),
    ])
# 注：sample/ack 循环复数步在演示层显式重复调用 step() 表达


# ----------------------------------------------------------------------------
# §4  Tape：带本体（时间契约）
# ----------------------------------------------------------------------------

@dataclass
class _FoldCache:
    """fold 快照缓存（带的紧缩：快照只是派生缓存，永远可重建）。"""
    up_to: Seq          # 缓存覆盖带[:up_to]
    values: Dict[str, Any]


class Tape:
    """带：append-only 交互历史 + 游标（"现在"）。

    - append()      O(1)；机器条目须 Legal，人条目无条件入带（gap 化）
    - cursor        "现在"；undo/redo = 移游标；带永不改写
    - fold/derived  一切值是 fold(tape[:cursor], clock)
    - justification 每条目的辩护指针；why(seq) 给出可读回溯链
    """

    def __init__(self, name: str = "main",
                 protocol: Optional[SessionProtocol] = None):
        self.name = name
        self._entries: List[Entry] = []          # 本体（永不改写）
        self._by_seq: Dict[Seq, Entry] = {}
        self.cursor: Seq = 0                     # "现在"：0 = 空带（黎明前）
        self.clock_ms: float = 0.0               # 投影钟（帧神圣律锚点）
        self._protocol = protocol
        self._protocol_at: Dict[Seq, SessionProtocol] = {}  # seq→协议状态快照
        self._derived: Dict[str, _FoldCache] = {}           # derived 状态缓存
        self._foreign_checkers: Dict[str, Callable[[Entry, "Tape"], CheckOutcome]] = {}

    # ---- 本体操作 -----------------------------------------------------------

    def __len__(self) -> int:
        return len(self._entries)

    def head(self) -> Seq:
        return self._entries[-1].seq if self._entries else 0

    def visible(self) -> List[Entry]:
        """存在 = 带在游标处的切片。未走的未来不可见（时间契约）。"""
        return [e for e in self._entries if e.seq <= self.cursor]

    def register(self, kind: str,
                 checker: Callable[[Entry, "Tape"], CheckOutcome]) -> None:
        """应用注册机器条目的合法性检查器（应用出政策，内核出机制）。"""
        self._foreign_checkers[kind] = checker

    # ---- 合法性：单边承诺律 -------------------------------------------------

    def check(self, e: Entry) -> CheckOutcome:
        """机器条目的合法性 = 协议 ∧ 应用不变量。人条目不经此路径。"""
        if self._protocol is not None and e.actor is ActorKind.MACHINE:
            out = self._protocol.step(False, e.kind)   # 机器承诺过守法
            if not out.ok:
                return out
        fn = self._foreign_checkers.get(e.kind)
        if fn is not None:
            out = fn(e, self)
            if out is None:
                return Legal()
            return out
        return Legal()

    # ---- 入带 ---------------------------------------------------------------

    def _ensure_just(self, e: Entry) -> None:
        for j in e.just:
            if j > self.head() or (j not in self._by_seq and j != 0):
                raise UsageError(
                    f"justification seq {j} out of range (head={self.head()})")

    def append(self, kind: str, payload: Dict[str, Any],
               just: Sequence[Seq] = (),
               actor: ActorKind = ActorKind.MACHINE,
               wall_ms: Optional[float] = None) -> Tuple[Seq, Optional[str]]:
        """入带唯一入口。O(1)。

        返回 (seq, gap_reason)：
        - 机器条目：Legal → 入带；非法 → TapeException（机器不得违约）
        - 人类条目：无条件入带；未获许可 → kind=__gap__，gap_reason 给出
          机器侧的显式说明（可见、可倒带、可统计）
        """
        e = Entry(
            seq=self.head() + 1,
            kind=kind,
            payload=dict(payload),
            just=tuple(just),
            actor=actor,
            wall_ms=(time.monotonic() * 1000.0) if wall_ms is None else wall_ms,
        )
        self._ensure_just(e)

        gap_reason: Optional[str] = None
        if actor is ActorKind.HUMAN:
            if self._protocol is not None:
                out = self._protocol.step(True, kind)
                if not out.ok:
                    gap_reason = out.reason
                    e = Entry(e.seq, GAP_KIND, dict(payload, expected=out.reason),
                              e.just, e.actor, e.wall_ms)
            # 人：无罪推定。gap 不是错误，是显式的缝隙条目。
        else:
            out = self.check(e)
            if not out.ok:
                raise TapeException(
                    f"machine attempted illegal entry {kind!r}: {out.reason}")
            if kind not in self._foreign_checkers and self._protocol is None:
                # 无协议且无检查器：允许（内核默认开放），注册后才开始约束
                pass

        self._entries.append(e)
        self._by_seq[e.seq] = e
        self.cursor = e.seq                       # 入带即"现在"推进
        return e.seq, gap_reason

    # ---- 游标：undo / redo（时间契约）----------------------------------------

    def seek(self, seq: Seq) -> None:
        """移动"现在"。带本体永不变化——倒带世界，而非逆操作栈。"""
        if seq > self.head():
            raise UsageError(f"cannot seek future seq {seq} (head={self.head()})")
        self.cursor = max(0, seq)

    def undo(self) -> Optional[Seq]:
        """倒带一步：游标回退到上一个条目。返回新游标或 None（已在黎明前）。"""
        past = [e for e in self._entries if e.seq <= self.cursor]
        if len(past) <= 1:
            self.cursor = 0
            return None if len(past) == 0 else 0
        self.cursor = past[-2].seq
        return self.cursor

    def redo(self) -> Optional[Seq]:
        """前进一步：游标前移到下一个条目。"""
        future = [e for e in self._entries if e.seq > self.cursor]
        if not future:
            return None
        self.cursor = future[0].seq
        return self.cursor

    def gaps(self) -> List[Entry]:
        """一切显式缝隙条目（Suchman 层：不可解释的动作本身是数据）。"""
        return [e for e in self._entries if e.kind == GAP_KIND]

    # ---- 紧缩：带尾压缩（ADR-0051 证伪标准 4 的内核级机制）-------------------

    def compact(self, keep: int, snapshot_payload: Dict[str, Any],
                snapshot_kind: str = SNAPSHOT_KIND) -> int:
        """带尾压缩：把 seq 1..cut 的原始条目折叠成一个快照条目。

        契约（内核级——应用层腿 tape_compaction.py 的演示之上）：
        - 只在 head > keep 时操作；返回被折叠的原始条目数。
        - 快照条目是一等公民（seq=1，kind=snapshot_kind，payload 由
          调用方给出——内核不猜 reducer），just=(cut,) 记录被折叠
          段末：why 链对被折叠历史止于快照（压缩的语义代价，
          登记而非隐藏）。
        - 游标安全：压缩只在 cursor == head（"现在"即带尾）时执行；
          否则 raise UsageError——游标悬在保留窗口外时压缩会切断
          "现在"，那不是紧缩，是时空撕裂。
        - 协议快照对齐：若 _protocol_at 保有快照状态，其键全部
          去除（被折叠段的协议状态随之失效；窗口内状态保留原键
          语义重指）。
        - 原子性：任何一步约束不满足 → UsageError 且带不变
          （半压缩态不留）。
        - 保留条目重编号 seq 2..N，just 重指：指向被折叠段的
          指针改指快照（seq 1）；窗口内互指保持相对结构。
        """
        head = self.head()
        if head <= keep:
            return 0
        if self.cursor != head:
            raise UsageError(
                f"compact requires cursor == head (cursor={self.cursor}, "
                f"head={head}) — compaction may not cut 'now'")
        cut = head - keep
        # 保留窗口 [cut+1 .. head]，重编号后 seq 2..keep+1
        kept = [e for e in self._entries if e.seq > cut]
        snap = Entry(seq=1, kind=snapshot_kind,
                     payload=dict(snapshot_payload),
                     just=(cut,), actor=ActorKind.HUMAN, wall_ms=0.0)
        new_entries = [snap]
        for i, e in enumerate(kept):
            new_entries.append(Entry(
                seq=i + 2, kind=e.kind, payload=dict(e.payload),
                just=tuple(1 if j <= cut else j - cut + 1 for j in e.just),
                actor=e.actor, wall_ms=e.wall_ms))
        # 原子提交：一次性换本体与索引
        self._entries = new_entries
        self._by_seq = {e.seq: e for e in new_entries}
        # 协议快照对齐：被折叠段的协议状态键去除（重指窗口内键）
        if self._protocol_at:
            self._protocol_at = {
                (k - cut + 1): v for k, v in self._protocol_at.items()
                if k > cut and k - cut + 1 > 1}
        self.cursor = len(new_entries)
        return cut

    # ---- 审计：justification 回溯 ---------------------------------------------

    def why(self, seq: Seq) -> List[Entry]:
        """辩护链：沿 just 指针回溯到开端。审计是语义本身，不是附加功能。"""
        chain: List[Entry] = []
        seen = set()
        cur = seq
        while cur and cur in self._by_seq and cur not in seen:
            e = self._by_seq[cur]
            chain.append(e)
            seen.add(cur)
            if not e.just:
                break
            cur = e.just[0]
        chain.reverse()
        return chain

    # ---- 折叠：显现 = f(存在, 现在) -------------------------------------------

    def fold(self, reducer: Callable[[Any, Entry], Any],
             init: Any, until: Optional[Seq] = None,
             since: Optional[Seq] = None) -> Any:
        """一切值 = fold(tape[since:cursor])。带定义存在，投影定义显现。

        since/until 是序号窗口（增量 fold 用：快照缓存后只折新到条目）。
        """
        end = self.cursor if until is None else min(until, self.cursor)
        start = 0 if since is None else since
        acc = init
        for e in self._entries:
            if e.seq > end:
                break
            if e.seq > start:
                acc = reducer(acc, e)
        return acc


def fold_all(tape: Tape) -> Dict[str, Any]:
    """通用折叠器：把带折叠成 (kind→payload) 语义快照（演示用）。"""
    def red(acc, e):
        acc = dict(acc)
        acc[f"{e.kind}@{e.seq}"] = e.payload
        return acc
    return tape.fold(red, {})


# ----------------------------------------------------------------------------
# §5  预算与投影：物理契约（帧神圣律）
# ----------------------------------------------------------------------------

class LOD(Enum):
    """保真阶梯：预算不足时沿阶梯降解外观，绝不延迟帧。"""
    FULL = 3        # 全保真：动画、阴影、精细排版
    REDUCED = 2     # 减动画：保留位置与最终态
    SKELETAL = 1    # 骨架：仅布局框与关键状态
    STALE = 0       # 陈帧复用：上一帧内容原样再投（帧仍在、内容旧）


@dataclass
class FrameBudget:
    """帧预算：物理契约的记账单位。

    budget_ms   本帧预算（默认 100ms 直接操纵档；MHP 70ms 周期的加成裕量）
    policy      'strict'（预算不足必降级）| 'permissive'（实验对照用）
    """
    budget_ms: float = 100.0
    policy: str = "strict"

    def decide(self, cost_ms: float) -> LOD:
        """帧神圣律：预算不足 → 降保真度；绝不延迟帧。"""
        if cost_ms <= self.budget_ms:
            return LOD.FULL
        if self.policy == "permissive":
            return LOD.FULL          # 对照组：违反物理契约的旧行为
        # 降级阶梯：按超出比例选级
        r = cost_ms / self.budget_ms
        if r <= 1.5:
            return LOD.REDUCED
        if r <= 3.0:
            return LOD.SKELETAL
        return LOD.STALE


@dataclass
class Frame:
    """一帧的记账结果（供 devtools 与测试断言）。"""
    seq: Seq
    wall_ms: float
    cost_ms: float
    lod: LOD
    budget_ms: float
    on_time: bool          # 帧神圣律合规：cost ≤ budget 或合法降级

    @property
    def frame_honored(self) -> bool:
        """帧神圣律：预算不足时以降级兑现，帧本身永不离墙钟。"""
        return self.cost_ms <= self.budget_ms or self.lod != LOD.FULL


def physical_contract(cost_ms_fn: Callable[[Tape], float],
                      budget: FrameBudget) -> Callable[[Tape], Frame]:
    """物理契约的机械形式：每帧申报成本，预算决定保真档。

    cost_ms_fn(tape) → 本帧投影成本估计。返回帧记账对象；
    组件树范式的对照是"每帧解一个线性规划"——成本输入依赖、
    不可承诺。带式的心跳是 append O(1) + 预算化投影。
    """
    def frame(tape: Tape) -> Frame:
        cost = cost_ms_fn(tape)
        lod = budget.decide(cost)
        return Frame(
            seq=tape.cursor, wall_ms=tape.clock_ms, cost_ms=cost,
            lod=lod, budget_ms=budget.budget_ms,
            on_time=(cost <= budget.budget_ms),
        )
    return frame


# ----------------------------------------------------------------------------
# §6  注意力账本：栖居契约的显式中断计费
# ----------------------------------------------------------------------------

@dataclass
class AttentionEvent:
    """一次注意力提取的中报。
    cost_chunks  按 Cowan 4±1 组块计费的认知占用
    legal        是否在短语边界（合法窗口）投递——非边界投递=注意力盗窃
    """
    seq: Seq
    label: str
    cost_chunks: float
    legal: bool


class AttentionLedger:
    """注意力账本：UI 根本稀缺资源不是像素，是单一注意力流。

    每一次夺走注意力的操作都是显式计费的资源操作（弹窗、错误
    提示、模式指示）。账本不阻止投递——它把成本与合法性变成
    可查询状态，供物理契约的调度器与测试共同断言。
    """

    def __init__(self, budget_chunks: float = 4.0):
        self.budget_chunks = budget_chunks   # Cowan：4±1 组块
        self.log: List[AttentionEvent] = []

    def bill(self, tape: Tape, label: str,
             cost_chunks: float, at_phrase_boundary: bool) -> AttentionEvent:
        ev = AttentionEvent(seq=tape.cursor, label=label,
                            cost_chunks=cost_chunks,
                            legal=at_phrase_boundary)
        self.log.append(ev)
        return ev

    def overdrafts(self) -> List[AttentionEvent]:
        """非短语边界的中断 = 注意力盗窃（Adamczyk & Bailey 2004 实证）。"""
        return [e for e in self.log if not e.legal]

    def outstanding(self) -> float:
        """当前占用的注意力组块数（>budget 即过载）。"""
        return sum(e.cost_chunks for e in self.log if e.legal)


def arrangement_invariant(tape: Tape, positions: Dict[str, Tuple[float, float]]):
    """栖居契约：排列是一等带状态（Kirsh 1995）。

    positions = 组件位置表。本函数机械验证两件事：
    1) 排列作为带派生状态，与手改的布局表逐项一致（排列可倒带）
    2) 无重叠（布局合法性是投影不变量，不是运行时求解债务）
    返回 (consistent, overlaps)。
    """
    derived = fold_positions(tape)
    consistent = derived == positions
    names = list(positions)
    overlaps = []
    for i in range(len(names)):
        for j in range(i + 1, len(names)):
            a, b = names[i], names[j]
            ax, ay = positions[a]; bx, by = positions[b]
            if abs(ax - bx) < 1.0 and abs(ay - by) < 1.0:
                overlaps.append((a, b))
    return consistent, overlaps


def fold_positions(tape: Tape) -> Dict[str, Tuple[float, float]]:
    """排列折叠器：位置由带中 layout.move 条目累积而来。

    对照主流框架：排列在那里是主题皮肤（派生装饰、不可查询、
    不可倒带）；在这里它是可 fold、可 undo、可外置为记忆的
    一等状态——"排列即计算"（Kirsh）的机械落点。
    """
    def red(acc, e):
        acc = dict(acc)
        if e.kind == "layout.move":
            acc[e.payload["name"]] = (e.payload["x"], e.payload["y"])
        return acc
    return tape.fold(red, {})
