# Frequently Asked Questions

> **Applies to**: v0.28.2 — the world kernel. Short answers; each one links
> to the document that carries the full claim. The retired line's FAQ is kept
> in [`concepts/history/faq-legacy-line.md`](concepts/history/faq-legacy-line.md).

### Q: What is Planex?

A **research project**. Its core is UI essence derivation taken as the first
principle: it asks *what a UI is* and *how to do UI*, and explores — through a
GUI library held to that essence — whether such a library is possible. The
library is the proof instrument, not a product
([the research charter, ADR-0131](decisions/proposed/ADR-0131-the-research-charter.md);
the one-page orientation is [`concepts/canonical/intent.md`](concepts/canonical/intent.md)).

### Q: What does "UI essence derivation" mean here?

The answer starts from a primary definition, not from a feature list: the HCI
founding textbook defines the interface as *all the mechanisms of a
communicative dialogue* — both sides have access to the stream of symbols, each
can interrupt, query and correct (Card, Moran & Newell, 1983, §1.1). Every
mechanism in the kernel is then admitted only by passing four gates: default
refusal (what breaks without it), essence necessity, the exclusivity argument
(why it and not the alternatives), and evidence-chain discipline. The result is
one formula — `display = settle(fold(committed prefix ++ provisional suffix)),
within budget` — and eight laws ([the world route](concepts/canonical/2026-12-27-world-route.md)).
"Derivation" is used with the honesty the project's own history taught it
([the v4 audit](concepts/history/essence-derivation-v4-clean.md)): forward, gated,
and carrying its refutation criteria.

### Q: What is a "law"?

A mechanism that passed the four gates and is pinned by the battery: L1 Tick,
L2 world (the ledger, the cursor, the fold), L3 Behavior, L4 Trace, L5 Present,
L6 Act, L7 Protocol, L8 Constants. Each law's ADR carries its alternatives table
— the designs it eliminated and why — and each is a group in
[`world.h`](../include/planex/world.h) marked `[L1]..[L8]`.

### Q: Why C? Why not Rust/Zig/C++?

Because the instrument should be readable by the widest audience and buildable
everywhere: the kernel is portable C17 with zero dependencies (libc only — not
even `-lm`), verified on Linux, Windows (MSVC `/WX`) and macOS, under the
sanitizers, with the law battery green on three compilers. A proof instrument
that needs a toolchain to be believed is a weaker instrument.

### Q: Why not use callbacks like every other UI library?

Because a callback cannot be replayed, undone, or audited. On the world kernel
a click is a *typed command on a named object* (`world_command(a, "/path",
"activate", x, y)`, L6) and its effect is an entry that cites the command
(`world_commit(..., &cmd, ...)`). State is the fold of the ledger, so undo is a
cursor motion (`world_undo`) that rolls the command, the behavior machine's
phase and the machine promises back together — no inverse-operation bookkeeping.

### Q: How is Planex different from Dear ImGui (immediate mode)?

Immediate mode redraws from application state every frame and keeps no record
of what happened; Planex keeps the record first — state is *defined* as the fold
of the visible prefix (`world_fold`), and the frame is a projection settled from
it. "Why did it become this?" has exactly one answer: `world_why`.

### Q: How is Planex different from retained-mode toolkits (Qt, GTK, SwiftUI)?

Those widgets own their state; here nothing owns state — the ledger does.
A frame is declared (`world_frame_begin` … `world_frame_end`), and every
channel — pixels (`world_raster_*`), the semantics snapshot (`world_semantics`),
the dump — is a projection of the same committed bytes (L5).

### Q: How do I undo and redo?

`world_can_undo` / `world_undo`, `world_can_redo` / `world_redo` — one cursor
over one history. A new act after an undo truncates the unconfirmed tail: one
history, never two. The recipe is in
[`how-to/undo-and-redo.md`](how-to/undo-and-redo.md).

### Q: Where is layout? Constraint solving?

Not in the shipping tree. A frame declares its visuals with explicit rects
(`world_node_rect`); the damage readout answers *where* changed (L4). A solver
would be admitted only through the four gates — the burden is to show what
breaks without it. The retired line's solver left with that line
([ADR-0098](decisions/proposed/ADR-0098-removal-leg-legacy-line-retires.md)).

### Q: Is Planex production-ready?

No, and it is not trying to be. It is a research project's instrument
(non-goal NG-2, no general-purpose UI library; NG-5, no widget set). What *is*
true: the kernel builds and its 315-law battery, 58 mutants, fault battery and
fuzz campaign run green on three CI platforms, and the consumer tours are
verified against real X servers and a real D-Bus
([`reference/testing.md`](reference/testing.md)).

### Q: Does Planex support GPU rendering?

No. The pixel channel is a deterministic software raster with a byte-exact BMP;
the scaled raster and MIT-SHM delivery exist and are golden-verified (the
density tour), while GPU paths and the flip model are registered in
[`concepts/state/limitations.md`](concepts/state/limitations.md) (A13).

### Q: Does Planex support mobile (iOS/Android)?

No — a declared non-goal
([`concepts/canonical/non-goals.md`](concepts/canonical/non-goals.md)). The
channel axiom is proven one channel at a time; pointer, keyboard, text, the
a11y bus are the channels the instrument has read back.

### Q: Where did Estimate, Closure, Relation and the seven abstractions go?

They belong to the retired band-kernel line, archived at the tag
`legacy-band-kernel-2026-12-28` ([ADR-0098](decisions/proposed/ADR-0098-removal-leg-legacy-line-retires.md)).
Their position papers are kept, superseded, in
[`concepts/history/`](concepts/history/); the shipping line's derivation is
[the world route](concepts/canonical/2026-12-27-world-route.md).

### Q: How can I verify the claims myself?

```bash
make test_world        # the 315-law battery — every law pinned
make fault_world       # every refusal path a scenario (run under ASan+UBSan in CI)
make check-examples    # the tours vs their committed goldens
scripts/check_live_line.sh --check   # the live docs describe the shipping line
```

Every claim in the docs is either checked by a gate or listed as not yet
earned in [`concepts/state/limitations.md`](concepts/state/limitations.md).
