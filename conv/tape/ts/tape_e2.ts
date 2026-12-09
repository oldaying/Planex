/**
 * tape_e2.ts — ADR-0051 范式检查腿的 TS 移植（三语言同面纪律的第三面）
 * =====================================================================
 *
 * 场景与断言逐条对应 Python 母本 conv/tape/tape_e2_tearing.py 与
 * C 移植 conv/tape/c/tape_e2.c：
 *   E2 corpus 惯用法（preset 切换：一个逻辑移动 = chips、tools 两条
 *   顺序写入）在带式内核上重放，xorshift64 种子
 *   0x9E3779B97F4A7C15（E2 工程腿的约定），载荷整值两端点严格变化，
 *   无巧合掩蔽。
 *
 * 两臂：
 *   push — 发货引擎的逐写通告形状搬上带：写一后立即通告 → 500/500 撕裂
 *          （撕裂是逐写推送形状的属性，不是任何引擎的缺陷）
 *   tape — 通告锚在逻辑移动边界（带的自然形态）→ 0 撕裂、
 *          500 次通告恰每移动一次、500 次菱形重算恰每移动一次
 *          （发货内核实测：撕裂 500/500、菱形 1000 ——
 *           measurements/e2-tearing-leg/）
 *
 * 运行：bun tape_e2.ts（node: --experimental-strip-types
 *       --experimental-transform-types tape_e2.ts）
 * 全过 exit 0；任何断言破 → exit 3。
 */

import { Tape, HUMAN, type Entry } from "./tape_bind.ts";

// ---- E2 工程腿的 xorshift64 约定（种子可重置，两臂同起点）----
let xs = 0x9E3779B97F4A7C15n;
function xs64(): bigint {
  const M = 0xFFFFFFFFFFFFFFFFn;
  xs ^= (xs << 13n) & M;
  xs ^= xs >> 7n;
  xs ^= (xs << 17n) & M;
  return xs;
}

const MOVES = 500;

let pass = 0, fail = 0;
function assert(name: string, cond: boolean): void {
  console.log(`  ${cond ? "ok  " : "FAIL"} ${name}`);
  if (cond) pass++;
  else { fail++; process.exitCode = 1; }
}

// ---- 世界读取：折叠可见切片，取 chips/tools 当前值 ----
function world(t: Tape, reads: { n: number }): { chips: number; tools: number } {
  reads.n++;
  let chips = 0, tools = 0;
  for (const e of t.visible() as Entry[]) {
    if (e.kind === "estimate.chips") chips = e.payload.v as number;
    else if (e.kind === "estimate.tools") tools = e.payload.v as number;
  }
  return { chips, tools };
}

function diamond(t: Tape, recomputes: { n: number }): number {
  const w = world(t, { n: 0 });
  recomputes.n++;
  return w.chips + w.tools;
}

interface ArmResult { firings: number; torn: number; recomputes: number }

/** arm: false = push（逐写通告，发货形状搬上带）；true = tape（锚在移动边界）*/
function runArm(tapeMode: boolean): ArmResult {
  const t = new Tape("e2");
  const r: ArmResult = { firings: 0, torn: 0, recomputes: 0 };
  const reads = { n: 0 };
  const recomputes = { n: 0 };

  for (let m = 0; m < MOVES; m++) {
    const nc = Number(xs64() % 1000n) + 1;   // 严格变化的新值
    const nt = Number(xs64() % 1000n) + 1;
    const s1 = t.head + 1;
    t.append("estimate.chips", { v: nc }, { actor: HUMAN });
    if (!tapeMode) {                          // push：写一后立即通告
      const w = world(t, reads);
      r.firings++;
      if (w.chips === nc && w.tools !== nt) r.torn++;   // 半应用世界
    }
    t.append("estimate.tools", { v: nt }, { just: [s1], actor: HUMAN });
    if (!tapeMode) {                          // push：写二后再通告（相干）
      const w = world(t, reads);
      r.firings++;
      if (!(w.chips === nc && w.tools === nt)) r.torn++;
    }
    if (tapeMode) {                           // tape：移动边界通告
      const w = world(t, reads);
      r.firings++;
      if (!(w.chips === nc && w.tools === nt)) r.torn++;
    }
    diamond(t, recomputes);                   // 每逻辑移动恰一次
  }
  r.recomputes = recomputes.n;

  // 伴随断言：undo 只移游标、带本体不变；why 链可达头；零 gap
  const nBefore = t.length;
  t.undo(); t.undo();
  assert("undo 只移游标，带本体不变", t.length === nBefore);
  t.redo(); t.redo();
  const chain = t.why(t.head);
  assert("why 链可达且含头", chain.length > 0 && chain[chain.length - 1] === t.head);
  assert("零 gap（人机合作全程合法）", t.gaps().length === 0);

  return r;
}

const push = runArm(false);
xs = 0x9E3779B97F4A7C15n;                     // 种子回绕：第二臂同起点
const tapeArm = runArm(true);

assert("push 臂撕裂为真（旧内核形状搬上带，撕裂随之而来）",
  push.torn === MOVES);
assert("tape 臂撕裂为零（通告锚在移动边界）", tapeArm.torn === 0);
assert("tape 臂通告恰每移动一次", tapeArm.firings === MOVES);
assert("tape 臂菱形重算恰每移动一次（旧内核实测=1000）",
  tapeArm.recomputes === MOVES);

console.log(
  `push 臂（逐写通告形状搬上带）: ${MOVES} moves, ${push.firings} firings, ` +
  `torn=${push.torn}, diamond=${push.recomputes}`);
console.log(
  `tape 臂（通告锚在移动边界）  : ${MOVES} moves, ${tapeArm.firings} firings, ` +
  `torn=${tapeArm.torn}, diamond=${tapeArm.recomputes}`);

if (fail > 0) {
  console.log(`SELF-JUDGE: FAIL (${fail})`);
  process.exit(3);
}
console.log("SELF-JUDGE: PASS");
