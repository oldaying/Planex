# v6 — 带式范式的 C17 地层（ADR-0052）

自持地层：`v6_` 命名空间，自建 Makefile，根构建零感知。从冻结证据腿
`conv/tape/c @ 058c77b` 提升（promotion-copy，原腿不删不改——它是
ADR-0051 登记的仪器）。

## 一条命令

```
make -C v6 test     # 电池 108 + 差动门 13/13 + 门二 10/10 + bench 判决
```

全部要求 exit 0。任何 FAIL = 地层破——不修不许提交。

## 地层里有什么

- `src/tape_kernel.c` + `include/v6/tape_kernel.h`（~1.1k 行）：
  带本体（Entry/append/cursor/fold/justification）+ 协议（会话类型
  完整形：分支 ⊕/&、递归 μ、对偶——编译器 `v6_proto_compile` +
  分支感知步进 `v6_session_step_ext`）+ 机制（带尾压缩
  `v6_tape_compact`、快照锚定 `v6_tape_snapshot_before`）+
  LOD/帧预算 + 注意力账本 + 排列不变量。
- `tests/tape_tests.c` + `tape_c6..c10.h`（~1.7k 行电池头）：
  108 律——8 母律 + fuzz（1000 随机带）+ fuzz2（400 带 ×
  压缩/快照混入 × 五结构不变量）+ 构造律 C1–C10。
- `tests/test_v6_differential.c`（门层一，13/13）：一个二进制链
  双核——发货七抽象核（`src/` 原样编译）为参照臂。E2 惯用法
  500 步锁步 + push 镜像臂（G6）+ 范式伴随（G7）。
- `tests/test_v6_differential2.c`（门层二，10/10）：10k-op 种子
  流 + undo/redo 锁步 + 5k 步规模臂（v5 差动三层形状）。
- `tests/v6_bench.c`：p99 物理契约——append ~1.3µs @ 10 万条、
  增量 fold 亚毫秒、折后 fold ~µs、快照锚定 ~µs，全部远低于
  100ms 直接操纵档。

## 数据

- `tests/v6_differential.csv` / `v6_differential2.csv`：两层的
  测量输出（提交在库——它们是测量数据，不是构建产物）。

## 诚实边界（ADR-0052 原句）

特性平价**不宣称**（无 a11y/窗口/字体/交互后端移植）；生态条件
（第二贡献者或第二仓库）**未满足且不豁免**；adoption（换发货面）
是未来 ADR 的决定，本地层只供其引用的数字。断裂缝合（linear band
vs 快照栈的历史分歧）、母本 Python 腿的 `inside(x,x)` 静默笔误等
诚实发现——见 ADR-0052 Known issues，共七条登记。

## 命名

`v6_`（不是 `px_`——非发货面；不是 `tape_`——与隔离腿符号
隔离，二者可链入同一差动二进制）。
