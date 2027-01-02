# UPGRADING — Breaking-change migration guide (the legacy line — frozen record)

> **Status**: Frozen record — the retired band-kernel line's migration guide, moved from the repository root on 2027-01-02 (v0.27.1, [ADR-0134](../../decisions/proposed/ADR-0134-the-record-and-the-door.md)). The world line has recorded no breaking migration within the line; its retired symbols are in [`../../reference/deprecation-registry.md`](../../reference/deprecation-registry.md). Content below carried verbatim; links were re-based when the file moved.

> **Applies to**: Planex v0.4 → v4 onward. Single canonical registry for
> breaking changes that require existing callers to update their code.
>
> **Companion documents**:
> - [`CHANGELOG`](../../../docs/changelog.md) — the raw commit-level history
>   (every change, breaking or not). UPGRADING is the curated subset.
> - [`docs/reference/deprecation-registry.md`](../../../docs/reference/deprecation-registry.md) —
>   API-level retirements (deprecated, removed, diagnostic seam). UPGRADING
>   covers breaking *migration paths*, deprecation-registry covers
>   *individual symbol lifecycle*.
> - [`docs/concepts/state/versioning.md`](../../../docs/concepts/state/versioning.md) —
>   version-numbering policy and ABI-stability rules.
>
> **Research basis**: lwIP `UPGRADING` file —
> <https://git.savannah.gnu.org/cgit/lwip.git/tree/UPGRADING>. lwIP splits
> `CHANGELOG` (raw, every commit) from `UPGRADING` (curated, breaking
> changes only, grouped by `++ Application changes:` / `++ Port changes:`
> / `++ Repository changes:`). Planex adopts the same split with three
> Planex-specific sub-sections: `++ API changes:` / `++ Internal changes:`
> / `++ Build changes:`.

---

## Purpose

This file answers the question every upgrader asks first: *"I am on
version X, what do I need to change in my code to use version Y?"*

The answer is *not* in the changelog — the changelog is the raw commit
log, useful for understanding what happened but not for migration. The
deprecation-registry answers a different question ("this symbol I'm
calling is gone, what replaces it?"); UPGRADING answers the higher-level
question ("my build broke after upgrading, what's the systematic migration
path?").

UPGRADING is the **curated, only-breaking-changes** subset. Entries are
grouped by version and by impact category. Non-breaking changes belong in
the changelog, not here.

---

## Three impact categories (per version)

Every version that introduces a breaking change is one section. Within
each section, entries are grouped by three sub-categories, in this order:

### `++ API changes:`

Breaking changes to the public C API surface — function signatures,
struct layouts, enum values, header paths, ABI-affecting changes.

Examples: a function gained a new required parameter; a struct's member
ordering changed; a header file moved from `include/planex/v0/foo.h` to
`include/planex/v4/foo.h`.

### `++ Internal changes:`

Breaking changes to internal structure that affect contributors (not
end-users) — directory layout renames, internal helper renames, internal
data structure changes that show up in commit history but not in the
public API.

Examples: `src/estimates.c` renamed to `src/estimate.c`; internal
`px_estimate_internal_validate` renamed; `tests/` directory restructured.

### `++ Build changes:`

Breaking changes to the build system — CMake variables, target names,
required compiler version, dependency changes.

Examples: `cmake -DBUILD_SHARED_LIBS=ON` replaced by `cmake -DPLANEX_LINK=shared`;
minimum C standard bumped from C11 to C17; new required dependency on
`libfoo >= 1.2`.

---

## Entry format

```
- **[short-name-of-change]**: what changed (1 sentence)
  - Before: `code or call shape before`
  - After: `code or call shape after`
  - Why: 1 sentence (or "see ADR-NNNN")
  - Migration: concrete steps the caller must take
  - ADR: ADR-NNNN (link)
```

---

## Entries

### v0.21.0 (ADR-0117: the projection leg — the world presents itself)

- **[type-def-member]**: `world_type_def` gained the `present` fn (K5's form face) between `verbs` and `ctx`.
  - Before: `static const world_type_def d = {"rect", verbs, ctx};`
  - After: `static const world_type_def d = {"rect", verbs, present, ctx};` (a three-slot initializer compiles with a missing-field warning and binds the old third slot to `present` — an app passing a non-NULL `ctx` positionally MUST insert the `present` slot or its ctx becomes a function pointer)
  - Why: the type's table owns its verbs AND its face (the kernel owns no form); see [ADR-0117](../../../docs/decisions/proposed/ADR-0117-the-projection-leg.md)
  - Migration: insert `present` (or `NULL`) before `ctx` in every `world_type_def` initializer
  - ADR: [ADR-0117](../../../docs/decisions/proposed/ADR-0117-the-projection-leg.md)

### v0.20.0 (ADR-0115: the kernel takes its thesis's name — Acta becomes World)

- **[kernel-rename]**: the kernel type, prefix, files, and tours renamed `acta` → `world` (a mechanical map; no semantic change — the battery, mutants, and goldens verify nothing but names moved).
  - Before: `acta *a = acta_open("app"); acta_seq s = acta_commit(a, ...); acta_world_create(a, "rect", "...", ACTA_HUMAN);` and `#include "planex/acta.h"`
  - After: `world *a = world_open("app"); world_seq s = world_commit(a, ...); world_create(a, "rect", "...", WORLD_HUMAN);` and `#include "planex/world.h"`
  - Why: the name is the claim — after the world session (ADR-0114) the kernel IS a world; see [ADR-0115](../../../docs/decisions/proposed/ADR-0115-the-kernel-name-leg.md)
  - Migration: one ordered sed (applied to every call site — the repo's own examples are the complete consumer set):
    1. `acta.compact` → `world.epoch` (the epoch marker's kind — restore never parsed it)
    2. `acta_world_X` → `world_X` (K1's object ops collapse to their entry kinds: `world_create` commits `world.create`)
    3. `acta__world_X` (internal faces) → `world__X`
    4. `acta_X` → `world_X` (every remaining prefix; `ACTA_` constants → `WORLD_`; `test_acta`/`fuzz_acta`/`acta_world` (the tour) → `test_world`/`fuzz_world`/`world_session`)
    5. includes/paths: `planex/acta.h` → `planex/world.h`, `src/acta/` → `src/world/`
  - ADR: [ADR-0115](../../../docs/decisions/proposed/ADR-0115-the-kernel-name-leg.md)

### v0.18.3 (ADR-0113: the cocoa window leg — examples/build/CI only)

No API change. New example `examples/acta_window_cocoa.m` (ObjC; built only on macOS: CMake `COCOA_DEMOS` behind `if(APPLE)` with OBJC; the Makefile's `EXAMPLES_COCOA` under Darwin). New CI job `macos` (clang -Werror): the battery, the stdout tours, and the cocoa window golden + determinism. `check_build_sync` now counts `examples/*.m` and the COCOA lists.

### v0.18.2 (ADR-0112: the win32 window leg — examples/build only)

No API change. New example `examples/acta_window_win32.c` (built only on Windows: CMake `WIN32_DEMOS` behind `if(WIN32)`; the Makefile's `EXAMPLES_WIN32` builds under native Windows make — elsewhere inert). CI's windows job runs its golden + determinism check. `check_build_sync` now requires platform-gated lists to agree across both build systems.

### v0.18.1 (ADR-0111: the composite face — UTF-8 in, Latin-1 synthesized)

Behavioral, no API change. Text rendering reads UTF-8: one codepoint = one 8px cell (previously one BYTE = one cell, so multi-byte characters double-advanced); the Latin-1 accented block renders (base glyph + diacritic overlay); invalid sequences and unsupported codepoints draw nothing and advance one cell each. ASCII rendering is byte-identical. The battery grows to 144 laws (L5.27–L5.31); the mutation baseline to 15 (M15).

### v0.18.0 (ADR-0110: the frugal channel — regions, culling, the ladder)

Additive, with an ABI break: `acta_trace` grows `nregions` + `regions[8][4]` (recompile embedded consumers). New API: `acta_raster_render_lod(a, r, x, y, w, h, acta_lod)` (the ladder, wired — `w/h < 0` = whole canvas) and `int acta_raster_walked(const acta_raster *)` (the frugality probe). The frame payload's trace object gains `"regions":[[x,y,w,h],...]` beside `"damage"` (a new JSON key; nothing moved). The battery grows to 139 laws; the mutation baseline to 14 (M13 raster.c, M14 present.c).

### v0.17.1 (ADR-0109: the handle vocabulary — verification surface)

No API change. The fuzz campaign's vocabulary gains the protocol handle machinery (ops 14/15, invariant I9); `tests/fuzz_acta.c` stays out of tests/MANIFEST by design (the nightly is the trend gate).

### v0.17.0 (ADR-0108: the cursor-scoped readout)

Behavioral in the post-undo case only. New internals: per-frame signature tables (opaque; not an API). After an undo, the next frame's `trace.from`, the frame payload's `"from"`, and the frame entry's `just[0]` name the VISIBLE prefix's last frame (previously: the pre-undo build); `added/removed/changed` and the damage box describe the visible transition (a matching frame owes nothing; the box can be over-wide — repaint-safe). No-undo behavior is byte-identical. The battery grows to 129 laws (L4.12–L4.19); the mutation baseline to 12 (M12).

### v0.16.0 (ADR-0107: the certified checkpoint — the kernel vouches for a fold)

Additive. New API quartet in the law-2 memory group: `char *acta_checkpoint(const acta *a)` (the kernel-visible state digest; caller frees), `acta_seq acta_compact_k(acta *a, size_t keep, char **archive_out)` (compaction whose checkpoint is the kernel digest), `const char *acta_checkpoint_recorded(const acta *a)` (the epoch marker's text; borrowed like `acta_dump`'s buffer — copy it if you hold it across calls), `bool acta_checkpoint_certified(const acta *a)` (recompute vs. record; true right after `acta_compact_k`, false once the session commits past the folded state, re-true on undo back to the folded cursor). `acta_compact` is UNCHANGED (the caller-checkpoint form rides beside the kernel's). The battery grows to 121 laws (L2.42–L2.48); the mutation baseline to 11 (M11).

### v0.15.0 (ADR-0106: the damage leg — the readout's WHERE + the region render)

Additive. New API: `acta_raster_render_region(a, r, x, y, w, h)`; `acta_trace` gains `damage_x/y/w/h` + `has_damage` (recompile embedded consumers — the struct grew). The frame payload's trace object gains `"damage":[x,y,w,h]|null` (a new JSON key; nothing moved). The battery grows to 113 laws; the mutation baseline to 10 (M10).

### v0.14.2 (ADR-0105: the adopt leg — restored promises continue)

Additive. New API: `acta_protocol *acta_protocol_adopt(acta *a, acta_seq open_seq)` — wrap an already-committed `protocol.open` entry in a live handle (the restored-session continuation path). The battery grows to 104 laws (L7.8–L7.16); the mutation baseline to 9 (M9); the fuzz vocabulary gains the adopt op.

### v0.14.1 (ADR-0104: the closure-aware compaction guard)

No new API. Behavior: compaction may now fold a CLOSED promise's lifecycle (open + closure inside the window); a still-open or would-be-split promise still refuses. `acta_protocol_is_open` answers closed for a folded promise; `acta_protocol_complete`/`cancel` return 0 for it (nothing remains — the closure is in the archive). The battery grows to 95 laws; the mutation baseline to 8 (M8, the first protocol.c target).

### v0.14.0 (ADR-0103: the restore leg — persistence)

Additive, with ONE behavioral change at the gate (below). New API: `acta_restore(a, archive_text)` + the gate's text invariants.

#### `++ API changes:`

- **New: restore** (law 2's persistence half). `acta_restore(a, archive_text)` replays canonical dump lines through the single gate; returns the count restored or -1 (atomic refusal). Stitch compaction's segments in order, then the dump's lines after the epoch line, to rebuild a whole session. Machine-state folds survive (the typed header is rebuilt from the payload); mounts, behaviors, and protocol handles are re-created by the caller.
- **Behavioral: the gate's text invariants.** `acta_commit` now REFUSES kinds containing `|` or a newline, the kind `acta.compact` (reserved to the epoch marker), and payloads containing a newline — the dump must stay re-parseable (it is the persistence format). If your app used those shapes, rename the kinds / escape the payloads; the kernel's own writers never emitted them.
- The battery grows to 90 laws (L2.23–L2.37); the mutation baseline to 7 (M7); the fuzz campaign to 8 invariants (I8: the round-trip).

#### `++ Internal changes:`

- `src/acta/restore.c` joins the kernel (the parser + the replay); `acta_free_rec` is shared from core.c via `acta_internal.h` (internal face only — the public API is unchanged apart from `acta_restore`).

#### `++ Build changes:`

- `planex.pc` version 0.14.0; restore.c joins both build tracks (`make` / `cmake`), kept in sync by check_build_sync.

### v0.13.2 (ADR-0102: the window leg, leg 1 — X11)

No API change (the kernel is untouched; the window is an example-level consumer of the pixel channel).

#### `++ Build changes:`

- `examples/acta_window.c` builds where X11 exists: Makefile `EXAMPLES_WINDOWED` behind `pkg-config --exists x11` (`make window-examples`), CMake behind `find_package(X11)`. No X11 → a skip notice, never an error (Windows/MSVC stays green). CI (linux-cmake) installs `libx11-dev` + `xvfb` and runs the tour's golden under a raw `Xvfb :99`.

### v0.13.1 (ADR-0101: the fuzz campaign — verification surface)

No API change. New nightly tenant: `make fuzz_acta` (bounded, seeded, the twin-session oracle); `tests/fuzz_acta.c` is NOT in tests/MANIFEST by design.

### v0.13.0 (ADR-0100: the compaction leg — the ledger folds)

Additive; no existing call changes meaning. New API: `acta_compact(a, keep, checkpoint_json, archive_out)` + `acta_floor(a)`.

#### `++ API changes:`

- **New: compaction** (law 2's memory management). Fold the confirmed prefix into one `acta.compact` epoch marker; the caller's state checkpoint rides the marker's payload; the folded segment's canonical dump is handed to the caller (free() it) or explicitly declined. Seqs are never renumbered; `acta_at` on a folded seq returns the epoch; why-chains end at the epoch; the fold is the undo floor; live machines/protocols inside the window refuse the fold (-1).
- **Migration note for state folds**: after compaction your fold sees ONE `acta.compact` record where N entries were — restore from its `checkpoint` field on that record, fold the rest as before.
- The battery grows to 75 laws (L2.13–L2.22); the mutation baseline to 6 (M6).

#### `++ Internal changes:`

- The entry array is offset-addressed (`base`); all accessors re-based internally. No public struct changed size or meaning (`acta` stays opaque).
- `acta__machines_foldable`/`acta__protocols_foldable` internal faces (present.c/protocol.c) — the compaction guards.

#### `++ Build changes:`

- None: `planex.pc` version 0.13.0; no new sources (core.c/present.c/protocol.c grew in place).

### v0.12.0 (ADR-0099: the raster leg — the pixel channel)

Additive; no existing call changes meaning. New API group in [acta.h](https://github.com/oldaying/Planex/blob/76db42f/include/planex/acta.h): `acta_raster_new/free/width/height/render/pixel/write_bmp`. If your app wants pixels: build frames as before, then `acta_raster_render(a, r)` and (optionally) `acta_raster_write_bmp(r, path)`.

#### `++ API changes:`

- **New: the pixel channel** (law 5's display projection, ~8 functions). The declared-visuals law: a node paints a box iff it declared a rect (flag `bg`, default `#FFFFFF`), ink iff it declared rect AND text (flag `fg`, default `#000000`), the canvas clears to the root's `bg`; colors are `#RRGGBB` strings; containment matches `acta_hit`; tree order is paint order.
- **New example**: `examples/acta_pixels.c` (+ golden) joins `acta_counter`; the battery grows 53 → 63 laws (L5.9–L5.18).

#### `++ Internal changes:`

- `struct acta_node`'s layout moved from `src/acta/present.c` to `src/acta/acta_internal.h` (the pixel channel reads the committed frame's nodes; the public face stays opaque; `present.c` is still the only mutator). Kernel-internal only — no public-header change beyond the raster group.
- The 8x16 font table is ported byte-identical from the archive tag's `font.c` (public domain) into `src/acta/raster.c`.

#### `++ Build changes:`

- None: still `make` / `cmake -B build`; `planex.pc` version 0.12.0.

### v0.11.0 (ADR-0098: the removal leg — the legacy line retires)

The greenfield adoption completes: the Acta kernel is the whole tree. **If your code called the legacy `px_*` face, it does not compile against v0.11 — by design.** The archived tree at tag `legacy-band-kernel-2026-12-28` is the compatibility story: pin to it until the backend leg lands, or port.

#### `++ API changes:`

- **The seven-abstraction face and the band-kernel face are removed** (`planex.h`, `tape_kernel.h`, `src/act|meaning|present`). Every `px_*` and `px_tape_*` symbol is gone. The replacement is [acta.h](https://github.com/oldaying/Planex/blob/76db42f/include/planex/acta.h) — one header, eight laws, ~40 functions.
- **The vocabulary map** (concept → Acta mechanism):
  - Relation / Estimate (`px_declare`, `px_estimate_*`) → the ledger's kinds + `acta_fold` (derived state is a fold of the entries that justify it; the justification chain replaces the relation edge)
  - Closure (`px_closure_*`) → `acta_commit` + `acta_protocol_*` (the commitment protocol; closure by justification pointer)
  - Perception (`px_loop`, perceptions) → the trace readout (`acta_trace_last`, L4) — every frame's repair readout is an entry
  - Intent compilation (`px_afford_compile_*`, regions, AFFORDS) → `acta_command` + `acta_mount` (a click is a typed command on a named object; a mount is the declared affordance)
  - Undo (`px_undo_*`) → `acta_undo`/`acta_redo` (cursor motions; machines and promises fold back for free)
  - The kernel face (`px_tape_*`) → `acta_open`/`acta_commit`/`acta_fold`/`acta_dump` (the ledger IS the kernel now — no separate face)
- **Build**: link `planex::planex_lib` (unchanged target name); `find_package(planex 0.11)`; no optional dependencies exist anymore (no FreeType/HarfBuzz/fontconfig defines).

#### `++ Internal changes:`

- `tests/MANIFEST` names one suite (`test_acta`); the 41 legacy suites, the 113-law tape battery, the fuzz harness, and the completeness corpus test are archived with the tree they verified.
- The gate fleet contracted and inverted with its objects (ADR-0098's Decision section has the full ledger): the quarantine gate now FAILS on any resurrection of the retired paths.

#### `++ Build changes:`

- No `BACKEND=` flag, no backend matrix, no `PLANEX_HAVE_*` defines: `make` / `cmake -B build` build everything there is. <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; historical migration record) -->
- `make tape-battery`, `make tape-bench`, `make fuzz-edit-visual`, `make check-completeness`, `make check-plane-deps` no longer exist.

### Unreleased (the v0.9 kernel line)

Additive, with one behavior change for `intent_graph` apps. See ADR-0029
through ADR-0034 for the decisions.

#### `++ API changes:`

- **The tape-kernel face renames `v6_` → `px_tape_`** (ADR-0096):
  - Before: `v6_tape_init`, `v6_tape_fold`, `v6_p_send`, `V6Tape`, `V6Entry`, `V6_PHYSICS`, …
  - After: `px_tape_init`, `px_tape_fold`, `px_tape_proto_send`, `PXTape`, `PXTapeEntry`, `PX_TAPE_PHYSICS`, … <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; historical migration record) -->
  - Why: the `v6_` prefix was a temporary collision-avoidance measure against the quarantined `conv/tape/c` differential leg; ADR-0058 retired that leg and the prefix outlived its reason (a public face named after an internal prototype generation)
  - Migration (one sed, in this order):
    ```sh
    sed -i -e 's/\bv6_p_/px_tape_proto_/g' -e 's/\bv6_/px_tape_/g' \
           -e 's/\bV6Tape\b/PXTape/g' -e 's/\bV6\([A-Z]\)/PXTape\1/g' \
           -e 's/\bV6_/PX_TAPE_/g' -e 's/\bpx_tape_tape_/px_tape_/g' YOUR_SOURCES <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; historical migration record) -->
    ```
  - Scope: consumers of `include/planex/tape_kernel.h` only — `planex.h` (the seven-abstraction Stable surface) is byte-identical
  - ADR: [ADR-0096](../../../docs/decisions/proposed/ADR-0096-functional-names-retire-version-stamped-identifiers.md)

- **The focus ring widens — process-only regions become Tab stops** (ADR-0034):
  - Before: a region joined the derived focus ring only if it afforded at
    least one closure — a process-only region (an AFFORDS edge to a
    `px_interaction`, a slider) was invisible to Tab
  - After: membership is "a closure OR a process" — `intent_graph` apps
    see process-only regions inserted into the Tab walk, in creation order
  - Why: the keyboard channel compiles arrow adjustments through the focus
    (`px_afford_compile_focus_process`) — a region the keyboard can adjust
    is a region the ring must reach (ADR-0021 CAVEATS' recorded exclusion,
    discharged)
  - Migration: `intent_graph == NULL` apps are byte-identical;
    `intent_graph` apps that enumerated the old ring see new stops — no
    code change is required, Tab order simply includes the process-only
    regions now
  - ADR: [ADR-0034](../../../docs/decisions/proposed/ADR-0034-keyboard-process-form.md)

- **Arrow keys compile when `intent_graph` is set** (ADR-0034):
  - Before: every non-Tab, non-Enter/Space key reached `on_key`
  - After: an arrow key (`PX_KEY_UP/DOWN/LEFT/RIGHT` on `ev.key`) on a <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; historical migration record) -->
    focused process-affording region compiles to that process and no
    longer reaches `on_key`; every other key — and arrows on a focus
    that affords no process — reaches `on_key` unchanged
  - Migration: apps using arrows as shortcuts while a slider holds focus
    should read `px_interaction_phase` in their commit hooks (the compile
    fires the app's bridges); raw-arrow apps without process-affording
    focus regions are unchanged
  - ADR: [ADR-0034](../../../docs/decisions/proposed/ADR-0034-keyboard-process-form.md)

### v0.7 (2026-08-30)

Not an ABI break — additive changes plus one deprecation. Listed here because
the deprecation has a migration path and two v0.7 defaults are behavior
changes worth knowing about. See ADR-0017/0018 (abstraction promotions) and
ADR-0019 (the leak-budget retire) for the decisions.

#### `++ API changes:`

- **`px_closure_bind_graph` deprecated** (removal candidate v1.0):
  - Before: `px_closure_new(...)` then `px_closure_bind_graph(c, g)`
    (must precede the first trigger, or undo silently records nothing)
  - After: `px_closure_new_with_graph(goal, kind, action, evaluation, user, g)`
    — the graph arrives with the closure; the ordering mistake is unwritable
  - Why: the two-call form was the last aggregate L2 leak (ADR-0019)
  - Migration: mechanical — move the graph argument into the constructor and
    delete the bind call. The old form stays callable through the window.
  - ADR: [ADR-0019](../../../docs/decisions/accepted/ADR-0019-v07-leak-budget-retire.md)

- **`px_loop` now has a default budget (16ms)**:
  - Before: `px_loop_new` created loops with no deadline (budget 0)
  - After: every loop ships with `PX_LOOP_DEFAULT_BUDGET_MS` (one 60fps <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098; historical migration record) -->
    frame); overruns warn once on stderr and count in
    `px_loop_budget_overruns()`; audit entries carry propagation
    accounting (`propagation_edges` / `propagation_depth`)
  - Why: budget-as-contract (v0.7 Line 2) — unbudgeted feedback is the
    Garnet/Amulet failure mode
  - Migration: loops that genuinely want no deadline call
    `px_loop_set_budget(loop, 0)` explicitly — now a decision, not a default

- **Audit entry struct grew** (`propagation_edges`, `propagation_depth`):
  additive; recompile-only. `px_pointer_intent`, `px_estimate_schema`, the
  intent-routing `px_app_desc.intent_graph`, and the a11y bridge API are
  likewise additive (opt-in, zero cost when unused).

#### `++ Build changes:`

- New source `src/a11y_bridge_atspi.c` is in the default build as a stub;
  compiling the real AT-SPI2 bridge needs `-DPX_A11Y_ATSPI` + atk headers
  (see PLATFORMS.md).

### v4 (released 2026-08)

The v4 rederivation. ABI break from v0.4. See ADR-0012 for the
orthogonality pressure-test that motivated the redesign and ADR-0013 for
the v0.5 leak-budget retire that completed the migration.

#### `++ API changes:`

- **Closure-status accessor renamed**:
  - Before: `px_closure_get_status(c)`
  - After: `px_perlocution_status(px_perlocution_of(c))`
  - Why: illocutionary (Closure's own status) and perlocutionary (effect on
    the world) status were conflated; the rename enforces the
    Closure/Perlocution boundary
  - Migration: mechanical rename; see deprecation-registry entry for details
  - ADR: [ADR-0012](../../../docs/decisions/accepted/ADR-0012-v4-orthogonality-pressure-test-four-findings.md) Finding 3

- **Perception auto-invocation phase**:
  - Before: caller calls `px_perception_invoke_all()` after every Estimate
    update
  - After: Phase 2 auto-invocation; the manual invoke functions are
    retained as diagnostic seams (tests, debugging) only
  - Why: manual invoke was an L2 leak — it required callers to know about
    Perception's phase, eroding the Estimate/Perception boundary
  - Migration: remove manual `px_perception_invoke_all()` calls from
    production code; keep them in tests if you need to assert against a
    specific phase ordering
  - ADR: [ADR-0013](../../../docs/decisions/accepted/ADR-0013-v05-leak-budget-retire.md)

#### `++ Internal changes:`

- **`v4/` clean-room tree added; shipping `src/` unchanged (still flat)**:
  - Before: all sources flat in `src/` (`src/estimate.c`, `src/relation.c`, ...)
  - After: shipping sources remain flat in `src/` — the v4 rederivation
    lives in its own tree: `v4/src/`, `v4/include/planex/`, `v4/tests/`,
    built as the separate `planex_v4_lib` and **not** linked into
    `planex_lib`
  - Why: v4 is a clean-room verification artifact with intentional ABI
    breaks from shipping Planex (ADR-0012); mixing it into `src/` would
    pollute the shipping API surface. An earlier draft of this entry
    described `src/` restructured into per-abstraction directories
    (`src/estimate/`, `src/perception/`, ...) — that restructure never
    happened; corrected in the 2026-10 external audit
  - Migration: no caller action; contributor action — v4 API questions
    go to `v4/include/planex/`, not `include/planex/`
  - ADR: [ADR-0012](../../../docs/decisions/accepted/ADR-0012-v4-orthogonality-pressure-test-four-findings.md) Finding 4 lineage

#### `++ Build changes:`

- **Minimum C standard bumped from C11 to C17**:
  - Before: `cmake -DCMAKE_C_STANDARD=11`
  - After: `cmake -DCMAKE_C_STANDARD=17`
  - Why: C17 features used in the rederivation (`_Static_assert` in
    expressions, designated-initializer improvements)
  - Migration: update CMake preset; GCC ≥ 8, Clang ≥ 7, MSVC ≥ 19.14
    required
  - ADR: [ADR-0004](../../../docs/decisions/accepted/ADR-0004-use-c-not-rust-zig-cpp.md) (implicit extension)

---

## Maintenance protocol

When introducing a breaking change:

1. Add an entry to UPGRADING in the same PR that lands the break. CI
   (planned: see `doc-organization.md` Part VI) verifies that any `git mv`
   or signature change of a public symbol has a corresponding UPGRADING
   entry.
2. Cross-reference the ADR that decided the break in the "ADR" field.
3. If the break is a *deprecation* (symbol still callable in current
   version, to be removed later), add a row to
   `docs/reference/deprecation-registry.md` *instead of* (or in addition
   to) an UPGRADING entry. UPGRADING is for *immediate* breaks;
   deprecation-registry is for *future* removals.
4. Three sub-categories are mandatory (`++ API changes:`, `++ Internal
   changes:`, `++ Build changes:`) — if a version has no entries in one,
   write `none` rather than omitting the heading.

---

## References

- lwIP `UPGRADING` (research basis, two-file split with `CHANGELOG`):
  <https://git.savannah.gnu.org/cgit/lwip.git/tree/UPGRADING>
- curl `docs/DEPRECATE.md` (deprecation-registry analog in a docs/ tree):
  <https://github.com/curl/curl/blob/master/docs/DEPRECATE.md>
- Linux kernel `Documentation/process/deprecated.rst` (single-file
  anti-pattern registry):
  <https://github.com/torvalds/linux/blob/master/Documentation/process/deprecated.rst>
- [`docs/changelog.md`](../../../docs/changelog.md) — raw commit-level history
- [`docs/reference/deprecation-registry.md`](../../../docs/reference/deprecation-registry.md) — API-level retirements
- [`docs/concepts/state/versioning.md`](../../../docs/concepts/state/versioning.md) — version-numbering policy
