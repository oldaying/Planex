/**
 * tape_bind.ts — 带式参考内核的 TypeScript 绑定层（教育级忠实端口）。
 *
 * 母本：conv/tape/tape_kernel.py 的活性面（与 C 腿同范围）：
 *   Tape 本体 / 单边承诺律 + gap 化 / 线性 SessionProtocol /
 *   undo-redo-seek / fold 窗口 / why 链 / LOD 阶梯 / 注意力账本。
 * 刻意不移植死脚手架（与 C 腿同一登记）。
 *
 * 语言纪律（与 C 腿一致）：这是证据腿——把「定律在部署语言里
 * 是否同样成立」扩到 web 前端运行时（bun/node 同码运行），
 * 不是范式方向变更。
 *
 * 用法（零依赖，无构建步骤）：
 *   import { Tape, ... } from "./tape_bind.ts";
 * 或直接看 main() 的洋葱审计演示：bun tape_bind.ts
 */

// ---------------------------------------------------------------------------
// §0 物理常数（与 Python PHYSICS 一字不改）
// ---------------------------------------------------------------------------

export const TAPE_PHYSICS = {
  cycle_ms: 70,              // MHP 认知周期
  direct_ms: 100.0,          // Nielsen 0.1s
  flow_ms: 1000.0,           // Nielsen 1s
  attention_ms: 10000.0,     // Nielsen 10s
  human_bits_per_sec: 10,    // Zheng & Meister 2025
  working_memory_chunks: 4,  // Cowan 2001
} as const;

// ---------------------------------------------------------------------------
// §1 数据模型
// ---------------------------------------------------------------------------

export const GAP_KIND = "__gap__";
export type ActorKind = "human" | "machine" | "merge";
export const HUMAN: ActorKind = "human";
export const MACHINE: ActorKind = "machine";

export interface Entry {
  readonly seq: number;       // 序号即时间，严格单调，永不复用
  readonly kind: string;
  readonly payload: Record<string, unknown>;
  readonly just: number[];   // 辩护指针
  readonly actor: ActorKind;
  readonly wall_ms: number;
}

export interface Outcome { ok: boolean; reason: string | null }

// ---------------------------------------------------------------------------
// §2 线性会话协议（内核线性子集；分支/递归属 tape_st.py，另行端口）
// ---------------------------------------------------------------------------

export interface Step { guard: "H" | "M"; kind: string }

export class SessionProtocol {
  steps: Step[];
  i = 0;
  constructor(steps: Step[]) { this.steps = steps; }
  step(actorIsHuman: boolean, kind: string): Outcome {
    if (this.i >= this.steps.length)
      return { ok: false, reason: "protocol exhausted" };
    const st = this.steps[this.i];
    const moverHuman = st.guard === "H";
    if (moverHuman !== actorIsHuman)
      return { ok: false, reason: `turn violation: expected ${st.guard}` };
    if (st.kind !== kind)
      return { ok: false, reason: `expected kind '${st.kind}', got '${kind}'` };
    this.i++;
    return { ok: true, reason: null };
  }
  clone(): SessionProtocol {
    const p = new SessionProtocol(this.steps.slice());
    p.i = this.i;
    return p;
  }
}

export function protocolDrag(): SessionProtocol {
  return new SessionProtocol([
    { guard: "H", kind: "gesture.press" },
    { guard: "M", kind: "gesture.ack" },
    { guard: "H", kind: "gesture.sample" },
    { guard: "M", kind: "gesture.ack" },
    { guard: "H", kind: "gesture.commit" },
    { guard: "M", kind: "gesture.ack" },
  ]);
}

// ---------------------------------------------------------------------------
// §3 Tape 本体
// ---------------------------------------------------------------------------

export class TapeException extends Error {}

export class Tape {
  readonly name: string;
  private _entries: Entry[] = [];        // 本体（永不改写）
  cursor = 0;                           // "现在"：0 = 空带（黎明前）
  clockMs = 0.0;
  readonly protocol: SessionProtocol | null;

  constructor(name = "main", protocol: SessionProtocol | null = null) {
    this.name = name;
    this.protocol = protocol;
  }

  get head(): number { return this._entries.length
    ? this._entries[this._entries.length - 1].seq : 0; }
  get length(): number { return this._entries.length; }

  /** 人条目：无条件入带；未获许可 → kind=__gap__，返回 gap_reason。
   *  机器条目：非法 → TapeException（机器不得违约）。O(1)。 */
  append(kind: string, payload: Record<string, unknown>,
         opts: { just?: number[]; actor?: ActorKind } = {}
  ): { seq: number; gapReason: string | null } {
    const just = opts.just ?? [];
    const actor = opts.actor ?? MACHINE;
    for (const j of just)
      if (j > this.head || (j !== 0 && !this._entries.some(e => e.seq === j)))
        throw new TapeException(
          `justification seq ${j} out of range (head=${this.head})`);

    let entryKind = kind;
    let entryPayload = { ...payload };
    let gapReason: string | null = null;

    if (actor === HUMAN) {
      if (this.protocol) {
        const out = this.protocol.step(true, kind);
        if (!out.ok) {
          gapReason = out.reason;
          entryKind = GAP_KIND;                        // gap 化
          entryPayload = { ...payload, expected: out.reason };
        }
      }
    } else if (this.protocol) {
      const out = this.protocol.step(false, kind);
      if (!out.ok)
        throw new TapeException(
          `machine attempted illegal entry '${kind}': ${out.reason}`);
    }

    const e: Entry = {
      seq: this.head + 1,
      kind: entryKind,
      payload: entryPayload,
      just: [...just],
      actor,
      wall_ms: 0.0,               // 投影钟由调用方推进（演示用归一钟）
    };
    this._entries.push(e);
    this.cursor = e.seq;           // 入带即"现在"推进
    return { seq: e.seq, gapReason };
  }

  seek(seq: number): void {
    if (seq > this.head)
      throw new TapeException("cannot seek future seq");
    this.cursor = seq > 0 ? seq : 0;
  }

  /** 线性带真实语义（与 C 腿同登记）：倒带一步，旧未来保留为可见历史。 */
  undo(): number {
    if (this.cursor <= 1) { this.cursor = 0; return 0; }
    this.cursor -= 1;
    return this.cursor;
  }

  redo(): number | null {
    if (this.cursor >= this.head) return null;
    this.cursor += 1;
    return this.cursor;
  }

  gaps(): Entry[] { return this._entries.filter(e => e.kind === GAP_KIND); }

  /** 辩护链回溯（对弈契约）。返回 seq 链（含自身，正序）。 */
  why(seq: number): number[] {
    const chain: number[] = [];
    const seen = new Set<number>();
    let cur = seq;
    while (cur && cur <= this.head) {
      if (seen.has(cur)) break;
      seen.add(cur);
      const e = this._entries[cur - 1];
      chain.push(e.seq);
      if (e.just.length === 0) break;
      cur = e.just[0];
    }
    return chain.reverse();
  }

  /** fold：显现 = f(存在, 现在)。since/until 双参窗口（与内核一致）。 */
  fold<T>(fn: (acc: T, e: Entry) => T, acc: T,
          until = 0, since = 0): T {
    const end = (until === 0) ? this.cursor : Math.min(until, this.cursor);
    for (const e of this._entries) {
      if (e.seq > end) break;
      if (e.seq > since) acc = fn(acc, e);
    }
    return acc;
  }

  visible(): Entry[] {
    return this._entries.filter(e => e.seq <= this.cursor);
  }
}

// ---------------------------------------------------------------------------
// §4 LOD 阶梯 + 帧预算（帧神圣律）
// ---------------------------------------------------------------------------

export enum Lod { Stale = 0, Skeletal = 1, Reduced = 2, Full = 3 }
export enum Policy { Strict, Permissive }

export interface FrameBudget { budgetMs: number; policy: Policy }

export function budgetDecide(b: FrameBudget, costMs: number): Lod {
  if (costMs <= b.budgetMs) return Lod.Full;
  if (b.policy === Policy.Permissive) return Lod.Full;
  const r = costMs / b.budgetMs;
  if (r <= 1.5) return Lod.Reduced;
  if (r <= 3.0) return Lod.Skeletal;
  return Lod.Stale;
}

export interface Frame {
  seq: number; wallMs: number; costMs: number;
  lod: Lod; budgetMs: number; onTime: boolean;
}

export function physicalContract(t: Tape, costMs: number,
                                 b: FrameBudget): Frame {
  return {
    seq: t.cursor, wallMs: t.clockMs, costMs,
    lod: budgetDecide(b, costMs),
    budgetMs: b.budgetMs, onTime: costMs <= b.budgetMs,
  };
}

// ---------------------------------------------------------------------------
// §5 注意力账本（栖居契约）
// ---------------------------------------------------------------------------

export interface AttentionEvent {
  seq: number; label: string; costChunks: number; legal: boolean;
}

export class AttentionLedger {
  log: AttentionEvent[] = [];
  constructor(public budgetChunks = 4.0) {}
  bill(t: Tape, label: string, costChunks: number,
       atBoundary: boolean): AttentionEvent {
    const ev = { seq: t.cursor, label, costChunks,
                 legal: atBoundary };
    this.log.push(ev);
    return ev;
  }
  overdrafts(): AttentionEvent[] { return this.log.filter(e => !e.legal); }
  outstanding(): number {
    return this.log.filter(e => e.legal)
      .reduce((s, e) => s + e.costChunks, 0);
  }
}

// ---------------------------------------------------------------------------
// §6 洋葱审计（main）：八律断言在 TS 侧对齐 Python/C 语义
// ---------------------------------------------------------------------------

function assert(name: string, cond: boolean): void {
  console.log(`  ${cond ? "ok  " : "FAIL"} ${name}`);
  if (!cond) process.exitCode = 1;
}

export function main(): void {
  console.log("=".repeat(74));
  console.log("tape_bind.ts —— 洋葱审计：八律断言在 TS 运行时（bun/node 同码）");
  console.log("=".repeat(74));

  // 律 1 单边承诺律 + gap 化（与 Python 母本同剧本）
  let t = new Tape("main", protocolDrag());
  const g1 = t.append("gesture.press", { x: 10 }, { actor: HUMAN });
  assert("L1 人合法动作无 gap", g1.gapReason === null);
  t.append("gesture.ack", {}, { just: [1], actor: MACHINE });
  const g3 = t.append("gesture.commit", { v: 1 },
                      { just: [2], actor: HUMAN });
  assert("L1 越轨动作 gap 化", g3.gapReason !== null
         && t.gaps().length === 1);
  let machineRejected = false;
  try {
    t.append("gesture.commit", {}, { just: [3], actor: MACHINE });
  } catch (e) {
    machineRejected = e instanceof TapeException;
  }
  assert("L1 机器违约被拒（TapeException）", machineRejected);

  // 律 2 帧神圣律
  const strict: FrameBudget = { budgetMs: 100, policy: Policy.Strict };
  assert("L2 预算内 FULL", budgetDecide(strict, 60) === Lod.Full);
  assert("L2 1.2x→REDUCED", budgetDecide(strict, 120) === Lod.Reduced);
  assert("L2 2.5x→SKELETAL", budgetDecide(strict, 250) === Lod.Skeletal);
  assert("L2 5x→STALE", budgetDecide(strict, 500) === Lod.Stale);

  // 律 3 状态驻留（排列 fold）
  t = new Tape("main");
  t.append("layout.move", { name: "search", x: 3, y: 7 }, { actor: HUMAN });
  t.append("layout.move", { name: "cart", x: 9, y: 2 }, { actor: HUMAN });
  const pos = t.fold<Record<string, [number, number]>>(
    (acc, e) => {
      if (e.kind === "layout.move") {
        const p = e.payload as { name: string; x: number; y: number };
        acc[p.name] = [p.x, p.y];
      }
      return acc;
    }, {});
  assert("L3 排列是带派生状态",
    pos["search"]?.[0] === 3 && pos["cart"]?.[1] === 2);
  t.undo();
  const pos2 = t.fold<Record<string, [number, number]>>(
    (acc, e) => {
      if (e.kind === "layout.move") {
        const p = e.payload as { name: string; x: number; y: number };
        acc[p.name] = [p.x, p.y];
      }
      return acc;
    }, {});
  assert("L3 排列随游标倒带", pos2["cart"] === undefined
    && pos2["search"] !== undefined);

  // 律 4 时间契约（seek/undo/redo）
  t = new Tape("main");
  t.append("cell.set", { cell: "A1", v: 1 }, { actor: HUMAN });
  t.append("cell.set", { cell: "A2", v: 2 }, { just: [1], actor: HUMAN });
  t.append("cell.set", { cell: "A3", v: 3 }, { just: [2], actor: HUMAN });
  t.seek(1);
  assert("L4 倒带世界", t.visible().length === 1);
  t.redo();
  assert("L4 redo 前进", t.visible().length === 2);
  assert("L4 带本体长度不变", t.length === 3);

  // 律 5 对弈契约（why 链）
  t = new Tape("main");
  t.append("user.login", { u: "z" }, { actor: HUMAN });
  t.append("cart.add", { item: "x" }, { just: [1], actor: MACHINE });
  t.append("order.place", { n: 1 }, { just: [2], actor: MACHINE });
  assert("L5 辩护链完整回溯",
    JSON.stringify(t.why(3)) === JSON.stringify([1, 2, 3]));
  let futureRejected = false;
  try {
    t.append("order.place", { n: 2 }, { just: [99], actor: MACHINE });
  } catch (e) {
    futureRejected = e instanceof TapeException;
  }
  assert("L5 未来指针被拒", futureRejected);

  // 律 6 注意力账本
  const led = new AttentionLedger(4.0);
  led.bill(t, "autosave-toast", 2.0, true);
  led.bill(t, "promo-modal", 1.5, false);
  assert("L6 盗窃可查询", led.overdrafts().length === 1
    && led.overdrafts()[0].label === "promo-modal");
  assert("L6 合法占用计数", led.outstanding() === 2.0);

  // 律 7 物理契约
  t = new Tape("main");
  t.append("cell.set", { cell: "A1", v: 1 }, { actor: HUMAN });
  const f = physicalContract(t, 42, strict);
  assert("L7 预算内帧 FULL 且 on_time",
    f.lod === Lod.Full && f.onTime);
  const f2 = physicalContract(t, 300, strict);
  assert("L7 超支帧降级 SKELETAL", f2.lod === Lod.Skeletal);

  // 律 8 本体论（append 保序）
  const big = new Tape("main");
  for (let i = 0; i < 1000; i++) big.append("n", { i }, { actor: HUMAN });
  assert("L8 append 保序", big.head === 1000);

  console.log("洋葱层注：以上断言与 tape_tests.py（35 条）与 c/tape_tests"
    + "（35 条）同一语义面——三层定律电池对齐。");
}

if (import.meta.main) main();
