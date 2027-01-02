> **Status**: Research record, dated and frozen at 2027-01-02, written in Chinese — the survey behind the documentation-system proposal ([`../concepts/speculation/2027-01-02-documentation-system-proposal.md`](../concepts/speculation/2027-01-02-documentation-system-proposal.md)). The evidence grades are the derivation record's (`[全文]` / `[落地页]` / `[元数据]` / `[二手]`); only `[全文]` supports a conclusion. How the texts were opened: the web tools were rate-limited (15 calls per message) after the first batch, so the rest were retrieved as the original files with `curl` and read after local text extraction (the method the 2026-12-28 derivation record describes in its §7.1); no site requiring login, no credential. / 研究记录，冻结于其日期；证据等级沿用设计书的台账口径。

# 文档体系调研：来源、等级、关键句与对本项目的启示

## 0. 调查范围与结论先行

调查按八个维度展开（§3），共触及 43 项来源：**24 项读到全文**、4 项只到落地页、**15 项未获**（§4）。先行结论：

1. **文档体系的中心问题不是「写什么」而是「读者凭什么信」**。对研究型项目，文档的首要功能是让每个陈述可追溯到它底下的结果（Sandve 等 2013 的 Rule 9），其次是让读者按自己的意图到达正确的页（Diátaxis、Pirolli 的觅食理论）。
2. **理性可以被「假装」，所以文档必须记录方向**。Parnas & Clements 1986 的全文题名就是 "How and Why to Fake It"：人们永远得不到「从需求推导出程序」的完美过程，但可以产出「看起来像那样设计出来的文档」——本项目 v4 线的审计发现的正是这种事后合理化。
3. **可执行是防漂移的唯一机械保证**。rustdoc、Go examples、Sphinx doctest 三家顶尖开源项目走的是同一条路：文档里的示例就是测试。
4. **决策记录的生命周期要有「准入证据」**。TC39 的阶段制、PEP 的「版本库即记录」、Rust RFC 的两套说明（guide-level / reference-level）与 Google 设计文档的 non-goals，都是可借的形状；而本项目 36 份现役 ADR 仍标 Proposed，是「阶段无证据即可停留」的后果。
5. **视图要选，不是越多越好**。arc42 自称「tailorable」；SEI《Views and Beyond》把「决定记录什么」放在「怎么写」之前。

## 1. 读到全文的来源（`[全文]`）

| # | 来源 | 书目 / 打开方式 | 关键句（逐字） | 对本项目的意义 |
|---|---|---|---|---|
| 1 | Diátaxis（Daniele Procida） | diataxis.fr/start-here；网页工具与 curl 各读一遍 | "there are fundamentally four identifiable kinds of documentation, that respond to four different needs"；两轴："tutorials and how-to guides are concerned with what the user *does* (**action**)… reference and explanation are about what the user *knows*"；"Crossing or blurring the boundaries described in the map is at the heart of a vast number of problems in documentation."；"You don't have to believe in it and there is no exam. It is a wholly pragmatic approach." | 本树已按四象限分目录；但 Diátaxis 的四种形态服务的是「使用者」，研究型项目还有第五种读者——审计者（见 §3 维度四） |
| 2 | Design Docs at Google（Malte Ubl，2020-07-06） | industrialempathy.com；curl | "The design doc documents the high level implementation strategy and key design decisions with emphasis on the trade-offs."；non-goals "aren't negated goals" 而是本可成为目标却被刻意排除者；"Alternatives considered" 是 "one of the most important" 节；"If it is not [ambiguous], then there is little value in going through the process of writing a doc."；"If the designed system hasn't shipped yet, then definitely update the doc." | ADR 模板缺 Goals/Non-goals 与「何时需要一份 ADR」的准入条件；已上线后再改应以「修正文档」另存 |
| 3 | arc42 | arc42.org/overview、docs.arc42.org/home；curl | 十二节，"each with a clear purpose, tailorable to your specific needs"；"Open source and free… Proven in practice since 2005"；更轻的形态是 arc42 canvas；文档站按节组织 tips 与 examples | 对一个十个文件的内核，全十二节过重；应取其「节清单」做完备性对照，并把刻意不写的节写明理由 |
| 4 | Parnas & Clements 1986 | *A rational design process: How and why to fake it*，IEEE TSE SE-12(2):251–257；laputan.org 的 PDF，pdftotext | 摘要："although we will not succeed in designing a real product in that way, we can produce documentation that makes it appear that the software was designed by such a process"；正文："The good news is that we can fake it. We can present our system to others as if we had been rational designers and it pays to pretend do so during development and maintenance." | 本项目 v4 审计的结论（"code is written first, the essence derivation is constructed to match"）是这篇论文 40 年前的预言；文档体系必须区分「正向」与「重建」的设计记录 |
| 5 | Sandve, Nekrutenko, Taylor & Hovig 2013 | *Ten Simple Rules for Reproducible Computational Research*，PLoS Comput Biol 9(10):e1003285；出版社 HTML | Rule 1："the documentation can easily get out of sync with how the analysis was really performed… By instead specifying the full analysis workflow in a form that allows for direct execution, one can ensure that the specification matches the analysis"；Rule 9："connect a given textual statement (interpretation, claim, conclusion) to the precise results underlying the statement… a simple file path to detailed results, or the ID of a result… included within the text itself"；Rule 10：公开脚本、运行与结果 | 每条 canonical 主张应带「证伪器 ID」；电池的 LAW 编号、变异体编号、故障场景编号就是现成的 ID 空间 |
| 6 | Wilson 等 2017 | *Good enough practices in scientific computing*，PLoS Comput Biol 13(6):e1005510；出版社 HTML | 4b："Put text documents associated with the project in the doc directory… and/or an electronic lab notebook recording your experiments"；"Manuscripts: writing manuscripts in a way that leaves an audit trail"；对文档的诚实评价："people won't write comprehensive documentation until they have collaborators who will use it" | 本树的 `research/` 就是那本实验记录；单维护者项目应先保证「审计线索」而非「全面文档」 |
| 7 | Pirolli（1999 论文的书版重述） | *Information Foraging Theory*（Oxford 2007）第 1 章未校 proofs PDF（peterpirolli.com）；pdftotext；原论文 Pirolli & Card 1999 仅 `[元数据]` | 觅食框架：信息环境是 patchy 的，觅食者在「留在当前 patch 还是转移」之间决策（ diminishing returns 决定转移时机）；书稿本身仍带编辑批注 "[AQ: pls define 'scent'" | 导航设计的目标是「信息气味」：入口页要让读者一眼看出哪条路通向自己的目标；稳定的锚点与 ID 是气味的载体 |
| 8 | The rustdoc book — Documentation tests | doc.rust-lang.org/rustdoc/write-documentation/documentation-tests.html；curl | "rustdoc supports executing your documentation examples as tests. This makes sure that examples within your documentation are up to date and working." | 本项目的教程、how-to、FAQ 里的 C 代码块应当编译并运行；本会话手写教程时已手动编译过一次，该做法应成为门禁 |
| 9 | Go blog — Examples（Andrew Gerrand） | go.dev/blog/examples；curl | "Godoc examples are snippets of Go code that are displayed as package documentation and that are verified by running them as tests."；"Having executable documentation for a package guarantees that the information will not go out of date as the API changes."；输出比对规则："the testing framework captures data written to standard output and then compares the output against the example's "Output:" comment" | 与 rustdoc 同一实践；C 项目的版本是「抽取带标记的代码块 → cc → 运行 → 与期望输出比对」 |
| 10 | Sphinx — sphinx.ext.doctest | sphinx-doc.org 文档页；curl | 页面标题即主张："Test snippets in the documentation" | 文档工具链的内建测试是成熟生态的共识（Python 世界） |
| 11 | knitr（Yihui Xie） | yihui.org/knitr；curl | "Sweave was a clever and novel implementation of Literate Programming"；引 Knuth 1984 *Literate Programming* | 文学编程传统：说明与代码同体；本项目的「金样 + 电池」是它的测试版 |
| 12 | The Turing Way | GitHub README；curl | "a handbook to reproducible, ethical and collaborative data science"；"The Turing Way is a book, a community and a global collaboration" | 研究型项目的文档常以「活的手册」形态存在；本项目单维护者，取其「手册即记录」不取其协作部分 |
| 13 | TC39 process document | tc39.es/process-document；curl | 阶段制的定义："a process which provides guidelines for evolving an addition from an idea to a fully specified feature, complete with acceptance tests and multiple implementations"；Stage 3："The proposal is approved in principle and undergoing validation. The solution is complete and no further work is possible without feedback from tests, implementations, or usage." | 本项目的 ADR-0014 已借用其 Stage 2.7 设 Validated；但缺的是「进入下一阶段的准入证据」写法 |
| 14 | PEP 1 | python.org/dev/peps/pep-0001；curl | "The PEP should provide a concise technical specification of the feature and a rationale for the feature."；"Because the PEPs are maintained as text files in a versioned repository, their revision history is the historical record of the feature proposal." | 记录的版本库历史就是记录的一部分——这是「文档即账本」的先声 |
| 15 | Rust RFC 模板 | rust-lang/rfcs 0000-template.md；curl | 九节：Summary / Motivation / Guide-level explanation / Reference-level explanation / Drawbacks / Rationale and alternatives / Prior art / Unresolved questions / Future possibilities | 「两套说明」对应 Diátaxis 的两个读者；Drawbacks、Prior art、Unresolved questions 是 ADR 模板可补的节 |
| 16 | MADR | adr.github.io/madr；curl | Markdown Architectural Decision Records；模板与工具支持；ADR 目录分类的取舍 | 本项目的 ADR-0024/0036/0131 已超出 MADR 的节集，无需换模板，只需补阶段证据 |
| 17 | Google developer documentation style guide（About 页） | developers.google.com/style；curl | "This style guide helps you write clear and consistent technical documentation… Refer to project-specific guidelines first, then this guide… While this guide offers recommendations, prioritize clarity and consistency for your specific domain and readers, even if it means deviating from the guidelines." | 项目自有风格优先；「为读者清晰而偏离规则」是允许的 |
| 18 | PlainLanguage.gov 指南系列 | plainlanguage.gov；curl | "Plain language – content that is clear and easy to understand – is critical to helping the public to make sense of their obligations and benefits"；提到 Plain Writing Act of 2010 | 面向读者的教程/FAQ 应遵守/plain language 原则：短句、主动语态、先给读者要的 |
| 19 | Docs Like Code | docslikecode.com；curl | "Version control, automation, and real team collaboration — the same workflow developers already use, applied to technical documentation."；"Review with pull requests"、"Automate your builds" | 本项目已是 docs-as-code 实践（docs.yml 门禁） |
| 20 | Write the Docs — Docs as code 指南 | writethedocs.org/guide/docs-as-code；curl | "Documentation as Code (Docs as Code) refers to a philosophy that you should be writing documentation with the same tools as code: Version Control (Git) [Code Reviews]…" | 同上 |
| 21 | Lean blueprints（Patrick Massot） | GitHub PatrickMassot/leanblueprint 的 README（master）；curl | "a plasTeX plugin allowing to write blueprints for Lean 4 projects… originally created in 2020 for the Sphere Eversion Project… used by many projects"；引用 Terence Tao 的博文（该博文 403，未开） | 蓝图 = 人类可读的概念依赖图，每个节点连到形式陈述；本项目的「必要条件 → 机制 → 律 → 电池法则」正是这样一张图 |
| 22 | Material for MkDocs 站点 | squidfunk.github.io/mkdocs-material；curl | "End of life on May 5, 2027. Zensical is our modern successor" | 选渲染工具必须查寿命；工具本身也会成为文档债 |
| 23 | ArchUnit | archunit.org；curl | "Unit test your Java architecture… Start enforcing your architecture within 30 minutes using the test setup you already have." | 架构规则写成测试——本项目的 kernel/consumer 分割规则目前靠评审，没有测试 |
| 24 | LeanMath.org | leanmath.org；curl | "LeanMath – Mathlib Theorems and Proofs in Natural Language" | 形式化证明的「自然语言层」是另一种「为审计者写的视图」；只作旁证 |

## 2. 只到落地页的来源（`[落地页]`，不支撑结论）

| 来源 | 实际状态 | 备注 |
|---|---|---|
| Clements, Bachmann, Bass, Garlan, Ivers, Little, Merson, Nord, Stafford & Kazman 2010 — *Documenting Software Architectures: Views and Beyond*, 2nd ed. | CMU SEI 目录页（curl）；Pearson 样章 PDF 未取 | 目录页文字："independent of language or notation, on how to capture an architecture in a commonly understandable form"；"rules for sound documentation, the goals and strategies of documentation, architectural views and styles" |
| Nygard 2011 — *Documenting Architecture Decisions* | engleader.dev 的摘要页（网页工具）；原文（cognitect）未开 | 摘要："to explain a choice to a future maintainer" |
| mdBook | mdBook 文档站首页（JS 渲染，文本极少） | 仅知其为 Rust 生态的文档「书」工具 |
| Sphinx 首页 | sphinx-doc.org 首页 | "Python, C++ and other software domains" |

## 3. 八个维度，各来源教了什么

| 维度 | 问题 | 来源与教益 |
|---|---|---|
| 一、认识论地位 | 读者凭什么知道一页说的是「已证」还是「设想」？ | Parnas & Clements（方向可被假装）；TC39 / PEP（阶段与记录）；本树已有 directory-as-lifecycle，但缺方向与证据 |
| 二、证据链 | 每条陈述能否追到结果？ | Sandve Rule 1/9（可执行规格；陈述连结果 ID）；本设计书的 `[全文]/[落地页]` 台账 |
| 三、可执行性 | 示例会不会过时？ | rustdoc、Go、Sphinx doctest："guarantees that the information will not go out of date" |
| 四、读者意图 | 五种读者怎么到达正确的页？ | Diátaxis 四象限；Pirolli 觅食理论（气味、patch）；审计者是第五种读者 |
| 五、视图 | 架构该画哪几张图？ | arc42（十二节、可裁、canvas）；SEI（先决定记录什么）；Kruchten `[元数据]` |
| 六、决策记录 | 一份 ADR 何时写、写什么、何时升阶？ | Ubl（non-goals、alternatives、只在歧义时写、未上线就改文档）；Rust RFC（两套说明、Drawbacks、Prior art）；PEP 1（版本库即记录）；TC39（准入证据） |
| 七、可复现性 | 结果如何重现？ | Sandve 十规则；Wilson 2017（doc 目录、实验记录、审计线索）；Turing Way（活手册） |
| 八、工具与风格 | 用什么工具、什么文风？ | Docs as code（已是）；Google 风格指南（项目规则优先）；plain language；Material for MkDocs 的 EOL 告示（工具寿命）；ArchUnit（规则即测试） |

## 4. 未获清单（不支撑任何结论）

| 类别 | 文献 / 来源 | 实际状态 |
|---|---|---|
| 实证研究 | Robillard & DeLine — *A field study of API learning obstacles*，Empirical Software Engineering 16(6):703–732（2011） | McGill 站的 PDF 两次取回失败；仅书目 |
| | Aghajani 等 — *Software Documentation Issues Unveiled by Developers' Tweets*（IEEE TSE）等 | 检索无结果 |
| | Uddin & Robillard — *How API Documentation Fails*（IEEE Software） | 猜测的 URL 不存在 |
| 架构视图 | Kruchten 1995 — *Architectural Blueprints — The 4+1 View Model of Architecture*，IEEE Software 12(6):42–50 | 仅在第三方的文献表里见到书目 |
| | ISO/IEC/IEEE 42010 | iso.org 返回 403 |
| 写作 | Gopen & Swan 1990 — *The Science of Scientific Writing*，American Scientist 78(6) | 站点返回 503 |
| | Knuth 1984 — *Literate Programming* | ACM DL 403； stanford 镜像不存在；仅在 knitr 页上见到引句 |
| 复现性 | Collberg & Proebsting — 可复现性调查 | arXiv 查询为空（一个猜测的 ID 指向了无关的控制论论文，已弃用） |
| | ACM — Artifact Review and Badging | 403 |
| 设计论证 | Kunz & Rittel 1970（IBIS）；Rittel & Webber 1973（wicked problems）；Carroll 的极简主义（1990）；Green & Blackwell 的认知维度 | 未检索/未开（认知维度条目见本树术语表，本次未取原文） |
| 工具 | Vale（散文 linter）的定义句；GitHub CODEOWNERS 文档；Quarto 执行文档 | GitBook 页面未捕到定义句；404；404 |
| 文献综述方法 | PRISMA 2020 | 未检索 |

## 5. 纠错台账

1. Robillard & DeLine 论文的年份与会议：出发时以为是 ESEC/FSE 2013；dblp 记录为 Empirical Software Engineering 16(6)，2011。
2. Collberg 的 arXiv ID：凭记忆填的 1303.2280 是一篇控制论论文；已弃用，该来源转入未获清单。
3. Lean blueprint 的仓库：`leanprover-community/blueprint` 不存在；工具是 `PatrickMassot/leanblueprint`。
4. rustdoc 的 doctest 章节：`what-is-rustdoc` 页不含测试说明；正确页是 `write-documentation/documentation-tests.html`。
5. Pirolli 的书稿是未校 proofs（含编辑批注）；定义「scent」的一句不在此稿内，只能以觅食框架的 patch 决策论引用。
6. Material for MkDocs：出发时以为是活跃工具；站点公告 2027-05-05 终止、由 Zensical 接替。
