> **Status**: Speculation v3 — **the functional redesign, superseding [v2](2027-01-02-documentation-system-v2-from-zero.md)** (v2's own §1 asked "what is a document"; the owner ruled the question accepts everything and discriminates nothing — the verdict record is [`research/2027-01-02-documentation-verdict-functional.md`](../../research/2027-01-02-documentation-verdict-functional.md), where every factual anchor of the critique was verified). Not yet ruled on; nothing below is implemented except the two confirmed-defect fixes noted in §6 leg 0. / 方案 v3（功能之问），取代 v2；未裁决；除 §6 腿 0 的两处已确认缺陷修复外，全部未实施。

# Planex 文档体系第三版（PDS v3）：功能之问

## 0. 换掉的问题

**不再问「文档是什么」，改问「文档为谁承担哪一项职能」。** 区别不在措辞，在判别力：本体之问接纳一切（Buckland 的证据定义能推出任何机制），功能之问把机制挂在**真实存在的读者**和**有人付钱的做法**上——权重一算，机制集是**可计算的**：

| 职能 | 读者 | 顶尖做法 | Planex 权重 |
|---|---|---|---|
| ① 让人第一次就成功 | 陌生人 | React/Stripe 教程 | **0**（Stage 0 未满足，无外部使用者） |
| ② 契约/规格 | 实现者与依赖者 | SQLite：需求即文档摘录，TH3 对齐之 | **小而真实**（读者=所有者自己；`world.h` 已是规格本体） |
| ③ 留下「为什么」 | 六个月后改它的人 | Linux commit message；Rust RFC | **已超配**（135 份 ADR；新投入=0；研究记录是交付物，见裁决记录 §3 的限定） |
| ④ 正确性的证据 | 怀疑的审计者 | SQLite TH3；seL4；TigerBeetle | **已超配**（315 法则+故障+变异；缺的只是访问：一页 REPRODUCE.md） |
| ⑤ 招募/约束贡献者 | 潜在贡献者 | MAINTAINERS、CONTRIBUTING | **0**（单维护者） |
| ⑥ 让人敢押注 | 决策者 | 安全模型、限制清单 | **0**（无外部押注者；limitations.md 已在） |

## 1. 三条规律（设计法，出处见裁决记录）

1. **文档是给别人用的**——重心压在自我审计是无读者的症状。
2. **防腐靠同位、生成、删除，不靠盖章**——rustdoc doctest 与代码同 diff；MDN 手写表格转 JSON 后生成；Go 刻意少。没有人用「季度重读+移动 reviewed 戳」。
3. **没有逐条担保账本**——warrant 只有两个归宿：机械化成 ID（SQLite），或关口一次性人签（KEP 由 SIG leads）。Planex 没有第二个人——这就是 M1 无法机械化的根因。

## 2. 计算出的机制集：3 个机制 + 1 条规则

对权重非零的每一格计算：

- **② 契约（小而真实）→ 机制 A：`world.h` 成为唯一规格源**（SQLite 路线的反转——规格散文已经在头文件注释里：定律分组、OOM 纪律、借用契约、L1–L8 标记）。做法：生成器从 `world.h` 抽取公共声明+分组注释生成 `reference/api.md`；freshness 的计数配对保留为断言。**api.md 从手写复述变成投影**（律二：派生的事实不手写第二遍）。SQLite 的内容寻址 ID（需求编号=文本 MD5）登为未来可选项，不入本集。
- **④ 访问（一页可达）→ 机制 B：`REPRODUCE.md`**——一页纸告诉审计者每个数字怎么复现（构建、电池、故障、变异、覆盖、金样、三个读回旅程），CI 在干净环境逐块执行一遍。它是 Briet「对证据的访问」唯一存留的角色：命名一个交付物，不选任何机制。
- **防腐横切（对已存在的文档）→ 机制 C：可执行示例**——`make check-doc-examples`：抽取文档中的 ```c 围栏，干净临时目录编译运行比对（C 版 rustdoc doctest；Go："Having executable documentation for a package guarantees that the information will not go out of date"）。
- **删除律 → 规则（非门禁）：新文档门禁须退役或合并一个**；文档机制总数只降不升。写成 CONTRIBUTING 的一行，不写成脚本。

**总计 3 机制+1 规则**（v2 是 6 机制+4 棘轮+季度审计）。这就是「算得出」的意思：权重清零与超配判定之后，剩下的就是这三个。

## 3. v2 六机制的生死簿

| v2 | 裁决 | 理由 |
|---|---|---|
| M1 论证账本（逐条 warrant） | **死** | 规律三：无先例；单维护者无第二签手——根因不是设计缺口，是人数 |
| M2 见证头（reviewed 戳+内容签名） | **死**（`applies-to` 戳以 check_live_line Rule 3 的现状存活——那是「与版本同机械」的戳，不是重读戳） | 规律二：最贵、最不可核、荣誉制倾向；补丁（内容签名）救不了这条路本身 |
| M3 可执行示例 | **活**（=机制 C） | rustdoc/Go 先例 |
| M4 注册协议（两段提交+远端核序） | **死** | 无第二评审人，顺序核对退化为自我证明；单批落地+HISTORY 里的伤痕记录已是现行诚实做法，零新增 |
| M5 生成视图 | **活**（拆成机制 A 与入口页生成） | MDN/Lean blueprint 先例 |
| M6 收敛基线+季度审计 | **半死**：季度审计死；计数只降不升作为 CONTRIBUTING 规则活 | 规律一/二 |

v2 里那句诚实的不对称（「立场是人签名的见证，不是计算」）存活为 CAVEAT：**门禁保形式，语义靠人读——而人的读是稀缺资源，所以它应该被花在关口一次，而不是摊在季度里。**

## 4. SQLite 路线对 ② 的具体形状

1. `world.h` 的注释继续用会话英语写（SQLite 同款纪律：不用 shall——"…'shall' language… interferes with comprehension when the audience is application programmers"）。
2. `scripts/gen_api_doc.sh`（或 .py）解析公共声明与 `[L1]..[L8]` 分组注释 → 生成 `reference/api.md`；生成器入 `check-docs` 门禁（生成物与提交物 diff 为零）。
3. freshness 的「声明数=106 与 api.md 命名数」配对保留，成为生成的自检断言。
4. 需求级 ID（文本哈希、不可变、可前缀引用）为未来选项：当某条头的注释要被「测试对齐」时再启用，不入本集。

## 5. v3 的驳斥标准

1. **出现第二位读者/贡献者** → 权重重算（⑤②⑥ 复活）——本设计的适用条件消失，重做功能表。
2. **生成的 api.md 与 world.h 语义漂移**（抽取太弱，只搬签名不搬约束）→ 降级回「生成骨架+手写散文」混合，或回到仅计数配对；SQLite 路线的代价被发现高于收益。
3. **可执行示例门在干净环境漏放一个坏示例** → 门禁的沙箱或抽取器有洞。
4. **任何未来提案引入盖章/重读戳/季度审计** → 违反规律二，拒绝时有据。

## 6. 落地腿（按值排序；均为提案，待所有者裁决；腿 0 已随本腿完成）

| 腿 | 内容 | 状态 |
|---|---|---|
| 0 | 金样归一化正则修词边界（`\bt=`）；退役三个零引用的退役线脚本（E2/slice） | **已完成**（两处均为已确认缺陷；验证见变更记录） |
| 1 | `REPRODUCE.md` + CI 干净环境跑一遍 | 提案 |
| 2 | `make check-doc-examples`（干净临时目录；先覆盖教程与 undo 配方） | 提案 |
| 3 | `world.h` → 生成 `reference/api.md` + 门禁 | 提案 |
| 4 | 入口页（README/docs README）事实段落生成；CONTRIBUTING 加「新门禁须退役一个」一行 | 提案 |

## 7. 与前两版的血缘

- v1 的可执行示例第一、`open:` 计债务、ID 铸造纪律 → 死或降级（v3 无账本，无 `open:` 可挂）。
- v2 的 M3、M5 → 存活为机制 C、A。
- v2 的公式降为一句CAVEAT级的认识：**严谨性住在测试与需求的可机核对应里；文档把话说清楚**（SQLite 的形状）。
- 三轮调研与两份裁决记录全部保留——研究记录本来就是 ③ 的交付物。
