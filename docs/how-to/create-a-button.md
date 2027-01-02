# How-To: Create a Button

> The canonical "hello world" of UI, expressed on the world kernel: a typed command (L6), a behavior machine whose state is a fold (L6), the commitment protocol (L7), and the repair readout (L4). This is the shape [`examples/world_counter.c`](../../examples/world_counter.c) tours end to end.

## The recipe

A button on world is not a widget tree node with an `onclick` field. It is three ledger facts:

1. **The presentation object** — a node in the typed tree with a stable path (`/counter/btn`), so input can name it.
2. **The typed command** — `world_command(a, "/counter/btn", "activate", x, y)` records "a human activated this named object" (L6). Input compiles to a command; coordinates are payload, never identity.
3. **The justified effect** — `world_commit(..., "count.inc", ..., &cmd, 1, ...)` records the effect citing the command that justifies it. Every "why did this happen" walks these citations (`world_why`).

```c
/* the press machine: a two-state behavior */
static const world_transition press_table[] = {
    { "press",   "idle",    "press.begin",  "pressed" },
    { "release", "pressed", "press.commit", "idle"    },
};

world_interactor *press = world_interactor_new(a, "press", "idle",
                                             press_table, 2);
world_mount(a, press, "/counter/btn");   /* the declared affordance */

/* a frame: fold the state, build the typed tree, hit-test is typed */
app_state s = { 0, 0 };
world_fold(a, fold_state, &s);

world_node *root = world_frame_begin(a);
world_node *label = world_node_child(root, "label", "count");
world_node_text(label, "Count: 0");
world_node *b = world_node_child(root, "button", "btn");
world_node_rect(b, 10, 5, 8, 3);
world_node_flag(b, "afford", "activate");
world_frame_end(a);   /* commits present.frame — the repair readout (L4) */

/* the click: dispatch resolves to a typed command on the node's path */
world_node *hit = world_hit(a, 11, 6);          /* typed hit, not coordinates */
if (hit && strcmp(world_node_path(hit), "/counter/btn") == 0) {
    world_seq cmd = world_command(a, "/counter/btn", "activate", 11, 6);
    world_commit(a, "count.inc", "{}", &cmd, 1, WORLD_HUMAN, NULL);
}
```

## Why this shape

- **Undo is free.** The machine's phases are transition entries; the command and its effect are entries. `world_undo` moves one cursor and all three roll back together — no inverse-operation bookkeeping.
- **Machines are folds.** A dispatch re-derives the current state (`idle`/`pressed`) by folding the machine's transition entries in the visible prefix — there is no stored machine state to desynchronize.
- **Promises compose.** If the button's effect is a machine-side act (a save, a load), run it through `world_behavior_commit`'s protocol: the completion cites the promise entry, and undo re-opens the promise automatically (L7).
- **Every channel sees the same button.** The presentation tree serializes once per frame (`world_frame_end`); stdout, the pixel raster (`world_raster_render`), the semantics snapshot (`world_semantics`) — all drain the same canonical bytes (L5), so the button cannot look enabled to the eye and disabled to the screen reader.

## Run it

```bash
make check-examples   # the golden-pinned tour (world_counter) — this recipe, complete
```

The tour's `.expected` golden pins the whole ledger: commands, transitions, frames, and the final dump — byte-identical across runs (wall time excluded by contract).
