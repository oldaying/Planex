# Examples Catalog

> What each demo proves. Since v0.11.0 (ADR-0098) the catalog is the world kernel's canonical tour; the 33 legacy demos (the seven-abstraction catalog below v0.11) live in the archived tree at tag `legacy-band-kernel-2026-12-28`.

## The canonical tour (`world_counter.c`)

**The world kernel's hello world — one counter, one button, every law exercised once** ([ADR-0097](../docs/decisions/proposed/ADR-0097-the-acta-kernel.md)).

What it proves, law by law:

- **L1 Tick** — every printed entry carries its seq; there is no wall-clock column in the dump (display-only by contract).
- **L2 world** — the app's state is a fold of the ledger (`fold_state`), nothing else; undo/redo are cursor motions; a new act after undo truncates the tail.
- **L3 Behavior** — the meter's wave is a pure function of the tick, sampled during the frame build, committed only when the machine says so.
- **L4 Trace** — every `present.frame` entry carries the repair readout: nodes added/removed/changed, depth, samples taken.
- **L5 Present** — one typed tree (`label`, `meter`, `button`), serialized once; the golden pins the canonical bytes.
- **L6 Act** — the click is a typed command on `/counter/btn`; the press machine's phases are entries; its state is a fold.
- **L7 Protocol** — the save runs the commitment protocol; the completion cites the promise; undo re-opens it.
- **L8 Constants** — the frame budget decision cites `WORLD_CONSTANTS`, never a magic number.

Run it:

```bash
make check-examples   # builds the tour and diffs against examples/world_counter.expected
```

The `.expected` golden is the regression contract: normalized timestamps/addresses aside, any output drift fails CI. Two runs of the tour are byte-identical (the determinism master law; wall time excluded).

## The type tour (`world_type.c`)

**The text engine contract's first REAL consumer (ADR-0128): FreeType rasterizes, HarfBuzz shapes, the kernel composites.** Built where `pkg-config` finds both libraries (skipped with a notice elsewhere; CI's linux jobs install them). The font is the committed Spleen 8x16 BDF (BSD-2-Clause, `examples/fonts/`) — a bitmap strike, so the tour's bytes are deterministic across FreeType versions: glyphs are copied, never re-derived.

What it proves, live:

- **The contract carries a real font library end to end**: real metrics (line height 16, ascent 12), real glyph ids, real ink — "Planex" shapes to 6 glyphs, "café" to 4.
- **Leg C's two halves meet**: the positions half says "café" is 4 clusters (é is one); the engine half shapes 4 glyphs — the boundary they agree on is the tour's whole thesis.
- **The fallback arm with a real refusal**: the 2/1 raster asks a 32px size, the BDF has one strike, FreeType refuses — and the line draws through the built-in 8x16 face, byte-identical to no engine at all.
- **The engine never enters the ledger**: the dump with an engine attached and rendering is byte-identical to the dump before it existed.

Run it:

```bash
make run-world_type     # or: ./build/world_type
make check-examples     # includes the type tour's golden where the libraries exist
```

## The density tour (`world_density.c`)

**ADR-0125's consumer contract executed on a real X server (ADR-0129): the delivery half at an explicit scale.** Built where X11 AND xext exist (MIT-SHM); runs under Xvfb (CI's own smoke, `Xvfb :98 -screen 0 640x480x24`); golden-pinned.

What it proves, live:

- **The scaled raster's first consumer**: a 320x240 logical world presented by a 640x480 DEVICE raster at 2/1 — `world_raster_new_scaled`, the containment law in delivery.
- **MIT-SHM**: the blits go over a shared memory segment (XShmPutImage) — real shared memory, real server.
- **Damage-region updates**: each click's logical damage regions map by ×s with one device pixel of slack, re-render, and re-blit exactly those regions.
- **The read-back oracle**: after EVERY step, the window is read back (XGetImage) and every pixel compared against the kernel's raster — the X server's framebuffer IS the raster, byte for byte (307200/307200 at 2x). A delivery bug fails this visibly.

Run it:

```bash
make run-world_density    # under any X server; under Xvfb in CI
```

## The access tour (`world_access.c`)

**The semantics channel's AT-SPI2 bridge, verified by a D-Bus read-back (ADR-0130).** Built where gio-2.0 exists; runs under `dbus-run-session` (CI's smoke does exactly that); golden-pinned.

What it proves, live:

- **The mapping tables** (consumer data, per the redesign's rule): kernel role → AT-SPI role id from the published spec's own enum documentation, kernel state bits → AT-SPI state bits (`GetState`'s 64-bit `au` bitset).
- **The real discovery flow**: `org.a11y.Bus.GetAddress` answered on the session bus, the private accessibility bus spawned and connected — exactly where every AT-SPI2 client starts.
- **The Accessible method surface** (from the spec's own XML): GetChildren, GetChildAtIndex, GetIndexInParent, GetRole, GetRoleName, GetState, GetAttributes, GetApplication, GetInterfaces, and the Name/Description/ChildCount properties.
- **The read-back oracle**: the tree walked from the root and compared against `world_sem_at` row by row — the a11y bus's tree, read back, IS the kernel's semantics snapshot (roles, names, states, tree order).

Run it:

```bash
make run-world_access    # needs gio-2.0 + dbus-run-session
```

## The legacy catalog (v0.4–v0.10)

The 33 demos of the seven-abstraction era — the canonical `counter_4abs`, the antipattern pair, the perception smokes, the text-family demos, the windowed X11 demos — are preserved in the archived tree:

```bash
git checkout legacy-band-kernel-2026-12-28 -- examples/   # read-only archaeology
```

What each of those proved is documented in the era's own catalog (same path in the tag) and in the [roadmap matrix](../docs/concepts/history/roadmap-matrix.md); the ADR corpus records why the line was removed ([ADR-0098](../docs/decisions/proposed/ADR-0098-removal-leg-legacy-line-retires.md)).

## The task board (`board.c`)

**A real application on the world kernel — not a tour, a consumer**: a task board whose ENTIRE state is the kernel's own session (no second store anywhere). The tasks are world objects (kernel-minted ids); a drag is a TURN (buffered moves visible mid-flight, stale reads refused at commit, force overrides); the status bar is settled derives; the tasks present themselves through the type's `present` fn; every frame runs the consistency audit; save/load round-trips the stitched archive across a fold. `make run-board` runs the built-in scripted session (golden-pinned); `make run-board-interactive` (where X11 exists) is the same handler fed by a real X11 window — click to toggle, drag to move, `u` undo, `f` force, `c` compact, `s`/`l` save/load, `p` BMP.
