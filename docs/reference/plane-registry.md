# Plane Registry — ADR-0094's three-plane file map

> **Status**: Reference. Date: 2026-12-21.
> **Applies to**: every `src/*.c` translation unit in the CORE build.
> **Enforced by**: [`scripts/check_plane_deps.sh`](../../scripts/check_plane_deps.sh) (CI job `plane-deps`).
> **Companion**: [ADR-0094](../decisions/proposed/ADR-0094-first-principles-three-plane-v7.md).

The three planes (one-way: a file may call its juniors, never its seniors):

- **Plane 1 · ACT** (gulf of execution): intent → commitment. The only
  plane that owns state mutations.
- **Plane 2 · MEANING** (both gulfs): acts → structure. Pure folds of
  the committed prefix.
- **Plane 3 · PRESENT** (gulf of evaluation): structure → pixels/input.
  Rebuildable, the only plane that talks to the OS.

## File table

| File (under `src/`) | Plane | Notes |
|------|-------|-------|
| `act/planex_surface.c` | 1 | the glue: owns the process-global band (the single mutation gate) |
| `act/tape_kernel.c` | 1 | the band kernel itself |
| `act/actor.c` | 1 | actor identity attached to acts |
| `meaning/breakdown.c` | 2 | breakdown classification folds the band (pure classification) |
| `meaning/relation.c` | 2 | the graph |
| `meaning/estimate.c` | 2 | liveness + value stream (set appends an act through the gate) |
| `meaning/closure.c` | 2 | illocution semantics |
| `meaning/undo.c` | 2 (moved from 1 in the v7 correction — undo consults liveness and replays via px_estimate_set, both plane-2 faces; its band append is the legal downward seam) | cursor orchestration: decides which changes commit |
| `act/interaction.c` | 1 | interaction phase acts |
| `present/feedback.c` | 3 | the loop's step discipline |
| `present/perception.c` | 3 | perception caches |
| `present/hit.c` | 3 | hit-testing |
| `present/layout.c` | 3 | layout queries |
| `present/solver.c` | 3 | the constraint solver's math |
| `present/text_wrap.c` | 3 | line breaking |
| `present/edit_visual.c` | 3 | caret + selection visuals |
| `present/fb.c` | 3 | framebuffer primitives |
| `present/font.c` | 3 | bitmap font |
| `present/font_ttf.c` | 3 | FreeType adapter (optional) |
| `present/font_shaping.c` | 3 | shaping adapter (optional) |
| `acta/core.c` | 1 | v9 (ADR-0097): the Acta kernel's ledger/tick/cursor/fold — self-contained state owner; calls no px__/v6_ face (trivially one-way) |
| `acta/behavior.c` | 1 | Acta law L3: behaviors (registered machinery over the Acta core) |
| `acta/present.c` | 1 | Acta laws L4/L5/L6: trace, presentation tree, act path |
| `acta/protocol.c` | 1 | Acta law L7: the commitment protocol |
| `present/a11y.c` | 3 | accessibility queries |
| `present/a11y_bridge_atspi.c` | 3 | AT-SPI backend adapter |
| `present/app.c` | 3 | event-loop convenience |
| `present/headless.c` | 3 | headless backend |
| `present/x11.c` | 3 | X11 backend |
| `present/win32.c` | 3 | Win32 backend |
| `present/cocoa.c` | 3 | Cocoa backend |

## Internal-face table (`px__` faces and the gate)

| Face | Min caller plane | Defined in | Semantics live in | Declared in |
|------|------------------|------------|-------------------|-------------|
| `px__band()` | 1 (the gate — every plane appends through it) | `act/planex_surface.c` | plane 1 | `act_internal.h`; declaration repeated in `meaning_internal.h` / `present_internal.h` |
| `px__surface_shutdown()` | 1 | `act/planex_surface.c` | plane 1 | `planex_surface.c` (local) |
| `px__edges_each(...)` | 3 (juniors only: hit.c) | `meaning/relation.c` | plane 2 | `meaning_internal.h` |
| `px__estimate_is_live(...)` | 2 (intra-plane after undo's v7 move) | `meaning/estimate.c` | plane 2 | `meaning_internal.h` |
| `px__perception_clear_cache(...)` | 3 | `present/perception.c` | plane 3 | `present_internal.h` |
| `px__perception_interpret_and_discard(...)` | 3 | `present/perception.c` | plane 3 | `present_internal.h` |
| `px__estimate_set_changed_listener(...)` | 3 (armed by perception.c only) | `meaning/estimate.c` | plane 2 | `meaning_internal.h` |
| `px__estimate_changed_listener(...)` | 3 (read by tests only) | `meaning/estimate.c` | plane 2 | `meaning_internal.h` |

Direction semantics: the "Min caller plane" column is the LOWEST plane
allowed to call the face. A face defined in plane 2 and needed by plane 1
(undo consulting estimate liveness) lists 1 — the call is downward and
legal. A face needed by NO junior lists its own plane (intra-plane only).
The band face lists 1 but is called by all: appends through the gate are
the one-way discipline's enforcement point, not violations of it.

## Public-face table (cross-plane calls of public APIs)

The px__ table catches internal-face escapes; this one catches the
same class through PUBLIC entry points (the v7 lesson: the largest
standing violation, px_estimate_set → px_perception_invoke_for_estimate,
was invisible to the px__ checker because it used a public API). A
file of plane N may call a public API whose row lists min caller <= N.

| Public API | Min caller plane | Defined in |
|-----------|------------------|------------|
| `px_perception_invoke_for_estimate(...)` | 3 (perception registry walk; plane 3 only — px_estimate_set now notifies through the seam) | `present/perception.c` |
| `px_perception_invoke_single(...)` | 3 | `present/perception.c` |
| `px_perception_invoke_all(...)` | 3 | `present/perception.c` |
| `px_estimate_set(...)` | 1 (a public act-commit; notifies plane-2 observers + the seam, never calls plane 3) | `meaning/estimate.c` |
| `px_query(...)` | 1 (relation's own query fold; intra-plane for plane 2, legal downward for plane 3) | `meaning/relation.c` |
| `px_has_relation(...)` | 1 (same fold family) | `meaning/relation.c` |

## Registration rules

1. A new `src/*.c` file gets a row here in the same commit that adds it.
   `check_plane_deps.sh` fails on any unregistered file.
2. A new `px__` face gets a row in the face table in the same commit
   that declares it.
3. Plane assignment changes require an ADR (they are architecture, not
   hygiene).
4. A new public API called cross-plane gets a row in the public-face
   table in the same commit that adds the call site. The checker
   fails on any unregistered cross-plane public call.
