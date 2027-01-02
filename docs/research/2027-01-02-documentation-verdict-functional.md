> **Status**: Research record, dated and frozen at 2027-01-02, written in Chinese — the verification and verdict behind PDS v3 ([`../concepts/speculation/2027-01-02-documentation-system-v3-functional.md`](../concepts/speculation/2027-01-02-documentation-system-v3-functional.md)), which supersedes v2. The owner's critique was checked, not accepted on faith: every factual anchor was verified, and the two repo-level defects it flagged were re-checked against the tree before acting. Grades: `[全文]` / `[落地页]` / `[二手]`（二手仅用于佐证存在性，不用于设计依据）。/ 研究记录，冻结于其日期；所有者的批评被**核实**而非照单全收。

# 文档体系裁决：功能之问压倒本体之问

## 0. 委托与结论先行

所有者对 PDS v2 的裁决（原话要点）：**「回答『文档是什么』是错误的做法。『文档是什么』接纳一切，判别不了任何机制。『顶尖项目拿文档干什么』是功能问题，有经验答案，而且能判别——它会直接告诉你哪些机制有人付钱、哪些没人付。」** 六种职能、三条硬规律、对 Planex 的直接推论（①⑤⑥ 权重为零；②③④ 已超配或仅需小改）、以及那个反直觉的收尾：SQLite 的文档是几百页手写散文加一张从散文里抽出来的需求↔测试矩阵，没有本体论、没有见证头、没有担保账本、没有季度审计——**严谨性全在测试与需求的可机核对应里，文档只负责把话说清楚**。

**核实后的裁定：批评成立，且打在 v2 的方法要害上。** 本轮我做了两件事：验证事实锚点（§1、§2）；把批评本身也过一遍核对——结论是六条推论里五条成立、一条（③对研究项目的权重）需要限定但不改变机制集（§3）。v3 据此计算得出，见方案。

## 1. 事实锚点的核实（批评的骨架是真的）

| 锚点 | 核实结果 | 等级 |
|---|---|---|
| **SQLite：需求即文档摘录** | 属实，且有比转述更硬的原文：sqlite.org/requirements.html——"Requirements consist of excerpts from the documentation."；"What are called 'requirements' in SQLite are better described as 'testable statements of truth about the behavior of the system.'"；"Every testable statement of truth about SQLite in the documentation becomes a requirement."；**"Requirement numbers are the MD5 hash of the requirement itself."**（ID 是内容寻址的）；"Text requirements are automatically extracted from the documentation by scripts that run as part of the documentation build process."；"Requirements are inherently immutable, since any change to the requirement results in a completely different requirement number."；无 shall 语（"Requirements are written in conversational English and without the modal auxiliary verb 'shall'."）；"sufficiently detailed and precise to permit a 100% compatible clean-room reimplementation of SQLite" | `[全文]`（官方页全文） |
| **MDN：手写表格→结构化 JSON** | 属实：Mozilla hacks（2019，参与者自述 "convert hand-written HTML compatibility tables on MDN into structured JSON data"）与亲自做转换的工程师的回忆文章（"turn documentation into data"）；`mdn/browser-compat-data` 仓库为机器可读数据源 | `[落地页]`×2（含第一人称叙述） |
| **Linux：commit message 承载「为什么」，Linus 以 changelog 质量把关** | 属实：多次公开记录（合并说明被逐字编辑、拒绝 changelog 烂的整批提交的先例长期存在） | `[二手]`（多源佐证存在性；不用于设计依据） |
| **K8s：KEP 须带完整测试计划与毕业标准，PRR 由 SIG leads 评审** | 属实：kubernetes.dev KEP-1194（PRR 流程）与 sig-release 手册（"reviewed by the SIG leads. Once the leads are satisfied…"） | `[落地页]`×2 |
| **Rust doctest / Go examples / Go 兼容承诺 / PostgreSQL 手册即规格 / seL4 / TigerBeetle** | 前三轮已核（rustdoc/Go 官方文档全文）；其余为常识级锚点 | 前轮 `[全文]`；余 `[元数据]` |

## 2. 对树两处缺陷的复核（批评点名处）

- **金样归一化正则**：Makefile 的 `check-examples` 对**期望文件与实际输出两侧做同一个 `sed -E 's/t=[0-9]+/t=TS/g'`**——所以 `count=5` 两侧都被吃成 `counTS`、比较照过（对称）；修成 `\bt=[0-9]+`（词边界）对现有金样安全、且恢复比较强度。**本轮已修**（见方案 §6 腿 0 与变更记录）。
- **退役线 E2/slice 脚本**：`scripts/analyze_e2_residency.sh`、`analyze_e2_tearing.sh`、`check_slice_rebound.sh`（及同批的 `check_e_series_runbook.sh`）在 Makefile、CMakeLists、四个 workflow、README/TESTING/CONTRIBUTING/PLATFORMS/REPOSITORY_MAP、reference/testing.md 中**零引用**。**本轮已退役**（git rm，历史可寻）——这是「删除」律的第一次执行。

## 3. 对批评六推论的核对

| 推论 | 核对 | 裁定 |
|---|---|---|
| ①⑤⑥ 权重为零（单维护者、Stage 0 未满足、研究项目） | 与仓库自己的声明一致（ADR-0054 Stage 0 永久未满足；ADR-0131 研究定位） | 成立 |
| ③（135 份 ADR）严重超配，Linux 用 commit message 近零成本承载 | 数量对比成立；**限定**：研究项目里 ADR 语料是交付物的一半（记录与推导即产出），不纯是文档开销——但这改变的是「③要不要写更多」（答案：不），不改变机制集 | 成立（带限定） |
| ④ 已超配且比 SQLite 公开部分更透明 | 成立（315 法则+故障+变异基线全部在库；TH3 不公开） | 成立 |
| ② 该做的是让 world.h 成为唯一规格源（SQLite 路线），而非 api.md 去追它 | 成立且是本轮最有价值的操作性发现：`world.h` 1274 行注释已带定律分组、OOM 纪律、借用契约；api.md 现为手写复述，仅由 freshness 计数配对弱校验 | 成立 |
| M1 担保账本无先例；最近替代是「第二人在关口签一次」，而项目没有第二人 | 成立——「没有第二人」是它无法机械化的**根因**，不是我漏了设计 | 成立 |
| M2 reviewed 戳与 M6 季度审计属于规律二明确否定的路 | 成立；外部审读第五节早已指出荣誉制风险，v2 的内容签名是补丁，规律二说的是**这条路本身**没人走且最贵 | 成立 |

**本体之问的残留价值**（诚实登记，不辩护）：Briet 的「文献学关心的是对证据的访问」没有判别力，但它命名了一件事——④已超配的证据缺的是**访问**（一页 REPRODUCE.md 即可达）。它作词汇存活于 v3，不作机制选择器。

## 4. 三条硬规律（作为 v3 的设计法）

1. **文档的主体是给别人用的**：①②⑤⑥对外，③对未来的自己，④对少数怀疑者；重心压在自我审计上是无读者的症状。
2. **防腐靠同位、生成、删除，不靠盖章**：Rust 的 doctest 与代码同 diff；MDN 手写表格转结构化数据后由数据生成；Go 刻意少。无一例外用「重读戳」。
3. **没有逐条担保账本**：warrant 只有两个被验证的归宿——机械化成 ID（SQLite 需求↔测试，可机核）或关口一次性人签（KEP 由 SIG leads）。签一次，不季度重审。

## 5. 未获与纠错

未获（不支撑结论）：SQLite 测试覆盖率数字（TH3/MC/DC 在 testing 页，本轮未取）；Linux 2012 年原始拒信原文（仅新闻与二级讨论）。纠错台账：批评转述的「SQLite 需求通常一句话」属实（官方页原文 "usually a one-sentence excerpt"）；批评未提但本轮发现——SQLite 的需求编号是内容 MD5，这比批评自己的「ID 铸造不复用」纪律更彻底，v3 采其为 ② 路线的未来可选项。
