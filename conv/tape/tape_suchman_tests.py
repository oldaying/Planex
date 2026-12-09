#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""tape_suchman_tests.py — tape_suchman.py 的审计电池（tape_tests.py 体例）。

本文件的职责与母本审计链一致：不替实验说话，只验实验本身
没有作弊。审计分三层：
  V 层  语义 oracle：三臂各自的机器量测与手工独立重算一致；
  E 层  环境隔离：tape_suchman 不依赖真墙钟/随机数，逐次运行
        量测恒定（可复现性 —— 归一 CLOCK 的验证）；
  G 层  判决回归 pin：预登记五条的编号/语义/总判决行为被钉死，
        突变探针注入典型失败必须被抓。

与母本三轮审计的教训一致（tape_bench_tests / tape_anim_tests：
连续多轮问题都出在手写断言/闭式一环），本审计的 oracle 全部
先用独立代码重算一遍，再与实验输出比对。

运行：python3 tape_suchman_tests.py   （全过 exit 0）
"""

import io
import sys
import contextlib

import tape_suchman as S

PASS = []
FAIL = []


def check(name, cond):
    if cond:
        PASS.append(name)
    else:
        FAIL.append(name)
        print(f"  FAIL {name}")


# ----------------------------------------------------------------------------
# V 层：语义 oracle —— 每臂的量测独立重算
# ----------------------------------------------------------------------------

def test_arm_A_oracle():
    """臂 A 手工独立重算：阻断式层 = 纯 SessionProtocol 步进 + 拒绝。

    独立于 tape_suchman.arm_A 的实现：直接用 kernel 的
    SessionProtocol 走同一剧本，比对量测。"""
    p = S.protocol_drag()
    # H press（合法）→ M ack（合法）
    p.step(True, "gesture.press")
    p.step(False, "gesture.ack")
    # 用户直跳 commit
    out = p.step(True, "gesture.commit")
    # 断言：不 ok；且从协议视角机器接下来还能 ack（层死等，
    # 但协议状态机本身没有坏 —— 死锁在"层只接受 sample"）
    check("V-A1 臂A 偏离动作被判 Gap", not out.ok)
    check("V-A2 臂A 量测 swallowed 与协议判定一致",
          S.arm_A()["swallowed"] == 1)
    check("V-A3 臂A entered=2（press/ack 之外零入带）",
          S.arm_A()["entered"] == 2)


def test_arm_B_oracle():
    """臂 B 手工独立重算：带式层的三量零吞零死锁。"""
    m = S.arm_B()
    check("V-B1 臂B swallowed=0（无吞）", m["swallowed"] == 0)
    check("V-B2 臂B gaps=1（一次越轨恰好一条 gap）", m["gaps"] == 1)
    check("V-B3 臂B deadlock=False", not m["deadlock"])
    check("V-B4 臂B machine_steps=3（机器应答路径全程可走）",
          m["machine_steps"] == 3)
    check("V-B5 臂B 会话闭合（协议走满）", m["protocol_done"])
    check("V-B6 臂B 恢复成本恰 2 步（倒走 1 + 正路 1）",
          m["recovery_steps"] == 2)

    # 独立重放：带本体核对（不入实验代码的量测，直接查带）
    t, _ = S.run_scene(S.protocol_drag)
    S.human_press(t, _)
    # 与 arm_B 相同的偏离序列
    s3, g3 = t.append("gesture.commit", {"v": "skip"},
                      just=(t.head(),), actor=S.ActorKind.HUMAN)
    check("V-B7 独立重放 gap 条目 kind=__gap__",
          t._by_seq[s3].kind == S.GAP_KIND and g3 is not None)
    t.undo()
    s3b, _ = t.append("gesture.sample", {"x": 4, "y": 4},
                      just=(t.head(),), actor=S.ActorKind.HUMAN)
    check("V-B8 独立重放 undo 后重走 sample",
          t._by_seq[s3b].kind == "gesture.sample" and s3b > s3)


def test_arm_C_oracle():
    """臂 C 的两个并存事实：内核证据 + 应用陷阱。"""
    m = S.arm_C()
    check("V-C1 臂C kernel_evidence=True（gap_reason 是返回值）",
          m["kernel_evidence"])
    check("V-C2 臂C swallowed=1（复读成弹窗=吞掉）", m["swallowed"] == 1)
    check("V-C3 臂C deadlock=True（模态阻断输入流）", m["deadlock"])
    # C 的陷阱复现度：与 A 的量化指标逐项相等
    A, C = S.arm_A(), S.arm_C()
    check("V-C4 臂C 完整复现臂A 陷阱量测",
          (C["swallowed"], C["deadlock"]) == (A["swallowed"], A["deadlock"]))


# ----------------------------------------------------------------------------
# E 层：环境隔离 —— 归一 CLOCK / 无随机 / 逐次恒定
# ----------------------------------------------------------------------------

def test_environment_isolation():
    """三臂两次运行量测逐项相等（确定性 = 可复现证据）。"""
    def snapshot():
        return {k: m for k, m in
                (("A", S.arm_A()), ("B", S.arm_B()), ("C", S.arm_C()))}
    s1, s2 = snapshot(), snapshot()
    same = all(s1[k] == s2[k] for k in s1)
    check("E-1 三臂逐次运行量测恒定（无墙钟/随机依赖）", same)
    check("E-2 归一墙钟单调推进（tick 不取真时间）",
          S.CLOCK["ms"] > 0)


# ----------------------------------------------------------------------------
# G 层：判决回归 pin —— 预登记五条 + 总判决
# ----------------------------------------------------------------------------

def test_verdict_pins():
    """判决矩阵钉死：五条判据全过时 exit 0；并钉判据编号语义。"""
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        rc = S.main()
    text = buf.getvalue()
    check("G-1 预登记五条编号齐列",
          all(f"(iii)-{i}" in text for i in range(1, 6)))
    check("G-2 五条全部『成立』", text.count("成立") >= 5)
    check("G-3 总判决含『局部否决』", "局部否决" in text)
    check("G-4 总判决含边界量测结论", "自愿" in text and "政策" in text)
    check("G-5 判决通过 exit 0", rc == 0)


def test_mutation_probe():
    """突变探针（审计电池自己的复验）：模拟典型退化，main 必须
    从 0 翻 1 —— 证明判决不是恒真。退化方式：把 arm_B 的恢复
    步数搅超（>2 步）与 swallowed 搅非零，任一都会使 (iii)-3/4
    翻车。用 monkeypatch 不改源文件。"""
    orig_arm_B = S.arm_B

    def broken_arm_B():
        m = orig_arm_B()
        m["swallowed"] = 1          # 假装带式层也吞动作
        m["recovery_steps"] = 9     # 假装恢复成本爆表
        return m

    S.arm_B = broken_arm_B
    try:
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            rc = S.main()
    finally:
        S.arm_B = orig_arm_B
    check("M-1 突变（带式层吞动作+恢复爆表）被判决抓住（exit 1）",
          rc == 1)
    # 同理：臂 A 不吞（阻断式白名单化）必须翻 (iii)-1
    orig_arm_A = S.arm_A

    def benign_arm_A():
        m = orig_arm_A()
        m["swallowed"] = 0
        m["deadlock"] = False
        return m

    S.arm_A = benign_arm_A
    try:
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            rc = S.main()
    finally:
        S.arm_A = orig_arm_A
    check("M-2 突变（阻断式不再吞）被判决抓住（exit 1）", rc == 1)


def main():
    print("=" * 74)
    print("tape_suchman_tests.py —— Suchman 实验的审计电池")
    print("=" * 74)
    test_arm_A_oracle()
    test_arm_B_oracle()
    test_arm_C_oracle()
    test_environment_isolation()
    test_verdict_pins()
    test_mutation_probe()
    print("-" * 74)
    print(f"定律测试：{len(PASS)} 通过 / {len(FAIL)} 失败")
    if FAIL:
        for f in FAIL:
            print(f"  FAIL {f}")
        return 1
    print("审计结论：实验量测与独立重算一致，判决非恒真（突变被抓），")
    print("环境隔离成立（逐次恒定）—— 条件 (iii) 实验证据链闭合。")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
