> **Status**: Research record, frozen at its date (2026-12-28), written in Chinese — the commissioned from-zero derivation whose canonical English rendering is [`../concepts/canonical/2026-12-28-the-derivation.md`](../concepts/canonical/2026-12-28-the-derivation.md) ([ADR-0135](../decisions/proposed/ADR-0135-the-derivation-is-canonical.md)). Committed verbatim below the rule; the evidence ledger (§7) is the record's own. / 研究记录，冻结于其日期（2026-12-28），以中文写成；canonical 英文版见上链。以下为原文。

---

# UI 本质推导与内核机制设计书

> 日期：2026-12-28　　性质：从零开始的推导（不以现有项目为出发点）　　所有引文均取自本会话实际打开的一手文本

## 摘要

- **UI 是什么**：本设计采用的第一性原理不是自创的，而是 Card, Moran & Newell 1983（p. 4）的定义——界面是“the user and the computer engage in a communicative dialogue”这场对话用到的**全部机制**，其成立条件是双方都能访问符号流，其行动能力是**打断、查询、纠正**（§2.1）。对话的组织方式取自会话分析（轮次“no gap and no overlap”、落地标准、自我修复优先），对话一方的能力上限取自同一本书、其 1986 年重述章与后续一手文献（感知周期约 100 ms、一次只做一件刻意的事、工作记忆三四个组块）（§2.2–2.3）。
- **必要条件**：由定义演绎出五条，五处会断裂的地方——同流可见、轮次不重叠、可查询、可纠正、不空隙（§2.4）。
- **机制**：通过四条关卡的只有 **3 个机制、4 条律、1 个推论、1 条验证义务**：命令账本（状态＝折叠(历史)）、手势会话（进行中的轮是不入账的临时后缀）、投影结算（可见量是状态的函数，结算完才呈现）；全序与入账、显示即投影、一轮一结算、预算；按类型可见的动作词表；优化须与参照路径等价。它们是同一个公式的成分：**显示 ＝ 结算(折叠(已提交前缀 ++ 临时后缀))，且在预算之内**（第 3、4 章）。
- **为什么是它们而不是别的**：每个机制都对“不用机制”和 2–5 个具体替代方案（逐命令逆操作、快照、模式、线程、多路约束求解、急切推送、增量计算、偏序版本、会话类型）做了排他论证；每个被拒绝的候选都写明了重新准入的触发条件（第 3、6 章）。
- **UI 怎么做**：五步做法、一份最小形式规格、六个不走新机制的典型场景、一份十条的实现者检查单（第 5 章）。
- **被埋没的思想**（§2.5）：界面定义句本身；Sketchpad 把约束画在图上；Genera 用输出历史记录类型；Star 的通用命令；Garnet/Amulet 的交互器与命令对象；修复的自我优先；Lustre 的“时钟不绑定物理时间”；增量必须等于全量；构建系统的“至多一次”。
- **与现有内核的关系**（第 8 章，事后对照、不参与推导）：账本＋折叠＋游标、全序律、有类型的呈现树被独立地重新推出，与现有 Acta 内核重合；差异集中在四处：把行为、协议、交互器统一为会话栈；把“显示＝结算后的投影”提升为律；把逐帧入史（L4）降为缓存；把常数改为带区间的配置。
- **证据状况**：32 项一手来源读到全文并支撑结论（§7.2）；另有 40 余项只有元数据或落地页、**不支撑任何结论**（§7.3），其中包括几篇常被转引的经典（Hutchins/Hollan/Norman 1985 的“两道鸿沟”、Shneiderman 1983 的直接操纵定义、Miller 1968 的 0.1/1/10 秒、Winograd & Flores 1986）。全部原文因抓取工具限流而改由 `curl` 直取并在本地提取文本层，已在 §7.1 说明。

## 第 1 章　方法、关卡与证据纪律

### 1.1 委托与基线

委托要求：放下“从项目出发”的旧推导，从零开始，先广泛调查公开的学术文献与技术史，从 UI 设计思想史中发掘被埋没的思想，再以“UI 本质推导”为第一性原理回答“UI 是什么”“UI 怎么做”；设计每一个机制时都要回答“为什么是它而不是别的”，并说明机制之间的联系。

委托方给出的基线判断（原话）：

> 「加机制」本身不产生价值，机制的总量必须向「UI 的本质」收敛，而不是向「创新清单」膨胀。

并固化了四条硬性关卡（原话，任何候选机制过不了关就丢掉）：

1. **默认拒绝**：新机制默认「不加入」，除非能证明「缺它会让 UI 本质在某个环节断裂」；
2. **本质必要性**：每个机制必须从「UI 是什么」的第一性原理演绎推出，不能从「别的系统都有」归纳推出；
3. **排他性论证**：每个机制必须回答「为什么是它而不是其他候选机制（或不用机制）」；
4. **证据链纪律**：一切结论标注一手来源（论文标题、发表 venue、年份、机构），二手转述不算数。

本文把四条关卡当作检验程序：第 2 章推出“UI 是什么”和由它演绎出的**必要条件**；第 3 章对每个候选机制逐一过四关；第 4 章给出机制间关系与收敛检验；第 5 章用被接纳的机制回答“UI 怎么做”；第 6 章列出被拒绝的候选与“重新准入的触发条件”；第 7 章是证据台账、纠错台账与未获清单。

### 1.2 标注约定

- **引文**：逐字，后随方括号出处，格式为“作者 年份，venue，页或章节”；多数在 40 词以内，个别定义性句子更长。每条引文只取自本会话实际打开的原始出版物文本。
- **等级**：`[全文]`＝读到了原始出版物的文本层（或对扫描页做了目视转写并注明）；`[落地页]`＝只读到出版方/作者页面上的摘要或书目；`[元数据]`＝只有书目数据；`[二手]`＝只在别人的文献里看到转述。只有 `[全文]` 才被当作设计依据；`[落地页]`/`[元数据]`/`[二手]` 条目一律进第 7 章的“未获清单”，不支撑任何结论。
- **推断**：凡是由分析者做的综合、类比或设计选择，都显式标“推断”，与“来源说了什么”分开。
- **打开方式声明**：本会话的网页检索工具全程限流（每次消息 15 次的额度被并行调查占满，返回 429），因此所有 `[全文]` 都是分析者或其调查代理用 `curl` 直接取回原始文件（PDF/PS/HTML）、在本地用 `pdftotext`/`ps2pdf` 提取文本层后读到的；个别 PDF 文本层乱码的（Fran 1997 论文第 1–4 页）用渲染页面做目视转写，其中第 1–2 页已由分析者本人再次目视核对。没有访问任何需要登录的站点，没有使用任何凭据，没有克隆或修改任何仓库。
- **“一手”的判定口径**：以“是否亲自读到了原始出版物的文本”为准，而不以取回工具为准。这一点与“用网页抓取工具打开”的字面做法不同，如实记入第 7 章的纪律台账。

### 1.3 调查范围（实际执行）

| 批次 | 主题 | 代表来源 | 状态 |
|---|---|---|---|
| A | UI 的一手定义（媒介、目的） | Sutherland 1963；Engelbart 1962；Kay & Goldberg 1977 | 已读全文 |
| B | 人的常量（认知与时间） | Card/Moran/Newell 1983；Hutchins/Hollan/Norman 1985；Shneiderman 1983；Miller 1968；Card/Robertson/Mackinlay 1991；Hollan/Hutchins/Kirsh 2000；Kirsh/Maglio 1994 | 见第 7 章 |
| A2 | 被 GUI 主流埋没的谱系（约束、呈现类型、通用命令、交互器、命令对象） | Sketchpad；Genera/CLIM；Xerox Star；Garnet；Amulet；ThingLab | 已读全文（Pygmalion、Fabrik、MVC 原注未获） |
| C | 机器侧候选机制（同步、增量、版本、构建、事件溯源、会话类型） | Lustre；Esterel；FRP；AFP；Adapton；差分数据流；Naiad；Build Systems à la carte；Honda 等 | 已读全文（Datalog、TQuel、Hoare、Abowd & Dix 未获） |
| D | 对话的组织（轮次、修复、落地） | Sacks/Schegloff/Jefferson 1974；Schegloff 等 1977；Clark & Brennan 1991 | 已读全文（Austin、Searle、Winograd & Flores、Pask、Laurel 未获全文） |
| E | UI 软件架构史 | Coutaz 1997（PAC）；Myers 1990（交互器）；Garnet；Amulet | 已读全文（Seeheim、Arch、Dix、Myers 1995、Buxton、Cassowary 未获全文） |

调查中被一手来源纠正的预期、来源之间的矛盾以及全部未获条目，集中列在第 7 章。

---

## 第 2 章　UI 是什么：从一手定义到必要条件

### 2.1 起点：先摆出一手定义，再做综合

**定义 A（界面是对话用到的全部机制）**
> “The key notion, perhaps, is that the user and the computer engage in a communicative dialogue whose purpose is the accomplishment of some task.”
> “It can be termed a dialogue because both the computer and the user have access to the stream of symbols flowing back and forth to accomplish the communication; each can interrupt, query, and correct the communication at various points in the process.”
> “All the mechanisms used in this dialogue constitute the interface: the physical devices, such as keyboards and displays, as well as computer's programs for controlling the interaction.”
［Card, Moran & Newell 1983，*The Psychology of Human-Computer Interaction*，Lawrence Erlbaum Associates，§1.1，p. 4；Xerox PARC 与 Carnegie-Mellon University；出版社预览 PDF 文本层，全文（到 p. 32）］

同页还断言这一性格不会因技术演进而消失：“human-computer interaction is unlikely ever to lose this character of a conversational dialogue.”（p. 5）

这是本设计采用的第一性原理，而且它**不是分析者的综合**，是人机交互学科的奠基教材自己给出的定义。它包含四个要素：**一个双方都能访问的符号流**、**一个目的（完成任务）**、三种行动能力（**打断、查询、纠正**）、以及“界面＝这对话用到的**全部机制**”。推导从这里出发，而不是从任何系统的功能清单出发。

**定义 B（回路结构）**：“a graphical input coupled to some kind of computation which is in turn coupled to graphical output is a truly powerful tool for education and design.”［Sutherland 1963，*Sketchpad: A Man-Machine Graphical Communication System*，MIT 博士论文，1963 年 1 月；剑桥大学计算机实验室电子版 UCAM-CL-574（2003，Sutherland 本人校读），p. 130，全文］——论文标题本身即称“通信系统”。

**定义 C（目的与归属）**：“By "augmenting human intellect" we mean increasing the capability of a man to approach a complex problem situation, to gain comprehension to suit his particular needs, and to derive solutions to problems.” “We assume that it is our H-LAM/T system (Human using Lauguage [sic], Artifacts, Methodology, in which he is Trained) that has the capability and that performs the process in any instance of use of this repertoire.”［Engelbart 1962，*Augmenting Human Intellect: A Conceptual Framework*，SRI Summary Report，I.A 与 II.C；第三方转录本＋官方页面片段，全文］——能力属于“人＋语言＋制品＋方法＋训练”的整个系统；界面的职责是让人“按其 particular needs”获得理解。

**定义 D（媒介是活的）**：“Moreover, this new "metamedium" is active—it can respond to queries and experiments—so that the messages may involve the learner in a two-way conversation.”［Kay & Goldberg 1977，*Personal Dynamic Media*，IEEE *Computer*，1977 年 3 月，pp. 31–41，Xerox PARC，p. 31，全文］

**定义 E（界面的组成单位是“交互线程”）**：PAC 代理 “is intended to convey a thread of interaction”［Coutaz 1997，DSV-IS'97，Springer，pp. 15–32，§3，Clips-IMAG Grenoble，全文］。

四条定义指向同一个结构：回路（B）、目的（C）、双向性（D）、线程单位（E），而被当作“界面”定义的是 A：**一场通信对话，以及它用到的全部机制**。

### 2.2 人的常量：对话的一方是什么样的处理器

定义 A 没有说明对话双方的能力限制；同一本书的第二章给出了。以下数值取自原图 2.1（p. 26，目视核对）与正文，均为“典型值 [区间]”，不是定值：

| 人的参数 | 数值 | 出处 |
|---|---|---|
| 感知处理器周期 τP | 100 [50–200] ms | 图 2.1，p. 26 |
| 认知处理器周期 τC | 70 [25–170] ms | 图 2.1，p. 26 |
| 工作记忆容量 | 3 [2.5–4.1] 组块（另一测量 7 [5–9]） | 图 2.1，p. 26 |
| 工作记忆衰减（3 组块） | 7 [5–34] s | 图 2.1，p. 26 |

三条可引的规律：

- **体验有量子**：“Two brief pulses of light within a cycle combine their intensities in a more complicated way, but still give a single percept. Thus there is a basic quantum of experience; and the present is not an instantaneous dividing line between past and future, but has itself duration.”［Card 等 1983，p. 32，全文］
- **刻意的行动是串行的**：“Thus the cognitive system can be aware of many things, but cannot do more than one deliberate thing at a time.”［Card, Moran & Newell 1986，*The Model Human Processor, An Engineering Model of Human Performance*，载 *Handbook of Perception and Human Performance* Vol. 1，Wiley，§4.2.3，p. 45-10；1986 年对 1983 模型的重述，第三方课程站托管的扫描件，目视核对］。跨任务的量级佐证：“In contrast, central processing appears to be strictly serial: When faced with two tasks in competition, individuals consistently encounter a “psychological refractory period” before being able to perform the second task”［Zheng & Meister 2025，*The unbearable slowness of being: Why do we live at 10 bits/s?*，Neuron 113(2):192–204，Caltech，§7.2，arXiv v2 与 PMC 全文；综述性论证，非新实验］。
- **行动到感知有回路延迟**：“The feedback loop from action to perception is sufficiently long (200~500 msec) that rapid behavioral acts such as typing and speaking must be executed in bursts of preprogrammed motor instructions”［Card 等 1986，§3.1，p. 45-6］。工作记忆容量上限的一手佐证：“A single, central capacity limit averaging about four chunks is implicated along with other, noncapacity-limited sources.”［Cowan 2001，*The magical number 4 in short-term memory*，Behavioral and Brain Sciences 24(1):87–114，University of Missouri，摘要，出版社 PDF 全文］。

另外，设计者一侧的一条一手限定（说明“可见的动作”比“真实的可能”更重要）：“The designer cares more about what actions the user perceives to be possible than what is true.”［Norman 1999，*Affordance, Conventions, and Design*，interactions 6(3):38–43，作者站全文］。

**推断（把两组一手陈述对接）**：Lustre 把“时钟”与物理时间脱钩，并把基本时钟定义为 “setting the minimal “grain” of time within which a program cannot discriminate external events, and which corresponds to its response time.”［Halbwachs, Caspi, Raymond & Pilaud 1991，Proceedings of the IEEE 79(9):1305–1320，全文］。Card 等把人的当下定义为有长度的“体验量子”。两个“粒度”恰好是同一个界面回路的两侧：机器的瞬间短于人的量子没有意义，长于人的工作记忆衰减则对话断线。**推断**：界面的逻辑时间应当以“人能分辨的一个轮次”为单位，而不是以物理时间为单位。这不是任何一篇文献的原话，是两处一手陈述的对接，本设计把它当作第 3 章律三、律四的来源。

### 2.3 对话的组织：轮次、落地、修复

定义 A 只说“可以打断、查询、纠正”；对话本身怎么组织，需要会话分析的文献：

1. **轮次**：“Transitions (from one turn to a next) with no gap and no overlap are common.” ［Sacks, Schegloff & Jefferson 1974，Language 50(4):696–735，§4.4，全文］轮次的组织是 “locally managed, party-administered, interactionally controlled, and sensitive to recipient design”（摘要）。
2. **落地（grounding）**：“In communication, common ground cannot be properly updated without a process we shall call grounding.” “The contributor and his or her partners mutually believe that the partners have understood what the contributor meant to a criterion sufficient for current purposes. This is called the grounding criterion.”［Clark & Brennan 1991，APA，pp. 127–149，摘要与正文，全文］并且 “people ultimately seek positive evidence of understanding.”（正文）。
3. **修复**：“An Organization of repair operates in conversation, addressed to recurrent problems in speaking, hearing, and understanding.”；“self-correction and other-correction are related organizationally, with self-correction preferred to other-correction.”；“In sum: self-initiated repairs yield self-correction, and opportunities for self-initiation come first.”［Schegloff, Jefferson & Sacks 1977，Language 53(2):361–382，摘要与 §5.3，全文］

**推断**：定义 A 的“打断、查询、纠正”恰好对应这三种组织——打断对应轮次（N2），查询对应可见的动作词汇（N3），纠正对应修复（N4）；“双方都能访问符号流”对应共同基础（N1）。于是“UI 是什么”有了完整的一手回答：

> **UI 是人与机器之间一场以完成任务为目的的通信对话，以及这场对话用到的全部机制；它的一方是一个以约 100 ms 的量子感知、一次只做一件刻意的事、只能记住三四个组块几秒钟的处理器。**

### 2.4 必要条件：五处会断裂的地方

把定义 A 的四个要素与人的常量放在一起，可以演绎出对话成立的**必要条件**。每条都写出“断裂时人看到什么”：

| 编号 | 必要条件 | 从哪里演绎出来 | 断裂的样子 |
|---|---|---|---|
| **N1 同流可见** | 存在一个双方都能访问的状态；人看到的就是它现在的样子 | 定义 A“both … have access to the stream”；2.2 的工作记忆容量与衰减（共同基础不可能装在人脑里，只能在外部、且必须持续属实） | 人据以行动的画面与真实状态不一致；或人必须记住本不必记住的东西 |
| **N2 轮次不重叠** | 机器对一轮的反应完整结算之后，才呈现、才取下一轮 | Sacks 等“no overlap”；2.2 的“体验量子”（同一量子内出现的两幅不一致画面会被并成一个知觉）与串行行动 | 画面闪现中间态；或一次操作的前后状态互相穿插 |
| **N3 可查询** | 对所见对象能做什么，是可以由“它是什么”算出来的 | 定义 A“query”；Norman 1999“user perceives to be possible” | 可用动作藏在各控件里，既不能显示也不能检验；换一种对象要改一套控制器代码 |
| **N4 可纠正** | 一轮可以在完成之前中止、在完成之后回到之前；发起者优先 | 定义 A“interrupt, … correct”；Schegloff 等“self-initiated … come first” | 错一步就只能继续错；或“恢复原样”要每条命令各写一遍 |
| **N5 不空隙** | 反应在人的常量之内完成，否则对话线程丢失 | Sacks 等“no gap”；2.2 的回路延迟与工作记忆衰减 | 人不知道机器是否收到，于是重发或离开 |

N1、N2、N4、N5 由对话的结构与人的常量决定；N3 由“查询”这一行动能力决定。**没有第六条**：表现风格、媒介种类、协作人数、性能都不在其中（见 2.6）。

### 2.5 被埋没的思想（本次实际挖到的）

以下各条都是一手原文里写着的、本设计据以推出机制的思想。称它们“被埋没”，是分析者的经验判断：在常见的界面框架里它们通常不是内核的一等公民；本会话没有为此取计量证据，因此只作为叙述，不作为结论。

1. **界面＝对话用到的全部机制；打断、查询、纠正**（Card 等 1983，p. 4）。本设计取用的是 p. 4 的定义句。→ 推出 N1–N4 与三个机制的一一对应。
2. **约束画在图上，可以擦掉**：“The conditions themselves are displayed on the drawing so that they may be erased or changed with the light pen language.” “Not only does displaying abstractions make it possible for the human user to know that they exist, but also displaying abstractions makes it possible for him to aim at them with the light pen and, for example, erase them.”［Sutherland 1963，全文］→ 规则是可见对象，不是代码里的暗知识（N3）。
3. **输出历史记录类型，显示就是词汇表**：“Each time output is done to a dynamic window, one or more presentations are created and saved in the window's history.” “It is this classification and translation that gives you context-dependent mouse sensitivity practically “for free.””［Symbolics，*Programming the User Interface*（Genera 8.x），官方文档扫描件，全文］；“Since the type of the object is known, CLIM knows which operations are appropriate to perform on it.”［*CLIM Release 2.0*，Symbolics 手册，全文］→ N3 的机器侧。
4. **通用命令按类型解释**：“Star achieves simplicity without sacrificing functionality by having a small set of generic commands apply to all types of data” “Each type of data object interprets a generic command in a way that is appropriate for it.”［Johnson, Roberts, Verplank, Smith, Irby, Beard & Mackey 1989，IEEE Computer 22(9)，非官方镜像全文］→ 少量动词 × 开放的类型。
5. **交互器：少数行为、与外观无关、有开始/停止/中止**：“The observation that makes Interactors feasible is that there are only a few distinct behaviors used in graphical user interfaces.”［Myers 1990］；“They are entirely ‘‘look’’ independent; any graphics can be attached to a particular ‘‘feel’’”［Myers 等 1990，IEEE Computer 23(11):71–85，全文］→ M2。
6. **命令是显式对象，可换对象重做**［Myers & Kosbie 1996，CHI'96］→ M1 中“命令是值”。
7. **修复：自我修复优先**［Schegloff 等 1977］→ 中止先于撤销，撤销属于发起者。
8. **时钟不绑定物理时间；粒度＝响应时间**［Halbwachs 等 1991］→ 律三、律四。
9. **增量必须等于全量；急切的增量不适合交互**［Acar 等 2002；Hammer, Khoo Yit Phang, Hicks & Foster 2014，*Adapton*，PLDI 2014，pp. 156–166，University of Maryland，全文］→ 第 6 章的准入条件。
10. **调度器与重建器分离；“至多重建一次”**［Mokhov, Mitchell & Peyton Jones 2020，*Build Systems à la carte*，JFP 30:e11，全文］→ M3 的结算。

### 2.6 不属于本质的东西

- **表现风格**：交互器“与外观无关”（Myers 等 1990），说明“好看”可以在不触动行为的前提下更换；因此它不是内核机制。
- **媒介内容**：Kay & Goldberg 的“元媒介”说明媒介的种类是开放的；类型越开放，越需要“按类型解释”的词表（N3），但媒介本身不是机制。
- **性能**：Fran 把语义与实现分开，正是为了让优化不污染语义（Elliott & Hudak 1997，pp. 1–2）；性能是实现约束，不是机制（第 3 章律四）。
- **协作**：定义 A 的对话双方是“the user and the computer”；Clark & Brennan 的落地虽然是在人与人之间测得的，但本设计只借用其“落地标准”，不把多方对话引入内核（第 6 章）。

---

## 第 3 章　机制：逐个过四关

本章只审三个候选机制和四条约束它们的律。候选清单的来源是第 2 章的五个必要条件（N1–N5），而不是任何现有系统的清单。每个机制按同一顺序过四关：**① 缺它会断在哪**（默认拒绝）、**② 从“UI 是什么”的演绎**（本质必要性）、**③ 为什么是它而不是别的或不用**（排他性）、**④ 证据链**。

先给出全部结论的骨架，后文逐项论证：

| 机制 | 回答的必要条件 | 一句话定义 | 结论 |
|---|---|---|---|
| **M1 命令账本** | N4 可修复 | 状态不是一个被修改的东西，而是“折叠(历史)”；历史是已提交轮的全序记录，游标可在历史中移动 | 接纳 |
| **M2 手势会话** | N4（提交前的修复）＋N2（轮的单位） | 一个手势是“进行中的轮”：它的中间状态是不入账的临时后缀，提交则追加，中止则丢弃 | 接纳 |
| **M3 投影结算** | N1 共享状态属实＋N2 不重叠 | 一切可见量都是状态的函数；每轮结束时按依赖序各算至多一次，结算完才呈现 | 接纳 |
| **律一 全序与入账** | N4 的精确性 | 账本是全序序列；时间、随机数、外部读数等非确定输入必须作为数据随命令入账 | 接纳 |
| **律二 显示即投影** | N1 | 禁止任何“只存在于显示里”的可变状态 | 接纳 |
| **律三 一轮一结算** | N2 | 取下一个事件之前，当前轮必须结算完成 | 接纳 |
| **律四 预算** | N5 | 结算耗时不得超过人的常量；超预算是准入任何优化的**唯一**许可证 | 接纳 |
| 增量/自调整计算、多路约束、偏序版本、会话类型、连续时间 FRP、Datalog 等 | — | — | 默认拒绝（触发条件见第 6 章） |

三个机制与四条律还原到底只是一句话：**UI 是“对话记录”的函数**——账本是记录，折叠是记录的意思，结算是对话中每个轮次的收口。

### 3.1　M1 命令账本：状态 = 折叠(历史)

#### 定义

- **轮（turn）**：一方对共享状态的一次完整行动。人的轮是一条已提交命令；机器的轮是对该命令的完整反应（结算后的画面）。
- **账本 T = ⟨t₁, …, tₙ⟩**：已提交轮的只增序列。每条 tᵢ 是一个**值**（命令名、目标、参数，以及该轮用到的全部非确定输入，见律一），不是一段不透明的程序。
- **折叠**：Sₖ = fold(t₁ … tₖ)，S₀ 为初态。**状态不是被修改出来的，是被算出来的**；任何时刻的状态由“到哪一格为止”唯一决定。
- **游标 h ≤ n**：当前采纳的位置，当前状态 S = fold(t₁ … t_h)。
  - **撤销**（undo）＝h ← h−1；**重做**（redo）＝h ← h+1；**新命令**＝截去 h 之后并追加。
  - **重放**（repeat）＝把账本中某条旧命令作为值再追加一次，可换目标（目标须满足同一类型，见 3.1 末）。
- **快照**：fold 在某格上的缓存。它是实现细节，不改变任何语义。

#### ① 缺它会断在哪：修复

没有账本时状态只能被“就地修改”，于是修复只能靠两种办法：给每条命令手写一个逆操作，或者干脆不允许修复。两处一手材料说明“不允许修复”从一开始就不可行、而“就地修改＋逆操作”从一开始就有代价：

- 最早的商品化 GUI 规格书已经需要中止：“Move is a mode. If the user wishes to abort it after pressing the MOVE key, he may do so by invoking Stop before specifying the destination. The original selection will become highlighted again and will remain unchanged.”［Xerox 1981，*STAR Release 1 Product Software Functional Specification* 596P81779 v5.3，§Move，Xerox 官方扫描件，全文］“恢复成原样”是对状态的要求，而不是对某个按钮的要求。
- 交互器模型把同样的要求写成通则：“There may also be an abort event that will prematurely cause it to exit and restore the status as if it had not started. All Interactors are able to restore the state if an abort event happens.”［Myers 1990，*A New Model for Handling Input*，ACM TOIS 8(3):289–320，§6.1.1，Carnegie Mellon University，全文］“as if it had not started”——“仿佛没发生过”这个措辞就是“状态 = 折叠(前缀)”的通俗表达。

断点的位置：一旦状态只能被就地修改，“恢复成原样”就必须由每个命令的作者逐条实现并保证正确；任何一条写错，N4 在该命令处断裂，而 N4 是对话组织固有的组成部分（见 ②）。

#### ② 从“UI 是什么”的演绎

对话分析把修复列为对话的**常设组织**，而不是错误处理：“An Organization of repair operates in conversation, addressed to recurrent problems in speaking, hearing, and understanding.”［Schegloff, Jefferson & Sacks 1977，*The Preference for Self-Correction in the Organization of Repair in Conversation*，Language 53(2):361–382，摘要，UC Irvine/UCLA，全文］既然 UI 是对话（第 2 章），修复就不是可选功能；而“修复一个轮次”在字面上就是“回到该轮开始之前的共享状态”——这要求状态**可由记录重新得到**。把这条要求写成定义，就得到“状态 = 折叠(历史)”；账本是它的最小数据结构。

同一个组织还规定了修复的**优先次序**，这决定了账本应当让谁来修：“self-initiated repairs yield self-correction, and opportunities for self-initiation come first.”［同上，§5.3］**推断**：因此撤销/重做属于发起该轮的一方（用户）自己，机器不应在没有留下可见轮次的情况下替用户改状态。

#### ③ 为什么是它，而不是……

| 候选 | 结论 | 理由 |
|---|---|---|
| 不用机制（就地修改＋每命令逆操作） | 拒绝 | (a) “恢复原样”退化为逐命令的手工义务，不由结构保证；(b) 手势中止（M2）无论如何需要“前缀之后的部分可整段丢弃”的结构，逆操作法仍要另建一套；(c) 撤销后重做时，命令里的非确定输入（新对象编号、时间等）需要另行保存才能“同一个” |
| 每命令逆操作的对象（Amulet 命令对象） | 不足以单独成立，但其“命令是显式运行时对象”的做法被吸收 | Amulet：“A key feature of the Amulet design is that all graphical objects and behaviors of those objects are explicitly represented at run-time.”［Myers 等 1997，*Amulet*, IEEE TSE 23(6):347–365，Carnegie Mellon University，全文］。它证明了命令必须是**值**，但它的撤销是“对当前状态施加逆变换”，不是“回到历史中的那一格”；账本把后者作为定义 |
| 快照/检查点 | 不作为机制，作为缓存准入 | 语义上快照只是 fold 的缓存；若把快照当作“真正的历史”，则它不提供命令值，重放（换目标）无从谈起 |
| 偏序版本/点戳（Naiad、差分数据流） | 默认拒绝 | 它们解决的是“多条流并发推进时的版本协调”［McSherry 等 2013，CIDR，Microsoft Research Silicon Valley：“the state of the computation varies according to a partially ordered set of versions rather than a totally ordered sequence of versions as is standard for incremental computation”，全文；Murray 等 2013，SOSP，Microsoft Research Silicon Valley，pp. 439–455，全文］。单方对话的历史是全序的，偏序在此没有断裂点需要它去补；触发条件见第 6 章 |
| 数据库事务日志、时态数据库（TQuel） | 不引用 | 一手正文未获（见第 7 章） |

**账本相对逆操作的排他性论证（推断，逐条对应一手依据）**：

1. **精确性由构造给出**。撤销后的状态不是“逆变换的输出”，而是定义上的 fold(前缀)。这与增量计算文献对正确性的要求同构：“the adapted output is the same as the output of a complete re-evaluation with the changed inputs.”［Acar, Blelloch & Harper 2002，*Adaptive Functional Programming*，POPL 2002，pp. 247–259，Carnegie Mellon University，全文］——那里是“增量路径必须等于全量路径”，这里是“撤销路径按定义等于全量路径”。
2. **确定性要求随之明确**。同步数据流语言把确定性写成语言性质：“results in deterministic programs from both functional and temporal points of view.”［Halbwachs, Caspi, Raymond & Pilaud 1991，*Lustre*，Proceedings of the IEEE 79(9):1305–1320，IMAG/LGI-2 Grenoble 与 VERILOG，全文］重放要得到同一状态，折叠必须是确定的——这直接产出律一。
3. **一个结构承担四种修复**。中止、撤销、重做、重放都是“游标在历史上的位置”，没有任何一种需要额外的数据结构。Amulet 把它们列为同一组能力：“the user can select any previous operation and selectively undo it, repeat it on the same objects, or repeat it on new objects.”［Myers & Kosbie 1996，*Reusable Hierarchical Command Objects*，CHI'96，pp. 260–267，Carnegie Mellon University，全文］；在账本下，“选择性地撤销第 i 条”＝折叠(去掉 tᵢ 的序列)，不需要命令自带选择性撤销的方法。
4. **性能顾虑被降为实现问题**。全量折叠的代价是 O(n)，这可以由快照缓存吸收；语义仍是折叠。Fran 论文把这条分工讲得最清楚：“we provide them with a formal denotational semantics … to allow precise, implementation-independent reasoning about events before they occur.”［Elliott & Hudak 1997，*Functional Reactive Animation*，ICFP 1997，Microsoft Research 与 Yale University，pp. 1–2 目视转写并二次核对，全文］

#### ④ 证据链

| 依据 | 来源 | 等级 |
|---|---|---|
| “状态＝事件序列”的直陈 | Fowler 2005，*Event Sourcing*，martinfowler.com/eaaDev/EventSourcing.html（实践者文章，作者自注 “This material is very much in draft form”；**不是学术来源**，仅作术语出处） | 全文 |
| 修复是对话的常设组织，自我修复优先 | Schegloff, Jefferson & Sacks 1977，Language 53(2):361–382 | 全文 |
| 中止须“仿佛未发生” | Myers 1990，TOIS 8(3):289–320，§6.1.1；Xerox 1981 Star 规格书 | 全文 |
| 命令是显式的运行时对象，撤销/重做/重放成组出现 | Myers 等 1997，IEEE TSE 23(6):347–365；Myers & Kosbie 1996，CHI'96 | 全文 |
| 增量与全量等价是正确性的定义 | Acar, Blelloch & Harper 2002，POPL 2002 | 全文 |
| 确定性（功能与时间两方面） | Halbwachs 等 1991，Proc. IEEE 79(9) | 全文 |
| 语义与实现分离，便于优化 | Elliott & Hudak 1997，ICFP 1997 | 全文 |
| 偏序版本的适用域 | McSherry 等 2013（CIDR）；Murray 等 2013（SOSP） | 全文 |

#### 边界（M1 不负责什么）

- 它不承诺“历史无限保留”：账本可以裁剪，裁剪点之后的状态由快照承载；这是存储策略，不是语义变化。
- 它不承诺“任何产品都把撤销暴露给用户”：是否暴露是产品决定；内核的义务是让修复**在不增加机制的前提下成为可能**。
- 它不处理多方写入。多人协作时账本需要多条流，那是偏序版本机制的触发条件，不在本设计内（第 6 章）。

---

### 3.2　M2 手势会话：进行中的轮

#### 定义

- **手势会话**：从“开始事件”到“停止/中止事件”之间的一段进行中的轮。会话期间，设备事件（移动、按键……）各自产生一个**临时轮**，进入**临时后缀** P = ⟨p₁, …, pₘ⟩，不入账本。
- 会话期间的可见状态 = fold(T[1..h] ++ P)；停止则把 P 作为一条命令追加进账本并清空；中止则丢弃 P。
- **轮的占有**：正在运行的会话先于其他候选接收事件；它接受的事件不再下传。
- **嵌套**：P 是一个栈。内层会话提交时把它的轮次并入外层后缀；内层中止只丢弃自己的轮次。

#### ① 缺它会断在哪：提交之前的修复，以及轮的单位

若每个设备事件都直接入账（“即拖即提交”），会出现两种断裂：

1. **修复被推迟到提交之后**。用户在“下定决心”之前看不到后果，只能提交后再撤销；这与“自我修复的机会优先”的次序相反（见 ②）。
2. **中止退化为多次撤销**。一次拖动的中止变成撤销 N 条已入账命令，中间帧全部污染历史，“重做”的语义随之混乱。Myers 的交互器模型正是为了避免这一点才把中止定义成恢复而非补偿：“All Interactors are able to restore the state if an abort event happens.”［Myers 1990，ACM TOIS 8(3):289–320，§6.1.1，Carnegie Mellon University，全文］

轮的单位问题来自“哪些设备事件构成一轮”。对话分析指出轮是有单位的：“Transitions (from one turn to a next) with no gap and no overlap are common.”［Sacks, Schegloff & Jefferson 1974，*A Simplest Systematics for the Organization of Turn-Taking for Conversation*，Language 50(4):696–735，摘要，UC Irvine/UCLA/UPenn，全文］**推断**：把这条搬到界面上，“设备事件”不是轮，**手势**才是轮——一次按下到松开是用户的一个行动单位。没有会话机制，内核就无从知道人的轮在哪里结束，N2（不重叠）在手势粒度上无法判定。

#### ② 从“UI 是什么”的演绎

对话的落地标准是：“The contributor and his or her partners mutually believe that the partners have understood what the contributor meant to a criterion sufficient for current purposes.”［Clark & Brennan 1991，*Grounding in Communication*，载 Resnick, Levine & Teasley (eds.) *Perspectives on Socially Shared Cognition*，APA，pp. 127–149，摘要与正文，Stanford University，全文］**推断**：对一个可能出错、又需要人来判断“够不够”的行动来说，最经济的做法是先让发起者看到后果再决定是否算数——临时后缀就是“先看后果”的机器侧实现；提交就是发起者宣布“这一轮算数”。

修复的组织规定了这次序：“self-initiated repairs yield self-correction, and opportunities for self-initiation come first.”［Schegloff, Jefferson & Sacks 1977，Language 53(2):361–382，§5.3］**推断**：可中止的手势＝“在轮完成之前给发起者的第一次自我修复机会”；撤销＝“轮完成之后的第二次机会”。两者是同一组织的两个时点，所以 M2 与 M1 共用同一个结构（后缀与账本），而不是两个机制。

Star 的回顾给出了同一个教训的历史版本：“A system has modes if user-actions differ in effects or availability in different situations. Tesler has argued that modes in interactive computer systems are undesirable because they restrict what functions are available at any given point and force users to keep track of what state the system is in in order to know what effect their actions will have.”［Johnson, Roberts, Verplank, Smith, Irby, Beard & Mackey 1989，*The Xerox “Star”: A Retrospective*，IEEE Computer 22(9)，非官方镜像全文；IEEE 原版未核］1981 年规格书里的 Move 需要显式的 Stop 才能中止（§3.1 ①）——**推断**：模式与会话的区别不在“有没有状态”，而在“状态是否可见、是否必然在停止事件处结束”。会话满足这两点：它的临时后缀通过投影可见（M3），它的结束由停止事件界定。

#### ③ 为什么是它，而不是……

| 候选 | 结论 | 理由 |
|---|---|---|
| 不用机制（每个设备事件即提交） | 拒绝 | 见 ① 的两种断裂 |
| 全局模式（命令把系统置于某状态，直到用户“退出”） | 拒绝 | 1981 规格书的 “Move is a mode” 是此路；1989 回顾承认 “it is not completely modeless” 并把 Move/Copy 的两参数列为残余模式（同上两处来源）。模式要求用户记住看不见的系统状态；会话的临时状态可见、且必然在停止事件处收口 |
| 每个手势一条线程（多线程对话） | 降为实现 | Myers：“Interactors also support multiple input devices operating at the same time and multithreaded dialogues.”（1990，摘要）；Coutaz：PAC 代理 “is intended to convey a thread of interaction”［Coutaz 1997，*PAC-ing the Architecture of Your User Interface*，DSV-IS'97，Springer，pp. 15–32，§3，Clips-IMAG Grenoble，全文］。线程提供的是并发，不是“临时/已提交”的区分；没有后缀纪律，两个线程同时提交就重现重叠 |
| 会话类型（类型化的交互协议） | 只借用记号，不作为运行时机制 | Honda, Kubo & Vasconcelos：“guaranteeing the compatibility of interaction patterns between processes in a well-typed program”［1998，*Language Primitives and Type Discipline for Structured Communication-Based Programming*，ESOP'98，LNCS 1381:122–138，Edinburgh/Lisbon/Chiba，全文］。它描述的是合法的轮次顺序（开始→(移动)*→停止｜中止），恰好是手势协议的形状；但内核不需要它来运行，律三和会话栈已经保证了顺序 |
| 把手势状态交给每个控件自己保存 | 拒绝 | 投影（M3）必须看到同一个状态才能“显示即投影”；状态散落在各控件里，临时后缀就不可见、不可中止、不可嵌套 |

**轮的占有从哪里来**：Myers 的优先级规则——“When an Interactor is running (between the start and stop events), it is usually given a higher priority than other Interactors. This means that it will be sent events before other Interactors. If it accepts the events, then they are not sent to lower priority Interactors. Therefore, for example, if the stop event for a running interactor is the same as the start event for another Interactor, the running one will get the event by default.”［Myers 1990，§6.8.3］**推断**：这正是对话分析对轮次组织的刻画——“locally managed, party-administered, interactionally controlled, and sensitive to recipient design”［Sacks 等 1974，摘要］。轮由局部（正在运行的会话）管理、由行动方（手势对象）持有、随互动而定，而不是由全局调度器按脚本分配。

#### ④ 证据链

| 依据 | 来源 | 等级 |
|---|---|---|
| 手势有开始/停止/中止三事件，中止恢复原状 | Myers 1990，TOIS 8(3):289–320，§6.1.1、§6.8.3 | 全文 |
| 交互器与外观无关，可附着于任意图形 | Myers 等 1990，*Comprehensive Support for Graphical, Highly-Interactive User Interfaces: The Garnet User Interface Development Environment*，IEEE Computer 23(11):71–85，Carnegie Mellon University：“They are entirely ‘‘look’’ independent; any graphics can be attached to a particular ‘‘feel’’” | 全文 |
| 图形对象不直接响应输入，交互器是独立对象 | Myers 等 1997，IEEE TSE 23(6):347–365（Amulet 参考手册 CMU-CS-95-166-R2）：“Amulet’s graphical objects do not directly respond to input events. Instead, you create invisible interactor objects and attach them to graphical objects to respond to input.” | 全文 |
| 轮次转换“无空隙无重叠”；轮次组织局部管理 | Sacks, Schegloff & Jefferson 1974，Language 50(4):696–735 | 全文 |
| 自我修复优先 | Schegloff, Jefferson & Sacks 1977，Language 53(2):361–382 | 全文 |
| 落地标准“对当前目的足够” | Clark & Brennan 1991，APA，pp. 127–149 | 全文 |
| 模式迫使用户记住系统状态；Star 的残余模式 | Johnson 等 1989，IEEE Computer 22(9)（非官方镜像）；Xerox 1981 规格书 | 全文（镜像，待核 IEEE 版） |
| 线程承载交互 | Coutaz 1997，DSV-IS'97，Springer，pp. 15–32 | 全文 |
| 类型化协议只保证轮次顺序的相容 | Honda, Kubo & Vasconcelos 1998，ESOP'98，LNCS 1381:122–138 | 全文 |

#### 边界（M2 不负责什么）

- 它不规定有多少种手势。Myers 的观察是 “The observation that makes Interactors feasible is that there are only a few distinct behaviors used in graphical user interfaces.”（1990，§1）——**推断**：手势形式因此是一个小而封闭的集合，而命令含义是开放集合；两者的分界正好落在 M1 的“命令是值”上：手势只负责产生临时轮，命令类型决定临时轮的含义。
- 它不规定键盘焦点、指针捕获等操作系统细节；这些是会话开始事件的来源，不是会话本身。

---

### 3.3　M3 投影结算：可见量是状态的函数，结算完才呈现

#### 定义

- **投影**：每个可见量 v 都是函数 v = fᵥ(S) 的取值，S = fold(已提交前缀 ++ 临时后缀)。显示里不允许存在“只存在于显示中”的可变量（律二）。
- **结算**：一轮结束时，对**此刻要呈现的**可见量按依赖序求值；本轮内每个量至多求值一次；全部求值完毕才呈现（律三）。
- **按需**：没有被呈现、也没有被呈现所依赖的量不求值。

#### ① 缺它会断在哪：共享状态不再属实，轮次互相穿插

若显示由各处代码“顺手更新”，就有了两份状态（真实状态与显示状态），而没有任何东西保证它们一致。两处一手材料给出这种断裂的两条通路：

- **漂移**。Sketchpad 把“改一处、处处可见”当作系统保证：“Any change in the definition of a symbol is at once seen wherever that symbol appears.”［Sutherland 1963，全文］这一保证只有在“每个出现处都是定义的函数”时才成立；若每个出现处是一份被单独修改的副本，它就不成立。实时编程文献把同类问题表述为“执行版本与最新版本”之间的不一致：“Another issue is that there may be semantic inconsistencies between an execution and the latest version of the program.”［Tanimoto 2013，*A Perspective on the Evolution of Live Programming*，LIVE 2013（与 ICSE 2013 同期），University of Washington，全文］（**类比**：那里说的是程序与其执行，这里说的是状态与其显示；共同点是两份本应一致的东西各自演化。）
- **穿插**。若一轮的各个后果陆续呈现，人会在一个感知量子内看到互相矛盾的画面，而人把它们并成一个知觉：“Two brief pulses of light within a cycle … still give a single percept.”［Card 等 1983，p. 32，全文］

两处断裂都落在 N1/N2 上：人据以行动的共享状态不再属实。

#### ② 从“UI 是什么”的演绎

定义 A 的前提是“both the computer and the user have access to the stream of symbols flowing back and forth”。机器对符号流的访问是对状态的读取；人的访问只能通过显示。若显示不是状态的函数，人访问到的就不是同一条流——“同流可见”（N1）断裂。又由 N2，机器的一轮要到“结算完成”才算结束：Esterel 把这一点称为反应的“概念上的瞬时性”：“The reaction is conceptually instantaneous, and a reaction is also called an instant.”［Berry 2002，*The Constructive Semantics of Pure Esterel*, Draft Version 3，Centre de Mathématiques Appliquées, Ecole des Mines de Paris 与 INRIA，§2.1，全文；Berry & Gonthier 1992 原文未开］“瞬时”不是指不花时间，而是指**在下一轮到来之前整体完成**；其中的先后不是时间上的先后，而是因果：“The ordering implicit in the then word is not that of time, since everything is conceptually instantaneous, but that of sequential causality.”（同上）——因果顺序就是结算的依赖序。

#### ③ 为什么是它，而不是……

| 候选 | 结论 | 理由 |
|---|---|---|
| 不用机制（各处代码顺手更新显示） | 拒绝 | 见 ① 的漂移与穿插 |
| 多路约束求解（Sketchpad 的松弛法、ThingLab） | 默认拒绝 | Sketchpad 需要它，是因为约束本身就定义了图形而系统事先不知道该解哪个变量；其松弛法是迭代逼近：“Choose a variable. Re-evaluate it to reduce the total error introduced by all constraints in the system. Choose another variable and repeat.”［Sutherland 1963，全文］。界面里的典型关系是“基础量由命令改变，导出量随之”，单向即可；Garnet：“most systems that have been designed for the development of user interfaces use one-way constraints because of their simplicity and efficiency.”［Myers 等 1990，IEEE Computer 23(11):71–85，全文］。触发条件见第 6 章：只有当某个导出量必须被用户直接拖动、而其逆变换不唯一时，才需要一个**声明出来的**取舍，而不是一个隐式求解器 |
| 急切的推送（改变后更新所有导出量） | 默认拒绝 | Adapton 对既有增量计算的批评：“A second major problem with prior IC approaches is that they are ill-suited to interactive computations, because they are inherently eager. When an input value is changed, all values derived from that input are updated. But in many interaction scenarios, users may not need such updates.”［Hammer, Khoo Yit Phang, Hicks & Foster 2014，*Adapton*，PLDI 2014，pp. 156–166，University of Maryland，全文］这与落地标准同构：反应只需 “to a criterion sufficient for current purposes”［Clark & Brennan 1991，全文］——只算当前目的所需的 |
| 增量/自调整计算 | 默认拒绝，按预算准入 | 需要保存执行轨迹并按时间戳重放：“The change propagation algorithm interprets a trace to determine the correct order in which to propagate changes…”［Acar, Blelloch & Harper 2002，POPL 2002，全文］。这是优化，不是语义；它只在预算（律四）被实测突破后才准入，并须满足等价检验（见 3.4） |
| 连续时间的 FRP（行为＝时间的函数） | 只借概念，不进内核 | Fran：“Values, called behaviors, that vary over continuous time are the chief values of interest.”［Elliott & Hudak 1997，ICFP 1997，p. 2，目视转写并二次核对，全文］。它的目标是动画；界面内核的轮次是离散事件。借来的只有一句：“行为在语义上是函数”，即投影是函数 |
| Datalog/不动点 | 不引用 | 一手正文未获（第 7 章） |

**为什么默认是“按需＋依赖序＋本轮记忆”**：它是最简单的能满足 N1、N2 的做法。按需对应落地标准（只算当前目的所需的）与 Garnet 的做法：“Garnet currently provides one-way constraints and uses lazy evaluation.”（1990，全文）；Push-Pull FRP 把按需的效果写成 “values are recomputed only when necessary, and reactions are nearly instantaneous.”［Elliott 2009，*Push-Pull Functional Reactive Programming*，Haskell Symposium 2009，LambdaPix，全文］。依赖序与“至多一次”取自构建系统的最小性定义：“a minimal build system must rebuild only out-of-date keys and at most once.”［Mokhov, Mitchell & Peyton Jones 2020，JFP 30:e11，全文］——一轮的结算就是一次“最小构建”：要呈现的量是目标键，命令之后的脏是变化，结果是一幅一致的帧。“至多一次”在这里不只是省时间：一个量被算两次，就可能被呈现两次不同的值，这又回到穿插。

#### ④ 证据链

| 依据 | 来源 | 等级 |
|---|---|---|
| 改一处、处处可见 | Sutherland 1963，MIT 博士论文（剑桥电子版） | 全文 |
| 两份本应一致的东西会各自演化 | Tanimoto 2013，LIVE 2013 | 全文（类比使用） |
| 感知量子 | Card 等 1983，p. 32；图 2.1，p. 26 | 全文 |
| 反应概念上瞬时；顺序是因果顺序 | Berry 2002，Ecole des Mines de Paris/INRIA，Draft Version 3，§2.1 | 全文 |
| 同步假设 | Halbwachs 等 1991，Proc. IEEE 79(9) | 全文 |
| 单向约束；惰性求值 | Myers 等 1990，IEEE Computer 23(11):71–85 | 全文 |
| 落地标准 | Clark & Brennan 1991 | 全文 |
| 急切的增量不适合交互 | Hammer 等 2014，PLDI 2014 | 全文 |
| 增量＝解释轨迹 | Acar 等 2002，POPL 2002 | 全文 |
| 行为是时间的函数 | Elliott & Hudak 1997，ICFP 1997 | 全文 |
| 只在必要时重算 | Elliott 2009，Haskell Symposium 2009 | 全文 |
| 最小构建：至多一次 | Mokhov 等 2020，JFP 30:e11 | 全文 |

#### 边界（M3 不负责什么）

- 它不规定投影长什么样（外观）；Myers 等的交互器“与外观无关”说明外观可换而行为不动。
- 它不承诺固定帧率；呈现只在轮次结束处发生，中间不呈现。
- 它不处理“长时间机器轮”的进度显示：进行中的任务本身是状态的一部分（入账为事件），进度是它的一个投影。

### 3.4　推论：按类型可见的动作词表（N3）

这不是第四个机制，而是 M1 与 M3 的读侧推论：命令若是**带类型的值**（M1），“对类型 τ 能做什么”就是一个投影（M3）：vocab(τ) = { c ∈ 命令注册表 : applies(c, τ) }。

- **① 缺它会断在哪**：若手势→命令的对应被写死在各控件里，“能做什么”既无法显示也无法检验；换一种对象就要改一套控制器。Myers 对 MVC 的诊断：“programmers have found that the code for the controller and view are often tightly interlinked; creating a new view usually requires creating a corresponding new controller.”［Myers 1990，§2，全文］——N3 断裂。
- **② 演绎**：定义 A 的“query”要求人能问“这是什么、我能对它做什么”；回答必须由“它是什么”决定。
- **③ 排他**：按控件手写处理器 → 不可推导（上引）；按类型查表 → 少量动词对开放类型集都成立。Xerox Star：“Star achieves simplicity without sacrificing functionality by having a small set of generic commands apply to all types of data” “Each type of data object interprets a generic command in a way that is appropriate for it.”［Johnson 等 1989，IEEE Computer 22(9)，非官方镜像全文］。CLIM：“Since the type of the object is known, CLIM knows which operations are appropriate to perform on it.”［*CLIM Release 2.0*，Symbolics 手册，全文］。Genera 的输出历史保存类型，使上下文相关的操作 “practically “for free.””［Symbolics，*Programming the User Interface*，全文］。它还使“换对象重放”可检验：重放前只需核对 applies(c, τ′)。Amulet：“repeat it on new objects.”［Myers & Kosbie 1996，CHI'96，全文］
- **④ 证据**：以上四处全文来源；以及 Sketchpad 的“显示抽象，才能对准它”：“displaying abstractions makes it possible for him to aim at them with the light pen and, for example, erase them.”［Sutherland 1963，全文］——1963 年的版本：把系统的规则本身显示出来，让人可以指着它操作。

---

### 3.5　约束机制的律：四条，不多

机制是数据结构与操作；律是使它们真正满足必要条件的约束。四条律各对应一处必要条件；没有第五条，因为第 2 章只演绎出五个必要条件，而它们已被三个机制和这四条律覆盖。

#### 律一　全序与入账

**陈述**：账本是全序序列；任何影响状态的非确定输入——时间读数、随机数、外部系统的返回、新生成的标识——必须作为**数据**随该轮入账。

- **缺它会断**：折叠若读到账本之外的东西（当前时钟、随机源、外部服务），它就不是函数：撤销再重做回不到同一状态，M1 的“精确性由构造给出”落空；重放也复现不了原轮。
- **演绎**：来自 N4 的精确性与 N1 的“同流”——凡是影响了共享状态的东西，都必须在那条双方可访问的流里。
- **排他**：三种常见替代都被拒绝。(a) 命令执行时才去读环境：非确定，且撤销后重做读到的可能已是另一个世界；(b) 只把外部事件写进日志而不当作状态输入：日志可看不可折叠；(c) 用墙钟作为顺序：同步语言的时钟 “is not necessarily bound to physical time”［Halbwachs 等 1991，全文］，顺序应由轮次给出；多个设备流的合并必须有固定偏向，Push-Pull FRP：“Temporal merging ensures a time-ordered result and has a left-bias in the case of simultaneity”［Elliott 2009，Haskell Symposium 2009，全文］——**推断**：设备事件即使时间戳相同，入账顺序也必须是确定的。
- **证据**：确定性＝“功能与时间两方面确定”［Halbwachs 等 1991］；“改变全部作为事件序列保存”［Fowler 2005，实践者文章，全文］；增量路径必须等于全量路径［Acar 等 2002，POPL 2002］。

#### 律二　显示即投影

**陈述**：显示中不存在“只存在于显示中”的可变状态；可见量全部是 fold(已提交前缀 ++ 临时后缀) 的函数。

- **缺它会断**：M3 的 ①（漂移、穿插）。
- **演绎**：N1 的“同流可见”：人只能通过显示访问状态，显示必须就是那条流。
- **排他**：缓存可以（它是函数值的缓存）；不可被重新赋值的“显示模型”不可以。
- **证据**：Fran 把呈现看作由模型渲染的子系统：“Model-based systems contain a presentation sub-system able to render any model that can be constructed within the system.”［Elliott & Hudak 1997，ICFP 1997，p. 2，目视转写并二次核对］；Sketchpad 的“改一处、处处可见”［Sutherland 1963］。

#### 律三　一轮一结算

**陈述**：取下一个事件之前，当前轮必须结算完成并呈现；呈现只发生在轮次结束处。

- **缺它会断**：穿插；两个轮次的画面进入同一个感知量子。
- **演绎**：N2 不重叠。同步语言的表述就是这条律：“In practice, the synchronous hypothesis amounts to assuming that the program is able to react to an external event, before any further event occurs.”［Halbwachs 等 1991，全文］人的那一侧是串行的刻意行动：“cannot do more than one deliberate thing at a time.”［Card 等 1986，Wiley 手册第 45 章，§4.2.3］
- **排他**：多线程并发结算（拒绝：重现重叠）；攒一批事件再处理（拒绝：制造空隙）；按设备的原始频率呈现（拒绝：短于感知量子没有意义——同一量子内的刺激并成一个知觉［Card 等 1983，p. 32］）。
- **证据**：同上；Esterel 的“概念瞬时”与因果顺序［Berry 2002］。

#### 律四　预算，以及唯一的验证义务

**陈述**：结算必须在“人的行动—感知回路”的量级内完成。内核**不硬编码**时间阈值；预算被实测突破，是准入任何优化的**唯一**许可证；被准入的优化必须通过等价检验。

- **量级的一手依据（都是区间，且测的是不同的量）**：
  - 行动到感知的回路：“sufficiently long (200~500 msec)”［Card 等 1986，§3.1，p. 45-6］；
  - 感知周期：100 [50–200] ms［Card 等 1983，图 2.1，p. 26，目视核对］；
  - 工作记忆（3 组块）的衰减：7 [5–34] s［同图］——超过这个量级没有可见的反应，对话线程就丢失（N5）；
  - 同步语言的粒度：“corresponds to its response time”［Halbwachs 等 1991］。
- **明确不用**：界面文献里流传的 0.1 s / 1 s / 10 s 三阈值（Miller 1968，AFIPS '68）与 Card/Robertson/Mackinlay 1991 的常数，本会话**未能打开原文**，因此不作为本设计的依据；它们的地位留给补开后再定。
- **演绎**：N5 不空隙；N2 的“之前”需要量级才有内容。
- **排他**：
  - 把阈值写成内核常量：拒绝——上列一手数值都是“典型值＋区间”，且感知周期、行动回路、记忆衰减测的不是同一个量，一个常数无法同时满足它们；
  - 总是启用优化：拒绝——增量计算要保存并解释轨迹［Acar 等 2002］，急切的更新会做用户不需要的功［Hammer 等 2014］；默认是“不优化”。
  - 永不优化：也拒绝——预算被实测突破时，N5 在那个环节断裂，此时优化成为必要。
- **唯一的验证义务**：被准入的优化，其输出必须等于参照路径（全量折叠＋按需结算）的输出——与增量计算文献对正确性的要求逐字对应：“the adapted output is the same as the output of a complete re-evaluation with the changed inputs.”［Acar, Blelloch & Harper 2002，POPL 2002，全文］构建系统给出了一个最便宜的合法优化作为例子：结果未变就不再向下传播——“When it executes a task and the result is unchanged from the previous build, it is unnecessary to execute the dependent tasks”［Mokhov 等 2020，JFP 30:e11，全文］。
- **推断**：这条等价检验是 UI 本质要求内核自带的**唯一**验证机制，因为 N1 要求“显示属实”，而对“显示属实”的检验只能是与参照路径比较。其它验证设施（测试、门禁、文档）属于工程治理，不由“UI 是什么”推出，不进入本内核。

---

## 第 4 章　机制之间的联系与收敛检验

### 4.1 一个公式

三个机制和四条律不是七条独立的决定，它们是同一个公式的七个成分：

> **显示 ＝ 结算( 折叠( 已提交前缀 ++ 临时后缀 ) )，且在预算之内完成**

| 成分 | 来自 | 回答的必要条件 |
|---|---|---|
| 已提交前缀 | M1 命令账本（＋律一：全序、非确定输入入账） | N4 可纠正 |
| `++ 临时后缀` | M2 手势会话 | N4（提交前的纠正）、N2（轮的单位） |
| 折叠 | M1 | N4 的精确性 |
| 结算 | M3 投影结算（＋律二：显示即投影；律三：一轮一结算） | N1 同流可见、N2 不重叠 |
| 在预算之内 | 律四 | N5 不空隙 |
| （读侧推论）对类型 τ 的动作词表 | 3.4：命令是带类型的值，词表是投影 | N3 可查询 |

### 4.2 机制之间如何咬合

- **M2 长在 M1 上**：临时后缀就是“账本的下一截”。会话的提交是把后缀追加进账本，中止是把它丢掉——会话没有自己的存储格式，它只是在账本边界上工作。**推断**：这就是为什么中止、撤销、重做、重放不需要四种机制：它们都是“边界在哪里”。
- **M3 读的是 M1＋M2 的合并状态**：S = fold(前缀 ++ 后缀)。手势进行中的画面和松手之后的画面走**同一条**结算路径；区别只在后缀是否还在。**推断**：这保证了“预览所见即提交所得”——如果预览与提交各走一条路，就会出现“拖的时候在这里、松手后跳到那里”，N1 在松手的一瞬间断裂。
- **M3 依赖 M1 的确定性**：只有折叠是确定的（律一），按需结算才不需要每轮重算所有东西；只有显示是投影（律二），“只算要呈现的”才不漏掉任何该变的地方。
- **律三约束 M2 与 M3 的交界**：会话的每个临时轮也是一轮——也要结算完才呈现。因此“拖动时的连续反馈”不是单独的机制，而是“每一轮都结算”这一条律在小轮上的表现。
- **律四约束所有机制的实现方式**：预算决定优化是否准入，而优化的参照系是公式本身（全量折叠＋按需结算）。
- **3.4 的词表是 M1 数据模型的可查询面**：命令是带类型的值，所以“能做什么”可以像“显示什么”一样算出来，并且可以显示出来（Star 的通用命令、Genera 的上下文相关操作）。

### 4.3 收敛检验：删掉任何一项，哪里断

| 删掉 | 断在哪 | 断裂的样子 |
|---|---|---|
| M1 命令账本 | N4 | 只能靠逐命令逆操作“恢复原样”；重放、回到历史中的任一格都无从谈起 |
| M2 手势会话 | N4（提交前）、N2（手势粒度） | 每个设备事件即提交；中止退化为多次撤销；内核不知道人的轮在哪里结束 |
| M3 投影结算 | N1、N2 | 两份状态各自漂移；中间态穿插进入同一个感知量子 |
| 律一 全序与入账 | N4 精确性、N1 | 撤销再重做回不到同一状态；重放不可复现 |
| 律二 显示即投影 | N1 | 显示里的隐藏状态可以在人不察觉时改变 |
| 律三 一轮一结算 | N2 | 两个轮次的画面并成一个错误的知觉 |
| 律四 预算 | N5 | 反应迟于人的行动—感知回路，人重发或离开；优化也失去准入标准 |
| 3.4 类型词表 | N3 | 能做什么既不可显示也不可检验 |

每一项都恰好对应第 2 章的一个必要条件；没有哪一项对应的是“别的系统有”。这就是“向本质收敛”的检验：**总数（3 个机制＋4 条律＋1 个推论＋1 条验证义务）等于必要条件的覆盖数，而不是功能清单的长度。**

### 4.4 与定义 A 逐词对照

Card 等的定义把界面说成对话用到的全部机制，并给出对话的三种行动能力。本内核的每个机制都能对应到定义里的一个词：

| 定义 A 的词 | 内核里的落点 |
|---|---|
| “both … have access to the stream” | 账本（流的可折叠记录）＋投影结算（人的访问通道）＋律二（访问到的就是那条流） |
| “interrupt” | M2：机器的进行中一轮也是会话，可以被中止（见 5.3 的长任务场景） |
| “query” | 3.4 的类型词表；投影按需求值（任何时刻都可以问状态） |
| “correct” | M1 的游标移动（撤销/重做/重放）＋M2 的中止 |
| “purpose is the accomplishment of some task” | 律四的预算与按需结算：只做当前目的所需的功［Clark & Brennan 1991；Hammer 等 2014］ |
| 一方是“一次只做一件刻意的事”的处理器 | 律三；会话的轮占有 |

---

## 第 5 章　UI 怎么做：用被接纳的机制回答

### 5.1 总答

**做 UI，就是让一场“能被打断、被查询、被纠正”的对话得以成立，并且只为它配备使对话成立的机制。** 具体为五步：

1. **把领域建成一本可折叠的命令账本**（M1＋律一）：每一条会改变状态的东西——包括时间读数、外部返回——都是账本里的一个带类型的值；状态由折叠给出。
2. **让每一个进行中的轮成为会话**（M2）：人的手势、机器的长任务都一样——中间结果是不入账的临时后缀，提交才追加，中止就丢弃；正在进行的会话持有轮。
3. **让一切可见的东西成为投影**（M3＋律二＋律三）：可见量全是状态的函数，按依赖序、每轮至多算一次，结算完才呈现，一轮只呈现一帧。
4. **让“能做什么”成为可算的词表**（3.4）：命令按类型注册，对一个所见对象能做什么由它的类型算出并可显示。
5. **默认不优化，只在预算被实测突破时准入优化，并要求它与参照路径等价**（律四）。

### 5.2 最小形式规格（语义层，不涉及实现语言）

```
类型
  Cmd     = { name : 命令名, target : 对象, args : 参数, inputs : 非确定输入 }   // 带类型的值
  Ledger  = List[Cmd]，游标 h ≤ length
  Session = { owner : 发起方, turns : List[Cmd] }；会话栈 S₁ … Sₖ（S₁ 最外层）
  State   = fold(Cmd) 的累积；Frame = 一组命名可见量的取值

不变量（律一）  账本是全序；fold 只读 Cmd，不读环境
不变量（律二）  Frame 中每个值 v = fᵥ(state())
不变量（律三）  取下一事件前 state() 已结算并已呈现；一轮一帧
不变量（律四）  结算耗时在预算内；优化仅在预算被实测突破后准入，且须与参照路径等价

状态
  state()  = fold( ledger[1..h] ++ turns(S₁) ++ … ++ turns(Sₖ) )        // 临时后缀按会话由外到内的顺序接在账本之后

账本操作（M1）
  append(c)      截去 h 之后的尾部，追加 c，h ← h+1                       // 新命令使“重做尾部”作废
  undo()/redo()   h ← h−1 / h ← h+1
  repeat(i, t′)  若 applies(name(cᵢ), type(t′)) 则 append(cᵢ 换目标为 t′，inputs 重新入账)
  vocab(τ)       { c ∈ 注册表 : applies(c, τ) }                            // 3.4，本身是一个投影

会话操作（M2）
  open(s)        压栈；此后事件先交给栈顶会话
  push(s, c)     c 追加到 s.turns（产生一个临时轮，同样要结算、呈现）
  commit(s)       弹栈；若栈非空，s.turns 并入新的栈顶会话，否则逐条 append
  abort(s)       弹栈；丢弃 s.turns

事件循环（律三）
  loop：e ← 取一个事件；交给栈顶会话（若无会话，则按命中对象的类型查词表，解释为命令并 append）；
        结算需要呈现的量（依赖序，本轮每量至多一次）；呈现一帧。
```

这份规格里没有线程、没有求解器、没有增量缓存、没有多方流。它们都可能在实现里出现，但那意味着第 6 章的某个触发条件已经发生。

### 5.3 六个场景，不引入新机制

| 场景 | 在规格里怎么走 | 不需要什么 |
|---|---|---|
| 拖动一个对象 | 按下 open；每次移动 push 一个临时移动命令 → state() 含它 → 结算 → 呈现；松开 commit；Esc 则 abort。拖动中与松手后走同一条结算路径，所以预览所见即提交所得 | 不需要专门的“预览模式”，也不需要每条命令的逆操作 |
| 撤销、重做 | 移动 h；状态由定义给出，不是逆变换的结果 | 不需要撤销栈，不需要 memento |
| 换一个对象重做同一操作 | repeat：查 applies 后追加旧命令的副本 | 不需要命令自带“可重复”的方法 |
| 机器的长任务（搜索、导入、渲染） | 这是一个**机器会话**：open；进度是会话状态的一个投影；完成事件到来则 commit，结果作为数据入账（律一）；用户“停止”即 abort，回到上一个已提交状态——这就是定义 A 的“interrupt” | 不需要专门的取消协议，也不需要可变的后台状态 |
| 外部结果异步到达 | 结果进入事件队列，在轮次边界被处理，并作为机器发起的命令入账 | 不需要回调直接改状态（那会破坏律一、律三） |
| 规则与校验 | 不变量的违反情况是一个投影（fold 的函数），可以显示出来；而“此命令对此对象是否适用”由 applies 决定 | 不需要约束求解器（见第 6 章的触发条件） |

### 5.4 给实现者的检查单（每条都能用测试回答）

1. 删掉所有只存在于显示里的可变状态，画面是否不变？（律二）
2. 在一个新进程里折叠记录下来的账本，得到的状态与画面是否逐字节相同？（律一、M1）
3. 手势进行中按中止键，状态是否与开始前逐字节相同？（M2）
4. 撤销—重做—撤销是否幂等？新命令之后重做尾部是否作废？（M1）
5. 两个带相同时间戳的事件，入账顺序是否固定？（律一）
6. 一轮之中是否恰好呈现一帧，且这帧是结算之后的？（律三、M3）
7. 对每一种显示出来的类型，词表是否算得出来、显示得出来？（3.4）
8. 实测结算耗时是否在预算内？若不在，先测量再决定优化，而不是先优化。（律四）
9. 每一条被准入的优化，是否通过了与参照路径（全量折叠＋按需结算）的等价检验？（律四）
10. 想加一个新机制时，它对应 4.1 公式里的哪个成分、第 2 章的哪个必要条件？指不出来就不加。（四条关卡）

---

## 第 6 章　默认拒绝的候选，以及它们重新准入的条件

四条关卡的第一条是默认拒绝。本章把调查中考察过、但**没有**通过关卡的全部候选列出来，每条给出拒绝理由和“什么情况下它会变成必要”。没有触发条件出现的候选，不进入内核；触发条件出现时，它必须带上自己的等价检验才能进入。

| 候选 | 它是什么（来源） | 为什么默认拒绝 | 重新准入的触发条件 | 准入时须满足 |
|---|---|---|---|---|
| 增量 / 自调整计算 | 保存执行轨迹，变化后按时间戳重放受影响的部分［Acar, Blelloch & Harper 2002，POPL 2002，CMU，全文］ | 它是优化，不改变语义；语义已由“折叠＋按需结算”给出 | 律四：结算被**实测**证实在预算之外 | 与参照路径逐值等价（同文对正确性的定义） |
| 按需的增量计算（demand-driven IC） | 只重算观察者需要的部分［Hammer, Khoo Yit Phang, Hicks & Foster 2014，PLDI 2014，全文］ | 同上；它的动机（急切更新做无用功）在“按需结算”下已被更简单的办法解决 | 同上；或投影图大到“按需”本身成为瓶颈 | 同上 |
| 构建系统的提前截断 | 结果未变则不再向下传播［Mokhov, Mitchell & Peyton Jones 2020，JFP 30:e11，全文］ | 是最便宜的优化，但仍不是语义 | 同上 | 同上 |
| 多路约束求解 | 松弛法迭代逼近；解的选择需要理论［Sutherland 1963；Borning 2026，*Constraints and Constraint Solvers in ThingLab*，作者主页草稿，University of Washington，全文；ThingLab 1981 原文未开］ | 界面的典型关系是“基础量由命令改变，导出量随之”，单向即可［Myers 等 1990］；求解器会把“选哪个解”藏起来，违背 N3 | 某个导出量必须被用户直接操纵，且其逆变换不唯一 | 必须把“选哪个解”声明为可见的偏好，而不是隐式求解 |
| 偏序版本 / 点戳 / 差分计算 | 版本按偏序而非全序推进［McSherry, Murray, Isaacs & Isard 2013，CIDR 2013，Microsoft Research Silicon Valley，全文；Murray 等 2013，SOSP 2013，pp. 439–455，全文］ | 单方对话的历史是全序的 | 多方写入（协作）；或需要对历史**重排**的选择性撤销 | 账本的全序不变量须被显式替换，而非默默放宽 |
| 连续时间的 FRP | 行为是连续时间的函数［Elliott & Hudak 1997；Elliott 2009，全文］ | 界面内核的轮次是离散事件；连续时间是动画与媒体的需要 | 产品需要连续动画或连续媒体 | 行为须是状态的函数（律二），采样只在结算处发生 |
| 类型化会话（session types） | 保证交互模式的相容［Honda, Kubo & Vasconcelos 1998，ESOP'98，LNCS 1381:122–138，全文］ | 它是记号，不是运行时机制 | 仅在需要静态检查手势协议时借用 | 无运行时成分 |
| 多线程 / 多线程对话 | 交互器支持多设备同时工作与多线程对话［Myers 1990］；PAC 代理承载交互线程［Coutaz 1997］ | 线程提供并发，不提供“临时/已提交”的区分；并发提交会重现重叠 | 只有设备驱动与渲染需要线程时，作为实现 | 提交只能经账本的单入口（律三） |
| 多代理融合（如 PAC 的“胶合”代理） | 把跨多个代理的分散动作合成一个命令［Coutaz 1997，§4.2］ | 属于多模态产品的需要，不属于 UI 的本质 | 产品有多个模态需要融合 | 融合结果作为命令入账（M1） |
| 事件溯源的全套基础设施（快照、投影订阅、事件升级） | 实践者对“状态＝事件序列”的工程配套［Fowler 2005］ | 只有“改变作为事件序列保存”这一句进入了内核；其余是运维 | 存储与分发成为工程问题时 | 快照只能作为折叠的缓存 |
| 把时间阈值写成内核常量 | 见律四 | 一手数值都是“典型值＋区间”，测的也不是同一个量［Card 等 1983，图 2.1］ | 无 | — |
| 治理设施（门禁、法规条目、决策记录） | 工程实践 | 不由“UI 是什么”推出 | 工程需要 | 不计入内核的收敛计数 |
| Datalog、时态数据库（TQuel）、CSP、Hoare 1985 | 见第 7 章未获清单 | 一手正文未获，不能作为依据；在已读文献中也没有找到对应的断裂点 | 无 | — |

**没有被拒绝、但被缩小的东西**：

- Sketchpad 的“约束画在图上”：本设计把它缩小为“不变量的违反情况是一个可显示的投影”，因为求解器的必要性没有通过关卡（见上）。
- Amulet 的命令对象层次（低层命令调用高层命令）：本设计只吸收“命令是显式的值”，层次属于应用的组合方式，不是内核机制。
- PAC 的三面划分（呈现／抽象／控制）：它与本设计同构——抽象≈账本与折叠，呈现≈投影，控制≈会话与结算；但它是架构风格，不是内核机制。Coutaz 对控制面的描述——“Controls serve as the glue mechanism to express coordination as well as data model transformations between the abstract and concrete perspectives.”［Coutaz 1997，§4.2，全文］——正是 M2、M3 所处的位置。

---

## 第 7 章　证据台账

### 7.1 纪律声明

1. **工具**：本会话的网页检索/抓取工具全程限流（返回 “Web tool limit reached (15 calls for this message)”），所有 `[全文]` 均由分析者或其四个调查代理用 `curl` 直接取回原始文件，在本地用 `pdftotext`/`ps2pdf`（个别用 OCR）提取文本层后阅读。**裁定**：只要读到的是原始出版物（出版社、作者、作者机构或官方存档托管的文件）的文本，就计为“已打开一手来源”；取回工具不作为“一手”的判据。这一点与“用网页抓取工具打开”的字面做法不同，如实记录。
2. **未使用任何凭据，未访问任何需要登录的站点，未克隆或修改任何仓库。** 本轮调查没有接触委托方的项目仓库；第 8 章的对照只使用上一轮分析已核实的结论。
3. **引文核对**：正文中的逐字引文，由分析者本人对下列文本重新做过命中核对（去掉连字符与空白差异后逐词匹配）：Sacks 等 1974、Schegloff 等 1977、Clark & Brennan 1991、Kay & Goldberg 1977、Engelbart 1962、Lustre、Esterel（Berry 2002）、Push-Pull FRP、AFP、Adapton、Tanimoto 2013、Build Systems、Fran 教程、Honda 等 1998、Fowler、Garnet、Amulet（手册与 CHI'96）、Sketchpad、Genera/CLIM、Star 规格书与回顾、Myers 1990、Coutaz 1997、Card 等 1983（文本层）与图 2.1（目视）。Fran 1997 的 PDF 文本层乱码，其第 1–2 页由分析者渲染后目视核对；另有三处扫描页由分析者目视核对：Kay & Goldberg 的 p. 31、Clark & Brennan 的 pp. 128–129、Card 等的图 2.1。
4. **等级**：只有 `[全文]` 被当作设计依据。`[落地页]`/`[元数据]`/`[二手]` 一律不支撑结论，统一列入 7.3。
5. **推断**：正文中的综合、类比与设计选择均标“推断”；其中最重要的两处——把界面定义为对话并向内核演绎、把机器的“粒度”与人的“体验量子”对接——是对一手陈述的分析者综合，不是任何文献的原话。

### 7.2 被引用的一手来源（全部为 `[全文]`）

| # | 来源 | 书目 | 打开方式 / 备注 |
|---|---|---|---|
| 1 | Card, Moran & Newell 1983 | *The Psychology of Human-Computer Interaction*，Lawrence Erlbaum Associates；Xerox PARC 与 Carnegie-Mellon University | 出版社预览 PDF 的文本层，覆盖到 p. 32；图 2.1（p. 26）目视核对 |
| 2 | Card, Moran & Newell 1986 | *The Model Human Processor, An Engineering Model of Human Performance*，载 *Handbook of Perception and Human Performance* Vol. 1，Wiley，第 45 章 | 第三方课程页托管的扫描件，OCR 后目视核对 p. 45-6、p. 45-10；是 1983 模型的重述 |
| 3 | Cowan 2001 | *The magical number 4 in short-term memory*，Behavioral and Brain Sciences 24(1):87–114，University of Missouri | 出版社 PDF |
| 4 | Norman 1999 | *Affordance, Conventions, and Design*，interactions 6(3):38–43 | 作者个人站全文（ACM 版未开） |
| 5 | Zheng & Meister 2025 | *The unbearable slowness of being: Why do we live at 10 bits/s?*，Neuron 113(2):192–204，Caltech | arXiv v2 与 PMC 全文；综述性论证 |
| 6 | Sutherland 1963 | *Sketchpad: A Man-Machine Graphical Communication System*，MIT 博士论文 | 剑桥大学计算机实验室电子版 UCAM-CL-574（2003，作者校读） |
| 7 | Engelbart 1962 | *Augmenting Human Intellect: A Conceptual Framework*，SRI Summary Report | 第三方转录本＋官方页面片段；报告编号两处记载不一致（AFOSR-3223 与 AFOSR-3233），未解决 |
| 8 | Kay & Goldberg 1977 | *Personal Dynamic Media*，IEEE *Computer*，pp. 31–41，Xerox PARC | VPRI 存档作者稿 |
| 9 | Sacks, Schegloff & Jefferson 1974 | *A Simplest Systematics for the Organization of Turn-Taking for Conversation*，Language 50(4):696–735 | ISCA 存档 PDF |
| 10 | Schegloff, Jefferson & Sacks 1977 | *The Preference for Self-Correction in the Organization of Repair in Conversation*，Language 53(2):361–382 | ISCA 存档 PDF |
| 11 | Clark & Brennan 1991 | *Grounding in Communication*，载 Resnick, Levine & Teasley (eds.) *Perspectives on Socially Shared Cognition*，APA，pp. 127–149 | Stanford 作者存档 PDF |
| 12 | Halbwachs, Caspi, Raymond & Pilaud 1991 | *Lustre*，Proceedings of the IEEE 79(9):1305–1320；IMAG/LGI-2 Grenoble 与 VERILOG | 作者版 PS（Verimag） |
| 13 | Berry 2002 | *The Constructive Semantics of Pure Esterel*, Draft Version 3，Centre de Mathématiques Appliquées, Ecole des Mines de Paris 与 INRIA | 作者书稿；1992 年 Berry & Gonthier 原文未开 |
| 14 | Elliott & Hudak 1997 | *Functional Reactive Animation*，ICFP 1997，Microsoft Research 与 Yale University | 文本层乱码，渲染页面目视转写；第 1–2 页二次核对 |
| 15 | Elliott 2009 | *Push-Pull Functional Reactive Programming*，Haskell Symposium 2009，LambdaPix | conal.net 作者稿 |
| 16 | Tanimoto 2013 | *A Perspective on the Evolution of Live Programming*，LIVE 2013，University of Washington | 作者站 PDF |
| 17 | Acar, Blelloch & Harper 2002 | POPL 2002，pp. 247–259，Carnegie Mellon University | 作者 PDF |
| 18 | Hammer, Khoo Yit Phang, Hicks & Foster 2014 | *Adapton*，PLDI 2014，pp. 156–166，University of Maryland | 作者/项目页 PDF |
| 19 | McSherry, Murray, Isaacs & Isard 2013 | *Differential Dataflow*，CIDR 2013，Microsoft Research Silicon Valley | 会议官方论文集站 |
| 20 | Murray, McSherry, Isaacs, Isard, Barham & Abadi 2013 | *Naiad*，SOSP 2013，pp. 439–455，Microsoft Research | 机构托管 PDF |
| 21 | Mokhov, Mitchell & Peyton Jones 2020 | *Build Systems à la carte*，JFP 30:e11 | 出版社 PDF |
| 22 | Fowler 2005 | *Event Sourcing*，martinfowler.com | **实践者文章**，作者自注草稿；仅作术语出处 |
| 23 | Honda, Kubo & Vasconcelos 1998 | ESOP'98，LNCS 1381:122–138 | 作者页 PDF |
| 24 | Myers 1990 | *A New Model for Handling Input*，ACM TOIS 8(3):289–320，Carnegie Mellon University | 作者站 PDF |
| 25 | Myers 等 1990 | *…The Garnet User Interface Development Environment*，IEEE Computer 23(11):71–85 | 作者版 PS |
| 26 | Myers 等 1997 | *Amulet*，IEEE TSE 23(6):347–365；参考手册 CMU-CS-95-166-R2 | 作者站文件 |
| 27 | Myers & Kosbie 1996 | *Reusable Hierarchical Command Objects*，CHI'96，pp. 260–267 | 作者站 PS |
| 28 | Johnson, Roberts, Verplank, Smith, Irby, Beard & Mackey 1989 | *The Xerox “Star”: A Retrospective*，IEEE Computer 22(9) | **非官方镜像**；IEEE 版未核 |
| 29 | Xerox 1981 | *STAR Release 1 Product Software Functional Specification* 596P81779 v5.3 | bitsavers 官方规格书扫描件 |
| 30 | Symbolics | *Programming the User Interface*（Genera 8.x）；1986 年 Vol. A；*CLIM Release 2.0* | bitsavers 官方文档扫描件（OCR 文本层） |
| 31 | Coutaz 1997 | *PAC-ing the Architecture of Your User Interface*，DSV-IS'97，Springer，pp. 15–32，Clips-IMAG Grenoble | 作者实验室 PDF |
| 32 | Borning 2026 | *Constraints and Constraint Solvers in ThingLab*，2026-11-12 草稿，University of Washington | 作者主页；非正式稿，附录由工具生成（作者在文中说明） |

另已到手但未作设计依据：Miller 1956（York 大学第三方转录本）；Cowan 2001 仅作容量上限佐证。

### 7.3 未获清单（不支撑任何结论）

| 类别 | 文献 | 实际状态 |
|---|---|---|
| 认知与人的常量 | Hutchins, Hollan & Norman 1985（*Direct Manipulation Interfaces*，HCI 1(4)）——两道鸿沟的原句 | 仅元数据（出版社 403） |
| | Shneiderman 1983/1982——直接操纵的定义句 | 仅元数据 |
| | Norman 1988（*The Psychology of Everyday Things*） | 仅作者站书目 |
| | Hollan, Hutchins & Kirsh 2000（分布式认知）；Kirsh & Maglio 1994；Kirsh 2010；Zhang 1997；Larkin & Simon 1987 | 仅注册表摘要 |
| | **Miller 1968（AFIPS '68）的 0.1/1/10 s；Card, Robertson & Mackinlay 1991（CHI '91）的常数** | 仅元数据；前者登记标题为 *Response time in man-computer conversational transactions* |
| | Guiard 1987；Beaudouin-Lafon 2000；Morales Díaz 2022（MexIHC '22，单作者） | 仅摘要或元数据 |
| 前史 | Pygmalion（Smith 1975）；ThingLab 1981（TOPLAS 3(4)）；Fabrik 1988；Reenskaug 1979；Boxer | 无一手正文 |
| 架构史 | Seeheim（1985）；Arch（1992）；Dix 1991；**Myers 1995（实为 TOCHI 2(1):64–103，技术报告连接超时）**；Buxton 1990；Cassowary 2001；Peyton Jones 等 2003 | 仅元数据 |
| 语言行动 | Austin 1962；Searle 1969/1975；**Winograd & Flores 1986**；Pask 1976；Laurel 1991；Suchman 1987 | 仅落地页或元数据（书未开） |
| 机器侧 | Berry & Gonthier 1992 原文；Datalog 综述；TQuel；Hoare 1985；Honda 1993；Abowd & Dix 1992 | 仅元数据 |
| 版本核对 | Star 回顾的 IEEE 版；Card 等 1983 的 p. 33 以后与 GOMS 原章 | 未开 |

### 7.4 纠错台账（出发时的预期被一手来源纠正之处）

1. **Myers 1995 的 venue**：预期为 TOCS 14(2)；作者本人主页列为 ACM Transactions on Computer-Human Interaction 2(1)，March 1995，pp. 64–103。
2. **PAC 1997 的作者**：线索给出一串合著者；PDF 只有一位作者（Coutaz）。
3. **Card, Robertson & Mackinlay 1991**：不是 UIST，是 CHI '91。
4. **Morales Díaz 2022**：单作者，MexIHC '22，不是 CHI。
5. **Adapton 与 Naiad 的作者名单**：以作者主页、项目页与 Crossref 为准，与出发时的名单不同。
6. **Sketchpad 不用 “propagation” 一词**：自有术语是 relaxation 与 one pass method。
7. **Sketchpad 已有单向约束**，并附发散警告；不是后世高阶约束系统的发明。
8. **Star“无模式”须限定**：1981 规格书写 “Move is a mode.”，1989 回顾写模式被避免但“not completely modeless”。
9. **Garnet 输入模型论文的题目**是 *A New Model for Handling Input*（TOIS 1990），不在 CHI 1990；此前未拿到，本轮已开。
10. **“Composing Reactive Animations” 不是会议论文**，是 conal.net 上的教程。
11. **Card 等 1983 的可读范围**只有到 p. 32 的出版社预览；网络上的“1983 版”扫描件实为 1986 年手册重述章。
12. **Fran 1997 的 PDF 文本层乱码**，引文来自目视转写；调查代理第一遍有一句转写错误，复核时已改正，分析者又核对了第 1–2 页。
13. **Engelbart 1962 的报告编号**在官方页面与转录本之间不一致，未解决。
14. **Miller 1956 的 “7”** 不是常量：Cowan 2001 把纯容量收紧到约 4 个组块；Card 等的数值都是“典型值＋区间”——因此本设计拒绝把任何这类数字写成内核常量。
15. **Clark & Brennan 的一句**：调查代理的转写作 “In communication, the common ground cannot …”；分析者目视核对扫描页第 128 页后，原文没有 “the”，正文已改正。这是引文自动比对（85 条英文引文）之后人工复核时发现的。

---

## 第 8 章　事后对照：与现有内核（Acta，v0.14.1）的关系

**本章不参与推导。** 它在全部推导完成之后写成，只使用上一轮仓库分析中已核实的结论（头注释与代码），目的是回答一个自然的问题：从零推出的内核与现有内核差多少。凡本章标“待核”的地方，都是上一轮分析没有覆盖、本轮又没有重读代码的。

### 8.1 对照表

| 从零推导 | 现有内核 | 判断 |
|---|---|---|
| M1 命令账本（折叠＋游标） | L2 ACTA：“state ≡ fold(prefix[1..cursor])；undo/redo 是游标移动；undo 后的新行为截断未确认尾部” | **相同**。独立推出的内核与现有内核在核心上重合，这是对 L2 的独立佐证 |
| 律一、律三 | L1 TICK：一个因果序，`wall_ms` 仅用于显示 | **一致**。待核：非确定输入（外部返回、生成标识）是否全部作为条目数据入账 |
| M2 手势会话 | L3 BEHAVIOR（逐帧采样、不写条目，commit 才入史）；L7 PROTOCOL（open → complete/cancel）；L6 的行为机器 | **同一机制的三处实现**：三者都是“进行中的轮、临时、提交才入账”。本设计把它们看成一件事（会话栈）。待核：行为机器的转换条目是否属于临时后缀；若是已提交历史，则撤销会连带撤销交互器状态 |
| M3 投影结算＋律二 | L5 PRESENT：有类型的呈现树；“所有通道序列化同一份规范字节” | **一致**（同一份字节＝同流可见）。待核：结算是否按依赖序、每量至多一次；呈现是否严格发生在结算之后、每轮一帧 |
| —（M3 的缓存） | L4 TRACE：每帧 `acta_frame_end` 都提交一条 `present.frame` 条目；光栅通道渲染“账本中最后一条 present.frame” | **缓存必要，入史默认不过第一关**。保留“人看到的那一帧”是必要的：命中测试与各通道一致必须针对已呈现的帧，不能针对重算的帧。但把**每一帧**写进账本当历史，按律二是导出数据的入史，只有在“帧读数是后续状态的输入”或“呈现代码版本会变、重放不可复现”时才必要。初步核查：内核按条目种类分派的位置只见 `protocol.complete`/`protocol.cancel` 与 `acta.compact`，未见状态折叠读取 `present.frame`（仅凭 grep，未逐行复核） |
| 3.4 类型词表 | L6 ACT：“输入编译成针对命名对象的有类型命令” | **一致于命令侧**。待核：对一个类型“能做什么”是否作为可查询、可显示的投影存在 |
| 律四 预算 | L8 CONSTANTS：`{70, 100, 70, 7000, 4, 10}` 带出处；`acta_budget_decide` 的四档阶梯 | **部分一致，部分相左**。相一致：都把预算当作决定取舍的量。相左：(1) 一手数值是“典型值＋区间”（70 [25–170]、100 [50–200]、70 [30–100] ms），单一常数丢掉了区间；(2) 阶梯的倍率（≤2×、≤4×）在已读文献中没有一手依据，应标注为设计选择；(3) 10 bits/s 是吞吐量，与响应时间不是同一个量 |
| 律四的等价检验 | 金标与模糊测试不变量 | **一致**：参照路径就是折叠；建议把“任何优化路径＝参照路径”写成显式的测试义务 |

### 8.2 差额小结

- **推出而来的**：一个核心（账本＋折叠＋游标）、一条全序律、一条一轮一结算律、有类型的呈现树。这些现有内核都有。
- **本设计会做的四件事**：
  1. 把 L3、L7 与行为机器统一为一个“会话栈”机制（减少两处并列概念）；
  2. 把“显示＝结算后的投影”从隐含做法提升为律，并要求每量至多一次、每轮一帧；
  3. 对 L4 做一次审计，若帧读数不是状态输入，则把它降为缓存/日志，不进入账本（初步 grep 结果见 8.1，仍需逐行复核）；
  4. 把 L8 的常数改为“带区间的配置”，把阶梯倍率标注为设计选择。
- **本设计不会动的**：治理设施（门禁、法规条目、决策记录）不属于“UI 是什么”的推导范围，去留由工程需要决定；它们不计入内核的收敛计数。
