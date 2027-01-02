> **Status**: Speculation v2 — **superseded by v3** ([`2027-01-02-documentation-system-v3-functional.md`](2027-01-02-documentation-system-v3-functional.md)): the owner ruled that asking "what a document is" accepts everything and discriminates nothing; the functional question (who uses docs for what) selects mechanisms with payers. The verdict record — where the critique's anchors were verified and v2's M1/M2/M4/M6 were ruled dead by the three empirical rules — is [`research/2027-01-02-documentation-verdict-functional.md`](../../research/2027-01-02-documentation-verdict-functional.md). v2's M3 (executable examples) and M5 (generated views) survive in v3; its honest asymmetry survives as a caveat. Kept as the record of the ontology-first attempt. / 方案 v2——**已被 v3（功能之问）取代**；本体之问的尝试保留为记录；未实施。

# 文档体系第二版：从零推导（PDS v2）

## 摘要

- **文档是什么**：本设计采用的第一性原理不是自创的，是文献学奠基文献自己的定义——Briet 1951（经 Buckland 1997 全文转述）：**「A document is evidence in support of a fact.」** 文献是对事实的证据；文献学「关心的不是文本，而是**对证据的访问**」（"documentation should not be viewed as being concerned with texts but with access to evidence"）。
- **证据的本性**（Buckland 1991 全文）：证据是「如果被找到并被正确理解，就可能改变人在某件事上的知识与信念」的东西；**证据是被动的，人对它做事**；**证据不等于信念**——看见不等于该信。
- **必要条件**：由定义演绎出五条，五处会断裂的地方——证据可达、地位可辨、时点可指、证据可重演、注意力有度（§2）。
- **机制**：过四关的只有 **6 个**：论证账本、见证头、可执行示例、注册协议、生成视图、收敛基线——3 机制级的（账本、头、示例）+ 3 纪律级的（注册、生成、收敛）（§3）。每个机制都以本仓库**实测发生过的断裂**为「缺它断哪」的本例。
- **一个公式**：**理解 ＝ 折叠( 论证( 记录 ＋＋ 提案 ) )，视图生成呈现，见证署名时点，且在注意力预算之内**（§4）。与内核公式逐成分对照；与 v1 的关键差异：见证是**人签名的行为**，不是记录的投影——第二轮学到的课写进公式的脚注。
- **怎么做**：五步 + 目录 + 门禁 + 六腿迁移（§5、§6）；默认拒绝清单及重新准入触发条件（§7）。

---

## 第 1 章 委托与关卡

委托：**从零开始重新思考文档体系**，给出令人信服的理由。前两轮（调研、外部审读后的跳出项目）到这里收束：不再修补 v1 的词汇，先回答「文档是什么」。

沿用项目的四条硬性关卡，原文照录（[机制重设计](../canonical/2026-12-25-mechanism-redesign.md)）：

1. **默认拒绝**：新机制默认「不加入」，除非能证明「缺它会让本质在某个环节断裂」；
2. **本质必要性**：每个机制必须从「文档是什么」的第一性原理演绎推出，不能从「别的系统都有」归纳推出；
3. **排他性论证**：每个机制必须回答「为什么是它而不是其他候选（或不用机制）」；
4. **证据链纪律**：一切结论标注一手来源；二手转述不算数。

「缺它会断哪」在本文有一个比外部文献更硬的证据源：**本仓库自己实测发生过的断裂**（ADR-0133/0134 清扫前的树）。每个机制的 ① 节都给一个本仓实例——这是「令人信服」的第一半；第二半是每个被拒绝的替代方案都写了拒绝理由（③ 节）。

---

## 第 2 章 文档是什么：从一手定义到必要条件

### 2.1 定义集

**定义 A（文献是证据）**——Briet 1951《Qu'est-ce que la documentation?》开篇，经 Buckland 1997 全文转述：

> "A document is evidence in support of a fact."（"Un document est une preuve à l'appui d'un fait"）
> 详式："any physical or symbolic sign, preserved or recorded, intended to represent, to reconstruct, or to demonstrate a physical or conceptual phenomenon."
> 含义："The implication is that documentation should not be viewed as being concerned with texts but with access to evidence."
> ［Buckland 1997，*What is a document?*，JASIS 48(9):804–809；作者托管的预印本全文；其中羚羊表：天上的星—否，星的照片—是；河里的石头—否，博物馆的石头—是；野外的动物—否，动物园的动物—是］

**定义 B（证据的本性）**——Buckland 1991《Information as Thing》全文：

> "'Evidence' is an appropriate term because it denotes something related to understanding, something which, if found and correctly understood, could change one's knowledge, one's beliefs, concerning some matter."
> "Nor need it be assumed that the user did (or should) believe or agree with what was perceived."
> "Further, the term 'evidence' implies passiveness. Evidence, like information-as-thing, does not do anything actively. Human beings do things with it or to it."
> ［Buckland 1991，JASIS 42(5):351–360；镜像 PDF 全文］

定义 B 给证据三条本性：**可改变信念**（不能改变信念的不是证据）、**被动**（要人去检验它）、**不等于信念**（被呈现不等于被相信）。三条各自推出一条必要条件。

**定义 C（文献可以是物）**——Otlet 经 Buckland 1997：文献可延伸到三维物（"objects bearing traces of human"）——金样文件、read-back 的输出、电池的运行，都是文献。**定义 D（形式效力）**——Gopen & Swan 1990 全文：「Science is often hard to read」——难读并非必然；读者按期望结构感知证据（topic position / stress position），**证据被呈现的形式是证据效力的一部分**。**定义 E（视图为关切而设）**——ISO 42010:2022：视点是「为关切而设的参考框架」，架构描述须指明利益相关者与关切。

### 2.2 本质句

五个定义指向同一结构：证据（A/B/C）——通过形式（D）和视图（E）——作用于读者的信念。而被当作「文档」定义的是 A。于是：

> **文档是证据；一个文档体系是证据的访问结构。** 对研究型项目：它决定**什么算证据、证据怎么被到达、主张怎么被见证、分歧怎么被反驳**——项目的证据治理。

### 2.3 必要条件：五处会断裂的地方

| 编号 | 必要条件 | 从哪里演绎 | 断裂的样子（本仓实测） |
|---|---|---|---|
| **N1 证据可达** | 每条主张暴露其根据；证据可被访问 | 定义 A 的 "access to evidence"；Toulmin：从根据到主张必须有担保 | 读者只能信或弃。实测：315 条定律的电池在跑，v0.7 正门页却无一个字指向它 |
| **N2 地位可辨** | 读者能分辨现行/被替代/提案，能估量确信度 | 定义 B 第三条：证据≠信念；GRADE 的分级 | 读者把退役线当现役信。实测：正门描述 v0.7 线整整十三个版本；102 份 Proposed ADR 治理 26 个已发布版本 |
| **N3 时点可指** | 每份见证带时点（对哪个版本为真）与方向（先于/后于结果） | ISO 15489 的真实性 c 项 "created or sent when purported"；Kerr 1998 / Nosek 2018：prediction 与 postdiction 必须可分辨 | 读者不知「何时为真」。实测：十份活文档戳在 v0.4–v0.23.2，树在 0.28 |
| **N4 证据可重演** | 机械性的证据可被读者重跑 | 定义 B 第二条：证据被动，人对其做事；Go/rustdoc 的实践 | 示例腐烂无声。实测：金样归一化正则把 `count=5` 当时间戳吃掉（`t=[0-9]+` 无词边界），两侧对称、门禁全绿 |
| **N5 注意力有度** | 读者的觅食预算被尊重；入口按意图分流 | Pirolli 的觅食理论；Gopen & Swan 的读者期望；Diátaxis 的意图四象限 | 676 词的版本墙挂在正门，回答一切问题等于不回答任何问题 |

N1、N2 由定义 B 的第一、三条决定；N3 由定义 A 的 "preserved or recorded" 与开放科学的方向纪律决定；N4 由第二条（被动→须被检验）；N5 由 D 与 E（形式与视图为谁而设）。**没有第六条**：站点、风格、多语言、协作不是必要条件（第 7 章）。

---

## 第 3 章 机制：逐个过四关

候选清单来自五条必要条件，不来自任何现有文档框架的功能清单。骨架先行：

| 机制 | 回答 | 一句话 | 结论 |
|---|---|---|---|
| **M1 论证账本** | N1 | 每条主张是一行 Toulmin 六元组：主张/根据/担保/支撑/限定/反驳条件；担保是人写的 | 接纳 |
| **M2 见证头** | N2＋N3 | 每份文档带机器可读头：地位、适用版本（机械）、重读对端（人）、方向 | 接纳 |
| **M3 可执行示例** | N4 | 文档里的代码就是测试（C 版 rustdoc doctest） | 接纳 |
| **M4 注册协议** | N3 的方向半 | ADR（Proposed）先推送，实现后落地；顺序在远端可核 | 接纳 |
| **M5 生成视图** | N5＋N1 | 入口页的事实性内容、索引、主张表、运行图，全部由账本与源生成 | 接纳 |
| **M6 收敛基线** | 全部 | 文档机制总数只降不升；新门禁须退役一个或证明必要 | 接纳 |

### 3.1 M1 论证账本

**① 缺它断在哪**：没有账本，主张与证据之间只剩链接——门禁能核链接**存在**，核不了链接**语义**。实测：正门页链接到九个文档、链链皆活，读者仍然无从知道「315 条定律」与「一法一证」之间的关系。**② 演绎**：定义 A 说文献是「对事实的证据」——从证据到「事实之主张」必须有一座桥；Toulmin（经第二轮转述）称这座桥为 warrant，且「The warrant is often left unstated」——**不写出来的担保正是门禁核不了的部分**，所以担保必须写成账本的一等字段。**③ 排他**：

| 候选 | 结论 | 理由 |
|---|---|---|
| 不用机制（散文里随手引用） | 拒绝 | 担保不写出来=无法评审；门禁核形式、语义靠人读——人读的对象必须存在 |
| 链接检查（check_links 式） | 不足以单独成立 | 核存在不核语义；本仓 15 道绿门禁下的正门漂移已证 |
| 全库 RDF/知识图谱 | 默认拒绝 | 语义机器化在单维护者树上不可维护；触发条件见第 7 章 |
| 机器评分的担保质量 | 拒绝 | 担保的评审是人读——评分会把「形式对」再冒充一次「语义对」 |

**④ 证据链**：Buckland 1991/1997（全文）；Toulmin（`[二手]`，经第二轮）；GRADE（按设计起步、按具名因素降级）。**格式**：每行六元组，例如（以正门页为例）——

```
claim:    状态 ≡ fold(可见前缀)，撤销是游标移动
grounds:  law:tests/test_world.c#L2.*（315 条中 L2 组）
warrant:  电池的 L2 组直接断言 undo/redo 后 dump 与重算一致——
          断言措辞与本主张同构（间接性低）
backing:  ADR-0097 §L2；研究记录 2026-12-27（32 项一手来源）
qualifier: certified（该组曾杀死变异体 M4–M9）
rebuttal:  任一 L2 断言被移除而本行仍引用它（check_claims 红）
```

`open:` 是合法的 grounds 值——证伪器尚未建成（如人类实验）时**计为债务而非失败**，防止棘轮逼人挂假证伪器。主张退役走登记（防 Goodhart：删诚实主张以改善指标）。

### 3.2 M2 见证头

**① 缺它断哪**：读者无从判断一页的地位与时点。实测：戳在 v0.4、正文讲 v0.7 线、树在 0.28，十五道门禁全绿。**② 演绎**：定义 B 第三条（证据≠信念）要求文档自报地位；ISO 15489 真实性三项（是什么/谁/何时）要求自报身份与时点；PROV 给了数据形状。**③ 排他**：戳-only（v1 的方案，ADR-0133 已实现）保留为子集——但 `reviewed` 的移动必须带**对端**（重读时世界哈希为 `against: world.h@<fsig>`），否则「重读」是无机制的荣誉制（外部审读第五条：没有指向的承诺不算承诺——内核 `protocol.complete` 的 `just[0]` 同构）。方向字段二值：`prediction`（先于结果写成）/`postdiction`（事后重建——合法但必须标明，Kerr 1998：冒充 a priori 才是 HARKing）。**④ 证据链**：ISO 15489（样张全文）；W3C PROV（全文）；Kerr 1998（全文）；Nosek 2018（摘要）。**格式**：

```
<!-- planex-doc
kind:      claim | state | record | proposal | guide | reference
status:    live | frozen | proposed
applies-to: 0.28.3        # 机械：bump 脚本移动
reviewed-against: world.h@<内容签名>   # 人读：只有真的重读过才移动
direction: prediction | postdiction    # 记录类必填
question:  <本页解决的本质问题>         # claim/proposal 必填
-->
```

`applies-to` 与 `reviewed-against` 分开是 v1→v2 的关键修正（ADR-0133 自己的 CAVEAT 承认戳可被机械移动而无人重读）。覆盖率走**棘轮**（像覆盖率地板）：无头的文件数只降不升。

### 3.3 M3 可执行示例

**① 缺它断在哪**：文档里的示例是无声腐烂的。实测：金样正则 `t=[0-9]+` 无词边界——任何以 `t=数字` 结尾的字段（`count=5`→`counTS`）都被当时间戳归一吃掉；两侧对称、比较照过、门禁绿——**检查器自己坏掉时，绿是最危险的颜色**。**② 演绎**：定义 B 第二条——证据被动，须被人（或机器）检验；Go 的话："Having executable documentation for a package guarantees that the information will not go out of date as the API changes."（rustdoc 同："This makes sure that examples within your documentation are up to date and working."）。**③ 排他**：手工维护示例（拒绝：v0.4 的 how-to 讲的 API 已不存在）；仅编译不运行（不足以单独成立：运行才暴露输出漂移）；全部文档可执行（拒绝：散文不在范围——只有标记为代码的围栏）。**④ 证据链**：rustdoc/Go/Sphinx doctest（第一轮全文）；Sandve 2013 Rule 1（可执行的规格才保证规格与行为同步）。落地：`make check-doc-examples` 在**干净临时目录**里抽取 ```c 围栏、`cc -std=c17` 编译、运行、比对输出；**先修正则**（`\bt=[0-9]+`），别把缺陷传播进新门禁（外部审读第八条）。

### 3.4 M4 注册协议

**① 缺它断在哪**：方向的声明不可核。实测：一腿一批的提交方式下，ADR 与实现同 commit——`direction` 字段永远无法由 git 核对，只剩自我声明（HARKing 的口子）。**② 演绎**：Nosek 2018——事后偏见使人**无法避免**把后验说成先验；唯一机械解法是注册（先声明、后结果）；Chambers & Tzavella 2022 的 Registered Reports：提案「按问题、理论、方法先验收」；TC39 的 "approved in principle"。**③ 排他**：荣誉制声明（拒绝：不可核）；全库两段提交（过重：仅设计类腿需要——机械腿如戳更新用 changelog 记录即可，Ubl：无歧义不写文档）。**④ 证据链**：Nosek 2018（摘要）；Chambers & Tzavella 2022（摘要）；TC39 process（第一轮全文）。**规则**：设计类腿两段——(1) ADR（Proposed，含本质问题与本质检查）**单独推送**；(2) 实现与验证推送。门禁核对：ADR 文件的**首个远端提交**早于其命名的实现文件的**首个远端提交**（以远端为准：本地日期可改写，OpenTimestamps 的教训——可信时间戳须来自项目之外）。

### 3.5 M5 生成视图

**① 缺它断在哪**：入口页的事实性内容靠手写，靠模式门禁看守——而模式门禁只抓**上一次失败的形状**。实测：正门讲 v0.7 线时，链接门、术语门、计数门全绿（它们查的都是别的东西）。**② 演绎**：定义 E——视图为关切而设；律二「显示即投影」的文档版：**派生的事实不手写第二遍**（索引、计数、版本号、仓库地图、主张表）；定义 A 的 "access to evidence"——访问结构本身就是文档体系的主体。**③ 排他**：模式门禁（现行做法，保留为子集：退役标识符检查仍需模式）；AI 生成的散文（拒绝：见第 7 章）；手写+评审（拒绝：v1 的路，已被实测证伪）。**④ 证据链**：ISO 42010（样张全文：视点为关切、对应规则显式连线）；arc42（第一轮全文：节可裁）；Lean blueprint（第一轮：人类可读的依赖图，节点连到形式陈述）。**落地**：入口页（README、docs/README）的事实段落由生成器产出；三张运行图（一轮的生命周期/一帧的结算/构件↔法则）从**真实金样 trace** 生成——手绘图是主张，生成的图才是视图。

### 3.6 M6 收敛基线

**① 缺它断在哪**：文档机制自己膨胀吃掉研究。实测：`scripts/` 里退役线的 E2/slice 脚本至今残留——**没有退役纪律**的机制集合只增不减；v1 若全落地将新增 4 脚本、4 棘轮、1 头、1 账本、1 风格页、季度审计。**② 演绎**：项目自己的纲领——「加机制本身不产生价值，总量向本质收敛」；研究记录里 Eve 线的死因：形式优秀而无人接手——元工作吃掉研究是研究型项目的真实死法。**③ 排他**：无基线（拒绝：实测在膨胀）；每腿人工评审（不足以单独成立：评审看不见累计数）。**④ 证据链**：机制重设计（本仓）；paradigm-impact 调研 §6.3（本仓）。**规则**：`docs count`（文档门禁/棘轮总数）入基线；下一个文档提案若新增多于退役，触发与内核同款的收敛审查。

---

## 第 4 章 一个公式与收敛检验

### 4.1 公式

> **理解 ＝ 折叠( 论证( 记录 ＋＋ 提案 ) )，视图生成呈现，见证署名时点，且在注意力预算之内**

| 成分 | 来自 | 回答的必要条件 |
|---|---|---|
| 记录（冻结） | M2 的 status=frozen；ISO 15489 四属性 | N3 的时点基底 |
| `++ 提案` | speculation/proposed | N2 的地位可辨 |
| 论证 | M1 账本 | N1 证据可达 |
| 折叠 | 读者立场 = 所读论证的累积 | —（读者的行为，不可强制） |
| 视图生成 | M5 | N5＋N1（access to evidence） |
| 见证署名时点 | M2＋M4 | N2＋N3 |
| 注意力预算 | Gopen & Swan；Pirolli | N5 |
| 准入 | 四关（第 1 章） | 全部的「没有第六条」 |

**与内核公式的对照与一处诚实的不对称**：内核 `显示＝结算(折叠(已提交前缀++临时后缀))，且在预算内` 的每个成分都有文档侧对应；但内核的「结算」**可执行**，文档侧的「论证」**只能被评审**——这是第二轮外部审读教的第一课（canonical 页是 attest 不是 compute），写进公式脚注：**立场不是由记录算出的；每条立场是人签名的见证，其可靠性来自出处（谁、何时、对什么、方向），不来自任何计算。** 门禁保形式，语义靠 warrant 的评审——这也是 `check_claims` 只核 ID 存在与退役登记、不核语义的原因。

### 4.2 与定义 A 逐词对照

| Briet 的词 | 本设计的落点 |
|---|---|
| "evidence in support of a fact" | 记录＝证据库；主张行=「事实之主张」；论证行=「支持」这个动词本身 |
| "preserved or recorded" | 冻结、版本库、「重读对端」 |
| "intended to represent…" | 视图的意图性（为哪一关切而生成） |
| "access to evidence" | M5 + N1 + N5——文档体系的**主体**是访问结构，不是文本集 |
| 羚羊表（星—否/照片—是） | 「被组织保存的才是证据」：金样、read-back 输出、CI 日志都是文献；口头传统不是 |

### 4.3 收敛检验：删掉任何一项，哪里断

| 删掉 | 断在 | 断裂的样子 |
|---|---|---|
| M1 论证账本 | N1 | 主张只剩链接；门禁绿而语义悬空 |
| M2 见证头 | N2+N3 | 正门十三个版本讲退役线；戳与地位齐漂 |
| M3 可执行示例 | N4 | 示例无声腐烂；检查器自坏而门禁更绿 |
| M4 注册协议 | N3 方向半 | `direction` 成自我声明；HARKing 无拦 |
| M5 生成视图 | N5+N1 | 入口页手写事实；模式门禁守上一次的失败 |
| M6 收敛基线 | （自身） | 文档机制膨胀；scripts/ 残留就是起步样子 |

六项对应五条必要条件的全覆盖（M2 覆盖两条、M6 是收敛自身的）；没有哪一项对应「别的系统有」——**总数（6）＝必要条件覆盖数＋收敛自检，不是功能清单的长度**。

---

## 第 5 章 怎么做文档：五步

1. **把领域建成证据库**：研究笔记、ADR 正文、金样、CI 运行，冻结并带日期（ISO 15489 四属性：真实/可靠/完整/可用）。
2. **让每条主张成为一行论证**：Toulmin 六元组，担保人写、限定分级、反驳条件即 ADR 的 Refutation Criteria；`open:` 是债务不是失败。
3. **让每份文档自带见证头**：地位、适用版本（机械）、重读对端（人）、方向（先验/后验）；覆盖率棘轮只降。
4. **让代码示例成为测试**：抽取、编译、运行、比对；检查器先行自检（正则修正先于门禁上线）。
5. **让事实性内容由账本生成**：入口页、索引、主张表、运行图——手写只留导航与定位散文；新门禁须退役旧的。

---

## 第 6 章 落地：目录、门禁与六腿迁移

### 6.1 落地后的形状

```
docs/
├── concepts/canonical/     # 见证（头 + question + falsifier 引用）
│   └── claims.md           # M1 账本生成的视图（主张表）
├── concepts/state/         # 现状（applies-to + reviewed-against）
├── concepts/speculation/   # 提案（必带 question）
├── concepts/history/  research/  decisions/   # 记录（冻结；ADR 正文不改）
├── how-to/  tutorials/  reference/  faq.md   # 指南（可执行示例）
REPRODUCE.md               # 最大的可执行文档（干净环境逐块执行）
scripts/ check_doc_frontmatter.sh  check_claims.sh  check-doc-examples
           gen_entry_pages.sh（M5）
基线：文档门禁/棘轮总数入收敛基线（M6）
```

### 6.2 迁移（按价值排序；均为提案，待所有者裁决）

| 腿 | 内容 | 规模 | 验证 |
|---|---|---|---|
| 1 | **可执行示例 ＋ 正则修正 ＋ REPRODUCE.md** | 小 | 门禁对现有页绿；故意破坏一个围栏则红；REPRODUCE 在 CI 干净 clone 跑一遍 |
| 2 | **论证账本**：头格式（先 canonical）＋ `check_claims`（对电池 `--list` 清单而非 grep）＋生成的 `claims.md` | 中 | `open:` 计入债务；合成违例触发 |
| 3 | **见证头全覆盖 ＋ 入口页生成** | 中 | 棘轮单调；正门事实段与树同步 |
| 4 | **ADR v2 ＋ 注册协议 ＋ 归真**（36 份逐份引用证据，承重六份单独裁；两段式落地） | 大 | 远端顺序可核；`check_adr_lifecycle` 扩展（Accepted 须带日期裁决行） |
| 5 | **视图集**：三张运行图从真实 trace 生成；显式省略表 | 中 | 图与代码对照 |
| 6 | **收敛基线 ＋ 度量**：`docs count` 入基线；季度审计入 research/ | 小 | 数只降 |

### 6.3 度量（四个棘轮量＋一个报告量）

无头文件数（降）、`open:` 债务数（降）、无证伪器主张数（降）、入口页手写事实段落数（降）；审读债务（`reviewed-against` 落后内容签名 N 个小版本——报告，不阻断；不触 API 的 patch 不给 api.md 记债）。

---

## 第 7 章 默认拒绝清单（及重新准入触发条件）

| 候选 | 为什么拒绝 | 重新准入触发 | 准入时须满足 |
|---|---|---|---|
| 文档站点（mdBook 等） | 无外部读者（Stage 0 未满足）；渲染工具自身有寿命（Material for MkDocs 2027-05-05 EOL 为证） | 出现真实的仓库外读者 | 先跑 M6 收敛审查 |
| 全库 RDF/语义机器化 | 单维护者不可维护；语义靠人评 | 第二个消费者出现 | 机器视图必须标 `generated` |
| 机器评分 warrant | 担保评审是人读；评分把「形式对」冒充「语义对」 | 评审成为瓶颈且有可验证的评分器 | 永不进入语义裁决 |
| wiki/CMS | 记录必须留在版本库（PEP 1）；评审历史即记录 | 无 | — |
| 更多散文风格门禁（超出拼写/可读性 WARN） | 元工作膨胀；风格页十条足够 | 外部读者投诉可读性 | 与 M6 交换 |
| LLM 起草见证/主张 | 见证是作者的署名行为（Buckland：人对证据做事）；机器草稿可以逐字记录，**采纳须人**——caller-checkpoint 框架（ADR-0107 的教训：错误 checkpoint 有完美审计痕迹） | 所有者明示裁决 | 草稿逐字记录为 record；采纳行是人签的 |
| Diátaxis 替换 | 四象限在「指南」类内成立且被广泛采用；本设计是**在它之上加证据类**，不是替换 | 无 | — |
| 六条之外的必要条件（风格/站点/多语言/协作） | 不由定义 A/B 演绎 | 定义被推翻 | 重推 |

---

## 第 8 章 与 v1 的对照（设计演化的记录）

| v1 的主张 | v2 的裁决 | 理由 |
|---|---|---|
| 「主张＝由记录**折叠**出的当前立场」 | **推翻**：主张是人的见证（attestation） | 外部审读 §2；Buckland 证据≠信念；ISO 15489 |
| 证伪器「有/无」二值 | 升级为 GRADE 式分级（recorded→exercised→certified，具名降级） | 审读 §2；GRADE |
| `reviewed` 靠荣誉制 | 带对端内容签名；PROV 关系 | 审读 §5 |
| `direction: forward/reconstructed` | 改名 `prediction/postdiction`＋注册协议＋远端可核 | Kerr/Nosek/Chambers；审读 §6 |
| 五类内容（记录/主张/视图/指南/提案） | 保留；「主张」改称「见证」，主张实体进账本 | 定义 A |
| README 事实内容手写＋门禁看守 | 生成 | 审读 §3；ISO 42010 |
| 无收敛基线 | M6 入基线 | 审读 §7；Eve |
| 六腿 | 重排：正则修正并入腿 1；REPRODUCE 提至腿 1 | 审读 §8 |

**v2 未动而 v1 已对的**：可执行示例第一（rustdoc/Go 依据不变）；`open:` 计债务；Goodhart 防护（主张退役登记）；ID 铸造不复用＋电池 `--list`。

---

## 附：证据台账（三轮合并）

`[全文]` 或样张/摘要为据：Buckland 1991、Buckland 1997、Gopen & Swan 1990、ISO 42010:2022（样张）、Parnas & Clements 1986、Sandve 等 2013、Wilson 等 2017、Diátaxis、Ubl 2020、arc42、TC39 process、PEP 1、Rust RFC 模板、rustdoc 文档测试、Go examples、Sphinx doctest、knitr、Turing Way、MADR、Google 风格指南、PlainLanguage、ISO 15489-1（样张）、W3C PROV-DM/O、GRADE（BMJ/PMC）、FAIR、OpenTimestamps、Material for MkDocs 站点、ArchUnit、Lean blueprint、LeanMath；`[摘要]`：Kerr 1998（OSF 全文）、Nosek 2018（Europe PMC）、Chambers & Tzavella 2022；`[二手]`：Toulmin（UTSA 讲义）、Pirolli（书稿预印本）。**未获（不支撑结论）**：Kunz & Rittel 1970（IBIS 原文，403）、Uddin & Robillard 2015、Robillard & DeLine 2011（McGill 服务器不通）、Upward 档案连续体、MacCoun & Perlmutter 2015（仅首屏）、Kruchten 1995、ISO 42010 全文、Gopen 补充、Aghajani、DocTer、PRISMA、Diátaxis 批评文献等（第一、二轮清单仍成立）。纠错台账见各轮记录。
