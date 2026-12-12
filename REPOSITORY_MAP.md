# Planex Repository Map

> 一页看懂这个仓库的分层地理。每个顶层目录 = 一层地层（stratum），
> 带着自己的纪元、职责与退场条件。这个仓库不是一个项目，是一条
> **证伪驱动的研究线**的完整地层记录：范式在演化，旧层不删——
> 旧层是差动基线与审计证据，新层永远对着旧层证明自己。

## 一句话版本

| 你要什么 | 去哪 |
| --- | --- |
| 七抽象内核（当前发货范式，v0.7–v0.8） | `src/` `include/` `tests/` |
| 当前沿示与教程 | `examples/` |
| 理论文档、ADR、概念 | `docs/` |
| 研究测量数据（只进不改） | `instruments/intentflow/observations/` |
| 质量脚本（审计/检查器） | `scripts/` |
| ~~带式范式研究线（已整体退役，ADR-0058）~~ | ~~`conv/`~~（git 历史 2ccdc65） |
| 历代范式地层（差动基线，CI 负重） | `instruments/intentflow/baseline/` `instruments/intentflow/derivation/` |
| 一次性净室重推（已冻结） | `v4/` |

## 地层总表

| 目录 | 范式 | 纪元 | 规模 | CI | 状态 |
| --- | --- | --- | --- | --- | --- |
| `src/` `include/` `tests/` | 七抽象 px_*（发货） | 2026-11 → 今 | 21+5+16 文件 | ✓ 主套件 | 活跃 |
| `examples/` | — | 2026-12-04 止 | 47 文件 | ✓ | 活跃 |
| `docs/` | — | 58 次提交 | 107 文件 | ✓ docs.yml | 活跃 |
| `instruments/intentflow/observations/` | — | 3 次提交 | 6 文件 | — | 只进不改 |
| `scripts/` | — | 15 次提交 | 20 文件 | ✓ 调用方+CI Gate15（check_adoption_quarantine——ADR-0054 隔离+阶段0门） | 活跃 |
| ~~`conv/`~~ | **已整体退役（ADR-0058）：产出已收成——tape 核即发货核（ADR-0056），角色映射入 ADR-0048；删前 9/9+35 律绿，文件在 git 历史 2ccdc65** | 2026-12-08 → 2026-12-11 | 0 文件 | 已收成 | 已退役出树 |
| ~~`v6/`~~ | **已消解（ADR-0056）：带核迁入 src/（tape_kernel.c + planex_surface.c + include/planex/tape_kernel.h），律电池与 bench 升 tests/，目录不复存在** | ADR-0052→0056 | 0 文件 | ✓ 电池108+差动门九层（13/13+10/10+21/21+11/11+8/8+10/10+交互S1–S6+命中Q1–Q5+布局L1–L4）+bench——已入CI（ci.yml两job）——发货核正典语义面全闭合 | **候选地层（门内）** |
| `instruments/intentflow/baseline/` | 意图流（ifl_） | ADR-0025 冻结 | 12 文件 | ✓ **差动门+golden** | 冻结基线 |
| `instruments/intentflow/derivation/` | 第五次推导（if5_） | ADR-0026..28 | 39 文件 | ✓ 8 套件+差动 | 冻结基线 |
| ~~`v4/`~~ | 四抽象净室重推（**ADR-0057 已删出树**，git 历史 e993588） | 1 次提交 | 0 文件 | ✗ | 已退役出树 |
| `build/` | — | — | — | — | 产物，gitignore |

## 逐层职责

### 1. 发货层（七抽象，`src/` + `include/` + `tests/`）

> 带核热路径已按 ADR-0059 优化：`v6_tape_fold` O(n) 头扫 → O(窗口)直取
> （增量 fold p99 中位 0.41ms → 0.25ms，−38.9%），108 律 + 41 律 + 17 例句
> 全等性证明留档于 ADR-0059。

根 `README.md` 所述范式的实现：Estimate/Relation/Closure/Perception/
px_loop/意图编译/px_interaction 七抽象，C17、零依赖、stdout-only。
`Makefile` 与 `CMakeLists.txt` 只管这一层（+examples）。命名空间
`px_*`。**这是当前用户面**。

### 2. 研究前线（`conv/`，带式范式）

> 0058 已退役 conv/（git 历史 2ccdc65）；0060 清空仓内 Python。
> 0061 已执行完毕（P1-P3 全落地）：testing.md 布局约法 +
> tests/MANIFEST 单一清单 + coverage 路 + PX_TEST_SEED 协议 +
> ASan Gate 5（首跑抓两个真缺陷已修）+ Xvfb 渲染冒烟 + 五突变
> 基线 5/5 + 考古五套件归档 tag archaeology-suites-2026-12-12 +
> linux-make job 退役（CI 收敛 cmake 单轨）+ nightly.yml 慢门
> 落成。落地 ADR：0061a（含两处对原案的诚实修正：考古是五件非
> 八件；measurements 出树被拒绝——64KB 无膨胀问题且 0051 活链）、
> 0061b。差动门与文档门全程零改动。

ADR-0035 起的研究线，仓库当前的活跃前沿。`conv/` 内部再分两个
地层，别混淆：

- **`conv/` 根部**（`cnv_*`，C）：对话内核 spike——会话类型 uptake
  协议、ADICO 制度文法、修复 chunk、黑板议程，9 个测试套件，
  自持 `conv/Makefile`，ADR-0035..0047 落地。与 `conv/tape` 是
  **同一条研究线的两个地层**，不是两个项目。
- **`conv/tape/`**：带式范式本体。Python 参考内核（`tape_kernel.py`，
  37 定律）+ C 腿（35 定律）+ TS 腿（`ts/tape_bind.ts`， 19 定律），
  四个证伪实验 + 各自审计电池，交付物报告 .docx/.pdf + 证据日志
  `*_LOG.txt`。运行命令见 `conv/tape/README.md`。

`conv/` 与根构建完全隔离（独立 Makefile、自己的 .gitignore），
对发货层零侵入。

- **`v6/`**：带式范式的 C17 地层（ADR-0052）：从 `conv/tape/c`
  的冻结证据腿提升（lineage 注明 @058c77b，原腿不删不改），
  `v6_` 命名空间 + 自持 Makefile + 自述 README（一条命令/
  地层内容/数据索引/诚实边界——`v6/README.md`）+ **差动门
  三层**：层一 E2 惯用法、层二种子流锁步、层三表面完备门
  （21/21——时间函数/置信流/显式快照/分叉定律/动画随快照
  消亡/closure 生命周期状态机，全部两核锁步）+ 层四后端门
  （11/11——ADR-0053 a11y 适配器面：attach 全折叠排空/稳态
  增量排空/环容量律/通告率非回归/适配器纯度，发货 a11y 环
  vs v6 排空 fold 锁步）+ 层五 window/fb 门（8/8——present
  帧渲染 fold/max-frames 自关律/事件从带来/像素面世界 fold/
  渲染纯度，发货 headless+fb vs v6 渲染 fold 锁步）+ 层六
  font 门（10/10——metrics 合同/字形确定性/越界回退/渲染
  位面导出/纯度，ADR-0053 三面全实测；交互/命中面经边界
  判定归内核语义列，不开第四面）+ 62/62 定律电池（8 律 + fuzz
  + 构造律 C1–C10：undo=移游标、fold 局性、协议原子性、压缩
  9a–9e+显现不变、周期快照锚定等价、约束求解=fold 预算步、
  会话类型完整形（分支⊕/&+递归μ+对偶）、LOD 强判官双向阶梯
  +anim2 边界像素级、Suchman 三臂对照（C9）、帧神圣律渲染面
  R1–R4（C10））+
  内核机制 `v6_tape_compact`/`v6_tape_snapshot_before`/
  `v6_proto_compile`（分支协议编译器）+ bench（p99 物理契约）+ **差动门（两层，v5 三层形状）**：一个
  二进制链双核（发货七抽象核从 `src/` 原样编译为参照臂）——
  层一 E2 惯用法 500 步锁步 + push 镜像臂（G6——写一即通告的旧形状搬上带，500/500 撕裂同率）+ 范式伴随（G7 undo/why/零 gap）：发货臂复现冻结数字（1000 频道/
  500 撕/1000 菱形），v6 臂 0 撕/500 频道/500 菱形、世界逐字节
  一致；层二 10k-op 种子流（move/undo/redo 锁步 + 对齐脊柱：
  v6 待定未来数 == 发货 redo 栈深）+ undo/redo 分歧行政登记
  （线性带 vs 快照栈）+ 5k 步规模臂（数据
  `v6/tests/v6_differential*.csv`）。根构建零感知（v5 纪律）；
  晋级为发货面需未来 acceptance ADR + 生态条件（ADR-0052
  CAVEATS，未弃权）。

### 3. 差动基线层（`instruments/intentflow/baseline/` + `instruments/intentflow/derivation/`，勿动勿删）

这是“仓库乱”观感的**主要来源**，但它们不是垃圾，是 CI 负重墙：

- `instruments/intentflow/baseline/`（`ifl_`，意图流垂直切片，ADR-0025）：**冻结差动基线**。
  CI 明文规则——rewrite may extend, never alter（V1/V9）。
- `instruments/intentflow/derivation/`（`if5_`，第五次推导，ADR-0026..0028）：被提升的核，8 个
  测试套件 + **差动门**（对冻结 slice 逐案比对）+ golden 字节比对
  （计算器 demo 帧必须逐字节等于 `instruments/intentflow/derivation/client/tests/golden/`）。

删它们 = 拆掉差动门 = v5 的"没退化"失去证明物。它们的存在方式
就是“冻结在原地”。

### 4. 已退役层（~~`v4/`~~，ADR-0057 删出树，git 历史 e993588）

四抽象的一次性净室重推（upgrading 期间的一次性对照），1 次提交，
2026-08-31 后零活动，CI 不碰、构建不碰、无 README。三问皆否的死层
判定成立，已按本仓惯例走 ADR-0057 退役出树（判定与 ADR 在案，
文件在 git 历史）。

### 5. 脚手架层

`docs/`（107 文件：concepts 五态、decisions 七态 50 ADR、how-to、
reference、tutorials——ADR-0009“五段五类演进史”是全仓的方法论核心）；
`scripts/`（check_* 质量闸门，被 CI 调用）；`instruments/intentflow/observations/`（研究
测量原始数据，只进不改）。

## 为什么仓库长这样（入场/退场规则）

1. **入场**：每个新范式地层都带 ADR + 差动门进场（slice→v5 如此，
   conv/tape 亦然：三腿各自审计 + 对内核零侵入承诺）。
2. **退场**：地层退役走显式 ADR（如 ADR-0009 essence-rederivation
   的处置范式、ADR-0048 处置 ADR-0009 本身）。**没有一层是被
   静默删除的**——删除会摧毁差动基线与审计证据。
3. **判定手感的规则**：看起来“乱”的目录，问三个问题——有 ADR
   吗？被 CI 负重吗？是差动基线吗？三问皆否（如 `v4/`）才是
   死层候选。
