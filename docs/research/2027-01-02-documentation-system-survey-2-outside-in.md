> **Status**: Research record, dated and frozen at 2027-01-02, written in Chinese — the second survey round, taken *outside the project* before any decision on the documentation-system proposal ([v1](../concepts/speculation/2027-01-02-documentation-system-proposal.md)); it also records the verification of an external review's factual claims against the tree (§3). Grades as in the derivation record: `[全文]` / `[落地页]` / `[摘要]` (an abstract read, weaker than full text) / `[二手]` / `[元数据]`. / 研究记录，冻结于其日期；第二轮调研，跳出项目之后再决定方案。

# 文档体系调研·第二轮：跳出项目之后

## 0. 结论先行

1. **「跳出项目」是对的，而且理由很具体**：方案 v1 最核心的比喻（主张由记录「折叠」而来）是项目词汇的过度延伸——审读的第一条批评成立。项目之外有六门成熟的学问在研究同一件事——「一个陈述凭什么被相信」：开放科学（预注册、HARKing、注册报告、盲分析）、论证理论（Toulmin）、档案学（ISO 15489 的「记录即证据」四属性）、来源本体（W3C PROV）、证据分级（GRADE）、持久标识符与可信时间戳（FAIR、OpenTimestamps）。它们给了方案 v1 用项目黑话硬造的东西一个**通用的、可引用的词汇**。
2. **第二轮的六项发现直接改写 v1 的六条**：主张页是 **attestation（见证）**不是投影；主张账本的记录格式应是 **Toulmin 六元组**（主张/根据/担保/支撑/限定/反驳）；`direction` 就是 **prediction vs postdiction**（Nosek 2018），并需要**注册**（Chambers & Tzavella 2022）与**可信时间戳**；文档头应是 **PROV** 的一个实例；证据有**分级**（GRADE）而不止「有/无」；证伪器 ID 需要**持久标识符纪律**（FAIR F1）。
3. **审读的八条里，五条完全成立、两条成立但事实基础已过时、一条（LLM 条款）是政策问题归所有者**（§3）。其事实性断言经对树核对：三条成立（LAW 插号、金样归一化正则的 `t=` 误伤、`Eve` 在 2026-12-06 的记录里），两条已过时（`observations/` 是退役线的；变异体以 M 号命名而非行号）。核对时顺手发现一处新残留：`scripts/` 里仍躺着退役线的 E2/slice 脚本。
4. **决定仍应延后**：第二轮又留下新的未获项（盲分析摘要、FEVER、Robillard & DeLine、档案连续体模型），且有三块领域尚未触及（§5）。建议第三轮之后再写 v2。

## 1. 读到原文的来源

| # | 来源 | 等级 / 打开方式 | 关键句（逐字） | 对方案的意义 |
|---|---|---|---|---|
| 1 | Kerr 1998 — *HARKing: Hypothesizing After the Results are Known*，Personality and Social Psychology Review 2(3):196–217 | `[全文]`：OSF 托管的 PDF，pdftotext | "HARKing is defined as presenting a post hoc hypothesis (i.e., one based on or informed by one's results) in one's research report as if it were, in fact, an a priori hypotheses." | 本项目 v4 线审计的发现（"the code is written first, the essence derivation is constructed to match"）在科学传播里有一个被研究过三十年的名字；`direction` 条款防的就是 HARKing |
| 2 | Nosek, Ebersole, DeHaven & Mellor 2018 — *The preregistration revolution*，PNAS 115(11):2600–2606 | `[摘要]`：Europe PMC API（出版社 PDF 403） | "This distinction between postdiction and prediction is appreciated conceptually but is not respected in practice. Mistaking generation of postdictions with testing of predictions reduces the credibility of research findings. However, ordinary biases in human reasoning, such as hindsight bias, make it hard to avoid this mistake. An effective solution is to define the research questions and analysis plan before observing the research outcomes—a process called preregistration. Preregistration distinguishes analyses and outcomes that result from predictions from those that result from postdictions." | 「先写本质问题再做」不只是美德：事后偏见让不这样做的人**无法避免**把后验说成先验；注册是机械的解法 |
| 3 | Chambers & Tzavella 2022 — *The past, present and future of Registered Reports*，Nature Human Behaviour 6:29–42 | `[摘要]`：nature.com 首屏（全文付费） | "Registered Reports are a form of empirical publication in which study proposals are peer reviewed and pre-accepted before research is undertaken. By deciding which articles are published based on the question, theory and methods, Registered Reports offer a remedy for a range of reporting and publication bia[ses]…" | 「按问题、理论、方法先验收」= 本项目 ADR 先于实现的「两段式落地」的学术先例；TC39 的 "approved in principle and undergoing validation" 是工程侧的同一制度 |
| 4 | Toulmin 1958 — *The Uses of Argument*（经 UTSA 写作中心的讲义转述） | `[二手]`：utsa.edu 的教学 PDF | "WARRANT – logical and persuasive connection between a claim and the evidence. The warrant is often left unstated, it provides the logic of why the evidence proves the claim."；六元组：claim / grounds / warrant / backing / qualifier / rebuttal | **审读第二节「门禁核不了链接语义」的论证理论版**：从 LAW 编号到主张之间那段话就是 warrant，它必须写出来并被人读——这是主张账本里唯一不能生成的字段 |
| 5 | ISO 15489-1:2016 — *Information and documentation — Records management — Part 1: Concepts and principles* | `[全文·出版社预览页]`：iteh 官方样张 PDF（定义与 5.2.2 的 Authenticity、Reliability 两节在内；Integrity 与 Useability 两节不在样张内，其释义来自 DCC 简报的检索摘要 `[元数据]`） | "Records, regardless of form or structure, should possess the characteristics of authenticity, reliability, integrity and useability… to be considered authoritative evidence"；"An authentic record is one that can be proven to: a) be what it purports to be; b) have been created or sent by the agent purported to have created or sent it; and c) have been created or sent when purported."；"A reliable record is one: a) whose contents can be trusted as a full and accurate representation of the transactions, activities or facts to which they attest"；"Records should be created at the time of the event to which they relate, or soon afterwards, by individuals who have direct knowledge of the facts" | 「记录即证据」有国际标准的四属性：真实（是什么、谁、何时）、可靠（内容可信地见证其所述）、完整（complete and unaltered）、可用（可定位、可取回、可呈现、可解释）。本项目的 history 冻结、ADR 不改正文、按腿落地日期切分 changelog，恰好都是这四属性的实例；缺的是「何时」的可信性 |
| 6 | W3C PROV-DM / PROV-O | `[全文]`：w3.org TR 两页 | "Provenance is information about entities, activities, and people involved in producing a piece of data or thing, which can be used to form assessments about its quality, reliability or trustworthiness."；核心类 Entity / Activity / Agent，关系 wasGeneratedBy / wasDerivedFrom / wasAttributedTo | 文档头应当是 PROV 的一个实例：实体（文档）← 活动（那一腿的提交）← 代理（所有者）；「重读所对端」就是一条 PROV 关系 |
| 7 | Guyatt 等 2008 — *What is "quality of evidence" and why is it important to clinicians?*，BMJ 336(7651):995–998；BMJ Best Practice 的 GRADE 说明页 | `[全文]` PMC + `[落地页]` | "GRADE uses four levels for quality of evidence: high, moderate, low, and very low."；"Quality may be downgraded as a result of limitations in study design or implementation, imprecision of estimates…, variability in results, indirectness of evidence, or publication bias"；GRADE 页：证据按设计起步于某一级（"starts at high quality and" 可被降级） | 证据的可信度**按设计分级、按具名因素降级**——审读的 recorded/certified 两级可扩成带降级理由的分级（间接性：测试并不测主张的措辞；从未变红；只记录正面） |
| 8 | Wilkinson 等 2016 — *The FAIR Guiding Principles for scientific data management and stewardship*，Scientific Data 3:160018 | `[全文]`：nature.com | "F1. (meta)data are assigned a globally unique and persistent identifier"；"R1.2. (meta)data are associated with detailed provenance" | 证伪器 ID 的「铸造不复用」是 FAIR 的 F1 在本项目的实例；文档头里的来源是 R1.2 |
| 9 | OpenTimestamps | `[落地页]`：站点首页 | "A timestamp proves that some data existed prior to some point in time." | 注册要可信就需要**项目之外**的时间戳；本项目的实际做法是推送（远端 main 的时间不由本地控制） |

未获、不支撑结论：MacCoun & Perlmutter 2015（PubMed 返回机器人拦截；仅检索摘要句 "More fields should, like particle physics, adopt blind analysis to thwart bias" `[元数据]`）；FEVER 事实核查数据集（两次猜错 ACL 文献号，均得到无关论文，已弃用）；Robillard & DeLine（Semantic Scholar API 429；Europe PMC 查询失败）；档案连续体模型（Upward）；ISO 42010；Gopen & Swan；ACM 徽章；Collberg；PRISMA；IBIS（Kunz & Rittel）。第一轮的其余未获项不变。

## 2. 六个外部理论各自改写方案的哪一条

| 理论 | 它回答的问题 | 改写 v1 的哪条 | 改法 |
|---|---|---|---|
| 开放科学（Kerr / Nosek / Chambers） | 一份研究记录何时算「先于结果」？ | P5 的 `direction` 与两段式落地 | direction 的两个合法值命名为 **prediction** 与 **postdiction**；forward 的证据是**注册**：ADR（Proposed）先提交并**推送**（可信时间戳），再提交实现；门禁核对 ADR 文件的首个远端提交早于其命名的实现文件的第一个提交；一腿一批的现行使 direction 在原则上不可核，必须改 |
| 论证理论（Toulmin） | 一条主张与它的证据之间靠什么连接？ | P3 主张账本的记录格式 | 每条主张是六元组：**claim**（主张）/ **grounds**（证伪器 ID：电池、变异体、故障、金样、门禁、实测）/ **warrant**（为什么这个证伪器真的检验这条主张——**人写的、必须被读的一句**）/ **backing**（担保的依据：来源与等级）/ **qualifier**（可信度等级，见 GRADE）/ **rebuttal**（反驳条件——ADR 的 Refutation Criteria 已是这个字段） |
| 档案学（ISO 15489） | 记录凭什么算证据？ | §1 的「折叠」 | 「由记录**算出**」改为「**见证**（attest）」：canonical 页是**人写的 attestation**，可靠性来自它的出处（谁、何时、对什么写成），不来自任何折叠；四属性成为记录的检查表——真实（文档头）、可靠（reviewed 对端）、完整（冻结、不改写）、可用（可定位、可取回、可呈现、可解释——站点与搜索属于这一属性，不是装饰） |
| 来源本体（PROV） | 「出处」的数据形状是什么？ | P2 文档头 | 头字段按 PROV 组织：实体 ← wasGeneratedBy（那一腿的提交）← wasAttributedTo（所有者）；wasDerivedFrom（译作的 source、主张所据的记录）；`reviewed` 的移动必须携带 used/对端（审读第五条）——这正是 `protocol.complete` 的 `just[0]` |
| 证据分级（GRADE） | 证据的可信度怎么表达？ | P3 的「有/无证伪器」 | 主张的 qualifier 分三级起步、按具名因素降级：**recorded**（有证伪器 ID）→ **exercised**（该证伪器被执行过并变红过一次，或杀死过一个注册变异体——审读的 certified）→ **certified**（有 warrant 评审 + 变异体覆盖）；降级因素：间接性、从未变红、只记正面；升级必须带证据提交 |
| 持久标识符与时间戳（FAIR / OpenTimestamps） | ID 与「何时」凭什么可信？ | P3 的 ID、P5 的注册 | 证伪器 ID 铸造不复用，退役走弃用注册表（本树已有 `check_deprecation_registry.sh` 的先例）；电池加 `--list` 输出机读清单，门禁对清单而非 grep 源码；注册的时间以远端推送为准 |

## 3. 对外部审读的逐条核对

| 审读条目 | 对树核对 | 裁定 |
|---|---|---|
| 一、诊断成立（README 叙事停在 v0.23.2、地图写 239 定律、CMake 版本对不上头文件） | 这正是 ADR-0133/0134 清扫前的树；已修 | 成立，已修 |
| 二、「折叠」在文档侧是 attest 不是 compute；建议 recorded / certified 两层 | 无需核对；ISO 15489 与 Toulmin 给了它出处 | **成立且是最重要的一条**；按 §2 改为 attestation + Toulmin + 三级 |
| 三、动机案例（README 叙事）不在 P3 覆盖内；模式门只抓上一次失败的形状 | `check_live_line` 确是模式门（三种标识符 + 戳）；README 的事实性内容目前只有计数配对 | 成立；**入口页的事实性内容全部生成或配对**成为显式的一腿 |
| 四、证伪器 ID 纪律 | LAW 编号确有插号：`L5.20a` 与 `L5.20` 并存；变异体以 M 号命名（M1–M58）**不是行号**——「行号漂移」在现役树不成立；`coverage_floors.txt` 现为按文件计数（raster.c 4、textpos.c 2），不按行；**`observations/` 在现役树不存在**，是退役线的目录（其 E2 脚本仍留在 `scripts/`：`analyze_e2_*.sh`、`check_slice_rebound.sh`、`check_e_series_runbook.sh`——新发现的残留） | 原则成立（铸造不复用、`--list`、弃用注册表、`obs:` 类在实测回归时再加）；两处事实已过时；`open:` 计为债务而非失败——采纳，防止给纯文献主张挂假证伪器；Goodhart（删掉诚实主张以改善棘轮）——采纳：主张退役须登记 |
| 五、`reviewed` 需要对端指针；审读债务按内容签名而非版本 | 与 PROV 的 used 关系同构 | 采纳 |
| 六、36 份归真须逐 ADR 引用证据；承重六份单独裁；方向条款要有门禁真的去核 | 与 Chambers「按问题、理论、方法先验收」同构 | 采纳；且门禁核对以**远端**提交为准（本地日期可改写） |
| 七、PDS 自身要有收敛基线 | 方案 v1 落地后约 4 脚本、4 棘轮、1 头、1 账本、1 风格页、季度审计——确在膨胀；`Eve` 见 `research/2026-12-06-paradigm-impact-survey.md` §6.3「dead paradigms' lesson」 | 采纳：下一个文档提案若新增多于退役，触发与内核同款的收敛审查；「元工作吃掉研究」加进那一节 |
| 八、腿 1 正确；干净环境；`count=N→count=TS` 误伤 | **核实**：`Makefile` 的金样归一化为 `sed -E 's/t=[0-9]+/t=TS/g; s/0x[0-9a-fA-F]+/0xADDR/g'`——任何以 `t=数字` 结尾的字段（`count=5` → `counTS`）都被当成时间戳；两侧对称所以不报错，但比较被削弱；电池在另一 cwd 下**未复现**失败（一次快速运行无 FAIL 行；原则仍成立：在 fresh temp dir 以安装形态跑）；`REPRODUCE.md` 提到腿 2、三张图改为真实 trace 的投影、kind×status 合法组合表、提案自带文档头——采纳 | 成立（正则一处需修：`\bt=[0-9]+` 限定词边界）；其余采纳 |
| LLM 条款以 caller-checkpoint 框架表述 | — | 这是**所有者的政策**（见 `planex` 的提交纪律）；框架上的表述更稳：机器草稿可逐字记录、需作者采纳才成为 attestation，机器视图必须标 generated——供所有者裁决，不替所有者决定 |

## 4. 「跳出项目」改变了什么：方案 v2 的骨架（未决定，待第三轮）

- **定位一句话改写**：文档体系是研究型项目的**证据基础设施**——记录见证、主张论证、视图生成；门禁只核形式，**语义靠 warrant 的评审**。
- **三类内容改名不改位**：records（记录，ISO 四属性）/ attestations（主张页，PROV 实例）/ views（视图，生成）；指南四象限不变；提案不变。
- **主张账本 → 论证账本**：Toulmin 六元组为行格式，qualifier 按 GRADE 三级起步、具名降级；warrant 是唯一必填的人写字段；`open:` 登记未建证伪器为主张的债务；退役登记。
- **注册协议**：prediction / postdiction；forward 须有远端时间戳的注册提交；门禁核对顺序；36 份 ADR 的归真逐份引用证据，承重六份单独裁。
- **文档头 = PROV**：`applies-to`（机械）/ `reviewed against <range>`（人读，带对端内容签名）/ `direction` / `wasDerivedFrom`。
- **入口页生成化**：README 与 docs/README 的事实性段落由生成器产出，散文只留导航。
- **PDS 自身的收敛基线**：文档机制计数只降不升，除非提案同时退役。
- **腿序**：1 可执行示例（含正则修正、fresh temp dir）→ 2 REPRODUCE.md → 3 论证账本 → 4 ADR v2 与注册协议、归真 → 5 视图投影 → 6 文档头全覆盖 → 7 风格/工具。

## 5. 尚未触及的领域（第三轮候选）

1. **设计论证（design rationale / IBIS：Kunz & Rittel 1970；Rittel & Webber 1973）**——「问题—立场—论证」的结构是 ADR 的学术祖先，两轮均未开。
2. **档案连续体模型（Upward）**——记录在「创建、捕获、组织、多元化」四维上的运动；对「何时算记录」更精确。
3. **文档漂移的实证研究（Robillard & DeLine；Aghajani；DocTer）**——读者地图（P7）的权重靠它。
4. **架构描述标准（ISO 42010：view / viewpoint / stakeholder / concern）**——视图集（P6）的正式词汇。
5. **Diátaxis 的批评与边界**——研究型项目的 Explanation 象限是否该是中心，需要反例。
6. **盲分析（MacCoun & Perlmutter）**——单维护者不能对自己盲；变异基线是项目现有的「盲对手」，这一类比需要原文确认。

## 6. 纠错台账

1. Nosek 2018 的 PMC 号：凭记忆填的 PMC5856252 是一篇 D-丝氨酸生物传感器的方法论文；改用 Europe PMC 的 DOI 查询取得摘要。
2. FEVER 的 ACL 文献号：N18-2054 与 P18-1042 均为无关论文（跨语言条目链接、PARA NMT）；放弃。
3. 一条检索（档案连续体）返回的全是 GRADE 的结果——检索工具串了，但把 GRADE 带进了视野，反而成为本轮最有用的来源之一。
4. 第一轮方案 v1 的「折叠 → 由记录算出」：本轮自纠为 attest。
