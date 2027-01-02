# How-To: Undo and Redo

> **Applies to**: v0.27.0 — the world kernel. Undo is a cursor motion over one
> history (L2, [ADR-0097](../decisions/proposed/ADR-0097-the-acta-kernel.md)):
> nothing is re-executed, nothing is inverted — the visible prefix shrinks or
> grows, and every channel projects the prefix the cursor sees.

## The recipe

Four functions, one cursor:

```c
bool      world_can_undo(const world *a);   /* cursor > 0 */
world_seq world_undo(world *a);              /* cursor left; 0 if at 0 */
bool      world_can_redo(const world *a);    /* cursor < head */
world_seq world_redo(world *a);              /* cursor right; 0 if at head */
```

```c
/* three acts are on the ledger: a command, its citing effect, a frame */
(void)world_undo(a);   /* the prefix shrinks: the frame, the effect, the
                          command — one cursor moves all three back */
if (world_can_redo(a))
    (void)world_redo(a);   /* and forward again: nothing was deleted */

/* a NEW act after an undo truncates the unconfirmed tail */
cmd = world_command(a, "/counter/inc", "activate", 14, 6);
(void)world_commit(a, "count.inc", "{\"n\":1}", &cmd, 1, WORLD_HUMAN, NULL);
/* world_can_redo(a) is now false: one history, never two */
```

## Why it works this way

- **State is the fold of the visible prefix.** The cursor bounds the prefix;
   moving it re-defines the state; there is no stored state to restore and so
   nothing to desynchronize.
- **Everything rolls back together.** A command entry, the effect that cites
   it, a behavior machine's transition, a machine promise — all are entries;
   the cursor does not know kinds. Inverse-operation stacks (QUndoStack)
   hand-write each inverse and drift; the ledger was rejected as a design
   *because* of that (the alternatives table in
   [the world route](../concepts/canonical/2026-12-27-world-route.md), L2).
- **Promises re-open.** An open machine promise (`world_behavior_commit`'s
   protocol, L7) that completed after the cursor's new position is open again
   after an undo — the closure-aware guard (ADR-0104) keeps the lifecycle the
   fold's atom.
- **The compaction floor.** A confirmed prefix that has folded into an epoch
   marker (ADR-0100) is the undo floor: `world_can_undo` answers honestly at it.

## Verify it

```c
printf("%s", world_dump(a));   /* the visible ledger reflects the cursor */
```

and in the battery: `make test_world` — the undo/redo laws (L2) pin cursor
motions against the dump byte for byte; the canonical tour
(`make check-examples`) exercises the same path through its golden.
