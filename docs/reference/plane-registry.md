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

| File | Plane | Notes |
|------|-------|-------|
| `planex_surface.c` | 1 | the glue: owns the process-global band (the single mutation gate) |
| `tape_kernel.c` | 1 | the band kernel itself |
| `actor.c` | 1 | actor identity attached to acts |
| `breakdown.c` | 2 | breakdown classification folds the band (pure classification) |
| `relation.c` | 2 | the graph |
| `estimate.c` | 2 | liveness + value stream (set appends an act through the gate) |
| `closure.c` | 2 | illocution semantics |
| `undo.c` | 1 | cursor orchestration: decides which changes commit (via estimate's set through the gate) |
| `interaction.c` | 1 | interaction phase acts |
| `feedback.c` | 3 | the loop's step discipline |
| `perception.c` | 3 | perception caches |
| `hit.c` | 3 | hit-testing |
| `layout.c` | 3 | layout queries |
| `solver.c` | 3 | the constraint solver's math |
| `text_wrap.c` | 3 | line breaking |
| `edit_visual.c` | 3 | caret + selection visuals |
| `fb.c` | 3 | framebuffer primitives |
| `font.c` | 3 | bitmap font |
| `font_ttf.c` | 3 | FreeType adapter (optional) |
| `font_shaping.c` | 3 | shaping adapter (optional) |
| `a11y.c` | 3 | accessibility queries |
| `a11y_bridge_atspi.c` | 3 | AT-SPI backend adapter |
| `app.c` | 3 | event-loop convenience |
| `headless.c` | 3 | headless backend |
| `x11.c` | 3 | X11 backend |
| `win32.c` | 3 | Win32 backend |
| `cocoa.c` | 3 | Cocoa backend |

## Internal-face table (`px__` faces and the gate)

| Face | Min caller plane | Defined in | Semantics live in | Declared in |
|------|------------------|------------|-------------------|-------------|
| `px__band()` | 1 (the gate — every plane appends through it) | `planex_surface.c` | plane 1 | `act_internal.h`; declaration repeated in `meaning_internal.h` / `present_internal.h` |
| `px__surface_shutdown()` | 1 | `planex_surface.c` | plane 1 | `planex_surface.c` (local) |
| `px__edges_each(...)` | 3 (juniors only: hit.c) | `relation.c` | plane 2 | `meaning_internal.h` |
| `px__estimate_is_live(...)` | 1 (undo's snapshots consult liveness) | `estimate.c` | plane 2 | `meaning_internal.h` |
| `px__perception_clear_cache(...)` | 3 | `perception.c` | plane 3 | `present_internal.h` |
| `px__perception_interpret_and_discard(...)` | 3 | `perception.c` | plane 3 | `present_internal.h` |

Direction semantics: the "Min caller plane" column is the LOWEST plane
allowed to call the face. A face defined in plane 2 and needed by plane 1
(undo consulting estimate liveness) lists 1 — the call is downward and
legal. A face needed by NO junior lists its own plane (intra-plane only).
The band face lists 1 but is called by all: appends through the gate are
the one-way discipline's enforcement point, not violations of it.

## Registration rules

1. A new `src/*.c` file gets a row here in the same commit that adds it.
   `check_plane_deps.sh` fails on any unregistered file.
2. A new `px__` face gets a row in the face table in the same commit
   that declares it.
3. Plane assignment changes require an ADR (they are architecture, not
   hygiene).
