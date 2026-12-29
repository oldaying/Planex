# Acta vs the mainstream GUI libraries vs the legacy Planex — the multi-dimensional comparison

> **Status**: Research record, frozen at its date (2026-12-27). Comparative notes, filed per the research charter (investigative, dated, frozen; registers no decision). It answers the commissioning question: "how does the Acta kernel differ from the mainstream GUI libraries and from this project's own legacy surface — compare on every dimension."
>
> Method: the Acta column is read off [acta.h](https://github.com/oldaying/Planex/blob/76db42f/include/planex/acta.h) and pinned by [test_acta.c](https://github.com/oldaying/Planex/blob/76db42f/tests/test_acta.c) (53 laws). The legacy column is read off the shipped v0.10.9 surface (the archived `planex.h`, tag `legacy-band-kernel-2026-12-28`) and its ADRs (0094/0095). The mainstream columns are general engineering knowledge of the libraries' published architectures, at the same grain the 2026-12-25 excavation used for its six-stratum check; they are **[unverified-this-pass]** by the repo's ledger convention and are carried as orientation, not as load-bearing evidence. Where a mainstream entry is uncertain, it says so.

## The dimensions

| Dimension | Acta (v9) | Legacy Planex (v0.10.9) | React | SwiftUI | Flutter | Qt | Dear ImGui | Elm |
|---|---|---|---|---|---|---|---|---|
| The medium | an append-only ledger of acts; state ≡ fold | a band of intent entries under a seven-abstraction face | component state + stores | view structs + property wrappers | widget tree + state objects | QObject tree + properties | caller's plain data | one model value |
| Kernel-level undo | cursor motion; truncates the tail; machines/promises fold back for free | cursor + snapshot paths (unified ADR-0095 Leg A) | none (app-level) | app UndoManager | none | QUndoStack (command/inverse pairs) | manual | app-level (message log) |
| Time model | ONE clock: identity ≡ instant; wall time display-only | Seq + wall_ms (wall demoted to display-only) | wall clock in effects | wall clock in tasks | wall clock in tickers | wall clock in timers | wall clock per frame | message order (discrete) |
| Continuous state | behaviors: pure functions of the tick, entry-free until commit | M3 behaviors/events on Estimate | animation values in state | animatable modifiers | controller values | QVariant animations | interpolated values | none (their own farewell-to-FRP choice) |
| Propagation audit | trace readout in every frame entry: {nodes, added, removed, changed, depth, sampled} | loop.step counters (ledger-first-class, M4) | VDOM diff (internal, unaudited) | diffing (internal) | element diff (internal) | signal dispatch (unaudited) | none (recompute all) | none visible (update function) |
| Presentation identity | path-stable typed tree; hit → typed command | regions + AFFORDS graph + typed command pilot (M5) | key-based reconciliation | identity by structural diff | key-based reconciliation | object pointers | none (no retained identity) | vdom keys |
| One render, many channels | one canonical serialization; every channel drains the same bytes | M5 serializer unification (a11y node scalar) | HTML DOM + parallel a11y tree | view + derived a11y | widget tree + semantics tree (parallel) | widgets + separate a11y | draw list + separate a11y (if any) | HTML + ports |
| Machine promises | protocol entries; closure by justification pointer; undo-correct | promise/declare/fail triad (M7) | async/await + state flags | tasks + state flags | futures + state flags | signals + state flags | manual | commands + subscriptions |
| Human constants in kernel | one cited config; LOD ladder derives from it | V6_PHYSICS (M8, cited) | none | none (guideline-level only) | none | none | none | none |
| Determinism / replay | master law: identical scripts → identical dumps | 113-law battery; wall excluded | not kernel-guaranteed | not kernel-guaranteed | not kernel-guaranteed | not kernel-guaranteed | frame-local determinism only | deterministic update (the closest kin) |
| Dependencies / scale | zero deps; ~40 API functions; 4 source files | zero deps; 194 symbols; 33 source files | framework | OS framework | framework | framework | library, C++ | language + framework |
| What the kernel does NOT do | pixels, windows, shaping, IME (registered legs) | everything through the legacy face (the full plane-3 tree) | — | — | — | — | — | — |

## The three differences that matter

**1. Where the audit lives.** Every mainstream library answers "what changed and why" with an internal mechanism (a diff, a signal graph, a rebuild) that the application cannot query. Acta's answer is an *entry in the same ledger as everything else* — the trace readout is data, folded like any other data. This is the R3 requirement made architectural: propagation that cannot be audited is propagation the medium cannot vouch for. The closest mainstream analogue is Elm's deterministic update, which shares the fold discipline but exposes no per-frame repair readout.

**2. What survives undo.** In every mainstream library, undo is an application feature (a command stack, a state snapshot) layered over the framework, and the framework's own machinery — animation phases, async promise states, focus machines — does not travel back with it. In Acta, undo is a cursor on the shared medium, and *everything derived from the medium folds back with it*: behavior-machine states, promise open/closed positions, the visible present. There is no second bookkeeping to keep consistent, which is why the kernel needs no inverse functions at all.

**3. What a click is.** Mainstream input is coordinates + event handlers bound at build time; identity is a reconciliation detail (keys). In Acta the presentation tree is the typed, path-stable record of what was shown, a hit compiles to a command on a named object, and the command is an entry the next state justifies itself by. The click joins the conversation instead of triggering a callback — the Genera lineage's core idea, which no mainstream kernel stratum implements (the excavation's finding, unchanged by this pass).

## Versus the legacy Planex specifically

The legacy surface and Acta share the medium (an append-only record) and, since ADR-0095, the eight mechanisms. The differences:

1. **The face.** 194 Path C symbols (Estimate/Relation/Closure/…) versus ~40 law-shaped functions; the seven abstractions are a 60-year-old paradigm's vocabulary, the eight laws are the essence derivation's output. Acta is the route's claim that the derivation, not the lineage, should be the door.
2. **Three unifications.** One clock where the band kept two notions (Seq as identity, wall_ms demoted but distinct); machine and promise states as folds where the surface kept object fields; one serializer per frame where the surface unified only the a11y scalar. Each removes a class of drift the legacy design had to test against.
3. **What each cannot do (today).** Legacy cannot offer kernel-level promise undo or a tree-scoped serializer without its own ADR-0095 legs growing; Acta cannot yet reach a window, a font, or an IME — the entire plane-3 capability set lives in the legacy tree until the backend leg lands. The comparison is honest only with both rows visible.

## Reading the table honestly

The mainstream columns are orientation: they summarize published architectures at the grain a design decision needs, and they are marked unverified-this-pass per the ledger convention. The Acta column is pinned by the battery; the legacy column by its ADRs. Where the table says "none," it means "not a kernel-stratum mechanism" — every one of these libraries is a mature, production-proven system whose omissions are engineering trade-offs, not oversights; Acta's bet is that the medium-first shape is worth those trade-offs' price.
