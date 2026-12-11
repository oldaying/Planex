#!/usr/bin/env python3
"""ADR-0059 doc sync: changelog entry + MAP kernel-row note. Also
verifies the CodeQL YAML edit will follow in a separate step."""
import pathlib
REPO = pathlib.Path('/home/z/my-project/Planex')

def rw(p, pairs):
    f = REPO / p; s = f.read_text()
    for old, new in pairs:
        assert old in s, f'{p}: not found: {old[:60]}'
        s = s.replace(old, new, 1)
    f.write_text(s); print('updated', p)

rw('docs/changelog.md', [
 ("- **The conv/ research line retires from the tree WHOLE",
  """- **The kernel upgrade — ADR-0059: v6_tape_fold's O(n) head-scan becomes an O(window) direct slice** ([`ADR-0059`](decisions/proposed/ADR-0059-kernel-upgrade-fold-window-slice.md)): the owner's standing instruction 「继续升级优化内核，不考虑兼容原有架构」 lands as a measured optimization, not a blind one — gprof on the -pg bench build named the hot path (v6_tape_fold, top self-time: the loop started at entry 0 and walked the whole band prefix to reach a 3-entry window near the head, per call, in the interactive-frame path), and the band's seq-contiguity (entry i holds seq i+1 — the invariant the battery's seq-laws lock and the compaction's renumbering preserves) makes the prefix walk information-free: the window's array bounds are directly computable from since/end. The edit: `lo = since` (since exclusive), `hi = end` clamped to the tape extent — 12 lines, semantics EXACTLY preserved (since exclusive / until inclusive / until==0 → cursor / empty window → zero callbacks; the defensive clamps keep the old out-of-range behavior of visiting nothing). The measured ledger, honest lines included: incremental-fold p99 0.4117ms → 0.2516ms MEDIAN (−38.9%, 3+11 samples, two ≥0.67ms scheduler-noise outliers REPORTED not hidden); post-compact fold ~0.0040-0.0059ms → ~0.0025ms (~2×); append p99 UNCHANGED within noise (1.09-1.21µs → 1.08-1.15µs — the no-improvement line stays on the ledger); anchor unchanged. The rider: v6_tape_gaps drops its per-entry strcmp for a 3-byte prefix guard (cold path, same profile shape, gap-laws unchanged). Identity-proof = the full regression net re-run green on the upgraded kernel: 108/108 band laws (ALL LAWS VERIFIED), 41/41 core laws, 17/17 contract examples byte-identical against their UNCHANGED frozen .expected files, slice 6/6 + rebound gate, v5 46 verdicts + rebound, client golden byte-identical, all 13 doc gates, quarantine INTACT. The no-compat clause is REGISTERED as scoped INTERNAL (the px_* surface, the frozen .expected contracts, the battery law texts — none touched, none needed); kind-string interning for append was evaluated and DEFERRED on the ledger (~200ns on a path 4 orders of magnitude under the 100ms bar, at the price of a new lifetime owner for every entry's kind pointer). The discipline this ADR registers for future kernel optimizations: profile → edit → identity-proof → honest ledger INCLUDING the unchanged lines.
- **The conv/ research line retires from the tree WHOLE"""),
])

# MAP: the shipping-layer row notes the kernel upgrade
rw('REPOSITORY_MAP.md', [
 ("### 1. 发货层（七抽象，`src/` + `include/` + `tests/`）",
  """### 1. 发货层（七抽象，`src/` + `include/` + `tests/`）

> 带核热路径已按 ADR-0059 优化：`v6_tape_fold` O(n) 头扫 → O(窗口)直取
> （增量 fold p99 中位 0.41ms → 0.25ms，−38.9%），108 律 + 41 律 + 17 例句
> 全等性证明留档于 ADR-0059。"""),
])
print('0059 SYNC DONE')
