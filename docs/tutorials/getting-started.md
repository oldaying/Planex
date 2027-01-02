# Getting Started — the world kernel in fifteen minutes

> **Applies to**: v0.28.2 — the world kernel. A tutorial for the *instrument*:
> Planex is a research project ([ADR-0131](../decisions/proposed/ADR-0131-the-research-charter.md))
> and this walkthrough teaches you to drive its proof instrument, not to ship
> an app. The retired line's tutorial is kept in
> [`../concepts/history/tutorials-getting-started.md`](../concepts/history/tutorials-getting-started.md).

By the end you will have built the kernel, read a visible ledger, written a
world of your own in fifteen lines, and undone one of its acts. That is the
whole tour of the idea: **state ≡ fold over the record**, and undo is a cursor
motion (L2).

## 1. Build

```bash
git clone https://github.com/oldaying/Planex.git
cd Planex
make test_world            # builds the kernel and runs the 315-law battery
```

The kernel is portable C17 with zero dependencies — no backend matrix, no
optional libraries, not even `-lm`. `ALL LAWS VERIFIED` is the output you want;
it means every law in [world.h](../../include/planex/world.h) is pinned.

## 2. Read a ledger

```bash
make world_counter && ./world_counter | tail -12
```

The canonical tour prints its **visible ledger** at the end, one entry per
line, wall time excluded:

```
2|2|human|act.command|just=[]|{"on":"/counter/inc","command":"activate",...}
3|3|human|count.inc|just=[2]|{"n":1}
```

Read a line as `seq|tick|actor|kind|just=[cited seqs]|payload`. The third
entry *cites* the second (`just=[2]`): the effect names the command that
justified it. That citation is the whole of "why did this happen?" — and
`world_why` walks it.

## 3. Write a world

Save as `hello.c` (every function below is in
[world.h](../../include/planex/world.h); groups are marked `[L1]..[L8]`):

```c
#include "planex/world.h"
#include <stdio.h>

int main(void)
{
    world *a = world_open("hello");
    world_node *root, *label, *btn;
    world_seq cmd;

    /* a frame is declared: the typed tree the channels project (L5) */
    root = world_frame_begin(a);
    label = world_node_child(root, "label", "count");
    world_node_text(label, "Count: 0");
    btn = world_node_child(root, "button", "inc");
    world_node_rect(btn, 10, 5, 8, 3);
    world_node_flag(btn, "afford", "activate");
    (void)world_frame_end(a);      /* commits present.frame; the readout (L4) */

    /* a click is a typed command on a named object (L6), its effect an
       entry citing it — never a callback */
    cmd = world_command(a, "/hello/inc", "activate", 14, 6);
    (void)world_commit(a, "count.inc", "{\"n\":1}", &cmd, 1, WORLD_HUMAN, NULL);

    /* undo is a cursor motion: one history, the effect rolls back (L2) */
    (void)world_undo(a);
    (void)world_redo(a);

    printf("%s", world_dump(a));   /* the visible ledger, byte-deterministic */
    world_close(a);
    return 0;
}
```

Build it against the kernel's sources and run it:

```bash
cc -std=c17 -Iinclude -o hello hello.c src/world/*.c
./hello
```

You should see the frame entry, the command and its citing effect — the same
three lines shape as the canonical tour's.

## 4. Change it, and watch the ledger say so

- Commit the increment **twice**: the dump gains a second `count.inc` entry
  citing a second `act.command` — nothing is overwritten.
- Undo and commit something else: the unconfirmed tail is **truncated** —
  there is one history, never two.
- Move the button: the frame entry's `damage` changes; the pixels are a
  projection of the committed bytes, so `world_raster_render` after the
  frame yields the same picture on every run.

## 5. Where to go next

- [`../reference/api.md`](../reference/api.md) — every public function, by law.
- [`../how-to/create-a-button.md`](../how-to/create-a-button.md) and
  [`../how-to/undo-and-redo.md`](../how-to/undo-and-redo.md) — the recipes.
- [`../concepts/canonical/intent.md`](../concepts/canonical/intent.md) — what
  the project is and the two questions it answers; then
  [the world route](../concepts/canonical/2026-12-27-world-route.md) for the
  derivation the kernel was built from.
