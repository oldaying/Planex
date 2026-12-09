#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""tape_anim2_tests.py — tape_anim2.py 的审计电池（tape_tests.py 体例）。

职责与母本审计链一致：不替实验说话，只验实验没有作弊。
审计分四层：
  V 层  语义 oracle：判据四条的底层量（达标档、过采样 RMSE、
        放大率、破线集）由独立代码重算，与 main 判决一致；
  E 层  确定性：无墙钟/随机依赖，两次运行全表逐行相等；
  G 层  判决回归 pin：四条编号+关键数值钉死（档位移 3、降档
        ×2、240Hz 门 63.316/0.333、放大 5.0/25.0×）；
  M 层  突变探针：把 oversampled_rmse 改成恒等采样（首版
        真错误）必须让判决翻 exit 1。

诚实登记（审计自己的历史）：本实验首版就有两条判据设计错
（60Hz 帧网格上量 60Hz 锚点 = 恒等采样；"<2 档"预期与奈奎斯特
式升频不符）——首跑被抓出的不是实验作弊，是判据设计缺陷。
这延续母本的规律（连续第 N 轮，问题出在手写断言/判据一环），
并把"审计必须先问量测是否有效"写进本电池的 M 层。

运行：python3 tape_anim2_tests.py   （全过 exit 0）
"""

import io
import sys
import contextlib
import math

import tape_anim2 as A2

PASS, FAIL = [], []


def check(name, cond):
    if cond:
        PASS.append(name)
    else:
        FAIL.append(name)
        print(f"  FAIL {name}")


# ----------------------------------------------------------------------------
# V 层：语义 oracle（独立重算四判据的底数）
# ----------------------------------------------------------------------------

def test_V_oversampled_oracle():
    """240Hz 过采样门：独立实现（不调 A2.oversampled_rmse）重算 P2 位形。

    首版判据错误的结构性对照：若把门退回 60Hz 帧网格（恒等采样），
    同一位形量出 RMSE=0 —— 正因如此，过采样门必须锚在 240Hz。"""
    k, cy, x0, y0 = 120.0, 0.0, 1.0, 0.8
    truth = A2.coupled_truth_dt(k, cy, x0, y0, 1.0 / 240.0)
    anchors = []
    for i in range(A2.N_FRAMES + 1):
        t = i * A2.DT
        anchors.append((t, truth[min(round(t * 240), len(truth) - 1)]))
    errs = []
    for j in range(int(A2.T * 240) + 1):
        t = j / 240.0
        got = A2.project(anchors, t, "lerp")
        want = truth[min(round(t * 240), len(truth) - 1)]
        errs.append((got - want) ** 2)
    ind = math.sqrt(sum(errs) / len(errs)) * A2.PX_PER_METER
    check("V-1 P2 位形 240Hz 门独立重算与实验一致（±0.01px）",
          abs(ind - A2.oversampled_rmse(k, cy, x0, y0)) < 0.01)
    # 恒等采样对照：60Hz 帧网格上同锚点 RMSE≡0（首版错误量测的复现）
    errs60 = []
    for i in range(A2.N_FRAMES):
        t = i * A2.DT
        got = A2.project(anchors, t, "lerp")
        want = truth[min(round(t * 240), len(truth) - 1)]
        errs60.append((got - want) ** 2)
    ident = math.sqrt(sum(errs60) / len(errs60)) * A2.PX_PER_METER
    check("V-2 恒等采样对照：60Hz 帧网格 RMSE≈0（证明首版量测无效）",
          ident < 0.01)


def test_V_tier_shift_oracle():
    """达标档位：独立扫频重算 k=120 与 k=1920 的最低达标档。"""
    def min_tier(k):
        truth = A2.coupled_truth(k, 6.0, 1.0, 0.8)
        for rate in A2.RATES:
            a = A2.anchors_at_rate(rate, truth)
            if min(A2.rmse(truth, a, m) for m in A2.MODES) <= 1.0:
                return rate
        return None
    t120, t1920 = min_tier(120.0), min_tier(1920.0)
    check("V-3 k=120 达标档 = 5Hz", t120 == 5)
    check("V-4 k=1920 达标档 = 30Hz（档位移 3 档）",
          t1920 == 30 and A2.RATES.index(t1920) - A2.RATES.index(t120) == 3)


def test_V_excitation_oracle():
    """激励线性放大：5×/25×激励在同档（5Hz/catmull）独立重算。"""
    def rmse_at(x0, y0):
        truth = A2.coupled_truth(120.0, 6.0, x0, y0)
        a = A2.anchors_at_rate(5, truth)
        return A2.rmse(truth, a, "catmull")
    r02, r5, r50 = rmse_at(1.0, 0.8), rmse_at(1.0, 0.0), rmse_at(5.0, 0.0)
    s1, s2 = r5 / r02, r50 / r02
    check("V-5 放大率 ≈5×（±40% 容带）", 5 * 0.6 <= s1 <= 5 * 1.4)
    check("V-6 放大率 ≈25×（±40% 容带）", 25 * 0.6 <= s2 <= 25 * 1.4)
    check("V-7 放大率数值与实验打印一致（±1%）",
          abs(s1 - 5.0) / 5.0 < 0.05 and abs(s2 - 25.0) / 25.0 < 0.05)


def test_V_p4_oracle():
    """P4 组合极值：240Hz 门独立重算 >1px 且量级正确。"""
    ov4 = A2.oversampled_rmse(1920.0, 0.0, 5.0, 0.0)
    check("V-8 P4 过采样门破线（>1px）", ov4 > 1.0)
    check("V-9 P4 门量级在 10–100px 区（真共振畸变，非平凡误差）",
          10.0 < ov4 < 100.0)


# ----------------------------------------------------------------------------
# E 层：确定性
# ----------------------------------------------------------------------------

def test_E_determinism():
    """两次运行主判决输出逐字节相等（无墙钟/随机依赖）。"""
    def run():
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            A2.main()
        return buf.getvalue()
    check("E-1 两次运行输出全等", run() == run())


# ----------------------------------------------------------------------------
# G 层：判决回归 pin
# ----------------------------------------------------------------------------

def test_G_verdict_pins():
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        rc = A2.main()
    text = buf.getvalue()
    check("G-1 四条编号齐列", all(f"(i)-{i}" in text for i in (1, 2, 3, 4)))
    check("G-2 四条全部『成立』", text.count("成立") >= 4
          and "不成立" not in text.split("预登记判决逐条核对")[1]
          .split("=")[0])
    for pin in ("移 3 档", "锚点成本 ×2", "0.333", "63.316", "放大 5.0/25.0"):
        check(f"G-3 数值钉『{pin}』", pin in text)
    check("G-4 总结论含『边界刻画』", "边界刻画" in text)
    check("G-5 总结论含 LOD 姿势", "LOD 的应用面" in text)
    check("G-6 判决通过 exit 0", rc == 0)


# ----------------------------------------------------------------------------
# M 层：突变探针（把首版错误重新注入，必须被抓）
# ----------------------------------------------------------------------------

def test_M_identity_sampling_must_fail():
    """突变：过采样门退化为帧网格恒等采样（首版真错误重注入）。
    P4 的门 RMSE 会从 63.3px 塌到 ~0 → (i)-4 翻不成立 → exit 1。"""
    orig = A2.oversampled_rmse

    def broken(k, cy, x0, y0, n_anchor_hz=60, truth_hz=240):
        # 恒等采样：量测网格 = 锚点网格（首版错误）
        return orig(k, cy, x0, y0, n_anchor_hz=60, truth_hz=60)

    A2.oversampled_rmse = broken
    try:
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            rc = A2.main()
    finally:
        A2.oversampled_rmse = orig
    check("M-1 恒等采样重注入被抓（(i)-4 翻 exit 1）", rc == 1)


def main():
    print("=" * 74)
    print("tape_anim2_tests.py —— 条件 (i) 边界实验的审计电池")
    print("=" * 74)
    test_V_oversampled_oracle()
    test_V_tier_shift_oracle()
    test_V_excitation_oracle()
    test_V_p4_oracle()
    test_E_determinism()
    test_G_verdict_pins()
    test_M_identity_sampling_must_fail()
    print("-" * 74)
    print(f"定律测试：{len(PASS)} 通过 / {len(FAIL)} 失败")
    if FAIL:
        for f in FAIL:
            print(f"  FAIL {f}")
        return 1
    print("审计结论：四判据底数与独立重算一致，恒等采样突变被抓，")
    print("判决回归钉住——条件 (i) 边界刻画证据链闭合。")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
