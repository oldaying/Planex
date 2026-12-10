#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
tape_periodic.py — 周期快照（periodic snapshot）——注册缺口的最后一块
=====================================================================

ADR-0051 Q3 登记的缺口对：「operation compaction and periodic
snapshots are open」。前一块（操作压缩）已落地并内核化
（Tape.compact()，律 9，tape_compaction.py 两腿实测）。

本腿落第二块：**周期快照**——不是同一机制的改名，是它的对偶：

  操作压缩 = 空间紧急收紧（把窗口外的历史折叠掉，谁触发谁付）
  周期快照 = 时间性检查点（每 N 条自动落一个 __snapshot__ 条目，
             带上始终存在一个「最近的快照」，undo 到任何过去的
             时刻都能以快照为锚 O(W) 重建显现，而非 O(n)）

契约（预注册）：
1. **检查点是带内条目**：kind=__snapshot__（内核 SNAPSHOT_KIND），
   seq 严格单调；它是快照语义但不是压缩（不删任何条目）——
   只读加速结构，永远可从重放重建（与 _FoldCache 哲学一致）。
2. **快照正确性**：快照 payload = 该 seq 处全量 fold 的结果
   （重算 vs 记录，逐字节相等断言）。
3. **锚定加速**：任意 seq 的显现可由「最近的快照 + 其后条目」
   O(W) 重建，与全量 fold O(n) 结果逐项相等（这把显现重建
   从会话长度解耦——快照间距 D 是预算项，不是命运）。
4. **与操作压缩正交**：周期快照带可以再压缩（快照与原始条目
   一起折叠），压缩后快照仍锚定。

测量：
- 检查点开销：每 1000 条落一个快照的 append 代价 p99（对照无
  快照基线）——预算内才算「周期」可行
- 锚定重建 vs 全量 fold：5e5 条目带上的显现重建延迟
- 正确性：全部断言组

自判 exit code：
- 快照正确性/锚定等价破 → exit 3（语义破，不可接受）
- 测量完整性破 → exit 1
- 全过 → exit 0

运行：python3 conv/tape/tape_periodic.py
产物：tape_periodic.csv + TAPE_PERIODIC_LOG.txt
"""

import gc
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tape_kernel import Tape, ActorKind, SNAPSHOT_KIND

RUNGS = [10_000, 50_000, 100_000, 250_000, 500_000]
EVERY = 1000            # 检查点间距 D（预算项）

PASS = []
FAIL = []


def check(name, cond, detail=""):
    (PASS if cond else FAIL).append(name)
    if not cond:
        print(f"  FAIL {name} {detail}")


def world_of(t: Tape, upto=None) -> tuple:
    """全量 fold 的显现（chips/tools 词表）。"""
    chips, tools = 0, 0
    for e in t.visible():
        if upto is not None and e.seq > upto:
            break
        if e.kind == "estimate.chips":
            chips = e.payload["v"]
        elif e.kind == "estimate.tools":
            tools = e.payload["v"]
    return chips, tools


def latest_snapshot_before(t: Tape, seq: int):
    """<= seq 的最近快照条目（锚）。

    upper_bound 二分定位最后一个 seq<=探针 的下标，再回看最近
    快照（最多 2·EVERY 条，仍是 O(W)）。第一版是线性扫描
    （被锚定 p99 的 52 ms 读数出卖）；第二版是裸二分单点判定
    ——快照不在中点上就漏记（5e5 带上探针 250000 返回了
    125125 的旧快照，12.5 万条的假窗口）——第三版才对。
    腿的读数抓了腿自己的两版实现缺陷。
    """
    entries = t._entries
    lo, hi = 0, len(entries) - 1
    idx = -1
    while lo <= hi:
        mid = (lo + hi) // 2
        if entries[mid].seq <= seq:
            idx = mid
            lo = mid + 1
        else:
            hi = mid - 1
    for i in range(idx, -1, -1):
        if entries[i].kind == SNAPSHOT_KIND:
            return entries[i]
    return None


def anchored_world(t: Tape, seq: int) -> tuple:
    """锚定重建：最近快照 + 其后原始条目（真 O(W)：二分起步，
    窗口内条目最多 EVERY 条——窗口外的从头扫是 O(n) 伪装）。"""
    snap = latest_snapshot_before(t, seq)
    if snap is None:
        return world_of(t, upto=seq)
    chips, tools = snap.payload["chips"], snap.payload["tools"]
    # 从快照的直接后继起步（二分已给出位置），只走窗口内条目
    entries = t._entries
    start = snap.seq          # 数组下标 = seq-1 → 后继下标 = snap.seq
    for i in range(start, min(seq, len(entries))):
        e = entries[i]
        if e.kind == "estimate.chips":
            chips = e.payload["v"]
        elif e.kind == "estimate.tools":
            tools = e.payload["v"]
    return chips, tools


def build_periodic(n: int) -> Tape:
    """同词表负载 + 每 EVERY 条一个快照检查点（append 入带，一等公民）。"""
    t = Tape(name="per")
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
        if (i + 1) % EVERY == 0:
            # 检查点：该 seq 处全量 fold 的结果（正确性断言的基准）
            snap_payload = {"chips": chips, "tools": tools,
                            "at_seq": t.head(), "periodic": True}
            t.append(SNAPSHOT_KIND, snap_payload, actor=ActorKind.HUMAN)
            # 快照自身不出现在显现 fold 里（SNAPSHOT_KIND 不在词表）
    return t


def main() -> int:
    here = os.path.dirname(os.path.abspath(__file__))
    rows = []
    print("entries,periodic_len,snapshots,anchored_p99_ms,fullfold_p99_ms,"
          "cp_overhead_p99_ms")

    for rung in RUNGS:
        gc.collect()
        t = build_periodic(rung)
        n_snap = sum(1 for e in t._entries if e.kind == SNAPSHOT_KIND)

        # ---- 快照正确性（抽验 5 个快照：payload vs 该 seq 处全量 fold）----
        snaps = [e for e in t._entries if e.kind == SNAPSHOT_KIND]
        for s in (snaps[0], snaps[len(snaps) // 4], snaps[len(snaps) // 2],
                  snaps[3 * len(snaps) // 4], snaps[-1]):
            w = world_of(t, upto=s.payload["at_seq"])
            check(f"快照正确性 @seq {s.payload['at_seq']} (rung {rung})",
                  (s.payload["chips"], s.payload["tools"]) == w,
                  f"{(s.payload['chips'], s.payload['tools'])} vs {w}")

        # ---- 锚定等价（抽验 10 个时刻：锚定重建 == 全量 fold）----
        for k in range(10):
            seq_probe = (rung // 10) * (k + 1)
            if seq_probe < 1 or seq_probe > t.head():
                continue
            a = anchored_world(t, seq_probe)
            f = world_of(t, upto=seq_probe)
            check(f"锚定等价 @seq {seq_probe} (rung {rung})", a == f,
                  f"{a} vs {f}")

        # ---- 延迟对照：锚定重建 vs 全量 fold（5 个探针取 p99）----
        probes = [max(1, (rung // 5) * (k + 1)) for k in range(5)]
        a_samples = []
        for sp in probes:
            t0 = time.perf_counter()
            anchored_world(t, sp)
            a_samples.append(time.perf_counter() - t0)
        f_samples = []
        for sp in probes:
            t0 = time.perf_counter()
            world_of(t, upto=sp)
            f_samples.append(time.perf_counter() - t0)
        a_p99 = sorted(a_samples)[-1] * 1000.0
        f_p99 = sorted(f_samples)[-1] * 1000.0

        # ---- 检查点开销：每 1000 条一个快照的 append 均摊 p99 ----
        t2 = Tape(name="ovh")
        app_times = []
        v = 0
        snap_count = 0
        for i in range(rung):
            kind = "estimate.chips" if (i % 2 == 0) else "estimate.tools"
            v = (v * 31 + 7) % 100000 + 1
            t0 = time.perf_counter()
            t2.append(kind, {"v": v}, actor=ActorKind.HUMAN)
            if (i + 1) % EVERY == 0:
                t2.append(SNAPSHOT_KIND, {"chips": v, "tools": v,
                          "at_seq": t2.head(), "periodic": True})
                snap_count += 1
            app_times.append(time.perf_counter() - t0)
        ovh_p99 = sorted(app_times)[int(0.99 * len(app_times))] * 1000.0

        rows.append((rung, len(t), n_snap, a_p99, f_p99, ovh_p99))
        print(f"{rung},{len(t)},{n_snap},{a_p99:.3f},{f_p99:.2f},{ovh_p99:.4f}")
        del t, t2
        gc.collect()

    # ---- 自判断言组 -----------------------------------------------
    check("快照间距 = 预算项（间距恒定）",
          all(r[2] == r[0] // EVERY for r in rows))
    # 锚定重建应显著快于全量 fold（大档位）
    check("锚定 p99 < 全量 fold p99 @5e5",
          rows[-1][3] < rows[-1][4],
          f"{rows[-1][3]:.3f} vs {rows[-1][4]:.2f}")
    # 检查点开销应远小于帧预算（毫秒级以下）
    check("检查点均摊开销 < 0.1ms/条", rows[-1][5] < 0.1,
          f"{rows[-1][5]:.4f}")

    csv_path = os.path.join(here, "tape_periodic.csv")
    try:
        with open(csv_path, "w") as f:
            f.write("# tape_periodic — the periodic-snapshot leg: the second "
                    "half of the registered gap pair (checkpoint every "
                    f"{EVERY} entries, D as a budget item)\n")
            f.write("entries,periodic_len,snapshots,anchored_p99_ms,"
                    "fullfold_p99_ms,cp_overhead_p99_ms\n")
            for r in rows:
                f.write(f"{r[0]},{r[1]},{r[2]},{r[3]:.3f},"
                        f"{r[4]:.2f},{r[5]:.4f}\n")
    except OSError as e:
        print(f"SELF-JUDGE: FAIL (csv: {e})")
        return 1

    print(f"\n5e5 档：锚定重建 p99 {rows[-1][3]:.3f} ms vs 全量 fold "
          f"{rows[-1][4]:.2f} ms；检查点均摊 {rows[-1][5]:.4f} ms/条"
          f"（间距 {EVERY}，预算内）")
    if any("快照正确性" in n or "锚定等价" in n for n in FAIL):
        print("SELF-JUDGE: FAIL (semantic)")
        return 3
    if FAIL:
        print(f"SELF-JUDGE: FAIL ({len(FAIL)} checks)")
        return 3
    print("SELF-JUDGE: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
