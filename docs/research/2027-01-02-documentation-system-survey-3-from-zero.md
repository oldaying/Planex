> **Status**: Research record, dated and frozen at 2027-01-02, written in Chinese — the third survey round, whose output is the from-zero redesign ([`../concepts/speculation/2027-01-02-documentation-system-v2-from-zero.md`](../concepts/speculation/2027-01-02-documentation-system-v2-from-zero.md)). Rounds one ([survey](2027-01-02-documentation-system-survey.md)) and two ([outside-in](2027-01-02-documentation-system-survey-2-outside-in.md)) stand as their own records; the grades are the derivation record's (`[全文]` / `[全文·出版社样张]` / `[落地页]` / `[摘要]` / `[二手]` / `[元数据]`). / 研究记录，冻结于其日期；第三轮调研，产出是从零重推的 v2 设计。

# 文档体系调研·第三轮：文档是什么

## 0. 本轮的任务与结论先行

委托：**从零开始重新思考文档体系**——不从 v1/v2 修补出发，而像 UI 本质推导那样先问「X 是什么」。这要求一个一手定义作第一性原理。结论先行：

1. **文档学自己有第一性定义**。Buckland 1997 全文转述 Briet 1951 的开篇句：**「A document is evidence in support of a fact.」**（文献是对事实的证据）——及 Briet 的含义句：**「documentation should not be viewed as being concerned with texts but with access to evidence」**（文献学关心的不是文本，而是**对证据的访问**）。这是本推导的锚点，地位同于 UI 推导里 Card, Moran & Newell 的定义 A。
2. **证据的本性（Buckland 1991 全文）**：证据是「information-as-thing」，其本质是「something which, if found and correctly understood, could change one's knowledge, one's beliefs, concerning some matter」——**证据是被动的，人对它做事**（「Human beings do things with it or to it」）；且证据≠信念（「Nor need it be assumed that the user did (or should) believe or agree with what was perceived」）。
3. **证据要能改变信念，得先穿过读者的期望结构**（Gopen & Swan 1990 全文）：「Science is often hard to read」——难读不是必然；topic position / stress position 的读者期望方法论——文档被感知的**形式**决定证据能否起作用。
4. **视图为关切而设，不为完备而设**（ISO 42010:2022 样张全文）：利益相关者—关切—视点—视图—对应规则——「视图」一词的正式词汇在本轮补齐。

## 1. 本轮读到原文的来源

| # | 来源 | 等级 / 打开方式 | 关键句（逐字） | 对设计的意义 |
|---|---|---|---|---|
| 1 | Buckland 1997 — *What is a document?*，JASIS 48(9):804–809 | `[全文·作者预印本]`：作者 Berkeley 主页托管全文 | Briet 1951: "A document is evidence in support of a fact."（"Un document est une preuve à l'appui d'un fait"）; 详式定义："any physical or symbolic sign, preserved or recorded, intended to represent, to reconstruct, or to demonstrate a physical or conceptual phenomenon"；含义句："The implication is that documentation should not be viewed as being concerned with texts but with access to evidence."；羚羊表：天上的星—否 / 星的照片—是 / 河里的石头—否 / 博物馆的石头—是 / 野外的动物—否 / 动物园的动物—是 | **第一性定义**。文献学关心的是证据的访问结构；文献属性是被赋予的（进博物馆才成为文献）——「被组织、被保存的才是证据」与冻结记录同构 |
| 2 | Buckland 1991 — *Information as Thing*，JASIS 42(5):351–360 | `[全文]`：镜像 PDF，pdftotext | 三种含义："Information-as-process"; "information-as-knowledge"; "information-as-thing"（"the attributive use of 'information' to denote things regarded as informative"）；证据节："information is used as evidence in learning — as the basis for understanding"；"'Evidence' is an appropriate term because it denotes something related to understanding, something which, if found and correctly understood, could change one's knowledge, one's beliefs, concerning some matter."；"Nor need it be assumed that the user did (or should) believe or agree with what was perceived."；"Evidence… does not do anything actively. Human beings do things with it or to it." | 证据三性质：**可改变信念**（否则不是证据）、**被动**（要人去检验——重演）、**不等于信念**（地位必须可辨）。三条直接给出必要条件 N4、N2 |
| 3 | Gopen & Swan 1990 — *The Science of Scientific Writing*，American Scientist 78(6):550–558 | `[全文]`：usenix.org 托管 PDF | "Science is often hard to read. Most people assume that its difficulties are born out of necessity"；读者期望方法论："methodology based on the concept of reader expectations"；"We refer to that location as a 'stress position.'"；"Readers also expect the material occupying the topic position to provide them with linkage" | 证据被感知的**形式**是其效力的一部分；读者的注意力与期望结构是「预算」约束的写作版——形式本身就是 N5 的内容，不是装饰 |
| 4 | ISO/IEC/IEEE 42010:2022 — *Architecture description*（样张：概念、术语与第 5–6 节） | `[全文·出版社样张]`：iteh 官方样张 PDF | "A viewpoint is a frame of reference for the concerns determined by the architect as relevant to the purpose of the architecture description"；AD 须 "Identification of stakeholders"、"Identification of concerns"、记录 "architecture correspondences" | 视图、视点、关切、利益相关者、对应规则——「视图为谁、为哪一关切而设」是每张视图必须先答的问题；对应规则=视图之间显式连线的正式词 |
| 5 | MacCoun & Perlmutter 2015 — *Blind analysis*，Nature 526(7572):187–189 | `[落地页]`：nature.com 仅首屏 | "More fields should, like particle physics, adopt blind analysis to thwart bias" | 单维护者无法对自己盲；但变异基线是项目现有的「盲对手」——类比未获全文，只作方向 |

## 2. 未获清单（不支撑结论）

| 文献 | 实际状态 |
|---|---|
| Kunz & Rittel 1970 — *Issues as Elements of Information Systems*（IBIS 原文） | eScholarship 的 PDF 两次 403（CloudFront 拒绝）；仅有检索摘要片段（"Issue-Based Information… positions, arguments and model problems"）与 Wikipedia 转述 `[元数据]`/`[二手]` |
| Uddin & Robillard 2015 — *How API Documentation Fails*，IEEE Software 32(4):68–75 | McGill 作者页对 curl 与网页工具均无响应（服务器不通）；仅书目与检索摘要 `[元数据]` |
| Robillard & DeLine 2011 — *A field study of API learning obstacles*，EMSE 16(6):703–732 | 同上，McGill 服务器不通 `[元数据]` |
| Upward — *Structuring the Records Continuum*（1997 及后续） | 只有他文的引用线索，原文未获 `[元数据]` |
| Diátaxis 的批评文献 | 检索无结果；未获 |

第一、二轮的未获清单仍然成立。**IBIS 与文档失效实证这两条对从零推导不是前置依赖**：论证结构以 Toulmin（第二轮已读）为主锚，IBIS 作为被承认的祖先以 `[元数据]` 等级引用；读者侧的失效证据以**本仓库自己的实测失败**为主（见 v2 设计 §3 各机制的「缺它断哪」），比外部问卷更硬。

## 3. 纠错台账

1. eScholarship 的 PDF 直链对 curl 与网页工具都 403——换用其检索摘要作为 `[元数据]` 等级的唯一依据，不冒充全文。
2. McGill 作者服务器（cs.mcgill.ca）本轮对两种工具都不通——两篇实证论文转入未获清单；第一轮的路线（WebFetch）也失败过，放弃。
3. nature.com 的全文一概付费/机构墙：MacCoun & Perlmutter 仅有首屏一句——从 `[摘要]` 降级为 `[落地页]`。
