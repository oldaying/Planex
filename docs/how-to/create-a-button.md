# How-To: Create a Button

> The canonical "hello world" of UI, expressed on the Acta kernel: a typed command (L6), a behavior machine whose state is a fold (L6), the commitment protocol (L7), and the repair readout (L4). This is the shape [`examples/acta_counter.c`](../../examples/acta_counter.c) tours end to end.

## The recipe

A button on Acta is not a widget tree node with an `onclick` field. It is three ledger facts:

1. **The presentation object** — a node in the typed tree with a stable path (`/counter/btn`), so input can name it.
2. **The typed command** — `acta_command(a, "/counter/btn", "activate", x, y)` records "a human activated this named object" (L6). Input compiles to a command; coordinates are payload, never identity.
3. **The justified effect** — `acta_commit(..., "count.inc", ..., &cmd, 1, ...)` records the effect citing the command that justifies it. Every "why did this happen" walks these citations (`acta_why`).

```c
/* the press machine: a two-state behavior */
static const acta_transition press_table[] = {
    { "press",   "idle",    "press.begin",  "pressed" },
    { "release", "pressed", "press.commit", "idle"    },
};

acta_interactor *press = acta_interactor_new(a, "press", "idle",
                                             press_table, 2);
acta_mount(a, press, "/counter/btn");   /* the declared affordance */

/* a frame: fold the state, build the typed tree, hit-test is typed */
app_state s = { 0, 0 };
acta_fold(a, fold_state, &s);

acta_node *root = acta_frame_begin(a);
acta_node *label = acta_node_child(root, "label", "count");
acta_node_text(label, "Count: 0");
acta_node *b = acta_node_child(root, "button", "btn");
acta_node_rect(b, 10, 5, 8, 3);
acta_node_flag(b, "afford", "activate");
acta_frame_end(a);   /* commits present.frame — the repair readout (L4) */

/* the click: dispatch resolves to a typed command on the node's path */
acta_node *hit = acta_hit(a, 11, 6);          /* typed hit, not coordinates */
if (hit && strcmp(acta_node_path(hit), "/counter/btn") == 0) {
    acta_seq cmd = acta_command(a, "/counter/btn", "activate", 11, 6);
    acta_commit(a, "count.inc", "{}", &cmd, 1, ACTA_HUMAN, NULL);
}
```

## Why this shape

- **Undo is free.** The machine's phases are transition entries; the command and its effect are entries. `acta_undo` moves one cursor and all three roll back together — no inverse-operation bookkeeping.
- **Machines are folds.** A dispatch re-derives the current state (`idle`/`pressed`) by folding the machine's transition entries in the visible prefix — there is no stored machine state to desynchronize.
- **Promises compose.** If the button's effect is a machine-side act (a save, a load), run it through `acta_behavior_commit`'s protocol: the completion cites the promise entry, and undo re-opens the promise automatically (L7).
- **Every channel sees the same button.** The presentation tree serializes once per frame (`acta_frame_end`); stdout, a future pixel backend, a future a11y bridge — all drain the same canonical bytes (L5), so the button cannot look enabled to the eye and disabled to the screen reader.

## Run it

```bash
make check-examples   # the golden-pinned tour (acta_counter) — this recipe, complete
```

The tour's `.expected` golden pins the whole ledger: commands, transitions, frames, and the final dump — byte-identical across runs (wall time excluded by contract).
