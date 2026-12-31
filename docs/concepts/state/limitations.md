# Limitations and Known Gaps

> **Applies to**: v0.23.2 — the world kernel's ledger first (the section below); the v0.7-era legacy sections after it are the retired tree's historical record. What Planex claims vs. what Planex actually delivers, kept honest by surfacing the gaps the claims hide.

Research-grade projects gain credibility by being explicit about their limitations. seL4 lists which security properties are proven and which aren't. Lean lists which axioms are consistent and which are open. Planex must do the same.

This document is the **canonical source of truth** for "what's not done yet." If a gap is not listed here, it's either (a) actually done or (b) a bug — file an issue.

---

## The world kernel's limitations (v0.19.0 — the live ledger)

The shipping tree is the world kernel ([ADR-0097](../../decisions/proposed/ADR-0097-the-acta-kernel.md)); its gaps, each registered in the owning ADR's Known Issues:

| # | Gap | Severity | Owner ADR | The honest statement |
|---|-----|----------|-----------|----------------------|
| A1 | ~~Platform windows: X11 landed, win32/cocoa open~~ RESOLVED at v0.18.3 | — | [ADR-0102](../../decisions/proposed/ADR-0102-the-window-leg-x11.md), [ADR-0112](../../decisions/proposed/ADR-0112-the-win32-window-leg.md), [ADR-0113](../../decisions/proposed/ADR-0113-the-cocoa-window-leg.md) | "Planex can open a window" is TRUE on X11 (v0.13.2), win32 (v0.18.2), and cocoa (v0.18.3) — the consumer pattern, proven three times: the window blits the raster, events compile to typed acts, the three tours' goldens differ pairwise ONLY in the banner line (the same session, three platforms; `examples/world_window{,_win32,.cocoa*}` CI-smoked on all three runners). The honest residual: the presentation DEPTH — no DPI/Retina scale, no SHM/GPU path, no IME on any platform (the per-pixel 1:1 blit; the registered material is the archive tag's win32.c/cocoa.c, each named by its leg's ADR). || A2 | One 8x16 bitmap face, now UTF-8 + Latin-1 synthesis (narrowed at v0.18.1) | Medium | [ADR-0099](../../decisions/proposed/ADR-0099-the-raster-leg.md), [ADR-0111](../../decisions/proposed/ADR-0111-the-composite-face.md) | Since v0.18.1 the face reads UTF-8 (one codepoint = one cell — the byte-doubling layout bug retired) and synthesizes the Latin-1 accented block (base glyph + diacritic overlay — L5.27–L5.31, M15); the standalone letters (Æ ß ð þ Ð Þ) and the math signs refuse honestly (one blank cell, never a wrong letter). The honest residual: no Greek/Cyrillic/CJK glyph coverage, no shaping (Arabic joining, Indic reordering), no IME, no fallback fonts — the shaping leg's questions, with their material at the archive tag (font_ttf.c / font_shaping.c). |
| A3 | ~~Damage-sized re-render landed; the walk is still full-tree~~ RESOLVED at v0.18.0 | — | [ADR-0110](../../decisions/proposed/ADR-0110-the-frugal-channel.md) | The channel is frugal end to end: the readout answers WHERE at REGION granularity (a merged, capped list — L4.20–L4.23), the walk CULLS whole subtrees whose bounds miss the clip (subtree summaries at commit; `walked` is the observable — L5.21/L5.22), and the LOD ladder is WIRED (`world_raster_render_lod`: FULL/REDUCED/SKELETAL/STALE — L5.23–L5.26; the rung is the app's measurement, the kernel stays clock-free). The honest residual: REDUCED's placeholder bar is a kernel-fixed look (one bar per line), and the region cap (8) merges by proximity — the union box remains the audit's whole truth. |
| A4 | ~~Compaction's checkpoint is caller-supplied~~ RESOLVED at v0.16.0 | — | [ADR-0107](../../decisions/proposed/ADR-0107-the-certified-checkpoint.md) | The kernel now certifies a checkpoint it fully understands: `world_checkpoint` digests the kernel-visible folds (registered machines' states, registered protocols' openness with promise identity, the cursor), `world_compact_k` records it, and `world_checkpoint_certified` re-checks it (the compaction law, checked not trusted — L2.42–L2.48, M11). The caller's own checkpoint still rides the marker verbatim beside it (the app's state domain is the app's — the division of labor, restated); the certification detects drift, not forgery (FNV-family honesty). |
| A5 | ~~Compaction's protocol guard is conservative~~ RESOLVED at v0.14.1 | — | [ADR-0104](../../decisions/proposed/ADR-0104-the-closure-aware-guard.md) | The guard is closure-aware: a promise's lifecycle folds WHOLE (open + closure inside the window, or neither — the split state is refused because it has no honest is-open answer). Folded promises answer closed by the guard's invariant (L2.38–L2.41b); the residual is the promise-grained undo floor, which IS the epoch's contract. |
| A6 | ~~No archive persistence format~~ RESOLVED at v0.14.0 | — | [ADR-0103](../../decisions/proposed/ADR-0103-the-restore-leg.md) | `world_restore` replays stitched archive text (segments + the dump's live tail) through the single gate — `dump . restore = identity` (L2.24, I8); the typed header is rebuilt by the writers' inverse table. The honest residual: the frame projection is not rebuilt by restore (one frame cycle rebuilds it) and the meta reconstruction is a stated canonicalization for app payloads carrying the four key names; protocol handles re-attach by adoption since v0.14.2 (ADR-0105). |
| A7 | ~~No fuzz campaign~~ RESOLVED at v0.13.1; vocabulary completed at v0.17.1 and v0.20.1 | — | [ADR-0101](../../decisions/proposed/ADR-0101-the-fuzz-campaign-acta-leg.md), [ADR-0109](../../decisions/proposed/ADR-0109-the-handle-vocabulary.md), [ADR-0116](../../decisions/proposed/ADR-0116-the-campaign-world-vocabulary.md) | The campaign runs nightly (`make fuzz_world`, 20k bounded iterations, the twin-session oracle + sanitizer pair); since v0.17.1 the vocabulary includes the protocol HANDLE machinery (open/complete/cancel through live lenses, I9 — the compaction guard's protocol arm is under conjunction coverage); since v0.20.1 it includes the WORLD SESSION (create/act/erase, the turn open across ops — machine acts cross its base and the stale-read refusal fires — settlement with a registered derive AND the derived-on-derived chain, affordances, and adversarial raw world.* payloads into the fold's parser, I10/I11/I12). The honest residual: random-walk coverage, not guidance — the campaign cannot TARGET states; that is a different campaign architecture, registered here as the row's remaining scope. |
| A8 | ~~Trace diff is build-scoped, not cursor-scoped~~ RESOLVED at v0.17.0 | — | [ADR-0108](../../decisions/proposed/ADR-0108-the-cursor-scoped-readout.md) | The readout is cursor-scoped: the diff base is the last frame table inside the VISIBLE prefix (L4.12–L4.19, M12), `from` and the entry's `just` name it, and after an undo the readout describes the visible transition — a frame matching the visible baseline owes nothing. The honest residuals: the post-undo damage box can be over-wide (it covers the visible transition, not the pixel delta — repaint-safe), and restored sessions start table-less (their first frame is a first-frame readout; a payload deserializer was weighed and rejected as a second grammar). |
| A9 | The world session's honest residuals: one turn, double derives, spent ids | Low–Medium | [ADR-0114](../../decisions/proposed/ADR-0114-the-world-session.md) | The turn is single and session-scoped (no nesting, no concurrent gestures — a nesting leg is registered if a real workload demands it); a derive's value is a `double` (the discipline is the mechanism; the type is its narrowest honest carrier — presentation trees carry non-numeric output); ids minted by an aborted create are spent forever (a rewound mint can collide with restored ids — identity is worth more than id density); and `world_read`'s borrows end at the reader's next call (one scratch slot — extract at the call site; the tour's own first draft forgot this and read freed memory). |
| A10 | The projection's honest residuals: purity stated not enforced, fields-only, opt-in | Low | [ADR-0117](../../decisions/proposed/ADR-0117-the-projection-leg.md) |
| A11 | The semantics channel exists; the adapter half does not (the mapping tables and the platform buses are consumers), and the change stream reads empty when the base frame table is gone | Medium | [ADR-0123](../../decisions/proposed/ADR-0123-the-semantics-channel.md) | The channel's KERNEL half landed at v0.23.0: `world_semantics` (the snapshot — path, role, name, text, value, rect, object, states from a CLOSED vocabulary), `world_sem_changes` (law 4's readout in paths — the counts equal the trace's by law; a base table folded by compaction or truncated by undo reads an EMPTY stream, the same residual A8 records), `world_sem_actions` (K4's fold). The task board's golden consumes it. The residual is the CONSUMER half: no role→platform mapping tables, no AT-SPI2/UIA/NSAccessibility adapter, no end-to-end with a live screen reader — registered as the next instrument leg (the from-zero redesign of 2026-12-31), verifiable only in CI once it exists. | The `present` fn's purity (no commits, no turns) is stated in the header, not enforced in C (every in-tree fn is pure; a committing one would break the settle-first premise — the K-laws would say so). The projection carries FIELDS, not derive values (a present fn wanting a derived value receives it by closure through ctx; the kernel passes fields only — passing the world handle would invite commits). Plain nodes remain the app's words — the projection is opt-in per node, so app-bridged staleness is still possible where the app chooses it. |
| A12 | The staged write is a kernel capability without a native input path: the IME adapters (XIM, Wayland text-input, IMM/TSF, NSTextInputClient) are the consumer half | Medium | [ADR-0124](../../decisions/proposed/ADR-0124-the-staged-write.md) | Composition as a turn landed at v0.23.1: `world_turn_stage` carries the preedit as one provisional state (re-staging replaces; commit lands exactly one act; the mixed forms refuse; a stale read refuses it like an act). What does NOT exist: every platform adapter that would feed it — XIM, Wayland text-input-v3, Windows IMM/TSF, NSTextInputClient — and with them the end-to-end with a live input method. The battery drives the channel through a scripted fake-IME contract (preedit/commit/abort at the kernel's two ends); the platform round-trips are the consumer leg, registered as the instrument redesign's leg B. |
| A13 | The scale is the kernel's half; the density CONSUMER half is not built: no scale acquisition per window/output, no MIT-SHM/GPU delivery, no frame pacing, and no measurement on a real high-density display | Medium | [ADR-0125](../../decisions/proposed/ADR-0125-the-scaled-raster.md) | The raster at an explicit scale landed at v0.23.2: device pixels, logical geometry, `ceil(edge*s)` — the containment law scaled (degenerate at 1/1, adjacent ranges at any scale, the hairline rule, the region law in device pixels, block replication at integer scales). The residuals: the window consumers still blit 1:1 (the scale is available to them; the acquisition wiring — `backingScaleFactor`/`WM_DPICHANGED`/the Wayland output scale — is the consumer leg), the X11 blit is whole-window `XPutImage` (MIT-SHM, the flip model and GPU are not wired), frame pacing has no hook, and the LOD ladder's frame budget has never been measured on a real high-density display — the local machine has none. Registered as the instrument redesign's leg D consumer half.
| A14 | The positions are the kernel's half; the SHAPING half is not built: no injected engine contract, and the raster's grid advances per CODEPOINT while the positions move per CLUSTER | Medium | [ADR-0126](../../decisions/proposed/ADR-0126-the-text-positions.md) | The text positions landed at v0.24.0: UAX #29 extended grapheme clusters over UTF-8 byte offsets (conformant to the official GraphemeBreakTest, Unicode 16.0.0 including the new GB7 Hangul shape and the GB9c aksara conjunct rule; the property data generated from the committed UCD sources, the InCB values derived per UAX #44 — 16.0.0 ships no InCB data file of its own). What does NOT exist: the injected shaping-engine contract (font selection, shaping, metrics, rasterization; the glyph cache as a derived artifact; a real font's glyphs beyond the built-in 8x16 zero-dep face), so the raster's text grid still advances ONE CELL PER CODEPOINT (ADR-0111's v1 discipline) while every position API moves by cluster — the honest mismatch, the engine leg's first target. Registered as the instrument redesign's leg C, engine half. |---

## The legacy tree's ledger (v0.7-era record — the tree lives at the archive tag)

The sections below are the seven-abstraction tree's limitations ledger, kept as the historical record of the retired surface (ADR-0098). Read them as v0.10-era history, not present-tense claims.

## L1: Perception — Phase 1 done, Phase 2 done as of v0.5

**Severity:** ~~Medium — Phase 1 closed the API gap; Phase 2 will close the runtime gap~~ **Closed in v0.5.**

**Status:** **RESOLVED (Phase 1 + Phase 2).** As of v0.5, `px_estimate_set` auto-invokes dependent perceptions via `px_perception_invoke_for_estimate(e)` internally. The three manual invoke ops (`invoke_all`, `invoke_single`, `invoke_for_estimate`) remain in the public API as **diagnostic seams** — their raison d'être is no longer abstraction incompleteness; they exist for testing, debugging, and view-only refresh outside a `px_loop`.

### History (superseded)

Originally (v0.1.0), Planex claimed "4 abstractions" but Perception was a no-op placeholder in `Closure`'s stage 5. This was a structural gap documented in [ADR-0001](../../decisions/superseded/ADR-0001-perception-currently-noop.md) (now superseded). <!-- stale-allow: historical claim about v0.1.0 state; the "4 abstractions" tagline was real at that version -->

### Resolution (ADR-0005, v0.2)

[ADR-0005](../../decisions/accepted/ADR-0005-promote-perception-to-fourth-abstraction.md) promoted Perception to the 4th first-class abstraction:

- New `px_perception` struct + API (`px_perception_new`, `px_perception_free`, `px_perception_count`)
- `Closure` restructured from 7 stages to 5 stages (execution side only)
- `px_closure_new` signature changed: removed `perception` parameter
- 25 legacy 3-abstraction-era demos removed; new `counter_4abs.c` and `multi_perception.c` demos added

### Phase 2 resolution (ADR-0013, v0.5)

[ADR-0013](../../decisions/accepted/ADR-0013-v05-leak-budget-retire.md) landed Phase 2 auto-invocation:

1. `px_estimate_set` calls `px_perception_invoke_for_estimate(e)` after `notify(e)`.
2. Perceptions fire automatically when their source estimates change.
3. The three manual invoke ops remain as diagnostic seams (testing, debugging, view-only refresh outside a `px_loop`).
4. A representamen cache (`last_representamen` + `has_last` fields on `struct px_perception`) avoids the double-fire bug between auto-invocation and `px_loop_step`'s `invoke_single`.

**Quantitative confirmation (closed):** this gap was also quantified in [`leak-budgets.md`](../canonical/leak-budgets.md) — Perception's L2 (semantic-leak) rate was **50%** at v0.4 (3 of 6 public operations existed only as workarounds for the missing Phase 2 auto-invocation). **As of v0.5, Perception L2 = 0%** (the 3 leaks retired). The single biggest leak-budget win available without introducing new abstractions has been realized.

**Status in roadmap matrix:** Perception row — Theory ✅, Proof ✅ (Phase 2 landed), Engineering ✅, Docs ✅, Anti-pattern 🔴 (the `antipattern_perception.c` demo still uses manual invocation; should be updated to show the auto-invocation path). <!-- fresh-allow: 🔴 here refers to demo content staleness (P2.4), not non-existence; antipattern_perception.c exists and CI runs it -->

---

## L2: Relation's necessity — RESOLVED in v0.5 (undo-via-graph implemented)

**Severity:** ~~Medium — affects the abstraction's credibility~~ **Closed in v0.5.** Relation is no longer "on credit"; the undo-via-graph existence proof named in [ADR-0002](../../decisions/accepted/ADR-0002-relation-necessity-pending-undo.md) has been implemented and run in CI.

**Status:** **RESOLVED.** The undo-via-graph proof is in `examples/undo_via_graph.c` (`../../../examples/undo_via_graph.c`, in the archive tag), a 7-test example that:

1. Binds a `Closure` to a `Relation` graph via `px_closure_bind_graph(inc, graph)`.
2. Enables undo via `px_undo_set_enabled(true)`.
3. Triggers `Closure` multiple times — each trigger auto-snapshots only the `Estimate`s reachable via `TRIGGERS` from that `Closure`.
4. Calls `px_undo()` and asserts that only the affected `Estimate`s are restored; unrelated `Estimate`s are untouched (the final test (`../../../examples/undo_via_graph.c`, in the archive tag) verifies `unrelated` stays at 999 across all 7 operations).

The file's header explicitly states: *"This closes ADR-0002: Relation's necessity is proven."* CI runs this example on both `linux-cmake` (`./build/undo_via_graph`) and `windows` (`.\build\Release\undo_via_graph.exe`); a regression that removes the proof breaks the build.

### Why this closes the necessity claim

Solid.js tracks dependencies per-effect — each `createEffect` knows its sources, but there is no global query "which effects depend on this signal?". To do undo-via-graph in Solid, you must either (a) snapshot everything (Redux-style, expensive), or (b) maintain a separate dependency index (= rebuilding Relation). Planex's `Relation` is a globally queryable graph — undo-via-graph is a natural consequence, not syntactic sugar.

### Status in roadmap matrix

[roadmap-matrix.md](roadmap-matrix.md) row for Relation, Proof-of-concept column is **✅** (was 🔴 through v0.4). The matrix was updated when `undo_via_graph.c` landed; this limitations entry is now closed to match.

### History (superseded)

Originally (v0.1.0 – v0.4), Planex honestly acknowledged that Relation's necessity was unproven — the abstraction's existence was on credit pending the undo-via-graph test. [ADR-0002](../../decisions/accepted/ADR-0002-relation-necessity-pending-undo.md) recorded this gap explicitly and named undo-via-graph as the test. The implementation landed as `examples/undo_via_graph.c` (7 tests), CI runs it across both Linux and Windows build matrices, and the test header explicitly closes ADR-0002. The ADR's `## Known issues` section has been updated to reflect the resolution (the gap is no longer open); the ADR itself remains `Accepted` as the historical record of the diagnosis + the named test + the eventual resolution.

---

## L3: Anti-pattern tests — RESOLVED in v0.4 (antipattern_*.c landed)

**Severity:** ~~Medium — affects defensibility against skeptics~~ **Closed in v0.4.** All shipping abstractions now have concrete anti-pattern demonstrations that show a capability Planex has and React / Solid / plain callbacks cannot cleanly express.

**Status:** **RESOLVED.** Three anti-pattern examples are committed in [`examples/`](../../../examples/):

| Abstraction | Example | Anti-patterns demonstrated | CI job |
|---|---|---|---|
| Estimate | `examples/antipattern_estimate.c` (`../../../examples/antipattern_estimate.c`, in the archive tag) | 3 — time-sampled animation; `Behavior = Time → Value`; confidence-first-class | `linux-cmake` runs `./build/antipattern_estimate` |
| Closure | `examples/antipattern_closure.c` (`../../../examples/antipattern_closure.c`, in the archive tag) | 5 — 5-stage loop with auto-evaluation; typed intent as value; promise/declare/fail | `linux-cmake` runs `./build/antipattern_closure` |
| Perception | `examples/antipattern_perception.c` (`../../../examples/antipattern_perception.c`, in the archive tag) | 4 — multi-denotation of same state; pure-function rendering; independent per-channel lifecycle | `linux-cmake` runs `./build/antipattern_perception` |

Each example's `*.expected` snapshot (committed under `examples/`) is asserted by Gate 10 (`make check-examples`); a regression that changes an anti-pattern example's output breaks CI.

### Why this closes the defensibility claim

Before these examples landed, Planex's anti-pattern claim against React / Solid was asserted but not demonstrated — a skeptic could fairly ask "show me the code where Solid can't do X". The three `antipattern_*.c` files are that code. Each one constructs a Planex implementation, then explicitly narrates (in the example's stdout, captured in the `.expected` file) what React / Solid / plain callbacks would need to do to replicate it, and why the replication is worse (more boilerplate, less testable, or fundamentally breaks the abstraction's claim).

### Status in roadmap matrix

[roadmap-matrix.md](roadmap-matrix.md) Anti-pattern test column is **✅** for every abstraction row (the v0.3 core four, `px_loop` appended at v0.4, intent compilation + `px_interaction` appended at v0.7). This was previously 🔴 for the core four through v0.2; the matrix was updated when the anti-pattern examples landed. <!-- fresh-allow: "previously 🔴" is past-tense historical narrative, not a current claim; current state is ✅ -->

### Caveat (P2.4 — separate open gap, not L3)

`examples/antipattern_perception.c` (`../../../examples/antipattern_perception.c`, in the archive tag) currently uses manual invocation (`px_perception_invoke_all()` + `px_perception_invoke_for_estimate(e)`) to demonstrate the multi-denotation pattern. After Phase 2 auto-invocation landed (ADR-0013, v0.5), this demo should be updated to show the auto-invocation path. This is tracked as **P2.4** in [doc-organization.md](../../doc-organization.md) Part IX deferral table; it is not a re-opening of L3 — the demo exists, runs in CI, and demonstrates the anti-pattern claim. The content refresh is a polish task, not a gap-closure.

---

## L4: Undo / redo — RESOLVED (undo v0.5; redo v0.9; loop-level recorded-stream replay v0.10.3, ADR-0084)

**Severity:** ~~Low for users, High for the abstraction claim~~ **Closed.** `px_undo()` landed in v0.5; `px_redo()` landed in v0.9; the loop-level recorded-stream replay landed in v0.10.3 ([ADR-0029](../../decisions/proposed/ADR-0029-redo-reverse-stack.md)) as the same snapshot mechanism read backward — undo/redo toggle indefinitely, history is linear (a new action invalidates the redo branch). Corpus P20 re-scored ⚠️→✅ (40/22/6). `px_replay()` (loop-level replay of an intent stream) remains open.

**Status:** **RESOLVED** (undo v0.5; redo v0.9; recorded-stream replay v0.10.3). The public undo API landed in `include/planex/planex.h` (`../../../include/planex/planex.h`, in the archive tag) + [`src/undo.c` ↔ retired at 32d520f](https://github.com/oldaying/Planex/blob/32d520f/src/undo.c):

| API | Purpose | CI verification |
|---|---|---|
| `px_undo_record(g, c)` | Snapshots affected `Estimate`s before a `Closure` action | `examples/undo_via_graph.c` test 1 |
| `px_undo()` | Restores the last snapshot | test 2 + test 3 (chain) |
| `px_undo_count()` | Returns remaining undo steps | tests 4 + 6 |
| `px_undo_clear()` | Clears undo history (both stacks since v0.9) | `tests/test_redo.c` r7 |
| `px_undo_set_enabled(bool)` | Toggle undo recording at runtime | test 6 |
| `px_undo_is_enabled()` | Query current toggle state | (utility) |
| `px_redo()` (v0.9) | Re-restores the last undone snapshot — state restoration, never re-execution | `tests/test_redo.c` r1–r6; `undo_via_graph.c` tests 8–9 |
| `px_redo_count()` (v0.9) | Returns available redo steps | `tests/test_redo.c` r3 |
| `px_redo_clear()` (v0.9) | Clears the redo half only | `tests/test_redo.c` r7 |

The undo path is the *scoped* undo-via-graph design (only `Estimate`s reachable via `TRIGGERS` from the triggering `Closure` are snapshotted); see L2 above for why this design simultaneously proves `Relation`'s necessity.

### The loop-level half (closed v0.10.3, ADR-0084)

`px_loop_replay` previously re-triggered every entry with
`px_closure_last_intent` — the LAST payload for all entries, so
replaying a recorded A,B,C actually ran C,C,C. ADR-0084 added a
private payload-capture ring parallel to the audit ring (same slot
indices, module-private, public ABI unchanged): `px_loop_step`
copies the trigger payload at trigger time, and `px_loop_replay`
replays each entry with ITS capture, in chronological order.
View-only entries replay as view-only. The Intent-as-value claim's
full round-trip half is closed; the falsifier legs are
`tests/test_feedback.c` e4–e7 (distinct payloads; NULL-then-value;
mixed view-only; ring-past-capacity with the exact-sum assertion).

### Redo's design in one paragraph (ADR-0029)

The redo stack holds post-action states: `px_undo()` captures the CURRENT values of the entries it is about to restore (live-filtered) onto the redo stack before restoring; `px_redo()` is the exact mirror (it re-captures onto the undo stack, so the two toggle indefinitely without re-running any closure action). A new `px_undo_record` invalidates the redo branch — history is linear, the discipline the P20 re-verdict registers. Both restore paths are live-filtered (`px__estimate_is_live`): an `Estimate` freed mid-history drops out instead of being restored through (the 2026-10 audit fix's discipline, extended to the restore path; pinned by `tests/test_redo.c` r8).

---

## L5: macOS backend is code-complete but untested

**Severity:** Low — affects portability

`src/cocoa.c` exists and compiles, but has not been tested on actual macOS hardware. There may be runtime issues that only surface on real hardware.

**Workaround:** Linux (X11) and Windows (Win32 GDI) are the tested backends. macOS users should consider this backend experimental.

**Status:** See `PLATFORMS.md`.

---

## L6: GPU rendering not yet available

**Severity:** Low — affects performance ceiling

Current rendering is software rasterization (CPU framebuffer, blitted to window via XShm / BitBlt / NSBitmapImageRep). This is fast enough for typical UI (60fps at 1080p with reasonable widget counts) but does not scale to:
- 4K+ resolutions with complex scenes
- High-frequency animation (120Hz+)
- 3D / perspective transforms
- Shader effects

A GPU backend (Vulkan / Metal / D3D12 / WebGPU) is on the roadmap but explicitly deferred until abstraction questions (L1, L2) are resolved. See [NG-7 in non-goals](../canonical/non-goals.md).

---

## L7: No formal semantics for the abstractions

**Severity:** Low for users, High for the project's research credibility

Each abstraction has a theoretical foundation cited in `docs/concepts/canonical/why-four-abstractions.md`:

- Estimate ← Conal Elliott's FRP (`Behavior = Time → a`)
- Closure ← Don Norman's 7-stage model + Winograd/Flores speech-act theory
- Relation ← Sketchpad constraint graph + Alexander's semilattice

But these are citations, not formalizations. Planex does not provide:

- A denotational semantics for Estimate (e.g. a mathematical function `Estimate α = Time → α × Confidence`)
- A formal definition of Intent kinds (ASSERT / REQUEST / PROMISE / DECLARE / EXPRESS) as a typed algebra
- A graph-theoretic axiomatization of Relation (e.g. which relation kinds are transitive, reflexive, etc.)

**Implication:** Planex is currently "informed by theory" but not "formalized". For a research-grade project aiming at the standard set by seL4 and Lean, this is a gap.

**Decision:** This is acknowledged but not prioritized in the current roadmap. Formalization is a v1.0 concern, not a v0.x concern.

---

## L8: Memory safety relies on manual review

**Severity:** Medium — affects safety-critical use cases

Planex is written in C17 (see [ADR-0004](../../decisions/accepted/ADR-0004-use-c-not-rust-zig-cpp.md)). C provides no:
- Bounds checking
- Use-after-free protection
- Data race detection
- Ownership tracking

This means:
- `px_estimate_free(estimate)` followed by `px_estimate_value(estimate)` is undefined behavior, not a caught error.
- Concurrent access to Estimates from multiple threads without synchronization is a data race.
- Buffer overflows in user-supplied `action` / `perception` / `evaluation` callbacks are not detected.

**Implication:** Planex is not currently suitable for safety-critical systems (medical, automotive, avionics) without external static analysis (Coverity, CodeQL) and rigorous code review.

**Mitigation (updated 2026-12-18, ADR-0089):** static analysis and runtime UB detection ARE in CI — five blocking gates in [static-analysis.yml](../../../.github/workflows/static-analysis.yml) (cppcheck error/warning, clang-tidy, UBSan strict over the full suite, the NDEBUG assertion-liveness probe, ASan strict — the ASan gate's first run found and fixed two real defects, registered 2026-12-12) plus CodeQL's semantic taint analysis as a reporting tier ([codeql.yml](../../../.github/workflows/codeql.yml); the SARIF upload stabilized 2026-12-13 — the earlier exit-code-2 environment gap closed, 33 consecutive green runs since). The unit tests cover happy paths across the suite (not just `test_core.c` — the full battery: 41/41 both feature sets, ctest 46/46). Fuzzing landed too (2026-12-18, [ADR-0090](../../decisions/proposed/ADR-0090-nightly-fuzzing-campaign-leg1.md)): the nightly campaign's leg 1 walks the text-visual stratum (`fuzz_edit_visual` — 100k bounded iterations, ASan+UBSan oracle, four invariants per input; 320k green iterations locally across three seeds before landing). The L8 gap is therefore narrower still: what remains is the campaign's SCOPE (one stratum of the text stack, not the whole API surface — the attacker-reachability ordering picks the next leg) and C's manual memory discipline itself. External review is still required for safety-critical use; the analyzer tier and the first fuzz leg are built and running.

---

## L9: Accessibility — AT-SPI2 bridge verified end-to-end with orca (v0.8); Windows/macOS still stubs

**Severity:** Medium — affects users with disabilities

**Partially resolved in v0.7 (Line 4):** `src/a11y_bridge_atspi.c` is a real AT-SPI2 adapter (ATK + atk-bridge provider path) behind `-DPX_A11Y_ATSPI`, adapting the stable v0.6 query-side contract — roles, states, names, values, and the announcement ring map onto an AtkObject mirror exported over D-Bus. Without the flag the bridge is an honest stub (no dependency, no regression). Known limits, recorded in the bridge source: values ride in the accessible description until a value-carrying AtkObject subclass exists; region objects materialize on focus; the app must call flush() regularly (the flush pumps the bridge's D-Bus traffic); detach leaves the application registered on the accessibility bus until process exit (the GTK exit semantic — atk-bridge's own cleanup path is unsafe for non-GTK embedders with a live client, found by the orca run).

**RESOLVED in v0.8 (Cross-cutting A): the observed orca pass.** `scripts/verify_orca_e2e.sh` + `examples/a11y_orca_demo.c` are the end-to-end harness: XTEST keys → Xvfb → the x11 backend → `px_app_run`'s focus ring (derived from the AFFORDS edges, ADR-0020) → `on_focus` → the a11y query side → the bridge mirror → atk-bridge → D-Bus → orca → the `SPEECH OUTPUT` lines in its debug log — asserted against the app's own stdout trace (the semantic ground truth). The observed pass (orca 48.1, at-spi2-core 2.56, Xvfb, Debian 13, 2026-08-30): the window, every later focus move (three, with values), and both activation announcements are spoken; the first focus move is documented as racing client attachment. The pass drove twelve rounds of real fixes into the bridge — the AtkUtil root provider, the D-Bus pump, the frame/active-window projection, the mirror subclass, per-region objects, the announcement signal, the focus-gated materialization, the defunct teardown — each annotated in the source; a compile probe cannot see any of them, which is exactly why the observed pass was the roadmap's success criterion. The conditions ledger row flips to ready.

**Still open:**

- **Windows (UIAutomation) and macOS (NSAccessibility)** remain stubs — they follow the same adapter pattern as the now-proven AT-SPI2 shape.

**Implication (narrowed):** a Planex app built with the flag on Linux is **navigable by AT-SPI2 clients — verified**, not claimed: orca reads the graph-derived focus ring and the announcements on x11, and the harness is in-repo and re-runnable. What remains platform-conditional is the same bridge on Windows/macOS, not the Linux claim.

---

## L10: Single-maintainer bus factor

**Severity:** High — affects long-term sustainability

As of v0.1.0, Planex is a single-maintainer project. The author holds the full design context in his head; the ADRs and matrix attempt to externalize that, but no second maintainer exists who could continue the project if the original author stops.

This is acknowledged but not currently a priority. The pre-1.0 research phase is not the right time to recruit co-maintainers.

---

## L11: Timing-delay interaction composites and the intent gradient are not abstracted

**Severity:** Medium — affects time-composite interactions (tooltips, resize handles); Low — the hover/drag core this entry used to carry

**Partially closed in v0.7** ([ADR-0018](../../decisions/accepted/ADR-0018-interaction-process-promotion.md)): multi-frame interaction processes ARE now abstracted — `px_interaction` (begin → sample* → commit|cancel, inert hot path, transitions-only bridges) is the canonical 7th abstraction, and hover/drag/pressed/reorder patterns are cleanly expressible (corpus Category D re-score: 0/15 → 7/15 clean). What remains under this L-number, per the corpus groundings P31/P35:

- **Timing-delay composites** (P31 tooltip-with-delay; ~~P35 resize handle~~ — P35 closed v0.10.4 by ADR-0085's `resize_panel.c`: the handle AFFORDS the process, the solver bounds the outcome, no timing hack in sight): hover is a clean region query and drag is a clean process, but *composing* P31's hover-with-delay still needs `on_tick` timing hacks — the time dimension the abstraction set does not compose declaratively.
- **The intent gradient** (the original core of this entry): all mainstream UI libraries — including Planex — model intent as **discrete acts** (or, since v0.7, bounded processes with outcomes). The **continuous gradient of intent** that real users experience (approach → potential → decided → executing → retracting) remains unexpressed.

Concrete consequences:

- **Hover/drag bugs are hard to test.** There is no way to assert "at frame N during the hover-in transition, the button color should be X". Only the discrete end states (hover/not-hover) are expressible.
- **Bugs in hover/drag leak downstream.** Because UI layer cannot catch them, they surface as user-reported issues, not as test failures.
- **Confirmation dialogs are a hack for missing intent gradient.** They exist because the UI cannot express "the user's intent is at 70% — they want to do this but aren't fully committed". So the system forces a discrete yes/no.
- **"Undo" buttons are a hack for missing retraction phase.** They exist because once intent is committed (discrete), the only way to roll back is a separate action — not a natural decay of intent strength.

This is not unique to Planex. It is shared by React, Vue, SwiftUI, Flutter, Qt, GTK, Dear ImGui — all descend from the DOM/ event model inherited from 1995 web specs.

Planex's Closure uses five discrete Intent kinds (`PX_INTENT_ASSERT/REQUEST/PROMISE/DECLARE/EXPRESS`), inherited from Winograd/Flores speech-act theory. This is the same simplification — intent is treated as a discrete act, not a continuous process. <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; historical migration record) -->

**Implication (narrowed):** hover/drag processes are now unit-testable (deterministic scripts against `px_interaction`, as both demos and `test_interaction_process.c` do). Timing-delay composites and intent-strength expressions remain test-hostile.

**Status:** See [continuous-intent-speculation.md](../speculation/continuous-intent-speculation.md) for the future-research marker. Planex does not currently commit to fixing this — it is documented as a known shared blind spot of all UI libraries.

**Decision criteria for future action:**
- Move from "document" to "implement partial" if multiple users report hover/drag test bugs as a pain point.
- Move from "partial" to "full continuous intent" only if there is evidence that "process" alone isn't enough — users need to express intent strength, not just record interactions.

---

## L12: Multi-touch, scroll-position, and gesture recognition are not abstracted

**Severity:** ~~High — affects 15/68 common UI patterns~~ **Partially closed in v0.7 (promoted).** [ADR-0018](../../decisions/accepted/ADR-0018-interaction-process-promotion.md) promoted the interaction process (`px_interaction`) and [ADR-0017](../../decisions/accepted/ADR-0017-intent-compilation-promotion.md) promoted intent compilation (`px_region`/AFFORDS/`px_afford_compile`) to canonical abstractions. The ADR-0006 evidence protocol completed end to end: `hover_drag_4abs.c` measured the Estimate hack, ADR-0016 landed the Option-B prototype in v0.6, and the v0.7 promotions landed on real-application evidence (`examples/palette_afford.c` — zero raw-coordinate callbacks).

Per the v0.7 corpus re-score: **7/15 continuous/transient interaction patterns are cleanly expressible** (P24–P28, P32, P36) with the 7-abstraction set. The patterns still grounded to this L-number:

- Swipe gesture (P29: ⚠️ derivable from trajectory measures, but the touch input channel is NG-6)
- Pinch-to-zoom (P30: ❌ simultaneous trajectories + cross-process arbitration missing)
- Infinite scroll / scroll position (**P34/P38: ✅ retired in v0.9** — ADR-0031's wheel-compile form: the wheel routes through the graph to an app-owned offset Estimate; `scroll_list.c` is the evidence example. The framework still owns no scroll abstraction — the position is app state by design; what closed was the ROUTING debt, not a scroll-widget question)

What remains for these: touch input (NG-6), multi-process arbitration, and a gesture recognizer stack — all recorded as future decisions, not commitments.
- Autocomplete suggestions (forced — async list + temporary selection)

**Root cause:** These patterns involve *continuous processes* — they have time dimension (like Estimate), can be cancelled (like Closure), but are NOT persistent state and NOT discrete intent. Forcing them into Estimate is semantically wrong — Estimate is "state with time + uncertainty", not "high-frequency transient input stream."

This validates `continuous-intent-speculation.md`: intent is modeled as discrete events, but real interaction is continuous.

**Status:** **PARTIALLY RESOLVED (prototype).** `px_interaction` exists in [`src/interaction.c` ↔ retired at 32d520f](https://github.com/oldaying/Planex/blob/32d520f/src/interaction.c) with 27 CI assertions (`tests/test_interaction_process.c` (`../../../tests/test_interaction_process.c`, in the archive tag)), including the inertness invariant (samples fire no observers and no perceptions). The boundary-closing demo `examples/hover_drag_interaction.c` (`../../../examples/hover_drag_interaction.c`, in the archive tag) implements the same list-reorder scenario as `hover_drag_4abs.c` with 5 of 7 HACKs retired and 2 estimate-writes total (vs O(events)). What remains open: multi-touch/pointer routing (NG-6 stands), the intent gradient (Option C, speculative), Category D re-scoring, and canonical promotion (separate ADR passing the ADR-0011 admission bar).

**Decision:** See [ADR-0006](../../decisions/accepted/ADR-0006-continuous-interaction-deferred.md) for the v0.x deferral and [ADR-0016](../../decisions/proposed/ADR-0016-interaction-prototype-option-b.md) for the v0.6 prototype.

**Status in roadmap matrix:** Not tracked (would be a 6th row if promoted).

---

## L13: Feedback / Closed-loop coupling — RESOLVED in v0.4 (ADR-0008)

**Severity:** Resolved — was a gap in v0.3, closed by `px_loop` in v0.4

**History**: Per [ADR-0007](../../decisions/accepted/ADR-0007-essence-derivation-v2-revision.md) and [essence-derivation-v2.md](../history/essence-derivation-v2.md), v0.3 surfaced Feedback / closed-loop coupling as a 5th essence category — distinct from State / Communication / Presentation / Relational ontology. v0.3 implemented this loop only **implicitly** via Closure+Perception (application code manually called `px_perception_invoke_for_estimate()` after `px_closure_trigger()`).

**Resolution (v0.4, ADR-0008)**: New `px_loop` abstraction makes the loop first-class. Planex can now:
- audit which perception fired after which trigger
- interrupt the loop (pause/resume for batch updates, modal blocking)
- replay trigger→perception sequences (testing, debugging)
- detect breakdown (perception failed to fire leaves `perception_invoked=false` in audit)

13 tests in `tests/test_feedback.c` validate the API.

**Known v0.4 limitation**: `px_loop` uses `px_perception_invoke_all()` (invokes all registered perceptions, not just the loop's). Future v0.5+ should add `px_perception_invoke(p)` to scope this.

**Status in roadmap matrix:** Feedback row — Theory ✅, Proof ✅, Engineering ✅, Docs ✅.

---

## L14: Deferred essence candidates — acknowledged but not implemented

**Severity:** Low for current users; High for essence-claim honesty

Per [ADR-0007](../../decisions/accepted/ADR-0007-essence-derivation-v2-revision.md) and [essence-derivation-v2.md](../history/essence-derivation-v2.md), the 6-tradition literature survey surfaced **4 essence categories** that Planex does NOT implement. These are not engineering conveniences — they are documented essence claims from philosophy and HCI traditions:

### D1. Embodiment (Dourish, 2001)

UI's essence includes the **embodiment relation** — meaning emerges through engaged interaction, not pre-encoded by designers. UI is not an independent artefact but an extension of embodied action.

- **Why deferred**: requires giving up "UI as independent artefact" premise, which is foundational to Planex's current API (Estimates, Closures, Perceptions all exist independently of actor)
- **Source**: research/reports/05-phenomenology.md §5 (Dourish)

### D2. Situatedness (Suchman, 1987)

Action is situated — plans are post-hoc rationalizations, not action generators. UI cannot preset user flows.

- **Why deferred**: contradicts use-case-driven design, which Planex's Closure (typed intent) implicitly assumes
- **Source**: research/reports/05-phenomenology.md §3 (Suchman)

### D3. Affordance-as-relation (Gibson, original 1979)

Affordance is a relation between world and actor, not a property. UI's essence includes "what actions the actor can take" — which requires actor presence in the API.

- **Partially addressed in v0.7** ([ADR-0017](../../decisions/accepted/ADR-0017-intent-compilation-promotion.md)): AFFORDS edges are now load-bearing — they drive interaction routing (`px_afford_compile` + `intent_graph`), so affordance-as-relation is implemented *between artifacts* (region affords closure). The actor-present half of Gibson's claim remains deferred: the edges carry no actor, so affordances cannot differ per user or per role.
- **Why the remainder is deferred**: adding actor-to-thing relations (a `px_actor` endpoint or 3-place AFFORDS via `px_declare_for`) would be a major API revision with no current use-case pressure
- **Source**: research/reports/05-phenomenology.md §7 (Gibson)

### D4. Breakdown (Heidegger-Winograd/Flores, 1986)

UI's essence includes the moment of breakdown — when the tool becomes present-at-hand. This is when the user notices the UI itself (an error, a confusion, a surprise).

- **Adjudicated (2026-12-07, [ADR-0048](../../decisions/accepted/ADR-0048-adr-0009-disposition.md))**: the essence claim is retired. `px_breakdown` ships as design rationale (the v3 API, ADR-0009 D1–D3 standing), and the four canonical classes are derived (impasse × validity) protocol positions of the uptake protocol (the conversation kernel's taxonomy battery, ADR-0042) — not an essence category. The deferred-candidate list drops to three.
- **Why deferred (the historical record)**: requires a notion of "normal flow" vs "interrupted flow" that Planex's current abstractions don't express
- **Source**: research/reports/05-phenomenology.md §1 (Heidegger), §2 (Winograd/Flores)

### Why these are deferred, not dismissed

Per essence-driven principle (ADR-0007): **a deferred essence candidate must remain acknowledged**. If Planex silently drops them, it commits the same over-claim that v2 corrected. Future revisions should pick these up when use cases demand, not when completeness anxiety demands.

**Decision:** ADR-0007 acknowledges these as deferred essence. No implementation is planned until use-case pressure demands. 2026-12-07 update ([ADR-0048](../../decisions/accepted/ADR-0048-adr-0009-disposition.md)): Breakdown (D4) is adjudicated OUT of the candidate list — a derived protocol position, not an essence category; the remaining candidates are Embodiment (D1), Situatedness (D2), and Affordance-as-relation's actor half (D3).

---

## L15: Intent compilation gaps — ~~no keyboard affordances~~ (L15a retired) ; ~~drag-begin does not afford-route~~ (L15b retired)

**Severity:** ~~Medium for keyboard users; Low for drag-heavy apps~~ — **RESOLVED in full (v0.8).** L15a retired by [ADR-0020](../../decisions/accepted/ADR-0020-v08-keyboard-channel.md); L15b retired by [ADR-0021](../../decisions/accepted/ADR-0021-v08-drag-begin-afford.md). Both scoped gaps were recorded at promotion time (v0.7, ADR-0017/0018) and kept here so the corpus of "not done yet" stays complete.

Two scoped gaps recorded by the promotion ADRs' Known-issues sections, kept here so the corpus of "not done yet" stays complete:

### L15a. No keyboard affordances — RESOLVED in v0.8 (ADR-0020)

The keyboard channel now rides the same AFFORDS graph: the focus ring is **derived** (a region is focusable iff it affords at least one closure; ring order is creation order — v0.9, [ADR-0034](../../decisions/proposed/ADR-0034-keyboard-process-form.md): membership widened to a closure OR a process, so process-only regions are Tab stops too), `px_afford_focus_first/next/prev` are pure ring queries, and `px_afford_compile_focus` compiles an activation on the focused region into a `px_key_intent` (label embedded — the same value contract as the pointer channel). `px_app_run` walks the ring on Tab/Shift-Tab (reporting moves through the optional `on_focus` label callback) and compiles Enter/Space through the same dispatch path as a pointer-down. Corpus P61 re-scored ⚠️ → ✅ (39/23/6). What remains honestly unmodeled: arrow-key traversal among regions (arrow **adjustment** is modeled since ADR-0034 — but moving focus itself between sibling regions by arrows is not), shortcuts, and per-region activation keys (the Enter/Space set is a constant, not affordance data) — recorded in ADR-0020 CAVEATS.

### L15b. The drag-begin seam — RESOLVED in v0.8 (ADR-0021)

The begin step now resolves through the afford graph: an AFFORDS edge targeting a `px_interaction` makes a region draggable, `px_afford_compile_process` compiles a pointer-down to the process (a `px_drag_intent` payload, label embedded — the same value contract), and `px_app_run` routes the whole gesture (down = reset + begin + press sample; moves sample the inert trajectory; the release commits). Drag-ability is queryable graph data (`px_region_affords_process`), and the a11y projection derives `PX_A11Y_STATE_DRAGGABLE` from it. Dual-form regions (a closure AND a process) resolve the down to the process — the press is ambiguous, the trajectory arbitrates: a tap is a small-displacement commit that re-enters through the closure form (`designer_tools.c` demonstrates both paths on one region). The second drag on the same process works (`px_interaction_reset` — the edge points at a stable target). What remains honestly unmodeled: ~~keyboard process-activation (arrow-key adjustment — process-only regions stay off the focus ring)~~ — **discharged in v0.9** ([ADR-0034](../../decisions/proposed/ADR-0034-keyboard-process-form.md): `px_afford_compile_focus_process` compiles arrows through the focus to the same process; the widened focus ring carries the process-only regions) — and drop semantics remain the commit hook's business by design (the framework delivers the trajectory + outcome, not the interpretation) — recorded in ADR-0021 CAVEATS. <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; historical migration record) -->

---

## L16: The raw-coordinate routing surface is a declared transition state (v0.8, ADR-0022)

**Severity:** Low — doctrine, not mechanism. The v0.8 Line 3 adjudication (ADR-0022) decided the dual-path question: **explicit keep, declared**. The afford graph is the canonical routing surface for every event class it serves (pointer discrete + continuous, keyboard focus + activation, keyboard adjustment — ADR-0017/0021/0020/0034); the raw callbacks (`on_click`, `on_mouse_move`, `on_mouse_up`, `on_wheel`, `on_key`, `on_ime_commit`) remain, in two declared roles: **(a) the fallback** for graph-served classes — a press the graph does not resolve, a key that compiles to nothing, a wheel over no estimate-receiving region (v0.9, ADR-0031: the wheel channel gained its compile form, `px_afford_compile_wheel` + the `on_wheel_intent` hook, and `on_wheel` retired to the fallback role per the retirement conditions; ADR-0034: the arrow quartet gained the keyboard process form, `px_afford_compile_focus_process`, and arrows retired to the fallback role — `on_key` fires when focus affords no process) — the graph answers what it knows about declared regions; the app stays sovereign over the undeclared, and **(b) the only surface** for classes with no compile form: shortcuts and text keys (the full key-table design is the named precondition), and IME commit.

This is a declared state, not a silent default: ADR-0022 records the evidence census (event-class table; of 25 examples, 2 route through the graph — the evidence apps with `on_click` NULL by design — 2 windowed apps stay raw with recorded reasons, and 3 event classes have no compile form), the **per-callback retirement conditions** (a callback retires to the deprecation registry only when a compile form exists AND a real example routes that class through the graph AND the corpus re-score supports it), and the **drift guard**: no new event class may ship raw-only — it must land with a compile form or a ledger row naming the gap. The nearest retirement candidates are `on_mouse_up` and the drag-begin use of `on_mouse_move` (the compile form has existed since ADR-0021); the wheel channel's debt was retired in v0.9 (ADR-0031 met all three retirement conditions in one commit: compile form, `scroll_list.c` routing wheel events through the graph, corpus re-score). The census is a snapshot dated 2026-08-30, recomputed 2026-12-04 by the ADR-0031 PR (which lands a new example and a compile form), and recomputed again 2026-12-04 by the ADR-0034 landing (the "Keyboard — everything else" row splits: arrows gain the keyboard process form and `designer_tools.c` routes them through the graph — 29 examples, 4 routing through the graph) — the standing raw-only remainder: shortcuts, text keys, and IME commit.

---

## How to read this document

If you're evaluating Planex for a use case:

- **Embedded device with simple UI:** L6, L8 may matter. L1 (Phase 2) was resolved in v0.5.
- **Desktop tool / research prototype:** Most limitations are tolerable.
- **Production system needing long-term support:** L10 is a hard blocker.
- **Safety-critical system:** L8 is a hard blocker.
- **Accessibility-required application:** L9 is a hard blocker.
- **Performance-critical (high-DPI, 4K+):** L6 may matter.
- **Heavy hover/drag/focus interaction:** L11 means you'll have to write integration tests manually; UI-layer unit tests for these interactions are not possible yet.
- **Need real-time perception-driven rendering:** L1 Phase 2 landed in v0.5 — perceptions now auto-invoke when their source estimates change. No manual invocation needed in application code (manual invoke ops remain as diagnostic seams for testing/debugging).

This document is the canonical answer to "is Planex ready for X?" questions. If a limitation is not listed here, please file an issue.
