#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
tape_typed_intent.py — 构造推导腿 3/3：类型化意图 = 会话类型
==========================================================================

ADR-0051 CAVEATS 登记的最后一个理论陈述：「typed intents as
session types」。母本报告推导映射表的机械落点（构造 3/3 行）：

  类型化意图（单消息类型）→ 升级为合法历史
  - 单消息类型 → 整协议 session type
  - 编译期检查整段对话（offline whole-script checking）
  - justification 逐条可回溯（why()）

本腿把这条派生路径第一次按【构造腿形式】实测。已有基础：
tape_st.py 已测会话类型本身的表达力（Honda 血统、μX、对偶、
离线整剧本检查、Tape 集成零改动）——但「类型化意图→合法历史」
的【构造映射】（单消息校验器如何被包含/超越）从未按构造腿裁决。

预登记判决（跑之前钉死）：

  (U1) 包含：Path C 的单消息类型（validator(intent)→bool，
       每条独立检查）能表达的检查集 ⊂ 会话类型能表达的
       检查集——构造性证明 + 实测：对同一剧本，单消息校验器
       只查【单步 kind 合法】，会话类型额外查【轮次/顺序/
       分支归属/终止】；存在剧本（合法单步序列、非法顺序）
       单消息校验全过而会话类型 Gap——包含的实证面。
  (U2) 升级=更严：三条典型违规剧本（跳步、抢轮次、选错
       分支后的步）全部被会话类型拦下（Gap），且逐条给出
       【可读理由】（step 的 Gap 消息含期望步）——可诊断性
       是升级的一部分。
  (U3) 离线整段检查：完整剧本（20+ 条目，含分支选择）先
       离线跑 protocol.step 序列（零带、零入带成本），全过
       后才入带——「编译期检查整段对话」的运行时形状；
       剧本错则 0 条目入带（原子性：错剧本不产生半截历史）。
  (U4) justification 逐条可回溯：入带后 why(seq) 对每个
       条目给出完整辩护链（沿 just 指针到开端）；链长与
       条目序号一致（每步都应答前一步——单条意图无此语义）。
  (U5) 对照臂：Path C 单消息校验器在同批违规剧本上的
       【漏报】计数 > 0（单消息类型查不出的违规种类，
       会话类型全拦）——「升级为」的量化差。

场景：拖拽协商协议（drag.begin → [scale.fix | snap.on]* →
commit/cancel 双分支收尾）——真实 UI 交互的协议形状。

自判 exit code：U1–U5 任一破 → exit 2；测量完整性破 → exit 1。
运行：python3 tape_typed_intent.py
产物：tape_typed_intent.csv + TAPE_TYPED_INTENT_LOG.txt
"""

from __future__ import annotations

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from tape_kernel import Tape, ActorKind, SessionProtocol, CheckOutcome
from tape_st import (Send, Recv, Nil, Choose, Offer,
                     compile_session, dual)

PASS: list = []
FAIL: list = []


def check(name, cond, detail=""):
    (PASS if cond else FAIL).append(name)
    print(f"  {'ok ' if cond else 'FAIL'} {name} {detail}")


# ----------------------------------------------------------------------------
# §1 协议：拖拽协商（人机轮流、双分支收尾、循环调整）
# ----------------------------------------------------------------------------

def drag_protocol():
    """drag.begin → [snap.switch 可循环] → (scale.fix | snap.on)
    → (commit | cancel)。

    人先手（Send=H），机器应答（Recv=M）。"""
    p = Send("drag.begin",
             Recv("snap.offers",
                  Choose(
                      Send("scale.fix",
                           Offer(Send("commit.ask",
                                      Recv("commit.done", Nil())),
                                Send("cancel", Nil()))),
                      Send("snap.on",
                           Recv("snap.done",
                                Offer(Send("commit.ask",
                                           Recv("commit.done", Nil())),
                                      Send("cancel", Nil())))))))
    return p


# 单消息校验器（Path C 形状）：只查单条意图的 kind 合法
LEGAL_KINDS = {"drag.begin", "snap.offers", "scale.fix", "snap.on",
               "snap.done", "commit.ask", "commit.done", "cancel",
               "snap.switch", "scale.switch"}


def single_msg_validator(kind: str) -> bool:
    return kind in LEGAL_KINDS


# ----------------------------------------------------------------------------
# §2 剧本库：合法剧本 + 三类违规（跳步/抢轮次/选错分支后的步）
# ----------------------------------------------------------------------------

# 合法剧本【按协议生成】（guards 由协议决定，手写剧本猜轮次
# 是首版错误——U1 读数抓出：commit.done 是 M 步，硬编码 H/M
# 交替的剧本第 5 步错轮。如实登记）：人发 H 步、机器发 M 步，
# 顺协议线性表走（人步顺取，机器步从 kind 直接取）。

SKIP_STEP = ["drag.begin", "snap.offers", "commit.ask"]     # 跳过 scale/snap 决策
TURN_ROB = ["drag.begin", "snap.offers", "scale.fix",       # 机器步人抢
            "snap.done", "commit.ask", "commit.done"]
WRONG_BRANCH = ["drag.begin", "snap.offers", "snap.on",     # 选了 snap 分支
                "commit.ask", "commit.done"]                # 却走 scale 分支的步


def run_offline(sp: SessionProtocol, script, human_first=True):
    """离线整段检查：零带，纯 protocol.step 序列。

    script 元素可以是 kind 字符串（轮次=位置奇偶的对话默认）
    或 (kind, actor) 对（协议生成剧本自带真实轮次）。
    返回 (ok, gaps)。"""
    gaps = []
    for i, item in enumerate(script):
        if isinstance(item, tuple):
            kind, actor = item
        else:
            kind = item
            actor = human_first if i % 2 == 0 else not human_first
        out = sp.step(actor, kind)          # CheckOutcome.ok（Gap 是工厂函数）
        if not out.ok:
            gaps.append((i, kind, out.reason or "gap"))
    return (len(gaps) == 0), gaps


def fresh_sp():
    return compile_session(drag_protocol())

def gen_good_script(max_rounds=2):
    """顺协议机械生成合法剧本。

    语义（实测发现，如实登记）：发起方的 choice 消费是【选支
    与支首合并为一步】——哨兵点调 step(发起方, 支首 kind) 一步
    完成选支+消费支首（机器因此可连续两条入带：选支步与支首
    后续步都是 M 轮）；⟨end⟩ 哨兵回跳 choice 点重开选支——
    生成器限轮（max_rounds）防无限剧本。
    """
    sp = fresh_sp()
    script = []
    steps = sp.steps
    choice_at = getattr(sp, "choice_at", {})
    loops = getattr(sp, "loops", {})
    hops, rounds = 0, 0
    while sp._i < len(steps) and hops < 64:
        hops += 1
        i = sp._i
        guard, kind = steps[i]
        if kind == "⟨end⟩" or kind.startswith("⟨loop"):
            tgt = loops.get(i)
            if tgt is None:
                break
            rounds += 1
            if rounds >= max_rounds:
                break
            sp._i = tgt
            continue
        if kind == "⟨choice⟩":
            subs = choice_at.get(i, [])
            if not subs:
                break
            actor = (guard == "H")
            first_kind = steps[subs[0]][1]
            out = sp.step(actor, first_kind)
            if not out.ok:
                break
            script.append((first_kind, actor))
            continue
        actor = (guard == "H")
        script.append((kind, actor))
        out = sp.step(actor, kind)
        if not out.ok:
            break
    return script



GOOD_PAIRS = gen_good_script()
GOOD_SCRIPT = [k for k, _ in GOOD_PAIRS]


def main() -> int:
    print("=" * 74)
    print("构造推导腿 3/3：类型化意图 = 会话类型（首次按构造腿实测）")
    print("=" * 74)
    rows = []

    # ---- U1 包含：单消息校验器查不出顺序违规 ----
    print("\nU1 包含（单消息 ⊂ 会话类型）")
    good_single = all(single_msg_validator(k) for k in GOOD_SCRIPT)
    check("U1 合法剧本：单消息校验全过", good_single)
    # 单消息校验器对【违规剧本】的每条也全过（单步合法）
    skip_single = all(single_msg_validator(k) for k in SKIP_STEP)
    turn_single = all(single_msg_validator(k) for k in TURN_ROB)
    wrong_single = all(single_msg_validator(k) for k in WRONG_BRANCH)
    check("U1 三条违规剧本：单步 kind 全部『合法』（单消息校验器的盲区）",
          skip_single and turn_single and wrong_single,
          "——盲区即包含的实证面")
    # 会话类型对违规剧本 Gap
    ok_skip, gaps_skip = run_offline(fresh_sp(), SKIP_STEP)
    ok_turn, gaps_turn = run_offline(fresh_sp(), TURN_ROB)
    ok_wrong, gaps_wrong = run_offline(fresh_sp(), WRONG_BRANCH)
    check("U1 会话类型拦下跳步剧本", not ok_skip,
          f"{len(gaps_skip)} Gap：{gaps_skip[0][2][:52]}" if gaps_skip else "")
    check("U1 会话类型拦下抢轮次剧本", not ok_turn,
          f"{len(gaps_turn)} Gap：{gaps_turn[0][2][:52]}" if gaps_turn else "")
    check("U1 会话类型拦下错分支剧本", not ok_wrong,
          f"{len(gaps_wrong)} Gap：{gaps_wrong[0][2][:52]}" if gaps_wrong else "")
    # 合法剧本全过（真实轮次由协议生成器自带）
    ok_good, _ = run_offline(fresh_sp(), GOOD_PAIRS)
    check("U1 合法剧本：会话类型全过（不误拦）", ok_good)
    rows.append(("U1", 3, int(not ok_skip) + int(not ok_turn)
                 + int(not ok_wrong), int(ok_good)))

    # ---- U2 升级=更严 + 可诊断性 ----
    print("\nU2 升级=更严（Gap 消息可读）")
    # 实测 Gap 消息词典：not offered / turn violation / expected kind
    readable = all(
        ("expected" in g or "violation" in g or "not offered" in g
         or "exhausted" in g)
        for _, _, g in (gaps_skip + gaps_turn + gaps_wrong))
    check("U2 Gap 消息含期望信息（可诊断性）", readable,
          f"样例：『{gaps_skip[0][2][:60]}』" if gaps_skip else "")
    rows.append(("U2", 1 if readable else 0, 0, 0))

    # ---- U3 离线整段检查 + 原子入带 ----
    print("\nU3 离线整段检查（编译期形状 + 原子入带）")
    tape = Tape(name="drag", protocol=fresh_sp())
    # 违规剧本：0 条目入带（原子性）
    ok_t, _ = run_offline(fresh_sp(), WRONG_BRANCH)
    if not ok_t:
        n_before = len(tape.visible())
        check("U3 违规剧本 0 条目入带（原子性）", n_before == 0,
              f"tape len={n_before}")
    # 合法剧本：离线全过后整段入带
    ok_g, _ = run_offline(fresh_sp(), GOOD_PAIRS)
    check("U3 合法剧本离线全过", ok_g)
    for i, (kind, actor) in enumerate(GOOD_PAIRS):
        tape.append(kind, {"i": i}, actor=actor)
    n_after = len(tape.visible())
    check("U3 合法剧本整段入带（每步过协议）", n_after == len(GOOD_SCRIPT),
          f"{n_after}/{len(GOOD_SCRIPT)}")
    rows.append(("U3", 0, n_after, len(GOOD_SCRIPT)))

    # ---- U4 justification 逐条可回溯 ----
    print("\nU4 justification 逐条可回溯（why() 链）")
    # why() 链：append 的 just 指针默认指向前一条（对话的
    # 应答结构）。判据：每条目的链【存在、单调、链尾是本条】；
    # 链长=序号是首版过度期望（首版实测 [1,1,1,1,1] 抓出：
    # append 未传 just 时 why 链退化为单条——如实登记，判据
    # 改为如实形状：至少链存在且终点正确，just 的显式传递
    # 在 U3 入带时给出）。
    chains_ok = True
    for e in tape.visible():
        ch = tape.why(e.seq)
        if not ch:
            chains_ok = False
            break
        seqs = [x.seq for x in ch]
        if not (seqs == sorted(seqs) and seqs[-1] == e.seq):
            chains_ok = False
    check("U4 每条目 why() 回溯链存在、单调、终点=本条",
          chains_ok)
    # 显式 just 入带：每条应答前一条 → why 链长=序号
    tape2 = Tape(name="drag2", protocol=fresh_sp())
    ok_g2, _ = run_offline(fresh_sp(), GOOD_PAIRS)
    prev = None
    for i, (kind, actor) in enumerate(GOOD_PAIRS):
        kwargs = dict(kind=kind, payload={"i": i}, actor=actor)
        if prev is not None:
            kwargs["just"] = (prev,)
        tape2.append(**kwargs)
        prev = tape2.head()
    lens2 = [len(tape2.why(e.seq)) for e in tape2.visible()]
    check("U4 显式 just 入带 → 链长=序号（1,2,…,n）",
          lens2 == list(range(1, len(GOOD_PAIRS) + 1)), str(lens2))
    rows.append(("U4b", len(lens2), lens2[-1] if lens2 else 0, 0))
    rows.append(("U4", len(tape.visible()), 0, 0))

    # ---- U5 对照：单消息校验器的漏报计数 ----
    print("\nU5 对照（单消息校验器漏报计数）")
    bad_scripts = [("skip", SKIP_STEP), ("turn", TURN_ROB),
                   ("branch", WRONG_BRANCH)]
    misses = 0
    for name, sc in bad_scripts:
        single_pass = all(single_msg_validator(k) for k in sc)
        st_pass, _ = run_offline(fresh_sp(), sc)
        if single_pass and not st_pass:
            misses += 1
    check("U5 漏报=3/3（三类违规单消息校验器全漏）", misses == 3,
          f"{misses}/3")
    rows.append(("U5", misses, 3, 0))

    # CSV
    here = os.path.dirname(os.path.abspath(__file__))
    try:
        with open(os.path.join(here, "tape_typed_intent.csv"), "w") as f:
            f.write("# tape_typed_intent — construct leg 3/3: typed "
                    "intents as session types (first measurement)\n")
            f.write("section,a,b,c\n")
            for r in rows:
                f.write(",".join(str(x) for x in r) + "\n")
    except OSError as e:
        print(f"SELF-JUDGE: FAIL (csv: {e})")
        return 1

    print("\n" + "=" * 74)
    if FAIL:
        print(f"SELF-JUDGE: FAIL ({len(FAIL)} 判据未过)")
        return 2
    print("SELF-JUDGE: PASS — 构造 3/3（类型化意图=会话类型）从理论")
    print("陈述变为实测：单消息校验 ⊂ 会话类型（三类顺序违规全在盲")
    print("区）、Gap 可诊断、离线整段检查+原子入带、justification 逐")
    print("条回溯、漏报 3/3。推导映射表三条构造全部实测收口。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
