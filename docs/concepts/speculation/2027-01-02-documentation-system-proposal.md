> **Status**: Speculation — **v1, undecided, under revision**. Not yet ruled on ([ADR-0131](../../decisions/proposed/ADR-0131-the-research-charter.md)'s admission rule: a speculation names the essence question it would settle). Written in Chinese at 2027-01-02; the survey behind it is [`research/2027-01-02-documentation-system-survey.md`](../../research/2027-01-02-documentation-system-survey.md). After an external review and a second survey round taken outside the project ([`research/2027-01-02-documentation-system-survey-2-outside-in.md`](../../research/2027-01-02-documentation-system-survey-2-outside-in.md)), this page is kept as the record of v1: **§1's "claims are computed from records" is withdrawn — canonical pages are attestations, not projections (ISO 15489; the review's §2)**; the claims ledger becomes a Toulmin-style argument ledger with GRADE-style certainty; `direction` becomes prediction/postdiction with a registration protocol. A v2 is to be written after a third survey round; nothing here is implemented, and nothing here should be. / 方案 v1，**未裁决、修订中**：保留为记录；§1 的「主张由记录算出」撤回，改为见证（attestation）；v2 待第三轮调研后写；全部未实施。

# Planex 文档体系方案（PDS）：记录、主张、视图

## 0. 本提案要解决的本质问题

**一个研究型项目的文档体系，怎样让每一条陈述都可审计？**

ADR-0131 把项目定位为研究项目：交付物是可证伪的主张，库是证明仪器。这一周的清扫证明了一件事：十五道形式门禁全绿时，正门页面可以整整十三个版本描述一条已退役的线。所以问题不是「文档写得够不够多」，而是**读者（包括六个月后的维护者自己）凭什么知道一页说的是已证、现存、还是设想；凭什么把一条主张追到它底下的测试**。

**方向声明**：本提案在实施之前写成（forward），依据是调研记录的 `[全文]` 来源；它本身不是结论，是一组待裁决的设计决定。

## 1. 第一性原理：文档体系是证明仪器的另一半

内核的公式是 `显示 ＝ 结算(折叠(已提交前缀 ++ 临时后缀))，且在预算之内`（[the derivation](../canonical/2026-12-28-the-derivation.md) §4.1）。把它套在文档体系上，不是修辞，而是设计：

| 公式成分 | 文档体系里的对应物 | 已有的实例 |
|---|---|---|
| 已提交前缀 | **记录**：研究笔记、ADR 正文、已切分的 changelog 节、history、金样、冻结的原稿 | `research/`、`decisions/`、`changelog.md` 的 `[X.Y.Z]` 节、`history/`、`examples/*.expected` |
| 临时后缀 | **提案**：speculation、Proposed 状态的 ADR、`[Unreleased]` | `speculation/`、`decisions/proposed/` |
| 折叠 | **主张**：由记录算出的当前立场——canonical 页 | `canonical/` |
| 结算与呈现 | **视图**：从记录与主张**生成**的东西，不手写第二遍 | `gen_adr_index.sh`、术语表与 `check_doc_freshness` 的计数配对 |
| 一道入账门 | **门禁**：每条改动经同一组检查后提交 | `docs.yml`、`ci.yml`、`make check-*` |
| 律二「显示即投影」 | 派生的事实不手维护（索引、计数、API 签名表） | 索引生成、法则计数与电池配对 |
| 律三「一轮一结算」 | 一腿一节：每腿在自己的日期节下落地，`[Unreleased]` 保持为空 | ADR-0134 |

**理由**：Parnas & Clements 1986 的坏消息是「我们永远找不到从需求推导出程序的完美过程」，好消息是「可以假装」——文档正是假装的载体，所以文档必须携带**方向**与**证据**，否则它就是修辞。Sandve 等 2013 的 Rule 9 要求「把每条文本陈述连到它底下的精确结果」。PEP 1 说「PEP 保存在版本库里，其修订史就是记录」。

## 2. 十条设计决定

### P1 三类内容，一个家

- **记录**（冻结、带日期、只增）：`research/`、`decisions/`（ADR 正文一旦 Status 落定即记录）、`changelog.md` 的版本节、`history/`、金样。
- **主张**（canonical：现状、证伪器、审读日期）：`canonical/`。
- **视图**（生成或配对，从不作为某事实的唯一存放处）：ADR 索引、术语表计数、API 签名表、文档站点、主张账本（P3）。
- **指南**（Diátaxis 四象限，带 `Applies to`）：`how-to/`、`tutorials/`、`reference/`、`faq.md`。
- **提案**（必须命名它要解决的本质问题）：`speculation/`。

**理由**：Diátaxis——"Crossing or blurring the boundaries described in the map is at the heart of a vast number of problems in documentation."；arc42/SEI——先决定「记录什么」再决定「怎么写」。研究项目多出一种内容（证据），它不属于四象限，所以树的顶层按「证据 / 指南」分开，而不是把证据塞进 Explanation。

### P2 文档头：机器可读的认识论地位，覆盖只增不减

每个文档顶部一个注释块（与 ADR 现有的 `freshness` 注释同一形式）：

```
<!-- planex-doc
kind:        claim | state | record | proposal | guide | reference
status:      canonical | live | frozen | proposed
date:        2027-01-02
applies-to:  0.28.0        # 机械的：bump 脚本移动它
reviewed:    2027-01-02    # 人读的：只在真的重读过时才移动
direction:   forward | reconstructed      # 设计文档必填
question:    <这份文档解决的本质问题>       # claim / proposal 必填
falsifier:   tests/test_world.c#L5.61 …   # claim 必填
source:      research/2026-12-28-ui-essence-derivation-memo.md  # 译作必填
-->
```

门禁 `check_doc_frontmatter.sh`：头存在；`kind` 与目录一致；ISO 日期；`applies-to` 等于当前版本（live/guide）；**`applies-to` 与 `reviewed` 分开**——这是对 ADR-0133 的修正：一个戳可以被脚本机械移动，另一个只有重读才配移动（ADR-0133 Q5 指出的漏洞）。像覆盖率地板一样，**没有文档头的文件数只能减少**（棘轮），不必一次补齐 200 个文件。

**理由**：TC39/PEP 的阶段必须写在记录里；本项目已有的 `freshness: { owner, reviewed }` 是它的雏形。

### P3 主张账本：每条主张带证伪器 ID

`canonical/` 的每条主张在文档头里指向能推翻它的东西：电池的 LAW 编号（`tests/test_world.c`）、变异体编号（`scripts/mutation_baseline.sh` 的 M 号）、故障场景（`tests/fault_world.c`）、金样（`examples/*.expected`）、门禁脚本。一个生成器扫描文档头与电池编号，产出 **`canonical/claims.md`（生成视图）**——一张「必要条件 → 机制 → 律 → 法则 → 变异体 → 场景 → ADR」的表；门禁 `check_claims.sh` 验证每个 ID 存在，并把**没有证伪器的主张数**当作棘轮量（只减不增）。

**理由**：Sandve Rule 9（"the ID of a result… included within the text itself"）；Lean blueprint 的做法——人类可读的依赖图，每个节点连到形式陈述；本项目自己的 `world_why` 引用链——文档也应当有「为什么」。这正是「向本质收敛检验」（删掉任何一项哪里断）的可审计形态。

### P4 可执行文档示例

教程、how-to、FAQ 里带 `c` 标记的围栏代码块被 `make check-doc-examples` 抽取，以 `cc -std=c17 -Iinclude … src/world/*.c` 编译、运行、与块尾的期望输出比对（或仅要求退出码为 0 且 stderr 为空）；带 `$` 的 shell 块用 `make -n` 核对目标存在。本会话写教程时手动做过一次这件事，它应成为门禁。

**理由**：rustdoc——"executing your documentation examples as tests. This makes sure that examples within your documentation are up to date and working."；Go——"Having executable documentation for a package guarantees that the information will not go out of date as the API changes."；Sandve Rule 1——可执行的规格才能"ensure that the specification matches the analysis that was (subsequently) performed"。

### P5 ADR v2：节集、阶段准入证据、方向

- **节集**（补自 Rust RFC 与 Ubl）：Goals and **Non-goals**（Ubl：non-goals 是本可成为目标却被刻意排除者）；Guide-level 与 Reference-level 两套说明（RFC）；Drawbacks；**Prior art**；Unresolved questions；保留本屋的 Essence Check、Refutation Criteria、Regression Clause、Paradigm Check、CAVEATS、HISTORY。
- **何时写**：Ubl 的准入条件——"If it is not [ambiguous], then there is little value in going through the process of writing a doc."：一腿若没有设计歧义（纯机械的搬移、戳的更新），用 changelog 条目记录即可，不必 ADR；有歧义才写。
- **阶段准入证据**（借 TC39）：Proposed → **Validated**（树内有机制，且在合成违例上证明触发——写明是哪个 `--synthetic`/变异体/场景）→ **Accepted**（HISTORY 里一行带日期的维护者裁决）→ Superseded/Deprecated（双向链接）。`check_adr_lifecycle.sh` 扩展为：Accepted 的 ADR 必须有那行裁决；Validated 的必须有证据行。**现役 ADR-0097–0135 的归真**（ Proposed → Accepted）是维护者的裁决，仍待你一句话。
- **方向**（Parnas & Clements）：设计文档必填 `direction`：`forward`（在代码之前写成）或 `reconstructed`（事后重建——合法，但必须标明）。要让方向可由 git 核对，落地改为**两段提交**：(1) ADR（Proposed）+ 本质问题；(2) 实现 + 验证。一腿一批的现行使方向在原则上不可核。可选，但它是唯一能机械抓住「事后合理化」的手段——v4 线的失败模式。
- **修正**：已 Accepted 的 ADR 正文不改；上线后的改动以「修正文档」另存（Ubl："If the designed system hasn't shipped yet, then definitely update the doc"——反之则修正另存）。

### P6 最小视图集与显式省略

借 arc42 的节清单做完备性对照，对十个文件的内核只保留六张视图，并把**刻意不写的节连同理由**写进 [`state/architecture.md`](../state/architecture.md)：

| arc42 节 | 本项目 | 状态 |
|---|---|---|
| 1 目标与质量 | 意图页 + 法则计数/地板/覆盖率（testing.md） | 已有 |
| 2 约束 | 内核零依赖、C17、不吸收归档线 | 已有（散在 non-goals / 架构页） |
| 3 上下文与范围 | 内核 ↔ 消费者 ↔ 平台；kernel/consumer 分割三问 | 已有 |
| 5 构件视图 | `src/world/*` 十文件 ↔ 法则 L1–L8 | 部分 |
| 6 运行视图 | **一轮的生命周期**：事件 → 会话 → 结算 → 呈现 → 通道；一帧的结算 | **缺**：三张 ASCII 图（零依赖，与意图页的回路图同一风格） |
| 9 架构决策 | ADR | 已有 |
| 12 术语表 | glossary | 已有 |
| 4 策略、7 部署、8 横切概念、10 质量场景、11 风险 | 策略 = 四关（机制重设计页）；部署 = 内核无部署，平台矩阵在 PLATFORMS.md；横切 = 门禁；质量 = 验证阶梯；风险 = limitations 账本 | 以指针省略，写明理由 |

**理由**：arc42 "tailorable to your specific needs"，更轻的形态是 canvas；SEI 把「what information to document」放在前面。省略本身要可见——这是 ADR-0133 教训的推广：看不见的洞才是洞。

### P7 读者地图：四象限加审计者

| 读者 | 需要 | Diátaxis 象限 | 页 |
|---|---|---|---|
| 审计者（研究读者） | 主张、推导、证据、洞 | Explanation —— 本项目的中心 | 意图页 → 推导 → world 路线 → limitations 账本 |
| 仪器操作者 | 构建、跑电池、读账本、加一腿 | How-to | how-to/、testing.md |
| API 读者 | 函数、法则分组 | Reference | api.md（与 world.h 配对）、glossary |
| 新来者 | 十五分钟上手 | Tutorial | tutorials/getting-started.md |
| 维护者（未来的第二位） | 怎么落地、门禁是什么 | How-to + 记录 | CONTRIBUTING、decisions/、本提案 |

**信息气味**（Pirolli）：每个入口页在首屏列出读者目标（意图页已这样做）；稳定的 ID（`N1`、`M3`、`L5`、`LAW L5.61`、`ADR-0131`）与术语锚点是气味的载体；主张账本（P3）是这张图的索引。

### P8 可复现清单

Sandve/Wilson 映射到本树：Rule 1（每个结果如何产生）→ 金样的 `make` 目标与电池的 LAW 编号；Rule 3（归档外部程序的精确版本）→ CI 矩阵与工具链版本；Rule 10（公开脚本、运行、结果）→ 仓库与 CI 日志；Wilson 4b（doc 目录含实验记录）→ `research/`。缺一项：**`REPRODUCE.md`**——一页告诉审计者「从零到复现论文里的每个数字」的命令序列（构建、电池、故障、变异、覆盖、金样、三个 read-back 旅程），并在 CI 里作为合成运行验证一次。

### P9 工具与风格

- **Docs-as-code**：已是（docs.yml）；不换。
- **渲染**：源保持纯 markdown。若要站点：**mdBook** 优先于 Material for MkDocs——后者的站点公告 "End of life on May 5, 2027. Zensical is our modern successor"（工具寿命本身就是文档债）；**但站点不是现在的瓶颈**，建议列为最后一腿。
- **Lint**：链接检查（已有）、拼写检查、可读性（对教程/FAQ 以 WARN 报告）；散文 linter（Vale 一类）**未获其定义原文，不作依据**，待评估。
- **风格页**：十条屋内规则（数字必带来源；引文逐字带等级；推断必标；一页一个主张；先说读者要的）+ Google 风格指南的原则（"Refer to project-specific guidelines first"）+ plain language（面向读者的页）。
- **双语政策**（ADR-0135 的先例）：记录用写成时的语言、冻结；canonical 用英文；译作在文档头标 `source:`；引文逐字可机械核对，散文翻译是「阅读声明」（CAVEATS 已写）。

### P10 度量与审计

文档体系自身也要可证伪：四个棘轮量 + 一份季度记录：
1. **文档腐烂率**：`check_live_line` 每腿的违例数（目标：0，且任何回升即事故）；
2. **文档头覆盖率**：有文档头的文件数（只增）；
3. **无证伪器的主张数**（只减）；
4. **审读债务**：`reviewed` 落后当前版本 N 个小版本的 live/state 文档数（报告，不阻断）。
季度审计以研究记录的形态写进 `research/`（带台账）——Wilson 的"audit trail"。

## 3. 落地后的目录

```
docs/
├── concepts/canonical/     # 主张（头里带 question + falsifier）  + claims.md（生成）
├── concepts/state/         # 现状（applies-to + reviewed）
├── concepts/speculation/   # 提案（必带 question）
├── concepts/history/  research/  decisions/   # 记录（冻结）
├── how-to/  tutorials/  reference/  faq.md     # 指南（可执行示例）
├── changelog.md            # 按版本切分
└── README.md               # 读者地图
scripts/check_doc_frontmatter.sh  check_claims.sh  check-doc-examples (Makefile)
REPRODUCE.md
```

## 4. 迁移路径（按价值排序，均为提案）

| 腿 | 内容 | 规模 | 验证 |
|---|---|---|---|
| 1 | **可执行文档示例**：`make check-doc-examples`；先覆盖教程与 undo 配方 | 小（一个脚本 + 两个块标记） | 门禁对现有页绿；故意破坏一个块则红 |
| 2 | **主张账本**：文档头（先只用于 canonical）+ `check_claims.sh` + 生成的 `claims.md` | 中（生成器 + 头 + 棘轮） | 无证伪器主张计数下降；合成违例触发 |
| 3 | **ADR v2 与生命周期**：模板补节；阶段证据行；`check_adr_lifecycle` 扩展；**现役 ADR 归真（待你裁决）**；两段式落地（可选） | 中–大（模板、36 份 HISTORY 各加一行裁决） | 索引重生成；门禁绿；git 可核方向 |
| 4 | **视图集**：三张运行/构件 ASCII 图 + 显式省略表入架构页；`REPRODUCE.md` | 中 | 图与代码对照（文件名、函数名由 `check_doc_freshness` 的标识符检查覆盖）；REPRODUCE 在 CI 跑一次 |
| 5 | **文档头全覆盖 + 审读债务**：棘轮量进 `check_doc_frontmatter`；bump 脚本停止移动 `reviewed` | 中 | 棘轮单调 |
| 6 | **风格与工具**：风格页、拼写/可读性 lint、mdBook 站点（评估后） | 小–中 | lint 报告；站点构建 |

## 5. 拒绝项与理由

- **不换 ADR 模板为 MADR**：本屋的 ADR-0024/0036/0131 节集已超出 MADR；缺的是阶段证据与方向，不是节。
- **不做 wiki / CMS / 知识图谱工具**：记录必须留在版本库里（PEP 1）；本项目的零依赖精神与 docs-as-code 已覆盖其功能。
- **不只靠代码生成文档（Doxygen 式）**：生成只能做视图；主张与理由是人的写作（Knuth 的文学编程传统说明的是「说明与代码同体」，不是「说明由代码生成」）。
- **不多版本站点**：单维护者、无交付消费者（ADR-0054 的 Stage 0 未满足）；版本史由 changelog 与记录承担。
- **不用 LLM 写文档**：记录与主张按 ADR-0135 的口径是作者的写作与阅读声明；机器可做的是视图与门禁。

## 6. 驳斥标准

1. **文档头成为戳的翻版**：`reviewed` 被机械移动、无人重读——与 ADR-0133 的 CAVEAT 同病；若两腿之后 `reviewed` 的移动没有一个对应真实的重读提交，P2 失败。
2. **主张账本与电池脱节**：一个证伪器 ID 在电池里被删除而主张仍引用它——门禁应红；若门禁绿而引用悬空，P3 失败。
3. **可执行示例漂移**：一个文档示例被门禁放行却不能在干净环境编译——P4 失败。
4. **方向不可核**：两段式落地下仍无法从 git 判定某 ADR 是否先于代码——P5 的方向条款失败，退回仅声明不核对。
5. **工具寿命**：站点工具再次出现 EOL 公告且迁移成本超过其收益——P9 的渲染项失败，回到纯 markdown。

## 7. 未获与债务

调研的未获清单（研究记录 §4）里，与方案最相关的三项：Robillard & DeLine 的实证（会改变 P7 的读者地图权重）、Kruchten 与 ISO 42010（会改变 P6 的节集）、Gopen & Swan（会改变 P9 的风格页）。方案不依赖它们，但补开它们是下一次审计的一部分。
