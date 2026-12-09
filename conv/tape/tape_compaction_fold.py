#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
tape_compaction_fold.py — 压缩后 fold 姿态重测（tape_compaction 登记的
未重测边界，补齐）
=====================================================================

tape_compaction.py 的 Known-issues 边界原文：

    the fold postures were NOT re-measured on the compacted tape,
    and the why-chain into the compacted history terminates at the
    snapshot by design.

本腿补前半句：同词表负载、同档位、同压缩策略（W=1000、每 1000 条
压缩），量压缩带上的 fold 姿态——

1. 全量 fold p99（压缩后带 = 快照 + 窗口：fold 从 O(n) 变 O(W+1)——
   这是压缩带来的显现路径收益，必须实测）
2. 显现等价性全程断言（与 tape_compaction 相同的解析参照）
3. 对照：无紧缩基线（tape_memory_ceiling 的同机同日数字）与
   压缩后数字并排落 CSV

自判 exit code：
- 显现等价破 → exit 3
- fold 姿态劣化（压缩后 p99 > 无紧缩 p99）→ exit 4（压缩改变了
  显现路径的成本结构——不可接受）
- 测量完整性破 → exit 1
- 全过 → exit 0

运行：python3 conv/tape/tape_compaction_fold.py
产物：tape_compaction_fold.csv + TAPE_COMPACTION_FOLD_LOG.txt
"""

import gc
import os
import sys
import time
import tracemalloc

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tape_kernel import Tape, ActorKind
from tape_compaction import compact, world_pair, WINDOW, COMPACT_EVERY

RUNGS = [10_000, 50_000, 100_000, 250_000, 500_000]

PASS = []
FAIL = []


def check(name, cond, detail=""):
    (PASS if cond else FAIL).append(name)
    if not cond:
        print(f"  FAIL {name} {detail}")


def p99(samples):
    s = sorted(samples)
    return s[min(int(0.99 * len(s)), len(s) - 1)] * 1000.0


def build_and_compact(n):
    """同 tape_compaction 的构建+压缩路径，等价断言同款。"""
    t = Tape(name="fold")
    v = 0
    chips = tools = 0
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
            if world_pair(t) != (chips, tools):
                return None, (chips, tools)
    return t, (chips, tools)


def main() -> int:
    here = os.path.dirname(os.path.abspath(__file__))
    rows = []
    print("entries,compacted_len,full_fold_p99_ms_compacted,"
          "full_fold_p99_ms_uncompacted_ref,equiv")

    # 无紧缩参照 p99（同机同日重测，不引用旧 CSV——对照须同环境）
    for rung in RUNGS:
        gc.collect()
        t, ref = build_and_compact(rung)
        if t is None:
            print("SELF-JUDGE: FAIL (appearance equivalence broke)")
            return 3
        equiv = world_pair(t) == ref
        check(f"显现等价 @rung {rung}", equiv)

        # 压缩带全量 fold p99（30 次采样）
        samples_c = []
        for _ in range(30):
            t0 = time.perf_counter()
            t.fold(lambda acc, e: acc, 0)
            samples_c.append(time.perf_counter() - t0)
        p99_c = p99(samples_c)

        # 无紧缩同长度带的对照 fold（重建一条 n 条的纯带）
        t_u = Tape(name="ref")
        v = 0
        for i in range(rung):
            kind = "estimate.chips" if (i % 2 == 0) else "estimate.tools"
            v = (v * 31 + 7) % 100000 + 1
            t_u.append(kind, {"v": v}, actor=ActorKind.HUMAN)
        samples_u = []
        for _ in range(30):
            t0 = time.perf_counter()
            t_u.fold(lambda acc, e: acc, 0)
            samples_u.append(time.perf_counter() - t0)
        p99_u = p99(samples_u)

        check(f"压缩后 fold 不劣于无紧缩 @rung {rung}", p99_c <= p99_u,
              f"{p99_c:.2f} vs {p99_u:.2f}")
        rows.append((rung, len(t), p99_c, p99_u, equiv))
        print(f"{rung},{len(t)},{p99_c:.2f},{p99_u:.2f},{equiv}")
        del t, t_u
        gc.collect()

    csv_path = os.path.join(here, "tape_compaction_fold.csv")
    try:
        with open(csv_path, "w") as f:
            f.write("# tape_compaction_fold — the compacted tape's fold "
                    "posture, re-measured (closing the registered "
                    "not-re-measured boundary)\n")
            f.write("entries,compacted_len,full_fold_p99_ms_compacted,"
                    "full_fold_p99_ms_uncompacted_ref,equiv\n")
            for r in rows:
                f.write(f"{r[0]},{r[1]},{r[2]:.2f},{r[3]:.2f},{r[4]}\n")
    except OSError as e:
        print(f"SELF-JUDGE: FAIL (csv: {e})")
        return 1

    if any(r[4] is False for r in rows):
        print("SELF-JUDGE: FAIL (equiv)")
        return 3
    if any(r[2] > r[3] for r in rows):
        print("SELF-JUDGE: FAIL (fold posture regressed)")
        return 4
    print(f"\n压缩带 fold p99 @5e5 = {rows[-1][2]:.2f} ms（无紧缩同长度 "
          f"对照 {rows[-1][3]:.2f} ms）——显现路径 O(n)→O(W) 的实测")
    print("SELF-JUDGE: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
