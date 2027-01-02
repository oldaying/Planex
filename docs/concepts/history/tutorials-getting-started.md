# Getting Started

> From zero to your first world program in 10 minutes.

---

## 1. Install

Any platform with a C17 compiler and CMake ≥ 3.16 — the world kernel has zero external dependencies (libc only, not even `-lm`).

```bash
git clone https://github.com/oldaying/Planex.git
cd Planex
cmake -B build
cmake --build build --config Release
./build/test_world       # the 53-law battery — ALL LAWS VERIFIED
./build/world_counter    # the canonical tour
```

Prefer make? `make test` runs the battery from the make track.

---

## 2. Read the tour

[`examples/world_counter.c`](../../../examples/world_counter.c) is the canonical tour ([ADR-0097](../../decisions/proposed/ADR-0097-the-acta-kernel.md)): one counter, one button, every law exercised once. Run it and read its output — every frame, command, machine transition, and promise lands in the printed ledger, wall time excluded (the determinism contract: two runs are byte-identical).

---

## 3. Your first program

[A Planex program is a loop over a world](../../reference/glossary.md#world) — an append-only, attested ledger of acts. State is not stored; it is **folded** from the visible prefix of the ledger on every read:

```c
#include "planex/world.h"
#include <stdio.h>
#include <string.h>

typedef struct { int count; } app_state;

static void fold_state(void *acc, const world_entry *e)
{
    app_state *s = acc;
    if (strcmp(e->kind, "count.inc") == 0) s->count++;
}

int main(void)
{
    world *a = world_open("hello");

    /* a human act: a typed command on a named object, then its effect */
    world_seq cmd = world_command(a, "/hello/inc", "activate", 10, 5);
    world_commit(a, "count.inc", "{}", &cmd, 1, WORLD_HUMAN, NULL);

    /* state ≡ fold — read it by folding the visible prefix */
    app_state st = { 0 };
    world_fold(a, fold_state, &st);
    printf("count = %d\n", st.count);

    /* undo is a cursor motion: the fold just stops seeing the act */
    world_undo(a);
    app_state st2 = { 0 };
    world_fold(a, fold_state, &st2);
    printf("after undo, count = %d\n", st2.count);

    world_close(a);
    return 0;
}
```

Build it against the library:

```bash
cc -std=c17 -Iinclude hello.c build/libplanex.a -o hello   # or: link your cmake target against planex::planex_lib
./hello
```

---

## 4. The eight laws

Everything the kernel does is one of eight laws, each marked in [world.h](../../../include/planex/world.h) as `[L1]..[L8]`:

| Law | One sentence |
|---|---|
| L1 Tick | an entry's identity IS its logical instant — no second time source |
| L2 world | state ≡ fold of the visible prefix; undo/redo are cursor motions |
| L3 Behavior | time-varying values are pure functions of the tick, sampled per frame |
| L4 Trace | every frame's repair readout is an entry — auditable propagation |
| L5 Present | one typed presentation tree, one canonical serialization per frame |
| L6 Act | input is a typed command on a named object; machines are folds |
| L7 Protocol | machine promises run open→complete/cancel; undo re-opens them |
| L8 Constants | the coupling's physics in one cited config (70/100/70 ms, 4±1, 10 bits/s) |

The tour exercises all eight; the battery pins each one to a law test.

---

## 5. Where to go next

- [API Reference](../../reference/api.md) — every function, per law group
- [How-to: create a button](../../how-to/create-a-button.md) — the canonical interaction end to end
- [The world route](../canonical/2026-12-27-world-route.md) — the derivation, with each law's alternatives table
- [Limitations](../state/limitations.md) — what the kernel does NOT do yet (windows, fonts, compaction)
